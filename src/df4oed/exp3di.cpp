// exp3di.cpp -- the object editor: the export of the models to the 3DI
// file of the game (Export3di): the list of the points, the box of the
// model, the parts, the pools of the vertices, the segments of the
// objects, the control registers, the projectors.
// Reconstructed for dfsrc from df4oed.exe (0x441b80..0x44bfc0). The names
// of the file and of the functions are ours.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "oed.h"

#pragma auto_inline(off)
// The retail code keeps the floats in memory (/Op).
#pragma optimize("p", on)

VEC3 g_ExpPoints[0x1000];                               // 0x1f11760
int g_NumExpPoints;                                     // 0x1f0f930
extern int g_ExpSkinned;                                // 0x1f11750

// 0x441b80: adds the point v to the list, when no point of the list is
// nearer than 0.0001.
void AddExpPoint(VEC3 *v)
{
    float dx, dy, dz, d;
    int i;

    for (i = 0; i < g_NumExpPoints; i++) {
        dx = v->x - g_ExpPoints[i].x;
        dy = v->y - g_ExpPoints[i].y;
        dz = v->z - g_ExpPoints[i].z;
        d = dz * dz + dy * dy + dx * dx;
        if (d < 0.0001f * 0.0001f)
            return;
    }
    g_ExpPoints[g_NumExpPoints++] = *v;
}

// 0x441c20: the index of the point of the list that is nearest to v.
short FindExpPoint(VEC3 *v)
{
    float dx, dy, dz, d;
    float best = 1000.0f;
    int found = 0;
    int i;

    for (i = 0; i < g_NumExpPoints; i++) {
        dx = v->x - g_ExpPoints[i].x;
        dy = v->y - g_ExpPoints[i].y;
        dz = v->z - g_ExpPoints[i].z;
        d = dz * dz + dy * dy + dx * dx;
        if (d < best) {
            best = d;
            found = i;
        }
    }
    return (short)found;
}

// 0x441e40: the box, the radius and the radius in x and y of the vertices
// of the triangles that are drawn.
void CalcModelBounds(MODEL *m)
{
    float xmin = 10000.0f, ymin = 10000.0f, zmin = 10000.0f;
    float xmax = -10000.0f, ymax = -10000.0f, zmax = -10000.0f;
    float radius = 0.0f, radius2d = 0.0f;
    __declspec(align(8)) float x;
    float y, z, r;
    VEC3 *v;
    int i, j, k;

    for (i = 0; i < m->nobjects; i++) {
        for (j = 0; j < m->objects[i].npolys; j++) {
            if (m->mats[m->objects[i].polys[j].mat].render & MR_DONTDRAW)
                continue;
            for (k = 0; k < 3; k++) {
                v = &m->objects[i].verts[m->objects[i].polys[j].v[k]].pos;
                if (xmin > v->x)
                    xmin = v->x;
                if (xmax < v->x)
                    xmax = v->x;
                if (ymin > v->y)
                    ymin = v->y;
                if (ymax < v->y)
                    ymax = v->y;
                if (zmin > v->z)
                    zmin = v->z;
                if (zmax < v->z)
                    zmax = v->z;
                z = v->z;
                y = v->y;
                x = v->x;
                r = (float)sqrt(z * z + y * y + x * x);
                if (r > radius)
                    radius = r;
                y = v->y;
                x = v->x;
                r = (float)sqrt(y * y + x * x);
                if (r > radius2d)
                    radius2d = r;
            }
        }
    }
    m->xmin = xmin;
    m->xmax = xmax;
    m->ymin = ymin;
    m->ymax = ymax;
    m->zmin = zmin;
    m->zmax = zmax;
    m->radius = radius;
    m->radius2d = radius2d;
    m->height = zmax - zmin;
}

// 0x4420d0: the count of the parts of the kinds 0x14..0x18.
int CountExpParts(MODEL *m)
{
    int n = 0;
    int i;

    for (i = 0; i < m->nparts; i++) {
        if (m->parts[i].type >= 0x14 && m->parts[i].type <= 0x18)
            n++;
    }
    return n;
}

// The header of a part in the 3DI file (0x3c bytes).
struct EXPPARTHDR {
    BYTE kind;                  // +0x00, 0..4 of the types 0x14..0x17
    BYTE object;                // +0x01
    BYTE opobject;              // +0x02
    BYTE unknown03;
    VEC3 center;                // +0x04
    float radius;               // +0x10
    int nverts;                 // +0x14
    int unknown18;
    int nplanes;                // +0x1c
    int unknown20;
    int npolys;                 // +0x24
    char unknown28[0x3c - 0x28];
};

// A triangle of a part in the 3DI file: the vertices, the plane and the
// codes of the edges.
struct EXPPARTPOLY {
    BYTE v[3];                  // +0x00
    BYTE plane;                 // +0x03
    WORD edge[3];               // +0x04
    WORD unknown0a;
};

// The code of the edge a-b: the high byte is the larger vertex, with bit 7
// when the edge goes down.
#define EDGECODE(a, b) ((a) < (b) ? ((b) << 8) + (a) : (((a) + 0x80) << 8) + (b))

// 0x442110: writes the parts of the kinds 0x14..0x18 to f: the headers,
// then the vertices, the planes and the triangles of each (y is negated).
void WriteExpParts(MODEL *m, FILE *f)
{
    EXPPARTPOLY t;
    VEC3 v;
    float pl[4];
    EXPPARTHDR h;
    OEDPART *p;
    int i, j;
    int a, b, c;

    for (i = 0; i < m->nparts; i++) {
        p = &m->parts[i];
        if (p->type < 0x14 || p->type > 0x18)
            continue;
        memset(&h, 0, sizeof(h));
        switch (p->type) {
        case 0x14:
            h.kind = 0;
            break;
        case 0x15:
            h.kind = 1;
            break;
        case 0x16:
            h.kind = (p->opobject != 0) + 2;
            break;
        case 0x17:
            h.kind = 4;
            break;
        }
        h.object = (BYTE)p->object;
        h.opobject = (BYTE)p->opobject;
        h.center = p->center;
        h.radius = p->radius;
        h.nverts = p->nverts;
        h.nplanes = p->nplanes;
        h.npolys = p->npolys;
        fwrite(&h, sizeof(h), 1, f);
    }
    for (i = 0; i < m->nparts; i++) {
        p = &m->parts[i];
        if (p->type < 0x14 || p->type > 0x18)
            continue;
        memset(&v, 0, sizeof(v));
        memset(pl, 0, sizeof(pl));
        memset(&t, 0, sizeof(t));
        for (j = 0; j < p->nverts; j++) {
            v.y = -p->verts[j].pos.y;
            v.z = p->verts[j].pos.z;
            v.x = p->verts[j].pos.x;
            fwrite(&v, 12, 1, f);
        }
        for (j = 0; j < p->nplanes; j++) {
            pl[1] = -p->planes[j].n.y;
            pl[2] = p->planes[j].n.z;
            pl[0] = p->planes[j].n.x;
            pl[3] = p->planes[j].d;
            fwrite(pl, 16, 1, f);
        }
        for (j = 0; j < p->npolys; j++) {
            t.v[0] = (BYTE)p->polys[j].v[0];
            t.v[1] = (BYTE)p->polys[j].v[1];
            t.v[2] = (BYTE)p->polys[j].v[2];
            t.plane = (BYTE)p->polys[j].plane;
            a = t.v[0];
            b = t.v[1];
            c = t.v[2];
            t.edge[0] = EDGECODE(a, b);
            t.edge[1] = EDGECODE(b, c);
            t.edge[2] = EDGECODE(c, a);
            fwrite(&t, 12, 1, f);
        }
    }
}

// A vertex of the export (0x78 bytes): two vertices are the same when
// all their bytes are the same.
struct EXPVERT {
    VEC3 pos;                   // +0x00, (-y, z, x) of the model
    VEC3 n;                     // +0x0c, the normal
    int color;                  // +0x18, 0xAARRGGBB
    float u, v;                 // +0x1c
    float u2, v2;               // +0x24, of the second pass
    int unknown2c;
    int bone[4];                // +0x30
    float weight[4];            // +0x40
    VEC3 n2;                    // +0x50, the smooth normal
    VEC3 uaxis;                 // +0x5c
    VEC3 vaxis;                 // +0x68
    OEDOBJECT *obj;             // +0x74
};

// The segments of the objects: a segment holds the triangles of one
// material of an object at one level of detail.
struct EXPSEG {
    int unknown00;              // +0x00, the material
    WORD *buf;                  // +0x04, the indices (malloc)
    short nidx;                 // +0x08
    short unknown0a;
    int strip;                  // +0x0c, 1: a strip, 0: a list
    int base;                   // +0x10, the first vertex
    int range;                  // +0x14, the last vertex - base
    int unknown18[4];
    int blend;                  // +0x28, 1: blending_mode > 1
    int bones[16];              // +0x2c, of a skinned mesh
    int nbones;                 // +0x6c
};                              // 0x70 bytes

struct EXPSEGREF {
    EXPSEG *segs;               // +0x00
    int nsegs;                  // +0x04
    int nopaque;                // +0x08
    int nblend;                 // +0x0c
};                              // 0x10 bytes

struct EXPOBJSEGS {
    EXPSEGREF *refs;            // +0x00, one for each level of detail
    int nmats;                  // +0x04
};

EXPVERT *g_ExpVerts;                                    // 0x1eb8c0c
int g_NumExpVerts;                                      // 0x1eb72ec
int g_MaxExpVerts;                                      // 0x1eb72d8
int g_ExpVertStart;                                     // 0x1cc90c8
int g_ExpVertStarts[64];                                // 0x1ebb818
void *g_ExpVertBuf;                                     // 0x1eb72e8
int g_ExpVertBufN;                                      // 0x1cc90cc
int g_ExpVertBufM;                                      // 0x1cc90d0
EXPVERT *g_ExpVerts2;                                   // 0x1f11758
int g_NumExpVerts2;                                     // 0x1f0f934
int g_MaxExpVerts2;                                     // 0x1eb72e4
EXPSEG g_ExpSegs[0x4000];                               // 0x1cf72d8
EXPSEGREF g_ExpSegRefs[0x4000];                         // 0x1ecf930
EXPOBJSEGS g_ExpObjSegs[64];                            // 0x1f11540
int g_NumExpSegs;                                       // 0x1ecf918
char g_ExpRegs[0x400][0x2c];                        // 0x1eb8c10
int g_NumExpRegs;                                   // 0x1eb8c08

// 0x442430: frees the first pool of the vertices.
void ResetExpVerts(void)
{
    if (g_ExpVerts) {
        free(g_ExpVerts);
        g_ExpVerts = 0;
    }
    memset(g_ExpVertStarts, 0, sizeof(g_ExpVertStarts));
    g_NumExpVerts = 0;
    g_MaxExpVerts = 0;
    g_ExpVertStart = 0;
    if (g_ExpVertBuf)
        free(g_ExpVertBuf);
    g_ExpVertBuf = 0;
    g_ExpVertBufN = 0;
    g_ExpVertBufM = 0;
}

// 0x4424a0: the search of AddExpVert starts at the first vertex of the
// segment seg.
void SetExpVertStart(int seg)
{
    g_ExpVertStart = g_ExpVertStarts[seg];
}

// 0x4424c0: frees the second pool of the vertices.
void ResetExpVerts2(void)
{
    if (g_ExpVerts2) {
        free(g_ExpVerts2);
        g_ExpVerts2 = 0;
    }
    g_NumExpVerts2 = 0;
    g_MaxExpVerts2 = 0;
}

// 0x4424f0: the index of the vertex v in the first pool (from the start
// of the segment); a new vertex at the end when it is not there.
int AddExpVert(EXPVERT *v)
{
    int i;

    if (g_ExpVerts) {
        for (i = g_ExpVertStart; i < g_NumExpVerts; i++) {
            if (!memcmp(&g_ExpVerts[i], v, sizeof(EXPVERT)))
                return i;
        }
    } else {
        g_MaxExpVerts = 100;
        g_NumExpVerts = 0;
        g_ExpVerts = (EXPVERT *)malloc(100 * sizeof(EXPVERT));
    }
    if (g_NumExpVerts >= g_MaxExpVerts) {
        g_MaxExpVerts += 100;
        g_ExpVerts = (EXPVERT *)realloc(g_ExpVerts, g_MaxExpVerts * sizeof(EXPVERT));
    }
    g_ExpVerts[g_NumExpVerts] = *v;
    g_NumExpVerts++;
    return g_NumExpVerts - 1;
}

// 0x4425b0: the index of the vertex v in the second pool; a new vertex at
// the end when it is not there.
int AddExpVert2(EXPVERT *v)
{
    int i;

    if (g_ExpVerts2) {
        for (i = 0; i < g_NumExpVerts2; i++) {
            if (!memcmp(&g_ExpVerts2[i], v, sizeof(EXPVERT)))
                return i;
        }
    } else {
        g_MaxExpVerts2 = 100;
        g_NumExpVerts2 = 0;
        g_ExpVerts2 = (EXPVERT *)malloc(100 * sizeof(EXPVERT));
    }
    if (g_NumExpVerts2 >= g_MaxExpVerts2) {
        g_MaxExpVerts2 += 100;
        g_ExpVerts2 = (EXPVERT *)realloc(g_ExpVerts2, g_MaxExpVerts2 * sizeof(EXPVERT));
    }
    g_ExpVerts2[g_NumExpVerts2] = *v;
    g_NumExpVerts2++;
    return g_NumExpVerts2 - 1;
}

// 0x442670: the index of the vertex v in the first pool (from the start
// of the segment), or 0.
int FindExpVert(EXPVERT *v)
{
    int i;

    if (g_ExpVerts) {
        for (i = g_ExpVertStart; i < g_NumExpVerts; i++) {
            if (!memcmp(&g_ExpVerts[i], v, sizeof(EXPVERT)))
                return i;
        }
    }
    return 0;
}

// 0x4426c0: the count of the materials (that are drawn) of the triangles
// of the object obj.
int CountObjectMats(MODEL *m, int obj)
{
    int n = 0;
    int i, j, k;

    for (i = 0; i < m->nmats; i++) {
        if (m->mats[i].render & MR_DONTDRAW)
            continue;
        k = 0;
        for (j = 0; j < m->objects[obj].npolys; j++) {
            if (m->objects[obj].polys[j].mat == i)
                k++;
        }
        if (k)
            n++;
    }
    return n;
}

// 0x442730: gives each object a segment for each of its materials at
// each of the nlods levels of detail.
void InitExpSegs(MODEL *m, int nlods)
{
    EXPSEG *seg;
    EXPSEGREF *ref;
    EXPOBJSEGS *os;
    int i, j, n;

    memset(g_ExpSegs, 0, sizeof(g_ExpSegs));
    memset(g_ExpSegRefs, 0, sizeof(g_ExpSegRefs));
    memset(g_ExpObjSegs, 0, sizeof(g_ExpObjSegs));
    g_NumExpSegs = 0;
    seg = g_ExpSegs;
    ref = g_ExpSegRefs;
    os = g_ExpObjSegs;
    for (i = 0; i < m->nobjects; i++, os++) {
        os->refs = ref;
        n = CountObjectMats(m, i);
        os->nmats = n;
        for (j = 0; j < nlods; j++, ref++) {
            ref->segs = seg;
            ref->nsegs = n;
            seg += n;
        }
    }
    g_NumExpSegs = seg - g_ExpSegs;
}

// 0x4427f0: frees the buffers of the segments.
void FreeExpSegs(void)
{
    int i;

    for (i = 0; i < g_NumExpSegs; i++)
        free(g_ExpSegs[i].buf);
    g_NumExpSegs = 0;
}

// 0x442830: clears the segments and the second pool of the vertices.
void ClearExpSegs(void)
{
    ResetExpVerts2();
    memset(g_ExpSegs, 0, sizeof(g_ExpSegs));
    memset(g_ExpSegRefs, 0, sizeof(g_ExpSegRefs));
    g_NumExpSegs = 0;
}

// 0x442860: the second pool of the vertices becomes the first.
void SwapExpVerts(void)
{
    free(g_ExpVerts);
    g_MaxExpVerts = g_MaxExpVerts2;
    g_ExpVerts = g_ExpVerts2;
    g_NumExpVerts = g_NumExpVerts2;
    g_ExpVerts2 = 0;
    g_NumExpVerts2 = 0;
    g_MaxExpVerts2 = 0;
}

// 0x4428b0: clears the list of the names of the control registers.
void ClearExpRegs(void)
{
    g_NumExpRegs = 0;
}

// 0x4428c0: adds the name of a control register to the list, when it is
// not there.
void AddExpReg(char *name)
{
    int i;

    for (i = 0; i < g_NumExpRegs; i++) {
        if (!_stricmp(name, g_ExpRegs[i]))
            return;
    }
    memset(g_ExpRegs[g_NumExpRegs], 0, 0x2c);
    strcpy(g_ExpRegs[g_NumExpRegs], name);
    g_NumExpRegs++;
}

// 0x442930: the index of the name of a control register in the list, or 0.
int FindExpReg(char *name)
{
    int i;

    for (i = 0; i < g_NumExpRegs; i++) {
        if (!_stricmp(name, g_ExpRegs[i]))
            return i;
    }
    return 0;
}

// 0x442970: the list of the control registers that the functions of the
// materials, the part animations and the lights of the model use.
void CollectExpRegs(MODEL *m)
{
    MATERIAL *mat;
    PARTANIM *a;
    int i;

    for (i = 0; i < m->nmats; i++) {
        mat = &m->mats[i];
        if (mat->mapu.style > 0x70)
            AddExpReg(mat->mapu.ctrlreg);
        if (mat->mapv.style > 0x70)
            AddExpReg(mat->mapv.ctrlreg);
        if (mat->rgbgen.style > 0x70)
            AddExpReg(mat->rgbgen.ctrlreg);
        if (mat->alphagen.style > 0x70)
            AddExpReg(mat->alphagen.ctrlreg);
    }
    if (m->partanimenable) {
        for (i = 0; i < m->nobjects; i++) {
            a = &m->partanims[i];
            if (a->rotatetype == 2) {
                if (a->yaw.style == 0x71)
                    AddExpReg(a->yaw.ctrlreg);
                if (a->pitch.style == 0x71)
                    AddExpReg(a->pitch.ctrlreg);
                if (a->roll.style == 0x71)
                    AddExpReg(a->roll.ctrlreg);
            }
            if (a->scaletype == 1) {
                if (a->scale.style == 0x71)
                    AddExpReg(a->scale.ctrlreg);
            } else if (a->scaletype == 2) {
                if (a->scalex.style == 0x71)
                    AddExpReg(a->scalex.ctrlreg);
                if (a->scaley.style == 0x71)
                    AddExpReg(a->scaley.ctrlreg);
                if (a->scalez.style == 0x71)
                    AddExpReg(a->scalez.ctrlreg);
            }
        }
    }
    for (i = 0; i < m->nlights; i++) {
        if (m->lights[i].color.style > 0x70)
            AddExpReg(m->lights[i].color.ctrlreg);
    }
}

// 0x442b20: writes the names of the control registers to f.
void WriteExpRegs(FILE *f)
{
    int i;

    for (i = 0; i < g_NumExpRegs; i++)
        fwrite(g_ExpRegs[i], 0x2c, 1, f);
}

// A matrix of the export (0x70 bytes): only its first 0x40 bytes go to
// the file.
struct EXPMATRIX {
    float f[16];                // the inverse of the frame of the axes
    VEC3 axis[4];               // +0x40, of the center point
};

EXPMATRIX g_ExpMatrices[0x40];                          // 0x1f0f938
int g_NumExpMatrices;                                   // 0x1f11538

// 0x442b60: the list of the matrices holds one identity matrix.
void InitExpMatrices(void)
{
    memset(&g_ExpMatrices[0], 0, sizeof(EXPMATRIX));
    g_ExpMatrices[0].axis[0].x = 1.0f;
    g_ExpMatrices[0].axis[1].y = 1.0f;
    g_ExpMatrices[0].axis[2].z = 1.0f;
    g_ExpMatrices[0].f[0] = 1.0f;
    g_ExpMatrices[0].f[5] = 1.0f;
    g_ExpMatrices[0].f[10] = 1.0f;
    g_ExpMatrices[0].f[15] = 1.0f;
    g_NumExpMatrices = 1;
}

