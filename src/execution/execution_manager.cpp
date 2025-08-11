/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "execution_manager.h"

#include "executor_delete.h"
#include "executor_index_scan.h"
#include "executor_insert.h"
#include "executor_nestedloop_join.h"
#include "executor_index_join.h"
#include "executor_projection.h"
#include "executor_aggregation.h"
#include "executor_fast_count.h"
#include "executor_seq_scan.h"
#include "executor_update.h"
#include <cmath>
#include <climits>
#include "index/ix.h"
#include "record_printer.h"

const char *help_info = "Supported SQL syntax:\n"
                        "  command ;\n"
                        "command:\n"
                        "  CREATE TABLE table_name (column_name type [, column_name type ...])\n"
                        "  DROP TABLE table_name\n"
                        "  CREATE INDEX table_name (column_name)\n"
                        "  DROP INDEX table_name (column_name)\n"
                        "  INSERT INTO table_name VALUES (value [, value ...])\n"
                        "  DELETE FROM table_name [WHERE where_clause]\n"
                        "  UPDATE table_name SET column_name = value [, column_name = value ...] [WHERE where_clause]\n"
                        "  SELECT selector FROM table_name [WHERE where_clause]\n"
                        "type:\n"
                        "  {INT | FLOAT | CHAR(n)}\n"
                        "where_clause:\n"
                        "  condition [AND condition ...]\n"
                        "condition:\n"
                        "  column op {column | value}\n"
                        "column:\n"
                        "  [table_name.]column_name\n"
                        "op:\n"
                        "  {= | <> | < | > | <= | >=}\n"
                        "selector:\n"
                        "  {* | column [, column ...]}\n";

// 主要负责执行DDL语句
void QlManager::run_mutli_query(std::shared_ptr<Plan> plan, Context *context)
{
    if (auto x = std::dynamic_pointer_cast<DDLPlan>(plan))
    {
        switch (x->tag)
        {
        case T_CreateTable:
        {
            sm_manager_->create_table(x->tab_name_, x->cols_, context);
            break;
        }
        case T_DropTable:
        {
            sm_manager_->drop_table(x->tab_name_, context);
            break;
        }
        case T_CreateIndex:
        {
            sm_manager_->create_index(x->tab_name_, x->tab_col_names_, context);
            break;
        }
        case T_DropIndex:
        {
            sm_manager_->drop_index(x->tab_name_, x->tab_col_names_, context);
            break;
        }
        default:
            throw InternalError("Unexpected field type");
            break;
        }
    }
}

