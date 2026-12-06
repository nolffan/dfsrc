// sight.cpp -- the lines of sight: a line between two points, tested
// against the terrain, the water and the boxes of the objects.
// Reconstructed for dfsrc from dfbhd.exe (0x4194b0..0x41a710); the
// fourteenth object of the link. The name of the file is ours.

#include <stdio.h>
#include <stdlib.h>
#include "object.h"
#include "client.h"
#include "sky.h"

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

// The fields of a face of a mesh and the normals of a part that model.h
// does not name.
#define FACEI(f, off) (*(int *)((char *)(f) + (off)))
#define PARTNORMALS(p) (*(short **)((char *)(p) + 0x18))

extern "C" {
void InvertMatrix(MATRIX *m, MATRIX *out);                   // 0x55ee80 (fixmath.cpp)
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);       // 0x560240 (fixmath.cpp)
int PointInTriangle(int *p, short *idx, short *verts, unsigned char axes); // 0x4192f0 (chardefs.cpp)
void Error(char *message);                                   // 0x4c5ee0
int Distance(int adx, int ady, int adz);                     // 0x55e6a0
int RayObjectsNear(OBJECT *objs, int count, RAY *ray);
}

#pragma warning(disable: 4035)
// The dot product of two 16.16 vectors (one 64-bit sum).
inline int DotV16(VECTOR *a, VECTOR *b)
{
    __asm {
        mov esi, a
        mov edi, b
        mov eax, [esi]
        imul dword ptr [edi]
        mov ebx, eax
        mov eax, [esi + 4]
        mov ecx, edx
        imul dword ptr [edi + 4]
        add ebx, eax
        mov eax, [esi + 8]
        adc ecx, edx
        imul dword ptr [edi + 8]
        add eax, ebx
        adc edx, ecx
        shrd eax, edx, 16
    }
}

// A row of a 2.22 matrix by a vector, rounded.
inline int DotV22R(int *m, VECTOR *v)
{
    __asm {
        mov esi, m
        mov edi, v
        mov eax, [esi]
        imul dword ptr [edi]
        mov ebx, eax
        mov eax, [esi + 4]
        mov ecx, edx
        imul dword ptr [edi + 4]
        add ebx, eax
        mov eax, [esi + 8]
        adc ecx, edx
        imul dword ptr [edi + 8]
        add eax, ebx
        adc edx, ecx
        add eax, 0x200000
        adc edx, 0
        shrd eax, edx, 22
    }
}

// A 2.14 normal (shorts) by a vector.
inline int DotS14(short *n, VECTOR *v)
{
    __asm {
        mov esi, n
        mov edi, v
        movsx eax, word ptr [esi]
        imul dword ptr [edi]
        mov ebx, eax
        movsx eax, word ptr [esi + 2]
        mov ecx, edx
        imul dword ptr [edi + 4]
        add ebx, eax
        movsx eax, word ptr [esi + 4]
        adc ecx, edx
        imul dword ptr [edi + 8]
        add eax, ebx
        adc edx, ecx
        shrd eax, edx, 14
    }
}

// a * b / c with a 64-bit product.
inline int FixedMulDiv(int a, int b, int c)
{
    __asm {
        mov eax, a
        imul b
        idiv c
    }
}
#pragma warning(default: 4035)

