/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

/*--------- 可放在 sm_manager.cpp 顶部，一劳永逸 ---------*/
#if __has_include(<charconv>)          &&  \
    defined(__cpp_lib_to_chars)        &&  \
    (__cpp_lib_to_chars >= 201611L)
#include <charconv>
#define HAS_STD_FROM_CHARS 1
#else
#include <cstdlib> // strtol / strtoll
#define HAS_STD_FROM_CHARS 0
#endif

#include "sm_manager.h"

#include <sys/stat.h>
#include <unistd.h>

#include <fstream>

#include "index/ix.h"
#include "record/rm.h"
#include "record_printer.h"

#include "csv.h" // fast-cpp-csv-parser
#include <cstdlib>
#include <memory>
#include <vector>

/**
 * @description: 判断是否为一个文件夹
 * @return {bool} 返回是否为一个文件夹
 * @param {string&} db_name 数据库文件名称，与文件夹同名
 */
bool SmManager::is_dir(const std::string &db_name)
{
    struct stat st;
    return stat(db_name.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

/**
 * @description: 创建数据库，所有的数据库相关文件都放在数据库同名文件夹下
 * @param {string&} db_name 数据库名称
 */
void SmManager::create_db(const std::string &db_name)
{
    if (is_dir(db_name))
    {
        throw DatabaseExistsError(db_name);
    }
    // 为数据库创建一个子目录
    std::string cmd = "mkdir " + db_name;
    if (system(cmd.c_str()) < 0)
    { // 创建一个名为db_name的目录
        throw UnixError();
    }
    if (chdir(db_name.c_str()) < 0)
    { // 进入名为db_name的目录
        throw UnixError();
    }
    // 创建系统目录
    DbMeta *new_db = new DbMeta();
    new_db->name_ = db_name;

    // 注意，此处ofstream会在当前目录创建(如果没有此文件先创建)和打开一个名为DB_META_NAME的文件
    std::ofstream ofs(DB_META_NAME);

    // 将new_db中的信息，按照定义好的operator<<操作符，写入到ofs打开的DB_META_NAME文件中
    ofs << *new_db; // 注意：此处重载了操作符<<

    delete new_db;

    // 创建日志文件
    disk_manager_->create_file(LOG_FILE_NAME);

    // 回到根目录
    if (chdir("..") < 0)
    {
        throw UnixError();
    }
}

/**
 * @description: 删除数据库，同时需要清空相关文件以及数据库同名文件夹
 * @param {string&} db_name 数据库名称，与文件夹同名
 */
void SmManager::drop_db(const std::string &db_name)
{
    if (!is_dir(db_name))
    {
        throw DatabaseNotFoundError(db_name);
    }
    std::string cmd = "rm -r " + db_name;
    if (system(cmd.c_str()) < 0)
    {
        throw UnixError();
    }
}

/**
 * @description: 打开数据库，找到数据库对应的文件夹，并加载数据库元数据和相关文件
 * @param {string&} db_name 数据库名称，与文件夹同名
 */
void SmManager::open_db(const std::string &db_name)
{
    if (!is_dir(db_name))
    {
        create_db(db_name);
    }
    if (chdir(db_name.c_str()) < 0)
        throw UnixError();
    std::ifstream ifs(DB_META_NAME);
    ifs >> db_;
    for (auto &relation : db_.tabs_)
    {
        fhs_.emplace(relation.first, rm_manager_->open_file(relation.first));
        for (auto &idxs : relation.second.indexes)
            ihs_.emplace(ix_manager_->get_index_name(relation.first, idxs.cols), ix_manager_->open_index(relation.first, idxs.cols));
    }
}

/**
 * @description: 把数据库相关的元数据刷入磁盘中
 */
void SmManager::flush_meta()
{
    // 默认清空文件
    std::ofstream ofs(DB_META_NAME);
    ofs << db_;
}

/**
 * @description: 关闭数据库并把数据落盘
 */
void SmManager::close_db()
{
    flush_meta();
    for (auto &rm : fhs_)
        rm_manager_->close_file(rm.second.get());
    for (auto &ix : ihs_)
        ix_manager_->close_index(ix.second.get());
    fhs_.clear(), ihs_.clear();
    if (chdir("..") < 0)
        throw UnixError();
}

/**
 * @description: 显示所有的表,通过测试需要将其结果写入到output.txt,详情看题目文档
 * @param {Context*} context
 */
void SmManager::show_tables(Context *context)
{
    std::fstream outfile;
    outfile.open("output.txt", std::ios::out | std::ios::app);
    outfile << "| Tables |\n";
    RecordPrinter printer(1);
    printer.print_separator(context);
    printer.print_record({"Tables"}, context);
    printer.print_separator(context);
    for (auto &entry : db_.tabs_)
    {
        auto &tab = entry.second;
        printer.print_record({tab.name}, context);
        outfile << "| " << tab.name << " |\n";
    }
    printer.print_separator(context);
    outfile.close();
}

/**
 * @description: 显示表的元数据
 * @param {string&} tab_name 表名称
 * @param {Context*} context
 */
void SmManager::desc_table(const std::string &tab_name, Context *context)
{
    TabMeta &tab = db_.get_table(tab_name);

    std::vector<std::string> captions = {"Field", "Type", "Index"};
    RecordPrinter printer(captions.size());
    // Print header
    printer.print_separator(context);
    printer.print_record(captions, context);
    printer.print_separator(context);
    // Print fields
    for (auto &col : tab.cols)
    {
        std::vector<std::string> field_info = {col.name, coltype2str(col.type), col.index ? "YES" : "NO"};
        printer.print_record(field_info, context);
    }
    // Print footer
    printer.print_separator(context);
}

/**
 * @description: 创建表
 * @param {string&} tab_name 表的名称
 * @param {vector<ColDef>&} col_defs 表的字段
 * @param {Context*} context
 */
void SmManager::create_table(const std::string &tab_name, const std::vector<ColDef> &col_defs, Context *context)
{
    if (db_.is_table(tab_name))
    {
        throw TableExistsError(tab_name);
    }
    // Create table meta
    int curr_offset = 0;
    TabMeta tab;
    tab.name = tab_name;
    for (auto &col_def : col_defs)
    {
        ColMeta col = {.tab_name = tab_name,
                       .name = col_def.name,
                       .type = col_def.type,
                       .len = col_def.len,
                       .offset = curr_offset,
                       .index = false};
        curr_offset += col_def.len;
        tab.cols.push_back(col);
    }
    // Create & open record file
    int record_size = curr_offset; // record_size就是col meta所占的大小（表的元数据也是以记录的形式进行存储的）
    rm_manager_->create_file(tab_name, record_size);
    db_.tabs_[tab_name] = tab;
    // fhs_[tab_name] = rm_manager_->open_file(tab_name);
    fhs_.emplace(tab_name, rm_manager_->open_file(tab_name));

    flush_meta();
}

/**
 * @description: 删除表
 * @param {string&} tab_name 表的名称
 * @param {Context*} context
 */
void SmManager::drop_table(const std::string &tab_name, Context *context)
{
    if (!db_.is_table(tab_name))
    {
        throw TableNotFoundError(tab_name);
    }
    auto &rmfilehander = this->fhs_[tab_name];
    buffer_pool_manager_->flush_all_pages(rmfilehander->GetFd());
    auto indexs = this->db_.get_table(tab_name).indexes;
    for (auto index : indexs)
        drop_index(tab_name, index.cols, context);
    rmfilehander->delete_all_pages();
    rm_manager_->close_file(rmfilehander.get());
    rm_manager_->destroy_file(tab_name);
    db_.tabs_.erase(tab_name);
    fhs_.erase(tab_name);
    flush_meta();
}

/**
 * @description: 创建索引
 * @param {string&} tab_name 表的名称
 * @param {vector<string>&} col_names 索引包含的字段名称
 * @param {Context*} context
 */
void SmManager::create_index(const std::string &tab_name, const std::vector<std::string> &col_names, Context *context)
{
    // 获取表的元数据
    TabMeta &tab = db_.get_table(tab_name);
    // 如果本来就存在这个索引了，返回错误
    if (ix_manager_->exists(tab_name, col_names))
        throw IndexExistsError(tab_name, col_names);

    std::vector<ColMeta> cols(col_names.size());
    // 记录每个字段的偏移量
    std::vector<int> col_idx(col_names.size());

    int col_tot_len = 0;
    for (size_t i = 0; i < col_names.size(); ++i)
    {
        auto col = tab.get_col(col_names[i]);
        cols[i] = *col;
        col_tot_len += col->len;
        col_idx[i] = col->offset;
    }
    // 到索引管理器里面创建索引
    ix_manager_->create_index(tab_name, cols);
    // 索引句柄
    auto index_handle = ix_manager_->open_index(tab_name, cols);
    tab.indexes.push_back({tab_name, col_tot_len, (int)cols.size(), cols});
    ihs_.emplace(ix_manager_->get_index_name(tab_name, col_names), std::move(index_handle));
    flush_meta();
    auto rm_handle = fhs_.at(tab_name).get();
    char *key = new char[col_tot_len];

    auto ih = ihs_.at(ix_manager_->get_index_name(tab_name, cols)).get();

    // 把原本的数据全部构造键值插入索引树中
    RmScan rm_scan(rm_handle);
    while (!rm_scan.is_end())
    {
        auto record = rm_handle->get_record(rm_scan.rid(), context);
        if (!record)
        {
            rm_scan.next();
            continue;
        }
        int offset = 0;
        for (size_t i = 0; i < cols.size(); ++i)
        {
            memcpy(key + offset, record.get()->data + cols[i].offset, cols[i].len);
            offset += cols[i].len;
        }
        std::vector<Rid> tmp_result;
        if (ih->get_value(key, &tmp_result, context == nullptr ? nullptr : context->txn_))
        {
            ihs_.erase(ix_manager_->get_index_name(tab_name, cols));
            ix_manager_->destroy_index(tab_name, cols);
            throw RMDBError("Index duplicate key error");
        }
        ih->insert_entry(key, rm_scan.rid(), context == nullptr ? nullptr : context->txn_);

        rm_scan.next();
    }
    // tab.indexes.push_back(IndexMeta{tab_name, col_tot_len, (int)cols.size(), cols});
    // ihs_.emplace(ix_manager_->get_index_name(tab_name, col_names), std::move(index_handle));
    delete[] key;
}

/**
 * @description: 删除索引
 * @param {string&} tab_name 表名称
 * @param {vector<string>&} col_names 索引包含的字段名称
 * @param {Context*} context
 */
void SmManager::drop_index(const std::string &tab_name, const std::vector<std::string> &col_names, Context *context)
{
    if (!ix_manager_->exists(tab_name, col_names))
    {
        throw IndexNotFoundError(tab_name, col_names);
    }
    auto index_name = ix_manager_->get_index_name(tab_name, col_names);
    TabMeta &tab = db_.get_table(tab_name);
    auto index_meta = tab.get_index_meta(col_names);
    tab.indexes.erase(index_meta);
    ix_manager_->close_index(ihs_.at(index_name).get());
    auto index = ihs_.find(index_name);
    // index->second->delete();
    // IxIndexHandle *index_handle = ihs_.at(index_name).get();
    ix_manager_->destroy_index(tab_name, col_names);
    ihs_.erase(index);
    flush_meta();
}

/**
 * @description: 删除索引
 * @param {string&} tab_name 表名称
 * @param {vector<ColMeta>&} 索引包含的字段元数据
 * @param {Context*} context
 */
void SmManager::drop_index(const std::string &tab_name, const std::vector<ColMeta> &cols, Context *context)
{
    std::vector<std::string> col_names;
    for (auto &col : cols)
        col_names.push_back(col.name);
    drop_index(tab_name, col_names, context);
}

void SmManager::show_index(const std::string &tab_name, Context *context)
{
    TabMeta &tab = db_.get_table(tab_name);
    if (tab.indexes.empty())
        return;
    std::fstream outfile;
    outfile.open("output.txt", std::ios::out | std::ios::app);
    RecordPrinter printer(3);
    printer.print_separator(context);
    for (auto &index : tab.indexes)
    {
        std::string col_str = "(";
        for (auto &col : index.cols)
        {
            col_str += col.name + ",";
        }
        col_str.pop_back();
        col_str += ")";
        printer.print_record({tab_name, "unique", col_str}, context);
        outfile << "| " << tab.name << " | unique | " << col_str << " |\n";
        printer.print_separator(context);
    }
    outfile.close();
}

/**
 * @description: 获取表的基数（行数）
 * @param {string&} tab_name 表名
 * @return {size_t} 表的行数
 */
size_t SmManager::get_table_cardinality(const std::string &tab_name)
{
    if (!db_.is_table(tab_name))
    {
        throw TableNotFoundError(tab_name);
    }

    auto fh = fhs_.at(tab_name).get();
    size_t total_records = 0;

    // 遍历所有页面统计记录数
    for (int page_no = 1; page_no < fh->get_file_hdr().num_pages; page_no++)
    {
        try
        {
            auto page_handle = fh->fetch_page_handle(page_no);
            total_records += page_handle.page_hdr->num_records;
            buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
        }
        catch (...)
        {
            // 页面不存在或其他错误，跳过
            continue;
        }
    }

    return total_records;
}

/**
 * @brief 回滚一条写操作，根据写操作类型分发到对应的回滚函数
 * @param record 写操作记录
 * @param context 上下文，包含事务等信息
 */
void SmManager::rollback(WriteRecord *record, Context *context)
{
    switch (record->GetWriteType())
    {
    case WType::INSERT_TUPLE:
        rollback_insert(record->GetTableName(), record->GetRid(), context);
        break;
    case WType::DELETE_TUPLE:
        rollback_delete(record->GetTableName(), record->GetRid(), record->GetRecord(), context);
        break;
    case WType::UPDATE_TUPLE:
        rollback_update(record->GetTableName(), record->GetRid(), record->GetRecord(), context);
        break;
    default:
        throw RMDBError("Invalid rollback type");
    }
}

/**
 * @brief 回滚插入操作：删除表和索引中的对应记录
 * @param table_name 表名
 * @param rid 记录ID
 * @param context 上下文
 */
void SmManager::rollback_insert(const std::string &table_name, Rid &rid, Context *context)
{
    auto file_handle = fhs_.at(table_name).get();
    auto inserted_record = file_handle->get_record(rid, context);
    if (!inserted_record)
        return;

    // 从所有相关索引中删除该记录
    for (auto &index_meta : db_.get_table(table_name).indexes)
    {
        auto index_name = ix_manager_->get_index_name(table_name, index_meta.cols);
        auto index_handle = ihs_.at(index_name).get();
        char *key_buf = new char[index_meta.col_tot_len];
        int key_offset = 0;
        for (int i = 0; i < index_meta.col_num; ++i)
        {
            memcpy(key_buf + key_offset, inserted_record->data + index_meta.cols[i].offset, index_meta.cols[i].len);
            key_offset += index_meta.cols[i].len;
        }
        index_handle->delete_entry(key_buf, context->txn_);
        delete[] key_buf;
    }
    // 从表中删除该记录
    file_handle->delete_record(rid, context);
    auto page_handle = file_handle->fetch_page_handle(rid.page_no);
    page_handle.page->set_page_lsn(context->txn_->get_prev_lsn());
    buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), true);
}

