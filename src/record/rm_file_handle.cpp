/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "rm_file_handle.h"
#include "transaction/transaction_manager.h"
#include <thread>
#include <vector>
#include <future>
/**
 * @description: 获取当前表中记录号为rid的记录
 * @param {Rid&} rid 记录号，指定记录的位置
 * @param {Context*} context
 * @return {unique_ptr<RmRecord>} rid对应的记录对象指针
 */
std::unique_ptr<RmRecord> RmFileHandle::get_record(const Rid &rid, Context *context, bool is_parent) const
{
    if (is_parent || !context || !context->txn_ || !context->txn_mgr_ || context->txn_mgr_->get_concurrency_mode() != ConcurrencyMode::MVCC)
    {
        // 1. 获取指定记录所在的page handle
        RmPageHandle page_handle = fetch_page_handle(rid.page_no);
        // 2. 初始化一个指向RmRecord的指针（赋值其内部的data和size）
        char *slot = page_handle.get_slot(rid.slot_no);
        int record_size = file_hdr_.record_size;
        std::unique_ptr<RmRecord> record = std::make_unique<RmRecord>(record_size, slot);
        buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
        return record;
    }
    // MVCC
    // 1. 获取当前的记录
    auto txn = context->txn_;
    auto txn_mgr = context->txn_mgr_;
    auto page_handle = fetch_page_handle(rid.page_no);
    auto slot = page_handle.get_slot(rid.slot_no);
    int record_size = file_hdr_.record_size;
    std::unique_ptr<RmRecord> record = std::make_unique<RmRecord>(record_size, slot);
    buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
    // 2. 获取版本链
    auto version_link_opt = txn_mgr->GetVersionLink(fd_, rid);
    if (!version_link_opt.has_value())
    {
        // 如果没有版本链
        return record;
    }
    // 3. 遍历版本链，查找可见版本
    auto version_link = version_link_opt.value();
    UndoLink current_link = version_link.prev_;
    RmRecord *lastest_record = nullptr;

    while (true)
    {
        // 获取当前版本的UndoLog
        auto undo_log_opt = txn_mgr->GetUndoLogOptional(current_link);
        if (!undo_log_opt.has_value())
        {
            // UndoLog不存在，返回当前记录
            return record;
        }
        auto undo_log = undo_log_opt.value();

        // 检查版本可见性
        bool is_visible = false;
        if (current_link.prev_txn_ == txn->get_transaction_id())
        {
            // 如果是当前事务创建的版本，对当前事务可见
            is_visible = true;
        }
        else if (undo_log.ts_ != INVALID_TS && undo_log.ts_ <= txn->get_read_ts())
        {
            // 如果是其他事务已提交的版本，且提交时间戳小于等于当前事务的读时间戳，则可见
            is_visible = true;
        }
        if (is_visible)
        {
            // 找到可见版本
            if (undo_log.is_deleted_)
            {
                // 如果是删除标记，对当前事务该记录不可见
                return nullptr; // 要在调用getrecord上添加nullptr的处理！！！
            }
            if (lastest_record)
                return std::make_unique<RmRecord>(*lastest_record);
            else
                return record;
        }
        lastest_record = undo_log.tuple_test_;
        // 继续查找更早的版本
        if (undo_log.prev_version_.prev_txn_ == INVALID_TXN_ID)
        {
            // 没有更早的版本了
            if (undo_log.is_inserted_)
                return nullptr;
            break;
        }
        current_link = undo_log.prev_version_;
    }

    // 找不到也要返回nullptr
    return std::make_unique<RmRecord>(*lastest_record);
    return nullptr;
}

void RmFileHandle::set_page_lsn(int page_no, lsn_t lsn)
{
    // Fetch the page from the buffer pool
    PageId page_id{fd_, page_no};
    // Page *page = buffer_pool_manager_->fetch_page(page_id);

    // if (page == nullptr)
    // {
    //     throw InternalError("RmFileHandle::set_page_lsn: Failed to fetch page");
    // }
    // page->set_page_lsn(lsn);
    // buffer_pool_manager_->unpin_page(page_id, true);
}

/**
 * @description: 在当前表中插入一条记录，不指定插入位置
 * @param {char*} buf 要插入的记录的数据
 * @param {Context*} context
 * @return {Rid} 插入的记录的记录号（位置）
 */
