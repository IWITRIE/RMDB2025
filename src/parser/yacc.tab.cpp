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
#line 1 "yacc.y"

#include "ast.h"
#include "yacc.tab.h"
#include <iostream>
#include <memory>

int yylex(YYSTYPE *yylval, YYLTYPE *yylloc);

void yyerror(YYLTYPE *locp, const char* s) {
    std::cerr << "Parser Error at line " << locp->first_line << " column " << locp->first_column << ": " << s << std::endl;
}

using namespace ast;

#line 86 "yacc.tab.cpp"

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

#include "yacc.tab.hpp"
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
  YYSYMBOL_WHERE = 27,                     /* WHERE  */
  YYSYMBOL_UPDATE = 28,                    /* UPDATE  */
  YYSYMBOL_SET = 29,                       /* SET  */
  YYSYMBOL_SELECT = 30,                    /* SELECT  */
  YYSYMBOL_INT = 31,                       /* INT  */
  YYSYMBOL_CHAR = 32,                      /* CHAR  */
  YYSYMBOL_FLOAT = 33,                     /* FLOAT  */
  YYSYMBOL_TIMESTAMP = 34,                 /* TIMESTAMP  */
  YYSYMBOL_DATETIME = 35,                  /* DATETIME  */
  YYSYMBOL_DATE = 36,                      /* DATE  */
  YYSYMBOL_TIME = 37,                      /* TIME  */
  YYSYMBOL_YEAR = 38,                      /* YEAR  */
  YYSYMBOL_INDEX = 39,                     /* INDEX  */
  YYSYMBOL_AND = 40,                       /* AND  */
  YYSYMBOL_JOIN = 41,                      /* JOIN  */
  YYSYMBOL_EXIT = 42,                      /* EXIT  */
  YYSYMBOL_HELP = 43,                      /* HELP  */
  YYSYMBOL_TXN_BEGIN = 44,                 /* TXN_BEGIN  */
  YYSYMBOL_TXN_COMMIT = 45,                /* TXN_COMMIT  */
  YYSYMBOL_TXN_ABORT = 46,                 /* TXN_ABORT  */
  YYSYMBOL_TXN_ROLLBACK = 47,              /* TXN_ROLLBACK  */
  YYSYMBOL_ORDER_BY = 48,                  /* ORDER_BY  */
  YYSYMBOL_ENABLE_NESTLOOP = 49,           /* ENABLE_NESTLOOP  */
  YYSYMBOL_ENABLE_SORTMERGE = 50,          /* ENABLE_SORTMERGE  */
  YYSYMBOL_EXPLAIN = 51,                   /* EXPLAIN  */
  YYSYMBOL_MAX = 52,                       /* MAX  */
  YYSYMBOL_MIN = 53,                       /* MIN  */
  YYSYMBOL_SUM = 54,                       /* SUM  */
  YYSYMBOL_COUNT = 55,                     /* COUNT  */
  YYSYMBOL_AVG = 56,                       /* AVG  */
  YYSYMBOL_BETWEEN = 57,                   /* BETWEEN  */
  YYSYMBOL_LEQ = 58,                       /* LEQ  */
  YYSYMBOL_NEQ = 59,                       /* NEQ  */
  YYSYMBOL_GEQ = 60,                       /* GEQ  */
  YYSYMBOL_T_EOF = 61,                     /* T_EOF  */
  YYSYMBOL_IDENTIFIER = 62,                /* IDENTIFIER  */
  YYSYMBOL_VALUE_STRING = 63,              /* VALUE_STRING  */
  YYSYMBOL_VALUE_INT = 64,                 /* VALUE_INT  */
  YYSYMBOL_VALUE_FLOAT = 65,               /* VALUE_FLOAT  */
  YYSYMBOL_VALUE_BOOL = 66,                /* VALUE_BOOL  */
  YYSYMBOL_67_ = 67,                       /* ';'  */
  YYSYMBOL_68_ = 68,                       /* '='  */
  YYSYMBOL_69_ = 69,                       /* '('  */
  YYSYMBOL_70_ = 70,                       /* ')'  */
  YYSYMBOL_71_ = 71,                       /* ','  */
  YYSYMBOL_72_ = 72,                       /* '.'  */
  YYSYMBOL_73_ = 73,                       /* '*'  */
  YYSYMBOL_74_ = 74,                       /* '<'  */
  YYSYMBOL_75_ = 75,                       /* '>'  */
  YYSYMBOL_YYACCEPT = 76,                  /* $accept  */
  YYSYMBOL_start = 77,                     /* start  */
  YYSYMBOL_stmt = 78,                      /* stmt  */
  YYSYMBOL_txnStmt = 79,                   /* txnStmt  */
  YYSYMBOL_dbStmt = 80,                    /* dbStmt  */
  YYSYMBOL_setStmt = 81,                   /* setStmt  */
  YYSYMBOL_ddl = 82,                       /* ddl  */
  YYSYMBOL_dml = 83,                       /* dml  */
  YYSYMBOL_fromClause = 84,                /* fromClause  */
  YYSYMBOL_tableSource = 85,               /* tableSource  */
  YYSYMBOL_joinExpr = 86,                  /* joinExpr  */
  YYSYMBOL_fieldList = 87,                 /* fieldList  */
  YYSYMBOL_colNameList = 88,               /* colNameList  */
  YYSYMBOL_field = 89,                     /* field  */
  YYSYMBOL_type = 90,                      /* type  */
  YYSYMBOL_valueList = 91,                 /* valueList  */
  YYSYMBOL_value = 92,                     /* value  */
  YYSYMBOL_condition = 93,                 /* condition  */
  YYSYMBOL_optWhereClause = 94,            /* optWhereClause  */
  YYSYMBOL_whereClause = 95,               /* whereClause  */
  YYSYMBOL_col = 96,                       /* col  */
  YYSYMBOL_colList = 97,                   /* colList  */
  YYSYMBOL_op = 98,                        /* op  */
  YYSYMBOL_expr = 99,                      /* expr  */
  YYSYMBOL_setClauses = 100,               /* setClauses  */
  YYSYMBOL_setClause = 101,                /* setClause  */
  YYSYMBOL_selector = 102,                 /* selector  */
  YYSYMBOL_opt_order_clause = 103,         /* opt_order_clause  */
  YYSYMBOL_order_clause = 104,             /* order_clause  */
  YYSYMBOL_opt_group_clause = 105,         /* opt_group_clause  */
  YYSYMBOL_opt_asc_desc = 106,             /* opt_asc_desc  */
  YYSYMBOL_opt_limit = 107,                /* opt_limit  */
  YYSYMBOL_set_knob_type = 108,            /* set_knob_type  */
  YYSYMBOL_opt_aggregate = 109,            /* opt_aggregate  */
  YYSYMBOL_tbName_alias = 110,             /* tbName_alias  */
  YYSYMBOL_tbName = 111,                   /* tbName  */
  YYSYMBOL_colName = 112                   /* colName  */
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
#define YYFINAL  55
/* YYLAST -- Last index in YYTABLE.  */
<<<<<<< HEAD
#define YYLAST   240
=======
#define YYLAST   241
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  76
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  37
/* YYNRULES -- Number of rules.  */
#define YYNRULES  118
/* YYNSTATES -- Number of states.  */
<<<<<<< HEAD
#define YYNSTATES  223
=======
#define YYNSTATES  224
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   321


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
      69,    70,    73,     2,    71,     2,    72,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,    67,
      74,    68,    75,     2,     2,     2,     2,     2,     2,     2,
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
      65,    66
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   106,   106,   111,   116,   121,   129,   130,   131,   132,
<<<<<<< HEAD
     133,   134,   141,   145,   149,   153,   157,   164,   168,   175,
     182,   186,   190,   194,   198,   205,   209,   213,   217,   221,
     228,   233,   237,   244,   250,   256,   263,   270,   277,   284,
     293,   299,   305,   311,   322,   326,   333,   337,   344,   351,
     355,   359,   363,   368,   373,   378,   383,   390,   394,   401,
     405,   409,   413,   420,   427,   428,   444,   448,   452,   461,
     474,   480,   486,   492,   496,   500,   515,   521,   527,   531,
     536,   541,   548,   552,   556,   560,   564,   568,   575,   579,
     586,   590,   597,   604,   608,   627,   631,   635,   640,   648,
     653,   658,   662,   666,   671,   677,   684,   685,   689,   690,
     691,   692,   693,   694,   698,   702,   707,   714,   715
=======
     133,   134,   141,   145,   149,   153,   160,   164,   171,   178,
     182,   186,   190,   194,   201,   205,   209,   213,   217,   224,
     229,   233,   240,   246,   252,   259,   266,   273,   280,   289,
     295,   301,   307,   318,   322,   329,   333,   340,   347,   351,
     355,   359,   364,   369,   374,   379,   386,   390,   397,   401,
     405,   409,   416,   423,   424,   440,   444,   448,   457,   470,
     476,   482,   488,   492,   496,   511,   517,   523,   527,   532,
     537,   544,   548,   552,   556,   560,   564,   571,   575,   582,
     586,   593,   600,   604,   623,   627,   631,   636,   644,   650,
     655,   660,   664,   668,   673,   679,   686,   687,   691,   692,
     693,   694,   695,   696,   700,   704,   709,   716,   717
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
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
  "INNER", "SEMI", "HAVING", "LIMIT", "STATIC_CHECKPOINT", "WHERE",
  "UPDATE", "SET", "SELECT", "INT", "CHAR", "FLOAT", "TIMESTAMP",
  "DATETIME", "DATE", "TIME", "YEAR", "INDEX", "AND", "JOIN", "EXIT",
  "HELP", "TXN_BEGIN", "TXN_COMMIT", "TXN_ABORT", "TXN_ROLLBACK",
  "ORDER_BY", "ENABLE_NESTLOOP", "ENABLE_SORTMERGE", "EXPLAIN", "MAX",
  "MIN", "SUM", "COUNT", "AVG", "BETWEEN", "LEQ", "NEQ", "GEQ", "T_EOF",
  "IDENTIFIER", "VALUE_STRING", "VALUE_INT", "VALUE_FLOAT", "VALUE_BOOL",
  "';'", "'='", "'('", "')'", "','", "'.'", "'*'", "'<'", "'>'", "$accept",
  "start", "stmt", "txnStmt", "dbStmt", "setStmt", "ddl", "dml",
  "fromClause", "tableSource", "joinExpr", "fieldList", "colNameList",
  "field", "type", "valueList", "value", "condition", "optWhereClause",
  "whereClause", "col", "colList", "op", "expr", "setClauses", "setClause",
  "selector", "opt_order_clause", "order_clause", "opt_group_clause",
  "opt_asc_desc", "opt_limit", "set_knob_type", "opt_aggregate",
  "tbName_alias", "tbName", "colName", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-145)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-118)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
