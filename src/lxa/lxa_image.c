/*
 * lxa_image.c - read-only access to Amiga disk images (see lxa_image.h).
 */
#include "lxa_image.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/types.h>

#define MAX_PARTS 32
#define ID(a, b, c, d) (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))

#define T_HEADER 2
#define T_DATA   8
#define T_LIST   16

struct lxa_image {
    FILE *f;
    uint64_t size;
    int nparts;
    lxa_part_t parts[MAX_PARTS];
};

struct lxa_vol {
    lxa_image_t *img;
    lxa_part_t part;
    bool ffs, intl;
    uint32_t root;
    uint32_t n;             /* longs per block */
    uint32_t ht;            /* hash table size */
    uint8_t *buf;           /* one block */
    char name[32];
};

static void seterr(char *err, size_t errlen, const char *fmt, const char *arg)
{
    if (err && errlen)
        snprintf(err, errlen, fmt, arg ? arg : "");
}

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static bool read_at(lxa_image_t *img, uint64_t off, void *buf, size_t len)
{
    if (off + len > img->size)
        return false;
    if (fseeko(img->f, (off_t)off, SEEK_SET) != 0)
        return false;
    return fread(buf, 1, len, img->f) == len;
}

/* sum of the longs of a block, 0 for a valid one */
static uint32_t block_sum(const uint8_t *b, uint32_t nlongs)
{
    uint32_t s = 0;
    for (uint32_t i = 0; i < nlongs; i++)
        s += be32(b + 4 * i);
    return s;
}

const char *lxa_dostype_name(uint32_t t, char buf[16])
{
    for (int i = 0; i < 3; i++) {
        unsigned char c = (unsigned char)(t >> (24 - 8 * i));
        buf[i] = isprint(c) ? (char)c : '?';
    }
    unsigned v = t & 0xff;
    if (v < 32)
        snprintf(buf + 3, 13, "\\%u", v);
    else {
        buf[3] = isprint(v) ? (char)v : '?';
        buf[4] = 0;
    }
    return buf;
}

/* --------------------------------------------------------------- RDB */

static bool bstr(const uint8_t *p, size_t max, char *out, size_t outlen)
{
    size_t len = p[0];
    if (len >= max)
        len = max - 1;
    if (len >= outlen)
        len = outlen - 1;
    memcpy(out, p + 1, len);
    out[len] = 0;
    return true;
}

static bool read_rdb(lxa_image_t *img)
{
    uint8_t b[512];
    for (uint32_t blk = 0; blk < 16; blk++) {
        if (!read_at(img, (uint64_t)blk * 512, b, 512))
            return false;
        if (be32(b) != ID('R', 'D', 'S', 'K'))
            continue;
        uint32_t summed = be32(b + 4);
        if (summed < 8 || summed > 128 || block_sum(b, summed) != 0)
            continue;
        uint32_t bsize = be32(b + 16);
        if (bsize < 256 || bsize > 32768 || (bsize & (bsize - 1)))
            bsize = 512;
        uint32_t next = be32(b + 28);
        uint8_t *pb = malloc(bsize);
        if (!pb)
            return false;
        for (int guard = 0; next != 0xffffffffu && guard < 64 && img->nparts < MAX_PARTS; guard++) {
            if (!read_at(img, (uint64_t)next * bsize, pb, bsize) || be32(pb) != ID('P', 'A', 'R', 'T'))
                break;
            const uint8_t *env = pb + 128;
            uint32_t tablesize   = be32(env + 0);
            uint32_t sizeblock   = be32(env + 4) * 4;     /* bytes per sector */
            uint32_t surfaces    = be32(env + 12);
            uint32_t secperblk   = be32(env + 16);
            uint32_t blkspertrk  = be32(env + 20);
            uint32_t reserved    = be32(env + 24);
            uint32_t lowcyl      = be32(env + 36);
            uint32_t highcyl     = be32(env + 40);
            int32_t  bootpri     = tablesize >= 15 ? (int32_t)be32(env + 60) : 0;
            uint32_t dostype     = tablesize >= 16 ? be32(env + 64) : ID('D', 'O', 'S', 0);
            if (!sizeblock)
                sizeblock = 512;
            if (!secperblk)
                secperblk = 1;
            lxa_part_t *p = &img->parts[img->nparts];
            memset(p, 0, sizeof(*p));
            bstr(pb + 36, 32, p->name, sizeof(p->name));
            p->dostype = dostype;
            p->offset = (uint64_t)lowcyl * surfaces * blkspertrk * sizeblock;
            p->block_size = sizeblock * secperblk;
            p->num_blocks = (uint32_t)((uint64_t)(highcyl - lowcyl + 1) * surfaces * blkspertrk / secperblk);
            p->reserved = reserved ? reserved : 2;
            p->bootpri = bootpri;
            if (highcyl >= lowcyl && p->offset < img->size)
                img->nparts++;
            next = be32(pb + 16);
        }
        free(pb);
        return img->nparts > 0;
    }
    return false;
}

