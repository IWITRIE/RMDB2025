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
#include "common/condition.h"
#include "recovery/log_recovery.h"

std::unordered_map<txn_id_t, Transaction *> TransactionManager::txn_map = {};
std::unordered_map<txn_id_t, Transaction *> TransactionManager::committed_map = {};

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
    if (concurrency_mode_ == ConcurrencyMode::MVCC)
    {
        new_txn->set_start_ts(next_timestamp_.load());
        new_txn->set_read_ts(last_commit_ts_.load());
        // 添加事务到水位线追踪
        next_timestamp_.fetch_add(1);
        running_txns_.AddTxn(new_txn->get_read_ts());
    }
    else
    {
        new_txn->set_start_ts(next_timestamp_);
        next_timestamp_.fetch_add(1);
    }

    // 将最新的事务压栈
    PushTransaction(next_txn_id_);
    next_txn_id_.fetch_add(1);

    BeginLogRecord log_record(new_txn->get_transaction_id());
    log_record.prev_lsn_ = new_txn->get_prev_lsn();
    lsn_t curr_lsn = log_manager->add_log_to_buffer(&log_record);
    new_txn->set_prev_lsn(curr_lsn);

    return new_txn;
}

/**
 * @brief 事务的提交方法
 * @param txn         需要提交的事务指针
 * @param log_manager 日志管理器指针
 *
 * 实现步骤与说明：
 * 1. 写入Commit日志，保证WAL顺序正确，便于崩溃恢复。
 * 2. MVCC模式下：
 *    a) 分配全局唯一的提交时间戳，设置到事务对象。
 *    b) 更新全局最后提交时间戳。
 *    c) 从水位线中移除该事务，并更新水位线。
 *    d) 遍历UndoLog，将所有UndoLog的ts_字段标记为commit_ts。
 * 3. 2PL模式下：
 *    a) 释放当前事务持有的所有锁，清空锁集。
 * 4. 清理写集，释放相关内存资源。
 * 5. 刷新日志到磁盘，确保所有提交操作的日志持久化。
 * 6. 更新事务状态为COMMITTED，标记事务已提交。
 *
 * 作用说明：
 * - 该方法确保无论事务处于何种并发控制模式下，都能安全、完整地提交所有已执行的写操作，并维护相关的元数据结构（如版本链、锁集等）。
 * - 提交过程中的所有操作均保证原子性和持久性，便于系统崩溃恢复和一致性维护。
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

    // COMMIT需要弹出事务栈的栈顶的事务，判断和当前事务的id是否一致
    // if (IsTransactionStackEmpty())
    // {
    //     throw RMDBError("Transaction stack is empty, cannot commit transaction.");
    // }
    // else
    // {
    //     txn_id_t stack_txn_id = PopTransaction();
    //     if (stack_txn_id != txn->get_transaction_id())
    //     {
    //         throw RMDBError("Transaction ID mismatch, cannot commit transaction.");
    //     }
    // }

    // 检查写入冲突
    // if (concurrency_mode_ == ConcurrencyMode::MVCC)
    // {
    //     if (CheckCommitConflict(txn))
    //     {
    //         throw TransactionAbortException(txn->get_transaction_id(), AbortReason::WRITE_CONFLICT);
    //     }
    // }
    CommitLogRecord log_record(txn->get_transaction_id());
    log_record.prev_lsn_ = txn->get_prev_lsn();
    auto curr_lsn = log_manager->add_log_to_buffer(&log_record);
    txn->set_prev_lsn(curr_lsn);

    if (concurrency_mode_ == ConcurrencyMode::MVCC)
    {
        // MVCC: 分配提交时间戳
        timestamp_t commit_ts = next_timestamp_.fetch_add(1);
        txn->set_commit_ts(commit_ts);
        last_commit_ts_ = commit_ts;
        // 从水位线中移除事务
        running_txns_.RemoveTxn(txn->get_read_ts());
        running_txns_.UpdateCommitTs(commit_ts);

        auto undo_log_num = txn->GetUndoLogNum();
        // 标记所有版本链中的in_progress_为false
        for (int i = undo_log_num - 1; i >= 0; i--)
        {
            auto &log = txn->GetUndoLogCopy(i);
            log.ts_ = commit_ts;
            Rid rid = log.rid_;
            int fd = log.fd_;
            auto version_link_opt = GetVersionLink(fd, rid);
            if (version_link_opt.has_value())
            {
                auto version_link = *version_link_opt;
                if (version_link.prev_.prev_txn_ == txn->get_transaction_id() &&
                    version_link.prev_.prev_log_idx_ == static_cast<int>(i))
                {
                    version_link.in_progress_ = false;
                    UpdateVersionLink(fd, rid, version_link);
                }
            }
        }
        std::unordered_map<std::string, std::unordered_map<int, std::vector<WriteRecord*>>> grouped_records;
        for (auto &write_record : *txn->get_write_set()) {
            if (write_record->GetWriteType() == WType::INSERT_TUPLE) {
                grouped_records[write_record->GetTableName()][write_record->GetRid().page_no].push_back(write_record);
            }
        }
        for (auto &[table_name, page_map] : grouped_records) {
            auto fh = sm_manager_->fhs_.at(table_name).get();
            for (auto &[page_no, records] : page_map) {
                auto page_handle = fh->fetch_page_handle(page_no);
                page_handle.update_timestamp(commit_ts);
                fh->unpin_page_handle(page_handle.page->get_page_id());
            }
            fh->update_file_cnt_ts(commit_ts);
        }
        auto lock_set = txn->get_lock_set();
        while (!lock_set->empty()) {
            auto it = lock_set->begin();
            LockDataId lock_id = *it;
            
            // 先从集合中移除，避免unlock函数内部修改集合
            lock_set->erase(it);
            
            try {
                lock_manager_->unlock(txn, lock_id);
            } catch (const std::exception& e) {
                std::cerr << "Failed to unlock: " << e.what() << std::endl;
            }
        }
    }
    else
    {
        // 2PL: 释放所有锁
        auto lock_set = txn->get_lock_set();
        while (!lock_set->empty()) {
            auto it = lock_set->begin();
            LockDataId lock_id = *it;
            
            // 先从集合中移除，避免unlock函数内部修改集合
            lock_set->erase(it);
            
            try {
                lock_manager_->unlock(txn, lock_id);
            } catch (const std::exception& e) {
                std::cerr << "Failed to unlock: " << e.what() << std::endl;
            }
        }
    }

    // 清理写集
    for (auto itor = txn->get_write_set()->begin(); itor != txn->get_write_set()->end();)
    {
        delete *itor;
        itor = txn->get_write_set()->erase(itor);
    }
    // 刷磁盘
    log_manager->flush_log_to_disk();
    txn->set_state(TransactionState::COMMITTED);
    committed_map[txn->get_transaction_id()] = txn; // 添加到已提交事务表
    txn_count.fetch_add(1); // 增加全局提交计数器
    if(txn_count%10==0){
        this->GarbageCollection();
    }
}

/**
 * @brief 事务的终止（回滚）方法
 * @param txn         需要回滚的事务指针
 * @param log_manager 日志管理器指针
 *
 */
