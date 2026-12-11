// gtexture.cpp -- GLib2's textures: their creation from memory, from
// files and as render targets, their memory counts, their list and its
// search by name, and the copy of their pixels.
// The copy of the mission editor (dfbhdmed.exe), from the game's file:
// the editor links an earlier version of GLib2. A function without an
// address in the editor is not in its image (the link of the editor does
// not keep it).
// Reconstructed for dfsrc from dfbhd.exe (0x5b6e00..0x5b8900).

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <d3d8.h>
#include <d3dx8.h>
#include "../dfbhd/glib.h"

GEMPTY g_GTexUnknown1;              // (dfbhd.exe 0x5b6e00): the initialisers are only `ret`
GEMPTY g_GTexUnknown2;              // (dfbhd.exe 0x5b6e10)
GEMPTY g_GTexUnknown3;              // (dfbhd.exe 0x5b6e20)
int g_MaxTexHeight;                 // dfbhd.exe 0xecd81c
int g_MaxTexWidth;                  // dfbhd.exe 0xecd820
GTexture *g_TexList;                // dfbhd.exe 0xecd824
int g_TexNew;                       // dfbhd.exe 0xecd828: the bytes first used in this frame
int g_TexUsed;                      // dfbhd.exe 0xecd82c: the bytes used in this frame
int g_TexMem;                       // dfbhd.exe 0xecd830: the bytes of all the textures
RECT g_ClipRect;                    // dfbhd.exe 0xecd608
GUserTexture *g_UserTexList;        // dfbhd.exe 0xecd618

void BoxFilter(DWORD *dst, DWORD *src, unsigned width, unsigned height); // 0x487790

// (dfbhd.exe 0x5b6e30; not placed in dfbhdmed.exe). The rectangle that the clipped draws keep to.
void Ghw_SetClipRect(const RECT *r)
{
    g_ClipRect = *r;
}

// (dfbhd.exe 0x5b6e60; not placed in dfbhdmed.exe). The parentheses in the rhw line are necessary: without them
// VC6 computes s * a->rhw first, in all orders of the source.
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
    out->rhw = (t * b->rhw) + (s * a->rhw);
    out->u = (t * (b->u * b->rhw) + s * a->u * a->rhw) / out->rhw;
    out->v = (t * (b->v * b->rhw) + s * a->v * a->rhw) / out->rhw;
    out->diffuse = a->diffuse;
    out->specular = a->specular;
    return r;
}

// (dfbhd.exe 0x5b6f40; not placed in dfbhdmed.exe).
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
    out->rhw = (t * b->rhw) + (s * a->rhw);
    out->u = (t * (b->u * b->rhw) + s * a->u * a->rhw) / out->rhw;
    out->v = (t * (b->v * b->rhw) + s * a->v * a->rhw) / out->rhw;
    out->diffuse = a->diffuse;
    out->specular = a->specular;
    return r;
}

// (dfbhd.exe 0x5b7020; not placed in dfbhdmed.exe).
int ClipTop(GCLIPVERTEX *a, GCLIPVERTEX *b, GCLIPVERTEX *out, float e)
{
    float t, s;
    int r;

    if (a->y < e) {
        if (b->y < e)
            return -1;
        t = (a->y - e) / (a->y - b->y);
        r = 1;
    } else {
        if (!(b->y < e))
            return 0;
        t = (e - a->y) / (b->y - a->y);
        r = 2;
    }
    s = 1.0f - t;
    out->x = s * a->x + t * b->x;
    out->y = e;
    out->z = s * a->z + t * b->z;
    out->rhw = (t * b->rhw) + (s * a->rhw);
    out->u = (a->u * a->rhw * s + b->u * b->rhw * t) / out->rhw;
    out->v = (a->v * a->rhw * s + b->v * b->rhw * t) / out->rhw;
    out->diffuse = a->diffuse;
    out->specular = a->specular;
    return r;
}

