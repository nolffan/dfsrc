// vshaders.cpp -- the view of the menus and of the HUD (1024 x 768
// virtual units): its text and its frames, and the vertex shaders of the
// models (dp4).
// Reconstructed for dfsrc from dfbhd.exe (0x52ced0..0x533d20).

#include <stdlib.h>
#include <string.h>
#include "render.h"
#include "render1.h"
#include <d3dx8core.h>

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
DWORD g_VShadere0c938;                                       // 0xe0c938
DWORD g_VShadere0c93c;                                       // 0xe0c93c
DWORD g_VShadere0c934;                                       // 0xe0c934
DWORD g_VShadere0ca44;                                       // 0xe0ca44
DWORD g_VShadere088e8;                                       // 0xe088e8
DWORD g_VShadere0c958;                                       // 0xe0c958
DWORD g_VShadere0ca50;                                       // 0xe0ca50
DWORD g_VShadere0c974;                                       // 0xe0c974
DWORD g_VShadere0c994;                                       // 0xe0c994
DWORD g_VShadere0ca38;                                       // 0xe0ca38
DWORD g_VShadere088b4;                                       // 0xe088b4
DWORD g_VShadere0c950;                                       // 0xe0c950
DWORD g_VShadere0c94c;                                       // 0xe0c94c
DWORD g_VShadere088e4;                                       // 0xe088e4
DWORD g_VShadere0c948;                                       // 0xe0c948
DWORD g_VShadere08898;                                       // 0xe08898
DWORD g_VShadere088f4;                                       // 0xe088f4
DWORD g_VShadere088a0;                                       // 0xe088a0
DWORD g_VShadere088f8[2];                                    // 0xe088f8
DWORD g_VShadere08904[2];                                    // 0xe08904
DWORD g_VShadere08890[2];                                    // 0xe08890
DWORD g_VShadere088a4[2];                                    // 0xe088a4
DWORD g_VShadere088d8[2];                                    // 0xe088d8
DWORD g_VShadere0ca1c[2];                                    // 0xe0ca1c
DWORD g_VShadere0892c[2];                                    // 0xe0892c
DWORD g_VShadere088c4[2];                                    // 0xe088c4
DWORD g_VShadere088ec[2];                                    // 0xe088ec
DWORD g_VShadere0ca24[2];                                    // 0xe0ca24
DWORD g_VShadere0ca48[2];                                    // 0xe0ca48
DWORD g_VShadere0c988[2];                                    // 0xe0c988
DWORD g_VShadere088d0[2];                                    // 0xe088d0
DWORD g_VShadere08918[2];                                    // 0xe08918
DWORD g_VShadere0c940[2];                                    // 0xe0c940
DWORD g_VShadere0c97c[2];                                    // 0xe0c97c
DWORD g_VShadere0ca3c[2];                                    // 0xe0ca3c
// The materials of the shader models (RestoreShaderMaterials).
GMaterial *g_ShaderMate0c968;                                // 0xe0c968
GMaterial *g_ShaderMate088cc;                                // 0xe088cc
GMaterial *g_ShaderMate08914;                                // 0xe08914
GMaterial *g_ShaderMate08920;                                // 0xe08920
GMaterial *g_ShaderMate08900;                                // 0xe08900
GMaterial *g_ShaderMate088b0;                                // 0xe088b0
GMaterial *g_ShaderMate0ca54;                                // 0xe0ca54
GMaterial *g_ShaderMate0889c;                                // 0xe0889c
DWORD g_VShadere088ac;                                       // 0xe088ac
DWORD g_VShadere0890c;                                       // 0xe0890c
DWORD g_VShadere08928;                                       // 0xe08928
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

