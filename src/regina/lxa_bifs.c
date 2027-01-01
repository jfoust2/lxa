/*
 * lxa_bifs.c - ARexx's own versions of built-in functions, and the calls
 * lxa_prep.c writes into programs.
 *
 * The rules (argument ranges, results, error numbers) were measured on
 * AmigaOS 3.1: probe tests/probes/rexx/language2.
 *
 * This file is part of lxa, not of Regina.
 * Copyright (C) 2026 by G. Bartsch. Licensed under the MIT License.
 */
#include "rexx.h"
#include "rxiface.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "lxa_arexx.h"

typedef streng *(*bif)( tsd_t *TSD, cparamboxptr parms );

static int arg_count( cparamboxptr p )
{
   int n = 0;

   for ( ; p; p = p->next )
      n++;
   return n;
}

static const streng *arg( cparamboxptr p, int n )
{
   for ( ; p && --n > 0; p = p->next )
      ;
   return p ? p->value : NULL;
}

/* a whole number argument; ARexx error 18 when it is not one */
static long number( tsd_t *TSD, const streng *s )
{
   int error;
   long n = streng_to_int( TSD, s, &error );

   if ( error )
      lxa_arexx_raise( 18 );
   return n;
}

static streng *text( tsd_t *TSD, const char *s )
{
   return Str_creTSD( s );
}

/* ---- calls written by lxa_prep.c ------------------------------------------ */

static streng *fn_err( tsd_t *TSD, cparamboxptr p )
{
   if ( arg( p, 2 ) )
      lxa_arexx_err_line = (int) number( TSD, arg( p, 2 ) );
   lxa_arexx_raise( (int) number( TSD, p->value ) );
   return NULL;
}

/* SIGNAL ON|OFF BREAK_C ... */
static streng *fn_trap( tsd_t *TSD, cparamboxptr p )
{
   trap *traps = gettraps( TSD, TSD->currlevel );
   const streng *name = arg( p, 1 );
   int i, on = (int) number( TSD, arg( p, 2 ) );

   for ( i = SIGNAL_BREAK_C; i < SIGNALS; i++ )
      if ( (int) strlen( signalnames[i] ) == name->len &&
           !memcmp( signalnames[i], name->value, name->len ) )
      {
         traps[i].invoked = 1;
         traps[i].delayed = 0;
         traps[i].on_off = on;
         if ( traps[i].name )
            Free_stringTSD( traps[i].name );
         traps[i].name = Str_creTSD( signalnames[i] );
      }
   return nullstringptr();
}

/* ---- DATE, TIME -------------------------------------------------------------- */

static const char *const month_names[] =
{
   "January", "February", "March", "April", "May", "June", "July",
   "August", "September", "October", "November", "December"
};

static const char *const day_names[] =
{
   "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
};

/* days from 1-Jan-1978 to the first of month m (from 1, may exceed 12) */
static long to_days( long y, long m, long d )
{
   y += ( m - 1 ) / 12;
   m = ( m - 1 ) % 12 + 1;
   if ( m <= 2 )
   {
      y--;
      m += 12;
   }
   return 365 * y + y / 4 - y / 100 + y / 400 + ( 153 * ( m - 3 ) + 2 ) / 5 + d - 1 - 722390L;
}

static void from_days( long days, long *y, long *m, long *d )
{
   long n = days + 722390L, era = n / 146097L, doe = n - era * 146097L;
   long yoe = ( doe - doe / 1460 + doe / 36524L - doe / 146096L ) / 365;
   long doy = doe - ( 365 * yoe + yoe / 4 - yoe / 100 ), mp = ( 5 * doy + 2 ) / 153;

   *d = doy - ( 153 * mp + 2 ) / 5 + 1;
   *m = mp < 10 ? mp + 3 : mp - 9;
   *y = yoe + era * 400 + ( *m <= 2 );
}