void TransactionManager::abort(Transaction *txn, LogManager *log_manager)
{
    if (!IsTransactionStackEmpty())
    {
        // 获取栈顶事务ID
        txn_id_t top_txn_id = GetTopTransaction();

        // 如果回滚的事务与栈顶事务匹配，从栈中弹出
        if (txn->get_transaction_id() == top_txn_id)
        {
            PopTransaction();
        }
    }
    // 创建abort日志记录
    AbortLogRecord abort_log(txn->get_transaction_id());
    abort_log.prev_lsn_ = txn->get_prev_lsn();
    lsn_t current_lsn = log_manager->add_log_to_buffer(&abort_log);
    txn->set_prev_lsn(current_lsn);

    // 创建上下文
    Context context(lock_manager_, log_manager, txn);

    if (concurrency_mode_ == ConcurrencyMode::MVCC)
    {
        // MVCC: 从水位线中移除事务
        running_txns_.RemoveTxn(txn->get_read_ts());

        // 对于MVCC，我们不直接调用sm_manager_->rollback
        // 而是根据操作类型分别处理
        auto write_set = txn->get_write_set();
        std::set<std::pair<Rid, std::string>> rollback_records;
        // 1. 复制写集到临时容器，避免迭代器失效
        for (auto it = write_set->begin(); it != write_set->end(); ++it)
        {
            rollback_records.insert({(*it)->GetRid(), (*it)->GetTableName()});
        }

        // 2. 逆序遍历写集，执行回滚操作并写入CLR日志
        for (auto it = rollback_records.begin(); it != rollback_records.end(); ++it)
        {
            auto rid = it->first;
            auto table_name = it->second;
            auto &tab = sm_manager_->db_.get_table(table_name);
            auto fh = sm_manager_->fhs_.at(table_name).get();
            auto fd = fh->GetFd();

            auto version_link_opt = GetVersionLink(fd, rid);
            if (!version_link_opt.has_value())
            {
                continue;
            }
            auto current_record = fh->get_record(rid, nullptr);
            if (!current_record)
            {
                continue;
            }
            UndoLink current_link = version_link_opt->prev_;

            while (current_link.IsValid())
            {
                auto undo_log_opt = GetUndoLogOptional(current_link);
                if (!undo_log_opt.has_value())
                {
                    break; // UndoLog不存在，停止遍历
                }
                auto undo_log = undo_log_opt.value();
                if (current_link.prev_txn_ == txn->get_transaction_id())
                {
                    if (undo_log.is_deleted_)
                    {
                        current_record = std::make_unique<RmRecord>(*undo_log.tuple_test_);

                        // 写入CLR日志 - 恢复删除的记录，compensated_value是被恢复的记录
                        CLRLogRecord clr_log(txn->get_transaction_id(), *current_record, rid, table_name,
                                             undo_log.prev_lsn_, LogType::DELETE);
                        clr_log.prev_lsn_ = txn->get_prev_lsn();
                        lsn_t clr_lsn = log_manager->add_log_to_buffer(&clr_log);
                        txn->set_prev_lsn(clr_lsn);

                        // 如果是删除操作需要对删除进行恢复索引
                        // for (auto &index : tab.indexes)
                        // {
                        //     auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(table_name, index.cols)).get();
                        //     char *key = new char[index.col_tot_len];
                        //     int offset = 0;
                        //     for (int j = 0; j < index.col_num; j++)
                        //     {
                        //         memcpy(key + offset, current_record->data + index.cols[j].offset, index.cols[j].len);
                        //         offset += index.cols[j].len;
                        //     }
                        //     ih->insert_entry(key, rid, txn);
                        //     delete[] key;
                        // }
                    }
                    else if (undo_log.is_inserted_)
                    {
                        current_record = std::make_unique<RmRecord>(*undo_log.tuple_test_);

                        // 写入CLR日志 - 回滚插入操作，compensated_value是被删除的记录
                        CLRLogRecord clr_log(txn->get_transaction_id(), *current_record, rid, table_name,
                                             undo_log.prev_lsn_, LogType::INSERT);
                        clr_log.prev_lsn_ = txn->get_prev_lsn();
                        lsn_t clr_lsn = log_manager->add_log_to_buffer(&clr_log);
                        txn->set_prev_lsn(clr_lsn);

                        // 如果是插入的操作应该删除插入的数据
                        for (auto &index : tab.indexes)
                        {
                            auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(table_name, index.cols)).get();

                            // 删除当前的索引条目
                            char *current_key = new char[index.col_tot_len];
                            int offset = 0;
                            for (int j = 0; j < index.col_num; j++)
                            {
                                memcpy(current_key + offset, current_record->data + index.cols[j].offset, index.cols[j].len);
                                offset += index.cols[j].len;
                            }
                            ih->delete_entry(current_key, txn);
                            delete[] current_key;
                        }
                        fh->delete_record(rid, nullptr);
                        auto page_handle = fh->fetch_page_handle(rid.page_no);
                        page_handle.page->set_page_lsn(context.txn_->get_prev_lsn());
                        sm_manager_->get_buffer_pool_manager()->unpin_page(page_handle.page->get_page_id(), true);
                    }
                    else
                    {
                        // 修复CLR日志创建
                        auto old_record = std::move(current_record);
                        current_record = std::make_unique<RmRecord>(*undo_log.tuple_test_);

                        // 写入CLR日志 - 回滚更新操作，compensated_value是回滚后的记录值（旧值）
                        CLRLogRecord clr_log(txn->get_transaction_id(), *old_record, rid, table_name,
                                             undo_log.prev_lsn_, LogType::UPDATE);
                        clr_log.prev_lsn_ = txn->get_prev_lsn();
                        lsn_t clr_lsn = log_manager->add_log_to_buffer(&clr_log);
                        txn->set_prev_lsn(clr_lsn);

                        // 如果是更新的操作，应该删除新建立的索引
                        for (auto &index : tab.indexes)
                        {
                            auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(table_name, index.cols)).get();
                            char *key = new char[index.col_tot_len];
                            int offset = 0;
                            for (int j = 0; j < index.col_num; j++)
                            {
                                memcpy(key + offset, old_record->data + index.cols[j].offset, index.cols[j].len);
                                offset += index.cols[j].len;
                            }
                            ih->delete_entry(key, txn);
                            memset(key, 0, index.col_tot_len);
                            offset = 0;
                            for (int j = 0; j < index.col_num; j++)
                            {
                                memcpy(key + offset, current_record->data + index.cols[j].offset, index.cols[j].len);
                                offset += index.cols[j].len;
                            }
                            ih->insert_entry(key, rid, txn);
                            delete[] key;
                        }
                        fh->update_record(rid, current_record.get()->data, nullptr);
                        auto page_handle = fh->fetch_page_handle(rid.page_no);
                        page_handle.page->set_page_lsn(context.txn_->get_prev_lsn());
                        sm_manager_->get_buffer_pool_manager()->unpin_page(page_handle.page->get_page_id(), true);
                    }
                }
                else
                {
                    // 中间必定没有其他事务去修改这个rid的值
                    break;
                }
                current_link = undo_log.prev_version_;
            }
            // 写入一个end标志
            CLRLogRecord clr_log(txn->get_transaction_id(), RmRecord(), Rid(), table_name,
                                 INVALID_LSN, LogType::BEGIN);
            clr_log.prev_lsn_ = txn->get_prev_lsn();
            lsn_t clr_lsn = log_manager->add_log_to_buffer(&clr_log);
            txn->set_prev_lsn(clr_lsn);
        }

        // 3. 处理版本链的整体回滚（这个保持原有逻辑）

        for (int i = txn->GetUndoLogNum() - 1; i >= 0; i--)
        {
            UndoLog log = txn->GetUndoLog(i);
            auto rid = log.rid_;
            auto fd = log.fd_;
            auto version_link_opt = GetVersionLink(fd, rid);
            if (version_link_opt.has_value())
            {
                VersionUndoLink version_link = *version_link_opt;
                // 检查这个版本链是否指向当前的版本
                if (version_link.prev_.prev_txn_ == txn->get_transaction_id() &&
                    version_link.prev_.prev_log_idx_ == static_cast<int>(i))
                {
                    // 如果有前一个版本，恢复到前一个版本，如果没有前一个版本，删除版本链
                    if (log.prev_version_.IsValid())
                    {
                        UpdateVersionLink(fd, rid, VersionUndoLink::FromOptionalUndoLink(std::make_optional(log.prev_version_)));
                    }
                    else
                    {
                        UpdateVersionLink(fd, rid, std::nullopt);
                    }
                }
            }
        }

        // 清空写集
        for (auto itor = txn->get_write_set()->begin(); itor != txn->get_write_set()->end();)
        {
            delete *itor;
            itor = txn->get_write_set()->erase(itor);
        }
                // 2PL: 释放所有锁
        auto lock_set = txn->get_lock_set();
        while (!lock_set->empty()) {
            auto it = lock_set->begin();
            LockDataId lock_id = *it;
            
            // 先从集合中移除，避免unlock函数内部修改集合
            lock_set->erase(it);
            
            try {
                lock_manager_->unlock(txn, lock_id);
            } catch (const std::exception& e) {
                std::cerr << "Failed to unlock: " << e.what() << std::endl;
            }
        }
    }
    else
    {
        // 2PL: 回滚所有写操作并写入CLR日志
        auto write_set = txn->get_write_set();
        while (!write_set->empty())
        {
            WriteRecord *write_record = write_set->back();

            // 获取补偿值 - 这里需要根据具体的WriteRecord类型来确定compensated_value
            // RmRecord compensated_value; // 需要根据write_record的类型和内容来构造

            // 为每个回滚操作写入CLR日志
            // CLRLogRecord clr_log(txn->get_transaction_id(), txn->get_prev_lsn(),
            //                    write_set->size() - 1, compensated_value);
            // lsn_t clr_lsn = log_manager->add_log_to_buffer(&clr_log);
            // txn->set_prev_lsn(clr_lsn);

            sm_manager_->rollback(write_record, &context);
            write_set->pop_back();
            delete write_record;
        }

        // 释放所有锁
        auto lock_set = txn->get_lock_set();
        while (!lock_set->empty()) {
            auto it = lock_set->begin();
            LockDataId lock_id = *it;
            
            // 先从集合中移除，避免unlock函数内部修改集合
            lock_set->erase(it);
            
            try {
                lock_manager_->unlock(txn, lock_id);
            } catch (const std::exception& e) {
                std::cerr << "Failed to unlock: " << e.what() << std::endl;
            }
        }
    }

    // 刷入磁盘并更新事务状态
    log_manager->flush_log_to_disk();
    txn->set_state(TransactionState::ABORTED);
}

