/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "ix_scan.h"

/**
 * @brief 
 * @todo 加上读锁（需要使用缓冲池得到page）
 */
void IxScan::next() {
    if (iid_.slot_no < node_size_ - 1)
    {
        iid_.slot_no++;
        return;
    }
    else if (!is_end() && iid_.page_no != ih_->file_hdr_->last_leaf_)
    {
        // 如果当前是最后一个slot_no，且page_no不是最后一个叶子结点，则需要跳转到下一个叶子结点
        auto node = ih_->fetch_node(iid_.page_no);
        assert(node->is_leaf_page());
        iid_.slot_no = 0;
        iid_.page_no = node->get_next_leaf();
        bpm_->unpin_page(node->get_page_id(), false);
        
        // go to next leaf
        node = ih_->fetch_node(iid_.page_no);
        assert(node->is_leaf_page()); 
        node_size_ = node->get_size();
        batch_rids_ = ih_->get_rids(iid_); // 获取当前批量的记录号
        bpm_->unpin_page(node->get_page_id(), false);
    }
    else{
        // 如果当前是最后一个slot_no，且page_no是最后一个叶子结点，则表示扫描结束
        iid_ = end_;
        return;
    }

    // assert(!is_end());
    // auto  node = ih_->fetch_node(iid_.page_no);
    // assert(node->is_leaf_page());
    // assert(iid_.slot_no < node->get_size());
    // // increment slot no
    // iid_.slot_no++;
    // if (iid_.page_no != ih_->file_hdr_->last_leaf_ && iid_.slot_no == node->get_size()) {
    //     // go to next leaf
    //     iid_.slot_no = 0;
    //     iid_.page_no = node->get_next_leaf();
    // }
    // bpm_->unpin_page(node->get_page_id(), false);
}

//没用到
std::vector<Rid> IxScan::get_batch_rids()
{
    assert(!is_end());
    return batch_rids_;
}

Rid IxScan::rid() const {
    return batch_rids_.empty() ? Rid() : batch_rids_[iid_.slot_no]; // 返回当前slot_no对应的记录号
}