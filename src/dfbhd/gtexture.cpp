// gtexture.cpp -- GLib2's textures: their creation from memory, from
// files and as render targets, their memory counts, their list and its
// search by name, and the copy of their pixels.
// Reconstructed for dfsrc from dfbhd.exe (0x5b6e00..0x5b8900).

#include <string.h>
#include <windows.h>
#include <d3d8.h>
#include <d3dx8.h>
#include "glib.h"

int g_MaxTexHeight;                 // 0xecd81c
int g_MaxTexWidth;                  // 0xecd820
GTexture *g_TexList;                // 0xecd824
int g_TexNew;                       // 0xecd828: the bytes first used in this frame
int g_TexUsed;                      // 0xecd82c: the bytes used in this frame
int g_TexMem;                       // 0xecd830: the bytes of all the textures
RECT g_ClipRect;                    // 0xecd608
GUserTexture *g_UserTexList;        // 0xecd618

void BoxFilter(DWORD *dst, DWORD *src, unsigned width, unsigned height); // 0x5b7bc0

// 0x5b6e30. The rectangle that the clipped draws keep to.
void Ghw_SetClipRect(const RECT *r)
{
    g_ClipRect = *r;
}

// 0x5b6e60. near (as 0x5b6f40): retail computes t * b->rhw before
// s * a->rhw; our compiler puts the products of a first.
// The clip of a line from a to b at an edge: out gets the point on
// the edge. 0: both are inside, -1: both are outside, 1: a is outside,
// 2: b is outside.
int ClipLeft(GCLIPVERTEX *a, GCLIPVERTEX *b, GCLIPVERTEX *out, float e)
{
    float t, s;
    int r;

    if (a->x < e) {
        if (b->x < e)
            return -1;
        t = (e - a->x) / (b->x - a->x);
        r = 1;
    } else {
        if (!(b->x < e))
            return 0;
        t = (e - a->x) / (b->x - a->x);
        r = 2;
    }
    s = 1.0f - t;
    out->x = e;
    out->y = s * a->y + t * b->y;
    out->z = s * a->z + t * b->z;
    out->rhw = t * b->rhw + s * a->rhw;
    out->u = (b->u * b->rhw * t + s * a->u * a->rhw) / out->rhw;
    out->v = (b->v * b->rhw * t + s * a->v * a->rhw) / out->rhw;
    out->diffuse = a->diffuse;
    out->specular = a->specular;
    return r;
}

// 0x5b6f40: near (see ClipLeft).
int ClipRight(GCLIPVERTEX *a, GCLIPVERTEX *b, GCLIPVERTEX *out, float e)
{
    float t, s;
    int r;

    if (a->x > e) {
        if (b->x > e)
            return -1;
        t = (e - a->x) / (b->x - a->x);
        r = 1;
    } else {
        if (!(b->x > e))
            return 0;
        t = (e - a->x) / (b->x - a->x);
        r = 2;
    }
    s = 1.0f - t;
    out->x = e;
    out->y = s * a->y + t * b->y;
    out->z = s * a->z + t * b->z;
    out->rhw = t * b->rhw + s * a->rhw;
    out->u = (b->u * b->rhw * t + s * a->u * a->rhw) / out->rhw;
    out->v = (b->v * b->rhw * t + s * a->v * a->rhw) / out->rhw;
    out->diffuse = a->diffuse;
    out->specular = a->specular;
    return r;
}

// 0x5b78e0
GUserTexture::~GUserTexture()
{
    GUserTexture *p;

    g_TexMem -= m_Size;
    Ghw_StatSub(10, m_Size);
    if (m_pTex) {
        m_pTex->Release();
        m_pTex = 0;
    }
    if (g_UserTexList == this) {
        g_UserTexList = m_pNext;
    } else {
        for (p = g_UserTexList; p; p = p->m_pNext)
            if (p->m_pNext == this)
                p->m_pNext = m_pNext;
    }
}

// 0x5b7980
void GTexture::ResetStats()
{
    g_TexNew = g_TexUsed = 0;
}

// 0x5b7990. The texture is used in this frame.
void GTexture::Touch(int frame)
{
    g_TexUsed += m_Size;
    if (frame != m_Frame) {
        m_Frame = frame;
        g_TexNew += m_Size;
    }
}

// 0x5b79c0
void GTexture::DestroyAll()
{
    while (g_TexList)
        delete g_TexList;
    g_TexMem = 0;
}

// 0x5b7a00
void GTexture::SetLimits(int width, int height)
{
    g_MaxTexWidth = width;
    g_MaxTexHeight = height;
}

// 0x5b7a20
GTexture::GTexture(const char *name) : GObject(1)
{
    m_pTex = 0;
    m_0c = 0;
    m_10 = 0;
    m_14 = 0;
    m_Flags = 0;
    m_Size = 0;
    m_Frame = 0;
    m_24 = 0;
    strcpy(m_Name, name);
    m_68 = 0;
    m_pNext = g_TexList;
    g_TexList = this;
}

