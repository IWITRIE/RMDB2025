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

#include "execution/execution_defs.h"
#include "execution/execution_manager.h"
#include "record/rm.h"
#include "system/sm.h"
#include "common/context.h"
#include "plan.h"
#include "parser/parser.h"
#include "common/common.h"
#include "analyze/analyze.h"

class Planner
{
private:
    SmManager *sm_manager_;

    bool enable_nestedloop_join = true;
    bool enable_sortmerge_join = false;
    bool write_output_file = true;

public:
    Planner(SmManager *sm_manager) : sm_manager_(sm_manager) {}

    std::shared_ptr<Plan> do_planner(std::shared_ptr<Query> query, Context *context);

    void set_enable_nestedloop_join(bool set_val) { enable_nestedloop_join = set_val; }

    void set_enable_sortmerge_join(bool set_val) { enable_sortmerge_join = set_val; }

    void set_write_output_file(bool set_val) { write_output_file = set_val; }

    bool is_write_output_file() { return write_output_file; }

private:
    std::shared_ptr<Query> logical_optimization(std::shared_ptr<Query> query, Context *context);
    std::shared_ptr<Plan> physical_optimization(std::shared_ptr<Query> query, Context *context);

    std::shared_ptr<Plan> make_one_rel(std::shared_ptr<Query> query);

    std::shared_ptr<Plan> generate_sort_plan(std::shared_ptr<Query> query, std::shared_ptr<Plan> plan);

    std::shared_ptr<Plan> generate_select_plan(std::shared_ptr<Query> query, Context *context);

    // int get_indexNo(std::string tab_name, std::vector<Condition> curr_conds);
    bool get_index_cols(std::string tab_name, std::vector<Condition> curr_conds, std::vector<std::string> &index_col_names);

    ColType interp_sv_type(ast::SvType sv_type)
    {
        std::map<ast::SvType, ColType> m = {
            {ast::SV_TYPE_INT, TYPE_INT},
            {ast::SV_TYPE_FLOAT, TYPE_FLOAT},
            {ast::SV_TYPE_STRING, TYPE_STRING},
            {ast::SV_TYPE_TIMESTAMP, TYPE_TIMESTAMP},
            {ast::SV_TYPE_DATE, TYPE_DATE},
            {ast::SV_TYPE_TIME, TYPE_TIME},
            {ast::SV_TYPE_YEAR, TYPE_YEAR}};
        return m.at(sv_type);
    }
    /**
     * HQZ: 添加辅助工具函数
     */
    std::shared_ptr<Plan> build_join_plan_from_ast(std::shared_ptr<Query> query,
                                                   std::vector<std::shared_ptr<Plan>> &table_plans);
    std::shared_ptr<Plan> convert_join_expr_to_plan(std::shared_ptr<ast::JoinExpr> join_expr,
                                                    std::map<std::string, std::shared_ptr<Plan>> &table_map,
                                                    std::shared_ptr<Query> query);
    std::shared_ptr<Plan> build_join_plan_from_where(std::shared_ptr<Query> query,
                                                     std::vector<std::shared_ptr<Plan>> &table_plans);
    Value convert_sv_value(const std::shared_ptr<ast::Value> &sv_val);
    CompOp convert_sv_comp_op(ast::SvCompOp op);

    /**
     * HQZ: 在这里添加在scan节点添加Filter的节点的功能
     */
    std::shared_ptr<Plan> add_filter_to_scan_nodes(std::shared_ptr<Plan> plan);
    /**
     * HQZ: 添加投影下推优化函数
     */
    std::shared_ptr<Plan> apply_projection_pushdown(std::shared_ptr<Plan> plan,
                                                    const std::set<std::string> &required_columns);

    std::set<std::string> get_columns_from_conditions(const std::vector<Condition> &conds);

    std::set<std::string> get_columns_from_tabcols(const std::vector<TabCol> &cols);

    std::set<std::string> collect_table_names_from_plan(std::shared_ptr<Plan> plan);

    bool column_belongs_to_subtree(const std::string &full_col_name, std::shared_ptr<Plan> subtree);
    std::string infer_table_for_column(const std::string &col_name, std::shared_ptr<JoinPlan> join_plan);

    /**
     * HQZ: 添加JOIN 构造优化的辅助函数
     */

    /**
     * HQZ: 实现获得表行数的方法
     */
    size_t get_table_cardinality(const std::string &table_name);
    /**
     * HQZ: 估算连接后的基数
     */
    double estimate_condition_selectivity(const std::vector<Condition> &conditions, const std::string &table_name);
    /**
     * HQZ: 估计两个表连接的代价
     */
    size_t estimate_join_cardinality(size_t left_card, size_t right_card,
                                     const std::vector<Condition> &join_conds);
    /**
     * HQZ: 实现判断两个表的连接条件
     */
    std::vector<Condition> find_join_conditions(const std::vector<Condition> &all_join_conds, const std::string &left_table, const std::string &right_table);
    /**
     * HQZ: 构建基于贪心构造的树
     */
    std::shared_ptr<Plan> build_optimized_join_plan(std::shared_ptr<Query> query,
                                                    std::vector<std::shared_ptr<Plan>> &table_plans);
                                                    
    /**
     * HP: 照搬自Analyze的check_column函数
     * 用于检查target是否在all_cols中存在，并且自动推断表名
     * 这里用于order，因为order的解析在plan优化才执行，所以不能直接调用
     */
    TabCol check_column(const std::vector<ColMeta> &all_cols, TabCol &target, const std::vector<std::string> &tab_names, const std::vector<std::string> &alias);
};
