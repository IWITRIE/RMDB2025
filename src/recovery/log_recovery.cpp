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
    // 找到上一个检查点
    int checkpoint_offset = find_latest_checkpoint_offset(last_checkpoint_);
    // 1.先统计undo-redo事务

    int offset = checkpoint_offset; // 从检查点开始读取日志的偏移量
    LogRecord base_record;
    int buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
    buffer_.offset_ = 0; // 重置缓冲区偏移量

    while (true)
    {
        if (buffer_.offset_ + OFFSET_LOG_DATA > buffer_size) // 不够生成完整一条日志记录
        {
            // 接着上次没读完的地方，继续读取LOG_BUFFER_SIZE这么大的内容
            buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
            // 剩下的都不够放一条了，说明没有了
            if (buffer_size < OFFSET_LOG_DATA)
            {
                break;
            }
            // 重新设置偏移量
            buffer_.offset_ = 0;
        }

        // 这里需不需要两次判断。目前我们还是没有分块阅读！！！TODO

        // 反序列化读取一条日志记录
        base_record.deserialize(buffer_.buffer_ + buffer_.offset_);

        if (base_record.log_type_ == LogType::STATIC_CHECKPOINT)
        {
            std::shared_ptr<StaticCKPTLogRecord> log_record = std::make_shared<StaticCKPTLogRecord>();
            log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
            log_records_.emplace(base_record.lsn_, log_record);
        }
        else if (base_record.log_type_ == LogType::BEGIN)
        {
            std::shared_ptr<BeginLogRecord> log_record = std::make_shared<BeginLogRecord>();
            log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
            log_records_.emplace(base_record.lsn_, log_record);
            undo_txn_.emplace(log_record->log_tid_, base_record.lsn_);
            txn_list_.push_back(log_record->log_tid_);
        }
        else if (base_record.log_type_ == LogType::COMMIT)
        {
            std::shared_ptr<CommitLogRecord> log_record = std::make_shared<CommitLogRecord>();
            log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
            log_records_.emplace(base_record.lsn_, log_record);
            redo_txn_.emplace(log_record->log_tid_, base_record.lsn_);
            undo_txn_.erase(log_record->log_tid_);
        }
        else if (base_record.log_type_ == LogType::ABORT)
        {
            std::shared_ptr<AbortLogRecord> log_record = std::make_shared<AbortLogRecord>();
            log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
            log_records_.emplace(base_record.lsn_, log_record);
            undo_txn_[log_record->log_tid_] = base_record.lsn_;
        }
        else if (base_record.log_type_ == LogType::UPDATE)
        {
            std::shared_ptr<UpdateLogRecord> log_record = std::make_shared<UpdateLogRecord>();
            log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
            log_records_.emplace(base_record.lsn_, log_record);
            undo_txn_[log_record->log_tid_] = base_record.lsn_;
            // DPT维护
            std::string table_name(log_record->table_name_, log_record->table_name_size_);
            auto it = sm_manager_->fhs_.find(table_name);
            RmFileHandle* fh;
            if (it == sm_manager_->fhs_.end() || it->second == nullptr)
            {
                std::cout << "Table file not found for table: " << table_name << std::endl;
                offset += base_record.log_tot_len_;
                buffer_.offset_ += base_record.log_tot_len_;
                continue;
            }
            else
            {
                fh = it->second.get();
                // 安全使用 fh
            }
            PageId pid = {fh->GetFd(), log_record->rid_.page_no};
            if (dpt_.find(pid) == dpt_.end())
            {
                dpt_[pid] = base_record.lsn_;
            }
        }
        else if (base_record.log_type_ == LogType::INSERT)
        {
            std::shared_ptr<InsertLogRecord> log_record = std::make_shared<InsertLogRecord>();
            log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
            log_records_.emplace(base_record.lsn_, log_record);
            undo_txn_[log_record->log_tid_] = base_record.lsn_;
            // DPT维护
            std::string table_name(log_record->table_name_, log_record->table_name_size_);
            // auto fh = sm_manager_->fhs_[table_name].get();
            RmFileHandle *fh;
            auto it = sm_manager_->fhs_.find(table_name);
            if (it == sm_manager_->fhs_.end() || it->second == nullptr)
            {
                std::cout << "Table file not found for table: " << table_name << std::endl;
                offset += base_record.log_tot_len_;
                buffer_.offset_ += base_record.log_tot_len_;
                continue;
            }
            else
            {
                auto fh = it->second.get();
                // 安全使用 fh
            }

            PageId pid = {fh->GetFd(), log_record->rid_.page_no};
            if (dpt_.find(pid) == dpt_.end())
            {
                dpt_[pid] = base_record.lsn_;
            }
        }
        else if (base_record.log_type_ == LogType::DELETE)
        {
            std::shared_ptr<DeleteLogRecord> log_record = std::make_shared<DeleteLogRecord>();
            log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
            log_records_.emplace(base_record.lsn_, log_record);
            undo_txn_[log_record->log_tid_] = base_record.lsn_;
            // DPT维护
            std::string table_name(log_record->table_name_, log_record->table_name_size_);
            // auto fh = sm_manager_->fhs_[table_name].get();
            RmFileHandle *fh;
            auto it = sm_manager_->fhs_.find(table_name);
            if (it == sm_manager_->fhs_.end() || it->second == nullptr)
            {
                std::cout << "Table file not found for table: " << table_name << std::endl;
                offset += base_record.log_tot_len_;
                buffer_.offset_ += base_record.log_tot_len_;
                continue;
            }
            else
            {
                auto fh = it->second.get();
                // 安全使用 fh
            }

            PageId pid = {fh->GetFd(), log_record->rid_.page_no};
            if (dpt_.find(pid) == dpt_.end())
            {
                dpt_[pid] = base_record.lsn_;
            }
        }
        else
        {
            throw InternalError("Invalid log type");
        }
        // 更新偏移量
        offset += base_record.log_tot_len_;
        buffer_.offset_ += base_record.log_tot_len_;
    }

    for (auto &lsn_log_record : log_records_)
    {
        auto &log_record = lsn_log_record.second;
        if (log_record->log_type_ == LogType::BEGIN || log_record->log_type_ == LogType::COMMIT || log_record->log_type_ == LogType::ABORT)
        {
            continue;
        }

        // 记录脏夜id和表名
        page_id_t page_id;
        std::string table_name;
        if (log_record->log_type_ == LogType::UPDATE)
        {
            std::shared_ptr<UpdateLogRecord> update_log_record = std::dynamic_pointer_cast<UpdateLogRecord>(log_record);
            page_id = update_log_record->rid_.page_no;
            table_name = std::string(update_log_record->table_name_, update_log_record->table_name_size_);
        }
        else if (log_record->log_type_ == LogType::INSERT)
        {
            std::shared_ptr<InsertLogRecord> insert_log_record = std::dynamic_pointer_cast<InsertLogRecord>(log_record);
            page_id = insert_log_record->rid_.page_no;
            table_name = std::string(insert_log_record->table_name_, insert_log_record->table_name_size_);
        }
        else if (log_record->log_type_ == LogType::DELETE)
        {
            std::shared_ptr<DeleteLogRecord> delete_log_record = std::dynamic_pointer_cast<DeleteLogRecord>(log_record);
            page_id = delete_log_record->rid_.page_no;
            table_name = std::string(delete_log_record->table_name_, delete_log_record->table_name_size_);
        }
        // auto fh = sm_manager_->fhs_[table_name].get();
        // if (fh == nullptr)
        // {
        //     std::cout << "Table file not found for table: " << table_name << std::endl;
        //     continue;
        // }
        RmFileHandle *fh;
        auto it = sm_manager_->fhs_.find(table_name);
        if (it == sm_manager_->fhs_.end() || it->second == nullptr)
        {
            std::cout << "Table file not found for table: " << table_name << std::endl;
            continue;
            continue;
        }
        else
        {
            fh = it->second.get();
            // 安全使用 fh
        }
        
        
        
        PageId pid = {fh->GetFd(), page_id};
        if (redo_logs_map_.find(pid) == redo_logs_map_.end())
        {
            redo_logs_map_.emplace(pid, RedoLogsInPage());
            redo_logs_map_[pid].table_file_ = fh;
        }
        // 这里redo_logs_map_先存所有涉及写操作的日志记录，在后面在redo-undo区分
        redo_logs_map_[pid].redo_logs_.push_back(lsn_log_record.first);
    }
}