// 执行help; show tables; desc table; begin; commit; abort;语句
void QlManager::run_cmd_utility(std::shared_ptr<Plan> plan, txn_id_t *txn_id, Context *context)
{
    if (auto x = std::dynamic_pointer_cast<OtherPlan>(plan))
    {
        switch (x->tag)
        {
        case T_Help:
        {
            memcpy(context->data_send_ + *(context->offset_), help_info, strlen(help_info));
            *(context->offset_) = strlen(help_info);
            break;
        }
        case T_ShowTable:
        {
            sm_manager_->show_tables(context);
            break;
        }
        case T_SetOutputFile:
        {
            planner_->set_write_output_file(false);
            break;
        }
        case T_ShowIndex:
        {
            sm_manager_->show_index(x->tab_name_, context);
            break;
        }
        case T_DescTable:
        {
            sm_manager_->desc_table(x->tab_name_, context);
            break;
        }
        case T_Transaction_begin:
        {
            // 显示开启一个事务
            context->txn_ = txn_mgr_->begin(nullptr, context->log_mgr_);
            *txn_id = context->txn_->get_transaction_id();
            context->txn_->set_txn_mode(true);
            break;
        }
        case T_Transaction_commit:
        {
            // 检查是否在开启事务的状态
            // if (context->txn_->get_txn_mode() == false)
            // {
            //     throw RMDBError("No transaction is running, cannot commit.");
            // }
            txn_id_t top_txn_id = txn_mgr_->GetTopTransaction();
            if (top_txn_id == INVALID_TXN_ID || top_txn_id != *txn_id)
            {
                throw RMDBError("Transaction stack error: attempting to commit a transaction that is not at the top of the stack.");
            }

            context->txn_ = txn_mgr_->get_transaction(*txn_id);
            txn_mgr_->commit(context->txn_, context->log_mgr_);
            break;
        }
        case T_Transaction_rollback:
        {
            txn_id_t top_txn_id = txn_mgr_->GetTopTransaction();
            if (top_txn_id == INVALID_TXN_ID || top_txn_id != *txn_id)
            {
                throw RMDBError("Transaction stack error: attempting to commit a transaction that is not at the top of the stack.");
            }
            context->txn_ = txn_mgr_->get_transaction(*txn_id);
            txn_mgr_->abort(context->txn_, context->log_mgr_);
            break;
        }
        case T_Transaction_abort:
        {
            txn_id_t top_txn_id = txn_mgr_->GetTopTransaction();
            if (top_txn_id == INVALID_TXN_ID || top_txn_id != *txn_id)
            {
                throw RMDBError("Transaction stack error: attempting to commit a transaction that is not at the top of the stack.");
            }
            // 检查是否在开启事务的状态
            // if (context->txn_->get_txn_mode() == false)
            // {
            //     throw RMDBError("No transaction is running, cannot abort.");
            // }
            context->txn_ = txn_mgr_->get_transaction(*txn_id);
            txn_mgr_->abort(context->txn_, context->log_mgr_);
            break;
        }
        case T_Checkpoint:
        {
            context->txn_ = txn_mgr_->get_transaction(*txn_id);
            // 创造并运行一个静态检查点
            txn_mgr_->static_checkpoint(context->txn_, context->log_mgr_);
            break;
        }
        default:
            throw InternalError("Unexpected field type");
            break;
        }
    }
    else if (auto x = std::dynamic_pointer_cast<LoadPlan>(plan))
    {
        sm_manager_->load_table(x->file_name_, x->tab_name_, nullptr);
    }
    else if (auto x = std::dynamic_pointer_cast<SetKnobPlan>(plan))
    {
        switch (x->set_knob_type_)
        {
        case ast::SetKnobType::EnableNestLoop:
        {
            planner_->set_enable_nestedloop_join(x->bool_value_);
            break;
        }
        case ast::SetKnobType::EnableSortMerge:
        {
            planner_->set_enable_sortmerge_join(x->bool_value_);
            break;
        }
        default:
        {
            throw RMDBError("Not implemented!");
            break;
        }
        }
    }
    else if (auto x = std::dynamic_pointer_cast<ExplainPlan>(plan))
    {
        // 处理 EXPLAIN 计划
        print_plan(x->subplan_, context);
    }
}

