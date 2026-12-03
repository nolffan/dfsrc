// models.cpp -- the models of the weather: the rain, the snow and the
// splashes (the names of the map, upl.3di), and their particles.
// Reconstructed for dfsrc from dfbhd.exe (0x50e6f0..0x50fb80).

#include <string.h>
#include "render.h"

extern "C" {
void SunDir(VECTOR *v);                                      // 0x4f9ed0 (render1.h)
void FIdentity(D3DXMATRIX *m);                               // 0x55d650 (fixmath.cpp)
void DrawModels(int a, D3DXMATRIX *m);                       // 0x4ffb20 (render1.h)
void Unknown4f54c0(int *color, int time);                    // 0x4f54c0
void SunFlare(int i, int *glare, int *dark);                 // 0x50f280
}

extern VECTOR g_EyePos;                                      // 0x715934
extern int g_SunFade;                                        // 0xb63590
extern int g_WeatherFade;                                    // 0xb5bb70
extern int g_WaterLevel;                                     // 0xb63374
extern int g_AmbientRGB;                                     // 0xb63530
extern int g_9f36dc;                                         // 0x9f36dc
extern int g_9f36e0;                                         // 0x9f36e0
extern VIEWPORT g_Viewport;                                  // 0x9f72c0 (gameloop.cpp)

extern char g_RainModel[0x10];                               // 0xb63340
extern char g_SnowModel[0x10];                               // 0xb63350
extern char g_SplashModel[0x10];                             // 0xb63360

CModel *g_Rain;                                              // 0xc51790
CModel *g_Snow;                                              // 0xc4ef7c
CModel *g_Splash;                                            // 0xc4ef78
CModel *g_Upl;                                               // 0xc51794

// 0x50e6f0: loads the models of the weather of the map.
void LoadWeatherModels(void)
{
    int size;

    if (!g_Rain && g_RainModel[0])
        g_Rain = LoadGpmModel(g_RainModel, &size);
    if (!g_Snow && g_SnowModel[0]) {
        SetLoadFlags(0x300000, 0);
        g_Snow = LoadGpmModel(g_SnowModel, &size);
    }
    if (!g_Splash && g_SplashModel[0]) {
        SetLoadFlags(0x300000, 0);
        g_Splash = LoadGpmModel(g_SplashModel, &size);
    }
    if (!g_Upl) {
        SetLoadFlags(0x300000, 0);
        g_Upl = LoadGpmModel("upl.3di", &size);
    }
    SetLoadFlags(0, 0);
    InitWeather();
}

// 0x50e7d0
void ClearWeatherModels(void)
{
    g_Rain = 0;
    g_Snow = 0;
    g_Splash = 0;
    g_Upl = 0;
}

// 0x50ea20: the rain, at the eye.
void DrawRain(void)
{
    VECTOR v;
    D3DXMATRIX m;
    int f;

    SunDir(&v);
    FIdentity(&m);
    m._41 = -((v.y << 6) + g_EyePos.y) * (1.0f / 65536.0f);
    m._42 = ((v.z << 6) + g_EyePos.z) * (1.0f / 65536.0f);
    m._43 = ((v.x << 6) + g_EyePos.x) * (1.0f / 65536.0f);
    if (g_Rain) {
        f = (0x640000 - g_SunFade) / 100;
        if (f < 0)
            g_WeatherFade = 0;
        else if (f > 0x10000)
            g_WeatherFade = 0x10000;
        else
            g_WeatherFade = f;
        DrawModels((int)g_Rain->time, &m);
    }
}

// 0x50edd0: where the line from the eye to the sun meets the water, depth
// under it.
// near: retail computes the three ends before the test and subtracts the
// eye again; our compilers fold (d << 11) + eye - eye.
int SunOnWater(int depth, VECTOR *out)
{
    VECTOR d, eye;
    int x, y, z, h;
    float dz, f;

    SunDir(&d);
    eye = g_EyePos;
    x = (d.x << 11) + eye.x;
    y = (d.y << 11) + eye.y;
    z = (d.z << 11) + eye.z;
    h = g_WaterLevel * 2 - g_EyePos.z - depth;
    if (h >= g_WaterLevel)
        return 0;
    dz = (float)(z - h);
    f = (g_WaterLevel - h) / dz;
    out->x = eye.x + (int)((x - eye.x) * f);
    out->y = eye.y + (int)((y - eye.y) * f);
    out->z = h + (int)(dz * f);
    return 1;
}

// 0x50f190: the snow, at the eye.
void DrawSnow(void)
{
    VECTOR v;
    D3DXMATRIX m;
    int f;

    SunDir(&v);
    FIdentity(&m);
    m._41 = -((v.y << 6) + g_EyePos.y) * (1.0f / 65536.0f);
    m._42 = ((v.z << 6) + g_EyePos.z) * (1.0f / 65536.0f);
    m._43 = ((v.x << 6) + g_EyePos.x) * (1.0f / 65536.0f);
    if (g_Snow) {
        f = ((0x640000 - g_SunFade) >> 8) * 0xc000 / 25600;
        if (f < 0)
            g_WeatherFade = 0;
        else if (f > 0x10000)
            g_WeatherFade = 0x10000;
        else
            g_WeatherFade = f;
        DrawModels((int)g_Snow->time, &m);
    }
}

