// oedmodel.cpp -- the object editor: the functions of a model: the
// progress window of the readers, the texture frames of the triangles,
// the clear and the free of a model, the bind of the vertices to the
// bone boxes, the test of a convex hull, and the add of a material of a
// .ase file.
// Reconstructed for dfsrc from df4oed.exe (0x41f9e0..0x421120). The names
// of the file and of the functions are ours ("model_AddMaterial" is from
// a retail message).

#include <windows.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "oed.h"

#pragma function(sqrt, fabs)
extern "C" double __cdecl sqrt(double) throw();
extern "C" double __cdecl fabs(double) throw();

// fixmath.cpp
struct FMATRIX {
    float m[16];
};
extern "C" {
void FRotationX(FMATRIX *m, float a);                   // 0x416830
void FRotationY(FMATRIX *m, float a);                   // 0x4168a0
FMATRIX *FMulMatrix(FMATRIX *a, FMATRIX *b);            // 0x416980
void *fmem_Free(void *p);                               // 0x486d00
}

void PumpMessages(void);                                // 0x4325b0

#pragma auto_inline(off)

// The mesh of a GRM model (GRMMESH, render1.h; 0x380 bytes).
class GRMMESH {
public:
    char data[0x380];
    GRMMESH();                                          // 0x41d3b0 (eyes.cpp)
    ~GRMMESH();                                         // (folded into 0x411c20)
};

// A mesh of the editor; its only object (0x5aa0d8) is not used. Its
// constructor (0x41f9e0) and destructor (0x41f9f0) call those of GRMMESH.
class OEDMESH : public GRMMESH {
};
OEDMESH g_OedMesh;                                      // 0x5aa0d8

#define DEG2RAD 0.017453292f

// The progress window of the readers (the "Results" dialog).

// 0x41fa00
void ProgPump(void)
{
    PumpMessages();
}

// 0x41fa10
void ProgOpen(void)
{
    OpenResultsDlg();
}

// 0x41fa20
void ProgText(const char *s)
{
    ResultsAdd(s);
}

// 0x41fa30
void ProgReset(void)
{
    ResultsReset();
}

// 0x41fa40
void ProgClose(void)
{
    ResultsClose();
}

// 0x41fa50
BOOL ProgIsOpen(void)
{
    return g_hResultsDlg != NULL;
}

// 0x41fa60: turns the normal of the frame f by yaw and pitch (degrees)
// about the u and v axes of the frame.
void RotateFrame(FRAME4 *f, int yaw, int pitch)
{
    FRAME4 local;
    FMATRIX rot, a, r;

    local = *f;
    local.x.Normalize();
    local.y.Normalize();
    FRotationY(&rot, (float)yaw * DEG2RAD);
    a = *FMulMatrix(&rot, (FMATRIX *)&local);
    FRotationX(&rot, (float)pitch * DEG2RAD);
    r = *FMulMatrix(&rot, &a);
    f->z = ((FRAME4 *)&r)->z;
}

// A vertex with its texture coordinates.
typedef struct UVVERT {
    float x, y, z;
    float u, v;
} UVVERT;

