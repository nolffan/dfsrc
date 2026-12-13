/* xnmem.c -- NovaLogic's xn library: memory pools.
 *
 * Each block has a header (XNMEMBLOCK) before its data, and its
 * description after it. A pool with XNMEM_TRACK keeps its blocks in a
 * list; with XNMEM_LOG it writes each allocation and each free to
 * _XNMEM.TXT. A block without a pool is a plain malloc. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xn.h"

static const char *s_szUnnamed = "UNNAMED";

/* 0x1000d360 */
XNMEMPOOL *xnmem_Create(const char *name, int flags)
{
    void *mutex;
    char time[128];
    char line[512];
    XNMEMPOOL *pool;

    if (name == NULL)
        return NULL;
    mutex = xnmutex_Create();
    if (mutex == NULL)
        return NULL;
    pool = (XNMEMPOOL *)malloc(strlen(name) + 1 + sizeof(XNMEMPOOL));
    if (pool == NULL) {
        xnmutex_Destroy(mutex);
        return NULL;
    }
    pool->name = (char *)(pool + 1);
    strcpy(pool->name, name);
    pool->flags = flags;
    pool->self = pool;
    pool->mutex = mutex;
    pool->allocs = 0;
    pool->unused14 = 0;
    pool->first = NULL;
    pool->last = NULL;
    pool->count = 0;
    pool->bytes = 0;
    pool->maxbytes = 0;
    if (flags & XNMEM_LOG) {
        xndate_Now(time);
        sprintf(line, "%s : \"%s\" : Log Started.", time, pool->name);
        xnmutex_Lock(pool->mutex);
        xnfile_AppendLine("_XNMEM.TXT", g_xnEmpty);
        xnfile_AppendLine("_XNMEM.TXT", line);
        xnmutex_Unlock(pool->mutex);
    }
    return pool;
}

/* 0x1000d490 */
void xnmem_Destroy(XNMEMPOOL *pool)
{
    char time[128];
    char line[512];

    if (pool == NULL)
        return;
    xnmem_FreeAll(pool);
    if (pool->flags & XNMEM_LOG) {
        xndate_Now(time);
        sprintf(line, "%s : \"%s\" : Log Stopped.", time, pool->name);
        xnmutex_Lock(pool->mutex);
        xnfile_AppendLine("_XNMEM.TXT", line);
        xnmutex_Unlock(pool->mutex);
    }
    xnmutex_Destroy(pool->mutex);
    if (pool->self == pool)
        free(pool);
}

/* 0x1000d530 */
void xnmem_FreeAll(XNMEMPOOL *pool)
{
    XNMEMBLOCK *b, *prev;

    if (pool == NULL)
        return;
    b = pool->last;
    while (b != NULL) {
        prev = b->prev;
        xnmem_Free(b + 1);
        b = prev;
    }
}

