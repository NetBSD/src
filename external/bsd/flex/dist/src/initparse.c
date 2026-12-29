/* original parser id follows */
/* yysccsid[] = "@(#)yaccpar	1.9 (Berkeley) 02/21/93" */
/* (use YYMAJOR/YYMINOR for ifdefs dependent on parser version) */

#define YYBYACC 1
#define YYMAJOR 2
#define YYMINOR 0
#define YYPATCH 20260126

#define YYEMPTY        (-1)
#define yyclearin      (yychar = YYEMPTY)
#define yyerrok        (yyerrflag = 0)
#define YYRECOVERING() (yyerrflag != 0)
#define YYENOMEM       (-2)
#define YYEOF          0
#undef YYBTYACC
#define YYBTYACC 0
#define YYDEBUGSTR YYPREFIX "debug"
#define YYPREFIX "yy"

#define YYPURE 0

#line 38 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
/*  Copyright (c) 1990 The Regents of the University of California. */
/*  All rights reserved. */

/*  This code is derived from software contributed to Berkeley by */
/*  Vern Paxson. */

/*  The United States Government has rights in this work pursuant */
/*  to contract no. DE-AC03-76SF00098 between the United States */
/*  Department of Energy and the University of California. */

/*  This file is part of flex. */

/*  Redistribution and use in source and binary forms, with or without */
/*  modification, are permitted provided that the following conditions */
/*  are met: */

/*  1. Redistributions of source code must retain the above copyright */
/*     notice, this list of conditions and the following disclaimer. */
/*  2. Redistributions in binary form must reproduce the above copyright */
/*     notice, this list of conditions and the following disclaimer in the */
/*     documentation and/or other materials provided with the distribution. */

/*  Neither the name of the University nor the names of its contributors */
/*  may be used to endorse or promote products derived from this software */
/*  without specific prior written permission. */

/*  THIS SOFTWARE IS PROVIDED ``AS IS'' AND WITHOUT ANY EXPRESS OR */
/*  IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED */
/*  WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR */
/*  PURPOSE. */
#include "flexdef.h"
__RCSID("$NetBSD: initparse.c,v 1.5 2026/12/29 21:33:43 christos Exp $");

#include "tables.h"

int pat, scnum, eps, headcnt, trailcnt, lastchar, i, rulelen;
static int currccl;
bool trlcontxt;
static bool sc_is_exclusive, cclsorted, varlength, variable_trail_rule;

int *scon_stk;
int scon_stk_ptr;

static int madeany = false;  /* whether we've made the '.' character class */
static int ccldot, cclany;
int previous_continued_action;	/* whether the previous rule's action was '|' */
static bool eof_rule_pending;	/* an <<EOF>> rule still needs its directive and quote */

static void option_needs_value(const char *name, int line);
static void check_option_range(const char *name, int max, int line);

#define format_warn3(fmt, a1, a2) \
	do{ \
        char fw3_msg[MAXLINE];\
        snprintf( fw3_msg, MAXLINE,(fmt), (a1), (a2) );\
        lwarn( fw3_msg );\
	}while(0)

/* Expand a POSIX character class expression. */
#define CCL_EXPR(func) \
	do{ \
	int c; \
	for ( c = 0; c < ctrl.csize; ++c ) \
		if ( isascii(c) && func(c) ) \
			ccladd( currccl, c ); \
	}while(0)

/* negated class */
#define CCL_NEG_EXPR(func) \
	do{ \
	int c; \
	for ( c = 0; c < ctrl.csize; ++c ) \
		if ( !func(c) ) \
			ccladd( currccl, c ); \
	}while(0)

/* While POSIX defines isblank(), it's not ANSI C. */
#define IS_BLANK(c) ((c) == ' ' || (c) == '\t')

/* On some over-ambitious machines, such as DEC Alpha's, the default
 * token type is "long" instead of "int"; this leads to problems with
 * declaring yylval in flexdef.h.  But so far, all the yacc's I've seen
 * wrap their definitions of YYSTYPE with "#ifndef YYSTYPE"'s, so the
 * following should ensure that the default token type is "int".
 */
#define YYSTYPE int

#line 112 "parse.c"

#if ! defined(YYSTYPE) && ! defined(YYSTYPE_IS_DECLARED)
/* Default: YYSTYPE is the semantic value type. */
typedef int YYSTYPE;
# define YYSTYPE_IS_DECLARED 1
#endif

/* compatibility with bison */
#ifdef YYPARSE_PARAM
/* compatibility with FreeBSD */
# ifdef YYPARSE_PARAM_TYPE
#  define YYPARSE_DECL() yyparse(YYPARSE_PARAM_TYPE YYPARSE_PARAM)
# else
#  define YYPARSE_DECL() yyparse(void *YYPARSE_PARAM)
# endif
#else
# define YYPARSE_DECL() yyparse(void)
#endif

/* Parameters sent to lex. */
#ifdef YYLEX_PARAM
# define YYLEX_DECL() yylex(void *YYLEX_PARAM)
# define YYLEX yylex(YYLEX_PARAM)
#else
# define YYLEX_DECL() yylex(void)
# define YYLEX yylex()
#endif

#if !(defined(yylex) || defined(YYSTATE))
int YYLEX_DECL();
#endif

/* Parameters sent to yyerror. */
#ifndef YYERROR_DECL
#define YYERROR_DECL() yyerror(const char *s)
#endif
#ifndef YYERROR_CALL
#define YYERROR_CALL(msg) yyerror(msg)
#endif

extern int YYPARSE_DECL();

