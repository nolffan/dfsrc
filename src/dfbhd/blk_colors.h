/*
 * blk_colors.h -- a block of globals (gblocks.h tells why it is one object).
 */
#ifndef BLK_COLORS_H
#define BLK_COLORS_H

/* 0x9f3660, 0x28 bytes (gameloop.cpp): the colours of the texts. The HUD
 * colour of the options selects one of them by its index
 * (StartMission 0x4b9460, overlay.cpp): thus it is one table. */
extern int g_TextColors[10];                                 // 0x9f3660
#define g_ReportColor (g_TextColors[0])                      // 0x9f3660
#define g_ShadowColor (g_TextColors[1])                      // 0x9f3664
#define g_ChatColor (g_TextColors[2])                        // 0x9f3668
#define g_TeamColor (g_TextColors[3])                        // 0x9f366c
#define g_Color9f3670 (g_TextColors[4])                      // 0x9f3670
#define g_ReportColor2 (g_TextColors[5])                     // 0x9f3674
#define g_9f3678 (g_TextColors[6])                           // 0x9f3678
#define g_Color9f367c (g_TextColors[7])                      // 0x9f367c
#define g_Unknown9f3680 (g_TextColors[8])                    // 0x9f3680
#define g_9f3684 (g_TextColors[9])                           // 0x9f3684

#endif /* BLK_COLORS_H */
