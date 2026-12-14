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
#include "terrain.h"
#include <d3dx8core.h>
#include "display.h"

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
#include "camera.h"                                     // g_CamMode .. g_CamHeight

#define PLAYERDCB(obj) (*(OBJECT **)((char *)(obj) + 0xdc))
#define OBJFLAGS100(obj) (*(int *)((char *)(obj) + 0x100))

GVertexBuffer g_ShaderVB;                                    // 0xe07278
int g_ShaderVersion = 1;                                     // 0x64f714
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
extern "C++" GTexture *g_StageTex[32];                       // (its file)
#define g_e9f72c (*(GTarget * *)((char *)&g_StageTex + 0x4)) // 0xe9f72c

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
        g_TargetHeight = g_TargetWidth = 0x200;     // VC6 stores the width first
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

GMaterial *g_GrayMat;                                        // 0xe049a8
GMaterial *g_ShaderMat5;                                     // 0xe049ac
GMaterial *g_GlowMat3;                                       // 0xe049bc

// 0x52a9d0: the materials of the effects. With the targets that are not
// square: the pixel shaders of the grey view (ps1), of the sum of four
// targets (ps2), of the green night view (ps3) and of the glow (ps4);
// else the stages of a dot product when the card can do it (and no fog
// in the shaders when it cannot).
void InitShaderMaterials(void)
{
    IDirect3DDevice8 *dev;
    ID3DXBuffer *code;
    GSTAGEDESC desc;

    dev = Ghw_GetDevice();
    code = 0;
    g_ShaderMat3 = Ghw_NewMaterial(0, 0x200221);
    g_ShaderMat4 = Ghw_NewMaterial(0, 0x621);
    g_ShaderMat5 = Ghw_NewMaterial2(0, 0, 0x400600, 2);
    g_NoShaderFog = 0;
    if (g_SquareTargets) {
        char ps1[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  def c0, 0.30,  0.60,  0.10,  0.0\r\n"
        "\r\n"
        "  tex t0\r\n"
        "\r\n"
        "  dp3     r0, t0, c0\r\n"
        "  mul_x4  r0, r0, v0\r\n";

        g_PixelShader[1] = 0;
        code = 0;
        D3DXAssembleShader(ps1, sizeof(ps1) - 1, 0, 0, &code, 0);
        dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PixelShader[1]);
        code->Release();
        memset(&desc, 0, sizeof(desc));
        desc.color[3] = 0;
        desc.color[1] = 2;
        desc.color[2] = 1;
        g_GrayMat = Ghw_NewStageMaterial3(0, 0, &desc, g_PixelShader[1], 0x400000);
        char ps2[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  def c0, 0.50,  0.50,  0.50,  0.0\r\n"
        "  def c1, 0.333, 0.333, 0.333, 0.0\r\n"
        "  def c2, 0.25,  0.25,  0.25,  0.0\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  tex t1\r\n"
        "  tex t2\r\n"
        "  tex t3\r\n"
        "\r\n"
        "  mov     r0, t0\r\n"
        "  lrp     r0, c0, t1, r0\r\n"
        "  lrp     r0, c1, t2, r0\r\n"
        "  lrp     r0, c2, t3, r0\r\n";

        g_PixelShader[0] = 0;
        code = 0;
        D3DXAssembleShader(ps2, sizeof(ps2) - 1, 0, 0, &code, 0);
        dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PixelShader[0]);
        code->Release();
        memset(&desc, 0, sizeof(desc));
        desc.color[3] = 0;
        desc.color[1] = 2;
        desc.color[2] = 1;
        g_DownMat = Ghw_NewStageMaterial4(0, 0, 0, 0, &desc, g_PixelShader[0], 0x400000);
        char ps3[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  def c0, 0.50,  1.00,  0.50,  0.0\r\n"
        "  def c1, 0.20,  0.90,  0.20,  0.0\r\n"
        "  def c2, 0.00,  0.20,  0.00,  0.0\r\n"
        "\r\n"
        "  tex t0\r\n"
        "\r\n"
        "  dp3     r0, t0, c0\r\n"
        "  mul  r0, r0, c1\r\n"
        "  add     r0, r0, c2\r\n";

        g_PixelShader[2] = 0;
        code = 0;
        D3DXAssembleShader(ps3, sizeof(ps3) - 1, 0, 0, &code, 0);
        dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PixelShader[2]);
        code->Release();
        memset(&desc, 0, sizeof(desc));
        desc.color[3] = 0;
        desc.color[1] = 2;
        desc.color[2] = 1;
        g_GlowMat = Ghw_NewStageMaterial3(0, 0, &desc, g_PixelShader[2], 0x400000);
        char ps4[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  def c0, 0.30,  0.60,  0.10,  0.0\r\n"
        "  def c1, 0.20,  0.60,  0.20,  0.0\r\n"
        "  def c2, 0.50,  0.50,  0.50,  0.0\r\n"
        "  def c3, 0.00,  0.00,  0.00,  0.16\r\n"
        "  def c4, 0.15,  0.15,  0.15,  0.0\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  tex t1\r\n"
        "  tex t2\r\n"
        "  tex t3\r\n"
        "\r\n"
        "  mul     r0, t0, t0\r\n"
        "  mad     r0, t1, t1, r0\r\n"
        "  mad     r0, t2, t2, r0\r\n"
        "  mad     r0, t3, t3, r0\r\n"
        "  dp3     r0, r0, c0\r\n"
        "  sub_sat r0, r0, c4\r\n"
        "  mul     r0, r0, c1\r\n"
        "  mov     r0.a, c3.a\r\n";

        g_PixelShader[3] = 0;
        code = 0;
        D3DXAssembleShader(ps4, sizeof(ps4) - 1, 0, 0, &code, 0);
        dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PixelShader[3]);
        code->Release();
        memset(&desc, 0, sizeof(desc));
        desc.color[3] = 1;
        desc.color[1] = 2;
        desc.color[2] = 6;
        g_BlurMat = Ghw_NewStageMaterial4(0, 0, 0, 0, &desc, g_PixelShader[3], 0x400000);
        g_BlurMat->SetColors(1, 1, 1, 1);
        g_GlowMat2 = Ghw_NewMaterial(0, 0x602);
        g_GlowMat3 = Ghw_NewMaterial(0, 0x602);
    } else {
        D3DCAPS8 caps;

        g_GrayMat = Ghw_NewMaterial2(0, 0, 0x400621, 2);
        memset(&desc, 0, sizeof(desc));
        memset(&caps, 0, sizeof(caps));
        dev->GetDeviceCaps(&caps);
        if (caps.MaxSimultaneousTextures >= 3 && (caps.TextureOpCaps & D3DTEXOPCAPS_DOTPRODUCT3)) {
            desc.stage0.state[4] = 0x18;
            desc.stage0.state[0] = 0x18;
            desc.color[0] = 3;
            desc.stage0.state[6] = 2;
            desc.stage0.state[7] = 3;
            desc.stage0.state[2] = 2;
            desc.stage0.state[3] = 3;
            desc.stage1.state[4] = 4;
            desc.stage1.state[6] = 1;
            desc.stage1.state[7] = 1;
            desc.stage1.state[0] = 3;
            desc.stage1.state[2] = 1;
            desc.stage1.state[3] = 1;
            desc.stage2.state[4] = 6;
            desc.stage2.state[6] = 0;
            desc.stage2.state[7] = 1;
            desc.stage2.state[0] = 3;
            desc.stage2.state[2] = 0;
            desc.stage2.state[3] = 1;
            desc.color[3] = 1;
            desc.color[1] = 2;
            desc.color[2] = 2;
        } else if (caps.TextureOpCaps & D3DTEXOPCAPS_DOTPRODUCT3) {
            desc.stage0.state[4] = 0x18;
            desc.stage0.state[0] = 0x18;
            desc.color[0] = 2;
            desc.stage0.state[6] = 2;
            desc.stage0.state[7] = 3;
            desc.stage0.state[2] = 2;
            desc.stage0.state[3] = 3;
            desc.stage1.state[4] = 6;
            desc.stage1.state[6] = 0;
            desc.stage1.state[7] = 1;
            desc.stage1.state[0] = 3;
            desc.stage1.state[2] = 0;
            desc.stage1.state[3] = 1;
            desc.color[3] = 1;
            desc.color[1] = 5;
            desc.color[2] = 2;
        } else {
            desc.color[0] = 2;
            desc.stage0.state[4] = 4;
            desc.stage0.state[6] = 2;
            desc.stage0.state[7] = 2;
            desc.stage0.state[0] = 3;
            desc.stage0.state[2] = 2;
            desc.stage0.state[3] = 0;
            desc.stage1.state[4] = 6;
            desc.stage1.state[6] = 0;
            desc.stage1.state[7] = 1;
            desc.stage1.state[0] = 3;
            desc.stage1.state[2] = 0;
            desc.stage1.state[3] = 1;
            desc.color[3] = 1;
            desc.color[1] = 2;
            desc.color[2] = 2;
            g_NoShaderFog = 1;
        }
        g_GlowMat = Ghw_NewStageMaterial2(0, 0, &desc, 0x400000);
        g_GlowMat3 = 0;
    }
    g_ShaderMat2 = (GMaterial *)LoadTexture("Binoculr.tga", 0, 0x100000);
    g_ShaderMat = Ghw_NewMaterial((GTexture *)g_ShaderMat2, 0x431);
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

#ifdef DFSRC_MODERN
// The rectangle of the screen that DrawShaderBlur covers (g_Viewport's
// clip), its height / width (retail: 0.75), and the Hor+ factor of it for
// the projection and the planes of the view in the target.
static float StretchHW(void)
{
    float w = (float)(g_Viewport.clip[2] - g_Viewport.clip[0]);
    float h = (float)(g_Viewport.clip[3] - g_Viewport.clip[1]);

    return w > 0 && h > 0 ? h / w : 0.75f;
}

static void StretchBegin(void)
{
    g_StretchAspect = 0;
    g_StretchAspect = display_Aspect(1.0f, StretchHW());
}
#endif

// 0x52b160
void DrawSightView(PLACE *p, int a, int b)
{
    PLACE place = *p;
    DWORD color = g_SquareTargets ? 0 : (!g_NoShaderFog ? 0x80ffffff : 0);

    g_Sky.fogdist >>= 1;
#ifdef DFSRC_MODERN
    /* DrawShaderBlur stretches the target over the screen: the projection
     * has the aspect of the screen, not of 4:3 (issue 5) */
    StretchBegin();
    if (g_PlayerState.unknown220)
        DrawWorldView(&place, 0x140000, g_TargetAspect * StretchHW(), 0, b, 0, color);
    else
        DrawWorldView(&place, 0x500000, g_TargetAspect * StretchHW(), 0, b, 0, color);
    g_StretchAspect = 0;
#else
    if (g_PlayerState.unknown220)
        DrawWorldView(&place, 0x140000, g_TargetAspect * 0.75f, 0, b, 0, color);
    else
        DrawWorldView(&place, 0x500000, g_TargetAspect * 0.75f, 0, b, 0, color);
#endif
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
#ifdef DFSRC_MODERN
    StretchBegin();                             // as DrawSightView
    DrawWorldView(&place, 0x400000, g_TargetAspect * StretchHW(), 0, 0, 1, color);
    g_StretchAspect = 0;
#else
    DrawWorldView(&place, 0x400000, g_TargetAspect * 0.75f, 0, 0, 1, color);
#endif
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

extern "C" {
void SetCamera(void *camera, CAMERA *view);                  // 0x4181a0 (chardefs.cpp)
void TerrainFn53f720(struct TERRAINVIEW *v);                 // 0x53f720 (polytrn2.cpp)
void TerrainFn53f790(struct TERRAINVIEW *v);                 // 0x53f790 (polytrn2.cpp)
void SetViewMatrixAt(D3DXMATRIX *m, float fov, float sx, float sy); // 0x4fbed0 (texcache.cpp)
void DrawWeaponView(float zoom);                             // 0x488a10 (player.cpp)
void SetParticleScale(float scale);                          // 0x55d3e0 (ptlfiles.cpp)
void ShowPendingRoom(void);                                  // 0x40d430 (aitask.cpp)
void DrawSightLines(void);                                   // 0x488e20 (player.cpp)
extern char g_Camera[];                                      // 0x715930 (render.cpp)
}
extern int g_9f371c;                                         // 0x9f371c
#include "blk_detail.h"

#define CAMFOV (*(int *)(g_Camera + 0x3c))                   // 0x71596c
#define CAMEYEP ((int *)(g_Camera + 4))                      // 0x715934
#define CAMRECT ((int *)(g_Camera + 0x24))                   // 0x715954: left, top, right, bottom
#define CAMMATRIX (*(D3DXMATRIX *)(g_Camera + 0xfc))         // 0x715a2c

// The size of the view of the camera to Direct3D.
#define CAMVIEWPORT() SetViewport3D(CAMRECT[0], CAMRECT[1], CAMRECT[2] - CAMRECT[0] + 1, CAMRECT[3] - CAMRECT[1] + 1)

// 0x52b7e0: draws the world from place (fov: 16.16 degrees) into the
// target of the effects, then a ring of eight blurs of it into the small
// target. terrain: the polygon terrain at its far scale; weapon: the
// weapon of the player; lines: the sight lines; color: a quad over it.
// near: the registers.
void DrawWorldView(PLACE *place, int fov, float aspect, int terrain, int weapon, int lines, DWORD color)
{
    struct TERRAINVIEW tv;
    CAMERA cam;
    VIEWPORT saved;
    float uv[4];
    float pos[4];
    int sn;
    int n;
    float fardist;
    int ang;
    int a;
    int k;
    int cs;
    float r1, r2;
    float fcs, fsn;
    DWORD col;
    RVERTEX *v;
    int t;

    *(PLACE *)cam.pos = *place;
    cam.width = g_TargetWidth;
    cam.height = g_TargetHeight;
    cam.left = 0;
    cam.top = 0;
    cam.right = g_TargetWidth - 1;
    cam.bottom = g_TargetHeight - 1;
    cam.fov = fov;
    SetCamera(g_Camera, &cam);
    fardist = (float)(g_Sky.fogdist >> 16);
    t = 1;
    if (g_9f371c & 2) {
        t = 0;
    } else {
        tv.matrix = CAMMATRIX;
        tv.eye.x = -CAMEYEP[1] * (1.0f / 65536.0f);
        tv.eye.y = CAMEYEP[2] * (1.0f / 65536.0f);
        tv.eye.z = CAMEYEP[0] * (1.0f / 65536.0f);
        tv.fov = CAMFOV * (1.0f / 65536.0f);
        tv.unknown54 = 1.66f;
        if (!terrain)
            tv.unknown54 = 0.5f;
        tv.farclip = fardist;
        tv.unknown5c = 0;
        tv.unknown60 = 0;
        tv.unknown68 = t;
        tv.unknown6c = 4;
        tv.unknown70 = 0;
        tv.unknown64 = 0;
        TerrainFn53f720(&tv);
    }
    Ghw_SetClearColor(g_Sky.fades[4].cur);
    Ghw_SetClearZ(0.999969482421875f);
    ((SELECTGFN)GTarget_Select)(g_ShaderTarget[0], GColor(g_Sky.fades[4].cur), 0.999969482421875f);
    Ghw_BeginScene();
    CAMVIEWPORT();
    SetViewMatrixAt(&CAMMATRIX, CAMFOV * (1.0f / 65536.0f), 1.0f, aspect);
    Unknown4fd330();
    Ghw_SetBlendMode(0);
    SetGameFog(0.5f, g_Sky.fogdist * (1.0f / 65536.0f), g_Sky.fogmode);
    DrawLod();
    if (weapon)
        DrawWeaponView(aspect);
    Ghw_SetBlendMode(0);
    CAMVIEWPORT();
    SetViewMatrixAt(&CAMMATRIX, CAMFOV * (1.0f / 65536.0f), 1.0f, aspect);
    Ghw_SelectMaterial(Ghw_GetMaterial(1), 0);
    if (t)
        TerrainFn53f790(&tv);
    if (g_ShadowDetail > 0)
        DrawShadows();
    CAMVIEWPORT();
    SetViewMatrixAt(&CAMMATRIX, CAMFOV * (1.0f / 65536.0f), 1.0f, aspect);
    SetParticleScale((0x10000 >> (2 - g_Unknown9f20c8)) * 7.62939453125e-06f);
    DrawWorld((struct RCAMERA *)g_Camera, 0);
    ShowPendingRoom();
    if (lines) {
        saved = g_Viewport;
        g_Viewport.width = g_TargetWidth;
        g_Viewport.height = g_TargetHeight;
        ResetViewClip(&g_Viewport);
        DrawSightLines();
        g_Viewport = saved;
    }
    if (color) {
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
        uv[0] = 0;
        uv[1] = 0;
        uv[2] = 1.0f;
        uv[3] = 1.0f;
        pos[0] = (float)CAMRECT[0];
        pos[1] = (float)CAMRECT[1];
        pos[2] = (float)CAMRECT[2];
        pos[3] = (float)CAMRECT[3];
        Ghw_SetColor(color);
        Ghw_SetZ(0.5f);
        Ghw_DrawRect(uv, pos);
    }
    Ghw_EndScene();
    GTarget_End(g_ShaderTarget[0]);
    ((SELECTGFN)GTarget_Select)(g_ShaderTarget[2], GColor(0xffff0000), 0.999969482421875f);
    Ghw_BeginScene();
    Ghw_SelectMaterial(g_GrayMat, 0x700000);
    GTarget_SetTexture(g_ShaderTarget[0], 0);
    GTarget_SetTexture(g_ShaderTarget[0], 1);
    {
        static RVERTS<130> s;

        for (n = 0, ang = -0x2000000; ang < 0x2000000; ang += 0x800000) {
            col = 0xff / (n + 1) << 24 | 0x3f3f3f;
            r1 = (0.48f - n * 0.01f) * (1.0f / 4194304.0f);
            r2 = (0.5f - n * 0.005f) * (1.0f / 4194304.0f);
            n++;
            a = ang;
            v = s.v;
            for (k = 0; k <= 0x40; k++, v += 2) {
                SinCos(a, &sn, &cs);
                v[0].x = (float)k;
                v[0].y = 0;
                v[0].z = 0.5f;
                v[0].rhw = 1.0f;
                v[0].diffuse = col;
                fcs = (float)cs;
                fsn = (float)sn;
                v[0].u0 = v[0].u1 = 0.5f + fcs * r1;
                v[0].v0 = v[0].v1 = 0.5f - fsn * r1;
                v[1].x = (float)k;
                v[1].y = 16.0f;
                v[1].z = 0.5f;
                v[1].rhw = 1.0f;
                v[1].diffuse = col;
                v[1].u0 = v[1].u1 = 0.5f + fcs * r2;
                v[1].v0 = v[1].v1 = 0.5f - fsn * r2;
                a += 0x4000000;
            }
            Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)s.v, 0x82);
        }
    }
    Ghw_EndScene();
    GTarget_End(g_ShaderTarget[2]);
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

// 0x52bf20: a jump to DrawShaderTargets.
extern "C" void Hook52bf20(void)
{
    DrawShaderTargets();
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

// 0x52bf50: the lens of the scope at (cx, cy) with the radius r: four
// quarters of a dark ring around the view, then the black cross of the
// reticle (four rows of four small diamonds).
// near: the x87 order of the corners.
void DrawScopeLens(int r, int cx, int cy, float aspect)
{
    static RVERTS<7> s;
    short ring[18] = { 0, 1, 2, 0, 2, 3, 2, 1, 4, 2, 4, 5, 3, 2, 5, 3, 5, 6 };
    short cross[12] = { 0, 1, 2, 0, 2, 3, 0, 3, 4, 0, 4, 1 };
    float fcx, fy;
    float fr, rx;
    float t, ty;
    float w, w2;
    float a, b, c, d;
    float px, py;
    int x0, y0, x1, y1;
    int x2, y2, x3, y3;
    int i, j;
    RVERTEX *v;

    fcx = (float)cx;
    fr = (float)r;
    rx = fr * aspect;
    t = rx * 0.4f;
    x0 = (int)(fcx - t);
    fy = (float)cy;
    ty = fr * 0.4f;
    y0 = (int)(fy - ty);
    x1 = (int)(t + fcx);
    y1 = (int)(ty + fy);
    t = rx * 0.71f;
    x2 = (int)(fcx - t);
    ty = fr * 0.71f;
    y2 = (int)(fy - ty);
    x3 = (int)(t + fcx);
    y3 = (int)(ty + fy);
#ifdef DFSRC_MODERN
    w = 2.0f * display_Width43(g_Viewport.width, g_Viewport.height) * 0.0015625f;
#else
    w = 2.0f * g_Viewport.width * 0.0015625f;
#endif
    for (v = s.v; v < &s.v[7]; v++) {
        v->z = 0.5f;
        v->rhw = 1.0f;
        v->specular = 0;
    }
    s.v[0].x = fcx;
    s.v[0].y = fy;
    s.v[0].diffuse = 0x20000000;
    s.v[1].diffuse = 0;
    s.v[2].diffuse = 0xff000000;
    s.v[3].diffuse = 0;
    s.v[4].diffuse = 0;
    s.v[5].diffuse = 0xff000000;
    s.v[6].diffuse = 0;
    Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x700000);
    a = fy - w;
    b = fy + w;
    s.v[1].x = (float)x0;
    s.v[1].y = a;
    s.v[2].x = (float)x0;
    s.v[2].y = fy;
    s.v[3].x = (float)x0;
    s.v[3].y = b;
    s.v[4].x = (float)x2;
    s.v[4].y = a;
    s.v[5].x = (float)x2;
    s.v[5].y = fy;
    s.v[6].x = (float)x2;
    s.v[6].y = b;
    Ghw_DrawIndexed(D3DPT_TRIANGLELIST, (GVERTEX *)s.v, 7, (WORD *)ring, 0x12);
    c = fcx - w;
    d = fcx + w;
    s.v[1].x = c;
    s.v[1].y = (float)y0;
    s.v[2].x = fcx;
    s.v[2].y = (float)y0;
    s.v[3].x = d;
    s.v[3].y = (float)y0;
    s.v[4].x = c;
    s.v[4].y = (float)y2;
    s.v[5].x = fcx;
    s.v[5].y = (float)y2;
    s.v[6].x = d;
    s.v[6].y = (float)y2;
    Ghw_DrawIndexed(D3DPT_TRIANGLELIST, (GVERTEX *)s.v, 7, (WORD *)ring, 0x12);
    s.v[1].x = (float)x1;
    s.v[1].y = a;
    s.v[2].x = (float)x1;
    s.v[2].y = fy;
    s.v[3].x = (float)x1;
    s.v[3].y = b;
    s.v[4].x = (float)x3;
    s.v[4].y = a;
    s.v[5].x = (float)x3;
    s.v[5].y = fy;
    s.v[6].x = (float)x3;
    s.v[6].y = b;
    Ghw_DrawIndexed(D3DPT_TRIANGLELIST, (GVERTEX *)s.v, 7, (WORD *)ring, 0x12);
    s.v[1].x = c;
    s.v[1].y = (float)y1;
    s.v[2].x = fcx;
    s.v[2].y = (float)y1;
    s.v[3].x = d;
    s.v[3].y = (float)y1;
    s.v[4].x = c;
    s.v[4].y = (float)y3;
    s.v[5].x = fcx;
    s.v[5].y = (float)y3;
    s.v[6].x = d;
    s.v[6].y = (float)y3;
    Ghw_DrawIndexed(D3DPT_TRIANGLELIST, (GVERTEX *)s.v, 7, (WORD *)ring, 0x12);
#ifdef DFSRC_MODERN
    w2 = 2.0f * display_Width43(g_Viewport.width, g_Viewport.height) * 0.0015625f;
    w = 10.0f * display_Width43(g_Viewport.width, g_Viewport.height) * 0.0015625f;
#else
    w2 = 2.0f * g_Viewport.width * 0.0015625f;
    w = 10.0f * g_Viewport.width * 0.0015625f;
#endif
    s.v[0].diffuse = 0xff000000;
    s.v[1].diffuse = 0x10000000;
    s.v[2].diffuse = 0x10000000;
    s.v[3].diffuse = 0x10000000;
    s.v[4].diffuse = 0x10000000;
    for (i = 0; i < 4; i++) {
        for (j = 1; j <= 4; j++) {
            switch (i) {
            case 0:
                py = fy;
                px = j * w + fcx;
                break;
            case 1:
                py = fy;
                px = fcx - j * w;
                break;
            case 2:
                px = fcx;
                py = j * w + fy;
                break;
            case 3:
                px = fcx;
                py = fy - j * w;
                break;
            }
            s.v[1].x = px + w2;
            s.v[1].y = py;
            s.v[2].y = py + w2;
            s.v[0].x = px;
            s.v[2].x = px;
            s.v[0].y = py;
            s.v[3].x = px - w2;
            s.v[3].y = py;
            s.v[4].x = px;
            s.v[4].y = py - w2;
            Ghw_DrawIndexed(D3DPT_TRIANGLELIST, (GVERTEX *)s.v, 5, (WORD *)cross, 0xc);
        }
    }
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
#ifdef DFSRC_MODERN
    aspect = 1.0f;      /* a circle at each aspect (docs/RETAIL_BUGS.md) */
#endif
    if (g_ShaderVersion) {
        r = (((int *)&g_Viewport)[5] - ((int *)&g_Viewport)[3]) >> 1;
        r += r >> 2;
        r1 = r * 0.71f;
        r2 = r * 1.5f;
#ifdef DFSRC_MODERN
        r2 = display_ScopeOuter(r2, fcx, fcy);
#endif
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

// 0x52c630: the view of the scope: the rings of the lens (four rings of
// a strip each, from the target of the view, in five passes with the
// square targets: the colour, then four shifted samples), the dark ring
// of the edge from the small target, the lens (DrawScopeLens) and the
// camera at the zoom of the weapon. night: the green of the night view.
// near: the registers and the x87 order (59 bytes short, the same count
// of instructions). Wave 4: the radii are fh times 0.5, 0.7, 0.705, 0.71,
// 1 and 1.5 (retail's `fsts -0x68(%ebp)` stores fh itself as rad[5]).
// The nearcheck CONST findings are a pairing shifted by one: retail
// also multiplies by 0.5, 0.7, 0.705, 0.71 and 1.5. The FIELD finding
// is the vertex pointer at another base (the same v[0].y).
void DrawShaderPass(int night)
{
    static RVERTS<130> s;
    DWORD alphas[4] = { 0xff000000, 0x80000000, 0x55000000, 0x40000000 };
    DWORD ringcol[7] = { 0xff808080, 0xff808080, 0xff505050, 0xff000000, 0xff202030, 0xff202030, 0xff000000 };
    unsigned int shift[7] = { 0, 8, 0x1a, 0x20, 0x24, 0x28, 0x30 };
    float vv[7] = { 0, 0.324f, 0.475f, 0.4775f, 0.48f, 0.49f, 0.5f };
    float rad[7];
    int cx, cy, h, hh;
    float fh;
    DWORD c1, c2, col;
    GMaterial *mat, *mat2;
    GTarget *tgt, *tgt2;
    int npass;
    int pass;
    int a;
    int ring;
    float du, dv, dvv, sc;
    DWORD alpha;
    DWORD cin, cout;
    float zin, zout;
    int ang, t;
    int sn, cs;
    int k;
    float fcx, fcy;
    float fc, fs, u;
    RVERTEX *v;
    CAMERA cam;

    cx = (((int *)&g_Viewport)[2] + ((int *)&g_Viewport)[4]) >> 1;
    cy = (((int *)&g_Viewport)[3] + ((int *)&g_Viewport)[5]) >> 1;
    h = (((int *)&g_Viewport)[5] - ((int *)&g_Viewport)[3]) >> 1;
    h += h >> 2;
    fh = (float)h;
    rad[0] = 0;
    rad[1] = fh * 0.5f;
    rad[2] = fh * 0.7f;
    rad[3] = fh * 0.705f;
    rad[4] = fh * 0.71f;
    rad[5] = fh;
    rad[6] = fh * 1.5f;
    c1 = 0;
    c2 = 0;
    if (night) {
        if (g_SquareTargets) {
            mat = g_GlowMat;
            tgt = g_ShaderTarget[0];
            c1 = 0xff408040;
            c2 = 0xff202020;
            mat2 = g_GlowMat2;
            tgt2 = g_ShaderTarget[1];
        } else {
            c1 = 0xff084808;
            mat = Ghw_GetMaterial(1);
            tgt2 = g_ShaderTarget[0];
            tgt = 0;
            c2 = 0xff102810;
            mat2 = g_GlowMat;
            Ghw_Set83c(0x20b0c0b0);
        }
    } else {
        mat = g_ShaderMat4;
        tgt = g_ShaderTarget[0];
        mat2 = mat;
        if (g_SquareTargets)
            tgt2 = g_ShaderTarget[1];
        else
            tgt2 = tgt;
    }
    npass = 5;
    if (!g_SquareTargets)
        npass = 4;
    Ghw_SelectMaterial(mat, 0x700000);
    if (tgt)
        GTarget_SetTexture(tgt, 0);
    for (pass = 0; pass < npass; pass++) {
        fcx = (float)cx;
        fcy = (float)cy;
        if (g_SquareTargets) {
            if (pass) {
                a = pass - 1;
            } else {
                a = 0;
                col = c1;
                goto passes;
            }
        } else {
            a = pass;
        }
        if (pass == 0) {
            col = c1;
        } else if (pass == 1) {
            col = c2;
            Ghw_SelectMaterial(mat2, 0x700000);
            GTarget_SetTexture(tgt2, 0);
        }
passes:
        du = 0.5f / g_TargetWidth;
        if (!(pass & 1))
            du = -du;
        dv = 0.5f / g_TargetHeight;
        if (!(pass & 2))
            dv = -dv;
        alpha = alphas[a];
        sc = a * 0.00018f;
        dvv = dv + 0.5f;
        for (ring = 0; ring < 4; ring++) {
            cin = (ringcol[ring] & 0xffffff) + alpha;
            cout = (ringcol[ring + 1] & 0xffffff) + alpha;
            zin = (float)shift[ring];
            zout = (float)shift[ring + 1];
            ang = 0;
            v = s.v;
            for (k = 0x41; k; k--) {
                SinCos(ang, &sn, &cs);
                v->x = cs * 2.384185791015625e-07f * rad[ring] + fcx;
                v->y = fcy - sn * 2.384185791015625e-07f * rad[ring];
                if (a == 2)
                    t = ang + (shift[ring] << 17);
                else if (a == 3)
                    t = ang - (shift[ring] << 17);
                else
                    t = ang;
                SinCos(t, &sn, &cs);
                u = vv[ring] - zin * sc;
                v->z = 0.5f;
                v->rhw = 1.0f;
                v->diffuse = cin;
                v->u0 = cs * 2.384185791015625e-07f * u + du + 0.5f;
                v->v0 = dvv - sn * 2.384185791015625e-07f * u;
                if (col)
                    v->diffuse = col;
                if (g_SquareTargets && pass > 0 && ring < 2)
                    v->diffuse &= 0xffffff;
                v++;
                SinCos(ang, &sn, &cs);
                v->x = cs * 2.384185791015625e-07f * rad[ring + 1] + fcx;
                v->y = fcy - sn * 2.384185791015625e-07f * rad[ring + 1];
                if (a == 2)
                    t = ang + (shift[ring] << 17);
                else if (a == 3)
                    t = ang - (shift[ring] << 17);
                else
                    t = ang;
                SinCos(t, &sn, &cs);
                u = vv[ring + 1] - zout * sc;
                v->diffuse = cout;
                v->z = 0.5f;
                v->rhw = 1.0f;
                v->u0 = cs * 2.384185791015625e-07f * u + du + 0.5f;
                v->v0 = dvv - sn * 2.384185791015625e-07f * u;
                if (col)
                    v->diffuse = col;
                if (g_SquareTargets && pass > 0 && ring + 1 < 2)
                    v->diffuse &= 0xffffff;
                v++;
                ang += 0x4000000;
            }
            Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)s.v, 0x82);
        }
    }
    Ghw_SelectMaterial(g_ShaderMat5, 0x700000);
    GTarget_SetTexture(g_ShaderTarget[2], 0);
    GTarget_SetTexture(g_ShaderTarget[2], 1);
    fcx = (float)cx;
    v = s.v;
    fcy = (float)cy;
    for (k = 0, ang = 0; k <= 0x40; ang += 0x4000000) {
        SinCos(ang, &sn, &cs);
        v[0].diffuse = 0xff181820;
        fc = cs * 2.384185791015625e-07f;
        v[0].v0 = 0;
        v[0].v1 = 0;
        v[0].rhw = 1.0f;
        v[0].z = 0.5f;
        v[0].x = fc * rad[4] + fcx;
        fs = sn * 2.384185791015625e-07f;
        v[0].y = fcy - fs * rad[4];
        u = k++ * 0.015625f;
        v[0].u0 = u;
        v[0].u1 = u;
        v[1].z = 0.5f;
        v[1].rhw = 1.0f;
        v[1].diffuse = 0xff040408;
        v[1].v0 = 1.0f;
        v[1].v1 = 0;
#ifdef DFSRC_MODERN
        /* the dark ring to the corners of a wide screen */
        v[1].x = fc * display_ScopeOuter(rad[6], fcx, fcy) + fcx;
        v[1].y = fcy - fs * display_ScopeOuter(rad[6], fcx, fcy);
#else
        v[1].x = fc * rad[6] + fcx;
        v[1].y = fcy - fs * rad[6];
#endif
        v[1].u0 = u;
        v[1].u1 = u;
        v += 2;
    }
    Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)s.v, 0x82);
    DrawScopeLens(h, cx, cy, 1.0f);
    Ghw_SelectMaterial(Ghw_GetMaterial(1), 0);
    LightingOff();
    *(PLACE *)cam.pos = g_CamPlace;
    cam.width = g_Viewport.width;
    cam.height = g_Viewport.height;
    hh = (((int *)&g_Viewport)[5] - ((int *)&g_Viewport)[3]) >> 1;
    cam.left = (g_Viewport.width >> 1) - hh;
    cam.top = ((int *)&g_Viewport)[3];
    cam.right = (g_Viewport.width >> 1) + hh;
    cam.bottom = ((int *)&g_Viewport)[5];
    cam.fov = (int)(1.0f / ClampZoom() * 7864320.0f);
    SetCamera(g_Camera, &cam);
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
