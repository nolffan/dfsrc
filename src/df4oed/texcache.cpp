// texcache.cpp -- the texture cache: the textures by name (%s:%c,
// %s:CA:%c, %s:B:%c, %s:BA:%c), the .PCX and .dds files and the .mdt
// files; the render states and the viewport of the 3D view.
// The game's file (src/dfbhd/texcache.cpp) in an older version, of which
// the object editor links the functions below (/OPT:REF).
// Reconstructed for dfsrc from df4oed.exe (0x417420..0x41b4d0). The name
// of the file is ours.

#include <stdio.h>
#include <string.h>
#include <d3dx8math.h>
#include "render1.h"
#include "matcolor.h"

GMaterial *g_ReflectMat;                                     // 0xb80908
GTexture *g_GSysClip;                                        // 0xb808c4
#include "blk_gsys.h"
// 0xb8078c, the shadow matrices of the vertex shaders, is g_GSysCaps.m_6c (gsys.cpp).

D3DVIEWPORT8 g_Viewport3D;                                   // 0xbea6e0
float g_Float64b4ec = 1000.0f;                                       // 0x64b4ec
float g_Float64b4f0 = 0.2f;                                  // 0x64b4f0

char g_TexturePath[0x100];                                   // 0xb7a044 (df4oed.exe 0x4dfbd8)

extern "C" {
int file_Exists(char *name);                                 // 0x564040 (nlib.h)
int file_ExistsEx(char *name);                               // 0x564200 (nlib.h)
extern "C" struct FILESTATE g_File;                          // 0xf65680 (file.c)
#define g_FileSource (*(int *)((char *)&g_File + 0x14))      // 0xf65694, g_File.diskFirst
}

// The sum of the first n / 2 bytes of the data of a texture, in its
// +0x24. The game sums every second byte of all n bytes.
static inline void TextureSum(GTexture *tex, unsigned char *p, int n)
{
    int sum = 0;
    int i;

    for (i = n >> 1; i > 0; i--)
        sum += *p++;
    tex->m_24 = sum;
}

// Workaround: auto_inline(off) keeps the two functions out of their
// callers (retail calls them); TextureSum is inlined in both.
#pragma auto_inline(off)
// 0x4198a0
void SetTextureSum(GTexture *tex, unsigned char *p, int n)
{
    TextureSum(tex, p, n);
}

// 0x4198d0: the same for an image of w x h pixels of 4 bytes.
void SetImageSum(GTexture *tex, unsigned char *p, int w, int h)
{
    TextureSum(tex, p, w * h * 4);
}
#pragma auto_inline(on)

// 0x419910
// dfbhd.exe 0x4f9f30: the texture of the file in the colour c ("%s:%c", c + '1'),
// from the cache, from a .dds file of the same name, or loaded (.TGA,
// .MDT or .PCX). Its +0x24 is a sum of the bytes of the data (SetTextureSum).
GTexture *LoadTexture(char *name, int c, unsigned flags)
{
    char key[0x100];
    char dds[0x100];
    char path[0x100];
    IMAGEFILE img;
    GTexture *tex;
    char *p;
    int err;

    img.data = 0;
    sprintf(key, "%s:%c", name, c + '1');
    tex = Ghw_FindTexture(key);
    if (tex)
        return tex;
    if ((!g_FileSource || !file_Exists(name)) && !strstr(name, ".MDT")) {
        sprintf(dds, "%s%s", g_TexturePath, name);
        p = strrchr(dds, '.');
        if (p)
            *p = 0;
        strcat(dds, ".dds");
        if (file_ExistsEx(dds)) {
            if (LoadPictureFile((PICTURE *)&img, dds))
                return 0;
            tex = Ghw_LoadTextureFromMemory(key, img.data, img.size, c, flags | 0x80100000);
            SetTextureSum(tex, (unsigned char *)img.data, img.size);
            FreeImage(&img);
            return tex;
        }
    }
    InitImage(&img);
    sprintf(path, "%s%s", g_TexturePath, name);
    _strupr(path);
    if (strstr(path, ".TGA"))
        err = LoadTGA(&img, path);
    else if (strstr(path, ".MDT"))
        err = LoadTGA(&img, path);
    else if (strstr(path, ".PCX"))
        err = LoadPicture(&img, path);
    else
        err = 1;
    if (err)
        return 0;
    if (strstr(path, ".TGA"))
        flags |= 0x100000;
    tex = Ghw_CreateTexture(key, img.data, img.width, img.height, c, flags);
    SetImageSum(tex, (unsigned char *)img.data, img.width, img.height);
    FreeImage(&img);
    return tex;
}

