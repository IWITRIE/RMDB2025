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
#include <string>
#include <vector>
#include <unordered_map>
#include "common/common.h"
#include "errors.h"
#include "sm_defs.h"
#include "parser/ast.h"
// #include "parser/ast.h"

/* 字段元数据 */
struct ColMeta {
    std::string tab_name;   // 字段所属表名称
    std::string name;       // 字段名称
    ColType type;           // 字段类型
    int len;                // 字段长度
    int offset;             // 字段位于记录中的偏移量
    bool index;             /** unused */

    friend std::ostream &operator<<(std::ostream &os, const ColMeta &col) {
        // ColMeta中有各个基本类型的变量，然后调用重载的这些变量的操作符<<（具体实现逻辑在defs.h）
        return os << col.tab_name << ' ' << col.name << ' ' << col.type << ' ' << col.len << ' ' << col.offset << ' '
                  << col.index;
    }

    friend std::istream &operator>>(std::istream &is, ColMeta &col) {
        return is >> col.tab_name >> col.name >> col.type >> col.len >> col.offset >> col.index;
    }
    
    // 根据记录指针返回对应位置的值
    Value to_value(const std::shared_ptr<RmRecord> &rec) const {
        Value val;
        val.raw = rec;
        if (type == TYPE_INT) {
            val.set_int(*(int *)(rec->data + offset));
        } else if (type == TYPE_FLOAT) {
            val.set_float(*(float *)(rec->data + offset));
        } else if (type == TYPE_STRING) {
            std::string str = std::string((char *)(rec->data + offset), len);
            // 考虑无tailing-zero的情况,这里要去掉后面的/0
            str.resize(std::min(str.find('\0'), (size_t)len));
            val.set_str(str);
        }
        return val;
    }
    /**
     * HQZ:实现重载运算
     */
    bool operator<(const ColMeta& other) const {
        if (tab_name != other.tab_name) return tab_name < other.tab_name;
        if (name != other.name) return name < other.name;
        if (type != other.type) return type < other.type;
        if (len != other.len) return len < other.len;
        if (offset != other.offset) return offset < other.offset;
        if (index != other.index) return index < other.index;
        return false;
    }
};

/* 索引元数据 */
struct IndexMeta {
    std::string tab_name;           // 索引所属表名称
    int col_tot_len;                // 索引字段长度总和
    int col_num;                    // 索引字段数量
    std::vector<ColMeta> cols;      // 索引包含的字段

    friend std::ostream &operator<<(std::ostream &os, const IndexMeta &index) {
        os << index.tab_name << " " << index.col_tot_len << " " << index.col_num;
        for(auto& col: index.cols) {
            os << "\n" << col;
        }
        return os;
    }

    friend std::istream &operator>>(std::istream &is, IndexMeta &index) {
        is >> index.tab_name >> index.col_tot_len >> index.col_num;
        for(int i = 0; i < index.col_num; ++i) {
            ColMeta col;
            is >> col;
            index.cols.push_back(col);
        }
        return is;
    }
    /**
     * HQZ: 实现比较运算
     */
    bool operator<(const IndexMeta& other) const {
        if (tab_name != other.tab_name) return tab_name < other.tab_name;
        if (col_num != other.col_num) return col_num < other.col_num;
        if (col_tot_len != other.col_tot_len) return col_tot_len < other.col_tot_len;
        // 比较每个字段
        for (size_t i = 0; i < std::min(cols.size(), other.cols.size()); ++i) {
            // 这里假设 ColMeta 已经实现了 operator<
            if (cols[i] < other.cols[i]) return true;
            if (other.cols[i] < cols[i]) return false;
        }
        return cols.size() < other.cols.size();
    }
};

/* 表元数据 */
struct TabMeta {
    std::string name;                   // 表名称
    std::vector<ColMeta> cols;          // 表包含的字段
    std::vector<IndexMeta> indexes;     // 表上建立的索引

    TabMeta(){}

    TabMeta(const TabMeta &other) {
        name = other.name;
        for(auto col : other.cols) cols.push_back(col);
    }

    /* 判断当前表中是否存在名为col_name的字段 */
    bool is_col(const std::string &col_name) const {
        auto pos = std::find_if(cols.begin(), cols.end(), [&](const ColMeta &col) { return col.name == col_name; });
        return pos != cols.end();
    }

    /* 判断当前表上是否建有指定索引，索引包含的字段为col_names */
    /* 判断col_names是不是当前表上的索引，索引包含的字段为col_names，顺序匹配注意！ */
    bool is_index(const std::vector<std::string>& col_names) const {
        /**
         * HQZ: 对这里的逻辑进行修改，先找完全匹配的索引元数据，找不到再去寻找匹配前缀的索引，让匹配前缀的也返回True
         */
        
        // 第一步：寻找完全匹配的索引
        for(auto& index: indexes) {
            if(index.col_num == col_names.size()) {
                size_t i = 0;
                for(; i < index.col_num; ++i) {
                    if(index.cols[i].name.compare(col_names[i]) != 0)
                        break;
                }
                if(i == index.col_num) return true; // 完全匹配
            }
        }
        
        // 第二步：寻找前缀匹配的索引
        // for(auto& index: indexes) {
        //     // 索引列数必须大于等于查询列数（前缀匹配）
        //     if(index.col_num >= col_names.size()) {
        //         size_t i = 0;
        //         // 检查查询列是否是索引列的前缀
        //         for(; i < col_names.size(); ++i) {
        //             if(index.cols[i].name.compare(col_names[i]) != 0)
        //                 break;
        //         }
        //         if(i == col_names.size()) return true; // 前缀匹配
        //     }
        // }

        return false;
    }

