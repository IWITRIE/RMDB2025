/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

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

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 2

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 1 "/Users/linshangjin/db/src/parser/yacc.y"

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

#line 92 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "yacc.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_SHOW = 3,                       /* SHOW  */
  YYSYMBOL_TABLES = 4,                     /* TABLES  */
  YYSYMBOL_CREATE = 5,                     /* CREATE  */
  YYSYMBOL_TABLE = 6,                      /* TABLE  */
  YYSYMBOL_DROP = 7,                       /* DROP  */
  YYSYMBOL_DESC = 8,                       /* DESC  */
  YYSYMBOL_INSERT = 9,                     /* INSERT  */
  YYSYMBOL_INTO = 10,                      /* INTO  */
  YYSYMBOL_VALUES = 11,                    /* VALUES  */
  YYSYMBOL_DELETE = 12,                    /* DELETE  */
  YYSYMBOL_FROM = 13,                      /* FROM  */
  YYSYMBOL_ASC = 14,                       /* ASC  */
  YYSYMBOL_ORDER = 15,                     /* ORDER  */
  YYSYMBOL_GROUP = 16,                     /* GROUP  */
  YYSYMBOL_BY = 17,                        /* BY  */
  YYSYMBOL_AS = 18,                        /* AS  */
  YYSYMBOL_ON = 19,                        /* ON  */
  YYSYMBOL_LEFT = 20,                      /* LEFT  */
  YYSYMBOL_RIGHT = 21,                     /* RIGHT  */
  YYSYMBOL_INNER = 22,                     /* INNER  */
  YYSYMBOL_SEMI = 23,                      /* SEMI  */
  YYSYMBOL_HAVING = 24,                    /* HAVING  */
  YYSYMBOL_LIMIT = 25,                     /* LIMIT  */
  YYSYMBOL_STATIC_CHECKPOINT = 26,         /* STATIC_CHECKPOINT  */
  YYSYMBOL_LOAD = 27,                      /* LOAD  */
  YYSYMBOL_OUTPUT_FILE = 28,               /* OUTPUT_FILE  */
  YYSYMBOL_OFF = 29,                       /* OFF  */
  YYSYMBOL_WHERE = 30,                     /* WHERE  */
  YYSYMBOL_UPDATE = 31,                    /* UPDATE  */
  YYSYMBOL_SET = 32,                       /* SET  */
  YYSYMBOL_SELECT = 33,                    /* SELECT  */
  YYSYMBOL_INT = 34,                       /* INT  */
  YYSYMBOL_CHAR = 35,                      /* CHAR  */
  YYSYMBOL_FLOAT = 36,                     /* FLOAT  */
  YYSYMBOL_TIMESTAMP = 37,                 /* TIMESTAMP  */
  YYSYMBOL_DATETIME = 38,                  /* DATETIME  */
  YYSYMBOL_DATE = 39,                      /* DATE  */
  YYSYMBOL_TIME = 40,                      /* TIME  */
  YYSYMBOL_YEAR = 41,                      /* YEAR  */
  YYSYMBOL_INDEX = 42,                     /* INDEX  */
  YYSYMBOL_AND = 43,                       /* AND  */
  YYSYMBOL_JOIN = 44,                      /* JOIN  */
  YYSYMBOL_EXIT = 45,                      /* EXIT  */
  YYSYMBOL_HELP = 46,                      /* HELP  */
  YYSYMBOL_TXN_BEGIN = 47,                 /* TXN_BEGIN  */
  YYSYMBOL_TXN_COMMIT = 48,                /* TXN_COMMIT  */
  YYSYMBOL_TXN_ABORT = 49,                 /* TXN_ABORT  */
  YYSYMBOL_TXN_ROLLBACK = 50,              /* TXN_ROLLBACK  */
  YYSYMBOL_ORDER_BY = 51,                  /* ORDER_BY  */
  YYSYMBOL_ENABLE_NESTLOOP = 52,           /* ENABLE_NESTLOOP  */
  YYSYMBOL_ENABLE_SORTMERGE = 53,          /* ENABLE_SORTMERGE  */
  YYSYMBOL_EXPLAIN = 54,                   /* EXPLAIN  */
  YYSYMBOL_MAX = 55,                       /* MAX  */
  YYSYMBOL_MIN = 56,                       /* MIN  */
  YYSYMBOL_SUM = 57,                       /* SUM  */
  YYSYMBOL_COUNT = 58,                     /* COUNT  */
  YYSYMBOL_AVG = 59,                       /* AVG  */
  YYSYMBOL_BETWEEN = 60,                   /* BETWEEN  */
  YYSYMBOL_LEQ = 61,                       /* LEQ  */
  YYSYMBOL_NEQ = 62,                       /* NEQ  */
  YYSYMBOL_GEQ = 63,                       /* GEQ  */
  YYSYMBOL_T_EOF = 64,                     /* T_EOF  */
  YYSYMBOL_IDENTIFIER = 65,                /* IDENTIFIER  */
  YYSYMBOL_VALUE_STRING = 66,              /* VALUE_STRING  */
  YYSYMBOL_PATH = 67,                      /* PATH  */
  YYSYMBOL_VALUE_INT = 68,                 /* VALUE_INT  */
  YYSYMBOL_VALUE_FLOAT = 69,               /* VALUE_FLOAT  */
  YYSYMBOL_VALUE_BOOL = 70,                /* VALUE_BOOL  */
  YYSYMBOL_71_ = 71,                       /* '+'  */
  YYSYMBOL_72_ = 72,                       /* '-'  */
  YYSYMBOL_73_ = 73,                       /* '*'  */
  YYSYMBOL_74_ = 74,                       /* '/'  */
  YYSYMBOL_75_ = 75,                       /* ';'  */
  YYSYMBOL_76_ = 76,                       /* '='  */
  YYSYMBOL_77_ = 77,                       /* '('  */
  YYSYMBOL_78_ = 78,                       /* ')'  */
  YYSYMBOL_79_ = 79,                       /* ','  */
  YYSYMBOL_80_ = 80,                       /* '.'  */
  YYSYMBOL_81_ = 81,                       /* '<'  */
  YYSYMBOL_82_ = 82,                       /* '>'  */
  YYSYMBOL_YYACCEPT = 83,                  /* $accept  */
  YYSYMBOL_start = 84,                     /* start  */
  YYSYMBOL_stmt = 85,                      /* stmt  */
  YYSYMBOL_txnStmt = 86,                   /* txnStmt  */
  YYSYMBOL_dbStmt = 87,                    /* dbStmt  */
  YYSYMBOL_setStmt = 88,                   /* setStmt  */
  YYSYMBOL_ddl = 89,                       /* ddl  */
  YYSYMBOL_dml = 90,                       /* dml  */
  YYSYMBOL_fromClause = 91,                /* fromClause  */
  YYSYMBOL_tableSource = 92,               /* tableSource  */
  YYSYMBOL_joinExpr = 93,                  /* joinExpr  */
  YYSYMBOL_fieldList = 94,                 /* fieldList  */
  YYSYMBOL_colNameList = 95,               /* colNameList  */
  YYSYMBOL_field = 96,                     /* field  */
  YYSYMBOL_type = 97,                      /* type  */
  YYSYMBOL_valueList = 98,                 /* valueList  */
  YYSYMBOL_value = 99,                     /* value  */
  YYSYMBOL_condition = 100,                /* condition  */
  YYSYMBOL_optWhereClause = 101,           /* optWhereClause  */
  YYSYMBOL_whereClause = 102,              /* whereClause  */
  YYSYMBOL_col = 103,                      /* col  */
  YYSYMBOL_colList = 104,                  /* colList  */
  YYSYMBOL_op = 105,                       /* op  */
  YYSYMBOL_expr = 106,                     /* expr  */
  YYSYMBOL_setClauses = 107,               /* setClauses  */
  YYSYMBOL_setClause = 108,                /* setClause  */
  YYSYMBOL_selector = 109,                 /* selector  */
  YYSYMBOL_opt_order_clause = 110,         /* opt_order_clause  */
  YYSYMBOL_order_clause = 111,             /* order_clause  */
  YYSYMBOL_opt_group_clause = 112,         /* opt_group_clause  */
  YYSYMBOL_opt_asc_desc = 113,             /* opt_asc_desc  */
  YYSYMBOL_opt_limit = 114,                /* opt_limit  */
  YYSYMBOL_set_knob_type = 115,            /* set_knob_type  */
  YYSYMBOL_opt_aggregate = 116,            /* opt_aggregate  */
  YYSYMBOL_tbName_alias = 117,             /* tbName_alias  */
  YYSYMBOL_tbName = 118,                   /* tbName  */
  YYSYMBOL_colName = 119,                  /* colName  */
  YYSYMBOL_fileName = 120                  /* fileName  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_uint8 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if 1

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* 1 */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL \
             && defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
  YYLTYPE yyls_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE) \
             + YYSIZEOF (YYLTYPE)) \
      + 2 * YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  59
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   284

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  83
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  38
/* YYNRULES -- Number of rules.  */
#define YYNRULES  133
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  254

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   325


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
      77,    78,    73,    71,    79,    72,    80,    74,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,    75,
      81,    76,    82,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   117,   117,   122,   127,   132,   137,   145,   146,   147,
     148,   149,   150,   157,   161,   165,   169,   173,   180,   184,
     188,   195,   202,   206,   210,   214,   218,   225,   229,   233,
     237,   241,   248,   253,   257,   264,   270,   276,   283,   290,
     297,   304,   313,   319,   325,   331,   342,   346,   353,   357,
     364,   371,   375,   379,   383,   388,   393,   398,   403,   410,
     414,   421,   426,   432,   437,   443,   447,   451,   455,   462,
     469,   470,   486,   490,   494,   503,   516,   522,   528,   534,
     538,   542,   554,   566,   581,   587,   593,   597,   602,   607,
     614,   618,   622,   626,   630,   634,   641,   645,   649,   653,
     657,   661,   667,   671,   683,   690,   694,   713,   717,   721,
     726,   734,   740,   745,   750,   754,   758,   763,   769,   774,
     781,   782,   786,   787,   788,   789,   790,   791,   795,   799,
     804,   811,   812,   813
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if 1
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "SHOW", "TABLES",
  "CREATE", "TABLE", "DROP", "DESC", "INSERT", "INTO", "VALUES", "DELETE",
  "FROM", "ASC", "ORDER", "GROUP", "BY", "AS", "ON", "LEFT", "RIGHT",
  "INNER", "SEMI", "HAVING", "LIMIT", "STATIC_CHECKPOINT", "LOAD",
  "OUTPUT_FILE", "OFF", "WHERE", "UPDATE", "SET", "SELECT", "INT", "CHAR",
  "FLOAT", "TIMESTAMP", "DATETIME", "DATE", "TIME", "YEAR", "INDEX", "AND",
  "JOIN", "EXIT", "HELP", "TXN_BEGIN", "TXN_COMMIT", "TXN_ABORT",
  "TXN_ROLLBACK", "ORDER_BY", "ENABLE_NESTLOOP", "ENABLE_SORTMERGE",
  "EXPLAIN", "MAX", "MIN", "SUM", "COUNT", "AVG", "BETWEEN", "LEQ", "NEQ",
  "GEQ", "T_EOF", "IDENTIFIER", "VALUE_STRING", "PATH", "VALUE_INT",
  "VALUE_FLOAT", "VALUE_BOOL", "'+'", "'-'", "'*'", "'/'", "';'", "'='",
  "'('", "')'", "','", "'.'", "'<'", "'>'", "$accept", "start", "stmt",
  "txnStmt", "dbStmt", "setStmt", "ddl", "dml", "fromClause",
  "tableSource", "joinExpr", "fieldList", "colNameList", "field", "type",
  "valueList", "value", "condition", "optWhereClause", "whereClause",
  "col", "colList", "op", "expr", "setClauses", "setClause", "selector",
  "opt_order_clause", "order_clause", "opt_group_clause", "opt_asc_desc",
  "opt_limit", "set_knob_type", "opt_aggregate", "tbName_alias", "tbName",
  "colName", "fileName", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-167)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-132)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
     103,     4,    48,    49,   -37,    79,    23,    -5,   -37,    50,
     146,  -167,  -167,  -167,  -167,  -167,  -167,   113,  -167,    92,
      34,  -167,  -167,  -167,  -167,  -167,  -167,   101,   -37,  -167,
     -37,   -37,   -37,  -167,  -167,   -37,   -37,  -167,   119,    96,
      -7,   102,  -167,  -167,    57,  -167,  -167,  -167,  -167,  -167,
      59,  -167,     8,    66,   143,    94,    83,  -167,  -167,  -167,
    -167,   -37,    95,   100,  -167,   105,   173,   155,   -37,   121,
     122,  -167,  -167,   123,   126,  -167,   167,   -37,    93,   121,
    -167,   121,   121,   121,   115,   167,  -167,  -167,  -167,   -18,
    -167,   120,  -167,  -167,  -167,    14,   155,     1,  -167,  -167,
     117,   129,   138,   130,   127,   132,  -167,   -27,  -167,   211,
      18,  -167,    26,   187,  -167,   174,    56,   121,  -167,   172,
     151,  -167,     9,   176,   210,   216,   217,   -37,   -37,  -167,
     140,   184,  -167,   121,  -167,  -167,   121,  -167,   186,  -167,
    -167,  -167,  -167,  -167,  -167,  -167,  -167,   121,  -167,  -167,
    -167,  -167,  -167,    52,    55,    76,  -167,   167,   172,  -167,
    -167,  -167,  -167,  -167,  -167,   172,  -167,  -167,  -167,   162,
    -167,   247,   167,   250,   -37,   -37,   -37,   -37,   248,  -167,
    -167,  -167,   188,  -167,   200,  -167,  -167,  -167,  -167,  -167,
    -167,   187,  -167,   118,   -33,   162,   172,   172,   172,   172,
     167,   174,   252,   245,   253,   254,   255,   256,   167,  -167,
     193,  -167,   172,   172,    86,    86,  -167,  -167,   -11,   167,
      13,  -167,   167,   167,   167,   167,   233,   174,  -167,    27,
     162,   167,    99,   198,  -167,   212,   233,   174,   233,   174,
    -167,   107,   233,   174,   172,   174,  -167,  -167,  -167,   167,
    -167,   162,    99,  -167
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_uint8 yydefact[] =
{
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     122,     4,     3,    13,    14,    15,    17,     0,     5,     0,
       0,    10,     7,    11,     8,     9,    18,     0,     0,    16,
       0,     0,     0,   131,    24,     0,     0,   133,     0,     0,
     128,     0,   120,   121,     0,   123,   124,   125,   126,   127,
     132,   105,    86,   106,     0,     0,     0,    80,    12,     1,
       2,     0,     0,     0,    23,     0,     0,    70,     0,     0,
       0,   130,     6,     0,     0,    85,   122,     0,     0,     0,
      19,     0,     0,     0,     0,   122,    28,    20,   132,    70,
     102,     0,   129,    21,    84,    89,    70,    32,    34,    33,
       0,     0,     0,     0,     0,     0,    79,     0,    46,     0,
       0,    48,     0,     0,    72,    71,     0,     0,    29,   122,
       0,    88,   114,     0,     0,     0,     0,     0,     0,    81,
       0,     0,    78,     0,    77,    22,     0,    51,     0,    53,
      55,    56,    54,    57,    58,    50,    25,     0,    26,    67,
      65,    66,    68,     0,     0,     0,    59,   122,   122,    94,
      93,    95,    90,    91,    92,   122,   103,   100,   101,   104,
      87,     0,   122,   108,     0,     0,     0,     0,    35,    36,
      82,    83,     0,    47,     0,    49,    63,    64,    61,    62,
      27,     0,    73,     0,     0,    69,   122,   122,   122,   122,
     122,   111,     0,    31,     0,     0,     0,     0,   122,    76,
       0,    60,   122,   122,    96,    97,    98,    99,   112,   122,
       0,    30,   122,   122,   122,   122,    37,    42,    52,     0,
      74,   122,   117,   107,   118,     0,    38,    43,    39,    44,
      40,     0,    41,    45,   122,   113,   116,   115,   109,   122,
     119,    75,   117,   110
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -167,  -167,  -167,  -167,  -167,  -167,  -167,   261,  -167,  -167,
    -167,  -167,   196,   145,  -167,  -167,  -109,  -137,   -52,  -166,
     -10,    82,  -167,  -149,  -167,   166,  -167,  -167,  -167,  -167,
      32,  -167,  -167,  -167,   -34,    -1,   -64,  -167
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_uint8 yydefgoto[] =
{
       0,    19,    20,    21,    22,    23,    24,    25,    96,    97,
      98,   107,   110,   108,   145,   155,   167,   114,    86,   115,
     168,    53,   165,   169,    89,    90,    54,   203,   233,   173,
     248,   221,    44,    55,    39,    56,    57,    38
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      52,    66,    67,    34,   156,    91,   201,    40,    26,   194,
     213,    70,    85,   231,   105,   106,   195,   109,   111,   111,
     192,   123,   124,   125,   126,   171,    74,    62,    33,    63,
      64,    65,   120,   172,    40,    40,    36,   118,   196,   197,
     198,   199,   227,    99,   122,   127,    27,   214,   215,   216,
     217,   135,   136,    91,    28,    31,   237,   239,    71,   243,
      80,   117,    37,   229,   230,   245,    95,    87,    76,   182,
     244,   226,   109,    75,    29,   116,    40,   104,    41,   121,
     128,   234,   211,   185,   235,   236,   238,   240,   242,    35,
      30,    32,    59,   178,   179,   251,   146,   147,   196,   197,
     198,   199,    42,    43,   148,   147,     1,   246,     2,    60,
       3,     4,     5,   247,    61,     6,   158,   159,   160,   161,
     186,   187,     5,   188,   189,     6,    40,    40,    69,    68,
       7,    72,   162,    73,     8,     9,    10,   163,   164,  -131,
     204,   205,   206,   207,     8,    76,    10,   193,    11,    12,
      13,    14,    15,    16,   190,   191,    77,    17,    50,   198,
     199,   100,   116,    79,   101,   102,   103,    18,   159,   160,
     161,    78,    81,    40,    40,    40,    40,    82,   212,   159,
     160,   161,    83,   162,    84,    85,    88,    92,   163,   164,
      52,    94,   113,    93,   162,   129,   119,   130,   116,   163,
     164,    45,    46,    47,    48,    49,   131,   133,   132,   232,
     134,    50,   116,   116,   241,   116,   170,   157,   180,    51,
     174,   116,    45,    46,    47,    48,    49,    45,    46,    47,
      48,    49,    50,   196,   197,   198,   199,    50,   149,   252,
     150,   151,   152,   153,   154,   137,   138,   139,   140,   141,
     142,   143,   144,   149,   175,   150,   151,   152,   153,   154,
     176,   177,   181,   184,   200,   202,   209,   208,   210,   219,
     220,   228,   222,   223,   224,   225,   -72,   249,    58,   112,
     250,   183,   218,   166,   253
};

static const yytype_uint8 yycheck[] =
{
      10,    35,    36,     4,   113,    69,   172,     8,     4,   158,
      43,    18,    30,    24,    78,    79,   165,    81,    82,    83,
     157,    20,    21,    22,    23,    16,    18,    28,    65,    30,
      31,    32,    18,    24,    35,    36,    13,    89,    71,    72,
      73,    74,   208,    77,    96,    44,    42,   196,   197,   198,
     199,    78,    79,   117,     6,     6,   222,   223,    65,   225,
      61,    79,    67,   212,   213,   231,    76,    68,    79,   133,
      43,   208,   136,    65,    26,    85,    77,    78,    28,    65,
      79,    68,   191,   147,    71,   222,   223,   224,   225,    10,
      42,    42,     0,   127,   128,   244,    78,    79,    71,    72,
      73,    74,    52,    53,    78,    79,     3,     8,     5,    75,
       7,     8,     9,    14,    13,    12,    60,    61,    62,    63,
      68,    69,     9,    68,    69,    12,   127,   128,    32,    10,
      27,    29,    76,    76,    31,    32,    33,    81,    82,    80,
     174,   175,   176,   177,    31,    79,    33,   157,    45,    46,
      47,    48,    49,    50,    78,    79,    13,    54,    65,    73,
      74,    68,   172,    80,    71,    72,    73,    64,    61,    62,
      63,    77,    77,   174,   175,   176,   177,    77,    60,    61,
      62,    63,    77,    76,    11,    30,    65,    65,    81,    82,
     200,    65,    77,    70,    76,    78,    76,    68,   208,    81,
      82,    55,    56,    57,    58,    59,    68,    80,    78,   219,
      78,    65,   222,   223,   224,   225,    65,    43,    78,    73,
      44,   231,    55,    56,    57,    58,    59,    55,    56,    57,
      58,    59,    65,    71,    72,    73,    74,    65,    66,   249,
      68,    69,    70,    71,    72,    34,    35,    36,    37,    38,
      39,    40,    41,    66,    44,    68,    69,    70,    71,    72,
      44,    44,    78,    77,    17,    15,    78,    19,    68,    17,
      25,    78,    19,    19,    19,    19,    43,    79,    17,    83,
      68,   136,   200,   117,   252
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,     3,     5,     7,     8,     9,    12,    27,    31,    32,
      33,    45,    46,    47,    48,    49,    50,    54,    64,    84,
      85,    86,    87,    88,    89,    90,     4,    42,     6,    26,
      42,     6,    42,    65,   118,    10,    13,    67,   120,   117,
     118,    28,    52,    53,   115,    55,    56,    57,    58,    59,
      65,    73,   103,   104,   109,   116,   118,   119,    90,     0,
      75,    13,   118,   118,   118,   118,   117,   117,    10,    32,
      18,    65,    29,    76,    18,    65,    79,    13,    77,    80,
     118,    77,    77,    77,    11,    30,   101,   118,    65,   107,
     108,   119,    65,    70,    65,   103,    91,    92,    93,   117,
      68,    71,    72,    73,   118,   119,   119,    94,    96,   119,
      95,   119,    95,    77,   100,   102,   103,    79,   101,    76,
      18,    65,   101,    20,    21,    22,    23,    44,    79,    78,
      68,    68,    78,    80,    78,    78,    79,    34,    35,    36,
      37,    38,    39,    40,    41,    97,    78,    79,    78,    66,
      68,    69,    70,    71,    72,    98,    99,    43,    60,    61,
      62,    63,    76,    81,    82,   105,   108,    99,   103,   106,
      65,    16,    24,   112,    44,    44,    44,    44,   117,   117,
      78,    78,   119,    96,    77,   119,    68,    69,    68,    69,
      78,    79,   100,   103,   106,   106,    71,    72,    73,    74,
      17,   102,    15,   110,   117,   117,   117,   117,    19,    78,
      68,    99,    60,    43,   106,   106,   106,   106,   104,    17,
      25,   114,    19,    19,    19,    19,   100,   102,    78,   106,
     106,    24,   103,   111,    68,    71,   100,   102,   100,   102,
     100,   103,   100,   102,    43,   102,     8,    14,   113,    79,
      68,   106,   103,   113
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    83,    84,    84,    84,    84,    84,    85,    85,    85,
      85,    85,    85,    86,    86,    86,    86,    86,    87,    87,
      87,    88,    89,    89,    89,    89,    89,    90,    90,    90,
      90,    90,    91,    92,    92,    93,    93,    93,    93,    93,
      93,    93,    93,    93,    93,    93,    94,    94,    95,    95,
      96,    97,    97,    97,    97,    97,    97,    97,    97,    98,
      98,    99,    99,    99,    99,    99,    99,    99,    99,   100,
     101,   101,   102,   102,   102,   102,   103,   103,   103,   103,
     103,   103,   103,   103,   104,   104,   104,   104,   104,   104,
     105,   105,   105,   105,   105,   105,   106,   106,   106,   106,
     106,   106,   107,   107,   108,   109,   109,   110,   110,   111,
     111,   112,   112,   112,   112,   113,   113,   113,   114,   114,
     115,   115,   116,   116,   116,   116,   116,   116,   117,   117,
     117,   118,   119,   120
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     2,     1,     1,     1,     3,     1,     1,     1,
       1,     1,     2,     1,     1,     1,     2,     1,     2,     4,
       4,     4,     6,     3,     2,     6,     6,     7,     4,     5,
       8,     7,     1,     1,     1,     3,     3,     5,     6,     6,
       6,     6,     5,     6,     6,     6,     1,     3,     1,     3,
       2,     1,     4,     1,     1,     1,     1,     1,     1,     1,
       3,     2,     2,     2,     2,     1,     1,     1,     1,     3,
       0,     2,     1,     3,     5,     7,     6,     4,     4,     3,
       1,     4,     5,     5,     3,     2,     1,     5,     4,     3,
       1,     1,     1,     1,     1,     1,     3,     3,     3,     3,
       1,     1,     1,     3,     3,     1,     1,     3,     0,     2,
       4,     2,     3,     5,     0,     1,     1,     0,     2,     3,
       1,     1,     0,     1,     1,     1,     1,     1,     1,     3,
       2,     1,     1,     1
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (&yylloc, YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF

/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

#ifndef YYLLOC_DEFAULT
# define YYLLOC_DEFAULT(Current, Rhs, N)                                \
    do                                                                  \
      if (N)                                                            \
        {                                                               \
          (Current).first_line   = YYRHSLOC (Rhs, 1).first_line;        \
          (Current).first_column = YYRHSLOC (Rhs, 1).first_column;      \
          (Current).last_line    = YYRHSLOC (Rhs, N).last_line;         \
          (Current).last_column  = YYRHSLOC (Rhs, N).last_column;       \
        }                                                               \
      else                                                              \
        {                                                               \
          (Current).first_line   = (Current).last_line   =              \
            YYRHSLOC (Rhs, 0).last_line;                                \
          (Current).first_column = (Current).last_column =              \
            YYRHSLOC (Rhs, 0).last_column;                              \
        }                                                               \
    while (0)
#endif

#define YYRHSLOC(Rhs, K) ((Rhs)[K])


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)


/* YYLOCATION_PRINT -- Print the location on the stream.
   This macro was not mandated originally: define only if we know
   we won't break user code: when these are the locations we know.  */

# ifndef YYLOCATION_PRINT

#  if defined YY_LOCATION_PRINT

   /* Temporary convenience wrapper in case some people defined the
      undocumented and private YY_LOCATION_PRINT macros.  */
#   define YYLOCATION_PRINT(File, Loc)  YY_LOCATION_PRINT(File, *(Loc))

#  elif defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL

/* Print *YYLOCP on YYO.  Private, do not rely on its existence. */

YY_ATTRIBUTE_UNUSED
static int
yy_location_print_ (FILE *yyo, YYLTYPE const * const yylocp)
{
  int res = 0;
  int end_col = 0 != yylocp->last_column ? yylocp->last_column - 1 : 0;
  if (0 <= yylocp->first_line)
    {
      res += YYFPRINTF (yyo, "%d", yylocp->first_line);
      if (0 <= yylocp->first_column)
        res += YYFPRINTF (yyo, ".%d", yylocp->first_column);
    }
  if (0 <= yylocp->last_line)
    {
      if (yylocp->first_line < yylocp->last_line)
        {
          res += YYFPRINTF (yyo, "-%d", yylocp->last_line);
          if (0 <= end_col)
            res += YYFPRINTF (yyo, ".%d", end_col);
        }
      else if (0 <= end_col && yylocp->first_column < end_col)
        res += YYFPRINTF (yyo, "-%d", end_col);
    }
  return res;
}

#   define YYLOCATION_PRINT  yy_location_print_

    /* Temporary convenience wrapper in case some people defined the
       undocumented and private YY_LOCATION_PRINT macros.  */
#   define YY_LOCATION_PRINT(File, Loc)  YYLOCATION_PRINT(File, &(Loc))

#  else

#   define YYLOCATION_PRINT(File, Loc) ((void) 0)
    /* Temporary convenience wrapper in case some people defined the
       undocumented and private YY_LOCATION_PRINT macros.  */
#   define YY_LOCATION_PRINT  YYLOCATION_PRINT

#  endif
# endif /* !defined YYLOCATION_PRINT */


# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value, Location); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  YY_USE (yylocationp);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  YYLOCATION_PRINT (yyo, yylocationp);
  YYFPRINTF (yyo, ": ");
  yy_symbol_value_print (yyo, yykind, yyvaluep, yylocationp);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp, YYLTYPE *yylsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)],
                       &(yylsp[(yyi + 1) - (yynrhs)]));
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, yylsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif


