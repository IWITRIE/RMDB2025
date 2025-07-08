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
 * check_Conditions函数用于检查条件表达式是否满足
 * check_Condition函数用于检查单个条件表达式是否满足
 */

#pragma once

#include <cassert>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "defs.h"
#include "record/rm_defs.h"
#include "parser/ast.h"


// expr表达式
struct Expr
{
    ColType type;         // type
};

struct TabCol : public Expr
{
    // 表名
    std::string tab_name;
    // 列名
    std::string col_name;
    // 聚合函数
    ast::AggregationType aggr;
    // 这里比的啥？？？HP疑问
    friend bool operator<(const TabCol &x, const TabCol &y)
    {
        return std::make_pair(x.tab_name, x.col_name) < std::make_pair(y.tab_name, y.col_name);
    }
    bool operator==(const TabCol &other) const
    {
        return col_name == other.col_name && tab_name == other.tab_name && aggr == other.aggr;
    }
};

struct Value : public Expr
{
    bool is_null = false; // NULL状态标识
    union
    {
        int int_val;     // int value
        float float_val; // float value
    };
    std::string str_val; // string value
    int str_len;         // string的自身字符串的长度

    std::shared_ptr<RmRecord> raw; // raw record buffer

    void set_int(int int_val_)
    {
        type = TYPE_INT;
        int_val = int_val_;
        is_null = false;
    }

    void set_float(float float_val_)
    {
        type = TYPE_FLOAT;
        float_val = float_val_;
        is_null = false;
    }

    void set_null(ColType type_)
    {
        type = type_;
        is_null = true;
        // 清零数值字段
        int_val = 0;
        float_val = 0.0f;
        str_val.clear();
        str_len = 0;
    }

    bool is_null_value() const
    {
        return is_null;
    }

    void set_str(std::string str_val_)
    {
        type = TYPE_STRING;
        str_val = std::move(str_val_);
        str_len = str_val.size();
        is_null = false;
    }
    void set_timestamp(std::string str_val_)
    {
        type = TYPE_TIMESTAMP;
        str_val = std::move(str_val_);
        str_len = str_val.size();
        is_null = false;
    }
    void set_date(std::string str_val_)
    {
        type = TYPE_DATE;
        str_val = std::move(str_val_);
        str_len = str_val.size();
        is_null = false;
    }
    void set_time(std::string str_val_)
    {
        type = TYPE_TIME;
        str_val = std::move(str_val_);
        str_len = str_val.size();
    }
    void set_year(std::string str_val_)
    {
        type = TYPE_YEAR;
        str_val = std::move(str_val_);
        str_len = str_val.size();
    }
    // 初始化raw,就是初始化数据，不太懂意义是啥
    void init_raw(int len)
    {
        assert(raw == nullptr);
        raw = std::make_shared<RmRecord>(len);
        if (type == TYPE_INT)
        {
            assert(len == sizeof(int));
            *(int *)(raw->data) = int_val;
        }
        else if (type == TYPE_FLOAT)
        {
            assert(len == sizeof(float));
            *(float *)(raw->data) = float_val;
        }
        else if (type == TYPE_STRING)
        {
            if (len < (int)str_val.size())
            {
                throw StringOverflowError();
            }
            memset(raw->data, 0, len);
            memcpy(raw->data, str_val.c_str(), str_val.size());
        }
        else if (type == TYPE_TIMESTAMP)
        {
            if (len < (int)str_val.size())
            {
                throw StringOverflowError();
            }
            memset(raw->data, 0, len);
            memcpy(raw->data, str_val.c_str(), str_val.size());
        }
        else if (type == TYPE_DATE)
        {
            if (len < (int)str_val.size())
            {
                throw StringOverflowError();
            }
            memset(raw->data, 0, len);
            memcpy(raw->data, str_val.c_str(), str_val.size());
        }
        else if (type == TYPE_TIME)
        {
            if (len < (int)str_val.size())
            {
                throw StringOverflowError();
            }
            memset(raw->data, 0, len);
            memcpy(raw->data, str_val.c_str(), str_val.size());
        }
        else if (type == TYPE_YEAR)
        {
            if (len < (int)str_val.size())
            {
                throw StringOverflowError();
            }
            memset(raw->data, 0, len);
            memcpy(raw->data, str_val.c_str(), str_val.size());
        }
    }

