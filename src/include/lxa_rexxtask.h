/*
 * lxa_rexxtask.h - the task block of a running ARexx program.
 *
 * rm_TaskBlock of the packets a program sends points to a struct
 * RexxTask, as on AmigaOS: hosts save two fields of it while they set a
 * variable (rexxvars.o of amiga.lib).  Behind it stand lxa's own fields,
 * through which rexxsyslib.library reaches the interpreter's variables
 * (CurrentEnv, EnterSymbol, SetValue, FetchValue) and keeps the memory
 * of the program (GetSpace with an environment).
 *
 * Copyright (C) 2026 by G. Bartsch. Licensed under the MIT License.
 */
#ifndef LXA_REXXTASK_H
#define LXA_REXXTASK_H

#include <exec/ports.h>
#include <rexx/storage.h>

#define LXA_REXXTASK_MAGIC 0x4c584152UL

struct LxaVarRequest
{
    struct Message  m;          /* replied when done */
    BOOL            set;
    struct NexxStr *name;
    const char     *value;      /* result of a fetch: NULL = not set */
    ULONG           length;
};

/* memory of the program, freed when it ends */
struct LxaRexxMem
{
    struct MinNode node;
    ULONG          size;        /* with this header */
    ULONG          pad;
};

struct LxaRexxTask
{
    struct RexxTask rt;
    ULONG           magic;
    struct Task    *task;       /* the interpreter's process */
    struct MsgPort *port;       /* where it waits for its hosts */
    void          (*handle)(struct LxaVarRequest *);    /* in its process */
    APTR            a4;         /* data base for handle() */
    struct MinList  mem;
};

#endif
