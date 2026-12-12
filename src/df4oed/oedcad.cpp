// oedcad.cpp -- the object editor: the CAD views of the model (front,
// side, top and the perspective view): the projection, the clip and the
// draw of the lines, the selection with the mouse.
// Reconstructed for dfsrc from df4oed.exe (0x40cba0..0x410290). The names
// of the file and of the functions are ours.

#include <windows.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "oed.h"

// The retail code calls sqrt; it does not use the intrinsic.
#pragma function(sqrt, sin, cos)
extern "C" double __cdecl sqrt(double) throw();
extern "C" double __cdecl sin(double) throw();
extern "C" double __cdecl cos(double) throw();

inline VEC3 operator+(VEC3 a, VEC3 b) { VEC3 r; r.x = a.x + b.x; r.y = a.y + b.y; r.z = a.z + b.z; return r; }
inline VEC3 operator-(VEC3 a, VEC3 b) { VEC3 r; r.x = a.x - b.x; r.y = a.y - b.y; r.z = a.z - b.z; return r; }
inline VEC3 operator-(VEC3 a) { VEC3 r; r.x = -a.x; r.y = -a.y; r.z = -a.z; return r; }
inline VEC3 operator*(VEC3 a, float s) { VEC3 r; r.x = a.x * s; r.y = a.y * s; r.z = a.z * s; return r; }
inline float vmag(VEC3 v) { return (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }

#pragma auto_inline(off)
#pragma optimize("p", on)       // as /Op

// The view of the CAD window.
#define VIEW_FRONT      0       // x and y
#define VIEW_TOP        1       // x and z
#define VIEW_SIDE       2       // y and z
#define VIEW_PERSP      4
typedef struct CADVIEW {
    int mode;                   // +0x00, VIEW_*
    float pos[3];               // +0x04, the point at the center
    float zoom;                 // +0x10
    float yaw;                  // +0x14, -(g_ViewYaw + pi)
    float pitch;                // +0x18
    float focal;                // +0x1c, of the perspective view
    float znear;                // +0x20
    float dist;                 // +0x24, of the eye from pos
    RECT rc;                    // +0x28, of the window
    int cx, cy;                 // +0x38, the center of the window
    float m[8];                 // +0x40, the rotation of the perspective view
    float pixel;                // +0x60, the size of a unit in pixels
    float c45, s45;             // +0x64, cos and sin of 45 degrees: the side planes
} CADVIEW;

CADVIEW g_View;                                 // 0x4de240
int g_Printing;                                 // 0x14d5ccc
extern int g_RenderMode;                        // 0x14d5cd0 (oedrender.cpp)
DWORD g_ViewFlags;                              // 0x14d57b0
float g_ViewYaw;                                // 0x14d57bc
float g_ViewPitch;                              // 0x14d57c0
float g_Render14d57c4;                          // 0x14d57c4
float g_Render14d57c8;                          // 0x14d57c8
float g_ViewZoom;                               // 0x14d57cc
int g_ViewMode;                                 // 0x14d57f4
int g_InsertMode;                               // 0x14d57f8
int g_RenderStyle;                              // 0x14d5800
int g_LightStyle;                               // 0x14d5804
int g_ShowNormals;                              // 0x14d5808, also the grid
int g_GridSize;                                 // 0x14d5810

#define CLIPMAX 2000            // the clip of the lines in pixels

// 0x40cba0
void VEC3::Normalize()
{
    float l = vmag(*this);

    if (l != 0.0f) {
        float r = 1.0f / l;
        x *= r;
        y *= r;
        z *= r;
    } else {
        x = y = z = 0.0f;
    }
}

// 0x40cc40
float VEC3::Length()
{
    return vmag(*this);
}

// 0x40cc90: clips the line a-b of the perspective view (the eye space) to
// the near plane and to the two side planes. TRUE if nothing is left.
BOOL ClipLine(float *a, float *b)
{
    float d, ty, tz, pa, pb;
    float dx, dy, dz;

    if (a[0] < g_View.znear && b[0] < g_View.znear)
        return TRUE;
    if (a[0] < g_View.znear) {
        d = a[0] - b[0];
        ty = (a[1] - b[1]) / d;
        tz = (a[2] - b[2]) / d;
        a[0] = g_View.znear;
        a[1] = b[1] - (b[0] - g_View.znear) * ty;
        a[2] = b[2] - (b[0] - g_View.znear) * tz;
    } else if (b[0] < g_View.znear) {
        d = b[0] - a[0];
        ty = (b[1] - a[1]) / d;
        tz = (b[2] - a[2]) / d;
        b[0] = g_View.znear;
        b[1] = a[1] - (a[0] - g_View.znear) * ty;
        b[2] = a[2] - (a[0] - g_View.znear) * tz;
    }
    pa = g_View.c45 * a[1] + g_View.s45 * a[0];
    pb = g_View.c45 * b[1] + g_View.s45 * b[0];
    if (pa <= 0.0f && pb <= 0.0f)
        return TRUE;
    if (pa <= 0.0f) {
        d = pb - pa;
        dx = (a[0] - b[0]) / d;
        dy = (a[1] - b[1]) / d;
        dz = (a[2] - b[2]) / d;
        a[0] = dx * pb + b[0];
        a[1] = dy * pb + b[1];
        a[2] = dz * pb + b[2];
    } else if (pb <= 0.0f && pa > 0.0f) {
        d = pa - pb;
        dx = (b[0] - a[0]) / d;
        dy = (b[1] - a[1]) / d;
        dz = (b[2] - a[2]) / d;
        b[0] = dx * pa + a[0];
        b[1] = dy * pa + a[1];
        b[2] = dz * pa + a[2];
    }
    pa = g_View.s45 * a[0] - g_View.c45 * a[1];
    pb = g_View.s45 * b[0] - g_View.c45 * b[1];
    if (pa <= 0.0f && pb <= 0.0f)
        return TRUE;
    if (pa <= 0.0f) {
        d = pb - pa;
        dx = (a[0] - b[0]) / d;
        dy = (a[1] - b[1]) / d;
        dz = (a[2] - b[2]) / d;
        a[0] = dx * pb + b[0];
        a[1] = dy * pb + b[1];
        a[2] = dz * pb + b[2];
        return FALSE;
    }
    if (pb <= 0.0f && pa > 0.0f) {
        d = pa - pb;
        dx = (b[0] - a[0]) / d;
        dy = (b[1] - a[1]) / d;
        dz = (b[2] - a[2]) / d;
        b[0] = dx * pa + a[0];
        b[1] = dy * pa + a[1];
        b[2] = dz * pa + a[2];
    }
    return FALSE;
}

// The point d (relative to g_View.pos) in the eye space of the perspective
// view.
#define TOEYE(v, d) \
    (v)[0] = g_View.m[4] * (d)[0] - g_View.m[6] * (d)[1] - g_View.m[3] * (d)[2]; \
    (v)[1] = g_View.m[2] * (d)[0] + g_View.m[0] * (d)[1]; \
    (v)[2] = g_View.m[5] * (d)[0] - g_View.m[7] * (d)[1] + g_View.m[1] * (d)[2]

// 0x40d020: the point of the model at the pixel (sx, sy). In the perspective
// view, the point on the plane of pos; FALSE if there is none.
BOOL ScreenToWorld(int sx, int sy, float *px, float *py, float *pz)
{
    int a, b;
    float v[3];
    float t[3], e[3];
    float inv, fa, fb, n0, n1, n2, den, r;

    a = (int)((float)(sx - g_View.cx) / g_View.pixel);
    b = (int)((float)(g_View.cy - sy) / g_View.pixel);
    switch (g_View.mode) {
    case VIEW_FRONT:
        v[0] = g_View.pos[0] + a / g_View.zoom;
        v[1] = g_View.pos[1] + b / g_View.zoom;
        v[2] = g_View.pos[2];
        break;
    case VIEW_TOP:
        v[0] = g_View.pos[0] + a / g_View.zoom;
        v[1] = g_View.pos[1];
        v[2] = g_View.pos[2] + b / g_View.zoom;
        break;
    case VIEW_SIDE:
        v[0] = g_View.pos[0];
        v[1] = g_View.pos[1] + a / g_View.zoom;
        v[2] = g_View.pos[2] + b / g_View.zoom;
        break;
    case VIEW_PERSP:
        a = -a;
        t[0] = -g_View.pos[0];
        t[1] = -g_View.pos[1];
        t[2] = -g_View.pos[2];
        TOEYE(e, t);
        e[0] += g_View.dist;
        inv = 1.0f / g_View.focal;
        fa = (float)a;
        fb = (float)b;
        n0 = -(e[2] * g_View.m[5] + e[1] * g_View.m[2] + e[0] * g_View.m[4]);
        n1 = -(-g_View.m[7] * e[2] + -g_View.m[6] * e[0] + e[1] * g_View.m[0]);
        den = -g_View.m[3] + fb * inv * g_View.m[1] + fa * inv * 0.0f;
        if (fabs(den) < 0.0001)
            return FALSE;
        r = -g_View.m[3] * g_View.dist / den;
        if (r < g_View.znear)
            return FALSE;
        v[0] = (g_View.m[4] + fb * inv * g_View.m[5] + fa * inv * g_View.m[2]) * r + n0;
        v[1] = (-g_View.m[6] + fb * -g_View.m[7] * inv + fa * inv * g_View.m[0]) * r + n1;
        v[2] = g_View.pos[2];
        break;
    }
    *px = v[0];
    *py = v[1];
    *pz = v[2];
    return TRUE;
}

// 0x40d430: the pixel of the point p of the model; FALSE if it is behind
// the eye.
BOOL WorldToScreen(float *p, int *sx, int *sy)
{
    float d[3], v[3];
    int a, b;

    d[2] = p[2] - g_View.pos[2];
    d[1] = p[1] - g_View.pos[1];
    d[0] = p[0] - g_View.pos[0];
    switch (g_View.mode) {
    case VIEW_FRONT:
        a = (int)(g_View.zoom * d[0]);
        b = (int)(g_View.zoom * d[1]);
        break;
    case VIEW_TOP:
        a = (int)(g_View.zoom * d[0]);
        b = (int)(g_View.zoom * d[2]);
        break;
    case VIEW_SIDE:
        a = (int)(g_View.zoom * d[1]);
        b = (int)(g_View.zoom * d[2]);
        break;
    case VIEW_PERSP:
        TOEYE(v, d);
        v[0] += g_View.dist;
        if (ClipLine(v, v))
            return FALSE;
        a = -(int)(v[1] / v[0] * g_View.focal);
        b = (int)(v[2] / v[0] * g_View.focal);
        break;
    }
    *sx = (int)((float)a * g_View.pixel + (float)g_View.cx);
    *sy = (int)((float)g_View.cy - (float)b * g_View.pixel);
    return TRUE;
}

// 0x40d600: draws the line p1-p2 of the model, clipped to the view.
void DrawLine3D(float *p1, float *p2, HDC hdc)
{
    float d1[3], d2[3], v1[3], v2[3];
    int x1, y1, x2, y2;
    int sx1, sy1, sx2, sy2;
    int c1, c2;
    HGDIOBJ old;

    d1[2] = p1[2] - g_View.pos[2];
    d1[1] = p1[1] - g_View.pos[1];
    d1[0] = p1[0] - g_View.pos[0];
    d2[2] = p2[2] - g_View.pos[2];
    d2[1] = p2[1] - g_View.pos[1];
    d2[0] = p2[0] - g_View.pos[0];
    switch (g_View.mode) {
    case VIEW_FRONT:
        x1 = (int)(d1[0] * g_View.zoom);
        y1 = (int)(d1[1] * g_View.zoom);
        x2 = (int)(d2[0] * g_View.zoom);
        y2 = (int)(d2[1] * g_View.zoom);
        break;
    case VIEW_TOP:
        x1 = (int)(d1[0] * g_View.zoom);
        y1 = (int)(d1[2] * g_View.zoom);
        x2 = (int)(d2[0] * g_View.zoom);
        y2 = (int)(d2[2] * g_View.zoom);
        break;
    case VIEW_SIDE:
        x1 = (int)(d1[1] * g_View.zoom);
        y1 = (int)(d1[2] * g_View.zoom);
        x2 = (int)(d2[1] * g_View.zoom);
        y2 = (int)(d2[2] * g_View.zoom);
        break;
    case VIEW_PERSP:
        TOEYE(v1, d1);
        TOEYE(v2, d2);
        v1[0] += g_View.dist;
        v2[0] += g_View.dist;
        if (ClipLine(v1, v2))
            return;
        x1 = -(int)(v1[1] / v1[0] * g_View.focal);
        y1 = (int)(v1[2] / v1[0] * g_View.focal);
        x2 = -(int)(v2[1] / v2[0] * g_View.focal);
        y2 = (int)(v2[2] / v2[0] * g_View.focal);
        break;
    }
    sx1 = (int)((float)x1 * g_View.pixel + (float)g_View.cx);
    sy1 = (int)((float)g_View.cy - (float)y1 * g_View.pixel);
    sx2 = (int)((float)x2 * g_View.pixel + (float)g_View.cx);
    sy2 = (int)((float)g_View.cy - (float)y2 * g_View.pixel);
    if (g_Printing) {
        old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(0, 0, 0)));
        MoveToEx(hdc, sx1, sy1, NULL);
        LineTo(hdc, sx2, sy2);
    } else {
        // The clip of Cohen and Sutherland to 0..CLIPMAX.
        c1 = 0;
        c2 = 0;
        if (sx1 < 0)
            c1 = 8;
        if (sx1 > CLIPMAX)
            c1 |= 4;
        if (sy1 < 0)
            c1 |= 2;
        if (sy1 > CLIPMAX)
            c1 |= 1;
        if (sx2 < 0)
            c2 = 8;
        if (sx2 > CLIPMAX)
            c2 |= 4;
        if (sy2 < 0)
            c2 |= 2;
        if (sy2 > CLIPMAX)
            c2 |= 1;
        if (c1 & c2)
            return;
        if (c1 | c2) {
            c2 ^= c1;
            if (c2 & 8) {
                if (c1 & 8) {
                    sy1 -= (sy2 - sy1) * sx1 / (sx2 - sx1);
                    sx1 = 0;
                } else {
                    sy2 -= (sy1 - sy2) * sx2 / (sx1 - sx2);
                    sx2 = 0;
                }
            }
            if (c2 & 4) {
                if (c1 & 4) {
                    sy1 += (sy2 - sy1) * (CLIPMAX - sx1) / (sx2 - sx1);
                    sx1 = CLIPMAX;
                } else {
                    sy2 += (sy1 - sy2) * (CLIPMAX - sx2) / (sx1 - sx2);
                    sx2 = CLIPMAX;
                }
            }
            c1 = 0;
            c2 = 0;
            if (sy1 < 0)
                c1 = 2;
            if (sy1 > CLIPMAX)
                c1 |= 1;
            if (sy2 < 0)
                c2 = 2;
            if (sy2 > CLIPMAX)
                c2 |= 1;
            if (c1 & c2)
                return;
            c2 ^= c1;
            if (c2 & 2) {
                if (c1 & 2) {
                    sx1 -= (sx2 - sx1) * sy1 / (sy2 - sy1);
                    sy1 = 0;
                } else {
                    sx2 -= (sx1 - sx2) * sy2 / (sy1 - sy2);
                    sy2 = 0;
                }
            }
            if (c2 & 1) {
                if (c1 & 1) {
                    sx1 += (sx2 - sx1) * (CLIPMAX - sy1) / (sy2 - sy1);
                    sy1 = CLIPMAX;
                } else {
                    sx2 += (sx1 - sx2) * (CLIPMAX - sy2) / (sy1 - sy2);
                    sy2 = CLIPMAX;
                }
            }
        }
        MoveToEx(hdc, sx1, sy1, NULL);
        LineTo(hdc, sx2, sy2);
    }
    if (g_Printing)
        DeleteObject(SelectObject(hdc, old));
}

