/* pwd.h for Windows: only the home directory of the current user */
#pragma once
#include <stdlib.h>
struct passwd { char *pw_dir; };
static inline int getuid(void) { return 0; }
static inline struct passwd *getpwuid(int uid)
{
    static struct passwd pw;
    (void)uid;
    pw.pw_dir = getenv("HOME");     /* set from USERPROFILE at start-up */
    return pw.pw_dir ? &pw : 0;
}
