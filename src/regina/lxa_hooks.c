/*
 * lxa_hooks.c - the ARexx personality of Regina in lxa (Phase 250).
 *
 * Called from the LXA_AMIGA patches in Regina's sources (see README.lxa):
 * ARexx error numbers and messages, the ARexx set of built-in functions,
 * SHOW('P'|'L'|'C'), PARSE SOURCE, OPTIONS RESULTS/FAILAT/PROMPT, the
 * ARexx search for external programs and the RC/condition/trace handling
 * of host commands.  The AmigaOS side is sys/System/ARexx.c.
 *
 * This file is part of lxa, not of Regina.
 * Copyright (C) 2026 by G. Bartsch. Licensed under the MIT License.
 */
#include "rexx.h"
#include "rxiface.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <setjmp.h>
#include "lxa_arexx.h"
#include "../../sys/Rexxc/rexx_errtext.h"

int lxa_arexx_errcode = 0;
static int forced_code = -2;

void lxa_arexx_raise( int code )
{
   forced_code = code;
   exiterror( ERR_SYSTEM_FAILURE, 0 );
}

/* ---- error numbers ---------------------------------------------------- */

static int is_operator( char c )
{
   return strchr( "+-*/%|&=<>\\^~(,", c ) != NULL;
}

/* Regina reports both "x = (" and "x = (1" as error 36, "x = 1 +" and
 * "x = 1)" as 64.1; ARexx distinguishes an incomplete expression (41)
 * from unbalanced parentheses (42) - decide from the source line */
static int expression_error( int lineno )
{
   int len, i, depth = 0;
   char q = 0, last = 0;
   const char *s = lxa_ax_line( lineno, &len );

   if ( !s )
      return 41;
   for ( i = 0; i < len; i++ )
   {
      char c = s[i];
      if ( q )
      {
         if ( c == q )
            q = 0;
      }
      else if ( c == '\'' || c == '"' )
         q = c;
      else if ( c == '(' )
         depth++;
      else if ( c == ')' )
         depth--;
      if ( c != ' ' && c != '\t' && c != ';' )
         last = c;
   }
   if ( last && is_operator( last ) )
      return 41;
   return depth != 0 ? 42 : 41;
}

static int first_word_is( int lineno, const char *word )
{
   int len, i = 0, n = strlen( word );
   const char *s = lxa_ax_line( lineno, &len );

   if ( !s )
      return 0;
   while ( i < len && ( s[i] == ' ' || s[i] == '\t' ) )
      i++;
   if ( len - i < n )
      return 0;
   for ( ; *word; word++, i++ )
      if ( ( s[i] | 0x20 ) != *word )
         return 0;
   return i >= len || s[i] == ' ' || s[i] == ';';
}