// 0x41fb40: the texture frame of the triangle a, b, c: the gradients of
// the position by u and by v, the normal and the origin (u = v = 0).
// The retail code keeps the floats in memory (/Op).
#pragma optimize("p", on)
FRAME4 *TexFrame(UVVERT *a, UVVERT *b, UVVERT *c)
{
    static FRAME4 f;                                    // 0x5aa458
    VEC3 e1, e2, n, gu, gv, o, nrm;

    e1.x = b->x - a->x; e1.y = b->u - a->u; e1.z = b->v - a->v;
    e2.x = c->x - a->x; e2.y = c->u - a->u; e2.z = c->v - a->v;
    n.x = e1.y * e2.z - e1.z * e2.y;
    n.y = e1.z * e2.x - e1.x * e2.z;
    n.z = e1.x * e2.y - e1.y * e2.x;
    if (fabs(n.x) > 1e-9) {
        gu.x = -n.y / n.x;
        gv.x = -n.z / n.x;
    }
    e1.x = b->y - a->y; e1.y = b->u - a->u; e1.z = b->v - a->v;
    e2.x = c->y - a->y; e2.y = c->u - a->u; e2.z = c->v - a->v;
    n.x = e1.y * e2.z - e1.z * e2.y;
    n.y = e1.z * e2.x - e1.x * e2.z;
    n.z = e1.x * e2.y - e1.y * e2.x;
    if (fabs(n.x) > 1e-9) {
        gu.y = -n.y / n.x;
        gv.y = -n.z / n.x;
    }
    e1.x = b->z - a->z; e1.y = b->u - a->u; e1.z = b->v - a->v;
    e2.x = c->z - a->z; e2.y = c->u - a->u; e2.z = c->v - a->v;
    n.x = e1.y * e2.z - e1.z * e2.y;
    n.y = e1.z * e2.x - e1.x * e2.z;
    n.z = e1.x * e2.y - e1.y * e2.x;
    if (fabs(n.x) > 1e-9) {
        gu.z = -n.y / n.x;
        gv.z = -n.z / n.x;
    }
    o.x = a->x - gu.x * a->u - gv.x * a->v;
    o.y = a->y - gu.y * a->u - gv.y * a->v;
    o.z = a->z - gu.z * a->u - gv.z * a->v;
    e1.x = c->x - a->x; e1.y = c->y - a->y; e1.z = c->z - a->z;
    e2.x = b->x - a->x; e2.y = b->y - a->y; e2.z = b->z - a->z;
    nrm.x = e2.z * e1.y - e2.y * e1.z;
    nrm.y = e2.x * e1.z - e2.z * e1.x;
    nrm.z = e2.y * e1.x - e2.x * e1.y;
    nrm.Normalize();
    memset(&f, 0, sizeof(f));
    f.x = gu;
    f.y = gv;
    f.z = nrm;
    f.o = o;
    f.w = 1.0f;
    return &f;
}
#pragma optimize("", on)

// 0x41fef0: the texture frame of the triangle poly of the object o.
FRAME4 *PolyFrame(OEDOBJECT *o, int poly)
{
    OEDPOLY *p = &o->polys[poly];
    UVVERT a, b, c;

    a.x = o->verts[p->v[0]].pos.x;
    a.y = o->verts[p->v[0]].pos.y;
    a.z = o->verts[p->v[0]].pos.z;
    a.u = o->uvs[p->t[0]][0];
    a.v = o->uvs[p->t[0]][1];
    b.x = o->verts[p->v[1]].pos.x;
    b.y = o->verts[p->v[1]].pos.y;
    b.z = o->verts[p->v[1]].pos.z;
    b.u = o->uvs[p->t[1]][0];
    b.v = o->uvs[p->t[1]][1];
    c.x = o->verts[p->v[2]].pos.x;
    c.y = o->verts[p->v[2]].pos.y;
    c.z = o->verts[p->v[2]].pos.z;
    c.u = o->uvs[p->t[2]][0];
    c.v = o->uvs[p->t[2]][1];
    return TexFrame(&a, &b, &c);
}

// 0x41ffc0: as PolyFrame, with y negated.
FRAME4 *PolyFrameFlipY(OEDOBJECT *o, int poly)
{
    OEDPOLY *p = &o->polys[poly];
    UVVERT a, b, c;

    a.x = o->verts[p->v[0]].pos.x;
    a.y = -o->verts[p->v[0]].pos.y;
    a.z = o->verts[p->v[0]].pos.z;
    a.u = o->uvs[p->t[0]][0];
    a.v = o->uvs[p->t[0]][1];
    b.x = o->verts[p->v[1]].pos.x;
    b.y = -o->verts[p->v[1]].pos.y;
    b.z = o->verts[p->v[1]].pos.z;
    b.u = o->uvs[p->t[1]][0];
    b.v = o->uvs[p->t[1]][1];
    c.x = o->verts[p->v[2]].pos.x;
    c.y = -o->verts[p->v[2]].pos.y;
    c.z = o->verts[p->v[2]].pos.z;
    c.u = o->uvs[p->t[2]][0];
    c.v = o->uvs[p->t[2]][1];
    return TexFrame(&a, &b, &c);
}

// 0x4200a0
void PartClear(OEDPART *p)
{
    memset(p, 0, sizeof(*p));
}

// 0x4200b0
void ObjectClear(OEDOBJECT *o)
{
    memset(o, 0, sizeof(*o));
}

// 0x4200c0
void PartFree(OEDPART *p)
{
    if (p->verts)
        fmem_Free(p->verts);
    if (p->polys)
        fmem_Free(p->polys);
    PartClear(p);
}

