/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "planner.h"

#include <memory>

#include "execution/executor_delete.h"
#include "execution/executor_index_scan.h"
#include "execution/executor_insert.h"
#include "execution/executor_nestedloop_join.h"
#include "execution/executor_projection.h"
#include "execution/executor_seq_scan.h"
#include "execution/executor_update.h"
#include "index/ix.h"
#include "record_printer.h"
#include "analyze/analyze.h"

// 目前的索引匹配规则为：完全匹配索引字段，且全部为单点查询，不会自动调整where条件的顺序
/**
 * HQZ: 对这里的条件进行修改，满足如下条件之一返回TRUE：
 *      1. 如果完全匹配字段，则调用索引，返回TRUE
 *      2. 如果前缀匹配字段，则调用索引，返回TRUE
 */
// 修改 planner.cpp 中的 get_index_cols 函数
bool Planner::get_index_cols(std::string tab_name, std::vector<Condition> curr_conds, std::vector<std::string> &index_col_names)
{
    index_col_names.clear();
    
    // 收集所有可用的查询条件列
    std::set<std::string> available_cols;
    for (auto &cond : curr_conds)
    {
        if (cond.is_rhs_val && cond.op != OP_NE && cond.lhs_col.tab_name.compare(tab_name) == 0)
        {
            available_cols.insert(cond.lhs_col.col_name);
        }
    }
    
    if (available_cols.empty()) {
        return false;
    }
    
    TabMeta &tab = sm_manager_->db_.get_table(tab_name);
    
    // 寻找最佳匹配的索引
    std::vector<std::string> best_match_cols;
    int best_match_score = 0;
    
    for (const auto &index : tab.indexes) {
        std::vector<std::string> current_match;
        int match_score = 0;
        
        // 检查这个索引能匹配多少查询条件
        for (const auto &index_col : index.cols) {
            if (available_cols.find(index_col.name) != available_cols.end()) {
                current_match.push_back(index_col.name);
                match_score++;
            } else {
                // 如果是连续匹配，遇到不匹配的就停止
                break;
            }
        }
        
        // 如果这个索引的匹配度更好，更新最佳匹配
        if (match_score > best_match_score && !current_match.empty()) {
            best_match_score = match_score;
            best_match_cols = current_match;
        }
    }
    
    if (best_match_score > 0) {
        index_col_names = best_match_cols;
        return true;
    }
    
    return false;
}

/**
 * @brief 表算子条件谓词生成
 *
 * @param conds 条件
 * @param tab_names 表名
 * @return std::vector<Condition>
 */
std::vector<Condition> pop_conds(std::vector<Condition> &conds, std::string tab_names)
{
    // auto has_tab = [&](const std::string &tab_name) {
    //     return std::find(tab_names.begin(), tab_names.end(), tab_name) != tab_names.end();
    // };
    std::vector<Condition> solved_conds;
    auto it = conds.begin();
    while (it != conds.end())
    {
        if ((tab_names.compare(it->lhs_col.tab_name) == 0 && it->is_rhs_val) || (it->lhs_col.tab_name.compare(it->rhs_col.tab_name) == 0))
        {
            solved_conds.emplace_back(std::move(*it));
            it = conds.erase(it);
        }
        else
        {
            it++;
        }
    }
    return solved_conds;
}

int push_conds(Condition *cond, std::shared_ptr<Plan> plan)
{
    if (auto x = std::dynamic_pointer_cast<ScanPlan>(plan))
    {
        if (x->tab_name_.compare(cond->lhs_col.tab_name) == 0)
        {
            return 1;
        }
        else if (x->tab_name_.compare(cond->rhs_col.tab_name) == 0)
        {
            return 2;
        }
        else
        {
            return 0;
        }
    }
    else if (auto x = std::dynamic_pointer_cast<JoinPlan>(plan))
    {
        int left_res = push_conds(cond, x->left_);
        // 条件已经下推到左子节点
        if (left_res == 3)
        {
            return 3;
        }
        int right_res = push_conds(cond, x->right_);
        // 条件已经下推到右子节点
        if (right_res == 3)
        {
            return 3;
        }
        // 左子节点或右子节点有一个没有匹配到条件的列
        if (left_res == 0 || right_res == 0)
        {
            return left_res + right_res;
        }
        // 左子节点匹配到条件的右边
        if (left_res == 2)
        {
            // 需要将左右两边的条件变换位置
            std::map<CompOp, CompOp> swap_op = {
                {OP_EQ, OP_EQ},
                {OP_NE, OP_NE},
                {OP_LT, OP_GT},
                {OP_GT, OP_LT},
                {OP_LE, OP_GE},
                {OP_GE, OP_LE},
            };
            std::swap(cond->lhs_col, cond->rhs_col);
            cond->op = swap_op.at(cond->op);
        }
        x->conds_.emplace_back(std::move(*cond));
        return 3;
    }
    return false;
}

std::shared_ptr<Plan> pop_scan(int *scantbl, std::string table, std::vector<std::string> &joined_tables,
                               std::vector<std::shared_ptr<Plan>> plans)
{
    for (size_t i = 0; i < plans.size(); i++)
    {
        auto x = std::dynamic_pointer_cast<ScanPlan>(plans[i]);
        if (x->tab_name_.compare(table) == 0)
        {
            scantbl[i] = 1;
            joined_tables.emplace_back(x->tab_name_);
            return plans[i];
        }
    }
    return nullptr;
}

std::shared_ptr<Query> Planner::logical_optimization(std::shared_ptr<Query> query, Context *context)
{
    /**
     *  逻辑优化：
     * 这里还没开始拆分成算子树，不在这处理节点下推
     * 我们先去除一些不必要的条件
     * TODO：HP：
     * 1.死条件
     */
    
    // TODO 实现逻辑优化规则
    

    return query;
}

std::shared_ptr<Plan> Planner::physical_optimization(std::shared_ptr<Query> query, Context *context)
{
    std::shared_ptr<Plan> plan = make_one_rel(query);
    
    // 其他物理优化

    // 处理orderby
    plan = generate_sort_plan(query, std::move(plan));
    
    return plan;
}

std::shared_ptr<Plan> Planner::make_one_rel(std::shared_ptr<Query> query)
{
    auto x = std::dynamic_pointer_cast<ast::SelectStmt>(query->parse);
    std::vector<std::string> tables = query->tables;
    std::vector<std::string> alias = query->alias;
    // Scan table , 生成Scan表算子列表tab_nodes，生成Scanplan
    std::vector<std::shared_ptr<Plan>> table_scan_executors(tables.size());
    for (size_t i = 0; i < tables.size(); i++)
    {
        auto curr_conds = pop_conds(query->conds, tables[i]); // 获取where过滤条件
        // int index_no = get_indexNo(tables[i], curr_conds);
        std::vector<std::string> index_col_names;
        bool index_exist = get_index_cols(tables[i], curr_conds, index_col_names);
        
        //判断能不能用索引查询
        if (index_exist == false)
        { // 该表没有索引
            index_col_names.clear();
            table_scan_executors[i] =
                std::make_shared<ScanPlan>(T_SeqScan, sm_manager_, tables[i], alias[i], curr_conds, index_col_names);
        }
        else
        { // 存在索引
            table_scan_executors[i] =
                std::make_shared<ScanPlan>(T_IndexScan, sm_manager_, tables[i], alias[i], curr_conds, index_col_names);
        }
    }
    // 只有一个表，不需要join。
    if (tables.size() == 1)
    {
        return table_scan_executors[0];
    }
    query->join_conds.insert(query->join_conds.end(),query->conds.begin(),query->conds.end());
    // return build_optimized_join_plan(query,table_scan_executors);
    return build_join_plan_from_ast(query, table_scan_executors);
    // if (!query->jointree.empty()) {
    //     return build_join_plan_from_ast(query, table_scan_executors);
    // }
    // 如果没有join，那么肯定是单表，这里是不是不会进入这个return
    //return build_join_plan_from_where(query, table_scan_executors);


}
/**
 * HQZ: 对这个函数进行修改支持对聚合函数的排序，目前的逻辑是：
 * 1. 如果没有聚合函数，is_use_agg_设置为false
 * 2. 如果有聚合函数，is_use_agg_设置为true
 * 3. 并且如果有聚合函数，在sortplan下面创建一个ProjectionPlan，
 *      1. Projectionplan 上面的节点包括最上层要选择的聚合函数的节点，以及其他被GroupBy的所有节点
 *          还有数据orderby要用到的聚合函数的点
 * 
 * 实现思路：
 * 1. 判断聚合函数是否符合条件（不是Group的点）
 * 2. 记录使用的聚合函数的点并且向后传递
 * 3. 创建相应的ProjectionNode
 * 4.
 */
