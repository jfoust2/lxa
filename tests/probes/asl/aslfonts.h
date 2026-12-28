/*
 * Shared by the asl font requester probes: a FONTS: drawer of known
 * contents, made from topaz 8 (rows repeated for the other heights), and
 * the pens of a window as a checksum or a file.
 */
#include "aslprobe.h"
#include <graphics/gfxbase.h>
#include <graphics/text.h>
#include <diskfont/diskfont.h>

#define fo ((struct FontRequester *)fr)

struct FontFile
{
    ULONG hunk[8];
    UWORD code[2];
    UBYTE dfh[4 + 14 + 2 + 2 + 4 + 32];     /* DiskFontHeader up to dfh_TF, 58 bytes from the code */
    UBYTE tf[52];
    UBYTE pad[2];
};

static void put16(UBYTE *p, UWORD v) { p[0] = v >> 8; p[1] = v; }
static void put32(UBYTE *p, ULONG v) { put16(p, v >> 16); put16(p + 2, v); }

#define FF_HEAD 4                           /* moveq #0,d0; rts */
#define FF_DFH  4                           /* the DiskFontHeader */
#define FF_TF   (FF_DFH + 14 + 2 + 2 + 4 + 32)
#define FF_LOC  (FF_TF + 52)
#define FF_NCH  96                          /* 32..126 and the default glyph */

/* one font file; width 0: proportional, 7 wide and every third character 9 */
static void fontfile(const char *drawer_name, const char *name, WORD size, UBYTE style, WORD width)
{
    BOOL prop = width != 8;
    static UBYTE b[8192];
    static struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, 0 };
    struct TextFont *t = OpenFont(&ta);
    UBYTE *c = b + 32, *p;
    WORD mod = FF_NCH, y, i, space = FF_LOC + FF_NCH * 4;
    WORD data = space + (prop ? FF_NCH * 4 : 0);        /* spacing and kerning */
    LONG len = (data + mod * size + 3) & ~3;
    ULONG rel[4];
    WORD nrel = 0;
    char path[80];
    BPTR f;

    memset(b, 0, sizeof(b));
    put16(c, 0x7000);
    put16(c + 2, 0x4e75);
    c[FF_DFH + 8] = NT_FONT;
    put32(c + FF_DFH + 10, FF_DFH + 22); rel[nrel++] = FF_DFH + 10;
    put16(c + FF_DFH + 14, DFH_ID);
    put16(c + FF_DFH + 16, 1);
    strcpy((char *)c + FF_DFH + 22, name);
    p = c + FF_TF;
    p[8] = NT_FONT;
    put32(p + 10, FF_DFH + 22); rel[nrel++] = FF_TF + 10;
    put16(p + 20, size);
    p[22] = style;
    p[23] = FPF_DISKFONT | FPF_DESIGNED | (width ? 0 : FPF_PROPORTIONAL);
    put16(p + 24, width ? width : 8);
    put16(p + 26, size - size / 4 - 1);
    put16(p + 28, 1);
    p[32] = 32;
    p[33] = 126;
    put32(p + 34, data); rel[nrel++] = FF_TF + 34;
    put16(p + 38, mod);
    put32(p + 40, FF_LOC); rel[nrel++] = FF_TF + 40;
    for (i = 0; i < FF_NCH; i++) {
        ULONG loc = ((ULONG *)t->tf_CharLoc)[i < 95 ? i + 32 - t->tf_LoChar : 1];

        put16(c + FF_LOC + 4 * i, i * 8);
        put16(c + FF_LOC + 4 * i + 2, 8);
        if (prop)
            put16(c + space + 2 * i, width ? width : i % 3 ? 7 : 9);
        for (y = 0; y < size; y++)
            c[data + mod * y + i] = ((UBYTE *)t->tf_CharData)[(y * 8 / size) * t->tf_Modulo + (loc >> 19)];
    }
    CloseFont(t);
    put32(b, 0x3f3); put32(b + 8, 1); put32(b + 20, len / 4);
    put32(b + 24, 0x3e9); put32(b + 28, len / 4);
    p = c + len;
    put32(p, 0x3ec); put32(p + 4, nrel + (prop ? 2 : 0)); put32(p + 8, 0); p += 12;
    if (prop) {
        put32(c + FF_TF + 44, space);
        put32(p, FF_TF + 44); p += 4;
        put32(c + FF_TF + 48, space + FF_NCH * 2);
        put32(p, FF_TF + 48); p += 4;
    }
    for (i = 0; i < nrel; i++, p += 4)
        put32(p, rel[i]);
    put32(p, 0); put32(p + 4, 0x3f2); p += 8;

    strcpy(path, "RAM:aslf/"); strcat(path, drawer_name);
    drawer(path);
    strcat(path, "/");
    i = strlen(path);
    if (size >= 10) path[i++] = '0' + size / 10;
    path[i++] = '0' + size % 10;
    path[i] = 0;
    f = Open((STRPTR)path, MODE_NEWFILE);
    if (f) {
        Write(f, b, p - b);
        Close(f);
    }
}

