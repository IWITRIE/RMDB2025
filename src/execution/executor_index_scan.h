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
#include "common/condition.h"
#include "index/ix.h"
#include "system/sm.h"

struct ColRange
{
    bool has_lower_bound;
    Value lower_val;
    bool has_upper_bound;
    Value upper_val;
    bool has_equal_bound;
    Value equal_val;
    int equal_index;
    ColRange()
    {
        has_lower_bound = false;
        has_upper_bound = false;
        has_equal_bound = false;
    }
};

class IndexScanExecutor : public AbstractExecutor
{
private:
    std::string tab_name_;             // 表名称
    TabMeta tab_;                      // 表的元数据
    std::vector<Condition> conds_;     // 扫描条件
    RmFileHandle *fh_;                 // 表的数据文件句柄
    std::vector<ColMeta> cols_;        // 需要读取的字段
    size_t len_;                       // 选取出来的一条记录的长度
    std::vector<Condition> fed_conds_; // 扫描条件，和conds_字段相同

    std::vector<std::string> index_col_names_; // index scan涉及到的索引包含的字段
    IndexMeta index_meta_;                     // index scan涉及到的索引元数据

    Rid rid_;
    std::unique_ptr<RecScan> scan_;

    SmManager *sm_manager_;

    int equal_col_num;                     // 等值且在索引中连续的条件的个数
    std::vector<ColRange> other_col_range; // 不在等于范围内的条件的范围

public:
    IndexScanExecutor(SmManager *sm_manager, std::string tab_name, std::vector<Condition> conds, std::vector<std::string> index_col_names,
                    Context *context)
    {
        sm_manager_ = sm_manager;
        context_ = context;
        tab_name_ = std::move(tab_name);
        tab_ = sm_manager_->db_.get_table(tab_name_);
        conds_ = std::move(conds);
        index_col_names_ = index_col_names;
        index_meta_ = *(tab_.get_index_meta(index_col_names_));

        fh_ = sm_manager_->fhs_.at(tab_name_).get();
        cols_ = tab_.cols;
        len_ = cols_.back().offset + cols_.back().len;
        
        std::map<CompOp, CompOp> swap_op = {
            {OP_EQ, OP_EQ}, {OP_NE, OP_NE}, {OP_LT, OP_GT},
            {OP_GT, OP_LT}, {OP_LE, OP_GE}, {OP_GE, OP_LE},
        };

        // 构建列名到索引下标的map
        std::unordered_map<std::string, int> col_name_to_index;
        for (int i = 0; i < (int)index_meta_.col_num; i++)
            col_name_to_index[index_meta_.cols[i].name] = i;
        
        fed_conds_.clear();
        other_col_range.resize(index_meta_.col_num);
        equal_col_num = 0;
        
        // 标记哪些条件可以被索引处理
        std::vector<bool> handled_by_index(conds_.size(), false);
        
        // 第一遍：处理所有条件，标记哪些可以被索引处理
        for (size_t i = 0; i < conds_.size(); i++)
        {
            auto &cond = conds_[i];
            if (cond.lhs_col.tab_name != tab_name_)
            {
                assert(!cond.is_rhs_val && cond.rhs_col.tab_name == tab_name_);
                std::swap(cond.lhs_col, cond.rhs_col);
                cond.op = swap_op.at(cond.op);
            }

            // 检查条件是否可以被索引处理
            if (col_name_to_index.find(cond.lhs_col.col_name) != col_name_to_index.end() && cond.is_rhs_val)
            {
                int col_idx = col_name_to_index[cond.lhs_col.col_name];
                ColRange &other_col = other_col_range[col_idx];
                
                switch (cond.op)
                {
                case OP_GT:
                case OP_GE:
                    other_col.has_lower_bound = true;
                    other_col.lower_val = cond.rhs_val;
                    handled_by_index[i] = true;
                    break;
                case OP_LE:
                case OP_LT:
                    other_col.has_upper_bound = true;
                    other_col.upper_val = cond.rhs_val;
                    handled_by_index[i] = true;
                    break;
                case OP_EQ:
                    other_col.has_equal_bound = true;
                    other_col.equal_val = cond.rhs_val;
                    other_col.equal_index = i;
                    handled_by_index[i] = true;
                    break;
                default:
                    break;
                }
            }
        }

        // 计算连续的等值条件数量
        for (size_t i = 0; i < (size_t)index_meta_.col_num; i++)
        {
            if (other_col_range[i].has_equal_bound)
            {
                equal_col_num++;
            }
            else
            {
                break; // 遇到非等值条件就停止
            }
        }

        // 将未被索引处理的条件和超出等值前缀的条件添加到fed_conds_
        for (size_t i = 0; i < conds_.size(); i++)
        {
            if (!handled_by_index[i])
            {
                // 完全无法被索引处理的条件
                fed_conds_.push_back(conds_[i]);
            }
            else
            {
                // 被索引处理的条件，但需要检查是否超出了等值前缀范围
                auto &cond = conds_[i];
                int col_idx = col_name_to_index[cond.lhs_col.col_name];
                
                // 如果是等值条件但超出了连续等值范围，需要额外过滤
                if (cond.op == OP_EQ && col_idx >= equal_col_num)
                {
                    fed_conds_.push_back(conds_[i]);
                }
                // 如果是范围条件但不在第一个范围条件位置，需要额外过滤
                else if ((cond.op == OP_GT || cond.op == OP_GE || cond.op == OP_LT || cond.op == OP_LE) && 
                        col_idx > equal_col_num)
                {
                    fed_conds_.push_back(conds_[i]);
                }
            }
        }

        // 预处理fed_conds_
        for (auto &cond : fed_conds_)
        {
            cond.lhs_colmeta_iter = get_col(cols_, cond.lhs_col);
            if (cond.is_rhs_val == 1)
            {
                cond.rhs_val.tocast(cond.lhs_colmeta_iter->type);
            }
        }
    }

