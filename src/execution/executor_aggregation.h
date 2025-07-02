/**
 * HQZ: 在此添加聚合函数的实现
 */
#pragma once

#include "execution_defs.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include <map>

class AggregationExecutor : public AbstractExecutor {
public:
    AggregationExecutor(std::unique_ptr<AbstractExecutor> prev_executor,
                        const std::vector<TabCol> &sel_cols,
                        const std::vector<std::string> &sel_col_alias,
                        const std::vector<std::string> &tbName,
                        const std::vector<std::string> &alias,
                        const std::vector<TabCol> &group_cols,
                        const std::vector<Condition> &having_conds)
        : prev_(std::move(prev_executor)), sel_cols_(sel_cols), sel_col_alias_(sel_col_alias), tbName_(tbName),
          alias_(alias), group_cols_(group_cols), having_conds_(having_conds),
          has_next_(false), result_idx_(0)
    {
        // 初始化输出列信息
        initOutputCols();
    }

    void beginTuple() override {
        prev_->beginTuple();
        performAggregation();
        has_next_ = !aggregation_results_.empty();
        result_idx_ = 0;
    }
    
    void nextTuple() override {
        result_idx_++;
        has_next_ = result_idx_ < aggregation_results_.size();
    }
    
    bool is_end() const override {
        return !has_next_;
    }
    
    std::unique_ptr<RmRecord> Next() override {
        if (is_end()) {
            return nullptr;
        }
        return std::make_unique<RmRecord>(aggregation_results_[result_idx_]);
    }
    
    Rid &rid() override { return _abstract_rid; }
    
    const std::vector<ColMeta> &cols() const override { return cols_; }

    std::vector<std::string> &sel_col_alias() { return sel_col_alias_; }

private:
    std::unique_ptr<AbstractExecutor> prev_;
    std::vector<TabCol> sel_cols_;
    std::vector<std::string> sel_col_alias_;//表的别名
    std::vector<std::string> tbName_;
    std::vector<std::string> alias_;
    std::vector<TabCol> group_cols_;
    std::vector<Condition> having_conds_;
    
    // 聚合相关成员变量
    std::vector<ColMeta> cols_;
    std::vector<RmRecord> aggregation_results_;
    bool has_next_;
    size_t result_idx_;
    size_t len_;
    
    void initOutputCols() {
        size_t curr_offset = 0;
        auto &prev_cols = prev_->cols();
        
        for (auto &sel_col : sel_cols_) {
            ColMeta col;
            // 检查是否为聚合函数
            if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT) {
                col.name = sel_col.col_name;
                col.type = TYPE_INT;  // COUNT返回整数
                col.len = sizeof(int);
                col.offset = curr_offset;
                curr_offset += col.len;
            } else {
                // 普通列或分组列
                auto pos = get_col(prev_cols, sel_col);
                col = *pos;
                col.offset = curr_offset;
                curr_offset += col.len;
            }
            cols_.push_back(col);
        }
        len_ = curr_offset;
    }
    
    void performAggregation() {
        aggregation_results_.clear();
        
        if (group_cols_.empty()) {
            // 无GROUP BY的全表聚合
            performGlobalAggregation();
        } else {
            // 有GROUP BY的分组聚合
            performGroupAggregation();
        }
    }
    
    void performGlobalAggregation() {
        std::map<ast::AggregationType, int> agg_results;
        agg_results[ast::AggregationType::AGGR_TYPE_COUNT] = 0;
        
        // 遍历所有记录进行聚合计算
        while (!prev_->is_end()) {
            auto rec = prev_->Next();
            if (rec) {
                // 对每个聚合函数进行计算
                for (auto &sel_col : sel_cols_) {
                    if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT) {
                        agg_results[ast::AggregationType::AGGR_TYPE_COUNT]++;
                    }
                }
            }
            prev_->nextTuple();
        }
        
        // 创建结果记录
        RmRecord result(len_);
        size_t offset = 0;
        
        for (size_t i = 0; i < sel_cols_.size(); i++) {
            if (sel_cols_[i].aggr == ast::AggregationType::AGGR_TYPE_COUNT) {
                int count_val = agg_results[ast::AggregationType::AGGR_TYPE_COUNT];
                memcpy(result.data + offset, &count_val, sizeof(int));
                offset += sizeof(int);
            } else {
                // 处理其他非聚合列（如果有的话）
                offset += cols_[i].len;
            }
        }
        
        aggregation_results_.push_back(result);
    }
    
    void performGroupAggregation() {
        std::map<std::string, std::map<ast::AggregationType, int>> group_agg_results;
        auto &prev_cols = prev_->cols();
        
        // 遍历所有记录进行分组聚合
        while (!prev_->is_end()) {
            auto rec = prev_->Next();
            if (rec) {
                // 构建分组键
                std::string group_key;
                for (auto &group_col : group_cols_) {
                    auto pos = get_col(prev_cols, group_col);
                    size_t col_offset = pos->offset;
                    group_key += std::string(rec->data + col_offset, pos->len);
                }
                
                // 对每个聚合函数进行计算
                for (auto &sel_col : sel_cols_) {
                    if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT) {
                        group_agg_results[group_key][ast::AggregationType::AGGR_TYPE_COUNT]++;
                    }
                }
            }
            prev_->nextTuple();
        }
        
        // 为每个分组创建结果记录
        for (auto &group_pair : group_agg_results) {
            RmRecord result(len_);
            size_t offset = 0;
            
            for (size_t i = 0; i < sel_cols_.size(); i++) {
                if (sel_cols_[i].aggr == ast::AggregationType::AGGR_TYPE_COUNT) {
                    int count_val = group_pair.second[ast::AggregationType::AGGR_TYPE_COUNT];
                    memcpy(result.data + offset, &count_val, sizeof(int));
                    offset += sizeof(int);
                } else {
                    // 处理分组列和其他列
                    offset += cols_[i].len;
                }
            }
            
            aggregation_results_.push_back(result);
        }
    }

    
};