#define CHAR 257
#define NUMBER 258
#define SECTEND 259
#define SCDECL 260
#define XSCDECL 261
#define NAME 262
#define PREVCCL 263
#define EOF_OP 264
#define TOK_OPTION 265
#define TOK_OUTFILE 266
#define TOK_PREFIX 267
#define TOK_YYCLASS 268
#define TOK_HEADER_FILE 269
#define TOK_EXTRA_TYPE 270
#define TOK_TABLES_FILE 271
#define TOK_YYLMAX 272
#define TOK_NUMERIC 273
#define TOK_YYDECL 274
#define TOK_PREACTION 275
#define TOK_POSTACTION 276
#define TOK_USERINIT 277
#define TOK_EMIT 278
#define TOK_BUFSIZE 279
#define TOK_YYTERMINATE 280
#define CCE_ALNUM 281
#define CCE_ALPHA 282
#define CCE_BLANK 283
#define CCE_CNTRL 284
#define CCE_DIGIT 285
#define CCE_GRAPH 286
#define CCE_LOWER 287
#define CCE_PRINT 288
#define CCE_PUNCT 289
#define CCE_SPACE 290
#define CCE_UPPER 291
#define CCE_XDIGIT 292
#define CCE_NEG_ALNUM 293
#define CCE_NEG_ALPHA 294
#define CCE_NEG_BLANK 295
#define CCE_NEG_CNTRL 296
#define CCE_NEG_DIGIT 297
#define CCE_NEG_GRAPH 298
#define CCE_NEG_LOWER 299
#define CCE_NEG_PRINT 300
#define CCE_NEG_PUNCT 301
#define CCE_NEG_SPACE 302
#define CCE_NEG_UPPER 303
#define CCE_NEG_XDIGIT 304
#define CCL_OP_DIFF 305
#define CCL_OP_UNION 306
#define BEGIN_REPEAT_POSIX 307
#define END_REPEAT_POSIX 308
#define BEGIN_REPEAT_FLEX 309
#define END_REPEAT_FLEX 310
#define YYERRCODE 256
typedef int YYINT;
static const YYINT yylhs[] = {                           -1,
    0,    1,    2,    2,    2,    2,    3,    6,    6,    7,
    7,    7,    8,    9,    9,   10,   10,   10,   10,   10,
   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,
   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,
   10,   10,   10,   10,   10,   10,   10,   10,   10,   10,
   10,   10,   10,   10,   10,   10,   10,    4,    4,    4,
    5,   12,   12,   12,   12,   14,   11,   11,   11,   15,
   15,   15,   16,   13,   13,   13,   13,   18,   18,   17,
   19,   19,   19,   19,   19,   20,   20,   20,   20,   20,
   20,   20,   20,   20,   20,   20,   20,   21,   21,   21,
   23,   23,   24,   24,   24,   24,   25,   25,   25,   25,
   25,   25,   25,   25,   25,   25,   25,   25,   25,   25,
   25,   25,   25,   25,   25,   25,   25,   25,   25,   25,
   22,   22,
};
static const YYINT yylen[] = {                            2,
    5,    0,    3,    2,    0,    1,    1,    1,    1,    2,
    1,    1,    2,    2,    0,    3,    3,    3,    3,    3,
    3,    3,    3,    3,    3,    3,    3,    3,    3,    1,
    1,    1,    1,    1,    1,    1,    1,    1,    1,    1,
    1,    1,    1,    2,    2,    2,    2,    2,    2,    2,
    2,    2,    2,    2,    2,    2,    2,    5,    5,    0,
    0,    2,    1,    1,    1,    0,    4,    3,    0,    3,
    1,    1,    1,    2,    3,    2,    1,    3,    1,    2,
    2,    1,    6,    5,    4,    2,    2,    2,    6,    5,
    4,    1,    1,    1,    3,    3,    1,    3,    3,    1,
    3,    4,    4,    2,    2,    0,    1,    1,    1,    1,
    1,    1,    1,    1,    1,    1,    1,    1,    1,    1,
    1,    1,    1,    1,    1,    1,    1,    1,    1,    1,
    2,    0,
};
static const YYINT yydefred[] = {                         2,
    0,    0,    6,    0,    7,    8,    9,   15,   60,    0,
    4,    0,    0,   12,   11,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
   14,    0,    1,    0,   10,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,   60,    0,   16,   18,   19,   20,   17,   29,   21,
   22,   23,   24,   27,   26,   25,   28,   68,   72,   73,
    0,   71,    0,   65,   97,   94,   64,    0,   92,  132,
    0,    0,    0,   63,    0,    0,    0,    0,    0,  100,
   67,    0,   59,   62,    0,    0,  106,    0,   58,    0,
   76,    0,   80,    0,    0,    0,   86,   87,   88,    0,
    0,   70,  131,   95,   96,    0,    0,  107,  108,  109,
  110,  111,  112,  113,  114,  115,  116,  118,  117,  119,
  120,  121,  122,  123,  124,  129,  125,  126,  127,  130,
  128,  101,  105,   75,    0,    0,    0,   98,   99,  102,
    0,   85,    0,   91,    0,  103,    0,   84,    0,   90,
   83,   89,
};
#if defined(YYDESTRUCT_CALL) || defined(YYSTYPE_TOSTRING)
static const YYINT yystos[] = {                           0,
  312,  313,  256,  314,  259,  260,  261,  265,  315,  318,
  320,  321,  316,  256,  262,  319,  266,  267,  268,  269,
  270,  271,  272,  274,  275,  276,  277,  278,  279,  280,
  322,   60,  317,  323,  262,   61,   61,   61,   61,   61,
   61,   61,   61,   61,   61,   61,   61,   61,   61,   42,
  326,  123,  317,  262,  262,  262,  262,  262,  262,  273,
  262,  262,  262,  262,  262,  273,  262,   62,  256,  262,
  327,  328,  316,  256,  257,  263,  264,   94,   46,   34,
   40,   91,  324,  325,  329,  330,  331,  332,  333,  335,
   62,   44,  125,  325,  334,  330,   94,  336,   10,  330,
   36,  124,   47,  307,  332,  309,   42,   43,   63,  305,
  306,  328,  257,   34,   41,  336,  257,  281,  282,  283,
  284,  285,  286,  287,  288,  289,  290,  291,  292,  293,
  294,  295,  296,  297,  298,  299,  300,  301,  302,  303,
  304,   93,  337,   36,  331,  258,  258,  335,  335,   93,
   45,  308,   44,  310,   44,  257,  258,  308,  258,  310,
  308,  310,
};
#endif /* YYDESTRUCT_CALL || YYSTYPE_TOSTRING */
static const YYINT yydgoto[] = {                          1,
    2,    4,    9,   13,   33,   10,   16,   11,   12,   31,
   34,   83,   84,   51,   71,   72,   85,   86,   87,   88,
   89,   95,   90,   98,  143,
};
static const YYINT yysindex[] = {                         0,
    0, -243,    0, -154,    0,    0,    0,    0,    0, -214,
    0, -116,  -11,    0,    0, -200,   15,   24,   27,   35,
   42,   47,   49,   52,   62,   63,   65,   66,   74,   76,
    0,   57,    0,  -29,    0, -123, -122, -121, -119, -117,
 -115, -127, -114, -113,  -97,  -96,  -95, -105,  -93,  109,
 -183,    0,  -28,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
   13,    0,  -35,    0,    0,    0,    0,   38,    0,    0,
   38,   79,  164,    0,   38,  -20,  -31,  -41, -259,    0,
    0,  -87,    0,    0,  -27,  -22,    0,  -85,    0,  -26,
    0,   38,    0,  -82,  -41,  -81,    0,    0,    0,   87,
   87,    0,    0,    0,    0,   45,  134,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,  -31,  -39,  -40,    0,    0,    0,
  -77,    0, -238,    0, -219,    0, -126,    0, -125,    0,
    0,    0,
};
static const YYINT yyrindex[] = {                         0,
    0, -143,    0,    0,    0,    0,    0,    0,    0,    0,
    0, -140,   21,    0,    0, -129,   92,  139,  190,  212,
  234,  256,  278,  300,  322,  344,  366,  388,  410,  432,
    0, -179,    0,   -5,    0,  454,  476,  498,  520,  542,
  564,  586,  608,  630,  652,  674,  696,  718,  740,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,  -23,    0,    0,    0,    0,    0,    0,    0,
    0,   93,    0,    0,    0,  171,   33,    4,  -10,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,  173,
    0,    0,    0,    0,   18,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,  144,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,   46,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,
};
#if YYBTYACC
static const YYINT yycindex[] = {                         0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,
};
#endif
static const YYINT yygindex[] = {                         0,
    0,    0,    0,  132,  153,    0,    0,    0,    0,    0,
    0,    0,  110,    0,    0,   97,    0,   16,   88,  -53,
    0,    0,   23,   94,    0,
};
#define YYTABLESIZE 1020
static const YYINT yytable[] = {                         93,
  107,  108,   80,  155,  153,   80,  114,  142,   81,  144,
   69,   81,    3,   82,   79,  101,   69,   79,  115,  157,
   61,  109,   69,   93,   32,   93,  103,   81,   61,   93,
   93,   93,   93,  105,   61,   93,   93,   82,  159,   82,
   61,   14,   79,   82,   82,  110,  111,   15,   32,   82,
   82,   81,   93,   81,   69,   78,   92,   81,   81,   82,
   69,   35,   82,   81,   81,   78,   69,   69,   79,  158,
   69,   80,   69,   79,   91,   36,   66,   81,   70,   79,
   93,   78,   66,   79,   37,   61,   78,   38,   61,   93,
  160,  105,   78,   52,   82,   39,   96,  102,   50,   69,
  100,  102,   40,  102,    5,    6,    7,   41,   81,   42,
    8,   69,   43,   93,   69,    5,    5,    5,   13,   13,
   13,    5,   44,   45,   13,   46,   47,   82,   82,    3,
    3,    3,  148,  149,   48,    3,   49,  150,   54,   55,
   56,   81,   57,   69,   58,   60,   59,   61,   62,   17,
   18,   19,   20,   21,   22,   23,   79,   24,   25,   26,
   27,   28,   29,   30,   63,   64,   65,   66,   67,   78,
   68,  117,   97,   99,   70,  146,  147,   82,  151,  156,
   77,  161,   74,   73,  162,  106,   53,   94,  112,  145,
  116,    0,    0,    0,    0,  118,  119,  120,  121,  122,
  123,  124,  125,  126,  127,  128,  129,  130,  131,  132,
  133,  134,  135,  136,  137,  138,  139,  140,  141,    0,
    0,    0,    0,    0,    0,   75,    0,   74,   75,  113,
    0,   76,   69,   69,   76,   77,  104,    0,    0,   69,
   69,    0,    0,    0,    0,    0,   93,    0,    0,    0,
   61,   61,   93,    0,    0,    0,    0,   61,   61,    0,
   82,    0,    0,    0,    0,    0,   82,  106,  152,  154,
    0,    0,    0,    0,   81,  104,   69,   69,    0,    0,
   81,    0,    0,   69,   69,    0,    0,    0,    0,    0,
    0,    0,    0,    0,   75,    0,   93,    0,   93,    0,
   76,  117,    0,    0,    0,    0,    0,    0,    0,    0,
   82,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,   81,  118,  119,  120,  121,  122,
  123,  124,  125,  126,  127,  128,  129,  130,  131,  132,
  133,  134,  135,  136,  137,  138,  139,  140,  141,  106,
   30,   30,   30,    0,    0,    0,   30,   30,   30,   30,
   30,   30,   30,   30,    0,   30,   30,   30,   30,   30,
   30,   30,    0,  106,  106,  106,  106,  106,  106,  106,
  106,  106,  106,  106,  106,  106,  106,  106,  106,  106,
  106,  106,  106,  106,  106,  106,  106,   32,   32,   32,
  104,    0,    0,   32,   32,   32,   32,   32,   32,   32,
   32,    0,   32,   32,   32,   32,   32,   32,   32,    0,
    0,    0,    0,    0,  104,  104,  104,  104,  104,  104,
  104,  104,  104,  104,  104,  104,  104,  104,  104,  104,
  104,  104,  104,  104,  104,  104,  104,  104,   33,   33,
   33,    0,    0,    0,   33,   33,   33,   33,   33,   33,
   33,   33,    0,   33,   33,   33,   33,   33,   33,   33,
   34,   34,   34,    0,    0,    0,   34,   34,   34,   34,
   34,   34,   34,   34,    0,   34,   34,   34,   34,   34,
   34,   34,   31,   31,   31,    0,    0,    0,   31,   31,
   31,   31,   31,   31,   31,   31,    0,   31,   31,   31,
   31,   31,   31,   31,   43,   43,   43,    0,    0,    0,
   43,   43,   43,   43,   43,   43,   43,   43,    0,   43,
   43,   43,   43,   43,   43,   43,   35,   35,   35,    0,
    0,    0,   35,   35,   35,   35,   35,   35,   35,   35,
    0,   35,   35,   35,   35,   35,   35,   35,   36,   36,
   36,    0,    0,    0,   36,   36,   36,   36,   36,   36,
   36,   36,    0,   36,   36,   36,   36,   36,   36,   36,
   37,   37,   37,    0,    0,    0,   37,   37,   37,   37,
   37,   37,   37,   37,    0,   37,   37,   37,   37,   37,
   37,   37,   38,   38,   38,    0,    0,    0,   38,   38,
   38,   38,   38,   38,   38,   38,    0,   38,   38,   38,
   38,   38,   38,   38,   41,   41,   41,    0,    0,    0,
   41,   41,   41,   41,   41,   41,   41,   41,    0,   41,
   41,   41,   41,   41,   41,   41,   40,   40,   40,    0,
    0,    0,   40,   40,   40,   40,   40,   40,   40,   40,
    0,   40,   40,   40,   40,   40,   40,   40,   39,   39,
   39,    0,    0,    0,   39,   39,   39,   39,   39,   39,
   39,   39,    0,   39,   39,   39,   39,   39,   39,   39,
   42,   42,   42,    0,    0,    0,   42,   42,   42,   42,
   42,   42,   42,   42,    0,   42,   42,   42,   42,   42,
   42,   42,   44,   44,   44,    0,    0,    0,   44,   44,
   44,   44,   44,   44,   44,   44,    0,   44,   44,   44,
   44,   44,   44,   44,   46,   46,   46,    0,    0,    0,
   46,   46,   46,   46,   46,   46,   46,   46,    0,   46,
   46,   46,   46,   46,   46,   46,   47,   47,   47,    0,
    0,    0,   47,   47,   47,   47,   47,   47,   47,   47,
    0,   47,   47,   47,   47,   47,   47,   47,   48,   48,
   48,    0,    0,    0,   48,   48,   48,   48,   48,   48,
   48,   48,    0,   48,   48,   48,   48,   48,   48,   48,
   45,   45,   45,    0,    0,    0,   45,   45,   45,   45,
   45,   45,   45,   45,    0,   45,   45,   45,   45,   45,
   45,   45,   57,   57,   57,    0,    0,    0,   57,   57,
   57,   57,   57,   57,   57,   57,    0,   57,   57,   57,
   57,   57,   57,   57,   49,   49,   49,    0,    0,    0,
   49,   49,   49,   49,   49,   49,   49,   49,    0,   49,
   49,   49,   49,   49,   49,   49,   50,   50,   50,    0,
    0,    0,   50,   50,   50,   50,   50,   50,   50,   50,
    0,   50,   50,   50,   50,   50,   50,   50,   51,   51,
   51,    0,    0,    0,   51,   51,   51,   51,   51,   51,
   51,   51,    0,   51,   51,   51,   51,   51,   51,   51,
   52,   52,   52,    0,    0,    0,   52,   52,   52,   52,
   52,   52,   52,   52,    0,   52,   52,   52,   52,   52,
   52,   52,   55,   55,   55,    0,    0,    0,   55,   55,
   55,   55,   55,   55,   55,   55,    0,   55,   55,   55,
   55,   55,   55,   55,   54,   54,   54,    0,    0,    0,
   54,   54,   54,   54,   54,   54,   54,   54,    0,   54,
   54,   54,   54,   54,   54,   54,   53,   53,   53,    0,
    0,    0,   53,   53,   53,   53,   53,   53,   53,   53,
    0,   53,   53,   53,   53,   53,   53,   53,   56,   56,
   56,    0,    0,    0,   56,   56,   56,   56,   56,   56,
   56,   56,    0,   56,   56,   56,   56,   56,   56,   56,
};
static const YYINT yycheck[] = {                         10,
   42,   43,   34,   44,   44,   34,   34,   93,   40,   36,
   34,   40,  256,   10,   46,   36,   40,   46,   41,  258,
    0,   63,   46,   34,   60,   36,   47,   10,   34,   40,
   41,   42,   43,   87,   40,   46,   47,   34,  258,   36,
   46,  256,   10,   40,   41,  305,  306,  262,   60,   46,
   47,   34,   63,   36,   34,   10,   44,   40,   41,   91,
   40,  262,   91,   46,   47,   94,   46,   91,   36,  308,
   94,   34,  256,   41,   62,   61,  256,   40,  262,   47,
   91,   36,  262,   46,   61,   91,   41,   61,   94,  125,
  310,  145,   47,  123,   91,   61,   81,  124,   42,  123,
   85,  124,   61,  124,  259,  260,  261,   61,   91,   61,
  265,   91,   61,  124,   94,  259,  260,  261,  259,  260,
  261,  265,   61,   61,  265,   61,   61,  124,   91,  259,
  260,  261,  110,  111,   61,  265,   61,   93,  262,  262,
  262,  124,  262,  123,  262,  273,  262,  262,  262,  266,
  267,  268,  269,  270,  271,  272,  124,  274,  275,  276,
  277,  278,  279,  280,  262,  262,  262,  273,  262,  124,
   62,  257,   94,   10,  262,  258,  258,   91,   45,  257,
   10,  308,   10,   52,  310,   93,   34,   78,   92,  102,
   97,   -1,   -1,   -1,   -1,  281,  282,  283,  284,  285,
  286,  287,  288,  289,  290,  291,  292,  293,  294,  295,
  296,  297,  298,  299,  300,  301,  302,  303,  304,   -1,
   -1,   -1,   -1,   -1,   -1,  257,   -1,  256,  257,  257,
   -1,  263,  256,  257,  263,  264,   93,   -1,   -1,  263,
  264,   -1,   -1,   -1,   -1,   -1,  257,   -1,   -1,   -1,
  256,  257,  263,   -1,   -1,   -1,   -1,  263,  264,   -1,
  257,   -1,   -1,   -1,   -1,   -1,  263,  309,  308,  310,
   -1,   -1,   -1,   -1,  257,  307,  256,  257,   -1,   -1,
  263,   -1,   -1,  263,  264,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,  257,   -1,  307,   -1,  309,   -1,
  263,  257,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
  307,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,  307,  281,  282,  283,  284,  285,
  286,  287,  288,  289,  290,  291,  292,  293,  294,  295,
  296,  297,  298,  299,  300,  301,  302,  303,  304,  257,
  259,  260,  261,   -1,   -1,   -1,  265,  266,  267,  268,
  269,  270,  271,  272,   -1,  274,  275,  276,  277,  278,
  279,  280,   -1,  281,  282,  283,  284,  285,  286,  287,
  288,  289,  290,  291,  292,  293,  294,  295,  296,  297,
  298,  299,  300,  301,  302,  303,  304,  259,  260,  261,
  257,   -1,   -1,  265,  266,  267,  268,  269,  270,  271,
  272,   -1,  274,  275,  276,  277,  278,  279,  280,   -1,
   -1,   -1,   -1,   -1,  281,  282,  283,  284,  285,  286,
  287,  288,  289,  290,  291,  292,  293,  294,  295,  296,
  297,  298,  299,  300,  301,  302,  303,  304,  259,  260,
  261,   -1,   -1,   -1,  265,  266,  267,  268,  269,  270,
  271,  272,   -1,  274,  275,  276,  277,  278,  279,  280,
  259,  260,  261,   -1,   -1,   -1,  265,  266,  267,  268,
  269,  270,  271,  272,   -1,  274,  275,  276,  277,  278,
  279,  280,  259,  260,  261,   -1,   -1,   -1,  265,  266,
  267,  268,  269,  270,  271,  272,   -1,  274,  275,  276,
  277,  278,  279,  280,  259,  260,  261,   -1,   -1,   -1,
  265,  266,  267,  268,  269,  270,  271,  272,   -1,  274,
  275,  276,  277,  278,  279,  280,  259,  260,  261,   -1,
   -1,   -1,  265,  266,  267,  268,  269,  270,  271,  272,
   -1,  274,  275,  276,  277,  278,  279,  280,  259,  260,
  261,   -1,   -1,   -1,  265,  266,  267,  268,  269,  270,
  271,  272,   -1,  274,  275,  276,  277,  278,  279,  280,
  259,  260,  261,   -1,   -1,   -1,  265,  266,  267,  268,
  269,  270,  271,  272,   -1,  274,  275,  276,  277,  278,
  279,  280,  259,  260,  261,   -1,   -1,   -1,  265,  266,
  267,  268,  269,  270,  271,  272,   -1,  274,  275,  276,
  277,  278,  279,  280,  259,  260,  261,   -1,   -1,   -1,
  265,  266,  267,  268,  269,  270,  271,  272,   -1,  274,
  275,  276,  277,  278,  279,  280,  259,  260,  261,   -1,
   -1,   -1,  265,  266,  267,  268,  269,  270,  271,  272,
   -1,  274,  275,  276,  277,  278,  279,  280,  259,  260,
  261,   -1,   -1,   -1,  265,  266,  267,  268,  269,  270,
  271,  272,   -1,  274,  275,  276,  277,  278,  279,  280,
  259,  260,  261,   -1,   -1,   -1,  265,  266,  267,  268,
  269,  270,  271,  272,   -1,  274,  275,  276,  277,  278,
  279,  280,  259,  260,  261,   -1,   -1,   -1,  265,  266,
  267,  268,  269,  270,  271,  272,   -1,  274,  275,  276,
  277,  278,  279,  280,  259,  260,  261,   -1,   -1,   -1,
  265,  266,  267,  268,  269,  270,  271,  272,   -1,  274,
  275,  276,  277,  278,  279,  280,  259,  260,  261,   -1,
   -1,   -1,  265,  266,  267,  268,  269,  270,  271,  272,
   -1,  274,  275,  276,  277,  278,  279,  280,  259,  260,
  261,   -1,   -1,   -1,  265,  266,  267,  268,  269,  270,
  271,  272,   -1,  274,  275,  276,  277,  278,  279,  280,
  259,  260,  261,   -1,   -1,   -1,  265,  266,  267,  268,
  269,  270,  271,  272,   -1,  274,  275,  276,  277,  278,
  279,  280,  259,  260,  261,   -1,   -1,   -1,  265,  266,
  267,  268,  269,  270,  271,  272,   -1,  274,  275,  276,
  277,  278,  279,  280,  259,  260,  261,   -1,   -1,   -1,
  265,  266,  267,  268,  269,  270,  271,  272,   -1,  274,
  275,  276,  277,  278,  279,  280,  259,  260,  261,   -1,
   -1,   -1,  265,  266,  267,  268,  269,  270,  271,  272,
   -1,  274,  275,  276,  277,  278,  279,  280,  259,  260,
  261,   -1,   -1,   -1,  265,  266,  267,  268,  269,  270,
  271,  272,   -1,  274,  275,  276,  277,  278,  279,  280,
  259,  260,  261,   -1,   -1,   -1,  265,  266,  267,  268,
  269,  270,  271,  272,   -1,  274,  275,  276,  277,  278,
  279,  280,  259,  260,  261,   -1,   -1,   -1,  265,  266,
  267,  268,  269,  270,  271,  272,   -1,  274,  275,  276,
  277,  278,  279,  280,  259,  260,  261,   -1,   -1,   -1,
  265,  266,  267,  268,  269,  270,  271,  272,   -1,  274,
  275,  276,  277,  278,  279,  280,  259,  260,  261,   -1,
   -1,   -1,  265,  266,  267,  268,  269,  270,  271,  272,
   -1,  274,  275,  276,  277,  278,  279,  280,  259,  260,
  261,   -1,   -1,   -1,  265,  266,  267,  268,  269,  270,
  271,  272,   -1,  274,  275,  276,  277,  278,  279,  280,
};
#if YYBTYACC
static const YYINT yyctable[] = {                        -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
};
#endif
#define YYFINAL 1
#ifndef YYDEBUG
#define YYDEBUG 0
#endif
#define YYMAXTOKEN 310
#define YYUNDFTOKEN 338
#define YYTRANSLATE(a) ((a) > YYMAXTOKEN ? YYUNDFTOKEN : (a))
#if YYDEBUG
#ifndef NULL
#define NULL (void*)0
#endif
static const char *const yyname[] = {

"$end",NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,"'\\n'",NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,"'\"'",NULL,"'$'",NULL,NULL,NULL,"'('","')'","'*'","'+'","','",
"'-'","'.'","'/'",NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
"'<'","'='","'>'","'?'",NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
"'['",NULL,"']'","'^'",NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,"'{'","'|'","'}'",NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,"error","CHAR","NUMBER","SECTEND","SCDECL",
"XSCDECL","NAME","PREVCCL","EOF_OP","TOK_OPTION","TOK_OUTFILE","TOK_PREFIX",
"TOK_YYCLASS","TOK_HEADER_FILE","TOK_EXTRA_TYPE","TOK_TABLES_FILE","TOK_YYLMAX",
"TOK_NUMERIC","TOK_YYDECL","TOK_PREACTION","TOK_POSTACTION","TOK_USERINIT",
"TOK_EMIT","TOK_BUFSIZE","TOK_YYTERMINATE","CCE_ALNUM","CCE_ALPHA","CCE_BLANK",
"CCE_CNTRL","CCE_DIGIT","CCE_GRAPH","CCE_LOWER","CCE_PRINT","CCE_PUNCT",
"CCE_SPACE","CCE_UPPER","CCE_XDIGIT","CCE_NEG_ALNUM","CCE_NEG_ALPHA",
"CCE_NEG_BLANK","CCE_NEG_CNTRL","CCE_NEG_DIGIT","CCE_NEG_GRAPH","CCE_NEG_LOWER",
"CCE_NEG_PRINT","CCE_NEG_PUNCT","CCE_NEG_SPACE","CCE_NEG_UPPER",
"CCE_NEG_XDIGIT","CCL_OP_DIFF","CCL_OP_UNION","BEGIN_REPEAT_POSIX",
"END_REPEAT_POSIX","BEGIN_REPEAT_FLEX","END_REPEAT_FLEX","$accept","goal",
"initlex","sect1","sect1end","sect2","initforrule","startconddecl","namelist1",
"options","optionlist","option","scon","flexrule","rule","scon_stk_ptr",
"namelist2","sconname","re2","re","series","singleton","fullccl","string",
"braceccl","ccl","ccl_expr","illegal-symbol",
};
static const char *const yyrule[] = {
"$accept : goal",
"goal : initlex sect1 sect1end sect2 initforrule",
"initlex :",
"sect1 : sect1 startconddecl namelist1",
"sect1 : sect1 options",
"sect1 :",
"sect1 : error",
"sect1end : SECTEND",
"startconddecl : SCDECL",
"startconddecl : XSCDECL",
"namelist1 : namelist1 NAME",
"namelist1 : NAME",
"namelist1 : error",
"options : TOK_OPTION optionlist",
"optionlist : optionlist option",
"optionlist :",
"option : TOK_OUTFILE '=' NAME",
"option : TOK_EXTRA_TYPE '=' NAME",
"option : TOK_PREFIX '=' NAME",
"option : TOK_YYCLASS '=' NAME",
"option : TOK_HEADER_FILE '=' NAME",
"option : TOK_YYLMAX '=' TOK_NUMERIC",
"option : TOK_YYDECL '=' NAME",
"option : TOK_PREACTION '=' NAME",
"option : TOK_POSTACTION '=' NAME",
"option : TOK_BUFSIZE '=' TOK_NUMERIC",
"option : TOK_EMIT '=' NAME",
"option : TOK_USERINIT '=' NAME",
"option : TOK_YYTERMINATE '=' NAME",
"option : TOK_TABLES_FILE '=' NAME",
"option : TOK_OUTFILE",
"option : TOK_EXTRA_TYPE",
"option : TOK_PREFIX",
"option : TOK_YYCLASS",
"option : TOK_HEADER_FILE",
"option : TOK_YYLMAX",
"option : TOK_YYDECL",
"option : TOK_PREACTION",
"option : TOK_POSTACTION",
"option : TOK_BUFSIZE",
"option : TOK_EMIT",
"option : TOK_USERINIT",
"option : TOK_YYTERMINATE",
"option : TOK_TABLES_FILE",
"option : TOK_OUTFILE '='",
"option : TOK_EXTRA_TYPE '='",
"option : TOK_PREFIX '='",
"option : TOK_YYCLASS '='",
"option : TOK_HEADER_FILE '='",
"option : TOK_YYLMAX '='",
"option : TOK_YYDECL '='",
"option : TOK_PREACTION '='",
"option : TOK_POSTACTION '='",
"option : TOK_BUFSIZE '='",
"option : TOK_EMIT '='",
"option : TOK_USERINIT '='",
"option : TOK_YYTERMINATE '='",
"option : TOK_TABLES_FILE '='",
"sect2 : sect2 scon initforrule flexrule '\\n'",
"sect2 : sect2 scon '{' sect2 '}'",
"sect2 :",
"initforrule :",
"flexrule : '^' rule",
"flexrule : rule",
"flexrule : EOF_OP",
"flexrule : error",
"scon_stk_ptr :",
"scon : '<' scon_stk_ptr namelist2 '>'",
"scon : '<' '*' '>'",
"scon :",
"namelist2 : namelist2 ',' sconname",
"namelist2 : sconname",
"namelist2 : error",
"sconname : NAME",
"rule : re2 re",
"rule : re2 re '$'",
"rule : re '$'",
"rule : re",
"re : re '|' series",
"re : series",
"re2 : re '/'",
"series : series singleton",
"series : singleton",
"series : series BEGIN_REPEAT_POSIX NUMBER ',' NUMBER END_REPEAT_POSIX",
"series : series BEGIN_REPEAT_POSIX NUMBER ',' END_REPEAT_POSIX",
"series : series BEGIN_REPEAT_POSIX NUMBER END_REPEAT_POSIX",
"singleton : singleton '*'",
"singleton : singleton '+'",
"singleton : singleton '?'",
"singleton : singleton BEGIN_REPEAT_FLEX NUMBER ',' NUMBER END_REPEAT_FLEX",
"singleton : singleton BEGIN_REPEAT_FLEX NUMBER ',' END_REPEAT_FLEX",
"singleton : singleton BEGIN_REPEAT_FLEX NUMBER END_REPEAT_FLEX",
"singleton : '.'",
"singleton : fullccl",
"singleton : PREVCCL",
"singleton : '\"' string '\"'",
"singleton : '(' re ')'",
"singleton : CHAR",
"fullccl : fullccl CCL_OP_DIFF braceccl",
"fullccl : fullccl CCL_OP_UNION braceccl",
"fullccl : braceccl",
"braceccl : '[' ccl ']'",
"braceccl : '[' '^' ccl ']'",
"ccl : ccl CHAR '-' CHAR",
"ccl : ccl CHAR",
"ccl : ccl ccl_expr",
"ccl :",
"ccl_expr : CCE_ALNUM",
"ccl_expr : CCE_ALPHA",
"ccl_expr : CCE_BLANK",
"ccl_expr : CCE_CNTRL",
"ccl_expr : CCE_DIGIT",
"ccl_expr : CCE_GRAPH",
"ccl_expr : CCE_LOWER",
"ccl_expr : CCE_PRINT",
"ccl_expr : CCE_PUNCT",
"ccl_expr : CCE_SPACE",
"ccl_expr : CCE_XDIGIT",
"ccl_expr : CCE_UPPER",
"ccl_expr : CCE_NEG_ALNUM",
"ccl_expr : CCE_NEG_ALPHA",
"ccl_expr : CCE_NEG_BLANK",
"ccl_expr : CCE_NEG_CNTRL",
"ccl_expr : CCE_NEG_DIGIT",
"ccl_expr : CCE_NEG_GRAPH",
"ccl_expr : CCE_NEG_PRINT",
"ccl_expr : CCE_NEG_PUNCT",
"ccl_expr : CCE_NEG_SPACE",
"ccl_expr : CCE_NEG_XDIGIT",
"ccl_expr : CCE_NEG_LOWER",
"ccl_expr : CCE_NEG_UPPER",
"string : string CHAR",
"string :",

};
#endif

