
#pragma once

#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "common/condition.h"
#include "index/ix.h"
#include "system/sm.h"

struct ColRange
{
    bool has_lower_bound;
    Value lower_val;
    bool has_upper_bound;
    Value upper_val;
    bool has_equal_bound;
    Value equal_val;
    int equal_index;
    ColRange()
    {
        has_lower_bound = false;
        has_upper_bound = false;
        has_equal_bound = false;
    }
};

class IndexScanExecutor : public AbstractExecutor
{
private:
    std::string tab_name_;             // 表名称
    TabMeta tab_;                      // 表的元数据
    std::vector<Condition> conds_;     // 扫描条件
    RmFileHandle *fh_;                 // 表的数据文件句柄
    std::vector<ColMeta> cols_;        // 需要读取的字段
    size_t len_;                       // 选取出来的一条记录的长度
    std::vector<Condition> fed_conds_; // 扫描条件，和conds_字段相同

    std::vector<std::string> index_col_names_; // index scan涉及到的索引包含的字段
    IndexMeta index_meta_;                     // index scan涉及到的索引元数据

    Rid rid_;
    std::unique_ptr<RecScan> scan_;

    SmManager *sm_manager_;

    int equal_col_num;                     // 等值且在索引中连续的条件的个数
    std::vector<ColRange> other_col_range; // 不在等于范围内的条件的范围

public:
    IndexScanExecutor(SmManager *sm_manager, std::string tab_name, std::vector<Condition> conds, std::vector<std::string> index_col_names,
                      Context *context)
    {
        
    }

    void beginTuple() override
    {
        
    }

    void nextTuple() override
    {
        std::unique_ptr<RmRecord> rec;
        while (true)
        {
            // 获取下一个记录
            scan_->next();
            if (scan_->is_end())
                break;
            rid_ = scan_->rid();
            rec = fh_->get_record(rid_, context_);
            if (check_Conditions(fed_conds_, rec))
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
    // 下面就是获取每一个key在内存中的具体位置地址
    // 然后分类讨论生成

    int build_equal_key(char *key)
    {
       return 0;
    }

    void build_lower_key(char *key, int offset)
    {
        
    }

    void build_upper_key(char *key, int offset)
    {
        
    }

    // 构建范围键
    void build_range_key(char *key, int start, bool is_lower_bound)
    {
        
    }
};
