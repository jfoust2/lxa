/*
 * Probe: ARexx programs with errors in them and the clauses standard REXX does
 * not have: which error, in which line, and how much runs before it.  Output
 * compared with AmigaOS 3.1.
 */
#include "rexxprobe.h"

static const struct { const char *name, *text; } cases[] = {
    { "unreached bad expr",
      "/* */\n"
      "say 'start'; signal over\n"
      "x = (1+\n"
      "over:\n"
      "say 'over'\n"
    },
    { "reached bad expr",
      "/* */\n"
      "say 'start'\n"
      "x = (1+\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached stray end",
      "/* */\n"
      "say 'start'; signal over\n"
      "end\n"
      "over:\n"
      "say 'over'\n"
    },
    { "reached stray end",
      "/* */\n"
      "say 'start'\n"
      "end\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached then",
      "/* */\n"
      "say 'start'; signal over\n"
      "then say 1\n"
      "over:\n"
      "say 'over'\n"
    },
    { "reached then",
      "/* */\n"
      "say 'start'\n"
      "then say 1\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached else",
      "/* */\n"
      "say 'start'; signal over\n"
      "else say 1\n"
      "over:\n"
      "say 'over'\n"
    },
    { "reached else",
      "/* */\n"
      "say 'start'\n"
      "else say 1\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached when",
      "/* */\n"
      "say 'start'; signal over\n"
      "when 1 then say 2\n"
      "over:\n"
      "say 'over'\n"
    },
    { "reached when",
      "/* */\n"
      "say 'start'\n"
      "when 1 then say 2\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached unmatched paren",
      "/* */\n"
      "say 'start'; signal over\n"
      "x=(1\n"
      "over:\n"
      "say 'over'\n"
    },
    { "reached unmatched paren",
      "/* */\n"
      "say 'start'\n"
      "x=(1\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached unclosed string",
      "/* */\n"
      "say 'start'; signal over\n"
      "x='abc\n"
      "over:\n"
      "say 'over'\n"
    },
    { "reached unclosed string",
      "/* */\n"
      "say 'start'\n"
      "x='abc\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached bad char",
      "/* */\n"
      "say 'start'; signal over\n"
      "x=1{2\n"
      "over:\n"
      "say 'over'\n"
    },
    { "reached bad char",
      "/* */\n"
      "say 'start'\n"
      "x=1{2\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached bad token",
      "/* */\n"
      "say 'start'; signal over\n"
      "x = 5 ? 3 !\n"
      "over:\n"
      "say 'over'\n"
    },
    { "reached bad token",
      "/* */\n"
      "say 'start'\n"
      "x = 5 ? 3 !\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached missing then",
      "/* */\n"
      "say 'start'; signal over\n"
      "if x\n"
      "say 1\n"
      "over:\n"
      "say 'over'\n"
    },
    { "reached missing then",
      "/* */\n"
      "say 'start'\n"
      "if x\n"
      "say 1\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached do no end",
      "/* */\n"
      "say 'start'; signal over\n"
      "do i=1 to 3\n"
      "say i\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached select no end",
      "/* */\n"
      "say 'start'; signal over\n"
      "select\n"
      "when 1 then nop\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached bad call",
      "/* */\n"
      "say 'start'; signal over\n"
      "call 5+\n"
      "over:\n"
      "say 'over'\n"
    },
    { "reached bad call",
      "/* */\n"
      "say 'start'\n"
      "call 5+\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached bad hex",
      "/* */\n"
      "say 'start'; signal over\n"
      "x='zz'x\n"
      "over:\n"
      "say 'over'\n"
    },
    { "reached bad hex",
      "/* */\n"
      "say 'start'\n"
      "x='zz'x\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached bad assign",
      "/* */\n"
      "say 'start'; signal over\n"
      "a= = 5\n"
      "over:\n"
      "say 'over'\n"
    },
    { "reached bad assign",
      "/* */\n"
      "say 'start'\n"
      "a= = 5\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached leave extra",
      "/* */\n"
      "say 'start'; signal over\n"
      "leave x y\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached comment open",
      "/* */\n"
      "say 'start'; signal over\n"
      "/* unclosed\n"
      "over:\n"
      "say 'over'\n"
    },
    { "reached comment open",
      "/* */\n"
      "say 'start'\n"
      "/* unclosed\n"
      "over:\n"
      "say 'over'\n"
    },
    { "unreached at end",
      "/* */\n"
      "say 'start'; signal over\n"
      "over:\n"
      "say 'over'\n"
      "exit\n"
      "x = (1+\n"
    },
    { "end end",
      "/* */\n"
      "do i=1 to 2; if i=1 then do; say i; end end\n"
      "say 'x'\n"
    },
    { "say x end",
      "/* */\n"
      "do i=1 to 2; say i end\n"
      "say 'after'\n"
    },
    { "exit in no-end",
      "/* */\n"
      "do i=1 to 2; say i; exit; say 5\n"
    },
    { "if at eof exit",
      "/* */\n"
      "exit\n"
      "if 1 then\n"
    },
    { "else no if",
      "/* */\n"
      "if 0 then say 1; say 2; else say 3\n"
    },
    { "select no otherwise",
      "/* */\n"
      "select; when 0 then say 1; end; say 2\n"
    },
    { "select stray",
      "/* */\n"
      "select; say 1; when 1 then say 2; end\n"
    },
    { "end name",
      "/* */\n"
      "do i=1 to 2; say i; end j\n"
    },
    { "end name ok",
      "/* */\n"
      "do i=1 to 2; say i; end i\n"
    },
    { "syntax trap unparsed",
      "/* */\n"
      "signal on syntax; say 'a'; x=(1+; exit; syntax: say 'trapped' rc sigl\n"
    },
    { "interpret bad",
      "/* */\n"
      "signal on syntax; interpret 'x=(1+'; exit; syntax: say 'trapped' rc sigl\n"
    },
    { "interpret bad 2",
      "/* */\n"
      "interpret 'say 1; x=(1+'\n"
    },
    { "nested err",
      "/* */\n"
      "call a; exit\n"
      "a: call b; return\n"
      "b: x=1+'a'; return\n"
    },
    { "nested err fn",
      "/* */\n"
      "say a(1)\n"
      "exit\n"
      "a: procedure\n"
      " return b()\n"
      "b:\n"
      " return 1/0\n"
    },
    { "nested cond",
      "/* */\n"
      "signal on syntax; call a; exit\n"
      "a: call b; return\n"
      "b: x=1+'a'; return\n"
      "syntax: say rc sigl; say errortext(rc)\n"
    },
    { "err in interpret",
      "/* */\n"
      "call a; exit\n"
      "a: interpret 'x=1+''a'''; return\n"
    },
    { "clean1",
      "/* */\n"
      "say remlib('NOHOST')\n"
    },
    { "clean2",
      "/* */\n"
      "say remlib('NOHOST')\n"
    },
    { "clean3",
      "/* */\n"
      "say remlib('nolib.library')\n"
    },
    { "cr",
      "/* */\n"
      "say 1\n"
      "say 2\n"
    },
    { "nested comment",
      "/* */\n"
      "/* a /* b */ c */ say 1\n"
    },
    { "comment unclosed nested",
      "/* */\n"
      "/* a /* b */ say 1\n"
      "say 2\n"
    },
    { "call string paren",
      "/* */\n"
      "call 'left'('abc',2)\n"
      "say result\n"
    },
    { "echo",
      "/* */\n"
      "echo 'x'\n"
    },
    { "break",
      "/* */\n"
      "do i=1 to 3; say i; if i=2 then break; end\n"
    },
    { "tilde",
      "/* */\n"
      "say ~1 1~=2 'a'^=='b' 1 \\= 2\n"
    },
    { "semi in then",
      "/* */\n"
      "if 1 then; say 1\n"
    },
    { "digits const",
      "/* */\n"
      "x=0.10; say x x*1 1.50+0 100*1.0 1e2 1e2+0 .5+0 5. 00012+0 -0\n"
    },
    { "arith fmt",
      "/* */\n"
      "say 0.000001 0.0000001*1 1e-7+0 123456789*10 1234567890*10 0.1+0.2 1e15 1e15+1 5/1e10\n"
    },
    { "compare",
      "/* */\n"
      "say 'a '='a' ' a'='a' 1=01 1.0=1 '1'=='1.0' 'abc'<'abd' '10'>'9' 'a'>'A' ''=' '\n"
    },
    { "bool",
      "/* */\n"
      "say 1&0 1|0 1&&1 (1=1)&(2=2)\n"
    },
    { "stem",
      "/* */\n"
      "a.=5; a.1=6; i=1; say a.i a.2 a.j; drop a.1; say a.1; a.b.c=3; say a.b.c a.B.C\n"
    },
    { "parse forms",
      "/* */\n"
      "parse value 'a,b,c' with x','y','z; say x y z; parse value 'abcdef' with 2 x 4 y; say x y; parse value 'abcdef' with x +2 y -1 z; say x y z; d=','; parse value 'a,b' with x (d) y; say x y\n"
    },
    { "parse source",
      "/* */\n"
      "parse source a b .; say a b; parse version v; say word(v,1); parse numeric n; say n; parse external e; say '['e']'\n"
    },
    { "bits",
      "/* */\n"
      "say c2x(bitand('ff'x,'0f'x)) c2x(bitor('01'x,'10'x)) bittst('01'x,0) c2x(bitset('00'x,3)) c2x(bitxor('ff'x,'0f'x)) c2x(bitcomp('a','b')) c2b('a')\n"
    },
    { "upper stmt",
      "/* */\n"
      "x='abc'; upper x; say x; y.='d'; y.1='e'; upper y.1; say y.1\n"
    },
    { "arg fn",
      "/* */\n"
      "say arg() '['arg(1)']'; arg a b; say a b\n"
    },
    { "symbol",
      "/* */\n"
      "x=1; say symbol('x') symbol('y') symbol('1') symbol('*')\n"
    },
    { "value fn",
      "/* */\n"
      "x='y'; y=5; say value('x') value(x)\n"
    },
    { "sourceline",
      "/* */\n"
      "say sourceline() '['sourceline(2)']' ; say sourceline(99)\n"
    },
    { "line of clause end",
      "/* */\n"
      "signal on syntax\n"
      "x=1+,\n"
      " 'a'\n"
      "exit\n"
      "syntax: say rc sigl\n"
    },
    { "line of comment tail",
      "/* */\n"
      "signal on syntax\n"
      "x=1+'a' /* this goes\n"
      " on */\n"
      "exit\n"
      "syntax: say rc sigl\n"
    },
    { "line of comment inside",
      "/* */\n"
      "signal on syntax\n"
      "x=1+ /* this goes\n"
      " on */ 'a'\n"
      "exit\n"
      "syntax: say rc sigl\n"
    },
    { "line of long string",
      "/* */\n"
      "signal on syntax\n"
      "x='ab\n"
      "cd'+1\n"
      "exit\n"
      "syntax: say rc sigl\n"
    },
    { "err line comment tail",
      "/* */\n"
      "x=1+'a' /* this goes\n"
      "\n"
      " on */\n"
    },
    { "err line comma",
      "/* */\n"
      "x=1+,\n"
      "'a'\n"
    },
    { "line call",
      "/* */\n"
      "call s ,\n"
      " 1\n"
      "exit\n"
      "s: say sigl; return\n"
    },
    { "open select stray",
      "/* */\n"
      "say 'start'\n"
      "select\n"
      " when 1 then say 'w'\n"
      "say 'next'\n"
    },
    { "open select when 0",
      "/* */\n"
      "say 'start'\n"
      "select\n"
      " when 0 then say 'w'\n"
    },
    { "open do eof",
      "\n"
      "\n"
      "/* */\n"
      "do\n"
      " say 1\n"
    },
    { "nested error lines",
      "/* */\n"
      "call a\n"
      "exit\n"
      "a: call b\n"
      "return\n"
      "b: x=1+'q'\n"
      "return\n"
    },
    { "signal nested",
      "/* */\n"
      "signal on syntax\n"
      "call a\n"
      "exit\n"
      "a: call b\n"
      "return\n"
      "b: x=1+'q'\n"
      "return\n"
      "syntax: say 'h' rc sigl; x=1+'z'\n"
    },
    { "to expr",
      "/* */\n"
      "do i=1 to 'a'+1; end\n"
    },
    { "by expr",
      "/* */\n"
      "do i=1 to 3 by 'a'+1; end\n"
    },
    { "to func",
      "/* */\n"
      "do i=1 to word('q',1); end\n"
    },
    { "interp signal",
      "/* */\n"
      "interpret \"SIGNAL\" 'there'\n"
      "say no\n"
      "there: say 'here'\n"
      "n='back'\n"
      "interpret \"SIGNAL\" n\n"
      "back: say 'ok'\n"
    },
    { "halt in callee",
      "/* */\n"
      "signal on novalue\n"
      "call a\n"
      "exit\n"
      "a: signal off novalue\n"
      "say q\n"
      "x=1+'a'\n"
      "return\n"
      "novalue: say 'nv' sigl; exit\n"
      "syntax: say 'sx' sigl; exit\n"
    },
    { "close stdout",
      "/* */\n"
      "say 1\n"
      "call close 'STDOUT'\n"
      "say 2\n"
      "call writeln 'STDOUT',3\n"
    },
    { "after stdout",
      "/* */\n"
      "say 'x'; call open 'f','RAM:so2'; say readln('f')\n"
    },
    { "stdout open fails",
      "/* */\n"
      "call close 'STDOUT'\n"
      "call open 'STDOUT','NOSUCHDIR/q/r','R'\n"
      "say 4\n"
      "x=1+'a'\n"
    },
    { "call over lines",
      "/* */\n"
      "x=max(1,\n"
      " 2,\n"
      " 3)\n"
      "say x+'a'\n"
    },
    { "do order",
      "/* */\n"
      "do i=aa to 1+'b'; end\n"
    },
    { "do order2",
      "/* */\n"
      "do i=aa to bb; end\n"
    },
    { "signal on halt",
      "/* signal on halt */\n"
      "signal on halt\n"
      "say 'ok'\n"
      "exit\n"
      "halt:\n"
      "say 'got' rc sigl\n"
    },
    { "signal on novalue",
      "/* signal on novalue */\n"
      "signal on novalue\n"
      "say 'ok'\n"
      "exit\n"
      "novalue:\n"
      "say 'got' rc sigl\n"
    },
    { "signal on error",
      "/* signal on error */\n"
      "signal on error\n"
      "say 'ok'\n"
      "exit\n"
      "error:\n"
      "say 'got' rc sigl\n"
    },
    { "signal on failure",
      "/* signal on failure */\n"
      "signal on failure\n"
      "say 'ok'\n"
      "exit\n"
      "failure:\n"
      "say 'got' rc sigl\n"
    },
    { "signal on syntax",
      "/* signal on syntax */\n"
      "signal on syntax\n"
      "say 'ok'\n"
      "exit\n"
      "syntax:\n"
      "say 'got' rc sigl\n"
    },
    { "do for 3",
      "/* do for 3 */\n"
      "do for 3; say 'x'; end\n"
    },
    { "do i=1 for",
      "/* do i=1 for */\n"
      "do i=1 for 2; say i; end; do i=1 to 9 by 3 for 2; say i; end; n=2; do for n while n>0; say n; n=n-1; end; do for n until 1; say 'z'; end\n"
    },
    { "do forever for",
      "/* do forever for */\n"
      "do 2 while 1; say 'a'; end; for=5; say for; do for; say 'b'; end\n"
    },
    { "no comment",
      "say 'hi'\n"
    },
    { "blank first",
      "\n"
      "\n"
      "/* c */ say 'hi'\n"
    },
    { "spaces first",
      "   /* c */ say 'hi'\n"
    },
    { "clause first",
      "say 'one'\n"
      "/* c */ say 'hi'\n"
    },
    { "empty file",
      "\n"
    },
    { "comment only",
      "/* */== string first\n"
      "'cmd'\n"
      "/* x */ say 2\n"
    },
    { "comment line 5",
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "/* c */ say sourceline()\n"
    },
    { "many blanks",
      "                                                                                                                                                                                                                                                                                                            /* c */ say 'hi'\n"
    },
    { "comment after 250",
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "\n"
      "/* */ say 'hi'\n"
    },
    { "cleanup",
      "/* */ say remlib('NOHOST') remlib('nolib.library')\n"
    },
    { "string 2 lines",
      "/* string 2 lines */\n"
      "x=\"abc\n"
      "def\"\n"
      "say length(x) c2x(x)\n"
    },
    { "string 2 lines b",
      "/* string 2 lines b */\n"
      "x=\"abc\\\n"
      "  def\"\n"
      "say length(x) c2x(x)\n"
      "say \"z\"\n"
    },
    { "string 3 lines",
      "/* string 3 lines */\n"
      "x=\"abc\n"
      "\n"
      "def\"\n"
      "say length(x) c2x(x)\n"
    },
    { "string never closed",
      "/* string never closed */\n"
      "x='abc\n"
      "say 1\n"
      "say 2\n"
    },
    { "string trailing blanks",
      "/* string trailing blanks */\n"
      "x=\"abc  \n"
      "  def\"\n"
      "say length(x) c2x(x)\n"
    },
    { "string fn args",
      "/* string fn args */\n"
      "x=left(\"abc\n"
      "def\",5)\n"
      "say c2x(x); say sigl\n"
    },
    { "import 0",
      "/* import 0 */\n"
      "say length(import('00000004'x,0)) '['import('00000004'x,0)']'; say length(import('00000004'x,-1))\n"
    },
    { "import nolen",
      "/* import nolen */\n"
      "p=allocmem(16,'00010000'x); call export(p,'abcdef'); say import(p) import(p,3) length(import(p,8)); say export(p) export(p,'zz',5,'-') import(p,8); say export(p,,3) c2x(import(p,4)); say export(p,'abc',0)\n"
    },
    { "eof('q')",
      "/* eof('q') */\n"
      "say eof('q')\n"
    },
    { "seek('q',0,'B')",
      "/* seek('q',0,'B') */\n"
      "say seek('q',0,'B')\n"
    },
    { "seek('q',0)",
      "/* seek('q',0) */\n"
      "say seek('q',0)\n"
    },
    { "readln('q')",
      "/* readln('q') */\n"
      "say readln('q')\n"
    },
    { "readch('q',1)",
      "/* readch('q',1) */\n"
      "say readch('q',1)\n"
    },
    { "readch('q')",
      "/* readch('q') */\n"
      "say readch('q')\n"
    },
    { "writeln('q','a')",
      "/* writeln('q','a') */\n"
      "say writeln('q','a')\n"
    },
    { "writech('q','a')",
      "/* writech('q','a') */\n"
      "say writech('q','a')\n"
    },
    { "close('q')",
      "/* close('q') */\n"
      "say close('q')\n"
    },
    { "seek('q','x','B')",
      "/* seek('q','x','B') */\n"
      "say seek('q','x','B')\n"
    },
    { "readln()",
      "/* readln() */\n"
      "say readln()\n"
    },
    { "eof()",
      "/* eof() */\n"
      "say eof()\n"
    },
    { "open('q')",
      "/* open('q') */\n"
      "say open('q')\n"
    },
    { "open('q','RAM:rxnone','z')",
      "/* open('q','RAM:rxnone','z') */\n"
      "say open('q','RAM:rxnone','z')\n"
    },
    { "open('q','RAM:rxnone','read')",
      "/* open('q','RAM:rxnone','read') */\n"
      "say open('q','RAM:rxnone','read')\n"
    },
    { "open('q','')",
      "/* open('q','') */\n"
      "say open('q','')\n"
    },
    { "seek",
      "/* seek */\n"
      "say open('q','RAM:sk','w') writech('q','0123456789') seek('q',0,'B') seek('q',3,'c') readch('q',2) seek('q',0,'E') eof('q') readch('q',2)'.' eof('q') seek('q',99,'B') seek('q',-1,'B') seek('q',2,'b') readch('q') seek('q',1) readch('q',50) eof('q') close('q')\n"
    },
    { "numeric digits 0",
      "/* numeric digits 0 */\n"
      "numeric digits 0\n"
      "say digits() 1/3 2/3\n"
    },
    { "numeric digits 1",
      "/* numeric digits 1 */\n"
      "numeric digits 1\n"
      "say digits() 1/3 2/3\n"
    },
    { "numeric digits 9",
      "/* numeric digits 9 */\n"
      "numeric digits 9\n"
      "say digits() 1/3 2/3\n"
    },
    { "numeric digits 14",
      "/* numeric digits 14 */\n"
      "numeric digits 14\n"
      "say digits() 1/3 2/3\n"
    },
    { "numeric digits 15",
      "/* numeric digits 15 */\n"
      "numeric digits 15\n"
      "say digits() 1/3 2/3\n"
    },
    { "numeric digits 'a'",
      "/* numeric digits 'a' */\n"
      "numeric digits 'a'\n"
      "say digits() 1/3 2/3\n"
    },
    { "numeric digits -1",
      "/* numeric digits -1 */\n"
      "numeric digits -1\n"
      "say digits() 1/3 2/3\n"
    },
    { "digits 14",
      "/* digits 14 */\n"
      "numeric digits 14; say 1/3 123456789012345 + 1 99999999999999*3 1e20+1 2**40\n"
    },
    { "numeric fuzz",
      "/* numeric fuzz */\n"
      "numeric digits 9; numeric fuzz 9\n"
    },
    { "numeric form",
      "/* numeric form */\n"
      "numeric form scientific; say 1e20*3; numeric form engineering; say 1e20*3 form()\n"
    },
    { "xrange()",
      "/* xrange() */\n"
      "x=xrange(); say length(x) c2x(left(x,4)) c2x(right(x,4))\n"
    },
    { "xrange('a','e')",
      "/* xrange('a','e') */\n"
      "x=xrange('a','e'); say length(x) c2x(left(x,4)) c2x(right(x,4))\n"
    },
    { "xrange('','c')",
      "/* xrange('','c') */\n"
      "x=xrange('','c'); say length(x) c2x(left(x,4)) c2x(right(x,4))\n"
    },
    { "xrange('fe'x,'01'x)",
      "/* xrange('fe'x,'01'x) */\n"
      "x=xrange('fe'x,'01'x); say length(x) c2x(left(x,4)) c2x(right(x,4))\n"
    },
    { "xrange('fe'x,'')",
      "/* xrange('fe'x,'') */\n"
      "x=xrange('fe'x,''); say length(x) c2x(left(x,4)) c2x(right(x,4))\n"
    },
    { "xrange('a')",
      "/* xrange('a') */\n"
      "x=xrange('a'); say length(x) c2x(left(x,4)) c2x(right(x,4))\n"
    },
    { "xrange('ab','cd')",
      "/* xrange('ab','cd') */\n"
      "x=xrange('ab','cd'); say length(x) c2x(left(x,4)) c2x(right(x,4))\n"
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
