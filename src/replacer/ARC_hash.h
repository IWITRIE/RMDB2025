/*
 * ARC_hash.h — ARC × HashLRU 结合的缓存淘汰器
 * 目标：抵御扫描污染，平衡近期热点(T1)与常访热点(T2)，并在工程上减少全局链表与重锁开销。
 * 约束：不引入新的 C++ 库；避免使用 unordered_map；保持 victim/pin/unpin/Size 接口风格。
 */
#pragma once

#include <list>
#include <vector>
#include <mutex>
#include <cstdint>
#include <cassert>
#include "common/config.h"     // 提供 frame_id_t 等
#include "replacer/replacer.h" // 基类接口

/**
 * 一个极简的开放寻址线性探测哈希表，用于替代 unordered_map。
 * 仅支持：插入/查找/删除，Key=frame_id_t，Value=用户自定义类型。
 * 负载因子建议 < 0.6。
 */
template <typename V>
class LinearProbingMap
{
public:
    struct Slot
    {
        frame_id_t key{INVALID_FRAME_ID};
        V value{};
        bool used{false};
        bool tomb{false};
    };

    explicit LinearProbingMap(size_t cap = 0) { reserve(cap); }

    void reserve(size_t cap)
    {
        size_t n = 1;
        while (n < cap * 2 + 8)
            n <<= 1; // 预留两倍空间降低冲突
        slots_.assign(n, {});
        mask_ = n - 1;
        sz_ = 0;
    }

    size_t size() const { return sz_; }
    size_t capacity() const { return slots_.size(); }

    V *find(frame_id_t k)
    {
        if (slots_.empty())
            return nullptr;
        size_t i = hash(k) & mask_;
        for (size_t step = 0; step < slots_.size(); ++step)
        {
            auto &s = slots_[i];
            if (!s.used && !s.tomb)
                return nullptr; // 空位且非墓碑 => 未命中
            if (s.used && s.key == k)
                return &s.value; // 命中
            i = (i + 1) & mask_;
        }
        return nullptr;
    }

    bool contains(frame_id_t k) { return find(k) != nullptr; }

    // 插入或更新
    V &upsert(frame_id_t k, const V &v = V{})
    {
        if (need_rehash())
            rehash(slots_.size() << 1);
        size_t i = hash(k) & mask_;
        size_t first_tomb = SIZE_MAX;
        for (;;)
        {
            auto &s = slots_[i];
            if (!s.used)
            {
                if (!s.tomb)
                {
                    // 真空位
                    size_t idx = (first_tomb == SIZE_MAX) ? i : first_tomb;
                    auto &t = slots_[idx];
                    if (!t.used)
                    {
                        t.used = true;
                        t.tomb = false;
                        t.key = k;
                        t.value = v;
                        ++sz_;
                        return t.value;
                    }
                }
                else
                {
                    if (first_tomb == SIZE_MAX)
                        first_tomb = i; // 记下第一个墓碑
                }
            }
            else if (s.key == k)
            {
                s.value = v;
                return s.value; // 更新
            }
            i = (i + 1) & mask_;
        }
    }

    // 删除（如存在）
    bool erase(frame_id_t k)
    {
        if (slots_.empty())
            return false;
        size_t i = hash(k) & mask_;
        for (;;)
        {
            auto &s = slots_[i];
            if (!s.used && !s.tomb)
                return false; // 确认查不到
            if (s.used && s.key == k)
            {
                s.used = false;
                s.tomb = true;
                --sz_;
                return true;
            }
            i = (i + 1) & mask_;
        }
    }

    // 仅用于遍历（谨慎使用）
    template <typename Fn>
    void for_each(Fn fn)
    {
        for (auto &s : slots_)
            if (s.used)
                fn(s.key, s.value);
    }

private:
    static inline size_t hash(frame_id_t k)
    {
        // 简单 64-bit 混合哈希，足够本场景
        uint64_t x = static_cast<uint64_t>(k);
        x ^= x >> 33;
        x *= 0xff51afd7ed558ccdULL;
        x ^= x >> 33;
        x *= 0xc4ceb9fe1a85ec53ULL;
        x ^= x >> 33;
        return static_cast<size_t>(x);
    }

    bool need_rehash() const { return sz_ * 10 >= slots_.size() * 6; }

    void rehash(size_t ncap)
    {
        std::vector<Slot> old;
        old.swap(slots_);
        slots_.assign(ncap, {});
        mask_ = ncap - 1;
        sz_ = 0;
        for (auto &s : old)
            if (s.used)
                upsert(s.key, s.value);
    }

    std::vector<Slot> slots_;
    size_t mask_{0};
    size_t sz_{0};
};

// 仅保存 Key 的哈希集合（用于 ARC 的 B1/B2 幽灵集合）
class LinearProbingSet
{
public:
    explicit LinearProbingSet(size_t cap = 0) : map_(cap) {}
    void reserve(size_t cap) { map_.reserve(cap); }
    bool insert(frame_id_t k)
    {
        if (contains(k))
            return false;
        map_.upsert(k, 1);
        return true;
    }
    bool erase(frame_id_t k) { return map_.erase(k); }
    bool contains(frame_id_t k) { return map_.find(k) != nullptr; }
    size_t size() const { return map_.size(); }
    template <typename Fn>
    void for_each(Fn fn)
    {
        map_.for_each([&](auto k, auto &v)
                      { (void)v; fn(k); });
    }

private:
    LinearProbingMap<int> map_;
};

class ARC_HashReplacer : public Replacer
{
public:
    explicit ARC_HashReplacer(size_t num_pages);
    ~ARC_HashReplacer() override = default;

    bool victim(frame_id_t *frame_id) override; // 选择牺牲页（并移至幽灵集）
    void pin(frame_id_t frame_id) override;     // 固定：不可淘汰
    void unpin(frame_id_t frame_id) override;   // 访问/释放：记录并放回可淘汰集合
    size_t Size() override;                     // 当前可淘汰页数量

private:
    enum class Where
    {
        NONE,
        T1,
        T2
    };

    struct Node
    {
        bool evictable{false};
        Where where{Where::NONE};
        std::list<frame_id_t>::iterator it; // 在对应队列中的位置
    };

    // ARC 参数与集合：
    size_t c_; // 容量（最大可驻留页数）
    size_t p_; // 自适应分配目标：T1 的目标大小（0..c_）

    // 驻留集合（真实缓存页）：近期热点 T1、常访热点 T2
    std::list<frame_id_t> T1_, T2_;

    // 幽灵集合（只记录 key 的历史命中，帮助自适应）：B1 对应 T1 淘汰历史，B2 对应 T2 淘汰历史
    std::list<frame_id_t> B1_lru_, B2_lru_; // 仅维护 LRU 顺序
    LinearProbingSet B1_set_, B2_set_;      // O(1) 查询是否命中过去

    // 元信息表（自制哈希）：frame_id -> Node
    LinearProbingMap<Node> table_;

    std::mutex latch_;

private:
    // 维护 ARC 的 Replace 逻辑（在需要驱逐时调用）
    frame_id_t replace(bool preferB2);

    // 工具：将 x 从某集合移除
    void remove_from_queue(frame_id_t x, Node &n);

    // 工具：将 x 插入到某集合头部
    void push_front_T1(frame_id_t x, Node &n);
    void push_front_T2(frame_id_t x, Node &n);

    // 幽灵集维护
    void ghost_add_B1(frame_id_t x);
    void ghost_add_B2(frame_id_t x);
    void ghost_trim(); // 保证 |B1|+|B2| <= c_

    size_t resident_size() const { return T1_.size() + T2_.size(); }
};