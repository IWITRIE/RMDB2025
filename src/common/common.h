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

#include <cassert>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "defs.h"
#include "record/rm_defs.h"


struct TabCol {
    // 表名
    std::string tab_name;
    // 列名
    std::string col_name;
    //这里比的啥？？？HP疑问
    friend bool operator<(const TabCol &x, const TabCol &y) {
        return std::make_pair(x.tab_name, x.col_name) < std::make_pair(y.tab_name, y.col_name);
    }
};

struct Value {
    ColType type;  // type of value
    union {
        int int_val;      // int value
        float float_val;  // float value
    };
    std::string str_val;  // string value

    std::shared_ptr<RmRecord> raw;  // raw record buffer

    void set_int(int int_val_) {
        type = TYPE_INT;
        int_val = int_val_;
    }

    void set_float(float float_val_) {
        type = TYPE_FLOAT;
        float_val = float_val_;
    }

    void set_str(std::string str_val_) {
        type = TYPE_STRING;
        str_val = std::move(str_val_);
    }

    void init_raw(int len) {
        assert(raw == nullptr);
        raw = std::make_shared<RmRecord>(len);
        if (type == TYPE_INT) {
            assert(len == sizeof(int));
            *(int *)(raw->data) = int_val;
        } else if (type == TYPE_FLOAT) {
            assert(len == sizeof(float));
            *(float *)(raw->data) = float_val;
        } else if (type == TYPE_STRING) {
            if (len < (int)str_val.size()) {
                throw StringOverflowError();
            }
            memset(raw->data, 0, len);
            memcpy(raw->data, str_val.c_str(), str_val.size());
        }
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
enum CompOp { OP_EQ, OP_NE, OP_LT, OP_GT, OP_LE, OP_GE };


/**
 * 这个是条件表达式
 */
struct Condition {
    TabCol lhs_col;   // left-hand side column，左边的元素只能为属性
    CompOp op;        // comparison operator
    bool is_rhs_val;  // true if right-hand side is a value (not a column)，右边可能是属性也可能是常量值
    TabCol rhs_col;   // right-hand side column，如果右边是属性的话，这里存储属性信息
    Value rhs_val;    // right-hand side value，如果右边是常量值的话，这里存储常量值信息
};

struct SetClause {
    TabCol lhs;
    Value rhs;
};