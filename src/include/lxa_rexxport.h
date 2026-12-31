/*
 * lxa_rexxport.h - the message ports of rexxsupport.library's OPENPORT()
 *
 * Shared by the library (src/rom/lxa_rexxsupport.c), the interpreter
 * (sys/System/ARexx.c closes what a program leaves open) and SYS:Rexxc/HI
 * (wakes programs in WAITPKT()).  As on 3.1 a port knows the packets
 * GETPKT() took from it: closing the port answers them, and those still
 * queued, with return code 10.
 *
 * Include after the prototypes of exec.
 *
 * Copyright (C) 2026 by G. Bartsch. Licensed under the MIT License.
 */
#ifndef LXA_REXXPORT_H
#define LXA_REXXPORT_H

#include <exec/execbase.h>
#include <exec/memory.h>
#include <exec/ports.h>
#include <rexx/storage.h>

#define LXA_REXXPORT_MAGIC 0x4c585250UL     /* LXRP */

struct LxaRexxPort
{
    struct MsgPort rp_Port;     /* ln_Name points to rp_Name */
    UWORD          rp_Pad;
    ULONG          rp_Magic;
    ULONG          rp_Size;     /* of this allocation */
    struct MinList rp_Taken;    /* packets not answered yet */
    char           rp_Name[1];
};

/* the OPENPORT() port behind a node of the public port list, or NULL */
static inline struct LxaRexxPort *lxa_rexxport(struct Node *n)
{
    struct LxaRexxPort *rp = (struct LxaRexxPort *)n;

    return n->ln_Name == rp->rp_Name && rp->rp_Magic == LXA_REXXPORT_MAGIC ? rp : NULL;
}

static inline void lxa_rexxport_fail(struct Message *m)
{
    /* not in a message too short to be a RexxMsg */
    if (!m->mn_Length || m->mn_Length >= (UWORD)&((struct RexxMsg *)0)->rm_Args[0]) {
        ((struct RexxMsg *)m)->rm_Result1 = 10;
        ((struct RexxMsg *)m)->rm_Result2 = 0;
    }
    ReplyMsg(m);
}

/* close a port of the calling task */
static inline void lxa_rexxport_close(struct LxaRexxPort *rp)
{
    struct Message *m;

    Forbid();
    RemPort(&rp->rp_Port);
    while ((m = (struct Message *)RemHead((struct List *)&rp->rp_Taken)))
        lxa_rexxport_fail(m);
    while ((m = GetMsg(&rp->rp_Port)))
        lxa_rexxport_fail(m);
    Permit();
    FreeSignal(rp->rp_Port.mp_SigBit);
    rp->rp_Magic = 0;
    FreeMem(rp, rp->rp_Size);
}

/* close every port the calling task has left open */
static inline void lxa_rexxport_close_all(struct ExecBase *sysbase)
{
    struct Node *n;
    struct Task *me = FindTask(NULL);

    Forbid();
    n = sysbase->PortList.lh_Head;
    while (n->ln_Succ) {
        struct LxaRexxPort *rp = lxa_rexxport(n);

        n = n->ln_Succ;
        if (rp && rp->rp_Port.mp_SigTask == me)
            lxa_rexxport_close(rp);
    }
    Permit();
}

/* wake every program waiting in WAITPKT() */
static inline void lxa_rexxport_wake_all(struct ExecBase *sysbase)
{
    struct Node *n;

    Forbid();
    for (n = sysbase->PortList.lh_Head; n->ln_Succ; n = n->ln_Succ) {
        struct LxaRexxPort *rp = lxa_rexxport(n);

        if (rp)
            Signal(rp->rp_Port.mp_SigTask, 1UL << rp->rp_Port.mp_SigBit);
    }
    Permit();
}

#endif