    // 强制转换
    void tocast(ColType new_type)
    {
        if (type == new_type)
            return; // no need to cast
        if (new_type == TYPE_INT)
        {
            if (type == TYPE_FLOAT)
            {
                set_int(static_cast<int>(float_val));
            }
            else if (type == TYPE_STRING)
            {
                set_int(std::stoi(str_val));
            }
        }
        else if (new_type == TYPE_FLOAT)
        {
            if (type == TYPE_INT)
            {
                set_float(static_cast<float>(int_val));
            }
            else if (type == TYPE_STRING)
            {
                set_float(std::stof(str_val));
            }
        }
        else if (new_type == TYPE_STRING)
        {
            // if (type == TYPE_INT) {
            //     set_str(std::to_string(int_val));
            // } else if (type == TYPE_FLOAT) {
            //     set_str(std::to_string(float_val));
            // }
            if (type == TYPE_TIMESTAMP)
            {
                // 啥也不干，无需转换
                type = TYPE_STRING;
            }
            else if (type == TYPE_DATE)
            {
                // 啥也不干，无需转换
                type = TYPE_STRING;
            }
            else if (type == TYPE_TIME)
            {
                // 啥也不干，无需转换
                type = TYPE_STRING;
            }
            else if (type == TYPE_YEAR)
            {
                // 啥也不干，无需转换
                type = TYPE_STRING;
            }
            else if (type == TYPE_INT || type == TYPE_FLOAT)
            {
                set_str(std::to_string(int_val)); // 这里转换成字符串类型
            }
            else
            {
                throw IncompatibleTypeError(coltype2str(type), coltype2str(new_type));
            }
        }
        else if (new_type == TYPE_TIMESTAMP)
        {
            if (type == TYPE_STRING)
            {
                // 检查格式
                if (!check_timestamp_format(str_val))
                {
                    throw IncompatibleTypeError(coltype2str(type), coltype2str(new_type));
                }
                type = TYPE_STRING; // 这里转换成字符串类型
            }
            else
            {
                throw IncompatibleTypeError(coltype2str(type), coltype2str(new_type));
            }
        }
        else if (new_type == TYPE_DATE)
        {
            if (type == TYPE_STRING)
            {
                // 检查格式
                if (!check_date_format(str_val))
                {
                    throw IncompatibleTypeError(coltype2str(type), coltype2str(new_type));
                }
                type = TYPE_STRING; // 这里转换成字符串类型
            }
            else
            {
                throw IncompatibleTypeError(coltype2str(type), coltype2str(new_type));
            }
        }
        else if (new_type == TYPE_TIME)
        {
            if (type == TYPE_STRING)
            {
                // 检查格式
                if (!check_time_format(str_val))
                {
                    throw IncompatibleTypeError(coltype2str(type), coltype2str(new_type));
                }
                type = TYPE_STRING; // 这里转换成字符串类型
            }
            else
            {
                throw IncompatibleTypeError(coltype2str(type), coltype2str(new_type));
            }
        }
        else if (new_type == TYPE_YEAR)
        {
            if (type == TYPE_STRING)
            {
                // 检查格式
                if (!check_year_format(str_val))
                {
                    throw IncompatibleTypeError(coltype2str(type), coltype2str(new_type));
                }
                type = TYPE_STRING; // 这里转换成字符串类型
            }
            else
            {
                throw IncompatibleTypeError(coltype2str(type), coltype2str(new_type));
            }
        }
        else
        {
            throw IncompatibleTypeError(coltype2str(type), coltype2str(new_type));
        }
        type = new_type; // update type after casting
        return;
    }
    // 检查TIMESTAMP的格式
    bool check_timestamp_format(const std::string &timestamp_str) const
    {
        // 类似'2025-07-03 14:30:00'
        if (timestamp_str.size() != 19) // 'YYYY-MM-DD HH:MM:SS' 长度为19
            return false;

        if (timestamp_str[4] != '-' || timestamp_str[7] != '-' || timestamp_str[10] != ' ' || timestamp_str[13] != ':' || timestamp_str[16] != ':')
            return false; // 检查分隔符是否正确

        // 检查年月日时分秒是否都是数字
        for (int i = 0; i < timestamp_str.size(); ++i)
        {
            if (i == 4 || i == 7 || i == 10 || i == 13 || i == 16) // 分隔符位置
                continue;
            if (!isdigit(timestamp_str[i]))
                return false;
        }

        return true; // 格式正确
    }
    // 检查DATE的格式
    bool check_date_format(const std::string &timestamp_str) const
    {
        // 类似'2025-07-03'
        if (timestamp_str.size() != 10) // 'YYYY-MM-DD' 长度为10
            return false;
        if (timestamp_str[4] != '-' || timestamp_str[7] != '-')
            return false; // 检查分隔符是否正确

        // 检查年月日时分秒是否都是数字
        for (int i = 0; i < timestamp_str.size(); ++i)
        {
            if (i == 4 || i == 7) // 分隔符位置
                continue;
            if (!isdigit(timestamp_str[i]))
                return false;
        }

        return true; // 格式正确
    }
    // 检查TIME的格式
    bool check_time_format(const std::string &timestamp_str) const
    {
        // 类似'14:30:00'
        if (timestamp_str.size() != 8) // 'HH:MM:SS' 长度为8
            return false;
        if (timestamp_str[2] != ':' || timestamp_str[5] != ':')
            return false; // 检查分隔符是否正确

        // 检查时分秒是否都是数字
        for (int i = 0; i < timestamp_str.size(); ++i)
        {
            if (i == 2 || i == 5) // 分隔符位置
                continue;
            if (!isdigit(timestamp_str[i]))
                return false;
        }

        return true; // 格式正确
    }
    // 检查YEAR的格式
    bool check_year_format(const std::string &year_str) const
    {
        // 类似'2025'
        if (year_str.size() != 4) // 'YYYY' 长度为4
            return false;

        // 检查是否都是数字
        for (char c : year_str)
        {
            if (!isdigit(c))
                return false;
        }

        return true; // 格式正确
    }
    // 重载各种运算符
    bool operator==(const Value &other) const
    {
        if (type != other.type)
            return false;
        switch (type)
        {
        case TYPE_INT:
            return int_val == other.int_val;
        case TYPE_FLOAT:
            return float_val == other.float_val;
        case TYPE_STRING:
            // return strncmp(str_val.c_str(), rhs.str_val.c_str(), str_len) == 0;
            return str_val == other.str_val;
        case TYPE_TIMESTAMP:
            return str_val == other.str_val; // 这里比较字符串
        case TYPE_DATE:
            return str_val == other.str_val; // 这里比较字符串
        default:
            throw InternalError("Unknown value type");
        }
    }
    bool operator!=(const Value &other) const
    {
        return !(*this == other);
    }
    bool operator<(const Value &other) const
    {
        if (type != other.type)
        {
            throw IncompatibleTypeError(coltype2str(type), coltype2str(other.type));
        }
        switch (type)
        {
        case TYPE_INT:
            return int_val < other.int_val;
        case TYPE_FLOAT:
            return float_val < other.float_val;
        case TYPE_STRING:
            // ？？？这里有什么区别需要注意吗
            //  return strncmp(str_val.c_str(), rhs.str_val.c_str(), str_len) == 0;
            return str_val < other.str_val;
        case TYPE_TIMESTAMP:
            return str_val < other.str_val; // 这里比较字符串
        case TYPE_DATE:
            return str_val < other.str_val; // 这里比较字符串
        case TYPE_TIME:
            return str_val < other.str_val; // 这里比较字符串
        case TYPE_YEAR:
            return str_val < other.str_val; // 这里比较字符串
        default:
            throw InternalError("Unknown value type");
        }
    }
    bool operator>(const Value &other) const
    {
        if (type != other.type)
        {
            throw IncompatibleTypeError(coltype2str(type), coltype2str(other.type));
        }
        switch (type)
        {
        case TYPE_INT:
            return int_val > other.int_val;
        case TYPE_FLOAT:
            return float_val > other.float_val;
        case TYPE_STRING:
            return str_val > other.str_val;
        case TYPE_TIMESTAMP:
            return str_val > other.str_val; // 这里比较字符串
        case TYPE_DATE:
            return str_val > other.str_val; // 这里比较字符串
        case TYPE_TIME:
            return str_val > other.str_val; // 这里比较字符串
        case TYPE_YEAR:
            return str_val > other.str_val; // 这里比较字符串
        default:
            throw InternalError("Unknown value type");
        }
    }
    bool operator<=(const Value &other) const
    {
        return !(*this > other);
    }
    bool operator>=(const Value &other) const
    {
        return !(*this < other);
    }
};

