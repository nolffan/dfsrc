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

/* An item of the map of a view (0x17c bytes). */
typedef struct MAPITEM {
    char unknown00[0x50];
    int radius;                         /* +0x50 */
    char unknown54[0x17c - 0x54];
} MAPITEM;

/* The map of a view. */
typedef struct MAP {
    char unknown0000000[0x15c1380];
    MAPITEM items[1];                   /* +0x15c1380 */
} MAP;

/* A vertex of a mesh of a model (8 bytes). */
typedef struct MVERTEX {
    short x;
    short y;
    short z;
    short unknown6;
} MVERTEX;

/* A face of a mesh of a model (0x2c bytes). */
typedef struct MFACE {
    short v[3];
    char unknown06[0x2c - 6];
} MFACE;

/* A mesh of a model (0x80 bytes). */
typedef struct MMESH {
    int unknown00[2];
    MVERTEX *verts;                     /* +0x08 */
    int nfaces;                         /* +0x0c */
    MFACE *faces;                       /* +0x10 */
    char unknown14[0x80 - 0x14];
} MMESH;

/* A model (only the fields that this file uses). */
typedef struct MODEL {
    char unknown00[0x48];
    int nmeshes;                        /* +0x48 */
    MMESH *meshes;                      /* +0x4c */
} MODEL;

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
static __inline void DrawProjLine(VIEW *v, VEC3 *p0, VEC3 *p1, DWORD color)
{
    float x0, y0, x1, y1, w;

    x0 = p0->x;
    y0 = p0->y;
    x1 = p1->x;
    y1 = p1->y;
    if (v->perspective) {
        w = 2048.0f / p0->z;
        x0 = p0->x / w;
        y0 = p0->y / w;
        w = 2048.0f / p1->z;
        x1 = p1->x / w;
        y1 = p1->y / w;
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
    VEC3 p0;
    VEC3 p1;

    v = g_Proj.view;
    wide = 0;
    zoom = v->zoom;
    if (zoom <= 0x40)
        wide = 1;
    scale = zoom * 0.00390625f;
    p0.x = (-g_Proj.sin5 * a->x - g_Proj.cos5 * a->z) * scale + g_Proj.cx;
    p0.y = (g_Proj.sin6 * a->x * g_Proj.cos5 - g_Proj.cos6 * a->y -
             a->z * (g_Proj.sin6 * g_Proj.sin5)) * scale + g_Proj.cy;
    p0.z = (float)g_Proj.depth;
    p1.x = (-g_Proj.sin5 * b->x - g_Proj.cos5 * b->z) * scale + g_Proj.cx;
    p1.y = (g_Proj.sin6 * b->x * g_Proj.cos5 - g_Proj.cos6 * b->y -
             g_Proj.sin6 * g_Proj.sin5 * b->z) * scale + g_Proj.cy;
    p1.z = (float)g_Proj.depth;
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
            DrawProjLine(g_Proj.view, &p0, &p1, 0xffff);
        else if (!wide && (under0 || under1))
            DrawProjLine(g_Proj.view, &p0, &p1, 0xff0000);
        else
            DrawProjLine(g_Proj.view, &p0, &p1, g_Proj.color);
        return;
    }
    DrawProjLine(v, &p0, &p1, g_Proj.color);
}

/* near (1149/1178 bytes): the x87 registers of the start; retail keeps
 * zoom in a stack slot and cos(yaw) on the x87 stack, and keeps two
 * copies of sin(yaw). The loops are the same. */
/* 0x446bf0: draws the cylinder of the item n of the map of v: two circles
 * of its radius around (x, z), at the heights y0 and y1. */