static void clause_time( tsd_t *TSD, time_t *sec, time_t *usec )
{
   static unsigned long at;             /* a DO without clauses in it, too */

   if ( !TSD->currentnode->now || at != lxa_arexx_clauses )
   {
      at = lxa_arexx_clauses;
      getsecs( sec, usec );
      if ( !TSD->currentnode->now )
         TSD->currentnode->now = (rexx_time *) MallocTSD( sizeof( rexx_time ) );
      TSD->currentnode->now->sec = *sec;
      TSD->currentnode->now->usec = *usec;
   }
   *sec = TSD->currentnode->now->sec;
   *usec = TSD->currentnode->now->usec;
}

static streng *fn_date( tsd_t *TSD, cparamboxptr p )
{
   const streng *opt = arg( p, 1 ), *date = arg( p, 2 ), *from = arg( p, 3 );
   char o = opt && opt->len ? rx_toupper( opt->value[0] ) : 'N', buf[32];
   char f = from && from->len ? rx_toupper( from->value[0] ) : 'I';
   long days, y, m, d;

   if ( arg_count( p ) > 3 )
      lxa_arexx_raise( 17 );
   if ( f != 'I' && f != 'S' )
      lxa_arexx_raise( 18 );
   if ( date )
   {
      days = number( TSD, date );
      if ( f == 'S' )
      {
         if ( date->len != 8 )
            lxa_arexx_raise( 18 );
         days = to_days( days / 10000, days / 100 % 100 ? days / 100 % 100 : 1, days % 100 );
      }
      else if ( days < 0 )
         lxa_arexx_raise( 18 );
   }
   else
   {
      time_t sec, usec;
      struct tm *tm;
      clause_time( TSD, &sec, &usec );
      tm = localtime( &sec );
      days = to_days( tm->tm_year + 1900L, tm->tm_mon + 1L, tm->tm_mday );
   }
   if ( days > 44559L )                         /* after 31-Dec-2099 */
      lxa_arexx_raise( 18 );
   from_days( days, &y, &m, &d );
   switch ( o )
   {
      case 'B': sprintf( buf, "%ld", days + 722450L ); break;
      case 'C': sprintf( buf, "%ld", days + 28490L ); break;
      case 'D': sprintf( buf, "%ld", days - to_days( y, 1, 1 ) + 1 ); break;
      case 'E': sprintf( buf, "%02ld/%02ld/%02ld", d, m, y % 100 ); break;
      case 'I': sprintf( buf, "%ld", days ); break;
      case 'J': sprintf( buf, "%02ld%03ld", y % 100, days - to_days( y, 1, 1 ) + 1 ); break;
      case 'M': strcpy( buf, month_names[m - 1] ); break;
      case 'N': sprintf( buf, "%02ld %.3s %04ld", d, month_names[m - 1], y ); break;
      case 'O': sprintf( buf, "%02ld/%02ld/%02ld", y % 100, m, d ); break;
      case 'S': sprintf( buf, "%04ld%02ld%02ld", y, m, d ); break;
      case 'U': sprintf( buf, "%02ld/%02ld/%02ld", m, d, y % 100 ); break;
      case 'W': strcpy( buf, day_names[( days % 7 + 7 ) % 7] ); break;
      default: lxa_arexx_raise( 18 );
   }
   return text( TSD, buf );
}

