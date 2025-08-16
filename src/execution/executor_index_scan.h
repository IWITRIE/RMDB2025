/**
 * HQZ: 这个是重构的代码，以解决原本的INDEX_SCAN 的代码结构的问题
 */
#pragma once
#include <unordered_map>
#include <algorithm> // for std::find
#include <limits>    // for std::numeric_limits
#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "executor_seq_scan.h"
#include "common/condition.h"
#include "index/ix.h"
#include "system/sm.h"

class IndexScanExecutor : public AbstractExecutor
{
private:
    SmManager *sm_manager_;
    std::string tab_name_;                     // 表名称
    TabMeta tab_meta_;                         // 表的元数据
    std::vector<std::string> index_col_names_; // 需要Index索引的列
    RmFileHandle *fh_;                         // 表的数据文件句柄
    std::vector<ColMeta> cols_;                // 需要读取的字段
    size_t len_;                               // 选取出来的一条记录的长度

    IndexMeta index_meta_; // index scan涉及到的索引元数据
    std::vector<Condition> conds_;
    std::vector<Condition> use_index_conds_;   // 使用Index 索引的条件
    std::vector<Condition> unuse_index_conds_; // 不使用Index索引的条件

    std::unordered_map<std::string, std::vector<Condition>> col2conds_;

    Rid rid_;
    std::unique_ptr<RecScan> scan_;
    bool is_end_ = false; // 这里定义一个标记如果是恒假的条件需要额外的判断flo < 18815.829887 and flo >= 18824.323332

    std::unique_ptr<RmRecord> rec; // 当前迭代器所指的记录

    std::vector<std::unique_ptr<RmRecord>> batch_recs_ = {};   // 批量获取的记录
    std::vector<Rid> batch_rids_ = {};                         // 批量获取的记录的rid
    size_t batch_index_ = 0;                                   // 当前批量记录的索引
    std::unordered_map<int, std::vector<Rid>> batch_rids_map_;      // 批量获取的记录的rid映射，key为page_no

    bool is_parent=false;
    // int batch_size = 100;

public:
    std::vector<Condition> conds() { return conds_; }

    std::string tab_name()
    {
        return tab_name_;
    }

    /**
     * HP: 实现一个scan到indexscan的升级函数
     * 这里已经做了友元处理
     * @param {SeqScanExecutor *} seq_scan_executor 是顺序扫描的执行器
     * @param {std::vector<Condition>} conds 是IndexScan的条件,这里是原本的SeqScanExecutor的条件 加 join中的部分条件
     */
    IndexScanExecutor(SeqScanExecutor *seq_scan_executor, std::vector<Condition> conds, std::vector<std::string> index_col_names)
    {
        sm_manager_ = seq_scan_executor->sm_manager_;
        tab_name_ = seq_scan_executor->tab_name_;
        tab_meta_ = sm_manager_->db_.get_table(tab_name_);
        index_col_names_ = index_col_names;
        fh_ = seq_scan_executor->fh_;
        cols_ = seq_scan_executor->cols_;
        len_ = seq_scan_executor->len_;
        context_ = seq_scan_executor->context_;

        index_meta_ = *(tab_meta_.get_index_meta(index_col_names_));
        conds_ = conds;
        
        for (auto &cond : conds)
        {
            // 设置左列的元数据迭代器
            auto lhs_pos = std::find_if(cols_.begin(), cols_.end(),
                                        [&](const ColMeta &col)
                                        { return col.name == cond.lhs_col.col_name; });
            if (lhs_pos != cols_.end())
            {
                cond.lhs_colmeta_iter = lhs_pos;
            }

            // 如果右边也是列，设置右列的元数据迭代器
            if (!cond.is_rhs_val)
            {
                auto rhs_pos = std::find_if(cols_.begin(), cols_.end(),
                                            [&](const ColMeta &col)
                                            { return col.name == cond.rhs_col.col_name; });
                if (rhs_pos != cols_.end())
                {
                    cond.rhs_colmeta_iter = rhs_pos;
                }
            }
        }
        for (auto cond : conds)
        {
            // 如果在Index_col_names_说明需要使用索引调用
            // 4. 实现列名到条件的映射
            auto it = std::find(index_col_names_.begin(), index_col_names_.end(), cond.lhs_col.col_name);
            if (it != index_col_names_.end() && cond.op != OP_NE)
            {
                // 就把这个cond放到use_index_conds_中
                use_index_conds_.push_back(cond);
                col2conds_[*it].push_back(cond); // 支持多条件
                // 因为要确保大于和小于时不会返回等于的记录，所以需要将条件在不需要索引查找的添加
                if (cond.op == OP_LT || cond.op == OP_GT)
                {
                    unuse_index_conds_.push_back(cond);
                }
            }
            else
            {
                unuse_index_conds_.push_back(cond);
            }
        }
        conds_ = conds;
        // 在这里添加对恒假条件的判断
        if (check_contradictory_conditions())
        {
            is_end_ = true;
        }
    }

