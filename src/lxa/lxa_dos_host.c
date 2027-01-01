/*
 * lxa_dos_host.c - Host-side AmigaDOS filesystem bridge.
 *
 * Contains: timer, audio, lock/record-lock management, DOS filesystem
 * operations, trackdisk, console emulation, and notify.
 *
 * Phase 125: extracted from lxa.c.
 */

#define _GNU_SOURCE    /* statx() */
#include "lxa_internal.h"
#include "lxa_missing.h"
#include "lxa_hostpath.h"
#include "lxa_memory.h"
#include "lxa_vclock.h"

/* Forward declaration (definition near end of file) */
static int _linux_path_to_amiga(const char *linux_path, char *amiga_buf, size_t bufsize);

/* Private static data owned by lxa_dos_host.c */
lock_entry_t        g_locks[MAX_LOCKS];
record_lock_entry_t g_record_locks[MAX_RECORD_LOCKS];
timer_request_t     g_timer_queue[MAX_TIMER_REQUESTS];
notify_entry_t      g_notify_requests[MAX_NOTIFY_REQUESTS];

static uint64_t _timer_get_time_us(void)
{
    /* Phase 201: wall clock in real-time mode, virtual clock otherwise */
    return vclock_now_us();
}

/* Add a timer request to the queue.
 * The delay is specified as seconds + microseconds from NOW.
 */
bool _timer_add_request(uint32_t ioreq_ptr, uint32_t delay_secs, uint32_t delay_micros)
{
    /* Compute absolute wake time by adding delay to current host time */
    uint64_t now = _timer_get_time_us();
    uint64_t delay_us = (uint64_t)delay_secs * 1000000ULL + (uint64_t)delay_micros;
    uint64_t wake_time_us = now + delay_us;
    
    DPRINTF(LOG_DEBUG, "lxa: _timer_add_request: ioreq=0x%08x delay=%u.%06u now=%" PRIu64 " wake=%" PRIu64 "\n",
            ioreq_ptr, delay_secs, delay_micros, now, wake_time_us);
    
    for (int i = 0; i < MAX_TIMER_REQUESTS; i++) {
        if (!g_timer_queue[i].in_use) {
            g_timer_queue[i].in_use = true;
            g_timer_queue[i].expired = false;
            g_timer_queue[i].ioreq_ptr = ioreq_ptr;
            g_timer_queue[i].wake_time_us = wake_time_us;
            return true;
        }
    }
    
    DPRINTF(LOG_ERROR, "lxa: _timer_add_request: queue full!\n");
    return false;
}

/* Remove a timer request from the queue */
bool _timer_remove_request(uint32_t ioreq_ptr)
{
    DPRINTF(LOG_DEBUG, "lxa: _timer_remove_request: ioreq=0x%08x\n", ioreq_ptr);
    
    for (int i = 0; i < MAX_TIMER_REQUESTS; i++) {
        if (g_timer_queue[i].in_use && g_timer_queue[i].ioreq_ptr == ioreq_ptr) {
            g_timer_queue[i].in_use = false;
            return true;
        }
    }
    return false;
}

/* Check and mark expired timer requests - exported for lxa_api.c
 * This is called from the main emulation loop.
 * It only marks timers as expired - the actual ReplyMsg() is done from the
 * m68k side via the _timer_VBlankHook() function.
 */
int _timer_check_expired(void)
{
    uint64_t now = _timer_get_time_us();
    int expired_count = 0;
    
    for (int i = 0; i < MAX_TIMER_REQUESTS; i++) {
        if (g_timer_queue[i].in_use && !g_timer_queue[i].expired) {
            uint64_t wake_time = g_timer_queue[i].wake_time_us;
            DPRINTF(LOG_DEBUG, "lxa: _timer_check_expired: [%d] now=%" PRIu64 " wake=%" PRIu64 " diff=%lld\n", 
                    i, now, wake_time, (long long)(wake_time - now));
            
            if (wake_time <= now) {
                DPRINTF(LOG_DEBUG, "lxa: _timer_check_expired: ioreq=0x%08x marking as expired\n", 
                        g_timer_queue[i].ioreq_ptr);
            
                /* Mark as expired - it will be retrieved by EMU_CALL_TIMER_GET_EXPIRED */
                g_timer_queue[i].expired = true;
                expired_count++;
            }
        }
    }
    
    return expired_count;
}

/* Get the next expired timer request.
 * Returns the m68k IORequest pointer and marks the entry as no longer in use.
 * Returns 0 if no expired timers are available.
 */
uint32_t _timer_get_expired(void)
{
    for (int i = 0; i < MAX_TIMER_REQUESTS; i++) {
        if (g_timer_queue[i].in_use && g_timer_queue[i].expired) {
            uint32_t ioreq = g_timer_queue[i].ioreq_ptr;
            
            DPRINTF(LOG_DEBUG, "lxa: _timer_get_expired: returning ioreq=0x%08x\n", ioreq);
            
            /* Mark as no longer in use */
            g_timer_queue[i].in_use = false;
            g_timer_queue[i].expired = false;
            
            return ioreq;
        }
    }
    
    return 0;
}

/* Amiga DOS protection flag bits */
#define FIBF_DELETE     (1<<0)  /* File is deletable */
#define FIBF_EXECUTE    (1<<1)  /* File is executable */
#define FIBF_WRITE      (1<<2)  /* File is writeable */
#define FIBF_READ       (1<<3)  /* File is readable */
#define FIBF_ARCHIVE    (1<<4)  /* File has been archived */
#define FIBF_PURE       (1<<5)  /* Pure (re-entrant) */
#define FIBF_SCRIPT     (1<<6)  /* Script file */

/* Amiga DOS file types */
#define ST_ROOT         1
#define ST_USERDIR      2
#define ST_SOFTLINK     3
#define ST_LINKDIR      4
#define ST_FILE        -3
#define ST_LINKFILE    -4

/* Amiga lock modes */
#define ACCESS_READ    -2  /* SHARED_LOCK */
#define ACCESS_WRITE   -1  /* EXCLUSIVE_LOCK */

/* Amiga error codes */
#define ERROR_NO_FREE_STORE      103
#define ERROR_BAD_NUMBER         115
#define ERROR_REQUIRED_ARG_MISSING 116
#define ERROR_OBJECT_IN_USE      202
#define ERROR_OBJECT_EXISTS      203
#define ERROR_DIR_NOT_FOUND      204
#define ERROR_OBJECT_NOT_FOUND   205
#define ERROR_BAD_STREAM_NAME    206
#define ERROR_OBJECT_TOO_LARGE   207
#define ERROR_ACTION_NOT_KNOWN   209
#define ERROR_INVALID_LOCK       211
#define ERROR_OBJECT_WRONG_TYPE  212
#define ERROR_DISK_NOT_VALIDATED 213
#define ERROR_DISK_WRITE_PROTECTED 214
#define ERROR_RENAME_ACROSS_DEVICES 215
#define ERROR_DIRECTORY_NOT_EMPTY 216
#define ERROR_TOO_MANY_LEVELS    217
#define ERROR_DEVICE_NOT_MOUNTED 218
#define ERROR_SEEK_ERROR         219
#define ERROR_DISK_FULL          221
#define ERROR_DELETE_PROTECTED   222
#define ERROR_LINE_TOO_LONG      120
#define ERROR_WRITE_PROTECTED    223
#define ERROR_READ_PROTECTED     224
#define ERROR_NOT_A_DOS_DISK     225
#define ERROR_NO_MORE_ENTRIES    232
#define ERROR_RECORD_NOT_LOCKED  240
#define ERROR_LOCK_COLLISION     241
#define ERROR_LOCK_TIMEOUT       242
#define ERROR_BUFFER_OVERFLOW    303

#define DVP_DVP_PORT     0
#define DVP_DVP_LOCK     4
#define DVP_DVP_FLAGS    8
#define DVP_DVP_DEVNODE  12

#define DVPF_UNLOCK      (1UL << 0)
#define DVPF_ASSIGN      (1UL << 1)

#define NRF_SEND_MESSAGE 1
#define NRF_SEND_SIGNAL  2
#define NRF_NOTIFY_INITIAL 16

#define AMIGA_EPOCH_OFFSET 252460800

/*
 * Locks are BPTRs to struct FileLock (Phase 237c, probe dos/lockfields).
 * The ROM hands the host a table of MAX_LOCKS FileLocks in emulated memory
 * (EMU_CALL_DOS_LOCK_TABLES); the lock a program sees is the BPTR of the
 * entry of its slot, whose fl_Key (the object), fl_Access, fl_Task (the
 * file system port) and fl_Volume (a DLT_VOLUME node in the volume table,
 * named like the volume NameFromLock() reports) are filled in.  Programs
 * read them directly: Modula-2 programs take the volume name from
 * fl_Volume (Fish calendarfactory, AmigaPunt, Pennywise).  Locks made
 * before the tables exist keep their slot number as their value.
 */
#define LXA_FILELOCK_SIZE 20
#define LXA_MAX_VOLNODES  16
#define LXA_VOLNODE_SIZE  80        /* struct DosList (44) + BSTR name (36) */
static uint32_t g_lock_table68k, g_vol_table68k, g_fs_port68k;
static char g_volnode_names[LXA_MAX_VOLNODES][32];

static int _lock_index(uint32_t id)
{
    if (id < MAX_LOCKS)
        return (int)id;
    if (g_lock_table68k) {
        uint32_t a = id << 2;
        if (a >= g_lock_table68k && a < g_lock_table68k + MAX_LOCKS * LXA_FILELOCK_SIZE &&
            (a - g_lock_table68k) % LXA_FILELOCK_SIZE == 0)
            return (int)((a - g_lock_table68k) / LXA_FILELOCK_SIZE);
    }
    return -1;
}

/* the DLT_VOLUME node of a volume name (created on first use) */
uint32_t _dos_volume_node(const char *name)
{
    int i;
    if (!g_vol_table68k || !name || !*name)
        return 0;
    for (i = 0; i < LXA_MAX_VOLNODES; i++)
        if (g_volnode_names[i][0] && !strcasecmp(g_volnode_names[i], name))
            return g_vol_table68k + i * LXA_VOLNODE_SIZE;
    for (i = 0; i < LXA_MAX_VOLNODES; i++)
        if (!g_volnode_names[i][0]) {
            uint32_t n = g_vol_table68k + i * LXA_VOLNODE_SIZE, b = n + 44;
            size_t l = strlen(name);
            if (l > 30)
                l = 30;
            snprintf(g_volnode_names[i], sizeof(g_volnode_names[i]), "%.*s", (int)l, name);
            for (uint32_t k = 0; k < LXA_VOLNODE_SIZE; k += 4)
                m68k_write_memory_32(n + k, 0);
            m68k_write_memory_32(n + 4, 2);                 /* dol_Type = DLT_VOLUME */
            m68k_write_memory_32(n + 8, g_fs_port68k);      /* dol_Task */
            m68k_write_memory_32(n + 32, 0x444F5300);       /* dol_DiskType 'DOS\0' */
            m68k_write_memory_32(n + 40, b >> 2);           /* dol_Name */
            m68k_write_memory_8(b, (uint8_t)l);
            for (size_t k = 0; k < l; k++)
                m68k_write_memory_8(b + 1 + k, (uint8_t)name[k]);
            return n;
        }
    return 0;
}

/* the lock value of slot idx, its FileLock filled in */
static uint32_t _lock_export(int idx)
{
    uint32_t fl;
    struct stat st;
    char amiga[PATH_MAX];
    uint32_t vol = 0;

    if (idx <= 0 || !g_lock_table68k)
        return (uint32_t)idx;
    fl = g_lock_table68k + (uint32_t)idx * LXA_FILELOCK_SIZE;
    if (vfs_path_to_amiga(g_locks[idx].linux_path, amiga, sizeof(amiga))) {
        char *c = strchr(amiga, ':');
        if (c) {
            *c = 0;
            vol = _dos_volume_node(amiga);
        }
    }
    m68k_write_memory_32(fl + 0, 0);                                    /* fl_Link */
    m68k_write_memory_32(fl + 4, stat(g_locks[idx].linux_path, &st) == 0
                                 ? (uint32_t)(st.st_ino ? st.st_ino : 1) : (uint32_t)idx);   /* fl_Key */
    m68k_write_memory_32(fl + 8, (uint32_t)(g_locks[idx].access_mode == EXCLUSIVE_LOCK ? -1 : -2));
    m68k_write_memory_32(fl + 12, g_fs_port68k);                        /* fl_Task */
    m68k_write_memory_32(fl + 16, vol >> 2);                            /* fl_Volume */
    return fl >> 2;
}

void _dos_set_lock_tables(uint32_t locks68k, uint32_t vols68k, uint32_t port68k)
{
    g_lock_table68k = locks68k;
    g_vol_table68k = vols68k;
    g_fs_port68k = port68k;
    memset(g_volnode_names, 0, sizeof(g_volnode_names));
}

/* Allocate a new lock entry */
static int _lock_alloc(void)
{
    for (int i = 1; i < MAX_LOCKS; i++) {
        if (!g_locks[i].in_use) {
            memset(&g_locks[i], 0, sizeof(lock_entry_t));
            g_locks[i].in_use = true;
            g_locks[i].refcount = 1;
            return i;
        }
    }
    return 0; /* No free slot */
}

/* Free a lock entry */
/*
 * Directory scans (Examine/ExNext): one per lock and FileInfoBlock, as the
 * scan position lives in the FIB on AmigaOS.  A finished scan stays
 * finished until the next Examine() (AmigaOS 3.1, probe dos/exnextend:
 * Fred Fish DTree calls ExNext() once more after the end).
 */
#define MAX_EXSCANS 64
typedef struct {
    bool in_use;
    bool fresh;         /* Examine()d, no ExNext() yet */
    bool done;
    int lock;
    uint32_t fib;
    char **names;       /* the directory, read when the scan starts */
    int count, pos;
    uint32_t age;
} exscan_t;
static exscan_t g_exscans[MAX_EXSCANS];
static uint32_t g_exscan_age;

static void exscan_free_names(exscan_t *x)
{
    for (int i = 0; i < x->count; i++)
        free(x->names[i]);
    free(x->names);
    x->names = NULL;
    x->count = x->pos = 0;
}

static void exscan_close(exscan_t *x)
{
    exscan_free_names(x);
    memset(x, 0, sizeof(*x));
}

void lxa_exscan_reset(void)
{
    for (int i = 0; i < MAX_EXSCANS; i++)
        if (g_exscans[i].in_use)
            exscan_close(&g_exscans[i]);
    g_exscan_age = 0;
}

static void exscan_drop_lock(int lock)
{
    for (int i = 0; i < MAX_EXSCANS; i++)
        if (g_exscans[i].in_use && g_exscans[i].lock == lock)
            exscan_close(&g_exscans[i]);
}

static exscan_t *exscan_find(int lock, uint32_t fib)
{
    exscan_t *fresh = NULL;
    for (int i = 0; i < MAX_EXSCANS; i++) {
        exscan_t *x = &g_exscans[i];
        if (!x->in_use || x->lock != lock)
            continue;
        if (x->fib == fib)
            return x;
        if (x->fresh && !fresh)
            fresh = x;
    }
    if (fresh)              /* Examine() with one FIB, ExNext() with another */
        fresh->fib = fib;
    return fresh;
}

static bool is_uae_sidecar(const char *dir, const char *name);

/* creation time of a host file (Linux without statx btime: change time) */
static struct timespec host_birth_time(const char *path)
{
    struct timespec ts = { 0, 0 };
#if defined(_WIN32)
    struct stat st;
    if (stat(path, &st) == 0)
        ts = st.st_birthtim;
#elif defined(__APPLE__)
    struct stat st;
    if (stat(path, &st) == 0)
        ts = st.st_birthtimespec;
#else
#if defined(STATX_BTIME)
    struct statx sx;
    if (statx(AT_FDCWD, path, 0, STATX_BTIME, &sx) == 0 && (sx.stx_mask & STATX_BTIME)) {
        ts.tv_sec = sx.stx_btime.tv_sec;
        ts.tv_nsec = sx.stx_btime.tv_nsec;
        return ts;
    }
#endif
    struct stat st;
    if (stat(path, &st) == 0)
        ts = st.st_ctim;
#endif
    return ts;
}

typedef struct { char *name; struct timespec born; unsigned long made; } exscan_sort_t;

/* The files and drawers created last, in order: the host's creation times
 * are too coarse for that (several files within one clock tick), and
 * Windows gives a file made again under its old name the old time. */
#define MADE_RING 256
static struct { dev_t dev; ino_t ino; unsigned long seq; } g_made[MADE_RING];
static unsigned long g_made_seq;

static void _note_created(const char *path)
{
    struct stat st;

    if (stat(path, &st) == 0) {
        unsigned long seq = ++g_made_seq;

        g_made[seq % MADE_RING].dev = st.st_dev;
        g_made[seq % MADE_RING].ino = st.st_ino;
        g_made[seq % MADE_RING].seq = seq;
    }
}

/* its place in that order, 0: not among the last ones */
static unsigned long _created_order(const char *path)
{
    struct stat st;
    unsigned long best = 0;

    if (g_made_seq && stat(path, &st) == 0)
        for (int i = 0; i < MADE_RING; i++)
            if (g_made[i].seq > best && g_made[i].ino == st.st_ino && g_made[i].dev == st.st_dev)
                best = g_made[i].seq;
    return best;
}

/* AmigaOS 3.1's RAM disk lists a directory newest entry first
 * (probe dos/exall: an ExAll() buffer for three entries gets the last
 * three files created); equal times go by name */
static int exscan_newest_first(const void *a, const void *b)
{
    const exscan_sort_t *x = a, *y = b;
    if (x->made != y->made)
        return x->made < y->made ? 1 : -1;
    if (x->born.tv_sec != y->born.tv_sec)
        return x->born.tv_sec < y->born.tv_sec ? 1 : -1;
    if (x->born.tv_nsec != y->born.tv_nsec)
        return x->born.tv_nsec < y->born.tv_nsec ? 1 : -1;
    return strcmp(x->name, y->name);
}

/* fib_NumBlocks: ram-handler counts in 1 KB blocks and one for the entry,
 * 3.1 (probe rexx/support) */
static bool path_in_ram_disk(const char *path);
static uint32_t _fib_size(const char *path, const struct stat *st)
{
    return S_ISDIR(st->st_mode) && path_in_ram_disk(path) ? 0 : (uint32_t)st->st_size;
}

static uint32_t _fib_blocks(const char *path, const struct stat *st)
{
    if (path_in_ram_disk(path))
        return (S_ISDIR(st->st_mode) ? 0 : (uint32_t)(st->st_size / 1024)) + 1;
    return (uint32_t)((st->st_size + 511) / 512);
}

static bool path_below(const char *path, const char *dir)
{
    size_t n = dir ? strlen(dir) : 0;
    while (n > 1 && dir[n - 1] == '/')
        n--;
    return n && strncmp(path, dir, n) == 0 && (path[n] == '/' || path[n] == 0);
}

static bool path_in_ram_disk(const char *path)
{
    /* the path of an open file has its links resolved (/tmp is a link on
     * macOS): compare with the RAM disk's directory in both forms */
    static char given[PATH_MAX], real[PATH_MAX];
    const char *ram = vfs_get_drive_path("RAM");

    if (!ram)
        return false;
    if (strcmp(ram, given) != 0)
    {
        char *r = realpath(ram, NULL);

        snprintf(given, sizeof(given), "%s", ram);
        snprintf(real, sizeof(real), "%s", r ? r : ram);
        free(r);
    }
    return path_below(path, ram) || path_below(path, real);
}

