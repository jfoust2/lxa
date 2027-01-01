/*
 * Helpers for the probes of amigaguide.datatype.
 */
static struct Screen *scr;
static struct IOStdReq *ireq;
static int pause = 4;

static void send(struct InputEvent *ie)
{
    ireq->io_Command = IND_WRITEEVENT; ireq->io_Data = (APTR)ie; ireq->io_Length = sizeof(*ie);
    DoIO((struct IORequest *)ireq);
    Delay(pause);
}
static void clear(struct InputEvent *ie) { UBYTE *b = (UBYTE *)ie; int i; for (i = 0; i < (int)sizeof *ie; i++) b[i] = 0; }

/* window coordinates */
static void to(int x, int y)
{
    struct InputEvent ie; struct IEPointerPixel pp;
    clear(&ie);
    pp.iepp_Screen = scr; pp.iepp_Position.X = w->LeftEdge + x; pp.iepp_Position.Y = w->TopEdge + y;
    ie.ie_Class = IECLASS_NEWPOINTERPOS; ie.ie_SubClass = IESUBCLASS_PIXEL; ie.ie_Code = IECODE_NOBUTTON; ie.ie_EventAddress = (APTR)&pp;
    send(&ie);
}
static void button(int down)
{
    struct InputEvent ie;
    clear(&ie);
    ie.ie_Class = IECLASS_RAWMOUSE; ie.ie_Code = down ? IECODE_LBUTTON : IECODE_LBUTTON | IECODE_UP_PREFIX;
    ie.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE | (down ? IEQUALIFIER_LEFTBUTTON : 0);
    CurrentTime(&ie.ie_TimeStamp.tv_secs, &ie.ie_TimeStamp.tv_micro);
    send(&ie);
}

static void str(const char *name, Object *o, ULONG tag)
{
    ULONG v = 0x55, r = get1(o, tag, &v);
    probe_ch(' '); probe_s(name); probe_ch('='); probe_dec(r); probe_ch(':');
    if (r && v && v != 0x55) { int n = 0; while (((UBYTE *)v)[n]) n++; quoted((UBYTE *)v, n); } else probe_s(v == 0x55 ? "-" : "NULL");
}

static void about(Object *o)
{
    probe_s(" "); str("Name", o, DTA_Name); str("ObjName", o, DTA_ObjName); str("Title", o, DTA_Title); str("NodeName", o, DTA_NodeName);
    str("Author", o, DTA_ObjAuthor); str("Version", o, DTA_ObjVersion); str("Copyright", o, DTA_ObjCopyright); str("Annotation", o, DTA_ObjAnnotation);
    probe_ch('\n');
}

/* the window's gadgets that are not the system's */
static void gadgets(void)
{
    struct Gadget *g;
    for (g = w->FirstGadget; g; g = g->NextGadget)
        if (!(g->GadgetType & GTYP_SYSTYPEMASK))
        {
            probe_s("  gadget "); probe_dec(g->GadgetID); probe_ch(' '); probe_dec(g->LeftEdge); probe_ch(','); probe_dec(g->TopEdge); probe_ch(' '); probe_dec(g->Width); probe_ch('x'); probe_dec(g->Height);
            probe_s(" flags "); probe_hex(g->Flags, 4); probe_s(" act "); probe_hex(g->Activation, 4); probe_s(" type "); probe_hex(g->GadgetType, 4);
            if ((g->GadgetType & GTYP_GTYPEMASK) == GTYP_CUSTOMGADGET)
            {
                Class *c;
                for (c = OCLASS(g); c; c = c->cl_Super) { probe_ch(' '); if (c->cl_ID) probe_s((char *)c->cl_ID); else probe_ch('-'); }
            }
            probe_ch('\n');
        }
}

static void methods(Object *o)
{
    ULONG *m = NULL; struct DTMethod *t = NULL;
    get1(o, DTA_Methods, (ULONG *)&m); probe_s("  methods:"); for (; m && *m != ~0UL; m++) { probe_ch(' '); probe_hex(*m, 4); } probe_ch('\n');
    get1(o, DTA_TriggerMethods, (ULONG *)&t); probe_s("  triggers:"); if (!t) probe_s(" NULL"); for (; t && t->dtm_Label; t++) { probe_ch(' '); probe_s((char *)t->dtm_Label); probe_ch('/'); probe_s(t->dtm_Command ? (char *)t->dtm_Command : "NULL"); probe_ch('/'); probe_hex(t->dtm_Method, 8); } probe_ch('\n');
}

/* straight from the screen's planes: ReadPixel() is too slow for this much */
static int px(int x, int y)
{
    struct BitMap *b = scr->RastPort.BitMap;
    int p, c = 0;
    x += w->LeftEdge; y += w->TopEdge;
    for (p = 0; p < b->Depth; p++)
        if (b->Planes[p][y * b->BytesPerRow + (x >> 3)] & (128 >> (x & 7))) c |= 1 << p;
    return c;
}

