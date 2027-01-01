/*
 * Probe (Phase 253): which data type files have - ObtainDataTypeA() of IFF
 * files, text, guides and binaries, names and priorities, and
 * NewDTObjectA() of those whose class lxa has (pictures and
 * sounds here; texts and guides have their own probes, animations follow).
 */
#include "dtprobe.h"

static void file(const char *name, const char *data, LONG len)
{
    BPTR f = Open((STRPTR)name, MODE_NEWFILE), l;
    struct DataType *dt;
    Object *o;
    BOOL make = TRUE;
    if (len < 0) for (len = 0; data[len]; len++) ;
    if (f) { Write(f, (APTR)data, len); Close(f); }
    probe_s(name); probe_s(": ");
    l = Lock((STRPTR)name, ACCESS_READ);
    SetIoErr(0);
    dt = ObtainDataTypeA(DTST_FILE, (APTR)l, NULL);
    if (dt)
    {
        struct DataTypeHeader *h = dt->dtn_Header;
        probe_s((char *)h->dth_Name); probe_ch(' '); probe_s((char *)h->dth_BaseName); probe_ch(' '); probe_s((char *)h->dth_Pattern);
        probe_ch(' '); probe_hex(h->dth_GroupID, 8); probe_ch(' '); probe_hex(h->dth_ID, 8);
        probe_s(" len "); probe_dec(h->dth_MaskLen); probe_s(" flags "); probe_hex(h->dth_Flags, 4); probe_s(" pri "); probe_dec(h->dth_Priority);
        make = h->dth_GroupID == GID_SYSTEM || h->dth_GroupID == GID_PICTURE || h->dth_GroupID == GID_SOUND;
        ReleaseDataType(dt);
    }
    else { probe_s("NULL "); probe_dec(IoErr()); }
    UnLock(l);
    if (!make) { probe_ch('\n'); DeleteFile((STRPTR)name); return; }
    SetIoErr(0);
    o = NewDTObjectA((APTR)name, NULL);
    if (o)
    {
        Class *c = OCLASS(o);
        probe_s(" ->");
        for (; c; c = c->cl_Super) { probe_ch(' '); probe_s(c->cl_ID ? (char *)c->cl_ID : "(private)"); }
        DisposeDTObject(o);
    }
    else { probe_s(" -> NULL "); probe_dec(IoErr()); }
    probe_ch('\n');
    DeleteFile((STRPTR)name);
}

int main(void)
{
    static const ULONG gr[] = { GID_SYSTEM, GID_DOCUMENT, GID_PICTURE, GID_SOUND, 0x12345678 };
    struct DataType *dt;
    Object *o;
    int i;

    if (!dt_open()) return 0;
    P_SECTION("files");
    file("RAM:text", "Hello there.\nThis is a text.\n", -1);
    file("RAM:latin", "Gr\374\337e aus K\366ln, na\357ve caf\351\n", -1);
    file("RAM:short", "Hi\n", -1);
    file("RAM:empty", "", 0);
    file("RAM:zero", "Hello\0there, a zero", 20);
    file("RAM:tabs", "a\tb\f\033[1mbold\033[0m\r\n", -1);
    file("RAM:binary", "\0\1\2\3\4\5\6\7\0\1\2\3\4\5\6\7", 16);
    file("RAM:half", "abcdefghijklmnopqrstuvwxyz\1\2\3\4abcdefgh\1", 39);
    file("RAM:guide", "@database test\n@node main\nhello\n@endnode\n", -1);
    file("RAM:GUIDE2", "@DATABASE test\n@node main\nhello\n@endnode\n", -1);
    file("RAM:svx", "FORM\0\0\0\54" "8SVXVHDR\0\0\0\24\0\0\0\4\0\0\0\0\0\0\0\0\37\100\1\0\0\1\0\0BODY\0\0\0\4\1\2\3\4", 52);
    file("RAM:ftxt", "FORM\0\0\0\20FTXTCHRS\0\0\0\4abcd", 24);
    file("RAM:smus", "FORM\0\0\0\20SMUSSHDR\0\0\0\4abcd", 24);
    file("RAM:form", "FORM\0\0\0\4ILBM", 12);
    file("RAM:form8", "FORM\0\0\0\0", 8);
    file("RAM:hunk", "\0\0\3\363\0\0\0\0\0\0\0\1\0\0\0\0\0\0\0\0", 20);
    P_SECTION("others");
    { BPTR l = Lock((STRPTR)"RAM:", ACCESS_READ); dt = ObtainDataTypeA(DTST_FILE, (APTR)l, NULL); P_STR("directory", dt ? (char *)dt->dtn_Header->dth_Name : NULL); if (dt) ReleaseDataType(dt); UnLock(l); }
    SetIoErr(0); o = NewDTObjectA((APTR)"RAM:", NULL); P_NULL("object of a directory", o); P_LONG("IoErr", IoErr());
    for (i = 0; i < 5; i++)
    {
        struct TagItem t[3];
        t[0].ti_Tag = DTA_SourceType; t[0].ti_Data = DTST_RAM; t[1].ti_Tag = DTA_GroupID; t[1].ti_Data = gr[i]; t[2].ti_Tag = TAG_DONE;
        SetIoErr(0); o = NewDTObjectA(NULL, t);
        probe_s("memory "); probe_hex(gr[i], 8); probe_s(": ");
        if (o) { Class *c = OCLASS(o); for (; c; c = c->cl_Super) { probe_s(c->cl_ID ? (char *)c->cl_ID : "(private)"); probe_ch(' '); } DisposeDTObject(o); }
        else { probe_s("NULL "); probe_dec(IoErr()); }
        probe_ch('\n');
    }
    { struct TagItem t[2]; t[0].ti_Tag = DTA_SourceType; t[0].ti_Data = DTST_RAM; t[1].ti_Tag = TAG_DONE;
      SetIoErr(0); o = NewDTObjectA(NULL, t); P_NULL("memory without a group", o); P_LONG("IoErr", IoErr()); if (o) DisposeDTObject(o);
      SetIoErr(0); o = NewDTObjectA(NULL, NULL); P_NULL("nothing", o); P_LONG("IoErr", IoErr()); if (o) DisposeDTObject(o); }
    {
        struct Library *b = OpenLibrary((STRPTR)"datatypes/picture.datatype", 0);
        P_NULL("datatypes/picture.datatype", b);
        if (b) { P_LONG("version", b->lib_Version); P_STR("name", b->lib_Node.ln_Name); CloseLibrary(b); }
        b = OpenLibrary((STRPTR)"picture.datatype", 0);
        P_NULL("picture.datatype", b); if (b) CloseLibrary(b);
        o = NewObjectA(NULL, (STRPTR)"datatypesclass", NULL); P_NULL("NewObject datatypesclass", o); if (o) DisposeObject(o);
    }
    for (i = 2000; i < 2200; i++) { STRPTR st = GetDTString(i); if (st) { probe_dec(i); probe_s(": "); probe_s((char *)st); probe_ch('\n'); } }
    dt_close();
    return 0;
}
