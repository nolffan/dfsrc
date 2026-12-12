/* fastmem.c -- the three heaps of the game (the main heap, the system
 * heap and the temporary heap) over the heaps of memmap.c: the game's file
 * (src/dfbhd/fastmem.c), of which the object editor links only the
 * functions below (/OPT:REF).
 * Reconstructed for dfsrc from df4oed.exe (0x486b30..0x486d20); the first
 * object of NovaLogic's C library, after GLib2. A function that stops at a
 * failed allocation has an __asm nop there (the breakpoint of a debug
 * build), thus it has a frame pointer.
 */

#include <windows.h>
#include "nlib.h"

/* A failed allocation: the debug build stops here. */
#define MEMBREAK() __asm nop

HEAP *g_CurHeap = &g_MainHeap;                                     /* 0x655a7c */
HEAP g_SysHeap;
HEAP g_TempHeap;
HEAP g_MainHeap;

// 0x486b30
/* dfbhd.exe 0x5637f0: makes the current heap (15 MB if g_MemSize is not set). */
int fmem_Init(void)
{
    return mm_Init(g_CurHeap, g_MemSize ? g_MemSize : 0xf00000, 0x1000000,
                   "_fastmem.txt");
}

// 0x486b60
/* dfbhd.exe 0x563820: makes the temporary heap. */
void fmem_InitTemp(void)
{
    int size = g_MemSize;

    g_CurHeap = &g_TempHeap;
    g_MemSize = g_TempMemSize;
    fmem_Init();
    g_MemSize = size;
    g_CurHeap = &g_MainHeap;
}

// 0x486bb0
/* dfbhd.exe 0x5638a0 */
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

// 0x486bf0
/* dfbhd.exe 0x5638f0 */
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

// 0x486c30
/* dfbhd.exe 0x563930 */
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

// 0x486c70
/* dfbhd.exe 0x563980: a block of the temporary heap (0 if there is none). */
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

// 0x486cd0
/* dfbhd.exe 0x5639f0 */
void fmem_TempFree(void *p)
{
    g_CurHeap = &g_TempHeap;
    mm_Free(p);
    g_CurHeap = &g_MainHeap;
}

// 0x486d00
/* dfbhd.exe 0x563a20 */
void *fmem_Free(void *p)
{
    if (p)
        mm_Free(p);
    return 0;
}