/**
 * @brief 回滚删除操作：恢复表和索引中的对应记录
 * @param table_name 表名
 * @param rid 记录ID
 * @param record 被删除的记录内容
 * @param context 上下文
 */
void SmManager::rollback_delete(const std::string &table_name, Rid &rid, RmRecord &record, Context *context)
{
    auto file_handle = fhs_.at(table_name).get();
    file_handle->insert_record(rid, record.data, context);

    auto page_handle = file_handle->fetch_page_handle(rid.page_no);
    page_handle.page->set_page_lsn(context->txn_->get_prev_lsn());
    buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), true);

    // 恢复所有相关索引
    for (auto &index_meta : db_.get_table(table_name).indexes)
    {
        auto index_name = ix_manager_->get_index_name(table_name, index_meta.cols);
        auto index_handle = ihs_.at(index_name).get();
        char *key_buf = new char[index_meta.col_tot_len];
        int key_offset = 0;
        for (int i = 0; i < index_meta.col_num; ++i)
        {
            memcpy(key_buf + key_offset, record.data + index_meta.cols[i].offset, index_meta.cols[i].len);
            key_offset += index_meta.cols[i].len;
        }
        auto insert_result = index_handle->insert_entry(key_buf, rid, context->txn_);
        if (insert_result == -1)
        {
            throw RMDBError("index entry not found");
        }
        delete[] key_buf;
    }
}

