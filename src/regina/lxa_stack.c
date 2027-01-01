/*
 * lxa_stack.c - the interpreter's stack grows with the nesting depth.
 *
 * Regina recurses in C for every nested function call and expression;
 * ARexx keeps those levels in allocated memory and is limited by memory
 * only.  When a call finds less than RESERVE bytes of stack, it goes on
 * with a new piece of SEGMENT bytes, which is given back when the call
 * returns - or, after an EXIT or a SIGNAL left the calls with longjmp(),
 * by lxa_stack_unwind().
 *
 * This file is part of lxa, not of Regina.  Licensed under the MIT License.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/tasks.h>
#include <proto/exec.h>
#include "lxa_stack.h"

#define SEGMENT 49152
#define RESERVE 12288           /* for what does not check: functions, errors */

struct segment {
    struct segment *prev;
    APTR lower, upper;          /* the bounds to go back to */
};

static struct segment *current, *spare;
char *lxa_stack_limit;          /* go on with a new piece below this */

static void bounds(APTR lower, APTR upper)
{
    struct Task *me = FindTask(NULL);

    Forbid();
    me->tc_SPLower = lower;
    me->tc_SPUpper = upper;
    Permit();
    lxa_stack_limit = (char *)lower + RESERVE;
}

void lxa_stack_init(void)
{
    struct Task *me = FindTask(NULL);

    lxa_stack_limit = (char *)me->tc_SPLower + RESERVE;
}

/* give back the pieces the stack pointer has left */
void lxa_stack_unwind(void)
{
    char here, *sp = &here;
    struct segment *s;

    while ((s = current) && !(sp > (char *)s && sp < (char *)s + SEGMENT)) {
        current = s->prev;
        bounds(s->lower, s->upper);
        if (spare)
            FreeMem(s, SEGMENT);
        else
            spare = s;
    }
}

void lxa_stack_exit(void)
{
    lxa_stack_unwind();
    if (spare)
        FreeMem(spare, SEGMENT);
    spare = NULL;
}

/* fn(a, b, c) on a new piece; *ok is 0 when there is no memory for it */
void *lxa_stack_call(void *(*fn)(void *, void *, void *), void *a, void *b, void *c, int *ok)
{
    struct Task *me = FindTask(NULL);
    struct segment *s = spare;
    void *result;

    spare = NULL;
    if (!s)
        s = AllocMem(SEGMENT, MEMF_PUBLIC);
    *ok = s != NULL;
    if (!s)
        return NULL;
    s->prev = current;
    s->lower = me->tc_SPLower;
    s->upper = me->tc_SPUpper;
    current = s;
    bounds(s + 1, (char *)s + SEGMENT);
    {
        register void *d0 __asm("d0") = (char *)s + SEGMENT;
        register void *d2 __asm("d2") = a;
        register void *d3 __asm("d3") = b;
        register void *d4 __asm("d4") = c;
        register void *a2 __asm("a2") = (void *)fn;
        /* d5 survives the call: the old stack pointer */
        __asm volatile("move.l %%sp,%%d5\n\tmove.l %%d0,%%sp\n\t"
                       "move.l %%d4,-(%%sp)\n\tmove.l %%d3,-(%%sp)\n\tmove.l %%d2,-(%%sp)\n\t"
                       "jsr (%%a2)\n\tmove.l %%d5,%%sp"
                       : "+d"(d0)
                       : "d"(d2), "d"(d3), "d"(d4), "a"(a2)
                       : "d1", "d5", "a0", "a1", "cc", "memory");
        result = d0;
    }
    lxa_stack_unwind();
    return result;
}
