#ifndef HAVE_LXA_SCREENPRIV_H
#define HAVE_LXA_SCREENPRIV_H

/*
 * Intuition's private parts behind every Screen and Window it opens.
 *
 * Screen.ExtData and Window.ExtData belong to the program: Eddie B's
 * Training Log (Fish 514) keeps its BitMap pointer in Screen.ExtData, where
 * lxa used to have the host display handle, and none of its colours
 * reached the display any more.  Include after <intuition/screens.h>.
 */
struct LXAScreenPriv
{
    PLANEPTR planes;            /* the block that holds the screen's planes (one
                                 * chip-RAM block, freed by CloseScreen() whatever
                                 * ChangeScreenBuffer() put into BitMap.Planes[]) */
    ULONG    planes_size;
    ULONG    display;           /* host display handle, 0: none */
    WORD     min_left, max_left, min_top;   /* MoveScreen()'s limits */
    /* AmigaOS 3.1 (probe intuition/screenbitmap): RastPort and RasInfo of a
     * screen use a BitMap of its own; the one inside the Screen is a copy
     * of its header.  Only a CUSTOMBITMAP screen uses the one inside. */
    struct BitMap  own;
    struct BitMap *cur;         /* the one Intuition draws into */
    struct BitMap  shown;       /* the planes on the display since the last
                                 * MakeVPort() (the copper list's pointers) */
};
#define LXA_SCREEN_ALLOC_SIZE (sizeof(struct Screen) + sizeof(struct LXAScreenPriv))
#define LXA_SCREEN_PRIV(s)    ((struct LXAScreenPriv *)((struct Screen *)(s) + 1))
#define LXA_SCREEN_BITMAP(s)  (LXA_SCREEN_PRIV(s)->cur)
#define LXA_SCREEN_DISPLAY(s) (LXA_SCREEN_PRIV(s)->display)

struct ZoomData;
struct LXAWindowPriv
{
    struct ZoomData *zoom;      /* ZipWindow(): the alternate box, NULL: none */
    WORD             title_end; /* column after the title text on the screen */
    UWORD            rpt_queue; /* WA_RptQueue */
    BOOL             menu_help; /* WA_MenuHelp */
    BOOL             grouped;   /* WA_HelpGroup was given */
    ULONG            help_group;
};
#define LXA_WINDOW_ALLOC_SIZE (sizeof(struct Window) + sizeof(struct LXAWindowPriv))
#define LXA_WINDOW_ZOOM(w)    (((struct LXAWindowPriv *)((struct Window *)(w) + 1))->zoom)
#define LXA_WINDOW_TITLE_END(w) (((struct LXAWindowPriv *)((struct Window *)(w) + 1))->title_end)
#define LXA_WINDOW_PRIV(w)    ((struct LXAWindowPriv *)((struct Window *)(w) + 1))
#define LXA_WINDOW_RPT_QUEUE(w) (((struct LXAWindowPriv *)((struct Window *)(w) + 1))->rpt_queue)

#endif
