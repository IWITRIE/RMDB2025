/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "analyze.h"

/**
 * @description: 分析器，进行语义分析和查询重写，需要检查不符合语义规定的部分
 * @param {shared_ptr<ast::TreeNode>} parse parser生成的结果集
 * @return {shared_ptr<Query>} Query
 */
std::shared_ptr<Query> Analyze::do_analyze(std::shared_ptr<ast::TreeNode> parse)
{
    std::shared_ptr<Query> query = std::make_shared<Query>();
    if (auto x = std::dynamic_pointer_cast<ast::SelectStmt>(parse))
    {
        // limit
        if (x->has_limit)
        {
            if (x->limit < 0)
            {
                throw InternalError("LIMIT must be a non-negative integer");
            }
            query->limit = x->limit;
        }
        else
        {
            query->limit = INT_MAX; // 没有设置LIMIT，默认为最大值
        }

        if (x->group != nullptr && x->group->cols.empty() && !x->group->conds.empty())
        {
            throw AmbiguousColumnError("WHERE clause must be used with GROUP BY clause when aggregate functions are present");
        }

        // 处理表名
        query->tables = std::move(x->tabs);
        query->alias = std::move(x->alias);
        /**
         * HQZ: 添加实现JOINTREE
         */
        query->jointree = std::move(x->jointree);

        /** TODO: 检查表是否存在 */
        for (auto &tab_name : query->tables)
        {
            if (!sm_manager_->db_.is_table(tab_name))
            {
                throw TableNotFoundError(tab_name);
            }
        }

        // 处理target list，再target list中添加上表名，例如 a.id
        bool has_aggr = false;
        bool has_non_aggr = false;
        for (auto &sv_sel_col : x->cols)
        {
            if (x->group != nullptr && x->group->cols.empty())
            {
                throw AmbiguousColumnError("must have group by clause when using aggregate function");
            }
            if (sv_sel_col->aggr_type != ast::NO_AGGR)
            {
                has_aggr = true;
            }
            else
            {
                has_non_aggr = true;
            }
            if (has_aggr && has_non_aggr && x->group == nullptr) // 不能部分聚合但是部分不聚合
            {
                throw AmbiguousColumnError("SELECT list contains both an aggregated and a non-aggregated column without GROUP BY clause");
            }
            TabCol sel_col(sv_sel_col->tab_name, sv_sel_col->col_name, sv_sel_col->aggr_type);
            query->cols.push_back(sel_col);
            query->col_aliases.push_back(sv_sel_col->alias); // 添加投影列的别名
        }

        // 遍历所有聚合列，如果col_name是别名，则恢复为原始列名
        for (size_t i = 0; i < query->cols.size(); ++i)
        {
            auto &col = query->cols[i];
            // 只处理聚合函数
            if (col.aggr != ast::NO_AGGR)
            {
                // 检查是否为别名
                for (size_t j = 0; j < query->col_aliases.size(); ++j)
                {
                    if (!query->col_aliases[j].empty() && col.col_name == query->col_aliases[j])
                    {
                        col.col_name = x->cols[j]->col_name; // 恢复为原始列名
                        col.tab_name = x->cols[j]->tab_name; // 恢复为原始表名（如有）
                        break;
                    }
                }
            }
        }

        query->has_aggr = has_aggr;

        /**
         * HQZ: 在这里添加对SEMI JOIN 的处理
         * 这里的逻辑是遍历JOIN TREE 如果JOINTREE中的JOINTREE 类型是SEMI JOIN的话，将SEMI JOIN的右侧依赖的表全部删除
         */
        // bool has_semi_join = false;
        std::vector<std::string> effective_tables = query->tables;
        for (const auto &join_expr : query->jointree)
        {
            if (join_expr->type == SEMI_JOIN||join_expr->type == ANTI_JOIN)
            {
                // has_semi_join = true;
                // 这里右侧如果是表（带别名的话）直接去除右侧表的名称
                if (auto right_table = std::dynamic_pointer_cast<ast::TableRef>(join_expr->right))
                {
                    std::string right_table_name = right_table->tab_name;
                    auto it = std::find(effective_tables.begin(), effective_tables.end(), right_table_name);
                    if (it != effective_tables.end())
                        effective_tables.erase(it);
                }
                else if (auto right_table = std::dynamic_pointer_cast<ast::JoinExpr>(join_expr->right))
                {
                    // 这里如果是其他的JOIN 节点保留这个接口可以后来拓展
                }
            }
        }

        std::vector<ColMeta> all_cols;

        // get_all_cols(query->tables, all_cols);
        //  对这个地方进行修改，将原本的所有表改为有效表的处理
        //  get_all_cols(query->tables, all_cols);
        get_all_cols(effective_tables, all_cols);
        if (query->cols.empty())
        { // 空的时候就是select *
            // select all columns
            query->is_select_all = true;
            for (auto &col : all_cols)
            {
                TabCol sel_col(col.tab_name, col.name);
                query->cols.push_back(sel_col);
                query->col_aliases.push_back(col.name); // 列名作为别名
            }
        }
        else
        {
            // infer table name from column name
            for (auto &sel_col : query->cols)
            {
                sel_col = check_column(all_cols, sel_col, query->tables, query->alias); // 列元数据校验
            }
        }

        // group by 子句处理
        if (x->group != nullptr)
        {
            for (auto &sv_group_col : x->group->cols)
            {
                TabCol group_col(sv_group_col->tab_name, sv_group_col->col_name, sv_group_col->aggr_type);
                // 处理别名情况
                for (int i = 0; i < query->cols.size(); i++)
                {
                    std::string col_alias = query->col_aliases[i];
                    if (col_alias == sv_group_col->col_name)
                    {
                        group_col.col_name = query->cols[i].col_name;
                    }
                }
                query->group_cols.push_back(group_col);
            }

            // having 和 where 一样的处理
            // 检查having的条件
            // 只有当有group的时候才有having
            get_clause(x->group->conds, query->having_conds);
            // 可能存在投影列为别名，这里把别名对应回去
            for (auto &cond : query->having_conds)
            {
                for (int j = 0; j < query->col_aliases.size(); j++)
                {
                    if (cond.lhs_col.col_name == query->col_aliases[j])
                    {
                        cond.lhs_col.col_name = query->cols[j].col_name; // 把别名对应回去
                        cond.lhs_col.tab_name = query->cols[j].tab_name; // 把别名对应回去
                        cond.lhs_col.aggr = query->cols[j].aggr;         // 把别名对应回去
                        break;
                    }
                }
            }
            check_having_clause(query->tables, query->alias, query->having_conds);

            // 这里需要把having的条件配对后面的recode格式，和投影的格式相同
            //  检查合法性、给 group by 子句中的列补全表名
            for (auto &group_col : query->group_cols)
            {
                group_col = check_column(all_cols, group_col, query->tables, query->alias);
            }

            // SELECT 列表中不能出现没有在 GROUP BY 子句中的非聚集列
            for (auto &sel_col : query->cols)
            {
                if (sel_col.aggr == ast::NO_AGGR)
                {
                    bool found = false;
                    for (auto &group_col : query->group_cols)
                    {
                        if (sel_col.col_name == group_col.col_name && sel_col.tab_name == group_col.tab_name)
                        {
                            found = true;
                            break;
                        }
                    }
                    if (!found)
                    {
                        throw AmbiguousColumnError("SELECT list contains non-aggregated column that is not in GROUP BY clause");
                    }
                }
                else
                {
                    // 如果是聚合函数，就不能用分组的属性
                    for (auto &group_col : query->group_cols)
                    {
                        if (sel_col.col_name == group_col.col_name && sel_col.tab_name == group_col.tab_name)
                        {
                            throw AmbiguousColumnError("SELECT list contains aggregated column that is in GROUP BY clause");
                        }
                    }
                }
            }
        }

        // 处理where条件,获取where条件，然后放进query->conds中

        get_clause(x->conds, query->conds);
        // 这里检查type是不是一样的，并且自动推断没有表名的列的表名
        // 这里直接把别名映射回表名了
        check_clause(query->tables, query->alias, query->conds);
        /**
         * HQZ: 添加对JOINTREE的解析
         */

        get_clause(x->join_conds, query->join_conds);
        check_clause(query->tables, query->alias, query->join_conds);

        if (!query->jointree.empty())
        {
            analyze_join_tree(query->jointree, query->tables, query->alias);
            validate_join_conditions(query->join_conds, query->tables, query->alias);
        }
    }
    else if (auto x = std::dynamic_pointer_cast<ast::UpdateStmt>(parse))
    {
        /** TODO: 这里要实现update语句*/
        for (auto &sv_set : x->set_clauses)
        {
            SetClause set_clause;
            set_clause.lhs = TabCol(x->tab_name, sv_set->col_name);
            set_clause.rhs = convert_sv_expr(sv_set->expr); // 转换表达式
            query->set_clauses.push_back(set_clause);
            // 检查set的列是否存在，顺便判断类型
            check_expr_col(x->tab_name, set_clause.rhs, {x->tab_name}, {x->alias});
        }
        get_clause(x->conds, query->conds);
        check_clause({x->tab_name}, {x->alias}, query->conds);
    }
    else if (auto x = std::dynamic_pointer_cast<ast::DeleteStmt>(parse))
    {
        // 处理where条件
        get_clause(x->conds, query->conds);
        check_clause({x->tab_name}, {x->alias}, query->conds);
    }
    else if (auto x = std::dynamic_pointer_cast<ast::InsertStmt>(parse))
    {
        // 处理insert 的values值
        for (auto &sv_val : x->vals)
        {
            query->values.push_back(convert_sv_value(sv_val));
        }
    }
    else if (auto x = std::dynamic_pointer_cast<ast::ExplainStmt>(parse))
    {
        /**
         * HQZ:在这里添加了对EXPLAIN 语句的解析，首先递归的分析其子语句
         * */
        auto sub_query = do_analyze(x->stmt);
        query->is_explain_ = true;
        query->explain_subquery_ = sub_query;
    }
    else
    {
        // do nothing
    }
    query->parse = std::move(parse);
    return query;
}

