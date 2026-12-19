/* sys/xattr.h for Windows: user attributes are NTFS alternate data streams */
#pragma once
#include <sys/types.h>
#include <stddef.h>
ssize_t lxa_w32_getxattr(const char *path, const char *name, void *value, size_t size);
ssize_t lxa_w32_fgetxattr(int fd, const char *name, void *value, size_t size);
int lxa_w32_setxattr(const char *path, const char *name, const void *value, size_t size, int flags);
int lxa_w32_removexattr(const char *path, const char *name);
#define getxattr    lxa_w32_getxattr
#define fgetxattr   lxa_w32_fgetxattr
#define setxattr    lxa_w32_setxattr
#define removexattr lxa_w32_removexattr
