/*
 * lxa_win32.c - POSIX subset for the native Windows (MinGW-w64) host build.
 *
 * Paths: inside lxa a host path always has the POSIX form "/c/dir/file".
 * "C:/dir" cannot be used, because C: is also an AmigaDOS assign and lxa
 * recognises host paths by their leading '/'.  Conversion to the native form
 * happens here, at the system call:
 *
 *   /c/dir       C:\dir
 *   //srv/share  \\srv\share
 *   /tmp         the user's temporary directory (tests: \tmp, see lxa_win32_test.h)
 *   /dev/null    NUL
 *
 * Characters that AmigaDOS allows in names and Windows does not (<>:"|?*\,
 * control characters, a trailing dot or space) and the first letter of
 * device names (AUX, CON, ...) are stored as U+F000 + code, the mapping
 * Cygwin, MSYS2 and SMB servers use, and are mapped back by readdir().
 */
#include "lxa_win32.h"
#include "pwd.h"
#include "sys/xattr.h"
#include "sys/statvfs.h"
#include "readline/readline.h"

#include <stdarg.h>
#include <stdbool.h>
#include <ctype.h>
#include <wchar.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winioctl.h>
#include <mmsystem.h>

#define WPATH 4200
#define UNIX_EPOCH_100NS 116444736000000000ull

/* the real CRT functions behind the macros */
#undef read

static int fail(DWORD e)
{
    switch (e)
    {
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND:
        case ERROR_INVALID_NAME:
        case ERROR_BAD_PATHNAME:
        case ERROR_BAD_NETPATH:
        case ERROR_BAD_NET_NAME:
        case ERROR_INVALID_DRIVE:
        case ERROR_NOT_READY:          errno = ENOENT; break;
        case ERROR_ACCESS_DENIED:      errno = EACCES; break;
        case ERROR_PRIVILEGE_NOT_HELD: errno = EPERM; break;
        case ERROR_SHARING_VIOLATION:
        case ERROR_LOCK_VIOLATION:
        case ERROR_USER_MAPPED_FILE:
        case ERROR_BUSY:               errno = EBUSY; break;
        case ERROR_FILE_EXISTS:
        case ERROR_ALREADY_EXISTS:     errno = EEXIST; break;
        case ERROR_DIR_NOT_EMPTY:      errno = ENOTEMPTY; break;
        case ERROR_DIRECTORY:          errno = ENOTDIR; break;
        case ERROR_NOT_SAME_DEVICE:    errno = EXDEV; break;
        case ERROR_DISK_FULL:
        case ERROR_HANDLE_DISK_FULL:   errno = ENOSPC; break;
        case ERROR_WRITE_PROTECT:      errno = EROFS; break;
        case ERROR_FILENAME_EXCED_RANGE: errno = ENAMETOOLONG; break;
        case ERROR_TOO_MANY_OPEN_FILES: errno = EMFILE; break;
        case ERROR_NOT_ENOUGH_MEMORY:
        case ERROR_OUTOFMEMORY:        errno = ENOMEM; break;
        case ERROR_CANT_RESOLVE_FILENAME: errno = ELOOP; break;
        case ERROR_NOT_SUPPORTED:
        case ERROR_INVALID_FUNCTION:   errno = ENOTSUP; break;
        case ERROR_INVALID_HANDLE:     errno = EBADF; break;
        default:                       errno = EIO; break;
    }
    return -1;
}

static int fail_last(void)
{
    return fail(GetLastError());
}

/* "file/name" is ENOTDIR on POSIX; Windows only says "path not found" */
static int fail_path(const wchar_t *w)
{
    DWORD e = GetLastError(), a;
    wchar_t p[WPATH], *s;

    if (e == ERROR_PATH_NOT_FOUND)
    {
        wcscpy(p, w);
        while ((s = wcsrchr(p, L'\\')) && s > p + 2)
        {
            *s = 0;
            a = GetFileAttributesW(p);
            if (a == INVALID_FILE_ATTRIBUTES)
                continue;
            if (!(a & FILE_ATTRIBUTE_DIRECTORY))
                e = ERROR_DIRECTORY;
            break;
        }
    }
    return fail(e);
}

/* ------------------------------------------------------------------ paths */

/* Names are bytes in the ANSI code page: for Western systems that is
 * CP1252, a superset of the Amiga's Latin-1. */
static int bytes_to_wide(const char *s, wchar_t *out, int n)
{
    int r = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, s, -1, out, n);
    if (!r && GetLastError() == ERROR_NO_UNICODE_TRANSLATION)
        r = MultiByteToWideChar(1252, 0, s, -1, out, n);   /* UTF-8 code page */
    return r;
}

static bool wide_to_bytes(const wchar_t *s, char *out, size_t n)
{
    size_t k = 0;

    for (; *s; s++)
    {
        char tmp[8];
        int l;
        if (*s > 0xF000 && *s <= 0xF0FF)
        {
            tmp[0] = (char)(*s - 0xF000);
            l = 1;
        }
        else
        {
            int cnt = IS_HIGH_SURROGATE(s[0]) && IS_LOW_SURROGATE(s[1]) ? 2 : 1;
            l = WideCharToMultiByte(CP_ACP, 0, s, cnt, tmp, sizeof(tmp), NULL, NULL);
            s += cnt - 1;
            if (l <= 0)
            {
                tmp[0] = '?';
                l = 1;
            }
        }
        if (k + (size_t)l >= n)
            return false;
        memcpy(out + k, tmp, (size_t)l);
        k += (size_t)l;
    }
    out[k] = 0;
    return true;
}

static bool is_drive_path(const char *p)
{
    return isalpha((unsigned char)p[0]) && p[1] == ':' && (p[2] == '/' || p[2] == '\\');
}

static bool is_device_name(const wchar_t *c, size_t len)
{
    static const wchar_t *const names[] = { L"CON", L"PRN", L"AUX", L"NUL" };
    size_t l = 0;

    while (l < len && c[l] != L'.' && c[l] != L' ')
        l++;
    if (l == 3)
    {
        for (int i = 0; i < 4; i++)
            if (!_wcsnicmp(c, names[i], 3))
                return true;
    }
    return l == 4 && (!_wcsnicmp(c, L"COM", 3) || !_wcsnicmp(c, L"LPT", 3)) &&
           c[3] >= L'1' && c[3] <= L'9';
}