// 0x419b90
// dfbhd.exe 0x4fa360: the texture of the file in the colour c ("%s:%c", c + '1'),
// from the cache or loaded (.TGA, .MDT or .PCX; the PCX pixels become the
// alpha of white), with a sum of its bytes in m_24. near: retail keeps
// the sum in esi and counts in eax (ours: the sum in edx, the count in esi),
// and loads height before width for the count. Tried: ByteSum (as
// LoadTexture), the product in other orders, the order of n, p and sum,
// the declarations, "sum + *p", a dead use of p, the count in n,
// "(unsigned)(p += 2) - 2", a while loop. "p += 2; sum += p[-2];" gives
// retail's registers but a bias of +2 on the pointer.
GTexture *LoadColorTexture(char *name, int c, unsigned flags)
{
    char key[0x100];
    char path[0x100];
    IMAGEFILE img;
    GTexture *tex;
    int i, err, sum, n, j;
    unsigned char *p;

    img.data = 0;
    sprintf(key, "%s:%c", name, c + '1');
    tex = Ghw_FindTexture(key);
    if (tex)
        return tex;
    InitImage(&img);
    sprintf(path, "%s%s", g_TexturePath, name);
    _strupr(path);
    if (strstr(path, ".TGA"))
        err = LoadTGA(&img, path);
    else if (strstr(path, ".MDT"))
        err = LoadTGA(&img, path);
    else if (strstr(path, ".PCX"))
        err = LoadPicture(&img, path);
    else
        err = 1;
    if (err)
        return 0;
    if (strstr(name, ".PCX")) {
        for (i = 0; i < img.width * img.height; i++)
            ((DWORD *)img.data)[i] = (((DWORD *)img.data)[i] << 24) | 0xffffff;
    }
    tex = Ghw_CreateTexture(key, img.data, img.width, img.height, c, flags);
    n = img.width * img.height * 4;
    p = (unsigned char *)img.data;
    sum = 0;
    for (j = 0; j < n; j += 2) {
        sum += *p;
        p += 2;
    }
    tex->m_24 = sum;
    FreeImage(&img);
    return tex;
}

extern "C++" int LoadPcxPicture(PICTURE *pic, char *name);   // 0x4ec9e0 (dxt.cpp)
unsigned char g_GrayTable[0x100];                            // 0xb79ef8

// 0x419d50
// dfbhd.exe 0x4fa6a0: the texture of the file name with the alpha of the PCX file
// alpha ("%s/%s:%c", c + '1'): from the cache, from a .dds file of the
// same name, or loaded (.TGA and .MDT keep their alpha; else the grey of
// each pixel of alpha is its alpha). Its +0x24 is a sum of the bytes of
// the data (SetTextureSum).
GTexture *LoadTexture2(char *name, char *alpha, int c, unsigned flags)
{
    char key[0x100];
    char path[0x100];
    PICTURE pic;
    IMAGEFILE img;
    GTexture *tex;
    char *p;
    int i, err;

    img.data = 0;
    pic.data = 0;
    sprintf(key, "%s/%s:%c", name, alpha, c + '1');
    tex = Ghw_FindTexture(key);
    if (tex)
        return tex;
    if (!g_FileSource || !file_Exists(name)) {
        sprintf(path, "%s%s", g_TexturePath, name);
        p = strrchr(path, '.');
        if (p)
            *p = 0;
        strcat(path, ".dds");
        if (file_ExistsEx(path)) {
            if (LoadPictureFile((PICTURE *)&img, path))
                return 0;
            tex = Ghw_LoadTextureFromMemory(key, img.data, img.size, c, flags | 0x80100000);
            SetTextureSum(tex, (unsigned char *)img.data, img.size);
            FreeImage(&img);
            return tex;
        }
    }
    InitPicture(&pic);
    InitImage(&img);
    sprintf(path, "%s%s", g_TexturePath, name);
    _strupr(path);
    if (strstr(path, ".TGA"))
        err = LoadTGA(&img, path);
    else if (strstr(path, ".MDT"))
        err = LoadTGA(&img, path);
    else if (strstr(path, ".PCX"))
        err = LoadPicture(&img, path);
    else
        err = 1;
    if (err)
        return 0;
    if (strstr(path, ".TGA") || strstr(path, ".MDT")) {
        flags |= 0x100000;
    } else {
        sprintf(path, "%s%s", g_TexturePath, alpha);
        _strupr(path);
        if (strstr(path, ".PCX") && file_ExistsEx(path) && !LoadPcxPicture(&pic, path)) {
            for (i = 0; i < 0x100; i++)
                g_GrayTable[i] = (unsigned)((pic.pal[i * 4] + pic.pal[i * 4 + 2] + pic.pal[i * 4 + 1]) * 85) >> 8;
            for (i = 0; i < pic.width * pic.height; i++) {
                ((DWORD *)img.data)[i] &= 0xffffff;
                ((DWORD *)img.data)[i] |= g_GrayTable[pic.data[i]] << 24;
            }
        }
    }
    tex = Ghw_CreateTexture(key, img.data, img.width, img.height, c, flags);
    SetImageSum(tex, (unsigned char *)img.data, img.width, img.height);
    FreeImage(&img);
    FreePicture(&pic);
    return tex;
}

