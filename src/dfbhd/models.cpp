// models.cpp -- the models of the weather: the rain, the snow and the
// splashes (the names of the map, upl.3di), and their particles.
// Reconstructed for dfsrc from dfbhd.exe (0x50e6f0..0x50fb80).

#include "dfint.h"
#include <stdlib.h>
#include <string.h>
#include "render.h"
#include "sky.h"
#include "game.h"
#include "player.h"

extern "C" {
void SunDir(VECTOR *v);                                      // 0x4f9ed0 (render1.h)
void FIdentity(D3DXMATRIX *m);                               // 0x55d650 (fixmath.cpp)
void DrawModels(DFINT a, D3DXMATRIX *m);                       // 0x4ffb20 (render1.h)
void SunFlare(int i, int *glare, int *dark);                 // 0x50f280
int TerrainFn543330(DFINT a, DFINT b);                           // 0x543330 (tiles.cpp)
int RayObjectParts(OBJECT *list, int n, HITRAY *ray);         // 0x4684a0
int MakeRay(HITRAY *ray, VECTOR *a, VECTOR *b, int h);       // 0x468cb0 (startup.h)
void MatrixColumn0(MATRIX *m, VECTOR *v);                    // 0x560310 (fixmath.cpp)
}
#include <math.h>

extern "C" char g_Camera[];                                  // 0x715930 (render.cpp)
#define g_EyePos (*(VECTOR *)(g_Camera + 0x04))             // 0x715934
extern int g_CtrlRegs[256];                                  // 0xb5baf4 (lod.cpp)
#define g_WeatherFade (g_CtrlRegs[31])                      // 0xb5bb70
extern OBJECT *g_Objects;                                    // 0x715900
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern OBJECT *g_Objects2;                                   // 0x715908
extern int g_NumObjects;                                     // 0x683f10
extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjectsB;                                    // 0x70dddc
extern int g_9f36dc;                                         // 0x9f36dc
extern int g_9f36e0;                                         // 0x9f36e0
extern VIEWPORT g_Viewport;                                  // 0x9f72c0 (gameloop.cpp)


CModel *g_Rain;                                              // 0xc51790
CModel *g_Snow;                                              // 0xc4ef7c
CModel *g_Splash;                                            // 0xc4ef78
CModel *g_Upl;                                               // 0xc51794
int g_WaterGlare;                                            // 0xc4ef84
int g_SunGlare;                                              // 0xc4ef88
int g_SunFrame;                                              // 0xc517a4
unsigned int g_SunBits;                                      // 0xc517b4
int g_WaterFrame;                                            // 0xc517a8
unsigned int g_WaterBits;                                    // 0xc5179c

#pragma warning(disable: 4035)
// The dot product (16.16) of a and b with a 64-bit sum.
inline int WeatherDot(VECTOR *a, VECTOR *b)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(a->x, b->x, a->y, b->y, a->z, b->z, 16, 0);
#else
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
#endif
}

#pragma warning(default: 4035)

// A splash of the rain on the water (0x28 bytes, 256 at 0xc4ef90).
struct SPLASH {
    VECTOR pos;                                 // +0x00, from the eye
    int scale;                                  // +0x0c
    int base;                                   // +0x10
    int mask;                                   // +0x14
    int value;                                  // +0x18
    VECTOR normal;                              // +0x1c
};

SPLASH g_Splashes[256];                                      // 0xc4ef90
unsigned int g_WeatherSeed = 0xa55b1eed;                     // 0x64c1a4 (.data)

#pragma warning(disable: 4035)
// The random generator of the weather (in the FPU-free form of retail).
inline int WeatherRand(void)
{
    int r;

#ifdef DFSRC_NOASM
    {
        unsigned int ws = dfsrc_rol(dfsrc_rol((unsigned int)g_WeatherSeed, 11) + (unsigned int)g_WeatherSeed, 4) ^ 1;

        g_WeatherSeed = ws;
        r = (int)(ws & 0xffff);
    }
#else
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
#endif
    return r;
}

