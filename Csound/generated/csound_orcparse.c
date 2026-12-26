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
#define YYPURE 1

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1


/* Substitute the variable and function names.  */
#define yyparse         csound_orcparse
#define yylex           csound_orclex
#define yyerror         csound_orcerror
#define yydebug         csound_orcdebug
#define yynerrs         csound_orcnerrs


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

#include "csound_orcparse.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_NEWLINE = 3,                    /* NEWLINE  */
  YYSYMBOL_S_NEQ = 4,                      /* S_NEQ  */
  YYSYMBOL_S_AND = 5,                      /* S_AND  */
  YYSYMBOL_S_OR = 6,                       /* S_OR  */
  YYSYMBOL_S_LT = 7,                       /* S_LT  */
  YYSYMBOL_S_LE = 8,                       /* S_LE  */
  YYSYMBOL_S_EQ = 9,                       /* S_EQ  */
  YYSYMBOL_S_ADDIN = 10,                   /* S_ADDIN  */
  YYSYMBOL_S_SUBIN = 11,                   /* S_SUBIN  */
  YYSYMBOL_S_MULIN = 12,                   /* S_MULIN  */
  YYSYMBOL_S_DIVIN = 13,                   /* S_DIVIN  */
  YYSYMBOL_S_GT = 14,                      /* S_GT  */
  YYSYMBOL_S_GE = 15,                      /* S_GE  */
  YYSYMBOL_S_BITSHIFT_LEFT = 16,           /* S_BITSHIFT_LEFT  */
  YYSYMBOL_S_BITSHIFT_RIGHT = 17,          /* S_BITSHIFT_RIGHT  */
  YYSYMBOL_LABEL_TOKEN = 18,               /* LABEL_TOKEN  */
  YYSYMBOL_IF_TOKEN = 19,                  /* IF_TOKEN  */
  YYSYMBOL_DECLARE_TOKEN = 20,             /* DECLARE_TOKEN  */
  YYSYMBOL_UDO_TOKEN = 21,                 /* UDO_TOKEN  */
  YYSYMBOL_UDOSTART_DEFINITION = 22,       /* UDOSTART_DEFINITION  */
  YYSYMBOL_UDOEND_TOKEN = 23,              /* UDOEND_TOKEN  */
  YYSYMBOL_UDO_ANS_TOKEN = 24,             /* UDO_ANS_TOKEN  */
  YYSYMBOL_UDO_ARGS_TOKEN = 25,            /* UDO_ARGS_TOKEN  */
  YYSYMBOL_UDO_IDENT = 26,                 /* UDO_IDENT  */
  YYSYMBOL_VOID_TOKEN = 27,                /* VOID_TOKEN  */
  YYSYMBOL_ERROR_TOKEN = 28,               /* ERROR_TOKEN  */
  YYSYMBOL_T_OPCALL = 29,                  /* T_OPCALL  */
  YYSYMBOL_T_FUNCTION = 30,                /* T_FUNCTION  */
  YYSYMBOL_T_ASSIGNMENT = 31,              /* T_ASSIGNMENT  */
  YYSYMBOL_STRUCT_TOKEN = 32,              /* STRUCT_TOKEN  */
  YYSYMBOL_INSTR_TOKEN = 33,               /* INSTR_TOKEN  */
  YYSYMBOL_ENDIN_TOKEN = 34,               /* ENDIN_TOKEN  */
  YYSYMBOL_GOTO_TOKEN = 35,                /* GOTO_TOKEN  */
  YYSYMBOL_KGOTO_TOKEN = 36,               /* KGOTO_TOKEN  */
  YYSYMBOL_IGOTO_TOKEN = 37,               /* IGOTO_TOKEN  */
  YYSYMBOL_STRING_TOKEN = 38,              /* STRING_TOKEN  */
  YYSYMBOL_T_IDENT = 39,                   /* T_IDENT  */
  YYSYMBOL_T_IDENTB = 40,                  /* T_IDENTB  */
  YYSYMBOL_T_TYPED_IDENT = 41,             /* T_TYPED_IDENT  */
  YYSYMBOL_T_TYPED_IDENTB = 42,            /* T_TYPED_IDENTB  */
  YYSYMBOL_T_MEMBER_IDENT = 43,            /* T_MEMBER_IDENT  */
  YYSYMBOL_T_PLUS_IDENT = 44,              /* T_PLUS_IDENT  */
  YYSYMBOL_INTEGER_TOKEN = 45,             /* INTEGER_TOKEN  */
  YYSYMBOL_NUMBER_TOKEN = 46,              /* NUMBER_TOKEN  */
  YYSYMBOL_THEN_TOKEN = 47,                /* THEN_TOKEN  */
  YYSYMBOL_ITHEN_TOKEN = 48,               /* ITHEN_TOKEN  */
  YYSYMBOL_KTHEN_TOKEN = 49,               /* KTHEN_TOKEN  */
  YYSYMBOL_ELSEIF_TOKEN = 50,              /* ELSEIF_TOKEN  */
  YYSYMBOL_ELSE_TOKEN = 51,                /* ELSE_TOKEN  */
  YYSYMBOL_ENDIF_TOKEN = 52,               /* ENDIF_TOKEN  */
  YYSYMBOL_UNTIL_TOKEN = 53,               /* UNTIL_TOKEN  */
  YYSYMBOL_WHILE_TOKEN = 54,               /* WHILE_TOKEN  */
  YYSYMBOL_DO_TOKEN = 55,                  /* DO_TOKEN  */
  YYSYMBOL_OD_TOKEN = 56,                  /* OD_TOKEN  */
  YYSYMBOL_BREAK_TOKEN = 57,               /* BREAK_TOKEN  */
  YYSYMBOL_CONTINUE_TOKEN = 58,            /* CONTINUE_TOKEN  */
  YYSYMBOL_SWITCH_TOKEN = 59,              /* SWITCH_TOKEN  */
  YYSYMBOL_CASE_TOKEN = 60,                /* CASE_TOKEN  */
  YYSYMBOL_DEFAULT_TOKEN = 61,             /* DEFAULT_TOKEN  */
  YYSYMBOL_ENDSW_TOKEN = 62,               /* ENDSW_TOKEN  */
  YYSYMBOL_FOR_TOKEN = 63,                 /* FOR_TOKEN  */
  YYSYMBOL_IN_TOKEN = 64,                  /* IN_TOKEN  */
  YYSYMBOL_TRUE_TOKEN = 65,                /* TRUE_TOKEN  */
  YYSYMBOL_FALSE_TOKEN = 66,               /* FALSE_TOKEN  */
  YYSYMBOL_TRUEK_TOKEN = 67,               /* TRUEK_TOKEN  */
  YYSYMBOL_FALSEK_TOKEN = 68,              /* FALSEK_TOKEN  */
  YYSYMBOL_S_ELIPSIS2 = 69,                /* S_ELIPSIS2  */
  YYSYMBOL_T_ARRAY = 70,                   /* T_ARRAY  */
  YYSYMBOL_T_ARRAY_IDENT = 71,             /* T_ARRAY_IDENT  */
  YYSYMBOL_T_DECLARE = 72,                 /* T_DECLARE  */
  YYSYMBOL_STRUCT_EXPR = 73,               /* STRUCT_EXPR  */
  YYSYMBOL_74_ = 74,                       /* '?'  */
  YYSYMBOL_75_ = 75,                       /* '='  */
  YYSYMBOL_76_ = 76,                       /* '|'  */
  YYSYMBOL_77_ = 77,                       /* '#'  */
  YYSYMBOL_78_ = 78,                       /* '&'  */
  YYSYMBOL_79_ = 79,                       /* '+'  */
  YYSYMBOL_80_ = 80,                       /* '-'  */
  YYSYMBOL_81_ = 81,                       /* '*'  */
  YYSYMBOL_82_ = 82,                       /* '/'  */
  YYSYMBOL_83_ = 83,                       /* '%'  */
  YYSYMBOL_84_ = 84,                       /* '^'  */
  YYSYMBOL_S_UNOT = 85,                    /* S_UNOT  */
  YYSYMBOL_S_UMINUS = 86,                  /* S_UMINUS  */
  YYSYMBOL_S_UPLUS = 87,                   /* S_UPLUS  */
  YYSYMBOL_T_HIGHEST = 88,                 /* T_HIGHEST  */
  YYSYMBOL_89_ = 89,                       /* ','  */
  YYSYMBOL_90_ = 90,                       /* ':'  */
  YYSYMBOL_91_ = 91,                       /* '('  */
  YYSYMBOL_92_ = 92,                       /* ')'  */
  YYSYMBOL_93_ = 93,                       /* '['  */
  YYSYMBOL_94_ = 94,                       /* ']'  */
  YYSYMBOL_95_ = 95,                       /* '.'  */
  YYSYMBOL_96_ = 96,                       /* '~'  */
  YYSYMBOL_97_ = 97,                       /* '!'  */
  YYSYMBOL_YYACCEPT = 98,                  /* $accept  */
  YYSYMBOL_orcfile = 99,                   /* orcfile  */
  YYSYMBOL_root_statement_list = 100,      /* root_statement_list  */
  YYSYMBOL_root_statement = 101,           /* root_statement  */
  YYSYMBOL_struct_definition = 102,        /* struct_definition  */
  YYSYMBOL_struct_arg_list = 103,          /* struct_arg_list  */
  YYSYMBOL_struct_arg = 104,               /* struct_arg  */
  YYSYMBOL_instr_definition = 105,         /* instr_definition  */
  YYSYMBOL_106_1 = 106,                    /* $@1  */
  YYSYMBOL_instr_id_list = 107,            /* instr_id_list  */
  YYSYMBOL_instr_id = 108,                 /* instr_id  */
  YYSYMBOL_udo_definition = 109,           /* udo_definition  */
  YYSYMBOL_udo_arg_list = 110,             /* udo_arg_list  */
  YYSYMBOL_udo_out_arg_list = 111,         /* udo_out_arg_list  */
  YYSYMBOL_out_type_list = 112,            /* out_type_list  */
  YYSYMBOL_out_type = 113,                 /* out_type  */
  YYSYMBOL_opcall = 114,                   /* opcall  */
  YYSYMBOL_legacy_no_output_call = 115,    /* legacy_no_output_call  */
  YYSYMBOL_legacy_initial_comma = 116,     /* legacy_initial_comma  */
  YYSYMBOL_legacy_first_arg = 117,         /* legacy_first_arg  */
  YYSYMBOL_legacy_arg_tail = 118,          /* legacy_arg_tail  */
  YYSYMBOL_function_call = 119,            /* function_call  */
  YYSYMBOL_statement_list = 120,           /* statement_list  */
  YYSYMBOL_statement = 121,                /* statement  */
  YYSYMBOL_if_goto = 122,                  /* if_goto  */
  YYSYMBOL_if_then = 123,                  /* if_then  */
  YYSYMBOL_if_then_base = 124,             /* if_then_base  */
  YYSYMBOL_elseif_list = 125,              /* elseif_list  */
  YYSYMBOL_elseif = 126,                   /* elseif  */
  YYSYMBOL_until = 127,                    /* until  */
  YYSYMBOL_while = 128,                    /* while  */
  YYSYMBOL_case = 129,                     /* case  */
  YYSYMBOL_case_list = 130,                /* case_list  */
  YYSYMBOL_switch = 131,                   /* switch  */
  YYSYMBOL_for_var = 132,                  /* for_var  */
  YYSYMBOL_for_in = 133,                   /* for_in  */
  YYSYMBOL_declare_definition = 134,       /* declare_definition  */
  YYSYMBOL_expr_list = 135,                /* expr_list  */
  YYSYMBOL_expr = 136,                     /* expr  */
  YYSYMBOL_gen_array = 137,                /* gen_array  */
  YYSYMBOL_slice_array = 138,              /* slice_array  */
  YYSYMBOL_static_array = 139,             /* static_array  */
  YYSYMBOL_array_expr = 140,               /* array_expr  */
  YYSYMBOL_struct_expr = 141,              /* struct_expr  */
  YYSYMBOL_ternary_expr = 142,             /* ternary_expr  */
  YYSYMBOL_unary_expr = 143,               /* unary_expr  */
  YYSYMBOL_binary_expr = 144,              /* binary_expr  */
  YYSYMBOL_out_arg_list = 145,             /* out_arg_list  */
  YYSYMBOL_multi_out_arg_list = 146,       /* multi_out_arg_list  */
  YYSYMBOL_out_arg = 147,                  /* out_arg  */
  YYSYMBOL_out_arg_list_array = 148,       /* out_arg_list_array  */
  YYSYMBOL_array_identifier = 149,         /* array_identifier  */
  YYSYMBOL_assignment = 150,               /* assignment  */
  YYSYMBOL_assignment_array = 151,         /* assignment_array  */
  YYSYMBOL_in = 152,                       /* in  */
  YYSYMBOL_then = 153,                     /* then  */
  YYSYMBOL_goto = 154,                     /* goto  */
  YYSYMBOL_optnewline = 155,               /* optnewline  */
  YYSYMBOL_string = 156,                   /* string  */
  YYSYMBOL_false_const = 157,              /* false_const  */
  YYSYMBOL_true_const = 158,               /* true_const  */
  YYSYMBOL_number = 159,                   /* number  */
  YYSYMBOL_integer = 160,                  /* integer  */
  YYSYMBOL_plus_identifier = 161,          /* plus_identifier  */
  YYSYMBOL_typed_identifier = 162,         /* typed_identifier  */
  YYSYMBOL_typed_identifierb = 163,        /* typed_identifierb  */
  YYSYMBOL_identifier = 164,               /* identifier  */
  YYSYMBOL_identifierb = 165               /* identifierb  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;


/* Second part of user prologue.  */
#line 160 "Engine/csound_orc.y"

#ifndef NULL
#define NULL 0L
#endif
#include "csoundCore.h"
#include <ctype.h>
#include <string.h>
#include "namedins.h"

#include "csound_orc.h"
#include "parse_param.h"

    extern TREE* parser_append(CSOUND * csound, TREE *first, TREE *newlast);
    extern int csound_orclex(YYSTYPE *, CSOUND *, void *);
    extern void print_tree(CSOUND *, char *msg, TREE *);
    extern void csound_orcerror(PARSE_PARM *, void *, CSOUND *,
                                TREE**, const char*);
    extern ORCTOKEN *lookup_token(CSOUND*,char*,void*);
#define LINE csound_orcget_lineno(scanner)
#define LOCN csound_orcget_locn(scanner)
    extern uint64_t csound_orcget_locn(void *);
    extern int csound_orcget_lineno(void *);
    extern char LEGACY_OPCODE_COMMA;
    extern TREE* make_opcall_from_func_start(CSOUND*, int32_t, uint64_t, int32_t, TREE*, TREE*);
    extern TREE* make_legacy_no_output_call(CSOUND*, TREE*, TREE*);

