/* view3d.c -- the wire view of the editor: the vectors, the projection of
 * the points of the map on the view, and the lines (clipped to the
 * surface) of the objects that the view shows.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x446550..0x44d58a). The
 * name of the file is ours; view3dwnd.c (0x44d590..) is the rest of the
 * same original file.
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
    int orgx;                           /* +0x440, the origin of the view */
    int orgy;                           /* +0x444 */
    int orgz;                           /* +0x448 */
    int x;                              /* +0x44c */
    int y;                              /* +0x450 */
    int z;                              /* +0x454 */
    int unknown458[3];
    int zoom;                           /* +0x464 */
    int unknown468[2];
    int hide;                           /* +0x470, hide the lines under the ground */
    int unknown474[3];
    int perspective;                    /* +0x480 */
    int unknown484[9];
    int sel;                            /* +0x4a8, the selected item */
} VIEW;

/* An item of the map of a view (0x17c bytes). */
typedef struct MAPITEM {
    int unknown00[3];
    int x;                              /* +0x0c */
    int y;                              /* +0x10 */
    int z;                              /* +0x14 */
    char unknown18[0x50 - 0x18];
    int radius;                         /* +0x50 */
    char unknown54[0xd8 - 0x54];
    int def;                            /* +0xd8, the index of its definition */
    char unknown_dc[0x17c - 0xdc];
} MAPITEM;

/* The map of a view. */
typedef struct MAP {
    char unknown0000000[0x1d4];
    unsigned int flags1d4;              /* +0x1d4, bit 0: the mission has its own water */
    int unknown1d8[3];
    int water1e4;                       /* +0x1e4, the height of its water (in half metres?) */
    char unknown1e8[0x4d0 - 0x1e8];
    int water4d0;                       /* +0x4d0, the height of the water of the terrain */
    char unknown4d4[0x15c1380 - 0x4d4];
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
    char unknown50[0x64 - 0x50];
    int radius;                         /* +0x64, 16.16 */
} MODEL;

/* A record of the indices of a GPM model: a header of 0x28 bytes, then n
 * indices. */
typedef struct GREC {
    int unknown00[2];
    unsigned short n;                   /* +0x08, the number of the indices */
    unsigned short unknown0a;
    int kind;                           /* +0x0c, 0: triangles, 1: a strip */
    int base;                           /* +0x10, the first vertex */
    int unknown14[5];
    unsigned short idx[1];              /* +0x28 */
} GREC;

/* A record of the indices of the other format of a GPM model: a header
 * of 0x30 bytes, then n indices. */
typedef struct GREC2 {
    int unknown00[2];
    unsigned short n;                   /* +0x08, the number of the indices */
    unsigned short unknown0a;
    int kind;                           /* +0x0c, 0: triangles, 1: a strip */
    int base;                           /* +0x10, the first vertex */
    int unknown14[7];
    unsigned short idx[1];              /* +0x30 */
} GREC2;

/* The lists of the records of a group (0x20 bytes). */
typedef struct GSUB {
    GREC *recs1;                        /* +0x00 */
    int nrecs1;                         /* +0x04 */
    GREC *recs2;                        /* +0x08 */
    int nrecs2;                         /* +0x0c */
    int unknown10[4];
} GSUB;

/* A group of an object of a GPM model (0x48 bytes). */
typedef struct GGROUP {
    GSUB *subs;                         /* +0x00 */
    int unknown04[0x11];
} GGROUP;

/* An object (a level of detail) of a GPM model (gpm.cpp GPMOBJ). */
typedef struct GOBJ {
    int unknown00[4];
    int ngroups;                        /* +0x10 */
    GGROUP *groups;                     /* +0x14 */
    char unknown18[0x54 - 0x18];
    GSUB **reclist;                     /* +0x54 */
} GOBJ;

/* A vertex of a GPM model (0x2c bytes). */
typedef struct GVERT {
    float x;
    float y;
    float z;
    float unknown0c[8];
} GVERT;

/* A vertex of the other format of a GPM model (0x3c bytes). */
typedef struct GVERT2 {
    float x;
    float y;
    float z;
    float unknown0c[12];
} GVERT2;

/* A mark of the mesh of a GPM model (0x0c bytes, 16.16). */
typedef struct GMARK {
    int x;
    int y;
    int z;
} GMARK;

/* The mesh of a GPM model (gpm.cpp GPMMESH). */
typedef struct GMESH {
    char unknown00[0x50];
    int nmarks;                         /* +0x50 */
    GMARK *marks;                       /* +0x54 */
} GMESH;

/* A GPM model (gpm.cpp CModel; only the fields that this file uses).
 * The offsets are 4 lower than the comments of gpm.cpp give. */
typedef struct GMODEL {
    char unknown00[0x84];
    GMESH *mesh;                        /* +0x84 */
    int unknown88;
    char *verts;                        /* +0x8c */
    GOBJ *obj0;                         /* +0x90, the first object */
} GMODEL;

