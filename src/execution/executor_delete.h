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
#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"

class DeleteExecutor : public AbstractExecutor
{
private:
    TabMeta tab_;                  // 表的元数据
    std::vector<Condition> conds_; // delete的条件
    RmFileHandle *fh_;             // 表的数据文件句柄
    std::vector<Rid> rids_;        // 需要删除的记录的位置
    std::string tab_name_;         // 表名称
    SmManager *sm_manager_;
    // 用来记录要删除的索引，与delete有关
    std::vector<IndexMeta> delete_indexes_;

public:
    DeleteExecutor(SmManager *sm_manager, const std::string &tab_name, std::vector<Condition> conds,
                   std::vector<Rid> rids, Context *context)
    {
        sm_manager_ = sm_manager;
        tab_name_ = tab_name;
        tab_ = sm_manager_->db_.get_table(tab_name);
        fh_ = sm_manager_->fhs_.at(tab_name).get();
        conds_ = conds;
        rids_ = rids;
        context_ = context;
        delete_indexes_ = tab_.indexes;
    }

    std::unique_ptr<RmRecord> Next() override
    {
        char *key = new char[tab_.get_col_total_len()];
        // Done： 唯一性检查
        for (auto &index : delete_indexes_)
        {
            // 获取索引管理
            std::vector<Rid> result;
            auto ih_tmp = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
            if (!ih_tmp->get_value(key, &result, context_->txn_))
            {
                throw RMDBError("Index not found for delete operation");
                break;
            }
        }
        for (auto &rid : rids_)
        {
            auto rec = fh_->get_record(rid, context_);
            // 检查相应的记录是否存在
            if (rec == nullptr)
            {
                delete[] key;
                throw RecordNotFoundError(rid.page_no, rid.slot_no);
            }

            // 开始遍历删除旧的索引
            for (auto &index : delete_indexes_)
            {
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
                // 生成旧key，并删除
                int offset = 0;
                for (size_t i = 0; i < (size_t)index.col_num; ++i)
                {
                    memcpy(key + offset, rec->data + index.cols[i].offset, index.cols[i].len);
                    offset += index.cols[i].len;
                }
                ih->delete_entry(key, context_->txn_);
            }
            // 删除记录
            fh_->delete_record(rid, context_);
        }
        delete[] key;
        return nullptr;
    }

    Rid &rid() override { return _abstract_rid; }
};