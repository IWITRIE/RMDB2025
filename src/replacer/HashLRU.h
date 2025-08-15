/* Copyright (c) 2025
 * HashLRU Replacer: 无 list / 无 unordered_map，开放定址哈希 + 双代缓存（new/old）
 * 设计要点：
 * - 访问（unpin）即“被使用过”的信号：放入 new 代；若在 old 代存在则移走，避免重复。
 * - new 代可逐步累积；当可淘汰数量 > 容量上限时，执行一次“轮转”（rotate）：
 *     old <- new,  new <- 空（开始新一轮使用统计）
 *   没有被再次访问的旧键会停留在 old 代，下一轮轮转会被自然“遗忘”。
 * - victim 策略：优先从 old 代找一个可淘汰的键（更“老”），找不到再从 new 代取。
 * - pin：标记为不可淘汰；unpin：标记为可淘汰 + 记为“被访问”（放入 new 代）。
 */

#pragma once

#include <vector>
#include <mutex>
#include <cstdint>
#include "common/config.h"
#include "replacer/replacer.h"

class HashLRUReplacer : public Replacer
{
public:
    explicit HashLRUReplacer(size_t num_pages);
    ~HashLRUReplacer();

    // 从缓存中选择一个牺牲页（优先 old 代）
    bool victim(frame_id_t *frame_id) override;

    // 固定：变为不可淘汰（若存在于 new/old，仍保持在表中但标记不可淘汰）
    void pin(frame_id_t frame_id) override;

    // 取消固定：视作一次访问，将其置为可淘汰并放入 new 代
    void unpin(frame_id_t frame_id) override;

    // 当前可被淘汰的页数量
    size_t Size() override;

private:
    // ------- 开放定址线性探测哈希表（仅支持 frame_id_t -> evictable 标志）-------
    struct Bucket
    {
        frame_id_t key{0};
        bool evictable{false};
        enum class State : uint8_t
        {
            EMPTY = 0,
            FILLED = 1,
            DELETED = 2
        } state{State::EMPTY};
    };

    class TinyHash
    {
    public:
        TinyHash() = default;
        explicit TinyHash(size_t capacity_hint) { init(capacity_hint); }

        void init(size_t capacity_hint);
        // 插入/更新 key 的 evictable；返回是否是新插入（用于统计）
        bool upsert(frame_id_t key, bool evictable);
        // 将 key 设为不可淘汰（若存在），返回之前是否为可淘汰（用于统计修正）
        bool set_non_evictable_if_present(frame_id_t key);
        // 将 key 设为可淘汰（若存在），返回之前是否为不可淘汰（用于统计修正）
        bool set_evictable_if_present(frame_id_t key);
        // 查询是否存在
        bool contains(frame_id_t key) const;
        // 删除（若存在），返回是否删除了一个“可淘汰”项（用于统计）
        bool erase(frame_id_t key);
        // 尝试弹出任意一个可淘汰键（用于 victim），成功返回 true
        bool pop_any_evictable(frame_id_t *out_key);
        // 清空到初始空表
        void clear();

        size_t evictable_count() const { return evictable_cnt_; }
        size_t filled_count() const { return filled_cnt_; }

        // 交换（轮转时用）
        void swap(TinyHash &other);

    private:
        inline size_t H(frame_id_t k) const
        {
            // 64-bit 乘法哈希的低开销近似（Knuth 常数）
            return (static_cast<uint64_t>(static_cast<uint64_t>(k) * 11400714819323198485ull)) & mask_;
        }
        void maybe_rehash();
        void rehash_to(size_t new_cap_pow2);

    private:
        std::vector<Bucket> table_;
        size_t mask_{0};          // table_.size() - 1，保持 2^n 大小
        size_t filled_cnt_{0};    // FILLED 桶数量（含可/不可淘汰）
        size_t evictable_cnt_{0}; // 可淘汰键数量
    };

    // ------- HashLRU 主体 -------
    void rotate_if_needed_unlocked();

private:
    std::mutex latch_;

    // 两代表：new_（最近一轮访问）、old_（上一轮）
    TinyHash new_;
    TinyHash old_;

    // 容量上限（控制“可淘汰条目”的上界触发轮转）
    size_t max_evictable_{0};
};
