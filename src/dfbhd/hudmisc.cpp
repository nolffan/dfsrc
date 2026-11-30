// hudmisc.cpp -- the HUD, the second part: the lines and triangles that
// the HUD draws, the switches of the HUD items, the malfunctions
// (Hud_Malfunction), the client texts (strcli*), the MFD picture
// (MFD1.PCX) and the take-over messages. Reconstructed for dfsrc from
// dfbhd.exe (0x506730..0x50b970). The name of the file is ours.

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "object.h"
#include "render1.h"
#include "hud.h"

// The initialisers 0x506730 and 0x506740 are only `ret`: two globals of
// classes with empty constructors (not known yet).
struct HUDMISCUNKNOWN {
    int unknown00;
    HUDMISCUNKNOWN() {}
};
HUDMISCUNKNOWN g_HudMiscUnknown1;                            // (0x506730)
HUDMISCUNKNOWN g_HudMiscUnknown2;                            // (0x506740)

extern int g_HudItemOn[23];                                  // 0xbf6ddc (hud.cpp)
extern GMaterial *g_MfdMat;                                  // 0xbf57bc (hud.cpp)
extern "C" int g_FileSource;                                 // 0xf65694 (the C library)
extern unsigned char g_HudItemMask[23];                      // 0xbf6e38 (hud.cpp)

// The vertices of the HUD (GVERTEX, without its destructor: a global
// GVERTEX array would get a destructor at exit).
struct HUDVERT {
    float x, y, z, rhw;
    DWORD diffuse;
    DWORD specular;
    float u0, v0;
    float u1, v1;
};
HUDVERT g_HudTris[0x100];                                    // 0xbeb058
HUDVERT g_HudLines[0x100];                                   // 0xbf07b0
unsigned g_NumHudLines;                                      // 0xbf6efc
unsigned g_NumHudTris;                                       // 0xbf6f00
int g_HudValue[23];                                          // 0xbf6e50

// 0x506750
void FlushHudPrims(void)
{
    if (!g_NumHudLines && !g_NumHudTris)
        return;
    Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x500000);
    if (g_NumHudTris)
        Ghw_DrawPrimitive(D3DPT_TRIANGLELIST, (GVERTEX *)g_HudTris, g_NumHudTris);
    if (g_NumHudLines)
        Ghw_DrawPrimitive(D3DPT_LINELIST, (GVERTEX *)g_HudLines, g_NumHudLines);
    g_NumHudLines = 0;
    g_NumHudTris = 0;
}

// 0x50a990
void SetHudValue(int i, int v)
{
    int j;

    g_HudValue[i] = v;
    for (j = 0; j < 23; j++)
        g_HudItemOn[j] = g_HudItemMask[j] & 1;
}

// 0x50ae50: the items of the HUD for the game type (a bit of their masks).
void SetHudItems(int bit)
{
    int i;

    for (i = 0; i < 23; i++)
        g_HudItemOn[i] = (g_HudItemMask[i] & (1 << bit)) != 0;
}

// 0x507c50: the letters of the grid square of x (50 m squares: A..Z,
// then AA..ZZ; negative x counts down from ZZ).
void GridLetters(int x, char *buf)
{
    int k = -1;
    int n = x / 3276800;

    if (n == 0 && x < 0) {
        n = 675;
        k = 0;
    } else if (n < 0) {
        n += 675;
        k = 0;
    } else if (n >= 676) {
        n %= 676;
    }
    if (n >= 0 && n < 26)
        sprintf(buf, "%c", n + 'A');
    if (n >= 26)
        sprintf(buf, "%c%c", n / 26 + 'A' + k, n % 26 + 'A');
}

// A hit on the player that the HUD shows (0x18 bytes, 128 at 0xbf5d20).
struct HUDHIT {
    int kind;                                   // +0x00
    VECTOR pos;                                 // +0x04
    int time;                                   // +0x10, frames to show
    int arg;                                    // +0x14
};
extern int g_Unknownbeaf48;                                  // 0xbeaf48 (hud.cpp): short[4], the four sides
extern int g_Unknownbf5d20[0x300];                           // 0xbf5d20 (hud.cpp): HUDHIT[128]
extern unsigned int g_GameFlags;                             // 0x9fb17c
extern OBJECT *g_Player;                                     // 0x96c290

// 0x50afb0: a hit from the point pos: its side (of four, from the angle of
// the player) and a free entry of the hits.
void AddHudHit(int kind, VECTOR *pos, int arg)
{
    HUDHIT *h;
    int dir, i;

    if (g_GameFlags & 1)
        return;
    dir = (int)(atan2((double)(pos->x - g_Player->place.pos.x), (double)(g_Player->place.pos.y - pos->y)) * 683565275.5764316);
    ((short *)&g_Unknownbeaf48)[(unsigned int)(dir - g_Player->place.angle.x - 0x1fffffe0) >> 30] = 0x1f;
    h = (HUDHIT *)g_Unknownbf5d20;
    for (i = 0; i < 128; i++, h++) {
        if (!h->time) {
            h->pos = *pos;
            h->kind = kind;
            h->time = 0x3e;
            h->arg = arg;
            return;
        }
    }
}

// 0x50ae90: the texture of the MFD screens (MFD1.PCX). A retail bug:
// when its sides are not powers of 2, the picture is not freed and the
// file source is not restored.
void LoadMfdTexture(void)
{
    int source = g_FileSource;
    IMAGEFILE pic;
    GTexture *tex;

    g_FileSource = 1;
    InitImage(&pic);
    if (LoadPicture(&pic, "MFD1.PCX")) {
        g_FileSource = source;
        return;
    }
    tex = Ghw_CreateTexture("MFD1.PCX", pic.data, pic.width, pic.height, 0, 0x40000);
    if (pic.width == (pic.width & ~(pic.width - 1)) && pic.height == (pic.height & ~(pic.height - 1))) {
        FreeImage(&pic);
        g_FileSource = source;
        g_MfdMat = Ghw_CreateMaterial(tex, 0x400450);
    }
}

int g_NumHudTargets;                                         // 0xbea81c

// 0x50af40: the target, or its new position. Retail bug: a new target goes
// to [count + 1], but the search looks at [0..count - 1] (docs/RETAIL_BUGS.md).
void AddHudTarget(OBJECT *obj)
{
    HUDTARGET *t;
    int i;

    if (g_NumHudTargets) {
        t = g_HudTargets;
        for (i = 0; i < g_NumHudTargets; t++, i++) {
            if (t->obj == obj) {
                t->pos = obj->pos;
                return;
            }
        }
    }
    if (g_NumHudTargets != 64) {
        t = &g_HudTargets[++g_NumHudTargets];
        t->obj = obj;
        t->pos = obj->pos;
    }
}
