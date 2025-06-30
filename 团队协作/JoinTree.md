# JoinTree 实现日志

## 1. 词法分析扩展

### /root/sqldb/db/src/parser/lex.l
添加JOIN相关的token识别：

```lex
// ...existing code...
"JOIN" {return JOIN;}
"LEFT"      { return LEFT; }
"RIGHT"     { return RIGHT; }  
"INNER"     { return INNER; }
"ON"        { return ON; }
// ...existing code...
```

### /root/sqldb/db/src/parser/lex.yy.cpp
生成的词法分析器文件，自动处理上述token。

## 2. 语法分析扩展

### /root/sqldb/db/src/parser/yacc.y
定义JOIN语法结构：

```yacc
// ...existing code...
%type<sv_join_expr> joinExpr
%type<sv_node> fromClause tableSource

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

joinExpr:
    tableSource JOIN tbName_alias ON condition 
    {
        std::vector<std::shared_ptr<BinaryExpr>> on_conds = { $5 };
        $$ = std::make_shared<JoinExpr>(
            $1, std::static_pointer_cast<TreeNode>($3), on_conds, INNER_JOIN
        );
    }
// ...existing code...
```

## 3. AST节点定义

### /root/sqldb/db/src/parser/ast.h
添加实现实现语法解析

```cpp
// ...existing code...
struct JoinExpr : public TreeNode {
    std::shared_ptr<TreeNode> left;   // 可以是 TableRef 或另一个 JoinExpr
    std::shared_ptr<TreeNode> right;  // 可以是 TableRef 或另一个 JoinExpr
    std::vector<std::shared_ptr<BinaryExpr>> on_conds;  // ON 条件
    JoinType type;
};

struct SelectStmt : public TreeNode {
    std::shared_ptr<TreeNode> from_clause;  // 可以是单个 TableRef 或 JoinExpr
    std::vector<std::shared_ptr<JoinExpr>> jointree;
    // ...existing code...
};
// ...existing code...
```

## 4. 查询优化器扩展

### /root/sqldb/db/src/optimizer/planner.cpp
在这个函数实现转换
==在这里预留了实现SEMIJOIN的接口==

```cpp
// ...existing code...
std::shared_ptr<Plan> Planner::make_one_rel(std::shared_ptr<Query> query) {
    // ...existing code...
    
    if (!query->jointree.empty()) {
        return build_join_plan_from_ast(query, table_scan_executors);
    }
    return build_join_plan_from_where(query, table_scan_executors);
}

std::shared_ptr<Plan> Planner::build_join_plan_from_ast(std::shared_ptr<Query> query, 
                                                       std::vector<std::shared_ptr<Plan>>& table_plans) {
    // 创建表名到 Plan 的映射
    std::map<std::string, std::shared_ptr<Plan>> table_map;
    for (size_t i = 0; i < query->tables.size(); i++) {
        table_map[query->tables[i]] = table_plans[i];
        if (!query->alias[i].empty() && query->alias[i] != query->tables[i]) {
            table_map[query->alias[i]] = table_plans[i];
        }
    }
    
    return convert_join_expr_to_plan(query->jointree[0], table_map, query);
}
// ...existing code...
```

## 5. 执行计划定义

### /root/sqldb/db/src/optimizer/plan.h
重新调整了JOIN执行计划结构：

```cpp
// ...existing code...
class JoinPlan : public Plan
{
    public:
        JoinPlan(PlanTag tag, std::shared_ptr<Plan> left, std::shared_ptr<Plan> right, std::vector<Condition> conds,std::vector<std::string> tbName,std::vector<std::string> alias)
        {
            Plan::tag = tag;
            left_ = std::move(left);
            right_ = std::move(right);
            conds_ = std::move(conds);
            type = INNER_JOIN;

            tbName_=std::move(tbName);
            alias_ = std::move(alias);
        }
        
        std::shared_ptr<Plan> left_;
        std::shared_ptr<Plan> right_;
        std::vector<Condition> conds_;
        JoinType type;
        std::vector<std::string> alias_;
        std::vector<std::string> tbName_;
};
// ...existing code...
```

## 7. Portal转换

### /root/sqldb/db/src/portal.h
执行计划到执行器的转换：

```cpp
// ...existing code...
std::unique_ptr<AbstractExecutor> convert_plan_executor(std::shared_ptr<Plan> plan, Context *context) {
    // ...existing code...
    else if (auto x = std::dynamic_pointer_cast<JoinPlan>(plan)) {
        std::unique_ptr<AbstractExecutor> left = convert_plan_executor(x->left_, context);
        std::unique_ptr<AbstractExecutor> right = convert_plan_executor(x->right_, context);
        std::unique_ptr<AbstractExecutor> join = std::make_unique<NestedLoopJoinExecutor>(
            std::move(left), std::move(right), std::move(x->conds_));
        return join;
    }
    // ...existing code...
}
```

## 8. EXPLAIN支持

### /root/sqldb/db/src/execution/execution_manager.cpp
查询计划输出：

```cpp
// ...existing code...
std::string QlManager::get_plan_string(std::shared_ptr<Plan> plan, int depth) {
    // ...existing code...
    else if (auto x = std::dynamic_pointer_cast<JoinPlan>(plan)) {
        result += indent + "Join(tables=[...],condition=[...])\\n";
        if (x->left_) {
            result += get_plan_string(x->left_, depth + 1);
        }
        if (x->right_) {
            result += get_plan_string(x->right_, depth + 1);
        }
    }
    // ...existing code...
}
```