#if YYDEBUG
int      yydebug;
#endif

int      yyerrflag;
int      yychar;
YYSTYPE  yyval;
YYSTYPE  yylval;
int      yynerrs;

#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
YYLTYPE  yyloc; /* position returned by actions */
YYLTYPE  yylloc; /* position from the lexer */
#endif

#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
#ifndef YYLLOC_DEFAULT
#define YYLLOC_DEFAULT(loc, rhs, n) \
do \
{ \
    if (n == 0) \
    { \
        (loc).first_line   = YYRHSLOC(rhs, 0).last_line; \
        (loc).first_column = YYRHSLOC(rhs, 0).last_column; \
        (loc).last_line    = YYRHSLOC(rhs, 0).last_line; \
        (loc).last_column  = YYRHSLOC(rhs, 0).last_column; \
    } \
    else \
    { \
        (loc).first_line   = YYRHSLOC(rhs, 1).first_line; \
        (loc).first_column = YYRHSLOC(rhs, 1).first_column; \
        (loc).last_line    = YYRHSLOC(rhs, n).last_line; \
        (loc).last_column  = YYRHSLOC(rhs, n).last_column; \
    } \
} while (0)
#endif /* YYLLOC_DEFAULT */
#endif /* defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED) */
#if YYBTYACC

#ifndef YYLVQUEUEGROWTH
#define YYLVQUEUEGROWTH 32
#endif
#endif /* YYBTYACC */

/* define the initial stack-sizes */
#ifdef YYSTACKSIZE
#undef YYMAXDEPTH
#define YYMAXDEPTH  YYSTACKSIZE
#else
#ifdef YYMAXDEPTH
#define YYSTACKSIZE YYMAXDEPTH
#else
#define YYSTACKSIZE 10000
#define YYMAXDEPTH  10000
#endif
#endif

#ifndef YYINITSTACKSIZE
#define YYINITSTACKSIZE 200
#endif

typedef struct {
    unsigned stacksize;
    YYINT    *s_base;
    YYINT    *s_mark;
    YYINT    *s_last;
    YYSTYPE  *l_base;
    YYSTYPE  *l_mark;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    YYLTYPE  *p_base;
    YYLTYPE  *p_mark;
#endif
} YYSTACKDATA;
#if YYBTYACC

struct YYParseState_s
{
    struct YYParseState_s *save;    /* Previously saved parser state */
    YYSTACKDATA            yystack; /* saved parser stack */
    int                    state;   /* saved parser state */
    int                    errflag; /* saved error recovery status */
    int                    lexeme;  /* saved index of the conflict lexeme in the lexical queue */
    YYINT                  ctry;    /* saved index in yyctable[] for this conflict */
};
typedef struct YYParseState_s YYParseState;
#endif /* YYBTYACC */
/* variables for the parser stack */
static YYSTACKDATA yystack;
#if YYBTYACC

/* Current parser state */
static YYParseState *yyps = NULL;

/* yypath != NULL: do the full parse, starting at *yypath parser state. */
static YYParseState *yypath = NULL;

/* Base of the lexical value queue */
static YYSTYPE *yylvals = NULL;

/* Current position at lexical value queue */
static YYSTYPE *yylvp = NULL;

/* End position of lexical value queue */
static YYSTYPE *yylve = NULL;

/* The last allocated position at the lexical value queue */
static YYSTYPE *yylvlim = NULL;

#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
/* Base of the lexical position queue */
static YYLTYPE *yylpsns = NULL;

/* Current position at lexical position queue */
static YYLTYPE *yylpp = NULL;

