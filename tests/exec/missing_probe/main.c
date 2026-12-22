/*
 * missing_probe - asks for things the environment does not have, so the
 * log of missing things (src/lxa/lxa_missing.c, lxa_get_missing_log())
 * can be checked: a library that does not exist, a library version that
 * is too new, a device that does not exist, a font that does not exist,
 * a font size that does not exist and a volume that is not mounted.
 */

#include <exec/types.h>
#include <exec/io.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <graphics/text.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/diskfont_protos.h>
#include <clib/graphics_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <inline/diskfont.h>
#include <inline/graphics.h>
#include <stdio.h>

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;
struct Library *DiskfontBase = NULL;
struct GfxBase *GfxBase = NULL;

int main(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    struct IORequest io;
    struct TextAttr ta;
    struct TextFont *f;
    struct Library *l;
    BPTR lock;

    printf("missing_probe: start\n");

    l = OpenLibrary((STRPTR)"lxa_nosuch.library", 3);
    printf("missing_probe: no such library -> %s\n", l ? "opened" : "NULL");

    l = OpenLibrary((STRPTR)"exec.library", 999);
    printf("missing_probe: exec.library 999 -> %s\n", l ? "opened" : "NULL");

    io.io_Message.mn_Length = sizeof(io);
    printf("missing_probe: no such device -> %d\n",
           (int)OpenDevice((STRPTR)"lxa_nosuch.device", 0, &io, 0));

    DiskfontBase = OpenLibrary((STRPTR)"diskfont.library", 36);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 36);
    if (DiskfontBase && GfxBase)
    {
        ta.ta_Name = (STRPTR)"lxa_nosuch.font";
        ta.ta_YSize = 11;
        ta.ta_Style = 0;
        ta.ta_Flags = 0;
        f = OpenDiskFont(&ta);
        printf("missing_probe: no such font -> %s\n", f ? "opened" : "NULL");
        if (f)
            CloseFont(f);

        ta.ta_Name = (STRPTR)"topaz.font";
        ta.ta_YSize = 13;
        f = OpenDiskFont(&ta);
        printf("missing_probe: topaz 13 -> %s\n", f ? "a font" : "NULL");
        if (f)
            CloseFont(f);
    }

    /* no "Please insert volume" requester */
    me->pr_WindowPtr = (APTR)-1;
    lock = Lock((STRPTR)"LxaNoSuchVolume:file", ACCESS_READ);
    printf("missing_probe: no such volume -> %s\n", lock ? "locked" : "NULL");
    if (lock)
        UnLock(lock);

    if (GfxBase)
        CloseLibrary((struct Library *)GfxBase);
    if (DiskfontBase)
        CloseLibrary(DiskfontBase);
    printf("missing_probe: done\n");
    return 0;
}
