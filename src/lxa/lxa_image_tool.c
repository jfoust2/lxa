/*
 * lxa-image - list and extract Amiga disk images (ADF, HDF with or without
 * RDB) for lxa.  Extracted files keep their protection bits and comments
 * the way lxa stores them (extended attributes user.amiga.protection and
 * user.amiga.comment) and their dates.
 *
 *   lxa-image info IMAGE
 *   lxa-image ls IMAGE [-p N] [-R] [PATH]
 *   lxa-image extract IMAGE [-p N] [PATH] DEST
 */
#include "lxa_image.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#ifdef __APPLE__
#include <sys/xattr.h>
static int set_xattr(const char *p, const char *n, const char *v)
{
    return setxattr(p, n, v, strlen(v), 0, 0);
}
#else
#include <sys/xattr.h>
static int set_xattr(const char *p, const char *n, const char *v)
{
    return setxattr(p, n, v, strlen(v), 0);
}
#endif

static int usage(void)
{
    fprintf(stderr,
            "usage: lxa-image info IMAGE\n"
            "       lxa-image ls IMAGE [-p N] [-R] [PATH]\n"
            "       lxa-image extract IMAGE [-p N] [PATH] DEST\n"
            "IMAGE: an ADF floppy image or an HDF hard disk image; -p N: partition N (from 0)\n");
    return 2;
}

static void prot_str(uint32_t p, char out[9])
{
    /* hspa set = allowed; rwed set = forbidden (FIBF_*) */
    const char *f = "hsparwed";
    for (int i = 0; i < 8; i++) {
        int bit = 7 - i;
        int set = (p >> bit) & 1;
        out[i] = (bit >= 4 ? set : !set) ? f[i] : '-';
    }
    out[8] = 0;
}

static void date_str(const lxa_entry_t *e, char *out, size_t n)
{
    time_t t = (time_t)lxa_amiga_date_to_unix(e->days, e->mins, e->ticks);
    struct tm *tm = localtime(&t);
    if (tm)
        strftime(out, n, "%Y-%m-%d %H:%M", tm);
    else
        snprintf(out, n, "?");
}

/* ------------------------------------------------------------- ls */

typedef struct {
    lxa_vol_t *vol;
    char path[1024];
    bool recurse;
    int depth;
} ls_t;

static int ls_cb(const lxa_entry_t *e, void *ud)
{
    ls_t *l = ud;
    char prot[9], date[32];
    prot_str(e->protect, prot);
    date_str(e, date, sizeof(date));
    char col[16];
    if (e->type == LXA_ST_FILE)
        snprintf(col, sizeof(col), "%u", e->size);
    else
        snprintf(col, sizeof(col), "%s", e->type == LXA_ST_SOFTLINK ? "link" : "dir");
    printf("%s %9s %s %s%s%s", prot, col, date, l->path, *l->path ? "/" : "", e->name);
    if (e->type == LXA_ST_SOFTLINK)
        printf(" -> %s", e->link);
    printf("\n");
    if (*e->comment)
        printf("%30s: %s\n", "comment", e->comment);
    if (l->recurse && e->type == LXA_ST_USERDIR && l->depth < 64) {
        size_t n = strlen(l->path);
        snprintf(l->path + n, sizeof(l->path) - n, "%s%s", n ? "/" : "", e->name);
        l->depth++;
        lxa_vol_dir(l->vol, e, ls_cb, l);
        l->depth--;
        l->path[n] = 0;
    }
    return 0;
}

/* ------------------------------------------------------------ extract */

typedef struct {
    FILE *f;
} sink_t;

static int write_cb(const void *data, size_t len, void *ud)
{
    return fwrite(data, 1, len, ((sink_t *)ud)->f) != len;
}

static int g_errors;

static void set_meta(const char *path, const lxa_entry_t *e)
{
    char buf[16];
    if (e->protect) {
        snprintf(buf, sizeof(buf), "%08x", e->protect);
        set_xattr(path, "user.amiga.protection", buf);
    }
    if (*e->comment)
        set_xattr(path, "user.amiga.comment", e->comment);
    struct timespec ts[2];
    ts[0].tv_sec = ts[1].tv_sec = (time_t)lxa_amiga_date_to_unix(e->days, e->mins, e->ticks);
    ts[0].tv_nsec = ts[1].tv_nsec = (long)(e->ticks % 50) * 20000000L;
    utimensat(AT_FDCWD, path, ts, 0);
}

typedef struct {
    lxa_vol_t *vol;
    char dest[4096];
    int files, dirs;
} ex_t;

static int extract_entry(ex_t *x, const lxa_entry_t *e);

#ifdef _WIN32
#define LXA_BACKSLASH_SEPARATES 1
#else
#define LXA_BACKSLASH_SEPARATES 0
#endif

/* append "/<name>": one host name, whatever the disk says.  A volume may be
 * called "Aztec C68K  3.20a  2/27/86", and a damaged directory may hold any
 * byte; "/" and names of dots only would lead elsewhere. */
static void add_name(ex_t *x, const char *name)
{
    size_t n = strlen(x->dest);
    char *c;

    snprintf(x->dest + n, sizeof(x->dest) - n, "/%s", name);
    if (!x->dest[n])
        return;
    for (c = x->dest + n + 1; *c; c++)
        if (*c == '/' || (LXA_BACKSLASH_SEPARATES && *c == '\\'))
            *c = '_';
    c = x->dest + n + 1;
    if (!strcmp(c, ".") || !strcmp(c, ".."))
        memset(c, '_', strlen(c));      /* "_." is no name on Windows */
}

