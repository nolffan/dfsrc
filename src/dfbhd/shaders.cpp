// shaders.cpp -- the pixel and vertex shaders of the world and of the
// effects (ps.1.1, dp4), the targets that they draw into, the caps of the
// device that decide them, and the third-person view.
// Reconstructed for dfsrc from dfbhd.exe (0x52a8d0..0x52ced0).

#include <string.h>
#include <string>
#include "render.h"
#include "game.h"
#include "render1.h"

extern "C" {
void MakeDropTables(void);                                   // 0x4cce30 (weapon.cpp)
int WeaponMode1(void);                                     // 0x488d90 (package P5)
int Unknown488dc0(void);                                     // 0x488dc0
int Unknown488df0(void);                                     // 0x488df0
int ClampZoom(void);                                         // 0x488260 (waypoint.cpp)
}

extern OBJECT *g_Player;                                     // 0x96c290
extern int g_9f2128;                                         // 0x9f2128
extern int g_7f2dd0;                                         // 0x7f2dd0
extern int g_WaterLevel;                                     // 0xb63374
extern int g_FogType;                                        // 0xb6357c
extern int g_FogDist;                                        // 0xb63584
extern PLACE g_7f2dd8;                                       // 0x7f2dd8, the camera
extern char g_96c4b0;                                        // 0x96c4b0 (g_PlayerState.unknown220)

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
GMaterial *g_ShaderMat2;                                     // 0xe049c0
GMaterial *g_ShaderMat3;                                     // 0xe04978
GMaterial *g_ShaderMat4;                                     // 0xe0497c
DWORD g_PixelShader[4];                                      // 0xe04998..0xe049a4
int g_NoShaderFog;                                           // 0xe049cc
GMaterial *g_GlowMat;                                        // 0xe049b0
GMaterial *g_GlowMat2;                                       // 0xe049b8

// glib.h gives Ghw_SetColor and Ghw_Set83c an int: they take the colour
// by value, as a structure with an inline constructor and an inline copy
// constructor (it is made in the place of the argument: push ecx; mov
// eax,esp; movl $c,(eax)). docs/DFBHD.md, "Open items between packages".
struct GCOLORARG {
    unsigned long color;
    GCOLORARG(unsigned long c) { color = c; }
    GCOLORARG(const GCOLORARG &c) { color = c.color; }
};
extern "C++" void Ghw_SetColor(GCOLORARG color);             // 0x5a9d20
extern "C++" void Ghw_Set83c(GCOLORARG color);               // 0x5a9d30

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

