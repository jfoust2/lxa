#ifndef LXA_IMAGE_H
#define LXA_IMAGE_H
/*
 * lxa_image - read-only access to Amiga disk images (Phase 262).
 *
 * ADF floppy images, hard disk images with a Rigid Disk Block (RDB) and
 * single-partition hardfiles without one.  The filesystem layer reads the
 * original (OFS) and fast (FFS) file systems with or without
 * international mode and directory caches (DOS\0 - DOS\5).
 *
 * The layouts follow the AmigaDOS documentation (RKRM Devices "Rigid Disk
 * Block", AmigaDOS Manual "Filing system"); the code is lxa's own.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct lxa_image lxa_image_t;
typedef struct lxa_vol lxa_vol_t;

typedef struct {
    char     name[32];      /* drive name from the RDB ("DH0"), "DF0" for a floppy */
    uint32_t dostype;       /* 0x444F5300 = DOS\0 ... */
    uint64_t offset;        /* byte offset of the partition in the image */
    uint32_t block_size;    /* bytes per filesystem block */
    uint32_t num_blocks;    /* filesystem blocks, reserved ones included */
    uint32_t reserved;      /* boot blocks at the start */
    int32_t  bootpri;
} lxa_part_t;

/* entry types (dos/dosextens.h ST_*) */
#define LXA_ST_ROOT      1
#define LXA_ST_USERDIR   2
#define LXA_ST_SOFTLINK  3
#define LXA_ST_LINKDIR   4
#define LXA_ST_FILE     (-3)
#define LXA_ST_LINKFILE (-4)

typedef struct {
    char     name[108];     /* Latin-1, as on the disk */
    char     comment[80];
    int32_t  type;          /* LXA_ST_*: a hard link's type is its target's */
    uint32_t size;
    uint32_t protect;       /* FIBF_* bits, as on the disk */
    uint32_t days, mins, ticks;
    uint32_t block;         /* header block (of the target for hard links) */
    char     link[256];     /* soft link: the path it points to */
} lxa_entry_t;

/* image */
lxa_image_t *lxa_image_open(const char *path, char *err, size_t errlen);
void lxa_image_close(lxa_image_t *img);
int lxa_image_part_count(const lxa_image_t *img);
const lxa_part_t *lxa_image_part(const lxa_image_t *img, int i);
/* "DOS\1" for 0x444F5301, other types as 4 printable characters */
const char *lxa_dostype_name(uint32_t dostype, char buf[16]);
/* why a partition cannot be read (NULL: it can) - e.g. a boot-block disk */
const char *lxa_part_unsupported(lxa_image_t *img, int part);

/* volume (the filesystem of one partition) */
lxa_vol_t *lxa_vol_open(lxa_image_t *img, int part, char *err, size_t errlen);
void lxa_vol_close(lxa_vol_t *vol);
const char *lxa_vol_name(const lxa_vol_t *vol);
bool lxa_vol_root(lxa_vol_t *vol, lxa_entry_t *out);

/* the entries of a directory, in hash table order; callback returns
 * non-zero to stop.  Returns -1 on a damaged directory, else 0. */
typedef int (*lxa_dir_cb)(const lxa_entry_t *e, void *ud);
int lxa_vol_dir(lxa_vol_t *vol, const lxa_entry_t *dir, lxa_dir_cb cb, void *ud);

/* path relative to the root ("c/Dir", "" = root), case-insensitive as on
 * AmigaDOS; soft links are not followed.  false: not found. */
bool lxa_vol_lookup(lxa_vol_t *vol, const char *path, lxa_entry_t *out);

/* the contents of a file, in pieces; sink returns non-zero to stop.
 * Returns -1 on a damaged file, else 0. */
typedef int (*lxa_data_cb)(const void *data, size_t len, void *ud);
int lxa_vol_read(lxa_vol_t *vol, const lxa_entry_t *file, lxa_data_cb sink, void *ud);

/* host time (UTC seconds) of an Amiga date, which is local time */
long long lxa_amiga_date_to_unix(uint32_t days, uint32_t mins, uint32_t ticks);

#endif