/* 0x1000d560 */
void *xnmem_Allocate(XNMEMPOOL *pool, int size, int flags, const char *desc)
{
    char time[128];
    char line[512];
    XNMEMBLOCK *b;
    char *p;
    int total;

    if (size <= 0)
        return NULL;
    total = size + sizeof(XNMEMBLOCK);
    if (desc != NULL)
        total += strlen(desc) + 1;
    b = (XNMEMBLOCK *)malloc(total);
    if (b == NULL)
        return NULL;
    b->self = b;
    if (desc != NULL) {
        b->desc = (char *)(b + 1) + size;
        strcpy(b->desc, desc);
    } else
        b->desc = (char *)s_szUnnamed;
    b->size = size;
    b->pool = pool;
    if (pool != NULL && (pool->flags & XNMEM_TRACK)) {
        if (pool->flags & XNMEM_LOCK)
            xnmutex_Lock(pool->mutex);
        b->number = ++pool->allocs;
        b->id = 0;
        b->next = NULL;
        b->prev = pool->last;
        if (b->prev != NULL)
            b->prev->next = b;
        else
            pool->first = b;
        if (b->next != NULL)
            b->next->prev = b;
        else
            pool->last = b;
        pool->count++;
        pool->bytes += size;
        if (pool->bytes > pool->maxbytes)
            pool->maxbytes = pool->bytes;
        if (pool->flags & XNMEM_LOCK)
            xnmutex_Unlock(pool->mutex);
    } else {
        b->number = 0;
        b->id = 0;
        b->prev = NULL;
        b->next = NULL;
    }
    p = (char *)(b + 1);
    if (flags & XNMEM_ZERO)
        memset(p, 0, size);
    if (pool != NULL && (pool->flags & XNMEM_LOG)) {
        xndate_Now(time);
        sprintf(line, "%s : \"%s\" : $%8.8lx : xnmem_Allocate : %ld bytes, \"%s\", a#=%ld, id=%ld",
                time, pool->name, p, b->size, b->desc, b->number, b->id);
        xnmutex_Lock(pool->mutex);
        xnfile_AppendLine("_XNMEM.TXT", line);
        xnmutex_Unlock(pool->mutex);
    }
    return p;
}

/* 0x1000d730 */
void xnmem_Free(void *p)
{
    char time[128];
    char line[512];
    XNMEMBLOCK *b;
    XNMEMPOOL *pool;
    XNMEMBLOCK *self;

    if (p == NULL)
        return;
    b = (XNMEMBLOCK *)p - 1;
    pool = b->pool;
    self = b->self;
    if (pool != NULL) {
        if (pool->flags & XNMEM_LOG) {
            xndate_Now(time);
            sprintf(line, "%s : \"%s\" : $%8.8lx : xnmem_Free : %ld bytes, \"%s\", a#=%ld, id=%ld",
                    time, pool->name, p, b->size, b->desc, b->number, b->id);
            xnmutex_Lock(pool->mutex);
            xnfile_AppendLine("_XNMEM.TXT", line);
            xnmutex_Unlock(pool->mutex);
        }
        if (pool->flags & XNMEM_TRACK) {
            if (pool->flags & XNMEM_LOCK)
                xnmutex_Lock(pool->mutex);
            if (b->prev != NULL)
                b->prev->next = b->next;
            else
                pool->first = b->next;
            if (b->next != NULL)
                b->next->prev = b->prev;
            else
                pool->last = b->prev;
            pool->count--;
            pool->bytes -= b->size;
            if (pool->flags & XNMEM_LOCK)
                xnmutex_Unlock(pool->mutex);
        }
    }
    if (self == b)
        free(b);
}

/* 0x1000d840: *pstr becomes a copy of s (or NULL), in the pool */
int xnmem_SetString(XNMEMPOOL *pool, char **pstr, const char *desc, const char *s)
{
    char *p;

    if (pstr == NULL)
        return -1;
    if (*pstr != NULL && s != NULL && strlen(*pstr) == strlen(s)) {
        strcpy(*pstr, s);
        return 0;
    }
    if (s != NULL) {
        int n = strlen(s) + 1;

        p = (char *)xnmem_Allocate(pool, n, 0, desc);
        if (p == NULL)
            return -1;
        strcpy(p, s);
    } else
        p = NULL;
    if (*pstr != NULL)
        xnmem_Free(*pstr);
    *pstr = p;
    return 0;
}

/* 0x1000d920 */
void xnmem_Copy(void *dst, const void *src, int n)
{
    char *d = (char *)dst;
    const char *s = (const char *)src;

    for (; n > 0; n--)
        *d++ = *s++;
}

/* 0x1000d940 */
void xnmem_Reverse(char *s, int n)
{
    char *e, c;
    int i;

    if (s == NULL || n < 1)
        return;
    i = n >> 1;
    e = s + n - 1;
    for (; i > 0; i--) {
        c = *s;
        *s = *e;
        *e = c;
        s++;
        e--;
    }
}
