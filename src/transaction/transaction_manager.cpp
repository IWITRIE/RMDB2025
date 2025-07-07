/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "transaction_manager.h"
#include "record/rm_file_handle.h"
#include "system/sm_manager.h"

std::unordered_map<txn_id_t, Transaction *> TransactionManager::txn_map = {};

/**
 * @description: 事务的开始方法
 * @return {Transaction*} 开始事务的指针
 * @param {Transaction*} txn 事务指针，空指针代表需要创建新事务，否则开始已有事务
 * @param {LogManager*} log_manager 日志管理器指针
 */
Transaction *TransactionManager::begin(Transaction *txn, LogManager *log_manager)
{
    // Todo:
    // 1. 判断传入事务参数是否为空指针
    // 2. 如果为空指针，创建新事务
    // 3. 把开始事务加入到全局事务表中
    // 4. 返回当前事务指针
    // 如果需要支持MVCC请在上述过程中添加代码
    std::scoped_lock lock(latch_);
    if (txn != nullptr)
        return txn;
    // std::unique_lock<std::shared_mutex> lock(latch_);
    auto new_txn = new Transaction(next_txn_id_);
    // new_txn = new Transaction(next_txn_id_);
    txn_map[next_txn_id_.load()] = new_txn;
    new_txn->set_state(TransactionState::DEFAULT);
    new_txn->set_start_ts(next_timestamp_);
    next_txn_id_.fetch_add(1);
    next_timestamp_.fetch_add(1);
    BeginLogRecord log_record(new_txn->get_transaction_id());
    log_record.prev_lsn_ = new_txn->get_prev_lsn();
    lsn_t curr_lsn = log_manager->add_log_to_buffer(&log_record);
    new_txn->set_prev_lsn(curr_lsn);
    
    return new_txn;
    // return nullptr;
}

/**
 * HQZ:这里实现COMMIT的方法，实现将COMMIT的写事务放入
 */
/**
 * @description: 事务的提交方法
 * @param {Transaction*} txn 需要提交的事务
 * @param {LogManager*} log_manager 日志管理器指针
 */
void TransactionManager::commit(Transaction *txn, LogManager *log_manager)
{
    // Todo:
    // 1. 如果存在未提交的写操作，提交所有的写操作
    // 2. 释放所有锁
    // 3. 释放事务相关资源，eg.锁集
    // 4. 把事务日志刷入磁盘中
    // 5. 更新事务状态
    // 如果需要支持MVCC请在上述过程中添加代码

    /**
     * HQZ: 这里是将日志记录刷到buffer上
     */
    CommitLogRecord log_record(txn->get_transaction_id());
    log_record.prev_lsn_ = txn->get_prev_lsn();
    auto curr_lsn = log_manager->add_log_to_buffer(&log_record);
    txn->set_prev_lsn(curr_lsn);


    for (auto itor = txn->get_write_set()->begin(); itor != txn->get_write_set()->end();)
    {
        delete *itor;
        itor = txn->get_write_set()->erase(itor);
    }
    for (auto itor = txn->get_lock_set()->begin(); itor != txn->get_lock_set()->end();)
    {
        lock_manager_->unlock(txn, *itor);
        itor = txn->get_lock_set()->erase(itor);
    }
    log_manager->flush_log_to_disk();
    txn->set_state(TransactionState::COMMITTED);
    // txn_map.erase(txn->get_transaction_id());
}

/**
 * HQZ: 这里实现的是对事务的回滚 DONE
 * @description: 事务的终止（回滚）方法
 * @param {Transaction *} txn 需要回滚的事务
 * @param {LogManager} *log_manager 日志管理器指针
 */
