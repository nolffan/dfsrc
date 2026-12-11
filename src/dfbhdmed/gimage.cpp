// gimage.cpp -- GLib2's 2D images: the image objects, their tiles of
// textures and their frames, the checks of the handles that the game
// gives, and the functions of the game's C files.
// The copy of the mission editor (dfbhdmed.exe), from the game's file:
// the editor links an earlier version of GLib2. A function without an
// address in the editor is not in its image (the link of the editor does
// not keep it).
// Reconstructed for dfsrc from dfbhd.exe (0x5abd10..0x5acf70; 0x5acf70
// is the constructor of GFont, gfont.cpp's).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <d3d8.h>
#include "../dfbhd/glib.h"

int g_ImageBusy;                    // dfbhd.exe 0xe96850: Create is running
char g_ImageLine[512];              // dfbhd.exe 0xe96854: the report
char g_ImageMsg[512];               // dfbhd.exe 0xe96a54: the message box
GImage *g_CurImage;                 // dfbhd.exe 0xe96c54: the image of the last call
void *g_ImageCaller;                // dfbhd.exe 0xe96c58: the return address of that call
GImage *g_ImageList;                // dfbhd.exe 0xe96c5c
unsigned g_ImageErrors;             // dfbhd.exe 0xe96c60: the invalid handles shown

extern int g_CheckImages;           // 0x65bc44 (1)
extern float g_Z;                   // dfbhd.exe 0xe96834 (glib.cpp)
int ClipTriangle(GVERTEX *v, int *pCount, WORD *idx, WORD *out, int first); // dfbhd.exe 0x5b75a0 (gtexture.cpp)

// 0x48ade0. Writes the images that are left to the log.
void GImage_Report()
{
    GImage *img;

    for (img = g_ImageList; img; img = img->m_pNext) {
        sprintf(g_ImageLine, "GImage:  %08x   %ldx%ld  %ld  %s\n", img,
                img->m_Width, img->m_Height, img->m_FrameHeight, img->m_Name);
        Ghw_Log(g_ImageLine);
    }
}

// 0x48ae30. A NULL image is an error; an image that is not in the list
// is an error the first two times only.
bool GImage::IsValid(GImage *img)
{
    GImage *p;

    if (!img) {
        if (g_CheckImages) {
            if (!g_Ghw.m_pp.Windowed) {
                g_Ghw.Restore();
                g_Ghw.m_pDevice->Reset(&g_Ghw.m_pp);
            }
            sprintf(g_ImageMsg, "%s\r\n%s\r\n\r\n%s%08X %08X",
                    "Application is trying to use a NULL GImage handle",
                    "QA - Please include the following data when reporting the problem",
                    "Call stack: ", g_ImageCaller, g_CurImage);
            MessageBox(g_Ghw.m_pp.hDeviceWindow, g_ImageMsg, "GLib", MB_OK);
        }
        return false;
    }
    if (g_CheckImages) {
        for (p = g_ImageList; p; p = p->m_pNext)
            if (p == img)
                break;
        if (p != img && g_ImageErrors++ < 2) {
            if (!g_Ghw.m_pp.Windowed) {
                g_Ghw.Restore();
                g_Ghw.m_pDevice->Reset(&g_Ghw.m_pp);
            }
            sprintf(g_ImageMsg, "%s\r\n%s\r\n\r\n%s%08X %08X",
                    "Application is trying to use an invalid GImage handle",
                    "QA - Please include the following data when reporting the problem",
                    "Call stack: ", g_ImageCaller, g_CurImage);
            MessageBox(g_Ghw.m_pp.hDeviceWindow, g_ImageMsg, "GLib", MB_OK);
            return false;
        }
    }
    return true;
}

// (dfbhd.exe 0x5abe90; not placed in dfbhdmed.exe)
GImage::GImage() : GObject(3)
{
    m_Created = 0;
    m_Creator = g_ImageCaller;
    m_Name[0] = 0;
    m_pNext = g_ImageList;
    g_ImageList = this;
}

