/*
 * Probe: keys that answer a system requester (EasyRequest): Left-Amiga with
 * V, B and others, Return and Esc, with one, two and three gadgets.
 */
#include <exec/types.h>
#include <exec/io.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/intuition_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
static struct IOStdReq *in;

static void key(UWORD code, UWORD qual)
{
    static struct InputEvent ie;
    WORD i;

    for (i = 0; i < 2; i++) {
        memset(&ie, 0, sizeof(ie));
        ie.ie_Class = IECLASS_RAWKEY;
        ie.ie_Code = code | (i ? IECODE_UP_PREFIX : 0);
        ie.ie_Qualifier = qual;
        in->io_Command = IND_WRITEEVENT; in->io_Data = &ie; in->io_Length = sizeof(ie);
        DoIO((struct IORequest *)in);
    }
    Delay(4);
}

static const struct { const char *name; UWORD code, qual; } keys[] = {
    { "LAmiga-V", 0x34, IEQUALIFIER_LCOMMAND }, { "LAmiga-B", 0x35, IEQUALIFIER_LCOMMAND },
    { "LAmiga-N", 0x36, IEQUALIFIER_LCOMMAND }, { "LAmiga-Shift-V", 0x34, IEQUALIFIER_LCOMMAND | IEQUALIFIER_LSHIFT },
    { "RAmiga-V", 0x34, IEQUALIFIER_RCOMMAND }, { "V", 0x34, 0 }, { "Return", 0x44, 0 }, { "Esc", 0x45, 0 },
    { "Ctrl-C", 0x33, IEQUALIFIER_CONTROL },
};

static void run(const char *gadgets)
{
    struct EasyStruct es = { sizeof(es), 0, (UBYTE *)"T", (UBYTE *)"Body", NULL };
    struct Window *w;
    WORD i;

    es.es_GadgetFormat = (UBYTE *)gadgets;
    P_SECTION(gadgets);
    for (i = 0; i < 9; i++) {
        ULONG idcmp = 0;
        LONG r;

        w = BuildEasyRequestArgs(NULL, &es, 0, NULL);
        if (!w || w == (struct Window *)1)
            return;
        Delay(4);
        key(keys[i].code, keys[i].qual);
        r = SysReqHandler(w, &idcmp, FALSE);
        probe_s(keys[i].name); probe_s(": "); probe_dec(r); probe_s(" idcmp "); probe_hex(idcmp, 8); probe_ch('\n');
        FreeSysRequest(w);
    }
}

int main(void)
{
    struct MsgPort *port = CreatePort(NULL, 0);

    IntuitionBase = OpenLibrary("intuition.library", 37);
    in = (struct IOStdReq *)CreateExtIO(port, sizeof(struct IOStdReq));
    if (!IntuitionBase || !in || OpenDevice("input.device", 0, (struct IORequest *)in, 0))
        return 20;
    run("OK");
    run("Yes|No");
    run("One|Two|Three");
    CloseDevice((struct IORequest *)in);
    probe_flush();
    return 0;
}