/* the entries of the directory at path, in the order ExNext() returns them */
static void exscan_read(exscan_t *x, const char *path)
{
    DIR *dir = opendir(path);
    struct dirent *de;
    int cap = 0;

    x->names = NULL;
    x->count = x->pos = 0;
    if (!dir)
        return;
    while ((de = readdir(dir)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
            continue;
        if (is_uae_sidecar(path, de->d_name))
            continue;
        if (x->count == cap) {
            char **n = realloc(x->names, (cap ? cap * 2 : 32) * sizeof(char *));
            if (!n)
                break;
            x->names = n;
            cap = cap ? cap * 2 : 32;
        }
        x->names[x->count] = strdup(de->d_name);
        if (x->names[x->count])
            x->count++;
    }
    closedir(dir);

    if (x->count > 1 && path_in_ram_disk(path)) {
        exscan_sort_t *e = malloc(x->count * sizeof(*e));
        if (e) {
            char full[PATH_MAX];
            for (int i = 0; i < x->count; i++) {
                e[i].name = x->names[i];
                snprintf(full, sizeof(full), "%s/%s", path, x->names[i]);
                e[i].born = host_birth_time(full);
                e[i].made = _created_order(full);
            }
            qsort(e, x->count, sizeof(*e), exscan_newest_first);
            for (int i = 0; i < x->count; i++)
                x->names[i] = e[i].name;
            free(e);
        }
    }
}

static exscan_t *exscan_new(int lock, uint32_t fib, const char *path)
{
    exscan_t *x = NULL;
    for (int i = 0; i < MAX_EXSCANS && !x; i++)
        if (!g_exscans[i].in_use)
            x = &g_exscans[i];
    if (!x) {               /* all taken: the oldest goes */
        x = &g_exscans[0];
        for (int i = 1; i < MAX_EXSCANS; i++)
            if (g_exscans[i].age < x->age)
                x = &g_exscans[i];
        exscan_close(x);
    }
    x->in_use = true;
    x->fresh = true;
    x->lock = lock;
    x->fib = fib;
    exscan_read(x, path);
    x->age = ++g_exscan_age;
    return x;
}

static void _lock_free(int lock_id)
{
    lock_id = _lock_index((uint32_t)lock_id);
    if (lock_id <= 0 || lock_id >= MAX_LOCKS) return;
    if (!g_locks[lock_id].in_use) return;
    
    if (g_locks[lock_id].dir) {
        closedir(g_locks[lock_id].dir);
        g_locks[lock_id].dir = NULL;
    }
    exscan_drop_lock(lock_id);
    g_locks[lock_id].in_use = false;
}

/* Get lock entry */
static lock_entry_t *_lock_get(int lock_id)
{
    lock_id = _lock_index((uint32_t)lock_id);
    if (lock_id <= 0 || lock_id >= MAX_LOCKS) return NULL;
    if (!g_locks[lock_id].in_use) return NULL;
    return &g_locks[lock_id];
}

static uint64_t _record_lock_end(uint64_t offset, uint64_t length)
{
    if (length > UINT64_MAX - offset)
    {
        return UINT64_MAX;
    }

    return offset + length;
}

static bool _record_locks_overlap(uint64_t offset_a, uint64_t length_a,
                                  uint64_t offset_b, uint64_t length_b)
{
    uint64_t end_a;
    uint64_t end_b;

    if (length_a == 0 || length_b == 0)
    {
        return false;
    }

    end_a = _record_lock_end(offset_a, length_a);
    end_b = _record_lock_end(offset_b, length_b);

    return offset_a < end_b && offset_b < end_a;
}

static int _record_lock_alloc(void)
{
    for (int i = 0; i < MAX_RECORD_LOCKS; i++)
    {
        if (!g_record_locks[i].in_use)
        {
            memset(&g_record_locks[i], 0, sizeof(g_record_locks[i]));
            g_record_locks[i].in_use = true;
            return i;
        }
    }

    return -1;
}

static int _record_lock_find_conflict(dev_t dev, ino_t ino, uint32_t owner_fd,
                                      uint64_t offset, uint64_t length, bool exclusive)
{
    for (int i = 0; i < MAX_RECORD_LOCKS; i++)
    {
        record_lock_entry_t *entry = &g_record_locks[i];

        if (!entry->in_use)
        {
            continue;
        }

        if (entry->dev != dev || entry->ino != ino)
        {
            continue;
        }

        if (entry->owner_fd == owner_fd)
        {
            continue;
        }

        if (!_record_locks_overlap(entry->offset, entry->length, offset, length))
        {
            continue;
        }

        if (entry->exclusive || exclusive)
        {
            return i;
        }
    }

    return -1;
}

static bool _record_lock_add(dev_t dev, ino_t ino, uint32_t owner_fd,
                             uint64_t offset, uint64_t length, bool exclusive)
{
    int slot = _record_lock_alloc();

    if (slot < 0)
    {
        return false;
    }

    g_record_locks[slot].dev = dev;
    g_record_locks[slot].ino = ino;
    g_record_locks[slot].owner_fd = owner_fd;
    g_record_locks[slot].offset = offset;
    g_record_locks[slot].length = length;
    g_record_locks[slot].exclusive = exclusive;

    return true;
}

static bool _record_lock_remove(dev_t dev, ino_t ino, uint32_t owner_fd,
                                 uint64_t offset, uint64_t length)
{
    for (int i = 0; i < MAX_RECORD_LOCKS; i++)
    {
        record_lock_entry_t *entry = &g_record_locks[i];

        if (!entry->in_use)
        {
            continue;
        }

        if (entry->dev != dev || entry->ino != ino)
        {
            continue;
        }

        if (entry->owner_fd != owner_fd)
        {
            continue;
        }

        if (entry->offset != offset || entry->length != length)
        {
            continue;
        }

        entry->in_use = false;
        return true;
    }

    return false;
}

/*
 * AmigaDOS lock semantics: an exclusive (ACCESS_WRITE) lock conflicts with
 * every other lock on the same object, shared locks coexist.  Returns true
 * when a new lock of 'mode' on (dev, ino) would collide (ERROR_OBJECT_IN_USE).
 */
/*
 * Open regular files take part in the same scheme (verified on AmigaOS 3.1):
 * MODE_NEWFILE holds an exclusive lock, MODE_OLDFILE/MODE_READWRITE and
 * OpenFromLock() of a shared lock hold a shared one.
 */
#define MAX_OPEN_FILES 256

typedef struct
{
    bool     in_use;
    int fd;
    dev_t    dev;
    ino_t    ino;
    bool     exclusive;
    bool     read_protected;    /* Read() fails (not on the RAM disk) */
    bool     created;           /* made or emptied by this handle */
    bool     modified;          /* written to */
} open_file_entry_t;

static open_file_entry_t g_open_files[MAX_OPEN_FILES];
static int g_read_protected_files;
static uint32_t _amiga_protection_fd(int fd, mode_t mode);
static uint32_t _amiga_protection_path(const char *path, mode_t mode);
static int _get_path_from_fd(int fd, char *buf, size_t bufsize);
static bool path_in_ram_disk(const char *path);

/* Opens an existing file for reading and writing, or for reading only when it
 * is protected from writing (by its Amiga bit, whatever the host's user may
 * do; not on the RAM disk) or the host refuses. */
static int _open_existing(const char *path)
{
    struct stat st;
    int fd;

    if (stat(path, &st) == 0 && S_ISREG(st.st_mode) &&
        (_amiga_protection_path(path, st.st_mode) & FIBF_WRITE) && !path_in_ram_disk(path))
        return open(path, O_RDONLY);
    fd = open(path, O_RDWR);
    if (fd < 0 && (errno == EACCES || errno == EROFS || errno == ETXTBSY || errno == EISDIR || errno == EPERM))
        fd = open(path, O_RDONLY);
    return fd;
}

/* is the file behind fd on the RAM disk?  ram-handler ignores the read and
 * write protection bits and has its own SetFileSize() (probe dos/fhlocks) */
static bool _fd_in_ram_disk(int fd)
{
    char path[PATH_MAX];

    return _get_path_from_fd(fd, path, sizeof(path)) && path_in_ram_disk(path);
}

/*
 * StartNotify(): lxa's own changes to files raise the notifications, at the
 * moments ram-handler and FastFileSystem do (AmigaOS 3.1, probe dos/notify).
 * They queue here for the ROM's VBlank hook; bit 0 of an entry says that the
 * file is not on the RAM disk.
 */
#define MAX_NOTIFY_QUEUE 128
static uint32_t g_notify_queue[MAX_NOTIFY_QUEUE];
static int g_notify_head, g_notify_count;
static int g_notify_active;         /* requests in use */
static void _notify_snapshot(notify_entry_t *entry);

/* do two paths name the same object?  It need not exist any more; one of them
 * may have its links resolved */
static bool _same_object(const char *a, size_t alen, const char *b, size_t blen)
{
    char dir[PATH_MAX];
    struct stat sa, sb;
    size_t i = alen, k = blen;

    if (alen == blen && !strncasecmp(a, b, alen))
        return true;
    while (i > 0 && a[i - 1] != '/')
        i--;
    while (k > 0 && b[k - 1] != '/')
        k--;
    if (!i || !k || i >= sizeof(dir) || k >= sizeof(dir) || alen - i != blen - k ||
        strncasecmp(a + i, b + k, alen - i))
        return false;
    snprintf(dir, sizeof(dir), "%.*s", (int)(i > 1 ? i - 1 : i), a);
    if (stat(dir, &sa))
        return false;
    snprintf(dir, sizeof(dir), "%.*s", (int)(k > 1 ? k - 1 : k), b);
    return !stat(dir, &sb) && sa.st_dev == sb.st_dev && sa.st_ino == sb.st_ino;
}

/* the first len characters of path are the object of the request */
static void _notify_object(const char *path, size_t len)
{
    while (len > 1 && path[len - 1] == '/')
        len--;
    for (int i = 0; i < MAX_NOTIFY_REQUESTS; i++)
    {
        notify_entry_t *entry = &g_notify_requests[i];
        size_t n;

        if (!entry->in_use)
            continue;
        n = strlen(entry->linux_path);
        while (n > 1 && entry->linux_path[n - 1] == '/')
            n--;
        if (_same_object(entry->linux_path, n, path, len) && g_notify_count < MAX_NOTIFY_QUEUE)
            g_notify_queue[(g_notify_head + g_notify_count++) % MAX_NOTIFY_QUEUE] =
                entry->notify68k | (path_in_ram_disk(path) ? 0 : 1);
    }
}

static void _notify_file(const char *path)
{
    _notify_object(path, strlen(path));
}

static void _notify_parent(const char *path)
{
    const char *slash = strrchr(path, '/');

    if (slash)
        _notify_object(path, (size_t)(slash - path));
}

/* what lxa did itself is no change from outside (_notify_changed()) */
static void _notify_sync(void)
{
    for (int i = 0; g_notify_active && i < MAX_NOTIFY_REQUESTS; i++)
        if (g_notify_requests[i].in_use)
            _notify_snapshot(&g_notify_requests[i]);
}

/* An open file is known by its fh_Arg1 (the host descriptor), not by the
 * address of its FileHandle: programs send packets with only that value
 * (probe dos/pktfile). -1: not a file. */
static int _fd_of_handle(uint32_t fh68k)
{
    if (!fh68k || m68k_read_memory_32(fh68k + 32) != FILE_KIND_REGULAR)
        return -1;
    return (int)m68k_read_memory_32(fh68k + 36);
}

static void _open_file_register(int fd, bool exclusive)
{
    struct stat st;

    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode))
        return;

    for (int i = 0; i < MAX_OPEN_FILES; i++)
    {
        if (!g_open_files[i].in_use)
        {
            g_open_files[i].in_use = true;
            g_open_files[i].fd = fd;
            g_open_files[i].dev = st.st_dev;
            g_open_files[i].ino = st.st_ino;
            g_open_files[i].exclusive = exclusive;
            g_open_files[i].created = g_open_files[i].modified = false;
            g_open_files[i].read_protected =
                (_amiga_protection_fd(fd, st.st_mode) & FIBF_READ) && !_fd_in_ram_disk(fd);
            g_read_protected_files += g_open_files[i].read_protected;
            return;
        }
    }
}

static open_file_entry_t *_open_file_find(uint32_t fh68k)
{
    int fd = _fd_of_handle(fh68k);

    for (int i = 0; i < MAX_OPEN_FILES; i++)
    {
        if (fd >= 0 && g_open_files[i].in_use && g_open_files[i].fd == fd)
            return &g_open_files[i];
    }
    return NULL;
}

static void _open_file_unregister(uint32_t fh68k)
{
    open_file_entry_t *entry = _open_file_find(fh68k);

    if (entry)
    {
        entry->in_use = false;
        g_read_protected_files -= entry->read_protected;
    }
}

/* true when an access of the given kind to (dev, ino) collides with an
 * existing lock or open file; skip_lock / skip_fh exclude the object
 * whose own mode is being changed */
static int _lock_index(uint32_t id);
static bool _object_in_use(dev_t dev, ino_t ino, bool exclusive, uint32_t skip_lock, uint32_t skip_fh)
{
    int skip_fd = _fd_of_handle(skip_fh);

    for (int i = 1; i < MAX_LOCKS; i++)
    {
        lock_entry_t *entry = &g_locks[i];
        struct stat st;

        if (!entry->in_use || (skip_lock && i == _lock_index(skip_lock)))
            continue;
        if (!exclusive && entry->access_mode != EXCLUSIVE_LOCK)
            continue;
        if (stat(entry->linux_path, &st) != 0)
            continue;
        if (st.st_dev == dev && st.st_ino == ino)
            return true;
    }

    for (int i = 0; i < MAX_OPEN_FILES; i++)
    {
        open_file_entry_t *entry = &g_open_files[i];

        if (!entry->in_use || entry->fd == skip_fd)
            continue;
        if (!exclusive && !entry->exclusive)
            continue;
        if (entry->dev == dev && entry->ino == ino)
            return true;
    }

    return false;
}

static bool _lock_collides(dev_t dev, ino_t ino, int32_t mode)
{
    return _object_in_use(dev, ino, mode == EXCLUSIVE_LOCK, 0, 0);
}

static bool _dos_lock_info_from_fh(uint32_t fh68k, dev_t *dev_out, ino_t *ino_out)
{
    int fd;
    int kind;
    struct stat st;

    if (fh68k == 0 || !dev_out || !ino_out)
    {
        return false;
    }

    kind = m68k_read_memory_32(fh68k + 32);
    fd = m68k_read_memory_32(fh68k + 36);

    if (kind != FILE_KIND_REGULAR)
    {
        return false;
    }

    if (fstat(fd, &st) != 0)
    {
        return false;
    }

    *dev_out = st.st_dev;
    *ino_out = st.st_ino;
    return true;
}

bool _dos_change_mode(uint32_t type, uint32_t object, int32_t new_mode, uint32_t err68k)
{
    dev_t dev;
    ino_t ino;
    lock_entry_t *lock;
    uint32_t fh68k;
    uint32_t lock_id;
    uint32_t err = 0;

    DPRINTF(LOG_DEBUG,
            "lxa: _dos_change_mode(): type=%u object=0x%08x new_mode=%d err=0x%08x\n",
            type, object, new_mode, err68k);

    if (type != CHANGE_LOCK && type != CHANGE_FH)
    {
        err = ERROR_BAD_NUMBER;
        goto fail;
    }

    /* a file handle's mode may be one of Open()'s (probe dos/pktfile) */
    if (type == CHANGE_FH && (new_mode == MODE_OLDFILE || new_mode == MODE_READWRITE))
        new_mode = SHARED_LOCK;
    else if (type == CHANGE_FH && new_mode == MODE_NEWFILE)
        new_mode = EXCLUSIVE_LOCK;

    if (new_mode != SHARED_LOCK && new_mode != EXCLUSIVE_LOCK)
    {
        err = ERROR_BAD_NUMBER;
        goto fail;
    }

    if (type == CHANGE_FH)
    {
        fh68k = object << 2;
        if (!_dos_lock_info_from_fh(fh68k, &dev, &ino))
        {
            err = ERROR_OBJECT_WRONG_TYPE;
            goto fail;
        }
    }
    else
    {
        lock_id = object;
        lock = _lock_get(lock_id);
        if (!lock)
        {
            err = ERROR_INVALID_LOCK;
            goto fail;
        }

        {
            struct stat st;
            if (stat(lock->linux_path, &st) != 0)
            {
                err = errno2Amiga();
                goto fail;
            }
            dev = st.st_dev;
            ino = st.st_ino;
        }
    }

    /* ram-handler accepts any mode for a file handle and changes nothing
     * (probe dos/fhlocks) */
    if (type == CHANGE_FH && _fd_in_ram_disk(m68k_read_memory_32(fh68k + 36)))
    {
        if (err68k)
            m68k_write_memory_32(err68k, 0);
        return true;
    }

    if (new_mode == EXCLUSIVE_LOCK &&
        _object_in_use(dev, ino, true,
                       type == CHANGE_LOCK ? object : 0,
                       type == CHANGE_FH ? fh68k : 0))
    {
        err = ERROR_OBJECT_IN_USE;
        goto fail;
    }

    if (type == CHANGE_FH)
    {
        open_file_entry_t *entry = _open_file_find(fh68k);

        if (entry)
            entry->exclusive = (new_mode == EXCLUSIVE_LOCK);
        DPRINTF(LOG_DEBUG, "lxa: _dos_change_mode(): fh change accepted\n");
    }
    else
    {
        lock = _lock_get(object);
        if (!lock)
        {
            err = ERROR_INVALID_LOCK;
            goto fail;
        }

        lock->access_mode = new_mode;
        if (_lock_index(object) > 0 && object >= MAX_LOCKS)
            m68k_write_memory_32((object << 2) + 8, (uint32_t)(new_mode == EXCLUSIVE_LOCK ? -1 : -2));
        DPRINTF(LOG_DEBUG, "lxa: _dos_change_mode(): lock %u access now %d\n", object, new_mode);
    }

    if (err68k)
    {
        m68k_write_memory_32(err68k, 0);
    }

    return true;

fail:
    if (err68k)
    {
        m68k_write_memory_32(err68k, err);
    }

    DPRINTF(LOG_DEBUG, "lxa: _dos_change_mode(): fail err=%u\n", err);
    return false;
}

static void _record_lock_release_all(uint32_t owner_fd)
{
    for (int i = 0; i < MAX_RECORD_LOCKS; i++)
    {
        if (g_record_locks[i].in_use && g_record_locks[i].owner_fd == owner_fd)
        {
            g_record_locks[i].in_use = false;
        }
    }
}

/*
 * Check if a List is empty by examining its lh_Head pointer.
 * An empty List has lh_Head pointing to &lh_Tail (list_addr + 4).
 * A non-empty List has lh_Head pointing to the first Node, whose
 * ln_Succ is not NULL.
 */
bool is_list_empty(uint32_t list_addr)
{
    uint32_t lh_Head = m68k_read_memory_32(list_addr);      // lh_Head at offset 0
    uint32_t lh_Tail_addr = list_addr + 4;                  // &lh_Tail is at offset 4
    return lh_Head == lh_Tail_addr;
}

/*
 * Check if there are other tasks running besides the current one.
 * Returns true if there are tasks in TaskReady or TaskWait.
 */
/* Tasks held by exec's default trap handler (Software Failure) are dead:
 * they never run again and must not keep the emulation alive. */
#define MAX_HELD_TASKS 32
static uint32_t g_held_tasks[MAX_HELD_TASKS];
static int g_num_held_tasks;

void lxa_note_held_task(uint32_t task)
{
    if (task && g_num_held_tasks < MAX_HELD_TASKS)
        g_held_tasks[g_num_held_tasks++] = task;
}

void lxa_reset_held_tasks(void)
{
    g_num_held_tasks = 0;
}

static bool is_held(uint32_t task)
{
    for (int i = 0; i < g_num_held_tasks; i++)
        if (g_held_tasks[i] == task)
            return true;
    return false;
}

/* true if the list holds a task that is not held */
static bool list_has_live_task(uint32_t list)
{
    int guard = 0;
    for (uint32_t n = m68k_read_memory_32(list); n && m68k_read_memory_32(n) && guard < 1024;
         n = m68k_read_memory_32(n), guard++)
        if (!is_held(n))
            return true;
    return false;
}

bool other_tasks_running(void)
{
    uint32_t sysbase = m68k_read_memory_32(4);  // SysBase at address 4
    
    bool ready_empty = !list_has_live_task(sysbase + EXECBASE_TASKREADY);
    bool wait_empty = !list_has_live_task(sysbase + EXECBASE_TASKWAIT);
    
    DPRINTF(LOG_DEBUG, "*** other_tasks_running: sysbase=0x%08x, TaskReady empty=%d, TaskWait empty=%d\n",
            sysbase, ready_empty, wait_empty);
    
    if (!ready_empty)
        return true;
    if (!wait_empty)
        return true;
    
    return false;
}


char *_mgetstr (uint32_t address)
{
    uint8_t *p = lxa_ram_ptr(address, 1);

    if (p)
        return (char *) p;
    if ((address >= ROM_START) && (address <= ROM_END))
        return (char *) &g_rom[address - ROM_START];
    return NULL;
}

/* set by _dos_path2linux() when the path names a device/assign the VFS
 * does not know: the host operation then fails and errno2Amiga() reports
 * ERROR_DEVICE_NOT_MOUNTED, as AmigaOS does */
static bool g_path_unknown_device = false;

/* a path whose device, volume or assign name lxa does not know goes to
 * the log of missing things (lxa_missing.c): an install folder lacks it */
static void _dos_note_unknown_device (const char *amiga_path)
{
    static const char *const handlers[] = { "NIL", "CON", "RAW", "PIPE", "PRT", "PAR", "SER",
                                            "AUX", "SPEAK", "PROGDIR", "CONSOLE", "*", NULL };
    const char *colon = strchr (amiga_path, ':');
    char dev[64];
    size_t dlen;
    int i;

    if (!colon || colon == amiga_path)
        return;
    dlen = (size_t)(colon - amiga_path);
    if (dlen >= sizeof(dev))
        return;
    memcpy (dev, amiga_path, dlen);
    dev[dlen] = '\0';
    for (i = 0; handlers[i]; i++)
        if (!strcasecmp (dev, handlers[i]))
            return;
    if (vfs_get_drive_path (dev) || vfs_assign_exists (dev) || vfs_device_of_volume (dev))
        return;
    {
        uint32_t sysbase = m68k_read_memory_32 (4);
        uint32_t task = sysbase ? m68k_read_memory_32 (sysbase + EXECBASE_THISTASK) : 0;
        uint32_t tname = task ? m68k_read_memory_32 (task + 10) : 0;
        lxa_missing_record (LXA_MISSING_VOLUME, dev, 0, 0, tname ? _mgetstr (tname) : "");
    }
}

static void _dos_path2linux (const char *amiga_path, char *linux_path, int buf_len)
{
    g_path_unknown_device = false;

    // First try VFS resolution
    if (vfs_resolve_path (amiga_path, linux_path, buf_len))
    {
        DPRINTF (LOG_DEBUG, "lxa: _dos_path2linux: VFS resolved %s -> %s\n", amiga_path, linux_path);
        return;
    }
    _dos_note_unknown_device (amiga_path);
    
    // Fallback to legacy behavior for backward compatibility
    if (!strncasecmp (amiga_path, "NIL:", 4))
        snprintf (linux_path, buf_len, "/dev/null");
    else if (g_sysroot && !vfs_resolve_case_path (g_sysroot, amiga_path, linux_path, buf_len))
        snprintf (linux_path, buf_len, "%s/%s", g_sysroot, amiga_path);
    else if (!g_sysroot)
    {
        const char *colon = strchr (amiga_path, ':');

        if (colon && colon != amiga_path)
        {
            /* never touch the host's current directory: a known device or
             * assign maps below its own directory (the object just does
             * not exist), an unknown one fails like on AmigaOS */
            char dev[64];
            size_t dlen = (size_t)(colon - amiga_path);
            const char *base = NULL;

            if (dlen >= sizeof(dev))
                dlen = sizeof(dev) - 1;
            memcpy (dev, amiga_path, dlen);
            dev[dlen] = '\0';
            if (!vfs_assign_exists (dev) && vfs_device_of_volume (dev))
                snprintf (dev, sizeof(dev), "%s", vfs_device_of_volume (dev));   /* "System" -> SYS */

            base = vfs_get_drive_path (dev);
            if (!base && vfs_assign_exists (dev))
                base = vfs_assign_get_path (dev);
            if (!base && !strcasecmp (dev, "PROGDIR"))
                base = vfs_get_progdir ();

            if (base)
                snprintf (linux_path, buf_len, "%s/%s", base, colon + 1);
            else
            {
                g_path_unknown_device = true;
                linux_path[0] = '\0';
            }
        }
        else
            snprintf (linux_path, buf_len, "%s", amiga_path);
    }
    
    DPRINTF (LOG_DEBUG, "lxa: _dos_path2linux: legacy resolved %s -> %s\n", amiga_path, linux_path);
}

