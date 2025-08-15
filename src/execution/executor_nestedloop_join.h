/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */
/**
 * HQZ
 * 对这个函数进行修改，在HP添加的函数的基础上进行条件判断，实现NEstloopJoin
 */
#pragma once
#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include "common/condition.h"

class NestedLoopJoinExecutor : public AbstractExecutor {
   private:
    std::unique_ptr<AbstractExecutor> left_executor_;    // 左儿子节点（需要join的表）
    std::unique_ptr<AbstractExecutor> right_executor_;   // 右儿子节点（需要join的表）
    size_t tuple_len_;                                // join后获得的每条记录的长度
    std::vector<ColMeta> cols_;                 // join后获得的记录的字段

    std::vector<Condition> conditions_;          // join条件
    bool is_end_;

   public:
    NestedLoopJoinExecutor(std::unique_ptr<AbstractExecutor> left, std::unique_ptr<AbstractExecutor> right, 
                            std::vector<Condition> conds) {
        left_executor_ = std::move(left);
        right_executor_ = std::move(right);
        tuple_len_ = left_executor_->tupleLen() + right_executor_->tupleLen();
        cols_ = left_executor_->cols();
        
        auto right_cols = right_executor_->cols();
        for (auto &col : right_cols) {
            col.offset += left_executor_->tupleLen();
        }

        cols_.insert(cols_.end(), right_cols.begin(), right_cols.end());
        is_end_ = false;
        conditions_ = std::move(conds);
        
        // 处理条件中的列匹配信息
        for(auto &cond : conditions_) {
            auto lhs_pos = get_col(cols_, cond.lhs_col);
            cond.lhs_colmeta_iter = lhs_pos;
            if(!cond.is_rhs_val) {
                auto rhs_pos = get_col(cols_, cond.rhs_col);
                cond.rhs_colmeta_iter = rhs_pos;
            }
            else {
                cond.rhs_val.tocast(lhs_pos->type);
            }
        }
    }

    /*
        HQZ：这个是进行初始化，是为了找到第一个满足条件连接的组合   
    */
    void beginTuple() override {
        is_end_ = false;
        left_executor_->beginTuple();
        while (!left_executor_->is_end())
        {
            auto rec_left = left_executor_->Next();
            if(rec_left == nullptr) {
                throw InternalError("NestedLoopJoinExecutor::beginTuple()::left record == nullptr");
            }
            std::unique_ptr<RmRecord> new_rec = std::make_unique<RmRecord>(tuple_len_);
            memcpy(new_rec->data, rec_left->data, left_executor_->tupleLen());
            // 这里是每次都重新扫描一次右表
            right_executor_->beginTuple();
            while (!right_executor_->is_end())
            {
                auto rec_right = right_executor_->Next();
                memcpy(new_rec->data + left_executor_->tupleLen(), rec_right->data, right_executor_->tupleLen());
                if (check_Conditions(conditions_, new_rec))
                {
                    return;
                }
                right_executor_->nextTuple();
            }
            left_executor_->nextTuple();
        }
        is_end_ = true;
    }

    void nextTuple() override {
        right_executor_->nextTuple();
        while(!left_executor_->is_end()){
            auto rec_left = left_executor_->Next();
            std::unique_ptr<RmRecord> new_rec = std::make_unique<RmRecord>(tuple_len_);
            memcpy(new_rec->data, rec_left->data, left_executor_->tupleLen());
            while(!right_executor_->is_end()){
                auto rec_right = right_executor_->Next();
                if(rec_right == nullptr) {
                    throw InternalError("NestedLoopJoinExecutor::nextTuple()::right record == nullptr");
                }
                memcpy(new_rec->data + left_executor_->tupleLen(), rec_right->data, right_executor_->tupleLen());
                if(check_Conditions(conditions_, new_rec)) {
                    return;
                }
                right_executor_->nextTuple();
            }
            right_executor_->beginTuple();
            left_executor_->nextTuple();
        }
        is_end_=true;
    }

    

    std::unique_ptr<RmRecord> Next() override {
        // TODO:这里是不是可以直接在nextTuple中记录好数据？
        // 直接获取当前位置的记录
        auto left_rec = left_executor_->Next();
        auto right_rec = right_executor_->Next();
        
        if(left_rec == nullptr || right_rec == nullptr) {
            throw InternalError("NestedLoopJoinExecutor::Next()::record == nullptr");
        }
        
        std::unique_ptr<RmRecord> new_rec = std::make_unique<RmRecord>(tuple_len_);
        memcpy(new_rec->data, left_rec->data, left_executor_->tupleLen());
        memcpy(new_rec->data + left_executor_->tupleLen(), right_rec->data, right_executor_->tupleLen());
        return new_rec;
    }

    bool is_end() const override { return is_end_; }

    const std::vector<ColMeta> &cols() const override { return cols_; }

    size_t tupleLen() const override { return tuple_len_; }

    Rid &rid() override { return _abstract_rid; }
};