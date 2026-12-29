/*
 * Probe: GfxNew()/GfxAssociate()/GfxLookUp()/GfxFree(), ExtendFont()/
 * StripFont(), WeighTAMatch(), TextFit() and TextExtent() at their limits,
 * and the outline pen macros (SetOutlinePen, SetWriteMask, SetMaxPen).
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <utility/tagitem.h>
#include <graphics/gfxbase.h>
#include <graphics/gfxnodes.h>
#include <graphics/gfxmacros.h>
#include <graphics/rastport.h>
#include <graphics/rpattr.h>
#include <graphics/text.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/graphics_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <inline/graphics.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;
struct GfxBase *GfxBase = NULL;

static void v(const char *n, LONG x)
{
    probe_s(n);
    probe_s(" = ");
    probe_dec(x);
    probe_ch('\n');
}

static void nodes(void)
{
    static const UWORD t[] = { VIEW_EXTRA_TYPE, VIEWPORT_EXTRA_TYPE, SPECIAL_MONITOR_TYPE, MONITOR_SPEC_TYPE };
    static LONG key;
    int i;

    for (i = 0; i < 4; i++) {
        struct ExtendedNode *n = GfxNew(t[i]);

        probe_s("GfxNew ");
        probe_dec(t[i]);
        if (!n) {
            probe_s(" NULL\n");
            continue;
        }
        probe_s(" ln_Type ");
        probe_dec(n->xln_Type);
        probe_s(" pri ");
        probe_dec(n->xln_Pri);
        probe_s(" subsys ");
        probe_dec(n->xln_Subsystem);
        probe_s(" subtype ");
        probe_dec(n->xln_Subtype);
        probe_s(" library ");
        probe_dec((APTR)n->xln_Library == (APTR)GfxBase);
        probe_s(" name ");
        probe_dec(n->xln_Name != 0);
        probe_s(" lookup ");
        probe_dec(GfxLookUp(&key) != 0);
        if (t[i] == VIEW_EXTRA_TYPE || t[i] == VIEWPORT_EXTRA_TYPE) {
            GfxAssociate(&key, n);
            probe_s(" after GfxAssociate ");
            probe_dec(GfxLookUp(&key) == n);
        }
        GfxFree(n);
        probe_s(" after GfxFree ");
        probe_dec(GfxLookUp(&key) != 0);
        probe_ch('\n');
    }
}

static void fonts(void)
{
    static const struct { WORD ry; UBYTE rs, rf; WORD ty; UBYTE ts, tf; } w[] = {
        { 8, 0, 0, 8, 0, 0 }, { 8, 0, 0, 9, 0, 0 }, { 8, 0, 0, 7, 0, 0 }, { 11, 0, 0, 8, 0, 0 }, { 8, 0, 0, 16, 0, 0 },
        { 16, 0, 0, 8, 0, 0 }, { 8, FSF_BOLD, 0, 8, 0, 0 }, { 8, 0, 0, 8, FSF_BOLD, 0 }, { 8, FSF_ITALIC, 0, 8, 0, 0 },
        { 8, 0, 0, 8, FSF_ITALIC, 0 }, { 8, FSF_UNDERLINED, 0, 8, 0, 0 }, { 8, 0, 0, 8, FSF_UNDERLINED, 0 },
        { 8, FSF_EXTENDED, 0, 8, 0, 0 }, { 8, 0, 0, 8, FSF_EXTENDED, 0 }, { 8, 0, FPF_ROMFONT, 8, 0, FPF_DISKFONT },
        { 8, 0, FPF_DISKFONT, 8, 0, FPF_ROMFONT }, { 8, 0, FPF_PROPORTIONAL, 8, 0, 0 }, { 8, 0, 0, 8, 0, FPF_PROPORTIONAL },
        { 8, 0, FPF_REVPATH, 8, 0, 0 }, { 8, 0, 0, 8, 0, FPF_REVPATH }, { 8, 0, FPF_DESIGNED, 8, 0, 0 },
        { 8, 0, 0, 8, 0, FPF_DESIGNED }, { 8, 0, FPF_TALLDOT, 8, 0, 0 }, { 8, 0, 0, 8, 0, FPF_WIDEDOT }, { 200, 0, 0, 8, 0, 0 } };
    static const ULONG d[][2] = { { 0x00640064, 0x00640064 }, { 0x00640064, 0x00320064 }, { 0x00640064, 0x00640032 }, { 0x00320064, 0x00640064 },
        { 0x00640032, 0x00640064 }, { 0x00640064, 0x00650064 }, { 0x00640064, 0x00c80064 }, { 0x00640064, 0x00c800c8 }, { 0x00640064, 0 },
        { 0, 0x00640064 }, { 0, 0x00640032 }, { 0x00640032, 0 }, { 0x00640064, 0x00210064 }, { 0x00640064, 0x00010064 }, { 0x00640064, 0x00c80032 },
        { 0x00640064, 0x03e80064 }, { 0x00640064, 0x005a0064 }, { 0x00640064, 0x004b0064 } };
    struct TextAttr ta = { "topaz.font", 8, 0, 0 };
    struct TextFont *f, *own;
    int i;

    for (i = 0; i < sizeof w / sizeof *w; i++) {
        struct TTextAttr r = { "a.font", 0, 0, 0, NULL }, t = { "a.font", 0, 0, 0, NULL };

        r.tta_YSize = w[i].ry; r.tta_Style = w[i].rs; r.tta_Flags = w[i].rf;
        t.tta_YSize = w[i].ty; t.tta_Style = w[i].ts; t.tta_Flags = w[i].tf;
        probe_s("WeighTAMatch ");
        probe_dec(i);
        probe_ch(' ');
        probe_dec(WeighTAMatch((struct TextAttr *)&r, (struct TextAttr *)&t, NULL));
        probe_ch('\n');
    }
    for (i = 0; i < sizeof d / sizeof *d; i++) {
        struct TagItem rt[2] = { { TA_DeviceDPI, d[i][0] }, { TAG_DONE, 0 } }, tt[2] = { { TA_DeviceDPI, d[i][1] }, { TAG_DONE, 0 } };
        struct TTextAttr r = { "a.font", 8, FSF_TAGGED, 0, rt }, t = { "a.font", 8, 0, 0, NULL };

        if (!d[i][0])
            r.tta_Style = 0;
        probe_s("WeighTAMatch DPI ");
        probe_hex(d[i][0], 8);
        probe_ch(' ');
        probe_hex(d[i][1], 8);
        probe_ch(' ');
        probe_dec(WeighTAMatch((struct TextAttr *)&r, (struct TextAttr *)&t, d[i][1] ? tt : NULL));
        t.tta_Style = FSF_TAGGED;
        t.tta_Tags = tt;
        probe_ch(' ');
        probe_dec(d[i][1] ? WeighTAMatch((struct TextAttr *)&r, (struct TextAttr *)&t, NULL) : 0);
        probe_ch('\n');
    }
    f = OpenFont(&ta);
    own = AllocMem(sizeof *own, MEMF_CLEAR | MEMF_PUBLIC);
    CopyMem(f, own, sizeof *own);
    own->tf_Accessors = 0;
    own->tf_Style = 0;
    own->tf_Extension = NULL;
    own->tf_Message.mn_Node.ln_Name = "own.font";
    v("ExtendFont(ROM font)", ExtendFont(f, NULL) != 0);
    v("ExtendFont(own)", ExtendFont(own, NULL));
    v("  tf_Extension", own->tf_Extension != 0);
    v("  FSB_TAGGED", (own->tf_Style & FSF_TAGGED) != 0);
    if (own->tf_Extension) {
        struct TextFontExtension *e = (struct TextFontExtension *)own->tf_Extension;

        v("  tfe_MatchWord", e->tfe_MatchWord);
        v("  tfe_BackPtr", e->tfe_BackPtr == own);
        v("  tfe_Tags", e->tfe_Tags != 0);
        v("  TE0F_NOREMFONT", (e->tfe_Flags0 & TE0F_NOREMFONT) != 0);
    }
    v("ExtendFont(own) again", ExtendFont(own, NULL));
    StripFont(own);
    v("after StripFont: tf_Extension", own->tf_Extension != 0);
    v("  FSB_TAGGED", (own->tf_Style & FSF_TAGGED) != 0);
    FreeMem(own, sizeof *own);
    CloseFont(f);
}

static void ext(const char *n, LONG r, struct TextExtent *te)
{
    probe_s(n);
    probe_s(" -> ");
    probe_dec(r);
    probe_s(" w ");
    probe_dec(te->te_Width);
    probe_s(" h ");
    probe_dec(te->te_Height);
    probe_s(" (");
    probe_dec(te->te_Extent.MinX);
    probe_ch(',');
    probe_dec(te->te_Extent.MinY);
    probe_s(")-(");
    probe_dec(te->te_Extent.MaxX);
    probe_ch(',');
    probe_dec(te->te_Extent.MaxY);
    probe_s(")\n");
}

static void extents(struct RastPort *rp)
{
    static const UBYTE st[] = { 0, FSF_BOLD, FSF_ITALIC, FSF_BOLD | FSF_ITALIC, FSF_UNDERLINED };
    static const WORD fit[][2] = { { 0, 100 }, { 7, 100 }, { 8, 100 }, { 9, 100 }, { 33, 100 }, { 800, 100 }, { 800, 7 }, { 800, 8 }, { -5, 100 } };
    struct TextExtent te, con;
    int i;

    for (i = 0; i < 5; i++) {
        SetSoftStyle(rp, st[i], 255);
        probe_dec(st[i]);
        probe_ch(' ');
        TextExtent(rp, "Hello", 5, &te);
        ext("TextExtent", 0, &te);
    }
    SetSoftStyle(rp, 0, 255);
    TextExtent(rp, "", 0, &te);
    ext("TextExtent empty", 0, &te);
    rp->TxSpacing = 3;
    TextExtent(rp, "Hello", 5, &te);
    ext("TextExtent spacing 3", TextLength(rp, "Hello", 5), &te);
    rp->TxSpacing = 0;
    for (i = 0; i < 9; i++) {
        LONG r;

        te.te_Width = te.te_Height = te.te_Extent.MinX = te.te_Extent.MinY = te.te_Extent.MaxX = te.te_Extent.MaxY = 99;
        r = TextFit(rp, "Hello World", 11, &te, NULL, 1, fit[i][0], fit[i][1]);
        probe_dec(fit[i][0]);
        probe_ch('x');
        probe_dec(fit[i][1]);
        probe_ch(' ');
        ext("TextFit", r, &te);
    }
    con.te_Extent.MinX = 0; con.te_Extent.MaxX = 30; con.te_Extent.MinY = -6; con.te_Extent.MaxY = 1;
    con.te_Width = 100; con.te_Height = 8;
    ext("TextFit constrained", TextFit(rp, "Hello World", 11, &te, &con, 1, 800, 100), &te);
    con.te_Width = 17;
    ext("TextFit constrained width", TextFit(rp, "Hello World", 11, &te, &con, 1, 800, 100), &te);
    con.te_Width = 100; con.te_Extent.MinY = -5;
    ext("TextFit constrained height", TextFit(rp, "Hello World", 11, &te, &con, 1, 800, 100), &te);
    ext("TextFit backwards", TextFit(rp, "Hello World" + 10, 11, &te, NULL, -1, 33, 100), &te);
}

static void pens(struct RastPort *rp)
{
    int i;

    v("Flags at first", rp->Flags);
    v("AOlPen", (BYTE)rp->AOlPen);
    v("SetOutlinePen 2", SetOutlinePen(rp, 2));
    v("  Flags", rp->Flags);
    v("  AOlPen", (BYTE)rp->AOlPen);
    v("  GetOutlinePen", GetOutlinePen(rp));
    v("SetOutlinePen 3", SetOutlinePen(rp, 3));
    BNDRYOFF(rp);
    v("BNDRYOFF Flags", rp->Flags);
    v("SetWriteMask 5", SetWriteMask(rp, 5));
    v("  Mask", (UBYTE)rp->Mask);
    for (i = 0; i < 6; i++) {
        static const UWORD p[] = { 0, 1, 2, 3, 9, 255 };

        SetMaxPen(rp, p[i]);
        probe_s("SetMaxPen ");
        probe_dec(p[i]);
        v(" Mask", (UBYTE)rp->Mask);
    }
    for (i = 0; i < 6; i++) {
        static const UWORD p[] = { 0, 1, 2, 3, 9, 255 };
        struct TagItem t[2] = { { RPTAG_MaxPen, p[i] }, { TAG_DONE, 0 } };
        ULONG x = 77;

        rp->Mask = 5;
        SetRPAttrsA(rp, t);
        probe_s("RPTAG_MaxPen ");
        probe_dec(p[i]);
        probe_s(" Mask ");
        probe_dec((UBYTE)rp->Mask);
        t[0].ti_Data = (ULONG)&x;
        GetRPAttrsA(rp, t);
        v(" get", x);
    }
}

int main(void)
{
    struct RastPort rp;
    struct BitMap *bm;

    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 39);
    if (!GfxBase)
        return 20;
    bm = AllocBitMap(320, 40, 2, BMF_CLEAR, NULL);
    InitRastPort(&rp);
    rp.BitMap = bm;
    {
        struct TextAttr ta = { "topaz.font", 8, 0, 0 };
        struct TextFont *f = OpenFont(&ta);

        SetFont(&rp, f);
        nodes();
        fonts();
        extents(&rp);
        pens(&rp);
        CloseFont(f);
    }
    WaitBlit();
    FreeBitMap(bm);
    CloseLibrary((struct Library *)GfxBase);
    return 0;
}
