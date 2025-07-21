/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "ix_index_handle.h"

#include "ix_scan.h"

/**
 * @brief 在当前node中查找第一个>=target的key_idx
 *
 * @return key_idx，范围为[0,num_key)，如果返回的key_idx=num_key，则表示target大于最后一个key
 * @note 返回key index（同时也是rid index），作为slot no
 */
int IxNodeHandle::lower_bound(const char *target) const
{
    // Todo:
    // 查找当前节点中第一个大于等于target的key，并返回key的位置给上层
    // 提示: 可以采用多种查找方式，如顺序遍历、二分查找等；使用ix_compare()函数进行比较
    // int left = 0, right = page_hdr->num_key;
    // while (left < right)
    // {
    //     int mid = left + ((right - left) >> 1);
    //     if (ix_compare(get_key(mid), target, file_hdr->col_types_, file_hdr->col_lens_) < 0)
    //         left = mid + 1;
    //     else
    //         right = mid;
    // }
    // if(left==page_hdr->num_key&&page_hdr->num_key!=0)left=page_hdr->num_key-1;
    // return left;
    for (int i = 0; i < page_hdr->num_key; ++i) {
        if (ix_compare(get_key(i), target, file_hdr->col_types_, file_hdr->col_lens_) >= 0) {
            return i;
        }
    }
    // 如果所有key都小于target，则返回num_key
    return page_hdr->num_key;
}

/**
 * @brief 在当前node中查找第一个>target的key_idx
 *
 * @return key_idx，范围为[1,num_key)，如果返回的key_idx=num_key，则表示target大于等于最后一个key
 * @note 注意此处的范围从1开始
 */
int IxNodeHandle::upper_bound(const char *target) const
{
    // Todo:
    // 查找当前节点中第一个大于target的key，并返回key的位置给上层
    // 提示: 可以采用多种查找方式：顺序遍历、二分查找等；使用ix_compare()函数进行比较
    int left = 0, right = page_hdr->num_key;
    while (left < right)
    {
        int mid = left + ((right - left) >> 1);
        if (ix_compare(get_key(mid), target, file_hdr->col_types_, file_hdr->col_lens_) <= 0)
            left = mid + 1;
        else
            right = mid;
    }
    return left;
}

/**
 * @brief 用于叶子结点根据key来查找该结点中的键值对
 * 值value作为传出参数，函数返回是否查找成功
 *
 * @param key 目标key
 * @param[out] value 传出参数，目标key对应的Rid
 * @return 目标key是否存在
 */
bool IxNodeHandle::leaf_lookup(const char *key, Rid **value)
{
    // Todo:
    // 1. 在叶子节点中获取目标key所在位置
    // 2. 判断目标key是否存在
    // 3. 如果存在，获取key对应的Rid，并赋值给传出参数value
    // 提示：可以调用lower_bound()和get_rid()函数。
    auto index = lower_bound(key);
    // std::cout<<"get key:"<<*reinterpret_cast<const int *>(get_key(index))<<std::endl;
    // std::cout<<"keys:"<<*reinterpret_cast<const int *>(key)<<std::endl;
    if (index < page_hdr->num_key &&memcmp(get_key(index), key, file_hdr->col_tot_len_) == 0)
    {
        *value = get_rid(index);
        return true;
    }
    return false;
}

/**
 * 用于内部结点（非叶子节点）查找目标key所在的孩子结点（子树）
 * @param key 目标key
 * @return page_id_t 目标key所在的孩子节点（子树）的存储页面编号
 */
page_id_t IxNodeHandle::internal_lookup(const char *key)
{
    // Todo:
    // 1. 查找当前非叶子节点中目标key所在孩子节点（子树）的位置
    // 2. 获取该孩子节点（子树）所在页面的编号
    // 3. 返回页面编号
    auto index = lower_bound(key);
    std::vector<int> tmp;
    for(int i=0;i<page_hdr->num_key;++i)tmp.push_back(*reinterpret_cast<const int *>(get_key(i)));
    if (index <= page_hdr->num_key && memcmp(get_key(index), key, file_hdr->col_tot_len_) == 0)
        return value_at(index+1);
    if (index == 0)
        return value_at(index);
    return value_at(index);
}

/**
 * @brief 在指定位置插入n个连续的键值对
 * 将key的前n位插入到原来keys中的pos位置；将rid的前n位插入到原来rids中的pos位置
 *
 * @param pos 要插入键值对的位置
 * @param (key, rid) 连续键值对的起始地址，也就是第一个键值对，可以通过(key, rid)来获取n个键值对
 * @param n 键值对数量
 * @note [0,pos)           [pos,num_key)
 *                            key_slot
 *                            /      \
 *                           /        \
 *       [0,pos)     [pos,pos+n)   [pos+n,num_key+n)
 *                      key           key_slot
 */