static int ex_cb(const lxa_entry_t *e, void *ud)
{
    ex_t *x = ud;
    size_t n = strlen(x->dest);
    add_name(x, e->name);
    extract_entry(x, e);
    x->dest[n] = 0;
    return 0;
}

/* entries of a directory after its files: the directory's date is set
 * last, once nothing is written into it any more */
static int extract_entry(ex_t *x, const lxa_entry_t *e)
{
    if (e->type == LXA_ST_USERDIR || e->type == LXA_ST_ROOT) {
        if (mkdir(x->dest, 0755) != 0 && errno != EEXIST) {
            fprintf(stderr, "lxa-image: cannot create %s: %s\n", x->dest, strerror(errno));
            g_errors++;
            return -1;
        }
        if (lxa_vol_dir(x->vol, e, ex_cb, x) != 0) {
            fprintf(stderr, "lxa-image: damaged directory %s\n", x->dest);
            g_errors++;
        }
        if (e->type == LXA_ST_USERDIR)
            set_meta(x->dest, e);
        x->dirs++;
        return 0;
    }
    if (e->type == LXA_ST_SOFTLINK) {
        fprintf(stderr, "lxa-image: soft link %s -> %s not extracted\n", x->dest, e->link);
        return 0;
    }
    if (e->type != LXA_ST_FILE)
        return 0;
    sink_t s = { fopen(x->dest, "wb") };
    if (!s.f) {
        fprintf(stderr, "lxa-image: cannot create %s: %s\n", x->dest, strerror(errno));
        g_errors++;
        return -1;
    }
    int rc = lxa_vol_read(x->vol, e, write_cb, &s);
    fclose(s.f);
    if (rc != 0) {
        fprintf(stderr, "lxa-image: %s is damaged on the disk (extracted as far as readable)\n", x->dest);
        g_errors++;
    }
    set_meta(x->dest, e);
    x->files++;
    return 0;
}

/* ------------------------------------------------------------- main */

int main(int argc, char **argv)
{
    int part = 0;
    bool recurse = false;
    const char *pos[4];
    int npos = 0;
    char err[256];

#ifdef _WIN32
    lxa_win32_fix_args(argc, argv);
#endif
    if (argc < 3)
        return usage();
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "-p") && i + 1 < argc)
            part = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-R"))
            recurse = true;
        else if (npos < 4)
            pos[npos++] = argv[i];
        else
            return usage();
    }
    if (npos < 1)
        return usage();
    const char *cmd = argv[1];
    lxa_image_t *img = lxa_image_open(pos[0], err, sizeof(err));
    if (!img) {
        fprintf(stderr, "lxa-image: %s: %s\n", pos[0], err);
        return 1;
    }

    if (!strcmp(cmd, "info")) {
        for (int i = 0; i < lxa_image_part_count(img); i++) {
            const lxa_part_t *p = lxa_image_part(img, i);
            char dt[16];
            const char *why = lxa_part_unsupported(img, i);
            lxa_vol_t *v = why ? NULL : lxa_vol_open(img, i, err, sizeof(err));
            printf("%d: %-6s %-7s %8llu KB  %s%s\n", i, p->name, lxa_dostype_name(p->dostype, dt),
                   (unsigned long long)p->num_blocks * p->block_size / 1024,
                   v ? "volume " : "", v ? lxa_vol_name(v) : why ? why : err);
            lxa_vol_close(v);
        }
        lxa_image_close(img);
        return 0;
    }

    lxa_vol_t *vol = lxa_vol_open(img, part, err, sizeof(err));
    if (!vol) {
        fprintf(stderr, "lxa-image: %s partition %d: %s\n", pos[0], part, err);
        lxa_image_close(img);
        return 1;
    }
    int rc = 0;
    if (!strcmp(cmd, "ls") && npos <= 2) {
        lxa_entry_t e;
        const char *path = npos == 2 ? pos[1] : "";
        if (!lxa_vol_lookup(vol, path, &e)) {
            fprintf(stderr, "lxa-image: %s: not found\n", path);
            rc = 1;
        } else if (e.type == LXA_ST_FILE) {
            ls_t l = { vol, "", false, 0 };
            ls_cb(&e, &l);
        } else {
            ls_t l = { vol, "", recurse, 0 };
            snprintf(l.path, sizeof(l.path), "%s", path);
            if (lxa_vol_dir(vol, &e, ls_cb, &l) != 0)
                rc = 1;
        }
    } else if (!strcmp(cmd, "extract") && (npos == 2 || npos == 3)) {
        lxa_entry_t e;
        const char *path = npos == 3 ? pos[1] : "";
        const char *dest = pos[npos - 1];
        if (!lxa_vol_lookup(vol, path, &e)) {
            fprintf(stderr, "lxa-image: %s: not found\n", path);
            rc = 1;
        } else {
            ex_t x = { vol, "", 0, 0 };
            mkdir(dest, 0755);
            /* DEST/<name>; the whole volume goes to DEST/<volume name> */
            snprintf(x.dest, sizeof(x.dest), "%s", dest);
            add_name(&x, e.type == LXA_ST_ROOT ? lxa_vol_name(vol) : e.name);
            extract_entry(&x, &e);
            printf("%s: %d files, %d directories%s\n", x.dest, x.files, x.dirs,
                   g_errors ? ", with errors" : "");
            rc = g_errors ? 1 : 0;
        }
    } else
        rc = usage();
    lxa_vol_close(vol);
    lxa_image_close(img);
    return rc;
}