// x * x + y * y + z * z (16.16) with a 64-bit sum.
inline int WeatherDot3(int x, int y, int z)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(x, x, y, y, z, z, 16, 0);
#else
    __asm {
        mov eax, x
        imul x
        mov ebx, eax
        mov ecx, edx
        mov eax, y
        imul y
        add ebx, eax
        adc ecx, edx
        mov eax, z
        imul z
        add eax, ebx
        adc edx, ecx
        shrd eax, edx, 16
    }
#endif
}
#pragma warning(default: 4035)

// The integer square root, rounded by the FPU (objtype.h's ISqrt).
inline int WeatherSqrt(int n)
{
#ifdef DFSRC_NOASM
    n = dfsrc_isqrt(n);
#else
    __asm {
        fild n
        fsqrt
        fistp n
    }
#endif
    return n;
}

// 0x50e6f0: loads the models of the weather of the map.
void LoadWeatherModels(void)
{
    int size;

    if (!g_Rain && g_Sky.sun[0])
        g_Rain = LoadGpmModel(g_Sky.sun, &size);
    if (!g_Snow && g_Sky.glare[0]) {
        SetLoadFlags(0x300000, 0);
        g_Snow = LoadGpmModel(g_Sky.glare, &size);
    }
    if (!g_Splash && g_Sky.star[0]) {
        SetLoadFlags(0x300000, 0);
        g_Splash = LoadGpmModel(g_Sky.star, &size);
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

// 0x50e7f0 (near, the same size: retail loads normal.y before it stores
// the z argument of WeatherDot3; ours after. Tried: volatile stores or
// reads of each of x, y, z, the store of normal.z in the argument, a
// VECTOR pointer to the normal (another bias of the loop pointer). Wave
// 5: retail does load, shift, store for each part of the normal in
// sequence, then loads normal.y and normal.x again with plain loads, not
// z. Tried: no volatile (VC6 loads the three parts first), stores through
// an int pointer, stores to g_Splashes[i].normal, an inline function with
// the pointers of the two vectors, two VECTOR pointers: all worse): the
// splashes at random places around the eye, their sizes,
// their values and their normals.
void InitWeather(void)
{
    SPLASH *s;
    int y, d;
    int len, inv;
    int i;

    for (i = 0; i < 256; i++) {
        s = &g_Splashes[i];
        s->pos.x = (WeatherRand() - 0x8000) << 9;
        y = (WeatherRand() - 0x8000) << 9;
        *(volatile int *)&s->pos.y = y;
        d = (abs(s->pos.x) + abs(y)) >> 3;
        s->pos.z = ((WeatherRand() + 0x20000) << 6) - d;
        s->scale = (WeatherRand() & 0x3ff) + 0x3000;
        s->mask = 0x1f >> (WeatherRand() & 3);
        if ((s->base = WeatherRand() & 0xff) == 0)
            s->base = 1;
        d = 0xff - s->mask;
        if (s->base > d)
            s->base = d;
        *(volatile int *)&s->normal.x = s->pos.x >> 8;
        *(volatile int *)&s->normal.y = s->pos.y >> 8;
        s->normal.z = s->pos.z >> 8;
        len = WeatherSqrt(WeatherDot3(*(volatile int *)&s->normal.x, *(volatile int *)&s->normal.y, s->normal.z)) << 8;
        if (len) {
            inv = FixedDiv(0x10000, len);
            s->normal.x = FixedMul(s->normal.x, inv);
            *(volatile int *)&s->normal.y = FixedMul(s->normal.y, inv);
            s->normal.z = FixedMul(s->normal.z, inv);
        }
    }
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
        f = (0x640000 - g_Sky.sunfade) / 100;
        if (f < 0)
            g_WeatherFade = 0;
        else if (f > 0x10000)
            g_WeatherFade = 0x10000;
        else
            g_WeatherFade = f;
        DrawModels((DFINT)g_Rain->verts, &m);
    }
}

// 0x50eb00 (near: the order of the stores of eye.y and end.x before the
// call of TerrainFn543330; the permuter farm found the branch polarity of
// the MakeRay test and the order of eye.x and eye.z): the glare of the sun (the model g_Snow) in its direction
// from the eye. Each frame a ray to the sun from a point of four tests
// the terrain and the objects: g_SunBits keeps the last four results.
// The nearcheck STRING findings of DrawSun, DrawSunReflection and
// SunFlare are not strings: `mov $0x640000` is the integer 100 << 16
// (the fade of the sun), not an address.
void DrawSun(void)
{
    VECTOR d;
    D3DXMATRIX m;
    HITRAY ray;
    VECTOR eye;
    VECTOR end;
    int x;
    int n, t;

    SunDir(&d);
    FIdentity(&m);
    m._41 = -((d.y << 6) + g_EyePos.y) * (1.0f / 65536.0f);
    x = (d.x << 6) + g_EyePos.x;
    m._42 = ((d.z << 6) + g_EyePos.z) * (1.0f / 65536.0f);
    m._43 = x * (1.0f / 65536.0f);
    end.y = (d.y << 10) + g_EyePos.y;
    end.x = (d.x << 10) + g_EyePos.x;
    end.z = (d.z << 10) + g_EyePos.z;
    g_SunFrame++;
    eye.x = g_EyePos.x;
    eye.z = ((g_SunFrame & 3) + 2) * 0x8000 + g_EyePos.z;
    eye.y = g_EyePos.y;
    g_SunBits >>= 1;
    if (TerrainFn543330((DFINT)&eye, (DFINT)&end)) {
        eye.z = g_EyePos.z;
        if (g_SunFrame & 1)
            end.x += 0x20000;
        else
            end.x -= 0x20000;
        if (g_SunFrame & 2)
            end.z += 0x20000;
        else
            end.z -= 0x20000;
        if (MakeRay(&ray, &eye, &end, 0))
            g_SunBits |= 8;
        else {
            ray.from = g_PlayerState.player;
            if (RayObjectParts(g_Objects2, g_NumObjects2, &ray) && RayObjectParts(g_ObjectsB, g_NumObjectsB, &ray)
                && RayObjectParts(g_Objects, g_NumObjects, &ray))
                g_SunBits |= 8;
        }
    }
    n = 0;
    if (g_SunBits & 1)
        n = 0x40;
    if (g_SunBits & 2)
        n += 0x40;
    if (g_SunBits & 4)
        n += 0x40;
    if (g_SunBits & 8)
        n += 0x40;
    if (g_SunGlare < n)
        g_SunGlare += 0x10;
    else if (g_SunGlare > n)
        g_SunGlare -= 0x10;
    if (g_SunGlare && g_Snow) {
        TransformDir((MATRIX *)(g_Camera + 0xbc), &d, &d);
        if (d.x > 0) {
            t = FixedMul(d.x, d.x);
            n = FixedMul(t, t) >> 1;
        } else
            n = 0;
        n = ((g_SunGlare * n >> 8) * ((0x640000 - g_Sky.sunfade) >> 8)) / 25600;
        if (n < 0)
            g_WeatherFade = 0;
        else if (n > 0x10000)
            g_WeatherFade = 0x10000;
        else
            g_WeatherFade = n;
        DrawModels((DFINT)g_Snow->verts, &m);
    }
}

// near: 190 bytes, retail has 189 (73 and 72 instructions). The end
// point is a VECTOR (thus VC6 does not fold `end.x - eye.x`), the result
// is made in the copy of the eye and copied to out, and the height is the
// eye mirrored at the water (eye.z). Left: (1) retail loads the water
// level one time into edx (`lea (%edx,%edx,1),%esi; sub g_EyePos.z,%esi;
// sub depth,%esi`); ours keeps eye.z in edx and loads the water level two
// times. (2) Before the last product retail has `fxch %st(1)` (dz * f in
// the place of dz); ours multiplies in the place of f. Tried for (1): a
// volatile read of g_EyePos.z, the mirror statement before the copy of
// the eye, eye.z in place of the global, a partial copy of the eye (x and
// y only), a local for the water level. A VECTOR for the result (no change
// of the eye) gives retail's code for (1), but VC6 then reads eye.x and
// eye.y again from g_EyePos after the ftol calls. Tried for (2): f * dz,
// `h += ...`.
// 0x50edd0: where the line from the eye to the sun meets the water, depth
// under it.
int SunOnWater(int depth, VECTOR *out)
{
    VECTOR d, eye, end;
    int h;
    float dz, f;

    SunDir(&d);
    eye = g_EyePos;
    end.x = (d.x << 11) + eye.x;
    end.y = (d.y << 11) + eye.y;
    end.z = (d.z << 11) + eye.z;
    eye.z = g_Sky.water * 2 - g_EyePos.z - depth;
    h = eye.z;
    if (h < g_Sky.water) {
        dz = (float)(end.z - h);
        f = (g_Sky.water - h) / dz;
        eye.x += (int)((end.x - eye.x) * f);
        eye.y += (int)((end.y - eye.y) * f);
        eye.z = h + (int)(dz * f);
        *out = eye;
        return 1;
    }
    return 0;
}

// 0x50ee90 (near: retail computes x with m._41 and keeps it in its
// slot; ours computes it later, one byte more. The branch polarity of
// the MakeRay test is retail's, as in DrawSun): the glare of the reflection of the sun on
// the water (the model g_Snow, mirrored), with the tests of DrawSun from
// the point where the sun meets the water to the eye.
void DrawSunReflection(void)
{
    VECTOR eye;
    VECTOR d;
    D3DXMATRIX m;
    HITRAY ray;
    VECTOR far_;
    VECTOR w;
    int x, z;
    int n, t;

    eye.x = g_EyePos.x;
    eye.y = g_EyePos.y;
    eye.z = g_EyePos.z;
    SunDir(&d);
    far_.x = (d.x << 11) + g_EyePos.x;
    far_.y = (d.y << 11) + g_EyePos.y;
    far_.z = (d.z << 11) + g_EyePos.z;
    FIdentity(&m);
    x = (d.x << 7) + g_EyePos.x;
    m._41 = -((d.y << 7) + g_EyePos.y) * (1.0f / 65536.0f);
    z = g_EyePos.z - (d.z << 7);
    m._42 = z * (1.0f / 65536.0f);
    g_WaterFrame++;
    g_WaterBits >>= 1;
    m._43 = x * (1.0f / 65536.0f);
    if (SunOnWater((g_WaterFrame & 3) << 14, &w) && TerrainFn543330((DFINT)&w, (DFINT)&far_)) {
        if (g_WaterFrame & 1)
            w.x += 0x20000;
        else
            w.x -= 0x20000;
        if (g_WaterFrame & 2)
            w.z += 0x20000;
        else
            w.z -= 0x20000;
        if (MakeRay(&ray, &eye, &w, 0))
            g_WaterBits |= 8;
        else {
            ray.from = g_PlayerState.player;
            if (RayObjectParts(g_Objects2, g_NumObjects2, &ray) && RayObjectParts(g_ObjectsB, g_NumObjectsB, &ray)
                && RayObjectParts(g_Objects, g_NumObjects, &ray))
                g_WaterBits |= 8;
        }
    }
    n = 0;
    if (g_WaterBits & 1)
        n = 0x40;
    if (g_WaterBits & 2)
        n += 0x40;
    if (g_WaterBits & 4)
        n += 0x40;
    if (g_WaterBits & 8)
        n += 0x40;
    if (g_WaterGlare < n)
        g_WaterGlare += 0x10;
    else if (g_WaterGlare > n)
        g_WaterGlare -= 0x10;
    if (g_WaterGlare && g_Snow) {
        d.z = -d.z;
        TransformDir((MATRIX *)(g_Camera + 0xbc), &d, &d);
        if (d.x > 0) {
            t = FixedMul(d.x, d.x);
            n = FixedMul(t, t) - 0x7000;
        } else
            n = 0;
        n = ((n * g_WaterGlare >> 8) * ((0x640000 - g_Sky.sunfade) >> 8)) / 25600;
        if (n < 0)
            g_WeatherFade = 0;
        else if (n > 0x10000)
            g_WeatherFade = 0x10000;
        else
            g_WeatherFade = n;
        DrawModels((DFINT)g_Snow->verts, &m);
    }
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
        f = ((0x640000 - g_Sky.sunfade) >> 8) * 0xc000 / 25600;
        if (f < 0)
            g_WeatherFade = 0;
        else if (f > 0x10000)
            g_WeatherFade = 0x10000;
        else
            g_WeatherFade = f;
        DrawModels((DFINT)g_Snow->verts, &m);
    }
}

