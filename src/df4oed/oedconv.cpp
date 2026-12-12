// oedconv.cpp -- the object editor: the materials of a model (the list of
// the materials that the triangles use, the sequences of textures, the
// removal of a material) and the conversion of a .ase scene to a model.
// Reconstructed for dfsrc from df4oed.exe (0x421d40..0x425730). The names
// of the file and of the functions are ours.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "oed.h"

int model_AddMaterial(MODEL *m, char *name, ASEFACE *f, int unused,
                      int physical, int colortype, int alphatype); // 0x420a00 (oedmodel.cpp)
void ProgPump(void);                                    // 0x41fa00 (oedmodel.cpp)
void ProgOpen(void);                                    // 0x41fa10
void ProgText(const char *s);                           // 0x41fa20
void ProgClose(void);                                   // 0x41fa40
BOOL ProgIsOpen(void);                                  // 0x41fa50
void PartClear(OEDPART *p);                             // 0x4200a0
void ObjectClear(OEDOBJECT *o);                         // 0x4200b0
void BindVerts(MODEL *m);                               // 0x420270
struct HULL;
BOOL HullIsConvex(HULL *h);                             // 0x420590
void ModelPolyFrames(MODEL *m);                         // 0x420860
void AsePhysiqueToModel(MODEL *m, ASESCENE *s, float scale); // 0x449460
extern "C" {
void *fmem_AllocNamed(int size, int align, int unused, char *name); // 0x486bb0
}

// A box of a bone (oedmodel.cpp).
typedef struct BONEBOX {
    int bone0;                  // +0x00
    int bone1;                  // +0x04
    int two;                    // +0x08, 1: "#nn#nn"
    float xmin, xmax;           // +0x0c
    float ymin, ymax;           // +0x14
    float zmin, zmax;           // +0x1c
} BONEBOX;                      // 0x24 bytes
extern BONEBOX g_BoneBoxes[1000];                       // 0x5aa498 (oedmodel.cpp)
extern int g_NumBoneBoxes;                              // 0x5b3138 (oedmodel.cpp)

char g_ConvText[256];                                   // 0x5b3140
int g_SubObjects[1000][1000];                           // 0x5b3240, [0]: the count, then the .ase objects

#pragma auto_inline(off)

// The data of the dialog of a sequence of textures: the materials
// name00, name01, ... (or nameA, nameB, ...).
typedef struct TEXSEQ {
    char name[0x80];            // +0x000, the start of the texture names
    char desc[0x80];            // +0x080, the start of the descriptions ("": name)
    int count;                  // +0x100, up to 99
    int letters;                // +0x104, A, B, ... (else 00, 01, ...)
    int tga;                    // +0x108, .tga (else .pcx)
    int first;                  // +0x10c
} TEXSEQ;

