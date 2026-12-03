// shaders.cpp -- the pixel and vertex shaders of the world and of the
// effects (ps.1.1, dp4), the targets that they draw into, the caps of the
// device that decide them, and the third-person view.
// Reconstructed for dfsrc from dfbhd.exe (0x52a8d0..0x52ced0).

#include <string.h>
#include <string>
#include "render.h"
#include "game.h"
#include "render1.h"
#include "player.h"

extern "C" {
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750 (fixmath.cpp)
void DrawScopeLens(int r, int cx, int cy, float aspect);     // 0x52bf50
void MakeDropTables(void);                                   // 0x4cce30 (weapon.cpp)
int WeaponMode1(void);                                     // 0x488d90 (package P5)
int WeaponMode2(void);                                     // 0x488dc0
int WeaponReloading(void);                                     // 0x488df0
int ClampZoom(void);                                         // 0x488260 (waypoint.cpp)
}

extern int g_9f2128;                                         // 0x9f2128
extern int g_CamMode;                                         // 0x7f2dd0
extern PLACE g_CamPlace;                                       // 0x7f2dd8, the camera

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
GMaterial *g_DownMat;                                        // 0xe04994
GMaterial *g_BlurMat;                                        // 0xe049b4

// The target that GLib2 takes as the texture of the next stage (glib).
extern GTarget *g_e9f72c;                                    // 0xe9f72c

// GTarget_Select with the colour as a structure: the callers give it by
// value (mov $c,%eax; push %eax) or make it in place (CColor).
typedef int (*SELECTGFN)(GTarget *t, GColor color, float z);
typedef int (*SELECTCFN)(GTarget *t, CColor color, float z);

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
        place = g_CamPlace;
        if (IsThirdPerson() && PLAYERDCB(g_PlayerState.player))
            place.angle.y -= PLAYERDCB(g_PlayerState.player)->pos.x;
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

    g_Sky.fogdist >>= 1;
    if (g_PlayerState.unknown220)
        DrawWorldView(&place, 0x140000, g_TargetAspect * 0.75f, 0, b, 0, color);
    else
        DrawWorldView(&place, 0x500000, g_TargetAspect * 0.75f, 0, b, 0, color);
    g_Sky.fogdist <<= 1;
    SetGameFog(0.5f, g_Sky.fogdist * (1.0f / 65536.0f), g_Sky.fogmode);
    if (g_SquareTargets)
        DrawShaderBlur(a);
}

// 0x52b250
void DrawZoomView(PLACE *p, int a)
{
    DWORD color = g_SquareTargets ? 0 : (!g_NoShaderFog ? 0x80ffffff : 0);
    PLACE place = *p;

    g_Sky.fogdist >>= 1;
    DrawWorldView(&place, (int)(1.0f / ClampZoom() * 3932160.0), g_TargetAspect, 1, 0, 0, color);
    g_Sky.fogdist <<= 1;
    SetGameFog(0.5f, g_Sky.fogdist * (1.0f / 65536.0f), g_Sky.fogmode);
    if (g_SquareTargets)
        DrawShaderBlur(a);
}

// 0x52b320
void DrawWideView(PLACE *p, int a)
{
    DWORD color = g_SquareTargets ? 0 : (!g_NoShaderFog ? 0x80ffffff : 0);
    PLACE place = *p;

    g_Sky.fogdist >>= 1;
    DrawWorldView(&place, 0x400000, g_TargetAspect * 0.75f, 0, 0, 1, color);
    g_Sky.fogdist <<= 1;
    SetGameFog(0.5f, g_Sky.fogdist * (1.0f / 65536.0f), g_Sky.fogmode);
    if (g_SquareTargets)
        DrawShaderBlur(a);
}

