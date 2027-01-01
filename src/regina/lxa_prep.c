/*
 * lxa_prep.c - clause preparation for ARexx programs.
 *
 * ARexx looks at a clause when it gets there; Regina parses the whole
 * program first.  A program with a stray END after its EXIT, a missing
 * END, or an unbalanced parenthesis in a branch that never runs works on
 * ARexx.  lxa_prep() therefore reads the program clause by clause, as
 * ARexx does, and hands Regina a text it accepts:
 *
 *  - a clause ARexx rejects becomes a call that raises ARexx's error when
 *    it is reached (LXA.ERR, lxa_bifs.c), with the block structure kept
 *    balanced;
 *  - ARexx instructions Regina does not have are written in its terms
 *    (BREAK, ECHO, SHELL, DO FOR n, PARSE NUMERIC, SIGNAL ON BREAK_C);
 *  - strings that go on over several lines are joined.
 *
 * Clauses that need no change are copied as they are, and every clause
 * keeps its line number.  The clause table maps Regina's positions back
 * to the source for TRACE and SOURCELINE().
 *
 * This file is part of lxa, not of Regina.
 * Copyright (C) 2026 by G. Bartsch. Licensed under the MIT License.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "lxa_prep.h"

enum { T_SYM, T_STR, T_OP, T_LP, T_RP, T_COMMA, T_COLON, T_BAD };

typedef struct {
   long start, end;     /* source offsets */
   short type;
   short blank;         /* blank, comment or continuation before it */
   char op[4];          /* T_OP: the operator without blanks */
} token;

/* an open structure; the IF_... and WHEN states wait for a statement */
enum { S_DO, S_SELECT, S_THEN, S_DONE, S_ELSE, S_WHEN };

typedef struct {
   short type;
   short simple;        /* S_DO: neither repetition nor condition */
   short whens, other;  /* S_SELECT: WHENs seen, OTHERWISE seen */
   long outpos;         /* S_DO: output offset behind "do" */
   long name, namelen;  /* S_DO: the control variable */
   int clause;          /* the clause that opened it */
} block;

#define MAX_NEST 256

typedef struct {
   const char *s;
   long n, p;
   long line;
   char *out;
   long len, max;
   token *t;
   int nt, maxt;
   block b[MAX_NEST];
   int nb;
   lxa_program *pr;
   int last_label;      /* clause number */
   int traces;          /* the word TRACE is in the program */
   int eof_line;        /* where the program ends */
   int last_line;       /* of the last clause (known in the second pass) */
   int nomem;
} prep;

static int upc( int c )
{
   return ( c >= 'a' && c <= 'z' ) ? c - 32 : c;
}

static int is_blank( int c )
{
   return c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v' ||
          c == 0xa0 || c == 0x1a || c == 0;
}

static int is_sym( int c )
{
   return ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' ) ||
          c == '.' || c == '@' || c == '#' || c == '$' || c == '!' || c == '?' || c == '_';
}

#define CH(p,i) ( (i) < (p)->n ? (unsigned char) (p)->s[i] : -1 )

/* ---- output ------------------------------------------------------------ */

static void put( prep *p, const char *s, long n )
{
   if ( p->len + n + 1 > p->max )
   {
      long max = p->max + p->max / 4 + n + 256;
      char *out = realloc( p->out, max );
      if ( !out )
      {
         p->nomem = 1;
         return;
      }
      p->out = out;
      p->max = max;
   }
   memcpy( p->out + p->len, s, n );
   p->len += n;
}

static void puts_( prep *p, const char *s )
{
   put( p, s, strlen( s ) );
}

static void put_error( prep *p, int code )
{
   char buf[32];
   sprintf( buf, "call 'LXA.ERR' %d", code );
   puts_( p, buf );
}

/* the same, reported for another line than the one it stands in */
static void put_error_at( prep *p, int code, int line )
{
   char buf[48];
   sprintf( buf, "call 'LXA.ERR' %d,%d", code, line );
   puts_( p, buf );
}

/* ---- blanks and comments ------------------------------------------------ */

/* the offset behind a comment that starts at i (-1: not closed) */
static long skip_comment( prep *p, long i )
{
   int depth = 0;

   while ( i < p->n )
   {
      if ( p->s[i] == '/' && CH( p, i + 1 ) == '*' )
      {
         depth++;
         i += 2;
      }
      else if ( p->s[i] == '*' && CH( p, i + 1 ) == '/' )
      {
         i += 2;
         if ( --depth == 0 )
            return i;
      }
      else
         i++;
   }
   return -1;
}

static long skip_blanks( prep *p, long i, int newlines )
{
   for ( ;; )
   {
      int c = CH( p, i );
      if ( c >= 0 && ( is_blank( c ) || ( newlines && ( c == '\n' || c == ';' ) ) ) )
         i++;
      else if ( c == '/' && CH( p, i + 1 ) == '*' )
      {
         long e = skip_comment( p, i );
         if ( e < 0 )
            return p->n;
         i = e;
      }
      else
         return i;
   }
}

/* ---- tokens --------------------------------------------------------------- */

