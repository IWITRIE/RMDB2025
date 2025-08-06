/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "log_recovery.h"

#include <queue>
#include <string>

#include "common/config.h"
#include "errors.h"
#include "recovery/log_manager.h"
#include "storage/page.h"

/**
 * @description: analyze阶段，需要获得脏页表（DPT）和未完成的事务列表（ATT）
 */
void RecoveryManager::analyze()
{
    // 从检查点开始读取日志记录
    int file_offset = analyze_checkpoint();
    int read_size = 0;

    // 分配日志对象
    LogRecord *log_record = new LogRecord();
    InsertLogRecord *insert_log = new InsertLogRecord();
    DeleteLogRecord *delete_log = new DeleteLogRecord();
    UpdateLogRecord *update_log = new UpdateLogRecord();

    while (true)
    {
        // 1. 读取日志到缓冲区
        read_size = disk_manager_->read_log(buffer_.buffer_ + buffer_.offset_, LOG_BUFFER_SIZE - buffer_.offset_, file_offset);
        // 如果没有更多日志可读，退出循环
        if (read_size <= 0)
        {
            break;
        }
        int start_offset = file_offset - buffer_.offset_;
        int processed_offset = 0;
        file_offset += read_size;
        buffer_.offset_ += read_size;

        // 2. 处理完整的日志记录
        while (buffer_.offset_ - processed_offset >= LOG_HEADER_SIZE)
        {
            log_record->deserialize(buffer_.buffer_ + processed_offset);

            // 如果日志记录不完整，退出读取更多数据
            if (buffer_.offset_ - processed_offset < log_record->log_tot_len_)
            {
                break;
            }

            // 在 lsn_mapping_ 中记录日志的偏移和长度
            lsn_mapping_[log_record->lsn_] = {start_offset + processed_offset, log_record->log_tot_len_};
            last_lsn_ = std::max(last_lsn_, log_record->lsn_);

            // 3. 解析日志类型，并更新 ATT 和 DPT 等
            switch (log_record->log_type_)
            {
            case LogType::BEGIN:
                att_[log_record->log_tid_] = log_record->lsn_;
                last_txn_id_ = std::max(last_txn_id_, log_record->log_tid_);
                break;
            case LogType::COMMIT:
                att_.erase(log_record->log_tid_);
                break;
            case LogType::ABORT:
                att_[log_record->log_tid_] = log_record->lsn_;
                aborted_txns_.insert(log_record->log_tid_);
                break;
            case LogType::INSERT:
            {
                insert_log->deserialize(buffer_.buffer_ + processed_offset);
                std::string table_name(insert_log->table_name_, insert_log->table_name_size_);
                int fd = disk_manager_->get_file_fd(table_name);
                PageId page_id{fd, insert_log->rid_.page_no};
                analyze_process(log_record, page_id);
                break;
            }
            case LogType::DELETE:
            {
                delete_log->deserialize(buffer_.buffer_ + processed_offset);
                std::string table_name(delete_log->table_name_, delete_log->table_name_size_);
                int fd = disk_manager_->get_file_fd(table_name);
                PageId page_id{fd, delete_log->rid_.page_no};
                analyze_process(log_record, page_id);
                break;
            }
            case LogType::UPDATE:
            {
                update_log->deserialize(buffer_.buffer_ + processed_offset);
                std::string table_name(update_log->table_name_, update_log->table_name_size_);
                int fd = disk_manager_->get_file_fd(table_name);
                PageId page_id{fd, update_log->rid_.page_no};
                analyze_process(log_record, page_id);
                break;
            }
            case LogType::STATIC_CHECKPOINT:
            {
                // 忽略未跟踪的检查点
                std::cout << "[warning] LogRecovery: untracked checkpoint found, ignored" << std::endl;
                break;
            }
            case LogType::CLR:
            {
                // CLR日志在analyze阶段需要处理
                CLRLogRecord *clr_log = new CLRLogRecord();
                clr_log->deserialize(buffer_.buffer_ + processed_offset);
                std::string table_name(clr_log->table_name_, clr_log->table_name_size_);
                int fd = disk_manager_->get_file_fd(table_name);
                PageId page_id{fd, clr_log->rid_.page_no};
                analyze_process(log_record, page_id);
                delete clr_log;
                break;
            }
            default:
                throw InternalError("RecoveryManager::analyze: 无效的日志类型");
            }

            // 4. 更新 processed_offset，以便处理下一条日志记录
            processed_offset += log_record->log_tot_len_;
        }

        // 如果缓冲区末尾有未处理的数据，将其移动到开头
        if (processed_offset > 0 && processed_offset < buffer_.offset_)
        {
            memmove(buffer_.buffer_, buffer_.buffer_ + processed_offset, buffer_.offset_ - processed_offset);
        }
        buffer_.offset_ -= processed_offset;
    }
    // 释放日志对象
    delete log_record;
    delete insert_log;
    delete delete_log;
    delete update_log;

    analyze_finish();
}

