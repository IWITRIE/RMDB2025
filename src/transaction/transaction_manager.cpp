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
Transaction * TransactionManager::begin(Transaction* txn, LogManager* log_manager) {
    // Todo:
    // 1. 判断传入事务参数是否为空指针
    // 2. 如果为空指针，创建新事务
    // 3. 把开始事务加入到全局事务表中
    // 4. 返回当前事务指针
    // 如果需要支持MVCC请在上述过程中添加代码
    if(txn != nullptr) return txn;
    // std::unique_lock<std::shared_mutex> lock(latch_);
    auto new_txn=new Transaction(next_txn_id_);
    new_txn = new Transaction(next_txn_id_);
    txn_map[next_txn_id_] = new_txn;
    new_txn->set_start_ts(next_timestamp_);
    next_txn_id_++;
    next_timestamp_++;
    BeginLogRecord log_record(new_txn->get_transaction_id());
    log_record.prev_lsn_ = new_txn->get_prev_lsn();
    lsn_t curr_lsn = log_manager->add_log_to_buffer(&log_record);
    new_txn->set_prev_lsn(curr_lsn);
    new_txn->set_state(TransactionState::DEFAULT);
    return new_txn;
    //return nullptr;
}

/**
 * HQZ:这里实现COMMIT的方法，实现将COMMIT的写事务放入
 */
/**
 * @description: 事务的提交方法
 * @param {Transaction*} txn 需要提交的事务
 * @param {LogManager*} log_manager 日志管理器指针
 */
void TransactionManager::commit(Transaction* txn, LogManager* log_manager) {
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
    for(auto itor = txn->get_write_set()->begin(); itor != txn->get_write_set()->end();){
        delete *itor;
        itor = txn->get_write_set()->erase(itor);
    }
    for(auto itor = txn->get_lock_set()->begin(); itor != txn->get_lock_set()->end();)
    {
        lock_manager_->unlock(txn, *itor);
        itor = txn->get_lock_set()->erase(itor);
    }
    log_manager->flush_log_to_disk();
    txn->set_state(TransactionState::COMMITTED);
    
}

/**
 * HQZ: 这里实现的是对事务的回滚 DONE
 * @description: 事务的终止（回滚）方法
 * @param {Transaction *} txn 需要回滚的事务
 * @param {LogManager} *log_manager 日志管理器指针
 */
void TransactionManager::abort(Transaction * txn, LogManager *log_manager) {
    // Todo:
    // 1. 回滚所有写操作
    // 2. 释放所有锁
    // 3. 清空事务相关资源，eg.锁集
    // 4. 把事务日志刷入磁盘中
    // 5. 更新事务状态
    // 如果需要支持MVCC请在上述过程中添加代码
    
    // 1. 创建abort日志记录 并且实现创建上下文
    AbortLogRecord abort_log(txn->get_transaction_id());
    abort_log.prev_lsn_ = txn->get_prev_lsn();
    lsn_t current_lsn = log_manager->add_log_to_buffer(&abort_log);
    txn->set_prev_lsn(current_lsn);
    //创建上下文
    Context context(lock_manager_, log_manager, txn);
    auto write_set = txn->get_write_set();
    // 2.执行回滚
    while(!write_set->empty()){
        WriteRecord* write_record = write_set->back();
        write_set->pop_back();
        // 获取表的信息
        std::string& table_name = write_record->GetTableName();
        TabMeta& table = sm_manager_->db_.get_table(table_name);
        RmFileHandle* file_handle = sm_manager_->fhs_.at(table_name).get();
        WType operation_type = write_record->GetWriteType();
        // 处理删除操作：需要重新插入记录？？？
        if (operation_type == WType::DELETE_TUPLE) {
            file_handle->insert_record(write_record->GetRid(), write_record->GetRecord().data);
        }
        for (auto& index : table.indexes) {
            // 获取索引句柄
            auto index_handle = sm_manager_->ihs_.at(
                sm_manager_->get_ix_manager()->get_index_name(table_name, index.cols)
            ).get();
            // 准备索引键
            char* key = new char[table.get_col_total_len()];
            int offset = 0;
            char* record = write_record->GetRecord().data;
            std::unique_ptr<RmRecord> rec;
            // 对于插入和更新操作，需要获取当前记录
            if (operation_type == WType::INSERT_TUPLE || operation_type == WType::UPDATE_TUPLE) {
                rec = file_handle->get_record(write_record->GetRid(), &context);
                record = rec->data;
            }
            // 构建索引键
            for (size_t j = 0; j < (size_t)index.col_num; ++j) {
                memcpy(key + offset, record + index.cols[j].offset, index.cols[j].len);
                offset += index.cols[j].len;
            }
            // 处理不同操作类型的索引回滚
            switch (operation_type) {
                case WType::INSERT_TUPLE:
                    // 撤销插入：删除索引条目
                    index_handle->delete_entry(key, txn);
                    break;
                case WType::DELETE_TUPLE:
                    // 撤销删除：插入索引条目
                    index_handle->insert_entry(key, write_record->GetRid(), txn);
                    break;
                case WType::UPDATE_TUPLE: {
                    // 撤销更新：删除新键，插入旧键
                    index_handle->delete_entry(key, txn);
                    // 处理旧键
                    char* old_key = new char[table.get_col_total_len()];
                    char* old_record = write_record->GetRecord().data;
                    int old_offset = 0;
                    for (size_t j = 0; j < (size_t)index.col_num; ++j) {
                        memcpy(old_key + old_offset, old_record + index.cols[j].offset, index.cols[j].len);
                        old_offset += index.cols[j].len;
                    }
                    index_handle->insert_entry(old_key, write_record->GetRid(), txn);
                    delete[] old_key;
                    break;
                }
                default:
                    break;
            }
            // 释放索引键内存
            delete[] key;
        }
        switch (operation_type) {
            case WType::INSERT_TUPLE:
                // 撤销插入：删除记录
                file_handle->delete_record(write_record->GetRid(), nullptr);
                break;
                
            case WType::UPDATE_TUPLE:
                // 撤销更新：恢复原记录
                file_handle->update_record(write_record->GetRid(), write_record->GetRecord().data, nullptr);
                break;
                
            default:
                break;
        }
        // 释放写记录
        delete write_record;
    }
    // 3. 释放所有的锁
    for (auto it = txn->get_lock_set()->begin(); it != txn->get_lock_set()->end();) {
        lock_manager_->unlock(txn, *it);
        it = txn->get_lock_set()->erase(it);
    }
    // 4. 刷入磁盘
    log_manager->flush_log_to_disk();
    //5. 更新事务
    txn->set_state(TransactionState::ABORTED);
}