unsigned char g_Unknownb8090c[0x100];                        // 0xb8090c, the grey of each colour of a palette

// 0x41a1c0
// dfbhd.exe 0x4fadf0 (near: registers and the order of the loads): the bump texture with alpha
// ("%s:BA:%c", c + '1') of the height map name: a .TGA from its alpha (a
// .mdt file of the same name is the texture itself; a .dds one is loaded
// in its place), else the grey of the PCX picture alpha. Then the normal
// of each pixel as in LoadBumpTexture.
GTexture *LoadBumpAlphaTexture(char *name, char *alpha, int c, unsigned flags, float scale)
{
    char key[0x100];
    char path[0x100];
    char path2[0x100];
    char mdt[0x100];
    char dds[0x100];
    PICTURE pic;
    IMAGEFILE img;
    GTexture *tex;
    DWORD *out;
    DWORD v32;
    char *p;
    int err, i;
    int x, y;
    int wmask, hmask;
    int ym, yp;
    int left, up, mid, dx, dy;
    int r, g, b;
    D3DXVECTOR3 v;

    img.data = 0;
    pic.data = 0;
    sprintf(key, "%s:BA:%c", name, c + '1');
    tex = Ghw_FindTexture(key);
    if (tex)
        return tex;
    InitImage(&img);
    sprintf(path, "%s%s", g_TexturePath, name);
    _strupr(path);
    sprintf(path2, "%s%s", g_TexturePath, alpha);
    _strupr(path2);
    if (strstr(path, ".TGA")) {
        sprintf(mdt, "%s%s", g_TexturePath, name);
        p = strrchr(mdt, '.');
        if (p)
            *p = 0;
        strcat(mdt, ".mdt");
        if (file_ExistsEx(mdt)) {
            if (LoadTGA(&img, mdt))
                return 0;
            tex = Ghw_CreateTexture(key, img.data, img.width, img.height, c, flags | 0x1100000);
            FreeImage(&img);
            return tex;
        }
        sprintf(dds, "%s%s", g_TexturePath, name);
        p = strrchr(dds, '.');
        if (p)
            *p = 0;
        strcat(dds, ".dds");
        if (!g_FileSource || !file_Exists(name)) {
            if (file_ExistsEx(dds))
                err = LoadDxtPicture((PICTURE *)&img, dds);
            else
                err = LoadTGA(&img, path);
        } else
            err = LoadTGA(&img, path);
        if (err)
            return 0;
        for (i = 0; i < img.width * img.height; i++) {
            v32 = ((DWORD *)img.data)[i];
            ((DWORD *)img.data)[i] = (v32 >> 24) * 0x10101 | v32 << 24;
        }
    } else {
        if (!strstr(path2, ".PCX") || LoadPcxPicture(&pic, path2))
            return 0;
        for (i = 0; i < 0x100; i++)
            g_Unknownb8090c[i] = (unsigned)((pic.pal[i * 4] + pic.pal[i * 4 + 2] + pic.pal[i * 4 + 1]) * 85) >> 8;
        AllocPicture((PICTURE *)&img, pic.width, pic.height);
        for (i = 0; i < pic.width * pic.height; i++)
            ((DWORD *)img.data)[i] = g_Unknownb8090c[pic.data[i]] * 0x10101 | 0xff000000;
    }
    if (strstr(path, ".TGA"))
        flags |= 0x100000;
    hmask = img.height - 1;
    wmask = img.width - 1;
    out = (DWORD *)operator new(img.height * img.width * 4);
    for (y = 0; y < img.height; y++) {
        ym = (y - 1) & hmask;
        yp = (y + 1) & hmask;
        for (x = 0; x < img.width; x++) {
            left = ((DWORD *)img.data)[y * img.width + ((x - 1) & wmask)] & 0xff;
            up = ((DWORD *)img.data)[yp * img.width + x] & 0xff;
            mid = ((DWORD *)img.data)[y * img.width + x] & 0xff;
            dx = (((DWORD *)img.data)[y * img.width + ((x + 1) & wmask)] & 0xff) - mid;
            dy = (((DWORD *)img.data)[ym * img.width + x] & 0xff) - mid;
            v = D3DXVECTOR3(-(dx * scale), -(dy * scale), 1.0f);
            v += D3DXVECTOR3(-((mid - left) * scale), -((mid - up) * scale), 1.0f);
            D3DXVec3Normalize(&v, &v);
            v.x = v.x * 1.0f;
            v.y = -(v.y * 1.0f);
            v.z = v.z * 1.0f;
            r = (int)((v.x + 1.0f) * 127.5f);
            g = (int)((v.y + 1.0f) * 127.5f);
            b = (int)((v.z + 1.0f) * 127.5f);
            if (r < 0)
                r = 0;
            else if (r > 0xff)
                r = 0xff;
            if (g < 0)
                g = 0;
            else if (g > 0xff)
                g = 0xff;
            if (b < 0)
                b = 0;
            else if (b > 0xff)
                b = 0xff;
            out[img.width * y + x] = (((DWORD *)img.data)[img.width * y + x] & 0xff000000) + (((r << 8) + g) << 8) + b;
        }
    }
    tex = Ghw_CreateTexture(key, out, img.width, img.height, c, flags | 0x1000000);
    operator delete(out);
    FreeImage(&img);
    return tex;
}

