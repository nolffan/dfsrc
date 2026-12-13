/* crt.c -- Linux: the functions and data of MSVC's C library that the
 * game uses and glibc has not (dfsrc_crt.h, io.h, process.h). */
#include "win32_internal.h"

#include <ctype.h>
#include <dirent.h>
#include <io.h>
#include <process.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

char *_strupr(char *s)
{
    char *p;
    for (p = s; p && *p; p++)
        *p = (char)toupper((unsigned char)*p);
    return s;
}

char *_strlwr(char *s)
{
    char *p;
    for (p = s; p && *p; p++)
        *p = (char)tolower((unsigned char)*p);
    return s;
}

char *_itoa(int value, char *buf, int radix)
{
    char tmp[40];
    unsigned int v;
    int i = 0, neg = 0, k = 0;
    if (radix < 2 || radix > 36) {
        buf[0] = 0;
        return buf;
    }
    /* negative only in base 10, as MSVC */
    if (radix == 10 && value < 0) {
        neg = 1;
        v = 0u - (unsigned int)value;
    } else {
        v = (unsigned int)value;
    }
    do {
        int d = (int)(v % (unsigned)radix);
        tmp[i++] = (char)(d < 10 ? '0' + d : 'a' + d - 10);
        v /= (unsigned)radix;
    } while (v);
    if (neg)
        buf[k++] = '-';
    while (i)
        buf[k++] = tmp[--i];
    buf[k] = 0;
    return buf;
}

/* a 32-bit int, little-endian as on Windows (x86) */
int _getw(FILE *f)
{
    int w;
    return fread(&w, sizeof(w), 1, f) == 1 ? w : EOF;
}

int _putw(int w, FILE *f)
{
    return fwrite(&w, sizeof(w), 1, f) == 1 ? w : EOF;
}

/* --- the classes of characters (MSVC's _ctype table, the "C" locale) --- */

static unsigned short s_Classes[257];    /* [0]: EOF, then 0..255 */
unsigned short *_pctype = s_Classes + 1;
int __mb_cur_max = 1;

__attribute__((constructor)) static void ctype_init(void)
{
    int c;
    for (c = 0; c < 128; c++) {
        unsigned short m = 0;
        if (isupper(c)) m |= _UPPER;
        if (islower(c)) m |= _LOWER;
        if (isdigit(c)) m |= _DIGIT;
        if (isspace(c)) m |= _SPACE;
        if (ispunct(c)) m |= _PUNCT;
        if (iscntrl(c)) m |= _CONTROL;
        if (c == ' ') m |= _BLANK;
        if (isxdigit(c)) m |= _HEX;
        s_Classes[c + 1] = m;
    }
}

int _isctype(int c, int mask)
{
    if (c < -1 || c > 255)
        return 0;
    return s_Classes[c + 1] & mask;
}

/* --- paths ------------------------------------------------------------- */

/* MSVC's _splitpath: the drive ("C:"), the directory (to its last slash,
 * with it), the name and the extension (from the last dot, with it) */
void _splitpath(const char *path, char *drive, char *dir, char *fname, char *ext)
{
    const char *p = path, *slash = NULL, *dot = NULL, *s;
    size_t n;
    if (drive)
        drive[0] = 0;
    if (p[0] && p[1] == ':') {
        if (drive) {
            drive[0] = p[0];
            drive[1] = ':';
            drive[2] = 0;
        }
        p += 2;
    }
    for (s = p; *s; s++) {
        if (*s == '\\' || *s == '/')
            slash = s;
        else if (*s == '.')
            dot = s;
    }
    if (dot && slash && dot < slash)
        dot = NULL;
    if (dir) {
        n = slash ? (size_t)(slash + 1 - p) : 0;
        if (n > _MAX_DIR - 1)
            n = _MAX_DIR - 1;
        memcpy(dir, p, n);
        dir[n] = 0;
    }
    s = slash ? slash + 1 : p;
    if (fname) {
        n = dot ? (size_t)(dot - s) : strlen(s);
        if (n > _MAX_FNAME - 1)
            n = _MAX_FNAME - 1;
        memcpy(fname, s, n);
        fname[n] = 0;
    }
    if (ext)
        snprintf(ext, _MAX_EXT, "%s", dot ? dot : "");
}