void DrawItemCylinder(VIEW *v, int n, int x, int z, int y0, int y1, DWORD color)
{
    MAPITEM *it;
    int zoom;
    int radius;
    float yaw;
    float pitch;
    float sinyaw;
    float cosyaw;
    float sinpitch;
    float cospitch;
    float ax;
    float az;
    float ay;
    float fx;
    float fz;
    float fy0;
    float fy1;
    float r;
    float t;
    float scale;
    float cx;
    float cy;
    float px;
    float py;
    float pz;
    VEC3 p0;
    VEC3 p1;

    yaw = v->yaw * 0.017453279f;
    zoom = v->zoom;
    pitch = v->pitch * 0.017453279f;
    sinyaw = (float)sin(yaw);
    cosyaw = (float)cos(yaw);
    ax = v->x * sinyaw * -0.00390625f - v->y * cosyaw * 0.00390625f;
    az = v->y * sinyaw * 0.00390625f - v->x * cosyaw * 0.00390625f;
    ay = v->z * 0.00390625f;
    if (n < 0)
        return;
    it = &((MAP *)v->map)->items[n];
    if (!it)
        return;
    radius = it->radius << 8;
    fx = x * 0.00390625f;
    fz = z * 0.00390625f;
    fy0 = y0 * 0.00390625f;
    fy1 = y1 * 0.00390625f;
    p0.z = -1.0f;
    p1.z = -1.0f;
    sinpitch = (float)sin(pitch);
    cospitch = (float)cos(pitch);
    r = (float)radius;
    t = 0;
    px = r + fx + ax;
    py = fy0 + ay;
    pz = fz + az;
    scale = zoom * (1.0f / 65536.0f);
    cx = (float)(v->width >> 1);
    cy = (float)(v->height >> 1);
    p0.x = (-px * sinyaw - pz * cosyaw) * scale + cx;
    p0.y = (px * sinpitch * cosyaw - py * cospitch - pz * sinpitch * sinyaw) * scale + cy;
    for (; t <= 6.28318f; t += 0.09817469f) {
        px = (float)cos(t) * r + fx + ax;
        pz = (float)sin(t) * r + fz + az;
        p1.x = (-px * sinyaw - pz * cosyaw) * scale + cx;
        p1.y = (px * sinpitch * cosyaw - py * cospitch - pz * sinpitch * sinyaw) * scale + cy;
        DrawProjLine(v, &p0, &p1, color);
        p0 = p1;
    }
    if (fy0 != fy1) {
        t = 0;
        px = r + fx + ax;
        py = fy1 + ay;
        pz = fz + az;
        p0.x = (-px * sinyaw - pz * cosyaw) * scale + cx;
        p0.y = (px * sinpitch * cosyaw - py * cospitch - pz * sinpitch * sinyaw) * scale + cy;
        for (; t <= 6.28318f; t += 0.09817469f) {
            px = (float)cos(t) * r + fx + ax;
            pz = (float)sin(t) * r + fz + az;
            p1.x = (-px * sinyaw - pz * cosyaw) * scale + cx;
            p1.y = (px * sinpitch * cosyaw - py * cospitch - pz * sinpitch * sinyaw) * scale + cy;
            DrawProjLine(v, &p0, &p1, color);
            p0 = p1;
        }
    }
}

/* Projects the point a of the view (the locals of DrawBox) to p. */
#define BOXPROJECT(a, p)                                                      \
    (p).x = (-(a).x * sinyaw - (a).z * cosyaw) * scale + cx;                  \
    (p).y = ((a).x * sinpitch * cosyaw - (a).y * cospitch -                   \
             (a).z * sinpitch * sinyaw) * scale + cy

/* Draws the edge from (x0, y0, z0) to (x1, y1, z1) (DrawBox). */
#define BOXEDGE(x0, y0, z0, x1, y1, z1)                                       \
    a.x = x0;                                                                 \
    a.y = y0;                                                                 \
    a.z = z0;                                                                 \
    b.x = x1;                                                                 \
    b.y = y1;                                                                 \
    b.z = z1;                                                                 \
    BOXPROJECT(a, p0);                                                        \
    BOXPROJECT(b, p1);                                                        \
    DrawProjLine(v, &p0, &p1, color)

/* near (3947/3933 bytes): the x87 registers of the start (retail keeps
 * cos(yaw) on the x87 stack, as in DrawItemCylinder); the edges are the
 * same. */
/* 0x447090: draws the box from (x0, y0, z0) to (x1, y1, z1) (the 12
 * edges). */
