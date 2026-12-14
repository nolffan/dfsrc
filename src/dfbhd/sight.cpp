// sight.cpp -- the lines of sight: a line between two points, tested
// against the terrain, the water and the boxes of the objects.
// Reconstructed for dfsrc from dfbhd.exe (0x4194b0..0x41a710); the
// fourteenth object of the link. The name of the file is ours.

#include "dfint.h"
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
int LineOfFire(OBJECT *from, VECTOR *a, DFINT unknown, VECTOR *b);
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
int PointInTriangle(int *p, short *idx, short *verts, int axes); // 0x4192f0 (chardefs.cpp)
void Error(char *message);                                   // 0x4c5ee0
int Distance(int adx, int ady, int adz);                     // 0x55e6a0
int RayObjectsNear(OBJECT *objs, int count, RAY *ray);
}

#pragma warning(disable: 4035)
// The dot product of two 16.16 vectors (one 64-bit sum).
inline int DotV16(VECTOR *a, VECTOR *b)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(a->x, b->x, a->y, b->y, a->z, b->z, 16, 0);
#else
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
#endif
}

// A row of a 2.22 matrix by a vector, rounded.
inline int DotV22R(int *m, VECTOR *v)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(m[0], v->x, m[1], v->y, m[2], v->z, 22, 0x200000);
#else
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
#endif
}

// A 2.14 normal (shorts) by a vector.
inline int DotS14(short *n, VECTOR *v)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(n[0], v->x, n[1], v->y, n[2], v->z, 14, 0);
#else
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
#endif
}

// a * b / c with a 64-bit product.
inline int FixedMulDiv(int a, int b, int c)
{
#ifdef DFSRC_NOASM
    return (int)((__int64)a * b / c);
#else
    __asm {
        mov eax, a
        imul b
        idiv c
    }
#endif
}
#pragma warning(default: 4035)

// A point of the world in the axes of a part: the inverse matrix inv of
// the part (2.22) by the point, with the translation.
inline void PointToModel(VECTOR *in, MATRIX *inv, VECTOR *out)
{
    VECTOR v;

    v.x = inv->m[3] + in->x;
    v.y = in->y + inv->m[7];
    v.z = in->z + inv->m[11];
    out->x = DotV22R(&inv->m[0], &v);
    out->y = DotV22R(&inv->m[4], &v);
    out->z = DotV22R(&inv->m[8], &v);
}