/* Context of a parse error.  */
typedef struct
{
  yy_state_t *yyssp;
  yysymbol_kind_t yytoken;
  YYLTYPE *yylloc;
} yypcontext_t;

/* Put in YYARG at most YYARGN of the expected tokens given the
   current YYCTX, and return the number of tokens stored in YYARG.  If
   YYARG is null, return the number of expected tokens (guaranteed to
   be less than YYNTOKENS).  Return YYENOMEM on memory exhaustion.
   Return 0 if there are more than YYARGN expected tokens, yet fill
   YYARG up to YYARGN. */
static int
yypcontext_expected_tokens (const yypcontext_t *yyctx,
                            yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  int yyn = yypact[+*yyctx->yyssp];
  if (!yypact_value_is_default (yyn))
    {
      /* Start YYX at -YYN if negative to avoid negative indexes in
         YYCHECK.  In other words, skip the first -YYN actions for
         this state because they are default actions.  */
      int yyxbegin = yyn < 0 ? -yyn : 0;
      /* Stay within bounds of both yycheck and yytname.  */
      int yychecklim = YYLAST - yyn + 1;
      int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
      int yyx;
      for (yyx = yyxbegin; yyx < yyxend; ++yyx)
        if (yycheck[yyx + yyn] == yyx && yyx != YYSYMBOL_YYerror
            && !yytable_value_is_error (yytable[yyx + yyn]))
          {
            if (!yyarg)
              ++yycount;
            else if (yycount == yyargn)
              return 0;
            else
              yyarg[yycount++] = YY_CAST (yysymbol_kind_t, yyx);
          }
    }
  if (yyarg && yycount == 0 && 0 < yyargn)
    yyarg[0] = YYSYMBOL_YYEMPTY;
  return yycount;
}




