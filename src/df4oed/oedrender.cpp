// oedrender.cpp -- the object editor: the rendered view. The editor
// writes the models to temprend.3di and loads that file with the 3D
// code of the game.
// Reconstructed for dfsrc from df4oed.exe (0x411eb0..). The name of the
// file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "oed.h"
#include "vecmath.h"

#pragma auto_inline(off)

#define IDC_RENDER_OFF          1040            // the radio buttons of the frame
#define IDC_RENDER_CURRENT      1041
#define IDC_RENDER_ALL          1042
#define IDC_STATUS_TEXT         3700

extern int g_RenderMode;                        // 0x14d5cd0, 0: off, 1: the current model, 2: all
void RenderHookA(void);                         // 0x411c20 (empty)
void RenderHookB(void);                         // 0x411c20 (empty)
void RenderInit(void);                          // 0x439bb0
void *RenderLoad3di(char *name);                // 0x439b10
void RenderFree3di(void);                       // 0x439b80
void RenderShutdown(void);                      // 0x439ae0
void RenderSetup(void);                         // 0x4122a0
void RenderFreeFont(void *font);                // 0x47ed10
void RenderLoadGrm(const char *name);           // 0x411c20 (empty)
class GTexture;
class GMaterial;
GTexture *Ghw_CreateTexture(const char *name, void *data, int width, int height,
                            int unused, DWORD flags);               // 0x47bb60 (glib.cpp)
GMaterial *Ghw_CreateMaterial(GTexture *t, DWORD blend);            // 0x47bc30 (glib.cpp)
GMaterial *Ghw_CreateMaterial2(GTexture *t, GTexture *t2, int a, int b); // 0x47bcc0 (glib.cpp)
extern "C" void *GFont_New(void);                                  // 0x47dc30 (gfont.cpp)
extern "C" int GFont_Create(void *f, const char *name, int height, DWORD flags); // 0x47ed30
extern "C" int GFont_DrawText(void *f, float x, float y, DWORD color, const unsigned char *text,
                              DWORD flags);                          // 0x47ed50

// The bits of the threshold of a model (the retail code copies them as an
// integer).
#define THRESHOLD_BITS(n) (*(DWORD *)&g_Models[n].threshold)

GMaterial *g_RenderFloorMat1;                   // 0x4de400, the chequered floor
void *g_RenderObj;                              // 0x4de408
void *g_RenderFont;                             // 0x4de40c
GMaterial *g_RenderMat;                         // 0x4de410
char g_Render3diName[256];                      // 0x4de418
GMaterial *g_RenderFloorMat;                    // 0x4de518, the two floors

// The lights of the scene (SCENELIGHTS of texcache.cpp, 0x60 bytes).
struct RLIGHTS {
    int sun;                    // +0x00
    float suncolor[4];          // +0x04
    int light2;                 // +0x14
    float color2[4];            // +0x18
    float ambient[4];           // +0x28
    float sky[4];               // +0x38
    float ground[4];            // +0x48
    float hemi;                 // +0x58
    int nolight;                // +0x5c
};

extern int g_SkyColor[3];                       // 0x4bef1c (oedmain.cpp)
extern int g_GroundColor[3];                    // 0x4bef28 (oedmain.cpp)
extern int g_Dir1Enable;                        // 0x4bef34 (oedmain.cpp)
extern int g_Dir1Color[3];                      // 0x4bef38 (oedmain.cpp)
extern int g_Dir2Enable;                        // 0x4bef44 (oedmain.cpp)
extern int g_Dir2Color[3];                      // 0x4bef48 (oedmain.cpp)
extern "C" void SetEmissive(DWORD color);               // 0x41ac10 (mdtcache.cpp)
extern "C" void SetSceneLightsDev(RLIGHTS *l);          // 0x41bb10 (texcache.cpp)

#pragma optimize("p", on)

