// oedprev.cpp -- the object editor: the material of the preview of the
// material dialog in the renderer of the game.
// Reconstructed for dfsrc from df4oed.exe (0x407e70..0x4087f0). The names
// of the file and of the functions are ours.

#include <windows.h>
#include <string.h>
#include <d3d8.h>
#include "glib.h"
#include "oed.h"

#pragma auto_inline(off)

extern "C" void SetExtension(char *name, char *ext);   // 0x43fd50 (tokfile.cpp)
GTexture *LoadTexture(char *name, int c, unsigned flags);               // 0x419910 (texcache.cpp)
extern "C" GTexture *LoadColorTexture(char *name, int c, unsigned flags); // 0x419b90 (texcache.cpp)
GTexture *LoadTexture2(char *name, char *alpha, int c, unsigned flags); // 0x419d50 (texcache.cpp)
void MaterialWaves(MATERIAL *m);                // 0x404030 (oedmatdlg.cpp)

GTexture *g_PreviewTex;                         // 0x4bf068
GTexture *g_PreviewTex2;                        // 0x4bf06c, of the second pass
GMaterial *g_PreviewMat;                        // 0x4bf070
int g_PreviewAlphaRef;                          // 0x4bf074, < 0: inverted
MATERIAL *g_PreviewMaterial;                    // 0x4bf078
DWORD g_PreviewColor;                           // 0x4bf0b0

// The texture names of a material, in capitals, with ".PCX" if they have
// no extension.
#define PREV_NAME(d, s) \
    strcpy(d, s); \
    _strupr(d); \
    if (!strchr(d, '.')) \
        SetExtension(d, "PCX")

// 0x407e70: makes the material of the preview from m (and from the second
// pass after it).
// near: retail keeps colortype and alphatype in ebp and esi and zeroes the
// three flags with eax before the test of mat; ours keeps 0 in esi. Tried:
// the test of mat as if/else and as m--, blend as ?:.
void PreviewSetMaterial(MATERIAL *mat)
{
    int colortex = 0;
    int alphatex = 0;
    DWORD blend = 0;
    MATERIAL *m;
    char tex[32], alpha[32], tex2[32], alpha2[32];
    DWORD rgb;
    int colortype, alphatype;
    unsigned flags;

    m = (mat->multitexture & MT_SECONDPASS) ? mat - 1 : mat;
    PREV_NAME(tex, m->texture);
    PREV_NAME(alpha, m->alphatexture);
    PREV_NAME(tex2, m[1].texture);
    PREV_NAME(alpha2, m[1].alphatexture);
    rgb = ((m->color[0] << 8) + m->color[1] << 8) + m->color[2];
    colortype = m->colortype;
    alphatype = m->alphatype;
    if (g_PreviewMat)
        Ghw_DestroyMaterial(g_PreviewMat);
    if (g_PreviewTex)
        Ghw_DestroyTexture(g_PreviewTex);
    if (g_PreviewTex2)
        Ghw_DestroyTexture(g_PreviewTex2);
    g_PreviewMat = NULL;
    g_PreviewTex = NULL;
    g_PreviewTex2 = NULL;
    if (colortype == 2 || alphatype == 2) {
        flags = 0;
        if (strstr(tex, ".TGA"))
            alphatex = 1;
        else if (colortype != 2)
            colortex = 1;
        else if (!tex[0])
            colortex = 1;
        else if (m->alphapcx)
            alphatex = 1;
        if (m->render & MR_UVCLAMP)
            flags = 1;
        if (colortex)
            g_PreviewTex = LoadColorTexture(alpha, 0, flags | 0x200000);
        else if (alphatex)
            g_PreviewTex = LoadTexture2(tex, alpha, 0, flags | 0x100000);
        else
            g_PreviewTex = LoadTexture(tex, 0, flags);
        if (m[1].multitexture & MT_SECONDPASS) {
            flags = 0;
            if (strstr(tex2, ".TGA"))
                alphatex = 1;
            else if (colortype != 2)
                colortex = 1;
            else if (!tex2[0])
                colortex = 1;
            else if (m[1].alphapcx)
                alphatex = 1;
            if (m[1].render & MR_UVCLAMP)
                flags = 1;
            if (colortex)
                g_PreviewTex2 = LoadColorTexture(alpha2, 1, flags | 0x200000);
            else if (alphatex)
                g_PreviewTex2 = LoadTexture2(tex2, alpha2, 1, flags | 0x100000);
            else
                g_PreviewTex2 = LoadTexture(tex2, 1, flags);
        }
    }
    if (colortype == 1)
        blend = 0x200;
    else if (colortype == 2)
        blend = 0x600;
    if (alphatype == 0)
        blend |= 0x20;
    else if (alphatype == 1)
        blend |= 0x20;
    else if (alphatype == 2)
        blend |= 0x50;
    if (m->blending == 2)
        blend |= 1;
    if (m->blending == 3)
        blend |= 0xb;
    if (m->blending == 4)
        blend |= 2;
    if (m->blending == 5)
        blend |= 8;
    if (m->render & MR_ALPHATEST) {
        blend |= 0x40000;
        g_PreviewAlphaRef = (m->render & MR_ALPHAINVERT) ? -m->alphatest : m->alphatest;
    }
    if (g_PreviewTex2)
        g_PreviewMat = Ghw_CreateMaterial2(g_PreviewTex, g_PreviewTex2, blend, 0);
    else
        g_PreviewMat = Ghw_CreateMaterial(g_PreviewTex ? g_PreviewTex : NULL, blend);
    g_PreviewMaterial = m;
    if (colortype == 1)
        g_PreviewColor = rgb | 0xff000000;
    else
        g_PreviewColor = 0xff7f7f7f;
    MaterialWaves(m);
}