// 0x40db80: draws the point p as a small cross of pixels.
void DrawPoint(float *p, COLORREF c, HDC hdc)
{
    float d[3], v[3];
    int a, b, sx, sy;

    if (g_Printing)
        return;
    d[2] = p[2] - g_View.pos[2];
    d[1] = p[1] - g_View.pos[1];
    d[0] = p[0] - g_View.pos[0];
    switch (g_View.mode) {
    case VIEW_FRONT:
        a = (int)(g_View.zoom * d[0]);
        b = (int)(g_View.zoom * d[1]);
        break;
    case VIEW_TOP:
        a = (int)(g_View.zoom * d[0]);
        b = (int)(g_View.zoom * d[2]);
        break;
    case VIEW_SIDE:
        a = (int)(g_View.zoom * d[1]);
        b = (int)(g_View.zoom * d[2]);
        break;
    case VIEW_PERSP:
        TOEYE(v, d);
        v[0] += g_View.dist;
        if (v[0] <= g_View.znear)
            return;
        a = -(int)(v[1] / v[0] * g_View.focal);
        b = (int)(v[2] / v[0] * g_View.focal);
        break;
    }
    sx = (int)((float)a * g_View.pixel + (float)g_View.cx);
    sy = (int)((float)g_View.cy - (float)b * g_View.pixel);
    if (sx < CLIPMAX && sx > -CLIPMAX && sy < CLIPMAX && sy > -CLIPMAX) {
        SetPixelV(hdc, sx, sy, c);
        SetPixelV(hdc, sx + 1, sy, c);
        SetPixelV(hdc, sx, sy + 1, c);
        SetPixelV(hdc, sx - 1, sy, c);
        SetPixelV(hdc, sx, sy - 1, c);
    }
}