static int word_is( prep *p, const token *t, const char *w )
{
   long i;

   if ( t->type != T_SYM )
      return 0;
   for ( i = t->start; i < t->end; i++, w++ )
      if ( upc( (unsigned char) p->s[i] ) != *w )
         return 0;
   return *w == 0;
}

static token *new_token( prep *p )
{
   if ( p->nt >= p->maxt )
   {
      int max = p->maxt * 2 + 64;
      token *t = realloc( p->t, max * sizeof( token ) );
      if ( !t )
      {
         p->nomem = 1;
         return NULL;
      }
      p->t = t;
      p->maxt = max;
   }
   return &p->t[p->nt];
}

/* the operators of ARexx; blanks between the characters are allowed */
static const char *const operators[] =
{
   "~==", "==", "~=", "~>", "~<", ">=", "<=", "||", "&&", "**", "//",
   "=", ">", "<", "|", "&", "+", "-", "*", "/", "%", "~", "^", NULL
};

static long match_op( prep *p, long i, token *t )
{
   int o, k;

   for ( o = 0; operators[o]; o++ )
   {
      long j = i, e = i;
      for ( k = 0; operators[o][k]; k++ )
      {
         if ( k )
            j = skip_blanks( p, j, 0 );
         if ( CH( p, j ) != operators[o][k] )
            break;
         e = ++j;
      }
      if ( !operators[o][k] )
      {
         strcpy( t->op, operators[o] );
         return e;
      }
   }
   return -1;
}

/* read the clause at p->p into p->t; returns the offset behind its last
 * token, -1 when a string never ends (*bad: its offset) */
static long read_clause( prep *p, long *bad )
{
   long i = p->p, end = i;
   int depth = 0, blank = 0, cond = 0;

   p->nt = 0;
   for ( ;; )
   {
      long j = skip_blanks( p, i, 0 );
      int c = CH( p, j );
      token *t;

      if ( j > i )
         blank = 1;
      i = j;
      if ( c < 0 || c == ';' )
         break;
      if ( c == '\n' )
      {
         /* a comma at the end of the line continues the clause */
         if ( p->nt && p->t[p->nt - 1].type == T_COMMA )
         {
            p->nt--;
            blank = 1;
            i++;
            continue;
         }
         break;
      }
      if ( !( t = new_token( p ) ) )
         return end;
      t->start = i;
      t->blank = blank && p->nt;
      t->op[0] = 0;
      blank = 0;
      if ( is_sym( c ) )
      {
         t->type = T_SYM;
         while ( is_sym( CH( p, i ) ) )
         {
            /* 1.5e+3 is one number */
            if ( upc( p->s[i] ) == 'E' && ( CH( p, i + 1 ) == '+' || CH( p, i + 1 ) == '-' ) &&
                 CH( p, i + 2 ) >= '0' && CH( p, i + 2 ) <= '9' )
            {
               long k = t->start;
               int digits = 0;
               while ( k < i && ( ( p->s[k] >= '0' && p->s[k] <= '9' ) || p->s[k] == '.' ) )
                  digits += p->s[k++] != '.';
               if ( k == i && digits )
                  i++;
            }
            i++;
         }
      }
      else if ( c == '\'' || c == '"' )
      {
         t->type = T_STR;
         for ( i++; ; i++ )
         {
            if ( i >= p->n )
            {
               *bad = t->start;
               return -1;
            }
            if ( p->s[i] == c )
            {
               if ( CH( p, i + 1 ) != c )
                  break;
               i++;
            }
         }
         i++;
         c = upc( CH( p, i ) );
         if ( ( c == 'X' || c == 'B' ) && !is_sym( CH( p, i + 1 ) ) )
            i++;
      }
      else if ( c == '(' || c == ')' || c == ',' || c == ':' )
      {
         t->type = c == '(' ? T_LP : c == ')' ? T_RP : c == ',' ? T_COMMA : T_COLON;
         depth += c == '(' ? 1 : c == ')' ? -1 : 0;
         i++;
      }
      else if ( ( j = match_op( p, i, t ) ) > 0 )
      {
         t->type = T_OP;
         i = j;
      }
      else
      {
         t->type = T_BAD;
         i++;
      }
      t->end = end = i;
      p->nt++;
      if ( p->nt == 2 && t->type == T_COLON && p->t[0].type == T_SYM )
         break;                                 /* a label */
      if ( p->nt == 1 && ( word_is( p, t, "ELSE" ) || word_is( p, t, "THEN" ) ||
                           word_is( p, t, "OTHERWISE" ) ) )
      {
         /* a clause of its own, unless it is assigned to */
         token look;
         long k = skip_blanks( p, i, 0 );
         look.op[0] = 0;
         if ( CH( p, k ) != '=' || match_op( p, k, &look ) < 0 || strcmp( look.op, "=" ) != 0 )
            break;
      }
      if ( p->nt == 1 )
         cond = word_is( p, t, "IF" ) || word_is( p, t, "WHEN" );
      if ( p->nt == 2 && t->type == T_OP && !strcmp( t->op, "=" ) )
         cond = 0;
      if ( cond && p->nt > 1 && word_is( p, t, "THEN" ) )
         break;
   }
   return end;
}