// 0x532fb0: deletes the vertex shaders of the models.
void FreeVertexShaders(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    int i;

    if (g_VShadere0c938) {
        dev->DeleteVertexShader(g_VShadere0c938);
        g_VShadere0c938 = 0;
    }
    if (g_VShadere0c93c) {
        dev->DeleteVertexShader(g_VShadere0c93c);
        g_VShadere0c93c = 0;
    }
    if (g_VShadere0c934) {
        dev->DeleteVertexShader(g_VShadere0c934);
        g_VShadere0c934 = 0;
    }
    if (g_VShadere0ca44) {
        dev->DeleteVertexShader(g_VShadere0ca44);
        g_VShadere0ca44 = 0;
    }
    if (g_VShadere088e8) {
        dev->DeleteVertexShader(g_VShadere088e8);
        g_VShadere088e8 = 0;
    }
    if (g_VShadere0c958) {
        dev->DeleteVertexShader(g_VShadere0c958);
        g_VShadere0c958 = 0;
    }
    if (g_VShadere0ca50) {
        dev->DeleteVertexShader(g_VShadere0ca50);
        g_VShadere0ca50 = 0;
    }
    if (g_VShadere0c974) {
        dev->DeleteVertexShader(g_VShadere0c974);
        g_VShadere0c974 = 0;
    }
    if (g_VShadere0c994) {
        dev->DeleteVertexShader(g_VShadere0c994);
        g_VShadere0c994 = 0;
    }
    if (g_VShadere0ca38) {
        dev->DeleteVertexShader(g_VShadere0ca38);
        g_VShadere0ca38 = 0;
    }
    if (g_VShadere088b4) {
        dev->DeleteVertexShader(g_VShadere088b4);
        g_VShadere088b4 = 0;
    }
    if (g_VShadere0c950) {
        dev->DeleteVertexShader(g_VShadere0c950);
        g_VShadere0c950 = 0;
    }
    if (g_VShadere0c94c) {
        dev->DeleteVertexShader(g_VShadere0c94c);
        g_VShadere0c94c = 0;
    }
    if (g_VShadere088e4) {
        dev->DeleteVertexShader(g_VShadere088e4);
        g_VShadere088e4 = 0;
    }
    if (g_VShadere0c948) {
        dev->DeleteVertexShader(g_VShadere0c948);
        g_VShadere0c948 = 0;
    }
    if (g_VShadere08898) {
        dev->DeleteVertexShader(g_VShadere08898);
        g_VShadere08898 = 0;
    }
    if (g_VShadere088f4) {
        dev->DeleteVertexShader(g_VShadere088f4);
        g_VShadere088f4 = 0;
    }
    if (g_VShadere088a0) {
        dev->DeleteVertexShader(g_VShadere088a0);
        g_VShadere088a0 = 0;
    }
    for (i = 0; i < 2; i++) {
        if (g_VShadere088f8[i]) {
            dev->DeleteVertexShader(g_VShadere088f8[i]);
            g_VShadere088f8[i] = 0;
        }
        if (g_VShadere08904[i]) {
            dev->DeleteVertexShader(g_VShadere08904[i]);
            g_VShadere08904[i] = 0;
        }
        if (g_VShadere08890[i]) {
            dev->DeleteVertexShader(g_VShadere08890[i]);
            g_VShadere08890[i] = 0;
        }
        if (g_VShadere088a4[i]) {
            dev->DeleteVertexShader(g_VShadere088a4[i]);
            g_VShadere088a4[i] = 0;
        }
        if (g_VShadere088d8[i]) {
            dev->DeleteVertexShader(g_VShadere088d8[i]);
            g_VShadere088d8[i] = 0;
        }
        if (g_VShadere0ca1c[i]) {
            dev->DeleteVertexShader(g_VShadere0ca1c[i]);
            g_VShadere0ca1c[i] = 0;
        }
        if (g_VShadere0892c[i]) {
            dev->DeleteVertexShader(g_VShadere0892c[i]);
            g_VShadere0892c[i] = 0;
        }
        if (g_VShadere088c4[i]) {
            dev->DeleteVertexShader(g_VShadere088c4[i]);
            g_VShadere088c4[i] = 0;
        }
        if (g_VShadere088ec[i]) {
            dev->DeleteVertexShader(g_VShadere088ec[i]);
            g_VShadere088ec[i] = 0;
        }
        if (g_VShadere0ca24[i]) {
            dev->DeleteVertexShader(g_VShadere0ca24[i]);
            g_VShadere0ca24[i] = 0;
        }
        if (g_VShadere0ca48[i]) {
            dev->DeleteVertexShader(g_VShadere0ca48[i]);
            g_VShadere0ca48[i] = 0;
        }
        if (g_VShadere0c988[i]) {
            dev->DeleteVertexShader(g_VShadere0c988[i]);
            g_VShadere0c988[i] = 0;
        }
        if (g_VShadere088d0[i]) {
            dev->DeleteVertexShader(g_VShadere088d0[i]);
            g_VShadere088d0[i] = 0;
        }
        if (g_VShadere08918[i]) {
            dev->DeleteVertexShader(g_VShadere08918[i]);
            g_VShadere08918[i] = 0;
        }
        if (g_VShadere0c940[i]) {
            dev->DeleteVertexShader(g_VShadere0c940[i]);
            g_VShadere0c940[i] = 0;
        }
        if (g_VShadere0c97c[i]) {
            dev->DeleteVertexShader(g_VShadere0c97c[i]);
            g_VShadere0c97c[i] = 0;
        }
        if (g_VShadere0ca3c[i]) {
            dev->DeleteVertexShader(g_VShadere0ca3c[i]);
            g_VShadere0ca3c[i] = 0;
        }
    }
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

// 0x5334c0: assembles the pixel shaders (ps.1.1) of the models, when the
// card has them.
void InitPixelShaders(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    char ps0[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  tex t1\r\n"
        "\r\n"
        "  dp3_sat r0, t0_bx2, v0_bx2\r\n"
        "  mul r0, r0, c4\r\n"
        "  add r0, r0, v1\r\n"
        "  mul_x2 r0, r0, t1\r\n"
        "  mov r0.a, t1.a\r\n";
    char ps1[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  tex t1\r\n"
        "  tex t2\r\n"
        "\r\n"
        "  mov      r0, t0\r\n"
        "  dp3_sat  r0, r0_bx2, t1_bx2\r\n"
        "  mul      r0, r0, v0\r\n"
        "  mul      r0, r0, t2\r\n"
        "  mov      r0.a, t1.a\r\n";
    char ps2[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  tex t1\r\n"
        "  tex t2\r\n"
        "\r\n"
        "  dp3_sat r0, t0_bx2, v0_bx2\r\n"
        "  mul r0, r0, c4\r\n"
        "  add r0, r0, v1\r\n"
        "  mul r0, r0, t1\r\n"
        "  mul_x2 r0, r0, t2\r\n";
    char ps3[] =
        "\r\n"
        "  ps.1.1\r\n"
        "  def c0, 0.0f, 0.0f, 0.0f, 0.0f\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  texm3x2pad t1, t0_bx2\r\n"
        "  texm3x2tex t2, t0_bx2\r\n"
        "  tex t3\r\n"
        "\r\n"
        "  add r0, t2, c0\r\n"
        "  mul r0, r0, t3\r\n"
        "  mad r0, t2.a, t2.a, r0\r\n";
    char ps4[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  texm3x3pad   t1, t0_bx2\r\n"
        "  texm3x3pad   t2, t0_bx2\r\n"
        "  texm3x3vspec t3, t0_bx2\r\n"
        "\r\n"
        "  mov r0, t3\r\n"
        "  mul r0, r0, c4";
    char ps5[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  texm3x3pad   t1, t0_bx2\r\n"
        "  texm3x3pad   t2, t0_bx2\r\n"
        "  texm3x3vspec t3, t0_bx2\r\n"
        "\r\n"
        "  mov r0, t3";
    char ps6[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  tex t0\r\n"
        "\r\n"
        "  mov r0, t0.a";
    char ps7[] =
        "\r\n"
        "\tps.1.1\r\n"
        "\r\n"
        "\ttex t0\r\n"
        "\ttex t1\r\n"
        "\ttex t2\r\n"
        "\ttex t3\r\n"
        "\r\n"
        "\tdp3\t\tr1,\t\tt0_bx2,\tt2_bx2\r\n"
        "\tmad\t\tr0.rgb,\tr1,\t\tc6,\t\tc5\r\n"
        "\tmul_x2\tr0.rgb,\tr0,\t\tt3\r\n"
        "\t+mov\tr0.a,\tv0\r\n"
        "\t";
    char ps8[] =
        "\r\n"
        "\tps.1.1\r\n"
        "\r\n"
        "\ttex t0\r\n"
        "\ttex t1\r\n"
        "\ttex t2\r\n"
        "\ttex t3\r\n"
        "\r\n"
        "\tdp3_sat\tr1,\t\tt0_bx2,\tt2_bx2\r\n"
        "\tdp3_sat\tr0.rgb,\tt0_bx2,\tt1_bx2\r\n"
        "\t+mul\tr1.a,\tr1.a,\tr1.a\r\n"
        "\tmul\t\tr0.rgb,\tr0,\t\tt3\r\n"
        "\t+mul\tr1.a,\tr1.a,\tr1.a\r\n"
        "\tmul\t\tr1.a,\tr1.a,\tr1.a\r\n"
        "\tmad\t\tr0.rgb,\tr1.a,\tt3.a,\tr0\r\n"
        "\tmul\t\tr0.rgb,\tr0,\t\tv0\r\n"
        "\tmad_x2\tr0.rgb,\tt3,\t\tc5,\t\tr0\r\n"
        "\t+mov\tr0.a,\tv0\r\n"
        "\t";
    char ps9[] =
        "\r\n"
        "\tps.1.1\r\n"
        "\r\n"
        "\ttex t0\r\n"
        "\ttex t1\r\n"
        "\ttex t2\r\n"
        "\ttex t3\r\n"
        "\r\n"
        "\tdp3_sat\tr1,\t\tt0_bx2,\tt2_bx2\r\n"
        "\tdp3_sat\tr0.rgb,\tt0_bx2,\tt1_bx2\r\n"
        "\t+mul\tr1.a,\tr1.a,\tr1.a\r\n"
        "\tmul\t\tr0.rgb,\tr0,\t\tt3\r\n"
        "\t+mul\tr1.a,\tr1.a,\tr1.a\r\n"
        "\tmul\t\tr1.a,\tr1.a,\tr1.a\r\n"
        "\tmad\t\tr0.rgb,\tr1.a,\tt3.a,\tr0\r\n"
        "\tmul\t\tr0.rgb,\tr0,\t\tv0\r\n"
        "\tmad_x2\tr0.rgb,\tt3,\t\tv1,\t\tr0\r\n"
        "\t+mov\tr0.a,\tv0\r\n"
        "\t";
    char ps10[] =
        "\r\n"
        "  ps.1.1\r\n"
        "  def c1, 1.0f, 0.0f, 0.0f, 0.0f\r\n"
        "  def c2, 0.0f, 0.0f, 1.0f, 0.0f\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  texm3x2pad t1, t0_bx2\r\n"
        "  texm3x2tex t2, t0_bx2\r\n"
        "  tex t3\r\n"
        "\r\n"
        "  lrp\t\tr0,\t\tt3.a,\tc2,\t\tc1\r\n"
        "  dp3_sat\tr0,\t\tr0,\t\tt2\r\n"
        "  mul\t\tr0,\t\tr0,\t\tt3.a\r\n"
        "  mad\t\tr0,\t\tt3,\t\tt2.a,\tr0\r\n"
        "  mul\t\tr0,\t\tr0,\t\tv0\r\n"
        "  mad_x2\tr0.rgb,\tt3,\t\tc5,\t\tr0\r\n"
        "  +mov\t\tr0.a,\tv0\r\n";
    char ps11[] =
        "\r\n"
        "  ps.1.1\r\n"
        "  def c0, 0.5f, 0.5f, 0.5f, 1.0f\r\n"
        "  def c1, 1.0f, 0.0f, 0.0f, 0.0f\r\n"
        "  def c2, 0.0f, 0.0f, 1.0f, 0.0f\r\n"
        "  def c3, 0.5f, 0.5f, 0.5f, 0.0f\r\n"
        "  def c4, 0.1f, 0.1f, 0.4f, 1.0f\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  texm3x2pad t1, t0_bx2\r\n"
        "  texm3x2tex t2, t0_bx2\r\n"
        "  tex t3\r\n"
        "\r\n"
        "\tmov\t\tt3.rgb, c4\r\n"
        "  lrp\t\tr0, t3.a, c2, c1\r\n"
        "  dp3_sat\tr0, r0, t2\r\n"
        "  mul\t\tr0, r0, t3.a\r\n"
        "  mul_x2\t\tr0, r0, c3\r\n"
        "  mad\t\tr0, t3, t2.a, r0\r\n"
        "  mul_x2\t\tr0, r0, v0\r\n"
        "  mad\t\tr0, t3, c0, r0\r\n";
    char ps12[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  tex t1\r\n"
        "  tex t2\r\n"
        "  tex t3\r\n"
        "\r\n"
        "  dp3_sat\tr0, t0_bx2, t1_bx2\r\n"
        "  mad\t\tr0, r0, v0, c5\r\n"
        "  mul_x2\tr0, r0, t3\r\n";
    ID3DXBuffer *code;

    g_PShadere088b8 = 0;
    g_PShadere088bc = 0;
    g_PShadere0c990 = 0;
    g_PShadere0c970 = 0;
    g_PShadere0c96c = 0;
    g_PShadere0c954 = 0;
    g_PShadere0ca30 = 0;
    g_PShadere0ca2c = 0;
    g_PShadere088c0 = 0;
    g_PShadere08910 = 0;
    g_PShadere0c964 = 0;
    g_PShadere0c984 = 0;
    g_PShadere08924 = 0;
    g_PShadere088e0 = 0;
    if (!CAPSINT(g_ShaderCaps, 0x50))
        return;
    code = 0;
    D3DXAssembleShader(ps0, sizeof(ps0) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShadere088b8);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps2, sizeof(ps2) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShadere088bc);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps1, sizeof(ps1) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShadere0c990);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps3, sizeof(ps3) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShadere0c970);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps4, sizeof(ps4) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShadere0c96c);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps5, sizeof(ps5) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShadere0c954);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps6, sizeof(ps6) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShadere0ca30);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps7, sizeof(ps7) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShadere088c0);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps8, sizeof(ps8) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShadere08910);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps9, sizeof(ps9) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShadere0c964);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps10, sizeof(ps10) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShadere0c984);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps11, sizeof(ps11) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShadere08924);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps12, sizeof(ps12) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShadere088e0);
    code->Release();
}