Rid RmFileHandle::insert_record(char *buf, Context *context)
{
    // 检查MVCC模式下的冲突
    // if(context && context->txn_ && context->txn_mgr_ &&
    //    context->txn_mgr_->get_concurrency_mode() == ConcurrencyMode::MVCC) {

    //     // 创建记录对象用于冲突检测
    //     RmRecord new_record(file_hdr_.record_size, buf);

    //     // 检查是否与任何事务的undo日志中的删除记录冲突
    //     std::string table_name = std::string(fd_ == -1 ? "unknown" : std::to_string(fd_));
    //     if (context->txn_mgr_->CheckInsertConflictWithUndoLogs(context->txn_, table_name, new_record)) {
    //         throw TransactionAbortException(context->txn_->get_transaction_id(), AbortReason::WRITE_CONFLICT);
    //     }
    // }
    // 1. 获取当前未满的page handle
    RmPageHandle page_handle = create_page_handle();

    // 2. 在page handle中找到空闲slot位置
    int slot_no = Bitmap::first_bit(0, page_handle.bitmap, file_hdr_.num_records_per_page);
    if (slot_no == file_hdr_.num_records_per_page)
    {
        // throw InternalError("No free slot in page");
        buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
        page_handle = create_new_page_handle();
        slot_no = Bitmap::first_bit(0, page_handle.bitmap, file_hdr_.num_records_per_page);
    }
    if (slot_no >= file_hdr_.num_records_per_page)
    {
        throw InternalError("Cannot find available slot");
    }
    char *slot = page_handle.get_slot(slot_no);
    if (!slot)
    {
        throw InternalError("Invalid slot pointer");
    }
    if(context&&context->lock_mgr_)
        context->lock_mgr_->lock_exclusive_on_record(context->txn_, {page_handle.page->get_page_id().page_no, slot_no}, fd_);
    // 3. 将buf复制到空闲slot位置
    // if(strlen(buf) > file_hdr_.record_size){
    //     throw InternalError("Record size exceeds the maximum size.");
    // }
    memcpy(slot, buf, file_hdr_.record_size); // 复制数据到slot中

    // 4. 更新page_handle.page_hdr中的数据结构
    page_handle.page_hdr->num_records++; // 更新当前页面的记录数
    file_hdr_.num_records++;
    if (context)
    {
        page_handle.update_timestamp(INVALID_TIMESTAMP);
        file_hdr_.last_modify_ts = INVALID_TIMESTAMP;
        if (file_hdr_.num_records % 1000 == 0)
        {
            disk_manager_->write_page(fd_, RM_FILE_HDR_PAGE,
                                      (char *)&file_hdr_, sizeof(file_hdr_));
        }
    }

    // 注意考虑插入一条记录后页面已满的情况，需要更新file_hdr_.first_free_page_no
    if (page_handle.page_hdr->num_records == file_hdr_.num_records_per_page)
    {
        file_hdr_.first_free_page_no = page_handle.page_hdr->next_free_page_no; // 更新文件头中的第一个空闲页号
        // 这里要改吗？？？
        page_handle.page_hdr->next_free_page_no = RM_NO_PAGE;
        disk_manager_->write_page(fd_, RM_FILE_HDR_PAGE, (char *)&file_hdr_, sizeof(file_hdr_));
    }

    Bitmap::set(page_handle.bitmap, slot_no);

    PageId page_id = page_handle.page->get_page_id();
    buffer_pool_manager_->unpin_page(page_id, true);
    // MVCC模式下记录版本信息
    Rid new_rid = {page_handle.page->get_page_id().page_no, slot_no};
    // 创建记录对象用于冲突检测
    RmRecord new_record(file_hdr_.record_size, buf);

    if (context && context->txn_ && context->txn_mgr_ &&
        context->txn_mgr_->get_concurrency_mode() == ConcurrencyMode::MVCC)
    {
        // 插入操作不需要创建撤销日志，因为是新记录
        // 但需要在事务回滚时能够删除该记录
        // 创建撤销日志，标记为插入操作

        UndoLog undo_log;
        undo_log.is_deleted_ = false; // 不是删除操作
        undo_log.is_inserted_ = true;
        undo_log.tuple_test_ = new RmRecord(file_hdr_.record_size, buf);

        undo_log.rid_ = new_rid;
        undo_log.ts_ = INVALID_TS;
        undo_log.fd_ = fd_; // 用于标识表的文件描述符

        // 获取当前事务上一个操作的LSN
        undo_log.prev_lsn_ = context->txn_->get_prev_lsn();

        // 添加撤销日志到事务
        UndoLink undo_link = context->txn_->AppendUndoLog(undo_log);

        // 创建版本链，标记为未提交状态
        VersionUndoLink new_version_link{undo_link, true}; // in_progress_=true表示事务未提交
        context->txn_mgr_->UpdateVersionLink(fd_, new_rid, new_version_link);
    }
    buffer_pool_manager_->unpin_page(page_id, true);
    return {page_id.page_no, slot_no};
}