/**
 * @description: 分析检查点日志记录，获取 DPT、ATT 和 min_rec_lsn 等信息。
 */
int RecoveryManager::analyze_checkpoint()
{
    int file_offset = 0;
    int read_size = 0;

    // 从检查点读取
    lsn_t checkpoint_lsn = INVALID_LSN;
    read_size = disk_manager_->read_checkpoint(checkpoint_lsn);
    if (checkpoint_lsn == INVALID_LSN)
    {
        return 0;
    }
    bool found = false;

    LogRecord *log_record = new LogRecord();
    StaticCKPTLogRecord *checkpoint_log = new StaticCKPTLogRecord();

    while (true)
    {
        read_size = disk_manager_->read_log(buffer_.buffer_ + buffer_.offset_, LOG_BUFFER_SIZE - buffer_.offset_, file_offset);
        if (read_size <= 0)
        {
            break;
        }
        int start_offset = file_offset - buffer_.offset_;
        int processed_offset = 0;
        file_offset += read_size;
        buffer_.offset_ += read_size;

        while (buffer_.offset_ - processed_offset >= LOG_HEADER_SIZE)
        {
            log_record->deserialize(buffer_.buffer_ + processed_offset);

            if (buffer_.offset_ - processed_offset < log_record->log_tot_len_)
            {
                break;
            }

            // 在 lsn_mapping_ 中记录日志的偏移和长度
            lsn_mapping_[log_record->lsn_] = {start_offset + processed_offset, log_record->log_tot_len_};

            // 解析日志记录
            if (log_record->lsn_ == checkpoint_lsn)
            {
                checkpoint_log->deserialize(buffer_.buffer_ + processed_offset);
                for (size_t i = 0; i < checkpoint_log->att_size_; i++)
                {
                    att_[checkpoint_log->att_vec_[i].first] = checkpoint_log->att_vec_[i].second;
                }
                for (size_t i = 0; i < checkpoint_log->aborted_txns_size_; i++)
                {
                    aborted_txns_.insert(checkpoint_log->aborted_txns_vec_[i]);
                }
                for (size_t i = 0; i < checkpoint_log->dpt_size_; i++)
                {
                    std::string table_name = checkpoint_log->tab_name_str_.substr(
                        checkpoint_log->tab_name_offset_vec_[i],
                        checkpoint_log->tab_name_offset_vec_[i + 1] - checkpoint_log->tab_name_offset_vec_[i]);
                    int fd = disk_manager_->get_file_fd(table_name);
                    PageId page_id{fd, checkpoint_log->dpt_vec_[i].first};
                    dpt_[page_id] = checkpoint_log->dpt_vec_[i].second;
                }
                min_rec_lsn_ = checkpoint_log->min_rec_lsn_;

                last_lsn_ = checkpoint_log->lsn_;
                last_txn_id_ = checkpoint_log->log_tid_;
                file_offset = start_offset + processed_offset + log_record->log_tot_len_;
                found = true;
            }

            // 更新 processed_offset 以移动到下一条日志记录
            processed_offset += log_record->log_tot_len_;

            if (found)
                break;
        }

        // 如果缓冲区末尾有未处理的数据，将其移动到开头
        if (processed_offset > 0 && processed_offset < buffer_.offset_)
        {
            memmove(buffer_.buffer_, buffer_.buffer_ + processed_offset, buffer_.offset_ - processed_offset);
        }
        buffer_.offset_ -= processed_offset;

        if (found)
            break;
    }

    delete log_record;
    delete checkpoint_log;

    return file_offset;
}

/**
 * 处理 INSERT、DELETE、UPDATE 日志记录并更新恢复管理器的数据结构。
 *
 * @param log_record 要分析的日志记录。
 * @param page_id 与日志记录关联的页面 ID。
 */
void RecoveryManager::analyze_process(LogRecord *log_record, PageId &page_id)
{
    att_[log_record->log_tid_] = log_record->lsn_;
    if (dpt_.find(page_id) == dpt_.end())
    {
        dpt_[page_id] = log_record->lsn_;
        if (min_rec_lsn_ == INVALID_LSN)
        {
            min_rec_lsn_ = log_record->lsn_;
        }
    }
}

