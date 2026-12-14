// vshaders.cpp -- the view of the menus and of the HUD (1024 x 768
// virtual units): its text and its frames, and the vertex shaders of the
// models (dp4).
// Reconstructed for dfsrc from dfbhd.exe (0x52ced0..0x533d20).

#include "dfint.h"
#include <stdlib.h>
#include <string.h>
#include "render.h"
#include "render1.h"
#include <d3dx8core.h>
#include "display.h"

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
DFDWORD g_VShadere088ac;                                       // 0xe088ac
DWORD g_VShadere0890c;                                       // 0xe0890c
DFDWORD g_VShadere08928;                                       // 0xe08928
DFDWORD g_VShadere0c978;                                       // 0xe0c978
DFDWORD g_VShadere0ca34;                                       // 0xe0ca34
DFDWORD g_VShadere0ca58;                                       // 0xe0ca58

// 0x52ced0: a point from the units of the view (1024 x 768) to pixels.
void ViewPoint(VIEWPORT *view, int *x, int *y)
{
#ifdef DFSRC_MODERN
    /* a wide screen: the HUD keeps its aspect at the edges (display.cpp) */
    display_HudPoint(VIEWW(view), VIEWH(view), x, y);
    return;
#endif
    *x = (VIEWW(view) * *x + 0x180) / 1024;
    *y = (VIEWH(view) * *y + 0x180) / 768;
}

// 0x52cf20: a point from pixels to the units of the view.
void ViewPointInv(VIEWPORT *view, int *x, int *y)
{
#ifdef DFSRC_MODERN
    display_HudPointInv(VIEWW(view), VIEWH(view), x, y);
    return;
#endif
    *x = (*x << 10) / VIEWW(view);
    *y = *y * 768 / VIEWH(view);
}