// 检查target是否在all_cols中存在
TabCol Analyze::check_column(const std::vector<ColMeta> &all_cols, TabCol &target, const std::vector<std::string> &tab_names, const std::vector<std::string> &alias)
{
    // 先映射回表名
    if (!target.tab_name.empty())
    { // 如果有名字，可能是别名
        for (int i = 0; i < alias.size(); i++)
        {
            if (alias[i] == target.tab_name)
            {
                target.tab_name = tab_names[i];
                break;
            }
        }
    }

    // 如果目标属性列在SQL中没有标所属表
    if (target.tab_name.empty())
    {
        // Table name not specified, infer table name from column name
        std::string tab_name;
        for (auto &col : all_cols)
        {
            // HQZ： 对这里进行修改，只跳过 count 同时为 *
            //  if (target.aggr == ast::AggregationType::AGGR_TYPE_COUNT)
            //  {             // HP:如果是count，直接跳过
            //      continue; // 跳过通配符列
            //  }
            //  if (target.col_name == "*")
            //  {             // 如果是count，直接跳过
            //      continue; // 跳过通配符列
            //  }
            //  if(target.aggr == ast::AggregationType::AGGR_TYPE_COUNT&&target.col_name == "*")
            //      continue;
            if (col.name == target.col_name)
            {
                if (!tab_name.empty())
                { // 如果不是空的，说明有两个表有相同的列名，报错
                    throw AmbiguousColumnError(target.col_name);
                }
                tab_name = col.tab_name;
                target.type = col.type;
            }
        }
        if (tab_name.empty() && target.aggr == ast::AggregationType::AGGR_TYPE_COUNT && target.col_name == "*")
        {                                    // ？？？这里不太对吧
            tab_name = all_cols[0].tab_name; // 如果是count(*)，则取第一个表的名字
            target.type = TYPE_INT;
        }

        if (tab_name.empty())
        { // 没找到对应列名
            throw ColumnNotFoundError(target.col_name);
        }
        target.tab_name = tab_name;
    }
    else if (target.col_name == "*")
    { // 如果是count(*)并且有表面，直接返回
        target.type = TYPE_INT;
        return target;
    }
    else
    {
        /** TODO: Make sure target column exists 保证这个列存在，已完成*/

        // TODO：HP：如果这里是别名怎么办？？？done在前面映射为表名的时候已经处理了
        for (auto &col : all_cols)
        {
            if (col.tab_name == target.tab_name && col.name == target.col_name)
            {
                target.type = col.type;
                return target;
            }
        }
        throw ColumnNotFoundError(target.col_name);
    }
    return target;
}