/**
 * @description: 在当前表中的指定位置插入一条记录
 * @param {Rid&} rid 要插入记录的位置
 * @param {char*} buf 要插入记录的数据
 */
void RmFileHandle::insert_record(const Rid &rid, char *buf, Context *context)
{
    // 1. 基础插入操作
    RmPageHandle page_handle = fetch_page_handle(rid.page_no);
    char *slot = page_handle.get_slot(rid.slot_no);
    memcpy(slot, buf, file_hdr_.record_size);

    if (!Bitmap::is_set(page_handle.bitmap, rid.slot_no))
    {
        page_handle.page_hdr->num_records++;
        file_hdr_.num_records++;
        if (context)
        {
            page_handle.update_timestamp(INVALID_TIMESTAMP);
            file_hdr_.last_modify_ts = INVALID_TIMESTAMP;
            if (file_hdr_.num_records % 1024 == 0)
            {
                disk_manager_->write_page(fd_, RM_FILE_HDR_PAGE,
                                          (char *)&file_hdr_, sizeof(file_hdr_));
            }
        }
        Bitmap::set(page_handle.bitmap, rid.slot_no);
    }

    // 2. 页面满时的处理
    if (page_handle.page_hdr->num_records == file_hdr_.num_records_per_page)
    {
        file_hdr_.first_free_page_no = page_handle.page_hdr->next_free_page_no;
        page_handle.page_hdr->next_free_page_no = RM_NO_PAGE;
    }

    // 3. MVCC版本链维护
    if (context && context->txn_ && context->txn_mgr_ &&
        context->txn_mgr_->get_concurrency_mode() == ConcurrencyMode::MVCC)
    {

        auto txn = context->txn_;
        auto txn_mgr = context->txn_mgr_;

        // 创建撤销日志
        UndoLog undo_log;
        undo_log.is_deleted_ = false;
        undo_log.is_inserted_ = true; // 标记为插入操作
        undo_log.tuple_test_ = new RmRecord(file_hdr_.record_size, buf);
        undo_log.rid_ = rid;
        undo_log.ts_ = INVALID_TS; // 时间戳在commit时设置
        undo_log.fd_ = fd_;

        // 获取当前事务上一个操作的LSN
        undo_log.prev_lsn_ = context->txn_->get_prev_lsn();

        // 获取当前版本链并设置前一个版本
        auto version_link_opt = txn_mgr->GetVersionLink(fd_, rid);
        if (version_link_opt.has_value())
        {
            undo_log.prev_version_ = version_link_opt->prev_;
        }

        // 添加撤销日志到事务
        UndoLink undo_link = txn->AppendUndoLog(undo_log);

        // 更新版本链
        VersionUndoLink new_version_link{undo_link, true}; // in_progress_=true表示事务未提交
        txn_mgr->UpdateVersionLink(fd_, rid, new_version_link);
    }

    buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), true);
}

/**
 * @description: 批量插入记录到当前表中
 * @param {char**} buf_array 要插入的记录数据数组
 * @param {size_t} count 要插入的记录数量
 * @param {Context*} context
 * @return {std::vector<Rid>} 插入的记录的记录号列表
 */
