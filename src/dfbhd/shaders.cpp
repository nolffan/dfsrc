// shaders.cpp -- the pixel and vertex shaders of the world and of the
// effects (ps.1.1, dp4), the targets that they draw into, the caps of the
// device that decide them, and the third-person view.
// Reconstructed for dfsrc from dfbhd.exe (0x52a8d0..0x52ced0).

#include <string.h>
#include <string>
#include "render.h"
#include "game.h"

extern "C" {
void MakeDropTables(void);                                   // 0x4cce30 (weapon.cpp)
int Unknown488d90(void);                                     // 0x488d90 (package P5)
int Unknown488dc0(void);                                     // 0x488dc0
int Unknown488df0(void);                                     // 0x488df0
}

extern OBJECT *g_Player;                                     // 0x96c290
extern int g_9f2128;                                         // 0x9f2128
extern int g_7f2dd0;                                         // 0x7f2dd0
extern int g_WaterLevel;                                     // 0xb63374

#define PLAYERDCB(obj) (*(OBJECT **)((char *)(obj) + 0xdc))
#define OBJFLAGS100(obj) (*(int *)((char *)(obj) + 0x100))

GVertexBuffer g_ShaderVB;                                    // 0xe07278
int g_ShaderVersion;                                         // 0x64f714
GTarget *g_ShaderTarget[3];                                  // 0xe04980
int g_TargetWidth;                                           // 0xe0498c
int g_TargetHeight;                                          // 0xe04990
int g_SquareTargets;                                         // 0xe049c8
float g_TargetAspect;                                        // 0xe04960
GMaterial *g_ShaderMat;                                      // 0xe049c4

extern VIEWPORT g_Viewport;                                  // 0x9f72c0

// 0x52a900
int GetShaderVersion(void)
{
    return g_ShaderVersion;
}

// 0x52a910: the size of the targets: 512 x 512 when the device can make
// textures that are not square, else 512 x 256.
void InitShaderCaps(void)
{
    GHWCAPS caps;

    Ghw_GetDeviceCaps(&caps);
    if ((g_SquareTargets = *(int *)((char *)&caps + 0x50)) != 0) {
        g_TargetWidth = g_TargetHeight = 0x200;
        MakeDropTables();
    } else {
        g_TargetWidth = 0x200;
        g_TargetHeight = 0x100;
        MakeDropTables();
    }
}

// 0x52a970
void FreeShaderTargets(void)
{
    g_ShaderVB.Free();
    if (g_ShaderTarget[0]) {
        GTarget_Delete(g_ShaderTarget[0]);
        g_ShaderTarget[0] = 0;
    }
    if (g_ShaderTarget[1]) {
        GTarget_Delete(g_ShaderTarget[1]);
        g_ShaderTarget[1] = 0;
    }
    if (g_ShaderTarget[2]) {
        GTarget_Delete(g_ShaderTarget[2]);
        g_ShaderTarget[2] = 0;
    }
}

// 0x52afd0: the targets of the effects: the screen, half of it and a
// small one.
void CreateShaderTargets(void)
{
    g_TargetAspect = (float)g_TargetWidth / g_TargetHeight;
    g_ShaderTarget[0] = GTarget_New(g_TargetWidth, g_TargetHeight);
    // 0x5b2560 is GMaterial::SetMode, which the link folded with the
    // same method of the targets.
    ((GMaterial *)g_ShaderTarget[0])->SetMode(1);
    g_ShaderTarget[1] = GTarget_New(g_TargetWidth >> 1, g_TargetHeight >> 1);
    g_ShaderTarget[2] = GTarget_New(0x40, 0x10);
    if (g_SquareTargets)
        g_ShaderVB.Init(0x444, 0x34, 100);
}

// 0x52b050: draws the material of the effect over the view.
void DrawShaderRect(void)
{
    float uv[4];
    float pos[4];

    Ghw_GetDevice();
    uv[0] = 0;
    uv[1] = 0;
    uv[2] = 1.0f;
    uv[3] = 1.0f;
    pos[0] = (float)((int *)&g_Viewport)[2];
    pos[1] = (float)((int *)&g_Viewport)[3];
    pos[2] = (float)((int *)&g_Viewport)[4];
    pos[3] = (float)((int *)&g_Viewport)[5];
    Ghw_SetZ(0.5f);
    Ghw_SelectMaterial(g_ShaderMat, 0x300000);
    Ghw_DrawRect(uv, pos);
}

// 0x52ce00: not 0 when the view of the player is from behind him.
int IsThirdPerson(void)
{
    int third = 1;

    if (!g_Player)
        return 0;
    if (!PLAYERDCB(g_Player))
        return 0;
    if (!PLAYERDCB(g_Player)->info)
        return 0;
    if (Unknown488df0())
        return 0;
    if ((g_Player->flags & 0x2004) || (!g_9f2128 && g_7f2dd0)
        || ((OBJFLAGS100(g_Player) & 0x180000) && !Unknown488dc0())
        || (!Unknown488d90() && !Unknown488dc0()))
        third = 0;
    if (!Unknown488dc0() && (g_Player->flags & 0x20000) && g_Player->pos.z < g_WaterLevel - 0x7333)
        third = 0;
    return third;
}