/**
 * @brief 回滚更新操作：恢复表和索引中的旧值
 * @param table_name 表名
 * @param rid 记录ID
 * @param record 更新前的旧记录内容
 * @param context 上下文
 */
void SmManager::rollback_update(const std::string &table_name, Rid &rid, RmRecord &record, Context *context)
{
    auto file_handle = fhs_.at(table_name).get();
    auto new_record = file_handle->get_record(rid, context);
    if (!new_record)
        return;

    // 恢复表中的旧值
    file_handle->update_record(rid, record.data, context);
    auto page_handle = file_handle->fetch_page_handle(rid.page_no);
    page_handle.page->set_page_lsn(context->txn_->get_prev_lsn());
    buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), true);

    // 恢复所有相关索引
    for (auto &index_meta : db_.get_table(table_name).indexes)
    {
        auto index_name = ix_manager_->get_index_name(table_name, index_meta.cols);
        auto index_handle = ihs_.at(index_name).get();
        char *old_key = new char[index_meta.col_tot_len];
        char *new_key = new char[index_meta.col_tot_len];
        int key_offset = 0;
        for (int i = 0; i < index_meta.col_num; ++i)
        {
            memcpy(old_key + key_offset, record.data + index_meta.cols[i].offset, index_meta.cols[i].len);
            memcpy(new_key + key_offset, new_record->data + index_meta.cols[i].offset, index_meta.cols[i].len);
            key_offset += index_meta.cols[i].len;
        }
        // 如果主键未变，无需操作索引
        if (memcmp(old_key, new_key, index_meta.col_tot_len) == 0)
        {
            delete[] old_key;
            delete[] new_key;
            continue;
        }
        // 恢复旧索引，删除新索引
        auto insert_result = index_handle->insert_entry(old_key, rid, context->txn_);
        if (insert_result == -1)
        {
            throw RMDBError("index entry not found");
        }
        index_handle->delete_entry(new_key, context->txn_);
        delete[] old_key;
        delete[] new_key;
    }
}

