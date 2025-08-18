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

#include <cerrno>
#include <cstring>
#include <string>
#include "optimizer/plan.h"
#include "execution/executor_abstract.h"
#include "execution/executor_nestedloop_join.h"
#include "execution/executor_projection.h"
#include "execution/executor_seq_scan.h"
#include "execution/executor_index_scan.h"
#include "execution/executor_fast_count.h"
#include "execution/executor_fast_aggr.h"
#include "execution/executor_update.h"
#include "execution/executor_insert.h"
#include "execution/executor_delete.h"
#include "execution/execution_sort.h"
#include "execution/executor_semi_join.h"
#include "execution/executor_anti_join.h"
#include "execution/executor_index_join.h"
#include "execution/executor_aggregation.h"
#include "execution/executor_index_min.h"
#include "common/common.h"

typedef enum portalTag
{
    PORTAL_Invalid_Query = 0,
    PORTAL_ONE_SELECT,
    PORTAL_DML_WITHOUT_SELECT,
    PORTAL_MULTI_QUERY,
    PORTAL_CMD_UTILITY
} portalTag;

struct PortalStmt
{
    portalTag tag;

    std::vector<TabCol> sel_cols;
    std::unique_ptr<AbstractExecutor> root; // 根执行器
    std::shared_ptr<Plan> plan;

    PortalStmt(portalTag tag_, std::vector<TabCol> sel_cols_, std::unique_ptr<AbstractExecutor> root_, std::shared_ptr<Plan> plan_) : tag(tag_), sel_cols(std::move(sel_cols_)), root(std::move(root_)), plan(std::move(plan_)) {}
};

class Portal
{
private:
    SmManager *sm_manager_;

public:
    Portal(SmManager *sm_manager) : sm_manager_(sm_manager) {}
    ~Portal() {}

    // 将查询执行计划转换成对应的算子树
    std::shared_ptr<PortalStmt> start(std::shared_ptr<Plan> plan, Context *context)
    {
        // 这里可以将select进行拆分，例如：一个select，带有return的select等
        if (auto x = std::dynamic_pointer_cast<OtherPlan>(plan))
        {
            return std::make_shared<PortalStmt>(PORTAL_CMD_UTILITY, std::vector<TabCol>(), std::unique_ptr<AbstractExecutor>(), plan);
        }
        else if(auto x = std::dynamic_pointer_cast<LoadPlan>(plan)) {
            return std::make_shared<PortalStmt>(PORTAL_CMD_UTILITY, std::vector<TabCol>(), std::unique_ptr<AbstractExecutor>(), plan); 
        }
        else if (auto x = std::dynamic_pointer_cast<SetKnobPlan>(plan))
        {
            return std::make_shared<PortalStmt>(PORTAL_CMD_UTILITY, std::vector<TabCol>(), std::unique_ptr<AbstractExecutor>(), plan);
        }
        else if (auto x = std::dynamic_pointer_cast<DDLPlan>(plan))
        {
            return std::make_shared<PortalStmt>(PORTAL_MULTI_QUERY, std::vector<TabCol>(), std::unique_ptr<AbstractExecutor>(), plan);
        }
        else if (auto x = std::dynamic_pointer_cast<ExplainPlan>(plan))
        {
            /**
             * HQZ: 在此处添加EXPLAIN 的支持
             */
            return std::make_shared<PortalStmt>(PORTAL_CMD_UTILITY, std::vector<TabCol>(), std::unique_ptr<AbstractExecutor>(), plan);
        }
        else if (auto x = std::dynamic_pointer_cast<DMLPlan>(plan))
        {
            switch (x->tag)
            {
            case T_select:
            {
                //生成投影节点
                std::shared_ptr<ProjectionPlan> p = std::dynamic_pointer_cast<ProjectionPlan>(x->subplan_);
                //转执行器
                std::unique_ptr<AbstractExecutor> root = convert_plan_executor(p, context);
                return std::make_shared<PortalStmt>(PORTAL_ONE_SELECT, std::move(p->sel_cols_), std::move(root), plan);
            }

            case T_Update:
            {
                std::unique_ptr<AbstractExecutor> scan = convert_plan_executor(x->subplan_, context,true);
                std::vector<Rid> rids;
                for (scan->beginTuple(); !scan->is_end(); scan->nextTuple())
                {
                    // 这些是待更新的行的rid
                    rids.push_back(scan->rid());
                }
                std::unique_ptr<AbstractExecutor> root = std::make_unique<UpdateExecutor>(sm_manager_,
                                                                                          x->tab_name_, x->set_clauses_, x->conds_, rids, context);
                return std::make_shared<PortalStmt>(PORTAL_DML_WITHOUT_SELECT, std::vector<TabCol>(), std::move(root), plan);
            }
            case T_Delete:
            {
                std::unique_ptr<AbstractExecutor> scan = convert_plan_executor(x->subplan_, context,true);
                std::vector<Rid> rids;
                for (scan->beginTuple(); !scan->is_end(); scan->nextTuple())
                {
                    rids.push_back(scan->rid());
                }

                std::unique_ptr<AbstractExecutor> root =
                    std::make_unique<DeleteExecutor>(sm_manager_, x->tab_name_, x->conds_, rids, context);

                return std::make_shared<PortalStmt>(PORTAL_DML_WITHOUT_SELECT, std::vector<TabCol>(), std::move(root), plan);
            }

            case T_Insert:
            {
                std::unique_ptr<AbstractExecutor> root =
                    std::make_unique<InsertExecutor>(sm_manager_, x->tab_name_, x->values_, context);

                return std::make_shared<PortalStmt>(PORTAL_DML_WITHOUT_SELECT, std::vector<TabCol>(), std::move(root), plan);
            }

            default:
                throw InternalError("Unexpected field type");
                break;
            }
        }
        else
        {
            throw InternalError("Unexpected field type");
        }
        return nullptr;
    }

