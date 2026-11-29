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

// 0x5b8770. near: registers (retail keeps dst in edi from before the
// lock).
// Copies the pixels of a level (32 bits) to dst.
void GTexture::GetPixels(DWORD *dst, int level)
{
    int w, h, x, y;
    IDirect3DTexture8 *tmp;
    IDirect3DSurface8 *src, *surf;
    D3DLOCKED_RECT lr;
    BYTE *row;
    DWORD *s;

    w = m_0c >> level;
    h = m_10 >> level;
    if (!m_pTex)
        return;
    D3DXCreateTexture(g_Ghw.m_pDevice, w, h, 1, 0, D3DFMT_A8R8G8B8,
                      D3DPOOL_SYSTEMMEM, &tmp);
    m_pTex->GetSurfaceLevel(level, &src);
    tmp->GetSurfaceLevel(0, &surf);
    D3DXLoadSurfaceFromSurface(surf, 0, 0, src, 0, 0, D3DX_FILTER_NONE, 0);
    surf->LockRect(&lr, 0, D3DLOCK_READONLY);
    row = (BYTE *)lr.pBits;
    for (y = h; y > 0; y--) {
        s = (DWORD *)row;
        for (x = w; x > 0; x--)
            *dst++ = *s++;
        row += lr.Pitch;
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
