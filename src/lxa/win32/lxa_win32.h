/*
 * lxa_win32.h - POSIX subset for the native Windows (MinGW-w64) host build.
 *
 * Force-included (-include) into every host source on Windows, so the shared
 * code stays plain POSIX.  See lxa_win32.c for the path and file semantics.
 */
#ifndef LXA_WIN32_H
#define LXA_WIN32_H

#ifndef _WIN32
#error "lxa_win32.h is for Windows hosts only"
#endif

/* system headers first: the macros below must not touch their declarations */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <direct.h>
#include <process.h>
#include <signal.h>
#include <time.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MAX_PATH (260) is too small for the sysroots and test directories */
#undef PATH_MAX
#define PATH_MAX 4096

/* --- paths --------------------------------------------------------------- */

/* "C:\\dir" or "C:/dir" -> "/c/dir" (in place; never longer).  Anything that
 * is not an absolute Windows path is left alone, so Amiga names such as
 * "C:Dir" survive. */
void lxa_win32_posix_path(char *path);
/* host paths on the command line: options and the program, not its arguments */
void lxa_win32_fix_args(int argc, char **argv);
/* bytes of a POSIX-style path converted to a native one for other programs */
int  lxa_win32_native_path(const char *path, char *out, size_t outlen);

long lxa_win32_exe_path(char *buf, size_t bufsize);
long lxa_win32_fd_path(int fd, char *buf, size_t bufsize);

/* --- stat ---------------------------------------------------------------- */

/* the CRT's ino_t has 16 bits, which would cut the 64-bit file ID */
#include <sys/types.h>
#define ino_t uint64_t
#define dev_t uint64_t

/* the CRT's stat has no usable st_ino/st_dev; locks identify files by them */
struct lxa_stat {
    uint64_t st_dev;
    uint64_t st_ino;
    unsigned int st_mode;
    unsigned int st_nlink;
    int64_t  st_size;
    struct timespec st_atim, st_mtim, st_ctim;
    struct timespec st_birthtim;    /* creation time */
};
int lxa_stat(const char *path, struct lxa_stat *st);
int lxa_lstat(const char *path, struct lxa_stat *st);
int lxa_fstat(int fd, struct lxa_stat *st);

#undef stat
#undef fstat
#undef lstat
#undef st_atime
#undef st_mtime
#undef st_ctime
#define stat  lxa_stat
#define lstat lxa_lstat
#define fstat lxa_fstat
#define st_atime st_atim.tv_sec
#define st_mtime st_mtim.tv_sec
#define st_ctime st_ctim.tv_sec

#ifndef S_IRGRP
#define S_IRGRP 0040
#define S_IWGRP 0020
#define S_IXGRP 0010
#define S_IROTH 0004
#define S_IWOTH 0002
#define S_IXOTH 0001
#endif

/* --- directories ---------------------------------------------------------- */

typedef struct lxa_dir lxa_dir_t;
struct lxa_dirent { char d_name[1024]; };
lxa_dir_t *lxa_opendir(const char *path);
struct lxa_dirent *lxa_readdir(lxa_dir_t *d);
void lxa_rewinddir(lxa_dir_t *d);
int lxa_closedir(lxa_dir_t *d);

#define DIR       lxa_dir_t
#define dirent    lxa_dirent
#define opendir   lxa_opendir
#define readdir   lxa_readdir
#define rewinddir lxa_rewinddir
#define closedir  lxa_closedir

/* --- files ---------------------------------------------------------------- */

#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif

int   lxa_w32_open(const char *path, int flags, ...);
FILE *lxa_w32_fopen(const char *path, const char *mode);
int   lxa_w32_read(int fd, void *buf, unsigned int len);
int   lxa_w32_access(const char *path, int mode);
int   lxa_w32_mkdir(const char *path, int mode);
int   lxa_w32_rmdir(const char *path);
int   lxa_w32_unlink(const char *path);
int   lxa_w32_rename(const char *from, const char *to);
int   lxa_w32_chmod(const char *path, int mode);
char *lxa_w32_mkdtemp(char *tmpl);
char *lxa_w32_realpath(const char *path, char *out);
ssize_t lxa_w32_readlink(const char *path, char *buf, size_t len);
int   lxa_w32_symlink(const char *target, const char *path);
int   lxa_w32_link(const char *from, const char *to);
ssize_t lxa_w32_pread(int fd, void *buf, size_t len, int64_t off);
ssize_t lxa_w32_pwrite(int fd, const void *buf, size_t len, int64_t off);
int   lxa_w32_setenv(const char *name, const char *value, int overwrite);

