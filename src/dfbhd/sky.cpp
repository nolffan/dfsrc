// sky.cpp -- the sky: the clouds (cld_day1.pcx), the sun (fsun.3di), the
// settings of the sky, the fog, the water and the terrain colours
// (SKYINFO, render1.h). Reconstructed for dfsrc from dfbhd.exe
// (0x4f43e0..0x4f6150). The name of the file is ours.

#include "dfint.h"
#include <stdlib.h>
#include <string.h>
#include "render1.h"
#include "tokfile.h"

SKYINFO g_Sky;                                               // 0xb63320
int g_LastFogEnd;                                            // 0xb62f10
int g_LastLodDist;                                           // 0xb62f14
int g_SkyNoiseVel;                                           // 0xb62f0c
int g_SkyNoise;                                              // 0xb62f18
int g_SkyNoiseLevel;                                         // 0xb63df0
int g_SkyNoisePos;                                           // 0xb63df4

DFINT g_SkyLoadArg;                                            // 0xb63dec, the PARSEFN of the caller of LoadSky
extern int g_9f22cc;                                         // 0x9f22cc, the time of day (1 dawn .. 4 night)

extern "C" {
void SetLodDist(int d);                                      // 0x543540 (tiles.cpp)
void SetExtension(char *name, char *ext);                    // 0x4c5f90 (tokfile.cpp)
int ParseFile(char *file, PARSEFN fn, int magic);            // 0x4c6230 (tokfile.cpp)
int file_ExistsEx(char *name);                               // 0x564200 (nlib.h)
int ParseSky(TOKENS *tokens, int line);                      // 0x4f4690
void PlayBankSoundEx(DFINT sound, int distance, int pan);      // 0x4be350 (dbf.cpp)
void SetLightColor(int color);                               // 0x50ddd0 (render.h)
}
struct OBJECT;
struct PLAYERSTATE;
extern OBJECT *g_Objects;                                    // 0x715900
extern int g_NumObjects;                                     // 0x683f10
extern int g_9f2194;                                         // 0x9f2194, the sound is on
extern DFINT g_Snd_THUNDER;                                    // 0xa02128 (dbf.cpp)
extern PLAYERSTATE g_PlayerState;                            // 0x96c290 (player.cpp)

#ifndef FIELD
#define FIELD(p, offset, type) (*(type *)((char *)(p) + (offset))) // as world.h
#endif

// The size of an OBJECT (object.h).
#define SKY_OBJSIZE 0x29c

#ifdef DFSRC_NOASM
// The next random value of the sky (0..0xfff) into r: the seed is
// unknown2b4 (the C version of the assembly below).
#define SKYRAND(r) do { \
    unsigned int sk_e = dfsrc_rol((unsigned int)g_Sky.unknown2b4, 9); \
    sk_e += (sk_e & 0x80000000u) ? 0x1abb09u : 0; \
    g_Sky.unknown2b4 = (int)sk_e; \
    (r) = (int)(sk_e & 0xfff); \
} while (0)

// The flash of a lightning of the brightness k (0..255) (the C version of
// the MMX below): the colour of the lightning, times k, >> 9 for the fog
// and the sky fog (fades[3], [4]), none for the sun ([5]), >> 8 for the
// sky ([6]), >> 10 for the ground ([7]), in each fade's +0x08.
static void SkyFlash(int k)
{
    unsigned char l[4], b8[4], b9[4], b10[4];
    int i, zero = 0;

    memcpy(l, &g_Sky.lightning, 4);
    for (i = 0; i < 4; i++) {
        unsigned int p = ((unsigned int)l[i] * (unsigned int)(k & 0xff)) & 0xffff;

        b8[i] = (unsigned char)(p >> 8);
        b9[i] = (unsigned char)(p >> 9);
        b10[i] = (unsigned char)(p >> 10);
    }
    memcpy(&g_Sky.fades[3].time, b9, 4);
    memcpy(&g_Sky.fades[4].time, b9, 4);
    memcpy(&g_Sky.fades[5].time, &zero, 4);
    memcpy(&g_Sky.fades[6].time, b8, 4);
    memcpy(&g_Sky.fades[7].time, b10, 4);
}
#define SKYFLASH(k) SkyFlash(k)
#else
// The next random value of the sky (0..0xfff) into r: the seed is
// unknown2b4 (in assembly, as retail).
#define SKYRAND(r) __asm { \
    __asm push eax \
    __asm push edx \
    __asm mov eax, g_Sky.unknown2b4 \
    __asm rol eax, 9 \
    __asm mov edx, eax \
    __asm sar edx, 31 \
    __asm and edx, 0x1abb09 \
    __asm add eax, edx \
    __asm mov g_Sky.unknown2b4, eax \
    __asm and eax, 0xfff \
    __asm mov r, eax \
    __asm pop edx \
    __asm pop eax \
}