// 0x40ddc0: sets g_View for a window of the rectangle (left, top, right,
// bottom) and a view mode.
void SetupView(int left, int top, int right, int bottom, HDC hdc, int mode)
{
    int w;
    float yaw, pitch, d;

    yaw = (float)(g_ViewYaw + 3.14159);
    g_View.yaw = -yaw;
    g_View.rc.left = left;
    g_View.rc.top = top;
    g_View.rc.right = right;
    g_View.rc.bottom = bottom;
    w = right - left + 1;
    g_View.cx = w >> 1;
    g_View.cy = (bottom - top + 1) >> 1;
    d = 100.0f / g_ViewZoom;
    g_View.pos[0] = g_Center[0];
    g_View.pos[1] = g_Center[1];
    g_View.pos[2] = g_Center[2];
    yaw = g_View.yaw;
    g_View.focal = 500.0f;
    g_View.pitch = g_ViewPitch;
    pitch = g_ViewPitch;
    g_View.mode = mode;
    g_View.dist = d + 1.0f;
    g_View.znear = (float)(g_View.dist * 0.2);
    g_View.zoom = g_ViewZoom * 5.0f;
    g_View.m[0] = (float)cos(yaw);
    g_View.m[1] = (float)cos(pitch);
    g_View.m[2] = (float)sin(yaw);
    g_View.m[3] = (float)sin(pitch);
    g_View.m[4] = g_View.m[1] * g_View.m[0];
    g_View.m[5] = g_View.m[3] * g_View.m[0];
    g_View.m[6] = g_View.m[2] * g_View.m[1];
    g_View.m[7] = g_View.m[3] * g_View.m[2];
    g_View.c45 = (float)cos(0.785398);
    g_View.s45 = (float)sin(0.785398);
    g_View.pixel = (float)(w / 800.0);
}

