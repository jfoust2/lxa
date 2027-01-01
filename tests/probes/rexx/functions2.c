/*
 * Probe: ARexx functions and arithmetic where Regina differed: words, numbers,
 * READLN and EOF at the end of a file.  Output compared with AmigaOS 3.1.
 */
#include "rexxprobe.h"

static const struct { const char *name, *text; } cases[] = {
    { "sel eof",
      "/* */\n"
      "select; when 1 then say 1\n"
    },
    { "do eof",
      "/* */\n"
      "do; say 1\n"
    },
    { "proc end",
      "/* */\n"
      "call s; exit; s: procedure; do i=1 to 2; return; say 3\n"
    },
    { "ow outside",
      "/* */\n"
      "otherwise say 1\n"
    },
    { "end iter name",
      "/* */\n"
      "do i=1 to 2; do j=1 to 2; say i j; end i; end j\n"
    },
    { "end for do n",
      "/* */\n"
      "do 2; say 1; end x\n"
    },
    { "end junk",
      "/* */\n"
      "do 2; say 1; end 5\n"
    },
    { "end expr",
      "/* */\n"
      "do 2; say 1; end say 5\n"
    },
    { "signal in loop",
      "/* */\n"
      "do i=1 to 3; if i=2 then signal o; say i; end; o: say 'o' i\n"
    },
    { "label dup",
      "/* */\n"
      "call a; exit; a: say 1; return; a: say 2; return\n"
    },
    { "label only",
      "/* */\n"
      "a:\n"
    },
    { "label str",
      "/* */\n"
      "'a': say 1\n"
    },
    { "label num",
      "/* */\n"
      "1a: say 1\n"
    },
    { "c x=1 +",
      "/* */\n"
      "x=1 +\n"
      "say 'z'\n"
    },
    { "c x=+",
      "/* */\n"
      "x=+\n"
      "say 'z'\n"
    },
    { "c x=1,2",
      "/* */\n"
      "x=1,2\n"
      "say 'z'\n"
    },
    { "c say 1,2",
      "/* */\n"
      "say 1,2\n"
      "say 'z'\n"
    },
    { "c x=(1,2)",
      "/* */\n"
      "x=(1,2)\n"
      "say 'z'\n"
    },
    { "c x=a b,c",
      "/* */\n"
      "x=a b,c\n"
      "say 'z'\n"
    },
    { "c say ()",
      "/* */\n"
      "say ()\n"
      "say 'z'\n"
    },
    { "c say )1(",
      "/* */\n"
      "say )1(\n"
      "say 'z'\n"
    },
    { "c say (1))",
      "/* */\n"
      "say (1))\n"
      "say 'z'\n"
    },
    { "c say 1)",
      "/* */\n"
      "say 1)\n"
      "say 'z'\n"
    },
    { "c x='a''b'",
      "/* */\n"
      "x='a''b'\n"
      "say 'z'\n"
    },
    { "c say 'a'5'b'",
      "/* */\n"
      "say 'a'5'b'\n"
      "say 'z'\n"
    },
    { "c say 5'b'",
      "/* */\n"
      "say 5'b'\n"
      "say 'z'\n"
    },
    { "c say a.5.b",
      "/* */\n"
      "say a.5.b\n"
      "say 'z'\n"
    },
    { "c say 1..2",
      "/* */\n"
      "say 1..2\n"
      "say 'z'\n"
    },
    { "c say a@b #c $d !e _f",
      "/* */\n"
      "say a@b #c $d !e _f\n"
      "say 'z'\n"
    },
    { "c say a?b",
      "/* */\n"
      "say a?b\n"
      "say 'z'\n"
    },
    { "c say {",
      "/* */\n"
      "say {\n"
      "say 'z'\n"
    },
    { "c say [1]",
      "/* */\n"
      "say [1]\n"
      "say 'z'\n"
    },
    { "c say \"a\"\"b\"",
      "/* */\n"
      "say \"a\"\"b\"\n"
      "say 'z'\n"
    },
    { "c say 'a'b",
      "/* */\n"
      "say 'a'b\n"
      "say 'z'\n"
    },
    { "c say '41'x",
      "/* */\n"
      "say '41'x\n"
      "say 'z'\n"
    },
    { "c say '4'x",
      "/* */\n"
      "say '4'x\n"
      "say 'z'\n"
    },
    { "c say '41 4'x",
      "/* */\n"
      "say '41 4'x\n"
      "say 'z'\n"
    },
    { "c say '4 1'x",
      "/* */\n"
      "say '4 1'x\n"
      "say 'z'\n"
    },
    { "c say '01 1'b",
      "/* */\n"
      "say '01 1'b\n"
      "say 'z'\n"
    },
    { "c say '2'b",
      "/* */\n"
      "say '2'b\n"
      "say 'z'\n"
    },
    { "c say 'a' 'b'c",
      "/* */\n"
      "say 'a' 'b'c\n"
      "say 'z'\n"
    },
    { "c say 1;;;say 2",
      "/* */\n"
      "say 1;;;say 2\n"
      "say 'z'\n"
    },
    { "c ; ;say 2",
      "/* */\n"
      "; ;say 2\n"
      "say 'z'\n"
    },
    { "c say x:",
      "/* */\n"
      "say x:\n"
      "say 'z'\n"
    },
    { "c 5",
      "/* */\n"
      "5\n"
      "say 'z'\n"
    },
    { "c '5'",
      "/* */\n"
      "'5'\n"
      "say 'z'\n"
    },
    { "c (5)",
      "/* */\n"
      "(5)\n"
      "say 'z'\n"
    },
    { "c -5",
      "/* */\n"
      "-5\n"
      "say 'z'\n"
    },
    { "c a.b=5; say a.b",
      "/* */\n"
      "a.b=5; say a.b\n"
      "say 'z'\n"
    },
    { "c 5=5",
      "/* */\n"
      "5=5\n"
      "say 'z'\n"
    },
    { "c 5x=5",
      "/* */\n"
      "5x=5\n"
      "say 'z'\n"
    },
    { "c a b=5",
      "/* */\n"
      "a b=5\n"
      "say 'z'\n"
    },
    { "c say a = b = c",
      "/* */\n"
      "say a = b = c\n"
      "say 'z'\n"
    },
    { "c nop 5",
      "/* */\n"
      "nop 5\n"
      "say 'z'\n"
    },
    { "c nop; say 1",
      "/* */\n"
      "nop; say 1\n"
      "say 'z'\n"
    },
    { "c leave",
      "/* */\n"
      "leave\n"
      "say 'z'\n"
    },
    { "c iterate",
      "/* */\n"
      "iterate\n"
      "say 'z'\n"
    },
    { "c return 5",
      "/* */\n"
      "return 5\n"
      "say 'z'\n"
    },
    { "c exit 5",
      "/* */\n"
      "exit 5\n"
      "say 'z'\n"
    },
    { "c exit 'a'",
      "/* */\n"
      "exit 'a'\n"
      "say 'z'\n"
    },
    { "c return",
      "/* */\n"
      "return\n"
      "say 'z'\n"
    },
    { "c drop",
      "/* */\n"
      "drop\n"
      "say 'z'\n"
    },
    { "c drop 5",
      "/* */\n"
      "drop 5\n"
      "say 'z'\n"
    },
    { "c drop a b; say a",
      "/* */\n"
      "drop a b; say a\n"
      "say 'z'\n"
    },
    { "c say 1 - - 1",
      "/* */\n"
      "say 1 - - 1\n"
      "say 'z'\n"
    },
    { "c say 1 + -1",
      "/* */\n"
      "say 1 + -1\n"
      "say 'z'\n"
    },
    { "c say ~ 1",
      "/* */\n"
      "say ~ 1\n"
      "say 'z'\n"
    },
    { "c say ^1",
      "/* */\n"
      "say ^1\n"
      "say 'z'\n"
    },
    { "c say \\1",
      "/* */\n"
      "say \\1\n"
      "say 'z'\n"
    },
    { "c say 1 ~= 2",
      "/* */\n"
      "say 1 ~= 2\n"
      "say 'z'\n"
    },
    { "c say 1 \\= 2",
      "/* */\n"
      "say 1 \\= 2\n"
      "say 'z'\n"
    },
    { "c say 1 ^= 2",
      "/* */\n"
      "say 1 ^= 2\n"
      "say 'z'\n"
    },
    { "c say 1 <> 2 1 >< 2 1 ~< 2 1 ~> 2",
      "/* */\n"
      "say 1 <> 2 1 >< 2 1 ~< 2 1 ~> 2\n"
      "say 'z'\n"
    },
    { "c say 1 == 1 1 ~== 1 1 >> 2 1 << 2",
      "/* */\n"
      "say 1 == 1 1 ~== 1 1 >> 2 1 << 2\n"
      "say 'z'\n"
    },
    { "c say 1 && 0",
      "/* */\n"
      "say 1 && 0\n"
      "say 'z'\n"
    },
    { "c say 1 || 2 || 3",
      "/* */\n"
      "say 1 || 2 || 3\n"
      "say 'z'\n"
    },
    { "c say 5//2 5%2 5/2",
      "/* */\n"
      "say 5//2 5%2 5/2\n"
      "say 'z'\n"
    },
    { "c upper",
      "/* */\n"
      "upper\n"
      "say 'z'\n"
    },
    { "c upper a b; say a",
      "/* */\n"
      "upper a b; say a\n"
      "say 'z'\n"
    },
    { "c numeric",
      "/* */\n"
      "numeric\n"
      "say 'z'\n"
    },
    { "c numeric digits",
      "/* */\n"
      "numeric digits\n"
      "say 'z'\n"
    },
    { "c numeric digits; say digits()",
      "/* */\n"
      "numeric digits; say digits()\n"
      "say 'z'\n"
    },
    { "c procedure",
      "/* */\n"
      "procedure\n"
      "say 'z'\n"
    },
    { "c call",
      "/* */\n"
      "call\n"
      "say 'z'\n"
    },
    { "c call 5",
      "/* */\n"
      "call 5\n"
      "say 'z'\n"
    },
    { "c signal",
      "/* */\n"
      "signal\n"
      "say 'z'\n"
    },
    { "c signal 5",
      "/* */\n"
      "signal 5\n"
      "say 'z'\n"
    },
    { "c signal on",
      "/* */\n"
      "signal on\n"
      "say 'z'\n"
    },
    { "c interpret",
      "/* */\n"
      "interpret\n"
      "say 'z'\n"
    },
    { "c interpret ''",
      "/* */\n"
      "interpret ''\n"
      "say 'z'\n"
    },
    { "c interpret 'say 1;say 2'",
      "/* */\n"
      "interpret 'say 1;say 2'\n"
      "say 'z'\n"
    },
    { "c push",
      "/* */\n"
      "push\n"
      "say 'z'\n"
    },
    { "c parse",
      "/* */\n"
      "parse\n"
      "say 'z'\n"
    },
    { "c parse arg",
      "/* */\n"
      "parse arg\n"
      "say 'z'\n"
    },
    { "c parse var",
      "/* */\n"
      "parse var\n"
      "say 'z'\n"
    },
    { "c parse var x",
      "/* */\n"
      "parse var x\n"
      "say 'z'\n"
    },
    { "c parse value",
      "/* */\n"
      "parse value\n"
      "say 'z'\n"
    },
    { "c parse value 5",
      "/* */\n"
      "parse value 5\n"
      "say 'z'\n"
    },
    { "c parse value 5 with a",
      "/* */\n"
      "parse value 5 with a\n"
      "say 'z'\n"
    },
    { "c parse value with a",
      "/* */\n"
      "parse value with a\n"
      "say 'z'\n"
    },
    { "c arg",
      "/* */\n"
      "arg\n"
      "say 'z'\n"
    },
    { "c say -1**2 -(1)**2",
      "/* */\n"
      "say -1**2 -(1)**2\n"
      "say 'z'\n"
    },
    { "readln nl end",
      "/* */\n"
      "call open 'o','RAM:ef','w'; call writech 'o','a'||'0a'x||'b'||'0a'x; call close 'o'; call open 'f','RAM:ef','r'\n"
      "do 5; if eof('f') then leave; l=readln('f'); say '['l']' eof('f'); end; say 'end' eof('f') '['readln('f')']' eof('f')\n"
    },
    { "readln no nl",
      "/* */\n"
      "call open 'o','RAM:ef','w'; call writech 'o','a'||'0a'x||'b'; call close 'o'; call open 'f','RAM:ef','r'\n"
      "do 5; if eof('f') then leave; l=readln('f'); say '['l']' eof('f'); end; say 'end' eof('f') '['readln('f')']' eof('f')\n"
    },
    { "readln empty",
      "/* */\n"
      "call open 'o','RAM:ef','w'; call writech 'o',''; call close 'o'; call open 'f','RAM:ef','r'\n"
      "do 5; if eof('f') then leave; l=readln('f'); say '['l']' eof('f'); end; say 'end' eof('f') '['readln('f')']' eof('f')\n"
    },
    { "readln only nl",
      "/* */\n"
      "call open 'o','RAM:ef','w'; call writech 'o','0a'x; call close 'o'; call open 'f','RAM:ef','r'\n"
      "do 5; if eof('f') then leave; l=readln('f'); say '['l']' eof('f'); end; say 'end' eof('f') '['readln('f')']' eof('f')\n"
    },
    { "readln blank end",
      "/* */\n"
      "call open 'o','RAM:ef','w'; call writech 'o','a'||'0a0a'x; call close 'o'; call open 'f','RAM:ef','r'\n"
      "do 5; if eof('f') then leave; l=readln('f'); say '['l']' eof('f'); end; say 'end' eof('f') '['readln('f')']' eof('f')\n"
    },
    { "readch steps",
      "/* */\n"
      "call open 'o','RAM:ef','w'; call writech 'o','abc'; call close 'o'; call open 'f','RAM:ef','r'\n"
      "do 5; say readch('f',2) eof('f'); end\n"
    },
    { "readch ones",
      "/* */\n"
      "call open 'o','RAM:ef','w'; call writech 'o','abc'; call close 'o'; call open 'f','RAM:ef','r'\n"
      "do 5; say readch('f') eof('f'); end\n"
    },
    { "readch exact",
      "/* */\n"
      "call open 'o','RAM:ef','w'; call writech 'o','abc'; call close 'o'; call open 'f','RAM:ef','r'\n"
      "say readch('f',3) eof('f') readch('f',1) eof('f')\n"
    },
    { "lengths",
      "/* */\n"
      "trace r\n"
      "x=copies('ab',26)\n"
      "x=copies('ab',27)\n"
      "x=copies('ab',28)\n"
      "x=copies('abc',18)\n"
      "x=copies('abc',19)\n"
      "x=copies('a',51)\n"
      "x=copies('a',53)\n"
    },
    { "open default",
      "/* */\n"
      "say open('q','RAM:nofile') open('q','RAM:nofile','r') open('q','RAM:newf','w') writeln('q','abc') close('q'); say open('q','RAM:newf') readln('q') seek('q',0,'b') writech('q','X') seek('q',0,'b') readln('q') close('q')\n"
    },
    { "longline",
      "/* */\n"
      "call open 'o','RAM:ll','w'; call writeln 'o',copies('abcdefghij',300); call writeln 'o','z'; call close 'o'; call open 'o','RAM:ll'; x=readln('o'); say length(x); x=readln('o'); say length(x) eof('o')\n"
    },
};