/**
 * @description: 创建静态检查点
 * 1.创造：收集正在活动的事务，并将其写入日志中
 * 2. 刷盘
 */
void TransactionManager::static_checkpoint(Transaction *txn, LogManager *log_manager)
{
    // 1. 上锁停止接受新的事务
    std::unique_lock<std::mutex> lock(latch_);

    // 2. 把日志和缓冲区全部刷盘
    log_manager->flush_log_to_disk();

    StaticCKPTLogRecord ckpt_log(txn->get_transaction_id(), txn->get_prev_lsn());
    // 3. 阅读日志，收集未完成的事务
    // 3.1 找到上一个检查点，获取上一个检查点的活动事务
    // 3.2 然后从上一个检查点开始检查日志，得到DPT和ATT
    RecoveryManager *recovery = new RecoveryManager(sm_manager_, log_manager);
    recovery->analyze4chkpt(&ckpt_log);

    delete recovery;

    // 4. 写入静态检查点日志，并刷入磁盘
    auto bpm = sm_manager_->get_bpm();
    bpm->flush_all_dirty_pages();

    // 上一条就是-1
    //  ckpt_log.prev_lsn_ = txn->get_prev_lsn();

    lsn_t lsn = log_manager->add_log_to_buffer(&ckpt_log);
    txn->set_prev_lsn(lsn);
    log_manager->flush_log_to_disk();
    sm_manager_->get_disk_manager()->write_checkpoint(lsn);
}

