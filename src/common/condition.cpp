/**
 * 新加文件--HP小帅
 * 这个文件定义了对条件类的相关函数实现
 */

#include "condition.h"
#include "system/sm_meta.h" // 添加这一行，引入 ColMeta 的完整定义
#include <cmath>
#include <climits>
//
/**
 * @description: 根据列类型和偏移量构建值
 * @param col_type 列类型
 * @param offset 在记录里的偏移量
 * @param rec 记录指针
 * @param len 数据的长度
 */
Value build_value(ColType col_type, int offset, const std::unique_ptr<RmRecord> &rec, int len)
{
    Value val;
    switch (col_type)
    {
    case ColType::TYPE_INT:
    {
        int int_val = *(int *)(uintptr_t)(rec->data + offset);
        if (int_val == INT_MIN)
        {
            val.set_null(TYPE_INT);
        }
        else
        {
            val.set_int(int_val);
        }
        break;
    }
    case ColType::TYPE_FLOAT:
    {
        float float_val = *(float *)(uintptr_t)(rec->data + offset);
        if (std::isnan(float_val))
        {
            val.set_null(TYPE_FLOAT);
        }
        else
        {
            val.set_float(float_val);
        }
        break;
    }
    case ColType::TYPE_STRING:
    {
        std::string str((char *)(rec->data + offset), len);
        // 去掉末尾的'\0'
        str.resize(std::min(str.find('\0'), (size_t)len));
        val.set_str(str);
        break;
    }
    case ColType::TYPE_TIMESTAMP:
    {
        // 这里假设时间戳是以字符串形式存储的
        std::string timestamp_str((char *)(rec->data + offset), len);
        timestamp_str.resize(std::min(timestamp_str.find('\0'), (size_t)len));
        val.set_timestamp(timestamp_str);
        break;
    }
    case ColType::TYPE_DATE:
    {
        // 这里假设日期是以字符串形式存储的
        std::string date_str((char *)(rec->data + offset), len);
        date_str.resize(std::min(date_str.find('\0'), (size_t)len));
        val.set_date(date_str);
        break;
    }
    case ColType::TYPE_TIME:
    {
        // 这里假设时间是以字符串形式存储的
        std::string time_str((char *)(rec->data + offset), len);
        time_str.resize(std::min(time_str.find('\0'), (size_t)len));
        val.set_time(time_str);
        break;
    }
    case ColType::TYPE_YEAR:
    {
        // 这里假设年份是以字符串形式存储的
        std::string year_str((char *)(rec->data + offset), len);
        year_str.resize(std::min(year_str.find('\0'), (size_t)len));
        val.set_year(year_str);
        break;
    }
    default:
        break;
    }
    return val;
}

bool check_Condition(Condition &cond, std::unique_ptr<RmRecord> &record)
{
    // TODO
    auto &lhs_colmeta_iter = cond.lhs_colmeta_iter;
    Value lhs_val = build_value(lhs_colmeta_iter->type, lhs_colmeta_iter->offset, record, lhs_colmeta_iter->len);

    // Value rhs_val;
    // 如果右边是常量值
    if (cond.is_rhs_val)
    {
        // rhs_val = cond.rhs_val;
        // 强制转换
        if (cond.rhs_val.type != lhs_colmeta_iter->type)
        {
            cond.rhs_val.tocast(lhs_colmeta_iter->type);
            cond.rhs_val.init_raw(lhs_colmeta_iter->len);
        }
        return cond.check(lhs_val, cond.rhs_val);
    }
    // 如果右边是属性列
    else
    {
        
        auto &rhs_colmeta_iter = cond.rhs_colmeta_iter;
        Value rhs_val = build_value(rhs_colmeta_iter->type, rhs_colmeta_iter->offset, record, rhs_colmeta_iter->len);
        return cond.check(lhs_val, rhs_val);
    }
    return false;
    // return cond.check(lhs_val, rhs_val);
}

bool check_Conditions(std::vector<Condition> &conds, std::unique_ptr<RmRecord> &record)
{
    for (auto &cond : conds)
    {
        if (!check_Condition(cond, record))
        {
            return false;
        }
    }
    return true;
}

bool check_Having_Condition(Condition cond, Value lhs_val)
{
    // Value rhs_val;
    // 如果右边是常量值
    if (cond.is_rhs_val)
    {
        // rhs_val = cond.rhs_val;
        // 强制转换
        if (cond.rhs_val.type != lhs_val.type)
        {
            cond.rhs_val.tocast(lhs_val.type);
        }
    }
    // 如果右边是属性列
    else
    {
        throw InternalError("Right-hand side of HAVING condition must be a value, not a column.");
    }

    return cond.check(lhs_val, cond.rhs_val);
}
