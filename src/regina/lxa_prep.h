/*
 * lxa_prep.h - clause preparation for ARexx programs (lxa_prep.c).
 *
 * This file is part of lxa, not of Regina.
 * Copyright (C) 2026 by G. Bartsch. Licensed under the MIT License.
 */
#ifndef LXA_PREP_H
#define LXA_PREP_H

typedef struct {
   long out;            /* offset in the prepared text */
   long start, end;     /* offsets in the source */
   int line;
   short depth;         /* static nesting, for TRACE */
   short unclosed;      /* a DO or SELECT without END */
   short forced;        /* Regina rejects this clause: the ARexx error */
} lxa_clause;

typedef struct lxa_program {
   struct lxa_program *next;
   const char *source;  /* the program as written */
   long source_len;
   char *text;          /* the text for Regina */
   long text_len;
   lxa_clause *clauses;
   int nclauses, maxclauses;
   void *loaded;        /* the streng Regina parsed */
   int error_line;
   int interpret;       /* the string of an INTERPRET */
   int want_then;       /* scanner state */
   int wrap;            /* INTERPRET: a BREAK outside every DO */
} lxa_program;

/* prepare pr->source; returns an ARexx error that stops the program
 * before it starts (3, 5, 6) or 0 */
int lxa_prep( lxa_program *pr );
lxa_clause *lxa_prep_find( const lxa_program *pr, int line, int col );
int lxa_prep_show( const lxa_program *pr, const lxa_clause *cl, char *buf, int max );

#endif
