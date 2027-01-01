/*
 * Probe: QueryOverscan() of display modes that do not exist, and screens
 * opened far outside the display.  Aladdin 4D 5 passes the rectangle of a
 * failed QueryOverscan() on to SA_Left and SA_Top.
 */
#include "../probe.h"
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/modeid.h>
#include <clib/intuition_protos.h>
#include <inline/intuition.h>

struct Library *IntuitionBase = NULL;

static void query(const char *what, ULONG id, LONG type)
{
    struct Rectangle r;
    LONG ok;
    r.MinX = 1111; r.MinY = 2222; r.MaxX = 3333; r.MaxY = 4444;
    ok = QueryOverscan(id, &r, type);
    probe_s(what); probe_s(ok ? ": TRUE " : ": FALSE ");
    probe_dec(r.MinX); probe_ch(' '); probe_dec(r.MinY); probe_ch(' ');
    probe_dec(r.MaxX); probe_ch(' '); probe_dec(r.MaxY); probe_ch('\n');
}

static void open_at(LONG left, LONG top)
{
    struct TagItem t[7];
    struct Screen *s;
    t[0].ti_Tag = SA_Left;      t[0].ti_Data = left;
    t[1].ti_Tag = SA_Top;       t[1].ti_Data = top;
    t[2].ti_Tag = SA_Width;     t[2].ti_Data = 640;
    t[3].ti_Tag = SA_Height;    t[3].ti_Data = 200;
    t[4].ti_Tag = SA_Depth;     t[4].ti_Data = 2;
    t[5].ti_Tag = SA_DisplayID; t[5].ti_Data = HIRES_KEY;
    t[6].ti_Tag = TAG_DONE;
    probe_s("at "); probe_dec(left); probe_ch(' '); probe_dec(top); probe_s(": ");
    if ((s = OpenScreenTagList(NULL, t)))
    {
        probe_dec(s->LeftEdge); probe_ch(' '); probe_dec(s->TopEdge);
        probe_s(" viewport "); probe_dec(s->ViewPort.DxOffset); probe_ch(' '); probe_dec(s->ViewPort.DyOffset);
        probe_ch('\n');
        CloseScreen(s);
    }
    else
        probe_s("no screen\n");
}

int main(void)
{
    static const WORD pos[][2] = { {0,0}, {44,0}, {44,-25560}, {0,-1}, {0,-50}, {0,-200}, {0,-300}, {0,100}, {0,300}, {0,20000},
                                   {-10,0}, {-100,0}, {-700,0}, {10,0}, {100,0}, {700,0}, {20000,0} };
    int i;

    if (!(IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 39))) return 0;
    query("hires text", HIRES_KEY, OSCAN_TEXT);
    query("type 0", HIRES_KEY, 0);
    query("type 9", HIRES_KEY, 9);
    query("card mode", 0x40120002, OSCAN_TEXT);
    query("no mode", 0x12345678, OSCAN_TEXT);
    query("INVALID_ID", INVALID_ID, OSCAN_TEXT);
    for (i = 0; i < (int)(sizeof(pos) / sizeof(pos[0])); i++) open_at(pos[i][0], pos[i][1]);
    CloseLibrary(IntuitionBase);
    return 0;
}
