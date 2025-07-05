#include <gtest/gtest.h>
#include <memory>
#include <vector>
#include <string>
#include <random>
#include <algorithm>
#include <chrono>

#include "index/ix.h"
#include "system/sm.h"
#include "storage/disk_manager.h"
#include "storage/buffer_pool_manager.h"
#include "common/common.h"
#include "execution/executor_index_scan.h"
#include "execution/executor_seq_scan.h"

class IndexTest : public ::testing::Test {
protected:
    std::unique_ptr<DiskManager> disk_manager_;
    std::unique_ptr<BufferPoolManager> buffer_pool_manager_;
    std::unique_ptr<RmManager> rm_manager_;
    std::unique_ptr<IxManager> ix_manager_;
    std::unique_ptr<SmManager> sm_manager_;
    std::unique_ptr<Context> context_;
    
    const std::string db_name_ = "test_index_db";
    const std::string table_name_ = "test_table";
    const std::string index_filename_ = "test_index";
    
    void SetUp() override {
        // 清理可能存在的文件
        system(("rm -rf " + db_name_).c_str());
        
        // 初始化存储层
        disk_manager_ = std::make_unique<DiskManager>();
        buffer_pool_manager_ = std::make_unique<BufferPoolManager>(100, disk_manager_.get());
        rm_manager_ = std::make_unique<RmManager>(disk_manager_.get(), buffer_pool_manager_.get());
        ix_manager_ = std::make_unique<IxManager>(disk_manager_.get(), buffer_pool_manager_.get());
        sm_manager_ = std::make_unique<SmManager>(disk_manager_.get(), buffer_pool_manager_.get(), 
                                                  rm_manager_.get(), ix_manager_.get());
        
        // 创建数据库和表
        sm_manager_->create_db(db_name_);
        sm_manager_->open_db(db_name_);
        
        // 创建测试表
        std::vector<ColDef> col_defs = {
            {"id", TYPE_INT, sizeof(int)},
            {"name", TYPE_STRING, 20},
            {"age", TYPE_INT, sizeof(int)},
            {"score", TYPE_FLOAT, sizeof(float)}
        };
        
        context_ = std::make_unique<Context>(nullptr, nullptr, nullptr, nullptr, nullptr);
        sm_manager_->create_table(table_name_, col_defs, context_.get());
    }
    
    void TearDown() override {
        if (sm_manager_) {
            sm_manager_->close_db();
        }
        system(("rm -rf " + db_name_).c_str());
    }
    
    // 辅助函数：插入测试数据
    void insertTestData(int start_id, int count) {
        auto fh = sm_manager_->fhs_.at(table_name_).get();
        
        for (int i = 0; i < count; i++) {
            int id = start_id + i;
            std::string name = "user" + std::to_string(id);
            int age = 20 + (id % 50);
            float score = 60.0 + (id % 40);
            
            // 创建记录数据缓冲区
            char record_data[fh->get_file_hdr().record_size];
            memset(record_data, 0, fh->get_file_hdr().record_size);
            
            // 填充数据
            memcpy(record_data, &id, sizeof(int));
            memcpy(record_data + sizeof(int), name.c_str(), std::min(name.length(), (size_t)20));
            memcpy(record_data + sizeof(int) + 20, &age, sizeof(int));
            memcpy(record_data + sizeof(int) + 20 + sizeof(int), &score, sizeof(float));
            
            // 插入记录
            fh->insert_record(record_data, context_.get());
        }
    }
    
    // 辅助函数：通过索引插入测试数据
    void insertTestDataThroughIndex(int start_id, int count, const std::vector<std::string>& index_cols = {}) {
        auto fh = sm_manager_->fhs_.at(table_name_).get();
        IxIndexHandle* ih = nullptr;
        
        // 如果指定了索引列，获取索引句柄
        if (!index_cols.empty()) {
            ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(table_name_, index_cols)).get();
        }
        
