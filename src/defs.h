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

#include <iostream>
#include <map>
#include <vector>

// 此处重载了<<操作符，在ColMeta中进行了调用
template <typename T, typename = typename std::enable_if<std::is_enum<T>::value, T>::type>
std::ostream &operator<<(std::ostream &os, const T &enum_val)
{
    os << static_cast<int>(enum_val);
    return os;
}

template <typename T, typename = typename std::enable_if<std::is_enum<T>::value, T>::type>
std::istream &operator>>(std::istream &is, T &enum_val)
{
    int int_val;
    is >> int_val;
    enum_val = static_cast<T>(int_val);
    return is;
}


struct Rid
{
    int page_no;
    int slot_no;
    
    Rid() : page_no(-1), slot_no(-1) {}
    Rid(int p, int s) : page_no(p), slot_no(s) {}

    friend bool operator==(const Rid &x, const Rid &y)
    {
        return x.page_no == y.page_no && x.slot_no == y.slot_no;
    }
    bool operator<(const Rid& rhs) const {
        return page_no < rhs.page_no || (page_no == rhs.page_no && slot_no < rhs.slot_no);
    }
    friend bool operator!=(const Rid &x, const Rid &y) { return !(x == y); }
};

namespace std
{
    template <>
    struct hash<Rid>
    {
        std::size_t operator()(const Rid &rid) const noexcept
        {
            return std::hash<int>()(rid.page_no) ^ (std::hash<int>()(rid.slot_no) << 1);
        }
    };
}

// 属性列的元信息，属于什么类型，现在只支持三种类型：INT, FLOAT, STRING
enum ColType
{
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_STRING,
    TYPE_TIMESTAMP,
    TYPE_DATE,
    TYPE_TIME,
    TYPE_YEAR,
    TYPE_BOOL,
    TYPE_UNKNOWN
};

// 打印ColType的字符串表示
inline std::string coltype2str(ColType type)
{
    std::map<ColType, std::string> m = {
        {TYPE_INT, "INT"},
        {TYPE_FLOAT, "FLOAT"},
        {TYPE_STRING, "STRING"},
        {TYPE_TIMESTAMP, "TIMESTAMP"},
        {TYPE_DATE, "DATE"},
        {TYPE_TIME, "TIME"},
        {TYPE_YEAR, "YEAR"},
        {TYPE_BOOL, "BOOL"},
        {TYPE_UNKNOWN, "UNKNOWN"}};
    return m.at(type);
}

class RecScan
{
public:
    virtual ~RecScan() = default;

    virtual void next() = 0;

    virtual bool is_end() const = 0;

    virtual Rid rid() const = 0;
    
    virtual std::vector<Rid> get_batch_rids() { return {}; } // 默认实现返回空的rids
    
    virtual int get_batch_num() const { return 0;} 
};
