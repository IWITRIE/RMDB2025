/**
 * 新加文件--HP小帅
 * 这个文件定义了对条件类的相关函数实现
 */

#pragma once

#include <cassert>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "common.h"

bool check_Condition(Condition cond, std::unique_ptr<RmRecord>& record);

bool check_Conditions(const std::vector<Condition> &conds, std::unique_ptr<RmRecord> &record);

bool check_Having_Condition(Condition cond, std::unique_ptr<RmRecord> &record);

bool check_Having_Conditions(const std::vector<Condition> &conds, std::unique_ptr<RmRecord> &record);