// 执行select语句，select语句的输出除了需要返回客户端外，还需要写入output.txt文件中
void QlManager::select_from(std::unique_ptr<AbstractExecutor> executorTreeRoot, std::vector<TabCol> sel_cols,
                            Context *context)
{
    std::vector<std::string> captions;
    // sel_cols是打印的列
    // ？？？HP：这里的根执行器传入了表名和别名，方便以后这里修改输出别名
    captions.reserve(sel_cols.size());
    for (auto &sel_col : sel_cols)
    { // 记录列名
        captions.push_back(sel_col.col_name);
    }

    // 投影列的别名
    std::vector<std::string> sel_col_alias(sel_cols.size());
    // 先直接赋值,这里假设executorTreeRoot是ProjectionExecutor或者AggregationExecutor
    //  sel_col_alias = executorTreeRoot->sel_col_alias();

    // 这里封装性的问题不好访问的获取，
    // TODO：万一这里传入的不是ProjectionExecutor 或者 AggregationExecutor 怎么办？待检查

    if (auto *root = dynamic_cast<ProjectionExecutor *>(executorTreeRoot.get()))
    {
        sel_col_alias = root->sel_col_alias();
        sel_col_alias.resize(sel_cols.size());
        for (size_t i = 0; i < sel_cols.size(); ++i)
        {
            if (sel_col_alias[i].empty())
            {
                // 如果别名为空，则使用列名作为别名
                sel_col_alias[i] = sel_cols[i].col_name;
            }
        }
    }
    else if (auto *root = dynamic_cast<AggregationExecutor *>(executorTreeRoot.get()))
    {
        sel_col_alias = root->sel_col_alias();
        for (size_t i = 0; i < sel_cols.size(); ++i)
        {
            if (sel_col_alias[i].empty())
            {
                // 如果别名为空，则使用列名作为别名
                sel_col_alias[i] = sel_cols[i].col_name;
            }
        }
    }
    else
    {
        // 如果没有投影列的别名，则使用列名作为别名
        for (size_t i = 0; i < sel_cols.size(); ++i)
        {
            sel_col_alias[i] = sel_cols[i].col_name;
        }
    }

    // 存待打印的列名
    std::vector<std::string> sel_name_for_print(sel_col_alias.size());
    for (int i = 0; i < sel_cols.size(); ++i)
    {
        if (sel_cols[i].aggr != ast::AggregationType::NO_AGGR && sel_col_alias[i] == captions[i]) // HP：如果是聚合函数，但是又没有别名(别名等于列名)
        {
            std::string aggr_name = aggregation_type_to_string(sel_cols[i].aggr);
            sel_name_for_print[i] = aggr_name + "(" + sel_col_alias[i] + ")";
        }
        else
        {
            sel_name_for_print[i] = sel_col_alias[i];
        }
    }

    // Print header into buffer
    RecordPrinter rec_printer(sel_cols.size());
    rec_printer.print_separator(context);
    rec_printer.print_record(sel_name_for_print, context);
    rec_printer.print_separator(context);
    // print header into file
    std::fstream outfile;
    bool enable_output = planner_->is_write_output_file();
    if (enable_output)
    {
        outfile.open("output.txt", std::ios::out | std::ios::app);
        outfile << "|";
        for (int i = 0; i < sel_name_for_print.size(); ++i)
        {
            outfile << " " << sel_name_for_print[i] << " |";
        }
        outfile << "\n";
    }

    // Print records
    size_t num_rec = 0;
    // 执行query_plan
    for (executorTreeRoot->beginTuple(); !executorTreeRoot->is_end(); executorTreeRoot->nextTuple())
    {
        auto Tuple = executorTreeRoot->Next();
        std::vector<std::string> columns;
        for (auto &col : executorTreeRoot->cols())
        {
            std::string col_str;
            char *rec_buf = Tuple->data + col.offset;
            if (col.type == TYPE_INT)
            {
                int int_val = *(int *)rec_buf;
                if (int_val == INT_MIN)
                {
                    // 检测NULL值
                    // 现在先报错
                    throw IncompatibleTypeError(coltype2str(col.type), "NaN is not supported in output");
                    col_str = "NULL";
                }
                else
                {
                    col_str = std::to_string(int_val);
                }
            }
            else if (col.type == TYPE_FLOAT)
            {
                float float_val = *(float *)rec_buf;
                if (std::isnan(float_val))
                {
                    // 现在先报错
                    throw IncompatibleTypeError(coltype2str(col.type), "NaN is not supported in output");

                    // 检测NULL值
                    col_str = "NULL";
                }
                else
                {
                    col_str = std::to_string(float_val);
                }
            }
            else if (col.type == TYPE_STRING)
            {
                col_str = std::string((char *)rec_buf, col.len);
                // col_str.resize(strlen(col_str.c_str()));
                size_t end_pos = col_str.find_last_not_of('\0');
                if (std::string::npos != end_pos)
                {
                    col_str.resize(end_pos + 1);
                }
                else
                {
                    col_str.clear(); // 整个字段都是'\0'
                }
            }
            else if (col.type == TYPE_TIMESTAMP)
            {
                col_str = std::string((char *)rec_buf, col.len);
                col_str.resize(strlen(col_str.c_str()));
            }
            else if (col.type == TYPE_DATE)
            {
                col_str = std::string((char *)rec_buf, col.len);
                col_str.resize(strlen(col_str.c_str()));
            }
            else if (col.type == TYPE_TIME)
            {
                col_str = std::string((char *)rec_buf, col.len);
                col_str.resize(strlen(col_str.c_str()));
            }
            else if (col.type == TYPE_YEAR)
            {
                col_str = std::string((char *)rec_buf, col.len);
                col_str.resize(strlen(col_str.c_str()));
            }
            else
            {
                throw IncompatibleTypeError(coltype2str(col.type), "Unsupported column type");
            }
            columns.push_back(col_str);
        }
        // print record into buffer
        rec_printer.print_record(columns, context);
        // print record into file
        if (enable_output)
        {
            outfile << "|";
            for (int i = 0; i < columns.size(); ++i)
            {
                outfile << " " << columns[i] << " |";
            }
            outfile << "\n";
        }
        // outfile << "|";
        // for (int i = 0; i < columns.size(); ++i)
        // {
        //     outfile << " " << columns[i] << " |";
        // }
        // outfile << "\n";

        num_rec++;
    }

    if (enable_output)
        outfile.close();

    // Print footer into buffer
    rec_printer.print_separator(context);
    // Print record count into buffer
    RecordPrinter::print_record_count(num_rec, context);
}