// (dfbhd.exe 0x5b7100; not placed in dfbhdmed.exe).
int ClipBottom(GCLIPVERTEX *a, GCLIPVERTEX *b, GCLIPVERTEX *out, float e)
{
    float t, s;
    int r;

    if (a->y > e) {
        if (b->y > e)
            return -1;
        t = (a->y - e) / (a->y - b->y);
        r = 1;
    } else {
        if (!(b->y > e))
            return 0;
        t = (e - a->y) / (b->y - a->y);
        r = 2;
    }
    s = 1.0f - t;
    out->x = s * a->x + t * b->x;
    out->y = e;
    out->z = s * a->z + t * b->z;
    out->rhw = (t * b->rhw) + (s * a->rhw);
    out->u = (a->u * a->rhw * s + b->u * b->rhw * t) / out->rhw;
    out->v = (a->v * a->rhw * s + b->v * b->rhw * t) / out->rhw;
    out->diffuse = a->diffuse;
    out->specular = a->specular;
    return r;
}

// (dfbhd.exe 0x5b71e0; not placed in dfbhdmed.exe). The clip of a polygon (the indices idx of n vertices of v) at
// an edge: the new indices go to out, the new vertices are added at
// v[*pCount]. Returns the count of the new indices.
int ClipPolyLeft(GVERTEX *v, int *pCount, int n, WORD *idx, WORD *out, float e)
{
    int count;
    GVERTEX *prev;
    int r;

    count = 0;
    prev = &v[idx[n - 1]];
    while (n--) {
        if (prev->x < e || v[*idx].x < e) {
            r = ClipLeft((GCLIPVERTEX *)prev, (GCLIPVERTEX *)&v[*idx],
                (GCLIPVERTEX *)&v[*pCount], e);
            if (r > 0) {
                *out++ = (WORD)*pCount;
                count++;
                (*pCount)++;
                if (r == 1) {
                    *out++ = *idx;
                    count++;
                }
            }
        } else {
            *out++ = *idx;
            count++;
        }
        prev = &v[*idx++];
    }
    return count;
}

// (dfbhd.exe 0x5b72d0; not placed in dfbhdmed.exe): as ClipPolyLeft.
int ClipPolyRight(GVERTEX *v, int *pCount, int n, WORD *idx, WORD *out, float e)
{
    int count;
    GVERTEX *prev;
    int r;

    count = 0;
    prev = &v[idx[n - 1]];
    while (n--) {
        if (prev->x > e || v[*idx].x > e) {
            r = ClipRight((GCLIPVERTEX *)prev, (GCLIPVERTEX *)&v[*idx],
                (GCLIPVERTEX *)&v[*pCount], e);
            if (r > 0) {
                *out++ = (WORD)*pCount;
                count++;
                (*pCount)++;
                if (r == 1) {
                    *out++ = *idx;
                    count++;
                }
            }
        } else {
            *out++ = *idx;
            count++;
        }
        prev = &v[*idx++];
    }
    return count;
}

// (dfbhd.exe 0x5b73c0; not placed in dfbhdmed.exe): as ClipPolyLeft.
int ClipPolyTop(GVERTEX *v, int *pCount, int n, WORD *idx, WORD *out, float e)
{
    int count;
    GVERTEX *prev;
    int r;

    count = 0;
    prev = &v[idx[n - 1]];
    while (n--) {
        if (prev->y < e || v[*idx].y < e) {
            r = ClipTop((GCLIPVERTEX *)prev, (GCLIPVERTEX *)&v[*idx],
                (GCLIPVERTEX *)&v[*pCount], e);
            if (r > 0) {
                *out++ = (WORD)*pCount;
                count++;
                (*pCount)++;
                if (r == 1) {
                    *out++ = *idx;
                    count++;
                }
            }
        } else {
            *out++ = *idx;
            count++;
        }
        prev = &v[*idx++];
    }
    return count;
}

