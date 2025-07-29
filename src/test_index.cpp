#include <gtest/gtest.h>
#include <memory>
#include <vector>
#include <string>
#include <random>
#include <algorithm>
#include <chrono>
#include <thread>

#include "index/ix_index_handle.h"
#include "storage/disk_manager.h"
#include "storage/buffer_pool_manager.h"
#include "system/sm_meta.h"

class BPlusTreeTest: public ::testing::Test {
protected:
    std::unique_ptr<DiskManager> disk_manager_;
    std::unique_ptr<BufferPoolManager> buffer_pool_manager_;
    std::unique_ptr<IxIndexHandle> index_handle_;
    std::string test_file_;
    int fd_;

    void SetUp() override {
        disk_manager_ = std::make_unique<DiskManager>();
        buffer_pool_manager_ = std::make_unique<BufferPoolManager>(10000, disk_manager_.get()); // 进一步增加缓冲池大小
        
        test_file_ = "test_index.idx";
        if (disk_manager_->is_file(test_file_)) {
            disk_manager_->destroy_file(test_file_);
        }
        disk_manager_->create_file(test_file_);
        fd_ = disk_manager_->open_file(test_file_);
        
        // 初始化索引文件头部
        int col_tot_len = 4; // int类型长度
        int btree_order = static_cast<int>((PAGE_SIZE - sizeof(IxPageHdr)) / (col_tot_len + sizeof(Rid)) - 1);
        
        IxFileHdr file_hdr(IX_NO_PAGE, IX_INIT_NUM_PAGES, IX_INIT_ROOT_PAGE,
                          1, col_tot_len, btree_order, (btree_order + 1) * col_tot_len,
                          IX_INIT_ROOT_PAGE, IX_INIT_ROOT_PAGE);
        file_hdr.col_types_.push_back(TYPE_INT);
        file_hdr.col_lens_.push_back(4);
        file_hdr.update_tot_len();
        
        // 创建足够大的缓冲区并写入文件头
        char hdr_buf[PAGE_SIZE] = {0};
        file_hdr.serialize(hdr_buf);
        disk_manager_->write_page(fd_, IX_FILE_HDR_PAGE, hdr_buf, PAGE_SIZE);
        
        // 创建叶子头页面
        char leaf_hdr_buf[PAGE_SIZE] = {0};
        disk_manager_->write_page(fd_, IX_LEAF_HEADER_PAGE, leaf_hdr_buf, PAGE_SIZE);
        
        // 创建根节点页面
        char root_buf[PAGE_SIZE] = {0};
        IxPageHdr* root_hdr = reinterpret_cast<IxPageHdr*>(root_buf);
        root_hdr->is_leaf = true;
        root_hdr->num_key = 0;
        root_hdr->parent = IX_NO_PAGE;
        root_hdr->prev_leaf = IX_NO_PAGE;
        root_hdr->next_leaf = IX_NO_PAGE;
        disk_manager_->write_page(fd_, IX_INIT_ROOT_PAGE, root_buf, PAGE_SIZE);
        
        // 现在创建索引句柄
        index_handle_ = std::make_unique<IxIndexHandle>(disk_manager_.get(), buffer_pool_manager_.get(), fd_);
    }
    
    void TearDown() override {
        index_handle_.reset();
        disk_manager_->close_file(fd_);
        disk_manager_->destroy_file(test_file_);
        buffer_pool_manager_.reset();
        disk_manager_.reset();
    }
};

// B+树基本插入和查找测试
TEST_F(BPlusTreeTest, BasicInsertAndFind) {
    // 插入单个键值对
    int key = 42;
    char key_data[4];
    memcpy(key_data, &key, sizeof(int));
    Rid rid = {1, 1};
    
    page_id_t page_no = index_handle_->insert_entry(key_data, rid, nullptr);
    EXPECT_NE(page_no, INVALID_PAGE_ID);
    
    // 查找插入的键
    std::vector<Rid> result;
    bool found = index_handle_->get_value(key_data, &result, nullptr);
    EXPECT_TRUE(found);
    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0].page_no, 1);
    EXPECT_EQ(result[0].slot_no, 1);
}

// B+树顺序插入测试
TEST_F(BPlusTreeTest, SequentialInsert) {
    const int num_keys = 100;
    
    // 顺序插入
    for (int i = 1; i <= num_keys; ++i) {
        char key_data[4];
        memcpy(key_data, &i, sizeof(int));
        Rid rid = {i, i};
        page_id_t page_no = index_handle_->insert_entry(key_data, rid, nullptr);
        EXPECT_NE(page_no, INVALID_PAGE_ID);
    }
    
    // 验证所有键都能找到
    for (int i = 1; i <= num_keys; ++i) {
        char key_data[4];
        memcpy(key_data, &i, sizeof(int));
        std::vector<Rid> result;
        bool found = index_handle_->get_value(key_data, &result, nullptr);
        EXPECT_TRUE(found) << "Key " << i << " not found";
        EXPECT_EQ(result[0].page_no, i);
        EXPECT_EQ(result[0].slot_no, i);
    }
}