// near: 34 bytes over (the registers, the order of the tests).
// 0x4194b0: the nearest hit of the line ray with the faces of the meshes
// of the objects (the bounding sphere first): ray->t is the distance,
// with the face, its kind, the object and the part. Returns the distance,
// 0 when nothing is hit.
int RayObjectsNear(OBJECT *objs, int count, RAY *ray)
{
    int i;
    OBJECT *o;
    int r;
    int x, y, z;
    int t;
    VECTOR d;
    MODEL *model;
    MESH *mesh;
    MATRIX *mats;
    MESHPART *part;
    MESHFACE *face;
    int p;
    int f;
    short *n;
    int d0, d1;
    int e0, e1;
    int minx, maxx, miny, maxy, minz, maxz;
    VECTOR a;
    VECTOR b;
    VECTOR s0;
    VECTOR s1;
    VECTOR dir;
    int hit[3];
    MATRIX inv;
    char text[0x50];

    ray->t = ray->len;
    ray->hit = 0;
    for (i = 0, o = objs; i < count; i++, o++) {
        if (!o->used || !(r = o->radius))
            continue;
        x = o->pos.x;
        if (ray->min.x > x + r || x - r > ray->max.x)
            continue;
        y = o->pos.y;
        if (ray->min.y > y + r || y - r > ray->max.y)
            continue;
        z = o->pos.z;
        if (ray->min.z > r + z || z - r > ray->max.z)
            continue;
        if (o == ray->from || o == ray->to || o == ray->fromholder || o == ray->toholder)
            continue;
        d.x = x - ray->start.x;
        d.y = y - ray->start.y;
        d.z = z - ray->start.z;
        t = DotV16(&d, &ray->dir);
        if (Distance(abs(FixedMul(t, ray->dir.x) + ray->start.x - o->pos.x),
                     abs(ray->start.y + FixedMul(t, ray->dir.y) - o->pos.y),
                     abs(ray->start.z + FixedMul(t, ray->dir.z) - o->pos.z)) > r)
            continue;
        model = o->model;
        if (!model)
            continue;
        mats = model->matrix(model->mesh, o, 0);
        if (mats) {
            mesh = model->mesh;
            for (p = 0, part = mesh->parts; p < mesh->numparts; p++, mats++, part++) {
                if (mats->m[15] & 1)
                    continue;
                InvertMatrix(mats, &inv);
                a.x = inv.m[3] + ray->start.x;
                a.y = ray->start.y + inv.m[7];
                a.z = ray->start.z + inv.m[11];
                s0.x = DotV22R(&inv.m[0], &a);
                s0.y = DotV22R(&inv.m[4], &a);
                s0.z = DotV22R(&inv.m[8], &a);
                b.x = inv.m[3] + ray->end.x;
                b.y = ray->end.y + inv.m[7];
                b.z = ray->end.z + inv.m[11];
                s1.x = DotV22R(&inv.m[0], &b);
                s1.y = DotV22R(&inv.m[4], &b);
                s1.z = DotV22R(&inv.m[8], &b);
                TransformDir(&inv, &ray->dir, &dir);
                minx = s0.x <= s1.x ? s0.x : s1.x;
                maxx = s0.x >= s1.x ? s0.x : s1.x;
                miny = s0.y <= s1.y ? s0.y : s1.y;
                maxy = s0.y >= s1.y ? s0.y : s1.y;
                minz = s0.z <= s1.z ? s0.z : s1.z;
                maxz = s0.z >= s1.z ? s0.z : s1.z;
                for (f = 0, face = part->faces; f < part->numfaces; f++, face++) {
                    if (minx > FACEI(face, 0x10) || FACEI(face, 0xc) > maxx || miny > FACEI(face, 0x18)
                        || FACEI(face, 0x14) > maxy || minz > FACEI(face, 0x20) || FACEI(face, 0x1c) > maxz
                        || (FACEI(face, 0x24) & 2) || (!ray->to && face->kind == 0x10))
                        continue;
                    n = PARTNORMALS(part) + *(short *)((char *)face + 6) * 4;
                    d0 = FACEI(face, 8) + DotS14(n, &s0);
                    d1 = FACEI(face, 8) + DotS14(n, &s1);
                    if (d0 < 1 ? d1 > 0 : d1 < 1) {
                        e0 = abs(d0);
                        e1 = abs(d1) + e0;
                        if (e1 < e0) {
                            sprintf(text, "Check Divide Error: %i / %i", e0, e1);
                            Error(text);
                            t = 0x40000000;
                        } else
                            t = FixedMulDiv(ray->len, e0, e1);
                        hit[0] = FixedMul(t, dir.x) + s0.x;
                        hit[1] = FixedMul(t, dir.y) + s0.y;
                        hit[2] = FixedMul(t, dir.z) + s0.z;
                        if (PointInTriangle(hit, (short *)face, (short *)part->verts, (unsigned char)n[3]) && t < ray->t) {
                            ray->faceflags = FACEI(face, 0x24);
                            ray->hit = 1;
                            ray->t = t;
                            ray->index = i;
                            ray->facekind = (unsigned char)face->kind;
                            ray->part = p;
                        }
                    }
                }
            }
        }
    }
    if (!ray->hit)
        return 0;
    return ray->t;
}

