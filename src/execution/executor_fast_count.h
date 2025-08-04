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
#include <thread>
#include <chrono>
#include "common/condition.h"

/**
 * HP小帅
 * 这个是顺序扫描的执行器
 * 这个执行器会扫描整个表，返回符合条件的记录
 */

class FastCountExecutor : public AbstractExecutor
{
private:
    std::string tab_name_;             // 表的名称

    RmFileHandle *fh_;                 // 表的数据文件句柄
    std::vector<ColMeta> cols_;        // scan后生成的记录的字段
    size_t len_;                       // scan后生成的每条记录的长度

    bool is_end_=false;
    // bool is_parent_delete_;
    int count_result_;
    SmManager *sm_manager_;
    
    int count_num_;

public:
    FastCountExecutor(SmManager *sm_manager, std::string tab_name, Context *context, int count_num)
    {
        sm_manager_ = sm_manager;
        tab_name_ = std::move(tab_name);
        count_num_ = count_num;

        TabMeta &tab = sm_manager_->db_.get_table(tab_name_);
        fh_ = sm_manager_->fhs_.at(tab_name_).get();
        cols_ = tab.cols;
        len_ = count_num * sizeof(int32_t);

        context_ = context;
    }

    void beginTuple() override
    {
        count_result_ = fh_->fast_count(context_);
    }

    void nextTuple() override
    {
        is_end_=true;
    }

    std::unique_ptr<RmRecord> Next() override
    {
        std::unique_ptr<RmRecord> record = std::make_unique<RmRecord>(len_);
        // memcpy(record->data, &count_result_, sizeof(int32_t));
        for(int i = 0; i < len_; i += sizeof(int32_t)) {
            memcpy(record->data + i, &count_result_, sizeof(int32_t));
        }
        return record;
    }
    
    RmRecord get_rec(){
        RmRecord record(len_);
        // memcpy(record->data, &count_result_, sizeof(int32_t));
        for (int i = 0; i < len_; i += sizeof(int32_t))
        {
            memcpy(record.data + i, &count_result_, sizeof(int32_t));
        }
        return record;
    }
    
    int32_t get_count_result() const {
        return count_result_;
    }
    const std::vector<ColMeta> &cols() const override
    {
        return cols_;
    };
    Rid &rid() override { return _abstract_rid; }
    bool is_end() const override
    {
        return is_end_;
    };

    size_t tupleLen() const override { return len_; }
};