int lxa_arexx_error_code( int errorno, int sub, int lineno )
{
   if ( forced_code >= -1 )
   {
      int code = forced_code;
      forced_code = -2;
      return code;
   }
   switch ( errorno )
   {
      case ERR_PROG_UNREADABLE:           return 1;   /* 3 */
      case ERR_PROG_INTERRUPT:            return 2;   /* 4 */
      case ERR_STORAGE_EXHAUSTED:         return 3;   /* 5 */
      case ERR_UNMATCHED_QUOTE:           return sub == 1 ? 6 : 5;
      case ERR_WHEN_EXPECTED:             return 25;  /* 7: lxa_prep.c finds 23 */
      case ERR_THEN_UNEXPECTED:           return sub == 1 ? 20 : 21;
      case ERR_WHEN_UNEXPECTED:           return sub == 1 ? 20 : 21;
      case ERR_UNMATCHED_END:             return 26;  /* 10 */
      case ERR_FULL_CTRL_STACK:           return 43;  /* 11 */
      case ERR_TOO_LONG_LINE:             return 9;   /* 12 */
      case ERR_INVALID_CHAR:              return 8;   /* 13 */
      case ERR_INCOMPLETE_STRUCT:         return sub <= 2 ? 26 : 29;
      case ERR_INVALID_HEX_CONST:         return 8;   /* 15 */
      case ERR_UNEXISTENT_LABEL:          return 30;  /* 16 */
      case ERR_UNEXPECTED_PROC:           return 19;  /* 17 */
      case ERR_THEN_EXPECTED:             return 24;  /* 18 */
      case ERR_STRING_EXPECTED:           return 32;  /* 19 */
      case ERR_SYMBOL_EXPECTED:           return first_word_is( lineno, "parse" ) ? 37 : 31;
      case ERR_EXTRA_DATA:                return 35;  /* 21 */
      case 22:                            return 8;   /* invalid character string */
      case ERR_INVALID_TRACE:             return 33;  /* 24 */
      case ERR_INV_SUBKEYWORD:            return 34;  /* 25 */
      case ERR_INVALID_INTEGER:           /* 26: the count of a DO, a power */
         return sub == 2 || sub == 3 ? 47 : sub == 8 ? 48 : 44;
      case ERR_INVALID_DO_SYNTAX:         return 28;  /* 27 */
      case ERR_INVALID_LEAVE:             return 22;  /* 28 */
      case ERR_ENVIRON_TOO_LONG:          return 9;   /* 29 */
      case ERR_TOO_LONG_STRING:           return 9;   /* 30 */
      case ERR_INVALID_START:             return 40;  /* 31 */
      case ERR_INVALID_RESULT:            return 44;  /* 33 */
      case ERR_UNLOGICAL_VALUE:           return 46;  /* 34 */
      case ERR_INVALID_EXPRESSION:        return 41;  /* 35 */
      case ERR_UNMATCHED_PARAN:           return expression_error( lineno );
      case ERR_UNEXPECTED_PARAN:          return 42;  /* 37 */
      case ERR_INVALID_TEMPLATE:          return sub == 3 ? 34 : 37;  /* 38 */
      case ERR_INCORRECT_CALL:
         if ( sub == 1 )
            return 12;
         return ( sub >= 3 && sub <= 5 ) ? 17 : 18;
      case ERR_BAD_ARITHMETIC:            /* 41: TO, BY and start of a DO */
         return lxa_arexx_do_limits ? 44 : 47;
      case ERR_ARITH_OVERFLOW:            return sub == 3 ? 48 : -1;
      case ERR_ROUTINE_NOT_FOUND:         return 15;  /* 43 */
      case ERR_NO_DATA_RETURNED:          return 16;  /* 44 */
      case ERR_DATA_NOT_SPEC:             return 16;  /* 45 */
      case ERR_INVALID_STEM:              return 40;  /* 32 */
      case ERR_STACK_OVERFLOW:            return 43;  /* 39 */
      case ERR_RESERVED_SYMBOL:           return 31;  /* 50 */
      case ERR_UNQUOTED_FUNC_STOP:        return 15;  /* 51 */
      case ERR_INVALID_OPTION:            return 18;  /* 53 */
      case ERR_INVALID_STEM_OPTION:       return 18;  /* 54 */
      case ERR_YACC_SYNTAX:               return expression_error( lineno );
      default:
         break;
   }
   return 0;
}

void lxa_arexx_report( int code, int lineno, int signtype )
{
   lxa_arexx_errcode = code;
   if ( code < 0 )
      return;
   fflush( stdout );
   fprintf( stdout, "+++ Error %d in line %d: %s\n", code, lineno,
            lxa_rexx_error_text( code ) );
   /* and every caller on the way out */
   {
      tsd_t *TSD = __regina_get_tsd();
      sysinfobox *sys = TSD->systeminfo;
      int i;

      /* the error goes on in the clause that made the call, where a
       * SIGNAL ON SYNTAX of that level may catch it */
      while ( TSD->currlevel->prev && sys->cstackcnt > 0 )
      {
         treenode *n = sys->callstack[sys->cstackcnt - 1];
         proclevel prev = TSD->currlevel->prev;

         sys->cstackcnt--;
         if ( !n )
            continue;                           /* a DO */
         removelevel( TSD, TSD->currlevel );
         TSD->currlevel = prev;
         prev->next = NULL;
         TSD->trace_stat = prev->tracestat;
         TSD->currentnode = n;
         fflush( stdout );
         lxa_arexx_conditions( TSD, -1 );
         condition_hook( TSD, signtype, code, 0, n->lineno,
                         Str_creTSD( lxa_rexx_error_text( code ) ), NULL );
         lxa_arexx_conditions( TSD, 1 );
         fprintf( stdout, "+++ Error %d in line %d: %s\n", code, n->lineno,
                  lxa_rexx_error_text( code ) );
      }
      for ( ; sys; sys = sys->previous )
         for ( i = sys->cstackcnt - 1; i >= 0; i-- )
            if ( sys->callstack[i] )
               fprintf( stdout, "+++ Error %d in line %d: %s\n", code,
                        sys->callstack[i]->lineno, lxa_rexx_error_text( code ) );
   }
   fflush( stdout );
}