// 0x411eb0: the lights of the view from the colours of the light
// dialog: the two directional lights, the sky and the ground.
void SetRenderLights(void)
{
    RLIGHTS l;

    SetEmissive(0x404040);
    memset(&l, 0, sizeof(l));
    l.suncolor[0] = (float)g_Dir1Color[0] * (1.0f / 255.0f);
    l.sun = g_Dir1Enable;
    l.light2 = g_Dir2Enable;
    l.suncolor[1] = (float)g_Dir1Color[1] * (1.0f / 255.0f);
    l.hemi = 0.5f;
    l.suncolor[2] = (float)g_Dir1Color[2] * (1.0f / 255.0f);
    l.color2[0] = (float)g_Dir2Color[0] * (1.0f / 255.0f);
    l.color2[1] = (float)g_Dir2Color[1] * (1.0f / 255.0f);
    l.color2[2] = (float)g_Dir2Color[2] * (1.0f / 255.0f);
    l.sky[0] = (float)g_SkyColor[0] * (1.0f / 255.0f);
    l.sky[1] = (float)g_SkyColor[1] * (1.0f / 255.0f);
    l.sky[2] = (float)g_SkyColor[2] * (1.0f / 255.0f);
    l.ground[0] = (float)g_GroundColor[0] * (1.0f / 255.0f);
    l.ground[1] = (float)g_GroundColor[1] * (1.0f / 255.0f);
    l.ground[2] = (float)g_GroundColor[2] * (1.0f / 255.0f);
    SetSceneLightsDev(&l);
}

#pragma optimize("", on)

// A level of detail of the model of the view (the 3D code of the game).
struct RLOD {
    char unknown00[0x10];
    int nparts;                 // +0x10
    char unknown14[0x50 - 0x14];
    DWORD flags;                // +0x50, 1: skinned
};

extern "C" void DrawModels(int a, int b);       // 0x41c6c0 (mdtcache.cpp)
extern "C" void DrawModels2(int a, int b);      // 0x41d380 (mdtcache.cpp)
void FlushDraws(void);                          // 0x41d370 (mdtcache.cpp)

MATRIX g_RenderMats[64];                        // 0x4de5a0, the matrices of the parts

// 0x412020: draws the level of detail lod with the matrix m for each
// part. In the objects mode, the parts of the objects that are not shown
// get no matrix (the last element 0).
void DrawModelLod(void *lod, MATRIX *m)
{
    RLOD *l = (RLOD *)lod;
    int i;

    for (i = 0; i < l->nparts + 1; i++)
        g_RenderMats[i] = *m;
    if (l->flags & 1) {
        DrawModels2((int)l, (int)g_RenderMats);
        FlushDraws();
        return;
    }
    for (i = 0; i < l->nparts; i++) {
        if (!g_LayerMode && !g_LayerVisible[0][i])
            g_RenderMats[i].m[15] = 0;
    }
    DrawModels((int)l, (int)g_RenderMats);
    FlushDraws();
}

// 0x4120c0: draws text at x, y in the font of the view, with a shadow.
void RenderText(int x, int y, const char *text)
{
    if (g_RenderFont) {
        GFont_DrawText(g_RenderFont, (float)x + 1.0f, (float)y + 1.0f, 0xff000000,
                   (const unsigned char *)text, 0);
        GFont_DrawText(g_RenderFont, (float)x, (float)y, 0xff7f7f00, (const unsigned char *)text, 0);
    }
}

// 0x412140: as RenderText, with the flag 2 of the font (aligned to the
// right).
void RenderTextRight(int x, int y, const char *text)
{
    if (g_RenderFont) {
        GFont_DrawText(g_RenderFont, (float)x + 1.0f, (float)y + 1.0f, 0xff000000,
                   (const unsigned char *)text, 2);
        GFont_DrawText(g_RenderFont, (float)x, (float)y, 0xff7f7f00, (const unsigned char *)text, 2);
    }
}

