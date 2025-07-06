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
 * HP小帅
 * 增加：
 * ColMeta：：to_value函数用于将记录指针转换为对应的值
 */

#pragma once

#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <unordered_map>
#include <cmath>
#include <climits>
#include "common/common.h"
#include "errors.h"
#include "sm_defs.h"
#include "parser/ast.h"
// #include "parser/ast.h"

/* 字段元数据 */
struct ColMeta
{
    std::string tab_name; // 字段所属表名称
    std::string name;     // 字段名称
    ColType type;         // 字段类型
    int len;              // 字段长度
    int offset;           // 字段位于记录中的偏移量
    bool index;           /** unused */

    friend std::ostream &operator<<(std::ostream &os, const ColMeta &col)
    {
        // ColMeta中有各个基本类型的变量，然后调用重载的这些变量的操作符<<（具体实现逻辑在defs.h）
        return os << col.tab_name << ' ' << col.name << ' ' << col.type << ' ' << col.len << ' ' << col.offset << ' '
                  << col.index;
    }

    friend std::istream &operator>>(std::istream &is, ColMeta &col)
    {
        return is >> col.tab_name >> col.name >> col.type >> col.len >> col.offset >> col.index;
    }

    // 根据记录指针返回对应位置的值
    Value to_value(const std::shared_ptr<RmRecord> &rec) const
    {
        Value val;
        val.raw = rec;
        if (type == TYPE_INT)
        {
            int int_val = *(int *)(rec->data + offset);
            if (int_val == INT_MIN) {
                val.set_null(TYPE_INT);
            } else {
                val.set_int(int_val);
            }
        }
        else if (type == TYPE_FLOAT)
        {
            float float_val = *(float *)(rec->data + offset);
            if (std::isnan(float_val)) {
                val.set_null(TYPE_FLOAT);
            } else {
                val.set_float(float_val);
            }
        }
        else if (type == TYPE_STRING)
        {
            std::string str = std::string((char *)(rec->data + offset), len);
            // 考虑无tailing-zero的情况,这里要去掉后面的/0
            str.resize(std::min(str.find('\0'), (size_t)len));
            val.set_str(str);
        }
        else if (type == TYPE_TIMESTAMP)
        {
            std::string str = std::string((char *)(rec->data + offset), len);
            // 考虑无tailing-zero的情况,这里要去掉后面的/0
            str.resize(std::min(str.find('\0'), (size_t)len));
            val.set_timestamp(str);
        }
        else if (type == TYPE_DATE)
        {
            std::string str = std::string((char *)(rec->data + offset), len);
            // 考虑无tailing-zero的情况,这里要去掉后面的/0
            str.resize(std::min(str.find('\0'), (size_t)len));
            val.set_date(str);
        }
        else if (type == TYPE_TIME)
        {
            std::string str = std::string((char *)(rec->data + offset), len);
            // 考虑无tailing-zero的情况,这里要去掉后面的/0
            str.resize(std::min(str.find('\0'), (size_t)len));
            val.set_time(str);
        }
        else if (type == TYPE_YEAR)
        {
            std::string str = std::string((char *)(rec->data + offset), len);
            // 考虑无tailing-zero的情况,这里要去掉后面的/0
            str.resize(std::min(str.find('\0'), (size_t)len));
            val.set_year(str);
        }
        else
        {
            throw IncompatibleTypeError(coltype2str(type), "have no this time type");
        }
        return val;
    }
    /**
     * HQZ:实现重载运算
     */
    bool operator<(const ColMeta &other) const
    {
        if (tab_name != other.tab_name)
            return tab_name < other.tab_name;
        if (name != other.name)
            return name < other.name;
        if (type != other.type)
            return type < other.type;
        if (len != other.len)
            return len < other.len;
        if (offset != other.offset)
            return offset < other.offset;
        if (index != other.index)
            return index < other.index;
        return false;
    }
};

/* 索引元数据 */
struct IndexMeta
{
    std::string tab_name;      // 索引所属表名称
    int col_tot_len;           // 索引字段长度总和
    int col_num;               // 索引字段数量
    std::vector<ColMeta> cols; // 索引包含的字段

    friend std::ostream &operator<<(std::ostream &os, const IndexMeta &index)
    {
        os << index.tab_name << " " << index.col_tot_len << " " << index.col_num;
        for (auto &col : index.cols)
        {
            os << "\n"
               << col;
        }
        return os;
    }

    friend std::istream &operator>>(std::istream &is, IndexMeta &index)
    {
        is >> index.tab_name >> index.col_tot_len >> index.col_num;
        for (int i = 0; i < index.col_num; ++i)
        {
            ColMeta col;
            is >> col;
            index.cols.push_back(col);
        }
        return is;
    }
    /**
     * HQZ: 实现比较运算
     */
    bool operator<(const IndexMeta &other) const
    {
        if (tab_name != other.tab_name)
            return tab_name < other.tab_name;
        if (col_num != other.col_num)
            return col_num < other.col_num;
        if (col_tot_len != other.col_tot_len)
            return col_tot_len < other.col_tot_len;
        // 比较每个字段
        for (size_t i = 0; i < std::min(cols.size(), other.cols.size()); ++i)
        {
            // 这里假设 ColMeta 已经实现了 operator<
            if (cols[i] < other.cols[i])
                return true;
            if (other.cols[i] < cols[i])
                return false;
        }
        return cols.size() < other.cols.size();
    }
};