#define open(...)         lxa_w32_open(__VA_ARGS__)
#define fopen(p, m)       lxa_w32_fopen((p), (m))
#define read(f, b, n)     lxa_w32_read((f), (b), (unsigned int)(n))
#define access(p, m)      lxa_w32_access((p), (m))
#define mkdir(p, m)       lxa_w32_mkdir((p), (m))
#define rmdir(p)          lxa_w32_rmdir(p)
#define unlink(p)         lxa_w32_unlink(p)
#define rename(a, b)      lxa_w32_rename((a), (b))
#define chmod(p, m)       lxa_w32_chmod((p), (m))
#define mkdtemp(t)        lxa_w32_mkdtemp(t)
#define realpath(p, o)    lxa_w32_realpath((p), (o))
#define readlink(p, b, n) lxa_w32_readlink((p), (b), (n))
#define symlink(t, p)     lxa_w32_symlink((t), (p))
#define link(a, b)        lxa_w32_link((a), (b))
#define fsync(fd)         _commit(fd)
#define pread(f, b, n, o)  lxa_w32_pread((f), (b), (n), (o))
#define pwrite(f, b, n, o) lxa_w32_pwrite((f), (b), (n), (o))
#define setenv(n, v, o)   lxa_w32_setenv((n), (v), (o))
#define unsetenv(n)       _putenv_s((n), "")

#define AT_FDCWD (-100)
int lxa_w32_utimensat(int dirfd, const char *path, const struct timespec ts[2], int flags);
#define utimensat lxa_w32_utimensat

#define F_GETFD 1
#define F_DUPFD_CLOEXEC 1030
int lxa_w32_fcntl(int fd, int cmd, ...);
#define fcntl lxa_w32_fcntl

#define LOCK_EX 2
#define LOCK_UN 8
int lxa_w32_flock(int fd, int op);
#define flock lxa_w32_flock

/* only used for ROM coverage of disk libraries, which is skipped */
static inline FILE *open_memstream(char **p, size_t *n)
{
    *p = NULL; *n = 0; errno = ENOSYS;
    return NULL;
}

/* --- waiting for input ---------------------------------------------------- */

#undef FD_SETSIZE
#define FD_SETSIZE 1024
typedef struct { uint32_t bits[FD_SETSIZE / 32]; } lxa_fd_set;
#define fd_set lxa_fd_set
#define FD_ZERO(s)     memset((s), 0, sizeof(lxa_fd_set))
#define FD_SET(f, s)   ((s)->bits[(f) / 32] |=  (1u << ((f) % 32)))
#define FD_CLR(f, s)   ((s)->bits[(f) / 32] &= ~(1u << ((f) % 32)))
#define FD_ISSET(f, s) (((s)->bits[(f) / 32] >> ((f) % 32)) & 1)
int lxa_w32_select(int n, lxa_fd_set *rd, lxa_fd_set *wr, lxa_fd_set *ex, struct timeval *tv);
#define select lxa_w32_select

/* --- time and the VBlank timer -------------------------------------------- */

typedef long suseconds_t;

#undef gmtime_r
#undef localtime_r
static inline struct tm *lxa_w32_gmtime_r(const time_t *t, struct tm *r)
{ return gmtime_s(r, t) == 0 ? r : NULL; }
static inline struct tm *lxa_w32_localtime_r(const time_t *t, struct tm *r)
{ return localtime_s(r, t) == 0 ? r : NULL; }
#define gmtime_r    lxa_w32_gmtime_r
#define localtime_r lxa_w32_localtime_r

/* SIGALRM has no Windows counterpart.  The interval timer is polled from
 * vclock_execute() and calls the handler on the emulator's own thread, so
 * g_pending_irq needs no locking (as with a POSIX signal). */
#define SIGALRM 14
#define SA_RESTART 0
#define ITIMER_REAL 0
struct lxa_sigaction { void (*sa_handler)(int); int sa_flags; int sa_mask; };
struct itimerval { struct timeval it_interval, it_value; };
int lxa_sigaction(int sig, const struct lxa_sigaction *act, struct lxa_sigaction *old);
int lxa_w32_setitimer(int which, const struct itimerval *val, struct itimerval *old);
void lxa_win32_poll_alarm(void);
#define sigaction lxa_sigaction
#define sigemptyset(m) ((void)(*(m) = 0))
#define setitimer lxa_w32_setitimer

#ifdef __cplusplus
}
#endif
#endif /* LXA_WIN32_H */