/**
 * @brief 执行分析过程的最后步骤。
 *
 * 该函数负责通过更新各种变量和持久化最后的事务 ID 和日志序列号（LSN）来恢复系统。
 *
 * @note 假设最后的事务 ID 和 LSN 已正确设置。
 */
void RecoveryManager::analyze_finish()
{
    // 恢复
    if (last_txn_id_ != INVALID_TXN_ID && last_lsn_ != INVALID_LSN)
    {
        txn_manager_->next_txn_id_.store(last_txn_id_ + 1);
        txn_manager_->next_timestamp_.store(last_txn_id_ + 1);
        log_manager_->global_lsn_.store(last_lsn_ + 1);
        log_manager_->persist_lsn_ = last_lsn_;
    }
    // 调试
    format_print();
}

/**
 * @description: 分析日志记录并设置检查点。
 *
 * @param checkpoint 指向 CheckpointLogRecord 对象的指针。
 */
void RecoveryManager::analyze4chkpt(StaticCKPTLogRecord *checkpoint)
{
    // 检查点的临时结果
    std::unordered_map<PageId, std::string> page2tab_name;

    // 从检查点读取日志记录
    int file_offset = analyze_checkpoint();
    int read_size = 0;

    LogRecord *log_record = new LogRecord();
    InsertLogRecord *insert_log = new InsertLogRecord();
    DeleteLogRecord *delete_log = new DeleteLogRecord();
    UpdateLogRecord *update_log = new UpdateLogRecord();

    lsn_t checkpoint_lsn = last_lsn_;
    // 注意：重置 min_rec_lsn_
    min_rec_lsn_ = INVALID_LSN;
    while (true)
    {
        // 1. 读取日志
        read_size =
            disk_manager_->read_log(buffer_.buffer_ + buffer_.offset_, LOG_BUFFER_SIZE - buffer_.offset_, file_offset);
        // 如果没有更多日志可读，退出
        if (read_size <= 0)
        {
            break;
        }
        int start_offset = file_offset - buffer_.offset_;
        int processed_offset = 0;
        file_offset += read_size;
        buffer_.offset_ += read_size;

        // 2. 处理完整的日志记录
        while (buffer_.offset_ - processed_offset >= LOG_HEADER_SIZE)
        {
            log_record->deserialize(buffer_.buffer_ + processed_offset);

            // 如果日志记录不完整，等待更多数据
            if (buffer_.offset_ - processed_offset < log_record->log_tot_len_)
            {
                break;
            }

            // 在 lsn_mapping_ 中记录日志的偏移和长度
            lsn_mapping_[log_record->lsn_] = {start_offset + processed_offset, log_record->log_tot_len_};
            last_lsn_ = std::max(last_lsn_, log_record->lsn_);

            // 3. 解析日志记录
            switch (log_record->log_type_)
            {
            case LogType::BEGIN:
                att_[log_record->log_tid_] = log_record->lsn_;
                last_txn_id_ = std::max(last_txn_id_, log_record->log_tid_);
                break;
            case LogType::COMMIT:
                att_.erase(log_record->log_tid_);
                break;
            case LogType::ABORT:
                att_[log_record->log_tid_] = log_record->lsn_;
                aborted_txns_.insert(log_record->log_tid_);
                break;
            case LogType::INSERT:
            {
                insert_log->deserialize(buffer_.buffer_ + processed_offset);
                std::string table_name(insert_log->table_name_, insert_log->table_name_size_);
                int fd = disk_manager_->get_file_fd(table_name);
                PageId page_id{fd, insert_log->rid_.page_no};
                analyze_process(log_record, page_id);
                page2tab_name.emplace(page_id, table_name);
                break;
            }
            case LogType::DELETE:
            {
                delete_log->deserialize(buffer_.buffer_ + processed_offset);
                std::string table_name(delete_log->table_name_, delete_log->table_name_size_);
                int fd = disk_manager_->get_file_fd(table_name);
                PageId page_id{fd, delete_log->rid_.page_no};
                analyze_process(log_record, page_id);
                page2tab_name.emplace(page_id, table_name);
                break;
            }
            case LogType::UPDATE:
            {
                update_log->deserialize(buffer_.buffer_ + processed_offset);
                std::string table_name(update_log->table_name_, update_log->table_name_size_);
                int fd = disk_manager_->get_file_fd(table_name);
                PageId page_id{fd, update_log->rid_.page_no};
                analyze_process(log_record, page_id);
                page2tab_name.emplace(page_id, table_name);
                break;
            }
            case LogType::CLR:
            {
                CLRLogRecord *clr_log = new CLRLogRecord();
                clr_log->deserialize(buffer_.buffer_ + processed_offset);
                std::string table_name(clr_log->table_name_, clr_log->table_name_size_);
                int fd = disk_manager_->get_file_fd(table_name);
                PageId page_id{fd, clr_log->rid_.page_no};
                analyze_process(log_record, page_id);
                page2tab_name.emplace(page_id, table_name);
                delete clr_log;
                break;
            }
            default:
                throw InternalError("RecoveryManager::analyze: 无效的日志类型");
            }

            // 4. 更新 processed_offset 以便处理下一条日志记录
            processed_offset += log_record->log_tot_len_;
        }

        // 如果缓冲区末尾有未处理的数据，将其移动到开头
        if (processed_offset > 0 && processed_offset < buffer_.offset_)
        {
            memmove(buffer_.buffer_, buffer_.buffer_ + processed_offset, buffer_.offset_ - processed_offset);
        }
        buffer_.offset_ -= processed_offset;
    }
    delete log_record;
    delete insert_log;
    delete delete_log;
    delete update_log;

    // 注意：获取检查点后的正确 min_rec_lsn_
    min_rec_lsn_ = std::max(min_rec_lsn_, checkpoint_lsn);

    // 设置日志
    checkpoint->set_att(att_);
    checkpoint->set_aborted_txns(aborted_txns_);
    checkpoint->set_dpt_with_tab_name(dpt_, page2tab_name);
    checkpoint->set_min_rec_lsn(min_rec_lsn_);

    clean_up();
}