/* a family: its .font file and the font files */
static void family(const char *name, WORD width, const UBYTE *sizes)
{
    static UBYTE fc[4 + 12 * 260];
    char full[40], path[80];
    BPTR f;
    int n = 0;

    strcpy(full, name); strcat(full, ".font");
    memset(fc, 0, sizeof(fc));
    for (; sizes[n]; n++) {
        UBYTE *e = fc + 4 + 260 * n, *q;

        fontfile(name, full, sizes[n], 0, width);
        strcpy((char *)e, name); strcat((char *)e, "/");
        q = e + strlen((char *)e);
        if (sizes[n] >= 10) *q++ = '0' + sizes[n] / 10;
        *q = '0' + sizes[n] % 10;
        put16(e + 256, sizes[n]);
        e[258] = 0;
        e[259] = FPF_DISKFONT | FPF_DESIGNED | (width ? 0 : FPF_PROPORTIONAL);
    }
    put16(fc, FCH_ID);
    put16(fc + 2, n);
    strcpy(path, "RAM:aslf/"); strcat(path, full);
    f = Open((STRPTR)path, MODE_NEWFILE);
    if (f) {
        Write(f, fc, 4 + 260 * n);
        Close(f);
    }
}

static BPTR old_fonts;

static void fonts(void)
{
    static const UBYTE a[] = { 8, 9, 11, 20, 0 }, b[] = { 10, 14, 0 }, c[] = { 8, 0 },
                       d[] = { 7, 8, 9, 10, 11, 12, 13, 15, 17, 18, 0 }, e[] = { 24, 30, 0 };

    old_fonts = Lock("FONTS:", ACCESS_READ);
    drawer("RAM:aslf");
    family("amber", 8, a);
    family("birch", 0, b);
    family("Cedar", 8, c);
    family("dogwood", 8, d);
    family("Elm_tree_with_long_name", 0, e);
    AssignLock("FONTS", Lock("RAM:aslf", ACCESS_READ));
}

static void fonts_done(void)
{
    if (old_fonts)
        AssignLock("FONTS", old_fonts);
}

/* the window's pens: into a file (tools) or as a checksum */
static ULONG pens(struct Window *w, const char *path)
{
    static UBYTE line[1024];
    ULONG h = 5381;
    BPTR f = path ? Open((STRPTR)path, MODE_NEWFILE) : 0;
    int x, y;

    if (f) {
        UBYTE hd[4];
        put16(hd, w->Width); put16(hd + 2, w->Height);
        Write(f, hd, 4);
    }
    for (y = 0; y < w->Height; y++) {
        for (x = 0; x < w->Width; x++) {
            line[x] = ReadPixel(w->RPort, x, y);
            h = h * 33 + line[x];
        }
        if (f)
            Write(f, line, w->Width);
    }
    if (f)
        Close(f);
    return h;
}

/* a click on the middle of the gadget with this ID (string gadgets keep the
 * menu shortcuts for themselves, so Cancel is clicked too) */
static void hit(struct Window *w, UWORD id)
{
    struct Gadget *g;

    for (g = w->FirstGadget; g; g = g->NextGadget)
        if (!(g->GadgetType & GTYP_SYSTYPEMASK) && g->GadgetID == id && g->Width) {
            click(w->LeftEdge + g->LeftEdge + g->Width / 2, w->TopEdge + g->TopEdge + g->Height / 2, 0, 1);
            return;
        }
}

static void cancel(struct Window *w)
{
    int i;

    if (answer < 0)
        hit(w, 2);
    for (i = 0; i < 100 && answer < 0; i++)
        Delay(2);
    if (answer < 0) {
        probe_s("still open\n");
        probe_flush();
        Wait(0);
    }
    FreeAslRequest(fr);
    ntags = 0;
    tags[0].ti_Tag = TAG_DONE;
}