// 0x5b7a90
GTexture::~GTexture()
{
    GTexture *p;

    g_TexMem -= m_Size;
    Ghw_StatSub(1, m_Size);
    if (m_pTex) {
        m_pTex->Release();
        m_pTex = 0;
    }
    if (g_TexList == this) {
        g_TexList = m_pNext;
    } else {
        for (p = g_TexList; p; p = p->m_pNext)
            if (p->m_pNext == this)
                p->m_pNext = m_pNext;
    }
}

// 0x5b7b30. Copies 32-bit pixels (the argument of Ghw_SetTextureLod)
// into the first level and makes the other levels from it.
void GTexture::SetLod(int pixels)
{
    IDirect3DSurface8 *surf;
    RECT r;

    if (!m_pTex)
        return;
    if (m_pTex->GetSurfaceLevel(0, &surf) >= 0) {
        r.left = 0;
        r.top = 0;
        r.right = m_0c;
        r.bottom = m_10;
        D3DXLoadSurfaceFromMemory(surf, 0, 0, (LPCVOID)pixels, D3DFMT_A8R8G8B8,
                                  m_0c * 4, 0, &r, D3DX_FILTER_NONE, 0);
        surf->Release();
    }
    if (m_68 > 1)
        D3DXFilterTexture(m_pTex, 0, 0, D3DX_FILTER_BOX);
}

// 0x5b7bc0. The mean of each 2x2 square of src (2*width by 2*height
// pixels) into dst.
void BoxFilter(DWORD *dst, DWORD *src, unsigned width, unsigned height)
{
    DWORD *srow, *drow;
    unsigned x, y;
    DWORD a, b, c, d, va, vr, vg, vb;

    srow = src;
    drow = dst;
    for (y = 0; y < height; y++) {
        dst = drow;
        src = srow;
        for (x = 0; x < width; x++) {
            a = src[0];
            b = src[1];
            c = src[width * 2];
            d = src[width * 2 + 1];
            va = (((d & 0xff000000) >> 8) + ((c & 0xff000000) >> 8)
                  + ((b & 0xff000000) >> 8) + ((a & 0xff000000) >> 8)) >> 18;
            vr = ((d & 0xff0000) + (c & 0xff0000) + (b & 0xff0000) + (a & 0xff0000)) >> 18;
            vg = ((d & 0xff00) + (c & 0xff00) + (b & 0xff00) + (a & 0xff00)) >> 10;
            vb = ((d & 0xff) + (c & 0xff) + (b & 0xff) + (a & 0xff)) >> 2;
            *dst++ = (((((va << 8) + vr) << 8) + vg) << 8) + vb;
            src += 2;
        }
        srow += width * 4;
        drow += width;
    }
}

// 0x5b7d30. near: registers and the loop (retail keeps the sizes in ecx
// and edx and does not copy the head of the loop).
// Makes the pixels smaller by halves, for the flags (0x10000
// and 0x20000: one and two halves; 0x1000, 0x2000, 0x4000: not larger
// than 512, 256, 128) and the largest size of the device.
DWORD *GTexture::Reduce(DWORD *pix, DWORD flags)
{
    int w, h, n, max;
    DWORD *src, *dst;

    n = 0;
    w = m_0c;
    h = m_10;
    if (flags & 0x20000) {
        w >>= 2;
        h >>= 2;
        n = 2;
    } else if (flags & 0x10000) {
        w >>= 1;
        h >>= 1;
        n = 1;
    }
    max = g_MaxTexWidth;
    if ((flags & 0x1000) && max > 0x200)
        max = 0x200;
    if ((flags & 0x2000) && max > 0x100)
        max = 0x100;
    if ((flags & 0x4000) && max > 0x80)
        max = 0x80;
    while (w > max || h > max) {
        w >>= 1;
        h >>= 1;
        n++;
    }
    if (!n)
        return pix;
    src = pix;
    do {
        m_10 >>= 1;
        m_0c >>= 1;
        dst = new DWORD[m_0c * m_10 * 4];
        if (!dst)
            return pix;
        BoxFilter(dst, src, m_0c, m_10);
        if (src != pix)
            delete src;
        src = dst;
    } while (--n);
    return dst;
}