// 恢复之后 加一个静态检查点的标记，下次不会重复在undoredo前面的日志
void TransactionManager::add_static_checkpoint(LogManager *log_manager)
{
    StaticCKPTLogRecord ckpt_log;
    lsn_t lsn = log_manager->add_log_to_buffer(&ckpt_log);
    log_manager->flush_log_to_disk();
}

/**
 * @brief 更新一个撤销链接，该链接将表堆元组与第一个撤销日志连接起来
 * @param rid       需要更新撤销链接的记录位置（包含page_no和slot_no）
 * @param prev_link 新的撤销链接（可选），用于更新或插入版本链
 * @param check     检查回调函数，参数为当前撤销链接（可选），返回是否允许更新
 * @return true     更新成功或无需更新
 * @return false    并发模式不为MVCC或check回调不通过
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
bool TransactionManager::UpdateUndoLink(int fd, Rid rid, std::optional<UndoLink> prev_link,
                                        std::function<bool(std::optional<UndoLink>)> &&check)
{
    if (concurrency_mode_ != ConcurrencyMode::MVCC)
    {
        return false;
    }

    // 获取页面信息
    std::shared_lock<std::shared_mutex> guard(version_info_mutex_);
    auto it = version_info_.find({fd, rid.page_no});
    bool is_gurad_unlock = false;
    if (it == version_info_.end())
    {
        guard.unlock();
        std::unique_lock<std::shared_mutex> write_guard(version_info_mutex_);
        version_info_[{fd, rid.page_no}] = std::make_shared<PageVersionInfo>();
        it = version_info_.find({fd, rid.page_no});
        is_gurad_unlock = true;
    }

    auto page_info = it->second;
    if (!is_gurad_unlock)
        guard.unlock();

    // 更新撤销链接
    std::unique_lock<std::shared_mutex> page_guard(page_info->mutex_);
    auto slot_it = page_info->prev_version_.find(rid.slot_no);
    if (slot_it == page_info->prev_version_.end())
    {
        if (check && !check(std::nullopt))
        {
            return false;
        }
        if (prev_link.has_value())
        {
            page_info->prev_version_[rid.slot_no] = VersionUndoLink{*prev_link, true};
        }
        return true;
    }

    if (check && !check(std::make_optional(slot_it->second.prev_)))
    {
        return false;
    }

    if (prev_link.has_value())
    {
        slot_it->second.prev_ = *prev_link;
        slot_it->second.in_progress_ = true;
    }
    else
    {
        page_info->prev_version_.erase(slot_it);
    }

    return true;
}

/**
 * @brief 更新一个版本链（VersionUndoLink），用于将表堆元组与其对应的撤销日志（UndoLog）连接起来，实现MVCC多版本管理。
 *
 * @param rid         需要更新版本链的记录位置（包含page_no和slot_no）
 * @param prev_version 新的版本链（可选），用于插入、更新或删除版本链
 * @param check       检查回调函数，参数为当前版本链（可选），返回是否允许更新（默认为空指针，表示不检查）
 * @return true       更新成功或无需更新（如插入、更新、删除均成功）
 * @return false      并发模式不为MVCC或check回调不通过
 *
 * 实现步骤如下：
 * 1. 检查当前并发控制模式是否为MVCC，如果不是则直接返回false。
 * 2. 通过共享锁获取version_info_，查找对应page_no的PageVersionInfo。
 *    - 如果没有找到，释放共享锁，升级为独占锁并新建PageVersionInfo。
 * 3. 获取对应页面的PageVersionInfo后，释放全局锁，进入该页面的独占锁保护区。
 * 4. 查找该页面下slot_no对应的版本链：
 *    - 如果不存在，先调用check回调（参数为nullopt），如不通过则返回false。
 *      如果prev_version有值，则新建一个VersionUndoLink并插入prev_version_。
 *      返回true。
 *    - 如果存在，先调用check回调（参数为当前版本链），如不通过则返回false。
 *      如果prev_version有值，则更新为新版本链；否则删除该slot的版本链。
 * 5. 返回true表示更新成功。
 *
 */
