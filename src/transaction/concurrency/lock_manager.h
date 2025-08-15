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

#include <mutex>
#include <condition_variable>
#include <functional>
#include "transaction/transaction.h"

static const std::string GroupLockModeStr[10] = {"NON_LOCK", "IS", "IX", "S", "X", "SIX"};

class LockManager {
    /* 加锁类型，包括共享锁、排他锁、意向共享锁、意向排他锁、SIX（意向排他锁+共享锁） */
    enum class LockMode { SHARED, EXLUCSIVE, INTENTION_SHARED, INTENTION_EXCLUSIVE, S_IX };

    /* 用于标识加锁队列中排他性最强的锁类型，例如加锁队列中有SHARED和EXLUSIVE两个加锁操作，则该队列的锁模式为X */
    enum class GroupLockMode { NON_LOCK, IS, IX, S, X, SIX};
    /**
     * HQZ: 锁的类型：
     *  NON_LOCK：无锁（没有加锁）。
        IS（Intention Shared）：意向共享锁。表示事务打算在某些更细粒度（如行）上加共享锁。
        IX（Intention Exclusive）：意向排他锁。表示事务打算在某些更细粒度（如行）上加排他锁。
        S（Shared）：共享锁。允许多个事务同时读取数据，但不允许修改。
        X（Exclusive）：排他锁。只允许一个事务读取和修改数据，其他事务不能访问。
        SIX（Shared with Intention Exclusive）：共享意向排他锁。表示在当前对象上加了共享锁，并打算在更细粒度上加排他锁。
     */

    /* 事务的加锁申请 */
    class LockRequest {
    public:
        LockRequest(txn_id_t txn_id, LockMode lock_mode)
            : txn_id_(txn_id), lock_mode_(lock_mode), granted_(false) {}

        txn_id_t txn_id_;   // 申请加锁的事务ID
        LockMode lock_mode_;    // 事务申请加锁的类型
        bool granted_;          // 该事务是否已经被赋予锁
    };

    /* 数据项上的加锁队列 */
    class LockRequestQueue {
    public:
        std::list<LockRequest> request_queue_;  // 加锁队列
        std::condition_variable cv_;            // 条件变量，用于唤醒正在等待加锁的申请，在no-wait策略下无需使用
        GroupLockMode group_lock_mode_ = GroupLockMode::NON_LOCK;   // 加锁队列的锁模式
    };

public:
    LockManager() {}

    ~LockManager() {}
    
    bool lock_shared_on_record(Transaction* txn, const Rid& rid, int tab_fd);//记录上的共享锁

    bool lock_exclusive_on_record(Transaction* txn, const Rid& rid, int tab_fd);//记录上的排他锁

    bool lock_shared_on_table(Transaction* txn, int tab_fd);//在表上构建共享锁

    bool lock_exclusive_on_table(Transaction* txn, int tab_fd);//在表上构建排他锁

    bool lock_IS_on_table(Transaction* txn, int tab_fd);//对表构建意向共享锁

    bool lock_IX_on_table(Transaction* txn, int tab_fd);//对表构建意向排他锁

    bool lock_exclusive_on_page(Transaction* txn, const int page_no,int tab_fd);

    bool lock_IX_on_page(Transaction* txn, const int page_no,int tab_fd);

    bool unlock(Transaction* txn, LockDataId lock_data_id);

private:
    std::mutex latch_;      // 用于锁表的并发
    std::unordered_map<LockDataId, LockRequestQueue> lock_table_;   // 全局锁表
    

    /**
     * HQZ: 添加的辅助函数 用来判断加锁和解锁的两段锁协议
     */
    bool check_txn_ss2pl_lock(Transaction* txn);
    bool check_txn_ss2pl_unlock(Transaction* txn);  
    /**
     * HQZ: 添加wait die的逻辑
     */
    void wait_to_die(Transaction* txn, LockRequest& lock_req, LockRequestQueue& LRqueue,
                                  std::unique_lock<std::mutex>& lock, std::function<bool()> wake
                    );


};
