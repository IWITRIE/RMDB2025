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

#include "rm_defs.h"

class RmFileHandle;

class RmScan : public RecScan {
    const RmFileHandle *file_handle_;
    Rid rid_;
    std::vector<Rid> rids_; // 用于存储批量扫描的记录号
    int current_index_ = 0; // 当前批量扫描的索引
public:
    RmScan(const RmFileHandle *file_handle);

    void next() override;
    
    // void next_batch();

    std::vector<Rid> get_batch_rids() override;

    bool is_end() const override;

    Rid rid() const override;
    
    int get_batch_num() const override { return rids_.size()-current_index_;} 
};