/**
 * OP_EQ: 等于 (Equal) 操作符，相当于 =
 * OP_NE: 不等于 (Not Equal) 操作符，相当于 != 或 <>
 * OP_LT: 小于 (Less Than) 操作符，相当于 <
 * OP_GT: 大于 (Greater Than) 操作符，相当于 >
 * OP_LE: 小于等于 (Less than or Equal) 操作符，相当于 <=
 * OP_GE: 大于等于 (Greater than or Equal) 操作符，相当于 >=
 */
enum CompOp
{
    OP_EQ,
    OP_NE,
    OP_LT,
    OP_GT,
    OP_LE,
    OP_GE
};
struct ColMeta;

/**
 * 这个是条件表达式
 */
struct Condition : public Expr
{
    TabCol lhs_col;  // left-hand side column，左边的元素只能为属性
    CompOp op;       // comparison operator
    bool is_rhs_val; // true if right-hand side is a value (not a column)，右边可能是属性也可能是常量值
    TabCol rhs_col;  // right-hand side column，如果右边是属性的话，这里存储属性信息
    Value rhs_val;   // right-hand side value，如果右边是常量值的话，这里存储常量值信息

    // HP：这里放表的元信息的迭代器，用来保存并查询Meta信息，不直接存Meta是因为Meta可能会被修改，而且比较大
    std::vector<ColMeta>::const_iterator lhs_colmeta_iter;
    // HP：这里放表的元信息的迭代器，用来保存并查询Meta信息，不直接存Meta是因为Meta可能会被修改，而且比较大
    std::vector<ColMeta>::const_iterator rhs_colmeta_iter;

