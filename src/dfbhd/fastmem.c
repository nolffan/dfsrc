/* fastmem.c -- the three heaps of the game (the main heap, the system
 * heap and the temporary heap) over the heaps of memmap.c. The heap
 * "_fastmem.txt" is the current heap (g_CurHeap) between the calls.
 * Reconstructed for dfsrc from dfbhd.exe (0x5637f0..0x563ba0); the first
 * object of NovaLogic's C library, a C object. The C library is compiled
 * without /Oy- (dfbhd.dsp); a function that stops at a failed allocation
 * has an __asm nop there (the breakpoint of a debug build), thus it has a
 * frame pointer.
 */

#include <windows.h>
#include "nlib.h"

/* A failed allocation: the debug build stops here. */
#define MEMBREAK() __asm nop

HEAP *g_CurHeap = &g_MainHeap;                                     /* 0x655a7c */
HEAP g_SysHeap;
HEAP g_TempHeap;
HEAP g_MainHeap;

/* 0x5637f0: makes the current heap (15 MB if g_MemSize is not set). */
int fmem_Init(void)
{
    return mm_Init(g_CurHeap, g_MemSize ? g_MemSize : 0xf00000, 0x1000000,
                   "_fastmem.txt");
}

/* 0x563820: makes the temporary heap. */
void fmem_InitTemp(void)
{
    int size = g_MemSize;

    g_CurHeap = &g_TempHeap;
    g_MemSize = g_TempMemSize;
    fmem_Init();
    g_MemSize = size;
    g_CurHeap = &g_MainHeap;
}

/* 0x563860: makes the system heap. */
void fmem_InitSys(void)
{
    int size = g_MemSize;

    g_CurHeap = &g_SysHeap;
    g_MemSize = g_SysMemSize;
    fmem_Init();
    g_MemSize = size;
    g_CurHeap = &g_MainHeap;
}

/* 0x5638a0 */
void *fmem_AllocNamed(int size, int unused1, int unused2, char *name)
{
    HEAP *heap = g_CurHeap;
    void *p;

    p = mm_Alloc(heap, size, name, heap->id);
    if (!p) {
        MEMBREAK();
        mm_Dump(heap, heap->name, 1, "    ");
    }
    return p;
}

/* 0x5638f0 */
void *fmem_Alloc(int size, int unused1, int unused2)
{
    HEAP *heap = g_CurHeap;
    void *p;

    p = mm_Alloc(heap, size, 0, heap->id);
    if (!p) {
        MEMBREAK();
        mm_Dump(heap, heap->name, 1, "    ");
    }
    return p;
}

/* 0x563930 */
void *fmem_AllocAlign(int size, int unused1, int unused2, char *name, int align)
{
    HEAP *heap = g_CurHeap;
    void *p;

    p = mm_Alloc(heap, size, name, align);
    if (!p) {
        MEMBREAK();
        mm_Dump(heap, heap->name, 1, "    ");
    }
    return p;
}

/* 0x563980: a block of the temporary heap (0 if there is none). */
void *fmem_TempAlloc(int size)
{
    void *p;

    if (!g_TempHeap.base)
        return 0;
    g_CurHeap = &g_TempHeap;
    p = mm_Alloc(&g_TempHeap, size, 0, g_TempHeap.id);
    if (!p) {
        MEMBREAK();
        mm_Dump(&g_TempHeap, g_TempHeap.name, 1, "    ");
    }
    g_CurHeap = &g_MainHeap;
    return p;
}

/* 0x5639f0 */
void fmem_TempFree(void *p)
{
    g_CurHeap = &g_TempHeap;
    mm_Free(p);
    g_CurHeap = &g_MainHeap;
}

/* 0x563a20 */
void *fmem_Free(void *p)
{
    if (p)
        mm_Free(p);
    return 0;
}

/* 0x563a40 */
void fmem_SetId(void *p, int id)
{
    mm_SetId(p, id);
}

/* 0x563a60 */
void *fmem_Realloc(void *p, int size, int unused)
{
    return mm_Realloc(p, size);
}

/* 0x563a80: a block of the system heap (0 if there is none). */
void *fmem_SysAlloc(int size, char *name)
{
    void *p;

    if (!g_SysHeap.base)
        return 0;
    g_CurHeap = &g_SysHeap;
    p = mm_Alloc(&g_SysHeap, size, name, g_SysHeap.id);
    if (!p) {
        MEMBREAK();
        mm_Dump(&g_SysHeap, g_SysHeap.name, 1, "    ");
    }
    g_CurHeap = &g_MainHeap;
    return p;
}

/* 0x563af0 */
void fmem_SysFree(void *p)
{
    g_CurHeap = &g_SysHeap;
    mm_Free(p);
    g_CurHeap = &g_MainHeap;
}

/* 0x563b20 */
void fmem_SetName(void *p, char *name)
{
    if (p)
        mm_SetName(p, name);
}

/* 0x563b40: the blocks of the current heap, their bytes and the bytes
 * between them. */
void fmem_Stats(int *count, unsigned int *used, unsigned int *wasted)
{
    MEMBLOCK *b;

    *count = 0;
    *used = 0;
    *wasted = 0;
#ifdef DFSRC_MODERN
    /* the blocks by address (retail follows the link of the used or free
     * list: RETAIL_BUGS.md) */
    for (b = g_CurHeap->first; b; b = b->anext) {
        (*count)++;
        *used += b->size;
        if (b->anext)
            *wasted += (char *)b->anext - b->size - (char *)b - 32;
    }
#else
    for (b = g_CurHeap->first; b; b = b->next) {
        (*count)++;
        *used += b->size;
        if (b->next)
            *wasted += (char *)b->next - b->size - (char *)b - 32;
    }
#endif
}
