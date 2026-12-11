/* memmgr.c -- the memory manager of the mission editor: an earlier
 * version of the heaps of NovaLogic's C library (the game has fastmem.c
 * and memmap.c in its place). A heap is one block from malloc; its blocks
 * are in a list by address, and a new block goes into the first space
 * between two blocks that is sufficiently large.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x48f320..0x48f8f0); a C
 * object of the C library of the editor.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

/* The header of a block (16 bytes, before the memory that it gives). */
typedef struct MBLOCK {
    int size;                           /* +0x00 */
    int id;                             /* +0x04 */
    char *name;                         /* +0x08 */
    struct MBLOCK *next;                /* +0x0c, by address */
} MBLOCK;

/* A function that is called when a block is freed. */
typedef struct MFREECB {
    void *p;                            /* +0x00 */
    void (*fn)(void *p);                /* +0x04 */
} MFREECB;

/* A heap (0x20 bytes). */
typedef struct MHEAP {
    char *base;                         /* +0x00 */
    int size;                           /* +0x04 */
    MBLOCK *first;                      /* +0x08 */
    int nextId;                         /* +0x0c, the id of the next block */
    MFREECB *freecb;                    /* +0x10, 0x800 entries */
    int unknown14;
    int unknown18[2];
} MHEAP;

/* The system data of sysmgr.c (g_Sys of the game, at 0x5fe720). */
extern int g_5fe730;                    /* 0x5fe730, g_MemSize */
extern int g_5fe734;                    /* 0x5fe734, g_TempMemSize */
extern int g_5fe738;                    /* 0x5fe738, g_SysMemSize */

unsigned int g_MemDebugLevel;           /* 0x8c0a250 */
MHEAP g_SysMemHeap;                     /* 0x8c0a2e0 */
MHEAP g_TempMemHeap;                    /* 0x8c0a300 */
MHEAP g_MainMemHeap;                    /* 0x8c0a320 */
char g_MemText[128];                    /* 0x8c0a340 */
MHEAP *g_MemHeap = &g_MainMemHeap;      /* 0x4b9c6c */

/* 0x48f320: makes the current heap (15 MB if g_MemSize is not set). */
int mem_Init(void)
{
    MBLOCK *b;

    memset(g_MemHeap, 0, 24);
    g_MemHeap->nextId = 0x1000000;
    if (!g_5fe730) {
        g_MemHeap->base = malloc(0xf00000);
        g_MemHeap->size = 0xf00000;
    } else {
        g_MemHeap->base = malloc(g_5fe730);
        g_MemHeap->size = g_5fe730;
    }
    if (g_MemDebugLevel >= 1)
        OutputDebugString("mem_Init()\n");
    b = (MBLOCK *)g_MemHeap->base;
    if (!b) {
        if (g_MemDebugLevel >= 1)
            OutputDebugString("mem_Init(): failed\n");
        return -1;
    }
    b->size = 0;
    b->next = 0;
    b->id = g_MemHeap->nextId;
    b->name = "MemMgr Base";
    g_MemHeap->nextId++;
    g_MemHeap->first = b;
    return 0;
}

/* 0x48f400: makes the temporary heap. */
void mem_InitTemp(void)
{
    int size = g_5fe730;

    g_MemHeap = &g_TempMemHeap;
    g_5fe730 = g_5fe734;
    mem_Init();
    g_5fe730 = size;
    g_MemHeap = &g_MainMemHeap;
}

/* 0x48f440: makes the system heap. */
void mem_InitSys(void)
{
    int size = g_5fe730;

    g_MemHeap = &g_SysMemHeap;
    g_5fe730 = g_5fe738;
    mem_Init();
    g_5fe730 = size;
    g_MemHeap = &g_MainMemHeap;
}

MBLOCK *mem_FindSpace(MBLOCK *b, MBLOCK *hdr, int size, int *found);

/* near: retail stores hdr->id before hdr->name (the two last stores
 * change places); the order of the statements does not change it. */
/* 0x48f480: a block of size bytes at an address that is a multiple of
 * align, in the first space between two blocks that is sufficiently
 * large (else after the last block). */
void *mem_GetMemEx(int size, int align, int unused, char *name)
{
    MBLOCK *prev;
    MBLOCK *b;
    MBLOCK *next;
    MBLOCK *hdr;
    char *p;
    int found;

    prev = 0;
    if (g_MemDebugLevel >= 10) {
        sprintf(g_MemText, "mem_GetMemEx(): %ld bytes ('%s')\n", size, name);
        OutputDebugString(g_MemText);
    }
    b = g_MemHeap->first;
    for (;;) {
        if (b != prev) {
            next = b->next;
            p = (char *)((unsigned int)((char *)b + b->size + align + 0x1f) & ~(align - 1));
        } else
            p += align;
        if (next) {
            prev = b;
            b = mem_FindSpace(b, (MBLOCK *)(p - 16), size + 16, &found);
            if (found) {
                hdr = (MBLOCK *)(p - 16);
                hdr->size = size;
                hdr->next = b->next;
                break;
            }
        } else {
            if (p + size > g_MemHeap->base + g_MemHeap->size) {
                if (g_MemDebugLevel >= 2) {
                    sprintf(g_MemText, "mem_GetMemEx(): Failed to allocate %ld bytes ('%s')", size, name);
                    OutputDebugString(g_MemText);
                }
                return 0;
            }
            hdr = (MBLOCK *)(p - 16);
            hdr->size = size;
            hdr->next = 0;
            break;
        }
    }
    b->next = hdr;
    hdr->id = g_MemHeap->nextId;
    hdr->name = name;
    g_MemHeap->nextId++;
    return p;
}

