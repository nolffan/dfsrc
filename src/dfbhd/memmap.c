/* memmap.c -- the heaps of the memory manager: one block of virtual memory
 * for each heap, cut into blocks with a header of 32 bytes. Each block is
 * in the list of the heap by address and in the list of the used or of
 * the free blocks; a free block joins the free blocks next to it. The
 * dump writes the blocks to a text file ("_fastmem.txt").
 * Reconstructed for dfsrc from dfbhd.exe (0x56e4b0..0x56f190); a C object
 * of NovaLogic's C library.
 */

#include <stdio.h>
#include <string.h>
#include "nlib.h"

char *g_mmName = g_NoText;
int g_mmFirst = 1;
char *g_mmPrefix = g_NoText;

/* Removes b from a list of the heap h. */
#define UNLINK(h, first, last, prev, next, b) \
    if ((b)->prev) (b)->prev->next = (b)->next; else (h)->first = (b)->next; \
    if ((b)->next) (b)->next->prev = (b)->prev; else (h)->last = (b)->prev

/* Puts b into a list of the heap h between b->prev and b->next. */
#define LINK(h, first, last, prev, next, b) \
    if ((b)->prev) (b)->prev->next = (b); else (h)->first = (b); \
    if ((b)->next) (b)->next->prev = (b); else (h)->last = (b)

#define CLEAR_HEAP(h) \
    (h)->base = 0; (h)->size = 0; (h)->id = 0; (h)->first = 0; \
    (h)->last = 0; (h)->count = 0; (h)->usedFirst = 0; (h)->usedLast = 0; \
    (h)->usedCount = 0; (h)->usedBytes = 0; (h)->freeFirst = 0; \
    (h)->freeLast = 0; (h)->freeCount = 0; (h)->freeBytes = 0

/* Copies at most n - 1 characters. */
static char *mm_StrCopy(char *dst, char *src, int n)
{
    char *d = dst;

    if (!dst)
        return dst;
    if (src)
        while (n > 1) {
            if (!*src)
                break;
            *d++ = *src++;
            n--;
        }
    *d = 0;
    return dst;
}

