/*
 * lxa - what amigaguide.library and amigaguide.datatype share: the lists of
 * cross references and of the programs that supply pages themselves.
 *
 * Part of lxa. Licensed under the MIT License.
 */
#ifndef GUIDEPRIV_H
#define GUIDEPRIV_H

#include <libraries/amigaguide.h>

struct GuideHost
{
    struct Node           node;         /* ln_Name: of the host */
    struct AmigaGuideHost host;
};

struct GuideShared
{
    struct SignalSemaphore lock;
    struct List            xrefs;       /* struct XRef */
    struct List            hosts;       /* struct GuideHost */
    /* an ARexx program (or a string of ARexx) in the background; port: what
     * it addresses, NULL or empty: REXX */
    void                 (*rexx)(const UBYTE *command, BOOL string, const UBYTE *port);
};

/* GetAmigaGuideAttr(LXA_AGA_Shared, NULL, &shared) */
#define LXA_AGA_Shared  (AGA_Dummy + 0x4c58)

/* for NewDTObjectA(): the help group that hosts are told */
#define LXA_GUIDE_HelpGroup (TAG_USER + 0x4c580001)
/* and the ARexx port of the window */
#define LXA_GUIDE_RexxPort  (TAG_USER + 0x4c580002)
/* from the object: a link wants the window closed */
#define LXA_GUIDE_Close     (TAG_USER + 0x4c580003)

#endif
