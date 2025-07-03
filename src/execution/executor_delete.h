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

class DeleteExecutor : public AbstractExecutor
{
private:
    TabMeta tab_;                  // 表的元数据
    std::vector<Condition> conds_; // delete的条件
    RmFileHandle *fh_;             // 表的数据文件句柄
    std::vector<Rid> rids_;        // 需要删除的记录的位置
    std::string tab_name_;         // 表名称
    SmManager *sm_manager_;

public:
    DeleteExecutor(SmManager *sm_manager, const std::string &tab_name,
                   std::vector<Condition> conds,
                   std::vector<Rid> rids, Context *context)
    {
        sm_manager_ = sm_manager;
        tab_name_ = tab_name;
        tab_ = sm_manager_->db_.get_table(tab_name);
        fh_ = sm_manager_->fhs_.at(tab_name).get();
        conds_ = conds;
        rids_ = rids;
        context_ = context;
    }

    std::unique_ptr<RmRecord> Next() override
    {
        // 获取表级排它锁
        context_->lock_mgr_->lock_exclusive_on_table(context_->txn_, fh_->GetFd());
        for (auto &rid : rids_)
        {
            auto pos = fh_->get_record(rid, context_);
            auto &rec = *pos;
            // TODO: 检查begin()中是否需要函数，考虑极端情况
            // 记录事务信息
            TransactionRecord(context_->txn_, rid, tab_name_, rec);
            // Delete related indices
            for (auto &index : tab_.indexes)
            {
                auto &index_handle = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols));
                char key[index.col_tot_len];
                int offset = 0;
                for (size_t j = 0; j < index.col_num; j++)
                {
                    memcpy(key + offset, rec.data + index.cols.at(j).offset, index.cols.at(j).len);
                    offset += index.cols.at(j).len;
                }
                index_handle->delete_entry(key, context_->txn_);
            }
            // Delete record
            fh_->delete_record(rid, context_);
            // 记录事务信息
            // auto write_record =WriteRecord(WType::DELETE_TUPLE,tab_name_,rid,rec);
            // context_->txn_->append_write_record(write_record);
            // //记录日志
            // DeleteLogRecord log_record(context_->txn_->get_transaction_id(),rec,rid,tab_name_);
            // context_->log_mgr_->add_log_to_buffer(&log_record);
        }

        return nullptr;
    }

    Rid &rid() override { return _abstract_rid; }

    // 实现删除记录的事务记录，向wrtie_set中添加记录
    void TransactionRecord(Transaction *txn, Rid rid, std::string tab_name, RmRecord record)
    {
        if (!txn)
            return;
        if (txn->get_txn_mode()) // 获取当前事务的模式，如果是事务模式，则添加记录
        {
            auto write_record = new WriteRecord(WType::DELETE_TUPLE, tab_name, rid, record);
            txn->append_write_record(write_record);
        }
    }
};