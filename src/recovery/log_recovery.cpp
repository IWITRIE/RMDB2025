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

    // 读取上一个检查点的undo_txn_map_，恢复未完成事务
    StaticCKPTLogRecord ckpt_log;
    int min_undo_offset = checkpoint_offset;
    std::unordered_map<txn_id_t, lsn_t> undo_txn_from_ckpt;
    undo_txn_from_ckpt.clear();
    if (last_checkpoint_ != INVALID_LSN)
    {
        int offset = checkpoint_offset;
        LogRecord base_record;
        int buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
        buffer_.offset_ = 0;
        base_record.deserialize(buffer_.buffer_ + buffer_.offset_);
        if (base_record.log_type_ == LogType::STATIC_CHECKPOINT)
        {
            ckpt_log.deserialize(buffer_.buffer_ + buffer_.offset_);
            undo_txn_from_ckpt = ckpt_log.undo_txn_map_;
            min_undo_offset = ckpt_log.min_undo_offset_;
        }
    }

    // 第一次扫描：从min_undo_offset到checkpoint_offset，只恢复undo_txn_map_中的事务日志
    {
        int offset = min_undo_offset;
        LogRecord base_record;
        int buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
        buffer_.offset_ = 0;
        while (offset < checkpoint_offset)
        {
            if (buffer_.offset_ + OFFSET_LOG_DATA > buffer_size)
            {
                buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
                if (buffer_size < OFFSET_LOG_DATA)
                    break;
                buffer_.offset_ = 0;
            }
            base_record.deserialize(buffer_.buffer_ + buffer_.offset_);
            // 只处理undo_txn_map_中的事务
            if (undo_txn_from_ckpt.count(base_record.log_tid_))
            {
                if (base_record.log_type_ == LogType::UPDATE)
                {
                    std::shared_ptr<UpdateLogRecord> log_record = std::make_shared<UpdateLogRecord>();
                    log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
                    log_records_.emplace(base_record.lsn_, log_record);

                    rid_lsn_chain_[log_record->rid_].insert(rid_lsn_chain_[log_record->rid_].begin(), base_record.lsn_);
                }
                else if (base_record.log_type_ == LogType::INSERT)
                {
                    std::shared_ptr<InsertLogRecord> log_record = std::make_shared<InsertLogRecord>();
                    log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
                    log_records_.emplace(base_record.lsn_, log_record);

                    rid_lsn_chain_[log_record->rid_].insert(rid_lsn_chain_[log_record->rid_].begin(), base_record.lsn_);
                }
                else if (base_record.log_type_ == LogType::DELETE)
                {
                    std::shared_ptr<DeleteLogRecord> log_record = std::make_shared<DeleteLogRecord>();
                    log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
                    log_records_.emplace(base_record.lsn_, log_record);

                    rid_lsn_chain_[log_record->rid_].insert(rid_lsn_chain_[log_record->rid_].begin(), base_record.lsn_);
                }
                else if (base_record.log_type_ == LogType::BEGIN)
                {
                    std::shared_ptr<BeginLogRecord> log_record = std::make_shared<BeginLogRecord>();
                    log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
                    log_records_.emplace(base_record.lsn_, log_record);
                }
                else if (base_record.log_type_ == LogType::COMMIT)
                {
                    std::shared_ptr<CommitLogRecord> log_record = std::make_shared<CommitLogRecord>();
                    log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
                    log_records_.emplace(base_record.lsn_, log_record);
                }
                else if (base_record.log_type_ == LogType::ABORT)
                {
                    std::shared_ptr<AbortLogRecord> log_record = std::make_shared<AbortLogRecord>();
                    log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
                    log_records_.emplace(base_record.lsn_, log_record);
                }
            }
            offset += base_record.log_tot_len_;
            buffer_.offset_ += base_record.log_tot_len_;
            if (offset >= checkpoint_offset)
                break;
        }
    }

    // 第二次扫描：从checkpoint_offset到结尾，正常分析
    int offset = checkpoint_offset;
    LogRecord base_record;
    int buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
    buffer_.offset_ = 0; // 重置缓冲区偏移量

    // 新增：记录每个rid的lsn倒序链
    rid_lsn_chain_.clear();

    while (true)
    {
        if (buffer_.offset_ + OFFSET_LOG_DATA > buffer_size) // 不够生成完整一条日志记录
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
            std::string table_name(log_record->table_name_, log_record->table_name_size_);

            rid_lsn_chain_[log_record->rid_].insert(rid_lsn_chain_[log_record->rid_].begin(), base_record.lsn_);

            auto it = sm_manager_->fhs_.find(table_name);
            RmFileHandle *fh;
            if (it == sm_manager_->fhs_.end() || (*it).second == nullptr)
            {
                std::cout << "Table file not found for table: " << table_name << std::endl;
                offset += base_record.log_tot_len_;
                buffer_.offset_ += base_record.log_tot_len_;
                continue;
            }
            else
            {
                fh = (*it).second.get();
            }

            PageId pid = {fh->GetFd(), log_record->rid_.page_no};
            if (dpt_.find(pid) == dpt_.end())
            {
                dpt_[pid] = base_record.lsn_; // 会记录第一次出现的
            }
        }
        else if (base_record.log_type_ == LogType::INSERT)
        {
            std::shared_ptr<InsertLogRecord> log_record = std::make_shared<InsertLogRecord>();
            log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
            log_records_.emplace(base_record.lsn_, log_record);
            undo_txn_[log_record->log_tid_] = base_record.lsn_;
            std::string table_name(log_record->table_name_, log_record->table_name_size_);

            rid_lsn_chain_[log_record->rid_].insert(rid_lsn_chain_[log_record->rid_].begin(), base_record.lsn_);

            RmFileHandle *fh;
            auto it = sm_manager_->fhs_.find(table_name);
            if (it == sm_manager_->fhs_.end() || (*it).second == nullptr)
            {
                std::cout << "Table file not found for table: " << table_name << std::endl;
                offset += base_record.log_tot_len_;
                buffer_.offset_ += base_record.log_tot_len_;
                continue;
            }
            else
            {
                fh = (*it).second.get();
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
            std::string table_name(log_record->table_name_, log_record->table_name_size_);

            rid_lsn_chain_[log_record->rid_].insert(rid_lsn_chain_[log_record->rid_].begin(), base_record.lsn_);

            RmFileHandle *fh;
            auto it = sm_manager_->fhs_.find(table_name);
            if (it == sm_manager_->fhs_.end() || (*it).second == nullptr)
            {
                std::cout << "Table file not found for table: " << table_name << std::endl;
                offset += base_record.log_tot_len_;
                buffer_.offset_ += base_record.log_tot_len_;
                continue;
            }
            else
            {
                fh = (*it).second.get();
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
        if (log_record->log_type_ == LogType::BEGIN || log_record->log_type_ == LogType::COMMIT || log_record->log_type_ == LogType::ABORT || log_record->log_type_ == LogType::STATIC_CHECKPOINT)
        {
            // 这些日志不需要记录到redo_logs_map_中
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

        RmFileHandle *fh;
        auto it = sm_manager_->fhs_.find(table_name);
        if (it == sm_manager_->fhs_.end() || (*it).second == nullptr)
        {
            std::cout << "Table file not found for table: " << table_name << std::endl;
            continue;
        }
        else
        {
            fh = (*it).second.get();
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
            lsn_t page_lsn = rph.page->get_page_lsn();                     // 获取当前页面的LSN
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

    // 记录所有要做的lsn和log
    std::map<lsn_t, std::shared_ptr<LogRecord>> undo_logs_map_;

    for (txn_id_t txn_id : undo_txn_list)
    {
        lsn_t curr_lsn = undo_txn_[txn_id]; // 现在是这个事务最新的lsn
        while (curr_lsn != INVALID_LSN)
        {
            auto &log_record = log_records_[curr_lsn];
            if (!log_record)
                break;
            // 只对UPDATE/INSERT/DELETE做undo
            if (log_record->log_type_ == LogType::UPDATE ||
                log_record->log_type_ == LogType::INSERT ||
                log_record->log_type_ == LogType::DELETE)
            {
                // 放进undo_logs_map_里面
                undo_logs_map_[curr_lsn] = log_record;
            }

            if (log_record->log_type_ == LogType::BEGIN)
            {
                // 到达事务起点，停止回溯
                break;
            }
            curr_lsn = log_record->prev_lsn_;
        }
    }

    // 如果没有事务要干，就跳过下面的索引重构
    if (redo_txn_.size() == 0 && undo_txn_.size() == 0)
    {
        return;
    }

    // 现在undo_logs_map_里面是顺序的lsn和log，我们倒叙undo
    for (auto it = undo_logs_map_.rbegin(); it != undo_logs_map_.rend(); ++it)
    {
        lsn_t lsn = it->first;
        auto &log_record = it->second;
        Rid rid;
        // 先获取rid
        if (log_record->log_type_ == LogType::UPDATE)
        {
            std::shared_ptr<UpdateLogRecord> update_log_record = std::dynamic_pointer_cast<UpdateLogRecord>(log_record);
            rid = update_log_record->rid_;
        }
        else if (log_record->log_type_ == LogType::INSERT)
        {
            std::shared_ptr<InsertLogRecord> insert_log_record = std::dynamic_pointer_cast<InsertLogRecord>(log_record);
            rid = insert_log_record->rid_;
        }
        else if (log_record->log_type_ == LogType::DELETE)
        {
            std::shared_ptr<DeleteLogRecord> delete_log_record = std::dynamic_pointer_cast<DeleteLogRecord>(log_record);
            rid = delete_log_record->rid_;
        }

        // 如果是lsn链最前面，则撤销
        if (rid_lsn_chain_[rid].front() == lsn)
        {
            // 只需要删除最前面的lsn记录
            if (log_record->log_type_ == LogType::UPDATE)
            {
                // 撤销UPDATE：恢复old_value
                std::shared_ptr<UpdateLogRecord> update_log_record = std::dynamic_pointer_cast<UpdateLogRecord>(log_record);
                std::string table_name(update_log_record->table_name_, update_log_record->table_name_size_);
                auto it = sm_manager_->fhs_.find(table_name);
                if (it != sm_manager_->fhs_.end() && it->second != nullptr)
                {
                    RmFileHandle *fh = it->second.get();
                    fh->update_record(update_log_record->rid_, update_log_record->old_value_.data, nullptr);
                }
            }
            else if (log_record->log_type_ == LogType::INSERT)
            {
                // 撤销INSERT：删除插入的记录
                std::shared_ptr<InsertLogRecord> insert_log_record = std::dynamic_pointer_cast<InsertLogRecord>(log_record);
                std::string table_name(insert_log_record->table_name_, insert_log_record->table_name_size_);
                auto it = sm_manager_->fhs_.find(table_name);
                if (it != sm_manager_->fhs_.end() && it->second != nullptr)
                {
                    RmFileHandle *fh = it->second.get();
                    fh->delete_record(insert_log_record->rid_, nullptr);
                }
            }
            else if (log_record->log_type_ == LogType::DELETE)
            {
                // 撤销DELETE：恢复被删除的记录
                std::shared_ptr<DeleteLogRecord> delete_log_record = std::dynamic_pointer_cast<DeleteLogRecord>(log_record);
                std::string table_name(delete_log_record->table_name_, delete_log_record->table_name_size_);
                auto it = sm_manager_->fhs_.find(table_name);
                if (it != sm_manager_->fhs_.end() && it->second != nullptr)
                {
                    RmFileHandle *fh = it->second.get();
                    fh->insert_record(delete_log_record->rid_, delete_log_record->delete_value_.data);
                }
            }
            // 删除最前面的lsn记录
            rid_lsn_chain_[rid].erase(rid_lsn_chain_[rid].begin()); // 删除最前面的lsn
        }
        // 不是最前面，则说明对这个rid位置，有一个lsn记录不需要undo，保留那个redo即可
        else
        {
            // 这里不需要做任何操作，因为这个lsn已经被保留在redo_logs_map_中了
            // 只需要在redo阶段处理即可
        }
    }

    // TODO：待优化
    //  删除索引，重新建立索引，这样能根本上防止索引树里面的数据不一致性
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
    latest_ckpt = INVALID_LSN;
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

void RecoveryManager::analyze4static_checkpoint(StaticCKPTLogRecord *ckpt_log)
{
    // 1. 先找到上一个检查点
    lsn_t latest_ckpt_lsn = INVALID_LSN;
    int checkpoint_offset = find_latest_checkpoint_offset(latest_ckpt_lsn);

    std::unordered_map<txn_id_t, lsn_t> temp_undo_txn;
    temp_undo_txn.clear();
    int min_undo_offset = checkpoint_offset;

    if (latest_ckpt_lsn != INVALID_LSN)
    {
        int offset = checkpoint_offset;
        LogRecord base_record;
        int buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
        buffer_.offset_ = 0;
        base_record.deserialize(buffer_.buffer_ + buffer_.offset_);
        if (base_record.log_type_ == LogType::STATIC_CHECKPOINT)
        {
            StaticCKPTLogRecord ckpt_log_prev;
            ckpt_log_prev.deserialize(buffer_.buffer_ + buffer_.offset_);
            temp_undo_txn = ckpt_log_prev.undo_txn_map_;
            min_undo_offset = ckpt_log_prev.min_undo_offset_;
        }
        else
        {
            throw InternalError("Invalid log type for static checkpoint");
        }
    }

    // 2. 先扫描 min_undo_offset 到 checkpoint_offset 区间，收集未完成事务日志
    if (min_undo_offset < checkpoint_offset)
    {
        int offset = min_undo_offset;
        LogRecord base_record;
        int buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
        buffer_.offset_ = 0;
        while (offset < checkpoint_offset)
        {
            if (buffer_.offset_ + OFFSET_LOG_DATA > buffer_size)
            {
                buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
                if (buffer_size < OFFSET_LOG_DATA)
                    break;
                buffer_.offset_ = 0;
            }
            base_record.deserialize(buffer_.buffer_ + buffer_.offset_);
            // 只处理temp_undo_txn中的事务
            if (temp_undo_txn.count(base_record.log_tid_))
            {
                if (base_record.log_type_ == LogType::UPDATE)
                {
                    std::shared_ptr<UpdateLogRecord> log_record = std::make_shared<UpdateLogRecord>();
                    log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
                    log_records_.emplace(base_record.lsn_, log_record);
                }
                else if (base_record.log_type_ == LogType::INSERT)
                {
                    std::shared_ptr<InsertLogRecord> log_record = std::make_shared<InsertLogRecord>();
                    log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
                    log_records_.emplace(base_record.lsn_, log_record);
                }
                else if (base_record.log_type_ == LogType::DELETE)
                {
                    std::shared_ptr<DeleteLogRecord> log_record = std::make_shared<DeleteLogRecord>();
                    log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
                    log_records_.emplace(base_record.lsn_, log_record);
                }
                else if (base_record.log_type_ == LogType::BEGIN)
                {
                    std::shared_ptr<BeginLogRecord> log_record = std::make_shared<BeginLogRecord>();
                    log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
                    log_records_.emplace(base_record.lsn_, log_record);
                }
                else if (base_record.log_type_ == LogType::COMMIT)
                {
                    // 这里的都是undo，不太可能有commit
                    std::shared_ptr<CommitLogRecord> log_record = std::make_shared<CommitLogRecord>();
                    log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
                    log_records_.emplace(base_record.lsn_, log_record);
                }
                else if (base_record.log_type_ == LogType::ABORT)
                {
                    // 这里的都是undo，不太可能有abort
                    std::shared_ptr<AbortLogRecord> log_record = std::make_shared<AbortLogRecord>();
                    log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
                    log_records_.emplace(base_record.lsn_, log_record);
                }
            }
            offset += base_record.log_tot_len_;
            buffer_.offset_ += base_record.log_tot_len_;
            if (offset >= checkpoint_offset)
                break;
        }
    }

    // 3. 再扫描 checkpoint_offset 到结尾，正常分析并更新 temp_undo_txn
    int offset = checkpoint_offset;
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

        if (base_record.log_type_ == LogType::BEGIN)
        {
            std::shared_ptr<BeginLogRecord> log_record = std::make_shared<BeginLogRecord>();
            log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
            log_records_.emplace(base_record.lsn_, log_record);
            temp_undo_txn[log_record->log_tid_] = base_record.lsn_;
        }
        else if (base_record.log_type_ == LogType::COMMIT)
        {
            std::shared_ptr<CommitLogRecord> log_record = std::make_shared<CommitLogRecord>();
            log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
            log_records_.emplace(base_record.lsn_, log_record);
            temp_undo_txn.erase(log_record->log_tid_);
        }
        else if (base_record.log_type_ == LogType::ABORT)
        {
            std::shared_ptr<AbortLogRecord> log_record = std::make_shared<AbortLogRecord>();
            log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
            log_records_.emplace(base_record.lsn_, log_record);
            temp_undo_txn.erase(log_record->log_tid_);
        }
        else if (base_record.log_type_ == LogType::UPDATE)
        {
            std::shared_ptr<UpdateLogRecord> log_record = std::make_shared<UpdateLogRecord>();
            log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
            log_records_.emplace(base_record.lsn_, log_record);
            temp_undo_txn[log_record->log_tid_] = base_record.lsn_;
        }
        else if (base_record.log_type_ == LogType::INSERT)
        {
            std::shared_ptr<InsertLogRecord> log_record = std::make_shared<InsertLogRecord>();
            log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
            log_records_.emplace(base_record.lsn_, log_record);
            temp_undo_txn[log_record->log_tid_] = base_record.lsn_;
        }
        else if (base_record.log_type_ == LogType::DELETE)
        {
            std::shared_ptr<DeleteLogRecord> log_record = std::make_shared<DeleteLogRecord>();
            log_record->deserialize(buffer_.buffer_ + buffer_.offset_);
            log_records_.emplace(base_record.lsn_, log_record);
            temp_undo_txn[log_record->log_tid_] = base_record.lsn_;
        }

        offset += base_record.log_tot_len_;
        buffer_.offset_ += base_record.log_tot_len_;
    }

    // 4. 回溯每个未完成事务，找到最早LSN，写入ckpt_log
    std::unordered_map<txn_id_t, lsn_t> min_lsn_map;
    min_lsn_map.clear();
    min_lsn_map.reserve(temp_undo_txn.size());
    lsn_t min_lsn = INVALID_LSN;
    int min_offset_found = 0;

    for (const auto &kv : temp_undo_txn)
    {
        txn_id_t txn_id = kv.first;
        lsn_t lsn = kv.second;
        lsn_t curr = lsn;
        lsn_t txn_min_lsn = lsn;
        while (curr != INVALID_LSN)
        {
            auto it = log_records_.find(curr);
            if (it == log_records_.end()) // 没有这个，不在undo事务里的日志
                break;
            auto &log_record = it->second;
            if (log_record->log_tid_ != txn_id) // 不是这个undo日志的
                break;
            txn_min_lsn = curr;
            curr = log_record->prev_lsn_;
            if (log_record->log_type_ == LogType::BEGIN) // 找到这个undo事务的begin
                break;
        }
        min_lsn_map[txn_id] = txn_min_lsn;
        if (min_lsn == INVALID_LSN || txn_min_lsn < min_lsn)
        {
            min_lsn = txn_min_lsn;
        }
    }

    if (min_lsn != INVALID_LSN) // 找offset
    {
        int offset = 0;
        LogRecord base_record;
        int buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
        buffer_.offset_ = 0; // 这里可以优化成上一个检查点里面的offset
        while (true)
        {
            if (buffer_.offset_ + OFFSET_LOG_DATA > buffer_size)
            {
                buffer_size = disk_manager_->read_log(buffer_.buffer_, LOG_BUFFER_SIZE, offset);
                if (buffer_size < OFFSET_LOG_DATA)
                    break;
                buffer_.offset_ = 0;
            }
            base_record.deserialize(buffer_.buffer_ + buffer_.offset_);
            if (base_record.lsn_ == min_lsn && base_record.log_type_ == LogType::BEGIN)
            {
                min_offset_found = offset;
                break;
            }
            offset += base_record.log_tot_len_;
            buffer_.offset_ += base_record.log_tot_len_;
        }
    }

    ckpt_log->undo_txn_map_ = min_lsn_map;
    ckpt_log->min_undo_lsn_ = min_lsn;
    ckpt_log->min_undo_offset_ = min_offset_found;
    return;
}