    /* 根据字段名称集合获取索引元数据 */
    std::vector<IndexMeta>::iterator get_index_meta(const std::vector<std::string>& col_names) {
        /**
         * HQZ: 对这里的逻辑进行修改，先找完全匹配的索引元数据，找不到再去寻找匹配前缀的索引
         */
        // 先找完全匹配的索引列
        for(auto index = indexes.begin(); index != indexes.end(); ++index) {
            if((*index).col_num != col_names.size()) continue;
            auto& index_cols = (*index).cols;
            size_t i = 0;
            for(; i < col_names.size(); ++i) {
                if(index_cols[i].name.compare(col_names[i]) != 0) 
                    break;
            }
            if(i == col_names.size()) return index;
        }
        // 再找部分前缀匹配的索引列
        // for(auto index = indexes.begin(); index != indexes.end(); ++index) {
        //     // 索引字段数量必须大于等于查询字段数量（前缀匹配）
        //     if((*index).col_num < col_names.size()) continue;
        //     auto& index_cols = (*index).cols;
        //     size_t i = 0;
        //     // 检查查询字段是否是索引字段的前缀
        //     for(; i < col_names.size(); ++i) {
        //         if(index_cols[i].name.compare(col_names[i]) != 0) 
        //             break;
        //     }
        //     // 如果所有查询字段都匹配了索引的前缀部分
        //     if(i == col_names.size()) return index;
        // }
        throw IndexNotFoundError(name, col_names);
    }

    /* 根据字段名称获取字段元数据 */
    std::vector<ColMeta>::iterator get_col(const std::string &col_name) {
        auto pos = std::find_if(cols.begin(), cols.end(), [&](const ColMeta &col) { return col.name == col_name; });
        if (pos == cols.end()) {
            throw ColumnNotFoundError(col_name);
        }
        return pos;
    }
    
    /* 获取schema的总长度 */
    int get_col_total_len() const
    {
        //取最后一个字段偏移量加上最后一个字段的长度
        return cols.back().offset + cols.back().len;
    }

    friend std::ostream &operator<<(std::ostream &os, const TabMeta &tab) {
        os << tab.name << '\n' << tab.cols.size() << '\n';
        for (auto &col : tab.cols) {
            os << col << '\n';  // col是ColMeta类型，然后调用重载的ColMeta的操作符<<
        }
        os << tab.indexes.size() << "\n";
        for (auto &index : tab.indexes) {
            os << index << "\n";
        }
        return os;
    }

    friend std::istream &operator>>(std::istream &is, TabMeta &tab) {
        size_t n;
        is >> tab.name >> n;
        for (size_t i = 0; i < n; i++) {
            ColMeta col;
            is >> col;
            tab.cols.push_back(col);
        }
        is >> n;
        for(size_t i = 0; i < n; ++i) {
            IndexMeta index;
            is >> index;
            tab.indexes.push_back(index);
        }
        return is;
    }
};

// 注意重载了操作符 << 和 >>，这需要更底层同样重载TabMeta、ColMeta的操作符 << 和 >>
/* 数据库元数据 */
class DbMeta {
    friend class SmManager;

   private:
    std::string name_;                      // 数据库名称
    std::map<std::string, TabMeta> tabs_;   // 数据库中包含的表

   public:
    // DbMeta(std::string name) : name_(name) {}

    /* 判断数据库中是否存在指定名称的表 */
    bool is_table(const std::string &tab_name) const { return tabs_.find(tab_name) != tabs_.end(); }

    void SetTabMeta(const std::string &tab_name, const TabMeta &meta) {
        tabs_[tab_name] = meta;
    }

    /* 获取指定名称表的元数据 */
    TabMeta &get_table(const std::string &tab_name) {
        auto pos = tabs_.find(tab_name);
        if (pos == tabs_.end()) {
            throw TableNotFoundError(tab_name);
        }

        return pos->second;
    }

    // 重载操作符 <<
    friend std::ostream &operator<<(std::ostream &os, const DbMeta &db_meta) {
        os << db_meta.name_ << '\n' << db_meta.tabs_.size() << '\n';
        for (auto &entry : db_meta.tabs_) {
            os << entry.second << '\n';
        }
        return os;
    }

    friend std::istream &operator>>(std::istream &is, DbMeta &db_meta) {
        size_t n;
        is >> db_meta.name_ >> n;
        for (size_t i = 0; i < n; i++) {
            TabMeta tab;
            is >> tab;
            db_meta.tabs_[tab.name] = tab;
        }
        return is;
    }
};