/* ---- expressions --------------------------------------------------------- */

/* the ARexx error of the expression in tokens a..b-1 (0: none) */
static int check_tokens( prep *p, int a, int b )
{
   int i, depth = 0;

   for ( i = a; i < b; i++ )
      if ( p->t[i].type == T_BAD )
         return 8;
   for ( i = a; i < b; i++ )
   {
      if ( p->t[i].type == T_LP )
         depth++;
      else if ( p->t[i].type == T_RP && --depth < 0 )
         return 42;
   }
   if ( depth && p->t[b - 1].type == T_LP )
      return 41;                                /* x = ( */
   return depth ? 42 : 0;
}

static int check_expr( prep *p, int a, int b )
{
   int i, need = 1, pending = 0, depth = 0, code = check_tokens( p, a, b );
   char func[64];                               /* is this level a call? */

   if ( code )
      return code;
   for ( i = a; i < b; i++ )
   {
      token *t = &p->t[i];
      switch ( t->type )
      {
         case T_SYM:
         case T_STR:
            need = pending = 0;
            break;
         case T_LP:
            if ( depth < (int) sizeof( func ) )
               func[depth] = i > a && !t->blank && !need &&
                             ( p->t[i - 1].type == T_SYM || p->t[i - 1].type == T_STR );
            depth++;
            need = 1;
            pending = 0;
            break;
         case T_RP:
            if ( pending )
               return 41;
            depth--;
            need = 0;
            break;
         case T_COMMA:
            if ( pending )
               return 41;
            if ( !depth )
               return 35;
            if ( depth <= (int) sizeof( func ) && !func[depth - 1] )
               return 42;
            need = 1;
            break;
         case T_OP:
            if ( need )
            {
               if ( strcmp( t->op, "+" ) && strcmp( t->op, "-" ) && strcmp( t->op, "~" ) )
                  return 41;
            }
            else if ( !strcmp( t->op, "~" ) )
               return 41;
            need = pending = 1;
            break;
         default:
            return 41;
      }
   }
   return pending ? 41 : 0;
}

/* ---- structure ------------------------------------------------------------- */

static block *top( prep *p )
{
   return p->nb ? &p->b[p->nb - 1] : NULL;
}

static block *push( prep *p, int type )
{
   block *b = &p->b[p->nb < MAX_NEST ? p->nb++ : MAX_NEST - 1];
   memset( b, 0, sizeof( *b ) );
   b->type = type;
   b->clause = p->pr->nclauses - 1;
   return b;
}

/* a statement ended: which waiting IF, ELSE, WHEN does it complete? */
static void complete( prep *p )
{
   block *b;

   while ( ( b = top( p ) ) != NULL )
   {
      if ( b->type == S_THEN )
      {
         b->type = S_DONE;
         return;
      }
      if ( b->type == S_ELSE )
         p->nb--;
      else
      {
         if ( b->type == S_WHEN )
            p->nb--;
         return;
      }
   }
}

/* no ELSE follows the finished IFs */
static void flush_ifs( prep *p )
{
   while ( p->nb && top( p )->type == S_DONE )
   {
      p->nb--;
      complete( p );
   }
}

static int waiting( prep *p )
{
   block *b = top( p );
   return b && ( b->type == S_THEN || b->type == S_ELSE || b->type == S_WHEN );
}

/* insert text at an earlier output position */
static void insert( prep *p, long pos, const char *s )
{
   long n = strlen( s );
   int i;

   put( p, s, n );
   if ( p->nomem )
      return;
   memmove( p->out + pos + n, p->out + pos, p->len - n - pos );
   memcpy( p->out + pos, s, n );
   for ( i = 0; i < p->pr->nclauses; i++ )
      if ( p->pr->clauses[i].out >= pos )
         p->pr->clauses[i].out += n;
   for ( i = 0; i < p->nb; i++ )
      if ( p->b[i].outpos > pos )
         p->b[i].outpos += n;
}

/* ---- writing a clause -------------------------------------------------------- */

/* tokens a..b-1 with single blanks; strings in one line */
static void put_tokens( prep *p, int a, int b )
{
   int i;
   long k;

   for ( i = a; i < b; i++ )
   {
      token *t = &p->t[i];
      if ( t->blank && i > a )
         put( p, " ", 1 );
      if ( t->type == T_OP )
         puts_( p, strcmp( t->op, "^" ) ? t->op : "&&" );
      else if ( t->type == T_STR )
      {
         for ( k = t->start; k < t->end; k++ )
            if ( p->s[k] != '\n' )
               put( p, p->s + k, 1 );
      }
      else if ( t->type == T_LP && i + 1 < b && p->t[i + 1].type == T_RP &&
                ( t->blank || i == a || ( p->t[i - 1].type != T_SYM && p->t[i - 1].type != T_STR ) ) )
         puts_( p, "(''" );                     /* () is a null string */
      else
         put( p, p->s + t->start, t->end - t->start );
   }
}