std::shared_ptr<Plan> Planner::generate_sort_plan(std::shared_ptr<Query> query, std::shared_ptr<Plan> plan)
{
    auto x = std::dynamic_pointer_cast<ast::SelectStmt>(query->parse);
    if (!x->has_sort)
    { // 不需要排序
        return plan;
    }

    std::vector<std::string> tables = query->tables;
    std::vector<ColMeta> all_cols;
    for (auto &sel_tab_name : tables)
    {
        // 获取所有表的所有colmeta
        const auto &sel_tab_cols = sm_manager_->db_.get_table(sel_tab_name).cols;
        all_cols.insert(all_cols.end(), sel_tab_cols.begin(), sel_tab_cols.end());
    }
    // 对每个排序的属性找到表里面对应的列（注意这里可能出现别名的情况）
    std::vector<std::string> alias = query->col_aliases;
    std::vector<TabCol> sel_cols = query->cols;
    
    std::vector<TabCol> sort_cols;  // 用于存储排序的列
    std::vector<ast::OrderByDir> order_dirs; // 用于存储排序的方向
    std::vector<TabCol> orderby_use_agg_cols;// 存储orderby中用于存储orderby聚合函数的列 
    for(auto &order : x->orders)
    {
        
        TabCol sort_col;
        sort_col.tab_name = order->col->tab_name; // 获取表名,可能为空
        sort_col.col_name = order->col->col_name; // 获取列名
        
        // 如果是用别名表示的，那么它的列名将会是别名
        for(size_t i = 0; i < alias.size(); i++)
        {
            if (alias[i] == sort_col.col_name)
            {
                sort_col.col_name = sel_cols[i].col_name; // 将别名转换为实际列名
                sort_col.tab_name = sel_cols[i].tab_name; // 将别名转换为实际表名
                break;
            }
        }
        check_column(all_cols, sort_col, query->tables, query->alias); // 检查列是否存在，可能会抛出异常
        
        sort_cols.push_back(sort_col);
        order_dirs.push_back(order->orderby_dir); // 获取排序方向
    }
    if(query->has_aggr||!query->group_cols.empty()){
        std::vector<std::string> sel_cols;
        auto proj_cols=query->group_cols;
        for (auto it:query->group_cols ){
            sel_cols.push_back(it.col_name);
        }
        for (auto it:query->cols){
            if(it.aggr!=ast::AggregationType::NO_AGGR){
                sel_cols.push_back(it.col_name);
                proj_cols.push_back(it);
            }
        }
        auto plannerRoot = std::make_shared<ProjectionPlan>(T_Projection, std::move(plan),
                                                       (proj_cols),
                                                       (sel_cols), query->tables, query->alias, query->group_cols, query->having_conds, query->limit, query->is_select_all,query->has_aggr);
        query->has_orderby=true;
        return std::make_shared<SortPlan>(T_Sort, std::move(plannerRoot), sort_cols,
                                      order_dirs);
    }
    ///在这里生成projectplan，然后吧要order的列放到ProjectionPlan中去
    return std::make_shared<SortPlan>(T_Sort, std::move(plan), sort_cols,
                                      order_dirs);
}

/**
 * @brief select plan 生成
 *
 * @param sel_cols select plan 选取的列
 * @param tab_names select plan 目标的表
 * @param conds select plan 选取条件
 */
std::shared_ptr<Plan> Planner::generate_select_plan(std::shared_ptr<Query> query, Context *context)
{
    // 逻辑优化
    query = logical_optimization(std::move(query), context);

    // 物理优化
    auto sel_cols = query->cols;
    std::shared_ptr<Plan> plannerRoot = physical_optimization(query, context);
    
    // 传入投影列的别名
    std::vector<std::string> sel_col_alias(query->col_aliases);
    if((!query->has_aggr && query->group_cols.empty())||query->has_orderby){
        plannerRoot = std::make_shared<ProjectionPlan>(T_Projection, std::move(plannerRoot),
                                                       std::move(sel_cols),
                                                       std::move(sel_col_alias),
                                                       query->tables, query->alias, query->limit,query->is_select_all);
    }else{
        plannerRoot = std::make_shared<ProjectionPlan>(T_Projection, std::move(plannerRoot),
                                                       std::move(sel_cols),
                                                       std::move(sel_col_alias), query->tables, query->alias, query->group_cols, query->having_conds, query->limit, query->is_select_all,query->has_aggr);
    }
    
    /**
     * HQZ: 在这里实现投影下推，刚刚发现已经实现 了下推
     */
    if (auto projection_plan = std::dynamic_pointer_cast<ProjectionPlan>(plannerRoot)) {
        // 收集顶层投影所需的列
        std::set<std::string> required_columns = get_columns_from_tabcols(projection_plan->sel_cols_);
        std::set<std::string> group_columns = get_columns_from_tabcols(projection_plan->group_cols_);
        required_columns.insert(group_columns.begin(), group_columns.end());
        for(auto&having_conds:projection_plan->having_conds_){
            std::string col=having_conds.lhs_col.tab_name+"."+having_conds.lhs_col.col_name;
            required_columns.insert(col);
        }
        // 应用投影下推
        if(!projection_plan->is_select_all_)projection_plan->subplan_ = apply_projection_pushdown(projection_plan->subplan_, required_columns);
    }
    /**
     * HQZ: 在这里添加调用添加FILTER 的问题
     */
    plannerRoot=add_filter_to_scan_nodes(plannerRoot);
    return plannerRoot;
}