void IxNodeHandle::insert_pairs(int pos, const char *key, const Rid *rid, int n)
{
    assert(pos >= 0 && pos <= page_hdr->num_key && n >= 0);
    
    if (is_leaf_page()) {
        // 叶子节点：键和值一一对应
        int keys_to_move = page_hdr->num_key - pos;
        
        // 移动键
        if (keys_to_move > 0) {
            char *key_start = keys + pos * file_hdr->col_tot_len_;
            memmove(key_start + n * file_hdr->col_tot_len_, key_start, keys_to_move * file_hdr->col_tot_len_);
        }
        
        // 移动值
        if (keys_to_move > 0) {
            char *rid_start = (char *)rids + pos * sizeof(Rid);
            memmove(rid_start + n * sizeof(Rid), rid_start, keys_to_move * sizeof(Rid));
        }
        
        // 插入新的键值对
        memcpy(keys + pos * file_hdr->col_tot_len_, key, n * file_hdr->col_tot_len_);
        memcpy((char *)rids + pos * sizeof(Rid), rid, n * sizeof(Rid));
    } else {
        // 内部节点：n个键，n+1个子指针
        int keys_to_move = page_hdr->num_key - pos;
        int rids_to_move = page_hdr->num_key + 1 - pos;
        
        // 移动键
        if (keys_to_move > 0) {
            char *key_start = keys + pos * file_hdr->col_tot_len_;
            memmove(key_start + n * file_hdr->col_tot_len_, key_start, keys_to_move * file_hdr->col_tot_len_);
        }
        
        // 移动子指针（从pos+1开始移动）
        if (rids_to_move > 1) {
            char *rid_start = (char *)rids + (pos + 1) * sizeof(Rid);
            memmove(rid_start + n * sizeof(Rid), rid_start, (rids_to_move - 1) * sizeof(Rid));
        }
        
        // 插入新的键
        memcpy(keys + pos * file_hdr->col_tot_len_, key, n * file_hdr->col_tot_len_);
        // 插入新的子指针（在pos+1位置）
        memcpy((char *)rids + (pos + 1) * sizeof(Rid), rid, n * sizeof(Rid));
    }
    
    page_hdr->num_key += n;
}

/**
 * @brief 用于在结点中插入单个键值对。
 * 函数返回插入后的键值对数量
 *
 * @param (key, value) 要插入的键值对
 * @return int 键值对数量
 */
int IxNodeHandle::insert(const char *key, const Rid &value)
{
    // Todo:
    // 1. 查找要插入的键值对应该插入到当前节点的哪个位置
    // 2. 如果key重复则不插入
    // 3. 如果key不重复则插入键值对
    // 4. 返回完成插入操作之后的键值对数量
    int pos = lower_bound(key);
    if (pos >= page_hdr->num_key)
    {
        insert_pairs(pos, key, &value, 1);
        return page_hdr->num_key;
    }
    if (memcmp(get_key(pos), key, file_hdr->col_tot_len_) != 0)
        insert_pairs(pos, key, &value, 1);
    return page_hdr->num_key;
}

/**
 * @brief 用于在结点中的指定位置删除单个键值对
 *
 * @param pos 要删除键值对的位置
 */
void IxNodeHandle::erase_pair(int pos)
{
    // Todo:
    // 1. 删除该位置的key
    // 2. 删除该位置的rid
    // 3. 更新结点的键值对数量
    if (pos < 0 || pos >= page_hdr->num_key)
    {
        assert(false && "Invalid position in erase_pair");
        return;
    }
    if (pos == page_hdr->num_key - 1)
    {
        --page_hdr->num_key;
        return;
    }
    int keys_to_move = page_hdr->num_key - pos - 1;
    char *key_start = keys + pos * file_hdr->col_tot_len_;
    memmove(key_start, key_start + file_hdr->col_tot_len_,
            keys_to_move * file_hdr->col_tot_len_);
    char *rid_start = (char *)rids + pos * sizeof(Rid);
    int rids_to_move = is_leaf_page() ? keys_to_move : keys_to_move + 1;
    if (rids_to_move > 0)
    {
        memmove(rid_start, rid_start + sizeof(Rid),
                rids_to_move * sizeof(Rid));
    }
    --page_hdr->num_key;
}

/**
 * @brief 用于在结点中删除指定key的键值对。函数返回删除后的键值对数量
 *
 * @param key 要删除的键值对key值
 * @return 完成删除操作后的键值对数量
 */
int IxNodeHandle::remove(const char *key)
{
    // Todo:
    // 1. 查找要删除键值对的位置
    // 2. 如果要删除的键值对存在，删除键值对
    // 3. 返回完成删除操作后的键值对数量
    int pos = lower_bound(key);
    if (pos < page_hdr->num_key && ix_compare(get_key(pos), key, file_hdr->col_types_, file_hdr->col_lens_) == 0)
        erase_pair(pos);
    return page_hdr->num_key;
}

IxIndexHandle::IxIndexHandle(DiskManager *disk_manager, BufferPoolManager *buffer_pool_manager, int fd)
    : disk_manager_(disk_manager), buffer_pool_manager_(buffer_pool_manager), fd_(fd)
{
    // init file_hdr_
    disk_manager_->read_page(fd, IX_FILE_HDR_PAGE, (char *)&file_hdr_, sizeof(file_hdr_));
    char *buf = new char[PAGE_SIZE];
    memset(buf, 0, PAGE_SIZE);
    disk_manager_->read_page(fd, IX_FILE_HDR_PAGE, buf, PAGE_SIZE);
    file_hdr_ = new IxFileHdr();
    file_hdr_->deserialize(buf);
    
    delete[] buf; // 缺少这行，导致内存泄漏
    
    // disk_manager管理的fd对应的文件中，设置从file_hdr_->num_pages开始分配page_no
    int now_page_no = disk_manager_->get_fd2pageno(fd);
    disk_manager_->set_fd2pageno(fd, now_page_no + 3);//这里设置为+3 的原因是前几个page是记录辕信息的
}

/**
 * @brief 用于查找指定键所在的叶子结点
 * @param key 要查找的目标key值
 * @param operation 查找到目标键值对后要进行的操作类型
 * @param transaction 事务参数，如果不需要则默认传入nullptr
 * @return [leaf node] and [root_is_latched] 返回目标叶子结点以及根结点是否加锁
 * @note need to Unlatch and unpin the leaf node outside!
 * 注意：用了FindLeafPage之后一定要unlatch叶结点，否则下次latch该结点会堵塞！
 */
