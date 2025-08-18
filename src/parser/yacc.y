%{
#include "ast.h"
#include "yacc.tab.h"
#include "errors.h"
#include <iostream>
#include <memory>
#include <string>
#include <fstream>
int yylex(YYSTYPE *yylval, YYLTYPE *yylloc);

void yyerror(YYLTYPE *locp, const char* s) {
    std::cerr << "Parser Error at line " << locp->first_line << " column " << locp->first_column << ": " << s << std::endl;
    std::fstream outfile;
    outfile.open("output.txt", std::ios::out | std::ios::app);
    outfile << "failure\n";
    outfile.close();
}

using namespace ast;
%}

%union {
    std::string* sv_str;
    int sv_int;
    float sv_float;
    bool sv_bool;
    std::shared_ptr<ast::Node> sv_node;
    std::shared_ptr<ast::Field> sv_field;
    std::vector<std::shared_ptr<ast::Field>>* sv_fields;
    std::shared_ptr<ast::TypeLen> sv_type_len;
    int sv_comp_op;
    std::shared_ptr<ast::Expr> sv_expr;
    std::shared_ptr<ast::Value> sv_val;
    std::vector<std::shared_ptr<ast::Value>>* sv_vals;
    std::vector<std::string>* sv_strs;
    //别名
    std::shared_ptr<ast::TableRef> sv_table_ref;
    std::vector<std::shared_ptr<ast::TableRef>>* sv_table_refs;
    // 聚合函数类型
    int sv_aggr_type;  // 用于聚合函数类型的标识符
    //JOIN expr
    std::shared_ptr<ast::JoinExpr> sv_join_expr;

    std::shared_ptr<ast::Col> sv_col;
    std::vector<std::shared_ptr<ast::Col>>* sv_cols;
    std::shared_ptr<ast::SetClause> sv_set_clause;
    std::vector<std::shared_ptr<ast::SetClause>>* sv_set_clauses;
    std::shared_ptr<ast::BinaryExpr> sv_cond;
    std::vector<std::shared_ptr<ast::BinaryExpr>>* sv_conds;
    std::shared_ptr<ast::OrderBy> sv_orderby;
    std::vector<std::shared_ptr<ast::OrderBy>>* sv_orderby_list;
    std::shared_ptr<ast::GroupBy> sv_groupby;
    int sv_orderby_dir;
    int sv_setKnobType;
}

// request a pure (reentrant) parser
%define api.pure full
// enable location in error handler
%locations
// enable verbose syntax error message
%define parse.error verbose

// keywords
%token SHOW TABLES CREATE TABLE DROP DESC INSERT INTO VALUES DELETE FROM ASC ORDER GROUP BY AS ON LEFT RIGHT INNER SEMI HAVING LIMIT STATIC_CHECKPOINT LOAD OUTPUT_FILE OFF ANTI
WHERE UPDATE SET SELECT INT CHAR FLOAT TIMESTAMP DATETIME DATE TIME YEAR INDEX AND JOIN EXIT HELP TXN_BEGIN TXN_COMMIT TXN_ABORT TXN_ROLLBACK ORDER_BY ENABLE_NESTLOOP ENABLE_SORTMERGE EXPLAIN MAX MIN SUM COUNT AVG BETWEEN
// non-keywords
%token LEQ NEQ GEQ T_EOF 

// type-specific tokens
%token <sv_str> IDENTIFIER VALUE_STRING PATH
%token <sv_int> VALUE_INT
%token <sv_float> VALUE_FLOAT
%token <sv_bool> VALUE_BOOL


// specify types for non-terminal symbol
// 一些变量的类型，对应ast.h里面
%type <sv_node> stmt dbStmt ddl dml txnStmt setStmt
%type <sv_field> field
%type <sv_fields> fieldList
%type <sv_type_len> type
%type <sv_comp_op> op
%type <sv_expr> expr
%type <sv_val> value
%type <sv_vals> valueList
%type <sv_str> tbName colName fileName
%type <sv_strs>  colNameList
//别名
%type <sv_table_ref> tbName_alias
/* %type <sv_table_refs> tableList */

