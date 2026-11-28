// sight.cpp -- the lines of sight: a line between two points, tested
// against the terrain, the water and the boxes of the objects.
// Reconstructed for dfsrc from dfbhd.exe (0x4194b0..0x41a710); the
// fourteenth object of the link. The name of the file is ours.

#include "object.h"
#include "client.h"

extern "C" {
int RayObjects(OBJECT *objs, int count, RAY *ray);           // 0x419ba0
int TerrainSight(VECTOR *a, VECTOR *b, int flags);           // 0x53fcd0
int TerrainRay(VECTOR *a, VECTOR *dir, int len);             // 0x543320
int LineOfSight(OBJECT *from, VECTOR *a, OBJECT *to, VECTOR *b);
int LineOfFire(OBJECT *from, VECTOR *a, int unknown, VECTOR *b);
int RayWater(RAY *ray);
}

extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjectsB;                                    // 0x70dddc
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern OBJECT *g_Objects2;                                   // 0x715908
extern int g_WaterLevel;                                     // 0xb63374
extern int g_FarClip;                                        // 0xb63584

// 0x41a270: can from at a see to at b? 0: too far, 3: the terrain is
// between them, below 0: an object is between them (the distance), else 1
// + the number of things (objects, water) that the line passes through.
int LineOfSight(OBJECT *from, VECTOR *a, OBJECT *to, VECTOR *b)
{
    int len;
    int dy;
    int dz;
    int dx;
    RAY ray;
    int n;
    int m;

    dx = b->x - a->x;
    dy = b->y - a->y;
    dz = b->z - a->z;
    len = ISqrt(FixedMul22(dx, dx) + FixedMul22(dy, dy) + FixedMul22(dz, dz)) << 11;
    if (!len)
        return 1;
    if (len > g_FarClip)
        return 0;
    ray.len = len;
    len = FixedDiv(0x10000, len);
    ray.dir.x = FixedMul(dx, len);
    ray.dir.y = FixedMul(dy, len);
    ray.dir.z = FixedMul(dz, len);
    ray.start = *a;
    ray.end = *b;
    ray.from = from;
    ray.to = to;
    ray.fromholder = from->holder;
    ray.toholder = to->holder;
    if (ray.start.x < ray.end.x) {
        ray.min.x = ray.start.x;
        ray.max.x = ray.end.x;
    } else {
        ray.min.x = ray.end.x;
        ray.max.x = ray.start.x;
    }
    if (ray.start.y < ray.end.y) {
        ray.min.y = ray.start.y;
        ray.max.y = ray.end.y;
    } else {
        ray.min.y = ray.end.y;
        ray.max.y = ray.start.y;
    }
    if (ray.start.z < ray.end.z) {
        ray.min.z = ray.start.z;
        ray.max.z = ray.end.z;
    } else {
        ray.min.z = ray.end.z;
        ray.max.z = ray.start.z;
    }
    if (!(from->flags & 0x10) && !(to->flags & 0x10) && !TerrainSight(a, b, 0))
        return 3;
    if (!(n = RayObjects(g_Objects2, g_NumObjects2, &ray)))
        return -ray.t;
    if (!(m = RayObjects(g_ObjectsB, g_NumObjectsB, &ray)))
        return -ray.t;
    n = n - 1 + m - 1;
    if (g_WaterLevel && (a->z <= g_WaterLevel || b->z <= g_WaterLevel))
        n++;
    return n + 1;
}

// 0x41a490: the same test for a shot from from at a to b, against the
// terrain along the line (TerrainRay), to at most 50 units.
int LineOfFire(OBJECT *from, VECTOR *a, int unknown, VECTOR *b)
{
    int len;
    VECTOR dir;
    int dy;
    int dx;
    int dz;
    RAY ray;
    int n;
    int m;

    dx = b->x - a->x;
    dy = b->y - a->y;
    dz = b->z - a->z;
    len = ISqrt(FixedMul22(dx, dx) + FixedMul22(dy, dy) + FixedMul22(dz, dz)) << 11;
    if (!len)
        return 1;
    if (len >= 0x3200000)
        return 0;
    ray.len = len;
    len = FixedDiv(0x10000, len);
    dir.x = FixedMul(dx, len);
    dir.y = FixedMul(dy, len);
    dir.z = FixedMul(dz, len);
    ray.start = *a;
    ray.end = *b;
    ray.dir = dir;
    ray.from = from;
    ray.unknown48 = unknown;
    if (ray.start.x < ray.end.x) {
        ray.min.x = ray.start.x;
        ray.max.x = ray.end.x;
    } else {
        ray.min.x = ray.end.x;
        ray.max.x = ray.start.x;
    }
    if (ray.start.y < ray.end.y) {
        ray.min.y = ray.start.y;
        ray.max.y = ray.end.y;
    } else {
        ray.min.y = ray.end.y;
        ray.max.y = ray.start.y;
    }
    if (ray.start.z < ray.end.z) {
        ray.min.z = ray.start.z;
        ray.max.z = ray.end.z;
    } else {
        ray.min.z = ray.end.z;
        ray.max.z = ray.start.z;
    }
    if (!(from->flags & 0x10) && (n = TerrainRay(a, &dir, ray.len)) != 1)
        return n;
    if (!(n = RayObjects(g_Objects2, g_NumObjects2, &ray)))
        return -ray.t;
    if (!(m = RayObjects(g_ObjectsB, g_NumObjectsB, &ray)))
        return -ray.t;
    n = n - 1 + m - 1;
    if (g_WaterLevel && (a->z <= g_WaterLevel || b->z <= g_WaterLevel))
        n++;
    return n + 1;
}

// 0x41a690: where the line crosses the water (ray->t); 1 if it does not.
int RayWater(RAY *ray)
{
    if (ray->start.z > g_WaterLevel && ray->end.z < g_WaterLevel) {
        ray->t = -FixedDiv(ray->start.z - g_WaterLevel, ray->dir.z);
        return 0;
    }
    if (ray->start.z < g_WaterLevel && ray->end.z > g_WaterLevel) {
        ray->t = -FixedDiv(g_WaterLevel - ray->start.z, ray->dir.z);
        return 0;
    }
    return 1;
}