// 0x4200f0
void ObjectFree(OEDOBJECT *o)
{
    if (o->verts)
        fmem_Free(o->verts);
    if (o->uvs)
        fmem_Free(o->uvs);
    if (o->polys)
        fmem_Free(o->polys);
    if (o->uvs2)
        fmem_Free(o->uvs2);
    ObjectClear(o);
}

// 0x420140: an empty model.
void ModelInit(MODEL *m)
{
    int i;

    memset(m, 0, sizeof(*m));
    strcpy(m->renderfunc, "gnrc");
    for (i = 0; i < 64; i++)
        m->partanims[i].transformas = i;
}

// 0x420180: frees the data of the model and makes it empty.
void ModelClear(MODEL *m)
{
    int i;

    if (m->objects) {
        for (i = 0; i < m->nobjects; i++)
            ObjectFree(&m->objects[i]);
        for (i = 0; i < m->nparts; i++)
            PartFree(&m->parts[i]);
        fmem_Free(m->objects);
    }
    if (m->attach)
        fmem_Free(m->attach);
    if (m->parts)
        fmem_Free(m->parts);
    if (m->centers)
        fmem_Free(m->centers);
    if (m->ups)
        fmem_Free(m->ups);
    if (m->asemats)
        fmem_Free(m->asemats);
    ModelInit(m);
}

// A box of a bone: the vertices in it are bound to bone0 and bone1.
typedef struct BONEBOX {
    int bone0;                  // +0x00
    int bone1;                  // +0x04
    char unknown08[4];
    float xmin, xmax;           // +0x0c
    float ymin, ymax;           // +0x14
    float zmin, zmax;           // +0x1c
} BONEBOX;                      // 0x24 bytes

BONEBOX g_BoneBoxes[1000];                              // 0x5aa498
int g_NumBoneBoxes;                                     // 0x5b3138

// 0x420270: binds the vertices in the bone boxes to their bones, and
// gives each object (from 1) the parent of the nearest attach point to
// its center point.
void BindVerts(MODEL *m)
{
    int i, j, k;
    int any, found, best;
    VEC3 v, c, d;
    float dist, bestdist;
    char num[3];

    any = 0;
    for (i = 0; i < m->nobjects; i++) {
        found = 0;
        for (j = 0; j < m->objects[i].nverts; j++) {
            v = m->objects[i].verts[j].pos;
            for (k = 0; k < g_NumBoneBoxes; k++) {
                if (v.x >= g_BoneBoxes[k].xmin && v.x <= g_BoneBoxes[k].xmax
                        && v.y >= g_BoneBoxes[k].ymin && v.y <= g_BoneBoxes[k].ymax
                        && v.z >= g_BoneBoxes[k].zmin && v.z <= g_BoneBoxes[k].zmax) {
                    m->objects[i].verts[j].bound = 1;
                    m->objects[i].verts[j].bone0 = g_BoneBoxes[k].bone0;
                    m->objects[i].verts[j].bone1 = g_BoneBoxes[k].bone1;
                    found = 1;
                    any = 1;
                }
            }
        }
        if (found)
            m->objects[i].flags |= 1;
    }
    if (any)
        m->attributes |= 2;
    best = 0;
    for (i = 1; i < m->nobjects && i < m->ncenters; i++) {
        c = m->centers[i].pos;
        bestdist = 1000.0f;
        for (k = 0; k < m->nattach; k++) {
            d.x = c.x - m->attach[k].pos.x;
            d.y = c.y - m->attach[k].pos.y;
            d.z = c.z - m->attach[k].pos.z;
            dist = (float)sqrt(d.z * d.z + d.y * d.y + d.x * d.x);
            if (dist < bestdist) {
                best = k;
                bestdist = dist;
            }
        }
        num[0] = m->attach[best].name[1];
        num[1] = m->attach[best].name[2];
        num[2] = 0;
        m->objects[i].parent = atoi(num) - 1;
        best = 0;
    }
}

// A convex hull of the model (the collision).
typedef struct HULLPOLY {
    char unknown00[0xc];
    int v[3];                   // +0x0c
    char unknown18[0x44 - 0x18];
} HULLPOLY;
typedef struct HULL {
    char unknown00[0x90];
    int nverts;                 // +0x90
    VEC3 *verts;                // +0x94
    char unknown98[0xa8 - 0x98];
    int npolys;                 // +0xa8
    HULLPOLY *polys;            // +0xac
} HULL;