// The first line of the grid on an axis: 16 steps before v.
#define GRID0(v) ((float)(((int)(v) / g_GridSize - 16) * g_GridSize))

// 0x40df90: draws the grid of the view (33 lines on each of the two axes)
// and the two red axes through the center; with xorpen, to remove it.
void DrawGrid(HDC hdc, BOOL xorpen)
{
    float step;
    float a[3], b[3];
    int i;
    HGDIOBJ old;

    if (!g_ShowNormals && !xorpen)
        return;
    if (g_Printing)
        return;
    old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(0, 0, 200)));
    if (xorpen)
        SetROP2(hdc, R2_XORPEN);
    step = (float)g_GridSize;
    a[0] = b[0] = 0.0f;
    a[1] = b[1] = 0.0f;
    a[2] = b[2] = 0.0f;
    if (g_ViewMode == VIEW_FRONT || g_ViewMode == VIEW_PERSP) {
        a[0] = b[0] = GRID0(g_View.pos[0]);
        a[1] = GRID0(g_View.pos[1]);
        a[2] = b[2] = g_View.pos[2];
        b[1] = (float)(g_GridSize * 32) + a[1];
        i = 33;
        do {
            DrawLine3D(a, b, hdc);
            a[0] += step;
            b[0] += step;
        } while (--i);
        a[0] = GRID0(g_View.pos[0]);
        b[0] = (float)(g_GridSize * 32) + a[0];
        a[1] = b[1] = GRID0(g_View.pos[1]);
        i = 33;
        do {
            DrawLine3D(a, b, hdc);
            a[1] += step;
            b[1] += step;
        } while (--i);
        DeleteObject(SelectObject(hdc, old));
        old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(50, 50, 255)));
        step = (float)(g_GridSize * 16);
        a[1] = b[1] = g_View.pos[1];
        a[0] = step + g_View.pos[0];
        b[0] = g_View.pos[0] - step;
        a[2] = b[2] = g_View.pos[2];
        DrawLine3D(a, b, hdc);
        step = (float)(g_GridSize * 16);
        a[1] = step + g_View.pos[1];
        b[1] = g_View.pos[1] - step;
        a[2] = b[2] = g_View.pos[2];
    } else if (g_ViewMode == VIEW_TOP) {
        a[0] = b[0] = GRID0(g_View.pos[0]);
        a[1] = b[1] = g_View.pos[1];
        a[2] = GRID0(g_View.pos[2]);
        b[2] = (float)(g_GridSize * 32) + a[2];
        i = 33;
        do {
            DrawLine3D(a, b, hdc);
            a[0] += step;
            b[0] += step;
        } while (--i);
        a[0] = GRID0(g_View.pos[0]);
        b[0] = (float)(g_GridSize * 32) + a[0];
        a[2] = b[2] = GRID0(g_View.pos[2]);
        i = 33;
        do {
            DrawLine3D(a, b, hdc);
            a[2] += step;
            b[2] += step;
        } while (--i);
        DeleteObject(SelectObject(hdc, old));
        old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(50, 50, 255)));
        step = (float)(g_GridSize * 16);
        a[1] = b[1] = g_View.pos[1];
        a[0] = step + g_View.pos[0];
        b[0] = g_View.pos[0] - step;
        a[2] = b[2] = g_View.pos[2];
        DrawLine3D(a, b, hdc);
        step = (float)(g_GridSize * 16);
        a[1] = b[1] = g_View.pos[1];
        a[2] = step + g_View.pos[2];
        b[2] = g_View.pos[2] - step;
    } else if (g_ViewMode == VIEW_SIDE) {
        a[0] = b[0] = g_View.pos[0];
        a[1] = b[1] = GRID0(g_View.pos[1]);
        a[2] = GRID0(g_View.pos[2]);
        b[2] = (float)(g_GridSize * 32) + a[2];
        i = 33;
        do {
            DrawLine3D(a, b, hdc);
            a[1] += step;
            b[1] += step;
        } while (--i);
        a[1] = GRID0(g_View.pos[1]);
        b[1] = (float)(g_GridSize * 32) + a[1];
        a[2] = b[2] = GRID0(g_View.pos[2]);
        i = 33;
        do {
            DrawLine3D(a, b, hdc);
            a[2] += step;
            b[2] += step;
        } while (--i);
        DeleteObject(SelectObject(hdc, old));
        old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(50, 50, 255)));
        step = (float)(g_GridSize * 16);
        a[1] = b[1] = g_View.pos[1];
        a[0] = b[0] = g_View.pos[0];
        a[2] = step + g_View.pos[2];
        b[2] = g_View.pos[2] - step;
        DrawLine3D(a, b, hdc);
        step = (float)(g_GridSize * 16);
        a[2] = b[2] = g_View.pos[2];
        a[1] = step + g_View.pos[1];
        b[1] = g_View.pos[1] - step;
    } else {
        goto done;
    }
    a[0] = b[0] = g_View.pos[0];
    DrawLine3D(a, b, hdc);