/* AmigaDOS error code of the last failed name-based host operation
 * (Lock, CreateDir, DeleteFile, Rename, ParentDir), read back by the ROM via
 * EMU_CALL_DOS_LASTERROR so IoErr() reports what the handler would. */
static uint32_t g_dos_last_error;

uint32_t _dos_last_error(void)
{
    return g_dos_last_error;
}

int errno2Amiga (void)
{
    if (g_path_unknown_device)
    {
        g_path_unknown_device = false;
        if (errno == ENOENT)
            return ERROR_DEVICE_NOT_MOUNTED;
    }

    switch (errno)
    {
        case 0:         return 0;
        case ENOENT:    return ERROR_OBJECT_NOT_FOUND;
        case ENOTDIR:   return ERROR_DIR_NOT_FOUND;
        case EEXIST:    return ERROR_OBJECT_EXISTS;
        case EACCES:    return ERROR_READ_PROTECTED;
        case EPERM:     return ERROR_READ_PROTECTED;
        case ENOMEM:    return ERROR_NO_FREE_STORE;
        case ENOSPC:    return ERROR_DISK_FULL;
        case EISDIR:    return ERROR_OBJECT_WRONG_TYPE;
        case ENOTEMPTY: return ERROR_DIRECTORY_NOT_EMPTY;
        case EXDEV:     return ERROR_RENAME_ACROSS_DEVICES;
        case ENAMETOOLONG: return ERROR_BAD_STREAM_NAME;
        case EFBIG:     return ERROR_OBJECT_TOO_LARGE;
        case EROFS:     return ERROR_DISK_WRITE_PROTECTED;
        case EMFILE:    /* fall through */
        case ENFILE:    return ERROR_NO_FREE_STORE;
        case EBUSY:     return ERROR_OBJECT_IN_USE;
        case ESPIPE:    return ERROR_SEEK_ERROR;
        case ELOOP:     return ERROR_TOO_MANY_LEVELS;
        default:
            DPRINTF (LOG_WARNING, "lxa: errno2Amiga: unmapped errno %d (%s)\n",
                     errno, strerror(errno));
            return ERROR_ACTION_NOT_KNOWN;
    }
}

void _dos_stdinout_fh (uint32_t fh68k, int is_input)
{
    DPRINTF (LOG_DEBUG, "lxa: _dos_stdinout_fh(): fh68k=0x%08x, is_input=%d\n", fh68k, is_input);
    m68k_write_memory_32 (fh68k+32, FILE_KIND_CONSOLE); // fh_Func3
    m68k_write_memory_32 (fh68k+36, is_input ? STDIN_FILENO : STDOUT_FILENO);     // fh_Args
}


/*
 * PRT: (Phase 237, probe dos/prt): AmigaOS 3.1 opens the printer handler
 * in every mode, the handle is interactive, and Lock("PRT:") fails with
 * ERROR_ACTION_NOT_KNOWN.  lxa has no printer: the data is discarded.
 */
static bool _is_printer_path(const char *amiga_path)
{
    return !strncasecmp(amiga_path, "PRT:", 4);
}

/* SER: and PAR: are files with nothing at the other end: what is written is
 * gone, reading finds the end.  Each can be open once; the handler refuses
 * everything else without an error code (probe dos/portfiles). */
static int _port_of_path(const char *amiga_path)
{
    return !strncasecmp(amiga_path, "SER:", 4) ? 2 : !strncasecmp(amiga_path, "PAR:", 4) ? 3 : 0;
}

#define MAX_DEVICE_FDS 1024
static uint8_t g_fd_interactive[MAX_DEVICE_FDS];

/*
 * The host file descriptor of an emulated file lives in fh_Args, where
 * programs and lxa's own ROM code see it (and leave it in registers).  So
 * that a run does not depend on what else the host process has open (a
 * GTest driver runs one emulator after another), files get descriptors
 * from LXA_FD_BASE up, and a new run closes those of the run before
 * (Phase 237e: SIGMAth2 behaved differently after another test).
 */
#define LXA_FD_BASE 600
#define LXA_FD_SPAN 400

static int lxa_fd_virtualize(int fd)
{
    int n;
    if (fd < 0 || fd >= LXA_FD_BASE)
        return fd;
    n = fcntl(fd, F_DUPFD_CLOEXEC, LXA_FD_BASE);
    if (n < 0)
        return fd;
    close(fd);
    return n;
}

void lxa_fd_reset(void)
{
    for (int fd = LXA_FD_BASE; fd < LXA_FD_BASE + LXA_FD_SPAN; fd++)
        if (fcntl(fd, F_GETFD) >= 0)
            close(fd);
    memset(g_fd_interactive, 0, sizeof(g_fd_interactive));
    /* the previous run's open files (exclusive opens, keyed by handle
     * addresses that the next run uses again) */
    memset(g_open_files, 0, sizeof(g_open_files));
    g_read_protected_files = 0;
    g_notify_active = g_notify_count = g_notify_head = 0;
}

bool _dos_fd_interactive(int fd)
{
    return fd >= 0 && fd < MAX_DEVICE_FDS && g_fd_interactive[fd];
}

int _dos_open (uint32_t path68k, uint32_t accessMode, uint32_t fh68k)
{
    char *amiga_path = _mgetstr(path68k);
    char lxpath[PATH_MAX];

    DPRINTF (LOG_DEBUG, "lxa: _dos_open(): amiga_path=%s\n", amiga_path);
    LPRINTF (LOG_INFO, "lxa: _dos_open(): amiga_path=%s\n", amiga_path);

    if (!strncasecmp (amiga_path, "CONSOLE:", 8) || (amiga_path[0]=='*'))
    {
        _dos_stdinout_fh (fh68k, 0);
    }
    else if (!strncasecmp (amiga_path, "CON:", 4) || !strncasecmp (amiga_path, "RAW:", 4))
    {
        /* CON:/RAW: window - mark as console, m68k side will handle the rest */
        /* We set FILE_KIND_CON to indicate this needs special handling */
        m68k_write_memory_32 (fh68k+32, FILE_KIND_CON);     // fh_Func3 = FILE_KIND_CON
        m68k_write_memory_32 (fh68k+36, 0);                 // fh_Args = 0 (will be set later)
        /* (RAW: is recognised by the m68k side; fh_Buf belongs to dos
         * buffering and must stay 0 here - a byte written into it made
         * every RAW: Open() corrupt memory) */
        DPRINTF (LOG_DEBUG, "lxa: _dos_open(): CON:/RAW: window, path=%s\n", amiga_path);
    }
    else if (_is_printer_path (amiga_path) || _port_of_path (amiga_path))
    {
        int port = _port_of_path (amiga_path);

        for (int i = 0; port && i < MAX_DEVICE_FDS; i++)
            if (g_fd_interactive[i] == port)
            {
                m68k_write_memory_32 (fh68k+40, 0);
                return 1;
            }

        int fd = lxa_fd_virtualize(open ("/dev/null", O_RDWR));
        if (fd < 0)
        {
            m68k_write_memory_32 (fh68k+40, ERROR_NO_FREE_STORE);
            return ERROR_NO_FREE_STORE;
        }
        if (fd < MAX_DEVICE_FDS)
            g_fd_interactive[fd] = port ? port : 1;
        m68k_write_memory_32 (fh68k+36, fd);                // fh_Args
        m68k_write_memory_32 (fh68k+32, FILE_KIND_REGULAR); // fh_Func3
        return 0;
    }
    else
    {
        // FIXME: amiga paths are case insensitive!
        _dos_path2linux (amiga_path, lxpath, PATH_MAX);
        DPRINTF (LOG_DEBUG, "lxa: _dos_open(): lxpath=%s\n", lxpath);

        int flags = 0;
        mode_t mode = 0644;

        switch (accessMode)
        {
            case MODE_NEWFILE:
                flags = O_CREAT | O_TRUNC | O_RDWR;
                break;
            case MODE_OLDFILE:
                /* MODE_OLDFILE opens an existing file for reading AND
                 * writing (RKRM; verified on AmigaOS 3.1).  Fall back to
                 * read-only when the host denies write access. */
                flags = O_RDWR;
                break;
            case MODE_READWRITE:
                flags = O_CREAT | O_RDWR;
                break;
            default:
                assert(FALSE);
        }

        {
            struct stat st;

            if (stat (lxpath, &st) == 0 && S_ISDIR (st.st_mode))
            {
                /* a directory cannot be opened as a file (AmigaOS 3.1,
                 * probe dos/fhlocks) */
                int derr = accessMode == MODE_NEWFILE ? ERROR_OBJECT_EXISTS : ERROR_OBJECT_WRONG_TYPE;
                size_t n = strlen (amiga_path);

                /* the root of a volume: ram-handler 210; FastFileSystem 203,
                 * the reference's shared folders 212 */
                if (accessMode == MODE_NEWFILE && n && amiga_path[n - 1] == ':')
                    derr = path_in_ram_disk (lxpath) ? 210 /* ERROR_INVALID_COMPONENT_NAME */ : ERROR_OBJECT_WRONG_TYPE;

                m68k_write_memory_32 (fh68k+40, derr);  // fh_Arg2
                return derr;
            }

            if (stat (lxpath, &st) == 0 && S_ISREG (st.st_mode) &&
                _object_in_use (st.st_dev, st.st_ino, accessMode == MODE_NEWFILE, 0, 0))
            {
                m68k_write_memory_32 (fh68k+40, ERROR_OBJECT_IN_USE);  // fh_Arg2
                return ERROR_OBJECT_IN_USE;
            }

            /* MODE_NEWFILE replaces the file: refused when it is protected
             * from deletion (AmigaOS 3.1, Tests/Probes/dos/locks) */
            if (accessMode == MODE_NEWFILE && stat (lxpath, &st) == 0 && S_ISREG (st.st_mode) &&
                (_amiga_protection_path (lxpath, st.st_mode) & FIBF_DELETE))
            {
                m68k_write_memory_32 (fh68k+40, ERROR_DELETE_PROTECTED);  // fh_Arg2
                return ERROR_DELETE_PROTECTED;
            }
            /* ... or, except on the RAM disk, from writing */
            if (accessMode == MODE_NEWFILE && stat (lxpath, &st) == 0 && S_ISREG (st.st_mode) &&
                (_amiga_protection_path (lxpath, st.st_mode) & FIBF_WRITE) && !path_in_ram_disk (lxpath))
            {
                m68k_write_memory_32 (fh68k+40, ERROR_WRITE_PROTECTED);  // fh_Arg2
                return ERROR_WRITE_PROTECTED;
            }
        }

        bool creates = accessMode != MODE_OLDFILE && access (lxpath, F_OK) != 0;
        bool is_new = accessMode == MODE_READWRITE && g_notify_active && creates;
        int fd = accessMode == MODE_OLDFILE ? _open_existing (lxpath) : open (lxpath, flags, mode);
        int err = errno;

        LPRINTF (LOG_DEBUG, "lxa: _dos_open(): open() result: fd=%d, err=%d\n", fd, err);

        if (fd >= 0)
        {
            if (creates && path_in_ram_disk (lxpath))
                _note_created (lxpath);
            fd = lxa_fd_virtualize(fd);
            m68k_write_memory_32 (fh68k+36, fd);                // fh_Args
            m68k_write_memory_32 (fh68k+32, FILE_KIND_REGULAR); // fh_Func3
            _open_file_register (fd, accessMode == MODE_NEWFILE);
            if (accessMode == MODE_NEWFILE || is_new)
            {
                open_file_entry_t *entry = _open_file_find (fh68k);
                bool ram = g_notify_active && path_in_ram_disk (lxpath);

                /* FastFileSystem says nothing about a file that
                 * MODE_READWRITE made until something is written */
                if (entry)
                    entry->created = accessMode == MODE_NEWFILE || ram;
                if (ram)
                    _notify_parent (lxpath);
                _notify_sync ();
            }
            return 0;  // Success
        }
        else
        {
            int amiga_err = errno2Amiga();
            m68k_write_memory_32 (fh68k+40, amiga_err);  // fh_Arg2 = error code
            return amiga_err;
        }
    }

    return 0;
}

bool g_console_stdin_detached = false;

/* Number of bytes of [addr, addr+len) that lie in emulated RAM (or ROM when
 * only reading): Read()/Write() buffers come from the emulated program and
 * must never make the host access memory outside g_ram/g_rom. */
static uint32_t _dos_buffer_span(uint32_t addr, uint32_t len, bool for_write_into)
{
    uint32_t avail = lxa_ram_avail(addr);

    if (avail)
        return len < avail ? len : avail;
    if (!for_write_into && addr >= ROM_START && addr <= ROM_END)
        return len < (uint32_t)(ROM_END - addr + 1) ? len : (uint32_t)(ROM_END - addr + 1);
    return 0;
}

int _dos_read (uint32_t fh68k, uint32_t buf68k, uint32_t len68k)
{
    DPRINTF (LOG_DEBUG, "lxa: _dos_read(): fh=0x%08x, buf68k=0x%08x, len68k=%d\n", fh68k, buf68k, len68k);

    int fd = m68k_read_memory_32 (fh68k+36);
    int kind = m68k_read_memory_32 (fh68k+32);
    DPRINTF (LOG_DEBUG, "                  -> fd = %d\n", fd);

    if ((int32_t)len68k < 0)
        len68k = 0;
    if (len68k && !(len68k = _dos_buffer_span(buf68k, len68k, true)))
    {
        m68k_write_memory_32 (fh68k + 40, ERROR_BAD_NUMBER);   /* fh_Arg2 */
        return -1;
    }
    void *buf = len68k ? _mgetstr (buf68k) : NULL;
    if (kind == FILE_KIND_CONSOLE && !lxa_host_console_input_empty())
    {
        uint8_t *dst = (uint8_t *)buf;
        uint32_t count = 0;

        while (count < len68k)
        {
            int ch = lxa_host_console_input_pop();

            if (ch < 0)
                break;

            dst[count++] = (uint8_t)ch;

            if (ch == '\r' || ch == '\n')
                break;
        }

        return (int)count;
    }

    /* liblxa (test drivers, pylxa) never reads the host's stdin: console
     * input comes only from the injection queue, and an empty queue reads
     * as end-of-file.  Otherwise a test would block on whatever stdin the
     * harness happened to inherit (a pipe under ctest). */
    if (kind == FILE_KIND_CONSOLE && g_console_stdin_detached)
        return 0;

    if (g_read_protected_files)
    {
        open_file_entry_t *entry = _open_file_find(fh68k);

        if (entry && entry->read_protected)
        {
            m68k_write_memory_32 (fh68k+40, ERROR_READ_PROTECTED); // fh_Arg2
            return -1;
        }
    }

    ssize_t l = read (fd, buf, len68k);

    if (l<0)
        m68k_write_memory_32 (fh68k+40, errno2Amiga()); // fh_Arg2
    DPRINTF(LOG_DEBUG, "lxa: _dos_read(): fd=%d len=%d result=%zd\n", fd, len68k, l);

    return l;
}

int _dos_seek (uint32_t fh68k, int32_t position, int32_t mode)
{
    /* dos.library Seek(): returns the position *before* the seek, or -1
     * with IoErr() ERROR_SEEK_ERROR for an invalid mode or a target outside
     * the file (seeking past the end is an error on AmigaOS, unlike lseek) */
    DPRINTF (LOG_DEBUG, "lxa: _dos_seek(): fh=0x%08x, position=0x%08x, mode=%d\n", fh68k, position, mode);

    int fd = m68k_read_memory_32 (fh68k+36);
    off_t old = lseek (fd, 0, SEEK_CUR);
    off_t base;
    struct stat st;

    if (old < 0)
    {
        m68k_write_memory_32 (fh68k+40, errno2Amiga()); // fh_Arg2
        return -1;
    }

    switch (mode)
    {
        case OFFSET_BEGINNING: base = 0; break;
        case OFFSET_CURRENT  : base = old; break;
        case OFFSET_END      :
            if (fstat (fd, &st) < 0)
            {
                m68k_write_memory_32 (fh68k+40, errno2Amiga());
                return -1;
            }
            base = st.st_size;
            break;
        default:
            m68k_write_memory_32 (fh68k+40, ERROR_SEEK_ERROR);
            return -1;
    }

    off_t target = base + position;
    if (target < 0 || (fstat (fd, &st) == 0 && S_ISREG (st.st_mode) && target > st.st_size))
    {
        m68k_write_memory_32 (fh68k+40, ERROR_SEEK_ERROR);
        return -1;
    }

    if (lseek (fd, target, SEEK_SET) < 0)
    {
        m68k_write_memory_32 (fh68k+40, errno2Amiga());
        return -1;
    }

    return old;
}

int _dos_setfilesize(uint32_t fh68k, int32_t offset, int32_t mode)
{
    int fd = m68k_read_memory_32(fh68k + 36);
    off_t base, old, old_size;
    off_t new_size;
    struct stat st;

    DPRINTF(LOG_DEBUG, "lxa: _dos_setfilesize(): fh=0x%08x, offset=%d, mode=%d\n",
            fh68k, offset, mode);

    old = lseek(fd, 0, SEEK_CUR);
    if (old < 0 || fstat(fd, &st) != 0)
    {
        m68k_write_memory_32(fh68k + 40, errno2Amiga());
        return -1;
    }
    old_size = st.st_size;
    bool ram = _fd_in_ram_disk(fd);

    /* FastFileSystem takes an unknown mode for OFFSET_CURRENT, ram-handler
     * refuses it (AmigaOS 3.1, probe dos/fhlocks) */
    if (mode == OFFSET_BEGINNING)
        base = 0;
    else if (mode == OFFSET_END)
        base = old_size;
    else if (mode == OFFSET_CURRENT || !ram)
        base = old;
    else
        base = -1;

    new_size = base + offset;
    if (base < 0 || new_size < 0)
    {
        m68k_write_memory_32(fh68k + 40, ERROR_SEEK_ERROR);
        return -1;
    }

    if (ftruncate(fd, new_size) != 0)
    {
        m68k_write_memory_32(fh68k + 40, errno2Amiga());
        return -1;
    }

    /* the position afterwards (AmigaOS 3.1, probe dos/fhlocks): ram-handler
     * goes to the end of a file it made longer, FastFileSystem to the end of
     * one it made shorter; a position behind the end always moves to it */
    if (ram && g_notify_active)
    {
        open_file_entry_t *entry = _open_file_find(fh68k);

        if (entry)
            entry->modified = true;     /* FastFileSystem does not notify */
    }
    if (old > new_size || (ram ? new_size > old_size : new_size < old_size))
        old = new_size;
    lseek(fd, old, SEEK_SET);

    return (int)new_size;
}

static int trackdisk_errno_to_td_error(void)
{
    switch (errno)
    {
        case 0:
            return 0;
        case ENOENT:
        case ENODEV:
            return TDERR_DISKCHANGED_HOST;
        case EROFS:
        case EACCES:
        case EPERM:
            return TDERR_WRITEPROT_HOST;
        case ENOMEM:
            return TDERR_NOMEM_HOST;
        case EINVAL:
            return TDERR_BADSECPREAMBLE_HOST;
        case EIO:
            return TDERR_NOTSPECIFIED_HOST;
        default:
            return TDERR_NOTSPECIFIED_HOST;
    }
}

static int trackdisk_unit_path(uint32_t unit, char *path, size_t path_size)
{
    char drive_name[8];
    const char *drive_path;
    struct stat st;
    DIR *dir;
    struct dirent *de;

    snprintf(drive_name, sizeof(drive_name), "DF%u", unit);
    drive_path = vfs_get_drive_path(drive_name);
    if (!drive_path)
        return TDERR_DISKCHANGED_HOST;

    if (stat(drive_path, &st) != 0)
        return trackdisk_errno_to_td_error();

    if (S_ISREG(st.st_mode))
    {
        strncpy(path, drive_path, path_size - 1);
        path[path_size - 1] = '\0';
        return 0;
    }

    if (!S_ISDIR(st.st_mode))
        return TDERR_DISKCHANGED_HOST;

    dir = opendir(drive_path);
    if (!dir)
        return trackdisk_errno_to_td_error();

    while ((de = readdir(dir)) != NULL)
    {
        size_t len = strlen(de->d_name);
        if (len >= 4 && strcasecmp(de->d_name + len - 4, ".adf") == 0)
        {
            snprintf(path, path_size, "%s/%s", drive_path, de->d_name);
            closedir(dir);
            return 0;
        }
    }

    closedir(dir);
    return TDERR_DISKCHANGED_HOST;
}

static int trackdisk_check_bounds(off_t file_size, uint32_t offset, uint32_t length)
{
    uint64_t end = (uint64_t)offset + (uint64_t)length;

    if (end > (uint64_t)file_size)
        return TDERR_TOOFEWSECS_HOST;

    return 0;
}

int _trackdisk_read(uint32_t unit, uint32_t data_ptr, uint32_t length, uint32_t offset, uint32_t is_ext)
{
    char path[PATH_MAX];
    int fd;
    struct stat st;
    uint32_t i;
    int error;
    (void)is_ext;

    error = trackdisk_unit_path(unit, path, sizeof(path));
    if (error != 0)
        return error;

    fd = open(path, O_RDONLY);
    if (fd < 0)
        return trackdisk_errno_to_td_error();

    if (fstat(fd, &st) != 0)
    {
        error = trackdisk_errno_to_td_error();
        close(fd);
        return error;
    }

    error = trackdisk_check_bounds(st.st_size, offset, length);
    if (error != 0)
    {
        close(fd);
        return error;
    }

    if (lseek(fd, (off_t)offset, SEEK_SET) < 0)
    {
        error = trackdisk_errno_to_td_error();
        close(fd);
        return error;
    }

    for (i = 0; i < length; i++)
    {
        unsigned char byte;
        ssize_t n = read(fd, &byte, 1);
        if (n != 1)
        {
            close(fd);
            return (n < 0) ? trackdisk_errno_to_td_error() : TDERR_TOOFEWSECS_HOST;
        }
        m68k_write_memory_8(data_ptr + i, byte);
    }

    close(fd);
    return 0;
}

