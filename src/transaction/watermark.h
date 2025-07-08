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

#include <map>
#include <unordered_map>
#include <mutex>

#include "transaction/transaction.h"


/**
 * @brief 追踪所有的读时间戳
 *MVCC版本回收：只有当某个版本的时间戳小于watermark时，才能安全地物理删除该版本。
  并发控制：辅助判断哪些数据版本对当前活跃事务可见。
 */
class Watermark {
public:
  explicit Watermark(timestamp_t commit_ts) : commit_ts_(commit_ts), watermark_(commit_ts) {}

  //HQZ：新事务开始时，登记其读时间戳，加入到 current_reads_ 里。
  void AddTxn(timestamp_t read_ts);
  //HQZ:事务结束时，从 current_reads_ 移除其读时间戳。
  void RemoveTxn(timestamp_t read_ts);
  //HQZ: 更新全局最新的提交时间戳,
  /** 调用者应在从水印中移除事务之前更新提交时间戳，以便我们能够正确跟踪水印。 */
  void UpdateCommitTs(timestamp_t commit_ts);
  //HQZ：获取当前所有活跃事务的最小读时间戳（watermark）。这个值通常用于判断哪些历史版本可以被安全回收（即小于watermark的版本都不会再被任何活跃事务访问）
  timestamp_t GetWatermark();

  mutable timestamp_t commit_ts_;//当前最新的提交时间戳。

  timestamp_t watermark_;

  std::map<timestamp_t, int> current_reads_;
  std::mutex mutex_;
};

