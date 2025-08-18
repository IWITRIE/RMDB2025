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

#include <vector>
#include <string>
#include <memory>
#include "errors.h"
#include <climits> // for std::numeric_limits

enum JoinType
{
    INNER_JOIN,
    LEFT_JOIN,
    RIGHT_JOIN,
    FULL_JOIN,
    SEMI_JOIN,
    ANTI_JOIN
};
namespace ast
{
    // 聚合函数枚举类型
    enum AggregationType
    {
        NO_AGGR,
        AGGR_TYPE_COUNT,
        AGGR_TYPE_MAX,
        AGGR_TYPE_MIN,
        AGGR_TYPE_SUM,
        AGGR_TYPE_AVG
    };

    enum SvType
    {
        SV_TYPE_INT,
        SV_TYPE_FLOAT,
        SV_TYPE_STRING,
        SV_TYPE_BOOL,
        SV_TYPE_TIMESTAMP,
        SV_TYPE_DATE,
        SV_TYPE_TIME,
        SV_TYPE_YEAR
    };

    enum SvCompOp
    {
        SV_OP_EQ,
        SV_OP_NE,
        SV_OP_LT,
        SV_OP_GT,
        SV_OP_LE,
        SV_OP_GE
    };
    
    //算术符号
    enum ArithOp
    {
        ARITH_OP_ADD,
        ARITH_OP_SUB,
        ARITH_OP_MUL,
        ARITH_OP_DIV
    };

    enum OrderByDir
    {
        OrderBy_DEFAULT,
        OrderBy_ASC,
        OrderBy_DESC
    };

    enum SetKnobType
    {
        EnableNestLoop,
        EnableSortMerge
    };

    // Base class for tree nodes
    struct TreeNode
    {
        virtual ~TreeNode() = default; // enable polymorphism
    };
    // HP:表引用结构体，包含表名和别名
    struct TableRef : public TreeNode
    {
        std::string tab_name;
        std::string alias; // 别名，为空表示没有使用别名

        TableRef(std::string tab_name_, std::string alias_ = "") : tab_name(std::move(tab_name_)), alias(std::move(alias_)) {}
    };

    struct Help : public TreeNode
    {
    };

    struct SetOutputFile : public TreeNode
    {
    };

    struct ShowTables : public TreeNode
    {
    };

    struct TxnBegin : public TreeNode
    {
    };

    struct TxnCommit : public TreeNode
    {
    };

    struct TxnAbort : public TreeNode
    {
    };

    struct TxnStaticCheckpoint : public TreeNode
    {
    };

    struct TxnRollback : public TreeNode
    {
    };

    struct TypeLen : public TreeNode
    {
        SvType type;
        int len;

        TypeLen(SvType type_, int len_) : type(type_), len(len_) {}
    };

    struct Field : public TreeNode
    {
    };

    struct ColDef : public Field
    {
        std::string col_name;
        std::shared_ptr<TypeLen> type_len;

        ColDef(std::string col_name_, std::shared_ptr<TypeLen> type_len_) : col_name(std::move(col_name_)), type_len(std::move(type_len_)) {}
    };

    struct CreateTable : public TreeNode
    {
        std::string tab_name;
        std::vector<std::shared_ptr<Field>> fields;

        CreateTable(std::string tab_name_, std::vector<std::shared_ptr<Field>> fields_) : tab_name(std::move(tab_name_)), fields(std::move(fields_)) {}
    };

    struct DropTable : public TreeNode
    {
        std::string tab_name;

        DropTable(std::string tab_name_) : tab_name(std::move(tab_name_)) {}
    };

    struct DescTable : public TreeNode
    {
        std::string tab_name;

        DescTable(std::string tab_name_) : tab_name(std::move(tab_name_)) {}
    };

    struct CreateIndex : public TreeNode
    {
        std::string tab_name;
        std::vector<std::string> col_names;

        CreateIndex(std::string tab_name_, std::vector<std::string> col_names_) : tab_name(std::move(tab_name_)), col_names(std::move(col_names_)) {}
    };

    struct DropIndex : public TreeNode
    {
        std::string tab_name;
        std::vector<std::string> col_names;