// 0x420590: TRUE if the hull is convex: the midpoint of each pair of
// vertices is not in front of a plane of the hull.
BOOL HullIsConvex(HULL *h)
{
    int i, j, k;
    VEC3 mid, a, b, c, e1, e2, n;
    float len, d;

    for (i = 0; i < h->nverts - 1; i++) {
        for (j = i + 1; j < h->nverts; j++) {
            mid.x = (h->verts[j].x + h->verts[i].x) / 2.0f;
            mid.y = (h->verts[j].y + h->verts[i].y) / 2.0f;
            mid.z = (h->verts[j].z + h->verts[i].z) / 2.0f;
            for (k = 0; k < h->npolys; k++) {
                a = h->verts[h->polys[k].v[0]];
                b = h->verts[h->polys[k].v[1]];
                c = h->verts[h->polys[k].v[2]];
                e1.x = b.x - a.x; e1.y = b.y - a.y; e1.z = b.z - a.z;
                e2.x = c.x - a.x; e2.y = c.y - a.y; e2.z = c.z - a.z;
                n.x = e1.y * e2.z - e1.z * e2.y;
                n.y = e1.z * e2.x - e1.x * e2.z;
                n.z = e1.x * e2.y - e1.y * e2.x;
                len = (float)sqrt(n.z * n.z + n.y * n.y + n.x * n.x);
                if (len > 1e-5) {
                    n.x /= len;
                    n.y /= len;
                    n.z /= len;
                    d = -(n.x * a.x + n.y * a.y + n.z * a.z);
                    d = n.x * mid.x + n.y * mid.y + n.z * mid.z + d;
                    if (d > 0.02)
                        return FALSE;
                }
            }
        }
    }
    return TRUE;
}

// 0x420860: the normals and the texture axes of the triangles.
void ModelPolyFrames(MODEL *m)
{
    int i, j;
    FRAME4 f;
    OEDPOLY *p;

    for (i = 0; i < m->nobjects; i++) {
        for (j = 0; j < m->objects[i].npolys; j++) {
            p = m->objects[i].polys;
            f = *PolyFrame(&m->objects[i], j);
            p[j].normal.x = -f.z.x;
            p[j].normal.y = -f.z.y;
            p[j].normal.z = -f.z.z;
            p[j].uaxis.x = -f.x.x;
            p[j].uaxis.y = -f.x.y;
            p[j].uaxis.z = -f.x.z;
            p[j].vaxis.x = -f.y.x;
            p[j].vaxis.y = -f.y.y;
            p[j].vaxis.z = -f.y.z;
        }
    }
}

// 0x420980: the materials of the objects with a second pass do not add
// the game diffuse.
void ModelFixup(MODEL *m)
{
    int i, j;
    OEDOBJECT *o;

    for (i = 0; i < m->nobjects; i++) {
        o = &m->objects[i];
        if (o->uvs2) {
            for (j = 0; j < o->npolys; j++)
                m->mats[o->polys[j].mat].render |= MR_NOGAMEDIFFUSE;
        }
    }
}