// 生成DDL语句和DML语句的查询执行计划
std::shared_ptr<Plan> Planner::do_planner(std::shared_ptr<Query> query, Context *context)
{
    std::shared_ptr<Plan> plannerRoot;
    if (auto x = std::dynamic_pointer_cast<ast::CreateTable>(query->parse))
    {
        // create table;
        std::vector<ColDef> col_defs;
        for (auto &field : x->fields)
        {
            if (auto sv_col_def = std::dynamic_pointer_cast<ast::ColDef>(field))
            {
                ColDef col_def = {.name = sv_col_def->col_name,
                                  .type = interp_sv_type(sv_col_def->type_len->type),
                                  .len = sv_col_def->type_len->len};
                col_defs.push_back(col_def);
            }
            else
            {
                throw InternalError("Unexpected field type");
            }
        }
        plannerRoot = std::make_shared<DDLPlan>(T_CreateTable, x->tab_name, std::vector<std::string>(), col_defs);
    }
    else if (auto x = std::dynamic_pointer_cast<ast::DropTable>(query->parse))
    {
        // drop table;
        plannerRoot = std::make_shared<DDLPlan>(T_DropTable, x->tab_name, std::vector<std::string>(), std::vector<ColDef>());
    }
    else if (auto x = std::dynamic_pointer_cast<ast::CreateIndex>(query->parse))
    {
        // create index;
        plannerRoot = std::make_shared<DDLPlan>(T_CreateIndex, x->tab_name, x->col_names, std::vector<ColDef>());
    }
    else if (auto x = std::dynamic_pointer_cast<ast::DropIndex>(query->parse))
    {
        // drop index
        plannerRoot = std::make_shared<DDLPlan>(T_DropIndex, x->tab_name, x->col_names, std::vector<ColDef>());
    }
    else if (auto x = std::dynamic_pointer_cast<ast::ShowIndex>(query->parse))
    {
        // show index;
        return std::make_shared<OtherPlan>(T_ShowIndex, x->tab_name);
    }
    else if (auto x = std::dynamic_pointer_cast<ast::InsertStmt>(query->parse))
    {
        // insert;
        // 生成表扫描方式
        std::shared_ptr<Plan> table_scan_executors;
        // 只有一张表，不需要进行物理优化了
        // int index_no = get_indexNo(x->tab_name, query->conds);
        std::vector<std::string> index_col_names;
        bool index_exist = get_index_cols(x->tab_name, query->conds, index_col_names);

        if (index_exist == false)
        { // 该表没有索引
            index_col_names.clear();
            table_scan_executors =
                std::make_shared<ScanPlan>(T_SeqScan, sm_manager_, x->tab_name, x->alias, query->conds, index_col_names);
        }
        else
        { // 存在索引
            table_scan_executors =
                std::make_shared<ScanPlan>(T_IndexScan, sm_manager_, x->tab_name, x->alias, query->conds, index_col_names);
        }
        plannerRoot = std::make_shared<DMLPlan>(T_Insert, std::shared_ptr<Plan>(), x->tab_name,
                                                query->values, std::vector<Condition>(), std::vector<SetClause>());
    }
    else if (auto x = std::dynamic_pointer_cast<ast::DeleteStmt>(query->parse))
    {
        // delete;
        // 生成表扫描方式
        std::shared_ptr<Plan> table_scan_executors;
        // 只有一张表，不需要进行物理优化了
        // int index_no = get_indexNo(x->tab_name, query->conds);
        std::vector<std::string> index_col_names;
        bool index_exist = get_index_cols(x->tab_name, query->conds, index_col_names);

        if (index_exist == false)
        { // 该表没有索引
            index_col_names.clear();
            table_scan_executors =
                std::make_shared<ScanPlan>(T_SeqScan, sm_manager_, x->tab_name, x->alias, query->conds, index_col_names);
        }
        else
        { // 存在索引
            table_scan_executors =
                std::make_shared<ScanPlan>(T_IndexScan, sm_manager_, x->tab_name, x->alias, query->conds, index_col_names);
        }

        plannerRoot = std::make_shared<DMLPlan>(T_Delete, table_scan_executors, x->tab_name,
                                                std::vector<Value>(), query->conds, std::vector<SetClause>());
    }
    else if (auto x = std::dynamic_pointer_cast<ast::UpdateStmt>(query->parse))
    {
        // update;
        // 生成表扫描方式
        std::shared_ptr<Plan> table_scan_executors;
        // 只有一张表，不需要进行物理优化了
        // int index_no = get_indexNo(x->tab_name, query->conds);
        std::vector<std::string> index_col_names;
        bool index_exist = get_index_cols(x->tab_name, query->conds, index_col_names);

        if (index_exist == false)
        { // 该表没有索引
            index_col_names.clear();
            table_scan_executors =
                std::make_shared<ScanPlan>(T_SeqScan, sm_manager_, x->tab_name, x->alias, query->conds, index_col_names);
        }
        else
        { // 存在索引
            table_scan_executors =
                std::make_shared<ScanPlan>(T_IndexScan, sm_manager_, x->tab_name, x->alias, query->conds, index_col_names);
        }
        plannerRoot = std::make_shared<DMLPlan>(T_Update, table_scan_executors, x->tab_name,
                                                std::vector<Value>(), query->conds,
                                                query->set_clauses);
    }
    else if (auto x = std::dynamic_pointer_cast<ast::SelectStmt>(query->parse))
    {

        std::shared_ptr<plannerInfo> root = std::make_shared<plannerInfo>(x);
        // 生成select语句的查询执行计划
        std::shared_ptr<Plan> projection = generate_select_plan(std::move(query), context);
        plannerRoot = std::make_shared<DMLPlan>(T_select, projection, std::string(), std::vector<Value>(),
                                                std::vector<Condition>(), std::vector<SetClause>());
    }
    else if (auto x = std::dynamic_pointer_cast<ast::ExplainStmt>(query->parse))
    {
        /**
         * HQZ: 在这里添加对EXPLAIN的解析
         */
        auto sub_plan = do_planner(query->explain_subquery_, context);
        // 创建 EXPLAIN 计划
        plannerRoot = std::make_shared<ExplainPlan>(sub_plan);
    }
    else
    {
        throw InternalError("Unexpected AST root");
    }
    return plannerRoot;
}

/**
 * HQZ: 添加辅助函数
 */
// 在文件末尾添加这些函数：

std::shared_ptr<Plan> Planner::build_join_plan_from_ast(std::shared_ptr<Query> query, 
                                                       std::vector<std::shared_ptr<Plan>>& table_plans) {
    // 创建表名到 Plan 的映射
    std::map<std::string, std::shared_ptr<Plan>> table_map;
    for (size_t i = 0; i < query->tables.size(); i++) {
        table_map[query->tables[i]] = table_plans[i];
        //这里别名也写了映射
        if (!query->alias[i].empty() && query->alias[i] != query->tables[i]) {
            table_map[query->alias[i]] = table_plans[i];
        }
    }
    
    // 从最外层的 JOIN 表达式开始转换
    // jointree 中通常第一个元素是根 JOIN
    return convert_join_expr_to_plan(query->jointree[0], table_map, query);
}

