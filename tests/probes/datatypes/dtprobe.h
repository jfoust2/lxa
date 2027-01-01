/* dtprobe.h - shared helpers of the datatypes probes (Phase 253) */
#ifndef DTPROBE_H
#define DTPROBE_H
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <intuition/classes.h>
#include <intuition/classusr.h>
#include <intuition/gadgetclass.h>
#include <intuition/icclass.h>
#include <graphics/gfxbase.h>
#include <graphics/view.h>
#include <utility/hooks.h>
#include <datatypes/datatypes.h>
#include <datatypes/datatypesclass.h>
#include <datatypes/pictureclass.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/utility_protos.h>
#include <clib/datatypes_protos.h>
#include <inline/exec.h>
#include <inline/intuition.h>
#include <inline/graphics.h>
#include <inline/utility.h>
#include <inline/datatypes.h>
#include "../probe.h"

extern struct ExecBase *SysBase;
struct IntuitionBase *IntuitionBase = NULL;
struct GfxBase *GfxBase = NULL;
struct Library *UtilityBase = NULL;
struct Library *DataTypesBase = NULL;

static int dt_open(void)
{
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    UtilityBase = OpenLibrary((STRPTR)"utility.library", 39);
    DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39);
    if (!DataTypesBase)
        probe_s("no datatypes.library\n");
    return DataTypesBase != NULL;
}

static void dt_close(void)
{
    if (DataTypesBase) CloseLibrary(DataTypesBase);
    CloseLibrary(UtilityBase);
    CloseLibrary((struct Library *)GfxBase);
    CloseLibrary((struct Library *)IntuitionBase);
}

/* what amiga.lib's DoMethodA() does */
static ULONG dom(Object *o, APTR msg)
{
    return CallHookPkt(&OCLASS(o)->cl_Dispatcher, o, msg);
}

static ULONG get1(Object *o, ULONG tag, ULONG *v)
{
    struct TagItem t[2];
    t[0].ti_Tag = tag; t[0].ti_Data = (ULONG)v; t[1].ti_Tag = TAG_DONE;
    return GetDTAttrsA(o, t);
}

/* ---- writing IFF files ---- */
static UBYTE fbuf[40000];
static LONG flen;
static void b1(int c) { fbuf[flen++] = c; }
static void b2(int c) { b1(c >> 8); b1(c & 255); }
static void b4(ULONG c) { b2(c >> 16); b2(c & 65535); }
static void bid(const char *s) { b1(s[0]); b1(s[1]); b1(s[2]); b1(s[3]); }
static LONG chunk;
static void copen(const char *id) { bid(id); chunk = flen; b4(0); }
static void cclose(void)
{
    LONG n = flen - chunk - 4;
    if (n & 1) b1(0);
    fbuf[chunk] = n >> 24; fbuf[chunk + 1] = n >> 16; fbuf[chunk + 2] = n >> 8; fbuf[chunk + 3] = n;
}
static void fput(const char *name)
{
    BPTR f = Open((STRPTR)name, MODE_NEWFILE);
    LONG n = flen - 8;
    fbuf[4] = n >> 24; fbuf[5] = n >> 16; fbuf[6] = n >> 8; fbuf[7] = n;
    if (f) { Write(f, fbuf, flen); Close(f); }
}

#define F_NOBODY  1
#define F_NOCMAP  2
#define F_TRUNC   4      /* half of the body */
#define F_TEXTS   8      /* NAME, AUTH, ANNO, (c), FVER */
#define F_GRAB    16
#define F_NOBMHD  32
#define F_MORECMAP 64
#define F_LESSCMAP 128

/* an ILBM whose pixel (x,y) is (x / 4 + y / 4) modulo the number of colours */
static void ilbm(const char *name, int w, int h, int d, int comp, int mask, ULONG camg, int flags)
{
    int x, y, p, i, bpr = ((w + 15) >> 4) * 2, planes = d + (mask == 1), nc = 1 << d;
    UBYTE row[128];

    flen = 0;
    bid("FORM"); b4(0); bid("ILBM");
    if (flags & F_TEXTS)
    {
        copen("NAME"); for (i = 0; "A picture"[i]; i++) b1("A picture"[i]); cclose();
        copen("AUTH"); for (i = 0; "Somebody"[i]; i++) b1("Somebody"[i]); cclose();
        copen("ANNO"); for (i = 0; "A note"[i]; i++) b1("A note"[i]); cclose();
        copen("(c) "); for (i = 0; "Nobody"[i]; i++) b1("Nobody"[i]); cclose();
        copen("FVER"); for (i = 0; "$VER: pic 1.2"[i]; i++) b1("$VER: pic 1.2"[i]); cclose();
    }
    if (!(flags & F_NOBMHD))
    {
        copen("BMHD");
        b2(w); b2(h); b2(3); b2(5); b1(d); b1(mask); b1(comp); b1(0); b2(1); b1(10); b1(11); b2(320); b2(200);
        cclose();
    }
    if (!(flags & F_NOCMAP))
    {
        copen("CMAP");
        for (i = 0; i < (flags & F_MORECMAP ? nc * 4 : flags & F_LESSCMAP ? nc / 2 : camg != ~0UL && (camg & 0x800) ? 1 << (d - 2) : camg != ~0UL && (camg & 0x80) ? 32 : nc); i++)
        {
            b1((i * 0x35) & 0xf0); b1((i * 0x5b) & 0xf0); b1((i * 0x97) & 0xf0);
        }
        cclose();
    }
    if (flags & F_GRAB) { copen("GRAB"); b2(7); b2(9); cclose(); }
    if (camg != ~0UL) { copen("CAMG"); b4(camg); cclose(); }
    if (!(flags & F_NOBODY))
    {
        copen("BODY");
        for (y = 0; y < ((flags & F_TRUNC) ? h / 2 : h); y++)
            for (p = 0; p < planes; p++)
            {
                for (i = 0; i < bpr; i++) row[i] = 0;
                for (x = 0; x < w; x++)
                {
                    int c = (x / 4 + y / 4) & ((1 << d) - 1);
                    if (p < d ? (c >> p) & 1 : (x ^ y) & 1) row[x >> 3] |= 128 >> (x & 7);
                }
                if (comp)
                {
                    /* a run when the whole row is one byte, else a literal */
                    for (i = 1; i < bpr && row[i] == row[0]; i++) ;
                    if (i == bpr && bpr > 1) { b1(257 - bpr); b1(row[0]); }
                    else { b1(128); b1(bpr - 1); for (i = 0; i < bpr; i++) b1(row[i]); }
                }
                else
                    for (i = 0; i < bpr; i++) b1(row[i]);
            }
        cclose();
    }
    fput(name);
}

