/*
 * blk_items.h -- a block of globals (gblocks.h tells why it is one object).
 */
#ifndef BLK_ITEMS_H
#define BLK_ITEMS_H

/* 0x714410, 0x1000 bytes (items.cpp): ClearItems (0x414c30) clears the
 * block, all of g_Groups but its last 0x20 bytes. GROUPSTATE: objtype.h. */
struct ITEMBLOCK {
    int u714410[8];                             /* +0x00 */
    char groups[64][0x40];                      /* +0x20, GROUPSTATE */
};
extern struct ITEMBLOCK g_ItemBlock;                         // 0x714410
#define g_Unknown714410 (g_ItemBlock.u714410)                // 0x714410
#define g_Groups (*(struct GROUPSTATE (*)[64])g_ItemBlock.groups) // 0x714430

#ifdef DFSRC_MODERN  /* the offsets (the scored build declares no more names) */
#include "gblocks.h"
GBLOCK_AT(struct ITEMBLOCK, groups, 0x20);
#endif

#endif /* BLK_ITEMS_H */