std::shared_ptr<Plan> Planner::convert_join_expr_to_plan(std::shared_ptr<ast::JoinExpr> join_expr,
                                                        std::map<std::string, std::shared_ptr<Plan>>& table_map,
                                                        std::shared_ptr<Query> query) {
    std::shared_ptr<Plan> left_plan;
    std::shared_ptr<Plan> right_plan;
    
    // 处理左子树
    if (auto left_table = std::dynamic_pointer_cast<ast::TableRef>(join_expr->left)) {
        auto table_key = left_table->tab_name;
        left_plan = table_map[table_key];
    } else if (auto left_join = std::dynamic_pointer_cast<ast::JoinExpr>(join_expr->left)) {
        left_plan = convert_join_expr_to_plan(left_join, table_map, query);
    }
    
    // 处理右子树
    if (auto right_table = std::dynamic_pointer_cast<ast::TableRef>(join_expr->right)) {
        auto table_key = right_table->tab_name;
        right_plan = table_map[table_key];
    } else if (auto right_join = std::dynamic_pointer_cast<ast::JoinExpr>(join_expr->right)) {
        right_plan = convert_join_expr_to_plan(right_join, table_map, query);
    }
    
    std::vector<std::string> tbNames = query->tables;
    std::vector<std::string> tbAlias = query->alias;
    
    // **获取左右子树涉及的表名**
    std::set<std::string> left_tables;
    std::set<std::string> right_tables;
    
    // 收集左子树的表名
    if (auto left_table = std::dynamic_pointer_cast<ast::TableRef>(join_expr->left)) {
        left_tables.insert(left_table->tab_name);
    } else if (auto left_join = std::dynamic_pointer_cast<ast::JoinExpr>(join_expr->left)) {
        // 递归收集左子树的所有表名
        std::function<void(std::shared_ptr<ast::JoinExpr>, std::set<std::string>&)> collect_left_tables = 
            [&](std::shared_ptr<ast::JoinExpr> join, std::set<std::string>& tables) {
                if (auto left_tab = std::dynamic_pointer_cast<ast::TableRef>(join->left)) {
                    tables.insert(left_tab->tab_name);
                } else if (auto left_j = std::dynamic_pointer_cast<ast::JoinExpr>(join->left)) {
                    collect_left_tables(left_j, tables);
                }
                if (auto right_tab = std::dynamic_pointer_cast<ast::TableRef>(join->right)) {
                    tables.insert(right_tab->tab_name);
                } else if (auto right_j = std::dynamic_pointer_cast<ast::JoinExpr>(join->right)) {
                    collect_left_tables(right_j, tables);
                }
            };
        collect_left_tables(left_join, left_tables);
    }
    
    // 收集右子树的表名
    if (auto right_table = std::dynamic_pointer_cast<ast::TableRef>(join_expr->right)) {
        right_tables.insert(right_table->tab_name);
    } else if (auto right_join = std::dynamic_pointer_cast<ast::JoinExpr>(join_expr->right)) {
        // 递归收集右子树的所有表名
        std::function<void(std::shared_ptr<ast::JoinExpr>, std::set<std::string>&)> collect_right_tables = 
            [&](std::shared_ptr<ast::JoinExpr> join, std::set<std::string>& tables) {
                if (auto left_tab = std::dynamic_pointer_cast<ast::TableRef>(join->left)) {
                    tables.insert(left_tab->tab_name);
                } else if (auto left_j = std::dynamic_pointer_cast<ast::JoinExpr>(join->left)) {
                    collect_right_tables(left_j, tables);
                }
                if (auto right_tab = std::dynamic_pointer_cast<ast::TableRef>(join->right)) {
                    tables.insert(right_tab->tab_name);
                } else if (auto right_j = std::dynamic_pointer_cast<ast::JoinExpr>(join->right)) {
                    collect_right_tables(right_j, tables);
                }
            };
        collect_right_tables(right_join, right_tables);
    }
    
    // 处理ON条件
    std::vector<Condition> join_conditions;
    for (const auto& ast_cond : join_expr->on_conds) {
        Condition cond;
        cond.lhs_col = TabCol(ast_cond->lhs->tab_name, ast_cond->lhs->col_name);
        
        // 转换别名为表名
        for(int i = 0; i < tbNames.size(); i++) {
            if (tbAlias[i] == cond.lhs_col.tab_name) {
                cond.lhs_col.tab_name = tbNames[i];
                break;
            }
        }
        if (cond.lhs_col.tab_name.empty()) {
            for (const auto& table_name : tbNames) {
                try {
                    const TabMeta &tab = sm_manager_->db_.get_table(table_name);
                    for (const auto& col : tab.cols) {
                        if (col.name == cond.lhs_col.col_name) {
                            cond.lhs_col.tab_name = table_name;
                            break;
                        }
                    }
                    if (!cond.lhs_col.tab_name.empty()) {
                        break; // 找到匹配的表，退出循环
                    }
                } catch (...) {
                    // 忽略表不存在的错误
                }
            }
        }
        cond.op = convert_sv_comp_op(ast_cond->op);
        
        if (auto rhs_val = std::dynamic_pointer_cast<ast::Value>(ast_cond->rhs)) {
            cond.is_rhs_val = true;
            cond.rhs_val = convert_sv_value(rhs_val);
        } else if (auto rhs_col = std::dynamic_pointer_cast<ast::Col>(ast_cond->rhs)) {
            cond.is_rhs_val = false;
            cond.rhs_col = TabCol(rhs_col->tab_name, rhs_col->col_name);
            
            for(int i = 0; i < tbNames.size(); i++) {
                if (tbAlias[i] == cond.rhs_col.tab_name) {
                    cond.rhs_col.tab_name = tbNames[i];
                    break;
                }
            }
            // 如果右侧表名为空，同样尝试推导
            if (cond.rhs_col.tab_name.empty()) {
                for (const auto& table_name : tbNames) {
                    try {
                        const TabMeta &tab = sm_manager_->db_.get_table(table_name);
                        for (const auto& col : tab.cols) {
                            if (col.name == cond.rhs_col.col_name) {
                                cond.rhs_col.tab_name = table_name;
                                break;
                            }
                        }
                        if (!cond.rhs_col.tab_name.empty()) {
                            break; // 找到匹配的表，退出循环
                        }
                    } catch (...) {
                        // 忽略表不存在的错误
                    }
                }
            }
        }
        join_conditions.push_back(cond);
    }
    
    // 创建 JOIN Plan
    PlanTag join_type;
    switch (join_expr->type) {
        case INNER_JOIN:
            join_type = enable_nestedloop_join ? T_NestLoop : T_SortMerge;
            break;
        case LEFT_JOIN:
        case RIGHT_JOIN:
            join_type = T_NestLoop; // 暂时只支持 NestedLoop 处理外连接
            break;
        case SEMI_JOIN:
            join_type = T_NestLoop;
            break;
        case ANTI_JOIN:
            join_type = T_NestLoop;
            break;
        default:
            throw InternalError("Unsupported JOIN type");
    }
    
    // return std::make_shared<JoinPlan>(join_type, left_plan, right_plan, join_conditions, 
    //                                 query->tables, query->alias,w_conds, join_expr->type);
    return std::make_shared<JoinPlan>(join_type, left_plan, right_plan, join_conditions, 
                                    query->tables, query->alias, join_expr->type);
}

// 原有的基于 WHERE 条件的 JOIN 逻辑
std::shared_ptr<Plan> Planner::build_join_plan_from_where(std::shared_ptr<Query> query,
                                                         std::vector<std::shared_ptr<Plan>>& table_scan_executors) {
    auto x = std::dynamic_pointer_cast<ast::SelectStmt>(query->parse);
    auto conds = std::move(query->conds);
    std::shared_ptr<Plan> table_join_executors;
    std::vector<int> scantbl(query->tables.size(), -1);
    
    if(conds.size() >= 1) {
        // 有连接条件
        std::vector<std::string> joined_tables;
        auto it = conds.begin();
        
        // 根据连接条件，生成第一层join
        while (it != conds.end()) {
            std::shared_ptr<Plan> left, right;
            left = pop_scan(scantbl.data(), it->lhs_col.tab_name, joined_tables, table_scan_executors);
            right = pop_scan(scantbl.data(), it->rhs_col.tab_name, joined_tables, table_scan_executors);
            
            if (left && right) {
                std::vector<Condition> join_conds{*it};
                
                // 判断使用哪种join方式
                if(enable_nestedloop_join && enable_sortmerge_join) {
                    table_join_executors = std::make_shared<JoinPlan>(T_NestLoop, std::move(left), std::move(right), join_conds, x->tabs, x->alias);
                } else if(enable_nestedloop_join) {
                    table_join_executors = std::make_shared<JoinPlan>(T_NestLoop, std::move(left), std::move(right), join_conds, x->tabs, x->alias);
                } else if(enable_sortmerge_join) {
                    table_join_executors = std::make_shared<JoinPlan>(T_SortMerge, std::move(left), std::move(right), join_conds, x->tabs, x->alias);
                } else {
                    throw RMDBError("No join executor selected!");
                }
                
                it = conds.erase(it);
                break;
            } else {
                ++it;
            }
        }
        
        // 根据连接条件，生成第2-n层join
        it = conds.begin();
        while (it != conds.end()) {
            std::shared_ptr<Plan> left_need_to_join_executors = nullptr;
            std::shared_ptr<Plan> right_need_to_join_executors = nullptr;
            bool isneedreverse = false;
            
            if (std::find(joined_tables.begin(), joined_tables.end(), it->lhs_col.tab_name) == joined_tables.end()) {
                left_need_to_join_executors = pop_scan(scantbl.data(), it->lhs_col.tab_name, joined_tables, table_scan_executors);
            }
            if (std::find(joined_tables.begin(), joined_tables.end(), it->rhs_col.tab_name) == joined_tables.end()) {
                right_need_to_join_executors = pop_scan(scantbl.data(), it->rhs_col.tab_name, joined_tables, table_scan_executors);
                isneedreverse = true;
            }
            
            if(left_need_to_join_executors != nullptr && right_need_to_join_executors != nullptr) {
                std::vector<Condition> join_conds{*it};
                std::shared_ptr<Plan> temp_join_executors = std::make_shared<JoinPlan>(T_NestLoop,
                                                                        std::move(left_need_to_join_executors),
                                                                        std::move(right_need_to_join_executors),
                                                                        join_conds, x->tabs, x->alias);
                table_join_executors = std::make_shared<JoinPlan>(T_NestLoop, std::move(temp_join_executors),
                                                                  std::move(table_join_executors),
                                                                  std::vector<Condition>(), x->tabs, x->alias);
            } else if(left_need_to_join_executors != nullptr || right_need_to_join_executors != nullptr) {
                if(isneedreverse) {
                    std::map<CompOp, CompOp> swap_op = {
                        {OP_EQ, OP_EQ}, {OP_NE, OP_NE}, {OP_LT, OP_GT}, {OP_GT, OP_LT}, {OP_LE, OP_GE}, {OP_GE, OP_LE},
                    };
                    std::swap(it->lhs_col, it->rhs_col);
                    it->op = swap_op.at(it->op);
                    left_need_to_join_executors = std::move(right_need_to_join_executors);
                }
                std::vector<Condition> join_conds{*it};
                table_join_executors = std::make_shared<JoinPlan>(T_NestLoop, std::move(left_need_to_join_executors),
                                                                  std::move(table_join_executors), join_conds, x->tabs, x->alias);
            } else {
                push_conds(&(*it), table_join_executors);
            }
            it = conds.erase(it);
        }
    } else {
        // 没有连接条件，使用第一个表
        table_join_executors = table_scan_executors[0];
        scantbl[0] = 1;
    }
    
    // 连接剩余表（使用笛卡尔积）
    for (size_t i = 0; i < query->tables.size(); i++) {
        if(scantbl[i] == -1) {
            table_join_executors = std::make_shared<JoinPlan>(T_NestLoop, std::move(table_scan_executors[i]),
                                                              std::move(table_join_executors), std::vector<Condition>(), x->tabs, x->alias);
        }
    }
    
    return table_join_executors;
}