%type <sv_col> col
%type <sv_cols> colList selector
%type <sv_set_clause> setClause
%type <sv_set_clauses> setClauses
%type <sv_cond> condition
%type <sv_conds> whereClause optWhereClause optJoinonClause
%type <sv_orderby_list>  order_clause opt_order_clause
%type <sv_int> opt_limit
%type <sv_orderby_dir> opt_asc_desc
%type <sv_groupby>  opt_group_clause
%type <sv_setKnobType> set_knob_type

// 聚合函数类型
%type <sv_aggr_type> opt_aggregate

%type<sv_join_expr> joinExpr
%type<sv_node> fromClause tableSource

// 优先级声明，+ - 低于 * /
%left '+' '-'
%left '*' '/'

%%
start:
        stmt ';'
    {
        parse_tree = $1;
        YYACCEPT;
    }
    |   HELP
    {
        parse_tree = std::make_shared<Help>();
        YYACCEPT;
    }
    |   EXIT
    {
        parse_tree = nullptr;
        YYACCEPT;
    }
    |   T_EOF
    {
        parse_tree = nullptr;
        YYACCEPT;
    }
    |   SET OUTPUT_FILE OFF
    {
        parse_tree = std::make_shared<SetOutputFile>();
        YYACCEPT;
    }
    ;

stmt:
        dbStmt
    |   ddl
    |   dml
    |   txnStmt
    |   setStmt
    |   EXPLAIN dml
    {
        $$ = std::make_shared<ExplainStmt>($2);
    }
    ;

txnStmt:
        TXN_BEGIN
    {
        $$ = std::make_shared<TxnBegin>();
    }
    |   TXN_COMMIT
    {
        $$ = std::make_shared<TxnCommit>();
    }
    |   TXN_ABORT
    {
        $$ = std::make_shared<TxnAbort>();
    }
    |   CREATE STATIC_CHECKPOINT
    {
        $$ = std::make_shared<TxnStaticCheckpoint>();
    }
    | TXN_ROLLBACK
    {
        $$ = std::make_shared<TxnRollback>();
    }
    ;

dbStmt:
        SHOW TABLES
    {
        $$ = std::make_shared<ShowTables>();
    }
    |   SHOW INDEX FROM tbName
    {
        $$ = std::make_shared<ShowIndex>($4);
    }
    |   LOAD fileName INTO tbName
    {
        $$ = std::make_shared<LoadStmt>($2, $4);
    }
    ;

setStmt:
        SET set_knob_type '=' VALUE_BOOL
    {
        $$ = std::make_shared<SetStmt>($2, $4);
    }
    ;

ddl:
        CREATE TABLE tbName '(' fieldList ')'
    {
        $$ = std::make_shared<CreateTable>($3, $5);
    }
    |   DROP TABLE tbName
    {
        $$ = std::make_shared<DropTable>($3);
    }
    |   DESC tbName
    {
        $$ = std::make_shared<DescTable>($2);
    }
    |   CREATE INDEX tbName '(' colNameList ')'
    {
        $$ = std::make_shared<CreateIndex>($3, $5);
    }
    |   DROP INDEX tbName '(' colNameList ')'
    {
        $$ = std::make_shared<DropIndex>($3, $5);
    }
    ;

dml:
        INSERT INTO tbName_alias VALUES '(' valueList ')'
    {
        $$ = std::make_shared<InsertStmt>($3, $6);
    }
    |   DELETE FROM tbName_alias optWhereClause
    {
        $$ = std::make_shared<DeleteStmt>($3, $4);
    }
    |   UPDATE tbName_alias SET setClauses optWhereClause
    {
        $$ = std::make_shared<UpdateStmt>($2, $4, $5);
    }
    |   SELECT selector FROM fromClause optWhereClause opt_group_clause opt_order_clause opt_limit
    {
        $$ = std::make_shared<SelectStmt>($2, $4, $5, $7, $6, $8, 1);
    }
    |   SELECT selector FROM fromClause optWhereClause opt_group_clause opt_order_clause
    {
        $$ = std::make_shared<SelectStmt>($2, $4, $5, $7, $6);
    }
    ;