/* End position of lexical position queue */
static YYLTYPE *yylpe = NULL;

/* The last allocated position at the lexical position queue */
static YYLTYPE *yylplim = NULL;
#endif

/* Current position at lexical token queue */
static YYINT  *yylexp = NULL;

static YYINT  *yylexemes = NULL;
#endif /* YYBTYACC */
#line 1078 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"


/* build_eof_action - build the "<<EOF>>" action for the active start
 *                    conditions
 */

void build_eof_action(void)
	{
	int i;
	char action_text[MAXLINE];

	for ( i = 1; i <= scon_stk_ptr; ++i )
		{
		if ( sceof[scon_stk[i]] )
			{
			char msg[MAXLINE];

			snprintf( msg, sizeof(msg),
				_("multiple %s rules for start condition %s"),
				"<<EOF>>", scname[scon_stk[i]] );
			pinpoint_message( msg );
			}

		else
			{
			sceof[scon_stk[i]] = true;

			if (previous_continued_action /* && previous action was regular */)
				add_action("YY_RULE_SETUP\n");

			snprintf( action_text, sizeof(action_text), "M4_HOOK_EOF_STATE_CASE_ARM(%s)\n",
				scname[scon_stk[i]] );
			add_action( action_text );
			}
		}

	/* The directive and the opening quote go in once the end of the
	 * rule's pattern has been read, because only then do we know
	 * whether its action is '|' (see the sect2 rule above).
	 */
	eof_rule_pending = true;

	/* This isn't a normal rule after all - don't count it as
	 * such, so we don't have any holes in the rule numbering
	 * (which make generating "rule can never match" warnings
	 * more difficult.
	 */
	--num_rules;
	++num_eof_rules;
	}


/* format_synerr - write out formatted syntax error */

void format_synerr( const char *msg, const char arg[] )
	{
	char errmsg[MAXLINE];

	(void) snprintf( errmsg, sizeof(errmsg), msg, arg );
	synerr( errmsg );
	}


/* option_needs_value - report a %option given without its value */

static void option_needs_value( const char *name, int line )
	{
	char errmsg[MAXLINE];
	char option[64];

	(void) snprintf( option, sizeof(option), "%%option %s", name );
	(void) snprintf( errmsg, sizeof(errmsg),
		/* TRANSLATORS: %s is a %option directive, such as "%option prefix". */
			 _("%s needs a value"), option );
	syntaxerror = true;
	line_pinpoint( errmsg, line );
	}


/* check_option_range - report a %option number that is out of range */

static void check_option_range( const char *name, int max, int line )
	{
	char errmsg[MAXLINE];
	char option[64];

	if ( nmval >= 1 && nmval <= max )
		return;

	(void) snprintf( option, sizeof(option), "%%option %s", name );
	(void) snprintf( errmsg, sizeof(errmsg),
		/* TRANSLATORS: %s is a %option directive, such as "%option bufsize".
		   %d is the largest value it accepts. */
			 _("%s must be from 1 to %d"), option, max );
	syntaxerror = true;
	line_pinpoint( errmsg, line );
	}


/* synerr - report a syntax error */

void synerr( const char *str )
	{
	syntaxerror = true;
	pinpoint_message( str );
	}


/* format_warn - write out formatted warning */

void format_warn( const char *msg, const char arg[] )
	{
	char warn_msg[MAXLINE];

	snprintf( warn_msg, sizeof(warn_msg), msg, arg );
	lwarn( warn_msg );
	}


/* lwarn - report a warning, unless -w was given */

void lwarn( const char *str )
	{
	line_warning( str, linenum );
	}

/* format_pinpoint_message - write out a message formatted with one string,
 *			     pinpointing its location
 */

void format_pinpoint_message( const char *msg, const char arg[] )
	{
	char errmsg[MAXLINE*2];

	snprintf( errmsg, sizeof(errmsg), msg, arg );
	pinpoint_message( errmsg );
	}


/* pinpoint_message - write out a message, pinpointing its location */

void pinpoint_message( const char *str )
	{
	line_pinpoint( str, linenum );
	}


/* line_warning - report a warning at a given line, unless -w was given */

void line_warning( const char *str, int line )
	{
	char warning[MAXLINE*2];

	if ( ! env.nowarn )
		{
		snprintf( warning, sizeof(warning), _("warning, %s"), str );
		line_pinpoint( warning, line );
		}
	}


/* line_pinpoint - write out a message, pinpointing it at the given line */

void line_pinpoint( const char *str, int line )
	{
	fprintf( stderr, "%s:%d: %s\n", infilename, line, str );
	}


/* yyerror - eat up an error message from the parser;
 *	     currently, messages are ignore
 */

void yyerror( const char *msg )
	{
		(void)msg;
	}
#line 1155 "parse.c"

/* For use in generated program */
#define yydepth (int)(yystack.s_mark - yystack.s_base)
#if YYBTYACC
#define yytrial (yyps->save)
#endif /* YYBTYACC */

#if YYDEBUG
#include <stdio.h>	/* needed for printf */
#endif

#include <stdlib.h>	/* needed for malloc, etc */
#include <string.h>	/* needed for memset */

/* allocate initial stack or double stack size, up to YYMAXDEPTH */
static int yygrowstack(YYSTACKDATA *data)
{
    int i;
    unsigned newsize;
    YYINT *newss;
    YYSTYPE *newvs;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    YYLTYPE *newps;
#endif

    if ((newsize = data->stacksize) == 0)
        newsize = YYINITSTACKSIZE;
    else if (newsize >= YYMAXDEPTH)
        return YYENOMEM;
    else if ((newsize *= 2) > YYMAXDEPTH)
        newsize = YYMAXDEPTH;

    i = (int) (data->s_mark - data->s_base);
    newss = (YYINT *)realloc(data->s_base, newsize * sizeof(*newss));
    if (newss == NULL)
        return YYENOMEM;

    data->s_base = newss;
    data->s_mark = newss + i;

    newvs = (YYSTYPE *)realloc(data->l_base, newsize * sizeof(*newvs));
    if (newvs == NULL)
        return YYENOMEM;

    data->l_base = newvs;
    data->l_mark = newvs + i;

#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    newps = (YYLTYPE *)realloc(data->p_base, newsize * sizeof(*newps));
    if (newps == NULL)
        return YYENOMEM;

    data->p_base = newps;
    data->p_mark = newps + i;
#endif

    data->stacksize = newsize;
    data->s_last = data->s_base + newsize - 1;

#if YYDEBUG
    if (yydebug)
        fprintf(stderr, "%sdebug: stack size increased to %d\n", YYPREFIX, newsize);
#endif
    return 0;
}

#if YYPURE || defined(YY_NO_LEAKS)
static void yyfreestack(YYSTACKDATA *data)
{
    free(data->s_base);
    free(data->l_base);
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    free(data->p_base);
#endif
    memset(data, 0, sizeof(*data));
}
#else
#define yyfreestack(data) /* nothing */
#endif /* YYPURE || defined(YY_NO_LEAKS) */
#if YYBTYACC

static YYParseState *
yyNewState(unsigned size)
{
    YYParseState *p = (YYParseState *) malloc(sizeof(YYParseState));
    if (p == NULL) return NULL;

    p->yystack.stacksize = size;
    if (size == 0)
    {
        p->yystack.s_base = NULL;
        p->yystack.l_base = NULL;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
        p->yystack.p_base = NULL;
#endif
        return p;
    }
    p->yystack.s_base    = (YYINT *) malloc(size * sizeof(YYINT));
    if (p->yystack.s_base == NULL) return NULL;
    p->yystack.l_base    = (YYSTYPE *) malloc(size * sizeof(YYSTYPE));
    if (p->yystack.l_base == NULL) return NULL;
    memset(p->yystack.l_base, 0, size * sizeof(YYSTYPE));
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    p->yystack.p_base    = (YYLTYPE *) malloc(size * sizeof(YYLTYPE));
    if (p->yystack.p_base == NULL) return NULL;
    memset(p->yystack.p_base, 0, size * sizeof(YYLTYPE));
#endif

    return p;
}

static void
yyFreeState(YYParseState *p)
{
    yyfreestack(&p->yystack);
    free(p);
}
#endif /* YYBTYACC */

#define YYABORT  goto yyabort
#define YYREJECT goto yyabort
#define YYACCEPT goto yyaccept
#define YYERROR  goto yyerrlab
#if YYBTYACC
#define YYVALID        do { if (yyps->save)            goto yyvalid; } while(0)
#define YYVALID_NESTED do { if (yyps->save && \
                                yyps->save->save == 0) goto yyvalid; } while(0)
#endif /* YYBTYACC */

