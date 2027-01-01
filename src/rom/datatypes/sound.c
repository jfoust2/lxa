/*
 * lxa - sound.datatype: the root class of sounds.
 *
 * Part of lxa. Licensed under the MIT License.
 *
 * Every object has a process, "Sound_ObjectHandler", that owns audio.device;
 * the dispatcher only leaves it orders (d->orders) and signals it, so a click
 * can start a sound from input.device's task.  Behaviour: probes
 * datatypes/sound, soundplay, soundplay2 and soundwin.
 *
 * Unlike 3.1:
 * - streams (SDTA_Continuous) work as documented: the first buffer is played
 *   and the task is signalled when the next one is needed.  3.1 begins with
 *   two buffers of uninitialised memory and never signals.
 * - the picture is lxa's own drawing, in the size of 3.1's.
 */
#include <libraries/iffparse.h>
#include <datatypes/soundclass.h>
#include <devices/audio.h>
#include <devices/inputevent.h>
#include <dos/dostags.h>
#include <clib/iffparse_protos.h>
#include <clib/dos_protos.h>
#include <clib/datatypes_protos.h>
#include <inline/iffparse.h>
#include <inline/dos.h>
#include <inline/datatypes.h>

#include "../gadgets/classlib.h"
#include "dtpriv.h"

#define ICON_W     54
#define ICON_H     24
#define CHIP_PART  131072       /* most that audio.device plays at once */
#define FAST_PART  8192         /* size of the buffers for other memory */
#define GAP_PART   2048         /* silence while a stream waits for data */

#define ORDER_PLAY 1
#define ORDER_QUIT 2

struct Snd
{
    struct VoiceHeader vh;
    BYTE           *sample;
    ULONG           len;
    UWORD           period, volume, cycles;
    BOOL            stream;
    volatile BOOL   fresh;              /* stream: a sample that was not played yet */
    struct Task    *task;               /* who wants to know the end */
    ULONG           sigmask;
    /* the process */
    struct Process * volatile proc;
    struct Task    *waiter;
    volatile ULONG  orders;
};

const char  classlib_LibName[]    = "sound.datatype";
const char  classlib_LibID[]      = "sound 40.1 (1.1.2027)\r\n";
const UWORD classlib_Version      = 40;
const UWORD classlib_Revision     = 1;
const char  classlib_SuperClass[] = DATATYPESCLASS;
const UWORD classlib_InstSize     = sizeof(struct Snd);

struct DosLibrary *DOSBase = NULL;
struct Library    *IFFParseBase = NULL;
struct Library    *DataTypesBase = NULL;

static Class *snd_engine(register struct ClassLibBase *base __asm("a6"))
{
    return base->cb_Class;
}

APTR classlib_FuncTab[] =
{
    (APTR)classlib_Open,
    (APTR)classlib_Close,
    (APTR)classlib_Expunge,
    (APTR)classlib_ExtFunc,
    (APTR)snd_engine,
    (APTR)-1
};

BOOL classlib_Setup(void)
{
    DOSBase       = (struct DosLibrary *)OpenLibrary((STRPTR)"dos.library", 39);
    IFFParseBase  = OpenLibrary((STRPTR)"iffparse.library", 39);
    DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39);
    return DOSBase && IFFParseBase && DataTypesBase;
}

void classlib_Cleanup(void)
{
    if (DataTypesBase) CloseLibrary(DataTypesBase);
    if (IFFParseBase)  CloseLibrary(IFFParseBase);
    if (DOSBase)       CloseLibrary((struct Library *)DOSBase);
    DataTypesBase = IFFParseBase = NULL;
    DOSBase = NULL;
}

static ULONG snd_methods[] =
{
    OM_NEW, OM_GET, OM_SET, OM_UPDATE, OM_DISPOSE, GM_LAYOUT, GM_HITTEST, GM_GOACTIVE, GM_HANDLEINPUT, GM_RENDER,
    DTM_TRIGGER, DTM_COPY, DTM_WRITE, ~0UL
};

static struct DTMethod snd_triggers[] =
{
    { (STRPTR)"Play", (STRPTR)"PLAY", STM_PLAY },
    { NULL, NULL, 0 }
};

/* ---- the process that plays ---------------------------------------------- */