// 0x442bb0: writes the matrices to f.
void WriteExpMatrices(FILE *f)
{
    int i;

    for (i = 0; i < g_NumExpMatrices; i++)
        fwrite(&g_ExpMatrices[i], 0x40, 1, f);
}

struct FMATRIX;
extern "C" FMATRIX *FMatrixInvert(FMATRIX *m);          // 0x416b10 (fixmath.cpp)
FRAME4 *PolyFrameFlipY(OEDOBJECT *o, int poly);         // 0x41ffc0 (oedmodel.cpp)

// A texture projector of the export (0xe8 bytes): the frame of the last
// triangle of its material, turned by the angles of the projector, and
// its inverse.
struct EXPPROJ {
    FRAME4 frame;               // +0x00
    FRAME4 inv;                 // +0x40
    int mat;                    // +0x80
    char unknown84[0xe8 - 0x84];
};

EXPPROJ g_ExpProj[0x20];                                // 0x1cc90d8
int g_NumExpProj;                                       // 0x1f11754

// 0x442bf0: a projector for each material of the kind projector that a
// triangle uses.
void CollectExpProjectors(MODEL *m)
{
    FRAME4 f;
    MATERIAL *mat;
    int found;
    int i, j, k;

    g_NumExpProj = 0;
    for (i = 0; i < m->nmats; i++) {
        mat = &m->mats[i];
        if (!mat->projector)
            continue;
        found = 0;
        for (j = 0; j < m->nobjects; j++) {
            for (k = 0; k < m->objects[j].npolys; k++) {
                if (m->objects[j].polys[k].mat == i) {
                    f = *PolyFrameFlipY(&m->objects[j], k);
                    RotateFrame(&f, mat->projyaw, mat->projpitch);
                    found = 1;
                }
            }
        }
        if (found) {
            g_ExpProj[g_NumExpProj].frame = f;
            g_ExpProj[g_NumExpProj].inv = *(FRAME4 *)FMatrixInvert((FMATRIX *)&f);
            g_ExpProj[g_NumExpProj].mat = i;
            g_NumExpProj++;
        }
    }
}

// A group of the export (0x5c bytes): a plane of a material of the kind
// action plane, and a copy of the start of the segment of the material.
struct EXPGROUP {
    int type;                   // +0x00, actionplane_type
    VEC3 p;                     // +0x04, a point of the plane
    VEC3 n;                     // +0x10, its normal
    char unknown1c[0x30 - 0x1c];
    char seg[0x28];             // +0x30
    int key;                    // +0x58, the material
};

EXPGROUP g_ExpGroups[0x40];                             // 0x1eb72f8
int g_NumExpGroups;                                     // 0x1eb72e0

// 0x442d80: copies to each group the start of the segment of the first
// level of detail of each object with the key of the group.
void CopyExpGroupSegs(MODEL *m)
{
    EXPSEGREF *ref;
    int i, j, k;

    for (k = 0; k < g_NumExpGroups; k++) {
        for (i = 0; i < m->nobjects; i++) {
            ref = g_ExpObjSegs[i].refs;
            for (j = 0; j < ref->nsegs; j++) {
                if (ref->segs[j].unknown00 == g_ExpGroups[k].key)
                    memcpy(g_ExpGroups[k].seg, &ref->segs[j], 0x28);
            }
        }
    }
}

int g_ExpVertMap[0x8000];                               // 0x1cccad8
int g_NumExpVertMapped;                                 // 0x1ebb810

// 0x442e30: no vertex of the first pool has a new place yet.
void ResetExpVertMap(void)
{
    memset(g_ExpVertMap, -1, sizeof(g_ExpVertMap));
    g_NumExpVertMapped = 0;
}

// 0x442e50: gives the vertices without a place the places after the
// others, then moves each vertex of the first pool to its place.
void SortSegmentedVertsFinish(void)
{
    EXPVERT *tmp;
    int n, i;

    n = g_NumExpVertMapped;
    if (n < g_NumExpVerts) {
        for (i = 0; i < g_NumExpVerts; i++) {
            if (g_ExpVertMap[i] < 0)
                g_ExpVertMap[i] = n++;
        }
        g_NumExpVertMapped = n;
    }
    tmp = (EXPVERT *)malloc(g_NumExpVerts * sizeof(EXPVERT));
    if (!tmp) {
        MessageBoxA(0, "Out of Memory!", "exp3di_SortSegmentedVertsFinish", 0);
        return;
    }
    memcpy(tmp, g_ExpVerts, g_NumExpVerts * sizeof(EXPVERT));
    for (i = 0; i < g_NumExpVerts; i++)
        g_ExpVerts[g_ExpVertMap[i]] = tmp[i];
    free(tmp);
}

// 0x442f30: 1 when a material of the model has a shader.
int HasShaderMats(MODEL *m)
{
    int i;

    for (i = 0; i < m->nmats; i++) {
        if (m->mats[i].shader)
            return 1;
    }
    return 0;
}

// The image file of the C library (dxt.cpp).
struct IMAGEFILE {
    char name[0x10];            // +0x00
    int size;                   // +0x10, pixels
    unsigned int flags;         // +0x14
    int wmask;                  // +0x18
    int hmask;                  // +0x1c
    short width;                // +0x20
    short height;               // +0x22
    short wbits;                // +0x24
    short hbits;                // +0x26
    unsigned char *data;        // +0x28
};

extern "C" {
void InitImage(IMAGEFILE *img);                         // 0x416710 (dxt.cpp)
int LoadTGA(IMAGEFILE *img, char *name);                // 0x415f30 (dxt.cpp)
void FreeImage(IMAGEFILE *img);                         // 0x414ba0 (dxt.cpp)
void SetExtension(char *name, char *ext);               // 0x43fd50 (tokfile.cpp)
}
extern char g_EdTexturePath[];                          // 0x10fed2c (oedmain.cpp)

// A texture of the export (0x54 bytes): a picture (LoadPcx8 fills the
// first 0x30 bytes), and the name of its .tga or its .pcx file.
struct EXPTEX {
    char name[0x10];            // +0x00
    int size;                   // +0x10, pixels
    char unknown14[0x20 - 0x14];
    short width;                // +0x20
    short height;               // +0x22
    char unknown24[0x30 - 0x24];
    char tga[0x10];             // +0x30
    char pcx[0x10];             // +0x40
    int flags;                  // +0x50, 0x10: the alpha
};

EXPTEX g_ExpTex[0x200];                                 // 0x1cecad8
int g_NumExpTex;                                        // 0x1eb72f0
char g_ExpPath[0x200];                                  // 0x1eb89f8

// 0x442f60: adds the texture name (a .tga file of the texture folder) to
// the list; its index, or 255 when it does not load. It does not look for
// the name in the list.
int AddExpTexture(char *name, int flags)
{
    IMAGEFILE img;
    char file[0x80];

    InitImage(&img);
    strcpy(file, name);
    if (!strchr(file, '.'))
        SetExtension(file, "tga");
    sprintf(g_ExpPath, "%s\\%s", g_EdTexturePath, file);
    if (LoadTGA(&img, g_ExpPath))
        return 255;
    g_ExpTex[g_NumExpTex].size = img.width * img.height;
    g_ExpTex[g_NumExpTex].width = img.width;
    g_ExpTex[g_NumExpTex].height = img.height;
    g_ExpTex[g_NumExpTex].flags = flags;
    strcpy(g_ExpTex[g_NumExpTex].tga, name);
    g_ExpTex[g_NumExpTex].pcx[0] = 0;
    strcpy(g_ExpTex[g_NumExpTex].name, name);
    FreeImage(&img);
    g_NumExpTex++;
    return g_NumExpTex - 1;
}

extern "C" int LoadPcx8(void *pic, char *name);         // 0x415600 (dxt.cpp)

// 0x443080: the index of the texture name in the list (a .tga file, or
// a .pcx file with the same alpha flag 0x10); it adds the texture when it
// is not there. 255 when the name is empty or the file does not load.
int FindExpTexture(char *name, int flags)
{
    char file[0x78];
    int i;

    if (!name || !*name)
        return 255;
    strcpy(file, name);
    _strupr(file);
    if (strstr(file, ".TGA"))
        return AddExpTexture(name, flags);
    if (!strchr(file, '.'))
        SetExtension(file, "pcx");
    for (i = 0; i < g_NumExpTex; i++) {
        if (!_stricmp(file, g_ExpTex[i].name) && !((g_ExpTex[i].flags ^ flags) & 0x10)) {
            g_ExpTex[i].flags |= flags;
            return i;
        }
    }
    sprintf(g_ExpPath, "%s\\%s", g_EdTexturePath, file);
    if (LoadPcx8(&g_ExpTex[g_NumExpTex], g_ExpPath))
        return 255;
    g_ExpTex[g_NumExpTex].flags = flags;
    g_ExpTex[g_NumExpTex].tga[0] = 0;
    strcpy(g_ExpTex[g_NumExpTex].pcx, file);
    g_NumExpTex++;
    return g_NumExpTex - 1;
}

// 0x443200: as AddExpTexture, without the name of the picture (alpha is
// not used).
int AddExpTga(char *name, char *alpha, int flags)
{
    IMAGEFILE img;
    char file[0x78];

    InitImage(&img);
    strcpy(file, name);
    if (!strchr(file, '.'))
        SetExtension(file, "tga");
    sprintf(g_ExpPath, "%s\\%s", g_EdTexturePath, file);
    if (LoadTGA(&img, g_ExpPath))
        return 255;
    g_ExpTex[g_NumExpTex].size = img.width * img.height;
    g_ExpTex[g_NumExpTex].width = img.width;
    g_ExpTex[g_NumExpTex].height = img.height;
    g_ExpTex[g_NumExpTex].flags = flags;
    strcpy(g_ExpTex[g_NumExpTex].tga, name);
    FreeImage(&img);
    g_NumExpTex++;
    return g_NumExpTex - 1;
}

// A user point in the 3DI file (0x30 bytes): the position and the third
// axis in 16.16 fixed point.
struct EXPUP {
    int pos[3];                 // +0x00
    int axis[3];                // +0x0c
    int number;                 // +0x18
    BYTE kind;                  // +0x1c
    BYTE n1;                    // +0x1d, the numbers of an "S?nn?nn" name
    BYTE n2;                    // +0x1e
    BYTE unknown1f;
    char name[0x10];            // +0x20
};

#define DIGIT(c) ((c) >= '0' && (c) <= '9')

// 0x443310: writes the user points of the model to f (shift is not
// used).
void WriteExpUps(FILE *f, MODEL *m, int shift)
{
    EXPUP r;
    OEDUP *u;
    int i, v;

    for (i = 0; i < m->nups; i++) {
        u = &m->ups[i];
        memset(&r, 0, sizeof(r));
        r.pos[0] = (int)(u->pos.x * 65536.0f);
        r.pos[1] = (int)(u->pos.y * 65536.0f);
        r.pos[2] = (int)(u->pos.z * 65536.0f);
        r.axis[0] = (int)(u->axis[2].x * 65536.0f);
        r.axis[1] = (int)(u->axis[2].y * 65536.0f);
        r.axis[2] = (int)(u->axis[2].z * 65536.0f);
        r.kind = (BYTE)u->kind;
        r.number = u->number;
        sprintf(r.name, u->name);
        if (r.kind == 'L' && r.name[0] == 'S') {
            v = 0;
            if (DIGIT(r.name[2]))
                v = r.name[2] - '0';
            if (DIGIT(r.name[3]))
                v = v * 10 + r.name[3] - '0';
            r.n1 = (BYTE)v;
            v = 0;
            if (DIGIT(r.name[5]))
                v = r.name[5] - '0';
            if (DIGIT(r.name[6]))
                v = v * 10 + r.name[6] - '0';
            r.n2 = (BYTE)v;
        }
        fwrite(&r, sizeof(r), 1, f);
    }
}

// The smooth normal and texture axes of each corner of a triangle.
struct EXPCORNER {
    VEC3 n;                     // +0x00
    VEC3 u;                     // +0x0c
    VEC3 v;                     // +0x18
};

EXPCORNER g_ExpCorners[0x2000][3];                      // 0x1f9e160

// 0x443480: the normal and the texture axes of each corner of the
// triangles of the object obj: the sum of those of the triangles at the
// vertex that share a smoothing group with the triangle. Then the list of
// the points holds the normals of the triangles and of the corners.
void SmoothExpCorners(MODEL *m, int obj)
{
    VEC3 s[3];
    OEDPOLY *polys;
    int npolys;
    int i, j, k, vi;

    g_NumExpPoints = 0;
    npolys = m->objects[obj].npolys;
    polys = m->objects[obj].polys;
    for (i = 0; i < npolys; i++) {
        for (k = 0; k < 3; k++) {
            vi = polys[i].v[k];
            s[0].x = 0;
            s[0].y = 0;
            s[0].z = 0;
            s[1].x = 0;
            s[1].y = 0;
            s[1].z = 0;
            s[2].x = 0;
            s[2].y = 0;
            s[2].z = 0;
            if (polys[i].selected) {
                for (j = 0; j < npolys; j++) {
                    if ((polys[j].selected & polys[i].selected)
                        && (polys[j].v[0] == vi || polys[j].v[1] == vi || polys[j].v[2] == vi)) {
                        s[0].x += polys[j].normal.x;
                        s[0].y += polys[j].normal.y;
                        s[0].z += polys[j].normal.z;
                        s[1].x += polys[j].uaxis.x;
                        s[1].y += polys[j].uaxis.y;
                        s[1].z += polys[j].uaxis.z;
                        s[2].x += polys[j].vaxis.x;
                        s[2].y += polys[j].vaxis.y;
                        s[2].z += polys[j].vaxis.z;
                    }
                }
            } else {
                // Retail copies the x values (a -0 stays -0) and adds the
                // y and z values to 0 (a -0 becomes 0). cl 13 makes copies
                // of all the adds to 0, thus ZADD gives the result of the
                // add.
#define ZADD(v) ((v) == 0.0f ? 0.0f : (v))
                s[0].x = polys[i].normal.x;
                s[0].y = ZADD(polys[i].normal.y);
                s[0].z = ZADD(polys[i].normal.z);
                s[1].x = polys[i].uaxis.x;
                s[1].y = ZADD(polys[i].uaxis.y);
                s[1].z = ZADD(polys[i].uaxis.z);
                s[2].x = polys[i].vaxis.x;
                s[2].y = ZADD(polys[i].vaxis.y);
                s[2].z = ZADD(polys[i].vaxis.z);
#undef ZADD
            }
            s[0].Normalize();
            g_ExpCorners[i][k].n = s[0];
            s[1].Normalize();
            s[2].Normalize();
            g_ExpCorners[i][k].u = s[1];
            g_ExpCorners[i][k].v = s[2];
        }
    }
    for (i = 0; i < npolys; i++) {
        AddExpPoint(&polys[i].normal);
        if (polys[i].selected) {
            AddExpPoint(&g_ExpCorners[i][0].n);
            AddExpPoint(&g_ExpCorners[i][1].n);
            AddExpPoint(&g_ExpCorners[i][2].n);
        }
    }
}

// The header of the collision data in the 3DI file (0x88 bytes).
struct EXPCOLHDR {
    int flags;                  // +0x00, 1: attribute 4 of the model
    int size;                   // +0x04, the bytes after the header
    int unknown08;
    int radius;                 // +0x0c
    int radius2d;               // +0x10
    int height;                 // +0x14
    int xmin, xmax;             // +0x18
    int ymin, ymax;             // +0x20
    int zmin, zmax;             // +0x28
    int nverts;                 // +0x30
    int unknown34;
    int npoints;                // +0x38, the normals (see below)
    int unknown3c;
    int npolys;                 // +0x40
    int unknown44;
    int nobjects;               // +0x48
    int unknown4c;
    int nattach;                // +0x50
    int unknown54;
    int nplanes;                // +0x58
    int unknown5c;
    int nparts;                 // +0x60
    int unknown64[9];
};

// A vertex of the collision data (8 bytes).
struct EXPCOLVERT {
    short x, y, z;              // 8.8
    short bone;
};

// A normal of the collision data (8 bytes).
struct EXPCOLNORM {
    short x, y, z;              // 2.14
    short axis;                 // 1, 2 or 4: the largest component
};

// A triangle of the collision data (0x2c bytes).
struct EXPCOLPOLY {
    short v[3];                 // +0x00
    short normal;               // +0x06, the index of the normal
    int d;                      // +0x08, the distance of the plane
    int xmin, xmax;             // +0x0c
    int ymin, ymax;             // +0x14
    int zmin, zmax;             // +0x1c
    int flags;                  // +0x24
    BYTE surface;               // +0x28
    BYTE unknown29;
    short unknown2a;
};

// An object of the collision data (0x80 bytes).
struct EXPCOLOBJ {
    int flags;                  // +0x00
    int nverts;                 // +0x04
    int unknown08;
    int npolys;                 // +0x0c
    int unknown10;
    int firstpoint;             // +0x14
    int unknown18;
    int nparts;                 // +0x1c
    int unknown20;
    int parent;                 // +0x24
    int unknown28[3];
    int x, y, z;                // +0x34, the center point
    int xmin, xmax;             // +0x40
    int ymin, ymax;             // +0x48
    int zmin, zmax;             // +0x50
    int cx, cy, cz;             // +0x58
    int radius;                 // +0x64
    int radius2d;               // +0x68
    int height;                 // +0x6c
    int unknown70[4];
};

// A part of the collision data (0x60 bytes).
struct EXPCOLPART {
    int type;                   // +0x00
    int flags;                  // +0x04
    int cx, cy, cz;             // +0x08
    int radius;                 // +0x14
    int radius2d;               // +0x18
    int height;                 // +0x1c
    int hx, hy, hz;             // +0x20
    int unknown2c;
    int xmin, xmax;             // +0x30
    int ymin, ymax;             // +0x38
    int zmin, zmax;             // +0x40
    int nplanes;                // +0x48
    int unknown4c;
    int unknown50[4];
};