std::pair<IxNodeHandle *, bool> IxIndexHandle::find_leaf_page(const char *key, Operation operation,
                                                              Transaction *transaction, bool find_first)
{
    // Todo:
    // 1. 获取根节点
    // 2. 从根节点开始不断向下查找目标key
    // 3. 找到包含该key值的叶子结点停止查找，并返回叶子节点
    if (file_hdr_->root_page_ == INVALID_PAGE_ID) {
        return {nullptr, false};
    }
    std::unique_ptr<IxNodeHandle> node(fetch_node(file_hdr_->root_page_));
    while (!node->is_leaf_page())
    {
        page_id_t child_page = node->internal_lookup(key);
        std::unique_ptr<IxNodeHandle> child(fetch_node(child_page));
        buffer_pool_manager_->unpin_page(node->get_page_id(), false);
        node = std::move(child);
    }
    return std::make_pair(node.release(), false);
}

/**
 * @brief 用于查找指定键在叶子结点中的对应的值result
 *
 * @param key 查找的目标key值
 * @param result 用于存放结果的容器
 * @param transaction 事务指针
 * @return bool 返回目标键值对是否存在
 */
bool IxIndexHandle::get_value(const char *key, std::vector<Rid> *result, Transaction *transaction)
{
    // Todo:
    // 1. 获取目标key值所在的叶子结点
    // 2. 在叶子节点中查找目标key值的位置，并读取key对应的rid
    // 3. 把rid存入result参数中
    // 提示：使用完buffer_pool提供的page之后，记得unpin page；记得处理并发的上锁
    if (file_hdr_->root_page_ == INVALID_PAGE_ID) {
        return false;
    }
    std::pair<IxNodeHandle *, bool> leaf = find_leaf_page(key, Operation::FIND, transaction);
    std::unique_ptr<IxNodeHandle> node(leaf.first);
    Rid *rid = nullptr;
    bool is_success = node->leaf_lookup(key, &rid);
    if (is_success)
        result->push_back(*rid);
    buffer_pool_manager_->unpin_page(node->get_page_id(), false);
    return is_success;
}

/**
 * @brief  将传入的一个node拆分(Split)成两个结点，在node的右边生成一个新结点new node
 * @param node 需要拆分的结点
 * @return 拆分得到的new_node
 * @note need to unpin the new node outside
 * 注意：本函数执行完毕后，原node和new node都需要在函数外面进行unpin
 */
IxNodeHandle *IxIndexHandle::split(IxNodeHandle *node)
{
    // Todo:
    // 1. 将原结点的键值对平均分配，右半部分分裂为新的右兄弟结点
    //    需要初始化新节点的page_hdr内容
    // 2. 如果新的右兄弟结点是叶子结点，更新新旧节点的prev_leaf和next_leaf指针
    //    为新节点分配键值对，更新旧节点的键值对数记录
    // 3. 如果新的右兄弟结点不是叶子结点，更新该结点的所有孩子结点的父节点信息(使用IxIndexHandle::maintain_child())
    IxNodeHandle *new_node = create_node();
    new_node->page_hdr->is_leaf = node->page_hdr->is_leaf;
    new_node->page_hdr->parent = node->page_hdr->parent;
    int old_size = node->get_size();
    int mid = old_size >> 1;
    int move_count = old_size - mid;
    new_node->insert_pairs(0, node->get_key(mid), node->get_rid(mid), move_count);
    node->page_hdr->num_key = mid;
    if (new_node->is_leaf_page())
    {
        new_node->page_hdr->prev_leaf = node->get_page_no();
        new_node->page_hdr->next_leaf = node->page_hdr->next_leaf;
        node->page_hdr->next_leaf = new_node->get_page_no();
        if (new_node->page_hdr->next_leaf != IX_NO_PAGE)
        {
        IxNodeHandle *next_node = fetch_node(new_node->page_hdr->next_leaf);
        next_node->page_hdr->prev_leaf = new_node->get_page_no();
        buffer_pool_manager_->unpin_page(next_node->get_page_id(), true);
        }
        else
        {
            file_hdr_->last_leaf_ = new_node->get_page_no();
        }
    }
    else
    {
        for (int i = 0; i < new_node->get_size(); ++i)
        {
            maintain_child(new_node, i);
        }
    }
    buffer_pool_manager_->unpin_page(new_node->get_page_id(), true);

    return new_node;
}

IxNodeHandle *IxIndexHandle::split_internal(IxNodeHandle *node, char *promote_key)
{
    IxNodeHandle *new_node = create_node();
    new_node->page_hdr->is_leaf = false;
    new_node->page_hdr->parent = node->page_hdr->parent;
    
    int old_size = node->get_size();
    int mid = old_size >> 1;
    
    // 保存中间键作为提升键
    memcpy(promote_key, node->get_key(mid), file_hdr_->col_tot_len_);
    
    // 内部节点分裂：
    // 原节点保留 [0, mid-1] 的键和 [0, mid] 的子指针
    // 中间键 mid 被提升到父节点（不复制到任何子节点）
    // 新节点获得 [mid+1, old_size-1] 的键和 [mid+1, old_size] 的子指针
    
    int new_node_key_count = old_size - mid - 1;
    
    // 设置新节点的第一个子指针（这是提升键的右子树）
    new_node->set_rid(0, *node->get_rid(mid + 1));
    
    // 移动键和子指针到新节点
    for (int i = 0; i < new_node_key_count; i++) {
        new_node->set_key(i, node->get_key(mid + 1 + i));
        new_node->set_rid(i + 1, *node->get_rid(mid + 2 + i));
    }
    
    new_node->page_hdr->num_key = new_node_key_count;
    node->page_hdr->num_key = mid;  // 原节点只保留到mid-1
    
    // 更新新节点所有子节点的父指针
    for (int i = 0; i <= new_node->get_size(); i++) {
        maintain_child(new_node, i);
    }
    
    return new_node;
}


