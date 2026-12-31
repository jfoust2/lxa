/*
 * Probe: ARexx language details that differ from standard REXX - words in
 * PARSE templates (the blank before the last word stays, tabs are no
 * blanks), the number of arguments with omitted ones, OPEN/CLOSE of the
 * same name again, append mode, SHOW('F') and RESULT.
 * Output compared with AmigaOS 3.1.
 */
#include "rexxprobe.h"

static const char parsing[] =
    "/* parse and failure traces */\n"
    "call p 'a b c d'\n"
    "call p '  a   b    c   d  '\n"
    "call p 'a'\n"
    "call p 'a '\n"
    "call p 'a  '\n"
    "call p '  a'\n"
    "call p ' '\n"
    "call p ''\n"
    "call p 'a b'\n"
    "call p 'a b '\n"
    "call p 'a  b'\n"
    "parse value '  abc  ' with m; say '1['m']'\n"
    "parse value 'a   b' with m .; say '2['m']'\n"
    "parse value 'a   b' with . m; say '3['m']'\n"
    "parse value 'k = v w ' with m '=' n; say '4['m']['n']'\n"
    "parse value 'k = v w ' with m '=' n o; say '5['m']['n']['o']'\n"
    "parse value 'k  =  v  w  , q' with m n '=' o q ',' r; say '6['m']['n']['o']['q']['r']'\n"
    "parse value ' one  two  three' with 1 m n 8 o q; say '7['m']['n']['o']['q']'\n"
    "parse value 'one  two' with m 5 n; say '8['m']['n']'\n"
    "parse value 'a'||'09'x||'b'||'09'x||' c' with m n; say '9['m']['c2x(n)']'\n"
    "v='  1  2  3'; parse var v m v; say 'A['m']['v']'; parse var v m v; say 'B['m']['v']'; parse var v m v; say 'C['m']['v']'\n"
    "parse value 'a  b  c' with m n .; say 'D['m']['n']'\n"
    "parse upper value 'a  b  c' with m n; say 'E['m']['n']'\n"
    "call q 'one  two   three'\n"
    "call q ' one  two   three '\n"
    "say words(' a  b c ') word('a  b ',2) subword('a  b   c ',2) '['delword('a  b   c ',2,1)']'\n"
    "exit\n"
    "p: procedure\n"
    " parse arg s\n"
    " parse var s m n; say 'p['s'] ['m']['n']'\n"
    " parse var s m n o; say '  ['m']['n']['o']'\n"
    " return\n"
    "q: parse arg m n; say 'q['m']['n']'; arg m n o; say 'q['m']['n']['o']'; return\n";

static const char files[] =
    "/* files, arguments, RESULT */\n"
    "call w 'RAM:rl1','12345'\n"
    "call w 'RAM:rl2','m'\n"
    "say open('f','RAM:rl3','w') writech('f','abc') close('f')\n"
    "say open('f','RAM:rl4','w') writech('f','abc') close('f') close('f')\n"
    "say open('g','RAM:rl5','w') open('g','RAM:rl6','w') close('g')\n"
    "say exists('RAM:rl1') exists('RAM:rl2') exists('RAM:rl3') exists('RAM:rl4')\n"
    "say open('h','RAM:rl2','r') readch('h',10) close('h')\n"
    "say open('i','RAM:rlnone','r') open('i','RAM:rlnone','a') exists('RAM:rlnone')\n"
    "say open('i','RAM:rl1','a') writech('i','67') close('i')\n"
    "say open('i','RAM:rl1','r') readln('i') eof('i') close('i')\n"
    "say open('One','RAM:rl1','r') open('Two','RAM:rl2','r')\n"
    "s=' 'show('f')' '\n"
    "say (pos(' One ',s)>0) (pos(' Two ',s)>0) (pos(' f ',s)>0) (pos(' i ',s)>0) (pos(' STDIN ',s)>0) words(s)\n"
    "say show('f','One') show('f','f')\n"
    "call close 'One'\n"
    "s=' 'show('f')' '\n"
    "say (pos(' One ',s)>0) (pos(' Two ',s)>0) words(s)\n"
    "call close 'Two'\n"
    "result='-'\n"
    "address command 'FailAt 10'\n"
    "say rc result\n"
    "n=f(1,); n=f(,); n=f(); n=f(,2,,); n=f(1,2); n=f(,2)\n"
    "call f 1,2\n"
    "call f ,2\n"
    "call f\n"
    "do i=1 to 6; address command 'Delete >NIL: RAM:rl'i 'QUIET'; end\n"
    "exit\n"
    "w: procedure\n"
    " parse arg n,s\n"
    " call open('f',n,'w'); call writech('f',s); call close('f'); return\n"
    "f: say 'args' arg() arg(1,'e') arg(2,'e') arg(3,'o'); return 0\n";
static void show(const char *name)
{
    static char buf[512];
    BPTR fh = Open((STRPTR)name, MODE_OLDFILE);
    LONG n, i;

    if (!fh) {
        probe_s(name);
        probe_s(": none\n");
        return;
    }
    while ((n = Read(fh, buf, sizeof(buf))) > 0)
        for (i = 0; i < n; i++)
            if (buf[i] == '\n' || (buf[i] >= 32 && buf[i] < 127))
                probe_ch(buf[i]);
            else {
                probe_ch('<');
                probe_hex((UBYTE)buf[i], 2);
                probe_ch('>');
            }
    Close(fh);
    DeleteFile((STRPTR)name);
}

static void rx(const char *cmd, const char *file)
{
    BPTR in = Open((STRPTR)"NIL:", MODE_OLDFILE);
    BPTR out = Open((STRPTR)"T:sup.out", MODE_NEWFILE);
    LONG rc = SystemTags((STRPTR)cmd, SYS_Input, in, SYS_Output, out, TAG_DONE);

    Close(in);
    Close(out);
    probe_s(file);
    P_LONG(" rc", rc);
    show("T:sup.out");
}

static BOOL port_exists(const char *name)
{
    BOOL found;

    Forbid();
    found = FindPort((STRPTR)name) != NULL;
    Permit();
    return found;
}

int main(void)
{
    BPTR nil = Open((STRPTR)"NIL:", MODE_OLDFILE);
    int t;

    if (!port_exists("REXX"))
        SystemTags((STRPTR)"Run <NIL: >NIL: SYS:System/RexxMast", SYS_Input, nil, SYS_Output, nil, TAG_DONE);
    for (t = 0; t < 250 && !port_exists("REXX"); t++)
        Delay(1);
    write_file("T:parsing", parsing);
    write_file("T:files", files);
    rx("SYS:Rexxc/RX T:parsing", "parsing");
    rx("SYS:Rexxc/RX T:files", "files");
    DeleteFile((STRPTR)"T:parsing");
    DeleteFile((STRPTR)"T:files");
    Close(nil);
    return 0;
}
