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

#include <cerrno>
#include <cstring>
#include <string>
#include <vector>

class RMDBError : public std::exception
{
public:
    RMDBError() : _msg("Error: ") {}

    RMDBError(const std::string &msg) : _msg("Error: " + msg) {}

    const char *what() const noexcept override { return _msg.c_str(); }

    int get_msg_len() { return _msg.length(); }

    std::string _msg;
};

class InternalError : public RMDBError
{
public:
    InternalError(const std::string &msg) : RMDBError(msg) {}
};

// PF errors
class UnixError : public RMDBError
{
public:
    UnixError() : RMDBError(strerror(errno)) {}
};

class FileNotOpenError : public RMDBError
{
public:
    FileNotOpenError(int fd) : RMDBError("Invalid file descriptor: " + std::to_string(fd)) {}
};

class FileNotClosedError : public RMDBError
{
public:
    FileNotClosedError(const std::string &filename) : RMDBError("File is opened: " + filename) {}
};

class FileExistsError : public RMDBError
{
public:
    FileExistsError(const std::string &filename) : RMDBError("File already exists: " + filename) {}
};

class FileNotFoundError : public RMDBError
{
public:
    FileNotFoundError(const std::string &filename) : RMDBError("File not found: " + filename) {}
};

// RM errors
class RecordNotFoundError : public RMDBError
{
public:
    RecordNotFoundError(int page_no, int slot_no)
        : RMDBError("Record not found: (" + std::to_string(page_no) + "," + std::to_string(slot_no) + ")") {}
};

class InvalidRecordSizeError : public RMDBError
{
public:
    InvalidRecordSizeError(int record_size) : RMDBError("Invalid record size: " + std::to_string(record_size)) {}
};

// IX errors
class InvalidColLengthError : public RMDBError
{
public:
    InvalidColLengthError(int col_len) : RMDBError("Invalid column length: " + std::to_string(col_len)) {}
};

class IndexEntryNotFoundError : public RMDBError
{
public:
    IndexEntryNotFoundError() : RMDBError("Index entry not found") {}
};

// 不满足唯一性约束的错误
class IndexDuplicateKeyError : public RMDBError
{
public:
    IndexDuplicateKeyError() : RMDBError("Index duplicate key") {}
};

// SM errors
class DatabaseNotFoundError : public RMDBError
{
public:
    DatabaseNotFoundError(const std::string &db_name) : RMDBError("Database not found: " + db_name) {}
};

class DatabaseExistsError : public RMDBError
{
public:
    DatabaseExistsError(const std::string &db_name) : RMDBError("Database already exists: " + db_name) {}
};

class TableNotFoundError : public RMDBError
{
public:
    TableNotFoundError(const std::string &tab_name) : RMDBError("Table not found: " + tab_name) {}
};

class TableExistsError : public RMDBError
{
public:
    TableExistsError(const std::string &tab_name) : RMDBError("Table already exists: " + tab_name) {}
};

class ColumnNotFoundError : public RMDBError
{
public:
    ColumnNotFoundError(const std::string &col_name) : RMDBError("Column not found: " + col_name) {}
};

class IndexNotFoundError : public RMDBError
{
public:
    IndexNotFoundError(const std::string &tab_name, const std::vector<std::string> &col_names)
    {
        _msg += "Index not found: " + tab_name + ".(";
        for (size_t i = 0; i < col_names.size(); ++i)
        {
            if (i > 0)
                _msg += ", ";
            _msg += col_names[i];
        }
        _msg += ")";
    }
};

class IndexExistsError : public RMDBError
{
public:
    IndexExistsError(const std::string &tab_name, const std::vector<std::string> &col_names)
    {
        _msg += "Index already exists: " + tab_name + ".(";
        for (size_t i = 0; i < col_names.size(); ++i)
        {
            if (i > 0)
                _msg += ", ";
            _msg += col_names[i];
        }
        _msg += ")";
    }
};

// QL errors
class InvalidValueCountError : public RMDBError
{
public:
    InvalidValueCountError() : RMDBError("Invalid value count") {}
};

class StringOverflowError : public RMDBError
{
public:
    StringOverflowError() : RMDBError("String is too long") {}
};

class IncompatibleTypeError : public RMDBError
{
public:
    IncompatibleTypeError(const std::string &lhs, const std::string &rhs)
        : RMDBError("Incompatible type error: lhs " + lhs + ", rhs " + rhs) {}
};

class AmbiguousColumnError : public RMDBError
{
public:
    AmbiguousColumnError(const std::string &col_name) : RMDBError("Ambiguous column: " + col_name) {}
};

class PageNotExistError : public RMDBError
{
public:
    PageNotExistError(const std::string &table_name, int page_no)
        : RMDBError("Page " + std::to_string(page_no) + " in table " + table_name + "not exits") {}
};

class IndexOutOfRangeException:public RMDBError
{
public:
    IndexOutOfRangeException(const std::string &msg) : RMDBError(msg) {}
};

class TransactionNotFoundError:public RMDBError
{
public:
    TransactionNotFoundError(const std::string &msg) : RMDBError(msg) {}
};

/**
 * 基础错误类
RMDBError: 所有错误的基类，继承自std::exception
InternalError: 表示数据库内部的一般性错误

文件系统错误 (PF - Page File)
UnixError: 封装Unix/Linux系统调用错误，使用errno
FileNotOpenError: 尝试操作未打开的文件
FileNotClosedError: 尝试对已打开的文件执行某些操作（如删除）
FileExistsError: 尝试创建已存在的文件
FileNotFoundError: 尝试访问不存在的文件

记录管理错误 (RM - Record Management)
RecordNotFoundError: 记录不存在
InvalidRecordSizeError: 记录大小无效

索引错误 (IX - Index)
InvalidColLengthError: 列长度无效
IndexEntryNotFoundError: 索引条目不存在

系统管理错误 (SM - System Management)
DatabaseNotFoundError/ExistsError: 数据库不存在/已存在
TableNotFoundError/ExistsError: 表不存在/已存在
ColumnNotFoundError: 列不存在
IndexNotFoundError/ExistsError: 索引不存在/已存在

查询语言错误 (QL - Query Language)
InvalidValueCountError: 值数量不正确
StringOverflowError: 字符串过长
IncompatibleTypeError: 类型不兼容
AmbiguousColumnError: 列名引用不明确

页面错误
PageNotExistError: 页面不存在
 */