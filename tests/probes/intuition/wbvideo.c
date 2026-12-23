/*
 * Probe: the facts that follow the machine's video standard (PAL or NTSC):
 * the Workbench screen, its mode, the default monitor, DateStamp ticks and
 * the timer's units.  The reference output is the PAL machine's; the NTSC
 * machine's is wbvideo.ntsc.ref.out (lxa --ntsc).
 */
#include <exec/execbase.h>
#include <exec/memory.h>
#include <devices/timer.h>
#include <graphics/gfxbase.h>
#include <graphics/displayinfo.h>
#include <graphics/monitor.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <intuition/intuitionbase.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include <clib/timer_protos.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;
struct Device *TimerBase;

static void rect(const char *l, struct Rectangle *r)
{
    probe_s(l); probe_s(" = "); probe_dec(r->MinX); probe_ch(','); probe_dec(r->MinY); probe_ch(' ');
    probe_dec(r->MaxX); probe_ch(','); probe_dec(r->MaxY); probe_ch('\n');
}

static void mode(ULONG id)
{
    static struct DimensionInfo dim;
    static struct DisplayInfo di;
    static struct MonitorInfo mi;
    static struct NameInfo ni;
    DisplayInfoHandle h = FindDisplayInfo(id);

    probe_s("mode "); probe_hex(id, 8); probe_ch('\n');
    P_NULL(" handle", h);
    P_HEX(" ModeNotAvailable", ModeNotAvailable(id));
    if (GetDisplayInfoData(h, (UBYTE *)&di, sizeof(di), DTAG_DISP, id))
    {
        P_HEX(" NotAvailable", di.NotAvailable);
        P_HEX(" PropertyFlags", di.PropertyFlags);
        probe_s(" Resolution = "); probe_dec(di.Resolution.x); probe_ch(','); probe_dec(di.Resolution.y); probe_ch('\n');
        P_LONG(" PixelSpeed", di.PixelSpeed);
    }
    if (GetDisplayInfoData(h, (UBYTE *)&dim, sizeof(dim), DTAG_DIMS, id))
    {
        P_LONG(" MaxDepth", dim.MaxDepth);
        probe_s(" raster = "); probe_dec(dim.MinRasterWidth); probe_ch('x'); probe_dec(dim.MinRasterHeight);
        probe_s(" .. "); probe_dec(dim.MaxRasterWidth); probe_ch('x'); probe_dec(dim.MaxRasterHeight); probe_ch('\n');
        rect(" Nominal", &dim.Nominal); rect(" MaxOScan", &dim.MaxOScan); rect(" VideoOScan", &dim.VideoOScan);
        rect(" TxtOScan", &dim.TxtOScan); rect(" StdOScan", &dim.StdOScan);
    }
    if (GetDisplayInfoData(h, (UBYTE *)&mi, sizeof(mi), DTAG_MNTR, id))
    {
        P_STR(" monitor", mi.Mspc ? mi.Mspc->ms_Node.xln_Name : NULL);
        probe_s(" ViewPosition = "); probe_dec(mi.ViewPosition.x); probe_ch(','); probe_dec(mi.ViewPosition.y); probe_ch('\n');
        probe_s(" ViewResolution = "); probe_dec(mi.ViewResolution.x); probe_ch(','); probe_dec(mi.ViewResolution.y); probe_ch('\n');
        rect(" ViewPositionRange", &mi.ViewPositionRange);
        P_LONG(" TotalRows", mi.TotalRows); P_LONG(" TotalColorClocks", mi.TotalColorClocks); P_LONG(" MinRow", mi.MinRow);
        P_LONG(" Compatibility", mi.Compatibility);
        probe_s(" DefaultViewPosition = "); probe_dec(mi.DefaultViewPosition.x); probe_ch(','); probe_dec(mi.DefaultViewPosition.y); probe_ch('\n');
        P_HEX(" PreferredModeID", mi.PreferredModeID);
    }
    if (GetDisplayInfoData(h, (UBYTE *)&ni, sizeof(ni), DTAG_NAME, id))
        P_STR(" name", (char *)ni.Name);
}