// 0x417420
// dfbhd.exe 0x4fb450
void SetViewport3D(DWORD x, DWORD y, DWORD w, DWORD h)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    D3DVIEWPORT8 vp;

    vp.X = x;
    vp.Y = y;
    vp.Width = w;
    vp.Height = h;
    vp.MinZ = 0.0f;
    vp.MaxZ = 0.999969482421875f;
    g_Viewport3D = vp;
    dev->SetViewport(&vp);
}

// 0x417480
// dfbhd.exe 0x4fbca0
#pragma optimize("p", on)
float SetFloat64b4f0(float v)
{
    float old = g_Float64b4f0;

    g_Float64b4f0 = v;
    return old;
}
#pragma optimize("", on)

float g_FogStart;                                            // 0xb808c0 (df4oed.exe 0x4e6ad8)
float g_FogEnd;                                              // 0xb7fe58 (df4oed.exe 0x4e6ba0)

// 0x4174a0
// dfbhd.exe 0x4fc100: mode 0: no fog; 2 and 3: the fog starts at a half
// and at a quarter of its end. This version also resets the blend mode.
// near: retail keeps start and end in esi and edi for the stores.
void SetGameFog(float start, float end, int mode)
{
    if (mode == 0)
        Ghw_SetFog(start, end, 0);
    else if (mode == 2) {
        start = end * 0.5;
        Ghw_SetFog(start, end, 1);
    } else if (mode == 3) {
        start = end * 0.25;
        Ghw_SetFog(start, end, 1);
    } else
        Ghw_SetFog(start, end, 1);
    g_FogStart = start;
    g_FogEnd = end;
    Ghw_SetBlendMode(-1);
}

int g_Unknown64b4f8 = 3;                                     // 0x4b819c (dfbhd.exe 0x64b4f8, gsys.cpp), the passes of the textures

// 0x417500
void SetUnknown4b819c(int v)
{
    g_Unknown64b4f8 = v;
}

int g_Unknownb807bc;                                         // 0xb807bc, the time of the frame (timeGetTime)

extern int g_CtrlRegs[256];                                  // 0x4df758 (lod.cpp)
class CWaveTables {
public:
    int Value(int wave, int phase);                             // 0x536dc0 (rstream1.cpp)
};
extern CWaveTables g_WaveTables;                             // 0xe142b0 (rstream1.cpp)


// 0x417510
// dfbhd.exe 0x4fc170: the colour of a flicker at the time (in 1/256 s). Retail
// bug: the alpha is never set, and nothing is set when the flicker has
// no kind.
D3DCOLORVALUE FlickerColorAt(FLICKER *f, unsigned time)
{
    D3DCOLORVALUE c;
    DWORD lo, hi;
    int r, g, b, dr, dg, db, v;

    if (f->kind & 0xf0) {
        lo = f->lo;
        r = (lo >> 16) & 0xff;
        g = (lo >> 8) & 0xff;
        b = lo & 0xff;
        hi = f->hi;
        dr = ((hi >> 16) & 0xff) - r;
        dg = ((hi >> 8) & 0xff) - g;
        db = (hi & 0xff) - b;
        if (f->kind == 0x18) {
            c.r = r * (1.0f / 255);
            c.g = g * (1.0f / 255);
            c.b = b * (1.0f / 255);
        } else {
            if (f->kind == 0x71)
                v = g_CtrlRegs[f->reg];
            else if (f->kind == 0x72)
                v = g_CtrlRegs[f->reg];
            else
                v = g_WaveTables.Value(f->kind, ((f->rate * time) & 0xffff) + (f->reg << 8));
            c.r = (((v * dr) >> 16) + r) * (1.0f / 255);
            c.g = (((v * dg) >> 16) + g) * (1.0f / 255);
            c.b = (((v * db) >> 16) + b) * (1.0f / 255);
        }
    }
    return c;
}