done:
    DeleteObject(SelectObject(hdc, old));
    SetROP2(hdc, R2_COPYPEN);
}

// 0x40e770: shows the point of the model under the mouse (x, y) at the top
// left of the window.
void DrawCoords(HWND hwnd, HDC hdc, int x, int y)
{
    RECT rc;
    float px, py, pz;
    char text[80];

    if (g_RenderMode)
        return;
    GetClientRect(hwnd, &rc);
    rc.top += 10;
    rc.left += 10;
    if (ScreenToWorld(x, y, &px, &py, &pz))
        sprintf(text, "(%.4f, %.4f, %.4f)   ", px, py, pz);
    else
        sprintf(text, "N/A                                                     ");
    DrawText(hdc, text, -1, &rc, DT_SINGLELINE | DT_NOCLIP);
}

#define VF_ALLEDGES     0x200   // g_ViewFlags: all the edges, not only the shown ones
#define VF_SELONLY      0x400   // only the selected triangles

// 0x40e840: draws the edges of the triangles of an object (the selected
// ones in white).
void DrawObjectEdges(OEDOBJECT *o, HDC hdc)
{
    HGDIOBJ old;
    COLORREF color, c;
    int i;
    OEDPOLY *p;
    VEC3 a, b;

    color = RGB(200, 200, 200);
    old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(200, 200, 200)));
    for (i = 0, p = o->polys; i < o->npolys; i++, p++) {
        if (g_LayerMode == LAYER_MATERIALS && !g_LayerVisible[LAYER_MATERIALS][p->mat])
            continue;
        if ((g_ViewFlags & VF_SELONLY) && !p->selected)
            continue;
        c = p->selected ? RGB(255, 255, 255) : RGB(200, 200, 200);
        if (c != color) {
            DeleteObject(SelectObject(hdc, old));
            old = SelectObject(hdc, CreatePen(PS_SOLID, 1, c));
            color = c;
        }
        if ((g_ViewFlags & VF_ALLEDGES) || p->edge[0]) {
            a = o->verts[p->v[0]].pos;
            b = o->verts[p->v[1]].pos;
            DrawLine3D(&a.x, &b.x, hdc);
        }
        if ((g_ViewFlags & VF_ALLEDGES) || p->edge[1]) {
            a = o->verts[p->v[1]].pos;
            b = o->verts[p->v[2]].pos;
            DrawLine3D(&a.x, &b.x, hdc);
        }
        if ((g_ViewFlags & VF_ALLEDGES) || p->edge[2]) {
            a = o->verts[p->v[2]].pos;
            b = o->verts[p->v[0]].pos;
            DrawLine3D(&a.x, &b.x, hdc);
        }
    }
    DeleteObject(SelectObject(hdc, old));
}