/**
 * @description: 重做所有未落盘的操作
 */
void RecoveryManager::redo()
{
    // 如果没有需要重做的日志，直接返回
    if (min_rec_lsn_ == INVALID_LSN)
    {
        return;
    }
    int file_offset = lsn_mapping_[min_rec_lsn_].first;
    int read_size = 0;

    // 分配日志对象
    LogRecord *log_record = new LogRecord();
    InsertLogRecord *insert_log = new InsertLogRecord();
    DeleteLogRecord *delete_log = new DeleteLogRecord();
    UpdateLogRecord *update_log = new UpdateLogRecord();

    while (true)
    {

        read_size = disk_manager_->read_log(buffer_.buffer_ + buffer_.offset_, LOG_BUFFER_SIZE - buffer_.offset_, file_offset);

        if (read_size <= 0)
        {
            break;
        }
        int processed_offset = 0;
        file_offset += read_size;
        buffer_.offset_ += read_size;

        while (buffer_.offset_ - processed_offset >= LOG_HEADER_SIZE)
        {
            log_record->deserialize(buffer_.buffer_ + processed_offset);

            // 如果日志记录不完整，等待更多数据
            if (buffer_.offset_ - processed_offset < log_record->log_tot_len_)
            {
                break;
            }

            // 重做日志记录
            switch (log_record->log_type_)
            {
            case LogType::INSERT:
                insert_log->deserialize(buffer_.buffer_ + processed_offset);
                redo_insert(insert_log);
                break;
            case LogType::DELETE:
                delete_log->deserialize(buffer_.buffer_ + processed_offset);
                redo_delete(delete_log);
                break;
            case LogType::UPDATE:
                update_log->deserialize(buffer_.buffer_ + processed_offset);
                redo_update(update_log);
                break;
            case LogType::CLR:
            {
                CLRLogRecord *clr_log = new CLRLogRecord();
                clr_log->deserialize(buffer_.buffer_ + processed_offset);
                redo_clr(clr_log);
                delete clr_log;
                break;
            }
            default:
                break;
            }

            // 更新 processed_offset，处理下一条日志
            processed_offset += log_record->log_tot_len_;
        }

        // 如果缓冲区末尾有未处理的数据，将其移动到开头
        if (processed_offset > 0 && processed_offset < buffer_.offset_)
        {
            memmove(buffer_.buffer_, buffer_.buffer_ + processed_offset, buffer_.offset_ - processed_offset);
        }
        buffer_.offset_ -= processed_offset;
    }
    delete log_record;
    delete insert_log;
    delete delete_log;
    delete update_log;

    redo_index();
}

