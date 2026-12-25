/*
 * Probe: WaitForChar() on CON: and RAW: windows with keys that the probe
 * types through input.device.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/io.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <dos/dos.h>
#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

static struct IOStdReq *in;

static void key(UWORD code)
{
    static struct InputEvent ie;
    WORD i;

    for (i = 0; i < 2; i++) {
        ie.ie_NextEvent = NULL;
        ie.ie_Class = IECLASS_RAWKEY;
        ie.ie_SubClass = 0;
        ie.ie_Code = code | (i ? IECODE_UP_PREFIX : 0);
        ie.ie_Qualifier = 0;
        ie.ie_position.ie_addr = NULL;
        in->io_Command = IND_WRITEEVENT;
        in->io_Data = &ie;
        in->io_Length = sizeof(ie);
        DoIO((struct IORequest *)in);
    }
}

static void wait(BPTR f, const char *what, LONG us)
{
    probe_s(what); probe_s(": WaitForChar "); probe_s(WaitForChar(f, us) ? "yes\n" : "no\n");
}

static void rd(BPTR f)
{
    static char b[40];
    LONG n = Read(f, b, sizeof(b)), i;

    probe_s("Read "); probe_dec(n); probe_ch(':');
    for (i = 0; i < n; i++) { probe_ch(' '); probe_hex((UBYTE)b[i], 2); }
    probe_ch('\n');
}

static void timed(BPTR f, LONG us)
{
    struct DateStamp a, b;
    LONG t;

    DateStamp(&a);
    WaitForChar(f, us);
    DateStamp(&b);
    t = (b.ds_Minute - a.ds_Minute) * 3000 + b.ds_Tick - a.ds_Tick;
    probe_s("waits its time without a key: "); probe_s(t >= us / 20000 - 1 && t <= us / 20000 + 10 ? "yes\n" : "no\n");
}

int main(void)
{
    struct MsgPort *port = CreatePort(NULL, 0);
    BPTR f;

    in = (struct IOStdReq *)CreateExtIO(port, sizeof(struct IOStdReq));
    if (!in || OpenDevice("input.device", 0, (struct IORequest *)in, 0))
        return 20;

    P_SECTION("RAW:");
    f = Open("RAW:0/20/300/60/wait", MODE_NEWFILE);
    Delay(20);
    wait(f, "nothing typed, 0", 0);
    timed(f, 500000);
    key(0x20);                                  /* a */
    wait(f, "a typed", 200000);
    wait(f, "again", 0);
    rd(f);
    wait(f, "after reading", 0);
    key(0x35); key(0x44);                       /* b, Return */
    wait(f, "b Return typed", 200000);
    Delay(5);
    rd(f);
    key(0x4c);                                  /* cursor up */
    wait(f, "cursor up typed", 200000);
    rd(f);
    Close(f);

    P_SECTION("CON:");
    f = Open("CON:0/20/300/60/wait", MODE_NEWFILE);
    Delay(20);
    wait(f, "nothing typed, 0", 0);
    key(0x20);
    wait(f, "a typed", 200000);
    key(0x44);
    wait(f, "Return typed", 200000);
    wait(f, "again", 0);
    rd(f);
    wait(f, "after reading", 0);
    key(0x20); key(0x44); key(0x35); key(0x44);
    wait(f, "a Return b Return typed", 200000);
    rd(f);
    wait(f, "one line read", 0);
    rd(f);
    wait(f, "both read", 0);
    SetMode(f, 1);
    key(0x20);
    wait(f, "SetMode raw, a typed", 200000);
    rd(f);
    Close(f);
    CloseDevice((struct IORequest *)in);
    DeleteExtIO((struct IORequest *)in);
    DeletePort(port);
    return 0;
}