// (dfbhd.exe 0x5b74b0; not placed in dfbhdmed.exe): as ClipPolyLeft.
int ClipPolyBottom(GVERTEX *v, int *pCount, int n, WORD *idx, WORD *out, float e)
{
    int count;
    GVERTEX *prev;
    int r;

    count = 0;
    prev = &v[idx[n - 1]];
    while (n--) {
        if (prev->y > e || v[*idx].y > e) {
            r = ClipBottom((GCLIPVERTEX *)prev, (GCLIPVERTEX *)&v[*idx],
                (GCLIPVERTEX *)&v[*pCount], e);
            if (r > 0) {
                *out++ = (WORD)*pCount;
                count++;
                (*pCount)++;
                if (r == 1) {
                    *out++ = *idx;
                    count++;
                }
            }
        } else {
            *out++ = *idx;
            count++;
        }
        prev = &v[*idx++];
    }
    return count;
}

// The clip rectangle as floats (Ghw_SetClipRect copies the four values).
struct GCLIPRECT { float left, top, right, bottom; };
#define CLIPRECT (*(GCLIPRECT *)&g_ClipRect)
// The same bits (an exact compare of two floats).
#define SAME(a, b) (*(DWORD *)&(a) == *(DWORD *)&(b))

static GVERTEXDATA s_ClipVerts0[32]; // dfbhd.exe 0xecd0e8: the vertices of the clip
#define s_ClipVerts ((GVERTEX *)s_ClipVerts0)
static WORD s_ClipIdxB[8];          // dfbhd.exe 0xecd5e8
static WORD s_ClipIdxA[8];          // dfbhd.exe 0xecd5f8

// (dfbhd.exe 0x5b75a0; not placed in dfbhdmed.exe). near: registers (retail keeps the count of the clips in eax
// and the loop in its own stack slot; ours copies it into ecx).
// The clip of the triangle idx[0..2] of v at g_ClipRect: the indices of
// the new triangle fan go to out; the new vertices are added at
// v[*pCount], or a vertex from v[first] on with the same x, y, z, u0
// and v0 is used again. Returns the count of the indices (0: all
// outside). The test of the fast path uses v[0..2], not v[idx[0..2]]
// (it is correct only for the indices 0, 1 and 2).
int ClipTriangle(GVERTEX *v, int *pCount, WORD *idx, WORD *out, int first)
{
    int nVerts;
    int n, i;
    WORD k;
    GVERTEX *src, *w;
    unsigned j;

    if (v[0].x >= CLIPRECT.left && v[0].x <= CLIPRECT.right
     && v[0].y >= CLIPRECT.top && v[0].y <= CLIPRECT.bottom
     && v[1].x >= CLIPRECT.left && v[1].x <= CLIPRECT.right
     && v[1].y >= CLIPRECT.top && v[1].y <= CLIPRECT.bottom
     && v[2].x >= CLIPRECT.left && v[2].x <= CLIPRECT.right
     && v[2].y >= CLIPRECT.top && v[2].y <= CLIPRECT.bottom) {
        *out++ = *idx++;
        out[0] = idx[0];
        out[1] = idx[1];
        return 3;
    }
    s_ClipVerts[0] = v[idx[0]];
    s_ClipVerts[1] = v[idx[1]];
    s_ClipVerts[2] = v[idx[2]];
    s_ClipIdxA[0] = 0;
    s_ClipIdxA[1] = 1;
    s_ClipIdxA[2] = 2;
    nVerts = 3;
    n = ClipPolyLeft(s_ClipVerts, &nVerts, 3, s_ClipIdxA, s_ClipIdxB, CLIPRECT.left);
    if (!n)
        return 0;
    n = ClipPolyRight(s_ClipVerts, &nVerts, n, s_ClipIdxB, s_ClipIdxA, CLIPRECT.right);
    if (!n)
        return 0;
    n = ClipPolyTop(s_ClipVerts, &nVerts, n, s_ClipIdxA, s_ClipIdxB, CLIPRECT.top);
    if (!n)
        return 0;
    n = ClipPolyBottom(s_ClipVerts, &nVerts, n, s_ClipIdxB, s_ClipIdxA, CLIPRECT.bottom);
    if (!n)
        return 0;
    for (i = 0; i < n; i++) {
        k = s_ClipIdxA[i];
        if (k < 3) {
            *out++ = idx[k];
            continue;
        }
        src = &s_ClipVerts[k];
        w = &v[first];
        for (j = *pCount - first; j-- > 0; w++) {
            if (SAME(src->x, w->x) && SAME(src->y, w->y) && SAME(src->u0, w->u0)
             && SAME(src->v0, w->v0) && SAME(src->z, w->z)) {
                *out++ = (WORD)(w - v);
                goto next;
            }
        }
        v[*pCount] = *src;
        *out++ = (WORD)*pCount;
        (*pCount)++;
    next:
        ;
    }
    return n;
}

