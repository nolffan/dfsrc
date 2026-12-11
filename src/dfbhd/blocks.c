/*
 * blocks.c -- the blocks of globals of the modern build (docs/MODERN.md).
 *
 * In retail some groups of globals are one object, and a function clears
 * the block or copies into it from its first address. In our source each
 * member is a separate global in another place of the link. The modern
 * build calls these functions in place of the memset or the copy; they
 * work member by member from the table g_DfsrcBlocks. build/blocks.py
 * writes the table into the linked exe (build/variant.sh): for each block,
 * its retail address and size, then for each member its retail address,
 * our address and its size. The scored build does not have this file's
 * code.
 */
#ifdef DFSRC_MODERN

#include <string.h>
#include "dfsrc_debug.h"

#define DFSRC_BLOCKS_MAGIC 0x4b4c4244   /* 'DBLK', build/blocks.py */

/* initialised, thus in the file, where build/blocks.py can write it */
unsigned long g_DfsrcBlocks[0x4000] = { DFSRC_BLOCKS_MAGIC };

/* the members of the block at the retail address lo, and their count */
static const unsigned long *DfsrcFindBlock(unsigned long lo, unsigned long *count)
{
    const unsigned long *p = g_DfsrcBlocks + 1;

    while (p[0]) {
        if (p[0] == lo) {
            *count = p[2];
            return p + 3;
        }
        p += 3 + p[2] * 3;
    }
    DFSRC_LOG(("DfsrcFindBlock: no block 0x%lx (build/blocks.py did not run?)", lo));
    *count = 0;
    return 0;
}

/* clears the members of the block at the retail address lo */
void DfsrcClearBlock(unsigned long lo)
{
    unsigned long n;
    const unsigned long *e = DfsrcFindBlock(lo, &n);

    for (; n; n--, e += 3)
        memset((void *)e[1], 0, e[2]);
}

/* copies size bytes of src into the block at the retail address lo, as
 * a copy to lo in retail */
void DfsrcCopyBlock(unsigned long lo, const void *src, unsigned long size)
{
    unsigned long n, off, len;
    const unsigned long *e = DfsrcFindBlock(lo, &n);

    for (; n; n--, e += 3) {
        off = e[0] - lo;
        if (off >= size)
            continue;
        len = e[2];
        if (len > size - off)
            len = size - off;
        memcpy((void *)e[1], (const char *)src + off, len);
    }
}

/* our address of the retail address lo + off in the block at lo (a read
 * of a table whose entries are separate globals in our source); a
 * cleared dummy when no member holds it */
void *DfsrcBlockAt(unsigned long lo, unsigned long off)
{
    static unsigned long dummy[4];
    unsigned long n;
    const unsigned long *e = DfsrcFindBlock(lo, &n);

    for (; n; n--, e += 3)
        if (lo + off >= e[0] && lo + off < e[0] + e[2])
            return (char *)e[1] + (lo + off - e[0]);
    DFSRC_LOG(("DfsrcBlockAt: no member at 0x%lx + 0x%lx", lo, off));
    memset(dummy, 0, sizeof(dummy));
    return dummy;
}

#endif /* DFSRC_MODERN */