<<<<<<< HEAD
      50,     6,     9,    13,   -51,    15,    17,   -51,    -8,    51,
    -145,  -145,  -145,  -145,  -145,  -145,    90,  -145,    37,   -21,
    -145,  -145,  -145,  -145,  -145,  -145,    47,   -51,  -145,   -51,
     -51,   -51,  -145,  -145,   -51,   -51,    21,   -11,  -145,  -145,
      30,  -145,  -145,  -145,  -145,  -145,    28,  -145,     2,    39,
      95,    12,    42,  -145,  -145,  -145,  -145,   -51,    48,    52,
    -145,    61,   108,   107,    80,    85,  -145,    96,   101,  -145,
     159,   -51,   -26,    80,  -145,    80,    80,    80,    99,   159,
    -145,  -145,    -6,  -145,   102,  -145,  -145,  -145,     5,   107,
      68,  -145,  -145,    94,   105,    97,   106,  -145,    62,  -145,
     191,    67,  -145,    70,    10,  -145,   137,    91,    80,  -145,
      10,   118,  -145,   167,   143,   144,   146,   154,   -51,   -51,
    -145,  -145,    80,  -145,  -145,    80,  -145,   127,  -145,  -145,
    -145,  -145,  -145,  -145,  -145,  -145,    80,  -145,  -145,  -145,
    -145,  -145,    82,  -145,   159,   138,  -145,  -145,  -145,  -145,
    -145,  -145,   138,  -145,  -145,  -145,   180,   183,   -51,   -51,
     -51,   -51,   187,  -145,   129,  -145,   145,  -145,  -145,    10,
    -145,   114,  -145,  -145,   168,  -145,   159,   190,   192,   197,
     199,   200,   201,   159,  -145,   160,  -145,   138,   138,   -15,
     159,   169,  -145,   159,   159,   159,   159,   194,   137,  -145,
     195,  -145,   159,    26,   161,  -145,   194,   137,   194,   137,
    -145,    86,   194,   137,   138,   137,  -145,  -145,  -145,   159,
    -145,    26,  -145
=======
      47,     5,     4,     9,   -50,    24,    35,   -50,   -16,    48,
    -145,  -145,  -145,  -145,  -145,  -145,    96,  -145,    83,    28,
    -145,  -145,  -145,  -145,  -145,  -145,    98,   -50,   -50,   -50,
     -50,  -145,  -145,   -50,   -50,    91,   -10,  -145,  -145,    55,
    -145,  -145,  -145,  -145,  -145,    53,  -145,    17,    61,   139,
     107,   105,  -145,  -145,  -145,  -145,   -50,   110,   113,  -145,
     115,   166,   158,   124,   125,  -145,   128,   133,  -145,   137,
     -50,    49,   124,  -145,   124,   124,   124,   127,   137,  -145,
    -145,     3,  -145,   129,  -145,  -145,  -145,    23,   158,     0,
    -145,  -145,   130,   131,   126,   132,  -145,   -33,  -145,   182,
      -8,  -145,    71,    81,  -145,   163,    80,   124,  -145,    81,
     142,  -145,    22,   164,   165,   167,   168,   -50,   -50,  -145,
    -145,   124,  -145,  -145,   124,  -145,   141,  -145,  -145,  -145,
    -145,  -145,  -145,  -145,  -145,   124,  -145,  -145,  -145,  -145,
    -145,    99,  -145,   137,   109,  -145,  -145,  -145,  -145,  -145,
    -145,   109,  -145,  -145,  -145,   193,   137,   205,   -50,   -50,
     -50,   -50,   202,  -145,   153,  -145,   160,  -145,  -145,    81,
    -145,    92,  -145,  -145,   185,  -145,   137,   163,   208,   201,
     209,   210,   211,   212,   137,  -145,   169,  -145,   109,   109,
      -5,   137,   170,  -145,   137,   137,   137,   137,   188,   163,
    -145,   195,  -145,   137,    50,   162,  -145,   188,   163,   188,
     163,  -145,    59,   188,   163,   109,   163,  -145,  -145,  -145,
     137,  -145,    50,  -145
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       0,     0,     0,     0,     0,     0,     0,     0,     0,   108,
<<<<<<< HEAD
       4,     3,    12,    13,    14,    16,     0,     5,     0,     0,
       9,     6,    10,     7,     8,    17,     0,     0,    15,     0,
       0,     0,   117,    22,     0,     0,     0,   114,   106,   107,
       0,   109,   110,   111,   112,   113,   118,    93,    78,    94,
       0,     0,     0,    74,    11,     1,     2,     0,     0,     0,
      21,     0,     0,    64,     0,     0,   116,     0,     0,    77,
     108,     0,     0,     0,    18,     0,     0,     0,     0,   108,
      26,   118,    64,    90,     0,   115,    19,    76,    81,    64,
      30,    32,    31,     0,     0,     0,     0,    73,     0,    44,
       0,     0,    46,     0,     0,    66,    65,     0,     0,    27,
       0,     0,    80,   101,     0,     0,     0,     0,     0,     0,
      75,    72,     0,    71,    20,     0,    49,     0,    51,    53,
      54,    52,    55,    56,    48,    23,     0,    24,    61,    59,
      60,    62,     0,    57,   108,   108,    86,    85,    87,    82,
      83,    84,   108,    91,    92,    79,     0,    96,     0,     0,
       0,     0,    33,    34,     0,    45,     0,    47,    25,     0,
      67,     0,    88,    89,     0,    63,   108,     0,    29,     0,
       0,     0,     0,   108,    70,     0,    58,   108,   108,    99,
     108,     0,    28,   108,   108,   108,   108,    35,    40,    50,
       0,    68,   108,   104,    95,   105,    36,    41,    37,    42,
      38,     0,    39,    43,   108,   100,   103,   102,    97,   108,
      69,   104,    98
=======
       4,     3,    12,    13,    14,    15,     0,     5,     0,     0,
       9,     6,    10,     7,     8,    16,     0,     0,     0,     0,
       0,   117,    21,     0,     0,     0,   114,   106,   107,     0,
     109,   110,   111,   112,   113,   118,    92,    77,    93,     0,
       0,     0,    73,    11,     1,     2,     0,     0,     0,    20,
       0,     0,    63,     0,     0,   116,     0,     0,    76,   108,
       0,     0,     0,    17,     0,     0,     0,     0,   108,    25,
     118,    63,    89,     0,   115,    18,    75,    80,    63,    29,
      31,    30,     0,     0,     0,     0,    72,     0,    43,     0,
       0,    45,     0,     0,    65,    64,     0,     0,    26,     0,
       0,    79,   101,     0,     0,     0,     0,     0,     0,    74,
      71,     0,    70,    19,     0,    48,     0,    50,    52,    53,
      51,    54,    55,    47,    22,     0,    23,    60,    58,    59,
      61,     0,    56,   108,   108,    85,    84,    86,    81,    82,
      83,   108,    90,    91,    78,     0,   108,    95,     0,     0,
       0,     0,    32,    33,     0,    44,     0,    46,    24,     0,
      66,     0,    87,    88,     0,    62,   108,    98,     0,    28,
       0,     0,     0,     0,   108,    69,     0,    57,   108,   108,
      99,   108,     0,    27,   108,   108,   108,   108,    34,    39,
      49,     0,    67,   108,   104,    94,   105,    35,    40,    36,
      41,    37,     0,    38,    42,   108,   100,   103,   102,    96,
     108,    68,   104,    97
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
<<<<<<< HEAD
    -145,  -145,  -145,  -145,  -145,  -145,  -145,   215,  -145,  -145,
    -145,  -145,   162,   111,  -145,  -145,   -98,  -111,   -60,   -71,
      -9,    64,  -145,  -144,  -145,   130,  -145,  -145,  -145,  -145,
      16,  -145,  -145,  -145,   -32,    -3,   -59