std::vector<Rid> RmFileHandle::batch_insert_record(char *buf_array[], size_t count, Context *context)
{
    
    // TODO:这里要上表级锁
    
    std::vector<Rid> inserted_rids;
    inserted_rids.reserve(count);
    int already_insert = 0;

    if (count == 0)
    {
        return inserted_rids;
    }

    while (already_insert < count)
    {
        // 1. 获取当前未满的page handle
        RmPageHandle page_handle = create_page_handle();

        // 2. 在page handle中找到空闲slot位置
        std::vector<int> current_slot_no = Bitmap::next_multi_bit(0, page_handle.bitmap, file_hdr_.num_records_per_page, count - already_insert);

        if (current_slot_no.empty())
        {
            // 如果没有空闲slot，创建新页面
            buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
            page_handle = create_new_page_handle();
            current_slot_no = Bitmap::next_multi_bit(0, page_handle.bitmap, file_hdr_.num_records_per_page, count - already_insert);
        }
        //找到slot的地址
        std::vector<char *> current_slots(current_slot_no.size());
        for (size_t i = 0; i < current_slot_no.size(); ++i)
        {
            int slot_no = current_slot_no[i];
            if (slot_no >= file_hdr_.num_records_per_page)
            {
                throw InternalError("Cannot find available slot");
            }
            char *slot = page_handle.get_slot(slot_no);
            if (!slot)
            {
                throw InternalError("Invalid slot pointer");
            }
            current_slots[i] = slot;
            memcpy(slot, buf_array[i + already_insert], file_hdr_.record_size);
        }
        already_insert += current_slots.size();

        // 4. 更新page_handle.page_hdr中的数据结构
        page_handle.page_hdr->num_records += current_slots.size(); // 更新当前页面的记录数
        file_hdr_.num_records += current_slots.size();

        if (context)
        {
            page_handle.update_timestamp(INVALID_TIMESTAMP);
            file_hdr_.last_modify_ts = INVALID_TIMESTAMP;
            if (file_hdr_.num_records % 1000 == 0)
            {
                disk_manager_->write_page(fd_, RM_FILE_HDR_PAGE,
                                          (char *)&file_hdr_, sizeof(file_hdr_));
            }
        }

        if (page_handle.page_hdr->num_records == file_hdr_.num_records_per_page)
        {
            file_hdr_.first_free_page_no = page_handle.page_hdr->next_free_page_no; // 更新文件头中的第一个空闲页号
            // 这里要改吗？？？
            page_handle.page_hdr->next_free_page_no = RM_NO_PAGE;
            disk_manager_->write_page(fd_, RM_FILE_HDR_PAGE, (char *)&file_hdr_, sizeof(file_hdr_));
        }
        
        for(size_t i = 0; i < current_slots.size(); ++i)
        {
            // 设置位图
            Bitmap::set(page_handle.bitmap, current_slot_no[i]);
            // 记录插入的rid
            Rid new_rid = {page_handle.page->get_page_id().page_no, current_slot_no[i]};
            inserted_rids.push_back(new_rid);

            // MVCC模式下的版本链处理
            if (context && context->txn_ && context->txn_mgr_ &&
                context->txn_mgr_->get_concurrency_mode() == ConcurrencyMode::MVCC)
            {
                UndoLog undo_log;
                undo_log.is_deleted_ = false;
                undo_log.is_inserted_ = true;
                undo_log.tuple_test_ = new RmRecord(file_hdr_.record_size, buf_array[i + already_insert - current_slots.size()]);
                undo_log.rid_ = new_rid;
                undo_log.ts_ = INVALID_TS;
                undo_log.fd_ = fd_;
                undo_log.prev_lsn_ = context->txn_->get_prev_lsn();

                UndoLink undo_link = context->txn_->AppendUndoLog(undo_log);
                VersionUndoLink new_version_link{undo_link, true};
                context->txn_mgr_->UpdateVersionLink(fd_, new_rid, new_version_link);
            }
        }
        buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), true);
    }
    
    return inserted_rids;
}

/**
 * @description: 删除记录文件中记录号为rid的记录
 * @param {Rid&} rid 要删除的记录的记录号（位置）
 * @param {Context*} context
 */
void RmFileHandle::delete_record(const Rid &rid, Context *context, std::vector<Condition> *conds)
{
    if (!context || !context->txn_ || !context->txn_mgr_ ||
        context->txn_mgr_->get_concurrency_mode() != ConcurrencyMode::MVCC)
    {
        if (context && context->lock_mgr_)
        {
            context->lock_mgr_->lock_exclusive_on_record(context->txn_, rid, fd_);
        }
        // 1. 获取指定记录所在的page handle
        RmPageHandle page_handle = fetch_page_handle(rid.page_no);
        // 2. 更新page_handle.page_hdr中的数据结构
        if (Bitmap::is_set(page_handle.bitmap, rid.slot_no))
        {
            Bitmap::reset(page_handle.bitmap, rid.slot_no);
            page_handle.page_hdr->num_records--;
            file_hdr_.num_records--;
            
        }

        // 注意考虑删除一条记录后页面未满的情况，需要调用release_page_handle()
        if (page_handle.page_hdr->num_records == file_hdr_.num_records_per_page - 1)
        {
            release_page_handle(page_handle);
        }

        buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), true);
        return;
    }
    // MVCC模式下的处理
    auto txn = context->txn_;
    auto txn_mgr = context->txn_mgr_;
    // 检查写入冲突
    // if(txn_mgr->CheckWriteConflict(txn, fd_, rid)) {
    //     throw TransactionAbortException(txn->get_transaction_id(), AbortReason::WRITE_CONFLICT);
    // }
    if (context && context->lock_mgr_)
        context->lock_mgr_->lock_exclusive_on_record(context->txn_, rid, fd_);
    // 获取当前记录
    
    RmPageHandle page_handle = fetch_page_handle(rid.page_no);
    char *slot = page_handle.get_slot(rid.slot_no);
    int record_size = file_hdr_.record_size;
    file_hdr_.last_modify_ts = INVALID_TIMESTAMP;
    // page_handle.page_hdr->num_records--; // HQZ: 不能再这个理修改，要在最后修改
    // file_hdr_.num_records--;
    if (context)
    {
        page_handle.update_timestamp(INVALID_TIMESTAMP);
        file_hdr_.last_modify_ts = INVALID_TIMESTAMP;
        if (file_hdr_.num_records % 1000 == 0)
        {
            disk_manager_->write_page(fd_, RM_FILE_HDR_PAGE,
                                      (char *)&file_hdr_, sizeof(file_hdr_));
        }
    }
    // 创建撤销日志，保存原始记录
    UndoLog undo_log;
    undo_log.is_deleted_ = true; // 标记为删除操作
    undo_log.is_inserted_ = false;
    undo_log.tuple_test_ = new RmRecord(record_size, slot);
    undo_log.rid_ = rid;
    undo_log.ts_ = INVALID_TS;
    undo_log.fd_ = fd_;

    // 获取当前事务上一个操作的LSN
    undo_log.prev_lsn_ = context->txn_->get_prev_lsn();

    if (conds != nullptr)
        undo_log.conditions_ = std::make_shared<std::vector<Condition>>(*conds);
    // 获取当前版本链
    auto version_link_opt = txn_mgr->GetVersionLink(fd_, rid);
    if (version_link_opt.has_value())
    {
        // 如果存在版本链，设置前一个版本
        undo_log.prev_version_ = version_link_opt->prev_;
    }
    // 添加撤销日志到事务
    UndoLink undo_link = txn->AppendUndoLog(undo_log);
    // 更新版本链
    VersionUndoLink new_version_link{undo_link, true}; // in_progress_=true表示事务未提交
    txn_mgr->UpdateVersionLink(fd_, rid, new_version_link);

    buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), true);
}

