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

#include "parser/parser.h"
#include "system/sm.h"
#include "common/common.h"

class Query{
    public:
    std::shared_ptr<ast::TreeNode> parse;
     // 添加 JOIN 相关字段
    std::vector<std::shared_ptr<ast::JoinExpr>> jointree;
    std::vector<Condition> join_conds;  // JOIN ON 条件
    // where条件
    std::vector<Condition> conds;
    // 投影列
    std::vector<TabCol> cols;
    //投影列的别名
    std::vector<std::string> col_aliases;
    // 表名
    std::vector<std::string> tables;
    //表的别名
    std::vector<std::string> alias;
    // update 的set 值
    std::vector<SetClause> set_clauses;
    //insert 的values值
    std::vector<Value> values;
    
    //聚合tag
    bool has_aggr;
    // group分组的属性
    std::vector<TabCol> group_cols;
    // having条件
    std::vector<Condition> having_conds;
    // limit
    int limit;
    bool has_orderby=false;

    /**
     * HQZ: 添加对Explain语句的支持
     */
    bool is_explain_=false;
    std::shared_ptr<Query> explain_subquery_;

    /**
     * HQZ: 添加对 选择所有的支持，以实现EXPLAIN的*
     */
    bool is_select_all = false;
    Query(){}

};

class Analyze
{
private:
    SmManager *sm_manager_;
public:
    Analyze(SmManager *sm_manager) : sm_manager_(sm_manager){}
    ~Analyze(){}

    std::shared_ptr<Query> do_analyze(std::shared_ptr<ast::TreeNode> root);
    
private:
    TabCol check_column(const std::vector<ColMeta> &all_cols, TabCol &target, const std::vector<std::string> &tab_names, const std::vector<std::string> &alias);
    void get_all_cols(const std::vector<std::string> &tab_names, std::vector<ColMeta> &all_cols);
    void get_clause(const std::vector<std::shared_ptr<ast::BinaryExpr>> &sv_conds, std::vector<Condition> &conds);
    void check_clause(const std::vector<std::string> &tab_names, const std::vector<std::string> &alias, std::vector<Condition> &conds);
    void check_having_clause(const std::vector<std::string> &tab_names, const std::vector<std::string> &alias, std::vector<Condition> &conds);
    Value convert_sv_value(const std::shared_ptr<ast::Value> &sv_val);
    std::shared_ptr<Expr> convert_sv_expr(const std::shared_ptr<ast::Expr> &sv_expr);
    CompOp convert_sv_comp_op(ast::SvCompOp op);
    void check_expr_col(const std::string tab_name, const std::shared_ptr<Expr> &expr, const std::vector<std::string> &tab_names, const std::vector<std::string> &alias);

    /**
     * HQZ:     添加：JOIN 相关的分析函数
     */
    void analyze_join_tree(const std::vector<std::shared_ptr<ast::JoinExpr>>& jointree, 
                          const std::vector<std::string>& tables, 
                          const std::vector<std::string>& alias);
    
    void validate_join_conditions(const std::vector<Condition>& join_conds, 
                                 const std::vector<std::string>& tables, 
                                 const std::vector<std::string>& alias);
};

