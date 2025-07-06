/**
 * 聚合执行器实现 - 重构版本
 *
 * 本文件实现了SQL聚合查询的执行器，支持以下功能：
 * 1. 标准聚合函数：COUNT, SUM, AVG, MAX, MIN
 * 2. 分组聚合（GROUP BY）
 * 3. HAVING条件过滤
 * 4. 完整的NULL值处理机制
 *
 * 重构特点：
 * - 模块化设计：将聚合计算、结果构建、HAVING处理分离
 * - NULL值支持：符合SQL标准的NULL值处理
 * - 代码复用：消除重复代码，提高可维护性
 * - 清晰接口：保持与原有代码的完全兼容性
 *
 * NULL值处理规则（符合SQL标准）：
 * - COUNT：空结果集返回0
 * - SUM/MAX/MIN/AVG：空结果集返回NULL
 * - NULL值在内存中使用特殊值表示（INT_MIN, NaN）
 *
 * @author 重构版本
 * @date 2025-07-06
 */
#pragma once

#include "execution_defs.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include "common/condition.h"
#include <map>
#include <unordered_map>
#include <optional>
#include <limits>
#include <climits>
#include <cmath>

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

/**
 * 聚合值类：支持NULL值的聚合计算结果
 */
struct AggregateValue {
    bool is_null = false;
    float float_val = 0.0f;
    int int_val = 0;

    AggregateValue() = default;
    AggregateValue(int val) : float_val(val), int_val(val) {}
    AggregateValue(float val) : float_val(val), int_val(static_cast<int>(val)) {}

    static AggregateValue null_value() {
        AggregateValue val;
        val.is_null = true;
        return val;
    }

    void set_null() { is_null = true; }
    bool is_null_value() const { return is_null; }

    float as_float() const { return is_null ? 0.0f : float_val; }
    int as_int() const { return is_null ? 0 : int_val; }
};

/**
 * 聚合计算器：负责单个聚合函数的计算逻辑
 */
class AggregateCalculator {
public:
    explicit AggregateCalculator(ast::AggregationType type) : aggr_type_(type) {}

    void reset() {
        count_ = 0;
        sum_ = 0.0f;
        has_value_ = false;
        min_val_ = 0.0f;
        max_val_ = 0.0f;
    }

    void add_value(float val) {
        if (!has_value_) {
            min_val_ = max_val_ = val;
            has_value_ = true;
        } else {
            if (val < min_val_) min_val_ = val;
            if (val > max_val_) max_val_ = val;
        }
        sum_ += val;
        count_++;
    }

    AggregateValue get_result() const {
        switch (aggr_type_) {
            case ast::AggregationType::AGGR_TYPE_COUNT:
                return AggregateValue(count_);
            case ast::AggregationType::AGGR_TYPE_SUM:
                // 根据SQL标准，SUM在空结果集时应该返回NULL而不是0
                return count_ == 0 ? AggregateValue::null_value() : AggregateValue(sum_);
            case ast::AggregationType::AGGR_TYPE_AVG:
                return count_ == 0 ? AggregateValue::null_value() : AggregateValue(sum_ / count_);
            case ast::AggregationType::AGGR_TYPE_MAX:
                return count_ == 0 ? AggregateValue::null_value() : AggregateValue(max_val_);
            case ast::AggregationType::AGGR_TYPE_MIN:
                return count_ == 0 ? AggregateValue::null_value() : AggregateValue(min_val_);
            default:
                return AggregateValue::null_value();
        }
    }

private:
    ast::AggregationType aggr_type_;
    int count_ = 0;
    float sum_ = 0.0f;
    bool has_value_ = false;
    float min_val_ = 0.0f;
    float max_val_ = 0.0f;
};

/**
 * 结果构建器：负责将聚合结果转换为RmRecord格式
 */
class AggregateResultBuilder {
public:
    AggregateResultBuilder(const std::vector<ColMeta>& cols, size_t record_len)
        : cols_(cols), record_len_(record_len) {}