/* may tokens a..b-1 be copied as they stand? */
static int is_plain( prep *p, int a, int b )
{
   int i;
   long k;

   for ( i = a; i < b; i++ )
   {
      token *t = &p->t[i];
      if ( t->type == T_OP && ( t->end - t->start != (long) strlen( t->op ) || t->op[0] == '^' ) )
         return 0;
      if ( t->type == T_STR && memchr( p->s + t->start, '\n', t->end - t->start ) )
         return 0;
      if ( t->type == T_LP && i + 1 < b && p->t[i + 1].type == T_RP &&
           ( t->blank || i == a || ( p->t[i - 1].type != T_SYM && p->t[i - 1].type != T_STR ) ) )
         return 0;
      if ( i > a )
         for ( k = p->t[i - 1].end; k < t->start; k++ )
            if ( (unsigned char) p->s[k] == 0xa0 || p->s[k] == 0x1a || p->s[k] == 0 )
               return 0;
   }
   return 1;
}

static void put_plain( prep *p, int a, int b )
{
   if ( a >= b )
      return;
   if ( is_plain( p, a, b ) )
      put( p, p->s + p->t[a].start, p->t[b - 1].end - p->t[a].start );
   else
      put_tokens( p, a, b );
}

static const char *const extra_conditions[] = { "BREAK_C", "BREAK_D", "BREAK_E", "BREAK_F", "IOERR", NULL };

/* the innermost block has no END */
static void close_block( prep *p )
{
   block *b = top( p );

   if ( b->type == S_THEN || b->type == S_ELSE || b->type == S_WHEN )
   {
      put_error( p, 29 );
      puts_( p, ";" );
      complete( p );
   }
   else
   {
      /* 26 at the end of the program when the block is executed, at the
       * last clause when ARexx looks for the END of a block it skips */
      if ( b->type == S_SELECT && !b->other )
         puts_( p, b->whens ? "otherwise nop;end;" : "when 1 then nop;end;" );
      else
      {
         put_error_at( p, 26, p->eof_line );
         puts_( p, ";end;" );
      }
      put_error_at( p, 26, b->type == S_SELECT ? p->eof_line : p->last_line );
      puts_( p, ";" );
      p->nb--;
      complete( p );
   }
   flush_ifs( p );
}

/* the end of the program: what is still open?  1: prepare again, a label
 * follows a block that is never closed */
static int do_end( prep *p )
{
   int i, again = 0;

   flush_ifs( p );
   for ( i = 0; i < p->nb; i++ )
   {
      lxa_clause *cl = &p->pr->clauses[p->b[i].clause];
      if ( p->b[i].clause < p->last_label && !cl->unclosed )
         again = 1;
      cl->unclosed = 1;
   }
   if ( again || ( p->nb && !p->last_line ) )
      return 1;
   if ( p->nb )
      puts_( p, ";" );
   while ( p->nb )
      close_block( p );
   return 0;
}