// 0x443980: writes the collision data of the model m to f: the header,
// the vertices, the normals, the triangles, the objects, the attachment
// points, the planes and the parts of the model h. The positions are
// fixed point, with shift bits of fraction.
int ExpCollision(MODEL *m, FILE *f, int shift, MODEL *h)
{
    EXPCOLHDR hdr;
    EXPCOLVERT cv;
    EXPCOLNORM cn;
    EXPCOLPOLY cp;
    EXPCOLOBJ co;
    EXPCOLPART cpart;
    int pt[4];
    char buf[256];
    OEDPOLY *poly;
    OEDVERT *v;
    MATERIAL *mat;
    OEDPART *p;
    VEC3 pos;
    float s, t, r, rmax, r2d;
    float xmin, xmax, ymin, ymax, zmin, zmax;
    float cx, cy, cz, dx, dy, dz;
    int i, j, k, n;

    memset(&hdr, 0, sizeof(hdr));
    for (i = 0; i < m->nobjects; i++) {
        hdr.nverts += m->objects[i].nverts;
        hdr.npolys += m->objects[i].npolys;
    }
    for (i = 0; i < m->nobjects; i++) {
        SmoothExpCorners(m, i);
        m->objects[i].firstpoint = g_NumExpPoints;
        hdr.npoints += g_NumExpPoints;
    }
    hdr.nattach = m->nattach;
    hdr.nobjects = m->nobjects;
    hdr.nplanes = h->totalplanes;
    hdr.nparts = h->nparts;
    for (i = 0; i < h->nparts; i++) {
        if (h->parts[i].type >= 0x14 && h->parts[i].type <= 0x18) {
            hdr.nparts--;
            hdr.nplanes -= h->parts[i].nplanes;
        }
    }
    CalcModelBounds(m);
    n = 1 << shift;
    s = (float)n;
    hdr.xmin = (int)(s * m->xmin);
    hdr.xmax = (int)(s * m->xmax);
    hdr.ymin = (int)(s * m->ymin);
    hdr.ymax = (int)(s * m->ymax);
    hdr.zmin = (int)(s * m->zmin);
    hdr.zmax = (int)(s * m->zmax);
    hdr.radius = (int)(s * m->radius);
    hdr.radius2d = (int)(s * m->radius2d);
    hdr.height = (int)(s * m->height);
    hdr.flags = 0;
    if (m->attributes & 4)
        hdr.flags = 1;
    hdr.size = hdr.nverts * 8 + hdr.npoints * 8 + hdr.npolys * 0x2c + hdr.nobjects * 0x80
             + hdr.nattach * 0xc + hdr.nparts * 0x60 + hdr.nplanes * 0x10;
    fwrite(&hdr, sizeof(hdr), 1, f);

    // the vertices
    for (i = 0; i < m->nobjects; i++) {
        for (j = 0; j < m->objects[i].nverts; j++) {
            pos = m->objects[i].verts[j].pos;
            cv.x = (short)(int)(pos.x * 256.0f);
            cv.y = (short)(int)(pos.y * 256.0f);
            cv.z = (short)(int)(pos.z * 256.0f);
            cv.bone = (short)m->objects[i].verts[j].bone0;
            fwrite(&cv, sizeof(cv), 1, f);
        }
    }

    // the normals
    for (i = 0; i < m->nobjects; i++) {
        SmoothExpCorners(m, i);
        for (k = 0; k < g_NumExpPoints; k++) {
            cn.x = (short)(int)(g_ExpPoints[k].x * 16384.0f);
            cn.y = (short)(int)(g_ExpPoints[k].y * 16384.0f);
            cn.z = (short)(int)(g_ExpPoints[k].z * 16384.0f);
            if (abs(cn.z) > abs(cn.x) && abs(cn.z) > abs(cn.y))
                cn.axis = 1;
            else if (abs(cn.y) > abs(cn.x) && abs(cn.y) > abs(cn.z))
                cn.axis = 2;
            else
                cn.axis = 4;
            fwrite(&cn, sizeof(cn), 1, f);
        }
    }

    // the triangles
    for (i = 0; i < m->nobjects; i++) {
        SmoothExpCorners(m, i);
        for (j = 0; j < m->objects[i].npolys; j++) {
            cp.unknown29 = 0;
            cp.v[0] = (short)m->objects[i].polys[j].v[0];
            cp.v[1] = (short)m->objects[i].polys[j].v[1];
            cp.v[2] = (short)m->objects[i].polys[j].v[2];
            cp.normal = FindExpPoint(&m->objects[i].polys[j].normal);
            k = cp.normal;
            v = &m->objects[i].verts[m->objects[i].polys[j].v[0]];
            t = -(g_ExpPoints[k].x * v->pos.x) - g_ExpPoints[k].y * v->pos.y
                - g_ExpPoints[k].z * v->pos.z;
            cp.d = (int)(s * t);
            v = &m->objects[i].verts[m->objects[i].polys[j].v[0]];
            cp.xmin = cp.xmax = (int)(s * v->pos.x);
            cp.ymin = cp.ymax = (int)(s * v->pos.y);
            cp.zmin = cp.zmax = (int)(s * v->pos.z);
            for (k = 1; k < 3; k++) {
                v = &m->objects[i].verts[m->objects[i].polys[j].v[k]];
                if (cp.xmin > s * v->pos.x)
                    cp.xmin = (int)(s * v->pos.x);
                if (cp.xmax < s * v->pos.x)
                    cp.xmax = (int)(s * v->pos.x);
                if (cp.ymin > s * v->pos.y)
                    cp.ymin = (int)(s * v->pos.y);
                if (cp.ymax < s * v->pos.y)
                    cp.ymax = (int)(s * v->pos.y);
                if (cp.zmin > s * v->pos.z)
                    cp.zmin = (int)(s * v->pos.z);
                if (cp.zmax < s * v->pos.z)
                    cp.zmax = (int)(s * v->pos.z);
            }
            mat = &m->mats[m->objects[i].polys[j].mat];
            cp.flags = 0;
            if (mat->render & MR_2SIDED)
                cp.flags = 1;
            if (mat->render & MR_DONTDRAW)
                cp.flags |= 2;
            if (mat->physical & 0x10)
                cp.flags |= 0x10;
            if (mat->physical & 0x20)
                cp.flags |= 0x20;
            if (mat->physical & 0x40)
                cp.flags |= 0x40;
            if (mat->physical & 0x80)
                cp.flags |= 0x80;
            if (mat->physical & MP_MOVEIGNORE)
                cp.flags |= 0x100;
            if (mat->physical & MP_BACKMOVEIGNORE)
                cp.flags |= 0x800;
            if (mat->physical & MP_NOSCARRING)
                cp.flags |= 0x400;
            cp.surface = 0;
            if (mat->physical & 1)
                cp.surface = 0xe;
            if (mat->physical & 2)
                cp.surface = 0xd;
            if (mat->physical & 4)
                cp.surface = 0xc;
            if (mat->physical & 8)
                cp.surface = 0x11;
            if (mat->physical & 0x200)
                cp.surface = 0x12;
            if (mat->physical & 0x400)
                cp.surface = 0x10;
            if (mat->physical & 0x800)
                cp.surface = 0xf;
            if (mat->physical & 0x10000)
                cp.surface = 7;
            if (mat->physical & 0x20000)
                cp.surface = 0x13;
            if (mat->physical & 0x40000)
                cp.surface = 1;
            cp.unknown2a = 0;
            fwrite(&cp, sizeof(cp), 1, f);
        }
    }

    // the objects
    for (i = 0; i < m->nobjects; i++) {
        memset(&co, 0, sizeof(co));
        co.flags = 0;
        if (m->objects[i].flags & 1)
            co.flags = 1;
        co.npolys = m->objects[i].npolys;
        co.nverts = m->objects[i].nverts;
        co.firstpoint = m->objects[i].firstpoint;
        if (i < h->nobjects)
            co.nparts = h->objects[i].nparts;
        else
            co.nparts = 0;
        co.parent = m->objects[i].parent;
        xmin = ymin = zmin = 10000.0f;
        xmax = ymax = zmax = -10000.0f;
        if (!g_ExpSkinned) {
            for (j = 0; j < m->objects[i].nverts; j++) {
                v = &m->objects[i].verts[j];
                if (xmin > v->pos.x)
                    xmin = v->pos.x;
                if (xmax < v->pos.x)
                    xmax = v->pos.x;
                if (ymin > v->pos.y)
                    ymin = v->pos.y;
                if (ymax < v->pos.y)
                    ymax = v->pos.y;
                if (zmin > v->pos.z)
                    zmin = v->pos.z;
                if (zmax < v->pos.z)
                    zmax = v->pos.z;
            }
            for (k = 0; k < h->nparts; k++) {
                p = &h->parts[k];
                if (p->object != i)
                    continue;
                if (xmin > p->xmin)
                    xmin = p->xmin;
                if (xmax < p->xmax)
                    xmax = p->xmax;
                if (ymin > p->ymin)
                    ymin = p->ymin;
                if (ymax < p->ymax)
                    ymax = p->ymax;
                if (zmin > p->zmin)
                    zmin = p->zmin;
                if (zmax < p->zmax)
                    zmax = p->zmax;
            }
        } else {
            for (k = 0; k < m->nobjects; k++) {
                for (j = 0; j < m->objects[k].nverts; j++) {
                    v = &m->objects[k].verts[j];
                    if (v->bone0 != i)
                        continue;
                    if (xmin > v->pos.x)
                        xmin = v->pos.x;
                    if (xmax < v->pos.x)
                        xmax = v->pos.x;
                    if (ymin > v->pos.y)
                        ymin = v->pos.y;
                    if (ymax < v->pos.y)
                        ymax = v->pos.y;
                    if (zmin > v->pos.z)
                        zmin = v->pos.z;
                    if (zmax < v->pos.z)
                        zmax = v->pos.z;
                }
            }
        }
        co.xmin = (int)(xmin * s);
        co.xmax = (int)(xmax * s);
        co.ymin = (int)(ymin * s);
        co.ymax = (int)(ymax * s);
        co.zmin = (int)(zmin * s);
        co.zmax = (int)(zmax * s);
        cx = (xmax + xmin) * 0.5f;
        co.cx = (co.xmin + co.xmax) >> 1;
        cy = (ymax + ymin) * 0.5f;
        co.cy = (co.ymin + co.ymax) >> 1;
        cz = (zmax + zmin) * 0.5f;
        co.cz = (co.zmin + co.zmax) >> 1;
        rmax = 0;
        r2d = 0;
        if (!g_ExpSkinned) {
            for (j = 0; j < m->objects[i].nverts; j++) {
                v = &m->objects[i].verts[j];
                dx = v->pos.x - cx;
                dy = v->pos.y - cy;
                dz = v->pos.z - cz;
                r = (float)sqrt(dz * dz + dx * dx + dy * dy);
                if (r > rmax)
                    rmax = r;
                r = (float)sqrt(dx * dx + dy * dy);
                if (r > r2d)
                    r2d = r;
            }
        } else {
            for (k = 0; k < m->nobjects; k++) {
                for (j = 0; j < m->objects[k].nverts; j++) {
                    v = &m->objects[k].verts[j];
                    if (v->bone0 != i)
                        continue;
                    dx = v->pos.x - cx;
                    dy = v->pos.y - cy;
                    dz = v->pos.z - cz;
                    r = (float)sqrt(dz * dz + dx * dx + dy * dy);
                    if (r > rmax)
                        rmax = r;
                    r = (float)sqrt(dx * dx + dy * dy);
                    if (r > r2d)
                        r2d = r;
                }
            }
        }
        co.radius = (int)(rmax * s);
        co.radius2d = (int)(r2d * s);
        co.height = co.zmax - co.zmin;
        co.x = (int)(s * m->centers[i].pos.x);
        co.y = (int)(s * m->centers[i].pos.y);
        co.z = (int)(s * m->centers[i].pos.z);
        fwrite(&co, sizeof(co), 1, f);
    }

    // the attachment points
    for (i = 0; i < m->nattach; i++) {
        pt[0] = (int)(s * m->attach[i].pos.x);
        pt[1] = (int)(s * m->attach[i].pos.y);
        pt[2] = (int)(s * m->attach[i].pos.z);
        fwrite(pt, 0xc, 1, f);
    }

    // the planes of the parts
    for (i = 0; i < h->nparts; i++) {
        if (h->parts[i].type >= 0x14 && h->parts[i].type <= 0x18)
            continue;
        for (j = 0; j < h->parts[i].nplanes; j++) {
            pt[0] = (int)(h->parts[i].planes[j].n.x * 65536.0f);
            pt[1] = (int)(h->parts[i].planes[j].n.y * 65536.0f);
            pt[2] = (int)(h->parts[i].planes[j].n.z * 65536.0f);
            pt[3] = (int)(h->parts[i].planes[j].d * 65536.0f);
            fwrite(pt, 0x10, 1, f);
        }
    }

    // the parts
    for (i = 0; i < h->nparts; i++) {
        memset(&cpart, 0, sizeof(cpart));
        p = &h->parts[i];
        if (p->type >= 0x14 && p->type <= 0x18)
            continue;
        switch (p->type) {
        case 0:    cpart.type = 0; break;
        case 1:    cpart.type = 1; break;
        case 2:    cpart.type = 2; break;
        case 3:    cpart.type = 3; break;
        case 4:    cpart.type = 4; break;
        case 5:    cpart.type = 5; break;
        case 6:    cpart.type = 6; break;
        case 7:    cpart.type = 7; break;
        case 8:    cpart.type = 8; break;
        case 9:    cpart.type = 9; break;
        case 10:   cpart.type = 10; break;
        case 0xe:  cpart.type = 0xe; break;
        case 0x10: cpart.type = 0x10; break;
        case 0x11: cpart.type = 0x11; break;
        case 0x12: cpart.type = 0x12; break;
        case 0x13: cpart.type = 0x13; break;
        }
        cpart.flags = p->flags;
        cpart.cx = (int)(s * p->center.x);
        cpart.cy = (int)(s * p->center.y);
        cpart.cz = (int)(s * p->center.z);
        cpart.radius = (int)(s * p->radius);
        cpart.radius2d = (int)(s * p->radius2d);
        // the height is the radius in x and y again (retail)
        cpart.height = (int)(s * p->radius2d);
        cpart.hx = (int)(s * p->hx);
        cpart.hy = (int)(s * p->hy);
        cpart.hz = (int)(s * p->hz);
        cpart.unknown2c = 0;
        cpart.xmin = (int)(s * p->xmin);
        cpart.xmax = (int)(s * p->xmax);
        cpart.ymin = (int)(s * p->ymin);
        cpart.ymax = (int)(s * p->ymax);
        cpart.zmin = (int)(s * p->zmin);
        cpart.zmax = (int)(s * p->zmax);
        cpart.nplanes = p->nplanes;
        cpart.unknown4c = 0;
        fwrite(&cpart, sizeof(cpart), 1, f);
        sprintf(buf, "BBPart %02ld     bbmin (%3ld,%3ld,%3ld)   bbmax (%3ld,%3ld,%3ld)\n",
                h->parts[i].object, cpart.xmin >> 16, cpart.ymin >> 16, cpart.zmin >> 16,
                cpart.xmax >> 16, cpart.ymax >> 16, cpart.zmax >> 16);
        OutputDebugStringA(buf);
    }
    return 1;
}

// 0x444f80: the vertex of the export of the corner corner of the triangle
// poly of the object obj. The corners go in the reverse order, and the
// axes of the model become those of the game (x, y, z = -y, z, x).
void MakeExpVert(EXPVERT *ev, MODEL *m, int obj, int poly, int corner)
{
    VEC3 c, e, d, q, n;
    OEDOBJECT *o;
    OEDPOLY *p;
    MATERIAL *mat;
    EXPCORNER *cr;
    float len, a;
    int k, vi, ti, tree, col;

    memset(ev, 0, sizeof(EXPVERT));
    ev->obj = &m->objects[obj];
    k = 2 - corner;
    o = &m->objects[obj];
    vi = o->polys[poly].v[k];
    ti = o->polys[poly].t[k];
    ev->pos.x = -o->verts[vi].pos.y;
    ev->pos.y = o->verts[vi].pos.z;
    ev->pos.z = o->verts[vi].pos.x;
    cr = &g_ExpCorners[poly][k];
    ev->n.x = -cr->n.y;
    ev->n.y = cr->n.z;
    ev->n.z = cr->n.x;
    p = &m->objects[obj].polys[poly];
    mat = &m->mats[p->mat];
    tree = p->tree;
    if (mat->render & MR_MAGICTREELIGHT) {
        // the normal points away from the center of the tree light
        c.x = -mat->treecenter[tree].y;
        c.y = mat->treecenter[tree].z + mat->treemin[tree].z * 0.0f;
        c.z = mat->treecenter[tree].x;
        d.x = ev->pos.x - c.x;
        d.y = ev->pos.y - c.y;
        d.z = ev->pos.z - c.z;
        e.x = mat->treecenter[tree].y - mat->treemin[tree].y;
        e.z = mat->treecenter[tree].x - mat->treemin[tree].x;
        e.y = mat->treemax[tree].z - mat->treecenter[tree].z;
        q.x = d.x / e.x;
        q.y = d.y / e.y;
        q.z = d.z / e.z;
        len = q.Length();
        n = d;
        n.Normalize();
        if (len < 0.45f) {
            a = (0.45f - len) / 0.45f;
            len = 1.0f - a;
            n.z = len * n.z;
            n.y = len * n.y;
            n.x = len * n.x;
            n.y = n.y - (a + a);
            n.Normalize();
        } else if (len > 0.5f) {
            len = (len - 0.5f) / 0.5f;
            len = len * 1.5f;
            if (len > 0.9f)
                len = 0.9f;
            n.y = len + n.y;
            n.Normalize();
        }
        ev->n = n;
    }
    if (o->uvs2) {
        if (o->uvs2[poly][0] == 0x80000000)
            ev->color = 0x7f7f7f;
        else
            ev->color = o->uvs2[poly][k];
    } else {
        ev->color = 0;
    }
    ev->color |= 0xff000000;
    col = ev->color;
    mat = &m->mats[m->objects[obj].polys[poly].mat];
    if (mat->colortype == 1)
        ev->color = ((((col & 0xff) * mat->color[2]) & 0xff00 | ((col & 0xff00) * mat->color[1]) & 0xff0000) >> 8
                     | (((col & 0xff0000) * mat->color[0]) >> 8) & 0xffff0000) + 0xff000000;
    if (m->mats[m->objects[obj].polys[poly].mat].utiling != 0.0f) {
        ev->u = o->uvs[ti][0];
        ev->v = o->uvs[ti][1];
        ev->u = (ev->u - 0.5f) * m->mats[o->polys[poly].mat].utiling + 0.5f;
        ev->v = (ev->v - 0.5f) * m->mats[o->polys[poly].mat].vtiling + 0.5f;
    } else {
        ev->u = o->uvs[ti][0];
        ev->v = o->uvs[ti][1];
    }
    if (m->mats[m->objects[obj].polys[poly].mat].multitexture) {
        ev->u2 = o->uvs[ti][0];
        ev->v2 = o->uvs[ti][1];
        ev->u2 = (ev->u2 - 0.5f) * m->mats[o->polys[poly].mat + 1].utiling + 0.5f;
        ev->v2 = (ev->v2 - 0.5f) * m->mats[o->polys[poly].mat + 1].vtiling + 0.5f;
    } else {
        ev->u2 = 0;
        ev->v2 = 0;
    }
    mat = &m->mats[m->objects[obj].polys[poly].mat];
    if (mat->colortype == 1 && mat->alphatype == 1) {
        ev->u = 0;
        ev->v = 0;
    }
    ev->bone[0] = 0;
    ev->bone[1] = 0;
    ev->weight[0] = 0;
    ev->weight[1] = 0;
    ev->unknown2c = 0;
    ev->n2.x = -cr->n.y;
    ev->n2.y = cr->n.z;
    ev->n2.z = cr->n.x;
    ev->uaxis.x = -(-cr->u.y);
    ev->uaxis.y = -cr->u.z;
    ev->uaxis.z = -cr->u.x;
    ev->vaxis.x = -cr->v.y;
    ev->vaxis.y = cr->v.z;
    ev->vaxis.z = cr->v.x;
}

struct EXPDW4 {
    DWORD d[4];
};

// 0x445530: as MakeExpVert, with the bones of the vertex. With fakeskin_z,
// the vertex is bound to the bones 0 and 1 by its height and its distance
// from the axis of the model.
void MakeExpSkinVert(EXPVERT *ev, MODEL *m, int obj, int poly, int corner)
{
    OEDOBJECT *o;
    float cx, cy, dx, dy, r, rv, w;
    int vi;

    MakeExpVert(ev, m, obj, poly, corner);
    o = &m->objects[obj];
    vi = o->polys[poly].v[2 - corner];
    if (m->fakeskinz) {
        cx = (m->xmin + m->xmax) * 0.5f;
        cy = (m->ymin + m->ymax) * 0.5f;
        dy = m->ymax - cy;
        dx = m->xmax - cx;
        r = (float)sqrt(dx * dx + dy * dy);
        dy = o->verts[vi].pos.y - cy;
        dx = o->verts[vi].pos.x - cx;
        rv = (float)sqrt(dx * dx + dy * dy);
        ev->bone[1] = 1;
        ev->bone[0] = 0;
        w = rv / r * 0.9f + 0.1f;
        ev->weight[1] = ((o->verts[vi].pos.z - m->zmin) / (m->zmax - m->zmin) * 1.5f - 0.5f) * w;
        if (ev->weight[1] < 0.0f)
            ev->weight[1] = 0;
        if (ev->weight[1] > 1.0f)
            ev->weight[1] = 1.0f;
        ev->weight[0] = 1.0f - ev->weight[1];
        return;
    }
    *(EXPDW4 *)ev->bone = *(EXPDW4 *)&o->verts[vi].bone0;
    *(EXPDW4 *)ev->weight = *(EXPDW4 *)o->verts[vi].weight;
}