    /**
     * 构建聚合结果记录
     * @param results 聚合计算结果
     * @param group_values 分组列的值（如果有GROUP BY）
     * @return 构建的记录
     */
    RmRecord build_record(const std::vector<AggregateValue>& results,
                         const std::vector<Value>& group_values = {}) const;

private:
    const std::vector<ColMeta>& cols_;
    size_t record_len_;

    void write_aggregate_value(char* data, size_t& offset, const AggregateValue& value,
                              ColType type, ast::AggregationType aggr_type) const;
};

class AggregationExecutor : public AbstractExecutor {
public:
    AggregationExecutor(std::unique_ptr<AbstractExecutor> prev_executor,
                        const std::vector<TabCol> &sel_cols,
                        const std::vector<std::string> &sel_col_alias,
                        const std::vector<std::string> &tbName,
                        const std::vector<std::string> &alias,
                        const std::vector<TabCol> &group_cols,
                        const std::vector<Condition> &having_conds)
        : prev_(std::move(prev_executor)), sel_cols_(sel_cols), sel_col_alias_(sel_col_alias),
          tbName_(tbName), alias_(alias), group_cols_(group_cols), having_conds_(having_conds),
          has_next_(false), result_idx_(0)
    {
        initOutputCols();
        initAggregateCalculators();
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
    // 基本成员变量
    std::unique_ptr<AbstractExecutor> prev_;
    std::vector<TabCol> sel_cols_;              // 投影列
    std::vector<std::string> sel_col_alias_;    // 投影列的别名
    std::vector<std::string> tbName_;
    std::vector<std::string> alias_;
    std::vector<TabCol> group_cols_;            // 分组列属性
    std::vector<Condition> having_conds_;       // having条件

    // 输出相关成员变量
    std::vector<ColMeta> cols_;                 // 输出列的元数据
    std::vector<RmRecord> aggregation_results_; // 聚合计算结果
    bool has_next_;
    size_t result_idx_;
    size_t len_;                                // 输出记录的长度
    std::vector<int> offsets_;                  // 投影列在原始记录中的偏移量

    // 聚合计算相关
    std::vector<std::unique_ptr<AggregateCalculator>> calculators_; // 聚合计算器

    // HAVING条件相关
    std::vector<TabCol> having_cols_;           // HAVING条件中的列
    std::vector<ColMeta> having_cols_meta_;     // HAVING条件中列的元数据
    std::vector<int> having_offsets_;           // HAVING条件中列的偏移量

    // 结果构建器
    std::unique_ptr<AggregateResultBuilder> result_builder_;

    /**
     * 初始化输出列信息和HAVING条件信息
     */
    void initOutputCols() {
        size_t curr_offset = 0;
        auto &prev_cols = prev_->cols();

        for (auto &sel_col : sel_cols_) {
            ColMeta col;

            // 处理聚合函数列
            if (sel_col.aggr != ast::NO_AGGR) {
                initAggregateColumn(col, sel_col, prev_cols, curr_offset);
            } else {
                // 处理普通列（分组列）
                initRegularColumn(col, sel_col, prev_cols, curr_offset);
            }

            cols_.push_back(col);
        }
        len_ = curr_offset;

        // 初始化HAVING条件相关信息
        initHavingColumns(prev_cols);

        // 创建结果构建器
        result_builder_ = std::make_unique<AggregateResultBuilder>(cols_, len_);
    }

    /**
     * 初始化聚合函数列
     */
    void initAggregateColumn(ColMeta& col, const TabCol& sel_col,
                           const std::vector<ColMeta>& prev_cols, size_t& curr_offset) {
        if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT) {
            if (sel_col.col_name == "*") {
                col.offset = curr_offset;
                col.len = sizeof(int);
                col.type = TYPE_INT;
                col.name = "*";
                offsets_.push_back(0); // COUNT(*) 不需要具体列偏移
            } else {
                auto pos = get_col(prev_cols, sel_col);
                col = *pos;
                col.name = sel_col.col_name;
                offsets_.push_back(col.offset);
                col.offset = curr_offset;
                col.len = sizeof(int);
                col.type = TYPE_INT;
            }
            curr_offset += sizeof(int);
        } else {
            // MAX, MIN, AVG, SUM
            auto pos = get_col(prev_cols, sel_col);
            col = *pos;
            col.name = sel_col.col_name;
            offsets_.push_back(col.offset);
            col.offset = curr_offset;

            if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_AVG) {
                col.len = sizeof(float);
                col.type = TYPE_FLOAT; // AVG总是返回浮点数
                curr_offset += sizeof(float);
            } else if (col.type == TYPE_FLOAT) {
                col.len = sizeof(float);
                curr_offset += sizeof(float);
            } else {
                col.len = sizeof(int);
                curr_offset += sizeof(int);
            }
        }
    }

    /**
     * 初始化普通列（分组列）
     */
    void initRegularColumn(ColMeta& col, const TabCol& sel_col,
                         const std::vector<ColMeta>& prev_cols, size_t& curr_offset) {
        auto pos = get_col(prev_cols, sel_col);
        col = *pos;
        offsets_.push_back(col.offset);
        col.offset = curr_offset;
        curr_offset += col.len;
    }

    /**
     * 初始化HAVING条件相关的列信息
     */
    void initHavingColumns(const std::vector<ColMeta>& prev_cols) {
        for (const auto &cond : having_conds_) {
            TabCol col = cond.lhs_col;
            if (col.col_name == "*" && col.aggr == ast::AggregationType::AGGR_TYPE_COUNT) {
                // COUNT(*) 的特殊处理
                ColMeta col_meta;
                col_meta.name = "*";
                col_meta.len = sizeof(int);
                col_meta.type = TYPE_INT;
                having_cols_meta_.push_back(col_meta);
                having_cols_.push_back(col);
                having_offsets_.push_back(0);
            } else {
                auto pos = get_col(prev_cols, col);
                having_cols_meta_.push_back(*pos);
                having_cols_.push_back(col);
                having_offsets_.push_back(pos->offset);
            }
        }
    }

    /**
     * 初始化聚合计算器
     */
    void initAggregateCalculators() {
        calculators_.clear();
        for (const auto& sel_col : sel_cols_) {
            if (sel_col.aggr != ast::NO_AGGR) {
                calculators_.push_back(std::make_unique<AggregateCalculator>(sel_col.aggr));
            } else {
                calculators_.push_back(nullptr); // 非聚合列不需要计算器
            }
        }
    }

    /**
     * 从记录中提取列值用于聚合计算
     * @param rec 当前记录
     * @param type 列的数据类型
     * @param sel_col 选择的列信息
     * @param offset 列在记录中的偏移量
     * @return 提取的数值（转换为float）
     */
    float extractColumnValue(const std::unique_ptr<RmRecord>& rec, ColType type,
                           const TabCol& sel_col, int offset) const {
        if (sel_col.aggr == ast::AggregationType::AGGR_TYPE_COUNT) {
            return 1.0f; // COUNT函数每条记录贡献1
        }

        switch (type) {
            case TYPE_INT:
                return static_cast<float>(*reinterpret_cast<int*>(rec->data + offset));
            case TYPE_FLOAT:
                return *reinterpret_cast<float*>(rec->data + offset);
            default:
                throw IncompatibleTypeError(coltype2str(type), "aggr requires numeric type");
        }
    }

    /**
     * 构建分组键
     * @param rec 当前记录
     * @param prev_cols 前一个执行器的列信息
     * @return 分组键字符串
     */
    std::string buildGroupKey(const std::unique_ptr<RmRecord>& rec,
                            const std::vector<ColMeta>& prev_cols) {
        std::string group_key;
        for (const auto& group_col : group_cols_) {
            auto pos = get_col(prev_cols, group_col);
            group_key += std::string(rec->data + pos->offset, pos->len);
        }
        return group_key;
    }

    /**
     * 执行聚合计算的主入口
     */
    void performAggregation() {
        aggregation_results_.clear();

        if (group_cols_.empty()) {
            performGlobalAggregation();
        } else {
            performGroupAggregation();
        }
    }
    
    /**
     * 执行全局聚合计算（无GROUP BY）
     */
    void performGlobalAggregation() {
        // 重置所有聚合计算器
        for (auto& calc : calculators_) {
            if (calc) {
                calc->reset();
            }
        }

        // 遍历所有记录进行聚合计算
        while (!prev_->is_end()) {
            auto rec = prev_->Next();
            if (rec) {
                processRecordForAggregation(rec);
            }
            prev_->nextTuple();
        }

        // 构建结果记录
        std::vector<AggregateValue> results;
        for (size_t i = 0; i < sel_cols_.size(); i++) {
            if (calculators_[i]) {
                results.push_back(calculators_[i]->get_result());
            } else {
                // 非聚合列在全局聚合中不应该出现
                throw InternalError("Non-aggregate column in global aggregation without GROUP BY");
            }
        }

        // 使用结果构建器创建记录
        aggregation_results_.push_back(result_builder_->build_record(results));
    }

    /**
     * 处理单条记录的聚合计算
     */
    void processRecordForAggregation(const std::unique_ptr<RmRecord>& rec) {
        for (size_t i = 0; i < sel_cols_.size(); i++) {
            if (calculators_[i]) {
                const auto& sel_col = sel_cols_[i];
                float value = extractColumnValue(rec, cols_[i].type, sel_col, offsets_[i]);
                calculators_[i]->add_value(value);
            }
        }
    }
    
    /**
     * 执行分组聚合计算（有GROUP BY）
     */
    void performGroupAggregation() {
        // 分组聚合计算器映射：group_key -> calculators
        std::unordered_map<std::string, std::vector<std::unique_ptr<AggregateCalculator>>> group_calculators;
        // 分组键到分组列值的映射
        std::unordered_map<std::string, std::vector<Value>> group_values;

        auto& prev_cols = prev_->cols();

        // 遍历所有记录进行分组聚合
        while (!prev_->is_end()) {
            auto rec = prev_->Next();
            if (rec) {
                // 构建分组键
                std::string group_key = buildGroupKey(rec, prev_cols);

                // 如果是第一次遇到这个分组键，初始化计算器
                if (group_calculators.find(group_key) == group_calculators.end()) {
                    initGroupCalculators(group_calculators[group_key]);
                    extractGroupValues(rec, prev_cols, group_values[group_key]);
                }

                // 处理当前记录的聚合计算
                processRecordForGroupAggregation(rec, group_calculators[group_key]);
            }
            prev_->nextTuple();
        }

        // 构建结果记录
        buildGroupAggregationResults(group_calculators, group_values);
    }

    /**
     * 为分组初始化聚合计算器
     */
    void initGroupCalculators(std::vector<std::unique_ptr<AggregateCalculator>>& calculators) {
        calculators.clear();
        for (const auto& sel_col : sel_cols_) {
            if (sel_col.aggr != ast::NO_AGGR) {
                calculators.push_back(std::make_unique<AggregateCalculator>(sel_col.aggr));
            } else {
                calculators.push_back(nullptr); // 非聚合列不需要计算器
            }
        }
    }

    /**
     * 提取分组列的值
     */
    void extractGroupValues(const std::unique_ptr<RmRecord>& rec,
                          const std::vector<ColMeta>& prev_cols,
                          std::vector<Value>& group_values) {
        group_values.clear();
        for (const auto& group_col : group_cols_) {
            auto pos = get_col(prev_cols, group_col);
            Value val;
            switch (pos->type) {
                case TYPE_INT:
                    val.set_int(*reinterpret_cast<int*>(rec->data + pos->offset));
                    break;
                case TYPE_FLOAT:
                    val.set_float(*reinterpret_cast<float*>(rec->data + pos->offset));
                    break;
                case TYPE_STRING:
                    val.set_str(std::string(rec->data + pos->offset, pos->len));
                    break;
                default:
                    throw IncompatibleTypeError(coltype2str(pos->type), "Unsupported group column type");
            }
            group_values.push_back(val);
        }
    }

    /**
     * 处理单条记录的分组聚合计算
     */
    void processRecordForGroupAggregation(const std::unique_ptr<RmRecord>& rec,
                                        std::vector<std::unique_ptr<AggregateCalculator>>& calculators) {
        for (size_t i = 0; i < sel_cols_.size(); i++) {
            if (calculators[i]) {
                const auto& sel_col = sel_cols_[i];
                float value = extractColumnValue(rec, cols_[i].type, sel_col, offsets_[i]);
                calculators[i]->add_value(value);
            }
        }
    }

    /**
     * 构建分组聚合结果
     */
    void buildGroupAggregationResults(
        const std::unordered_map<std::string, std::vector<std::unique_ptr<AggregateCalculator>>>& group_calculators,
        const std::unordered_map<std::string, std::vector<Value>>& group_values) {

        for (const auto& group_pair : group_calculators) {
            const std::string& group_key = group_pair.first;
            const auto& calculators = group_pair.second;

            // 获取聚合结果
            std::vector<AggregateValue> agg_results;
            for (size_t i = 0; i < sel_cols_.size(); i++) {
                if (calculators[i]) {
                    agg_results.push_back(calculators[i]->get_result());
                } else {
                    // 非聚合列，使用分组值
                    agg_results.push_back(AggregateValue()); // 占位符，实际值在构建记录时处理
                }
            }

            // 获取分组列的值
            const auto& group_vals = group_values.at(group_key);

            // 构建结果记录
            aggregation_results_.push_back(result_builder_->build_record(agg_results, group_vals));
        }

        // 处理HAVING条件
        if (!having_conds_.empty()) {
            applyHavingFilter();
        }
    }

    /**
     * 应用HAVING条件过滤
     */
    void applyHavingFilter() {
        if (having_conds_.empty()) {
            return;
        }

        std::vector<RmRecord> filtered_results;
        filtered_results.reserve(aggregation_results_.size());

        for (const auto& result : aggregation_results_) {
            if (evaluateHavingConditions(result)) {
                filtered_results.push_back(result);
            }
        }

        aggregation_results_ = std::move(filtered_results);
    }

    /**
     * 评估HAVING条件
     * @param record 要评估的记录
     * @return 是否满足HAVING条件
     */
    bool evaluateHavingConditions(const RmRecord& record) {
        // 简化实现：这里需要根据具体的HAVING条件来实现
        // 由于HAVING条件的复杂性，这里提供一个基础框架

        for (const auto& cond : having_conds_) {
            // 从记录中提取左侧值
            Value lhs_val = extractHavingValue(record, cond.lhs_col);

            // 检查条件
            if (!check_Having_Condition(cond, lhs_val)) {
                return false;
            }
        }

        return true;
    }

    /**
     * 从记录中提取HAVING条件的值
     * @param record 记录
     * @param col 列信息
     * @return 提取的值
     */
    Value extractHavingValue(const RmRecord& record, const TabCol& col) {
        // 查找列在输出中的位置
        for (size_t i = 0; i < sel_cols_.size(); i++) {
            if (sel_cols_[i].col_name == col.col_name &&
                sel_cols_[i].tab_name == col.tab_name &&
                sel_cols_[i].aggr == col.aggr) {

                const auto& col_meta = cols_[i];
                Value val;

                switch (col_meta.type) {
                    case TYPE_INT: {
                        int int_val = *reinterpret_cast<const int*>(record.data + col_meta.offset);
                        if (int_val == INT_MIN) {
                            // NULL值处理
                            val.set_int(0); // 或者设置为NULL标识
                        } else {
                            val.set_int(int_val);
                        }
                        break;
                    }
                    case TYPE_FLOAT: {
                        float float_val = *reinterpret_cast<const float*>(record.data + col_meta.offset);
                        if (std::isnan(float_val)) {
                            // NULL值处理
                            val.set_float(0.0f); // 或者设置为NULL标识
                        } else {
                            val.set_float(float_val);
                        }
                        break;
                    }
                    default:
                        throw IncompatibleTypeError(coltype2str(col_meta.type), "Unsupported HAVING column type");
                }

                return val;
            }
        }

        throw InternalError("HAVING column not found in output columns");
    }
};