// 0x50f280 (near: retail copies v.y and v.z to a slot before the
// divisions and keeps scale in memory): the glare and the dark that the
// sun (i 0) or its reflection
// on the water (i 1) gives to the view: more when the view looks at it.
void SunFlare(int i, int *glare, int *dark)
{
    MATRIX m;
    VECTOR dir;
    VECTOR v;
    int scale;
    int g, k, f;

    if (i) {
        SunOnWater(0, &v);
        v.y -= g_EyePos.y;
        v.z -= g_EyePos.z;
        v.x -= g_EyePos.x;
        {
            float z = (float)v.z;
            float y = (float)v.y;
            float x = (float)v.x;
            int len = (int)sqrt(x * x + y * y + z * z);
            if (len) {
                v.x = FixedDiv(v.x, len);
                v.y = FixedDiv(v.y, len);
                v.z = FixedDiv(v.z, len);
                scale = g_WaterGlare;
            } else {
                v.z = 0;
                v.y = 0;
                v.x = 0;
                scale = g_WaterGlare;
            }
        }
    } else {
        SunDir(&v);
        scale = g_SunGlare;
    }
    InvertMatrix((MATRIX *)(g_Camera + 0xbc), &m);
    MatrixColumn0(&m, &dir);
    {
        int d = WeatherDot(&dir, &v);
        if (d > 0) {
            d = FixedMul(d, d);
            d = FixedMul(d, d);
            d = FixedMul(d, d) * scale >> 8;
            g = d * 0xc0 >> 16;
            if (g > 0xff)
                g = 0xff;
            k = (FixedMul(d, d) * scale >> 8) * 40 >> 16;
            if (k > 40)
                k = 40;
        } else {
            g = 0;
            k = 0;
        }
    }
    f = (0x640000 - g_Sky.sunfade) >> 8;
    *glare = f * g / 25600;
    *dark = f * k / 25600;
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
    if (g_Sky.water) {
        SunFlare(1, &glare2, &dark2);
        glare += glare2;
        dark += dark2;
    }
    if (glare > 2) {
        if (glare > 255)
            glare = 255;
        DrawViewQuad((DFINT)&g_Viewport, g_9f36dc, g_9f36e0, (glare << 24) + 0xffffff, 1);
    }
    if (dark > 0) {
        if (dark > 40)
            dark = 40;
        t = (dark * 3) >> 1;
        g_Sky.fades[9].color = 0x404040 - t * 0x10101;
        StartColorFade(&g_Sky.fades[9], 8);
    } else if (g_Sky.fades[9].color != 0x404040) {
        g_Sky.fades[9].color = 0x404040;
        StartColorFade(&g_Sky.fades[9], 0x7c);
    }
}