// 0x52aef0
void FreeShaderMaterials(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();

    if (g_ShaderMat) {
        Ghw_DestroyMaterial(g_ShaderMat);
        g_ShaderMat = 0;
    }
    if (g_ShaderMat2) {
        Ghw_DestroyMaterial(g_ShaderMat2);
        g_ShaderMat2 = 0;
    }
    if (g_ShaderMat3) {
        Ghw_DestroyMaterial(g_ShaderMat3);
        g_ShaderMat3 = 0;
    }
    if (g_ShaderMat4) {
        Ghw_DestroyMaterial(g_ShaderMat4);
        g_ShaderMat4 = 0;
    }
    if (g_PixelShader[1]) {
        dev->DeletePixelShader(g_PixelShader[1]);
        g_PixelShader[1] = 0;
    }
    if (g_PixelShader[0]) {
        dev->DeletePixelShader(g_PixelShader[0]);
        g_PixelShader[0] = 0;
    }
    if (g_PixelShader[2]) {
        dev->DeletePixelShader(g_PixelShader[2]);
        g_PixelShader[2] = 0;
    }
    if (g_PixelShader[3]) {
        dev->DeletePixelShader(g_PixelShader[3]);
        g_PixelShader[3] = 0;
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

// 0x52b0d0: the view of the camera, through the zoom of the weapon.
void DrawCameraView(void)
{
    PLACE place;

    if (!g_ShaderVersion) {
        place = g_7f2dd8;
        if (IsThirdPerson() && PLAYERDCB(g_Player))
            place.angle.y -= PLAYERDCB(g_Player)->pos.x;
        DrawWorldView(&place, (int)(1.0f / ClampZoom() * 7864320.0f), g_TargetAspect, 1, 0, 0, 0);
        if (g_SquareTargets)
            DrawShaderGlow();
    }
}

// 0x52b160
void DrawSightView(PLACE *p, int a, int b)
{
    PLACE place = *p;
    DWORD color = g_SquareTargets ? 0 : (!g_NoShaderFog ? 0x80ffffff : 0);

    g_FogDist >>= 1;
    if (g_96c4b0)
        DrawWorldView(&place, 0x140000, g_TargetAspect * 0.75f, 0, b, 0, color);
    else
        DrawWorldView(&place, 0x500000, g_TargetAspect * 0.75f, 0, b, 0, color);
    g_FogDist <<= 1;
    SetGameFog(0.5f, g_FogDist * (1.0f / 65536.0f), g_FogType);
    if (g_SquareTargets)
        DrawShaderBlur(a);
}

// 0x52b250
void DrawZoomView(PLACE *p, int a)
{
    DWORD color = g_SquareTargets ? 0 : (!g_NoShaderFog ? 0x80ffffff : 0);
    PLACE place = *p;

    g_FogDist >>= 1;
    DrawWorldView(&place, (int)(1.0f / ClampZoom() * 3932160.0), g_TargetAspect, 1, 0, 0, color);
    g_FogDist <<= 1;
    SetGameFog(0.5f, g_FogDist * (1.0f / 65536.0f), g_FogType);
    if (g_SquareTargets)
        DrawShaderBlur(a);
}

// 0x52b320
void DrawWideView(PLACE *p, int a)
{
    DWORD color = g_SquareTargets ? 0 : (!g_NoShaderFog ? 0x80ffffff : 0);
    PLACE place = *p;

    g_FogDist >>= 1;
    DrawWorldView(&place, 0x400000, g_TargetAspect * 0.75f, 0, 0, 1, color);
    g_FogDist <<= 1;
    SetGameFog(0.5f, g_FogDist * (1.0f / 65536.0f), g_FogType);
    if (g_SquareTargets)
        DrawShaderBlur(a);
}

// 0x52bdb0: the targets of the effects over the view: the glow, or the
// green of the night vision.
void DrawShaderTargets(void)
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
    if (g_SquareTargets) {
        Ghw_SetColor(GCOLORARG(0xff408040));
        Ghw_SelectMaterial(g_GlowMat, 0x1700000);
        GTarget_SetTexture(g_ShaderTarget[0], 0);
        Ghw_DrawRect(uv, pos);
        Ghw_SetColor(GCOLORARG(0xff808080));
        Ghw_SelectMaterial(g_GlowMat2, 0x1700000);
        GTarget_SetTexture(g_ShaderTarget[1], 0);
        Ghw_DrawRect(uv, pos);
    } else {
        Ghw_SetColor(GCOLORARG(0xff084808));
        Ghw_SelectMaterial(Ghw_GetMaterial(1), 0);
        Ghw_DrawRect(uv, pos);
        if (g_NoShaderFog)
            Ghw_SetColor(GCOLORARG(0xff30ff30));
        else
            Ghw_SetColor(GCOLORARG(0xff308030));
        Ghw_Set83c(GCOLORARG(0x20e0ffe0));
        Ghw_SelectMaterial(g_GlowMat, 0x1700000);
        GTarget_SetTexture(g_ShaderTarget[0], 0);
        Ghw_DrawRect(uv, pos);
    }
    Ghw_SelectMaterial(Ghw_GetMaterial(1), 0);
}

// 0x52bf30
void DrawShaderPass0(void)
{
    DrawShaderPass(0);
}

// 0x52bf40
void DrawShaderPass1(void)
{
    DrawShaderPass(1);
}

// 0x52ce00: not 0 when the view of the player is from behind him. Retail
// does not inline it into DrawCameraView (0x52b0d0), which is before it.
#pragma auto_inline(off)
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
        || (!WeaponMode1() && !Unknown488dc0()))
        third = 0;
    if (!Unknown488dc0() && (g_Player->flags & 0x20000) && g_Player->pos.z < g_WaterLevel - 0x7333)
        third = 0;
    return third;
}
#pragma auto_inline(on)