#line 300 "csound_orcparse.c"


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
typedef yytype_int16 yy_state_t;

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
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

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
#define YYFINAL  3
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   3766

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  98
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  68
/* YYNRULES -- Number of rules.  */
#define YYNRULES  245
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  489

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   332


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
       2,     2,     2,    97,     2,    77,     2,    83,    78,     2,
      91,    92,    81,    79,    89,    80,    95,    82,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,    90,     2,
       2,    75,     2,    74,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,    93,     2,    94,    84,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,    76,     2,    96,     2,     2,     2,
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
      65,    66,    67,    68,    69,    70,    71,    72,    73,    85,
      86,    87,    88
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   188,   188,   202,   205,   208,   209,   210,   211,   212,
     217,   221,   223,   225,   228,   229,   230,   233,   232,   239,
     246,   248,   251,   252,   253,   257,   280,   291,   302,   316,
     318,   320,   324,   326,   328,   330,   333,   335,   338,   339,
     348,   353,   358,   363,   368,   375,   387,   392,   397,   402,
     409,   421,   423,   425,   427,   429,   431,   433,   435,   437,
     439,   441,   446,   448,   450,   457,   461,   462,   465,   466,
     469,   473,   476,   480,   485,   489,   490,   500,   515,   530,
     531,   538,   539,   540,   541,   542,   543,   544,   546,   548,
     550,   556,   564,   566,   569,   572,   586,   591,   599,   602,
     607,   613,   619,   625,   632,   639,   640,   646,   654,   655,
     658,   664,   673,   682,   684,   686,   689,   690,   692,   693,
     694,   695,   696,   697,   698,   699,   700,   701,   702,   703,
     704,   705,   706,   707,   711,   721,   728,   737,   743,   750,
     759,   766,   774,   779,   783,   789,   796,   816,   822,   840,
     844,   854,   857,   858,   859,   862,   864,   865,   867,   868,
     872,   873,   895,   898,   899,   900,   901,   902,   903,   904,
     905,   906,   907,   909,   910,   911,   912,   913,   914,   915,
     916,   917,   918,   919,   920,   921,   922,   923,   924,   925,
     926,   927,   928,   929,   930,   931,   932,   933,   934,   935,
     937,   938,   940,   944,   945,   948,   952,   953,   954,   955,
     958,   960,   963,   968,   973,   997,   999,  1001,  1003,  1005,
    1010,  1012,  1016,  1020,  1024,  1030,  1033,  1035,  1037,  1041,
    1043,  1045,  1049,  1050,  1053,  1057,  1060,  1066,  1069,  1075,
    1079,  1087,  1093,  1097,  1101,  1105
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
  "\"end of file\"", "error", "\"invalid token\"", "NEWLINE", "S_NEQ",
  "S_AND", "S_OR", "S_LT", "S_LE", "S_EQ", "S_ADDIN", "S_SUBIN", "S_MULIN",
  "S_DIVIN", "S_GT", "S_GE", "S_BITSHIFT_LEFT", "S_BITSHIFT_RIGHT",
  "LABEL_TOKEN", "IF_TOKEN", "DECLARE_TOKEN", "UDO_TOKEN",
  "UDOSTART_DEFINITION", "UDOEND_TOKEN", "UDO_ANS_TOKEN", "UDO_ARGS_TOKEN",
  "UDO_IDENT", "VOID_TOKEN", "ERROR_TOKEN", "T_OPCALL", "T_FUNCTION",
  "T_ASSIGNMENT", "STRUCT_TOKEN", "INSTR_TOKEN", "ENDIN_TOKEN",
  "GOTO_TOKEN", "KGOTO_TOKEN", "IGOTO_TOKEN", "STRING_TOKEN", "T_IDENT",
  "T_IDENTB", "T_TYPED_IDENT", "T_TYPED_IDENTB", "T_MEMBER_IDENT",
  "T_PLUS_IDENT", "INTEGER_TOKEN", "NUMBER_TOKEN", "THEN_TOKEN",
  "ITHEN_TOKEN", "KTHEN_TOKEN", "ELSEIF_TOKEN", "ELSE_TOKEN",
  "ENDIF_TOKEN", "UNTIL_TOKEN", "WHILE_TOKEN", "DO_TOKEN", "OD_TOKEN",
  "BREAK_TOKEN", "CONTINUE_TOKEN", "SWITCH_TOKEN", "CASE_TOKEN",
  "DEFAULT_TOKEN", "ENDSW_TOKEN", "FOR_TOKEN", "IN_TOKEN", "TRUE_TOKEN",
  "FALSE_TOKEN", "TRUEK_TOKEN", "FALSEK_TOKEN", "S_ELIPSIS2", "T_ARRAY",
  "T_ARRAY_IDENT", "T_DECLARE", "STRUCT_EXPR", "'?'", "'='", "'|'", "'#'",
  "'&'", "'+'", "'-'", "'*'", "'/'", "'%'", "'^'", "S_UNOT", "S_UMINUS",
  "S_UPLUS", "T_HIGHEST", "','", "':'", "'('", "')'", "'['", "']'", "'.'",
  "'~'", "'!'", "$accept", "orcfile", "root_statement_list",
  "root_statement", "struct_definition", "struct_arg_list", "struct_arg",
  "instr_definition", "$@1", "instr_id_list", "instr_id", "udo_definition",
  "udo_arg_list", "udo_out_arg_list", "out_type_list", "out_type",
  "opcall", "legacy_no_output_call", "legacy_initial_comma",
  "legacy_first_arg", "legacy_arg_tail", "function_call", "statement_list",
  "statement", "if_goto", "if_then", "if_then_base", "elseif_list",
  "elseif", "until", "while", "case", "case_list", "switch", "for_var",
  "for_in", "declare_definition", "expr_list", "expr", "gen_array",
  "slice_array", "static_array", "array_expr", "struct_expr",
  "ternary_expr", "unary_expr", "binary_expr", "out_arg_list",
  "multi_out_arg_list", "out_arg", "out_arg_list_array",
  "array_identifier", "assignment", "assignment_array", "in", "then",
  "goto", "optnewline", "string", "false_const", "true_const", "number",
  "integer", "plus_identifier", "typed_identifier", "typed_identifierb",
  "identifier", "identifierb", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-316)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-234)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -316,    87,  3045,  -316,  -316,  -316,  3669,    -9,    -9,    -9,
      91,  -316,  -316,  -316,  -316,  -316,  -316,  -316,  3669,  3669,
    -316,  -316,  3669,   118,  -316,  -316,  -316,  -316,  -316,  -316,
      42,    23,  -316,  -316,  -316,   258,  -316,  -316,  -316,  -316,
    -316,   106,   116,  2919,    58,  -316,  2979,    84,    -9,    90,
    3417,     0,  3453,  -316,  -316,  -316,  -316,  -316,  -316,  -316,
    1711,  1771,  1814,  3669,  1857,  1900,   120,  2590,  -316,  -316,
    -316,   106,   116,  -316,  -316,  -316,  -316,  -316,  -316,  -316,
    -316,   182,   129,   190,   118,   150,   113,     1,  -316,  -316,
    -316,  -316,  2695,  2725,  2366,   -49,  -316,  -316,  -316,  3669,
    -316,  3669,  3669,  3669,  3669,  3669,  3669,  3669,  3669,  3669,
    3669,  3669,  3412,   165,   264,  -316,  3669,    -9,  3669,   139,
    -316,  -316,  -316,  -316,  -316,   229,    46,    30,  2642,  3669,
    2030,  -316,  -316,  -316,  -316,  -316,  -316,   139,   149,    32,
    3669,  2090,   131,   254,   164,  -316,   -69,  -316,  3489,   139,
    -316,   108,  -316,   207,  -316,   207,  -316,  2193,   -77,  2747,
    -316,   171,  -316,   171,   704,   928,   937,   997,  1057,  1066,
    1126,  1186,  1195,  1255,  -316,  -316,  -316,  1943,  1315,  1324,
    1384,  1444,  1453,  1513,  1573,  1582,  1642,  1702,  3525,   262,
     246,  3561,   221,   211,   276,    19,   217,  -316,    84,    90,
     219,  -316,  -316,  -316,   173,  3412,  3412,   124,  -316,   118,
    3669,    33,    35,    39,    40,    45,    57,    59,    71,    72,
      73,  2386,  2614,  3070,  -316,  -316,  3412,   318,  -316,  2407,
    -316,  2488,   120,   231,   233,   244,   120,   106,  -316,   225,
     333,  -316,  2150,    74,  -316,    42,  3561,    75,   231,   233,
     334,  -316,    76,  -316,    42,    77,  -316,  -316,  -316,  -316,
    -316,  2509,   231,   233,  -316,  -316,  -316,  -316,  3669,  -316,
    3669,  -316,  3669,  -316,  3669,  -316,  3669,  -316,  3669,  -316,
    3669,  -316,  3669,  -316,  3669,  -316,  3669,  -316,  3669,  -316,
    2218,  -316,  3669,  -316,  3669,  -316,  3669,  -316,  3669,  -316,
    3669,  -316,  3669,  -316,  3669,  -316,  3669,  -316,  3669,  -316,
    3669,  3669,  2777,  3412,   337,  3669,  2274,  -316,   130,  -316,
     158,   114,   256,   253,   117,   241,   252,  3412,  -316,  3112,
    3137,   124,  3669,   344,  -316,   270,   284,  2828,  -316,  -316,
    -316,  -316,  -316,  -316,  -316,  -316,  -316,  -316,  -316,   346,
     348,  -316,  3179,  -316,  -316,  -316,  3669,    42,   349,  -316,
    3669,  2642,  -316,  3669,  2244,  -316,  -316,  -316,  3669,  -316,
    -316,   -76,   287,   839,   839,   287,   287,   287,   287,   287,
     214,   214,  -316,  1986,   287,   155,   442,   474,   207,   207,
     -68,   -68,   -68,   171,   -65,  3597,  3412,  -316,   -62,  3633,
     229,  -316,  -316,  -316,   135,   350,  -316,    84,    90,   219,
     328,   114,   114,   354,   118,  -316,  3209,  -316,  -316,   132,
      78,  3412,  -316,  -316,  3669,  3412,  3412,  -316,   355,  3669,
    -316,  2642,    80,    86,  -316,  -316,  2642,  -316,  -316,   -55,
    -316,  -316,    60,   106,  -316,   194,  -316,  -316,   356,   357,
     358,  3412,  -316,   370,  3412,  3412,  2870,  3238,  3412,  -316,
     286,  -316,  -316,  -316,  -316,   118,  -316,  3412,  3412,  3412,
    3267,  -316,  3412,  3412,  -316,  -316,  3296,  3325,  3354,   373,
    3383,   374,   376,   378,  -316,  -316,  -316,  -316,  -316
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_uint8 yydefact[] =
{
       4,     0,     2,     1,    90,    89,     0,     0,     0,     0,
       0,   229,   230,   231,   244,   245,   242,   243,     0,     0,
      87,    88,     0,     0,     3,     8,     6,     7,    79,    61,
     233,     0,     5,    81,    82,     0,    83,    84,    85,    86,
       9,   211,   209,     0,   203,   204,     0,   208,     0,   207,
       0,   206,     0,   234,   240,   239,   237,   235,   238,   236,
       0,     0,     0,     0,     0,     0,   116,     0,   128,   130,
     129,   127,   131,   120,   121,   122,   126,   133,   132,   125,
     124,   123,     0,     0,     0,     0,     0,     0,    21,    22,
      24,    23,     0,     0,     0,     0,   109,   108,   232,     0,
      51,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    76,     0,     0,    98,     0,     0,     0,     0,
     216,   217,   219,   218,   215,    65,     0,     0,   115,     0,
     123,    62,   221,   222,   224,   223,   220,     0,     0,     0,
       0,   123,     0,     0,     0,    71,     0,    40,     0,     0,
      73,     0,   162,   161,   160,   159,   119,     0,     0,   115,
     156,   155,   158,   157,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   226,   228,   227,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    10,    13,    16,    15,
      14,    19,   241,    17,     0,    76,    76,     0,   225,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    75,    92,    76,     0,    97,     0,
     147,     0,     0,   146,   145,    69,    66,    67,   205,   206,
       0,    41,     0,     0,    45,   233,     0,     0,   210,     0,
       0,    46,     0,    50,   233,     0,   212,    80,   214,    70,
     213,     0,   148,   150,    72,   118,   117,   141,     0,   172,
       0,   182,     0,   184,     0,   180,     0,   168,     0,   176,
       0,   178,     0,   170,     0,   200,     0,   202,     0,   154,
       0,   174,     0,   194,     0,   198,     0,   196,     0,   164,
       0,   166,     0,   186,     0,   188,     0,   192,     0,   190,
       0,     0,     0,    76,     0,     0,     0,    31,     0,   203,
       0,     0,     0,     0,     0,     0,     0,    76,    20,     0,
       0,     0,     0,     0,   105,     0,     0,     0,    63,    58,
      60,    59,    52,    53,    54,    55,    57,    56,   144,     0,
       0,    74,     0,    94,   142,   149,     0,   233,     0,    42,
       0,   113,    77,     0,   115,    44,    47,    78,     0,    49,
     143,     0,   171,   181,   183,   179,   167,   175,   177,   169,
     199,   201,   153,     0,   173,   193,   197,   195,   163,   165,
     185,   187,   191,   189,     0,     0,    96,    91,     0,     0,
       0,    29,    30,    34,     0,     0,    35,    39,     0,    38,
       0,     0,     0,     0,     0,    11,     0,   100,   101,   106,
       0,    76,   107,   104,     0,    76,    76,    93,     0,     0,
      64,   114,     0,     0,   134,   152,   151,   139,   140,     0,
     136,   137,     0,     0,    33,     0,    37,   112,     0,     0,
       0,    76,    12,     0,    76,   103,     0,     0,    99,    95,
      68,    43,    48,   138,   135,     0,    32,    76,    76,    76,
       0,    18,   102,    76,   110,    36,     0,     0,     0,     0,
       0,     0,     0,     0,    26,   111,    25,    28,    27
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -316,  -316,  -316,  -316,  -316,  -316,  -306,  -316,  -316,  -316,
     178,  -316,   300,  -315,  -316,  -259,  -316,  -316,  -316,  -316,
    -316,    61,  -195,    26,  -316,  -316,  -316,  -316,   273,  -316,
    -316,  -286,    53,  -316,   183,  -316,  -316,   593,   603,  -316,
    -316,  -316,   180,   360,  -316,  -316,  -316,   197,   201,  -124,
     204,   -70,  -316,  -316,    63,   175,   338,  -114,  -316,  -316,
    -316,  -316,    -8,  -316,    14,  -316,    -2,  -316
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     1,     2,    24,    25,   196,   197,    26,   327,    87,
      88,    27,   193,   405,   445,   406,    28,    29,    30,   235,
     358,    66,   223,   224,    33,    34,    35,   114,   115,    36,
      37,   334,   335,    38,    95,    39,    40,   158,   128,    68,
      69,    70,    71,    72,    73,    74,    75,    43,    44,    45,
      46,    47,   129,   140,   210,   189,    48,    99,    76,    77,
      78,    79,    80,    90,    49,    50,    81,    52
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      51,   238,    89,   147,   203,    82,    83,    84,    91,   413,
     329,   330,   242,   242,   198,   208,   187,   267,   434,   415,
     242,    97,   323,   259,   242,   188,   100,   242,    32,   437,
      14,   352,   440,   241,   242,   251,   338,    96,   339,   463,
     209,   130,   340,   341,   141,    98,   143,   156,   342,   423,
     270,   272,   274,   276,   278,   280,   282,   284,   286,   288,
     343,   131,   344,    31,   292,   294,   296,   298,   300,   302,
     304,   306,   308,   310,   345,   346,   347,   362,   365,   367,
     369,   454,   200,   461,    53,    14,    15,     3,    17,   462,
     204,    54,    55,   148,    85,   149,   449,   450,   199,   101,
     102,   103,   104,   105,   106,   107,   108,   109,   452,   324,
      51,    56,    57,    58,    59,   230,   110,   234,   396,   242,
     412,   242,   242,   239,   242,    60,    61,   331,   242,   242,
      14,   363,   416,   423,   242,   249,    54,    62,   240,    63,
     368,   403,    64,    65,   403,   446,   242,   263,   242,   242,
     156,   201,   202,    14,   464,    16,    14,    14,    16,    16,
     242,   242,   242,   242,   242,   242,   242,   242,   225,   242,
      86,   172,   173,    31,    14,   242,    16,   142,    14,    15,
     232,    17,    41,   144,   332,   333,   236,    53,    14,    15,
     239,    17,   332,   333,    54,    55,    89,   242,   232,   116,
     264,   117,    91,    51,    51,   404,   475,    97,   404,   118,
     232,   119,    14,   110,    56,    57,    58,    59,    54,   400,
     192,    51,   401,    96,    51,   256,   455,   444,    60,    61,
     457,   458,   180,   181,   182,   183,   184,   185,   186,   187,
      62,   250,    63,   429,   414,    64,    65,   137,   188,   351,
     402,   407,    86,   232,   407,   198,   470,   257,   258,   472,
      14,    15,    16,    17,   188,   313,    31,    31,    14,    15,
      16,    17,   476,   477,   478,   191,   238,   149,   480,   194,
      14,   192,    16,   465,    31,   314,   466,    31,   184,   185,
     186,   187,    41,   182,   183,   184,   185,   186,   187,   233,
     188,   321,   322,   172,   173,   237,   325,   188,   111,   112,
     113,    51,   326,   317,   111,   226,   227,   248,   148,   409,
     149,   353,   409,   200,   116,    51,   356,    51,    51,   262,
     332,   333,   422,   357,   407,   408,   359,   366,   408,   199,
     397,   407,   407,   411,   198,   410,   260,   421,   208,   426,
      51,   427,   430,   447,   448,   351,   351,   451,   459,   467,
     468,   469,    42,   179,   180,   181,   182,   183,   184,   185,
     186,   187,    41,   471,    31,   242,   484,   486,   351,   487,
     188,   488,   328,   195,   419,    41,    41,   228,    31,   318,
      31,    31,   336,   319,    51,   407,   320,   349,   239,   424,
       0,     0,   409,    41,     0,   190,    41,     0,     0,   409,
     409,     0,   200,    31,    51,     0,     0,     0,   408,    51,
       0,     0,   351,    51,    51,   408,   408,     0,   199,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   351,     0,     0,     0,     0,     0,     0,    51,
       0,     0,    51,    51,     0,    51,    51,    31,   172,   173,
       0,   232,     0,   409,     0,    51,    51,    51,    51,     0,
      51,    51,    42,     0,    51,    51,    51,    31,    51,   408,
       0,   351,    31,   351,   351,    42,    31,    31,     0,     0,
     172,   173,     0,    41,     0,     0,   351,     0,   351,     0,
       0,     0,   351,   351,   351,     0,   351,    41,     0,    41,
      41,     0,    31,     0,     0,    31,    31,     0,    31,    31,
     181,   182,   183,   184,   185,   186,   187,     0,    31,    31,
      31,    31,    41,    31,    31,   188,     0,    31,    31,    31,
       0,    31,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    42,   182,   183,   184,   185,   186,   187,     0,
       0,     0,     0,     0,     0,    42,    42,   188,     0,     0,
       0,     0,     0,     0,     0,     0,    41,     0,     0,     0,
     443,     0,     0,    42,     0,     0,    42,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    41,     0,     0,     0,
       0,    41,     0,     0,     0,    41,    41,     0,     0,    67,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,    92,    93,     0,     0,    94,     0,     0,     0,     0,
       0,    41,     0,     0,    41,    41,   127,    41,    41,   139,
       0,     0,     0,   146,     0,   151,     0,    41,    41,    41,
      41,     0,    41,    41,     0,     0,    41,    41,    41,     0,
      41,     0,     0,   153,   155,   157,   159,   161,   163,     0,
       0,     0,     0,    42,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    42,     0,    42,
      42,     0,   211,     0,   212,   213,   214,   215,   216,   217,
     218,   219,   220,     0,     0,   269,     0,    98,     0,     0,
       0,     0,    42,   221,   222,     0,     0,     0,     0,   229,
       0,   231,   243,   247,     0,     0,     0,     0,     0,   157,
       0,     0,     0,   252,   255,     0,     0,     0,     0,     0,
       0,   157,  -233,  -233,  -233,     0,  -233,     0,     0,  -233,
    -233,   261,     0,     0,     0,     0,    42,     0,     0,     0,
      42,     0,     0,     0,     0,     0,     0,     0,     0,  -233,
    -233,  -233,  -233,     0,     0,     0,    42,     0,     0,     0,
     290,    42,     0,  -233,  -233,    42,    42,     0,     0,     0,
       0,   312,     0,     0,   316,  -233,     0,  -233,     0,     0,
    -233,  -233,     0,     0,     0,     0,     0,     0,     0,     0,
       0,    42,     0,   337,    42,    42,     0,    42,    42,     0,
       0,     0,     0,     0,     0,     0,     0,    42,    42,    42,
      42,     0,    42,    42,     0,     0,    42,    42,    42,     0,
      42,     0,     0,   164,     0,   361,   167,   168,   169,   364,
       0,     0,     0,   170,   171,   172,   173,     0,     0,     0,
       0,   371,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   372,     0,   373,     0,   374,     0,   375,
       0,   376,     0,   377,     0,   378,     0,   379,     0,   380,
       0,   381,     0,     0,     0,   384,     0,   385,     0,   386,
       0,   387,     0,   388,   394,   389,     0,   390,   398,   391,
       0,   392,     0,   393,   178,   179,   180,   181,   182,   183,
     184,   185,   186,   187,     0,   420,     0,     0,     0,   271,
       0,    98,   188,     0,     0,     0,     0,     0,   273,     0,
      98,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   432,     0,     0,   261,
       0,   433,     0,   431,     0,     0,  -233,  -233,  -233,     0,
    -233,     0,     0,  -233,  -233,  -233,  -233,  -233,     0,  -233,
       0,     0,  -233,  -233,     0,     0,   436,     0,   439,     0,
       0,     0,   442,  -233,  -233,  -233,  -233,     0,   275,     0,
      98,     0,  -233,  -233,  -233,  -233,     0,  -233,  -233,     0,
       0,     0,     0,     0,     0,     0,  -233,  -233,     0,  -233,
       0,  -233,   460,     0,  -233,  -233,     0,   456,  -233,     0,
    -233,     0,     0,  -233,  -233,  -233,  -233,  -233,     0,  -233,
       0,     0,  -233,  -233,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   277,     0,
      98,     0,  -233,  -233,  -233,  -233,     0,   279,     0,    98,
       0,     0,     0,     0,     0,     0,  -233,  -233,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,  -233,     0,
    -233,     0,     0,  -233,  -233,  -233,  -233,  -233,     0,  -233,
       0,     0,  -233,  -233,  -233,  -233,  -233,     0,  -233,     0,
       0,  -233,  -233,     0,     0,     0,     0,     0,     0,     0,
       0,     0,  -233,  -233,  -233,  -233,     0,   281,     0,    98,
       0,  -233,  -233,  -233,  -233,     0,  -233,  -233,     0,     0,
       0,     0,     0,     0,     0,  -233,  -233,     0,  -233,     0,
    -233,     0,     0,  -233,  -233,     0,     0,  -233,     0,  -233,
       0,     0,  -233,  -233,  -233,  -233,  -233,     0,  -233,     0,
       0,  -233,  -233,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   283,     0,    98,
       0,  -233,  -233,  -233,  -233,     0,   285,     0,    98,     0,
       0,     0,     0,     0,     0,  -233,  -233,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,  -233,     0,  -233,
       0,     0,  -233,  -233,  -233,  -233,  -233,     0,  -233,     0,
       0,  -233,  -233,  -233,  -233,  -233,     0,  -233,     0,     0,
    -233,  -233,     0,     0,     0,     0,     0,     0,     0,     0,
       0,  -233,  -233,  -233,  -233,     0,   287,     0,    98,     0,
    -233,  -233,  -233,  -233,     0,  -233,  -233,     0,     0,     0,
       0,     0,     0,     0,  -233,  -233,     0,  -233,     0,  -233,
       0,     0,  -233,  -233,     0,     0,  -233,     0,  -233,     0,
       0,  -233,  -233,  -233,  -233,  -233,     0,  -233,     0,     0,
    -233,  -233,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   291,     0,    98,     0,
    -233,  -233,  -233,  -233,     0,   293,     0,    98,     0,     0,
       0,     0,     0,     0,  -233,  -233,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,  -233,     0,  -233,     0,
       0,  -233,  -233,  -233,  -233,  -233,     0,  -233,     0,     0,
    -233,  -233,  -233,  -233,  -233,     0,  -233,     0,     0,  -233,
    -233,     0,     0,     0,     0,     0,     0,     0,     0,     0,
    -233,  -233,  -233,  -233,     0,   295,     0,    98,     0,  -233,
    -233,  -233,  -233,     0,  -233,  -233,     0,     0,     0,     0,
       0,     0,     0,  -233,  -233,     0,  -233,     0,  -233,     0,
       0,  -233,  -233,     0,     0,  -233,     0,  -233,     0,     0,
    -233,  -233,  -233,  -233,  -233,     0,  -233,     0,     0,  -233,
    -233,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   297,     0,    98,     0,  -233,
    -233,  -233,  -233,     0,   299,     0,    98,     0,     0,     0,
       0,     0,     0,  -233,  -233,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,  -233,     0,  -233,     0,     0,
    -233,  -233,  -233,  -233,  -233,     0,  -233,     0,     0,  -233,
    -233,  -233,  -233,  -233,     0,  -233,     0,     0,  -233,  -233,
       0,     0,     0,     0,     0,     0,     0,     0,     0,  -233,
    -233,  -233,  -233,     0,   301,     0,    98,     0,  -233,  -233,
    -233,  -233,     0,  -233,  -233,     0,     0,     0,     0,     0,
       0,     0,  -233,  -233,     0,  -233,     0,  -233,     0,     0,
    -233,  -233,     0,     0,  -233,     0,  -233,     0,     0,  -233,
    -233,  -233,  -233,  -233,     0,  -233,     0,     0,  -233,  -233,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   303,     0,    98,     0,  -233,  -233,
    -233,  -233,     0,   305,     0,    98,     0,     0,     0,     0,
       0,     0,  -233,  -233,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,  -233,     0,  -233,     0,     0,  -233,
    -233,  -233,  -233,  -233,     0,  -233,     0,     0,  -233,  -233,
    -233,  -233,  -233,     0,  -233,     0,     0,  -233,  -233,     0,
       0,     0,     0,     0,     0,     0,     0,     0,  -233,  -233,
    -233,  -233,     0,   307,     0,    98,     0,  -233,  -233,  -233,
    -233,     0,  -233,  -233,     0,     0,     0,     0,     0,     0,
       0,  -233,  -233,     0,  -233,     0,  -233,     0,     0,  -233,
    -233,     0,     0,  -233,     0,  -233,     0,     0,  -233,  -233,
    -233,  -233,  -233,     0,  -233,     0,     0,  -233,  -233,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   309,     0,    98,     0,  -233,  -233,  -233,
    -233,     0,   152,     0,     0,     0,     0,     0,     0,     0,
       0,  -233,  -233,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,  -233,     0,  -233,     0,     0,  -233,  -233,
    -233,  -233,  -233,     0,  -233,     0,     0,  -233,  -233,    53,
      14,    15,     0,    17,     0,     0,    54,    55,     0,     0,
       0,     0,     0,     0,     0,     0,     0,  -233,  -233,  -233,
    -233,     0,   154,     0,     0,     0,    56,    57,    58,    59,
       0,  -233,  -233,     0,     0,     0,     0,     0,     0,     0,
      60,    61,     0,  -233,     0,  -233,     0,     0,  -233,  -233,
       0,     0,    62,     0,    63,     0,     0,    64,    65,    53,
      14,    15,     0,    17,     0,   156,    54,    55,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    56,    57,    58,    59,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      60,    61,    53,    14,    15,     0,    17,     0,   160,    54,
      55,     0,    62,     0,    63,     0,     0,    64,    65,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    56,
      57,    58,    59,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    60,    61,    53,    14,    15,     0,    17,
       0,   162,    54,    55,     0,    62,     0,    63,     0,     0,
      64,    65,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    56,    57,    58,    59,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    60,    61,    53,    14,
      15,     0,    17,     0,   289,    54,    55,     0,    62,     0,
      63,     0,     0,    64,    65,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    56,    57,    58,    59,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    60,
      61,    53,    14,    15,     0,    17,     0,   435,    54,    55,
       0,    62,     0,    63,     0,     0,    64,    65,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    56,    57,
      58,    59,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    60,    61,    53,    14,    15,     0,    17,     0,
       0,    54,    55,   244,    62,     0,    63,     0,     0,    64,
      65,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,    56,    57,    58,    59,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    60,    61,     0,    53,    14,
      15,     0,    17,     0,     0,    54,    55,    62,     0,    63,
       0,     0,    64,    65,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   253,     0,    56,    57,    58,    59,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    60,
      61,     0,     0,     0,     0,     0,     0,     0,     0,   245,
       0,    62,     0,   246,     0,   149,    64,    65,    53,    14,
      15,     0,    17,     0,     0,    54,    55,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   360,     0,    56,    57,    58,    59,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    60,
      61,     0,     0,     0,     0,     0,     0,     0,     0,   254,
       0,    62,     0,   246,     0,   149,    64,    65,    53,    14,
      15,     0,    17,     0,   265,    54,    55,   164,   165,   166,
     167,   168,   169,     0,     0,     0,     0,   170,   171,   172,
     173,     0,     0,     0,     0,    56,    57,    58,    59,   382,
       0,     0,   164,   165,   166,   167,   168,   169,     0,    60,
      61,     0,   170,   171,   172,   173,     0,     0,     0,     0,
       0,    62,     0,    63,     0,     0,    64,    65,   164,   165,
     166,   167,   168,   169,     0,     0,     0,     0,   170,   171,
     172,   173,     0,     0,     0,     0,     0,   177,   178,   179,
     180,   181,   182,   183,   184,   185,   186,   187,   164,   165,
     166,   167,   168,   169,     0,   266,   188,     0,   170,   171,
     172,   173,   177,   178,   179,   180,   181,   182,   183,   184,
     185,   186,   187,     0,     0,     0,     0,     0,   383,     0,
       0,   188,     0,   268,     0,     0,     0,     0,   177,   178,
     179,   180,   181,   182,   183,   184,   185,   186,   187,     0,
       0,     0,     0,     0,   399,     0,     0,   188,   370,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   177,   178,
     179,   180,   181,   182,   183,   184,   185,   186,   187,     0,
       0,     0,     0,     0,   399,     0,     0,   188,   370,   207,
     164,   165,   166,   167,   168,   169,     0,     0,     0,     0,
     170,   171,   172,   173,     0,     0,     0,     0,     0,     0,
     164,   165,   166,   167,   168,   169,     0,     0,     0,     0,
     170,   171,   172,   173,     0,     0,     0,     0,     0,     0,
       0,   164,   165,   166,   167,   168,   169,     0,     0,     0,
       0,   170,   171,   172,   173,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     177,   178,   179,   180,   181,   182,   183,   184,   185,   186,
     187,     0,     0,     0,     0,     0,     0,     0,     0,   188,
     177,   178,   179,   180,   181,   182,   183,   184,   185,   186,
     187,     0,     0,     0,     0,     0,     0,     0,     0,   188,
     348,   177,   178,   179,   180,   181,   182,   183,   184,   185,
     186,   187,   164,   165,   166,   167,   168,   169,     0,     0,
     188,   354,   170,   171,   172,   173,     0,     0,     0,     0,
       0,     0,     0,   164,   165,   166,   167,   168,   169,     0,
       0,     0,     0,   170,   171,   172,   173,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   177,   178,   179,   180,   181,   182,   183,   184,
     185,   186,   187,     0,     0,     0,     0,     0,     0,     0,
       0,   188,   355,   177,   178,   179,   180,   181,   182,   183,
     184,   185,   186,   187,   164,   165,   166,   167,   168,   169,
       0,     0,   188,   370,   170,   171,   172,   173,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   164,   165,
     166,   167,   168,   169,     0,    11,    12,    13,   170,   171,
     172,   173,     0,     0,     0,     0,     0,   174,   175,   176,
       0,     0,     0,     0,     0,     0,   164,   165,   166,   167,
     168,   169,     0,     0,     0,     0,   170,   171,   172,   173,
       0,   174,   175,   176,   177,   178,   179,   180,   181,   182,
     183,   184,   185,   186,   187,     0,     0,     0,     0,     0,
       0,     0,     0,   188,     0,     0,     0,     0,   177,   178,
     179,   180,   181,   182,   183,   184,   185,   186,   187,   164,
     165,   166,   167,   168,   169,     0,     0,   188,     0,   170,
     171,   172,   173,     0,     0,     0,   177,   178,   179,   180,
     181,   182,   183,   184,   185,   186,   187,     0,     0,   164,
     165,   166,   167,   168,   169,   188,     0,     0,     0,   170,
     171,   172,   173,     0,     0,     0,     0,     0,     0,     0,
     205,   164,   165,   166,   167,   168,   169,     0,     0,     0,
       0,   170,   171,   172,   173,     0,     0,     0,     0,   177,
     178,   179,   180,   181,   182,   183,   184,   185,   186,   187,
     206,   164,   165,   166,   167,   168,   169,     0,   188,     0,
       0,   170,   171,   172,   173,     0,     0,     0,     0,   177,
     178,   179,   180,   181,   182,   183,   184,   185,   186,   187,
       0,     0,     0,     0,     0,     0,   268,     0,   188,     0,
       0,   177,   178,   179,   180,   181,   182,   183,   184,   185,
     186,   187,   164,   165,   166,   167,   168,   169,     0,     0,
     188,     0,   170,   171,   172,   173,     0,     0,     0,     0,
       0,   177,   178,   179,   180,   181,   182,   183,   184,   185,
     186,   187,     0,     0,     0,     0,     0,   395,     0,     0,
     188,     0,     0,     0,   164,   165,   166,   167,   168,   169,
       0,     0,     0,   425,   170,   171,   172,   173,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   177,   178,   179,   180,   181,   182,   183,   184,
     185,   186,   187,     0,     0,     0,     0,     0,     0,     0,
       0,   188,     0,     0,     0,   473,     0,     0,     0,   120,
     121,   122,   123,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   177,   178,   179,   180,   181,   182,
     183,   184,   185,   186,   187,     0,     0,    53,    14,    15,
       0,    17,     0,   188,    54,    55,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    56,    57,    58,    59,     0,   132,
     133,   134,   135,     0,   124,     0,     0,     0,    60,    61,
       0,     0,     0,     0,     0,     0,     0,     0,   125,     0,
     126,     0,    63,     0,     0,    64,    65,    53,    14,    15,
       0,    17,     0,     0,    54,    55,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    56,    57,    58,    59,     4,     0,
       0,     0,     0,     0,   136,     0,     0,     0,    60,    61,
       0,     0,     0,     5,     6,     7,     0,     8,   137,     0,
     138,     0,    63,     4,     0,    64,    65,     9,    10,     0,
      11,    12,    13,     0,    14,    15,    16,    17,     5,     6,
       0,     0,     0,     0,     0,     0,     0,     0,    18,    19,
       0,     0,    20,    21,    22,    11,    12,    13,    23,    14,
      15,    16,    17,     0,     0,     4,     0,     0,     0,     0,
       0,     0,   350,    18,    19,     0,     0,    20,    21,    22,
       5,     6,     0,    23,     0,     0,     0,     0,     0,     0,
       4,     0,     0,     0,     0,     0,     0,    11,    12,    13,
       0,    14,    15,    16,    17,     5,     6,     0,     0,     0,
       0,     0,     0,     0,     0,    18,    19,     0,   417,    20,
      21,    22,    11,    12,    13,    23,    14,    15,    16,    17,
       0,     0,     4,     0,     0,     0,     0,     0,     0,     0,
      18,    19,     0,   418,    20,    21,    22,     5,     6,     0,
      23,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     4,     0,    11,    12,    13,     0,    14,    15,
      16,    17,     0,     0,     0,     0,     0,     5,     6,     0,
       0,   428,    18,    19,     0,     0,    20,    21,    22,     0,
       0,     4,    23,   453,    11,    12,    13,     0,    14,    15,
      16,    17,     0,     0,     0,     0,     5,     6,     0,     0,
       0,     0,    18,    19,     0,     0,    20,    21,    22,     0,
       4,     0,    23,    11,    12,    13,     0,    14,    15,    16,
      17,     0,     0,     0,     0,     5,     6,     0,     0,     0,
     479,    18,    19,     0,   474,    20,    21,    22,     0,     4,
       0,    23,    11,    12,    13,     0,    14,    15,    16,    17,
       0,     0,     0,     0,     5,     6,     0,     0,     0,   481,
      18,    19,     0,     0,    20,    21,    22,     0,     4,     0,
      23,    11,    12,    13,     0,    14,    15,    16,    17,     0,
       0,     0,     0,     5,     6,     0,     0,     0,   482,    18,
      19,     0,     0,    20,    21,    22,     0,     4,     0,    23,
      11,    12,    13,     0,    14,    15,    16,    17,     0,     0,
       0,     0,     5,     6,     0,     0,     0,   483,    18,    19,
       0,     0,    20,    21,    22,     0,     4,     0,    23,    11,
      12,    13,     0,    14,    15,    16,    17,     0,     0,     0,
       0,     5,     6,     0,     0,     0,     0,    18,    19,     0,
       0,    20,    21,    22,     0,     4,     0,    23,    11,    12,
      13,     0,    14,    15,    16,    17,     0,     0,     0,     0,
       5,     6,     0,     0,     0,     0,    18,    19,     0,   485,
      20,    21,    22,     0,     0,     0,    23,    11,    12,    13,
       0,    14,    15,    16,    17,    53,    14,    15,     0,    17,
       0,     0,    54,    55,     0,    18,    19,     0,     0,    20,
      21,    22,     0,     0,     0,    23,     0,     0,     0,     0,
       0,     0,    56,    57,    58,    59,     0,     0,     0,     0,
       0,    53,    14,    15,     0,    17,    60,    61,    54,    55,
       0,     0,     0,     0,     0,     0,     0,     0,    62,   145,
      63,     0,     0,    64,    65,     0,     0,     0,    56,    57,
      58,    59,     0,     0,     0,     0,     0,    53,    14,    15,
       0,    17,    60,    61,    54,    55,     0,     0,     0,     0,
       0,     0,     0,     0,    62,   150,    63,     0,     0,    64,
      65,     0,     0,     0,    56,    57,    58,    59,     0,     0,
       0,     0,     0,    53,    14,    15,     0,    17,    60,    61,
      54,    55,     0,     0,     0,     0,     0,     0,     0,     0,
      62,     0,    63,   260,     0,    64,    65,     0,     0,     0,
      56,    57,    58,    59,     0,     0,     0,     0,     0,    53,
      14,    15,     0,    17,    60,    61,    54,    55,     0,     0,
       0,     0,     0,     0,     0,   311,    62,     0,    63,     0,
       0,    64,    65,     0,     0,     0,    56,    57,    58,    59,
       0,     0,     0,     0,     0,    53,    14,    15,     0,    17,
      60,    61,    54,    55,     0,     0,     0,     0,     0,     0,
       0,   315,    62,     0,    63,     0,     0,    64,    65,     0,
       0,     0,    56,    57,    58,    59,     0,     0,     0,     0,
       0,    53,    14,    15,     0,    17,    60,    61,    54,    55,
       0,     0,     0,     0,     0,     0,     0,     0,    62,     0,
      63,   438,     0,    64,    65,     0,     0,     0,    56,    57,
      58,    59,     0,     0,     0,     0,     0,    53,    14,    15,
       0,    17,    60,    61,    54,    55,     0,     0,     0,     0,
       0,     0,     0,     0,    62,     0,    63,   441,     0,    64,
      65,     0,     0,     0,    56,    57,    58,    59,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    60,    61,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      62,     0,    63,     0,     0,    64,    65
};