// oedpmesh.cpp, tristrip.cpp
int PMeshNumTriangles(void);                            // 0x437f60
void PMeshGetTriangles(short *out);                     // 0x438d80
int PMeshCreate(float *verts, int nverts, int stride, unsigned short *tris, int ntris); // 0x4397c0
void PMeshReduce(int n);                                // 0x439aa0
int Stripify(int numtris, WORD *ptriangles, int *pnumindices, WORD **ppstripindices); // 0x441a00

int g_ExpPolyList[0x8000];                              // 0x2143f60

// 0x445700: the segments of the object obj at the nlods levels of detail:
// for each material, the triangles go to the second pool of the vertices,
// the mesh is reduced (each level by frac of the vertices), and the
// indices of each level are a strip when it is short enough, else a list.
void BuildExpSegs(MODEL *m, int obj, int nlods, float frac)
{
    char msg[256];
    EXPVERT ev[3];
    WORD *strip;
    unsigned short *tris;
    int *map;
    short *list;
    EXPSEG *seg;
    unsigned int ns;
    int mat, segi, n, nt, i, j, k, lod, acc;
    int nverts, step, nidx, lo, hi, v;
    int i0, i1, i2, j0, j1, j2;
    WORD a, b, c;

    SmoothExpCorners(m, obj);
    SetExpVertStart(obj);
    segi = 0;
    for (mat = 0; mat < m->nmats; mat++) {
        if (m->mats[mat].render & MR_DONTDRAW)
            continue;
        n = 0;
        for (i = 0; i < m->objects[obj].npolys; i++) {
            if (m->objects[obj].polys[i].mat == mat)
                g_ExpPolyList[n++] = i;
        }
        if (n == 0)
            continue;
        ResetExpVerts2();
        tris = (unsigned short *)malloc(n * 6);
        map = (int *)malloc(g_NumExpVerts * 4);
        nt = 0;
        for (i = 0; i < n; i++) {
            MakeExpVert(&ev[0], m, obj, g_ExpPolyList[i], 0);
            MakeExpVert(&ev[1], m, obj, g_ExpPolyList[i], 1);
            MakeExpVert(&ev[2], m, obj, g_ExpPolyList[i], 2);
            i0 = FindExpVert(&ev[0]);
            i1 = FindExpVert(&ev[1]);
            i2 = FindExpVert(&ev[2]);
            if (nlods > 1) {
                // the reduction sees only the positions, to 1/256
                ev[0].pos.x = (float)(int)(ev[0].pos.x * 256.0f) * (1.0f / 256.0f);
                ev[0].pos.y = (float)(int)(ev[0].pos.y * 256.0f) * (1.0f / 256.0f);
                ev[0].pos.z = (float)(int)(ev[0].pos.z * 256.0f) * (1.0f / 256.0f);
                ev[1].pos.x = (float)(int)(ev[1].pos.x * 256.0f) * (1.0f / 256.0f);
                ev[1].pos.y = (float)(int)(ev[1].pos.y * 256.0f) * (1.0f / 256.0f);
                ev[1].pos.z = (float)(int)(ev[1].pos.z * 256.0f) * (1.0f / 256.0f);
                ev[2].pos.x = (float)(int)(ev[2].pos.x * 256.0f) * (1.0f / 256.0f);
                ev[2].pos.y = (float)(int)(ev[2].pos.y * 256.0f) * (1.0f / 256.0f);
                ev[2].pos.z = (float)(int)(ev[2].pos.z * 256.0f) * (1.0f / 256.0f);
                ev[0].n.x = 0;
                ev[0].n.y = 0;
                ev[0].n.z = 0;
                ev[0].color = 0;
                ev[1].n.x = 0;
                ev[1].n.y = 0;
                ev[1].n.z = 0;
                ev[1].color = 0;
                ev[2].n.x = 0;
                ev[2].n.y = 0;
                ev[2].n.z = 0;
                ev[2].color = 0;
            }
            j0 = AddExpVert2(&ev[0]);
            j1 = AddExpVert2(&ev[1]);
            j2 = AddExpVert2(&ev[2]);
            map[j0] = i0;
            map[j1] = i1;
            map[j2] = i2;
            if (j0 != j1 && j1 != j2 && j2 != j0) {
                tris[nt * 3] = (unsigned short)j0;
                tris[nt * 3 + 1] = (unsigned short)j1;
                tris[nt * 3 + 2] = (unsigned short)j2;
                nt++;
            }
        }
        nverts = PMeshCreate((float *)g_ExpVerts2, g_NumExpVerts2, sizeof(EXPVERT), tris, nt);
        step = nverts - (int)(nverts * frac);
        acc = 0;
        for (lod = 0; lod < nlods; lod++) {
            PMeshReduce(nverts - acc / nlods + 1);
            nidx = PMeshNumTriangles() * 3;
            list = (short *)malloc(nidx * 2);
            PMeshGetTriangles(list);
            seg = &g_ExpObjSegs[obj].refs[lod].segs[segi];
            seg->unknown00 = mat;
            seg->buf = (WORD *)malloc(nidx * 2);
            seg->nidx = (short)nidx;
            seg->strip = 0;
            seg->unknown0a = 0;
            seg->base = 0;
            seg->range = 0;
            lo = 0x40000000;
            hi = -0x40000000;
            for (j = 0; j < nidx; j++) {
                v = map[(unsigned short)list[j]];
                seg->buf[j] = (WORD)v;
                if (v < lo)
                    lo = v;
                if (v > hi)
                    hi = v;
            }
            for (j = 0; j < nidx; j++)
                seg->buf[j] -= (WORD)lo;
            seg->base = lo;
            seg->range = hi - lo;
            ns = Stripify(nidx / 3, seg->buf, 0, &strip);
            if (nidx * 0.5f < (float)ns) {
                // the strip is longer than half the list: keep the list,
                // in the order of the strip
                k = 0;
                for (j = 0; j < ns - 2; j++) {
                    a = strip[j];
                    if (j & 1) {
                        b = strip[j + 2];
                        c = strip[j + 1];
                    } else {
                        b = strip[j + 1];
                        c = strip[j + 2];
                    }
                    if (a != b && b != c && c != a) {
                        seg->buf[k] = a;
                        seg->buf[k + 1] = b;
                        seg->buf[k + 2] = c;
                        k += 3;
                    }
                }
                if (k != nidx) {
                    sprintf(msg, "%s\r\nList Index Count: %ld\r\nStrip Index Count: %ld\r\nStrip-Ordered List:%ld",
                            "Stripification Error!", nidx, ns, k);
                    MessageBoxA(0, msg, "OED Export", 0);
                }
            } else {
                free(seg->buf);
                seg->buf = (WORD *)malloc(ns * 2);
                memcpy(seg->buf, strip, ns * 2);
                seg->nidx = (short)ns;
                seg->strip = 1;
            }
            delete strip;
            if (m->mats[mat].blending > 1) {
                g_ExpObjSegs[obj].refs[lod].nblend++;
                seg->blend = 1;
            } else {
                g_ExpObjSegs[obj].refs[lod].nopaque++;
                seg->blend = 0;
            }
            free(list);
            acc += step;
        }
        free(tris);
        free(map);
        segi++;
    }
}

// A group of triangles of a skinned mesh (oedskin.cpp, 0x5c bytes).
struct SKINGROUP {
    EXPVERT *verts;             // +0x00
    WORD *tris;                 // +0x04, three indices each
    int ntris;                  // +0x08
    int nverts;                 // +0x0c
    int nbones;                 // +0x10
    int ndone;                  // +0x14
    int nvdone;                 // +0x18
    int bones[16];              // +0x1c
};
void InitSkinGroup(SKINGROUP *g);                       // 0x401000 (oedskin.cpp)
void FreeSkinGroup(SKINGROUP *g);                       // 0x401030 (oedskin.cpp)
int SplitSkin(OEDVERT *verts, WORD *tris, int nverts, int ntris, SKINGROUP *groups); // 0x4011c0

struct EXPTRI {
    int v[3];
    int unknown0c[2];
};                              // 0x14 bytes

EXPTRI g_ExpTris[0x1000];                               // 0x1ebb918
int g_NumExpTris;                                       // 0x1eb72dc
EXPSEG *g_ExpLodSegs[4];                                // 0x1ecf91c
EXPSEGREF *g_ExpLodRefs[4];                             // 0x1f11740
EXPOBJSEGS *g_ExpLodObjSegs[4];                         // 0x1eb8bf8
int g_ExpSkinned;                                       // 0x1f11750, the count of the skinned levels

#define COPYIF(d, s, n) if (s) memcpy(d, s, n)

// 0x445e70: the segments of the skinned model m of the level of detail
// lod: for each material, the triangles of all the objects are cut into
// groups of at most 16 bones (SplitSkin); each group is a segment with
// its own vertices at the end of the buffer of the vertices.
void BuildExpSkinSegs(MODEL *m, int lod)
{
    SKINGROUP groups[64];
    EXPVERT ev[3];
    FILE *f;
    EXPSEG *seg;
    EXPSEGREF *ref;
    EXPVERT *verts, *vp;
    WORD *tris;
    int *remap;
    int mat, i, j, k, n, max, nv, ng, b, t1, t2;

    f = fopen("errout.txt", "wt+");
    ref = &g_ExpSegRefs[lod];
    seg = &g_ExpSegs[g_NumExpSegs];
    g_ExpLodSegs[lod] = seg;
    g_ExpLodRefs[lod] = ref;
    g_ExpLodObjSegs[lod] = &g_ExpObjSegs[lod];
    g_ExpObjSegs[lod].refs = ref;
    g_ExpObjSegs[lod].nmats = 0;
    ref->segs = seg;
    for (mat = 0; mat < m->nmats; mat++) {
        g_NumExpTris = 0;
        for (i = 0; i < m->nobjects; i++) {
            SmoothExpCorners(m, i);
            for (j = 0; j < m->objects[i].npolys; j++) {
                if (m->objects[i].polys[j].mat != mat)
                    continue;
                MakeExpSkinVert(&ev[0], m, i, j, 0);
                MakeExpSkinVert(&ev[1], m, i, j, 1);
                MakeExpSkinVert(&ev[2], m, i, j, 2);
                t1 = FindExpVert(&ev[1]);
                t2 = FindExpVert(&ev[2]);
                g_ExpTris[g_NumExpTris].v[0] = FindExpVert(&ev[0]);
                g_ExpTris[g_NumExpTris].v[1] = t1;
                g_ExpTris[g_NumExpTris].v[2] = t2;
                g_NumExpTris++;
            }
        }
        tris = (WORD *)malloc(g_NumExpTris * 6);
        max = 0;
        for (i = 0; i < g_NumExpTris; i++) {
            tris[i * 3] = (WORD)g_ExpTris[i].v[0];
            tris[i * 3 + 1] = (WORD)g_ExpTris[i].v[1];
            tris[i * 3 + 2] = (WORD)g_ExpTris[i].v[2];
            if (max <= g_ExpTris[i].v[0])
                max = g_ExpTris[i].v[0];
            if (max <= g_ExpTris[i].v[1])
                max = g_ExpTris[i].v[1];
            if (max <= g_ExpTris[i].v[2])
                max = g_ExpTris[i].v[2];
        }
        remap = (int *)malloc(max * 4 + 4);
        memset(remap, -1, max * 4 + 4);
        nv = 0;
        for (i = 0; i < g_NumExpTris; i++) {
            if (remap[tris[i * 3]] == -1)
                remap[tris[i * 3]] = nv++;
            if (remap[tris[i * 3 + 1]] == -1)
                remap[tris[i * 3 + 1]] = nv++;
            if (remap[tris[i * 3 + 2]] == -1)
                remap[tris[i * 3 + 2]] = nv++;
        }
        verts = (EXPVERT *)malloc(nv * sizeof(EXPVERT));
        for (i = 0; i < g_NumExpTris; i++) {
            for (k = 0; k < 3; k++) {
                verts[remap[tris[i * 3 + k]]] = g_ExpVerts[tris[i * 3 + k]];
                // a bone of -1 becomes the first bone, with no weight
                vp = &verts[remap[tris[i * 3 + k]]];
                b = 0;
                for (j = 0; j < 4; j++) {
                    if (vp->bone[j] >= 0) {
                        b = verts[remap[tris[i * 3 + k]]].bone[j];
                        break;
                    }
                }
                if (verts[remap[tris[i * 3 + k]]].bone[0] < 0) {
                    verts[remap[tris[i * 3 + k]]].bone[0] = b;
                    verts[remap[tris[i * 3 + k]]].weight[0] = 0;
                }
                if (verts[remap[tris[i * 3 + k]]].bone[1] < 0) {
                    verts[remap[tris[i * 3 + k]]].bone[1] = b;
                    verts[remap[tris[i * 3 + k]]].weight[1] = 0;
                }
                if (verts[remap[tris[i * 3 + k]]].bone[2] < 0) {
                    verts[remap[tris[i * 3 + k]]].bone[2] = b;
                    verts[remap[tris[i * 3 + k]]].weight[2] = 0;
                }
                if (verts[remap[tris[i * 3 + k]]].bone[3] < 0) {
                    verts[remap[tris[i * 3 + k]]].bone[3] = b;
                    verts[remap[tris[i * 3 + k]]].weight[3] = 0;
                }
                tris[i * 3 + k] = (WORD)remap[tris[i * 3 + k]];
            }
        }
        for (i = 0; i < 64; i++)
            InitSkinGroup(&groups[i]);
        ng = SplitSkin((OEDVERT *)verts, tris, nv, g_NumExpTris, groups);
        free(remap);
        free(verts);
        free(tris);
        for (i = 0; i < ng; i++) {
            n = groups[i].nverts;
            if (g_ExpVertBufN - g_ExpVertBufM >= n)
                continue;
            if (!g_ExpVertBuf) {
                g_ExpVertBuf = malloc(n * sizeof(EXPVERT));
                g_ExpVertBufN += groups[i].nverts;
            } else {
                g_ExpVertBufN += n;
                g_ExpVertBuf = realloc(g_ExpVertBuf, g_ExpVertBufN * sizeof(EXPVERT));
            }
            COPYIF((EXPVERT *)g_ExpVertBuf + g_ExpVertBufM, groups[i].verts, groups[i].nverts * sizeof(EXPVERT));
            seg->unknown00 = mat;
            seg->buf = (WORD *)malloc(groups[i].ntris * 6);
            COPYIF(seg->buf, groups[i].tris, groups[i].ntris * 6);
            seg->nidx = (short)(groups[i].ntris * 3);
            seg->strip = 0;
            seg->nbones = groups[i].nbones;
            seg->base = g_ExpVertBufM;
            seg->range = groups[i].nverts;
            seg->unknown0a = 0;
            COPYIF(seg->bones, groups[i].bones, sizeof(seg->bones));
            if (m->mats[mat].blending > 1) {
                seg->blend = 1;
                ref->nblend++;
            } else {
                seg->blend = 0;
                ref->nopaque++;
            }
            g_ExpVertBufM += seg->range;
            ref->nsegs++;
            seg++;
            g_NumExpSegs++;
        }
        for (i = 0; i < 64; i++)
            FreeSkinGroup(&groups[i]);
    }
    fclose(f);
}

// A function of time in the 3DI file (0xc bytes).
struct EXPWAVE {
    BYTE style;                 // +0x00
    BYTE phase;                 // +0x01, 1/256, or the control register
    short rate;                 // +0x02, 1/256
    int start;                  // +0x04, 0xRRGGBB
    int end;                    // +0x08
};

// The lights in the 3DI file.
struct EXPLIGHTS {
    EXPWAVE ambient;            // +0x00
    EXPWAVE direct;             // +0x0c
    VEC3 dir;                   // +0x18
    int nlights;                // +0x24
    int unknown28[5];
};                              // 0x3c bytes

struct EXPLIGHT {
    EXPWAVE color;              // +0x00
    VEC3 pos;                   // +0x0c
    float radius1;              // +0x18
    float radius2;              // +0x1c
    BYTE number;                // +0x20
    char unknown21[0x30 - 0x21];
};                              // 0x30 bytes

#define RGB24(c) ((((c)[0] & 0xff) * 256 + ((c)[1] & 0xff)) * 256 + ((c)[2] & 0xff))

// 0x4464e0: writes the lights of the model m to f.
int WriteExpLights(MODEL *m, FILE *f)
{
    int hdr[2];
    EXPLIGHTS h;
    EXPLIGHT l[64];
    OEDLIGHT *s;
    int i;

    hdr[0] = 0;
    memset(&h, 0, sizeof(h));
    memset(l, 0, sizeof(l));
    h.ambient.style = (BYTE)m->ambient.style;
    hdr[1] = 0;
    h.ambient.rate = (short)(int)(m->ambient.rate * 256.0f);
    h.ambient.phase = (BYTE)(int)(m->ambient.phase * 256.0f);
    h.ambient.start = RGB24(m->ambient.start);
    h.ambient.end = RGB24(m->ambient.end);
    h.direct.style = (BYTE)m->direct.style;
    h.direct.rate = (short)(int)(m->direct.rate * 256.0f);
    h.direct.phase = (BYTE)(int)(m->direct.phase * 256.0f);
    h.direct.start = RGB24(m->direct.start);
    h.direct.end = RGB24(m->direct.end);
    h.dir.x = 0;
    h.dir.y = -1.0f;
    h.dir.z = 0;
    h.nlights = m->nlights;
    for (i = 0; i < m->nlights; i++) {
        s = &m->lights[i];
        l[i].pos.x = -s->pos.y;
        l[i].pos.y = s->pos.z;
        l[i].pos.z = s->pos.x;
        l[i].radius1 = s->radius1;
        l[i].radius2 = s->radius2;
        if (s->color.style) {
            l[i].color.style = (BYTE)s->color.style;
            l[i].color.rate = (short)(int)(s->color.rate * 256.0f);
            l[i].color.start = RGB24(s->color.start);
            l[i].color.end = RGB24(s->color.end);
            if (s->color.style > 0x70)
                l[i].color.phase = (BYTE)FindExpReg(s->color.ctrlreg);
            else
                l[i].color.phase = (BYTE)(int)(s->color.phase * 256.0f);
        } else {
            l[i].color.rate = 0;
            l[i].color.style = 0x18;
            l[i].color.phase = 0;
            l[i].color.start = (((int)(s->asecolor[0] * 255.0f) & 0xff) * 256
                                + ((int)(s->asecolor[1] * 255.0f) & 0xff)) * 256
                               + ((int)(s->asecolor[2] * 255.0f) & 0xff);
            l[i].color.end = 0;
        }
        l[i].number = (BYTE)m->lights[i].number;
    }
    hdr[0] = 0x100;
    hdr[1] = h.nlights * sizeof(EXPLIGHT) + sizeof(EXPLIGHTS);
    fwrite(hdr, 8, 1, f);
    fwrite(&h, sizeof(h), 1, f);
    fwrite(l, h.nlights * sizeof(EXPLIGHT), 1, f);
    return 0;
}

// 0x446840: the index of the matrix whose axes are those of a (within
// 0.999), or -1.
int FindExpMatrix(VEC3 *a)
{
    EXPMATRIX *x;
    int i;

    for (i = 0; i < g_NumExpMatrices; i++) {
        x = &g_ExpMatrices[i];
        if (x->axis[0].z * a[0].z + x->axis[0].x * a[0].x + x->axis[0].y * a[0].y >= 0.999f
            && x->axis[1].z * a[1].z + x->axis[1].x * a[1].x + x->axis[1].y * a[1].y >= 0.999f
            && x->axis[2].z * a[2].z + x->axis[2].x * a[2].x + x->axis[2].y * a[2].y >= 0.999f)
            return i;
    }
    return -1;
}

struct EXPAXES {
    VEC3 axis[4];
};

