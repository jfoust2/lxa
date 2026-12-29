/*
 * Probe: StrToLong(), StrToDate()/DateToStr(), ReadItem(), local and global
 * variables, ExNext() while files are deleted, AddSegment()/FindSegment(),
 * and MakeDosEntry()/AddDosEntry()/FindDosEntry().
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/datetime.h>
#include <dos/rdargs.h>
#include <dos/var.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

static char buf[300];

static void q(const char *s)
{
    probe_ch('"');
    for (; *s; s++)
        if (*s < ' ') {
            probe_ch('^');
            probe_ch(*s + '@');
        } else
            probe_ch(*s);
    probe_ch('"');
}

static void res(LONG v)
{
    LONG e = IoErr();

    probe_dec(v);
    probe_s(" IoErr ");
    probe_dec(e);
    SetIoErr(0);
}

static void numbers(void)
{
    static const char *t[] = { "0", "12", "-12", "+12", " 12", "\t12", "12 ", "12a", "a12", "", " ", "-", "+", "--1", "- 1",
        "2147483647", "2147483648", "2147483650", "2684354559", "2684354560", "2700000000", "3000000000", "4000000000", "4294967279", "4294967280", "4294967289", "4294967290", "4294967291", "4294967294", "4294967295", "4294967296", "-2147483648", "99999999999", "0x10", "$10", "007", "1.5", "\n5" };
    int i;

    for (i = 0; i < sizeof t / sizeof *t; i++) {
        LONG v = 77;
        LONG n;

        SetIoErr(0);
        n = StrToLong((STRPTR)t[i], &v);
        q(t[i]);
        probe_s(" -> ");
        probe_dec(v);
        probe_s(", ");
        res(n);
        probe_ch('\n');
    }
}

static void dates(void)
{
    static const struct { UBYTE f; const char *d, *t; } a[] = {
        { FORMAT_DOS, "21-Dec-92", "10:20:30" }, { FORMAT_DOS, "1-jan-78", "00:00:00" }, { FORMAT_DOS, "31-Dec-77", NULL }, { FORMAT_DOS, "30-Dec-77", NULL }, { FORMAT_DOS, "31-Dec-45", NULL }, { FORMAT_DOS, "1-Jan-46", NULL },
        { FORMAT_DOS, "29-Feb-93", NULL }, { FORMAT_DOS, "29-Feb-92", NULL }, { FORMAT_DOS, "01-Foo-92", NULL },
        { FORMAT_DOS, "21-December-92", NULL }, { FORMAT_DOS, "21-Dec-1992", NULL }, { FORMAT_DOS, "21-Dec-05", NULL },
        { FORMAT_DOS, "Today", NULL }, { FORMAT_DOS, "tomorrow", NULL }, { FORMAT_DOS, "Yesterday", NULL }, { FORMAT_DOS, "Monday", NULL },
        { FORMAT_DOS, "", NULL }, { FORMAT_DOS, NULL, "10:20" }, { FORMAT_DOS, NULL, "10" }, { FORMAT_DOS, NULL, "25:00:00" },
        { FORMAT_DOS, NULL, "10:60:00" }, { FORMAT_DOS, NULL, "1:2:3" }, { FORMAT_DOS, NULL, "" }, { FORMAT_DOS, " 21-Dec-92", " 10:20:30" },
        { FORMAT_INT, "92-12-21", NULL }, { FORMAT_USA, "12-21-92", NULL }, { FORMAT_CDN, "21-12-92", NULL }, { FORMAT_USA, "21-12-92", NULL },
        { FORMAT_DOS, "21 Dec 92", NULL }, { FORMAT_DOS, "21/Dec/92", NULL }, { FORMAT_DOS, "21-12-92", NULL }, { 9, "21-Dec-92", NULL } };
    static const struct DateStamp ds[] = { { 0, 0, 0 }, { 5000, 600, 100 }, { 8036, 1439, 2999 }, { 36523, 1439, 2999 }, { 36524, 0, 0 }, { 46000, 0, 0 }, { 5000, 1440, 0 },
        { 5000, 0, 3000 }, { -1, 0, 0 } };
    static char day[LEN_DATSTRING], date[LEN_DATSTRING], tim[LEN_DATSTRING];
    struct DateTime dt;
    struct DateStamp now;
    int i, f;

    DateStamp(&now);
    for (i = 0; i < sizeof a / sizeof *a; i++) {
        LONG v;

        dt.dat_Stamp.ds_Days = dt.dat_Stamp.ds_Minute = dt.dat_Stamp.ds_Tick = 7;
        dt.dat_Format = a[i].f;
        dt.dat_Flags = 0;
        dt.dat_StrDay = NULL;
        dt.dat_StrDate = (STRPTR)a[i].d;
        dt.dat_StrTime = (STRPTR)a[i].t;
        v = StrToDate(&dt);
        probe_dec(a[i].f);
        probe_ch(' ');
        if (a[i].d) q(a[i].d); else probe_s("no date");
        probe_ch(' ');
        if (a[i].t) q(a[i].t); else probe_s("no time");
        probe_s(" -> ");
        probe_dec(v);
        if (v) {
            LONG d = dt.dat_Stamp.ds_Days;

            probe_ch(' ');
            if (d >= now.ds_Days - 8 && d <= now.ds_Days + 8) {
                probe_s("today");
                if (d != now.ds_Days && !(a[i].d && a[i].d[0] == 'M')) {
                    probe_ch(d < now.ds_Days ? '-' : '+');
                    probe_dec(d < now.ds_Days ? now.ds_Days - d : d - now.ds_Days);
                }
            } else
                probe_dec(d);
            probe_ch('/');
            probe_dec(dt.dat_Stamp.ds_Minute);
            probe_ch('/');
            probe_dec(dt.dat_Stamp.ds_Tick);
        }
        probe_ch('\n');
    }
    for (i = 0; i < sizeof ds / sizeof *ds; i++)
        for (f = 0; f < 5; f++) {
            LONG v;

            day[0] = date[0] = tim[0] = 0;
            dt.dat_Stamp = ds[i];
            dt.dat_Format = f;
            dt.dat_Flags = 0;
            dt.dat_StrDay = (STRPTR)day;
            dt.dat_StrDate = (STRPTR)date;
            dt.dat_StrTime = (STRPTR)tim;
            v = DateToStr(&dt);
            probe_dec(ds[i].ds_Days);
            probe_ch('/');
            probe_dec(ds[i].ds_Minute);
            probe_ch('/');
            probe_dec(ds[i].ds_Tick);
            probe_s(" format ");
            probe_dec(f);
            probe_s(" -> ");
            probe_dec(v);
            if (v) {
                probe_ch(' ');
                q(day);
                q(date);
                q(tim);
            }
            probe_ch('\n');
        }
}

static void items(void)
{
    static const char *t[] = { "a b", "\"a b\" c", "\"a*\"b\"", "\"a*nb\"", "\"a*eb\"", "\"a**b\"", "\"a*xb\"", "\"open", "a=b", "=b", "a;c", ";c",
        "a\nb", "  a", "\ta", "", "\n", "toolongitem x", "a\"b c\"", "\"\"", "\"a\"b", "*\"a" };
    int i, k;

    for (i = 0; i < sizeof t / sizeof *t; i++) {
        struct CSource cs;

        cs.CS_Buffer = (STRPTR)t[i];
        for (k = 0; t[i][k]; k++)
            ;
        cs.CS_Length = k;
        cs.CS_CurChr = 0;
        q(t[i]);
        probe_ch(':');
        for (k = 0; k < 4; k++) {
            LONG v;

            buf[0] = 0;
            v = ReadItem((STRPTR)buf, 8, &cs);
            probe_ch(' ');
            probe_dec(v);
            q(buf);
            probe_ch('@');
            probe_dec(cs.CS_CurChr);
            if (v == ITEM_NOTHING || v == ITEM_ERROR)
                break;
        }
        probe_ch('\n');
    }
}

static void get(const char *n, LONG len, ULONG fl)
{
    LONG v, i;

    for (i = 0; i < 40; i++)
        buf[i] = '#';
    buf[40] = 0;
    SetIoErr(0);
    v = GetVar((STRPTR)n, (STRPTR)buf, len, fl);
    probe_s("  GetVar ");
    probe_s(n);
    probe_s(" len ");
    probe_dec(len);
    probe_s(" flags ");
    probe_hex(fl, 4);
    probe_s(" -> ");
    res(v);
    probe_ch(' ');
    for (i = 0; i < 12; i++)
        probe_ch(buf[i] ? buf[i] < ' ' ? '^' : buf[i] : '0');
    probe_ch('\n');
}

/* (with GVF_DONT_NULL_TERM and room to spare 3.1 also returns one byte from
 * behind a local variable: not tested) */