/**
 * @brief Insert key & value pair into internal page after split
 * 拆分(Split)后，向上找到old_node的父结点
 * 将new_node的第一个key插入到父结点，其位置在 父结点指向old_node的孩子指针 之后
 * 如果插入后>=maxsize，则必须继续拆分父结点，然后在其父结点的父结点再插入，即需要递归
 * 直到找到的old_node为根结点时，结束递归（此时将会新建一个根R，关键字为key，old_node和new_node为其孩子）
 *
 * @param (old_node, new_node) 原结点为old_node，old_node被分裂之后产生了新的右兄弟结点new_node
 * @param key 要插入parent的key
 * @note 一个结点插入了键值对之后需要分裂，分裂后左半部分的键值对保留在原结点，在参数中称为old_node，
 * 右半部分的键值对分裂为新的右兄弟节点，在参数中称为new_node（参考Split函数来理解old_node和new_node）
 * @note 本函数执行完毕后，new node和old node都需要在函数外面进行unpin
 */
void IxIndexHandle::insert_into_parent(IxNodeHandle *old_node, const char *key, IxNodeHandle *new_node,
                                       Transaction *transaction)
{
    if (old_node->is_root_page())
    {
        auto new_root = create_node();
        new_root->page_hdr->is_leaf = false;
        new_root->page_hdr->parent = INVALID_PAGE_ID;
        new_root->page_hdr->num_key = 1;  // 只有一个键
        
        // 设置键和子指针：[child0, key, child1]
        new_root->set_key(0, key);
        new_root->set_rid(0, {old_node->get_page_no(), -1});  // 第0个子指针
        new_root->set_rid(1, {new_node->get_page_no(), -1});  // 第1个子指针
        
        old_node->page_hdr->parent = new_root->get_page_no();
        new_node->page_hdr->parent = new_root->get_page_no();
        file_hdr_->root_page_ = new_root->get_page_no();
        
        buffer_pool_manager_->unpin_page(new_root->get_page_id(), true);
    }
    else
    {
        auto parent = fetch_node(old_node->get_parent_page_no());
        parent->insert(key, {new_node->get_page_no(), -1});
        
        if (parent->get_size() == parent->get_max_size()-1)
        {
            // HQZ: 这里存在问题，因为内部节点上传的不是根节点的key 而是分离的key ，所以针对内部节点的分裂需要重新写一个split函数
            // auto spilt_parent = split(parent);
            // insert_into_parent(parent, spilt_parent->get_key(0), spilt_parent, transaction);
            char * promote_key=new char[file_hdr_->col_tot_len_];
            auto spilt_parent = split_internal(parent, promote_key);
            insert_into_parent(parent, promote_key, spilt_parent, transaction);
            buffer_pool_manager_->unpin_page(spilt_parent->get_page_id(), true);
            delete []promote_key;
        }
        buffer_pool_manager_->unpin_page(parent->get_page_id(), true);
    }
}

/**
 * @brief 将指定键值对插入到B+树中
 * @param (key, value) 要插入的键值对
 * @param transaction 事务指针
 * @return page_id_t 插入到的叶结点的page_no
 */
page_id_t IxIndexHandle::insert_entry(const char *key, const Rid &value, Transaction *transaction)
{
    // Todo:
    // 1. 查找key值应该插入到哪个叶子节点
    // 2. 在该叶子节点中插入键值对
    // 3. 如果结点已满，分裂结点，并把新结点的相关信息插入父节点
    // 提示：记得unpin page；若当前叶子节点是最右叶子节点，则需要更新file_hdr_.last_leaf；记得处理并发的上锁
    
    // if (transaction)
    //     std::scoped_lock<std::mutex> lock(root_latch_);
    //目前直接上唯一锁
    std::scoped_lock<std::mutex> lock(root_latch_);
    auto [leaf_node, root_is_latched] = find_leaf_page(key, Operation::INSERT, transaction);
    if (leaf_node == nullptr) {
        leaf_node = create_node();
        leaf_node->page_hdr->is_leaf = true;
        leaf_node->page_hdr->parent = IX_NO_PAGE;
        leaf_node->page_hdr->num_key=0;
        leaf_node->page_hdr->next_leaf=INVALID_PAGE_ID;
        file_hdr_->root_page_ = leaf_node->get_page_no();
        file_hdr_->first_leaf_ = leaf_node->get_page_no();
        file_hdr_->last_leaf_ = leaf_node->get_page_no();
    }
    int before_size = leaf_node->get_size();
    leaf_node->insert(key, value);
    bool is_inserted = before_size < leaf_node->get_size();
    if (leaf_node->get_size() == leaf_node->get_max_size()-1 && is_inserted)
    {
        auto new_node = split(leaf_node);
        if (file_hdr_->last_leaf_ == leaf_node->get_page_no())
        {
            file_hdr_->last_leaf_ = new_node->get_page_no();
        }
        //std::cout << "key(int): " << *reinterpret_cast<const int*>(new_node->get_key(0)) << std::endl;
        insert_into_parent(leaf_node, new_node->get_key(0), new_node, transaction);
        buffer_pool_manager_->unpin_page(new_node->get_page_id(), is_inserted);
        return leaf_node->get_page_no();
    }
    buffer_pool_manager_->unpin_page(leaf_node->get_page_id(), is_inserted);
    // 返回值未考虑分裂的情况
    return leaf_node->get_page_no();
}