// 0x4121c0: one pass of a 3x3 filter on the square map src
// ((mask + 1) * (mask + 1), the rows 1 << shift apart) to dst. The map
// wraps at the edges.
void SmoothNoise(DWORD *dst, DWORD *src, unsigned mask, int shift)
{
    unsigned x, y, y0, yp, ym;
    int a, b, c;
    int n = 0;

    for (y = 0; y <= mask; y++) {
        y0 = y & mask;
        ym = (y - 1) & mask;
        yp = (y + 1) & mask;
        for (x = 0; x <= mask; x++) {
            a = ((x - 1) & mask) << shift;
            b = (x & mask) << shift;
            c = ((x + 1) & mask) << shift;
            dst[n++] = ((src[yp + a] + src[a + ym] + src[yp + c] + src[c + ym]) * 3
                        + (src[a + y0] + src[y0 + b] + src[yp + b] + src[b + ym] + src[y0 + c]) * 4) >> 5;
        }
    }
}

#define NOISE(x, y) ((int)noise[((x) & 0x1ff) * 512 + ((y) & 0x1ff)] - 0x200)

// 0x4122a0: makes the font and the materials of the view: the
// chequered floor and the floor of noise (five octaves of a smoothed
// random map).
void RenderSetup(void)
{
    DWORD *pic, *rnd, *noise;
    GTexture *floor, *floor2;
    int x, y, v, n;

    g_RenderFont = GFont_New();
    GFont_Create(g_RenderFont, "Arial", 16, 0);
    g_RenderMat = Ghw_CreateMaterial(0, 0x600);
    pic = (DWORD *)malloc(0x40000);
    n = 0;
    for (y = 0; y < 256; y++) {
        for (x = 0; x < 256; x++)
            pic[n++] = ((x ^ y) & 8) ? 0x08908078 : 0x80485060;
    }
    floor = Ghw_CreateTexture("cadwin_floor", pic, 256, 256, 0, 3);
    rnd = (DWORD *)malloc(0x100000);
    noise = (DWORD *)malloc(0x100000);
    n = 0;
    for (y = 0; y < 512; y++) {
        for (x = 0; x < 512; x++)
            rnd[n++] = rand() & 0x3ff;
    }
    SmoothNoise(noise, rnd, 0x1ff, 9);
    SmoothNoise(rnd, noise, 0x1ff, 9);
    SmoothNoise(noise, rnd, 0x1ff, 9);
    SmoothNoise(rnd, noise, 0x1ff, 9);
    SmoothNoise(noise, rnd, 0x1ff, 9);
    SmoothNoise(rnd, noise, 0x1ff, 9);
    SmoothNoise(noise, rnd, 0x1ff, 9);
    SmoothNoise(rnd, noise, 0x1ff, 9);
    SmoothNoise(noise, rnd, 0x1ff, 9);
    n = 0;
    for (y = 0; y < 256; y++) {
        for (x = 0; x < 256; x++) {
            v = 0x140 - ((abs(NOISE(x, y)) >> 1) + abs(NOISE(x / 2, y / 2)) + (abs(NOISE(x * 2, y * 2)) >> 2)
                         + (abs(NOISE(x * 4, y * 4)) >> 3) + (abs(NOISE(x * 8, y * 8)) >> 4)) * 3;
            if (v > 0xf0)
                v = 0xf0;
            else if (v < 0x60)
                v = 0x60;
            v = 0xff - v;
            pic[n++] = ((v >> 5) + 0xf8) * 0x10101 + (v << 24);
        }
    }
    floor2 = Ghw_CreateTexture("cadwin_floor2", pic, 256, 256, 1, 0x100000);
    g_RenderFloorMat = Ghw_CreateMaterial2(floor, floor2, 0x65b, 0);
    g_RenderFloorMat1 = Ghw_CreateMaterial(floor, 0x608);
    free(noise);
    free(rnd);
    free(pic);
    RenderHookA();
    RenderLoadGrm("C:\\Nc\\Grimace\\Delta01.grm");
}

// 0x412650
void RenderFreeHooks(void)
{
    RenderHookA();
    RenderHookB();
}

