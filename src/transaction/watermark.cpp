/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "transaction/watermark.h"

auto Watermark::AddTxn(timestamp_t read_ts) -> void {
    current_reads_[read_ts]++;
}

auto Watermark::RemoveTxn(timestamp_t read_ts) -> void {
    auto it = current_reads_.find(read_ts);
    if (it != current_reads_.end()) {
        it->second--;
        if (it->second == 0) {
            current_reads_.erase(it);
        }
    }
    
    // 更新水位线
    if (current_reads_.empty()) {
        watermark_ = commit_ts_;
    } else {
        watermark_ = current_reads_.begin()->first;
    }
}
/**
 * @brief 获取当前所有活跃事务的最小读时间戳（watermark）
 * @return 最小读时间戳
 */
timestamp_t Watermark::GetWatermark() {
    std::lock_guard<std::mutex> lock(mutex_);
    // 如果没有活跃事务，返回最新的提交时间戳
    if (current_reads_.empty()) {
        return commit_ts_;
    }
    // 返回最小的读时间戳
    return current_reads_.begin()->first;
}

/**
 * @brief 更新全局最新的提交时间戳
 * @param commit_ts 新的提交时间戳
 */
void Watermark::UpdateCommitTs(timestamp_t commit_ts) {
    std::lock_guard<std::mutex> lock(mutex_);
    // 只有新的提交时间戳大于当前值时才更新
    if (commit_ts > commit_ts_) {
        commit_ts_ = commit_ts;
    }
    // 更新水位线
    if (current_reads_.empty()) {
        watermark_ = commit_ts_;
    } else {
        watermark_ = std::min(current_reads_.begin()->first, commit_ts_);
    }
}
