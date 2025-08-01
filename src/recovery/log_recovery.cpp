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
/**
 * @description: analyze阶段，需要获得脏页表（DPT）和未完成的事务列表（ATT）
 */
void RecoveryManager::analyze()
{
    //先获取上一个检查点的信息，并获取静态检查点下一个log的位置
    int file_offset = analyze_checkpoint();
    redo_offset = file_offset; // redo_offset是从静态检查点的下一个log开始
    // 读取的大小
    int read_size = 0;

    LogRecord *log_record = new LogRecord();
    InsertLogRecord *insert_log = new InsertLogRecord();
    DeleteLogRecord *delete_log = new DeleteLogRecord();
    UpdateLogRecord *update_log = new UpdateLogRecord();

    
    //TODO：这里还没有考虑日志文件损坏最后log不完整的问题
    while (true) {// 大循环，读缓存区
        read_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, file_offset);
        if (read_size <= 0)
        {
            break;
        }

        int processed_offset = 0;

        while (read_size - processed_offset >= LOG_HEADER_SIZE)
        {
            log_record->deserialize(buffer_.buffer_ + processed_offset);
            if (read_size - processed_offset < log_record->log_tot_len_)// 不够读完整下一条log
            {
                break;
            }
            
            // 更新最后的lsn和txn
            last_lsn_ = log_record->lsn_;
            if(last_txn_id_ < log_record->log_tid_){
                last_txn_id_ = log_record->log_tid_;
            }
            
            // 记录每个lsn对应的日志记录
            lsn_mapping_[log_record->lsn_] = {file_offset + processed_offset, log_record->log_tot_len_};
            

            //解析log
            switch (log_record->log_type_)
            {
            case LogType::BEGIN:
                {
                    att_[log_record->log_tid_] = log_record->lsn_;
                    break;
                }
            case LogType::COMMIT:
                {
                    att_.erase(log_record->log_tid_);
                    break;
                }
            case LogType::ABORT:
                {
                    att_.erase(log_record->log_tid_);
                    break;
                }
            case LogType::INSERT:
            {
                att_[log_record->log_tid_] = log_record->lsn_;
                insert_log->deserialize(buffer_.buffer_ + processed_offset);
                // 找到在哪个page修改的
                std::string table_name(insert_log->table_name_, insert_log->table_name_size_);
                int fd = disk_manager_->get_file_fd(table_name);
                PageId page_id{fd, insert_log->rid_.page_no};
                // 更新DPT
                update_DPT(log_record, page_id);

                // 记录每个rid对应版本号（用insert的lsn当作版本号）
                rid_lsn_chain_[insert_log->rid_].insert(rid_lsn_chain_[insert_log->rid_].begin(), log_record->lsn_);
                break;
            }
            case LogType::DELETE:
            {
                att_[log_record->log_tid_] = log_record->lsn_;
                delete_log->deserialize(buffer_.buffer_ + processed_offset);

                std::string table_name(delete_log->table_name_, delete_log->table_name_size_);
                int fd = disk_manager_->get_file_fd(table_name);
                PageId page_id{fd, delete_log->rid_.page_no};
                update_DPT(log_record, page_id);
                rid_lsn_chain_.erase(delete_log->rid_); // 删除记录的版本链
                break;
            }
            case LogType::UPDATE:
            {
                att_[log_record->log_tid_] = log_record->lsn_;
                update_log->deserialize(buffer_.buffer_ + processed_offset);
                std::string table_name(update_log->table_name_, update_log->table_name_size_);
                int fd = disk_manager_->get_file_fd(table_name);
                PageId page_id{fd, update_log->rid_.page_no};
                update_DPT(log_record, page_id);
                rid_lsn_chain_[update_log->rid_].insert(rid_lsn_chain_[update_log->rid_].begin(), log_record->lsn_);
                break;
            }
            case LogType::STATIC_CHECKPOINT:
            {
                //不可能有静态检查点了
                throw InternalError("RecoveryManager::analyze: unexpect STATIC_CHECKPOINT");
            }
            default:
                throw InternalError("RecoveryManager::analyze: Invalid log type");
            }
            
            processed_offset += log_record->log_tot_len_;
        }
        // 如果有log读一半
        if (processed_offset > 0 && processed_offset < read_size)
        {
            file_offset += processed_offset;
        }
        else{
            file_offset += read_size; // 读完了，更新偏移量
        }
    }

    delete log_record;
    delete insert_log;
    delete delete_log;
    delete update_log;

    analyze_finish();
}