        DropIndex(std::string tab_name_, std::vector<std::string> col_names_) : tab_name(std::move(tab_name_)), col_names(std::move(col_names_)) {}
    };
    struct ShowIndex : public TreeNode
    {
        std::string tab_name;

        ShowIndex(std::string tab_name_) : tab_name(std::move(tab_name_)) {}
    };

    struct LoadStmt : public TreeNode
    {
        std::string file_name;
        std::string tab_name;

        LoadStmt(std::string file_name_, std::string tab_name_) : file_name(std::move(file_name_)), tab_name(std::move(tab_name_)) {}
    };

    struct Expr : public TreeNode
    {
    };

    struct Value : public Expr
    {
    };

    struct IntLit : public Value
    {
        int val;

        IntLit(int val_) : val(val_) {}
    };

    struct FloatLit : public Value
    {
        float val;

        FloatLit(float val_) : val(val_) {}
    };

    struct StringLit : public Value
    {
        std::string val;

        StringLit(std::string val_) : val(std::move(val_)) {}
    };

    struct BoolLit : public Value
    {
        bool val;

        BoolLit(bool val_) : val(val_) {}
    };

    struct Col : public Expr
    {
        std::string tab_name;
        // HP：这里col_name可能是“*”，表示聚合函数count的情况
        std::string col_name;
        AggregationType aggr_type = NO_AGGR; // 聚合函数类型，默认为无聚合
        std::string alias;                   // 投影列的别名，如果没有则为空

        Col(std::string tab_name_, std::string col_name_) : tab_name(std::move(tab_name_)), col_name(std::move(col_name_))
        {
            alias = "";
        }
    };
    //算术式
    struct BinaryArithExpr : public Expr
    {
        std::shared_ptr<Expr> lhs; // 左操作数
        ArithOp op;                // 算术运算符
        std::shared_ptr<Expr> rhs; // 右操作数

        BinaryArithExpr(std::shared_ptr<Expr> lhs_, ArithOp op_, std::shared_ptr<Expr> rhs_) : lhs(std::move(lhs_)), op(op_), rhs(std::move(rhs_)) {}
    };

    struct SetClause : public TreeNode
    {
        std::string col_name;
        std::shared_ptr<Expr> expr;

        SetClause(std::string col_name_, std::shared_ptr<Expr> expr_) : col_name(std::move(col_name_)), expr(std::move(expr_)) {}
    };

    struct BinaryExpr : public TreeNode
    {
        std::shared_ptr<Col> lhs;
        SvCompOp op;
        std::shared_ptr<Expr> rhs;

        BinaryExpr(std::shared_ptr<Col> lhs_, SvCompOp op_, std::shared_ptr<Expr> rhs_) : lhs(std::move(lhs_)), op(op_), rhs(std::move(rhs_)) {}
    };
    
    

    struct OrderBy : public TreeNode
    {
        std::shared_ptr<Col> col;
        // 排序类型
        OrderByDir orderby_dir;
        
        OrderBy(std::shared_ptr<Col> col_, OrderByDir orderby_dir_) : col(std::move(col_)), orderby_dir(std::move(orderby_dir_)) {}
    };

    struct GroupBy : public TreeNode
    {
        std::vector<std::shared_ptr<Col>> cols;         // 分类的组
        std::vector<std::shared_ptr<BinaryExpr>> conds; // having条件
        GroupBy(std::vector<std::shared_ptr<Col>> cols_) : cols(std::move(cols_))
        {
            conds.clear();
        }
        GroupBy(std::vector<std::shared_ptr<Col>> cols_, std::vector<std::shared_ptr<BinaryExpr>> conds_) : cols(std::move(cols_)), conds(std::move(conds_)) {}
    };

    struct InsertStmt : public TreeNode
    {
        std::shared_ptr<TableRef> table_ref; // HP: 使用TableRef来存储表名和别名
        std::string tab_name;
        std::string alias;

        std::vector<std::shared_ptr<Value>> vals;

