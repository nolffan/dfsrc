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
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750 (fixmath.cpp)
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

// The handles of the vertex shaders of the models (InitVertexShaders;
// gpm.cpp's RestoreModelShaders makes their materials).
DWORD g_VShadere088ac;                                       // 0xe088ac
DWORD g_VShadere088f8;                                       // 0xe088f8
DWORD g_VShadere088fc;                                       // 0xe088fc
DWORD g_VShadere0890c;                                       // 0xe0890c
DWORD g_VShadere08928;                                       // 0xe08928
DWORD g_VShadere0c938;                                       // 0xe0c938
DWORD g_VShadere0c978;                                       // 0xe0c978
DWORD g_VShadere0ca34;                                       // 0xe0ca34
DWORD g_VShadere0ca58;                                       // 0xe0ca58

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

// 0x52cf50 (near: as DrawViewLine): a line in the units of the view (1024 x 768), clipped to
// them (Cohen-Sutherland) and drawn opaque in pixels.
void DrawViewLineB(VIEWPORT *view, int x0, int y0, int a0, int x1, int y1, int a1, int color)
{
    static RVERTS<2> s;
    RVERTEX *v = s.v;
    int c0, c1;
    int code;

    c0 = 0;
    c1 = 0;
    if (x0 < 0)
        c0 = 8;
    if (x0 > 0x3ff)
        c0 |= 4;
    if (y0 < 0)
        c0 |= 2;
    if (y0 > 0x2ff)
        c0 |= 1;
    if (x1 < 0)
        c1 = 8;
    if (x1 > 0x3ff)
        c1 |= 4;
    if (y1 < 0)
        c1 |= 2;
    if (y1 > 0x2ff)
        c1 |= 1;
    if (c0 & c1)
        return;
    if (c0 | c1) {
        code = c0 ^ c1;
        if (code & 8) {
            if (c0 & 8) {
                y0 += (0 - x0) * (y1 - y0) / (x1 - x0);
                x0 = 0;
            } else {
                y1 += (0 - x1) * (y0 - y1) / (x0 - x1);
                x1 = 0;
            }
        }
        if (code & 4) {
            if (c0 & 4) {
                y0 += (0x3ff - x0) * (y1 - y0) / (x1 - x0);
                x0 = 0x3ff;
            } else {
                y1 += (0x3ff - x1) * (y0 - y1) / (x0 - x1);
                x1 = 0x3ff;
            }
        }
        c0 = 0;
        if (y0 < 0)
            c0 = 2;
        if (y0 > 0x2ff)
            c0 |= 1;
        c1 = 0;
        if (y1 < 0)
            c1 = 2;
        if (y1 > 0x2ff)
            c1 |= 1;
        if (c0 & c1)
            return;
        code = c0 ^ c1;
        if (code & 2) {
            if (c0 & 2) {
                x0 += (0 - y0) * (x1 - x0) / (y1 - y0);
                y0 = 0;
            } else {
                x1 += (0 - y1) * (x0 - x1) / (y0 - y1);
                y1 = 0;
            }
        }
        if (code & 1) {
            if (c0 & 1) {
                x0 += (0x2ff - y0) * (x1 - x0) / (y1 - y0);
                y0 = 0x2ff;
            } else {
                x1 += (0x2ff - y1) * (x0 - x1) / (y0 - y1);
                y1 = 0x2ff;
            }
        }
    }
    ViewPoint(view, &x0, &y0);
    ViewPoint(view, &x1, &y1);
    if (x1 != x0 || y1 != y0) {
        v[0].x = (float)x0;
        v[0].y = (float)y0;
        v[0].z = 0.5f;
        v[0].rhw = 1.0f;
        v[0].diffuse = color | 0xff000000;
        v[0].specular = 0;
        v[1].x = (float)x1;
        v[1].y = (float)y1;
        v[1].z = 0.5f;
        v[1].rhw = 1.0f;
        v[1].diffuse = v[0].diffuse;
        v[1].specular = 0;
        Ghw_SelectMaterial(Ghw_GetMaterial(1), 0x300000);
        Ghw_DrawPrimitive(D3DPT_LINESTRIP, (GVERTEX *)v, 2);
    }
}