fromClause: 
        tableSource 
    {
        $$ = $1;
    }
tableSource:
      tbName_alias 
      {
          $$ = std::static_pointer_cast<TreeNode>($1);
      }
    | joinExpr 
      {
          $$ = std::static_pointer_cast<TreeNode>($1);
      }
    ;

joinExpr:
    tableSource JOIN tbName_alias 
        {
        // 没有 ON 条件的 JOIN，创建空的条件列表
            std::vector<std::shared_ptr<BinaryExpr>> empty_conds;
            $$ = std::make_shared<JoinExpr>($1, std::static_pointer_cast<TreeNode>($3), empty_conds, INNER_JOIN);
        } 
    | tableSource ',' tbName_alias 
        {
        // 逗号分隔的表也是一种隐式的笛卡尔积连接，没有 ON 条件
            std::vector<std::shared_ptr<BinaryExpr>> empty_conds;
            $$ = std::make_shared<JoinExpr>($1, std::static_pointer_cast<TreeNode>($3), empty_conds, INNER_JOIN);
        }
    |  tableSource JOIN tbName_alias ON condition 
      {
          std::vector<std::shared_ptr<BinaryExpr>> on_conds = { $5 };
          $$ = std::make_shared<JoinExpr>(
              $1, std::static_pointer_cast<TreeNode>($3), on_conds, INNER_JOIN
          );
      }
    | tableSource LEFT JOIN tbName_alias ON condition 
      {
          std::vector<std::shared_ptr<BinaryExpr>> on_conds = { $6 };
          $$ = std::make_shared<JoinExpr>(
              $1, std::static_pointer_cast<TreeNode>($4), on_conds, LEFT_JOIN
          );
      }
    | tableSource RIGHT JOIN tbName_alias ON condition 
      {
          std::vector<std::shared_ptr<BinaryExpr>> on_conds = { $6 };
          $$ = std::make_shared<JoinExpr>(
              $1, std::static_pointer_cast<TreeNode>($4), on_conds, RIGHT_JOIN
          );
      }
    | tableSource INNER JOIN tbName_alias ON condition 
      {
          std::vector<std::shared_ptr<BinaryExpr>> on_conds = { $6 };
          $$ = std::make_shared<JoinExpr>(
              $1, std::static_pointer_cast<TreeNode>($4), on_conds, INNER_JOIN
          );
      }
    | tableSource SEMI JOIN tbName_alias ON condition 
    {
        std::vector<std::shared_ptr<BinaryExpr>> on_conds = { $6 };
        $$ = std::make_shared<JoinExpr>(
            $1, std::static_pointer_cast<TreeNode>($4), on_conds, SEMI_JOIN
        );
    }
    | tableSource ANTI JOIN tbName_alias ON condition
    {
        std::vector<std::shared_ptr<BinaryExpr>> on_conds = { $6 };
        $$ = std::make_shared<JoinExpr>(
            $1, std::static_pointer_cast<TreeNode>($4), on_conds, ANTI_JOIN
        );
    }

    // 支持多个 ON 条件（即 whereClause）
    | tableSource JOIN tbName_alias ON whereClause 
      {
          $$ = std::make_shared<JoinExpr>(
              $1, std::static_pointer_cast<TreeNode>($3), $5, INNER_JOIN
          );
      }
    | tableSource LEFT JOIN tbName_alias ON whereClause 
      {
          $$ = std::make_shared<JoinExpr>(
              $1, std::static_pointer_cast<TreeNode>($4), $6, LEFT_JOIN
          );
      }
    | tableSource RIGHT JOIN tbName_alias ON whereClause 
      {
          $$ = std::make_shared<JoinExpr>(
              $1, std::static_pointer_cast<TreeNode>($4), $6, RIGHT_JOIN
          );
      }
    | tableSource SEMI JOIN tbName_alias ON whereClause 
      {
          $$ = std::make_shared<JoinExpr>(
              $1, std::static_pointer_cast<TreeNode>($4), $6, SEMI_JOIN
          );
      }
    | tableSource SEMI JOIN tbName_alias ON whereClause 
    {
            $$ = std::make_shared<JoinExpr>(
              $1, std::static_pointer_cast<TreeNode>($4), $6, SEMI_JOIN
          );
    }
    ;