/* append the components of src, escaping what Windows does not allow */
static bool append_components(wchar_t *out, size_t n, const wchar_t *src, bool backslash_sep)
{
    size_t k = wcslen(out);

    while (*src)
    {
        size_t len = 0;
        while (*src == L'/' || (backslash_sep && *src == L'\\'))
            src++;
        while (src[len] && src[len] != L'/' && !(backslash_sep && src[len] == L'\\'))
            len++;
        if (!len)
            break;
        if (k + len + 2 >= n)
        {
            errno = ENAMETOOLONG;
            return false;
        }
        if (k && out[k - 1] != L'\\')
            out[k++] = L'\\';

        bool dots = (len == 1 && src[0] == L'.') || (len == 2 && src[0] == L'.' && src[1] == L'.');
        bool dev = is_device_name(src, len);
        for (size_t i = 0; i < len; i++)
        {
            wchar_t c = src[i];
            if (!dots && (c < 32 || wcschr(L"<>:\"|?*\\", c) ||
                          (i == len - 1 && (c == L'.' || c == L' ')) || (dev && i == 0)))
                c = (wchar_t)(0xF000 + c);
            out[k++] = c;
        }
        out[k] = 0;
        src += len;
    }
    return true;
}

bool lxa_win32_tmp_is_root = false;

static bool to_wide(const char *path, wchar_t *out)
{
    wchar_t w[WPATH];
    const wchar_t *rest = w;
    bool backslash = false;

    if (!path || !*path)
    {
        errno = ENOENT;
        return false;
    }
    if (!strcmp(path, "/dev/null"))
    {
        wcscpy(out, L"NUL");
        return true;
    }
    if (!bytes_to_wide(path, w, WPATH))
    {
        errno = ENAMETOOLONG;
        return false;
    }

    out[0] = 0;
    if (isalpha((unsigned char)path[0]) && path[1] == ':' &&
        (!path[2] || path[2] == '/' || path[2] == '\\'))
    {
        swprintf(out, WPATH, L"%c:\\", w[0]);
        rest = w + 2;
        backslash = true;
    }
    else if ((path[0] == '/' && path[1] == '/') || (path[0] == '\\' && path[1] == '\\'))
    {
        wcscpy(out, L"\\\\");
        rest = w + 2;
        backslash = path[0] == '\\';
    }
    else if (path[0] == '/' && isalpha((unsigned char)path[1]) && (!path[2] || path[2] == '/'))
    {
        swprintf(out, WPATH, L"%c:\\", towupper(w[1]));
        rest = w + 2;
    }
    else if (!lxa_win32_tmp_is_root && !strncmp(path, "/tmp", 4) && (!path[4] || path[4] == '/'))
    {
        if (!GetTempPathW(WPATH, out))
        {
            fail_last();
            return false;
        }
        rest = w + 4;
    }
    else if (path[0] == '/')
        wcscpy(out, L"\\");

    if (!append_components(out, WPATH, rest, backslash))
        return false;

    /* beyond MAX_PATH the API needs an absolute \\?\ path */
    if (wcslen(out) >= 240 && wcsncmp(out, L"\\\\", 2))
    {
        wchar_t full[WPATH];
        DWORD l = GetFullPathNameW(out, WPATH - 4, full, NULL);
        if (!l || l >= WPATH - 4)
        {
            errno = ENAMETOOLONG;
            return false;
        }
        wcscpy(out, L"\\\\?\\");
        wcscat(out, full);
    }
    return true;
}

void lxa_win32_posix_path(char *p)
{
    if (is_drive_path(p))
    {
        char d = (char)tolower((unsigned char)p[0]);
        p[0] = '/';
        p[1] = d;
    }
    else if (!(p[0] == '\\' && p[1] == '\\'))
        return;
    for (; *p; p++)
        if (*p == '\\')
            *p = '/';
    if (p[-1] == '/' )
        p[-1] = 0;
}

static bool from_wide_path(const wchar_t *w, char *out, size_t n)
{
    char tmp[WPATH];
    const char *src = tmp;

    /* drop \\?\ before converting; '\' inside a name is U+F05C here */
    if (!wcsncmp(w, L"\\\\?\\UNC\\", 8))
    {
        tmp[0] = '\\';
        if (!wide_to_bytes(w + 7, tmp + 1, sizeof(tmp) - 1))
            return false;
    }
    else if (!wide_to_bytes(wcsncmp(w, L"\\\\?\\", 4) ? w : w + 4, tmp, sizeof(tmp)))
        return false;
    lxa_win32_posix_path(tmp);
    if (strlen(src) >= n)
        return false;
    strcpy(out, src);
    return true;
}

int lxa_win32_native_path(const char *path, char *out, size_t outlen)
{
    wchar_t w[WPATH];
    if (!to_wide(path, w))
        return -1;
    return WideCharToMultiByte(CP_ACP, 0, w, -1, out, (int)outlen, NULL, NULL) > 0 ? 0 : -1;
}

void lxa_win32_fix_args(int argc, char **argv)
{
    for (int i = 1; i < argc; i++)
    {
        bool option = argv[i][0] == '-';
        char *eq = strchr(argv[i], '=');

        lxa_win32_posix_path(argv[i]);
        if (eq)                                   /* --assign NAME=C:\dir */
            lxa_win32_posix_path(eq + 1);
        if (option)
        {
            /* options with a separate value */
            static const char *const val[] = { "-a", "-b", "-c", "-r", "--assign",
                                               "--assign-add", "--profile" };
            for (size_t k = 0; k < sizeof(val) / sizeof(val[0]); k++)
                if (!strcmp(argv[i], val[k]) && i + 1 < argc)
                {
                    i++;
                    lxa_win32_posix_path(argv[i]);
                    if ((eq = strchr(argv[i], '=')))
                        lxa_win32_posix_path(eq + 1);
                    break;
                }
            continue;
        }
        /* the program: "dir\prog" typed at a Windows prompt */
        if (!strchr(argv[i], ':'))
            for (char *c = argv[i]; *c; c++)
                if (*c == '\\')
                    *c = '/';
        break;                                    /* the rest belongs to the program */
    }
}

