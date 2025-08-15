#include "ARC_hash.h"

ARC_HashReplacer::ARC_HashReplacer(size_t num_pages)
    : c_(num_pages), p_(0), B1_set_(num_pages), B2_set_(num_pages), table_(num_pages) {}

size_t ARC_HashReplacer::Size()
{
    std::scoped_lock lk{latch_};
    return T1_.size() + T2_.size();
}

void ARC_HashReplacer::remove_from_queue(frame_id_t x, Node &n)
{
    if (n.where == Where::T1)
    {
        T1_.erase(n.it);
    }
    else if (n.where == Where::T2)
    {
        T2_.erase(n.it);
    }
    n.where = Where::NONE;
}

void ARC_HashReplacer::push_front_T1(frame_id_t x, Node &n)
{
    n.where = Where::T1;
    T1_.push_front(x);
    n.it = T1_.begin();
}

void ARC_HashReplacer::push_front_T2(frame_id_t x, Node &n)
{
    n.where = Where::T2;
    T2_.push_front(x);
    n.it = T2_.begin();
}

void ARC_HashReplacer::ghost_add_B1(frame_id_t x)
{
    if (B1_set_.insert(x))
    {
        B1_lru_.push_front(x);
        // 限制总幽灵量不超过 c_
        ghost_trim();
    }
}

void ARC_HashReplacer::ghost_add_B2(frame_id_t x)
{
    if (B2_set_.insert(x))
    {
        B2_lru_.push_front(x);
        ghost_trim();
    }
}

void ARC_HashReplacer::ghost_trim()
{
    // 保证 |B1| + |B2| <= c_
    while (B1_set_.size() + B2_set_.size() > c_)
    {
        // 淘汰更老的幽灵（从各自 LRU 尾部清理，优先更长的那个）
        if (B1_lru_.size() >= B2_lru_.size())
        {
            auto x = B1_lru_.back();
            B1_lru_.pop_back();
            B1_set_.erase(x);
        }
        else
        {
            auto x = B2_lru_.back();
            B2_lru_.pop_back();
            B2_set_.erase(x);
        }
    }
}

// ARC 的 Replace：当 resident 达到容量时调用，根据 p_ 决定驱逐 T1 或 T2
frame_id_t ARC_HashReplacer::replace(bool preferB2)
{
    // 如果 T1 至少有 1 且（|T1|>p_ 或（preferB2 且 |T1|==p_）），从 T1 末尾逐出到 B1
    if (!T1_.empty() && (T1_.size() > p_ || (preferB2 && T1_.size() == p_)))
    {
        auto x = T1_.back();
        T1_.pop_back();
        // 移至 B1（幽灵），并从 table_ 移除
        if (auto n = table_.find(x))
        {
            n->evictable = false;
            n->where = Where::NONE;
            table_.erase(x);
        }
        ghost_add_B1(x);
        return x;
    }
    // 否则从 T2 末尾逐出到 B2
    assert(!T2_.empty());
    auto x = T2_.back();
    T2_.pop_back();
    if (auto n = table_.find(x))
    {
        n->evictable = false;
        n->where = Where::NONE;
        table_.erase(x);
    }
    ghost_add_B2(x);
    return x;
}

bool ARC_HashReplacer::victim(frame_id_t *frame_id)
{
    std::scoped_lock lk{latch_};
    if (frame_id == nullptr)
        return false;

    // 若无可驱逐页
    if (resident_size() == 0)
        return false;

    // 选择驱逐页并放入幽灵集合
    bool preferB2 = false; // 当访问命中 B2 时会倾向驱逐 T1
    *frame_id = replace(preferB2);
    return true;
}

void ARC_HashReplacer::pin(frame_id_t frame_id)
{
    std::scoped_lock lk{latch_};
    if (auto n = table_.find(frame_id))
    {
        if (!n->evictable)
            return;
        remove_from_queue(frame_id, *n);
        n->evictable = false; // 固定不可淘汰
    }
}

void ARC_HashReplacer::unpin(frame_id_t frame_id)
{
    std::scoped_lock lk{latch_};

    // 1) 若在幽灵 B1：提升为频繁并增大 p_
    if (B1_set_.contains(frame_id))
    {
        // 自适应：p = min(p + max(1, |B2|/|B1|), c)
        size_t inc = std::max<size_t>(1, B2_set_.size() == 0 ? 1 : (B2_set_.size() / std::max<size_t>(1, B1_set_.size())));
        p_ = std::min(c_, p_ + inc);
        // 在 resident 满时，优先根据 B2 倾向驱逐 T1
        if (resident_size() >= c_)
            (void)replace(true);
        // 从 B1 移除幽灵记录
        B1_set_.erase(frame_id);
        // 落入 T2（成为频繁）
        Node init;
        init.evictable = true;
        push_front_T2(frame_id, init);
        table_.upsert(frame_id, init);
        return;
    }

    // 2) 若在幽灵 B2：提升为频繁并减小 p_
    if (B2_set_.contains(frame_id))
    {
        size_t dec = std::max<size_t>(1, B1_set_.size() == 0 ? 1 : (B1_set_.size() / std::max<size_t>(1, B2_set_.size())));
        p_ = (dec > p_) ? 0 : (p_ - dec);
        if (resident_size() >= c_)
            (void)replace(false);
        B2_set_.erase(frame_id);
        Node init;
        init.evictable = true;
        push_front_T2(frame_id, init);
        table_.upsert(frame_id, init);
        return;
    }

    // 3) 若已经在缓存中（T1/T2）：按照 ARC 规则更新为更“热”
    if (auto n = table_.find(frame_id))
    {
        // 标记可淘汰（unpin 表示使用完毕）
        n->evictable = true;
        if (n->where == Where::T1)
        {
            // T1 命中 => 提升到 T2 头
            remove_from_queue(frame_id, *n);
            push_front_T2(frame_id, *n);
        }
        else if (n->where == Where::T2)
        {
            // T2 命中 => 移到 T2 头
            T2_.erase(n->it);
            T2_.push_front(frame_id);
            n->it = T2_.begin();
        }
        else
        {
            // NONE：此前被 pin 过，现在释放，按首次载入走 T1
            push_front_T1(frame_id, *n);
        }
        return;
    }

    // 4) 第一次看到该页：新页放入 T1 头。必要时触发驱逐，驱逐策略随 p_ 自适应
    if (resident_size() >= c_)
    {
        // 新页通常倾向于淘汰 T1 尾（防扫描污染）；若 T1 已经很小，则淘汰 T2 尾
        (void)replace(false);
    }

    Node init;
    init.evictable = true;
    push_front_T1(frame_id, init);
    table_.upsert(frame_id, init);
}