int main(void)
{
    static const ULONG ids[] = { 0x00000000, 0x00008000, 0x00008004, 0x00000004, 0x00011000, 0x00019000, 0x00019004,
                                 0x00021000, 0x00029000, 0x00029004, 0x00008020, 0x00000800 };
    struct Screen *s;
    struct timerequest tr;
    struct EClockVal ev;
    struct DateStamp d0, d1;
    struct timeval t0, t1;
    struct MonitorSpec *m;
    LONG i;
    ULONG lock;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 37);

    /* the Workbench screen must be open: the View exists only then */
    OpenWorkBench();
    if ((s = LockPubScreen(NULL))) UnlockPubScreen(NULL, s);
    Delay(25);

    P_SECTION("ExecBase and GfxBase");
    P_LONG("VBlankFrequency", SysBase->VBlankFrequency);
    P_LONG("PowerSupplyFrequency", SysBase->PowerSupplyFrequency);
    P_LONG("ex_EClockFrequency", SysBase->ex_EClockFrequency);
    /* without TODA_SAFE (8), which differs between the reference emulators */
    P_HEX("DisplayFlags & ~TODA_SAFE", GfxBase->DisplayFlags & ~8);
    P_LONG("NormalDisplayRows", GfxBase->NormalDisplayRows);
    P_LONG("NormalDisplayColumns", GfxBase->NormalDisplayColumns);
    P_LONG("MaxDisplayRow", GfxBase->MaxDisplayRow);
    P_LONG("MaxDisplayColumn", GfxBase->MaxDisplayColumn);
    P_LONG("MinDisplayColumn", GfxBase->MinDisplayColumn);
    P_LONG("NormalDPMX", GfxBase->NormalDPMX);
    P_LONG("NormalDPMY", GfxBase->NormalDPMY);
    P_LONG("MicrosPerLine", GfxBase->MicrosPerLine);
    P_HEX("monitor_id", GfxBase->monitor_id);
    P_LONG("current_tot_rows", GfxBase->current_tot_rows);
    P_LONG("current_tot_cclks", GfxBase->current_tot_cclks);
    P_STR("default_monitor", GfxBase->default_monitor ? GfxBase->default_monitor->ms_Node.xln_Name : NULL);
    P_STR("natural_monitor", GfxBase->natural_monitor ? GfxBase->natural_monitor->ms_Node.xln_Name : NULL);
    if ((m = GfxBase->default_monitor))
    {
        P_LONG("default total_rows", m->total_rows);
        P_LONG("default total_colorclocks", m->total_colorclocks);
        P_LONG("default min_row", m->min_row);
        P_LONG("default DeniseMaxDisplayColumn", m->DeniseMaxDisplayColumn);
        P_LONG("default ms_Flags", m->ms_Flags);
        P_LONG("default BeamCon0", m->BeamCon0);
        P_LONG("default DeniseMinDisplayColumn", m->DeniseMinDisplayColumn);
        probe_s("default LegalView = "); probe_dec(m->ms_LegalView.MinX); probe_ch(','); probe_dec(m->ms_LegalView.MinY); probe_ch(' ');
        probe_dec(m->ms_LegalView.MaxX); probe_ch(','); probe_dec(m->ms_LegalView.MaxY); probe_ch('\n');
    }
    P_HEX("custom vposr & 0x7f00 (chip id)", (*(volatile UWORD *)0xdff004) & 0x7f00);
    P_HEX("View Modes", GfxBase->ActiView ? GfxBase->ActiView->Modes : 0xffff);
    if (GfxBase->ActiView)
    {
        probe_s("View DxOffset,DyOffset = "); probe_dec(GfxBase->ActiView->DxOffset); probe_ch(',');
        probe_dec(GfxBase->ActiView->DyOffset); probe_ch('\n');
    }

    P_SECTION("Workbench screen");
    lock = LockIBase(0);
    s = IntuitionBase->FirstScreen;
    while (s && (s->Flags & SCREENTYPE) != WBENCHSCREEN) s = s->NextScreen;
    UnlockIBase(lock);
    if (s)
    {
        P_LONG("Width", s->Width); P_LONG("Height", s->Height);
        P_LONG("TopEdge", s->TopEdge); P_LONG("LeftEdge", s->LeftEdge);
        P_HEX("ViewPort.Modes", s->ViewPort.Modes);
        P_LONG("ViewPort.DWidth", s->ViewPort.DWidth); P_LONG("ViewPort.DHeight", s->ViewPort.DHeight);
        P_LONG("ViewPort.DxOffset", s->ViewPort.DxOffset); P_LONG("ViewPort.DyOffset", s->ViewPort.DyOffset);
        P_HEX("GetVPModeID", GetVPModeID(&s->ViewPort));
        P_LONG("BitMap rows", s->RastPort.BitMap->Rows);
    }
    {
        static struct NewScreen ns = { 0, 0, 640, STDSCREENHEIGHT, 2, 0, 1, HIRES, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
        static struct NewScreen nl = { 0, 0, 640, STDSCREENHEIGHT, 2, 0, 1, HIRES | LACE, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
        static struct NewScreen nb = { 0, 0, 320, 256, 2, 0, 1, 0, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
        struct Screen *c;
        if ((c = OpenScreen(&ns))) { P_LONG("STDSCREENHEIGHT hires", c->Height); P_HEX(" mode", GetVPModeID(&c->ViewPort)); CloseScreen(c); }
        if ((c = OpenScreen(&nl))) { P_LONG("STDSCREENHEIGHT hires lace", c->Height); P_HEX(" mode", GetVPModeID(&c->ViewPort)); CloseScreen(c); }
        if ((c = OpenScreen(&nb))) { P_LONG("320x256 lores", c->Height); P_LONG(" DHeight", c->ViewPort.DHeight); P_HEX(" mode", GetVPModeID(&c->ViewPort)); CloseScreen(c); }
        else probe_s("320x256 lores: NULL\n");
    }

    P_SECTION("display database");
    for (i = 0; i < (LONG)(sizeof(ids) / sizeof(ids[0])); i++)
        mode(ids[i]);

    P_SECTION("time");
    if (!OpenDevice((STRPTR)"timer.device", UNIT_VBLANK, (struct IORequest *)&tr, 0))
    {
        TimerBase = tr.tr_node.io_Device;
        P_LONG("ReadEClock frequency", ReadEClock(&ev));
        /* frames in a 100-tick Delay(): 100 on PAL, 120 on NTSC */
        GetSysTime(&t0); DateStamp(&d0);
        Delay(100);
        GetSysTime(&t1); DateStamp(&d1);
        P_LONG("Delay(100): DateStamp ticks / 10", ((d1.ds_Minute - d0.ds_Minute) * 3000 + d1.ds_Tick - d0.ds_Tick + 5) / 10);
        i = (t1.tv_secs - t0.tv_secs) * 1000 + ((LONG)t1.tv_micro - (LONG)t0.tv_micro) / 1000;
        P_LONG("Delay(100): milliseconds / 100", (i + 50) / 100);
        CloseDevice((struct IORequest *)&tr);
    }
    probe_flush();
    return 0;
}