    /**
     * HP: 实现一个scan到indexscan的升级函数
     * 这里已经做了友元处理
     * @param {SeqScanExecutor *} seq_scan_executor 是顺序扫描的执行器
     * @param {std::vector<Condition>} conds 是IndexScan的条件,这里是原本的SeqScanExecutor的条件 加 join中的部分条件
     */
    IndexScanExecutor(IndexScanExecutor *Index_scan_executor, std::vector<Condition> conds, std::vector<std::string> index_col_names)
    {
        sm_manager_ = Index_scan_executor->sm_manager_;
        tab_name_ = Index_scan_executor->tab_name_;
        tab_meta_ = sm_manager_->db_.get_table(tab_name_);
        index_col_names_ = index_col_names;
        fh_ = Index_scan_executor->fh_;
        cols_ = Index_scan_executor->cols_;
        len_ = Index_scan_executor->len_;
        context_ = Index_scan_executor->context_;

        index_meta_ = *(tab_meta_.get_index_meta(index_col_names_));
        conds_ = conds;

        for (auto &cond : conds)
        {
            // 设置左列的元数据迭代器
            auto lhs_pos = std::find_if(cols_.begin(), cols_.end(),
                                        [&](const ColMeta &col)
                                        { return col.name == cond.lhs_col.col_name; });
            if (lhs_pos != cols_.end())
            {
                cond.lhs_colmeta_iter = lhs_pos;
            }

            // 如果右边也是列，设置右列的元数据迭代器
            if (!cond.is_rhs_val)
            {
                auto rhs_pos = std::find_if(cols_.begin(), cols_.end(),
                                            [&](const ColMeta &col)
                                            { return col.name == cond.rhs_col.col_name; });
                if (rhs_pos != cols_.end())
                {
                    cond.rhs_colmeta_iter = rhs_pos;
                }
            }
        }
        for (auto cond : conds)
        {
            // 如果在Index_col_names_说明需要使用索引调用
            // 4. 实现列名到条件的映射
            auto it = std::find(index_col_names_.begin(), index_col_names_.end(), cond.lhs_col.col_name);
            if (it != index_col_names_.end() && cond.op != OP_NE)
            {
                // 就把这个cond放到use_index_conds_中
                use_index_conds_.push_back(cond);
                col2conds_[*it].push_back(cond); // 支持多条件
                // 因为要确保大于和小于时不会返回等于的记录，所以需要将条件在不需要索引查找的添加
                if (cond.op == OP_LT || cond.op == OP_GT)
                {
                    unuse_index_conds_.push_back(cond);
                }
            }
            else
            {
                unuse_index_conds_.push_back(cond);
            }
        }
        conds_ = conds;
        // 在这里添加对恒假条件的判断
        if (check_contradictory_conditions())
        {
            is_end_ = true;
        }
    }