// 辅助函数：转换 AST 值到 Value 对象
Value Planner::convert_sv_value(const std::shared_ptr<ast::Value> &sv_val) {
    Value val;
    if (auto int_lit = std::dynamic_pointer_cast<ast::IntLit>(sv_val)) {
        val.set_int(int_lit->val);
    } else if (auto float_lit = std::dynamic_pointer_cast<ast::FloatLit>(sv_val)) {
        val.set_float(float_lit->val);
    } else if (auto str_lit = std::dynamic_pointer_cast<ast::StringLit>(sv_val)) {
        val.set_str(str_lit->val);
    } else {
        throw InternalError("Unexpected sv value type");
    }
    return val;
}

// 辅助函数：转换比较操作符
CompOp Planner::convert_sv_comp_op(ast::SvCompOp op) {
    std::map<ast::SvCompOp, CompOp> m = {
        {ast::SV_OP_EQ, OP_EQ}, {ast::SV_OP_NE, OP_NE}, {ast::SV_OP_LT, OP_LT},
        {ast::SV_OP_GT, OP_GT}, {ast::SV_OP_LE, OP_LE}, {ast::SV_OP_GE, OP_GE},
    };
    return m.at(op);
}


/**
 * HQZ: 遍历Plan树，为每个有条件的scan节点添加Filter节点
 */
std::shared_ptr<Plan> Planner::add_filter_to_scan_nodes(std::shared_ptr<Plan> plan) {
    if (!plan) return plan;
    if (auto scan_plan = std::dynamic_pointer_cast<ScanPlan>(plan)) {
        // 如果ScanPlan有条件，就在上面添加FilterPlan节点
        if (!scan_plan->fed_conds_.empty()) {
            auto filter_plan = std::make_shared<FilterPlan>(T_Filter, scan_plan, scan_plan->fed_conds_);
            return filter_plan;  // 返回新的FilterPlan，替换原来的ScanPlan
        }
        return scan_plan;
    }
    else if (auto join_plan = std::dynamic_pointer_cast<JoinPlan>(plan)) {
        // 递归处理左右子树，
        join_plan->left_ = add_filter_to_scan_nodes(join_plan->left_);
        join_plan->right_ = add_filter_to_scan_nodes(join_plan->right_);
        return join_plan;
    }
    // 处理SortPlan节点
    else if (auto sort_plan = std::dynamic_pointer_cast<SortPlan>(plan)) {
        sort_plan->subplan_ = add_filter_to_scan_nodes(sort_plan->subplan_);
        return sort_plan;
    }
    // 处理ProjectionPlan节点
    else if (auto proj_plan = std::dynamic_pointer_cast<ProjectionPlan>(plan)) {
        proj_plan->subplan_ = add_filter_to_scan_nodes(proj_plan->subplan_);
        return proj_plan;
    }
    // 处理DMLPlan节点
    else if (auto dml_plan = std::dynamic_pointer_cast<DMLPlan>(plan)) {
        if (dml_plan->subplan_) {
            dml_plan->subplan_ = add_filter_to_scan_nodes(dml_plan->subplan_);
        }
        return dml_plan;
    }
    // 添加ExplainPlan 节点
    else if(auto exp_plan = std::dynamic_pointer_cast<ExplainPlan>(plan)){
        if(exp_plan->subplan_){
            exp_plan->subplan_ = add_filter_to_scan_nodes(exp_plan->subplan_);
        }
        return exp_plan;
    }
    // 添加DDLPLAN 节点
    else if(auto ddl_plan = std::dynamic_pointer_cast<DDLPlan>(plan)){
        return exp_plan;
    }
    // 添加SETKnob 节点
    else if(auto setKnob_plan = std::dynamic_pointer_cast<SetKnobPlan>(plan)){
        return setKnob_plan;
    }
    // 添加OtherPlan 节点
    else if(auto oth_plan = std::dynamic_pointer_cast<ExplainPlan>(plan)){
        if(oth_plan->subplan_){
            oth_plan->subplan_ = add_filter_to_scan_nodes(oth_plan->subplan_);
        }
        return oth_plan;
    }
    
    // 处理其他Plan节点类型...
    return plan;
}

/**
 * 投影下推核心函数
 */
