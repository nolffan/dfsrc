/*
 * matcolor.h -- the tables of the material colours and alphas.
 *
 * The colours and the alphas that the stages of a material name by index
 * (SetStageLight, mdtcache.cpp). In retail each entry is a global of its
 * own, but they are adjacent and SetStageLight reads them as one table.
 * Thus they are one array here, and the old names are its entries.
 * Colours: 0 black, 1 white (InitGSys), 2 and 3 the colours of the
 * material, 4 the colour of the material now. Alphas: 0 and 1 (InitGSys),
 * 2 the alpha of the material, 3 the alpha of the material now.
 *
 * Only the files that use these names include this file: a new
 * declaration in a shared header changes the registers that VC6 picks in
 * other files (DrawEndGame, scores.cpp).
 */
#ifndef MATCOLOR_H
#define MATCOLOR_H

extern D3DCOLORVALUE g_MatColorTab[5];                       // 0xb807c0 (gsys.cpp)
extern float g_MatAlphaTab[4];                               // 0xb79ffc (gsys.cpp)
#define g_GSysColor0 (*(struct GSYSCOLOR *)&g_MatColorTab[0])   // 0xb807c0
#define g_GSysColor1 (*(struct GSYSCOLOR *)&g_MatColorTab[1])   // 0xb807d0
#define g_Unknownb807e0 (g_MatColorTab[2])                      // 0xb807e0
#define g_Unknownb807f0 (g_MatColorTab[3])                      // 0xb807f0
#define g_Unknownb80800 (g_MatColorTab[4])                      // 0xb80800
#define g_Unknownb79ffc (*(int *)&g_MatAlphaTab[0])             // 0xb79ffc
#define g_Unknownb7a000 (g_MatAlphaTab[1])                      // 0xb7a000
#define g_Unknownb7a004 (g_MatAlphaTab[2])                      // 0xb7a004
#define g_Unknownb7a008 (g_MatAlphaTab[3])                      // 0xb7a008

#endif /* MATCOLOR_H */
