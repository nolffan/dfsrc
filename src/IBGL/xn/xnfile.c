/* xnfile.c -- NovaLogic's xn library: files, on the disk or in memory */
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#include <string.h>
#include "xn.h"

const char *xnfile_szNewLine = "\r\n";
const char *xnfile_szEOL = "\r\n";

/* 0x1000daf0: makes the file empty (when it is there) */
int xnfile_Delete(const char *name)
{
    int fd;

    if (name == NULL)
        return -1;
    if (!xnfile_Exists(name))
        return -1;
    fd = _open(name, _O_WRONLY | _O_TRUNC);
    if (fd == -1)
        return -1;
    _close(fd);
    return 0;
}

/* 0x1000db40: 1 if name is one file (not a directory) */
int xnfile_Exists(const char *name)
{
    WIN32_FIND_DATA fd, fd2;
    HANDLE h;

    h = FindFirstFile(name, &fd);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    if (FindNextFile(h, &fd2)) {
        FindClose(h);
        return 0;
    }
    if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
        FindClose(h);
        return 0;
    }
    FindClose(h);
    return 1;
}

/* 0x1000dbc0: adds a line to the end of a text file */
int xnfile_AppendLine(const char *name, const char *text)
{
    HFILE h;
    int n;

    if (name == NULL)
        return -1;
    if (text == NULL)
        return -1;
    h = _lopen(name, OF_WRITE | OF_SHARE_EXCLUSIVE);
    if (h == HFILE_ERROR) {
        h = _lcreat(name, 0);
        if (h == HFILE_ERROR)
            return -1;
    }
    if (_llseek(h, 0, FILE_END) == HFILE_ERROR) {
        _lclose(h);
        return -1;
    }
    n = strlen(text);
    if (_hwrite(h, text, n) != n) {
        _lclose(h);
        return -1;
    }
    n = strlen(xnfile_szNewLine);
    if (_hwrite(h, xnfile_szNewLine, n) != n) {
        _lclose(h);
        return -1;
    }
    _lclose(h);
    return 0;
}

/* 0x1000dc90 */
XNFILE *xnfile_Open(XNMEMPOOL *pool, const char *name, int flags, int grow)
{
    int mode = 0;
    HFILE h;
    int size;
    int access;
    XNFILE *f;

    if (flags & XNFILE_MEMORY) {
        h = flags;
        size = flags;
        mode = XNF_MEMORY;
    } else {
        if (name == NULL)
            return NULL;
        if ((flags & XNFILE_READ) && (flags & XNFILE_WRITE))
            access = OF_READWRITE;
        else if (flags & XNFILE_WRITE)
            access = OF_WRITE;
        else if (flags & XNFILE_READ)
            access = OF_READ;
        else
            return NULL;
        if (flags & XNFILE_SHARE)
            access |= OF_SHARE_DENY_NONE;
        else
            access |= OF_SHARE_EXCLUSIVE;
        if (flags & XNFILE_DELETE)
            xnfile_Delete(name);
        h = _lopen(name, access);
        if (h == HFILE_ERROR) {
            if (!(flags & XNFILE_CREATE))
                return NULL;
            h = _lcreat(name, 0);
            if (h == HFILE_ERROR)
                return NULL;
        }
        size = _llseek(h, 0, FILE_END);
        if (size == HFILE_ERROR)
            goto fail;
        if (_llseek(h, 0, FILE_BEGIN) < 0)
            goto fail;
    }
    f = (XNFILE *)xnmem_Allocate(pool, sizeof(XNFILE), XNMEM_ZERO, "_XNFILE");
    if (f == NULL)
        goto fail;
    f->pool = pool;
    f->handle = h;
    f->flags = mode;
    f->size = size;
    f->pos = 0;
    f->buf = NULL;
    f->alloc = 0;
    if (grow == 0)
        grow = 0x200;
    else if (grow < 1)
        grow = 1;
    f->grow = grow;
    if (size > 0)
        f->flags = mode &= ~XNF_EOF;
    else
        f->flags = mode |= XNF_EOF;
    f->flags = mode | XNF_OPEN;
    return f;
fail:
    _lclose(h);
    return NULL;
}

/* 0x1000dde0 */
int xnfile_Close(XNFILE *f)
{
    if (f == NULL)
        return -1;
    if (f->flags & XNF_MEMORY)
        xnfile_SetBufferSize(f, 0);
    else if (_lclose(f->handle) == HFILE_ERROR)
        return -1;
    xnmem_Free(f);
    return 0;
}