// 0x533940 (near: retail keeps 0 and 2 in registers): the materials of the models that the shaders draw: colour
// materials, the materials of the permutations of two and three stages,
// and the materials that gpm.cpp's RestoreModelShaders gives to the
// shaders (0xe0c978, 0xe0ca34, 0xe088ac, 0xe08928, 0xe0ca58).
void RestoreShaderMaterials(void)
{
    GPERMDATA p;
    GSTAGEDESC d;

    g_ShaderMate0c968 = Ghw_NewColorMaterial(0x11, 0x120600);
    g_ShaderMate088cc = Ghw_NewColorMaterial(0x12, 0x120600);
    g_ShaderMate08914 = Ghw_NewColorMaterial(0x11, 0x120622);
    g_ShaderMate08920 = Ghw_NewColorMaterial(0x12, 0x120622);
    g_ShaderMate0c968->SetStage(0, 0x11, 2);
    g_ShaderMate088cc->SetStage(0, 0x11, 2);
    g_ShaderMate08914->SetStage(0, 0x11, 2);
    g_ShaderMate08920->SetStage(0, 0x11, 2);
    memset(&p, 0, sizeof(p));
    p.color[0] = 2;
    p.color[1] = 2;
    p.color[2] = 1;
    p.color[3] = 0;
    p.stage0.state[0] = 4;
    p.stage0.state[2] = 2;
    p.stage0.state[3] = 0;
    p.stage0.state[4] = 4;
    p.stage0.state[6] = 2;
    p.stage0.state[7] = 0;
    p.stage1.state[0] = 4;
    p.stage1.state[2] = 2;
    p.stage1.state[3] = 1;
    p.stage1.state[4] = 4;
    p.stage1.state[6] = 0x22;
    p.stage1.state[7] = 1;
    g_ShaderMate08900 = Ghw_NewColorStageMaterial(0x11, 1, 0, 0, (GPERM *)&p, 0x120000);
    g_ShaderMate088b0 = Ghw_NewColorStageMaterial(0x12, 1, 0, 0, (GPERM *)&p, 0x120000);
    p.color[3] = 1;
    p.color[1] = 2;
    p.color[2] = 2;
    g_ShaderMate0ca54 = Ghw_NewColorStageMaterial(0x11, 1, 0, 0, (GPERM *)&p, 0x120000);
    g_ShaderMate0889c = Ghw_NewColorStageMaterial(0x12, 1, 0, 0, (GPERM *)&p, 0x120000);
    g_ShaderMate08900->SetStage(0, 0x11, 2);
    g_ShaderMate08900->SetStage(1, 2, 0);
    g_ShaderMate088b0->SetStage(0, 0x11, 2);
    g_ShaderMate088b0->SetStage(1, 2, 0);
    g_ShaderMate0ca54->SetStage(0, 0x11, 2);
    g_ShaderMate0ca54->SetStage(1, 2, 0);
    g_ShaderMate0889c->SetStage(0, 0x11, 2);
    g_ShaderMate0889c->SetStage(1, 2, 0);
    memset(&d, 0, sizeof(d));
    d.color[0] = 3;
    d.color[1] = 9;
    d.color[2] = 1;
    d.color[3] = 1;
    d.stage0.state[0] = 2;
    d.stage0.state[2] = 2;
    d.stage0.state[3] = 0;
    d.stage0.state[4] = 2;
    d.stage0.state[6] = 2;
    d.stage0.state[7] = 0;
    d.stage1.state[0] = 4;
    d.stage1.state[2] = 2;
    d.stage1.state[3] = 1;
    d.stage1.state[4] = 7;
    d.stage1.state[6] = 2;
    d.stage1.state[7] = 1;
    d.stage2.state[0] = 2;
    d.stage2.state[2] = 1;
    d.stage2.state[3] = 1;
    d.stage2.state[4] = 7;
    d.stage2.state[6] = 0;
    d.stage2.state[7] = 1;
    g_VShadere0c978 = (DWORD)Ghw_NewStageMaterial2(0, 0, &d, 0x1100000);
    ((GMaterial *)g_VShadere0c978)->SetColors(8, 9, 0, 0);
    ((GMaterial *)g_VShadere0c978)->Set44(1, 0, 0, 0);
    ((GMaterial *)g_VShadere0c978)->SetStage(0, 0xc, 0xa);
    ((GMaterial *)g_VShadere0c978)->SetStage(1, 0xc, 0xb);
    g_VShadere0ca34 = (DWORD)Ghw_NewStageMaterial2(0, 0, &d, 0x1100000);
    ((GMaterial *)g_VShadere0ca34)->SetColors(8, 9, 0, 0);
    ((GMaterial *)g_VShadere0ca34)->Set44((BYTE *)0);
    ((GMaterial *)g_VShadere0ca34)->SetStage(0, 1, 0);
    ((GMaterial *)g_VShadere0ca34)->SetStage(1, 1, 0);
    g_VShadere088ac = (DWORD)Ghw_NewColorMaterial2(1, 0x19, 0x60630, 7);
    ((GMaterial *)g_VShadere088ac)->Set44(1, 0, 0, 0);
    ((GMaterial *)g_VShadere088ac)->SetStage(1, 0xc, 0xc);
    g_VShadere08928 = (DWORD)Ghw_NewColorMaterial2(1, 0x19, 0x60651, 2);
    ((GMaterial *)g_VShadere08928)->Set44(1, 0, 0, 0);
    ((GMaterial *)g_VShadere08928)->SetStage(1, 0xc, 0xc);
    g_VShadere0ca58 = (DWORD)Ghw_NewColorMaterial2(1, 0x19, 0x60630, 2);
    ((GMaterial *)g_VShadere0ca58)->Set44(1, 0, 0, 0);
    ((GMaterial *)g_VShadere0ca58)->SetStage(1, 0xc, 0xc);
}