bool TransactionManager::UpdateVersionLink(int fd, Rid rid, std::optional<VersionUndoLink> prev_version,
                                           std::function<bool(std::optional<VersionUndoLink>)> &&check)
{
    if (concurrency_mode_ != ConcurrencyMode::MVCC)
    {
        return false;
    }
    std::shared_lock<std::shared_mutex> guard(version_info_mutex_);
    bool is_gurad_unlock = false;
    auto it = version_info_.find({fd, rid.page_no});
    if (it == version_info_.end())
    {
        guard.unlock();
        std::unique_lock<std::shared_mutex> write_guard(version_info_mutex_);
        version_info_[{fd, rid.page_no}] = std::make_shared<PageVersionInfo>();
        it = version_info_.find({fd, rid.page_no});
        is_gurad_unlock = true;
    }
    auto page_info = it->second;
    if (!is_gurad_unlock)
        guard.unlock();
    std::unique_lock<std::shared_mutex> write_guard(version_info_mutex_);
    auto slot_it = page_info->prev_version_.find(rid.slot_no);
    if (slot_it == page_info->prev_version_.end())
    {
        // 如果槽位不存在版本链
        if (check && !check(std::nullopt))
        {
            return false; // 检查不通过
        }

        if (prev_version.has_value())
        {
            // 插入新的版本链
            page_info->prev_version_[rid.slot_no] = *prev_version;
        }
        return true;
    }
    if (check && !check(std::make_optional(slot_it->second)))
    {
        return false; // 检查不通过
    }

    if (prev_version.has_value())
    {
        // 更新版本链
        slot_it->second = *prev_version;
    }
    else
    {
        // 删除版本链
        page_info->prev_version_.erase(slot_it);
    }
    return true;
}

/**
 * @brief 获取表堆元组的第一个撤销日志链接
 * @param rid 记录ID，用于定位表堆中的元组
 * @return 如果存在撤销链接，返回该链接；否则返回nullopt
 * 1. 首先检查类型
 * 2. 通过共享锁寻找信息
 * 3. 找不到，返回空
 * 4. 找到那一页，去找slot ，找不到返回空，找到返回即可
 */
std::optional<UndoLink> TransactionManager::GetUndoLink(int fd, Rid rid)
{
    // 检查当前并发控制模式是否为MVCC
    if (concurrency_mode_ != ConcurrencyMode::MVCC)
    {
        return std::nullopt;
    }
    // 获取页面信息
    std::shared_lock<std::shared_mutex> guard(version_info_mutex_);
    auto it = version_info_.find({fd, rid.page_no});
    if (it == version_info_.end())
    {
        // 页面不存在，返回nullopt
        return std::nullopt;
    }
    auto page_info = it->second;
    guard.unlock();
    // 获取槽位的版本链接
    std::shared_lock<std::shared_mutex> page_guard(page_info->mutex_);
    auto slot_it = page_info->prev_version_.find(rid.slot_no);
    if (slot_it == page_info->prev_version_.end())
    {
        // 槽位不存在版本链，返回nullopt
        return std::nullopt;
    }
    // 返回版本链中的UndoLink
    return slot_it->second.prev_;
}

/**
 * @brief 获取表堆元组的第一个撤销日志的版本链接
 * @param rid 记录ID，用于定位表堆中的元组
 * @return 如果存在版本链接，返回该链接；否则返回nullopt
 */
std::optional<VersionUndoLink> TransactionManager::GetVersionLink(int fd, Rid rid)
{
    // 检查当前并发控制模式是否为MVCC
    if (concurrency_mode_ != ConcurrencyMode::MVCC)
    {
        return std::nullopt;
    }
    // 获取页面信息
    std::shared_lock<std::shared_mutex> guard(version_info_mutex_);
    auto it = version_info_.find({fd, rid.page_no});
    if (it == version_info_.end())
    {
        // 页面不存在，返回nullopt
        return std::nullopt;
    }
    auto page_info = it->second;
    guard.unlock();
    // 获取槽位的版本链接
    std::shared_lock<std::shared_mutex> page_guard(page_info->mutex_);
    auto slot_it = page_info->prev_version_.find(rid.slot_no);
    if (slot_it == page_info->prev_version_.end())
    {
        // 槽位不存在版本链，返回nullopt
        return std::nullopt;
    }
    // 返回完整的VersionUndoLink
    return slot_it->second;
}

/**
 * @brief 访问事务撤销日志缓冲区并获取撤销日志
 * @param link 撤销链接，包含事务ID和日志索引
 * @return 如果事务存在，返回对应的撤销日志；否则返回nullopt
 * @note 如果索引超出范围，仍然会抛出异常
 */