std::shared_ptr<Plan> Planner::apply_projection_pushdown(std::shared_ptr<Plan> plan, 
                                                        const std::set<std::string>& required_columns) {
    if (!plan) return plan;
    
    if (auto join_plan = std::dynamic_pointer_cast<JoinPlan>(plan)) {
        // 对于JOIN节点，需要分析哪些列被左右子树需要
        std::set<std::string> left_required, right_required;
        
        // 1. 添加JOIN条件中涉及的列
        for (const auto& cond : join_plan->conds_) {
            // 处理左值列
            std::string left_col;
            if (cond.lhs_col.tab_name.empty()) {
                // 如果没有表名，需要推断表名
                std::string inferred_table = infer_table_for_column(cond.lhs_col.col_name, join_plan);
                if (!inferred_table.empty()) {
                    left_col = inferred_table + "." + cond.lhs_col.col_name;
                } else {
                    // 如果无法推断，可能是聚合函数或其他特殊情况
                    left_col = cond.lhs_col.col_name;
                }
            } else {
                left_col = cond.lhs_col.tab_name + "." + cond.lhs_col.col_name;
            }
            
            // 判断左值属于哪个子树
            if (column_belongs_to_subtree(left_col, join_plan->left_)) {
                left_required.insert(left_col);
            } else if (column_belongs_to_subtree(left_col, join_plan->right_)) {
                right_required.insert(left_col);
            } else {
                // 如果都不属于，可能是跨表连接条件，两边都需要
                left_required.insert(left_col);
                right_required.insert(left_col);
            }
            
            // 处理右值列
            if (!cond.is_rhs_val) {
                std::string right_col;
                if (cond.rhs_col.tab_name.empty()) {
                    // 如果没有表名，需要推断表名
                    std::string inferred_table = infer_table_for_column(cond.rhs_col.col_name, join_plan);
                    if (!inferred_table.empty()) {
                        right_col = inferred_table + "." + cond.rhs_col.col_name;
                    } else {
                        right_col = cond.rhs_col.col_name;
                    }
                } else {
                    right_col = cond.rhs_col.tab_name + "." + cond.rhs_col.col_name;
                }
                
                // 判断右值属于哪个子树
                if (column_belongs_to_subtree(right_col, join_plan->left_)) {
                    left_required.insert(right_col);
                } else if (column_belongs_to_subtree(right_col, join_plan->right_)) {
                    right_required.insert(right_col);
                } else {
                    // 如果都不属于，可能是跨表连接条件，两边都需要
                    left_required.insert(right_col);
                    right_required.insert(right_col);
                }
            }
        }
        
        // 2. 添加上层需要的列
        for (const auto& col : required_columns) {
            // 根据表名判断列属于左子树还是右子树
            bool found_in_left = false;
            bool found_in_right = false;
            
            // 检查左子树的表
            if (auto left_scan = std::dynamic_pointer_cast<ScanPlan>(join_plan->left_)) {
                if (col.find(left_scan->tab_name_ + ".") == 0) {
                    left_required.insert(col);
                    found_in_left = true;
                }
            } else if (auto left_join = std::dynamic_pointer_cast<JoinPlan>(join_plan->left_)) {
                // 递归检查左子树包含的表
                auto left_tables = collect_table_names_from_plan(join_plan->left_);
                for (const auto& table : left_tables) {
                    if (col.find(table + ".") == 0) {
                        left_required.insert(col);
                        found_in_left = true;
                        break;
                    }
                }
            }
            
            // 检查右子树的表
            if (!found_in_left) {
                if (auto right_scan = std::dynamic_pointer_cast<ScanPlan>(join_plan->right_)) {
                    if (col.find(right_scan->tab_name_ + ".") == 0) {
                        right_required.insert(col);
                        found_in_right = true;
                    }
                } else if (auto right_join = std::dynamic_pointer_cast<JoinPlan>(join_plan->right_)) {
                    auto right_tables = collect_table_names_from_plan(join_plan->right_);
                    for (const auto& table : right_tables) {
                        if (col.find(table + ".") == 0) {
                            right_required.insert(col);
                            found_in_right = true;
                            break;
                        }
                    }
                }
            }
        }
        
        // 3. 递归对左右子树应用投影下推
        join_plan->left_ = apply_projection_pushdown(join_plan->left_, left_required);
        join_plan->right_ = apply_projection_pushdown(join_plan->right_, right_required);
        
        return plan;
        
    } 
    else if (auto scan_plan = std::dynamic_pointer_cast<ScanPlan>(plan)) {
        // 对于扫描节点，创建投影节点
        std::vector<TabCol> projected_cols;
        std::vector<std::string> projected_aliases;
        
        // 3. 合并所有需要的列
        std::set<std::string> all_needed_columns = required_columns;
        bool is_count_all = false;
        for (auto it:all_needed_columns) {
            if(it.find("*")!=std::string::npos){
                is_count_all = true;
            }
        }
        
        // 3. 根据需要的列创建投影列表
        for (const auto& col_meta : scan_plan->cols_) {
            std::string full_col_name = scan_plan->tab_name_ + "." + col_meta.name;
            
            if (all_needed_columns.count(full_col_name) > 0||is_count_all) {
                TabCol tab_col;
                tab_col.tab_name = scan_plan->tab_name_;
                tab_col.col_name = col_meta.name;
                tab_col.aggr = ast::NO_AGGR;
                
                projected_cols.push_back(tab_col);
                projected_aliases.push_back(col_meta.name);
            }
        }
        
        // 4. 如果投影列数少于原始列数，创建投影节点
        if (projected_cols.size() < scan_plan->cols_.size()) {
            std::vector<std::string> table_names = {scan_plan->tab_name_};
            std::vector<std::string> aliases = {scan_plan->alias_};
            
            auto projection_plan = std::make_shared<ProjectionPlan>(
                T_Projection, plan, projected_cols, projected_aliases, 
                table_names, aliases, INT_MAX,false
            );
            //HP：个人感觉如果实现聚合函数下推，直接在这里if分支生成ProjectionPlan或者AggrPlan就可以了
            return projection_plan;
        }
        
        return plan;
        
    } else if (auto filter_plan = std::dynamic_pointer_cast<FilterPlan>(plan)) {
        // 对于过滤节点，添加过滤条件中的列到需求列表
        auto filter_columns = get_columns_from_conditions(filter_plan->conds_);
        std::set<std::string> extended_required = required_columns;
        extended_required.insert(filter_columns.begin(), filter_columns.end());
        
        filter_plan->subplan_ = apply_projection_pushdown(filter_plan->subplan_, extended_required);
        return plan;
        
    } else if (auto proj_plan = std::dynamic_pointer_cast<ProjectionPlan>(plan)) {
        // 对于投影节点，向下传递当前投影所需的列
        auto proj_columns = get_columns_from_tabcols(proj_plan->sel_cols_);
        
        // 添加having条件中的列
        if (!proj_plan->having_conds_.empty()) {
            auto having_columns = get_columns_from_conditions(proj_plan->having_conds_);
            proj_columns.insert(having_columns.begin(), having_columns.end());
        }
        
        // 添加group by列
        if (!proj_plan->group_cols_.empty()) {
            auto group_columns = get_columns_from_tabcols(proj_plan->group_cols_);
            proj_columns.insert(group_columns.begin(), group_columns.end());
        }
        
        proj_plan->subplan_ = apply_projection_pushdown(proj_plan->subplan_, proj_columns);
        return plan;
    } 
    //当实现聚合函数下推之后
    else if (auto sort_plan = std::dynamic_pointer_cast<SortPlan>(plan)) {
        // 对于排序节点，向下传递排序列
        auto sort_columns = get_columns_from_tabcols(sort_plan->sort_cols_);
        sort_columns.insert(required_columns.begin(), required_columns.end());

        // 下面安排一个投影节点
        sort_plan->subplan_ = apply_projection_pushdown(sort_plan->subplan_, sort_columns);
        return plan;
    }
    
    return plan;
}


/**
 * 推断列属于哪个表
 */
std::string Planner::infer_table_for_column(const std::string& col_name, std::shared_ptr<JoinPlan> join_plan) {
    // 收集所有可能的表
    std::set<std::string> all_tables = collect_table_names_from_plan(join_plan);
    
    std::string candidate_table;
    int match_count = 0;
    
    // 检查每个表是否包含该列
    for (const auto& table : all_tables) {
        TabMeta& tab = sm_manager_->db_.get_table(table);
        if (tab.is_col(col_name)) {
            candidate_table = table;
            match_count++;
        }
    }
    
    if (match_count == 1) {
        return candidate_table;
    } else if (match_count > 1) {
        // 多个表都有该列，这是歧义情况，应该在分析阶段就被发现
        // 这里可以抛出异常或者返回空字符串
        throw AmbiguousColumnError(col_name);
    }
    
    return ""; // 没有找到匹配的表
}

/**
 * 判断列是否属于指定的子树
 */
bool Planner::column_belongs_to_subtree(const std::string& full_col_name, std::shared_ptr<Plan> subtree) {
    // 提取表名
    size_t dot_pos = full_col_name.find('.');
    if (dot_pos == std::string::npos) {
        return false; // 没有表名，无法判断
    }
    
    std::string table_name = full_col_name.substr(0, dot_pos);
    
    // 收集子树中的所有表名
    std::set<std::string> subtree_tables = collect_table_names_from_plan(subtree);
    
    return subtree_tables.count(table_name) > 0;
}

/**
 * 从条件列表中收集涉及的列
 */
std::set<std::string> Planner::get_columns_from_conditions(const std::vector<Condition>& conds) {
    std::set<std::string> columns;
    
    for (const auto& cond : conds) {
        std::string left_col = cond.lhs_col.tab_name + "." + cond.lhs_col.col_name;
        columns.insert(left_col);
        
        if (!cond.is_rhs_val) {
            std::string right_col = cond.rhs_col.tab_name + "." + cond.rhs_col.col_name;
            columns.insert(right_col);
        }
    }
    
    return columns;
}

/**
 * 从TabCol列表中收集涉及的列
 */
std::set<std::string> Planner::get_columns_from_tabcols(const std::vector<TabCol>& cols) {
    std::set<std::string> columns;
    
    for (const auto& col : cols) {
        std::string full_col_name = col.tab_name + "." + col.col_name;
        columns.insert(full_col_name);
    }
    
    return columns;
}

/**
 * 收集计划树中涉及的所有表名
 */
std::set<std::string> Planner::collect_table_names_from_plan(std::shared_ptr<Plan> plan) {
    std::set<std::string> table_names;
    
    if (auto scan_plan = std::dynamic_pointer_cast<ScanPlan>(plan)) {
        table_names.insert(scan_plan->tab_name_);
    } else if (auto join_plan = std::dynamic_pointer_cast<JoinPlan>(plan)) {
        auto left_tables = collect_table_names_from_plan(join_plan->left_);
        auto right_tables = collect_table_names_from_plan(join_plan->right_);
        table_names.insert(left_tables.begin(), left_tables.end());
        table_names.insert(right_tables.begin(), right_tables.end());
    } else if (auto proj_plan = std::dynamic_pointer_cast<ProjectionPlan>(plan)) {
        auto subtree_tables = collect_table_names_from_plan(proj_plan->subplan_);
        table_names.insert(subtree_tables.begin(), subtree_tables.end());
    } else if (auto filter_plan = std::dynamic_pointer_cast<FilterPlan>(plan)) {
        auto subtree_tables = collect_table_names_from_plan(filter_plan->subplan_);
        table_names.insert(subtree_tables.begin(), subtree_tables.end());
    } else if (auto sort_plan = std::dynamic_pointer_cast<SortPlan>(plan)) {
        auto subtree_tables = collect_table_names_from_plan(sort_plan->subplan_);
        table_names.insert(subtree_tables.begin(), subtree_tables.end());
    }
    
    return table_names;
}