=======
    -145,  -145,  -145,  -145,  -145,  -145,  -145,   219,  -145,  -145,
    -145,  -145,   161,   112,  -145,  -145,   -97,  -115,    25,   -99,
      -9,    63,  -145,  -144,  -145,   134,  -145,  -145,  -145,  -145,
      18,  -145,  -145,  -145,   -31,    -3,   -58
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_uint8 yydefgoto[] =
{
<<<<<<< HEAD
       0,    18,    19,    20,    21,    22,    23,    24,    89,    90,
      91,    98,   101,    99,   134,   142,   172,   105,    80,   106,
     107,    49,   152,   174,    82,    83,    50,   178,   204,   157,
     218,   192,    40,    51,    36,    52,    53
=======
       0,    18,    19,    20,    21,    22,    23,    24,    88,    89,
      90,    97,   100,    98,   133,   141,   172,   104,    79,   105,
     106,    48,   151,   174,    81,    82,    49,   179,   205,   157,
     219,   193,    39,    50,    35,    51,    52
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
<<<<<<< HEAD
      48,    33,    62,    63,    37,    84,   143,    65,   175,   202,
      25,    32,   154,    96,    97,    27,   100,   102,   102,    30,
      68,    79,   109,   111,    58,    34,    59,    60,    61,   113,
      35,    37,    37,   170,   216,    28,    46,    55,    93,    92,
     217,    38,    39,   200,   201,    26,    56,    94,    29,    84,
      64,    66,    31,     1,    74,     2,    70,     3,     4,     5,
      57,    88,     6,   164,    69,   108,   100,   112,    37,    95,
     220,   186,   197,   138,   139,   140,   141,   167,     7,     8,
       9,    72,   206,   208,   210,   212,   162,   163,   114,   115,
     116,   117,    10,    11,    12,    13,    14,    15,    67,     5,
    -117,    16,     6,    41,    42,    43,    44,    45,    71,   118,
      70,    17,   198,    46,    73,    37,    37,    75,     7,    78,
       9,    76,   207,   209,    47,   213,   179,   180,   181,   182,
      77,   215,   124,   125,    79,   171,   173,   135,   136,   119,
     137,   136,    81,   173,   146,   147,   148,    85,   145,   146,
     147,   148,   168,   169,   149,    37,    37,    37,    37,   149,
     150,   151,    86,    87,   120,   150,   151,    48,   104,   122,
     110,   187,   146,   147,   148,   121,   123,   144,   173,   173,
     155,   203,   149,   156,   158,   159,   211,   160,   150,   151,
      41,    42,    43,    44,    45,   161,   166,   176,   177,   184,
      46,   138,   139,   140,   141,   173,   183,   190,   188,   185,
     221,    41,    42,    43,    44,    45,   193,   191,   194,   195,
     196,    46,   126,   127,   128,   129,   130,   131,   132,   133,
     199,    54,   219,   205,   -66,   214,   165,   222,   153,   103,
     189
=======
      47,    32,    61,    62,    36,    83,   142,   175,    64,    25,
      27,    31,   153,    95,    96,    29,    99,   101,   101,   203,
     113,   114,   115,   116,    57,    58,    59,    60,   170,    78,
      36,    36,    37,    38,    33,    67,   123,   124,   155,    91,
     117,   110,    28,    26,   201,   202,   156,    30,    34,    83,
       1,    65,     2,    73,     3,     4,     5,   177,   217,     6,
      87,   134,   135,   164,   218,    69,    99,    36,    94,   198,
     118,   221,   187,   107,     7,     8,     9,   167,    68,   207,
     209,   211,   213,    54,   111,   199,   162,   163,    10,    11,
      12,    13,    14,    15,    55,   208,   210,    16,   214,    40,
      41,    42,    43,    44,   216,     5,   108,    17,     6,    45,
      45,    56,    92,   112,    36,    36,   145,   146,   147,    63,
      46,    93,    66,     7,  -117,     9,   148,   180,   181,   182,
     183,    69,   149,   150,   171,   173,   144,   145,   146,   147,
     136,   135,   173,   137,   138,   139,   140,   148,   188,   145,
     146,   147,    70,   149,   150,    36,    36,    36,    36,   148,
      40,    41,    42,    43,    44,   149,   150,    47,   168,   169,
      45,   137,   138,   139,   140,    71,    72,    77,    74,   173,
     173,    75,   204,    76,    78,    80,    84,   212,    40,    41,
      42,    43,    44,    85,    86,   103,   109,   121,    45,   119,
     120,   122,   143,   154,   158,   159,   173,   160,   161,   166,
     176,   222,   125,   126,   127,   128,   129,   130,   131,   132,
     178,   184,   185,   186,   189,   191,   192,   -65,   194,   195,
     196,   197,   220,   206,   215,    53,   165,   102,   200,   190,
     223,   152
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
};

static const yytype_uint8 yycheck[] =
{
<<<<<<< HEAD
       9,     4,    34,    35,     7,    64,   104,    18,   152,    24,
       4,    62,   110,    72,    73,     6,    75,    76,    77,     6,
      18,    27,    82,    18,    27,    10,    29,    30,    31,    89,
      13,    34,    35,   144,     8,    26,    62,     0,    64,    71,
      14,    49,    50,   187,   188,    39,    67,    73,    39,   108,
      29,    62,    39,     3,    57,     5,    71,     7,     8,     9,
      13,    70,    12,   122,    62,    71,   125,    62,    71,    72,
     214,   169,   183,    63,    64,    65,    66,   136,    28,    29,
      30,    69,   193,   194,   195,   196,   118,   119,    20,    21,
      22,    23,    42,    43,    44,    45,    46,    47,    68,     9,
      72,    51,    12,    52,    53,    54,    55,    56,    13,    41,
      71,    61,   183,    62,    72,   118,   119,    69,    28,    11,
      30,    69,   193,   194,    73,   196,   158,   159,   160,   161,
      69,   202,    70,    71,    27,   144,   145,    70,    71,    71,
      70,    71,    62,   152,    58,    59,    60,    62,    57,    58,
      59,    60,    70,    71,    68,   158,   159,   160,   161,    68,
      74,    75,    66,    62,    70,    74,    75,   176,    69,    72,
      68,    57,    58,    59,    60,    70,    70,    40,   187,   188,
      62,   190,    68,    16,    41,    41,   195,    41,    74,    75,
      52,    53,    54,    55,    56,    41,    69,    17,    15,    70,
      62,    63,    64,    65,    66,   214,    19,    17,    40,    64,
     219,    52,    53,    54,    55,    56,    19,    25,    19,    19,
      19,    62,    31,    32,    33,    34,    35,    36,    37,    38,
      70,    16,    71,    64,    40,    40,   125,   221,   108,    77,
     176
=======
       9,     4,    33,    34,     7,    63,   103,   151,    18,     4,
       6,    61,   109,    71,    72,     6,    74,    75,    76,    24,
      20,    21,    22,    23,    27,    28,    29,    30,   143,    26,
      33,    34,    48,    49,    10,    18,    69,    70,    16,    70,
      40,    18,    38,    38,   188,   189,    24,    38,    13,   107,
       3,    61,     5,    56,     7,     8,     9,   156,     8,    12,
      69,    69,    70,   121,    14,    70,   124,    70,    71,   184,
      70,   215,   169,    70,    27,    28,    29,   135,    61,   194,
     195,   196,   197,     0,    61,   184,   117,   118,    41,    42,
      43,    44,    45,    46,    66,   194,   195,    50,   197,    51,
      52,    53,    54,    55,   203,     9,    81,    60,    12,    61,
      61,    13,    63,    88,   117,   118,    57,    58,    59,    28,
      72,    72,    67,    27,    71,    29,    67,   158,   159,   160,
     161,    70,    73,    74,   143,   144,    56,    57,    58,    59,
      69,    70,   151,    62,    63,    64,    65,    67,    56,    57,
      58,    59,    13,    73,    74,   158,   159,   160,   161,    67,
      51,    52,    53,    54,    55,    73,    74,   176,    69,    70,
      61,    62,    63,    64,    65,    68,    71,    11,    68,   188,
     189,    68,   191,    68,    26,    61,    61,   196,    51,    52,
      53,    54,    55,    65,    61,    68,    67,    71,    61,    69,
      69,    69,    39,    61,    40,    40,   215,    40,    40,    68,
      17,   220,    30,    31,    32,    33,    34,    35,    36,    37,
      15,    19,    69,    63,    39,    17,    25,    39,    19,    19,
      19,    19,    70,    63,    39,    16,   124,    76,    69,   176,
     222,   107
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
<<<<<<< HEAD
       0,     3,     5,     7,     8,     9,    12,    28,    29,    30,
      42,    43,    44,    45,    46,    47,    51,    61,    77,    78,
      79,    80,    81,    82,    83,     4,    39,     6,    26,    39,
       6,    39,    62,   111,    10,    13,   110,   111,    49,    50,
     108,    52,    53,    54,    55,    56,    62,    73,    96,    97,
     102,   109,   111,   112,    83,     0,    67,    13,   111,   111,
     111,   111,   110,   110,    29,    18,    62,    68,    18,    62,
      71,    13,    69,    72,   111,    69,    69,    69,    11,    27,
      94,    62,   100,   101,   112,    62,    66,    62,    96,    84,
      85,    86,   110,    64,    73,   111,   112,   112,    87,    89,
     112,    88,   112,    88,    69,    93,    95,    96,    71,    94,
      68,    18,    62,    94,    20,    21,    22,    23,    41,    71,
      70,    70,    72,    70,    70,    71,    31,    32,    33,    34,
      35,    36,    37,    38,    90,    70,    71,    70,    63,    64,
      65,    66,    91,    92,    40,    57,    58,    59,    60,    68,
      74,    75,    98,   101,    92,    62,    16,   105,    41,    41,
      41,    41,   110,   110,   112,    89,    69,   112,    70,    71,
      93,    96,    92,    96,    99,    99,    17,    15,   103,   110,
     110,   110,   110,    19,    70,    64,    92,    57,    40,    97,
      17,    25,   107,    19,    19,    19,    19,    93,    95,    70,
      99,    99,    24,    96,   104,    64,    93,    95,    93,    95,
      93,    96,    93,    95,    40,    95,     8,    14,   106,    71,
      99,    96,   106
=======
       0,     3,     5,     7,     8,     9,    12,    27,    28,    29,
      41,    42,    43,    44,    45,    46,    50,    60,    76,    77,
      78,    79,    80,    81,    82,     4,    38,     6,    38,     6,
      38,    61,   110,    10,    13,   109,   110,    48,    49,   107,
      51,    52,    53,    54,    55,    61,    72,    95,    96,   101,
     108,   110,   111,    82,     0,    66,    13,   110,   110,   110,
     110,   109,   109,    28,    18,    61,    67,    18,    61,    70,
      13,    68,    71,   110,    68,    68,    68,    11,    26,    93,
      61,    99,   100,   111,    61,    65,    61,    95,    83,    84,
      85,   109,    63,    72,   110,   111,   111,    86,    88,   111,
      87,   111,    87,    68,    92,    94,    95,    70,    93,    67,
      18,    61,    93,    20,    21,    22,    23,    40,    70,    69,
      69,    71,    69,    69,    70,    30,    31,    32,    33,    34,
      35,    36,    37,    89,    69,    70,    69,    62,    63,    64,
      65,    90,    91,    39,    56,    57,    58,    59,    67,    73,
      74,    97,   100,    91,    61,    16,    24,   104,    40,    40,
      40,    40,   109,   109,   111,    88,    68,   111,    69,    70,
      92,    95,    91,    95,    98,    98,    17,    94,    15,   102,
     109,   109,   109,   109,    19,    69,    63,    91,    56,    39,
      96,    17,    25,   106,    19,    19,    19,    19,    92,    94,
      69,    98,    98,    24,    95,   103,    63,    92,    94,    92,
      94,    92,    95,    92,    94,    39,    94,     8,    14,   105,
      70,    98,    95,   105
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
<<<<<<< HEAD
       0,    76,    77,    77,    77,    77,    78,    78,    78,    78,
      78,    78,    79,    79,    79,    79,    79,    80,    80,    81,
      82,    82,    82,    82,    82,    83,    83,    83,    83,    83,
      84,    85,    85,    86,    86,    86,    86,    86,    86,    86,
      86,    86,    86,    86,    87,    87,    88,    88,    89,    90,
      90,    90,    90,    90,    90,    90,    90,    91,    91,    92,
      92,    92,    92,    93,    94,    94,    95,    95,    95,    95,
      96,    96,    96,    96,    96,    96,    97,    97,    97,    97,
      97,    97,    98,    98,    98,    98,    98,    98,    99,    99,
     100,   100,   101,   102,   102,   103,   103,   104,   104,   105,
     105,   105,   106,   106,   106,   107,   108,   108,   109,   109,
     109,   109,   109,   109,   110,   110,   110,   111,   112
=======
       0,    75,    76,    76,    76,    76,    77,    77,    77,    77,
      77,    77,    78,    78,    78,    78,    79,    79,    80,    81,
      81,    81,    81,    81,    82,    82,    82,    82,    82,    83,
      84,    84,    85,    85,    85,    85,    85,    85,    85,    85,
      85,    85,    85,    86,    86,    87,    87,    88,    89,    89,
      89,    89,    89,    89,    89,    89,    90,    90,    91,    91,
      91,    91,    92,    93,    93,    94,    94,    94,    94,    95,
      95,    95,    95,    95,    95,    96,    96,    96,    96,    96,
      96,    97,    97,    97,    97,    97,    97,    98,    98,    99,
      99,   100,   101,   101,   102,   102,   103,   103,   104,   104,
     104,   104,   105,   105,   105,   106,   107,   107,   108,   108,
     108,   108,   108,   108,   109,   109,   109,   110,   111
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     2,     1,     1,     1,     1,     1,     1,     1,
<<<<<<< HEAD
       1,     2,     1,     1,     1,     2,     1,     2,     4,     4,
       6,     3,     2,     6,     6,     7,     4,     5,     8,     7,
       1,     1,     1,     3,     3,     5,     6,     6,     6,     6,
       5,     6,     6,     6,     1,     3,     1,     3,     2,     1,
       4,     1,     1,     1,     1,     1,     1,     1,     3,     1,
       1,     1,     1,     3,     0,     2,     1,     3,     5,     7,
       6,     4,     4,     3,     1,     4,     3,     2,     1,     5,
       4,     3,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     3,     3,     1,     1,     3,     0,     2,     4,     3,
=======
       1,     2,     1,     1,     1,     1,     2,     4,     4,     6,
       3,     2,     6,     6,     7,     4,     5,     8,     7,     1,
       1,     1,     3,     3,     5,     6,     6,     6,     6,     5,
       6,     6,     6,     1,     3,     1,     3,     2,     1,     4,
       1,     1,     1,     1,     1,     1,     1,     3,     1,     1,
       1,     1,     3,     0,     2,     1,     3,     5,     7,     6,
       4,     4,     3,     1,     4,     3,     2,     1,     5,     4,
       3,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       3,     3,     1,     1,     3,     0,     2,     4,     2,     3,
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
       5,     0,     1,     1,     0,     2,     1,     1,     0,     1,
       1,     1,     1,     1,     1,     3,     2,     1,     1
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
#line 107 "yacc.y"
    {
        parse_tree = (yyvsp[-1].sv_node);
        YYACCEPT;
    }
<<<<<<< HEAD
#line 1745 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
=======
#line 1743 "yacc.tab.cpp"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    break;

  case 3: /* start: HELP  */
#line 112 "yacc.y"
    {
        parse_tree = std::make_shared<Help>();
        YYACCEPT;
    }
<<<<<<< HEAD
#line 1754 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
=======
#line 1752 "yacc.tab.cpp"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    break;

  case 4: /* start: EXIT  */
#line 117 "yacc.y"
    {
        parse_tree = nullptr;
        YYACCEPT;
    }
<<<<<<< HEAD
#line 1763 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
=======
#line 1761 "yacc.tab.cpp"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    break;

  case 5: /* start: T_EOF  */
#line 122 "yacc.y"
    {
        parse_tree = nullptr;
        YYACCEPT;
    }
<<<<<<< HEAD
#line 1772 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
=======
#line 1770 "yacc.tab.cpp"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    break;

  case 11: /* stmt: EXPLAIN dml  */
#line 135 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<ExplainStmt>((yyvsp[0].sv_node));
    }
