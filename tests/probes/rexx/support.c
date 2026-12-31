/*
 * Probe: rexxsupport.library, the ARexx support library of Workbench 3.1 -
 * every function with good, missing and wrong arguments, message ports
 * between ARexx programs (what happens to packets when a port is closed
 * or its program ends, HI while a program waits), the query entry's
 * registers and the packet fields REPLY() sets.
 * FORWARD() to an existing port crashes 3.1 (error 80000008) and is left
 * out.  Output compared with AmigaOS 3.1.
 */
#include "rexxprobe.h"

static const char sup1[] =
    "/* rexxsupport */\n"
    "call addlib('rexxsupport.library',0,-30,0)\n"
    "call t \"allocmem()\"\n"
    "call t \"length(allocmem(100))\"\n"
    "call t \"length(allocmem(100,'00010001'x))\"\n"
    "call t \"c2x(import(allocmem(16,'00010001'x),16))\"\n"
    "call t \"allocmem(0)\"\n"
    "call t \"allocmem(-5)\"\n"
    "call t \"allocmem('abc')\"\n"
    "call t \"allocmem(100,'1'x,3)\"\n"
    "call t \"length(allocmem(100,1))\"\n"
    "call t \"allocmem(100000000)\"\n"
    "call t \"freemem(allocmem(64),64)\"\n"
    "call t \"freemem(allocmem(64))\"\n"
    "call t \"freemem()\"\n"
    "call t \"freemem('abc',4)\"\n"
    "call t \"freemem(null(),4)\"\n"
    "call t \"null()\"\n"
    "call t \"c2x(null())\"\n"
    "call t \"null(1)\"\n"
    "call t \"c2x(next('00000004'x))==c2x('00000004'x)\"\n"
    "call t \"c2x(next('00000004'x))==c2x(import('00000004'x,4))\"\n"
    "call t \"c2x(next('00000000'x,4))==c2x(import('00000004'x,4))\"\n"
    "call t \"next()\"\n"
    "call t \"next('abc')\"\n"
    "call t \"c2x(offset('00000004'x,16))\"\n"
    "call t \"c2x(offset('00000014'x,-16))\"\n"
    "call t \"c2x(offset('00000004'x))\"\n"
    "call t \"offset()\"\n"
    "call t \"offset('abc',4)\"\n"
    "call t \"c2x(offset(null(),4))\"\n"
    "call t \"c2x(baddr('00000004'x))\"\n"
    "call t \"baddr()\"\n"
    "call t \"baddr('ab')\"\n"
    "call t \"c2x(baddr('40000001'x))\"\n"
    "call t \"delay(1)\"\n"
    "call t \"delay()\"\n"
    "call t \"delay(-1)\"\n"
    "call t \"delay(1,2)\"\n"
    "call t \"forbid()\"\n"
    "call t \"forbid()\"\n"
    "call t \"permit()\"\n"
    "call t \"permit()\"\n"
    "call t \"permit(1)\"\n"
    "call t \"makedir('RAM:rsd')\"\n"
    "call t \"makedir('RAM:rsd')\"\n"
    "call t \"makedir()\"\n"
    "call w 'RAM:rsd/one','12345'\n"
    "call w 'RAM:rsd/two','x'\n"
    "call t \"makedir('RAM:rsd/sub')\"\n"
    "call t \"showdir('RAM:rsd')\"\n"
    "call t \"showdir('RAM:rsd','a')\"\n"
    "call t \"showdir('RAM:rsd','ALL',';')\"\n"
    "call t \"showdir('RAM:rsd','f')\"\n"
    "call t \"showdir('RAM:rsd','File','+')\"\n"
    "call t \"showdir('RAM:rsd','d','ab')\"\n"
    "call t \"showdir('RAM:rsd',,'/')\"\n"
    "call t \"showdir('RAM:rsd','','')\"\n"
    "call t \"showdir()\"\n"
    "call t \"showdir('RAM:nothere')\"\n"
    "call t \"showdir('RAM:rsd/one')\"\n"
    "call t \"showdir('RAM:rsd/sub')\"\n"
    "call t \"words(statef('RAM:rsd/one'))\"\n"
    "call t \"subword(statef('RAM:rsd/one'),1,4)\"\n"
    "call t \"subword(statef('RAM:rsd'),1,4)\"\n"
    "address command 'FileNote RAM:rsd/one \"a note here\"'\n"
    "address command 'Protect RAM:rsd/one +s'\n"
    "call t \"subword(statef('RAM:rsd/one'),1,4)\"\n"
    "call t \"subword(statef('RAM:rsd/one'),8)\"\n"
    "address command 'Protect RAM:rsd/one rd'\n"
    "call t \"subword(statef('RAM:rsd/one'),1,4)\"\n"
    "address command 'Protect RAM:rsd/one rwed'\n"
    "address command 'SetDate RAM:rsd/one 05-Mar-91 14:07:09'\n"
    "call t \"statef('RAM:rsd/one')\"\n"
    "call t \"statef('RAM:nothere')=''\"\n"
    "call t \"statef()\"\n"
    "call t \"rename('RAM:rsd/one','RAM:rsd/uno')\"\n"
    "call t \"rename('RAM:rsd/one','RAM:rsd/uno')\"\n"
    "call t \"rename('RAM:rsd/uno')\"\n"
    "call t \"rename('RAM:rsd/uno','RAM:rsd/two')\"\n"
    "call t \"delete('RAM:rsd')\"\n"
    "call t \"delete('RAM:rsd/uno')\"\n"
    "call t \"delete('RAM:rsd/uno')\"\n"
    "call t \"delete('RAM:rsd/two')\"\n"
    "call t \"delete('RAM:rsd/sub')\"\n"
    "call t \"delete('RAM:rsd')\"\n"
    "call t \"delete()\"\n"
    "call t \"delete('a','b')\"\n"
    "call t \"showlist('l','exec.library')\"\n"
    "call t \"showlist('L','nosuch.library')\"\n"
    "call t \"showlist('Libraries','dos.library')\"\n"
    "call t \"showlist('p','REXX')\"\n"
    "call t \"showlist('d','timer.device')\"\n"
    "call t \"showlist('i')=''\"\n"
    "call t \"showlist('t','Exec')\"\n"
    "call t \"showlist('w','input.device')\"\n"
    "call t \"showlist('h','RAM')\"\n"
    "call t \"showlist('v','Ram Disk')\"\n"
    "call t \"showlist('v','ram disk')\"\n"
    "call t \"showlist('a','S')\"\n"
    "call t \"showlist('a','LIBS')\"\n"
    "call t \"showlist('a','NOSUCH')\"\n"
    "call t \"showlist('q')\"\n"
    "call t \"showlist()\"\n"
    "call t \"showlist('')\"\n"
    "call t \"showlist('l','exec.library',,'a')=c2x(import('00000004'x,4))\"\n"
    "call t \"showlist('l','exec.library',,'a')==import('00000004'x,4)\"\n"
    "call t \"c2x(showlist('l','nosuch',,'a'))\"\n"
    "call t \"length(showlist('a','S',,'a'))\"\n"
    "call t \"showlist('l','EXEC.LIBRARY')\"\n"
    "call t \"typepkt()\"\n"
    "call t \"typepkt('abc')\"\n"
    "call t \"getarg()\"\n"
    "call t \"getpkt()\"\n"
    "call t \"reply()\"\n"
    "call t \"waitpkt()\"\n"
    "call t \"openport()\"\n"
    "call t \"closeport()\"\n"
    "call t \"forward()\"\n"
    "exit\n"
    "w: procedure\n"
    " parse arg n,s\n"
    " call open('f',n,'w'); call writech('f',s); call close('f'); return\n"
    "t: procedure expose p q\n"
    " parse arg e\n"
    " signal on syntax\n"
    " interpret 'r='e\n"
    " say e '->' r\n"
    " return\n"
    "syntax:\n"
    " say e '-> error' rc\n"
    " return\n";