/* The definition of an object (0x358 bytes). */
typedef struct OBJDEF {
    char unknown000[0x9c];
    struct MODEL *model;                /* +0x9c */
    char unknown0a0[0x358 - 0xa0];
} OBJDEF;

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

int GroundHeight(void *map, int x, int z);                    /* 0x424f90 (e04), the height of the ground */

void DrawLine(VIEW *v, int x0, int y0, int x1, int y1, DWORD color);
void DrawGpmModel2(VIEW *v, int a2, int x, int y, int z, float a6, float a7, float a8, float a9,
                   GMODEL *m, GOBJ *obj, int color, int mapx, int mapz, int mapy);
void DrawGpmModel3(VIEW *v, int x, int y, int z, float a6, float a7, float a8, float a9,
                   GMODEL *m, GOBJ *obj, int color, int mapx, int mapz, int mapy);

extern int g_8498300;                                       /* 0x8498300, the display flags */
extern OBJDEF *g_8c082c0;                                   /* 0x8c082c0 (e05), the object definitions */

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
    g_Proj.ground = ((float)GroundHeight(v->map, mapx, mapz) + mapy) * (1.0f / 65536.0f);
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
        under0 = GroundHeight(g_Proj.view->map,
                            g_Proj.mapx - (int)((a->x - g_Proj.fx - g_Proj.camx) * -65536.0f),
                            g_Proj.mapz - (int)((a->z - g_Proj.fy - g_Proj.camz) * -65536.0f)) *
                     (1.0f / 65536.0f) > h0;
        h1 = b->y - g_Proj.fz - g_Proj.camy + g_Proj.ground;
        under1 = GroundHeight(g_Proj.view->map,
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

/* near (same size): the order of the first loads (retail computes
 * radius << 8 before fx and keeps (float)radius on the x87 stack). The
 * start (s, c, then sinyaw and cosyaw again late) and the int centre are
 * as in retail. */
/* 0x446bf0: draws the cylinder of the item n of the map of v: two circles
 * of its radius around (x, z), at the heights y0 and y1. */
void DrawItemCylinder(VIEW *v, int n, int x, int z, int y0, int y1, DWORD color)
{
    MAPITEM *it;
    int zoom;
    int radius;
    int cx;
    int cy;
    float yaw;
    float pitch;
    float s;
    float c;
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
    float px;
    float py;
    float pz;
    VEC3 p0;
    VEC3 p1;

    yaw = v->yaw * 0.017453279f;
    zoom = v->zoom;
    pitch = v->pitch * 0.017453279f;
    s = (float)sin(yaw);
    c = (float)cos(yaw);
    ax = v->x * s * -0.00390625f - v->y * c * 0.00390625f;
    az = v->y * s * 0.00390625f - v->x * c * 0.00390625f;
    ay = v->z * 0.00390625f;
    if (n < 0)
        return;
    it = &((MAP *)v->map)->items[n];
    if (!it)
        return;
    radius = it->radius << 8;
    fx = x * 0.00390625f;
    cx = v->width >> 1;
    cy = v->height >> 1;
    fz = z * 0.00390625f;
    fy0 = y0 * 0.00390625f;
    fy1 = y1 * 0.00390625f;
    p0.z = -1.0f;
    p1.z = -1.0f;
    sinyaw = (float)sin(yaw);
    cosyaw = (float)cos(yaw);
    sinpitch = (float)sin(pitch);
    cospitch = (float)cos(pitch);
    r = (float)radius;
    t = 0;
    px = r + fx + ax;
    py = fy0 + ay;
    pz = fz + az;
    p0.x = (-px * sinyaw - pz * cosyaw) * (zoom * (1.0f / 65536.0f)) + cx;
    p0.y = (px * sinpitch * cosyaw - py * cospitch - pz * sinpitch * sinyaw) * (zoom * (1.0f / 65536.0f)) + cy;
    for (; t <= 6.28318f; t += 0.09817469f) {
        px = (float)cos(t) * r + fx + ax;
        pz = (float)sin(t) * r + fz + az;
        p1.x = (-px * sinyaw - pz * cosyaw) * (zoom * (1.0f / 65536.0f)) + cx;
        p1.y = (px * sinpitch * cosyaw - py * cospitch - pz * sinpitch * sinyaw) * (zoom * (1.0f / 65536.0f)) + cy;
        DrawProjLine(v, &p0, &p1, color);
        p0 = p1;
    }
    if (fy0 != fy1) {
        t = 0;
        px = r + fx + ax;
        py = fy1 + ay;
        pz = fz + az;
        p0.x = (-px * sinyaw - pz * cosyaw) * (zoom * (1.0f / 65536.0f)) + cx;
        p0.y = (px * sinpitch * cosyaw - py * cospitch - pz * sinpitch * sinyaw) * (zoom * (1.0f / 65536.0f)) + cy;
        for (; t <= 6.28318f; t += 0.09817469f) {
            px = (float)cos(t) * r + fx + ax;
            pz = (float)sin(t) * r + fz + az;
            p1.x = (-px * sinyaw - pz * cosyaw) * (zoom * (1.0f / 65536.0f)) + cx;
            p1.y = (px * sinpitch * cosyaw - py * cospitch - pz * sinpitch * sinyaw) * (zoom * (1.0f / 65536.0f)) + cy;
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

/* Projects the point a to p, with the zoom and the centre (int) of the
 * view (the locals of DrawSelAxes). */
#define AXPROJECT(a, p)                                                       \
    (p).x = (-(a).x * sinyaw - (a).z * cosyaw) *                             \
            (zoom * (1.0f / 65536.0f)) + cx;                                  \
    (p).y = ((a).x * sinpitch * cosyaw - (a).y * cospitch -                   \
             (a).z * sinpitch * sinyaw) * (zoom * (1.0f / 65536.0f)) + cy

/* Draws the edge from (x0, y0, z0) to (x1, y1, z1) in the colour c. */
#define AXEDGE(x0, y0, z0, x1, y1, z1, c)                                     \
    a.x = x0;                                                                 \
    a.y = y0;                                                                 \
    a.z = z0;                                                                 \
    b.x = x1;                                                                 \
    b.y = y1;                                                                 \
    b.z = z1;                                                                 \
    AXPROJECT(a, p0);                                                         \
    AXPROJECT(b, p1);                                                         \
    DrawProjLine(v, &p0, &p1, c)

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

/* near (1870/1946 bytes): the start is as in retail; the first edge is
 * not: retail keeps a.y and b.y apart (b.y goes through a temporary slot),
 * VC6 here shares the product a.y * cospitch. Tried: px/py/pz locals,
 * b.x = a.x copies, ay + 0.0f. */
/* 0x447ff0: draws the axes of the selected item (red: x, blue: y), with
 * an arrow head when the view has a pitch. Without a selection, the axes
 * are at the origin. */
void DrawSelAxes(VIEW *v)
{
    MAPITEM *it;
    MODEL *m;
    int zoom;
    int cx;
    int cy;
    int x;
    int y;
    int r;
    float yaw;
    float pitch;
    float s;
    float c;
    float sinyaw;
    float cosyaw;
    float sinpitch;
    float cospitch;
    float ax;
    float az;
    float ay;
    float fx;
    float fx0;
    float fx1;
    float fy;
    float fy0;
    float fy1;
    VEC3 a;
    VEC3 b;
    VEC3 p0;
    VEC3 p1;

    yaw = v->yaw * 0.017453279f;
    zoom = v->zoom;
    pitch = v->pitch * 0.017453279f;
    s = (float)sin(yaw);
    c = (float)cos(yaw);
    ax = v->x * s * -0.00390625f - v->y * c * 0.00390625f;
    az = v->y * s * 0.00390625f - v->x * c * 0.00390625f;
    ay = v->z * 0.00390625f;
    if (v->sel >= 0) {
        it = &((MAP *)v->map)->items[v->sel];
        m = g_8c082c0[it->def].model;
        x = it->x - v->orgx;
        y = it->y - v->orgy;
        if (m)
            r = (m->radius >> 16) + 3;
        else
            r = 3;
    } else {
        x = 0;
        y = 0;
        r = 0x420;
    }
    fx = x * 0.00390625f;
    fx0 = (x - (r << 16)) * 0.00390625f;
    fx1 = (x + 0x10000) * 0.00390625f;
    fy = y * 0.00390625f;
    fy0 = ((r << 16) + y) * 0.00390625f;
    fy1 = (y - 0x10000) * 0.00390625f;
    cx = v->width >> 1;
    cy = v->height >> 1;
    p0.z = -1.0f;
    p1.z = -1.0f;
    sinyaw = (float)sin(yaw);
    cosyaw = (float)cos(yaw);
    sinpitch = (float)sin(pitch);
    cospitch = (float)cos(pitch);
    AXEDGE(fy + az, ay, fx0 + ax, fy + az, ay, fx + ax, 0xff0000);
    if (v->pitch) {
        b.x = az - fy1;
        b.y = ay;
        b.z = fx1 + fx0 + ax;
        AXPROJECT(b, p1);
        DrawProjLine(v, &p0, &p1, 0xff0000);
        b.x = fy1 + az;
        AXPROJECT(b, p1);
        DrawProjLine(v, &p0, &p1, 0xff0000);
    }
    AXEDGE(fy0 + az, ay, fx + ax, fy + az, ay, fx + ax, 0xff);
    if (v->pitch) {
        b.x = fy1 + fy0 + az;
        b.y = ay;
        b.z = ax - fx1;
        AXPROJECT(b, p1);
        DrawProjLine(v, &p0, &p1, 0xff);
        b.z = fx1 + ax;
        AXPROJECT(b, p1);
        DrawProjLine(v, &p0, &p1, 0xff);
    }
}

/* Sets the pixel (x, y) of the surface of the view v, when it is in the
 * surface. */
static __inline void PutPixel(VIEW *v, int x, int y, DWORD color)
{
    SURFACE *s;
    int xmax;
    int ymax;
    int c;

    s = v->surface;
    xmax = s->width - 1;
    ymax = s->height - 1;
    c = 0;
    if (x < 0)
        c = 8;
    if (x > xmax)
        c |= 4;
    if (y < 0)
        c |= 2;
    if (y > ymax)
        c |= 1;
    if (!c)
        s->rows[y][x] = color;
}

/* near (1196/1242 bytes): the loops and the calls are as in retail;
 * retail pushes ebp only before the loops and keeps r, step and the
 * level in other registers. Not worked further. */
/* 0x448790: draws the water as a grid of points (display flag 0x400):
 * around the selected item, or in all the map without a selection. A
 * point shows where the ground is under the water. */
void DrawWater(VIEW *v)
{
    MAPITEM *it;
    MAP *map;
    MODEL *m;
    int zoom;
    int step;
    int r;
    int h;
    int x0;
    int px;
    int py;
    int i;
    int j;
    int level;
    int cx;
    int cy;
    int ix;
    int iy;
    float yaw;
    float pitch;
    float s;
    float c;
    float sinyaw;
    float cosyaw;
    float sinpitch;
    float cospitch;
    float ax;
    float az;
    float ay;
    float fx;
    float fy;
    float fz;
    float sx;
    float sy;

    yaw = v->yaw * 0.017453279f;
    zoom = v->zoom;
    pitch = v->pitch * 0.017453279f;
    s = (float)sin(yaw);
    c = (float)cos(yaw);
    ax = v->x * s * -0.00390625f - v->y * c * 0.00390625f;
    az = v->y * s * 0.00390625f - v->x * c * 0.00390625f;
    ay = v->z * 0.00390625f;
    if (!(g_8498300 & 0x400))
        return;
    if (v->sel >= 0) {
        it = &((MAP *)v->map)->items[v->sel];
        m = g_8c082c0[it->def].model;
        step = 1;
        if (m)
            r = (m->radius >> 16) + 2;
        else
            r = 2;
        h = GroundHeight(v->map, it->x, it->y) + it->z;
        x0 = it->x - (r << 16) - 0x8000;
        px = x0;
        py = it->y - (r << 16) - 0x8000;
    } else {
        r = 0x41f;
        step = 0x21;
        x0 = -(r << 16) - 0x8000;
        px = x0;
        py = x0;
        h = 0;
    }
    cx = v->width >> 1;
    cy = v->height >> 1;
    sinyaw = (float)sin(yaw);
    cosyaw = (float)cos(yaw);
    sinpitch = (float)sin(pitch);
    cospitch = (float)cos(pitch);
    map = (MAP *)v->map;
    level = map->water4d0;
    if (map->flags1d4 & 1)
        level = map->water1e4;
    for (i = -r; i < r; i += step) {
        for (j = -r; j < r; j += step) {
            fx = (float)(i << 8) + (float)(step << 7) + az;
            fy = (float)((level << 7) - (h >> 8)) + ay;
            fz = (float)(j << 8) + (float)(step << 7) + ax;
            if (level << 15 >= GroundHeight(v->map, px, py)) {
                sx = (-fx * sinyaw - fz * cosyaw) * (zoom * (1.0f / 65536.0f)) + cx;
                sy = (fx * sinpitch * cosyaw - fy * cospitch - fz * sinpitch * sinyaw) *
                     (zoom * (1.0f / 65536.0f)) + cy;
                iy = (int)sy;
                ix = (int)sx;
                PutPixel(v, ix, iy, 0xff);
                PutPixel(v, ix + 1, iy, 0xa0a0fe);
                PutPixel(v, ix - 1, iy, 0xa0a0fe);
                PutPixel(v, ix, iy + 1, 0xa0a0fe);
                PutPixel(v, ix, iy - 1, 0xa0a0fe);
            }
            px += step << 16;
        }
        px = x0;
        py += step << 16;
    }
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

/* Turns the vertex q of a GPM model by the angles of SetView
 * and moves it to its place in the view (to p). */
#define GPMPOINT(q, p)                                                        \
    (p).z = g_Proj.cos7 * (q)->x + g_Proj.sin8 * g_Proj.sin7 * (q)->y -       \
            g_Proj.cos8 * g_Proj.sin7 * (q)->z + g_Proj.camx + g_Proj.fx;     \
    (p).y = g_Proj.cos8 * (q)->y + g_Proj.sin8 * (q)->z + g_Proj.camy +       \
            g_Proj.fz;                                                        \
    (p).x = g_Proj.sin7 * (q)->x - g_Proj.sin8 * g_Proj.cos7 * (q)->y +       \
            g_Proj.cos8 * g_Proj.cos7 * (q)->z + g_Proj.camz + g_Proj.fy

/* near (same size): only the operand orders of the products of the
 * vertex transform differ. VC6 orders a * b * c by the context (retail
 * has other orders for each of the three points of one triangle).
 * Tried: other orders in GPMPOINT. */
/* 0x448f50: draws the triangles of the object obj (a level of detail) of
 * the GPM model m (wire), turned by a8 and a9, at (x, y, z). Without
 * triangles in its first group, obj is the first object of m; without
 * groups, DrawGpmModel2 draws it. */
void DrawGpmModel(VIEW *v, int a2, int x, int y, int z, float a6, float a7, float a8, float a9,
                  GMODEL *m, GOBJ *obj, int color, int mapx, int mapz, int mapy)
{
    GGROUP *g;
    GSUB *sub;
    GREC *rec;
    unsigned short *idx;
    GVERT *vb;
    GVERT *q;
    int r;
    int k;
    VEC3 p0;
    VEC3 p1;
    VEC3 p2;

    GroundHeight(v->map, mapx, mapz);
    if (!obj->groups->subs || !obj->groups->subs->nrecs1)
        obj = m->obj0;
    if (!obj)
        return;
    if (!obj->groups->subs) {
        DrawGpmModel2(v, a2, x, y, z, a6, a7, a8, a9, m, obj, color, mapx, mapz, mapy);
        return;
    }
    SetView(v, x, y, z, a6, a7, a8, a9, color, mapx, mapz, mapy, 1);
    for (g = obj->groups; g < obj->groups + obj->ngroups; g++) {
        for (sub = g->subs; sub < g->subs + 1; sub++) {
            rec = sub->recs1;
            idx = rec->idx;
            for (r = 0; r < sub->nrecs1; r++) {
                vb = &((GVERT *)m->verts)[rec->base];
                if (rec->kind == 0) {
                    for (k = 0; k < rec->n; k += 3) {
                        q = &vb[idx[k]];
                        GPMPOINT(q, p0);
                        q = &vb[idx[k + 1]];
                        GPMPOINT(q, p1);
                        q = &vb[idx[k + 2]];
                        GPMPOINT(q, p2);
                        DrawLine3D(&p0, &p1);
                        DrawLine3D(&p1, &p2);
                        DrawLine3D(&p2, &p0);
                    }
                } else if (rec->kind == 1) {
                    q = &vb[idx[0]];
                    GPMPOINT(q, p0);
                    q = &vb[idx[1]];
                    GPMPOINT(q, p1);
                    DrawLine3D(&p0, &p1);
                    for (k = 2; k < rec->n; k++) {
                        q = &vb[idx[k]];
                        GPMPOINT(q, p2);
                        DrawLine3D(&p2, &p0);
                        DrawLine3D(&p2, &p1);
                        p0 = p1;
                        p1 = p2;
                    }
                }
                rec = (GREC *)(idx + rec->n);
                idx = rec->idx;
            }
            /* The indices of the second list go on from the first. */
            rec = sub->recs2;
            for (r = 0; r < sub->nrecs2; r++) {
                vb = &((GVERT *)m->verts)[rec->base];
                if (rec->kind == 0) {
                    for (k = 0; k < rec->n; k += 3) {
                        q = &vb[idx[k]];
                        GPMPOINT(q, p0);
                        q = &vb[idx[k + 1]];
                        GPMPOINT(q, p1);
                        q = &vb[idx[k + 2]];
                        GPMPOINT(q, p2);
                        DrawLine3D(&p0, &p1);
                        DrawLine3D(&p1, &p2);
                        DrawLine3D(&p2, &p0);
                    }
                } else if (rec->kind == 1) {
                    q = &vb[idx[0]];
                    GPMPOINT(q, p0);
                    q = &vb[idx[1]];
                    GPMPOINT(q, p1);
                    DrawLine3D(&p0, &p1);
                    for (k = 2; k < rec->n; k++) {
                        if (idx[k] != idx[k - 1] && idx[k] != idx[k - 2] &&
                            idx[k - 1] != idx[k - 2]) {
                            q = &vb[idx[k]];
                            GPMPOINT(q, p2);
                            DrawLine3D(&p2, &p0);
                            DrawLine3D(&p2, &p1);
                            p0 = p1;
                            p1 = p2;
                        }
                    }
                }
                rec = (GREC *)(idx + rec->n);
                idx = rec->idx;
            }
        }
    }
}

/* near (same size): as DrawGpmModel, the operand orders of products. */
/* 0x449b50: draws the triangles of the object obj of the GPM model m as
 * DrawGpmModel does, for the models of the other format (the lists in
 * reclist). */
void DrawGpmModel2(VIEW *v, int a2, int x, int y, int z, float a6, float a7, float a8, float a9,
                   GMODEL *m, GOBJ *obj, int color, int mapx, int mapz, int mapy)
{
    GSUB **list;
    GSUB *sub;
    GREC2 *rec;
    unsigned short *idx;
    GVERT2 *vb;
    GVERT2 *q;
    int r;
    int k;
    VEC3 p0;
    VEC3 p1;
    VEC3 p2;

    if (obj && *obj->reclist) {
        if (!obj->groups->subs || !obj->groups->subs->nrecs1)
            obj = m->obj0;
        SetView(v, x, y, z, a6, a7, a8, a9, color, mapx, mapz, mapy, 1);
        list = obj->reclist;
        for (sub = *list; sub < *list + 1; sub++) {
            rec = (GREC2 *)sub->recs1;
            idx = rec->idx;
            for (r = 0; r < sub->nrecs1; r++) {
                vb = &((GVERT2 *)m->verts)[rec->base];
                if (rec->kind == 0) {
                    for (k = 0; k < rec->n; k += 3) {
                        q = &vb[idx[k]];
                        GPMPOINT(q, p0);
                        q = &vb[idx[k + 1]];
                        GPMPOINT(q, p1);
                        q = &vb[idx[k + 2]];
                        GPMPOINT(q, p2);
                        DrawLine3D(&p0, &p1);
                        DrawLine3D(&p1, &p2);
                        DrawLine3D(&p2, &p0);
                    }
                } else if (rec->kind == 1) {
                    q = &vb[idx[0]];
                    GPMPOINT(q, p0);
                    q = &vb[idx[1]];
                    GPMPOINT(q, p1);
                    DrawLine3D(&p0, &p1);
                    for (k = 2; k < rec->n; k++) {
                        q = &vb[idx[k]];
                        GPMPOINT(q, p2);
                        DrawLine3D(&p2, &p0);
                        DrawLine3D(&p2, &p1);
                        p0 = p1;
                        p1 = p2;
                    }
                }
                rec = (GREC2 *)(idx + rec->n);
                idx = rec->idx;
            }
            /* The indices of the second list go on from the first. */
            rec = (GREC2 *)sub->recs2;
            for (r = 0; r < sub->nrecs2; r++) {
                vb = &((GVERT2 *)m->verts)[rec->base];
                if (rec->kind == 0) {
                    for (k = 0; k < rec->n; k += 3) {
                        q = &vb[idx[k]];
                        GPMPOINT(q, p0);
                        q = &vb[idx[k + 1]];
                        GPMPOINT(q, p1);
                        q = &vb[idx[k + 2]];
                        GPMPOINT(q, p2);
                        DrawLine3D(&p0, &p1);
                        DrawLine3D(&p1, &p2);
                        DrawLine3D(&p2, &p0);
                    }
                } else if (rec->kind == 1) {
                    q = &vb[idx[0]];
                    GPMPOINT(q, p0);
                    q = &vb[idx[1]];
                    GPMPOINT(q, p1);
                    DrawLine3D(&p0, &p1);
                    for (k = 2; k < rec->n; k++) {
                        if (idx[k] != idx[k - 1] && idx[k] != idx[k - 2] &&
                            idx[k - 1] != idx[k - 2]) {
                            q = &vb[idx[k]];
                            GPMPOINT(q, p2);
                            DrawLine3D(&p2, &p0);
                            DrawLine3D(&p2, &p1);
                            p0 = p1;
                            p1 = p2;
                        }
                    }
                }
                rec = (GREC2 *)(idx + rec->n);
                idx = rec->idx;
            }
        }
    }
}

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

/* Turns the point (X, Y, Z) of a model by the angles of DrawModelMarks and
 * moves it to its place (to p). */
#define MARKPOINT(X, Y, Z, p)                                                 \
    (p).z = X * cA + Z * s8 * sA - Y * c8 * sA + ax + fx;                     \
    (p).y = Y * s8 + Z * c8 + ay + fz;                                        \
    (p).x = X * sA - Z * s8 * cA + Y * c8 * cA + az + fy

/* Draws the edge of a mark from (X0, Y0, Z0) to (X1, Y1, Z1). */
#define MARKEDGE(X0, Y0, Z0, X1, Y1, Z1)                                      \
    MARKPOINT(X0, Y0, Z0, a);                                                 \
    MARKPOINT(X1, Y1, Z1, b);                                                 \
    AXPROJECT(a, p0);                                                         \
    AXPROJECT(b, p1);                                                         \
    DrawProjLine(v, &p0, &p1, color)

/* near (5045/5054 bytes): the edges and the corners are as in retail
 * (12 edges, order from a trace of the x87 code); the set-up before the
 * loop differs (the order of the int loads). */
/* 0x44aaa0: draws the marks of the mesh of the GPM model m (a small box
 * at each), turned by a7 and a8, at (x, y, z). */
void DrawModelMarks(VIEW *v, int x, int y, int z, float a5, float a6, float a7, float a8,
                    GMODEL *m, DWORD color)
{
    GMESH *mesh;
    GMARK *mk;
    int zoom;
    int cx;
    int cy;
    int x0;
    int x1;
    int y0;
    int y1;
    int z0;
    int z1;
    float sA;
    float cA;
    float s8;
    float c8;
    float fx;
    float fy;
    float fz;
    float s;
    float c;
    float sinyaw;
    float cosyaw;
    float sinpitch;
    float cospitch;
    float ax;
    float az;
    float ay;
    VEC3 a;
    VEC3 b;
    VEC3 p0;
    VEC3 p1;

    zoom = v->zoom;
    cx = v->width >> 1;
    cy = v->height >> 1;
    mesh = m->mesh;
    sA = (float)sin(a7 + 1.57077);
    cA = (float)cos(a7 + 1.57077);
    s8 = (float)sin(a8);
    c8 = (float)cos(a8);
    fx = x * 0.00390625f;
    fy = y * 0.00390625f;
    fz = z * 0.00390625f;
    s = (float)sin(a5);
    c = (float)cos(a5);
    ax = v->x * s * -0.00390625f - v->y * c * 0.00390625f;
    az = v->y * s * 0.00390625f - v->x * c * 0.00390625f;
    ay = v->z * 0.00390625f;
    sinyaw = (float)sin(a5);
    cosyaw = (float)cos(a5);
    sinpitch = (float)sin(a6);
    cospitch = (float)cos(a6);
    p0.z = 1024.0f;
    p1.z = 1024.0f;
    for (mk = mesh->marks; mk < mesh->marks + mesh->nmarks; mk++) {
        x0 = (mk->x - 0x2000) >> 8;
        x1 = (mk->x + 0x2000) >> 8;
        z0 = (mk->z - 0x2000) >> 8;
        z1 = (mk->z + 0x2000) >> 8;
        y0 = (mk->y - 0x2000) >> 8;
        y1 = (mk->y + 0x2000) >> 8;
        MARKEDGE(x0, y0, z0, x1, y0, z0);
        MARKEDGE(x0, y0, z1, x1, y0, z1);
        MARKEDGE(x0, y1, z0, x1, y1, z0);
        MARKEDGE(x0, y1, z1, x1, y1, z1);
        MARKEDGE(x0, y0, z0, x0, y0, z1);
        MARKEDGE(x1, y0, z0, x1, y0, z1);
        MARKEDGE(x0, y1, z0, x0, y1, z1);
        MARKEDGE(x1, y1, z0, x1, y1, z1);
        MARKEDGE(x0, y0, z0, x0, y1, z0);
        MARKEDGE(x1, y0, z0, x1, y1, z0);
        MARKEDGE(x0, y0, z1, x0, y1, z1);
        MARKEDGE(x1, y0, z1, x1, y1, z1);
    }
}

/* near (3047/3050 bytes): as DrawGpmModel, the operand orders. */
/* 0x44be60: draws the object obj of the GPM model m as DrawGpmModel does
 * (the lines of the 3D view). Without groups, DrawGpmModel3 draws it. */
void View3DDrawModel(VIEW *v, int x, int y, int z, float a6, float a7, float a8, float a9,
                     GMODEL *m, GOBJ *obj, int color, int mapx, int mapz, int mapy)
{
    GGROUP *g;
    GSUB *sub;
    GREC *rec;
    unsigned short *idx;
    GVERT *vb;
    GVERT *q;
    int r;
    int k;
    VEC3 p0;
    VEC3 p1;
    VEC3 p2;

    if (!obj->groups->subs || !obj->groups->subs->nrecs1)
        obj = m->obj0;
    if (!obj)
        return;
    SetView(v, x, y, z, a6, a7, a8, a9, color, mapx, mapz, mapy, 1);
    if (!obj->groups->subs) {
        DrawGpmModel3(v, x, y, z, a6, a7, a8, a9, m, obj, color, mapx, mapz, mapy);
        return;
    }
    for (g = obj->groups; g < obj->groups + obj->ngroups; g++) {
        for (sub = g->subs; sub < g->subs + 1; sub++) {
            rec = sub->recs1;
            idx = rec->idx;
            for (r = 0; r < sub->nrecs1; r++) {
                vb = &((GVERT *)m->verts)[rec->base];
                if (rec->kind == 0) {
                    for (k = 0; k < rec->n; k += 3) {
                        q = &vb[idx[k]];
                        GPMPOINT(q, p0);
                        q = &vb[idx[k + 1]];
                        GPMPOINT(q, p1);
                        q = &vb[idx[k + 2]];
                        GPMPOINT(q, p2);
                        DrawLine3D(&p0, &p1);
                        DrawLine3D(&p1, &p2);
                        DrawLine3D(&p2, &p0);
                    }
                } else if (rec->kind == 1) {
                    q = &vb[idx[0]];
                    GPMPOINT(q, p0);
                    q = &vb[idx[1]];
                    GPMPOINT(q, p1);
                    DrawLine3D(&p0, &p1);
                    for (k = 2; k < rec->n; k++) {
                        q = &vb[idx[k]];
                        GPMPOINT(q, p2);
                        DrawLine3D(&p2, &p0);
                        DrawLine3D(&p2, &p1);
                        p0 = p1;
                        p1 = p2;
                    }
                }
                rec = (GREC *)(idx + rec->n);
                idx = rec->idx;
            }
            /* The indices of the second list go on from the first. */
            rec = sub->recs2;
            for (r = 0; r < sub->nrecs2; r++) {
                vb = &((GVERT *)m->verts)[rec->base];
                if (rec->kind == 0) {
                    for (k = 0; k < rec->n; k += 3) {
                        q = &vb[idx[k]];
                        GPMPOINT(q, p0);
                        q = &vb[idx[k + 1]];
                        GPMPOINT(q, p1);
                        q = &vb[idx[k + 2]];
                        GPMPOINT(q, p2);
                        DrawLine3D(&p0, &p1);
                        DrawLine3D(&p1, &p2);
                        DrawLine3D(&p2, &p0);
                    }
                } else if (rec->kind == 1) {
                    q = &vb[idx[0]];
                    GPMPOINT(q, p0);
                    q = &vb[idx[1]];
                    GPMPOINT(q, p1);
                    DrawLine3D(&p0, &p1);
                    for (k = 2; k < rec->n; k++) {
                        if (idx[k] != idx[k - 1] && idx[k] != idx[k - 2] &&
                            idx[k - 1] != idx[k - 2]) {
                            q = &vb[idx[k]];
                            GPMPOINT(q, p2);
                            DrawLine3D(&p2, &p0);
                            DrawLine3D(&p2, &p1);
                            p0 = p1;
                            p1 = p2;
                        }
                    }
                }
                rec = (GREC *)(idx + rec->n);
                idx = rec->idx;
            }
        }
    }
}

/* near (2850/2878 bytes): retail keeps idx in a stack slot and walks
 * the triangles from rec; here idx is in edi. */
/* 0x44ca50: draws the object obj of the GPM model m as DrawGpmModel2
 * does, for View3DDrawModel, without the test of the ground. */
void DrawGpmModel3(VIEW *v, int x, int y, int z, float a6, float a7, float a8, float a9,
                   GMODEL *m, GOBJ *obj, int color, int mapx, int mapz, int mapy)
{
    GSUB **list;
    GSUB *sub;
    GREC2 *rec;
    unsigned short *idx;
    GVERT2 *vb;
    GVERT2 *q;
    int r;
    int k;
    VEC3 p0;
    VEC3 p1;
    VEC3 p2;

    SetView(v, x, y, z, a6, a7, a8, a9, color, mapx, mapz, mapy, 0);
    list = obj->reclist;
    {
        for (sub = *list; sub < *list + 1; sub++) {
            rec = (GREC2 *)sub->recs1;
            for (r = 0; r < sub->nrecs1; r++) {
                idx = rec->idx;
                vb = &((GVERT2 *)m->verts)[rec->base];
                if (rec->kind == 0) {
                    for (k = 0; k < rec->n; k += 3) {
                        q = &vb[idx[k]];
                        GPMPOINT(q, p0);
                        q = &vb[idx[k + 1]];
                        GPMPOINT(q, p1);
                        q = &vb[idx[k + 2]];
                        GPMPOINT(q, p2);
                        DrawLine3D(&p0, &p1);
                        DrawLine3D(&p1, &p2);
                        DrawLine3D(&p2, &p0);
                    }
                } else if (rec->kind == 1) {
                    q = &vb[idx[0]];
                    GPMPOINT(q, p0);
                    q = &vb[idx[1]];
                    GPMPOINT(q, p1);
                    DrawLine3D(&p0, &p1);
                    for (k = 2; k < rec->n; k++) {
                        q = &vb[idx[k]];
                        GPMPOINT(q, p2);
                        DrawLine3D(&p2, &p0);
                        DrawLine3D(&p2, &p1);
                        p0 = p1;
                        p1 = p2;
                    }
                }
                rec = (GREC2 *)(idx + rec->n);
            }
            rec = (GREC2 *)sub->recs2;
            for (r = 0; r < sub->nrecs2; r++) {
                idx = rec->idx;
                vb = &((GVERT2 *)m->verts)[rec->base];
                if (rec->kind == 0) {
                    for (k = 0; k < rec->n; k += 3) {
                        q = &vb[idx[k]];
                        GPMPOINT(q, p0);
                        q = &vb[idx[k + 1]];
                        GPMPOINT(q, p1);
                        q = &vb[idx[k + 2]];
                        GPMPOINT(q, p2);
                        DrawLine3D(&p0, &p1);
                        DrawLine3D(&p1, &p2);
                        DrawLine3D(&p2, &p0);
                    }
                } else if (rec->kind == 1) {
                    q = &vb[idx[0]];
                    GPMPOINT(q, p0);
                    q = &vb[idx[1]];
                    GPMPOINT(q, p1);
                    DrawLine3D(&p0, &p1);
                    for (k = 2; k < rec->n; k++) {
                        if (idx[k] != idx[k - 1] && idx[k] != idx[k - 2] &&
                            idx[k - 1] != idx[k - 2]) {
                            q = &vb[idx[k]];
                            GPMPOINT(q, p2);
                            DrawLine3D(&p2, &p0);
                            DrawLine3D(&p2, &p1);
                            p0 = p1;
                            p1 = p2;
                        }
                    }
                }
                rec = (GREC2 *)(idx + rec->n);
            }
        }
    }
}