void Analyze::get_all_cols(const std::vector<std::string> &tab_names, std::vector<ColMeta> &all_cols)
{
    for (auto &sel_tab_name : tab_names)
    {
        // 这里db_不能写成get_db(), 注意要传指针
        const auto &sel_tab_cols = sm_manager_->db_.get_table(sel_tab_name).cols;
        all_cols.insert(all_cols.end(), sel_tab_cols.begin(), sel_tab_cols.end());
    }
}

// 这个函数用来把where里面的条件判断拆分成一个个的条件，赋值，然后放进conds里面
void Analyze::get_clause(const std::vector<std::shared_ptr<ast::BinaryExpr>> &sv_conds, std::vector<Condition> &conds)
{
    conds.clear();
    for (auto &expr : sv_conds)
    {
        Condition cond;
        cond.lhs_col = TabCol(expr->lhs->tab_name, expr->lhs->col_name, expr->lhs->aggr_type);
        cond.op = convert_sv_comp_op(expr->op);
        if (auto rhs_val = std::dynamic_pointer_cast<ast::Value>(expr->rhs))
        {
            cond.is_rhs_val = true;
            cond.rhs_val = convert_sv_value(rhs_val);
        }
        else if (auto rhs_col = std::dynamic_pointer_cast<ast::Col>(expr->rhs))
        {
            cond.is_rhs_val = false;
            cond.rhs_col = TabCol(rhs_col->tab_name, rhs_col->col_name, expr->lhs->aggr_type);
        }
        conds.push_back(cond);
    }
}