/* 0x48f5a0 */
void *mem_GetMem(int size, int align, int unused)
{
    return mem_GetMemEx(size, align, unused, 0);
}

/* 0x48f5c0: a block with the id id (if it is less than 0x1000000). */
void *mem_GetMemId(int size, int align, int unused, char *name, int id)
{
    void *p;

    p = mem_GetMemEx(size, align, unused, name);
    if (p && (unsigned int)id < 0x1000000)
        ((MBLOCK *)p - 1)->id = id;
    return p;
}

MBLOCK *mem_FindPrev(MBLOCK *hdr);
void mem_CallFree(void *p);

/* 0x48f5f0 */
int mem_FreeMem(void *p)
{
    MBLOCK *hdr;
    MBLOCK *prev;

    if (!p) {
        if (g_MemDebugLevel >= 2)
            OutputDebugString("mem_FreeMem(): Cannot free NULL pointer\n");
        return -1;
    }
    hdr = (MBLOCK *)p - 1;
    prev = mem_FindPrev(hdr);
    if (!prev) {
        if (g_MemDebugLevel >= 2) {
            sprintf(g_MemText, "mem_FreeMem(): Failed to free pointer 0x%p\n", p);
            OutputDebugString(g_MemText);
        }
        return -1;
    }
    prev->next = hdr->next;
    if (g_MemHeap->freecb)
        mem_CallFree(p);
    return 0;
}

/* 0x48f680: a block of the temporary heap (0 if there is none). */
void *mem_TempAlloc(int size)
{
    void *p;

    if (!g_TempMemHeap.base)
        return 0;
    g_MemHeap = &g_TempMemHeap;
    p = mem_GetMemEx(size, 32, 0, 0);
    g_MemHeap = &g_MainMemHeap;
    return p;
}

/* 0x48f6c0 */
void mem_TempFree(void *p)
{
    g_MemHeap = &g_TempMemHeap;
    mem_FreeMem(p);
    g_MemHeap = &g_MainMemHeap;
}

/* 0x48f6f0 */
void mem_SetId(void *p, int id)
{
    if (p && (unsigned int)id < 0x1000000)
        ((MBLOCK *)p - 1)->id = id;
}

/* 0x48f710: a block of the system heap (0 if there is none). */
void *mem_SysAlloc(int size, char *name)
{
    void *p;

    if (!g_SysMemHeap.base)
        return 0;
    g_MemHeap = &g_SysMemHeap;
    p = mem_GetMemEx(size, 32, 0, name);
    g_MemHeap = &g_MainMemHeap;
    return p;
}

/* 0x48f750 */
void mem_SysFree(void *p)
{
    g_MemHeap = &g_SysMemHeap;
    mem_FreeMem(p);
    g_MemHeap = &g_MainMemHeap;
}

/* 0x48f780 */
void mem_SetName(void *p, char *name)
{
    ((MBLOCK *)p - 1)->name = name;
}

/* 0x48f790: the block before hdr in the list (0 if hdr is not in it). */
MBLOCK *mem_FindPrev(MBLOCK *hdr)
{
    MBLOCK *b;

    for (b = g_MemHeap->first; b; b = b->next)
        if (b->next == hdr)
            return b;
    return 0;
}

/* 0x48f7b0: calls the functions that wait for p to be freed. */
void mem_CallFree(void *p)
{
    MFREECB *cb = g_MemHeap->freecb;
    int i;

    for (i = 0x800; i; i--, cb++)
        if (cb->p == p && cb->fn)
            cb->fn(cb->p);
}

/* 0x48f7f0: the block after which hdr starts. */
MBLOCK *mem_FindBefore(MBLOCK *b, MBLOCK *hdr, int size)
{
    MBLOCK *next;

    while (b) {
        next = b->next;
        if (!next)
            return b;
        if ((char *)hdr >= (char *)b && (char *)hdr < (char *)next)
            return b;
        b = b->next;
    }
    return 0;
}

/* 0x48f820: the block after which the end of hdr is. */
MBLOCK *mem_FindEnd(MBLOCK *b, MBLOCK *hdr, int size)
{
    MBLOCK *next;

    while (b) {
        next = b->next;
        if (!next)
            return b;
        if ((char *)hdr + size >= (char *)b && (char *)hdr + size < (char *)next)
            return b;
        b = b->next;
    }
    return 0;
}

/* 0x48f850: 1 if hdr (size bytes) overlaps b or the block after b. */
int mem_Overlaps(MBLOCK *b, MBLOCK *hdr, int size)
{
    MBLOCK *next = b->next;

    if ((char *)hdr >= (char *)b && (char *)hdr < (char *)b + b->size + 16)
        return 1;
    if (next && (char *)hdr + size > (char *)next)
        return 1;
    return 0;
}

/* 0x48f890: the block after which hdr can go (*found = 1), else the
 * block from which to search again (*found = 0). */
MBLOCK *mem_FindSpace(MBLOCK *b, MBLOCK *hdr, int size, int *found)
{
    MBLOCK *r;

    r = mem_FindBefore(b, hdr, size);
    if (mem_Overlaps(r, hdr, size)) {
        r = mem_FindEnd(r, hdr, size);
        *found = 0;
        return r;
    }
    *found = 1;
    return r;
}
