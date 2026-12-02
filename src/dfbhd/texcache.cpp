// texcache.cpp -- the texture cache: the textures by name (%s:%c,
// %s:CA:%c, %s:B:%c, %s:BA:%c), the .PCX and .dds files and the .mdt
// files; the render states and the viewport of the 3D view.
// Reconstructed for dfsrc from dfbhd.exe (0x4f9f30..0x4fcbd0). The name
// of the file is ours.

#include <stdio.h>
#include <string.h>
#include "render1.h"

D3DVIEWPORT8 g_Viewport3D;                                   // 0xbea6e0
float g_Float64b4ec = 1000.0f;                                       // 0x64b4ec
float g_Float64b4f0 = 0.2f;                                  // 0x64b4f0

char g_TexturePath[0x100];                                   // 0xb7a044

extern "C" {
int file_Exists(char *name);                                 // 0x564040 (nlib.h)
int file_ExistsEx(char *name);                               // 0x564200 (nlib.h)
extern int g_FileSource;                                     // 0xf65694 (the C library)
}

// The sum of every second byte of a texture (its +0x24).
static inline int ByteSum(unsigned char *p, int n)
{
    int sum = 0;
    int i;

    for (i = 0; i < n; i += 2)
        sum += p[i];
    return sum;
}

// 0x4f9f30: the texture of the file in the colour c ("%s:%c", c + '1'),
// from the cache, from a .dds file of the same name, or loaded (.TGA,
// .MDT or .PCX). Its +0x24 is the sum of every second byte of the data.
// near: retail counts the sum loops down from (n + 1) / 2 with a pointer;
// ours keeps the index (also with a pointer, unsigned, a count down).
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
            tex->m_24 = ByteSum((unsigned char *)img.data, img.size);
            FreeImage(&img);
            return tex;
        }
    }
    InitImage(&img);
    sprintf(path, "%s%s", g_TexturePath, name);
    _strupr(path);
    if (strstr(path, ".TGA") || strstr(path, ".MDT"))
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
    tex->m_24 = ByteSum((unsigned char *)img.data, img.width * img.height * 4);
    FreeImage(&img);
    return tex;
}

// 0x4fa1b0: the texture of the file in the colour c ("%s:%c", c + '1')
// at twice the brightness, from the cache or loaded (.TGA or .PCX).
GTexture *LoadBrightTexture(char *name, int c, unsigned flags)
{
    char key[0x100];
    char path[0x100];
    IMAGEFILE img;
    GTexture *tex;
    int i, err;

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
    else if (strstr(path, ".PCX"))
        err = LoadPicture(&img, path);
    else
        err = 1;
    if (err)
        return 0;
    for (i = 0; i < img.width * img.height; i++) {
        DWORD p = ((DWORD *)img.data)[i];
        int r = (p & 0xff0000) << 1;
        int g = (p & 0xff00) << 1;
        int b = (p & 0xff) << 1;
        if (r > 0xff0000)
            r = 0xff0000;
        if (g > 0xff00)
            g = 0xff00;
        if (b > 0xff)
            b = 0xff;
        ((DWORD *)img.data)[i] = (p & 0xff000000) + b + g + r;
    }
    if (strstr(path, ".TGA"))
        flags |= 0x100000;
    tex = Ghw_CreateTexture(key, img.data, img.width, img.height, c, flags);
    FreeImage(&img);
    return tex;
}

// 0x4fa360: the texture of the file in the colour c ("%s:%c", c + '1'),
// from the cache or loaded (.TGA, .MDT or .PCX; the PCX pixels become the
// alpha of white), with a sum of its bytes in m_24. near: retail keeps
// the sum in esi and counts in eax (ours: the sum in edx, the count in esi).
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

// 0x4fa500: the alpha texture of the file in the colour c ("%s:CA:%c",
// c + '1'): its pixels become the alpha of white (inverted with the flag
// 0x100).
GTexture *LoadAlphaTexture(char *name, int c, unsigned flags)
{
    char key[0x100];
    char path[0x100];
    IMAGEFILE img;
    GTexture *tex;
    int i, err;

    img.data = 0;
    sprintf(key, "%s:CA:%c", name, c + '1');
    tex = Ghw_FindTexture(key);
    if (tex)
        return tex;
    InitImage(&img);
    sprintf(path, "%s%s", g_TexturePath, name);
    _strupr(path);
    if (strstr(path, ".TGA"))
        err = LoadTGA(&img, path);
    else if (strstr(path, ".PCX"))
        err = LoadPicture(&img, path);
    else
        err = 1;
    if (err)
        return 0;
    if (flags & 0x100) {
        for (i = 0; i < img.width * img.height; i++)
            ((DWORD *)img.data)[i] = ~(((DWORD *)img.data)[i] << 24) | 0xffffff;
    } else {
        for (i = 0; i < img.width * img.height; i++)
            ((DWORD *)img.data)[i] = (((DWORD *)img.data)[i] << 24) | 0xffffff;
    }
    tex = Ghw_CreateTexture(key, img.data, img.width, img.height, c, flags | 0x100000);
    FreeImage(&img);
    return tex;
}