void DrawBox(VIEW *v, int z0, int x0, int z1, int x1, int y0, int y1, DWORD color)
{
    int zoom;
    float yaw;
    float pitch;
    float sinyaw;
    float cosyaw;
    float sinpitch;
    float cospitch;
    float ax;
    float az;
    float ay;
    float fx0;
    float fx1;
    float fy0;
    float fy1;
    float fz0;
    float fz1;
    float scale;
    float cx;
    float cy;
    VEC3 a;
    VEC3 b;
    VEC3 p0;
    VEC3 p1;

    yaw = v->yaw * 0.017453279f;
    zoom = v->zoom;
    pitch = v->pitch * 0.017453279f;
    sinyaw = (float)sin(yaw);
    cosyaw = (float)cos(yaw);
    ax = v->x * sinyaw * -0.00390625f - v->y * cosyaw * 0.00390625f;
    az = v->y * sinyaw * 0.00390625f - v->x * cosyaw * 0.00390625f;
    ay = v->z * 0.00390625f;
    fz0 = z0 * 0.00390625f;
    fz1 = z1 * 0.00390625f;
    fx0 = x0 * 0.00390625f;
    fx1 = x1 * 0.00390625f;
    fy0 = y0 * 0.00390625f;
    fy1 = y1 * 0.00390625f;
    p0.z = -1.0f;
    p1.z = -1.0f;
    sinpitch = (float)sin(pitch);
    cospitch = (float)cos(pitch);
    scale = zoom * (1.0f / 65536.0f);
    cx = (float)(v->width >> 1);
    cy = (float)(v->height >> 1);
    BOXEDGE(fx0 + az, fy0 + ay, fz0 + ax, fx0 + az, fy0 + ay, fz1 + ax);
    BOXEDGE(fx0 + az, fy0 + ay, fz0 + ax, fx0 + az, fy1 + ay, fz0 + ax);
    BOXEDGE(fx0 + az, fy0 + ay, fz0 + ax, fx1 + az, fy0 + ay, fz0 + ax);
    BOXEDGE(fx1 + az, fy0 + ay, fz0 + ax, fx1 + az, fy1 + ay, fz0 + ax);
    BOXEDGE(fx1 + az, fy0 + ay, fz0 + ax, fx1 + az, fy0 + ay, fz1 + ax);
    BOXEDGE(fx0 + az, fy1 + ay, fz0 + ax, fx1 + az, fy1 + ay, fz0 + ax);
    BOXEDGE(fx0 + az, fy1 + ay, fz0 + ax, fx0 + az, fy1 + ay, fz1 + ax);
    BOXEDGE(fx1 + az, fy1 + ay, fz0 + ax, fx1 + az, fy1 + ay, fz1 + ax);
    BOXEDGE(fx0 + az, fy0 + ay, fz1 + ax, fx1 + az, fy0 + ay, fz1 + ax);
    BOXEDGE(fx0 + az, fy0 + ay, fz1 + ax, fx0 + az, fy1 + ay, fz1 + ax);
    BOXEDGE(fx1 + az, fy0 + ay, fz1 + ax, fx1 + az, fy1 + ay, fz1 + ax);
    BOXEDGE(fx0 + az, fy1 + ay, fz1 + ax, fx1 + az, fy1 + ay, fz1 + ax);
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

/* Turns the vertex p of a model by the angles of DrawModel and moves it
 * to its place. */
#define MODELPOINT(p, out)                                                    \
    vy = -p->y * 0.00390625f;                                                 \
    vz = p->z * 0.00390625f;                                                  \
    vx = p->x * 0.00390625f;                                                  \
    t1 = vz * sin9;                                                           \
    t2 = vx * cos9;                                                           \
    (out).z = t1 * sin8 + vy * cos8 - t2 * sin8 + ax + fx;                    \
    (out).y = vz * cos9 + vx * sin9 + ay + fz;                                \
    (out).x = vy * sin8 - t1 * cos8 + t2 * cos8 + az + fy

/* near (1013/986 bytes): VC6 pushes the arguments of the first DrawLine3D
 * before it computes p2 (retail after), thus the later stack offsets need
 * 32-bit displacements. */
/* 0x44a6c0: draws the triangles of the model m (wire), turned by a8 and
 * a9, at (x, y, z). */
void DrawModel(VIEW *v, int a2, int x, int y, int z, float a6, float a7, float a8, float a9,
               int a10, MODEL *m, int color, int mapx, int mapz, int mapy)
{
    MMESH *mesh;
    MFACE *f;
    MVERTEX *p;
    int i;
    float sin8;
    float cos8;
    float sin9;
    float cos9;
    float fx;
    float fy;
    float fz;
    float sin6;
    float cos6;
    float ax;
    float az;
    float ay;
    float vx;
    float vy;
    float vz;
    float t1;
    float t2;
    VEC3 p0;
    VEC3 p1;
    VEC3 p2;

    sin8 = (float)sin(a8);
    cos8 = (float)cos(a8);
    sin9 = (float)sin(a9);
    cos9 = (float)cos(a9);
    fx = x * (1.0f / 65536.0f);
    fy = y * (1.0f / 65536.0f);
    fz = z * (1.0f / 65536.0f);
    sin6 = (float)sin(a6);
    cos6 = (float)cos(a6);
    ax = v->x * sin6 * -(1.0f / 65536.0f) - v->y * cos6 * (1.0f / 65536.0f);
    az = v->y * sin6 * (1.0f / 65536.0f) - v->x * cos6 * (1.0f / 65536.0f);
    ay = v->z * (1.0f / 65536.0f);
    if (!m)
        return;
    SetView(v, x, y, z, a6, a7, a8, a9, color, mapx, mapz, mapy, 1);
    for (mesh = m->meshes; mesh < m->meshes + m->nmeshes; mesh++) {
        f = mesh->faces;
        for (i = 0; i < mesh->nfaces; i++, f++) {
            p = &mesh->verts[f->v[0]];
            MODELPOINT(p, p0);
            p = &mesh->verts[f->v[1]];
            MODELPOINT(p, p1);
            p = &mesh->verts[f->v[2]];
            MODELPOINT(p, p2);
            DrawLine3D(&p0, &p1);
            DrawLine3D(&p1, &p2);
            DrawLine3D(&p2, &p0);
        }
    }
}