// 0x4468e0: a matrix for each center point whose axes are new. The loop
// counts the objects, not the center points (as retail).
void CollectExpMatrices(MODEL *m)
{
    float x[16];
    OEDPOINT *c;
    int i;

    for (i = 0; i < m->nobjects; i++) {
        c = &m->centers[i];
        if (FindExpMatrix(c->axis) != -1)
            continue;
        memset(x, 0, sizeof(x));
        x[15] = 1.0f;
        x[0] = c->axis[1].y;
        x[1] = -c->axis[1].z;
        x[2] = -c->axis[1].x;
        x[4] = -c->axis[2].y;
        x[5] = c->axis[2].z;
        x[6] = c->axis[2].x;
        x[8] = -c->axis[0].y;
        x[9] = c->axis[0].z;
        x[10] = c->axis[0].x;
        memcpy(x, FMatrixInvert((FMATRIX *)x), sizeof(x));
        *(EXPAXES *)g_ExpMatrices[g_NumExpMatrices].axis = *(EXPAXES *)m->centers[i].axis;
        memcpy(g_ExpMatrices[g_NumExpMatrices++].f, x, sizeof(x));
    }
}

// 0x446a00: the plane (a, b, c, d) of the triangle of the vertices v[0..2].
void ExpTriPlane(float *a, float *b, float *c, float *d, EXPVERT *v)
{
    VEC3 n;
    float e1x, e1y, e1z, e2x, e2y, e2z;
    float x, y, z;

    e1z = v[1].pos.z - v[0].pos.z;
    e1y = v[1].pos.y - v[0].pos.y;
    e1x = v[1].pos.x - v[0].pos.x;
    e2z = v[2].pos.z - v[0].pos.z;
    e2y = v[2].pos.y - v[0].pos.y;
    e2x = v[2].pos.x - v[0].pos.x;
    x = e2z * e1y - e2y * e1z;
    y = e2x * e1z - e2z * e1x;
    z = e2y * e1x - e2x * e1y;
    n.x = x;
    n.y = y;
    n.z = z;
    n.Normalize();
    *a = n.x;
    *b = n.y;
    *c = n.z;
    *d = -(n.z * v[0].pos.z + n.x * v[0].pos.x + n.y * v[0].pos.y);
}

// 0x446b00: a group for each material of the kind action plane that a
// triangle uses: the plane of its first triangle.
void CollectExpGroups(MODEL *m)
{
    EXPVERT ev[3];
    VEC3 p, n;
    float a, b, c, d;
    int found;
    int mat, i, j;

    g_NumExpGroups = 0;
    for (mat = 0; mat < m->nmats; mat++) {
        if (!m->mats[mat].actionplane)
            continue;
        found = 0;
        for (i = 0; i < m->nobjects; i++) {
            for (j = 0; j < m->objects[i].npolys; j++) {
                if (m->objects[i].polys[j].mat != mat)
                    continue;
                MakeExpVert(&ev[0], m, i, j, 0);
                MakeExpVert(&ev[1], m, i, j, 1);
                MakeExpVert(&ev[2], m, i, j, 2);
                ExpTriPlane(&a, &b, &c, &d, ev);
                if (!found) {
                    n.x = a;
                    n.y = b;
                    n.z = c;
                    p.x = ev[0].pos.x;
                    p.y = ev[0].pos.y;
                    p.z = ev[0].pos.z;
                    found = 1;
                }
            }
        }
        if (found) {
            g_ExpGroups[g_NumExpGroups].p.x = p.x;
            g_ExpGroups[g_NumExpGroups].p.y = p.y;
            g_ExpGroups[g_NumExpGroups].p.z = p.z;
            g_ExpGroups[g_NumExpGroups].n.x = n.x;
            g_ExpGroups[g_NumExpGroups].n.y = n.y;
            g_ExpGroups[g_NumExpGroups].n.z = n.z;
            g_ExpGroups[g_NumExpGroups].type = m->mats[mat].actionplane;
            g_ExpGroups[g_NumExpGroups].key = mat;
            g_NumExpGroups++;
        }
    }
}

// 0x446cf0: the segments of the model m at one level of detail; the
// vertices that they use get their places in the order of the segments.
void MapExpSegVerts(MODEL *m)
{
    EXPSEG *s;
    int i, j;
    WORD v;

    InitExpSegs(m, 1);
    for (i = 0; i < m->nobjects; i++)
        BuildExpSegs(m, i, 1, 0);
    for (i = 0; i < g_NumExpSegs; i++) {
        s = &g_ExpSegs[i];
        for (j = 0; j < (unsigned short)s->nidx; j++) {
            v = (WORD)(s->buf[j] + (WORD)s->base);
            if (g_ExpVertMap[v] < 0)
                g_ExpVertMap[v] = g_NumExpVertMapped++;
        }
    }
}

// The header of the objects of a level of detail (0x88 bytes).
struct EXPOBJHDR {
    int size;                   // +0x00, the bytes after the header
    int unknown04;
    int nmats;                  // +0x08
    int unknown0c;
    int nobjects;               // +0x10
    int unknown14;
    int nattach;                // +0x18
    int unknown1c;
    short animframes[12];       // +0x20, of each sequence of textures
    short animtime[12];         // +0x38
    int flags;                  // +0x50, 1: skinned, 2: part animation
    int unknown54[3];
    int ngroups;                // +0x60
    int unknown64;
    int nproj;                  // +0x68
    int unknown6c[7];
};

// An object in the 3DI file (0x48 bytes).
struct EXPOBJREC {
    int unknown00;
    int nlods;                  // +0x04
    int unknown08;
    int parent;                 // +0x0c
    VEC3 offset;                // +0x10, from the center point of the parent
    VEC3 pos;                   // +0x1c, of the center point
    VEC3 center;                // +0x28, of the box of the vertices
    int radius;                 // +0x34, 16.16
    int unknown38[4];
};

// A level of detail of an object in the 3DI file (0x20 bytes).
struct EXPLODREC {
    int unknown00;
    int nopaque;                // +0x04
    int unknown08;
    int nblend;                 // +0x0c
    int unknown10[4];
};

// A segment of a skinned model in the 3DI file (0x30 bytes).
struct EXPSKINSEG {
    int mat;                    // +0x00
    int tag;                    // +0x04, "Addr"
    short nidx;                 // +0x08
    short unknown0a;
    int strip;                  // +0x0c
    int base;                   // +0x10
    int range;                  // +0x14
    BYTE bones[23];             // +0x18
    BYTE nbones;                // +0x2f
};

struct EXPSEG28 {
    int d[10];
};

// A material in the 3DI file (0x98 bytes).
struct EXPMATREC {
    char name[16];              // +0x00
    int flags;                  // +0x10
    short animtime;             // +0x14, 1/100
    BYTE animframes;            // +0x16
    BYTE animseq;               // +0x17
    int unknown18;
    BYTE colors[4][3];          // +0x1c
    BYTE textures[3];           // +0x28
    BYTE alphatex;              // +0x2b
    int reflect;                // +0x2c, 0xRRGGBB
    BYTE reflecttype;           // +0x30
    BYTE reflectalpha;          // +0x31
    BYTE shader;                // +0x32
    BYTE unknown33[5];
    BYTE colortype;             // +0x38
    BYTE alphatype;             // +0x39
    BYTE transparency;          // +0x3a
    BYTE alphatest;             // +0x3b
    BYTE blending;              // +0x3c
    BYTE secondpass;            // +0x3d
    BYTE unknown3e[2];
    float uoffset;              // +0x40
    float voffset;              // +0x44
    float utiling;              // +0x48
    float vtiling;              // +0x4c
    WAVE mapu;                  // +0x50
    WAVE mapv;                  // +0x58
    COLORWAVE rgb;              // +0x60
    WAVE alpha;                 // +0x6c
    char unknown74[0x98 - 0x74];
};

// The animation of a part in the 3DI file (0x5c bytes).
struct EXPPARTANIM {
    int flags;                  // +0x00
    BYTE parent;                // +0x04
    BYTE transformas;           // +0x05
    short unknown06;
    int matrix;                 // +0x08
    WAVE yaw;                   // +0x0c, or the three rates
    WAVE pitch;                 // +0x14
    WAVE roll;                  // +0x1c
    WAVE scale;                 // +0x24, or scalex
    WAVE scaley;                // +0x2c
    WAVE scalez;                // +0x34
    char unknown3c[0x5c - 0x3c];
};

#define TAG_ADDR 0x72646441     // "Addr"

// 0x446d90: writes the objects of the model m (the level of detail lod)
// to f: the header, the attachment points, the objects, the levels of
// detail and the segments of the objects, the materials, the part
// animations, the groups and the projectors.
int WriteExpObjects(MODEL *m, FILE *f, int lod)
{
    EXPOBJHDR hdr;
    EXPOBJREC o;
    EXPLODREC lr;
    EXPSKINSEG ss;
    EXPMATREC mr;
    EXPPARTANIM pa;
    VEC3 ap;
    int skinhdr[7];
    OEDPOINT *c, *p;
    OEDOBJECT *ob;
    MATERIAL *mat;
    PARTANIM *a;
    EXPSEGREF *ref;
    EXPSEG *seg;
    float xmin, xmax, ymin, ymax, zmin, zmax;
    float cx, cy, cz, dx, dy, dz, r, rmax, frac;
    int partanim, nlods, total, size;
    int i, j, k;
    DWORD rf;

    partanim = m->partanimenable;
    if (g_ExpSkinned) {
        nlods = 1;
    } else {
        nlods = m->pmenable ? 16 : 1;
        InitExpSegs(m, nlods);
        total = 0;
        for (i = 0; i < m->nobjects; i++)
            total += m->objects[i].npolys;
        frac = (float)m->pmpolythresh / (float)total;
        for (i = 0; i < m->nobjects; i++)
            BuildExpSegs(m, i, nlods, frac);
    }
    CollectExpGroups(m);
    CopyExpGroupSegs(m);
    CollectExpProjectors(m);

    // the header
    memset(&hdr, 0, sizeof(hdr));
    hdr.nobjects = m->nobjects;
    if (!g_ExpSkinned) {
        size = 0;
        for (i = 0; i < hdr.nobjects; i++) {
            size += 0x48;
            for (j = 0; j < nlods; j++) {
                ref = &g_ExpObjSegs[i].refs[j];
                size += 0x20;
                for (k = 0; k < ref->nsegs; k++)
                    size += 0x28 + (unsigned short)ref->segs[k].nidx * 2;
            }
        }
    } else {
        size = hdr.nobjects * 0x48 + 0x3c;
        for (j = 0; j < nlods; j++) {
            ref = &g_ExpLodObjSegs[lod]->refs[j];
            for (k = 0; k < ref->nsegs; k++)
                size += 0x30 + (unsigned short)ref->segs[k].nidx * 2;
        }
    }
    hdr.nmats = m->nmats;
    hdr.nattach = m->nattach;
    hdr.size = size + hdr.nmats * sizeof(EXPMATREC) + hdr.nattach * 0xc;
    if (partanim)
        hdr.size += hdr.nobjects * sizeof(EXPPARTANIM);
    if (g_NumExpGroups) {
        hdr.size += g_NumExpGroups * 0x58;
        for (i = 0; i < g_NumExpGroups; i++)
            hdr.size += ((EXPSEG *)g_ExpGroups[i].seg)->nidx * 2;
    }
    if (g_NumExpProj)
        hdr.size += g_NumExpProj * sizeof(EXPPROJ);
    for (k = 0; k < 12; k++) {
        for (i = 0; i < hdr.nmats; i++) {
            if (m->mats[i].animseq == k && m->mats[i].animframes) {
                hdr.animframes[k] = (short)m->mats[i].animframes;
                hdr.animtime[k] = (short)m->mats[i].animtime;
            }
        }
    }
    hdr.flags = 0;
    if (g_ExpSkinned)
        hdr.flags = 1;
    if (partanim)
        hdr.flags |= 2;
    hdr.ngroups = g_NumExpGroups;
    hdr.nproj = g_NumExpProj;
    fwrite(&hdr, sizeof(hdr), 1, f);

    // the attachment points
    for (i = 0; i < m->nattach; i++) {
        ap.x = m->attach[i].pos.x;
        ap.y = m->attach[i].pos.y;
        ap.z = m->attach[i].pos.z;
        fwrite(&ap, 0xc, 1, f);
    }

    // the objects
    for (i = 0; i < m->nobjects; i++) {
        ob = &m->objects[i];
        memset(&o, 0, sizeof(o));
        o.nlods = nlods;
        o.parent = ob->parent;
        c = &m->centers[i];
        p = &m->centers[ob->parent];
        o.pos.x = -c->pos.y;
        o.pos.y = c->pos.z;
        o.pos.z = c->pos.x;
        // the components of c and p do not agree (retail)
        o.offset.x = -(c->pos.x - p->pos.y);
        o.offset.y = c->pos.y - p->pos.z;
        o.offset.z = c->pos.z - p->pos.x;
        xmin = ymin = zmin = 10000.0f;
        xmax = ymax = zmax = -10000.0f;
        for (j = 0; j < ob->nverts; j++) {
            if (xmin > ob->verts[j].pos.x)
                xmin = ob->verts[j].pos.x;
            if (xmax < ob->verts[j].pos.x)
                xmax = ob->verts[j].pos.x;
            if (ymin > ob->verts[j].pos.y)
                ymin = ob->verts[j].pos.y;
            if (ymax < ob->verts[j].pos.y)
                ymax = ob->verts[j].pos.y;
            if (zmin > ob->verts[j].pos.z)
                zmin = ob->verts[j].pos.z;
            if (zmax < ob->verts[j].pos.z)
                zmax = ob->verts[j].pos.z;
        }
        rmax = 0;
        cx = (xmax + xmin) * 0.5f;
        cy = (ymax + ymin) * 0.5f;
        cz = (zmax + zmin) * 0.5f;
        for (j = 0; j < m->objects[i].nverts; j++) {
            dx = m->objects[i].verts[j].pos.x - cx;
            dy = m->objects[i].verts[j].pos.y - cy;
            dz = m->objects[i].verts[j].pos.z - cz;
            r = (float)sqrt(dz * dz + dy * dy + dx * dx);
            if (r > rmax)
                rmax = r;
        }
        o.center.x = -cy;
        o.center.y = cz;
        o.center.z = cx;
        o.radius = (int)(rmax * 65536.0f);
        fwrite(&o, sizeof(o), 1, f);
    }

    // the levels of detail and the segments: first the opaque segments,
    // then those that are blended
    if (g_ExpSkinned) {
        memset(skinhdr, 0, sizeof(skinhdr));
        skinhdr[1] = nlods;
        fwrite(skinhdr, 0x1c, 1, f);
        ref = g_ExpLodObjSegs[lod]->refs;
        memset(&lr, 0, sizeof(lr));
        lr.nopaque = ref->nopaque;
        lr.nblend = ref->nblend;
        fwrite(&lr, sizeof(lr), 1, f);
        memset(&ss, 0, sizeof(ss));
        for (k = 0; k < ref->nsegs; k++) {
            if (ref->segs[k].blend)
                continue;
            ss.mat = ref->segs[k].unknown00;
            ss.tag = TAG_ADDR;
            ss.nidx = ref->segs[k].nidx;
            ss.unknown0a = ref->segs[k].unknown0a;
            ss.strip = ref->segs[k].strip;
            ss.base = ref->segs[k].base;
            ss.range = ref->segs[k].range;
            ss.nbones = (BYTE)ref->segs[k].nbones;
            for (j = 0; j < ref->segs[k].nbones; j++)
                ss.bones[j] = (BYTE)ref->segs[k].bones[j];
            fwrite(&ss, sizeof(ss), 1, f);
            fwrite(ref->segs[k].buf, (unsigned short)ref->segs[k].nidx * 2, 1, f);
        }
        for (k = 0; k < ref->nsegs; k++) {
            if (ref->segs[k].blend != 1)
                continue;
            ss.mat = ref->segs[k].unknown00;
            ss.tag = TAG_ADDR;
            ss.nidx = ref->segs[k].nidx;
            ss.unknown0a = ref->segs[k].unknown0a;
            ss.strip = ref->segs[k].strip;
            ss.base = ref->segs[k].base;
            ss.range = ref->segs[k].range;
            ss.nbones = (BYTE)ref->segs[k].nbones;
            for (j = 0; j < ref->segs[k].nbones; j++)
                ss.bones[j] = (BYTE)ref->segs[k].bones[j];
            fwrite(&ss, sizeof(ss), 1, f);
            fwrite(ref->segs[k].buf, (unsigned short)ref->segs[k].nidx * 2, 1, f);
        }
    } else {
        for (i = 0; i < m->nobjects; i++) {
            for (j = 0; j < nlods; j++) {
                ref = &g_ExpObjSegs[i].refs[j];
                memset(&lr, 0, sizeof(lr));
                lr.nopaque = ref->nopaque;
                lr.nblend = ref->nblend;
                fwrite(&lr, sizeof(lr), 1, f);
            }
        }
        for (i = 0; i < m->nobjects; i++) {
            for (j = 0; j < nlods; j++) {
                ref = &g_ExpObjSegs[i].refs[j];
                for (k = 0; k < ref->nsegs; k++) {
                    seg = &ref->segs[k];
                    if (seg->blend)
                        continue;
                    *(EXPSEG28 *)&ss = *(EXPSEG28 *)seg;
                    ss.tag = TAG_ADDR;
                    fwrite(&ss, 0x28, 1, f);
                    fwrite(seg->buf, (unsigned short)seg->nidx * 2, 1, f);
                }
                for (k = 0; k < ref->nsegs; k++) {
                    seg = &ref->segs[k];
                    if (seg->blend != 1)
                        continue;
                    *(EXPSEG28 *)&ss = *(EXPSEG28 *)seg;
                    ss.tag = TAG_ADDR;
                    fwrite(&ss, 0x28, 1, f);
                    fwrite(seg->buf, (unsigned short)seg->nidx * 2, 1, f);
                }
            }
        }
    }

    // the materials
    for (i = 0; i < m->nmats; i++) {
        mat = &m->mats[i];
        memset(&mr, 0, sizeof(mr));
        strncpy(mr.name, mat->name, 15);
        rf = mat->render;
        mr.name[15] = 0;
        mr.flags = 0;
        if (rf & MR_2SIDED)
            mr.flags = 1;
        if (rf & MR_ALPHATEST) {
            if (rf & MR_ALPHAINVERT)
                mr.flags |= 4;
            else
                mr.flags |= 2;
        }
        if (rf & MR_UVCLAMP)
            mr.flags |= 8;
        if (rf & 0x100)
            mr.flags |= 0x10;
        if (rf & MR_NOGAMEDIFFUSE)
            mr.flags |= 0x100;
        if (rf & MR_NOTREFLECTABLE)
            mr.flags |= 0x40000;
        if (rf & MR_LESSFOG)
            mr.flags |= 0x100000;
        if (mat->shader)
            mr.flags |= 0x200;
        if (mat->mapu.style || mat->mapv.style)
            mr.flags |= 0x20;
        if (mat->rgbgen.style)
            mr.flags |= 0x40;
        if (mat->alphagen.style)
            mr.flags |= 0x80;
        if (mat->actionplane == 1)
            mr.flags |= 0x10000;
        if (mat->noreceive)
            mr.flags |= 0x20000;
        mr.colors[0][0] = mat->color[0];
        mr.colors[0][1] = mat->color[1];
        mr.colors[0][2] = mat->color[2];
        mr.colors[1][0] = mat->color[0];
        mr.colors[1][1] = mat->color[1];
        mr.colors[1][2] = mat->color[2];
        mr.colors[2][0] = mat->color[0];
        mr.colors[2][1] = mat->color[1];
        mr.colors[2][2] = mat->color[2];
        mr.colors[3][0] = mat->color[0];
        mr.colors[3][1] = mat->color[1];
        mr.colors[3][2] = mat->color[2];
        mr.textures[0] = (BYTE)mat->textures[0];
        mr.textures[1] = (BYTE)mat->textures[1];
        mr.textures[2] = (BYTE)mat->textures[2];
        mr.alphatex = (BYTE)mat->alphatex;
        mr.animtime = (short)(mat->animtime * 100);
        mr.animframes = (BYTE)mat->animframes;
        mr.animseq = (BYTE)mat->animseq;
        if (mat->animframes)
            mr.flags |= 0x10;
        if (mat->reflecttype) {
            mr.reflecttype = (BYTE)(((((mat->reflecttype >> 8) & 3) << 4) + ((mat->reflecttype >> 4) & 3) << 2)
                                    + (mat->reflecttype & 3));
            mr.reflect = ((mat->reflect[0] << 8) + mat->reflect[1] << 8) + mat->reflect[2];
            mr.reflectalpha = (BYTE)mat->reflectalpha;
        } else {
            mr.reflecttype = 0;
            mr.reflect = 0;
        }
        mr.colortype = (BYTE)mat->colortype;
        mr.shader = (BYTE)mat->shader;
        mr.alphatype = (BYTE)mat->alphatype;
        mr.transparency = (BYTE)mat->transparency;
        mr.alphatest = mat->alphatest;
        mr.blending = (BYTE)mat->blending;
        if ((mat->multitexture & MT_SECONDPASS) || (mat[1].multitexture & MT_SECONDPASS))
            mr.secondpass = 1;
        mr.uoffset = mat->uoffset;
        mr.voffset = mat->voffset;
        mr.utiling = mat->utiling;
        mr.vtiling = mat->vtiling;
        mr.mapu.style = (BYTE)mat->mapu.style;
        if (mr.mapu.style > 0x70)
            mr.mapu.phase = (BYTE)FindExpReg(mat->mapu.ctrlreg);
        else
            mr.mapu.phase = (BYTE)(int)(mat->mapu.phase * 256.0f);
        mr.mapu.rate = (short)(int)(mat->mapu.rate * 256.0f);
        mr.mapu.start = (short)(int)(mat->mapu.start * 256.0f);
        mr.mapu.end = (short)(int)(mat->mapu.end * 256.0f);
        mr.mapv.style = (BYTE)mat->mapv.style;
        if (mr.mapv.style > 0x70)
            mr.mapv.phase = (BYTE)FindExpReg(mat->mapv.ctrlreg);
        else
            mr.mapv.phase = (BYTE)(int)(mat->mapv.phase * 256.0f);
        mr.mapv.rate = (short)(int)(mat->mapv.rate * 256.0f);
        mr.mapv.start = (short)(int)(mat->mapv.start * 256.0f);
        mr.mapv.end = (short)(int)(mat->mapv.end * 256.0f);
        mr.rgb.style = (BYTE)mat->rgbgen.style;
        if (mr.rgb.style > 0x70)
            mr.rgb.phase = (BYTE)FindExpReg(mat->rgbgen.ctrlreg);
        else
            mr.rgb.phase = (BYTE)(int)(mat->rgbgen.phase * 256.0f);
        mr.rgb.rate = (short)(int)(mat->rgbgen.rate * 256.0f);
        mr.rgb.start = RGB24(mat->rgbgen.start);
        mr.rgb.end = RGB24(mat->rgbgen.end);
        // the index of the control register is lost: the phase replaces
        // it (retail)
        mr.alpha.style = (BYTE)mat->alphagen.style;
        if (mr.alpha.style > 0x70)
            mr.alpha.phase = (BYTE)FindExpReg(mat->alphagen.ctrlreg);
        mr.alpha.rate = (short)(int)(mat->alphagen.rate * 256.0f);
        mr.alpha.start = (short)(int)mat->alphagen.start;
        mr.alpha.end = (short)(int)mat->alphagen.end;
        mr.alpha.phase = (BYTE)(int)(mat->alphagen.phase * 256.0f);
        fwrite(&mr, sizeof(mr), 1, f);
    }

    // the part animations
    if (partanim) {
        for (i = 0; i < m->nobjects; i++) {
            a = &m->partanims[i];
            memset(&pa, 0, sizeof(pa));
            pa.parent = (BYTE)m->objects[i].parent;
            pa.transformas = (BYTE)a->transformas;
            pa.matrix = FindExpMatrix(m->centers[i].axis);
            if (a->rotatetype) {
                pa.flags |= 1;
                if (a->rotatetype == 1) {
                    pa.flags |= 2;
                    ((float *)&pa.yaw)[0] = a->yawrate;
                    ((float *)&pa.yaw)[1] = a->pitchrate;
                    ((float *)&pa.yaw)[2] = a->rollrate;
                } else if (a->rotatetype == 2) {
                    pa.flags |= 4;
                    pa.yaw.style = (BYTE)a->yaw.style;
                    pa.yaw.rate = (short)(int)(a->yaw.rate * 256.0f);
                    pa.yaw.start = (short)(int)(a->yaw.start * 16384.0f / 360.0f);
                    pa.yaw.end = (short)(int)(a->yaw.end * 16384.0f / 360.0f);
                    if (pa.yaw.style > 0x70)
                        pa.yaw.phase = (BYTE)FindExpReg(a->yaw.ctrlreg);
                    else
                        pa.yaw.phase = (BYTE)(int)(a->yaw.phase * 256.0f);
                    pa.pitch.style = (BYTE)a->pitch.style;
                    pa.pitch.rate = (short)(int)(a->pitch.rate * 256.0f);
                    pa.pitch.start = (short)(int)(a->pitch.start * 16384.0f / 360.0f);
                    pa.pitch.end = (short)(int)(a->pitch.end * 16384.0f / 360.0f);
                    if (pa.pitch.style > 0x70)
                        pa.pitch.phase = (BYTE)FindExpReg(a->pitch.ctrlreg);
                    else
                        pa.pitch.phase = (BYTE)(int)(a->pitch.phase * 256.0f);
                    pa.roll.style = (BYTE)a->roll.style;
                    pa.roll.rate = (short)(int)(a->roll.rate * 256.0f);
                    pa.roll.start = (short)(int)(a->roll.start * 16384.0f / 360.0f);
                    pa.roll.end = (short)(int)(a->roll.end * 16384.0f / 360.0f);
                    if (pa.roll.style > 0x70)
                        pa.roll.phase = (BYTE)FindExpReg(a->roll.ctrlreg);
                    else
                        pa.roll.phase = (BYTE)(int)(a->roll.phase * 256.0f);
                    if (a->reverserotate)
                        pa.flags |= 8;
                } else if (a->rotatetype == 3) {
                    pa.flags |= 0x100;
                } else if (a->rotatetype == 4) {
                    pa.flags |= 0x200;
                }
            }
            if (a->scaletype) {
                pa.flags |= 1;
                if (a->scaletype == 1) {
                    pa.flags |= 0x10;
                    pa.scale.style = (BYTE)a->scale.style;
                    pa.scale.rate = (short)(int)(a->scale.rate * 256.0f);
                    pa.scale.start = (short)(int)(a->scale.start * 256.0f);
                    pa.scale.end = (short)(int)(a->scale.end * 256.0f);
                    pa.scale.phase = (BYTE)(int)(a->scale.phase * 256.0f);
                } else if (a->scaletype == 2) {
                    pa.flags |= 0x20;
                    pa.scale.style = (BYTE)a->scalex.style;
                    pa.scale.rate = (short)(int)(a->scalex.rate * 256.0f);
                    pa.scale.start = (short)(int)(a->scalex.start * 256.0f);
                    pa.scale.end = (short)(int)(a->scalex.end * 256.0f);
                    if (pa.scale.style > 0x70)
                        pa.scale.phase = (BYTE)FindExpReg(a->scalex.ctrlreg);
                    else
                        pa.scale.phase = (BYTE)(int)(a->scalex.phase * 256.0f);
                    pa.scaley.style = (BYTE)a->scaley.style;
                    pa.scaley.rate = (short)(int)(a->scaley.rate * 256.0f);
                    pa.scaley.start = (short)(int)(a->scaley.start * 256.0f);
                    pa.scaley.end = (short)(int)(a->scaley.end * 256.0f);
                    if (pa.scaley.style > 0x70)
                        pa.scaley.phase = (BYTE)FindExpReg(a->scaley.ctrlreg);
                    else
                        pa.scaley.phase = (BYTE)(int)(a->scaley.phase * 256.0f);
                    pa.scalez.style = (BYTE)a->scalez.style;
                    pa.scalez.rate = (short)(int)(a->scalez.rate * 256.0f);
                    pa.scalez.start = (short)(int)(a->scalez.start * 256.0f);
                    pa.scalez.end = (short)(int)(a->scalez.end * 256.0f);
                    if (pa.scalez.style > 0x70)
                        pa.scalez.phase = (BYTE)FindExpReg(a->scalez.ctrlreg);
                    else
                        pa.scalez.phase = (BYTE)(int)(a->scalez.phase * 256.0f);
                }
            }
            fwrite(&pa, sizeof(pa), 1, f);
        }
    }

    // the groups and the projectors
    if (g_NumExpGroups) {
        for (i = 0; i < g_NumExpGroups; i++) {
            fwrite(&g_ExpGroups[i], 0x58, 1, f);
            fwrite(((EXPSEG *)g_ExpGroups[i].seg)->buf, ((EXPSEG *)g_ExpGroups[i].seg)->nidx * 2, 1, f);
        }
    }
    if (g_NumExpProj) {
        for (i = 0; i < g_NumExpProj; i++)
            fwrite(&g_ExpProj[i], sizeof(EXPPROJ), 1, f);
    }
    if (!g_ExpSkinned)
        FreeExpSegs();
    return 1;
}