bool RecoveryManager::redo_skip(LogRecord *log_record, PageId &page_id, Page *page)
{
    // 如果不在 DPT 中或 LSN < recLSN，跳过
    auto dpt_entry = dpt_.find(page_id);
    if (dpt_entry == dpt_.end() || dpt_entry->second > log_record->lsn_)
    {
        return true;
    }

    // 如果 pageLSN >= LSN，跳过
    if (page->get_page_lsn() >= log_record->lsn_)
    {
        buffer_pool_manager_->unpin_page(page_id, false);
        return true;
    }

    return false;
}

void RecoveryManager::redo_insert(InsertLogRecord *insert_log)
{
    std::string tab_name(insert_log->table_name_, insert_log->table_name_size_);
    int fd = disk_manager_->get_file_fd(tab_name);
    PageId page_id{fd, insert_log->rid_.page_no};

    auto fh = sm_manager_->fhs_.at(tab_name).get();
    Page *page = buffer_pool_manager_->fetch_page(page_id);
    if (page == nullptr)
    {
        throw InternalError("RecoveryManager::redo_insert: 无法从缓冲池中获取页面");
    }

    if (redo_skip(insert_log, page_id, page))
    {
        return;
    }

    // 重做操作
    auto &tab = sm_manager_->db_.get_table(tab_name);
    int index_len = tab.indexes.size();
    auto &rec = insert_log->insert_value_;
    Rid rid = insert_log->rid_;

    fh->insert_record(rid, rec.data);

    if (index_len > 0)
    {
        tab_name_with_index_.emplace(tab_name);
    }

    // 更新内部映射
    update_rid_lsn_chain(insert_log->rid_, insert_log->lsn_);
    set_record_current_lsn(insert_log->rid_, insert_log->lsn_);

    page->set_page_lsn(insert_log->lsn_);
    buffer_pool_manager_->unpin_page(page_id, true);
}

void RecoveryManager::redo_delete(DeleteLogRecord *delete_log)
{
    std::string tab_name(delete_log->table_name_, delete_log->table_name_size_);
    int fd = disk_manager_->get_file_fd(tab_name);
    PageId page_id{fd, delete_log->rid_.page_no};

    auto fh = sm_manager_->fhs_.at(tab_name).get();
    Page *page = buffer_pool_manager_->fetch_page(page_id);
    if (page == nullptr)
    {
        throw InternalError("RecoveryManager::redo_delete: 无法从缓冲池中获取页面");
    }

    if (redo_skip(delete_log, page_id, page))
    {
        return;
    }

    // 重做操作
    auto &tab = sm_manager_->db_.get_table(tab_name);
    int index_len = tab.indexes.size();
    Rid rid = delete_log->rid_;

    if (index_len > 0)
    {
        tab_name_with_index_.emplace(tab_name);
    }

    fh->delete_record(rid, nullptr);

    // 更新内部映射
    update_rid_lsn_chain(delete_log->rid_, delete_log->lsn_);
    // 删除操作后，从current_lsn映射中移除该RID
    rid_to_current_lsn_.erase(rid);

    page->set_page_lsn(delete_log->lsn_);
    buffer_pool_manager_->unpin_page(page_id, true);
}

void RecoveryManager::redo_update(UpdateLogRecord *update_log)
{
    std::string tab_name(update_log->table_name_, update_log->table_name_size_);
    int fd = disk_manager_->get_file_fd(tab_name);
    PageId page_id{fd, update_log->rid_.page_no};

    auto fh = sm_manager_->fhs_.at(tab_name).get();
    Page *page = buffer_pool_manager_->fetch_page(page_id);
    if (page == nullptr)
    {
        throw InternalError("RecoveryManager::redo_update: 无法从缓冲池中获取页面");
    }

    if (redo_skip(update_log, page_id, page))
    {
        return;
    }

    // 重做操作
    auto &tab = sm_manager_->db_.get_table(tab_name);
    int index_len = tab.indexes.size();
    auto &new_rec = update_log->new_value_;
    Rid rid = update_log->rid_;

    fh->update_record(rid, new_rec.data, nullptr);

    if (index_len > 0)
    {
        tab_name_with_index_.emplace(tab_name);
    }

    // 更新内部映射
    update_rid_lsn_chain(update_log->rid_, update_log->lsn_);
    set_record_current_lsn(update_log->rid_, update_log->lsn_);

    page->set_page_lsn(update_log->lsn_);
    buffer_pool_manager_->unpin_page(page_id, true);
}