int
YYPARSE_DECL()
{
    int yym, yyn, yystate, yyresult;
#if YYBTYACC
    int yynewerrflag;
    YYParseState *yyerrctx = NULL;
#endif /* YYBTYACC */
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    YYLTYPE  yyerror_loc_range[3]; /* position of error start/end (0 unused) */
#endif
#if YYDEBUG
    const char *yys;

    if ((yys = getenv("YYDEBUG")) != NULL)
    {
        yyn = *yys;
        if (yyn >= '0' && yyn <= '9')
            yydebug = yyn - '0';
    }
    if (yydebug)
        fprintf(stderr, "%sdebug[<# of symbols on state stack>]\n", YYPREFIX);
#endif
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    memset(yyerror_loc_range, 0, sizeof(yyerror_loc_range));
#endif

#if YYBTYACC
    yyps = yyNewState(0); if (yyps == NULL) goto yyenomem;
    yyps->save = NULL;
#endif /* YYBTYACC */
    yym = 0;
    /* yyn is set below */
    yynerrs = 0;
    yyerrflag = 0;
    yychar = YYEMPTY;
    yystate = 0;

#if YYPURE
    memset(&yystack, 0, sizeof(yystack));
#endif

    if (yystack.s_base == NULL && yygrowstack(&yystack) == YYENOMEM) goto yyoverflow;
    yystack.s_mark = yystack.s_base;
    yystack.l_mark = yystack.l_base;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    yystack.p_mark = yystack.p_base;
#endif
    yystate = 0;
    *yystack.s_mark = 0;

yyloop:
    if ((yyn = yydefred[yystate]) != 0) goto yyreduce;
    if (yychar < 0)
    {
#if YYBTYACC
        do {
        if (yylvp < yylve)
        {
            /* we're currently re-reading tokens */
            yylval = *yylvp++;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            yylloc = *yylpp++;
#endif
            yychar = *yylexp++;
            break;
        }
        if (yyps->save)
        {
            /* in trial mode; save scanner results for future parse attempts */
            if (yylvp == yylvlim)
            {   /* Enlarge lexical value queue */
                size_t p = (size_t) (yylvp - yylvals);
                size_t s = (size_t) (yylvlim - yylvals);

                s += YYLVQUEUEGROWTH;
                if ((yylexemes = (YYINT *)realloc(yylexemes, s * sizeof(YYINT))) == NULL) goto yyenomem;
                if ((yylvals   = (YYSTYPE *)realloc(yylvals, s * sizeof(YYSTYPE))) == NULL) goto yyenomem;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                if ((yylpsns   = (YYLTYPE *)realloc(yylpsns, s * sizeof(YYLTYPE))) == NULL) goto yyenomem;
#endif
                yylvp   = yylve = yylvals + p;
                yylvlim = yylvals + s;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                yylpp   = yylpe = yylpsns + p;
                yylplim = yylpsns + s;
#endif
                yylexp  = yylexemes + p;
            }
            *yylexp = (YYINT) YYLEX;
            *yylvp++ = yylval;
            yylve++;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            *yylpp++ = yylloc;
            yylpe++;
#endif
            yychar = *yylexp++;
            break;
        }
        /* normal operation, no conflict encountered */
#endif /* YYBTYACC */
        yychar = YYLEX;
#if YYBTYACC
        } while (0);
#endif /* YYBTYACC */
        if (yychar < 0) yychar = YYEOF;
#if YYDEBUG
        if (yydebug)
        {
            if ((yys = yyname[YYTRANSLATE(yychar)]) == NULL) yys = yyname[YYUNDFTOKEN];
            fprintf(stderr, "%s[%d]: state %d, reading token %d (%s)",
                            YYDEBUGSTR, yydepth, yystate, yychar, yys);
#ifdef YYSTYPE_TOSTRING
#if YYBTYACC
            if (!yytrial)
#endif /* YYBTYACC */
                fprintf(stderr, " <%s>", YYSTYPE_TOSTRING(yychar, yylval));
#endif
            fputc('\n', stderr);
        }
#endif
    }
#if YYBTYACC

    /* Do we have a conflict? */
    if (((yyn = yycindex[yystate]) != 0) && (yyn += yychar) >= 0 &&
        yyn <= YYTABLESIZE && yycheck[yyn] == (YYINT) yychar)
    {
        YYINT ctry;

        if (yypath)
        {
            YYParseState *save;
#if YYDEBUG
            if (yydebug)
                fprintf(stderr, "%s[%d]: CONFLICT in state %d: following successful trial parse\n",
                                YYDEBUGSTR, yydepth, yystate);
#endif
            /* Switch to the next conflict context */
            save = yypath;
            yypath = save->save;
            save->save = NULL;
            ctry = save->ctry;
            if (save->state != yystate) YYABORT;
            yyFreeState(save);

        }
        else
        {

            /* Unresolved conflict - start/continue trial parse */
            YYParseState *save;
#if YYDEBUG
            if (yydebug)
            {
                fprintf(stderr, "%s[%d]: CONFLICT in state %d. ", YYDEBUGSTR, yydepth, yystate);
                if (yyps->save)
                    fputs("ALREADY in conflict, continuing trial parse.\n", stderr);
                else
                    fputs("Starting trial parse.\n", stderr);
            }
#endif
            save                  = yyNewState((unsigned)(yystack.s_mark - yystack.s_base + 1));
            if (save == NULL) goto yyenomem;
            save->save            = yyps->save;
            save->state           = yystate;
            save->errflag         = yyerrflag;
            save->yystack.s_mark  = save->yystack.s_base + (yystack.s_mark - yystack.s_base);
            memcpy (save->yystack.s_base, yystack.s_base, (size_t) (yystack.s_mark - yystack.s_base + 1) * sizeof(YYINT));
            save->yystack.l_mark  = save->yystack.l_base + (yystack.l_mark - yystack.l_base);
            memcpy (save->yystack.l_base, yystack.l_base, (size_t) (yystack.l_mark - yystack.l_base + 1) * sizeof(YYSTYPE));
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            save->yystack.p_mark  = save->yystack.p_base + (yystack.p_mark - yystack.p_base);
            memcpy (save->yystack.p_base, yystack.p_base, (size_t) (yystack.p_mark - yystack.p_base + 1) * sizeof(YYLTYPE));
#endif
            ctry                  = yytable[yyn];
            if (yyctable[ctry] == -1)
            {
#if YYDEBUG
                if (yydebug && yychar >= YYEOF)
                    fprintf(stderr, "%s[%d]: backtracking 1 token\n", YYDEBUGSTR, yydepth);
#endif
                ctry++;
            }
            save->ctry = ctry;
            if (yyps->save == NULL)
            {
                /* If this is a first conflict in the stack, start saving lexemes */
                if (!yylexemes)
                {
                    yylexemes = (YYINT *) malloc((YYLVQUEUEGROWTH) * sizeof(YYINT));
                    if (yylexemes == NULL) goto yyenomem;
                    yylvals   = (YYSTYPE *) malloc((YYLVQUEUEGROWTH) * sizeof(YYSTYPE));
                    if (yylvals == NULL) goto yyenomem;
                    yylvlim   = yylvals + YYLVQUEUEGROWTH;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                    yylpsns   = (YYLTYPE *) malloc((YYLVQUEUEGROWTH) * sizeof(YYLTYPE));
                    if (yylpsns == NULL) goto yyenomem;
                    yylplim   = yylpsns + YYLVQUEUEGROWTH;
#endif
                }
                if (yylvp == yylve)
                {
                    yylvp  = yylve = yylvals;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                    yylpp  = yylpe = yylpsns;
#endif
                    yylexp = yylexemes;
                    if (yychar >= YYEOF)
                    {
                        *yylve++ = yylval;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                        *yylpe++ = yylloc;
#endif
                        *yylexp  = (YYINT) yychar;
                        yychar   = YYEMPTY;
                    }
                }
            }
            if (yychar >= YYEOF)
            {
                yylvp--;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                yylpp--;
#endif
                yylexp--;
                yychar = YYEMPTY;
            }
            save->lexeme = (int) (yylvp - yylvals);
            yyps->save   = save;
        }
        if (yytable[yyn] == ctry)
        {
#if YYDEBUG
            if (yydebug)
                fprintf(stderr, "%s[%d]: state %d, shifting to state %d\n",
                                YYDEBUGSTR, yydepth, yystate, yyctable[ctry]);
#endif
            if (yychar < 0)
            {
                yylvp++;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                yylpp++;
#endif
                yylexp++;
            }
            if (yystack.s_mark >= yystack.s_last && yygrowstack(&yystack) == YYENOMEM)
                goto yyoverflow;
            yystate = yyctable[ctry];
            *++yystack.s_mark = (YYINT) yystate;
            *++yystack.l_mark = yylval;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            *++yystack.p_mark = yylloc;
#endif
            yychar  = YYEMPTY;
            if (yyerrflag > 0) --yyerrflag;
            goto yyloop;
        }
        else
        {
            yyn = yyctable[ctry];
            goto yyreduce;
        }
    } /* End of code dealing with conflicts */
#endif /* YYBTYACC */
    if (((yyn = yysindex[yystate]) != 0) && (yyn += yychar) >= 0 &&
            yyn <= YYTABLESIZE && yycheck[yyn] == (YYINT) yychar)
    {
#if YYDEBUG
        if (yydebug)
            fprintf(stderr, "%s[%d]: state %d, shifting to state %d\n",
                            YYDEBUGSTR, yydepth, yystate, yytable[yyn]);
#endif
        if (yystack.s_mark >= yystack.s_last && yygrowstack(&yystack) == YYENOMEM) goto yyoverflow;
        yystate = yytable[yyn];
        *++yystack.s_mark = yytable[yyn];
        *++yystack.l_mark = yylval;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
        *++yystack.p_mark = yylloc;
#endif
        yychar = YYEMPTY;
        if (yyerrflag > 0)  --yyerrflag;
        goto yyloop;
    }
    if (((yyn = yyrindex[yystate]) != 0) && (yyn += yychar) >= 0 &&
            yyn <= YYTABLESIZE && yycheck[yyn] == (YYINT) yychar)
    {
        yyn = yytable[yyn];
        goto yyreduce;
    }
    if (yyerrflag != 0) goto yyinrecovery;
#if YYBTYACC

    yynewerrflag = 1;
    goto yyerrhandler;
    goto yyerrlab; /* redundant goto avoids 'unused label' warning */

yyerrlab:
    /* explicit YYERROR from an action -- pop the rhs of the rule reduced
     * before looking for error recovery */
    yystack.s_mark -= yym;
    yystate = *yystack.s_mark;
    yystack.l_mark -= yym;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    yystack.p_mark -= yym;
#endif

    yynewerrflag = 0;
yyerrhandler:
    while (yyps->save)
    {
        int ctry;
        YYParseState *save = yyps->save;
#if YYDEBUG
        if (yydebug)
            fprintf(stderr, "%s[%d]: ERROR in state %d, CONFLICT BACKTRACKING to state %d, %d tokens\n",
                            YYDEBUGSTR, yydepth, yystate, yyps->save->state,
                    (int)(yylvp - yylvals - yyps->save->lexeme));
#endif
        /* Memorize most forward-looking error state in case it's really an error. */
        if (yyerrctx == NULL || yyerrctx->lexeme < yylvp - yylvals)
        {
            /* Free old saved error context state */
            if (yyerrctx) yyFreeState(yyerrctx);
            /* Create and fill out new saved error context state */
            yyerrctx                 = yyNewState((unsigned)(yystack.s_mark - yystack.s_base + 1));
            if (yyerrctx == NULL) goto yyenomem;
            yyerrctx->save           = yyps->save;
            yyerrctx->state          = yystate;
            yyerrctx->errflag        = yyerrflag;
            yyerrctx->yystack.s_mark = yyerrctx->yystack.s_base + (yystack.s_mark - yystack.s_base);
            memcpy (yyerrctx->yystack.s_base, yystack.s_base, (size_t) (yystack.s_mark - yystack.s_base + 1) * sizeof(YYINT));
            yyerrctx->yystack.l_mark = yyerrctx->yystack.l_base + (yystack.l_mark - yystack.l_base);
            memcpy (yyerrctx->yystack.l_base, yystack.l_base, (size_t) (yystack.l_mark - yystack.l_base + 1) * sizeof(YYSTYPE));
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            yyerrctx->yystack.p_mark = yyerrctx->yystack.p_base + (yystack.p_mark - yystack.p_base);
            memcpy (yyerrctx->yystack.p_base, yystack.p_base, (size_t) (yystack.p_mark - yystack.p_base + 1) * sizeof(YYLTYPE));
#endif
            yyerrctx->lexeme         = (int) (yylvp - yylvals);
        }
        yylvp          = yylvals   + save->lexeme;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
        yylpp          = yylpsns   + save->lexeme;
#endif
        yylexp         = yylexemes + save->lexeme;
        yychar         = YYEMPTY;
        yystack.s_mark = yystack.s_base + (save->yystack.s_mark - save->yystack.s_base);
        memcpy (yystack.s_base, save->yystack.s_base, (size_t) (yystack.s_mark - yystack.s_base + 1) * sizeof(YYINT));
        yystack.l_mark = yystack.l_base + (save->yystack.l_mark - save->yystack.l_base);
        memcpy (yystack.l_base, save->yystack.l_base, (size_t) (yystack.l_mark - yystack.l_base + 1) * sizeof(YYSTYPE));
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
        yystack.p_mark = yystack.p_base + (save->yystack.p_mark - save->yystack.p_base);
        memcpy (yystack.p_base, save->yystack.p_base, (size_t) (yystack.p_mark - yystack.p_base + 1) * sizeof(YYLTYPE));
#endif
        ctry           = ++save->ctry;
        yystate        = save->state;
        /* We tried shift, try reduce now */
        if ((yyn = yyctable[ctry]) >= 0) goto yyreduce;
        yyps->save     = save->save;
        save->save     = NULL;
        yyFreeState(save);

        /* Nothing left on the stack -- error */
        if (!yyps->save)
        {
#if YYDEBUG
            if (yydebug)
                fprintf(stderr, "%sdebug[%d,trial]: trial parse FAILED, entering ERROR mode\n",
                                YYPREFIX, yydepth);
#endif
            /* Restore state as it was in the most forward-advanced error */
            yylvp          = yylvals   + yyerrctx->lexeme;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            yylpp          = yylpsns   + yyerrctx->lexeme;
#endif
            yylexp         = yylexemes + yyerrctx->lexeme;
            yychar         = yylexp[-1];
            yylval         = yylvp[-1];
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            yylloc         = yylpp[-1];
#endif
            yystack.s_mark = yystack.s_base + (yyerrctx->yystack.s_mark - yyerrctx->yystack.s_base);
            memcpy (yystack.s_base, yyerrctx->yystack.s_base, (size_t) (yystack.s_mark - yystack.s_base + 1) * sizeof(YYINT));
            yystack.l_mark = yystack.l_base + (yyerrctx->yystack.l_mark - yyerrctx->yystack.l_base);
            memcpy (yystack.l_base, yyerrctx->yystack.l_base, (size_t) (yystack.l_mark - yystack.l_base + 1) * sizeof(YYSTYPE));
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            yystack.p_mark = yystack.p_base + (yyerrctx->yystack.p_mark - yyerrctx->yystack.p_base);
            memcpy (yystack.p_base, yyerrctx->yystack.p_base, (size_t) (yystack.p_mark - yystack.p_base + 1) * sizeof(YYLTYPE));
#endif
            yystate        = yyerrctx->state;
            yyFreeState(yyerrctx);
            yyerrctx       = NULL;
        }
        yynewerrflag = 1;
    }
    if (yynewerrflag == 0) goto yyinrecovery;
#endif /* YYBTYACC */

    YYERROR_CALL("syntax error");
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    yyerror_loc_range[1] = yylloc; /* lookahead position is error start position */
#endif

#if !YYBTYACC
    goto yyerrlab; /* redundant goto avoids 'unused label' warning */
yyerrlab:
#endif
    ++yynerrs;

yyinrecovery:
    if (yyerrflag < 3)
    {
        yyerrflag = 3;
        for (;;)
        {
            if (((yyn = yysindex[*yystack.s_mark]) != 0) && (yyn += YYERRCODE) >= 0 &&
                    yyn <= YYTABLESIZE && yycheck[yyn] == (YYINT) YYERRCODE)
            {
#if YYDEBUG
                if (yydebug)
                    fprintf(stderr, "%s[%d]: state %d, error recovery shifting to state %d\n",
                                    YYDEBUGSTR, yydepth, *yystack.s_mark, yytable[yyn]);
#endif
                if (yystack.s_mark >= yystack.s_last && yygrowstack(&yystack) == YYENOMEM) goto yyoverflow;
                yystate = yytable[yyn];
                *++yystack.s_mark = yytable[yyn];
                *++yystack.l_mark = yylval;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                /* lookahead position is error end position */
                yyerror_loc_range[2] = yylloc;
                YYLLOC_DEFAULT(yyloc, yyerror_loc_range, 2); /* position of error span */
                *++yystack.p_mark = yyloc;
#endif
                goto yyloop;
            }
            else
            {
#if YYDEBUG
                if (yydebug)
                    fprintf(stderr, "%s[%d]: error recovery discarding state %d\n",
                                    YYDEBUGSTR, yydepth, *yystack.s_mark);
#endif
                if (yystack.s_mark <= yystack.s_base) goto yyabort;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                /* the current TOS position is the error start position */
                yyerror_loc_range[1] = *yystack.p_mark;
#endif
#if defined(YYDESTRUCT_CALL)
#if YYBTYACC
                if (!yytrial)
#endif /* YYBTYACC */
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                    YYDESTRUCT_CALL("error: discarding state",
                                    yystos[*yystack.s_mark], yystack.l_mark, yystack.p_mark);
#else
                    YYDESTRUCT_CALL("error: discarding state",
                                    yystos[*yystack.s_mark], yystack.l_mark);
#endif /* defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED) */
#endif /* defined(YYDESTRUCT_CALL) */
                --yystack.s_mark;
                --yystack.l_mark;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                --yystack.p_mark;
#endif
            }
        }
    }
    else
    {
        if (yychar == YYEOF) goto yyabort;
#if YYDEBUG
        if (yydebug)
        {
            if ((yys = yyname[YYTRANSLATE(yychar)]) == NULL) yys = yyname[YYUNDFTOKEN];
            fprintf(stderr, "%s[%d]: state %d, error recovery discarding token %d (%s)\n",
                            YYDEBUGSTR, yydepth, yystate, yychar, yys);
        }
#endif
#if defined(YYDESTRUCT_CALL)
#if YYBTYACC
        if (!yytrial)
#endif /* YYBTYACC */
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            YYDESTRUCT_CALL("error: discarding token", yychar, &yylval, &yylloc);
#else
            YYDESTRUCT_CALL("error: discarding token", yychar, &yylval);
#endif /* defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED) */
#endif /* defined(YYDESTRUCT_CALL) */
        yychar = YYEMPTY;
        goto yyloop;
    }

yyreduce:
    yym = yylen[yyn];
#if YYDEBUG
    if (yydebug)
    {
        fprintf(stderr, "%s[%d]: state %d, reducing by rule %d (%s)",
                        YYDEBUGSTR, yydepth, yystate, yyn, yyrule[yyn]);
#ifdef YYSTYPE_TOSTRING
#if YYBTYACC
        if (!yytrial)
#endif /* YYBTYACC */
            if (yym > 0)
            {
                int i;
                fputc('<', stderr);
                for (i = yym; i > 0; i--)
                {
                    if (i != yym) fputs(", ", stderr);
                    fputs(YYSTYPE_TOSTRING(yystos[yystack.s_mark[1-i]],
                                           yystack.l_mark[1-i]), stderr);
                }
                fputc('>', stderr);
            }
#endif
        fputc('\n', stderr);
    }
#endif
    if (yym > 0)
        yyval = yystack.l_mark[1-yym];
    else
        memset(&yyval, 0, sizeof yyval);
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)

    /* Perform position reduction */
    memset(&yyloc, 0, sizeof(yyloc));