/**
 * @description: 重做所有未落盘的操作
 * 这里无论是undo还是redo都需要先重做，因为防止部分undo已经刷入磁盘
 * 全部重做有利于undo撤销的时候保持一致性
 */
void RecoveryManager::redo()
{
    // 遍历DPT，只对pageLSN < logLSN的日志重做
    for (auto &entry : dpt_)
    {
        PageId pid = entry.first;
        lsn_t recLSN = entry.second;
        // 检查表是否存在
        // auto &redo_logs_in_page = redo_logs_map_[pid];
        auto it = redo_logs_map_.find(pid);
        if (it == redo_logs_map_.end())
        {
            std::cout << "Warning: No redo logs found for page: " << pid.page_no << " in file descriptor: " << pid.fd << std::endl;
            continue;
        }
        auto &redo_logs_in_page = it->second;
        auto *table_file = redo_logs_in_page.table_file_;
        if (table_file == nullptr)
        {
            std::cout << "Warning: Table file not found for fd: " << pid.fd << std::endl;
            continue;
        }

        auto &redo_logs = redo_logs_in_page.redo_logs_;
        for (auto &lsn : redo_logs)
        {
            auto &log_record = log_records_[lsn];
            // 获取当前页面的pageLSN
            RmPageHandle rph = table_file->fetch_page_handle(pid.page_no); // 你需要保证有这个接口
            lsn_t page_lsn = rph.page->get_page_lsn(); // 获取当前页面的LSN
            if (page_lsn >= lsn)
            {
                continue; // 只重做pageLSN < logLSN的日志
            }
            if (log_record->log_type_ == LogType::UPDATE)
            {
                std::shared_ptr<UpdateLogRecord> update_log_record = std::dynamic_pointer_cast<UpdateLogRecord>(log_record);
                table_file->update_record(update_log_record->rid_, update_log_record->new_value_.data, nullptr);
            }
            else if (log_record->log_type_ == LogType::INSERT)
            {
                std::shared_ptr<InsertLogRecord> insert_log_record = std::dynamic_pointer_cast<InsertLogRecord>(log_record);
                table_file->insert_record(insert_log_record->rid_, insert_log_record->insert_value_.data);
            }
            else if (log_record->log_type_ == LogType::DELETE)
            {
                std::shared_ptr<DeleteLogRecord> delete_log_record = std::dynamic_pointer_cast<DeleteLogRecord>(log_record);
                table_file->delete_record(delete_log_record->rid_, nullptr);
            }
        }
    }
}

