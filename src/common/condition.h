/**
 * 这个文件定义了对条件类的相关函数实现
 */

#pragma once

#include <cassert>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "common.h"

bool checkCondition(Condition cond, std::unique_ptr<RmRecord>& record)
{
    record->
}

auto checkConditions(std::vector<Condition>  conds, std::unique_ptr<RmRecord>& record) -> bool
{
    for(auto &cond : conds){
        if(!checkCondition(cond, record)){
            return false;
        }
    }
    return true;
}