// 0x52cf50: a line in the units of the view (1024 x 768), clipped to
// them (Cohen-Sutherland) and drawn opaque in pixels.
void DrawViewLineB(VIEWPORT *view, int x0, int y0, int a0, int x1, int y1, int a1, int color)
{
    static RVERTS<2> s;
    RVERTEX *v = s.v;
    int c0, c1;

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
        if ((c0 ^ c1) & 8) {
            if (c0 & 8) {
                y0 += (0 - x0) * (y1 - y0) / (x1 - x0);
                x0 = 0;
            } else {
                y1 += (0 - x1) * (y0 - y1) / (x0 - x1);
                x1 = 0;
            }
        }
        if ((c0 ^ c1) & 4) {
            if (c0 & 4) {
                y0 += (0x3ff - x0) * (y1 - y0) / (x1 - x0);
                x0 = 0x3ff;
            } else {
                y1 += (0x3ff - x1) * (y0 - y1) / (x0 - x1);
                x1 = 0x3ff;
            }
        }
        c1 = 0;
        c0 = 0;
        if (y0 < 0)
            c0 = 2;
        if (y0 > 0x2ff)
            c0 |= 1;
        if (y1 < 0)
            c1 = 2;
        if (y1 > 0x2ff)
            c1 |= 1;
        if (c0 & c1)
            return;
        if ((c0 ^ c1) & 2) {
            if (c0 & 2) {
                x0 += (0 - y0) * (x1 - x0) / (y1 - y0);
                y0 = 0;
            } else {
                x1 += (0 - y1) * (x0 - x1) / (y0 - y1);
                y1 = 0;
            }
        }
        if ((c0 ^ c1) & 1) {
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
    if (x1 - x0 || y1 - y0) {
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

// 0x52d2a0: a line in the units of the view, clipped to the rectangle of
// the view, with the alpha alpha.
void DrawViewLineA(VIEWPORT *view, int x0, int y0, int x1, int y1, int color, int alpha)
{
    static RVERTS<2> s;
    RVERTEX *v = s.v;
    int c0, c1;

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
        if ((c0 ^ c1) & 8) {
            if (c0 & 8) {
                y0 += (VIEWCLIP(view)[0] - x0) * (y1 - y0) / (x1 - x0);
                x0 = VIEWCLIP(view)[0];
            } else {
                y1 += (VIEWCLIP(view)[0] - x1) * (y0 - y1) / (x0 - x1);
                x1 = VIEWCLIP(view)[0];
            }
        }
        if ((c0 ^ c1) & 4) {
            if (c0 & 4) {
                y0 += (VIEWCLIP(view)[2] - x0) * (y1 - y0) / (x1 - x0);
                x0 = VIEWCLIP(view)[2];
            } else {
                y1 += (VIEWCLIP(view)[2] - x1) * (y0 - y1) / (x0 - x1);
                x1 = VIEWCLIP(view)[2];
            }
        }
        c0 = 0;
        c1 = 0;
        if (y0 < VIEWCLIP(view)[1])
            c0 = 2;
        if (y0 > VIEWCLIP(view)[3])
            c0 |= 1;
        if (y1 < VIEWCLIP(view)[1])
            c1 = 2;
        if (y1 > VIEWCLIP(view)[3])
            c1 |= 1;
        if (c0 & c1)
            return;
        if ((c0 ^ c1) & 2) {
            if (c0 & 2) {
                x0 += (VIEWCLIP(view)[1] - y0) * (x1 - x0) / (y1 - y0);
                y0 = VIEWCLIP(view)[1];
            } else {
                x1 += (VIEWCLIP(view)[1] - y1) * (x0 - x1) / (y0 - y1);
                y1 = VIEWCLIP(view)[1];
            }
        }
        if ((c0 ^ c1) & 1) {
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
    if (x1 - x0 || y1 - y0) {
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
// (Cohen-Sutherland). The source has no local for "c0 ^ c1": it writes
// the expression in each test (VC6 computes it one time). The two
// outcodes get their zeros together before the tests of the second
// pass. Thus VC6 keeps c1 in a scratch register and c0 in its stack
// slot, as retail does. GColor(color) pushes the colour as a register,
// and the test "x1 - x0 || y1 - y0" subtracts.
void DrawViewLine(VIEWPORT *view, int x0, int y0, int a0, int x1, int y1, int a1, int color)
{
    static GVERTEX v;
    int c0, c1;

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
    if (c1 | c0) {
        if ((c0 ^ c1) & 8) {
            if (c0 & 8) {
                y0 += (VIEWCLIP(view)[0] - x0) * (y1 - y0) / (x1 - x0);
                x0 = VIEWCLIP(view)[0];
            } else {
                y1 += (VIEWCLIP(view)[0] - x1) * (y0 - y1) / (x0 - x1);
                x1 = VIEWCLIP(view)[0];
            }
        }
        if ((c0 ^ c1) & 4) {
            if (c0 & 4) {
                y0 += (VIEWCLIP(view)[2] - x0) * (y1 - y0) / (x1 - x0);
                x0 = VIEWCLIP(view)[2];
            } else {
                y1 += (VIEWCLIP(view)[2] - x1) * (y0 - y1) / (x0 - x1);
                x1 = VIEWCLIP(view)[2];
            }
        }
        c0 = 0;
        c1 = 0;
        if (y0 < VIEWCLIP(view)[1])
            c0 = 2;
        if (y0 > VIEWCLIP(view)[3])
            c0 |= 1;
        if (y1 < VIEWCLIP(view)[1])
            c1 = 2;
        if (y1 > VIEWCLIP(view)[3])
            c1 |= 1;
        if (c0 & c1)
            return;
        if ((c0 ^ c1) & 2) {
            if (c0 & 2) {
                x0 += (VIEWCLIP(view)[1] - y0) * (x1 - x0) / (y1 - y0);
                y0 = VIEWCLIP(view)[1];
            } else {
                x1 += (VIEWCLIP(view)[1] - y1) * (x0 - x1) / (y0 - y1);
                y1 = VIEWCLIP(view)[1];
            }
        }
        if ((c0 ^ c1) & 1) {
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
        Ghw_SetColor(GColor(color));
        Ghw_LineXY(x0, y0, x1, y1);
    }
}

// 0x52d850: DrawViewLine again (its own static
// vertex).
void DrawViewLineC(VIEWPORT *view, int x0, int y0, int a0, int x1, int y1, int a1, int color)
{
    static GVERTEX v;
    int c0, c1;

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
        if ((c0 ^ c1) & 8) {
            if (c0 & 8) {
                y0 += (VIEWCLIP(view)[0] - x0) * (y1 - y0) / (x1 - x0);
                x0 = VIEWCLIP(view)[0];
            } else {
                y1 += (VIEWCLIP(view)[0] - x1) * (y0 - y1) / (x0 - x1);
                x1 = VIEWCLIP(view)[0];
            }
        }
        if ((c0 ^ c1) & 4) {
            if (c0 & 4) {
                y0 += (VIEWCLIP(view)[2] - x0) * (y1 - y0) / (x1 - x0);
                x0 = VIEWCLIP(view)[2];
            } else {
                y1 += (VIEWCLIP(view)[2] - x1) * (y0 - y1) / (x0 - x1);
                x1 = VIEWCLIP(view)[2];
            }
        }
        c0 = 0;
        c1 = 0;
        if (y0 < VIEWCLIP(view)[1])
            c0 = 2;
        if (y0 > VIEWCLIP(view)[3])
            c0 |= 1;
        if (y1 < VIEWCLIP(view)[1])
            c1 = 2;
        if (y1 > VIEWCLIP(view)[3])
            c1 |= 1;
        if (c0 & c1)
            return;
        if ((c0 ^ c1) & 2) {
            if (c0 & 2) {
                x0 += (VIEWCLIP(view)[1] - y0) * (x1 - x0) / (y1 - y0);
                y0 = VIEWCLIP(view)[1];
            } else {
                x1 += (VIEWCLIP(view)[1] - y1) * (x0 - x1) / (y0 - y1);
                y1 = VIEWCLIP(view)[1];
            }
        }
        if ((c0 ^ c1) & 1) {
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
        Ghw_SetColor(GColor(color));
        Ghw_LineXY(x0, y0, x1, y1);
    }
}

// 0x52daa0: a line in pixels, clipped to the rectangle of the view, with
// the alpha alpha.
void DrawViewLineD(VIEWPORT *view, int x0, int y0, int x1, int y1, int color, int alpha)
{
    static RVERTS<2> s;
    RVERTEX *v = s.v;
    int c0, c1;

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
        if ((c0 ^ c1) & 8) {
            if (c0 & 8) {
                y0 += (VIEWCLIP(view)[0] - x0) * (y1 - y0) / (x1 - x0);
                x0 = VIEWCLIP(view)[0];
            } else {
                y1 += (VIEWCLIP(view)[0] - x1) * (y0 - y1) / (x0 - x1);
                x1 = VIEWCLIP(view)[0];
            }
        }
        if ((c0 ^ c1) & 4) {
            if (c0 & 4) {
                y0 += (VIEWCLIP(view)[2] - x0) * (y1 - y0) / (x1 - x0);
                x0 = VIEWCLIP(view)[2];
            } else {
                y1 += (VIEWCLIP(view)[2] - x1) * (y0 - y1) / (x0 - x1);
                x1 = VIEWCLIP(view)[2];
            }
        }
        c0 = 0;
        c1 = 0;
        if (y0 < VIEWCLIP(view)[1])
            c0 = 2;
        if (y0 > VIEWCLIP(view)[3])
            c0 |= 1;
        if (y1 < VIEWCLIP(view)[1])
            c1 = 2;
        if (y1 > VIEWCLIP(view)[3])
            c1 |= 1;
        if (c0 & c1)
            return;
        if ((c0 ^ c1) & 2) {
            if (c0 & 2) {
                x0 += (VIEWCLIP(view)[1] - y0) * (x1 - x0) / (y1 - y0);
                y0 = VIEWCLIP(view)[1];
            } else {
                x1 += (VIEWCLIP(view)[1] - y1) * (x0 - x1) / (y0 - y1);
                y1 = VIEWCLIP(view)[1];
            }
        }
        if ((c0 ^ c1) & 1) {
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
#ifdef DFSRC_MODERN
    display_HudPoint(VIEWW(view), VIEWH(view), &x, &y);
#else
    y = (VIEWH(view) * y + 0x180) / 768;
    x = (x * VIEWW(view) + 0x180) / 1024;
#endif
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
#ifdef DFSRC_MODERN
    display_HudPoint(VIEWW(view), VIEWH(view), &x, &y);
#else
    y = (VIEWH(view) * y + 0x180) / 768;
    x = (VIEWW(view) * x + 0x180) / 1024;
#endif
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
#ifdef DFSRC_MODERN
    display_HudPoint(VIEWW(view), VIEWH(view), &x, &y);
#else
    y = (VIEWH(view) * y + 0x180) / 768;
    x = (x * VIEWW(view) + 0x180) / 1024;
#endif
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
#ifdef DFSRC_NOASM
    n = dfsrc_isqrt(n);
#else
    __asm {
        fild n
        fsqrt
        fistp n
    }
#endif
    return n;
}

// 0x52e0a0 (near: the stack slots of the inline FixedMul and ViewSqrt;
// retail keeps j and the angle in memory. In the outline loop retail
// keeps rs in esi (loaded again from its slot at the top of each pass)
// and copies it to a slot of its own for the first FixedMul; rc is used
// from its slot. Ours uses rs and rc from their slots and keeps 0 in
// esi. Retail has the sine in the slot of c and the cosine at -4; ours
// has them exchanged. Tried: one local for rs and rc, "r << 16" as the
// argument of the first FixedMul, an unsigned rs): a circle of the view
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
        n = (int)(c->radius * 4.188793f);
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

// The text of a vertex shader while it is assembled (0x4000 bytes).
char g_ShaderText[0x4000];                                   // 0xe08934

// 0x52e830: assembles the vertex
// shaders (vs.1.1) of the models from parts of their text and makes them:
// the shaders of the first group with the declaration of one stream, the
// shaders of the second group (two of each: without and with the
// tangents), and the fixed function shaders. The parts that depend on the
// fog (g_unke0c95c, g_unke0c960) are selected first.
void InitVertexShaders(void)
{
    IDirect3DDevice8 *dev;
    int sw1;
    int sw2;
    DWORD u1;
    DWORD u2;
    DWORD u3;
    char *p;
    char *q;
    DWORD *decl;
    int i;
    LPD3DXBUFFER b30, b34, b38, b3c, b40, b44, b48, b4c, b50, b54, b58, b60, b64, b68, b6c, b70, bc0, bc4, bc8, bd0, bd4, bd8, bdc, be0, be4, be8, bec, bf0, bf4, bfc, b100, b104, b108;
    D3DCAPS8 caps;

    dev = Ghw_GetDevice();
    memset(&caps, 0, sizeof(caps));
    dev->GetDeviceCaps(&caps);
    if (!CAPSINT(g_ShaderCaps, 0x48)) {
        sw1 = 1;
        sw2 = 1;
        u1 = 0x10;
        u2 = 0x10;
        u3 = 0x10;
    } else {
        u2 = 0;
        sw2 = 0;
        if (CAPSINT(g_ShaderCaps, 0x4c)) {
            sw1 = 0;
            u1 = 0;
        } else {
            sw1 = 1;
            u1 = 0x10;
        }
        u3 = CAPSINT(g_ShaderCaps, 0x54) ? 0 : 0x10;
    }
    {
        DWORD dbc[] = { 0x20000000, 0x40020000, 0x40020003, 0x40010007, 0x40010008, 0x40020009, 0x4002000a, 0xffffffff };
        DWORD d1a8[] = { 0x20000000, 0x40020000, 0x40020001, 0x40040002, 0x40020003, 0x40010007, 0x40010008, 0xffffffff };
        DWORD d188[] = { 0x20000000, 0x40020000, 0x40020001, 0x40050002, 0x40020003, 0x40010007, 0x40010008, 0xffffffff };
        DWORD d1f8[] = { 0x20000000, 0x40020000, 0x40020001, 0x40040002, 0x40020003, 0x40010007, 0x40010008, 0x40020009, 0x4002000a, 0xffffffff };
        DWORD d1d0[] = { 0x20000000, 0x40020000, 0x40020001, 0x40050002, 0x40020003, 0x40010007, 0x40010008, 0x40020009, 0x4002000a, 0xffffffff };
        char s1c[] =
            "\r\n"
            "\tvs.1.1\r\n";
        char s28[] =
            "\r\n"
            "\tvs.1.1\r\n";
        char safc[] =
            "\r\n"
            "\tmul\t\t\tr9,\t\tv2,\t\tc9.xxxx\r\n"
            "\tadd\t\t\tr8.w,\tv1.x,\tv1.y\r\n"
            "\tadd\t\t\tr8.z,\tr8.w,\tv1.z\r\n"
            "\tsub\t\t\tr8.x,\tc9.y,\tr8.z\r\n"
            "\tmov\t\t\ta0.x,\tr9.z\r\n"
            "\tm4x3\t\tr0,\t\tv0,\t\tc[ a0.x + 32 ]\r\n"
            "\tm3x3\t\tr11,\tv3,\t\tc[ a0.x + 32 ]\r\n"
            "\tmov\t\t\ta0.x,\tr9.y\r\n"
            "\tm4x3\t\tr1,\t\tv0,\t\tc[ a0.x + 32 ]\r\n"
            "\tmov\t\t\ta0.x,\tr9.x\r\n"
            "\tm4x3\t\tr2,\t\tv0,\t\tc[ a0.x + 32 ]\r\n"
            "\tmov\t\t\ta0.x,\tr9.w\r\n"
            "\tm4x3\t\tr3,\t\tv0,\t\tc[ a0.x + 32 ]\r\n"
            "\tmul r4.xyz,\tr0,  v1.xxxx\r\n"
            "\tmad r5.xyz,\tr1,  v1.yyyy,\tr4\r\n"
            "\tmad r4.xyz,\tr2,  v1.zzzz,\tr5\r\n"
            "\tmad r10.xyz,\tr3,  r8.xxxx,\tr4\r\n"
            "\tmov r10.w,\tc10.z\r\n"
            "\tm4x4 oPos,\tr10,\tc0";
        char s318[] =
            "\r\n"
            "\tmov\t\toD0.xyz,\tr7\r\n"
            "\tmov\t\toD0.w,\t\tc18.w";
        char sbb4[] =
            "\r\n"
            "\tmad\t\tr2.x,\tr11.y,\tc10.y,\tc10.y\r\n"
            "\tsub\t\tr2.y,\tc10.z,\tr2.x\r\n"
            "\tmul\t\tr3,\t\tr2.x,\tc12\r\n"
            "\tmad\t\tr3,\t\tr2.y,\tc11,\tr3\r\n"
            "\tdp3\t\tr4,\t\tr11,\t-c[16]\r\n"
            "\tmax\t\tr4,\t\tr4,\t\tc10.xxxx\r\n"
            "\tmad\t\tr7,\t\tr4,\t\tc15,\tr3";
        char s150c[] =
            "\r\n"
            "\tadd\t\tr5.xyz,\tr10.xyz,\t-c[21].xyz\r\n"
            "\tdp3\t\tr6.w,\tr5.xyz,\t\tr5.xyz\r\n"
            "\trsq\t\tr5.w,\tr6.w\r\n"
            "\tmul\t\tr5.xyz,\tr5,\t\t\tr5.w\r\n"
            "\tdst\t\tr6,\t\tr6.wwww,\tr5.wwww\r\n"
            "\tdp3\t\tr6.w,\tr6,\t\t\tc[23]\r\n"
            "\trcp\t\tr5.w,\tr6.w\r\n"
            "\tdp3\t\tr4,\t\tr5,\t\t\t-r11\r\n"
            "\tmax\t\tr4,\t\tr4,\t\t\tc10.xxxx\r\n"
            "\tmul\t\tr4,\t\tr4,\t\t\tr5.w\r\n"
            "\tmad\t\tr7,\t\tr4,\t\t\tc[22],\t\tr7";
        char s1958[] =
            "\r\n"
            "\tadd\t\tr5.xyz,\tr10.xyz,\t-c[24].xyz\r\n"
            "\tdp3\t\tr6.w,\tr5.xyz,\t\tr5.xyz\r\n"
            "\trsq\t\tr5.w,\tr6.w\r\n"
            "\tmul\t\tr5.xyz,\tr5,\t\t\tr5.w\r\n"
            "\tdst\t\tr6,\t\tr6.wwww,\tr5.wwww\r\n"
            "\tdp3\t\tr6.w,\tr6,\t\t\tc[26]\r\n"
            "\trcp\t\tr5.w,\tr6.w\r\n"
            "\tdp3\t\tr4,\t\tr5,\t\t\t-r11\r\n"
            "\tmax\t\tr4,\t\tr4,\t\t\tc10.xxxx\r\n"
            "\tmul\t\tr4,\t\tr4,\t\t\tr5.w\r\n"
            "\tmad\t\tr7,\t\tr4,\t\t\tc[25],\t\tr7";
        char s2114[] =
            "\r\n"
            "\tadd\t\tr5.xyz,\tr10.xyz,\t-c[27].xyz\r\n"
            "\tdp3\t\tr6.w,\tr5.xyz,\t\tr5.xyz\r\n"
            "\trsq\t\tr5.w,\tr6.w\r\n"
            "\tmul\t\tr5.xyz,\tr5,\t\t\tr5.w\r\n"
            "\tdst\t\tr6,\t\tr6.wwww,\tr5.wwww\r\n"
            "\tdp3\t\tr6.w,\tr6,\t\t\tc[29]\r\n"
            "\trcp\t\tr5.w,\tr6.w\r\n"
            "\tdp3\t\tr4,\t\tr5,\t\t\t-r11\r\n"
            "\tmax\t\tr4,\t\tr4,\t\t\tc10.xxxx\r\n"
            "\tmul\t\tr4,\t\tr4,\t\t\tr5.w\r\n"
            "\tmad\t\tr7,\t\tr4,\t\t\tc[28],\t\tr7";
        char s808[] =
            "\r\n"
            "\tmad\t\tr2.x,\tr11.y,\tc10.y,\tc10.y\r\n"
            "\tsub\t\tr2.y,\tc10.z,\tr2.x\r\n"
            "\tmul\t\tr3,\t\tr2.x,\tc12\r\n"
            "\tmad\t\tr3,\t\tr2.y,\tc11,\tr3\r\n"
            "\tmov\t\toD1,\tr3";
        char sd34[] =
            "\r\n"
            "\tmov\t\tr4,\t\t-c16\r\n"
            "\tmov\t\ta0.x,\tr9.x\r\n"
            "\tmul\t\tr3,\t\tr4.x,\t\tc[a0.x + 32]\r\n"
            "\tmad\t\tr3,\t\tr4.y,\t\tc[a0.x + 33],\tr3\r\n"
            "\tmad\t\tr3,\t\tr4.z,\t\tc[a0.x + 34],\tr3\r\n"
            "\tmul\t\tr3.xyz,\tr3.xyz,\tc14.xyz";
        char s1268[] =
            "\r\n"
            "\tmov\t\ta0.x,\tr9.x\r\n"
            "\tmov\t\tr4,\t\tc[a0.x + 35]\r\n"
            "\tdp3\t\tr3.x,\t-v9.xyz,\tr4\r\n"
            "\tdp3\t\tr3.y,\tv10.xyz,\tr4\r\n"
            "\tdp3\t\tr3.z,\t-v3.xyz,\tr4\r\n"
            "\tdp3\t\tr3.w,\tr3.xyz,\tr3.xyz\r\n"
            "\trsq\t\tr3.w,\tr3.w\r\n"
            "\tmul\t\tr3.xyz, r3.xyz,\tr3.w";
        char s22a4[] =
            "\r\n"
            "\tadd\t\tr5.xyz, -r10.xyz,\tc[17].xyz\r\n"
            "\tmul\t\tr6,\t\tr5.x,\t\tc[a0.x + 32]\r\n"
            "\tmad\t\tr6,\t\tr5.y,\t\tc[a0.x + 33],\tr6\r\n"
            "\tmad\t\tr6,\t\tr5.z,\t\tc[a0.x + 34],\tr6\r\n"
            "\tdp3\t\tr5.x,\t-v9.xyz,\tr6\r\n"
            "\tdp3\t\tr5.y,\tv10.xyz,\tr6\r\n"
            "\tdp3\t\tr5.z,\t-v3.xyz,\tr6\r\n"
            "\tdp3\t\tr5.w,\tr5.xyz,\t\tr5.xyz\r\n"
            "\trsq\t\tr5.w,\tr5.w\r\n"
            "\tmul\t\tr5.xyz, r5.xyz,\t\tr5.w\r\n"
            "\tadd\t\tr6.xyz,\t-r5.xyz,\t\tr3.xyz\r\n"
            "\tdp3\t\tr6.w,\tr6.xyz,\t\tr6.xyz\r\n"
            "\trsq\t\tr6.w,\tr6.w\r\n"
            "\tmul\t\tr6.xyz, r6.xyz,\t\tr6.w";
        char s1c4c[] =
            "\r\n"
            "\tmov\t\ta0.x,\tr9.x\r\n"
            "\tadd\t\tr4.xyz,\t-v0.xyz,\tc[a0.x + 35]\r\n"
            "\tdp3\t\tr3.x,\tv9.xyz,\t\tr4\r\n"
            "\tdp3\t\tr3.y,\t-v10.xyz,\tr4\r\n"
            "\tdp3\t\tr3.z,\tv3.xyz,\t\tr4\r\n"
            "\tdp3\t\tr3.w,\tr3.xyz,\t\tr3.xyz\r\n"
            "\trsq\t\tr3.w,\tr3.w\r\n"
            "\tmul\t\tr3.xyz,\tr3,\t\t\tr3.w\r\n"
            "\tdp3\t\tr6.w,\tr4.xyz,\t\tr4.xyz\r\n"
            "\trsq\t\tr3.w,\tr6.w\r\n"
            "\tdst\t\tr6,\t\tr6.wwww,\tr3.wwww\r\n"
            "\tdp3\t\tr6.w,\tr6,\t\t\tc[23]\r\n"
            "\trcp\t\tr3.w,\tr6.w";
        char s15f4[] =
            "\r\n"
            "\tmov\t\ta0.x,\tr9.x\r\n"
            "\tadd\t\tr3.xyz,\t-v0.xyz,\tc[a0.x + 35]\r\n"
            "\tmul\t\tr3.xyz,\tr3.xyz,\tc14.xyz\r\n"
            "\tdp3\t\tr6.w,\tr3.xyz,\t\tr3.xyz\r\n"
            "\trsq\t\tr3.w,\tr6.w\r\n"
            "\tmul\t\tr3.xyz,\tr3,\t\t\tr3.w\r\n"
            "\tdst\t\tr6,\t\tr6.wwww,\tr3.wwww\r\n"
            "\tdp3\t\tr6.w,\tr6,\t\t\tc[23]\r\n"
            "\trcp\t\tr3.w,\tr6.w";
        char s6dc[] =
            "\r\n"
            "\tadd\t\tr5.xyz, -r10.xyz,\tc[17].xyz\r\n"
            "\tdp3\t\tr5.w,\tr5.xyz,\t\tr5.xyz\r\n"
            "\trsq\t\tr5.w,\tr5.w\r\n"
            "\tmul\t\tr5.xyz, r5.xyz,\t\tr5.w";
        char s66c[] =
            "\r\n"
            "\tmov\t\tr6,\t\tc[a0.x + 33]\r\n"
            "\tmul\t\tr6.xyz,\tr6.xyz,\tc14.xyz";
        char s178c[] =
            "\r\n"
            "\tadd\t\tr5.xyz,\tr5.xyz,\t-c[16].xyz\r\n"
            "\tmul\t\tr6,\t\tr5.x,\tc[a0.x + 32]\r\n"
            "\tmad\t\tr6,\t\tr5.y,\tc[a0.x + 33],\tr6\r\n"
            "\tmad\t\tr6,\t\tr5.z,\tc[a0.x + 34],\tr6\r\n"
            "\tmul\t\tr6.xyz,\tr6.xyz,\tc14.xyz\r\n"
            "\tdp3\t\tr6.w,\tr6.xyz, r6.xyz\r\n"
            "\trsq\t\tr6.w,\tr6.w\r\n"
            "\tmul\t\tr6.xyz, r6.xyz, r6.w";
        char s1edc[] =
            "\r\n"
            "\tmul\t\tr6,\t\tr5.x,\tc[a0.x + 32]\r\n"
            "\tmad\t\tr6,\t\tr5.y,\tc[a0.x + 33],\tr6\r\n"
            "\tmad\t\tr6,\t\tr5.z,\tc[a0.x + 34],\tr6\r\n"
            "\tmul\t\tr6.xyz,\tr6.xyz,\tc14.xyz\r\n"
            "\tadd\t\tr6.xyz,\tr6.xyz,\tr3.xyz\r\n"
            "\tdp3\t\tr6.w,\tr6.xyz, r6.xyz\r\n"
            "\trsq\t\tr6.w,\tr6.w\r\n"
            "\tmul\t\tr6.xyz, r6.xyz, r6.w";
        char s88[] =
            "\r\n"
            "\tm4x4\toPos,\tv0,\tc0";
        char s4b8[] =
            "\r\n"
            "\tdp3\t\tr0.x,\t-v3,\tc[4]\r\n"
            "\tdp3\t\tr0.y,\t-v3,\tc[5]\r\n"
            "\tdp3\t\tr0.z,\t-v3,\tc[6]\r\n"
            "\tdp3\t\tr1.x,\t-v9,\tc[4]\r\n"
            "\tdp3\t\tr1.y,\t-v9,\tc[5]\r\n"
            "\tdp3\t\tr1.z,\t-v9,\tc[6]\r\n"
            "\tdp3\t\tr2.x,\tv10,\tc[4]\r\n"
            "\tdp3\t\tr2.y,\tv10,\tc[5]\r\n"
            "\tdp3\t\tr2.z,\tv10,\tc[6]";
        char s57c[] =
            "\r\n"
            "\tdp3\t\tr3.x,\tr1.xyz,\tc16\r\n"
            "\tdp3\t\tr3.y,\tr2.xyz,\tc16\r\n"
            "\tdp3\t\tr3.z,\tr0.xyz,\tc16\r\n"
            "\tdp3\t\tr3.w,\tr3.xyz,\tr3.xyz\r\n"
            "\trsq\t\tr3.w,\tr3.w\r\n"
            "\tmul\t\tr3.xyz, r3.xyz,\tr3.w";
        char s11a4[] =
            "\r\n"
            "\tmov\t\tr3.x,\t-r1.y\r\n"
            "\tmov\t\tr3.y,\t-r2.y\r\n"
            "\tmov\t\tr3.z,\t-r0.y\r\n"
            "\tdp3\t\tr3.w,\tr3.xyz,\tr3.xyz\r\n"
            "\trsq\t\tr3.w,\tr3.w\r\n"
            "\tmul\t\tr3.xyz, r3.xyz,\tr3.w";
        char sc88[] =
            "\r\n"
            "\tmov\t\tr4,\t\t-c16\r\n"
            "\tmul\t\tr3,\t\tr4.x,\t\tc[4]\r\n"
            "\tmad\t\tr3,\t\tr4.y,\t\tc[5],\tr3\r\n"
            "\tmad\t\tr3,\t\tr4.z,\t\tc[6],\tr3\r\n"
            "\tmul\t\tr3.xyz,\tr3.xyz,\tc14.xyz";
        char s2828[] =
            "\r\n"
            "\tdp4\t\tr4.x,\tv0,\tc[4]\r\n"
            "\tdp4\t\tr4.y,\tv0,\tc[5]\r\n"
            "\tdp4\t\tr4.z,\tv0,\tc[6]\r\n"
            "\tadd\t\tr5.xyz,\tr4.xyz,\t-c[21].xyz\r\n"
            "\tdp3\t\tr6.w,\tr5.xyz,\t\tr5.xyz\r\n"
            "\trsq\t\tr5.w,\tr6.w\r\n"
            "\tdst\t\tr6,\t\tr6.wwww,\tr5.wwww\r\n"
            "\tdp3\t\tr6.w,\tr6,\t\t\tc[23]\r\n"
            "\trcp\t\tr5.w,\tr6.w\r\n"
            "\tdp3\t\tr3.x,\tr1.xyz,\t\tr5\r\n"
            "\tdp3\t\tr3.y,\tr2.xyz,\t\tr5\r\n"
            "\tdp3\t\tr3.z,\tr0.xyz,\t\tr5\r\n"
            "\tdp3\t\tr3.w,\tr3.xyz,\t\tr3.xyz\r\n"
            "\trsq\t\tr3.w,\tr3.w\r\n"
            "\tmul\t\tr3.w,\tr3.w,\t\tc16.w\r\n"
            "\tmul\t\tr3.xyz, r3.xyz,\t\tr3.w\r\n"
            "\tmul\t\tr3.xyz, r3.xyz,\t\tr5.w";
        char s1dec[] =
            "\r\n"
            "\tdp4\t\tr4.x,\tv0,\tc[4]\r\n"
            "\tdp4\t\tr4.y,\tv0,\tc[5]\r\n"
            "\tdp4\t\tr4.z,\tv0,\tc[6]\r\n"
            "\tadd\t\tr5.xyz, r4.xyz, -c[21].xyz\r\n"
            "\tdp3\t\tr6.w,\tr5.xyz,\t\tr5.xyz\r\n"
            "\trsq\t\tr5.w,\tr6.w\r\n"
            "\tdst\t\tr6,\t\tr6.wwww,\tr5.wwww\r\n"
            "\tdp3\t\tr6.w,\tr6,\t\t\tc[23]\r\n"
            "\trcp\t\tr5.w,\tr6.w\r\n"
            "\tdp3\t\tr3.x,\tr1.xyz,\t\tr5\r\n"
            "\tdp3\t\tr3.y,\tr2.xyz,\t\tr5\r\n"
            "\tdp3\t\tr3.z,\tr0.xyz,\t\tr5\r\n"
            "\tdp3\t\tr3.w,\tr3.xyz,\t\tr3.xyz\r\n"
            "\trsq\t\tr3.w,\tr3.w\r\n"
            "\tmul\t\tr3.w,\tr3.w,\t\tc16.w\r\n"
            "\tmul\t\tr3.xyz, r3.xyz,\t\tr3.w\r\n"
            "\tmov\t\tr3.w,\tr5.w";
        char s2ec[] =
            "\r\n"
            "\tmad\t\tr3,\t\tr3,\t\tc10.y,\tc10.y\r\n"
            "\tmov\t\tr3.w,\tc10.z\r\n"
            "\tmov\t\toD0,\tr3";
        char s868[] =
            "\r\n"
            "\tmul\t\tr3.xyz,\tr3.xyz,\tr3.w\r\n"
            "\tmad\t\tr3,\t\tr3,\t\tc10.y,\tc10.y\r\n"
            "\tmov\t\tr3.w,\tc10.z\r\n"
            "\tmov\t\toD0,\tr3";
        char s3e8[] =
            "\r\n"
            "\tmov\t\toD0.xyz,\tr3.w";
        char s130[] =
            "\r\n"
            "\tmov\t\toD0,\tc10.y";
        char s2a8[] =
            "\r\n"
            "\tmov\t\toD0.xyz,\tc15\r\n"
            "\tmov\t\toD0.w,\t\tc18.w";
        char s183c[] =
            "\r\n"
            "\tmov\t\tr4,\t\tc[a0.x + 35]\r\n"
            "\tdp3\t\tr3,\t\t-v3.xyz,\tr4\r\n"
            "\tmad\t\tr3,\t\tr3,\t\t\tc13.x,\t\tc13.y\r\n"
            "\tmax\t\tr3,\t\tr3,\t\t\tc10.x\r\n"
            "\tmin\t\tr3,\t\tr3,\t\t\tc10.z\r\n"
            "\tmul\t\toD0.xyz,\tr3,\t\tc15\r\n"
            "\tmov\t\toD0.w,\t\tc18.w";
        char s250[] =
            "\r\n"
            "\tmul\t\toD0,\tc22,\tr3.w";
        char s267c[] =
            "\r\n"
            "\tdp4\t\tr4.x,\tv0,\t\tc[4]\r\n"
            "\tdp4\t\tr4.y,\tv0,\t\tc[5]\r\n"
            "\tdp4\t\tr4.z,\tv0,\t\tc[6]\r\n"
            "\tadd\t\tr5.xyz, -r4.xyz,\tc[17].xyz\r\n"
            "\tdp3\t\tr5.w,\tr5.xyz,\t\tr5.xyz\r\n"
            "\trsq\t\tr5.w,\tr5.w\r\n"
            "\tmul\t\tr5.xyz, r5.xyz,\t\tr5.w\r\n"
            "\tm3x3\tr6,\t\tv3,\t\tc[40]\r\n"
            "\tdp3\t\tr6.w,\tr6.xyz,\t\tr6.xyz\r\n"
            "\trsq\t\tr6.w,\tr6.w\r\n"
            "\tmul\t\tr6.xyz, r6.xyz,\t\tr6.w\r\n"
            "\tdp3\t\tr4,\t\tr5.xyz,\t\tr6.xyz\r\n"
            "\tmax\t\tr4,\t\tr4,\t\t\t-r4\r\n"
            "\tmul\t\toD0,\tr4,\t\t\tr4";
        char s1ff8[] =
            "\r\n"
            "\tadd\t\tr5.xyz,\tr4.xyz,\t-c[21].xyz\r\n"
            "\tdp3\t\tr6.w,\tr5.xyz,\t\tr5.xyz\r\n"
            "\trsq\t\tr5.w,\tr6.w\r\n"
            "\tmul\t\tr5.xyz,\tr5,\t\t\tr5.w\r\n"
            "\tdst\t\tr6,\t\tr6.wwww,\tr5.wwww\r\n"
            "\tdp3\t\tr6.w,\tr6,\t\t\tc[23]\r\n"
            "\trcp\t\tr5.w,\tr6.w\r\n"
            "\tdp3\t\tr4,\t\tr5,\t\t\t-v3\r\n"
            "\tmax\t\tr4,\t\tr4,\t\t\tc10.xxxx\r\n"
            "\tmul\t\tr4,\t\tr4,\t\t\tr5.w\r\n"
            "\tmad\t\tr7,\t\tr4,\t\t\tc[22],\t\tr7";
        char s154[] =
            "\r\n"
            "\tmov\t\tr7, c10.z";
        char s168[] =
            "\r\n"
            "\tmov oD0, c10.x";
        char s4e4[] =
            "\r\n"
            "\tmov\t\toD0.xyz,\tr7\r\n"
            "\tmov\t\toD0.w,\t\tc18.w";
        char sfdc[] =
            "\r\n"
            "\tdp3\t\tr1.y,\tv3,\tc[5]\r\n"
            "\tmad\t\tr2.x,\tr1.y,\tc10.y,\tc10.y\r\n"
            "\tsub\t\tr2.y,\tc10.z,\tr2.x\r\n"
            "\tmul\t\tr3,\t\tr2.x,\tc12\r\n"
            "\tmad\t\tr3,\t\tr2.y,\tc11,\tr3\r\n"
            "\tmov\t\toD1,\tr3";
        char s106c[] =
            "\r\n"
            "\tdp3\t\tr1.y,\tv3,\tc[5]\r\n"
            "\tmad\t\tr2.x,\tr1.y,\tc10.y,\tc10.y\r\n"
            "\tsub\t\tr2.y,\tc10.z,\tr2.x\r\n"
            "\tmul\t\tr3,\t\tr2.x,\tc12\r\n"
            "\tmad\t\tr3,\t\tr2.y,\tc11,\tr3\r\n"
            "\tmov\t\toD1,\tr3";
        char s20c[] =
            "\r\n"
            "\tmov oD1, c22.xyz";
        char s11c[] =
            "\r\n"
            "\tmov oD1, c10.x";
        char s140[] =
            "\r\n"
            "\tmov oD1, c8";
        char s9c[] =
            "\r\n"
            "\tmov oD1, c10.z";
        char se3c[] =
            "\r\n"
            "\tdp4\t\tr1,\t\tv0,\tc[2]\r\n"
            "\tadd\t\tr1,\t\tr1,\t\t-c[20].x\r\n"
            "\tmad\t\toFog.x, -r1.x,\tc[20].y,\tc[20].z";
        char se94[] =
            "\r\n"
            "\tdp4\t\tr1,\t\tv0,\tc[2]\r\n"
            "\tadd\t\tr1,\t\tr1,\t\t-c[20].x\r\n"
            "\tmad\t\toFog.x, -r1.x,\tc[20].w,\tc[20].z";
        char s334[] =
            "\r\n"
            "\tdp4\t\toFog.x,\tv0,\tc[2]";
        char s78c[] =
            "\r\n"
            "\tdp4\t\tr1,\t\tv0,\tc[2]\r\n"
            "\tmul\t\tr1.x,\tr1.x,\tc[19].x\r\n"
            "\texpp\tr2,\t\tr1.x\r\n"
            "\trcp\t\toFog.x,\tr2.z";
        char seec[] =
            "\r\n"
            "\tdp4\t\tr1,\t\tr10,\tc[2]\r\n"
            "\tadd\t\tr1,\t\tr1,\t\t-c[20].x\r\n"
            "\tmad\t\toFog.x, -r1.x,\tc[20].y,\tc[20].z";
        char sde4[] =
            "\r\n"
            "\tdp4\t\tr1,\t\tr10,\tc[2]\r\n"
            "\tadd\t\tr1,\t\tr1,\t\t-c[20].x\r\n"
            "\tmad\t\toFog.x, -r1.x,\tc[20].w,\tc[20].z";
        char s350[] =
            "\r\n"
            "\tdp4\t\toFog.x,\tr10,\tc[2]";
        char s734[] =
            "\r\n"
            "\tdp4\t\tr1,\t\tr10,\tc[2]\r\n"
            "\tmul\t\tr1.x,\tr1.x,\tc[19].x\r\n"
            "\texpp\tr2,\t\tr1.x\r\n"
            "\trcp\t\toFog.x,\tr2.z";
        char s238[] =
            "\r\n"
            "\tmov\t\toT0.xy, v7.xy\r\n"
            "\tmov\t\toT1.xy, v7.xy";
        char s27c[] =
            "\r\n"
            "\tmov\t\toT0.xy, v7.xy\r\n"
            "\tmov\t\toT1.xy, v8.xy";
        char s904[] =
            "\r\n"
            "\tmov\t\toT0.xy, v7.xy\r\n"
            "\tmov\t\toT1.xy, v7.xy\r\n"
            "\tmov\t\toT2.xy, v8.xy";
        char s251c[] =
            "\r\n"
            "\tdp4\t\tr4.x,\t\tv0,\tc[4]\r\n"
            "\tdp4\t\tr4.y,\t\tv0,\tc[5]\r\n"
            "\tdp4\t\tr4.z,\t\tv0,\tc[6]\r\n"
            "\tmul\t\tr0.xy,\t\tr4.x,\tc[32]\r\n"
            "\tmad\t\tr0.xy,\t\tr4.y,\tc[33],\tr0\r\n"
            "\tmad\t\tr0.xy,\t\tr4.z,\tc[34],\tr0\r\n"
            "\tadd\t\tr0.xy,\t\t\t\tc[35],\tr0\r\n"
            "\tmov\t\toT0.xy, r0\r\n"
            "\tmul\t\tr1.xy,\t\tr4.x,\tc[36]\r\n"
            "\tmad\t\tr1.xy,\t\tr4.y,\tc[37],\tr1\r\n"
            "\tmad\t\tr1.xy,\t\tr4.z,\tc[38],\tr1\r\n"
            "\tadd\t\tr1.xy,\t\t\t\tc[39],\tr1\r\n"
            "\tmov\t\toT1.xy, r1";
        char s630[] =
            "\r\n"
            "\tdp4\t\tr4.x,\tv0,\t\tc[4]\r\n"
            "\tdp4\t\tr4.y,\tv0,\t\tc[5]\r\n"
            "\tdp4\t\tr4.z,\tv0,\t\tc[6]\r\n"
            "\tadd\t\tr5.xyz, -r4.xyz,\tc[17].xyz\r\n"
            "\tdp3\t\tr5.w,\tr5.xyz,\t\tr5.xyz\r\n"
            "\trsq\t\tr5.w,\tr5.w\r\n"
            "\tmul\t\tr5.xyz, r5.xyz,\t\tr5.w";
        char s3d0[] =
            "\r\n"
            "\tmul\t\tr6.xyz,\tr6.xyz,\tc14.xxxy";
        char s23c8[] =
            "\r\n"
            "\tadd\t\tr5.xyz,\tr5.xyz,\t-c[16].xyz\r\n"
            "\tdp3\t\tr5.w,\tr5.xyz, r5.xyz\r\n"
            "\trsq\t\tr5.w,\tr5.w\r\n"
            "\tmul\t\tr5.xyz, r5.xyz, r5.w\r\n"
            "\tmul\t\tr6,\t\tr5.x,\tc[4]\r\n"
            "\tmad\t\tr6,\t\tr5.y,\tc[5],\tr6\r\n"
            "\tmad\t\tr6,\t\tr5.z,\tc[6],\tr6\r\n"
            "\tmul\t\tr6.xyz,\tr6.xyz,\tc14.xyz\r\n"
            "\tdp3\t\tr6.w,\tr6.xyz, r6.xyz\r\n"
            "\trsq\t\tr6.w,\tr6.w\r\n"
            "\tmul\t\tr6.xyz, r6.xyz, r6.w";
        char s1368[] =
            "\r\n"
            "\tadd\t\tr5.xyz,\t-r5.xyz,\tc[16].xyz\r\n"
            "\tdp3\t\tr5.w,\tr5.xyz, r5.xyz\r\n"
            "\trsq\t\tr5.w,\tr5.w\r\n"
            "\tmul\t\tr5.xyz, r5.xyz, r5.w\r\n"
            "\tdp3\t\tr6.x,\tr1.xyz, r5\r\n"
            "\tdp3\t\tr6.y,\tr2.xyz, r5\r\n"
            "\tdp3\t\tr6.z,\tr0.xyz, r5\r\n"
            "\tdp3\t\tr6.w,\tr6.xyz, r6.xyz\r\n"
            "\trsq\t\tr6.w,\tr6.w\r\n"
            "\tmul\t\tr6.xyz, r6.xyz, r6.w";
        char s1120[] =
            "\r\n"
            "\tdp3\t\tr6.x,\tr1.xyz, r5\r\n"
            "\tdp3\t\tr6.y,\tr2.xyz, r5\r\n"
            "\tdp3\t\tr6.z,\tr0.xyz, r5\r\n"
            "\tadd\t\tr6.xyz,\tr6.xyz,\t-r3.xyz\r\n"
            "\tdp3\t\tr6.w,\tr6.xyz, r6.xyz\r\n"
            "\trsq\t\tr6.w,\tr6.w\r\n"
            "\tmul\t\tr6.xyz, r6.xyz, r6.w";
        char s13f0[] =
            "\r\n"
            "\tmov\t\toT0.xy,\t\tv7.xy   ; Tex coords 0\r\n"
            "\tmov\t\toT1.xyz,\tr3.xyz  ; L\r\n"
            "\tmov\t\toT2.xyz,\tr6.xyz\t; H\r\n"
            "\tmov\t\toT3.xy,\t\tv8.xy   ; Tex coords 1";
        char sc04[] =
            "\r\n"
            "\tmov\t\toT0.xy,\t\tv7.xy   ; Tex coords 0\r\n"
            "\tmov\t\toT1.xyz,\tr3.xyz  ; Light Vector";
        char sd8c[] =
            "\r\n"
            "\tmul\t\tr7.xyz,\t  r5.xyz,  c[21].www\r\n"
            "\tmad\t\toT2.xyz,  r7.xyz,  c[10].yyy,  c[10].yyy";
        char s1a34[] =
            "\r\n"
            "\tdp3\t\toT1.z, -v3, c[4]\r\n"
            "\tdp3\t\toT2.z, -v3, c[5]\r\n"
            "\tdp3\t\toT3.z, -v3, c[6]\r\n"
            "\tdp3\t\toT1.x, -v9, c[4]\r\n"
            "\tdp3\t\toT2.x, -v9, c[5]\r\n"
            "\tdp3\t\toT3.x, -v9, c[6]\r\n"
            "\tdp3\t\toT1.y, v10, c[4]\r\n"
            "\tdp3\t\toT2.y, v10, c[5]\r\n"
            "\tdp3\t\toT3.y, v10, c[6]";
        char s1698[] =
            "\r\n"
            "\tmov\t\toT0.xy,\tv7.xy       ; Tex coords for normal map\r\n"
            "\tmov\t\toT1.w,\tr5.x         ; eye.x\r\n"
            "\tmov\t\toT2.w,\tr5.y         ; eye.y\r\n"
            "\tmov\t\toT3.w,\tr5.z         ; eye.z";
        char s3ac[] =
            "\r\n"
            "\tmov\t\toT0.xy,\t\tv7.xy\r\n"
            "\tmov\t\toT1.xyz,\tr3.xyz\r\n"
            "\tmov\t\toT2.xyz,\tr6.xyz\r\n"
            "\tmov\t\toT3.xy,\t\tv7.xy";
        char s8c4[] =
            "\r\n"
            "\tmov\t\toT0.xy,\t\tv7.xy\r\n"
            "\tmov\t\toT1.xyz,\tr3.xyz\r\n"
            "\tmov\t\toT2.xyz,\tr6.xyz\r\n"
            "\tmov\t\toT3.xy,\t\tv8.xy";
        char sf4c[] =
            "\r\n"
            "\tmov\t\toT0.xyz,\tr11.xyz\r\n"
            "\tmov\t\toT1.xyz,\t-c16.xyz\r\n"
            "\tmov\t\toT2.xyz,\tr6.xyz\r\n"
            "\tmov\t\toT3.xy,\t\tv7.xy";
        char s4[] = "\r\n";

        if (g_unke0c95c) {
            q = s334;
            p = s334;
        } else if (g_unke0c960) {
            q = s78c;
            p = s78c;
        } else {
            q = se3c;
            p = se94;
        }
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, s4b8);
        strcat(g_ShaderText, s57c);
        strcat(g_ShaderText, s2ec);
        strcat(g_ShaderText, s106c);
        strcat(g_ShaderText, p);
        strcat(g_ShaderText, s238);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &bfc, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, s4b8);
        strcat(g_ShaderText, s11a4);
        strcat(g_ShaderText, s2ec);
        strcat(g_ShaderText, s140);
        strcat(g_ShaderText, p);
        strcat(g_ShaderText, s238);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &bc8, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, s4b8);
        strcat(g_ShaderText, s57c);
        strcat(g_ShaderText, s630);
        strcat(g_ShaderText, s1368);
        strcat(g_ShaderText, s3ac);
        strcat(g_ShaderText, s2a8);
        strcat(g_ShaderText, s9c);
        strcat(g_ShaderText, p);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &bd4, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, s4b8);
        strcat(g_ShaderText, s57c);
        strcat(g_ShaderText, s630);
        strcat(g_ShaderText, s1368);
        strcat(g_ShaderText, s8c4);
        strcat(g_ShaderText, s2a8);
        strcat(g_ShaderText, s9c);
        strcat(g_ShaderText, p);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &bdc, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, s4b8);
        strcat(g_ShaderText, s1dec);
        strcat(g_ShaderText, s630);
        strcat(g_ShaderText, s1120);
        strcat(g_ShaderText, s3d0);
        strcat(g_ShaderText, s3ac);
        strcat(g_ShaderText, s250);
        strcat(g_ShaderText, s9c);
        strcat(g_ShaderText, p);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &bc0, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, s4b8);
        strcat(g_ShaderText, s1dec);
        strcat(g_ShaderText, s630);
        strcat(g_ShaderText, s1120);
        strcat(g_ShaderText, s3d0);
        strcat(g_ShaderText, s8c4);
        strcat(g_ShaderText, s250);
        strcat(g_ShaderText, s9c);
        strcat(g_ShaderText, p);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b104, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, s4b8);
        strcat(g_ShaderText, s2828);
        strcat(g_ShaderText, s2ec);
        strcat(g_ShaderText, s20c);
        strcat(g_ShaderText, p);
        strcat(g_ShaderText, s238);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b108, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, sc88);
        strcat(g_ShaderText, s2ec);
        strcat(g_ShaderText, s106c);
        strcat(g_ShaderText, p);
        strcat(g_ShaderText, s238);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &bf4, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, sc88);
        strcat(g_ShaderText, s630);
        strcat(g_ShaderText, s23c8);
        strcat(g_ShaderText, s3ac);
        strcat(g_ShaderText, s2a8);
        strcat(g_ShaderText, s9c);
        strcat(g_ShaderText, p);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &bd0, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, s4b8);
        strcat(g_ShaderText, s1dec);
        strcat(g_ShaderText, s3e8);
        strcat(g_ShaderText, s20c);
        strcat(g_ShaderText, p);
        strcat(g_ShaderText, sc04);
        strcat(g_ShaderText, sd8c);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &bd8, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, s4b8);
        strcat(g_ShaderText, s57c);
        strcat(g_ShaderText, s2ec);
        strcat(g_ShaderText, sfdc);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s238);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &be4, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, s4b8);
        strcat(g_ShaderText, s57c);
        strcat(g_ShaderText, s2ec);
        strcat(g_ShaderText, sfdc);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s904);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &be0, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s130);
        strcat(g_ShaderText, s11c);
        strcat(g_ShaderText, s27c);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &be8, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s168);
        strcat(g_ShaderText, s11c);
        strcat(g_ShaderText, s251c);
        strcat(g_ShaderText, s154);
        strcat(g_ShaderText, s1ff8);
        strcat(g_ShaderText, s4e4);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &bf0, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, s4b8);
        strcat(g_ShaderText, s630);
        strcat(g_ShaderText, s1368);
        strcat(g_ShaderText, s57c);
        strcat(g_ShaderText, s13f0);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &bec, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, s1a34);
        strcat(g_ShaderText, s630);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s1698);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b100, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s1c);
        strcat(g_ShaderText, s88);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s267c);
        strcat(g_ShaderText, s11c);
        strcat(g_ShaderText, s27c);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &bc4, NULL);
        memset(g_VShadere088f8, 0, sizeof(g_VShadere088f8));
        memset(g_VShadere08890, 0, sizeof(g_VShadere08890));
        memset(g_VShadere08904, 0, sizeof(g_VShadere08904));
        memset(g_VShadere088d8, 0, sizeof(g_VShadere088d8));
        memset(g_VShadere088a4, 0, sizeof(g_VShadere088a4));
        g_VShadere0c93c = 0;
        g_VShadere0c934 = 0;
        g_VShadere0ca44 = 0;
        g_VShadere088e8 = 0;
        g_VShadere0c958 = 0;
        g_VShadere0ca50 = 0;
        g_VShadere0c974 = 0;
        g_VShadere0c994 = 0;
        g_VShadere0c950 = 0;
        g_VShadere0ca38 = 0;
        g_VShadere088b4 = 0;
        g_VShadere0c938 = 0;
        g_VShadere0c948 = 0;
        g_VShadere08898 = 0;
        g_VShadere088f4 = 0;
        g_VShadere088a0 = 0;
        g_VShadere0890c = 0;
        g_VShadere0c94c = 0;
        g_VShadere088e4 = 0;
        memset(g_VShadere088d0, 0, sizeof(g_VShadere088d0));
        memset(g_VShadere0ca1c, 0, sizeof(g_VShadere0ca1c));
        memset(g_VShadere0892c, 0, sizeof(g_VShadere0892c));
        memset(g_VShadere088c4, 0, sizeof(g_VShadere088c4));
        memset(g_VShadere088ec, 0, sizeof(g_VShadere088ec));
        memset(g_VShadere0ca24, 0, sizeof(g_VShadere0ca24));
        memset(g_VShadere0ca48, 0, sizeof(g_VShadere0ca48));
        memset(g_VShadere0c988, 0, sizeof(g_VShadere0c988));
        memset(g_VShadere0ca3c, 0, sizeof(g_VShadere0ca3c));
        memset(g_VShadere0c97c, 0, sizeof(g_VShadere0c97c));
        memset(g_VShadere0c940, 0, sizeof(g_VShadere0c940));
        memset(g_VShadere08918, 0, sizeof(g_VShadere08918));
        dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, sw1);
        dev->CreateVertexShader(dbc, (DWORD *)bfc->GetBufferPointer(), &g_VShadere0c93c, u1);
        dev->CreateVertexShader(dbc, (DWORD *)bc8->GetBufferPointer(), &g_VShadere0c934, u1);
        dev->CreateVertexShader(dbc, (DWORD *)bd4->GetBufferPointer(), &g_VShadere0ca44, u1);
        dev->CreateVertexShader(dbc, (DWORD *)bdc->GetBufferPointer(), &g_VShadere088e8, u1);
        dev->CreateVertexShader(dbc, (DWORD *)bc0->GetBufferPointer(), &g_VShadere0c958, u1);
        dev->CreateVertexShader(dbc, (DWORD *)b104->GetBufferPointer(), &g_VShadere0ca50, u1);
        dev->CreateVertexShader(dbc, (DWORD *)bf4->GetBufferPointer(), &g_VShadere0c94c, u1);
        dev->CreateVertexShader(dbc, (DWORD *)bd0->GetBufferPointer(), &g_VShadere088e4, u1);
        dev->CreateVertexShader(dbc, (DWORD *)b108->GetBufferPointer(), &g_VShadere0c974, u1);
        dev->CreateVertexShader(dbc, (DWORD *)bd8->GetBufferPointer(), &g_VShadere0c994, u1);
        dev->CreateVertexShader(dbc, (DWORD *)be4->GetBufferPointer(), &g_VShadere0ca38, u1);
        dev->CreateVertexShader(dbc, (DWORD *)be0->GetBufferPointer(), &g_VShadere088b4, u1);
        dev->CreateVertexShader(dbc, (DWORD *)be8->GetBufferPointer(), &g_VShadere0c950, u1);
        dev->CreateVertexShader(dbc, (DWORD *)bf0->GetBufferPointer(), &g_VShadere0890c, u1);
        dev->CreateVertexShader(dbc, (DWORD *)bec->GetBufferPointer(), &g_VShadere0c948, u1);
        dev->CreateVertexShader(dbc, (DWORD *)b100->GetBufferPointer(), &g_VShadere08898, u1);
        dev->CreateVertexShader(dbc, (DWORD *)bc4->GetBufferPointer(), &g_VShadere088a0, u1);
        dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, sw2);
        dev->CreateVertexShader(dbc, NULL, &g_VShadere0c938, u2);
        dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, 0);
        bd4->Release();
        bdc->Release();
        bc0->Release();
        b104->Release();
        bfc->Release();
        bc8->Release();
        bf4->Release();
        bd0->Release();
        b108->Release();
        bd8->Release();
        be4->Release();
        be0->Release();
        be8->Release();
        bf0->Release();
        bec->Release();
        b100->Release();
        bc4->Release();
        b54 = 0;
        b4c = 0;
        b44 = 0;
        b3c = 0;
        b34 = 0;
        b58 = 0;
        b68 = 0;
        b50 = 0;
        b30 = 0;
        b48 = 0;
        b60 = 0;
        b40 = 0;
        b70 = 0;
        b38 = 0;
        b6c = 0;
        b64 = 0;
        if (g_unke0c95c) {
            q = s350;
            p = s350;
        } else if (g_unke0c960) {
            q = s734;
            p = s734;
        } else {
            q = seec;
            p = sde4;
        }
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, sbb4);
        strcat(g_ShaderText, s318);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s27c);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b54, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, sbb4);
        strcat(g_ShaderText, s150c);
        strcat(g_ShaderText, s318);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s27c);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b4c, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, sbb4);
        strcat(g_ShaderText, s150c);
        strcat(g_ShaderText, s1958);
        strcat(g_ShaderText, s318);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s27c);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b44, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, sbb4);
        strcat(g_ShaderText, s150c);
        strcat(g_ShaderText, s1958);
        strcat(g_ShaderText, s2114);
        strcat(g_ShaderText, s318);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s27c);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b3c, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, s130);
        strcat(g_ShaderText, s11c);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s27c);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b40, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, sd34);
        strcat(g_ShaderText, s2ec);
        strcat(g_ShaderText, s808);
        strcat(g_ShaderText, p);
        strcat(g_ShaderText, s238);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b34, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, s15f4);
        strcat(g_ShaderText, s868);
        strcat(g_ShaderText, s20c);
        strcat(g_ShaderText, p);
        strcat(g_ShaderText, s238);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b58, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, s6dc);
        strcat(g_ShaderText, s178c);
        strcat(g_ShaderText, sf4c);
        strcat(g_ShaderText, s2a8);
        strcat(g_ShaderText, s9c);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b48, NULL);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b60, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, sd34);
        strcat(g_ShaderText, s66c);
        strcat(g_ShaderText, s3ac);
        strcat(g_ShaderText, s2a8);
        strcat(g_ShaderText, s9c);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b68, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, sd34);
        strcat(g_ShaderText, s6dc);
        strcat(g_ShaderText, s178c);
        strcat(g_ShaderText, s3ac);
        strcat(g_ShaderText, s2a8);
        strcat(g_ShaderText, s9c);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b50, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, s15f4);
        strcat(g_ShaderText, s6dc);
        strcat(g_ShaderText, s1edc);
        strcat(g_ShaderText, s3ac);
        strcat(g_ShaderText, s250);
        strcat(g_ShaderText, s9c);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b30, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, s1268);
        strcat(g_ShaderText, s2ec);
        strcat(g_ShaderText, s808);
        strcat(g_ShaderText, p);
        strcat(g_ShaderText, s238);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b70, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, s1c4c);
        strcat(g_ShaderText, s868);
        strcat(g_ShaderText, s20c);
        strcat(g_ShaderText, p);
        strcat(g_ShaderText, s238);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b38, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, s1268);
        strcat(g_ShaderText, s22a4);
        strcat(g_ShaderText, s3ac);
        strcat(g_ShaderText, s183c);
        strcat(g_ShaderText, s808);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b6c, NULL);
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s28);
        strcat(g_ShaderText, safc);
        strcat(g_ShaderText, s1c4c);
        strcat(g_ShaderText, s22a4);
        strcat(g_ShaderText, s3ac);
        strcat(g_ShaderText, s250);
        strcat(g_ShaderText, s9c);
        strcat(g_ShaderText, q);
        strcat(g_ShaderText, s4);
        D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, NULL, &b64, NULL);
        dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, sw1);
        for (i = 0; i < 2; i++) {
            decl = i ? d1f8 : d1a8;
            dev->CreateVertexShader(decl, (DWORD *)b54->GetBufferPointer(), &g_VShadere08918[i], u1);
            dev->CreateVertexShader(decl, (DWORD *)b4c->GetBufferPointer(), &g_VShadere0c940[i], u1);
            dev->CreateVertexShader(decl, (DWORD *)b44->GetBufferPointer(), &g_VShadere0c97c[i], u1);
            dev->CreateVertexShader(decl, (DWORD *)b3c->GetBufferPointer(), &g_VShadere0ca3c[i], u1);
            dev->CreateVertexShader(decl, (DWORD *)b40->GetBufferPointer(), &g_VShadere088d0[i], u1);
            dev->CreateVertexShader(decl, (DWORD *)b34->GetBufferPointer(), &g_VShadere0c988[i], u1);
            dev->CreateVertexShader(decl, (DWORD *)b58->GetBufferPointer(), &g_VShadere0ca48[i], u1);
            dev->CreateVertexShader(decl, (DWORD *)b68->GetBufferPointer(), &g_VShadere0ca24[i], u1);
            dev->CreateVertexShader(decl, (DWORD *)b50->GetBufferPointer(), &g_VShadere088ec[i], u1);
            dev->CreateVertexShader(decl, (DWORD *)b30->GetBufferPointer(), &g_VShadere088c4[i], u1);
            dev->CreateVertexShader(decl, (DWORD *)b48->GetBufferPointer(), &g_VShadere0892c[i], u1);
            dev->CreateVertexShader(decl, (DWORD *)b60->GetBufferPointer(), &g_VShadere0ca1c[i], u1);
            if (i) {
                dev->CreateVertexShader(decl, (DWORD *)b70->GetBufferPointer(), &g_VShadere088a4[i], u1);
                dev->CreateVertexShader(decl, (DWORD *)b38->GetBufferPointer(), &g_VShadere088d8[i], u1);
                dev->CreateVertexShader(decl, (DWORD *)b6c->GetBufferPointer(), &g_VShadere08904[i], u1);
                dev->CreateVertexShader(decl, (DWORD *)b64->GetBufferPointer(), &g_VShadere08890[i], u1);
            }
        }
        if (!CAPSINT(g_ShaderCaps, 0x54))
            dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, 1);
        else
            dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, sw2);
        dev->CreateVertexShader(d188, NULL, &g_VShadere088f8[0], u3);
        dev->CreateVertexShader(d1d0, NULL, &g_VShadere088f8[1], u3);
        dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, 0);
        b64->Release();
        b6c->Release();
        b38->Release();
        b70->Release();
        b40->Release();
        b60->Release();
        b48->Release();
        b30->Release();
        b50->Release();
        b68->Release();
        b58->Release();
        b34->Release();
        b3c->Release();
        b44->Release();
        b4c->Release();
        b54->Release();
    }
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
    g_VShadere0c978 = (DFDWORD)Ghw_NewStageMaterial2(0, 0, &d, 0x1100000);
    ((GMaterial *)g_VShadere0c978)->SetColors(8, 9, 0, 0);
    ((GMaterial *)g_VShadere0c978)->Set44(1, 0, 0, 0);
    ((GMaterial *)g_VShadere0c978)->SetStage(0, 0xc, 0xa);
    ((GMaterial *)g_VShadere0c978)->SetStage(1, 0xc, 0xb);
    g_VShadere0ca34 = (DFDWORD)Ghw_NewStageMaterial2(0, 0, &d, 0x1100000);
    ((GMaterial *)g_VShadere0ca34)->SetColors(8, 9, 0, 0);
    ((GMaterial *)g_VShadere0ca34)->Set44((BYTE *)0);
    ((GMaterial *)g_VShadere0ca34)->SetStage(0, 1, 0);
    ((GMaterial *)g_VShadere0ca34)->SetStage(1, 1, 0);
    g_VShadere088ac = (DFDWORD)Ghw_NewColorMaterial2(1, 0x19, 0x60630, 7);
    ((GMaterial *)g_VShadere088ac)->Set44(1, 0, 0, 0);
    ((GMaterial *)g_VShadere088ac)->SetStage(1, 0xc, 0xc);
    g_VShadere08928 = (DFDWORD)Ghw_NewColorMaterial2(1, 0x19, 0x60651, 2);
    ((GMaterial *)g_VShadere08928)->Set44(1, 0, 0, 0);
    ((GMaterial *)g_VShadere08928)->SetStage(1, 0xc, 0xc);
    g_VShadere0ca58 = (DFDWORD)Ghw_NewColorMaterial2(1, 0x19, 0x60630, 2);
    ((GMaterial *)g_VShadere0ca58)->Set44(1, 0, 0, 0);
    ((GMaterial *)g_VShadere0ca58)->SetStage(1, 0xc, 0xc);
}