        InsertStmt(std::shared_ptr<TableRef> table_ref_, std::vector<std::shared_ptr<Value>> vals_) : table_ref(std::move(table_ref_)), vals(std::move(vals_))
        {
            tab_name = table_ref->tab_name;
            if (table_ref->alias.empty())
            {
                alias = tab_name; // 如果没有别名，则使用表名作为别名
            }
            else
            {
                alias = table_ref->alias; // 如果没有别名，则alias为空
            }
        }
    };

    struct DeleteStmt : public TreeNode
    {
        std::shared_ptr<TableRef> table_ref; // HP: 使用TableRef来存储表名和别名
        std::string tab_name;
        std::string alias;
        std::vector<std::shared_ptr<BinaryExpr>> conds;

        DeleteStmt(std::shared_ptr<TableRef> table_ref_, std::vector<std::shared_ptr<BinaryExpr>> conds_) : table_ref(std::move(table_ref_)), conds(std::move(conds_))
        {
            tab_name = table_ref->tab_name;
            if (table_ref->alias.empty())
            {
                alias = tab_name; // 如果没有别名，则使用表名作为别名
            }
            else
            {
                alias = table_ref->alias; // 如果没有别名，则alias为空
            }
        }
    };

    struct UpdateStmt : public TreeNode
    {
        std::shared_ptr<TableRef> table_ref; // HP: 使用TableRef来存储表名和别名
        std::string tab_name;
        std::string alias;
        // set的位置
        std::vector<std::shared_ptr<SetClause>> set_clauses;
        // where
        std::vector<std::shared_ptr<BinaryExpr>> conds;

        UpdateStmt(std::shared_ptr<TableRef> table_ref_,
                   std::vector<std::shared_ptr<SetClause>> set_clauses_,
                   std::vector<std::shared_ptr<BinaryExpr>> conds_) : table_ref(std::move(table_ref_)), set_clauses(std::move(set_clauses_)), conds(std::move(conds_))
        {
            tab_name = table_ref->tab_name;
            if (table_ref->alias.empty())
            {
                alias = tab_name; // 如果没有别名，则使用表名作为别名
            }
            else
            {
                alias = table_ref->alias; // 如果没有别名，则alias为空
            }
        }
    };
    /**
     * HQZ: 这里对JoinExpr 进行修改，使其支持递归处理
     */
    struct JoinExpr : public TreeNode
    {
        std::shared_ptr<TreeNode> left;                    // 可以是 TableRef 或另一个 JoinExpr
        std::shared_ptr<TreeNode> right;                   // 可以是 TableRef 或另一个 JoinExpr
        std::vector<std::shared_ptr<BinaryExpr>> on_conds; // ON 条件
        JoinType type;

        JoinExpr(std::shared_ptr<TreeNode> left_, std::shared_ptr<TreeNode> right_,
                 std::vector<std::shared_ptr<BinaryExpr>> on_conds_, JoinType type_) : left(std::move(left_)), right(std::move(right_)),
                                                                                       on_conds(std::move(on_conds_)), type(type_) {}
    };

    /**
     * HQZ: 在这里添加一个结构保存加入的表
     */

    struct SelectStmt : public TreeNode
    {
        std::vector<std::shared_ptr<Col>> cols;
        /**
         * HQZ: 添加 FROM table
         */
        std::shared_ptr<TreeNode> from_clause;                    // 可以是单个 TableRef 或 JoinExpr
        std::vector<std::shared_ptr<TableRef>> tbName_alias_List; // HP: 添加一个字段来存储所有的表名和别名
        std::vector<std::string> tabs;
        /**
         * HP:添加表的别名
         */
        std::vector<std::string> alias;
        std::vector<std::shared_ptr<BinaryExpr>> conds;
        std::vector<std::shared_ptr<JoinExpr>> jointree;
        std::vector<std::shared_ptr<BinaryExpr>> join_conds;

        std::shared_ptr<GroupBy> group;

        bool has_sort;
        std::vector<std::shared_ptr<OrderBy>> orders; // 可以有多个 ORDER BY 条件
        
        int limit = -1; // 默认没有限制行数，-1表示无限制
        bool has_limit;

