/*
 * Probe: ARexx functions and arithmetic where Regina differed: words, numbers,
 * READLN and EOF at the end of a file.  Output compared with AmigaOS 3.1.
 */
#include "rexxprobe.h"

static const struct { const char *name, *text; } cases[] = {
    { "short comment",
      "/**/say 1\n"
    },
    { "cr first",
      "\n"
      "/* */say 1\n"
    },
    { "semi first",
      ";/* */say 1\n"
    },
    { "pads",
      "/* */\n"
      "say '['center('a',5,'xy')']['left('a',5,'xy')']['right('a',5,'xy')']['insert('b','a',4,3,'xy')']['overlay('b','a',4,3,'xy')']['compare('a','ab','xy')']['strip('xax','b','xy')']['space('a b',2,'xy')']['translate('abc','1','abc','xy')']['substr('a',1,4,'xy')']'\n"
    },
    { "pads empty",
      "/* */\n"
      "say '['center('a',5,'')']['left('a',5,'')']['right('a',5,'')']['space('a b',2,'')']['substr('a',1,4,'')']'\n"
    },
    { "f word('a b',0)",
      "/* */\n"
      "say word('a b',0)\n"
    },
    { "f word('a b',-1)",
      "/* */\n"
      "say word('a b',-1)\n"
    },
    { "f wordlength('a b',0)",
      "/* */\n"
      "say wordlength('a b',0)\n"
    },
    { "f wordindex('a b',0)",
      "/* */\n"
      "say wordindex('a b',0)\n"
    },
    { "f subword('a b',0)",
      "/* */\n"
      "say subword('a b',0)\n"
    },
    { "f delword('a b',0)",
      "/* */\n"
      "say delword('a b',0)\n"
    },
    { "f substr('abc',4)",
      "/* */\n"
      "say substr('abc',4)\n"
    },
    { "f substr('abc',0)",
      "/* */\n"
      "say substr('abc',0)\n"
    },
    { "f substr('abc',1,-1)",
      "/* */\n"
      "say substr('abc',1,-1)\n"
    },
    { "f left('abc',-1)",
      "/* */\n"
      "say left('abc',-1)\n"
    },
    { "f right('abc',-1)",
      "/* */\n"
      "say right('abc',-1)\n"
    },
    { "f copies('a',0)",
      "/* */\n"
      "say copies('a',0)\n"
    },
    { "f delstr('abc',0)",
      "/* */\n"
      "say delstr('abc',0)\n"
    },
    { "f delstr('abc',5)",
      "/* */\n"
      "say delstr('abc',5)\n"
    },
    { "f insert('a','b',-1)",
      "/* */\n"
      "say insert('a','b',-1)\n"
    },
    { "f overlay('a','b',0)",
      "/* */\n"
      "say overlay('a','b',0)\n"
    },
    { "f pos('b','abc',0)",
      "/* */\n"
      "say pos('b','abc',0)\n"
    },
    { "f pos('b','abc',9)",
      "/* */\n"
      "say pos('b','abc',9)\n"
    },
    { "f lastpos('b','abc',0)",
      "/* */\n"
      "say lastpos('b','abc',0)\n"
    },
    { "f index('abc','b',0)",
      "/* */\n"
      "say index('abc','b',0)\n"
    },
    { "f find('a b','b')",
      "/* */\n"
      "say find('a b','b')\n"
    },
    { "f c2d('1234')",
      "/* */\n"
      "say c2d('1234')\n"
    },
    { "f c2d('12345')",
      "/* */\n"
      "say c2d('12345')\n"
    },
    { "f c2d('ff'x)",
      "/* */\n"
      "say c2d('ff'x)\n"
    },
    { "f c2d('ffff'x)",
      "/* */\n"
      "say c2d('ffff'x)\n"
    },
    { "f c2d('ffffffff'x)",
      "/* */\n"
      "say c2d('ffffffff'x)\n"
    },
    { "f c2d('ff'x,1)",
      "/* */\n"
      "say c2d('ff'x,1)\n"
    },
    { "f d2c(65536)",
      "/* */\n"
      "say d2c(65536)\n"
    },
    { "f d2c(1,4)",
      "/* */\n"
      "say d2c(1,4)\n"
    },
    { "f x2d('ffffffff')",
      "/* */\n"
      "say x2d('ffffffff')\n"
    },
    { "f x2d('fff',2)",
      "/* */\n"
      "say x2d('fff',2)\n"
    },
    { "f trunc(1.999,2)",
      "/* */\n"
      "say trunc(1.999,2)\n"
    },
    { "f trunc('')",
      "/* */\n"
      "say trunc('')\n"
    },
    { "f trunc(5)",
      "/* */\n"
      "say trunc(5)\n"
    },
    { "f trunc(5,3)",
      "/* */\n"
      "say trunc(5,3)\n"
    },
    { "f abs(-0.50)",
      "/* */\n"
      "say abs(-0.50)\n"
    },
    { "f sign(-0.0)",
      "/* */\n"
      "say sign(-0.0)\n"
    },
    { "f max(1.50,1.5)",
      "/* */\n"
      "say max(1.50,1.5)\n"
    },
    { "f min(1,2,0.10)",
      "/* */\n"
      "say min(1,2,0.10)\n"
    },
    { "f datatype('')",
      "/* */\n"
      "say datatype('')\n"
    },
    { "f datatype('1e5')",
      "/* */\n"
      "say datatype('1e5')\n"
    },
    { "f datatype('1e5','w')",
      "/* */\n"
      "say datatype('1e5','w')\n"
    },
    { "f datatype('1.0','w')",
      "/* */\n"
      "say datatype('1.0','w')\n"
    },
    { "f datatype(' 1 ')",
      "/* */\n"
      "say datatype(' 1 ')\n"
    },
    { "f datatype('1a','x')",
      "/* */\n"
      "say datatype('1a','x')\n"
    },
    { "f datatype('10','b')",
      "/* */\n"
      "say datatype('10','b')\n"
    },
    { "f datatype('ab','s')",
      "/* */\n"
      "say datatype('ab','s')\n"
    },
    { "f hash('abc')",
      "/* */\n"
      "say hash('abc')\n"
    },
    { "f verify('abc','b')",
      "/* */\n"
      "say verify('abc','b')\n"
    },
    { "f verify('abc','b','m')",
      "/* */\n"
      "say verify('abc','b','m')\n"
    },
    { "f verify('abc','b','m',3)",
      "/* */\n"
      "say verify('abc','b','m',3)\n"
    },
    { "f abbrev('hello','')",
      "/* */\n"
      "say abbrev('hello','')\n"
    },
    { "f abbrev('hello','he',3)",
      "/* */\n"
      "say abbrev('hello','he',3)\n"
    },
    { "f compress('a b c')",
      "/* */\n"
      "say compress('a b c')\n"
    },
    { "f compress('abcabc','ab')",
      "/* */\n"
      "say compress('abcabc','ab')\n"
    },
    { "f trim('a  ')'.' space('a  b',0)",
      "/* */\n"
      "say trim('a  ')'.' space('a  b',0)\n"
    },
    { "f xrange('a','e')",
      "/* */\n"
      "say xrange('a','e')\n"
    },
    { "f bitchg('00'x,3)",
      "/* */\n"
      "say bitchg('00'x,3)\n"
    },
    { "f exists('RAM:rxnone')",
      "/* */\n"
      "say exists('RAM:rxnone')\n"
    },
    { "f exists('')",
      "/* */\n"
      "say exists('')\n"
    },
    { "f upper('abc')",
      "/* */\n"
      "say upper('abc')\n"
    },
    { "f reverse('abc')",
      "/* */\n"
      "say reverse('abc')\n"
    },
    { "f length('')",
      "/* */\n"
      "say length('')\n"
    },
    { "f digits()",
      "/* */\n"
      "say digits()\n"
    },
    { "f form()",
      "/* */\n"
      "say form()\n"
    },
    { "f fuzz()",
      "/* */\n"
      "say fuzz()\n"
    },
    { "f b2c('00110001')",
      "/* */\n"
      "say b2c('00110001')\n"
    },
    { "f x2c('31 32')",
      "/* */\n"
      "say x2c('31 32')\n"
    },
    { "f c2x('')",
      "/* */\n"
      "say c2x('')\n"
    },
    { "f c2b('ab')",
      "/* */\n"
      "say c2b('ab')\n"
    },
    { "f symbol('a.b')",
      "/* */\n"
      "say symbol('a.b')\n"
    },
    { "num a",
      "/* */\n"
      "numeric digits 14; say 1.10+0 1.10*1 100.00+0 1e20+1 1.50e20*1 12345678901234567890+0 99999999999999*3 1e14+0 100000000000000 100000000000000+0 2e13*5 2e13*50 1.0*1.00 3.00*2 0.10+0.20 1.2300\n"
    },
    { "num b",
      "/* */\n"
      "say 1.10+0 1.10*1 100.00+0 1e20+1 1.50e20*1 12345678901234567890+0 333333333*3 333333334*3 1e9+0 1e8+0 1000000000 1.0*1.00 3.00*2 0.10+0.20 5/2 10/4.0 1e3*1 200000*50000\n"
    },
    { "num e",
      "/* */\n"
      "say 2**0 2**10 2**31 2**32 2**50 1.5**2 0**0 (-2)**3 (-2)**2 -2**2 10**-2 2**0.5\n"
    },
    { "num f",
      "/* */\n"
      "say .5 5. +5 -5 - 5 +0.0 -0.0+0 007 007+0 '  5 '+1 '- 5'+1 5=5.0 5==5.0 ' 5'=5 1e2=100 '0x10' 1.5E3 1.5e+3 1.5E3+0\n"
    },
    { "num h",
      "/* */\n"
      "numeric form engineering; say 1e10*1 12345678901*1 123456789012*1 1e9*1 1e11+0 1.5e13*1; numeric fuzz 2; say 123456789=123456780 1=1.00001\n"
    },
    { "num i",
      "/* */\n"
      "x=0; do i=0 to 1 by 0.1; x=i; say i; end; say i\n"
    },
    { "signal value",
      "/* */\n"
      "x='LAB'; signal value x; exit; lab: say 'ok' sigl\n"
    },
    { "signal sym",
      "/* */\n"
      "signal lab; exit; lab: say 'ok' sigl\n"
    },
    { "signal str",
      "/* */\n"
      "signal 'LAB'; exit; lab: say 'ok' sigl\n"
    },
    { "break 2",
      "/* */\n"
      "break\n"
    },
    { "break 3",
      "/* */\n"
      "do i=1 to 3; call s; end; exit; s: break; return\n"
    },
    { "break int",
      "/* */\n"
      "interpret \"say 1; break; say 2\"; say 3\n"
    },
    { "break sel",
      "/* */\n"
      "do i=1 to 2; select; when 1 then break; end; say 'x'; end; say i\n"
    },
    { "break arg",
      "/* */\n"
      "do i=1 to 2; break i; end; say i\n"
    },
    { "leave blk",
      "/* */\n"
      "do; say 1; leave; say 2; end; say 3\n"
    },
    { "break var",
      "/* */\n"
      "break=5; say break; echo=6; say echo; shell=7; say shell\n"
    },
    { "echo expr",
      "/* */\n"
      "echo; echo 1+1 'a'; if 1 then echo 'x'; else echo 'y'\n"
    },
    { "parse numeric",
      "/* */\n"
      "parse numeric n; say n\n"
    },
    { "parse external",
      "/* */\n"
      "parse external e; say '['e']'\n"
    },
    { "parse upper external",
      "/* */\n"
      "parse upper external e; say '['e']'\n"
    },
    { "parse source only",
      "/* */\n"
      "parse source a; say word(a,1) word(a,2)\n"
    },
    { "call sub paren",
      "/* */\n"
      "call s(1,2); call s (1),2; call s (1)+1,3; exit; s: parse arg a,b; say a b; return\n"
    },
    { "call int str",
      "/* */\n"
      "call 'S' 1; exit; s: say 'in'; return\n"
    },
    { "eq eq",
      "/* */\n"
      "a=5; a= =5; b = =a; if a = = 5 then say 'y'; say a | | b; say 5 > = 4; say 4 < > 5; say 5 * * 2; say 5 / / 3\n"
    },
    { "no then",
      "/* */\n"
      "if 1=1\n"
      "say 1\n"
    },
    { "no then f",
      "/* */\n"
      "if 1=2\n"
      "say 1\n"
      "say 2\n"
    },
    { "then nl",
      "/* */\n"
      "if 1=1\n"
      "then say 1\n"
      "else\n"
      "say 2\n"
    },
    { "then then",
      "/* */\n"
      "if 1 then then say 2\n"
    },
    { "when no then",
      "/* */\n"
      "select; when 1 say 2; end\n"
    },
    { "else end",
      "/* */\n"
      "do; if 0 then say 1; else end; say 2\n"
    },
    { "then end",
      "/* */\n"
      "do; if 1 then end; say 2\n"
    },
    { "select mix",
      "/* */\n"
      "select\n"
      "when 0 then say 1\n"
      "say 2\n"
      "when 1 then say 3\n"
      "end\n"
      "say 4\n"
    },
    { "select mix ok",
      "/* */\n"
      "select\n"
      "when 1 then say 1\n"
      "say 2\n"
      "end\n"
      "say 4\n"
    },
    { "select none",
      "/* */\n"
      "select; end; say 1\n"
    },
    { "otherwise none",
      "/* */\n"
      "select; when 0 then say 1; otherwise; end; say 2\n"
    },
    { "when after ow",
      "/* */\n"
      "select; when 0 then say 1; otherwise say 2; when 1 then say 3; end; say 4\n"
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