/**
 * @brief 用于删除B+树中含有指定key的键值对
 * @param key 要删除的key值
 * @param transaction 事务指针
 */
bool IxIndexHandle::delete_entry(const char *key, Transaction *transaction)
{
    // Todo:
    // 1. 获取该键值对所在的叶子结点
    // 2. 在该叶子结点中删除键值对
    // 3. 如果删除成功需要调用CoalesceOrRedistribute来进行合并或重分配操作，并根据函数返回结果判断是否有结点需要删除
    // 4. 如果需要并发，并且需要删除叶子结点，则需要在事务的delete_page_set中添加删除结点的对应页面；记得处理并发的上锁
    std::scoped_lock<std::mutex> lock(root_latch_);
    std::pair<IxNodeHandle *, bool> leaf = find_leaf_page(key, Operation::DELETE, transaction);
    std::unique_ptr<IxNodeHandle> node(leaf.first);
    node->remove(key);
    if (memcmp(node->get_key(0), key, file_hdr_->col_tot_len_) == 0)
        maintain_parent(node.get());
    bool root_is_latched = false;
    auto is_coalesce_or_redistribute_succ = coalesce_or_redistribute(node.get(), transaction, &root_is_latched);
    if (is_coalesce_or_redistribute_succ)
    {
        if (root_is_latched)
            root_latch_.unlock();
        if (transaction != nullptr)
            transaction->append_index_deleted_page(node->page);
    }
    buffer_pool_manager_->unpin_page(node->get_page_id(), true);
    return true;
}

/**
 * @brief 用于处理合并和重分配的逻辑，用于删除键值对后调用
 *
 * @param node 执行完删除操作的结点
 * @param transaction 事务指针
 * @param root_is_latched 传出参数：根节点是否上锁，用于并发操作
 * @return 是否需要删除结点
 * @note User needs to first find the sibling of input page.
 * If sibling's size + input page's size >= 2 * page's minsize, then redistribute.
 * Otherwise, merge(Coalesce).
 */
bool IxIndexHandle::coalesce_or_redistribute(IxNodeHandle *node, Transaction *transaction, bool *root_is_latched)
{
    // Todo:
    // 1. 判断node结点是否为根节点
    //    1.1 如果是根节点，需要调用AdjustRoot() 函数来进行处理，返回根节点是否需要被删除
    //    1.2 如果不是根节点，并且不需要执行合并或重分配操作，则直接返回false，否则执行2
    // 2. 获取node结点的父亲结点
    // 3. 寻找node结点的兄弟结点（优先选取前驱结点）
    // 4. 如果node结点和兄弟结点的键值对数量之和，能够支撑两个B+树结点（即node.size+neighbor.size >=
    // NodeMinSize*2），则只需要重新分配键值对（调用Redistribute函数）
    // 5. 如果不满足上述条件，则需要合并两个结点，将右边的结点合并到左边的结点（调用Coalesce函数）
    if (node->is_root_page())
        return adjust_root(node);
    else if (node->get_size() >= (file_hdr_->btree_order_ >> 1))
        return false;
    auto parent = fetch_node(node->get_parent_page_no());
    auto index = parent->find_child(node);
    IxNodeHandle *sibling_node = nullptr;
    if (index == 0)
        sibling_node = fetch_node(parent->value_at(1));
    else
        sibling_node = fetch_node(parent->value_at(index - 1));
    bool is_success = false;
    if (node->get_size() + sibling_node->get_size() >= file_hdr_->btree_order_) {
        if (node->is_leaf_page()) {
            redistribute(sibling_node, node, parent, index);
        } else {
            redistribute_internal(sibling_node, node, parent, index);
        }
    } else {
        if (node->is_leaf_page()) {
            is_success = coalesce(&sibling_node, &node, &parent, index, transaction, root_is_latched);
        } else {
            is_success = coalesce_internal(&sibling_node, &node, &parent, index, transaction, root_is_latched);
        }
    }
    buffer_pool_manager_->unpin_page(parent->get_page_id(), true);
    buffer_pool_manager_->unpin_page(sibling_node->get_page_id(), true);
    return is_success;
}

/**
 * @brief 用于当根结点被删除了一个键值对之后的处理
 * @param old_root_node 原根节点
 * @return bool 根结点是否需要被删除
 * @note size of root page can be less than min size and this method is only called within coalesce_or_redistribute()
 */
bool IxIndexHandle::adjust_root(IxNodeHandle *old_root_node)
{
    // Todo:
    // 1. 如果old_root_node是内部结点，并且大小为1，则直接把它的孩子更新成新的根结点
    // 2. 如果old_root_node是叶结点，且大小为0，则直接更新root page
    // 3. 除了上述两种情况，不需要进行操作
    bool is_success = false;
    if (old_root_node->is_leaf_page() && old_root_node->get_size() == 0)
    {
        release_node_handle(*old_root_node);
        file_hdr_->root_page_ = INVALID_PAGE_ID;
        is_success = true;
    }
    else if (old_root_node->get_size() == 0)
    {
        auto new_root(fetch_node(old_root_node->value_at(0)));
        new_root->set_parent_page_no(INVALID_PAGE_ID);
        file_hdr_->root_page_ = new_root->get_page_no();
        buffer_pool_manager_->unpin_page(new_root->get_page_id(), true);
        is_success = true;
    }

    return is_success;
}

