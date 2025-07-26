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

#include <cassert>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "parser/ast.h"

#include "parser/parser.h"

typedef enum PlanTag{
    T_Invalid = 1,
    T_Help,
    T_ShowTable,
    T_SetOutputFile,
    T_DescTable,
    T_CreateTable,
    T_DropTable,
    T_CreateIndex,
    T_DropIndex,
    T_ShowIndex,
    T_SetKnob,
    T_Insert,
    T_Update,
    T_Delete,
    T_select,
    T_Transaction_begin,
    T_Transaction_commit,
    T_Transaction_abort,
    T_Checkpoint,
    T_LoadFile,
    T_Transaction_rollback,
    T_SeqScan,
    T_IndexScan,
    T_NestLoop,
    T_SortMerge,    // sort merge join
    T_Sort,
    T_Projection,
    T_Explain, // 添加对Explain的支持 BY：HQZ
    T_Filter// 添加对T_Filter的支持 BY：HQZ
} PlanTag;

// 查询执行计划
class Plan
{
public:
    PlanTag tag;
    virtual ~Plan() = default;
};

class ScanPlan : public Plan
{
    public:
        ScanPlan(PlanTag tag, SmManager *sm_manager, std::string tab_name, std::string alias,std::vector<Condition> conds, std::vector<std::string> index_col_names)
        {
            Plan::tag = tag;
            tab_name_ = std::move(tab_name);
            alias_ = std::move(alias);
            conds_ = std::move(conds);
            TabMeta &tab = sm_manager->db_.get_table(tab_name_);
            cols_ = tab.cols;
            len_ = cols_.back().offset + cols_.back().len;
            fed_conds_ = conds_;
            index_col_names_ = index_col_names;
        
        }
        ~ScanPlan(){}
        // 以下变量同ScanExecutor中的变量
        std::string tab_name_;     
        // 别名
        std::string alias_;                
        std::vector<ColMeta> cols_;                
        std::vector<Condition> conds_;             
        size_t len_;                               
        std::vector<Condition> fed_conds_;
        std::vector<std::string> index_col_names_;
    
};

//HP:只加了这个类，啥接口都没写
class FilterPlan : public Plan
{
    public:
        FilterPlan(PlanTag tag, std::shared_ptr<Plan> subplan, std::vector<Condition> conds)
        {
            Plan::tag = tag;
            subplan_ = std::move(subplan);
            conds_ = std::move(conds);
        }
        ~FilterPlan(){}
        std::shared_ptr<Plan> subplan_;
        std::vector<Condition> conds_;
};

class JoinPlan : public Plan
{
    public:
        JoinPlan(PlanTag tag, std::shared_ptr<Plan> left, std::shared_ptr<Plan> right, std::vector<Condition> conds,std::vector<std::string> tbName,std::vector<std::string> alias,JoinType _type=INNER_JOIN)
        {
            Plan::tag = tag;
            left_ = std::move(left);
            right_ = std::move(right);
            conds_ = std::move(conds);
            type = _type;

            tbName_=std::move(tbName);
            alias_ = std::move(alias);
        }
        ~JoinPlan(){}
        // 左节点
        std::shared_ptr<Plan> left_;
        // 右节点
        std::shared_ptr<Plan> right_;
        // 连接条件
        std::vector<Condition> conds_;
        // future TODO: 后续可以支持的连接类型
        JoinType type;
        // 表名和别名，用来修改explain输出
        std::vector<std::string> alias_;
        std::vector<std::string> tbName_;
};

class ProjectionPlan : public Plan
{
    public:
        ProjectionPlan(PlanTag tag, std::shared_ptr<Plan> subplan, std::vector<TabCol> sel_cols, std::vector<std::string> sel_col_alias, std::vector<std::string> tbName, std::vector<std::string> alias,int limit, bool is_select_all = false)
        {
            Plan::tag = tag;
            subplan_ = std::move(subplan);
            sel_cols_ = std::move(sel_cols);
            sel_col_alias_ = std::move(sel_col_alias);
            is_select_all_ = is_select_all;
            alias_ = std::move(alias);
            tbName_ = std::move(tbName);
            having_conds_.clear();
            group_cols_.clear();
            has_agg_=false;
            limit_ = limit;
        }
        /**
         * HQZ: 新建构造函数以支持实现对聚合函数的支持
         */
        ProjectionPlan(PlanTag tag, std::shared_ptr<Plan> subplan, std::vector<TabCol> sel_cols, std::vector<std::string> sel_col_alias, std::vector<std::string> tbName, std::vector<std::string> alias, std::vector<TabCol> group_cols, std::vector<Condition> having_conds,int limit, bool is_select_all = false, bool has_agg = false)
        {
            
            Plan::tag = tag;
            subplan_ = std::move(subplan);
            sel_cols_ = std::move(sel_cols);
            sel_col_alias_ = std::move(sel_col_alias);
            is_select_all_ = is_select_all;
            alias_ = std::move(alias);
            tbName_ = std::move(tbName);
            group_cols_=std::move(group_cols);
            having_conds_=std::move(having_conds);
            has_agg_=has_agg;
            limit_ = limit;
        }
        ~ProjectionPlan(){}
        std::shared_ptr<Plan> subplan_;
        std::vector<TabCol> sel_cols_;
        std::vector<std::string> sel_col_alias_; //HP: 投影列的别名
        bool is_select_all_;
        std::vector<std::string> alias_; // 用于存储别名，方便后续处理
        std::vector<std::string> tbName_; // 用于存储表名，方便后续处理
        std::vector<Condition> having_conds_;//Having 的条件
        std::vector<TabCol> group_cols_; // group 的列
        bool has_agg_=false;//是否有Group的操作
        int limit_ = -1; // 默认没有限制行数，-1表示无限制
};