struct Player
{
    struct Snd     *d;
    struct MsgPort *port;
    struct IOAudio *io[2];              /* sounds, in turn */
    struct IOAudio *ctl;                /* period and volume, flush, free */
    BYTE           *buf[2];             /* in chip memory, for the two */
    ULONG           bufsize;
    BOOL            busy[2];
    BOOL            playing;
    WORD            turn;
    BYTE           *src;                /* what is left of the sample */
    ULONG           left;
    BOOL            direct;             /* played from where it is */
    BOOL            stream;
    UWORD           cycles, period, volume;
};

static void begin_io(struct IOAudio *io)
{
    register struct IOAudio *a1 __asm("a1") = io;
    register struct Device  *a6 __asm("a6") = io->ioa_Request.io_Device;
    __asm volatile ("jsr a6@(-30:W)" : "+r" (a1) : "r" (a6) : "d0", "d1", "a0", "cc", "memory");
}

static LONG control(struct Player *p, UWORD cmd, ULONG unit)
{
    p->ctl->ioa_Request.io_Command = cmd;
    p->ctl->ioa_Request.io_Flags   = IOF_QUICK;
    p->ctl->ioa_Request.io_Unit    = (struct Unit *)unit;
    begin_io(p->ctl);
    return WaitIO((struct IORequest *)p->ctl);
}

static void free_buffers(struct Player *p)
{
    WORD i;
    for (i = 0; i < 2; i++)
    {
        if (p->buf[i])
            FreeMem(p->buf[i], p->bufsize);
        p->buf[i] = NULL;
    }
}

static void stop(struct Player *p)
{
    WORD i;

    if (!p->playing)
        return;
    control(p, CMD_FLUSH, (ULONG)p->io[0]->ioa_Request.io_Unit);
    for (i = 0; i < 2; i++)
        if (p->busy[i])
        {
            WaitIO((struct IORequest *)p->io[i]);
            p->busy[i] = FALSE;
        }
    control(p, ADCMD_FREE, 15);
    free_buffers(p);
    p->playing = FALSE;
}

static void tell(struct Snd *d)
{
    struct Task *t;
    ULONG mask;

    Forbid();
    t = d->task;
    mask = d->sigmask;
    if (t && mask && mask != ~0UL)
        Signal(t, mask);
    Permit();
}

/* the next buffer of a stream */
static void next_sample(struct Player *p)
{
    struct Snd *d = p->d;

    Forbid();
    if (d->fresh)
    {
        p->src   = d->sample;
        p->left  = d->sample ? d->len : 0;
        d->fresh = FALSE;
    }
    Permit();
}

/* give audio.device as much as it takes; FALSE: nothing is left to play */
static BOOL feed(struct Player *p)
{
    while (!p->busy[p->turn])
    {
        struct IOAudio *io = p->io[p->turn];
        ULONG n, max = p->direct ? CHIP_PART : p->bufsize;
        BYTE *data = p->src;

        if (!p->left && p->stream)
            next_sample(p);
        n = p->left < max ? p->left : max;
        if (!p->direct)
        {
            data = p->buf[p->turn];
            if (n)
                CopyMem(p->src, data, n);
            else if (p->stream)
            {
                ULONG i;
                n = max < GAP_PART ? max : GAP_PART;
                for (i = 0; i < n; i++)
                    data[i] = 0;
            }
        }
        else
            data = p->src;
        if (n < 2)                      /* audio.device plays 128 KB for it */
            break;
        io->ioa_Request.io_Command = CMD_WRITE;
        io->ioa_Request.io_Flags   = ADIOF_PERVOL;
        io->ioa_Request.io_Unit    = p->io[0]->ioa_Request.io_Unit;
        io->ioa_AllocKey           = p->io[0]->ioa_AllocKey;
        io->ioa_Data   = (UBYTE *)data;
        io->ioa_Length = n;
        io->ioa_Period = p->period;
        io->ioa_Volume = p->volume;
        io->ioa_Cycles = p->cycles;
        *p->ctl = *io;
        p->busy[p->turn] = TRUE;
        begin_io(io);
        p->turn ^= 1;
        if (p->left)
        {
            p->src  += n;
            p->left -= n;
            if (!p->left && p->stream)
                tell(p->d);
        }
    }
    return p->busy[0] || p->busy[1];
}