/* ---- loading programs --------------------------------------------------- */

static lxa_program *programs;           /* everything but INTERPRET strings */
int lxa_arexx_do_limits;                /* evaluating TO or BY */
int lxa_arexx_err_line;
unsigned long lxa_arexx_clauses;
static int trying, failed, failed_code, failed_line;

/* the prepared program that is running */
const lxa_program *lxa_arexx_program( const tsd_t *TSD )
{
   const lxa_program *pr;

   for ( pr = programs; pr; pr = pr->next )
      if ( pr->loaded && ( (streng *) pr->loaded )->value == TSD->systeminfo->tree.incore_source )
         return pr;
   return NULL;
}

/* called by exiterror(): while a program is loaded the error goes back to
 * lxa_arexx_fetch(), which puts it into the clause */
void lxa_arexx_parse_error( tsd_t *TSD, int errorno, int sub )
{
   if ( !trying || !TSD->in_protected || errorno == ERR_STORAGE_EXHAUSTED )
      return;
   failed = 1;
   failed_line = parser_data.tline;
   failed_code = lxa_arexx_error_code( errorno, sub, failed_line );
   longjmp( TSD->protect_return, 1 );
}

int lxa_arexx_parse_failed( void )
{
   return failed;
}

static int try_fetch( tsd_t *TSD, lxa_program *pr, internal_parser_type *result )
{
   streng *str = Str_ncre_TSD( TSD, pr->text, pr->text_len );

   failed = 0;
   trying = 1;
   fetch_string( TSD, str, result );
   trying = 0;
   if ( result->result == 0 && !failed )
   {
      pr->loaded = str;                 /* the tree points into it */
      return 0;
   }
   Free_stringTSD( str );
   if ( !failed )
   {
      failed_line = result->tline;
      failed_code = lxa_arexx_error_code( ERR_YACC_SYNTAX, 1, failed_line );
   }
   return 1;
}

static void fetch_failed( tsd_t *TSD, int code, int line )
{
   parser_data.tline = line;
   lxa_arexx_raise( code );
}

/* parse the program; a clause Regina rejects becomes one that raises the
 * error when it is reached */
static void fetch_program( tsd_t *TSD, lxa_program *pr, internal_parser_type *result )
{
   int code = lxa_prep( pr ), i = 0, tries = 40;
   int line0, code0;

   if ( code )
      fetch_failed( TSD, code, pr->error_line );
   failed = 0;
   if ( !try_fetch( TSD, pr, result ) )
      return;
   line0 = failed_line;
   code0 = failed_code;
   for ( i = 0; i < pr->nclauses && tries > 0; i++ )
   {
      lxa_clause *cl = &pr->clauses[i];
      if ( cl->line < line0 || cl->forced )
         continue;
      if ( cl->line > line0 + 1 )
         break;
      cl->forced = code0 > 0 ? code0 : 41;
      tries--;
      if ( ( code = lxa_prep( pr ) ) != 0 )
         fetch_failed( TSD, code, pr->error_line );
      if ( !try_fetch( TSD, pr, result ) )
         return;
      if ( failed_line == line0 && failed_code == code0 )
      {
         cl = &pr->clauses[i];
         cl->forced = 0;                /* not this one */
      }
      else
      {
         line0 = failed_line;           /* the next error */
         code0 = failed_code;
         i = -1;
      }
   }
   failed = 0;
   fetch_failed( TSD, code0, line0 );
}

static lxa_program *new_program( const char *s, long len )
{
   lxa_program *pr = calloc( 1, sizeof( *pr ) );
   char *copy = malloc( len + 1 );

   if ( !pr || !copy )
      lxa_arexx_raise( 3 );
   memcpy( copy, s, len );
   copy[len] = 0;
   pr->source = copy;
   pr->source_len = len;
   return pr;
}

