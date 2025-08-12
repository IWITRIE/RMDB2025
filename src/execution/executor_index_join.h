/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */
#pragma once
#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "executor_index_scan.h"
#include "executor_seq_scan.h"
#include "index/ix.h"
#include "system/sm.h"
#include "common/condition.h"

class IndexJoinExecutor : public AbstractExecutor
{
private:
    std::unique_ptr<AbstractExecutor> left_executor_; // 左儿子节点（需要join的表）
    // 这里外表一定是扫描节点，而且可以用索引
    std::unique_ptr<AbstractExecutor> right_executor_; // 右儿子节点（需要join的表）
    size_t tuple_len_;                                 // join后获得的每条记录的长度
    std::vector<ColMeta> cols_;                        // join后获得的记录的字段

    std::vector<std::string> index_col_names_; // 这里统一当作是右表的索引

    std::vector<Condition> conditions_; // join条件

    std::vector<Condition> index_conds_; // join条件中关于右表 Index 索引的条件

    SeqScanExecutor *seq_scan_executor_;     // 用于索引扫描的执行器
    IndexScanExecutor *index_scan_executor_; // 用于索引扫描的执行器
    bool is_right_index_scan_ = false;       // 是否使用索引扫描右表
    std::string right_tab_name_;             // 右表的名称

    std::unique_ptr<IndexScanExecutor> index_scan_executor;

    bool is_end_;

public:
    IndexJoinExecutor(std::unique_ptr<AbstractExecutor> left, std::unique_ptr<AbstractExecutor> right,
                      std::vector<Condition> conds, std::vector<std::string> index_col_names)
    {
        index_col_names_ = index_col_names; // 这里是右表的索引元数据

        left_executor_ = std::move(left);
        right_executor_ = std::move(right);
        seq_scan_executor_ = dynamic_cast<SeqScanExecutor *>(right_executor_.get());
        index_scan_executor_ = dynamic_cast<IndexScanExecutor *>(right_executor_.get());
        if (!seq_scan_executor_ && !index_scan_executor_)
        {
            throw std::runtime_error("Right executor must be SeqScanExecutor or IndexScanExecutor for IndexJoinExecutor");
        }
        if (seq_scan_executor_)
        {
            is_right_index_scan_ = false;                     // 右表是顺序扫描
            right_tab_name_ = seq_scan_executor_->tab_name(); // 获取右表的名称
        }
        else if (index_scan_executor_)
        {
            is_right_index_scan_ = true;                        // 右表是索引扫描
            right_tab_name_ = index_scan_executor_->tab_name(); // 获取右表的名称
        }

        tuple_len_ = left_executor_->tupleLen() + right_executor_->tupleLen();
        cols_ = left_executor_->cols();
        auto right_cols = right_executor_->cols();
        for (auto &col : right_cols)
        {
            col.offset += left_executor_->tupleLen();
        }

        cols_.insert(cols_.end(), right_cols.begin(), right_cols.end());
        is_end_ = false;
        conditions_ = std::move(conds);

        // 处理条件中的列匹配信息
        for (auto &cond : conditions_)
        {
            auto lhs_pos = get_col(cols_, cond.lhs_col);
            cond.lhs_colmeta_iter = lhs_pos;
            if (!cond.is_rhs_val)
            {
                auto rhs_pos = get_col(cols_, cond.rhs_col);
                cond.rhs_colmeta_iter = rhs_pos;
                if (rhs_pos->tab_name == right_tab_name_)
                {
                    index_conds_.push_back(cond); // 这里是右表的索引条件
                }
            }
            else
            {
                cond.rhs_val.tocast(lhs_pos->type);
                if (lhs_pos->tab_name == right_tab_name_)
                {
                    index_conds_.push_back(cond); // 这里是右表的索引条件
                }
            }
        }
        //删除将要下推的条件
        for (auto &cond : index_conds_)
        {
            auto it = std::find(conditions_.begin(), conditions_.end(), cond);
            if( it != conditions_.end()){
                conditions_.erase(it); // 删除条件
            }
        }
    }

    /**
     * 填入左表的记录的值在conds中构造扫描器条件
     */
    std::vector<Condition> bulid_conds(std::unique_ptr<RmRecord> &rec)
    {
        std::vector<Condition> index_conds;
        for (auto &cond : index_conds_)
        {
            Condition new_cond = cond;
            // 如果记录对应列在右边
            if (cond.lhs_col.tab_name == right_tab_name_)
            {
                if (new_cond.is_rhs_val)
                {
                    throw InternalError("IndexJoinExecutor: Index condition on right table should not have rhs_val");
                }
                else
                {
                    auto &rhs_colmeta_iter = cond.rhs_colmeta_iter;
                    Value lhs_val = build_value(rhs_colmeta_iter->type, rhs_colmeta_iter->offset - left_executor_->tupleLen(), rec, rhs_colmeta_iter->len);
                    lhs_val.init_raw(rhs_colmeta_iter->len);
                    new_cond.rhs_val = lhs_val;
                    new_cond.is_rhs_val = true;              // 变成常量
                    new_cond.rhs_col = TabCol();             // 清空列信息
                    new_cond.rhs_colmeta_iter = cols_.end(); // 清空元数据迭代器
                }
                index_conds.push_back(new_cond);
            }
            // 如果记录对应列在左边，还需要交换cond左右
            else if (cond.rhs_col.tab_name == right_tab_name_)
            {
                std::swap(new_cond.lhs_col, new_cond.rhs_col);
                std::swap(new_cond.lhs_colmeta_iter, new_cond.rhs_colmeta_iter);
                new_cond.reverse_op();
                // 如果是列，则需要从左表的记录中获取值
                auto &rhs_colmeta_iter = cond.rhs_colmeta_iter;
                Value rhs_val = build_value(rhs_colmeta_iter->type, rhs_colmeta_iter->offset - left_executor_->tupleLen(), rec, rhs_colmeta_iter->len);
                rhs_val.init_raw(rhs_colmeta_iter->len);
                new_cond.rhs_val = rhs_val;
                new_cond.is_rhs_val = true;              // 变成常量
                new_cond.rhs_col = TabCol();             // 清空列信息
                new_cond.rhs_colmeta_iter = cols_.end(); // 清空元数据迭代器
                index_conds.push_back(new_cond);
            }
        }
        return index_conds;
    }

