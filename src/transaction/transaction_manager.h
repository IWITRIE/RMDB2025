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

#include <atomic>
#include <unordered_map>
#include <optional>
#include <functional>
#include <shared_mutex>
#include <stack> //优化点1: 可以替换为<list>结构
#include "transaction.h"
#include "watermark.h"
#include "recovery/log_manager.h"
#include "concurrency/lock_manager.h"
#include "system/sm_manager.h"
#include "common/exception.h"

/* 系统采用的并发控制算法，当前题目中要求两阶段封锁并发控制算法 */
enum class ConcurrencyMode
{
    TWO_PHASE_LOCKING = 0,
    BASIC_TO,
    MVCC
};

/// 版本链中的第一个撤销链接，将表堆元组链接到撤销日志。
struct VersionUndoLink
{
    /** 版本链中的下一个版本。 */
    UndoLink prev_;
    bool in_progress_{false};

    friend auto operator==(const VersionUndoLink &a, const VersionUndoLink &b)
    {
        return a.prev_ == b.prev_ && a.in_progress_ == b.in_progress_;
    }

    friend auto operator!=(const VersionUndoLink &a, const VersionUndoLink &b) { return !(a == b); }

    inline static std::optional<VersionUndoLink> FromOptionalUndoLink(std::optional<UndoLink> undo_link)
    {
        if (undo_link.has_value())
        {
            return VersionUndoLink{*undo_link};
        }
        return std::nullopt;
    }
};

class TransactionManager
{
public:
    explicit TransactionManager(LockManager *lock_manager, SmManager *sm_manager,
                                ConcurrencyMode concurrency_mode = ConcurrencyMode::MVCC)
    {
        sm_manager_ = sm_manager;
        lock_manager_ = lock_manager;
        concurrency_mode_ = concurrency_mode;
    }

    ~TransactionManager() = default;

    Transaction *begin(Transaction *txn, LogManager *log_manager);

    void commit(Transaction *txn, LogManager *log_manager);

    void abort(Transaction *txn, LogManager *log_manager);

    void static_checkpoint(Context *context, SmManager *sm_manager);

    void add_static_checkpoint(LogManager *log_manager);

    ConcurrencyMode get_concurrency_mode() { return concurrency_mode_; }

    void set_concurrency_mode(ConcurrencyMode concurrency_mode) { concurrency_mode_ = concurrency_mode; }

    LockManager *get_lock_manager() { return lock_manager_; }

    /**
     * @description: 获取事务ID为txn_id的事务对象
     * @return {Transaction*} 事务对象的指针
     * @param {txn_id_t} txn_id 事务ID
     */
    Transaction *get_transaction(txn_id_t txn_id)
    {
        if (txn_id == INVALID_TXN_ID)
            return nullptr;

        std::unique_lock<std::mutex> lock(latch_);
        assert(TransactionManager::txn_map.find(txn_id) != TransactionManager::txn_map.end());
        auto *res = TransactionManager::txn_map[txn_id];
        lock.unlock();
        assert(res != nullptr);
        assert(res->get_thread_id() == std::this_thread::get_id());

        return res;
    }

    static std::unordered_map<txn_id_t, Transaction *> txn_map; // 全局事务表，存放事务ID与事务对象的映射关系
    std::shared_mutex txn_map_mutex_;
    /** ------------------------以下函数仅可能在MVCC当中使用------------------------------------------*/

    /**
     * @brief 更新一个撤销链接，该链接将表堆元组与第一个撤销日志连接起来。
     * 在更新之前，将调用 `check` 函数以确保有效性。
     */
    bool UpdateUndoLink(Rid rid, std::optional<UndoLink> prev_link,
                        std::function<bool(std::optional<UndoLink>)> &&check = nullptr);

    /**
     * @brief 更新一个撤销链接，该链接将表堆元组与第一个撤销日志连接起来。
     * 在更新之前，将调用 `check` 函数以确保有效性。
     */
    bool UpdateVersionLink(Rid rid, std::optional<VersionUndoLink> prev_version,
                           std::function<bool(std::optional<VersionUndoLink>)> &&check = nullptr);

    /** @brief 获取表堆元组的第一个撤销日志。 */
    std::optional<UndoLink> GetUndoLink(Rid rid);

    /** @brief 获取表堆元组的第一个撤销日志。*/
    std::optional<VersionUndoLink> GetVersionLink(Rid rid);