/**
 * @description: 重做所有未落盘的操作
 * 这里无论是undo还是redo都需要先重做，因为防止部分undo已经刷入磁盘
 * 全部重做有利于undo撤销的时候保持一致性
 */
void RecoveryManager::redo()
{
    //由于静态检查点刷盘，所以从静态检查点下一个log开始redo
    int file_offset = redo_offset;
    int read_size = 0;
    LogRecord *log_record = new LogRecord();
    InsertLogRecord *insert_log = new InsertLogRecord();
    DeleteLogRecord *delete_log = new DeleteLogRecord();
    UpdateLogRecord *update_log = new UpdateLogRecord();
    
    while(true){
        read_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, file_offset);
        if (read_size <= 0)
        {
            break;
        }
        int processed_offset = 0;

        while (read_size - processed_offset >= LOG_HEADER_SIZE)
        {
            log_record->deserialize(buffer_.buffer_ + processed_offset);
            if (read_size - processed_offset < log_record->log_tot_len_)
            {
                break;
            }
            // 如果页面最后LSN大于等于当前日志的LSN，说明这个日志不需要redo
            PageId page_id;
            Page *page = nullptr;
            
            
            if(log_record->log_type_ == LogType::BEGIN || log_record->log_type_ == LogType::COMMIT || log_record->log_type_ == LogType::ABORT || log_record->log_type_ == LogType::STATIC_CHECKPOINT)
            {
                // 这些日志不需要重做
                processed_offset += log_record->log_tot_len_;
                continue;
            }
            else if(log_record->log_type_ == LogType::INSERT)
            {
                insert_log->deserialize(buffer_.buffer_ + processed_offset);
                redo_insert(insert_log);
            }
            else if(log_record->log_type_ == LogType::DELETE)
            {
                delete_log->deserialize(buffer_.buffer_ + processed_offset);
                redo_delete(delete_log);
            }
            else if(log_record->log_type_ == LogType::UPDATE)
            {
                update_log->deserialize(buffer_.buffer_ + processed_offset);
                redo_update(update_log);
            }
            else
            {
                throw InternalError("RecoveryManager::redo: Invalid log type");
            }
            processed_offset += log_record->log_tot_len_;
        }
        if (processed_offset > 0 && processed_offset < read_size)
        {
            file_offset += processed_offset;
        }
        else
        {
            file_offset += read_size; // 读完了，更新偏移量
        }

    }
    redo_index();
    delete log_record;
    delete insert_log;
    delete delete_log;
    delete update_log;
}
bool RecoveryManager::redo_skip(LogRecord *log_record, PageId &page_id, Page *page)
{
    // Skip if not in DPT or LSN < recLSN
    auto dpt_entry = dpt_.find(page_id);
    if (dpt_entry == dpt_.end() || dpt_entry->second > log_record->lsn_)
    {
        return true;
    }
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
        throw InternalError("RecoveryManager::redo_insert: Failed to fetch page for insert log");
    }
    
    if (redo_skip(insert_log, page_id, page))
    {
        return;
    }

    // 2. Redo the operation
    auto &tab = sm_manager_->db_.get_table(tab_name);
    int index_len = tab.indexes.size();
    auto &rec = insert_log->insert_value_;
    Rid rid = insert_log->rid_;
    // Insert into table
    fh->insert_record(rid, rec.data);
    // Insert into index
    if (index_len > 0)
    {
        redo_index_.emplace(tab_name);
    }

    // 3. Update the pageLSN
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
        throw InternalError("RecoveryManager::redo_insert: Failed to fetch page for insert log");
    }

    if (redo_skip(delete_log, page_id, page))
    {
        return;
    }

    auto &tab = sm_manager_->db_.get_table(tab_name);
    int index_len = tab.indexes.size();
    Rid rid = delete_log->rid_;
    // Delete from index
    if (index_len > 0)
    {
        redo_index_.emplace(tab_name);
    }
    fh->delete_record(rid, nullptr);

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

    // 1. Skip or not
    if (redo_skip(update_log, page_id, page))
    {
        return;
    }
    if (page == nullptr)
    {
        throw InternalError("RecoveryManager::redo_insert: Failed to fetch page for insert log");
    }

    auto &tab = sm_manager_->db_.get_table(tab_name);
    int index_len = tab.indexes.size();
    auto &new_rec = update_log->new_value_;
    Rid rid = update_log->rid_;
    fh->update_record(rid, new_rec.data, nullptr);
    if (index_len > 0)
    {
        redo_index_.emplace(tab_name);
    }

    page->set_page_lsn(update_log->lsn_);
    buffer_pool_manager_->unpin_page(page_id, true);
}