static int show_rows;

/* a bitmap's pixels (w x h) as a hash and its first two rows of cells */
static void show_bm(const char *label, struct BitMap *bm, int w, int h)
{
    struct RastPort rp;
    ULONG hash = 2166136261UL;
    int x, y;

    probe_s(label);
    if (!bm) { probe_s(" = NULL\n"); return; }
    InitRastPort(&rp);
    rp.BitMap = bm;
    probe_s(": depth "); probe_dec(GetBitMapAttr(bm, BMA_DEPTH));
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
        {
            hash ^= ReadPixel(&rp, x, y); hash *= 16777619UL;
        }
    probe_s(" hash "); probe_hex(hash, 8);
    if (w <= 40 && show_rows)
        for (y = 0; y < show_rows; y++)
        {
            probe_s("\n   ");
            for (x = 0; x < w; x++) { probe_ch(' '); probe_dec(ReadPixel(&rp, x, y)); }
        }
    probe_s(" cells");
    for (x = 0; x < w && x < 64; x += 4) { probe_ch(' '); probe_dec(ReadPixel(&rp, x, 0)); }
    probe_ch('\n');
}
static void show_colors(Object *o)
{
    ULONG n = 0, reg = 0, cr = 0, gr = 0, t1 = 0, t2 = 0, k, i;
    get1(o, PDTA_NumColors, &n); get1(o, PDTA_ColorRegisters, &reg); get1(o, PDTA_CRegs, &cr);
    get1(o, PDTA_GRegs, &gr); get1(o, PDTA_ColorTable, &t1); get1(o, PDTA_ColorTable2, &t2);
    k = n > 8 ? 8 : n;
    if (reg) P_BYTES("  registers", (APTR)reg, k * 3);
    if (cr) { probe_s("  cregs ="); for (i = 0; i < 12 && i < k * 3; i++) { probe_ch(' '); probe_hex(((ULONG *)cr)[i], 8); } probe_ch('\n'); }
    if (gr) { probe_s("  gregs ="); for (i = 0; i < 12 && i < k * 3; i++) { probe_ch(' '); probe_hex(((ULONG *)gr)[i], 8); } probe_ch('\n'); }
    if (t1) P_BYTES("  table", (APTR)t1, k);
    if (t2)     /* only what the picture uses: the rest is a guess of 3.1's */
    {
        probe_s("  table2 =");
        for (i = 0; i < k; i++) { probe_ch(' '); if (((UBYTE *)t1)[i]) probe_dec(((UBYTE *)t2)[i]); else probe_ch('-'); }
        probe_ch('\n');
    }
}

static void show_bmhd(Object *o)
{
    ULONG v = 0;
    get1(o, PDTA_BitMapHeader, &v);
    if (v) P_BYTES("  bmhd", (APTR)v, 20);
}

static ULONG proclayout(Object *o)
{
    ULONG m[3];
    m[0] = DTM_PROCLAYOUT; m[1] = 0; m[2] = 1;
    return dom(o, m);
}

static void show_maps(Object *o, int w, int h)
{
    ULONG a = 0, b = 0, c = 0;
    get1(o, PDTA_BitMap, &a); get1(o, PDTA_DestBitMap, &b); get1(o, PDTA_ClassBitMap, &c);
    show_bm("  BitMap", (struct BitMap *)a, w, h);
    show_bm("  DestBitMap", (struct BitMap *)b, w, h);
    probe_s(c == a ? "  ClassBitMap is BitMap\n" : c == b ? "  ClassBitMap is DestBitMap\n" : "  ClassBitMap is another\n");
}

static Object *mk(const char *name, ULONG t1, ULONG d1, ULONG t2, ULONG d2, ULONG t3, ULONG d3)
{
    struct TagItem t[6];
    Object *o;
    t[0].ti_Tag = DTA_SourceType; t[0].ti_Data = DTST_FILE;
    t[1].ti_Tag = DTA_GroupID; t[1].ti_Data = GID_PICTURE;
    t[2].ti_Tag = t1; t[2].ti_Data = d1; t[3].ti_Tag = t1 ? t2 : TAG_DONE; t[3].ti_Data = d2;
    t[4].ti_Tag = t3; t[4].ti_Data = d3; t[5].ti_Tag = TAG_DONE;
    if (!t1) t[2].ti_Tag = TAG_DONE;
    SetIoErr(0);
    o = NewDTObjectA((APTR)name, t);
    probe_s(name); probe_s(": "); 
    if (o) probe_s("object\n"); else { probe_s("NULL, IoErr "); probe_dec(IoErr()); probe_ch('\n'); }
    return o;
}

#endif