// 执行DML语句
void QlManager::run_dml(std::unique_ptr<AbstractExecutor> exec)
{
    exec->Next();
}

/**
 * HQZ: 这里是添加了PrintPlan的实现，递归的打印查询计划
 */
void QlManager::print_plan(std::shared_ptr<Plan> plan, Context *context)
{
    // std::string plan_str = "EXPLAIN:\n";
    std::string plan_str = "";
    plan_str += get_plan_string(plan, 0);

    // 输出到客户端
    memcpy(context->data_send_ + *(context->offset_), plan_str.c_str(), plan_str.length());
    *(context->offset_) = plan_str.length();
    std::fstream outfile;
    outfile.open("output.txt", std::ios::out | std::ios::app);
    outfile << plan_str;
    outfile.close();
}

std::string QlManager::get_plan_string(std::shared_ptr<Plan> plan, int depth)
{
    std::string indent(depth, '\t'); // 使用 \t 作为缩进
    std::string result;
    /**
     * HQZ: 这里是实现节点的输出，好像现在还不要求打印出查询计划节点的具体名称，比如INDEX_SCAN 和SCAN_SCAN
     * 目前的处理是都默认输出 大类 SCAN Filter Projection Join
     */
    if (auto x = std::dynamic_pointer_cast<ScanPlan>(plan))
    {
        /**
         * HQZ: 这里实现的是对SCAN 类型的输出，目前根据题目，不输出SCAN节点的具体类型
         */
        // std::string scan_type = (x->tag == T_SeqScan) ? "SeqScan" : "IndexScan";
        auto scan_type = "Scan";
        // HP:这里统一全部用别名了
        // HP2:现在改成用表名

        result += indent + scan_type + "(table=" + x->tab_name_ + ")\n";
    }
    else if (auto x = std::dynamic_pointer_cast<ProjectionPlan>(plan))
    {
        result += indent + "Project(columns=[";
        if (x->is_select_all_)
        {
            result += "*";
        }
        else
        {
            // **将列名转换为字符串并排序**
            std::vector<std::string> column_strings;
            for (const auto &sel_col : x->sel_cols_)
            {
                std::string col_tab_name;
                for (int j = 0; j < x->tbName_.size(); ++j)
                {
                    if (x->tbName_[j] == sel_col.tab_name)
                    {
                        col_tab_name = x->alias_[j].empty() ? x->tbName_[j] : x->alias_[j];
                        break;
                    }
                }
                column_strings.push_back(col_tab_name + "." + sel_col.col_name);
            }
            std::sort(column_strings.begin(), column_strings.end());

            for (size_t i = 0; i < column_strings.size(); ++i)
            {
                if (i > 0)
                    result += ",";
                result += column_strings[i];
            }
        }
        result += "])\n";

        // 递归处理子计划
        if (x->subplan_)
        {
            result += get_plan_string(x->subplan_, depth + 1);
        }
    }
    else if (auto x = std::dynamic_pointer_cast<JoinPlan>(plan))
    {
        // Join 节点
        // 收集所有表名
        std::set<std::string> table_names_set = collect_table_names(plan);
        std::vector<std::string> table_names(table_names_set.begin(), table_names_set.end());
        std::sort(table_names.begin(), table_names.end());
        result += indent + "Join(tables=[";
        bool first_table = true;
        for (const auto &table_name : table_names)
        {
            if (!first_table)
                result += ",";
            result += table_name;
            first_table = false;
        }
        // 输出condition
        result += "],condition=[";
        // Condition的输出格式和原始的SQL语句保持一致！！！这里其实不用排序了
        std::vector<Condition> conds_to_print;
        for (const auto &cond : x->conds_)
        {
            conds_to_print.push_back(cond);
        }

        // **使用筛选后的条件列表进行输出**
        std::vector<std::string> sorted_conds(conds_to_print.size());
        for (size_t i = 0; i < conds_to_print.size(); ++i)
        {
            std::string tmp;
            // 获取别名
            std::string left_alias;
            std::string right_alias = "";

            for (int j = 0; j < x->tbName_.size(); j++)
            {
                if (conds_to_print[i].lhs_col.tab_name == x->tbName_[j])
                {
                    left_alias = x->alias_[j];
                    break;
                }
            }
            if (!conds_to_print[i].is_rhs_val)
            {
                for (int j = 0; j < x->tbName_.size(); j++)
                {
                    if (conds_to_print[i].rhs_col.tab_name == x->tbName_[j])
                    {
                        right_alias = x->alias_[j];
                        break;
                    }
                }
            }

            tmp = condition_to_string(conds_to_print[i], left_alias, right_alias);
            sorted_conds[i] = tmp;
        }
        std::sort(sorted_conds.begin(), sorted_conds.end());
        for (int i = 0; i < sorted_conds.size(); ++i)
        {
            if (i > 0)
                result += ",";
            result += sorted_conds[i];
        }

        result += "])\n";

        // 递归处理左右子计划
        std::vector<std::pair<std::string, std::shared_ptr<Plan>>> child_plans;
        if (x->left_)
        {
            std::string left_type = get_plan_type_name(x->left_);
            child_plans.push_back({left_type, x->left_});
        }
        if (x->right_)
        {
            std::string right_type = get_plan_type_name(x->right_);
            child_plans.push_back({right_type, x->right_});
        }

        // 按节点类型名称排序
        std::sort(child_plans.begin(), child_plans.end(),
                  [&](const std::pair<std::string, std::shared_ptr<Plan>> &a, const std::pair<std::string, std::shared_ptr<Plan>> &b)
                  {
                      std::string type_a = get_plan_type_name(a.second);
                      std::string type_b = get_plan_type_name(b.second);

                      if (type_a != type_b)
                      {
                          return type_a < type_b; // 主要按类型名排序
                      }

                      // **次要排序逻辑：处理相同类型的节点**
                      if (type_a == "Scan")
                      {
                          auto scan_a = std::dynamic_pointer_cast<ScanPlan>(a.second);
                          auto scan_b = std::dynamic_pointer_cast<ScanPlan>(b.second);
                          return scan_a->tab_name_ < scan_b->tab_name_;
                      }
                      if (type_a == "Join")
                      {
                          auto join_a = std::dynamic_pointer_cast<JoinPlan>(a.second);
                          auto join_b = std::dynamic_pointer_cast<JoinPlan>(b.second);
                          // 获取并排序表名以创建稳定的排序键
                          auto tables_a_set = collect_table_names(join_a);
                          auto tables_b_set = collect_table_names(join_b);
                          std::vector<std::string> tables_a(tables_a_set.begin(), tables_a_set.end());
                          std::vector<std::string> tables_b(tables_b_set.begin(), tables_b_set.end());
                          std::sort(tables_a.begin(), tables_a.end());
                          std::sort(tables_b.begin(), tables_b.end());
                          return tables_a < tables_b;
                      }
                      if (type_a == "Filter")
                      {
                          auto scan_a = std::dynamic_pointer_cast<FilterPlan>(a.second);
                          auto scan_b = std::dynamic_pointer_cast<FilterPlan>(b.second);
                          auto filter_a = std::dynamic_pointer_cast<FilterPlan>(a.second);
                          auto filter_b = std::dynamic_pointer_cast<FilterPlan>(b.second);

                          // 提取条件字符串并排序
                          std::vector<std::string> conds_a, conds_b;
                          // 获取表名和别名信息
                          std::vector<std::string> table_names_a, aliases_a, table_names_b, aliases_b;
                          if (auto scan_plan = std::dynamic_pointer_cast<ScanPlan>(filter_a->subplan_))
                          {
                              table_names_a.push_back(scan_plan->tab_name_);
                              aliases_a.push_back(scan_plan->alias_);
                          }
                          else if (auto join_plan = std::dynamic_pointer_cast<JoinPlan>(filter_a->subplan_))
                          {
                              table_names_a = join_plan->tbName_;
                              aliases_a = join_plan->alias_;
                          }
                          if (auto scan_plan = std::dynamic_pointer_cast<ScanPlan>(filter_b->subplan_))
                          {
                              table_names_b.push_back(scan_plan->tab_name_);
                              aliases_b.push_back(scan_plan->alias_);
                          }
                          else if (auto join_plan = std::dynamic_pointer_cast<JoinPlan>(filter_b->subplan_))
                          {
                              table_names_b = join_plan->tbName_;
                              aliases_b = join_plan->alias_;
                          }
                          for (const auto &cond : filter_a->conds_)
                          {
                              std::string left_alias, right_alias;
                              for (size_t j = 0; j < table_names_a.size(); j++)
                              {
                                  if (cond.lhs_col.tab_name == table_names_a[j])
                                  {
                                      left_alias = aliases_a[j].empty() ? table_names_a[j] : aliases_a[j];
                                      break;
                                  }
                              }
                              if (!cond.is_rhs_val)
                              {
                                  for (size_t j = 0; j < table_names_a.size(); j++)
                                  {
                                      if (cond.rhs_col.tab_name == table_names_a[j])
                                      {
                                          right_alias = aliases_a[j].empty() ? table_names_a[j] : aliases_a[j];
                                          break;
                                      }
                                  }
                              }
                              conds_a.push_back(condition_to_string(cond, left_alias, right_alias));
                          }
                          for (const auto &cond : filter_b->conds_)
                          {
                              std::string left_alias, right_alias;
                              for (size_t j = 0; j < table_names_b.size(); j++)
                              {
                                  if (cond.lhs_col.tab_name == table_names_b[j])
                                  {
                                      left_alias = aliases_b[j].empty() ? table_names_b[j] : aliases_b[j];
                                      break;
                                  }
                              }
                              if (!cond.is_rhs_val)
                              {
                                  for (size_t j = 0; j < table_names_b.size(); j++)
                                  {
                                      if (cond.rhs_col.tab_name == table_names_b[j])
                                      {
                                          right_alias = aliases_b[j].empty() ? table_names_b[j] : aliases_b[j];
                                          break;
                                      }
                                  }
                              }
                              conds_b.push_back(condition_to_string(cond, left_alias, right_alias));
                          }
                          std::sort(conds_a.begin(), conds_a.end());
                          std::sort(conds_b.begin(), conds_b.end());
                          return conds_a < conds_b;
                      }
                      if (type_a == "Project")
                      {
                          auto proj_a = std::dynamic_pointer_cast<ProjectionPlan>(a.second);
                          auto proj_b = std::dynamic_pointer_cast<ProjectionPlan>(b.second);

                          // 提取“表名.列名”字符串并排序
                          std::vector<std::string> cols_a, cols_b;
                          for (const auto &sel_col : proj_a->sel_cols_)
                          {
                              std::string col_tab_name;
                              for (int j = 0; j < proj_a->tbName_.size(); ++j)
                              {
                                  if (proj_a->tbName_[j] == sel_col.tab_name)
                                  {
                                      col_tab_name = proj_a->alias_[j].empty() ? proj_a->tbName_[j] : proj_a->alias_[j];
                                      break;
                                  }
                              }
                              cols_a.push_back(col_tab_name + "." + sel_col.col_name);
                          }
                          for (const auto &sel_col : proj_b->sel_cols_)
                          {
                              std::string col_tab_name;
                              for (int j = 0; j < proj_b->tbName_.size(); ++j)
                              {
                                  if (proj_b->tbName_[j] == sel_col.tab_name)
                                  {
                                      col_tab_name = proj_b->alias_[j].empty() ? proj_b->tbName_[j] : proj_b->alias_[j];
                                      break;
                                  }
                              }
                              cols_b.push_back(col_tab_name + "." + sel_col.col_name);
                          }
                          std::sort(cols_a.begin(), cols_a.end());
                          std::sort(cols_b.begin(), cols_b.end());
                          return cols_a < cols_b;
                      }
                      return false; // 保持原始顺序
                  });

        for (const auto &child : child_plans)
        {
            result += get_plan_string(child.second, depth + 1);
        }
    }
    else if (auto x = std::dynamic_pointer_cast<DMLPlan>(plan))
    {
        // DML 节点

        /**
         * 这里是输出四种类型的，但是我看样例上也没有要求要输出，所有目前没有输出
         */
        // result += indent + get_tag_name(x->tag) + "\n";

        // // 递归处理子计划
        // if (x->subplan_) {
        //     result += get_plan_string(x->subplan_, depth + 1);
        // }
        if (x->subplan_)
            result += get_plan_string(x->subplan_, depth);
    }
    else if (auto x = std::dynamic_pointer_cast<FilterPlan>(plan))
    {
        result += indent + "Filter(condition=[";

        std::vector<std::string> condition_strings;

        // **从子计划中收集表名和别名信息**
        std::vector<std::string> table_names;
        std::vector<std::string> aliases;
        if (auto scan_plan = std::dynamic_pointer_cast<ScanPlan>(x->subplan_))
        {
            table_names.push_back(scan_plan->tab_name_);
            aliases.push_back(scan_plan->alias_);
        }
        else if (auto join_plan = std::dynamic_pointer_cast<JoinPlan>(x->subplan_))
        {
            table_names = join_plan->tbName_;
            aliases = join_plan->alias_;
        }

        for (const auto &cond : x->conds_)
        {
            std::string left_alias;
            std::string right_alias = "";

            // 查找左操作数的别名
            for (size_t j = 0; j < table_names.size(); j++)
            {
                if (cond.lhs_col.tab_name == table_names[j])
                {
                    left_alias = aliases[j].empty() ? table_names[j] : aliases[j];
                    break;
                }
            }

            // 查找右操作数的别名
            if (!cond.is_rhs_val)
            {
                for (size_t j = 0; j < table_names.size(); j++)
                {
                    if (cond.rhs_col.tab_name == table_names[j])
                    {
                        right_alias = aliases[j].empty() ? table_names[j] : aliases[j];
                        break;
                    }
                }
            }
            condition_strings.push_back(condition_to_string(cond, left_alias, right_alias));
        }
        std::sort(condition_strings.begin(), condition_strings.end());

        for (size_t i = 0; i < condition_strings.size(); ++i)
        {
            if (i > 0)
                result += ",";
            result += condition_strings[i];
        }

        result += "])\n";
        if (x->subplan_)
        {
            result += get_plan_string(x->subplan_, depth + 1);
        }
    }

    return result;
}