// 0x50f490: the glare of the sun over the view, and the dark of the
// ambient light.
// near: retail computes 0x404040 - t * 0x10101; our compilers make it
// (0x40 - t) * 0x10101.
void DrawSunGlare(void)
{
    int dark, glare, glare2, dark2;
    int t;

    if (!g_Rain)
        return;
    SunFlare(0, &glare, &dark);
    if (g_WaterLevel) {
        SunFlare(1, &glare2, &dark2);
        glare += glare2;
        dark += dark2;
    }
    if (glare > 2) {
        if (glare > 255)
            glare = 255;
        DrawViewQuad((int)&g_Viewport, g_9f36dc, g_9f36e0, (glare << 24) + 0xffffff, 1);
    }
    if (dark > 0) {
        if (dark > 40)
            dark = 40;
        t = (dark * 3) >> 1;
        g_AmbientRGB = 0x404040 - t * 0x10101;
        Unknown4f54c0(&g_AmbientRGB, 8);
    } else if (g_AmbientRGB != 0x404040) {
        g_AmbientRGB = 0x404040;
        Unknown4f54c0(&g_AmbientRGB, 0x7c);
    }
}

// A splash of the rain on the water (0x28 bytes, 256 at 0xc4ef90).
struct SPLASH {
    VECTOR pos;                                 // +0x00, from the eye
    int scale;                                  // +0x0c
    int base;                                   // +0x10
    int mask;                                   // +0x14
    int value;                                  // +0x18
    VECTOR normal;                              // +0x1c
};

extern SPLASH g_Splashes[256];                               // 0xc4ef90
extern VECTOR g_EyeAngle;                                    // 0x715940
extern D3DXMATRIX g_ViewFMatrix;                             // 0x715a2c
extern unsigned int g_WeatherSeed;                           // 0x64c1a4

extern "C" {
void FPlaceMatrixEx(D3DXMATRIX *m, PLACE *place, int scale); // 0x55dcd0 (fixmath.cpp)
D3DXMATRIX *FMulMatrix(D3DXMATRIX *a, D3DXMATRIX *b);        // 0x55d780 (fixmath.cpp)
void DrawRainSplashes(void);
}

#pragma warning(disable: 4035)
// The dot product (16.16) of a and b with a 64-bit sum.
inline int WeatherDot(VECTOR *a, VECTOR *b)
{
    __asm {
        mov esi, a
        mov edi, b
        mov eax, [esi]
        imul dword ptr [edi]
        mov ebx, eax
        mov eax, [esi+4]
        mov ecx, edx
        imul dword ptr [edi+4]
        add ebx, eax
        mov eax, [esi+8]
        adc ecx, edx
        imul dword ptr [edi+8]
        add eax, ebx
        adc edx, ecx
        shrd eax, edx, 16
    }
}

#pragma warning(default: 4035)

// 0x50f5a0: the splashes that face the sun less than 0.98: each at its
// place from the eye, its value a random step towards base.
// near: the schedule of the loop (retail loads the angles of the eye first
// and keeps the copy of &sun before the start of s), and `len <<= 8' is a
// shift in memory for us, in ecx for retail.
void DrawRainSplashes(void)
{
    CModel *model;
    VECTOR sun;
    PLACE p;
    D3DXMATRIX m;
    int r;

    model = g_Splash;
    if (!model)
        return;
    SunDir(&sun);
    {
        int len;

        __asm {
            mov eax, sun.x
            imul sun.x
            mov ebx, eax
            mov ecx, edx
            mov eax, sun.y
            imul sun.y
            add ebx, eax
            adc ecx, edx
            mov eax, sun.z
            imul sun.z
            add eax, ebx
            adc edx, ecx
            shrd eax, edx, 16
            mov len, eax
            fild len
            fsqrt
            fistp len
        }
        if ((len <<= 8) != 0) {
            __asm {
                mov eax, 0x10000
                mov ecx, len
                cdq
                shld edx, eax, 16
                shl eax, 16
                idiv ecx
                mov len, eax
                mov eax, sun.x
                imul len
                shrd eax, edx, 16
                mov sun.x, eax
                mov eax, sun.y
                imul len
                shrd eax, edx, 16
                mov sun.y, eax
                mov eax, sun.z
                imul len
                shrd eax, edx, 16
                mov sun.z, eax
            }
        }
    }
    {
        SPLASH *s;

        for (s = g_Splashes; s < &g_Splashes[256]; s++) {
            if (WeatherDot(&s->normal, &sun) <= 0xfae1) {
                p.pos.x = g_EyePos.x + s->pos.x;
                p.pos.y = g_EyePos.y + s->pos.y;
                p.pos.z = g_EyePos.z + s->pos.z;
                p.angle.x = g_EyeAngle.x;
                p.angle.y = g_EyeAngle.y;
                p.angle.z = 0;
                __asm {
                    mov eax, g_WeatherSeed
                    rol eax, 11
                    add eax, g_WeatherSeed
                    rol eax, 4
                    xor eax, 1
                    mov g_WeatherSeed, eax
                    and eax, 0xffff
                    mov r, eax
                }
                s->value = ((s->mask & r) + s->base + s->value) >> 1;
                FPlaceMatrixEx(&m, &p, s->scale);
                m = *FMulMatrix(&g_ViewFMatrix, &m);
                DrawModels((int)model->time, &m);
            }
        }
    }
}