// B+树随机插入测试
TEST_F(BPlusTreeTest, RandomInsert) {
    const int num_keys = 500;
    std::vector<int> keys;
    for (int i = 1; i <= num_keys; ++i) {
        keys.push_back(i);
    }
    
    // 随机打乱
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(keys.begin(), keys.end(), g);
    
    // 随机顺序插入
    for (int key : keys) {
        char key_data[4];
        memcpy(key_data, &key, sizeof(int));
        Rid rid = {key, key};
        page_id_t page_no = index_handle_->insert_entry(key_data, rid, nullptr);
        EXPECT_NE(page_no, INVALID_PAGE_ID);
    }
    
    // 验证所有键
    for (int i = 1; i <= num_keys; ++i) {
        char key_data[4];
        memcpy(key_data, &i, sizeof(int));
        std::vector<Rid> result;
        bool found = index_handle_->get_value(key_data, &result, nullptr);
        EXPECT_TRUE(found) << "Key " << i << " not found";
        EXPECT_EQ(result[0].page_no, i);
    }
}

// B+树删除测试
TEST_F(BPlusTreeTest, DeleteTest) {
    // 先插入数据
    for (int i = 1; i <= 50; ++i) {
        char key_data[4];
        memcpy(key_data, &i, sizeof(int));
        Rid rid = {i, i};
        index_handle_->insert_entry(key_data, rid, nullptr);
    }
    
    // 删除部分数据
    for (int i = 10; i <= 30; ++i) {
        char key_data[4];
        memcpy(key_data, &i, sizeof(int));
        bool deleted = index_handle_->delete_entry(key_data, nullptr);
        EXPECT_TRUE(deleted) << "Failed to delete key " << i;
    }
    
    // 验证删除结果
    for (int i = 1; i <= 50; ++i) {
        char key_data[4];
        memcpy(key_data, &i, sizeof(int));
        std::vector<Rid> result;
        bool found = index_handle_->get_value(key_data, &result, nullptr);
        
        if (i >= 10 && i <= 30) {
            EXPECT_FALSE(found) << "Key " << i << " should be deleted";
        } else {
            EXPECT_TRUE(found) << "Key " << i << " should exist";
        }
    }
}

// B+树重复键测试
TEST_F(BPlusTreeTest, DuplicateKeys) {
    int key = 100;
    char key_data[4];
    memcpy(key_data, &key, sizeof(int));
    
    // 插入相同键的不同值
    Rid rid1 = {1, 1};
    Rid rid2 = {2, 2};
    
    page_id_t page_no1 = index_handle_->insert_entry(key_data, rid1, nullptr);
    page_id_t page_no2 = index_handle_->insert_entry(key_data, rid2, nullptr);
    
    EXPECT_NE(page_no1, INVALID_PAGE_ID);
    EXPECT_NE(page_no2, INVALID_PAGE_ID);
    
    // 查找应该返回结果（具体行为取决于实现）
    std::vector<Rid> result;
    bool found = index_handle_->get_value(key_data, &result, nullptr);
    EXPECT_TRUE(found);
    EXPECT_GE(result.size(), 1);
}

// B+树大量数据测试（触发分裂）
TEST_F(BPlusTreeTest, LargeDataSplit) {
    const int num_keys = 100000000; 
    
    // 插入大量数据触发分裂
    for (int i = 1; i <= num_keys; ++i) {
        char key_data[4];
        memcpy(key_data, &i, sizeof(int));
        Rid rid = {i, i};
        
        try {
            page_id_t page_no = index_handle_->insert_entry(key_data, rid, nullptr);
            EXPECT_NE(page_no, INVALID_PAGE_ID) << "Failed to insert key " << i;
        } catch (const std::exception& e) {
            FAIL() << "Exception at insert key " << i << ": " << e.what();
            break;
        }
        
    }
    
    
    // 验证所有数据仍然可以找到
    for (int i = 1; i <= num_keys; ++i) {
        char key_data[4];
        memcpy(key_data, &i, sizeof(int));
        std::vector<Rid> result;
        
        try {
            bool found = index_handle_->get_value(key_data, &result, nullptr);
            EXPECT_TRUE(found) << "Key " << i << " not found after split";
            if (found && !result.empty()) {
                EXPECT_EQ(result[0].page_no, i);
            }
        } catch (const std::exception& e) {
            FAIL() << "Exception when searching key " << i << ": " << e.what();
            break;
        }
        
    }
}

