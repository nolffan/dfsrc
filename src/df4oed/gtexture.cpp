// gtexture.cpp -- GLib2's textures: their creation from memory, from
// files and as render targets, their memory counts, their list and its
// search by name, and the copy of their pixels.
// The game's file (src/dfbhd/gtexture.cpp) in an older version.
// Reconstructed for dfsrc from df4oed.exe (0x485bb0..0x4867f0).

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <d3d8.h>
#include <d3dx8.h>
#include "glib.h"

GEMPTY g_GTexUnknown1;              // (0x5b6e00): the initialisers are only `ret`
GEMPTY g_GTexUnknown2;              // (0x5b6e10)
GEMPTY g_GTexUnknown3;              // (0x5b6e20)
int g_MaxTexHeight;                 // 0xecd81c
int g_MaxTexWidth;                  // 0xecd820
GTexture *g_TexList;                // 0xecd824
int g_TexNew;                       // 0xecd828: the bytes first used in this frame
int g_TexUsed;                      // 0xecd82c: the bytes used in this frame
int g_TexMem;                       // 0xecd830: the bytes of all the textures
RECT g_ClipRect;                    // 0xecd608
GUserTexture *g_UserTexList;        // 0xecd618

void BoxFilter(DWORD *dst, DWORD *src, unsigned width, unsigned height); // 0x5b7bc0

// The clip rectangle as floats (Ghw_SetClipRect copies the four values).
struct GCLIPRECT { float left, top, right, bottom; };
#define CLIPRECT (*(GCLIPRECT *)&g_ClipRect)
// The same bits (an exact compare of two floats).
#define SAME(a, b) (*(DWORD *)&(a) == *(DWORD *)&(b))

static GVERTEXDATA s_ClipVerts0[32]; // 0xecd0e8: the vertices of the clip
#define s_ClipVerts ((GVERTEX *)s_ClipVerts0)
static WORD s_ClipIdxB[8];          // 0xecd5e8
static WORD s_ClipIdxA[8];          // 0xecd5f8

// 0x485bb0
// dfbhd.exe 0x5b7980
void GTexture::ResetStats()
{
    g_TexNew = g_TexUsed = 0;
}

// 0x485bc0
// dfbhd.exe 0x5b7990. The texture is used in this frame.
void GTexture::Touch(int frame)
{
    g_TexUsed += m_Size;
    if (frame != m_Frame) {
        m_Frame = frame;
        g_TexNew += m_Size;
    }
}

// 0x4867b0
// dfbhd.exe 0x5b79c0
void GTexture::DestroyAll()
{
    while (g_TexList)
        delete g_TexList;
    g_TexMem = 0;
}

char g_ImageLine[512];              // 0x2554858: the report (dfbhd.exe 0xe96854)
GImage *g_ImageList;                // 0x2554c60 (dfbhd.exe 0xe96c5c)

// 0x4867f0
// dfbhd.exe 0x5abd10 (gimage.cpp): writes the images that are left to the
// log. The editor makes no GImage, thus the list is empty.
void GImage_Report()
{
    GImage *img;

    for (img = g_ImageList; img; img = img->m_pNext) {
        sprintf(g_ImageLine, "GImage:  %08x   %ldx%ld  %ld  %s\n", img,
                img->m_Width, img->m_Height, img->m_FrameHeight, img->m_Name);
        Ghw_Log(g_ImageLine);
    }
}

// The setter of the flags. Its code is that of GMaterial::SetMode
// (0x485bf0, gpermute.cpp); the retail link keeps one copy (/OPT:ICF).
// No address comment: the address is that of SetMode.
void GTexture::SetFlags(DWORD flags)
{
    m_Flags = flags;
}

// Empty functions of GLib2. The retail link folds them into the empty
// function at 0x411c20 (oeddlg.cpp). They are not in glib.cpp, gpm.cpp or
// oedgame.cpp, because cl removes a call to an empty function of the
// same file (the destructors of the globals of these files call them).
GVertexBuffer::~GVertexBuffer()
{
}

GIndexBuffer::~GIndexBuffer()
{
}

// Ghw_Startup (0x47c410) calls it.
void Ghw_Idle()
{
}

// 0x485c00
// dfbhd.exe 0x5b7a00
void GTexture::SetLimits(int width, int height)
{
    g_MaxTexWidth = width;
    g_MaxTexHeight = height;
}

// 0x4866b0
// dfbhd.exe 0x5b7a20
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

// 0x486710
// dfbhd.exe 0x5b7a90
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

// 0x485c20
// dfbhd.exe 0x5b7bc0. The mean of each 2x2 square of src (2*width by 2*height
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

// 0x485da0
// dfbhd.exe 0x5b7d30. Makes the pixels smaller by halves, for the flags (0x10000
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

// 0x485eb0
// dfbhd.exe 0x5b7e30. near (422/424 bytes): as InitFromFile (the test of flag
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