std::optional<UndoLog> TransactionManager::GetUndoLogOptional(UndoLink link)
{
    // 检查事务ID是否有效
    if (link.prev_txn_ == INVALID_TXN_ID)
    {
        return std::nullopt;
    }
    // 获取事务对象
    std::shared_lock<std::shared_mutex> guard(txn_map_mutex_);
    auto it = txn_map.find(link.prev_txn_);
    if (it == txn_map.end())
    {
        guard.unlock();
        // 事务不存在
        return std::nullopt;
    }
    Transaction *txn = it->second;
    guard.unlock();
    // 检查日志索引是否在范围内
    if (link.prev_log_idx_ < 0 || static_cast<size_t>(link.prev_log_idx_) >= txn->GetUndoLogNum())
    {
        throw IndexOutOfRangeException("UndoLog index out of range");
    }
    // 获取撤销日志
    return txn->GetUndoLog(link.prev_log_idx_);
}

/**
 * @brief 访问事务撤销日志缓冲区并获取撤销日志
 * @param link 撤销链接，包含事务ID和日志索引
 * @return 指定事务和索引的撤销日志
 * @throw TransactionNotFoundError 如果事务不存在
 * @throw IndexOutOfRangeException 如果索引超出范围
 */
UndoLog TransactionManager::GetUndoLog(UndoLink link)
{
    // 检查事务ID是否有效
    if (link.prev_txn_ == INVALID_TXN_ID)
    {
        throw TransactionNotFoundError("Invalid transaction ID");
    }
    // 获取事务对象
    std::shared_lock<std::shared_mutex> guard(txn_map_mutex_);
    auto it = txn_map.find(link.prev_txn_);
    if (it == txn_map.end())
    {
        // 事务不存在，抛出异常
        throw TransactionNotFoundError("Transaction not found");
    }
    Transaction *txn = it->second;
    guard.unlock();
    // 检查日志索引是否在范围内
    if (link.prev_log_idx_ < 0 || static_cast<size_t>(link.prev_log_idx_) >= txn->GetUndoLogNum())
    {
        throw IndexOutOfRangeException("UndoLog index out of range");
    }
    // 获取撤销日志
    return txn->GetUndoLog(link.prev_log_idx_);
}


/**
 * @brief 检查写入冲突
 * @param txn 当前事务
 * @param rid 要更新的记录ID
 * @return true 如果存在写入冲突
 * @return false 如果不存在写入冲突
 */
bool TransactionManager::CheckWriteConflict(Transaction *txn, int fd, Rid rid)
{
    if (concurrency_mode_ != ConcurrencyMode::MVCC)
    {
        return false; // 非MVCC模式不检查写入冲突
    }
    auto version_link_opt = GetVersionLink(fd, rid);
    if (!version_link_opt.has_value())
    {
        return false; // 没有版本链，不存在冲突
    }
    auto version_link = *version_link_opt;
    // 获取版本链指向的UndoLog
    auto undo_log_opt = GetUndoLogOptional(version_link.prev_);
    if (!undo_log_opt.has_value())
    {
        return false; // UndoLog不存在，不存在冲突
    }
    auto undo_log = undo_log_opt.value();
    // 情况1: 版本链指向未提交的事务
    if (version_link.in_progress_)
    {
        // 如果不是当前事务创建的版本，存在冲突
        if (version_link.prev_.prev_txn_ != txn->get_transaction_id())
        {
            return true;
        }
    }
    return false; // 不存在冲突
}

/**
 * @brief 检查插入记录是否与任何事务的undo日志中的删除记录冲突
 * @param txn 当前事务
 * @param table_name 表名
 * @param record 要插入的记录
 * @return true 如果存在冲突
 */
bool TransactionManager::CheckInsertConflictWithUndoLogs(Transaction *txn, const std::string &table_name,
                                                         const RmRecord &record)
{
    if (concurrency_mode_ != ConcurrencyMode::MVCC)
    {
        return false;
    }

    // 获取当前事务的开始时间戳
    txn_id_t txn_id = txn->get_transaction_id();

    // 遍历所有事务
    std::shared_lock<std::shared_mutex> guard(txn_map_mutex_);

    for (const auto &[other_txn_id, other_txn] : txn_map)
    {
        // 跳过当前事务
        if (other_txn_id == txn_id)
        {
            continue;
        }

        // 获取事务状态和时间戳
        TransactionState other_txn_state = other_txn->get_state();
        timestamp_t other_txn_commit_ts = other_txn->get_commit_ts();

        // 检查事务状态
        // 1. 如果是未提交事务，需要检查冲突
        // 2. 如果是已提交事务，但提交时间戳大于当前事务的开始时间戳，也需要检查冲突
        bool check_conflict = false;
        switch (other_txn_state)
        {
        case TransactionState::ABORTED:
            break;
        case TransactionState::COMMITTED:
            break;
        default:
            check_conflict = true;
            break;
        }

        if (!check_conflict)
        {
            continue;
        }

        // 检查该事务的所有undo日志
        for (size_t i = 0; i < other_txn->GetUndoLogNum(); i++)
        {
            auto undo_log = other_txn->GetUndoLog(i);

            // 只关注删除操作和同一个表
            if (!undo_log.is_deleted_ && !undo_log.is_inserted_)
            {
                continue;
            }

            // 检查删除的记录值是否与当前插入的值一致
            if (undo_log.tuple_test_ &&
                record.size == undo_log.tuple_test_->size &&
                memcmp(record.data, undo_log.tuple_test_->data, record.size) == 0)
            {

                return true; // 发现冲突
            }
            if (undo_log.conditions_)
            {
                auto temp_record = std::make_unique<RmRecord>(record);
                if (check_Conditions(*undo_log.conditions_, temp_record) == true)
                {
                    return true;
                }
            }
            // 新增：检查插入操作冲突
            // 如果另一个事务插入了相同的记录且尚未提交，则存在冲突
            if (undo_log.is_inserted_ && other_txn_state != TransactionState::COMMITTED)
            {
                // 检查插入的记录值是否与当前插入的值一致
                if (undo_log.tuple_test_ &&
                    record.size == undo_log.tuple_test_->size &&
                    memcmp(record.data, undo_log.tuple_test_->data, record.size) == 0)
                {

                    return true; // 发现冲突：另一个未提交事务插入了相同的记录
                }
            }
        }
    }

    return false;
}