// 0x5b7e30. near: as InitFromFile (the test of flag 0x100000).
// Makes the texture from 32-bit pixels (made smaller first,
// see Reduce) with its levels.
void GTexture::Create(int width, int height, void *data, DWORD flags)
{
    DWORD *pix;
    int levels, n;
    D3DFORMAT fmt;
    IDirect3DSurface8 *surf;
    RECT r;

    if (flags & 0x10000000)
        return;
    m_10 = height;
    m_0c = width;
    pix = Reduce((DWORD *)data, flags);
    m_Size = m_0c * m_10 * 4;
    g_TexMem += m_Size;
    levels = 0;
    for (n = m_0c < m_10 ? m_0c : m_10; n > 2; n >>= 1)
        levels++;
    if (levels > 4)
        levels = 4;
    m_68 = levels;
    if (flags & 0x40000)
        m_68 = 1;
    if (flags & 0x80000)
        m_68 = m_68 > 3 ? 3 : m_68;
    if (g_Ghw.m_b16Bit) {
        if (flags & 0x100000)
            fmt = D3DFMT_A4R4G4B4;
        else
            fmt = (flags & 0x200000) ? D3DFMT_A8R8G8B8 : D3DFMT_R5G6B5;
    } else {
        fmt = (flags & 0x100000) ? D3DFMT_A8R8G8B8 : D3DFMT_A8R8G8B8;
    }
    D3DXCreateTexture(g_Ghw.m_pDevice, m_0c, m_10, m_68, 0, fmt, D3DPOOL_MANAGED, &m_pTex);
    if (!m_pTex) {
        if (pix != data)
            delete pix;
        return;
    }
    Ghw_StatAdd(1, m_Size);
    if (m_pTex->GetSurfaceLevel(0, &surf) >= 0) {
        r.left = 0;
        r.top = 0;
        r.right = width;
        r.bottom = height;
        D3DXLoadSurfaceFromMemory(surf, 0, 0, pix, D3DFMT_A8R8G8B8, m_0c * 4, 0, &r,
                                  D3DX_FILTER_NONE, 0);
        surf->Release();
    }
    if (m_68 > 1)
        D3DXFilterTexture(m_pTex, 0, 0, D3DX_FILTER_BOX);
    if (pix != data)
        delete pix;
}

// 0x5b81b0. near: retail keeps a test of flag 0x100000 whose two
// formats are the same.
// Loads the texture from a file with D3DX (flag 0x10000000:
// not at all; 0x40000: one level; 0x80000: three levels at most;
// 0x80000000: one level in the format of the file).
void GTexture::InitFromFile(const char *name, DWORD flags)
{
    D3DXIMAGE_INFO info;
    D3DFORMAT fmt;

    if (flags & 0x10000000)
        return;
    m_68 = 4;
    if (flags & 0x40000)
        m_68 = 1;
    if (flags & 0x80000)
        m_68 = m_68 > 3 ? 3 : m_68;
    if (flags & 0x80000000) {
        m_68 = fmt = D3DFMT_UNKNOWN;
    } else {
        fmt = (flags & 0x100000) ? D3DFMT_A8R8G8B8 : D3DFMT_A8R8G8B8;
    }
    D3DXCreateTextureFromFileExA(g_Ghw.m_pDevice, name, D3DX_DEFAULT, D3DX_DEFAULT, m_68, 0,
                                 fmt, D3DPOOL_MANAGED, D3DX_FILTER_NONE, D3DX_FILTER_LINEAR,
                                 0, &info, 0, &m_pTex);
    m_10 = info.Height;
    m_0c = info.Width;
    m_Size = info.Height * info.Width * 4;
    g_TexMem += m_Size;
    Ghw_StatAdd(1, m_Size);
}

// 0x5b8770. Copies the pixels of a level (32 bits) to dst.
void GTexture::GetPixels(DWORD *dst, int level)
{
    int w, h, x, y;
    IDirect3DTexture8 *tmp;
    IDirect3DSurface8 *src, *surf;
    D3DLOCKED_RECT lr;
    DWORD *s, *d;

    w = m_0c >> level;
    h = m_10 >> level;
    if (!m_pTex)
        return;
    D3DXCreateTexture(g_Ghw.m_pDevice, w, h, 1, 0, D3DFMT_A8R8G8B8,
                      D3DPOOL_SYSTEMMEM, &tmp);
    m_pTex->GetSurfaceLevel(level, &src);
    tmp->GetSurfaceLevel(0, &surf);
    D3DXLoadSurfaceFromSurface(surf, 0, 0, src, 0, 0, D3DX_FILTER_NONE, 0);
    d = dst;
    surf->LockRect(&lr, 0, D3DLOCK_READONLY);
    for (y = 0; y < h; y++) {
        s = (DWORD *)((BYTE *)lr.pBits + y * lr.Pitch);
        for (x = 0; x < w; x++)
            *d++ = *s++;
    }
    src->Release();
    surf->Release();
    tmp->Release();
}

// 0x5b8850
void GTexture::GetSize(int *width, int *height)
{
    *width = m_0c;
    *height = m_10;
}

// 0x5b8870
int GTexture::IsValid(GTexture *t)
{
    GTexture *p;

    for (p = g_TexList; p; p = p->m_pNext)
        if (p == t)
            return 1;
    return 0;
}

// 0x5b88a0
GTexture *GTexture::Find(const char *name)
{
    GTexture *t;

    for (t = g_TexList; t; t = t->m_pNext)
        if (!strcmp(t->m_Name, name))
            return t;
    return 0;
}