void RecoveryManager::redo_index()
{
    for (auto &tab_name : redo_index_)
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

    // 对每个未完成事务，从最新的 LSN 开始向前回退
    for (const auto &[txn_id, last_lsn] : att_) {
        lsn_t curr_lsn = last_lsn;
        while (curr_lsn != INVALID_LSN) {
            // 根据 lsn_mapping_ 拿到文件偏移和长度
            auto [off, sz] = lsn_mapping_[curr_lsn];
            int read_size = disk_manager_->read_log(buffer_.buffer_, sz, off);
            if (read_size < sz) {
                throw InternalError("RecoveryManager::undo: Failed to read log for lsn " + std::to_string(curr_lsn));
            }
            // 先反序列化 base header
            log_record->deserialize(buffer_.buffer_);
            // 如果不是同一个事务，直接退出
            if (log_record->log_tid_ != txn_id) {
                break;
            }
            // 根据类型做 undo
            switch (log_record->log_type_) {
                case LogType::UPDATE: {
                    update_log->deserialize(buffer_.buffer_);
                    undo_update(update_log);
                    break;
                }
                case LogType::INSERT: {
                    insert_log->deserialize(buffer_.buffer_);
                    undo_insert(insert_log);
                    break;
                }
                case LogType::DELETE: {
                    delete_log->deserialize(buffer_.buffer_);
                    undo_delete(delete_log);
                    break;
                }
                case LogType::BEGIN:
                    // 回滚到事务起点，停止回退
                    curr_lsn = INVALID_LSN;
                    continue;
                default:
                    // 对于其它类型直接跳过
                    break;
            }
            // 继续回退
            curr_lsn = log_record->prev_lsn_;
        }
    }

    delete log_record;
    delete insert_log;
    delete delete_log;
    delete update_log;
    cleanup();
}

void RecoveryManager::undo_insert(InsertLogRecord *insert_log)
{
    // SmManager::rollback_insert
    std::string table_name(insert_log->table_name_, insert_log->table_name_size_);
    auto fh = sm_manager_->fhs_.at(table_name).get();
    auto &record = insert_log->insert_value_;
    Rid rid = insert_log->rid_;
    // Delete from index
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
    // Delete from table
    fh->delete_record(rid, nullptr);
    fh->set_page_lsn(rid.page_no, att_[insert_log->log_tid_]);
}

