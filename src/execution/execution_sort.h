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

class SortExecutor : public AbstractExecutor {
   private:
    std::unique_ptr<AbstractExecutor> prev_;
    // ColMeta cols_;                              // 框架中只支持一个键排序，需要自行修改数据结构支持多个键排序
    std::vector<ColMeta> sort_col_metas_; // 用于存储排序列的元数据
    size_t tuple_num;
    std::vector<TabCol> sort_cols_;           // 用于存储多个排序列
    std::vector<ast::OrderByDir> order_dirs_; // 排序方向
    std::vector<size_t> used_tuple;
    std::unique_ptr<RmRecord> current_tuple;

   public:
    SortExecutor(std::unique_ptr<AbstractExecutor> prev, std::vector<TabCol> sort_cols,std::vector<ast::OrderByDir> order_dirs) {
        prev_ = std::move(prev);
        // cols_ = prev_->get_col_offset(sel_cols);
        // is_desc_ = is_desc;
        sort_cols_ = std::move(sort_cols);
        order_dirs_ = std::move(order_dirs);
        tuple_num = 0;
        used_tuple.clear();
        
        // 暂时，不知道如何处理 TODO:HP
        sort_col_metas_.clear();
    }

    void beginTuple() override { 
        
    }

    void nextTuple() override {
        
    }

    std::unique_ptr<RmRecord> Next() override {
        return nullptr;
    }

    Rid &rid() override { return _abstract_rid; }
};