// near: 11 bytes over (as RayObjectsNear).
// 0x419ba0: the first hit of the line ray with the faces of the meshes of
// the objects; 0 when one is hit (ray->t and the face as RayObjectsNear),
// else 1.
int RayObjects(OBJECT *objs, int count, RAY *ray)
{
    int i;
    OBJECT *o;
    int r;
    int x, y, z;
    int t;
    VECTOR d;
    MODEL *model;
    MESH *mesh;
    MATRIX *mats;
    MESHPART *part;
    MESHFACE *face;
    int p;
    int f;
    short *n;
    int d0, d1;
    int e0, e1;
    int minx, maxx, miny, maxy, minz, maxz;
    VECTOR a;
    VECTOR b;
    VECTOR s0;
    VECTOR s1;
    VECTOR dir;
    int hit[3];
    MATRIX inv;
    char text[0x50];

    for (i = 0, o = objs; i < count; i++, o++) {
        if (!o->used || !(r = o->radius))
            continue;
        x = o->pos.x;
        if (ray->min.x > x + r || x - r > ray->max.x)
            continue;
        y = o->pos.y;
        if (ray->min.y > y + r || y - r > ray->max.y)
            continue;
        z = o->pos.z;
        if (ray->min.z > r + z || z - r > ray->max.z)
            continue;
        if (o == ray->from || o == ray->to || o == ray->fromholder || o == ray->toholder)
            continue;
        d.x = x - ray->start.x;
        d.y = y - ray->start.y;
        d.z = z - ray->start.z;
        t = DotV16(&d, &ray->dir);
        if (Distance(abs(FixedMul(t, ray->dir.x) + ray->start.x - o->pos.x),
                     abs(ray->start.y + FixedMul(t, ray->dir.y) - o->pos.y),
                     abs(ray->start.z + FixedMul(t, ray->dir.z) - o->pos.z)) > r)
            continue;
        model = o->model;
        mats = model->matrix(model->mesh, o, 0);
        if (mats) {
            mesh = model->mesh;
            for (p = 0, part = mesh->parts; p < mesh->numparts; p++, mats++, part++) {
                if (mats->m[15] & 1)
                    continue;
                InvertMatrix(mats, &inv);
                a.x = inv.m[3] + ray->start.x;
                a.y = ray->start.y + inv.m[7];
                a.z = ray->start.z + inv.m[11];
                s0.x = DotV22R(&inv.m[0], &a);
                s0.y = DotV22R(&inv.m[4], &a);
                s0.z = DotV22R(&inv.m[8], &a);
                b.x = inv.m[3] + ray->end.x;
                b.y = ray->end.y + inv.m[7];
                b.z = ray->end.z + inv.m[11];
                s1.x = DotV22R(&inv.m[0], &b);
                s1.y = DotV22R(&inv.m[4], &b);
                s1.z = DotV22R(&inv.m[8], &b);
                TransformDir(&inv, &ray->dir, &dir);
                minx = s0.x <= s1.x ? s0.x : s1.x;
                maxx = s0.x >= s1.x ? s0.x : s1.x;
                miny = s0.y <= s1.y ? s0.y : s1.y;
                maxy = s0.y >= s1.y ? s0.y : s1.y;
                minz = s0.z <= s1.z ? s0.z : s1.z;
                maxz = s0.z >= s1.z ? s0.z : s1.z;
                for (f = 0, face = part->faces; f < part->numfaces; f++, face++) {
                    if (minx > FACEI(face, 0x10) || FACEI(face, 0xc) > maxx || miny > FACEI(face, 0x18)
                        || FACEI(face, 0x14) > maxy || minz > FACEI(face, 0x20) || FACEI(face, 0x1c) > maxz
                        || (FACEI(face, 0x24) & 2) || (!ray->to && face->kind == 0x10))
                        continue;
                    n = PARTNORMALS(part) + *(short *)((char *)face + 6) * 4;
                    d0 = FACEI(face, 8) + DotS14(n, &s0);
                    d1 = FACEI(face, 8) + DotS14(n, &s1);
                    if (d0 < 1 ? d1 > 0 : d1 < 1) {
                        e0 = abs(d0);
                        e1 = abs(d1) + e0;
                        if (e1 < e0) {
                            sprintf(text, "Check Divide Error: %i / %i", e0, e1);
                            Error(text);
                            t = 0x40000000;
                        } else
                            t = FixedMulDiv(ray->len, e0, e1);
                        hit[0] = FixedMul(t, dir.x) + s0.x;
                        hit[1] = FixedMul(t, dir.y) + s0.y;
                        hit[2] = FixedMul(t, dir.z) + s0.z;
                        if (PointInTriangle(hit, (short *)face, (short *)part->verts, (unsigned char)n[3])) {
                            ray->faceflags = FACEI(face, 0x24);
                            ray->t = t;
                            ray->hit = 1;
                            ray->index = i;
                            ray->facekind = (unsigned char)face->kind;
                            ray->part = p;
                            return 0;
                        }
                    }
                }
            }
        }
    }
    return 1;
}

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
    if (len > g_Sky.fogdist)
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
    if (g_Sky.water && (a->z <= g_Sky.water || b->z <= g_Sky.water))
        n++;
    return n + 1;
}

// 0x41a490: the same test for a shot from from at a to b, against the
// terrain along the line (TerrainRay), to at most 50 units.
// near: retail keeps len (and the operand of ISqrt) in a new slot -0x4 and
// a in ebx; here VC6 puts len into the slot of the parameter a (a is in
// esi). A dead use of &len ("{ int t = 0; if (t) f(&len); }") gives
// retail's frame and halves the difference, but len then stays in the slot
// of a and the operand of ISqrt goes to -0x10. Tried: other names, len
// declared last, the asm of ISqrt written on len, a local for the sum.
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
    if (g_Sky.water && (a->z <= g_Sky.water || b->z <= g_Sky.water))
        n++;
    return n + 1;
}

// 0x41a690: where the line crosses the water (ray->t); 1 if it does not.
int RayWater(RAY *ray)
{
    if (ray->start.z > g_Sky.water && ray->end.z < g_Sky.water) {
        ray->t = -FixedDiv(ray->start.z - g_Sky.water, ray->dir.z);
        return 0;
    }
    if (ray->start.z < g_Sky.water && ray->end.z > g_Sky.water) {
        ray->t = -FixedDiv(g_Sky.water - ray->start.z, ray->dir.z);
        return 0;
    }
    return 1;
}
