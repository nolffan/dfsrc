/*
 * hudblock.h -- the block of the HUD globals, 0xbf0058..0xbf0284 (0x22c
 * bytes). In retail these globals are one object: InitHud (0x500bd0) and
 * Unknown501fc0 (0x501fc0) clear the block, and Hook467970 fills it with
 * offsets from g_bf0058. In the scored build they are separate globals;
 * the clear and the fill are then correct only when the link puts them in
 * retail's order (it does not). The modern build gives g_bf0058 all of the
 * 0x22c bytes, and each name below is a field at its retail offset
 * (docs/MODERN.md).
 *
 * Each file that declares one of these names must include this file
 * before the declaration and put the declaration in #ifndef DFSRC_MODERN.
 */
#ifndef HUDBLOCK_H
#define HUDBLOCK_H

#define HUDBLOCK_SIZE 0x22c

#ifdef DFSRC_MODERN
extern char g_bf0058[HUDBLOCK_SIZE];
#define HUDBLOCK(T, off) (*(T *)(g_bf0058 + (off)))
#define g_ShowHelpKey HUDBLOCK(int, 0x14)                       // 0xbf006c
#define g_HudRounds HUDBLOCK(int, 0x34)                         // 0xbf008c
#define g_HudClips HUDBLOCK(int, 0x38)                          // 0xbf0090
#define g_NumHudBlips HUDBLOCK(int, 0x48)                       // 0xbf00a0
#define g_Stance HUDBLOCK(char, 0x50)                           // 0xbf00a8
#define g_HealthFrac HUDBLOCK(int, 0x54)                        // 0xbf00ac
#define g_HudBlips (&HUDBLOCK(struct OBJECT *, 0x58))           // 0xbf00b0, 64 of them
#define g_MapObj HUDBLOCK(struct OBJECT *, 0x158)               // 0xbf01b0
#define g_HudIcon HUDBLOCK(struct HUDICON *, 0x15c)             // 0xbf01b4
#define g_bf01bc HUDBLOCK(struct OBJECT *, 0x164)               // 0xbf01bc
#define g_ScopeDist HUDBLOCK(int, 0x168)                        // 0xbf01c0
#define g_bf01c8 HUDBLOCK(int, 0x170)                           // 0xbf01c8
#define g_HudTeam HUDBLOCK(char, 0x172)                         // 0xbf01ca
#define g_HudRoundsPer HUDBLOCK(unsigned char, 0x173)           // 0xbf01cb
#endif

#endif /* HUDBLOCK_H */