// 0x4176b0
// dfbhd.exe 0x4fc2c0. Workaround: auto_inline(off) keeps it out of
// FlickerRgb (retail calls it).
#pragma auto_inline(off)
D3DCOLORVALUE FlickerColor(int flicker)
{
    return FlickerColorAt((FLICKER *)flicker, ((unsigned)g_Unknownb807bc << 8) / 1000);
}
#pragma auto_inline(on)

// 0x417700: the colour of a flicker now as a 32-bit colour (the alpha is
// 0). Not in dfbhd.exe: the preview of a material (0x4082f0, oedprev.cpp)
// calls it. The colour is that of PackColor, inline.
struct COLORWAVE;
DWORD FlickerRgb(COLORWAVE *w)
{
    D3DCOLORVALUE c = FlickerColor((int)w);

    return (int)(c.b * 255.0f) - ((((int)(c.r * -255.0f) << 8) + (int)(c.g * -255.0f)) << 8);
}

// 0x417770
// dfbhd.exe 0x4fc310
int PackColor(float r, float g, float b)
{
    return (int)(b * 255.0f) - ((((int)(r * -255.0f) << 8) + (int)(g * -255.0f)) << 8);
}

// 0x4177b0: the colour of a 32-bit colour (the alpha is 0). Not in
// dfbhd.exe: SetEmissive (0x41ac10) calls it.
#pragma optimize("p", on)
D3DXCOLOR ColorOfDword(DWORD c)
{
    D3DXCOLOR r(((BYTE *)&c)[2] * (1.0f / 255), ((BYTE *)&c)[1] * (1.0f / 255),
                ((BYTE *)&c)[0] * (1.0f / 255), 0.0f);
    return r;
}

// 0x417840: the same with the components as unsigned numbers. Not in
// dfbhd.exe: SetStageLight (0x417a70) calls it.
D3DXCOLOR ColorOfDwordU(DWORD c)
{
    D3DXCOLOR r(((c >> 16) & 0xff) * (1.0f / 255), ((c >> 8) & 0xff) * (1.0f / 255),
                (c & 0xff) * (1.0f / 255), 0.0f);
    return r;
}
#pragma optimize("", on)



// The wave of a control at the time. Retail has the three helpers below
// inline in CtrlValue and CtrlValueNow; cl 13 puts them inline only with
// __forceinline.
__forceinline int CtrlWave(CTRLSPEC *c, int time)
{
    return g_WaveTables.Value(c->kind, (c->rate * time & 0xffff) + (c->reg << 8));
}

__forceinline int CtrlInt(CTRLSPEC *c, int time)
{
    int v, range;

    v = c->lo;
    range = c->hi - v;
    if (c->kind != 0x18) {
        if (c->kind == 0x71)
            return ((g_CtrlRegs[c->reg] * range) >> 16) + v;
        v = ((CtrlWave(c, time) * range) >> 16) + c->lo;
    }
    return v;
}

// 0x417900
// dfbhd.exe 0x4fc350: the value at the time, of 255 (1.0 without a kind).
// /Op: retail stores the float results in the frame.
#pragma optimize("p", on)
float CtrlValue(CTRLSPEC *c, int time)
{
    float r = 1.0f;

    if (c->kind & 0xf0)
        r = CtrlInt(c, time) * (1.0f / 255.0f);
    return r;
}

// The value now, << 8, of a control with a kind.
__forceinline float CtrlIntNow(CTRLSPEC *c)
{
    int lo, range;
    int t;

    lo = c->lo << 8;
    range = c->hi - c->lo;
    if (c->kind == 0x18)
        return (float)lo;
    if (c->kind == 0x71)
        return (float)(((g_CtrlRegs[c->reg] * range) >> 8) + lo);
    t = (((unsigned int)g_Unknownb807bc << 8) / 1000 * c->rate & 0xffff) + (c->reg << 8);
    return (float)(((g_WaveTables.Value(c->kind, t) * range) >> 8) + lo);
}

// 0x4179a0
// dfbhd.exe 0x4fc3f0: the value now (the time of the frame in 1/256 s), << 8.
// The body is the inline CtrlIntNow (retail saves ebx and edi after the
// first return). The phase in an int local (the time * the rate, "&
// 0xffff", + the register << 8) gives retail's 32-bit imul and its
// registers (a cast to unsigned short gives a 16-bit imul; the time only
// in the local gives the rate in eax).
float CtrlValueNow(CTRLSPEC *c)
{
    if (!(c->kind & 0xf0))
        return 0.0f;
    return CtrlIntNow(c);
}
#pragma optimize("", on)