static HANDLE open_meta(const wchar_t *w, DWORD access, bool follow)
{
    return CreateFileW(w, access, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                       OPEN_EXISTING,
                       FILE_FLAG_BACKUP_SEMANTICS | (follow ? 0 : FILE_FLAG_OPEN_REPARSE_POINT), NULL);
}

long lxa_win32_exe_path(char *buf, size_t bufsize)
{
    wchar_t w[WPATH];
    DWORD l = GetModuleFileNameW(NULL, w, WPATH);
    if (!l || l >= WPATH || !from_wide_path(w, buf, bufsize))
        return -1;
    return (long)strlen(buf);
}

static long handle_path(HANDLE h, char *buf, size_t bufsize)
{
    wchar_t w[WPATH];
    DWORD l = GetFinalPathNameByHandleW(h, w, WPATH, FILE_NAME_NORMALIZED);
    if (!l || l >= WPATH)
        return fail_last();
    if (!from_wide_path(w, buf, bufsize))
    {
        errno = ENAMETOOLONG;
        return -1;
    }
    return (long)strlen(buf);
}

long lxa_win32_fd_path(int fd, char *buf, size_t bufsize)
{
    HANDLE h = (HANDLE)_get_osfhandle(fd);
    if (h == INVALID_HANDLE_VALUE)
        return -1;
    if (GetFileType(h) == FILE_TYPE_CHAR && !_isatty(fd) && bufsize > 9)
    {
        strcpy(buf, "/dev/null");
        return 9;
    }
    return handle_path(h, buf, bufsize);
}

char *lxa_w32_realpath(const char *path, char *out)
{
    wchar_t w[WPATH];
    char tmp[PATH_MAX];
    HANDLE h;
    long l;

    if (!to_wide(path, w))
        return NULL;
    h = open_meta(w, 0, true);
    if (h == INVALID_HANDLE_VALUE)
    {
        fail_last();
        return NULL;
    }
    l = handle_path(h, tmp, sizeof(tmp));
    CloseHandle(h);
    if (l < 0)
        return NULL;
    if (!out)
        return _strdup(tmp);
    return strcpy(out, tmp);
}

/* ------------------------------------------------------------------- stat */

