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
#include <algorithm>
#include <vector>
#include <memory>
#include <cmath>
#include <climits>
#include <string>

class SortExecutor : public AbstractExecutor {
   private:
    std::unique_ptr<AbstractExecutor> prev_;                // 子执行器
    std::vector<ColMeta> cols_;                             // 输出列元数据（与子执行器相同）
    std::vector<TabCol> sort_cols_;                         // 排序列信息
    std::vector<ast::OrderByDir> order_dirs_;               // 排序方向
    std::vector<ColMeta> sort_col_metas_;                   // 排序列的元数据
    std::vector<size_t> sort_col_indices_;                  // 排序列在输出列中的索引

    // 排序后的记录缓存
    std::vector<std::unique_ptr<RmRecord>> sorted_records_; // 排序后的所有记录
    size_t current_index_;                                  // 当前返回记录的索引
    size_t tuple_len_;                                      // 记录长度
    bool is_end_;                                           // 是否已结束

   public:
    /**
     * @brief 构造函数
     * @param prev 子执行器
     * @param sort_cols 排序列信息
     * @param order_dirs 排序方向
     */
    SortExecutor(std::unique_ptr<AbstractExecutor> prev, std::vector<TabCol> sort_cols, std::vector<ast::OrderByDir> order_dirs) {
        // 参数验证
        if (!prev) {
            throw InternalError("SortExecutor: prev executor cannot be null");
        }
        if (sort_cols.empty()) {
            throw InternalError("SortExecutor: sort columns cannot be empty");
        }
        if (sort_cols.size() != order_dirs.size()) {
            throw InternalError("SortExecutor: sort columns and order directions size mismatch");
        }

        prev_ = std::move(prev);
        sort_cols_ = std::move(sort_cols);
        order_dirs_ = std::move(order_dirs);

        // 初始化状态
        current_index_ = 0;
        is_end_ = false;

        // 复制子执行器的列元数据
        cols_ = prev_->cols();
        tuple_len_ = prev_->tupleLen();

        // 验证元组长度
        if (tuple_len_ == 0) {
            throw InternalError("SortExecutor: invalid tuple length from child executor");
        }

        // 初始化排序列元数据和索引
        initSortColumnMetadata();
    }

    Rid &rid() override { return _abstract_rid; }

    const std::vector<ColMeta> &cols() const override { return cols_; }

    size_t tupleLen() const override { return tuple_len_; }

    std::string getType() override { return "SortExecutor"; }

private:
    /**
     * @brief 初始化排序列元数据和索引
     */
    void initSortColumnMetadata() {
        sort_col_metas_.clear();
        sort_col_indices_.clear();

        const auto& all_cols = prev_->cols();
        if (all_cols.empty()) {
            throw InternalError("SortExecutor: no columns available from child executor");
        }

        for (size_t i = 0; i < sort_cols_.size(); i++) {
            const auto& sort_col = sort_cols_[i];

            try {
                // 查找排序列在输出列中的位置
                auto pos = get_col(all_cols, sort_col);

                // 验证列类型是否支持排序
                if (pos->type != TYPE_INT && pos->type != TYPE_FLOAT &&
                    pos->type != TYPE_STRING && pos->type != TYPE_DATE &&
                    pos->type != TYPE_TIME && pos->type != TYPE_TIMESTAMP) {
                    throw InternalError("SortExecutor: unsupported column type for sorting: " +
                                      coltype2str(pos->type));
                }

                sort_col_metas_.push_back(*pos);
                sort_col_indices_.push_back(pos - all_cols.begin());
            } catch (const ColumnNotFoundError& e) {
                throw InternalError("SortExecutor: sort column not found: " +
                                  sort_col.tab_name + "." + sort_col.col_name);
            }
        }
    }