#if YYBTYACC
    if (!yytrial)
#endif /* YYBTYACC */
    {
        YYLLOC_DEFAULT(yyloc, &yystack.p_mark[-yym], yym);
        /* just in case YYERROR is invoked within the action, save
           the start of the rhs as the error start position */
        yyerror_loc_range[1] = yystack.p_mark[1-yym];
    }
#endif

    switch (yyn)
    {
case 1:
#line 129 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ /* add default rule */
			int def_rule;

			pat = cclinit();
			cclnegate( pat );

			def_rule = mkstate( -pat );

			/* Remember the number of the default rule so we
			 * don't generate "can't match" warnings for it.
			 */
			default_rule = num_rules;

			rule_has_nl[default_rule] = true;

			finish_rule( def_rule, false, 0, 0, 0);

			for ( i = 1; i <= lastsc; ++i )
				scset[i] = mkbranch( scset[i], def_rule );

			if ( ctrl.spprdflt )
				add_action(
				"M4_HOOK_FATAL_ERROR(\"flex scanner jammed\")");
			else {
			    add_action("M4_HOOK_ECHO");
			}

			add_action( "\n\tM4_HOOK_STATE_CASE_BREAK\n" );
			}
#line 1856 "parse.c"
break;
case 2:
#line 161 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ /* initialize for processing rules */

			/* Create default DFA start condition. */
			scinstal( "INITIAL", false );
			}
#line 1865 "parse.c"
break;
case 6:
#line 172 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ synerr( _("unknown error processing section 1") ); }
#line 1870 "parse.c"
break;
case 7:
#line 176 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			check_options();
			scon_stk = allocate_integer_array( lastsc + 1 );
			scon_stk_ptr = 0;
			}
#line 1879 "parse.c"
break;
case 8:
#line 184 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ sc_is_exclusive = false; }
#line 1884 "parse.c"
break;
case 9:
#line 187 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ sc_is_exclusive = true; }
#line 1889 "parse.c"
break;
case 10:
#line 191 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ scinstal( nmstr, sc_is_exclusive ); }
#line 1894 "parse.c"
break;
case 11:
#line 194 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ scinstal( nmstr, sc_is_exclusive ); }
#line 1899 "parse.c"
break;
case 12:
#line 200 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ synerr( _("bad start condition list") ); }
#line 1904 "parse.c"
break;
case 16:
#line 211 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			reject_brackets_in_option_value("outfile", nmstr);
			free(env.outfilename);
			env.outfilename = xstrdup(nmstr);
			env.did_outfilename = 1;
			}
#line 1914 "parse.c"
break;
case 17:
#line 218 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ reject_brackets_in_option_value("extra-type", nmstr);
			  free(extra_type);
			  extra_type = xstrdup(nmstr); }
#line 1921 "parse.c"
break;
case 18:
#line 222 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ reject_brackets_in_option_value("prefix", nmstr);
			  free(ctrl.prefix);
			  ctrl.prefix = xstrdup(nmstr); }
#line 1928 "parse.c"
break;
case 19:
#line 226 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ reject_brackets_in_option_value("yyclass", nmstr);
			  free(ctrl.yyclass);
			  ctrl.yyclass = xstrdup(nmstr); }
#line 1935 "parse.c"
break;
case 20:
#line 230 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ reject_brackets_in_option_value("header-file", nmstr);
			  free(env.headerfilename);
			  env.headerfilename = xstrdup(nmstr); }
#line 1942 "parse.c"
break;
case 21:
#line 234 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ check_option_range("yylmax", INT_MAX, yystack.l_mark[-2]);
			  ctrl.yylmax = nmval; }
#line 1948 "parse.c"
break;
case 22:
#line 237 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ reject_brackets_in_option_value("yydecl", nmstr);
			  free(ctrl.yydecl);
			  ctrl.yydecl = xstrdup(nmstr); }
#line 1955 "parse.c"
break;
case 23:
#line 241 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ reject_brackets_in_option_value("pre-action", nmstr);
			  free(ctrl.preaction);
			  ctrl.preaction = xstrdup(nmstr); }
#line 1962 "parse.c"
break;
case 24:
#line 245 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ reject_brackets_in_option_value("post-action", nmstr);
			  free(ctrl.postaction);
			  ctrl.postaction = xstrdup(nmstr); }
#line 1969 "parse.c"
break;
case 25:
#line 250 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ check_option_range("bufsize", INT_MAX - 2, yystack.l_mark[-2]);
			  ctrl.bufsize = nmval; }
#line 1975 "parse.c"
break;
case 26:
#line 253 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ free(ctrl.emit); ctrl.emit = xstrdup(nmstr); backend_by_name(ctrl.emit); }
#line 1980 "parse.c"
break;
case 27:
#line 255 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ reject_brackets_in_option_value("user-init", nmstr);
			  free(ctrl.userinit);
			  ctrl.userinit = xstrdup(nmstr); }
#line 1987 "parse.c"
break;
case 28:
#line 259 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ reject_brackets_in_option_value("yyterminate", nmstr);
			  free(ctrl.yyterminate);
			  ctrl.yyterminate = xstrdup(nmstr); }
#line 1994 "parse.c"
break;
case 29:
#line 263 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ tablesext = true;
			  free(tablesfilename);
			  tablesfilename = xstrdup(nmstr); }
#line 2001 "parse.c"
break;
case 30:
#line 273 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("outfile", yystack.l_mark[0]); }
#line 2006 "parse.c"
break;
case 31:
#line 274 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("extra-type", yystack.l_mark[0]); }
#line 2011 "parse.c"
break;
case 32:
#line 275 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("prefix", yystack.l_mark[0]); }
#line 2016 "parse.c"
break;
case 33:
#line 276 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("yyclass", yystack.l_mark[0]); }
#line 2021 "parse.c"
break;
case 34:
#line 277 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("header-file", yystack.l_mark[0]); }
#line 2026 "parse.c"
break;
case 35:
#line 278 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("yylmax", yystack.l_mark[0]); }
#line 2031 "parse.c"
break;
case 36:
#line 279 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("yydecl", yystack.l_mark[0]); }
#line 2036 "parse.c"
break;
case 37:
#line 280 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("pre-action", yystack.l_mark[0]); }
#line 2041 "parse.c"
break;
case 38:
#line 281 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("post-action", yystack.l_mark[0]); }
#line 2046 "parse.c"
break;
case 39:
#line 282 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("bufsize", yystack.l_mark[0]); }
#line 2051 "parse.c"
break;
case 40:
#line 283 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("emit", yystack.l_mark[0]); }
#line 2056 "parse.c"
break;
case 41:
#line 284 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("user-init", yystack.l_mark[0]); }
#line 2061 "parse.c"
break;
case 42:
#line 285 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("yyterminate", yystack.l_mark[0]); }
#line 2066 "parse.c"
break;
case 43:
#line 286 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("tables-file", yystack.l_mark[0]); }
#line 2071 "parse.c"
break;
case 44:
#line 289 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("outfile", yystack.l_mark[-1]); }
#line 2076 "parse.c"
break;
case 45:
#line 290 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("extra-type", yystack.l_mark[-1]); }
#line 2081 "parse.c"
break;
case 46:
#line 291 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("prefix", yystack.l_mark[-1]); }
#line 2086 "parse.c"
break;
case 47:
#line 292 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("yyclass", yystack.l_mark[-1]); }
#line 2091 "parse.c"
break;
case 48:
#line 293 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("header-file", yystack.l_mark[-1]); }
#line 2096 "parse.c"
break;
case 49:
#line 294 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("yylmax", yystack.l_mark[-1]); }
#line 2101 "parse.c"
break;
case 50:
#line 295 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("yydecl", yystack.l_mark[-1]); }
#line 2106 "parse.c"
break;
case 51:
#line 296 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("pre-action", yystack.l_mark[-1]); }
#line 2111 "parse.c"
break;
case 52:
#line 297 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("post-action", yystack.l_mark[-1]); }
#line 2116 "parse.c"
break;
case 53:
#line 298 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("bufsize", yystack.l_mark[-1]); }
#line 2121 "parse.c"
break;
case 54:
#line 299 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("emit", yystack.l_mark[-1]); }
#line 2126 "parse.c"
break;
case 55:
#line 300 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("user-init", yystack.l_mark[-1]); }
#line 2131 "parse.c"
break;
case 56:
#line 301 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("yyterminate", yystack.l_mark[-1]); }
#line 2136 "parse.c"
break;
case 57:
#line 302 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ option_needs_value("tables-file", yystack.l_mark[-1]); }
#line 2141 "parse.c"
break;
case 58:
#line 306 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			scon_stk_ptr = yystack.l_mark[-3];

			/* An <<EOF>> rule is reduced before the scanner has
			 * read its action, so this is the first place that
			 * knows whether the action is '|'.  Like finish_rule(),
			 * a '|' rule has no action text of its own, so it
			 * gets neither the directive nor the opening quote
			 * that the next rule's closing quote would pair with.
			 */
			if ( eof_rule_pending )
				{
				eof_rule_pending = false;

				if ( ! continued_action )
					{
					line_directive_out(NULL, infilename, linenum);
					add_action("[[");
					}
				}
			}
#line 2166 "parse.c"
break;
case 59:
#line 328 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ scon_stk_ptr = yystack.l_mark[-3]; }
#line 2171 "parse.c"
break;
case 61:
#line 333 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			/* Initialize for a parse of one rule. */
			trlcontxt = variable_trail_rule = varlength = false;
			trailcnt = headcnt = rulelen = 0;
			current_state_type = STATE_NORMAL;
			previous_continued_action = continued_action;
			in_rule = true;

			new_rule();
			}
#line 2185 "parse.c"
break;
case 62:
#line 346 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			pat = yystack.l_mark[0];
			finish_rule( pat, variable_trail_rule,
				headcnt, trailcnt , previous_continued_action);

			if ( scon_stk_ptr > 0 )
				{
				for ( i = 1; i <= scon_stk_ptr; ++i )
					scbol[scon_stk[i]] =
						mkbranch( scbol[scon_stk[i]],
								pat );
				}

			else
				{
				/* Add to all non-exclusive start conditions,
				 * including the default (0) start condition.
				 */

				for ( i = 1; i <= lastsc; ++i )
					if ( ! scxclu[i] )
						scbol[i] = mkbranch( scbol[i],
									pat );
				}

			if ( ! bol_needed )
				{
				bol_needed = true;

				if ( env.performance_hint > 1 )
					format_pinpoint_message(
			_("%s operator results in sub-optimal performance"),
			"'^'" );
				}
			}
#line 2224 "parse.c"
break;
case 63:
#line 383 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			pat = yystack.l_mark[0];
			finish_rule( pat, variable_trail_rule,
				headcnt, trailcnt , previous_continued_action);

			if ( scon_stk_ptr > 0 )
				{
				for ( i = 1; i <= scon_stk_ptr; ++i )
					scset[scon_stk[i]] =
						mkbranch( scset[scon_stk[i]],
								pat );
				}

			else
				{
				for ( i = 1; i <= lastsc; ++i )
					if ( ! scxclu[i] )
						scset[i] =
							mkbranch( scset[i],
								pat );
				}
			}
#line 2250 "parse.c"
break;
case 64:
#line 407 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			if ( scon_stk_ptr > 0 )
				build_eof_action();
	
			else
				{
				/* This EOF applies to all start conditions
				 * which don't already have EOF actions.
				 */
				for ( i = 1; i <= lastsc; ++i )
					if ( ! sceof[i] )
						scon_stk[++scon_stk_ptr] = i;

				if ( scon_stk_ptr == 0 )
					format_warn(
			_("all start conditions already have %s rules"),
			"<<EOF>>" );

				else
					build_eof_action();
				}
			}
#line 2276 "parse.c"
break;
case 65:
#line 431 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ synerr( _("syntax error: this is not a valid rule") ); }
#line 2281 "parse.c"
break;
case 66:
#line 435 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ yyval = scon_stk_ptr; }
#line 2286 "parse.c"
break;
case 67:
#line 439 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ yyval = yystack.l_mark[-2]; }
#line 2291 "parse.c"
break;
case 68:
#line 442 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			yyval = scon_stk_ptr;

			for ( i = 1; i <= lastsc; ++i )
				{
				int j;

				for ( j = 1; j <= scon_stk_ptr; ++j )
					if ( scon_stk[j] == i )
						break;

				if ( j > scon_stk_ptr )
					scon_stk[++scon_stk_ptr] = i;
				}
			}
#line 2310 "parse.c"
break;
case 69:
#line 459 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ yyval = scon_stk_ptr; }
#line 2315 "parse.c"
break;
case 72:
#line 467 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ synerr( _("bad start condition list") ); }
#line 2320 "parse.c"
break;
case 73:
#line 471 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			if ( (scnum = sclookup( nmstr )) == 0 )
				format_pinpoint_message(
					_("undeclared start condition %s"),
					nmstr );
			else
				{
				for ( i = 1; i <= scon_stk_ptr; ++i )
					if ( scon_stk[i] == scnum )
						{
						format_warn(
							_("<%s> specified twice"),
							scname[scnum] );
						break;
						}

				if ( i > scon_stk_ptr )
					scon_stk[++scon_stk_ptr] = scnum;
				}
			}