<<<<<<< HEAD
#line 1780 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
=======
#line 1778 "yacc.tab.cpp"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    break;

  case 12: /* txnStmt: TXN_BEGIN  */
#line 142 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnBegin>();
    }
<<<<<<< HEAD
#line 1788 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
=======
#line 1786 "yacc.tab.cpp"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    break;

  case 13: /* txnStmt: TXN_COMMIT  */
#line 146 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnCommit>();
    }
<<<<<<< HEAD
#line 1796 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
=======
#line 1794 "yacc.tab.cpp"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    break;

  case 14: /* txnStmt: TXN_ABORT  */
#line 150 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnAbort>();
    }
<<<<<<< HEAD
#line 1804 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 15: /* txnStmt: CREATE STATIC_CHECKPOINT  */
#line 154 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 1802 "yacc.tab.cpp"
    break;

  case 15: /* txnStmt: TXN_ROLLBACK  */
#line 154 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        (yyval.sv_node) = std::make_shared<TxnStaticCheckpoint>();
    }
#line 1812 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 16: /* txnStmt: TXN_ROLLBACK  */
#line 158 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnRollback>();
    }
<<<<<<< HEAD
#line 1820 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 17: /* dbStmt: SHOW TABLES  */
#line 165 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<ShowTables>();
    }
#line 1828 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 18: /* dbStmt: SHOW INDEX FROM tbName  */
#line 169 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<ShowIndex>((yyvsp[0].sv_str));
    }
#line 1836 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 19: /* setStmt: SET set_knob_type '=' VALUE_BOOL  */
#line 176 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<SetStmt>((yyvsp[-2].sv_setKnobType), (yyvsp[0].sv_bool));
    }
#line 1844 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 20: /* ddl: CREATE TABLE tbName '(' fieldList ')'  */
#line 183 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateTable>((yyvsp[-3].sv_str), (yyvsp[-1].sv_fields));
    }
#line 1852 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 21: /* ddl: DROP TABLE tbName  */
#line 187 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DropTable>((yyvsp[0].sv_str));
    }
#line 1860 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 22: /* ddl: DESC tbName  */
#line 191 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DescTable>((yyvsp[0].sv_str));
    }
#line 1868 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 23: /* ddl: CREATE INDEX tbName '(' colNameList ')'  */
#line 195 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateIndex>((yyvsp[-3].sv_str), (yyvsp[-1].sv_strs));
    }
#line 1876 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 24: /* ddl: DROP INDEX tbName '(' colNameList ')'  */
#line 199 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DropIndex>((yyvsp[-3].sv_str), (yyvsp[-1].sv_strs));
    }
#line 1884 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 25: /* dml: INSERT INTO tbName_alias VALUES '(' valueList ')'  */
#line 206 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<InsertStmt>((yyvsp[-4].sv_table_ref), (yyvsp[-1].sv_vals));
    }
#line 1892 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 26: /* dml: DELETE FROM tbName_alias optWhereClause  */
#line 210 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DeleteStmt>((yyvsp[-1].sv_table_ref), (yyvsp[0].sv_conds));
    }
#line 1900 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 27: /* dml: UPDATE tbName_alias SET setClauses optWhereClause  */
#line 214 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<UpdateStmt>((yyvsp[-3].sv_table_ref), (yyvsp[-1].sv_set_clauses), (yyvsp[0].sv_conds));
    }
#line 1908 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 28: /* dml: SELECT selector FROM fromClause optWhereClause opt_group_clause opt_order_clause opt_limit  */
#line 218 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<SelectStmt>((yyvsp[-6].sv_cols), (yyvsp[-4].sv_node), (yyvsp[-3].sv_conds), (yyvsp[-1].sv_orderby_list), (yyvsp[-2].sv_groupby), (yyvsp[0].sv_int), 1);
    }
#line 1916 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 29: /* dml: SELECT selector FROM fromClause optWhereClause opt_group_clause opt_order_clause  */
#line 222 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<SelectStmt>((yyvsp[-5].sv_cols), (yyvsp[-3].sv_node), (yyvsp[-2].sv_conds), (yyvsp[0].sv_orderby_list), (yyvsp[-1].sv_groupby));
    }
#line 1924 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 30: /* fromClause: tableSource  */
#line 229 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_node) = (yyvsp[0].sv_node);
    }
#line 1932 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 31: /* tableSource: tbName_alias  */
#line 234 "/Users/linshangjin/db/src/parser/yacc.y"
      {
          (yyval.sv_node) = std::static_pointer_cast<TreeNode>((yyvsp[0].sv_table_ref));
      }