static BOOL get_channel(struct Player *p)
{
    static UBYTE map[4] = { 1, 2, 4, 8 };
    struct IOAudio *io = p->io[0];
    WORD tries;

    for (tries = 0; tries < 2; tries++)
    {
        io->ioa_Request.io_Command = ADCMD_ALLOCATE;
        io->ioa_Request.io_Flags   = ADIOF_NOWAIT | IOF_QUICK;
        io->ioa_Request.io_Unit    = NULL;
        io->ioa_Request.io_Message.mn_Node.ln_Pri = 0;
        io->ioa_AllocKey = 0;
        io->ioa_Data     = map;
        io->ioa_Length   = sizeof(map);
        begin_io(io);
        if (!WaitIO((struct IORequest *)io))
            return TRUE;
        *p->ctl = *io;
        control(p, ADCMD_FREE, 15);
    }
    return FALSE;
}

static void play(struct Player *p)
{
    struct Snd *d = p->d;
    ULONG max;

    stop(p);
    Forbid();
    p->src    = d->sample;
    p->left   = d->len;
    p->cycles = d->cycles;
    p->period = d->period;
    p->volume = d->volume;
    p->stream = d->stream;
    d->fresh  = FALSE;
    Permit();
    if (!p->src || !p->left || !get_channel(p))
        return;
    p->playing = TRUE;
    p->turn    = 0;
    p->direct  = !p->stream && (TypeOfMem(p->src) & MEMF_CHIP);
    max = CHIP_PART;
    if (!p->direct)
    {
        max = p->bufsize = p->left < FAST_PART ? (p->left + 1) & ~1 : FAST_PART;
        if (!(p->buf[0] = AllocMem(max, MEMF_CHIP)) || !(p->buf[1] = AllocMem(max, MEMF_CHIP)))
        {
            *p->ctl = *p->io[0];
            stop(p);
            return;
        }
    }
    /* what needs more than one buffer is played once, as on 3.1 */
    if (p->left > max || p->stream)
        p->cycles = 1;
    feed(p);
}

static void change(struct Player *p)
{
    struct Snd *d = p->d;
    UWORD per = d->period, vol = d->volume;

    if (!p->playing || (per == p->period && vol == p->volume))
        return;
    p->ctl->ioa_Period = p->period = per;
    p->ctl->ioa_Volume = p->volume = vol;
    control(p, ADCMD_PERVOL, (ULONG)p->io[0]->ioa_Request.io_Unit);
}

static void done(struct Player *p)
{
    struct IOAudio *io;

    while ((io = (struct IOAudio *)GetMsg(p->port)))
        p->busy[io == p->io[1]] = FALSE;
    if (p->playing && !feed(p))
    {
        stop(p);
        tell(p->d);
    }
}

static BOOL open_audio(struct Player *p)
{
    WORD i;

    if (!(p->port = CreateMsgPort()))
        return FALSE;
    for (i = 0; i < 2; i++)
        if (!(p->io[i] = (struct IOAudio *)CreateIORequest(p->port, sizeof(struct IOAudio))))
            return FALSE;
    if (!(p->ctl = (struct IOAudio *)CreateIORequest(p->port, sizeof(struct IOAudio))))
        return FALSE;
    if (OpenDevice((STRPTR)"audio.device", 0, (struct IORequest *)p->io[0], 0))
    {
        p->io[0]->ioa_Request.io_Device = NULL;
        return FALSE;
    }
    *p->ctl = *p->io[1] = *p->io[0];
    return TRUE;
}

static void handler(void)
{
    struct Player *p;
    struct Snd *d;
    BOOL ok;
    WORD i;

    Forbid();                           /* until the object knows this process */
    d = FindTask(NULL)->tc_UserData;
    Permit();

    if ((p = AllocMem(sizeof(*p), MEMF_PUBLIC | MEMF_CLEAR)))
    {
        p->d = d;
        ok = open_audio(p);
        for (;;)
        {
            ULONG orders;

            Forbid();
            orders = d->orders;
            d->orders = 0;
            Permit();
            if (orders & ORDER_QUIT)
                break;
            if (ok)
            {
                done(p);
                if (orders & ORDER_PLAY)
                    play(p);
                else
                    change(p);
            }
            Wait(SIGBREAKF_CTRL_F | (ok ? 1L << p->port->mp_SigBit : 0));
        }
        if (p->playing)
        {
            stop(p);
            tell(d);
        }
        if (p->io[0] && p->io[0]->ioa_Request.io_Device)
            CloseDevice((struct IORequest *)p->io[0]);
        for (i = 0; i < 2; i++)
            DeleteIORequest((struct IORequest *)p->io[i]);
        DeleteIORequest((struct IORequest *)p->ctl);
        DeleteMsgPort(p->port);
        FreeMem(p, sizeof(*p));
    }
    Forbid();                           /* until the process is gone: the class may be unloaded */
    d->proc = NULL;
    if (d->waiter)
        Signal(d->waiter, SIGF_SINGLE);
}