fieldList:
        field
    {
        $$ = std::vector<std::shared_ptr<Field>>{$1};
    }
    |   fieldList ',' field
    {
        $$.push_back($3);
    }
    ;

colNameList:
        colName
    {
        $$ = std::vector<std::string>{$1};
    }
    | colNameList ',' colName
    {
        $$.push_back($3);
    }
    ;

field:
        colName type
    {
        $$ = std::make_shared<ColDef>($1, $2);
    }
    ;

type:
        INT
    {
        $$ = std::make_shared<TypeLen>(SV_TYPE_INT, sizeof(int));
    }
    |   CHAR '(' VALUE_INT ')'
    {
        $$ = std::make_shared<TypeLen>(SV_TYPE_STRING, $3);
    }
    |   FLOAT
    {
        $$ = std::make_shared<TypeLen>(SV_TYPE_FLOAT, sizeof(float));
    }
    |   DATE
    {
        $$ = std::make_shared<TypeLen>(SV_TYPE_DATE, 10*sizeof(char));
    }
    
    |   TIMESTAMP
    {
        $$ = std::make_shared<TypeLen>(SV_TYPE_TIMESTAMP, 19*sizeof(char));
    }

    |   DATETIME
    {
        $$ = std::make_shared<TypeLen>(SV_TYPE_TIMESTAMP, 19*sizeof(char));
    }

    |   TIME
    {
        $$ = std::make_shared<TypeLen>(SV_TYPE_TIME, 8*sizeof(char));
    }

    |   YEAR
    {
        $$ = std::make_shared<TypeLen>(SV_TYPE_YEAR, 4*sizeof(char));
    }
    ;

valueList:
        value
    {
        $$ = std::vector<std::shared_ptr<Value>>{$1};
    }
    |   valueList ',' value
    {
        $$.push_back($3);
    }
    ;

value:
        '-' VALUE_INT
    {
        // 处理负数整数值
        $$ = std::make_shared<IntLit>(-1 * $2);
    }
    |   '-' VALUE_FLOAT
    {
        // 处理负数浮点数值
        $$ = std::make_shared<FloatLit>(-1 * $2);
    }
    |
        '+' VALUE_INT
    {
        // 处理负数整数值
        $$ = std::make_shared<IntLit>($2);
    }
    |   '+' VALUE_FLOAT
    {
        // 处理负数浮点数值
        $$ = std::make_shared<FloatLit>($2);
    }
    | 
        VALUE_INT
    {
        $$ = std::make_shared<IntLit>($1);
    }
    |   VALUE_FLOAT
    {
        $$ = std::make_shared<FloatLit>($1);
    }
    |   VALUE_STRING
    {
        $$ = std::make_shared<StringLit>($1);
    }
    |   VALUE_BOOL
    {
        $$ = std::make_shared<BoolLit>($1);
    }
    ;

condition:
        col op expr
    {
        $$ = std::make_shared<BinaryExpr>($1, $2, $3);
    }
    ;

optWhereClause:
        /* epsilon */ { /* ignore*/ }
    |   WHERE whereClause
    {
        $$ = $2;
    }
    ;
    
/* optJoinonClause:

    |   ON whereClause
    {
        $$ = $2;
    }
    ; 
*/

whereClause:
        condition 
    {
        $$ = std::vector<std::shared_ptr<BinaryExpr>>{$1};
    }
    |   whereClause AND condition
    {
        $$.push_back($3);
    }
    |   col BETWEEN expr AND expr
    {
        // 创建大于等于条件: col >= expr1
        auto ge_cond = std::make_shared<BinaryExpr>($1, SV_OP_GE, $3);
        // 创建小于等于条件: col <= expr2
        auto le_cond = std::make_shared<BinaryExpr>($1, SV_OP_LE, $5);
        
        $$ = std::vector<std::shared_ptr<BinaryExpr>>{ge_cond, le_cond};
    }
    |   whereClause AND col BETWEEN expr AND expr
    {
        // 创建大于等于条件: col >= expr1
        auto ge_cond = std::make_shared<BinaryExpr>($3, SV_OP_GE, $5);
        // 创建小于等于条件: col <= expr2
        auto le_cond = std::make_shared<BinaryExpr>($3, SV_OP_LE, $7);
        
        $$.push_back(ge_cond);
        $$.push_back(le_cond);
    }
    ;