#ifndef yystrlen
# if defined __GLIBC__ && defined _STRING_H
#  define yystrlen(S) (YY_CAST (YYPTRDIFF_T, strlen (S)))
# else
/* Return the length of YYSTR.  */
static YYPTRDIFF_T
yystrlen (const char *yystr)
{
  YYPTRDIFF_T yylen;
  for (yylen = 0; yystr[yylen]; yylen++)
    continue;
  return yylen;
}
# endif
#endif

#ifndef yystpcpy
# if defined __GLIBC__ && defined _STRING_H && defined _GNU_SOURCE
#  define yystpcpy stpcpy
# else
/* Copy YYSRC to YYDEST, returning the address of the terminating '\0' in
   YYDEST.  */
static char *
yystpcpy (char *yydest, const char *yysrc)
{
  char *yyd = yydest;
  const char *yys = yysrc;

  while ((*yyd++ = *yys++) != '\0')
    continue;

  return yyd - 1;
}
# endif
#endif

#ifndef yytnamerr
/* Copy to YYRES the contents of YYSTR after stripping away unnecessary
   quotes and backslashes, so that it's suitable for yyerror.  The
   heuristic is that double-quoting is unnecessary unless the string
   contains an apostrophe, a comma, or backslash (other than
   backslash-backslash).  YYSTR is taken from yytname.  If YYRES is
   null, do not copy; instead, return the length of what the result
   would have been.  */
