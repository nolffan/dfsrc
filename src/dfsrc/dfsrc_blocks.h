/*
 * dfsrc_blocks.h -- the blocks of globals of the modern build
 * (src/dfbhd/blocks.c, build/blocks.py, docs/MODERN.md).
 *
 *   #ifdef DFSRC_MODERN
 *       DfsrcClearBlock(0x71f4b8);          in place of a memset of the block
 *   #else
 *       memset(g_ClientBlock, 0, CLIENTBLOCK_SIZE);
 *   #endif
 *
 *   #ifdef DFSRC_MODERN
 *       c = *(int *)DfsrcBlockAt(0x9f3660, i * 4);   a read of a table
 *   #else
 *       c = (&g_ReportColor)[i];
 *   #endif
 */
#ifndef DFSRC_BLOCKS_H
#define DFSRC_BLOCKS_H

#ifdef DFSRC_MODERN
#ifdef __cplusplus
extern "C" {
#endif
void DfsrcClearBlock(unsigned long lo);
void DfsrcCopyBlock(unsigned long lo, const void *src, unsigned long size);
void *DfsrcBlockAt(unsigned long lo, unsigned long off);
#ifdef __cplusplus
}
#endif
#endif

#endif /* DFSRC_BLOCKS_H */