void RecoveryManager::undo_delete(DeleteLogRecord *delete_log)
{
    std::string table_name(delete_log->table_name_, delete_log->table_name_size_);
    auto fh = sm_manager_->fhs_.at(table_name).get();
    auto &record = delete_log->delete_value_;
    Rid rid = delete_log->rid_;
    // Insert into table
    fh->insert_record(rid, record.data);
    // Insert into index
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
            throw InternalError("RecoveryManager::undo_delete: index entry not found");
        }
        delete[] key;
    }
    fh->set_page_lsn(rid.page_no, att_[delete_log->log_tid_]);
}

void RecoveryManager::undo_update(UpdateLogRecord *update_log)
{
    std::string table_name(update_log->table_name_, update_log->table_name_size_);
    auto fh = sm_manager_->fhs_.at(table_name).get();
    auto &old_record = update_log->old_value_;
    auto &new_record = update_log->new_value_;
    Rid rid = update_log->rid_;

    // Update table
    fh->update_record(rid, old_record.data, nullptr);
    // Update index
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
        if (memcmp(old_key, new_key, index.col_tot_len) == 0)
        {
            delete[] old_key;
            delete[] new_key;
            continue;
        }
        auto is_insert = Iih->insert_entry(old_key, rid, nullptr);
        if (is_insert == -1)
        {
            throw InternalError("RecoveryManager::undo_update: index entry not found");
        }
        Iih->delete_entry(new_key, nullptr);
        delete[] old_key;
        delete[] new_key;
    }

    fh->set_page_lsn(rid.page_no, att_[update_log->log_tid_]);
}

/**
 * @description: 查找最近的检查点
 */
int RecoveryManager::analyze_last_checkpoint(lsn_t &latest_ckpt)
{
    //顺便记录上一个静态检查点的LSN
    latest_ckpt = INVALID_LSN;
    int latest_ckpt_offset = 0;
    int offset = 0;
    
    LogRecord base_record;
    int buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
    buffer_.offset_ = 0;
    while (true)
    {
        if (buffer_.offset_ + OFFSET_LOG_DATA > buffer_size)
        {
            buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
            if (buffer_size < OFFSET_LOG_DATA)
            {
                break;
            }
            buffer_.offset_ = 0;
        }

        base_record.deserialize(buffer_.buffer_ + buffer_.offset_);
        if (base_record.log_type_ == LogType::STATIC_CHECKPOINT)
        {
            latest_ckpt_offset = offset;
            latest_ckpt = base_record.lsn_;
        }
        offset += base_record.log_tot_len_;
        buffer_.offset_ += base_record.log_tot_len_;
    }
    return latest_ckpt_offset;
}

// void RecoveryManager::analyze4static_checkpoint(StaticCKPTLogRecord *ckpt_log)
// {
//     // 1. 先找到上一个检查点
//     lsn_t latest_ckpt_lsn = INVALID_LSN;
//     int checkpoint_offset = analyze_last_checkpoint(latest_ckpt_lsn);

//     std::unordered_map<txn_id_t, lsn_t> temp_undo_txn;
//     temp_undo_txn.clear();
//     int min_undo_offset = checkpoint_offset;

//     if (latest_ckpt_lsn != INVALID_LSN)
//     {
//         int offset = checkpoint_offset;
//         LogRecord base_record;
//         int buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
//         buffer_.offset_ = 0;
//         base_record.deserialize(buffer_.buffer_ + buffer_.offset_);
//         if (base_record.log_type_ == LogType::STATIC_CHECKPOINT)
//         {
//             StaticCKPTLogRecord ckpt_log_prev;
//             ckpt_log_prev.deserialize(buffer_.buffer_ + buffer_.offset_);
//             temp_undo_txn = ckpt_log_prev.att_;
//             min_undo_offset = ckpt_log_prev.min_undo_offset_;
//         }
//         else
//         {
//             throw InternalError("Invalid log type for static checkpoint");
//         }
//     }

