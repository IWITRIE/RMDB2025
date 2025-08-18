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

#include "ix_defs.h"
#include "ix_index_handle.h"

// class IxIndexHandle;

// 用于遍历叶子结点
// 用于直接遍历叶子结点，而不用findleafpage来得到叶子结点
// TODO：对page遍历时，要加上读锁
class IxScan : public RecScan {
    const IxIndexHandle *ih_;
    Iid iid_;  // 初始为lower（用于遍历的指针）
    Iid end_;  // 初始为upper
    BufferPoolManager *bpm_;
    
    int node_size_ = 0; // 当前批量扫描的索引
    std::vector<Rid> batch_rids_ = {}; // 批量扫描的记录号

   public:
    IxScan(const IxIndexHandle *ih, const Iid &lower, const Iid &upper, BufferPoolManager *bpm)
        : ih_(ih), iid_(lower), end_(upper), bpm_(bpm) {
        // 初始化batch_iids_，用于批量扫描
        // assert(!is_end());
        auto node = ih_->fetch_node(iid_.page_no);
        assert(node->is_leaf_page());
        // 如果比他大，可能是end
        // if(iid_.slot_no >= node->get_size()){
        //     bpm_->unpin_page(node->get_page_id(), false);
        // }
        node_size_ = node->get_size();
        batch_rids_ = ih_->get_rids(iid_); // 获取当前批量的记录号
        bpm_->unpin_page(node->get_page_id(), false);
    }

    void next() override;

    bool is_end() const override { return iid_ == end_; }

    Rid rid() const override;
    
    std::vector<Rid> get_batch_rids() override;

    const Iid &iid() const { return iid_; }
};