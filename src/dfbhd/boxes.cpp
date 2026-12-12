// boxes.cpp -- the box images: frames and boxes of the menus and of the
// HUD, drawn from the parts of a texture (BOXIMAGE, render1.h).
// Reconstructed for dfsrc from dfbhd.exe (0x4ea570..0x4eb490). The name
// of the file is ours.

#include <stdio.h>
#include <string.h>
#include "glib.h"
#include "render1.h"

extern "C" {
void *fmem_AllocNamed(int size, int unused1, int unused2, char *name); // 0x5638a0
void *fmem_Free(void *p);                                    // 0x563a20
}

// The initialiser 0x4ea570 is only `ret`: a global of a class with an
// empty constructor. Which global it is, is not known (0xaa8ea4 has no
// user).
struct BOXUNKNOWN {
    int unknown00;
    BOXUNKNOWN() {}
};

BOXUNKNOWN g_BoxUnknown;                                     // 0xaa8ea4 (0x4ea570)
BOXIMAGE g_BoxImages[8];                                        // 0xaa82e0
int g_NumImages;                                             // 0xaa8ea0

// 0x4ea580: the next free image, with this name.
BOXIMAGE *NewImage(char *name)
{
    BOXIMAGE *img = &g_BoxImages[g_NumImages++];

    strcpy(img->name, name);
    return img;
}

// 0x4ea5d0
BOXIMAGE *FindImage(char *name)
{
    BOXIMAGE *img = g_BoxImages;
    int i;

    for (i = 0; i < g_NumImages; i++, img++) {
        if (!_stricmp(img->name, name))
            return img;
    }
    return 0;
}

// 0x4ea620
void FreeImages(void)
{
    int i;

    for (i = 0; i < g_NumImages; i++) {
        BOXIMAGE *img = &g_BoxImages[i];
        if (img->mat[0])
            Ghw_DestroyMaterial(img->mat[0]);
        if (img->mat[1])
            Ghw_DestroyMaterial(img->mat[1]);
        if (img->mat[2])
            Ghw_DestroyMaterial(img->mat[2]);
        if (img->tex[0])
            Ghw_DestroyTexture(img->tex[0]);
        if (img->tex[1])
            Ghw_DestroyTexture(img->tex[1]);
        if (img->tex[2])
            Ghw_DestroyTexture(img->tex[2]);
        if (img->tex[3])
            Ghw_DestroyTexture(img->tex[3]);
        memset(img, 0, sizeof(*img));
    }
    g_NumImages = 0;
}

// The texture rectangle of a part of the frame: the column x and the row
// y of the 4 by 4 grid of parts in a frame texture of w by h pixels.
static inline void SetBoxCell(BOXCELL *cell, int bw, int bh, int x, int y, float w, float h)
{
    cell->w = bw;
    cell->h = bh;
    cell->uv[0] = (x + 0.5f) / w;
    cell->uv[1] = (y + 0.5f) / h;
    cell->uv[2] = (x + bw + 0.5f) / w;
    cell->uv[3] = (y + bh + 0.5f) / h;
}