#line 2344 "parse.c"
break;
case 74:
#line 494 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			if ( transchar[lastst[yystack.l_mark[0]]] != SYM_EPSILON )
				/* Provide final transition \now/ so it
				 * will be marked as a trailing context
				 * state.
				 */
				yystack.l_mark[0] = link_machines( yystack.l_mark[0],
						mkstate( SYM_EPSILON ) );

			mark_beginning_as_normal( yystack.l_mark[0] );
			current_state_type = STATE_NORMAL;

			if ( previous_continued_action )
				{
				/* We need to treat this as variable trailing
				 * context so that the backup does not happen
				 * in the action but before the action switch
				 * statement.  If the backup happens in the
				 * action, then the rules "falling into" this
				 * one's action will *also* do the backup,
				 * erroneously.
				 */
				if ( ! varlength || headcnt != 0 )
					format_warn(
		_("trailing context made variable due to preceding '%s' action"),
		"|" );

				/* Mark as variable. */
				varlength = true;
				headcnt = 0;

				}

			if ( ctrl.lex_compat || (varlength && headcnt == 0) )
				{ /* variable trailing context rule */
				/* Mark the first part of the rule as the
				 * accepting "head" part of a trailing
				 * context rule.
				 *
				 * By the way, we didn't do this at the
				 * beginning of this production because back
				 * then current_state_type was set up for a
				 * trail rule, and add_accept() can create
				 * a new state ...
				 */
				add_accept( yystack.l_mark[-1],
					num_rules | YY_TRAILING_HEAD_MASK );
				variable_trail_rule = true;
				}
			
			else
				trailcnt = rulelen;

			yyval = link_machines( yystack.l_mark[-1], yystack.l_mark[0] );
			}
#line 2403 "parse.c"
break;
case 75:
#line 555 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ synerr( _("trailing context used twice") ); }
#line 2408 "parse.c"
break;
case 76:
#line 558 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			headcnt = 0;
			trailcnt = 1;
			rulelen = 1;
			varlength = false;

			current_state_type = STATE_TRAILING_CONTEXT;

			if ( trlcontxt )
				{
				synerr( _("trailing context used twice") );
				yyval = mkstate( SYM_EPSILON );
				}

			else if ( previous_continued_action )
				{
				/* See the comment in the rule for "re2 re"
				 * above.
				 */
				format_warn(
		_("trailing context made variable due to preceding '%s' action"),
		"|" );

				varlength = true;
				}

			if ( ctrl.lex_compat || varlength )
				{
				/* Again, see the comment in the rule for
				 * "re2 re" above.
				 */
				add_accept( yystack.l_mark[-1],
					num_rules | YY_TRAILING_HEAD_MASK );
				variable_trail_rule = true;
				}

			trlcontxt = true;

			eps = mkstate( SYM_EPSILON );
			yyval = link_machines( yystack.l_mark[-1],
				link_machines( eps, mkstate( '\n' ) ) );
			}
#line 2454 "parse.c"
break;
case 77:
#line 602 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			yyval = yystack.l_mark[0];

			if ( trlcontxt )
				{
				if ( ctrl.lex_compat || (varlength && headcnt == 0) )
					/* Both head and trail are
					 * variable-length.
					 */
					variable_trail_rule = true;
				else
					trailcnt = rulelen;
				}
			}
#line 2472 "parse.c"
break;
case 78:
#line 620 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			varlength = true;
			yyval = mkor( yystack.l_mark[-2], yystack.l_mark[0] );
			}
#line 2480 "parse.c"
break;
case 79:
#line 626 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ yyval = yystack.l_mark[0]; }
#line 2485 "parse.c"
break;
case 80:
#line 631 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			/* This rule is written separately so the
			 * reduction will occur before the trailing
			 * series is parsed.
			 */

			if ( trlcontxt )
				synerr( _("trailing context used twice") );
			else
				trlcontxt = true;

			if ( varlength )
				/* We hope the trailing context is
				 * fixed-length.
				 */
				varlength = false;
			else
				headcnt = rulelen;

			rulelen = 0;

			current_state_type = STATE_TRAILING_CONTEXT;
			yyval = yystack.l_mark[-1];
			}
#line 2513 "parse.c"
break;
case 81:
#line 658 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			/* This is where concatenation of adjacent patterns
			 * gets done.
			 */
			yyval = link_machines( yystack.l_mark[-1], yystack.l_mark[0] );
			}
#line 2523 "parse.c"
break;
case 82:
#line 666 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ yyval = yystack.l_mark[0]; }
#line 2528 "parse.c"
break;
case 83:
#line 669 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			varlength = true;

			if ( yystack.l_mark[-3] > yystack.l_mark[-1] || yystack.l_mark[-3] < 0 )
				{
				/* TRANSLATORS: A "repeat range" is a pair of
				   numbers in braces after a pattern, such as
				   {2,5}, that sets how many times the
				   pattern may repeat. */
				synerr( _("invalid repeat range in braces: the first number must not be "
				  "larger than the second, and the second must be at least 1") );
				yyval = yystack.l_mark[-5];
				}
			else
				{
				if ( yystack.l_mark[-3] == 0 )
					{
					if ( yystack.l_mark[-1] <= 0 )
						{
						synerr(
						_("invalid repeat range in braces: the first number must not be "
						  "larger than the second, and the second must be at least 1") );
						yyval = yystack.l_mark[-5];
						}
					else
						yyval = mkopt(
							mkrep( yystack.l_mark[-5], 1, yystack.l_mark[-1] ) );
					}
				else
					yyval = mkrep( yystack.l_mark[-5], yystack.l_mark[-3], yystack.l_mark[-1] );
				}
			}
#line 2564 "parse.c"
break;
case 84:
#line 703 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			varlength = true;

			if ( yystack.l_mark[-2] <= 0 )
				{
				synerr( _("the repeat count in braces must be at least 1") );
				yyval = yystack.l_mark[-4];
				}

			else
				yyval = mkrep( yystack.l_mark[-4], yystack.l_mark[-2], INFINITE_REPEAT );
			}
#line 2580 "parse.c"
break;
case 85:
#line 717 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			/* The series could be something like "(foo)",
			 * in which case we have no idea what its length
			 * is, so we punt here.
			 */
			varlength = true;

			if ( yystack.l_mark[-1] <= 0 )
				{
				  synerr( _("the repeat count in braces must be at least 1")
					  );
				yyval = yystack.l_mark[-3];
				}

			else
				yyval = link_machines( yystack.l_mark[-3],
						copysingl( yystack.l_mark[-3], yystack.l_mark[-1] - 1 ) );
			}
#line 2602 "parse.c"
break;
case 86:
#line 739 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			varlength = true;

			yyval = mkclos( yystack.l_mark[-1] );
			}
#line 2611 "parse.c"
break;
case 87:
#line 746 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			varlength = true;
			yyval = mkposcl( yystack.l_mark[-1] );
			}
#line 2619 "parse.c"
break;
case 88:
#line 752 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			varlength = true;
			yyval = mkopt( yystack.l_mark[-1] );
			}
#line 2627 "parse.c"
break;
case 89:
#line 758 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			varlength = true;

			if ( yystack.l_mark[-3] > yystack.l_mark[-1] || yystack.l_mark[-3] < 0 )
				{
				synerr( _("invalid repeat range in braces: the first number must not be "
				  "larger than the second, and the second must be at least 1") );
				yyval = yystack.l_mark[-5];
				}
			else
				{
				if ( yystack.l_mark[-3] == 0 )
					{
					if ( yystack.l_mark[-1] <= 0 )
						{
						synerr(
						_("invalid repeat range in braces: the first number must not be "
						  "larger than the second, and the second must be at least 1") );
						yyval = yystack.l_mark[-5];
						}
					else
						yyval = mkopt(
							mkrep( yystack.l_mark[-5], 1, yystack.l_mark[-1] ) );
					}
				else
					yyval = mkrep( yystack.l_mark[-5], yystack.l_mark[-3], yystack.l_mark[-1] );
				}
			}
#line 2659 "parse.c"
break;
case 90:
#line 788 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			varlength = true;

			if ( yystack.l_mark[-2] <= 0 )
				{
				synerr( _("the repeat count in braces must be at least 1") );
				yyval = yystack.l_mark[-4];
				}

			else
				yyval = mkrep( yystack.l_mark[-4], yystack.l_mark[-2], INFINITE_REPEAT );
			}
#line 2675 "parse.c"
break;
case 91:
#line 802 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			/* The singleton could be something like "(foo)",
			 * in which case we have no idea what its length
			 * is, so we punt here.
			 */
			varlength = true;

			if ( yystack.l_mark[-1] <= 0 )
				{
				synerr( _("the repeat count in braces must be at least 1") );
				yyval = yystack.l_mark[-3];
				}

			else
				yyval = link_machines( yystack.l_mark[-3],
						copysingl( yystack.l_mark[-3], yystack.l_mark[-1] - 1 ) );
			}
#line 2696 "parse.c"
break;
case 92:
#line 821 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			if ( ! madeany )
				{
				/* Create the '.' character class. */
                    ccldot = cclinit();
                    ccladd( ccldot, '\n' );
                    cclnegate( ccldot );

                    if ( ctrl.useecs )
                        mkeccl( ccltbl + cclmap[ccldot],
                            ccllen[ccldot], nextecm,
                            ecgroup, ctrl.csize, ctrl.csize );

				/* Create the (?s:'.') character class. */
                    cclany = cclinit();
                    cclnegate( cclany );

                    if ( ctrl.useecs )
                        mkeccl( ccltbl + cclmap[cclany],
                            ccllen[cclany], nextecm,
                            ecgroup, ctrl.csize, ctrl.csize );

				madeany = true;
				}

			++rulelen;

            if (sf_dot_all())
                yyval = mkstate( -cclany );
            else
                yyval = mkstate( -ccldot );
			}
#line 2732 "parse.c"
break;
case 93:
#line 855 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
				/* Sort characters for fast searching.
				 */
				qsort( ccltbl + cclmap[yystack.l_mark[0]], (size_t) ccllen[yystack.l_mark[0]], sizeof (*ccltbl), cclcmp );

			if ( ctrl.useecs )
				mkeccl( ccltbl + cclmap[yystack.l_mark[0]], ccllen[yystack.l_mark[0]],
					nextecm, ecgroup, ctrl.csize, ctrl.csize);

			++rulelen;

			if (ccl_has_nl[yystack.l_mark[0]])
				rule_has_nl[num_rules] = true;

			yyval = mkstate( -yystack.l_mark[0] );
			}
#line 2752 "parse.c"
break;
case 94:
#line 873 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			++rulelen;

			if (ccl_has_nl[yystack.l_mark[0]])
				rule_has_nl[num_rules] = true;

			yyval = mkstate( -yystack.l_mark[0] );
			}
#line 2764 "parse.c"
break;
case 95:
#line 883 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ yyval = yystack.l_mark[-1]; }
#line 2769 "parse.c"
break;
case 96:
#line 886 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ yyval = yystack.l_mark[-1]; }
#line 2774 "parse.c"
break;
case 97:
#line 889 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			++rulelen;

			if (yystack.l_mark[0] == nlch)
				rule_has_nl[num_rules] = true;

            if (sf_case_ins() && has_case(yystack.l_mark[0]))
                /* create an alternation, as in (a|A) */
                yyval = mkor (mkstate(yystack.l_mark[0]), mkstate(reverse_case(yystack.l_mark[0])));
            else
                yyval = mkstate( yystack.l_mark[0] );
			}
#line 2790 "parse.c"
break;
case 98:
#line 903 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ yyval = ccl_set_diff  (yystack.l_mark[-2], yystack.l_mark[0]); }
#line 2795 "parse.c"
break;
case 99:
#line 904 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ yyval = ccl_set_union (yystack.l_mark[-2], yystack.l_mark[0]); }
#line 2800 "parse.c"
break;
case 101:
#line 910 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ yyval = yystack.l_mark[-1]; }
#line 2805 "parse.c"
break;
case 102:
#line 913 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			cclnegate( yystack.l_mark[-1] );
			yyval = yystack.l_mark[-1];
			}
#line 2813 "parse.c"
break;
case 103:
#line 920 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{

			if (sf_case_ins())
			  {

			    /* If one end of the range has case and the other
			     * does not, or the cases are different, then we're not
			     * sure what range the user is trying to express.
			     * Examples: [@-z] or [S-t]
			     */
			    if (has_case (yystack.l_mark[-2]) != has_case (yystack.l_mark[0])
				     || (has_case (yystack.l_mark[-2]) && (b_islower (yystack.l_mark[-2]) != b_islower (yystack.l_mark[0])))
				     || (has_case (yystack.l_mark[-2]) && (b_isupper (yystack.l_mark[-2]) != b_isupper (yystack.l_mark[0]))))
			      format_warn3 (
			      _("the character range [%c-%c] is ambiguous in a case-insensitive scanner"),
					    yystack.l_mark[-2], yystack.l_mark[0]);

			    /* If the range spans uppercase characters but not
			     * lowercase (or vice-versa), then should we automatically
			     * include lowercase characters in the range?
			     * Example: [@-_] spans [a-z] but not [A-Z]
			     */
			    else if (!has_case (yystack.l_mark[-2]) && !has_case (yystack.l_mark[0]) && !range_covers_case (yystack.l_mark[-2], yystack.l_mark[0]))
			      format_warn3 (
			      _("the character range [%c-%c] is ambiguous in a case-insensitive scanner"),
					    yystack.l_mark[-2], yystack.l_mark[0]);
			  }

			if ( yystack.l_mark[-2] > yystack.l_mark[0] )
				synerr( _("negative range in character class") );

			else
				{
				for ( i = yystack.l_mark[-2]; i <= yystack.l_mark[0]; ++i )
					ccladd( yystack.l_mark[-3], i );

				/* Keep track if this ccl is staying in
				 * alphabetical order.
				 */
				cclsorted = cclsorted && (yystack.l_mark[-2] > lastchar);
				lastchar = yystack.l_mark[0];

                /* Do it again for upper/lowercase */
                if (sf_case_ins() && has_case(yystack.l_mark[-2]) && has_case(yystack.l_mark[0])){
                    yystack.l_mark[-2] = reverse_case (yystack.l_mark[-2]);
                    yystack.l_mark[0] = reverse_case (yystack.l_mark[0]);
                    
                    for ( i = yystack.l_mark[-2]; i <= yystack.l_mark[0]; ++i )
                        ccladd( yystack.l_mark[-3], i );

                    cclsorted = cclsorted && (yystack.l_mark[-2] > lastchar);
                    lastchar = yystack.l_mark[0];
                }

				}

			yyval = yystack.l_mark[-3];
			}
