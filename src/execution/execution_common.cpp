// execution_common.cpp
#include "execution_common.h"

// 获得这个expr的值,递归
Value get_expr_value(std::shared_ptr<Expr> expr, std::vector<int> &col_metas_idx, const std::vector<ColMeta> &cols, RmRecord &record, int &i)
{
    Value res_val;
    if (!expr)
    {
        throw InternalError("Expression is null");
    }
    if (auto tab_col = std::dynamic_pointer_cast<TabCol>(expr))
    {
        int offset = cols[col_metas_idx[i]].offset; // 获取列的偏移量
        if (tab_col->aggr != ast::NO_AGGR)          // 不支持聚合函数，目前是在set里面用
        {
            throw InternalError("Aggregate function cannot be used in expression");
        }
        if (offset < 0 || offset >= record.size) // 超出大小
        {
            throw InternalError("Column offset out of bounds: " + std::to_string(offset) + " for record size: " + std::to_string(record.size));
        }

        if (expr->type == TYPE_INT)
        {
            memcpy(&res_val.int_val, record.data + offset, sizeof(int));
            res_val.type = TYPE_INT;
            res_val.is_null = false; // 默认不为NULL
            // res_val.init_raw(sizeof(int)); // 初始化raw
            i++;
            return res_val;
        }
        else if (expr->type == TYPE_FLOAT)
        {
            memcpy(&res_val.float_val, record.data + offset, sizeof(float));
            res_val.type = TYPE_FLOAT;
            res_val.is_null = false; // 默认不为NULL
            // res_val.init_raw(sizeof(float)); // 初始化raw
            i++;
            return res_val;
        }
        else if (expr->type == TYPE_STRING) // 先不支持
        {
            int len = cols[col_metas_idx[i]].len;
            memcpy(res_val.str_val.data(), record.data + offset, len);
            res_val.type = TYPE_STRING;
            res_val.is_null = false; // 默认不为NULL
            // res_val.init_raw(len);   // 初始化raw
            i++;
            return res_val;
        }
        else if (expr->type == TYPE_UNKNOWN)
        {
            // 设置成当前列的类型
            expr->type = cols[col_metas_idx[i]].type;
            res_val = get_expr_value(expr, col_metas_idx, cols, record, i);
            // 因为在里层就加过了，这里就不加了
            // i++;
            return res_val;
        }
        else // 暂时不考虑其他类型
        {
            throw IncompatibleTypeError(coltype2str(expr->type), coltype2str(cols[col_metas_idx[i]].type));
        }
    }
    else if (auto val = std::dynamic_pointer_cast<Value>(expr))
    {
        res_val = val->get_value(); // 获取常量值
        return res_val;
    }
    else if (auto arithExpr = std::dynamic_pointer_cast<ArithExpr>(expr))
    {
        Value left_val = get_expr_value(arithExpr->left, col_metas_idx, cols, record, i);
        Value right_val = get_expr_value(arithExpr->right, col_metas_idx, cols, record, i);
        if (arithExpr->op == ast::ArithOp::ARITH_OP_ADD)
        {
            if (left_val.type == TYPE_INT && right_val.type == TYPE_INT)
            {
                res_val.set_int(left_val.int_val + right_val.int_val);
                // res_val.init_raw(sizeof(int)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.float_val + right_val.float_val);
                // res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_INT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.int_val + right_val.float_val);
                // res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_INT)
            {
                res_val.set_float(left_val.float_val + right_val.int_val);
                // res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else
            {
                throw IncompatibleTypeError(coltype2str(left_val.type), coltype2str(right_val.type));
            }
            return res_val; // 返回结果值
        }
        else if (arithExpr->op == ast::ArithOp::ARITH_OP_SUB)
        {
            if (left_val.type == TYPE_INT && right_val.type == TYPE_INT)
            {
                res_val.set_int(left_val.int_val - right_val.int_val);
                // res_val.init_raw(sizeof(int)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.float_val - right_val.float_val);
                // res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_INT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.int_val - right_val.float_val);
                // res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_INT)
            {
                res_val.set_float(left_val.float_val - right_val.int_val);
                // res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else
            {
                throw IncompatibleTypeError(coltype2str(left_val.type), coltype2str(right_val.type));
            }
            return res_val; // 返回结果值
        }
        else if (arithExpr->op == ast::ArithOp::ARITH_OP_MUL)
        {
            if (left_val.type == TYPE_INT && right_val.type == TYPE_INT)
            {
                res_val.set_int(left_val.int_val * right_val.int_val);
                // res_val.init_raw(sizeof(int)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.float_val * right_val.float_val);
                // res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_INT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.int_val * right_val.float_val);
                // res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_INT)
            {
                res_val.set_float(left_val.float_val * right_val.int_val);
                // res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else
            {
                throw IncompatibleTypeError(coltype2str(left_val.type), coltype2str(right_val.type));
            }
            return res_val; // 返回结果值
        }
        else if (arithExpr->op == ast::ArithOp::ARITH_OP_DIV)
        {
            if (right_val.is_null_value() || (right_val.type == TYPE_INT && right_val.int_val == 0) || (right_val.type == TYPE_FLOAT && right_val.float_val == 0.0f))
            {
                throw InternalError("Division by zero is not allowed");
            }

            if (left_val.type == TYPE_INT && right_val.type == TYPE_INT)
            {
                res_val.set_int(left_val.int_val / right_val.int_val);
                // res_val.init_raw(sizeof(int)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.float_val / right_val.float_val);
                // right_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_INT && right_val.type == TYPE_FLOAT)
            {
                res_val.set_float(left_val.int_val / right_val.float_val);
                // res_val.init_raw(sizeof(float)); // 初始化raw
            }
            else if (left_val.type == TYPE_FLOAT && right_val.type == TYPE_INT)
            {
                right_val.set_float(left_val.float_val / right_val.int_val);
            }
            return res_val; // 返回结果值
        }
    }
    return res_val; // 如果没有匹配到任何情况，返回空值
}

// 封装函数如何得到结果

// 根据表的所有meta，获取set右边需要的下标,TODO：HP：感觉这个递归能放在外面
void get_expr_col_metas(std::shared_ptr<Expr> expr, std::vector<int> &col_metas_idx, std::vector<ColMeta> cols)
{
    if (auto tab_col = std::dynamic_pointer_cast<TabCol>(expr))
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
    else if (auto val = std::dynamic_pointer_cast<Value>(expr))
    {
        // donothing
    }
    else if (auto arithExpr = std::dynamic_pointer_cast<ArithExpr>(expr))
    {
        // 先左后右
        get_expr_col_metas(arithExpr->left, col_metas_idx, cols);
        get_expr_col_metas(arithExpr->right, col_metas_idx, cols);
    }
    return;
}
