/*
 * blk_sums.h -- a block of globals (gblocks.h tells why it is one object).
 */
#ifndef BLK_SUMS_H
#define BLK_SUMS_H

/* 0x9f52a0, 0x18 bytes (gameloop.cpp): the sums that neticon.cpp sends.
 * StartMission (0x4b9460) clears the block. */
extern int g_Sums[6];                                        // 0x9f52a0
#define g_9f52a0 (g_Sums[0])                                 // 0x9f52a0
#define g_9f52a4 (g_Sums[1])                                 // 0x9f52a4, the sum of the detail map
#define g_9f52a8 (g_Sums[2])                                 // 0x9f52a8, the sum of the colour map
#define g_ColorMapSum (g_Sums[3])                            // 0x9f52ac
#define g_9f52b0 (g_Sums[4])                                 // 0x9f52b0
#define g_9f52b4 (g_Sums[5])                                 // 0x9f52b4, the sum of the file

#endif /* BLK_SUMS_H */