/**
 * @brief 重新分配node和兄弟结点neighbor_node的键值对
 * Redistribute key & value pairs from one page to its sibling page. If index == 0, move sibling page's first key
 * & value pair into end of input "node", otherwise move sibling page's last key & value pair into head of input "node".
 *
 * @param neighbor_node sibling page of input "node"
 * @param node input from method coalesceOrRedistribute()
 * @param parent the parent of "node" and "neighbor_node"
 * @param index node在parent中的rid_idx
 * @note node是之前刚被删除过一个key的结点
 * index=0，则neighbor是node后继结点，表示：node(left)      neighbor(right)
 * index>0，则neighbor是node前驱结点，表示：neighbor(left)  node(right)
 * 注意更新parent结点的相关kv对
 */
void IxIndexHandle::redistribute(IxNodeHandle *neighbor_node, IxNodeHandle *node, IxNodeHandle *parent, int index)
{
    // Todo:
    // 1. 通过index判断neighbor_node是否为node的前驱结点
    // 2. 从neighbor_node中移动一个键值对到node结点中
    // 3. 更新父节点中的相关信息，并且修改移动键值对对应孩字结点的父结点信息（maintain_child函数）
    // 注意：neighbor_node的位置不同，需要移动的键值对不同，需要分类讨论
    if (index == 0)
    {
        node->insert_pairs(node->get_size(), neighbor_node->get_key(0), neighbor_node->get_rid(0), 1);
        neighbor_node->erase_pair(0);
        parent->set_key(1, neighbor_node->get_key(0));
        maintain_child(node, node->get_size() - 1);
    }
    else
    {
        node->insert_pairs(0, neighbor_node->get_key(neighbor_node->get_size() - 1), neighbor_node->get_rid(neighbor_node->get_size() - 1), 1);
        neighbor_node->erase_pair(neighbor_node->get_size() - 1);
        parent->set_key(index, node->get_key(0));
        maintain_child(node, 0);
    }
}

/**
 * @brief 合并(Coalesce)函数是将node和其直接前驱进行合并，也就是和它左边的neighbor_node进行合并；
 * 假设node一定在右边。如果上层传入的index=0，说明node在左边，那么交换node和neighbor_node，保证node在右边；合并到左结点，实际上就是删除了右结点；
 * Move all the key & value pairs from one page to its sibling page, and notify buffer pool manager to delete this page.
 * Parent page must be adjusted to take info of deletion into account. Remember to deal with coalesce or redistribute
 * recursively if necessary.
 *
 * @param neighbor_node sibling page of input "node" (neighbor_node是node的前结点)
 * @param node input from method coalesceOrRedistribute() (node结点是需要被删除的)
 * @param parent parent page of input "node"
 * @param index node在parent中的rid_idx
 * @return true means parent node should be deleted, false means no deletion happend
 * @note Assume that *neighbor_node is the left sibling of *node (neighbor -> node)
 */
bool IxIndexHandle::coalesce(IxNodeHandle **neighbor_node, IxNodeHandle **node, IxNodeHandle **parent, int index,
                             Transaction *transaction, bool *root_is_latched)
{
    // Todo:
    // 1. 用index判断neighbor_node是否为node的前驱结点，若不是则交换两个结点，让neighbor_node作为左结点，node作为右结点
    // 2. 把node结点的键值对移动到neighbor_node中，并更新node结点孩子结点的父节点信息（调用maintain_child函数）
    // 3. 释放和删除node结点，并删除parent中node结点的信息，返回parent是否需要被删除
    // 提示：如果是叶子结点且为最右叶子结点，需要更新file_hdr_.last_leaf
    if (index == 0)
    {
        std::swap(neighbor_node, node);
        index = 1;
    }
    if ((*node)->is_leaf_page())
        if (file_hdr_->last_leaf_ == (*node)->get_page_no())
            file_hdr_->last_leaf_ = (*neighbor_node)->get_page_no();
    int pos = (*neighbor_node)->get_size();
    (*neighbor_node)->insert_pairs(pos, (*node)->get_key(0), (*node)->get_rid(0), (*node)->get_size());
    for (int i = 0; i < (*node)->get_size(); ++i)
        maintain_child(*neighbor_node, pos + i);
    if ((*node)->is_leaf_page())
        erase_leaf(*node);
    release_node_handle(**node);
    (*parent)->erase_pair(index);
    return coalesce_or_redistribute(*parent, transaction, root_is_latched);
}

/**
 * @brief 这里把iid转换成了rid，即iid的slot_no作为node的rid_idx(key_idx)
 * node其实就是把slot_no作为键值对数组的下标
 * 换而言之，每个iid对应的索引槽存了一对(key,rid)，指向了(要建立索引的属性首地址,插入/删除记录的位置)
 *
 * @param iid
 * @return Rid
 * @note iid和rid存的不是一个东西，rid是上层传过来的记录位置，iid是索引内部生成的索引槽位置
 */
Rid IxIndexHandle::get_rid(const Iid &iid) const
{
    IxNodeHandle *node = fetch_node(iid.page_no);
    if (iid.slot_no >= node->get_size())
    {
        throw IndexEntryNotFoundError();
    }
    buffer_pool_manager_->unpin_page(node->get_page_id(), false); // unpin it!
    return *node->get_rid(iid.slot_no);
}