// 0x40eac0: draws an arrow from o along x (twice its unit length) with a
// head in the directions y and z.
void DrawArrow(VEC3 *o, VEC3 *x, VEC3 *y, VEC3 *z, HDC hdc)
{
    VEC3 sx, sy, sz, tip, e;

    x->Normalize();
    y->Normalize();
    z->Normalize();
    *x = *x + *x;
    sx = *x * 0.25f;
    sy = *y * 0.25f;
    sz = *z * 0.25f;
    tip = *o + *x;
    DrawLine3D(&o->x, &tip.x, hdc);
    e = tip - (sx + sy);
    DrawLine3D(&tip.x, &e.x, hdc);
    e = tip - (sx - sy);
    DrawLine3D(&tip.x, &e.x, hdc);
    e = tip - (sx + sz);
    DrawLine3D(&tip.x, &e.x, hdc);
    e = tip - (sx - sz);
    DrawLine3D(&tip.x, &e.x, hdc);
}

// 0x40edf0: draws the projectors of the materials of an object: the frame
// of each triangle with a projector, turned by the yaw and the pitch of
// the projector, and its axes.
void DrawProjectors(MODEL *m, OEDOBJECT *o, HDC hdc)
{
    HGDIOBJ old;
    int i;
    OEDPOLY *p;
    MATERIAL *mat;
    FRAME4 f;
    VEC3 a, b, c, d, nx, ny, nz;

    old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(0, 128, 255)));
    for (i = 0, p = o->polys; i < o->npolys; i++, p++) {
        mat = &m->mats[p->mat];
        if (!mat->projector)
            continue;
        f = *PolyFrame(o, i);
        if (f.w == 0.0f)
            continue;
        RotateFrame(&f, -mat->projyaw, -mat->projpitch);
        a = f.o + f.x;
        b = f.o + f.x + f.y;
        c = f.o + f.y;
        DrawLine3D(&f.o.x, &a.x, hdc);
        DrawLine3D(&a.x, &b.x, hdc);
        DrawLine3D(&b.x, &c.x, hdc);
        DrawLine3D(&c.x, &f.o.x, hdc);
        nz = -f.z;
        nx = f.x;
        ny = f.y;
        DrawArrow(&f.o, &nz, &nx, &ny, hdc);
        nz = -f.z;
        nx = f.x;
        ny = f.y;
        DrawArrow(&a, &nz, &nx, &ny, hdc);
        nz = -f.z;
        nx = f.x;
        ny = f.y;
        DrawArrow(&b, &nz, &nx, &ny, hdc);
        nz = -f.z;
        nx = f.x;
        ny = f.y;
        DrawArrow(&c, &nz, &nx, &ny, hdc);
    }
    DeleteObject(SelectObject(hdc, old));
}