int _trackdisk_write(uint32_t unit, uint32_t data_ptr, uint32_t length, uint32_t offset, uint32_t is_ext)
{
    char path[PATH_MAX];
    int fd;
    struct stat st;
    uint32_t i;
    int error;
    (void)is_ext;

    error = trackdisk_unit_path(unit, path, sizeof(path));
    if (error != 0)
        return error;

    fd = open(path, O_RDWR);
    if (fd < 0)
        return trackdisk_errno_to_td_error();

    if (fstat(fd, &st) != 0)
    {
        error = trackdisk_errno_to_td_error();
        close(fd);
        return error;
    }

    error = trackdisk_check_bounds(st.st_size, offset, length);
    if (error != 0)
    {
        close(fd);
        return error;
    }

    if (lseek(fd, (off_t)offset, SEEK_SET) < 0)
    {
        error = trackdisk_errno_to_td_error();
        close(fd);
        return error;
    }

    for (i = 0; i < length; i++)
    {
        unsigned char byte = (unsigned char)m68k_read_memory_8(data_ptr + i);
        if (write(fd, &byte, 1) != 1)
        {
            error = trackdisk_errno_to_td_error();
            close(fd);
            return error;
        }
    }

    close(fd);
    return 0;
}

int _trackdisk_format(uint32_t unit, uint32_t data_ptr, uint32_t length, uint32_t offset, uint32_t is_ext)
{
    return _trackdisk_write(unit, data_ptr, length, offset, is_ext);
}

int _trackdisk_seek(uint32_t unit, uint32_t offset, uint32_t is_ext)
{
    char path[PATH_MAX];
    int fd;
    struct stat st;
    int error;
    (void)is_ext;

    error = trackdisk_unit_path(unit, path, sizeof(path));
    if (error != 0)
        return error;

    fd = open(path, O_RDONLY);
    if (fd < 0)
        return trackdisk_errno_to_td_error();

    if (fstat(fd, &st) != 0)
    {
        error = trackdisk_errno_to_td_error();
        close(fd);
        return error;
    }

    if ((uint64_t)offset > (uint64_t)st.st_size)
    {
        close(fd);
        return TDERR_SEEKERROR_HOST;
    }

    if (lseek(fd, (off_t)offset, SEEK_SET) < 0)
    {
        error = trackdisk_errno_to_td_error();
        close(fd);
        return error;
    }

    close(fd);
    return 0;
}

/*
 * Phase 16: Console Device Enhancement
 *
 * This implements Amiga console CSI (Control Sequence Introducer) escape sequence
 * translation to ANSI terminal sequences. The Amiga uses 0x9B as CSI, while
 * standard ANSI terminals use ESC[ (0x1B 0x5B).
 *
 * Supported sequences:
 * - Cursor positioning: H (absolute), A/B/C/D (relative), E/F (line start)
 * - Screen/line control: J (erase display), K (erase line), L/M (insert/delete line)
 * - Character control: @ (insert), P (delete)
 * - Scrolling: S (scroll up), T (scroll down)
 * - Text attributes: m (SGR - colors, bold, underline, etc.)
 * - Cursor visibility: p
 * - Window queries: q (reports window size), n (cursor position)
 */


/* Console state for window size queries (used in DPRINTF when debug enabled) */
static int g_console_rows __attribute__((unused)) = 24;
static int g_console_cols __attribute__((unused)) = 80;

/* Parse CSI parameters from buffer, returns number of parameters found */
static int _csi_parse_params(const char *buf, int len, int *params, int max_params)
{
    int num_params = 0;
    int current = 0;
    bool has_digits = false;

    for (int i = 0; i < len && num_params < max_params; i++) {
        char c = buf[i];
        if (c >= '0' && c <= '9') {
            current = current * 10 + (c - '0');
            has_digits = true;
        } else if (c == ';') {
            params[num_params++] = has_digits ? current : 1;
            current = 0;
            has_digits = false;
        } else if (c == ' ' || c == '?' || c == '>') {
            /* Skip intermediate characters */
            continue;
        }
    }
    /* Don't forget the last parameter */
    if (has_digits || num_params > 0) {
        params[num_params++] = has_digits ? current : 1;
    }
    return num_params;
}

/* Check if buffer contains a specific prefix (for sequences like "0 " in "0 p") */
static bool _csi_has_prefix(const char *buf, int len, const char *prefix)
{
    int plen = strlen(prefix);
    if (len < plen)
        return false;
    return strncmp(buf, prefix, plen) == 0;
}

/* Process a complete Amiga CSI sequence and emit ANSI equivalent */
static void _csi_process(const char *buf, int len, char final_byte)
{
    int params[CSI_MAX_PARAMS] = {0};
    int num_params = _csi_parse_params(buf, len, params, CSI_MAX_PARAMS);

    /* Default parameter is 1 for most movement commands */
    int p1 = (num_params >= 1 && params[0] > 0) ? params[0] : 1;
    int p2 = (num_params >= 2 && params[1] > 0) ? params[1] : 1;

    switch (final_byte) {
        /*
         * Cursor Movement
         */
        case 'H':  /* CUP - Cursor Position: CSI row;col H */
        case 'f':  /* HVP - Horizontal/Vertical Position (same as H) */
            if (num_params == 0) {
                /* Home position */
                fputs(CSI "H", stdout);
            } else {
                fprintf(stdout, CSI "%d;%dH", p1, p2);
            }
            break;

        case 'A':  /* CUU - Cursor Up */
            fprintf(stdout, CSI "%dA", p1);
            break;

        case 'B':  /* CUD - Cursor Down */
            fprintf(stdout, CSI "%dB", p1);
            break;

        case 'C':  /* CUF - Cursor Forward (Right) */
            fprintf(stdout, CSI "%dC", p1);
            break;

        case 'D':  /* CUB - Cursor Backward (Left) */
            fprintf(stdout, CSI "%dD", p1);
            break;

        case 'E':  /* CNL - Cursor Next Line */
            fprintf(stdout, CSI "%dE", p1);
            break;

        case 'F':  /* CPL - Cursor Preceding Line */
            fprintf(stdout, CSI "%dF", p1);
            break;

        case 'G':  /* CHA - Cursor Horizontal Absolute (column) */
            fprintf(stdout, CSI "%dG", p1);
            break;

        case 'I':  /* CHT - Cursor Horizontal Tab */
            for (int i = 0; i < p1; i++)
                fputc('\t', stdout);
            break;

        case 'Z':  /* CBT - Cursor Backward Tab */
            /* ANSI supports this directly */
            fprintf(stdout, CSI "%dZ", p1);
            break;

        /*
         * Erase Functions
         */
        case 'J':  /* ED - Erase in Display */
            /* 0 = cursor to end, 1 = start to cursor, 2 = entire display */
            if (num_params == 0 || params[0] == 0) {
                fputs(CSI "J", stdout);  /* Erase to end of display */
            } else {
                fprintf(stdout, CSI "%dJ", params[0]);
            }
            break;

        case 'K':  /* EL - Erase in Line */
            /* 0 = cursor to end, 1 = start to cursor, 2 = entire line */
            if (num_params == 0 || params[0] == 0) {
                fputs(CSI "K", stdout);  /* Erase to end of line */
            } else {
                fprintf(stdout, CSI "%dK", params[0]);
            }
            break;

        /*
         * Insert/Delete
         */
        case 'L':  /* IL - Insert Line(s) */
            fprintf(stdout, CSI "%dL", p1);
            break;

        case 'M':  /* DL - Delete Line(s) */
            fprintf(stdout, CSI "%dM", p1);
            break;

        case '@':  /* ICH - Insert Character(s) */
            fprintf(stdout, CSI "%d@", p1);
            break;

        case 'P':  /* DCH - Delete Character(s) */
            fprintf(stdout, CSI "%dP", p1);
            break;

        /*
         * Scrolling
         */
        case 'S':  /* SU - Scroll Up */
            fprintf(stdout, CSI "%dS", p1);
            break;

        case 'T':  /* SD - Scroll Down */
            fprintf(stdout, CSI "%dT", p1);
            break;

        /*
         * Text Attributes (SGR - Select Graphic Rendition)
         */
        case 'm':
            if (num_params == 0) {
                /* Reset all attributes */
                fputs(CSI "0m", stdout);
            } else {
                /* Build ANSI SGR sequence from Amiga parameters */
                fputs(CSI, stdout);
                for (int i = 0; i < num_params; i++) {
                    int attr = params[i];
                    if (i > 0) fputc(';', stdout);

                    switch (attr) {
                        /* Reset */
                        case 0:  fprintf(stdout, "0"); break;

                        /* Styles */
                        case 1:  fprintf(stdout, "1"); break;   /* Bold */
                        case 2:  fprintf(stdout, "2"); break;   /* Faint/Dim */
                        case 3:  fprintf(stdout, "3"); break;   /* Italic */
                        case 4:  fprintf(stdout, "4"); break;   /* Underline */
                        case 7:  fprintf(stdout, "7"); break;   /* Inverse/Reverse */
                        case 8:  fprintf(stdout, "8"); break;   /* Concealed/Hidden */

                        /* Style off (V36+) */
                        case 22: fprintf(stdout, "22"); break;  /* Normal intensity */
                        case 23: fprintf(stdout, "23"); break;  /* Italic off */
                        case 24: fprintf(stdout, "24"); break;  /* Underline off */
                        case 27: fprintf(stdout, "27"); break;  /* Inverse off */
                        case 28: fprintf(stdout, "28"); break;  /* Concealed off */

                        /* Foreground colors (30-37, 39=default) */
                        case 30: case 31: case 32: case 33:
                        case 34: case 35: case 36: case 37:
                        case 39:
                            fprintf(stdout, "%d", attr);
                            break;

                        /* Background colors (40-47, 49=default) */
                        case 40: case 41: case 42: case 43:
                        case 44: case 45: case 46: case 47:
                        case 49:
                            fprintf(stdout, "%d", attr);
                            break;

                        default:
                            /* Pass through unknown attributes */
                            fprintf(stdout, "%d", attr);
                            break;
                    }
                }
                fputs("m", stdout);
            }
            break;

        /*
         * Cursor Visibility
         */
        case 'p':
            if (_csi_has_prefix(buf, len, "0 ")) {
                /* Cursor invisible */
                fputs(CSI "?25l", stdout);
            } else if (_csi_has_prefix(buf, len, " ") || _csi_has_prefix(buf, len, "1 ")) {
                /* Cursor visible */
                fputs(CSI "?25h", stdout);
            }
            break;

        /*
         * Window Status/Queries
         */
        case 'q':
            if (_csi_has_prefix(buf, len, "0 ")) {
                /* Window Status Request - Amiga expects response:
                 * CSI 1;1;<bottom>;<right> r
                 * We can't inject input, so just log for now */
                DPRINTF(LOG_DEBUG, "lxa: Console window status request (rows=%d, cols=%d)\n",
                        g_console_rows, g_console_cols);
            }
            break;

        case 'n':
            if (num_params >= 1 && params[0] == 6) {
                /* Device Status Report (cursor position query)
                 * Amiga expects response: CSI row;col R
                 * We can't inject input, so just log for now */
                DPRINTF(LOG_DEBUG, "lxa: Console cursor position query\n");
            }
            break;

        /*
         * Tab Control
         */
        case 'W':
            if (_csi_has_prefix(buf, len, "0")) {
                /* Set tab at current position - not directly supported in ANSI */
                DPRINTF(LOG_DEBUG, "lxa: Set tab stop (ignored)\n");
            } else if (_csi_has_prefix(buf, len, "2")) {
                /* Clear tab at current position */
                fputs(CSI "0g", stdout);
            } else if (_csi_has_prefix(buf, len, "5")) {
                /* Clear all tabs */
                fputs(CSI "3g", stdout);
            }
            break;

        /*
         * Mode Control
         */
        case 'h':  /* SM - Set Mode */
            if (_csi_has_prefix(buf, len, "20")) {
                /* Set LF mode (LF acts as CR+LF) - not directly translatable */
                DPRINTF(LOG_DEBUG, "lxa: Set LF mode (ignored)\n");
            } else if (_csi_has_prefix(buf, len, "?7")) {
                /* Enable autowrap */
                fputs(CSI "?7h", stdout);
            }
            break;

        case 'l':  /* RM - Reset Mode */
            if (_csi_has_prefix(buf, len, "20")) {
                /* Reset LF mode */
                DPRINTF(LOG_DEBUG, "lxa: Reset LF mode (ignored)\n");
            } else if (_csi_has_prefix(buf, len, "?7")) {
                /* Disable autowrap */
                fputs(CSI "?7l", stdout);
            }
            break;

        /*
         * Raw Events (Amiga-specific, not translatable)
         */
        case '{':  /* Set Raw Events */
            DPRINTF(LOG_DEBUG, "lxa: Set raw events %d (ignored)\n", p1);
            break;

        case '}':  /* Reset Raw Events */
            DPRINTF(LOG_DEBUG, "lxa: Reset raw events %d (ignored)\n", p1);
            break;

        /*
         * Page/Window Setup (Amiga-specific)
         */
        case 't':  /* Set page length */
            DPRINTF(LOG_DEBUG, "lxa: Set page length %d (ignored)\n", p1);
            break;

        case 'u':  /* Set line length */
            DPRINTF(LOG_DEBUG, "lxa: Set line length %d (ignored)\n", p1);
            break;

        case 'x':  /* Set left offset */
            DPRINTF(LOG_DEBUG, "lxa: Set left offset %d (ignored)\n", p1);
            break;

        case 'y':  /* Set top offset */
            DPRINTF(LOG_DEBUG, "lxa: Set top offset %d (ignored)\n", p1);
            break;

        default:
            DPRINTF(LOG_DEBUG, "lxa: Unhandled CSI sequence: %.*s%c\n", len, buf, final_byte);
            break;
    }
}

/* Process special C0/C1 control characters */
static void _console_control_char(uint8_t c)
{
    switch (c) {
        case 0x07:  /* BEL - Bell */
            fputc('\a', stdout);
            break;
        case 0x08:  /* BS - Backspace */
            fputc('\b', stdout);
            break;
        case 0x09:  /* HT - Horizontal Tab */
            fputc('\t', stdout);
            break;
        case 0x0A:  /* LF - Line Feed */
            fputc('\n', stdout);
            break;
        case 0x0B:  /* VT - Vertical Tab (move up one line on Amiga) */
            fputs(CSI "A", stdout);
            break;
        case 0x0C:  /* FF - Form Feed (clear screen on Amiga) */
            fputs(CSI "2J" CSI "H", stdout);
            break;
        case 0x0D:  /* CR - Carriage Return */
            fputc('\r', stdout);
            break;
        case 0x84:  /* IND - Index (move down one line) */
            fputs(CSI "D", stdout);
            break;
        case 0x85:  /* NEL - Next Line (CR+LF) */
            fputs("\r\n", stdout);
            break;
        case 0x8D:  /* RI - Reverse Index (move up one line) */
            fputs(CSI "M", stdout);
            break;
        default:
            /* Pass through printable characters */
            if (c >= 0x20 && c < 0x7F) {
                fputc(c, stdout);
            } else if (c >= 0xA0) {
                /* High ASCII / Latin-1 */
                fputc(c, stdout);
            }
            break;
    }
}

int _dos_write(uint32_t fh68k, uint32_t buf68k, uint32_t len68k)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_write(): fh68k=0x%08x, buf68k=0x%08x, len68k=%d\n", fh68k, buf68k, len68k);

    int fd   = m68k_read_memory_32(fh68k + 36);
    int kind = m68k_read_memory_32(fh68k + 32);
    DPRINTF(LOG_DEBUG, "                  -> fd=%d, kind=%d\n", fd, kind);

    if ((int32_t)len68k < 0)
        len68k = 0;
    if (len68k && !(len68k = _dos_buffer_span(buf68k, len68k, false)))
    {
        m68k_write_memory_32(fh68k + 40, ERROR_BAD_NUMBER);   /* fh_Arg2 */
        return -1;
    }
    char *buf = len68k ? _mgetstr(buf68k) : (char *)"";
    ssize_t l = 0;

    switch (kind) {
        case FILE_KIND_REGULAR:
        {
            l = write(fd, buf, len68k);
            if (g_notify_active && l > 0)
            {
                open_file_entry_t *entry = _open_file_find(fh68k);

                if (entry)
                    entry->modified = true;
            }

            /* EBADF: opened for reading only, the file is write protected */
            if (l < 0)
                m68k_write_memory_32(fh68k + 40, errno == EBADF ? ERROR_WRITE_PROTECTED : errno2Amiga()); // fh_Arg2

            break;
        }
        case FILE_KIND_CONSOLE:
        {
            static bool     bCSI = FALSE;
            static bool     bESC = FALSE;
            static char     csiBuf[CSI_BUF_LEN];
            static uint16_t csiBufLen = 0;

            l = len68k;

            if (g_console_output_hook && l > 0)
                g_console_output_hook(buf, (int)l);

            for (int i = 0; i < l; i++) {
                uint8_t uc = (uint8_t)buf[i];

                if (!bCSI && !bESC) {
                    if (uc == 0x9B) {
                        /* Amiga CSI (single byte) */
                        bCSI = TRUE;
                        csiBufLen = 0;
                        continue;
                    } else if (uc == 0x1B) {
                        /* ESC - might be start of ESC[ sequence */
                        bESC = TRUE;
                        continue;
                    } else {
                        /* Regular character or control code */
                        _console_control_char(uc);
                    }
                } else if (bESC) {
                    if (uc == '[') {
                        /* ESC[ is equivalent to 0x9B CSI */
                        bESC = FALSE;
                        bCSI = TRUE;
                        csiBufLen = 0;
                    } else if (uc == 'c') {
                        /* ESC c - Reset to Initial State */
                        fputs(CSI "!p" CSI "?3;4l" CSI "4l" CSI "0m", stdout);
                        bESC = FALSE;
                    } else {
                        /* Unknown ESC sequence, output both */
                        fputc(0x1B, stdout);
                        fputc(uc, stdout);
                        bESC = FALSE;
                    }
                } else if (bCSI) {
                    /*
                     * CSI sequence parsing:
                     * 0x30–0x3F (ASCII 0–9:;<=>?)                  parameter bytes
                     * 0x20–0x2F (ASCII space and !"#$%&'()*+,-./)  intermediate bytes
                     * 0x40–0x7E (ASCII @A–Z[\]^_`a–z{|}~)          final byte
                     */
                    if (uc >= 0x40 && uc <= 0x7E) {
                        /* Final byte - process the sequence */
                        csiBuf[csiBufLen] = '\0';
                        _csi_process(csiBuf, csiBufLen, uc);
                        bCSI = FALSE;
                        csiBufLen = 0;
                    } else if (uc >= 0x20 && uc <= 0x3F) {
                        /* Parameter or intermediate byte */
                        if (csiBufLen < CSI_BUF_LEN - 1)
                            csiBuf[csiBufLen++] = uc;
                    } else {
                        /* Invalid byte in CSI sequence - abort */
                        bCSI = FALSE;
                        csiBufLen = 0;
                        _console_control_char(uc);
                    }
                }
            }
            /* Flush stdout after each write to console to ensure output is visible immediately */
            fflush(stdout);
            break;
        }
        default:
            assert(FALSE);
    }

    return l;
}

int _dos_flush (uint32_t fh68k)
{
    DPRINTF (LOG_DEBUG, "lxa: _dos_flush(): fh=0x%08x\n", fh68k);

    int fd   = m68k_read_memory_32 (fh68k+36);
    int kind = m68k_read_memory_32 (fh68k+32);

    if (kind == FILE_KIND_REGULAR)
    {
        if (fsync(fd) == 0)
            return 1;
        else
        {
            m68k_write_memory_32 (fh68k+40, errno2Amiga());
            return 0;
        }
    }
    else if (kind == FILE_KIND_CONSOLE)
    {
        /* For console, just flush stdout */
        fflush(stdout);
        return 1;
    }

    return 0;
}

int _dos_close (uint32_t fh68k)
{
    DPRINTF (LOG_DEBUG, "lxa: _dos_close(): fh=0x%08x\n", fh68k);

    int fd = m68k_read_memory_32 (fh68k+36);

    char path[PATH_MAX];
    open_file_entry_t *entry = g_notify_active ? _open_file_find(fh68k) : NULL;
    bool created = entry && entry->created;
    bool changed = entry && (created || entry->modified) && _get_path_from_fd(fd, path, sizeof(path));

    if (_fd_of_handle(fh68k) >= 0)
        _record_lock_release_all((uint32_t)fd);
    _open_file_unregister(fh68k);

    /* console handles ("*", CONSOLE:, Input()/Output()) share the host's
     * stdin/stdout/stderr: closing them must not close the emulator's own */
    if (fd > 2 && m68k_read_memory_32 (fh68k+32) != FILE_KIND_CONSOLE)
    {
        if (fd < MAX_DEVICE_FDS)
            g_fd_interactive[fd] = 0;
        close(fd);
    }

    if (changed)
    {
        bool ram = path_in_ram_disk(path);

        if (!ram && created)
            _notify_parent(path);
        _notify_file(path);
        if (!ram && !created)
            _notify_parent(path);
    }
    if (entry)
        _notify_sync();

    DPRINTF (LOG_DEBUG, "lxa: _dos_close(): fh=0x%08x done\n", fh68k);
    return 1;
}

/*
 * Phase 3: Lock and Examine API host-side implementation
 */

