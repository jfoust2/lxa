/*
 * Probe: the layout of ARexx TRACE output.  Output compared with AmigaOS 3.1.
 */
#include "rexxprobe.h"

static const struct { const char *name, *text; } cases[] = {
    { "trace a",
      "/* */\n"
      "trace a\n"
      "x = 1\n"
      "say x; say 'b'\n"
      "if x then do\n"
      " say 5; end\n"
      "select; when x=2 then nop; otherwise say 'o'; end\n"
    },
    { "trace fn",
      "/* */\n"
      "say trace(); say trace('o'); say trace(); trace ?; say trace()\n"
    },
    { "trace l",
      "/* */\n"
      "trace l\n"
      "say 1\n"
      "call x\n"
      "exit\n"
      "x: say 2\n"
      "return\n"
    },
    { "trace q",
      "/* */\n"
      "trace ?r\n"
      "say 1\n"
    },
    { "trace long",
      "/* */\n"
      "trace a\n"
      "x = 'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa'\n"
      "x='aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa'\n"
      "x='aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa'\n"
      "x='aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa'\n"
      "if x=1 then if x=2 then say 1; else say 'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa'\n"
    },
    { "trace val long",
      "/* */\n"
      "trace r\n"
      "x=copies('ab',50)\n"
      "x=copies('ab',20)\n"
    },
    { "trace eof w",
      "/* */\n"
      "call open 'o','RAM:zz','w'; say eof('o') writeln('o','x') eof('o') close('o') open('z','RAM:zz','a') writeln('z','y') close('z') open('z','RAM:zz') readln('z') readln('z') eof('z')\n"
    },
    { "trace comma",
      "/* */\n"
      "trace r\n"
      "x=1+,\n"
      "2\n"
      "y=3 /* a\n"
      "b */\n"
      "z=4\n"
    },
    { "trace b",
      "/* */\n"
      "trace b\n"
      "say trace()\n"
      "say 5\n"
    },
    { "trace blanks",
      "/* */\n"
      "trace r\n"
      "b = 2\n"
      "a = ( b )\n"
      "a = max( 1 , b )\n"
      "a = b ( 1 )\n"
      "a = ( b )b\n"
      "a = ( ( b ) + 1 )\n"
      "parse value '1 2' with x ( b ) y\n"
      "call max ( 1 ) , 2\n"
      "if ( b = 2 ) then a = ( 1 )\n"
    },
    { "trace value",
      "/* */\n"
      "v = 'a b'\n"
      "trace r\n"
      "parse value v with x y\n"
      "parse value 1+1 with x\n"
      "parse numeric x y\n"
      "parse upper value v with x\n"
      "trace i\n"
      "parse value v with x\n"
      "parse value 'q' with x\n"
      "parse value max(1,2) with x\n"
      "parse value 'q' v with x\n"
    },
    { "trace open",
      "/* */\n"
      "trace r\n"
      "a = open('zz', 'ram:nofile', 'r')\n"
      "c = 3\n"
      "say trace()"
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