// 0x412660: writes temprend.3di (mode 1: the four models; mode 2: the
// current model first, without its threshold; mode 3: the file that is
// there) and loads it.
BOOL RenderTemp(int mode)
{
    DWORD t;
    HWND hDlg;
    BOOL ok;

    if (mode != 3) {
        if (mode == 1) {
            ok = Export3di("temprend.3di", &g_Models[0], &g_Models[1], &g_Models[2], &g_Models[3], 16);
        } else {
            switch (g_CurModel) {
            case 0:
                t = THRESHOLD_BITS(0);
                THRESHOLD_BITS(0) = 0;
                ok = Export3di("temprend.3di", &g_Models[0], &g_Models[1], &g_Models[2], &g_Models[3], 16);
                THRESHOLD_BITS(0) = t;
                break;
            case 1:
                t = THRESHOLD_BITS(1);
                THRESHOLD_BITS(1) = 0;
                ok = Export3di("temprend.3di", &g_Models[1], &g_Models[2], &g_Models[3], &g_Models[0], 16);
                THRESHOLD_BITS(1) = t;
                break;
            case 2:
                t = THRESHOLD_BITS(2);
                THRESHOLD_BITS(2) = 0;
                ok = Export3di("temprend.3di", &g_Models[2], &g_Models[3], &g_Models[0], &g_Models[1], 16);
                THRESHOLD_BITS(2) = t;
                break;
            case 3:
                t = THRESHOLD_BITS(3);
                THRESHOLD_BITS(3) = 0;
                ok = Export3di("temprend.3di", &g_Models[3], &g_Models[0], &g_Models[1], &g_Models[2], 16);
                THRESHOLD_BITS(3) = t;
                break;
            default:
                goto load;
            }
        }
        if (!ok) {
            MessageBox(g_hFrameWnd, "Unable to save temprend.3di", NULL, MB_OK);
            return FALSE;
        }
    }
load:
    hDlg = CreateDialogParam(g_hInstance, "StatusDialog", g_hFrameWnd, StatusDlgProc, 0);
    SetDlgItemText(hDlg, IDC_STATUS_TEXT, "Loading binary model temprend.3di");
    RenderInit();
    g_RenderObj = RenderLoad3di("temprend");
    if (!g_RenderObj) {
        DestroyWindow(hDlg);
        MessageBox(g_hFrameWnd, "Unable to load temprend.3di", NULL, MB_OK);
        return FALSE;
    }
    RenderSetup();
    DestroyWindow(hDlg);
    return TRUE;
}

// 0x412830: asks for a .3di file and renders it.
BOOL RenderOpen3di(HWND hwnd)
{
    Ask3diDlg(hwnd, g_Render3diName);
    RenderInit();
    g_RenderObj = RenderLoad3di(g_Render3diName);
    if (!g_RenderObj) {
        MessageBox(g_hFrameWnd, "Unable to load 3di", NULL, MB_OK);
        return FALSE;
    }
    RenderSetup();
    return TRUE;
}

// 0x412880
void RenderStop(void)
{
    if (g_RenderMode) {
        if (g_RenderFont) {
            RenderFreeFont(g_RenderFont);
            g_RenderFont = NULL;
        }
        RenderFreeHooks();
        RenderFree3di();
        RenderShutdown();
        g_RenderMode = 0;
    }
}

// 0x4128c0: loads the rendered view again (after a change of the model).
void RenderRestart(void)
{
    if (!g_RenderMode)
        return;
    g_RenderMode = 0;
    RenderStop();
    if (IsDlgButtonChecked(g_hFrameWnd, IDC_RENDER_CURRENT)) {
        g_RenderMode = RenderTemp(2);
    } else if (IsDlgButtonChecked(g_hFrameWnd, IDC_RENDER_ALL)) {
        g_RenderMode = RenderTemp(1);
        if (g_RenderMode) {
            g_RenderMode = 2;
            return;
        }
        goto off;
    }
    if (g_RenderMode)
        return;
off:
    CheckRadioButton(g_hFrameWnd, IDC_RENDER_CURRENT, IDC_RENDER_OFF, IDC_RENDER_OFF);
    InvalidateRect(g_hViewWnd, NULL, TRUE);
}