#line 1940 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 32: /* tableSource: joinExpr  */
#line 238 "/Users/linshangjin/db/src/parser/yacc.y"
      {
          (yyval.sv_node) = std::static_pointer_cast<TreeNode>((yyvsp[0].sv_join_expr));
      }
#line 1948 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 33: /* joinExpr: tableSource JOIN tbName_alias  */
#line 245 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 1810 "yacc.tab.cpp"
    break;

  case 16: /* dbStmt: SHOW TABLES  */
#line 161 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<ShowTables>();
    }
#line 1818 "yacc.tab.cpp"
    break;

  case 17: /* dbStmt: SHOW INDEX FROM tbName  */
#line 165 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<ShowIndex>((yyvsp[0].sv_str));
    }
#line 1826 "yacc.tab.cpp"
    break;

  case 18: /* setStmt: SET set_knob_type '=' VALUE_BOOL  */
#line 172 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<SetStmt>((yyvsp[-2].sv_setKnobType), (yyvsp[0].sv_bool));
    }
#line 1834 "yacc.tab.cpp"
    break;

  case 19: /* ddl: CREATE TABLE tbName '(' fieldList ')'  */
#line 179 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateTable>((yyvsp[-3].sv_str), (yyvsp[-1].sv_fields));
    }
#line 1842 "yacc.tab.cpp"
    break;

  case 20: /* ddl: DROP TABLE tbName  */
#line 183 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DropTable>((yyvsp[0].sv_str));
    }
#line 1850 "yacc.tab.cpp"
    break;

  case 21: /* ddl: DESC tbName  */
#line 187 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DescTable>((yyvsp[0].sv_str));
    }
#line 1858 "yacc.tab.cpp"
    break;

  case 22: /* ddl: CREATE INDEX tbName '(' colNameList ')'  */
#line 191 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateIndex>((yyvsp[-3].sv_str), (yyvsp[-1].sv_strs));
    }
#line 1866 "yacc.tab.cpp"
    break;

  case 23: /* ddl: DROP INDEX tbName '(' colNameList ')'  */
#line 195 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DropIndex>((yyvsp[-3].sv_str), (yyvsp[-1].sv_strs));
    }
#line 1874 "yacc.tab.cpp"
    break;

  case 24: /* dml: INSERT INTO tbName_alias VALUES '(' valueList ')'  */
#line 202 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<InsertStmt>((yyvsp[-4].sv_table_ref), (yyvsp[-1].sv_vals));
    }
#line 1882 "yacc.tab.cpp"
    break;

  case 25: /* dml: DELETE FROM tbName_alias optWhereClause  */
#line 206 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DeleteStmt>((yyvsp[-1].sv_table_ref), (yyvsp[0].sv_conds));
    }
#line 1890 "yacc.tab.cpp"
    break;

  case 26: /* dml: UPDATE tbName_alias SET setClauses optWhereClause  */
#line 210 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<UpdateStmt>((yyvsp[-3].sv_table_ref), (yyvsp[-1].sv_set_clauses), (yyvsp[0].sv_conds));
    }
#line 1898 "yacc.tab.cpp"
    break;

  case 27: /* dml: SELECT selector FROM fromClause optWhereClause opt_group_clause opt_order_clause opt_limit  */
#line 214 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<SelectStmt>((yyvsp[-6].sv_cols), (yyvsp[-4].sv_node), (yyvsp[-3].sv_conds), (yyvsp[-1].sv_orderby_list), (yyvsp[-2].sv_groupby), (yyvsp[0].sv_int), 1);
    }
#line 1906 "yacc.tab.cpp"
    break;

  case 28: /* dml: SELECT selector FROM fromClause optWhereClause opt_group_clause opt_order_clause  */
#line 218 "yacc.y"
    {
        (yyval.sv_node) = std::make_shared<SelectStmt>((yyvsp[-5].sv_cols), (yyvsp[-3].sv_node), (yyvsp[-2].sv_conds), (yyvsp[0].sv_orderby_list), (yyvsp[-1].sv_groupby));
    }
#line 1914 "yacc.tab.cpp"
    break;

  case 29: /* fromClause: tableSource  */
#line 225 "yacc.y"
    {
        (yyval.sv_node) = (yyvsp[0].sv_node);
    }
#line 1922 "yacc.tab.cpp"
    break;

  case 30: /* tableSource: tbName_alias  */
#line 230 "yacc.y"
      {
          (yyval.sv_node) = std::static_pointer_cast<TreeNode>((yyvsp[0].sv_table_ref));
      }
#line 1930 "yacc.tab.cpp"
    break;

  case 31: /* tableSource: joinExpr  */
#line 234 "yacc.y"
      {
          (yyval.sv_node) = std::static_pointer_cast<TreeNode>((yyvsp[0].sv_join_expr));
      }
#line 1938 "yacc.tab.cpp"
    break;

  case 32: /* joinExpr: tableSource JOIN tbName_alias  */
#line 241 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
        {
        // 没有 ON 条件的 JOIN，创建空的条件列表
            std::vector<std::shared_ptr<BinaryExpr>> empty_conds;
            (yyval.sv_join_expr) = std::make_shared<JoinExpr>((yyvsp[-2].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[0].sv_table_ref)), empty_conds, INNER_JOIN);
        }
<<<<<<< HEAD
#line 1958 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 34: /* joinExpr: tableSource ',' tbName_alias  */
#line 251 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 1948 "yacc.tab.cpp"
    break;

  case 33: /* joinExpr: tableSource ',' tbName_alias  */
#line 247 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
        {
        // 逗号分隔的表也是一种隐式的笛卡尔积连接，没有 ON 条件
            std::vector<std::shared_ptr<BinaryExpr>> empty_conds;
            (yyval.sv_join_expr) = std::make_shared<JoinExpr>((yyvsp[-2].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[0].sv_table_ref)), empty_conds, INNER_JOIN);
        }
<<<<<<< HEAD
#line 1968 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 35: /* joinExpr: tableSource JOIN tbName_alias ON condition  */
#line 257 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 1958 "yacc.tab.cpp"
    break;

  case 34: /* joinExpr: tableSource JOIN tbName_alias ON condition  */
#line 253 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
      {
          std::vector<std::shared_ptr<BinaryExpr>> on_conds = { (yyvsp[0].sv_cond) };
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-4].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), on_conds, INNER_JOIN
          );
      }
<<<<<<< HEAD
#line 1979 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 36: /* joinExpr: tableSource LEFT JOIN tbName_alias ON condition  */
#line 264 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 1969 "yacc.tab.cpp"
    break;

  case 35: /* joinExpr: tableSource LEFT JOIN tbName_alias ON condition  */
#line 260 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
      {
          std::vector<std::shared_ptr<BinaryExpr>> on_conds = { (yyvsp[0].sv_cond) };
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-5].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), on_conds, LEFT_JOIN
          );
      }
<<<<<<< HEAD
#line 1990 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 37: /* joinExpr: tableSource RIGHT JOIN tbName_alias ON condition  */
#line 271 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 1980 "yacc.tab.cpp"
    break;

  case 36: /* joinExpr: tableSource RIGHT JOIN tbName_alias ON condition  */
#line 267 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
      {
          std::vector<std::shared_ptr<BinaryExpr>> on_conds = { (yyvsp[0].sv_cond) };
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-5].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), on_conds, RIGHT_JOIN
          );
      }
<<<<<<< HEAD
#line 2001 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 38: /* joinExpr: tableSource INNER JOIN tbName_alias ON condition  */
#line 278 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 1991 "yacc.tab.cpp"
    break;

  case 37: /* joinExpr: tableSource INNER JOIN tbName_alias ON condition  */
#line 274 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
      {
          std::vector<std::shared_ptr<BinaryExpr>> on_conds = { (yyvsp[0].sv_cond) };
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-5].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), on_conds, INNER_JOIN
          );
      }
<<<<<<< HEAD
#line 2012 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 39: /* joinExpr: tableSource SEMI JOIN tbName_alias ON condition  */
#line 285 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2002 "yacc.tab.cpp"
    break;

  case 38: /* joinExpr: tableSource SEMI JOIN tbName_alias ON condition  */
#line 281 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        std::vector<std::shared_ptr<BinaryExpr>> on_conds = { (yyvsp[0].sv_cond) };
        (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
            (yyvsp[-5].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), on_conds, SEMI_JOIN
        );
    }
<<<<<<< HEAD
#line 2023 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 40: /* joinExpr: tableSource JOIN tbName_alias ON whereClause  */
#line 294 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2013 "yacc.tab.cpp"
    break;

  case 39: /* joinExpr: tableSource JOIN tbName_alias ON whereClause  */
#line 290 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
      {
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-4].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), (yyvsp[0].sv_conds), INNER_JOIN
          );
      }
<<<<<<< HEAD
#line 2033 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 41: /* joinExpr: tableSource LEFT JOIN tbName_alias ON whereClause  */
#line 300 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2023 "yacc.tab.cpp"
    break;

  case 40: /* joinExpr: tableSource LEFT JOIN tbName_alias ON whereClause  */
#line 296 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
      {
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-5].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), (yyvsp[0].sv_conds), LEFT_JOIN
          );
      }
<<<<<<< HEAD
#line 2043 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 42: /* joinExpr: tableSource RIGHT JOIN tbName_alias ON whereClause  */
#line 306 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2033 "yacc.tab.cpp"
    break;

  case 41: /* joinExpr: tableSource RIGHT JOIN tbName_alias ON whereClause  */
#line 302 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
      {
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-5].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), (yyvsp[0].sv_conds), RIGHT_JOIN
          );
      }
<<<<<<< HEAD
#line 2053 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 43: /* joinExpr: tableSource SEMI JOIN tbName_alias ON whereClause  */
#line 312 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2043 "yacc.tab.cpp"
    break;

  case 42: /* joinExpr: tableSource SEMI JOIN tbName_alias ON whereClause  */
#line 308 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
      {
          (yyval.sv_join_expr) = std::make_shared<JoinExpr>(
              (yyvsp[-5].sv_node), std::static_pointer_cast<TreeNode>((yyvsp[-2].sv_table_ref)), (yyvsp[0].sv_conds), SEMI_JOIN
          );
      }
