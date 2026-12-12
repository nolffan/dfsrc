/*
 * matcolor.h -- the tables of the material colours and alphas.
 *
 * The colours and the alphas that the stages of a material name by index
 * (SetStageLight, mdtcache.cpp). In retail each entry is a global of its
 * own, but they are adjacent and SetStageLight reads them as one table.
 * Thus they are one structure here, and the old names are its entries.
 * Colours: 0 black, 1 white (InitGSys), 2 and 3 the colours of the
 * material, 4 the colour of the material now, 5 not known (always 0),
 * 6 the ambient colour of the scene (SetSceneLights, texcache.cpp), 7 to
 * 10 the fields of g_Material (mdtcache.cpp): 7 diffuse, 8 ambient, 9
 * specular (the colour of the sun, SetSceneLights), 10 emissive
 * (SetEmissive). The stages of the models name the entries 6, 9 and 10
 * (MakeStageDesc, gpm.cpp: index 10 gives D3DRS_AMBIENT). Alphas: 0 and
 * 1 (InitGSys), 2 the alpha of the material, 3 the alpha of the material
 * now.
 *
 * Only the files that use these names include this file: a new
 * declaration in a shared header changes the registers that VC6 picks in
 * other files (DrawEndGame, scores.cpp).
 */
#ifndef MATCOLOR_H
#define MATCOLOR_H

// The colours 0..10 (0xb4 bytes at 0xb807c0).
struct MATCOLORS {
    D3DCOLORVALUE tab[5];                       // +0x00, 0xb807c0: the colours 0..4
    D3DCOLORVALUE unknown50;                    // +0x50, 0xb80810: the colour 5
    D3DCOLORVALUE ambient;                      // +0x60, 0xb80820: the colour 6
    D3DMATERIAL8 material;                      // +0x70, 0xb80830: the colours 7..10
};
extern MATCOLORS g_MatColorBlock;                            // 0xb807c0 (gsys.cpp)
#define g_MatColorTab (g_MatColorBlock.tab)                  // 0xb807c0
#define g_Unknownb80820 (g_MatColorBlock.ambient)           // 0xb80820, the ambient colour
#define g_Material (g_MatColorBlock.material)                // 0xb80830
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