/* ------------------------------------------------------------- image */

lxa_image_t *lxa_image_open(const char *path, char *err, size_t errlen)
{
    lxa_image_t *img = calloc(1, sizeof(*img));
    uint8_t boot[4];

    if (!img)
        return NULL;
    img->f = fopen(path, "rb");
    if (!img->f) {
        seterr(err, errlen, "cannot open %s", strerror(errno));
        free(img);
        return NULL;
    }
    fseeko(img->f, 0, SEEK_END);
    img->size = (uint64_t)ftello(img->f);

    if (read_rdb(img))
        return img;

    /* no RDB: the whole image is one partition (ADF, hardfile) */
    if (img->size < 1024 || !read_at(img, 0, boot, 4)) {
        seterr(err, errlen, "%s", "too small for an Amiga disk image");
        lxa_image_close(img);
        return NULL;
    }
    lxa_part_t *p = &img->parts[0];
    snprintf(p->name, sizeof(p->name), "%s", img->size <= 1802240 ? "DF0" : "DH0");
    p->dostype = be32(boot);
    p->offset = 0;
    p->block_size = 512;
    p->num_blocks = (uint32_t)(img->size / 512);
    p->reserved = 2;
    img->nparts = 1;
    return img;
}

void lxa_image_close(lxa_image_t *img)
{
    if (!img)
        return;
    if (img->f)
        fclose(img->f);
    free(img);
}

int lxa_image_part_count(const lxa_image_t *img)
{
    return img->nparts;
}

const lxa_part_t *lxa_image_part(const lxa_image_t *img, int i)
{
    return i >= 0 && i < img->nparts ? &img->parts[i] : NULL;
}

const char *lxa_part_unsupported(lxa_image_t *img, int part)
{
    const lxa_part_t *p = lxa_image_part(img, part);
    uint8_t boot[4];

    if (!p)
        return "no such partition";
    /* the type the file system itself records */
    if (!read_at(img, p->offset, boot, 4))
        return "partition lies outside the image";
    uint32_t t = be32(boot);
    if ((t & 0xffffff00u) != ID('D', 'O', 'S', 0)) {
        if (t == ID('P', 'F', 'S', 1) || t == ID('P', 'F', 'S', 3) || t == ID('P', 'D', 'S', 3))
            return "Professional File System (PFS) partition: not supported";
        if ((t & 0xffffff00u) == ID('S', 'F', 'S', 0))
            return "Smart File System (SFS) partition: not supported";
        if (img->nparts == 1 && img->size <= 1802240)
            return "not an AmigaDOS disk: it boots its own code (a game or demo), lxa cannot run it";
        return "not an AmigaDOS partition";
    }
    if ((t & 0xff) > 5)
        return "long file name (DOS\\6/\\7) partition: not supported yet";
    return NULL;
}

/* ------------------------------------------------------------ volume */

static const uint8_t *vol_block(lxa_vol_t *v, uint32_t blk)
{
    if (blk >= v->part.num_blocks)
        return NULL;
    if (!read_at(v->img, v->part.offset + (uint64_t)blk * v->part.block_size, v->buf, v->part.block_size))
        return NULL;
    return v->buf;
}

#define L(b, i) be32((b) + 4 * (i))

/* a header block of the given secondary type(s), checksum valid */
static bool header_ok(lxa_vol_t *v, const uint8_t *b)
{
    return b && L(b, 0) == T_HEADER && block_sum(b, v->n) == 0;
}

