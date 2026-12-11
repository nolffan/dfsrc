/* view3d.c -- the wire view of the editor: the vectors, the projection of
 * the points of the map on the view, and the lines (clipped to the
 * surface) of the objects that the view shows.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x446550..). The name of the
 * file is ours; the file goes on after the range of e11 (0x44be5e).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <windows.h>

typedef struct VEC3 {
    float x;
    float y;
    float z;
} VEC3;

/* The surface of a view: 32-bit pixels, one pointer for each row. */
typedef struct SURFACE {
    int unknown0000;
    DWORD *rows[0x1000];                /* +0x0004 */
    int unknown4004;
    int width;                          /* +0x4008 */
    int height;                         /* +0x400c */
} SURFACE;

/* A view of the editor (only the fields that this file uses). */
typedef struct VIEW {
    char unknown000[0x408];
    int visible;                        /* +0x408 */
    int unknown40c;
    HWND hwnd;                          /* +0x410 */
    int unknown414[2];
    void *map;                          /* +0x41c */
    int unknown420;
    int width;                          /* +0x424 */
    int height;                         /* +0x428 */
    int unknown42c[2];
    SURFACE *surface;                   /* +0x434 */
    int yaw;                            /* +0x438 */
    int pitch;                          /* +0x43c */
    int unknown440[3];
    int x;                              /* +0x44c */
    int y;                              /* +0x450 */
    int z;                              /* +0x454 */
    int unknown458[3];
    int zoom;                           /* +0x464 */
    int unknown468[2];
    int hide;                           /* +0x470, hide the lines under the ground */
    int unknown474[3];
    int perspective;                    /* +0x480 */
} VIEW;

/* The projection of the view that SetView sets (0x5fd7e0). */
typedef struct PROJ {
    VIEW *view;                         /* +0x00 */
    int x;                              /* +0x04 */
    int y;                              /* +0x08 */
    int z;                              /* +0x0c */
    float a5;                           /* +0x10 */
    float a6;                           /* +0x14 */
    float a7;                           /* +0x18 */
    float a8;                           /* +0x1c */
    int color;                          /* +0x20 */
    int mapx;                           /* +0x24 */
    int mapz;                           /* +0x28 */
    int mapy;                           /* +0x2c */
    float sin7;                         /* +0x30 */
    float cos7;                         /* +0x34 */
    float sin8;                         /* +0x38 */
    float cos8;                         /* +0x3c */
    float sin5;                         /* +0x40 */
    float cos5;                         /* +0x44 */
    float sin6;                         /* +0x48 */
    float cos6;                         /* +0x4c */
    float ground;                       /* +0x50 */
    float fx;                           /* +0x54 */
    float fy;                           /* +0x58 */
    float fz;                           /* +0x5c */
    int unknown60[2];
    float camx;                         /* +0x68 */
    float camz;                         /* +0x6c */
    float camy;                         /* +0x70 */
    int cx;                             /* +0x74 */
    int cy;                             /* +0x78 */
    int depth;                          /* +0x7c */
    int hide;                           /* +0x80 */
} PROJ;

int med_424f90(void *map, int x, int z);                    /* 0x424f90 (e04), the height of the ground */

void DrawLine(VIEW *v, int x0, int y0, int x1, int y1, DWORD color);

PROJ g_Proj;                                                /* 0x5fd7e0 */