void lxa_arexx_fetch( tsd_t *TSD, const char *s, long len, internal_parser_type *result )
{
   lxa_program *pr = new_program( s, len );

   pr->next = programs;
   programs = pr;
   fetch_program( TSD, pr, result );
}

void lxa_arexx_fetch_file( tsd_t *TSD, FILE *fp, internal_parser_type *result )
{
   long size;
   char *buf;

   fseek( fp, 0, SEEK_END );
   size = ftell( fp );
   fseek( fp, 0, SEEK_SET );
   buf = malloc( size > 0 ? size + 1 : 1 );
   if ( !buf )
      lxa_arexx_raise( 3 );
   size = fread( buf, 1, size > 0 ? size : 0, fp );
   lxa_arexx_fetch( TSD, buf, size, result );
   free( buf );
}

/* returns the string the parsed tree refers to; frees <string> */
streng *lxa_arexx_fetch_interpret( tsd_t *TSD, streng *string, internal_parser_type *result )
{
   lxa_program *pr = new_program( string->value, string->len );
   streng *text;

   Free_stringTSD( string );
   pr->interpret = 1;
   fetch_program( TSD, pr, result );
   text = pr->loaded;
   free( (char *) pr->source );
   free( pr->text );
   free( pr->clauses );
   free( pr );
   return text;
}

/* ---- TRACE ---------------------------------------------------------------- */

#define SHOW_MAX 54

/* the nesting of a clause: its own and that of every caller */
static int trace_depth( const tsd_t *TSD, const lxa_program *pr, const lxa_clause *cl )
{
   int i, d = cl ? cl->depth : 0;

   for ( i = 0; i < TSD->systeminfo->cstackcnt; i++ )
   {
      const treenode *n = TSD->systeminfo->callstack[i];
      const lxa_clause *c;
      if ( n && ( c = lxa_prep_find( pr, n->lineno, n->charnr ) ) != NULL )
         d += c->depth + 1;
   }
   return d;
}

static int last_extra;                  /* a later round of a DO */

/* "  7 *-* clause;" ; 0 when there is nothing to show */
static int show_clause( const tsd_t *TSD, const treenode *n, int extra, char *buf )
{
   const lxa_program *pr = lxa_arexx_program( TSD );
   const lxa_clause *cl;
   int len, d;

   if ( !pr || !( cl = lxa_prep_find( pr, n->lineno, n->charnr ) ) )
      return 0;
   last_extra = extra && n->type == X_DO;
   d = trace_depth( TSD, pr, cl ) + extra;
   len = sprintf( buf, "%*s%3d *-* ", ( d > 40 ? 40 : d ) * 2, "", cl->line );
   return len + lxa_prep_show( pr, cl, buf + len, SHOW_MAX );
}

void lxa_arexx_traceline( tsd_t *TSD, const treenode *n, char tch, int offset,
                          void (*out)( tsd_t *, const streng * ) )
{
   char buf[SHOW_MAX + 120];
   streng *msg;
   int len;

   if ( tch == 'L' && n->type != X_LABEL )
      return;
   if ( tch == 'C' && n->type != X_COMMAND && !( n->type == X_ADDR_N && n->p[0] ) )
      return;
   if ( !strchr( "IRALCS", tch ) )
      return;
   /* the second and later rounds of a DO are inside it */
   if ( offset < 0 )
      offset = n->type == X_DO;
   len = show_clause( TSD, n, offset, buf );
   if ( !len )
      return;
   msg = Str_ncre_TSD( TSD, buf, len );
   out( TSD, msg );
   Free_stringTSD( msg );
}

int lxa_arexx_parse_numeric( tsd_t *TSD )
{
   char buf[SHOW_MAX + 120], *s;
   const lxa_program *pr = lxa_arexx_program( TSD );
   const treenode *n = TSD->currentnode;
   const lxa_clause *cl = pr && n ? lxa_prep_find( pr, n->lineno, n->charnr ) : NULL;

   if ( !cl || !lxa_prep_show( pr, cl, buf, SHOW_MAX ) )
      return 0;
   for ( s = buf; *s; s++ )
      if ( !strncasecmp( s, "PARSE ", 6 ) )
      {
         s += 6;
         if ( !strncasecmp( s, "UPPER ", 6 ) )
            s += 6;
         return !strncasecmp( s, "NUMERIC", 7 );
      }
   return 0;
}

