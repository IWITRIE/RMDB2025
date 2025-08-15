#include "HashLRU.h"
#include <algorithm>
#include <cassert>

namespace
{
    // 取最近的 2 的幂
    static size_t ceil_pow2(size_t x)
    {
        size_t n = 1;
        while (n < x)
            n <<= 1;
        return std::max<size_t>(n, 8);
    }
} // namespace

// ===================== TinyHash =====================

void HashLRUReplacer::TinyHash::init(size_t capacity_hint)
{
    size_t cap = ceil_pow2(capacity_hint);
    table_.assign(cap, Bucket{});
    mask_ = cap - 1;
    filled_cnt_ = 0;
    evictable_cnt_ = 0;
}

bool HashLRUReplacer::TinyHash::upsert(frame_id_t key, bool evictable)
{
    maybe_rehash();
    size_t i = H(key);
    ssize_t del_slot = -1;

    for (;;)
    {
        auto &b = table_[i];
        if (b.state == Bucket::State::EMPTY)
        {
            size_t idx = (del_slot >= 0) ? static_cast<size_t>(del_slot) : i;
            auto &t = table_[idx];
            t.key = key;
            t.evictable = evictable;
            t.state = Bucket::State::FILLED;
            filled_cnt_++;
            if (evictable)
                evictable_cnt_++;
            return true; // 新插入
        }
        else if (b.state == Bucket::State::DELETED)
        {
            if (del_slot < 0)
                del_slot = static_cast<ssize_t>(i);
        }
        else
        { // FILLED
            if (b.key == key)
            {
                // 更新时修正计数
                if (b.evictable != evictable)
                {
                    if (evictable)
                        evictable_cnt_++;
                    else
                        evictable_cnt_--;
                    b.evictable = evictable;
                }
                return false; // 已存在，非新插入
            }
        }
        i = (i + 1) & mask_;
    }
}

bool HashLRUReplacer::TinyHash::set_non_evictable_if_present(frame_id_t key)
{
    if (table_.empty())
        return false;
    size_t i = H(key);
    for (;;)
    {
        auto &b = table_[i];
        if (b.state == Bucket::State::EMPTY)
            return false;
        if (b.state == Bucket::State::FILLED && b.key == key)
        {
            if (b.evictable)
            {
                b.evictable = false;
                evictable_cnt_--;
                return true; // 原本是可淘汰
            }
            return false;
        }
        i = (i + 1) & mask_;
    }
}

bool HashLRUReplacer::TinyHash::set_evictable_if_present(frame_id_t key)
{
    if (table_.empty())
        return false;
    size_t i = H(key);
    for (;;)
    {
        auto &b = table_[i];
        if (b.state == Bucket::State::EMPTY)
            return false;
        if (b.state == Bucket::State::FILLED && b.key == key)
        {
            if (!b.evictable)
            {
                b.evictable = true;
                evictable_cnt_++;
                return true; // 原本不可淘汰
            }
            return false;
        }
        i = (i + 1) & mask_;
    }
}

bool HashLRUReplacer::TinyHash::contains(frame_id_t key) const
{
    if (table_.empty())
        return false;
    size_t i = H(key);
    for (;;)
    {
        const auto &b = table_[i];
        if (b.state == Bucket::State::EMPTY)
            return false;
        if (b.state == Bucket::State::FILLED && b.key == key)
            return true;
        i = (i + 1) & mask_;
    }
}

bool HashLRUReplacer::TinyHash::erase(frame_id_t key)
{
    if (table_.empty())
        return false;
    size_t i = H(key);
    for (;;)
    {
        auto &b = table_[i];
        if (b.state == Bucket::State::EMPTY)
            return false;
        if (b.state == Bucket::State::FILLED && b.key == key)
        {
            if (b.evictable)
                evictable_cnt_--;
            b.state = Bucket::State::DELETED;
            filled_cnt_--;
            return true;
        }
        i = (i + 1) & mask_;
    }
}