// The three circles of a sphere of radius r around c, in 32 steps.
#define SPHERE(c, r) \
    s0 = 0.0f; \
    c0 = 1.0f; \
    for (i = 1; i <= 32; i++) { \
        ang = (float)i * 3.1415927f / 16.0f; \
        s = (float)sin(ang); \
        co = (float)cos(ang); \
        a.x = (c).x; a.y = s0 * (r) + (c).y; a.z = c0 * (r) + (c).z; \
        b.x = (c).x; b.y = s * (r) + (c).y; b.z = co * (r) + (c).z; \
        DrawLine3D(&a.x, &b.x, hdc); \
        a.x = s0 * (r) + (c).x; a.y = (c).y; a.z = c0 * (r) + (c).z; \
        b.x = s * (r) + (c).x; b.y = (c).y; b.z = co * (r) + (c).z; \
        DrawLine3D(&a.x, &b.x, hdc); \
        a.x = s0 * (r) + (c).x; a.y = c0 * (r) + (c).y; a.z = (c).z; \
        b.x = s * (r) + (c).x; b.y = co * (r) + (c).y; b.z = (c).z; \
        DrawLine3D(&a.x, &b.x, hdc); \
        s0 = s; \
        c0 = co; \
    }

// 0x40f110: draws the two spheres of a light of the model.
void DrawSpheres(OEDLIGHT *pt, HDC hdc)
{
    HGDIOBJ old;
    int i;
    float ang, s, co, s0, c0;
    VEC3 a, b;

    old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(255, 224, 96)));
    SPHERE(pt->pos, pt->radius1);
    DeleteObject(SelectObject(hdc, old));
    old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(160, 128, 48)));
    SPHERE(pt->pos, pt->radius2);
    DeleteObject(SelectObject(hdc, old));
}

// 0x40f580: draws the edges of a part in the colour of its type.
void DrawPart(OEDPART *pt, HDC hdc)
{
    HGDIOBJ old;
    int i;
    OEDPOLY *p;
    VEC3 a, b;

    if (!pt->type)
        return;
    if (pt->flags & 1)
        old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(255, 100, 100)));
    else if (pt->type == 4)
        old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(255, 255, 100)));
    else if (pt->type == 9)
        old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(255, 200, 100)));
    else if (pt->type == 6)
        old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(255, 255, 100)));
    else if (pt->type == 7)
        old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(255, 255, 100)));
    else if (pt->type == 8)
        old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(128, 128, 128)));
    else if (pt->type == 16)
        old = SelectObject(hdc, CreatePen(PS_DOT, 1, RGB(255, 255, 100)));
    else if (pt->type == 17)
        old = SelectObject(hdc, CreatePen(PS_DOT, 1, RGB(255, 255, 100)));
    else if (pt->type == 18)
        old = SelectObject(hdc, CreatePen(PS_DOT, 1, RGB(255, 255, 100)));
    else if (pt->type == 20) {
        old = SelectObject(hdc, CreatePen(PS_DOT, 1, RGB(64, 160, 255)));
        SetBkColor(hdc, RGB(0, 0, 0));
    } else if (pt->type == 21) {
        old = SelectObject(hdc, CreatePen(PS_DOT, 1, RGB(64, 128, 255)));
        SetBkColor(hdc, RGB(32, 32, 255));
    } else if (pt->type == 22) {
        old = SelectObject(hdc, CreatePen(PS_DOT, 1, RGB(32, 255, 64)));
        SetBkColor(hdc, RGB(32, 32, 255));
    } else if (pt->type == 23) {
        old = SelectObject(hdc, CreatePen(PS_DOT, 1, RGB(192, 128, 64)));
        SetBkColor(hdc, RGB(32, 32, 255));
    } else
        old = SelectObject(hdc, CreatePen(PS_SOLID, 1, RGB(100, 255, 100)));
    for (i = 0, p = pt->polys; i < pt->npolys; i++, p++) {
        if (p->edge[0]) {
            a = pt->verts[p->v[0]].pos;
            b = pt->verts[p->v[1]].pos;
            DrawLine3D(&a.x, &b.x, hdc);
        }
        if (p->edge[1]) {
            a = pt->verts[p->v[1]].pos;
            b = pt->verts[p->v[2]].pos;
            DrawLine3D(&a.x, &b.x, hdc);
        }
        if (p->edge[2]) {
            a = pt->verts[p->v[2]].pos;
            b = pt->verts[p->v[0]].pos;
            DrawLine3D(&a.x, &b.x, hdc);
        }
    }
    DeleteObject(SelectObject(hdc, old));
}

#define VF_OBJECTS      0x00100
#define VF_CENTERS      0x00800
#define VF_ATTACH       0x01000
#define VF_PARTS        0x02000
#define VF_LIGHTS       0x04000
#define VF_UPS          0x08000
#define VF_NAMES        0x10000

// The unit vector of an axis (halved first).
#define UNITAXIS(u, a) \
    t = (a) * 0.5f; \
    l = 1.0f / (float)sqrt(t.z * t.z + t.x * t.x + t.y * t.y); \
    u = t * l