void lxa_arexx_tracevalue( tsd_t *TSD, const char *s, int slen, char type,
                           void (*out)( tsd_t *, const streng * ) )
{
   char buf[SHOW_MAX + 120];
   streng *msg;
   const lxa_program *pr = lxa_arexx_program( TSD );
   const treenode *n = TSD->currentnode;
   const lxa_clause *cl;
   int len, d, cut = slen > SHOW_MAX;

   if ( !pr || !n )
      return;
   cl = lxa_prep_find( pr, n->lineno, n->charnr );
   if ( cl && cl->forced )                      /* only its error shows */
      return;
   if ( type == '=' || type == '!' )
      type = '>';
   if ( TSD->trace_stat != 'I' && type != '>' && type != '.' )
      return;
   d = trace_depth( TSD, pr, cl ) +
       ( last_extra && n->type == X_DO );
   len = sprintf( buf, "%*s      >%c> \"", ( d > 40 ? 40 : d ) * 2, "", type );
   memcpy( buf + len, s, cut ? SHOW_MAX : slen );
   len += cut ? SHOW_MAX : slen;
   len += sprintf( buf + len, cut ? "...\"" : "\"" );
   msg = Str_ncre_TSD( TSD, buf, len );
   out( TSD, msg );
   Free_stringTSD( msg );
}

void lxa_arexx_tracevalue_bool( tsd_t *TSD, int value )
{
   streng *s;

   if ( TSD->trace_stat != 'R' && TSD->trace_stat != 'I' )
      return;
   s = int_to_streng( TSD, value != 0 );
   tracevalue( TSD, s, '>' );
   Free_stringTSD( s );
}

void lxa_arexx_trace_command( tsd_t *TSD, const streng *cmd )
{
   tracevalue( TSD, cmd, '!' );
}

/* A constant, variable or function call alone: TRACE I has shown its value
 * and does not repeat it as a result */
int lxa_arexx_is_term( const tsd_t *TSD, const treenode *n )
{
   if ( TSD->trace_stat != 'I' || !n )
      return 0;
   switch ( n->type )
   {
      case X_SIM_SYMBOL: case X_CON_SYMBOL: case X_STRING: case X_EX_FUNC:
      case X_IN_FUNC: case X_IS_INTERNAL: case X_IS_BUILTIN: case X_IS_EXTERNAL:
      case X_HEAD_SYMBOL: case X_STEM_SYMBOL:
         return 1;
   }
   return 0;
}

/* a number a DO works with */
void lxa_arexx_trace_number( tsd_t *TSD, const num_descr *num )
{
   if ( TSD->trace_stat == 'R' || TSD->trace_stat == 'I' )
      tracenumber( TSD, num, '>' );
}

/* ---- built-in functions ------------------------------------------------ */

static const char *const arexx_bifs[] =
{
   "ABBREV", "ABS", "ADDRESS", "ARG", "B2C", "BITAND", "BITCHG", "BITCLR",
   "BITCOMP", "BITOR", "BITSET", "BITTST", "BITXOR", "C2B", "C2D", "C2X",
   "CENTER", "CENTRE", "CLOSE", "COMPARE", "COMPRESS", "COPIES", "D2C",
   "D2X", "DATATYPE", "DATE", "DELSTR", "DELWORD", "DIGITS", "EOF",
   "ERRORTEXT", "EXISTS", "EXPORT", "FIND", "FORM", "FREESPACE", "FUZZ",
   "GETSPACE", "HASH", "IMPORT", "INDEX", "INSERT", "LASTPOS", "LEFT",
   "LENGTH", "LINES", "MAX", "MIN", "OPEN", "OVERLAY", "POS", "RANDOM",
   "RANDU", "READCH", "READLN", "REVERSE", "RIGHT", "SEEK", "SHOW", "SIGN",
   "SOURCELINE", "SPACE", "STORAGE", "STRIP", "SUBSTR", "SUBWORD", "SYMBOL",
   "TIME", "TRACE", "TRANSLATE", "TRIM", "TRUNC", "UPPER", "VALUE",
   "VERIFY", "WORD", "WORDINDEX", "WORDLENGTH", "WORDS", "WRITECH",
   "WRITELN", "X2C", "X2D", "XRANGE", NULL
};