    bool check(const Value &lhs_val, const Value &rhs_val) const
    {
        if (lhs_val.type != rhs_val.type)
        {
            // 如果类型不一致，直接返回false
            throw IncompatibleTypeError(coltype2str(lhs_val.type), coltype2str(rhs_val.type));
        }
        switch (op)
        {
        case OP_EQ:
            return lhs_val == rhs_val;
        case OP_NE:
            return lhs_val != rhs_val;
        case OP_LT:
            return lhs_val < rhs_val;
        case OP_GT:
            return lhs_val > rhs_val;
        case OP_LE:
            return lhs_val <= rhs_val;
        case OP_GE:
            return lhs_val >= rhs_val;
        default:
            throw InternalError("Unknown comparison operator");
        }
        return false; // 不应该到这
    }
};

// update 的set 值
struct SetClause
{
    TabCol lhs;
    std::shared_ptr<Expr> rhs;
};

struct ArithExpr : public Expr
{
    std::shared_ptr<Expr> left;
    std::shared_ptr<Expr> right;
    ArithOp op;
    // 封装函数如何得到结果

    // 根据表的所有meta，获取set右边需要的下标
    void get_col_metas(std::vector<int> &col_metas_idx, std::vector<ColMeta> cols)
    {
        // 先遍历左边
        if (auto tab_col = std::dynamic_pointer_cast<TabCol>(left))
        {
            int i = 0;
            for (auto &col : cols)
            {
                // 如果set的列在索引中
                if (col.tab_name == tab_col->tab_name && col.name == tab_col->col_name)
                {
                    col_metas_idx.push_back(i);
                    break; // 找到一个就可以了
                }
                i++;
            }
        }
        else if (auto val = std::dynamic_pointer_cast<Value>(left))
        {
            // donothing
        }
        else if (auto arithExpr = std::dynamic_pointer_cast<ArithExpr>(left))
        {
            arithExpr->get_col_metas(col_metas_idx, cols);
        }

        // 再遍历右边
        if (auto tab_col = std::dynamic_pointer_cast<TabCol>(right))
        {
            int i = 0;
            for (auto &col : cols)
            {
                // 如果set的列在索引中
                if (col.tab_name == tab_col->tab_name && col.name == tab_col->col_name)
                {
                    col_metas_idx.push_back(i);
                    break; // 找到一个就可以了
                }
                i++;
            }
        }
        else if (auto val = std::dynamic_pointer_cast<Value>(right))
        {
            // donothing
        }
        else if (auto arithExpr = std::dynamic_pointer_cast<ArithExpr>(right))
        {
            arithExpr->get_col_metas(col_metas_idx, cols);
        }
    }
};