/* 0x446550 */
void Vec3Set(VEC3 *v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

/* 0x446570 */
void Vec3Add(VEC3 *a, VEC3 *b, VEC3 *out)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

/* 0x4465a0 */
void Vec3Sub(VEC3 *a, VEC3 *b, VEC3 *out)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

/* near: one load is scheduled other (retail loads hide after the fmul of
 * sin5 for camz, ours before). Tried: other places of the store of hide,
 * other orders of the products of camz. */
/* 0x4465d0: sets the projection of the view v. */
void SetView(VIEW *v, int x, int y, int z, float a5, float a6, float a7, float a8, int color,
             int mapx, int mapz, int mapy, int hide)
{
    g_Proj.view = v;
    g_Proj.x = x;
    g_Proj.y = y;
    g_Proj.z = z;
    g_Proj.a5 = a5;
    g_Proj.a6 = a6;
    g_Proj.a7 = a7;
    g_Proj.a8 = a8;
    g_Proj.color = color;
    g_Proj.mapx = mapx;
    g_Proj.mapz = mapz;
    g_Proj.mapy = mapy;
    g_Proj.sin7 = (float)sin(a7);
    g_Proj.cos7 = (float)cos(a7);
    g_Proj.sin8 = (float)sin(a8);
    g_Proj.cos8 = (float)cos(a8);
    g_Proj.sin5 = (float)sin(a5);
    g_Proj.cos5 = (float)cos(a5);
    g_Proj.sin6 = (float)sin(a6);
    g_Proj.cos6 = (float)cos(a6);
    g_Proj.ground = ((float)med_424f90(v->map, mapx, mapz) + mapy) * (1.0f / 65536.0f);
    g_Proj.fx = x * (1.0f / 65536.0f);
    g_Proj.fy = y * (1.0f / 65536.0f);
    g_Proj.fz = z * (1.0f / 65536.0f);
    g_Proj.camx = (-v->x * g_Proj.sin5 - v->y * g_Proj.cos5) * (1.0f / 65536.0f);
    g_Proj.camz = (v->y * g_Proj.sin5 - v->x * g_Proj.cos5) * (1.0f / 65536.0f);
    g_Proj.camy = v->z * (1.0f / 65536.0f);
    g_Proj.cx = v->width >> 1;
    g_Proj.cy = v->height >> 1;
    g_Proj.depth = 0x400;
    g_Proj.hide = hide;
}

/* Draws the line between two projected points (x, y and the depth). */
static __inline void DrawProjLine(VIEW *v, float *p0, float *p1, DWORD color)
{
    float x0, y0, x1, y1, w;

    x0 = p0[0];
    y0 = p0[1];
    x1 = p1[0];
    y1 = p1[1];
    if (v->perspective) {
        w = 2048.0f / p0[2];
        x0 = p0[0] / w;
        y0 = p0[1] / w;
        w = 2048.0f / p1[2];
        x1 = p1[0] / w;
        y1 = p1[1] / w;
    }
    DrawLine(v, (int)x0, (int)y0, (int)x1, (int)y1, color);
}

/* 0x4467a0: draws the line from a to b. With hide, a line under the
 * ground is blue and a line with one end under the ground is red. */
void DrawLine3D(VEC3 *a, VEC3 *b)
{
    VIEW *v;
    int zoom;
    int wide;
    int under0;
    int under1;
    float scale;
    float h1;
    float h0;
    float p0[3];
    float p1[3];

    v = g_Proj.view;
    wide = 0;
    zoom = v->zoom;
    if (zoom <= 0x40)
        wide = 1;
    scale = zoom * 0.00390625f;
    p0[0] = (-g_Proj.sin5 * a->x - g_Proj.cos5 * a->z) * scale + g_Proj.cx;
    p0[1] = (g_Proj.sin6 * a->x * g_Proj.cos5 - g_Proj.cos6 * a->y -
             a->z * (g_Proj.sin6 * g_Proj.sin5)) * scale + g_Proj.cy;
    p0[2] = (float)g_Proj.depth;
    p1[0] = (-g_Proj.sin5 * b->x - g_Proj.cos5 * b->z) * scale + g_Proj.cx;
    p1[1] = (g_Proj.sin6 * b->x * g_Proj.cos5 - g_Proj.cos6 * b->y -
             g_Proj.sin6 * g_Proj.sin5 * b->z) * scale + g_Proj.cy;
    p1[2] = (float)g_Proj.depth;
    if (v->hide && g_Proj.hide) {
        h0 = a->y - g_Proj.fz - g_Proj.camy + g_Proj.ground;
        under0 = med_424f90(g_Proj.view->map,
                            g_Proj.mapx - (int)((a->x - g_Proj.fx - g_Proj.camx) * -65536.0f),
                            g_Proj.mapz - (int)((a->z - g_Proj.fy - g_Proj.camz) * -65536.0f)) *
                     (1.0f / 65536.0f) > h0;
        h1 = b->y - g_Proj.fz - g_Proj.camy + g_Proj.ground;
        under1 = med_424f90(g_Proj.view->map,
                            g_Proj.mapx - (int)((b->x - g_Proj.fx - g_Proj.camx) * -65536.0f),
                            g_Proj.mapz - (int)((b->z - g_Proj.fy - g_Proj.camz) * -65536.0f)) *
                     (1.0f / 65536.0f) > h1;
        if (under0 && under1)
            DrawProjLine(g_Proj.view, p0, p1, 0xffff);
        else if (!wide && (under0 || under1))
            DrawProjLine(g_Proj.view, p0, p1, 0xff0000);
        else
            DrawProjLine(g_Proj.view, p0, p1, g_Proj.color);
        return;
    }
    DrawProjLine(v, p0, p1, g_Proj.color);
}

/* 0x448c70: draws the view again. */
void InvalidateView(VIEW *v)
{
    if (v->visible)
        InvalidateRect(v->hwnd, 0, 0);
}

/* near (same size): the registers of the points and the codes (retail
 * keeps x0 in esi and c1 in edx, ours x0 in ecx and c0 in edx). Tried:
 * other names, other orders of the clears, an inline OutCode. */
/* 0x448c90: draws a line on the surface of the view, clipped to the
 * surface (the codes of Cohen and Sutherland). */
void DrawLine(VIEW *v, int x0, int y0, int x1, int y1, DWORD color)
{
    SURFACE *s;
    int xmax;
    int ymax;
    int c0;
    int c1;
    int d;
    int dx;
    int dy;
    int step;
    int f;

    s = v->surface;
    xmax = s->width - 1;
    ymax = s->height - 1;
    c0 = 0;
    c1 = 0;
    if (x0 < 0)
        c0 = 8;
    if (x0 > xmax)
        c0 |= 4;
    if (y0 < 0)
        c0 |= 2;
    if (y0 > ymax)
        c0 |= 1;
    if (x1 < 0)
        c1 = 8;
    if (x1 > xmax)
        c1 |= 4;
    if (y1 < 0)
        c1 |= 2;
    if (y1 > ymax)
        c1 |= 1;
    if (c0 & c1)
        return;
    if (c0 | c1) {
        d = c0 ^ c1;
        if (d & 8) {
            if (c0 & 8) {
                y0 -= (y1 - y0) * x0 / (x1 - x0);
                x0 = 0;
            } else {
                y1 -= (y0 - y1) * x1 / (x0 - x1);
                x1 = 0;
            }
        }
        if (d & 4) {
            if (c0 & 4) {
                y0 += (xmax - x0) * (y1 - y0) / (x1 - x0);
                x0 = xmax;
            } else {
                y1 += (xmax - x1) * (y0 - y1) / (x0 - x1);
                x1 = xmax;
            }
        }
        c0 = 0;
        c1 = 0;
        if (y0 < 0)
            c0 = 2;
        if (y0 > ymax)
            c0 |= 1;
        if (y1 < 0)
            c1 = 2;
        if (y1 > ymax)
            c1 |= 1;
        if (c0 & c1)
            return;
        d = c0 ^ c1;
        if (d & 2) {
            if (c0 & 2) {
                x0 -= (x1 - x0) * y0 / (y1 - y0);
                y0 = 0;
            } else {
                x1 -= (x0 - x1) * y1 / (y0 - y1);
                y1 = 0;
            }
        }
        if (d & 1) {
            if (c0 & 1) {
                x0 += (ymax - y0) * (x1 - x0) / (y1 - y0);
                y0 = ymax;
            } else {
                x1 += (ymax - y1) * (x0 - x1) / (y0 - y1);
                y1 = ymax;
            }
        }
    }
    dx = x1 - x0;
    dy = y1 - y0;
    if (!dx && !dy) {
        s->rows[y0][x0] = color;
        return;
    }
    if (abs(dx) > abs(dy)) {
        if (x0 > x1) {
            x0 ^= x1;
            x1 ^= x0;
            x0 ^= x1;
            y0 = y1;
        }
        step = (dy << 16) / dx;
        f = (y0 << 16) + 0x8000;
        for (; x0 <= x1; x0++) {
            s->rows[f >> 16][x0] = color;
            f += step;
        }
    } else {
        if (y0 > y1) {
            y0 ^= y1;
            y1 ^= y0;
            y0 ^= y1;
            x0 = x1;
        }
        step = (dx << 16) / dy;
        f = (x0 << 16) + 0x8000;
        for (; y0 <= y1; y0++) {
            s->rows[y0][f >> 16] = color;
            f += step;
        }
    }
}