// (dfbhd.exe 0x5b78e0; not placed in dfbhdmed.exe)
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

// 0x487540
void GTexture::ResetStats()
{
    g_TexNew = g_TexUsed = 0;
}

// 0x487550. The texture is used in this frame.
void GTexture::Touch(int frame)
{
    g_TexUsed += m_Size;
    if (frame != m_Frame) {
        m_Frame = frame;
        g_TexNew += m_Size;
    }
}

// 0x487590
void GTexture::DestroyAll()
{
    while (g_TexList)
        delete g_TexList;
    g_TexMem = 0;
}

// 0x4875d0
void GTexture::SetLimits(int width, int height)
{
    g_MaxTexWidth = width;
    g_MaxTexHeight = height;
}

// 0x4875f0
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

// 0x487660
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

// 0x487700. Copies 32-bit pixels (the argument of Ghw_SetTextureLod)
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

// 0x487790. The mean of each 2x2 square of src (2*width by 2*height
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

// 0x487900. Makes the pixels smaller by halves, for the flags (0x10000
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
    for (; n; n--) {
        m_0c >>= 1;
        m_10 >>= 1;
        dst = new DWORD[m_0c * m_10 * 4];
        if (!dst)
            return pix;
        BoxFilter(dst, src, m_0c, m_10);
        if (src != pix)
            delete src;
        src = dst;
    }
    return dst;
}

// 0x487a00. near (422/424 bytes): as InitFromFile (the test of flag
// 0x100000 keeps a "je" to the next instruction; retail keeps the test
// without the je). An inline function with two returns loses the test, and
// so do: c ? A8R8G8B8 : A8R8G8B8, if/else with the same store, an empty
// if body, a dead if (t) in the body, a goto to the end. Wave 3: the form
// of the 16-bit branch (if / else with an inner ?: of equal values), a
// switch on the flag, `+ (c ? 0 : 0)` and an empty if/else lose the test
// too; `if (!(flags & 0x100000))` keeps the test and a jne.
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
    m_0c = width;
    m_10 = height;
    pix = Reduce((DWORD *)data, flags);
    m_Size = m_10 * m_0c * 4;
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
        fmt = D3DFMT_A8R8G8B8;
        if (flags & 0x100000)
            fmt = D3DFMT_A8R8G8B8;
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

