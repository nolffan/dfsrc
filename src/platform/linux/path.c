/* path.c -- Linux: the game's Windows paths on the Linux file system.
 *
 * The game builds its paths with backslashes and names its files in any
 * case (RESOURCE.PFF, resource.pff): Windows does not mind, Linux does.
 * w32_path gives the Linux path of the file; the C library's file
 * functions that the game calls with its own paths (fopen, open, ...) go
 * through it too, by the linker's --wrap (the __wrap_ functions below).
 */
#include "win32_internal.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* the entry of dir whose name is name in another case: into out */
static int find_case(const char *dir, const char *name, char *out, size_t size)
{
    DIR *d = opendir(dir[0] ? dir : ".");
    struct dirent *e;
    int found = 0;
    if (!d)
        return 0;
    while ((e = readdir(d)) != NULL) {
        if (!strcasecmp(e->d_name, name)) {
            snprintf(out, size, "%s", e->d_name);
            found = 1;
            break;
        }
    }
    closedir(d);
    return found;
}

char *w32_path(const char *in, char *out, size_t size)
{
    char buf[4096];
    char *p, *part, *next;
    size_t n;
    int trailing;
    struct stat st;

    if (!in || size == 0) {
        if (size)
            out[0] = 0;
        return out;
    }
    /* "X:" of a drive: the path is the same without it */
    if (isalpha((unsigned char)in[0]) && in[1] == ':')
        in += 2;
    snprintf(buf, sizeof(buf), "%s", in);
    for (p = buf; *p; p++)
        if (*p == '\\')
            *p = '/';
    /* as it is, when it exists (the most common case, and the fastest) */
    if (stat(buf, &st) == 0) {
        snprintf(out, size, "%s", buf);
        return out;
    }
    /* each part in turn, in the case found on the disk */
    out[0] = 0;
    n = 0;
    part = buf;
    if (*part == '/') {
        snprintf(out, size, "/");
        n = 1;
        while (*part == '/')
            part++;
    }
    trailing = strlen(buf) > 1 && buf[strlen(buf) - 1] == '/';
    for (; part && *part; part = next) {
        char real[NAME_MAX + 1];
        const char *use = part;
        next = strchr(part, '/');
        if (next) {
            *next++ = 0;
            while (*next == '/')
                next++;
        }
        if (strcmp(part, ".") && strcmp(part, "..")) {
            char probe[4096];
            snprintf(probe, sizeof(probe), "%s%s", out, part);
            if (stat(probe, &st) != 0) {
                char dir[4096];
                snprintf(dir, sizeof(dir), "%s", out[0] ? out : ".");
                if (find_case(dir, part, real, sizeof(real)))
                    use = real;
            }
        }
        n += snprintf(out + n, n < size ? size - n : 0, "%s%s", use, next && *next ? "/" : "");
        if (n >= size)
            break;
    }
    /* "dir\" stays a directory's path, with its slash */
    if (trailing && n + 1 < size && n && out[n - 1] != '/') {
        out[n++] = '/';
        out[n] = 0;
    }
    return out;
}

static int match(const char *p, const char *n)
{
    for (; *p; p++, n++) {
        if (*p == '*') {
            while (*p == '*')
                p++;
            if (!*p)
                return 1;
            for (;; n++) {
                if (match(p, n))
                    return 1;
                if (!*n)
                    return 0;
            }
        }
        if (!*n)
            return 0;
        if (*p != '?' && tolower((unsigned char)*p) != tolower((unsigned char)*n))
            return 0;
    }
    return *n == 0;
}

int w32_match(const char *pattern, const char *name)
{
    size_t len = strlen(pattern);
    if (!strcmp(pattern, "*.*") || !strcmp(pattern, "*"))
        return 1;
    if (match(pattern, name))
        return 1;
    /* "name.*" matches "name" too, as on Windows */
    if (len >= 2 && !strcmp(pattern + len - 2, ".*")) {
        char base[NAME_MAX + 1];
        snprintf(base, sizeof(base), "%.*s", (int)(len - 2), pattern);
        return match(base, name);
    }
    return 0;
}

/* --- the C library's file functions, by the linker's --wrap ----------- */

FILE *__real_fopen(const char *path, const char *mode);
int __real_open(const char *path, int flags, ...);
int __real_remove(const char *path);
int __real_rename(const char *from, const char *to);
int __real_unlink(const char *path);
int __real_access(const char *path, int mode);
int __real_mkdir(const char *path, mode_t mode);

FILE *__wrap_fopen(const char *path, const char *mode)
{
    char p[4096];
    return __real_fopen(w32_path(path, p, sizeof(p)), mode);
}

int __wrap_open(const char *path, int flags, ...)
{
    char p[4096];
    mode_t mode = 0;
    if (flags & O_CREAT) {
        va_list ap;
        va_start(ap, flags);
        mode = (mode_t)va_arg(ap, int);
        va_end(ap);
    }
    return __real_open(w32_path(path, p, sizeof(p)), flags, mode);
}

int __wrap_remove(const char *path)
{
    char p[4096];
    return __real_remove(w32_path(path, p, sizeof(p)));
}

int __wrap_rename(const char *from, const char *to)
{
    char a[4096], b[4096];
    return __real_rename(w32_path(from, a, sizeof(a)), w32_path(to, b, sizeof(b)));
}

int __wrap_unlink(const char *path)
{
    char p[4096];
    return __real_unlink(w32_path(path, p, sizeof(p)));
}

int __wrap_access(const char *path, int mode)
{
    char p[4096];
    return __real_access(w32_path(path, p, sizeof(p)), mode);
}

int __wrap_mkdir(const char *path, mode_t mode)
{
    char p[4096];
    return __real_mkdir(w32_path(path, p, sizeof(p)), mode);
}
