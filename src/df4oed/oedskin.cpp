// oedskin.cpp -- the skinned meshes of the object editor: the vertices
// have four bones and four weights; the export cuts a mesh into groups of
// triangles that use at most 16 bones each (SplitSkin).
// Reconstructed for dfsrc from df4oed.exe (0x401000..0x401680), the first
// object of the image. The name of the file is ours.

#include <string.h>
#include <d3d8.h>

// A vertex of a skinned mesh (0x78 bytes).
struct OEDVERT {
    char unknown00[0x30];
    int bone[4];                    // +0x30, -1: none
    float weight[4];                // +0x40, the largest first
    char unknown50[0x78 - 0x50];
};

// A group of triangles of one skinned mesh (0x5c bytes).
struct SKINGROUP {
    OEDVERT *verts;                 // +0x00
    WORD *tris;                     // +0x04, three indices each
    int ntris;                      // +0x08
    int nverts;                     // +0x0c
    int nbones;                     // +0x10
    int ndone;                      // +0x14, the triangles copied
    int nvdone;                     // +0x18, the vertices copied
    int bones[16];                  // +0x1c
};

// 0x401000
void InitSkinGroup(SKINGROUP *g)
{
    int i;

    g->verts = 0;
    g->tris = 0;
    g->ntris = 0;
    g->nbones = 0;
    for (i = 0; i < 16; i++)
        g->bones[i] = -1;
}

// 0x401030
void FreeSkinGroup(SKINGROUP *g)
{
    if (g->verts)
        delete g->verts;
    if (g->tris)
        delete g->tris;
    g->verts = 0;
    g->tris = 0;
    g->ntris = -1;
    g->nverts = -1;
}

#pragma auto_inline(off)
// 0x401070: the index of a bone in the group, or -1.
int FindSkinBone(SKINGROUP *g, int bone)
{
    int i;

    for (i = 0; i < g->nbones; i++)
        if (g->bones[i] == bone)
            return i;
    return -1;
}

// 0x4010a0: adds a bone to the group; its index.
int AddSkinBone(SKINGROUP *g, int bone)
{
    int i;

    i = FindSkinBone(g, bone);
    if (i == -1) {
        g->bones[g->nbones] = bone;
        i = g->nbones++;
    }
    return i;
}

// 0x4010d0: the different bones of a vertex (out: four, -1 after them).
int GetVertBones(OEDVERT *v, int *out)
{
    int n;
    int i, j;

    out[0] = out[1] = out[2] = out[3] = -1;
    n = 0;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++)
            if (out[j] == v->bone[i])
                goto next;
        out[n++] = v->bone[i];
next:
        ;
    }
    return n;
}

#pragma auto_inline(on)

// 0x401140: out = the 3x3 part of m * v.
void TransformNormal(D3DMATRIX *m, D3DVECTOR *v, D3DVECTOR *out)
{
    D3DVECTOR r;

    r.x = m->_11 * v->x + m->_21 * v->y + m->_31 * v->z;
    r.y = m->_12 * v->x + m->_22 * v->y + m->_32 * v->z;
    r.z = m->_13 * v->x + m->_23 * v->y + m->_33 * v->z;
    *out = r;
}

