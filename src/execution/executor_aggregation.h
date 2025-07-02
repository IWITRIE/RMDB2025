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
    std::vector<TabCol> sel_cols_;//投影列
    std::vector<std::string> sel_col_alias_;//表的别名
    std::vector<std::string> tbName_;
    std::vector<std::string> alias_;
    std::vector<TabCol> group_cols_;// 分组列属性
    std::vector<Condition> having_conds_;//having条件
    
    // 聚合相关成员变量
    std::vector<ColMeta> cols_;
    std::vector<RmRecord> aggregation_results_;
    std::vector<int> avg_num_;//记录每组的平均值
    bool has_next_;
    size_t result_idx_;
    size_t len_; // 输出一行的长度
    std::vector<int> offsets; // 投影列在结果中的索引

    // 初始化输出列信息
    void initOutputCols() {
        size_t curr_offset = 0;
        auto &prev_cols = prev_->cols();//这个是所有的cols
        
        for (auto &sel_col : sel_cols_) {
            ColMeta col;
            // 检查是否为聚合函数
            if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT) {
                if(sel_col.col_name == "*"){
                    col.offset = curr_offset; // 在结果列的
                    curr_offset += sizeof(int); // COUNT(*) 返回整数
                    col.len = sizeof(int);
                    col.type = TYPE_INT; // COUNT(*) 返回整数
                    offsets.push_back(0); // 保存当前列再原始列中的的偏移量,count*直接取0
                }
                else{
                    auto pos = get_col(prev_cols, sel_col);
                    col = *pos; // 获取原始列信息

                    col.name = sel_col.col_name;

                    offsets.push_back(col.offset); // 保存当前列再原始列中的的偏移量
                    col.offset = curr_offset;      // 在结果列的
                    col.len = sizeof(int);
                    col.type = TYPE_INT; // COUNT(*) 返回整数
                    curr_offset += col.len;
                }
            }
            else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX || sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN || sel_col.aggr == ast::AggregationType::AGGR_TYPE_AVG || sel_col.aggr == ast::AggregationType::AGGR_TYPE_SUM){
                auto pos = get_col(prev_cols, sel_col);
                col = *pos; // 获取原始列信息
                
                col.name = sel_col.col_name;//别名
                
                offsets.push_back(col.offset); // 保存当前列再原始列中的的偏移量
                col.offset = curr_offset;//在结果列的
                if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_AVG) {
                    col.len = sizeof(float);
                    col.type = TYPE_FLOAT; // AVG总是返回浮点数
                }else if(col.type == TYPE_FLOAT) {
                    col.len = sizeof(float); // AVG 返回浮点数
                } else {
                    col.len = sizeof(int); // MAX, MIN, SUM 返回整数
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
    }

    /**
     * HP:获取某一列的数据，来计算聚合结果
     */
    void get_col_val_aggr(std::unique_ptr<RmRecord> &rec, ColType type, int &val_int, float &val_float, ColMeta col, TabCol sel_col, int offset)
    {
        if(sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT) {
            // COUNT函数直接返回1
            val_int = 1;
            val_float = 0.0f;
            return;
        }
        val_float = 0;
        val_int = 0;
        // 获取数据中具体某个列的数据
        if (type == TYPE_INT)
        {
            size_t col_offset = offset;
            val_int = *reinterpret_cast<int *>(rec->data + col_offset);
        }
        else if (type == TYPE_FLOAT)
        {
            size_t col_offset = offset;
            val_float = *reinterpret_cast<float *>(rec->data + col_offset);
        }
        else // 聚合函数不能有字符串
        {
            throw IncompatibleTypeError(coltype2str(col.type), "聚合函数 requires numeric type");
        }
        return;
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
        //所有聚合函数的结果都是整数或者浮点数
        //最后输出的时候转换整数即可
        std::map<TabCol, float> agg_results;
        int avg_count = 0; // 用于计算AVG的计数器
        
        // 遍历所有记录进行聚合计算
        // 这里假设前面已经检查合法性（在分析部分做了
        while (!prev_->is_end()) {
            auto rec = prev_->Next();
            if (rec) {
                // 对每个聚合函数进行计算
                for (int i=0;i<sel_cols_.size();i++) {
                    auto sel_col = sel_cols_[i];
                    
                    //获取对应列的数据
                    int int_val = 0;
                    float float_val = 0;
                    get_col_val_aggr(rec, cols_[i].type, int_val, float_val, cols_[i], sel_col,offsets[i]);

                    // 如果是第一次遇到这个聚合列，初始化为0
                    if (agg_results.find(sel_col) == agg_results.end())
                    {
                        agg_results[sel_col] = 0.0f;
                        if(sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX) {
                            agg_results[sel_col] = int_val + float_val; // 初始化MAX
                        }
                        else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN)
                        {
                            agg_results[sel_col] = int_val + float_val; // 初始化MIN
                        }
                    }

                    //COUNT
                    if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT) {
                        agg_results[sel_col]+=1;
                    }
                    //AVG
                    else if(sel_col.aggr == ast::AggregationType::AGGR_TYPE_AVG){
                        //获取数据中具体某个列的数据
                        //其中有一个会是0，根据数据类型决定的
                        agg_results[sel_col]+=int_val + float_val;
                        avg_count++;
                    }
                    //SUM
                    else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_SUM)
                    {
                        agg_results[sel_col] += int_val + float_val;
                    }
                    //MAX
                    else if(sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX){
                        if(agg_results[sel_col] < int_val + float_val) {
                            agg_results[sel_col] = int_val + float_val;
                        }
                    }
                    //MIN
                    else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN)
                    {
                        if(agg_results[sel_col] > int_val + float_val) {
                            agg_results[sel_col] = int_val + float_val;
                        }
                    }
                }
            }
            prev_->nextTuple();
        }
        
        // 创建结果记录
        RmRecord result(len_);
        size_t offset = 0;

        for (int i=0;i<sel_cols_.size();i++)
        {
            auto sel_col = sel_cols_[i];
            if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT)
            {
                int count_val = int(agg_results[sel_col]);
                memcpy(result.data + offset, &count_val, sizeof(int));
                offset += sizeof(int);
            }
            else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_AVG)
            {
                float avg_val = float(agg_results[sel_col]);
                avg_val /= avg_count; // 计算平均值
                memcpy(result.data + offset, &avg_val, sizeof(float));
                offset += sizeof(float);
            }
            else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX || sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN || sel_col.aggr == ast::AggregationType::AGGR_TYPE_SUM)
            {
                if (cols_[i].type == TYPE_INT){
                    int val = int(agg_results[sel_col]);
                    memcpy(result.data + offset, &val, sizeof(int));
                    offset += sizeof(int);
                }
                else if(cols_[i].type == TYPE_FLOAT){
                    float val = float(agg_results[sel_col]);
                    memcpy(result.data + offset, &val, sizeof(float));
                    offset += sizeof(float);
                }
                else{
                    throw IncompatibleTypeError(coltype2str(cols_[i].type), "聚合函数 requires numeric type");
                }
            }
            else//如果不是聚合函数,报错，当有聚合函数的时候，一定全部都是聚合函数
            {
                throw InternalError("没有groupby的情况下同时出现了聚合函数和投影列");
            }
        }
        //没有分组的时候，只有一个结果记录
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

