/* io.h -- Linux: the low-level file functions of MSVC's C library. */
#ifndef DFSRC_LINUX_IO_H
#define DFSRC_LINUX_IO_H
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#ifndef O_BINARY
#define O_BINARY 0
#endif
#define _O_BINARY O_BINARY
#define _O_RDONLY O_RDONLY
#define _O_WRONLY O_WRONLY
#define _O_RDWR O_RDWR
#define _O_CREAT O_CREAT
#define _O_TRUNC O_TRUNC
#define _open open
#define _close close
#define _read read
#define _write write
#define _lseek lseek
#define _access access
#define _unlink unlink
#include <stdint.h>
#include <time.h>
#ifdef __cplusplus
extern "C" {
#endif
/* _findfirst and its friends (src/platform/linux/, on opendir) */
#define _A_NORMAL 0x00
#define _A_RDONLY 0x01
#define _A_HIDDEN 0x02
#define _A_SYSTEM 0x04
#define _A_SUBDIR 0x10
#define _A_ARCH 0x20
struct _finddata_t {
    unsigned attrib;
    time_t time_create;
    time_t time_access;
    time_t time_write;
    unsigned long size;
    char name[260];
};
intptr_t _findfirst(const char *pattern, struct _finddata_t *fd);
int _findnext(intptr_t h, struct _finddata_t *fd);
int _findclose(intptr_t h);
#ifdef __cplusplus
}
#endif
#endif
