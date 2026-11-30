// hud.cpp -- the HUD: its positions (hudpos.def) and effects (hudfx.def),
// its textures (compring.tga, ...), the MFD pages, the scope, the mission
// text, the target camera. Reconstructed for dfsrc from dfbhd.exe
// (0x5009c0..0x506730). The name of the file is ours.

#include <string.h>
#include "render1.h"
#include "hud.h"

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
