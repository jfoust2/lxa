/*
 * Probe: a host reads and sets variables of the program that sent it a
 * command: CheckRexxMsg(), GetRexxVar() and SetRexxVar() of amiga.lib.
 * Art Department Professional answers that way (ADPRO_RESULT).  lxa had
 * no task block behind rm_TaskBlock, so they wrote into foreign memory.
 * Output compared with AmigaOS 3.1.
 */
#include <string.h>
#include "rexxprobe.h"

LONG CheckRexxMsg(struct RexxMsg *);
LONG GetRexxVar(struct RexxMsg *, char *, char **);
LONG SetRexxVar(struct RexxMsg *, char *, char *, LONG);

static const char program[] =
    "/* variables */\n"
    "address 'RXVARS'\n"
    "a = 1; b.1 = 'one'; i = 1; b.i.x = 'two'; st. = 'def'; n = 1.50\n"
    "get 'A'; get 'B.1'; get 'B.i.x'; get 'B.1.X'; get 'B.1.x'; get 'ST.5'; get 'ST.'; get 'N'\n"
    "get 'NIX'; get 'nix'; get 'a'; get 'B.2'; get 'RC'; get 'SIGL'; get 'B.'\n"
    "get '5'; get ''; get 'A B'; get 'A+'; get '.X'\n"
    "'set NEW=value'; say '['new']'\n"
    "'set NEW='; say '['new']' length(new)\n"
    "'set low=x'; say low 'LOW'\n"
    "'set A=a longer value with blanks '; say '['a']'\n"
    "'set C.1=c1'; 'set C.a=ca'; 'set C.X Y=cxy'; say c.1 c.a; x = 'a'; say c.x; x = 'X Y'; say c.x\n"
    "'set D.=all'; say d.1 d.foo\n"
    "'set 5=x'; 'set .X=x'; 'set A-B=x'; 'set E.1.2=e'; say e.1.2\n"
    "'set RESULT=r'; say result\n"
    "'set RC=77'; say rc\n"
    "call sub\n"
    "say loc\n"
    "'get LOC'\n"
    "'quit'\n"
    "exit\n"
    "sub: procedure expose b.\n"
    " 'get A'; 'get B.1'; 'set LOC=inside'; say loc; 'set B.1=changed'; 'get B.1'\n"
    " return\n";

int main(void)
{
    struct MsgPort *port;
    struct RexxMsg *rm;
    BPTR nil = Open((STRPTR)"NIL:", MODE_OLDFILE), out;
    BOOL quit = FALSE;
    char *v, *cmd, *eq;
    LONG r;

    start_rexxmast();
    RexxSysBase = (struct RxsLib *)OpenLibrary((STRPTR)"rexxsyslib.library", 0);
    port = CreateMsgPort();
    port->mp_Node.ln_Name = "RXVARS";
    AddPort(port);
    write_file("RAM:rxvars", program);
    out = Open((STRPTR)"RAM:rxvars.out", MODE_NEWFILE);
    {
        struct RexxMsg m;
        memset(&m, 0, sizeof(m));
        P_BOOL("CheckRexxMsg, no packet", CheckRexxMsg(&m));
    }
    SystemTags((STRPTR)"SYS:Rexxc/RX RAM:rxvars", SYS_Input, nil, SYS_Output, out, SYS_Asynch, TRUE, TAG_DONE);
    while (!quit) {
        WaitPort(port);
        rm = (struct RexxMsg *)GetMsg(port);
        cmd = (char *)rm->rm_Args[0];
        probe_s(cmd);
        probe_s(CheckRexxMsg(rm) ? ":" : " (no packet):");
        if (!strncmp(cmd, "GET ", 4) || !strncmp(cmd, "get ", 4)) {
            v = (char *)1;
            r = GetRexxVar(rm, cmd + 4, &v);
            probe_ch(' ');
            probe_dec(r);
            if (!r && v && v != (char *)1) {
                struct RexxArg *ra = RARG(v);
                probe_s(" [");
                probe_s(v);
                probe_s("] length ");
                probe_dec(ra->ra_Length);
            } else
                probe_s(!v ? " NULL" : r ? "" : " ?");
        } else if (!strncmp(cmd, "set ", 4)) {
            for (eq = cmd + 4; *eq != '='; eq++)
                ;
            *eq = 0;
            probe_ch(' ');
            probe_dec(SetRexxVar(rm, cmd + 4, eq + 1, strlen(eq + 1)));
        } else
            quit = TRUE;
        probe_ch('\n');
        rm->rm_Result1 = 0;
        rm->rm_Result2 = 0;
        ReplyMsg((struct Message *)rm);
    }
    Delay(50);
    RemPort(port);
    DeleteMsgPort(port);
    P_SECTION("the program");
    {
        static char buf[1024];
        BPTR f = Open((STRPTR)"RAM:rxvars.out", MODE_OLDFILE);
        if (f) {
            Read(f, buf, sizeof(buf) - 1);
            Close(f);
        } else
            P_LONG("no output, IoErr", IoErr());
        probe_s(buf);
    }
    DeleteFile((STRPTR)"RAM:rxvars");
    CloseLibrary((struct Library *)RexxSysBase);
    return 0;
}