// 0x4ea6e0: the textures of a box image from three TGA files: the frame
// (a 4 by 4 grid of parts), the tile under the frame and the monogram.
// The centre part of the frame (column 1, row 1) becomes a texture of its
// own. A retail bug: the texture of the tile is released only when the
// frame texture is set (the test is of tex[0] two times).
// near: retail stores mat[2] before the store of the height for its
// conversion (8(%ebp)). Tried: an int local for the height, the
// conversion of the height in other places, width in the conversion,
// mat[2] after width.
void LoadBoxImage(BOXIMAGE *img, char *frame, char *tile, char *mono)
{
    int width;
    int bw, bh;
    DWORD *buf;
    DWORD *p;
    int x, y;
    float w, h;
    IMAGEFILE a;
    IMAGEFILE b;
    IMAGEFILE m;
    char name[64];

    if (!img)
        return;
    InitImage(&a);
    InitImage(&b);
    InitImage(&m);
    if (!LoadTGA(&a, frame) && !LoadTGA(&b, tile)) {
        LoadTGA(&m, mono);
#ifdef DFSRC_MODERN
        // all the objects of the old image (RETAIL_BUGS.md)
        for (x = 0; x < 3; x++) {
            if (img->mat[x])
                Ghw_DestroyMaterial(img->mat[x]);
            img->mat[x] = 0;
        }
        for (x = 0; x < 4; x++) {
            if (img->tex[x])
                Ghw_DestroyTexture(img->tex[x]);
            img->tex[x] = 0;
        }
#else
        if (img->mat[0])
            Ghw_DestroyMaterial(img->mat[0]);
        if (img->tex[0])
            Ghw_DestroyTexture(img->tex[0]);
        if (img->tex[0])
            Ghw_DestroyTexture(img->tex[1]);
#endif
        sprintf(name, "BoxTexA%p", img);
        img->tex[0] = Ghw_CreateTexture(name, a.data, a.width, a.height, 0, 0x140000);
        sprintf(name, "BoxTexB%p", img);
        img->tex[1] = Ghw_CreateTexture(name, b.data, b.width, b.height, 1, 0x40000);
        img->mat[0] = Ghw_CreateMaterial2(img->tex[0], img->tex[1], 0x651, 2);
        sprintf(name, "BoxMG%p", img);
        img->tex[3] = Ghw_CreateTexture(name, m.data, m.width, m.height, 0, 0x40000);
        img->mat[2] = Ghw_CreateMaterial(img->tex[3], 0x622);
        width = a.width;
        w = (float)width;
        bw = width >> 2;
        bh = a.height >> 2;
        img->cells[0].w = bw;
        img->cells[0].h = bh;
        img->cells[0].uv[0] = 0.5f / w;
        h = (float)a.height;
        img->cells[0].uv[1] = 0.5f / h;
        img->cells[0].uv[2] = (bw + 0.5f) / w;
        img->cells[0].uv[3] = (bh + 0.5f) / h;
        SetBoxCell(&img->cells[1], bw, bh, bw, 0, w, h);
        SetBoxCell(&img->cells[2], bw, bh, bw * 2, 0, w, h);
        SetBoxCell(&img->cells[3], bw, bh, 0, bh, w, h);
        SetBoxCell(&img->cells[4], bw, bh, bw * 2, bh, w, h);
        SetBoxCell(&img->cells[5], bw, bh, 0, bh * 2, w, h);
        SetBoxCell(&img->cells[6], bw, bh, bw, bh * 2, w, h);
        SetBoxCell(&img->cells[7], bw, bh, bw * 2, bh * 2, w, h);
        SetBoxCell(&img->cells[8], bw, bh, 0, bh * 3, w, h);
        SetBoxCell(&img->cells[9], bw, bh, bw, bh * 3, w, h);
        SetBoxCell(&img->cells[10], bw, bh, bw * 2, bh * 3, w, h);
        SetBoxCell(&img->cells[11], bw, bh, bw, bh, w, h);
        img->tilew = (float)b.width;
        img->tileh = (float)b.height;
        buf = (DWORD *)fmem_AllocNamed(bw * bh * 4, 16, 0, "temp");
        p = buf;
        for (y = 0; y < bh; y++) {
            for (x = 0; x < bw; x++)
                *p++ = ((DWORD *)a.data)[(bh + y) * width + bw + x];
        }
        sprintf(name, "BoxCtr%p", img);
        img->tex[2] = Ghw_CreateTexture(name, buf, bw, bh, 0, 0x100000);
        img->mat[1] = Ghw_CreateMaterial(img->tex[2], 0x651);
        fmem_Free(buf);
        img->margin[0] = 16;
        img->margin[1] = 24;
        img->margin[2] = 16;
        img->margin[3] = 24;
        img->aspect = (float)m.width / m.height;
    }
    FreeImage(&a);
    FreeImage(&b);
    FreeImage(&m);
}

// A vertex of the screen (glib.h's GVERTEX without its destructor).
struct BOXVERTEX {
    float x, y, z, rhw;
    DWORD diffuse;
    DWORD specular;
    float u0, v0;
    float u1, v1;
};

void DrawBoxQuad(float *uv, float *pos, float w, float h, DWORD color);