static void start_handler(struct Snd *d)
{
    struct TagItem t[5];
    struct Process *p;

    tag(&t[0], NP_Entry, (ULONG)handler);
    tag(&t[1], NP_Name, (ULONG)"Sound_ObjectHandler");
    tag(&t[2], NP_StackSize, 4096);
    tag(&t[3], NP_CopyVars, FALSE);
    tag(&t[4], TAG_DONE, 0);
    Forbid();
    if ((p = CreateNewProc(t)))
    {
        p->pr_Task.tc_UserData = d;
        d->proc = p;
    }
    Permit();
}

static BOOL order(struct Snd *d, ULONG what)
{
    BOOL ok = FALSE;

    Forbid();
    if (d->proc)
    {
        d->orders |= what;
        Signal(&d->proc->pr_Task, SIGBREAKF_CTRL_F);
        ok = TRUE;
    }
    Permit();
    return ok;
}

static void end_handler(struct Snd *d)
{
    d->waiter = FindTask(NULL);
    SetSignal(0, SIGF_SINGLE);
    if (order(d, ORDER_QUIT))
        while (d->proc)
            Wait(SIGF_SINGLE);
}

/* ---- saving -------------------------------------------------------------- */

static BOOL put(struct IFFHandle *iff, ULONG id, const void *data, LONG len)
{
    return !PushChunk(iff, ID_8SVX, id, len) && (!len || WriteChunkBytes(iff, (APTR)data, len) == len) && !PopChunk(iff);
}

static ULONG write_8svx(struct Snd *d, Object *o, struct IFFHandle *iff)
{
    struct VoiceHeader vh = d->vh;
    const char *name = (const char *)get1(o, DTA_ObjName);
    LONG n = 0;
    BOOL ok;

    if (OpenIFF(iff, IFFF_WRITE))
        return FALSE;
    vh.vh_Compression = CMP_NONE;
    if (name)
        while (name[n])
            n++;
    ok = !PushChunk(iff, ID_8SVX, ID_FORM, IFFSIZE_UNKNOWN) && (!n || put(iff, ID_NAME, name, n + 1)) &&
         put(iff, ID_VHDR, &vh, sizeof(vh)) && put(iff, ID_BODY, d->sample, d->sample ? d->len : 0) && !PopChunk(iff);
    CloseIFF(iff);
    return ok;
}

static ULONG save(struct Snd *d, Object *o, BPTR fh)
{
    struct IFFHandle *iff;
    ULONG ok;

    if (!fh || !(iff = AllocIFF()))
        return FALSE;
    iff->iff_Stream = (ULONG)fh;
    InitIFFasDOS(iff);
    ok = write_8svx(d, o, iff);
    FreeIFF(iff);
    return ok;
}

static ULONG copy(struct Snd *d, Object *o)
{
    struct IFFHandle *iff = AllocIFF();
    ULONG ok = FALSE;

    if (!iff)
        return FALSE;
    if ((iff->iff_Stream = (ULONG)OpenClipboard(0)))
    {
        InitIFFasClip(iff);
        ok = write_8svx(d, o, iff);
        CloseClipboard((struct ClipboardHandle *)iff->iff_Stream);
    }
    FreeIFF(iff);
    return ok;
}

/* ---- the picture --------------------------------------------------------- */

static void line(struct RastPort *rp, LONG x0, LONG y0, LONG x1, LONG y1)
{
    Move(rp, x0, y0);
    Draw(rp, x1, y1);
}