static const yytype_int16 yycheck[] =
{
       2,   125,    10,     3,     3,     7,     8,     9,    10,   324,
     205,   206,    89,    89,    84,    64,    84,    94,    94,   325,
      89,    23,     3,    92,    89,    93,     3,    89,     2,    94,
      39,   226,    94,     3,    89,     3,     3,    23,     3,    94,
      89,    43,     3,     3,    46,     3,    48,     1,     3,   335,
     164,   165,   166,   167,   168,   169,   170,   171,   172,   173,
       3,     3,     3,     2,   178,   179,   180,   181,   182,   183,
     184,   185,   186,   187,     3,     3,     3,     3,     3,     3,
       3,     3,    84,     3,    38,    39,    40,     0,    42,     3,
      89,    45,    46,    93,     3,    95,   411,   412,    84,    76,
      77,    78,    79,    80,    81,    82,    83,    84,   414,    90,
     112,    65,    66,    67,    68,   117,    93,   119,   313,    89,
       3,    89,    89,   125,    89,    79,    80,     3,    89,    89,
      39,   245,   327,   419,    89,   137,    45,    91,    92,    93,
     254,    27,    96,    97,    27,   404,    89,   149,    89,    89,
       1,     1,    39,    39,    94,    41,    39,    39,    41,    41,
      89,    89,    89,    89,    89,    89,    89,    89,     3,    89,
      79,    16,    17,   112,    39,    89,    41,    93,    39,    40,
     119,    42,     2,    93,    60,    61,   125,    38,    39,    40,
     192,    42,    60,    61,    45,    46,   204,    89,   137,    93,
      92,    95,   204,   205,   206,    91,   465,   209,    91,    93,
     149,    95,    39,    93,    65,    66,    67,    68,    45,    89,
      91,   223,    92,   209,   226,    94,   421,    92,    79,    80,
     425,   426,    77,    78,    79,    80,    81,    82,    83,    84,
      91,    92,    93,   357,     3,    96,    97,    89,    93,   223,
      92,   321,    79,   192,   324,   325,   451,     3,    94,   454,
      39,    40,    41,    42,    93,     3,   205,   206,    39,    40,
      41,    42,   467,   468,   469,    93,   400,    95,   473,    89,
      39,    91,    41,    89,   223,    39,    92,   226,    81,    82,
      83,    84,   112,    79,    80,    81,    82,    83,    84,   119,
      93,    90,    26,    16,    17,   125,    89,    93,    50,    51,
      52,   313,    93,    92,    50,    51,    52,   137,    93,   321,
      95,     3,   324,   325,    93,   327,    93,   329,   330,   149,
      60,    61,    62,    89,   404,   321,     3,     3,   324,   325,
       3,   411,   412,    90,   414,    89,    94,     3,    64,     3,
     352,     3,     3,     3,    26,   329,   330,     3,     3,     3,
       3,     3,     2,    76,    77,    78,    79,    80,    81,    82,
      83,    84,   192,     3,   313,    89,     3,     3,   352,     3,
      93,     3,   204,    83,   331,   205,   206,   114,   327,   192,
     329,   330,   209,   192,   396,   465,   192,   222,   400,   336,
      -1,    -1,   404,   223,    -1,    67,   226,    -1,    -1,   411,
     412,    -1,   414,   352,   416,    -1,    -1,    -1,   404,   421,
      -1,    -1,   396,   425,   426,   411,   412,    -1,   414,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   416,    -1,    -1,    -1,    -1,    -1,    -1,   451,
      -1,    -1,   454,   455,    -1,   457,   458,   396,    16,    17,
      -1,   400,    -1,   465,    -1,   467,   468,   469,   470,    -1,
     472,   473,   112,    -1,   476,   477,   478,   416,   480,   465,
      -1,   455,   421,   457,   458,   125,   425,   426,    -1,    -1,
      16,    17,    -1,   313,    -1,    -1,   470,    -1,   472,    -1,
      -1,    -1,   476,   477,   478,    -1,   480,   327,    -1,   329,
     330,    -1,   451,    -1,    -1,   454,   455,    -1,   457,   458,
      78,    79,    80,    81,    82,    83,    84,    -1,   467,   468,
     469,   470,   352,   472,   473,    93,    -1,   476,   477,   478,
      -1,   480,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   192,    79,    80,    81,    82,    83,    84,    -1,
      -1,    -1,    -1,    -1,    -1,   205,   206,    93,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   396,    -1,    -1,    -1,
     400,    -1,    -1,   223,    -1,    -1,   226,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   416,    -1,    -1,    -1,
      -1,   421,    -1,    -1,    -1,   425,   426,    -1,    -1,     6,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    18,    19,    -1,    -1,    22,    -1,    -1,    -1,    -1,
      -1,   451,    -1,    -1,   454,   455,    43,   457,   458,    46,
      -1,    -1,    -1,    50,    -1,    52,    -1,   467,   468,   469,
     470,    -1,   472,   473,    -1,    -1,   476,   477,   478,    -1,
     480,    -1,    -1,    60,    61,    62,    63,    64,    65,    -1,
      -1,    -1,    -1,   313,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   327,    -1,   329,
     330,    -1,    99,    -1,   101,   102,   103,   104,   105,   106,
     107,   108,   109,    -1,    -1,     1,    -1,     3,    -1,    -1,
      -1,    -1,   352,   110,   111,    -1,    -1,    -1,    -1,   116,
      -1,   118,   129,   130,    -1,    -1,    -1,    -1,    -1,   126,
      -1,    -1,    -1,   140,   141,    -1,    -1,    -1,    -1,    -1,
      -1,   138,    38,    39,    40,    -1,    42,    -1,    -1,    45,
      46,   148,    -1,    -1,    -1,    -1,   396,    -1,    -1,    -1,
     400,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    65,
      66,    67,    68,    -1,    -1,    -1,   416,    -1,    -1,    -1,
     177,   421,    -1,    79,    80,   425,   426,    -1,    -1,    -1,
      -1,   188,    -1,    -1,   191,    91,    -1,    93,    -1,    -1,
      96,    97,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   451,    -1,   210,   454,   455,    -1,   457,   458,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   467,   468,   469,
     470,    -1,   472,   473,    -1,    -1,   476,   477,   478,    -1,
     480,    -1,    -1,     4,    -1,   242,     7,     8,     9,   246,
      -1,    -1,    -1,    14,    15,    16,    17,    -1,    -1,    -1,
      -1,   268,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   270,    -1,   272,    -1,   274,    -1,   276,
      -1,   278,    -1,   280,    -1,   282,    -1,   284,    -1,   286,
      -1,   288,    -1,    -1,    -1,   292,    -1,   294,    -1,   296,
      -1,   298,    -1,   300,   311,   302,    -1,   304,   315,   306,
      -1,   308,    -1,   310,    75,    76,    77,    78,    79,    80,
      81,    82,    83,    84,    -1,   332,    -1,    -1,    -1,     1,
      -1,     3,    93,    -1,    -1,    -1,    -1,    -1,     1,    -1,
       3,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   363,    -1,    -1,   356,
      -1,   368,    -1,   360,    -1,    -1,    38,    39,    40,    -1,
      42,    -1,    -1,    45,    46,    38,    39,    40,    -1,    42,
      -1,    -1,    45,    46,    -1,    -1,   383,    -1,   395,    -1,
      -1,    -1,   399,    65,    66,    67,    68,    -1,     1,    -1,
       3,    -1,    65,    66,    67,    68,    -1,    79,    80,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    79,    80,    -1,    91,
      -1,    93,   429,    -1,    96,    97,    -1,   424,    91,    -1,
      93,    -1,    -1,    96,    97,    38,    39,    40,    -1,    42,
      -1,    -1,    45,    46,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,     1,    -1,
       3,    -1,    65,    66,    67,    68,    -1,     1,    -1,     3,
      -1,    -1,    -1,    -1,    -1,    -1,    79,    80,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    91,    -1,
      93,    -1,    -1,    96,    97,    38,    39,    40,    -1,    42,
      -1,    -1,    45,    46,    38,    39,    40,    -1,    42,    -1,
      -1,    45,    46,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    65,    66,    67,    68,    -1,     1,    -1,     3,
      -1,    65,    66,    67,    68,    -1,    79,    80,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    79,    80,    -1,    91,    -1,
      93,    -1,    -1,    96,    97,    -1,    -1,    91,    -1,    93,
      -1,    -1,    96,    97,    38,    39,    40,    -1,    42,    -1,
      -1,    45,    46,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,     1,    -1,     3,
      -1,    65,    66,    67,    68,    -1,     1,    -1,     3,    -1,
      -1,    -1,    -1,    -1,    -1,    79,    80,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    91,    -1,    93,
      -1,    -1,    96,    97,    38,    39,    40,    -1,    42,    -1,
      -1,    45,    46,    38,    39,    40,    -1,    42,    -1,    -1,
      45,    46,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    65,    66,    67,    68,    -1,     1,    -1,     3,    -1,
      65,    66,    67,    68,    -1,    79,    80,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    79,    80,    -1,    91,    -1,    93,
      -1,    -1,    96,    97,    -1,    -1,    91,    -1,    93,    -1,
      -1,    96,    97,    38,    39,    40,    -1,    42,    -1,    -1,
      45,    46,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,     1,    -1,     3,    -1,
      65,    66,    67,    68,    -1,     1,    -1,     3,    -1,    -1,
      -1,    -1,    -1,    -1,    79,    80,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    91,    -1,    93,    -1,
      -1,    96,    97,    38,    39,    40,    -1,    42,    -1,    -1,
      45,    46,    38,    39,    40,    -1,    42,    -1,    -1,    45,
      46,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      65,    66,    67,    68,    -1,     1,    -1,     3,    -1,    65,
      66,    67,    68,    -1,    79,    80,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    79,    80,    -1,    91,    -1,    93,    -1,
      -1,    96,    97,    -1,    -1,    91,    -1,    93,    -1,    -1,
      96,    97,    38,    39,    40,    -1,    42,    -1,    -1,    45,
      46,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,     1,    -1,     3,    -1,    65,
      66,    67,    68,    -1,     1,    -1,     3,    -1,    -1,    -1,
      -1,    -1,    -1,    79,    80,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    91,    -1,    93,    -1,    -1,
      96,    97,    38,    39,    40,    -1,    42,    -1,    -1,    45,
      46,    38,    39,    40,    -1,    42,    -1,    -1,    45,    46,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    65,
      66,    67,    68,    -1,     1,    -1,     3,    -1,    65,    66,
      67,    68,    -1,    79,    80,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    79,    80,    -1,    91,    -1,    93,    -1,    -1,
      96,    97,    -1,    -1,    91,    -1,    93,    -1,    -1,    96,
      97,    38,    39,    40,    -1,    42,    -1,    -1,    45,    46,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,     1,    -1,     3,    -1,    65,    66,
      67,    68,    -1,     1,    -1,     3,    -1,    -1,    -1,    -1,
      -1,    -1,    79,    80,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    91,    -1,    93,    -1,    -1,    96,
      97,    38,    39,    40,    -1,    42,    -1,    -1,    45,    46,
      38,    39,    40,    -1,    42,    -1,    -1,    45,    46,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    65,    66,
      67,    68,    -1,     1,    -1,     3,    -1,    65,    66,    67,
      68,    -1,    79,    80,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    79,    80,    -1,    91,    -1,    93,    -1,    -1,    96,
      97,    -1,    -1,    91,    -1,    93,    -1,    -1,    96,    97,
      38,    39,    40,    -1,    42,    -1,    -1,    45,    46,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,     1,    -1,     3,    -1,    65,    66,    67,
      68,    -1,     1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    79,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    91,    -1,    93,    -1,    -1,    96,    97,
      38,    39,    40,    -1,    42,    -1,    -1,    45,    46,    38,
      39,    40,    -1,    42,    -1,    -1,    45,    46,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    65,    66,    67,
      68,    -1,     1,    -1,    -1,    -1,    65,    66,    67,    68,
      -1,    79,    80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      79,    80,    -1,    91,    -1,    93,    -1,    -1,    96,    97,
      -1,    -1,    91,    -1,    93,    -1,    -1,    96,    97,    38,
      39,    40,    -1,    42,    -1,     1,    45,    46,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    65,    66,    67,    68,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      79,    80,    38,    39,    40,    -1,    42,    -1,     1,    45,
      46,    -1,    91,    -1,    93,    -1,    -1,    96,    97,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    65,
      66,    67,    68,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    79,    80,    38,    39,    40,    -1,    42,
      -1,     1,    45,    46,    -1,    91,    -1,    93,    -1,    -1,
      96,    97,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    65,    66,    67,    68,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    79,    80,    38,    39,
      40,    -1,    42,    -1,     1,    45,    46,    -1,    91,    -1,
      93,    -1,    -1,    96,    97,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    65,    66,    67,    68,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    79,
      80,    38,    39,    40,    -1,    42,    -1,     1,    45,    46,
      -1,    91,    -1,    93,    -1,    -1,    96,    97,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    65,    66,
      67,    68,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    79,    80,    38,    39,    40,    -1,    42,    -1,
      -1,    45,    46,     3,    91,    -1,    93,    -1,    -1,    96,
      97,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    65,    66,    67,    68,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    79,    80,    -1,    38,    39,
      40,    -1,    42,    -1,    -1,    45,    46,    91,    -1,    93,
      -1,    -1,    96,    97,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,     3,    -1,    65,    66,    67,    68,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    79,
      80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    89,
      -1,    91,    -1,    93,    -1,    95,    96,    97,    38,    39,
      40,    -1,    42,    -1,    -1,    45,    46,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,     3,    -1,    65,    66,    67,    68,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    79,
      80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    89,
      -1,    91,    -1,    93,    -1,    95,    96,    97,    38,    39,
      40,    -1,    42,    -1,     1,    45,    46,     4,     5,     6,
       7,     8,     9,    -1,    -1,    -1,    -1,    14,    15,    16,
      17,    -1,    -1,    -1,    -1,    65,    66,    67,    68,     1,
      -1,    -1,     4,     5,     6,     7,     8,     9,    -1,    79,
      80,    -1,    14,    15,    16,    17,    -1,    -1,    -1,    -1,
      -1,    91,    -1,    93,    -1,    -1,    96,    97,     4,     5,
       6,     7,     8,     9,    -1,    -1,    -1,    -1,    14,    15,
      16,    17,    -1,    -1,    -1,    -1,    -1,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,     4,     5,
       6,     7,     8,     9,    -1,    92,    93,    -1,    14,    15,
      16,    17,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    -1,    -1,    -1,    -1,    -1,    90,    -1,
      -1,    93,    -1,    69,    -1,    -1,    -1,    -1,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    -1,
      -1,    -1,    -1,    -1,    90,    -1,    -1,    93,    94,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,    -1,
      -1,    -1,    -1,    -1,    90,    -1,    -1,    93,    94,     3,
       4,     5,     6,     7,     8,     9,    -1,    -1,    -1,    -1,
      14,    15,    16,    17,    -1,    -1,    -1,    -1,    -1,    -1,
       4,     5,     6,     7,     8,     9,    -1,    -1,    -1,    -1,
      14,    15,    16,    17,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,     4,     5,     6,     7,     8,     9,    -1,    -1,    -1,
      -1,    14,    15,    16,    17,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    93,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    93,
      94,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,     4,     5,     6,     7,     8,     9,    -1,    -1,
      93,    94,    14,    15,    16,    17,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,     4,     5,     6,     7,     8,     9,    -1,
      -1,    -1,    -1,    14,    15,    16,    17,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    93,    94,    74,    75,    76,    77,    78,    79,    80,
      81,    82,    83,    84,     4,     5,     6,     7,     8,     9,
      -1,    -1,    93,    94,    14,    15,    16,    17,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,     4,     5,
       6,     7,     8,     9,    -1,    35,    36,    37,    14,    15,
      16,    17,    -1,    -1,    -1,    -1,    -1,    47,    48,    49,
      -1,    -1,    -1,    -1,    -1,    -1,     4,     5,     6,     7,
       8,     9,    -1,    -1,    -1,    -1,    14,    15,    16,    17,
      -1,    47,    48,    49,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    93,    -1,    -1,    -1,    -1,    74,    75,
      76,    77,    78,    79,    80,    81,    82,    83,    84,     4,
       5,     6,     7,     8,     9,    -1,    -1,    93,    -1,    14,
      15,    16,    17,    -1,    -1,    -1,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    -1,    -1,     4,
       5,     6,     7,     8,     9,    93,    -1,    -1,    -1,    14,
      15,    16,    17,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      55,     4,     5,     6,     7,     8,     9,    -1,    -1,    -1,
      -1,    14,    15,    16,    17,    -1,    -1,    -1,    -1,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      55,     4,     5,     6,     7,     8,     9,    -1,    93,    -1,
      -1,    14,    15,    16,    17,    -1,    -1,    -1,    -1,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      -1,    -1,    -1,    -1,    -1,    -1,    69,    -1,    93,    -1,
      -1,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,     4,     5,     6,     7,     8,     9,    -1,    -1,
      93,    -1,    14,    15,    16,    17,    -1,    -1,    -1,    -1,
      -1,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,    -1,    -1,    -1,    -1,    -1,    90,    -1,    -1,
      93,    -1,    -1,    -1,     4,     5,     6,     7,     8,     9,
      -1,    -1,    -1,    55,    14,    15,    16,    17,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    74,    75,    76,    77,    78,    79,    80,    81,
      82,    83,    84,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    93,    -1,    -1,    -1,    55,    -1,    -1,    -1,    10,
      11,    12,    13,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    74,    75,    76,    77,    78,    79,
      80,    81,    82,    83,    84,    -1,    -1,    38,    39,    40,
      -1,    42,    -1,    93,    45,    46,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    65,    66,    67,    68,    -1,    10,
      11,    12,    13,    -1,    75,    -1,    -1,    -1,    79,    80,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    89,    -1,
      91,    -1,    93,    -1,    -1,    96,    97,    38,    39,    40,
      -1,    42,    -1,    -1,    45,    46,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    65,    66,    67,    68,     3,    -1,
      -1,    -1,    -1,    -1,    75,    -1,    -1,    -1,    79,    80,
      -1,    -1,    -1,    18,    19,    20,    -1,    22,    89,    -1,
      91,    -1,    93,     3,    -1,    96,    97,    32,    33,    -1,
      35,    36,    37,    -1,    39,    40,    41,    42,    18,    19,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    53,    54,
      -1,    -1,    57,    58,    59,    35,    36,    37,    63,    39,
      40,    41,    42,    -1,    -1,     3,    -1,    -1,    -1,    -1,
      -1,    -1,    52,    53,    54,    -1,    -1,    57,    58,    59,
      18,    19,    -1,    63,    -1,    -1,    -1,    -1,    -1,    -1,
       3,    -1,    -1,    -1,    -1,    -1,    -1,    35,    36,    37,
      -1,    39,    40,    41,    42,    18,    19,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    53,    54,    -1,    56,    57,
      58,    59,    35,    36,    37,    63,    39,    40,    41,    42,
      -1,    -1,     3,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      53,    54,    -1,    56,    57,    58,    59,    18,    19,    -1,
      63,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,     3,    -1,    35,    36,    37,    -1,    39,    40,
      41,    42,    -1,    -1,    -1,    -1,    -1,    18,    19,    -1,
      -1,    52,    53,    54,    -1,    -1,    57,    58,    59,    -1,
      -1,     3,    63,    34,    35,    36,    37,    -1,    39,    40,
      41,    42,    -1,    -1,    -1,    -1,    18,    19,    -1,    -1,
      -1,    -1,    53,    54,    -1,    -1,    57,    58,    59,    -1,
       3,    -1,    63,    35,    36,    37,    -1,    39,    40,    41,
      42,    -1,    -1,    -1,    -1,    18,    19,    -1,    -1,    -1,
      23,    53,    54,    -1,    56,    57,    58,    59,    -1,     3,
      -1,    63,    35,    36,    37,    -1,    39,    40,    41,    42,
      -1,    -1,    -1,    -1,    18,    19,    -1,    -1,    -1,    23,
      53,    54,    -1,    -1,    57,    58,    59,    -1,     3,    -1,
      63,    35,    36,    37,    -1,    39,    40,    41,    42,    -1,
      -1,    -1,    -1,    18,    19,    -1,    -1,    -1,    23,    53,
      54,    -1,    -1,    57,    58,    59,    -1,     3,    -1,    63,
      35,    36,    37,    -1,    39,    40,    41,    42,    -1,    -1,
      -1,    -1,    18,    19,    -1,    -1,    -1,    23,    53,    54,
      -1,    -1,    57,    58,    59,    -1,     3,    -1,    63,    35,
      36,    37,    -1,    39,    40,    41,    42,    -1,    -1,    -1,
      -1,    18,    19,    -1,    -1,    -1,    -1,    53,    54,    -1,
      -1,    57,    58,    59,    -1,     3,    -1,    63,    35,    36,
      37,    -1,    39,    40,    41,    42,    -1,    -1,    -1,    -1,
      18,    19,    -1,    -1,    -1,    -1,    53,    54,    -1,    56,
      57,    58,    59,    -1,    -1,    -1,    63,    35,    36,    37,
      -1,    39,    40,    41,    42,    38,    39,    40,    -1,    42,
      -1,    -1,    45,    46,    -1,    53,    54,    -1,    -1,    57,
      58,    59,    -1,    -1,    -1,    63,    -1,    -1,    -1,    -1,
      -1,    -1,    65,    66,    67,    68,    -1,    -1,    -1,    -1,
      -1,    38,    39,    40,    -1,    42,    79,    80,    45,    46,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    91,    92,
      93,    -1,    -1,    96,    97,    -1,    -1,    -1,    65,    66,
      67,    68,    -1,    -1,    -1,    -1,    -1,    38,    39,    40,
      -1,    42,    79,    80,    45,    46,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    91,    92,    93,    -1,    -1,    96,
      97,    -1,    -1,    -1,    65,    66,    67,    68,    -1,    -1,
      -1,    -1,    -1,    38,    39,    40,    -1,    42,    79,    80,
      45,    46,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      91,    -1,    93,    94,    -1,    96,    97,    -1,    -1,    -1,
      65,    66,    67,    68,    -1,    -1,    -1,    -1,    -1,    38,
      39,    40,    -1,    42,    79,    80,    45,    46,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    90,    91,    -1,    93,    -1,
      -1,    96,    97,    -1,    -1,    -1,    65,    66,    67,    68,
      -1,    -1,    -1,    -1,    -1,    38,    39,    40,    -1,    42,
      79,    80,    45,    46,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    90,    91,    -1,    93,    -1,    -1,    96,    97,    -1,
      -1,    -1,    65,    66,    67,    68,    -1,    -1,    -1,    -1,
      -1,    38,    39,    40,    -1,    42,    79,    80,    45,    46,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    91,    -1,
      93,    94,    -1,    96,    97,    -1,    -1,    -1,    65,    66,
      67,    68,    -1,    -1,    -1,    -1,    -1,    38,    39,    40,
      -1,    42,    79,    80,    45,    46,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    91,    -1,    93,    94,    -1,    96,
      97,    -1,    -1,    -1,    65,    66,    67,    68,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    79,    80,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      91,    -1,    93,    -1,    -1,    96,    97
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,    99,   100,     0,     3,    18,    19,    20,    22,    32,
      33,    35,    36,    37,    39,    40,    41,    42,    53,    54,
      57,    58,    59,    63,   101,   102,   105,   109,   114,   115,
     116,   119,   121,   122,   123,   124,   127,   128,   131,   133,
     134,   140,   141,   145,   146,   147,   148,   149,   154,   162,
     163,   164,   165,    38,    45,    46,    65,    66,    67,    68,
      79,    80,    91,    93,    96,    97,   119,   136,   137,   138,
     139,   140,   141,   142,   143,   144,   156,   157,   158,   159,
     160,   164,   164,   164,   164,     3,    79,   107,   108,   160,
     161,   164,   136,   136,   136,   132,   162,   164,     3,   155,
       3,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      93,    50,    51,    52,   125,   126,    93,    95,    93,    95,
      10,    11,    12,    13,    75,    89,    91,   135,   136,   150,
     164,     3,    10,    11,    12,    13,    75,    89,    91,   135,
     151,   164,    93,   164,    93,    92,   135,     3,    93,    95,
      92,   135,     1,   136,     1,   136,     1,   136,   135,   136,
       1,   136,     1,   136,     4,     5,     6,     7,     8,     9,
      14,    15,    16,    17,    47,    48,    49,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    93,   153,
     154,    93,    91,   110,    89,   110,   103,   104,   149,   162,
     164,     1,    39,     3,    89,    55,    55,     3,    64,    89,
     152,   135,   135,   135,   135,   135,   135,   135,   135,   135,
     135,   136,   136,   120,   121,     3,    51,    52,   126,   136,
     164,   136,   119,   140,   164,   117,   119,   140,   147,   164,
      92,     3,    89,   135,     3,    89,    93,   135,   140,   164,
      92,     3,   135,     3,    89,   135,    94,     3,    94,    92,
      94,   136,   140,   164,    92,     1,    92,    94,    69,     1,
     155,     1,   155,     1,   155,     1,   155,     1,   155,     1,
     155,     1,   155,     1,   155,     1,   155,     1,   155,     1,
     136,     1,   155,     1,   155,     1,   155,     1,   155,     1,
     155,     1,   155,     1,   155,     1,   155,     1,   155,     1,
     155,    90,   136,     3,    39,    90,   136,    92,   145,   146,
     148,    90,    26,     3,    90,    89,    93,   106,   108,   120,
     120,     3,    60,    61,   129,   130,   132,   136,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,    94,   153,
      52,   121,   120,     3,    94,    94,    93,    89,   118,     3,
       3,   136,     3,   155,   136,     3,     3,     3,   155,     3,
      94,   135,   136,   136,   136,   136,   136,   136,   136,   136,
     136,   136,     1,    90,   136,   136,   136,   136,   136,   136,
     136,   136,   136,   136,   135,    90,   120,     3,   135,    90,
      89,    92,    92,    27,    91,   111,   113,   149,   162,   164,
      89,    90,     3,   111,     3,   104,   120,    56,    56,   130,
     135,     3,    62,   129,   152,    55,     3,     3,    52,   155,
       3,   136,   135,   135,    94,     1,   136,    94,    94,   135,
      94,    94,   135,   140,    92,   112,   113,     3,    26,   111,
     111,     3,   104,    34,     3,   120,   136,   120,   120,     3,
     135,     3,     3,    94,    94,    89,    92,     3,     3,     3,
     120,     3,   120,    55,    56,   113,   120,   120,   120,    23,
     120,    23,    23,    23,     3,    56,     3,     3,     3
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,    98,    99,   100,   100,   101,   101,   101,   101,   101,
     102,   103,   103,   103,   104,   104,   104,   106,   105,   105,
     107,   107,   108,   108,   108,   109,   109,   109,   109,   110,
     110,   110,   111,   111,   111,   111,   112,   112,   113,   113,
     114,   114,   114,   114,   114,   114,   114,   114,   114,   114,
     114,   114,   114,   114,   114,   114,   114,   114,   114,   114,
     114,   114,   115,   115,   115,   116,   117,   117,   118,   118,
     119,   119,   119,   119,   120,   120,   120,   121,   121,   121,
     121,   121,   121,   121,   121,   121,   121,   121,   121,   121,
     121,   122,   123,   123,   123,   123,   124,   125,   125,   126,
     127,   128,   129,   129,   130,   130,   130,   131,   132,   132,
     133,   133,   134,   135,   135,   135,   136,   136,   136,   136,
     136,   136,   136,   136,   136,   136,   136,   136,   136,   136,
     136,   136,   136,   136,   137,   138,   138,   138,   138,   138,
     138,   139,   140,   140,   140,   141,   141,   141,   141,   141,
     141,   142,   142,   142,   142,   143,   143,   143,   143,   143,
     143,   143,   143,   144,   144,   144,   144,   144,   144,   144,
     144,   144,   144,   144,   144,   144,   144,   144,   144,   144,
     144,   144,   144,   144,   144,   144,   144,   144,   144,   144,
     144,   144,   144,   144,   144,   144,   144,   144,   144,   144,
     144,   144,   144,   145,   145,   146,   147,   147,   147,   147,
     148,   148,   149,   149,   149,   150,   150,   150,   150,   150,
     151,   151,   151,   151,   151,   152,   153,   153,   153,   154,
     154,   154,   155,   155,   156,   157,   157,   158,   158,   159,
     160,   161,   162,   163,   164,   165
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     1,     2,     0,     1,     1,     1,     1,     1,
       3,     3,     4,     1,     1,     1,     1,     0,     7,     3,
       3,     1,     1,     1,     1,    10,     9,    10,    10,     3,
       3,     2,     3,     2,     1,     1,     3,     1,     1,     1,
       2,     3,     4,     6,     4,     3,     3,     4,     6,     4,
       3,     2,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     1,     2,     4,     5,     2,     1,     1,     3,     0,
       3,     2,     3,     2,     2,     1,     0,     4,     4,     1,
       3,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     5,     3,     5,     4,     6,     5,     2,     1,     5,
       5,     5,     4,     3,     2,     1,     2,     5,     1,     1,
       7,     9,     6,     3,     4,     1,     1,     3,     3,     2,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     5,     6,     5,     5,     6,     5,
       5,     3,     4,     4,     4,     3,     3,     3,     3,     4,
       3,     5,     5,     4,     3,     2,     2,     2,     2,     2,
       2,     2,     2,     4,     3,     4,     3,     4,     3,     4,
       3,     4,     3,     4,     3,     4,     3,     4,     3,     4,
       3,     4,     3,     4,     3,     4,     3,     4,     3,     4,
       3,     4,     3,     4,     3,     4,     3,     4,     3,     4,
       3,     4,     3,     1,     1,     3,     1,     1,     1,     1,
       3,     1,     3,     3,     3,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     0,     1,     1,     1,     1,     1,     1,
       1,     2,     1,     1,     1,     1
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
        yyerror (parm, scanner, csound, astTree, YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF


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




# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value, parm, scanner, csound, astTree); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, PARSE_PARM *parm, void *scanner, CSOUND * csound, TREE ** astTree)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  YY_USE (parm);
  YY_USE (scanner);
  YY_USE (csound);
  YY_USE (astTree);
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
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, PARSE_PARM *parm, void *scanner, CSOUND * csound, TREE ** astTree)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep, parm, scanner, csound, astTree);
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
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule, PARSE_PARM *parm, void *scanner, CSOUND * csound, TREE ** astTree)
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
                       &yyvsp[(yyi + 1) - (yynrhs)], parm, scanner, csound, astTree);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule, parm, scanner, csound, astTree); \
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
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep, PARSE_PARM *parm, void *scanner, CSOUND * csound, TREE ** astTree)
{
  YY_USE (yyvaluep);
  YY_USE (parm);
  YY_USE (scanner);
  YY_USE (csound);
  YY_USE (astTree);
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
yyparse (PARSE_PARM *parm, void *scanner, CSOUND * csound, TREE ** astTree)
{
/* Lookahead token kind.  */
int yychar;


/* The semantic value of the lookahead symbol.  */
/* Default value used for initialization, for pacifying older GCCs
   or non-GCC compilers.  */
YY_INITIAL_VALUE (static YYSTYPE yyval_default;)
YYSTYPE yylval YY_INITIAL_VALUE (= yyval_default);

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

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;

  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYPTRDIFF_T yymsg_alloc = sizeof yymsgbuf;

#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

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

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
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
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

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
      yychar = yylex (&yylval, csound, scanner);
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


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* orcfile: root_statement_list  */
#line 189 "Engine/csound_orc.y"
          {
              if ((yyvsp[0].tree) != NULL)
                *astTree = (yyvsp[0].tree);
              else
                *astTree = NULL;
              csound->synterrcnt = csound_orcnerrs;
              if (csoundGetDebug(csound) & DEBUG_PARSER ||
		  csoundGetDebug(csound) & DEBUG_TREE)
                print_tree(csound, "ALL:\n", (yyvsp[0].tree));
          }
#line 2554 "csound_orcparse.c"
    break;

  case 3: /* root_statement_list: root_statement_list root_statement  */
#line 203 "Engine/csound_orc.y"
                      { (yyval.tree) = parser_append(csound, (yyvsp[-1].tree), (yyvsp[0].tree)); }
#line 2560 "csound_orcparse.c"
    break;

  case 4: /* root_statement_list: %empty  */
#line 205 "Engine/csound_orc.y"
                      { (yyval.tree) = NULL; }
#line 2566 "csound_orcparse.c"
    break;

  case 10: /* struct_definition: STRUCT_TOKEN identifier struct_arg_list  */
#line 218 "Engine/csound_orc.y"
                  { (yyval.tree) = make_node(csound,LINE,LOCN, STRUCT_TOKEN, (yyvsp[-1].tree), (yyvsp[0].tree)); }
#line 2572 "csound_orcparse.c"
    break;

  case 11: /* struct_arg_list: struct_arg_list ',' struct_arg  */
#line 222 "Engine/csound_orc.y"
                { (yyval.tree) = parser_append(csound, (yyvsp[-2].tree), (yyvsp[0].tree)); }
#line 2578 "csound_orcparse.c"
    break;

  case 12: /* struct_arg_list: struct_arg_list ',' NEWLINE struct_arg  */
#line 224 "Engine/csound_orc.y"
                 { (yyval.tree) = parser_append(csound, (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 2584 "csound_orcparse.c"
    break;

  case 17: /* $@1: %empty  */
#line 233 "Engine/csound_orc.y"
                    { csound_orcput_ilocn(scanner, LINE, LOCN); }
#line 2590 "csound_orcparse.c"
    break;

  case 18: /* instr_definition: INSTR_TOKEN instr_id_list NEWLINE $@1 statement_list ENDIN_TOKEN NEWLINE  */
#line 235 "Engine/csound_orc.y"
                  {  (yyval.tree) = make_node(csound, (int32_t) csound_orcget_iline(scanner),
                                  csound_orcget_ilocn(scanner), INSTR_TOKEN,
                                  (yyvsp[-5].tree), (yyvsp[-2].tree));
                 }
#line 2599 "csound_orcparse.c"
    break;

  case 19: /* instr_definition: INSTR_TOKEN NEWLINE error  */
#line 240 "Engine/csound_orc.y"
                 { csound->ErrorMsg(csound, Str("No number following instr\n"));
                  (yyval.tree) = NULL;
                 }
#line 2607 "csound_orcparse.c"
    break;

  case 20: /* instr_id_list: instr_id_list ',' instr_id  */
#line 247 "Engine/csound_orc.y"
                  { (yyval.tree) = parser_append(csound, (yyvsp[-2].tree), (yyvsp[0].tree)); }
#line 2613 "csound_orcparse.c"
    break;

  case 25: /* udo_definition: UDOSTART_DEFINITION identifier ',' UDO_IDENT ',' UDO_IDENT NEWLINE statement_list UDOEND_TOKEN NEWLINE  */
#line 259 "Engine/csound_orc.y"
              {
                TREE *udoTop = make_leaf(csound, LINE,LOCN, UDO_TOKEN,
                                         (ORCTOKEN *)NULL);
                TREE *ident = (yyvsp[-8].tree);
                TREE *udoAns = make_leaf(csound, LINE,LOCN, UDO_ANS_TOKEN, (yyvsp[-6].token));
                TREE *udoArgs = make_leaf(csound, LINE,LOCN, UDO_ARGS_TOKEN, (yyvsp[-4].token));
                if (UNLIKELY(PARSER_DEBUG))
                  csound->Message(csound, "UDO COMPLETE\n");

                udoTop->left = ident;
                ident->left = udoAns;
                ident->right = udoArgs;

                udoTop->right = (yyvsp[-2].tree);

                (yyval.tree) = udoTop;

                if (UNLIKELY(PARSER_DEBUG))
                  print_tree(csound, "UDO\n", (yyval.tree));

              }
#line 2639 "csound_orcparse.c"
    break;

  case 26: /* udo_definition: UDOSTART_DEFINITION identifier udo_arg_list ':' udo_out_arg_list NEWLINE statement_list UDOEND_TOKEN NEWLINE  */
#line 282 "Engine/csound_orc.y"
              {
                TREE *udoTop = make_leaf(csound, LINE, LOCN, UDO_TOKEN,
                                        (ORCTOKEN*)NULL);
                (yyval.tree) = udoTop;
                udoTop->left = (yyvsp[-7].tree);
                (yyvsp[-7].tree)->left = (yyvsp[-4].tree);
                (yyvsp[-7].tree)->right = (yyvsp[-6].tree);
                (yyval.tree)->right = (yyvsp[-2].tree);
              }
#line 2653 "csound_orcparse.c"
    break;

  case 27: /* udo_definition: UDOSTART_DEFINITION identifier udo_arg_list ':' NEWLINE udo_out_arg_list NEWLINE statement_list UDOEND_TOKEN NEWLINE  */
#line 293 "Engine/csound_orc.y"
              {
                TREE *udoTop = make_leaf(csound, LINE, LOCN, UDO_TOKEN,
                                        (ORCTOKEN*)NULL);
                (yyval.tree) = udoTop;
                udoTop->left = (yyvsp[-8].tree);
                (yyvsp[-8].tree)->left = (yyvsp[-4].tree);
                (yyvsp[-8].tree)->right = (yyvsp[-7].tree);
                (yyval.tree)->right = (yyvsp[-2].tree);
              }
#line 2667 "csound_orcparse.c"
    break;

  case 28: /* udo_definition: UDOSTART_DEFINITION identifier udo_arg_list NEWLINE ':' udo_out_arg_list NEWLINE statement_list UDOEND_TOKEN NEWLINE  */
#line 304 "Engine/csound_orc.y"
              {
                TREE *udoTop = make_leaf(csound, LINE, LOCN, UDO_TOKEN,
                                        (ORCTOKEN*)NULL);
                (yyval.tree) = udoTop;
                udoTop->left = (yyvsp[-8].tree);
                (yyvsp[-8].tree)->left = (yyvsp[-4].tree);
                (yyvsp[-8].tree)->right = (yyvsp[-7].tree);
                (yyval.tree)->right = (yyvsp[-2].tree);
              }
#line 2681 "csound_orcparse.c"
    break;

  case 29: /* udo_arg_list: '(' out_arg_list ')'  */
#line 317 "Engine/csound_orc.y"
             { (yyval.tree) = (yyvsp[-1].tree);  }
#line 2687 "csound_orcparse.c"
    break;

  case 30: /* udo_arg_list: '(' out_arg_list_array ')'  */
#line 319 "Engine/csound_orc.y"
             { (yyval.tree) = (yyvsp[-1].tree);  }
#line 2693 "csound_orcparse.c"
    break;

  case 31: /* udo_arg_list: '(' ')'  */
#line 321 "Engine/csound_orc.y"
             { (yyval.tree) = make_leaf(csound, LINE, LOCN, T_IDENT, make_token(csound, "0", NULL)); }
#line 2699 "csound_orcparse.c"
    break;

  case 32: /* udo_out_arg_list: '(' out_type_list ')'  */
#line 325 "Engine/csound_orc.y"
             { (yyval.tree) = (yyvsp[-1].tree); }
#line 2705 "csound_orcparse.c"
    break;

  case 33: /* udo_out_arg_list: '(' ')'  */
#line 327 "Engine/csound_orc.y"
             { (yyval.tree) = make_leaf(csound, LINE, LOCN, T_IDENT, make_token(csound, "0", NULL)); }
#line 2711 "csound_orcparse.c"
    break;

  case 34: /* udo_out_arg_list: VOID_TOKEN  */
#line 329 "Engine/csound_orc.y"
             { (yyval.tree) = make_leaf(csound, LINE, LOCN, T_IDENT, make_token(csound, "0", NULL)); }
#line 2717 "csound_orcparse.c"
    break;

  case 36: /* out_type_list: out_type_list ',' out_type  */
#line 334 "Engine/csound_orc.y"
              { (yyval.tree) = parser_append(csound, (yyvsp[-2].tree), (yyvsp[0].tree)); }
#line 2723 "csound_orcparse.c"
    break;

  case 40: /* opcall: identifier NEWLINE  */
#line 349 "Engine/csound_orc.y"
          { (yyval.tree) = make_leaf(csound, LINE,LOCN, T_OPCALL, NULL);
            (yyval.tree)->left = (yyvsp[-1].tree);
          }
#line 2731 "csound_orcparse.c"
    break;

  case 41: /* opcall: out_arg_list expr_list NEWLINE  */
#line 354 "Engine/csound_orc.y"
          { (yyval.tree) = make_leaf(csound, LINE,LOCN, T_OPCALL, NULL);
            (yyval.tree)->left = (yyvsp[-2].tree);
            (yyval.tree)->right = (yyvsp[-1].tree);
          }
#line 2740 "csound_orcparse.c"
    break;

  case 42: /* opcall: out_arg_list '(' ')' NEWLINE  */
#line 359 "Engine/csound_orc.y"
          { (yyval.tree) = make_leaf(csound, LINE,LOCN, T_OPCALL, NULL);
            (yyval.tree)->left = (yyvsp[-3].tree);
            /*$$->right = $2; */
          }
#line 2749 "csound_orcparse.c"
    break;

  case 43: /* opcall: out_arg_list identifier ',' optnewline expr_list NEWLINE  */
#line 364 "Engine/csound_orc.y"
          { (yyval.tree) = make_node(csound, LINE, LOCN, T_OPCALL, (yyvsp[-5].tree),
                           parser_append(csound, (yyvsp[-4].tree), (yyvsp[-1].tree)));
            (yyval.tree)->markup = &LEGACY_OPCODE_COMMA;
          }
#line 2758 "csound_orcparse.c"
    break;

  case 44: /* opcall: out_arg_list identifier expr_list NEWLINE  */
#line 369 "Engine/csound_orc.y"
          { (yyval.tree) = make_leaf(csound, LINE,LOCN, T_OPCALL, NULL);
            (yyval.tree)->left = (yyvsp[-2].tree);
            (yyvsp[-2].tree)->type = T_OPCALL;
            (yyvsp[-2].tree)->left = (yyvsp[-3].tree);
            (yyvsp[-2].tree)->right = (yyvsp[-1].tree);
          }
#line 2769 "csound_orcparse.c"
    break;

  case 45: /* opcall: out_arg_list identifier NEWLINE  */
#line 376 "Engine/csound_orc.y"
          { (yyval.tree) = make_leaf(csound, LINE,LOCN, T_OPCALL, NULL);
            if ((yyvsp[-1].tree)->value != NULL && (yyvsp[-1].tree)->value->lexeme != NULL &&
                strcmp((yyvsp[-1].tree)->value->lexeme, "init") == 0) {
              (yyval.tree)->left = (yyvsp[-1].tree);
              (yyvsp[-1].tree)->type = T_OPCALL;
              (yyvsp[-1].tree)->left = (yyvsp[-2].tree);
            } else {
              (yyval.tree)->left = (yyvsp[-2].tree);
              (yyval.tree)->right = (yyvsp[-1].tree);
            }
          }
#line 2785 "csound_orcparse.c"
    break;

  case 46: /* opcall: out_arg_list_array expr_list NEWLINE  */
#line 388 "Engine/csound_orc.y"
          { (yyval.tree) = make_leaf(csound, LINE,LOCN, T_OPCALL, NULL);
            (yyval.tree)->left = (yyvsp[-2].tree);
            (yyval.tree)->right = (yyvsp[-1].tree);
          }
#line 2794 "csound_orcparse.c"
    break;

  case 47: /* opcall: out_arg_list_array '(' ')' NEWLINE  */
#line 393 "Engine/csound_orc.y"
          { (yyval.tree) = make_leaf(csound, LINE,LOCN, T_OPCALL, NULL);
            (yyval.tree)->left = (yyvsp[-3].tree);
            /*$$->right = $2; */
          }
#line 2803 "csound_orcparse.c"
    break;

  case 48: /* opcall: out_arg_list_array identifier ',' optnewline expr_list NEWLINE  */
#line 398 "Engine/csound_orc.y"
          { (yyval.tree) = make_node(csound, LINE, LOCN, T_OPCALL, (yyvsp[-5].tree),
                           parser_append(csound, (yyvsp[-4].tree), (yyvsp[-1].tree)));
            (yyval.tree)->markup = &LEGACY_OPCODE_COMMA;
          }
#line 2812 "csound_orcparse.c"
    break;

  case 49: /* opcall: out_arg_list_array identifier expr_list NEWLINE  */
#line 403 "Engine/csound_orc.y"
          { (yyval.tree) = make_leaf(csound, LINE,LOCN, T_OPCALL, NULL);
            (yyval.tree)->left = (yyvsp[-2].tree);
            (yyvsp[-2].tree)->type = T_OPCALL;
            (yyvsp[-2].tree)->left = (yyvsp[-3].tree);
            (yyvsp[-2].tree)->right = (yyvsp[-1].tree);
          }
#line 2823 "csound_orcparse.c"
    break;

  case 50: /* opcall: out_arg_list_array identifier NEWLINE  */
#line 410 "Engine/csound_orc.y"
          { (yyval.tree) = make_leaf(csound, LINE,LOCN, T_OPCALL, NULL);
            if ((yyvsp[-1].tree)->value != NULL && (yyvsp[-1].tree)->value->lexeme != NULL &&
                strcmp((yyvsp[-1].tree)->value->lexeme, "init") == 0) {
              (yyval.tree)->left = (yyvsp[-1].tree);
              (yyvsp[-1].tree)->type = T_OPCALL;
              (yyvsp[-1].tree)->left = (yyvsp[-2].tree);
            } else {
              (yyval.tree)->left = (yyvsp[-2].tree);
              (yyval.tree)->right = (yyvsp[-1].tree);
            }
          }
#line 2839 "csound_orcparse.c"
    break;

  case 51: /* opcall: function_call NEWLINE  */
#line 422 "Engine/csound_orc.y"
          { (yyval.tree) = (yyvsp[-1].tree); }
#line 2845 "csound_orcparse.c"
    break;

  case 52: /* opcall: function_call '+' expr_list NEWLINE  */
#line 424 "Engine/csound_orc.y"
        { (yyval.tree) = make_opcall_from_func_start(csound, LINE, LOCN, '+', (yyvsp[-3].tree), (yyvsp[-1].tree));  }
#line 2851 "csound_orcparse.c"
    break;

  case 53: /* opcall: function_call '-' expr_list NEWLINE  */
#line 426 "Engine/csound_orc.y"
          { (yyval.tree) = make_opcall_from_func_start(csound, LINE, LOCN, '-', (yyvsp[-3].tree), (yyvsp[-1].tree)); }
#line 2857 "csound_orcparse.c"
    break;

  case 54: /* opcall: function_call '*' expr_list NEWLINE  */
#line 428 "Engine/csound_orc.y"
          { (yyval.tree) = make_opcall_from_func_start(csound, LINE, LOCN, '*', (yyvsp[-3].tree), (yyvsp[-1].tree)); }
#line 2863 "csound_orcparse.c"
    break;

  case 55: /* opcall: function_call '/' expr_list NEWLINE  */
#line 430 "Engine/csound_orc.y"
          { (yyval.tree) = make_opcall_from_func_start(csound, LINE, LOCN, '/', (yyvsp[-3].tree), (yyvsp[-1].tree)); }
#line 2869 "csound_orcparse.c"
    break;

  case 56: /* opcall: function_call '^' expr_list NEWLINE  */
#line 432 "Engine/csound_orc.y"
          { (yyval.tree) = make_opcall_from_func_start(csound, LINE, LOCN, '^', (yyvsp[-3].tree), (yyvsp[-1].tree)); }
#line 2875 "csound_orcparse.c"
    break;

  case 57: /* opcall: function_call '%' expr_list NEWLINE  */
#line 434 "Engine/csound_orc.y"
          { (yyval.tree) = make_opcall_from_func_start(csound, LINE, LOCN, '%', (yyvsp[-3].tree), (yyvsp[-1].tree)); }
#line 2881 "csound_orcparse.c"
    break;

  case 58: /* opcall: function_call '|' expr_list NEWLINE  */
#line 436 "Engine/csound_orc.y"
          { (yyval.tree) = make_opcall_from_func_start(csound, LINE, LOCN, '|', (yyvsp[-3].tree), (yyvsp[-1].tree)); }
#line 2887 "csound_orcparse.c"
    break;

  case 59: /* opcall: function_call '&' expr_list NEWLINE  */
#line 438 "Engine/csound_orc.y"
          { (yyval.tree) = make_opcall_from_func_start(csound, LINE, LOCN, '&', (yyvsp[-3].tree), (yyvsp[-1].tree)); }
#line 2893 "csound_orcparse.c"
    break;

  case 60: /* opcall: function_call '#' expr_list NEWLINE  */
#line 440 "Engine/csound_orc.y"
          { (yyval.tree) = make_opcall_from_func_start(csound, LINE, LOCN, '#', (yyvsp[-3].tree), (yyvsp[-1].tree)); }
#line 2899 "csound_orcparse.c"
    break;

  case 61: /* opcall: legacy_no_output_call  */
#line 442 "Engine/csound_orc.y"
          { if ((yyvsp[0].tree) == NULL) YYABORT;
            (yyval.tree) = (yyvsp[0].tree); }
#line 2906 "csound_orcparse.c"
    break;

  case 62: /* legacy_no_output_call: multi_out_arg_list NEWLINE  */
#line 447 "Engine/csound_orc.y"
                        { (yyval.tree) = make_legacy_no_output_call(csound, (yyvsp[-1].tree), NULL); }
#line 2912 "csound_orcparse.c"
    break;

  case 63: /* legacy_no_output_call: legacy_initial_comma optnewline expr_list NEWLINE  */
#line 449 "Engine/csound_orc.y"
                        { (yyval.tree) = make_legacy_no_output_call(csound, (yyvsp[-3].tree), (yyvsp[-1].tree)); }
#line 2918 "csound_orcparse.c"
    break;

  case 64: /* legacy_no_output_call: out_arg_list ',' legacy_first_arg legacy_arg_tail NEWLINE  */
#line 451 "Engine/csound_orc.y"
                        { (yyval.tree) = make_legacy_no_output_call(
                              csound, (yyvsp[-4].tree), parser_append(csound, (yyvsp[-2].tree), (yyvsp[-1].tree))); }
#line 2925 "csound_orcparse.c"
    break;

  case 65: /* legacy_initial_comma: out_arg_list ','  */
#line 458 "Engine/csound_orc.y"
                     { (yyval.tree) = (yyvsp[-1].tree); }
#line 2931 "csound_orcparse.c"
    break;

  case 68: /* legacy_arg_tail: ',' optnewline expr_list  */
#line 465 "Engine/csound_orc.y"
                                           { (yyval.tree) = (yyvsp[0].tree); }
#line 2937 "csound_orcparse.c"
    break;

  case 69: /* legacy_arg_tail: %empty  */
#line 466 "Engine/csound_orc.y"
                              { (yyval.tree) = NULL; }
#line 2943 "csound_orcparse.c"
    break;

  case 70: /* function_call: typed_identifierb expr_list ')'  */
#line 470 "Engine/csound_orc.y"
              { (yyval.tree) = (yyvsp[-2].tree);
                (yyvsp[-2].tree)->type = T_FUNCTION;
                (yyvsp[-2].tree)->right = (yyvsp[-1].tree); }
#line 2951 "csound_orcparse.c"
    break;

  case 71: /* function_call: typed_identifierb ')'  */
#line 474 "Engine/csound_orc.y"
              { (yyval.tree) = (yyvsp[-1].tree);
                (yyvsp[-1].tree)->type = T_FUNCTION; }
#line 2958 "csound_orcparse.c"
    break;

  case 72: /* function_call: identifierb expr_list ')'  */
#line 477 "Engine/csound_orc.y"
              { (yyval.tree) = (yyvsp[-2].tree);
                (yyvsp[-2].tree)->type = T_FUNCTION;
                (yyvsp[-2].tree)->right = (yyvsp[-1].tree); }
#line 2966 "csound_orcparse.c"
    break;

  case 73: /* function_call: identifierb ')'  */
#line 481 "Engine/csound_orc.y"
              { (yyval.tree) = (yyvsp[-1].tree);
                (yyvsp[-1].tree)->type = T_FUNCTION; }
#line 2973 "csound_orcparse.c"
    break;

  case 74: /* statement_list: statement_list statement  */
#line 486 "Engine/csound_orc.y"
                {
                    (yyval.tree) = parser_append(csound, (yyvsp[-1].tree), (yyvsp[0].tree));
                }
#line 2981 "csound_orcparse.c"
    break;

  case 76: /* statement_list: %empty  */
#line 490 "Engine/csound_orc.y"
                  {
                    /* This rule allows for empty statement lists, but
                    in turn causes a lot of shift/reduce errors to be
                    reported.  The parser works with this, but we should
                    perhaps look at expanding the other rules to work
                    without statement_list in them. */
                    (yyval.tree) = NULL;
                  }
#line 2994 "csound_orcparse.c"
    break;

  case 77: /* statement: out_arg_list assignment expr_list NEWLINE  */
#line 501 "Engine/csound_orc.y"
                {
                  (yyval.tree) = (yyvsp[-2].tree);
                  (yyval.tree)->left = (yyvsp[-3].tree);

                  if((yyvsp[-2].tree)->right != NULL) {
                    TREE* op = (yyvsp[-2].tree)->right;
                    (yyvsp[-2].tree)->right = NULL;
                    op->right = (yyvsp[-1].tree);
                    op->left = copy_node(csound, (yyvsp[-3].tree));
                    (yyval.tree)->right = op;
                  } else {
                    (yyval.tree)->right = (yyvsp[-1].tree);
                  }
                }
#line 3013 "csound_orcparse.c"
    break;

  case 78: /* statement: out_arg_list_array assignment_array expr_list NEWLINE  */
#line 516 "Engine/csound_orc.y"
                {
                  (yyval.tree) = (yyvsp[-2].tree);
                  (yyval.tree)->left = (yyvsp[-3].tree);

                  if((yyvsp[-2].tree)->right != NULL) {
                    TREE* op = (yyvsp[-2].tree)->right;
                    (yyvsp[-2].tree)->right = NULL;
                    op->right = (yyvsp[-1].tree);
                    op->left = copy_node(csound, (yyvsp[-3].tree));
                    (yyval.tree)->right = op;
                  } else {
                    (yyval.tree)->right = (yyvsp[-1].tree);
                  }
                }
#line 3032 "csound_orcparse.c"
    break;

  case 80: /* statement: goto identifier NEWLINE  */
#line 532 "Engine/csound_orc.y"
                {
                    (yyvsp[-2].tree)->left = NULL;
                    (yyvsp[-2].tree)->right = (yyvsp[-1].tree);
                    (yyval.tree) = (yyvsp[-2].tree);
                }
#line 3042 "csound_orcparse.c"
    break;

  case 87: /* statement: BREAK_TOKEN  */
#line 545 "Engine/csound_orc.y"
            { (yyval.tree) = make_leaf(csound, LINE, LOCN, BREAK_TOKEN, (yyvsp[0].token)); }
#line 3048 "csound_orcparse.c"
    break;

  case 88: /* statement: CONTINUE_TOKEN  */
#line 547 "Engine/csound_orc.y"
            { (yyval.tree) = make_leaf(csound, LINE, LOCN, CONTINUE_TOKEN, (yyvsp[0].token)); }
#line 3054 "csound_orcparse.c"
    break;

  case 89: /* statement: LABEL_TOKEN  */
#line 549 "Engine/csound_orc.y"
            { (yyval.tree) = make_leaf(csound, LINE, LOCN, LABEL_TOKEN, (yyvsp[0].token)); }
#line 3060 "csound_orcparse.c"
    break;

  case 90: /* statement: NEWLINE  */
#line 551 "Engine/csound_orc.y"
            { (yyval.tree) = NULL; }
#line 3066 "csound_orcparse.c"
    break;

  case 91: /* if_goto: IF_TOKEN expr goto T_IDENT NEWLINE  */
#line 557 "Engine/csound_orc.y"
              {
                  (yyvsp[-2].tree)->left = NULL;
                  (yyvsp[-2].tree)->right = make_leaf(csound, LINE,LOCN, T_IDENT, (yyvsp[-1].token));
                  (yyval.tree) = make_node(csound,LINE,LOCN, IF_TOKEN, (yyvsp[-3].tree), (yyvsp[-2].tree));
              }
#line 3076 "csound_orcparse.c"
    break;

  case 92: /* if_then: if_then_base ENDIF_TOKEN NEWLINE  */
#line 565 "Engine/csound_orc.y"
          { (yyval.tree) = (yyvsp[-2].tree); }
#line 3082 "csound_orcparse.c"
    break;

  case 93: /* if_then: if_then_base ELSE_TOKEN statement_list ENDIF_TOKEN NEWLINE  */
#line 567 "Engine/csound_orc.y"
          { (yyval.tree) = (yyvsp[-4].tree);
            (yyval.tree)->right->next = make_node(csound,LINE,LOCN, ELSE_TOKEN, NULL, (yyvsp[-2].tree)); }
#line 3089 "csound_orcparse.c"
    break;

  case 94: /* if_then: if_then_base elseif_list ENDIF_TOKEN NEWLINE  */
#line 570 "Engine/csound_orc.y"
          { (yyval.tree) = (yyvsp[-3].tree);
            (yyval.tree)->right->next = (yyvsp[-2].tree); }
#line 3096 "csound_orcparse.c"
    break;

  case 95: /* if_then: if_then_base elseif_list ELSE_TOKEN statement_list ENDIF_TOKEN NEWLINE  */
#line 573 "Engine/csound_orc.y"
          { TREE * tempLastNode;
            (yyval.tree) = (yyvsp[-5].tree);
            (yyval.tree)->right->next = (yyvsp[-4].tree);

            tempLastNode = (yyval.tree);

            while (tempLastNode->right!=NULL && tempLastNode->right->next!=NULL) {
              tempLastNode = tempLastNode->right->next;
            }
            tempLastNode->right->next = make_node(csound, LINE,LOCN, ELSE_TOKEN, NULL, (yyvsp[-2].tree));
            }
#line 3112 "csound_orcparse.c"
    break;

  case 96: /* if_then_base: IF_TOKEN expr then NEWLINE statement_list  */
#line 587 "Engine/csound_orc.y"
              { (yyvsp[-2].tree)->right = (yyvsp[0].tree);
                (yyval.tree) = make_node(csound,LINE,LOCN, IF_TOKEN, (yyvsp[-3].tree), (yyvsp[-2].tree)); }
#line 3119 "csound_orcparse.c"
    break;

  case 97: /* elseif_list: elseif_list elseif  */
#line 592 "Engine/csound_orc.y"
              { TREE * tempLastNode = (yyvsp[-1].tree);
                while (tempLastNode->right!=NULL &&
                  tempLastNode->right->next!=NULL) {
                  tempLastNode = tempLastNode->right->next;
                }
                tempLastNode->right->next = (yyvsp[0].tree);
                (yyval.tree) = (yyvsp[-1].tree); }
#line 3131 "csound_orcparse.c"
    break;

  case 98: /* elseif_list: elseif  */
#line 599 "Engine/csound_orc.y"
                     { (yyval.tree) = (yyvsp[0].tree); }
#line 3137 "csound_orcparse.c"
    break;

  case 99: /* elseif: ELSEIF_TOKEN expr then NEWLINE statement_list  */
#line 603 "Engine/csound_orc.y"
            { (yyvsp[-2].tree)->right = (yyvsp[0].tree);
              (yyval.tree) = make_node(csound,LINE,LOCN, ELSEIF_TOKEN, (yyvsp[-3].tree), (yyvsp[-2].tree)); }
#line 3144 "csound_orcparse.c"
    break;

  case 100: /* until: UNTIL_TOKEN expr DO_TOKEN statement_list OD_TOKEN  */
#line 608 "Engine/csound_orc.y"
              { (yyval.tree) = make_leaf(csound,LINE,LOCN, UNTIL_TOKEN, (yyvsp[-4].token));
                (yyval.tree)->left = (yyvsp[-3].tree);
                (yyval.tree)->right = (yyvsp[-1].tree); }
#line 3152 "csound_orcparse.c"
    break;

  case 101: /* while: WHILE_TOKEN expr DO_TOKEN statement_list OD_TOKEN  */
#line 614 "Engine/csound_orc.y"
              { (yyval.tree) = make_leaf(csound,LINE,LOCN, WHILE_TOKEN, (yyvsp[-4].token));
                (yyval.tree)->left = (yyvsp[-3].tree);
                (yyval.tree)->right = (yyvsp[-1].tree); }
#line 3160 "csound_orcparse.c"
    break;

  case 102: /* case: CASE_TOKEN expr_list NEWLINE statement_list  */
#line 620 "Engine/csound_orc.y"
      {
        (yyval.tree) = make_leaf(csound, LINE, LOCN, CASE_TOKEN, (yyvsp[-3].token));
        (yyval.tree)->left = (yyvsp[-2].tree);
        (yyval.tree)->right = (yyvsp[0].tree);
      }
#line 3170 "csound_orcparse.c"
    break;

  case 103: /* case: DEFAULT_TOKEN NEWLINE statement_list  */
#line 626 "Engine/csound_orc.y"
      {
        (yyval.tree) = make_leaf(csound, LINE, LOCN, DEFAULT_TOKEN, (yyvsp[-2].token));
        (yyval.tree)->right = (yyvsp[0].tree);
      }
#line 3179 "csound_orcparse.c"
    break;

  case 104: /* case_list: case_list case  */
#line 633 "Engine/csound_orc.y"
            { TREE * tempLastNode = (yyvsp[-1].tree);
                while (tempLastNode->next != NULL) {
                  tempLastNode = tempLastNode->next;
                }
                tempLastNode->next = (yyvsp[0].tree);
                (yyval.tree) = (yyvsp[-1].tree); }
#line 3190 "csound_orcparse.c"
    break;

  case 105: /* case_list: case  */
#line 639 "Engine/csound_orc.y"
                   { (yyval.tree) = (yyvsp[0].tree); }
#line 3196 "csound_orcparse.c"
    break;

  case 106: /* case_list: NEWLINE case_list  */
#line 641 "Engine/csound_orc.y"
             {
              (yyval.tree) = (yyvsp[0].tree);
             }
#line 3204 "csound_orcparse.c"
    break;

  case 107: /* switch: SWITCH_TOKEN expr NEWLINE case_list ENDSW_TOKEN  */
#line 647 "Engine/csound_orc.y"
        {
          (yyval.tree) = make_leaf(csound,LINE,LOCN, SWITCH_TOKEN, (yyvsp[-4].token));
          (yyval.tree)->left = (yyvsp[-3].tree);
          (yyval.tree)->right = (yyvsp[-1].tree);
        }
#line 3214 "csound_orcparse.c"
    break;

  case 110: /* for_in: FOR_TOKEN for_var in expr DO_TOKEN statement_list OD_TOKEN  */
#line 659 "Engine/csound_orc.y"
        {
          (yyvsp[-4].tree)->left = (yyvsp[-3].tree);
          (yyvsp[-4].tree)->right = (yyvsp[-1].tree);
          (yyval.tree) = make_node(csound, LINE, LOCN, FOR_TOKEN, (yyvsp[-5].tree), (yyvsp[-4].tree));
        }
#line 3224 "csound_orcparse.c"
    break;

  case 111: /* for_in: FOR_TOKEN for_var ',' for_var in expr DO_TOKEN statement_list OD_TOKEN  */
#line 665 "Engine/csound_orc.y"
        {
          (yyvsp[-7].tree)->next = (yyvsp[-5].tree);
          (yyvsp[-4].tree)->left = (yyvsp[-3].tree);
          (yyvsp[-4].tree)->right = (yyvsp[-1].tree);
          (yyval.tree) = make_node(csound, LINE, LOCN, FOR_TOKEN, (yyvsp[-7].tree), (yyvsp[-4].tree));
        }
#line 3235 "csound_orcparse.c"
    break;

  case 112: /* declare_definition: DECLARE_TOKEN identifier udo_arg_list ':' udo_out_arg_list NEWLINE  */
#line 674 "Engine/csound_orc.y"
 {
   (yyval.tree) = make_leaf(csound, LINE, LOCN, T_DECLARE, make_token(csound, (yyvsp[-4].tree)->value->lexeme, NULL));
   (yyval.tree)->left = (yyvsp[-4].tree);
   (yyval.tree)->left->left = (yyvsp[-1].tree);
   (yyval.tree)->left->right = (yyvsp[-3].tree);
 }
#line 3246 "csound_orcparse.c"
    break;

  case 113: /* expr_list: expr_list ',' expr  */
#line 683 "Engine/csound_orc.y"
              { (yyval.tree) = parser_append(csound, (yyvsp[-2].tree), (yyvsp[0].tree)); }
#line 3252 "csound_orcparse.c"
    break;

  case 114: /* expr_list: expr_list ',' NEWLINE expr  */
#line 685 "Engine/csound_orc.y"
              { (yyval.tree) = parser_append(csound, (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3258 "csound_orcparse.c"
    break;

  case 117: /* expr: '(' expr ')'  */
#line 691 "Engine/csound_orc.y"
          { (yyval.tree) = (yyvsp[-1].tree) ; }
#line 3264 "csound_orcparse.c"
    break;

  case 118: /* expr: '(' expr error  */
#line 692 "Engine/csound_orc.y"
                            { (yyval.tree) = NULL;  }
#line 3270 "csound_orcparse.c"
    break;

  case 119: /* expr: '(' error  */
#line 693 "Engine/csound_orc.y"
                            { (yyval.tree) = NULL; }
#line 3276 "csound_orcparse.c"
    break;

  case 134: /* gen_array: '[' expr S_ELIPSIS2 expr_list ']'  */
#line 711 "Engine/csound_orc.y"
                                               {
            (yyval.tree) = make_leaf(csound, LINE,LOCN, T_FUNCTION, make_token(csound, "genarray", NULL));
            /* marks [a ... b] syntax, which for-in can lower to a counter
               loop; the token's value field is unused for function nodes */
            (yyval.tree)->value->value = 1;
            (yyval.tree)->right = (yyvsp[-3].tree);
            parser_append(csound, (yyval.tree)->right, (yyvsp[-1].tree));
             }
#line 3289 "csound_orcparse.c"
    break;

  case 135: /* slice_array: identifier '[' expr ':' expr_list ']'  */
#line 721 "Engine/csound_orc.y"
                                                 {
            (yyval.tree) = make_leaf(csound,LINE,LOCN, T_FUNCTION, make_token(csound, "slicearray", NULL));
            (yyval.tree)->right = (yyvsp[-5].tree);
            (yyval.tree)->right = parser_append(csound, (yyval.tree)->right, (yyvsp[-3].tree));
            parser_append(csound, (yyval.tree)->right, (yyvsp[-1].tree));
           }
#line 3300 "csound_orcparse.c"
    break;

  case 136: /* slice_array: identifier '[' ':' expr_list ']'  */
#line 728 "Engine/csound_orc.y"
                                             {
            (yyval.tree) = make_leaf(csound,LINE,LOCN, T_FUNCTION, make_token(csound, "slicearray", NULL));
            (yyval.tree)->right = (yyvsp[-4].tree);
            (yyval.tree)->right = parser_append(csound, (yyval.tree)->right,
                                       make_leaf(csound,LINE,LOCN, T_IDENT,
                                                 make_int(csound, "0", NULL)));
            parser_append(csound, (yyval.tree)->right, (yyvsp[-1].tree));
           }
#line 3313 "csound_orcparse.c"
    break;

  case 137: /* slice_array: identifier '[' expr ':' ']'  */
#line 737 "Engine/csound_orc.y"
                                       {
            (yyval.tree) = make_leaf(csound,LINE,LOCN, T_FUNCTION, make_token(csound, "slicearray", NULL));
            (yyval.tree)->right = (yyvsp[-4].tree);
            (yyval.tree)->right = parser_append(csound, (yyval.tree)->right, (yyvsp[-2].tree));
           }
#line 3323 "csound_orcparse.c"
    break;

  case 138: /* slice_array: expr '[' expr ':' expr_list ']'  */
#line 743 "Engine/csound_orc.y"
                                           {
            (yyval.tree) = make_leaf(csound,LINE,LOCN, T_FUNCTION, make_token(csound, "slicearray", NULL));
            (yyval.tree)->right = (yyvsp[-5].tree);
            (yyval.tree)->right = parser_append(csound, (yyval.tree)->right, (yyvsp[-3].tree));
            parser_append(csound, (yyval.tree)->right, (yyvsp[-1].tree));
           }
#line 3334 "csound_orcparse.c"
    break;

  case 139: /* slice_array: expr '[' ':' expr_list ']'  */
#line 750 "Engine/csound_orc.y"
                                       {
            (yyval.tree) = make_leaf(csound,LINE,LOCN, T_FUNCTION, make_token(csound, "slicearray", NULL));
            (yyval.tree)->right = (yyvsp[-4].tree);
            (yyval.tree)->right = parser_append(csound, (yyval.tree)->right,
                                       make_leaf(csound,LINE,LOCN, T_IDENT,
                                                 make_int(csound, "0", NULL)));
            parser_append(csound, (yyval.tree)->right, (yyvsp[-1].tree));
           }
#line 3347 "csound_orcparse.c"
    break;

  case 140: /* slice_array: expr '[' expr ':' ']'  */
#line 759 "Engine/csound_orc.y"
                                 {
            (yyval.tree) = make_leaf(csound,LINE,LOCN, T_FUNCTION, make_token(csound, "slicearray", NULL));
            (yyval.tree)->right = (yyvsp[-4].tree);
            (yyval.tree)->right = parser_append(csound, (yyval.tree)->right, (yyvsp[-2].tree));
           }
#line 3357 "csound_orcparse.c"
    break;

  case 141: /* static_array: '[' expr_list ']'  */
#line 766 "Engine/csound_orc.y"
                                 {
            (yyval.tree) = make_leaf(csound,LINE,LOCN, T_FUNCTION, make_token(csound, "fillarray", NULL));
            (yyval.tree)->right = (yyvsp[-1].tree);
          }
#line 3366 "csound_orcparse.c"
    break;

  case 142: /* array_expr: array_expr '[' expr ']'  */
#line 775 "Engine/csound_orc.y"
          {
            parser_append(csound, (yyvsp[-3].tree)->right, (yyvsp[-1].tree));
            (yyval.tree) = (yyvsp[-3].tree);
          }
#line 3375 "csound_orcparse.c"
    break;

  case 143: /* array_expr: identifier '[' expr ']'  */
#line 780 "Engine/csound_orc.y"
          {
            (yyval.tree) = make_node(csound, LINE, LOCN, T_ARRAY, (yyvsp[-3].tree), (yyvsp[-1].tree));
          }
#line 3383 "csound_orcparse.c"
    break;

  case 144: /* array_expr: function_call '[' expr ']'  */
#line 784 "Engine/csound_orc.y"
          {
            (yyval.tree) = make_node(csound, LINE, LOCN, T_ARRAY, (yyvsp[-3].tree), (yyvsp[-1].tree));
          }
#line 3391 "csound_orcparse.c"
    break;

  case 145: /* struct_expr: struct_expr '.' identifier  */
#line 790 "Engine/csound_orc.y"
            {
              (yyvsp[0].tree)->type = T_MEMBER_IDENT;
              // Important: Clear the next pointer of $3 to prevent it from being processed separately
              (yyvsp[0].tree)->next = NULL;
              (yyval.tree) = make_node(csound, LINE, LOCN, STRUCT_EXPR, (yyvsp[-2].tree), (yyvsp[0].tree));
            }
#line 3402 "csound_orcparse.c"
    break;

  case 146: /* struct_expr: struct_expr '.' array_expr  */
#line 797 "Engine/csound_orc.y"
            {
              /* Build a struct member node from array_expr's base identifier, then
                 attach the array indexing so nested chains like a.b[0] work. */
              TREE *memberLeaf;
              if ((yyvsp[0].tree)->value == NULL && (yyvsp[0].tree)->left != NULL && (yyvsp[0].tree)->left->type == T_IDENT) {
                memberLeaf = (yyvsp[0].tree)->left;
                memberLeaf->type = T_MEMBER_IDENT;
                memberLeaf->next = NULL;
              } else {
                char* memberName = (yyvsp[0].tree)->value == NULL ?
                                    (yyvsp[0].tree)->left->value->lexeme :
                                    (yyvsp[0].tree)->value->lexeme;
                memberLeaf = make_leaf(csound, LINE, LOCN, T_MEMBER_IDENT,
                                       make_token(csound, memberName, NULL));
              }
              /* Now make the array_expr index the struct member */
              (yyvsp[0].tree)->left = make_node(csound, LINE, LOCN, STRUCT_EXPR, (yyvsp[-2].tree), memberLeaf);
              (yyval.tree) = (yyvsp[0].tree);
            }
#line 3426 "csound_orcparse.c"
    break;

  case 147: /* struct_expr: array_expr '.' identifier  */
#line 817 "Engine/csound_orc.y"
            {
              (yyvsp[0].tree)->type = T_MEMBER_IDENT;
              (yyvsp[0].tree)->next = NULL;
              (yyval.tree) = make_node(csound, LINE, LOCN, STRUCT_EXPR, (yyvsp[-2].tree), (yyvsp[0].tree));
            }
#line 3436 "csound_orcparse.c"
    break;

  case 148: /* struct_expr: identifier '.' array_expr  */
#line 823 "Engine/csound_orc.y"
            {
              (yyvsp[-2].tree)->next = NULL;
              TREE *memberLeaf;
              if ((yyvsp[0].tree)->value == NULL && (yyvsp[0].tree)->left != NULL && (yyvsp[0].tree)->left->type == T_IDENT) {
                memberLeaf = (yyvsp[0].tree)->left;
                memberLeaf->type = T_MEMBER_IDENT;
                memberLeaf->next = NULL;
              } else {
                char* memberName = (yyvsp[0].tree)->value == NULL ?
                                    (yyvsp[0].tree)->left->value->lexeme :
                                    (yyvsp[0].tree)->value->lexeme;
                memberLeaf = make_leaf(csound, LINE, LOCN, T_MEMBER_IDENT,
                                       make_token(csound, memberName, NULL));
              }
              (yyvsp[0].tree)->left = make_node(csound, LINE, LOCN, STRUCT_EXPR, (yyvsp[-2].tree), memberLeaf);
              (yyval.tree) = (yyvsp[0].tree);
            }
#line 3458 "csound_orcparse.c"
    break;

  case 149: /* struct_expr: struct_expr '[' expr ']'  */
#line 841 "Engine/csound_orc.y"
            {
              (yyval.tree) = make_node(csound, LINE, LOCN, T_ARRAY, (yyvsp[-3].tree), (yyvsp[-1].tree));
            }
#line 3466 "csound_orcparse.c"
    break;

  case 150: /* struct_expr: identifier '.' identifier  */
#line 845 "Engine/csound_orc.y"
            {
              (yyvsp[-2].tree)->next = NULL;
              (yyvsp[0].tree)->type = T_MEMBER_IDENT;
              // Important: Clear the next pointer of $3 to prevent it from being processed separately
              (yyvsp[0].tree)->next = NULL;
              (yyval.tree) = make_node(csound, LINE, LOCN, STRUCT_EXPR, (yyvsp[-2].tree), (yyvsp[0].tree));
            }
#line 3478 "csound_orcparse.c"
    break;

  case 151: /* ternary_expr: expr '?' expr ':' expr  */
#line 855 "Engine/csound_orc.y"
            { (yyval.tree) = make_node(csound,LINE,LOCN, '?', (yyvsp[-4].tree),
                             make_node(csound, LINE,LOCN, ':', (yyvsp[-2].tree), (yyvsp[0].tree))); }
#line 3485 "csound_orcparse.c"
    break;

  case 152: /* ternary_expr: expr '?' expr ':' error  */
#line 857 "Engine/csound_orc.y"
                                    { (yyval.tree) = NULL; }
#line 3491 "csound_orcparse.c"
    break;

  case 153: /* ternary_expr: expr '?' expr error  */
#line 858 "Engine/csound_orc.y"
                                { (yyval.tree) = NULL; }
#line 3497 "csound_orcparse.c"
    break;

  case 154: /* ternary_expr: expr '?' error  */
#line 859 "Engine/csound_orc.y"
                           { (yyval.tree) = NULL; }
#line 3503 "csound_orcparse.c"
    break;

  case 155: /* unary_expr: '~' expr  */
#line 863 "Engine/csound_orc.y"
            { (yyval.tree) = make_node(csound, LINE,LOCN, '~', NULL, (yyvsp[0].tree));}
#line 3509 "csound_orcparse.c"
    break;

  case 156: /* unary_expr: '~' error  */
#line 864 "Engine/csound_orc.y"
                            { (yyval.tree) = NULL; }
#line 3515 "csound_orcparse.c"
    break;

  case 157: /* unary_expr: '!' expr  */
#line 865 "Engine/csound_orc.y"
                                { (yyval.tree) = make_node(csound, LINE,LOCN,
                                                    S_UNOT, (yyvsp[0].tree), NULL); }
#line 3522 "csound_orcparse.c"
    break;

  case 158: /* unary_expr: '!' error  */
#line 867 "Engine/csound_orc.y"
                              { (yyval.tree) = NULL; }
#line 3528 "csound_orcparse.c"
    break;

  case 159: /* unary_expr: '-' expr  */
#line 869 "Engine/csound_orc.y"
          {
              (yyval.tree) = make_node(csound,LINE,LOCN, S_UMINUS, NULL, (yyvsp[0].tree));
          }
#line 3536 "csound_orcparse.c"
    break;

  case 160: /* unary_expr: '-' error  */
#line 872 "Engine/csound_orc.y"
                              { (yyval.tree) = NULL; }
#line 3542 "csound_orcparse.c"
    break;

  case 161: /* unary_expr: '+' expr  */
#line 891 "Engine/csound_orc.y"
          {
              (yyval.tree) = make_node(csound,LINE,LOCN, S_UPLUS, NULL, (yyvsp[0].tree));
          }
#line 3550 "csound_orcparse.c"
    break;

  case 162: /* unary_expr: '+' error  */
#line 895 "Engine/csound_orc.y"
                              { (yyval.tree) = NULL; }
#line 3556 "csound_orcparse.c"
    break;

  case 163: /* binary_expr: expr '+' optnewline expr  */
#line 898 "Engine/csound_orc.y"
                                         { (yyval.tree) = make_node(csound, LINE,LOCN, '+', (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3562 "csound_orcparse.c"
    break;

  case 164: /* binary_expr: expr '+' error  */
#line 899 "Engine/csound_orc.y"
                           { (yyval.tree) = NULL; }
#line 3568 "csound_orcparse.c"
    break;

  case 165: /* binary_expr: expr '-' optnewline expr  */
#line 900 "Engine/csound_orc.y"
                                      { (yyval.tree) = make_node(csound ,LINE,LOCN, '-', (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3574 "csound_orcparse.c"
    break;

  case 166: /* binary_expr: expr '-' error  */
#line 901 "Engine/csound_orc.y"
                           { (yyval.tree) = NULL; }
#line 3580 "csound_orcparse.c"
    break;

  case 167: /* binary_expr: expr S_LE optnewline expr  */
#line 902 "Engine/csound_orc.y"
                                           { (yyval.tree) = make_node(csound, LINE,LOCN, S_LE, (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3586 "csound_orcparse.c"
    break;

  case 168: /* binary_expr: expr S_LE error  */
#line 903 "Engine/csound_orc.y"
                            { (yyval.tree) = NULL; }
#line 3592 "csound_orcparse.c"
    break;

  case 169: /* binary_expr: expr S_GE optnewline expr  */
#line 904 "Engine/csound_orc.y"
                                           { (yyval.tree) = make_node(csound, LINE,LOCN, S_GE, (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3598 "csound_orcparse.c"
    break;

  case 170: /* binary_expr: expr S_GE error  */
#line 905 "Engine/csound_orc.y"
                                { (yyval.tree) = NULL; }
#line 3604 "csound_orcparse.c"
    break;

  case 171: /* binary_expr: expr S_NEQ optnewline expr  */
#line 906 "Engine/csound_orc.y"
                                           { (yyval.tree) = make_node(csound, LINE,LOCN, S_NEQ, (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3610 "csound_orcparse.c"
    break;

  case 172: /* binary_expr: expr S_NEQ error  */
#line 907 "Engine/csound_orc.y"
                                { (yyval.tree) = NULL; }
#line 3616 "csound_orcparse.c"
    break;

  case 173: /* binary_expr: expr '=' optnewline expr  */
#line 909 "Engine/csound_orc.y"
                                      { (yyval.tree) = make_node(csound, LINE,LOCN, S_EQ, (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3622 "csound_orcparse.c"
    break;

  case 174: /* binary_expr: expr '=' error  */
#line 910 "Engine/csound_orc.y"
                           { (yyval.tree) = NULL; }
#line 3628 "csound_orcparse.c"
    break;

  case 175: /* binary_expr: expr S_EQ optnewline expr  */
#line 911 "Engine/csound_orc.y"
                                           { (yyval.tree) = make_node(csound, LINE,LOCN, S_EQ, (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3634 "csound_orcparse.c"
    break;

  case 176: /* binary_expr: expr S_EQ error  */
#line 912 "Engine/csound_orc.y"
                            { (yyval.tree) = NULL; }
#line 3640 "csound_orcparse.c"
    break;

  case 177: /* binary_expr: expr S_GT optnewline expr  */
#line 913 "Engine/csound_orc.y"
                                           { (yyval.tree) = make_node(csound, LINE,LOCN, S_GT, (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3646 "csound_orcparse.c"
    break;

  case 178: /* binary_expr: expr S_GT error  */
#line 914 "Engine/csound_orc.y"
                            { (yyval.tree) = NULL; }
#line 3652 "csound_orcparse.c"
    break;

  case 179: /* binary_expr: expr S_LT optnewline expr  */
#line 915 "Engine/csound_orc.y"
                                           { (yyval.tree) = make_node(csound, LINE,LOCN, S_LT, (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3658 "csound_orcparse.c"
    break;

  case 180: /* binary_expr: expr S_LT error  */
#line 916 "Engine/csound_orc.y"
                            { (yyval.tree) = NULL; }
#line 3664 "csound_orcparse.c"
    break;

  case 181: /* binary_expr: expr S_AND optnewline expr  */
#line 917 "Engine/csound_orc.y"
                                         { (yyval.tree) = make_node(csound, LINE,LOCN, S_AND, (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3670 "csound_orcparse.c"
    break;

  case 182: /* binary_expr: expr S_AND error  */
#line 918 "Engine/csound_orc.y"
                             { (yyval.tree) = NULL; }
#line 3676 "csound_orcparse.c"
    break;

  case 183: /* binary_expr: expr S_OR optnewline expr  */
#line 919 "Engine/csound_orc.y"
                                         { (yyval.tree) = make_node(csound, LINE,LOCN, S_OR, (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3682 "csound_orcparse.c"
    break;

  case 184: /* binary_expr: expr S_OR error  */
#line 920 "Engine/csound_orc.y"
                            { (yyval.tree) = NULL; }
#line 3688 "csound_orcparse.c"
    break;

  case 185: /* binary_expr: expr '*' optnewline expr  */
#line 921 "Engine/csound_orc.y"
                                        { (yyval.tree) = make_node(csound, LINE,LOCN, '*', (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3694 "csound_orcparse.c"
    break;

  case 186: /* binary_expr: expr '*' error  */
#line 922 "Engine/csound_orc.y"
                           { (yyval.tree) = NULL; }
#line 3700 "csound_orcparse.c"
    break;

  case 187: /* binary_expr: expr '/' optnewline expr  */
#line 923 "Engine/csound_orc.y"
                                        { (yyval.tree) = make_node(csound, LINE,LOCN, '/', (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3706 "csound_orcparse.c"
    break;

  case 188: /* binary_expr: expr '/' error  */
#line 924 "Engine/csound_orc.y"
                           { (yyval.tree) = NULL; }
#line 3712 "csound_orcparse.c"
    break;

  case 189: /* binary_expr: expr '^' optnewline expr  */
#line 925 "Engine/csound_orc.y"
                                        { (yyval.tree) = make_node(csound, LINE,LOCN, '^', (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3718 "csound_orcparse.c"
    break;

  case 190: /* binary_expr: expr '^' error  */
#line 926 "Engine/csound_orc.y"
                           { (yyval.tree) = NULL; }
#line 3724 "csound_orcparse.c"
    break;

  case 191: /* binary_expr: expr '%' optnewline expr  */
#line 927 "Engine/csound_orc.y"
                                        { (yyval.tree) = make_node(csound, LINE,LOCN, '%', (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3730 "csound_orcparse.c"
    break;

  case 192: /* binary_expr: expr '%' error  */
#line 928 "Engine/csound_orc.y"
                           { (yyval.tree) = NULL; }
#line 3736 "csound_orcparse.c"
    break;

  case 193: /* binary_expr: expr '|' optnewline expr  */
#line 929 "Engine/csound_orc.y"
                                            { (yyval.tree) = make_node(csound, LINE,LOCN, '|', (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3742 "csound_orcparse.c"
    break;

  case 194: /* binary_expr: expr '|' error  */
#line 930 "Engine/csound_orc.y"
                           { (yyval.tree) = NULL; }
#line 3748 "csound_orcparse.c"
    break;

  case 195: /* binary_expr: expr '&' optnewline expr  */
#line 931 "Engine/csound_orc.y"
                                            { (yyval.tree) = make_node(csound, LINE,LOCN, '&', (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3754 "csound_orcparse.c"
    break;

  case 196: /* binary_expr: expr '&' error  */
#line 932 "Engine/csound_orc.y"
                           { (yyval.tree) = NULL; }
#line 3760 "csound_orcparse.c"
    break;

  case 197: /* binary_expr: expr '#' optnewline expr  */
#line 933 "Engine/csound_orc.y"
                                            { (yyval.tree) = make_node(csound, LINE,LOCN, '#', (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3766 "csound_orcparse.c"
    break;

  case 198: /* binary_expr: expr '#' error  */
#line 934 "Engine/csound_orc.y"
                           { (yyval.tree) = NULL; }
#line 3772 "csound_orcparse.c"
    break;

  case 199: /* binary_expr: expr S_BITSHIFT_LEFT optnewline expr  */
#line 936 "Engine/csound_orc.y"
                 { (yyval.tree) = make_node(csound, LINE,LOCN, S_BITSHIFT_LEFT, (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3778 "csound_orcparse.c"
    break;

  case 200: /* binary_expr: expr S_BITSHIFT_LEFT error  */
#line 937 "Engine/csound_orc.y"
                                       { (yyval.tree) = NULL; }
#line 3784 "csound_orcparse.c"
    break;

  case 201: /* binary_expr: expr S_BITSHIFT_RIGHT optnewline expr  */
#line 939 "Engine/csound_orc.y"
                 { (yyval.tree) = make_node(csound, LINE,LOCN, S_BITSHIFT_RIGHT, (yyvsp[-3].tree), (yyvsp[0].tree)); }
#line 3790 "csound_orcparse.c"
    break;

  case 202: /* binary_expr: expr S_BITSHIFT_RIGHT error  */
#line 940 "Engine/csound_orc.y"
                                        { (yyval.tree) = NULL; }
#line 3796 "csound_orcparse.c"
    break;

  case 205: /* multi_out_arg_list: out_arg_list ',' out_arg  */
#line 949 "Engine/csound_orc.y"
                   { (yyval.tree) = parser_append(csound, (yyvsp[-2].tree), (yyvsp[0].tree)); }
#line 3802 "csound_orcparse.c"
    break;

  case 210: /* out_arg_list_array: out_arg_list_array ',' array_expr  */
#line 959 "Engine/csound_orc.y"
              { (yyval.tree) = parser_append(csound, (yyvsp[-2].tree), (yyvsp[0].tree)); }
#line 3808 "csound_orcparse.c"
    break;

  case 212: /* array_identifier: array_identifier '[' ']'  */
#line 963 "Engine/csound_orc.y"
                                           {
            parser_append(csound, (yyvsp[-2].tree)->right,
                           make_leaf(csound, LINE, LOCN, '[', make_token(csound, "[", NULL)));
            (yyval.tree) = (yyvsp[-2].tree);
          }
#line 3818 "csound_orcparse.c"
    break;

  case 213: /* array_identifier: identifier '[' ']'  */
#line 968 "Engine/csound_orc.y"
                               {
            (yyval.tree) = (yyvsp[-2].tree);
            (yyvsp[-2].tree)->type = T_ARRAY_IDENT;
            (yyval.tree)->right = make_leaf(csound, LINE, LOCN, '[', make_token(csound, "[", NULL));
          }
#line 3828 "csound_orcparse.c"
    break;

  case 214: /* array_identifier: typed_identifier '[' ']'  */
#line 973 "Engine/csound_orc.y"
                                     {
            (yyval.tree) = (yyvsp[-2].tree);
            // Check if this is a type annotation (e.g., "var:Type[]") vs array access
            // If the typed_identifier already has a type annotation ending with "[]",
            // keep it as T_TYPED_IDENT rather than converting to T_ARRAY_IDENT
            if ((yyvsp[-2].tree)->value && (yyvsp[-2].tree)->value->optype) {
              size_t len = strlen((yyvsp[-2].tree)->value->optype);
              if (len >= 2 && (yyvsp[-2].tree)->value->optype[len-2] == '[' && (yyvsp[-2].tree)->value->optype[len-1] == ']') {
                // This is a type annotation like "Person[]", keep as T_TYPED_IDENT
                // Don't attach the '[' token or change the type
              } else {
                // This is array access syntax, convert to T_ARRAY_IDENT
                (yyvsp[-2].tree)->type = T_ARRAY_IDENT;
                (yyval.tree)->right = make_leaf(csound, LINE, LOCN, '[', make_token(csound, "[", NULL));
              }
            } else {
              // No type annotation, treat as array access
              (yyvsp[-2].tree)->type = T_ARRAY_IDENT;
              (yyval.tree)->right = make_leaf(csound, LINE, LOCN, '[', make_token(csound, "[", NULL));
            }
          }
#line 3854 "csound_orcparse.c"
    break;

  case 215: /* assignment: '='  */
#line 998 "Engine/csound_orc.y"
                { (yyval.tree) = make_leaf(csound,LINE,LOCN, T_ASSIGNMENT, make_token(csound, "=", NULL)); }
#line 3860 "csound_orcparse.c"
    break;

  case 216: /* assignment: S_ADDIN  */
#line 1000 "Engine/csound_orc.y"
                { (yyval.tree) = make_leaf(csound,LINE,LOCN, S_ADDIN, make_token(csound, "##addin", NULL)); }
#line 3866 "csound_orcparse.c"
    break;

  case 217: /* assignment: S_SUBIN  */
#line 1002 "Engine/csound_orc.y"
                { (yyval.tree) = make_leaf(csound,LINE,LOCN, S_SUBIN, make_token(csound, "##subin", NULL)); }
#line 3872 "csound_orcparse.c"
    break;

  case 218: /* assignment: S_DIVIN  */
#line 1004 "Engine/csound_orc.y"
                { (yyval.tree) = make_leaf(csound,LINE,LOCN, S_DIVIN, make_token(csound, "##divin", NULL)); }
#line 3878 "csound_orcparse.c"
    break;

  case 219: /* assignment: S_MULIN  */
#line 1006 "Engine/csound_orc.y"
                { (yyval.tree) = make_leaf(csound,LINE,LOCN, S_MULIN, make_token(csound, "##mulin", NULL)); }
#line 3884 "csound_orcparse.c"
    break;

  case 220: /* assignment_array: '='  */
#line 1011 "Engine/csound_orc.y"
                { (yyval.tree) = make_leaf(csound,LINE,LOCN, T_ASSIGNMENT, make_token(csound, "=", NULL)); }
#line 3890 "csound_orcparse.c"
    break;

  case 221: /* assignment_array: S_ADDIN  */
#line 1013 "Engine/csound_orc.y"
                { (yyval.tree) = make_leaf(csound,LINE,LOCN, T_ASSIGNMENT, make_token(csound, "=", NULL));
                  (yyval.tree)->right = make_leaf(csound, LINE, LOCN, '+', make_token(csound, "+", NULL));
                }
#line 3898 "csound_orcparse.c"
    break;

  case 222: /* assignment_array: S_SUBIN  */
#line 1017 "Engine/csound_orc.y"
                { (yyval.tree) = make_leaf(csound,LINE,LOCN, T_ASSIGNMENT, make_token(csound, "=", NULL));
                  (yyval.tree)->right = make_leaf(csound, LINE, LOCN, '-', make_token(csound, "-", NULL));
                }
#line 3906 "csound_orcparse.c"
    break;

  case 223: /* assignment_array: S_DIVIN  */
#line 1021 "Engine/csound_orc.y"
                { (yyval.tree) = make_leaf(csound,LINE,LOCN, T_ASSIGNMENT, make_token(csound, "=", NULL));
                  (yyval.tree)->right = make_leaf(csound, LINE, LOCN, '/', make_token(csound, "/", NULL));
                }
#line 3914 "csound_orcparse.c"
    break;

  case 224: /* assignment_array: S_MULIN  */
#line 1025 "Engine/csound_orc.y"
                { (yyval.tree) = make_leaf(csound,LINE,LOCN, T_ASSIGNMENT, make_token(csound, "=", NULL));
                  (yyval.tree)->right = make_leaf(csound, LINE, LOCN, '*', make_token(csound, "*", NULL));
                }
#line 3922 "csound_orcparse.c"
    break;

  case 225: /* in: IN_TOKEN  */
#line 1031 "Engine/csound_orc.y"
            { (yyval.tree) = make_leaf(csound,LINE,LOCN, IN_TOKEN, (yyvsp[0].token)); }
#line 3928 "csound_orcparse.c"
    break;

  case 226: /* then: THEN_TOKEN  */
#line 1034 "Engine/csound_orc.y"
            { (yyval.tree) = make_leaf(csound,LINE,LOCN, THEN_TOKEN, (yyvsp[0].token)); }
#line 3934 "csound_orcparse.c"
    break;

  case 227: /* then: KTHEN_TOKEN  */
#line 1036 "Engine/csound_orc.y"
            { (yyval.tree) = make_leaf(csound,LINE,LOCN, KTHEN_TOKEN, (yyvsp[0].token)); }
#line 3940 "csound_orcparse.c"
    break;

  case 228: /* then: ITHEN_TOKEN  */
#line 1038 "Engine/csound_orc.y"
            { (yyval.tree) = make_leaf(csound,LINE,LOCN, ITHEN_TOKEN, (yyvsp[0].token)); }
#line 3946 "csound_orcparse.c"
    break;

  case 229: /* goto: GOTO_TOKEN  */
#line 1042 "Engine/csound_orc.y"
            { (yyval.tree) = make_leaf(csound,LINE,LOCN, GOTO_TOKEN, (yyvsp[0].token)); }
#line 3952 "csound_orcparse.c"
    break;

  case 230: /* goto: KGOTO_TOKEN  */
#line 1044 "Engine/csound_orc.y"
            { (yyval.tree) = make_leaf(csound,LINE,LOCN, KGOTO_TOKEN, (yyvsp[0].token)); }
#line 3958 "csound_orcparse.c"
    break;

  case 231: /* goto: IGOTO_TOKEN  */
#line 1046 "Engine/csound_orc.y"
            { (yyval.tree) = make_leaf(csound,LINE,LOCN, IGOTO_TOKEN, (yyvsp[0].token)); }
#line 3964 "csound_orcparse.c"
    break;

  case 234: /* string: STRING_TOKEN  */
#line 1054 "Engine/csound_orc.y"
        { (yyval.tree) = make_leaf(csound, LINE,LOCN, STRING_TOKEN, (yyvsp[0].token)); }
#line 3970 "csound_orcparse.c"
    break;

  case 235: /* false_const: FALSE_TOKEN  */
#line 1058 "Engine/csound_orc.y"
       { (yyval.tree) = make_leaf(csound, LINE,LOCN, FALSE_TOKEN,
                        make_token(csound,"false", NULL)); }
#line 3977 "csound_orcparse.c"
    break;

  case 236: /* false_const: FALSEK_TOKEN  */
#line 1061 "Engine/csound_orc.y"
       { (yyval.tree) = make_leaf(csound, LINE,LOCN, FALSEK_TOKEN,
                        make_token(csound,"falsek", NULL)); }
#line 3984 "csound_orcparse.c"
    break;

  case 237: /* true_const: TRUE_TOKEN  */
#line 1067 "Engine/csound_orc.y"
           { (yyval.tree) = make_leaf(csound, LINE,LOCN, TRUE_TOKEN,
                            make_token(csound,"true", NULL)); }
#line 3991 "csound_orcparse.c"
    break;

  case 238: /* true_const: TRUEK_TOKEN  */
#line 1070 "Engine/csound_orc.y"
       { (yyval.tree) = make_leaf(csound, LINE,LOCN, TRUEK_TOKEN,
                        make_token(csound,"truek", NULL)); }
#line 3998 "csound_orcparse.c"
    break;

  case 239: /* number: NUMBER_TOKEN  */
#line 1076 "Engine/csound_orc.y"
       { (yyval.tree) = make_leaf(csound, LINE,LOCN, NUMBER_TOKEN, (yyvsp[0].token)); }
#line 4004 "csound_orcparse.c"
    break;

  case 240: /* integer: INTEGER_TOKEN  */
#line 1080 "Engine/csound_orc.y"
        { (yyval.tree) = make_leaf(csound, LINE, LOCN, INTEGER_TOKEN, (yyvsp[0].token)); }
#line 4010 "csound_orcparse.c"
    break;

  case 241: /* plus_identifier: '+' T_IDENT  */
#line 1088 "Engine/csound_orc.y"
        {
	  (yyval.tree) = make_leaf(csound, LINE, LOCN, T_PLUS_IDENT, (yyvsp[0].token));
	}
#line 4018 "csound_orcparse.c"
    break;

  case 242: /* typed_identifier: T_TYPED_IDENT  */
#line 1094 "Engine/csound_orc.y"
        { (yyval.tree) = make_leaf(csound, LINE, LOCN, T_TYPED_IDENT, (yyvsp[0].token)); }
#line 4024 "csound_orcparse.c"
    break;

  case 243: /* typed_identifierb: T_TYPED_IDENTB  */
#line 1098 "Engine/csound_orc.y"
        { (yyval.tree) = make_leaf(csound, LINE, LOCN, T_TYPED_IDENT, (yyvsp[0].token)); }
#line 4030 "csound_orcparse.c"
    break;

  case 244: /* identifier: T_IDENT  */
#line 1102 "Engine/csound_orc.y"
        { (yyval.tree) = make_leaf(csound, LINE, LOCN, T_IDENT, (yyvsp[0].token)); }
#line 4036 "csound_orcparse.c"
    break;

  case 245: /* identifierb: T_IDENTB  */
#line 1106 "Engine/csound_orc.y"
        { (yyval.tree) = make_leaf(csound, LINE, LOCN, T_IDENT, (yyvsp[0].token)); }
#line 4042 "csound_orcparse.c"
    break;


#line 4046 "csound_orcparse.c"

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
          = {yyssp, yytoken};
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
        yyerror (parm, scanner, csound, astTree, yymsgp);
        if (yysyntax_error_status == YYENOMEM)
          YYNOMEM;
      }
    }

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
                      yytoken, &yylval, parm, scanner, csound, astTree);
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


      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp, parm, scanner, csound, astTree);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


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
  yyerror (parm, scanner, csound, astTree, YY_("memory exhausted"));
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
                  yytoken, &yylval, parm, scanner, csound, astTree);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp, parm, scanner, csound, astTree);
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

#line 1109 "Engine/csound_orc.y"

