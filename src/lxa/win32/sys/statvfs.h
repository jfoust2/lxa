/* sys/statvfs.h for Windows */
#pragma once
struct statvfs { unsigned long f_bsize, f_frsize, f_blocks, f_bfree, f_bavail; };
int lxa_w32_statvfs(const char *path, struct statvfs *out);
#define statvfs(p, b) lxa_w32_statvfs((p), (b))
