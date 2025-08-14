/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "lru_replacer.h"

LRUReplacer::LRUReplacer(size_t num_pages) { max_size_ = num_pages; }
LRUReplacer::~LRUReplacer() = default;

void LRUReplacer::SetK(size_t k)
{
    if (k == 0)
        k = 10; // 至少为1
    std::scoped_lock lock{latch_};
    if (k_ == k)
        return;
    k_ = k;

    // 重新依据新的K进行一次轻量的分组调整（只移动位置，不做排序）
    // 遍历所有仍可淘汰的frame，按 times.size() 与 k_ 的关系放到对应集合
    // 为简洁安全：清空两个list重建位置
    history_.clear();
    candidates_.clear();
    for (auto &kv : table_)
    {
        auto fid = kv.first;
        auto &fi = kv.second;
        if (!fi.evictable)
        {
            fi.where = FrameInfo::Where::NONE;
            continue;
        }
        if (fi.times.size() < k_)
        {
            history_.push_front(fid);
            fi.it = history_.begin();
            fi.where = FrameInfo::Where::HISTORY;
        }
        else
        {
            candidates_.push_front(fid);
            fi.it = candidates_.begin();
            fi.where = FrameInfo::Where::CANDIDATES;
        }
    }
}

/**
 * victim：优先从 history_（未满K）里淘汰最久未被访问的（尾部），
 * 若 history_ 为空，则从 candidates_ 中选择“第K近访问时间最老”的一页。
 */
bool LRUReplacer::victim(frame_id_t *frame_id)
{
    std::scoped_lock lock{latch_};
    if (frame_id == nullptr)
        return false;

    // 1) 未满K的优先淘汰（简单LRU，取尾部）
    if (!history_.empty())
    {
        auto fid = history_.back();
        history_.pop_back();
        auto &fi = table_[fid];
        fi.evictable = false;
        fi.where = FrameInfo::Where::NONE;
        *frame_id = fid;
        return true;
    }

    // 2) candidates_: 线性挑最老的 K-th 时间（K通常很小，且只有在需要淘汰时才扫描）
    if (!candidates_.empty())
    {
        uint64_t best_time = UINT64_MAX;
        std::list<frame_id_t>::iterator best_it = candidates_.end();

        for (auto it = candidates_.begin(); it != candidates_.end(); ++it)
        {
            auto &fi = table_[*it];
            // KthTime==0 理论上不应出现（因为在 candidates_ 中 times.size()>=K）
            uint64_t t = KthTime(fi);
            if (t < best_time)
            {
                best_time = t;
                best_it = it;
            }
        }

        // 取到最老者
        auto fid = *best_it;
        candidates_.erase(best_it);
        auto &fi = table_[fid];
        fi.evictable = false;
        fi.where = FrameInfo::Where::NONE;
        *frame_id = fid;
        return true;
    }

    return false;
}

/**
 * pin：固定页面，不能被淘汰。若在任何集合中，移除之。
 */
void LRUReplacer::pin(frame_id_t frame_id)
{
    std::scoped_lock lock{latch_};
    auto it = table_.find(frame_id);
    if (it == table_.end())
        return;
    auto &fi = it->second;
    if (!fi.evictable)
        return;

    if (fi.where == FrameInfo::Where::HISTORY)
    {
        history_.erase(fi.it);
    }
    else if (fi.where == FrameInfo::Where::CANDIDATES)
    {
        candidates_.erase(fi.it);
    }
    fi.where = FrameInfo::Where::NONE;
    fi.evictable = false;
}

/**
 * unpin：取消固定，代表一次“访问”结束，将其计为一次访问记录并放回可淘汰集合。
 * 设计上将 unpin 视为“完成一次使用”的访问事件，这与常见教学实现一致。
 */
void LRUReplacer::unpin(frame_id_t frame_id)
{
    std::scoped_lock lock{latch_};
    auto &fi = table_[frame_id]; // 若不存在则默认构造
    // 记录一次访问时间戳
    PushTime(fi);

    // 标记可淘汰并摆放
    fi.evictable = true;
    PlaceAfterAccess(frame_id, fi);
}

/**
 * Size：当前可被淘汰的页面数量
 */
size_t LRUReplacer::Size()
{
    std::scoped_lock lock{latch_};
    return history_.size() + candidates_.size();
}

void LRUReplacer::PlaceAfterAccess(frame_id_t fid, FrameInfo &fi)
{
    // 从原集合拿出来（若有）
    if (fi.where == FrameInfo::Where::HISTORY)
    {
        history_.erase(fi.it);
        fi.where = FrameInfo::Where::NONE;
    }
    else if (fi.where == FrameInfo::Where::CANDIDATES)
    {
        candidates_.erase(fi.it);
        fi.where = FrameInfo::Where::NONE;
    }

    if (!fi.evictable)
    {
        fi.where = FrameInfo::Where::NONE;
        return;
    }

    // times.size()<K -> history_；否则 -> candidates_
    if (fi.times.size() < k_)
    {
        history_.push_front(fid);
        fi.it = history_.begin();
        fi.where = FrameInfo::Where::HISTORY;
    }
    else
    {
        candidates_.push_front(fid);
        fi.it = candidates_.begin();
        fi.where = FrameInfo::Where::CANDIDATES;
    }
}