static void vars(void)
{
    struct LocalVar *lv;

    probe_s("SetVar "); res(SetVar("pv", "local\nline", -1, GVF_LOCAL_ONLY)); probe_ch('\n');
    probe_s("SetVar global "); res(SetVar("pv", "global", -1, GVF_GLOBAL_ONLY)); probe_ch('\n');
    get("pv", 40, 0);
    get("pv", 40, GVF_GLOBAL_ONLY);
    get("pv", 40, GVF_LOCAL_ONLY);
    get("pv", 40, GVF_BINARY_VAR);
    get("pv", 4, 0);
    get("pv", 1, 0);
    get("pv", 0, 0);
    get("PV", 40, 0);
    get("pvnone", 40, 0);
    get("pv", 40, LV_ALIAS);
    probe_s("SetVar alias "); res(SetVar("pv", "ali", 2, GVF_LOCAL_ONLY | LV_ALIAS)); probe_ch('\n');
    get("pv", 40, LV_ALIAS);
    lv = FindVar("pv", LV_VAR);
    probe_s("FindVar len ");
    probe_dec(lv ? lv->lv_Len : -1);
    probe_s("\n  type ");
    probe_dec(lv ? lv->lv_Node.ln_Type : -1);
    probe_s(" flags ");
    probe_dec(lv ? lv->lv_Flags : -1);
    probe_ch('\n');
    probe_s("FindVar none "); probe_dec(FindVar("pvnone", LV_VAR) != 0); probe_s(" IoErr "); probe_dec(IoErr()); probe_ch('\n');
    probe_s("DeleteVar local "); res(DeleteVar("pv", GVF_LOCAL_ONLY)); probe_ch('\n');
    get("pv", 40, 0);
    get("pv", 4, 0);
    probe_s("DeleteVar again "); res(DeleteVar("pv", GVF_LOCAL_ONLY)); probe_ch('\n');
    probe_s("DeleteVar global "); res(DeleteVar("pv", GVF_GLOBAL_ONLY)); probe_ch('\n');
    probe_s("DeleteVar global again "); res(DeleteVar("pv", GVF_GLOBAL_ONLY)); probe_ch('\n');
    probe_s("SetVar NULL "); res(SetVar("pvx", NULL, 0, GVF_LOCAL_ONLY)); probe_ch('\n');
    probe_s("SetVar empty "); res(SetVar("pvx", "", -1, GVF_LOCAL_ONLY)); probe_ch('\n');
    get("pvx", 40, 0);
    DeleteVar("pvx", GVF_LOCAL_ONLY);
    DeleteVar("pv", GVF_LOCAL_ONLY | LV_ALIAS);

    probe_s("SetVar default "); res(SetVar("pvd", "first\nsecond\n", -1, 0)); probe_ch('\n');
    get("pvd", 40, GVF_LOCAL_ONLY);
    get("pvd", 40, GVF_GLOBAL_ONLY);
    probe_s("SetVar size 0 "); res(SetVar("pvd", "zz", 0, GVF_LOCAL_ONLY)); probe_ch('\n');
    get("pvd", 40, GVF_LOCAL_ONLY);
    probe_s("SetVar global text "); res(SetVar("pvd", "first\nsecond\n", -1, GVF_GLOBAL_ONLY)); probe_ch('\n');
    get("pvd", 40, GVF_GLOBAL_ONLY);
    get("pvd", 40, GVF_GLOBAL_ONLY | GVF_BINARY_VAR);
    get("pvd", 40, GVF_GLOBAL_ONLY | GVF_BINARY_VAR | GVF_DONT_NULL_TERM);
    get("pvd", 8, GVF_GLOBAL_ONLY | GVF_BINARY_VAR);
    get("pvd", 8, GVF_GLOBAL_ONLY | GVF_BINARY_VAR | GVF_DONT_NULL_TERM);
    get("pvd", 0, GVF_GLOBAL_ONLY);
    probe_s("SetVar 10 bytes "); res(SetVar("pvd", "0123456789", -1, GVF_LOCAL_ONLY)); probe_ch('\n');
    get("pvd", 4, GVF_BINARY_VAR | GVF_DONT_NULL_TERM);
    get("pvd", 10, GVF_BINARY_VAR | GVF_DONT_NULL_TERM);
    get("pvd", 40, GVF_DONT_NULL_TERM);
    get("pvd", 4, GVF_DONT_NULL_TERM);
    probe_s("DeleteVar default "); res(DeleteVar("pvd", 0)); probe_ch('\n');
    get("pvd", 40, GVF_LOCAL_ONLY);
    get("pvd", 40, GVF_GLOBAL_ONLY);
    probe_s("DeleteVar default again "); res(DeleteVar("pvd", 0)); probe_ch('\n');
    probe_s("SetVar NULL global "); res(SetVar("pvd", NULL, 0, GVF_GLOBAL_ONLY)); probe_ch('\n');
    get("pvd", 40, GVF_GLOBAL_ONLY);
    SetVar("pvd", "gone", -1, GVF_LOCAL_ONLY);
    probe_s("SetVar NULL existing "); res(SetVar("pvd", NULL, 0, GVF_LOCAL_ONLY)); probe_ch('\n');
    get("pvd", 40, GVF_LOCAL_ONLY);
    probe_s("SetVar in a directory "); res(SetVar("pvdir/x", "v", -1, GVF_GLOBAL_ONLY)); probe_ch('\n');
    get("pvdir/x", 40, GVF_GLOBAL_ONLY);
    DeleteVar("pvdir/x", GVF_GLOBAL_ONLY);
    DeleteFile("ENV:pvdir");
}