static streng *fn_time( tsd_t *TSD, cparamboxptr p )
{
   const streng *opt = arg( p, 1 );
   char o = opt && opt->len ? rx_toupper( opt->value[0] ) : 'N', buf[32];
   time_t sec, usec;
   struct tm *tm;
   rexx_time *start = &TSD->currlevel->rx_time;

   if ( arg_count( p ) > 1 )
      lxa_arexx_raise( 17 );
   clause_time( TSD, &sec, &usec );
   tm = localtime( &sec );
   switch ( o )
   {
      case 'C':
         sprintf( buf, "%d:%02d%s", ( tm->tm_hour + 11 ) % 12 + 1, tm->tm_min,
                  tm->tm_hour > 11 ? "PM" : "AM" );
         break;
      case 'E':
      case 'R':
      {
         long cs = 0;
         if ( start->sec )
            cs = (long) ( sec - start->sec ) * 100 + ( (long) usec - (long) start->usec ) / 10000;
         sprintf( buf, "%ld.%02ld", cs / 100, cs % 100 );
         if ( !start->sec || o == 'R' )
         {
            start->sec = sec;
            start->usec = usec;
         }
         break;
      }
      case 'H': sprintf( buf, "%d", tm->tm_hour ); break;
      case 'M': sprintf( buf, "%d", tm->tm_hour * 60 + tm->tm_min ); break;
      case 'S': sprintf( buf, "%ld", tm->tm_hour * 3600L + tm->tm_min * 60 + tm->tm_sec ); break;
      case 'N': sprintf( buf, "%02d:%02d:%02d", tm->tm_hour, tm->tm_min, tm->tm_sec ); break;
      default: lxa_arexx_raise( 18 );
   }
   return text( TSD, buf );
}

/* ---- strings and numbers -------------------------------------------------------- */

/* word number 0 is no error: there is no such word */
static int word_zero( tsd_t *TSD, cparamboxptr p )
{
   const streng *n = arg( p, 2 );
   int error;
   return n && streng_to_int( TSD, n, &error ) == 0 && !error;
}

static streng *fn_word( tsd_t *TSD, cparamboxptr p )
{
   return word_zero( TSD, p ) ? nullstringptr() : std_word( TSD, p );
}

static streng *fn_wordlength( tsd_t *TSD, cparamboxptr p )
{
   return word_zero( TSD, p ) ? int_to_streng( TSD, 0 ) : std_wordlength( TSD, p );
}

static streng *fn_wordindex( tsd_t *TSD, cparamboxptr p )
{
   return word_zero( TSD, p ) ? int_to_streng( TSD, 0 ) : std_wordindex( TSD, p );
}

/* STRIP(s[,B|L|T][,set]): any character of the set */
static streng *fn_strip( tsd_t *TSD, cparamboxptr p )
{
   const streng *s = arg( p, 1 ), *opt = arg( p, 2 ), *set = arg( p, 3 );
   char o = opt && opt->len ? rx_toupper( opt->value[0] ) : 'B';
   const char *chars = set && set->len ? set->value : " ";
   int n = set && set->len ? set->len : 1, a = 0, b;

   if ( !s || arg_count( p ) > 3 )
      lxa_arexx_raise( 17 );
   if ( o != 'B' && o != 'L' && o != 'T' )
      lxa_arexx_raise( 18 );
   b = s->len;
   if ( o != 'T' )
      while ( a < b && memchr( chars, s->value[a], n ) )
         a++;
   if ( o != 'L' )
      while ( b > a && memchr( chars, s->value[b - 1], n ) )
         b--;
   return Str_ncre_TSD( TSD, s->value + a, b - a );
}

/* RANDOM([min][,max][,seed]): 0, 999; the range at most 1000 */
static streng *fn_random( tsd_t *TSD, cparamboxptr p )
{
   long min = 0, max = 999;

   if ( arg_count( p ) > 3 )
      lxa_arexx_raise( 17 );
   if ( arg( p, 1 ) )
      min = number( TSD, arg( p, 1 ) );
   if ( arg( p, 2 ) )
      max = number( TSD, arg( p, 2 ) );
   if ( min > max || max - min > 1000 )
      lxa_arexx_raise( 18 );
   if ( arg( p, 3 ) )
      srand( (unsigned) number( TSD, arg( p, 3 ) ) );
   return int_to_streng( TSD, (int) ( min + ( (unsigned long) rand() >> 4 ) % ( max - min + 1 ) ) );
}

/* only the first characters count, a null string is the default */
static streng *fn_xrange( tsd_t *TSD, cparamboxptr p )
{
   const streng *a = arg( p, 1 ), *b = arg( p, 2 );
   int start = a && a->len ? (unsigned char) a->value[0] : 0;
   int stop = b && b->len ? (unsigned char) b->value[0] : 255;
   int i, len = ( ( stop - start ) & 255 ) + 1;
   streng *s;

   if ( arg_count( p ) > 2 )
      lxa_arexx_raise( 17 );
   s = Str_makeTSD( len );
   for ( i = 0; i < len; i++ )
      s->value[i] = (char) ( start + i );
   s->len = len;
   return s;
}

