/**
 * 新加文件--HP小帅
 * 这个文件定义了对条件类的相关函数实现
 */
#include "condition.h"

bool check_Condition(Condition cond, std::unique_ptr<RmRecord> &record)
{
    // TODO
    return true;
}

auto check_Conditions(std::vector<Condition> conds, std::unique_ptr<RmRecord> &record) -> bool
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