// 添加辅助函数来格式化条件
std::string QlManager::condition_to_string(const Condition &cond, std::string left_alias, std::string right_alias)
{
    std::string result;

    // 左操作数
    if (cond.lhs_col.tab_name.empty())
    {
        result += cond.lhs_col.col_name;
    }
    else
    {
        result += left_alias + "." + cond.lhs_col.col_name;
    }

    // 操作符
    switch (cond.op)
    {
    case OP_EQ:
        result += "=";
        break;
    case OP_NE:
        result += "<>";
        break;
    case OP_LT:
        result += "<";
        break;
    case OP_GT:
        result += ">";
        break;
    case OP_LE:
        result += "<=";
        break;
    case OP_GE:
        result += ">=";
        break;
    default:
        result += "?";
        break;
    }

    // 右操作数
    if (cond.is_rhs_val)
    {
        // 常量值
        if (cond.rhs_val.type == TYPE_INT)
        {
            result += std::to_string(cond.rhs_val.int_val);
        }
        else if (cond.rhs_val.type == TYPE_FLOAT)
        {
            result += std::to_string(cond.rhs_val.float_val);
        }
        else if (cond.rhs_val.type == TYPE_STRING)
        {
            result += "'" + std::string(cond.rhs_val.str_val) + "'";
        }
    }
    else
    {
        // 列名
        if (cond.rhs_col.tab_name.empty())
        {
            result += cond.rhs_col.col_name;
        }
        else
        {
            result += right_alias + "." + cond.rhs_col.col_name;
        }
    }

    return result;
}