// The format of the textures that are made smaller: 32 bits, or 16 bits
// when the device asks for them (flag 0x100000: A4R4G4B4; 0x200000:
// A1R5G5B5; else R5G6B5). Retail has it inline in InitFromMemory; cl 13
// puts it inline only with __forceinline.
__forceinline D3DFORMAT SmallFormat(DWORD flags)
{
    if (!g_Ghw.m_b16Bit)
        return D3DFMT_A8R8G8B8;
    if (flags & 0x100000)
        return D3DFMT_A4R4G4B4;
    return (D3DFORMAT)((~flags & 0x200000 | 0x1500000) >> 20);
}

// 0x486050
// dfbhd.exe 0x5b8280. Loads the texture from a file in memory with D3DX (the flags
// of InitFromFile; 0x10000, 0x20000: half and quarter size; 0x1000,
// 0x2000, 0x4000: at most 512, 256, 128 pixels). With the flag
// 0x80000000 the levels of the file are kept: they are copied from a
// texture in the system memory, without its first levels.
// near: the code of the two copies is written from the draft only.
void GTexture::InitFromMemory(void *data, int size, DWORD flags)
{
    D3DXIMAGE_INFO info;
    IDirect3DTexture8 *tmp;
    IDirect3DSurface8 *src;
    IDirect3DSurface8 *dst;
    int shift, levels, max, w, h, i, hr, n;
    int mips;
    D3DFORMAT fmt;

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
        if (!(flags & 0x40000000)) {
            if (!g_Ghw.GetTexOption()) {
                tmp = 0;
                src = 0;
                dst = 0;
                hr = D3DXCreateTextureFromFileInMemoryEx(g_Ghw.m_pDevice, data, size,
                        D3DX_DEFAULT, D3DX_DEFAULT, m_68, 0, D3DFMT_UNKNOWN,
                        D3DPOOL_SYSTEMMEM, D3DX_FILTER_NONE, D3DX_FILTER_LINEAR, 0,
                        &info, 0, &tmp);
                if (hr) {
                    static char s_Msg1[256];    // 0xecd71c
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
                for (; max < w || max < h; h >>= 1) {
                    w >>= 1;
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
            } else if (!shift) {
                D3DXCreateTextureFromFileInMemoryEx(g_Ghw.m_pDevice, data, size,
                        D3DX_DEFAULT, D3DX_DEFAULT, m_68, 0, D3DFMT_UNKNOWN,
                        D3DPOOL_MANAGED, D3DX_FILTER_NONE, D3DX_FILTER_LINEAR, 0,
                        &info, 0, &m_pTex);
            } else {
                tmp = 0;
                dst = 0;
                src = 0;
                hr = D3DXCreateTextureFromFileInMemoryEx(g_Ghw.m_pDevice, data, size,
                        D3DX_DEFAULT, D3DX_DEFAULT, m_68, 0, D3DFMT_UNKNOWN,
                        D3DPOOL_SYSTEMMEM, D3DX_FILTER_NONE, D3DX_FILTER_LINEAR, 0,
                        &info, 0, &tmp);
                if (hr) {
                    static char s_Msg2[256];    // 0xecd61c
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
                for (; max < w || max < h; h >>= 1) {
                    w >>= 1;
                    shift++;
                }
                if (shift + 1 < levels) {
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
            }
            info.Height >>= shift;
            info.Width >>= shift;
            m_10 = info.Height;
            m_0c = info.Width;
            n = info.Height * info.Width;
            goto done;
        }
        mips = 0;
        fmt = D3DFMT_UNKNOWN;
    } else {
        mips = m_68;
        fmt = D3DFMT_A8R8G8B8;
    }
    D3DXCreateTextureFromFileInMemoryEx(g_Ghw.m_pDevice, data, size, D3DX_DEFAULT,
            D3DX_DEFAULT, mips, 0, fmt, D3DPOOL_SYSTEMMEM, D3DX_FILTER_NONE,
            D3DX_FILTER_LINEAR, 0, &info, 0, &m_pTex);
    m_10 = info.Height;
    m_0c = info.Width;
    n = info.Height * info.Width;
done:
    m_Size = n * 4;
    g_TexMem += m_Size;
    Ghw_StatAdd(1, m_Size);
}

// 0x486510
// dfbhd.exe 0x5b8770. Copies the pixels of a level (32 bits) to dst.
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

// 0x486600
// dfbhd.exe 0x5b8850
void GTexture::GetSize(int *width, int *height)
{
    *width = m_0c;
    *height = m_10;
}

// 0x486620
// dfbhd.exe 0x5b8870
int GTexture::IsValid(GTexture *t)
{
    GTexture *p;

    for (p = g_TexList; p; p = p->m_pNext)
        if (p == t)
            return 1;
    return 0;
}

// 0x486650
// dfbhd.exe 0x5b88a0
GTexture *GTexture::Find(const char *name)
{
    GTexture *t;

    for (t = g_TexList; t; t = t->m_pNext)
        if (!strcmp(t->m_Name, name))
            return t;
    return 0;
}