void SmManager::flush_database()
{
    // 刷新数据库元数据
    flush_meta();

    // 刷新所有表文件
    for (auto &entry : fhs_)
    {
        rm_manager_->close_file(entry.second.get());
        entry.second = rm_manager_->open_file(entry.first);
    }

    // 刷新所有索引文件
    for (auto &entry : ihs_)
    {
        ix_manager_->close_index(entry.second.get());
        std::string index_name = entry.first;
        auto pos = index_name.find_last_of('_');
        std::string table_name = index_name.substr(0, pos);
        std::vector<ColMeta> cols;
        for (auto &idx : db_.get_table(table_name).indexes)
        {
            if (ix_manager_->get_index_name(table_name, idx.cols) == index_name)
            {
                cols = idx.cols;
                break;
            }
        }
        entry.second = ix_manager_->open_index(table_name, cols);
    }
}

// void SmManager::load_table(const std::string &file_name, const std::string &tab_name)
// {
//     if (!db_.is_table(tab_name))
//     {
//         throw TableNotFoundError(tab_name);
//     }
//     std::ifstream csv_data(file_name, std::ios::in);
//     auto fh = fhs_[tab_name].get();
//     TabMeta &tab = db_.get_table(tab_name);
//     if (!csv_data.is_open())
//     {
//         throw InternalError("fail to open file");
//     }
//     std::string line;
//     std::string word;
//     getline(csv_data, line);
//     std::istringstream sin;
//     RmRecord rec(fh->get_file_hdr().record_size);
//     char *key = new char[tab.get_col_total_len()];
//     // std::unique_ptr<char[]> key(new char[tab.get_col_total_len()]);
//     auto &indexes = tab.indexes;
//     std::vector<IxIndexHandle *> ihs;
//     for (auto &index : indexes)
//     {
//         ihs.push_back(ihs_.at(ix_manager_->get_index_name(tab_name, index.cols)).get());
//     }
//     // 读取每一行数据
//     while (getline(csv_data, line))
//     {
//         sin.clear();
//         sin.str(line);
//         int curr = 0;
//         while (getline(sin, word, ','))
//         {
//             Value curr_value;
//             curr_value.set_str(word);
//             curr_value.tocast(tab.cols[curr].type);
//             auto &col = tab.cols[curr];
//             curr_value.init_raw(col.len);
//             memcpy(rec.data + col.offset, curr_value.raw->data, col.len);
//             curr++;
//         }
//         Rid rid = fh->insert_record(rec.data, nullptr);
//         // 插入索引
//         for (size_t i = 0; i < indexes.size(); ++i)
//         {
//             auto &index = indexes[i];
//             auto &ih = ihs[i];
//             int offset = 0;
//             for (size_t j = 0; j < (size_t)index.col_num; ++j)
//             {
//                 memcpy(key + offset, rec.data + index.cols[j].offset, index.cols[j].len);
//                 offset += index.cols[j].len;
//             }
//             bool success;
//             ih->insert_entry(key, rid, nullptr);
//         }
//     }
//     csv_data.close();
//     delete[] key;
// }