inline void GImage::Free()
{
    unsigned x, y;
    int n;

    if (!IsValid(this) || !m_Created)
        return;
    n = 0;
    for (y = 0; y < m_TilesY; y++) {
        for (x = 0; x < m_TilesX; x++) {
            Ghw_DestroyTexture(m_Tiles[n].tex);
            Ghw_DestroyMaterial(m_Tiles[n].mat);
            n++;
        }
    }
    m_TilesY = 0;
    m_TilesX = 0;
    m_Created = 0;
}

// 0x48af60
GImage::~GImage()
{
    GImage *p;

    if (IsValid(this)) {
        Free();
        if (g_ImageList == this) {
            g_ImageList = m_pNext;
        } else {
            for (p = g_ImageList; p; p = p->m_pNext)
                if (p->m_pNext == this)
                    p->m_pNext = m_pNext;
        }
    }
}

int GetTileSize(unsigned *width, unsigned *height);

// (dfbhd.exe 0x5abfe0; not placed in dfbhdmed.exe). Cuts the pixels (32 bits) into tiles of textures.
int GImage::Create(void *data, int width, int height, DWORD blend, DWORD flags)
{
    unsigned tw, th, h, x;
    int n;
    unsigned y;
    unsigned w, row, col;
    DWORD *buf, *s, *d;
    char name[32];

    if (++g_ImageBusy > 1)
        Ghw_Log("GImage semaphore error!!\n");
    tw = width;
    th = height;
    if (!IsValid(this)) {
        g_ImageBusy--;
        return -1;
    }
    m_Caller = g_ImageCaller;
    if (m_Created)
        Free();
    GetTileSize(&tw, &th);
    m_Created = 1;
    m_Width = width;
    m_Height = height;
    m_TilesX = (width + tw - 1) / tw;
    m_TilesY = (height + th - 1) / th;
    n = 0;
    for (y = 0; y < m_TilesY; y++) {
        for (x = 0; x < m_TilesX; x++) {
            buf = (DWORD *)malloc(tw * th * 4);
            if (!buf) {
                g_ImageBusy--;
                return -1;
            }
            memset(buf, 0, tw * th * 4);
            w = width - x * tw;
            h = height - y * th;
            if (w > tw)
                w = tw;
            if (h > th)
                h = th;
            for (row = 0; row < h; row++) {
                d = buf + row * tw;
                s = (DWORD *)data + (y * th + row) * width + x * tw;
                for (col = 0; col < w; col++)
                    *d++ = *s++;
            }
            sprintf(name, "GIMG:%p:%ld", this, n);
            m_Tiles[n].tex = Ghw_CreateTexture(name, buf, tw, th, 0, flags | 1);
            if (m_Tiles[n].tex)
                m_Tiles[n].mat = Ghw_CreateMaterial(m_Tiles[n].tex, blend);
            free(buf);
            m_Tiles[n].texWidth = tw;
            m_Tiles[n].texHeight = th;
            m_Tiles[n].width = w;
            m_Tiles[n].height = h;
            n++;
        }
    }
    m_FrameHeight = 0;
    g_ImageBusy--;
    return 0;
}

// (dfbhd.exe 0x5ac2f0; not placed in dfbhdmed.exe). The size of the tiles: the powers of two that hold the
// image, but not more than the device allows. It returns 1 if one tile
// holds the whole image. It is not static: a static one is inlined.
int GetTileSize(unsigned *width, unsigned *height)
{
    GHWCAPS caps;
    unsigned w, h, i;

    Ghw_GetDeviceCaps(&caps);
    for (i = 1; i < *width; i <<= 1)
        ;
    w = min(i, caps.maxTexWidth);
    for (h = 1; h < *height && h < caps.maxTexHeight; h <<= 1)
        ;
    if (h >= caps.maxTexHeight)
        h = caps.maxTexHeight;
    if (!w)
        w = 1;
    if (!h)
        h = 1;
    if (w >= *width && h >= *height) {
        *width = w;
        *height = h;
        return 1;
    }
    *width = w;
    *height = h;
    return 0;
}