/* C2D and X2D count in 32 bits with a sign */
static streng *fn_c2d( tsd_t *TSD, cparamboxptr p )
{
   const streng *s = arg( p, 1 );

   if ( s && arg_count( p ) == 1 )
   {
      unsigned long n = 0;
      int i;
      if ( s->len > 4 )
         lxa_arexx_raise( 18 );
      if ( s->len == 4 )
      {
         char buf[16];
         for ( i = 0; i < 4; i++ )
            n = n << 8 | (unsigned char) s->value[i];
         sprintf( buf, "%ld", (long) n );
         return text( TSD, buf );
      }
   }
   return std_c2d( TSD, p );
}

static streng *fn_x2d( tsd_t *TSD, cparamboxptr p )
{
   const streng *s = arg( p, 1 );

   if ( s && s->len == 8 && arg_count( p ) == 1 )
   {
      char buf[16], *end;
      unsigned long n;
      memcpy( buf, s->value, 8 );
      buf[8] = 0;
      n = strtoul( buf, &end, 16 );
      if ( !*end && rx_isalnum( buf[0] ) )
      {
         sprintf( buf, "%ld", (long) n );
         return text( TSD, buf );
      }
   }
   return std_x2d( TSD, p );
}

static streng *fn_trunc( tsd_t *TSD, cparamboxptr p )
{
   const streng *s = arg( p, 1 );
   num_descr *num;

   if ( s && !myiswnumber( TSD, s, &num, 0 ) && !myisnumber( TSD, s ) )
      lxa_arexx_raise( 47 );
   return std_trunc( TSD, p );
}

/* the program as it was written */
static streng *fn_sourceline( tsd_t *TSD, cparamboxptr p )
{
   const lxa_program *pr = lxa_arexx_program( TSD );
   long i, line, start = 0;

   if ( !pr )
      return std_sourceline( TSD, p );
   if ( arg_count( p ) > 1 )
      lxa_arexx_raise( 17 );
   if ( !arg( p, 1 ) )
   {
      for ( line = i = 0; i < pr->source_len; i++ )
         line += pr->source[i] == '\n';
      if ( i && pr->source[i - 1] != '\n' )
         line++;
      return int_to_streng( TSD, (int) line );
   }
   line = number( TSD, arg( p, 1 ) );
   for ( i = 0; i < pr->source_len && line > 1; i++ )
      if ( pr->source[i] == '\n' )
      {
         line--;
         start = i + 1;
      }
   if ( line != 1 || start >= pr->source_len )
      lxa_arexx_raise( 18 );
   for ( i = start; i < pr->source_len && pr->source[i] != '\n'; i++ )
      ;
   return Str_ncre_TSD( TSD, pr->source + start, i - start );
}

static const struct
{
   const char *name;
   bif func;
} own[] =
{
   { "C2D", fn_c2d }, { "DATE", fn_date }, { "LXA.ERR", fn_err }, { "LXA.TRAP", fn_trap },
   { "RANDOM", fn_random }, { "SOURCELINE", fn_sourceline }, { "STRIP", fn_strip },
   { "TIME", fn_time },
   { "TRUNC", fn_trunc }, { "WORD", fn_word }, { "WORDINDEX", fn_wordindex },
   { "WORDLENGTH", fn_wordlength }, { "X2D", fn_x2d }, { "XRANGE", fn_xrange }
};

void *lxa_arexx_own_bif( const streng *name )
{
   unsigned i;

   for ( i = 0; i < sizeof( own ) / sizeof( own[0] ); i++ )
      if ( (int) strlen( own[i].name ) == name->len && !memcmp( own[i].name, name->value, name->len ) )
         return (void *) own[i].func;
   return NULL;
}