static YYPTRDIFF_T
yytnamerr (char *yyres, const char *yystr)
{
  if (*yystr == '"')
    {
      YYPTRDIFF_T yyn = 0;
      char const *yyp = yystr;
      for (;;)
        switch (*++yyp)
          {
          case '\'':
          case ',':
            goto do_not_strip_quotes;

          case '\\':
            if (*++yyp != '\\')
              goto do_not_strip_quotes;
            else
              goto append;

          append:
          default:
            if (yyres)
              yyres[yyn] = *yyp;
            yyn++;
            break;

          case '"':
            if (yyres)
              yyres[yyn] = '\0';
            return yyn;
          }
    do_not_strip_quotes: ;
    }

  if (yyres)
    return yystpcpy (yyres, yystr) - yyres;
  else
    return yystrlen (yystr);
}
#endif


static int
yy_syntax_error_arguments (const yypcontext_t *yyctx,
                           yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  /* There are many possibilities here to consider:
     - If this state is a consistent state with a default action, then
       the only way this function was invoked is if the default action
       is an error action.  In that case, don't check for expected
       tokens because there are none.
     - The only way there can be no lookahead present (in yychar) is if
       this state is a consistent state with a default action.  Thus,
       detecting the absence of a lookahead is sufficient to determine
       that there is no unexpected or expected token to report.  In that
       case, just report a simple "syntax error".
     - Don't assume there isn't a lookahead just because this state is a
       consistent state with a default action.  There might have been a
       previous inconsistent state, consistent state with a non-default
       action, or user semantic action that manipulated yychar.
     - Of course, the expected token list depends on states to have
       correct lookahead information, and it depends on the parser not
       to perform extra reductions after fetching a lookahead from the
       scanner and before detecting a syntax error.  Thus, state merging
       (from LALR or IELR) and default reductions corrupt the expected
       token list.  However, the list is correct for canonical LR with
       one exception: it will still contain any token that will not be
       accepted due to an error action in a later state.
  */
  if (yyctx->yytoken != YYSYMBOL_YYEMPTY)
    {
      int yyn;
      if (yyarg)
        yyarg[yycount] = yyctx->yytoken;
      ++yycount;
      yyn = yypcontext_expected_tokens (yyctx,
                                        yyarg ? yyarg + 1 : yyarg, yyargn - 1);
      if (yyn == YYENOMEM)
        return YYENOMEM;
      else
        yycount += yyn;
    }
  return yycount;
}