// near: the same size and instructions as retail but for two things.
// (1) The second PointToModel (retail 0x4198a1): retail has inv.m[3] in ecx
// and ray->end.x in edi (`add %edi,%ecx`), ours has them exchanged. The
// first one agrees only with the inline function (two vectors a and b in
// the function give the exchange in the two places). No change from: the
// order of the operands, `v.x = inv->m[3]; v.x += in->x;`, the order of
// the parameters of the inline function, another name for inv.
// (2) The stack slots. Retail, from the top: the three slots of the asm
// functions, d (-0x18), s0 (-0x24), the slot of the asm operand (-0x28),
// s1 (-0x34), dir (-0x40), f, part, r/p, hit (-0x58), v of the second
// PointToModel (-0x64), i, e1, one more, v of the first one (-0x7c). Ours:
// s0, s1, d, hit, dir, the asm operand, f, part, r/p, e1, v, i. Thus d and
// the asm operand are higher and hit and e1 lower in retail. No change
// from: the order of the declarations, the names v1..v5 for the vectors.
// Not tried: locals in the blocks that use them, inline functions for the
// point of the hit and for the checked division.
// 0x4194b0: the nearest hit of the line ray with the faces of the meshes
// of the objects (the bounding sphere first): ray->t is the distance,
// with the face, its kind, the object and the part. Returns the distance,
// 0 when nothing is hit.
int RayObjectsNear(OBJECT *objs, int count, RAY *ray)
{
    int i;
    int r;
    int t;
    int px, py, pz;
    int dx, dy;
    MATRIX *(*fn)(MESH *, OBJECT *, int);
    VECTOR d;
    MODEL *model;
    MATRIX *mats;
    MESHPART *part;
    MESHFACE *face;
    int p;
    int np;
    int f;
    short *n;
    int d0, d1;
    int e0, e1;
    int minx, maxx, miny, maxy, minz, maxz;
    VECTOR s0;
    VECTOR s1;
    VECTOR dir;
    int hit[3];
    MATRIX inv;
    char text[0x50];

    i = ray->hit = 0;
    ray->t = ray->len;
    for (; i < count; i++, objs++) {
        if (!objs->used || !(r = objs->radius))
            continue;
        if (ray->min.x > objs->pos.x + r || ray->max.x < objs->pos.x - r)
            continue;
        if (ray->min.y > objs->pos.y + r || ray->max.y < objs->pos.y - r)
            continue;
        if (ray->min.z > r + objs->pos.z || ray->max.z < objs->pos.z - r)
            continue;
        if (objs == ray->from || objs == ray->to || objs == ray->fromholder || objs == ray->toholder)
            continue;
        d.x = objs->pos.x - ray->start.x;
        d.y = objs->pos.y - ray->start.y;
        d.z = objs->pos.z - ray->start.z;
        t = DotV16(&d, &ray->dir);
        px = FixedMul(t, ray->dir.x) + ray->start.x;
        py = ray->start.y + FixedMul(t, ray->dir.y);
        pz = ray->start.z + FixedMul(t, ray->dir.z);
        dx = abs(px - objs->pos.x);
        dy = abs(py - objs->pos.y);
        if (Distance(dx, dy, abs(pz - objs->pos.z)) > r)
            continue;
        model = objs->model;
        if (!model)
            continue;
        fn = model->matrix;
        mats = fn(model->mesh, objs, 0);
        if (mats) {
            np = model->mesh->numparts;
            part = model->mesh->parts;
            for (p = 0; p < np; p++, mats++, part++) {
                if (mats->m[15] & 1)
                    continue;
                InvertMatrix(mats, &inv);
                PointToModel(&ray->start, &inv, &s0);
                PointToModel(&ray->end, &inv, &s1);
                TransformDir(&inv, &ray->dir, &dir);
                minx = s0.x < s1.x ? s0.x : s1.x;
                maxx = s0.x > s1.x ? s0.x : s1.x;
                miny = s0.y < s1.y ? s0.y : s1.y;
                maxy = s0.y > s1.y ? s0.y : s1.y;
                minz = s0.z < s1.z ? s0.z : s1.z;
                maxz = s0.z > s1.z ? s0.z : s1.z;
                face = part->faces;
                for (f = 0; f < part->numfaces; f++, face++) {
                    if (minx > FACEI(face, 0x10) || maxx < FACEI(face, 0xc) || miny > FACEI(face, 0x18)
                        || maxy < FACEI(face, 0x14) || minz > FACEI(face, 0x20) || maxz < FACEI(face, 0x1c)
                        || (FACEI(face, 0x24) & 2) || (!ray->to && face->kind == 0x10))
                        continue;
                    n = PARTNORMALS(part) + *(short *)((char *)face + 6) * 4;
                    d0 = FACEI(face, 8) + DotS14(n, &s0);
                    d1 = FACEI(face, 8) + DotS14(n, &s1);
                    if (d0 <= 0) {
                        if (d1 <= 0)
                            continue;
                    } else if (d1 > 0)
                        continue;
                    {
                        e0 = abs(d0);
                        e1 = abs(d1) + e0;
                        if (e0 > e1) {
                            sprintf(text, "Check Divide Error: %i / %i", e0, e1);
                            Error(text);
                            t = 0x40000000;
                        } else
                            t = FixedMulDiv(ray->len, e0, e1);
                        hit[0] = FixedMul(t, dir.x) + s0.x;
                        hit[1] = FixedMul(t, dir.y) + s0.y;
                        hit[2] = FixedMul(t, dir.z) + s0.z;
                        if (PointInTriangle(hit, (short *)face, (short *)part->verts, n[3]) && t < ray->t) {
                            ray->faceflags = FACEI(face, 0x24);
                            ray->facekind = (unsigned char)face->kind;
                            ray->hit = 1;
                            ray->t = t;
                            ray->index = i;
                            ray->part = p;
                        }
                    }
                }
            }
        }
    }
    if (ray->hit)
        return ray->t;
    return 0;
}