// Swaps two bones of a vertex and their weights (the weights as bits).
// 0x4011c0: cuts a skinned mesh into groups of at most 16 bones (64
// groups at most; a triangle that fits in none is left out). Sorts the
// weights of each vertex first. Each group gets its triangles and its
// vertices, with the indices and the bones made local. The number of
// groups.
int SplitSkin(OEDVERT *verts, WORD *tris, int nverts, int ntris, SKINGROUP *groups)
{
    SKINGROUP **trigroup;
    SKINGROUP **vertgroup;
    int *remap;
    SKINGROUP *g;
    int ngroups;
    int i, j, k, n, missing;
    int swaps;
    int f, b;
    int bones[12];
    int index[12];
    int map[256];

    for (i = 0; i < nverts; i++) {
        do {
            swaps = 0;
            if (verts[i].weight[0] < verts[i].weight[1]) {
                b = verts[i].bone[0];
                f = *(int *)&verts[i].weight[0];
                *(int *)&verts[i].weight[0] = *(int *)&verts[i].weight[1];
                *(int *)&verts[i].weight[1] = f;
                verts[i].bone[0] = verts[i].bone[1];
                verts[i].bone[1] = b;
                swaps = 1;
            }
            if (verts[i].weight[1] < verts[i].weight[2]) {
                f = *(int *)&verts[i].weight[1];
                b = verts[i].bone[1];
                *(int *)&verts[i].weight[1] = *(int *)&verts[i].weight[2];
                verts[i].bone[1] = verts[i].bone[2];
                verts[i].bone[2] = b;
                *(int *)&verts[i].weight[2] = f;
                swaps++;
            }
            if (verts[i].weight[2] < verts[i].weight[3]) {
                f = *(int *)&verts[i].weight[2];
                b = verts[i].bone[2];
                *(int *)&verts[i].weight[2] = *(int *)&verts[i].weight[3];
                verts[i].bone[2] = verts[i].bone[3];
                verts[i].bone[3] = b;
                *(int *)&verts[i].weight[3] = f;
                swaps++;
            }
        } while (swaps);
    }
    trigroup = new SKINGROUP *[ntris];
    vertgroup = new SKINGROUP *[nverts];
    remap = new int[nverts];
    ngroups = 0;
    for (i = 0; i < ntris; i++) {
        for (j = 0; j < 12; j++)
            bones[j] = -1;
        for (j = 0; j < 12; j++)
            index[j] = -1;
        n = GetVertBones(&verts[tris[i * 3]], bones);
        n += GetVertBones(&verts[tris[i * 3 + 1]], bones + n);
        n += GetVertBones(&verts[tris[i * 3 + 2]], bones + n);
        j = 0;
        g = groups;
        do {
            missing = 0;
            if (g->nbones == 0)
                ngroups++;
            for (k = 0; k < n; k++) {
                index[k] = FindSkinBone(g, bones[k]);
                if (index[k] == -1)
                    missing++;
            }
            if (g->nbones + missing <= 16)
                goto found;
            g++;
        } while (++j < 64);
        continue;
found:
        for (k = 0; k < n; k++)
            if (index[k] == -1)
                index[k] = AddSkinBone(g, bones[k]);
        g->ntris++;
        trigroup[i] = g;
    }
    for (i = 0; i < ntris; i++) {
        g = trigroup[i];
        if (!g->tris) {
            g->tris = new WORD[g->ntris * 3];
            g->ndone = 0;
        }
        g->tris[g->ndone * 3] = tris[i * 3];
        g->tris[g->ndone * 3 + 1] = tris[i * 3 + 1];
        g->tris[g->ndone * 3 + 2] = tris[i * 3 + 2];
        g->ndone++;
    }
    for (i = 0; i < ngroups; i++) {
        g = &groups[i];
        for (k = 0; k < g->ntris; k++) {
            vertgroup[g->tris[k * 3]] = g;
            vertgroup[g->tris[k * 3 + 1]] = g;
            vertgroup[g->tris[k * 3 + 2]] = g;
        }
        g->nverts = 0;
        for (k = 0; k < nverts; k++)
            if (vertgroup[k] == g)
                g->nverts++;
        g->verts = new OEDVERT[g->nverts];
        g->nvdone = 0;
        for (k = 0; k < nverts; k++) {
            if (vertgroup[k] == g) {
                g->verts[g->nvdone] = verts[k];
                remap[k] = g->nvdone;
                g->nvdone++;
            }
        }
        for (k = 0; k < g->ntris; k++) {
            g->tris[k * 3] = (WORD)remap[g->tris[k * 3]];
            g->tris[k * 3 + 1] = (WORD)remap[g->tris[k * 3 + 1]];
            g->tris[k * 3 + 2] = (WORD)remap[g->tris[k * 3 + 2]];
        }
        for (k = 0; k < 255; k++)
            map[k] = -1;
        for (k = 0; k < g->nbones; k++)
            map[g->bones[k]] = k;
        for (k = 0; k < g->nverts; k++) {
            g->verts[k].bone[0] = map[g->verts[k].bone[0]];
            g->verts[k].bone[1] = map[g->verts[k].bone[1]];
            g->verts[k].bone[2] = map[g->verts[k].bone[2]];
            g->verts[k].bone[3] = map[g->verts[k].bone[3]];
        }
    }
    delete trigroup;
    delete vertgroup;
    delete remap;
    return ngroups;
}