/**
 * @description: 更新记录文件中记录号为rid的记录
 * @param {Rid&} rid 要更新的记录的记录号（位置）
 * @param {char*} buf 新记录的数据
 * @param {Context*} context
 */
void RmFileHandle::update_record(const Rid &rid, char *buf, Context *context)
{
    // 非MVCC模式下的处理
    if (!context || !context->txn_ || !context->txn_mgr_ ||
        context->txn_mgr_->get_concurrency_mode() != ConcurrencyMode::MVCC)
    {
        // // 申请锁
        // if(context && context->lock_mgr_) {
        //     context->lock_mgr_->lock_exclusive_on_record(context->txn_, rid, fd_);
        // }
        // 获取指定记录所在的page handle
        RmPageHandle page_handle = fetch_page_handle(rid.page_no);
        // 更新记录
        char *slot = page_handle.get_slot(rid.slot_no);
        memcpy(slot, buf, file_hdr_.record_size);
        buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), true);
        return;
    }
    // MVCC模式下的处理
    auto txn = context->txn_;
    auto txn_mgr = context->txn_mgr_;
    // 检查写入冲突
    // if(txn_mgr->CheckWriteConflict(txn, fd_, rid)) {
    //     throw TransactionAbortException(txn->get_transaction_id(), AbortReason::WRITE_CONFLICT);
    // }
    if (context && context->lock_mgr_)
        context->lock_mgr_->lock_exclusive_on_record(context->txn_, rid, fd_);
    // 获取当前记录
    RmPageHandle page_handle = fetch_page_handle(rid.page_no);
    char *slot = page_handle.get_slot(rid.slot_no);
    int record_size = file_hdr_.record_size;
    // 创建撤销日志，保存原始记录
    UndoLog undo_log;             // 这里不用设置时间戳，在commit的时候设置
    undo_log.is_deleted_ = false; // 不是删除操作
    undo_log.is_inserted_ = false;
    undo_log.tuple_test_ = new RmRecord(record_size, slot);
    undo_log.rid_ = rid;
    undo_log.ts_ = INVALID_TS;
    undo_log.fd_ = fd_;

    // 获取当前事务上一个操作的LSN
    undo_log.prev_lsn_ = context->txn_->get_prev_lsn();

    // 获取当前版本链
    auto version_link_opt = txn_mgr->GetVersionLink(fd_, rid);
    if (version_link_opt.has_value())
    {
        // 如果存在版本链，设置前一个版本
        undo_log.prev_version_ = version_link_opt->prev_;
    }
    // 添加撤销日志到事务
    UndoLink undo_link = txn->AppendUndoLog(undo_log);
    // 更新版本链
    VersionUndoLink new_version_link{undo_link, true}; // in_progress_=true表示事务未提交
    txn_mgr->UpdateVersionLink(fd_, rid, new_version_link);
    // 更新记录
    memcpy(slot, buf, file_hdr_.record_size);

    buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), true);
}

/**
 * 以下函数为辅助函数，仅提供参考，可以选择完成如下函数，也可以删除如下函数，在单元测试中不涉及如下函数接口的直接调用
 */