/* path may be one of the parts (file.c does that) */
void _makepath(char *path, const char *drive, const char *dir, const char *fname, const char *ext)
{
    char out[1024];
    size_t n = 0;
    if (drive && drive[0])
        n += (size_t)snprintf(out + n, sizeof(out) - n, "%c:", drive[0]);
    if (dir && dir[0]) {
        size_t l = strlen(dir);
        n += (size_t)snprintf(out + n, sizeof(out) - n, "%s%s", dir,
                              (dir[l - 1] == '\\' || dir[l - 1] == '/') ? "" : "\\");
    }
    if (fname)
        n += (size_t)snprintf(out + n, sizeof(out) - n, "%s", fname);
    if (ext && ext[0])
        n += (size_t)snprintf(out + n, sizeof(out) - n, "%s%s", ext[0] == '.' ? "" : ".", ext);
    memcpy(path, out, n + 1);
}

/* --- _findfirst -------------------------------------------------------- */

typedef struct {
    DIR *dir;
    char dirpath[4096];
    char pattern[NAME_MAX + 1];
} finder;

static int find_fill(finder *f, struct _finddata_t *fd)
{
    struct dirent *e;
    while ((e = readdir(f->dir)) != NULL) {
        char full[4096 + NAME_MAX + 2];
        struct stat st;
        if (!w32_match(f->pattern, e->d_name))
            continue;
        snprintf(full, sizeof(full), "%s/%s", f->dirpath, e->d_name);
        memset(fd, 0, sizeof(*fd));
        if (stat(full, &st) == 0) {
            fd->attrib = S_ISDIR(st.st_mode) ? _A_SUBDIR : _A_NORMAL;
            fd->size = (unsigned long)st.st_size;
            fd->time_write = st.st_mtime;
            fd->time_access = st.st_atime;
            fd->time_create = st.st_ctime;
        }
        snprintf(fd->name, sizeof(fd->name), "%s", e->d_name);
        return 0;
    }
    return -1;
}

intptr_t _findfirst(const char *pattern, struct _finddata_t *fd)
{
    char win[4096], *slash, *p;
    finder *f = (finder *)calloc(1, sizeof(*f));
    if (!f)
        return -1;
    snprintf(win, sizeof(win), "%s", pattern);
    for (p = win; *p; p++)
        if (*p == '\\')
            *p = '/';
    slash = strrchr(win, '/');
    if (slash) {
        *slash = 0;
        w32_path(win[0] ? win : "/", f->dirpath, sizeof(f->dirpath));
        snprintf(f->pattern, sizeof(f->pattern), "%s", slash + 1);
    } else {
        snprintf(f->dirpath, sizeof(f->dirpath), ".");
        snprintf(f->pattern, sizeof(f->pattern), "%s", win);
    }
    f->dir = opendir(f->dirpath);
    if (!f->dir || find_fill(f, fd) != 0) {
        if (f->dir)
            closedir(f->dir);
        free(f);
        return -1;
    }
    return (intptr_t)f;
}

int _findnext(intptr_t h, struct _finddata_t *fd)
{
    return h == -1 ? -1 : find_fill((finder *)h, fd);
}

int _findclose(intptr_t h)
{
    finder *f = (finder *)h;
    if (h == -1)
        return -1;
    closedir(f->dir);
    free(f);
    return 0;
}

/* --- _beginthread ------------------------------------------------------ */

typedef struct {
    void (*fn)(void *);
    void *arg;
} start;

static void *thread_start(void *p)
{
    start s = *(start *)p;
    free(p);
    s.fn(s.arg);
    return NULL;
}

uintptr_t _beginthread(void (*fn)(void *), unsigned stack, void *arg)
{
    pthread_t t;
    pthread_attr_t attr;
    start *s = (start *)malloc(sizeof(*s));
    if (!s)
        return (uintptr_t)-1;
    s->fn = fn;
    s->arg = arg;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (stack)
        pthread_attr_setstacksize(&attr, stack < 65536 ? 65536 : stack);
    if (pthread_create(&t, &attr, thread_start, s) != 0) {
        free(s);
        pthread_attr_destroy(&attr);
        return (uintptr_t)-1;
    }
    pthread_attr_destroy(&attr);
    return (uintptr_t)t;
}

void _endthread(void)
{
    pthread_exit(NULL);
}
