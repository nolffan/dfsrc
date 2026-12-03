// vshaders.cpp -- the view of the menus and of the HUD (1024 x 768
// virtual units): its text and its frames, and the vertex shaders of the
// models (dp4).
// Reconstructed for dfsrc from dfbhd.exe (0x52ced0..0x533d20).

#include <stdlib.h>
#include <string.h>
#include "render.h"
#include "render1.h"

extern "C" {
void DrawFontText2A(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6e40
void DrawFontText3A(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6f30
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

// The handles of the pixel shaders of the models (InitVertexShaders).
DWORD g_PShadere088b8;                                       // 0xe088b8
DWORD g_PShadere088bc;                                       // 0xe088bc
DWORD g_PShadere088c0;                                       // 0xe088c0
DWORD g_PShadere088e0;                                       // 0xe088e0
DWORD g_PShadere08910;                                       // 0xe08910
DWORD g_PShadere08924;                                       // 0xe08924
DWORD g_PShadere0c954;                                       // 0xe0c954
DWORD g_PShadere0c964;                                       // 0xe0c964
DWORD g_PShadere0c96c;                                       // 0xe0c96c
DWORD g_PShadere0c970;                                       // 0xe0c970
DWORD g_PShadere0c984;                                       // 0xe0c984
DWORD g_PShadere0c990;                                       // 0xe0c990
DWORD g_PShadere0ca2c;                                       // 0xe0ca2c
DWORD g_PShadere0ca30;                                       // 0xe0ca30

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

// 0x52d600: a line in pixels, clipped to the rectangle of the view
// (Cohen-Sutherland). near: retail keeps the top and the bottom of the
// clip in the slots of view and y0 (we: one more slot), and pushes the
// saved registers after the guard of the static.
void DrawViewLine(VIEWPORT *view, int x0, int y0, int a0, int x1, int y1, int a1, int color)
{
    static GVERTEX v;
    int c0, c1;
    int code;

    c0 = 0;
    c1 = 0;
    if (x0 < VIEWCLIP(view)[0])
        c0 = 8;
    if (x0 > VIEWCLIP(view)[2])
        c0 |= 4;
    if (y0 < VIEWCLIP(view)[1])
        c0 |= 2;
    if (y0 > VIEWCLIP(view)[3])
        c0 |= 1;
    if (x1 < VIEWCLIP(view)[0])
        c1 = 8;
    if (x1 > VIEWCLIP(view)[2])
        c1 |= 4;
    if (y1 < VIEWCLIP(view)[1])
        c1 |= 2;
    if (y1 > VIEWCLIP(view)[3])
        c1 |= 1;
    if (c0 & c1)
        return;
    if (c0 | c1) {
        code = c0 ^ c1;
        if (code & 8) {
            if (c0 & 8) {
                y0 += (VIEWCLIP(view)[0] - x0) * (y1 - y0) / (x1 - x0);
                x0 = VIEWCLIP(view)[0];
            } else {
                y1 += (VIEWCLIP(view)[0] - x1) * (y0 - y1) / (x0 - x1);
                x1 = VIEWCLIP(view)[0];
            }
        }
        if (code & 4) {
            if (c0 & 4) {
                y0 += (VIEWCLIP(view)[2] - x0) * (y1 - y0) / (x1 - x0);
                x0 = VIEWCLIP(view)[2];
            } else {
                y1 += (VIEWCLIP(view)[2] - x1) * (y0 - y1) / (x0 - x1);
                x1 = VIEWCLIP(view)[2];
            }
        }
        c0 = 0;
        if (y0 < VIEWCLIP(view)[1])
            c0 = 2;
        if (y0 > VIEWCLIP(view)[3])
            c0 |= 1;
        c1 = 0;
        if (y1 < VIEWCLIP(view)[1])
            c1 = 2;
        if (y1 > VIEWCLIP(view)[3])
            c1 |= 1;
        if (c0 & c1)
            return;
        code = c0 ^ c1;
        if (code & 2) {
            if (c0 & 2) {
                x0 += (VIEWCLIP(view)[1] - y0) * (x1 - x0) / (y1 - y0);
                y0 = VIEWCLIP(view)[1];
            } else {
                x1 += (VIEWCLIP(view)[1] - y1) * (x0 - x1) / (y0 - y1);
                y1 = VIEWCLIP(view)[1];
            }
        }
        if (code & 1) {
            if (c0 & 1) {
                x0 += (VIEWCLIP(view)[3] - y0) * (x1 - x0) / (y1 - y0);
                y0 = VIEWCLIP(view)[3];
            } else {
                x1 += (VIEWCLIP(view)[3] - y1) * (x0 - x1) / (y0 - y1);
                y1 = VIEWCLIP(view)[3];
            }
        }
    }
    if (x1 - x0 || y1 - y0) {
        Ghw_SetColor(color);
        Ghw_LineXY(x0, y0, x1, y1);
    }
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
        DrawFontText2A(font, x, y, text, color, 1);
        break;
    case 1:
        DrawFontText3A(font, x, y, text, color, 1);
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

// 0x533350: deletes the pixel shaders of the models.
void FreePixelShaders(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();

    if (g_PShadere088b8) {
        dev->DeletePixelShader(g_PShadere088b8);
        g_PShadere088b8 = 0;
    }
    if (g_PShadere088bc) {
        dev->DeletePixelShader(g_PShadere088bc);
        g_PShadere088bc = 0;
    }
    if (g_PShadere0c990) {
        dev->DeletePixelShader(g_PShadere0c990);
        g_PShadere0c990 = 0;
    }
    if (g_PShadere0c970) {
        dev->DeletePixelShader(g_PShadere0c970);
        g_PShadere0c970 = 0;
    }
    if (g_PShadere0c96c) {
        dev->DeletePixelShader(g_PShadere0c96c);
        g_PShadere0c96c = 0;
    }
    if (g_PShadere0c954) {
        dev->DeletePixelShader(g_PShadere0c954);
        g_PShadere0c954 = 0;
    }
    if (g_PShadere0ca30) {
        dev->DeletePixelShader(g_PShadere0ca30);
        g_PShadere0ca30 = 0;
    }
    if (g_PShadere0ca2c) {
        dev->DeletePixelShader(g_PShadere0ca2c);
        g_PShadere0ca2c = 0;
    }
    if (g_PShadere088c0) {
        dev->DeletePixelShader(g_PShadere088c0);
        g_PShadere088c0 = 0;
    }
    if (g_PShadere08910) {
        dev->DeletePixelShader(g_PShadere08910);
        g_PShadere08910 = 0;
    }
    if (g_PShadere0c964) {
        dev->DeletePixelShader(g_PShadere0c964);
        g_PShadere0c964 = 0;
    }
    if (g_PShadere0c984) {
        dev->DeletePixelShader(g_PShadere0c984);
        g_PShadere0c984 = 0;
    }
    if (g_PShadere08924) {
        dev->DeletePixelShader(g_PShadere08924);
        g_PShadere08924 = 0;
    }
    if (g_PShadere088e0) {
        dev->DeletePixelShader(g_PShadere088e0);
        g_PShadere088e0 = 0;
    }
}