// The flash of a lightning of the brightness k (0..255): the colour of
// the lightning, times k, is added to the fog, the sky fog (a half), the
// sky and the ground (a quarter); the sun gets none.
#define SKYFLASH(k) __asm { \
    __asm movd mm7, k \
    __asm pxor mm5, mm5 \
    __asm movd mm4, g_Sky.lightning \
    __asm punpcklbw mm7, mm5 \
    __asm punpcklwd mm7, mm7 \
    __asm punpcklbw mm4, mm5 \
    __asm punpckldq mm7, mm7 \
    __asm pmullw mm4, mm7 \
    __asm movq mm5, mm4 \
    __asm movq mm6, mm4 \
    __asm psrlw mm4, 8 \
    __asm psrlw mm5, 9 \
    __asm psrlw mm6, 10 \
    __asm pxor mm7, mm7 \
    __asm packuswb mm4, mm4 \
    __asm packuswb mm5, mm5 \
    __asm packuswb mm6, mm6 \
    __asm movd dword ptr [g_Sky + 0x0f8], mm5 \
    __asm movd dword ptr [g_Sky + 0x128], mm5 \
    __asm movd dword ptr [g_Sky + 0x158], mm7 \
    __asm movd dword ptr [g_Sky + 0x188], mm4 \
    __asm movd dword ptr [g_Sky + 0x1b8], mm6 \
    __asm emms \
}
#endif

