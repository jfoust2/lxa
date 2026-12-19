/*
 * wbwindow - which screen a NewWindow of Type WBENCHSCREEN opens on when the
 * program has opened screens of Type WBENCHSCREEN itself (DiskCat, AMICUS 15)
 *
 * Only V33 calls are used: the source, built with -mcrt=nix13, also runs on a
 * real 1.3. The expected values come from 1.3 and 3.1.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <inline/exec.h>
#include <inline/intuition.h>
#include <stdio.h>

extern struct ExecBase *SysBase;
struct IntuitionBase *IntuitionBase = NULL;

static struct Screen *a, *b;
static int errors;

static void check(const char *what, struct Screen *given, char expected)
{
    static struct NewWindow nw = { 0, 20, 200, 50, -1, -1, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0, 0, WBENCHSCREEN };
    struct Window *w;
    char got = '-';

    nw.Screen = given;
    w = OpenWindow(&nw);
    if (w)
    {
        got = w->WScreen == a ? 'A' : w->WScreen == b ? 'B' : 'W';
        CloseWindow(w);
    }
    printf("%s: %s: %c\n", got == expected ? "OK" : "FAIL", what, got);
    if (got != expected)
        errors++;
}

int main(void)
{
    static struct NewScreen ns = { 0, 0, 640, 200, 2, 0, 1, HIRES, WBENCHSCREEN, NULL, NULL, NULL, NULL };

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((CONST_STRPTR)"intuition.library", 33);
    if (!IntuitionBase)
        return 20;
    OpenWorkBench();
    printf("start\n");      /* may open the console window */
    a = OpenScreen(&ns);
    if (!a)
        return 20;
    check("one screen, given", a, 'A');
    check("one screen, not given", NULL, 'A');
    b = OpenScreen(&ns);
    if (!b)
        return 20;
    check("B in front, A given", a, 'B');
    check("B in front, B given", b, 'B');
    check("B in front, none given", NULL, 'B');
    ScreenToBack(b);
    check("B at the back, B given", b, 'A');
    ScreenToBack(a);
    check("Workbench in front, A given", a, 'W');
    CloseScreen(b);
    CloseScreen(a);
    check("no own screen", NULL, 'W');
    CloseLibrary((struct Library *)IntuitionBase);
    printf(errors ? "FAILED: wbwindow\n" : "PASS: wbwindow\n");
    return errors ? 20 : 0;
}