// 0x421d40: makes the list of the materials of the model again from the
// .ase materials of its triangles, and the boxes of the materials and of
// their tree lights.
void ModelMaterials(MODEL *m)
{
    MATERIAL *mat;
    OEDOBJECT *o;
    OEDPOLY *p;
    VEC3 *v;
    int i, j, k, n;

    for (i = 0; i < m->nmats; i++)
        m->mats[i].unknown00 = 0;
    for (i = 0; i < m->nobjects; i++) {
        for (j = 0; j < m->objects[i].npolys; j++) {
            p = &m->objects[i].polys[j];
            model_AddMaterial(m, m->asemats[p->asemat].bitmap, (ASEFACE *)p, 0, 0, 2, 0);
        }
    }
    for (i = 0; i < m->nobjects; i++) {
        for (j = 0; j < m->objects[i].npolys; j++) {
            p = &m->objects[i].polys[j];
            m->objects[i].polys[j].mat = model_AddMaterial(m, m->asemats[p->asemat].bitmap, (ASEFACE *)p, 0, 0, 0, 0);
        }
    }
    for (i = 0; i < m->nmats; i++) {
        mat = &m->mats[i];
        // Retail bug: z of the boxes is not set.
        mat->bmin.x = 9999999.0f;
        mat->bmin.y = 9999999.0f;
        mat->bmax.x = -9999999.0f;
        mat->bmax.y = -9999999.0f;
        for (j = 0; j < 32; j++) {
            mat->treemin[j].x = 9999999.0f;
            mat->treemin[j].y = 9999999.0f;
            mat->treemax[j].x = -9999999.0f;
            mat->treemax[j].y = -9999999.0f;
        }
        mat->treelights = 0;
    }
    for (i = 0; i < m->nobjects; i++) {
        o = &m->objects[i];
        for (j = 0; j < o->npolys; j++) {
            p = &o->polys[j];
            mat = &m->mats[p->mat];
            n = -1;
            for (k = 0; k < mat->treelights; k++) {
                if (mat->treeids[k] == p->treeid) {
                    n = k;
                    break;
                }
            }
            if (n == -1) {
                if (mat->treelights >= 32)
                    continue;
                n = mat->treelights++;
                mat->treeids[n] = p->treeid;
            }
            p->tree = n;
            for (k = 0; k < 3; k++) {
                v = &m->objects[i].verts[p->v[k]].pos;
                if (v->x < mat->bmin.x)
                    mat->bmin.x = v->x;
                if (v->y < mat->bmin.y)
                    mat->bmin.y = v->y;
                if (v->z < mat->bmin.z)
                    mat->bmin.z = v->z;
                if (v->x > mat->bmax.x)
                    mat->bmax.x = v->x;
                if (v->y > mat->bmax.y)
                    mat->bmax.y = v->y;
                if (v->z > mat->bmax.z)
                    mat->bmax.z = v->z;
                if (v->x < mat->treemin[n].x)
                    mat->treemin[n].x = v->x;
                if (v->y < mat->treemin[n].y)
                    mat->treemin[n].y = v->y;
                if (v->z < mat->treemin[n].z)
                    mat->treemin[n].z = v->z;
                if (v->x > mat->treemax[n].x)
                    mat->treemax[n].x = v->x;
                if (v->y > mat->treemax[n].y)
                    mat->treemax[n].y = v->y;
                if (v->z > mat->treemax[n].z)
                    mat->treemax[n].z = v->z;
            }
        }
    }
    for (i = 0; i < m->nmats; i++) {
        mat = &m->mats[i];
        mat->center.x = (mat->bmin.x + mat->bmax.x) * 0.5f;
        mat->center.y = (mat->bmin.y + mat->bmax.y) * 0.5f;
        mat->center.z = (mat->bmin.z + mat->bmax.z) * 0.5f;
        for (j = 0; j < mat->treelights; j++) {
            mat->treecenter[j].x = (mat->treemax[j].x + mat->treemin[j].x) * 0.5f;
            mat->treecenter[j].y = (mat->treemax[j].y + mat->treemin[j].y) * 0.5f;
            mat->treecenter[j].z = (mat->treemax[j].z + mat->treemin[j].z) * 0.5f;
        }
    }
}

// 0x422200: adds the materials of the sequence s to the model m, each a
// copy of tmpl with its texture.
void AddTexSequence(TEXSEQ *s, MODEL *m, MATERIAL *tmpl)
{
    char ext[5];
    char letter[4];
    char name[32];
    MATERIAL *mat;
    int i;

    if (s->count >= 99)
        s->count = 99;
    if (!s->tga)
        strcpy(ext, ".pcx");
    else
        strcpy(ext, ".tga");
    if (s->count > 0) {
        for (i = s->first; i < s->first + s->count; i++) {
            if (m->nmats >= 1000)
                break;
            m->mats[m->nmats] = *tmpl;
            if (s->letters) {
                letter[0] = 'A' + i;
                letter[1] = 0;
                sprintf(name, "%s%s%s", s->name, letter, ext);
                sprintf(m->mats[m->nmats].description, "%s%s", s->desc[0] ? s->desc : s->name, letter);
            } else {
                sprintf(name, "%s%02i%s", s->name, i, ext);
                sprintf(m->mats[m->nmats].description, "%s%02i", s->desc[0] ? s->desc : s->name, i);
            }
            name[31] = 0;
            strcpy(m->mats[m->nmats].name, name);
            strcpy(m->mats[m->nmats].alphatexture, name);
            strcpy(m->mats[m->nmats].texture, name);
            m->mats[m->nmats].animframes = 0;
            m->mats[m->nmats].animseq = 0;
            m->mats[m->nmats].animtime = 0;
            m->nmats++;
        }
    } else {
        m->mats[m->nmats] = *tmpl;
        sprintf(name, "%s%s", s->name, ext);
        sprintf(m->mats[m->nmats].description, "%s", s->name);
        name[31] = 0;
        strcpy(m->mats[m->nmats].name, name);
        strcpy(m->mats[m->nmats].alphatexture, name);
        strcpy(m->mats[m->nmats].texture, name);
        m->mats[m->nmats].animframes = 0;
        m->mats[m->nmats].animseq = 0;
        m->mats[m->nmats].animtime = 0;
        m->nmats++;
    }
    ModelMaterials(m);
}

