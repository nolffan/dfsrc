// logfile.cpp -- the health state of an object for the HUD, and the save
// and load of the state of the HUD in a save file (ReadFile, WriteFile).
// Reconstructed for dfsrc from dfbhd.exe (0x50b970..0x50c000). The name
// of the file is from the first map; its boundaries are not proven.

#include <windows.h>
#include <stdio.h>
#include "object.h"
#include "render1.h"
#include "hud.h"
#include "render.h"
#include "session.h"
#include "player.h"

extern int g_HudOn;                                          // 0xbf6b50 (hud.cpp)

extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (main.cpp)
extern void *g_ClientStats2;                                 // 0x7c7280 (client.cpp)
#define g_PlayerRefs (*(HUDPLAYERREF **)&g_ClientStats2)
extern int g_ClientStats2Count;                              // 0x7c7284 (client.cpp)
#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern "C" char g_Camera[];                                  // 0x715930 (render.cpp)
#define g_ViewMatrix (*(MATRIX *)(g_Camera + 0xbc))          // 0x7159ec
extern int g_Unknown9fb3f8;                                  // 0x9fb3f8 (gameloop.cpp)
extern DWORD g_StanceColors[3];                              // 0xbf6ca8 (hudmisc.cpp)
extern int g_TeamColor;                                      // 0x9f366c
extern int g_Unknown9f3680;                                  // 0x9f3680
extern int g_Unknown9f36c8;                                  // 0x9f36c8: 1: names, 2: marks
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8 (neticon.cpp)
#define g_Time7c72d0 (*(unsigned int *)((char *)&g_Clock + 0x18)) // 0x7c72d0

extern "C" {
int GetEyePlace(VECTOR *out, OBJECT *obj);                   // 0x4416a0 (dlgitems.cpp)
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160 (fixmath.cpp)
int MaxHealth(OBJECT *obj);                                  // 0x441b90 (dlgitems.cpp)
int HasCharAttr(char id, int bit);                           // 0x418ec0 (chardefs.cpp)
int WeaponMode1(void);                                       // 0x488d90 (player.cpp)
}
void DrawFrameBox(float x1, float y1, float x2, float y2, int width, unsigned char alpha); // 0x50b780 (hudmisc.cpp)

// The length of a vector (fild, fsqrt, fistp in the FPU; script.h's Length3).
inline int HudLength3(int x, int y, int z)
{
    __asm {
        fild x
        fmul st, st(0)
        fild y
        fmul st, st(0)
        fild z
        fmul st, st(0)
        faddp st(1), st
        faddp st(1), st
        fsqrt
        fistp x
    }
    return x;
}