// 检查条件表达式两边的属性，并且自动推断表名
void Analyze::check_clause(const std::vector<std::string> &tab_names, const std::vector<std::string> &alias, std::vector<Condition> &conds)
{
    // auto all_cols = get_all_cols(tab_names);
    std::vector<ColMeta> all_cols;
    get_all_cols(tab_names, all_cols); // 获取所有表里面的属性列
    // Get raw values in where clause
    for (auto &cond : conds)
    {
        // 聚合函数不能为条件表达式
        if (cond.lhs_col.aggr != ast::NO_AGGR || (!cond.is_rhs_val && cond.rhs_col.aggr != ast::NO_AGGR))
        {
            throw InternalError("Aggregate function cannot be used in WHERE clause");
        }

        // Infer table name from column name
        // 检查属性列是否存在，如果没有表名，则在检查的时候自动推断表名
        cond.lhs_col = check_column(all_cols, cond.lhs_col, tab_names, alias);
        if (!cond.is_rhs_val)
        {
            cond.rhs_col = check_column(all_cols, cond.rhs_col, tab_names, alias);
        }

        // 检查两边的类型是否一致
        TabMeta &lhs_tab = sm_manager_->db_.get_table(cond.lhs_col.tab_name);
        auto lhs_col = lhs_tab.get_col(cond.lhs_col.col_name);
        ColType lhs_type = lhs_col->type;
        ColType rhs_type;
        if (cond.is_rhs_val)
        {
            cond.rhs_val.init_raw(lhs_col->len);
            if (lhs_type != cond.rhs_val.type)
            {
                cond.rhs_val.tocast(lhs_type); // 强制转换类型
                cond.rhs_val.init_raw(lhs_col->len);
            }
            rhs_type = cond.rhs_val.type;
        }
        else
        {
            TabMeta &rhs_tab = sm_manager_->db_.get_table(cond.rhs_col.tab_name);
            auto rhs_col = rhs_tab.get_col(cond.rhs_col.col_name);
            rhs_type = rhs_col->type;
        }

        if (lhs_type != rhs_type)
        {
            throw IncompatibleTypeError(coltype2str(lhs_type), coltype2str(rhs_type));
        }
    }
}
// 检查having条件表达式两边的属性，并且自动推断表名，这里可以为聚合函数
void Analyze::check_having_clause(const std::vector<std::string> &tab_names, const std::vector<std::string> &alias, std::vector<Condition> &conds)
{
    // auto all_cols = get_all_cols(tab_names);
    std::vector<ColMeta> all_cols;
    get_all_cols(tab_names, all_cols); // 获取所有表里面的属性列
    // Get raw values in where clause
    for (auto &cond : conds)
    {
        // Infer table name from column name
        // 检查属性列是否存在，如果没有表名，则在检查的时候自动推断表名
        cond.lhs_col = check_column(all_cols, cond.lhs_col, tab_names, alias);
        if (!cond.is_rhs_val)
        {
            cond.rhs_col = check_column(all_cols, cond.rhs_col, tab_names, alias);
        }

        // 检查两边的类型是否一致

        if (cond.lhs_col.col_name == "*")
        { // 如果是COUNT(*)
            ColType rhs_type;
            if (cond.is_rhs_val)
            {
                cond.rhs_val.init_raw(sizeof(int)); // COUNT(*) 返回的是int类型
                if (TYPE_INT != cond.rhs_val.type)
                {
                    cond.rhs_val.tocast(TYPE_INT); // 强制转换类型
                    cond.rhs_val.init_raw(sizeof(int));
                }
                rhs_type = cond.rhs_val.type;
            }
            else
            {
                TabMeta &rhs_tab = sm_manager_->db_.get_table(cond.rhs_col.tab_name);
                auto rhs_col = rhs_tab.get_col(cond.rhs_col.col_name);
                rhs_type = rhs_col->type;
            }
            if (TYPE_INT != rhs_type)
            {
                throw IncompatibleTypeError(coltype2str(TYPE_INT), coltype2str(rhs_type));
            }
            continue;
        }
        TabMeta &lhs_tab = sm_manager_->db_.get_table(cond.lhs_col.tab_name);
        auto lhs_col = lhs_tab.get_col(cond.lhs_col.col_name);
        ColType lhs_type = lhs_col->type;
        ColType rhs_type;
        if (cond.is_rhs_val)
        {
            cond.rhs_val.init_raw(lhs_col->len);
            if (lhs_type != cond.rhs_val.type)
            {
                cond.rhs_val.tocast(lhs_type); // 强制转换类型
                cond.rhs_val.init_raw(lhs_col->len);
            }
            rhs_type = cond.rhs_val.type;
        }
        else
        {
            TabMeta &rhs_tab = sm_manager_->db_.get_table(cond.rhs_col.tab_name);
            auto rhs_col = rhs_tab.get_col(cond.rhs_col.col_name);
            rhs_type = rhs_col->type;
        }

        if (lhs_type != rhs_type)
        {
            throw IncompatibleTypeError(coltype2str(lhs_type), coltype2str(rhs_type));
        }
    }
}

