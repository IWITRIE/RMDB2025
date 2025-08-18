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

class AntiJoinExecutor : public AbstractExecutor {
private:
    std::unique_ptr<AbstractExecutor> left_executor_;
    std::unique_ptr<AbstractExecutor> right_executor_;
    size_t tuple_len_;
    std::vector<ColMeta> cols_;                 // 只包含左表列（用于返回）
    std::vector<ColMeta> all_cols_;             // 包含左右表所有列（用于条件检查）
    std::vector<Condition> conditions_;
    bool is_end_;
    std::unique_ptr<RmRecord> current_matched_record_;  // 缓存当前匹配的记录

public:
    AntiJoinExecutor(std::unique_ptr<AbstractExecutor> left, std::unique_ptr<AbstractExecutor> right, 
                     std::vector<Condition> conds) {
        left_executor_ = std::move(left);
        right_executor_ = std::move(right);
        tuple_len_ = left_executor_->tupleLen();  // 只返回左表数据
        cols_ = left_executor_->cols();           // 只返回左表列
        
        // **构建包含左右表所有列的完整列表，用于条件检查**
        all_cols_ = left_executor_->cols();
        auto right_cols = right_executor_->cols();
        for (auto &col : right_cols) {
            col.offset += left_executor_->tupleLen();  // 调整右表列的偏移量
        }
        all_cols_.insert(all_cols_.end(), right_cols.begin(), right_cols.end());
        
        is_end_ = false;
        conditions_ = std::move(conds);
        current_matched_record_ = nullptr;
        
        // **使用完整列信息处理条件**
        for(auto &cond : conditions_) {
            auto lhs_pos = get_col(all_cols_, cond.lhs_col);  // 从完整列表中查找
            cond.lhs_colmeta_iter = lhs_pos;
            if(!cond.is_rhs_val) {
                auto rhs_pos = get_col(all_cols_, cond.rhs_col);  // 从完整列表中查找
                cond.rhs_colmeta_iter = rhs_pos;
            }
            else {
                cond.rhs_val.tocast(lhs_pos->type);
            }
        }
    }

    void beginTuple() override {
        is_end_ = false;
        left_executor_->beginTuple();
        findAndCacheNextMatch();
    }

    void nextTuple() override {
        left_executor_->nextTuple();
        findAndCacheNextMatch();
    }

private:
    void findAndCacheNextMatch() {
        current_matched_record_ = nullptr;
        
        while(!left_executor_->is_end()) {
            auto current_left = left_executor_->Next();
            
            // 检查这个左表记录是否在右表中有匹配
            if (!hasMatchInRightTable(current_left)) {
                // 找到匹配，缓存左表记录
                current_matched_record_ = std::make_unique<RmRecord>(tuple_len_);
                memcpy(current_matched_record_->data, current_left->data, tuple_len_);
                return;
            }
            
            left_executor_->nextTuple();
        }
        is_end_ = true;
    }

    bool hasMatchInRightTable(const std::unique_ptr<RmRecord>& left_rec) {
        right_executor_->beginTuple();
        
        while(!right_executor_->is_end()) {
            auto right_rec = right_executor_->Next();
            
            // **构建完整记录用于条件检查**
            std::unique_ptr<RmRecord> combined_rec = std::make_unique<RmRecord>(
                left_executor_->tupleLen() + right_executor_->tupleLen());
            memcpy(combined_rec->data, left_rec->data, left_executor_->tupleLen());
            memcpy(combined_rec->data + left_executor_->tupleLen(), 
                   right_rec->data, right_executor_->tupleLen());
            
            if (check_Conditions(conditions_, combined_rec)) {
                return true;  // 找到匹配
            }
            
            right_executor_->nextTuple();
        }
        
        return false;  // 没有匹配
    }

public:
    std::unique_ptr<RmRecord> Next() override {
        if (current_matched_record_ == nullptr) {
            throw InternalError("No current matched record available");
        }
        
        // 返回缓存记录的副本
        std::unique_ptr<RmRecord> result = std::make_unique<RmRecord>(tuple_len_);
        memcpy(result->data, current_matched_record_->data, tuple_len_);
        return result;
    }

    bool is_end() const override { return is_end_; }
    const std::vector<ColMeta> &cols() const override { return cols_; }  // 只返回左表列
    size_t tupleLen() const override { return tuple_len_; }
    Rid &rid() override { return _abstract_rid; }
};