/* the clause in p->t; <forced>: Regina rejected it with this error */
static void do_clause( prep *p, int forced )
{
   token *t = p->t;
   int nt = p->nt, code = 0, i, assign, ended = 1;
   block *b;

   assign = nt > 1 && t[0].type == T_SYM && t[1].type == T_OP && !strcmp( t[1].op, "=" );

   if ( nt == 2 && t[1].type == T_COLON )
   {
      flush_ifs( p );
      /* a DO without END: Regina finds only labels outside, ARexx all */
      while ( ( b = top( p ) ) != NULL && p->pr->clauses[b->clause].unclosed )
         close_block( p );
      put_plain( p, 0, nt );
      return;                                   /* a label completes nothing */
   }
#define KW(w) ( !assign && word_is( p, &t[0], w ) )

   /* THEN on a line of its own belongs to the IF or WHEN before it */
   if ( KW( "THEN" ) )
   {
      if ( p->pr->want_then )
      {
         p->pr->want_then = 0;
         put_plain( p, 0, nt );
      }
      else
      {
         flush_ifs( p );
         put_error( p, 20 );
         puts_( p, ";" );
         complete( p );
      }
      return;
   }
   if ( KW( "ELSE" ) )
   {
      if ( ( b = top( p ) ) != NULL && b->type == S_DONE )
      {
         b->type = S_ELSE;
         put_plain( p, 0, nt );
      }
      else
      {
         put_error( p, 21 );
         puts_( p, ";" );
         complete( p );
      }
      return;
   }
   flush_ifs( p );
   b = top( p );

   /* in a SELECT only WHEN, OTHERWISE and END may follow */
   if ( b && b->type == S_SELECT && !b->other && !KW( "WHEN" ) && !KW( "OTHERWISE" ) && !KW( "END" ) )
   {
      /* raised whether a WHEN was true or not: the SELECT ends here */
      puts_( p, b->whens ? "otherwise nop;end;" : "when 1 then nop;end;" );
      put_error( p, 23 );
      puts_( p, ";do;" );
      b->type = S_DO;
   }

   if ( KW( "END" ) )
   {
      if ( waiting( p ) )
      {
         put_error( p, 26 );
         puts_( p, ";" );
         complete( p );
         flush_ifs( p );
         b = top( p );
      }
      if ( !b )
      {
         put_error( p, 26 );
         return;
      }
      if ( nt > 1 )
      {
         if ( nt > 2 || t[1].type != T_SYM || ( p->s[t[1].start] >= '0' && p->s[t[1].start] <= '9' ) )
            code = 40;
         else if ( b->type != S_DO || b->namelen != t[1].end - t[1].start )
            code = 27;
         else
            for ( i = 0; i < b->namelen; i++ )
               if ( upc( p->s[b->name + i] ) != upc( p->s[t[1].start + i] ) )
                  code = 27;
      }
      if ( b->type == S_SELECT && !b->whens )
      {
         puts_( p, b->other ? "" : "when 1 then " );
         if ( !b->other )
         {
            put_error( p, 25 );
            puts_( p, ";" );
         }
      }
      else if ( code )
      {
         if ( b->type == S_SELECT && !b->other )
            puts_( p, "otherwise " );
         put_error( p, code );
         puts_( p, ";" );
      }
      if ( p->traces && ( b->type == S_SELECT ? b->other : b->simple ) )
         puts_( p, "nop;" );                   /* TRACE shows this END */
      puts_( p, "end" );
      p->nb--;
      complete( p );
      return;
   }
   if ( KW( "WHEN" ) || KW( "OTHERWISE" ) )
   {
      int when = KW( "WHEN" );
      if ( !b || b->type != S_SELECT || b->other )
      {
         put_error( p, when ? 20 : 21 );
         puts_( p, ";" );
         complete( p );
         return;
      }
      if ( !when )
      {
         if ( !b->whens )
            puts_( p, "when 0 then nop;" );
         b->whens = b->other = 1;
         put_plain( p, 0, nt );
         return;
      }
      b->whens = 1;
   }
   if ( KW( "IF" ) || KW( "WHEN" ) )
   {
      int type = KW( "WHEN" ) ? S_WHEN : S_THEN;
      int then = word_is( p, &t[nt - 1], "THEN" ) && nt > 1, want = 0;

      if ( !then )
      {
         prep look = *p;
         long k = skip_blanks( p, t[nt - 1].end, 1 );
         want = k + 4 <= p->n && upc( p->s[k] ) == 'T' && upc( p->s[k + 1] ) == 'H' &&
                upc( p->s[k + 2] ) == 'E' && upc( p->s[k + 3] ) == 'N' && !is_sym( CH( &look, k + 4 ) );
      }
      code = forced ? forced : nt - then < 2 ? 45 : check_expr( p, 1, nt - then );
      put( p, p->s + t[0].start, t[0].end - t[0].start );
      if ( code )
      {
         char buf[32];
         sprintf( buf, " 'LXA.ERR'(%d)", code );
         puts_( p, buf );
      }
      else
      {
         puts_( p, " " );
         put_plain( p, 1, nt - then );
      }
      if ( then )
         puts_( p, " then" );
      else if ( want )
         p->pr->want_then = 1;
      else
      {
         /* found when the next clause is read */
         long k = skip_blanks( p, t[nt - 1].end, 1 ), j;
         int line = p->line;

         for ( j = t[nt - 1].end; j < k && k < p->n; j++ )
            line += p->s[j] == '\n';
         puts_( p, " then " );
         put_error_at( p, 24, line );
         if ( type == S_THEN )
         {
            puts_( p, ";else " );
            put_error_at( p, 24, line );
         }
         if ( type == S_THEN )
            complete( p );
         return;
      }
      push( p, type );
      return;
   }
   if ( KW( "SELECT" ) )
   {
      code = nt > 1 ? 35 : 0;
      if ( code )
      {
         put_error( p, code );
         puts_( p, ";" );
      }
      puts_( p, "select" );
      push( p, S_SELECT );
      return;
   }
   if ( KW( "DO" ) )
   {
      int f = nt > 1 && word_is( p, &t[1], "FOR" ) &&
              !( nt > 2 && t[2].type == T_OP && !strcmp( t[2].op, "=" ) );

      code = forced ? forced : check_tokens( p, 1, nt );
      if ( !code && f && nt == 2 )
         code = 45;
      put( p, p->s + t[0].start, 2 );
      if ( code )
      {
         char buf[32];
         sprintf( buf, " 'LXA.ERR'(%d)", code );
         puts_( p, buf );
         b = push( p, S_DO );
      }
      else
      {
         b = push( p, S_DO );
         b->outpos = p->len;
         b->simple = nt == 1;
         if ( nt > 2 && t[1].type == T_SYM && t[2].type == T_OP && !strcmp( t[2].op, "=" ) )
         {
            b->name = t[1].start;
            b->namelen = t[1].end - t[1].start;
         }
         if ( nt > 1 )
         {
            puts_( p, " " );
            put_plain( p, f ? 2 : 1, nt );      /* DO FOR n: DO n */
         }
      }
      return;
   }

   /* ---- plain statements ---- */
   if ( forced )
      put_error( p, forced );
   else if ( assign )
   {
      code = check_expr( p, 2, nt );
      if ( code )
         put_error( p, code );
      else if ( p->s[t[0].start] >= '0' && p->s[t[0].start] <= '9' )
      {                                         /* 5=5 is a comparison */
         puts_( p, "(" );
         put_plain( p, 0, 1 );
         puts_( p, ")" );
         put_plain( p, 1, nt );
      }
      else
         put_plain( p, 0, nt );
   }
   else if ( KW( "BREAK" ) )
   {
      for ( i = p->nb - 1; i >= 0 && p->b[i].type != S_DO; i-- )
         ;
      if ( nt > 1 )
         put_error( p, 35 );
      else if ( i < 0 && p->pr->interpret )
      {                                         /* BREAK ends the INTERPRET */
         puts_( p, "leave" );
         p->pr->wrap = 1;
      }
      else if ( i < 0 )
         put_error( p, 22 );
      else
      {
         puts_( p, "leave" );
         if ( p->b[i].simple )                  /* BREAK leaves any DO */
         {
            p->b[i].simple = 0;
            insert( p, p->b[i].outpos, " 1" );
         }
      }
   }
   else if ( KW( "ECHO" ) || KW( "SHELL" ) || KW( "SAY" ) || KW( "RETURN" ) || KW( "EXIT" ) ||
             KW( "PUSH" ) || KW( "QUEUE" ) || KW( "INTERPRET" ) )
   {
      code = KW( "SHELL" ) ? check_tokens( p, 1, nt ) : check_expr( p, 1, nt );
      if ( !code && KW( "INTERPRET" ) && nt == 1 )
         code = 45;
      if ( code )
         put_error( p, code );
      else if ( KW( "ECHO" ) || KW( "SHELL" ) )
      {
         puts_( p, KW( "ECHO" ) ? "say" : "address" );
         if ( nt > 1 )
            puts_( p, " " );
         put_plain( p, 1, nt );
      }
      else
         put_plain( p, 0, nt );
   }
   else if ( KW( "SIGNAL" ) || KW( "CALL" ) || KW( "PARSE" ) || KW( "ADDRESS" ) || KW( "ARG" ) ||
             KW( "PULL" ) || KW( "DROP" ) || KW( "UPPER" ) || KW( "NUMERIC" ) || KW( "OPTIONS" ) ||
             KW( "TRACE" ) || KW( "PROCEDURE" ) || KW( "LEAVE" ) || KW( "ITERATE" ) || KW( "NOP" ) )
   {
      int on = nt > 2 && word_is( p, &t[1], "ON" ), off = nt > 2 && word_is( p, &t[1], "OFF" );
      const char *cond = NULL;

      code = check_tokens( p, 1, nt );
      if ( !code && nt == 1 && ( KW( "DROP" ) || KW( "UPPER" ) ) )
         code = 31;
      if ( !code && nt == 1 && KW( "SIGNAL" ) )
         code = 45;
      if ( !code && KW( "DROP" ) && p->s[t[1].start] >= '0' && p->s[t[1].start] <= '9' )
         code = 40;
      if ( !code && KW( "TRACE" ) && nt == 2 && t[1].type == T_SYM )
      {                                         /* All, Commands, Results ... */
         for ( i = t[1].start; i < t[1].end && ( p->s[i] == '?' || p->s[i] == '!' ); i++ )
            ;
         if ( i < t[1].end && !( p->s[i] >= '0' && p->s[i] <= '9' ) &&
              !strchr( "ABCEILNORS", upc( (unsigned char) p->s[i] ) ) )
            code = 33;
      }
      if ( nt == 3 && KW( "SIGNAL" ) && ( on || off ) )
         for ( i = 0; extra_conditions[i]; i++ )
            if ( word_is( p, &t[2], extra_conditions[i] ) )
               cond = extra_conditions[i];
      if ( code )
         put_error( p, code );
      else if ( cond )
      {
         puts_( p, "call 'LXA.TRAP' '" );
         puts_( p, cond );
         puts_( p, on ? "',1" : "',0" );
      }
      else if ( KW( "CALL" ) && nt > 1 && ( word_is( p, &t[1], "ON" ) || word_is( p, &t[1], "OFF" ) ) )
      {                                         /* ARexx has no CALL ON */
         puts_( p, word_is( p, &t[1], "ON" ) ? "call 'ON' " : "call 'OFF' " );
         put_plain( p, 2, nt );
      }
      else if ( KW( "CALL" ) && nt > 3 && t[1].type == T_STR && t[2].type == T_LP && !t[2].blank &&
                t[nt - 1].type == T_RP && !check_tokens( p, 3, nt - 1 ) )
      {                                         /* CALL 'name'(args) */
         puts_( p, "call " );
         put_plain( p, 1, 2 );
         puts_( p, " " );
         put_plain( p, 3, nt - 1 );
      }
      else if ( KW( "PARSE" ) && nt > 1 && word_is( p, &t[1], "NUMERIC" ) )
      {
         puts_( p, "parse value digits() fuzz() form() with " );
         put_plain( p, 2, nt );
      }
      else
         put_plain( p, 0, nt );
   }
   else
   {
      code = check_expr( p, 0, nt );            /* a command */
      if ( code )
         put_error( p, code );
      else if ( nt > 1 && t[0].type == T_SYM && t[1].type == T_OP && !strcmp( t[1].op, "==" ) )
      {                                         /* Regina would read a = */
         puts_( p, "(" );
         put_plain( p, 0, 1 );
         puts_( p, ")" );
         put_plain( p, 1, nt );
      }
      else
         put_plain( p, 0, nt );
   }
   if ( ended )
      complete( p );
}