// 把ast::Value转换成Value对象
// 这里顺便把类型格式检查一下，新增一个参数传入数据类型
Value Analyze::convert_sv_value(const std::shared_ptr<ast::Value> &sv_val)
{
    Value val;
    if (auto int_lit = std::dynamic_pointer_cast<ast::IntLit>(sv_val))
    {
        val.set_int(int_lit->val);
    }
    else if (auto float_lit = std::dynamic_pointer_cast<ast::FloatLit>(sv_val))
    {
        val.set_float(float_lit->val);
    }
    else if (auto str_lit = std::dynamic_pointer_cast<ast::StringLit>(sv_val))
    {
        val.set_str(str_lit->val);
    }
    else
    {
        throw InternalError("Unexpected sv value type");
    }
    return val;
}

std::shared_ptr<Expr> Analyze::convert_sv_expr(const std::shared_ptr<ast::Expr> &sv_expr)
{
    if (auto col = std::dynamic_pointer_cast<ast::Col>(sv_expr))
    {
        TabCol tab_col(col->tab_name, col->col_name, col->aggr_type);
        tab_col.type = TYPE_UNKNOWN;              // 设置暂时不知道
        return std::make_shared<TabCol>(tab_col); // 返回一个TabCol对象
    }
    else if (auto val = std::dynamic_pointer_cast<ast::Value>(sv_expr))
    {
        Value value = convert_sv_value(val);
        return std::make_shared<Value>(value); // 返回一个Value对象
    }
    else if (auto bin_expr = std::dynamic_pointer_cast<ast::BinaryExpr>(sv_expr))
    {
        Condition cond;
        std::vector<Condition> conds;
        get_clause({bin_expr}, conds); // 这里直接把二元表达式转换成条件
        cond = conds[0];               // 这里应该只有一个条件
        cond.type = TYPE_BOOL;
        return std::make_shared<Condition>(cond); // 返回一个Condition对象
    }
    else if (auto arith_expr = std::dynamic_pointer_cast<ast::BinaryArithExpr>(sv_expr))
    {
        ArithExpr expr;
        expr.left = convert_sv_expr(arith_expr->lhs);  // 左侧表达式
        expr.op = arith_expr->op;                      // 操作符
        expr.right = convert_sv_expr(arith_expr->rhs); // 右侧表达式

        // HP：在后面找列的时候判断类型
        //  if (expr.left->type == TYPE_UNKNOWN)
        //  {
        //      expr.left->type = expr.right->type; // 设置左侧为右侧的类型
        //  }
        //  else if (expr.right->type == TYPE_UNKNOWN)
        //  {
        //      expr.right->type = expr.left->type; // 设置右侧为左侧的类型
        //  }

        // // 判断两边type是否一致
        // if (expr.left->type != expr.right->type)
        // {
        //     // 如果都是数值类型，可以转为float
        //     if (expr.left->type == TYPE_INT && expr.right->type == TYPE_FLOAT)
        //     {
        //         expr.left->type = TYPE_FLOAT; // 转为float
        //     }
        //     else if (expr.left->type == TYPE_FLOAT && expr.right->type == TYPE_INT)
        //     {
        //         expr.right->type = TYPE_FLOAT; // 转为float
        //     }
        //     else
        //     {
        //         throw IncompatibleTypeError(coltype2str(expr.left->type), coltype2str(expr.right->type));
        //     }
        // }
        // expr.type = expr.left->type;              // 设置表达式的类型为左侧的类型
        return std::make_shared<ArithExpr>(expr); // 返回一个ArithExpr对象
    }
    else
    {
        throw InternalError("Unexpected sv expression type");
    }
    return nullptr; // 这里应该不会到达
}