// The 3DI file: the objects, the textures, the presets.

extern "C" {
void InitPicture(void *pic);                            // 0x416700 (dxt.cpp)
void FreePicture(void *pic);                            // 0x414b80 (dxt.cpp)
}

// 0x4482d0: as FindExpTexture, for a .pcx texture with a .pcx alpha
// texture; it does not look for the names in the list.
int AddExpTexAlpha(char *name, char *alpha, int flags)
{
    char pic[0x34];
    char file[0x74];
    char apic[0x30];

    InitPicture(pic);
    InitPicture(apic);
    strcpy(file, name);
    _strupr(file);
    if (strstr(file, ".TGA"))
        return AddExpTga(name, alpha, flags);
    if (!strchr(file, '.'))
        SetExtension(file, "pcx");
    sprintf(g_ExpPath, "%s\\%s", g_EdTexturePath, file);
    if (LoadPcx8(pic, g_ExpPath))
        return 255;
    strcpy(file, alpha);
    if (!strchr(file, '.'))
        SetExtension(file, "pcx");
    sprintf(g_ExpPath, "%s\\%s", g_EdTexturePath, file);
    if (LoadPcx8(apic, g_ExpPath)) {
        FreePicture(pic);
        return 255;
    }
    g_ExpTex[g_NumExpTex].size = ((IMAGEFILE *)pic)->height * ((IMAGEFILE *)pic)->width;
    g_ExpTex[g_NumExpTex].width = ((IMAGEFILE *)pic)->width;
    g_ExpTex[g_NumExpTex].height = ((IMAGEFILE *)pic)->height;
    g_ExpTex[g_NumExpTex].flags = flags;
    strcpy(g_ExpTex[g_NumExpTex].tga, name);
    strcpy(g_ExpTex[g_NumExpTex].pcx, alpha);
    FreePicture(pic);
    FreePicture(apic);
    g_NumExpTex++;
    return g_NumExpTex - 1;
}

// 0x4484e0: the textures of the materials of the model m. The material of
// a second pass (multitexture_flags 2) takes the color type of the
// material before it; a material with neither flag keeps the flags of the
// material before it (as retail).
void CollectExpTextures(MODEL *m)
{
    MATERIAL *mat, *src;
    int flags = 0;
    int color, alpha;
    int i, t;

    for (i = 0; i < m->nmats; i++) {
        mat = &m->mats[i];
        if (mat->multitexture & 1) {
            flags = 0x200;
            src = mat;
        } else if (mat->multitexture & 2) {
            flags = 0x400;
            src = mat - 1;
        } else {
            src = mat;
        }
        color = src->colortype == 2;
        alpha = mat->alphapcx != 0;
        if (color) {
            if (alpha)
                t = AddExpTexAlpha(mat->texture, mat->alphatexture, flags | 0x107);
            else
                t = FindExpTexture(mat->texture, flags | 7);
            mat->textures[0] = t;
            mat->textures[1] = t;
            mat->textures[2] = t;
        } else if (alpha) {
            mat->alphatex = FindExpTexture(mat->alphatexture, flags | 0x18);
        }
    }
}

// A texture in the 3DI file (0x3c bytes).
struct EXPTEXREC {
    char name[16];              // +0x00
    char alpha[16];             // +0x10
    int unknown20;
    short index;                // +0x24
    short flags;                // +0x26
    short width;                // +0x28
    short height;               // +0x2a
    char unknown2c[0x3c - 0x2c];
};

// 0x4485b0: the textures of the four levels of detail, written to f.
void WriteExpTextures(FILE *f, MODEL *h, MODEL *m, MODEL *l, MODEL *t)
{
    EXPTEXREC r;
    char name[0x70];
    int i;

    memset(g_ExpTex, 0, 0x100 * sizeof(EXPTEX));
    g_NumExpTex = 0;
    CollectExpTextures(h);
    if (m->nobjects)
        CollectExpTextures(m);
    if (l->nobjects)
        CollectExpTextures(l);
    if (t->nobjects)
        CollectExpTextures(t);
    fwrite(&g_NumExpTex, 4, 1, f);
    for (i = 0; i < g_NumExpTex; i++) {
        memset(&r, 0, sizeof(r));
        if (g_ExpTex[i].flags & 0x100)
            strcpy(name, g_ExpTex[i].tga);
        else
            strcpy(name, g_ExpTex[i].name);
        if (strlen(name) > 15)
            name[15] = 0;
        strcpy(r.name, name);
        strcpy(name, g_ExpTex[i].pcx);
        if (strlen(name) > 15)
            name[15] = 0;
        strcpy(r.alpha, name);
        r.flags = (short)g_ExpTex[i].flags;
        r.width = g_ExpTex[i].width;
        r.index = (short)i;
        r.height = g_ExpTex[i].height;
        fwrite(&r, sizeof(r), 1, f);
    }
    for (i = 0; i < g_NumExpTex; i++)
        FreePicture(&g_ExpTex[i]);
}

// 0x448770: adds the vertices of the triangles of the object obj of the
// model m to the first pool, in the order of the materials.
int AddExpObjVerts(MODEL *m, int obj)
{
    EXPVERT ev[3];
    int mat, i;

    if (obj >= m->nobjects)
        return 1;
    SmoothExpCorners(m, obj);
    for (mat = 0; mat < m->nmats; mat++) {
        if (m->mats[mat].render & MR_DONTDRAW)
            continue;
        for (i = 0; i < m->objects[obj].npolys; i++) {
            if (m->objects[obj].polys[i].mat != mat)
                continue;
            if (g_ExpSkinned) {
                MakeExpSkinVert(&ev[0], m, obj, i, 0);
                MakeExpSkinVert(&ev[1], m, obj, i, 1);
                MakeExpSkinVert(&ev[2], m, obj, i, 2);
            } else {
                MakeExpVert(&ev[0], m, obj, i, 0);
                MakeExpVert(&ev[1], m, obj, i, 1);
                MakeExpVert(&ev[2], m, obj, i, 2);
            }
            AddExpVert(&ev[0]);
            AddExpVert(&ev[1]);
            AddExpVert(&ev[2]);
        }
    }
    return 1;
}

// The header of the 3DI file (0xec bytes).
struct EXPHDR {
    char magic[4];              // +0x00, "GPM" (or "GPP": skinned), 2
    int version;                // +0x04, 0x103
    char name[16];              // +0x08
    int flags;                  // +0x18, 1: lights, 2: shaders, 4: parts
    int nlods;                  // +0x1c
    int threshold[4];           // +0x20, 16.16
    int unknown30[4];
    int renderfunc[4];          // +0x40
    int unknown50[4];
    int radius;                 // +0x60, 16.16
    int radius2d;               // +0x64
    int height;                 // +0x68
    int unknown6c[7];
    int nverts;                 // +0x88
    int unknown8c[9];
    int nups;                   // +0xb0
    int unknownb4[2];
    int nregs;                  // +0xbc
    int unknownc0;
    int nmatrices;              // +0xc4
    int unknownc8[2];
    int nparts;                 // +0xd0
    int unknownd4[6];
};

// A vertex of a skinned model in the 3DI file (0x3c bytes).
struct EXPSKINVERT {
    VEC3 pos;                   // +0x00
    float weight[3];            // +0x0c
    BYTE bone[4];               // +0x18
    VEC3 n;                     // +0x1c
    int color;                  // +0x28
    float u, v, u2, v2;         // +0x2c
};

#define RENDERFUNC(m) ((((m)->renderfunc[0] * 256 + (m)->renderfunc[1]) * 256 + (m)->renderfunc[2]) * 256 + (m)->renderfunc[3])

char g_ExpStatus[0x400];                                // 0x214bf60
BOOL CALLBACK StatusDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam); // 0x402520
int WriteExpObjects(MODEL *m, FILE *f, int lod);       // 0x446d90