// (dfbhd.exe 0x5ac390; not placed in dfbhdmed.exe)
int GImage::CreateFrames(void *data, int width, int height, int frameHeight,
                         DWORD blend, DWORD flags)
{
    int r;

    r = Create(data, width, height, blend, flags);
    m_FrameHeight = frameHeight;
    return r;
}

// (dfbhd.exe 0x5ac3c0; not placed in dfbhdmed.exe). Draws the image stretched to rect (left, top, right,
// bottom), one tile after the other.
int GImage::Draw(int *rect, GColor color)
{
    float sx, sy, du, dv;
    unsigned x, y;
    GIMAGETILE *tile;
    float pos[4];
    float uv[4];

    if (!IsValid(this))
        return -1;
    if (!m_Created)
        return -1;
    if (!m_TilesX)
        return -1;
    if (!m_TilesY)
        return -1;
    sx = (float)(rect[2] - rect[0]) / m_Width;
    sy = (float)(rect[3] - rect[1]) / m_Height;
    tile = m_Tiles;
    Ghw_SetColor(color);
    pos[1] = (float)rect[1];
    for (y = 0; y < m_TilesY; y++) {
        pos[3] = pos[1] + tile->height * sy;
        pos[0] = (float)rect[0];
        for (x = 0; x < m_TilesX; x++) {
            pos[2] = pos[0] + tile->width * sx;
            du = 0.5f / tile->texWidth;
            dv = 0.5f / tile->texHeight;
            uv[0] = du;
            uv[1] = dv;
            uv[2] = tile->width / (float)tile->texWidth + du;
            uv[3] = tile->height / (float)tile->texHeight + dv;
            Ghw_SelectMaterial(tile->mat, 0);
            Ghw_DrawRect(uv, pos);
            pos[0] = pos[2];
            tile++;
        }
        pos[1] = pos[3];
    }
    return 0;
}

// (dfbhd.exe 0x5ac5b0; not placed in dfbhdmed.exe). Draws frame `frame' (rows of m_FrameHeight pixels) stretched
// to rect. The frame must be inside one row of tiles.
int GImage::DrawFrame(int *rect, GColor color, int frame)
{
    float sx, du, dv;
    int top, bottom, y;
    unsigned x, row;
    GIMAGETILE *tile;
    float pos[4];
    float uv[4];

    if (!IsValid(this))
        return -1;
    if (!m_Created)
        return -1;
    if (!m_TilesX)
        return -1;
    if (!m_TilesY)
        return -1;
    sx = (float)(rect[2] - rect[0]) / m_Width;
    tile = m_Tiles;
    Ghw_SetColor(color);
    top = m_FrameHeight * frame;
    bottom = (frame + 1) * m_FrameHeight;
    y = 0;
    if (top < 0)
        return 0xffff0100;
    if (bottom > (int)m_Height)
        return 0xffff0100;
    row = 0;
    // Retail bug: y gets the height of the next row, not of the row that
    // it steps over (see docs/RETAIL_BUGS.md).
    while ((int)tile->height + y < top) {
        tile += m_TilesX;
        y += tile->height;
        row++;
        if (row >= m_TilesY)
            break;
    }
    if (row >= m_TilesY)
        return -1;
    top -= y;
    bottom -= y;
    pos[1] = (float)rect[1];
    pos[3] = (float)rect[3];
    pos[0] = (float)rect[0];
    for (x = 0; x < m_TilesX; x++) {
        pos[2] = pos[0] + tile->width * sx;
        du = 0.5f / tile->texWidth;
        dv = 0.5f / tile->texHeight;
        uv[0] = du;
        uv[1] = (float)top / tile->texHeight + dv;
        uv[2] = tile->width / (float)tile->texWidth + du;
        uv[3] = (float)bottom / tile->texHeight + dv;
        Ghw_SelectMaterial(tile->mat, 0);
        Ghw_DrawRect(uv, pos);
        pos[0] = pos[2];
        tile++;
    }
    return 0;
}