/* Convert Linux stat mode to Amiga protection bits */
static uint32_t _unix_mode_to_amiga(mode_t mode)
{
    uint32_t prot = 0;
    
    /* Note: Amiga protection bits are inverted - bit SET means permission denied */
    /* We set the bit to 1 if permission is NOT granted, 0 if granted */
    
    /* Owner/basic permissions (bits 0-3) */
    if (!(mode & S_IRUSR)) prot |= FIBF_READ;
    if (!(mode & S_IWUSR)) prot |= FIBF_WRITE;
    /* 'e' stays set: host files have no executable bit by default, and
     * AmigaOS files are ----rwed unless protected (FS-UAE does the same) */
    /* Note: delete permission is tied to write permission */
    if (!(mode & S_IWUSR)) prot |= FIBF_DELETE;
    
    /* Group permissions (bits 8-11) */
    if (!(mode & S_IRGRP)) prot |= (1 << 11);  /* FIBB_GRP_READ */
    if (!(mode & S_IWGRP)) prot |= (1 << 10);  /* FIBB_GRP_WRITE */
    if (!(mode & S_IXGRP)) prot |= (1 << 9);   /* FIBB_GRP_EXECUTE */
    if (!(mode & S_IWGRP)) prot |= (1 << 8);   /* FIBB_GRP_DELETE */
    
    /* Other permissions (bits 12-15) */
    if (!(mode & S_IROTH)) prot |= (1 << 15);  /* FIBB_OTR_READ */
    if (!(mode & S_IWOTH)) prot |= (1 << 14);  /* FIBB_OTR_WRITE */
    if (!(mode & S_IXOTH)) prot |= (1 << 13);  /* FIBB_OTR_EXECUTE */
    if (!(mode & S_IWOTH)) prot |= (1 << 12);  /* FIBB_OTR_DELETE */
    
    /* Amiga also has archive and script flags - leave them as 0 (not set) */
    
    return prot;
}

/* The protection bits SetProtection() stored (user.amiga.protection), or
 * the ones derived from the Unix mode.  The xattr keeps h/s/p/a and the
 * exact rwed bits, which Unix permissions cannot represent. */
static uint32_t _amiga_protection_path(const char *linux_path, mode_t mode)
{
    char buf[16];
    ssize_t len;

    if (linux_path) {
        len = getxattr(linux_path, "user.amiga.protection", buf, sizeof(buf) - 1);
        if (len > 0) {
            buf[len] = '\0';
            return (uint32_t)strtoul(buf, NULL, 16);
        }
    }
    /* no (readable) stored value: owner R/W from the mode; like a new
     * file on AmigaOS (protection 0) the rest stays clear - the host x
     * bit and umask say nothing about Amiga E/D or multi-user bits
     * (reference-verified, Tests/Probes/dos/exall, locks) */
    return _unix_mode_to_amiga(mode) & (FIBF_READ | FIBF_WRITE);
}

static uint32_t _amiga_protection_fd(int fd, mode_t mode)
{
    char buf[16];
    ssize_t len = fgetxattr(fd, "user.amiga.protection", buf, sizeof(buf) - 1);

    if (len > 0) {
        buf[len] = '\0';
        return (uint32_t)strtoul(buf, NULL, 16);
    }
    /* no (readable) stored value: owner R/W from the mode; like a new
     * file on AmigaOS (protection 0) the rest stays clear - the host x
     * bit and umask say nothing about Amiga E/D or multi-user bits
     * (reference-verified, Tests/Probes/dos/exall, locks) */
    return _unix_mode_to_amiga(mode) & (FIBF_READ | FIBF_WRITE);
}

/* Seconds the host's local time is ahead of UTC at unix_time.  An Amiga
 * keeps local time without a zone, and lxa's system clock (DateStamp,
 * GetSysTime) runs on local time, so file dates are local time too;
 * deterministic runs keep UTC throughout (see EMU_CALL_GETSYSTIME). */
static long _host_utc_offset(time_t unix_time)
{
    struct tm l;
    long y, m, days;

    if (vclock_deterministic() || !localtime_r(&unix_time, &l))
        return 0;
    /* days since 1970-01-01 of the local calendar date */
    y = l.tm_year + 1900;
    m = l.tm_mon + 1;
    if (m <= 2)
        y--;
    days = 365 * y + y / 4 - y / 100 + y / 400 + (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5
           + l.tm_mday - 1 - 719468;
    return (long)(days * 86400L + l.tm_hour * 3600L + l.tm_min * 60L + l.tm_sec
                  - (long)unix_time);
}

/* Convert Unix time_t to Amiga DateStamp */
static void _unix_timespec_to_datestamp(time_t unix_time, long unix_nsec, uint32_t ds68k)
{
    time_t amiga_time = unix_time + _host_utc_offset(unix_time) - AMIGA_EPOCH_OFFSET;
    if (amiga_time < 0) amiga_time = 0;
    
    /* DateStamp format: days, minutes, ticks (50ths of a second) */
    uint32_t days = amiga_time / (24 * 60 * 60);
    uint32_t remaining = amiga_time % (24 * 60 * 60);
    uint32_t minutes = remaining / 60;
    uint32_t ticks = (remaining % 60) * 50 + (uint32_t)(unix_nsec / 20000000L);

    m68k_write_memory_32(ds68k + 0, days);
    m68k_write_memory_32(ds68k + 4, minutes);
    m68k_write_memory_32(ds68k + 8, ticks);
}

static time_t _datestamp68k_to_unix_time(uint32_t ds68k)
{
    uint32_t days = m68k_read_memory_32(ds68k + 0);
    uint32_t minutes = m68k_read_memory_32(ds68k + 4);
    uint32_t ticks = m68k_read_memory_32(ds68k + 8);
    uint64_t amiga_time = (uint64_t)days * 24ULL * 60ULL * 60ULL +
                          (uint64_t)minutes * 60ULL +
                          (uint64_t)ticks / 50ULL;

    time_t local = (time_t)(amiga_time + AMIGA_EPOCH_OFFSET);
    /* local time -> UTC: the offset at the result, guessed from the
     * offset at the local value (exact except within a DST change) */
    return local - _host_utc_offset(local - _host_utc_offset(local));
}

static bool _resolve_amiga_path_host(const char *amiga_path, char *linux_path, size_t maxlen)
{
    if (vfs_resolve_path(amiga_path, linux_path, maxlen))
        return true;

    _dos_path2linux(amiga_path, linux_path, (int)maxlen);
    return linux_path[0] != '\0';
}

/* "." and ".." are ordinary (normally nonexistent) names in AmigaDOS, not
 * the current/parent directory as on the host. */
static bool _amiga_path_has_dot_component(const char *amiga_path)
{
    const char *p = amiga_path;

    while (p && *p)
    {
        const char *start = p;
        size_t len;

        while (*p && *p != '/' && *p != ':')
            p++;
        len = (size_t)(p - start);
        if ((len == 1 && start[0] == '.') || (len == 2 && start[0] == '.' && start[1] == '.'))
            return *p != ':';
        if (*p)
            p++;
    }
    return false;
}

/* Lock a file or directory */
uint32_t _dos_lock(uint32_t name68k, int32_t mode)
{
    char *amiga_path = _mgetstr(name68k);
    char linux_path[PATH_MAX];

    
    DPRINTF(LOG_DEBUG, "lxa: _dos_lock: amiga_path='%s'\n", amiga_path);

    if (_amiga_path_has_dot_component(amiga_path)) {
        g_dos_last_error = ERROR_OBJECT_NOT_FOUND;
        return 0;
    }

    if (_is_printer_path(amiga_path) || _port_of_path(amiga_path)) {
        g_dos_last_error = _port_of_path(amiga_path) ? 0 : ERROR_ACTION_NOT_KNOWN;
        return 0;
    }

    
    /* Resolve the Amiga path to Linux path */
    if (!vfs_resolve_path(amiga_path, linux_path, sizeof(linux_path))) {
        /* Try legacy fallback */
        _dos_path2linux(amiga_path, linux_path, sizeof(linux_path));
    }
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_lock: linux_path='%s'\n", linux_path);
    
    /* Check if the path exists */
    struct stat st;
    if (stat(linux_path, &st) != 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_lock: stat failed: %s\n", strerror(errno));
        DPRINTF(LOG_DEBUG, "lxa: _dos_lock: FAILED '%s' -> '%s'\n", amiga_path, linux_path);
        g_dos_last_error = (errno == ENOTDIR) ? ERROR_OBJECT_WRONG_TYPE : errno2Amiga();
        return 0;
    }
    DPRINTF(LOG_DEBUG, "lxa: _dos_lock: OK '%s' -> '%s'\n", amiga_path, linux_path);

    /* the lock's own name has no parent references ("a//b") in it */
    char plain_path[PATH_MAX];
    if ((strstr(amiga_path, "//") || strstr(amiga_path, ":/")) &&
        vfs_path_to_amiga(linux_path, plain_path, sizeof(plain_path)))
        amiga_path = plain_path;

    if (_lock_collides(st.st_dev, st.st_ino, mode)) {
        g_dos_last_error = ERROR_OBJECT_IN_USE;
        return 0;
    }
    
    /* Allocate a lock entry */
    int lock_id = _lock_alloc();
    if (lock_id == 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_lock: no free lock slots\n");
        return 0;
    }
    
    lock_entry_t *lock = &g_locks[lock_id];
    strncpy(lock->linux_path, linux_path, sizeof(lock->linux_path) - 1);
    strncpy(lock->amiga_path, amiga_path, sizeof(lock->amiga_path) - 1);
    lock->is_dir = S_ISDIR(st.st_mode);
    lock->dir = NULL;
    lock->access_mode = mode;
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_lock: allocated lock_id=%d\n", lock_id);
    
    return _lock_export(lock_id);
}

/* Unlock a file or directory */
void _dos_unlock(uint32_t lock_id)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_unlock(): lock_id=%d\n", lock_id);
    
    lock_entry_t *lock = _lock_get(lock_id);
    if (!lock) return;
    
    lock->refcount--;
    if (lock->refcount <= 0) {
        _lock_free(lock_id);
    }
}

/* Duplicate a lock */
uint32_t _dos_duplock(uint32_t lock_id)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_duplock(): lock_id=%d\n", lock_id);
    
    if (lock_id == 0) return 0;
    
    lock_entry_t *lock = _lock_get(lock_id);
    if (!lock) return 0;

    /* AmigaOS 3.1: DupLock() of an exclusive lock fails (ERROR_OBJECT_IN_USE) */
    if (lock->access_mode == EXCLUSIVE_LOCK) {
        g_dos_last_error = ERROR_OBJECT_IN_USE;
        return 0;
    }
    
    /* Create a new lock with the same path */
    int new_lock_id = _lock_alloc();
    if (new_lock_id == 0) return 0;
    
    lock_entry_t *new_lock = &g_locks[new_lock_id];
    strncpy(new_lock->linux_path, lock->linux_path, sizeof(new_lock->linux_path) - 1);
    strncpy(new_lock->amiga_path, lock->amiga_path, sizeof(new_lock->amiga_path) - 1);
    new_lock->is_dir = lock->is_dir;
    new_lock->dir = NULL;
    new_lock->access_mode = SHARED_LOCK;
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_duplock(): new_lock_id=%d\n", new_lock_id);
    return _lock_export(new_lock_id);
}

uint32_t _dos_lockrecord(uint32_t fh68k, uint32_t offset, uint32_t length,
                                uint32_t mode, uint32_t timeout)
{
    int kind;
    int fd;
    struct stat st;
    bool exclusive;
    bool immediate;
    uint64_t deadline_us = 0;

    DPRINTF(LOG_DEBUG,
            "lxa: _dos_lockrecord(): fh=0x%08x offset=%u length=%u mode=%u timeout=%u\n",
            fh68k, offset, length, mode, timeout);

    if (fh68k == 0)
    {
        return 0;
    }

    kind = m68k_read_memory_32(fh68k + 32);
    fd = m68k_read_memory_32(fh68k + 36);

    if (kind != FILE_KIND_REGULAR)
    {
        m68k_write_memory_32(fh68k + 40, ERROR_OBJECT_WRONG_TYPE);
        return 0;
    }

    if (fstat(fd, &st) != 0)
    {
        m68k_write_memory_32(fh68k + 40, errno2Amiga());
        return 0;
    }

    /* an unknown mode is an immediate exclusive lock (probe dos/links) */
    exclusive = (mode != 2 && mode != 3);
    immediate = (mode != 0 && mode != 2);

    if (!immediate)
    {
        deadline_us = _timer_get_time_us() + ((uint64_t)timeout * 20000ULL);
    }

    for (;;)
    {
        if (_record_lock_find_conflict(st.st_dev, st.st_ino, (uint32_t)fd,
                                       offset, length, exclusive) < 0)
        {
            if (!_record_lock_add(st.st_dev, st.st_ino, (uint32_t)fd,
                                  offset, length, exclusive))
            {
                m68k_write_memory_32(fh68k + 40, ERROR_NO_FREE_STORE);
                return 0;
            }

            m68k_write_memory_32(fh68k + 40, 0);
            return 1;
        }

        if (immediate)
        {
            m68k_write_memory_32(fh68k + 40, ERROR_LOCK_COLLISION);
            return 0;
        }

        if (timeout == 0 || _timer_get_time_us() >= deadline_us)
        {
            m68k_write_memory_32(fh68k + 40, ERROR_LOCK_TIMEOUT);
            return 0;
        }

        /* Phase 201: the conflicting lock can only be released by another
         * host process while we block here, so on the virtual clock the
         * full timeout elapses at once. */
        if (vclock_deterministic())
        {
            vclock_advance_us((uint64_t)timeout * 20000ULL);
            continue;
        }

        usleep(1000);
    }
}

uint32_t _dos_unlockrecord(uint32_t fh68k, uint32_t offset, uint32_t length)
{
    int kind;
    int fd;
    struct stat st;

    DPRINTF(LOG_DEBUG,
            "lxa: _dos_unlockrecord(): fh=0x%08x offset=%u length=%u\n",
            fh68k, offset, length);

    if (fh68k == 0)
    {
        return 0;
    }

    kind = m68k_read_memory_32(fh68k + 32);
    fd = m68k_read_memory_32(fh68k + 36);

    if (kind != FILE_KIND_REGULAR)
    {
        m68k_write_memory_32(fh68k + 40, ERROR_OBJECT_WRONG_TYPE);
        return 0;
    }

    if (fstat(fd, &st) != 0)
    {
        m68k_write_memory_32(fh68k + 40, errno2Amiga());
        return 0;
    }

    if (!_record_lock_remove(st.st_dev, st.st_ino, (uint32_t)fd, offset, length))
    {
        m68k_write_memory_32(fh68k + 40, ERROR_RECORD_NOT_LOCKED);
        return 0;
    }

    m68k_write_memory_32(fh68k + 40, 0);
    return 1;
}

/* FileInfoBlock offsets (from dos/dos.h) */
#define FIB_fib_DiskKey      0   /* LONG */
#define FIB_fib_DirEntryType 4   /* LONG */
#define FIB_fib_FileName     8   /* char[108] */
#define FIB_fib_Protection   116 /* LONG */
#define FIB_fib_EntryType    120 /* LONG (obsolete) */
#define FIB_fib_Size         124 /* LONG */
#define FIB_fib_NumBlocks    128 /* LONG */
#define FIB_fib_Date         132 /* struct DateStamp (12 bytes) */
#define FIB_fib_Comment      144 /* char[80] */
#define FIB_fib_OwnerUID     224 /* UWORD */
#define FIB_fib_OwnerGID     226 /* UWORD */
#define FIB_fib_Reserved     228 /* char[32] */
/* What the file systems write.  fib_Reserved stays untouched: the 1.x C:
 * commands keep a block of 228 bytes on their stack (probe dos/fibbytes). */
#define FIB_WRITTEN          228

/* The AmigaOS 3.1 filesystems (FFS, ram-handler) keep no owner information:
 * Examine() reports fib_OwnerUID/GID = 0 and SetOwner() fails with
 * ERROR_ACTION_NOT_KNOWN (verified on the reference). */
static void _write_owner_info(uint32_t fib68k, uint32_t owner_info)
{
    m68k_write_memory_16(fib68k + FIB_fib_OwnerUID, (owner_info >> 16) & 0xffffU);
    m68k_write_memory_16(fib68k + FIB_fib_OwnerGID, owner_info & 0xffffU);
}

/* Read file comment from xattr or sidecar file */
static void _read_file_comment(const char *linux_path, uint32_t fib68k)
{
    char comment[80];
    memset(comment, 0, sizeof(comment));
    
    #ifdef HAVE_XATTR
    /* Try to read from extended attribute first */
    ssize_t len = getxattr(linux_path, "user.amiga.comment", comment, sizeof(comment) - 1);
    if (len > 0) {
        comment[len] = '\0';
        for (int i = 0; i < (int)len && i < 79; i++) {
            m68k_write_memory_8(fib68k + FIB_fib_Comment + i, comment[i]);
        }
        m68k_write_memory_8(fib68k + FIB_fib_Comment + ((len < 79) ? len : 79), 0);
        return;
    }
    #endif
    
    /* Fallback: try sidecar file */
    char sidecar_path[PATH_MAX + 10];
    snprintf(sidecar_path, sizeof(sidecar_path), "%s.comment", linux_path);
    
    FILE *f = fopen(sidecar_path, "r");
    if (f) {
        if (fgets(comment, sizeof(comment), f)) {
            /* Remove trailing newline if present */
            int clen = strlen(comment);
            if (clen > 0 && comment[clen - 1] == '\n') {
                comment[clen - 1] = '\0';
                clen--;
            }
            for (int i = 0; i < clen && i < 79; i++) {
                m68k_write_memory_8(fib68k + FIB_fib_Comment + i, comment[i]);
            }
            m68k_write_memory_8(fib68k + FIB_fib_Comment + ((clen < 79) ? clen : 79), 0);
        }
        fclose(f);
        return;
    }
    
    /* No comment found - already cleared to 0 by FIB clear */
    m68k_write_memory_8(fib68k + FIB_fib_Comment, 0);
}

/* Examine a lock (fill FileInfoBlock) */
int _dos_examine(uint32_t lock_id, uint32_t fib68k)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_examine(): lock_id=%d, fib68k=0x%08x\n", lock_id, fib68k);
    
    lock_entry_t *lock = _lock_get(lock_id);
    if (!lock) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_examine(): invalid lock_id\n");
        return 0;
    }
    
    struct stat st;
    if (stat(lock->linux_path, &st) != 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_examine(): stat failed: %s\n", strerror(errno));
        return 0;
    }
    
    /* Clear the FIB first */
    for (int i = 0; i < FIB_WRITTEN; i++) {
        m68k_write_memory_8(fib68k + i, 0);
    }
    
    /* Get the filename from the path; the root of a volume is examined as
     * ST_ROOT named after the volume (as on AmigaOS) */
    char volname[108];
    bool is_root = S_ISDIR(st.st_mode) && vfs_volume_root_name(lock->linux_path, volname, sizeof(volname));
    const char *filename = strrchr(lock->linux_path, '/');
    filename = filename ? filename + 1 : lock->linux_path;
    if (is_root)
        filename = volname;
    
    /* Fill the FileInfoBlock */
    m68k_write_memory_32(fib68k + FIB_fib_DiskKey, (uint32_t)st.st_ino);
    
    int32_t type = is_root ? ST_ROOT : S_ISDIR(st.st_mode) ? ST_USERDIR : ST_FILE;
    m68k_write_memory_32(fib68k + FIB_fib_DirEntryType, type);
    m68k_write_memory_32(fib68k + FIB_fib_EntryType, type);
    
    /* Write filename (null-terminated C string, NOT BSTR) */
    int namelen = strlen(filename);
    if (namelen > 107) namelen = 107;  /* Leave room for null terminator */
    for (int i = 0; i < namelen; i++) {
        m68k_write_memory_8(fib68k + FIB_fib_FileName + i, filename[i]);
    }
    m68k_write_memory_8(fib68k + FIB_fib_FileName + namelen, 0);  /* Null terminator */
    
    m68k_write_memory_32(fib68k + FIB_fib_Protection, _amiga_protection_path(lock->linux_path, st.st_mode));
    m68k_write_memory_32(fib68k + FIB_fib_Size, _fib_size(lock->linux_path, &st));
    m68k_write_memory_32(fib68k + FIB_fib_NumBlocks, _fib_blocks(lock->linux_path, &st));
    
    _unix_timespec_to_datestamp(st.st_mtime, st.st_mtim.tv_nsec, fib68k + FIB_fib_Date);
    
    /* Read file comment from xattr or sidecar */
    _read_file_comment(lock->linux_path, fib68k);
    
    _write_owner_info(fib68k, 0);
    
    /* a directory: ExNext() starts from its first entry */
    if (S_ISDIR(st.st_mode)) {
        int li = _lock_index(lock_id);
        exscan_t *x = exscan_find(li, fib68k);
        if (x)
            exscan_close(x);
        exscan_new(li, fib68k, lock->linux_path);
        DPRINTF(LOG_DEBUG, "lxa: _dos_examine(): opened dir handle for ExNext\n");
    }
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_examine(): success, type=%d, size=%ld\n", type, st.st_size);
    return 1;
}

/* Examine next entry in directory */
/*
 * FS-UAE keeps an Amiga file's protection bits, date and comment in a
 * "<name>.uaem" file next to it; app trees installed through FS-UAE carry
 * them (lxa-apps).  The emulated Amiga never sees those files, so a
 * directory scan skips "<name>.uaem" when "<name>" exists (Directory Opus
 * lists DOpus:s identically on lxa and AmigaOS 3.1: scenario dopus-select).
 */
static bool is_uae_sidecar(const char *dir, const char *name)
{
    size_t len = strlen(name);
    char path[PATH_MAX];
    struct stat st;

    if (len <= 5 || strcmp(name + len - 5, ".uaem") != 0)
        return false;
    if (snprintf(path, sizeof(path), "%s/%.*s", dir, (int)(len - 5), name) >= (int)sizeof(path))
        return false;
    return lstat(path, &st) == 0;
}

