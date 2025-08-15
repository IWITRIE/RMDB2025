#pragma once

#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include "common/condition.h"

class InsertExecutor : public AbstractExecutor
{
private:
    TabMeta tab_;               // 表的元数据
    std::vector<Value> values_; // 需要插入的数据
    RmFileHandle *fh_;          // 表的数据文件句柄
    std::string tab_name_;      // 表名称
    Rid rid_;                   // 插入的位置，由于系统默认插入时不指定位置，因此当前rid_在插入后才赋值
    SmManager *sm_manager_;

public:
    InsertExecutor(SmManager *sm_manager, const std::string &tab_name, std::vector<Value> values, Context *context)
    {
        sm_manager_ = sm_manager;
        tab_ = sm_manager_->db_.get_table(tab_name);
        values_ = values;
        tab_name_ = tab_name;
        if (values.size() != tab_.cols.size())
        {
            throw InvalidValueCountError();
        }
        fh_ = sm_manager_->fhs_.at(tab_name).get();
        if(fh_ == nullptr){
            throw TableNotFoundError(tab_name); // 如果表不存在，抛出异常
        }
        context_ = context;
    };

    /**
     * 思路：
     *  1. 先构建记录
     *  2. 检查所有索引的唯一性
     *  3. 插入数据
     *  4. 插入索引
     *  5. 事务相关(未查)
     */
    std::unique_ptr<RmRecord> Next() override
    {
        // 获取insert操作的表级排它锁
        // context_->lock_mgr_->lock_exclusive_on_table(context_->txn_, fh_->GetFd());

        // Make record buffer
        // 构建记录
        RmRecord rec(fh_->get_file_hdr().record_size);
        memset(rec.data, 0, fh_->get_file_hdr().record_size);
        for (size_t i = 0; i < values_.size(); i++)
        {
            const auto &col = tab_.cols[i];
            auto &val = values_[i];
            // 插入之前检查类型
            if (col.type != val.type)
            {
                val.tocast(col.type); // 强制转换
            }
            val.init_raw(col.len);
            memcpy(rec.data + col.offset, val.raw->data, col.len);
        }

        // unique check
        // 索引的唯一性检查(这里需要检查完全部之后才能插入，并插入所有相关的索引)
        for (auto &index : tab_.indexes)
        {
            auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
            char *key = new char[index.col_tot_len];
            int offset = 0;
            for (int j = 0; j < index.col_num; j++)
            {
                int len = index.cols.at(j).len;
                memcpy(key + offset, rec.data + index.cols.at(j).offset, len);
                offset += len;
            }
            std::vector<Rid> result;
            bool key_exists = ih->get_value(key, &result, context_->txn_);

            if (key_exists)
            {
                // 如果键已存在，说明违反了唯一性约束
                delete[] key;
                throw IndexDuplicateKeyError();
            }

            delete[] key;
        }

        // Insert into record file
        // 插入记录，这里是插入缓冲区
        rid_ = fh_->insert_record(rec.data, context_);

        // Log the insert operation
        // 写入日志
        InsertLogRecord insert_log_rec(context_->txn_->get_transaction_id(), rec, rid_, tab_name_);
        insert_log_rec.prev_lsn_ = context_->txn_->get_prev_lsn();
        lsn_t lsn = context_->log_mgr_->add_log_to_buffer(&insert_log_rec);
        context_->txn_->set_prev_lsn(lsn);
        // 现在不支持页头LSN
        fh_->set_page_lsn(rid_.page_no, lsn);

        // Insert into index
        // 插入新索引
        for (auto &index : tab_.indexes)
        {
            auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
            char *key = new char[index.col_tot_len];
            int offset = 0;
            for (size_t j = 0; j < static_cast<size_t>(index.col_num); j++)
            {
                memcpy(key + offset, rec.data + index.cols.at(j).offset, index.cols.at(j).len);
                offset += index.cols.at(j).len;
            }
            ih->insert_entry(key, rid_, context_->txn_);
            delete[] key;
        }
        // 以上HP检查完毕，如果动了请告知HP或者韩哥
        // TODO: 检查begin()中是否需要函数，考虑极端情况
        TransactionRecord(context_->txn_, rid_, tab_name_);

        return nullptr;
    }

    Rid &rid() override { return rid_; }

    // 实现添加insert记录的事务记录，向wrtie_set中添加记录
    void TransactionRecord(Transaction *txn, Rid rid, std::string tab_name)
    {
        if (!txn)
            return;
        // if (txn->get_txn_mode()) // 获取当前事务的模式，如果是事务模式，则添加记录
        {
            auto write_record = new WriteRecord(WType::INSERT_TUPLE, tab_name, rid);
            txn->append_write_record(write_record);
        }
    }
};