// 0x420a00: the material of the .ase face f with the texture name; adds
// it (and its second pass) if it is not in the model. Returns its index.
int model_AddMaterial(MODEL *m, char *name, ASEFACE *f, int unused,
                      int physical, int colortype, int alphatype)
{
    ASEMAT *a;
    MATERIAL *mat;
    int i;

    if (!f) {
        MessageBox(NULL, "NULL face pointer in model_AddMaterial", "Arrgh!", MB_OK);
        return 0;
    }
    a = &m->asemats[f->mat];
    if (a->name[0]) {
        for (i = 0; i < m->nmats; i++) {
            if (_stricmp(a->name, m->mats[i].description)) {
                if (m->mats[i + 1].multitexture & MT_SECONDPASS)
                    i++;
                continue;
            }
            if (a->subname[0]) {
                if (_stricmp(a->name, m->mats[i + 1].description)) {
                    i++;
                    continue;
                }
            } else if (m->mats[i + 1].multitexture & MT_SECONDPASS) {
                i++;
                continue;
            }
            mat = &m->mats[i];
            if (mat->unknown00)
                return i;
            strcpy(mat->name, name);
            if (a->name[0])
                strcpy(mat->description, a->name);
            strcpy(mat->alphatexture, a->alpha[0]);
            if (strlen(a->alpha[0]))
                mat->alphatype = 2;
            strcpy(mat->texture, name);
            mat->uoffset = a->uoffset[0];
            mat->voffset = a->voffset[0];
            mat->utiling = a->utiling[0];
            mat->vtiling = a->vtiling[0];
            if (a->subname[0]) {
                strcpy(mat[1].name, a->subname);
                strcpy(mat[1].description, a->name);
                strcpy(mat[1].alphatexture, a->alpha[1]);
                if (strlen(a->alpha[1]))
                    mat[1].alphatype = 2;
                else
                    mat[1].alphatype = alphatype;
                strcpy(mat[1].texture, name);
                mat[1].uoffset = a->uoffset[1];
                mat[1].voffset = a->voffset[1];
                mat[1].utiling = a->utiling[1];
                mat[1].vtiling = a->vtiling[1];
            }
            mat->unknown00 = 1;
            return i;
        }
    }
    if (m->nmats >= 1000)
        return 0;
    memset(&m->mats[m->nmats], 0, sizeof(MATERIAL));
    strcpy(m->mats[m->nmats].name, name);
    if (a->name[0])
        strcpy(m->mats[m->nmats].description, a->name);
    if (strlen(a->alpha[0])) {
        strcpy(m->mats[m->nmats].alphatexture, a->alpha[0]);
        m->mats[m->nmats].alphatype = 2;
    } else
        m->mats[m->nmats].alphatype = alphatype;
    strcpy(m->mats[m->nmats].texture, name);
    m->mats[m->nmats].render = a->render;
    m->mats[m->nmats].physical = physical;
    m->mats[m->nmats].colortype = colortype;
    if (m->mats[m->nmats].alphatype == 2) {
        m->mats[m->nmats].blending = 2;
        m->mats[m->nmats].alphapcx = 1;
    } else if (m->mats[m->nmats].alphatype == 1)
        m->mats[m->nmats].blending = 2;
    else if (m->mats[m->nmats].alphatype == 0)
        m->mats[m->nmats].blending = 1;
    m->mats[m->nmats].multitexture = 1;
    m->mats[m->nmats].uoffset = a->uoffset[0];
    m->mats[m->nmats].voffset = a->voffset[0];
    m->mats[m->nmats].utiling = a->utiling[0];
    m->mats[m->nmats].vtiling = a->vtiling[0];
    m->mats[m->nmats].unknown00 = 1;
    m->nmats++;
    // Retail bug: the defaults go to the next (empty) material, not to the
    // new one.
    m->mats[m->nmats].rgbgen.style = 0;
    m->mats[m->nmats].rgbgen.rate = 1.0f;
    m->mats[m->nmats].alphagen.style = 0;
    m->mats[m->nmats].alphagen.rate = 1.0f;
    m->mats[m->nmats].reflect[0] = 255;
    m->mats[m->nmats].reflect[1] = 255;
    m->mats[m->nmats].reflect[2] = 255;
    m->mats[m->nmats].reflecttype = 0;
    if (!a->subname[0])
        return m->nmats - 1;
    if (m->nmats >= 1000)
        return 0;
    memset(&m->mats[m->nmats], 0, sizeof(MATERIAL));
    strcpy(m->mats[m->nmats].name, a->subname);
    strcpy(m->mats[m->nmats].description, a->name);
    strcpy(m->mats[m->nmats].alphatexture, a->alpha[1]);
    if (strlen(a->alpha[1]))
        m->mats[m->nmats].alphatype = 2;
    else
        m->mats[m->nmats].alphatype = alphatype;
    strcpy(m->mats[m->nmats].texture, a->subname);
    m->mats[m->nmats].render = a->render;
    m->mats[m->nmats].physical = physical;
    m->mats[m->nmats].colortype = colortype;
    if (m->mats[m->nmats].alphatype == 1 || m->mats[m->nmats].alphatype == 2)
        m->mats[m->nmats].blending = 2;
    else if (m->mats[m->nmats].alphatype == 0)
        m->mats[m->nmats].blending = 1;
    m->mats[m->nmats].multitexture = MT_SECONDPASS;
    m->mats[m->nmats].uoffset = a->uoffset[1];
    m->mats[m->nmats].voffset = a->voffset[1];
    m->mats[m->nmats].utiling = a->utiling[1];
    m->mats[m->nmats].vtiling = a->vtiling[1];
    m->nmats++;
    return m->nmats - 2;
}