static void listing(void)
{
    static char n[] = "RAM:probe-x/f0";
    struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
    BPTR l, f;
    int i, seen = 0, left = 0;

    l = CreateDir("RAM:probe-x");
    if (l) UnLock(l);
    for (i = 0; i < 9; i++) {
        n[13] = '0' + i;
        f = Open((STRPTR)n, MODE_NEWFILE);
        if (f) Close(f);
    }
    l = Lock("RAM:probe-x", SHARED_LOCK);
    if (Examine(l, fib))
        while (ExNext(l, fib)) {
            int k;

            for (k = 0; k < 14; k++)
                buf[k] = n[k];
            for (k = 0; (buf[12 + k] = fib->fib_FileName[k]); k++)
                ;
            seen++;
            DeleteFile((STRPTR)buf);
        }
    probe_s("ExNext with deletion: IoErr ");
    probe_dec(IoErr());
    probe_s(", seen ");
    probe_dec(seen);
    if (Examine(l, fib))
        while (ExNext(l, fib))
            left++;
    probe_s(", left ");
    probe_dec(left);
    probe_ch('\n');
    UnLock(l);
    for (i = 0; i < 9; i++) {
        n[13] = '0' + i;
        DeleteFile((STRPTR)n);
    }
    DeleteFile("RAM:probe-x");
    FreeDosObject(DOS_FIB, fib);
}