std::string QlManager::get_plan_type_name(std::shared_ptr<Plan> plan)
{
    if (std::dynamic_pointer_cast<FilterPlan>(plan))
    {
        return "Filter";
    }
    else if (std::dynamic_pointer_cast<JoinPlan>(plan))
    {
        return "Join";
    }
    else if (std::dynamic_pointer_cast<ProjectionPlan>(plan))
    {
        return "Project";
    }
    else if (std::dynamic_pointer_cast<ScanPlan>(plan))
    {
        return "Scan";
    }
    else if (std::dynamic_pointer_cast<DMLPlan>(plan))
    {
        return "DML";
    }
    else
    {
        return "Unknown";
    }
}

std::string QlManager::get_tag_name(PlanTag tag)
{
    switch (tag)
    {
    case T_select:
        return "Select";
    case T_Insert:
        return "Insert";
    case T_Update:
        return "Update";
    case T_Delete:
        return "Delete";
    default:
        return "Unknown";
    }
}

std::set<std::string> QlManager::collect_table_names(std::shared_ptr<Plan> plan)
{
    std::set<std::string> table_names;

    if (auto x = std::dynamic_pointer_cast<ScanPlan>(plan))
    {
        table_names.insert(x->tab_name_);
    }
    else if (auto x = std::dynamic_pointer_cast<FilterPlan>(plan))
    {
        if (x->subplan_)
        {
            auto sub_tables = collect_table_names(x->subplan_);
            table_names.insert(sub_tables.begin(), sub_tables.end());
        }
    }
    else if (auto x = std::dynamic_pointer_cast<ProjectionPlan>(plan))
    {
        if (x->subplan_)
        {
            auto sub_tables = collect_table_names(x->subplan_);
            table_names.insert(sub_tables.begin(), sub_tables.end());
        }
    }
    else if (auto x = std::dynamic_pointer_cast<JoinPlan>(plan))
    {
        if (x->left_)
        {
            auto left_tables = collect_table_names(x->left_);
            table_names.insert(left_tables.begin(), left_tables.end());
        }
        if (x->right_)
        {
            auto right_tables = collect_table_names(x->right_);
            table_names.insert(right_tables.begin(), right_tables.end());
        }
    }
    else if (auto x = std::dynamic_pointer_cast<DMLPlan>(plan))
    {
        if (x->subplan_)
        {
            auto sub_tables = collect_table_names(x->subplan_);
            table_names.insert(sub_tables.begin(), sub_tables.end());
        }
    }

    return table_names;
}

std::string QlManager::aggregation_type_to_string(ast::AggregationType aggr_type)
{
    switch (aggr_type)
    {
    case ast::AggregationType::NO_AGGR:
        return "NO_AGGR";
    case ast::AggregationType::AGGR_TYPE_COUNT:
        return "COUNT";
    case ast::AggregationType::AGGR_TYPE_MAX:
        return "MAX";
    case ast::AggregationType::AGGR_TYPE_MIN:
        return "MIN";
    case ast::AggregationType::AGGR_TYPE_SUM:
        return "SUM";
    case ast::AggregationType::AGGR_TYPE_AVG:
        return "AVG";
    default:
        return "UNKNOWN_AGGR_TYPE";
    }
}