/**
 * @description: 获取指定页面的页面句柄
 * @param {int} page_no 页面号
 * @return {RmPageHandle} 指定页面的句柄
 */
RmPageHandle RmFileHandle::fetch_page_handle(int page_no) const
{
    // Todo:
    // 使用缓冲池获取指定页面，并生成page_handle返回给上层
    // if page_no is invalid, throw PageNotExistError exception

    Page *page = buffer_pool_manager_->fetch_page(PageId{fd_, page_no});
    if (page == nullptr)
    {
        throw PageNotExistError(disk_manager_->get_file_name(fd_), page_no);
    }
    return RmPageHandle(&file_hdr_, page);
}

/**
 * @description: 创建一个新的page handle
 * @return {RmPageHandle} 新的PageHandle
 */
RmPageHandle RmFileHandle::create_new_page_handle()
{
    // Todo:
    // 1.使用缓冲池来创建一个新page
    PageId page_id({fd_});
    Page *page = buffer_pool_manager_->new_page(&page_id);

    // 2.更新page handle中的相关信息
    RmPageHandle page_handle(&file_hdr_, page);
    page_handle.page_hdr->next_free_page_no = RM_NO_PAGE; // 新创建的page没有下一个空闲页
    page_handle.page_hdr->num_records = 0;                // 新创建的page中没有记录
    buffer_pool_manager_->mark_dirty(page);
    buffer_pool_manager_->flush_page(page_id); // 更新这个新页的信息

    // 3.更新file_hdr_
    // 先上锁给
    // Page *page_hdr = buffer_pool_manager_->fetch_page(PageId{fd_, 0});

    file_hdr_.first_free_page_no = page->get_page_id().page_no; // 更新文件头中的第一个空闲页号
    file_hdr_.num_pages++;

    disk_manager_->write_page(fd_, RM_FILE_HDR_PAGE, (char *)&file_hdr_,
                              sizeof(file_hdr_));

    return page_handle;
}

/**
 * @brief 创建或获取一个空闲的page handle
 *
 * @return RmPageHandle 返回生成的空闲page handle
 * @note pin the page, remember to unpin it outside!
 */
RmPageHandle RmFileHandle::create_page_handle()
{
    // Todo:
    // 1. 判断file_hdr_中是否还有空闲页
    //     1.1 没有空闲页：使用缓冲池来创建一个新page；可直接调用create_new_page_handle()
    //     1.2 有空闲页：直接获取第一个空闲页
    // 2. 生成page handle并返回给上层

    if (file_hdr_.first_free_page_no == RM_NO_PAGE)
    {
        // 没有空闲页，创建一个新的page handle
        return create_new_page_handle();
    }

    // int page_no = file_hdr_.first_free_page_no;
    Page *page = buffer_pool_manager_->fetch_page(PageId{fd_, file_hdr_.first_free_page_no});

    return RmPageHandle(&file_hdr_, page);
}

/**
 * @description: 当一个页面从没有空闲空间的状态变为有空闲空间状态时，更新文件头和页头中空闲页面相关的元数据
 */
void RmFileHandle::release_page_handle(RmPageHandle &page_handle)
{
    // Todo:
    // 当page从已满变成未满，考虑如何更新：
    // 1. page_handle.page_hdr->next_free_page_no
    // 2. file_hdr_.first_free_page_no

    if (page_handle.page_hdr->num_records == file_hdr_.num_records_per_page)
    {
        throw InternalError("Page is not full, cannot release page handle.");
    }

    if (file_hdr_.first_free_page_no == page_handle.page->get_page_id().page_no)
    {
        // 如果当前页面是第一个空闲页，则直接将file_hdr_.first_free_page_no更新为下一个空闲页号
        file_hdr_.first_free_page_no = page_handle.page_hdr->next_free_page_no; // 更新文件头中的第一个空闲页号
    }
    else
    {
        // 如果当前页面不是第一个空闲页，则需要将当前页面的下一个空闲页号更新为file_hdr_.first_free_page_no
        page_handle.page_hdr->next_free_page_no = file_hdr_.first_free_page_no; // 更新当前页面的下一个空闲页号
        // 更新file_hdr_.first_free_page_no为当前页面的页号
        file_hdr_.first_free_page_no = page_handle.page->get_page_id().page_no; // 更新文件头中的第一个空闲页号
    }
}