/* Copy into *YYMSG, which is of size *YYMSG_ALLOC, an error message
   about the unexpected token YYTOKEN for the state stack whose top is
   YYSSP.

   Return 0 if *YYMSG was successfully written.  Return -1 if *YYMSG is
   not large enough to hold the message.  In that case, also set
   *YYMSG_ALLOC to the required number of bytes.  Return YYENOMEM if the
   required number of bytes is too large to store.  */
static int
yysyntax_error (YYPTRDIFF_T *yymsg_alloc, char **yymsg,
                const yypcontext_t *yyctx)
{
  enum { YYARGS_MAX = 5 };
  /* Internationalized format string. */
  const char *yyformat = YY_NULLPTR;
  /* Arguments of yyformat: reported tokens (one for the "unexpected",
     one per "expected"). */
  yysymbol_kind_t yyarg[YYARGS_MAX];
  /* Cumulated lengths of YYARG.  */
  YYPTRDIFF_T yysize = 0;

  /* Actual size of YYARG. */
  int yycount = yy_syntax_error_arguments (yyctx, yyarg, YYARGS_MAX);
  if (yycount == YYENOMEM)
    return YYENOMEM;

  switch (yycount)
    {
#define YYCASE_(N, S)                       \
      case N:                               \
        yyformat = S;                       \
        break
    default: /* Avoid compiler warnings. */
      YYCASE_(0, YY_("syntax error"));
      YYCASE_(1, YY_("syntax error, unexpected %s"));
      YYCASE_(2, YY_("syntax error, unexpected %s, expecting %s"));
      YYCASE_(3, YY_("syntax error, unexpected %s, expecting %s or %s"));
      YYCASE_(4, YY_("syntax error, unexpected %s, expecting %s or %s or %s"));
      YYCASE_(5, YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s"));
#undef YYCASE_
    }

  /* Compute error message size.  Don't count the "%s"s, but reserve
     room for the terminator.  */
  yysize = yystrlen (yyformat) - 2 * yycount + 1;
  {
    int yyi;
    for (yyi = 0; yyi < yycount; ++yyi)
      {
        YYPTRDIFF_T yysize1
          = yysize + yytnamerr (YY_NULLPTR, yytname[yyarg[yyi]]);
        if (yysize <= yysize1 && yysize1 <= YYSTACK_ALLOC_MAXIMUM)
          yysize = yysize1;
        else
          return YYENOMEM;
      }
  }

  if (*yymsg_alloc < yysize)
    {
      *yymsg_alloc = 2 * yysize;
      if (! (yysize <= *yymsg_alloc
             && *yymsg_alloc <= YYSTACK_ALLOC_MAXIMUM))
        *yymsg_alloc = YYSTACK_ALLOC_MAXIMUM;
      return -1;
    }

  /* Avoid sprintf, as that infringes on the user's name space.
     Don't have undefined behavior even if the translation
     produced a string with the wrong number of "%s"s.  */
  {
    char *yyp = *yymsg;
    int yyi = 0;
    while ((*yyp = *yyformat) != '\0')
      if (*yyp == '%' && yyformat[1] == 's' && yyi < yycount)
        {
          yyp += yytnamerr (yyp, yytname[yyarg[yyi++]]);
          yyformat += 2;
        }
      else
        {
          ++yyp;
          ++yyformat;
        }
  }
  return 0;
}


/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep, YYLTYPE *yylocationp)
{
  YY_USE (yyvaluep);
  YY_USE (yylocationp);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}






/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
/* Lookahead token kind.  */
int yychar;


/* The semantic value of the lookahead symbol.  */
/* Default value used for initialization, for pacifying older GCCs
   or non-GCC compilers.  */
YY_INITIAL_VALUE (static YYSTYPE yyval_default;)
YYSTYPE yylval YY_INITIAL_VALUE (= yyval_default);

/* Location data for the lookahead symbol.  */
static YYLTYPE yyloc_default
# if defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL
  = { 1, 1, 1, 1 }
# endif
;
YYLTYPE yylloc = yyloc_default;

    /* Number of syntax errors so far.  */
    int yynerrs = 0;

    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

    /* The location stack: array, bottom, top.  */
    YYLTYPE yylsa[YYINITDEPTH];
    YYLTYPE *yyls = yylsa;
    YYLTYPE *yylsp = yyls;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;
  YYLTYPE yyloc;

  /* The locations where the error started and ended.  */
  YYLTYPE yyerror_range[3];

  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYPTRDIFF_T yymsg_alloc = sizeof yymsgbuf;

#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N), yylsp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  yylsp[0] = yylloc;
  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;
        YYLTYPE *yyls1 = yyls;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yyls1, yysize * YYSIZEOF (*yylsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
        yyls = yyls1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
        YYSTACK_RELOCATE (yyls_alloc, yyls);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;
      yylsp = yyls + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex (&yylval, &yylloc);
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      yyerror_range[1] = yylloc;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END
  *++yylsp = yylloc;

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];

  /* Default location. */
  YYLLOC_DEFAULT (yyloc, (yylsp - yylen), yylen);
  yyerror_range[1] = yyloc;
  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* start: stmt ';'  */
#line 118 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        parse_tree = (yyvsp[-1].sv_node);
        YYACCEPT;
    }
#line 1783 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 3: /* start: HELP  */
#line 123 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        parse_tree = std::make_shared<Help>();
        YYACCEPT;
    }
#line 1792 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 4: /* start: EXIT  */
#line 128 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        parse_tree = nullptr;
        YYACCEPT;
    }
#line 1801 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 5: /* start: T_EOF  */
#line 133 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        parse_tree = nullptr;
        YYACCEPT;
    }
#line 1810 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 6: /* start: SET OUTPUT_FILE OFF  */
#line 138 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        parse_tree = std::make_shared<SetOutputFile>();
        YYACCEPT;
    }
#line 1819 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 12: /* stmt: EXPLAIN dml  */
#line 151 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<ExplainStmt>((yyvsp[0].sv_node));
    }
#line 1827 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 13: /* txnStmt: TXN_BEGIN  */
#line 158 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnBegin>();
    }
#line 1835 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 14: /* txnStmt: TXN_COMMIT  */
#line 162 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnCommit>();
    }
#line 1843 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 15: /* txnStmt: TXN_ABORT  */
#line 166 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnAbort>();
    }
#line 1851 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 16: /* txnStmt: CREATE STATIC_CHECKPOINT  */
#line 170 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnStaticCheckpoint>();
    }
#line 1859 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 17: /* txnStmt: TXN_ROLLBACK  */
#line 174 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnRollback>();
    }
#line 1867 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 18: /* dbStmt: SHOW TABLES  */
#line 181 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<ShowTables>();
    }
#line 1875 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 19: /* dbStmt: SHOW INDEX FROM tbName  */
#line 185 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<ShowIndex>((yyvsp[0].sv_str));
    }
#line 1883 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 20: /* dbStmt: LOAD fileName INTO tbName  */
#line 189 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<LoadStmt>((yyvsp[-2].sv_str), (yyvsp[0].sv_str));
    }
#line 1891 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 21: /* setStmt: SET set_knob_type '=' VALUE_BOOL  */
#line 196 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<SetStmt>((yyvsp[-2].sv_setKnobType), (yyvsp[0].sv_bool));
    }
#line 1899 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 22: /* ddl: CREATE TABLE tbName '(' fieldList ')'  */
#line 203 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateTable>((yyvsp[-3].sv_str), (yyvsp[-1].sv_fields));
    }
#line 1907 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 23: /* ddl: DROP TABLE tbName  */
#line 207 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DropTable>((yyvsp[0].sv_str));
    }
#line 1915 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 24: /* ddl: DESC tbName  */
#line 211 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DescTable>((yyvsp[0].sv_str));
    }
#line 1923 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 25: /* ddl: CREATE INDEX tbName '(' colNameList ')'  */
#line 215 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateIndex>((yyvsp[-3].sv_str), (yyvsp[-1].sv_strs));
    }
#line 1931 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 26: /* ddl: DROP INDEX tbName '(' colNameList ')'  */
#line 219 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DropIndex>((yyvsp[-3].sv_str), (yyvsp[-1].sv_strs));
    }
#line 1939 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 27: /* dml: INSERT INTO tbName_alias VALUES '(' valueList ')'  */
#line 226 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<InsertStmt>((yyvsp[-4].sv_table_ref), (yyvsp[-1].sv_vals));
    }
#line 1947 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 28: /* dml: DELETE FROM tbName_alias optWhereClause  */
#line 230 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DeleteStmt>((yyvsp[-1].sv_table_ref), (yyvsp[0].sv_conds));
    }