void TransactionManager::abort(Transaction *txn, LogManager *log_manager)
{
    // 1. 创建abort日志记录
    AbortLogRecord abort_log(txn->get_transaction_id());
    abort_log.prev_lsn_ = txn->get_prev_lsn();
    lsn_t current_lsn = log_manager->add_log_to_buffer(&abort_log);
    txn->set_prev_lsn(current_lsn);

    // 创建上下文
    Context context(lock_manager_, log_manager, txn);
    auto write_set = txn->get_write_set();

    // 2. 回滚所有写操作
    while (!write_set->empty())
    {
        WriteRecord *write_record = write_set->back();
        
        sm_manager_->rollback(write_record, &context);
        write_set->pop_back();
        delete write_record;
        // std::string &table_name = write_record->GetTableName();
        // TabMeta &table = sm_manager_->db_.get_table(table_name);
        // RmFileHandle *file_handle = sm_manager_->fhs_.at(table_name).get();
        // WType operation_type = write_record->GetWriteType();
        // auto old_rec = write_record->GetRecord();

        // // 先处理删除操作的表数据恢复
        // if (operation_type == WType::DELETE_TUPLE)
        // {
        //     file_handle->insert_record(write_record->GetRid(), write_record->GetRecord().data);
        // }

        // // 处理索引回滚
        // for (auto &index : table.indexes)
        // {
        //     auto index_handle = sm_manager_->ihs_.at(
        //                                              sm_manager_->get_ix_manager()->get_index_name(table_name, index.cols))
        //                             .get();

        //     char *key = new char[index.col_tot_len];

        //     switch (operation_type)
        //     {
        //     case WType::INSERT_TUPLE:
        //     {
        //         // 撤销插入：删除索引条目
        //         auto current_rec = file_handle->get_record(write_record->GetRid(), &context);
        //         int offset = 0;
        //         for (size_t j = 0; j < (size_t)index.col_num; ++j)
        //         {
        //             memcpy(key + offset, current_rec->data + index.cols[j].offset, index.cols[j].len);
        //             offset += index.cols[j].len;
        //         }
        //         index_handle->delete_entry(key, txn);
        //         break;
        //     }

        //     case WType::DELETE_TUPLE:
        //     {
        //         // 撤销删除：插入索引条目
        //         int offset = 0;
        //         for (size_t j = 0; j < (size_t)index.col_num; ++j)
        //         {
        //             memcpy(key + offset, write_record->GetRecord().data + index.cols[j].offset, index.cols[j].len);
        //             offset += index.cols[j].len;
        //         }
        //         index_handle->insert_entry(key, write_record->GetRid(), txn);
        //         break;
        //     }

        //     case WType::UPDATE_TUPLE:
        //     {
        //         // 撤销更新：删除新键，插入旧键
        //         // 首先反向undo更新
        //         auto current_rec = file_handle->get_record(write_record->GetRid(), &context);

        //         auto set_clauses_ = write_record->GetSetClauses();
        //         auto set_idxs_ = write_record->GetSetIdxs();
        //         int offset = 0;

        //         //    std::unique_ptr<RmRecord> old_rec(new RmRecord(*current_rec));
        //         //     for (size_t j = 0; j < (size_t)set_clauses_.size(); ++j)
        //         //     {
        //         //         auto &col = table.cols[set_idxs_[j]];
        //         //         auto &val = set_clauses_[j].rhs;
        //         //         memcpy(old_rec->data + col.offset, val.raw->data, col.len);
        //         //     }
        //         auto old_rec = write_record->GetRecord();
        //         // file_handle->update_record(write_record->GetRid(), old_rec.data, nullptr);

        //         index_handle->delete_entry(key, txn);

        //         // 插入原来更新前的记录，注意old_rec的传入
        //         char *old_key = new char[index.col_tot_len];
        //         offset = 0;
        //         for (size_t j = 0; j < (size_t)index.col_num; ++j)
        //         {
        //             memcpy(old_key + offset, old_rec.data + index.cols[j].offset, index.cols[j].len);
        //             offset += index.cols[j].len;
        //         }
        //         index_handle->insert_entry(old_key, write_record->GetRid(), txn);
        //         delete[] old_key;

        //         break;
        //     }
        //     }

        //     delete[] key;
        // }

        // // 最后处理表数据
        // switch (operation_type)
        // {
        // case WType::INSERT_TUPLE:
        //     file_handle->delete_record(write_record->GetRid(), nullptr);
        //     break;
        // case WType::UPDATE_TUPLE:
        //     file_handle->update_record(write_record->GetRid(), old_rec.data, nullptr);
        //     break;
        // case WType::DELETE_TUPLE:
        //     // 已在前面处理
        //     break;
        // }
        // log_manager->flush_log_to_disk();
        // txn->set_state(TransactionState::ABORTED);
        // delete write_record;
    }

    // 3. 释放所有锁
    for (auto it = txn->get_lock_set()->begin(); it != txn->get_lock_set()->end();)
    {
        lock_manager_->unlock(txn, *it);
        it = txn->get_lock_set()->erase(it);
    }

    // 4. 刷入磁盘并更新事务状态
    log_manager->flush_log_to_disk();
    txn->set_state(TransactionState::ABORTED);
}