int lxa_arexx_bif( const char *name, int len )
{
   int i;

   for ( i = 0; arexx_bifs[i]; i++ )
      if ( (int) strlen( arexx_bifs[i] ) == len && memcmp( arexx_bifs[i], name, len ) == 0 )
         return 1;
   return 0;
}

/* ---- SHOW, PARSE SOURCE, OPTIONS --------------------------------------- */

streng *lxa_arexx_show( tsd_t *TSD, char opt, const streng *name, const streng *sep )
{
   char *list;
   streng *retval;

   if ( name )
      return int_to_streng( TSD, lxa_ax_show( opt, name->value, name->len ) );
   list = lxa_ax_show_list( opt, sep->value, sep->len );
   if ( !list )
      return nullstringptr();
   retval = Str_cre_TSD( TSD, list );
   free( list );
   return retval;
}

streng *lxa_arexx_source( tsd_t *TSD, const char *invoked )
{
   streng *file = TSD->systeminfo->input_file;
   const char *tail = lxa_ax_source( file ? file->value : NULL, file ? file->len : 0 );
   streng *retval = Str_makeTSD( strlen( invoked ) + strlen( tail ) + 2 );

   retval->len = 0;
   Str_catstrTSD( retval, invoked );
   Str_catstrTSD( retval, " " );
   Str_catstrTSD( retval, tail );
   return retval;
}

static int word_eq( const char *s, int len, const char *w )
{
   int i;

   if ( (int) strlen( w ) != len )
      return 0;
   for ( i = 0; i < len; i++ )
      if ( rx_toupper( s[i] ) != w[i] )
         return 0;
   return 1;
}

void lxa_arexx_options( tsd_t *TSD, streng *opts )
{
   const char *s = opts->value;
   int len = opts->len, i = 0, w0, w1, no = 0;

   while ( i < len && rx_isspace( s[i] ) )
      i++;
   if ( i >= len )
   {
      lxa_ax_reset_options();
      Free_stringTSD( opts );
      return;
   }
   w0 = i;
   while ( i < len && !rx_isspace( s[i] ) )
      i++;
   w1 = i;
   if ( word_eq( s + w0, w1 - w0, "NO" ) )
   {
      no = 1;
      while ( i < len && rx_isspace( s[i] ) )
         i++;
      w0 = i;
      while ( i < len && !rx_isspace( s[i] ) )
         i++;
      w1 = i;
   }
   while ( i < len && rx_isspace( s[i] ) )
      i++;

   if ( word_eq( s + w0, w1 - w0, "RESULTS" ) )
   {
      if ( i < len )
         lxa_arexx_raise( 35 );
      lxa_ax_set_results( !no );
   }
   else if ( word_eq( s + w0, w1 - w0, "FAILAT" ) )
   {
      /* the clause is not NUL-terminated */
      char buf[16];
      int n = len - i < (int) sizeof( buf ) - 1 ? len - i : (int) sizeof( buf ) - 1;
      memcpy( buf, s + i, n );
      buf[n] = '\0';
      if ( !no && !n )
         lxa_arexx_raise( 45 );
      if ( !no && !rx_isdigit( buf[0] ) )
         lxa_arexx_raise( 47 );
      lxa_ax_set_failat( atol( buf ) );
   }
   else if ( word_eq( s + w0, w1 - w0, "PROMPT" ) )
      lxa_ax_set_prompt( s + i, len - i );
   else if ( word_eq( s + w0, w1 - w0, "CACHE" ) )
      ;  /* no program cache to switch */
   else
   {
      lxa_arexx_raise( 35 );
      return;
   }
   Free_stringTSD( opts );
}

/* ---- external programs -------------------------------------------------- */

streng *lxa_arexx_find_routine( const tsd_t *TSD, const char *inname, FILE **fp )
{
   char buf[512];

   *fp = NULL;
   if ( !lxa_ax_locate( inname, strlen( inname ), buf, sizeof( buf ) ) )
      return NULL;
   *fp = fopen( buf, "rb" );
   if ( *fp == NULL )
      return NULL;
   return Str_crestrTSD( buf );
}

