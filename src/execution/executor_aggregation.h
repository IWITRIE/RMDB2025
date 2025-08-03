/**
 * HQZ: 在此添加聚合函数的实现
 */
#pragma once

#include "execution_defs.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include "common/condition.h"
#include <climits>
#include <map>
#include "executor_fast_count.h"  
#include "executor_fast_aggr.h"  
namespace std
{
    template <>
    struct hash<TabCol>
    {
        size_t operator()(const TabCol &col) const
        {
            size_t h1 = std::hash<std::string>()(col.col_name);
            size_t h2 = std::hash<std::string>()(col.tab_name);
            size_t h3 = std::hash<int>()(col.aggr);

            // 使用标准的哈希混合公式
            return h1 ^ (h2 * 31) ^ (h3 * 17);
        }
    };
} // namespace std

class AggregationExecutor : public AbstractExecutor
{
public:
    AggregationExecutor(std::unique_ptr<AbstractExecutor> prev_executor,
                        const std::vector<TabCol> &sel_cols,
                        const std::vector<std::string> &sel_col_alias,
                        const std::vector<std::string> &tbName,
                        const std::vector<std::string> &alias,
                        const std::vector<TabCol> &group_cols,
                        const std::vector<Condition> &having_conds,
                        int limit)
        : prev_(std::move(prev_executor)), sel_cols_(sel_cols), sel_col_alias_(sel_col_alias), tbName_(tbName),
          alias_(alias), group_cols_(group_cols), having_conds_(having_conds),
          has_next_(false), result_idx_(0)
    {
        limit_ = limit;
        if (limit_ == -1)
        {
            limit_ = std::numeric_limits<int>::max(); // 如果没有限制行数，设置为最大值
        }
        // 初始化输出列信息
        initOutputCols();
        len_=0;
        for (auto col:cols_){
            len_+=col.len;
        }
    }

    void beginTuple() override
    {
        prev_->beginTuple();
        performAggregation(); // 一下子计算全部结果

        has_next_ = !aggregation_results_.empty();
        result_idx_ = 0;
        // 修正：limit为0时直接结束
        if (limit_ == 0)
        {
            has_next_ = false;
        }
    }

    void nextTuple() override
    {
        result_idx_++;
        if (result_idx_ >= limit_ || result_idx_ >= aggregation_results_.size())
        {
            has_next_ = false;
        }
    }

    bool is_end() const override
    {
        return !has_next_;
    }

    std::unique_ptr<RmRecord> Next() override
    {
        if (is_end())
        {
            return nullptr;
        }
        return std::make_unique<RmRecord>(aggregation_results_[result_idx_]);
    }

    Rid &rid() override { return _abstract_rid; }

    const std::vector<ColMeta> &cols() const override { return cols_; }

    std::vector<std::string> &sel_col_alias() { return sel_col_alias_; }

    size_t tupleLen() const override { return len_; }

private:
    std::unique_ptr<AbstractExecutor> prev_; // 子执行器
    std::vector<TabCol> sel_cols_;           // 投影列
    std::vector<std::string> sel_col_alias_; // 投影列的别名
    std::vector<std::string> tbName_;
    std::vector<std::string> alias_;
    std::vector<TabCol> group_cols_;      // 分组列属性
    std::vector<Condition> having_conds_; // having条件

    // 聚合相关成员变量
    std::vector<ColMeta> cols_; // 记录打印信息，这里记录的不是原始列
    // std::vector<size_t> sel_idxs_; // 选择的列在原始列中的索引
    std::vector<RmRecord> aggregation_results_;
    std::vector<int> avg_num_; // 记录每组的平均值
    bool has_next_;
    size_t result_idx_;
    size_t len_;              // 输出一行的长度
    std::vector<int> offsets; // 投影列在结果中的索引

    std::vector<TabCol> having_cols_;       // 用于存储having条件中的列
    std::vector<ColMeta> having_cols_meta_; // 用于存储having条件中的列的元数据
    std::vector<int> having_offsets;        // 用于存储having条件中的列在记录中的偏移量

    std::vector<TabCol> order_by_cols_;       // 用于存储ORDER BY列
    std::vector<ColMeta> order_by_cols_meta_; // 用于存储ORDER BY列的元数据
    std::vector<int> order_by_offsets;        // 用于存储ORDER BY列在结果中的偏移量