/* a button with a loudspeaker and three waves */
static void render(Object *o, struct gpRender *msg)
{
    struct IBox *b = (struct IBox *)get1(o, DTA_Domain);
    struct RastPort *rp = msg->gpr_RPort;
    struct DrawInfo *dri = msg->gpr_GInfo ? msg->gpr_GInfo->gi_DrInfo : NULL;
    ULONG dark = dri ? dri->dri_Pens[SHADOWPEN] : 1, light = dri ? dri->dri_Pens[SHINEPEN] : 2;
    LONG x, y, i;

    if (!b || !rp)
        return;
    x = b->Left;
    y = b->Top;
    SetDrMd(rp, JAM1);
    SetAPen(rp, dri ? dri->dri_Pens[BACKGROUNDPEN] : 0);
    RectFill(rp, x, y, x + ICON_W - 1, y + ICON_H - 1);
    SetAPen(rp, light);
    line(rp, x, y + ICON_H - 1, x, y);
    Draw(rp, x + ICON_W - 1, y);
    SetAPen(rp, dark);
    line(rp, x + 1, y + ICON_H - 1, x + ICON_W - 1, y + ICON_H - 1);
    Draw(rp, x + ICON_W - 1, y + 1);
    RectFill(rp, x + 11, y + 9, x + 16, y + 14);
    for (i = 0; i < 8; i++)
        line(rp, x + 18 + i, y + 8 - i * 5 / 7, x + 18 + i, y + 15 + i * 5 / 7);
    for (i = 0; i < 3; i++)
    {
        LONG wx = x + 30 + i * 5, h = 3 + i * 2;
        line(rp, wx, y + 11 - h, wx + 2, y + 13 - h);
        Draw(rp, wx + 2, y + 10 + h);
        Draw(rp, wx, y + 12 + h);
    }
}

/* ---- attributes ---------------------------------------------------------- */

static void set_attrs(struct Snd *d, struct TagItem *tags)
{
    struct TagItem *t, *s = tags;

    Forbid();                           /* the process sees all of them or none */
    while ((t = NextTagItem(&s)))
        switch (t->ti_Tag)
        {
            case SDTA_Sample:       d->sample = (BYTE *)t->ti_Data; d->fresh = TRUE; break;
            case SDTA_SampleLength: d->len = t->ti_Data; break;
            case SDTA_Period:       d->period = t->ti_Data; break;
            case SDTA_Volume:       d->volume = t->ti_Data; break;
            case SDTA_Cycles:       d->cycles = t->ti_Data; break;
            case SDTA_SignalTask:   d->task = (struct Task *)t->ti_Data; break;
            case SDTA_SignalBit:    d->sigmask = t->ti_Data; break;
            case SDTA_Continuous:   d->stream = t->ti_Data != 0; break;
        }
    Permit();
}

static BOOL get_attr(struct Snd *d, ULONG id, ULONG *v)
{
    switch (id)
    {
        case SDTA_VoiceHeader:   *v = (ULONG)&d->vh; return TRUE;
        case SDTA_Sample:        *v = (ULONG)d->sample; return TRUE;
        case SDTA_SampleLength:  *v = d->len; return TRUE;
        case SDTA_Period:        *v = d->period; return TRUE;
        case SDTA_Volume:        *v = d->volume; return TRUE;
        case SDTA_Cycles:        *v = d->cycles; return TRUE;
        case DTA_Methods:        *v = (ULONG)snd_methods; return TRUE;
        case DTA_TriggerMethods: *v = (ULONG)snd_triggers; return TRUE;
    }
    return FALSE;
}

static void layout(Object *o, struct GadgetInfo *gi)
{
    ULONG title = get1(o, DTA_ObjName);
    struct TagItem t[11];

    if (!title && get1(o, DTA_SourceType) != DTST_CLIPBOARD)
        title = get1(o, DTA_Name);
    tag(&t[0], GA_ID, ((struct Gadget *)o)->GadgetID);
    tag(&t[1], DTA_Busy, FALSE);
    tag(&t[2], DTA_Title, title);
    tag(&t[3], DTA_TotalHoriz, ICON_W);
    tag(&t[4], DTA_HorizUnit, 1);
    tag(&t[5], DTA_VisibleHoriz, ICON_W);
    tag(&t[6], DTA_TotalVert, ICON_H);
    tag(&t[7], DTA_VertUnit, 1);
    tag(&t[8], DTA_VisibleVert, ICON_H);
    tag(&t[9], DTA_Sync, TRUE);
    tag(&t[10], TAG_DONE, 0);
    notify(o, gi, t);
}

static ULONG trigger(struct Snd *d, ULONG function)
{
    if ((function & STMF_METHOD_MASK) != STM_PLAY || !d->sample || !d->len)
        return FALSE;
    return order(d, ORDER_PLAY);
}

