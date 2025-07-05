/**
 * HQZ: 这个是重构的代码，以解决原本的INDEX_SCAN 的代码结构的问题
 */
#pragma once
#include <unordered_map>
#include <algorithm>  // for std::find
#include <limits>     // for std::numeric_limits
#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "common/condition.h"
#include "index/ix.h"
#include "system/sm.h"

class IndexScanExecutor : public AbstractExecutor
{
private:
    SmManager *sm_manager_;
    std::string tab_name_;             // 表名称
    TabMeta tab_meta_;                      // 表的元数据
    std::vector<std::string>index_col_names_; // 需要Index索引的列
    RmFileHandle *fh_;                 // 表的数据文件句柄
    std::vector<ColMeta> cols_;        // 需要读取的字段
    size_t len_;                       // 选取出来的一条记录的长度

    IndexMeta index_meta_;                     // index scan涉及到的索引元数据
    std::vector<Condition> conds_;
    std::vector<Condition> use_index_conds_; //使用Index 索引的条件
    std::vector<Condition> unuse_index_conds_; // 不使用Index索引的条件
    
    std::unordered_map<std::string, std::vector<Condition>> col2conds_;

    Rid rid_;
    std::unique_ptr<RecScan> scan_;


public:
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
                      Context *context)
    {
        //1. 初始化基础部分的成员变量
        sm_manager_=sm_manager;
        tab_name_=tab_name;
        tab_meta_=sm_manager_->db_.get_table(tab_name_);
        index_col_names_=index_col_names;
        fh_=sm_manager_->fhs_.at(tab_name_).get();
        len_=tab_meta_.get_col_total_len();
        context_ = context;
        cols_ = tab_meta_.cols;
        
        //2. 初始化Index_meta 即根据要查找的前缀索引的IndexMeta 找到正确的IndexMeta(最匹配的)
        index_meta_=*(tab_meta_.get_index_meta(index_col_names_));
        //3. 实现对Conditon的划分，将不能使用索引查找的列找出来，并且存放可以使用索引查找的条件
        // 为所有条件设置元数据迭代器（就是找到对应的ColMeta）
        for (auto &cond : conds) {
            // 设置左列的元数据迭代器
            auto lhs_pos = std::find_if(cols_.begin(), cols_.end(), 
                [&](const ColMeta &col) { return col.name == cond.lhs_col.col_name; });
            if (lhs_pos != cols_.end()) {
                cond.lhs_colmeta_iter = lhs_pos;
            }
            
            // 如果右边也是列，设置右列的元数据迭代器
            if (!cond.is_rhs_val) {
                auto rhs_pos = std::find_if(cols_.begin(), cols_.end(), 
                    [&](const ColMeta &col) { return col.name == cond.rhs_col.col_name; });
                if (rhs_pos != cols_.end()) {
                    cond.rhs_colmeta_iter = rhs_pos;
                }
            }
        }
        for (auto cond:conds){
            //如果在Index_col_names_说明需要使用索引调用
            //4. 实现列名到条件的映射
            auto it=std::find(index_col_names_.begin(), index_col_names_.end(), cond.lhs_col.col_name);
            if(it != index_col_names_.end()&&cond.op!=OP_NE){
                //就把这个cond放到use_index_conds_中
                use_index_conds_.push_back(cond);
                col2conds_[*it].push_back(cond); // 支持多条件
                // 因为要确保大于和小于时不会返回等于的记录，所以需要将条件在不需要索引查找的添加
                if(cond.op==OP_LT||cond.op==OP_GT){
                    unuse_index_conds_.push_back(cond);
                }
            }else{
                unuse_index_conds_.push_back(cond);
            }
        }
        conds_=conds;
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
        //1. 首先要获取Index管理器的句柄
        // 这里要获取全部的index的名字，才能正确获得索引
        std::vector<std::string> full_index_col_names;
        for (const auto &col : index_meta_.cols)
        {
            full_index_col_names.push_back(col.name);
        }
        IxIndexHandle *ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, full_index_col_names)).get();
        //2. 其次要创建需要索引查找到KEY的范围
        char *lower_key=new char[index_meta_.col_tot_len];
        char *upper_key=new char[index_meta_.col_tot_len];
        build_lower_key(lower_key);
        build_upper_key(upper_key);

        //3. 根据KEY创建scan_
        auto lower_search_key=ih->lower_bound(lower_key);
        auto upper_search_key=ih->upper_bound(upper_key);
        scan_ = std::make_unique<IxScan>(ih, lower_search_key, upper_search_key, sm_manager_->get_bpm());
        //4. 根据不使用索引的条件判断是否符合要求
        std::unique_ptr<RmRecord> rec;
        while (!scan_->is_end())
        {
            rid_ = scan_->rid();
            rec = fh_->get_record(rid_, context_);
            // 如果找到第一个符合条件的记录我们就跳出
            if (check_Conditions(unuse_index_conds_, rec))
                break;
            scan_->next();
        }

        delete[]lower_key;
        delete[]upper_key;
    }

    void nextTuple() override
    {
        std::unique_ptr<RmRecord> rec;
        if (scan_->is_end()) return;
        while (true)
        {
            scan_->next();
            if (scan_->is_end()) break;
            rid_ = scan_->rid();
            rec = fh_->get_record(rid_, context_);
            // 如果找到第一个符合条件的记录我们就跳出
            if (check_Conditions(unuse_index_conds_, rec))
                break;
        }
    }

    std::unique_ptr<RmRecord> Next() override
    {
        return fh_->get_record(rid_, context_);
    }

    bool is_end() const override { return scan_->is_end(); }

    size_t tupleLen() const override { return len_; }

    Rid &rid() override { return rid_; }

    const std::vector<ColMeta> &cols() const override { return cols_; }