    /**
     * HQZ: 这个是IndexScan的构造函数
     * @param {SmManager *} sm_manager是系统管理器
     * @param {std::string} tab_name 要扫描的表名
     * @param {std::vector<Condition} conds 是扫描表的所有的条件包括INDEX_SCAN的条件和不能使用INDEX索引的条件
     * @param {std::vector<std::string>}index_col_names 这里是所有要使用索引查询的索引列
     * @param {Context}context 上下文管理器
     *
     * 这里面要实现的功能：
     * 1. 初始化基础部分的成员变量
     * 2. 初始化Index_meta 即根据要查找的前缀索引的IndexMeta 找到正确的IndexMeta(最匹配的)
     * 3. 要实现对Conditon的划分，将不能使用索引查找的列找出来，并且存放可以使用索引查找的条件
     * 4. 要实现col_name 对调用condtion 的映射
     * 5. 同时在区分时也要区分大于和小于的处理，要在过滤条件中添加
     */
    IndexScanExecutor(SmManager *sm_manager, std::string tab_name, std::vector<Condition> conds, std::vector<std::string> index_col_names,
                      Context *context, bool is_parent=false)
    {
        // 1. 初始化基础部分的成员变量
        sm_manager_ = sm_manager;
        tab_name_ = tab_name;
        tab_meta_ = sm_manager_->db_.get_table(tab_name_);
        index_col_names_ = index_col_names;
        fh_ = sm_manager_->fhs_.at(tab_name_).get();
        len_ = tab_meta_.get_col_total_len();
        context_ = context;
        cols_ = tab_meta_.cols;
        is_parent=is_parent;
        // 2. 初始化Index_meta 即根据要查找的前缀索引的IndexMeta 找到正确的IndexMeta(最匹配的)
        index_meta_ = *(tab_meta_.get_index_meta(index_col_names_));
        // 3. 实现对Conditon的划分，将不能使用索引查找的列找出来，并且存放可以使用索引查找的条件
        //  为所有条件设置元数据迭代器（就是找到对应的ColMeta）
        for (auto &cond : conds)
        {
            // 设置左列的元数据迭代器
            auto lhs_pos = std::find_if(cols_.begin(), cols_.end(),
                                        [&](const ColMeta &col)
                                        { return col.name == cond.lhs_col.col_name; });
            if (lhs_pos != cols_.end())
            {
                cond.lhs_colmeta_iter = lhs_pos;
            }

            // 如果右边也是列，设置右列的元数据迭代器
            if (!cond.is_rhs_val)
            {
                auto rhs_pos = std::find_if(cols_.begin(), cols_.end(),
                                            [&](const ColMeta &col)
                                            { return col.name == cond.rhs_col.col_name; });
                if (rhs_pos != cols_.end())
                {
                    cond.rhs_colmeta_iter = rhs_pos;
                }
            }
        }
        for (auto cond : conds)
        {
            // 如果在Index_col_names_说明需要使用索引调用
            // 4. 实现列名到条件的映射
            auto it = std::find(index_col_names_.begin(), index_col_names_.end(), cond.lhs_col.col_name);
            if (it != index_col_names_.end() && cond.op != OP_NE)
            {
                // 就把这个cond放到use_index_conds_中
                use_index_conds_.push_back(cond);
                col2conds_[*it].push_back(cond); // 支持多条件
                // 因为要确保大于和小于时不会返回等于的记录，所以需要将条件在不需要索引查找的添加
                if (cond.op == OP_LT || cond.op == OP_GT)
                {
                    unuse_index_conds_.push_back(cond);
                }
            }
            else
            {
                unuse_index_conds_.push_back(cond);
            }
        }
        conds_ = conds;
        // 在这里添加对恒假条件的判断
        if (check_contradictory_conditions())
        {
            is_end_ = true;
        }
    }
    /**
     * HQZ: 这里实现初始化EXECUTOR 迭代器，并且找到第一个符合条件的RID
     * 要实现的功能：
     * 1. 首先要获取Index管理器的句柄
     * 2. 其次要创建需要索引查找到KEY
     * 3. 根据KEY创建scan_
     * 4. 根据不使用索引的条件判断是否符合要求
     */
    void beginTuple() override
    {
        // 1. 首先要获取Index管理器的句柄
        //  这里要获取全部的index的名字，才能正确获得索引
        std::vector<std::string> full_index_col_names;
        for (const auto &col : index_meta_.cols)
        {
            full_index_col_names.push_back(col.name);
        }
        IxIndexHandle *ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, full_index_col_names)).get();
        // 2. 其次要创建需要索引查找到KEY的范围
        char *lower_key = new char[index_meta_.col_tot_len];
        char *upper_key = new char[index_meta_.col_tot_len];
        build_lower_key(lower_key);
        build_upper_key(upper_key);
        if (compare_index_key(upper_key, lower_key, index_meta_) < 0)
        {
            is_end_ = true;
            delete[] lower_key;
            delete[] upper_key;
            return;
        }
        // 3. 根据KEY创建scan_
        auto lower_search_key = ih->lower_bound(lower_key);
        auto upper_search_key = ih->upper_bound(upper_key);
        scan_ = std::make_unique<IxScan>(ih, lower_search_key, upper_search_key, sm_manager_->get_bpm());

        // HP:批量扫描
        batch_recs_.clear(); // 清空批量记录
        batch_rids_.clear(); // 清空批量记录号
        batch_index_ = 0;    // 重置批量索引

        // 批量获取rids
        while (!scan_->is_end()){
            Rid r = scan_->rid(); // 获取当前记录的RID
            batch_rids_map_[r.page_no].push_back(r); // 将当前批量的记录号存入映射
            scan_->next(); // 移动到下一个记录
        }
        // 批量获取recs
        while(batch_recs_.empty() && !batch_rids_map_.empty())
        {
            std::vector<std::unique_ptr<RmRecord>> tmp_batch_recs_;
            std::vector<Rid> tmp_batch_rids_;
            bool has_found = false; // 标记是否找到符合条件的记录
            for (auto b_rids : batch_rids_map_)
            {
                std::vector<Rid> rids = std::move(b_rids.second); // 获取当前页的记录号
                int page_no = b_rids.first;                             // 获取当前页号
                if(rids.empty()){
                    continue; // 如果rids为空，跳过
                }
                else{
                    std::vector<std::unique_ptr<RmRecord>> page_recs = fh_->batch_get_records(page_no, rids, context_, is_parent);
                    tmp_batch_recs_.insert(tmp_batch_recs_.end(),
                                           std::make_move_iterator(page_recs.begin()),
                                           std::make_move_iterator(page_recs.end()));
                    tmp_batch_rids_.insert(tmp_batch_rids_.end(), rids.begin(), rids.end());
                    batch_rids_map_.erase(b_rids.first); // 删除已经处理过的记录
                    has_found = true; // 标记找到记录
                    break;
                }
            }
            
            if(!has_found)
            {
                break; // 如果没有记录，退出循环
            }
            
            if(tmp_batch_rids_.size() != tmp_batch_recs_.size())
            {
                throw InternalError("Batch size mismatch: resc_num" + std::to_string(tmp_batch_recs_.size()) + " vs slots_num" + std::to_string(tmp_batch_rids_.size()));
            }
            // 检查批量记录是否符合条件
            for (int i = 0; i < tmp_batch_recs_.size(); ++i)
            {
                if (check_Conditions(conds_, tmp_batch_recs_[i]))
                {
                    batch_recs_.push_back(std::move(tmp_batch_recs_[i]));
                    batch_rids_.push_back(tmp_batch_rids_[i]);
                }
            }
        }
        batch_index_ = 0;                                                // 重置批量索引
        rec = batch_recs_.empty() ? nullptr : std::move(batch_recs_[0]); // 如果批量为空，则rec为nullptr
        rid_ = batch_rids_.empty() ? Rid() : batch_rids_[0];             // 如果批量为空，则rid为默认值

        // while (!scan_->is_end() && batch_recs_.empty())
        // {
        //     // std::vector<Rid> tmp_batch_rids_ = scan_->get_batch_rids(); // 获取当前批量的记录号
        //     std::vector<Rid> tmp_batch_rids_;
        //     // int batch_size = scan_->get_batch_num(); // 获取批量大小
        //     for (int i = 0; i < batch_size && !scan_->is_end(); ++i)
        //     {
        //         batch_rids_map_[scan_->rid().page_no].push_back(scan_->rid()); // 将当前批量的记录号存入映射
        //         // tmp_batch_rids_.push_back(scan_->rid()); // 获取当前批量的记录号
        //         scan_->next(); // 移动到下一个记录
        //     }

        //     std::vector<std::unique_ptr<RmRecord>> tmp_batch_recs_;
        //     tmp_batch_recs_.clear();
        //     for (auto &[page_no, tmp_rids_] : batch_rids_map_)
        //     {
        //         std::vector<std::unique_ptr<RmRecord>> page_recs = fh_->batch_get_records(page_no, tmp_rids_, context_);
        //         tmp_batch_recs_.insert(tmp_batch_recs_.end(),
        //                                std::make_move_iterator(page_recs.begin()),
        //                                std::make_move_iterator(page_recs.end()));
        //         tmp_batch_rids_.insert(tmp_batch_rids_.end(), tmp_rids_.begin(), tmp_rids_.end());
        //     }

        //     // std::vector<std::unique_ptr<RmRecord>> tmp_batch_recs_ = fh_->batch_get_records(tmp_batch_rids_[0].page_no, tmp_batch_rids_, context_);
        //     if (tmp_batch_recs_.size() != tmp_batch_rids_.size())
        //     {
        //         throw InternalError("Batch size mismatch: resc_num" + std::to_string(tmp_batch_recs_.size()) + " vs slots_num" + std::to_string(tmp_batch_rids_.size()));
        //     }
        //     for (int i = 0; i < tmp_batch_recs_.size(); ++i)
        //     {
        //         if (check_Conditions(conds_, tmp_batch_recs_[i]))
        //         {
        //             batch_recs_.push_back(std::move(tmp_batch_recs_[i]));
        //             batch_rids_.push_back(tmp_batch_rids_[i]);
        //         }
        //     }
        // }
        // batch_index_ = 0;                                                // 重置批量索引
        // rec = batch_recs_.empty() ? nullptr : std::move(batch_recs_[0]); // 如果批量为空，则rec为nullptr
        // rid_ = batch_rids_.empty() ? Rid() : batch_rids_[0];             // 如果批量为空，则rid为默认值

        // // 4. 根据不使用索引的条件判断是否符合要求
        // while (!scan_->is_end())
        // {
        //     rid_ = scan_->rid();
        //     rec = fh_->get_record(rid_, context_);
        //     if (!rec)
        //     {
        //         scan_->next();
        //         continue; // 如果记录不存在，继续扫描
        //     }
        //     // 如果找到第一个符合条件的记录我们就跳出
        //     if (check_Conditions(conds_, rec))
        //         break;
        //     scan_->next();
        // }

        delete[] lower_key;
        delete[] upper_key;
    }

    void nextTuple() override
    {
        if (is_end_ || !scan_)
            return;

        if (batch_index_ < batch_recs_.size() - 1)
        {
            // 如果还有记录，直接返回下一个记录
            batch_index_++;
            rec = std::move(batch_recs_[batch_index_]);
            rid_ = batch_rids_[batch_index_];
            return;
        }
        // 如果批量已经结束，检查是否还有更多记录
        else
        {
            // 如果批量已经结束，但扫描器还有记录，则继续扫描
            batch_recs_.clear();     // 清空批量记录
            batch_rids_.clear();     // 清空批量记录号
            // 批量获取recs
            while (batch_recs_.empty() && !batch_rids_map_.empty())
            {
                std::vector<std::unique_ptr<RmRecord>> tmp_batch_recs_;
                std::vector<Rid> tmp_batch_rids_;
                bool has_found = false; // 标记是否找到符合条件的记录
                for (auto &[page_no, rids] : batch_rids_map_)
                {
                    if (rids.empty())
                    {
                        continue; // 如果rids为空，跳过
                    }
                    else
                    {
                        std::vector<std::unique_ptr<RmRecord>> page_recs = fh_->batch_get_records(page_no, rids, context_);
                        tmp_batch_recs_.insert(tmp_batch_recs_.end(),
                                               std::make_move_iterator(page_recs.begin()),
                                               std::make_move_iterator(page_recs.end()));
                        tmp_batch_rids_.insert(tmp_batch_rids_.end(), rids.begin(), rids.end());
                        rids.clear();     // 清空当前批量的记录号
                        has_found = true; // 标记找到符合条件的记录
                        break;
                    }
                }

                if (!has_found)
                {
                    batch_index_ = 0;                                                // 重置批量索引
                    rec = nullptr; // 如果批量为空，则rec为nullptr
                    rid_ = Rid();             // 如果批量为空，则rid为默认值
                    break; // 如果没有找到符合条件的记录，退出循环
                }

                if (tmp_batch_rids_.size() != tmp_batch_recs_.size())
                {
                    throw InternalError("Batch size mismatch: resc_num" + std::to_string(tmp_batch_recs_.size()) + " vs slots_num" + std::to_string(tmp_batch_rids_.size()));
                }
                // 检查批量记录是否符合条件
                for (int i = 0; i < tmp_batch_recs_.size(); ++i)
                {
                    if (check_Conditions(conds_, tmp_batch_recs_[i]))
                    {
                        batch_recs_.push_back(std::move(tmp_batch_recs_[i]));
                        batch_rids_.push_back(tmp_batch_rids_[i]);
                    }
                }
            }

            // // 批量获取rids&recs
            // while (!scan_->is_end() && batch_recs_.empty())
            // {
            //     std::vector<Rid> tmp_batch_rids_;
            //     // int batch_size = scan_->get_batch_num(); // 获取批量大小
            //     for (int i = 0; i < batch_size && !scan_->is_end(); ++i)
            //     {
            //         batch_rids_map_[scan_->rid().page_no].push_back(scan_->rid()); // 将当前批量的记录号存入映射
            //         scan_->next();                                                 // 移动到下一个记录
            //     }

            //     std::vector<std::unique_ptr<RmRecord>> tmp_batch_recs_;
            //     tmp_batch_recs_.clear();
            //     for (auto &[page_no, tmp_rids_] : batch_rids_map_)
            //     {
            //         std::vector<std::unique_ptr<RmRecord>> page_recs = fh_->batch_get_records(page_no, tmp_rids_, context_);
            //         tmp_batch_recs_.insert(tmp_batch_recs_.end(),
            //                                std::make_move_iterator(page_recs.begin()),
            //                                std::make_move_iterator(page_recs.end()));
            //         tmp_batch_rids_.insert(tmp_batch_rids_.end(), tmp_rids_.begin(), tmp_rids_.end());
            //     }

            //     if (tmp_batch_recs_.size() != tmp_batch_rids_.size())
            //     {
            //         throw InternalError("Batch size mismatch: resc_num" + std::to_string(tmp_batch_recs_.size()) + " vs slots_num" + std::to_string(tmp_batch_rids_.size()));
            //     }
            //     for (int i = 0; i < tmp_batch_recs_.size(); ++i)
            //     {
            //         if (check_Conditions(conds_, tmp_batch_recs_[i]))
            //         {
            //             batch_recs_.push_back(std::move(tmp_batch_recs_[i]));
            //             batch_rids_.push_back(tmp_batch_rids_[i]);
            //         }
            //     }
            // }
            batch_index_ = 0;                                                // 重置批量索引
            rec = batch_recs_.empty() ? nullptr : std::move(batch_recs_[0]); // 如果批量为空，则rec为nullptr
            rid_ = batch_rids_.empty() ? Rid() : batch_rids_[0];             // 如果批量为空，则rid为默认值
        }
        // else
        // {
        //     // 如果没有更多记录了，设置rec为nullptr
        //     rec.reset();
        //     rid_ = {-1, -1}; // 设置rid为无效值
        // }
    }

    std::unique_ptr<RmRecord> Next() override
    {
        if (!rec)
        {
            return nullptr;
        }
        // 返回当前 rec 的拷贝，保留成员 rec 不被 move 掉
        return std::make_unique<RmRecord>(*rec); // 返回当前记录并清空rec
    }

    bool is_end() const override { return is_end_ || (scan_ && scan_->is_end() && rid_.slot_no == -1); }

    size_t tupleLen() const override { return len_; }

    Rid &rid() override { return rid_; }

    const std::vector<ColMeta> &cols() const override { return cols_; }

