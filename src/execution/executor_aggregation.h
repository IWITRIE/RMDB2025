/**
 * HQZ: 在此添加聚合函数的实现
 */
#pragma once

#include "execution_defs.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include "common/condition.h"
#include <map>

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
        performAggregation();//一下子计算全部结果
        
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
    std::vector<ColMeta> cols_; //记录打印信息，这里记录的不是原始列
    // std::vector<size_t> sel_idxs_; // 选择的列在原始列中的索引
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
            /**
             * 用一个col记录信息，需要记录：
             * tpye：这一列在记录中的类型
             * 
             */
            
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
     * HP:获取某一列的数据，来计算聚合结果，结果输出两个值，如果为整数，那么浮点数输出为0
     * @param rec: 当前记录
     * @param type: 列的数据类型
     * @param val_int: 输出整数值
     * @param val_float: 输出浮点数值
     * @param col: 列的元数据（没用到）
     * @param sel_col: 选择的列信息
     * @param offset: 列在记录中的偏移量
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
            throw IncompatibleTypeError(coltype2str(col.type), "aggr requires numeric type");
        }
        return;
    }
    
    //计算聚合函数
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
        //TODO:HP:这里不能直接TabCol
        std::vector<float> agg_results;
        int avg_count = 0; // 用于计算AVG的计数器
        
        // 初始化聚合结果
        agg_results.resize(sel_cols_.size(), 0.0f); // 初始化为0
        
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
                    if (avg_count == 0)
                    {
                        if(sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX) {
                            agg_results[i] = int_val + float_val; // 初始化MAX
                        }
                        else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN)
                        {
                            agg_results[i] = int_val + float_val; // 初始化MIN
                        }
                    }

                    //COUNT
                    if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT) {
                        agg_results[i]+=1;
                    }
                    //AVG
                    else if(sel_col.aggr == ast::AggregationType::AGGR_TYPE_AVG){
                        //获取数据中具体某个列的数据
                        //其中有一个会是0，根据数据类型决定的
                        agg_results[i]+=int_val + float_val;
                        
                    }
                    //SUM
                    else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_SUM)
                    {
                        agg_results[i] += int_val + float_val;
                    }
                    //MAX
                    else if(sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX){
                        if(agg_results[i] < int_val + float_val) {
                            agg_results[i] = int_val + float_val;
                        }
                    }
                    //MIN
                    else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN)
                    {
                        if(agg_results[i] > int_val + float_val) {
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

        for (int i=0;i<sel_cols_.size();i++)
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
                avg_val /= avg_count; // 计算平均值
                memcpy(result.data + offset, &avg_val, sizeof(float));
                offset += sizeof(float);
            }
            else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX || sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN || sel_col.aggr == ast::AggregationType::AGGR_TYPE_SUM)
            {
            
                if (cols_[i].type == TYPE_INT){
                    int val = int(agg_results[i]);
                    memcpy(result.data + offset, &val, sizeof(int));
                    offset += sizeof(int);
                }
                else if(cols_[i].type == TYPE_FLOAT){
                    float val = float(agg_results[i]);
                    memcpy(result.data + offset, &val, sizeof(float));
                    offset += sizeof(float);
                }
                else{
        
                    throw IncompatibleTypeError(coltype2str(cols_[i].type), "aggr requires numeric type");
                }
            }
            else//如果不是聚合函数,报错，当有聚合函数的时候，一定全部都是聚合函数
            {
                throw InternalError("An aggregate function and a projected column appear together without a GROUP BY clause.");
            }
        }
        //没有分组的时候，只有一个结果记录
        aggregation_results_.push_back(result);
    }
    
                // 对每个聚合函数进行计算
    void performGroupAggregation() {
        std::unordered_map<std::string, std::vector<float>> group_agg_results;
        std::unordered_map<std::string, int> group_count; // 用于COUNT聚合函数,其实主要还是用来avg计算平均数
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

                // 如果是第一次遇到这个分组键，初始化结果
                // MAX和MIN的初始化在扫描的时候初始化
                if (group_agg_results.find(group_key) == group_agg_results.end())
                {
                    group_agg_results[group_key].resize(sel_cols_.size(), 0.0f); // 初始化为0
                    group_count[group_key] = 0; // 初始化计数器
                }

                // 对每个聚合函数进行计算
                for (int i = 0; i < sel_cols_.size(); i++)
                {
                    auto sel_col = sel_cols_[i];
                    //获取对应列的数据
                    int int_val = 0;
                    float float_val = 0;
                    get_col_val_aggr(rec, cols_[i].type, int_val, float_val, cols_[i], sel_col, offsets[i]);

                    // 开始计算聚合结果
                    //COUNT
                    if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT) {
                        group_agg_results[group_key][i] += 1;
                    }
                    //AVG
                    else if(sel_col.aggr == ast::AggregationType::AGGR_TYPE_AVG){
                        group_agg_results[group_key][i] += int_val + float_val;
                    }
                    //SUM
                    else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_SUM)
                    {
                        group_agg_results[group_key][i] += int_val + float_val;
                    }
                    //MAX
                    else if(sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX){
                        
                        if(group_count[group_key] == 0) {//这个key第一次计算max
                            group_agg_results[group_key][i] = int_val + float_val; // 初始化MAX
                        }
                        else if(group_agg_results[group_key][i] < int_val + float_val) {
                            group_agg_results[group_key][i] = int_val + float_val;
                        }
                    }
                    //MIN
                    else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN)
                    {
                        if (group_count[group_key] == 0)
                        {                                                                // 这个key第一次计算min
                            group_agg_results[group_key][i] = int_val + float_val;       // 初始化MIN
                        }
                        else if(group_agg_results[group_key][i] > int_val + float_val)
                        {
                            group_agg_results[group_key][i] = int_val + float_val;
                        }
                    }
                    
                }
                //增加计数成果
                group_count[group_key]++;
            }
            prev_->nextTuple();
        }
        
        // 为每个分组创建结果记录
        for (auto &group_pair : group_agg_results) {
            RmRecord result(len_);
            size_t offset = 0;
            
            for (size_t i = 0; i < sel_cols_.size(); i++) {
                auto sel_col = sel_cols_[i];
                if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT)
                {
                    int count_val = group_pair.second[i];
                    memcpy(result.data + offset, &count_val, sizeof(int));
                    offset += sizeof(int);
                }
                else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_AVG)
                {
                    float avg_val = group_pair.second[i];
                    avg_val /= group_count[group_pair.first]; // 计算平均值
                    memcpy(result.data + offset, &avg_val, sizeof(float));
                    offset += sizeof(float);
                }
                else if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_MAX || sel_col.aggr == ast::AggregationType::AGGR_TYPE_MIN || sel_col.aggr == ast::AggregationType::AGGR_TYPE_SUM)
                {
                    if (cols_[i].type == TYPE_INT) {
                        int val = int(group_pair.second[i]);
                        memcpy(result.data + offset, &val, sizeof(int));
                        offset += sizeof(int);
                    } else if (cols_[i].type == TYPE_FLOAT) {
                        float val = float(group_pair.second[i]);
                        memcpy(result.data + offset, &val, sizeof(float));
                        offset += sizeof(float);
                    } else {
                        throw IncompatibleTypeError(coltype2str(cols_[i].type), "aggr requires numeric type");
                    }
                }
                else{//如果不是聚合函数，那么只能为分组列
                    // 从group-key里面拆
                    int key_offset = 0;//记录在key里面的偏移量
                    int col_len = 0;
                    
                    bool has_found = false;
                    for(auto &group_col : group_cols_) {
                        auto pos = get_col(prev_cols, group_col);
                        auto colmeta = *pos;
                        col_len = colmeta.len;
                        if (group_col.col_name == sel_col.col_name && group_col.tab_name == sel_col.tab_name) {
                            memcpy(result.data + offset, group_pair.first.data() + key_offset, col_len);
                            offset += col_len;//更新输出里面的偏移量
                            has_found = true;
                            break;
                        }
                        key_offset+= col_len; // 如果没有找到-更新key中偏移量
                    }
                    if (!has_found) {
                        throw InternalError("The projected column is not an aggregate function and is not found in the GROUP BY clause.");
                    }
                }
            }
            
            aggregation_results_.push_back(result);
        }
        //Having处理
        // //这里假设having_conds_已经检查过了，把所有的offsets都设置好了
        // if (!having_conds_.empty()) {
        //     std::vector<RmRecord> filtered_results;
        //     //遍历每个聚合结果，检查HAVING条件
        //     filtered_results.reserve(aggregation_results_.size());
        //     for (auto &result : aggregation_results_) {
        //         //检查条件
        //         std::unique_ptr<RmRecord> rec_ptr = std::make_unique<RmRecord>(result);
        //         if (check_Having_Conditions(having_conds, rec_ptr))
        //         {
        //             filtered_results.push_back(result);
        //         }
        //     }
        //     aggregation_results_ = std::move(filtered_results);
        // }
    }
    
   

    
};

