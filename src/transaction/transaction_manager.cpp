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
    
    auto new_txn = new Transaction(next_txn_id_);
    txn_map[next_txn_id_.load()] = new_txn;
    new_txn->set_state(TransactionState::DEFAULT);
    
    // MVCC: 设置读时间戳为最后一次提交的时间戳
    if (concurrency_mode_ == ConcurrencyMode::MVCC) {
        new_txn->set_start_ts(last_commit_ts_.load());
        new_txn->set_read_ts(last_commit_ts_.load());
        // 添加事务到水位线追踪
        running_txns_.AddTxn(new_txn->get_read_ts());
    } else {
        new_txn->set_start_ts(next_timestamp_);
        next_timestamp_.fetch_add(1);
    }
    
    next_txn_id_.fetch_add(1);
    
    BeginLogRecord log_record(new_txn->get_transaction_id());
    log_record.prev_lsn_ = new_txn->get_prev_lsn();
    lsn_t curr_lsn = log_manager->add_log_to_buffer(&log_record);
    new_txn->set_prev_lsn(curr_lsn);

    return new_txn;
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

    if (concurrency_mode_ == ConcurrencyMode::MVCC) {
        // MVCC: 分配提交时间戳
        timestamp_t commit_ts = next_timestamp_.fetch_add(1);
        txn->set_commit_ts(commit_ts);
        last_commit_ts_ = commit_ts;
        
        // 从水位线中移除事务
        running_txns_.RemoveTxn(txn->get_read_ts());
        running_txns_.UpdateCommitTs(commit_ts);
        
        auto undo_log_num=txn->GetUndoLogNum();
        // 标记所有版本链中的in_progress_为false
        for (size_t i=0;i<undo_log_num;++i) {
            auto log=txn->GetUndoLog(i);
            log.ts_ = commit_ts;
        }
    } else {
        // 2PL: 释放所有锁
        for (auto itor = txn->get_lock_set()->begin(); itor != txn->get_lock_set()->end();) {
            lock_manager_->unlock(txn, *itor);
            itor = txn->get_lock_set()->erase(itor);
        }
    }
    
    // 清理写集
    for (auto itor = txn->get_write_set()->begin(); itor != txn->get_write_set()->end();) {
        delete *itor;
        itor = txn->get_write_set()->erase(itor);
    }
    //刷磁盘
    log_manager->flush_log_to_disk();
    txn->set_state(TransactionState::COMMITTED);
}

/**
 * HQZ: 这里实现的是对事务的回滚 DONE
 * @description: 事务的终止（回滚）方法
 * @param {Transaction *} txn 需要回滚的事务
 * @param {LogManager} *log_manager 日志管理器指针
 */
void TransactionManager::abort(Transaction *txn, LogManager *log_manager)
{
    // 创建abort日志记录
    AbortLogRecord abort_log(txn->get_transaction_id());
    abort_log.prev_lsn_ = txn->get_prev_lsn();
    lsn_t current_lsn = log_manager->add_log_to_buffer(&abort_log);
    txn->set_prev_lsn(current_lsn);

    // 创建上下文
    Context context(lock_manager_, log_manager, txn);
    
    if (concurrency_mode_ == ConcurrencyMode::MVCC) {
        // MVCC: 从水位线中移除事务
        running_txns_.RemoveTxn(txn->get_read_ts());
        
        // 处理写集中的操作
        auto write_set = txn->get_write_set();
        for (auto it = write_set->rbegin(); it != write_set->rend(); ++it) {
            WriteRecord *write_record = *it;
            
            // 根据写操作类型进行回滚
            switch (write_record->GetWriteType()) {
                case WType::INSERT_TUPLE: {
                    // 回滚插入：删除记录和索引
                    sm_manager_->rollback_insert(write_record->GetTableName(), write_record->GetRid(), &context);
                    break;
                }
                default:
                    // 其他类型的写操作在UndoLog中处理
                    break;
            }
        }
        
        // 回滚所有版本链（处理更新和删除）
        for (size_t i = 0; i < txn->GetUndoLogNum(); i++) {
            UndoLog log = txn->GetUndoLog(i);
            // TODO 删除和更新回滚操作
            

        }
        // 清空写集
        for (auto itor = txn->get_write_set()->begin(); itor != txn->get_write_set()->end();) {
            delete *itor;
            itor = txn->get_write_set()->erase(itor);
        }
    } else {
        // 2PL: 回滚所有写操作
        auto write_set = txn->get_write_set();
        while (!write_set->empty()) {
            WriteRecord *write_record = write_set->back();
            sm_manager_->rollback(write_record, &context);
            write_set->pop_back();
            delete write_record;
        }
        
        // 释放所有锁
        for (auto it = txn->get_lock_set()->begin(); it != txn->get_lock_set()->end();) {
            lock_manager_->unlock(txn, *it);
            it = txn->get_lock_set()->erase(it);
        }
    }

    // 刷入磁盘并更新事务状态
    log_manager->flush_log_to_disk();
    txn->set_state(TransactionState::ABORTED);
}

/**
 * @description: 创建静态检查点
 * 1.创造：收集正在活动的事务，并将其写入日志中
 *
 */
void TransactionManager::static_checkpoint(Context *context, SmManager *sm_manager)
{
    //??怎么上锁
    // std::unique_lock<std::mutex> lock(latch_);
    // 1。 先收集活动事务
    std::unordered_map<txn_id_t, Transaction *> txn_map_ac = {};
    for (const auto &[txn_id, txn_ptr] : txn_map)
    {
        if (txn_ptr && txn_ptr->get_state() != TransactionState::COMMITTED &&
            txn_ptr->get_state() != TransactionState::ABORTED)
        {
            txn_map_ac[txn_id] = txn_ptr;
        }
    }
    
    // 2. 等待所有活动事务完成
    while (true)
    {
        bool all_done = true;
        for (const auto &[txn_id, txn_ptr] : txn_map_ac)
        {
            Transaction *const real_txn_ptr = txn_map[txn_id];
            if (real_txn_ptr && real_txn_ptr->get_state() != TransactionState::COMMITTED &&
                real_txn_ptr->get_state() != TransactionState::ABORTED)
            {
                all_done = false;
                break;
            }
        }
        if (all_done)
            break;
        // 可以适当sleep防止忙等
        // std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    
    // 全部活动事务完成，此时都在脏页上，数据还没刷盘（刷盘操作不必须！）
    //  刷所有脏页
    sm_manager->flush_database();
    
    // 3. 写入静态检查点日志
    StaticCKPTLogRecord ckpt_log;
    lsn_t lsn = context->log_mgr_->add_log_to_buffer(&ckpt_log);
    context->log_mgr_->flush_log_to_disk();
}