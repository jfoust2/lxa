/*
 * lxa_arexx.h - the ARexx personality of Regina in lxa (Phase 250).
 *
 * lxa_hooks.c (Regina side, called from the LXA_AMIGA patches in Regina's
 * sources) and sys/System/ARexx.c (AmigaOS side: packets, ports, lists)
 * talk through these functions.  Not part of Regina.
 *
 * Copyright (C) 2026 by G. Bartsch. Licensed under the MIT License.
 */
#ifndef LXA_AREXX_H
#define LXA_AREXX_H

/* ---- ARexx.c (AmigaOS side) ------------------------------------------ */

/* the source line <lineno> of the running program (NULL: unknown) */
const char *lxa_ax_line(int lineno, int *len);
/* OPTIONS: RESULTS, FAILAT, PROMPT */
void lxa_ax_set_results(int on);
void lxa_ax_set_failat(long failat);
void lxa_ax_set_prompt(const char *s, int len);
void lxa_ax_reset_options(void);
/* SHOW('P'|'L'|'C', name): 1/0; without a name: a malloc()ed list */
int lxa_ax_show(char opt, const char *name, int len);
char *lxa_ax_show_list(char opt, const char *sep, int seplen);
/* "1 called resolved ext host" for PARSE SOURCE (file: the program file) */
const char *lxa_ax_source(const char *file, int len);
/* poll Ctrl-C/HI and TS/TE: LXA_AX_HALT, LXA_AX_TRACE_ON, LXA_AX_TRACE_OFF */
#define LXA_AX_HALT      1
#define LXA_AX_TRACE_ON  2
#define LXA_AX_TRACE_OFF 4
int lxa_ax_poll(void);
/* of the signals Ctrl-C..Ctrl-F in <mask> (bits 0-3), those received */
int lxa_ax_breaks(int mask);
/* find an external program (cwd, then REXX:); 1 when <buf> names a
 * program file that starts with a comment */
int lxa_ax_locate(const char *name, int len, char *buf, int bufsize);

/* ---- lxa_hooks.c (Regina side) ---------------------------------------- */

/* the ARexx error code of a Regina error; -1: not an error on ARexx */
int lxa_arexx_error_code(int errorno, int suberrorno, int lineno);
/* force the code of the next exiterror() (host and library errors) */
void lxa_arexx_raise(int code);
/* the error that ended the program (0: none, -1: silent end) */
extern int lxa_arexx_errcode;
/* is <name> an ARexx built-in function? */
int lxa_arexx_bif(const char *name, int len);
/* "+++ Error N in line L: text" */
void lxa_arexx_report(int code, int lineno, int signtype);

#define LXA_AREXX_VERSION "ARexx V1.15 68070 68881 PAL 50HZ"

#ifdef __REXX_H_INCLUDED
#include "lxa_prep.h"
#include "lxa_stack.h"
/* Regina-internal hooks (lxa_hooks.c) */
streng *lxa_arexx_show( tsd_t *TSD, char opt, const streng *name, const streng *sep );
streng *lxa_arexx_source( tsd_t *TSD, const char *invoked );
void lxa_arexx_options( tsd_t *TSD, streng *opts );
void lxa_arexx_poll( tsd_t *TSD );
streng *lxa_arexx_find_routine( const tsd_t *TSD, const char *inname, FILE **fp );
void lxa_arexx_command_done( tsd_t *TSD, const streng *cmd, int rc_code,
                             const streng *rc_value, cnodeptr thisptr );
/* loading programs through lxa_prep() */
const lxa_program *lxa_arexx_program( const tsd_t *TSD );
void lxa_arexx_fetch( tsd_t *TSD, const char *s, long len, internal_parser_type *result );
void lxa_arexx_fetch_file( tsd_t *TSD, FILE *fp, internal_parser_type *result );
streng *lxa_arexx_fetch_interpret( tsd_t *TSD, streng *string, internal_parser_type *result );
void lxa_arexx_parse_error( tsd_t *TSD, int errorno, int sub );
int lxa_arexx_parse_failed( void );
/* TRACE */
void lxa_arexx_traceline( tsd_t *TSD, const treenode *n, char tch, int offset,
                          void (*out)( tsd_t *, const streng * ) );
void lxa_arexx_tracevalue( tsd_t *TSD, const char *s, int slen, char type,
                           void (*out)( tsd_t *, const streng * ) );
void lxa_arexx_tracevalue_bool( tsd_t *TSD, int value );
/* is the current PARSE VALUE a PARSE NUMERIC in the program? */
int lxa_arexx_parse_numeric( tsd_t *TSD );
void lxa_arexx_conditions( tsd_t *TSD, int change );
extern int lxa_arexx_do_limits;
extern int lxa_arexx_err_line;          /* the next error's line, if not 0 */
extern unsigned long lxa_arexx_clauses; /* clauses and DO rounds so far */
int lxa_arexx_is_term( const tsd_t *TSD, const treenode *n );
void lxa_arexx_trace_number( tsd_t *TSD, const num_descr *num );
void lxa_arexx_trace_command( tsd_t *TSD, const streng *cmd );
/* lxa_bifs.c: the function ARexx rules differ for, or NULL */
void *lxa_arexx_own_bif( const streng *name );
#endif

#endif
