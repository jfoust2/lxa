/*
 * Probe (Phase 254): the commands a link can have and the ARexx scripts of
 * @onopen and @onclose, in a window of the library.
 * rdd: time 150
 */
#define AG_INPUT
#include "ag.h"

static APTR h;
static void cmd(const char *c) { SendAmigaGuideCmdA(h, (STRPTR)c, NULL); Delay(60); }
static void logged(const char *what)
{
    BPTR f; static UBYTE buf[600]; LONG n;
    state(what);
    if ((f = Open((STRPTR)"RAM:log", MODE_OLDFILE))) { n = Read(f, buf, 599); buf[n > 0 ? n : 0] = 0; probe_s((char *)buf); Close(f); DeleteFile((STRPTR)"RAM:log"); }
}
static void press(const char *node) { static char c[40]; int i = 5, j = 0; c[0] = 'L'; c[1] = 'I'; c[2] = 'N'; c[3] = 'K'; c[4] = ' '; while (node[j]) c[i++] = node[j++]; c[i] = 0; cmd(c); logged(node); key(0x44, 0); Delay(150); logged(" return"); }

int main(void)
{
    struct NewAmigaGuide n = { 0 };
    static const char say[] = "/* */\nparse arg a\nif ~open('f', 'RAM:log', 'A') then call open 'f', 'RAM:log', 'W'\ncall writeln 'f', 'script <'a'> address' address()\ncall close 'f'\n";

    begin(); input_open();
    SystemTagList((STRPTR)"Run >NIL: SYS:System/RexxMast >NIL:", NULL); Delay(100);
    wr("RAM:o.rexx", say); wr("RAM:c.rexx", say); wr("RAM:fo.rexx", say); wr("RAM:fc.rexx", say); wr("RAM:x.rexx", say);
    wr("RAM:c.guide", "@database c\n@onopen RAM:fo.rexx\n@onclose RAM:fc.rexx\n@node Main \"Main page\"\nmain\n@endnode\n"
        ""
        "@node system \"System\"\n@{\"s\" system \"echo >RAM:log hello there\"}\n@endnode\n"
        "@node rx \"Rx\"\n@{\"r\" rx \"RAM:x.rexx one two\"}\n@endnode\n@node rxs \"Rxs\"\n@{\"r\" rxs \"call open 'f', 'RAM:log', 'W'; call writeln 'f', 'string' address(); call close 'f'\"}\n@endnode\n"
        "@node scripts \"Scripts\"\n@onopen RAM:o.rexx\n@onclose RAM:c.rexx\n@{\"m\" link Main}\n@endnode\n@node guide \"Guide\"\n@{\"g\" guide \"RAM:t.guide/two\"}\n@endnode\n@node alink \"Alink\"\n@{\"a\" alink two}\n@endnode\n");
    n.nag_Name = (STRPTR)"RAM:c.guide"; n.nag_BaseName = (STRPTR)"AGTest"; n.nag_ClientPort = (STRPTR)"AGTEST";
    h = OpenAmigaGuideAsyncA(&n, NULL); Delay(100); logged("opened"); cmd("LINK Main"); Delay(60); logged("main");
    press("system"); press("rx"); press("rxs"); press("scripts"); Delay(60); logged("later"); press("guide");
    /* close and quit are left out: after one of them 3.1 no longer hears anything */
    CloseAmigaGuide(h); Delay(150); logged("closed");
    return 0;
}
