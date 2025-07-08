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
    for (auto itor = txn->get_lock_set()->begin(); itor != txn->get_lock_set()->end();)
    {
        lock_manager_->unlock(txn, *itor);
        itor = txn->get_lock_set()->erase(itor);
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
        
        // 处理写集中的操作（包括插入）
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
            // TODO 回滚操作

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
 * HQZ: 更新一个撤销链接，该链接将表堆元组与第一个撤销日志连接起来
 *
 * 实现步骤如下：
 * 1. 检查当前并发控制模式是否为MVCC，如果不是则直接返回false。
 * 2. 通过共享锁获取version_info_，查找对应page_no的PageVersionInfo。
 *    - 如果没有找到，释放共享锁，升级为独占锁并新建PageVersionInfo。
 * 3. 获取对应页面的PageVersionInfo后，释放全局锁，进入该页面的独占锁保护区。
 * 4. 查找该页面下slot_no对应的版本链：
 *    - 如果不存在，先调用check回调（参数为nullopt），如不通过则返回false。
 *      如果prev_link有值，则新建一个VersionUndoLink并插入prev_version_。
 *      返回true。
 *    - 如果存在，先调用check回调（参数为当前prev_），如不通过则返回false。
 *      如果prev_link有值，则更新prev_和in_progress_；否则删除该slot的版本链。
 * 5. 返回true表示更新成功。
 */
bool TransactionManager::UpdateUndoLink(Rid rid, std::optional<UndoLink> prev_link,
                                       std::function<bool(std::optional<UndoLink>)> &&check) {
    if (concurrency_mode_ != ConcurrencyMode::MVCC) {
        return false;
    }
    
    // 获取页面信息
    std::shared_lock<std::shared_mutex> guard(version_info_mutex_);
    auto it = version_info_.find(rid.page_no);
    if (it == version_info_.end()) {
        guard.unlock();
        std::unique_lock<std::shared_mutex> write_guard(version_info_mutex_);
        version_info_[rid.page_no] = std::make_shared<PageVersionInfo>();
        it = version_info_.find(rid.page_no);
    }
    
    auto page_info = it->second;
    guard.unlock();
    
    // 更新撤销链接
    std::unique_lock<std::shared_mutex> page_guard(page_info->mutex_);
    auto slot_it = page_info->prev_version_.find(rid.slot_no);
    if (slot_it == page_info->prev_version_.end()) {
        if (check && !check(std::nullopt)) {
            return false;
        }
        if (prev_link.has_value()) {
            page_info->prev_version_[rid.slot_no] = VersionUndoLink{*prev_link, true};
        }
        return true;
    }
    
    if (check && !check(std::make_optional(slot_it->second.prev_))) {
        return false;
    }
    
    if (prev_link.has_value()) {
        slot_it->second.prev_ = *prev_link;
        slot_it->second.in_progress_ = true;
    } else {
        page_info->prev_version_.erase(slot_it);
    }
    
    return true;
}

/**
 * @brief 更新一个版本链接，该链接将表堆元组与第一个撤销日志连接起来
 */
bool TransactionManager::UpdateVersionLink(Rid rid, std::optional<VersionUndoLink> prev_version,
                                          std::function<bool(std::optional<VersionUndoLink>)> &&check) {
    if (concurrency_mode_ != ConcurrencyMode::MVCC) {
        return false;
    }
    
    // 获取页面信息
    std::shared_lock<std::shared_mutex> guard(version_info_mutex_);
    auto it = version_info_.find(rid.page_no);
    if (it == version_info_.end()) {
        guard.unlock();
        std::unique_lock<std::shared_mutex> write_guard(version_info_mutex_);
        version_info_[rid.page_no] = std::make_shared<PageVersionInfo>();
        it = version_info_.find(rid.page_no);
    }
    
    auto page_info = it->second;
    guard.unlock();
    
    // 更新版本链接
    std::unique_lock<std::shared_mutex> page_guard(page_info->mutex_);
    auto slot_it = page_info->prev_version_.find(rid.slot_no);
    if (slot_it == page_info->prev_version_.end()) {
        if (check && !check(std::nullopt)) {
            return false;
        }
        if (prev_version.has_value()) {
            page_info->prev_version_[rid.slot_no] = *prev_version;
        }
        return true;
    }
    
    if (check && !check(std::make_optional(slot_it->second))) {
        return false;
    }
    
    if (prev_version.has_value()) {
        slot_it->second = *prev_version;
    } else {
        page_info->prev_version_.erase(slot_it);
    }
    
    return true;
}

/**
 * @brief 获取表堆元组的第一个撤销日志
 */
std::optional<UndoLink> TransactionManager::GetUndoLink(Rid rid) {
    if (concurrency_mode_ != ConcurrencyMode::MVCC) {
        return std::nullopt;
    }
    
    std::shared_lock<std::shared_mutex> guard(version_info_mutex_);
    auto it = version_info_.find(rid.page_no);
    if (it == version_info_.end()) {
        return std::nullopt;
    }
    
    auto page_info = it->second;
    std::shared_lock<std::shared_mutex> page_guard(page_info->mutex_);
    auto slot_it = page_info->prev_version_.find(rid.slot_no);
    if (slot_it == page_info->prev_version_.end()) {
        return std::nullopt;
    }
    
    return slot_it->second.prev_;
}

/**
 * @brief 获取表堆元组的第一个版本链接
 */
std::optional<VersionUndoLink> TransactionManager::GetVersionLink(Rid rid) {
    if (concurrency_mode_ != ConcurrencyMode::MVCC) {
        return std::nullopt;
    }
    
    std::shared_lock<std::shared_mutex> guard(version_info_mutex_);
    auto it = version_info_.find(rid.page_no);
    if (it == version_info_.end()) {
        return std::nullopt;
    }
    
    auto page_info = it->second;
    std::shared_lock<std::shared_mutex> page_guard(page_info->mutex_);
    auto slot_it = page_info->prev_version_.find(rid.slot_no);
    if (slot_it == page_info->prev_version_.end()) {
        return std::nullopt;
    }
    
    return slot_it->second;
}

/**
 * @brief 访问事务撤销日志缓冲区并获取撤销日志
 */
std::optional<UndoLog> TransactionManager::GetUndoLogOptional(UndoLink link) {
    if (concurrency_mode_ != ConcurrencyMode::MVCC) {
        return std::nullopt;
    }
    
    std::unique_lock<std::mutex> lock(latch_);
    auto txn_it = txn_map.find(link.prev_txn_);
    if (txn_it == txn_map.end()) {
        return std::nullopt;
    }
    
    Transaction* txn = txn_it->second;
    lock.unlock();
    
    if (link.prev_log_idx_ >= static_cast<int>(txn->GetUndoLogNum())) {
        return std::nullopt;
    }
    
    return txn->GetUndoLog(link.prev_log_idx_);
}

/**
 * @brief 访问事务撤销日志缓冲区并获取撤销日志
 */
UndoLog TransactionManager::GetUndoLog(UndoLink link) {
    auto log_opt = GetUndoLogOptional(link);
    if (!log_opt.has_value()) {
        throw std::runtime_error("Failed to get undo log");
    }
    return *log_opt;
}

/**
 * @brief 获取系统中的最低读时间戳
 */
timestamp_t TransactionManager::GetWatermark() {
    if (concurrency_mode_ != ConcurrencyMode::MVCC) {
        return 0;
    }
    
    return running_txns_.GetWatermark();
}

/**
 * @brief 垃圾回收
 */
void TransactionManager::GarbageCollection() {
    if (concurrency_mode_ != ConcurrencyMode::MVCC) {
        return;
    }
    
    timestamp_t watermark = GetWatermark();
    
    // 清理版本信息
    std::unique_lock<std::shared_mutex> guard(version_info_mutex_);
    for (auto it = version_info_.begin(); it != version_info_.end();) {
        auto page_info = it->second;
        std::unique_lock<std::shared_mutex> page_guard(page_info->mutex_);
        
        for (auto slot_it = page_info->prev_version_.begin(); slot_it != page_info->prev_version_.end();) {
            // 获取版本链中最早的时间戳
            UndoLink link = slot_it->second.prev_;
            bool can_remove = false;
            
            while (link.IsValid()) {
                auto log_opt = GetUndoLogOptional(link);
                if (!log_opt.has_value()) {
                    break;
                }
                
                UndoLog log = *log_opt;
                if (log.ts_ <= watermark) {
                    can_remove = true;
                    break;
                }
                
                link = log.prev_version_;
            }
            
            if (can_remove) {
                slot_it = page_info->prev_version_.erase(slot_it);
            } else {
                ++slot_it;
            }
        }
        
        if (page_info->prev_version_.empty()) {
            it = version_info_.erase(it);
        } else {
            ++it;
        }
    }
}