#line 1955 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 29: /* dml: UPDATE tbName_alias SET setClauses optWhereClause  */
#line 234 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<UpdateStmt>((yyvsp[-3].sv_table_ref), (yyvsp[-1].sv_set_clauses), (yyvsp[0].sv_conds));
    }
#line 1963 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 30: /* dml: SELECT selector FROM fromClause optWhereClause opt_group_clause opt_order_clause opt_limit  */
#line 238 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<SelectStmt>((yyvsp[-6].sv_cols), (yyvsp[-4].sv_node), (yyvsp[-3].sv_conds), (yyvsp[-1].sv_orderby_list), (yyvsp[-2].sv_groupby), (yyvsp[0].sv_int), 1);
    }
#line 1971 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 31: /* dml: SELECT selector FROM fromClause optWhereClause opt_group_clause opt_order_clause  */
#line 242 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<SelectStmt>((yyvsp[-5].sv_cols), (yyvsp[-3].sv_node), (yyvsp[-2].sv_conds), (yyvsp[0].sv_orderby_list), (yyvsp[-1].sv_groupby));
    }
#line 1979 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 32: /* fromClause: tableSource  */
#line 249 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = (yyvsp[0].sv_node);
    }
#line 1987 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 33: /* tableSource: tbName_alias  */
#line 254 "/Users/linshangjin/db/src/parser/yacc.y"
      {
          (yyval.sv_node) = std::static_pointer_cast<TreeNode>((yyvsp[0].sv_table_ref));
      }
#line 1995 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 34: /* tableSource: joinExpr  */
#line 258 "/Users/linshangjin/db/src/parser/yacc.y"
      {
          (yyval.sv_node) = std::static_pointer_cast<TreeNode>((yyvsp[0].sv_join_expr));
      }
#line 2003 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 35: /* joinExpr: tableSource JOIN tbName_alias  */
#line 265 "/Users/linshangjin/db/src/parser/yacc.y"
        {
        // 没有 ON 条件的 JOIN，创建空的条件列表
            std::vector<std::shared_ptr<BinaryExpr>> empty_conds;
            (yyval.sv_join_expr) = std::make_shared<JoinExpr>((yyvsp[-2].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[0].sv_table_ref)), empty_conds, INNER_JOIN);
        }
#line 2013 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 36: /* joinExpr: tableSource ',' tbName_alias  */
#line 271 "/Users/linshangjin/db/src/parser/yacc.y"
        {
        // 逗号分隔的表也是一种隐式的笛卡尔积连接，没有 ON 条件
            std::vector<std::shared_ptr<BinaryExpr>> empty_conds;
            (yyval.sv_join_expr) = std::make_shared<JoinExpr>((yyvsp[-2].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[0].sv_table_ref)), empty_conds, INNER_JOIN);
        }
#line 2023 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 37: /* joinExpr: tableSource JOIN tbName_alias ON condition  */
#line 277 "/Users/linshangjin/db/src/parser/yacc.y"
      {
          std::vector<std::shared_ptr<BinaryExpr>> on_conds = { (yyvsp[0].sv_cond) };
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-4].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), on_conds, INNER_JOIN
          );
      }
#line 2034 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 38: /* joinExpr: tableSource LEFT JOIN tbName_alias ON condition  */
#line 284 "/Users/linshangjin/db/src/parser/yacc.y"
      {
          std::vector<std::shared_ptr<BinaryExpr>> on_conds = { (yyvsp[0].sv_cond) };
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-5].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), on_conds, LEFT_JOIN
          );
      }
#line 2045 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 39: /* joinExpr: tableSource RIGHT JOIN tbName_alias ON condition  */
#line 291 "/Users/linshangjin/db/src/parser/yacc.y"
      {
          std::vector<std::shared_ptr<BinaryExpr>> on_conds = { (yyvsp[0].sv_cond) };
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-5].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), on_conds, RIGHT_JOIN
          );
      }
#line 2056 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 40: /* joinExpr: tableSource INNER JOIN tbName_alias ON condition  */
#line 298 "/Users/linshangjin/db/src/parser/yacc.y"
      {
          std::vector<std::shared_ptr<BinaryExpr>> on_conds = { (yyvsp[0].sv_cond) };
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-5].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), on_conds, INNER_JOIN
          );
      }
#line 2067 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 41: /* joinExpr: tableSource SEMI JOIN tbName_alias ON condition  */
#line 305 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        std::vector<std::shared_ptr<BinaryExpr>> on_conds = { (yyvsp[0].sv_cond) };
        (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
            (yyvsp[-5].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), on_conds, SEMI_JOIN
        );
    }
#line 2078 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 42: /* joinExpr: tableSource JOIN tbName_alias ON whereClause  */
#line 314 "/Users/linshangjin/db/src/parser/yacc.y"
      {
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-4].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), (yyvsp[0].sv_conds), INNER_JOIN
          );
      }
#line 2088 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 43: /* joinExpr: tableSource LEFT JOIN tbName_alias ON whereClause  */
#line 320 "/Users/linshangjin/db/src/parser/yacc.y"
      {
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-5].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), (yyvsp[0].sv_conds), LEFT_JOIN
          );
      }
#line 2098 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 44: /* joinExpr: tableSource RIGHT JOIN tbName_alias ON whereClause  */
#line 326 "/Users/linshangjin/db/src/parser/yacc.y"
      {
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-5].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), (yyvsp[0].sv_conds), RIGHT_JOIN
          );
      }
#line 2108 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 45: /* joinExpr: tableSource SEMI JOIN tbName_alias ON whereClause  */
#line 332 "/Users/linshangjin/db/src/parser/yacc.y"
      {
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-5].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), (yyvsp[0].sv_conds), SEMI_JOIN
          );
      }
#line 2118 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 46: /* fieldList: field  */
#line 343 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_fields) = std::vector<std::shared_ptr<Field>>{(yyvsp[0].sv_field)};
    }
#line 2126 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 47: /* fieldList: fieldList ',' field  */
#line 347 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_fields).push_back((yyvsp[0].sv_field));
    }
#line 2134 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 48: /* colNameList: colName  */
#line 354 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_strs) = std::vector<std::string>{(yyvsp[0].sv_str)};
    }
#line 2142 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 49: /* colNameList: colNameList ',' colName  */
#line 358 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_strs).push_back((yyvsp[0].sv_str));
    }
#line 2150 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 50: /* field: colName type  */
#line 365 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_field) = std::make_shared<ColDef>((yyvsp[-1].sv_str), (yyvsp[0].sv_type_len));
    }
#line 2158 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 51: /* type: INT  */
#line 372 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_INT, sizeof(int));
    }
#line 2166 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 52: /* type: CHAR '(' VALUE_INT ')'  */
#line 376 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_STRING, (yyvsp[-1].sv_int));
    }
#line 2174 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 53: /* type: FLOAT  */
#line 380 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_FLOAT, sizeof(float));
    }
#line 2182 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 54: /* type: DATE  */
#line 384 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_DATE, 10*sizeof(char));
    }
#line 2190 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 55: /* type: TIMESTAMP  */
#line 389 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_TIMESTAMP, 19*sizeof(char));
    }
#line 2198 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 56: /* type: DATETIME  */
#line 394 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_TIMESTAMP, 19*sizeof(char));
    }
#line 2206 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 57: /* type: TIME  */
#line 399 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_TIME, 8*sizeof(char));
    }
#line 2214 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 58: /* type: YEAR  */
#line 404 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_YEAR, 4*sizeof(char));
    }
#line 2222 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 59: /* valueList: value  */
#line 411 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_vals) = std::vector<std::shared_ptr<Value>>{(yyvsp[0].sv_val)};
    }
#line 2230 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 60: /* valueList: valueList ',' value  */
#line 415 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_vals).push_back((yyvsp[0].sv_val));
    }
#line 2238 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 61: /* value: '-' VALUE_INT  */
#line 422 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        // 处理负数整数值
        (yyval.sv_val) = std::make_shared<IntLit>(-1 * (yyvsp[0].sv_int));
    }
#line 2247 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 62: /* value: '-' VALUE_FLOAT  */
#line 427 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        // 处理负数浮点数值
        (yyval.sv_val) = std::make_shared<FloatLit>(-1 * (yyvsp[0].sv_float));
    }
#line 2256 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 63: /* value: '+' VALUE_INT  */
#line 433 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        // 处理负数整数值
        (yyval.sv_val) = std::make_shared<IntLit>((yyvsp[0].sv_int));
    }