// 0x487bb0. Makes the texture (32-bit, with its levels) from 8-bit
// pixels and a palette of 256 RGBQUAD (none: a grey ramp, the index is
// also the alpha). The scopes of surf and of the counters let retail
// put the counter of the palette loop in the stack slot of surf.
void GTexture::CreatePaletted(int width, int height, const BYTE *data,
                              const RGBQUAD *palette, DWORD flags)
{
    int levels, n;
    PALETTEENTRY pal[256];

    if (flags & 0x10000000)
        return;
    m_0c = width;
    m_10 = height;
    m_Size = width * height * 4;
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
    D3DXCreateTexture(g_Ghw.m_pDevice, m_0c, m_10, m_68, 0, D3DFMT_A8R8G8B8,
                      D3DPOOL_MANAGED, &m_pTex);
    if (!m_pTex)
        return;
    Ghw_StatAdd(1, m_Size);
    if (palette) {
        int i;
        for (i = 0; i < 256; i++) {
            pal[i].peRed = palette[i].rgbRed;
            pal[i].peGreen = palette[i].rgbGreen;
            pal[i].peBlue = palette[i].rgbBlue;
            pal[i].peFlags = palette[i].rgbReserved;
        }
    } else {
        int i;
        for (i = 0; i < 256; i++)
            pal[i].peRed = pal[i].peGreen = pal[i].peBlue = pal[i].peFlags = (BYTE)i;
    }
    {
        IDirect3DSurface8 *surf;
        RECT r;

        if (m_pTex->GetSurfaceLevel(0, &surf) >= 0) {
            r.left = 0;
            r.top = 0;
            r.right = width;
            r.bottom = height;
            D3DXLoadSurfaceFromMemory(surf, 0, 0, data, D3DFMT_P8, width, pal, &r,
                                      D3DX_FILTER_NONE, 0);
            surf->Release();
        }
    }
    if (m_68 > 1)
        D3DXFilterTexture(m_pTex, 0, 0, D3DX_FILTER_BOX);
}

// 0x487d80. near (199/201 bytes): retail keeps a test of flag 0x100000
// whose two formats are the same, without a jump. "fmt = A8R8G8B8; if
// (flags & 0x100000) fmt = A8R8G8B8;" keeps the test but also a "je" to
// the next instruction (2 bytes); if/else, a switch, a goto pair, an empty
// if, the inverted test and a dead local in the two branches lose the
// test (6 bytes short). The rest is identical.
// Tried in wave 5: a constant local in a ternary, an enum or a static
// const for the second format, nested ternaries, an inline function that
// picks the format, `fmt + 0`, a dead `if (k)` in the body, the test
// before the assignment (all lose the test: 193 bytes); two assignments
// in the body and `fmt | A8R8G8B8` (keep the `je`: 201 bytes); the call
// of D3DX written in each branch (VC6 does not merge the calls: 224 and
// 284 bytes). GTexture::Create (0x487a00) has the same difference.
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
        fmt = D3DFMT_A8R8G8B8;
        if (flags & 0x100000)
            fmt = D3DFMT_A8R8G8B8;
    }
    D3DXCreateTextureFromFileExA(g_Ghw.m_pDevice, name, D3DX_DEFAULT, D3DX_DEFAULT, m_68, 0,
                                 fmt, D3DPOOL_MANAGED, D3DX_FILTER_NONE, D3DX_FILTER_LINEAR,
                                 0, &info, 0, &m_pTex);
    m_0c = info.Width;
    m_10 = info.Height;
    m_Size = info.Height * info.Width * 4;
    g_TexMem += m_Size;
    Ghw_StatAdd(1, m_Size);
}

// The format of the textures that are made smaller: 32 bits, or 16 bits
// when the device asks for them (flag 0x100000: A4R4G4B4; 0x200000:
// A1R5G5B5; else R5G6B5).
inline D3DFORMAT SmallFormat(DWORD flags)
{
    if (!g_Ghw.m_b16Bit)
        return D3DFMT_A8R8G8B8;
    if (flags & 0x100000)
        return D3DFMT_A4R4G4B4;
    return (D3DFORMAT)((~flags & 0x200000 | 0x1500000) >> 20);
}

