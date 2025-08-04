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
        if(!fh_)
        {
            throw TableNotFoundError(tab_name);
        }
        conds_ = conds;
        rids_ = rids;
        context_ = context;

        for (auto &cond : conds_)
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

    /**
     * 思路
     */
    std::unique_ptr<RmRecord> Next() override
    {
        // 获取表级排它锁
        context_->lock_mgr_->lock_exclusive_on_table(context_->txn_, fh_->GetFd());

        for (auto &rid : rids_)
        {
            // 获取记录
            auto pos = fh_->get_record(rid, context_,true);
            if (!pos)
                continue;
            auto &rec = *pos;
            /**
             * HQZ: 这里好像要改一下，如果abort的话不应该写入修改日志
             */
            // 写入日志
            DeleteLogRecord delete_log_rec(context_->txn_->get_transaction_id(), rec, rid, tab_name_);
            delete_log_rec.prev_lsn_ = context_->txn_->get_prev_lsn();
            lsn_t lsn = context_->log_mgr_->add_log_to_buffer(&delete_log_rec);
            context_->txn_->set_prev_lsn(lsn);
            // 设置页头lsn？？？
            fh_->set_page_lsn(rid.page_no, lsn);

            // TODO: 检查begin()中是否需要函数，考虑极端情况
            // 记录事务信息
            TransactionRecord(context_->txn_, rid, tab_name_, rec);

            // Delete related indices
            // 删除相关的索引
            // if(!context_ || !context_->txn_ || !context_->txn_mgr_ || context_->txn_mgr_->get_concurrency_mode() != ConcurrencyMode::MVCC) {
                for (auto &index : tab_.indexes)
                {
                    auto &index_handle = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols));
                    char *key = new char[index.col_tot_len];
                    int offset = 0;
                    for (int j = 0; j < index.col_num; j++)
                    {
                        int len = index.cols.at(j).len;
                        memcpy(key + offset, rec.data + index.cols.at(j).offset, len);
                        offset += len;
                    }
                    bool success = index_handle->delete_entry(key, context_->txn_);
                    delete[] key;
                    if (!success)
                    {
                        // TODO:这里以后要考虑如果不成功的话数据一致性的问题
                        throw ExecutionException("DeleteExecutor: Failed to delete entry from index ");
                    }
                }
            // }
            // Delete record
            // 删除记录
            fh_->delete_record(rid, context_,&conds_);
        }

        return nullptr;
    }

    Rid &rid() override { return _abstract_rid; }

    // 实现删除记录的事务记录，向wrtie_set中添加记录
    void TransactionRecord(Transaction *txn, Rid rid, std::string tab_name, RmRecord record)
    {
        if (!txn)
            return;
        // if (txn->get_txn_mode()) // 获取当前事务的模式，如果是事务模式，则添加记录
        {
            auto write_record = new WriteRecord(WType::DELETE_TUPLE, tab_name, rid, record);
            txn->append_write_record(write_record);
        }
    }
};