        SelectStmt(std::vector<std::shared_ptr<Col>> cols_,
                   std::shared_ptr<TreeNode> from_clause_,
                   std::vector<std::shared_ptr<BinaryExpr>> conds_,
                   std::vector<std::shared_ptr<OrderBy>> orders_,
                   std::shared_ptr<GroupBy> group_, int limit_ = -1,int has_limit_ = 0) : cols(std::move(cols_)),
                                                      from_clause(std::move(from_clause_)),
                                                      conds(std::move(conds_)),
                                                      group(std::move(group_)),
                                                      orders(std::move(orders_))
                                                          
        {
            limit = limit_;
            has_limit =has_limit_;  
            has_sort = !orders.empty(); // 如果有 ORDER BY 条件，则 has_sort 为 true
            extractTablesFromClause();
        }
        void extractTablesFromClause()
        {
            extractTablesRecursive(from_clause);
        }
        void extractTablesRecursive(std::shared_ptr<TreeNode> node)
        {
            if (auto table_ref = std::dynamic_pointer_cast<TableRef>(node))
            {
                // 单表情况，叶节点
                tbName_alias_List.push_back(table_ref);
                tabs.push_back(table_ref->tab_name);
                if (!table_ref->alias.empty())
                {
                    alias.push_back(table_ref->alias);
                }
                else
                {
                    alias.push_back(table_ref->tab_name); // 如果没有别名，则使用表名作为别名
                }
            }
            else if (auto join_expr = std::dynamic_pointer_cast<JoinExpr>(node))
            {
                // JOIN 情况，递归处理左右子树
                jointree.push_back(join_expr);
                join_conds.insert(join_conds.end(), join_expr->on_conds.begin(), join_expr->on_conds.end());
                extractTablesRecursive(join_expr->left);
                extractTablesRecursive(join_expr->right);
            }
        }
    };

    /**
     * HQZ: 添加的EXPLAIN 的相应的类
     */
    struct ExplainStmt : public TreeNode
    {
        std::shared_ptr<TreeNode> stmt;
        ExplainStmt(std::shared_ptr<TreeNode> s) : stmt(std::move(s)) {}
    };

    // set enable_nestloop
    struct SetStmt : public TreeNode
    {
        SetKnobType set_knob_type_;
        bool bool_val_;

        SetStmt(SetKnobType &type, bool bool_value) : set_knob_type_(type), bool_val_(bool_value) {}
    };

    // Semantic value

    struct SemValue
    {
        int sv_int;
        float sv_float;
        std::string sv_str;
        bool sv_bool;
        OrderByDir sv_orderby_dir;
        std::vector<std::string> sv_strs;
        /**
         * HP: 添加一个结构体来存储别名
         */
        std::shared_ptr<TableRef> sv_table_ref; // 添加这行
        std::vector<std::shared_ptr<TableRef>> sv_table_refs;

        std::shared_ptr<TreeNode> sv_node;

        // 聚合函数
        AggregationType sv_aggr_type;

        /**
         * HQZ: 添加JOINEXPR的支持
         */
        std::shared_ptr<JoinExpr> sv_join_expr; // 添加 JoinExpr 支持

        SvCompOp sv_comp_op;

        std::shared_ptr<TypeLen> sv_type_len;

        std::shared_ptr<Field> sv_field;
        std::vector<std::shared_ptr<Field>> sv_fields;

        std::shared_ptr<Expr> sv_expr;

        std::shared_ptr<Value> sv_val;
        std::vector<std::shared_ptr<Value>> sv_vals;

        std::shared_ptr<Col> sv_col;
        std::vector<std::shared_ptr<Col>> sv_cols;

        std::shared_ptr<SetClause> sv_set_clause;
        std::vector<std::shared_ptr<SetClause>> sv_set_clauses;

        std::shared_ptr<BinaryExpr> sv_cond;
        std::vector<std::shared_ptr<BinaryExpr>> sv_conds;

        std::shared_ptr<OrderBy> sv_orderby;
        std::vector<std::shared_ptr<OrderBy>> sv_orderby_list;

        std::shared_ptr<GroupBy> sv_groupby;

        SetKnobType sv_setKnobType;
    };

    extern std::shared_ptr<ast::TreeNode> parse_tree;

}

#define YYSTYPE ast::SemValue