// 0x487e50. Loads the texture from a file in memory with D3DX (the flags
// of InitFromFile; 0x10000, 0x20000: half and quarter size; 0x1000,
// 0x2000, 0x4000: at most 512, 256, 128 pixels). With the flag
// 0x80000000 the levels of the file are kept: they are copied from a
// texture in the system memory, without its first levels.
// near (1251/1257 bytes): the structure is retail's. Two differences:
// retail keeps `this` in esi and shift in edi (ours: edi and esi; the
// order and the types of the declarations do not change it), and the
// 32-bit format of SmallFormat is "test 0x100000; mov 0x15" without a
// jump (the open problem of InitFromFile).
void GTexture::InitFromMemory(void *data, int size, DWORD flags)
{
    D3DXIMAGE_INFO info;
    IDirect3DTexture8 *tmp;
    IDirect3DSurface8 *src;
    IDirect3DSurface8 *dst;
    int shift, levels, max, w, h, i, hr, n;

    if (flags & 0x10000000)
        return;
    m_68 = 4;
    if (flags & 0x40000)
        m_68 = 1;
    if (flags & 0x80000)
        m_68 = m_68 > 3 ? 3 : m_68;
    if (flags & 0x20000)
        shift = 2;
    else
        shift = flags >> 16 & 1;
    if (flags & 0x80000000) {
        m_68 = 0;
        if (flags & 0x40000000) {
            D3DXCreateTextureFromFileInMemoryEx(g_Ghw.m_pDevice, data, size,
                    D3DX_DEFAULT, D3DX_DEFAULT, m_68, 0, D3DFMT_UNKNOWN,
                    D3DPOOL_SYSTEMMEM, D3DX_FILTER_NONE, D3DX_FILTER_LINEAR, 0,
                    &info, 0, &m_pTex);
            m_10 = info.Height;
            m_0c = info.Width;
            n = m_10 * m_0c;
        } else {
            if (!g_Ghw.GetTexOption()) {
                tmp = 0;
                src = 0;
                dst = 0;
                hr = D3DXCreateTextureFromFileInMemoryEx(g_Ghw.m_pDevice, data, size,
                        D3DX_DEFAULT, D3DX_DEFAULT, m_68, 0, D3DFMT_UNKNOWN,
                        D3DPOOL_SYSTEMMEM, D3DX_FILTER_NONE, D3DX_FILTER_LINEAR, 0,
                        &info, 0, &tmp);
                if (hr) {
                    static char s_Msg1[256];    // dfbhd.exe 0xecd71c
                    sprintf(s_Msg1, "GTexture::InitFromMemory failed during D3DX call (%08x) line %ld", hr, 641);
                    g_Ghw.Log(s_Msg1);
                    m_pTex = 0;
                    return;
                }
                h = info.Height >> shift;
                w = info.Width >> shift;
                levels = tmp->GetLevelCount();
                max = g_MaxTexWidth;
                if (flags & 0x1000 && max > 0x200)
                    max = 0x200;
                if (flags & 0x2000 && max > 0x100)
                    max = 0x100;
                if (flags & 0x4000 && max > 0x80)
                    max = 0x80;
                while (w > max || h > max) {
                    w >>= 1;
                    h >>= 1;
                    shift++;
                }
                D3DXCreateTexture(g_Ghw.m_pDevice, w, h, levels - shift, 0,
                                  SmallFormat(flags), D3DPOOL_MANAGED, &m_pTex);
                for (i = shift; i < levels; i++) {
                    tmp->GetSurfaceLevel(i, &src);
                    m_pTex->GetSurfaceLevel(i - shift, &dst);
                    D3DXLoadSurfaceFromSurface(dst, 0, 0, src, 0, 0, D3DX_FILTER_NONE, 0);
                    dst->Release();
                    src->Release();
                }
                tmp->Release();
            } else if (shift) {
                tmp = 0;
                dst = 0;
                src = 0;
                hr = D3DXCreateTextureFromFileInMemoryEx(g_Ghw.m_pDevice, data, size,
                        D3DX_DEFAULT, D3DX_DEFAULT, m_68, 0, D3DFMT_UNKNOWN,
                        D3DPOOL_SYSTEMMEM, D3DX_FILTER_NONE, D3DX_FILTER_LINEAR, 0,
                        &info, 0, &tmp);
                if (hr) {
                    static char s_Msg2[256];    // dfbhd.exe 0xecd61c
                    sprintf(s_Msg2, "GTexture::InitFromMemory failed during D3DX call (%08x) line %ld", hr, 711);
                    g_Ghw.Log(s_Msg2);
                    m_pTex = 0;
                    return;
                }
                h = info.Height >> shift;
                w = info.Width >> shift;
                levels = tmp->GetLevelCount();
                max = g_MaxTexWidth;
                if (flags & 0x1000 && max > 0x200)
                    max = 0x200;
                if (flags & 0x2000 && max > 0x100)
                    max = 0x100;
                if (flags & 0x4000 && max > 0x80)
                    max = 0x80;
                while (w > max || h > max) {
                    w >>= 1;
                    h >>= 1;
                    shift++;
                }
                if (levels > shift + 1) {
                    D3DXCreateTexture(g_Ghw.m_pDevice, w, h, levels - shift, 0,
                                      info.Format, D3DPOOL_MANAGED, &m_pTex);
                    for (i = shift; i < levels; i++) {
                        tmp->GetSurfaceLevel(i, &src);
                        m_pTex->GetSurfaceLevel(i - shift, &dst);
                        g_Ghw.m_pDevice->CopyRects(src, 0, 0, dst, 0);
                        dst->Release();
                        src->Release();
                    }
                } else {
                    D3DXCreateTextureFromFileInMemoryEx(g_Ghw.m_pDevice, data, size,
                            D3DX_DEFAULT, D3DX_DEFAULT, m_68, 0, info.Format,
                            D3DPOOL_MANAGED, D3DX_FILTER_NONE, D3DX_FILTER_LINEAR, 0,
                            &info, 0, &m_pTex);
                }
                tmp->Release();
            } else {
                D3DXCreateTextureFromFileInMemoryEx(g_Ghw.m_pDevice, data, size,
                        D3DX_DEFAULT, D3DX_DEFAULT, m_68, 0, D3DFMT_UNKNOWN,
                        D3DPOOL_MANAGED, D3DX_FILTER_NONE, D3DX_FILTER_LINEAR, 0,
                        &info, 0, &m_pTex);
            }
            m_10 = info.Height >> shift;
            m_0c = info.Width >> shift;
            n = m_10 * m_0c;
        }
    } else {
        D3DXCreateTextureFromFileInMemoryEx(g_Ghw.m_pDevice, data, size, D3DX_DEFAULT,
                D3DX_DEFAULT, m_68, 0, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, D3DX_FILTER_NONE,
                D3DX_FILTER_LINEAR, 0, &info, 0, &m_pTex);
        m_10 = info.Height;
        m_0c = info.Width;
        n = m_10 * m_0c;
    }
    m_Size = n * 4;
    g_TexMem += m_Size;
    Ghw_StatAdd(1, m_Size);
}

// (dfbhd.exe 0x5b8770; not placed in dfbhdmed.exe). Copies the pixels of a level (32 bits) to dst.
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

// (dfbhd.exe 0x5b8850; not placed in dfbhdmed.exe)
void GTexture::GetSize(int *width, int *height)
{
    *width = m_0c;
    *height = m_10;
}

// 0x488340
int GTexture::IsValid(GTexture *t)
{
    GTexture *p;

    for (p = g_TexList; p; p = p->m_pNext)
        if (p == t)
            return 1;
    return 0;
}

// 0x488370
GTexture *GTexture::Find(const char *name)
{
    GTexture *t;

    for (t = g_TexList; t; t = t->m_pNext)
        if (!strcmp(t->m_Name, name))
            return t;
    return 0;
}