    void beginTuple() override
    {
        is_end_ = false;
        left_executor_->beginTuple();
        while (!left_executor_->is_end())
        {
            auto rec_left = left_executor_->Next();
            std::unique_ptr<RmRecord> new_rec = std::make_unique<RmRecord>(tuple_len_);
            memcpy(new_rec->data, rec_left->data, left_executor_->tupleLen());
            // 根据rec_left构造索引扫描的条件
            std::vector<Condition> new_conds = bulid_conds(rec_left);

            if (is_right_index_scan_)
            {
                new_conds.insert(new_conds.end(), seq_scan_executor_->conds().begin(), seq_scan_executor_->conds().end()); // 保留原有的过滤条件
                index_scan_executor.reset(new IndexScanExecutor(index_scan_executor_, new_conds, index_col_names_));
            }
            else
            {
                new_conds.insert(new_conds.end(), seq_scan_executor_->conds().begin(), seq_scan_executor_->conds().end()); // 保留原有的过滤条件
                index_scan_executor.reset(new IndexScanExecutor(seq_scan_executor_, new_conds, index_col_names_));
            }
            index_scan_executor->beginTuple();

            while (!index_scan_executor->is_end())
            {
                auto rec_right = index_scan_executor->Next();
                memcpy(new_rec->data + left_executor_->tupleLen(), rec_right->data, right_executor_->tupleLen());
                if (check_Conditions(conditions_, new_rec))
                {
                    return;
                }
                index_scan_executor->nextTuple();
            }
            left_executor_->nextTuple();
        }
        is_end_ = true;
    }

    void nextTuple() override
    {
        index_scan_executor->nextTuple();
        while (!left_executor_->is_end())
        {
            auto rec_left = left_executor_->Next();
            std::unique_ptr<RmRecord> new_rec = std::make_unique<RmRecord>(tuple_len_);
            memcpy(new_rec->data, rec_left->data, left_executor_->tupleLen());

            while (!index_scan_executor->is_end())
            {
                auto rec_right = index_scan_executor->Next();
                memcpy(new_rec->data + left_executor_->tupleLen(), rec_right->data, right_executor_->tupleLen());
                if (check_Conditions(conditions_, new_rec))
                {
                    return;
                }
                index_scan_executor->nextTuple();
            }
            
            // 构建新的索引扫描器
            left_executor_->nextTuple();
            if (left_executor_->is_end()){
                break;
            }
            rec_left = left_executor_->Next();
            new_rec = std::make_unique<RmRecord>(tuple_len_);
            memcpy(new_rec->data, rec_left->data, left_executor_->tupleLen());

            // 根据rec_left构造索引扫描的条件
            std::vector<Condition> new_conds = bulid_conds(rec_left);
            // 这里需要重新构造索引扫描器
            if (is_right_index_scan_)
            {
                new_conds.insert(new_conds.end(), seq_scan_executor_->conds().begin(), seq_scan_executor_->conds().end()); // 保留原有的过滤条件
                index_scan_executor.reset(new IndexScanExecutor(index_scan_executor_, new_conds, index_col_names_));
            }
            else
            {
                new_conds.insert(new_conds.end(), seq_scan_executor_->conds().begin(), seq_scan_executor_->conds().end()); // 保留原有的过滤条件
                index_scan_executor.reset(new IndexScanExecutor(seq_scan_executor_, new_conds, index_col_names_));
            }
            index_scan_executor->beginTuple();
        }
        is_end_ = true;
    }

    std::unique_ptr<RmRecord> Next() override
    {
        // 直接获取当前位置的记录
        auto left_rec = left_executor_->Next();
        auto right_rec = index_scan_executor->Next();

        std::unique_ptr<RmRecord> new_rec = std::make_unique<RmRecord>(tuple_len_);
        memcpy(new_rec->data, left_rec->data, left_executor_->tupleLen());
        memcpy(new_rec->data + left_executor_->tupleLen(), right_rec->data, right_executor_->tupleLen());
        return new_rec;
    }

    bool is_end() const override { return is_end_; }

    const std::vector<ColMeta> &cols() const override { return cols_; }

    size_t tupleLen() const override { return tuple_len_; }

    Rid &rid() override { return _abstract_rid; }
};