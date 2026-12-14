// texcache.cpp -- the texture cache: the textures by name (%s:%c,
// %s:CA:%c, %s:B:%c, %s:BA:%c), the .PCX and .dds files and the .mdt
// files; the render states and the viewport of the 3D view.
// Reconstructed for dfsrc from dfbhd.exe (0x4f9f30..0x4fcbd0). The name
// of the file is ours.

#include "dfint.h"
#include <stdio.h>
#include <string.h>
#include <d3dx8math.h>
#include "render1.h"
#include "matcolor.h"
#include "display.h"

GMaterial *g_ReflectMat;                                     // 0xb80908
GTexture *g_GSysClip;                                        // 0xb808c4
#include "blk_gsys.h"
// 0xb8078c, the shadow matrices of the vertex shaders, is g_GSysCaps.m_6c (gsys.cpp).

D3DVIEWPORT8 g_Viewport3D;                                   // 0xbea6e0
float g_Float64b4ec = 1000.0f;                                       // 0x64b4ec
float g_Float64b4f0 = 0.2f;                                  // 0x64b4f0

char g_TexturePath[0x100];                                   // 0xb7a044

extern "C" {
int file_Exists(char *name);                                 // 0x564040 (nlib.h)
int file_ExistsEx(char *name);                               // 0x564200 (nlib.h)
extern "C" struct FILESTATE g_File;                          // 0xf65680 (file.c)
#define g_FileSource (*(int *)((char *)&g_File + 0x14))      // 0xf65694, g_File.diskFirst
}

// The sum of every second byte of a texture (its +0x24). The count down
// from (n + 1) / 2 is retail's form of the loop.
static inline int ByteSum(unsigned char *p, int n)
{
    int sum = 0;
    unsigned int k;

    if (n > 0) {
        k = (unsigned int)(n + 1) >> 1;
        do {
            sum += *p;
            p += 2;
        } while (--k);
    }
    return sum;
}

// 0x4f9f30: the texture of the file in the colour c ("%s:%c", c + '1'),
// from the cache, from a .dds file of the same name, or loaded (.TGA,
// .MDT or .PCX). Its +0x24 is the sum of every second byte of the data.
// near: the registers after the .dds path (retail loads the address of img
// for InitImage into ecx, ours into eax, and the three strstr calls all use
// ecx in retail) and those of the second sum loop. The sum loop with an
// explicit count down from (n + 1) / 2 and the goto to the shared FreeImage
// give the retail shape; a separate test of .MDT, err = 1 first and a return
// in each branch do not give the registers.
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
            goto done;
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
done:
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

extern "C++" int LoadPcxPicture(PICTURE *pic, char *name);   // 0x4ec9e0 (dxt.cpp)
unsigned char g_GrayTable[0x100];                            // 0xb79ef8

// 0x4fa6a0: the texture of the file name with the alpha of the PCX file
// alpha ("%s/%s:%c", c + '1'): from the cache, from a .dds file of the
// same name, or loaded (.TGA and .MDT keep their alpha; else the grey of
// each pixel of alpha is its alpha). Its +0x24 is the sum of every second
// byte of the data. near: the registers of the last sum loop (as
// LoadColorTexture).
// Tried in the m7 round, without result: ByteSum, sum += q[i], a count
// down do-while, the count in the loop test.
GTexture *LoadTexture2(char *name, char *alpha, int c, unsigned flags)
{
    char key[0x100];
    char path[0x100];
    PICTURE pic;
    IMAGEFILE img;
    GTexture *tex;
    char *p;
    int i, err, sum, n, j;
    unsigned char *q;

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
            n = img.size;
            q = (unsigned char *)img.data;
            sum = 0;
            for (j = 0; j < n; j += 2) {
                sum += *q;
                q += 2;
            }
            tex->m_24 = sum;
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
    q = (unsigned char *)img.data;
    n = img.height * img.width * 4;
    sum = 0;
    for (i = 0; i < n; i += 2) {
        sum += *q;
        q += 2;
    }
    tex->m_24 = sum;
    FreeImage(&img);
    FreePicture(&pic);
    return tex;
}