/* 表元数据 */
struct TabMeta
{
    std::string name;               // 表名称
    std::vector<ColMeta> cols;      // 表包含的字段
    std::vector<IndexMeta> indexes; // 表上建立的索引

    TabMeta() {}

    TabMeta(const TabMeta &other)
    {
        name = other.name;
        for (auto col : other.cols)
            cols.push_back(col);
    }

    /* 判断当前表中是否存在名为col_name的字段 */
    bool is_col(const std::string &col_name) const
    {
        auto pos = std::find_if(cols.begin(), cols.end(), [&](const ColMeta &col)
                                { return col.name == col_name; });
        return pos != cols.end();
    }

    /* 判断当前表上是否建有指定索引，索引包含的字段为col_names */
    /* 判断col_names是不是当前表上的索引，索引包含的字段为col_names，顺序匹配注意！ */
    bool is_index(std::vector<std::string> &col_names) const
    {
        /**
         * HQZ: 支持最左前缀匹配 - 只要包含索引的最左前缀就可以使用索引
         */

        // 第一步：寻找完全匹配的索引（严格顺序）
        for (auto &index : indexes)
        {
            if (index.col_num == col_names.size())
            {
                size_t i = 0;
                for (; i < index.col_num; ++i)
                {
                    if (index.cols[i].name.compare(col_names[i]) != 0)
                        break;
                }
                if (i == index.col_num)
                    return true; // 完全匹配
            }
        }

        // 第二步：寻找乱序完全匹配的索引
        for (auto &index : indexes)
        {
            if (index.col_num == col_names.size())
            {
                std::vector<bool> index_col_used(index.col_num, false);
                size_t matched_count = 0;

                for (const auto &query_col : col_names)
                {
                    for (size_t j = 0; j < index.col_num; ++j)
                    {
                        if (!index_col_used[j] && index.cols[j].name == query_col)
                        {
                            index_col_used[j] = true;
                            matched_count++;
                            break;
                        }
                    }
                }

                if (matched_count == col_names.size())
                    return true; // 乱序完全匹配
            }
        }
        /**
         * HQZTO:这里不仅仅要返回正误，还要去实现对修改col_names的最大匹配
         */
        // 第三步：检查是否包含任何索引的最左前缀
        std::vector<std::string> best_match_cols;
        int best_consecutive_match = 0;
        bool found_usable_index = false;

        for (auto &index : indexes)
        {
            if (index.col_num > 0)
            {
                // 检查查询条件中是否包含索引的第一列（最左前缀）
                std::string first_index_col = index.cols[0].name;
                
                bool has_first_col = false;
                for (const auto &query_col : col_names)
                {
                    if (query_col == first_index_col)
                    {
                        has_first_col = true;
                        break;
                    }
                }
                
                if (has_first_col)
                {
                    found_usable_index = true;
                    
                    // 计算连续匹配的列数
                    std::vector<std::string> current_match;
                    std::set<std::string> query_col_set(col_names.begin(), col_names.end());
                    
                    int consecutive_match = 0;
                    for (size_t i = 0; i < index.col_num; ++i)
                    {
                        if (query_col_set.find(index.cols[i].name) != query_col_set.end())
                        {
                            current_match.push_back(index.cols[i].name);
                            consecutive_match++;
                        }
                        else
                        {
                            break; // 连续匹配中断
                        }
                    }
                    
                    // 如果当前索引有更好的匹配度，更新最佳匹配
                    if (consecutive_match > best_consecutive_match)
                    {
                        best_consecutive_match = consecutive_match;
                        best_match_cols = current_match;
                    }
                }
            }
        }

        // 如果找到可用索引，用最佳匹配更新col_names
        if (found_usable_index && !best_match_cols.empty())
        {
            col_names = best_match_cols; // 修改col_names为最大匹配结果
            return true;
        }

        return false;
    }