    // limit
    int limit_ = -1; // 默认没有限制行数，-1表示无限制

    // 初始化输出列信息,还要初始化having信息
    void initOutputCols()
    {
        size_t curr_offset = 0;
        auto &prev_cols = prev_->cols(); // 获取表中所有的colmeta

        for (auto &sel_col : sel_cols_)
        {
            /**
             * 用一个col记录信息，需要记录：
             * tpye：这一列在记录中的类型
             */
            // 记录投影列的信息
            ColMeta col;
            if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT)
            {
                if (sel_col.col_name == "*")
                {
                    offsets.push_back(0); // 保存当前列再原始列中的的偏移量,count*直接取0
                }
                else
                { // 如果不是*，那么需要获取原始列信息
                    auto pos = get_col(prev_cols, sel_col);
                    col = *pos;                    // 获取原始列信息
                    offsets.push_back(col.offset); // 保存当前列再原始列中的的偏移量
                }
                col.offset = curr_offset; // 在结果列的偏移量
                col.len = sizeof(int);
                col.type = TYPE_INT; // COUNT(*) 返回整数
                curr_offset += col.len;
            }
            else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX || sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN || sel_col.aggr == ast::AggregationType::AGGR_TYPE_AVG || sel_col.aggr == ast::AggregationType::AGGR_TYPE_SUM)
            {
                auto pos = get_col(prev_cols, sel_col);
                col = *pos; // 获取原始列信息

                offsets.push_back(col.offset); // 保存当前列在原始列中的的偏移量
                col.offset = curr_offset;      // 在结果列的偏移量

                // if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_AVG)
                // {
                //     col.len = sizeof(float);
                //     col.type = TYPE_FLOAT; // AVG总是返回浮点数
                // }
                // else 
                if (col.type == TYPE_FLOAT)
                {
                    col.len = sizeof(float);//这里先存原本的数据类型
                }
                else if (col.type == TYPE_INT)
                {
                    col.len = sizeof(int);
                }
                else
                {
                    throw IncompatibleTypeError(coltype2str(col.type), "aggr requires numeric type");
                }
                curr_offset += col.len;
            }
            else
            { // 如果和聚合函数没关系，就是普通列
                // 普通列或分组列
                auto pos = get_col(prev_cols, sel_col);
                col = *pos;
                offsets.push_back(col.offset); // 保存当前列再原始列中的的偏移量
                col.offset = curr_offset;
                curr_offset += col.len;
            }
            cols_.push_back(col);
        }
        len_ = curr_offset;

        // 记录having_conds_的左边列信息
        for (const auto &cond : having_conds_)
        {
            TabCol col = cond.lhs_col;
            ColMeta col_meta;
            if (col.col_name == "*" && col.aggr == ast::AggregationType::AGGR_TYPE_COUNT)
            {
                // 如果是COUNT(*)，则不需要记录列信息
                col_meta.name = "*";
                col_meta.len = sizeof(int);
                col_meta.type = TYPE_INT; // COUNT(*) 返回整数
                having_cols_meta_.push_back(col_meta);
                having_cols_.push_back(col);
                having_offsets.push_back(0); // COUNT(*) 在原始列中的偏移量为0
            }
            else
            {
                auto pos = get_col(prev_cols, col);
                col_meta = *pos; // 获取原始列信息
                having_cols_meta_.push_back(*pos);
                having_cols_.push_back(col);
                having_offsets.push_back(pos->offset); // 保存当前列在原始列中的偏移量
            }
        }
    }

    /**
     * HP:获取某一列的数据，来计算聚合结果，结果输出两个值，如果为整数，那么浮点数输出为0
     * @param rec: 当前记录
     * @param type: 列的数据类型
     * @param val_int: 输出整数值
     * @param val_float: 输出浮点数值
     * @param col: 列的元数据（没用到）
     * @param sel_col: 选择的列信息
     * @param offset: 列在记录中的偏移量
     * @param has_groupby: 是否有GROUP BY
     */
    void get_col_val_aggr(std::unique_ptr<RmRecord> &rec, ColType type, int &val_int, float &val_float, ColMeta col, TabCol sel_col, int offset, bool has_groupby)
    {
        val_float = 0;
        val_int = 0;
        if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT)
        {
            // COUNT函数直接返回1
            val_int = 1;
            val_float = 0.0f;
        }
        // 获取数据中具体某个列的数据
        else if (type == TYPE_INT)
        {
            memcpy(&val_int, rec->data + offset, sizeof(int));
        }
        else if (type == TYPE_FLOAT)
        {
            memcpy(&val_float, rec->data + offset, sizeof(float));
        }
        else if (has_groupby == 0) // 如果没有groupby
        {
            throw IncompatibleTypeError(coltype2str(col.type), "aggr requires numeric type");
        }
        return;
    }

    // 计算聚合函数
    void performAggregation()
    {
        aggregation_results_.clear();

        if (group_cols_.empty())
        {
            // 无GROUP BY的全表聚合
            performGlobalAggregation();
        }
        else
        {
            // 有GROUP BY的分组聚合
            performGroupAggregation();
        }
    }

    void performGlobalAggregation()
    {
        if(auto fast_count = dynamic_cast<FastCountExecutor*>(prev_.get())) {
            // 直接使用FastCountExecutor的结果
            // prev_->beginTuple();
            auto rec = fast_count->get_rec();
            aggregation_results_.push_back(rec);
            return;
        }
        else if(auto fast_aggr = dynamic_cast<FastAggrExecutor*>(prev_.get())){
            // prev_->beginTuple();
            auto rec = fast_aggr->get_rec();
            aggregation_results_.push_back(rec);
            return;
        }
        
        // 所有聚合函数的结果都是整数或者浮点数，先用浮点数记录，最后输出的时候转换整数即可
        std::vector<float> agg_results;
        int avg_count = 0; // 用于计算AVG的计数器

        // 初始化聚合结果
        agg_results.resize(sel_cols_.size(), 0.0f); // 初始化为0
        
        // 遍历所有记录进行聚合计算
        // 这里假设前面已经检查合法性（在分析部分做了
        while (!prev_->is_end())
        {
            auto rec = prev_->Next();
            if (rec)
            {
                // 对每个聚合函数进行计算
                for (int i = 0; i < sel_cols_.size(); i++)
                {
                    auto sel_col = sel_cols_[i];

                    // 获取对应列的数据
                    int int_val = 0;
                    float float_val = 0;
                    get_col_val_aggr(rec, cols_[i].type, int_val, float_val, cols_[i], sel_col, offsets[i], 0);

                    // COUNT
                    if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT)
                    {
                        agg_results[i] += 1;
                    }
                    // AVG
                    else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_AVG)
                    {
                        // 获取数据中具体某个列的数据
                        // 其中有一个会是0，根据数据类型决定的
                        agg_results[i] += int_val + float_val;
                    }
                    // SUM
                    else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_SUM)
                    {
                        agg_results[i] += int_val + float_val;
                    }
                    // MAX
                    else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX)
                    {
                        if (avg_count == 0)
                        {
                            agg_results[i] = int_val + float_val; // 初始化MAX
                        }
                        else if (agg_results[i] < int_val + float_val)
                        {
                            agg_results[i] = int_val + float_val;
                        }
                    }
                    // MIN
                    else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN)
                    {
                        if (avg_count == 0)
                        {
                            agg_results[i] = int_val + float_val; // 初始化MIN
                        }
                        else if (agg_results[i] > int_val + float_val)
                        {
                            agg_results[i] = int_val + float_val;
                        }
                    }
                }
                avg_count++;
            }
            prev_->nextTuple();
        }

        // 创建结果记录
        RmRecord result(len_);
        size_t offset = 0;

        for (int i = 0; i < sel_cols_.size(); i++)
        {
            auto sel_col = sel_cols_[i];
            if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT)
            {
                int count_val = int(agg_results[i]);
                memcpy(result.data + offset, &count_val, sizeof(int));
                offset += sizeof(int);
            }
            else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_AVG)
            {
                float avg_val = float(agg_results[i]);
                if (avg_count == 0)
                {
                    avg_val = std::nanf(""); // 如果没有记录，返回NaN
                }
                else if (avg_count > 0)
                {
                    avg_val /= avg_count; // 计算平均值
                }
                cols_[i].type = TYPE_FLOAT; // AVG总是返回浮点数
                cols_[i].len = sizeof(float);
                memcpy(result.data + offset, &avg_val, sizeof(float));
                offset += sizeof(float);
            }
            else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX || sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN || sel_col.aggr == ast::AggregationType::AGGR_TYPE_SUM)
            {
                if (cols_[i].type == TYPE_INT)
                {
                    int val = int(agg_results[i]);
                    if (avg_count == 0)
                    {
                        val = std::nan(""); // 如果没有记录，返回NaN
                    }
                    memcpy(result.data + offset, &val, sizeof(int));
                    offset += sizeof(int);
                }
                else if (cols_[i].type == TYPE_FLOAT)
                {
                    float val = float(agg_results[i]);
                    if (avg_count == 0)
                    {
                        val = std::nanf(""); // 如果没有记录，返回NaN
                    }
                    memcpy(result.data + offset, &val, sizeof(float));
                    offset += sizeof(float);
                }
                else
                {
                    throw IncompatibleTypeError(coltype2str(cols_[i].type), "aggr requires numeric type");
                }
            }
            else // 如果不是聚合函数,报错，当有聚合函数的时候，一定全部都是聚合函数
            {
                throw InternalError("An aggregate function and a projected column appear together without a GROUP BY clause.");
            }
        }
        // 没有分组的时候，只有一个结果记录
        aggregation_results_.push_back(result);
    }

    // 对每个聚合函数进行计算
    // TODO:HP:这里需要重构，对应顺序不对
    void performGroupAggregation()
    {
        std::vector<std::vector<float>> group_agg_results;
        std::vector<std::vector<float>> group_having_results;
        std::vector<std::vector<Value>> group_having_vals; // 用于HAVING条件的聚合结果
        std::vector<int> group_count;                      // 用于avg计算平均数

        std::unordered_map<std::string, int> key2idx;
        group_agg_results.clear();
        group_having_results.clear();
        group_having_vals.clear();
        group_count.clear();
        key2idx.clear();
        int idx_count = 0;

        auto &prev_cols = prev_->cols();

        // 遍历所有记录进行分组聚合
        while (!prev_->is_end())
        {
            auto rec = prev_->Next();
            if (rec)
            {
                // 构建分组键
                std::string group_key;
                for (auto &group_col : group_cols_)
                {
                    auto pos = get_col(prev_cols, group_col);
                    size_t col_offset = pos->offset;
                    group_key += std::string(rec->data + col_offset, pos->len);
                }

                // 如果是第一次遇到这个分组,分配id，并初始化结果
                if (key2idx.find(group_key) == key2idx.end())
                {
                    // int idx = idx_count++;      // 分配一个新的ID
                    key2idx[group_key] = idx_count;      // 记录分组键和ID的映射关系
                    group_agg_results.emplace_back();    // 添加一个新的聚合结果
                    group_having_results.emplace_back(); // 添加一个新的HAVING结果
                    group_having_vals.emplace_back();    // 添加一个新的HAVING值
                    group_count.push_back(0);            // 添加一个新的计数器
                    // 初始化聚合结果和HAVING结果
                    group_agg_results[idx_count].resize(sel_cols_.size(), 0.0f);       // 初始化聚合结果
                    group_having_results[idx_count].resize(having_cols_.size(), 0.0f); // 初始化HAVING结果
                    group_having_vals[idx_count].resize(having_cols_.size());          // 初始化HAVING值
                    group_count[idx_count] = 0;                                        // 初始化计数
                    idx_count++;
                }
                int idx = key2idx[group_key]; // 获取分组ID

                // 对每个聚合函数进行计算
                cul_every_aggr(sel_cols_, cols_, rec, idx, group_agg_results, group_count, offsets);
                //
                // 也要计算having中的结果
                cul_every_aggr(having_cols_, having_cols_meta_, rec, idx, group_having_results, group_count, having_offsets);
                // 增加计数成果
                group_count[idx]++;
            }
            prev_->nextTuple();
        }

        // 为每个分组创建结果记录
        for (auto key_idx : key2idx)
        {
            const auto key = key_idx.first;
            int idx = key_idx.second;
            RmRecord result(len_);
            size_t offset = 0;

            for (size_t i = 0; i < sel_cols_.size(); i++)
            {
                auto sel_col = sel_cols_[i];
                if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT)
                {
                    int count_val = int(group_agg_results[idx][i]);
                    memcpy(result.data + offset, &count_val, sizeof(int));
                    offset += sizeof(int);
                }
                else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_AVG)
                {
                    float avg_val = float(group_agg_results[idx][i]);
                    if (group_count[key_idx.second] == 0)
                    {                   // 应该返回NULL
                        avg_val = 0.0f; // 避免除以0
                    }
                    else
                    {
                        avg_val /= group_count[idx]; // 计算平均值
                    }
                    cols_[i].type = TYPE_FLOAT; // AVG总是返回浮点数
                    cols_[i].len = sizeof(float);
                    memcpy(result.data + offset, &avg_val, sizeof(float));
                    offset += sizeof(float);
                }
                else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX || sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN || sel_col.aggr == ast::AggregationType::AGGR_TYPE_SUM)
                {
                    if (cols_[i].type == TYPE_INT)
                    {
                        int val = int(group_agg_results[idx][i]);
                        memcpy(result.data + offset, &val, sizeof(int));
                        offset += sizeof(int);
                    }
                    else if (cols_[i].type == TYPE_FLOAT)
                    {
                        float val = float(group_agg_results[idx][i]);
                        memcpy(result.data + offset, &val, sizeof(float));
                        offset += sizeof(float);
                    }
                    else
                    {
                        throw IncompatibleTypeError(coltype2str(cols_[i].type), "aggr requires numeric type");
                    }
                }
                else
                {                       // 如果不是聚合函数，那么只能为分组列 从group-key里面拆
                    int key_offset = 0; // 记录在key里面的偏移量
                    int col_len = 0;

                    // 在group_key中查找对应的列
                    bool has_found = false;
                    for (auto &group_col : group_cols_)
                    {
                        auto pos = get_col(prev_cols, group_col);
                        auto colmeta = *pos;
                        col_len = colmeta.len;
                        if (group_col.col_name == sel_col.col_name && group_col.tab_name == sel_col.tab_name)
                        {
                            memcpy(result.data + offset, key.data() + key_offset, col_len);
                            offset += col_len; // 更新输出里面的偏移量
                            has_found = true;
                            break;
                        }
                        key_offset += col_len; // 如果没有找到-更新key中偏移量
                    }
                    if (!has_found)
                    {
                        throw InternalError("The projected column is not an aggregate function and is not found in the GROUP BY clause.");
                    }
                }
            }
            aggregation_results_.push_back(result);
        }
        // Having处理

        // 这里假设having_conds_已经检查过了，把所有的offsets都设置好了
        //  为了适配condition函数，这里having_conds_的条件
        if (!having_conds_.empty())
        {
            // 先构建having左边的val
            for (auto key_idx : key2idx)
            {
                const std::string key = key_idx.first;
                int idx = key_idx.second;
                for (size_t i = 0; i < having_cols_.size(); i++)
                {
                    // 对于每个HAVING条件中的列
                    TabCol having_col = having_cols_[i];
                    // 对于每个分组键
                    if (having_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT || having_col.col_name == "*")
                    {
                        // COUNT(*) 直接取值,整数
                        Value val;
                        val.set_int(int(group_having_results[idx][i]));
                        val.init_raw(sizeof(int));
                        group_having_vals[idx][i] = val;
                    }
                    else if (having_col.aggr == ast::AGGR_TYPE_AVG)
                    {
                        Value val;
                        if (having_cols_meta_[i].type == TYPE_FLOAT || having_cols_meta_[i].type == TYPE_INT)
                        {
                            val.set_float(float(group_having_results[idx][i] / group_count[idx]));
                            val.init_raw(sizeof(float));
                        }
                        else
                        {
                            throw IncompatibleTypeError(coltype2str(having_cols_meta_[i].type), "aggr requires numeric type");
                        }
                        // 聚合函数的情况
                        group_having_vals[idx][i] = val;
                    }
                    else if (having_col.aggr != ast::NO_AGGR)
                    {
                        Value val;
                        if (having_cols_meta_[i].type == TYPE_INT)
                        {
                            val.set_int(int(group_having_results[idx][i]));
                            val.init_raw(sizeof(int));
                        }
                        else if (having_cols_meta_[i].type == TYPE_FLOAT)
                        {
                            val.set_float(float(group_having_results[idx][i]));
                            val.init_raw(sizeof(float));
                        }
                        else
                        {
                            throw IncompatibleTypeError(coltype2str(having_cols_meta_[i].type), "aggr requires numeric type");
                        }
                        // 聚合函数的情况
                        group_having_vals[idx][i] = val;
                    }
                    else if (having_col.aggr == ast::NO_AGGR)
                    {
                        // 普通列的情况，也就是分组列
                        int key_offset = 0; // 在group_key中的偏移量
                        int col_len = 0;    // 列的长度
                        bool has_found = false;
                        for (auto &group_col : group_cols_)
                        {
                            auto pos = get_col(prev_cols, group_col);
                            col_len = pos->len;
                            if (group_col.col_name == having_col.col_name && group_col.tab_name == having_col.tab_name)
                            {
                                Value val;
                                if (having_cols_meta_[i].type == TYPE_INT)
                                {
                                    val.set_int(*(int *)(key.data() + key_offset));
                                }
                                else if (having_cols_meta_[i].type == TYPE_FLOAT)
                                {
                                    val.set_float(*(float *)(key.data() + key_offset));
                                }
                                else if (having_cols_meta_[i].type == TYPE_DATE)
                                {
                                    val.set_date(std::string(key.data() + key_offset, col_len));
                                }
                                else if (having_cols_meta_[i].type == TYPE_TIMESTAMP)
                                {
                                    val.set_timestamp(std::string(key.data() + key_offset, col_len));
                                }
                                // TODO：HP：sb王ym的新数据类型
                                else
                                {
                                    throw IncompatibleTypeError(coltype2str(cols_[i].type), "aggr requires numeric type");
                                }
                                group_having_vals[idx][i] = val;
                                has_found = true;
                                break;
                            }
                            key_offset += col_len; // 更新偏移量
                        }
                        if (!has_found)
                        {
                            throw InternalError("The HAVING column is not found in the GROUP BY clause.");
                        }
                    }
                }
            }

            std::vector<RmRecord> filtered_results;
            // 遍历每个聚合结果，检查HAVING条件
            filtered_results.reserve(aggregation_results_.size());
            int i = 0;
            for (auto key_idx : key2idx)
            {
                const std::string key = key_idx.first;
                int idx = key_idx.second;

                // 检查HAVING条件
                bool satisfies_having = true;
                // 遍历每个having
                for (int j = 0; j < group_having_vals[idx].size(); j++)
                {
                    auto &having_val = group_having_vals[idx][j];
                    auto &having_conds = having_conds_[j];
                    satisfies_having = check_Having_Condition(having_conds, having_val);
                    if (!satisfies_having)
                        break;
                }

                if (satisfies_having)
                {
                    filtered_results.push_back(std::move(aggregation_results_[i]));
                }
                i++;
            }
            aggregation_results_ = std::move(filtered_results);
        }
    }
    // 对cols中每个聚合函数进行计算
    void cul_every_aggr(std::vector<TabCol> &cols, std::vector<ColMeta> &col_metas, std::unique_ptr<RmRecord> &rec, int id, std::vector<std::vector<float>> &results, std::vector<int> &group_count, std::vector<int> offsets)
    {
        for (int i = 0; i < cols.size(); i++)
        {
            auto sel_col = cols[i];
            // 获取对应列的数据
            int int_val = 0;
            float float_val = 0;
            get_col_val_aggr(rec, col_metas[i].type, int_val, float_val, col_metas[i], sel_col, offsets[i], 1);

            // 开始计算聚合结果
            // COUNT
            if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT)
            {
                results[id][i] += 1;
            }
            // AVG
            else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_AVG)
            {
                results[id][i] += int_val + float_val;
            }
            // SUM
            else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_SUM)
            {
                results[id][i] += int_val + float_val;
            }
            // MAX
            else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX)
            {

                if (group_count[id] == 0)
                {                                         // 这个key第一次计算max
                    results[id][i] = int_val + float_val; // 初始化MAX
                }
                else if (results[id][i] < int_val + float_val)
                {
                    results[id][i] = int_val + float_val;
                }
            }
            // MIN
            else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN)
            {
                if (group_count[id] == 0)
                {                                         // 这个key第一次计算min
                    results[id][i] = int_val + float_val; // 初始化MIN
                }
                else if (results[id][i] > int_val + float_val)
                {
                    results[id][i] = int_val + float_val;
                }
            }
            // NO::AGGR
            // do noting
        }
    }
    
};