// 0x4faa50: the bump texture of the height map name ("%s:B:%c", c + '1'):
// the normal of each pixel from the red of its four neighbours (the map
// wraps), at the scale scale, in the colour; the alpha stays. near: the
// order of the loads of the neighbours and the temporaries of the normal.
GTexture *LoadBumpTexture(char *name, int c, unsigned flags, float scale)
{
    char key[0x100];
    char path[0x100];
    IMAGEFILE img;
    GTexture *tex;
    DWORD *out;
    char *p;
    int err;
    int x, y;
    int wmask, hmask;
    int ym, yp;
    int left, up, mid, dx, dy;
    int r, g, b;
    D3DXVECTOR3 v;

    img.data = 0;
    sprintf(key, "%s:B:%c", name, c + '1');
    tex = Ghw_FindTexture(key);
    if (tex)
        return tex;
    InitImage(&img);
    sprintf(path, "%s%s", g_TexturePath, name);
    _strupr(path);
    p = strstr(path, ":");
    if (p)
        *p = 0;
    if (strstr(path, ".TGA"))
        err = LoadTGA(&img, path);
    else if (strstr(path, ".PCX"))
        err = LoadPicture(&img, path);
    else
        err = 1;
    if (err)
        return 0;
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

unsigned char g_Unknownb8090c[0x100];                        // 0xb8090c, the grey of each colour of a palette

// 0x4fadf0 (near: registers and the order of the loads): the bump texture with alpha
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

#ifdef DFSRC_MODERN
    // the alpha is 1; without a kind, the colour is white: the callers
    // multiply the light by it (retail sets nothing: RETAIL_BUGS.md)
    c.a = 1.0f;
    c.r = 1.0f;
    c.g = 1.0f;
    c.b = 1.0f;
#endif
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
D3DCOLORVALUE FlickerColor(DFINT flicker)
{
    return FlickerColorAt((FLICKER *)flicker, ((unsigned)g_Unknownb807bc << 8) / 1000);
}

// 0x4fc310
int PackColor(float r, float g, float b)
{
    return (int)(b * 255.0f) - ((((int)(r * -255.0f) << 8) + (int)(g * -255.0f)) << 8);
}



// The wave of a control at the time.
inline int CtrlWave(CTRLSPEC *c, int time)
{
    return g_WaveTables.Value(c->kind, (c->rate * time & 0xffff) + (c->reg << 8));
}

inline int CtrlInt(CTRLSPEC *c, int time)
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

// 0x4fc350: the value at the time, of 255 (1.0 without a kind). The
// integer value comes from the inline CtrlInt: this gives retail's late
// push of edi and the kind in cl.
float CtrlValue(CTRLSPEC *c, int time)
{
    float r = 1.0f;

    if (c->kind & 0xf0)
        r = CtrlInt(c, time) * (1.0f / 255.0f);
    return r;
}

// The value now, << 8, of a control with a kind.
inline float CtrlIntNow(CTRLSPEC *c)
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

// 0x4fc3f0: the value now (the time of the frame in 1/256 s), << 8.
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

// 0x4fc4a0 (near: the schedule of the colour stores): the lights of the scene: the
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
    int s, c, x, y;

    g_SceneLights = *l;
    g_SceneLights.suncolor.a = 0;
    g_SceneLights.color2.a = 0;
    g_SceneLights.sky.a = 0;
    g_SceneLights.ground.a = 0;
    if (g_SceneLights.sun) {
        memset(&light, 0, sizeof(light));
        light.Type = D3DLIGHT_DIRECTIONAL;
        light.Diffuse = g_SceneLights.suncolor;
        SinCos2(0x9ffff600, &s, &c);
        x = FixedMul(s >> 6, 0xfc1c);
        y = FixedMul(-c >> 6, 0xfc1c);
        v.x = -0.17364501953125f;
        v.y = y * (1.0f / 65536);
        v.z = x * (1.0f / 65536);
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

// 0x4fcb70
void Unknown4fcb70(DFINT a)
{
    Ghw_GetDevice();
    SetSceneLights((SCENELIGHTS *)a);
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

extern D3DMATRIX g_StageMatrix[24];                          // 0xe9f128 (gpermute.cpp)
extern D3DXMATRIX g_b808c8;                                  // 0xb808c8, the inverse of the view
extern "C" {
D3DXMATRIX *FMatrixFromDir(D3DVECTOR *dir);                  // 0x55dfe0 (fixmath.cpp)
D3DXMATRIX *FMulMatrix(D3DXMATRIX *a, D3DXMATRIX *b);        // 0x55d780 (fixmath.cpp)
}

// The matrix of the direction dir, scaled by s, that moves pos to 0 (in
// the view of the shadows when inv).
static inline void ShadowTexMatrix(D3DXMATRIX *m, D3DVECTOR *dir, float s, float *pos, int inv)
{
    *m = *FMatrixFromDir(dir);
    m->_11 *= s;
    m->_12 *= s;
    m->_13 *= s;
    m->_21 *= s;
    m->_22 *= s;
    m->_23 *= s;
    m->_31 *= s;
    m->_32 *= s;
    m->_33 *= s;
    m->_41 = -(m->_11 * pos[0] + m->_21 * pos[1] + m->_31 * pos[2]);
    m->_42 = -(m->_12 * pos[0] + m->_22 * pos[1] + m->_32 * pos[2]);
    m->_43 = -(m->_13 * pos[0] + m->_23 * pos[1] + m->_33 * pos[2]);
    if (inv)
        *m = *FMulMatrix(&g_b808c8, m);
}

// 0x4fb510: the two texture matrices of a shadow of size at pos: the
// first one from dir, the second one from dir2 (its x and the z of the
// first one, 1/3 of it).
void ShadowTexMatrices(D3DMATRIX *m1, D3DMATRIX *m2, D3DVECTOR *dir, float size,
                       float *pos, D3DVECTOR *dir2, int inv)
{
    float c[4];
    D3DXMATRIX m;
    D3DMATRIX r;

    size = 0.5f / size;
    ShadowTexMatrix(&m, dir, size, pos, inv);
    m._12 *= -1.0f;
    m._22 *= -1.0f;
    m._32 *= -1.0f;
    m._42 *= -1.0f;
    m._41 += 0.5f;
    m._42 += 0.5f;
    c[0] = m._13;
    *m1 = m;
    c[1] = m._23;
    c[2] = m._33;
    c[3] = m._43;
    ShadowTexMatrix(&m, dir2, size, pos, inv);
    memset(&r, 0, sizeof(r));
    r._11 = m._13;
    r._21 = m._23;
    r._31 = m._33;
    r._41 = m._43 + 0.5f;
    r._12 = c[0] * size * 0.333f;
    r._22 = c[1] * size * 0.333f;
    r._32 = c[2] * size * 0.333f;
    r._42 = c[3] * size * 0.333f + 0.5f;
    *m2 = r;
}

// 0x4fb7e0: the matrices of the view to the vertex shader constants 0x20
// and 0x24 (ShadowTexMatrices makes them; with 1 first, kept in the
// globals).
void SetShaderMatrices(D3DVECTOR *dir, float size, float *pos, D3DVECTOR *dir2)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    D3DMATRIX m1, m2;

    ShadowTexMatrices(&m1, &m2, dir, size, pos, dir2, 1);
    g_StageMatrix[10] = m1;
    g_StageMatrix[11] = m2;
    ShadowTexMatrices(&m1, &m2, dir, size, pos, dir2, 0);
    dev->SetVertexShaderConstant(0x20, &m1, 4);
    dev->SetVertexShaderConstant(0x24, &m2, 4);
}

int g_Unknownb7fe60[0x22e];                                  // 0xb7fe60, up to g_GSysCaps

// The matrices of the shadow projection (from the direction of the light).
extern D3DXMATRIX g_Unknownbea768;                           // 0xbea768, the view
D3DXMATRIX g_b808c8;                                         // 0xb808c8, its inverse
#define g_Unknownbea7a0 (g_Unknownbea768._43)                // 0xbea7a0, _43 of the view
extern D3DXMATRIX g_Unknownb79eb8;                           // 0xb79eb8, the projection
extern D3DXMATRIX g_Unknownbea700;                           // 0xbea700, view * projection
extern D3DMATRIX g_Unknownbe8a70[4];                         // 0xbe8a70 (mdtcache.cpp)
extern GHWCAPS g_GSysCaps;                                   // 0xb80720 (gsys.cpp)
#define GSYSCAP(off) (*(int *)((char *)&g_GSysCaps + (off)))
extern "C" {
D3DXMATRIX *FMatrixInvert(D3DXMATRIX *m);                    // 0x55d920 (fixmath.cpp)
void SetViewMatrix(D3DXMATRIX *m, float fov);                // 0x4fbcc0
void SetTopShadowView(D3DVECTOR *dir, float size);           // 0x4fba40
void SetViewMatrixAt(D3DXMATRIX *m, float fov, float sx, float sy); // 0x4fbed0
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

// 0x4fb880: the view and the projection of the shadows from the
// direction dir (an orthographic box of size). near: retail loads the
// vtable of dev and pushes dev after the stores of the projection, ours
// before them.
void Unknown4fb880(D3DVECTOR *dir, float size)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    D3DXMATRIX p;

    g_Unknownbea768 = *FMatrixFromDir(dir);
    g_b808c8 = *FMatrixInvert(&g_Unknownbea768);
    g_Unknownbea7a0 = size + size;
    dev->SetTransform(D3DTS_VIEW, &g_Unknownbea768);
    dev->SetTransform(D3DTS_PROJECTION, ShadowProjection(&p, size));
    g_Unknownb79eb8 = p;
    D3DXMatrixMultiply(&g_Unknownbea700, &g_Unknownbea768, &g_Unknownb79eb8);
    if (GSYSCAP(0x6c)) {
        g_Unknownbe8a70[0] = g_Unknownbea700;
        g_Unknownbe8a70[1] = g_Unknownbea700;
        g_Unknownbe8a70[2] = g_Unknownbea700;
        g_Unknownbe8a70[3] = g_Unknownbea700;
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

// 0x4fba40: the same as Unknown4fb880 for a view from above: x of the view
// is -y of the world, y of the view is the direction dir.
void SetTopShadowView(D3DVECTOR *dir, float size)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    D3DXVECTOR3 d;
    D3DMATRIX v;
    D3DXMATRIX p;

    d = *(D3DXVECTOR3 *)dir;
    D3DXVec3Normalize(&d, &d);
    memset(&v, 0, sizeof(v));
    v._11 = 0;
    v._12 = -1.0f;
    v._13 = 0;
    v._21 = d.z;
    v._22 = -d.x;
    v._23 = d.y;
    v._31 = 1.0f;
    v._32 = 0;
    v._33 = 0;
    v._44 = 1.0f;
    *(D3DMATRIX *)&g_Unknownbea768 = v;
    g_b808c8 = *FMatrixInvert(&g_Unknownbea768);
    g_Unknownbea7a0 += 0.1f;
    dev->SetTransform(D3DTS_VIEW, &g_Unknownbea768);
    dev->SetTransform(D3DTS_PROJECTION, ShadowProjection2(&p, size));
    g_Unknownb79eb8 = p;
    D3DXMatrixMultiply(&g_Unknownbea700, &g_Unknownbea768, &g_Unknownb79eb8);
    if (GSYSCAP(0x6c)) {
        g_Unknownbe8a70[0] = g_Unknownbea700;
        g_Unknownbe8a70[1] = g_Unknownbea700;
        g_Unknownbe8a70[2] = g_Unknownbea700;
        g_Unknownbe8a70[3] = g_Unknownbea700;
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

// 0x4fbcc0: the view matrix m and the projection of fov (in degrees), and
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
#ifdef DFSRC_MODERN
    /* Hor+: a view wider than 4:3 keeps the vertical field of view of
     * 4:3; fov is across a 4:3 view (display.cpp) */
    fovy = (float)(atan(tan(0.5f * (3.1415920f * (0.0055555557f * fov))) * (h / w)
                        * display_Aspect(w, h)) * 2);
#else
    fovy = (float)(((((atan(tan(0.5f * (3.1415920f * (0.0055555557f * fov))) * (h / w)))) * 0x2)));
#endif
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

// 0x4fbed0: the same with the viewport scaled by sx, sy. near: retail
// loads the far plane after the multiply by sx, ours before it. The form
// of SetViewMatrix's expression for fovy and sx * width do not give it;
// note: sx * width here makes SetViewMatrix (before it in the file) not
// identical.
void SetViewMatrixAt(D3DXMATRIX *m, float fov, float sx, float sy)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    float fovy, aspect;
    float w, h;
    int i;

    g_Unknownbea768 = *m;
    g_b808c8 = *FMatrixInvert(&g_Unknownbea768);
    dev->SetTransform(D3DTS_VIEW, &g_Unknownbea768);
    w = g_Viewport3D.Width * sx;
    h = g_Viewport3D.Height * sy;
#ifdef DFSRC_MODERN
    /* Hor+, as SetViewMatrix: the aspect of the viewport, not of the
     * scales sx and sy */
    fovy = (float)(atan(tan(0.5f * (3.1415920f * (fov * 0.0055555557f))) * (h / w)
                        * display_Aspect((float)g_Viewport3D.Width,
                                         (float)g_Viewport3D.Height)) * 2);
#else
    fovy = (float)(atan(tan(0.5f * (3.1415920f * (fov * 0.0055555557f))) * (h / w)) * 2);
#endif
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