static void segments(void)
{
    struct Segment *s;
    struct DosList *d, *x;

    probe_s("AddSegment "); probe_dec(AddSegment("probeseg", (BPTR)0x1234, 3)); probe_ch('\n');
    s = FindSegment("PROBESEG", NULL, 0);
    probe_s("FindSegment "); probe_dec(s != 0);
    if (s) {
        probe_s("\n  uc "); probe_dec(s->seg_UC);
        probe_s("\n  seg "); probe_hex(s->seg_Seg, 4);
        probe_s("\n  system "); probe_dec(FindSegment("probeseg", NULL, 1) != 0);
        probe_s("\n  next "); probe_dec(FindSegment("probeseg", s, 0) != 0);
        s->seg_UC = 2;
        probe_s("\n  RemSegment in use "); probe_dec(RemSegment(s));
        s->seg_UC = 1;
        s->seg_Seg = 0;
        probe_s("\n  RemSegment "); probe_dec(RemSegment(s));
    }
    probe_s("\n  then "); probe_dec(FindSegment("probeseg", NULL, 0) != 0);
    probe_ch('\n');

    d = MakeDosEntry("ProbeDev", DLT_DEVICE);
    probe_s("MakeDosEntry "); probe_dec(d != 0);
    probe_s("\n  type "); probe_dec(d->dol_Type);
    probe_s("\n  AddDosEntry "); probe_dec(AddDosEntry(d));
    x = MakeDosEntry("probedev", DLT_DEVICE);
    SetIoErr(0);
    probe_s("\n  twice "); res(AddDosEntry(x));
    x->dol_Type = DLT_VOLUME;
    probe_s("\n  as a volume "); res(AddDosEntry(x));
    probe_ch('\n');
    {
        struct DosList *h = LockDosList(LDF_ALL | LDF_READ);

        probe_s("FindDosEntry device "); probe_dec(FindDosEntry(h, "PROBEDEV", LDF_DEVICES) == d);
        probe_s("\n  assign "); probe_dec(FindDosEntry(h, "PROBEDEV", LDF_ASSIGNS) != 0);
        probe_s("\n  with colon "); probe_dec(FindDosEntry(h, "PROBEDEV:", LDF_ALL) != 0);
        probe_s("\n  none "); probe_dec(FindDosEntry(h, "PROBEDEVX", LDF_ALL) != 0);
        UnLockDosList(LDF_ALL | LDF_READ);
        h = AttemptLockDosList(LDF_ALL | LDF_WRITE);
        probe_s("\n  attempt "); probe_dec(h != 0 && h != (struct DosList *)1);
        probe_s("\n  RemDosEntry "); probe_dec(RemDosEntry(d));
        probe_s("\n  again "); probe_dec(RemDosEntry(d));
        UnLockDosList(LDF_ALL | LDF_WRITE);
    }
    probe_ch('\n');
    LockDosList(LDF_ALL | LDF_WRITE);
    RemDosEntry(x);
    UnLockDosList(LDF_ALL | LDF_WRITE);
    FreeDosEntry(d);
    FreeDosEntry(x);
}

int main(void)
{
    numbers();
    items();
    /* (a started Workbench: IPrefs lets locale.library replace the date
     * functions of dos.library, which know fewer dates by themselves) */
    dates();
    vars();
    listing();
    segments();
    return 0;
}
