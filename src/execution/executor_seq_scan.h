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
#include "index/ix.h"
#include "system/sm.h"
#include <thread>
#include <chrono>
#include "common/condition.h"

/**
 * HP小帅
 * 这个是顺序扫描的执行器
 * 这个执行器会扫描整个表，返回符合条件的记录
 */
// 前置声明，让下面的 friend 生效
class IndexScanExecutor;

class SeqScanExecutor : public AbstractExecutor
{
friend class IndexScanExecutor; // 允许SeqIndexScanExecutor访问私有成员

private:
    std::string tab_name_;             // 表的名称
    std::vector<Condition> conds_;     // scan的条件，原始条件
    RmFileHandle *fh_;                 // 表的数据文件句柄
    std::vector<ColMeta> cols_;        // scan后生成的记录的字段
    size_t len_;                       // scan后生成的每条记录的长度
    std::vector<Condition> fed_conds_; // 同conds_，两个字段相同，这个是处理后的条件，比如减少一些死条件什么的

    Rid rid_;                       // 当前迭代器所指记录的rid
    std::unique_ptr<RecScan> scan_; // table_iterator迭代器
    bool is_parent_delete_;
    SmManager *sm_manager_;

public:
    std::vector<Condition> conds() { return conds_; }

    std::string tab_name()
    {
        return tab_name_;
    }
    
    SeqScanExecutor(SmManager *sm_manager, std::string tab_name, std::vector<Condition> conds, Context *context,bool is_parent_delete=false)
    {
        sm_manager_ = sm_manager;
        tab_name_ = std::move(tab_name);
        conds_ = std::move(conds);
        TabMeta &tab = sm_manager_->db_.get_table(tab_name_);
        fh_ = sm_manager_->fhs_.at(tab_name_).get();
        cols_ = tab.cols;
        len_ = cols_.back().offset + cols_.back().len;

        context_ = context;
        is_parent_delete_=is_parent_delete;
        // TODO：HP：这里应该是对条件进行处理，减少一些死条件
        fed_conds_ = conds_;

        // TODO：HP：小小优化可以做tabmeta的保存，防止多次获取同一个表的元数据，但是感觉优化力度很小
        //  遍历所有的条件，获取元数据的迭代器
        for (auto &cond : fed_conds_)
        {
            TabMeta &lhs_tab = sm_manager_->db_.get_table(cond.lhs_col.tab_name);
            cond.lhs_colmeta_iter = lhs_tab.get_col(cond.lhs_col.col_name);
            if (!cond.is_rhs_val)
            {
                // 如果是列，则需要获取元数据
                TabMeta &rhs_tab = sm_manager_->db_.get_table(cond.rhs_col.tab_name);
                cond.rhs_colmeta_iter = rhs_tab.get_col(cond.rhs_col.col_name);
            }
        }
    }

    void beginTuple() override
    {
        // 创建扫描迭代器
        scan_ = std::make_unique<RmScan>(fh_);

        std::unique_ptr<RmRecord> rec;

        // Done: 这里需要加上条件的判断，判断是否符合条件
        // 现在是没条件过滤的版本

        // 找到符合过滤条件的第一个记录
        while (!scan_->is_end())
        {
            // 获取第一个记录
            rec = fh_->get_record(scan_->rid(), context_,is_parent_delete_);
            if (!rec)
            {
                scan_->next();
                continue;
            }
            // 检查记录是否符合条件
            if (check_Conditions(fed_conds_, rec))
                break;
            scan_->next();
        }

        rid_ = scan_->rid();
    }

    void nextTuple() override
    {
        scan_->next();

        std::unique_ptr<RmRecord> rec;
        while (!scan_->is_end())
        {
            // 获取第一个记录
            rec = fh_->get_record(scan_->rid(), context_,is_parent_delete_);
            if (!rec)
            {
                scan_->next();
                continue;
            }
            // 检查记录是否符合条件
            if (check_Conditions(fed_conds_, rec))
                break;
            scan_->next();
        }

        rid_ = scan_->rid();
    }

    std::unique_ptr<RmRecord> Next() override
    {
        // std::this_thread::sleep_for(std::chrono::milliseconds(10));
        return fh_->get_record(rid_, context_,is_parent_delete_);
        // return nullptr;
    }

    Rid &rid() override { return rid_; }

    const std::vector<ColMeta> &cols() const override
    {
        return cols_;
    };

    bool is_end() const override
    {
        return scan_->is_end();
    };

    size_t tupleLen() const override { return len_; }
    
};