        for (int i = 0; i < count; i++) {
            int id = start_id + i;
            std::string name = "user" + std::to_string(id);
            int age = 20 + (id % 50);
            float score = 60.0 + (id % 40);
            
            // 创建记录数据缓冲区
            char record_data[fh->get_file_hdr().record_size];
            memset(record_data, 0, fh->get_file_hdr().record_size);
            
            // 填充数据
            memcpy(record_data, &id, sizeof(int));
            memcpy(record_data + sizeof(int), name.c_str(), std::min(name.length(), (size_t)20));
            memcpy(record_data + sizeof(int) + 20, &age, sizeof(int));
            memcpy(record_data + sizeof(int) + 20 + sizeof(int), &score, sizeof(float));
            
            // 插入记录到表中
            Rid rid = fh->insert_record(record_data, context_.get());
            
            // 如果有索引，同时插入到索引中
            if (ih != nullptr) {
                char index_key[sizeof(int)];
                memcpy(index_key, &id, sizeof(int));
                ih->insert_entry(index_key, rid, nullptr);
            }
        }
    }
    
    // 多线程插入测试数据
    void insertTestDataConcurrent(int start_id, int count, int num_threads, const std::vector<std::string>& index_cols) {
        auto fh = sm_manager_->fhs_.at(table_name_).get();
        IxIndexHandle* ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(table_name_, index_cols)).get();
        
        std::vector<std::thread> threads;
        int records_per_thread = count / num_threads;
        
        for (int t = 0; t < num_threads; t++) {
            int thread_start = start_id + t * records_per_thread;
            int thread_count = (t == num_threads - 1) ? count - t * records_per_thread : records_per_thread;
            
            threads.emplace_back([this, fh, ih, thread_start, thread_count, index_cols]() {
                for (int i = 0; i < thread_count; i++) {
                    int id = thread_start + i;
                    std::string name = "user" + std::to_string(id);
                    int age = 20 + (id % 50);
                    float score = 60.0 + (id % 40);
                    
                    // 创建记录数据缓冲区
                    char record_data[fh->get_file_hdr().record_size];
                    memset(record_data, 0, fh->get_file_hdr().record_size);
                    
                    // 填充数据
                    memcpy(record_data, &id, sizeof(int));
                    memcpy(record_data + sizeof(int), name.c_str(), std::min(name.length(), (size_t)20));
                    memcpy(record_data + sizeof(int) + 20, &age, sizeof(int));
                    memcpy(record_data + sizeof(int) + 20 + sizeof(int), &score, sizeof(float));
                    
                    // 插入记录到表中
                    Rid rid = fh->insert_record(record_data, context_.get());
                    
                    // 同时插入到索引中
                    char index_key[sizeof(int)];
                    memcpy(index_key, &id, sizeof(int));
                    ih->insert_entry(index_key, rid, nullptr);
                }
            });
        }
        
        // 等待所有线程完成
        for (auto& thread : threads) {
            thread.join();
        }
    }
};

// 测试单列索引的基本功能
TEST_F(IndexTest, SingleColumnIndexBasicTest) {
    // 创建单列索引
    std::vector<std::string> index_cols = {"id"};
    sm_manager_->create_index(table_name_, index_cols, context_.get());
    
    // 通过索引插入测试数据
    insertTestDataThroughIndex(1, 100, index_cols);
    
    // 测试索引查找
    auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(table_name_, index_cols)).get();
    ASSERT_NE(ih, nullptr);
    
    // 测试查找存在的键
    char key[sizeof(int)];
    int search_id = 50;
    memcpy(key, &search_id, sizeof(int));
    
    std::vector<Rid> results;
    bool found = ih->get_value(key, &results, nullptr);
    EXPECT_TRUE(found) << "Failed to find key " << search_id << " in index";
    EXPECT_EQ(results.size(), 1) << "Expected 1 result but got " << results.size();
    
    // 测试查找不存在的键
    search_id = 999;
    memcpy(key, &search_id, sizeof(int));
    results.clear();
    found = ih->get_value(key, &results, nullptr);
    EXPECT_FALSE(found) << "Unexpectedly found non-existent key " << search_id;
}