    /* 根据字段名称集合获取索引元数据 */
    std::vector<IndexMeta>::iterator get_index_meta(const std::vector<std::string> &col_names)
    {
        /**
         * HQZ: 支持最左前缀匹配 - 优先选择匹配度最高的索引
         */

        struct IndexCandidate
        {
            std::vector<IndexMeta>::iterator iter;
            int match_score;
            int consecutive_prefix_len;
            bool has_first_col;
        };

        std::vector<IndexCandidate> candidates;
        std::set<std::string> query_col_set(col_names.begin(), col_names.end());
        // 评估所有可能的索引
        for (auto index = indexes.begin(); index != indexes.end(); ++index)
        {
            IndexCandidate candidate;
            candidate.iter = index;
            candidate.match_score = 0;
            candidate.consecutive_prefix_len = 0;
            candidate.has_first_col = false;

            // 检查是否包含索引的第一列
            if ((*index).col_num > 0)
            {
                for (const auto &query_col : col_names)
                {
                    if (query_col == (*index).cols[0].name)
                    {
                        candidate.has_first_col = true;
                        break;
                    }
                }
            }

            // 只考虑包含最左前缀的索引
            if (!candidate.has_first_col)
                continue;

            // 计算连续前缀匹配长度

            for (size_t i = 0; i < (*index).col_num; ++i)
            {
                if (query_col_set.find((*index).cols[i].name) != query_col_set.end())
                {
                    candidate.consecutive_prefix_len++;
                    candidate.match_score += 10; // 连续前缀匹配权重高
                }
                else
                {
                    break; // 连续前缀中断
                }
            }

            // 计算总体匹配度
            for (const auto &query_col : col_names)
            {
                for (size_t j = 0; j < (*index).col_num; ++j)
                {
                    if ((*index).cols[j].name == query_col)
                    {
                        candidate.match_score += 1; // 任意位置匹配
                        break;
                    }
                }
            }

            candidates.push_back(candidate);
        }

        if (candidates.empty())
        {
            throw IndexNotFoundError(name, col_names);
        }

        // 选择最佳索引：优先连续前缀长度，其次总匹配分数
        auto best = std::max_element(candidates.begin(), candidates.end(),
                                     [](const IndexCandidate &a, const IndexCandidate &b)
                                     {
                                         if (a.consecutive_prefix_len != b.consecutive_prefix_len)
                                         {
                                             return a.consecutive_prefix_len < b.consecutive_prefix_len;
                                         }
                                         return a.match_score < b.match_score;
                                     });

        return best->iter;
    }

    /* 根据字段名称获取字段元数据 */
    std::vector<ColMeta>::iterator get_col(const std::string &col_name)
    {
        auto pos = std::find_if(cols.begin(), cols.end(), [&](const ColMeta &col)
                                { return col.name == col_name; });
        if (pos == cols.end())
        {
            throw ColumnNotFoundError(col_name);
        }
        return pos;
    }

    /* 获取schema的总长度 */
    int get_col_total_len() const
    {
        // 取最后一个字段偏移量加上最后一个字段的长度
        return cols.back().offset + cols.back().len;
    }

    friend std::ostream &operator<<(std::ostream &os, const TabMeta &tab)
    {
        os << tab.name << '\n'
           << tab.cols.size() << '\n';
        for (auto &col : tab.cols)
        {
            os << col << '\n'; // col是ColMeta类型，然后调用重载的ColMeta的操作符<<
        }
        os << tab.indexes.size() << "\n";
        for (auto &index : tab.indexes)
        {
            os << index << "\n";
        }
        return os;
    }

    friend std::istream &operator>>(std::istream &is, TabMeta &tab)
    {
        size_t n;
        is >> tab.name >> n;
        for (size_t i = 0; i < n; i++)
        {
            ColMeta col;
            is >> col;
            tab.cols.push_back(col);
        }
        is >> n;
        for (size_t i = 0; i < n; ++i)
        {
            IndexMeta index;
            is >> index;
            tab.indexes.push_back(index);
        }
        return is;
    }
};

// 注意重载了操作符 << 和 >>，这需要更底层同样重载TabMeta、ColMeta的操作符 << 和 >>
/* 数据库元数据 */
class DbMeta
{
    friend class SmManager;

private:
    std::string name_;                    // 数据库名称
    std::map<std::string, TabMeta> tabs_; // 数据库中包含的表

public:
    // DbMeta(std::string name) : name_(name) {}

    /* 判断数据库中是否存在指定名称的表 */
    bool is_table(const std::string &tab_name) const { return tabs_.find(tab_name) != tabs_.end(); }

    void SetTabMeta(const std::string &tab_name, const TabMeta &meta)
    {
        tabs_[tab_name] = meta;
    }

    /* 获取指定名称表的元数据 */
    TabMeta &get_table(const std::string &tab_name)
    {
        auto pos = tabs_.find(tab_name);
        if (pos == tabs_.end())
        {
            throw TableNotFoundError(tab_name);
        }

        return pos->second;
    }

    // 重载操作符 <<
    friend std::ostream &operator<<(std::ostream &os, const DbMeta &db_meta)
    {
        os << db_meta.name_ << '\n'
           << db_meta.tabs_.size() << '\n';
        for (auto &entry : db_meta.tabs_)
        {
            os << entry.second << '\n';
        }
        return os;
    }

    friend std::istream &operator>>(std::istream &is, DbMeta &db_meta)
    {
        size_t n;
        is >> db_meta.name_ >> n;
        for (size_t i = 0; i < n; i++)
        {
            TabMeta tab;
            is >> tab;
            db_meta.tabs_[tab.name] = tab;
        }
        return is;
    }
};