// 0x52b3e0: the glow: target 0 into target 1 (half of its size), with
// the four samples of the pixel shader of g_DownMat.
void DrawShaderGlow(void)
{
    unsigned start;
    float u2;
    float *v;
    IDirect3DDevice8 *dev;
    float step;
    float u, t;
    int i;

    dev = Ghw_GetDevice();
    ((SELECTGFN)GTarget_Select)(g_ShaderTarget[1], GColor(0xff000000), 0.999969482421875f);
    Ghw_BeginScene();
    dev->SetVertexShader(0x444);
    dev->SetStreamSource(0, g_ShaderVB.m_pVB, 0x34);
    Ghw_SelectMaterial(g_DownMat, 0x400000);
    GTarget_SetTexture(g_ShaderTarget[0], 0);
    GTarget_SetTexture(g_ShaderTarget[0], 1);
    GTarget_SetTexture(g_ShaderTarget[0], 2);
    GTarget_SetTexture(g_ShaderTarget[0], 3);
    if (!g_ShaderVB.Lock(4, &start, (void **)&v)) {
        step = 2.0f / g_TargetWidth;
        for (i = 0; i < 4; i++) {
            u = (i & 1) ? 1.0f : 0.0f;
            t = (i & 2) ? 1.0f : 0.0f;
            v[0] = (i & 1) ? (float)(g_TargetWidth >> 1) : 0.0f;
            v[1] = (i & 2) ? (float)(g_TargetHeight >> 1) : 0.0f;
            v[2] = 0.5f;
            v[3] = 0.5f;
            v[5] = u;
            v[6] = t;
            v[7] = u2 = u + step;
            v[8] = t;
            v[9] = u;
            v[10] = t + step;
            v[11] = u2;
            v[12] = t + step;
            v += 13;
        }
        g_ShaderVB.Unlock();
        dev->DrawPrimitive(D3DPT_TRIANGLESTRIP, start, 2);
    }
    Ghw_EndScene();
    GTarget_End(g_ShaderTarget[1]);
}

