/* memmgr.c -- the reports of the heaps of fastmem.c: the list of the
 * blocks of a heap and the statistics of the three heaps in a file; the
 * heaps that a caller gives.
 * Reconstructed for dfsrc from dfbhd.exe (0x563ba0..0x563e90); a C object
 * of NovaLogic's C library.
 */

#include "nlib.h"

#define MEMBREAK() __asm nop

int g_MemDebug = 0;                                                /* 0xe93708, the log of file.c */

/* The blocks of the current heap, their bytes and the bytes between
 * them (fmem_Stats of fastmem.c). */
static __inline void Stats(int *count, unsigned int *used, unsigned int *wasted)
{
    MEMBLOCK *b;

    *count = 0;
    *used = 0;
    *wasted = 0;
    for (b = g_CurHeap->first; b; b = b->next) {
        (*count)++;
        *used += b->size;
        if (b->next)
            *wasted += (char *)b->next - b->size - (char *)b - 32;
    }
}

/* near: retail ends the loop with a jump back to its top and puts the
 * corrupt block before the statistics (the block order). */
/* 0x563ba0: writes the blocks of the current heap and its statistics to
 * f. A block whose next block is not in the heap stops the list. */
void mem_DumpStats(FILE *f)
{
    int count = 0;
    unsigned int used = 0;
    unsigned int wasted = 0;
    int corrupt = 0;
    MEMBLOCK *b = g_CurHeap->first;
    MEMBLOCK *next;

    if (f) {
        while (b) {
            next = b->next;
            if ((next < g_CurHeap->first || next > g_CurHeap->first + g_CurHeap->size) && next)
                corrupt = 1;
            if (b->name && !corrupt)
                fprintf(f, "ptr %7x, size = %7x, end = %7x, next = %7x, id = %7x, \"%s\"\n",
                        b + 1, b->size, (char *)(b + 1) + b->size, next + 1, b->id, b->name);
            else
                fprintf(f, "ptr %7x, size = %7x, end = %7x, next = %7x, id = %7x\n",
                        b + 1, b->size, (char *)(b + 1) + b->size, next + 1, b->id);
            if (corrupt)
                break;
            b = next;
        }
        if (!corrupt)
            Stats(&count, &used, &wasted);
        else
            fprintf(f, " **** Corrupt PTR %x ****", b + 1);
        fprintf(f, "\nMax Pointers used = %d. Total Memory used = %u bytes (%.2f megs)\n",
                count, used, used / 1048576.0f);
        fprintf(f, "Bytes Wasted = %d bytes (%.2fk)\n", wasted, wasted / 1024.0f);
    }
}

/* 0x563d10 */
void mem_DumpMain(char *name)
{
    if (!g_MainHeap.unknown58[0])
        mm_Dump(&g_MainHeap, name, 1, "    ");
}

/* 0x563d40: writes the blocks of the three heaps to the file. */
void mem_DumpStatsToFile(char *file)
{
    HEAP *heap = g_CurHeap;
    FILE *f;

    f = fopen(file, "wt+");
    if (!f) {
        MessageBox(g_hWnd, "Could not open file for writing", "mem_DumpStatsToFile", MB_OK);
        return;
    }
    fprintf(f, "[MEMMGR]\n");
    g_CurHeap = &g_MainHeap;
    mem_DumpStats(f);
    fprintf(f, "[SYSMEM]\n");
    g_CurHeap = &g_SysHeap;
    mem_DumpStats(f);
    fprintf(f, "[TEMPMEM]\n");
    g_CurHeap = &g_TempHeap;
    mem_DumpStats(f);
    g_CurHeap = heap;
    fclose(f);
}

/* 0x563de0 */
int mem_InitHeap(HEAP *heap, int align, int size)
{
    return mm_Init(heap, size, align, "_fastmem.txt");
}

/* 0x563e00 */
void mem_FreeHeap(HEAP *heap)
{
    mm_FreeHeap(heap);
}

/* 0x563e10 */
void *mem_HeapAlloc(HEAP *heap, int size, int unused1, int unused2, char *name)
{
    void *p;

    p = mm_Alloc(heap, size, name, heap->align);
    if (!p) {
        MEMBREAK();
        mm_Dump(heap, heap->name, 1, "    ");
    }
    return p;
}

/* 0x563e50 */
void *mem_HeapFree(HEAP *heap, void *p)
{
    mm_Free(p);
    return 0;
}

/* 0x563e60 */
void *mem_HeapRealloc(HEAP *heap, void *p, int size)
{
    return mm_Realloc(p, size);
}

/* 0x563e80 */
void mem_SetDebug(int on)
{
    g_MemDebug = on;
}