// 0x4488f0: writes the model (the levels of detail h, m, l and t) to the
// 3DI file file. shift is the number of bits of the fraction of the
// fixed point numbers.
BOOL Export3di(char *file, MODEL *h, MODEL *m, MODEL *l, MODEL *t, int shift)
{
    EXPHDR hdr;
    EXPSKINVERT sv;
    int th[4];
    HWND hDlg;
    FILE *f;
    EXPVERT *v;
    float scale;
    int nlods, skin, shader, n, i, j;
    BYTE b;

    hDlg = CreateDialogParamA(g_hInstance, "StatusDialog", g_hFrameWnd, StatusDlgProc, 0);
    sprintf(g_ExpStatus, "Exporting '%s'", file);
    SetDlgItemTextA(hDlg, 0xe74, g_ExpStatus);
    memset(&hdr, 0, sizeof(hdr));
    f = fopen(file, "wb");
    if (!f || !h->nobjects) {
        DestroyWindow(hDlg);
        return FALSE;
    }
    nlods = 1;
    if (m->nobjects) {
        nlods = 2;
        if (l->nobjects) {
            nlods = 3;
            if (t->nobjects)
                nlods = 4;
        }
    }
    ClearExpRegs();
    if (nlods > 3)
        CollectExpRegs(t);
    if (nlods > 2)
        CollectExpRegs(l);
    if (nlods > 1)
        CollectExpRegs(m);
    if (nlods)
        CollectExpRegs(h);
    InitExpMatrices();
    if (nlods > 3)
        CollectExpMatrices(t);
    if (nlods > 2)
        CollectExpMatrices(l);
    if (nlods > 1)
        CollectExpMatrices(m);
    if (nlods)
        CollectExpMatrices(h);
    // the name of the model: the name of the file, without its folder and
    // its extension
    for (i = strlen(file); i > 0 && file[i - 1] != '\\'; i--)
        ;
    for (j = i; j < i + 15; j++) {
        if (!file[j] || file[j] == '.') {
            hdr.name[j - i] = 0;
            break;
        }
        hdr.name[j - i] = file[j];
    }
    skin = 0;
    g_ExpSkinned = 0;
    hdr.name[15] = 0;
    if (h->nobjects && (h->attributes & 4))
        g_ExpSkinned = skin = 1;
    if (m->nobjects && (m->attributes & 4))
        g_ExpSkinned = ++skin;
    if (l->nobjects && (l->attributes & 4))
        g_ExpSkinned = ++skin;
    if (t->nobjects && (t->attributes & 4))
        g_ExpSkinned = ++skin;
    if (skin) {
        if (skin != nlods) {
            DestroyWindow(hDlg);
            return FALSE;
        }
        hdr.magic[1] = 'P';
        hdr.magic[2] = 'P';
    } else {
        hdr.magic[1] = 'P';
        hdr.magic[2] = 'M';
    }
    hdr.magic[0] = 'G';
    hdr.magic[3] = 2;
    hdr.version = 0x103;
    hdr.nlods = nlods;
    CalcModelBounds(h);
    scale = (float)(1 << shift);
    hdr.radius = (int)(scale * h->radius);
    hdr.radius2d = (int)(scale * h->radius2d);
    hdr.height = (int)(scale * h->height);
    hdr.threshold[0] = (int)(h->threshold * 65536.0f);
    hdr.renderfunc[0] = RENDERFUNC(h);
    if (m->name[0])
        hdr.threshold[1] = (int)(m->threshold * 65536.0f);
    else
        hdr.threshold[1] = hdr.threshold[0] / 2;
    hdr.renderfunc[1] = RENDERFUNC(m);
    if (l->name[0])
        hdr.threshold[2] = (int)(l->threshold * 65536.0f);
    else
        hdr.threshold[2] = (int)(m->threshold * 65536.0f) / 2;
    hdr.renderfunc[2] = RENDERFUNC(l);
    if (t->name[0])
        hdr.threshold[3] = (int)(t->threshold * 65536.0f);
    else
        hdr.threshold[3] = (int)(l->threshold * 65536.0f) / 2;
    hdr.renderfunc[3] = RENDERFUNC(t);
    hdr.nups = h->nups;
    sprintf(g_ExpStatus, "Exporting '%s'\r\nProcessing vertices...", file);
    SetDlgItemTextA(hDlg, 0xe74, g_ExpStatus);
    ResetExpVerts();
    n = h->nobjects;
    if (m->nobjects > n)
        n = m->nobjects;
    if (l->nobjects > n)
        n = l->nobjects;
    if (t->nobjects > n)
        n = t->nobjects;
    for (i = 0; i < n; i++) {
        if (nlods > 3)
            AddExpObjVerts(t, i);
        if (nlods > 2)
            AddExpObjVerts(l, i);
        if (nlods > 1)
            AddExpObjVerts(m, i);
        if (nlods)
            AddExpObjVerts(h, i);
    }
    if (g_ExpSkinned) {
        ClearExpSegs();
        if (nlods)
            BuildExpSkinSegs(h, 0);
        if (nlods > 1)
            BuildExpSkinSegs(m, 1);
        if (nlods > 2)
            BuildExpSkinSegs(l, 2);
        if (nlods > 3)
            BuildExpSkinSegs(t, 3);
        SwapExpVerts();
        hdr.nverts = g_ExpVertBufM;
    } else {
        hdr.nverts = g_NumExpVerts;
    }
    if (h->ambient.style || h->direct.style || h->nlights)
        hdr.flags |= 1;
    if (nlods)
        shader = HasShaderMats(h);
    if (nlods > 1)
        shader |= HasShaderMats(m);
    if (nlods > 2)
        shader |= HasShaderMats(l);
    if (nlods > 3)
        shader |= HasShaderMats(t);
    if (shader)
        hdr.flags |= 2;
    hdr.nparts = CountExpParts(h);
    if (hdr.nparts)
        hdr.flags |= 4;
    hdr.nregs = g_NumExpRegs;
    hdr.nmatrices = g_NumExpMatrices;
    fwrite(&hdr, sizeof(hdr), 1, f);
    WriteExpUps(f, h, shift);
    WriteExpTextures(f, h, m, l, t);
    sprintf(g_ExpStatus, "Exporting '%s'\r\nCalculating collision data...", file);
    SetDlgItemTextA(hDlg, 0xe74, g_ExpStatus);
    if (h->polycollision)
        ExpCollision(h, f, shift, h);
    else if (m->polycollision)
        ExpCollision(m, f, shift, h);
    else if (l->polycollision)
        ExpCollision(l, f, shift, h);
    else if (t->polycollision)
        ExpCollision(t, f, shift, h);
    else
        ExpCollision(h, f, shift, h);
    if (!g_ExpSkinned) {
        sprintf(g_ExpStatus, "Exporting '%s'\r\nSorting vertices...", file);
        SetDlgItemTextA(hDlg, 0xe74, g_ExpStatus);
        ResetExpVertMap();
        if (nlods > 3)
            MapExpSegVerts(t);
        if (nlods > 2)
            MapExpSegVerts(l);
        if (nlods > 1)
            MapExpSegVerts(m);
        if (nlods)
            MapExpSegVerts(h);
        SortSegmentedVertsFinish();
    }
    if (g_ExpSkinned) {
        for (i = 0; i < g_ExpVertBufM; i++) {
            v = &((EXPVERT *)g_ExpVertBuf)[i];
            sv.pos = v->pos;
            sv.n = v->n;
            sv.color = v->color;
            sv.u = v->u;
            sv.v = v->v;
            sv.u2 = v->u2;
            sv.v2 = v->v2;
            sv.weight[0] = v->weight[0];
            sv.weight[1] = v->weight[1];
            sv.weight[2] = v->weight[2];
            sv.bone[0] = (BYTE)v->bone[0];
            sv.bone[1] = (BYTE)v->bone[1];
            sv.bone[2] = (BYTE)v->bone[2];
            sv.bone[3] = (BYTE)v->bone[3];
            // a bone of 255 (none) becomes the last bone that is set
            b = 0;
            if (sv.bone[0] != 0xff)
                b = sv.bone[0];
            if (sv.bone[1] != 0xff)
                b = sv.bone[1];
            if (sv.bone[2] != 0xff)
                b = sv.bone[2];
            if (sv.bone[3] != 0xff)
                b = sv.bone[3];
            if (sv.bone[0] == 0xff)
                sv.bone[0] = b;
            if (sv.bone[1] == 0xff)
                sv.bone[1] = b;
            if (sv.bone[2] == 0xff)
                sv.bone[2] = b;
            if (sv.bone[3] == 0xff)
                sv.bone[3] = b;
            fwrite(&sv, sizeof(sv), 1, f);
        }
    } else {
        for (i = 0; i < g_NumExpVerts; i++)
            fwrite(&g_ExpVerts[i], 0x2c, 1, f);
    }
    sprintf(g_ExpStatus, "Exporting '%s'\r\nCreating Strips...", file);
    SetDlgItemTextA(hDlg, 0xe74, g_ExpStatus);
    if (nlods)
        WriteExpObjects(h, f, 0);
    if (nlods > 1)
        WriteExpObjects(m, f, 1);
    if (nlods > 2)
        WriteExpObjects(l, f, 2);
    if (nlods > 3)
        WriteExpObjects(t, f, 3);
    if (g_NumExpRegs)
        WriteExpRegs(f);
    if (g_NumExpMatrices)
        WriteExpMatrices(f);
    if (hdr.flags & 1)
        WriteExpLights(h, f);
    if (hdr.flags & 2) {
        // the texture axes of the vertices, for the shaders
        th[0] = 0;
        th[1] = 0;
        th[2] = 0;
        th[3] = 0;
        if (g_ExpSkinned) {
            th[1] = g_ExpVertBufM * 0x18;
            fwrite(th, 0x10, 1, f);
            for (i = 0; i < g_ExpVertBufM; i++) {
                fwrite(&((EXPVERT *)g_ExpVertBuf)[i].uaxis, 0xc, 1, f);
                fwrite(&((EXPVERT *)g_ExpVertBuf)[i].vaxis, 0xc, 1, f);
            }
        } else {
            th[1] = g_NumExpVerts * 0x18;
            fwrite(th, 0x10, 1, f);
            for (i = 0; i < g_NumExpVerts; i++) {
                fwrite(&g_ExpVerts[i].uaxis, 0xc, 1, f);
                fwrite(&g_ExpVerts[i].vaxis, 0xc, 1, f);
            }
        }
    }
    if (hdr.flags & 4)
        WriteExpParts(h, f);
    fclose(f);
    DestroyWindow(hDlg);
    return TRUE;
}

// 0x449440: 1 when the object of the .ase file is a bone: its name starts
// with a digit, or it has a bone number.
int IsAseBone(ASEOBJ *o)
{
    if ((o->name[0] < '0' || o->name[0] > '9') && o->bone < 0)
        return 0;
    return 1;
}

void ProgPump(void);                                    // 0x41fa00 (oedmodel.cpp)
void ProgOpen(void);                                    // 0x41fa10
void ProgText(const char *s);                           // 0x41fa20
void ProgClose(void);                                   // 0x41fa40
BOOL ProgIsOpen(void);                                  // 0x41fa50
void PartClear(OEDPART *p);                             // 0x4200a0
void ObjectClear(OEDOBJECT *o);                         // 0x4200b0
struct HULL;
BOOL HullIsConvex(HULL *h);                             // 0x420590
void ModelPolyFrames(MODEL *m);                         // 0x420860
void ModelMaterials(MODEL *m);                          // 0x421d40 (oedconv.cpp)
extern "C" {
void *fmem_AllocNamed(int size, int align, int unused, char *name); // 0x486bb0
}
extern int g_NumBoneBoxes;                              // 0x5b3138 (oedmodel.cpp)

// A vertex of a model with its four bones (OEDVERT).
typedef struct PHYSVERT {
    VEC3 pos;                   // +0x00
    int bone[4];                // +0x0c, -1: none
    float weight[4];            // +0x1c
    int bound;                  // +0x2c
} PHYSVERT;

char g_PhysText[256];                                   // 0x214c060
int g_PhysSubObjects[1000][1000];                       // 0x214c160, [0]: the count, then the .ase objects

#define UPPER(c) ((c) >= 'a' && (c) <= 'z' ? (c) - 0x20 : (c))