private:
    /**
     * 优化版本：只对前缀做范围裁剪，把后缀条件留给客户端过滤
     * 对于复合索引(c1,c2,...)，只允许：
     * 1. 对连续的前缀列做等值(c1=..., c2=...)
     * 2. 对第一个非等于列做一次范围(cX≥... 或 cX≤...)
     * 3. 后续列的任何不等式，都不放到字典序范围里，而是留到unuse_index_conds_里由客户端过滤
     */
    void build_lower_key(char *key)
    {
        int offset = 0;
        bool range_applied = false; // 标记是否已经应用了一个范围条件

        for (int i = 0; i < index_meta_.col_num; ++i)
        {
            auto col = index_meta_.cols[i];
            auto it = col2conds_.find(col.name);

            if (it != col2conds_.end() && !range_applied)
            {
                const auto &conds = it->second;
                // 先查找等值条件
                bool has_eq = false;
                Condition eq_cond;

                for (const auto &cond : conds)
                {
                    if (cond.op == OP_EQ)
                    {
                        eq_cond = cond;
                        has_eq = true;
                        break;
                    }
                }

                if (has_eq)
                {
                    // 如果有等值条件，使用等值
                    write_condition_rhs_val_to_key(key + offset, eq_cond, col.len);
                }
                else
                {
                    // 如果没有等值条件，查找最佳下界
                    Condition best_lower_cond;
                    bool has_lower = false;

                    for (const auto &cond : conds)
                    {
                        if (cond.op == OP_GT || cond.op == OP_GE)
                        {
                            if (!has_lower || is_better_lower_bound(cond, best_lower_cond))
                            {
                                best_lower_cond = cond;
                                has_lower = true;
                            }
                        }
                    }

                    if (has_lower)
                    {
                        write_condition_rhs_val_to_key(key + offset, best_lower_cond, col.len);
                        range_applied = true; // 标记已应用范围条件
                    }
                    else
                    {
                        write_min_to_key(key + offset, col.type, col.len);
                        range_applied = true; // 没有下界，后续列也不再考虑
                    }
                }
            }
            else
            {
                // 已经应用过范围条件或没有该列的条件，使用最小值
                write_min_to_key(key + offset, col.type, col.len);
            }
            offset += col.len;
        }
    }
    /**
     * 优化版本：只对前缀做范围裁剪，把后缀条件留给客户端过滤
     */
    void build_upper_key(char *key)
    {
        int offset = 0;
        bool range_applied = false; // 标记是否已经应用了一个范围条件

        for (int i = 0; i < index_meta_.col_num; ++i)
        {
            auto col = index_meta_.cols[i];
            auto it = col2conds_.find(col.name);

            if (it != col2conds_.end() && !range_applied)
            {
                const auto &conds = it->second;
                // 先查找等值条件
                bool has_eq = false;
                Condition eq_cond;

                for (const auto &cond : conds)
                {
                    if (cond.op == OP_EQ)
                    {
                        eq_cond = cond;
                        has_eq = true;
                        break;
                    }
                }

                if (has_eq)
                {
                    // 如果有等值条件，使用等值
                    write_condition_rhs_val_to_key(key + offset, eq_cond, col.len);
                }
                else
                {
                    // 如果没有等值条件，查找最佳上界
                    Condition best_upper_cond;
                    bool has_upper = false;

                    for (const auto &cond : conds)
                    {
                        if (cond.op == OP_LT || cond.op == OP_LE)
                        {
                            if (!has_upper || is_better_upper_bound(cond, best_upper_cond))
                            {
                                best_upper_cond = cond;
                                has_upper = true;
                            }
                        }
                    }

                    if (has_upper)
                    {
                        write_condition_rhs_val_to_key(key + offset, best_upper_cond, col.len);
                        range_applied = true; // 标记已应用范围条件
                    }
                    else
                    {
                        write_max_to_key(key + offset, col.type, col.len);
                        range_applied = true; // 没有上界，后续列也不再考虑
                    }
                }
            }
            else
            {
                // 已经应用过范围条件或没有该列的条件，使用最大值
                write_max_to_key(key + offset, col.type, col.len);
            }
            offset += col.len;
        }
    }
    /**
     * HQZ: 实现将condition的右值写入key的函数
     */
    void write_condition_rhs_val_to_key(char *key, const Condition &cond, int len = 0)
    {
        switch (cond.rhs_val.type)
        {
        case TYPE_INT:
            std::memcpy(key, &cond.rhs_val.int_val, sizeof(int));
            break;
        case TYPE_FLOAT:
            std::memcpy(key, &cond.rhs_val.float_val, sizeof(float));
            break;
        default:
            memset(key, 0, len);
            if (len > 0 && !cond.rhs_val.str_val.empty())
            {
                int copy_len = std::min((int)cond.rhs_val.str_val.length(), len);
                memcpy(key, cond.rhs_val.str_val.c_str(), copy_len);
            }
            break;
        }
    }

    /**
     * HQZ: 这里实现向内存中写入极值的函数，分别是写入最大值和写入最小值
     */

    void write_max_to_key(char *key, ColType type, int len)
    {
        switch (type)
        {
        case TYPE_INT:
        {
            int max_val = std::numeric_limits<int>::max();
            std::memcpy(key, &max_val, sizeof(int));
            break;
        }
        case TYPE_FLOAT:
        {
            float max_val = std::numeric_limits<float>::max();
            std::memcpy(key, &max_val, sizeof(float));
            break;
        }
        default:
            memset(key, 0xFF, len);
            break;
        }
    }
    void write_min_to_key(char *key, ColType type, int len)
    {
        switch (type)
        {
        case TYPE_INT:
        {
            int min_val = std::numeric_limits<int>::min();
            std::memcpy(key, &min_val, sizeof(int));
            break;
        }
        case TYPE_FLOAT:
        {
            float min_val = std::numeric_limits<float>::lowest();
            std::memcpy(key, &min_val, sizeof(float));
            break;
        }
        default:
            memset(key, 0, len);
            break;
        }
    }

    bool is_better_lower_bound(const Condition &new_cond, const Condition &current_best)
    {
        if (new_cond.rhs_val.type != current_best.rhs_val.type)
        {
            // 类型不匹配时的处理
            return false;
        }

        switch (new_cond.rhs_val.type)
        {
        case TYPE_INT:
            return new_cond.rhs_val.int_val > current_best.rhs_val.int_val;
        case TYPE_FLOAT:
            return new_cond.rhs_val.float_val > current_best.rhs_val.float_val;
        case TYPE_STRING:
            return new_cond.rhs_val.str_val > current_best.rhs_val.str_val;
        default:
            return false;
        }
    }
    bool is_better_upper_bound(const Condition &new_cond, const Condition &current_best)
    {
        if (new_cond.rhs_val.type != current_best.rhs_val.type)
        {
            // 类型不匹配时的处理
            return false;
        }

        switch (new_cond.rhs_val.type)
        {
        case TYPE_INT:
            return new_cond.rhs_val.int_val < current_best.rhs_val.int_val; // 注意：上界要选更小的
        case TYPE_FLOAT:
            return new_cond.rhs_val.float_val < current_best.rhs_val.float_val;
        case TYPE_STRING:
            return new_cond.rhs_val.str_val < current_best.rhs_val.str_val;
        default:
            return false;
        }
    }
    /**
     * HQZ: 检查条件是否存在矛盾（恒假）
     * 检查以下情况：
     * 1. 同一列上的范围条件冲突（如 x > 10 AND x < 5）
     * 2. 等值条件与范围条件冲突（如 x = 10 AND x > 20）
     * 3. 多个不同的等值条件（如 x = 10 AND x = 20）
     */
    bool check_contradictory_conditions()
    {
        // 按列分组检查条件
        std::unordered_map<std::string, std::vector<Condition>> all_col_conds;

        for (const auto &cond : conds_)
        {
            if (cond.is_rhs_val)
            { // 只检查与常量值比较的条件
                all_col_conds[cond.lhs_col.col_name].push_back(cond);
            }
        }

        // 检查每一列的条件是否矛盾
        for (const auto &[col_name, col_conds] : all_col_conds)
        {
            if (is_column_conditions_contradictory(col_conds))
            {
                return true;
            }
        }

        return false;
    }

    /**
     * HQZ: 检查单个列的条件是否矛盾
     */
    bool is_column_conditions_contradictory(const std::vector<Condition> &col_conds)
    {
        if (col_conds.size() <= 1)
            return false;

        // 收集各种类型的条件
        std::vector<Value> eq_vals; // 等值条件的值
        Value min_val, max_val;     // 范围条件的边界
        bool has_min = false, has_max = false;
        bool min_inclusive = false, max_inclusive = false;

        for (const auto &cond : col_conds)
        {
            switch (cond.op)
            {
            case OP_EQ:
                eq_vals.push_back(cond.rhs_val);
                break;
            case OP_GT:
                if (!has_min || compare_values(cond.rhs_val, min_val) > 0)
                {
                    min_val = cond.rhs_val;
                    has_min = true;
                    min_inclusive = false;
                }
                break;
            case OP_GE:
                if (!has_min || compare_values(cond.rhs_val, min_val) > 0 ||
                    (compare_values(cond.rhs_val, min_val) == 0 && !min_inclusive))
                {
                    min_val = cond.rhs_val;
                    has_min = true;
                    min_inclusive = true;
                }
                break;
            case OP_LT:
                if (!has_max || compare_values(cond.rhs_val, max_val) < 0)
                {
                    max_val = cond.rhs_val;
                    has_max = true;
                    max_inclusive = false;
                }
                break;
            case OP_LE:
                if (!has_max || compare_values(cond.rhs_val, max_val) < 0 ||
                    (compare_values(cond.rhs_val, max_val) == 0 && !max_inclusive))
                {
                    max_val = cond.rhs_val;
                    has_max = true;
                    max_inclusive = true;
                }
                break;
            default:
                break;
            }
        }

        // 检查多个等值条件
        if (eq_vals.size() > 1)
        {
            for (size_t i = 1; i < eq_vals.size(); i++)
            {
                if (compare_values(eq_vals[0], eq_vals[i]) != 0)
                {
                    return true; // 不同等值条件矛盾
                }
            }
        }

        // 检查等值条件与范围条件的冲突
        if (!eq_vals.empty())
        {
            const Value &eq_val = eq_vals[0];
            if (has_min)
            {
                int cmp = compare_values(eq_val, min_val);
                if (cmp < 0 || (cmp == 0 && !min_inclusive))
                {
                    return true; // 等值小于下界
                }
            }
            if (has_max)
            {
                int cmp = compare_values(eq_val, max_val);
                if (cmp > 0 || (cmp == 0 && !max_inclusive))
                {
                    return true; // 等值大于上界
                }
            }
        }

        // 检查范围条件的冲突
        if (has_min && has_max)
        {
            int cmp = compare_values(min_val, max_val);
            if (cmp > 0 || (cmp == 0 && (!min_inclusive || !max_inclusive)))
            {
                return true; // 下界大于等于上界
            }
        }

        return false;
    }

    /**
     * HQZ: 比较两个值的大小
     * 返回值：-1表示v1<v2，0表示v1=v2，1表示v1>v2
     */
    int compare_values(const Value &v1, const Value &v2)
    {
        if (v1.type != v2.type)
            return 0; // 类型不同暂时返回相等

        switch (v1.type)
        {
        case TYPE_INT:
            if (v1.int_val < v2.int_val)
                return -1;
            if (v1.int_val > v2.int_val)
                return 1;
            return 0;
        case TYPE_FLOAT:
            if (v1.float_val < v2.float_val)
                return -1;
            if (v1.float_val > v2.float_val)
                return 1;
            return 0;
        case TYPE_STRING:
            return v1.str_val.compare(v2.str_val);
        default:
            return 0;
        }
    }

    // WYM：
    // 比较 lhsKey 与 rhsKey：< 返 -1，== 返 0，> 返 1
    int compare_index_key(const char *lhs, const char *rhs,
                          const IndexMeta &meta)
    {
        int offset = 0;
        for (int i = 0; i < meta.col_num; ++i)
        {
            const auto &col = meta.cols[i];

            int cmp = 0;
            if (col.type == TYPE_INT)
            {
                int32_t a, b;
                memcpy(&a, lhs + offset, 4);
                memcpy(&b, rhs + offset, 4);
                cmp = (a < b) ? -1 : (a > b);
                break;
            }
            else if (col.type == TYPE_FLOAT)
            {
                float a, b;
                memcpy(&a, lhs + offset, 4);
                memcpy(&b, rhs + offset, 4);
                cmp = (a < b) ? -1 : (a > b);
                break;
            }
            else if (col.type == TYPE_STRING)
            { // 定长 CHAR(n)
                cmp = strncmp(lhs + offset, rhs + offset, col.len);
                break;
            }
            else
            {
                /* 其他类型 … */
            }

            if (cmp != 0)
                return cmp;    // 有差异，立即返回
            offset += col.len; // 相等，继续比下一列
        }
        return 0; // 全部相等
    }
};