/* nesting depth of the next clause, for TRACE */
static int depth_of( prep *p )
{
   int i, d = 0;
   block *b = top( p );
   int is_else = p->nt && word_is( p, &p->t[0], "ELSE" );

   for ( i = 0; i < p->nb; i++ )
      d += p->b[i].type != S_WHEN && ( p->b[i].type != S_DONE || is_else );
   if ( is_else && b && b->type != S_DONE )
      d--;
   return d;
}

int lxa_prep( lxa_program *pr )
{
   prep p;
   int code = 0, pass = 0, last_line = 0;
   long tail;

again:

   memset( &p, 0, sizeof( p ) );
   p.s = pr->source;
   p.n = pr->source_len;
   p.line = p.eof_line = 1;
   p.last_line = last_line;
   p.pr = pr;
   for ( tail = 0; tail < p.n; tail++ )
   {
      /* the line end of the last clause is not counted */
      p.eof_line += p.s[tail] == '\n' && ( tail + 1 < p.n || ( tail && p.s[tail - 1] == '\n' ) );
      if ( tail + 5 <= p.n && upc( (unsigned char) p.s[tail] ) == 'T' && !p.traces )
      {
         int k;
         for ( k = 1; k < 5 && upc( (unsigned char) p.s[tail + k] ) == "TRACE"[k]; k++ )
            ;
         p.traces = k == 5;
      }
   }
   pr->nclauses = 0;
   pr->want_then = pr->wrap = 0;
   free( pr->text );
   pr->text = NULL;

   while ( p.p < p.n && !p.nomem )
   {
      int c = CH( &p, p.p );
      long end, bad = 0, i;
      lxa_clause *cl;

      if ( c == '\n' || c == ';' || is_blank( c ) )
      {
         put( &p, c == 0xa0 || c == 0x1a || c == 0 ? " " : p.s + p.p, 1 );
         p.line += c == '\n';
         p.p++;
         continue;
      }
      if ( c == '/' && CH( &p, p.p + 1 ) == '*' )
      {
         end = skip_comment( &p, p.p );
         if ( end < 0 )
         {
            pr->error_line = p.line;
            code = 6;
            break;
         }
         /* a blank and the line ends are enough */
         put( &p, " ", 1 );
         for ( ; p.p < end; p.p++ )
            if ( p.s[p.p] == '\n' )
            {
               put( &p, "\n", 1 );
               p.line++;
            }
         continue;
      }
      end = read_clause( &p, &bad );
      if ( end < 0 )
      {
         pr->error_line = p.line;
         code = 5;
         break;
      }
      if ( p.nomem || !p.nt )
      {
         if ( !p.nt )                           /* a lone comma */
            p.p = end > p.p ? end : p.p + 1;
         continue;
      }
      if ( pr->nclauses >= pr->maxclauses )
      {
         int max = pr->maxclauses * 2 + 64;
         cl = realloc( pr->clauses, max * sizeof( lxa_clause ) );
         if ( !cl )
         {
            p.nomem = 1;
            break;
         }
         memset( cl + pr->maxclauses, 0, ( max - pr->maxclauses ) * sizeof( lxa_clause ) );
         pr->clauses = cl;
         pr->maxclauses = max;
      }
      cl = &pr->clauses[pr->nclauses++];
      cl->out = p.len;
      cl->start = p.p;
      cl->end = end;
      cl->line = p.line;
      cl->depth = depth_of( &p );
      if ( p.nt == 2 && p.t[1].type == T_COLON )
         p.last_label = pr->nclauses - 1;
      {
         /* a clause has the number of the line it ends in, a comment
          * behind it included: its line ends go before it */
         int nl = 0;
         long e = end;

         if ( end > p.p && p.s[end - 1] != '\n' && p.s[end - 1] != ';' )
         {
            for ( ;; )
            {
               while ( e < p.n && is_blank( CH( &p, e ) ) )
                  e++;
               if ( e + 1 < p.n && p.s[e] == '/' && p.s[e + 1] == '*' && ( i = skip_comment( &p, e ) ) > 0 )
                  e = i;
               else
                  break;
            }
            if ( e < p.n && p.s[e] != '\n' && p.s[e] != ';' )
               e = end;                         /* THEN and the like */
         }
         for ( i = p.p; i < e - ( e > p.p && p.s[e - 1] == '\n' ); i++ )
            nl += p.s[i] == '\n';
         p.line += nl;
         cl = &pr->clauses[pr->nclauses - 1];
         cl->line = last_line = p.line;
         while ( nl-- > 0 )
            put( &p, "\n", 1 );
         cl->out = p.len;
         do_clause( &p, cl->forced );
         for ( i = pr->clauses[pr->nclauses - 1].out; i < p.len; i++ )
            if ( p.out[i] == '\n' )            /* a continued line: one line */
            {
               long k = i;
               p.out[i] = ' ';
               for ( ;; )                       /* back over blanks and comments */
               {
                  long from = pr->clauses[pr->nclauses - 1].out;
                  while ( k > from && p.out[k - 1] == ' ' )
                     k--;
                  if ( k < from + 4 || p.out[k - 1] != '/' || p.out[k - 2] != '*' )
                     break;
                  for ( k -= 3; k > from && !( p.out[k] == '*' && p.out[k - 1] == '/' ); k-- )
                     ;
                  k--;
               }
               if ( p.out[k - 1] == ',' )
                  p.out[k - 1] = ' ';
            }
         if ( e > p.p && p.s[e - 1] == '\n' )
         {
            put( &p, "\n", 1 );
            p.line++;
         }
         end = e;
      }
      p.p = end;
      /* THEN, ELSE and OTHERWISE are clauses without a separator */
      put( &p, " ", 1 );
   }
   if ( !code && !p.nomem )
   {
      tail = p.len;
      if ( tail && p.out[tail - 1] == '\n' )
         tail--;
      tail = p.len - tail;
      flush_ifs( &p );
      if ( !p.nb )
         p.len -= tail;
      if ( do_end( &p ) && !p.nomem && pass++ < 3 )
      {
         free( p.t );
         free( p.out );
         goto again;
      }
      if ( pr->wrap )
      {
         insert( &p, 0, "do 1;" );
         put( &p, ";end", 4 );
      }
      put( &p, "\n", 1 );
   }
   put( &p, "", 1 );
   free( p.t );
   if ( p.nomem )
   {
      free( p.out );
      return 3;
   }
   pr->text = p.out;
   pr->text_len = p.len - 1;
   return code;
}