void RecoveryManager::redo_clr(CLRLogRecord *clr_log)
{
    std::string tab_name(clr_log->table_name_, clr_log->table_name_size_);
    int fd = disk_manager_->get_file_fd(tab_name);
    PageId page_id{fd, clr_log->rid_.page_no};

    auto fh = sm_manager_->fhs_.at(tab_name).get();
    Page *page = buffer_pool_manager_->fetch_page(page_id);
    if (page == nullptr)
    {
        throw InternalError("RecoveryManager::redo_clr: 无法从缓冲池中获取页面");
    }

    if (redo_skip(clr_log, page_id, page))
    {
        return;
    }

    Rid rid = clr_log->rid_;
    auto &compensated_value = clr_log->compensated_value_;

    switch (clr_log->original_op_type_)
    {
    case LogType::INSERT:
        // CLR for INSERT: 重做删除操作
        fh->delete_record(rid, nullptr);
        // 从current_lsn映射中移除该RID
        rid_to_current_lsn_.erase(rid);
        break;
    case LogType::DELETE:
        // CLR for DELETE: 重做插入操作
        fh->insert_record(rid, compensated_value.data);
        set_record_current_lsn(rid, clr_log->lsn_);
        break;
    case LogType::UPDATE:
        // CLR for UPDATE: 重做更新操作(恢复到old_value)
        fh->update_record(rid, compensated_value.data, nullptr);
        set_record_current_lsn(rid, clr_log->lsn_);
        break;
    default:
        throw InternalError("RecoveryManager::redo_clr: 无效的原始操作类型");
    }

    // 更新LSN链
    update_rid_lsn_chain(rid, clr_log->lsn_);

    page->set_page_lsn(clr_log->lsn_);
    buffer_pool_manager_->unpin_page(page_id, true);
}

void RecoveryManager::redo_index()
{
    for (auto &tab_name : tab_name_with_index_)
    {
        auto &tab = sm_manager_->db_.get_table(tab_name);
        for (auto &index : tab.indexes)
        {
            std::vector<std::string> col_names;
            for (auto col : index.cols)
            {
                col_names.emplace_back(col.name);
            }
            sm_manager_->drop_index(tab_name, col_names, nullptr);
            sm_manager_->create_index(tab_name, col_names, nullptr);
        }
    }
}

/**
 * @description: 回滚未完成的事务
 */
void RecoveryManager::undo()
{
    LogRecord *log_record = new LogRecord();
    InsertLogRecord *insert_log = new InsertLogRecord();
    DeleteLogRecord *delete_log = new DeleteLogRecord();
    UpdateLogRecord *update_log = new UpdateLogRecord();

    AbortLogRecord *undo_log = new AbortLogRecord();

    // 1. 确定崩溃时所有活跃的事务（ATT）
    // 使用优先队列按 lastLSN 对事务进行排序
    std::priority_queue<std::pair<lsn_t, txn_id_t>> lsn_pq;
    for (const auto &[txn_id, last_lsn] : att_)
    {
        lsn_pq.emplace(std::make_pair(last_lsn, txn_id));
    }

    while (!lsn_pq.empty())
    {
        // 2.1 找到 lastLSN 最大的事务
        auto [largest_lsn, txn_id] = lsn_pq.top();
        lsn_pq.pop();

        // 2.2 按 LSN 倒序回滚操作
        // 读取 largest LSN 的日志记录
        int log_offset = lsn_mapping_[largest_lsn].first;
        int log_size = lsn_mapping_[largest_lsn].second;
        disk_manager_->read_log(buffer_.buffer_, log_size, log_offset);
        log_record->deserialize(buffer_.buffer_);

        // 像 abort 一样记录 undo
        // 检查是否是已经有日志的事务
        // 如果没有，添加一个新日志以撤销事务
        if (aborted_txns_.find(txn_id) == aborted_txns_.end())
        {
            aborted_txns_.insert(txn_id);
            // 新的 abort，添加一个新日志
            undo_log->log_tid_ = txn_id;
            undo_log->prev_lsn_ = att_[txn_id];
            lsn_t lsn = log_manager_->add_log_to_buffer(undo_log);
            att_[txn_id] = lsn;
        }

        // 处理日志记录以进行 undo
        switch (log_record->log_type_)
        {
        case LogType::INSERT:
            insert_log->deserialize(buffer_.buffer_);
            if (should_undo_operation(insert_log->rid_, insert_log->lsn_))
            {
                undo_insert(insert_log);
                // 写入CLR，compensated_value为空(因为是删除操作)
                RmRecord empty_record;
                write_clr_and_update_lsn(insert_log, insert_log->rid_,
                                        
                                         empty_record, LogType::INSERT);
            }
            break;
        case LogType::DELETE:
            delete_log->deserialize(buffer_.buffer_);
            if (should_undo_operation(delete_log->rid_, delete_log->lsn_))
            {
                undo_delete(delete_log);
                // 写入CLR，compensated_value为恢复的记录
                write_clr_and_update_lsn(delete_log, delete_log->rid_,
                                         
                                         delete_log->delete_value_, LogType::DELETE);
            }
            break;
        case LogType::UPDATE:
            update_log->deserialize(buffer_.buffer_);
            if (should_undo_operation(update_log->rid_, update_log->lsn_))
            {
                undo_update(update_log);
                // 写入CLR，compensated_value为old_value
                write_clr_and_update_lsn(update_log, update_log->rid_,
                                         
                                         update_log->old_value_, LogType::UPDATE);
            }
            break;
        case LogType::CLR:
        {
            // CLR日志不需要撤销，直接跳转到undoNextLSN
            CLRLogRecord *clr_log = new CLRLogRecord();
            clr_log->deserialize(buffer_.buffer_);
            if (clr_log->undo_next_lsn_ != INVALID_LSN)
            {
                lsn_pq.emplace(std::make_pair(clr_log->undo_next_lsn_, txn_id));
            }
            else
            {
                att_.erase(txn_id);
            }
            delete clr_log;
            continue;
        }
        default:
            break;
        }

        // 如果事务已完全撤销，从 ATT 中移除
        if (log_record->prev_lsn_ == INVALID_LSN)
        {
            log_manager_->flush_log_to_disk();
            att_.erase(txn_id);
        }
        else
        {
            // 将前一个 LSN 添加到优先队列以供后续处理
            lsn_pq.emplace(std::make_pair(log_record->prev_lsn_, txn_id));
        }
    }
    delete log_record;
    delete insert_log;
    delete delete_log;
    delete update_log;
    delete undo_log;

    clean_up();
}