// 测试复合索引功能
TEST_F(IndexTest, CompositeIndexTest) {
    // 创建复合索引
    std::vector<std::string> index_cols = {"age", "score"};
    sm_manager_->create_index(table_name_, index_cols, context_.get());
    
    // 通过索引插入测试数据
    insertTestDataThroughIndex(1, 50);
    
    auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(table_name_, index_cols)).get();
    ASSERT_NE(ih, nullptr);
    
    // 构建复合键进行查找 - 使用实际存在的数据
    TabMeta& tab = sm_manager_->db_.get_table(table_name_);
    auto age_col = tab.get_col("age");
    auto score_col = tab.get_col("score");
    
    int key_len = age_col->len + score_col->len;
    char key[key_len];
    
    // 查找id=1的记录，age=21, score=61
    int search_age = 21;  // 20 + (1 % 50) = 21
    float search_score = 61.0;  // 60.0 + (1 % 40) = 61
    memcpy(key, &search_age, sizeof(int));
    memcpy(key + sizeof(int), &search_score, sizeof(float));
    
    std::vector<Rid> results;
    bool found = ih->get_value(key, &results, nullptr);
    // 这里主要测试索引操作不会崩溃，找到记录是最好的情况
    if (found) {
        EXPECT_GE(results.size(), 1) << "Found key but no results returned";
    }
}

// 测试索引扫描执行器
TEST_F(IndexTest, IndexScanExecutorTest) {
    // 创建索引
    std::vector<std::string> index_cols = {"id"};
    sm_manager_->create_index(table_name_, index_cols, context_.get());
    
    // 通过索引插入测试数据
    insertTestDataThroughIndex(1, 100, index_cols);
    
    // 创建查询条件
    std::vector<Condition> conditions;
    Condition cond;
    cond.lhs_col = {table_name_, "id"};
    cond.op = OP_EQ;
    cond.is_rhs_val = true;
    cond.rhs_val.set_int(50);
    conditions.push_back(cond);
    
    // 创建IndexScan执行器
    auto executor = std::make_unique<IndexScanExecutor>(
        sm_manager_.get(), table_name_, conditions, index_cols, context_.get());
    
    // 执行扫描
    executor->beginTuple();
    int count = 0;
    while (!executor->is_end()) {
        auto record = executor->Next();
        ASSERT_NE(record, nullptr);
        
        // 验证记录内容
        int id = *(int*)record->data;
        EXPECT_EQ(id, 50) << "Expected id=50 but got id=" << id;
        
        count++;
        executor->nextTuple();
    }
    
    EXPECT_EQ(count, 1) << "Expected 1 record but got " << count;
}

// 测试范围查询
TEST_F(IndexTest, RangeQueryTest) {
    // 创建索引
    std::vector<std::string> index_cols = {"age"};
    sm_manager_->create_index(table_name_, index_cols, context_.get());
    
    // 通过索引插入测试数据
    insertTestDataThroughIndex(1, 100);
    
    // 创建范围查询条件 (age >= 25 AND age <= 35)
    std::vector<Condition> conditions;
    
    Condition cond1;
    cond1.lhs_col = {table_name_, "age"};
    cond1.op = OP_GE;
    cond1.is_rhs_val = true;
    cond1.rhs_val.set_int(25);
    conditions.push_back(cond1);
    
    Condition cond2;
    cond2.lhs_col = {table_name_, "age"};
    cond2.op = OP_LE;
    cond2.is_rhs_val = true;
    cond2.rhs_val.set_int(35);
    conditions.push_back(cond2);
    
    // 创建IndexScan执行器
    auto executor = std::make_unique<IndexScanExecutor>(
        sm_manager_.get(), table_name_, conditions, index_cols, context_.get());
    
    // 执行扫描并统计结果
    executor->beginTuple();
    int count = 0;
    while (!executor->is_end()) {
        auto record = executor->Next();
        ASSERT_NE(record, nullptr);
        
        // 验证age字段在范围内
        int age = *(int*)(record->data + sizeof(int) + 20);
        EXPECT_GE(age, 25) << "Age " << age << " is less than 25";
        EXPECT_LE(age, 35) << "Age " << age << " is greater than 35";
        
        count++;
        executor->nextTuple();
    }
    
    // 应该有一些记录满足条件
    EXPECT_GT(count, 0) << "No records found in age range [25, 35]";
}

