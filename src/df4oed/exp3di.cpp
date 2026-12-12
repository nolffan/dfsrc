// exp3di.cpp -- the object editor: the export of the models to the 3DI
// file of the game (Export3di): the list of the points, the box of the
// model, the parts, the pools of the vertices, the segments of the
// objects, the control registers, the projectors.
// Reconstructed for dfsrc from df4oed.exe (0x441b80..0x449460). The names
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
    DWORD d[30];
};

// The segments of the objects: a segment holds the triangles of one
// material of an object at one level of detail.
struct EXPSEG {
    int unknown00;
    void *buf;                  // +0x04, malloc
    char unknown08[0x70 - 8];
};                              // 0x70 bytes

struct EXPSEGREF {
    EXPSEG *segs;               // +0x00
    int nsegs;                  // +0x04
    int unknown08[2];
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
    float f[28];
};

EXPMATRIX g_ExpMatrices[0x40];                          // 0x1f0f938
int g_NumExpMatrices;                                   // 0x1f11538

// 0x442b60: the list of the matrices holds one identity matrix.
void InitExpMatrices(void)
{
    memset(&g_ExpMatrices[0], 0, sizeof(EXPMATRIX));
    g_ExpMatrices[0].f[16] = 1.0f;
    g_ExpMatrices[0].f[20] = 1.0f;
    g_ExpMatrices[0].f[24] = 1.0f;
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

// A group of the export (0x5c bytes): its first 0x28 bytes are a copy of
// the segment whose first field is key.
struct EXPGROUP {
    char seg[0x28];             // +0x00
    int key;                    // +0x28
    char unknown2c[0x5c - 0x2c];
};

EXPGROUP g_ExpGroups[0x40];                             // 0x1eb7328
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
                    memcpy(&g_ExpGroups[k], &ref->segs[j], 0x28);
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

// 0x443200: as AddExpTexture, without the name of the picture.
int AddExpTga(char *name, int flags)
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

// 0x443310: writes the user points of the model to f.
void WriteExpUps(MODEL *m, FILE *f)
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
