/*
 * lxa - private interface between datatypes.library (datatypesclass) and
 * lxa's own datatype classes (SYS:Libs/datatypes/#?.datatype).
 *
 * Part of lxa. Licensed under the MIT License.
 *
 * A class library has one public vector, -30: ObtainEngine(), which returns
 * its class.  Classes written for AmigaOS (V39 and later) use the same
 * interface and the documented attributes only, so they work with lxa's
 * datatypesclass and picture.datatype as well.
 */
#ifndef LXA_DTPRIV_H
#define LXA_DTPRIV_H

#include <datatypes/datatypes.h>
#include <datatypes/datatypesclass.h>
#include <datatypes/pictureclass.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <utility/tagitem.h>

/* attributes that only lxa's own code uses */
#define LXA_DTA_ClassBase   (TAG_USER + 0x4c580001)     /* struct Library *: set after OM_NEW; the object then owns its DataType */

/* picture.datatype asks its subclass for the picture: struct lxaDecode.  A
 * class that only knows the documented interface sets PDTA_BitMap instead;
 * rootclass answers 0 for it. */
#define LXA_PDTM_DECODE     0x4c580002
struct lxaDecode
{
    ULONG          MethodID;
    struct BitMap *bm;          /* out: the receiver frees it */
};

/* -30 of a class library.  Inline assembler, because this GCC turns a call
 * of (base - 30) through a pointer into "jsr 30(a6)". */
static inline Class *dt_engine(struct Library *base)
{
    register Class          *res __asm("d0");
    register struct Library *a6  __asm("a6") = base;
    __asm volatile ("jsr a6@(-30:W)" : "=r" (res) : "r" (a6) : "d1", "a0", "a1", "cc", "memory");
    return res;
}

/* for the classes only: they include classlib.h and inline/datatypes.h first */
#ifdef LXA_GADGETS_CLASSLIB_H
extern struct Library *DataTypesBase, *UtilityBase;

static inline void tag(struct TagItem *t, ULONG id, ULONG data)
{
    t->ti_Tag = id;
    t->ti_Data = data;
}

static inline ULONG get1(Object *o, ULONG id)
{
    ULONG v = 0;
    struct TagItem t[2];
    tag(&t[0], id, (ULONG)&v);
    tag(&t[1], TAG_DONE, 0);
    GetDTAttrsA(o, t);
    return v;
}

static inline void notify(Object *o, struct GadgetInfo *gi, struct TagItem *t)
{
    if (gi)
        classlib_Notify(o, gi, t, FALSE);
}

/* do the attributes say how much there is or how much of it is seen? An
 * object draws itself when they arrive, changed or not (probe
 * datatypes/redraw); MultiView relies on it */
static inline BOOL has_sizes(struct TagItem *tags)
{
    return FindTagItem(DTA_VisibleVert, tags) || FindTagItem(DTA_TotalVert, tags) ||
           FindTagItem(DTA_VisibleHoriz, tags) || FindTagItem(DTA_TotalHoriz, tags);
}
#endif

#endif