/* 0x56e4b0: makes a heap of size bytes: one free block. */
int mm_Init(HEAP *heap, int size, int id, char *name)
{
    MEMBLOCK *b;

    __asm nop;
    if (g_mmFirst) {
        g_mmFirst = 0;
        DeleteFile("_fastmem.txt");
    }
    if (!heap)
        return -1;
    if (size < 0)
        size = 0;
    if (!id)
        id = 1;
    memset(heap, 0, sizeof(HEAP));
    heap->base = 0;
    heap->size = 0;
    heap->id = id;
    heap->first = 0;
    heap->last = 0;
    heap->count = 0;
    heap->usedFirst = 0;
    heap->usedLast = 0;
    heap->usedCount = 0;
    heap->usedBytes = 0;
    heap->freeFirst = 0;
    heap->freeLast = 0;
    heap->freeCount = 0;
    heap->freeBytes = 0;
    if (name)
        mm_StrCopy(heap->name, name, 32);
    else
        mm_StrCopy(heap->name, heap->name, 32);
    heap->allocs = 0;
    if (size) {
        b = VirtualAlloc(0, size, MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (!b)
            return -1;
        VirtualAlloc(b, size, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        heap->size = size;
        heap->base = (char *)b;
        if (heap->size >= 32) {
            memset(b, 0, sizeof(MEMBLOCK));
            b->aprev = 0;
            b->anext = 0;
            b->prev = 0;
            b->next = 0;
            b->heap = heap;
            b->size = heap->size - 32;
            b->name = 0;
            b->id = 0;
            heap->allocs++;
            heap->first = b;
            heap->last = b;
            heap->count = 1;
            heap->freeFirst = b;
            heap->freeLast = b;
            heap->freeCount = 1;
            heap->freeBytes = b->size;
        }
    }
    return 0;
}

/* 0x56e610 */
void mm_FreeHeap(HEAP *heap)
{
    if (!heap)
        return;
    if (heap->base) {
        VirtualFree(heap->base, heap->size, MEM_DECOMMIT);
        VirtualFree(heap->base, 0, MEM_RELEASE);
    }
    memset(heap, 0, sizeof(HEAP));
    CLEAR_HEAP(heap);
    heap->allocs = 0;
}

/* The three loops test b twice (at the top and after b->next): retail
 * ends them with "je; jmp", which a plain for loop does not give. */
/* 0x56e680: writes the heap, its free and used blocks and all blocks to
 * the file (appended to it if append). */
int mm_Dump(HEAP *heap, char *file, int append, char *prefix)
{
    FILE *f;
    MEMBLOCK *b;
    char buf[1024];

    if (!heap)
        return -1;
    if (!file)
        return -1;
    if (!prefix)
        prefix = g_mmPrefix;
    if (append)
        f = fopen(file, "a+");
    else
        f = fopen(file, "w+");
    if (!f)
        return -1;
    sprintf(buf, "\n");
    fprintf(f, buf);
    sprintf(buf, "%s####################################################################\n", prefix);
    fprintf(f, buf);
    sprintf(buf, "%s# \n", prefix);
    fprintf(f, buf);
    sprintf(buf, "%s# fastmemmanager :  $%8.8lx\n", prefix, heap);
    fprintf(f, buf);
    sprintf(buf, "%s# Buffer:        :  $%8.8lx\n", prefix, heap->base);
    fprintf(f, buf);
    sprintf(buf, "%s# Master ID      :  %ld\n", prefix, heap->id);
    fprintf(f, buf);
    sprintf(buf, "%s# chunks (total) :  %ld\n", prefix, heap->count);
    fprintf(f, buf);
    sprintf(buf, "%s# chunks (used)  :  %ld\n", prefix, heap->usedCount);
    fprintf(f, buf);
    sprintf(buf, "%s# chunks (free)  :  %ld\n", prefix, heap->freeCount);
    fprintf(f, buf);
    sprintf(buf, "%s# bytes (total)  :  %ld\n", prefix, heap->size);
    fprintf(f, buf);
    sprintf(buf, "%s# bytes (used)   :  %ld\n", prefix, heap->usedBytes);
    fprintf(f, buf);
    sprintf(buf, "%s# bytes (free)   :  %ld\n", prefix, heap->freeBytes);
    fprintf(f, buf);
    sprintf(buf, "%s#\n", prefix);
    fprintf(f, buf);
    sprintf(buf, "%s#\n", prefix);
    fprintf(f, buf);
    sprintf(buf, "%s# +-----------+\n", prefix);
    fprintf(f, buf);
    sprintf(buf, "%s# | FREE      |\n", prefix);
    fprintf(f, buf);
    sprintf(buf, "%s# +-----------+\n", prefix);
    fprintf(f, buf);
    b = heap->freeFirst;
    while (b) {
        sprintf(buf, "%s# FREE $%8.8lx-$%8.8lx : $%8.8lx : 32+%ld bytes\n", prefix,
                b, (char *)b + b->size + 31, b + 1, b->size);
        fprintf(f, buf);
        if (b->size < 0) {
            sprintf(buf, "%sERROR!\n", prefix);
            fprintf(f, buf);
            break;
        }
        b = b->next;
        if (!b)
            break;
    }
    sprintf(buf, "%s#\n", prefix);
    fprintf(f, buf);
    sprintf(buf, "%s# +-----------+\n", prefix);
    fprintf(f, buf);
    sprintf(buf, "%s# | USED      |\n", prefix);
    fprintf(f, buf);
    sprintf(buf, "%s# +-----------+\n", prefix);
    fprintf(f, buf);
    b = heap->usedFirst;
    while (b) {
        sprintf(buf, "%s# USED $%8.8lx-$%8.8lx : $%8.8lx : 32+%ld bytes : id=$%8.8lx, \"%s\"\n",
                prefix, b, (char *)b + b->size + 31, b + 1, b->size, b->id, b->name);
        fprintf(f, buf);
        if (b->size < 0) {
            sprintf(buf, "%sERROR!\n", prefix);
            fprintf(f, buf);
            break;
        }
        b = b->next;
        if (!b)
            break;
    }
    sprintf(buf, "%s#\n", prefix);
    fprintf(f, buf);
    sprintf(buf, "%s# +-----------+\n", prefix);
    fprintf(f, buf);
    sprintf(buf, "%s# | TOTAL     |\n", prefix);
    fprintf(f, buf);
    sprintf(buf, "%s# +-----------+\n", prefix);
    fprintf(f, buf);
    b = heap->first;
    while (b) {
        if (b->name) {
            sprintf(buf, "%s# USED $%8.8lx-$%8.8lx : $%8.8lx : 32+%ld bytes : id=$%8.8lx, \"%s\"\n",
                    prefix, b, (char *)b + b->size + 31, b + 1, b->size, b->id, b->name);
            fprintf(f, buf);
        } else {
            sprintf(buf, "%s# FREE $%8.8lx-$%8.8lx : $%8.8lx : 32+%ld bytes\n", prefix,
                    b, (char *)b + b->size + 31, b + 1, b->size);
            fprintf(f, buf);
        }
        if (b->size < 0) {
            sprintf(buf, "%sERROR!\n", prefix);
            fprintf(f, buf);
            break;
        }
        b = b->anext;
        if (!b)
            break;
    }
    sprintf(buf, "%s#\n", prefix);
    fprintf(f, buf);
    sprintf(buf, "%s####################################################################\n", prefix);
    fprintf(f, buf);
    sprintf(buf, "\n");
    fprintf(f, buf);
    fclose(f);
    return 0;
}

/* 0x56ebb0: joins the block b to the block a before it. */
MEMBLOCK *mm_Join(MEMBLOCK *a, MEMBLOCK *b)
{
    HEAP *h = a->heap;
    int size = b->size;

    if (!b->name) {
        UNLINK(h, freeFirst, freeLast, prev, next, b);
        h->freeCount--;
    } else {
        UNLINK(h, usedFirst, usedLast, prev, next, b);
        h->usedCount--;
    }
    UNLINK(h, first, last, aprev, anext, b);
    h->count--;
    a->size += size + 32;
    if (!b->name)
        h->freeBytes += 32;
    else
        h->usedBytes += 32;
    return a;
}

/* 0x56ec70: cuts the block b after size bytes; the rest is a new block. */
MEMBLOCK *mm_Split(MEMBLOCK *b, int size)
{
    HEAP *h = b->heap;
    MEMBLOCK *n;
    int rest = b->size - size - 32;

    n = (MEMBLOCK *)((char *)b + size + 32);

    n->heap = h;
    n->size = rest;
    n->name = b->name;
    n->id = b->id;
    n->prev = b;
    n->next = b->next;
    if (!b->name) {
        LINK(h, freeFirst, freeLast, prev, next, n);
        h->freeCount++;
        h->freeBytes -= 32;
    } else {
        LINK(h, usedFirst, usedLast, prev, next, n);
        h->usedCount++;
        h->usedBytes -= 32;
    }
    n->aprev = b;
    n->anext = b->anext;
    LINK(h, first, last, aprev, anext, n);
    h->count++;
    b->size = size;
    return n;
}

/* 0x56ed30: moves the free block b to the end of the used blocks. */
void mm_Use(MEMBLOCK *b, char *name, int id)
{
    HEAP *h = b->heap;

    if (!name)
        name = g_mmName;
    if (!id)
        id = h->id;
    UNLINK(h, freeFirst, freeLast, prev, next, b);
    h->freeCount--;
    h->freeBytes -= b->size;
    b->name = name;
    b->id = id;
    b->prev = h->usedLast;
    b->next = 0;
    LINK(h, usedFirst, usedLast, prev, next, b);
    h->usedCount++;
    h->usedBytes += b->size;
}

/* 0x56ede0: moves the used block b to the free blocks, in the order of
 * the addresses. */
void mm_Release(MEMBLOCK *b)
{
    HEAP *h = b->heap;
    MEMBLOCK *p;

    UNLINK(h, usedFirst, usedLast, prev, next, b);
    h->usedCount--;
    h->usedBytes -= b->size;
    for (p = b->aprev; p && p->name; p = p->aprev)
        ;
    if (p) {
        b->prev = p;
        b->next = p->next;
    } else {
        b->prev = 0;
        b->next = h->freeFirst;
    }
    LINK(h, freeFirst, freeLast, prev, next, b);
    h->freeCount++;
    h->freeBytes += b->size;
    b->name = 0;
}

/* mm_Realloc inlines mm_Free but not mm_Alloc. */
#pragma auto_inline(off)
/* 0x56ee90: the first free block that is large enough (sizes in steps of
 * 64 bytes). */
void *mm_Alloc(HEAP *heap, int size, char *name, int id)
{
    MEMBLOCK *b;

    if (!heap)
        return 0;
    if (size < 1)
        size = 1;
    size += -size & 63;
    if (!name)
        name = g_mmName;
    if (!id)
        id = heap->id;
    for (b = heap->freeFirst; ; b = b->next) {
        if (!b)
            return 0;
        if (b->size >= size)
            break;
    }
    if (b->size - size - 32 > 0)
        mm_Split(b, size);
    mm_Use(b, name, id);
    heap->allocs++;
    return b + 1;
}

#pragma auto_inline(on)

/* 0x56ef20 */
void mm_Free(void *p)
{
    MEMBLOCK *b, *a;

    if (!p)
        return;
    b = (MEMBLOCK *)p - 1;
    if (!b->name)
        return;
    mm_Release(b);
    a = b->prev;
    if (a && (char *)a == (char *)b - a->size - 32)
        b = mm_Join(a, b);
    a = b->next;
    if (a && (char *)a == (char *)b + b->size + 32)
        mm_Join(b, a);
}

/* Retail calls memcpy in mm_Realloc (not the intrinsic). */
#pragma function(memcpy)
/* 0x56ef80: grows the block into the free block after it, or moves it
 * (sizes in steps of 32 bytes).
 * near (452 of 452 bytes): registers in the inline mm_Free and before
 * the call of mm_Alloc (eax, ecx and edx in another order). The reads of
 * name and id in the other order do not help. */
void *mm_Realloc(void *p, int size)
{
    MEMBLOCK *b, *n;
    int old;
    int id;
    char *name;
    int total;
    void *q;

    size += -size & 31;
    b = (MEMBLOCK *)p - 1;
    old = b->size;
    id = b->id;
    name = b->name;
    if (size == old || size < old)
        return p;
    n = b->anext;
    if (n && !n->name) {
        total = n->size + 32 + old;
        if (total >= size) {
            mm_Use(n, name, id);
            if ((unsigned int)(total - size) >= 64) {
                b = mm_Join(b, n);
                n = mm_Split(b, size);
                mm_Free(n + 1);
            } else
                mm_Join(b, n);
            return p;
        }
    }
    q = mm_Alloc(b->heap, size, name, id);
    if (!q) {
        mm_Free(p);
        return 0;
    }
    if (old < size)
        memcpy(q, p, old);
    else
        memcpy(q, p, size);
    mm_Free(p);
    return q;
}
#pragma intrinsic(memcpy)

/* 0x56f150 */
void mm_SetId(void *p, int id)
{
    if (p)
        ((MEMBLOCK *)p)[-1].id = id;
}

/* 0x56f160 */
void *mm_SetName(void *p, char *name)
{
    if (p && ((MEMBLOCK *)p)[-1].name) {
        if (!name)
            name = g_mmName;
        ((MEMBLOCK *)p)[-1].name = name;
    }
    return p;
}