int64_t RmFileHandle::fast_count(Context *context)
{
    timestamp_t read_ts = context->txn_->get_read_ts();
    if (read_ts >= file_hdr_.last_modify_ts && file_hdr_.last_modify_ts != INVALID_TIMESTAMP)
        return file_hdr_.num_records;
    int64_t total_count = 0;

    // 1. 批量预读页面到缓存
    const int BATCH_SIZE = 256; // 批量读取大小
    std::vector<RmPageHandle> page_handles;
    page_handles.reserve(BATCH_SIZE);

    // 2. 顺序扫描所有页面
    for (int page_no = 1; page_no < file_hdr_.num_pages; page_no += BATCH_SIZE)
    {
        // 预读下一批页面
        int end_page = std::min(page_no + BATCH_SIZE, file_hdr_.num_pages);
        for (int i = page_no; i < end_page; i++)
        {
            page_handles.push_back(fetch_page_handle(i));
        }

        // 处理当前批次的页面
        for (auto &page_handle : page_handles)
        {
            if (page_handle.is_visible_for_count(read_ts))
            {
                // 可见性检查通过,直接加上页面记录数
                total_count += page_handle.page_hdr->num_records;
            }
            else
            {
                // 需要逐条检查记录
                for (int slot_no = 0; slot_no < page_handle.page_hdr->num_records; slot_no++)
                {
                    auto tmp_record = get_record(
                        {page_handle.page->get_page_id().page_no, slot_no},
                        context,
                        false);
                    if (tmp_record)
                        total_count++;
                }
            }

            buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
        }

        page_handles.clear();
    }

    return total_count;
}

/**
 * 
 */
std::vector<std::unique_ptr<RmRecord>> RmFileHandle::batch_get_records(int page_no, std::vector<int> &slot_nos, Context *context)
{
    std::vector<std::unique_ptr<RmRecord>> records;
    std::vector<int> tmp_slot_nos = slot_nos;
    slot_nos.clear(); // 清空slot_nos，后面的记录将会重新填充
    auto page_handle = fetch_page_handle(page_no);
    for (auto &slot_no : tmp_slot_nos)
    {
        bool is_found = false;
        if (slot_no < 0 || slot_no >= file_hdr_.num_records_per_page)
        {
            throw InternalError("Invalid slot number: " + std::to_string(slot_no));
        }
        char *slot = page_handle.get_slot(slot_no);
        if (!slot)
        {
            throw InternalError("Invalid slot pointer for slot: " + std::to_string(slot_no));
        }
        auto version_link_opt = context->txn_mgr_->GetVersionLink(fd_, {page_no, slot_no});
        if (!version_link_opt.has_value()){
            // 如果没有版本链，直接创建记录对象
            records.push_back(std::make_unique<RmRecord>(file_hdr_.record_size, slot));
            slot_nos.push_back(slot_no); // 添加到slot_nos中
            is_found=true;
            break;
        }
        auto version_link = version_link_opt.value();
        UndoLink current_link = version_link.prev_;
        RmRecord *lastest_record = nullptr;
        while(true){
            auto undo_log_opt = context->txn_mgr_->GetUndoLogOptional(current_link);
            if (!undo_log_opt.has_value())
            {
                records.push_back(std::make_unique<RmRecord>(file_hdr_.record_size, slot));
                slot_nos.push_back(slot_no); // 添加到slot_nos中
                is_found=true;
                break;
            }
            auto undo_log = undo_log_opt.value();
            bool is_visible = false;
            if (current_link.prev_txn_ == context->txn_->get_transaction_id())
            {
                is_visible = true;
            }
            else if (undo_log.ts_ != INVALID_TS && undo_log.ts_ <= context->txn_->get_read_ts())
            {
                // 如果是其他事务已提交的版本，且提交时间戳小于等于当前事务的读时间戳，则可见
                is_visible = true;
            }
            if (is_visible){
                if (undo_log.is_deleted_)
                {
                    // 分批的话是不是不用管这个事了
                    is_found=true;
                    break;
                }
                if(lastest_record){
                    records.push_back(std::make_unique<RmRecord>(*lastest_record));
                    slot_nos.push_back(slot_no); // 添加到slot_nos中
                    is_found=true;
                    break;
                }else{
                    records.push_back(std::make_unique<RmRecord>(file_hdr_.record_size, slot));
                    slot_nos.push_back(slot_no); // 添加到slot_nos中
                    is_found=true;
                    break;
                }
            }
            lastest_record = undo_log.tuple_test_;
            if (undo_log.prev_version_.prev_txn_ == INVALID_TXN_ID)
            {
                // 没有更早的版本了
                if (undo_log.is_inserted_)
                {
                    records.push_back(std::make_unique<RmRecord>(file_hdr_.record_size, slot));
                    slot_nos.push_back(slot_no); // 添加到slot_nos中
                    is_found=true;
                }
                break;
            }
            current_link = undo_log.prev_version_;
        }
        if(!is_found){
            records.push_back(std::make_unique<RmRecord>(file_hdr_.record_size, slot));
            slot_nos.push_back(slot_no); // 添加到slot_nos中
        }
    }
    buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
    return records;
}

