/*
 * Probe: AddDevice(), RemDevice(), AddLibrary(), RemLibrary(),
 * AddResource(), RemResource(): places in the lists, checksums, flags, and
 * what removing an open device or library does.  (3.1 leaves ln_Type alone;
 * lxa sets it, for its own libraries.)
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <exec/libraries.h>
#include <exec/devices.h>
#include <exec/io.h>
#include <exec/errors.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

static LONG opens, closes, expunges;

static void d_open(register struct Library *l __asm("a6"), register struct IORequest *io __asm("a1"), register LONG u __asm("d0"))
{
    opens++;
    l->lib_OpenCnt++;
    l->lib_Flags &= ~LIBF_DELEXP;
    io->io_Error = 0;
    io->io_Unit = (struct Unit *)u;
}
static LONG d_close(register struct Library *l __asm("a6"), register struct IORequest *io __asm("a1")) { closes++; l->lib_OpenCnt--; return 0; }
static LONG d_exp(register struct Library *l __asm("a6"))
{
    expunges++;
    if (l->lib_OpenCnt) { l->lib_Flags |= LIBF_DELEXP; return 0; }
    Remove(&l->lib_Node);
    return 0;
}
static LONG d_null(void) { return 0; }
static struct Library *l_open(register struct Library *l __asm("a6")) { opens++; l->lib_OpenCnt++; return l; }
static LONG l_close(register struct Library *l __asm("a6")) { closes++; l->lib_OpenCnt--; return 0; }

static void inlist(const char *t, struct List *l, struct Library *x)
{
    struct Node *n = FindName(l, (STRPTR)x->lib_Node.ln_Name);

    probe_s(t);
    probe_s(": ");
    probe_dec(n == &x->lib_Node);
    probe_ch(' '); probe_dec(x->lib_Flags);
    probe_ch(' '); probe_dec(x->lib_Sum != 0);
    probe_ch(' '); probe_dec(x->lib_OpenCnt);
    probe_ch(' '); probe_dec(opens); probe_dec(closes); probe_dec(expunges);
    probe_ch('\n');
}

int main(void)
{
    static const APTR df[] = { (APTR)d_open, (APTR)d_close, (APTR)d_exp, (APTR)d_null, (APTR)d_null, (APTR)d_null, (APTR)-1 };
    static const APTR lf[] = { (APTR)l_open, (APTR)l_close, (APTR)d_exp, (APTR)d_null, (APTR)-1 };
    struct Library *d, *l, *l2;
    struct MsgPort *mp = CreateMsgPort();
    struct IORequest *io = CreateIORequest(mp, sizeof(struct IOStdReq));
    static struct Node res;

    d = MakeLibrary((APTR)df, NULL, NULL, sizeof(struct Library), 0);
    d->lib_Node.ln_Name = "probe.device";
    d->lib_Version = 3;
    d->lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
    AddDevice((struct Device *)d);
    inlist("AddDevice", &SysBase->DeviceList, d);
    probe_dec(OpenDevice((STRPTR)"probe.device", 7, io, 0));
    probe_ch(' '); probe_dec((LONG)io->io_Unit); probe_ch(' '); probe_dec(io->io_Device == (struct Device *)d);
    probe_ch('\n');
    inlist("OpenDevice", &SysBase->DeviceList, d);
    RemDevice((struct Device *)d);
    inlist("RemDevice, open", &SysBase->DeviceList, d);
    CloseDevice(io);
    inlist("CloseDevice", &SysBase->DeviceList, d);
    probe_dec(io->io_Device == (struct Device *)-1); probe_dec(io->io_Unit == (struct Unit *)-1); probe_ch('\n');
    RemDevice((struct Device *)d);
    inlist("RemDevice", &SysBase->DeviceList, d);
    probe_dec(OpenDevice((STRPTR)"probe.device", 0, io, 0)); probe_ch('\n');

    opens = closes = expunges = 0;
    l = MakeLibrary((APTR)lf, NULL, NULL, sizeof(struct Library), 0);
    l->lib_Node.ln_Name = "probe.library";
    l->lib_Version = 3;
    l->lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
    AddLibrary(l);
    inlist("AddLibrary", &SysBase->LibList, l);
    probe_dec(OpenLibrary((STRPTR)"probe.library", 4) != 0);
    l2 = OpenLibrary((STRPTR)"probe.library", 3);
    probe_dec(l2 == l); probe_ch('\n');
    inlist("OpenLibrary", &SysBase->LibList, l);
    RemLibrary(l); probe_ch('\n');
    inlist("RemLibrary, open", &SysBase->LibList, l);
    CloseLibrary(l2);
    inlist("CloseLibrary", &SysBase->LibList, l);
    RemLibrary(l);
    inlist("RemLibrary", &SysBase->LibList, l);
    CloseLibrary(NULL);

    res.ln_Name = "probe.resource";
    AddResource(&res);
    probe_dec(OpenResource((STRPTR)"probe.resource") == (APTR)&res);
    probe_ch(' '); probe_dec(res.ln_Type); probe_ch(' ');
    RemResource(&res);
    probe_dec(OpenResource((STRPTR)"probe.resource") != 0);
    probe_ch('\n');
    DeleteIORequest(io);
    DeleteMsgPort(mp);
    return 0;
}