    // 遍历算子树并执行算子生成执行结果
    void run(std::shared_ptr<PortalStmt> portal, QlManager *ql, txn_id_t *txn_id, Context *context)
    {
        switch (portal->tag)
        {
        case PORTAL_ONE_SELECT:
        {
            ql->select_from(std::move(portal->root), std::move(portal->sel_cols), context);
            break;
        }

        case PORTAL_DML_WITHOUT_SELECT:
        {
            ql->run_dml(std::move(portal->root));
            break;
        }
        case PORTAL_MULTI_QUERY:
        {
            ql->run_mutli_query(portal->plan, context);
            break;
        }
        case PORTAL_CMD_UTILITY:
        {
            ql->run_cmd_utility(portal->plan, txn_id, context);
            break;
        }
        default:
        {
            throw InternalError("Unexpected field type");
        }
        }
    }

    // 清空资源
    void drop() {}
    
    // 判断是否只有count，现在不支持NULL，所以court(col)和count(*)都算是count(*)
    bool is_fast_count(std::vector<TabCol> sel_cols){
        for(auto &col:sel_cols) {
            if(col.aggr != ast::AGGR_TYPE_COUNT) {
                return false;
            }
        }
        return true;
    }
    
    /**
     * 只有COUNT,MAX,MIN的聚合函数才可以使用fast_aggr
     * 并且minmax里面的列都是单列索引
     */
    bool is_fast_aggr(std::vector<TabCol> sel_cols) {
        TabMeta &tab = sm_manager_->db_.get_table(sel_cols[0].tab_name);
        for(auto &col:sel_cols) {
            if(col.aggr != ast::AGGR_TYPE_COUNT && col.aggr != ast::AGGR_TYPE_MAX && col.aggr != ast::AGGR_TYPE_MIN) {
                return false;
            }
            if(col.aggr == ast::AGGR_TYPE_MAX || col.aggr == ast::AGGR_TYPE_MIN) {
                // 这里需要检查是否是单列索引
                std::vector<std::string> col_names = {col.col_name};
                if(!tab.is_index(col_names)) {
                    return false;
                }
            }
        }
        return true;
    }

    bool is_fast_min_index(std::vector<TabCol>sel_cols){
        TabMeta &tab = sm_manager_->db_.get_table(sel_cols[0].tab_name);
        if(sel_cols.size()==1){
            auto col=sel_cols[0];
            if(col.aggr == ast::AGGR_TYPE_MIN) {
                std::vector<std::string> col_names = {col.col_name};
                if(tab.is_index(col_names)) {
                    return true;
                }
            }
        }
        return false;
    }