// 0x449460: AseToModel for a .ase scene with bones (Physique): an object
// for each bone ("nn..." objects follow the bones), an attach point and
// a center point at the place of each bone, the vertices with their four
// weights. "_01 Center" gives the center of the model.
void AsePhysiqueToModel(MODEL *m, ASESCENE *s, float scale)
{
    char num[4];
    char c0, c1;
    ASEOBJ *a;
    ASEOBJFACE *f;
    OEDOBJECT *o;
    OEDPOINT *pt;
    OEDPART *part;
    OEDPART tpart;
    OEDUP *up;
    OEDUP tup;
    OEDLIGHT *l;
    PHYSVERT *pv;
    VEC3 sum, v, n, v0, v1, v2, d3, center;
    float plane[4];
    float len, dist, r, r2, d;
    int *grp;
    int error;
    int delay;
    int voff, toff;
    int nplanes, last, found;
    int len2, idx;
    int maxbone, hascenter;
    int i, j, k;
    char *name;

    error = 0;
    delay = 200;
    maxbone = 0;
    hascenter = 0;
    if (!s)
        return;
    ProgOpen();
    ProgText("Converting to internal format...");
    ProgPump();
    memset(g_PhysSubObjects, 0, sizeof(g_PhysSubObjects));
    g_NumBoneBoxes = 0;
    for (i = 0; i < s->nobjects; i++) {
        if (s->objects[i].bone >= 0 && s->objects[i].bone > maxbone)
            maxbone = s->objects[i].bone;
    }

    // Count the objects, the parts and the up points.
    for (i = 0; i < s->nobjects; i++) {
        a = &s->objects[i];
        c0 = a->name[0];
        c1 = a->name[1];
        if (c0 >= 'a' && c0 <= 'z')
            c0 = c0 - 'a' + 'A';
        if (c1 >= 'a' && c1 <= 'z')
            c1 = c1 - 'a' + 'A';
        if (!((c0 < '0' || c0 > '9') && a->bone < 0)) {
            c1 = a->name[2];
            a->name[2] = 0;
            if (c0 >= '0' && c0 <= '9') {
                k = atoi(s->objects[i].name) + 1 + maxbone;
            } else {
                k = s->objects[i].bone + 1;
                s->objects[i].cverts = 0;
                s->objects[i].nverts = 0;
                s->objects[i].ncverts = 0;
                s->objects[i].nfaces = 0;
                s->objects[i].ncvfaces = 0;
                s->objects[i].ntverts = 0;
            }
            s->objects[i].name[2] = c1;
            grp = g_PhysSubObjects[k - 1];
            grp[0]++;
            g_PhysSubObjects[k - 1][grp[0]] = i;
            if (grp[0] >= 1000) {
                sprintf(g_PhysText, "ERROR!  Exceeded maximum MAX objects for subobject %ld!", k);
                error = 1;
            }
            if (k > m->nobjects)
                m->nobjects = k;
        } else {
            if (strchr("CBLDO", c0)) {
                if (c1 >= 'A' && c1 <= 'Z' && _strnicmp(s->objects[i].name, "Bip", 3)
                        && _strnicmp(s->objects[i].name, "BN", 2))
                    m->nparts++;
            } else if (c0 == 'U') {
                m->nups++;
            } else if (!_stricmp(s->objects[i].name, "_01 Center")) {
                center = s->objects[i].tm3;
                hascenter = 1;
            }
        }
    }
    for (i = 1; i - 1 < m->nobjects; i++) {
        if (!g_PhysSubObjects[i - 1][0]) {
            sprintf(g_PhysText, "SubObject %02ld:    ERROR!  No MAX object exists!", i);
            error = 1;
        } else {
            sprintf(g_PhysText, "SubObject %02ld:    %ld MAX objects", i, g_PhysSubObjects[i - 1][0]);
        }
        ProgText(g_PhysText);
        delay += 50;
    }
    m->nattach = m->nobjects;
    m->ncenters = m->nobjects;

    // The materials of the .ase file.
    m->nasemats = s->nmats;
    m->asemats = (ASEMAT *)fmem_AllocNamed(m->nasemats * sizeof(ASEMAT), 0x20, 0, "model, srcmat");
    memset(m->asemats, 0, m->nasemats * sizeof(ASEMAT));
    for (i = 0; i < m->nasemats; i++) {
        *(DWORD *)m->asemats[i].unknown00 = s->mats[i].mapflags;
        strcpy(m->asemats[i].name, s->mats[i].name);
        strcpy(m->asemats[i].bitmap, s->mats[i].bitmap[0]);
        strcpy(m->asemats[i].subname, s->mats[i].bitmap[1]);
        strcpy(m->asemats[i].alpha[0], s->mats[i].opacity[0]);
        strcpy(m->asemats[i].alpha[1], s->mats[i].opacity[1]);
        m->asemats[i].uoffset[0] = s->mats[i].uoffset[0];
        m->asemats[i].voffset[0] = s->mats[i].voffset[0];
        m->asemats[i].uoffset[1] = s->mats[i].uoffset[1];
        m->asemats[i].voffset[1] = s->mats[i].voffset[1];
        m->asemats[i].utiling[0] = s->mats[i].utiling[0];
        m->asemats[i].vtiling[0] = s->mats[i].vtiling[0];
        m->asemats[i].utiling[1] = s->mats[i].utiling[1];
        m->asemats[i].vtiling[1] = s->mats[i].vtiling[1];
        m->asemats[i].render = s->mats[i].flags;
    }
    m->objects = (OEDOBJECT *)fmem_AllocNamed(m->nobjects * sizeof(OEDOBJECT), 0x20, 0, "model, obj");
    m->parts = (OEDPART *)fmem_AllocNamed(m->nparts * sizeof(OEDPART), 0x20, 0, "model, bobj");
    m->attach = (OEDPOINT *)fmem_AllocNamed(m->nattach * sizeof(OEDPOINT), 0x20, 0, "model, tran");
    m->centers = (OEDPOINT *)fmem_AllocNamed(m->ncenters * sizeof(OEDPOINT), 0x20, 0, "model, cent");
    if (m->nups) {
        m->ups = (OEDUP *)fmem_AllocNamed(m->nups * sizeof(OEDUP), 0x20, 0, "model, userpt");
        memset(m->ups, 0, m->nups * sizeof(OEDUP));
    }
    for (i = 0; i < m->nobjects; i++)
        ObjectClear(&m->objects[i]);
    memset(m->attach, 0, m->nattach * sizeof(OEDPOINT));
    memset(m->centers, 0, m->ncenters * sizeof(OEDPOINT));
    for (i = 0; i < m->nparts; i++)
        PartClear(&m->parts[i]);

    // The objects: the .ase objects of each bone.
    for (i = 0; i < m->nobjects; i++) {
        o = &m->objects[i];
        grp = g_PhysSubObjects[i];
        o->nverts = 0;
        o->nuvs = 0;
        o->npolys = 0;
        o->nuvs2 = 0;
        for (j = 0; j < grp[0]; j++) {
            a = &s->objects[grp[j + 1]];
            o->nverts += a->nverts;
            o->nuvs += a->ntverts;
            o->npolys += a->nfaces;
            o->nuvs2 += a->ncvfaces;
            strcpy(o->name, a->name);
        }
        if (o->nuvs2)
            o->nuvs2 = o->npolys;
        o->verts = (OEDVERT *)fmem_AllocNamed(o->nverts * sizeof(OEDVERT), 0x10, 0, "model, vert");
        o->uvs = (float (*)[2])fmem_AllocNamed(o->nuvs * 8, 0x10, 0, "model, tvert");
        o->polys = (OEDPOLY *)fmem_AllocNamed(o->npolys * sizeof(OEDPOLY), 0x10, 0, "model, face");
        if (o->nuvs2)
            o->uvs2 = (DWORD (*)[3])fmem_AllocNamed(o->nuvs2 * 12, 0x10, 0, "model, facelight");
        else
            o->uvs2 = 0;
        memset(o->verts, 0, o->nverts * sizeof(OEDVERT));
        memset(o->uvs, 0, o->nuvs * 8);
        memset(o->polys, 0, o->npolys * sizeof(OEDPOLY));
        memset(o->uvs2, 0, o->nuvs2 * 12);
        o->nverts = 0;
        o->nuvs = 0;
        o->npolys = 0;
        o->nuvs2 = 0;
        voff = 0;
        toff = 0;
        for (j = 0; j < grp[0]; j++) {
            a = &s->objects[grp[j + 1]];
            for (k = 0; k < a->nverts; k++) {
                o->verts[o->nverts].pos.x = scale * a->verts[k].x;
                o->verts[o->nverts].pos.y = scale * a->verts[k].y;
                o->verts[o->nverts].pos.z = scale * a->verts[k].z;
                pv = (PHYSVERT *)o->verts;
                pv[o->nverts].bone[0] = a->weights[k].bone[0];
                pv[o->nverts].weight[0] = a->weights[k].weight[0];
                if (a->weights[k].bone[0] == -1) {
                    pv[o->nverts].bone[0] = pv[o->nverts].bone[0];
                    pv[o->nverts].weight[0] = 0;
                }
                pv[o->nverts].bone[1] = a->weights[k].bone[1];
                pv[o->nverts].weight[1] = a->weights[k].weight[1];
                if (a->weights[k].bone[1] == -1) {
                    pv[o->nverts].bone[1] = pv[o->nverts].bone[0];
                    pv[o->nverts].weight[1] = 0;
                }
                pv[o->nverts].bone[2] = a->weights[k].bone[2];
                pv[o->nverts].weight[2] = a->weights[k].weight[2];
                if (a->weights[k].bone[2] == -1) {
                    pv[o->nverts].bone[2] = pv[o->nverts].bone[0];
                    pv[o->nverts].weight[2] = 0;
                }
                pv[o->nverts].bone[3] = a->weights[k].bone[3];
                pv[o->nverts].weight[3] = a->weights[k].weight[3];
                if (a->weights[k].bone[3] == -1) {
                    pv[o->nverts].bone[3] = pv[o->nverts].bone[0];
                    pv[o->nverts].weight[3] = 0;
                }
                pv[o->nverts].bound = 0;
                o->nverts++;
            }
            for (k = 0; k < a->ntverts; k++) {
                o->uvs[o->nuvs][0] = a->tverts[k].x;
                o->uvs[o->nuvs][1] = (float)(1.0 - a->tverts[k].y);
                o->nuvs++;
            }
            for (k = 0; k < a->nfaces; k++) {
                f = &a->faces[k];
                o->polys[o->npolys].asemat = f->mat;
                o->polys[o->npolys].selected = f->smooth;
                o->polys[o->npolys].v[0] = f->v[0] + voff;
                o->polys[o->npolys].v[1] = f->v[1] + voff;
                o->polys[o->npolys].v[2] = f->v[2] + voff;
                o->polys[o->npolys].v3 = f->v[3] + voff;
                o->polys[o->npolys].t[0] = f->t[0] + toff;
                o->polys[o->npolys].t[1] = f->t[1] + toff;
                o->polys[o->npolys].t[2] = f->t[2] + toff;
                o->polys[o->npolys].t3 = f->t[3] + toff;
                o->polys[o->npolys].edge[0] = (char)f->edge[0];
                o->polys[o->npolys].edge[1] = (char)f->edge[1];
                o->polys[o->npolys].edge[2] = (char)f->edge[2];
                o->polys[o->npolys].edge3 = (char)f->edge[3];
                o->npolys++;
            }
            if (o->uvs2) {
                if (!a->ncvfaces) {
                    for (k = 0; k < a->nfaces; k++) {
                        o->uvs2[o->nuvs2][0] = 0x80000000;
                        o->uvs2[o->nuvs2][1] = 0;
                        o->uvs2[o->nuvs2][2] = 0;
                        o->nuvs2++;
                    }
                } else {
                    for (k = 0; k < a->nfaces; k++) {
                        o->uvs2[o->nuvs2][0] = a->cverts[a->faces[k].c[0]];
                        o->uvs2[o->nuvs2][1] = a->cverts[a->faces[k].c[1]];
                        o->uvs2[o->nuvs2][2] = a->cverts[a->faces[k].c[2]];
                        o->nuvs2++;
                    }
                }
            }
            voff += a->nverts;
            toff += a->ntverts;
        }
    }

    // The parent of each object: the object of the parent node.
    for (i = 0; i < m->nobjects; i++) {
        o = &m->objects[i];
        a = &s->objects[g_PhysSubObjects[i][1]];
        if (i > 0) {
            o->parent = 0;
            for (j = 0; j < m->nobjects; j++) {
                if (!_stricmp(m->objects[j].name, a->parent)) {
                    o->parent = j;
                    break;
                }
            }
        }
    }
    ProgPump();

    // The attach and the center points: the places of the bones.
    m->nattach = 0;
    for (i = 0; i < s->nobjects; i++) {
        a = &s->objects[i];
        if (!IsAseBone(a))
            continue;
        // Retail bug: the count of the up points is used as a counter.
        m->nups++;
        if (a->name[0] >= '0' && a->name[0] <= '9')
            k = atoi(s->objects[i].name) - 1;
        else
            k = a->bone;
        pt = &m->attach[k];
        strcpy(pt->name, a->name);
        pt->pos.x = scale * a->tm3.x;
        pt->pos.y = scale * a->tm3.y;
        pt->pos.z = scale * a->tm3.z;
        pt->axis[0].x = 0;
        pt->axis[0].y = 0;
        pt->axis[0].z = 0;
        pt->axis[1].x = 0;
        pt->axis[1].y = 0;
        pt->axis[1].z = 0;
        pt->axis[2].x = 0;
        pt->axis[2].y = 0;
        pt->axis[2].z = 0;
        pt->axis[2].z = 1.0f;
        pt->axis[1].y = 1.0f;
        pt->axis[0].x = 1.0f;
        m->centers[k] = *pt;
        m->nattach++;
    }

    // The parts.
    m->nparts = 0;
    for (i = 0; i < s->nobjects; i++) {
        c0 = UPPER(s->objects[i].name[0]);
        c1 = UPPER(s->objects[i].name[1]);
        if (!strchr("CBLDO", c0) || c1 < 'A' || c1 > 'Z'
                || !_strnicmp(s->objects[i].name, "Bip", 3)
                || !_strnicmp(s->objects[i].name, "BN", 2))
            continue;
        a = &s->objects[i];
        part = &m->parts[m->nparts];
        part->flags = 0;
        m->nparts++;
        idx = 2;
        switch (c0) {
        case 'C':
            switch (c1) {
            case 'A': part->type = 6; break;
            case 'B': part->type = 1; break;
            case 'C': part->type = 3; break;
            case 'D': part->type = 9; break;
            case 'E': part->type = 7; break;
            case 'L': part->type = 4; break;
            case 'S': part->type = 2; break;
            case 'T': part->type = 10; break;
            case 'V': part->type = 5; break;
            case 'P': part->type = 19; break;
            default: part->type = 0; break;
            }
            break;
        case 'D':
            switch (c1) {
            case 'H': part->type = 16; break;
            case 'M': part->type = 17; break;
            case 'L': part->type = 18; break;
            default: part->type = 0; break;
            }
            break;
        case 'B':
            if (c1 != 'B') {
                part->type = 0;
                break;
            }
            part->type = 8;
            part->flags = 0x3e;
            name = s->objects[i].name;
            len2 = strlen(name);
            for (idx = 2; idx < len2; idx++) {
                switch (name[idx]) {
                case 'V': case 'v': part->flags &= ~2; break;
                case 'S': case 's': part->flags &= ~4; break;
                case 'W': case 'w': part->flags &= ~8; break;
                case 'L': case 'l': part->flags &= ~0x10; break;
                case 'O': case 'o': part->flags &= ~0x20; break;
                }
                name = s->objects[i].name;
                if (name[idx] >= '0' && name[idx] <= '9')
                    break;
            }
            break;
        case 'L':
            if (c1 == 'P')
                part->type = 14;
            else
                part->type = 0;
            break;
        case 'O':
            switch (c1) {
            case 'B': part->type = 20; break;
            case 'S': part->type = 21; break;
            case 'P': part->type = 22; break;
            case 'H': part->type = 23; break;
            default: part->type = 0; break;
            }
            break;
        default:
            part->type = 0;
            break;
        }
        strcpy(part->name, a->name);
        name = &s->objects[i].name[idx];
        num[0] = name[0];
        num[1] = name[1];
        num[2] = 0;
        if (num[0] < '0' || num[0] > '9' || num[1] < '0' || num[1] > '9') {
            ProgText("");
            sprintf(g_PhysText, "ERROR! Bad collision box: %s", s->objects[i].name);
            ProgText(g_PhysText);
            error = 1;
        }
        part->object = atoi(num) - 1;
        if (part->type == 22) {
            name = &s->objects[i].name[idx];
            if (name[2] != '-') {
                part->opobject = 0;
            } else {
                num[0] = name[3];
                num[1] = name[4];
                num[2] = 0;
                if (num[0] < '0' || num[0] > '9' || num[1] < '0' || num[1] > '9') {
                    ProgText("");
                    sprintf(g_PhysText, "ERROR! Bad OP box: %s", s->objects[i].name);
                    ProgText(g_PhysText);
                    error = 1;
                }
                part->opobject = atoi(num) - 1;
            }
        }
        sum.x = 0.0f;
        sum.y = 0.0f;
        sum.z = 0.0f;
        for (k = 0; k < a->nverts; k++) {
            sum.x += scale * a->verts[k].x;
            sum.y += scale * a->verts[k].y;
            sum.z += scale * a->verts[k].z;
        }
        part->center.x = sum.x / (float)a->nverts;
        part->center.y = sum.y / (float)a->nverts;
        part->center.z = sum.z / (float)a->nverts;
        r = 0.0f;
        for (k = 0; k < a->nverts; k++) {
            v.x = scale * a->verts[k].x - part->center.x;
            v.y = scale * a->verts[k].y - part->center.y;
            v.z = scale * a->verts[k].z - part->center.z;
            dist = (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
            if (dist > r)
                r = dist;
        }
        part->radius = r;
        r = 0.0f;
        for (k = 0; k < a->nverts; k++) {
            v.x = scale * a->verts[k].x - part->center.x;
            v.y = scale * a->verts[k].y - part->center.y;
            dist = (float)sqrt(v.x * v.x + v.y * v.y);
            if (dist > r)
                r = dist;
        }
        part->radius2d = r;
        part->xmax = part->xmin = part->center.x;
        part->ymax = part->ymin = part->center.y;
        part->zmax = part->zmin = part->center.z;
        for (k = 0; k < a->nverts; k++) {
            v.x = scale * a->verts[k].x;
            v.y = scale * a->verts[k].y;
            v.z = scale * a->verts[k].z;
            if (v.x < part->xmin)
                part->xmin = v.x;
            if (v.x > part->xmax)
                part->xmax = v.x;
            if (v.y < part->ymin)
                part->ymin = v.y;
            if (v.y > part->ymax)
                part->ymax = v.y;
            if (v.z < part->zmin)
                part->zmin = v.z;
            if (v.z > part->zmax)
                part->zmax = v.z;
        }
        part->unknown54 = 0;
        part->hx = (float)((part->xmax - part->xmin) / 2.0);
        part->hy = (float)((part->ymax - part->ymin) / 2.0);
        d = part->zmax - part->zmin;
        part->height = d;
        part->hz = (float)(d / 2.0);
        if (part->type == 3)
            part->center.z = part->zmin;

        // The planes: the six of the box, then those of the faces.
        part->planes[0].n.x = 1.0f;
        part->planes[0].n.y = 0.0f;
        part->planes[0].n.z = 0.0f;
        part->planes[0].d = -part->xmax;
        part->planes[1].n.x = -1.0f;
        part->planes[1].n.y = 0.0f;
        part->planes[1].n.z = 0.0f;
        part->planes[1].d = part->xmin;
        part->planes[2].n.x = 0.0f;
        part->planes[2].n.y = 1.0f;
        part->planes[2].n.z = 0.0f;
        part->planes[2].d = -part->ymax;
        part->planes[3].n.x = 0.0f;
        part->planes[3].n.y = -1.0f;
        part->planes[3].n.z = 0.0f;
        part->planes[3].d = part->ymin;
        part->planes[4].n.x = 0.0f;
        part->planes[4].n.y = 0.0f;
        part->planes[4].n.z = 1.0f;
        part->planes[4].d = -part->zmax;
        part->planes[5].n.x = 0.0f;
        part->planes[5].n.y = 0.0f;
        part->planes[5].n.z = -1.0f;
        part->planes[5].d = part->zmin;
        nplanes = 6;
        last = 0;
        for (j = 0; j < a->nfaces; j++) {
            f = &a->faces[j];
            v0 = a->verts[f->v[0]];
            v1 = a->verts[f->v[1]];
            v2 = a->verts[f->v[2]];
            n.x = (v2.z - v0.z) * (v1.y - v0.y) - (v2.y - v0.y) * (v1.z - v0.z);
            n.y = (v2.x - v0.x) * (v1.z - v0.z) - (v2.z - v0.z) * (v1.x - v0.x);
            n.z = (v2.y - v0.y) * (v1.x - v0.x) - (v2.x - v0.x) * (v1.y - v0.y);
            len = (float)sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
            f->plane = 0;
            if (len > 0.0001) {
                n.x /= len;
                n.y /= len;
                n.z /= len;
                d = -(n.x * v0.x + n.y * v0.y + n.z * v0.z) * scale;
                found = 0;
                for (k = 0; k < nplanes; k++) {
                    if (fabs(part->planes[k].n.x - n.x) <= 0.005
                            && fabs(part->planes[k].n.y - n.y) <= 0.005
                            && fabs(part->planes[k].n.z - n.z) <= 0.005
                            && fabs(part->planes[k].d - d) <= 0.03) {
                        f->plane = k;
                        found = 1;
                        last = k;
                    }
                }
                if (!found) {
                    // Retail bug: no test of the 32 planes of the part.
                    part->planes[nplanes].n = n;
                    part->planes[nplanes].d = d;
                    last = nplanes;
                    f->plane = nplanes;
                    nplanes++;
                }
            }
        }
        part->nplanes = nplanes;
        if (part->type == 4) {
            memcpy(plane, &part->planes[0], sizeof(plane));
            part->planes[0] = part->planes[last];
            memcpy(&part->planes[last], plane, sizeof(plane));
        }
        if (!HullIsConvex((HULL *)a))
            part->flags |= 1;
        part->nverts = a->nverts;
        part->npolys = a->nfaces;
        part->verts = (OEDVERT *)fmem_AllocNamed(part->nverts * sizeof(OEDVERT), 0x10, 0, "model, vert");
        part->polys = (OEDPOLY *)fmem_AllocNamed(part->npolys * sizeof(OEDPOLY), 0x10, 0, "model, face");
        memset(part->verts, 0, part->nverts * sizeof(OEDVERT));
        memset(part->polys, 0, part->npolys * sizeof(OEDPOLY));
        for (k = 0; k < part->nverts; k++) {
            part->verts[k].pos.x = scale * a->verts[k].x;
            part->verts[k].pos.y = scale * a->verts[k].y;
            part->verts[k].pos.z = scale * a->verts[k].z;
            part->verts[k].bone0 = 0;
            part->verts[k].bone1 = 0;
        }
        for (k = 0; k < part->npolys; k++) {
            part->polys[k].v[0] = a->faces[k].v[0];
            part->polys[k].v[1] = a->faces[k].v[1];
            part->polys[k].v[2] = a->faces[k].v[2];
            part->polys[k].v3 = a->faces[k].v[3];
            part->polys[k].edge[0] = (char)a->faces[k].edge[0];
            part->polys[k].edge[1] = (char)a->faces[k].edge[1];
            part->polys[k].edge[2] = (char)a->faces[k].edge[2];
            part->polys[k].edge3 = (char)a->faces[k].edge[3];
            part->polys[k].plane = a->faces[k].plane;
        }
    }
    m->totalplanes = 0;
    for (i = 0; i < m->nparts; i++)
        m->totalplanes += m->parts[i].nplanes;
    for (i = 0; i < m->nparts - 1; i++) {
        for (j = i + 1; j < m->nparts; j++) {
            if (m->parts[i].object > m->parts[j].object) {
                tpart = m->parts[i];
                m->parts[i] = m->parts[j];
                m->parts[j] = tpart;
            }
        }
    }

    // The up points.
    m->nups = 0;
    for (i = 0; i < s->nobjects; i++) {
        a = &s->objects[i];
        if ((a->name[0] != 'u' && a->name[0] != 'U') || (a->name[1] != 'p' && a->name[1] != 'P'))
            continue;
        up = &m->ups[m->nups++];
        len2 = strlen(a->name);
        for (k = 0; k < len2; k++)
            if (a->name[k] == ' ')
                break;
        if (k < len2) {
            for (; k < len2; k++)
                if (a->name[k] != ' ')
                    break;
        }
        // Retail bug: the rest of the name is the format of sprintf.
        if (k < len2)
            sprintf(up->name, a->name + k);
        else
            sprintf(up->name, "Noname");
        up->kind = UPPER(s->objects[i].name[2]);
        s->objects[i].name[5] = 0;
        up->number = atoi(&s->objects[i].name[3]) - 1;
        sum.x = 0.0f;
        sum.y = 0.0f;
        sum.z = 0.0f;
        for (k = 0; k < a->nverts; k++) {
            sum.x += scale * a->verts[k].x;
            sum.y += scale * a->verts[k].y;
            sum.z += scale * a->verts[k].z;
        }
        up->pos.x = sum.x / (float)a->nverts;
        up->pos.y = sum.y / (float)a->nverts;
        up->pos.z = sum.z / (float)a->nverts;
        memcpy(up->axis, &a->tm1, sizeof(up->axis));
        up->axis[0].Normalize();
        up->axis[1].Normalize();
        up->axis[2].Normalize();
    }
    for (i = 0; i < m->nups - 1; i++) {
        for (j = i + 1; j < m->nups; j++) {
            if (m->ups[i].number < m->ups[j].number) {
                tup = m->ups[i];
                m->ups[i] = m->ups[j];
                m->ups[j] = tup;
            }
        }
    }

    // The lights ("LPnn"), at their numbers.
    m->nlights = 0;
    m->lights = (OEDLIGHT *)fmem_AllocNamed(s->nlights * sizeof(OEDLIGHT), 0x10, 0, "model, light");
    memset(m->lights, 0, s->nlights * sizeof(OEDLIGHT));
    for (i = 0; i < s->nlights; i++) {
        c0 = UPPER(s->lights[i].name[0]);
        c1 = UPPER(s->lights[i].name[1]);
        if (c0 != 'L' || c1 != 'P')
            continue;
        num[0] = s->lights[i].name[2];
        num[1] = s->lights[i].name[3];
        if (num[1] >= '0' && num[1] <= '9')
            num[2] = 0;
        else
            num[1] = 0;
        k = atoi(num);
        j = k - 1;
        if (j < 0 || j >= s->nlights)
            continue;
        l = &m->lights[j];
        strcpy(l->name, s->lights[i].name);
        l->pos.x = scale * s->lights[i].pos.x;
        l->pos.y = scale * s->lights[i].pos.y;
        l->pos.z = scale * s->lights[i].pos.z;
        l->asecolor[0] = s->lights[i].color[0];
        l->asecolor[1] = s->lights[i].color[1];
        l->asecolor[2] = s->lights[i].color[2];
        l->intens = s->lights[i].intens;
        l->radius1 = scale * s->lights[i].attnstart;
        l->radius2 = scale * s->lights[i].attnend;
        if (j >= m->nlights)
            m->nlights = k;
    }

    // The center of the model: "_01 Center", else the middle of the
    // vertices in x and y, their lowest z.
    m->ncenters = 0;
    if (hascenter) {
        m->centers[0].pos.x = center.x;
        m->centers[0].pos.y = center.y;
        sum.z = center.z;
    } else {
        m->ncenters = 1;
        memset(m->centers, 0, sizeof(OEDPOINT));
        sum.x = 0.0f;
        sum.y = 0.0f;
        sum.z = 256.0f;
        k = 0;
        for (i = 0; i < m->nobjects; i++) {
            if (m->objects[i].nverts > 0) {
                k += m->objects[i].nverts;
                for (j = 0; j < m->objects[i].nverts; j++) {
                    sum.x += m->objects[i].verts[j].pos.x;
                    sum.y += m->objects[i].verts[j].pos.y;
                    if (m->objects[i].verts[j].pos.z < sum.z)
                        sum.z = m->objects[i].verts[j].pos.z;
                }
            }
        }
        m->centers[0].pos.x = sum.x / (float)k;
        m->centers[0].pos.y = sum.y / (float)k;
    }
    m->centers[0].pos.z = sum.z;
    // Retail bug: the diagonal of a 4x4 matrix at the axes: the last 1.0
    // is after the point (past the end of the list when it has 1 point).
    ((float *)m->centers)[11] = 1.0f;
    ((float *)m->centers)[15] = 1.0f;
    ((float *)m->centers)[19] = 1.0f;
    ((float *)m->centers)[23] = 1.0f;
    m->ncenters = m->nobjects;

    // Everything relative to the center.
    d3 = m->centers[0].pos;
    for (i = 0; i < m->nobjects; i++) {
        for (j = 0; j < m->objects[i].nverts; j++) {
            m->objects[i].verts[j].pos.x -= d3.x;
            m->objects[i].verts[j].pos.y -= d3.y;
            m->objects[i].verts[j].pos.z -= d3.z;
        }
    }
    for (i = 0; i < m->nups; i++) {
        m->ups[i].pos.x -= d3.x;
        m->ups[i].pos.y -= d3.y;
        m->ups[i].pos.z -= d3.z;
    }
    for (i = 0; i < m->ncenters; i++) {
        m->centers[i].pos.x -= d3.x;
        m->centers[i].pos.y -= d3.y;
        m->centers[i].pos.z -= d3.z;
    }
    for (i = 0; i < m->nattach; i++) {
        m->attach[i].pos.x -= d3.x;
        m->attach[i].pos.y -= d3.y;
        m->attach[i].pos.z -= d3.z;
    }

    // The radii of the model.
    m->radius = 0.0f;
    m->radius2d = 0.0f;
    m->height = 0;
    for (i = 0; i < m->nobjects; i++) {
        for (j = 0; j < m->objects[i].nverts; j++) {
            v = m->objects[i].verts[j].pos;
            r = (float)sqrt(v.z * v.z + v.y * v.y + v.x * v.x);
            if (r > m->radius)
                m->radius = r;
            v = m->objects[i].verts[j].pos;
            r2 = (float)sqrt(v.y * v.y + v.x * v.x);
            if (r2 > m->radius2d)
                m->radius2d = r2;
        }
    }
    ModelMaterials(m);
    for (i = 0; i < m->nparts; i++) {
        part = &m->parts[i];
        if (part->object >= 0 && part->object < m->nobjects
                && (part->type < 20 || part->type > 24))
            m->objects[part->object].nparts++;
    }
    if (s->unknown4c & 1)
        m->attributes |= 1;
    else
        m->attributes &= ~1;
    ModelPolyFrames(m);
    ProgText("");
    ProgText("Done");
    ProgPump();
    if (error) {
        MessageBeep(MB_ICONEXCLAMATION);
        while (ProgIsOpen()) {
            ProgPump();
            Sleep(1);
        }
        ProgClose();
        return;
    }
    while (delay) {
        delay--;
        if (!ProgIsOpen())
            break;
        ProgPump();
        Sleep(1);
    }
    ProgClose();
}