// 获得这个expr的值,递归
Value get_value(std::shared_ptr<Expr> expr, std::vector<int> &col_metas_idx, const std::vector<ColMeta> &cols, RmRecord &record, int &i)
{
    Value res_val;
    if (auto tab_col = std::dynamic_pointer_cast<TabCol>(expr))
    {
        // 如果是属性
        if (tab_col->aggr == ast::AggregationType::NO_AGGR)
        {
            if (expr->type == TYPE_INT)
            {
                int offset = cols[col_metas_idx[i]].offset;
                memcpy(&res_val.int_val, record.data + offset, sizeof(int));
                res_val.type = TYPE_INT;
                res_val.is_null = false; // 默认不为NULL
                res_val.init_raw(sizeof(int)); // 初始化raw
                i++;
                return res_val;
            }
            else if (expr->type == TYPE_FLOAT)
            {
                int offset = cols[col_metas_idx[i]].offset;
                memcpy(&res_val.float_val, record.data + offset, sizeof(float));
                res_val.type = TYPE_FLOAT;
                res_val.is_null = false; // 默认不为NULL
                res_val.init_raw(sizeof(float)); // 初始化raw
                i++;
                return res_val;
            }
            // else if (expr->type == TYPE_STRING)//先不支持
            // {
            //     int offset = cols[col_metas_idx[i]].offset;
            //     int len = cols[col_metas_idx[i]].len;
            //     memcpy(res_val.str_val.data(), record.data + offset, len);
            //     res_val.type = TYPE_STRING;
            //     res_val.is_null = false; // 默认不为NULL
            //     res_val.init_raw(len); // 初始化raw
            //     i++;
            //     return res_val;
            // }
            else//暂时不考虑其他类型
            {
                throw IncompatibleTypeError(coltype2str(expr->type), coltype2str(cols[col_metas_idx[i]].type));
            }
        }
        else
        {
            // 如果有聚合函数，暂时不处理
            throw InternalError("Aggregation function not supported in ArithExpr");
        }
    }
    else if (auto val = std::dynamic_pointer_cast<Value>(expr))
    {
        return *val; // 如果是常量值，直接返回
    }
    else if (auto arithExpr = std::dynamic_pointer_cast<ArithExpr>(expr))
    {
        Value left_val = get_value(arithExpr->left, col_metas_idx, cols, record, i);
        Value right_val = get_value(arithExpr->right, col_metas_idx, cols, record, i);
        if (arithExpr->op == ArithOp::ARITH_OP_ADD)
        {
            if (left_val.type == TYPE_INT && right_val.type == TYPE_INT)
            {
                res_val.set_int(left_val.int_val + right_val.int_val);
                res_val.init_raw(sizeof(int)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.float_val + right_val.float_val);
                res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_INT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.int_val + right_val.float_val);
                res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_INT)
            {
                res_val.set_float(left_val.float_val + right_val.int_val);
                res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else
            {
                throw IncompatibleTypeError(coltype2str(left_val.type), coltype2str(right_val.type));
            }
            return res_val; // 返回结果值
        }
        else if (arithExpr->op == ArithOp::ARITH_OP_SUB){
            if (left_val.type == TYPE_INT && right_val.type == TYPE_INT)
            {
                res_val.set_int(left_val.int_val - right_val.int_val);
                res_val.init_raw(sizeof(int)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.float_val - right_val.float_val);
                res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_INT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.int_val - right_val.float_val);
                res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_INT)
            {
                res_val.set_float(left_val.float_val - right_val.int_val);
                res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else
            {
                throw IncompatibleTypeError(coltype2str(left_val.type), coltype2str(right_val.type));
            }
            return res_val; // 返回结果值
        }
        else if(arithExpr->op == ArithOp::ARITH_OP_MUL){
            if (left_val.type == TYPE_INT && right_val.type == TYPE_INT)
            {
                res_val.set_int(left_val.int_val * right_val.int_val);
                res_val.init_raw(sizeof(int)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.float_val * right_val.float_val);
                res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_INT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.int_val * right_val.float_val);
                res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_INT)
            {
                res_val.set_float(left_val.float_val * right_val.int_val);
                res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else
            {
                throw IncompatibleTypeError(coltype2str(left_val.type), coltype2str(right_val.type));
            }
            return res_val; // 返回结果值
        }
        else if (arithExpr->op == ArithOp::ARITH_OP_DIV){
            if (right_val.is_null_value() || (right_val.type == TYPE_INT && right_val.int_val == 0) || (right_val.type == TYPE_FLOAT && right_val.float_val == 0.0f))
            {
                throw InternalError("Division by zero is not allowed");
            }
            
            if (left_val.type == TYPE_INT && right_val.type == TYPE_INT)
            {
                res_val.set_int(left_val.int_val / right_val.int_val);
                res_val.init_raw(sizeof(int)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.float_val / right_val.float_val);
                right_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_INT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.int_val / right_val.float_val);
                res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_INT)
            {
                right_val.set_float(left_val.float_val / right_val.int_val);
            }
            return res_val; // 返回结果值
        }
    
    }
}