#define g_EyeAngle (*(VECTOR *)(g_Camera + 0x10))           // 0x715940
#define g_ViewFMatrix (*(D3DXMATRIX *)(g_Camera + 0xfc))     // 0x715a2c

extern "C" {
void FPlaceMatrixEx(D3DXMATRIX *m, PLACE *place, int scale); // 0x55dcd0 (fixmath.cpp)
D3DXMATRIX *FMulMatrix(D3DXMATRIX *a, D3DXMATRIX *b);        // 0x55d780 (fixmath.cpp)
void DrawRainSplashes(void);
}


// 0x50f5a0: the splashes that face the sun less than 0.98: each at its
// place from the eye, its value a random step towards base.
// near: one operand pair is left (442 bytes, retail 441). At 0x50f68f
// retail loads the x of the eye into eax and adds the x of the splash
// from memory (`mov 0x715934,%eax` ... `add (%ebx),%eax`); ours loads the
// x of the splash and adds the x of the eye. Tried for that sum: the two
// orders of the operands, `=` then `+=`, a copy of the eye position
// (`p.pos = g_EyePos`, a local VECTOR, three int locals), casts
// (unsigned, int pointers), g_Splashes[i] without the macro. Wave 4
// found the other forms: an index loop (retail compares with `jl`), the
// length in a second local (`n = len << 8`), model set after the test,
// the angles before the position. Wave 6 (no change): the x sum alone
// with the operands in the other order and the y and z sums alone, an
// inline function for the three sums (pointers to the two vectors, in the
// two orders), the camera as a structure with VECTOR members.
void DrawRainSplashes(void)
{
    CModel *model;
    VECTOR sun;
    PLACE p;
    D3DXMATRIX m;
    int r;

    if (!g_Splash)
        return;
    model = g_Splash;
    SunDir(&sun);
    {
        int len;

#ifdef DFSRC_NOASM
        len = dfsrc_isqrt(dfsrc_dot3_shr(sun.x, sun.x, sun.y, sun.y, sun.z, sun.z, 16, 0));
#else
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
#endif
        int n;

        n = len << 8;
        if (n) {
#ifdef DFSRC_NOASM
            n = (int)(((int64_t)1 << 32) / n);
            sun.x = (int)(unsigned int)(((int64_t)sun.x * n) >> 16);
            sun.y = (int)(unsigned int)(((int64_t)sun.y * n) >> 16);
            sun.z = (int)(unsigned int)(((int64_t)sun.z * n) >> 16);
#else
            __asm {
                mov eax, 0x10000
                mov ecx, n
                cdq
                shld edx, eax, 16
                shl eax, 16
                idiv ecx
                mov n, eax
                mov eax, sun.x
                imul n
                shrd eax, edx, 16
                mov sun.x, eax
                mov eax, sun.y
                imul n
                shrd eax, edx, 16
                mov sun.y, eax
                mov eax, sun.z
                imul n
                shrd eax, edx, 16
                mov sun.z, eax
            }
#endif
        }
    }
    {
        int i;

        for (i = 0; i < 256; i++) {
#define s (&g_Splashes[i])
            if (WeatherDot(&s->normal, &sun) <= 0xfae1) {
                p.angle.x = g_EyeAngle.x;
                p.angle.y = g_EyeAngle.y;
                p.angle.z = 0;
                p.pos.x = g_EyePos.x + s->pos.x;
                p.pos.y = g_EyePos.y + s->pos.y;
                p.pos.z = g_EyePos.z + s->pos.z;
#ifdef DFSRC_NOASM
                {
                    unsigned int ws = dfsrc_rol(dfsrc_rol((unsigned int)g_WeatherSeed, 11) + (unsigned int)g_WeatherSeed, 4) ^ 1;

                    g_WeatherSeed = ws;
                    r = (int)(ws & 0xffff);
                }
#else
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
#endif
                s->value = ((s->mask & r) + s->base + s->value) >> 1;
                FPlaceMatrixEx(&m, &p, s->scale);
                m = *FMulMatrix(&g_ViewFMatrix, &m);
                DrawModels((DFINT)model->verts, &m);
            }
#undef s
        }
    }
}