//     // 2. 先扫描 min_undo_offset 到 checkpoint_offset 区间，收集未完成事务日志
//     if (min_undo_offset < checkpoint_offset)
//     {
//         int offset = min_undo_offset;
//         LogRecord base_record;
//         int buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
//         buffer_.offset_ = 0;
//         while (offset < checkpoint_offset)
//         {
//             if (buffer_.offset_ + OFFSET_LOG_DATA > buffer_size)
//             {
//                 buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
//                 if (buffer_size < OFFSET_LOG_DATA)
//                     break;
//                 buffer_.offset_ = 0;
//             }
//             base_record.deserialize(buffer_.buffer_ + buffer_.offset_);
//             // 只处理temp_undo_txn中的事务
//             if (temp_undo_txn.count(base_record.log_tid_))
//             {
//                 if (base_record.log_type_ == LogType::UPDATE)
//                 {
//                     std::shared_ptr<UpdateLogRecord> log_record = std::make_shared<UpdateLogRecord>();
//                     log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
//                     log_records_.emplace(base_record.lsn_, log_record);
//                 }
//                 else if (base_record.log_type_ == LogType::INSERT)
//                 {
//                     std::shared_ptr<InsertLogRecord> log_record = std::make_shared<InsertLogRecord>();
//                     log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
//                     log_records_.emplace(base_record.lsn_, log_record);
//                 }
//                 else if (base_record.log_type_ == LogType::DELETE)
//                 {
//                     std::shared_ptr<DeleteLogRecord> log_record = std::make_shared<DeleteLogRecord>();
//                     log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
//                     log_records_.emplace(base_record.lsn_, log_record);
//                 }
//                 else if (base_record.log_type_ == LogType::BEGIN)
//                 {
//                     std::shared_ptr<BeginLogRecord> log_record = std::make_shared<BeginLogRecord>();
//                     log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
//                     log_records_.emplace(base_record.lsn_, log_record);
//                 }
//                 else if (base_record.log_type_ == LogType::COMMIT)
//                 {
//                     // 这里的都是undo，不太可能有commit
//                     std::shared_ptr<CommitLogRecord> log_record = std::make_shared<CommitLogRecord>();
//                     log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
//                     log_records_.emplace(base_record.lsn_, log_record);
//                 }
//                 else if (base_record.log_type_ == LogType::ABORT)
//                 {
//                     // 这里的都是undo，不太可能有abort
//                     std::shared_ptr<AbortLogRecord> log_record = std::make_shared<AbortLogRecord>();
//                     log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
//                     log_records_.emplace(base_record.lsn_, log_record);
//                 }
//             }
//             offset += base_record.log_tot_len_;
//             buffer_.offset_ += base_record.log_tot_len_;
//             if (offset >= checkpoint_offset)
//                 break;
//         }
//     }

//     // 3. 再扫描 checkpoint_offset 到结尾，正常分析并更新 temp_undo_txn
//     int offset = checkpoint_offset;
//     LogRecord base_record;
//     int buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
//     buffer_.offset_ = 0;

//     while (true)
//     {
//         if (buffer_.offset_ + OFFSET_LOG_DATA > buffer_size)
//         {
//             buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
//             if (buffer_size < OFFSET_LOG_DATA)
//             {
//                 break;
//             }
//             buffer_.offset_ = 0;
//         }
//         base_record.deserialize(buffer_.buffer_ + buffer_.offset_);