static const char sup2[] =
    "/* rexxsupport */\n"
    "call addlib('rexxsupport.library',0,-30,0)\n"
    "call t \"allocmem(,'00000001'x)\"\n"
    "call t \"freemem(,4)\"\n"
    "call t \"freemem(null(),)\"\n"
    "call t \"offset(,4)\"\n"
    "call t \"makedir(,)\"\n"
    "call t \"rename(,'x')\"\n"
    "call t \"showdir(,'a')\"\n"
    "call t \"showlist(,'x')\"\n"
    "call t \"length(allocmem(8,))\"\n"
    "call t \"showlist('l','exec.library',,'')\"\n"
    "call t \"delay('')\"\n"
    "call t \"delay(1.5)\"\n"
    "call t \"delay(' 2 ')\"\n"
    "call t \"delay('1e1')\"\n"
    "call t \"delay('2.0')\"\n"
    "call t \"delay('- 1')\"\n"
    "call t \"delay('+1')\"\n"
    "call t \"delay('10e-1')\"\n"
    "call t \"delay('0x1')\"\n"
    "call t \"c2x(offset(null(),'2147483647'))\"\n"
    "call t \"c2x(offset(null(),1000000000000))\"\n"
    "call t \"c2x(offset('00000001'x,'1e3'))\"\n"
    "do i=1 to 6\n"
    " n=word('0 1 1023 1024 1025 20000',i); call w 'RAM:rsb'i,copies('a',n)\n"
    " say 'blocks' subword(statef('RAM:rsb'i),1,3)\n"
    "end\n"
    "say subword(showdir('RAM:','f'),1,6)\n"
    "do i=1 to 6; call delete('RAM:rsb'i); end\n"
    "call t \"openport('zz')\"\n"
    "call t \"showlist('p','zz')\"\n"
    "call t \"showlist('p','ZZ')\"\n"
    "call t \"length(showlist('p','zz',,'a'))\"\n"
    "call t \"showlist('p','zz',',')\"\n"
    "call t \"waitpkt('ZZ','x')\"\n"
    "call t \"getpkt('zz','x')\"\n"
    "call t \"closeport('zz','x')\"\n"
    "call t \"closeport('zz')\"\n"
    "call t \"freemem(allocmem(8,'00000002'x),8)\"\n"
    "call t \"allocmem(8,'0002'x)\"\n"
    "call t \"allocmem(8,'')\"\n"
    "call t \"allocmem(8,'7fffffff'x)\"\n"
    "call t \"freemem(allocmem(8),0)\"\n"
    "call t \"makedir('RAM:q','x')\"\n"
    "call t \"rename('RAM:q','RAM:r','x')\"\n"
    "call t \"statef('RAM:','x')\"\n"
    "call t \"showdir('RAM:','a',' ','x')\"\n"
    "call t \"showlist('l','exec.library',,'a','b')\"\n"
    "call t \"showlist('b')\"\n"
    "call t \"showlist('l','')\"\n"
    "call t \"showlist('h','ram')\"\n"
    "call t \"showlist('h','RAM:')\"\n"
    "call t \"showlist('v','RAM DISK')\"\n"
    "address command 'Assign MixedCase: RAM:'\n"
    "call t \"showlist('a','MixedCase')\"\n"
    "call t \"showlist('a','MIXEDCASE')\"\n"
    "address command 'Assign MixedCase:'\n"
    "call t \"pos(' exec.library',' 'showlist('l'))>0\"\n"
    "call t \"pos('+exec.library+','+'showlist('l',,'+x')'+')>0\"\n"
    "call t \"showlist('l',,'+')==showlist('l',,'+','a')\"\n"
    "call t \"c2x(import(offset(showlist('h','RAM',,'a'),4),4))\"\n"
    "call t \"c2x(import(offset(showlist('v','RAM DISK',,'a'),4),4))\"\n"
    "call t \"import(import(offset(showlist('l','exec.library',,'a'),10),4))\"\n"
    "call t \"nosuchfn(1)\"\n"
    "exit\n"
    "w: procedure\n"
    " parse arg n,s\n"
    " call open('f',n,'w'); call writech('f',s); call close('f'); return\n"
    "t: procedure expose p q\n"
    " parse arg e\n"
    " signal on syntax\n"
    " interpret 'r='e\n"
    " say e '->' r\n"
    " return\n"
    "syntax:\n"
    " say e '-> error' rc\n"
    " return\n";

