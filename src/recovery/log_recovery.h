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

#include <map>
#include <unordered_map>
#include "log_manager.h"
#include "storage/disk_manager.h"
#include "system/sm_manager.h"
#include "transaction/transaction_manager.h"

class RedoLogsInPage {
public:
    RedoLogsInPage() { table_file_ = nullptr; }
    RmFileHandle* table_file_;
    std::vector<lsn_t> redo_logs_;   // 在该page上需要redo的操作的lsn
};

class RecoveryManager {
public:
    RecoveryManager(DiskManager *disk_manager, BufferPoolManager *buffer_pool_manager, SmManager *sm_manager)
    {
        disk_manager_ = disk_manager;
        buffer_pool_manager_ = buffer_pool_manager;
        sm_manager_ = sm_manager;

        txn_manager_ = nullptr;
        log_manager_ = nullptr;

        rid_lsn_chain_.clear();
        redo_txn_.clear();
        undo_txn_.clear();
        txn_list_.clear();
        last_checkpoint_ = INVALID_LSN;
        buffer_.offset_ = 0;
        buffer_.buffer_[0] = '\0';
        dpt_.clear();
        redo_logs_map_.clear();
        log_records_.clear();

        att_.clear();
        dpt_.clear();
        last_txn_id_ = INVALID_TXN_ID;
        last_lsn_ = INVALID_LSN;
    }
    RecoveryManager(DiskManager* disk_manager, BufferPoolManager* buffer_pool_manager, SmManager* sm_manager, TransactionManager* txn_manager, LogManager* log_manager) {
        disk_manager_ = disk_manager;
        buffer_pool_manager_ = buffer_pool_manager;
        sm_manager_ = sm_manager;

        txn_manager_ = txn_manager;
        log_manager_ = log_manager;

        rid_lsn_chain_.clear();
        redo_txn_.clear();
        undo_txn_.clear();
        txn_list_.clear();
        last_checkpoint_ = INVALID_LSN;
        buffer_.offset_ = 0;
        buffer_.buffer_[0] = '\0';
        dpt_.clear();
        redo_logs_map_.clear();
        log_records_.clear();
        
        att_.clear();
        dpt_.clear();
        last_txn_id_ = INVALID_TXN_ID;
        last_lsn_ = INVALID_LSN;
    }

    void analyze();
    void redo();
    bool redo_skip(LogRecord *log_record, PageId &page_id, Page *page);
    void redo_insert(InsertLogRecord *insert_log);
    void redo_delete(DeleteLogRecord *delete_log);
    void redo_update(UpdateLogRecord *update_log);
    void redo_index();
    void undo();
    void undo_insert(InsertLogRecord *insert_log);
    void undo_delete(DeleteLogRecord *delete_log);
    void undo_update(UpdateLogRecord *update_log);
    // 恢复之前最后的txnid和lsn编号
    void analyze_finish();
    // 返回检查点的偏移量
    int analyze_checkpoint();
    int analyze_last_checkpoint(lsn_t &latest_ckpt);
    void analyze4static_checkpoint(StaticCKPTLogRecord * ckpt_log);
    void cleanup();
    void update_DPT(LogRecord *log_record, PageId &page_id);

private:
    LogBuffer buffer_;                                              // 读入日志，用来存储日志记录的缓存
    DiskManager* disk_manager_;                                     // 用来读写文件
    BufferPoolManager* buffer_pool_manager_;                        // 对页面进行读写
    SmManager* sm_manager_;                                         // 访问数据库元数据

    std::unordered_map<PageId, RedoLogsInPage> redo_logs_map_; // 记录每个page上需要redo的操作
    std::map<lsn_t, std::shared_ptr<LogRecord>> log_records_;  // 记录每个lsn对应的日志记录
    std::unordered_map<txn_id_t, lsn_t> redo_txn_;             // 需要redo的事务，最后一条redo的日志的lsn
    std::unordered_map<txn_id_t, lsn_t> undo_txn_;             // 需要undo的事务
    int last_checkpoint_;                                      // 最后一个checkpoint的lsn
    std::vector<txn_id_t> txn_list_;                           // 事务列表

    TransactionManager *txn_manager_; // 事务管理器(置next_txn_id_/next_timestamp_)
    LogManager *log_manager_;         // 日志管理器(置global_lsn_/persist_lsn_)
    txn_id_t last_txn_id_;            // 上一次最后的txn
    lsn_t last_lsn_;                  // 上一次最后的lsn

    // Active Transaction Table正在进行的事务表,<事务ID，每个事务最后一次写入的 LSN>
    std::unordered_map<txn_id_t, lsn_t> att_;
    // Dirty Page Table脏页表 <页号ID, 第一次写入的LSN>
    std::unordered_map<PageId, lsn_t> dpt_;
    // 记录每一个LSN对应的log的偏移量和大小，用于恢复日志,我这里是记录了所有的，可能有点大？
    std::unordered_map<lsn_t, std::pair<int, int>> lsn_mapping_;

    int redo_offset = 0;
    std::unordered_set<std::string> redo_index_;
    std::unordered_map<Rid, std::vector<lsn_t>> rid_lsn_chain_; // 每个记录的LSN链，用于undo恢复

};