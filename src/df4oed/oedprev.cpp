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

D3DMATRIX *TexWaveMatrix(int t, unsigned char *u, unsigned char *v); // 0x42c850 (gpm.cpp), the matrix of the texture
DWORD FlickerRgb(COLORWAVE *w);                         // 0x417700 (texcache.cpp)
extern "C" float CtrlValueNow(struct CTRLSPEC *c);      // 0x4179a0 (texcache.cpp)
extern int g_Unknownb807bc;                             // 0x4e6c74 (texcache.cpp), the time of the frame

// 0x4082f0: draws the preview of the material in the window (a square of
// two triangles with the functions of time of the material).
#pragma optimize("p", on)
void PreviewDraw(HWND hwnd)
{
    RECT rc;
    RECT vp;
    GVERTEXDATA v[4];
    float m1[16], m2[16];
    BYTE c[4];
    DWORD color;
    int s, cx, cy, x1, y1;
    float sx, sy;
    float x0f, y0f, x1f, y1f;
    float u, w;
    GVERTEXDATA *p;
    int i;

    Ghw_SetPresentWindow(hwnd);
    c[0] = c[1] = c[2] = 0x80;
    Ghw_SetClearColor(*(GColor *)c);
    Ghw_SetBackColor(*(GColor *)c);
    Ghw_Clear(NULL, 3);
    Ghw_BeginScene();
    color = g_PreviewColor;
    Ghw_SetColor(*(GColor *)&color);
    Ghw_SetZ(0.5f);
    Ghw_SelectMaterial(g_PreviewMat, 0x300000);
    Ghw_SetAlphaRef(g_PreviewAlphaRef);
    GetClientRect(hwnd, &rc);
    s = rc.right - rc.left;
    if (rc.bottom - rc.top < s)
        s = rc.bottom - rc.top;
    s /= 2;
    cy = (rc.top + rc.bottom) / 2;
    cx = (rc.right + rc.left) / 2;
    Ghw_GetViewport(&vp);
    sx = (float)(vp.right - vp.left) / (float)(rc.right - rc.left);
    sy = (float)(vp.bottom - vp.top) / (float)(rc.bottom - rc.top);
    x1 = cx + s;
    y1 = cy + s;
    x0f = (float)(cx - s) * sx;
    y0f = (float)(cy - s) * sy;
    x1f = (float)x1 * sx;
    y1f = (float)y1 * sy;
    v[0].x = x0f;
    v[0].y = y0f;
    v[1].x = x1f;
    v[1].y = y0f;
    v[2].x = x0f;
    v[2].y = y1f;
    v[3].x = x1f;
    v[3].y = y1f;
    v[0].u0 = g_PreviewMaterial->utiling * 0.0f;
    v[2].u0 = g_PreviewMaterial->utiling * 0.0f;
    v[1].u0 = g_PreviewMaterial->utiling;
    v[3].u0 = g_PreviewMaterial->utiling;
    v[0].v0 = g_PreviewMaterial->vtiling * 0.0f;
    v[1].v0 = g_PreviewMaterial->vtiling * 0.0f;
    v[2].v0 = g_PreviewMaterial->vtiling;
    v[3].v0 = g_PreviewMaterial->vtiling;
    if (g_PreviewMaterial->multitexture) {
        v[0].u1 = g_PreviewMaterial[1].utiling * 0.0f;
        v[2].u1 = g_PreviewMaterial[1].utiling * 0.0f;
        v[1].u1 = g_PreviewMaterial[1].utiling;
        v[3].u1 = g_PreviewMaterial[1].utiling;
        v[0].v1 = g_PreviewMaterial[1].vtiling * 0.0f;
        v[1].v1 = g_PreviewMaterial[1].vtiling * 0.0f;
        v[2].v1 = g_PreviewMaterial[1].vtiling;
        v[3].v1 = g_PreviewMaterial[1].vtiling;
    }
    v[3].z = v[2].z = v[1].z = v[0].z = 0.5f;
    v[3].specular = v[2].specular = v[1].specular = v[0].specular = 0xff000000;
    v[3].rhw = v[2].rhw = v[1].rhw = v[0].rhw = 1.0f;
    g_Unknownb807bc = timeGetTime();
    memcpy(m1, TexWaveMatrix(((unsigned)g_Unknownb807bc << 8) / 1000, (unsigned char *)&g_MatWaves.u,
                              (unsigned char *)&g_MatWaves.v), sizeof(m1));
    memcpy(m2, TexWaveMatrix(((unsigned)g_Unknownb807bc << 8) / 1000, (unsigned char *)&g_MatWaves.u2,
                              (unsigned char *)&g_MatWaves.v2), sizeof(m2));
    p = v;
    for (i = 4; i; i--) {
        u = p->u0;
        w = p->v0;
        p->u0 = m1[4] * w + m1[0] * u + m1[8];
        p->v0 = m1[5] * w + m1[1] * u + m1[9];
        u = p->u1;
        w = p->v1;
        p->u1 = m2[4] * w + m2[0] * u + m2[8];
        p->v1 = m2[5] * w + m2[1] * u + m2[9];
        p++;
    }
    if (g_MatWaves.rgb.style)
        color = FlickerRgb(&g_MatWaves.rgb) | 0xff000000;
    if (g_MatWaves.alpha.style)
        ((BYTE *)&color)[3] = (BYTE)(int)CtrlValueNow((struct CTRLSPEC *)&g_MatWaves.alpha);
    v[3].diffuse = color;
    v[2].diffuse = color;
    v[1].diffuse = color;
    v[0].diffuse = color;
    Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)v, 4);
    Ghw_EndScene();
    Ghw_Present();
    Ghw_SetPresentWindow(g_hViewWnd);
}
#pragma optimize("", on)