static void fill_entry(lxa_vol_t *v, const uint8_t *b, uint32_t blk, lxa_entry_t *e)
{
    uint32_t bs = v->part.block_size, n = v->n;
    memset(e, 0, sizeof(*e));
    bstr(b + bs - 80, 31, e->name, sizeof(e->name));
    e->type = (int32_t)L(b, n - 1);
    e->block = blk;
    e->size = L(b, n - 47);
    e->protect = L(b, n - 48);
    bstr(b + bs - 184, 80, e->comment, sizeof(e->comment));
    e->days = L(b, n - 23);
    e->mins = L(b, n - 22);
    e->ticks = L(b, n - 21);
    if (e->type == LXA_ST_SOFTLINK) {
        size_t max = bs - 224;
        if (max >= sizeof(e->link))
            max = sizeof(e->link) - 1;
        memcpy(e->link, b + 24, max);
        e->link[max] = 0;
    }
    if (e->type == LXA_ST_ROOT) {
        e->size = 0;
        e->protect = 0;
        e->days = L(b, n - 23);     /* the root's date: last change */
    }
}

/* a hard link: the entry keeps its own name and takes the target's type,
 * size and contents */
static void resolve_link(lxa_vol_t *v, lxa_entry_t *e)
{
    for (int guard = 0; guard < 16 && (e->type == LXA_ST_LINKFILE || e->type == LXA_ST_LINKDIR); guard++) {
        const uint8_t *b = vol_block(v, e->block);
        if (!header_ok(v, b))
            return;
        uint32_t real = L(b, v->n - 11);
        b = vol_block(v, real);
        if (!header_ok(v, b))
            return;
        lxa_entry_t t;
        fill_entry(v, b, real, &t);
        e->type = t.type;
        e->size = t.size;
        e->block = real;
    }
}

lxa_vol_t *lxa_vol_open(lxa_image_t *img, int part, char *err, size_t errlen)
{
    const char *why = lxa_part_unsupported(img, part);
    if (why) {
        seterr(err, errlen, "%s", why);
        return NULL;
    }
    lxa_vol_t *v = calloc(1, sizeof(*v));
    if (!v)
        return NULL;
    v->img = img;
    v->part = img->parts[part];
    v->buf = malloc(v->part.block_size);
    if (!v->buf) {
        free(v);
        return NULL;
    }
    v->n = v->part.block_size / 4;
    v->ht = v->n - 56;

    uint8_t boot[12];
    read_at(img, v->part.offset, boot, sizeof(boot));
    uint32_t t = be32(boot);
    v->part.dostype = t;
    v->ffs = t & 1;
    v->intl = (t & 0xff) >= 2;

    /* the root block lies in the middle of the partition; the boot block's
     * pointer is a hint for hardfiles whose geometry was rounded */
    uint32_t cand[3] = {
        (v->part.num_blocks - 1 + v->part.reserved) / 2,
        be32(boot + 8),
        ((v->part.num_blocks & ~31u) - 1 + v->part.reserved) / 2,
    };
    for (int i = 0; i < 3 && !v->root; i++) {
        const uint8_t *b = vol_block(v, cand[i]);
        if (header_ok(v, b) && (int32_t)L(b, v->n - 1) == LXA_ST_ROOT) {
            v->root = cand[i];
            bstr(b + v->part.block_size - 80, 31, v->name, sizeof(v->name));
        }
    }
    if (!v->root) {
        seterr(err, errlen, "%s", "root block not found (damaged or unknown file system)");
        lxa_vol_close(v);
        return NULL;
    }
    return v;
}

void lxa_vol_close(lxa_vol_t *v)
{
    if (!v)
        return;
    free(v->buf);
    free(v);
}

const char *lxa_vol_name(const lxa_vol_t *v)
{
    return v->name;
}

bool lxa_vol_root(lxa_vol_t *v, lxa_entry_t *out)
{
    const uint8_t *b = vol_block(v, v->root);
    if (!header_ok(v, b))
        return false;
    fill_entry(v, b, v->root, out);
    return true;
}

int lxa_vol_dir(lxa_vol_t *v, const lxa_entry_t *dir, lxa_dir_cb cb, void *ud)
{
    uint32_t *table, ht = v->ht;
    const uint8_t *b = vol_block(v, dir->block);
    int rc = 0;

    if (!header_ok(v, b) || (dir->type != LXA_ST_ROOT && dir->type != LXA_ST_USERDIR))
        return -1;
    table = malloc(ht * sizeof(uint32_t));
    if (!table)
        return -1;
    for (uint32_t i = 0; i < ht; i++)
        table[i] = L(b, 6 + i);

    for (uint32_t i = 0; i < ht && rc == 0; i++) {
        uint32_t blk = table[i];
        for (uint32_t guard = 0; blk && guard < v->part.num_blocks; guard++) {
            b = vol_block(v, blk);
            if (!header_ok(v, b)) {
                rc = -1;
                break;
            }
            lxa_entry_t e;
            uint32_t next = L(b, v->n - 4);
            fill_entry(v, b, blk, &e);
            resolve_link(v, &e);
            if (cb(&e, ud)) {
                rc = 1;
                break;
            }
            blk = next;
        }
    }
    free(table);
    return rc < 0 ? -1 : 0;
}

