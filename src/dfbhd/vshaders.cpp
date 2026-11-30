// vshaders.cpp -- the view of the menus and of the HUD (1024 x 768
// virtual units): its text and its frames, and the vertex shaders of the
// models (dp4).
// Reconstructed for dfsrc from dfbhd.exe (0x52ced0..0x533d20).

#include <stdlib.h>
#include <string.h>
#include "render.h"
#include "render1.h"

extern "C" {
void DrawFontTextA2(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6e40
void DrawFontTextA3(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6f30
void mnu_Clip(int x0, int y0, int x1, int y1);               // 0x5382e0 (nlib.h; empty)
}

// The size of a view (VIEWPORT of game.h).
#define VIEWW(v) (((int *)(v))[0])
#define VIEWH(v) (((int *)(v))[1])
#define VIEWCLIP(v) (((int *)(v)) + 2)

// A field of GHWCAPS that glib.h does not name.
#define CAPSINT(c, off) (*(int *)((char *)&(c) + (off)))

GHWCAPS g_ShaderCaps;                                        // 0xe0c998
int g_unke0c95c;                                             // 0xe0c95c
int g_unke0c960;                                             // 0xe0c960

// 0x52ced0: a point from the units of the view (1024 x 768) to pixels.
void ViewPoint(VIEWPORT *view, int *x, int *y)
{
    *x = (VIEWW(view) * *x + 0x180) / 1024;
    *y = (VIEWH(view) * *y + 0x180) / 768;
}

// 0x52cf20: a point from pixels to the units of the view.
void ViewPointInv(VIEWPORT *view, int *x, int *y)
{
    *x = (*x << 10) / VIEWW(view);
    *y = *y * 768 / VIEWH(view);
}

// 0x52dd90: a text at a point of the view; align is 0 (left), 1 or 2.
void DrawViewText(VIEWPORT *view, int x, int y, int a, char *text, GAMEFONT *font, int color, int align)
{
    y = (VIEWH(view) * y + 0x180) / 768;
    x = (x * VIEWW(view) + 0x180) / 1024;
    switch (align) {
    case 2:
        DrawFontText2(font, x, y, text, color, 1);
        break;
    case 1:
        DrawFontText3(font, x, y, text, color, 1);
        break;
    case 0:
        DrawFontText(font, x, y, text, color, 1);
        break;
    }
}

// 0x52de40: a text at a point in pixels.
void DrawMenuText(VIEWPORT *view, int x, int y, int a, char *text, GAMEFONT *font, int color, int align)
{
    switch (align) {
    case 2:
        DrawFontText2(font, x, y, text, color, 1);
        break;
    case 1:
        DrawFontText3(font, x, y, text, color, 1);
        break;
    case 0:
        DrawFontText(font, x, y, text, color, 1);
        break;
    }
}

// 0x52dec0: DrawViewText with more flags.
void DrawViewTextFlags(VIEWPORT *view, int x, int y, int a, char *text, GAMEFONT *font, int color, int align, int flags)
{
    y = (VIEWH(view) * y + 0x180) / 768;
    x = (VIEWW(view) * x + 0x180) / 1024;
    switch (align) {
    case 2:
        DrawFontText2(font, x, y, text, color, flags | 1);
        break;
    case 1:
        DrawFontText3(font, x, y, text, color, flags | 1);
        break;
    case 0:
        DrawFontText(font, x, y, text, color, flags | 1);
        break;
    }
}

// 0x52df70: DrawMenuText with more flags.
void DrawMenuTextFlags(VIEWPORT *view, int x, int y, int a, char *text, GAMEFONT *font, int color, int align, int flags)
{
    switch (align) {
    case 2:
        DrawFontText2(font, x, y, text, color, flags | 1);
        break;
    case 1:
        DrawFontText3(font, x, y, text, color, flags | 1);
        break;
    case 0:
        DrawFontText(font, x, y, text, color, flags | 1);
        break;
    }
}

// 0x52dff0: DrawViewText with the other text functions of the fonts.
void DrawViewTextA(VIEWPORT *view, int x, int y, int a, char *text, GAMEFONT *font, int color, int align)
{
    y = (VIEWH(view) * y + 0x180) / 768;
    x = (x * VIEWW(view) + 0x180) / 1024;
    switch (align) {
    case 2:
        DrawFontTextA2(font, x, y, text, color, 1);
        break;
    case 1:
        DrawFontTextA3(font, x, y, text, color, 1);
        break;
    case 0:
        DrawFontTextA(font, x, y, text, color, 1);
        break;
    }
}

// 0x52e250
void ResetViewClip(VIEWPORT *view)
{
    VIEWCLIP(view)[0] = 0;
    VIEWCLIP(view)[1] = 0;
    VIEWCLIP(view)[2] = VIEWW(view) - 1;
    VIEWCLIP(view)[3] = VIEWH(view) - 1;
    mnu_Clip(0, 0, VIEWW(view) - 1, VIEWH(view) - 1);
}

// 0x52e290
void SetViewClip(VIEWPORT *view, int x0, int y0, int x1, int y1)
{
    VIEWCLIP(view)[0] = x0;
    VIEWCLIP(view)[1] = y0;
    VIEWCLIP(view)[2] = x1;
    VIEWCLIP(view)[3] = y1;
    mnu_Clip(x0, y0, x1, y1);
}

// 0x52e2c0
void DrawFrame(VIEWPORT *view, int x1, int y1, int x2, int y2, int a, int color)
{
    DrawViewLine(view, x1, y1, a, x2, y1, a, color);
    DrawViewLine(view, x2, y1, a, x2, y2, a, color);
    DrawViewLine(view, x2, y2, a, x1, y2, a, color);
    DrawViewLine(view, x1, y2, a, x1, y1, a, color);
}

// 0x52e340: a frame filled with lines of the colour fill.
void FillFrame(VIEWPORT *view, int x1, int y1, int x2, int y2, int a, int color, int fill)
{
    int i;

    if (abs(x1 - x2) > abs(y1 - y2)) {
        for (i = y1 + 1; i < y2; i++)
            DrawViewLine(view, x1, i, a, x2, i, a, fill);
    } else {
        for (i = x1 + 1; i < x2; i++)
            DrawViewLine(view, i, y1, a, i, y2, a, fill);
    }
    DrawFrame(view, x1, y1, x2, y2, a, color);
}

// 0x52e440: a box filled with lines.
void FillBox(VIEWPORT *view, int x1, int y1, int x2, int y2, int a, int color)
{
    int i;

    if (abs(x1 - x2) > abs(y1 - y2)) {
        for (i = y1; i < y2 + 1; i++)
            DrawViewLine(view, x1, i, a, x2, i, a, color);
    } else {
        for (i = x1; i < x2 + 1; i++)
            DrawViewLine(view, i, y1, a, i, y2, a, color);
    }
}

// 0x52e4e0: a diamond around the point x, y.
void DrawDiamond(VIEWPORT *view, int x, int y, int a, int size, int color)
{
    DrawViewLine(view, x - size, y, a, x, y + size, a, color);
    DrawViewLine(view, x, y + size, a, x + size, y, a, color);
    DrawViewLine(view, x + size, y, a, x, y - size, a, color);
    DrawViewLine(view, x, y - size, a, x - size, y, a, color);
}

// 0x52e580: an octagon around the point x, y.
void DrawOctagon(VIEWPORT *view, int x, int y, int a, int size, int color)
{
    int k = size * 45 >> 6;

    DrawViewLine(view, x - size, y, a, x - k, y + k, a, color);
    DrawViewLine(view, x - k, y + k, a, x, y + size, a, color);
    DrawViewLine(view, x, y + size, a, x + k, y + k, a, color);
    DrawViewLine(view, x + k, y + k, a, x + size, y, a, color);
    DrawViewLine(view, x + size, y, a, x + k, y - k, a, color);
    DrawViewLine(view, x + k, y - k, a, x, y - size, a, color);
    DrawViewLine(view, x, y - size, a, x - k, y - k, a, color);
    DrawViewLine(view, x - k, y - k, a, x - size, y, a, color);
}

// 0x52e6c0: a triangle that points to the right.
void DrawTriangle(VIEWPORT *view, int x, int y, int a, int size, int color)
{
    DrawViewLine(view, x - size, y - size, a, x + size, y, a, color);
    DrawViewLine(view, x + size, y, a, x - size, y + size, a, color);
    DrawViewLine(view, x - size, y + size, a, x - size, y - size, a, color);
}

// 0x52e730: a cross (+).
void DrawPlus(VIEWPORT *view, int x, int y, int a, int size, int color)
{
    DrawViewLine(view, x - size, y, a, x + size, y, a, color);
    DrawViewLine(view, x, y + size, a, x, y - size, a, color);
}

// 0x52e780: a cross (x).
void DrawCross(VIEWPORT *view, int x, int y, int a, int size, int color)
{
    DrawViewLine(view, x - size, y - size, a, x + size, y + size, a, color);
    DrawViewLine(view, x - size, y + size, a, x + size, y - size, a, color);
}

// 0x52e7e0: the caps of the device; flags turn off some of them.
void InitShaders(int flags)
{
    Ghw_GetDeviceCaps(&g_ShaderCaps);
    if (flags & 1)
        g_ShaderCaps.rangeFog = 0;
    if (flags & 2)
        CAPSINT(g_ShaderCaps, 0x4c) = 0;
    if (flags & 4)
        CAPSINT(g_ShaderCaps, 0x50) = 0;
    if (flags & 8)
        CAPSINT(g_ShaderCaps, 0x54) = 0;
    g_unke0c95c = 0;
    g_unke0c960 = 0;
}