static const char sup3[] =
    "/* rexxsupport */\n"
    "call addlib('rexxsupport.library',0,-30,0)\n"
    "call t \"openport('MYP')\"\n"
    "call t \"openport('MYP')\"\n"
    "call t \"openport('')\"\n"
    "call t \"openport('A','B')\"\n"
    "call t \"showlist('p','MYP')\"\n"
    "call t \"length(getpkt('MYP'))\"\n"
    "call t \"c2x(getpkt('MYP'))\"\n"
    "call t \"c2x(getpkt('NOSUCH'))\"\n"
    "call t \"waitpkt('NOSUCH')\"\n"
    "call t \"c2x(getpkt('REXX'))\"\n"
    "call t \"closeport('NOSUCH')\"\n"
    "call t \"getarg(null())\"\n"
    "call t \"reply(null())\"\n"
    "call t \"reply(null(),0)\"\n"
    "call t \"getarg('abc')\"\n"
    "call t \"reply('abc',0)\"\n"
    "call t \"openport('MYQ')\"\n"
    "address command 'Run <NIL: >NIL: SYS:Rexxc/RX T:supb'\n"
    "k=0\n"
    "do until k>=11\n"
    " call waitpkt('MYP')\n"
    " do forever\n"
    "  p=getpkt('MYP')\n"
    "  if p==null() then leave\n"
    "  k=k+1\n"
    "  say 'packet' k\n"
    "  call t \"getarg(p)\"\n"
    "  call t \"getarg(p,0)\"\n"
    "  call t \"getarg(p,1)\"\n"
    "  call t \"getarg(p,2)\"\n"
    "  call t \"getarg(p,16)\"\n"
    "  call t \"getarg(p,'x')\"\n"
    "  call t \"typepkt(p)\"\n"
    "  call t \"typepkt(p,'a')\"\n"
    "  call t \"typepkt(p,'c')\"\n"
    "  call t \"typepkt(p,'f')\"\n"
    "  call t \"typepkt(p,'Command')\"\n"
    "  call t \"typepkt(p,'x')\"\n"
    "  select\n"
    "   when k=1 then call t \"reply(p)\"\n"
    "   when k=2 then call t \"reply(p,5)\"\n"
    "   when k=3 then call t \"reply(p,0,'the result')\"\n"
    "   when k=4 then call t \"reply(p,7,'second')\"\n"
    "   when k=5 then do; call t \"reply(p,'x')\"; call t \"getarg(p,-1)\"; call t \"getarg(p,15)\"; call t \"getarg(p,1000)\"; call t \"typepkt(p,'a','b')\"; call t \"getarg(p,1,2)\"; call t \"reply(p,-1)\"; call t \"reply(p,1,)\"; end\n"
    "   when k=6 then do; call t \"reply(p,0,'a','b')\"; call t \"reply(p,0,'')\"; end\n"
    "   when k=9 then call t \"reply(p,0,'fnresult')\"\n"
    "   when k=10 then call t \"reply(p,12)\"\n"
    "   otherwise call t \"reply(p,0)\"\n"
    "  end\n"
    " end\n"
    "end\n"
    "call t \"closeport('MYP')\"\n"
    "call t \"showlist('p','MYP')\"\n"
    "call t \"closeport('MYP')\"\n"
    "call t \"forward()\"\n"
    "exit\n"
    "w: procedure\n"
    " parse arg n,s\n"
    " call open('f',n,'w'); call writech('f',s); call close('f'); return\n"
    "t: procedure expose p q\n"
    " parse arg e\n"
    " signal on syntax\n"
    " interpret 'r='e\n"
    " say e '->' r\n"
    " return\n"
    "syntax:\n"
    " say e '-> error' rc\n"
    " return\n";

