// boxes.cpp -- the box images: frames and boxes of the menus and of the
// HUD, drawn from the parts of a texture (BOXIMAGE, render1.h).
// Reconstructed for dfsrc from dfbhd.exe (0x4ea570..0x4eb490). The name
// of the file is ours.

#include <string.h>
#include "glib.h"
#include "render1.h"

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

// A vertex of the screen (glib.h's GVERTEX without its destructor).
struct BOXVERTEX {
    float x, y, z, rhw;
    DWORD diffuse;
    DWORD specular;
    float u0, v0;
    float u1, v1;
};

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