int _dos_exnext(uint32_t lock_id, uint32_t fib68k)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_exnext(): lock_id=%d, fib68k=0x%08x\n", lock_id, fib68k);
    
    lock_entry_t *lock = _lock_get(lock_id);
    if (!lock) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_exnext(): invalid lock_id\n");
        return 0;
    }
    
    if (!lock->is_dir) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_exnext(): not a directory\n");
        return 0;
    }
    
    int li = _lock_index(lock_id);
    exscan_t *x = exscan_find(li, fib68k);
    if (!x)
        x = exscan_new(li, fib68k, lock->linux_path);
    x->fresh = false;
    if (x->done)
        return 0; /* ERROR_NO_MORE_ENTRIES, until the next Examine() */
    if (x->pos >= x->count) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_exnext(): no more entries\n");
        exscan_free_names(x);
        x->done = true;
        return 0; /* ERROR_NO_MORE_ENTRIES */
    }
    const char *d_name = x->names[x->pos++];
    
    /* Build full path to get stat info */
    char fullpath[PATH_MAX];
    int n = snprintf(fullpath, sizeof(fullpath), "%s/%s", lock->linux_path, d_name);
    if (n >= (int)sizeof(fullpath)) {
        /* Path too long, skip this entry */
        DPRINTF(LOG_DEBUG, "lxa: _dos_exnext(): path too long, skipping\n");
        return _dos_exnext(lock_id, fib68k);
    }
    
    struct stat st;
    if (stat(fullpath, &st) != 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_exnext(): stat failed for %s: %s\n", fullpath, strerror(errno));
        /* Skip this entry and try next */
        return _dos_exnext(lock_id, fib68k);
    }
    
    /* Clear the FIB first */
    for (int i = 0; i < FIB_WRITTEN; i++) {
        m68k_write_memory_8(fib68k + i, 0);
    }
    
    /* Fill the FileInfoBlock */
    m68k_write_memory_32(fib68k + FIB_fib_DiskKey, (uint32_t)st.st_ino);
    
    int32_t type = S_ISDIR(st.st_mode) ? ST_USERDIR : ST_FILE;
    m68k_write_memory_32(fib68k + FIB_fib_DirEntryType, type);
    m68k_write_memory_32(fib68k + FIB_fib_EntryType, type);
    
    /* Write filename (null-terminated C string, NOT BSTR) */
    int namelen = strlen(d_name);
    if (namelen > 107) namelen = 107;  /* Leave room for null terminator */
    for (int i = 0; i < namelen; i++) {
        m68k_write_memory_8(fib68k + FIB_fib_FileName + i, d_name[i]);
    }
    m68k_write_memory_8(fib68k + FIB_fib_FileName + namelen, 0);  /* Null terminator */
    
    m68k_write_memory_32(fib68k + FIB_fib_Protection, _amiga_protection_path(fullpath, st.st_mode));
    m68k_write_memory_32(fib68k + FIB_fib_Size, _fib_size(fullpath, &st));
    m68k_write_memory_32(fib68k + FIB_fib_NumBlocks, _fib_blocks(fullpath, &st));
    
    _unix_timespec_to_datestamp(st.st_mtime, st.st_mtim.tv_nsec, fib68k + FIB_fib_Date);
    
    /* Read file comment from xattr or sidecar */
    _read_file_comment(fullpath, fib68k);
    
    _write_owner_info(fib68k, 0);
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_exnext(): success, name=%s, type=%d\n", d_name, type);
    return 1;
}

/* InfoData offsets (from dos/dos.h) */
#define ID_id_NumSoftErrors   0   /* LONG */
#define ID_id_UnitNumber      4   /* LONG */
#define ID_id_DiskState       8   /* LONG */
#define ID_id_NumBlocks       12  /* LONG */
#define ID_id_NumBlocksUsed   16  /* LONG */
#define ID_id_BytesPerBlock   20  /* LONG */
#define ID_id_DiskType        24  /* LONG */
#define ID_id_VolumeNode      28  /* BPTR */
#define ID_id_InUse           32  /* LONG */
#define ID_SIZE               36

#define ID_VALIDATED        82   /* ID_VALIDATED */
#define ID_DOS_DISK    0x444F5300  /* 'DOS\0' */

/* the 1K blocks that the files and drawers below a host directory take */
static uint32_t _dos_dir_blocks(const char *path, int depth)
{
    DIR *d = depth < 32 ? opendir(path) : NULL;
    struct dirent *de;
    uint32_t n = 1;

    if (!d)
        return n;
    while ((de = readdir(d)) != NULL) {
        char sub[PATH_MAX];
        struct stat st;

        if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
            continue;
        if (snprintf(sub, sizeof(sub), "%s/%s", path, de->d_name) >= (int)sizeof(sub) || stat(sub, &st) != 0)
            continue;
        n += S_ISDIR(st.st_mode) ? _dos_dir_blocks(sub, depth + 1) : 1 + (uint32_t)((st.st_size + 1023) / 1024);
    }
    closedir(d);
    return n;
}

/* Get volume info */
int _dos_info(uint32_t lock_id, uint32_t infodata68k)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_info(): lock_id=%d, infodata68k=0x%08x\n", lock_id, infodata68k);
    
    lock_entry_t *lock = _lock_get(lock_id);
    if (!lock) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_info(): invalid lock_id\n");
        return 0;
    }
    
    struct statvfs vfs;
    if (statvfs(lock->linux_path, &vfs) != 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_info(): statvfs failed: %s\n", strerror(errno));
        return 0;
    }
    
    /* Programs of the 3.1 era compute sizes as blocks * bytes per block in
     * 32 bits, so a host volume of terabytes wraps around and looks full
     * (or empty).  Report at most 2 GB in 512-byte blocks, free space
     * first, as a volume of that size would. */
    uint64_t bsize = vfs.f_frsize ? (uint64_t)vfs.f_frsize : (uint64_t)vfs.f_bsize;
    uint64_t total = (uint64_t)vfs.f_blocks * bsize;
    uint64_t freeb = (uint64_t)vfs.f_bavail * bsize;
    const uint64_t cap = 0x7fffffffULL & ~511ULL;
    if (total > cap)
        total = cap;
    if (freeb > total)
        freeb = total;

    /* Fill InfoData structure */
    m68k_write_memory_32(infodata68k + ID_id_NumSoftErrors, 0);
    m68k_write_memory_32(infodata68k + ID_id_UnitNumber, 0);
    m68k_write_memory_32(infodata68k + ID_id_DiskState, ID_VALIDATED);
    m68k_write_memory_32(infodata68k + ID_id_NumBlocks, (uint32_t)(total / 512));
    m68k_write_memory_32(infodata68k + ID_id_NumBlocksUsed, (uint32_t)((total - freeb) / 512));
    m68k_write_memory_32(infodata68k + ID_id_BytesPerBlock, 512);
    m68k_write_memory_32(infodata68k + ID_id_DiskType, ID_DOS_DISK);
    /* RAM: is always exactly full on AmigaOS 3.1, in 1K blocks and without a
     * unit (probe dos/ramfree; Fish 508 DirWork shows "0 Bytes Free") */
    if (path_in_ram_disk(lock->linux_path)) {
        uint32_t used = _dos_dir_blocks(vfs_get_drive_path("RAM"), 0);

        m68k_write_memory_32(infodata68k + ID_id_UnitNumber, 0xffffffffu);
        m68k_write_memory_32(infodata68k + ID_id_NumBlocks, used);
        m68k_write_memory_32(infodata68k + ID_id_NumBlocksUsed, used);
        m68k_write_memory_32(infodata68k + ID_id_BytesPerBlock, 1024);
    }
    /* the volume's DosList node, as on AmigaOS 3.1 (probe dos/infovol;
     * Fish IInfo prints its name) */
    {
        char amiga[PATH_MAX];
        uint32_t vol = 0;
        if (vfs_path_to_amiga(lock->linux_path, amiga, sizeof(amiga))) {
            char *c = strchr(amiga, ':');
            if (c) {
                *c = 0;
                vol = _dos_volume_node(amiga);
            }
        }
        m68k_write_memory_32(infodata68k + ID_id_VolumeNode, vol >> 2);
    }
    m68k_write_memory_32(infodata68k + ID_id_InUse, 0);
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_info(): success, bytes=%llu, free=%llu\n",
            (unsigned long long)total, (unsigned long long)freeb);
    return 1;
}

/* Check if two locks refer to the same object */
int _dos_samelock(uint32_t lock1_id, uint32_t lock2_id)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_samelock(): lock1=%d, lock2=%d\n", lock1_id, lock2_id);
    
    if (lock1_id == lock2_id) return 0; /* LOCK_SAME */
    
    lock_entry_t *lock1 = _lock_get(lock1_id);
    lock_entry_t *lock2 = _lock_get(lock2_id);
    
    if (!lock1 || !lock2) return -1; /* LOCK_DIFFERENT */
    
    struct stat st1, st2;
    if (stat(lock1->linux_path, &st1) != 0) return -1;
    if (stat(lock2->linux_path, &st2) != 0) return -1;
    
    if (st1.st_dev == st2.st_dev && st1.st_ino == st2.st_ino) {
        return 0; /* LOCK_SAME */
    }
    
    /* the same Amiga volume (lxa's volumes may span host file systems:
     * SYS: is several host directories, RAM: may share /tmp with them) */
    {
        char a1[PATH_MAX], a2[PATH_MAX];
        if (vfs_path_to_amiga(lock1->linux_path, a1, sizeof(a1)) &&
            vfs_path_to_amiga(lock2->linux_path, a2, sizeof(a2))) {
            char *c1 = strchr(a1, ':'), *c2 = strchr(a2, ':');
            if (c1 && c2) {
                *c1 = *c2 = '\0';
                return strcasecmp(a1, a2) == 0 ? 1 : -1;   /* LOCK_SAME_VOLUME */
            }
        }
    }

    if (st1.st_dev == st2.st_dev) {
        return 1; /* LOCK_SAME_VOLUME */
    }

    return -1; /* LOCK_DIFFERENT */
}

/* Get parent directory of a lock */
uint32_t _dos_parentdir(uint32_t lock_id)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_parentdir(): lock_id=%d\n", lock_id);
    
    lock_entry_t *lock = _lock_get(lock_id);
    g_dos_last_error = 0;
    if (!lock) {
        g_dos_last_error = ERROR_INVALID_LOCK;
        return 0;
    }

    /* The root of a volume has no parent: ParentDir() returns 0 */
    if (vfs_is_volume_root(lock->linux_path)) {
        return 0;
    }
    
    /* Find parent path (linux) */
    char parent_path[PATH_MAX];
    strncpy(parent_path, lock->linux_path, sizeof(parent_path) - 1);
    
    char *last_slash = strrchr(parent_path, '/');
    if (!last_slash || last_slash == parent_path) {
        /* Already at root */
        return 0;
    }
    *last_slash = '\0';

    
    /* Find parent path (amiga) */
    char parent_amiga[PATH_MAX];
    strncpy(parent_amiga, lock->amiga_path, sizeof(parent_amiga) - 1);
    
    /* Amiga paths use / or : as separators */
    char *last_sep = strrchr(parent_amiga, '/');
    char *colon = strchr(parent_amiga, ':');
    if (last_sep) {
        *last_sep = '\0';
    } else if (colon && colon[1] != '\0') {
        /* Path is like "SYS:dir" - parent is "SYS:" */
        colon[1] = '\0';
    } else if (!vfs_path_to_amiga(parent_path, parent_amiga, sizeof(parent_amiga))) {
        /* "ASSIGN:" itself, on a host directory outside every volume: it
         * is the root of its own namespace.  Walking on into the host file
         * system exposed host paths (Fred Fish ARPTools L built a 300-byte
         * path from them and overwrote its IORequest - Phase 237). */
        return 0;
    }
    
    /* Create lock for parent */
    int new_lock_id = _lock_alloc();
    if (new_lock_id == 0) return 0;
    
    lock_entry_t *new_lock = &g_locks[new_lock_id];
    strncpy(new_lock->linux_path, parent_path, sizeof(new_lock->linux_path) - 1);
    strncpy(new_lock->amiga_path, parent_amiga, sizeof(new_lock->amiga_path) - 1);
    new_lock->is_dir = true;
    new_lock->dir = NULL;
    new_lock->access_mode = SHARED_LOCK;
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_parentdir(): parent=%s, amiga=%s, new_lock_id=%d\n", parent_path, parent_amiga, new_lock_id);
    return _lock_export(new_lock_id);
}

/* Create a directory */
uint32_t _dos_createdir(uint32_t name68k)
{
    char *amiga_path = _mgetstr(name68k);
    char linux_path[PATH_MAX];
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_createdir(): amiga_path=%s\n", amiga_path);
    
    if (!vfs_resolve_path(amiga_path, linux_path, sizeof(linux_path))) {
        _dos_path2linux(amiga_path, linux_path, sizeof(linux_path));
    }
    
    if (mkdir(linux_path, 0755) != 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_createdir(): mkdir failed: %s\n", strerror(errno));
        /* A plain file in the parent position: the handler reports
         * ERROR_OBJECT_WRONG_TYPE (verified on AmigaOS 3.1). */
        int err = errno;
        struct stat st;

        errno = err;
        g_dos_last_error = (err == ENOTDIR) ? ERROR_OBJECT_WRONG_TYPE : errno2Amiga();
        /* FastFileSystem looks at the locks of the existing object first
         * (probe dos/fhlocks) */
        if (err == EEXIST && !path_in_ram_disk(linux_path) && stat(linux_path, &st) == 0 &&
            _lock_collides(st.st_dev, st.st_ino, SHARED_LOCK))
            g_dos_last_error = ERROR_OBJECT_IN_USE;
        return 0;
    }
    if (path_in_ram_disk(linux_path))
        _note_created(linux_path);
    
    /* Return a lock on the new directory */
    int lock_id = _lock_alloc();
    if (lock_id == 0) return 0;
    
    lock_entry_t *lock = &g_locks[lock_id];
    strncpy(lock->linux_path, linux_path, sizeof(lock->linux_path) - 1);
    strncpy(lock->amiga_path, amiga_path, sizeof(lock->amiga_path) - 1);
    lock->is_dir = true;
    lock->dir = NULL;
    lock->access_mode = EXCLUSIVE_LOCK;

    if (g_notify_active) {
        if (path_in_ram_disk(linux_path))
            _notify_parent(linux_path);
        _notify_sync();
    }
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_createdir(): success, lock_id=%d\n", lock_id);
    return _lock_export(lock_id);
}

/* Delete a file or directory */
int _dos_deletefile(uint32_t name68k)
{
    char *amiga_path = _mgetstr(name68k);
    char linux_path[PATH_MAX];
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_deletefile(): amiga_path=%s\n", amiga_path);

    if (_port_of_path(amiga_path)) {
        g_dos_last_error = 0;
        return 0;
    }
    
    if (!vfs_resolve_path(amiga_path, linux_path, sizeof(linux_path))) {
        _dos_path2linux(amiga_path, linux_path, sizeof(linux_path));
    }
    
    struct stat st;
    if (lstat(linux_path, &st) != 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_deletefile(): stat failed: %s\n", strerror(errno));
        g_dos_last_error = (errno == ENOTDIR) ? ERROR_OBJECT_WRONG_TYPE : errno2Amiga();
        return 0;
    }
    
    /* AmigaOS 3.1 (Tests/Probes/dos/locks): an object that is locked or
     * open, or protected from deletion, is not deleted */
    if (_object_in_use(st.st_dev, st.st_ino, true, 0, 0)) {
        g_dos_last_error = ERROR_OBJECT_IN_USE;
        return 0;
    }
    if (_amiga_protection_path(linux_path, st.st_mode) & FIBF_DELETE) {
        g_dos_last_error = ERROR_DELETE_PROTECTED;
        return 0;
    }

    int result;
    if (S_ISDIR(st.st_mode)) {
        result = rmdir(linux_path);
    } else {
        result = unlink(linux_path);
    }
    
    if (result != 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_deletefile(): delete failed: %s\n", strerror(errno));
        /* Linux may report EEXIST for a non-empty directory */
        g_dos_last_error = (errno == EEXIST) ? ERROR_DIRECTORY_NOT_EMPTY : errno2Amiga();
        return 0;
    }

    if (!S_ISDIR(st.st_mode)) {
        char sidecar[PATH_MAX + 32];
        if (snprintf(sidecar, sizeof(sidecar), "%s.amiga.readlink", linux_path) < (int)sizeof(sidecar)) {
            unlink(sidecar);
        }
    }

    if (g_notify_active) {
        _notify_file(linux_path);
        _notify_sync();
    }

    DPRINTF(LOG_DEBUG, "lxa: _dos_deletefile(): success\n");
    return 1;
}

/* Rename a file or directory */
int _dos_rename(uint32_t old68k, uint32_t new68k)
{
    char *old_amiga = _mgetstr(old68k);
    char *new_amiga = _mgetstr(new68k);
    char old_linux[PATH_MAX], new_linux[PATH_MAX];
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_rename(): old=%s, new=%s\n", old_amiga, new_amiga);
    
    if (!vfs_resolve_path(old_amiga, old_linux, sizeof(old_linux))) {
        _dos_path2linux(old_amiga, old_linux, sizeof(old_linux));
    }
    if (!vfs_resolve_path(new_amiga, new_linux, sizeof(new_linux))) {
        _dos_path2linux(new_amiga, new_linux, sizeof(new_linux));
    }
    
    {
        /* AmigaOS 3.1 semantics: the source must exist and must not be held
         * exclusively (exclusive lock or MODE_NEWFILE handle), and an
         * existing target is never replaced (ERROR_OBJECT_EXISTS) */
        struct stat st_old, st_new;
        uint32_t err = 0;

        if (stat(old_linux, &st_old) != 0)
            err = ERROR_OBJECT_NOT_FOUND;
        else if (_object_in_use(st_old.st_dev, st_old.st_ino, false, 0, 0))
            err = ERROR_OBJECT_IN_USE;
        else if (stat(new_linux, &st_new) == 0 &&
                 !(st_new.st_dev == st_old.st_dev && st_new.st_ino == st_old.st_ino))
            err = ERROR_OBJECT_EXISTS;
        else if (S_ISDIR(st_old.st_mode)) {
            /* a directory cannot move into itself (ERROR_OBJECT_IN_USE on 3.1) */
            size_t ol = strlen(old_linux);
            if (strncmp(new_linux, old_linux, ol) == 0 && new_linux[ol] == '/')
                err = ERROR_OBJECT_IN_USE;
        }

        if (err) {
            g_dos_last_error = err;
            return 0;
        }
    }

    {
        /* a case-only rename: the case-insensitive lookup found the source
         * itself; rename to the name as given */
        struct stat st_old, st_new;
        if (stat(old_linux, &st_old) == 0 && stat(new_linux, &st_new) == 0 &&
            st_old.st_dev == st_new.st_dev && st_old.st_ino == st_new.st_ino) {
            const char *base = new_amiga + strlen(new_amiga);
            char *slash = strrchr(new_linux, '/');
            while (base > new_amiga && base[-1] != '/' && base[-1] != ':')
                base--;
            if (slash && *base && (size_t)(slash - new_linux) + 1 + strlen(base) < sizeof(new_linux))
                strcpy(slash + 1, base);
        }
    }

    if (rename(old_linux, new_linux) != 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_rename(): rename failed: %s\n", strerror(errno));
        g_dos_last_error = errno2Amiga();
        return 0;
    }
    
    if (g_notify_active) {
        bool ram = path_in_ram_disk(new_linux);

        if (!ram)
            _notify_parent(old_linux);
        _notify_file(old_linux);
        if (!ram)
            _notify_parent(new_linux);
        _notify_file(new_linux);
        _notify_sync();
    }

    DPRINTF(LOG_DEBUG, "lxa: _dos_rename(): success\n");
    return 1;
}

/* Get path name from lock */
int _dos_namefromlock(uint32_t lock_id, uint32_t buf68k, uint32_t buflen)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_namefromlock(): lock_id=%d\n", lock_id);
    
    lock_entry_t *lock = _lock_get(lock_id);
    if (!lock) {
        g_dos_last_error = ERROR_OBJECT_NOT_FOUND;
        return 0;
    }
    
    /* AmigaOS names the object by its volume and its real name (case as
     * stored), whatever path was used to lock it (an assign, other case);
     * the path stored in the lock is the fallback */
    char canonical[PATH_MAX];
    const char *path = lock->amiga_path;
    if (lock->linux_path[0] && vfs_path_to_amiga(lock->linux_path, canonical, sizeof(canonical)))
        path = canonical;
    size_t len = strlen(path);
    if (len >= buflen) {
        g_dos_last_error = ERROR_LINE_TOO_LONG;
        return 0;
    }
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_namefromlock(): returning '%s'\n", path);
    
    for (size_t i = 0; i < len; i++) {
        m68k_write_memory_8(buf68k + i, path[i]);
    }
    m68k_write_memory_8(buf68k + len, '\0');
    
    return 1;
}

/*
 * Phase 4: Metadata operations
 */

/* Amiga protection bits from dos/dos.h (inverted logic - bit SET = protection denied) 
 * 
 * Layout:
 *   Bits 0-3:  Basic owner RWED (Read, Write, Execute, Delete)
 *   Bits 4-7:  Special flags (Archive, Pure, Script, Hold)
 *   Bits 8-11: Group RWED
 *   Bits 12-15: Other RWED
 */
#define FIBB_DELETE       0   /* Owner: delete */
#define FIBB_EXECUTE      1   /* Owner: execute */
#define FIBB_WRITE        2   /* Owner: write */
#define FIBB_READ         3   /* Owner: read */
#define FIBB_ARCHIVE      4   /* Archived bit */
#define FIBB_PURE         5   /* Pure bit (reentrant executable) */
#define FIBB_SCRIPT       6   /* Script bit */
#define FIBB_HOLD         7   /* Hold bit */
#define FIBB_GRP_DELETE   8   /* Group: delete */
#define FIBB_GRP_EXECUTE  9   /* Group: execute */
#define FIBB_GRP_WRITE    10  /* Group: write */
#define FIBB_GRP_READ     11  /* Group: read */
#define FIBB_OTR_DELETE   12  /* Other: delete */
#define FIBB_OTR_EXECUTE  13  /* Other: execute */
#define FIBB_OTR_WRITE    14  /* Other: write */
#define FIBB_OTR_READ     15  /* Other: read */