//         if (base_record.log_type_ == LogType::BEGIN)
//         {
//             std::shared_ptr<BeginLogRecord> log_record = std::make_shared<BeginLogRecord>();
//             log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
//             log_records_.emplace(base_record.lsn_, log_record);
//             temp_undo_txn[log_record->log_tid_] = base_record.lsn_;
//         }
//         else if (base_record.log_type_ == LogType::COMMIT)
//         {
//             std::shared_ptr<CommitLogRecord> log_record = std::make_shared<CommitLogRecord>();
//             log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
//             log_records_.emplace(base_record.lsn_, log_record);
//             temp_undo_txn.erase(log_record->log_tid_);
//         }
//         else if (base_record.log_type_ == LogType::ABORT)
//         {
//             std::shared_ptr<AbortLogRecord> log_record = std::make_shared<AbortLogRecord>();
//             log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
//             log_records_.emplace(base_record.lsn_, log_record);
//             temp_undo_txn.erase(log_record->log_tid_);
//         }
//         else if (base_record.log_type_ == LogType::UPDATE)
//         {
//             std::shared_ptr<UpdateLogRecord> log_record = std::make_shared<UpdateLogRecord>();
//             log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
//             log_records_.emplace(base_record.lsn_, log_record);
//             temp_undo_txn[log_record->log_tid_] = base_record.lsn_;
//         }
//         else if (base_record.log_type_ == LogType::INSERT)
//         {
//             std::shared_ptr<InsertLogRecord> log_record = std::make_shared<InsertLogRecord>();
//             log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
//             log_records_.emplace(base_record.lsn_, log_record);
//             temp_undo_txn[log_record->log_tid_] = base_record.lsn_;
//         }
//         else if (base_record.log_type_ == LogType::DELETE)
//         {
//             std::shared_ptr<DeleteLogRecord> log_record = std::make_shared<DeleteLogRecord>();
//             log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
//             log_records_.emplace(base_record.lsn_, log_record);
//             temp_undo_txn[log_record->log_tid_] = base_record.lsn_;
//         }

//         offset += base_record.log_tot_len_;
//         buffer_.offset_ += base_record.log_tot_len_;
//     }

//     // 4. 回溯每个未完成事务，找到最早LSN，写入ckpt_log
//     std::unordered_map<txn_id_t, lsn_t> min_lsn_map;
//     min_lsn_map.clear();
//     min_lsn_map.reserve(temp_undo_txn.size());
//     lsn_t min_lsn = INVALID_LSN;
//     int min_offset_found = 0;

//     for (const auto &kv : temp_undo_txn)
//     {
//         txn_id_t txn_id = kv.first;
//         lsn_t lsn = kv.second;
//         lsn_t curr = lsn;
//         lsn_t txn_min_lsn = lsn;
//         while (curr != INVALID_LSN)
//         {
//             auto it = log_records_.find(curr);
//             if (it == log_records_.end()) // 没有这个，不在undo事务里的日志
//                 break;
//             auto &log_record = it->second;
//             if (log_record->log_tid_ != txn_id) // 不是这个undo日志的
//                 break;
//             txn_min_lsn = curr;
//             curr = log_record->prev_lsn_;
//             if (log_record->log_type_ == LogType::BEGIN) // 找到这个undo事务的begin
//                 break;
//         }
//         min_lsn_map[txn_id] = txn_min_lsn;
//         if (min_lsn == INVALID_LSN || txn_min_lsn < min_lsn)
//         {
//             min_lsn = txn_min_lsn;
//         }
//     }

//     if (min_lsn != INVALID_LSN) // 找offset
//     {
//         int offset = 0;
//         LogRecord base_record;
//         int buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
//         buffer_.offset_ = 0; // 这里可以优化成上一个检查点里面的offset
//         while (true)
//         {
//             if (buffer_.offset_ + OFFSET_LOG_DATA > buffer_size)
//             {
//                 buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
//                 if (buffer_size < OFFSET_LOG_DATA)
//                     break;
//                 buffer_.offset_ = 0;
//             }
//             base_record.deserialize(buffer_.buffer_ + buffer_.offset_);
//             if (base_record.lsn_ == min_lsn && base_record.log_type_ == LogType::BEGIN)
//             {
//                 min_offset_found = offset;
//                 break;
//             }
//             offset += base_record.log_tot_len_;
//             buffer_.offset_ += base_record.log_tot_len_;
//         }
//     }

//     ckpt_log->undo_txn_map_ = min_lsn_map;
//     ckpt_log->min_undo_lsn_ = min_lsn;
//     ckpt_log->min_undo_offset_ = min_offset_found;

//     cleanup();
//     return;
// }