col:
        opt_aggregate '(' tbName '.' colName ')'
    {
        $$ = std::make_shared<Col>($3, $5);
        $$->aggr_type = $1;
    }
    |
        opt_aggregate '(' colName ')'
    {
        $$ = std::make_shared<Col>("", $3);
        $$->aggr_type = $1;
    }
    |
        opt_aggregate '(' '*' ')'
    {
        $$ = std::make_shared<Col>("", "*");
        $$->aggr_type = $1;
    }
    |
        tbName '.' colName
    {
        $$ = std::make_shared<Col>($1, $3);
    }
    |   colName
    {
        $$ = std::make_shared<Col>("", $1);
    }
    | opt_aggregate '(' VALUE_INT ')'
    {
        // 如果聚合类型是 COUNT，且参数是数字，则视为 count(*)
        if ($1 == AGGR_TYPE_COUNT) {
            $$ = std::make_shared<Col>("", "*");
            $$->aggr_type = $1;
        } else {
            // 其它聚合函数如 sum(1) 仍然按原样处理
            $$ = std::make_shared<Col>("", std::to_string($3));
            $$->aggr_type = $1;
        }
    }
    | opt_aggregate '(' '+' VALUE_INT ')'
    {
        // 如果聚合类型是 COUNT，且参数是数字，则视为 count(*)
        if ($1 == AGGR_TYPE_COUNT) {
            $$ = std::make_shared<Col>("", "*");
            $$->aggr_type = $1;
        } else {
            // 其它聚合函数如 sum(1) 仍然按原样处理
            $$ = std::make_shared<Col>("", std::to_string($4));
            $$->aggr_type = $1;
        }
    }
    | opt_aggregate '(' '-' VALUE_INT ')'
    {
        // 如果聚合类型是 COUNT，且参数是数字，则视为 count(*)
        if ($1 == AGGR_TYPE_COUNT) {
            $$ = std::make_shared<Col>("", "*");
            $$->aggr_type = $1;
        } else {
            // 其它聚合函数如 sum(1) 仍然按原样处理
            $$ = std::make_shared<Col>("", std::to_string($4));
            $$->aggr_type = $1;
        }
    }
    ;
    // 支持投影列的别名
colList:
        col AS IDENTIFIER
    {
        $1->alias = $3;
        $$ = std::vector<std::shared_ptr<Col>>{$1};
    }
    |
        col IDENTIFIER
    {
        $1->alias = $2;
        $$ = std::vector<std::shared_ptr<Col>>{$1};
    }
    |
        col
    {
        $$ = std::vector<std::shared_ptr<Col>>{$1};
    }
    |   colList ',' col AS IDENTIFIER
    {
        $3->alias = $5;
        $$.push_back($3);
    }
    |   colList ',' col IDENTIFIER
    {
        $3->alias = $4;
        $$.push_back($3);
    }
    |   colList ',' col
    {
        $$.push_back($3);
    }
    ;

op:
        '='
    {
        $$ = SV_OP_EQ;
    }
    |   '<'
    {
        $$ = SV_OP_LT;
    }
    |   '>'
    {
        $$ = SV_OP_GT;
    }
    |   NEQ
    {
        $$ = SV_OP_NE;
    }
    |   LEQ
    {
        $$ = SV_OP_LE;
    }
    |   GEQ
    {
        $$ = SV_OP_GE;
    }
    ;