/* Set file protection bits (Amiga -> Linux mapping) */
int _dos_setprotection(uint32_t name68k, uint32_t protect)
{
    char *amiga_path = _mgetstr(name68k);
    char linux_path[PATH_MAX];
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_setprotection(): amiga_path=%s, protect=0x%08x\n", amiga_path, protect);
    
    if (!vfs_resolve_path(amiga_path, linux_path, sizeof(linux_path))) {
        _dos_path2linux(amiga_path, linux_path, sizeof(linux_path));
    }
    
    /* Amiga protection bits are inverted (bit SET = permission denied)
     * Map to Unix permissions:
     * - Basic owner bits (0-3) map to user rwx
     * - Group bits (8-11) map to group rwx  
     * - Other bits (12-15) map to other rwx
     * - Delete bit controls write permission
     */
    mode_t mode = 0;
    
    /* Owner permissions (inverted Amiga bits - bit clear means permission granted) */
    if (!(protect & (1 << FIBB_READ)))    mode |= S_IRUSR;
    if (!(protect & (1 << FIBB_WRITE)))   mode |= S_IWUSR;
    if (!(protect & (1 << FIBB_EXECUTE))) mode |= S_IXUSR;
    
    /* Group permissions */
    if (!(protect & (1 << FIBB_GRP_READ)))    mode |= S_IRGRP;
    if (!(protect & (1 << FIBB_GRP_WRITE)))   mode |= S_IWGRP;
    if (!(protect & (1 << FIBB_GRP_EXECUTE))) mode |= S_IXGRP;
    
    /* Other permissions */
    if (!(protect & (1 << FIBB_OTR_READ)))    mode |= S_IROTH;
    if (!(protect & (1 << FIBB_OTR_WRITE)))   mode |= S_IWOTH;
    if (!(protect & (1 << FIBB_OTR_EXECUTE))) mode |= S_IXOTH;
    
    /* If no permissions set, default to rw-r--r-- */
    if (mode == 0) mode = 0644;
    
    /* keep the exact Amiga bits (h/s/p/a, rwed) in an xattr; writing a
     * user xattr needs write permission, so set it before the chmod */
    {
        char buf[16];
        struct stat st;
        if (stat(linux_path, &st) == 0 && !(st.st_mode & S_IWUSR))
            chmod(linux_path, (st.st_mode & 07777) | S_IWUSR);
        snprintf(buf, sizeof(buf), "%08x", protect);
        if (protect == 0)
            removexattr(linux_path, "user.amiga.protection");
        else if (setxattr(linux_path, "user.amiga.protection", buf, strlen(buf), 0) == 0)
        {
            /* The stored bits decide; the host file stays readable (a
             * read protected file still opens, Read() fails), and on the
             * RAM disk writable: ram-handler ignores the bit (probe
             * dos/fhlocks) */
            mode |= S_IRUSR;
            if (path_in_ram_disk(linux_path))
                mode |= S_IWUSR;
        }
    }

    if (chmod(linux_path, mode) != 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_setprotection(): chmod failed: %s\n", strerror(errno));
        return 0;
    }
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_setprotection(): success, mode=0%03o\n", mode);
    return 1;
}

/* Set file comment (stored as xattr or sidecar file) */
int _dos_setcomment(uint32_t name68k, uint32_t comment68k)
{
    char *amiga_path = _mgetstr(name68k);
    char *comment = _mgetstr(comment68k);
    char linux_path[PATH_MAX];
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_setcomment(): amiga_path=%s, comment=%s\n", amiga_path, comment);
    
    if (!vfs_resolve_path(amiga_path, linux_path, sizeof(linux_path))) {
        _dos_path2linux(amiga_path, linux_path, sizeof(linux_path));
    }
    
    /* Check if file exists first */
    struct stat st;
    if (stat(linux_path, &st) != 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_setcomment(): file not found: %s\n", linux_path);
        return 0;
    }
    
    /* Try to use extended attributes first (Linux native) */
    #ifdef HAVE_XATTR
    if (comment && strlen(comment) > 0) {
        if (setxattr(linux_path, "user.amiga.comment", comment, strlen(comment), 0) == 0) {
            DPRINTF(LOG_DEBUG, "lxa: _dos_setcomment(): set xattr success\n");
            return 1;
        }
    } else {
        /* Empty comment = remove xattr */
        removexattr(linux_path, "user.amiga.comment");
        return 1;
    }
    #endif
    
    /* Fallback: use sidecar file (.comment extension) */
    char sidecar_path[PATH_MAX + 10];
    snprintf(sidecar_path, sizeof(sidecar_path), "%s.comment", linux_path);
    
    if (comment && strlen(comment) > 0) {
        FILE *f = fopen(sidecar_path, "w");
        if (!f) {
            DPRINTF(LOG_DEBUG, "lxa: _dos_setcomment(): failed to create sidecar: %s\n", strerror(errno));
            return 0;
        }
        fprintf(f, "%s", comment);
        fclose(f);
        DPRINTF(LOG_DEBUG, "lxa: _dos_setcomment(): sidecar created\n");
    } else {
        /* Empty comment = delete sidecar */
        unlink(sidecar_path);
    }
    
    return 1;
}

int _dos_setfiledate(uint32_t name68k, uint32_t date68k, uint32_t err68k)
{
    char *amiga_path = _mgetstr(name68k);
    char linux_path[PATH_MAX];
    struct stat st;
    struct timespec times[2];
    time_t unix_time;

    DPRINTF(LOG_DEBUG, "lxa: _dos_setfiledate(): amiga_path=%s, date=0x%08x\n",
            amiga_path ? amiga_path : "NULL", date68k);

    if (!amiga_path || !date68k)
    {
        m68k_write_memory_32(err68k, ERROR_REQUIRED_ARG_MISSING);
        return 0;
    }

    if (!_resolve_amiga_path_host(amiga_path, linux_path, sizeof(linux_path)))
    {
        m68k_write_memory_32(err68k, ERROR_OBJECT_NOT_FOUND);
        return 0;
    }

    if (stat(linux_path, &st) != 0)
    {
        m68k_write_memory_32(err68k, errno2Amiga());
        return 0;
    }

    unix_time = _datestamp68k_to_unix_time(date68k);
    times[0].tv_sec = st.st_atime;
    times[0].tv_nsec = 0;
    times[1].tv_sec = unix_time;
    times[1].tv_nsec = (long)((m68k_read_memory_32(date68k + 8) % 50U) * 20000000U);

    if (utimensat(AT_FDCWD, linux_path, times, 0) != 0)
    {
        m68k_write_memory_32(err68k, errno2Amiga());
        return 0;
    }

    if (g_notify_active)
    {
        if (path_in_ram_disk(linux_path))
            _notify_file(linux_path);
        _notify_sync();
    }

    m68k_write_memory_32(err68k, 0);
    return 1;
}

int _dos_readlink(uint32_t path68k, uint32_t buffer68k, uint32_t size, uint32_t err68k)
{
    char *amiga_path = _mgetstr(path68k);
    char linux_path[PATH_MAX];
    char target[PATH_MAX];
    char sidecar[PATH_MAX + 32];
    ssize_t len;

    DPRINTF(LOG_DEBUG, "lxa: _dos_readlink(): amiga_path=%s, size=%u\n",
            amiga_path ? amiga_path : "NULL", size);

    if (!amiga_path || !buffer68k || size == 0)
    {
        m68k_write_memory_32(err68k, ERROR_REQUIRED_ARG_MISSING);
        return -1;
    }

    if (!_resolve_amiga_path_host(amiga_path, linux_path, sizeof(linux_path)))
    {
        const char *slash = strrchr(amiga_path, '/');
        if (slash)
        {
            char parent_amiga[PATH_MAX];
            char parent_linux[PATH_MAX];
            size_t parent_len = (size_t)(slash - amiga_path);
            if (parent_len >= sizeof(parent_amiga))
                parent_len = sizeof(parent_amiga) - 1;
            memcpy(parent_amiga, amiga_path, parent_len);
            parent_amiga[parent_len] = '\0';

            if (!_resolve_amiga_path_host(parent_amiga, parent_linux, sizeof(parent_linux)))
            {
                m68k_write_memory_32(err68k, ERROR_OBJECT_NOT_FOUND);
                return -1;
            }

            if (snprintf(linux_path, sizeof(linux_path), "%s/%s", parent_linux, slash + 1) >= (int)sizeof(linux_path))
            {
                m68k_write_memory_32(err68k, ERROR_BAD_STREAM_NAME);
                return -1;
            }
        }
        else
        {
            m68k_write_memory_32(err68k, ERROR_OBJECT_NOT_FOUND);
            return -1;
        }
    }

    len = readlink(linux_path, target, sizeof(target) - 1);
    if (len < 0)
    {
        /* EINVAL: an object that is no link (probe dos/links) */
        m68k_write_memory_32(err68k, errno == EINVAL ? ERROR_OBJECT_NOT_FOUND : errno2Amiga());
        return -1;
    }

    target[len] = '\0';

    if (snprintf(sidecar, sizeof(sidecar), "%s.amiga.readlink", linux_path) < (int)sizeof(sidecar)) {
        FILE *f = fopen(sidecar, "r");
        if (f) {
            len = fread(target, 1, sizeof(target) - 1, f);
            fclose(f);
            while (len > 0 && (target[len - 1] == '\n' || target[len - 1] == '\r'))
                len--;
            target[len] = '\0';
        }
    }

    if ((size_t)len >= size)
    {
        m68k_write_memory_32(err68k, ERROR_BUFFER_OVERFLOW);
        return -2;
    }

    for (ssize_t i = 0; i <= len; i++)
        m68k_write_memory_8(buffer68k + (uint32_t)i, (uint8_t)target[i]);

    m68k_write_memory_32(err68k, 0);
    return (int)len;
}

int _dos_makelink(uint32_t name68k, uint32_t dest_param, int32_t soft, uint32_t err68k)
{
    char *name = _mgetstr(name68k);
    char name_linux[PATH_MAX];
    int result;

    DPRINTF(LOG_DEBUG, "lxa: _dos_makelink(): name=%s, dest=0x%08x, soft=%d\n",
            name ? name : "NULL", dest_param, soft);

    if (!name)
    {
        m68k_write_memory_32(err68k, ERROR_REQUIRED_ARG_MISSING);
        return 0;
    }

    if (!_resolve_amiga_path_host(name, name_linux, sizeof(name_linux)))
    {
        const char *slash = strrchr(name, '/');
        if (slash)
        {
            char parent_amiga[PATH_MAX];
            char parent_linux[PATH_MAX];
            size_t parent_len = (size_t)(slash - name);
            if (parent_len >= sizeof(parent_amiga))
                parent_len = sizeof(parent_amiga) - 1;
            memcpy(parent_amiga, name, parent_len);
            parent_amiga[parent_len] = '\0';

            if (!_resolve_amiga_path_host(parent_amiga, parent_linux, sizeof(parent_linux)))
            {
                m68k_write_memory_32(err68k, ERROR_OBJECT_NOT_FOUND);
                return 0;
            }

            if (snprintf(name_linux, sizeof(name_linux), "%s/%s", parent_linux, slash + 1) >= (int)sizeof(name_linux))
            {
                m68k_write_memory_32(err68k, ERROR_BAD_STREAM_NAME);
                return 0;
            }
        }
        else
        {
            m68k_write_memory_32(err68k, ERROR_OBJECT_NOT_FOUND);
            return 0;
        }
    }

    if (soft == LINK_SOFT)
    {
        char *dest_name = _mgetstr(dest_param);
        char dest_linux[PATH_MAX];
        char sidecar[PATH_MAX + 32];

        if (!dest_name)
        {
            m68k_write_memory_32(err68k, ERROR_REQUIRED_ARG_MISSING);
            return 0;
        }

        if (!_resolve_amiga_path_host(dest_name, dest_linux, sizeof(dest_linux)))
        {
            strncpy(dest_linux, dest_name, sizeof(dest_linux) - 1);
            dest_linux[sizeof(dest_linux) - 1] = '\0';
        }

        result = symlink(dest_linux, name_linux);
        if (result == 0)
        {
            if (snprintf(sidecar, sizeof(sidecar), "%s.amiga.readlink", name_linux) < (int)sizeof(sidecar)) {
                FILE *f = fopen(sidecar, "w");
                if (f) {
                    fwrite(dest_name, 1, strlen(dest_name), f);
                    fclose(f);
                }
            }
        }
    }
    else
    {
        uint32_t lock_id = dest_param;
        lock_entry_t *lock = _lock_get(lock_id);

        if (!lock)
        {
            m68k_write_memory_32(err68k, ERROR_INVALID_LOCK);
            return 0;
        }

        result = link(lock->linux_path, name_linux);
    }

    if (result != 0)
    {
        /* A host filesystem without soft links (FAT, or Windows without
         * Developer Mode or admin rights) is a handler that does not
         * implement them, as 3.1's ram-handler answers. */
        if (soft == LINK_SOFT && (errno == EPERM || errno == ENOTSUP))
            m68k_write_memory_32(err68k, ERROR_NOT_IMPLEMENTED);
        else
            m68k_write_memory_32(err68k, errno2Amiga());
        return 0;
    }

    m68k_write_memory_32(err68k, 0);
    return 1;
}

/*
 * Phase 7: Assignment System
 *
 * These functions handle assign operations. Assigns are managed by the VFS
 * layer, and these functions bridge the m68k emucalls to VFS.
 */

/* Add or replace an assign */
int _dos_assign_add(uint32_t name68k, uint32_t path68k, uint32_t type)
{
    char *name = _mgetstr(name68k);
    char *path = _mgetstr(path68k);
    char linux_path[PATH_MAX];
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_assign_add(): name=%s, path=%s, type=%d\n", 
            name ? name : "NULL", path ? path : "NULL", type);
    
    if (!name || strlen(name) == 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_assign_add(): invalid name\n");
        return 0;
    }
    
    /* Determine if we received a Linux path or an Amiga path.
     * Linux paths start with '/' while Amiga paths contain ':'
     * Note: NameFromLock currently returns Linux paths, while
     * AssignLate/AssignPath pass Amiga paths directly.
     */
    if (path && strlen(path) > 0) {
        if (path[0] == '/') {
            /* Already a Linux path - use it directly */
            strncpy(linux_path, path, sizeof(linux_path));
            linux_path[sizeof(linux_path) - 1] = '\0';
            DPRINTF(LOG_DEBUG, "lxa: _dos_assign_add(): using Linux path directly: %s\n", linux_path);
        } else {
            /* Amiga path - resolve to Linux */
            if (!vfs_resolve_path(path, linux_path, sizeof(linux_path))) {
                _dos_path2linux(path, linux_path, sizeof(linux_path));
            }
            DPRINTF(LOG_DEBUG, "lxa: _dos_assign_add(): resolved Amiga path to: %s\n", linux_path);
        }
        
        /* Verify the path exists */
        struct stat st;
        if (stat(linux_path, &st) != 0) {
            DPRINTF(LOG_DEBUG, "lxa: _dos_assign_add(): path not found: %s (errno=%d)\n", linux_path, errno);
            return 0;
        }
        
        /* For directory assigns, ensure it's actually a directory */
        if (!S_ISDIR(st.st_mode)) {
            DPRINTF(LOG_DEBUG, "lxa: _dos_assign_add(): not a directory: %s\n", linux_path);
            return 0;
        }
    } else {
        DPRINTF(LOG_DEBUG, "lxa: _dos_assign_add(): empty path\n");
        linux_path[0] = '\0';
    }
    
    if (type == 3) {
        if (vfs_assign_add_path(name, linux_path)) {
            DPRINTF(LOG_DEBUG, "lxa: _dos_assign_add(): add-path success\n");
            return 1;
        }

        DPRINTF(LOG_DEBUG, "lxa: _dos_assign_add(): add-path failed\n");
        return 0;
    }

    /* type: 0 = ASSIGN_LOCK, 1 = ASSIGN_LATE, 2 = ASSIGN_PATH */
    assign_type_t atype = (type <= 2) ? (assign_type_t)type : ASSIGN_LOCK;

    DPRINTF(LOG_DEBUG, "lxa: _dos_assign_add(): calling vfs_assign_add(name=%s, linux_path=%s, atype=%d)\n",
            name, linux_path, atype);

    if (vfs_assign_add(name, linux_path, atype)) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_assign_add(): success\n");
        return 1;
    }
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_assign_add(): vfs_assign_add failed\n");
    return 0;
}

/* Remove an assign */
int _dos_assign_remove(uint32_t name68k)
{
    char *name = _mgetstr(name68k);
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_assign_remove(): name=%s\n", name ? name : "NULL");
    
    if (!name || strlen(name) == 0) {
        return 0;
    }
    
    if (vfs_assign_remove(name)) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_assign_remove(): success\n");
        return 1;
    }
    
    return 0;
}

/* One assign: returns its type + 1 (1 lock, 2 late, 3 path; 0 if there is
 * no such assign) and writes its directories as Amiga paths, each
 * NUL-terminated, the list ended by an empty string (C:Assign, Phase 221). */
int _dos_assign_info(uint32_t name68k, uint32_t buf68k, uint32_t buflen)
{
    char *name = _mgetstr(name68k);
    const char *paths[32];
    char amiga[PATH_MAX];
    uint32_t offset = 0;
    int count, i;

    if (!name || !name[0] || !vfs_assign_exists(name))
        return 0;
    count = vfs_assign_get_paths(name, paths, 32);
    for (i = 0; i < count && buf68k; i++) {
        const char *p = paths[i];
        size_t len;
        if (!p)
            continue;
        if (_linux_path_to_amiga(p, amiga, sizeof(amiga)))
            p = amiga;
        len = strlen(p);
        if (offset + len + 2 >= buflen)
            break;
        for (size_t j = 0; j < len; j++)
            m68k_write_memory_8(buf68k + offset++, p[j]);
        m68k_write_memory_8(buf68k + offset++, 0);
    }
    if (buf68k && offset < buflen)
        m68k_write_memory_8(buf68k + offset, 0);
    return (int)vfs_assign_get_type(name) + 1;
}

/* List assigns - returns count and writes packed strings to buffer */
/* Phase 237c: the entries of the dos DosList - devices (drives), their
 * volumes and the assigns - as "D<name>\0V<name>\0A<name>\0...\0". */
int _dos_device_list(uint32_t buf68k, uint32_t buflen)
{
    const char *drives[64], *names[64], *paths[64];
    int nd = vfs_drive_list(drives, 64);
    int na = vfs_assign_list(names, paths, 64);
    uint32_t off = 0;
    int count = 0;

    #define PUT(t, str) do { size_t l_ = strlen(str); \
        if (off + l_ + 3 >= buflen) goto full; \
        m68k_write_memory_8(buf68k + off++, (t)); \
        for (size_t j_ = 0; j_ < l_; j_++) m68k_write_memory_8(buf68k + off++, (str)[j_]); \
        m68k_write_memory_8(buf68k + off++, 0); count++; } while (0)

    if (!buf68k || buflen < 4)
        return nd * 2 + na;
    for (int i = 0; i < nd; i++)
        PUT('D', drives[i]);
    for (int i = 0; i < nd; i++)
        PUT('V', vfs_volume_of(drives[i]));
    for (int i = 0; i < na; i++)
        PUT('A', names[i]);
full:
    #undef PUT
    m68k_write_memory_8(buf68k + off, 0);
    return count;
}

int _dos_assign_list(uint32_t buf68k, uint32_t buflen)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_assign_list(): buf=0x%08x, buflen=%d\n", buf68k, buflen);
    
    /* Get list of assigns from VFS */
    const char *names[64];
    const char *paths[64];
    char amiga_paths[64][PATH_MAX];
    int count = vfs_assign_list(names, paths, 64);
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_assign_list(): got %d assigns\n", count);
    
    if (buf68k == 0 || buflen == 0) {
        /* Just return the count */
        return count;
    }
    
    /* Write assigns to buffer as: name\0path\0name\0path\0...\0\0 */
    uint32_t offset = 0;
    int written = 0;
    
    for (int i = 0; i < count && offset < buflen - 2; i++) {
        size_t name_len = strlen(names[i]);
        const char *path = paths[i];
        size_t path_len;

        if (path && path[0] != '\0') {
            if (_linux_path_to_amiga(path, amiga_paths[i], sizeof(amiga_paths[i]))) {
                path = amiga_paths[i];
            }
        }

        path_len = path ? strlen(path) : 0;
        
        if (offset + name_len + 1 + path_len + 1 >= buflen - 1) {
            break; /* No more space */
        }
        
        /* Write name */
        for (size_t j = 0; j < name_len; j++) {
            m68k_write_memory_8(buf68k + offset++, names[i][j]);
        }
        m68k_write_memory_8(buf68k + offset++, '\0');
        
        /* Write path */
        if (path) {
            for (size_t j = 0; j < path_len; j++) {
                m68k_write_memory_8(buf68k + offset++, path[j]);
            }
        }
        m68k_write_memory_8(buf68k + offset++, '\0');
        
        written++;
    }
    
    /* Terminate with extra NUL */
    m68k_write_memory_8(buf68k + offset, '\0');
    
    return written;
}

static uint32_t _dos_make_lock_for_path(const char *linux_path, const char *amiga_path)
{
    struct stat st;
    int lock_id;
    lock_entry_t *lock;

    if (!linux_path || stat(linux_path, &st) != 0) {
        return 0;
    }

    lock_id = _lock_alloc();
    if (lock_id == 0) {
        return 0;
    }

    lock = &g_locks[lock_id];
    strncpy(lock->linux_path, linux_path, sizeof(lock->linux_path) - 1);
    lock->linux_path[sizeof(lock->linux_path) - 1] = '\0';

    if (amiga_path && amiga_path[0] != '\0') {
        strncpy(lock->amiga_path, amiga_path, sizeof(lock->amiga_path) - 1);
        lock->amiga_path[sizeof(lock->amiga_path) - 1] = '\0';
    } else {
        if (!_linux_path_to_amiga(linux_path, lock->amiga_path, sizeof(lock->amiga_path))) {
            strncpy(lock->amiga_path, linux_path, sizeof(lock->amiga_path) - 1);
            lock->amiga_path[sizeof(lock->amiga_path) - 1] = '\0';
        }
    }

    lock->is_dir = S_ISDIR(st.st_mode);
    lock->dir = NULL;
    return _lock_export(lock_id);
}

