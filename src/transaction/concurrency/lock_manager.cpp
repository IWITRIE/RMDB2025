/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "lock_manager.h"

/**
 * @description: 申请行级共享锁
 * @return {bool} 加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {Rid&} rid 加锁的目标记录ID
 * @param {int} tab_fd 记录所在的表的fd
 *
 * 要实现的步骤：
 * 1. 检查事务状态是否允许加锁（两段锁协议SS2PL），不允许则直接返回false。
 * 2. 构造锁的唯一标识LockDataId，并加锁保护全局锁表，查找或创建对应的加锁队列。
 * 3. 检查当前事务是否已经持有该锁，若已持有直接返回true。
 * 4. 检查加锁队列当前的group lock mode，如果存在冲突（如已有排他锁X），则根据wait-die等策略等待或处理死锁。
 * 5. 若无冲突，则创建共享锁请求，设置为已授予，并加入加锁队列。
 * 6. 更新加锁队列的group lock mode为S，并将锁加入事务的锁集合。
 * 7. 返回true表示加锁成功。
 */
bool LockManager::lock_shared_on_record(Transaction* txn, const Rid& rid, int tab_fd) {
    //1. 检查事务状态是否允许加锁（两段锁协议SS2PL），不允许则直接返回false。
    if(!check_txn_ss2pl_lock(txn))
        return false;
    //2. 构造锁的唯一标识LockDataId，并加锁保护全局锁表，查找或创建对应的加锁队列。
    LockDataId load_data_id(tab_fd, rid, LockDataType::RECORD);
    std::unique_lock<std::mutex> lock(latch_);
    auto it = lock_table_.find(load_data_id);
    if(it==lock_table_.end()){
        // HQZ:这里不能直接赋值，因为不能使用copy construct 函数
        lock_table_.emplace(
            std::piecewise_construct,
            std::forward_as_tuple(load_data_id),
            std::forward_as_tuple()
        );
        it = lock_table_.find(load_data_id); // 插入后需要重新获取迭代器
    }
    auto &request_queue = it->second;
    //3. 检查当前事务是否已经持有该锁，若已持有直接返回true。
    for(auto& request:request_queue.request_queue_){
        if(request.txn_id_ == txn->get_transaction_id()){
            return true;
        }
    }
    //4. 检查加锁队列当前的group lock mode，如果存在冲突（如已有排他锁X），则根据wait-die等策略等待或处理死锁。
    if(request_queue.group_lock_mode_ == GroupLockMode::X){
        // HQZ: 这里需要实现wait-die算法
        // TODO:
    }
    //5. 若无冲突，则创建共享锁请求，设置为已授予，并加入加锁队列。
    LockRequest lock_request(txn->get_transaction_id(), LockMode::SHARED);
    lock_request.granted_ = true;
    request_queue.request_queue_.push_back(lock_request);
    //6. 更新加锁队列的group lock mode为S，并将锁加入事务的锁集合。
    request_queue.group_lock_mode_ = GroupLockMode::S;
    txn->get_lock_set()->insert(load_data_id);
    //7. 返回true 表示加锁成功
    return true;
}

/**
 * @description: 申请行级排他锁
 * @return {bool} 加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {Rid&} rid 加锁的目标记录ID
 * @param {int} tab_fd 记录所在的表的fd
 *
 * 要实现的东西：
 * 1. 检查事务状态是否允许加锁（两段锁协议SS2PL），不允许则直接返回false。
 * 2. 构造锁的唯一标识LockDataId，并加锁保护全局锁表，查找或创建对应的加锁队列。
 * 3. 检查当前事务是否已经持有该锁：
 *    - 如果已持有排他锁（EXCLUSIVE），直接返回true。
 *    - 如果已持有共享锁（SHARED），尝试升级为排他锁（X），若队列中只有当前事务则可直接升级，否则根据wait-die策略等待或处理死锁。
 * 4. 检查加锁队列当前的group lock mode，如果存在冲突（如已有其他锁），则根据wait-die等策略等待或处理死锁。
 * 5. 若无冲突，则创建排他锁请求，设置为已授予，并加入加锁队列。
 * 6. 更新加锁队列的group lock mode为X，并将锁加入事务的锁集合。
 * 7. 返回true表示加锁成功。
 */