#line 2265 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 64: /* value: '+' VALUE_FLOAT  */
#line 438 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        // 处理负数浮点数值
        (yyval.sv_val) = std::make_shared<FloatLit>((yyvsp[0].sv_float));
    }
#line 2274 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 65: /* value: VALUE_INT  */
#line 444 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<IntLit>((yyvsp[0].sv_int));
    }
#line 2282 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 66: /* value: VALUE_FLOAT  */
#line 448 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<FloatLit>((yyvsp[0].sv_float));
    }
#line 2290 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 67: /* value: VALUE_STRING  */
#line 452 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<StringLit>((yyvsp[0].sv_str));
    }
#line 2298 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 68: /* value: VALUE_BOOL  */
#line 456 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<BoolLit>((yyvsp[0].sv_bool));
    }
#line 2306 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 69: /* condition: col op expr  */
#line 463 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_cond) = std::make_shared<BinaryExpr>((yyvsp[-2].sv_col), (yyvsp[-1].sv_comp_op), (yyvsp[0].sv_expr));
    }
#line 2314 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 70: /* optWhereClause: %empty  */
#line 469 "/Users/linshangjin/db/src/parser/yacc.y"
                      { /* ignore*/ }
#line 2320 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 71: /* optWhereClause: WHERE whereClause  */
#line 471 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_conds) = (yyvsp[0].sv_conds);
    }
#line 2328 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 72: /* whereClause: condition  */
#line 487 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_conds) = std::vector<std::shared_ptr<BinaryExpr>>{(yyvsp[0].sv_cond)};
    }
#line 2336 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 73: /* whereClause: whereClause AND condition  */
#line 491 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_conds).push_back((yyvsp[0].sv_cond));
    }
#line 2344 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 74: /* whereClause: col BETWEEN expr AND expr  */
#line 495 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        // 创建大于等于条件: col >= expr1
        auto ge_cond = std::make_shared<BinaryExpr>((yyvsp[-4].sv_col), SV_OP_GE, (yyvsp[-2].sv_expr));
        // 创建小于等于条件: col <= expr2
        auto le_cond = std::make_shared<BinaryExpr>((yyvsp[-4].sv_col), SV_OP_LE, (yyvsp[0].sv_expr));
        
        (yyval.sv_conds) = std::vector<std::shared_ptr<BinaryExpr>>{ge_cond, le_cond};
    }
#line 2357 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 75: /* whereClause: whereClause AND col BETWEEN expr AND expr  */
#line 504 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        // 创建大于等于条件: col >= expr1
        auto ge_cond = std::make_shared<BinaryExpr>((yyvsp[-4].sv_col), SV_OP_GE, (yyvsp[-2].sv_expr));
        // 创建小于等于条件: col <= expr2
        auto le_cond = std::make_shared<BinaryExpr>((yyvsp[-4].sv_col), SV_OP_LE, (yyvsp[0].sv_expr));
        
        (yyval.sv_conds).push_back(ge_cond);
        (yyval.sv_conds).push_back(le_cond);
    }
#line 2371 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 76: /* col: opt_aggregate '(' tbName '.' colName ')'  */
#line 517 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>((yyvsp[-3].sv_str), (yyvsp[-1].sv_str));
        (yyval.sv_col)->aggr_type = (yyvsp[-5].sv_aggr_type);
    }
#line 2380 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 77: /* col: opt_aggregate '(' colName ')'  */
#line 523 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[-1].sv_str));
        (yyval.sv_col)->aggr_type = (yyvsp[-3].sv_aggr_type);
    }
#line 2389 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 78: /* col: opt_aggregate '(' '*' ')'  */
#line 529 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", "*");
        (yyval.sv_col)->aggr_type = (yyvsp[-3].sv_aggr_type);
    }
#line 2398 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 79: /* col: tbName '.' colName  */
#line 535 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>((yyvsp[-2].sv_str), (yyvsp[0].sv_str));
    }
#line 2406 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 80: /* col: colName  */
#line 539 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[0].sv_str));
    }
#line 2414 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 81: /* col: opt_aggregate '(' VALUE_INT ')'  */
#line 543 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        // 如果聚合类型是 COUNT，且参数是数字，则视为 count(*)
        if ((yyvsp[-3].sv_aggr_type) == AGGR_TYPE_COUNT) {
            (yyval.sv_col) = std::make_shared<Col>("", "*");
            (yyval.sv_col)->aggr_type = (yyvsp[-3].sv_aggr_type);
        } else {
            // 其它聚合函数如 sum(1) 仍然按原样处理
            (yyval.sv_col) = std::make_shared<Col>("", std::to_string((yyvsp[-1].sv_int)));
            (yyval.sv_col)->aggr_type = (yyvsp[-3].sv_aggr_type);
        }
    }
#line 2430 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 82: /* col: opt_aggregate '(' '+' VALUE_INT ')'  */
#line 555 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        // 如果聚合类型是 COUNT，且参数是数字，则视为 count(*)
        if ((yyvsp[-4].sv_aggr_type) == AGGR_TYPE_COUNT) {
            (yyval.sv_col) = std::make_shared<Col>("", "*");
            (yyval.sv_col)->aggr_type = (yyvsp[-4].sv_aggr_type);
        } else {
            // 其它聚合函数如 sum(1) 仍然按原样处理
            (yyval.sv_col) = std::make_shared<Col>("", std::to_string((yyvsp[-1].sv_int)));
            (yyval.sv_col)->aggr_type = (yyvsp[-4].sv_aggr_type);
        }
    }
#line 2446 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 83: /* col: opt_aggregate '(' '-' VALUE_INT ')'  */
#line 567 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        // 如果聚合类型是 COUNT，且参数是数字，则视为 count(*)
        if ((yyvsp[-4].sv_aggr_type) == AGGR_TYPE_COUNT) {
            (yyval.sv_col) = std::make_shared<Col>("", "*");
            (yyval.sv_col)->aggr_type = (yyvsp[-4].sv_aggr_type);
        } else {
            // 其它聚合函数如 sum(1) 仍然按原样处理
            (yyval.sv_col) = std::make_shared<Col>("", std::to_string((yyvsp[-1].sv_int)));
            (yyval.sv_col)->aggr_type = (yyvsp[-4].sv_aggr_type);
        }
    }
#line 2462 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 84: /* colList: col AS IDENTIFIER  */
#line 582 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyvsp[-2].sv_col)->alias = (yyvsp[0].sv_str);
        (yyval.sv_cols) = std::vector<std::shared_ptr<Col>>{(yyvsp[-2].sv_col)};
    }
#line 2471 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 85: /* colList: col IDENTIFIER  */
#line 588 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyvsp[-1].sv_col)->alias = (yyvsp[0].sv_str);
        (yyval.sv_cols) = std::vector<std::shared_ptr<Col>>{(yyvsp[-1].sv_col)};
    }
#line 2480 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 86: /* colList: col  */
#line 594 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_cols) = std::vector<std::shared_ptr<Col>>{(yyvsp[0].sv_col)};
    }
#line 2488 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 87: /* colList: colList ',' col AS IDENTIFIER  */
#line 598 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyvsp[-2].sv_col)->alias = (yyvsp[0].sv_str);
        (yyval.sv_cols).push_back((yyvsp[-2].sv_col));
    }
#line 2497 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 88: /* colList: colList ',' col IDENTIFIER  */
#line 603 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyvsp[-1].sv_col)->alias = (yyvsp[0].sv_str);
        (yyval.sv_cols).push_back((yyvsp[-1].sv_col));
    }
#line 2506 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 89: /* colList: colList ',' col  */
#line 608 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_cols).push_back((yyvsp[0].sv_col));
    }
#line 2514 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 90: /* op: '='  */
#line 615 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_EQ;
    }
#line 2522 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 91: /* op: '<'  */
#line 619 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_LT;
    }
#line 2530 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 92: /* op: '>'  */
#line 623 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_GT;
    }
#line 2538 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 93: /* op: NEQ  */
#line 627 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_NE;
    }
#line 2546 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 94: /* op: LEQ  */
#line 631 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_LE;
    }
#line 2554 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 95: /* op: GEQ  */
#line 635 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_GE;
    }
#line 2562 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 96: /* expr: expr '+' expr  */
#line 642 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_expr) = std::make_shared<BinaryArithExpr>((yyvsp[-2].sv_expr), ARITH_OP_ADD, (yyvsp[0].sv_expr));
    }
#line 2570 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 97: /* expr: expr '-' expr  */
#line 646 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_expr) = std::make_shared<BinaryArithExpr>((yyvsp[-2].sv_expr), ARITH_OP_SUB, (yyvsp[0].sv_expr));
    }