void RecoveryManager::undo_insert(InsertLogRecord *insert_log)
{
    // SmManager::rollback_insert
    std::string table_name(insert_log->table_name_, insert_log->table_name_size_);
    auto fh = sm_manager_->fhs_.at(table_name).get();
    auto &record = insert_log->insert_value_;
    Rid rid = insert_log->rid_;
    // 从索引中删除
    for (auto &index : sm_manager_->db_.get_table(table_name).indexes)
    {
        auto index_name = sm_manager_->get_ix_manager()->get_index_name(table_name, index.cols);
        auto Iih = sm_manager_->ihs_.at(index_name).get();
        char *key = new char[index.col_tot_len];
        int offset = 0;
        for (int i = 0; i < index.col_num; ++i)
        {
            memcpy(key + offset, record.data + index.cols[i].offset, index.cols[i].len);
            offset += index.cols[i].len;
        }
        Iih->delete_entry(key, nullptr);
        delete[] key;
    }
    // 从表中删除
    fh->delete_record(rid, nullptr);

    // 设置页面头中的 lsn（abort lsn）
    fh->set_page_lsn(rid.page_no, att_[insert_log->log_tid_]);
}

void RecoveryManager::undo_delete(DeleteLogRecord *delete_log)
{
    // SmManager::rollback_delete
    std::string table_name(delete_log->table_name_, delete_log->table_name_size_);
    auto fh = sm_manager_->fhs_.at(table_name).get();
    auto &record = delete_log->delete_value_;
    Rid rid = delete_log->rid_;
    // 插入到表中
    fh->insert_record(rid, record.data);
    // 插入到索引中
    for (auto &index : sm_manager_->db_.get_table(table_name).indexes)
    {
        auto index_name = sm_manager_->get_ix_manager()->get_index_name(table_name, index.cols);
        auto Iih = sm_manager_->ihs_.at(index_name).get();
        char *key = new char[index.col_tot_len];
        int offset = 0;
        for (int i = 0; i < index.col_num; ++i)
        {
            memcpy(key + offset, record.data + index.cols[i].offset, index.cols[i].len);
            offset += index.cols[i].len;
        }
        auto is_insert = Iih->insert_entry(key, rid, nullptr);
        if (is_insert == -1)
        {
            // 不应该发生，因为这是已记录的
            throw InternalError("RecoveryManager::undo_delete: 索引条目未找到");
        }
        delete[] key;
    }

    // 设置页面头中的 lsn（abort lsn）
    fh->set_page_lsn(rid.page_no, att_[delete_log->log_tid_]);
}