void SmManager::load_table(const std::string &file_name,
                           const std::string &tab_name, Context* context)
{
    int BATCH = 1000; // 每次读取的行数
    // std::vector<char *> buf_array; // 存放每条记录的缓冲指针
    // buf_array.reserve(BATCH);      // 用于存储读取的行数据
    char *buf_array[1000]; // 用于存储读取的行数据
    int count = 0; // 当前读取的行数
    /**************** 0. 基本校验 ****************/
    if (!db_.is_table(tab_name))
        throw TableNotFoundError(tab_name);

    auto fh = fhs_[tab_name].get();
    TabMeta &tab = db_.get_table(tab_name);

    /**************** 1. LineReader 构造 ****************/
    io::LineReader lr(file_name.c_str()); // 文件打不开将抛 io::error::can_not_open_file
    char *header = lr.next_line();        // 跳过首行 (列名)
    if (!header){
        for(int i = 0; i < BATCH; ++i)
            delete[] buf_array[i]; // 释放缓冲区
        return; // 空文件直接返回
    }
        

    /**************** 2. 预创建缓冲 ****************/
    int rec_size = fh->get_file_hdr().record_size;
    for(int i = 0; i < BATCH; ++i)
    {
        buf_array[i] = new char[rec_size]; // 每条记录的缓冲区
    }
    RmRecord rec(rec_size);

    // 按表最大索引键长度申请一次性缓冲
    std::unique_ptr<char[]> key(new char[tab.get_col_total_len()]);

    // 索引句柄缓存
    auto &indexes = tab.indexes;
    std::vector<IxIndexHandle *> ihs;
    ihs.reserve(indexes.size());
    for (auto &idx : indexes)
        ihs.push_back(
            ihs_.at(ix_manager_->get_index_name(tab_name, idx.cols)).get());
    

    /**************** 3. 主循环：逐行读取 ****************/
    while (char *line = lr.next_line())
    {
        char *p = line;
        char *start = line;
        int col_id = 0;

        /* -------- 3.1 逐字段解析 -------- */
        while (true)
        {
            if (*p == ',' || *p == '\0')
            {
                size_t len = static_cast<size_t>(p - start);
                const ColMeta &col = tab.cols[col_id];

                switch (col.type)
                {
                /* ---------- INT ---------- */
                case TYPE_INT:
                {
                    int v = 0;
#if HAS_STD_FROM_CHARS
                    std::from_chars(start, p, v);
#else
                    char saved = *p;
                    *p = '\0';
                    v = static_cast<int>(std::strtol(start, nullptr, 10));
                    *p = saved;
#endif
                    std::memcpy(rec.data + col.offset, &v, sizeof(int));
                    break;
                }

                /* ---------- FLOAT ---------- */
                case TYPE_FLOAT:
                {
                    float v = 0.f;
                    char saved = *p;
                    *p = '\0';
                    v = std::strtof(start, nullptr);
                    *p = saved;
                    std::memcpy(rec.data + col.offset, &v, sizeof(float));
                    break;
                }

                /* (如有 double)
                 * case TYPE_DOUBLE: { 类似写法, 使用 std::strtod … }
                 */

                /* === (3) CHAR / VARCHAR === */
                default:
                    std::memcpy(rec.data + col.offset,
                                start,
                                std::min(len, static_cast<size_t>(col.len)));
                    if (len < static_cast<size_t>(col.len))
                        std::memset(rec.data + col.offset + len,
                                    0,
                                    col.len - len);
                }

                ++col_id;
                if (*p == '\0')
                    break;     // 整行结束
                start = p + 1; // 下一个字段
            }
            ++p;
        }

        /* -------- 3.2 写入表文件 -------- */
        std::memcpy(buf_array[count], rec.data, rec_size);
        
        count++; // 增加计数器

        if (count == BATCH) // 达到缓冲区大小
        {
            std::vector<Rid> rid_array(count);
            
            // 批量插入记录

            rid_array = fh->batch_insert_record(buf_array, count, nullptr);

            /* -------- 更新索引 -------- */
            for (int k = 0; k < count; ++k)
            {
                Rid rid = rid_array[k];
                // 对每个索引进行更新
                for (size_t i = 0; i < indexes.size(); ++i)
                {
                    const auto &idx = indexes[i];
                    size_t off = 0;
                    for (size_t j = 0; j < idx.col_num; ++j)
                    {
                        const auto &c = idx.cols[j];
                        std::memcpy(key.get() + off,
                                    buf_array[k] + c.offset,
                                    c.len);
                        off += c.len;
                    }
                    ihs[i]->insert_entry(key.get(), rid, nullptr);
                }

            }

            count = 0; // 重置计数器
        }

    }
    
    // 处理剩余的记录
    if(count == 0){
        auto fh_file_hdr = fh->get_file_hdr();
        disk_manager_->write_page(fh->GetFd(), RM_FILE_HDR_PAGE, (char *)&fh_file_hdr, sizeof(fh_file_hdr));
        for(int i = 0; i < BATCH; ++i)
            delete[] buf_array[i]; // 释放缓冲区
        return;
    }


    std::vector<Rid> rid_array(count);
    rid_array = fh->batch_insert_record(buf_array, count, nullptr);

    /* -------- 更新索引 -------- */
    for (int k = 0; k < count; ++k)
    {
        Rid rid = rid_array[k];
        // 对每个索引进行更新
        for (size_t i = 0; i < indexes.size(); ++i)
        {
            const auto &idx = indexes[i];
            size_t off = 0;
            for (size_t j = 0; j < idx.col_num; ++j)
            {
                const auto &c = idx.cols[j];
                std::memcpy(key.get() + off,
                            buf_array[k] + c.offset,
                            c.len);
                off += c.len;
            }
            ihs[i]->insert_entry(key.get(), rid, nullptr);
        }
    }
    
    for (int i = 0; i < BATCH; ++i)
        delete[] buf_array[i]; // 释放其他缓冲区
    
    auto fh_file_hdr=fh->get_file_hdr();
    disk_manager_->write_page(fh->GetFd(), RM_FILE_HDR_PAGE, (char*)&fh_file_hdr, sizeof(fh_file_hdr));
}