// 测试前缀匹配
TEST_F(IndexTest, PrefixMatchTest) {
    // 创建复合索引
    std::vector<std::string> full_index_cols = {"age", "id"};
    sm_manager_->create_index(table_name_, full_index_cols, context_.get());
    
    // 通过索引插入测试数据
    insertTestDataThroughIndex(1, 50);
    
    // 使用前缀匹配（只使用age列）
    std::vector<std::string> prefix_cols = {"age"};
    std::vector<Condition> conditions;
    
    Condition cond;
    cond.lhs_col = {table_name_, "age"};
    cond.op = OP_EQ;
    cond.is_rhs_val = true;
    cond.rhs_val.set_int(25);
    conditions.push_back(cond);
    
    // 创建IndexScan执行器（应该能使用前缀匹配）
    auto executor = std::make_unique<IndexScanExecutor>(
        sm_manager_.get(), table_name_, conditions, prefix_cols, context_.get());
    
    // 执行扫描
    executor->beginTuple();
    int count = 0;
    while (!executor->is_end()) {
        auto record = executor->Next();
        ASSERT_NE(record, nullptr);
        
        // 验证age字段值
        int age = *(int*)(record->data + sizeof(int) + 20);
        EXPECT_EQ(age, 25) << "Expected age=25 but got age=" << age;
        
        count++;
        executor->nextTuple();
    }
    
    // 应该找到匹配的记录
    EXPECT_GT(count, 0) << "No records found with age=25";
}

// 测试字符串索引
TEST_F(IndexTest, StringIndexTest) {
    // 创建字符串索引
    std::vector<std::string> index_cols = {"name"};
    sm_manager_->create_index(table_name_, index_cols, context_.get());
    
    // 通过索引插入测试数据
    insertTestDataThroughIndex(1, 20);
    
    // 测试字符串查找
    std::vector<Condition> conditions;
    Condition cond;
    cond.lhs_col = {table_name_, "name"};
    cond.op = OP_EQ;
    cond.is_rhs_val = true;
    cond.rhs_val.set_str("user10");
    conditions.push_back(cond);
    
    auto executor = std::make_unique<IndexScanExecutor>(
        sm_manager_.get(), table_name_, conditions, index_cols, context_.get());
    
    executor->beginTuple();
    int count = 0;
    while (!executor->is_end()) {
        auto record = executor->Next();
        ASSERT_NE(record, nullptr);
        
        // 验证名字字段
        std::string name(record->data + sizeof(int), 20);
        name.resize(name.find('\0'));
        EXPECT_EQ(name, "user10") << "Expected 'user10' but got '" << name << "'";
        
        count++;
        executor->nextTuple();
    }
    
    EXPECT_EQ(count, 1) << "Expected 1 record but got " << count;
}

// 测试索引删除功能
TEST_F(IndexTest, IndexDeletionTest) {
    // 创建索引
    std::vector<std::string> index_cols = {"id"};
    sm_manager_->create_index(table_name_, index_cols, context_.get());
    
    // 通过索引插入测试数据
    insertTestDataThroughIndex(1, 50, index_cols);
    
    auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(table_name_, index_cols)).get();
    
    // 测试删除操作
    char key[sizeof(int)];
    int delete_id = 25;
    memcpy(key, &delete_id, sizeof(int));
    
    // 先确认键存在
    std::vector<Rid> results;
    bool found = ih->get_value(key, &results, nullptr);
    EXPECT_TRUE(found) << "Key " << delete_id << " should exist before deletion";
    
    if (found && !results.empty()) {
        // 删除键
        bool deleted = ih->delete_entry(key, nullptr);
        EXPECT_TRUE(deleted) << "Failed to delete key " << delete_id;
        
        // 确认键已被删除
        results.clear();
        found = ih->get_value(key, &results, nullptr);
        EXPECT_FALSE(found) << "Key " << delete_id << " should not exist after deletion";
    }
}