/**
 * @brief FindLeafPage + lower_bound
 *
 * @param key
 * @return Iid
 * @note 上层传入的key本来是int类型，通过(const char *)&key进行了转换
 * 可用*(int *)key转换回去
 */
Iid IxIndexHandle::lower_bound(const char *key)
{
    std::scoped_lock lock(root_latch_);
    auto [leaf_node, root_is_latched] = find_leaf_page(key, Operation::FIND, nullptr);
    int index = leaf_node->lower_bound(key);
    Iid iid;
    if (index == leaf_node->get_size())
    {
        if (leaf_node->get_next_leaf() == IX_LEAF_HEADER_PAGE)
            iid = leaf_end();
        else
            iid = {leaf_node->get_next_leaf(), 0};
    }
    else
        iid = {leaf_node->get_page_no(), index};
    buffer_pool_manager_->unpin_page(leaf_node->get_page_id(), false);
    return iid;
}

/**
 * @brief FindLeafPage + upper_bound
 *
 * @param key
 * @return Iid
 */
Iid IxIndexHandle::upper_bound(const char *key)
{
    std::scoped_lock lock(root_latch_);
    auto [leaf_node, root_is_latched] = find_leaf_page(key, Operation::FIND, nullptr);
    int index = leaf_node->upper_bound(key);
    Iid iid;
    if (index == leaf_node->get_size())
    {
        if (leaf_node->get_next_leaf() == IX_LEAF_HEADER_PAGE||leaf_node->get_next_leaf()==INVALID_PAGE_ID||leaf_node->get_page_no()==file_hdr_->last_leaf_)
            iid = leaf_end();
        else
            iid = {leaf_node->get_next_leaf(), 0};
    }
    else
        iid = {leaf_node->get_page_no(), index};
    buffer_pool_manager_->unpin_page(leaf_node->get_page_id(), false);
    return iid;
}

/**
 * @brief 指向最后一个叶子的最后一个结点的后一个
 * 用处在于可以作为IxScan的最后一个
 *
 * @return Iid
 */
Iid IxIndexHandle::leaf_end() const
{
    IxNodeHandle *node = fetch_node(file_hdr_->last_leaf_);
    Iid iid = {.page_no = file_hdr_->last_leaf_, .slot_no = node->get_size()};
    buffer_pool_manager_->unpin_page(node->get_page_id(), false); // unpin it!
    return iid;
}

/**
 * @brief 指向第一个叶子的第一个结点
 * 用处在于可以作为IxScan的第一个
 *
 * @return Iid
 */
Iid IxIndexHandle::leaf_begin() const
{
    Iid iid = {.page_no = file_hdr_->first_leaf_, .slot_no = 0};
    return iid;
}

/**
 * @brief 获取一个指定结点
 *
 * @param page_no
 * @return IxNodeHandle*
 * @note pin the page, remember to unpin it outside!
 */
IxNodeHandle *IxIndexHandle::fetch_node(int page_no) const
{
    Page *page = buffer_pool_manager_->fetch_page(PageId{fd_, page_no});
    IxNodeHandle *node = new IxNodeHandle(file_hdr_, page);

    return node;
}

/**
 * @brief 创建一个新结点
 *
 * @return IxNodeHandle*
 * @note pin the page, remember to unpin it outside!
 * 注意：对于Index的处理是，删除某个页面后，认为该被删除的页面是free_page
 * 而first_free_page实际上就是最新被删除的页面，初始为IX_NO_PAGE
 * 与Record的处理不同，Record将未插入满的记录页认为是free_page
 */
IxNodeHandle *IxIndexHandle::create_node()
{
    IxNodeHandle *node;
    file_hdr_->num_pages_++;

    PageId new_page_id = {.fd = fd_, .page_no = INVALID_PAGE_ID};
    // 从3开始分配page_no，第一次分配之后，new_page_id.page_no=3，file_hdr_.num_pages=4
    Page *page = buffer_pool_manager_->new_page(&new_page_id);
    node = new IxNodeHandle(file_hdr_, page);
    return node;
}

/**
 * @brief 从node开始更新其父节点的第一个key，一直向上更新直到根节点
 *
 * @param node
 */
void IxIndexHandle::maintain_parent(IxNodeHandle *node)
{
    IxNodeHandle *curr = node;
    while (curr->get_parent_page_no() != IX_NO_PAGE)
    {
        // Load its parent
        IxNodeHandle *parent = fetch_node(curr->get_parent_page_no());
        int rank = parent->find_child(curr);
        char *parent_key = parent->get_key(rank);
        char *child_first_key = curr->get_key(0);
        if (memcmp(parent_key, child_first_key, file_hdr_->col_tot_len_) == 0)
        {
            assert(buffer_pool_manager_->unpin_page(parent->get_page_id(), true));
            break;
        }
        memcpy(parent_key, child_first_key, file_hdr_->col_tot_len_); // 修改了parent node
        curr = parent;

        assert(buffer_pool_manager_->unpin_page(parent->get_page_id(), true));
    }
}

/**
 * @brief 要删除leaf之前调用此函数，更新leaf前驱结点的next指针和后继结点的prev指针
 *
 * @param leaf 要删除的leaf
 */
void IxIndexHandle::erase_leaf(IxNodeHandle *leaf)
{
    assert(leaf->is_leaf_page());

    IxNodeHandle *prev = fetch_node(leaf->get_prev_leaf());
    prev->set_next_leaf(leaf->get_next_leaf());
    buffer_pool_manager_->unpin_page(prev->get_page_id(), true);

    IxNodeHandle *next = fetch_node(leaf->get_next_leaf());
    next->set_prev_leaf(leaf->get_prev_leaf()); // 注意此处是SetPrevLeaf()
    buffer_pool_manager_->unpin_page(next->get_page_id(), true);
}