extern int g_Unknown9f3720;                                  // 0x9f3720 (gameloop.cpp), a count of frames
extern "C" {
void PlaceMatrixEx(MATRIX *m, PLACE *place, int scale);      // 0x55f260 (game.h)
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0 (fixmath.cpp)
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160 (fixmath.cpp)
int RayFaces(OBJECT *list, int n, HITRAY2 *ray);         // 0x48ff40
}
#define g_ViewMatrix (*(MATRIX *)(g_Camera + 0xbc))          // 0x7159ec
#define g_ViewNear (*(int *)(g_Camera + 0x78))               // 0x7159a8

// 0x50f760: the glares of the lights of the object: each user point "L"
// of the model that the eye sees (no object on the line to it) gets the
// model upl.3di, faded with the distance. Bit 0 of the byte +0x1f of the
// point keeps the last test. Retail bug: the cases of the jitter have no
// break; only the frames 3 move the point (y - 0x200).
void DrawLightGlares(OBJECT *obj, CModel *model)
{
    VECTOR v;
    USERPOINT *pt;
    int inv;
    int vis;
    PLACE p;
    int i;
    int dz;
    int dx;
    int dy;
    HITRAY2 ray;
    MATRIX m;
    D3DXMATRIX m2;
    int len;
    int a;
    int nx, ny, nz;

    pt = model->points;
    if (!pt || !g_Upl)
        return;
    if (obj->unknown12c)
        PlaceMatrixEx(&m, &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(&m, &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(&m, &obj->place);
    for (i = 0; i < model->numpoints; i++, pt++) {
        if (pt->unknown00[0x1c] != 'L' || pt->unknown00[0x1d])
            continue;
        v = pt->pos;
        TransformPoint(&m, &v, &v);
        switch (g_Unknown9f3720 & 3) {
#ifdef DFSRC_MODERN
        case 0:         // one move for each frame (RETAIL_BUGS.md)
            v.x += 0x200;
            break;
        case 1:
            v.x -= 0x200;
            break;
        case 2:
            v.y += 0x200;
            break;
#else
        case 0:
            v.x += 0x200;
        case 1:
            v.x -= 0x200;
        case 2:
            v.y += 0x200;
#endif
        case 3:
            v.y -= 0x200;
        }
        dx = v.x - g_EyePos.x;
        dy = v.y - g_EyePos.y;
        dz = v.z - g_EyePos.z;
        len = WeatherDot3(dx, dy, dz);
        if (len > 0x800000)
            len = WeatherSqrt(len) << 8;
        else
            len = WeatherSqrt(len << 8) << 4;
        if (!len || len > 0x300000)
            continue;
        vis = 0xff;
        if (len > 0x5000) {
            inv = FixedDiv(0x10000, len);
            nx = FixedMul(dx, inv);
            ny = FixedMul(dy, inv);
            nz = FixedMul(dz, inv);
            ray.start = g_EyePos;
            ray.end.x = v.x - (nx >> 2);
            ray.end.y = v.y - (ny >> 2);
            ray.end.z = v.z - (nz >> 2);
            ray.dir.x = nx;
            ray.dir.y = ny;
            ray.dir.z = nz;
            ray.len = len - 0x4000;
            ray.from = 0;
            ray.to = 0;
            ray.fromholder = 0;
            ray.toholder = 0;
            if (ray.start.x < ray.end.x) {
                ray.min.x = ray.start.x;
                ray.max.x = ray.end.x;
            } else {
                ray.min.x = ray.end.x;
                ray.max.x = ray.start.x;
            }
            if (ray.start.y < ray.end.y) {
                ray.min.y = ray.start.y;
                ray.max.y = ray.end.y;
            } else {
                ray.min.y = ray.end.y;
                ray.max.y = ray.start.y;
            }
            if (ray.start.z < ray.end.z) {
                ray.min.z = ray.start.z;
                ray.max.z = ray.end.z;
            } else {
                ray.min.z = ray.end.z;
                ray.max.z = ray.start.z;
            }
            if (!RayFaces(g_Objects2, g_NumObjects2, &ray))
                vis = 0;
        }
        pt->unknown00[0x1f] = pt->unknown00[0x1f] << 1 | vis & 1;
        a = (pt->unknown00[0x1f] & 1) * 0xff;
        if (a < 0x20)
            continue;
        p.pos = v;
        p.angle.x = 0;
        p.angle.y = 0;
        p.angle.z = 0;
        FPlaceMatrixEx(&m2, &p, 0x4000);
        TransformPoint(&g_ViewMatrix, &v, &v);
        if (v.x <= g_ViewNear)
            continue;
        a = (FixedDiv(0x8000, v.x) * 3 >> 9) * a;
        if (a < 0)
            g_WeatherFade = 0;
        else if (a > 0x10000)
            g_WeatherFade = 0x10000;
        else
            g_WeatherFade = a;
        DrawModels((DFINT)g_Upl->verts, &m2);
    }
}
