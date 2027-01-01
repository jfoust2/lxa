/*
 * Probe: how deep a program may nest.  ARexx is limited by memory only;
 * lxa's interpreter crashed after 40 nested function calls.  Output
 * compared with AmigaOS 3.1.
 */
#include <string.h>
#include "rexxprobe.h"

static const char *const progs[] = {
    "/* functions */ arg n; say f(n); exit; f: procedure; arg k; if k = 0 then return 0; return 1 + f(k - 1)",
    "/* expressions */ arg n; s = copies('(1+', n) || 1 || copies(')', n); interpret 'say' s",
    "/* routines */ arg n; k = n; call g; say k n; exit; g: k = k - 1; if k > 0 then call g; n = n + 1; return",
    "/* interpret */ arg n; k = n; call h; say k; exit; h: k = k - 1; if k > 0 then interpret 'call h'; return",
    "/* exit */ arg n; call f n; say 'not here'; exit; f: procedure; arg k; if k = 0 then do; say 'exit'; exit 3; end; return f(k - 1)",
    "/* signal */ arg n; signal on syntax; x = f(n); say 'not here'; exit; f: procedure; arg k; if k = 0 then x = 1 + 'a'; return f(k - 1); syntax: say 'syntax' rc sigl; if n > 1 then do; n = 1; say g(200); end; exit; g: procedure; arg k; if k = 0 then return 'end'; return g(k - 1)",
    "/* often */ do i = 1 to 20; call f 60; end; say result; exit; f: procedure; arg k; if k = 0 then return 7; return f(k - 1)",
};

int main(void)
{
    static const char *const depth[] = { "20", "300" };
    char cmd[64];
    LONG i, d;
    BPTR nil = Open((STRPTR)"NIL:", MODE_OLDFILE), out;

    start_rexxmast();
    for (i = 0; i < (LONG)(sizeof(progs) / sizeof(progs[0])); i++)
        for (d = 0; d < 2; d++) {
            if (i == 1 && d)        /* 3.1 has another limit there */
                continue;
            write_file("RAM:rxdeep", progs[i]);
            strcpy(cmd, "SYS:Rexxc/RX RAM:rxdeep ");
            strcat(cmd, depth[d]);
            out = Open((STRPTR)"RAM:rxdeep.out", MODE_NEWFILE);
            probe_dec(i + 1);
            probe_ch(' ');
            probe_s(depth[d]);
            P_LONG(" rc", SystemTags((STRPTR)cmd, SYS_Input, nil, SYS_Output, out, TAG_DONE));
            Close(out);
            P_FILE("", "RAM:rxdeep.out");
        }
    DeleteFile((STRPTR)"RAM:rxdeep");
    DeleteFile((STRPTR)"RAM:rxdeep.out");
    Close(nil);
    return 0;
}