#line 2578 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 98: /* expr: expr '*' expr  */
#line 650 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_expr) = std::make_shared<BinaryArithExpr>((yyvsp[-2].sv_expr), ARITH_OP_MUL, (yyvsp[0].sv_expr));
    }
#line 2586 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 99: /* expr: expr '/' expr  */
#line 654 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_expr) = std::make_shared<BinaryArithExpr>((yyvsp[-2].sv_expr), ARITH_OP_DIV, (yyvsp[0].sv_expr));
    }
#line 2594 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 100: /* expr: value  */
#line 658 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_expr) = std::static_pointer_cast<Expr>((yyvsp[0].sv_val));
    }
#line 2602 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 101: /* expr: col  */
#line 662 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_expr) = std::static_pointer_cast<Expr>((yyvsp[0].sv_col));
    }
#line 2610 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 102: /* setClauses: setClause  */
#line 668 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_set_clauses) = std::vector<std::shared_ptr<SetClause>>{(yyvsp[0].sv_set_clause)};
    }
#line 2618 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 103: /* setClauses: setClauses ',' setClause  */
#line 672 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_set_clauses).push_back((yyvsp[0].sv_set_clause));
    }
#line 2626 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 104: /* setClause: colName '=' expr  */
#line 684 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_set_clause) = std::make_shared<SetClause>((yyvsp[-2].sv_str), (yyvsp[0].sv_expr));
    }
#line 2634 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 105: /* selector: '*'  */
#line 691 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_cols) = {};
    }
#line 2642 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 107: /* opt_order_clause: ORDER BY order_clause  */
#line 714 "/Users/linshangjin/db/src/parser/yacc.y"
    { 
        (yyval.sv_orderby_list) = (yyvsp[0].sv_orderby_list); 
    }
#line 2650 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 108: /* opt_order_clause: %empty  */
#line 717 "/Users/linshangjin/db/src/parser/yacc.y"
                      { /* ignore*/ }
#line 2656 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 109: /* order_clause: col opt_asc_desc  */
#line 722 "/Users/linshangjin/db/src/parser/yacc.y"
    { 
        auto order_by = std::make_shared<OrderBy>((yyvsp[-1].sv_col), (yyvsp[0].sv_orderby_dir));
        (yyval.sv_orderby_list) = std::vector<std::shared_ptr<OrderBy>>{order_by};
    }
#line 2665 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 110: /* order_clause: order_clause ',' col opt_asc_desc  */
#line 727 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        auto order_by = std::make_shared<OrderBy>((yyvsp[-1].sv_col), (yyvsp[0].sv_orderby_dir));
        (yyval.sv_orderby_list).push_back(order_by);
    }
#line 2674 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 111: /* opt_group_clause: HAVING whereClause  */
#line 735 "/Users/linshangjin/db/src/parser/yacc.y"
    { 
        auto group_by = std::make_shared<GroupBy>(std::vector<std::shared_ptr<Col>>{},(yyvsp[0].sv_conds));
        (yyval.sv_groupby) = group_by;
    }
#line 2683 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 112: /* opt_group_clause: GROUP BY colList  */
#line 741 "/Users/linshangjin/db/src/parser/yacc.y"
    { 
        auto group_by = std::make_shared<GroupBy>((yyvsp[0].sv_cols));
        (yyval.sv_groupby) = group_by;
    }
#line 2692 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 113: /* opt_group_clause: GROUP BY colList HAVING whereClause  */
#line 746 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        auto group_by = std::make_shared<GroupBy>((yyvsp[-2].sv_cols), (yyvsp[0].sv_conds));
        (yyval.sv_groupby) = group_by;
    }
#line 2701 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 114: /* opt_group_clause: %empty  */
#line 750 "/Users/linshangjin/db/src/parser/yacc.y"
                      { /* ignore*/ }
#line 2707 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 115: /* opt_asc_desc: ASC  */
#line 755 "/Users/linshangjin/db/src/parser/yacc.y"
    { 
        (yyval.sv_orderby_dir) = OrderBy_ASC;     
    }
#line 2715 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 116: /* opt_asc_desc: DESC  */
#line 759 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_orderby_dir) = OrderBy_DESC;    
    }
#line 2723 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 117: /* opt_asc_desc: %empty  */
#line 763 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_orderby_dir) = OrderBy_DEFAULT; 
    }
#line 2731 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 118: /* opt_limit: LIMIT VALUE_INT  */
#line 770 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_int) = (yyvsp[0].sv_int);
    }
#line 2739 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 119: /* opt_limit: LIMIT '+' VALUE_INT  */
#line 775 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_int) = (yyvsp[0].sv_int);
    }
#line 2747 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 120: /* set_knob_type: ENABLE_NESTLOOP  */
#line 781 "/Users/linshangjin/db/src/parser/yacc.y"
                    { (yyval.sv_setKnobType) = EnableNestLoop; }
#line 2753 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 121: /* set_knob_type: ENABLE_SORTMERGE  */
#line 782 "/Users/linshangjin/db/src/parser/yacc.y"
                         { (yyval.sv_setKnobType) = EnableSortMerge; }
#line 2759 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 122: /* opt_aggregate: %empty  */
#line 786 "/Users/linshangjin/db/src/parser/yacc.y"
                { (yyval.sv_aggr_type) = NO_AGGR; }
#line 2765 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 123: /* opt_aggregate: MAX  */
#line 787 "/Users/linshangjin/db/src/parser/yacc.y"
          { (yyval.sv_aggr_type) = AGGR_TYPE_MAX; }
#line 2771 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 124: /* opt_aggregate: MIN  */
#line 788 "/Users/linshangjin/db/src/parser/yacc.y"
          { (yyval.sv_aggr_type) = AGGR_TYPE_MIN; }
#line 2777 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 125: /* opt_aggregate: SUM  */
#line 789 "/Users/linshangjin/db/src/parser/yacc.y"
          { (yyval.sv_aggr_type) = AGGR_TYPE_SUM; }
#line 2783 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 126: /* opt_aggregate: COUNT  */
#line 790 "/Users/linshangjin/db/src/parser/yacc.y"
            { (yyval.sv_aggr_type) = AGGR_TYPE_COUNT; }
#line 2789 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 127: /* opt_aggregate: AVG  */
#line 791 "/Users/linshangjin/db/src/parser/yacc.y"
          { (yyval.sv_aggr_type) = AGGR_TYPE_AVG; }
#line 2795 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 128: /* tbName_alias: tbName  */
#line 796 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_table_ref) = std::make_shared<TableRef>((yyvsp[0].sv_str), "");
    }
#line 2803 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 129: /* tbName_alias: tbName AS IDENTIFIER  */
#line 800 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_table_ref) = std::make_shared<TableRef>((yyvsp[-2].sv_str), (yyvsp[0].sv_str));
        // delete $3;  // 避免内存泄漏？？？为什么需要
    }
#line 2812 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 130: /* tbName_alias: tbName IDENTIFIER  */
#line 805 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_table_ref) = std::make_shared<TableRef>((yyvsp[-1].sv_str), (yyvsp[0].sv_str));
        // delete $2;  // 避免内存泄漏
    }
#line 2821 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;


#line 2825 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;
  *++yylsp = yyloc;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      {
        yypcontext_t yyctx
          = {yyssp, yytoken, &yylloc};
        char const *yymsgp = YY_("syntax error");
        int yysyntax_error_status;
        yysyntax_error_status = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
        if (yysyntax_error_status == 0)
          yymsgp = yymsg;
        else if (yysyntax_error_status == -1)
          {
            if (yymsg != yymsgbuf)
              YYSTACK_FREE (yymsg);
            yymsg = YY_CAST (char *,
                             YYSTACK_ALLOC (YY_CAST (YYSIZE_T, yymsg_alloc)));
            if (yymsg)
              {
                yysyntax_error_status
                  = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
                yymsgp = yymsg;
              }
            else
              {
                yymsg = yymsgbuf;
                yymsg_alloc = sizeof yymsgbuf;
                yysyntax_error_status = YYENOMEM;
              }
          }
        yyerror (&yylloc, yymsgp);
        if (yysyntax_error_status == YYENOMEM)
          YYNOMEM;
      }
    }

  yyerror_range[1] = yylloc;
  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval, &yylloc);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;

      yyerror_range[1] = *yylsp;
      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp, yylsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  yyerror_range[2] = yylloc;
  ++yylsp;
  YYLLOC_DEFAULT (*yylsp, yyerror_range, 2);

  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (&yylloc, YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval, &yylloc);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp, yylsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif
  if (yymsg != yymsgbuf)
    YYSTACK_FREE (yymsg);
  return yyresult;
}

#line 814 "/Users/linshangjin/db/src/parser/yacc.y"