expr:
    expr '+' expr
    {
        $$ = std::make_shared<BinaryArithExpr>($1, ARITH_OP_ADD, $3);
    }
    | expr '-' expr
    {
        $$ = std::make_shared<BinaryArithExpr>($1, ARITH_OP_SUB, $3);
    }
    | expr '*' expr
    {
        $$ = std::make_shared<BinaryArithExpr>($1, ARITH_OP_MUL, $3);
    }
    | expr '/' expr
    {
        $$ = std::make_shared<BinaryArithExpr>($1, ARITH_OP_DIV, $3);
    }
    | value
    {
        $$ = std::static_pointer_cast<Expr>($1);
    }
    | col
    {
        $$ = std::static_pointer_cast<Expr>($1);
    }

setClauses:
        setClause
    {
        $$ = std::vector<std::shared_ptr<SetClause>>{$1};
    }
    |   setClauses ',' setClause
    {
        $$.push_back($3);
    }
    ;

setClause:
        /* colName '=' value
    {
        $$ = std::make_shared<SetClause>($1, $3);
    }
    ; */
    colName '=' expr
    {
        $$ = std::make_shared<SetClause>($1, $3);
    }
    ;
    
selector:
        '*'
    {
        $$ = {};
    }
    |   colList
    ;

/* tableList:
        tbName_alias
    {
        $$ = std::vector<std::shared_ptr<ast::TableRef>>{$1};
    }
    |   tableList ',' tbName_alias
    {
        $$.push_back($3);
    }
    |   tableList JOIN tbName_alias
    {
        $$.push_back($3);
    }
    ; */

opt_order_clause:
    ORDER BY order_clause      
    { 
        $$ = $3; 
    }
    |   /* epsilon */ { /* ignore*/ }
    ;

order_clause:
      col  opt_asc_desc 
    { 
        auto order_by = std::make_shared<OrderBy>($1, $2);
        $$ = std::vector<std::shared_ptr<OrderBy>>{order_by};
    }
    |   order_clause ',' col opt_asc_desc
    {
        auto order_by = std::make_shared<OrderBy>($3, $4);
        $$.push_back(order_by);
    }
    ;   
    
opt_group_clause:
    HAVING whereClause
    { 
        auto group_by = std::make_shared<GroupBy>(std::vector<std::shared_ptr<Col>>{},$2);
        $$ = group_by;
    }
    |
    GROUP BY colList
    { 
        auto group_by = std::make_shared<GroupBy>($3);
        $$ = group_by;
    }
    | GROUP BY colList HAVING whereClause
    {
        auto group_by = std::make_shared<GroupBy>($3, $5);
        $$ = group_by;
    }
    |   /* epsilon */ { /* ignore*/ }
    ;

opt_asc_desc:
    ASC          
    { 
        $$ = OrderBy_ASC;     
    }
    |  DESC      
    {
        $$ = OrderBy_DESC;    
    }
    |       
    {
        $$ = OrderBy_DEFAULT; 
    }
    ;    

opt_limit:
    LIMIT VALUE_INT
    {
        $$ = $2;
    }
    |
    LIMIT '+' VALUE_INT
    {
        $$ = $3;
    }
    ;

set_knob_type:
    ENABLE_NESTLOOP { $$ = EnableNestLoop; }
    |   ENABLE_SORTMERGE { $$ = EnableSortMerge; }
    ;
// 聚合函数
opt_aggregate:
    /* empty */ { $$ = NO_AGGR; }
    | MAX { $$ = AGGR_TYPE_MAX; }
    | MIN { $$ = AGGR_TYPE_MIN; }
    | SUM { $$ = AGGR_TYPE_SUM; }
    | COUNT { $$ = AGGR_TYPE_COUNT; }
    | AVG { $$ = AGGR_TYPE_AVG; }

//表+别名
tbName_alias:
    tbName
    {
        $$ = std::make_shared<TableRef>($1, "");
    }
    |   tbName AS IDENTIFIER
    {
        $$ = std::make_shared<TableRef>($1, $3);
        // delete $3;  // 避免内存泄漏？？？为什么需要
    }
    | tbName IDENTIFIER  // 添加不带AS关键字的形式
    {
        $$ = std::make_shared<TableRef>($1, $2);
        // delete $2;  // 避免内存泄漏
    }
    ;
    
tbName: IDENTIFIER;
colName: IDENTIFIER;
fileName: PATH;
%%