// The lights of the scene (0x60 bytes, copied in as one block).
struct SCENELIGHTS {
    int sun;                                    // +0x00, the sun is on
    D3DCOLORVALUE suncolor;                     // +0x04 (the alpha is cleared)
    int light2;                                 // +0x14, the second light is on
    D3DCOLORVALUE color2;                       // +0x18 (the alpha is cleared)
    D3DCOLORVALUE ambient;                      // +0x28, the mean of sky and ground
    D3DCOLORVALUE sky;                          // +0x38 (the alpha is cleared)
    D3DCOLORVALUE ground;                       // +0x48 (the alpha is cleared)
    float hemi;                                 // +0x58, the part of the sky and ground lights
    int nolight;                                // +0x5c, 1: no lighting of the materials (mdtcache.cpp)
};
SCENELIGHTS g_SceneLights;                                   // 0xb80a10
// g_Unknownb80820 (0xb80820, the ambient colour) and g_Material
// (0xb80830): the colours 6 and 7..10 of g_MatColorBlock (matcolor.h).
// 0xb80850, the colour of the sun: in retail the field Specular of
// g_Material, not a global of its own.
#define g_Unknownb80850 (g_Material.Specular)                // 0xb80850
#define g_SkyConst ((float *)&g_Unknownb7fe60[0x10])         // 0xb7fea0, the sky colour of the shaders
#define g_GroundConst ((float *)&g_Unknownb7fe60[0x14])      // 0xb7feb0
#define g_AmbientConst ((float *)&g_Unknownb7fe60[0x18])     // 0xb7fec0
#define g_SunConst ((float *)&g_Unknownb7fe60[0x20])         // 0xb7fee0
extern "C" void SinCos2(int angle, int *sin, int *cos);      // 0x55e6e0 (fixmath.cpp)

// Workaround: auto_inline(off) keeps the two functions of the sun out of
// their callers (retail calls them).
#pragma auto_inline(off)
// 0x41b480: the direction of the sun of the editor: a fixed direction.
// The game computes it from an angle (SunDir, dfbhd.exe 0x4f9ed0).
void EditorSunDir(D3DXVECTOR3 *v)
{
    D3DXVECTOR3 d(1.2f, -1.0f, 0.15f);

    D3DXVec3Normalize(&d, &d);
    v->x = -d.x;
    v->y = -d.y;
    v->z = -d.z;
}

// 0x41b4d0
// dfbhd.exe 0x4f9e50: the direction of the sun (floats).
void SunDirF(float *v)
{
    EditorSunDir((D3DXVECTOR3 *)v);
}
#pragma auto_inline(on)