CompOp Analyze::convert_sv_comp_op(ast::SvCompOp op)
{
    std::map<ast::SvCompOp, CompOp> m = {
        {ast::SV_OP_EQ, OP_EQ},
        {ast::SV_OP_NE, OP_NE},
        {ast::SV_OP_LT, OP_LT},
        {ast::SV_OP_GT, OP_GT},
        {ast::SV_OP_LE, OP_LE},
        {ast::SV_OP_GE, OP_GE},
    };
    return m.at(op);
}

/**
 * HQZ: 在这里添加辅助函数的处理
 */
// 分析 JOIN 树结构
void Analyze::analyze_join_tree(const std::vector<std::shared_ptr<ast::JoinExpr>> &jointree,
                                const std::vector<std::string> &tables,
                                const std::vector<std::string> &alias)
{
    for (const auto &join_expr : jointree)
    {
        // 验证 JOIN 类型是否支持
        switch (join_expr->type)
        {
        case INNER_JOIN:
            break;
        case LEFT_JOIN:
            break;
        case RIGHT_JOIN:
            // 支持的 JOIN 类型
            break;
        case FULL_JOIN:
            break;
        case SEMI_JOIN:
            // 如果不支持这些类型，可以抛出异常
            // throw InternalError("Unsupported JOIN type");
            break;
        }

        // 可以在这里添加更多的 JOIN 特定验证逻辑
        // 例如：检查 JOIN 条件是否合理，表之间的关系等
    }
}