void RecoveryManager::cleanup()
{
    // 清理所有的事务状态和日志记录
    undo_txn_.clear();
    redo_txn_.clear();
    txn_list_.clear();
    log_records_.clear();
    dpt_.clear();
    rid_lsn_chain_.clear();
    redo_logs_map_.clear();
}

void RecoveryManager::update_DPT(LogRecord *log_record, PageId &page_id)
{
    if (dpt_.find(page_id) == dpt_.end()) {
        dpt_[page_id] = log_record->lsn_;
    }
}

int RecoveryManager::analyze_checkpoint()
{
    //最后静态检查点下一条log的偏移量
    int ckp_offset = 0;
    // 缓存区读到的偏移量
    int offset = 0;
    // 每次读出的大小
    int read_size = 0;

    // 读取静态检查点的信息
    lsn_t checkpoint_lsn = INVALID_LSN;
    checkpoint_lsn = disk_manager_->read_checkpoint();
    // 如果之前没有静态检查点，直接返回
    if (checkpoint_lsn == INVALID_LSN)
    {
        return 0;
    }
    
    // 是否找到检查点，到这里了说明肯定找到了
    bool found = false;

    LogRecord *log_record = new LogRecord();
    StaticCKPTLogRecord *checkpoint_log = new StaticCKPTLogRecord();

    while (true)//大循环，是否有剩余读入缓存区
    {
        // 读取大小为LOG_BUFFER_SIZE的log进缓存
        read_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
        // 如果读取的大小小于等于0，说明没有更多数据了
        if (read_size <= 0)
        {
            break;
        }
        
        // 记录读到哪了
        int processed_offset = 0;

        while (read_size - processed_offset >= LOG_HEADER_SIZE) // 小循环，读取缓存区的数据
        {
            log_record->deserialize(buffer_.buffer_ + offset + processed_offset);

            if (read_size - processed_offset < log_record->log_tot_len_)
            {
                // 下一条日志没读完，跳大循环读取新缓存
                break;
            }

            lsn_mapping_[log_record->lsn_] = {offset + processed_offset, log_record->log_tot_len_};

            // 读取到了上次的静态检查点，解析log
            if (log_record->lsn_ == checkpoint_lsn)
            {
                // ***
                ckp_offset = offset + processed_offset + log_record->log_tot_len_;
                
                if (log_record->log_type_ != LogType::STATIC_CHECKPOINT)
                {
                    throw InternalError("RecoveryManager::analyze_checkpoint:error");
                }
                checkpoint_log->deserialize(buffer_.buffer_ + offset + processed_offset);
                //解析 ATT 和 DPT
                att_ = checkpoint_log->att_;
                dpt_ = checkpoint_log->dpt_;
                
                //记录最后的lsn和txn
                last_lsn_ = log_record->lsn_;
                last_txn_id_ = log_record->log_tid_;

                found = true;
                break;
            }
            
            // 继续找下一个log
            processed_offset += log_record->log_tot_len_;
        }

        if (found) break;

        // 如果缓存区里面有没读完的,把offset加上最后一小节
        if (processed_offset > 0 && processed_offset < read_size)
        {
            offset = offset + processed_offset;
        }
        else{
            offset += read_size; // 读完了，更新偏移量
        }
    }
    
    if(!found){
        throw InternalError("RecoveryManager::analyze_checkpoint: logfile break");
    }

    delete log_record;
    delete checkpoint_log;

    return ckp_offset;
}

void RecoveryManager::analyze_finish()
{
    // 继续之前的编号
    if (last_txn_id_ != INVALID_TXN_ID && last_lsn_ != INVALID_LSN)
    {
        txn_manager_->next_txn_id_.store(last_txn_id_ + 1);
        // txn_manager_->next_timestamp_.store(last_txn_id_ + 1);
        log_manager_->global_lsn_.store(last_lsn_ + 1);
        log_manager_->persist_lsn_ = last_lsn_;
    }
}