// 0x50b970 (near: the induction of the list and the copies of the point):
// the names (or the marks) of the other players of a network game
// over their heads, in the colour of their side and health; far players fade.
void DrawPlayerNames(void)
{
    char text[64];
    VECTOR v;
    HUDPLAYERREF *ref;
    HUDPLAYER *pl;
    OBJECT *obj;
    int i, h, dist, ratio, max, special, team, c, t;
    DWORD color, c2;
    char state;

    h = FontHeight(0x30, &g_GameFonts[0]);
    if (g_GameFlags & 0x400)
        return;
    if (!g_ClientStats2Count)
        return;
    if (!g_PlayerRefs)
        return;
    ref = g_PlayerRefs;
    for (i = 0; i < g_ClientStats2Count; i++, ref++) {
        pl = ref->player;
        if (!pl || !pl->used)
            continue;
        obj = pl->obj;
        if (!obj || obj == g_PlayerState.player)
            continue;
        if (obj->flags & 2)
            continue;
        if (!obj->def)
            continue;
        GetEyePlace(&v, obj);
        v.z += 0x8000;
        dist = HudLength3(v.x - g_CamPlace.pos.x, v.y - g_CamPlace.pos.y, v.z - g_CamPlace.pos.z);
        if (dist <= 0x8000)
            continue;
        TransformPoint(&g_ViewMatrix, &v, &v);
        if (HudProject(&v))
            continue;
        max = MaxHealth(obj);
        if (!max)
            max = 1;
        ratio = FixedDiv(obj->health, max);
        special = HasCharAttr(*((unsigned char *)obj + 0x244), 8);
        team = obj->flags & 4;
        if (ratio > 0xc000)
            state = 2;
        else
            state = ratio > 0x6fff;
        if (obj->side != g_PlayerState.player->side) {
            if (!g_Unknown9fb3f8)
                continue;
            color = 0xff00ff;
        } else if (state == 2)
            color = g_StanceColors[0];
        else if (state == 1)
            color = g_StanceColors[1];
        else if (team) {
            if (pl->score) {
                c = g_TeamColor;
                if (pl->flash) {
                    c2 = c;
                    t = (g_Time7c72d0 - 8) & 0x3f;
                    if (t > 32)
                        t = 63 - t;
                    ((unsigned char *)&c2)[2] = ((unsigned char *)&c)[2] + (((255 - ((unsigned char *)&c)[2]) * t) >> 5);
                    ((unsigned char *)&c2)[1] += ((255 - ((unsigned char *)&c2)[1]) * t) >> 5;
                    ((unsigned char *)&c2)[0] += ((255 - ((unsigned char *)&c2)[0]) * t) >> 5;
                    color = c2;
                } else
                    color = c;
            } else
                color = g_Unknown9f3680;
        } else
            color = g_StanceColors[2];
        v.y -= h;
        if (IsThirdPerson() && WeaponMode1())
            color |= 0xff000000;
        else {
            int a = ((dist >> 16) - 40) * 192 / 460;
            if (a < 0)
                a = 0;
            else if (a > 192)
                a = 192;
            color = (color & 0xffffff) - ((a + 1) << 24);
        }
        if (g_Unknown9f36c8 == 1 && pl->name[0]) {
            if (team && pl->score)
                sprintf(text, "%s: %ld", pl->name, pl->score);
            else
                sprintf(text, "%s", pl->name);
            DrawFontText2A(&g_GameFonts[0], v.x, v.y, text, color, 0x101);
            if (special) {
                v.x -= (TextWidth(text, &g_GameFonts[0]) >> 1) + h;
                DrawFrameBox((float)v.x - 0.5f, (float)v.y - 0.5f, (float)(v.x + h) - 0.5f,
                             (float)(v.y + h) - 0.5f, 0, (int)color >> 24);
            }
        } else if (g_Unknown9f36c8 == 2 || !pl->name[0]) {
            DrawViewLineD(&g_Viewport, v.x, v.y, v.x, v.y + h, color, (int)color >> 24);
            if (special) {
                float hf = (float)h * 0.5f;
                float fy = (float)v.y;
                float fx = (float)v.x;
                DrawFrameBox(fx - hf, fy - hf, fx + hf, fy + hf, 0, (int)color >> 24);
            }
            if (team && pl->score) {
                sprintf(text, "%ld", pl->score);
                DrawFontText2A(&g_GameFonts[0], v.x, v.y - h, text, color, 1);
            }
        }
    }
}

// 0x50be60: 2: above 3/4 of the maximum health, 1: above 7/16, 0: below.
char HealthState(OBJECT *obj)
{
    int max, health, ratio;

    if (!obj)
        return 2;
    if (!obj->def)
        return 2;
    max = obj->def->maxhealth;
    if (!max)
        max = 1;
    health = obj->health;
    ratio = FixedDiv(health, max);
    if (ratio > 0xc000)
        return 2;
    if (ratio > 0x6fff)
        return 1;
    return 0;
}

// 0x50bed0: the health of the state (HealthState) of an object.
int HealthLevel(OBJECT *obj, char state)
{
    if (!obj)
        return 1;
    if (!obj->def)
        return 1;
    if (state == 2)
        return obj->def->maxhealth;
    if (state == 1)
        return FixedMul(obj->def->maxhealth, 0xc000);
    return FixedMul(obj->def->maxhealth, 0x6fff);
}

// 0x50bf40
int LoadHudState(void *file, SAVEDIR *dir)
{
    int size = dir->hud.count * dir->hud.size;
    int data[4];
    DWORD n;

    SetFilePointer(file, dir->hud.offset, 0, FILE_BEGIN);
    ReadFile(file, data, size, &n, 0);
    if (n != (DWORD)size)
        return 0;
    g_HudOn = data[0];
    return 1;
}

// 0x50bfa0
int SaveHudState(void *file, SAVEDIR *dir)
{
    int data[4];
    DWORD n;

    data[0] = g_HudOn;
    dir->hud.offset = SetFilePointer(file, 0, 0, FILE_CURRENT);
    dir->hud.count = 1;
    dir->hud.size = 0x10;
    WriteFile(file, data, 0x10, &n, 0);
    return n == 0x10;
}