// B+树边界值测试
TEST_F(BPlusTreeTest, BoundaryValues) {
    // 测试边界值
    std::vector<int> boundary_keys = {
        INT_MIN, INT_MIN + 1, -1, 0, 1, INT_MAX - 1, INT_MAX
    };
    
    // 插入边界值
    for (size_t i = 0; i < boundary_keys.size(); ++i) {
        char key_data[4];
        memcpy(key_data, &boundary_keys[i], sizeof(int));
        Rid rid = {static_cast<int>(i), static_cast<int>(i)};
        page_id_t page_no = index_handle_->insert_entry(key_data, rid, nullptr);
        EXPECT_NE(page_no, INVALID_PAGE_ID);
    }
    
    // 验证边界值查找
    for (size_t i = 0; i < boundary_keys.size(); ++i) {
        char key_data[4];
        memcpy(key_data, &boundary_keys[i], sizeof(int));
        std::vector<Rid> result;
        bool found = index_handle_->get_value(key_data, &result, nullptr);
        EXPECT_TRUE(found) << "Boundary key " << boundary_keys[i] << " not found";
    }
}

// B+树混合操作测试
TEST_F(BPlusTreeTest, MixedOperations) {
    const int N = 10000000;
    std::vector<int> keys;
    for (int i = 1; i <= N; ++i) {
        keys.push_back(i);
    }

    // 1. 插入所有数据
    for (int key : keys) {
        char key_data[4];
        memcpy(key_data, &key, sizeof(int));
        Rid rid = {key, key};
        page_id_t page_no = index_handle_->insert_entry(key_data, rid, nullptr);
        EXPECT_NE(page_no, INVALID_PAGE_ID);
    }

    // 2. 删除所有奇数数据
    for (int key = 1; key <= N; key += 2) {
        char key_data[4];
        memcpy(key_data, &key, sizeof(int));
        bool deleted = index_handle_->delete_entry(key_data, nullptr);
        EXPECT_TRUE(deleted) << "Failed to delete odd key " << key;
    }

    // 3. 查找所有偶数数据，确保都能找到
    for (int key = 2; key <= N; key += 2) {
        char key_data[4];
        memcpy(key_data, &key, sizeof(int));
        std::vector<Rid> result;
        bool found = index_handle_->get_value(key_data, &result, nullptr);
        EXPECT_TRUE(found) << "Even key " << key << " not found after odd deletion";
    }

    // 4. 删除偶数数据，每删一个就查找一次，确保查找不到
    for (int key = 2; key <= N; key += 2) {
        char key_data[4];
        memcpy(key_data, &key, sizeof(int));
        bool deleted = index_handle_->delete_entry(key_data, nullptr);
        EXPECT_TRUE(deleted) << "Failed to delete even key " << key;

        std::vector<Rid> result;
        bool found = index_handle_->get_value(key_data, &result, nullptr);
        EXPECT_FALSE(found) << "Even key " << key << " should be deleted";
    }
}

// B+树性能测试
TEST_F(BPlusTreeTest, PerformanceTest) {
    const int num_keys = 1000000;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    // 插入性能测试
    for (int i = 1; i <= num_keys; ++i) {
        char key_data[4];
        memcpy(key_data, &i, sizeof(int));
        Rid rid = {i, i};
        index_handle_->insert_entry(key_data, rid, nullptr);
    }
    
    auto mid = std::chrono::high_resolution_clock::now();
    
    // 查找性能测试
    for (int i = 1; i <= num_keys; ++i) {
        char key_data[4];
        memcpy(key_data, &i, sizeof(int));
        std::vector<Rid> result;
        bool found = index_handle_->get_value(key_data, &result, nullptr);
        EXPECT_TRUE(found);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    
    auto insert_time = std::chrono::duration_cast<std::chrono::milliseconds>(mid - start);
    auto search_time = std::chrono::duration_cast<std::chrono::milliseconds>(end - mid);
    
    std::cout << "Insert " << num_keys << " keys: " << insert_time.count() << "ms" << std::endl;
    std::cout << "Search " << num_keys << " keys: " << search_time.count() << "ms" << std::endl;
}


// B+树多线程测试
TEST_F(BPlusTreeTest, MultiThreadTest) {
    const int num_threads = 4;
    const int keys_per_thread = 25000;
    std::vector<std::thread> threads;
    
    // 多线程插入
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back([this, i, keys_per_thread]() {
            for (int j = 1; j <= keys_per_thread; ++j) {
                int key = i * keys_per_thread + j;
                char key_data[4];
                memcpy(key_data, &key, sizeof(int));
                Rid rid = {key, key};
                index_handle_->insert_entry(key_data, rid, nullptr);
            }
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    // 验证所有键
    for (int i = 1; i <= num_threads * keys_per_thread; ++i) {
        char key_data[4];
        memcpy(key_data, &i, sizeof(int));
        std::vector<Rid> result;
        bool found = index_handle_->get_value(key_data, &result, nullptr);
        EXPECT_TRUE(found) << "Key " << i << " not found in multi-thread test";
    }
}