ULONG classlib_Dispatcher(register Class *cl __asm("a0"), register Object *o __asm("a2"),
                          register Msg msg __asm("a1"))
{
    struct Snd *d;

    if (msg->MethodID == OM_NEW)
    {
        struct TagItem t[3];
        struct opSet s;
        UBYTE *z;
        ULONG i;

        if (!(o = (Object *)CL_DoSuperMethodA(cl, o, msg)))
            return 0;
        d = INST_DATA(cl, o);
        for (z = (UBYTE *)d, i = 0; i < sizeof(*d); i++)
            z[i] = 0;
        d->period = 394;
        d->volume = 64;
        d->cycles = 1;
        set_attrs(d, ((struct opSet *)msg)->ops_AttrList);
        tag(&t[0], DTA_NominalHoriz, ICON_W);
        tag(&t[1], DTA_NominalVert, ICON_H);
        tag(&t[2], TAG_DONE, 0);
        s.MethodID = OM_SET;
        s.ops_AttrList = t;
        s.ops_GInfo = NULL;
        CL_DoSuperMethodA(cl, o, (Msg)&s);
        start_handler(d);
        return (ULONG)o;
    }

    d = INST_DATA(cl, o);
    switch (msg->MethodID)
    {
        case OM_DISPOSE:
            end_handler(d);
            if (d->sample)
                FreeVec(d->sample);
            break;

        case OM_GET:
            if (get_attr(d, ((struct opGet *)msg)->opg_AttrID, ((struct opGet *)msg)->opg_Storage))
                return TRUE;
            break;

        case OM_SET:
        case OM_UPDATE:
        {
            struct GadgetInfo *gi = ((struct opSet *)msg)->ops_GInfo;
            UWORD per = d->period, vol = d->volume;

            CL_DoSuperMethodA(cl, o, msg);
            set_attrs(d, ((struct opSet *)msg)->ops_AttrList);
            if (per != d->period || vol != d->volume)
                order(d, 0);
            if (gi && gi->gi_Window && has_sizes(((struct opSet *)msg)->ops_AttrList))
                classlib_Render(o, gi, GREDRAW_UPDATE);
            return 0;
        }

        case GM_LAYOUT:
            CL_DoSuperMethodA(cl, o, msg);
            /* the size of the object is not reported (probe datatypes/soundwin) */
            ((struct DTSpecialInfo *)((struct Gadget *)o)->SpecialInfo)->si_VisVert = 0;
            ((struct DTSpecialInfo *)((struct Gadget *)o)->SpecialInfo)->si_VisHoriz = 0;
            layout(o, ((struct gpLayout *)msg)->gpl_GInfo);
            return TRUE;

        case GM_RENDER:
            render(o, (struct gpRender *)msg);
            return 0;

        case GM_HITTEST:
            return GMR_GADGETHIT;

        case GM_GOACTIVE:
        {
            struct InputEvent *ie = ((struct gpInput *)msg)->gpi_IEvent;
            if (!ie)
                return GMR_NOREUSE;
            if (ie->ie_Class == IECLASS_RAWMOUSE && ie->ie_Code == SELECTDOWN)
                trigger(d, STM_PLAY);
            return GMR_MEACTIVE;
        }

        case GM_HANDLEINPUT:
        {
            struct gpInput *gp = (struct gpInput *)msg;
            if (gp->gpi_IEvent && gp->gpi_IEvent->ie_Class == IECLASS_RAWMOUSE)
            {
                if (gp->gpi_IEvent->ie_Code == SELECTUP)
                {
                    *gp->gpi_Termination = 0;
                    return GMR_NOREUSE | GMR_VERIFY;
                }
                if (gp->gpi_IEvent->ie_Code == MENUDOWN)
                    return GMR_REUSE;
            }
            return GMR_MEACTIVE;
        }

        case DTM_TRIGGER:
            return trigger(d, ((struct dtTrigger *)msg)->dtt_Function);

        case DTM_COPY:
            return copy(d, o);

        case DTM_WRITE:                 /* always as 8SVX */
            return save(d, o, ((struct dtWrite *)msg)->dtw_FileHandle);

        case DTM_FRAMEBOX:
            return 0;
    }
    return CL_DoSuperMethodA(cl, o, msg);
}