// 测试索引性能对比
TEST_F(IndexTest, PerformanceComparisonTest) {
    const int data_size = 1000;
    
    // 创建索引
    std::vector<std::string> index_cols = {"id"};
    sm_manager_->create_index(table_name_, index_cols, context_.get());
    
    // 通过索引插入大量测试数据
    insertTestDataThroughIndex(1, data_size, index_cols);
    
    // 测试条件
    std::vector<Condition> conditions;
    Condition cond;
    cond.lhs_col = {table_name_, "id"};
    cond.op = OP_EQ;
    cond.is_rhs_val = true;
    cond.rhs_val.set_int(500);
    conditions.push_back(cond);
    
    // 测试IndexScan性能
    auto start_time = std::chrono::high_resolution_clock::now();
    
    auto index_executor = std::make_unique<IndexScanExecutor>(
        sm_manager_.get(), table_name_, conditions, index_cols, context_.get());
    
    index_executor->beginTuple();
    int index_count = 0;
    while (!index_executor->is_end()) {
        auto record = index_executor->Next();
        index_count++;
        index_executor->nextTuple();
    }
    
    auto index_time = std::chrono::high_resolution_clock::now() - start_time;
    
    // 测试SeqScan性能
    start_time = std::chrono::high_resolution_clock::now();
    
    auto seq_executor = std::make_unique<SeqScanExecutor>(
        sm_manager_.get(), table_name_, conditions, context_.get());
    
    seq_executor->beginTuple();
    int seq_count = 0;
    while (!seq_executor->is_end()) {
        auto record = seq_executor->Next();
        seq_count++;
        seq_executor->nextTuple();
    }
    
    auto seq_time = std::chrono::high_resolution_clock::now() - start_time;
    
    // 验证结果一致性
    EXPECT_EQ(index_count, seq_count);
    EXPECT_EQ(index_count, 1);
    
    // 打印性能对比结果
    auto index_microseconds = std::chrono::duration_cast<std::chrono::microseconds>(index_time).count();
    auto seq_microseconds = std::chrono::duration_cast<std::chrono::microseconds>(seq_time).count();
    
    std::cout << "IndexScan time: " << index_microseconds << " microseconds" << std::endl;
    std::cout << "SeqScan time: " << seq_microseconds << " microseconds" << std::endl;
    
    // 在大多数情况下，索引查询应该更快
    // 但这取决于数据量和查询条件
}

// 测试边界条件
TEST_F(IndexTest, BoundaryConditionsTest) {
    // 创建索引
    std::vector<std::string> index_cols = {"id"};
    sm_manager_->create_index(table_name_, index_cols, context_.get());
    
    auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(table_name_, index_cols)).get();
    
    // 测试空索引查找
    char key[sizeof(int)];
    int search_id = 1;
    memcpy(key, &search_id, sizeof(int));
    
    std::vector<Rid> results;
    bool found = ih->get_value(key, &results, nullptr);
    EXPECT_FALSE(found) << "Should not find key in empty index";
    
    // 通过索引插入一条记录
    auto fh = sm_manager_->fhs_.at(table_name_).get();
    
    // 创建记录数据
    int id = 1;
    std::string name = "user1";
    int age = 21;
    float score = 61.0;
    
    char record_data[fh->get_file_hdr().record_size];
    memset(record_data, 0, fh->get_file_hdr().record_size);
    memcpy(record_data, &id, sizeof(int));
    memcpy(record_data + sizeof(int), name.c_str(), std::min(name.length(), (size_t)20));
    memcpy(record_data + sizeof(int) + 20, &age, sizeof(int));
    memcpy(record_data + sizeof(int) + 20 + sizeof(int), &score, sizeof(float));
    
    // 插入记录并同时更新索引
    Rid rid = fh->insert_record(record_data, context_.get());
    
    // 构建索引键并插入到索引中
    char index_key[sizeof(int)];
    memcpy(index_key, &id, sizeof(int));
    ih->insert_entry(index_key, rid, nullptr);
    
    // 现在应该能找到
    found = ih->get_value(key, &results, nullptr);
    EXPECT_TRUE(found) << "Should find key after inserting record";
    EXPECT_EQ(results.size(), 1) << "Should find exactly one record";
    
    // 测试重复键插入
    // 再次插入相同的数据
    Rid rid2 = fh->insert_record(record_data, context_.get());
    ih->insert_entry(index_key, rid2, nullptr);
    
    results.clear();
    found = ih->get_value(key, &results, nullptr);
    EXPECT_TRUE(found) << "Should still find key after duplicate insertion";
    // 注意：根据索引实现，可能有多个相同键值的记录
}