    /** @brief 访问事务撤销日志缓冲区并获取撤销日志。如果事务不存在，返回 nullopt。
     * 如果索引超出范围仍然会抛出异常。 */
    std::optional<UndoLog> GetUndoLogOptional(UndoLink link);

    /** @brief 访问事务撤销日志缓冲区并获取撤销日志。除非访问当前事务缓冲区，
     * 否则应该始终调用此函数以获取撤销日志，而不是手动检索事务 shared_ptr 并访问缓冲区。 */
    UndoLog GetUndoLog(UndoLink link);

    /** @brief 获取系统中的最低读时间戳。 */
    timestamp_t GetWatermark();

    /** @brief 垃圾回收。仅在所有事务都未访问时调用。 */
    void GarbageCollection();

    /** HQZ:检查是否有写冲突*/
    bool CheckWriteConflict(Transaction *txn, Rid rid);
    
    bool CheckInsertConflictWithUndoLogs(Transaction *txn, const std::string &table_name, 
                                                        const RmRecord &record);
    bool CheckCommitConflict(Transaction* txn);
    struct PageVersionInfo
    {
        std::shared_mutex mutex_;
        /** 存储所有槽的先前版本信息。注意：不要使用 `[x]` 来访问它，因为
         * 即使不存在也会创建新元素。请使用 `find` 来代替。
         */
        std::unordered_map<slot_offset_t, VersionUndoLink> prev_version_;
    };

    /** 保护版本信息 */
    std::shared_mutex version_info_mutex_;
    /** 存储表堆中每个元组的先前版本。 */
    std::unordered_map<page_id_t, std::shared_ptr<PageVersionInfo>> version_info_;
    // HP：上一个静态检查点的事务序号，TODO：是不是应该写在表的meta里面？？？
    std::atomic<txn_id_t> last_checkpoint_txn_id_{0}; // 用于记录上一个静态检查点的事务ID

private:
    ConcurrencyMode concurrency_mode_; // 事务使用的并发控制算法，目前只需要考虑MVCCL
    std::atomic<txn_id_t> next_txn_id_{0};                     // 用于分发事务ID
    std::atomic<timestamp_t> next_timestamp_{0};               // 用于分发事务时间戳
    std::mutex latch_;                                         // 用于txn_map的并发
    SmManager *sm_manager_;
    LockManager *lock_manager_;

    std::atomic<timestamp_t> last_commit_ts_{0};                                  // 最后提交的时间戳,仅用于MVCC
    Watermark running_txns_{0};                                                   // 存储所有正在运行事务的读取时间戳，以便于垃圾回收，仅用于MVCC
    std::unordered_map<std::thread::id, std::stack<txn_id_t>> thread_txn_stacks_; // 针对每一个线程创建一个事务栈
    std::mutex txn_stack_mutex_;                                                  // 保护事务栈的互斥锁

    // 等待图相关
    std::unordered_map<txn_id_t, std::unordered_set<txn_id_t>> wait_for_graph_;
    std::mutex wait_graph_mutex_;
    
    // 事务回调相关
    std::unordered_map<txn_id_t, std::vector<std::function<void()>>> txn_callbacks_;
    std::mutex txn_callbacks_mutex_;
    
    // 死锁检测相关方法
    bool HasCycle(txn_id_t start_txn_id, std::unordered_set<txn_id_t>& visited);
    bool DetectDeadlock(txn_id_t txn_id, txn_id_t waiting_for_txn_id);
    txn_id_t SelectVictim(std::vector<txn_id_t>& cycle);

public:
    /*
     * WYM：实现原理叙叙述，为了实现MVCC多事务处理机制
     * 1. 每个线程维护一个事务栈，栈顶事务为当前事务。
     * 2. 事务提交时，将一个事务压入栈顶，事务回滚时（匹配到一个Commit），将事务弹出栈顶。
     * 3. 事务的全局状态现在就是事务栈是否为空的判断
     */

    // 获取当前线程的事务栈
    std::stack<txn_id_t> &GetCurrentThreadTxnStack();
    // 将事务压入栈
    void PushTransaction(txn_id_t txn_id);
    // 弹出栈顶事务
    txn_id_t PopTransaction();
    // 获取栈顶事务
    txn_id_t GetTopTransaction();
    // 检查事务栈是否为空
    bool IsTransactionStackEmpty();
    bool WaitForTransaction(Transaction* txn, Rid rid);
    void RegisterTransactionCallback(txn_id_t txn_id, std::function<void()> callback);
    void TriggerTransactionCallbacks(txn_id_t txn_id);
};