<<<<<<< HEAD
#line 2063 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 44: /* fieldList: field  */
#line 323 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_fields) = std::vector<std::shared_ptr<Field>>{(yyvsp[0].sv_field)};
    }
#line 2071 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 45: /* fieldList: fieldList ',' field  */
#line 327 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_fields).push_back((yyvsp[0].sv_field));
    }
#line 2079 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 46: /* colNameList: colName  */
#line 334 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_strs) = std::vector<std::string>{(yyvsp[0].sv_str)};
    }
#line 2087 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 47: /* colNameList: colNameList ',' colName  */
#line 338 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_strs).push_back((yyvsp[0].sv_str));
    }
#line 2095 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 48: /* field: colName type  */
#line 345 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_field) = std::make_shared<ColDef>((yyvsp[-1].sv_str), (yyvsp[0].sv_type_len));
    }
#line 2103 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 49: /* type: INT  */
#line 352 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_INT, sizeof(int));
    }
#line 2111 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 50: /* type: CHAR '(' VALUE_INT ')'  */
#line 356 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_STRING, (yyvsp[-1].sv_int));
    }
#line 2119 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 51: /* type: FLOAT  */
#line 360 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_FLOAT, sizeof(float));
    }
#line 2127 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 52: /* type: DATE  */
#line 364 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_DATE, 10*sizeof(char));
    }
#line 2135 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 53: /* type: TIMESTAMP  */
#line 369 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_TIMESTAMP, 19*sizeof(char));
    }
#line 2143 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 54: /* type: DATETIME  */
#line 374 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_TIMESTAMP, 19*sizeof(char));
    }
#line 2151 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 55: /* type: TIME  */
#line 379 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_TIME, 8*sizeof(char));
    }
#line 2159 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 56: /* type: YEAR  */
#line 384 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_YEAR, 4*sizeof(char));
    }
#line 2167 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 57: /* valueList: value  */
#line 391 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_vals) = std::vector<std::shared_ptr<Value>>{(yyvsp[0].sv_val)};
    }
#line 2175 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 58: /* valueList: valueList ',' value  */
#line 395 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_vals).push_back((yyvsp[0].sv_val));
    }
#line 2183 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 59: /* value: VALUE_INT  */
#line 402 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<IntLit>((yyvsp[0].sv_int));
    }
#line 2191 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 60: /* value: VALUE_FLOAT  */
#line 406 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<FloatLit>((yyvsp[0].sv_float));
    }
#line 2199 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 61: /* value: VALUE_STRING  */
#line 410 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<StringLit>((yyvsp[0].sv_str));
    }
#line 2207 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 62: /* value: VALUE_BOOL  */
#line 414 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<BoolLit>((yyvsp[0].sv_bool));
    }
#line 2215 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 63: /* condition: col op expr  */
#line 421 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_cond) = std::make_shared<BinaryExpr>((yyvsp[-2].sv_col), (yyvsp[-1].sv_comp_op), (yyvsp[0].sv_expr));
    }
#line 2223 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 64: /* optWhereClause: %empty  */
#line 427 "/Users/linshangjin/db/src/parser/yacc.y"
                      { /* ignore*/ }
#line 2229 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 65: /* optWhereClause: WHERE whereClause  */
#line 429 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_conds) = (yyvsp[0].sv_conds);
    }
#line 2237 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 66: /* whereClause: condition  */
#line 445 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_conds) = std::vector<std::shared_ptr<BinaryExpr>>{(yyvsp[0].sv_cond)};
    }
#line 2245 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 67: /* whereClause: whereClause AND condition  */
#line 449 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_conds).push_back((yyvsp[0].sv_cond));
    }
#line 2253 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 68: /* whereClause: col BETWEEN expr AND expr  */
#line 453 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2053 "yacc.tab.cpp"
    break;

  case 43: /* fieldList: field  */
#line 319 "yacc.y"
    {
        (yyval.sv_fields) = std::vector<std::shared_ptr<Field>>{(yyvsp[0].sv_field)};
    }
#line 2061 "yacc.tab.cpp"
    break;

  case 44: /* fieldList: fieldList ',' field  */
#line 323 "yacc.y"
    {
        (yyval.sv_fields).push_back((yyvsp[0].sv_field));
    }
#line 2069 "yacc.tab.cpp"
    break;

  case 45: /* colNameList: colName  */
#line 330 "yacc.y"
    {
        (yyval.sv_strs) = std::vector<std::string>{(yyvsp[0].sv_str)};
    }
#line 2077 "yacc.tab.cpp"
    break;

  case 46: /* colNameList: colNameList ',' colName  */
#line 334 "yacc.y"
    {
        (yyval.sv_strs).push_back((yyvsp[0].sv_str));
    }
#line 2085 "yacc.tab.cpp"
    break;

  case 47: /* field: colName type  */
#line 341 "yacc.y"
    {
        (yyval.sv_field) = std::make_shared<ColDef>((yyvsp[-1].sv_str), (yyvsp[0].sv_type_len));
    }
#line 2093 "yacc.tab.cpp"
    break;

  case 48: /* type: INT  */
#line 348 "yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_INT, sizeof(int));
    }
#line 2101 "yacc.tab.cpp"
    break;

  case 49: /* type: CHAR '(' VALUE_INT ')'  */
#line 352 "yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_STRING, (yyvsp[-1].sv_int));
    }
#line 2109 "yacc.tab.cpp"
    break;

  case 50: /* type: FLOAT  */
#line 356 "yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_FLOAT, sizeof(float));
    }
#line 2117 "yacc.tab.cpp"
    break;

  case 51: /* type: DATE  */
#line 360 "yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_DATE, 10*sizeof(char));
    }
#line 2125 "yacc.tab.cpp"
    break;

  case 52: /* type: TIMESTAMP  */
#line 365 "yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_TIMESTAMP, 19*sizeof(char));
    }
#line 2133 "yacc.tab.cpp"
    break;

  case 53: /* type: DATETIME  */
#line 370 "yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_TIMESTAMP, 19*sizeof(char));
    }
#line 2141 "yacc.tab.cpp"
    break;

  case 54: /* type: TIME  */
#line 375 "yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_TIME, 8*sizeof(char));
    }
#line 2149 "yacc.tab.cpp"
    break;

  case 55: /* type: YEAR  */
#line 380 "yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_YEAR, 4*sizeof(char));
    }
#line 2157 "yacc.tab.cpp"
    break;

  case 56: /* valueList: value  */
#line 387 "yacc.y"
    {
        (yyval.sv_vals) = std::vector<std::shared_ptr<Value>>{(yyvsp[0].sv_val)};
    }
#line 2165 "yacc.tab.cpp"
    break;

  case 57: /* valueList: valueList ',' value  */
#line 391 "yacc.y"
    {
        (yyval.sv_vals).push_back((yyvsp[0].sv_val));
    }
#line 2173 "yacc.tab.cpp"
    break;

  case 58: /* value: VALUE_INT  */
#line 398 "yacc.y"
    {
        (yyval.sv_val) = std::make_shared<IntLit>((yyvsp[0].sv_int));
    }
#line 2181 "yacc.tab.cpp"
    break;

  case 59: /* value: VALUE_FLOAT  */
#line 402 "yacc.y"
    {
        (yyval.sv_val) = std::make_shared<FloatLit>((yyvsp[0].sv_float));
    }
#line 2189 "yacc.tab.cpp"
    break;

  case 60: /* value: VALUE_STRING  */
#line 406 "yacc.y"
    {
        (yyval.sv_val) = std::make_shared<StringLit>((yyvsp[0].sv_str));
    }
#line 2197 "yacc.tab.cpp"
    break;

  case 61: /* value: VALUE_BOOL  */
#line 410 "yacc.y"
    {
        (yyval.sv_val) = std::make_shared<BoolLit>((yyvsp[0].sv_bool));
    }
#line 2205 "yacc.tab.cpp"
    break;

  case 62: /* condition: col op expr  */
#line 417 "yacc.y"
    {
        (yyval.sv_cond) = std::make_shared<BinaryExpr>((yyvsp[-2].sv_col), (yyvsp[-1].sv_comp_op), (yyvsp[0].sv_expr));
    }
#line 2213 "yacc.tab.cpp"
    break;

  case 63: /* optWhereClause: %empty  */
#line 423 "yacc.y"
                      { /* ignore*/ }
#line 2219 "yacc.tab.cpp"
    break;

  case 64: /* optWhereClause: WHERE whereClause  */
#line 425 "yacc.y"
    {
        (yyval.sv_conds) = (yyvsp[0].sv_conds);
    }
#line 2227 "yacc.tab.cpp"
    break;

  case 65: /* whereClause: condition  */
#line 441 "yacc.y"
    {
        (yyval.sv_conds) = std::vector<std::shared_ptr<BinaryExpr>>{(yyvsp[0].sv_cond)};
    }
#line 2235 "yacc.tab.cpp"
    break;

  case 66: /* whereClause: whereClause AND condition  */
#line 445 "yacc.y"
    {
        (yyval.sv_conds).push_back((yyvsp[0].sv_cond));
    }
#line 2243 "yacc.tab.cpp"
    break;

  case 67: /* whereClause: col BETWEEN expr AND expr  */
#line 449 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        // 创建大于等于条件: col >= expr1
        auto ge_cond = std::make_shared<BinaryExpr>((yyvsp[-4].sv_col), SV_OP_GE, (yyvsp[-2].sv_expr));
        // 创建小于等于条件: col <= expr2
        auto le_cond = std::make_shared<BinaryExpr>((yyvsp[-4].sv_col), SV_OP_LE, (yyvsp[0].sv_expr));
        
        (yyval.sv_conds) = std::vector<std::shared_ptr<BinaryExpr>>{ge_cond, le_cond};
    }