class SortPlan : public Plan
{
    public:
        SortPlan(PlanTag tag, std::shared_ptr<Plan> subplan, std::vector<TabCol> sort_cols, std::vector<ast::OrderByDir> order_dirs)
        {
            Plan::tag = tag;
            subplan_ = std::move(subplan);
            sort_cols_ = std::move(sort_cols);
            order_dirs_ = std::move(order_dirs);
        }
        ~SortPlan(){}
        std::shared_ptr<Plan> subplan_;
        std::vector<TabCol> sort_cols_; // 用于存储多个排序列
        std::vector<ast::OrderByDir> order_dirs_; // 排序方向
        
};

/**
 * HQZ: 添加聚合函数plan的接口
 */


// dml语句，包括insert; delete; update; select语句　
class DMLPlan : public Plan
{
    public:
        DMLPlan(PlanTag tag, std::shared_ptr<Plan> subplan,std::string tab_name,
                std::vector<Value> values, std::vector<Condition> conds,
                std::vector<SetClause> set_clauses)
        {
            Plan::tag = tag;
            subplan_ = std::move(subplan);
            tab_name_ = std::move(tab_name);
            values_ = std::move(values);
            conds_ = std::move(conds);
            set_clauses_ = std::move(set_clauses);
        }
        ~DMLPlan(){}
        std::shared_ptr<Plan> subplan_;
        std::string tab_name_;
        std::vector<Value> values_;
        std::vector<Condition> conds_;
        std::vector<SetClause> set_clauses_;
};

// ddl语句, 包括create/drop table; create/drop index;
class DDLPlan : public Plan
{
    public:
        DDLPlan(PlanTag tag, std::string tab_name, std::vector<std::string> col_names, std::vector<ColDef> cols)
        {
            Plan::tag = tag;
            tab_name_ = std::move(tab_name);
            cols_ = std::move(cols);
            tab_col_names_ = std::move(col_names);
        }
        ~DDLPlan(){}
        std::string tab_name_;
        std::vector<std::string> tab_col_names_;
        std::vector<ColDef> cols_;
};

// help; show tables; desc tables; begin; abort; commit; rollback语句对应的plan
class OtherPlan : public Plan
{
    public:
        OtherPlan(PlanTag tag, std::string tab_name)
        {
            Plan::tag = tag;
            tab_name_ = std::move(tab_name);            
        }
        ~OtherPlan(){}
        std::string tab_name_;
};

// Set Knob Plan
class SetKnobPlan : public Plan
{
    public:
        SetKnobPlan(ast::SetKnobType knob_type, bool bool_value) {
            Plan::tag = T_SetKnob;
            set_knob_type_ = knob_type;
            bool_value_ = bool_value;
        }
    ast::SetKnobType set_knob_type_;
    bool bool_value_;
};

/**
 * HQZ: 添加ExplainPlan 
 */

class ExplainPlan : public Plan
{
    public:
        ExplainPlan(std::shared_ptr<Plan> subplan)
        {
            Plan::tag = T_Explain;
            subplan_ = std::move(subplan);
        }
        ~ExplainPlan(){}
        std::shared_ptr<Plan> subplan_;
};

class LoadPlan : public Plan
{
    public:
        LoadPlan(PlanTag tag, std::string file_name, std::string tab_name)
        {
            Plan::tag = tag;
            file_name_ = std::move(file_name);
            tab_name_ = std::move(tab_name);
        }
        ~LoadPlan(){}
        std::string file_name_;
        std::string tab_name_;
};

class plannerInfo{
    //记录plan的信息
    public:
    std::shared_ptr<ast::SelectStmt> parse;//select的解析结果
    std::vector<Condition> where_conds;//where条件
    std::vector<TabCol> sel_cols;//投影条件
    std::vector<std::string> sel_col_alias; //HP: 投影条件的别名
    std::shared_ptr<Plan> plan;
    std::vector<std::shared_ptr<Plan>> table_scan_executors;
    std::vector<SetClause> set_clauses;//update的set条件
    plannerInfo(std::shared_ptr<ast::SelectStmt> parse_):parse(std::move(parse_)){}

};