bool LockManager::lock_exclusive_on_record(Transaction* txn, const Rid& rid, int tab_fd) {
    //1. 检查事务状态是否允许加锁（两段锁协议SS2PL），不允许则直接返回false。
    if(!check_txn_ss2pl_lock(txn))
        return false;
    //2. 构造锁的唯一标识LockDataId，并加锁保护全局锁表，查找或创建对应的加锁队列。
    LockDataId load_data_id(tab_fd, rid, LockDataType::RECORD);
    std::unique_lock<std::mutex> lock(latch_);
    auto it = lock_table_.find(load_data_id);
    if(it==lock_table_.end()){
        // HQZ:这里不能直接赋值，因为不能使用copy construct 函数
        lock_table_.emplace(
            std::piecewise_construct,
            std::forward_as_tuple(load_data_id),
            std::forward_as_tuple()
        );
        it = lock_table_.find(load_data_id); // 插入后需要重新获取迭代器
    }
    auto &request_queue = it->second;
    //3. 检查当前事务是否已经持有该锁：
    for(auto& request:request_queue.request_queue_){
        if(request.txn_id_ == txn->get_transaction_id()){
            if(request.lock_mode_ == LockMode::EXLUCSIVE){
                return true;
            }
            else if(request.lock_mode_ == LockMode::SHARED){
                // HQZ: 这里需要实现锁的升级
                // 只有当前事务持有锁，可以直接升级
                if (request_queue.request_queue_.size() == 1) {
                    request.lock_mode_ = LockMode::EXLUCSIVE;
                    request_queue.group_lock_mode_ = GroupLockMode::X;
                    return true;
                } else {
                    // 存在其他事务，需等待或死锁处理
                    //TODO wait die
                    // for (auto& r : request_queue.request_queue_) {
                    //     if (r.txn_id_ != txn->get_transaction_id()) {
                    //         wait_die(txn, r, request_queue, lock, upgrade);
                    //         break;
                    //     }
                    // }
                    // 唤醒后再次判断
                    request.lock_mode_ = LockMode::EXLUCSIVE;
                    request_queue.group_lock_mode_ = GroupLockMode::X;
                    return true;
                }
            }
        }
    }
    //4. 检查加锁队列当前的group lock mode，如果存在冲突（如已有其他锁），则根据wait-die等策略等待或处理死锁。
    if (request_queue.group_lock_mode_ != GroupLockMode::NON_LOCK){
        //TODO wait diee
    }
    //5. 若无冲突，则创建排他锁请求，设置为已授予，并加入加锁队列。
    LockRequest lock_request(txn->get_transaction_id(), LockMode::EXLUCSIVE);
    lock_request.granted_ = true;
    request_queue.request_queue_.push_back(lock_request);
    //6. 更新加锁队列的group lock mode为X，并将锁加入事务的锁集合。
    request_queue.group_lock_mode_ = GroupLockMode::X;
    txn->get_lock_set()->insert(load_data_id);  
    //7. 创建成功
    return true;
}

/**
 * @description: 申请表级读锁
 * @return {bool} 返回加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {int} tab_fd 目标表的fd
 */
bool LockManager::lock_shared_on_table(Transaction* txn, int tab_fd) {
    
    return true;
}

/**
 * @description: 申请表级写锁
 * @return {bool} 返回加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {int} tab_fd 目标表的fd
 */
bool LockManager::lock_exclusive_on_table(Transaction* txn, int tab_fd) {
    
    return true;
}

/**
 * @description: 申请表级意向读锁
 * @return {bool} 返回加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {int} tab_fd 目标表的fd
 */
bool LockManager::lock_IS_on_table(Transaction* txn, int tab_fd) {
    
    return true;
}

/**
 * @description: 申请表级意向写锁
 * @return {bool} 返回加锁是否成功
 * @param {Transaction*} txn 要申请锁的事务对象指针
 * @param {int} tab_fd 目标表的fd
 */
bool LockManager::lock_IX_on_table(Transaction* txn, int tab_fd) {
    
    return true;
}

/**
 * @description: 释放锁
 * @return {bool} 返回解锁是否成功
 * @param {Transaction*} txn 要释放锁的事务对象指针
 * @param {LockDataId} lock_data_id 要释放的锁ID
 */
bool LockManager::unlock(Transaction* txn, LockDataId lock_data_id) {
   
    return true;
}


/**
 * @description: 检查事务在两段锁协议（2PL）下是否可以加锁
 * @param {Transaction*} txn 需要检查的事务对象指针
 * @return {bool} 是否允许加锁
 * 
 * 规则说明：
 * 1. 如果事务已提交（COMMITTED）或已中止（ABORTED），不允许加锁，返回false。
 * 2. 如果事务处于默认状态（DEFAULT），将事务状态设置为GROWING，允许加锁，返回true。
 * 3. 如果事务处于GROWING阶段，允许加锁，返回true。
 * 4. 如果事务已处于SHRINKING阶段，加锁违反2PL协议，抛出异常。
 * 5. 其他未知状态，抛出内部错误异常。
 */
bool LockManager::check_txn_ss2pl_lock(Transaction* txn) {
    switch (txn->get_state())
    {
    case TransactionState::COMMITTED:
    case TransactionState::ABORTED:
        return false;
    case TransactionState::DEFAULT:
        txn->set_state(TransactionState::GROWING);
        return true;
    case TransactionState::GROWING:
        return true;
    case TransactionState::SHRINKING:
        throw TransactionAbortException(txn->get_transaction_id(), AbortReason::LOCK_ON_SHIRINKING);
    default:
        throw InternalError("LockManager::LockManager||Unknown transaction state");
        break;
    }
    return false;
}

/**
 * @description: 检查事务在两段锁协议（2PL）下是否可以释放锁
 * @param {Transaction*} txn 需要检查的事务对象指针
 * @return {bool} 是否允许释放锁
 * 
 * 规则说明：
 * 1. 如果事务已提交（COMMITTED）或已中止（ABORTED），不允许释放锁，返回false。
 * 2. 如果事务处于默认状态（DEFAULT），不允许释放锁，返回false。
 * 3. 如果事务处于GROWING阶段，允许释放锁，并将事务状态切换为SHRINKING，返回true。
 * 4. 如果事务已处于SHRINKING阶段，允许释放锁，返回true。
 * 5. 其他情况也允许释放锁，返回true。
 */
bool LockManager::check_txn_ss2pl_unlock(Transaction* txn) {
    switch (txn->get_state())
    {
    case TransactionState::COMMITTED:
    case TransactionState::ABORTED:
        return false;
    case TransactionState::DEFAULT:
        return false;
    case TransactionState::GROWING:
        txn->set_state(TransactionState::SHRINKING);
        return true;
    case TransactionState::SHRINKING:
        break;
    default:
        break;
    }
    return true;
}


 void LockManager::wait_to_die(Transaction* txn, LockRequest& lock_req, LockRequestQueue& LRqueue,
                                  std::unique_lock<std::mutex>& lock, std::function<bool()> wake){

}