    // void beginTuple() override
    // {
    //     // 打开索引文件,获取索引管理
    //     //添加实现，来保证可以正确打开匹配到的索引文件
    //     std::vector<std::string> full_index_col_names;
    //     for (const auto& col : index_meta_.cols) {
    //         full_index_col_names.push_back(col.name);
    //     }
    //     IxIndexHandle *ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, full_index_col_names)).get();
    //     // 创建空key
    //     char *key = new char[index_meta_.col_tot_len];
    //     int offset = build_equal_key(key);
    //     build_lower_key(key, offset);
    //     build_range_key(key, offset, true);
    //     // 找到索引的下限
    //     Iid lower = ih->lower_bound(key);
    //     build_upper_key(key, offset);
    //     build_range_key(key, offset, false);
    //     // 找到索引的上限
    //     Iid upper = ih->upper_bound(key);
    //     delete[] key;

    //     // 构建扫描器
    //     scan_ = std::make_unique<IxScan>(ih, lower, upper, sm_manager_->get_bpm());
    //     // 遍历获取第一个元素
    //     std::unique_ptr<RmRecord> rec;
    //     while (!scan_->is_end())
    //     {
    //         rid_ = scan_->rid();
    //         rec = fh_->get_record(rid_, context_);
    //         // 如果找到第一个符合条件的记录我们就跳出
    //         if (check_Conditions(fed_conds_, rec))
    //             break;
    //         scan_->next();
    //     }
    // }

    void beginTuple() override
    {
        // 打开索引文件,获取索引管理
        std::vector<std::string> full_index_col_names;
        for (const auto& col : index_meta_.cols) {
            full_index_col_names.push_back(col.name);
        }
        IxIndexHandle *ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, full_index_col_names)).get();
        
        // 创建空key
        char *key = new char[index_meta_.col_tot_len];
        int offset = build_equal_key(key);
        build_lower_key(key, offset);
        // 找到索引的下限
        Iid lower = ih->lower_bound(key);
        
        offset = build_equal_key(key);  // 重新构建等值部分
        build_upper_key(key, offset);
        // 找到索引的上限
        Iid upper = ih->upper_bound(key);
        delete[] key;

        // 构建扫描器
        scan_ = std::make_unique<IxScan>(ih, lower, upper, sm_manager_->get_bpm());
        // 遍历获取第一个元素
        std::unique_ptr<RmRecord> rec;
        while (!scan_->is_end())
        {
            rid_ = scan_->rid();
            rec = fh_->get_record(rid_, context_);
            // 如果找到第一个符合条件的记录我们就跳出
            if (check_Conditions(fed_conds_, rec))
                break;
            scan_->next();
        }
    }

    void nextTuple() override
    {
        std::unique_ptr<RmRecord> rec;
        while (true)
        {
            // 获取下一个记录
            scan_->next();
            if (scan_->is_end())
                break;
            rid_ = scan_->rid();
            rec = fh_->get_record(rid_, context_);
            if (check_Conditions(fed_conds_, rec))
                break;
        }
    }

    std::unique_ptr<RmRecord> Next() override
    {
        return fh_->get_record(rid_, context_);
    }

    bool is_end() const override { return scan_->is_end(); }

    size_t tupleLen() const override { return len_; }

    Rid &rid() override { return rid_; }

    const std::vector<ColMeta> &cols() const override { return cols_; }