bool TransactionManager::CheckCommitConflict(Transaction *txn)
{
    if (concurrency_mode_ != ConcurrencyMode::MVCC)
    {
        return false; // 非MVCC模式不检查提交冲突
    }

    for (auto write_record : *txn->get_write_set())
    {
        Rid rid = write_record->GetRid();
        auto tab_name = write_record->GetTableName();
        auto fh = sm_manager_->fhs_.at(tab_name).get();
        auto fd = fh->GetFd();
        auto version_link_opt = GetVersionLink(fd, rid);
        if (version_link_opt.has_value())
        {
            auto version_link = *version_link_opt;
            // 如果当前版本是由当前事务创建的，需要检查前一个版本
            if (version_link.prev_.prev_txn_ == txn->get_transaction_id())
            {
                // 获取当前事务的UndoLog
                auto current_undo_log_opt = GetUndoLogOptional(version_link.prev_);
                if (current_undo_log_opt.has_value())
                {
                    auto current_undo_log = *current_undo_log_opt;
                    // 检查前一个版本
                    if (current_undo_log.prev_version_.IsValid())
                    {
                        auto prev_undo_log_opt = GetUndoLogOptional(current_undo_log.prev_version_);
                        if (prev_undo_log_opt.has_value())
                        {
                            auto prev_undo_log = *prev_undo_log_opt;
                            // 如果前一个版本是已提交的，且提交时间戳大于当前事务的读时间戳，存在冲突
                            if (prev_undo_log.ts_ > txn->get_read_ts())
                            {
                                throw TransactionAbortException(txn->get_transaction_id(), AbortReason::WRITE_CONFLICT);
                            }
                        }
                    }
                }
                continue;
            }
            // 获取版本链指向的UndoLog
            auto undo_log_opt = GetUndoLogOptional(version_link.prev_);
            if (undo_log_opt.has_value())
            {
                auto undo_log = *undo_log_opt;
                // 如果版本链指向已提交的事务，且提交时间戳大于当前事务的读时间戳，存在冲突
                if (!version_link.in_progress_ && undo_log.ts_ > txn->get_read_ts())
                {
                    return true;
                }
            }
        }
    }
    //  在此处实现对以提交的delete 后insert
    for (int i = 0; i < txn->GetUndoLogNum(); i++)
    {
        UndoLog log = txn->GetUndoLog(i);
        if (log.is_inserted_ && log.tuple_test_)
        {
            for (auto [txn_id, other_txn] : committed_map)
            {
                if (txn_id == txn->get_transaction_id())
                {
                    continue; // 跳过当前事务
                }
                // 检查其他事务的撤销日志
                for (size_t j = 0; j < other_txn->GetUndoLogNum(); j++)
                {
                    auto other_log = other_txn->GetUndoLog(j);
                    if (other_log.fd_ == log.fd_)
                    {
                        if (other_log.is_inserted_ &&
                            other_log.tuple_test_ &&
                            log.tuple_test_->size == other_log.tuple_test_->size &&
                            memcmp(log.tuple_test_->data, other_log.tuple_test_->data, log.tuple_test_->size) == 0 && other_log.ts_ > txn->get_read_ts())
                        {
                            return true; // 存在冲突
                        }
                        if (other_log.is_deleted_ && other_log.tuple_test_ && other_log.conditions_ && log.tuple_test_->size == other_log.tuple_test_->size && other_log.ts_ > txn->get_read_ts())
                        {
                            auto temp_record = std::make_unique<RmRecord>(*log.tuple_test_);
                            if (check_Conditions(*other_log.conditions_, temp_record) == true)
                            {
                                return true; // 存在冲突
                            }
                        }
                    }
                }
            }
        }
    }
    return false;
}

/**
 * @brief 获取当前线程的事务栈
 * @return 当前线程的事务栈引用
 */
std::stack<txn_id_t> &TransactionManager::GetCurrentThreadTxnStack()
{
    std::lock_guard<std::mutex> lock(txn_stack_mutex_);
    std::thread::id thread_id = std::this_thread::get_id();
    return thread_txn_stacks_[thread_id];
}

/**
 * @brief 将事务ID压入当前线程的事务栈
 * @param txn_id 要压入的事务ID
 */
void TransactionManager::PushTransaction(txn_id_t txn_id)
{
    std::stack<txn_id_t> &txn_stack = GetCurrentThreadTxnStack();
    txn_stack.push(txn_id);
}

/**
 * @brief 从当前线程的事务栈弹出栈顶事务ID
 * @return 栈顶事务ID，如果栈为空则返回INVALID_TXN_ID
 */
txn_id_t TransactionManager::PopTransaction()
{
    std::stack<txn_id_t> &txn_stack = GetCurrentThreadTxnStack();
    if (txn_stack.empty())
    {
        return INVALID_TXN_ID;
    }
    txn_id_t txn_id = txn_stack.top();
    txn_stack.pop();
    return txn_id;
}