// 0x52b5b0: the blur: target 0 into target 1 in two passes, with the
// pixel shader of g_BlurMat. The clear colour is green when a is set.
void DrawShaderBlur(int a)
{
    unsigned start;
    float *v;
    IDirect3DDevice8 *dev;
    float step;
    float t;
    int i, j;

    dev = Ghw_GetDevice();
    Ghw_BeginScene();
    if (a)
        ((SELECTCFN)GTarget_Select)(g_ShaderTarget[1], CColor(0xff00), 0.999969482421875f);
    else
        ((SELECTCFN)GTarget_Select)(g_ShaderTarget[1], CColor(0xabcdabcd), 0.999969482421875f);
    dev->SetVertexShader(0x444);
    dev->SetStreamSource(0, g_ShaderVB.m_pVB, 0x34);
    g_e9f72c = g_ShaderTarget[0];
    Ghw_SelectMaterial(g_BlurMat, 0x400000);
    for (j = 0; j < 2; j++) {
        if (!g_ShaderVB.Lock(4, &start, (void **)&v)) {
            int n = j + 1;
            step = 1.5f / g_TargetWidth * n;
            for (i = 0; i < 4; i++) {
                float u, u2;
                u = (i & 1) ? 1.0f : 0.0f;
                t = (i & 2) ? 1.0f : 0.0f;
                v[0] = (i & 1) ? (float)(g_TargetWidth >> 1) : 0.0f;
                v[1] = (i & 2) ? (float)(g_TargetHeight >> 1) : 0.0f;
                v[2] = 0.5f;
                v[3] = 0.5f;
                if (!j) {
                    v[5] = u - step;
                    v[6] = t - step;
                    v[7] = u2 = u + step;
                    v[8] = t - step;
                    v[9] = u - step;
                    v[10] = t + step;
                    v[11] = u2;
                    v[12] = t + step;
                } else {
                    v[5] = u - step;
                    v[6] = t;
                    v[7] = u + step;
                    v[8] = t;
                    v[9] = u;
                    v[10] = t - step;
                    v[11] = u;
                    v[12] = t + step;
                }
                v += 13;
            }
            g_ShaderVB.Unlock();
            dev->DrawPrimitive(D3DPT_TRIANGLESTRIP, start, 2);
        }
    }
    GTarget_End(g_ShaderTarget[1]);
    Ghw_EndScene();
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
        Ghw_SetColor(0xff408040);
        Ghw_SelectMaterial(g_GlowMat, 0x1700000);
        GTarget_SetTexture(g_ShaderTarget[0], 0);
        Ghw_DrawRect(uv, pos);
        Ghw_SetColor(0xff808080);
        Ghw_SelectMaterial(g_GlowMat2, 0x1700000);
        GTarget_SetTexture(g_ShaderTarget[1], 0);
        Ghw_DrawRect(uv, pos);
    } else {
        Ghw_SetColor(0xff084808);
        Ghw_SelectMaterial(Ghw_GetMaterial(1), 0);
        Ghw_DrawRect(uv, pos);
        if (g_NoShaderFog)
            Ghw_SetColor(0xff30ff30);
        else
            Ghw_SetColor(0xff308030);
        Ghw_Set83c(0x20e0ffe0);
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

// 0x52c470: the ring of the scope around the centre of the view: a strip
// of 64 segments from 0.71 to 1.5 times the radius, dark to the outside.

void DrawScopeRing(void)
{
    static RVERTS<130> ring;
    GVERTEX *v = (GVERTEX *)ring.v;
    int s, c;
    int r;
    int cx, cy;
    int i;
    float r2;
    float sn;
    float r1;
    float aspect;
    float fcy;
    float fcx;
    GVERTEX *p;
    int a;
    float cs, u;

    cx = (((int *)&g_Viewport)[2] + ((int *)&g_Viewport)[4]) >> 1;
    fcx = (float)cx;
    cy = (((int *)&g_Viewport)[3] + ((int *)&g_Viewport)[5]) >> 1;
    fcy = (float)cy;
    aspect = fcx / fcy * 0.75f;
    if (g_ShaderVersion) {
        r = (((int *)&g_Viewport)[5] - ((int *)&g_Viewport)[3]) >> 1;
        r += r >> 2;
        r1 = r * 0.71f;
        r2 = r * 1.5f;
        Ghw_SelectMaterial(Ghw_GetMaterial(1), 0x700000);
        p = v;
        for (i = 0, a = 0; i <= 64; i++, a += 0x4000000) {
            SinCos(a, &s, &c);
            p->diffuse = 0xff181820;
            cs = c * (1.0f / 4194304.0f);
            p->rhw = 1.0f;
            p->v0 = 0;
            p->v1 = 0;
            p->z = 0.5f;
            p->x = cs * r1 * aspect + fcx;
            sn = s * (1.0f / 4194304.0f);
            p->y = fcy - sn * r1;
            u = i * (1.0f / 64.0f);
            p->u0 = u;
            p->u1 = u;
            p++;
            p->z = 0.5f;
            p->rhw = 1.0f;
            p->diffuse = 0xff040408;
            p->v0 = 1.0f;
            p->v1 = 0;
            p->x = cs * r2 * aspect + fcx;
            p->y = fcy - sn * r2;
            p->u0 = u;
            p->u1 = u;
            p++;
        }
        Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, v, 130);
        DrawScopeLens(r, cx, cy, aspect);
    }
}

// 0x52ce00: not 0 when the view of the player is from behind him. Retail
// does not inline it into DrawCameraView (0x52b0d0), which is before it.
#pragma auto_inline(off)
int IsThirdPerson(void)
{
    int third = 1;

    if (!g_PlayerState.player)
        return 0;
    if (!PLAYERDCB(g_PlayerState.player))
        return 0;
    if (!PLAYERDCB(g_PlayerState.player)->info)
        return 0;
    if (WeaponReloading())
        return 0;
    if ((g_PlayerState.player->flags & 0x2004) || (!g_9f2128 && g_CamMode)
        || ((OBJFLAGS100(g_PlayerState.player) & 0x180000) && !WeaponMode2())
        || (!WeaponMode1() && !WeaponMode2()))
        third = 0;
    if (!WeaponMode2() && (g_PlayerState.player->flags & 0x20000) && g_PlayerState.player->pos.z < g_Sky.water - 0x7333)
        third = 0;
    return third;
}
#pragma auto_inline(on)