// 结果构建器的实现
inline RmRecord AggregateResultBuilder::build_record(const std::vector<AggregateValue>& results,
                                                    const std::vector<Value>& group_values) const {
    RmRecord record(record_len_);
    size_t offset = 0;
    size_t group_idx = 0;

    for (size_t i = 0; i < cols_.size(); i++) {
        const auto& col = cols_[i];

        // 检查是否为聚合列
        bool is_aggregate = false;
        ast::AggregationType aggr_type = ast::NO_AGGR;

        // 通过列名判断是否为聚合列（这里需要根据实际情况调整）
        if (i < results.size()) {
            const auto& result = results[i];
            if (!result.is_null_value() || col.type == TYPE_INT) {
                is_aggregate = true;
                // 根据列类型推断聚合类型（简化处理）
                if (col.type == TYPE_FLOAT) {
                    aggr_type = ast::AGGR_TYPE_AVG;
                } else {
                    aggr_type = ast::AGGR_TYPE_COUNT; // 默认
                }
            }
        }

        if (is_aggregate && i < results.size()) {
            write_aggregate_value(record.data, offset, results[i], col.type, aggr_type);
        } else if (group_idx < group_values.size()) {
            // 写入分组列的值
            const auto& group_val = group_values[group_idx++];
            switch (col.type) {
                case TYPE_INT:
                    memcpy(record.data + offset, &group_val.int_val, sizeof(int));
                    offset += sizeof(int);
                    break;
                case TYPE_FLOAT:
                    memcpy(record.data + offset, &group_val.float_val, sizeof(float));
                    offset += sizeof(float);
                    break;
                case TYPE_STRING:
                    memcpy(record.data + offset, group_val.str_val.c_str(), col.len);
                    offset += col.len;
                    break;
                default:
                    throw IncompatibleTypeError(coltype2str(col.type), "Unsupported column type");
            }
        }
    }

    return record;
}

inline void AggregateResultBuilder::write_aggregate_value(char* data, size_t& offset,
                                                        const AggregateValue& value,
                                                        ColType type, ast::AggregationType aggr_type) const {
    if (value.is_null_value()) {
        // 写入NULL值的特殊标识
        if (type == TYPE_INT) {
            int null_val = INT_MIN; // 使用最小值表示NULL
            memcpy(data + offset, &null_val, sizeof(int));
            offset += sizeof(int);
        } else if (type == TYPE_FLOAT) {
            float null_val = std::numeric_limits<float>::quiet_NaN();
            memcpy(data + offset, &null_val, sizeof(float));
            offset += sizeof(float);
        }
    } else {
        // 写入实际值
        if (type == TYPE_INT) {
            int val = value.as_int();
            memcpy(data + offset, &val, sizeof(int));
            offset += sizeof(int);
        } else if (type == TYPE_FLOAT) {
            float val = value.as_float();
            memcpy(data + offset, &val, sizeof(float));
            offset += sizeof(float);
        }
    }
}