private:
    // 下面就是获取每一个key在内存中的具体位置地址
    // 然后分类讨论生成

    int build_equal_key(char *key)
    {
        int offset = 0;
        for (int i = 0; i < equal_col_num; i++)
        {
            Value &val = other_col_range[i].equal_val;
            val.tocast(index_meta_.cols[i].type);
            switch (index_meta_.cols[i].type)
            {
            case TYPE_INT:
                memcpy(key + offset, (void *)&val.int_val, sizeof(int));
                break;
            case TYPE_FLOAT:
                memcpy(key + offset, (void *)&val.float_val, sizeof(float));
                break;
            case TYPE_STRING:
                memset(key + offset, 0, index_meta_.cols[i].len);
                memcpy(key + offset, val.str_val.c_str(), 
                       std::min(static_cast<size_t>(index_meta_.cols[i].len), 
                               static_cast<size_t>(val.str_len)));
                break;
            default:
                break;
            }
            offset += index_meta_.cols[i].len;
        }
        return offset;  // 添加这行
    }
    // void build_lower_key(char *key, int offset)
    // {
    //     for (int i = equal_col_num; i < (int)index_meta_.col_num; i++)
    //     {
    //         switch (index_meta_.cols[i].type)
    //         {
    //         case TYPE_INT:
    //             *(int *)(key + offset) = std::numeric_limits<int>::min();
    //             break;
    //         case TYPE_FLOAT:
    //             *(float *)(key + offset) = std::numeric_limits<float>::min();
    //             break;
    //         case TYPE_STRING:
    //             memset(key + offset, 0, index_meta_.cols[i].len);
    //             break;
    //         default:
    //             break;
    //         }
    //         offset += index_meta_.cols[i].len;
    //     }
    // }

    // void build_upper_key(char *key, int offset)
    // {
    //     for (int i = equal_col_num; i < (int)index_meta_.col_num; i++)
    //     {
    //         switch (index_meta_.cols[i].type)
    //         {
    //         case TYPE_INT:
    //             *(int *)(key + offset) = std::numeric_limits<int>::max();
    //             break;
    //         case TYPE_FLOAT:
    //             *(float *)(key + offset) = std::numeric_limits<float>::max();
    //             break;
    //         case TYPE_STRING:
    //             memset(key + offset, 0xFF, index_meta_.cols[i].len);
    //             break;
    //         default:
    //             break;
    //         }
    //         offset += index_meta_.cols[i].len;
    //     }
    // }
    void build_lower_key(char *key, int offset)
    {
        for (int i = equal_col_num; i < (int)index_meta_.col_num; i++)
        {
            // 检查当前列是否有范围条件
            if (other_col_range[i].has_lower_bound) {
                // 有下界条件，使用实际值
                Value &val = other_col_range[i].lower_val;
                val.tocast(index_meta_.cols[i].type);
                switch (index_meta_.cols[i].type)
                {
                case TYPE_INT:
                    memcpy(key + offset, &val.int_val, sizeof(int));
                    break;
                case TYPE_FLOAT:
                    memcpy(key + offset, &val.float_val, sizeof(float));
                    break;
                case TYPE_STRING:
                    memset(key + offset, 0, index_meta_.cols[i].len);
                    memcpy(key + offset, val.str_val.c_str(), 
                        std::min(static_cast<size_t>(index_meta_.cols[i].len), 
                                static_cast<size_t>(val.str_len)));
                    break;
                default:
                    break;
                }
                offset += index_meta_.cols[i].len;
                // 找到第一个范围条件后，后续列设为最小值
                for (int j = i + 1; j < (int)index_meta_.col_num; j++) {
                    switch (index_meta_.cols[j].type)
                    {
                    case TYPE_INT:
                        *(int *)(key + offset) = std::numeric_limits<int>::min();
                        break;
                    case TYPE_FLOAT:
                        *(float *)(key + offset) = std::numeric_limits<float>::lowest();
                        break;
                    case TYPE_STRING:
                        memset(key + offset, 0, index_meta_.cols[j].len);
                        break;
                    default:
                        break;
                    }
                    offset += index_meta_.cols[j].len;
                }
                return;
            } else {
                // 没有范围条件，设置为最小值
                switch (index_meta_.cols[i].type)
                {
                case TYPE_INT:
                    *(int *)(key + offset) = std::numeric_limits<int>::min();
                    break;
                case TYPE_FLOAT:
                    *(float *)(key + offset) = std::numeric_limits<float>::lowest();
                    break;
                case TYPE_STRING:
                    memset(key + offset, 0, index_meta_.cols[i].len);
                    break;
                default:
                    break;
                }
                offset += index_meta_.cols[i].len;
            }
        }
    }

    void build_upper_key(char *key, int offset)
    {
        for (int i = equal_col_num; i < (int)index_meta_.col_num; i++)
        {
            // 检查当前列是否有范围条件
            if (other_col_range[i].has_upper_bound) {
                // 有上界条件，使用实际值
                Value &val = other_col_range[i].upper_val;
                val.tocast(index_meta_.cols[i].type);
                switch (index_meta_.cols[i].type)
                {
                case TYPE_INT:
                    memcpy(key + offset, &val.int_val, sizeof(int));
                    break;
                case TYPE_FLOAT:
                    memcpy(key + offset, &val.float_val, sizeof(float));
                    break;
                case TYPE_STRING:
                    memset(key + offset, 0, index_meta_.cols[i].len);
                    memcpy(key + offset, val.str_val.c_str(), 
                        std::min(static_cast<size_t>(index_meta_.cols[i].len), 
                                static_cast<size_t>(val.str_len)));
                    break;
                default:
                    break;
                }
                offset += index_meta_.cols[i].len;
                // 找到第一个范围条件后，后续列设为最大值
                for (int j = i + 1; j < (int)index_meta_.col_num; j++) {
                    switch (index_meta_.cols[j].type)
                    {
                    case TYPE_INT:
                        *(int *)(key + offset) = std::numeric_limits<int>::max();
                        break;
                    case TYPE_FLOAT:
                        *(float *)(key + offset) = std::numeric_limits<float>::max();
                        break;
                    case TYPE_STRING:
                        memset(key + offset, 0xFF, index_meta_.cols[j].len);
                        break;
                    default:
                        break;
                    }
                    offset += index_meta_.cols[j].len;
                }
                return;
            } else {
                // 没有范围条件，设置为最大值
                switch (index_meta_.cols[i].type)
                {
                case TYPE_INT:
                    *(int *)(key + offset) = std::numeric_limits<int>::max();
                    break;
                case TYPE_FLOAT:
                    *(float *)(key + offset) = std::numeric_limits<float>::max();
                    break;
                case TYPE_STRING:
                    memset(key + offset, 0xFF, index_meta_.cols[i].len);
                    break;
                default:
                    break;
                }
                offset += index_meta_.cols[i].len;
            }
        }
    }
    // 构建范围键
    void build_range_key(char *key, int start, bool is_lower_bound)
    {
        int offset = start;
        for (int i = equal_col_num; i < (int)index_meta_.col_num; i++)
        {
            bool is_beyond_query_cols = (i >= (int)index_col_names_.size());
            
            if (is_beyond_query_cols) {
                // 对于超出查询范围的列，设置为边界值
                switch (index_meta_.cols[i].type)
                {
                case TYPE_INT:
                    *(int *)(key + offset) = is_lower_bound ? 
                        std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
                    break;
                case TYPE_FLOAT:
                    *(float *)(key + offset) = is_lower_bound ? 
                        std::numeric_limits<float>::lowest() : std::numeric_limits<float>::max();
                    break;
                case TYPE_STRING:
                    if (is_lower_bound) {
                        memset(key + offset, 0, index_meta_.cols[i].len);
                    } else {
                        memset(key + offset, 0xFF, index_meta_.cols[i].len);
                    }
                    break;
                default:
                    break;
                }
                offset += index_meta_.cols[i].len;
                continue;
            }
            
            bool need_fill = is_lower_bound ? other_col_range[i].has_lower_bound : other_col_range[i].has_upper_bound;
            Value &val = is_lower_bound ? other_col_range[i].lower_val : other_col_range[i].upper_val;
            if (!need_fill)
            {
                break;
            }
            // 强制转换类型，是的我们根据列名类别然后使用分支语句能够很好地处理不同类型
            val.tocast(index_meta_.cols[i].type);

            switch (index_meta_.cols[i].type)
            {
            case TYPE_INT:
                memcpy(key + offset, (void *)&val.int_val, sizeof(int));
                break;
            case TYPE_FLOAT:
                memcpy(key + offset, (void *)&val.float_val, sizeof(float));
                break;
            case TYPE_STRING:
                memset(key + offset, 0, index_meta_.cols[i].len);
                memcpy(key + offset, val.str_val.c_str(), val.str_val.size());
                break;
            default:
                break;
            }
            offset += index_meta_.cols[i].len;
        }
    }
};