/**
 * @description: 回滚未完成的事务
 */
void RecoveryManager::undo()
{

    // 取出所有undo的事务
    std::vector<txn_id_t> undo_txn_list;
    for (auto &txn_id : txn_list_)
    {
        if (undo_txn_.find(txn_id) != undo_txn_.end())
        {
            undo_txn_list.push_back(txn_id);
        }
    }

    for (txn_id_t txn_id : undo_txn_list)
    {
        lsn_t curr_lsn = undo_txn_[txn_id];
        while (txn_id != INVALID_LSN)
        {
            auto &log_record = log_records_[curr_lsn];
            if (!log_record)
                break;
            if (log_record->log_type_ == LogType::UPDATE)
            {
                std::shared_ptr<UpdateLogRecord> update_log_record = std::dynamic_pointer_cast<UpdateLogRecord>(log_record);
                std::string table_name(update_log_record->table_name_, update_log_record->table_name_size_);
                // RmFileHandle *table_file = sm_manager_->fhs_[table_name].get();
                auto it = sm_manager_->fhs_.find(table_name);
                RmFileHandle *table_file;
                if (it == sm_manager_->fhs_.end() || it->second == nullptr)
                {
                    std::cout << "Table file not found for table: " << table_name << std::endl;
                    curr_lsn = log_record->prev_lsn_;
                    continue;
                }
                else
                {
                    table_file = it->second.get();
                    // 安全使用 fh
                }
                // if (table_file == nullptr)
                // {
                //     std::cout << "Table file not found for table: " << table_name << std::endl;
                //     curr_lsn = log_record->prev_lsn_;
                //     continue;
                // }
                table_file->update_record(update_log_record->rid_, update_log_record->old_value_.data, nullptr);
            }
            else if (log_record->log_type_ == LogType::INSERT)
            {
                std::shared_ptr<InsertLogRecord> insert_log_record = std::dynamic_pointer_cast<InsertLogRecord>(log_record);
                std::string table_name(insert_log_record->table_name_, insert_log_record->table_name_size_);
                // RmFileHandle *table_file = sm_manager_->fhs_[table_name].get();
                // if (table_file == nullptr)
                // {
                //     std::cout << "Table file not found for table: " << table_name << std::endl;
                //     curr_lsn = log_record->prev_lsn_;
                //     continue;
                // }
                auto it = sm_manager_->fhs_.find(table_name);
                RmFileHandle *table_file;
                if (it == sm_manager_->fhs_.end() || it->second == nullptr)
                {
                    std::cout << "Table file not found for table: " << table_name << std::endl;
                    curr_lsn = log_record->prev_lsn_;
                    continue;
                }
                else
                {
                    table_file = it->second.get();
                    // 安全使用 fh
                }
                table_file->delete_record(insert_log_record->rid_, nullptr);
            }
            else if (log_record->log_type_ == LogType::DELETE)
            {
                std::shared_ptr<DeleteLogRecord> delete_log_record = std::dynamic_pointer_cast<DeleteLogRecord>(log_record);
                std::string table_name(delete_log_record->table_name_, delete_log_record->table_name_size_);
                // RmFileHandle *table_file = sm_manager_->fhs_[table_name].get();
                // if (table_file == nullptr)
                // {
                //     std::cout << "Table file not found for table: " << table_name << std::endl;
                //     curr_lsn = log_record->prev_lsn_;
                //     continue;
                // }
                auto it = sm_manager_->fhs_.find(table_name);
                RmFileHandle *table_file;
                if (it == sm_manager_->fhs_.end() || it->second == nullptr)
                {
                    std::cout << "Table file not found for table: " << table_name << std::endl;
                    curr_lsn = log_record->prev_lsn_;
                    continue;
                }
                else
                {
                    table_file = it->second.get();
                    // 安全使用 fh
                }
                table_file->insert_record(delete_log_record->rid_, delete_log_record->delete_value_.data);
            }
            curr_lsn = log_record->prev_lsn_;
        }
    }
    // 如果没有事务要干，就跳过下面的索引重构
    if (redo_txn_.size() == 0 && undo_txn_.size() == 0)
    {
        return;
    }
    // 删除索引，重新建立索引，这样能根本上防止索引树里面的数据不一致性
    for (auto &table : sm_manager_->fhs_)
    {
        TabMeta tab;
        try
        {
            tab = sm_manager_->db_.get_table(table.first);
        }
        catch (TableNotFoundError &e)
        {
            std::cout << "1Table not found: " << table.first << std::endl;
            // 如果表不存在，跳过
            continue;
        }
        std::vector<IndexMeta> indexes = tab.indexes;
        for (auto &index : indexes)
        {
            std::vector<std::string> index_cols;
            for (auto &col : index.cols)
            {
                index_cols.push_back(col.name);
            }
            // 先检查index存不存在
            if (!sm_manager_->get_ix_manager()->exists(table.first, index_cols))
            {
                std::cout << "Index not found: " << table.first << ".(";
                for (size_t i = 0; i < index_cols.size(); ++i)
                {
                    if (i > 0)
                        std::cout << ", ";
                    std::cout << index_cols[i];
                }
                std::cout << ")" << std::endl;
            }
            else
            {
                sm_manager_->drop_index(table.first, index.cols, nullptr);
            }
            sm_manager_->create_index(table.first, index_cols, nullptr);
        }
    }
    
}

/**
 * @description: 查找最近的检查点
 */
int RecoveryManager::find_latest_checkpoint_offset(lsn_t &latest_ckpt)
{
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