    /**
     * HP：仿照韩哥的函数，做一个包含join中条件的某一边表的索引
     * 
     * tab_name：某一边节点的表名
     * table_conds：当前join节点的所有条件 + 该边节点的where条件
     * join_conds：当前join节点的所有条件
     * 
     * index_col_names：输出参数，返回该表的索引列名
     */
    bool get_index_join_cols(std::string tab_name, std::vector<Condition> table_conds, std::vector<Condition> join_conds, std::vector<std::string> &index_col_names)
    {
        index_col_names.clear();

        // 收集所有可用的查询条件列
        std::set<std::string> available_cols;
        std::set<std::string> available_join_cols;
        
        std::vector<Condition> curr_conds;
        curr_conds.insert(curr_conds.end(), table_conds.begin(), table_conds.end());
        curr_conds.insert(curr_conds.end(), join_conds.begin(), join_conds.end());
        for (auto &cond : table_conds)
        {
            if (cond.is_rhs_val && cond.op != OP_NE && cond.lhs_col.tab_name.compare(tab_name) == 0)
            {
                available_cols.insert(cond.lhs_col.col_name);
            }
        }
        
        for(auto &cond : join_conds) {
            // 如果一边是列一边是值，就已经被下推了
            if(!cond.is_rhs_val && cond.op != OP_NE) {
                // 右边不是值，而是这个表的列
                if(cond.rhs_col.tab_name == tab_name) {
                    available_cols.insert(cond.rhs_col.col_name);
                    available_join_cols.insert(cond.rhs_col.col_name);
                }
            }
            else if (cond.op != OP_NE && cond.lhs_col.tab_name.compare(tab_name) == 0)
            {
                available_cols.insert(cond.lhs_col.col_name);
                available_join_cols.insert(cond.lhs_col.col_name);
            }
        }

        if (available_cols.empty())
        {
            return false;
        }

        TabMeta &tab = sm_manager_->db_.get_table(tab_name);

        // 寻找最佳匹配的索引
        std::vector<std::string> best_match_cols;
        int best_match_score = 0;

        for (const auto &index : tab.indexes)
        {
            std::vector<std::string> current_match;
            int match_score = 0;

            // 检查这个索引能匹配多少查询条件
            for (const auto &index_col : index.cols)
            {
                if (available_cols.find(index_col.name) != available_cols.end())
                {
                    current_match.push_back(index_col.name);
                    match_score++;
                }
                else
                {
                    // 如果是连续匹配，遇到不匹配的就停止
                    break;
                }
            }

            // 如果这个索引的匹配度更好，更新最佳匹配
            if (match_score > best_match_score && !current_match.empty())
            {
                //当包含连接条件的列时，才能使用索引连接，才更新
                for(auto &col : available_join_cols){
                    if(std::find(current_match.begin(), current_match.end(), col) != current_match.end()) {
                        best_match_score = match_score;
                        best_match_cols = current_match;
                        break;
                    }
                }
                
            }
        }

        if (best_match_score > 0)
        {
            index_col_names = best_match_cols;
            return true;
        }

        return false;
    }

    // 判断是否可以使用嵌套循环 优化为 索引连接
    std::vector<std::string> can_NestedLoop2IndexJoin(std::unique_ptr<AbstractExecutor> &left, std::unique_ptr<AbstractExecutor> &right, std::vector<Condition> &join_conds)
    {
        // 检查两边执行器是不是扫描执行器
        if(dynamic_cast<SeqScanExecutor *>(left.get()) == nullptr && dynamic_cast<IndexScanExecutor *>(left.get()) == nullptr
            && dynamic_cast<SeqScanExecutor *>(right.get()) == nullptr && dynamic_cast<IndexScanExecutor *>(right.get()) == nullptr) {
            return std::vector<std::string>();
        }
        
        // 如果左边是扫描执行器，先强转，获取表名和条件
        if(auto left_ececutor = dynamic_cast<SeqScanExecutor *>(left.get())){
            std::string tab_name = left_ececutor->tab_name();
            std::vector<Condition> table_conds = left_ececutor->conds();
            // 获取索引列名
            std::vector<std::string> index_col_names;
            if(get_index_join_cols(tab_name, table_conds, join_conds, index_col_names)) {
                std::swap(left, right);
                return index_col_names;
            }
        }
        else if(auto left_ececutor = dynamic_cast<IndexScanExecutor *>(left.get())){
            std::string tab_name = left_ececutor->tab_name();
            std::vector<Condition> table_conds = left_ececutor->conds();
            // 获取索引列名
            std::vector<std::string> index_col_names;
            if(get_index_join_cols(tab_name, table_conds, join_conds, index_col_names)) {
                // 交换左右边的执行器，左变右，右变左
                // 保证右表用索引来join
                std::swap(left, right);
                return index_col_names;
            }
        }
        
        //如果右边是扫描执行器
        if(auto right_ececutor = dynamic_cast<SeqScanExecutor *>(right.get())){
            std::string tab_name = right_ececutor->tab_name();
            std::vector<Condition> table_conds = right_ececutor->conds();
            // 获取索引列名
            std::vector<std::string> index_col_names;
            if(get_index_join_cols(tab_name, table_conds, join_conds, index_col_names)) {
                return index_col_names;
            }
        }
        else if(auto right_ececutor = dynamic_cast<IndexScanExecutor *>(right.get())){
            std::string tab_name = right_ececutor->tab_name();
            std::vector<Condition> table_conds = right_ececutor->conds();
            // 获取索引列名
            std::vector<std::string> index_col_names;
            if(get_index_join_cols(tab_name, table_conds, join_conds, index_col_names)) {
                return index_col_names;
            }
        }
        // 如果没有找到可用索引，返回空
        return std::vector<std::string>();
    }
 
