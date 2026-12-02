// sky.cpp -- the sky: the clouds (cld_day1.pcx), the sun (fsun.3di), the
// settings of the sky, the fog, the water and the terrain colours
// (SKYINFO, render1.h). Reconstructed for dfsrc from dfbhd.exe
// (0x4f43e0..0x4f6150). The name of the file is ours.

#include <stdlib.h>
#include <string.h>
#include "render1.h"
#include "tokfile.h"

SKYINFO g_Sky;                                               // 0xb63320
int g_LastFogEnd;                                            // 0xb62f10
int g_LastLodDist;                                           // 0xb62f14

int g_SkyLoadArg;                                            // 0xb63dec

extern "C" {
void SetLodDist(int d);                                      // 0x543540 (tiles.cpp)
void SetExtension(char *name, char *ext);                    // 0x4c5f90 (tokfile.cpp)
int ParseFile(char *file, PARSEFN fn, int magic);            // 0x4c6230 (tokfile.cpp)
int file_ExistsEx(char *name);                               // 0x564200 (nlib.h)
int ParseSky(TOKENS *tokens, int line);                      // 0x4f4690
}

// 0x4f43e0: the default settings of the sky. near: retail puts the
// colour 0xc0c0ff and the zeros in ecx, ours in eax.
void InitSky(void)
{
    memset(&g_Sky, 0, sizeof(g_Sky));
    g_Sky.fades[8].base = 0x404040;
    g_Sky.fades[9].base = 0x404040;
    g_Sky.fades[1].base = 0x808080;
    g_Sky.unknown05c = 0x808080;
    g_Sky.unknown24c = 0x808080;
    g_Sky.unknown250 = 0x808080;
    g_Sky.fades[3].base = 0xc0c0ff;
    g_Sky.fades[4].base = 0xc0c0ff;
    g_Sky.unknown27c = 0;
    g_Sky.unknownac8 = 0;
    g_Sky.unknown298 = 0x4000000;
    g_Sky.unknownabc = 0x4000000;
    g_Sky.fades[7].base = 0x202020;
    g_Sky.fades[5].base = 0x646440;
    g_Sky.fades[6].base = 0x404064;
    g_Sky.fades[0].base = 0x333640;
    g_Sky.fades[2].base = 0x2e1a1a;
    g_Sky.unknown248 = 0xffffff;
    g_Sky.unknown254 = 0x4080c0;
    g_Sky.unknown258 = 0x308080;
    g_Sky.unknownac0 = 0x500000;
    g_Sky.fogmode = 1;
    g_Sky.unknown2b0 = 0x100;
    g_Sky.unknownac4 = 200;
    g_Sky.unknown050 = 60;
    strcpy(g_Sky.lodtex, "cld_day1.pcx");
    strcpy(g_Sky.lodtex2, "cld_day1b.pcx");
    strcpy(g_Sky.sun, "fsun.3di");
    strcpy(g_Sky.glare, "fglare.3di");
    strcpy(g_Sky.star, "fstar.3di");
}

// 0x4f4580: the settings of the terrain (.trn) and of the environment
// (.env), when they are given.
int LoadSky(char *trn, char *env, int arg)
{
    char name[0x50];

    g_SkyLoadArg = arg;
    if (trn) {
        strcpy(name, trn);
        SetExtension(name, "trn");
        if (!file_ExistsEx(name))
            return -1;
        if (ParseFile(name, ParseSky, 0))
            return -1;
    }
    if (env && strlen(env)) {
        strcpy(name, env);
        SetExtension(name, "env");
        if (!file_ExistsEx(name))
            return -1;
        if (ParseFile(name, ParseSky, 0))
            return -1;
    }
    return 0;
}

// 0x4f6110
void SetSky(SKYINFO *sky)
{
    g_Sky = *sky;
}

// 0x4f6130
void GetSky(SKYINFO *sky)
{
    *sky = g_Sky;
}

// 0x4f4f80: start a fade at the colour (the components << 20, red, green,
// blue, then alpha).
void InitColorFade(COLORFADE *f)
{
    DWORD c;

    c = f->color;
    f->cur = c;
    f->v[2] = ((unsigned char *)&c)[2] << 20;
    f->v[1] = ((unsigned char *)&c)[1] << 20;
    f->v[0] = ((unsigned char *)&c)[0] << 20;
    f->v[3] = ((unsigned char *)&c)[3] << 20;
    f->time = 0;
    f->d[3] = 0x2800000;
    f->d[2] = 0x2800000;
    f->d[1] = 0x2800000;
    f->d[0] = 0x2800000;
}

