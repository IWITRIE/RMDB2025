/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison interface for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

#ifndef YY_YY_USERS_LINSHANGJIN_DB_SRC_PARSER_YACC_TAB_H_INCLUDED
# define YY_YY_USERS_LINSHANGJIN_DB_SRC_PARSER_YACC_TAB_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int yydebug;
#endif

/* Token kinds.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    YYEMPTY = -2,
    YYEOF = 0,                     /* "end of file"  */
    YYerror = 256,                 /* error  */
    YYUNDEF = 257,                 /* "invalid token"  */
    SHOW = 258,                    /* SHOW  */
    TABLES = 259,                  /* TABLES  */
    CREATE = 260,                  /* CREATE  */
    TABLE = 261,                   /* TABLE  */
    DROP = 262,                    /* DROP  */
    DESC = 263,                    /* DESC  */
    INSERT = 264,                  /* INSERT  */
    INTO = 265,                    /* INTO  */
    VALUES = 266,                  /* VALUES  */
    DELETE = 267,                  /* DELETE  */
    FROM = 268,                    /* FROM  */
    ASC = 269,                     /* ASC  */
    ORDER = 270,                   /* ORDER  */
    GROUP = 271,                   /* GROUP  */
    BY = 272,                      /* BY  */
    AS = 273,                      /* AS  */
    ON = 274,                      /* ON  */
    LEFT = 275,                    /* LEFT  */
    RIGHT = 276,                   /* RIGHT  */
    INNER = 277,                   /* INNER  */
    SEMI = 278,                    /* SEMI  */
    HAVING = 279,                  /* HAVING  */
    LIMIT = 280,                   /* LIMIT  */
    STATIC_CHECKPOINT = 281,       /* STATIC_CHECKPOINT  */
    LOAD = 282,                    /* LOAD  */
    OUTPUT_FILE = 283,             /* OUTPUT_FILE  */
    OFF = 284,                     /* OFF  */
    WHERE = 285,                   /* WHERE  */
    UPDATE = 286,                  /* UPDATE  */
    SET = 287,                     /* SET  */
    SELECT = 288,                  /* SELECT  */
    INT = 289,                     /* INT  */
    CHAR = 290,                    /* CHAR  */
    FLOAT = 291,                   /* FLOAT  */
    TIMESTAMP = 292,               /* TIMESTAMP  */
    DATETIME = 293,                /* DATETIME  */
    DATE = 294,                    /* DATE  */
    TIME = 295,                    /* TIME  */
    YEAR = 296,                    /* YEAR  */
    INDEX = 297,                   /* INDEX  */
    AND = 298,                     /* AND  */
    JOIN = 299,                    /* JOIN  */
    EXIT = 300,                    /* EXIT  */
    HELP = 301,                    /* HELP  */
    TXN_BEGIN = 302,               /* TXN_BEGIN  */
    TXN_COMMIT = 303,              /* TXN_COMMIT  */
    TXN_ABORT = 304,               /* TXN_ABORT  */
    TXN_ROLLBACK = 305,            /* TXN_ROLLBACK  */
    ORDER_BY = 306,                /* ORDER_BY  */
    ENABLE_NESTLOOP = 307,         /* ENABLE_NESTLOOP  */
    ENABLE_SORTMERGE = 308,        /* ENABLE_SORTMERGE  */
    EXPLAIN = 309,                 /* EXPLAIN  */
    MAX = 310,                     /* MAX  */
    MIN = 311,                     /* MIN  */
    SUM = 312,                     /* SUM  */
    COUNT = 313,                   /* COUNT  */
    AVG = 314,                     /* AVG  */
    BETWEEN = 315,                 /* BETWEEN  */
    LEQ = 316,                     /* LEQ  */
    NEQ = 317,                     /* NEQ  */
    GEQ = 318,                     /* GEQ  */
    T_EOF = 319,                   /* T_EOF  */
    IDENTIFIER = 320,              /* IDENTIFIER  */
    VALUE_STRING = 321,            /* VALUE_STRING  */
    PATH = 322,                    /* PATH  */
    VALUE_INT = 323,               /* VALUE_INT  */
    VALUE_FLOAT = 324,             /* VALUE_FLOAT  */
    VALUE_BOOL = 325               /* VALUE_BOOL  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 22 "/Users/linshangjin/db/src/parser/yacc.y"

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

#line 169 "/Users/linshangjin/db/src/parser/yacc.tab.h"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif

/* Location type.  */
#if ! defined YYLTYPE && ! defined YYLTYPE_IS_DECLARED
typedef struct YYLTYPE YYLTYPE;
struct YYLTYPE
{
  int first_line;
  int first_column;
  int last_line;
  int last_column;
};
# define YYLTYPE_IS_DECLARED 1
# define YYLTYPE_IS_TRIVIAL 1
#endif




int yyparse (void);


#endif /* !YY_YY_USERS_LINSHANGJIN_DB_SRC_PARSER_YACC_TAB_H_INCLUDED  */
