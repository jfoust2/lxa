/*
 * lxa_missing.h - log of what programs asked for and did not get
 *
 * Libraries, devices, fonts and volumes/assigns that a program wanted but
 * the environment does not provide (or that refused to open).  The ROM
 * reports them with EMU_CALL_MISSING; volumes are detected on the host.
 * The log tells the user what an application's install folder lacks.
 */

#ifndef LXA_MISSING_H
#define LXA_MISSING_H

#include <stdint.h>

/* kinds - the same numbers as LXA_MISS_* in src/include/emucalls.h */
enum {
    LXA_MISSING_LIBRARY = 1,        /* not resident, not found on disk */
    LXA_MISSING_LIBRARY_OLD = 2,    /* found, version too old: a=wanted, b=found */
    LXA_MISSING_LIBRARY_REFUSED = 3,/* found, but its init or Open returned NULL */
    LXA_MISSING_LIBRARY_BAD = 4,    /* file found, no RomTag in it */
    LXA_MISSING_DEVICE = 5,         /* no such device */
    LXA_MISSING_DEVICE_REFUSED = 6, /* device found, unit a refused (io_Error b) */
    LXA_MISSING_FONT = 7,           /* no such font: a = size */
    LXA_MISSING_FONT_SIZE = 8,      /* font exists, another size used: a = wanted, b = got */
    LXA_MISSING_VOLUME = 9          /* unknown volume, device or assign */
};

typedef struct lxa_missing_entry {
    int  kind;
    char name[108];
    long a, b;
    char first_task[64];
    int  count;
} lxa_missing_entry_t;

void lxa_missing_reset(void);
void lxa_missing_record(int kind, const char *name, long a, long b, const char *task);
int  lxa_missing_get(lxa_missing_entry_t *out, int max);
/* a one-line description of an entry, e.g. "library tio.library refused to open" */
void lxa_missing_describe(const lxa_missing_entry_t *e, char *buf, int len);
void lxa_missing_summary(void);
/* the records as JSON (schema lxa-missing/1); returns 0 on success */
int  lxa_missing_write_json(const char *path);
/* at the end of a run: write the JSON if LXA_MISSING_JSON names a file */
void lxa_missing_write_env(void);
/* the kind as a word: "library", "font-size", ... */
const char *lxa_missing_kind_name(int kind);

#endif /* LXA_MISSING_H */