/**
 * @brief 删除node时，更新file_hdr_.num_pages
 *
 * @param node
 */
void IxIndexHandle::release_node_handle(IxNodeHandle &node)
{
    file_hdr_->num_pages_--;
    buffer_pool_manager_->unpin_page(node.get_page_id(), true);
}

/**
 * @brief 将node的第child_idx个孩子结点的父节点置为node
 */
void IxIndexHandle::maintain_child(IxNodeHandle *node, int child_idx)
{
    if (!node->is_leaf_page())
    {
        //  Current node is inner node, load its child and set its parent to current node
        int child_page_no = node->value_at(child_idx);
        IxNodeHandle *child = fetch_node(child_page_no);
        child->set_parent_page_no(node->get_page_no());
        buffer_pool_manager_->unpin_page(child->get_page_id(), true);
    }
}

/**
 * @brief 重新分配内部节点的键值对
 * @param neighbor_node 兄弟节点
 * @param node 当前节点
 * @param parent 父节点
 * @param index node在parent中的位置
 */
void IxIndexHandle::redistribute_internal(IxNodeHandle *neighbor_node, IxNodeHandle *node, IxNodeHandle *parent, int index)
{
    if (index == 0) {
        // neighbor在右边，从neighbor移动一个键值对到node
        
        // 1. 将parent的分隔键添加到node的末尾
        node->set_key(node->get_size(), parent->get_key(index));
        node->page_hdr->num_key++;
        
        // 2. 将neighbor的第一个子指针移动到node的末尾
        node->set_rid(node->get_size(), *neighbor_node->get_rid(0));
        maintain_child(node, node->get_size());
        
        // 3. 将neighbor的第一个键移动到parent
        parent->set_key(index, neighbor_node->get_key(0));
        
        // 4. 从neighbor中删除第一个键值对 - 这里有问题！
        // erase_pair会删除键和移动子指针，但我们已经手动移动了第一个子指针
        // 应该手动删除而不是使用erase_pair
        for (int i = 0; i < neighbor_node->get_size() - 1; i++) {
            neighbor_node->set_key(i, neighbor_node->get_key(i + 1));
        }
        for (int i = 0; i < neighbor_node->get_size(); i++) {
            neighbor_node->set_rid(i, *neighbor_node->get_rid(i + 1));
        }
        neighbor_node->page_hdr->num_key--;
        
    } else {
        // neighbor在左边，从neighbor移动一个键值对到node
        
        // 1. 为插入腾出空间
        for (int i = node->get_size(); i > 0; i--) {
            node->set_key(i, node->get_key(i - 1));
        }
        for (int i = node->get_size() + 1; i > 0; i--) {
            node->set_rid(i, *node->get_rid(i - 1));
        }
        
        // 2. 将parent的分隔键插入到node的开头
        node->set_key(0, parent->get_key(index - 1));
        node->page_hdr->num_key++;
        
        // 3. 将neighbor的最后一个子指针移动到node的开头
        node->set_rid(0, *neighbor_node->get_rid(neighbor_node->get_size()));
        maintain_child(node, 0);
        
        // 4. 将neighbor的最后一个键移动到parent
        parent->set_key(index - 1, neighbor_node->get_key(neighbor_node->get_size() - 1));
        
        // 5. 从neighbor中删除最后一个键（但保留最后一个子指针）
        neighbor_node->page_hdr->num_key--;
    }
}

/**
 * @brief 合并内部节点
 * @param neighbor_node 左兄弟节点
 * @param node 右节点（将被删除）
 * @param parent 父节点
 * @param index node在parent中的位置
 * @return 是否需要继续向上合并
 */
bool IxIndexHandle::coalesce_internal(IxNodeHandle **neighbor_node, IxNodeHandle **node, IxNodeHandle **parent, int index,
                                     Transaction *transaction, bool *root_is_latched)
{
    // 确保neighbor_node在左边，node在右边
    if (index == 0) {
        std::swap(neighbor_node, node);
        index = 1;
    }
    
    // 将parent中的分隔键下移到neighbor的末尾
    int neighbor_size = (*neighbor_node)->get_size();
    (*neighbor_node)->set_key(neighbor_size, (*parent)->get_key(index - 1));
    (*neighbor_node)->page_hdr->num_key++;
    
    // 将node的所有键移动到neighbor
    for (int i = 0; i < (*node)->get_size(); i++) {
        (*neighbor_node)->set_key(neighbor_size + 1 + i, (*node)->get_key(i));
        (*neighbor_node)->page_hdr->num_key++;
    }
    
    // 将node的所有子指针移动到neighbor
    for (int i = 0; i <= (*node)->get_size(); i++) {
        (*neighbor_node)->set_rid(neighbor_size + 1 + i, *(*node)->get_rid(i));
        // 更新子节点的父指针
        maintain_child(*neighbor_node, neighbor_size + 1 + i);
    }
    
    // 从parent中删除指向node的键值对 - 关键：先删除parent中的引用
    (*parent)->erase_pair(index - 1);
    
    // 释放node节点 - 然后再释放节点
    release_node_handle(**node);
    
    // 检查parent是否需要进一步处理
    if ((*parent)->get_size() < file_hdr_->btree_order_ / 2 && !(*parent)->is_root_page()) {
        return coalesce_or_redistribute(*parent, transaction, root_is_latched);
    }
    
    return false; // 不需要删除parent
}