// 0x40f850: draws the model m in the CAD view rc (mode: VIEW_*): the grid,
// the objects, the points, the parts, the spheres and the "up" points.
void DrawPage(RECT rc, HDC hdc, MODEL *m, int mode)
{
    int i;
    int sx, sy;
    int bk, align;
    char text[256];
    VEC3 v, e, t, u;
    float l;
    HGDIOBJ pen1, pen2, pen3, old;
    OEDUP *up;

    if (g_RenderMode)
        return;
    SetupView(rc.left, rc.top, rc.right, rc.bottom, hdc, mode);
    DrawGrid(hdc, FALSE);
    if (g_ViewFlags & VF_OBJECTS) {
        if (g_LayerMode == LAYER_OBJECTS) {
            for (i = 0; i < m->nobjects; i++)
                if (g_LayerVisible[LAYER_OBJECTS][i])
                    DrawObjectEdges(&m->objects[i], hdc);
        } else {
            for (i = 0; i < m->nobjects; i++)
                DrawObjectEdges(&m->objects[i], hdc);
        }
        for (i = 0; i < m->nobjects; i++)
            DrawProjectors(m, &m->objects[i], hdc);
    }
    if (g_ViewFlags & VF_ATTACH) {
        for (i = 0; i < m->nattach; i++) {
            v = m->attach[i].pos;
            DrawPoint(&v.x, RGB(255, 100, 255), hdc);
            if (g_ViewFlags & VF_NAMES) {
                bk = SetBkMode(hdc, TRANSPARENT);
                if (WorldToScreen(&v.x, &sx, &sy)) {
                    align = SetTextAlign(hdc, TA_RIGHT);
                    SetTextColor(hdc, RGB(255, 255, 0));
                    sprintf(text, m->attach[i].name);
                    TextOut(hdc, sx, sy, text, strlen(text));
                    SetBkMode(hdc, bk);
                    SetTextAlign(hdc, align);
                }
            }
        }
    }
    if (g_ViewFlags & VF_CENTERS) {
        pen1 = CreatePen(PS_SOLID, 1, RGB(0x90, 0x90, 0));
        pen2 = CreatePen(PS_SOLID, 1, RGB(0xc0, 0x60, 0x60));
        pen3 = CreatePen(PS_SOLID, 1, RGB(0xc0, 0, 0));
        old = SelectObject(hdc, pen1);
        for (i = 0; i < m->ncenters; i++) {
            v = m->centers[i].pos;
            DrawPoint(&v.x, RGB(255, 100, 255), hdc);
            SelectObject(hdc, pen1);
            UNITAXIS(u, m->centers[i].axis[0]);
            e = v + u;
            DrawLine3D(&v.x, &e.x, hdc);
            SelectObject(hdc, pen2);
            UNITAXIS(u, m->centers[i].axis[1]);
            e = v + u;
            DrawLine3D(&v.x, &e.x, hdc);
            SelectObject(hdc, pen3);
            UNITAXIS(u, m->centers[i].axis[2]);
            e = v + u;
            DrawLine3D(&v.x, &e.x, hdc);
            if (g_ViewFlags & VF_NAMES) {
                bk = SetBkMode(hdc, TRANSPARENT);
                if (WorldToScreen(&v.x, &sx, &sy)) {
                    SetTextColor(hdc, RGB(255, 255, 0));
                    sprintf(text, "_%02ld", i + 1);
                    TextOut(hdc, sx, sy, text, strlen(text));
                    SetBkMode(hdc, bk);
                }
            }
        }
        SelectObject(hdc, old);
        DeleteObject(pen3);
        DeleteObject(pen2);
        DeleteObject(pen1);
    }
    if (g_ViewFlags & VF_PARTS) {
        for (i = 0; i < m->nparts; i++) {
            if (g_LayerMode == LAYER_PARTS ? g_LayerVisible[LAYER_PARTS][i]
                    : (g_LayerMode != LAYER_OBJECTS || g_LayerVisible[LAYER_OBJECTS][m->parts[i].object]))
                DrawPart(&m->parts[i], hdc);
        }
    }
    if (g_ViewFlags & VF_LIGHTS) {
        for (i = 0; i < m->nlights; i++)
            DrawSpheres(&m->lights[i], hdc);
    }
    if (g_ViewFlags & VF_UPS) {
        pen1 = CreatePen(PS_SOLID, 1, RGB(0x90, 0x90, 0));
        for (i = 0; i < m->nups; i++) {
            VEC3 x, y, z;

            up = &m->ups[i];
            v = up->pos;
            old = SelectObject(hdc, pen1);
            x = up->axis[0];
            y = up->axis[1];
            z = up->axis[2];
            DrawArrow(&v, &x, &y, &z, hdc);
            SelectObject(hdc, old);
            DrawPoint(&v.x, RGB(255, 100, 255), hdc);
            if (g_ViewFlags & VF_NAMES) {
                bk = SetBkMode(hdc, TRANSPARENT);
                if (WorldToScreen(&v.x, &sx, &sy)) {
                    SetTextColor(hdc, RGB(255, 255, 0));
                    if (up->kind == 'L')
                        sprintf(text, "UPL %s", up->name);
                    else if (up->kind == 'G')
                        sprintf(text, "UPG %s", up->name);
                    else if (up->kind == 'S')
                        sprintf(text, "UPS %s", up->name);
                    else
                        sprintf(text, "UP %s", up->name);
                    TextOut(hdc, sx, sy, text, strlen(text));
                    SetBkMode(hdc, bk);
                }
            }
        }
        DeleteObject(pen1);
    }
}