// 0x4fb430
void LightingOff(void)
{
    Ghw_GetDevice()->SetRenderState(D3DRS_LIGHTING, 0);
}

// 0x4fb450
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

// 0x4fb4b0: the same with the far plane at 0.1.
void SetViewportNear(DWORD x, DWORD y, DWORD w, DWORD h)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    D3DVIEWPORT8 vp;

    vp.X = x;
    vp.Y = y;
    vp.Width = w;
    vp.Height = h;
    vp.MinZ = 0.0f;
    vp.MaxZ = 0.1f;
    g_Viewport3D = vp;
    dev->SetViewport(&vp);
}

// 0x4fbc80: the previous value.
float SetFloat64b4ec(float v)
{
    float old = g_Float64b4ec;

    g_Float64b4ec = v;
    return old;
}

// 0x4fbca0
float SetFloat64b4f0(float v)
{
    float old = g_Float64b4f0;

    g_Float64b4f0 = v;
    return old;
}

// 0x4fc0e0
void SetWorldMatrix(D3DMATRIX *m)
{
    Ghw_GetDevice()->SetTransform(D3DTS_WORLD, m);
}

float g_FogStart;                                            // 0xb808c0
float g_FogEnd;                                              // 0xb7fe58

// 0x4fc100: mode 0: no fog; 2 and 3: the fog starts at a half and at a
// quarter of its end.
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
}

int g_Unknownb807bc;                                         // 0xb807bc, the time of the frame (timeGetTime)

extern int g_CtrlRegs[256];                                  // 0xb5baf4 (lod.cpp)
class CWaveTables {
public:
    int Value(int wave, int phase);                             // 0x536dc0 (rstream1.cpp)
};
extern CWaveTables g_WaveTables;                             // 0xe142b0 (rstream1.cpp)


// 0x4fc170: the colour of a flicker at the time (in 1/256 s). Retail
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

// 0x4fc2c0
D3DCOLORVALUE FlickerColor(int flicker)
{
    return FlickerColorAt((FLICKER *)flicker, ((unsigned)g_Unknownb807bc << 8) / 1000);
}

// 0x4fc310
int PackColor(float r, float g, float b)
{
    return (int)(b * 255.0f) - ((((int)(r * -255.0f) << 8) + (int)(g * -255.0f)) << 8);
}



// 0x4fc350: the value at the time, of 255 (1.0 without a kind). near:
// retail keeps the kind in cl and shares the tail of 0x18 and the wave.
float CtrlValue(CTRLSPEC *c, int time)
{
    float r = 1.0f;
    int lo, range;

    if (c->kind & 0xf0) {
        lo = c->lo;
        range = c->hi - lo;
        if (c->kind == 0x18)
            r = lo * (1.0f / 255.0f);
        else if (c->kind == 0x71)
            r = (((g_CtrlRegs[c->reg] * range) >> 16) + lo) * (1.0f / 255.0f);
        else
            r = (((g_WaveTables.Value(c->kind, (unsigned short)(c->rate * time) + (c->reg << 8)) * range) >> 16) + c->lo) * (1.0f / 255.0f);
    }
    return r;
}

// 0x4fc3f0: the value now (the time of the frame in 1/256 s), << 8.
// near: registers and the order of the loads.
float CtrlValueNow(CTRLSPEC *c)
{
    int lo, range;

    if (!(c->kind & 0xf0))
        return 0.0f;
    lo = c->lo << 8;
    range = c->hi - c->lo;
    if (c->kind == 0x18)
        return (float)lo;
    if (c->kind == 0x71)
        return (float)(((g_CtrlRegs[c->reg] * range) >> 8) + lo);
    return (float)(((g_WaveTables.Value(c->kind, (unsigned short)((((unsigned int)g_Unknownb807bc << 8) / 1000) * c->rate) + (c->reg << 8)) * range) >> 8) + lo);
}

// 0x4fcb70
void Unknown4fcb70(int a)
{
    Ghw_GetDevice();
    Unknown4fc4a0(a);
}

// 0x4fcb90
void LightsOff(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();

    dev->LightEnable(0, FALSE);
    dev->LightEnable(1, FALSE);
    dev->LightEnable(2, FALSE);
    dev->LightEnable(3, FALSE);
}

extern D3DMATRIX g_ViewMatrix;                               // 0xe9f3a8 (in the .bss of GLib2, P13)
extern D3DMATRIX g_ProjMatrix;                               // 0xe9f3e8

// 0x4fb7e0: the matrices of the view to the vertex shader constants 0x20
// and 0x24 (Unknown4fb510 makes them; with 1 first, kept in the globals).
void SetShaderMatrices(int a, int b, int c, int d)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    D3DMATRIX m1, m2;

    Unknown4fb510(&m1, &m2, a, b, c, d, 1);
    g_ViewMatrix = m1;
    g_ProjMatrix = m2;
    Unknown4fb510(&m1, &m2, a, b, c, d, 0);
    dev->SetVertexShaderConstant(0x20, &m1, 4);
    dev->SetVertexShaderConstant(0x24, &m2, 4);
}