/* 0x1000de20 */
int xnfile_Read(XNFILE *f, void *buf, int n)
{
    if (f == NULL)
        return -1;
    if (buf == NULL)
        return -1;
    if (!(f->flags & XNF_OPEN))
        return -1;
    if (f->flags & XNF_MEMORY) {
        if (f->buf == NULL)
            n = 0;
        else {
            if (f->pos + n > f->alloc)
                n = f->alloc - f->pos;
            if (n > 0)
                memcpy(buf, f->buf + f->pos, n);
            else
                n = 0;
        }
    } else {
        n = _hread(f->handle, buf, n);
        if (n == HFILE_ERROR)
            return -1;
    }
    f->pos += n;
    if (f->pos >= f->size)
        f->flags |= XNF_EOF;
    else
        f->flags &= ~XNF_EOF;
    return n;
}

/* 0x1000dee0 */
int xnfile_Write(XNFILE *f, const void *buf, int n)
{
    int size, r;

    if (f == NULL)
        return -1;
    if (buf == NULL)
        return -1;
    if (!(f->flags & XNF_OPEN))
        return -1;
    if (n < 0)
        n = 0;
    if (f->flags & XNF_MEMORY) {
        if (f->pos + n > f->alloc) {
            size = f->alloc + f->grow;
            while (size < f->pos + n)
                size += f->grow;
            r = xnfile_SetBufferSize(f, size);
            if (r < 0)
                return r;
        }
        if (n != 0)
            memcpy(f->buf + f->pos, buf, n);
    } else {
        n = _hwrite(f->handle, buf, n);
        if (n == HFILE_ERROR)
            return -1;
    }
    f->pos += n;
    if (f->pos > f->size)
        f->size = f->pos;
    if (f->pos >= f->size)
        f->flags |= XNF_EOF;
    else
        f->flags &= ~XNF_EOF;
    return n;
}

/* 0x1000dfb0 */
int xnfile_WriteLine(XNFILE *f, const char *s)
{
    int n, m;

    if (s == NULL)
        return -1;
    n = xnfile_Write(f, s, strlen(s));
    if (n < 0)
        return n;
    m = xnfile_Write(f, xnfile_szEOL, strlen(xnfile_szEOL));
    if (m >= 0)
        m += n;
    return m;
}

/* 0x1000e010: the whole file, with a NUL after it */
char *xnfile_Load(XNMEMPOOL *pool, const char *name, int *size)
{
    XNFILE *f;
    char *buf;
    int n;

    if (name == NULL)
        return NULL;
    f = xnfile_Open(pool, name, XNFILE_READ | XNFILE_SHARE, 0);
    if (f == NULL)
        return NULL;
    n = f->size + 1;
    buf = (char *)xnmem_Allocate(pool, n, XNMEM_ZERO, "XNFILE buffer");
    if (buf == NULL) {
        xnfile_Close(f);
        return NULL;
    }
    if (xnfile_Read(f, buf, n - 1) != n - 1) {
        xnmem_Free(buf);
        xnfile_Close(f);
        return NULL;
    }
    xnfile_Close(f);
    buf[n - 1] = 0;
    if (size != NULL)
        *size = n;
    return buf;
}

/* 0x1000e0b0 */
int xnfile_Save(const char *name, const void *buf, int n)
{
    XNFILE *f;

    if (name == NULL)
        return -1;
    if (buf == NULL)
        return -1;
    if (n <= 0)
        return -1;
    f = xnfile_Open(NULL, name, XNFILE_CREATE | XNFILE_WRITE | XNFILE_DELETE, 0);
    if (f == NULL)
        return -1;
    if (xnfile_Write(f, buf, n) != n) {
        xnfile_Close(f);
        return -1;
    }
    xnfile_Close(f);
    return 0;
}

/* 0x1000e130: the size of a memory file's buffer (0 frees it) */
int xnfile_SetBufferSize(XNFILE *f, int size)
{
    char *buf;

    if (f == NULL)
        return -1;
    if (size < 0)
        return -1;
    if (f->alloc == size)
        return 0;
    if (size == 0) {
        if (f->buf != NULL)
            xnmem_Free(f->buf);
        f->buf = NULL;
        f->alloc = 0;
        return 0;
    }
    buf = (char *)xnmem_Allocate(f->pool, size, XNMEM_ZERO, "XNFILE memory buffer");
    if (buf == NULL)
        return -1;
    if (f->buf == NULL) {
        memset(buf, 0, size);
        f->buf = buf;
        f->alloc = size;
        return 0;
    }
    if (size <= f->alloc)
        memcpy(buf, f->buf, size);
    else {
        memcpy(buf, f->buf, f->alloc);
        memset(buf + f->alloc, 0, size - f->alloc);
    }
    xnmem_Free(f->buf);
    f->alloc = size;
    f->buf = buf;
    return 0;
}