    /**
     * @brief 比较两个值
     */
    int compareValues(const char* val_a, const char* val_b, const ColMeta& col_meta, bool is_desc) {
        int result = 0;

        switch (col_meta.type) {
            case TYPE_INT: {
                int a = *(int*)val_a;
                int b = *(int*)val_b;
                // 处理NULL值（使用INT_MIN表示NULL）
                if (a == INT_MIN && b == INT_MIN) result = 0;
                else if (a == INT_MIN) result = -1;  // NULL排在前面
                else if (b == INT_MIN) result = 1;
                else if (a < b) result = -1;
                else if (a > b) result = 1;
                else result = 0;
                break;
            }
            case TYPE_FLOAT: {
                float a = *(float*)val_a;
                float b = *(float*)val_b;
                // 处理NULL值（使用NaN表示NULL）
                bool a_is_null = std::isnan(a);
                bool b_is_null = std::isnan(b);
                if (a_is_null && b_is_null) result = 0;
                else if (a_is_null) result = -1;  // NULL排在前面
                else if (b_is_null) result = 1;
                else if (a < b) result = -1;
                else if (a > b) result = 1;
                else result = 0;
                break;
            }
            case TYPE_STRING: {
                std::string a(val_a, col_meta.len);
                std::string b(val_b, col_meta.len);
                // 移除尾部的空字符
                size_t null_pos_a = a.find('\0');
                if (null_pos_a != std::string::npos) {
                    a.erase(null_pos_a);
                }
                size_t null_pos_b = b.find('\0');
                if (null_pos_b != std::string::npos) {
                    b.erase(null_pos_b);
                }
                result = a.compare(b);
                if (result < 0) result = -1;
                else if (result > 0) result = 1;
                break;
            }
            case TYPE_DATE:
            case TYPE_TIME:
            case TYPE_TIMESTAMP: {
                // 对于日期时间类型，按字符串比较
                std::string a(val_a, col_meta.len);
                std::string b(val_b, col_meta.len);
                size_t null_pos_a = a.find('\0');
                if (null_pos_a != std::string::npos) {
                    a.erase(null_pos_a);
                }
                size_t null_pos_b = b.find('\0');
                if (null_pos_b != std::string::npos) {
                    b.erase(null_pos_b);
                }
                result = a.compare(b);
                if (result < 0) result = -1;
                else if (result > 0) result = 1;
                break;
            }
            default:
                throw InternalError("Unsupported column type for sorting: " + coltype2str(col_meta.type));
        }

        // 如果是降序，反转结果
        return is_desc ? -result : result;
    }

    /**
     * @brief 记录比较器，支持多列排序
     */
    bool compareRecords(const std::unique_ptr<RmRecord>& a, const std::unique_ptr<RmRecord>& b) {
        for (size_t i = 0; i < sort_col_metas_.size(); i++) {
            const auto& col_meta = sort_col_metas_[i];
            //默认defult就是ASC
            bool is_desc = (order_dirs_[i] == ast::OrderBy_DESC);

            const char* val_a = a->data + col_meta.offset;
            const char* val_b = b->data + col_meta.offset;

            int cmp_result = compareValues(val_a, val_b, col_meta, is_desc);

            if (cmp_result != 0) {
                return cmp_result < 0;
            }
            // 如果当前列相等，继续比较下一列
        }
        return false; // 所有列都相等
    }

public:
    /**
     * @brief 开始元组迭代，读取所有记录并排序
     */
    void beginTuple() override {
        try {
            // 清空之前的结果
            sorted_records_.clear();
            current_index_ = 0;
            is_end_ = false;

            // 开始子执行器
            prev_->beginTuple();

            // 读取所有记录
            size_t record_count = 0;
            const size_t MAX_RECORDS = 1000000; // 防止内存溢出

            while (!prev_->is_end()) {
                if (record_count >= MAX_RECORDS) {
                    throw InternalError("SortExecutor: too many records to sort in memory");
                }

                auto record = prev_->Next();
                if (record != nullptr) {
                    // 验证记录长度
                    if (record->size != tuple_len_) {
                        throw InternalError("SortExecutor: record size mismatch");
                    }
                    sorted_records_.push_back(std::move(record));
                    record_count++;
                }
                prev_->nextTuple();
            }

            // 如果没有记录，设置结束标志
            if (sorted_records_.empty()) {
                is_end_ = true;
                return;
            }

            // 使用自定义比较器排序
            std::sort(sorted_records_.begin(), sorted_records_.end(),
                      [this](const std::unique_ptr<RmRecord>& a, const std::unique_ptr<RmRecord>& b) {
                          return compareRecords(a, b);
                      });
        } catch (const std::exception& e) {
            // 清理资源并重新抛出异常
            sorted_records_.clear();
            is_end_ = true;
            throw;
        }
    }

    /**
     * @brief 移动到下一个元组
     */
    void nextTuple() override {
        if (!is_end_) {
            current_index_++;
            if (current_index_ >= sorted_records_.size()) {
                is_end_ = true;
            }
        }
    }

    /**
     * @brief 获取当前记录
     */
    std::unique_ptr<RmRecord> Next() override {
        if (is_end_ || current_index_ >= sorted_records_.size()) {
            return nullptr;
        }

        // 创建记录的副本
        auto& current_record = sorted_records_[current_index_];
        auto result = std::make_unique<RmRecord>(tuple_len_);
        memcpy(result->data, current_record->data, tuple_len_);

        return result;
    }

    /**
     * @brief 检查是否已结束
     */
    bool is_end() const override {
        return is_end_;
    }
};