// 0x52d2a0 (near: as DrawViewLine): a line in the units of the view, clipped to the rectangle of
// the view, with the alpha alpha.
void DrawViewLineA(VIEWPORT *view, int x0, int y0, int x1, int y1, int color, int alpha)
{
    static RVERTS<2> s;
    RVERTEX *v = s.v;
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
    ViewPoint(view, &x0, &y0);
    ViewPoint(view, &x1, &y1);
    if (x1 != x0 || y1 != y0) {
        v[0].x = (float)x0;
        v[0].y = (float)y0;
        v[0].z = 0.5f;
        v[0].rhw = 1.0f;
        v[0].diffuse = color & 0xffffff | alpha << 24;
        v[0].specular = 0;
        v[1].x = (float)x1;
        v[1].y = (float)y1;
        v[1].z = 0.5f;
        v[1].rhw = 1.0f;
        v[1].diffuse = v[0].diffuse;
        v[1].specular = 0;
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
        Ghw_DrawPrimitive(D3DPT_LINESTRIP, (GVERTEX *)v, 2);
    }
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

// 0x52d850 (near: as DrawViewLine): DrawViewLine again (its own static
// vertex).
void DrawViewLineC(VIEWPORT *view, int x0, int y0, int a0, int x1, int y1, int a1, int color)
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
    if (x1 != x0 || y1 != y0) {
        Ghw_SetColor(color);
        Ghw_LineXY(x0, y0, x1, y1);
    }
}

// 0x52daa0 (near: as DrawViewLine): a line in pixels, clipped to the rectangle of the view, with
// the alpha alpha.
void DrawViewLineD(VIEWPORT *view, int x0, int y0, int x1, int y1, int color, int alpha)
{
    static RVERTS<2> s;
    RVERTEX *v = s.v;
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
    if (x1 != x0 || y1 != y0) {
        v[0].x = (float)x0;
        v[0].y = (float)y0;
        v[0].z = 0.5f;
        v[0].rhw = 1.0f;
        v[0].diffuse = color & 0xffffff | alpha << 24;
        v[0].specular = 0;
        v[1].x = (float)x1;
        v[1].y = (float)y1;
        v[1].z = 0.5f;
        v[1].rhw = 1.0f;
        v[1].diffuse = v[0].diffuse;
        v[1].specular = 0;
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
        Ghw_DrawPrimitive(D3DPT_LINELIST, (GVERTEX *)v, 2);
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

// The integer square root, rounded by the FPU (objtype.h's ISqrt).
inline int ViewSqrt(int n)
{
    __asm {
        fild n
        fsqrt
        fistp n
    }
    return n;
}

// 0x52e0a0 (near: the stack slots of the inline FixedMul and ViewSqrt;
// retail keeps j and the angle in memory): a circle of the view
// (terrain.cpp's MAPCIRCLE): filled with
// lines in the colour fill when fill is set, then its outline in color
// when color is set.
void DrawViewCircle(VIEWPORT *view, VIEWCIRCLE *c)
{
    int x, y, r;
    int n, step, j, ang;
    int rs, rc;
    int px, py, ox, oy;

    x = c->x;
    y = c->y;
    r = c->radius;
    if (c->fill) {
        int rr, i, h;
        rr = FixedMul(r << 16, r << 16);
        for (i = -r; i < r; i++) {
            h = (ViewSqrt(rr - FixedMul(i << 16, i << 16)) + 0x40) >> 8;
            DrawViewLineC(view, x - h, i + y, c->a, x + h, i + y, c->a, c->fill);
        }
    }
    if (c->color) {
        n = (int)(c->radius * 4.18879f);
        if (!n)
            n = 1;
        step = ((0x10000000 / n) << 4) + 1;
        rs = r << 16;
        rc = rs;
        ang = 0;
        for (j = 0; j <= n; j++) {
            int s, co;
            SinCos(ang, &s, &co);
            px = ((FixedMul(s >> 6, rs) + 0x8000) >> 16) + x;
            py = ((FixedMul(co >> 6, rc) + 0x8000) >> 16) + y;
            if (j > 0)
                DrawViewLineC(view, px, py, c->a, ox, oy, c->a, c->color);
            ang += step;
            ox = px;
            oy = py;
        }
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