static const char supb[] =
    "/* sender */\n"
    "call addlib('rexxsupport.library',0,-30,0)\n"
    "call open('o','T:supb.out','w')\n"
    "options results\n"
    "address 'MYP'\n"
    "do i=1 to 8\n"
    " result='-'; if i=8 then options\n"
    " 'command' i 'Hello'\n"
    " call writeln 'o','b' i 'rc' rc 'result' value('result')\n"
    "end\n"
    "call addlib('MYP',-5)\n"
    "signal on syntax\n"
    "x=myfunc('one','two')\n"
    "call writeln 'o','b fn' x\n"
    "x=myfunc2()\n"
    "call writeln 'o','b fn2' x\n"
    "exit\n"
    "syntax:\n"
    "call writeln 'o','b error' rc 'line' sigl\n"
    "call remlib('MYP')\n"
    "address 'MYP' 'last'\n"
    "call writeln 'o','b last' rc\n"
    "exit\n";

static const char sups[] =
    "/* sender */\n"
    "parse arg pn n .\n"
    "options results\n"
    "address value pn\n"
    "'hello' n\n"
    "call open('o','T:sup'n'.out','w')\n"
    "call writeln 'o','sender' n 'rc' rc 'result' value('result')\n";

static const char sup4[] =
    "/* rexxsupport */\n"
    "call addlib('rexxsupport.library',0,-30,0)\n"
    "pn='SUPA'; call openport(pn)\n"
    "address command 'Run <NIL: >NIL: SYS:Rexxc/RX T:sups SUPA 1'\n"
    "p=null(); do while p==null(); call waitpkt(pn); p=getpkt(pn); end\n"
    "say 'got' getarg(p)\n"
    "address command 'Run <NIL: >NIL: SYS:Rexxc/RX T:sups SUPA 2'\n"
    "call delay(50)\n"
    "say 'close' closeport(pn)\n"
    "call delay(50)\n"
    "pn='SUPB'; call openport(pn)\n"
    "address command 'Run <NIL: >NIL: SYS:Rexxc/RX T:sups SUPB 3'\n"
    "p=null(); do while p==null(); call waitpkt(pn); p=getpkt(pn); end\n"
    "say 'got' getarg(p)\n"
    "say 'to nowhere' forward(p,'NOSUCH') getarg(p)\n"
    "say reply(p,4)\n"
    "pn='SUPC'; call openport(pn)\n"
    "address command 'Run <NIL: >NIL: SYS:Rexxc/RX T:sups SUPC 4'\n"
    "p=null(); do while p==null(); call waitpkt(pn); p=getpkt(pn); end\n"
    "address command 'Run <NIL: >NIL: SYS:Rexxc/RX T:sups SUPC 5'\n"
    "call delay(50)\n"
    "say 'leaves SUPC open'\n"
    "exit\n";

