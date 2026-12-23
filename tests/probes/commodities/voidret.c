/*
 * Probe: what the VOID functions of commodities.library leave in D0.
 * The autodocs declare AttachCxObj, EnqueueCxObj, InsertCxObj,
 * RemoveCxObj, SetFilter, SetFilterIX, SetTranslate and ClearCxObjError
 * VOID, but programs test D0 after them: Fred Fish 646 KCommodity returns
 * AttachCxObj's D0 from the routine that builds its CUSTOM filter and
 * gives up ("Filter for CUSTOM handler could not be set up") when it is 0.
 * Each call is made with D0 preset to a sentinel; the probe reports D0
 * relative to the objects passed in.  (EnqueueCxObj, InsertCxObj,
 * RemoveCxObj, SetFilterIX and SetTranslate also leave values: roadmap.)
 */
#include <exec/types.h>
#include <exec/libraries.h>
#include <exec/ports.h>
#include <libraries/commodities.h>
#include <devices/inputevent.h>
#include <clib/exec_protos.h>
#include <clib/commodities_protos.h>
#include <inline/exec.h>
#include <inline/commodities.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct Library *CxBase = NULL;

#define SENTINEL 0x5a5a5a5aUL

static ULONG call2(LONG lvo, APTR a0, APTR a1, APTR a2arg)
{
    register struct Library *a6 __asm("a6") = CxBase;
    register APTR ra0 __asm("a0") = a0;
    register APTR ra1 __asm("a1") = a1;
    register APTR ra2 __asm("a2") = a2arg;
    register ULONG ra3 __asm("a3") = (ULONG)CxBase + lvo;
    register ULONG rd0 __asm("d0");

    __asm__ volatile(
        "move.l #0x5a5a5a5a,d0\n\t"
        "jsr (a3)\n"
        : "=r"(rd0), "+r"(ra0), "+r"(ra1)
        : "r"(a6), "r"(ra2), "r"(ra3)
        : "d1", "cc", "memory");
    return rd0;
}

static void report(const char *label, ULONG d0, APTR p1, APTR p2)
{
    probe_s(label);
    probe_s(": D0 ");
    if (d0 == 0)
        probe_s("0");
    else if (d0 == SENTINEL)
        probe_s("unchanged");
    else if (p1 && d0 == (ULONG)p1)
        probe_s("= first object");
    else if (p2 && d0 == (ULONG)p2)
        probe_s("= second object");
    else if (p1 && d0 > (ULONG)p1 && d0 < (ULONG)p1 + 4096) {
        probe_s("= first object + ");
        probe_dec((LONG)(d0 - (ULONG)p1));
    } else if (p2 && d0 > (ULONG)p2 && d0 < (ULONG)p2 + 4096) {
        probe_s("= second object + ");
        probe_dec((LONG)(d0 - (ULONG)p2));
    } else if (d0 < 256) {
        probe_s("small ");
        probe_dec((LONG)d0);
    } else
        probe_s("other non-zero");
    probe_ch('\n');
}

static struct InputXpression ix = { IX_VERSION, IECLASS_RAWKEY, 0, 0, 0, 0 };
static struct InputEvent ie;

int main(void)
{
    struct NewBroker nb;
    struct MsgPort *port;
    CxObj *broker, *f1, *f2, *f3, *t;
    LONG err = 0;

    CxBase = OpenLibrary((STRPTR)"commodities.library", 37);
    if (!CxBase) {
        probe_s("no commodities.library\n");
        probe_flush();
        return 0;
    }
    port = CreateMsgPort();
    nb.nb_Version = NB_VERSION;
    nb.nb_Name = (STRPTR)"ProbeVoidRet";
    nb.nb_Title = (STRPTR)"Probe voidret";
    nb.nb_Descr = (STRPTR)"D0 of VOID functions";
    nb.nb_Unique = NBU_UNIQUE;
    nb.nb_Flags = 0;
    nb.nb_Pri = 0;
    nb.nb_Port = port;
    nb.nb_ReservedChannel = 0;
    broker = CxBroker(&nb, &err);
    f1 = CxFilter(NULL);
    f2 = CxFilter(NULL);
    f3 = CxFilter(NULL);
    t = CxTranslate(NULL);

    P_SECTION("D0 after VOID commodities functions");
    P_NULL("broker", broker);
    report("AttachCxObj(broker, filter)", call2(-84, broker, f1, NULL), broker, f1);
    report("SetFilter(filter, \"rawkey a\")", call2(-120, f1, (APTR)"rawkey a", NULL), f1, NULL);
    report("ClearCxObjError(filter)", call2(-72, f1, NULL, NULL), f1, NULL);
    report("AttachCxObj(NULL, filter)", call2(-84, NULL, f3, NULL), NULL, f3);
    report("AttachCxObj(filter, NULL)", call2(-84, f1, NULL, NULL), f1, NULL);
    P_LONG("CxObjError(filter)", CxObjError(f1));

    DeleteCxObj(t);
    DeleteCxObjAll(broker);
    if (port)
        DeleteMsgPort(port);
    CloseLibrary(CxBase);
    probe_flush();
    return 0;
}