static struct timespec ft_to_ts(FILETIME ft)
{
    uint64_t t = ((uint64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    int64_t d = (int64_t)(t - UNIX_EPOCH_100NS);
    struct timespec ts;
    if (!t)
        d = 0;
    ts.tv_sec = (time_t)(d / 10000000);
    ts.tv_nsec = (long)(d % 10000000) * 100;
    return ts;
}

static FILETIME ts_to_ft(struct timespec ts)
{
    uint64_t t = (uint64_t)((int64_t)ts.tv_sec * 10000000 + ts.tv_nsec / 100) + UNIX_EPOCH_100NS;
    FILETIME ft = { (DWORD)t, (DWORD)(t >> 32) };
    return ft;
}

static int stat_handle(HANDLE h, struct lxa_stat *st)
{
    BY_HANDLE_FILE_INFORMATION i;

    memset(st, 0, sizeof(*st));
    switch (GetFileType(h))
    {
        case FILE_TYPE_CHAR: st->st_mode = S_IFCHR | 0666; st->st_nlink = 1; return 0;
        case FILE_TYPE_PIPE: st->st_mode = S_IFIFO | 0666; st->st_nlink = 1; return 0;
        default: break;
    }
    if (!GetFileInformationByHandle(h, &i))
        return fail_last();
    st->st_dev = i.dwVolumeSerialNumber;
    st->st_ino = ((uint64_t)i.nFileIndexHigh << 32) | i.nFileIndexLow;
    st->st_nlink = i.nNumberOfLinks;
    if (i.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        st->st_mode = S_IFDIR | 0755;       /* "read-only" means nothing here */
    else
        st->st_mode = S_IFREG | ((i.dwFileAttributes & FILE_ATTRIBUTE_READONLY) ? 0444 : 0644);
    st->st_size = ((int64_t)i.nFileSizeHigh << 32) | i.nFileSizeLow;
    st->st_atim = ft_to_ts(i.ftLastAccessTime);
    st->st_mtim = ft_to_ts(i.ftLastWriteTime);
    st->st_ctim = st->st_mtim;
    st->st_birthtim = ft_to_ts(i.ftCreationTime);
    return 0;
}

static int stat_path(const char *path, struct lxa_stat *st, bool follow)
{
    wchar_t w[WPATH];
    HANDLE h;
    int r;

    if (!to_wide(path, w))
        return -1;
    h = open_meta(w, 0, follow);
    if (h == INVALID_HANDLE_VALUE)
        return fail_path(w);
    r = stat_handle(h, st);
    CloseHandle(h);
    return r;
}

int lxa_stat(const char *path, struct lxa_stat *st)  { return stat_path(path, st, true); }
int lxa_lstat(const char *path, struct lxa_stat *st) { return stat_path(path, st, false); }

int lxa_fstat(int fd, struct lxa_stat *st)
{
    HANDLE h = (HANDLE)_get_osfhandle(fd);
    if (h == INVALID_HANDLE_VALUE)
    {
        errno = EBADF;
        return -1;
    }
    return stat_handle(h, st);
}

int lxa_w32_statvfs(const char *path, struct statvfs *out)
{
    wchar_t w[WPATH];
    ULARGE_INTEGER avail, total, freeb;
    const uint64_t bs = 4096, max = 0x7fffffff;

    if (!to_wide(path, w))
        return -1;
    if (!GetDiskFreeSpaceExW(w, &avail, &total, &freeb))
    {
        wchar_t *s = wcsrchr(w, L'\\');              /* it only takes directories */
        if (GetLastError() != ERROR_DIRECTORY || !s)
            return fail_last();
        s[1] = 0;
        if (!GetDiskFreeSpaceExW(w, &avail, &total, &freeb))
            return fail_last();
    }
    out->f_bsize = out->f_frsize = (unsigned long)bs;
    out->f_blocks = (unsigned long)(total.QuadPart / bs > max ? max : total.QuadPart / bs);
    out->f_bfree  = (unsigned long)(freeb.QuadPart / bs > max ? max : freeb.QuadPart / bs);
    out->f_bavail = (unsigned long)(avail.QuadPart / bs > max ? max : avail.QuadPart / bs);
    return 0;
}

/* ------------------------------------------------------------ directories */

struct lxa_dir {
    HANDLE h;
    bool pending;
    WIN32_FIND_DATAW fd;
    struct lxa_dirent ent;
    wchar_t pattern[WPATH];
};

static bool dir_start(lxa_dir_t *d)
{
    d->h = FindFirstFileExW(d->pattern, FindExInfoBasic, &d->fd, FindExSearchNameMatch, NULL, 0);
    d->pending = d->h != INVALID_HANDLE_VALUE;
    /* the root of an empty drive has not even "." */
    return d->pending || GetLastError() == ERROR_FILE_NOT_FOUND;
}

lxa_dir_t *lxa_opendir(const char *path)
{
    lxa_dir_t *d;
    struct lxa_stat st;

    if (lxa_stat(path, &st) != 0)
        return NULL;
    if (!S_ISDIR(st.st_mode))
    {
        errno = ENOTDIR;
        return NULL;
    }
    d = calloc(1, sizeof(*d));
    if (!d)
        return NULL;
    if (!to_wide(path, d->pattern) || wcslen(d->pattern) + 3 >= WPATH)
    {
        free(d);
        return NULL;
    }
    if (d->pattern[wcslen(d->pattern) - 1] != L'\\')
        wcscat(d->pattern, L"\\");
    wcscat(d->pattern, L"*");
    if (!dir_start(d))
    {
        fail_last();
        free(d);
        return NULL;
    }
    return d;
}

struct lxa_dirent *lxa_readdir(lxa_dir_t *d)
{
    for (;;)
    {
        if (d->h == INVALID_HANDLE_VALUE)
            return NULL;
        if (!d->pending && !FindNextFileW(d->h, &d->fd))
            return NULL;
        d->pending = false;
        if (wide_to_bytes(d->fd.cFileName, d->ent.d_name, sizeof(d->ent.d_name)))
            return &d->ent;
    }
}

void lxa_rewinddir(lxa_dir_t *d)
{
    if (d->h != INVALID_HANDLE_VALUE)
        FindClose(d->h);
    dir_start(d);
}

int lxa_closedir(lxa_dir_t *d)
{
    if (d->h != INVALID_HANDLE_VALUE)
        FindClose(d->h);
    free(d);
    return 0;
}

/* ------------------------------------------------------------------ files */

/* Files opened here, by CRT descriptor: renaming a directory needs them
 * (lxa_w32_rename) */
#define OPEN_TRACK 1024
static struct { HANDLE h; int flags; } g_open_track[OPEN_TRACK];

int lxa_w32_open(const char *path, int flags, ...)
{
    wchar_t w[WPATH];
    DWORD access, disp, attr;
    HANDLE h;
    int fd;

    if (!to_wide(path, w))
        return -1;

    switch (flags & (O_RDONLY | O_WRONLY | O_RDWR))
    {
        case O_WRONLY: access = GENERIC_WRITE; break;
        case O_RDWR:   access = GENERIC_READ | GENERIC_WRITE; break;
        default:       access = GENERIC_READ; break;
    }
    if ((flags & O_CREAT) && (flags & O_EXCL))
        disp = CREATE_NEW;
    else if (flags & O_CREAT)
        disp = OPEN_ALWAYS;
    else
        disp = OPEN_EXISTING;

    attr = GetFileAttributesW(w);
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY))
    {
        errno = EISDIR;
        return -1;
    }
    /* POSIX sharing: open files may be renamed and deleted */
    h = CreateFileW(w, access, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                    disp, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return fail_last();
    /* not CREATE_ALWAYS/TRUNCATE_EXISTING: those drop the attribute streams */
    if ((flags & O_TRUNC) && GetFileType(h) == FILE_TYPE_DISK && !SetEndOfFile(h))
    {
        DWORD e = GetLastError();
        CloseHandle(h);
        return fail(e);
    }
    fd = _open_osfhandle((intptr_t)h, (flags & (O_APPEND | O_RDONLY | O_WRONLY | O_RDWR)) | _O_BINARY | _O_NOINHERIT);
    if (fd < 0)
        CloseHandle(h);
    else if (fd < OPEN_TRACK)
    {
        g_open_track[fd].h = h;
        g_open_track[fd].flags = flags & (O_APPEND | O_RDONLY | O_WRONLY | O_RDWR);
    }
    return fd;
}

FILE *lxa_w32_fopen(const char *path, const char *mode)
{
    bool plus = strchr(mode, '+') != NULL;
    int flags;
    char m[4] = { mode[0], 'b', plus ? '+' : 0, 0 };
    FILE *f;
    int fd;

    switch (mode[0])
    {
        case 'w': flags = O_CREAT | O_TRUNC | (plus ? O_RDWR : O_WRONLY); break;
        case 'a': flags = O_CREAT | O_APPEND | (plus ? O_RDWR : O_WRONLY); break;
        default:  flags = plus ? O_RDWR : O_RDONLY; break;
    }
    fd = lxa_w32_open(path, flags, 0644);
    if (fd < 0)
        return NULL;
    f = _fdopen(fd, m);
    if (!f)
        _close(fd);
    return f;
}

int lxa_w32_access(const char *path, int mode)
{
    wchar_t w[WPATH];
    DWORD a;

    if (!to_wide(path, w))
        return -1;
    if (!wcscmp(w, L"NUL"))
        return 0;
    a = GetFileAttributesW(w);
    if (a == INVALID_FILE_ATTRIBUTES)
        return fail_last();
    if ((mode & 2) && (a & FILE_ATTRIBUTE_READONLY) && !(a & FILE_ATTRIBUTE_DIRECTORY))
    {
        errno = EACCES;
        return -1;
    }
    return 0;
}

int lxa_w32_mkdir(const char *path, int mode)
{
    wchar_t w[WPATH];
    (void)mode;
    if (!to_wide(path, w))
        return -1;
    return CreateDirectoryW(w, NULL) ? 0 : fail_path(w);
}

int lxa_w32_rmdir(const char *path)
{
    wchar_t w[WPATH];
    if (!to_wide(path, w))
        return -1;
    return RemoveDirectoryW(w) ? 0 : fail_last();
}

int lxa_w32_unlink(const char *path)
{
    wchar_t w[WPATH];
    DWORD a;

    if (!to_wide(path, w))
        return -1;
    a = GetFileAttributesW(w);
    if (a == INVALID_FILE_ATTRIBUTES)
        return fail_last();
    if (a & FILE_ATTRIBUTE_DIRECTORY)
    {
        if (a & FILE_ATTRIBUTE_REPARSE_POINT)        /* a directory symlink */
            return RemoveDirectoryW(w) ? 0 : fail_last();
        errno = EISDIR;
        return -1;
    }
    if (a & FILE_ATTRIBUTE_READONLY)                 /* POSIX deletes these */
        SetFileAttributesW(w, a & ~FILE_ATTRIBUTE_READONLY);
    if (DeleteFileW(w))
        return 0;
    DWORD e = GetLastError();
    if (a & FILE_ATTRIBUTE_READONLY)
        SetFileAttributesW(w, a);
    return fail(e);
}

/* the normalized path of an open handle, without the \\?\ prefix */
static bool handle_wpath(HANDLE h, wchar_t *out)
{
    DWORD l = GetFinalPathNameByHandleW(h, out, WPATH, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
    if (!l || l >= WPATH)
        return false;
    if (!wcsncmp(out, L"\\\\?\\UNC\\", 8))
        memmove(out + 2, out + 8, (wcslen(out + 8) + 1) * sizeof(wchar_t));
    else if (!wcsncmp(out, L"\\\\?\\", 4))
        memmove(out, out + 4, (wcslen(out + 4) + 1) * sizeof(wchar_t));
    return true;
}

/*
 * NTFS refuses to rename a directory while a file inside it is open, even
 * with FILE_SHARE_DELETE; AmigaOS 3.1 allows it and the open file stays
 * usable (test dos/rename_open).  Close lxa's own files under the
 * directory, rename it, and reopen them at the new place on the same
 * descriptor and position.
 */
static int rename_dir_with_open_files(const wchar_t *a, const wchar_t *b)
{
    static struct { int fd; int flags; int64_t pos; size_t rest; wchar_t path[WPATH]; } moved[32];
    wchar_t dir[WPATH], dest[WPATH];
    int n = 0, ok;
    size_t dl;
    DWORD e;
    HANDLE h;

    h = CreateFileW(a, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                    OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    ok = handle_wpath(h, dir);
    CloseHandle(h);
    if (!ok || !GetFullPathNameW(b, WPATH, dest, NULL))
        return 0;
    dl = wcslen(dir);

    for (int fd = 0; fd < OPEN_TRACK && n < 32; fd++)
    {
        h = g_open_track[fd].h;
        if (!h || (HANDLE)_get_osfhandle(fd) != h || !handle_wpath(h, moved[n].path))
            continue;
        if (_wcsnicmp(moved[n].path, dir, dl) || moved[n].path[dl] != L'\\')
            continue;
        moved[n].fd = fd;
        moved[n].flags = g_open_track[fd].flags;
        moved[n].pos = _lseeki64(fd, 0, SEEK_CUR);
        moved[n].rest = dl;
        n++;
    }
    if (!n)
        return 0;
    for (int i = 0; i < n; i++)
    {
        g_open_track[moved[i].fd].h = NULL;
        _close(moved[i].fd);
    }

    ok = MoveFileExW(a, b, 0);
    e = GetLastError();

    for (int i = 0; i < n; i++)
    {
        wchar_t p[WPATH];
        int f = moved[i].flags, nfd;
        DWORD access = (f & O_ACCMODE) == O_WRONLY ? GENERIC_WRITE
                     : (f & O_ACCMODE) == O_RDWR ? GENERIC_READ | GENERIC_WRITE : GENERIC_READ;

        if (ok)
            swprintf(p, WPATH, L"%ls%ls", dest, moved[i].path + moved[i].rest);
        else
            wcscpy(p, moved[i].path);
        h = CreateFileW(p, access, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h == INVALID_HANDLE_VALUE)
            continue;                   /* the descriptor stays closed */
        nfd = _open_osfhandle((intptr_t)h, f | _O_BINARY | _O_NOINHERIT);
        if (nfd < 0)
        {
            CloseHandle(h);
            continue;
        }
        if (nfd != moved[i].fd)
        {
            _dup2(nfd, moved[i].fd);
            _close(nfd);
        }
        g_open_track[moved[i].fd].h = (HANDLE)_get_osfhandle(moved[i].fd);
        g_open_track[moved[i].fd].flags = f;
        _lseeki64(moved[i].fd, moved[i].pos, SEEK_SET);
    }
    if (!ok)
    {
        fail(e);
        return -1;
    }
    return 1;
}

int lxa_w32_rename(const char *from, const char *to)
{
    wchar_t a[WPATH], b[WPATH];
    DWORD attr, e;
    if (!to_wide(from, a) || !to_wide(to, b))
        return -1;
    if (MoveFileExW(a, b, MOVEFILE_REPLACE_EXISTING))
        return 0;
    e = GetLastError();
    attr = GetFileAttributesW(a);
    if (e == ERROR_ACCESS_DENIED && attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY))
    {
        int r = rename_dir_with_open_files(a, b);
        if (r)
            return r > 0 ? 0 : -1;
    }
    return fail(e);
}

int lxa_w32_chmod(const char *path, int mode)
{
    wchar_t w[WPATH];
    DWORD a, n;

    if (!to_wide(path, w))
        return -1;
    a = GetFileAttributesW(w);
    if (a == INVALID_FILE_ATTRIBUTES)
        return fail_last();
    if (a & FILE_ATTRIBUTE_DIRECTORY)
        return 0;
    n = (mode & S_IWUSR) ? a & ~FILE_ATTRIBUTE_READONLY : a | FILE_ATTRIBUTE_READONLY;
    return n == a || SetFileAttributesW(w, n ? n : FILE_ATTRIBUTE_NORMAL) ? 0 : fail_last();
}

char *lxa_w32_mkdtemp(char *tmpl)
{
    static const char set[] = "abcdefghijklmnopqrstuvwxyz0123456789";
    size_t l = strlen(tmpl);
    LARGE_INTEGER q;

    if (l < 6 || strcmp(tmpl + l - 6, "XXXXXX"))
    {
        errno = EINVAL;
        return NULL;
    }
    QueryPerformanceCounter(&q);
    uint64_t x = (uint64_t)q.QuadPart ^ ((uint64_t)GetCurrentProcessId() << 32);
    for (int attempt = 0; attempt < 100; attempt++)
    {
        for (int i = 0; i < 6; i++)
        {
            x = x * 6364136223846793005ull + 1442695040888963407ull;
            tmpl[l - 6 + i] = set[(x >> 33) % 36];
        }
        if (lxa_w32_mkdir(tmpl, 0700) == 0)
            return tmpl;
        if (errno != EEXIST)
            return NULL;
    }
    return NULL;
}

int lxa_w32_utimensat(int dirfd, const char *path, const struct timespec ts[2], int flags)
{
    wchar_t w[WPATH];
    FILETIME at = ts_to_ft(ts[0]), mt = ts_to_ft(ts[1]);
    HANDLE h;
    BOOL ok;

    (void)dirfd; (void)flags;
    if (!to_wide(path, w))
        return -1;
    h = open_meta(w, FILE_WRITE_ATTRIBUTES, true);
    if (h == INVALID_HANDLE_VALUE)
        return fail_last();
    ok = SetFileTime(h, NULL, &at, &mt);
    if (!ok)
        fail_last();
    CloseHandle(h);
    return ok ? 0 : -1;
}

/* ------------------------------------------------------------------ links */

typedef struct {
    ULONG tag;
    USHORT len, reserved;
    USHORT sub_off, sub_len, print_off, print_len;
    union {
        struct { ULONG flags; WCHAR buf[1]; } sym;
        struct { WCHAR buf[1]; } mount;
    } u;
} reparse_t;

ssize_t lxa_w32_readlink(const char *path, char *buf, size_t len)
{
    wchar_t w[WPATH], target[WPATH];
    union { reparse_t r; char raw[16 * 1024]; } d;
    char out[PATH_MAX];
    const WCHAR *base;
    DWORD got;
    HANDLE h;
    size_t n;

    if (!to_wide(path, w))
        return -1;
    h = open_meta(w, 0, false);
    if (h == INVALID_HANDLE_VALUE)
        return fail_last();
    BOOL ok = DeviceIoControl(h, FSCTL_GET_REPARSE_POINT, NULL, 0, &d, sizeof(d), &got, NULL);
    CloseHandle(h);
    if (!ok || (d.r.tag != IO_REPARSE_TAG_SYMLINK && d.r.tag != IO_REPARSE_TAG_MOUNT_POINT))
    {
        errno = EINVAL;                              /* not a link */
        return -1;
    }
    base = d.r.tag == IO_REPARSE_TAG_SYMLINK ? d.r.u.sym.buf : d.r.u.mount.buf;
    n = d.r.print_len / sizeof(WCHAR);
    if (n >= WPATH)
    {
        errno = ENAMETOOLONG;
        return -1;
    }
    memcpy(target, (const char *)base + d.r.print_off, n * sizeof(WCHAR));
    target[n] = 0;
    for (size_t i = 0; i < n; i++)                   /* relative links */
        if (target[i] == L'\\' && target[1] != L':' && target[0] != L'\\')
            target[i] = L'/';
    if (!from_wide_path(target, out, sizeof(out)))
    {
        errno = ENAMETOOLONG;
        return -1;
    }
    n = strlen(out);
    if (n > len)
        n = len;
    memcpy(buf, out, n);
    return (ssize_t)n;
}

int lxa_w32_symlink(const char *target, const char *path)
{
    wchar_t t[WPATH], p[WPATH];
    struct lxa_stat st;
    DWORD flags = 0x2;                  /* ..._ALLOW_UNPRIVILEGED_CREATE */

    if (!to_wide(target, t) || !to_wide(path, p))
        return -1;
    if (lxa_stat(target, &st) == 0 && S_ISDIR(st.st_mode))
        flags |= SYMBOLIC_LINK_FLAG_DIRECTORY;
    return CreateSymbolicLinkW(p, t, flags) ? 0 : fail_last();
}

int lxa_w32_link(const char *from, const char *to)
{
    wchar_t a[WPATH], b[WPATH];
    if (!to_wide(from, a) || !to_wide(to, b))
        return -1;
    return CreateHardLinkW(b, a, NULL) ? 0 : fail_last();
}

/* --------------------------------------------- attributes (NTFS streams) */

static bool stream_path(const char *path, const char *name, wchar_t *w)
{
    wchar_t n[128];
    if (!to_wide(path, w) || !bytes_to_wide(name, n, 128))
        return false;
    if (wcslen(w) + wcslen(n) + 2 >= WPATH)
    {
        errno = ENAMETOOLONG;
        return false;
    }
    wcscat(w, L":");
    wcscat(w, n);
    return true;
}

ssize_t lxa_w32_getxattr(const char *path, const char *name, void *value, size_t size)
{
    wchar_t w[WPATH];
    DWORD got = 0;
    HANDLE h;

    if (!stream_path(path, name, w))
        return -1;
    h = CreateFileW(w, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                    NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return fail_last();
    BOOL ok = ReadFile(h, value, (DWORD)size, &got, NULL);
    CloseHandle(h);
    return ok ? (ssize_t)got : fail_last();
}

ssize_t lxa_w32_fgetxattr(int fd, const char *name, void *value, size_t size)
{
    char path[PATH_MAX];
    if (lxa_win32_fd_path(fd, path, sizeof(path)) < 0)
        return -1;
    return lxa_w32_getxattr(path, name, value, size);
}

/* Writing a stream changes the file's modification date, which a Unix
 * attribute does not: put the old dates back. */
static int change_stream(const char *path, const char *name, const void *value, size_t size, bool del)
{
    wchar_t w[WPATH], f[WPATH];
    FILETIME c, a, m;
    HANDLE meta, h;
    DWORD done, e = 0;
    bool times;

    if (!to_wide(path, f) || !stream_path(path, name, w))
        return -1;
    meta = open_meta(f, FILE_READ_ATTRIBUTES | FILE_WRITE_ATTRIBUTES, true);
    times = meta != INVALID_HANDLE_VALUE && GetFileTime(meta, &c, &a, &m);

    if (del)
    {
        if (!DeleteFileW(w))
            e = GetLastError();
    }
    else
    {
        h = CreateFileW(w, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                        NULL, CREATE_ALWAYS, FILE_FLAG_BACKUP_SEMANTICS, NULL);
        if (h == INVALID_HANDLE_VALUE)
            e = GetLastError();
        else
        {
            if (!WriteFile(h, value, (DWORD)size, &done, NULL) || done != size)
                e = GetLastError() ? GetLastError() : ERROR_DISK_FULL;
            CloseHandle(h);
        }
    }
    if (times)
        SetFileTime(meta, NULL, &a, &m);
    if (meta != INVALID_HANDLE_VALUE)
        CloseHandle(meta);
    return e ? fail(e) : 0;
}

int lxa_w32_setxattr(const char *path, const char *name, const void *value, size_t size, int flags)
{
    (void)flags;
    return change_stream(path, name, value, size, false);
}

int lxa_w32_removexattr(const char *path, const char *name)
{
    return change_stream(path, name, NULL, 0, true);
}

/* ------------------------------------------------------------ descriptors */

int lxa_w32_fcntl(int fd, int cmd, ...)
{
    va_list ap;
    int min;

    if (_get_osfhandle(fd) == -1)
    {
        errno = EBADF;
        return -1;
    }
    if (cmd == F_GETFD)
        return 0;
    if (cmd != F_DUPFD_CLOEXEC)
    {
        errno = EINVAL;
        return -1;
    }
    va_start(ap, cmd);
    min = va_arg(ap, int);
    va_end(ap);
    for (int n = min; n < 8192; n++)
        if (_get_osfhandle(n) == -1)
        {
            if (_dup2(fd, n) != 0)
                return -1;
            if (fd >= 0 && fd < OPEN_TRACK && n < OPEN_TRACK &&
                g_open_track[fd].h && (HANDLE)_get_osfhandle(fd) == g_open_track[fd].h)
            {
                g_open_track[n].h = (HANDLE)_get_osfhandle(n);
                g_open_track[n].flags = g_open_track[fd].flags;
            }
            return n;
        }
    errno = EMFILE;
    return -1;
}

int lxa_w32_flock(int fd, int op)
{
    HANDLE h = (HANDLE)_get_osfhandle(fd);
    OVERLAPPED o = { 0 };

    o.OffsetHigh = 0x40000000;        /* far past the data: advisory only */
    if (op & LOCK_UN)
        return UnlockFileEx(h, 0, 1, 0, &o) ? 0 : fail_last();
    return LockFileEx(h, LOCKFILE_EXCLUSIVE_LOCK, 0, 1, 0, &o) ? 0 : fail_last();
}

static ssize_t pio(int fd, void *buf, size_t len, int64_t off, bool wr)
{
    HANDLE h = (HANDLE)_get_osfhandle(fd);
    int64_t pos = _lseeki64(fd, 0, SEEK_CUR);
    OVERLAPPED o = { 0 };
    DWORD n = 0;
    BOOL ok;

    o.Offset = (DWORD)off;
    o.OffsetHigh = (DWORD)(off >> 32);
    ok = wr ? WriteFile(h, buf, (DWORD)len, &n, &o) : ReadFile(h, buf, (DWORD)len, &n, &o);
    if (!ok && (wr || GetLastError() != ERROR_HANDLE_EOF))
        return fail_last();
    _lseeki64(fd, pos, SEEK_SET);
    return (ssize_t)n;
}

ssize_t lxa_w32_pread(int fd, void *buf, size_t len, int64_t off)
{
    return pio(fd, buf, len, off, false);
}

ssize_t lxa_w32_pwrite(int fd, const void *buf, size_t len, int64_t off)
{
    return pio(fd, (void *)buf, len, off, true);
}

/* ---------------------------------------------------------- console input */

/*
 * A Windows console reports "input available" for every key event, but a
 * read then blocks until Return - and would stop all Amiga tasks.  A Unix
 * terminal is ready only once a line is complete.  A reader thread gives
 * the same behaviour.
 */
static CRITICAL_SECTION s_in_lock;
static HANDLE s_in_data, s_in_want;
static char  *s_in_buf;
static size_t s_in_len, s_in_cap;
static bool   s_in_eof;
static bool   s_in_started;

static DWORD WINAPI console_reader(void *arg)
{
    char line[1024];
    (void)arg;
    for (;;)
    {
        WaitForSingleObject(s_in_want, INFINITE);   /* only read when asked */
        int n = _read(0, line, sizeof(line));
        EnterCriticalSection(&s_in_lock);
        if (n <= 0)
            s_in_eof = true;
        else
        {
            if (s_in_len + (size_t)n > s_in_cap)
            {
                s_in_cap = (s_in_len + (size_t)n) * 2;
                s_in_buf = realloc(s_in_buf, s_in_cap);
                if (!s_in_buf)
                    abort();
            }
            memcpy(s_in_buf + s_in_len, line, (size_t)n);
            s_in_len += (size_t)n;
        }
        SetEvent(s_in_data);
        LeaveCriticalSection(&s_in_lock);
    }
    return 0;
}

/* wait up to ms for a complete line; ends a pending end-of-file */
static bool console_wait(DWORD ms)
{
    bool ready;

    if (!s_in_started)
    {
        HANDLE t;
        InitializeCriticalSection(&s_in_lock);
        s_in_data = CreateEventW(NULL, TRUE, FALSE, NULL);    /* manual reset */
        s_in_want = CreateEventW(NULL, FALSE, FALSE, NULL);
        t = CreateThread(NULL, 0, console_reader, NULL, 0, NULL);
        if (!t)
            return false;
        CloseHandle(t);
        s_in_started = true;
        SetEvent(s_in_want);
    }
    ready = WaitForSingleObject(s_in_data, ms) == WAIT_OBJECT_0;
    return ready;
}

int lxa_w32_read(int fd, void *buf, unsigned int len)
{
    int n;

    if (fd != 0 || !_isatty(0))
    {
        n = _read(fd, buf, len);
        if (n < 0 && errno == EPIPE)        /* the writer closed the pipe */
            n = 0;
        return n;
    }
    if (!len)
        return 0;
    console_wait(INFINITE);
    EnterCriticalSection(&s_in_lock);
    n = (int)(s_in_len < len ? s_in_len : len);
    memcpy(buf, s_in_buf, (size_t)n);
    s_in_len -= (size_t)n;
    memmove(s_in_buf, s_in_buf + n, s_in_len);
    if (n == 0)
        s_in_eof = false;
    if (!s_in_len && !s_in_eof)
    {
        ResetEvent(s_in_data);
        SetEvent(s_in_want);
    }
    LeaveCriticalSection(&s_in_lock);
    return n;
}

static bool fd_ready(int fd, DWORD ms)
{
    HANDLE h = (HANDLE)_get_osfhandle(fd);
    DWORD avail = 0;

    if (h == INVALID_HANDLE_VALUE)
        return false;
    if (fd == 0 && _isatty(0))
        return console_wait(ms);
    if (GetFileType(h) != FILE_TYPE_PIPE)
        return true;                        /* files and NUL never block */
    for (ULONGLONG end = GetTickCount64() + ms;; Sleep(1))
    {
        if (!PeekNamedPipe(h, NULL, 0, NULL, &avail, NULL) || avail)
            return true;                    /* data, or end of file */
        if (GetTickCount64() >= end)
            return false;
    }
}

int lxa_w32_select(int n, lxa_fd_set *rd, lxa_fd_set *wr, lxa_fd_set *ex, struct timeval *tv)
{
    DWORD ms = tv ? (DWORD)(tv->tv_sec * 1000 + (tv->tv_usec + 999) / 1000) : INFINITE;
    int cnt = 0;

    (void)wr; (void)ex;
    /* lxa only ever waits for a single descriptor */
    for (int fd = 0; rd && fd < n && fd < FD_SETSIZE; fd++)
        if (FD_ISSET(fd, rd))
        {
            if (fd_ready(fd, ms))
                cnt++;
            else
                FD_CLR(fd, rd);
        }
    return cnt;
}

char *lxa_w32_readline(const char *prompt)
{
    char line[1024];
    int n = 0;
    char c;

    fputs(prompt, stdout);
    fflush(stdout);
    while (lxa_w32_read(0, &c, 1) == 1)
    {
        if (c == '\n')
        {
            line[n] = 0;
            return _strdup(line);
        }
        if (c != '\r' && n < (int)sizeof(line) - 1)
            line[n++] = c;
    }
    return NULL;
}

/* ------------------------------------------------------------------ timer */

static void (*s_alarm)(int);
static int64_t s_interval, s_next, s_freq;
static bool s_fine;

int lxa_sigaction(int sig, const struct lxa_sigaction *act, struct lxa_sigaction *old)
{
    (void)old;
    if (sig != SIGALRM)
    {
        errno = EINVAL;
        return -1;
    }
    s_alarm = act->sa_handler;
    return 0;
}

int lxa_w32_setitimer(int which, const struct itimerval *val, struct itimerval *old)
{
    LARGE_INTEGER q;
    int64_t us = (int64_t)val->it_interval.tv_sec * 1000000 + val->it_interval.tv_usec;

    (void)which; (void)old;
    QueryPerformanceFrequency(&q);
    s_freq = q.QuadPart;
    QueryPerformanceCounter(&q);
    s_interval = us * s_freq / 1000000;
    s_next = q.QuadPart + s_interval;

    /* idle tasks sleep 1 ms; the default granularity is 15.6 ms */
    if ((s_interval != 0) != s_fine)
    {
        s_fine = s_interval != 0;
        if (s_fine)
            timeBeginPeriod(1);
        else
            timeEndPeriod(1);
    }
    return 0;
}

void lxa_win32_poll_alarm(void)
{
    LARGE_INTEGER q;

    if (!s_interval)
        return;
    QueryPerformanceCounter(&q);
    if (q.QuadPart < s_next)
        return;
    s_next += s_interval;
    if (s_next <= q.QuadPart)               /* missed ticks collapse into one */
        s_next = q.QuadPart + s_interval;
    if (s_alarm)
        s_alarm(SIGALRM);
}

/* --------------------------------------------------------------- start-up */

int lxa_w32_setenv(const char *name, const char *value, int overwrite)
{
    char tmp[PATH_MAX];

    if (!overwrite && getenv(name))
        return 0;
    snprintf(tmp, sizeof(tmp), "%s", value);
    lxa_win32_posix_path(tmp);
    return _putenv_s(name, tmp) == 0 ? 0 : -1;
}

static void env_path(const char *name, const char *fallback)
{
    const char *v = getenv(name);
    if (!v || !*v)
        v = fallback ? getenv(fallback) : NULL;
    if (v && *v)
        lxa_w32_setenv(name, v, 1);
}

static void ignore_invalid_parameter(const wchar_t *e, const wchar_t *f, const wchar_t *file,
                                     unsigned line, uintptr_t r)
{
    (void)e; (void)f; (void)file; (void)line; (void)r;
}

static UINT s_old_cp, s_old_out_cp;

static void restore_console(void)
{
    if (s_old_out_cp)
        SetConsoleOutputCP(s_old_out_cp);
    if (s_old_cp)
        SetConsoleCP(s_old_cp);
}

__attribute__((constructor)) static void lxa_win32_init(void)
{
    /* a bad descriptor is EBADF, not the end of the process */
    _set_invalid_parameter_handler(ignore_invalid_parameter);

    env_path("HOME", "USERPROFILE");
    env_path("TMPDIR", "TEMP");
    env_path("LXA_PREFIX", NULL);
    env_path("LXA_DATA_DIR", NULL);

    /* no CR/LF translation: Amiga programs read and write bytes */
    _setmode(1, _O_BINARY);
    _setmode(2, _O_BINARY);
    if (!_isatty(0))
        _setmode(0, _O_BINARY);

    if (_isatty(1))
    {
        HANDLE h = (HANDLE)_get_osfhandle(1);
        DWORD mode;
        s_old_out_cp = GetConsoleOutputCP();
        s_old_cp = GetConsoleCP();
        SetConsoleOutputCP(1252);           /* Amiga text is Latin-1 */
        SetConsoleCP(1252);
        if (GetConsoleMode(h, &mode))
            SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        atexit(restore_console);
    }
}
