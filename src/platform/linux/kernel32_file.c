/* kernel32_file.c -- Linux: the files of kernel32 that the game uses:
 * CreateFile and its friends, the 16-bit _lopen family, OpenFile,
 * FindFirstFile, the file mappings, DeleteFile. A file HANDLE holds a file
 * descriptor; the paths go through w32_path (path.c). */
#include "win32_internal.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    w32_object o;
    int fd;
} w32_file;

typedef struct {
    w32_object o;
    DIR *dir;
    char dirpath[4096];
    char pattern[NAME_MAX + 1];
} w32_find;

typedef struct {
    w32_object o;
    int fd;             /* a dup of the file's */
    DWORD protect;
    size_t size;
} w32_mapping;

/* the views of MapViewOfFile: their address and size, for UnmapViewOfFile */
#define MAX_VIEWS 64
static struct { void *addr; size_t size; } s_Views[MAX_VIEWS];
static pthread_mutex_t s_ViewLock = PTHREAD_MUTEX_INITIALIZER;

static HANDLE new_file(int fd)
{
    w32_file *f = (w32_file *)w32_new(W32_FILE, sizeof(*f));
    if (!f) {
        close(fd);
        return INVALID_HANDLE_VALUE;
    }
    f->fd = fd;
    return (HANDLE)f;
}

int w32_file_fd(HANDLE h)
{
    w32_file *f = (w32_file *)w32_get(h, W32_FILE);
    return f ? f->fd : -1;
}

HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa,
                   DWORD disposition, DWORD flags, HANDLE templ)
{
    char path[4096];
    int oflags, fd;
    struct stat st;
    (void)share; (void)sa; (void)flags; (void)templ;

    if (!name) {
        w32_set_error(ERROR_INVALID_PARAMETER);
        return INVALID_HANDLE_VALUE;
    }
    w32_path(name, path, sizeof(path));
    if ((access & GENERIC_READ) && (access & GENERIC_WRITE))
        oflags = O_RDWR;
    else if (access & GENERIC_WRITE)
        oflags = O_WRONLY;
    else
        oflags = O_RDONLY;
    switch (disposition) {
    case CREATE_NEW: oflags |= O_CREAT | O_EXCL; break;
    case CREATE_ALWAYS: oflags |= O_CREAT | O_TRUNC; break;
    case OPEN_ALWAYS: oflags |= O_CREAT; break;
    case TRUNCATE_EXISTING: oflags |= O_TRUNC; break;
    case OPEN_EXISTING: default: break;
    }
    fd = open(path, oflags | O_CLOEXEC, 0644);
    if (fd < 0) {
        w32_set_error(w32_errno_error(errno));
        return INVALID_HANDLE_VALUE;
    }
    if (fstat(fd, &st) == 0 && S_ISDIR(st.st_mode)) {
        close(fd);
        w32_set_error(ERROR_ACCESS_DENIED);
        return INVALID_HANDLE_VALUE;
    }
    w32_set_error(ERROR_SUCCESS);
    return new_file(fd);
}