/**
 * @brief 获取当前线程事务栈的栈顶事务ID
 * @return 栈顶事务ID，如果栈为空则返回INVALID_TXN_ID
 */
txn_id_t TransactionManager::GetTopTransaction()
{
    std::stack<txn_id_t> &txn_stack = GetCurrentThreadTxnStack();
    if (txn_stack.empty())
    {
        return INVALID_TXN_ID;
    }
    return txn_stack.top();
}

/**
 * @brief 检查当前线程的事务栈是否为空
 * @return 如果栈为空则返回true，否则返回false
 */
bool TransactionManager::IsTransactionStackEmpty()
{
    std::stack<txn_id_t> &txn_stack = GetCurrentThreadTxnStack();
    return txn_stack.empty();
}

/**
 * @brief 完整的垃圾回收实现
 */
void TransactionManager::GarbageCollection() {
    if (concurrency_mode_ != ConcurrencyMode::MVCC) {
        return;
    }
    timestamp_t watermark = running_txns_.GetWatermark();
    
    // 1. 清理版本链
    std::unique_lock<std::shared_mutex> version_lock(version_info_mutex_);
    std::vector<std::pair<std::pair<int, int>, int>> slots_to_remove; // 收集需要删除的槽位
    
    for (auto& [page_key, page_info] : version_info_) {
        std::unique_lock<std::shared_mutex> page_guard(page_info->mutex_);
        
        for (auto it = page_info->prev_version_.begin(); it != page_info->prev_version_.end();) {
            auto slot_no = it->first;
            auto& version_link = it->second;
            UndoLink current_link = version_link.prev_;
            bool should_remove_slot = false;
            
            // 遍历版本链，寻找第一个不能被清理的版本
            UndoLink new_head_link = {INVALID_TXN_ID, 0};
            while (current_link.IsValid()) {
                auto undo_log_opt = GetUndoLogOptional(current_link);
                if (!undo_log_opt.has_value()) {
                    break;
                }
                auto undo_log = undo_log_opt.value();
                
                // 如果这个版本不能被清理，将其作为新的头部
                if (undo_log.ts_ >= watermark || undo_log.ts_ == INVALID_TS) {
                    new_head_link = current_link;
                    break;
                }
                
                // 处理删除的记录
                if (undo_log.is_deleted_) {
                    try {
                        auto dm = sm_manager_->get_disk_manager();
                        auto tabname = dm->fd2filename(undo_log.fd_);
                        auto fh = sm_manager_->fhs_.at(tabname).get();
                        
                        auto ih = sm_manager_->ihs_.at(tabname).get();
                        auto tab = sm_manager_->db_.get_table(tabname);
                        for (auto&index:tab.indexes){
                            auto &index_handle = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tabname, index.cols));
                            char *key = new char[index.col_tot_len];
                            int offset = 0;
                            for (int j = 0; j < index.col_num; j++)
                            {
                                int len = index.cols.at(j).len;
                                memcpy(key + offset, undo_log.tuple_test_ + index.cols.at(j).offset, len);
                                offset += len;
                            }
                            bool success = index_handle->delete_entry(key, nullptr);
                            delete[] key;
                            if (!success)
                            {
                                // TODO:这里以后要考虑如果不成功的话数据一致性的问题
                                throw ExecutionException("DeleteExecutor: Failed to delete entry from index ");
                            }

                        }
                        fh->delete_record(undo_log.rid_, nullptr);
                        auto page_handle = fh->fetch_page_handle(undo_log.rid_.page_no);
                        page_handle.update_timestamp(next_timestamp_.load());
                        fh->unpin_page_handle(page_handle.page->get_page_id());
                    } catch (...) {
                        // 忽略删除错误，继续处理
                    }
                }
                
                current_link = undo_log.prev_version_;
            }
            
            // 更新版本链
            if (new_head_link.IsValid()) {
                version_link.prev_ = new_head_link;
                ++it;
            } else {
                // 整个版本链都可以被清理
                it = page_info->prev_version_.erase(it);
                should_remove_slot = true;
            }
        }
    }
    
    // 清理空的页面信息
    for (auto it = version_info_.begin(); it != version_info_.end();) {
        if (it->second->prev_version_.empty()) {
            it = version_info_.erase(it);
        } else {
            ++it;
        }
    }
    version_lock.unlock();
    
    // 2. 清理已提交的事务和事务映射表
    std::unique_lock<std::shared_mutex> guard(txn_map_mutex_);
    std::vector<txn_id_t> txns_to_cleanup;
    
    // 查找可以清理的已提交事务
    for (auto& [txn_id, txn] : committed_map) {
        if (txn->get_commit_ts() < watermark && txn->get_commit_ts() != INVALID_TS) {
            bool in_use = false;
            for (auto& [thread_id, txn_stack] : thread_txn_stacks_) {
                std::stack<txn_id_t> temp_stack = txn_stack;
                while (!temp_stack.empty()) {
                    if (temp_stack.top() == txn_id) {
                        in_use = true;
                        break;
                    }
                    temp_stack.pop();
                }
                if (in_use) break;
            }
            
            if (!in_use) {
                txns_to_cleanup.push_back(txn_id);
            }
        }
    }
    
    // 清理已提交事务映射表
    for (auto txn_id : txns_to_cleanup) {
        Transaction* del_ptr = nullptr;
        
        auto it = committed_map.find(txn_id);
        if (it != committed_map.end()) {
            del_ptr = it->second;
            committed_map.erase(it);
        }
        
        auto itor = txn_map.find(txn_id);
        if (itor != txn_map.end()) {
            txn_map.erase(itor);
        }
        
        if (del_ptr) {
            delete del_ptr;
        }
    }
}

