/*
 * blk_gsys.h -- a block of globals (gblocks.h tells why it is one object).
 */
#ifndef BLK_GSYS_H
#define BLK_GSYS_H

/* 0xb7fe60, 0x8b8 bytes (texcache.cpp): the constants of the shaders and
 * the colours of the stages. InitGSys (0x4f90c0) clears the block. The
 * other names of its parts: g_Unknownb7fefc (gsys.cpp, mdtcache.cpp),
 * g_ShaderBones (mdtcache.cpp). */
extern int g_Unknownb7fe60[0x22e];                           // 0xb7fe60
#define g_Unknownb80710 (*(unsigned long *)&g_Unknownb7fe60[0x22c]) // 0xb80710, the second colour of a stage
#define g_Unknownb80714 (*(unsigned long *)&g_Unknownb7fe60[0x22d]) // 0xb80714, the colour of the other stages

#endif /* BLK_GSYS_H */
