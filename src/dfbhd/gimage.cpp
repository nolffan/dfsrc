// gimage.cpp -- GLib2's 2D images: the gamma, the image objects, their
// textures and frames, and the checks of the handles that the game
// gives.
// Reconstructed for dfsrc from dfbhd.exe (0x5ab270..0x5acf70; 0x5acf70
// is the constructor of GFont, gfont.cpp's).

#include <windows.h>
#include <d3d8.h>
#include "glib.h"

GImage *g_CurImage;                 // 0xe96c54: the image of the last call
void *g_ImageCaller;                // 0xe96c58: the return address of that call

// Keep the caller's return address and the image (the first argument)
// for the error report ("Call stack:"); the __asm gives these functions a
// frame pointer.
#define GIMAGE_ENTER() \
    __asm { mov eax, [ebp + 4] } \
    __asm { mov g_ImageCaller, eax } \
    __asm { mov eax, [ebp + 8] } \
    __asm { mov g_CurImage, eax }

// 0x5ace40
int GImage_CreateTexture(GImage *img, void *data, int width, int height,
                         int format, DWORD flags)
{
    GIMAGE_ENTER();
    return img->Create(data, width, height, format, flags);
}

// 0x5ace80
void GImage_Draw(GImage *img, int *rect, GColor color)
{
    GIMAGE_ENTER();
    img->Draw(rect, color);
}

// 0x5aceb0
void GImage_DrawScaled(GImage *img, int *rect, unsigned long color, int frame)
{
    GIMAGE_ENTER();
    img->DrawScaled(rect, color, frame);
}

// 0x5acef0
void GImage_DrawFrame(GImage *img, int *rect, unsigned long color, int frame)
{
    GIMAGE_ENTER();
    img->DrawFrame(rect, color, frame);
}

// 0x5acf30
int GImage_CreateFrames(GImage *img, void *data, int width, int height,
                        int frameHeight, int format, DWORD flags)
{
    int r;

    GIMAGE_ENTER();
    r = img->Create(data, width, height, format, flags);
    img->m_FrameHeight = frameHeight;
    return r;
}
