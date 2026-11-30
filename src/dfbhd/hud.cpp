// hud.cpp -- the HUD: its positions (hudpos.def) and effects (hudfx.def),
// its textures (compring.tga, ...), the MFD pages, the scope, the mission
// text, the target camera. Reconstructed for dfsrc from dfbhd.exe
// (0x5009c0..0x506730). The name of the file is ours.

#include <stdio.h>
#include <string.h>
#include "render1.h"
#include "hud.h"
#include "object.h"

extern "C" {
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750 (fixmath.cpp)
USERPOINT *FindUserPoint(MODEL *model, char *name);          // 0x518ab0
void VecToD3D(D3DVECTOR *out, VECTOR *v);                    // 0x55d5d0 (fixmath.cpp)
}
extern OBJECT *g_Player;                                     // 0x96c290

// The initialisers 0x5009c0..0x5009f0 are only `ret`: four globals of
// classes with empty constructors (not known yet).
struct HUDUNKNOWN {
    int unknown00;
    HUDUNKNOWN() {}
};
HUDUNKNOWN g_HudUnknown1;                                    // (0x5009c0)
HUDUNKNOWN g_HudUnknown2;                                    // (0x5009d0)
HUDUNKNOWN g_HudUnknown3;                                    // (0x5009e0)
HUDUNKNOWN g_HudUnknown4;                                    // (0x5009f0)

extern int g_Unknown9f2124;                                  // 0x9f2124, a bit number

int g_HudOn;                                                 // 0xbf6b50
HUDTARGET g_HudTargets[64];                                  // 0xbeab48
int g_Unknownbeaf48;                                         // 0xbeaf48
int g_Unknownbeaf4c;                                         // 0xbeaf4c
int g_Unknownbf5d20[0x300];                                  // 0xbf5d20
int g_HudItemOn[23];                                         // 0xbf6ddc
unsigned char g_HudItemMask[23];                             // 0xbf6e38
int g_Unknownbf6eec;                                         // 0xbf6eec
int g_Unknownbf6ef0;                                         // 0xbf6ef0
int g_Unknownbf6ea0;                                         // 0xbf6ea0
int g_Unknownbf6e90;                                         // 0xbf6e90
int g_Unknownbf6eb0;                                         // 0xbf6eb0

// 0x500f70
void SetHudOn(int on)
{
    g_HudOn = on;
}

// 0x500f80
int HudOn(void)
{
    return g_HudOn;
}

// 0x500f90. near: retail clears count and pos with the zero register of
// the memsets (eax), ours with edi.
void ResetHud(void)
{
    int i;

    memset(g_HudTargets, 0, sizeof(g_HudTargets));
    memset(g_Unknownbf5d20, 0, sizeof(g_Unknownbf5d20));
    g_Unknownbeaf48 = 0;
    g_Unknownbeaf4c = 0;
    for (i = 0; i < 23; i++)
        g_HudItemOn[i] = (g_HudItemMask[i] & (1 << g_Unknown9f2124)) != 0;
    g_Unknownbf6eec = 0;
    g_Unknownbf6ef0 = 0;
    g_Unknownbf6ea0 = 0;
    g_Unknownbf6e90 = 0;
    g_Unknownbf6eb0 = 0;
    g_HudOn = 1;
}

GImage *g_HudImage1;                                         // 0xbeb050
GImage *g_HudImage2;                                         // 0xbf5d10
GAMEFONT g_HudFont;                                          // 0xbf6dd0
GMaterial *g_MfdMat;                                         // 0xbf57bc

// 0x501550
void FreeHudImages(void)
{
    if (g_HudImage1) {
        GImage_Delete(g_HudImage1);
        g_HudImage1 = 0;
    }
    if (g_HudImage2) {
        GImage_Delete(g_HudImage2);
        g_HudImage2 = 0;
    }
    if (g_HudFont.font)
        FreeFont(&g_HudFont);
}

int g_Unknownbf6b28[8];                                      // 0xbf6b28
int g_Unknownbf6b24;                                         // 0xbf6b24
int g_Unknownbf6b48;                                         // 0xbf6b48
int g_Unknownbf6b4c;                                         // 0xbf6b4c
int g_Unknownbf6b54;                                         // 0xbf6b54
int g_Unknownbf6b60;                                         // 0xbf6b60
int g_Unknownbf6b6c;                                         // 0xbf6b6c

// A corner of an MFD screen of the cockpit (0x24 bytes).
struct MFDVERTEX {
    D3DVECTOR pos;                              // +0x00
    DWORD color;                                // +0x0c
    DWORD specular;                             // +0x10
    float u;                                    // +0x14
    float v;                                    // +0x18
    char unknown1c[0x24 - 0x1c];
};
MFDVERTEX g_MfdVerts[4][4];                                  // 0xbea828
extern DWORD g_MfdColors[4];                                 // 0x64b5e8

