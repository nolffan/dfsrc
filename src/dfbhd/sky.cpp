// sky.cpp -- the sky: the clouds (cld_day1.pcx), the sun (fsun.3di), the
// settings of the sky, the fog, the water and the terrain colours
// (SKYINFO, render1.h). Reconstructed for dfsrc from dfbhd.exe
// (0x4f43e0..0x4f6150). The name of the file is ours.

#include <string.h>
#include "render1.h"

SKYINFO g_Sky;                                               // 0xb63320

// 0x4f6110
void SetSky(SKYINFO *sky)
{
    g_Sky = *sky;
}

// 0x4f6130
void GetSky(SKYINFO *sky)
{
    *sky = g_Sky;
}

// 0x4f4f80: start a fade at the colour (the components << 20). near: the
// order of the byte loads and of the stores.
void InitColorFade(COLORFADE *f)
{
    union {
        DWORD c;
        unsigned char b[4];
    } u;

    u.c = f->color;
    f->cur = u.c;
    f->v[2] = u.b[2] << 20;
    f->v[0] = u.b[0] << 20;
    f->v[1] = u.b[1] << 20;
    f->v[3] = u.b[3] << 20;
    f->time = 0;
    f->d[3] = 0x2800000;
    f->d[2] = 0x2800000;
    f->d[1] = 0x2800000;
    f->d[0] = 0x2800000;
}

// 0x4f6080: the point where the line a-b crosses the water level (out is
// not changed when it does not cross it). near: retail keeps the point b
// in stack slots and the differences in the slots of the parameters.
void WaterCross(VECTOR *a, VECTOR *b, VECTOR *out)
{
    int ax, ay, az, bx, by, bz, dx, dy, dz;
    int h;

    ax = a->x;
    ay = a->y;
    az = a->z;
    bx = b->x;
    by = b->y;
    bz = b->z;
    dx = bx - ax;
    dy = by - ay;
    dz = bz - az;

    if (dz < 0) {
        ax = bx;
        ay = by;
        az = bz;
        dx = -dx;
        dy = -dy;
        dz = -dz;
    }
    h = g_Sky.water - az;
    if (h >= 0 && h <= dz && dz) {
        out->z = g_Sky.water;
        out->x = dx * h / dz + ax;
        out->y = dy * h / dz + ay;
    }
}