// (dfbhd.exe 0x5ac820; not placed in dfbhdmed.exe). Draws frame `frame' (rows of m_FrameHeight pixels) on the
// quad of four points (x, y as floats in rect[0..7]): two triangles for
// each tile of the row of tiles, clipped by ClipTriangle. The search of
// the row has the retail bug of DrawFrame.
// near: the order of the stores of the vertices.
int GImage::DrawScaled(int *rect, GColor color, int frame)
{
    float *q;
    float inv, fx, nfx, w, du, dv, th, v0, u1, v1;
    int top, bottom, y;
    unsigned x, row;
    int count;
    GIMAGETILE *tile;
    WORD idx[3];
    GVERTEXDATA v[4];
    WORD out[32];
    GVERTEXDATA tri[11];
    int n;

    if (!IsValid(this))
        return -1;
    if (!m_Created)
        return -1;
    if (!m_TilesX)
        return -1;
    if (!m_TilesY)
        return -1;
    q = (float *)rect;
    inv = 1.0f / m_Width;
    tile = m_Tiles;
    Ghw_SetColor(color);
    top = m_FrameHeight * frame;
    bottom = (frame + 1) * m_FrameHeight;
    y = 0;
    if (top < 0)
        return 0xffff0100;
    if (bottom > (int)m_Height)
        return 0xffff0100;
    row = 0;
    while ((int)tile->height + y < top) {
        tile += m_TilesX;
        y += tile->height;
        row++;
        if (row >= m_TilesY)
            break;
    }
    if (row >= m_TilesY)
        return -1;
    fx = 0.0f;
    top -= y;
    bottom -= y;
    for (x = 0; x < m_TilesX; x++) {
        w = (float)tile->width;
        nfx = fx + w * inv;
        Ghw_SelectMaterial(tile->mat, 0);
        du = 0.5f / tile->texWidth;
        th = (float)tile->texHeight;
        dv = 0.5f / th;
        v0 = (float)top / th + dv;
        u1 = w / tile->texWidth + du;
        v1 = (float)bottom / th + dv;
        v[0].x = q[0];
        v[0].y = q[1];
        v[0].u0 = du;
        v[0].v0 = v0;
        v[1].x = q[2];
        v[1].y = q[3];
        v[1].u0 = u1;
        v[1].v0 = v0;
        v[2].x = q[4];
        v[2].y = q[5];
        v[2].u0 = u1;
        v[2].v0 = v1;
        v[3].x = q[6];
        v[3].y = q[7];
        v[0].z = v[1].z = v[2].z = v[3].z = g_Z;
        v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1.0f;
        v[0].diffuse = v[1].diffuse = v[2].diffuse = v[3].diffuse = color.color;
        v[0].specular = v[1].specular = v[2].specular = v[3].specular = 0xff000000;
        v[3].u0 = du;
        v[3].v0 = v1;
        v[0].u1 = v[0].u0;
        v[0].v1 = v[0].v0;
        v[1].u1 = v[1].u0;
        v[1].v1 = v[1].v0;
        v[2].u1 = v[2].u0;
        v[2].v1 = v[2].v0;
        v[3].u1 = v[3].u0;
        v[3].v1 = v[3].v0;
        tri[0] = v[0];
        tri[1] = v[1];
        tri[2] = v[2];
        idx[0] = 0;
        idx[1] = 1;
        idx[2] = 2;
        count = 3;
        n = ClipTriangle((GVERTEX *)tri, &count, idx, out, 0);
        if (n)
            Ghw_DrawIndexed(D3DPT_TRIANGLEFAN, (GVERTEX *)tri, count, out, n);
        tri[0] = v[0];
        tri[1] = v[2];
        tri[2] = v[3];
        idx[0] = 0;
        idx[1] = 1;
        idx[2] = 2;
        count = 3;
        n = ClipTriangle((GVERTEX *)tri, &count, idx, out, 0);
        if (n)
            Ghw_DrawIndexed(D3DPT_TRIANGLEFAN, (GVERTEX *)tri, count, out, n);
        fx = nfx;
        tile++;
    }
    return 0;
}