BOOL ReadFile(HANDLE h, void *buf, DWORD n, LPDWORD read_, void *overlapped)
{
    int fd = w32_file_fd(h);
    ssize_t r;
    (void)overlapped;
    if (read_)
        *read_ = 0;
    if (fd < 0) {
        w32_set_error(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    do
        r = read(fd, buf, n);
    while (r < 0 && errno == EINTR);
    if (r < 0) {
        w32_set_error(w32_errno_error(errno));
        return FALSE;
    }
    if (read_)
        *read_ = (DWORD)r;
    return TRUE;
}

BOOL WriteFile(HANDLE h, const void *buf, DWORD n, LPDWORD written, void *overlapped)
{
    int fd = w32_file_fd(h);
    ssize_t r;
    (void)overlapped;
    if (written)
        *written = 0;
    if (fd < 0) {
        w32_set_error(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    do
        r = write(fd, buf, n);
    while (r < 0 && errno == EINTR);
    if (r < 0) {
        w32_set_error(w32_errno_error(errno));
        return FALSE;
    }
    if (written)
        *written = (DWORD)r;
    return TRUE;
}

DWORD SetFilePointer(HANDLE h, LONG dist, LONG *high, DWORD method)
{
    int fd = w32_file_fd(h);
    off_t off = dist, r;
    int whence = method == FILE_CURRENT ? SEEK_CUR : method == FILE_END ? SEEK_END : SEEK_SET;
    if (fd < 0) {
        w32_set_error(ERROR_INVALID_HANDLE);
        return INVALID_SET_FILE_POINTER;
    }
    if (high) {
        off = (off_t)(((uint64_t)(uint32_t)*high << 32) | (uint32_t)dist);
        if (sizeof(off_t) < 8 && *high != 0 && *high != -1) {
            w32_set_error(ERROR_INVALID_PARAMETER);
            return INVALID_SET_FILE_POINTER;
        }
    }
    r = lseek(fd, off, whence);
    if (r < 0) {
        w32_set_error(w32_errno_error(errno));
        return INVALID_SET_FILE_POINTER;
    }
    if (high)
        *high = (LONG)((uint64_t)r >> 32);
    w32_set_error(ERROR_SUCCESS);
    return (DWORD)r;
}

DWORD GetFileSize(HANDLE h, LPDWORD high)
{
    int fd = w32_file_fd(h);
    struct stat st;
    if (fd < 0 || fstat(fd, &st) != 0) {
        w32_set_error(ERROR_INVALID_HANDLE);
        return INVALID_FILE_SIZE;
    }
    if (high)
        *high = (DWORD)((uint64_t)st.st_size >> 32);
    return (DWORD)st.st_size;
}

BOOL SetEndOfFile(HANDLE h)
{
    int fd = w32_file_fd(h);
    off_t pos;
    if (fd < 0)
        return FALSE;
    pos = lseek(fd, 0, SEEK_CUR);
    return pos >= 0 && ftruncate(fd, pos) == 0;
}

BOOL FlushFileBuffers(HANDLE h)
{
    int fd = w32_file_fd(h);
    return fd >= 0 && fsync(fd) == 0;
}

BOOL DeleteFileA(LPCSTR name)
{
    char path[4096];
    if (unlink(w32_path(name, path, sizeof(path))) != 0) {
        w32_set_error(w32_errno_error(errno));
        return FALSE;
    }
    return TRUE;
}

/* --- FindFirstFile ----------------------------------------------------- */

static void unix_to_filetime(time_t t, FILETIME *ft)
{
    /* 100 ns since 1601-01-01 */
    uint64_t v = ((uint64_t)t + 11644473600ULL) * 10000000ULL;
    ft->dwLowDateTime = (DWORD)v;
    ft->dwHighDateTime = (DWORD)(v >> 32);
}

/* the next entry of the search that matches its pattern, into fd */
static BOOL find_next(w32_find *f, WIN32_FIND_DATA *fd)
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
            fd->dwFileAttributes = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
            if (!(st.st_mode & S_IWUSR))
                fd->dwFileAttributes |= FILE_ATTRIBUTE_READONLY;
            fd->nFileSizeLow = (DWORD)st.st_size;
            fd->nFileSizeHigh = (DWORD)((uint64_t)st.st_size >> 32);
            unix_to_filetime(st.st_mtime, &fd->ftLastWriteTime);
            unix_to_filetime(st.st_atime, &fd->ftLastAccessTime);
            unix_to_filetime(st.st_ctime, &fd->ftCreationTime);
        } else {
            fd->dwFileAttributes = FILE_ATTRIBUTE_NORMAL;
        }
        if (e->d_name[0] == '.' && strcmp(e->d_name, ".") && strcmp(e->d_name, ".."))
            fd->dwFileAttributes |= FILE_ATTRIBUTE_HIDDEN;
        snprintf(fd->cFileName, sizeof(fd->cFileName), "%s", e->d_name);
        return TRUE;
    }
    w32_set_error(ERROR_NO_MORE_FILES);
    return FALSE;
}

HANDLE FindFirstFileA(LPCSTR pattern, WIN32_FIND_DATA *fd)
{
    char win[4096], *slash;
    w32_find *f;
    const char *pat;

    snprintf(win, sizeof(win), "%s", pattern ? pattern : "");
    for (slash = win; *slash; slash++)
        if (*slash == '\\')
            *slash = '/';
    slash = strrchr(win, '/');
    f = (w32_find *)w32_new(W32_FIND, sizeof(*f));
    if (!f)
        return INVALID_HANDLE_VALUE;
    if (slash) {
        *slash = 0;
        w32_path(win[0] ? win : "/", f->dirpath, sizeof(f->dirpath));
        pat = slash + 1;
    } else {
        snprintf(f->dirpath, sizeof(f->dirpath), ".");
        pat = win;
    }
    snprintf(f->pattern, sizeof(f->pattern), "%s", pat);
    f->dir = opendir(f->dirpath);
    if (!f->dir || !find_next(f, fd)) {
        if (f->dir)
            closedir(f->dir);
        f->o.kind = 0;
        w32_free(f);
        w32_set_error(ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    return (HANDLE)f;
}

BOOL FindNextFileA(HANDLE h, WIN32_FIND_DATA *fd)
{
    w32_find *f = (w32_find *)w32_get(h, W32_FIND);
    return f ? find_next(f, fd) : FALSE;
}

BOOL FindClose(HANDLE h)
{
    w32_find *f = (w32_find *)w32_get(h, W32_FIND);
    if (!f)
        return FALSE;
    closedir(f->dir);
    f->o.kind = 0;
    w32_free(f);
    return TRUE;
}

/* --- the 16-bit file functions: an HFILE is the file descriptor -------- */

HFILE _lopen(LPCSTR name, int mode)
{
    char path[4096];
    int oflags = (mode & 3) == OF_WRITE ? O_WRONLY : (mode & 3) == OF_READWRITE ? O_RDWR : O_RDONLY;
    int fd = open(w32_path(name, path, sizeof(path)), oflags | O_CLOEXEC);
    return fd < 0 ? HFILE_ERROR : fd;
}

HFILE _lcreat(LPCSTR name, int attr)
{
    char path[4096];
    int fd;
    (void)attr;
    fd = open(w32_path(name, path, sizeof(path)), O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    return fd < 0 ? HFILE_ERROR : fd;
}

HFILE _lclose(HFILE f)
{
    return close(f) == 0 ? 0 : HFILE_ERROR;
}

LONG _llseek(HFILE f, LONG off, int origin)
{
    off_t r = lseek(f, off, origin == 1 ? SEEK_CUR : origin == 2 ? SEEK_END : SEEK_SET);
    return r < 0 ? HFILE_ERROR : (LONG)r;
}

UINT _lread(HFILE f, void *buf, UINT n)
{
    ssize_t r = read(f, buf, n);
    return r < 0 ? (UINT)HFILE_ERROR : (UINT)r;
}

UINT _lwrite(HFILE f, const char *buf, UINT n)
{
    ssize_t r;
    if (n == 0)     /* Windows: truncates at the file pointer */
        return ftruncate(f, lseek(f, 0, SEEK_CUR)) == 0 ? 0 : (UINT)HFILE_ERROR;
    r = write(f, buf, n);
    return r < 0 ? (UINT)HFILE_ERROR : (UINT)r;
}

long _hread(HFILE f, void *buf, long n)
{
    return (long)_lread(f, buf, (UINT)n);
}

long _hwrite(HFILE f, const char *buf, long n)
{
    return (long)_lwrite(f, buf, (UINT)n);
}

HFILE OpenFile(LPCSTR name, OFSTRUCT *of, UINT style)
{
    char path[4096];
    int fd, oflags;
    w32_path(name, path, sizeof(path));
    if (of) {
        memset(of, 0, sizeof(*of));
        of->cBytes = sizeof(*of);
        snprintf(of->szPathName, sizeof(of->szPathName), "%s", name);
    }
    if (style & OF_EXIST)
        return access(path, F_OK) == 0 ? 1 : HFILE_ERROR;
    if (style & OF_CREATE)
        oflags = O_RDWR | O_CREAT | O_TRUNC;
    else
        oflags = (style & 3) == OF_WRITE ? O_WRONLY : (style & 3) == OF_READWRITE ? O_RDWR : O_RDONLY;
    fd = open(path, oflags | O_CLOEXEC, 0644);
    if (fd < 0 && of)
        of->nErrCode = (WORD)w32_errno_error(errno);
    return fd < 0 ? HFILE_ERROR : fd;
}

/* --- file mappings ----------------------------------------------------- */

HANDLE CreateFileMappingA(HANDLE h, LPSECURITY_ATTRIBUTES sa, DWORD protect, DWORD high, DWORD low,
                          LPCSTR name)
{
    w32_mapping *m;
    int fd;
    (void)sa; (void)name;
    /* (the game writes the page file as (HANDLE)0xffffffff: on 64 bits that
     * is not INVALID_HANDLE_VALUE, -1) */
    if ((uintptr_t)h == 0xffffffffu)
        h = INVALID_HANDLE_VALUE;
    fd = w32_file_fd(h);
    size_t size = (size_t)(((uint64_t)high << 32) | low);
    if (fd < 0 && h != INVALID_HANDLE_VALUE) {
        w32_set_error(ERROR_INVALID_HANDLE);
        return NULL;
    }
    m = (w32_mapping *)w32_new(W32_MAPPING, sizeof(*m));
    if (!m)
        return NULL;
    if (fd < 0) {
        /* memory of the page file (farp.cpp's shared state): memory of
         * this process, of the size asked, zeroed. (A name would share it
         * with other programs on Windows; none of them is on Linux.) */
        m->fd = memfd_create("dfsrc-mapping", MFD_CLOEXEC);
        if (m->fd < 0 || size == 0 || ftruncate(m->fd, (off_t)size) != 0) {
            if (m->fd >= 0)
                close(m->fd);
            w32_free(m);
            w32_set_error(ERROR_NOT_ENOUGH_MEMORY);
            return NULL;
        }
        m->protect = protect;
        m->size = size;
        return (HANDLE)m;
    }
    m->fd = dup(fd);
    m->protect = protect;
    m->size = size;
    return (HANDLE)m;
}

void *MapViewOfFile(HANDLE h, DWORD access, DWORD high, DWORD low, SIZE_T n)
{
    w32_mapping *m = (w32_mapping *)w32_get(h, W32_MAPPING);
    struct stat st;
    int prot, i;
    void *p;
    off_t off = (off_t)(((uint64_t)high << 32) | low);
    if (!m)
        return NULL;
    if (n == 0) {
        if (fstat(m->fd, &st) != 0)
            return NULL;
        n = (m->size ? m->size : (size_t)st.st_size) - (size_t)off;
    }
    prot = (access & FILE_MAP_WRITE) ? PROT_READ | PROT_WRITE : PROT_READ;
    p = mmap(NULL, n, prot, (access & FILE_MAP_WRITE) ? MAP_SHARED : MAP_PRIVATE, m->fd, off);
    if (p == MAP_FAILED) {
        w32_set_error(w32_errno_error(errno));
        return NULL;
    }
    pthread_mutex_lock(&s_ViewLock);
    for (i = 0; i < MAX_VIEWS; i++)
        if (!s_Views[i].addr) {
            s_Views[i].addr = p;
            s_Views[i].size = n;
            break;
        }
    pthread_mutex_unlock(&s_ViewLock);
    return p;
}

BOOL UnmapViewOfFile(const void *p)
{
    int i;
    BOOL ok = FALSE;
    pthread_mutex_lock(&s_ViewLock);
    for (i = 0; i < MAX_VIEWS; i++)
        if (s_Views[i].addr == p) {
            ok = munmap(s_Views[i].addr, s_Views[i].size) == 0;
            s_Views[i].addr = NULL;
            break;
        }
    pthread_mutex_unlock(&s_ViewLock);
    return ok;
}

/* the part of CloseHandle for the objects of this file */
BOOL w32_close_file_object(HANDLE h)
{
    w32_object *o = (w32_object *)h;
    if (o->kind == W32_FILE) {
        close(((w32_file *)o)->fd);
    } else if (o->kind == W32_MAPPING) {
        close(((w32_mapping *)o)->fd);
    } else if (o->kind == W32_FIND) {
        return FindClose(h);
    } else {
        return FALSE;
    }
    o->kind = 0;
    w32_free(o);
    return TRUE;
}
