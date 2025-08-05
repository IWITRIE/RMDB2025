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
#include <set>
#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
// 新加的头文件
#include "execution_common.h"

class UpdateExecutor : public AbstractExecutor
{
private:
    TabMeta tab_;
    std::vector<Condition> conds_;
    RmFileHandle *fh_;
    std::vector<Rid> rids_;
    std::string tab_name_;
    std::vector<SetClause> set_clauses_;
    SmManager *sm_manager_;
    // 用来记录要set的列offset位置，方便后续更新记录
    std::vector<size_t> set_idxs_;
    // 用来记录要修改的索引，与set有关的
    std::set<IndexMeta> update_indexes_;
    // 如果是set右边是expr，这里记录要用到的colmeta的下标，方便获取对应位置的值
    std::vector<std::vector<int>> set_rhs_col_metas_;

public:
    UpdateExecutor(SmManager *sm_manager, const std::string &tab_name, std::vector<SetClause> set_clauses,
                   std::vector<Condition> conds, std::vector<Rid> rids, Context *context)
    {
        sm_manager_ = sm_manager;
        tab_name_ = tab_name;
        set_clauses_ = set_clauses;
        tab_ = sm_manager_->db_.get_table(tab_name);
        fh_ = sm_manager_->fhs_.at(tab_name).get();
        if (!fh_)
        {
            throw TableNotFoundError(tab_name);
        }
        conds_ = conds;
        rids_ = rids; // 所有满足条件的记录的rid
        context_ = context;

        // 先检查set的信息，为什么要在这里检查信息？？？
        // 在前面已经检查过了
        int s = 0;
        set_rhs_col_metas_.resize(set_clauses_.size()); // 初始化set_rhs_col_metas_的大小
        for (auto &set_clause : set_clauses_)
        {
            // 获取列的元数据的迭代器（指针）
            auto col_meta_iter = get_col(tab_.cols, set_clause.lhs);
            // 检查类型
            if (auto val = std::dynamic_pointer_cast<Value>(set_clause.rhs))
            {
                if (col_meta_iter->type != val->type)
                {
                    val->tocast(col_meta_iter->type); // 强制转换类型
                }
                val->init_raw(col_meta_iter->len); // 初始化值的长度
            }
            else if (auto arithExpr = std::dynamic_pointer_cast<ArithExpr>(set_clause.rhs))
            {
                if (arithExpr->type == TYPE_UNKNOWN)
                {
                    // 暂时不管
                }
                else if (col_meta_iter->type != arithExpr->type)
                {
                    throw IncompatibleTypeError(coltype2str(col_meta_iter->type), coltype2str(arithExpr->type));
                }
            }
            // 将set的列的下标位置存储起来
            set_idxs_.push_back(col_meta_iter - tab_.cols.begin());
            get_expr_col_metas(set_clause.rhs, set_rhs_col_metas_[s++], tab_.cols);
        }
        // TODO：HP：这里无法一下子跳出两层循环，待优化
        // 检查索引信息
        for (const auto &index : tab_.indexes)
        {
            for (auto &col : index.cols)
            {
                for (auto &set_clause : set_clauses_)
                {
                    // 如果set的列在索引中
                    if (col.tab_name == set_clause.lhs.tab_name && col.name == set_clause.lhs.col_name)
                    {
                        update_indexes_.insert(index);
                        break; // 找到一个就可以了
                    }
                }
            }
        }
    }
    std::unique_ptr<RmRecord> Next() override
    {
        char *key = new char[tab_.get_col_total_len()];
        // Done： 唯一性检查
        for (auto &index : update_indexes_)
        {
            // 获取索引管理
            std::vector<Rid> result;
            auto ih_tmp = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
            if (ih_tmp->get_value(key, &result, context_->txn_))
            {
                throw IndexDuplicateKeyError();
                break;
            }
        }

        for (auto &rid : rids_)
        {

            auto rec = fh_->get_record(rid, context_);
            if (!rec)
                continue;

            RmRecord old_rec(*rec);
            // 检查记录是否存在
            if (rec == nullptr)
            {
                delete[] key;
                throw RecordNotFoundError(rid.page_no, rid.slot_no);
            }
            std::unique_ptr<RmRecord> rec_new(new RmRecord(*rec));
            for (size_t i = 0; i < set_clauses_.size(); i++)
            {
                auto &col = tab_.cols[set_idxs_[i]];
                int g = 0;
                auto val = get_expr_value(set_clauses_[i].rhs, set_rhs_col_metas_[i], tab_.cols, *rec, g);
                // 这里需要判断左右类型是否一致，然后强转
                if (val.type != col.type)
                {
                    val.tocast(col.type);
                }
                val.init_raw(col.len);
                memcpy(rec_new->data + col.offset, val.raw->data, col.len);
            }

            // 先检查所有相关索引的新 key 是否唯一（排除自己）
            for (auto &index : update_indexes_)
            {
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
                int offset = 0;
                for (size_t i = 0; i < (size_t)index.col_num; ++i)
                {
                    memcpy(key + offset, rec_new->data + index.cols[i].offset, index.cols[i].len);
                    offset += index.cols[i].len;
                }
                std::vector<Rid> tmp_result2;
                bool success = ih->get_value(key, &tmp_result2, context_->txn_);
                // 如果找到且不是自己，说明有冲突
                if (success && !(tmp_result2.size() == 1 && tmp_result2[0] == rid))
                {
                    delete[] key;
                    throw RMDBError("failure");
                }
            }

            // 先删除旧索引，再插入新索引
            for (auto &index : update_indexes_)
            {
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
                // 删除旧索引
                int offset = 0;
                for (size_t i = 0; i < (size_t)index.col_num; ++i)
                {
                    memcpy(key + offset, rec->data + index.cols[i].offset, index.cols[i].len);
                    offset += index.cols[i].len;
                }
                std::vector<Rid> tmp_result;
                bool success2 = ih->get_value(key, &tmp_result, context_->txn_);
                if (success2 && tmp_result.size() == 1 && tmp_result[0] == rid)
                {
                    ih->delete_entry(key, context_->txn_);
                }
                // 插入新索引
                offset = 0;
                for (size_t i = 0; i < (size_t)index.col_num; ++i)
                {
                    memcpy(key + offset, rec_new->data + index.cols[i].offset, index.cols[i].len);
                    offset += index.cols[i].len;
                }
                ih->insert_entry(key, rid, context_->txn_);
            }

            // 写入日志
            UpdateLogRecord update_log_rec(context_->txn_->get_transaction_id(), old_rec, *rec_new, rid, tab_name_);
            update_log_rec.prev_lsn_ = context_->txn_->get_prev_lsn();
            lsn_t lsn = context_->log_mgr_->add_log_to_buffer(&update_log_rec);
            context_->txn_->set_prev_lsn(lsn);
            // 设置页头lsn
            fh_->set_page_lsn(rid.page_no, lsn);
            fh_->update_record(rid, rec_new->data, context_);
            // TODO: 检查begin()中是否需要函数，考虑极端情况
            // 此时记录事务
            TransactionRecord(context_->txn_, rid, tab_name_, old_rec, set_clauses_, set_idxs_);

            // 最后更新记录
        }
        // TODO: 检查begin()中是否需要函数
        delete[] key;
        return nullptr;
    }

    Rid &rid() override { return _abstract_rid; }

    // 实现update记录的事务记录，向wrtie_set中添加记录,我们这里需要引入update的set_clauses和set_idxs
    //  WYM: 最后也没有用到hh，懒得删除了
    void TransactionRecord(Transaction *txn, Rid rid, std::string tab_name, RmRecord rec, std::vector<SetClause> set_clauses, std::vector<size_t> set_idxs)
    {
        if (!txn)
            return;
            //byd wym 乱写 ，这里隐式事务也要有写集，因为可能触发回滚
        // if (txn->get_txn_mode()) // 获取当前事务的模式，如果是事务模式，则添加记录
        {
            auto write_record = new WriteRecord(WType::UPDATE_TUPLE, tab_name, rid, rec, set_clauses, set_idxs);
            txn->append_write_record(write_record);
        }
    }
};