// 0x5015a0: the corners of the four MFD screens, from the user points
// MFD_<screen>_<corner> of the model of the player. The v of the screens
// 2 and 3 keeps the values of screen 1. near: retail keeps i in a stack
// slot and indexes the colours by it; ours makes i a pointer into the
// colours.
void InitMfdVerts(void)
{
    MODEL *model;
    VECTOR *pt;
    float v0, v1;
    int i, j;
    D3DVECTOR p;
    char name[32];

    if (!g_Player || !g_Player->def)
        return;
    model = *(MODEL **)((char *)g_Player->def + 0x100);
    if (!model)
        return;
    for (i = 0; i < 4; i++) {
        if (i == 0 || i == 1) {
            v0 = 0.09375f;
            v1 = 0.90625f;
        }
        for (j = 0; j < 4; j++) {
            p.x = 0;
            p.y = 0;
            p.z = 0;
            sprintf(name, "MFD_%1ld_%1ld", i + 1, j + 1);
            pt = (VECTOR *)FindUserPoint(model, name);
            if (pt)
                VecToD3D(&p, pt);
            g_MfdVerts[i][j].pos = p;
            g_MfdVerts[i][j].color = g_MfdColors[i];
            g_MfdVerts[i][j].specular = 0xff000000;
            g_MfdVerts[i][j].u = (j == 1 || j == 2) ? 1.0f : 0.0f;
            g_MfdVerts[i][j].v = (j == 2 || j == 3) ? v1 : v0;
        }
    }
}

// 0x5016d0
void ResetHudState(void)
{
    memset(g_Unknownbf6b28, 0, sizeof(g_Unknownbf6b28));
    g_Unknownbf6b24 = 0;
    g_Unknownbf6b48 = 0;
    g_Unknownbf6b4c = 0;
    g_Unknownbf6b54 = 0;
    g_Unknownbf6b60 = 0;
    g_Unknownbf6b6c = 0;
}

int g_HudMode = 3;                                           // 0x64b5f8

// 0x501700: a picture of the HUD (.TGA, else .PCX; with the flag
// 0x200000 the PCX pixels become an alpha mask).
GImage *LoadHudImage(char *name, int format, unsigned long flags)
{
    GImage *img = 0;
    IMAGEFILE pic;
    char path[32];
    int err, i;

    InitImage(&pic);
    strcpy(path, name);
    _strupr(path);
    if (strstr(path, ".TGA")) {
        err = LoadTGA(&pic, name);
    } else {
        err = LoadPicture(&pic, name);
        if (!err && (flags & 0x200000)) {
            for (i = 0; i < pic.width * pic.height; i++)
                ((DWORD *)pic.data)[i] = (((DWORD *)pic.data)[i] << 24) | 0xffffff;
        }
    }
    if (!err) {
        img = GImage_New();
        GImage_CreateFrames(img, pic.data, pic.width, pic.height, pic.width, format, flags);
        GImage_SetName(img, name);
    }
    FreeImage(&pic);
    return img;
}

// 0x501c80: a circle of eight lines around c (in the plane x, y).
int DrawHudCircle(VECTOR *c, int r, int color, int n)
{
    int co, si;
    int total = 0;
    int angle = 0;
    VECTOR b, a;
    int i;

    if (n >= 256)
        return 0;
    SinCos(angle, &si, &co);
    b.x = c->x + FixedMul22(r, co);
    b.y = c->y - FixedMul22(r, si);
    b.z = c->z;
    for (i = 0; i < 8; i++) {
        a = b;
        angle += 0x20000000;
        SinCos(angle, &si, &co);
        b.x = c->x + FixedMul22(r, co);
        b.y = c->y - FixedMul22(r, si);
        b.z = c->z;
        total += DrawHudLine(&a, &b, color, n);
    }
    return total;
}

// 0x501810
void ToggleHudMode(void)
{
    g_HudMode = g_HudMode ? 0 : 3;
}

// 0x501830
void SetHudMode(int mode)
{
    g_HudMode = mode;
}

// 0x502d10. near: retail keeps width in the home slot of name and pops
// the arguments of both calls at once. A texture of the HUD and its size;
// nothing if there is no file.
void LoadHudTex(char *name, HUDTEX *tex)
{
    if (file_ExistsEx(name)) {
        int width, height;
        GMaterial *mat = Ghw_CreateMaterial(LoadHudTexture(name, &width, &height), 0x651);
        if (mat) {
            tex->mat = mat;
            tex->width = width;
            tex->height = height;
        }
    }
}