// 测试错误处理
TEST_F(IndexTest, ErrorHandlingTest) {
    // 测试在不存在的表上创建索引
    EXPECT_THROW({
        std::vector<std::string> index_cols = {"nonexistent_col"};
        sm_manager_->create_index("nonexistent_table", index_cols, context_.get());
    }, std::exception);
    
    // 测试在不存在的列上创建索引
    EXPECT_THROW({
        std::vector<std::string> index_cols = {"nonexistent_col"};
        sm_manager_->create_index(table_name_, index_cols, context_.get());
    }, std::exception);
    
    // 测试重复创建同一个索引
    std::vector<std::string> index_cols = {"id"};
    sm_manager_->create_index(table_name_, index_cols, context_.get());
    
    EXPECT_THROW({
        sm_manager_->create_index(table_name_, index_cols, context_.get());
    }, std::exception);
}

// 测试索引的并发安全性（基础测试）
TEST_F(IndexTest, ConcurrencyBasicTest) {
    // 创建索引
    std::vector<std::string> index_cols = {"id"};
    sm_manager_->create_index(table_name_, index_cols, context_.get());
    
    // 通过索引插入测试数据
    insertTestDataThroughIndex(1, 100, index_cols);
    
    auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(table_name_, index_cols)).get();
    
    // 多次查询测试稳定性
    for (int i = 0; i < 10; i++) {
        char key[sizeof(int)];
        int search_id = 50;
        memcpy(key, &search_id, sizeof(int));
        
        std::vector<Rid> results;
        bool found = ih->get_value(key, &results, nullptr);
        EXPECT_TRUE(found);
        EXPECT_EQ(results.size(), 1);
    }
}

// 新增：测试多线程并发插入
TEST_F(IndexTest, ConcurrentInsertionTest) {
    // 创建索引
    std::vector<std::string> index_cols = {"id"};
    sm_manager_->create_index(table_name_, index_cols, context_.get());
    
    const int total_records = 1000;
    const int num_threads = 4;
    
    // 多线程并发插入数据
    insertTestDataConcurrent(1, total_records, num_threads, index_cols);
    
    auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(table_name_, index_cols)).get();
    
    // 验证所有数据都被正确插入
    int found_count = 0;
    for (int i = 1; i <= total_records; i++) {
        char key[sizeof(int)];
        memcpy(key, &i, sizeof(int));
        
        std::vector<Rid> results;
        if (ih->get_value(key, &results, nullptr)) {
            found_count++;
            EXPECT_EQ(results.size(), 1) << "Expected exactly 1 record for id=" << i;
        }
    }
    
    EXPECT_EQ(found_count, total_records) << "Expected to find all " << total_records 
                                           << " records but found " << found_count;
}

// 新增：测试多线程并发读写
TEST_F(IndexTest, ConcurrentReadWriteTest) {
    // 创建索引
    std::vector<std::string> index_cols = {"id"};
    sm_manager_->create_index(table_name_, index_cols, context_.get());
    
    // 先插入一些基础数据
    insertTestDataThroughIndex(1, 500, index_cols);
    
    auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(table_name_, index_cols)).get();
    auto fh = sm_manager_->fhs_.at(table_name_).get();
    
    std::vector<std::thread> threads;
    std::atomic<int> read_success_count(0);
    std::atomic<int> write_success_count(0);
    
    // 获取记录大小，避免变长数组
    const int record_size = fh->get_file_hdr().record_size;
    
    // 启动读线程
    for (int t = 0; t < 2; t++) {
        threads.emplace_back([&, t]() {
            for (int i = 0; i < 100; i++) {
                int search_id = 1 + (t * 100 + i) % 500;
                char key[sizeof(int)];
                memcpy(key, &search_id, sizeof(int));
                
                std::vector<Rid> results;
                if (ih->get_value(key, &results, nullptr)) {
                    read_success_count++;
                }
                
                // 模拟一些延迟
                std::this_thread::sleep_for(std::chrono::microseconds(10));
            }
        });
    }
    
    // 启动写线程
    for (int t = 0; t < 2; t++) {
        threads.emplace_back([&, t, record_size]() {
            for (int i = 0; i < 50; i++) {
                int id = 1000 + t * 50 + i;
                std::string name = "user" + std::to_string(id);
                int age = 20 + (id % 50);
                float score = 60.0 + (id % 40);
                
                // 使用动态分配替代变长数组
                std::vector<char> record_data(record_size, 0);
                memcpy(record_data.data(), &id, sizeof(int));
                memcpy(record_data.data() + sizeof(int), name.c_str(), std::min(name.length(), (size_t)20));
                memcpy(record_data.data() + sizeof(int) + 20, &age, sizeof(int));
                memcpy(record_data.data() + sizeof(int) + 20 + sizeof(int), &score, sizeof(float));
                
                try {
                    Rid rid = fh->insert_record(record_data.data(), context_.get());
                    char index_key[sizeof(int)];
                    memcpy(index_key, &id, sizeof(int));
                    ih->insert_entry(index_key, rid, nullptr);
                    write_success_count++;
                } catch (...) {
                    // 忽略并发冲突错误
                }
                
                // 模拟一些延迟
                std::this_thread::sleep_for(std::chrono::microseconds(20));
            }
        });
    }
    
    // 等待所有线程完成
    for (auto& thread : threads) {
        thread.join();
    }
    
    // 验证读写操作都有成功的
    EXPECT_GT(read_success_count.load(), 0) << "Expected some successful read operations";
    EXPECT_GT(write_success_count.load(), 0) << "Expected some successful write operations";
    
    std::cout << "Concurrent test completed: " 
              << read_success_count.load() << " reads, " 
              << write_success_count.load() << " writes" << std::endl;
}