    // 计划转执行器
    std::unique_ptr<AbstractExecutor> convert_plan_executor(std::shared_ptr<Plan> plan, Context *context, bool is_parent=false)
    {
        if (auto x = std::dynamic_pointer_cast<ProjectionPlan>(plan))
        {
            if(x->has_agg_ || x->group_cols_.size() > 0) {
                // 如果是简单count(*),sel_col里面只有count
                if (x->group_cols_.size() == 0 && is_fast_count(x->sel_cols_))
                {
                    if(auto tmp = std::dynamic_pointer_cast<ScanPlan>(x->subplan_)) {
                        if(tmp->conds_.size() == 0){
                            return std::make_unique<AggregationExecutor>(std::make_unique<FastCountExecutor>(sm_manager_, tmp->tab_name_, context, x->sel_cols_.size()),
                                                                         x->sel_cols_, x->sel_col_alias_, x->tbName_, x->alias_, x->group_cols_, x->having_conds_, x->limit_);
                        }
                    }
                    else if (auto tmp = std::dynamic_pointer_cast<ProjectionPlan>(x->subplan_))
                    {
                        if (auto tmptmp = std::dynamic_pointer_cast<ScanPlan>(tmp->subplan_))
                        {
                            if (tmptmp->conds_.size() == 0)
                            {
                                // 如果是fast count,sel_col里面只有count
                                return std::make_unique<AggregationExecutor>(std::make_unique<FastCountExecutor>(sm_manager_, tmptmp->tab_name_, context, x->sel_cols_.size()),
                                                                             x->sel_cols_, x->sel_col_alias_, x->tbName_, x->alias_, x->group_cols_, x->having_conds_, x->limit_);
                            }
                        }
                    }
                }
                // else if (x->group_cols_.size() == 0 && is_fast_aggr(x->sel_cols_))
                // {
                //     // if(x->group_cols_.size() ==0&&is_fast_min_index(x->sel_cols_)){
                //     //     if(auto tmp = std::dynamic_pointer_cast<ScanPlan>(x->subplan_)){
                //     //         return std::make_unique<AggregationExecutor>(std::make_unique<FastIndexMinExecutor>(sm_manager_, tmp->tab_name_, tmp->conds_,std::vector<std::string>{x->sel_cols_[0].col_name},context),
                //     //                                         x->sel_cols_, x->sel_col_alias_, x->tbName_, x->alias_, x->group_cols_, x->having_conds_, x->limit_);
                //     //     }
                //     //     else if(auto tmp = std::dynamic_pointer_cast<ProjectionPlan>(x->subplan_)){
                //     //         if(auto filter = std::dynamic_pointer_cast<FilterPlan>(tmp->subplan_)){
                //     //             if (auto tmptmp = std::dynamic_pointer_cast<ScanPlan>(filter->subplan_)){
                //     //                 if (tmptmp->conds_.size() != 0)
                //     //                 {
                //     //                     return std::make_unique<AggregationExecutor>(std::make_unique<FastIndexMinExecutor>(sm_manager_, tmptmp->tab_name_, tmptmp->conds_,std::vector<std::string>{x->sel_cols_[0].col_name},context),
                //     //                                             x->sel_cols_, x->sel_col_alias_, x->tbName_, x->alias_, x->group_cols_, x->having_conds_, x->limit_);
                //     //                 }
                //     //             }
                //     //         }

                //     //     }
                //     // }
                //     if (auto tmp = std::dynamic_pointer_cast<ScanPlan>(x->subplan_))
                //     {
                //         if (tmp->conds_.size() == 0)
                //         {
                //             // 如果是fast count,sel_col里面只有count
                //             return std::make_unique<AggregationExecutor>(std::make_unique<FastAggrExecutor>(sm_manager_, tmp->tab_name_, context, x->sel_cols_),
                //                                                          x->sel_cols_, x->sel_col_alias_, x->tbName_, x->alias_, x->group_cols_, x->having_conds_, x->limit_);
                //         }
                //     }
                //     else if (auto tmp = std::dynamic_pointer_cast<ProjectionPlan>(x->subplan_)){
                //         if (auto tmptmp = std::dynamic_pointer_cast<ScanPlan>(tmp->subplan_)){
                //             if (tmptmp->conds_.size() == 0)
                //             {
                //                 // 如果是fast count,sel_col里面只有count
                //                 return std::make_unique<AggregationExecutor>(std::make_unique<FastAggrExecutor>(sm_manager_, tmptmp->tab_name_, context, x->sel_cols_),
                //                                                              x->sel_cols_, x->sel_col_alias_, x->tbName_, x->alias_, x->group_cols_, x->having_conds_, x->limit_);
                //             }
                //         }
                //     }
                // }
                

                // 如果有聚合函数或者分组列
                return std::make_unique<AggregationExecutor>(convert_plan_executor(x->subplan_, context,is_parent),
                x->sel_cols_, x->sel_col_alias_, x->tbName_, x->alias_, x->group_cols_, x->having_conds_, x->limit_);
            }
            return std::make_unique<ProjectionExecutor>(convert_plan_executor(x->subplan_, context,is_parent),
                                                        x->sel_cols_, x->sel_col_alias_, x->tbName_, x->alias_,x->limit_);
        }
        else if (auto x = std::dynamic_pointer_cast<ScanPlan>(plan))
        {
            if (x->tag == T_SeqScan)
            {
                return std::make_unique<SeqScanExecutor>(sm_manager_, x->tab_name_, x->conds_, context,is_parent);
            }
            else
            {
                return std::make_unique<IndexScanExecutor>(sm_manager_, x->tab_name_, x->conds_, x->index_col_names_, context,is_parent);
            }
        }
        else if (auto x = std::dynamic_pointer_cast<JoinPlan>(plan))
        {
            std::unique_ptr<AbstractExecutor> left = convert_plan_executor(x->left_, context,is_parent);
            std::unique_ptr<AbstractExecutor> right = convert_plan_executor(x->right_, context,is_parent);
            /**
             * HQZ: 这里根据调用JOIn type 的不同，构造不同的执行器
             */
            std::unique_ptr<AbstractExecutor> join=nullptr;
            switch (x->type)
            {
            case INNER_JOIN:
            {
                // join = std::make_unique<NestedLoopJoinExecutor>(
                //     std::move(left), std::move(right), std::move(x->conds_));
                //     break;

                std::vector<std::string> right_index_col = can_NestedLoop2IndexJoin(left, right, x->conds_);
                if (right_index_col .size() > 0)
                {
                    join = std::make_unique<IndexJoinExecutor>(
                        std::move(left), std::move(right), std::move(x->conds_), right_index_col);
                }
                else
                {
                    join = std::make_unique<NestedLoopJoinExecutor>(
                        std::move(left), std::move(right), std::move(x->conds_));
                }
                break;
            }
            case SEMI_JOIN:
                join = std::make_unique<SemiJoinExecutor>(
                std::move(left),
                std::move(right), std::move(x->conds_));
                break;
            case ANTI_JOIN:
                join = std::make_unique<AntiJoinExecutor>(
                    std::move(left),
                    std::move(right),std::move(x->conds_)
                );
                break;
            default:
                /**
                 * HQZ: 目前没有实现LEFT JOIN 和RIGHT JOIN  所以除了SEMI JOIN 之外都先实现INNER JOIN
                 */
                join = std::make_unique<NestedLoopJoinExecutor>(
                std::move(left),
                std::move(right), std::move(x->conds_));
                break;
            }
            return join;
        }
        else if (auto x = std::dynamic_pointer_cast<SortPlan>(plan))
        {
            return std::make_unique<SortExecutor>(convert_plan_executor(x->subplan_, context),
                                                  x->sort_cols_, x->order_dirs_);
        }
        else if (auto x = std::dynamic_pointer_cast<FilterPlan>(plan))
        {
            // FilterPlan 不创建执行器，直接返回其子节点的执行器
            return convert_plan_executor(x->subplan_, context);
        }
        return nullptr;
    }
};