<<<<<<< HEAD
#line 2266 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 69: /* whereClause: whereClause AND col BETWEEN expr AND expr  */
#line 462 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2256 "yacc.tab.cpp"
    break;

  case 68: /* whereClause: whereClause AND col BETWEEN expr AND expr  */
#line 458 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        // 创建大于等于条件: col >= expr1
        auto ge_cond = std::make_shared<BinaryExpr>((yyvsp[-4].sv_col), SV_OP_GE, (yyvsp[-2].sv_expr));
        // 创建小于等于条件: col <= expr2
        auto le_cond = std::make_shared<BinaryExpr>((yyvsp[-4].sv_col), SV_OP_LE, (yyvsp[0].sv_expr));
        
        (yyval.sv_conds).push_back(ge_cond);
        (yyval.sv_conds).push_back(le_cond);
    }
<<<<<<< HEAD
#line 2280 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 70: /* col: opt_aggregate '(' tbName '.' colName ')'  */
#line 475 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2270 "yacc.tab.cpp"
    break;

  case 69: /* col: opt_aggregate '(' tbName '.' colName ')'  */
#line 471 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        (yyval.sv_col) = std::make_shared<Col>((yyvsp[-3].sv_str), (yyvsp[-1].sv_str));
        (yyval.sv_col)->aggr_type = (yyvsp[-5].sv_aggr_type);
    }
<<<<<<< HEAD
#line 2289 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 71: /* col: opt_aggregate '(' colName ')'  */
#line 481 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2279 "yacc.tab.cpp"
    break;

  case 70: /* col: opt_aggregate '(' colName ')'  */
#line 477 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[-1].sv_str));
        (yyval.sv_col)->aggr_type = (yyvsp[-3].sv_aggr_type);
    }
<<<<<<< HEAD
#line 2298 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 72: /* col: opt_aggregate '(' '*' ')'  */
#line 487 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2288 "yacc.tab.cpp"
    break;

  case 71: /* col: opt_aggregate '(' '*' ')'  */
#line 483 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        (yyval.sv_col) = std::make_shared<Col>("", "*");
        (yyval.sv_col)->aggr_type = (yyvsp[-3].sv_aggr_type);
    }
<<<<<<< HEAD
#line 2307 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 73: /* col: tbName '.' colName  */
#line 493 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>((yyvsp[-2].sv_str), (yyvsp[0].sv_str));
    }
#line 2315 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 74: /* col: colName  */
#line 497 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[0].sv_str));
    }
#line 2323 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 75: /* col: opt_aggregate '(' VALUE_INT ')'  */
#line 501 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2297 "yacc.tab.cpp"
    break;

  case 72: /* col: tbName '.' colName  */
#line 489 "yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>((yyvsp[-2].sv_str), (yyvsp[0].sv_str));
    }
#line 2305 "yacc.tab.cpp"
    break;

  case 73: /* col: colName  */
#line 493 "yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[0].sv_str));
    }
#line 2313 "yacc.tab.cpp"
    break;

  case 74: /* col: opt_aggregate '(' VALUE_INT ')'  */
#line 497 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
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
<<<<<<< HEAD
#line 2339 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 76: /* colList: col AS IDENTIFIER  */
#line 516 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2329 "yacc.tab.cpp"
    break;

  case 75: /* colList: col AS IDENTIFIER  */
#line 512 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        (yyvsp[-2].sv_col)->alias = (yyvsp[0].sv_str);
        (yyval.sv_cols) = std::vector<std::shared_ptr<Col>>{(yyvsp[-2].sv_col)};
    }
<<<<<<< HEAD
#line 2348 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 77: /* colList: col IDENTIFIER  */
#line 522 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2338 "yacc.tab.cpp"
    break;

  case 76: /* colList: col IDENTIFIER  */
#line 518 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        (yyvsp[-1].sv_col)->alias = (yyvsp[0].sv_str);
        (yyval.sv_cols) = std::vector<std::shared_ptr<Col>>{(yyvsp[-1].sv_col)};
    }
<<<<<<< HEAD
#line 2357 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 78: /* colList: col  */
#line 528 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_cols) = std::vector<std::shared_ptr<Col>>{(yyvsp[0].sv_col)};
    }
#line 2365 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 79: /* colList: colList ',' col AS IDENTIFIER  */
#line 532 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2347 "yacc.tab.cpp"
    break;

  case 77: /* colList: col  */
#line 524 "yacc.y"
    {
        (yyval.sv_cols) = std::vector<std::shared_ptr<Col>>{(yyvsp[0].sv_col)};
    }
#line 2355 "yacc.tab.cpp"
    break;

  case 78: /* colList: colList ',' col AS IDENTIFIER  */
#line 528 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        (yyvsp[-2].sv_col)->alias = (yyvsp[0].sv_str);
        (yyval.sv_cols).push_back((yyvsp[-2].sv_col));
    }
<<<<<<< HEAD
#line 2374 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 80: /* colList: colList ',' col IDENTIFIER  */
#line 537 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2364 "yacc.tab.cpp"
    break;

  case 79: /* colList: colList ',' col IDENTIFIER  */
#line 533 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        (yyvsp[-1].sv_col)->alias = (yyvsp[0].sv_str);
        (yyval.sv_cols).push_back((yyvsp[-1].sv_col));
    }
<<<<<<< HEAD
#line 2383 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 81: /* colList: colList ',' col  */
#line 542 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_cols).push_back((yyvsp[0].sv_col));
    }
#line 2391 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 82: /* op: '='  */
#line 549 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_EQ;
    }
#line 2399 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 83: /* op: '<'  */
#line 553 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_LT;
    }
#line 2407 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 84: /* op: '>'  */
#line 557 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_GT;
    }
#line 2415 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 85: /* op: NEQ  */
#line 561 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_NE;
    }
#line 2423 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 86: /* op: LEQ  */
#line 565 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_LE;
    }
#line 2431 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 87: /* op: GEQ  */
#line 569 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_GE;
    }
#line 2439 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 88: /* expr: value  */
#line 576 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_expr) = std::static_pointer_cast<Expr>((yyvsp[0].sv_val));
    }
#line 2447 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 89: /* expr: col  */
#line 580 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_expr) = std::static_pointer_cast<Expr>((yyvsp[0].sv_col));
    }
#line 2455 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 90: /* setClauses: setClause  */
#line 587 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_set_clauses) = std::vector<std::shared_ptr<SetClause>>{(yyvsp[0].sv_set_clause)};
    }
#line 2463 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 91: /* setClauses: setClauses ',' setClause  */
#line 591 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_set_clauses).push_back((yyvsp[0].sv_set_clause));
    }
#line 2471 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 92: /* setClause: colName '=' value  */
#line 598 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_set_clause) = std::make_shared<SetClause>((yyvsp[-2].sv_str), (yyvsp[0].sv_val));
    }
#line 2479 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 93: /* selector: '*'  */
#line 605 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_cols) = {};
    }
#line 2487 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 95: /* opt_order_clause: ORDER BY order_clause  */
#line 628 "/Users/linshangjin/db/src/parser/yacc.y"
    { 
        (yyval.sv_orderby_list) = (yyvsp[0].sv_orderby_list); 
    }
#line 2495 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 96: /* opt_order_clause: %empty  */
#line 631 "/Users/linshangjin/db/src/parser/yacc.y"
                      { /* ignore*/ }
#line 2501 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 97: /* order_clause: col opt_asc_desc  */
#line 636 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2373 "yacc.tab.cpp"
    break;

  case 80: /* colList: colList ',' col  */
#line 538 "yacc.y"
    {
        (yyval.sv_cols).push_back((yyvsp[0].sv_col));
    }
#line 2381 "yacc.tab.cpp"
    break;

  case 81: /* op: '='  */
#line 545 "yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_EQ;
    }
#line 2389 "yacc.tab.cpp"
    break;

  case 82: /* op: '<'  */
#line 549 "yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_LT;
    }
#line 2397 "yacc.tab.cpp"
    break;

  case 83: /* op: '>'  */
#line 553 "yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_GT;
    }
#line 2405 "yacc.tab.cpp"
    break;

  case 84: /* op: NEQ  */
#line 557 "yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_NE;
    }
#line 2413 "yacc.tab.cpp"
    break;

  case 85: /* op: LEQ  */
#line 561 "yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_LE;
    }
#line 2421 "yacc.tab.cpp"
    break;

  case 86: /* op: GEQ  */
#line 565 "yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_GE;
    }
#line 2429 "yacc.tab.cpp"
    break;

  case 87: /* expr: value  */
#line 572 "yacc.y"
    {
        (yyval.sv_expr) = std::static_pointer_cast<Expr>((yyvsp[0].sv_val));
    }
#line 2437 "yacc.tab.cpp"
    break;

  case 88: /* expr: col  */
#line 576 "yacc.y"
    {
        (yyval.sv_expr) = std::static_pointer_cast<Expr>((yyvsp[0].sv_col));
    }
#line 2445 "yacc.tab.cpp"
    break;

  case 89: /* setClauses: setClause  */
#line 583 "yacc.y"
    {
        (yyval.sv_set_clauses) = std::vector<std::shared_ptr<SetClause>>{(yyvsp[0].sv_set_clause)};
    }
#line 2453 "yacc.tab.cpp"
    break;

  case 90: /* setClauses: setClauses ',' setClause  */
#line 587 "yacc.y"
    {
        (yyval.sv_set_clauses).push_back((yyvsp[0].sv_set_clause));
    }
#line 2461 "yacc.tab.cpp"
    break;

  case 91: /* setClause: colName '=' value  */
#line 594 "yacc.y"
    {
        (yyval.sv_set_clause) = std::make_shared<SetClause>((yyvsp[-2].sv_str), (yyvsp[0].sv_val));
    }
#line 2469 "yacc.tab.cpp"
    break;

  case 92: /* selector: '*'  */
#line 601 "yacc.y"
    {
        (yyval.sv_cols) = {};
    }
#line 2477 "yacc.tab.cpp"
    break;

  case 94: /* opt_order_clause: ORDER BY order_clause  */
