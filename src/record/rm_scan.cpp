/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "rm_scan.h"
#include "rm_file_handle.h"

/**
 * @brief 初始化file_handle和rid
 * @param file_handle
 */
// RmScan::RmScan(const RmFileHandle *file_handle) : file_handle_(file_handle)
// {
//     // Todo:
//     // 初始化file_handle和rid（指向第一个存放了记录的位置）
//     if (file_handle_->file_hdr_.num_pages == 1)
//     {
//         rid_ = {1, -1};
//         return;
//     }
//     int page_no = 1;
//     auto page_handle = file_handle_->fetch_page_handle(page_no);
//     // 从第二页开始查找，第一页是文件头页，直到找到第一个存放了记录的页面
//     while (page_handle.page_hdr->num_records == 0 && page_no < file_handle_->file_hdr_.num_pages - 1)
//     {
//         file_handle_->buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
//         page_no++;
//         page_handle = file_handle_->fetch_page_handle(page_no);
//     }


//     // 找到第一个存放了记录的页面后，获取该页面的第一个非空闲位置
//     auto slot_no=Bitmap::first_bit(true,page_handle.bitmap,file_handle->file_hdr_.num_records_per_page);
//     rid_={page_no,slot_no};
//     // 如果当前页没有记录，则rid_的slot_no为-1
//     if(slot_no == file_handle_->file_hdr_.num_records_per_page) rid_={page_no,-1};

//     file_handle_->buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
// }
RmScan::RmScan(const RmFileHandle *file_handle) : file_handle_(file_handle) {
    // Todo:
    // 初始化file_handle和rid（指向第一个存放了记录的位置）
    if(file_handle_->file_hdr_.num_pages==1){
        rid_={1,-1};
        return;
    }
    int page_no=1;
    auto page_handle = file_handle_->fetch_page_handle(page_no);
    // 从第二页开始查找，第一页是文件头页，直到找到第一个存放了记录的页面
    while(page_handle.page_hdr->num_records == 0 && page_no < file_handle_->file_hdr_.num_pages - 1){
        file_handle_->buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
        page_no++;
        page_handle = file_handle_->fetch_page_handle(page_no);
    }
    
    // HP小帅：一次性读取这个页面的所有记录位置
    std::vector<int> slots;
    slots = Bitmap::next_multi_bit(true, page_handle.bitmap, file_handle_->file_hdr_.num_records_per_page, page_handle.get_num_records());
    rids_.clear();
    rids_.reserve(file_handle_->file_hdr_.num_records_per_page);
    for (int slot : slots) {
        rids_.emplace_back(page_no, slot);
    }
    current_index_ = 0; // 初始化当前索引为0
    rid_ = rids_.empty() ? Rid{page_no, -1} : rids_[0]; // 如果没有记录，则rid_的slot_no为-1

    file_handle_->buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
}

/**
 * @brief 找到文件中下一个存放了记录的位置
 */
