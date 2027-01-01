/* lxa_stack.h - see lxa_stack.c.  Part of lxa, MIT License. */
#ifndef LXA_STACK_H
#define LXA_STACK_H

extern char *lxa_stack_limit;

void lxa_stack_init(void);      /* at the start of the process */
void lxa_stack_exit(void);
void lxa_stack_unwind(void);    /* after a longjmp() */
void *lxa_stack_call(void *(*fn)(void *, void *, void *), void *a, void *b, void *c, int *ok);

static inline int lxa_stack_low(void)
{
    char here;
    return &here < lxa_stack_limit;
}

/* go on with <call> on a new piece of stack */
#define LXA_STACK_GROW(type, fn, a, b, c)                                    \
    if (lxa_stack_low()) {                                                   \
        int lxa_ok;                                                          \
        type *lxa_r = (type *)lxa_stack_call((void *(*)(void *, void *, void *))(fn), \
                                             (void *)(a), (void *)(b), (void *)(c), &lxa_ok); \
        if (lxa_ok)                                                          \
            return lxa_r;                                                    \
        exiterror(ERR_STORAGE_EXHAUSTED, 0);                                 \
    }
#endif
