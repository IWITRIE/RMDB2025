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
RmScan::RmScan(const RmFileHandle *file_handle) : file_handle_(file_handle) {
    // Todo:
    // 初始化file_handle和rid（指向第一个存放了记录的位置）
    if(file_handle_->file_hdr_.num_pages==1){
        rid_={1,-1};
        return;
    }
    int page_no=1;
    auto page_handle = file_handle_->fetch_page_handle(page_no);
    while(page_handle.page_hdr->num_records == 0 && page_no < file_handle_->file_hdr_.num_pages - 1){
        file_handle_->buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
        page_no++;
        page_handle = file_handle_->fetch_page_handle(page_no);
    }
    auto slot_no=Bitmap::first_bit(true,page_handle.bitmap,file_handle->file_hdr_.num_records_per_page);
    rid_={page_no,slot_no};
    if(slot_no == file_handle_->file_hdr_.num_records_per_page) rid_={page_no,-1};
    file_handle_->buffer_pool_manager_->unpin_page(page_handle.page->get_page_id(), false);
    return;
}

/**
 * @brief 找到文件中下一个存放了记录的位置
 */
void RmScan::next() {
    // Todo:
    // 找到文件中下一个存放了记录的非空闲位置，用rid_来指向这个位置
    auto max_records=file_handle_->file_hdr_.num_records_per_page;
    auto current_page_handle=file_handle_->fetch_page_handle(rid_.page_no);
    int slot_no;
    while(true){
        slot_no = Bitmap::next_bit(1, current_page_handle.bitmap, max_records, rid_.slot_no);
        if(slot_no<max_records){
            //Gengxin
            rid_={rid_.page_no,slot_no};
            file_handle_->buffer_pool_manager_->unpin_page(current_page_handle.page->get_page_id(), false);
            break;
        }
        file_handle_->buffer_pool_manager_->unpin_page(current_page_handle.page->get_page_id(), false);
        rid_.page_no++;
        if(rid_.page_no>=file_handle_->file_hdr_.num_pages){
            rid_={rid_.page_no,-1};
            break;
        }
        current_page_handle=file_handle_->fetch_page_handle(rid_.page_no);
        rid_={rid_.page_no,-1};
    }
}

/**
 * @brief ​ 判断是否到达文件末尾
 */
bool RmScan::is_end() const {
    // Todo: 修改返回值
    return rid_.slot_no==-1;
    //return false;
}

/**
 * @brief RmScan内部存放的rid
 */
Rid RmScan::rid() const {
    return rid_;
}