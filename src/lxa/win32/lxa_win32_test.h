/*
 * lxa_win32_test.h - POSIX calls the GTest drivers use, for Windows hosts.
 *
 * Force-included into the C++ test drivers only.  They hand paths to
 * std::ifstream and std::filesystem as well as to liblxa, so host paths stay
 * native here ("C:/dir"), and "/tmp" is \tmp on the current drive, which is
 * what the C++ library makes of it.
 */
#ifndef LXA_WIN32_TEST_H
#define LXA_WIN32_TEST_H
#ifdef __cplusplus

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits.h>
#include <string>
#include <vector>
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <unistd.h>
#include <sys/stat.h>

#undef PATH_MAX
#define PATH_MAX 4096

extern "C" {
extern bool lxa_win32_tmp_is_root;
char *lxa_w32_mkdtemp(char *tmpl);
int lxa_w32_mkdir(const char *path, int mode);
int lxa_w32_setenv(const char *name, const char *value, int overwrite);
}

inline const bool lxa_win32_test_init = [] {
    std::error_code ec;
    std::filesystem::create_directories("/tmp", ec);
    lxa_win32_tmp_is_root = true;
    return true;
}();

inline char *lxa_test_realpath(const char *path, char *out)
{
    std::error_code ec;
    std::string s = std::filesystem::canonical(path, ec).generic_string();
    if (ec || s.size() >= PATH_MAX)
        return nullptr;
    return out ? strcpy(out, s.c_str()) : strdup(s.c_str());
}

/* the drivers run "rm -rf a b", "mkdir -p dir" and "cp 'a' 'b'", also joined by && */
inline int lxa_test_system(const char *cmd)
{
    namespace fs = std::filesystem;
    std::vector<std::string> w;
    std::string cur;
    bool quoted = false, any = false;
    std::error_code ec;

    if (const char *next = strstr(cmd, " && "))
    {
        int rc = lxa_test_system(std::string(cmd, next - cmd).c_str());
        return rc ? rc : lxa_test_system(next + 4);
    }
    for (const char *p = cmd;; p++)
    {
        if (*p == '\'') { quoted = !quoted; any = true; }
        else if (!*p || (*p == ' ' && !quoted))
        {
            if (any) w.push_back(cur);
            cur.clear(); any = false;
            if (!*p) break;
        }
        else { cur += *p; any = true; }
    }
    if (w.size() >= 3 && w[0] == "rm" && w[1] == "-rf")
    {
        for (size_t i = 2; i < w.size(); i++)
            if (fs::path(w[i]).has_relative_path())      /* never a drive root */
                fs::remove_all(w[i], ec);
        return 0;
    }
    if (w.size() == 3 && w[0] == "mkdir" && w[1] == "-p")
    {
        fs::create_directories(w[2], ec);
        return ec ? 1 : 0;
    }
    if (w.size() == 3 && w[0] == "cp")
    {
        fs::path to = w[2];
        if (fs::is_directory(to)) to /= fs::path(w[1]).filename();
        fs::copy_file(w[1], to, fs::copy_options::overwrite_existing, ec);
        return ec ? 1 : 0;
    }
    fprintf(stderr, "lxa_win32_test.h: unsupported command: %s\n", cmd);
    return 127;
}

#define mkdtemp(t)       lxa_w32_mkdtemp(t)
#define mkdir(p, m)      lxa_w32_mkdir((p), (m))
#define realpath(p, o)   lxa_test_realpath((p), (o))
#define setenv(n, v, o)  lxa_w32_setenv((n), (v), (o))
#define unsetenv(n)      _putenv_s((n), "")
#define system(c)        lxa_test_system(c)
#define pipe(f)          _pipe((f), 65536, _O_BINARY)

#endif /* __cplusplus */
#endif /* LXA_WIN32_TEST_H */
