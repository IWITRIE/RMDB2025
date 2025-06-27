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

// #include "common/condition.h"

/**
 * HP小帅
 * 这个是顺序扫描的执行器
 * 这个执行器会扫描整个表，返回符合条件的记录
 */


class SeqScanExecutor : public AbstractExecutor {
   private:
    std::string tab_name_;              // 表的名称
    std::vector<Condition> conds_;      // scan的条件，原始条件
    RmFileHandle *fh_;                  // 表的数据文件句柄
    std::vector<ColMeta> cols_;         // scan后生成的记录的字段
    size_t len_;                        // scan后生成的每条记录的长度
    std::vector<Condition> fed_conds_;  // 同conds_，两个字段相同，这个是处理后的条件，比如减少一些死条件什么的

    Rid rid_;                           // 当前迭代器所指记录的rid
    std::unique_ptr<RecScan> scan_;     // table_iterator迭代器

    SmManager *sm_manager_;

   public:
    SeqScanExecutor(SmManager *sm_manager, std::string tab_name, std::vector<Condition> conds, Context *context) {
        sm_manager_ = sm_manager;
        tab_name_ = std::move(tab_name);
        conds_ = std::move(conds);
        TabMeta &tab = sm_manager_->db_.get_table(tab_name_);
        fh_ = sm_manager_->fhs_.at(tab_name_).get();
        cols_ = tab.cols;
        len_ = cols_.back().offset + cols_.back().len;

        context_ = context;

        fed_conds_ = conds_;
    }

    void beginTuple() override {
        scan_ = std::make_unique<RmScan>(fh_);

        std::unique_ptr<RmRecord> rec;
        
        // TODO: 这里需要加上条件的判断，判断是否符合条件
        // 现在是没条件过滤的版本

        // 找到符合过滤条件的第一个记录
        while (!scan_->is_end())
        {
            //获取第一个记录
            rec = fh_->get_record(scan_->rid(), context_);
            // if (check_Conditions(fed_conds_, rec))
            //     break;
            scan_->next();
        }
        
        rid_ = scan_->rid();
    }

    void nextTuple() override {
        scan_->next();
        rid_ = scan_->rid();
    }

    std::unique_ptr<RmRecord> Next() override {
        return fh_->get_record(rid_, context_);
        // return nullptr;
    }

    Rid &rid() override { return rid_; }

    const std::vector<ColMeta> &cols() const override
    {
        return cols_;
    };

    bool is_end() const override {
        return scan_->is_end();
    };
};