private:

    /**
     * HQZ: 这里实现构建范围，需要对5种类型都构建低值范围：
     * 1. 等于：低值即为条件右值
     * 2. 大于,大于等于将低值设置为右值
     * 3. 小于，小于等于将低值这是为最小值
     * 4. 默认设置为最小值
     * 5. 如果没有对应的条件，那么应该创建最小值
     */
    void build_lower_key(char *key)
    {
        int offset = 0;
        bool range_started = false; // 关键：标记是否已遇到范围条件
        
        for(int i = 0; i < index_meta_.col_num; ++i){
            auto col = index_meta_.cols[i];

            if (range_started) {
                // 一旦开始范围查询，后续所有列都必须用最小值填充
                write_min_to_key(key + offset, col.type, col.len);
                offset += col.len;
                continue;
            }

            auto it = col2conds_.find(col.name);
            if (it != col2conds_.end()) {
                const auto &conds = it->second;
                Condition best_lower_cond;
                bool has_lower = false;
                bool is_eq = false;

                for (const auto &cond : conds) {
                    if (cond.op == OP_EQ) {
                        best_lower_cond = cond;
                        has_lower = true;
                        is_eq = true;
                        break; // 等于条件优先级最高
                    } else if (cond.op == OP_GT || cond.op == OP_GE) {
                        if (!has_lower || is_better_lower_bound(cond, best_lower_cond)) {
                            best_lower_cond = cond;
                            has_lower = true;
                        }
                    }
                }

                if (has_lower) {
                    write_condition_rhs_val_to_key(key + offset, best_lower_cond, col.len);
                    if (!is_eq) { // 如果是 > 或 >=，则标记范围查询已开始
                        range_started = true;
                    }
                } else {
                    // 有该列的条件，但没有下界条件（比如只有 <），则用最小值
                    write_min_to_key(key + offset, col.type, col.len);
                    range_started = true;
                }
            } else {
                // 没有该列的条件，后续所有列都用最小值
                write_min_to_key(key + offset, col.type, col.len);
                range_started = true;
            }
            offset += col.len;
        }
    }
    /**
     * HQZ: 这里实现构建范围，需要对5种类型都构建高值范围：
     * 1. 等于：直接创建右值
     * 2. 大于、大于等于：创建创建最大值
     * 3. 小于、小于等于：直接创建右值
     * 4. 默认情况：创建等长的最大值
     * 5. 没有条件：直接创建最大值
     */
    void build_upper_key(char *key)
    {
        int offset = 0;
        bool range_started = false; // 标记是否已遇到范围条件
        
        for(int i = 0; i < index_meta_.col_num; ++i){
            auto col = index_meta_.cols[i];

            if (range_started) {
                // 一旦开始范围查询，后续所有列都必须用最大值填充
                write_max_to_key(key + offset, col.type, col.len);
                offset += col.len;
                continue;
            }

            auto it = col2conds_.find(col.name);
            if(it != col2conds_.end()){
                const auto &conds = it->second;
                Condition best_upper_cond;
                bool has_upper = false;
                bool is_eq = false;

                for (const auto &cond : conds) {
                    if (cond.op == OP_EQ) {
                        best_upper_cond = cond;
                        has_upper = true;
                        is_eq = true;
                        break;
                    } else if (cond.op == OP_LT || cond.op == OP_LE) {
                        if (!has_upper || is_better_upper_bound(cond, best_upper_cond)) {
                            best_upper_cond = cond;
                            has_upper = true;
                        }
                    }
                }

                if (has_upper) {
                    write_condition_rhs_val_to_key(key + offset, best_upper_cond, col.len);
                    if (!is_eq) { // 如果是 < 或 <=，则标记范围查询已开始
                        range_started = true;
                    }
                } else {
                    // 有该列的条件，但没有上界条件（比如只有 >），则用最大值
                    write_max_to_key(key + offset, col.type, col.len);
                    range_started = true;
                }
            }else{
                // 没有该列的条件，后续所有列都用最大值
                write_max_to_key(key + offset, col.type, col.len);
                range_started = true;
            }
            offset += col.len;
        }
    }
    /**
     * HQZ: 实现将condition的右值写入key的函数
     */
    void write_condition_rhs_val_to_key(char *key, const Condition &cond,int len=0){
        switch (cond.rhs_val.type)
        {
        case TYPE_INT:
            *reinterpret_cast<int*>(key) = cond.rhs_val.int_val;
            break;
        case TYPE_FLOAT:
            *reinterpret_cast<float*>(key) = cond.rhs_val.float_val;
            break;
        default:
            memset(key, 0, len);
            if (len > 0 && !cond.rhs_val.str_val.empty()) {
                int copy_len = std::min((int)cond.rhs_val.str_val.length(), len);
                memcpy(key, cond.rhs_val.str_val.c_str(), copy_len);
            }
            break;
        }
    }
   
    /**
     * HQZ: 这里实现向内存中写入极值的函数，分别是写入最大值和写入最小值
     */
    void write_max_to_key(char *key,ColType type,int len){
        switch (type)
        {
        case TYPE_INT:
            *reinterpret_cast<int*>(key) = std::numeric_limits<int>::max();
            break;
        case TYPE_FLOAT:
            *reinterpret_cast<float*>(key) = std::numeric_limits<float>::max();
            break;
        default:
            memset(key, 0xFF, len);
            break;
        }
    }
    void write_min_to_key(char *key,ColType type,int len){
        switch (type)
        {
        case TYPE_INT:
            *reinterpret_cast<int*>(key) = std::numeric_limits<int>::min();
            break;
        case TYPE_FLOAT:
            *reinterpret_cast<float*>(key) = std::numeric_limits<float>::lowest();
            break;
        default:
            memset(key, 0, len);
            break;
        }
    }

    bool is_better_lower_bound(const Condition& new_cond, const Condition& current_best) {
        if (new_cond.rhs_val.type != current_best.rhs_val.type) {
            // 类型不匹配时的处理
            return false;
        }
        
        switch (new_cond.rhs_val.type) {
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
    bool is_better_upper_bound(const Condition& new_cond, const Condition& current_best) {
        if (new_cond.rhs_val.type != current_best.rhs_val.type) {
            // 类型不匹配时的处理
            return false;
        }
        
        switch (new_cond.rhs_val.type) {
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
};