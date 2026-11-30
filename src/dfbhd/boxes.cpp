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
