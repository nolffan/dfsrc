// hudmisc.cpp -- the HUD, the second part: the lines and triangles that
// the HUD draws, the switches of the HUD items, the malfunctions
// (Hud_Malfunction), the client texts (strcli*), the MFD picture
// (MFD1.PCX) and the take-over messages. Reconstructed for dfsrc from
// dfbhd.exe (0x506730..0x50b970). The name of the file is ours.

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