static const char sup5[] =
    "/* rexxsupport */\n"
    "call addlib('rexxsupport.library',0,-30,0)\n"
    "say 'left' showlist('p','SUPB') showlist('p','SUPC')\n"
    "exit\n";

static const char sup6[] =
    "/* rexxsupport */\n"
    "call addlib('rexxsupport.library',0,-30,0)\n"
    "call openport('SUPW')\n"
    "do forever; call waitpkt('SUPW'); end\n"
    "say 'woken'\n"
    "exit\n";

static const char supr[] =
    "/* rexxsupport */\n"
    "call addlib('rexxsupport.library',0,-30,0)\n"
    "pn='SUPR'; call openport(pn)\n"
    "do forever\n"
    "p=null(); do while p==null(); call waitpkt(pn); p=getpkt(pn); end\n"
    "parse value getarg(p) with rc res\n"
    "if rc='NONE' then call reply p\n"
    "else if res='' then call reply p,rc\n"
    "else call reply p,rc,res\n"
    "if rc='NONE' then exit\n"
    "end\n";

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

/* D0 and A0 of the query entry */
static LONG query(struct Library *base, struct RexxMsg *rm, UBYTE **result)
{
    register LONG d0 __asm("d0");
    register struct RexxMsg *a0 __asm("a0") = rm;
    register struct Library *a6 __asm("a6") = base;

    __asm volatile ("jsr -30(%%a6)" : "=r" (d0), "+r" (a0) : "r" (a6) : "d1", "a1", "cc", "memory");
    *result = (UBYTE *)a0;
    return d0;
}

static void ask(struct Library *base, struct MsgPort *port, const char *fn, const char *arg)
{
    struct RexxMsg *rm = CreateRexxMsg(port, NULL, NULL);
    UBYTE *result;
    LONG err;

    rm->rm_Args[0] = (STRPTR)CreateArgstring((STRPTR)fn, str_len(fn));
    if (arg)
        rm->rm_Args[1] = (STRPTR)CreateArgstring((STRPTR)arg, str_len(arg));
    rm->rm_Action = RXFUNC | RXFF_RESULT | (arg ? 1 : 0);
    err = query(base, rm, &result);
    probe_s(fn);
    P_LONG(" D0", err);
    if (err == 0)
        P_ARGSTR("  A0", result);
    if (err == 0 && result)
        DeleteArgstring(result);
    ClearRexxMsg(rm, 2);
    DeleteRexxMsg(rm);
}