// Keep the caller's return address and the image (the first argument)
// for the error report ("Call stack:"); the __asm gives these functions a
// frame pointer.
#define GIMAGE_ENTER() \
    __asm { mov eax, [ebp + 4] } \
    __asm { mov g_ImageCaller, eax } \
    __asm { mov eax, [ebp + 8] } \
    __asm { mov g_CurImage, eax }

// (dfbhd.exe 0x5acd30; not placed in dfbhdmed.exe)
GImage *GImage_New(void)
{
    GIMAGE_ENTER();
    return new GImage;
}

// (dfbhd.exe 0x5acda0; not placed in dfbhdmed.exe). The name is not kept.
int GImage_SetName(GImage *img, const char *name)
{
    GIMAGE_ENTER();
    return 0;
}

// (dfbhd.exe 0x5acdc0; not placed in dfbhdmed.exe)
int GImage_Delete(GImage *img)
{
    GIMAGE_ENTER();
    if (!GImage::IsValid(img))
        return -1;
    delete img;
    return 0;
}

// 0x48b070
// near: retail keeps the NULL test of the delete in the loop (two tests
// of the head). Tried: a local p ("while ((p = g_ImageList) != 0)",
// "p = g_ImageList; delete p;", for (;;) with a break), a cast, an inline
// function for the delete (also with its own test of the pointer), an
// inline function that returns the head. Wave 5: retail is `mov g,%ecx;
// test; je end; top: test %ecx,%ecx; mov %ecx,%esi; je end; ...; mov
// g,%ecx; test; jne top`. VC6 removes the second test in each of these
// forms (all give the same 41 bytes): `if (g) do { delete g; } while (g);`,
// a local p with `if (!p) break;` in a while, a for and a do-while (p set
// again from the list at the end), a goto loop, an inline function that
// returns -1 for a null pointer (with `break`, `return 0`, `&&`), an
// inline member `delete this`.
int GImage_DestroyAll()
{
    while (g_ImageList)
        delete g_ImageList;
    return 0;
}

// (dfbhd.exe 0x5ace40; not placed in dfbhdmed.exe)
int GImage_CreateTexture(GImage *img, void *data, int width, int height,
                         int format, DWORD flags)
{
    GIMAGE_ENTER();
    return img->Create(data, width, height, format, flags);
}

// (dfbhd.exe 0x5ace80; not placed in dfbhdmed.exe)
void GImage_Draw(GImage *img, int *rect, unsigned long color)
{
    GIMAGE_ENTER();
    img->Draw(rect, color);
}

// (dfbhd.exe 0x5aceb0; not placed in dfbhdmed.exe)
void GImage_DrawScaled(GImage *img, int *rect, unsigned long color, int frame)
{
    GIMAGE_ENTER();
    img->DrawScaled(rect, color, frame);
}

// (dfbhd.exe 0x5acef0; not placed in dfbhdmed.exe)
void GImage_DrawFrame(GImage *img, int *rect, unsigned long color, int frame)
{
    GIMAGE_ENTER();
    img->DrawFrame(rect, color, frame);
}

// (dfbhd.exe 0x5acf30; not placed in dfbhdmed.exe)
int GImage_CreateFrames(GImage *img, void *data, int width, int height,
                        int frameHeight, int format, DWORD flags)
{
    int r;

    GIMAGE_ENTER();
    r = img->Create(data, width, height, format, flags);
    img->m_FrameHeight = frameHeight;
    return r;
}