// 0x4f4ff0: the colours of the sky back to those of the mission.
void ResetSkyColors(void)
{
    g_Sky.fades[3].color = g_Sky.fades[3].base;
    g_Sky.fades[4].color = g_Sky.fades[4].base;
    g_Sky.fades[5].color = g_Sky.fades[5].base;
    g_Sky.fades[6].color = g_Sky.fades[6].base;
    g_Sky.fades[7].color = g_Sky.fades[7].base;
    g_Sky.fades[0].color = g_Sky.fades[0].base;
    g_Sky.fades[1].color = g_Sky.fades[1].base;
    g_Sky.fades[8].color = g_Sky.fades[8].base;
    g_Sky.fades[9].color = g_Sky.fades[9].base;
    g_Sky.fades[2].color = g_Sky.fades[2].base;
    g_Sky.unknown274 = g_Sky.unknown27c;
    g_Sky.unknown284 = g_Sky.unknownac0;
    g_Sky.unknown268 = g_Sky.unknownabc;
    g_Sky.unknown28c = g_Sky.unknownac4;
    g_Sky.unknown294 = g_Sky.unknownac8;
    g_Sky.unknown29c = 0;
    g_Sky.unknown2a8 = 0;
    g_Sky.unknown2ac = 0;
    g_Sky.unknown2a4 = 0;
    g_Sky.unknown2a0 = 0;
    g_Sky.unknown2b4 = 0x12333333;
}

extern "C" void Unknown4f56e0(void);                         // 0x4f56e0

// 0x4f50c0: the fades of the sky start at their colours, the values of
// the sky are at their targets, and the sky runs 255 frames. VC6 inlines
// the first seven InitColorFade and calls the last three (only with the
// byte reads of InitColorFade written as casts: the union form makes it
// larger, and VC6 inlines six).
void Unknown4f50c0(void)
{
    int i;

    InitColorFade(&g_Sky.fades[3]);
    InitColorFade(&g_Sky.fades[4]);
    InitColorFade(&g_Sky.fades[5]);
    InitColorFade(&g_Sky.fades[6]);
    InitColorFade(&g_Sky.fades[7]);
    InitColorFade(&g_Sky.fades[0]);
    InitColorFade(&g_Sky.fades[1]);
    InitColorFade(&g_Sky.fades[2]);
    InitColorFade(&g_Sky.fades[8]);
    InitColorFade(&g_Sky.fades[9]);
    g_Sky.unknown280 = g_Sky.unknown284;
    g_Sky.unknown270 = g_Sky.unknown274;
    g_Sky.unknown26c = 0x3e80000;
    g_Sky.loddist = g_Sky.unknown28c;
    g_Sky.unknown290 = g_Sky.unknown294;
    g_Sky.hullmargin = g_Sky.unknown268;
    g_LastFogEnd = 0;
    g_LastLodDist = 0;
    for (i = 0; i < 255; i++)
        Unknown4f56e0();
}

// 0x4f5450: the fog and the distance of the far terrain, when they
// changed, and the colour of the fog as the back colour.
void ApplySkyFog(void)
{
    if (g_Sky.hullmargin != g_LastFogEnd) {
        SetGameFog(0.5f, g_Sky.hullmargin * (1.0f / 65536), g_Sky.fogmode);
        g_LastFogEnd = g_Sky.hullmargin;
    }
    if (g_Sky.loddist != g_LastLodDist) {
        SetLodDist(g_Sky.loddist);
        g_LastLodDist = g_Sky.loddist;
    }
    Ghw_SetBackColor(g_Sky.fades[3].cur);
}