/* ---- host commands ------------------------------------------------------ */

/* After a host command: RC is the host's return code.  A code at or
 * above OPTIONS FAILAT is a FAILURE (an ERROR when only ERROR is
 * trapped), any other non-zero code an ERROR.  An untrapped failure is
 * traced at TRACE NORMAL, any error at TRACE ERROR and above:
 *   "  1 *-* 'FAIL';"  "+++ Command returned 10" */
void lxa_arexx_command_done( tsd_t *TSD, const streng *cmd, int rc_code,
                             const streng *rc_value, cnodeptr thisptr )
{
   trap *traps;
   int type, trace;
   char t = TSD->trace_stat;
   long rc;

   set_reserved_value( TSD, POOL0_RC, rc_value ? Str_dupTSD( rc_value ) : NULL,
                       0, rc_value ? VFLAG_STR : VFLAG_NUM );
   if ( !rc_code )
      return;
   /* a streng has a length and no terminating NUL: parse only its
    * characters ("10" followed by a stale "5" read as 105) */
   rc = 0;
   if ( rc_value )
   {
      int i = 0, neg = 0;
      while ( i < rc_value->len && rc_value->value[i] == ' ' )
         i++;
      if ( i < rc_value->len && ( rc_value->value[i] == '-' || rc_value->value[i] == '+' ) )
         neg = rc_value->value[i++] == '-';
      for ( ; i < rc_value->len && rc_value->value[i] >= '0' && rc_value->value[i] <= '9'; i++ )
         rc = rc * 10 + ( rc_value->value[i] - '0' );
      if ( neg )
         rc = -rc;
   }
   traps = gettraps( TSD, TSD->currlevel );
   type = ( rc_code == RXFLAG_FAILURE ) ? SIGNAL_FAILURE : SIGNAL_ERROR;
   if ( type == SIGNAL_FAILURE && !traps[SIGNAL_FAILURE].on_off )
      type = SIGNAL_ERROR;
   if ( traps[type].on_off )
   {
      condition_hook( TSD, type, (int) rc, 0, thisptr->lineno, Str_dupTSD( cmd ), NULL );
      return;
   }

   trace = ( t == 'E' || t == 'A' || t == 'C' || t == 'R' || t == 'I' || t == 'L' )
        || ( rc_code == RXFLAG_FAILURE && ( t == 'N' || t == 'F' ) );
   if ( trace && thisptr->charnr >= 0 && thisptr->lineno >= 0 )
   {
      char line[SHOW_MAX + 120];

      fflush( stdout );
      if ( show_clause( TSD, thisptr, 0, line ) )
         fprintf( stdout, "%s\n", line );
      fprintf( stdout, "+++ Command returned %ld\n", rc );
      fflush( stdout );
   }
}

/* once per clause: HI or Ctrl-C raise HALT; TS starts interactive tracing
 * (TRACE ?R), TE ends it (as on ARexx: the global tracing flag) */
void lxa_arexx_poll( tsd_t *TSD )
{
   int ev = lxa_ax_poll();
   const trap *traps = TSD->currlevel->traps;

   /* SIGNAL ON BREAK_C ... BREAK_F: the signals Ctrl-C to Ctrl-F */
   if ( traps )
   {
      int i, mask = 0;
      for ( i = 0; i < 4; i++ )
         if ( traps[SIGNAL_BREAK_C + i].on_off )
            mask |= 1 << i;
      if ( mask && ( mask = lxa_ax_breaks( mask ) ) != 0 )
         for ( i = 0; i < 4; i++ )
            if ( mask & 1 << i )
               condition_hook( TSD, SIGNAL_BREAK_C + i, 0, 0, -1, NULL, NULL );
   }
   if ( ev & LXA_AX_HALT )
      TSD->HaltRaised = 2; /* signals_names[2]: SIGINT */
   if ( ( ev & LXA_AX_TRACE_ON ) && !TSD->systeminfo->interactive )
   {
      set_trace_char( TSD, 'R' );
      set_trace_char( TSD, '?' );
   }
   if ( ( ev & LXA_AX_TRACE_OFF ) && TSD->systeminfo->interactive )
      set_trace_char( TSD, 'O' );
}