/* a command to the port SUPR, answered by the script */
static void command(struct MsgPort *reply, const char *text, LONG flags)
{
    struct RexxMsg *rm = CreateRexxMsg(reply, NULL, (STRPTR)"SUPR");
    struct MsgPort *port;

    rm->rm_Args[0] = (STRPTR)CreateArgstring((STRPTR)text, str_len(text));
    rm->rm_Action = RXCOMM | flags;
    rm->rm_Result1 = 77;
    rm->rm_Result2 = 0;
    Forbid();
    port = FindPort((STRPTR)"SUPR");
    if (port)
        PutMsg(port, (struct Message *)rm);
    Permit();
    probe_s(text);
    if (!port) {
        probe_s(": no port\n");
        return;
    }
    WaitPort(reply);
    GetMsg(reply);
    P_LONG(" Result1", rm->rm_Result1);
    if (rm->rm_Result1 == 0 && rm->rm_Result2) {
        P_ARGSTR("  Result2", (UBYTE *)rm->rm_Result2);
        DeleteArgstring((UBYTE *)rm->rm_Result2);
    } else
        P_LONG("  Result2", rm->rm_Result2);
    ClearRexxMsg(rm, 1);
    DeleteRexxMsg(rm);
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

static void in_background(const char *cmd)
{
    BPTR in = Open((STRPTR)"NIL:", MODE_OLDFILE);
    BPTR out = Open((STRPTR)"NIL:", MODE_NEWFILE);

    SystemTags((STRPTR)cmd, SYS_Input, in, SYS_Output, out, SYS_Asynch, TRUE, TAG_DONE);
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
    struct Library *base;
    struct MsgPort *reply = CreateMsgPort();
    BPTR nil = Open((STRPTR)"NIL:", MODE_OLDFILE);
    int t;

    RexxSysBase = (struct RxsLib *)OpenLibrary((STRPTR)"rexxsyslib.library", 0);
    base = OpenLibrary((STRPTR)"rexxsupport.library", 0);
    if (!RexxSysBase || !base) {
        probe_s("no library\n");
        return 20;
    }
    P_LONG("version", base->lib_Version);
    P_LONG("revision", base->lib_Revision);
    P_LONG("lib_NegSize", base->lib_NegSize);
    P_LONG("lib_PosSize", base->lib_PosSize);
    P_LONG("lib_Flags", base->lib_Flags);
    P_LONG("lib_OpenCnt", base->lib_OpenCnt);
    ask(base, reply, "FORBID", NULL);
    ask(base, reply, "PERMIT", NULL);
    ask(base, reply, "null", NULL);
    ask(base, reply, "NOSUCH", NULL);
    ask(base, reply, "DELAY", NULL);
    ask(base, reply, "DELAY", "x");
    CloseLibrary(base);

    if (!port_exists("REXX"))
        SystemTags((STRPTR)"Run <NIL: >NIL: SYS:System/RexxMast", SYS_Input, nil, SYS_Output, nil, TAG_DONE);
    for (t = 0; t < 250 && !port_exists("REXX"); t++)
        Delay(1);
    write_file("T:sup1", sup1);
    write_file("T:sup2", sup2);
    write_file("T:sup3", sup3);
    write_file("T:supb", supb);
    write_file("T:sups", sups);
    write_file("T:sup4", sup4);
    write_file("T:sup5", sup5);
    write_file("T:sup6", sup6);
    write_file("T:supr", supr);

    rx("SYS:Rexxc/RX T:sup1", "sup1");
    rx("SYS:Rexxc/RX T:sup2", "sup2");
    rx("SYS:Rexxc/RX T:sup3", "sup3");
    Delay(50);
    show("T:supb.out");
    rx("SYS:Rexxc/RX T:sup4", "sup4");
    Delay(50);
    rx("SYS:Rexxc/RX T:sup5", "sup5");
    show("T:sup1.out");
    show("T:sup2.out");
    show("T:sup3.out");
    show("T:sup4.out");
    show("T:sup5.out");

    in_background("SYS:Rexxc/RX T:supr");
    for (t = 0; t < 250 && !port_exists("SUPR"); t++)
        Delay(1);
    command(reply, "0", 0);
    command(reply, "0", RXFF_RESULT);
    command(reply, "0 text", 0);
    command(reply, "0 text", RXFF_RESULT);
    command(reply, "5 text", RXFF_RESULT);
    command(reply, "5 123", RXFF_RESULT);
    command(reply, "123456", 0);
    command(reply, "NONE", RXFF_RESULT);

    in_background("SYS:Rexxc/RX T:sup6");
    for (t = 0; t < 250 && !port_exists("SUPW"); t++)
        Delay(1);
    Delay(10);
    P_LONG("waiting", port_exists("SUPW"));
    rx("SYS:Rexxc/HI", "HI");
    Delay(50);
    P_LONG("after HI", port_exists("SUPW"));

    DeleteFile((STRPTR)"T:sup1");
    DeleteFile((STRPTR)"T:sup2");
    DeleteFile((STRPTR)"T:sup3");
    DeleteFile((STRPTR)"T:supb");
    DeleteFile((STRPTR)"T:sups");
    DeleteFile((STRPTR)"T:sup4");
    DeleteFile((STRPTR)"T:sup5");
    DeleteFile((STRPTR)"T:sup6");
    DeleteFile((STRPTR)"T:supr");
    Close(nil);
    DeleteMsgPort(reply);
    CloseLibrary((struct Library *)RexxSysBase);
    return 0;
}