// near: the two differences of RayObjectsNear and no other (the second
// PointToModel at retail 0x419f91, and the stack slots).
// 0x419ba0: the first hit of the line ray with the faces of the meshes of
// the objects; 0 when one is hit (ray->t and the face as RayObjectsNear),
// else 1.
int RayObjects(OBJECT *objs, int count, RAY *ray)
{
    int i;
    int r;
    int t;
    int px, py, pz;
    int dx, dy;
    MATRIX *(*fn)(MESH *, OBJECT *, int);
    VECTOR d;
    MODEL *model;
    MATRIX *mats;
    MESHPART *part;
    MESHFACE *face;
    int p;
    int np;
    int f;
    short *n;
    int d0, d1;
    int e0, e1;
    int minx, maxx, miny, maxy, minz, maxz;
    VECTOR s0;
    VECTOR s1;
    VECTOR dir;
    int hit[3];
    MATRIX inv;
    char text[0x50];

    i = ray->hit = 0;
    ray->t = ray->len;
    for (; i < count; i++, objs++) {
        if (!objs->used || !(r = objs->radius))
            continue;
        if (ray->min.x > objs->pos.x + r || ray->max.x < objs->pos.x - r)
            continue;
        if (ray->min.y > objs->pos.y + r || ray->max.y < objs->pos.y - r)
            continue;
        if (ray->min.z > r + objs->pos.z || ray->max.z < objs->pos.z - r)
            continue;
        if (objs == ray->from || objs == ray->to || objs == ray->fromholder || objs == ray->toholder)
            continue;
        d.x = objs->pos.x - ray->start.x;
        d.y = objs->pos.y - ray->start.y;
        d.z = objs->pos.z - ray->start.z;
        t = DotV16(&d, &ray->dir);
        px = FixedMul(t, ray->dir.x) + ray->start.x;
        py = ray->start.y + FixedMul(t, ray->dir.y);
        pz = ray->start.z + FixedMul(t, ray->dir.z);
        dx = abs(px - objs->pos.x);
        dy = abs(py - objs->pos.y);
        if (Distance(dx, dy, abs(pz - objs->pos.z)) > r)
            continue;
        model = objs->model;
        fn = model->matrix;
        mats = fn(model->mesh, objs, 0);
        if (mats) {
            np = model->mesh->numparts;
            part = model->mesh->parts;
            for (p = 0; p < np; p++, mats++, part++) {
                if (mats->m[15] & 1)
                    continue;
                InvertMatrix(mats, &inv);
                PointToModel(&ray->start, &inv, &s0);
                PointToModel(&ray->end, &inv, &s1);
                TransformDir(&inv, &ray->dir, &dir);
                minx = s0.x < s1.x ? s0.x : s1.x;
                maxx = s0.x > s1.x ? s0.x : s1.x;
                miny = s0.y < s1.y ? s0.y : s1.y;
                maxy = s0.y > s1.y ? s0.y : s1.y;
                minz = s0.z < s1.z ? s0.z : s1.z;
                maxz = s0.z > s1.z ? s0.z : s1.z;
                face = part->faces;
                for (f = 0; f < part->numfaces; f++, face++) {
                    if (minx > FACEI(face, 0x10) || maxx < FACEI(face, 0xc) || miny > FACEI(face, 0x18)
                        || maxy < FACEI(face, 0x14) || minz > FACEI(face, 0x20) || maxz < FACEI(face, 0x1c)
                        || (FACEI(face, 0x24) & 2) || (!ray->to && face->kind == 0x10))
                        continue;
                    n = PARTNORMALS(part) + *(short *)((char *)face + 6) * 4;
                    d0 = FACEI(face, 8) + DotS14(n, &s0);
                    d1 = FACEI(face, 8) + DotS14(n, &s1);
                    if (d0 <= 0) {
                        if (d1 <= 0)
                            continue;
                    } else if (d1 > 0)
                        continue;
                    {
                        e0 = abs(d0);
                        e1 = abs(d1) + e0;
                        if (e0 > e1) {
                            sprintf(text, "Check Divide Error: %i / %i", e0, e1);
                            Error(text);
                            t = 0x40000000;
                        } else
                            t = FixedMulDiv(ray->len, e0, e1);
                        hit[0] = FixedMul(t, dir.x) + s0.x;
                        hit[1] = FixedMul(t, dir.y) + s0.y;
                        hit[2] = FixedMul(t, dir.z) + s0.z;
                        if (PointInTriangle(hit, (short *)face, (short *)part->verts, n[3])) {
                            ray->faceflags = FACEI(face, 0x24);
                            ray->facekind = (unsigned char)face->kind;
                            ray->t = t;
                            ray->hit = 1;
                            ray->index = i;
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
    int inv;
    VECTOR dir;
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
    inv = FixedDiv(0x10000, len);
    dir.x = FixedMul(dx, inv);
    dir.y = FixedMul(dy, inv);
    dir.z = FixedMul(dz, inv);
    ray.start = *a;
    ray.end = *b;
    ray.dir = dir;
    ray.len = len;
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
    if (!(m = RayObjects(g_Objects2, g_NumObjects2, &ray)))
        return -ray.t;
    n = m - 1;
    if (!(m = RayObjects(g_ObjectsB, g_NumObjectsB, &ray)))
        return -ray.t;
    n = n + m - 1;
    if (g_Sky.water && (a->z <= g_Sky.water || b->z <= g_Sky.water))
        n++;
    return n + 1;
}

// 0x41a490: the same test for a shot from from at a to b, against the
// terrain along the line (TerrainRay), to at most 50 units.
int LineOfFire(OBJECT *from, VECTOR *a, DFINT unknown, VECTOR *b)
{
    int inv;
    VECTOR dir;
    int len;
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
    inv = FixedDiv(0x10000, len);
    dir.x = FixedMul(dx, inv);
    dir.y = FixedMul(dy, inv);
    dir.z = FixedMul(dz, inv);
    ray.start = *a;
    ray.end = *b;
    ray.dir = dir;
    ray.len = len;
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
    if (!(from->flags & 0x10) && (n = TerrainRay(a, &dir, len)) != 1)
        return n;
    if (!(m = RayObjects(g_Objects2, g_NumObjects2, &ray)))
        return -ray.t;
    n = m - 1;
    if (!(m = RayObjects(g_ObjectsB, g_NumObjectsB, &ray)))
        return -ray.t;
    n = n + m - 1;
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