std::vector<std::unique_ptr<RmRecord>> RmFileHandle::batch_get_records(int page_no, std::vector<Rid> &rids, Context *context,bool is_parent)
{
    std::vector<int> slot_nos;
    slot_nos.reserve(rids.size());
    for(int i = 0; i < rids.size(); ++i)
    {
        if (rids[i].page_no != page_no)
        {
            throw InternalError("Rid does not belong to the specified page: " + std::to_string(rids[i].page_no));
        }
        slot_nos.push_back(rids[i].slot_no);
    }
    if(slot_nos.empty())
    {
        return {}; // 如果没有slot_nos，直接返回空的记录列表
    }
    
    //HP
    rids.clear(); // 清空rids，后面的记录将会重新填充
    
    std::vector<std::unique_ptr<RmRecord>> records;
    auto page_handle = fetch_page_handle(page_no);
    if(is_parent){
        for (auto &slot_no : slot_nos){
            if (slot_no < 0 || slot_no >= file_hdr_.num_records_per_page)
            {
                throw InternalError("Invalid slot number: " + std::to_string(slot_no));
            }
            char *slot = page_handle.get_slot(slot_no);
            if (!slot)
            {
                throw InternalError("Invalid slot pointer for slot: " + std::to_string(slot_no));
            }
            records.push_back(std::make_unique<RmRecord>(file_hdr_.record_size, slot));
        }
        buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
        return records;
    }
    for (auto &slot_no : slot_nos)
    {
        bool is_found = false;
        if (slot_no < 0 || slot_no >= file_hdr_.num_records_per_page)
        {
            throw InternalError("Invalid slot number: " + std::to_string(slot_no));
        }
        char *slot = page_handle.get_slot(slot_no);
        if (!slot)
        {
            throw InternalError("Invalid slot pointer for slot: " + std::to_string(slot_no));
        }
        auto version_link_opt = context->txn_mgr_->GetVersionLink(fd_, {page_no, slot_no});
        if (!version_link_opt.has_value())
        {
            // 如果没有版本链，直接创建记录对象
            records.push_back(std::make_unique<RmRecord>(file_hdr_.record_size, slot));
            rids.push_back({page_no, slot_no}); // 添加到rids中
            is_found = true;
            continue;
        }
        auto version_link = version_link_opt.value();
        UndoLink current_link = version_link.prev_;
        RmRecord *lastest_record = nullptr;
        while (true)
        {
            auto undo_log_opt = context->txn_mgr_->GetUndoLogOptional(current_link);
            if (!undo_log_opt.has_value())
            {
                records.push_back(std::make_unique<RmRecord>(file_hdr_.record_size, slot));
                rids.push_back({page_no, slot_no}); // 添加到rids中
                is_found = true;
                break;
            }
            auto undo_log = undo_log_opt.value();
            bool is_visible = false;
            if (current_link.prev_txn_ == context->txn_->get_transaction_id())
            {
                is_visible = true;
            }
            else if (undo_log.ts_ != INVALID_TS && undo_log.ts_ <= context->txn_->get_read_ts())
            {
                // 如果是其他事务已提交的版本，且提交时间戳小于等于当前事务的读时间戳，则可见
                is_visible = true;
            }
            if (is_visible)
            {
                if (undo_log.is_deleted_)
                {
                    // 分批的话是不是不用管这个事了
                    is_found = true;
                    break;
                }
                if (lastest_record)
                {
                    records.push_back(std::make_unique<RmRecord>(*lastest_record));
                    rids.push_back({page_no, slot_no}); // 添加到rids中
                    is_found = true;
                    break;
                }
                else
                {
                    records.push_back(std::make_unique<RmRecord>(file_hdr_.record_size, slot));
                    rids.push_back({page_no, slot_no}); // 添加到rids中
                    is_found = true;
                    break;
                }
            }
            lastest_record = undo_log.tuple_test_;
            if (undo_log.prev_version_.prev_txn_ == INVALID_TXN_ID)
            {
                // 没有更早的版本了
                if (undo_log.is_inserted_)
                {
                    records.push_back(std::make_unique<RmRecord>(file_hdr_.record_size, slot));
                    rids.push_back({page_no, slot_no}); // 添加到rids中
                    is_found = true;
                }
                break;
            }
            current_link = undo_log.prev_version_;
        }
        if (!is_found)
        {
            records.push_back(std::make_unique<RmRecord>(file_hdr_.record_size, slot));
            rids.push_back({page_no, slot_no}); // 添加到rids中
        }
    }
    buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
    return records;
}