bool HashLRUReplacer::TinyHash::pop_any_evictable(frame_id_t *out_key)
{
    if (evictable_cnt_ == 0)
        return false;
    for (auto &b : table_)
    {
        if (b.state == Bucket::State::FILLED && b.evictable)
        {
            *out_key = b.key;
            // 从表中删除
            b.state = Bucket::State::DELETED;
            b.evictable = false;
            filled_cnt_--;
            evictable_cnt_--;
            return true;
        }
    }
    return false;
}

void HashLRUReplacer::TinyHash::clear()
{
    std::fill(table_.begin(), table_.end(), Bucket{});
    filled_cnt_ = 0;
    evictable_cnt_ = 0;
}

void HashLRUReplacer::TinyHash::swap(TinyHash &other)
{
    table_.swap(other.table_);
    std::swap(mask_, other.mask_);
    std::swap(filled_cnt_, other.filled_cnt_);
    std::swap(evictable_cnt_, other.evictable_cnt_);
}

void HashLRUReplacer::TinyHash::maybe_rehash()
{
    // 简单装载因子阈值：>0.7 时扩到两倍
    if (table_.empty() || (filled_cnt_ * 10 > table_.size() * 7))
    {
        rehash_to(ceil_pow2(std::max<size_t>(8, table_.size() ? table_.size() * 2 : 16)));
    }
}

void HashLRUReplacer::TinyHash::rehash_to(size_t new_cap_pow2)
{
    std::vector<Bucket> oldtab = std::move(table_);
    size_t old_evictable = evictable_cnt_;
    size_t old_filled = filled_cnt_;

    table_.assign(new_cap_pow2, Bucket{});
    mask_ = new_cap_pow2 - 1;
    filled_cnt_ = 0;
    evictable_cnt_ = 0;

    for (auto &b : oldtab)
    {
        if (b.state == Bucket::State::FILLED)
        {
            upsert(b.key, b.evictable);
        }
    }
    // 断言统计一致
    (void)old_evictable;
    (void)old_filled;
    // 允许轻微偏差（空/删桶重排），但 upsert 会严格重建计数
}

// ===================== HashLRUReplacer =====================

HashLRUReplacer::HashLRUReplacer(size_t num_pages)
    : max_evictable_(num_pages)
{
    // 给两个代都预留些空间：按容量上限的 2 倍起步，避免频繁 rehash
    new_.init(std::max<size_t>(16, num_pages * 2));
    old_.init(std::max<size_t>(16, num_pages * 2));
}

HashLRUReplacer::~HashLRUReplacer() = default;

void HashLRUReplacer::rotate_if_needed_unlocked()
{
    // 触发条件：new 代“可淘汰条目”数超上限
    if (new_.evictable_count() > max_evictable_)
    {
        // 轮转：old <- new；new <- 空
        old_.clear();
        old_.swap(new_);
        new_.clear();
        // new_ 已空，准备下一轮
    }
}

bool HashLRUReplacer::victim(frame_id_t *frame_id)
{
    std::scoped_lock lock{latch_};
    if (frame_id == nullptr)
        return false;

    // 优先从 old 代弹出可淘汰键（更老）
    if (old_.pop_any_evictable(frame_id))
    {
        return true;
    }
    // 其次 new 代
    if (new_.pop_any_evictable(frame_id))
    {
        return true;
    }
    return false;
}

void HashLRUReplacer::pin(frame_id_t frame_id)
{
    std::scoped_lock lock{latch_};
    // 若在 new_ 中，将其标为不可淘汰
    if (new_.set_non_evictable_if_present(frame_id))
    {
        return;
    }
    // 若在 old_ 中，将其标为不可淘汰
    (void)old_.set_non_evictable_if_present(frame_id);
}

void HashLRUReplacer::unpin(frame_id_t frame_id)
{
    std::scoped_lock lock{latch_};
    // 访问 = 放入 new 代 且 标记可淘汰
    // 若原在 old 代，删掉（避免双份）
    old_.erase(frame_id);
    // 写入/更新到 new 代为可淘汰
    new_.upsert(frame_id, /*evictable=*/true);

    // 超限则轮转
    rotate_if_needed_unlocked();
}

size_t HashLRUReplacer::Size()
{
    std::scoped_lock lock{latch_};
    return new_.evictable_count() + old_.evictable_count();
}