void RecoveryManager::undo_update(UpdateLogRecord *update_log)
{
    // SmManager::rollback_update
    std::string table_name(update_log->table_name_, update_log->table_name_size_);
    auto fh = sm_manager_->fhs_.at(table_name).get();
    auto &old_record = update_log->old_value_;
    auto &new_record = update_log->new_value_;
    Rid rid = update_log->rid_;

    // 更新表
    fh->update_record(rid, old_record.data, nullptr);
    // 更新索引
    for (auto &index : sm_manager_->db_.get_table(table_name).indexes)
    {
        auto index_name = sm_manager_->get_ix_manager()->get_index_name(table_name, index.cols);
        auto Iih = sm_manager_->ihs_.at(index_name).get();
        char *old_key = new char[index.col_tot_len];
        char *new_key = new char[index.col_tot_len];
        int offset = 0;
        for (int i = 0; i < index.col_num; ++i)
        {
            memcpy(old_key + offset, old_record.data + index.cols[i].offset, index.cols[i].len);
            memcpy(new_key + offset, new_record.data + index.cols[i].offset, index.cols[i].len);
            offset += index.cols[i].len;
        }
        // 检查键是否与之前相同
        if (memcmp(old_key, new_key, index.col_tot_len) == 0)
        {
            delete[] old_key;
            delete[] new_key;
            continue;
        }
        // 检查新键是否重复
        auto is_insert = Iih->insert_entry(old_key, rid, nullptr);
        if (is_insert == -1)
        {
            // 不应该发生，因为这是已记录的
            throw InternalError("RecoveryManager::undo_update: 索引条目未找到");
        }
        Iih->delete_entry(new_key, nullptr);
        delete[] old_key;
        delete[] new_key;
    }

    // 设置页面头中的 lsn（abort lsn）
    fh->set_page_lsn(rid.page_no, att_[update_log->log_tid_]);
}

void RecoveryManager::update_rid_lsn_chain(const Rid &rid, lsn_t lsn)
{
    rid_to_lsn_chain_[rid].push_back(lsn);
}


bool RecoveryManager::should_undo_operation(const Rid &rid, lsn_t log_lsn)
{
    lsn_t current_lsn = get_record_current_lsn(rid);

    // 如果记录不存在（current_lsn == INVALID_LSN），不应该撤销
    if (current_lsn == INVALID_LSN)
    {
        return false;
    }

    // 只有当前记录的LSN等于待撤销日志的LSN时，才执行撤销
    return current_lsn == log_lsn;
}


void RecoveryManager::write_clr_and_update_lsn(LogRecord *original_log, const Rid &rid,
                                               const RmRecord &compensated_value, LogType original_op_type)
{
    // 创建并写入CLR日志
    std::string table_name;
    if (original_op_type == LogType::INSERT)
    {
        InsertLogRecord *insert_log = static_cast<InsertLogRecord *>(original_log);
        table_name = std::string(insert_log->table_name_, insert_log->table_name_size_);
    }
    else if (original_op_type == LogType::DELETE)
    {
        DeleteLogRecord *delete_log = static_cast<DeleteLogRecord *>(original_log);
        table_name = std::string(delete_log->table_name_, delete_log->table_name_size_);
    }
    else if (original_op_type == LogType::UPDATE)
    {
        UpdateLogRecord *update_log = static_cast<UpdateLogRecord *>(original_log);
        table_name = std::string(update_log->table_name_, update_log->table_name_size_);
    }

    CLRLogRecord clr_log(original_log->log_tid_, compensated_value, rid, table_name,
                         original_log->prev_lsn_, original_op_type);
    clr_log.prev_lsn_ = att_[original_log->log_tid_];

    lsn_t clr_lsn = log_manager_->add_log_to_buffer(&clr_log);
    att_[original_log->log_tid_] = clr_lsn;

    // 更新内部映射
    update_rid_lsn_chain(rid, clr_lsn);

    // 根据操作类型更新current_lsn
    if (original_op_type == LogType::INSERT)
    {
        // CLR for INSERT是删除操作，从映射中移除
        rid_to_current_lsn_.erase(rid);
    }
    else
    {
        // CLR for DELETE/UPDATE，更新当前LSN
        set_record_current_lsn(rid, clr_lsn);
    }
}

void RecoveryManager::set_record_current_lsn(const Rid &rid, lsn_t lsn)
{
    rid_to_current_lsn_[rid] = lsn;
}

lsn_t RecoveryManager::get_record_current_lsn(const Rid &rid)
{
    auto it = rid_to_current_lsn_.find(rid);
    if (it != rid_to_current_lsn_.end())
    {
        return it->second;
    }
    return INVALID_LSN; // 记录不存在或已被删除
}