int _dos_assign_remove_path(uint32_t name68k, uint32_t path68k)
{
    char *name = _mgetstr(name68k);
    char *path = _mgetstr(path68k);
    char linux_path[PATH_MAX];

    if (!name || !path || name[0] == '\0' || path[0] == '\0') {
        return 0;
    }

    if (path[0] == '/') {
        strncpy(linux_path, path, sizeof(linux_path) - 1);
        linux_path[sizeof(linux_path) - 1] = '\0';
    } else {
        _dos_path2linux(path, linux_path, sizeof(linux_path));
    }

    return vfs_assign_remove_path(name, linux_path) ? 1 : 0;
}

int _dos_getdevproc(uint32_t name68k, uint32_t dp68k, uint32_t err68k)
{
    char *name = _mgetstr(name68k);
    char volume[64];
    const char *colon;
    uint32_t index = 0;
    uint32_t lock_id = 0;
    char amiga_root[PATH_MAX];
    char linux_path[PATH_MAX];
    uint32_t flags = 0;

    if (err68k) {
        m68k_write_memory_32(err68k, ERROR_OBJECT_NOT_FOUND);
    }

    if (!name || !dp68k) {
        return 0;
    }

    colon = strchr(name, ':');
    if (!colon) {
        strncpy(volume, name, sizeof(volume) - 1);
        volume[sizeof(volume) - 1] = '\0';
    } else {
        size_t len = (size_t)(colon - name);
        if (len >= sizeof(volume)) {
            len = sizeof(volume) - 1;
        }
        memcpy(volume, name, len);
        volume[len] = '\0';
    }

    if (m68k_read_memory_32(dp68k + DVP_DVP_DEVNODE) != 0) {
        index = m68k_read_memory_32(dp68k + DVP_DVP_DEVNODE);
    }

    if (vfs_assign_exists(volume)) {
        const char *paths[64];
        int count = vfs_assign_get_paths(volume, paths, 64);

        if ((int)index >= count) {
            if (err68k) {
                m68k_write_memory_32(err68k, ERROR_NO_MORE_ENTRIES);
            }
            return 0;
        }

        if (_linux_path_to_amiga(paths[index], amiga_root, sizeof(amiga_root)) == 0) {
            snprintf(amiga_root, sizeof(amiga_root), "%s:", volume);
        }

        lock_id = _dos_make_lock_for_path(paths[index], amiga_root);
        flags |= DVPF_ASSIGN;
        flags |= DVPF_UNLOCK;
        m68k_write_memory_32(dp68k + DVP_DVP_DEVNODE, index + 1);
    } else {
        if (volume[0] == '\0') {
            if (err68k) {
                m68k_write_memory_32(err68k, ERROR_OBJECT_NOT_FOUND);
            }
            return 0;
        }

        /* NIL: has no handler process: AmigaOS 3.1 GetDeviceProc() fails */
        if (colon && !strcasecmp(volume, "NIL")) {
            if (err68k) {
                m68k_write_memory_32(err68k, ERROR_DEVICE_NOT_MOUNTED);
            }
            return 0;
        }

        snprintf(amiga_root, sizeof(amiga_root), "%s:", volume);
        _dos_path2linux(amiga_root, linux_path, sizeof(linux_path));
        lock_id = _dos_make_lock_for_path(linux_path, amiga_root);
        m68k_write_memory_32(dp68k + DVP_DVP_DEVNODE, 0);
    }

    if (!lock_id) {
        /* an unknown device or volume name: ERROR_DEVICE_NOT_MOUNTED (3.1) */
        if (err68k) {
            m68k_write_memory_32(err68k, colon ? ERROR_DEVICE_NOT_MOUNTED : ERROR_OBJECT_NOT_FOUND);
        }
        return 0;
    }

    m68k_write_memory_32(dp68k + DVP_DVP_PORT, 0);
    m68k_write_memory_32(dp68k + DVP_DVP_LOCK, lock_id);
    m68k_write_memory_32(dp68k + DVP_DVP_FLAGS, flags);

    if (err68k) {
        m68k_write_memory_32(err68k, 0);
    }

    return (int)dp68k;
}

static void _notify_snapshot(notify_entry_t *entry)
{
    struct stat st;

    if (stat(entry->linux_path, &st) == 0) {
        entry->existed = true;
        entry->mtime = st.st_mtime;
        entry->size = st.st_size;
        entry->ino = st.st_ino;
        entry->dev = st.st_dev;
    } else {
        entry->existed = false;
        entry->mtime = 0;
        entry->size = 0;
        entry->ino = 0;
        entry->dev = 0;
    }
}

static bool _notify_changed(notify_entry_t *entry)
{
    struct stat st;
    bool exists_now = (stat(entry->linux_path, &st) == 0);

    if (exists_now != entry->existed) {
        _notify_snapshot(entry);
        return true;
    }

    if (!exists_now) {
        return false;
    }

    if (st.st_mtime != entry->mtime ||
        st.st_size != entry->size ||
        st.st_ino != entry->ino ||
        st.st_dev != entry->dev) {
        _notify_snapshot(entry);
        /* a file that lxa has open and writes to is announced by Close() */
        for (int i = 0; i < MAX_OPEN_FILES; i++)
            if (g_open_files[i].in_use && g_open_files[i].dev == st.st_dev && g_open_files[i].ino == st.st_ino)
                return false;
        return true;
    }

    return false;
}

int _dos_notify_start(uint32_t notify68k, uint32_t fullname68k, uint32_t flags)
{
    char *full_name = _mgetstr(fullname68k);
    char linux_path[PATH_MAX];

    if (!notify68k || !full_name || full_name[0] == '\0') {
        return 0;
    }

    _dos_path2linux(full_name, linux_path, sizeof(linux_path));

    for (int i = 0; i < MAX_NOTIFY_REQUESTS; i++) {
        if (g_notify_requests[i].in_use && g_notify_requests[i].notify68k == notify68k) {
            g_notify_requests[i].pending = (flags & NRF_NOTIFY_INITIAL) != 0;
            strncpy(g_notify_requests[i].linux_path, linux_path, sizeof(g_notify_requests[i].linux_path) - 1);
            g_notify_requests[i].linux_path[sizeof(g_notify_requests[i].linux_path) - 1] = '\0';
            _notify_snapshot(&g_notify_requests[i]);
            return 1;
        }
    }

    for (int i = 0; i < MAX_NOTIFY_REQUESTS; i++) {
        if (!g_notify_requests[i].in_use) {
            g_notify_requests[i].in_use = true;
            g_notify_active++;
            g_notify_requests[i].notify68k = notify68k;
            g_notify_requests[i].pending = (flags & NRF_NOTIFY_INITIAL) != 0;
            strncpy(g_notify_requests[i].linux_path, linux_path, sizeof(g_notify_requests[i].linux_path) - 1);
            g_notify_requests[i].linux_path[sizeof(g_notify_requests[i].linux_path) - 1] = '\0';
            _notify_snapshot(&g_notify_requests[i]);
            return 1;
        }
    }

    return 0;
}

void _dos_notify_end(uint32_t notify68k)
{
    for (int i = 0; i < MAX_NOTIFY_REQUESTS; i++) {
        if (g_notify_requests[i].in_use && g_notify_requests[i].notify68k == notify68k) {
            memset(&g_notify_requests[i], 0, sizeof(g_notify_requests[i]));
            g_notify_active--;
            break;
        }
    }
    /* drop its queued notifications */
    int n = 0;
    for (int i = 0; i < g_notify_count; i++) {
        uint32_t q = g_notify_queue[(g_notify_head + i) % MAX_NOTIFY_QUEUE];
        if ((q & ~1U) != notify68k)
            g_notify_queue[(g_notify_head + n++) % MAX_NOTIFY_QUEUE] = q;
    }
    g_notify_count = n;
}

/* the next request to notify, or 0; bit 0 set: not on the RAM disk */
uint32_t _dos_notify_poll(void)
{
    if (!g_notify_active)
        return 0;
    if (g_notify_count) {
        uint32_t q = g_notify_queue[g_notify_head];

        g_notify_head = (g_notify_head + 1) % MAX_NOTIFY_QUEUE;
        g_notify_count--;
        return q;
    }

    for (int i = 0; i < MAX_NOTIFY_REQUESTS; i++) {
        if (!g_notify_requests[i].in_use) {
            continue;
        }

        if (!g_notify_requests[i].pending && !_notify_changed(&g_notify_requests[i])) {
            continue;
        }

        g_notify_requests[i].pending = false;
        return g_notify_requests[i].notify68k | (path_in_ram_disk(g_notify_requests[i].linux_path) ? 0 : 1);
    }

    return 0;
}

/*
 * Phase 10: File Handle Utilities
 */

/* Get host path from fd (portable: /proc/self/fd or F_GETPATH) */
static int _get_path_from_fd(int fd, char *buf, size_t bufsize)
{
    if (lxa_fd_path(fd, buf, bufsize) < 0) {
        DPRINTF(LOG_DEBUG, "lxa: _get_path_from_fd(): fd path lookup failed for fd=%d: %s\n", fd, strerror(errno));
        return 0;
    }
    return 1;
}

/* Convert Linux path back to Amiga path (best effort) */
static int _linux_path_to_amiga(const char *linux_path, char *amiga_buf, size_t bufsize)
{
    if (vfs_path_to_amiga(linux_path, amiga_buf, bufsize)) {
        return 1;
    }
    
    /* No matching assign found - use the Linux path as-is */
    strncpy(amiga_buf, linux_path, bufsize - 1);
    amiga_buf[bufsize - 1] = '\0';
    return 1;
}

/* DupLockFromFH - Get a lock from an open file handle */
uint32_t _dos_duplockfromfh(uint32_t fh68k)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_duplockfromfh(): fh=0x%08x\n", fh68k);
    
    int fd = m68k_read_memory_32(fh68k + 36);   /* fh_Args */
    int kind = m68k_read_memory_32(fh68k + 32); /* fh_Func3 */
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_duplockfromfh(): fd=%d, kind=%d\n", fd, kind);
    
    if (kind == FILE_KIND_CONSOLE) {
        /* Console doesn't have a meaningful lock */
        return 0;
    }

    /* a handle of a file being written holds it exclusively */
    open_file_entry_t *open_entry = _open_file_find(fh68k);
    if (open_entry && open_entry->exclusive) {
        m68k_write_memory_32(fh68k + 40, ERROR_OBJECT_IN_USE);
        return 0;
    }
    
    /* Get the path from the fd */
    char linux_path[PATH_MAX];
    if (!_get_path_from_fd(fd, linux_path, sizeof(linux_path))) {
        return 0;
    }
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_duplockfromfh(): linux_path='%s'\n", linux_path);
    
    /* The lock refers to the open object itself (RKRM: DupLockFromFH
     * returns a shared lock on the file the handle is open on). */
    /* Check if the path exists */
    struct stat st;
    if (stat(linux_path, &st) != 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_duplockfromfh(): stat failed: %s\n", strerror(errno));
        return 0;
    }
    
    /* Allocate a lock entry */
    int lock_id = _lock_alloc();
    if (lock_id == 0) {
        return 0;
    }
    
    lock_entry_t *lock = &g_locks[lock_id];
    strncpy(lock->linux_path, linux_path, sizeof(lock->linux_path) - 1);
    
    /* Try to build an Amiga path */
    char amiga_path[PATH_MAX];
    _linux_path_to_amiga(linux_path, amiga_path, sizeof(amiga_path));
    strncpy(lock->amiga_path, amiga_path, sizeof(lock->amiga_path) - 1);

    lock->is_dir = S_ISDIR(st.st_mode);
    lock->dir = NULL;
    lock->access_mode = SHARED_LOCK;
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_duplockfromfh(): returning lock_id=%d\n", lock_id);
    return _lock_export(lock_id);
}

/* ExamineFH - Examine an open file handle */
int _dos_examinefh(uint32_t fh68k, uint32_t fib68k)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_examinefh(): fh=0x%08x, fib=0x%08x\n", fh68k, fib68k);
    
    int fd = m68k_read_memory_32(fh68k + 36);   /* fh_Args */
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_examinefh(): fd=%d\n", fd);
    
    /* Get file info via fstat */
    struct stat st;
    if (fstat(fd, &st) != 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_examinefh(): fstat failed: %s\n", strerror(errno));
        return 0;
    }
    
    /* Clear the FIB first */
    for (int i = 0; i < FIB_WRITTEN; i++) {
        m68k_write_memory_8(fib68k + i, 0);
    }
    
    /* Get the filename from the fd */
    char linux_path[PATH_MAX] = "";
    const char *filename = "";
    if (_get_path_from_fd(fd, linux_path, sizeof(linux_path))) {
        const char *last_slash = strrchr(linux_path, '/');
        filename = last_slash ? last_slash + 1 : linux_path;
    }
    
    /* Fill the FileInfoBlock */
    m68k_write_memory_32(fib68k + FIB_fib_DiskKey, (uint32_t)st.st_ino);
    
    int32_t type = S_ISDIR(st.st_mode) ? ST_USERDIR : ST_FILE;
    m68k_write_memory_32(fib68k + FIB_fib_DirEntryType, type);
    m68k_write_memory_32(fib68k + FIB_fib_EntryType, type);
    
    /* Write filename */
    int namelen = strlen(filename);
    if (namelen > 107) namelen = 107;
    for (int i = 0; i < namelen; i++) {
        m68k_write_memory_8(fib68k + FIB_fib_FileName + i, filename[i]);
    }
    m68k_write_memory_8(fib68k + FIB_fib_FileName + namelen, 0);
    
    m68k_write_memory_32(fib68k + FIB_fib_Protection, _amiga_protection_fd(fd, st.st_mode));
    m68k_write_memory_32(fib68k + FIB_fib_Size, _fib_size(linux_path, &st));
    m68k_write_memory_32(fib68k + FIB_fib_NumBlocks, _fib_blocks(linux_path, &st));
    
    _unix_timespec_to_datestamp(st.st_mtime, st.st_mtim.tv_nsec, fib68k + FIB_fib_Date);
    
    /* Read file comment from xattr or sidecar */
    if (linux_path[0]) {
        _read_file_comment(linux_path, fib68k);
    }
    
    _write_owner_info(fib68k, 0);
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_examinefh(): success, type=%d, size=%ld\n", type, (long)st.st_size);
    return 1;
}

/* NameFromFH - Get the full path name from a file handle */
int _dos_namefromfh(uint32_t fh68k, uint32_t buf68k, uint32_t len)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_namefromfh(): fh=0x%08x, buf=0x%08x, len=%d\n", fh68k, buf68k, len);
    
    int fd = m68k_read_memory_32(fh68k + 36);   /* fh_Args */
    int kind = m68k_read_memory_32(fh68k + 32); /* fh_Func3 */
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_namefromfh(): fd=%d, kind=%d\n", fd, kind);
    
    if (kind == FILE_KIND_CONSOLE) {
        /* Console doesn't have a meaningful path */
        const char *console = "CONSOLE:";
        int clen = strlen(console);
        if ((uint32_t)clen >= len) {
            return 0;
        }
        for (int i = 0; i <= clen; i++) {
            m68k_write_memory_8(buf68k + i, console[i]);
        }
        return 1;
    }
    
    /* Get the Linux path from the fd */
    char linux_path[PATH_MAX];
    if (!_get_path_from_fd(fd, linux_path, sizeof(linux_path))) {
        return 0;
    }
    
    /* Convert to Amiga path */
    char amiga_path[PATH_MAX];
    if (!_linux_path_to_amiga(linux_path, amiga_path, sizeof(amiga_path))) {
        return 0;
    }
    
    /* Write to m68k buffer */
    size_t path_len = strlen(amiga_path);
    if (path_len >= len) {
        m68k_write_memory_32(fh68k + 40, ERROR_LINE_TOO_LONG);  /* fh_Arg2 */
        return 0;  /* Buffer too small */
    }
    
    for (size_t i = 0; i <= path_len; i++) {
        m68k_write_memory_8(buf68k + i, amiga_path[i]);
    }
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_namefromfh(): returning '%s'\n", amiga_path);
    return 1;
}

/* ParentOfFH - Get a lock on the parent directory of an open file */
uint32_t _dos_parentoffh(uint32_t fh68k)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_parentoffh(): fh=0x%08x\n", fh68k);
    
    int fd = m68k_read_memory_32(fh68k + 36);   /* fh_Args */
    int kind = m68k_read_memory_32(fh68k + 32); /* fh_Func3 */
    
    if (kind == FILE_KIND_CONSOLE) {
        return 0;
    }
    
    /* Get the Linux path from the fd */
    char linux_path[PATH_MAX];
    if (!_get_path_from_fd(fd, linux_path, sizeof(linux_path))) {
        return 0;
    }
    
    /* Get the parent directory */
    char *last_slash = strrchr(linux_path, '/');
    if (!last_slash) {
        return 0;
    }
    
    if (last_slash == linux_path) {
        /* Parent is root */
        linux_path[1] = '\0';
    } else {
        *last_slash = '\0';
    }
    
    /* Check if parent exists */
    struct stat st;
    if (stat(linux_path, &st) != 0) {
        return 0;
    }
    
    /* Allocate a lock for the parent */
    int lock_id = _lock_alloc();
    if (lock_id == 0) {
        return 0;
    }
    
    lock_entry_t *lock = &g_locks[lock_id];
    strncpy(lock->linux_path, linux_path, sizeof(lock->linux_path) - 1);
    
    char amiga_path[PATH_MAX];
    _linux_path_to_amiga(linux_path, amiga_path, sizeof(amiga_path));
    strncpy(lock->amiga_path, amiga_path, sizeof(lock->amiga_path) - 1);

    lock->is_dir = TRUE;
    lock->dir = NULL;
    lock->access_mode = SHARED_LOCK;
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_parentoffh(): returning lock_id=%d\n", lock_id);
    return _lock_export(lock_id);
}

/* OpenFromLock - Convert a lock to a file handle (lock is consumed) */
int _dos_openfromlock(uint32_t lock_id, uint32_t fh68k)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_openfromlock(): lock_id=%d, fh=0x%08x\n", lock_id, fh68k);
    
    lock_entry_t *lock = _lock_get(lock_id);
    if (!lock) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_openfromlock(): invalid lock_id\n");
        return 0;
    }
    
    /* Can only open files, not directories */
    if (lock->is_dir) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_openfromlock(): cannot open directory\n");
        m68k_write_memory_32(fh68k + 40, ERROR_OBJECT_WRONG_TYPE);  /* fh_Arg2 */
        return 0;
    }
    
    /* like MODE_OLDFILE: for reading and writing where the host allows it */
    int fd = _open_existing(lock->linux_path);
    if (fd < 0) {
        DPRINTF(LOG_DEBUG, "lxa: _dos_openfromlock(): open failed: %s\n", strerror(errno));
        m68k_write_memory_32(fh68k + 40, errno2Amiga());  /* fh_Arg2 */
        return 0;
    }
    
    /* Set up the file handle */
    fd = lxa_fd_virtualize(fd);
    m68k_write_memory_32(fh68k + 36, fd);                /* fh_Args */
    m68k_write_memory_32(fh68k + 32, FILE_KIND_REGULAR); /* fh_Func3 */
    _open_file_register(fd, lock->access_mode == EXCLUSIVE_LOCK);

    /* Free the lock - it's consumed */
    _lock_free(lock_id);
    
    DPRINTF(LOG_DEBUG, "lxa: _dos_openfromlock(): success, fd=%d\n", fd);
    return 1;
}

/* WaitForChar - Check if input is available on a file handle */
int _dos_waitforchar(uint32_t fh68k, uint32_t timeout_us)
{
    DPRINTF(LOG_DEBUG, "lxa: _dos_waitforchar(): fh=0x%08x, timeout=%u us\n", fh68k, timeout_us);
    
    int fd = m68k_read_memory_32(fh68k + 36);   /* fh_Args */
    int kind = m68k_read_memory_32(fh68k + 32); /* fh_Func3 */

    if (kind == FILE_KIND_CONSOLE && !lxa_host_console_input_empty())
        return 1;

    /* liblxa: the host stdin is detached; no injected input means the
     * timeout elapses (in virtual time, so it stays deterministic). */
    if (kind == FILE_KIND_CONSOLE && g_console_stdin_detached)
    {
        vclock_advance_us(timeout_us);
        return 0;
    }
    
    /* a handle that is no host file (NIL:, a handler's, a garbage
     * pointer, an fd out of range): no input arrives, the timeout elapses.  FD_SET() must not
     * see such an fd (Fred Fish Xlisp: host SIGBUS, Phase 237b). */
    if ((kind != FILE_KIND_REGULAR && kind != FILE_KIND_CONSOLE) || fd < 0 || fd >= FD_SETSIZE)
    {
        if (g_console_stdin_detached)
            vclock_advance_us(timeout_us);
        return 0;
    }

    /* Use select() to check for available input */
    fd_set readfds;
    FD_ZERO(&readfds);
    FD_SET(fd, &readfds);
    
    struct timeval tv;
    tv.tv_sec = timeout_us / 1000000;
    tv.tv_usec = timeout_us % 1000000;

    /* liblxa runs on the virtual clock: never block in real time - poll,
     * and let the timeout pass in virtual time (Fred Fish Hextract waited
     * on a non-console handle and stalled the emulator in wall-clock time) */
    if (g_console_stdin_detached)
    {
        tv.tv_sec = 0;
        tv.tv_usec = 0;
    }

    int result = (fd >= 0 && fd < FD_SETSIZE) ? select(fd + 1, &readfds, NULL, NULL, &tv) : -1;

    DPRINTF(LOG_DEBUG, "lxa: _dos_waitforchar(): select returned %d\n", result);

    if (result <= 0 && g_console_stdin_detached)
        vclock_advance_us(timeout_us);

    return (result > 0) ? 1 : 0;
}