#line 624 "yacc.y"
    { 
        (yyval.sv_orderby_list) = (yyvsp[0].sv_orderby_list); 
    }
#line 2485 "yacc.tab.cpp"
    break;

  case 95: /* opt_order_clause: %empty  */
#line 627 "yacc.y"
                      { /* ignore*/ }
#line 2491 "yacc.tab.cpp"
    break;

  case 96: /* order_clause: col opt_asc_desc  */
#line 632 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    { 
        auto order_by = std::make_shared<OrderBy>((yyvsp[-1].sv_col), (yyvsp[0].sv_orderby_dir));
        (yyval.sv_orderby_list) = std::vector<std::shared_ptr<OrderBy>>{order_by};
    }
<<<<<<< HEAD
#line 2510 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 98: /* order_clause: order_clause ',' col opt_asc_desc  */
#line 641 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2500 "yacc.tab.cpp"
    break;

  case 97: /* order_clause: order_clause ',' col opt_asc_desc  */
#line 637 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        auto order_by = std::make_shared<OrderBy>((yyvsp[-1].sv_col), (yyvsp[0].sv_orderby_dir));
        (yyval.sv_orderby_list).push_back(order_by);
    }
<<<<<<< HEAD
#line 2519 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 99: /* opt_group_clause: GROUP BY colList  */
#line 649 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2509 "yacc.tab.cpp"
    break;

  case 98: /* opt_group_clause: HAVING whereClause  */
#line 645 "yacc.y"
    { 
        auto group_by = std::make_shared<GroupBy>(std::vector<std::shared_ptr<Col>>{},(yyvsp[0].sv_conds));
        (yyval.sv_groupby) = group_by;
    }
#line 2518 "yacc.tab.cpp"
    break;

  case 99: /* opt_group_clause: GROUP BY colList  */
#line 651 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    { 
        auto group_by = std::make_shared<GroupBy>((yyvsp[0].sv_cols));
        (yyval.sv_groupby) = group_by;
    }
<<<<<<< HEAD
#line 2528 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 100: /* opt_group_clause: GROUP BY colList HAVING whereClause  */
#line 654 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2527 "yacc.tab.cpp"
    break;

  case 100: /* opt_group_clause: GROUP BY colList HAVING whereClause  */
#line 656 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        auto group_by = std::make_shared<GroupBy>((yyvsp[-2].sv_cols), (yyvsp[0].sv_conds));
        (yyval.sv_groupby) = group_by;
    }
<<<<<<< HEAD
#line 2537 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 101: /* opt_group_clause: %empty  */
#line 658 "/Users/linshangjin/db/src/parser/yacc.y"
                      { /* ignore*/ }
#line 2543 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 102: /* opt_asc_desc: ASC  */
#line 663 "/Users/linshangjin/db/src/parser/yacc.y"
    { 
        (yyval.sv_orderby_dir) = OrderBy_ASC;     
    }
#line 2551 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 103: /* opt_asc_desc: DESC  */
#line 667 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_orderby_dir) = OrderBy_DESC;    
    }
#line 2559 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 104: /* opt_asc_desc: %empty  */
#line 671 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_orderby_dir) = OrderBy_DEFAULT; 
    }
#line 2567 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 105: /* opt_limit: LIMIT VALUE_INT  */
#line 678 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_int) = (yyvsp[0].sv_int);
    }
#line 2575 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 106: /* set_knob_type: ENABLE_NESTLOOP  */
#line 684 "/Users/linshangjin/db/src/parser/yacc.y"
                    { (yyval.sv_setKnobType) = EnableNestLoop; }
#line 2581 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 107: /* set_knob_type: ENABLE_SORTMERGE  */
#line 685 "/Users/linshangjin/db/src/parser/yacc.y"
                         { (yyval.sv_setKnobType) = EnableSortMerge; }
#line 2587 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 108: /* opt_aggregate: %empty  */
#line 689 "/Users/linshangjin/db/src/parser/yacc.y"
                { (yyval.sv_aggr_type) = NO_AGGR; }
#line 2593 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 109: /* opt_aggregate: MAX  */
#line 690 "/Users/linshangjin/db/src/parser/yacc.y"
          { (yyval.sv_aggr_type) = AGGR_TYPE_MAX; }
#line 2599 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 110: /* opt_aggregate: MIN  */
#line 691 "/Users/linshangjin/db/src/parser/yacc.y"
          { (yyval.sv_aggr_type) = AGGR_TYPE_MIN; }
#line 2605 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 111: /* opt_aggregate: SUM  */
#line 692 "/Users/linshangjin/db/src/parser/yacc.y"
          { (yyval.sv_aggr_type) = AGGR_TYPE_SUM; }
#line 2611 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 112: /* opt_aggregate: COUNT  */
#line 693 "/Users/linshangjin/db/src/parser/yacc.y"
            { (yyval.sv_aggr_type) = AGGR_TYPE_COUNT; }
#line 2617 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 113: /* opt_aggregate: AVG  */
#line 694 "/Users/linshangjin/db/src/parser/yacc.y"
          { (yyval.sv_aggr_type) = AGGR_TYPE_AVG; }
#line 2623 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 114: /* tbName_alias: tbName  */
#line 699 "/Users/linshangjin/db/src/parser/yacc.y"
    {
        (yyval.sv_table_ref) = std::make_shared<TableRef>((yyvsp[0].sv_str), "");
    }
#line 2631 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 115: /* tbName_alias: tbName AS IDENTIFIER  */
#line 703 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2536 "yacc.tab.cpp"
    break;

  case 101: /* opt_group_clause: %empty  */
#line 660 "yacc.y"
                      { /* ignore*/ }
#line 2542 "yacc.tab.cpp"
    break;

  case 102: /* opt_asc_desc: ASC  */
#line 665 "yacc.y"
    { 
        (yyval.sv_orderby_dir) = OrderBy_ASC;     
    }
#line 2550 "yacc.tab.cpp"
    break;

  case 103: /* opt_asc_desc: DESC  */
#line 669 "yacc.y"
    {
        (yyval.sv_orderby_dir) = OrderBy_DESC;    
    }
#line 2558 "yacc.tab.cpp"
    break;

  case 104: /* opt_asc_desc: %empty  */
#line 673 "yacc.y"
    {
        (yyval.sv_orderby_dir) = OrderBy_DEFAULT; 
    }
#line 2566 "yacc.tab.cpp"
    break;

  case 105: /* opt_limit: LIMIT VALUE_INT  */
#line 680 "yacc.y"
    {
        (yyval.sv_int) = (yyvsp[0].sv_int);
    }
#line 2574 "yacc.tab.cpp"
    break;

  case 106: /* set_knob_type: ENABLE_NESTLOOP  */
#line 686 "yacc.y"
                    { (yyval.sv_setKnobType) = EnableNestLoop; }
#line 2580 "yacc.tab.cpp"
    break;

  case 107: /* set_knob_type: ENABLE_SORTMERGE  */
#line 687 "yacc.y"
                         { (yyval.sv_setKnobType) = EnableSortMerge; }
#line 2586 "yacc.tab.cpp"
    break;

  case 108: /* opt_aggregate: %empty  */
#line 691 "yacc.y"
                { (yyval.sv_aggr_type) = NO_AGGR; }
#line 2592 "yacc.tab.cpp"
    break;

  case 109: /* opt_aggregate: MAX  */
#line 692 "yacc.y"
          { (yyval.sv_aggr_type) = AGGR_TYPE_MAX; }
#line 2598 "yacc.tab.cpp"
    break;

  case 110: /* opt_aggregate: MIN  */
#line 693 "yacc.y"
          { (yyval.sv_aggr_type) = AGGR_TYPE_MIN; }
#line 2604 "yacc.tab.cpp"
    break;

  case 111: /* opt_aggregate: SUM  */
#line 694 "yacc.y"
          { (yyval.sv_aggr_type) = AGGR_TYPE_SUM; }
#line 2610 "yacc.tab.cpp"
    break;

  case 112: /* opt_aggregate: COUNT  */
#line 695 "yacc.y"
            { (yyval.sv_aggr_type) = AGGR_TYPE_COUNT; }
#line 2616 "yacc.tab.cpp"
    break;

  case 113: /* opt_aggregate: AVG  */
#line 696 "yacc.y"
          { (yyval.sv_aggr_type) = AGGR_TYPE_AVG; }
#line 2622 "yacc.tab.cpp"
    break;

  case 114: /* tbName_alias: tbName  */
#line 701 "yacc.y"
    {
        (yyval.sv_table_ref) = std::make_shared<TableRef>((yyvsp[0].sv_str), "");
    }
#line 2630 "yacc.tab.cpp"
    break;

  case 115: /* tbName_alias: tbName AS IDENTIFIER  */
#line 705 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        (yyval.sv_table_ref) = std::make_shared<TableRef>((yyvsp[-2].sv_str), (yyvsp[0].sv_str));
        // delete $3;  // 避免内存泄漏？？？为什么需要
    }
<<<<<<< HEAD
#line 2640 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;

  case 116: /* tbName_alias: tbName IDENTIFIER  */
#line 708 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 2639 "yacc.tab.cpp"
    break;

  case 116: /* tbName_alias: tbName IDENTIFIER  */
#line 710 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51
    {
        (yyval.sv_table_ref) = std::make_shared<TableRef>((yyvsp[-1].sv_str), (yyvsp[0].sv_str));
        // delete $2;  // 避免内存泄漏
    }
<<<<<<< HEAD
#line 2649 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
    break;


#line 2653 "/Users/linshangjin/db/src/parser/yacc.tab.cpp"
=======
#line 2648 "yacc.tab.cpp"
    break;


#line 2652 "yacc.tab.cpp"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51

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

<<<<<<< HEAD
#line 716 "/Users/linshangjin/db/src/parser/yacc.y"
=======
#line 718 "yacc.y"
>>>>>>> 921bc0a01617be53cd3161af81450b0b06600a51