/* the file system's name comparison: case-insensitive, Latin-1 letters
 * too in international mode */
static int fs_upper(lxa_vol_t *v, int c)
{
    c &= 0xff;
    if (c >= 'a' && c <= 'z')
        return c - 32;
    if (v->intl && c >= 0xe0 && c <= 0xfe && c != 0xf7)
        return c - 32;
    return c;
}

typedef struct {
    lxa_vol_t *v;
    const char *name;
    size_t len;
    lxa_entry_t *out;
    bool found;
} find_t;

static int find_cb(const lxa_entry_t *e, void *ud)
{
    find_t *f = ud;
    size_t i;
    if (strlen(e->name) != f->len)
        return 0;
    for (i = 0; i < f->len; i++)
        if (fs_upper(f->v, e->name[i]) != fs_upper(f->v, f->name[i]))
            return 0;
    *f->out = *e;
    f->found = true;
    return 1;
}

bool lxa_vol_lookup(lxa_vol_t *v, const char *path, lxa_entry_t *out)
{
    lxa_entry_t cur;
    if (!lxa_vol_root(v, &cur))
        return false;
    while (*path) {
        while (*path == '/')
            path++;
        size_t len = strcspn(path, "/");
        if (!len)
            break;
        if (cur.type != LXA_ST_ROOT && cur.type != LXA_ST_USERDIR)
            return false;
        lxa_entry_t next;
        find_t f = { v, path, len, &next, false };
        lxa_vol_dir(v, &cur, find_cb, &f);
        if (!f.found)
            return false;
        cur = next;
        path += len;
    }
    *out = cur;
    return true;
}

int lxa_vol_read(lxa_vol_t *v, const lxa_entry_t *file, lxa_data_cb sink, void *ud)
{
    uint32_t bs = v->part.block_size, n = v->n, ht = v->ht;
    uint32_t left = file->size, hdr = file->block;
    uint32_t *ptrs;
    uint8_t *data;
    int rc = 0;

    if (file->type != LXA_ST_FILE)
        return -1;
    ptrs = malloc(ht * sizeof(uint32_t));
    data = malloc(bs);
    if (!ptrs || !data) {
        free(ptrs);
        free(data);
        return -1;
    }
    /* the header and its extension blocks each list up to ht data blocks,
     * the first one in the last slot */
    for (uint32_t guard = 0; left && hdr && guard < v->part.num_blocks && rc == 0; guard++) {
        const uint8_t *b = vol_block(v, hdr);
        if (!b || (L(b, 0) != T_HEADER && L(b, 0) != T_LIST) || block_sum(b, n) != 0) {
            rc = -1;
            break;
        }
        uint32_t count = L(b, 2), ext = L(b, n - 2);
        if (count > ht)
            count = ht;
        for (uint32_t i = 0; i < count; i++)
            ptrs[i] = L(b, 6 + ht - 1 - i);
        for (uint32_t i = 0; i < count && left && rc == 0; i++) {
            const uint8_t *d = vol_block(v, ptrs[i]);
            const uint8_t *p;
            uint32_t len;
            if (!d) {
                rc = -1;
                break;
            }
            if (v->ffs) {
                p = d;
                len = left < bs ? left : bs;
            } else {
                if (L(d, 0) != T_DATA) {
                    rc = -1;
                    break;
                }
                p = d + 24;
                len = L(d, 3);
                if (len > bs - 24)
                    len = bs - 24;
                if (len > left)
                    len = left;
            }
            memcpy(data, p, len);
            if (sink(data, len, ud))
                rc = 1;
            left -= len;
        }
        hdr = ext;
    }
    free(ptrs);
    free(data);
    if (rc == 0 && left)
        rc = -1;
    return rc < 0 ? -1 : 0;
}

long long lxa_amiga_date_to_unix(uint32_t days, uint32_t mins, uint32_t ticks)
{
    struct tm t;
    memset(&t, 0, sizeof(t));
    t.tm_year = 78;
    t.tm_mday = 1 + (int)days;
    t.tm_min = (int)mins;
    t.tm_sec = (int)(ticks / 50);
    t.tm_isdst = -1;
    return (long long)mktime(&t);
}