/**
 * HQZ: 添加获得表的行数的方法
 */
size_t Planner::get_table_cardinality(const std::string& table_name){
    return sm_manager_->get_table_cardinality(table_name);
}
/**
 * HQZ: 估算连接查询的选择性（优化版本）
 */
double Planner::estimate_condition_selectivity(const std::vector<Condition>& conditions, const std::string& table_name) {
    if (conditions.empty()) {
        return 1.0;  // 无条件，选择性为1
    }
    
    double selectivity = 1.0;
    double min_eq_selectivity = 1.0;  // 跟踪等值条件的最小选择性
    bool has_eq_condition = false;
    
    // 获取表的基数，用于更准确的选择性估算
    size_t table_cardinality = get_table_cardinality(table_name);
    
    for (const auto& cond : conditions) {
        if (cond.lhs_col.tab_name == table_name && cond.is_rhs_val) {
            double cond_selectivity;
            
            switch (cond.op) {
                case OP_EQ: {
                    has_eq_condition = true;
                    // 基于表大小的更合理的NDV估算
                    if (table_cardinality > 0) {
                        if (table_cardinality < 100) {
                            // 小表：假设50%的列有唯一值
                            cond_selectivity = 2.0 / table_cardinality;
                        } else if (table_cardinality < 1000) {
                            // 中小表：假设30%的列有唯一值  
                            cond_selectivity = 1.0 / (table_cardinality * 0.3);
                        } else if (table_cardinality < 100000) {
                            // 中等表：假设20%的列有唯一值
                            cond_selectivity = 1.0 / (table_cardinality * 0.2);
                        } else {
                            // 大表：假设10%的列有唯一值
                            cond_selectivity = 1.0 / (table_cardinality * 0.1);
                        }
                        // 确保选择性在合理范围内
                        cond_selectivity = std::max(0.0001, std::min(0.5, cond_selectivity));
                    } else {
                        cond_selectivity = 0.1;  // 默认选择性
                    }
                    min_eq_selectivity = std::min(min_eq_selectivity, cond_selectivity);
                    break;
                }
                case OP_NE: {
                    // 不等条件：1 - 等值选择性，但通常更接近1
                    double eq_selectivity;
                    if (table_cardinality > 0) {
                        if (table_cardinality < 100) {
                            eq_selectivity = 2.0 / table_cardinality;
                        } else if (table_cardinality < 1000) {
                            eq_selectivity = 1.0 / (table_cardinality * 0.3);
                        } else if (table_cardinality < 100000) {
                            eq_selectivity = 1.0 / (table_cardinality * 0.2);
                        } else {
                            eq_selectivity = 1.0 / (table_cardinality * 0.1);
                        }
                        eq_selectivity = std::max(0.0001, std::min(0.5, eq_selectivity));
                    } else {
                        eq_selectivity = 0.1;
                    }
                    cond_selectivity = 1.0 - eq_selectivity;
                    selectivity *= cond_selectivity;
                    break;
                }
                case OP_LT:
                case OP_LE:
                case OP_GT:
                case OP_GE:
                    // 范围查询：根据数据库统计，通常在15-40%之间，默认25%
                    cond_selectivity = 0.25;
                    selectivity *= cond_selectivity;
                    break;
                default:
                    cond_selectivity = 0.1;  // 其他操作符默认10%
                    selectivity *= cond_selectivity;
                    break;
            }
        }
    }
    
    // 对于等值条件，使用最小选择性而不是连乘
    if (has_eq_condition) {
        selectivity *= min_eq_selectivity;
    }
    
    // 更合理的选择性约束：[0.0001, 1.0]
    return std::max(0.0001, std::min(1.0, selectivity));
}

/**
 * HQZ: 实现计算两个表连接的代价（优化版本）
 */
size_t Planner::estimate_join_cardinality(size_t left_card, size_t right_card, 
                                         const std::vector<Condition>& join_conds) {
    if (join_conds.empty()) {
        // 笛卡尔积，但需要更严格的限制
        if (left_card > 1000 && right_card > 1000) {
            // 对于大表的笛卡尔积，限制更严格
            return std::min(left_card * right_card, static_cast<size_t>(10000000));
        } else if (left_card > 100 && right_card > 100) {
            return std::min(left_card * right_card, static_cast<size_t>(1000000));
        }
        return left_card * right_card;
    }
    
    // 计算连接选择性
    double join_selectivity = 1.0;
    double min_eq_selectivity = 1.0;
    bool has_eq_join = false;
    
    for (const auto& cond : join_conds) {
        if (!cond.is_rhs_val) {
            if (cond.op == OP_EQ) {
                has_eq_join = true;
                // 等值连接选择性：基于更精确的NDV估算
                // size_t smaller_card = std::min(left_card, right_card);
                size_t larger_card = std::max(left_card, right_card);
                
                if (larger_card > 0) {
                    // 更精确的NDV估算，基于实际数据库系统的经验
                    size_t estimated_ndv;
                    if (larger_card < 100) {
                        // 小表：NDV通常是表大小的60-80%
                        estimated_ndv = larger_card * 0.7;
                    } else if (larger_card < 10000) {
                        // 中等表：NDV通常是表大小的40-60%
                        estimated_ndv = larger_card * 0.5;
                    } else if (larger_card < 1000000) {
                        // 大表：NDV通常是表大小的20-40%
                        estimated_ndv = larger_card * 0.3;
                    } else {
                        // 超大表：NDV通常是表大小的10-20%
                        estimated_ndv = larger_card * 0.15;
                    }
                    
                    estimated_ndv = std::max(estimated_ndv, static_cast<size_t>(1));
                    
                    // 等值连接选择性 = 1 / max(左表NDV, 右表NDV)
                    // 但不能小于 1/larger_table_size
                    double eq_selectivity = 1.0 / static_cast<double>(estimated_ndv);
                    eq_selectivity = std::max(eq_selectivity, 1.0 / larger_card);
                    eq_selectivity = std::max(eq_selectivity, 0.00001); // 最小选择性
                    
                    min_eq_selectivity = std::min(min_eq_selectivity, eq_selectivity);
                } else {
                    min_eq_selectivity = std::min(min_eq_selectivity, 0.1);
                }
            } else {
                // 非等值连接选择性调整
                switch (cond.op) {
                    case OP_LT:
                    case OP_LE:
                    case OP_GT:
                    case OP_GE:
                        // 范围连接：根据实际数据库统计，通常在20-35%
                        join_selectivity *= 0.3;
                        break;
                    case OP_NE:
                        // 不等连接：通常过滤掉很少的行
                        join_selectivity *= 0.95;
                        break;
                    default:
                        // 其他操作符
                        join_selectivity *= 0.1;
                        break;
                }
            }
        }
    }
    
    // 应用等值连接的最小选择性
    if (has_eq_join) {
        join_selectivity *= min_eq_selectivity;
    }
    
    // 多个连接条件的组合效应：不是简单相乘
    if (join_conds.size() > 1) {
        // 多个条件通常有依赖性，选择性不会线性下降
        double correlation_factor = 1.0 + 0.1 * (join_conds.size() - 1);
        join_selectivity *= correlation_factor;
    }
    
    // 更严格的选择性约束：[0.00001, 1.0]
    join_selectivity = std::max(0.00001, std::min(1.0, join_selectivity));
    
    size_t estimated_card = static_cast<size_t>(left_card * right_card * join_selectivity);
    
    // 确保结果基数的合理性
    size_t max_possible = std::max(left_card, right_card);
    // size_t min_possible = std::min(left_card, right_card);
    
    // 对于等值连接，结果不应该超过较小表的大小（在大多数情况下）
    if (has_eq_join && estimated_card > max_possible) {
        estimated_card = max_possible;
    }
    
    // 确保至少返回1行
    return std::max(estimated_card, static_cast<size_t>(1));
}
/**
 * HQZ:查询两个表的连接条件
 */