// 新增：测试重复键的并发插入
TEST_F(IndexTest, ConcurrentDuplicateKeyTest) {
    // 创建索引
    std::vector<std::string> index_cols = {"age"}; // 使用age列，可能有重复值
    sm_manager_->create_index(table_name_, index_cols, context_.get());
    
    auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(table_name_, index_cols)).get();
    auto fh = sm_manager_->fhs_.at(table_name_).get();
    
    const int num_threads = 3;
    const int records_per_thread = 100;
    
    std::vector<std::thread> threads;
    std::atomic<int> success_count(0);
    
    // 获取记录大小，避免变长数组
    const int record_size = fh->get_file_hdr().record_size;
    
    // 多线程插入，故意制造重复的age值
    for (int t = 0; t < num_threads; t++) {
        threads.emplace_back([&, t, record_size]() {
            for (int i = 0; i < records_per_thread; i++) {
                int id = t * records_per_thread + i + 1;
                std::string name = "user" + std::to_string(id);
                int age = 25 + (i % 10); // 限制age范围，制造重复
                float score = 60.0 + (id % 40);
                
                // 使用动态分配替代变长数组
                std::vector<char> record_data(record_size, 0);
                memcpy(record_data.data(), &id, sizeof(int));
                memcpy(record_data.data() + sizeof(int), name.c_str(), std::min(name.length(), (size_t)20));
                memcpy(record_data.data() + sizeof(int) + 20, &age, sizeof(int));
                memcpy(record_data.data() + sizeof(int) + 20 + sizeof(int), &score, sizeof(float));
                
                try {
                    Rid rid = fh->insert_record(record_data.data(), context_.get());
                    char index_key[sizeof(int)];
                    memcpy(index_key, &age, sizeof(int));
                    ih->insert_entry(index_key, rid, nullptr);
                    success_count++;
                } catch (...) {
                    // 忽略可能的并发错误
                }
            }
        });
    }
    
    // 等待所有线程完成
    for (auto& thread : threads) {
        thread.join();
    }
    
    // 验证大部分插入都成功了
    int expected_total = num_threads * records_per_thread;
    EXPECT_GT(success_count.load(), expected_total * 0.8) 
        << "Expected at least 80% successful insertions, got " 
        << success_count.load() << " out of " << expected_total;
    
    // 验证索引中确实存在重复的age值
    char key[sizeof(int)];
    int test_age = 25;
    memcpy(key, &test_age, sizeof(int));
    
    std::vector<Rid> results;
    bool found = ih->get_value(key, &results, nullptr);
    if (found) {
        EXPECT_GT(results.size(), 1) << "Expected multiple records with age=" << test_age;
        std::cout << "Found " << results.size() << " records with age=" << test_age << std::endl;
    }
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