static void picture(const char *what, int x0, int y0, int x1, int y1)
{
    int x, y, e;
    probe_s(what); probe_ch('\n');
    for (y = y0; y < y1; y++)
    {
        probe_s("  ");
        for (e = x1; e > x0 && !px(e - 1, y); e--) ;
        for (x = x0; x < e; x++) { int p = px(x, y); probe_ch(p ? '0' + p : '.'); }
        probe_ch('\n');
    }
}

static void hash(const char *what)
{
    int x, y;
    ULONG h = 2166136261UL;
    for (y = 12; y < w->Height - 2; y++) for (x = 4; x < w->Width - 4; x++) { h ^= px(x, y); h = (h << 5) + h; }
    probe_s(what); probe_s(" hash "); probe_hex(h, 8); probe_ch('\n');
}

/* until the page is there; the messages are not shown */
static int ready(void)
{
    struct IntuiMessage *m;
    int i, done = 0;
    for (i = 0; i < 100 && !done; i++)
    {
        Delay(2);
        while ((m = (struct IntuiMessage *)GetMsg(w->UserPort)))
        {
            if (m->Class == IDCMP_IDCMPUPDATE && GetTagData(DTA_Sync, 0, (struct TagItem *)m->IAddress)) done = 1;
            if (m->Class == IDCMP_IDCMPUPDATE && GetTagData(DTA_ErrorNumber, 0, (struct TagItem *)m->IAddress)) done = 2;
            ReplyMsg((struct Message *)m);
        }
    }
    return done;
}

static ULONG trigger(Object *o, ULONG fn, APTR data)
{
    struct dtTrigger t;
    t.MethodID = DTM_TRIGGER; t.dtt_GInfo = NULL; t.dtt_Function = fn; t.dtt_Data = data;
    return DoDTMethodA(o, w, NULL, (Msg)&t);
}

static ULONG goto_(Object *o, const char *node)
{
    struct dtGoto t;
    t.MethodID = DTM_GOTO; t.dtg_GInfo = NULL; t.dtg_NodeName = (STRPTR)node; t.dtg_AttrList = NULL;
    return DoDTMethodA(o, w, NULL, (Msg)&t);
}

/* 3.1 waits forever in the next click when a new page (DTA_Sync) is not
 * answered with RefreshDTObjectA() */
static void look(Object *o, const char *what)
{
    static const ULONG tg[] = { DTA_TopVert, DTA_VisibleVert, DTA_TotalVert, DTA_TopHoriz, DTA_VisibleHoriz, DTA_TotalHoriz };
    int i;
    messages(what, 30); RefreshDTObjectA(o, w, NULL, NULL); Delay(5);
    probe_s("  scroll");
    for (i = 0; i < 6; i++) { ULONG v = 0; get1(o, tg[i], &v); probe_ch(' '); probe_dec(v); }
    hash("");
}

static void click(Object *o, int x, int y, const char *what)
{
    to(x, y); button(1); button(0); look(o, what);
}

static Object *guide_open(struct TagItem *t, const char *file, int width, int height)
{
    static UWORD pens[] = { ~0 };
    static struct TagItem st[] = { { SA_Width, 640 }, { SA_Height, 200 }, { SA_Depth, 2 }, { SA_DisplayID, 0x8000 }, { SA_Pens, (ULONG)pens }, { TAG_DONE } };
    static struct TagItem wt[] = { { WA_CustomScreen, 0 }, { WA_Top, 12 }, { WA_Width, 560 }, { WA_Height, 130 }, { WA_IDCMP, IDCMP_IDCMPUPDATE | IDCMP_REFRESHWINDOW | IDCMP_GADGETUP | IDCMP_GADGETDOWN | IDCMP_MOUSEBUTTONS }, { WA_Flags, WFLG_ACTIVATE }, { TAG_DONE } };
    struct MsgPort *port = CreateMsgPort();
    if (!dt_open()) return NULL;
    ireq = (struct IOStdReq *)CreateIORequest(port, sizeof(*ireq));
    if (OpenDevice((STRPTR)"input.device", 0, (struct IORequest *)ireq, 0)) return NULL;
    wt[2].ti_Data = width; wt[3].ti_Data = height;
    if (!(scr = OpenScreenTagList(NULL, st))) return NULL;
    wt[0].ti_Data = (ULONG)scr;
    if (!(w = OpenWindowTagList(NULL, wt))) return NULL;
    AssignLock((STRPTR)"HELP", Lock((STRPTR)"RAM:", ACCESS_READ));    /* 3.1 looks there, and asks for the volume */
    if (!file) return NULL;
    wr("RAM:t.guide", file, -1);
    return NewDTObjectA((APTR)"RAM:t.guide", t);
}

static int guide_close(Object *o)
{
    struct MsgPort *port = ireq->io_Message.mn_ReplyPort;
    if (o) { RemoveDTObject(w, o); DisposeDTObject(o); }
    CloseDevice((struct IORequest *)ireq); DeleteIORequest((struct IORequest *)ireq); DeleteMsgPort(port);
    CloseWindow(w); CloseScreen(scr); dt_close();
    return 0;
}