/* the clause at <line>, column <col> (from 1) of the prepared text */
lxa_clause *lxa_prep_find( const lxa_program *pr, int line, int col )
{
   long pos = 0;
   int lo = 0, hi = pr->nclauses - 1;

   while ( --line > 0 )
   {
      const char *nl = memchr( pr->text + pos, '\n', pr->text_len - pos );
      if ( !nl )
         return NULL;
      pos = nl + 1 - pr->text;
   }
   pos += col > 0 ? col - 1 : 0;
   while ( pos < pr->text_len && is_blank( (unsigned char) pr->text[pos] ) )
      pos++;
   while ( lo < hi )
   {
      int mid = ( lo + hi + 1 ) / 2;
      if ( pr->clauses[mid].out <= pos )
         lo = mid;
      else
         hi = mid - 1;
   }
   return pr->nclauses && pr->clauses[lo].out <= pos ? &pr->clauses[lo] : NULL;
}

/* the clause as ARexx shows it: one blank where there were any, none
 * beside a comma or inside a parenthesis, at most <max> characters */
int lxa_prep_show( const lxa_program *pr, const lxa_clause *cl, char *buf, int max )
{
   prep p;
   int len = 0, i;
   long bad;

   memset( &p, 0, sizeof( p ) );
   p.s = pr->source;
   p.n = pr->source_len;
   p.p = cl->start;
   if ( read_clause( &p, &bad ) < 0 || !p.nt )
   {
      free( p.t );
      return 0;
   }
   /* the blank behind THEN belongs to the next clause */
   if ( cl > pr->clauses && cl[-1].line == cl->line && cl[-1].end - cl[-1].start >= 4 &&
        !strncasecmp( pr->source + cl[-1].end - 4, "then", 4 ) && cl->start > cl[-1].end )
      buf[len++] = ' ';
   for ( i = 0; i < p.nt; i++ )
   {
      token *t = &p.t[i];
      long k;
      if ( t->blank && p.t[i - 1].type != T_COMMA && p.t[i - 1].type != T_LP &&
           t->type != T_COMMA && t->type != T_RP && len < max )
         buf[len++] = ' ';
      for ( k = t->start; k < t->end; k++ )
         if ( len < max && p.s[k] != '\n' && !( t->type == T_OP && is_blank( (unsigned char) p.s[k] ) ) )
            buf[len++] = p.s[k];
         else if ( len >= max )
            break;
      if ( k < t->end )
         break;
   }
   if ( i < p.nt )
   {
      memcpy( buf + len, "...", 3 );
      len += 3;
   }
   else if ( p.nt == 1 && ( word_is( &p, &p.t[0], "ELSE" ) || word_is( &p, &p.t[0], "OTHERWISE" ) ) )
      buf[len++] = pr->source[cl->end] == '\n' || pr->source[cl->end] == ';' ? ';' : ' ';
   else if ( len >= max )                       /* no room for the ; */
   {
      memcpy( buf + len, "...", 3 );
      len += 3;
   }
   else if ( p.t[p.nt - 1].type != T_COLON &&
             !( ( word_is( &p, &p.t[0], "IF" ) || word_is( &p, &p.t[0], "WHEN" ) ) &&
                word_is( &p, &p.t[p.nt - 1], "THEN" ) ) )
      buf[len++] = ';';
   buf[len] = 0;
   free( p.t );
   return len;
}
