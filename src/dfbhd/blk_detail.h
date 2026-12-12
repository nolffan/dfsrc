/*
 * blk_detail.h -- a block of globals (gblocks.h tells why it is one object).
 */
#ifndef BLK_DETAIL_H
#define BLK_DETAIL_H

/* 0x9f20b4, 0x28 bytes (links.cpp): the details of the options
 * (OPTIONS +0x114..+0x13c). ApplyGameOptions (0x4daf30) copies the 10 ints
 * of the options into the block. */
struct DETAILBLOCK {
    int terrain;                                /* +0x00 */
    int object;                                 /* +0x04 */
    int texture;                                /* +0x08 */
    int water;                                  /* +0x0c */
    int shadow;                                 /* +0x10 */
    int particle;                               /* +0x14 */
    int antialias;                              /* +0x18 */
    int foliage;                                /* +0x1c */
    int rotorwash;                              /* +0x20 */
    int grouping;                               /* +0x24 */
};
extern struct DETAILBLOCK g_Details;                         // 0x9f20b4
#define g_Unknown9f20b4 (g_Details.terrain)                  // 0x9f20b4
#define g_Unknown9f20b8 (g_Details.object)                   // 0x9f20b8, a detail setting
#define g_Unknown9f20bc (g_Details.texture)                  // 0x9f20bc, a detail setting
#define g_Detail (g_Details.water)                           // 0x9f20c0
#define g_ShadowDetail (g_Details.shadow)                    // 0x9f20c4
#define g_Unknown9f20c8 (g_Details.particle)                 // 0x9f20c8, the detail of the particles
#define g_TerrainHigh (g_Details.foliage)                    // 0x9f20d0
#define g_9f20d4 (g_Details.rotorwash)                       // 0x9f20d4

#ifdef DFSRC_MODERN  /* the offsets (the scored build declares no more names) */
#include "gblocks.h"
GBLOCK_AT(struct DETAILBLOCK, grouping, 0x24);
#endif

#endif /* BLK_DETAIL_H */