// 0x4ead00: a box in the screen rectangle box (x0, y0, x1, y1): the tiled
// centre, the monogram in the middle of it, then the parts of the frame.
// With a width, the top edge starts with a tab of that width (for a
// title). The alpha of the box is color.
// near: registers (ebx and edi swapped) and the schedule of the first stores.
void DrawBox(BOXIMAGE *img, int *box, int width, float scale, int color)
{
    float su, sv;
    int c;
    float w, h;
    float cx, cy, half;
    float left, top, bottom, x;
    BOXVERTEX v[4];
    float uv[4];
    float r[4];

    if (!img || !img->mat[0])
        return;
    Ghw_SelectMaterial(img->mat[1], 0x300000);
    color <<= 24;
    c = color + 0x7f7f7f;
    r[0] = box[0] + img->margin[0] * scale;
    r[1] = box[1] + img->margin[1] * scale;
    r[2] = box[2] - img->margin[2] * scale;
    r[3] = box[3] - img->margin[3] * scale;
    v[0].x = r[0];
    v[0].y = r[1];
    v[1].x = r[2];
    v[1].y = r[1];
    v[2].x = r[0];
    v[2].y = r[3];
    v[3].x = r[2];
    v[3].y = r[3];
    v[0].z = 0.5f;
    v[1].z = 0.5f;
    v[2].z = 0.5f;
    v[3].z = 0.5f;
    v[0].rhw = 1.0f;
    v[1].rhw = 1.0f;
    v[2].rhw = 1.0f;
    v[3].rhw = 1.0f;
    v[0].diffuse = c;
    v[1].diffuse = c;
    v[2].diffuse = c;
    v[3].diffuse = c;
    v[0].specular = 0xff000000;
    v[1].specular = 0xff000000;
    v[2].specular = 0xff000000;
    v[3].specular = 0xff000000;
    su = 1.0f / img->cells[11].w;
    sv = 1.0f / img->cells[11].h;
    v[0].u0 = (r[0] + 0.5f) * su;
    v[0].v0 = (r[1] + 0.5f) * sv;
    v[1].u0 = (r[2] + 0.5f) * su;
    v[1].v0 = (r[1] + 0.5f) * sv;
    v[2].u0 = (r[0] + 0.5f) * su;
    v[2].v0 = (r[3] + 0.5f) * sv;
    v[3].u0 = (r[2] + 0.5f) * su;
    v[3].v0 = (r[3] + 0.5f) * sv;
    Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)v, 4);

    Ghw_SelectMaterial(img->mat[2], 0x300000);
    w = r[2] - r[0];
    h = r[3] - r[1];
    uv[0] = 0.0f;
    uv[1] = 0.0f;
    uv[2] = 1.0f;
    uv[3] = 1.0f;
    if (w > h * img->aspect) {
        cx = (r[2] + r[0]) * 0.5f;
        half = h * 0.5f * img->aspect;
        r[0] = cx - half;
        r[2] = cx + half;
    } else {
        cy = (r[3] + r[1]) * 0.5f;
        half = w * 0.5f / img->aspect;
        r[1] = cy - half;
        r[3] = cy + half;
    }
    DrawBoxQuad(uv, r, 1.0f, 1.0f, color + 0x282828);

    Ghw_SelectMaterial(img->mat[0], 0x300000);
    left = (float)box[0];
    top = (float)box[1];
    bottom = top + img->cells[0].h * scale;
    if (width) {
        x = left + img->cells[8].w * scale;
        r[0] = left;
        r[1] = top;
        r[2] = x;
        r[3] = bottom;
        DrawBoxQuad(img->cells[8].uv, r, img->tilew, img->tileh, c);
        r[0] = x;
        x += width;
        r[1] = top;
        r[2] = x;
        r[3] = bottom;
        DrawBoxQuad(img->cells[9].uv, r, img->tilew, img->tileh, c);
        r[0] = x;
        x += img->cells[10].w * scale;
        r[1] = top;
        r[2] = x;
        r[3] = bottom;
        DrawBoxQuad(img->cells[10].uv, r, img->tilew, img->tileh, c);
        r[0] = x;
        x = box[2] - img->cells[2].w * scale;
        r[1] = top;
        r[2] = x;
        r[3] = bottom;
        DrawBoxQuad(img->cells[1].uv, r, img->tilew, img->tileh, c);
        r[0] = x;
        r[1] = top;
        r[2] = (float)box[2];
        r[3] = bottom;
        DrawBoxQuad(img->cells[2].uv, r, img->tilew, img->tileh, c);
    } else {
        x = left + img->cells[0].w * scale;
        r[0] = left;
        r[1] = top;
        r[2] = x;
        r[3] = bottom;
        DrawBoxQuad(img->cells[0].uv, r, img->tilew, img->tileh, c);
        r[0] = x;
        x = box[2] - img->cells[2].w * scale;
        r[1] = top;
        r[2] = x;
        r[3] = bottom;
        DrawBoxQuad(img->cells[1].uv, r, img->tilew, img->tileh, c);
        r[0] = x;
        r[1] = top;
        r[2] = (float)box[2];
        r[3] = bottom;
        DrawBoxQuad(img->cells[2].uv, r, img->tilew, img->tileh, c);
    }

    top = bottom;
    bottom = box[3] - img->cells[5].h * scale;
    r[0] = left;
    r[1] = top;
    r[2] = left + img->cells[3].w * scale;
    r[3] = bottom;
    DrawBoxQuad(img->cells[3].uv, r, img->tilew, img->tileh, c);
    r[0] = box[2] - img->cells[2].w * scale;
    r[1] = top;
    r[2] = (float)box[2];
    r[3] = bottom;
    DrawBoxQuad(img->cells[4].uv, r, img->tilew, img->tileh, c);

    top = bottom;
    bottom = (float)box[3];
    x = left + img->cells[5].w * scale;
    r[0] = left;
    r[1] = top;
    r[2] = x;
    r[3] = bottom;
    DrawBoxQuad(img->cells[5].uv, r, img->tilew, img->tileh, c);
    r[0] = x;
    x = box[2] - img->cells[7].w * scale;
    r[1] = top;
    r[2] = x;
    r[3] = bottom;
    DrawBoxQuad(img->cells[6].uv, r, img->tilew, img->tileh, c);
    r[0] = x;
    r[1] = top;
    r[2] = (float)box[2];
    r[3] = bottom;
    DrawBoxQuad(img->cells[7].uv, r, img->tilew, img->tileh, c);
}