// 0x4f54c0: the steps of a fade to its colour in the frames time.
void StartColorFade(COLORFADE *f, int time)
{
    union {
        DWORD c;
        unsigned char b[4];
    } u;
    int c[4];
    int half;

    u.c = f->color;
    if (!time)
        time = 1;
    c[0] = u.b[0] << 20;
    c[2] = u.b[2] << 20;
    c[1] = u.b[1] << 20;
    c[3] = u.b[3] << 20;
    half = time >> 1;
    f->d[2] = abs(half - f->v[2] + c[2]) / time;
    f->d[1] = abs(half - f->v[1] + c[1]) / time;
    f->d[0] = abs(half - f->v[0] + c[0]) / time;
    f->d[3] = abs(half - f->v[3] + c[3]) / time;
}

// 0x4f5570: a step of a fade to its colour (an eighth of the rest, at
// most the step of StartColorFade), and its colour now: the sum of its
// colour and of its base, times the colour of the next fade (of the sun
// for fades[8]; grey for fades[9]) and the light of the sky (MMX).
// near: registers (retail keeps the colour in edx and d0 there, d3 in
// esi; ours the reverse).
void UpdateColorFade(COLORFADE *f)
{
    union {
        DWORD c;
        unsigned char b[4];
    } u;
    int d1, d2, d3, d0;

    u.c = f->color;
    d2 = (u.b[2] << 20) - f->v[2];
    d0 = (u.b[0] << 20) - f->v[0];
    d1 = (u.b[1] << 20) - f->v[1];
    d3 = (u.b[3] << 20) - f->v[3];
    d2 >>= 3;
    d1 >>= 3;
    d0 >>= 3;
    d3 >>= 3;
    if (d2 > f->d[2])
        d2 = f->d[2];
    if (d2 < -f->d[2])
        d2 = -f->d[2];
    if (d1 > f->d[1])
        d1 = f->d[1];
    if (d1 < -f->d[1])
        d1 = -f->d[1];
    if (d0 > f->d[0])
        d0 = f->d[0];
    if (d0 < -f->d[0])
        d0 = -f->d[0];
    if (d3 > f->d[3])
        d3 = f->d[3];
    if (d3 < -f->d[3])
        d3 = -f->d[3];
    f->v[2] += d2;
    f->v[1] += d1;
    f->v[0] += d0;
    f->v[3] += d3;
    u.b[2] = (f->v[2] + 0x80000) >> 20;
    u.b[0] = (f->v[0] + 0x80000) >> 20;
    u.b[1] = (f->v[1] + 0x80000) >> 20;
    u.b[3] = (f->v[3] + 0x80000) >> 20;
    f->cur = u.c;
    __asm {
        mov eax, 0x8000
        mov esi, f
        mov edi, offset g_Sky + 0x1e0
        mov ebx, 0x404040
        cmp esi, edi
        jne not8
        mov edi, offset g_Sky + 0x210
not8:
        movd mm4, [edi + 4]
        cmp esi, offset g_Sky + 0x210
        jne not9
        movd mm4, ebx
not9:
        sub eax, g_Sky.unknown2a0
        jae pos
        xor eax, eax
pos:
        movd mm2, [esi + 8]
        movd mm3, [esi + 4]
        movd mm6, eax
        pxor mm5, mm5
        paddusb mm3, mm2
        punpcklwd mm6, mm6
        punpckldq mm6, mm6
        punpcklbw mm4, mm5
        punpcklbw mm3, mm5
        psrlw mm6, 4
        pmullw mm3, mm4
        psrlw mm3, 1
        pmulhw mm3, mm6
        packuswb mm3, mm3
        movd [esi + 4], mm3
        emms
    }
}

// 0x4f6080: the point where the line a-b crosses the water level (out is
// not changed when it does not cross it). near: retail keeps the point b
// in stack slots and the differences in the slots of the parameters.
void WaterCross(VECTOR *a, VECTOR *b, VECTOR *out)
{
    int ax, ay, az, bx, by, bz, dx, dy, dz;
    int h;

    ax = a->x;
    ay = a->y;
    az = a->z;
    bx = b->x;
    by = b->y;
    bz = b->z;
    dx = bx - ax;
    dy = by - ay;
    dz = bz - az;

    if (dz < 0) {
        ax = bx;
        ay = by;
        az = bz;
        dx = -dx;
        dy = -dy;
        dz = -dz;
    }
    h = g_Sky.water - az;
    if (h >= 0 && h <= dz && dz) {
        out->z = g_Sky.water;
        out->x = dx * h / dz + ax;
        out->y = dy * h / dz + ay;
    }
}