std::vector<Condition> Planner::find_join_conditions(
    const std::vector<Condition>& all_join_conds,
    const std::string& left_table,
    const std::string& right_table) {
    
    std::vector<Condition> result;
    
    for (const auto& cond : all_join_conds) {
        // 跳过单表过滤条件
        if (cond.is_rhs_val) continue;
        
        bool left_matches_left = (cond.lhs_col.tab_name == left_table);
        bool right_matches_right = (cond.rhs_col.tab_name == right_table);
        bool left_matches_right = (cond.lhs_col.tab_name == right_table);
        bool right_matches_left = (cond.rhs_col.tab_name == left_table);
        
        // 检查正向匹配：left_table.col = right_table.col
        if (left_matches_left && right_matches_right) {
            result.push_back(cond);
        }
        // 检查反向匹配：right_table.col = left_table.col
        else if (left_matches_right && right_matches_left) {
            result.push_back(cond);
        }
    }
    return result;
}

/**
 * HQZ: 基于代价估计的连接顺序优化核心实现
 */
std::shared_ptr<Plan> Planner::build_optimized_join_plan(std::shared_ptr<Query> query,
                                                        std::vector<std::shared_ptr<Plan>>& table_plans) {
    // 第一步：收集表的统计信息
    struct TableInfo {
        std::shared_ptr<Plan> plan;
        std::string table_name;
        size_t original_cardinality;
        size_t filtered_cardinality;
        std::vector<Condition> filter_conditions;
        bool used;
        int index;
        double filter_cost; // 过滤代价
    };
    
    std::vector<TableInfo> tables;
    
    // 初始化表信息
    for (size_t i = 0; i < table_plans.size(); i++) {
        TableInfo info;
        info.plan = table_plans[i];
        info.table_name = query->tables[i];
        info.original_cardinality = get_table_cardinality(query->tables[i]);
        info.index = i;
        info.used = false;
        
        // 收集该表的过滤条件
        for (const auto& cond : query->join_conds) {
            if (cond.lhs_col.tab_name == query->tables[i] && cond.is_rhs_val) {
                info.filter_conditions.push_back(cond);
            }
        }
        
        // 估算过滤后的基数和过滤代价
        double selectivity = estimate_condition_selectivity(info.filter_conditions, info.table_name);
        info.filtered_cardinality = static_cast<size_t>(info.original_cardinality * selectivity);
        info.filtered_cardinality = std::max(info.filtered_cardinality, static_cast<size_t>(1));
        info.filter_cost = info.original_cardinality * (1.0 - selectivity); // 过滤代价
        
        tables.push_back(info);
    }
    
    // 第二步：贪心选择初始的两个表（选择连接代价最小的组合）
    int best_left = -1, best_right = -1;
    size_t best_join_cost = SIZE_MAX;
    
    for (size_t i = 0; i < tables.size(); i++) {
        for (size_t j = i + 1; j < tables.size(); j++) {
            // 查找这两个表之间的连接条件
            std::vector<Condition> join_conds = find_join_conditions(
                query->join_conds, tables[i].table_name, tables[j].table_name);
            
            // 计算连接代价：较小表 * 较大表的连接基数
            size_t left_card = tables[i].filtered_cardinality;
            size_t right_card = tables[j].filtered_cardinality;
            size_t join_result_card = estimate_join_cardinality(left_card, right_card, join_conds);
            
            // 连接代价 = 左表基数 + 右表基数 + 连接输出基数
            size_t join_cost = left_card + right_card + join_result_card;
            
            // 如果没有连接条件，代价会很高（笛卡尔积）
            if (join_conds.empty()) {
                join_cost *= 10; // 惩罚因子
            }
            
            if (join_cost < best_join_cost) {
                best_join_cost = join_cost;
                best_left = i;
                best_right = j;
            }
        }
    }
    
    // 如果没有找到任何连接条件，选择最小的两个表
    if (best_left == -1) {
        std::sort(tables.begin(), tables.end(), 
                  [](const TableInfo& a, const TableInfo& b) {
                      return a.filtered_cardinality < b.filtered_cardinality;
                  });
        best_left = 0;
        best_right = 1;
    }
    
    // 构建初始连接
    std::vector<Condition> initial_join_conds = find_join_conditions(
        query->join_conds, tables[best_left].table_name, tables[best_right].table_name);
    
    std::shared_ptr<Plan> result_plan = std::make_shared<JoinPlan>(
        T_NestLoop, tables[best_left].plan, tables[best_right].plan, initial_join_conds,
        query->tables, query->alias
    );
    
    size_t result_cardinality = estimate_join_cardinality(
        tables[best_left].filtered_cardinality, 
        tables[best_right].filtered_cardinality, 
        initial_join_conds);
    
    tables[best_left].used = true;
    tables[best_right].used = true;
    std::set<int> joined_table_indices;
    joined_table_indices.insert(tables[best_left].index);
    joined_table_indices.insert(tables[best_right].index);
    
    // 第三步：贪心选择剩余表（采用左深树结构）
    while (joined_table_indices.size() < tables.size()) {
        int best_table_idx = -1;
        size_t best_total_cost = SIZE_MAX;
        std::vector<Condition> best_join_conds;
        
        // 寻找代价最小的下一个表
        for (size_t i = 0; i < tables.size(); i++) {
            if (tables[i].used) continue;
            
            // 查找与已连接表集合的连接条件
            std::vector<Condition> candidate_join_conds;
            for (int joined_idx : joined_table_indices) {
                std::vector<Condition> conds = find_join_conditions(
                    query->join_conds, query->tables[joined_idx], tables[i].table_name);
                candidate_join_conds.insert(candidate_join_conds.end(), 
                                           conds.begin(), conds.end());
            }
            
            // 估算连接后的基数和总代价
            size_t estimated_result_card = estimate_join_cardinality(
                result_cardinality, tables[i].filtered_cardinality, candidate_join_conds);
            
            // 总代价 = 当前中间结果基数 + 新表基数 + 连接输出基数
            size_t total_cost = result_cardinality + tables[i].filtered_cardinality + estimated_result_card;
            
            // 如果没有连接条件，增加惩罚
            if (candidate_join_conds.empty()) {
                total_cost *= 5; // 惩罚因子
            }
            
            if (total_cost < best_total_cost) {
                best_total_cost = total_cost;
                best_table_idx = i;
                best_join_conds = candidate_join_conds;
            }
        }
        
        if (best_table_idx == -1) {
            // 没有找到有连接条件的表，选择最小的剩余表
            for (size_t i = 0; i < tables.size(); i++) {
                if (!tables[i].used) {
                    best_table_idx = i;
                    break;
                }
            }
        }
        
        if (best_table_idx == -1) break; // 所有表都已连接
        
        // 构建新的连接计划（左深树结构）
        result_plan = std::make_shared<JoinPlan>(
            T_NestLoop, result_plan, tables[best_table_idx].plan, best_join_conds,
            query->tables, query->alias
        );
        
        result_cardinality = estimate_join_cardinality(
            result_cardinality, tables[best_table_idx].filtered_cardinality, best_join_conds);
        
        tables[best_table_idx].used = true;
        joined_table_indices.insert(tables[best_table_idx].index);
    }
    
    return result_plan;
}

// 同analyze的实现，详情看那里，这里删减了注释
TabCol Planner::check_column(const std::vector<ColMeta> &all_cols, TabCol &target, const std::vector<std::string> &tab_names, const std::vector<std::string> &alias)
{
    if (!target.tab_name.empty())
    {
        for (int i = 0; i < alias.size(); i++)
        {
            if (alias[i] == target.tab_name)
            {
                target.tab_name = tab_names[i];
                break;
            }
        }
    }
    if (target.tab_name.empty())
    {
        std::string tab_name;
        for (auto &col : all_cols)
        {

            if (col.name == target.col_name)
            {
                if (!tab_name.empty())
                {
                    throw AmbiguousColumnError(target.col_name);
                }
                tab_name = col.tab_name;
            }
        }

        if (tab_name.empty())
        {
            throw ColumnNotFoundError(target.col_name);
        }
        target.tab_name = tab_name;
    }
    else
    {
        for (auto &col : all_cols)
        {
            if (col.tab_name == target.tab_name && col.name == target.col_name)
            {
                return target;
            }
        }
        throw ColumnNotFoundError(target.col_name);
    }
    return target;
}