#pragma once

#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include <vector>
#include <string>

/**
 * 仅支持无 WHERE、无 GROUP BY，且聚合函数为 COUNT, MIN, MAX。
 * COUNT 用 fast_count；MIN/MAX 直接从 B+ 树索引首/尾获取。
 */

class FastAggrExecutor : public AbstractExecutor
{
private:
    std::string tab_name_;
    SmManager *sm_manager_;
    Context *context_;

    RmFileHandle *fh_;
    std::vector<ColMeta> cols_; // 表的列元信息
    size_t len_;                // 输出记录总字节数
    bool is_end_{false};

    std::vector<float> results_; // 存放每个聚合值
    std::vector<TabCol> sel_cols_;
    std::vector<ColMeta> sel_cols_meta_; // 投影列的元数据

    std::vector<IxIndexHandle*> idxhs_; // 用于存储打开的索引句柄

public:
    FastAggrExecutor(
        SmManager *sm_manager,
        const std::string &tab_name,
        Context *context,
        const std::vector<TabCol> &sel_cols)
    {
        sm_manager_ = sm_manager;
        tab_name_ = tab_name;
        context_ = context;

        // 打开表
        TabMeta &tab = sm_manager_->db_.get_table(tab_name_);
        fh_ = sm_manager_->fhs_.at(tab_name_).get();
        cols_ = tab.cols;
        sel_cols_ = sel_cols;
        
        // 获取投影列的元数据
        for (const auto &col : sel_cols_)
        {
            auto col_meta = tab.get_col(col.col_name);
            if (col_meta!= cols_.end())
            {
                sel_cols_meta_.push_back(*col_meta);
                len_ += col_meta->len; // 计算输出记录的总字节数
            }
            else
            {
                throw InternalError("FastAggrExecuto::Column " + col.col_name + " not found in table " + tab_name_);
            }
        }
        
        // 获取索引
        for(auto &col : sel_cols_)
        {
            if (col.aggr == ast::AggregationType::AGGR_TYPE_MAX || col.aggr == ast::AggregationType::AGGR_TYPE_MIN)
            {
                //应该在进来前判断是否为单列索引
                // std::vector<std::string> col_names = {col.col_name};
                // if (tab.is_index(col_names))
                // {
                    auto index_meta = tab.get_index_meta({col.col_name});
                    if (index_meta != tab.indexes.end())
                    {
                        // 打开索引
                        IxIndexHandle *ix_hdl = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, {col.col_name})).get();
                        idxhs_.push_back(ix_hdl);
                    }
                    else
                    {
                        throw InternalError("Index for column " + col.col_name + " not found in table " + tab_name_);
                    }
                // }
                // else
                // {
                //     throw InternalError("Column " + col.col_name + " does not have an index in table " + tab_name_);
                // }
            }
        }
    }

    void beginTuple() override
    {
        results_.clear();
        // results_.resize(sel_cols_.size(), 0.0f); // 初始化聚合结果为0
        // 依次计算各聚合值
        int i = 0;
        for(auto sel_col : sel_cols_)
        {
            if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT)
            {
                // 使用 fast_count
                results_.push_back(fh_->fast_count(context_));
            }
            else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX || sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN)
            {
                // 使用索引获取最大/最小值
                if (!idxhs_.empty())
                {
                    auto &index_handle = idxhs_[i++];
                    float res = 0.0;
                    if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX)
                    {
                        res = index_handle->get_max_value();
                    }
                    else
                    {
                        res = index_handle->get_min_value();
                    }
                    results_.push_back(res);
                }
            }
        }
    }

    std::unique_ptr<RmRecord> Next() override
    {
        return std::make_unique<RmRecord>(get_rec());
    }

    RmRecord get_rec()
    {
        RmRecord record(len_);
        int offset = 0;
        for(int i = 0; i < sel_cols_.size(); i++)
        {
            auto sel_col = sel_cols_[i];
            // 根据聚合类型填充结果
            if(sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT){
                int32_t count_val = static_cast<int32_t>(results_[i]);
                std::memcpy(record.data + offset, &count_val, sizeof(int32_t));
                offset += sizeof(int32_t);
            }
            else if (sel_col.type == TYPE_INT){
                int32_t val = static_cast<int32_t>(results_[i]);
                std::memcpy(record.data + offset, &val, sizeof(int32_t));
                offset += sizeof(int32_t);
            }
            else if (sel_col.type == TYPE_FLOAT){
                float val = results_[i];
                std::memcpy(record.data + offset, &val, sizeof(float));
                offset += sizeof(float);
            }
            else {
                throw InternalError("get_rec()::Unsupported type for aggregation result");
            }
        }
        return record;
    }

    const std::vector<ColMeta> &cols() const override
    {
        return cols_;
    }

    Rid &rid() override
    {
        return _abstract_rid;
    }

    bool is_end() const override
    {
        return is_end_;
    }

    size_t tupleLen() const override
    {
        return len_;
    }
};