/* run the program in a file by a message to the REXX port */
static void run(const char *file, BPTR in, BPTR out)
{
    struct MsgPort *reply = CreateMsgPort();
    struct RexxMsg *msg = CreateRexxMsg(reply, NULL, NULL);

    msg->rm_Action = RXCOMM;
    msg->rm_Args[0] = (STRPTR)CreateArgstring((STRPTR)file, str_len(file));
    msg->rm_Stdin = in;
    msg->rm_Stdout = out;
    Forbid();
    PutMsg(FindPort((STRPTR)"REXX"), (struct Message *)msg);
    Permit();
    WaitPort(reply);
    GetMsg(reply);
    probe_s("rc ");
    probe_dec(msg->rm_Result1);
    if (msg->rm_Result1) {
        probe_ch(' ');
        probe_dec(msg->rm_Result2);
    }
    probe_ch('\n');
    DeleteArgstring((UBYTE *)msg->rm_Args[0]);
    DeleteRexxMsg(msg);
    DeleteMsgPort(reply);
}

int main(void)
{
    static char buf[2048];
    BPTR nil = Open((STRPTR)"NIL:", MODE_OLDFILE), fh;
    LONG n;
    int i;

    start_rexxmast();
    RexxSysBase = (struct RxsLib *)OpenLibrary((STRPTR)"rexxsyslib.library", 0);
    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++) {
        write_file("RAM:rxcase", cases[i].text);
        P_SECTION(cases[i].name);
        fh = Open((STRPTR)"RAM:rxout", MODE_NEWFILE);
        run("RAM:rxcase", nil, fh);
        Close(fh);
        fh = Open((STRPTR)"RAM:rxout", MODE_OLDFILE);
        n = fh ? Read(fh, buf, sizeof(buf) - 1) : 0;
        if (fh)
            Close(fh);
        buf[n > 0 ? n : 0] = 0;
        probe_s(buf);
    }
    DeleteFile((STRPTR)"RAM:rxcase");
    DeleteFile((STRPTR)"RAM:rxout");
    CloseLibrary((struct Library *)RexxSysBase);
    Close(nil);
    return 0;
}
