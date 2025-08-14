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

#include <list>
#include <mutex>
#include <vector>
#include <string>
#include "common/config.h"
#include "replacer/replacer.h"
#include "unordered_map"

/*
LRU-K Replacer（默认K=2，可调）。不引入新的C++库，且保留 victim/pin/unpin/Size 接口。
核心思路：
- 仅使用 list + unordered_map 管理两个集合：
  - history_：小于K次“最近访问”历史的页（按 LRU1 驱逐，先淘汰）。
  - candidates_：已经达到K次访问历史的页（按K-th 最近时间最老者淘汰）。
- unpin 视为一次“访问”记录（记录单调时间戳），只做 O(1) 摆放，不排序；
  victim 时若需，从 candidates_ 做一次线性选择最老K-th 访问时间。
*/

class LRUReplacer : public Replacer
{
public:
        explicit LRUReplacer(size_t num_pages);
        ~LRUReplacer();

        bool victim(frame_id_t *frame_id) override;
        void pin(frame_id_t frame_id) override;
        void unpin(frame_id_t frame_id) override;
        size_t Size() override;

        // 新增：可调K（默认2）。保持原有接口不变的同时，提供可选调节。
        void SetK(size_t k = 10);

private:
        struct FrameInfo
        {
                // 是否可被淘汰（即当前 unpinned）
                bool evictable{false};

                // 最近的访问时间戳（只保留至多K个；K可调）
                std::vector<uint64_t> times;

                enum class Where
                {
                        NONE,
                        HISTORY,
                        CANDIDATES
                };
                Where where{Where::NONE};

                // 在对应 list 中的位置迭代器（仅在 where!=NONE 时有效）
                std::list<frame_id_t>::iterator it;
        };

        // 内部工具：在访问后，把 frame 摆放到正确集合；仅做O(1)移动，不排序
        void PlaceAfterAccess(frame_id_t fid, FrameInfo &fi);

        // 获取该页的 “K-th 最近访问时间”（不存在则返回 0；0 表示“极老/无”）
        inline uint64_t KthTime(const FrameInfo &fi) const
        {
                if (fi.times.size() < k_)
                        return 0;
                return fi.times[fi.times.size() - k_];
        }

        // 维护 times：追加当前时间，并截断只留最近K个
        inline void PushTime(FrameInfo &fi)
        {
                fi.times.push_back(++current_time_);
                if (fi.times.size() > k_)
                {
                        // 仅移除最早的一个，K通常很小，vector擦头部开销可忽略
                        fi.times.erase(fi.times.begin());
                }
        }

private:
        std::mutex latch_;

        // 两个集合
        std::list<frame_id_t> history_;    // 未满K次历史（按LRU-1选尾部淘汰）
        std::list<frame_id_t> candidates_; // 已满K次历史（victim线性扫描选K-th时间最老）

        // 页元信息
        std::unordered_map<frame_id_t, FrameInfo> table_;

        // 参数与计时
        size_t max_size_{0};
        size_t k_{2};
        uint64_t current_time_{0};
};