// 0x41b4e0
// dfbhd.exe 0x4fc4a0 (near: the schedule of the colour stores): the lights of the scene: the
// sun (light 0), a second light (1), the sky and the ground lights (2 and
// 3, by hemi) around the ambient colour, and the same colours for the
// vertex and pixel shaders.
void SetSceneLights(SCENELIGHTS *l)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    D3DLIGHT8 light;
    D3DXVECTOR3 v;
    D3DCOLORVALUE k1, k2;
    float h, r, g, b, a;

    g_SceneLights = *l;
    g_SceneLights.suncolor.a = 0;
    g_SceneLights.color2.a = 0;
    g_SceneLights.sky.a = 0;
    g_SceneLights.ground.a = 0;
    if (g_SceneLights.sun) {
        memset(&light, 0, sizeof(light));
        light.Type = D3DLIGHT_DIRECTIONAL;
        light.Diffuse = g_SceneLights.suncolor;
        SunDirF((float *)&v);
        D3DXVec3Normalize(&v, &v);
        light.Direction.x = -v.x;
        light.Direction.y = -v.y;
        light.Direction.z = -v.z;
        light.Range = 100000.0f;
        light.Attenuation0 = 1.0f;
        dev->SetLight(0, &light);
        dev->LightEnable(0, TRUE);
        g_SunConst[0] = g_SceneLights.suncolor.r;
        g_SunConst[1] = g_SceneLights.suncolor.g;
        g_SunConst[2] = g_SceneLights.suncolor.b;
        g_Unknownb80850 = g_SceneLights.suncolor;
    } else {
        dev->LightEnable(0, FALSE);
        g_SunConst[0] = 0;
        g_SunConst[1] = 0;
        g_SunConst[2] = 0;
        g_Unknownb80850.r = 0;
        g_Unknownb80850.g = 0;
        g_Unknownb80850.b = 0;
        g_Unknownb80850.a = 0;
    }
    if (g_SceneLights.light2) {
        memset(&light, 0, sizeof(light));
        light.Type = D3DLIGHT_DIRECTIONAL;
        light.Diffuse = g_SceneLights.color2;
        v = D3DXVECTOR3(-0.15f, -1.0f, -1.2f);
        light.Direction = *D3DXVec3Normalize(&v, &v);
        light.Range = 100000.0f;
        light.Attenuation0 = 1.0f;
        dev->SetLight(1, &light);
        dev->LightEnable(1, TRUE);
    } else
        dev->LightEnable(1, FALSE);
    r = g_SceneLights.ground.r + g_SceneLights.sky.r;
    g = g_SceneLights.sky.g + g_SceneLights.ground.g;
    b = g_SceneLights.sky.b + g_SceneLights.ground.b;
    a = g_SceneLights.ground.a + g_SceneLights.sky.a;
    g_SceneLights.ambient.r = r * 0.5f;
    g_Unknownb80820.r = g_SceneLights.ambient.r;
    g_SceneLights.ambient.g = g * 0.5f;
    g_Unknownb80820.g = g_SceneLights.ambient.g;
    g_SceneLights.ambient.b = b * 0.5f;
    g_Unknownb80820.b = g_SceneLights.ambient.b;
    g_SceneLights.ambient.a = a * 0.5f;
    g_Unknownb80820.a = g_SceneLights.ambient.a;
    if (g_SceneLights.hemi > 0.0f) {
        h = g_SceneLights.hemi;
        if (h > 1.0f)
            h = 1.0f;
        memset(&light, 0, sizeof(light));
        light.Type = D3DLIGHT_DIRECTIONAL;
        k1.r = (g_SceneLights.sky.r - g_SceneLights.ambient.r) * h;
        k1.g = (g_SceneLights.sky.g - g_SceneLights.ambient.g) * h;
        k1.b = (g_SceneLights.sky.b - g_SceneLights.ambient.b) * h;
        k1.a = (g_SceneLights.sky.a - g_SceneLights.ambient.a) * h;
        light.Diffuse = k1;
        k2.r = (g_SceneLights.ground.r - g_SceneLights.ambient.r) * h;
        k2.g = (g_SceneLights.ground.g - g_SceneLights.ambient.g) * h;
        k2.b = (g_SceneLights.ground.b - g_SceneLights.ambient.b) * h;
        k2.a = (g_SceneLights.ground.a - g_SceneLights.ambient.a) * h;
        light.Direction = D3DXVECTOR3(0.0f, -1.0f, 0.0f);
        light.Range = 100000.0f;
        light.Attenuation0 = 1.0f;
        dev->SetLight(2, &light);
        dev->LightEnable(2, TRUE);
        light.Diffuse = k2;
        light.Direction = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
        light.Range = 100000.0f;
        light.Attenuation0 = 1.0f;
        dev->SetLight(3, &light);
        dev->LightEnable(3, TRUE);
        g_SkyConst[0] = k1.r + g_SceneLights.ambient.r;
        g_AmbientConst[0] = g_SceneLights.ambient.r;
        g_AmbientConst[1] = g_SceneLights.ambient.g;
        g_AmbientConst[2] = g_SceneLights.ambient.b;
        g_SkyConst[1] = k1.g + g_SceneLights.ambient.g;
        g_SkyConst[2] = k1.b + g_SceneLights.ambient.b;
        g_GroundConst[0] = k2.r + g_SceneLights.ambient.r;
        g_GroundConst[1] = k2.g + g_SceneLights.ambient.g;
        g_GroundConst[2] = k2.b + g_SceneLights.ambient.b;
    } else {
        dev->LightEnable(2, FALSE);
        dev->LightEnable(3, FALSE);
        g_SkyConst[0] = g_GroundConst[0] = g_AmbientConst[0] = g_SceneLights.ambient.r;
        g_SkyConst[1] = g_GroundConst[1] = g_AmbientConst[1] = g_SceneLights.ambient.g;
        g_SkyConst[2] = g_GroundConst[2] = g_AmbientConst[2] = g_SceneLights.ambient.b;
    }
    g_Unknownb80714 = PackColor(g_SceneLights.suncolor.r, g_SceneLights.suncolor.g, g_SceneLights.suncolor.b);
    g_Unknownb80710 = PackColor(g_SkyConst[0] - g_SceneLights.ambient.r, g_SkyConst[1] - g_SceneLights.ambient.g,
                                g_SkyConst[2] - g_SceneLights.ambient.b);
}

// 0x41bb10: SetSceneLights after the device is got (the device is not
// used).
extern "C" void SetSceneLightsDev(SCENELIGHTS *l)
{
    Ghw_GetDevice();
    SetSceneLights(l);
}

extern D3DMATRIX g_StageMatrix[24];                          // 0xe9f128 (gpermute.cpp)
extern D3DXMATRIX g_b808c8;                                  // 0xb808c8, the inverse of the view
extern "C" {
D3DXMATRIX *FMatrixFromDir(D3DVECTOR *dir);                  // 0x55dfe0 (fixmath.cpp)
D3DXMATRIX *FMulMatrix(D3DXMATRIX *a, D3DXMATRIX *b);        // 0x55d780 (fixmath.cpp)
}

// The editor has no SetShaderMatrices of the game (dfbhd.exe 0x4fb7e0,
// the matrices of the shadows): the function at its place in the editor
// is SetWorldShaderMatrices (mdtcache.cpp).