#pragma auto_inline(off)
// 0x4eb310: a quad of the screen rectangle pos (x0, y0, x1, y1) with the
// texture rectangle uv, and the screen position in the second texture
// coordinates (in a texture of w by h pixels). near: retail copies each
// value through a second register (ecx, edx) and schedules the stores
// in another order (an inline function per vertex?).
void DrawBoxQuad(float *uv, float *pos, float w, float h, DWORD color)
{
    BOXVERTEX v[4];
    float sx = 1.0f / w;
    float sy = 1.0f / h;

    v[2].x = v[0].x = pos[0];
    v[1].y = v[0].y = pos[1];
    v[3].x = v[1].x = pos[2];
    v[3].y = v[2].y = pos[3];
    v[2].u0 = v[0].u0 = uv[0];
    v[1].v0 = v[0].v0 = uv[1];
    v[3].u0 = v[1].u0 = uv[2];
    v[3].v0 = v[2].v0 = uv[3];
    v[0].diffuse = color;
    v[1].diffuse = color;
    v[2].diffuse = color;
    v[3].diffuse = color;
    v[0].z = 0.5f;
    v[1].z = 0.5f;
    v[2].z = 0.5f;
    v[3].z = 0.5f;
    v[0].specular = 0xff000000;
    v[1].specular = 0xff000000;
    v[2].specular = 0xff000000;
    v[3].specular = 0xff000000;
    v[0].rhw = 1.0f;
    v[1].rhw = 1.0f;
    v[2].rhw = 1.0f;
    v[3].rhw = 1.0f;
    v[0].u1 = (v[0].x + 0.5f) * sx;
    v[0].v1 = (v[0].y + 0.5f) * sy;
    v[1].u1 = (v[1].x + 0.5f) * sx;
    v[1].v1 = (v[1].y + 0.5f) * sy;
    v[2].u1 = (v[2].x + 0.5f) * sx;
    v[2].v1 = (v[2].y + 0.5f) * sy;
    v[3].u1 = (v[3].x + 0.5f) * sx;
    v[3].v1 = (v[3].y + 0.5f) * sy;
    Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)v, 4);
}
#pragma auto_inline(on)