#line 2875 "parse.c"
break;
case 104:
#line 980 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			ccladd( yystack.l_mark[-1], yystack.l_mark[0] );
			cclsorted = cclsorted && (yystack.l_mark[0] > lastchar);
			lastchar = yystack.l_mark[0];

            /* Do it again for upper/lowercase */
            if (sf_case_ins() && has_case(yystack.l_mark[0])){
                yystack.l_mark[0] = reverse_case (yystack.l_mark[0]);
                ccladd (yystack.l_mark[-1], yystack.l_mark[0]);

                cclsorted = cclsorted && (yystack.l_mark[0] > lastchar);
                lastchar = yystack.l_mark[0];
            }

			yyval = yystack.l_mark[-1];
			}
#line 2895 "parse.c"
break;
case 105:
#line 998 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			/* Too hard to properly maintain cclsorted. */
			cclsorted = false;
			yyval = yystack.l_mark[-1];
			}
#line 2904 "parse.c"
break;
case 106:
#line 1005 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			cclsorted = true;
			lastchar = 0;
			currccl = yyval = cclinit();
			}
#line 2913 "parse.c"
break;
case 107:
#line 1013 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_EXPR(isalnum); }
#line 2918 "parse.c"
break;
case 108:
#line 1014 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_EXPR(isalpha); }
#line 2923 "parse.c"
break;
case 109:
#line 1015 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_EXPR(IS_BLANK); }
#line 2928 "parse.c"
break;
case 110:
#line 1016 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_EXPR(iscntrl); }
#line 2933 "parse.c"
break;
case 111:
#line 1017 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_EXPR(isdigit); }
#line 2938 "parse.c"
break;
case 112:
#line 1018 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_EXPR(isgraph); }
#line 2943 "parse.c"
break;
case 113:
#line 1019 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ 
                          CCL_EXPR(islower);
                          if (sf_case_ins())
                              CCL_EXPR(isupper);
                        }
#line 2952 "parse.c"
break;
case 114:
#line 1024 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_EXPR(isprint); }
#line 2957 "parse.c"
break;
case 115:
#line 1025 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_EXPR(ispunct); }
#line 2962 "parse.c"
break;
case 116:
#line 1026 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_EXPR(isspace); }
#line 2967 "parse.c"
break;
case 117:
#line 1027 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_EXPR(isxdigit); }
#line 2972 "parse.c"
break;
case 118:
#line 1028 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
                    CCL_EXPR(isupper);
                    if (sf_case_ins())
                        CCL_EXPR(islower);
				}
#line 2981 "parse.c"
break;
case 119:
#line 1034 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_NEG_EXPR(isalnum); }
#line 2986 "parse.c"
break;
case 120:
#line 1035 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_NEG_EXPR(isalpha); }
#line 2991 "parse.c"
break;
case 121:
#line 1036 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_NEG_EXPR(IS_BLANK); }
#line 2996 "parse.c"
break;
case 122:
#line 1037 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_NEG_EXPR(iscntrl); }
#line 3001 "parse.c"
break;
case 123:
#line 1038 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_NEG_EXPR(isdigit); }
#line 3006 "parse.c"
break;
case 124:
#line 1039 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_NEG_EXPR(isgraph); }
#line 3011 "parse.c"
break;
case 125:
#line 1040 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_NEG_EXPR(isprint); }
#line 3016 "parse.c"
break;
case 126:
#line 1041 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_NEG_EXPR(ispunct); }
#line 3021 "parse.c"
break;
case 127:
#line 1042 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_NEG_EXPR(isspace); }
#line 3026 "parse.c"
break;
case 128:
#line 1043 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ CCL_NEG_EXPR(isxdigit); }
#line 3031 "parse.c"
break;
case 129:
#line 1044 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ 
				if ( sf_case_ins() )
					lwarn(_("[:^lower:] is ambiguous in a case-insensitive scanner"));
				else
					CCL_NEG_EXPR(islower);
				}
#line 3041 "parse.c"
break;
case 130:
#line 1050 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
				if ( sf_case_ins() )
					lwarn(_("[:^upper:] is ambiguous in a case-insensitive scanner"));
				else
					CCL_NEG_EXPR(isupper);
				}
#line 3051 "parse.c"
break;
case 131:
#line 1059 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{
			if ( yystack.l_mark[0] == nlch )
				rule_has_nl[num_rules] = true;

			++rulelen;

            if (sf_case_ins() && has_case(yystack.l_mark[0]))
                yyval = mkor (mkstate(yystack.l_mark[0]), mkstate(reverse_case(yystack.l_mark[0])));
            else
                yyval = mkstate (yystack.l_mark[0]);

			yyval = link_machines( yystack.l_mark[-1], yyval);
			}
#line 3068 "parse.c"
break;
case 132:
#line 1074 "/net/quasar/src-5/NetBSD/src/external/bsd/flex/dist/src/parse.y"
	{ yyval = mkstate( SYM_EPSILON ); }
#line 3073 "parse.c"
break;
#line 3075 "parse.c"
    default:
        break;
    }
    yystack.s_mark -= yym;
    yystate = *yystack.s_mark;
    yystack.l_mark -= yym;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    yystack.p_mark -= yym;
#endif
    yym = yylhs[yyn];
    if (yystate == 0 && yym == 0)
    {
#if YYDEBUG
        if (yydebug)
        {
            fprintf(stderr, "%s[%d]: after reduction, ", YYDEBUGSTR, yydepth);
#ifdef YYSTYPE_TOSTRING
#if YYBTYACC
            if (!yytrial)
#endif /* YYBTYACC */
                fprintf(stderr, "result is <%s>, ", YYSTYPE_TOSTRING(yystos[YYFINAL], yyval));
#endif
            fprintf(stderr, "shifting from state 0 to final state %d\n", YYFINAL);
        }
#endif
        yystate = YYFINAL;
        *++yystack.s_mark = YYFINAL;
        *++yystack.l_mark = yyval;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
        *++yystack.p_mark = yyloc;
#endif
        if (yychar < 0)
        {
#if YYBTYACC
            do {
            if (yylvp < yylve)
            {
                /* we're currently re-reading tokens */
                yylval = *yylvp++;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                yylloc = *yylpp++;
#endif
                yychar = *yylexp++;
                break;
            }
            if (yyps->save)
            {
                /* in trial mode; save scanner results for future parse attempts */
                if (yylvp == yylvlim)
                {   /* Enlarge lexical value queue */
                    size_t p = (size_t) (yylvp - yylvals);
                    size_t s = (size_t) (yylvlim - yylvals);

                    s += YYLVQUEUEGROWTH;
                    if ((yylexemes = (YYINT *)realloc(yylexemes, s * sizeof(YYINT))) == NULL)
                        goto yyenomem;
                    if ((yylvals   = (YYSTYPE *)realloc(yylvals, s * sizeof(YYSTYPE))) == NULL)
                        goto yyenomem;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                    if ((yylpsns   = (YYLTYPE *)realloc(yylpsns, s * sizeof(YYLTYPE))) == NULL)
                        goto yyenomem;
#endif
                    yylvp   = yylve = yylvals + p;
                    yylvlim = yylvals + s;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                    yylpp   = yylpe = yylpsns + p;
                    yylplim = yylpsns + s;
#endif
                    yylexp  = yylexemes + p;
                }
                *yylexp = (YYINT) YYLEX;
                *yylvp++ = yylval;
                yylve++;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                *yylpp++ = yylloc;
                yylpe++;
#endif
                yychar = *yylexp++;
                break;
            }
            /* normal operation, no conflict encountered */
#endif /* YYBTYACC */
            yychar = YYLEX;
#if YYBTYACC
            } while (0);
#endif /* YYBTYACC */
            if (yychar < 0) yychar = YYEOF;
#if YYDEBUG
            if (yydebug)
            {
                if ((yys = yyname[YYTRANSLATE(yychar)]) == NULL) yys = yyname[YYUNDFTOKEN];
                fprintf(stderr, "%s[%d]: state %d, reading token %d (%s)\n",
                                YYDEBUGSTR, yydepth, YYFINAL, yychar, yys);
            }
#endif
        }
        if (yychar == YYEOF) goto yyaccept;
        goto yyloop;
    }
    if (((yyn = yygindex[yym]) != 0) && (yyn += yystate) >= 0 &&
            yyn <= YYTABLESIZE && yycheck[yyn] == (YYINT) yystate)
        yystate = yytable[yyn];
    else
        yystate = yydgoto[yym];
#if YYDEBUG
    if (yydebug)
    {
        fprintf(stderr, "%s[%d]: after reduction, ", YYDEBUGSTR, yydepth);
#ifdef YYSTYPE_TOSTRING
#if YYBTYACC
        if (!yytrial)
#endif /* YYBTYACC */
            fprintf(stderr, "result is <%s>, ", YYSTYPE_TOSTRING(yystos[yystate], yyval));
#endif
        fprintf(stderr, "shifting from state %d to state %d\n", *yystack.s_mark, yystate);
    }
#endif
    if (yystack.s_mark >= yystack.s_last && yygrowstack(&yystack) == YYENOMEM) goto yyoverflow;
    *++yystack.s_mark = (YYINT) yystate;
    *++yystack.l_mark = yyval;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    *++yystack.p_mark = yyloc;
#endif
    goto yyloop;
#if YYBTYACC

    /* Reduction declares that this path is valid. Set yypath and do a full parse */
yyvalid:
    if (yypath) YYABORT;
    while (yyps->save)
    {
        YYParseState *save = yyps->save;
        yyps->save = save->save;
        save->save = yypath;
        yypath = save;
    }
#if YYDEBUG
    if (yydebug)
        fprintf(stderr, "%s[%d]: state %d, CONFLICT trial successful, backtracking to state %d, %d tokens\n",
                        YYDEBUGSTR, yydepth, yystate, yypath->state, (int)(yylvp - yylvals - yypath->lexeme));
#endif
    if (yyerrctx)
    {
        yyFreeState(yyerrctx);
        yyerrctx = NULL;
    }
    yylvp          = yylvals + yypath->lexeme;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    yylpp          = yylpsns + yypath->lexeme;
#endif
    yylexp         = yylexemes + yypath->lexeme;
    yychar         = YYEMPTY;
    yystack.s_mark = yystack.s_base + (yypath->yystack.s_mark - yypath->yystack.s_base);
    memcpy (yystack.s_base, yypath->yystack.s_base, (size_t) (yystack.s_mark - yystack.s_base + 1) * sizeof(YYINT));
    yystack.l_mark = yystack.l_base + (yypath->yystack.l_mark - yypath->yystack.l_base);
    memcpy (yystack.l_base, yypath->yystack.l_base, (size_t) (yystack.l_mark - yystack.l_base + 1) * sizeof(YYSTYPE));
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    yystack.p_mark = yystack.p_base + (yypath->yystack.p_mark - yypath->yystack.p_base);
    memcpy (yystack.p_base, yypath->yystack.p_base, (size_t) (yystack.p_mark - yystack.p_base + 1) * sizeof(YYLTYPE));
#endif
    yystate        = yypath->state;
    goto yyloop;
#endif /* YYBTYACC */

yyoverflow:
    YYERROR_CALL("yacc stack overflow");
#if YYBTYACC
    goto yyabort_nomem;
yyenomem:
    YYERROR_CALL("memory exhausted");
yyabort_nomem:
#endif /* YYBTYACC */
    yyresult = 2;
    goto yyreturn;

yyabort:
    yyresult = 1;
    goto yyreturn;

yyaccept:
#if YYBTYACC
    if (yyps->save) goto yyvalid;
#endif /* YYBTYACC */
    yyresult = 0;

yyreturn:
#if defined(YYDESTRUCT_CALL)
    if (yychar != YYEOF && yychar != YYEMPTY)
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
        YYDESTRUCT_CALL("cleanup: discarding token", yychar, &yylval, &yylloc);
#else
        YYDESTRUCT_CALL("cleanup: discarding token", yychar, &yylval);
#endif /* defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED) */

    {
        YYSTYPE *pv;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
        YYLTYPE *pp;

        for (pv = yystack.l_base, pp = yystack.p_base; pv <= yystack.l_mark; ++pv, ++pp)
             YYDESTRUCT_CALL("cleanup: discarding state",
                             yystos[*(yystack.s_base + (pv - yystack.l_base))], pv, pp);
#else
        for (pv = yystack.l_base; pv <= yystack.l_mark; ++pv)
             YYDESTRUCT_CALL("cleanup: discarding state",
                             yystos[*(yystack.s_base + (pv - yystack.l_base))], pv);
#endif /* defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED) */
    }
#endif /* defined(YYDESTRUCT_CALL) */

#if YYBTYACC
    if (yyerrctx)
    {
        yyFreeState(yyerrctx);
        yyerrctx = NULL;
    }
    while (yyps)
    {
        YYParseState *save = yyps;
        yyps = save->save;
        save->save = NULL;
        yyFreeState(save);
    }
    while (yypath)
    {
        YYParseState *save = yypath;
        yypath = save->save;
        save->save = NULL;
        yyFreeState(save);
    }
#endif /* YYBTYACC */
    yyfreestack(&yystack);
    return (yyresult);
}