// void RmScan::next()
// {
//     // Todo:
//     // 找到文件中下一个存放了记录的非空闲位置，用rid_来指向这个位置
//     auto max_records=file_handle_->file_hdr_.num_records_per_page;
//     auto current_page_handle=file_handle_->fetch_page_handle(rid_.page_no);
//     int slot_no;
//     while(true){
//         slot_no = Bitmap::next_bit(1, current_page_handle.bitmap, max_records, rid_.slot_no);
//         if(slot_no<max_records){
//             //Gengxin
//             rid_={rid_.page_no,slot_no};
//             file_handle_->buffer_pool_manager_->unpin_page(current_page_handle.page->get_page_id(), false);
//             break;
//         }
//         file_handle_->buffer_pool_manager_->unpin_page(current_page_handle.page->get_page_id(), false);
//         rid_.page_no++;
//         if(rid_.page_no>=file_handle_->file_hdr_.num_pages){
//             rid_={rid_.page_no,-1};
//             break;
//         }
//         current_page_handle=file_handle_->fetch_page_handle(rid_.page_no);
//         rid_={rid_.page_no,-1};
//     }
// }
void RmScan::next() {
    // HP小帅：在批量中next
    if(current_index_ < static_cast<int>(rids_.size()) - 1) {
        current_index_++;
        rid_ = rids_[current_index_];
        return;
    }
    // HP小帅：如果已经到达批量的末尾，则需要重新获取下一个批量
    current_index_ = -1; // 重置当前索引
    int page_no = rid_.page_no + 1; // 从下一页开始查找
    if(page_no >= file_handle_->file_hdr_.num_pages) {
        rid_ = {page_no, -1}; // 如果已经超过了文件的页数，则设置rid为无效
        return;
    }
    // 获取下一页的页面句柄
    auto page_handle = file_handle_->fetch_page_handle(page_no);
    // 从下一页开始查找，第一页是文件头页，直到找到第一个存放了记录的页面
    while (page_handle.page_hdr->num_records == 0 && page_no < file_handle_->file_hdr_.num_pages - 1)
    {
        file_handle_->buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
        page_no++;
        page_handle = file_handle_->fetch_page_handle(page_no);
    }
    // 如果找到了存放了记录的页面，则获取该页面的所有非空闲位置
    std::vector<int> slots;
    slots = Bitmap::next_multi_bit(true, page_handle.bitmap, file_handle_->file_hdr_.num_records_per_page, page_handle.get_num_records());
    rids_.clear();
    rids_.reserve(file_handle_->file_hdr_.num_records_per_page);
    for (int slot : slots) {
        rids_.emplace_back(page_no, slot);
    }
    current_index_ = 0; // 重置当前索引为0
    rid_ = rids_.empty() ? Rid{page_no, -1} : rids_[0]; // 如果没有记录，则rid_的slot_no为-1
    file_handle_->buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
}

/**
 * @brief ​ 判断是否到达文件末尾
 */
bool RmScan::is_end() const {
    // Todo: 修改返回值
    return rid_.slot_no==-1;
}

/**
 * @brief RmScan内部存放的rid
 */
Rid RmScan::rid() const {
    return rid_;
}

// 获取批量扫描的记录号（同一页），并自动next到下一批记录
std::vector<Rid> RmScan::get_batch_rids() {
    // std::vector<Rid> return_rids(rids_.size() - current_index_); // 先保存当前的批量记录号
    // for (int i = current_index_; i < static_cast<int>(rids_.size()); ++i)
    // {
    //     return_rids[i - current_index_] = rids_[i];
    // }
    std::vector<Rid> return_rids;
    return_rids.clear();
    if (current_index_ >= 0 && current_index_ < static_cast<int>(rids_.size()))
    {
        return_rids.insert(return_rids.begin(), rids_.begin() + current_index_, rids_.end());
    }
    
    // HP小帅：返回当前批量的记录号
    rids_.clear();
    current_index_ = -1;            // 重置当前索引
    int page_no = rid_.page_no + 1; // 从下一页开始查找
    if (page_no >= file_handle_->file_hdr_.num_pages)
    {
        rid_ = {page_no, -1}; // 如果已经超过了文件的页数，则设置rid为无效
        return return_rids;
    }
    // 获取下一页的页面句柄
    auto page_handle = file_handle_->fetch_page_handle(page_no);
    // 从下一页开始查找，第一页是文件头页，直到找到第一个存放了记录的页面
    while (page_handle.page_hdr->num_records == 0 && page_no < file_handle_->file_hdr_.num_pages - 1)
    {
        file_handle_->buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
        page_no++;
        page_handle = file_handle_->fetch_page_handle(page_no);
    }
    // 如果找到了存放了记录的页面，则获取该页面的所有非空闲位置
    std::vector<int> slots;
    slots = Bitmap::next_multi_bit(true, page_handle.bitmap, file_handle_->file_hdr_.num_records_per_page, file_handle_->file_hdr_.num_records_per_page);

    
    rids_.reserve(file_handle_->file_hdr_.num_records_per_page);
    for (int slot : slots)
    {
        rids_.emplace_back(page_no, slot);
    }
    current_index_ = 0;                                 // 重置当前索引为0
    rid_ = rids_.empty() ? Rid{page_no, -1} : rids_[0]; // 如果没有记录，则rid_的slot_no为-1
    file_handle_->buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
    
    return return_rids;
}