// 0x4f43e0: the default settings of the sky. near (416 of 412 bytes):
// retail puts the colour 0xc0c0ff and the zeros in ecx, ours in eax; ours
// also sets ecx to -1 (for the strcpy) just after the memset, retail just
// before the strcpy. Tried: chained assignments (both orders), a block
// local for the colour and the zero. Wave 6, without result (the code
// does not change): chains for only the two pairs or for only the other
// groups, a local that gets the colour and then the zero, the second
// store from the first field, the two pairs after or before the other
// groups. Retail also has the `xor %eax,%eax` of the memset after the
// pushes of esi and edi (0x4f43e2); ours has it before them.
void InitSky(void)
{
    memset(&g_Sky, 0, sizeof(g_Sky));
    g_Sky.fades[8].base = 0x404040;
    g_Sky.fades[9].base = 0x404040;
    g_Sky.fades[1].base = 0x808080;
    g_Sky.lightning = 0x808080;
    g_Sky.unknown24c = 0x808080;
    g_Sky.unknown250 = 0x808080;
    g_Sky.fades[3].base = 0xc0c0ff;
    g_Sky.fades[4].base = 0xc0c0ff;
    g_Sky.unknown27c = 0;
    g_Sky.unknownac8 = 0;
    g_Sky.fogdistmax = 0x4000000;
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
int LoadSky(char *trn, char *env, DFINT arg)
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

// 0x4f4690: a line of a .trn or .env file (after the parser of the caller
// of LoadSky, when it has one). A retail bug: the tests of "timeofday" are
// the wrong way: each value other than "dawn" gives 1, and "dawn" gives 2.
int ParseSky(TOKENS *tokens, int line)
{
    int r, g, b;

    if (!tokens)
        return 0;
    if (g_SkyLoadArg && ((PARSEFN)g_SkyLoadArg)(tokens, line))
        return 0;
    if (!_stricmp(tokens->token[0], "sun_rgb")) {
        g_Sky.fades[5].base = atoi(tokens->token[1]) << 16;
        g_Sky.fades[5].base += atoi(tokens->token[2]) << 8;
        g_Sky.fades[5].base += atoi(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "ambient_rgb") || !_stricmp(tokens->token[0], "ground_rgb")) {
        g_Sky.fades[7].base = atoi(tokens->token[1]) << 16;
        g_Sky.fades[7].base += atoi(tokens->token[2]) << 8;
        g_Sky.fades[7].base += atoi(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "sky_rgb")) {
        g_Sky.fades[6].base = atoi(tokens->token[1]) << 16;
        g_Sky.fades[6].base += atoi(tokens->token[2]) << 8;
        g_Sky.fades[6].base += atoi(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "lightning_rgb")) {
        g_Sky.lightning = atoi(tokens->token[1]) << 16;
        g_Sky.lightning += atoi(tokens->token[2]) << 8;
        g_Sky.lightning += atoi(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "cloud_rgb")) {
        g_Sky.fades[1].base = atoi(tokens->token[1]) << 16;
        g_Sky.fades[1].base += atoi(tokens->token[2]) << 8;
        g_Sky.fades[1].base += atoi(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "ceiling_rgb")) {
        g_Sky.fades[0].base = atoi(tokens->token[1]) << 16;
        g_Sky.fades[0].base += atoi(tokens->token[2]) << 8;
        g_Sky.fades[0].base += atoi(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "floor_rgb")) {
        g_Sky.fades[2].base = atoi(tokens->token[1]) << 16;
        g_Sky.fades[2].base += atoi(tokens->token[2]) << 8;
        g_Sky.fades[2].base += atoi(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "terrain_rgb")) {
        r = atoi(tokens->token[1]);
        g = atoi(tokens->token[2]);
        b = atoi(tokens->token[3]);
        g_Sky.unknown248 = (((r << 8) + g) << 8) + b;
        r = r ? 0x7f80 / r : 0x80;
        g = g ? 0x7f80 / g : 0x80;
        b = b ? 0x7f80 / b : 0x80;
        if (r > 255)
            r = 255;
        if (g > 255)
            g = 255;
        if (b > 255)
            b = 255;
        g_Sky.unknown24c = (((r << 8) + g) << 8) + b;
    } else if (!_stricmp(tokens->token[0], "vertex_rgb")) {
        g_Sky.unknown250 = atoi(tokens->token[1]) << 16;
        g_Sky.unknown250 += atoi(tokens->token[2]) << 8;
        g_Sky.unknown250 += atoi(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "water_rgb")) {
        g_Sky.unknown254 = atoi(tokens->token[1]) << 16;
        g_Sky.unknown254 += atoi(tokens->token[2]) << 8;
        g_Sky.unknown254 += atoi(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "murk_rgb")) {
        g_Sky.unknown258 = atoi(tokens->token[1]) << 16;
        g_Sky.unknown258 += atoi(tokens->token[2]) << 8;
        g_Sky.unknown258 += atoi(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "sun_slope")) {
        g_Sky.unknown050 = atoi(tokens->token[1]);
    } else if (!_stricmp(tokens->token[0], "sky_height")) {
        g_Sky.unknownac4 = atoi(tokens->token[1]) << 16;
    } else if (!_stricmp(tokens->token[0], "sky_speed")) {
        g_Sky.unknownac8 = atoi(tokens->token[1]) << 10;
    } else if (!_stricmp(tokens->token[0], "water_height")) {
        g_Sky.water = atoi(tokens->token[1]) << 15;
    } else if (!_stricmp(tokens->token[0], "water_opacity")) {
        g_Sky.unknown058 = (int)(atof(tokens->token[1]) * 65536.0);
    } else if (!_stricmp(tokens->token[0], "sky_map1")) {
        strcpy(g_Sky.lodtex, tokens->token[1]);
        SetExtension(g_Sky.lodtex, "pcx");
    } else if (!_stricmp(tokens->token[0], "sky_map2")) {
        strcpy(g_Sky.lodtex2, tokens->token[1]);
        SetExtension(g_Sky.lodtex2, "pcx");
    } else if (!_stricmp(tokens->token[0], "fog_level")) {
        g_Sky.unknownabc = atoi(tokens->token[1]) << 16;
    } else if (!_stricmp(tokens->token[0], "fog_type")) {
        g_Sky.fogmode = atoi(tokens->token[1]);
    } else if (!_stricmp(tokens->token[0], "fog_rgb")) {
        g_Sky.fades[3].base = atoi(tokens->token[1]) << 16;
        g_Sky.fades[3].base += atoi(tokens->token[2]) << 8;
        g_Sky.fades[3].base += atoi(tokens->token[3]);
        if (g_Sky.fades[4].base == 0xc0c0ff)
            g_Sky.fades[4].base = g_Sky.fades[3].base;
    } else if (!_stricmp(tokens->token[0], "skyfog_rgb")) {
        g_Sky.fades[4].base = atoi(tokens->token[1]) << 16;
        g_Sky.fades[4].base += atoi(tokens->token[2]) << 8;
        g_Sky.fades[4].base += atoi(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "sun_3di")) {
        strcpy(g_Sky.sun, tokens->token[1]);
    } else if (!_stricmp(tokens->token[0], "glare_3di")) {
        strcpy(g_Sky.glare, tokens->token[1]);
    } else if (!_stricmp(tokens->token[0], "star_3di")) {
        strcpy(g_Sky.star, tokens->token[1]);
    } else if (!_stricmp(tokens->token[0], "timeofday")) {
#ifdef DFSRC_MODERN
        // the tests the right way (RETAIL_BUGS.md)
        if (!_stricmp(tokens->token[1], "dawn"))
            g_9f22cc = 1;
        else if (!_stricmp(tokens->token[1], "day"))
            g_9f22cc = 2;
        else if (!_stricmp(tokens->token[1], "dusk"))
            g_9f22cc = 3;
        else
            g_9f22cc = !_stricmp(tokens->token[1], "night") ? 4 : 0;
#else
        if (_stricmp(tokens->token[1], "dawn"))
            g_9f22cc = 1;
        else if (_stricmp(tokens->token[1], "day"))
            g_9f22cc = 2;
        else if (_stricmp(tokens->token[1], "dusk"))
            g_9f22cc = 3;
        else
            g_9f22cc = _stricmp(tokens->token[1], "night") ? 4 : 0;
#endif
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
    g_Sky.sunfadewant = g_Sky.unknown27c;
    g_Sky.fov = g_Sky.unknownac0;
    g_Sky.fogdistwant = g_Sky.unknownabc;
    g_Sky.skyheight = g_Sky.unknownac4;
    g_Sky.skyspeed = g_Sky.unknownac8;
    g_Sky.quake = 0;
    g_Sky.flash = 0;
    g_Sky.farflash = 0;
    g_Sky.unknown2a4 = 0;
    g_Sky.unknown2a0 = 0;
    g_Sky.unknown2b4 = 0x12333333;
}

extern "C" void Unknown4f56e0(void);                             // 0x4f56e0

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
    g_Sky.unknown280 = g_Sky.fov;
    g_Sky.sunfade = g_Sky.sunfadewant;
    g_Sky.fogdiststep = 0x3e80000;
    g_Sky.loddist = g_Sky.skyheight;
    g_Sky.unknown290 = g_Sky.skyspeed;
    g_Sky.fogdist = g_Sky.fogdistwant;
    g_LastFogEnd = 0;
    g_LastLodDist = 0;
    for (i = 0; i < 255; i++)
        Unknown4f56e0();
}

// 0x4f5450: the fog and the distance of the far terrain, when they
// changed, and the colour of the fog as the back colour.
void ApplySkyFog(void)
{
    if (g_Sky.fogdist != g_LastFogEnd) {
        SetGameFog(0.5f, g_Sky.fogdist * (1.0f / 65536), g_Sky.fogmode);
        g_LastFogEnd = g_Sky.fogdist;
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
// esi; ours the reverse; the 24 orders of the first four statements and
// of the declarations, and d0 from u.c & 0xff, do not change it).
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
#ifdef DFSRC_NOASM
    {
        /* (the C version of the MMX: the colour plus its flash, saturated, times
         * the colour of the other of the last two fades (fades[9]: 0x404040),
         * >> 1, times (0x8000 - unknown2a0) >> 4 (at least 0), >> 16, saturated) */
        COLORFADE *other = f == &g_Sky.fades[8] ? &g_Sky.fades[9] : &g_Sky.fades[8];
        DWORD ov = f == &g_Sky.fades[9] ? 0x404040 : (DWORD)other->cur;
        unsigned int w = (unsigned int)g_Sky.unknown2a0 <= 0x8000 ? 0x8000 - (unsigned int)g_Sky.unknown2a0 : 0;
        unsigned char o[4], c[4], x[4], out[4];
        int i;

        memcpy(o, &ov, 4);
        memcpy(c, &f->cur, 4);
        memcpy(x, &f->time, 4);
        w = (w & 0xffff) >> 4;
        for (i = 0; i < 4; i++) {
            unsigned int sum = (unsigned int)c[i] + x[i];
            unsigned int p = (((sum > 255 ? 255 : sum) * o[i]) & 0xffff) >> 1;
            int h = (int)(p * w) >> 16;

            out[i] = (unsigned char)(h > 255 ? 255 : h);
        }
        memcpy(&f->cur, out, 4);
    }
#else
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
#endif
}

// 0x4f56e0 (UpdateSky): a frame of the sky: the flicker of the lights (the tables of
// random values), the quake (it shakes the objects), the flashes of the
// lightning (near and far, with the thunder at the end), the values that
// move to their targets, the colour fades, and the fog colour over the
// far terrain (MMX).
void Unknown4f56e0(void)
{
    int r;
    int k;
    int v;
    int d;
    int i;
    char *o;

    SKYRAND(r);
    g_Sky.randindex = (g_Sky.randindex + 1) & 0xff;
    v = ((r * r >> 8) + g_SkyNoise * 15) * g_Sky.unknown2b0 >> 12;
    g_Sky.randtable[g_Sky.randindex] = 0xffff - v * 2;
    g_SkyNoise = v;
    if (g_Sky.randtable[g_Sky.randindex] < 0)
        g_Sky.randtable[g_Sky.randindex] = 0;
    g_SkyNoisePos += g_SkyNoiseVel + v;
    g_SkyNoiseLevel = (g_SkyNoiseLevel * 31 + g_SkyNoisePos) >> 5;
    g_SkyNoiseVel = (((0x8000 - g_SkyNoisePos) >> 4) + g_SkyNoiseVel) * 63 >> 6;
    if (g_SkyNoiseLevel < 0)
        g_SkyNoiseLevel = 0;
    else if (g_SkyNoiseLevel > 0xffff)
        g_SkyNoiseLevel = 0xffff;
    g_Sky.randtable2[g_Sky.randindex] = g_SkyNoiseLevel;

    g_Sky.unknown2a0 -= g_Sky.unknown2a4;
    if (g_Sky.unknown2a0 < 0)
        g_Sky.unknown2a0 = 0;
    if (g_Sky.quake) {
        o = (char *)g_Objects;
        for (i = 0; i < g_NumObjects; i++, o += SKY_OBJSIZE) {
            if (FIELD(o, 0x00, int)) {
                FIELD(o, 0x08, int) += (r << 16) >> 22;
                FIELD(o, 0x0c, int) += (r << 24) >> 22;
                FIELD(o, 0x60, int) += (r << 4) >> 7;
                FIELD(&g_PlayerState, 0x190, int) = 32;
                SKYRAND(r);
            }
        }
        g_Sky.quake--;
    }

    if (g_Sky.flash) {
        g_Sky.flash--;
        if (g_Sky.flash == 10) {
            k = 200;
            SKYFLASH(k);
        }
        if (g_Sky.flash == 6) {
            k = 255;
            SKYFLASH(k);
        }
        if (g_Sky.flash == 4) {
            k = 200;
            SKYFLASH(k);
        }
        if (g_Sky.flash == 2) {
            k = 255;
            SKYFLASH(k);
        }
        if (g_Sky.flash == 0) {
            k = 0;
            SKYFLASH(k);
        }
        if (g_Sky.flash == 0 && g_9f2194)
            PlayBankSoundEx(g_Snd_THUNDER, 0x10000, 0);
    }
    if (g_Sky.farflash) {
        g_Sky.farflash--;
        if (g_Sky.farflash == 31) {
            k = 200;
            SKYFLASH(k);
        }
        if (g_Sky.farflash == 28) {
            k = 150;
            SKYFLASH(k);
        }
        if (g_Sky.farflash == 26) {
            k = 200;
            SKYFLASH(k);
        }
        if (g_Sky.farflash == 24) {
            k = 150;
            SKYFLASH(k);
        }
        if (g_Sky.farflash == 23) {
            k = 100;
            SKYFLASH(k);
        }
        if (g_Sky.farflash == 22) {
            k = 50;
            SKYFLASH(k);
        }
        if (g_Sky.farflash == 20) {
            k = 0;
            SKYFLASH(k);
        }
        if (g_Sky.farflash == 0 && g_9f2194)
            PlayBankSoundEx(g_Snd_THUNDER, 0xa0000, 100);
    }

    d = (g_Sky.fogdistwant - g_Sky.fogdist + 31) >> 5;
    if (d > g_Sky.fogdiststep)
        d = g_Sky.fogdiststep;
    if (d < -g_Sky.fogdiststep)
        d = -g_Sky.fogdiststep;
    g_Sky.fogdist += d;
    d = (g_Sky.sunfadewant - g_Sky.sunfade + 31) >> 5;
    if (d > g_Sky.sunfadestep)
        d = g_Sky.sunfadestep;
    if (d < -g_Sky.sunfadestep)
        d = -g_Sky.sunfadestep;
    g_Sky.sunfade += d;
    g_Sky.unknown280 += (g_Sky.fov - g_Sky.unknown280 + 31) >> 5;
    g_Sky.loddist += (g_Sky.skyheight - g_Sky.loddist + 31) >> 5;
    g_Sky.unknown290 += (g_Sky.skyspeed - g_Sky.unknown290 + 31) >> 5;
    UpdateColorFade(&g_Sky.fades[9]);
    UpdateColorFade(&g_Sky.fades[8]);
    UpdateColorFade(&g_Sky.fades[5]);
    UpdateColorFade(&g_Sky.fades[6]);
    UpdateColorFade(&g_Sky.fades[7]);
    UpdateColorFade(&g_Sky.fades[3]);
    UpdateColorFade(&g_Sky.fades[4]);
    UpdateColorFade(&g_Sky.fades[0]);
    UpdateColorFade(&g_Sky.fades[1]);
    UpdateColorFade(&g_Sky.fades[2]);
#ifdef DFSRC_NOASM
    {
        /* (the C version of the MMX: the far terrain's colour (fades[4]) between
         * the fog's (fades[3]) and its own by the fog's distance, then the two
         * colours of the materials from the sun's and the sky's) */
        unsigned int half = (unsigned int)g_Sky.fogdistmax >> 1, q = half >> 1;
        unsigned int fd = (unsigned int)g_Sky.fogdist;
        unsigned char a[4], b[4], out[4];
        int i, pass;

        if (fd < half) {
            unsigned int t;

            half -= q;
            fd = fd >= q ? fd - q : 0;
            t = (unsigned int)(((uint64_t)fd << 32) / half) >> 16;
            memcpy(a, &g_Sky.fades[3].cur, 4);
            memcpy(b, &g_Sky.fades[4].cur, 4);
            for (i = 0; i < 4; i++) {
                int wa = (int)((a[i] * 257u) >> 1), wb = (int)((b[i] * 257u) >> 1);
                int v = ((wa * (int)((0xffffu - t) >> 1)) >> 16) + ((wb * (int)(t >> 1)) >> 16);

                v = (v > 0x7fff ? 0x7fff : v) >> 6;
                out[i] = (unsigned char)(v > 255 ? 255 : v);
            }
            memcpy(&g_Sky.fades[4].cur, out, 4);
        }
        memcpy(a, &g_Sky.fades[5].cur, 4);
        memcpy(b, &g_Sky.fades[6].cur, 4);
        for (pass = 0; pass < 2; pass++) {
            unsigned int k = pass ? 0x5a : 0xb5;

            for (i = 0; i < 4; i++) {
                unsigned int w = ((a[i] * k) & 0xffff) + b[i] * 257u;

                out[i] = (unsigned char)((w > 0xffff ? 0xffff : w) >> 8);
            }
            memcpy(pass ? (void *)&g_Sky.unknown244 : (void *)&g_Sky.unknown240, out, 4);
        }
    }
#else
    __asm {
        mov ebx, g_Sky.fogdistmax
        shr ebx, 1
        mov edi, offset g_Sky + 0x120
        mov ecx, ebx
        mov edx, g_Sky.fogdist
        shr ecx, 1
        cmp edx, ebx
        jae nofog
        sub ebx, ecx
        sub edx, ecx
        jae fogpos
        xor edx, edx
fogpos:
        xor eax, eax
        mov esi, offset g_Sky + 0xf0
        div ebx
        shr eax, 16
        movd mm0, [esi + 4]
        movd mm7, eax
        movd mm1, [edi + 4]
        punpcklwd mm7, mm7
        punpcklbw mm0, mm0
        punpckldq mm7, mm7
        punpcklbw mm1, mm1
        pcmpeqw mm6, mm6
        pxor mm6, mm7
        psrlw mm0, 1
        psrlw mm6, 1
        psrlw mm1, 1
        psrlw mm7, 1
        pmulhw mm0, mm6
        pmulhw mm1, mm7
        paddsw mm0, mm1
        psrlw mm0, 6
        packuswb mm0, mm0
        movd [edi + 4], mm0
nofog:
        mov eax, 0xb500b5
        mov esi, offset g_Sky + 0x150
        mov edi, offset g_Sky + 0x180
        movd mm7, eax
        pxor mm2, mm2
        movd mm0, [esi + 4]
        punpckldq mm7, mm7
        movd mm1, [edi + 4]
        punpcklbw mm0, mm2
        punpcklbw mm1, mm1
        pmullw mm0, mm7
        paddusw mm0, mm1
        psrlw mm0, 8
        packuswb mm0, mm0
        movd g_Sky.unknown240, mm0
        mov eax, 0x5a005a
        mov esi, offset g_Sky + 0x150
        mov edi, offset g_Sky + 0x180
        movd mm7, eax
        pxor mm2, mm2
        movd mm0, [esi + 4]
        punpckldq mm7, mm7
        movd mm1, [edi + 4]
        punpcklbw mm0, mm2
        punpcklbw mm1, mm1
        pmullw mm0, mm7
        paddusw mm0, mm1
        psrlw mm0, 8
        packuswb mm0, mm0
        movd g_Sky.unknown244, mm0
        emms
    }
#endif
    g_Sky.cloudtime += g_Sky.unknown290;
    SetEmissive(g_Sky.fades[8].cur);
    SetMaterialColors(g_Sky.unknown240, g_Sky.unknown244);
    SetLightColor(g_Sky.fades[8].cur);
}

#pragma warning(disable: 4035)
// a * b / c with a 64-bit product.
inline int SkyMulDiv(int a, int b, int c)
{
#ifdef DFSRC_NOASM
    return (int)((__int64)a * b / c);
#else
    __asm {
        mov eax, a
        imul b
        idiv c
    }
#endif
}
#pragma warning(default: 4035)

// 0x4f6080: the point where the line a-b crosses the water level (out is
// not changed when it does not cross it). Retail calculates d * h / dz
// with a 64-bit product (imul and idiv with memory operands): the inline
// SkyMulDiv. Thus b and the differences are in stack slots.
// The differences are written from the fields, before the copies of the
// two points: this gives retail's registers and slots.
void WaterCross(VECTOR *a, VECTOR *b, VECTOR *out)
{
    int ax, ay, az, bx, by, bz, dx, dy, dz;
    int h;

    dx = b->x - a->x;
    dy = b->y - a->y;
    dz = b->z - a->z;
    ax = a->x;
    ay = a->y;
    az = a->z;
    bx = b->x;
    by = b->y;
    bz = b->z;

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
        out->x = SkyMulDiv(dx, h, dz) + ax;
        out->y = SkyMulDiv(dy, h, dz) + ay;
    }
}