// 0x422520: removes the material i of the model m (with its second pass,
// or the material of which it is the second pass).
void DeleteMaterial(MODEL *m, int i)
{
    int n;

    if (i < 0 || i >= m->nmats)
        return;
    n = 2;
    if (m->mats[i].multitexture & MT_SECONDPASS)
        i--;
    else if (!(m->mats[i + 1].multitexture & MT_SECONDPASS))
        n = 1;
    for (; i < m->nmats - n; i++)
        m->mats[i] = m->mats[i + n];
    m->nmats -= n;
    memset(&m->mats[m->nmats], 0, n * sizeof(MATERIAL));
    ModelMaterials(m);
}

#define UPPER(c) ((c) >= 'a' && (c) <= 'z' ? (c) - 0x20 : (c))

// 0x422600: makes the model m from the .ase scene s, with the factor
// scale. The names of the .ase objects tell what they are: "nn..." is a
// part of the object nn, "_" a center point, "~" an attach point, "#nn"
// (or "#nn#nn") a bone box, "UP" an up point, "LPnn" a light, and a
// letter of "CBLDO" and a capital letter a part (the collision boxes).
void AseToModel(MODEL *m, ASESCENE *s, float scale)
{
    char num[4];
    char c0, c1;
    ASEOBJ *a;
    ASEOBJFACE *f;
    OEDOBJECT *o;
    OEDPOINT *pt;
    OEDPOINT tp;
    OEDPART *part;
    OEDPART tpart;
    OEDUP *up;
    OEDUP tup;
    OEDLIGHT *l;
    OEDLIGHT tl;
    BONEBOX *b;
    VEC3 sum, v, e1, e2, n, d3;
    float len, dist, r, r2, d;
    int *grp;
    int error;
    int delay;
    int voff, toff;
    int sorted;
    int nplanes, last, found;
    int len2, idx;
    int i, j, k;
    char *name;

    error = 0;
    delay = 200;
    if (s->flags) {
        AsePhysiqueToModel(m, s, scale);
        return;
    }
    ProgOpen();
    ProgText("Converting to internal format...");
    ProgPump();
    memset(g_SubObjects, 0, sizeof(g_SubObjects));
    g_NumBoneBoxes = 0;
    for (i = 0; i < s->nobjects; i++) {
        if (strlen(s->objects[i].name) > 30) {
            sprintf(g_ConvText, "ERROR!  Exceeded maximum name length for MAX object!");
            ProgText(g_ConvText);
            sprintf(g_ConvText, "----> \"%s\"", s->objects[i].name);
            ProgText(g_ConvText);
            error = 1;
        }
    }

    // Count the objects, the points, the parts.
    for (i = 0; i < s->nobjects; i++) {
        a = &s->objects[i];
        c0 = UPPER(a->name[0]);
        c1 = UPPER(a->name[1]);
        if (c0 == '_') {
            m->ncenters++;
        } else if (c0 == '~') {
            m->nattach++;
        } else if (c0 == '#') {
            g_NumBoneBoxes++;
        } else if (c0 == '!') {
        } else if (c0 >= '0' && c0 <= '9') {
            c1 = a->name[2];
            a->name[2] = 0;
            k = atoi(s->objects[i].name);
            s->objects[i].name[2] = c1;
            grp = g_SubObjects[k - 1];
            grp[0]++;
            g_SubObjects[k - 1][grp[0]] = i;
            if (grp[0] >= 1000) {
                sprintf(g_ConvText, "ERROR!  Exceeded maximum MAX objects for subobject %ld!", k);
                ProgText(g_ConvText);
                error = 1;
            }
            if (k > m->nobjects)
                m->nobjects = k;
        } else if (strchr("CBLDO", c0)) {
            if (c1 >= 'A' && c1 <= 'Z' && _strnicmp(a->name, "Bip", 3))
                m->nparts++;
        } else if (c0 == 'U') {
            m->nups++;
        }
    }
    sprintf(g_ConvText, "Num Center Points: %ld", m->ncenters);
    ProgText(g_ConvText);
    sprintf(g_ConvText, "Num Attach Points: %ld", m->nattach);
    ProgText(g_ConvText);
    sprintf(g_ConvText, "Num Stretch Boxes: %ld", g_NumBoneBoxes);
    ProgText(g_ConvText);
    ProgPump();
    for (i = 1; i - 1 < m->nobjects; i++) {
        if (!g_SubObjects[i - 1][0]) {
            sprintf(g_ConvText, "SubObject %02ld:    ERROR!  No MAX object exists!", i);
            error = 1;
        } else {
            sprintf(g_ConvText, "SubObject %02ld:    %ld MAX objects", i, g_SubObjects[i - 1][0]);
        }
        ProgText(g_ConvText);
        delay += 10;
    }
    ProgPump();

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

    // The objects: the .ase objects "nn..." of each.
    for (i = 0; i < m->nobjects; i++) {
        o = &m->objects[i];
        grp = g_SubObjects[i];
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
        // Retail bug: the sizes are those of the last .ase object.
        memset(o->verts, 0, a->nverts * sizeof(OEDVERT));
        memset(o->uvs, 0, a->ntverts * 8);
        memset(o->polys, 0, a->nfaces * sizeof(OEDPOLY));
        memset(o->uvs2, 0, a->ncvfaces * 12);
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
                o->verts[o->nverts].bone0 = i;
                o->verts[o->nverts].bone1 = i;
                o->verts[o->nverts].bound = 0;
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
                o->polys[o->npolys].treeid = a - s->objects;
                o->npolys++;
            }
            if (o->uvs2) {
                if (a->ncvfaces) {
                    for (k = 0; k < a->nfaces; k++) {
                        o->uvs2[o->nuvs2][0] = a->cverts[a->faces[k].c[0]];
                        o->uvs2[o->nuvs2][1] = a->cverts[a->faces[k].c[1]];
                        o->uvs2[o->nuvs2][2] = a->cverts[a->faces[k].c[2]];
                        o->nuvs2++;
                    }
                } else {
                    for (k = 0; k < a->nfaces; k++) {
                        o->uvs2[o->nuvs2][0] = 0x80000000;
                        o->uvs2[o->nuvs2][1] = 0;
                        o->uvs2[o->nuvs2][2] = 0;
                        o->nuvs2++;
                    }
                }
            }
            voff += a->nverts;
            toff += a->ntverts;
        }
    }
    ProgPump();

    // The attach points.
    m->nattach = 0;
    for (i = 0; i < s->nobjects; i++) {
        a = &s->objects[i];
        if (a->name[0] != '~')
            continue;
        pt = &m->attach[m->nattach++];
        strcpy(pt->name, a->name);
        sum.x = 0.0f;
        sum.y = 0.0f;
        sum.z = 0.0f;
        for (k = 0; k < a->nverts; k++) {
            sum.x += scale * a->verts[k].x;
            sum.y += scale * a->verts[k].y;
            sum.z += scale * a->verts[k].z;
        }
        pt->pos.x = sum.x / (float)a->nverts;
        pt->pos.y = sum.y / (float)a->nverts;
        pt->pos.z = sum.z / (float)a->nverts;
    }
    for (i = 0; i < m->nattach - 1; i++) {
        for (j = i + 1; j < m->nattach; j++) {
            if (_stricmp(m->attach[i].name, m->attach[j].name) > 0) {
                tp = m->attach[i];
                m->attach[i] = m->attach[j];
                m->attach[j] = tp;
            }
        }
    }

    // The parts.
    m->nparts = 0;
    for (i = 0; i < s->nobjects; i++) {
        c0 = UPPER(s->objects[i].name[0]);
        c1 = UPPER(s->objects[i].name[1]);
        if (!strchr("CBLDO", c0) || c1 < 'A' || c1 > 'Z'
                || !_strnicmp(s->objects[i].name, "Bip", 3))
            continue;
        part = &m->parts[m->nparts];
        a = &s->objects[i];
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
            sprintf(g_ConvText, "ERROR! Bad collision box: %s", s->objects[i].name);
            ProgText(g_ConvText);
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
                    sprintf(g_ConvText, "ERROR! Bad OP box: %s", s->objects[i].name);
                    ProgText(g_ConvText);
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
            v.x = scale * a->verts[k].x;
            v.y = scale * a->verts[k].y;
            v.z = scale * a->verts[k].z;
            v.x -= part->center.x;
            v.y -= part->center.y;
            v.z -= part->center.z;
            dist = (float)sqrt(v.z * v.z + v.y * v.y + v.x * v.x);
            if (dist > r)
                r = dist;
        }
        part->radius = r;
        r = 0.0f;
        for (k = 0; k < a->nverts; k++) {
            v.x = scale * a->verts[k].x;
            v.y = scale * a->verts[k].y;
            v.x -= part->center.x;
            v.y -= part->center.y;
            dist = (float)sqrt(v.y * v.y + v.x * v.x);
            if (dist > r)
                r = dist;
        }
        part->xmax = part->xmin = part->center.x;
        part->ymax = part->ymin = part->center.y;
        part->radius2d = r;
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
            e1.x = a->verts[f->v[1]].x - a->verts[f->v[0]].x;
            e1.y = a->verts[f->v[1]].y - a->verts[f->v[0]].y;
            e1.z = a->verts[f->v[1]].z - a->verts[f->v[0]].z;
            e2.x = a->verts[f->v[2]].x - a->verts[f->v[0]].x;
            e2.y = a->verts[f->v[2]].y - a->verts[f->v[0]].y;
            e2.z = a->verts[f->v[2]].z - a->verts[f->v[0]].z;
            n.x = e1.y * e2.z - e1.z * e2.y;
            n.y = e1.z * e2.x - e1.x * e2.z;
            n.z = e1.x * e2.y - e1.y * e2.x;
            len = (float)sqrt(n.z * n.z + n.y * n.y + n.x * n.x);
            f->plane = 0;
            if (len <= 0.0001)
                continue;
            n.x /= len;
            n.y /= len;
            n.z /= len;
            d = -(n.z * a->verts[f->v[0]].z + n.y * a->verts[f->v[0]].y + n.x * a->verts[f->v[0]].x);
            d *= scale;
            found = 0;
            for (k = 0; k < nplanes; k++) {
                if (fabs(part->planes[k].n.x - n.x) <= 0.005
                        && fabs(part->planes[k].n.y - n.y) <= 0.005
                        && fabs(part->planes[k].n.z - n.z) <= 0.005
                        && fabs(part->planes[k].d - d) <= 0.03) {
                    f->plane = k;
                    last = k;
                    found = 1;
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
        part->nplanes = nplanes;
        if (part->type == 4) {
            tpart.planes[0] = part->planes[0];
            part->planes[0] = part->planes[last];
            part->planes[last] = tpart.planes[0];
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
    do {
        sorted = 1;
        for (i = 0; i < m->nparts - 1; i++) {
            if (m->parts[i].object > m->parts[i + 1].object) {
                tpart = m->parts[i];
                m->parts[i] = m->parts[i + 1];
                m->parts[i + 1] = tpart;
                sorted = 0;
            }
        }
    } while (!sorted);

    // The center points.
    m->ncenters = 0;
    for (i = 0; i < s->nobjects; i++) {
        a = &s->objects[i];
        if (a->name[0] != '_')
            continue;
        pt = &m->centers[m->ncenters++];
        strcpy(pt->name, a->name);
        sum.x = 0.0f;
        sum.y = 0.0f;
        sum.z = 0.0f;
        for (k = 0; k < a->nverts; k++) {
            sum.x += scale * a->verts[k].x;
            sum.y += scale * a->verts[k].y;
            sum.z += scale * a->verts[k].z;
        }
        pt->pos.x = sum.x / (float)a->nverts;
        pt->pos.y = sum.y / (float)a->nverts;
        pt->pos.z = sum.z / (float)a->nverts;
        memcpy(pt->axis, &a->tm1, sizeof(pt->axis));
        pt->axis[0].Normalize();
        pt->axis[1].Normalize();
        pt->axis[2].Normalize();
    }
    for (i = 0; i < m->ncenters - 1; i++) {
        for (j = i + 1; j < m->ncenters; j++) {
            if (strcmp(m->centers[i].name, m->centers[j].name) > 0) {
                tp = m->centers[i];
                m->centers[i] = m->centers[j];
                m->centers[j] = tp;
            }
        }
    }

    // The bone boxes.
    g_NumBoneBoxes = 0;
    for (i = 0; i < s->nobjects; i++) {
        a = &s->objects[i];
        if (a->name[0] != '#' || !a->nverts)
            continue;
        b = &g_BoneBoxes[g_NumBoneBoxes++];
        num[0] = s->objects[i].name[1];
        num[1] = s->objects[i].name[2];
        num[2] = 0;
        b->bone0 = atoi(num) - 1;
        name = s->objects[i].name;
        if (name[3] == '#') {
            num[0] = name[4];
            num[1] = name[5];
            num[2] = 0;
            b->bone1 = atoi(num) - 1;
            b->two = 1;
        } else {
            b->bone1 = b->bone0;
            b->two = 0;
        }
        b->xmin = a->verts[0].x;
        b->xmax = a->verts[0].x;
        b->ymin = a->verts[0].y;
        b->ymax = a->verts[0].y;
        b->zmin = a->verts[0].z;
        b->zmax = a->verts[0].z;
        for (k = 1; k < a->nverts; k++) {
            if (a->verts[k].x < b->xmin)
                b->xmin = a->verts[k].x;
            if (a->verts[k].x > b->xmax)
                b->xmax = a->verts[k].x;
            if (a->verts[k].y < b->ymin)
                b->ymin = a->verts[k].y;
            if (a->verts[k].y > b->ymax)
                b->ymax = a->verts[k].y;
            if (a->verts[k].z < b->zmin)
                b->zmin = a->verts[k].z;
            if (a->verts[k].z > b->zmax)
                b->zmax = a->verts[k].z;
        }
        b->xmin = scale * b->xmin;
        b->xmax = scale * b->xmax;
        b->ymin = scale * b->ymin;
        b->ymax = scale * b->ymax;
        b->zmin = scale * b->zmin;
        b->zmax = scale * b->zmax;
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

    // The lights ("LPnn").
    m->nlights = 0;
    m->lights = (OEDLIGHT *)fmem_AllocNamed(s->nlights * sizeof(OEDLIGHT), 0x10, 0, "model, light");
    memset(m->lights, 0, s->nlights * sizeof(OEDLIGHT));
    k = 0;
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
        j = atoi(num) - 1;
        l = &m->lights[k];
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
        l->number = j;
        k++;
        if (k > m->nlights)
            m->nlights = k;
    }
    for (i = 0; i < m->nlights - 1; i++) {
        for (j = i + 1; j < m->nlights; j++) {
            if (strcmp(m->lights[i].name, m->lights[j].name) > 0) {
                tl = m->lights[i];
                m->lights[i] = m->lights[j];
                m->lights[j] = tl;
            }
        }
    }

    // A model without a center point gets one: the middle of the
    // vertices in x and y, their lowest z.
    if (!m->ncenters) {
        sum.x = 0.0f;
        sum.y = 0.0f;
        sum.z = 256.0f;
        k = 0;
        m->ncenters = 1;
        m->centers = (OEDPOINT *)fmem_AllocNamed(sizeof(OEDPOINT), 0x10, 0, "model, cent");
        memset(m->centers, 0, m->ncenters * sizeof(OEDPOINT));
        for (i = 0; i < m->nobjects; i++) {
            if (m->objects[i].nverts > 0) {
                k += m->objects[i].nverts;
                for (j = 0; j < m->objects[i].nverts; j++) {
                    sum.x += m->objects[i].verts[j].pos.x;
                    sum.y += m->objects[i].verts[j].pos.y;
                    if (sum.z > m->objects[i].verts[j].pos.z)
                        sum.z = m->objects[i].verts[j].pos.z;
                }
            }
        }
        m->centers[0].pos.x = sum.x / (float)k;
        m->centers[0].pos.y = sum.y / (float)k;
        m->centers[0].pos.z = sum.z;
    }

    // Everything relative to the first center point.
    d3 = m->centers[0].pos;
    for (i = 0; i < m->nobjects; i++) {
        for (j = 0; j < m->objects[i].nverts; j++) {
            m->objects[i].verts[j].pos.x -= d3.x;
            m->objects[i].verts[j].pos.y -= d3.y;
            m->objects[i].verts[j].pos.z -= d3.z;
        }
    }
    for (i = 0; i < m->nattach; i++) {
        m->attach[i].pos.x -= d3.x;
        m->attach[i].pos.y -= d3.y;
        m->attach[i].pos.z -= d3.z;
    }
    for (i = 0; i < m->nparts; i++) {
        part = &m->parts[i];
        m->parts[i].center.x -= d3.x;
        m->parts[i].center.y -= d3.y;
        m->parts[i].center.z -= d3.z;
        m->parts[i].xmin -= d3.x;
        m->parts[i].xmax -= d3.x;
        m->parts[i].ymin -= d3.y;
        m->parts[i].ymax -= d3.y;
        m->parts[i].zmin -= d3.z;
        m->parts[i].zmax -= d3.z;
        for (j = 0; j < m->parts[i].nplanes; j++)
            m->parts[i].planes[j].d += d3.x * m->parts[i].planes[j].n.x
                + d3.z * m->parts[i].planes[j].n.z + d3.y * m->parts[i].planes[j].n.y;
        for (j = 0; j < m->parts[i].nverts; j++) {
            m->parts[i].verts[j].pos.x -= d3.x;
            m->parts[i].verts[j].pos.y -= d3.y;
            m->parts[i].verts[j].pos.z -= d3.z;
        }
    }
    for (i = 0; i < m->ncenters; i++) {
        m->centers[i].pos.x -= d3.x;
        m->centers[i].pos.y -= d3.y;
        m->centers[i].pos.z -= d3.z;
    }
    for (i = 0; i < m->nups; i++) {
        m->ups[i].pos.x -= d3.x;
        m->ups[i].pos.y -= d3.y;
        m->ups[i].pos.z -= d3.z;
    }
    for (i = 0; i < m->nlights; i++) {
        m->lights[i].pos.x -= d3.x;
        m->lights[i].pos.y -= d3.y;
        m->lights[i].pos.z -= d3.z;
    }
    for (i = 0; i < g_NumBoneBoxes; i++) {
        g_BoneBoxes[i].xmin -= d3.x;
        g_BoneBoxes[i].xmax -= d3.x;
        g_BoneBoxes[i].ymin -= d3.y;
        g_BoneBoxes[i].ymax -= d3.y;
        g_BoneBoxes[i].zmin -= d3.z;
        g_BoneBoxes[i].zmax -= d3.z;
    }

    // The radii of the model.
    m->radius = 0.0f;
    m->radius2d = 0.0f;
    m->unknown6c = 0;
    for (i = 0; i < m->nobjects; i++) {
        for (j = 0; j < m->objects[i].nverts; j++) {
            v = m->objects[i].verts[j].pos;
            r = (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
            if (r > m->radius)
                m->radius = r;
            v = m->objects[i].verts[j].pos;
            r2 = (float)sqrt(v.x * v.x + v.y * v.y);
            if (r2 > m->radius2d)
                m->radius2d = r2;
        }
    }
    ModelMaterials(m);
    BindVerts(m);
    for (i = 0; i < m->nobjects; i++)
        m->objects[i].nparts = 0;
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