// 验证 JOIN 条件
void Analyze::validate_join_conditions(const std::vector<Condition> &join_conds,
                                       const std::vector<std::string> &tables,
                                       const std::vector<std::string> &alias)
{
    // JOIN 条件的验证已经在 check_clause 中完成
    // 这里可以添加 JOIN 特定的验证逻辑

    for (const auto &cond : join_conds)
    {
        // 检查 JOIN 条件是否连接了不同的表
        if (!cond.is_rhs_val)
        { // 如果右侧是列
            if (cond.lhs_col.tab_name == cond.rhs_col.tab_name)
            {
                // 警告：同一表的列之间的 JOIN 条件可能不合理
                // 可以选择是否抛出警告或错误
            }
        }
    }
}

void Analyze::check_expr_col(const std::string tab_name, const std::shared_ptr<Expr> &expr, const std::vector<std::string> &tab_names, const std::vector<std::string> &alias)
{

    if (auto val = std::dynamic_pointer_cast<Value>(expr))
    {
        // 如果是值类型，直接返回
        return;
    }
    else if (auto tab_col = std::dynamic_pointer_cast<TabCol>(expr))
    {
        std::vector<ColMeta> all_cols;
        get_all_cols(tab_names, all_cols);
        // 如果是TabCol类型，检查列是否存在
        check_column(all_cols, *tab_col, tab_names, alias);
    }
    else if (auto arith_expr = std::dynamic_pointer_cast<ArithExpr>(expr))
    {
        // 如果是算术表达式，递归检查左右表达式
        check_expr_col(tab_name, arith_expr->left, tab_names, alias);
        check_expr_col(tab_name, arith_expr->right, tab_names, alias);
        // 判断类型是否一致
        if (arith_expr->left->type != arith_expr->right->type)
        {
            if (arith_expr->left->type == TYPE_STRING || arith_expr->right->type == TYPE_STRING)
            {
                // 暂时不处理string
                throw InternalError("string type not support in arithmetic expression");
            }
            else if (arith_expr->left->type == TYPE_FLOAT || arith_expr->right->type == TYPE_FLOAT)
            {
                arith_expr->type = TYPE_FLOAT;
            }
            else
            {
                throw IncompatibleTypeError(coltype2str(arith_expr->left->type), coltype2str(arith_expr->right->type));
            }
        }
        else
        {
            arith_expr->type = arith_expr->left->type;
        }
    }
    // else if (auto cond = std::dynamic_pointer_cast<Condition>(expr))//BOOL类型
    // {
    //     // 如果是条件表达式，检查左侧和右侧
    //     check_expr_col(all_cols, cond->lhs_col, tab_names, alias);
    //     if (!cond->is_rhs_val)
    //     {
    //         check_expr_col(all_cols, cond->rhs_col, tab_names, alias);
    //     }
    // }
    else
    {
        throw InternalError("Unexpected expression type in check_expr_col");
    }
}