int g_Unknownb7fe60[0x22e];                                  // 0xb7fe60, up to g_GSysCaps

// The matrices of the shadow projection (from the direction of the light).
extern D3DXMATRIX g_Unknownbea768;                           // 0xbea768, the view
D3DXMATRIX g_b808c8;                                         // 0xb808c8, its inverse
#define g_Unknownbea7a0 (g_Unknownbea768._43)                // 0xbea7a0, _43 of the view
D3DXMATRIX g_Unknownb79eb8;                                  // 0xb79eb8, the projection
extern D3DXMATRIX g_Unknownbea700;                           // 0xbea700, view * projection
extern D3DMATRIX g_Unknownbe8a70[4];                         // 0xbe8a70 (mdtcache.cpp)
extern GHWCAPS g_GSysCaps;                                   // 0xb80720 (gsys.cpp)
#define GSYSCAP(off) (*(int *)((char *)&g_GSysCaps + (off)))
extern "C" {
D3DXMATRIX *FMatrixInvert(D3DXMATRIX *m);                    // dfbhd.exe 0x55d920 (fixmath.cpp)
void SetViewMatrix(D3DXMATRIX *m, float fov);                // dfbhd.exe 0x4fbcc0
void SetTopShadowView(D3DVECTOR *dir, float size);           // dfbhd.exe 0x4fba40
void SetViewMatrixAt(D3DXMATRIX *m, float fov, float sx, float sy); // dfbhd.exe 0x4fbed0
}

// An orthographic projection of the box of size.
static inline D3DXMATRIX *ShadowProjection(D3DXMATRIX *m, float size)
{
    float f = 1.0f / size;

    memset(m, 0, sizeof(*m));
    m->_34 = 0;
    m->_33 = 0.00020000000949949026f;
    m->_43 = -4.0000002627493814e-05f;
    m->_44 = 1.0f;
    m->_22 = m->_11 = f;
    return m;
}

// The orthographic projection of the terrain shadows.
static inline D3DXMATRIX *ShadowProjection2(D3DXMATRIX *m, float size)
{
    float f = 1.0f / size;

    memset(m, 0, sizeof(*m));
    m->_33 = 0.0005000000237487257f;
    m->_43 = -5.0000002374872565e-05f;
    m->_34 = 0;
    m->_44 = 1.0f;
    m->_22 = m->_11 = f;
    return m;
}

// 0x41a9c0
// dfbhd.exe 0x4fbcc0: the view matrix m and the projection of fov (in degrees), and
// the shadow matrices of the stages. near: retail loads fovy for its push
// before the divide of the aspect, ours after it.
void SetViewMatrix(D3DXMATRIX *m, float fov)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    float fovy, aspect;
    float w, h;
    int i;

    g_Unknownbea768 = *m;
    g_b808c8 = *FMatrixInvert(&g_Unknownbea768);
    dev->SetTransform(D3DTS_VIEW, &g_Unknownbea768);
    w = (float)g_Viewport3D.Width;
    h = (float)g_Viewport3D.Height;
    // the brackets are needed: without them VC6 makes other code (the
    // permuter farm found this form)
    fovy = (float)(((((atan(tan(0.5f * (3.1415920f * (0.0055555557f * fov))) * (h / w)))) * 0x2)));
    aspect = w / h;
    {
        D3DXMATRIX p;

        D3DXMatrixPerspectiveFovLH(&p, fovy, aspect, g_Float64b4f0, g_Float64b4ec);
        dev->SetTransform(D3DTS_PROJECTION, &p);
        g_Unknownb79eb8 = p;
    }
    D3DXMatrixMultiply(&g_Unknownbea700, &g_Unknownbea768, &g_Unknownb79eb8);
    if (GSYSCAP(0x6c)) {
        g_Unknownbe8a70[0] = g_Unknownbea700;
        for (i = 1; i < 4; i++) {
            D3DXMATRIX p;

            D3DXMatrixPerspectiveFovLH(&p, fovy, aspect, g_Float64b4f0 + i * 0.00048828125f,
                                       g_Float64b4ec + i * 0.00048828125f);
            D3DXMatrixMultiply((D3DXMATRIX *)&g_Unknownbe8a70[i], &g_Unknownbea768, &p);
        }
    }
    D3DXMatrixTranspose((D3DXMATRIX *)g_Unknownb7fe60, &g_Unknownbea700);
    if (GSYSCAP(0x58)) {
        D3DXMATRIX m = g_b808c8;

        m._14 = m._24 = m._34 = m._41 = m._42 = m._43 = 0;
        m._44 = 1.0f;
        g_StageMatrix[2] = m;
    } else {
        D3DXMATRIX m;

        memset(&m, 0, sizeof(m));
        m._11 = m._22 = m._33 = m._44 = 1.0f;
        g_StageMatrix[2] = m;
    }
}
