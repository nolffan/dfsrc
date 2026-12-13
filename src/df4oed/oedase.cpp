// oedase.cpp -- the object editor: the mesh files of 3D Studio: the .asc
// file (3D Studio R4 ASCII) and the .ase file (3D Studio MAX ASCII
// export): the scene, the index of the objects of an .asc file and the
// reload of the mesh of a model.
// Reconstructed for dfsrc from df4oed.exe (0x4278f0..0x42ad90). The names
// of the file and of the functions are ours.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "oed.h"
#include "tokfile.h"

extern "C" {
TOKENS Tokenize(char *line);                            // 0x43fde0 (tokfile.cpp)
void *fmem_AllocNamed(int size, int unused1, int unused2, char *name); // 0x486bb0
void *fmem_Free(void *p);                               // 0x486d00
}
// Tokenize as the caller sees it (see tokfile.cpp).
typedef TOKENS *(*TOKENIZEFN)(TOKENS *out, char *line);

void ProgPump(void);                                    // 0x41fa00 (oedmodel.cpp)
void ProgOpen(void);                                    // 0x41fa10 (oedmodel.cpp)
void ProgText(const char *s);                           // 0x41fa20 (oedmodel.cpp)
void ProgReset(void);                                   // 0x41fa30 (oedmodel.cpp)
extern "C" int ParseTextFile(char *file, PARSEFN fn);   // 0x4403f0 (tokfile.cpp)

#pragma auto_inline(off)

// 0x4278f0: reads the mesh of the model m again from its .ase (or .asc)
// file. Returns 0, or the error of the reader.
int ReloadMesh(MODEL *m, float scale)
{
    ASESCENE scene;
    char path[80];
    int r;

    AseInit(&scene);
    if (m->attributes & 1) {
        sprintf(path, "%s.%s", m->name, "ase");
        r = ReadAse(&scene, path);
    } else {
        sprintf(path, "%s.%s", m->name, "asc");
        r = ReadAsc(&scene, path);
    }
    if (!r) {
        strcpy(path, m->name);
        ModelClear(m);
        strcpy(m->name, path);
        AseToModel(m, &scene, scale);
        AseFree(&scene);
    }
    return r;
}

// 0x4279d0
void AseObjClear(ASEOBJ *o)
{
    memset(o, 0, sizeof(*o));
}

// 0x4279e0
void AseObjFree(ASEOBJ *o)
{
    if (o->verts)
        fmem_Free(o->verts);
    if (o->tverts)
        fmem_Free(o->tverts);
    if (o->faces)
        fmem_Free(o->faces);
    AseObjClear(o);
}

// 0x427a30
void AseLightClear(ASELIGHT *m)
{
    memset(m, 0, sizeof(*m));
}

// 0x427a40
void AseInit(ASESCENE *s)
{
    memset(s, 0, sizeof(*s));
}

// 0x427a50
void AseFree(ASESCENE *s)
{
    int i;

    if (s->objects) {
        for (i = 0; i < s->nobjects; i++)
            AseObjFree(&s->objects[i]);
        fmem_Free(s->objects);
    }
    if (s->lights)
        fmem_Free(s->lights);
    if (s->mats)
        fmem_Free(s->mats);
    AseInit(s);
}

// 0x427ad0: reads the lines of f to the next line that is not empty and
// not "page". Returns its number (line counts the lines before it), or 0
// at the end of the file.
int AscNextLine(char *buf, FILE *f, int line)
{
    TOKENS tk;
    TOKENS tmp;

    while (fgets(buf, 700, f)) {
        *strchr(buf, '\n') = 0;
        line++;
        tk = *((TOKENIZEFN)Tokenize)(&tmp, buf);
        if (tk.count && _stricmp(tk.token[0], "page"))
            return line;
    }
    return 0;
}

// An object of the index of an .asc file.
typedef struct ASCENTRY {
    char name[36];              // +0x00
    int trimesh;                // +0x24, 1: "Tri-mesh"
    int line;                   // +0x28, of "Named Object:"
    int nlines;                 // +0x2c
    long pos;                   // +0x30, of the line after the name
    int unknown34;
} ASCENTRY;                     // 0x38 bytes

ASCENTRY g_AscIndex[750];                               // 0x983b48

// 0x427b60: makes the index of the objects of the .asc file f, sorted by
// name. Returns the number of the objects.
int AscIndex(FILE *f)
{
    char buf[700];
    TOKENS tk;
    TOKENS tmp;
    ASCENTRY t;
    ASCENTRY *e;
    int n;
    int line;
    int i, j;

    n = 0;
    line = 0;
    g_AscIndex[0].pos = ftell(f);
    if (fgets(buf, 700, f)) {
        e = g_AscIndex;
        do {
            *strchr(buf, '\n') = 0;
            line++;
            tk = *((TOKENIZEFN)Tokenize)(&tmp, buf);
            if (tk.count >= 3 && !_stricmp(tk.token[0], "Named")
                    && !_stricmp(tk.token[1], "Object:")) {
                e->line = line;
                strcpy(e->name, tk.token[2]);
                line = AscNextLine(buf, f, line);
                if (!line)
                    break;
                tk = *((TOKENIZEFN)Tokenize)(&tmp, buf);
                e->trimesh = !_stricmp(tk.token[1], "Tri-mesh");
                n++;
                e++;
            }
            e->pos = ftell(f);
        } while (fgets(buf, 700, f));
        if (n) {
            for (i = 0; i < n - 1; i++)
                g_AscIndex[i].nlines = g_AscIndex[i + 1].line - g_AscIndex[i].line;
            g_AscIndex[n - 1].nlines = line - g_AscIndex[n - 1].line;
        }
    }
    for (i = 1; i < n; i++) {
        for (j = i; j < n; j++) {
            if (_stricmp(g_AscIndex[i - 1].name, g_AscIndex[j].name) > 0) {
                t = g_AscIndex[i - 1];
                g_AscIndex[i - 1] = g_AscIndex[j];
                g_AscIndex[j] = t;
            }
        }
    }
    return n;
}

// 0x427dd0: reads the object of the .asc file f at its "Tri-mesh" line
// (nlines lines) into o: the vertices (x, y, z; u, v if "Mapped") and the
// faces.
int AscReadObject(ASEOBJ *o, FILE *f, int nlines)
{
    TOKENS tk;
    TOKENS tmp;
    char buf[700];
    char mat[256];
    int line;
    int mapped;
    int i, k;
    float x, y, z, u, v;
    int a, b, c, ab, bc, ca;

    mapped = 0;
    if (!fgets(buf, 700, f))
        return 1;
    *strchr(buf, '\n') = 0;
    *((TOKENIZEFN)Tokenize)(&tmp, buf);
    line = AscNextLine(buf, f, 1);
    tk = *((TOKENIZEFN)Tokenize)(&tmp, buf);
    o->nverts = atoi(tk.token[2]);
    o->ntverts = atoi(tk.token[2]);
    o->nfaces = atoi(tk.token[4]);
    o->verts = (VEC3 *)fmem_AllocNamed(o->nverts * sizeof(VEC3), 0x10, 0, "sobj->vert");
    o->tverts = (VEC3 *)fmem_AllocNamed(o->ntverts * sizeof(VEC3), 0x10, 0, "sobj->tvert");
    o->faces = (ASEOBJFACE *)fmem_AllocNamed(o->nfaces * sizeof(ASEOBJFACE), 0x10, 0, "sobj->face");
    memset(o->verts, 0, o->nverts * sizeof(VEC3));
    memset(o->tverts, 0, o->ntverts * sizeof(VEC3));
    memset(o->faces, 0, o->nfaces * sizeof(ASEOBJFACE));
    while (line < nlines) {
        if (!fgets(buf, 700, f))
            return 1;
        *strchr(buf, '\n') = 0;
        line++;
        tk = *((TOKENIZEFN)Tokenize)(&tmp, buf);
        if (!tk.count)
            continue;
        if (!_stricmp(tk.token[0], "mapped")) {
            mapped = 1;
        } else if (!_stricmp(tk.token[0], "vertex")) {
            for (i = 0; i < o->nverts; i++) {
                while (fgets(buf, 700, f)) {
                    *strchr(buf, '\n') = 0;
                    line++;
                    tk = *((TOKENIZEFN)Tokenize)(&tmp, buf);
                    if (tk.count && !strcmp(tk.token[0], "Vertex"))
                        break;
                }
                if (mapped) {
                    x = (float)atof(tk.token[2] + 2);
                    y = (float)atof(tk.token[3] + 2);
                    z = (float)atof(tk.token[4] + 2);
                    u = (float)atof(tk.token[5] + 2);
                    v = (float)atof(tk.token[6] + 2);
                } else {
                    x = (float)atof(tk.token[3]);
                    y = (float)atof(tk.token[5]);
                    z = (float)atof(tk.token[7]);
                    u = 0.0f;
                    v = 0.0f;
                }
                o->verts[i].x = -y;
                o->verts[i].y = x;
                o->verts[i].z = z;
                o->tverts[i].x = u;
                o->tverts[i].y = v;
            }
        } else if (!_stricmp(tk.token[0], "face")) {
            for (i = 0; i < o->nfaces; i++) {
                while (line < nlines) {
                    if (!tk.count) {
                        if (!fgets(buf, 700, f))
                            break;
                        *strchr(buf, '\n') = 0;
                        line++;
                        tk = *((TOKENIZEFN)Tokenize)(&tmp, buf);
                        continue;
                    }
                    if (!_stricmp(tk.token[0], "face")) {
                        if (atoi(tk.token[1]) != i)
                            break;
                        a = atoi(tk.token[2] + 2);
                        b = atoi(tk.token[3] + 2);
                        c = atoi(tk.token[4] + 2);
                        ab = atoi(tk.token[5] + 3);
                        bc = atoi(tk.token[6] + 3);
                        ca = atoi(tk.token[7] + 3);
                        o->faces[i].v[0] = a;
                        o->faces[i].v[1] = b;
                        o->faces[i].v[2] = c;
                        o->faces[i].v[3] = a;
                        o->faces[i].t[0] = a;
                        o->faces[i].t[1] = b;
                        o->faces[i].t[2] = c;
                        o->faces[i].t[3] = a;
                        o->faces[i].edge[0] = ab;
                        o->faces[i].edge[1] = bc;
                        o->faces[i].edge[2] = ca;
                        o->faces[i].edge[3] = ab;
                    } else if (!strncmp(tk.token[0], "Material", 8)) {
                        strcpy(mat, tk.token[0] + 10);
                    } else if (!strcmp(tk.token[0], "Smoothing:")) {
                        // Retail bug: each group is read from token 1.
                        o->faces[i].smooth = 0;
                        for (k = 1; k < tk.count; k++)
                            o->faces[i].smooth |= 1 << atoi(tk.token[1]);
                    }
                    if (!fgets(buf, 700, f))
                        break;
                    *strchr(buf, '\n') = 0;
                    line++;
                    tk = *((TOKENIZEFN)Tokenize)(&tmp, buf);
                }
            }
            return 1;
        }
    }
    return 1;
}

// 0x428640: reads the .asc file into the scene s. Returns 0, 1 if the
// file does not open, 3 if it has no mesh.
int ReadAsc(ASESCENE *s, char *file)
{
    FILE *f;
    ASEOBJ *o;
    int n, i;

    AseFree(s);
    f = fopen(file, "r");
    if (!f)
        return 1;
    n = AscIndex(f);
    s->nobjects = 0;
    for (i = 0; i < n; i++)
        if (g_AscIndex[i].trimesh == 1)
            s->nobjects++;
    // Retail bug: the file stays open.
    if (!s->nobjects)
        return 3;
    s->objects = (ASEOBJ *)fmem_AllocNamed(s->nobjects * sizeof(ASEOBJ), 0x10, 0, "subobj");
    for (i = 0; i < s->nobjects; i++)
        AseObjClear(&s->objects[i]);
    s->nobjects = 0;
    for (i = 0; i < n; i++) {
        if (g_AscIndex[i].trimesh == 1) {
            o = &s->objects[s->nobjects++];
            fseek(f, g_AscIndex[i].pos, SEEK_SET);
            AscReadObject(o, f, g_AscIndex[i].nlines);
            strcpy(o->name, g_AscIndex[i].name);
            o->trimesh = 1;
            s->flags |= o->flags;
        }
    }
    fclose(f);
    strcpy(s->name, file);
    for (i = 0; i < (int)strlen(file); i++) {
        if (s->name[i] == '.') {
            s->name[i] = 0;
            break;
        }
    }
    return 0;
}

// 0x4287d0: the name of the file of path, without its folders.
char *BaseName(char *path)
{
    int i;

    for (i = strlen(path) - 1; i >= 0; i--)
        if (path[i] == '\\')
            return path + i + 1;
    return path;
}

int g_AseDepth;                                         // 0x104961c, the depth of the braces

// 0x428810: counts the braces of a line of a .ase file.
void AseBraces(TOKENS *tk)
{
    int i;

    for (i = 0; i < tk->count; i++) {
        if (!_stricmp(tk->token[i], "{"))
            g_AseDepth++;
        else if (!_stricmp(tk->token[i], "}"))
            g_AseDepth--;
    }
}

// The sections of a .ase file at each depth of the braces.
#define SECT_GEOM       1       // *GEOMOBJECT, *HELPEROBJECT
#define SECT_TM         2       // *NODE_TM
#define SECT_MESH       3       // *MESH
#define SECT_MATLIST    4       // *MATERIAL_LIST
#define SECT_VERTS      5       // *MESH_VERTEX_LIST
#define SECT_FACES      6       // *MESH_FACE_LIST
#define SECT_TVERTS     7       // *MESH_TVERTLIST
#define SECT_TFACES     8       // *MESH_TFACELIST
#define SECT_MATERIAL   9       // *MATERIAL
#define SECT_SUBMAT     10      // *SUBMATERIAL
#define SECT_DIFFUSE    11      // *MAP_DIFFUSE
#define SECT_RGBMUL     12      // *MAP_CLASS "RGB Multiply"
#define SECT_CVERTS     13      // *MESH_CVERTLIST
#define SECT_CFACES     14      // *MESH_CFACELIST
#define SECT_OPACITY    15      // *MAP_OPACITY
#define SECT_LIGHT      16      // *LIGHTOBJECT
#define SECT_LIGHTSET   17      // *LIGHT_SETTINGS
#define SECT_LIGHTTM    18      // *NODE_TM of a light
#define SECT_WEIGHTS    19      // *MESH_WEIGHTS

// A material of a .ase file with its submaterials, as it is read.
typedef struct ASEMTLDEF {
    char name[0x20];            // +0x0000
    int used;                   // +0x0020, a face uses the material itself
    ASEMTL sub[64];             // +0x0024, sub[0] is also the material
    int index;                  // +0x3324, in ASESCENE.mats
    int subindex[64];           // +0x3328
} ASEMTLDEF;                    // 0x3428 bytes

int g_AseNumObjects;                                    // 0x983b40
ASELIGHT *g_AseLight;                                   // 0x983b44
int g_AseNumItems;                                      // 0x991608
ASEOBJ *g_AseObject;                                    // 0x99160c
int g_AseNumMats;                                       // 0x991610
ASESCENE *g_AseScene;                                   // 0x991614
ASEMTL g_AseMats[1024];                                 // 0x991618
ASEMTLDEF g_AseMtlDefs[512];                            // 0x9c4618
int g_AseNumLights;                                     // 0x1049618
int g_AseSect[5];                                       // 0x1049620
int g_AseMtl;                                           // 0x1049640
int g_AseSub;                                           // 0x1049644
int g_AseSubNo;                                         // 0x1049648
int g_AseMaxMtl;                                        // 0x104964c
int g_AseNumItems2;                                     // 0x1049650
int g_WarnParentless = 1;                               // 0x4b8bd4
int g_WarnSubmaterials = 1;                             // 0x4b8bd8

// 0x428870: the first pass of a .ase file: counts the objects and the
// lights, and keeps the names of the objects and their materials in the
// index. tk is 0 at the end of the file.
int AseCountLine(TOKENS *tk)
{
    if (!tk)
        return g_AseDepth != 0;
    if (g_AseDepth == 0) {
        g_AseSect[0] = 0;
        g_AseSect[1] = 0;
        g_AseSect[2] = 0;
        g_AseSect[3] = 0;
        g_AseSect[4] = 0;
        if (!_stricmp(tk->token[0], "*GEOMOBJECT") || !_stricmp(tk->token[0], "*HELPEROBJECT")) {
            g_AscIndex[g_AseNumItems2].trimesh = 1;
            g_AseSect[0] = SECT_GEOM;
            g_AseNumObjects++;
            g_AseNumItems2++;
        } else if (!_stricmp(tk->token[0], "*MATERIAL_LIST")) {
            g_AscIndex[g_AseNumItems2].trimesh = 2;
            g_AseSect[0] = SECT_MATLIST;
            g_AseNumItems2++;
        } else if (!_stricmp(tk->token[0], "*LIGHTOBJECT")) {
            g_AseSect[0] = SECT_LIGHT;
            g_AseNumLights++;
        } else if (*tk->token[0] == '*') {
            g_AscIndex[g_AseNumItems2].trimesh = 0;
            g_AseSect[0] = 0;
            g_AseNumItems2++;
        }
    } else if (g_AseDepth == 1) {
        g_AseSect[1] = 0;
        g_AseSect[2] = 0;
        g_AseSect[3] = 0;
        g_AseSect[4] = 0;
        if (g_AseSect[0] == SECT_GEOM) {
            if (!_stricmp(tk->token[0], "*MATERIAL_REF"))
                g_AscIndex[g_AseNumItems2 - 1].unknown34 = atoi(tk->token[1]);
            else if (!_stricmp(tk->token[0], "*NODE_NAME"))
                strcpy(g_AscIndex[g_AseNumItems2 - 1].name, tk->token[1]);
        }
    }
    AseBraces(tk);
    return 0;
}

// 0x428a90: the second pass of a .ase file: reads the objects (their
// nodes, meshes and bones), the materials and the lights. tk is 0 at the
// end of the file. The points and the matrices of 3ds max turn: x = -y,
// y = x.
int AseReadLine(TOKENS *tk)
{
    float x, y, z, t;
    VEC3 *v;
    ASEWEIGHT *w;
    ASEOBJFACE *f;
    DWORD *c;
    int r, g;
    int n;
    int i;

    if (!tk)
        return g_AseDepth != 0;
    if (g_AseDepth == 0) {
        g_AseSect[0] = 0;
        g_AseSect[1] = 0;
        g_AseSect[2] = 0;
        g_AseSect[3] = 0;
        g_AseSect[4] = 0;
        if (!_stricmp(tk->token[0], "*GEOMOBJECT") || !_stricmp(tk->token[0], "*HELPEROBJECT")) {
            g_AseSect[0] = SECT_GEOM;
            g_AseObject = &g_AseScene->objects[g_AseNumObjects];
            g_AseObject->bone = -1;
            g_AseNumObjects++;
            g_AseNumItems2++;
        } else if (!_stricmp(tk->token[0], "*MATERIAL_LIST")) {
            g_AseSect[0] = SECT_MATLIST;
            g_AseNumItems2++;
        } else if (!_stricmp(tk->token[0], "*LIGHTOBJECT")) {
            g_AseSect[0] = SECT_LIGHT;
            g_AseLight = &g_AseScene->lights[g_AseNumLights];
            g_AseNumLights++;
        } else if (*tk->token[0] == '*') {
            g_AseSect[0] = 0;
            g_AseNumItems2++;
        }
    } else if (g_AseDepth == 1) {
        g_AseSect[1] = 0;
        g_AseSect[2] = 0;
        g_AseSect[3] = 0;
        g_AseSect[4] = 0;
        if (g_AseSect[0] == SECT_GEOM) {
            if (!_stricmp(tk->token[0], "*NODE_NAME"))
                strcpy(g_AseObject->name, tk->token[1]);
            else if (!_stricmp(tk->token[0], "*NODE_PARENT"))
                strcpy(g_AseObject->parent, tk->token[1]);
            else if (!_stricmp(tk->token[0], "*NODE_BONENUMBER"))
                g_AseObject->bone = atoi(tk->token[1]);
            else if (!_stricmp(tk->token[0], "*MATERIAL_REF"))
                g_AseObject->matref = atoi(tk->token[1]);
            else if (!_stricmp(tk->token[0], "*MESH"))
                g_AseSect[1] = SECT_MESH;
            else if (!_stricmp(tk->token[0], "*NODE_TM"))
                g_AseSect[1] = SECT_TM;
        } else if (g_AseSect[0] == SECT_MATLIST) {
            if (!_stricmp(tk->token[0], "*MATERIAL")) {
                g_AseSect[1] = SECT_MATERIAL;
                g_AseMtl = atoi(tk->token[1]);
                if (g_AseMtl > g_AseMaxMtl)
                    g_AseMaxMtl = g_AseMtl;
                g_AseSub = 0;
            }
        } else if (g_AseSect[0] == SECT_LIGHT) {
            if (!_stricmp(tk->token[0], "*NODE_NAME"))
                strcpy(g_AseLight->name, tk->token[1]);
            else if (!_stricmp(tk->token[0], "*LIGHT_SETTINGS"))
                g_AseSect[1] = SECT_LIGHTSET;
            else if (!_stricmp(tk->token[0], "*NODE_TM"))
                g_AseSect[1] = SECT_LIGHTTM;
        }
    } else if (g_AseDepth == 2) {
        g_AseSect[2] = 0;
        g_AseSect[3] = 0;
        g_AseSect[4] = 0;
        if (g_AseSect[1] == SECT_MATERIAL) {
            if (!_stricmp(tk->token[0], "*MATERIAL_NAME")) {
                strncpy(g_AseMtlDefs[g_AseMtl].name, tk->token[1], 0x20);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].uoffset[0] = 0.0f;
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].voffset[0] = 0.0f;
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].utiling[0] = 1.0f;
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].vtiling[0] = 1.0f;
            } else if (!_stricmp(tk->token[0], "*MAP_DIFFUSE")) {
                g_AseSect[2] = SECT_DIFFUSE;
            } else if (!_stricmp(tk->token[0], "*MAP_OPACITY")) {
                g_AseSect[2] = SECT_OPACITY;
            } else if (!_stricmp(tk->token[0], "*SUBMATERIAL")) {
                g_AseSect[2] = SECT_SUBMAT;
                g_AseSub = atoi(tk->token[1]);
                // Retail bug: the submaterial 64 and up is kept; it writes
                // after the submaterials of the material.
                if (g_AseSub >= 64 && g_WarnSubmaterials) {
                    MessageBox(NULL, "Too many submaterials!", "model3ds", MB_OK);
                    g_WarnSubmaterials = 0;
                    return 1;
                }
            } else if (!_stricmp(tk->token[0], "*MATERIAL_TWOSIDED")) {
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].flags |= 1;
            }
        } else if (g_AseSect[1] == SECT_MESH) {
            if (!_stricmp(tk->token[0], "*MESH_NUMVERTEX")) {
                g_AseObject->nverts = atoi(tk->token[1]);
                g_AseObject->verts = (VEC3 *)fmem_AllocNamed(g_AseObject->nverts * sizeof(VEC3), 0x10, 0, "sobj->vert");
                memset(g_AseObject->verts, 0, g_AseObject->nverts * sizeof(VEC3));
                g_AseObject->weights = (ASEWEIGHT *)fmem_AllocNamed(g_AseObject->nverts * sizeof(ASEWEIGHT), 0x10, 0, "sobj->wvert");
                memset(g_AseObject->weights, 0, g_AseObject->nverts * sizeof(ASEWEIGHT));
                g_AseObject->nweights = g_AseObject->nverts;
            } else if (!_stricmp(tk->token[0], "*MESH_NUMTVERTEX")) {
                g_AseObject->ntverts = atoi(tk->token[1]);
                g_AseObject->tverts = (VEC3 *)fmem_AllocNamed(g_AseObject->ntverts * sizeof(VEC3), 0x10, 0, "sobj->tvert");
                memset(g_AseObject->tverts, 0, g_AseObject->ntverts * sizeof(VEC3));
            } else if (!_stricmp(tk->token[0], "*MESH_NUMFACES")) {
                g_AseObject->nfaces = atoi(tk->token[1]);
                g_AseObject->faces = (ASEOBJFACE *)fmem_AllocNamed(g_AseObject->nfaces * sizeof(ASEOBJFACE), 0x10, 0, "sobj->face");
                memset(g_AseObject->faces, 0, g_AseObject->nfaces * sizeof(ASEOBJFACE));
            } else if (!_stricmp(tk->token[0], "*MESH_NUMCVERTEX")) {
                g_AseObject->ncverts = atoi(tk->token[1]);
                g_AseObject->cverts = (DWORD *)fmem_AllocNamed(g_AseObject->ncverts * sizeof(DWORD), 0x10, 0, "sobj->cvert");
                memset(g_AseObject->cverts, 0, g_AseObject->ncverts * sizeof(DWORD));
            } else if (!_stricmp(tk->token[0], "*MESH_NUMCVFACES")) {
                g_AseObject->ncvfaces = atoi(tk->token[1]);
            } else if (!_stricmp(tk->token[0], "*MESH_VERTEX_LIST")) {
                g_AseSect[2] = SECT_VERTS;
            } else if (!_stricmp(tk->token[0], "*MESH_FACE_LIST")) {
                g_AseSect[2] = SECT_FACES;
            } else if (!_stricmp(tk->token[0], "*MESH_TVERTLIST")) {
                g_AseSect[2] = SECT_TVERTS;
            } else if (!_stricmp(tk->token[0], "*MESH_TFACELIST")) {
                g_AseSect[2] = SECT_TFACES;
            } else if (!_stricmp(tk->token[0], "*MESH_CVERTLIST")) {
                g_AseSect[2] = SECT_CVERTS;
            } else if (!_stricmp(tk->token[0], "*MESH_CFACELIST")) {
                g_AseSect[2] = SECT_CFACES;
            } else if (!_stricmp(tk->token[0], "*MESH_WEIGHTS")) {
                g_AseSect[2] = SECT_WEIGHTS;
                g_AseObject->flags = 1;
            }
        } else if (g_AseSect[1] == SECT_LIGHTSET) {
            if (!_stricmp(tk->token[0], "*LIGHT_COLOR")) {
                g_AseLight->color[0] = (float)atof(tk->token[1]);
                g_AseLight->color[1] = (float)atof(tk->token[2]);
                g_AseLight->color[2] = (float)atof(tk->token[3]);
            } else if (!_stricmp(tk->token[0], "*LIGHT_INTENS")) {
                g_AseLight->intens = (float)atof(tk->token[1]);
            } else if (!_stricmp(tk->token[0], "*LIGHT_ATTNSTART")) {
                g_AseLight->attnstart = (float)atof(tk->token[1]);
            } else if (!_stricmp(tk->token[0], "*LIGHT_ATTNEND")) {
                g_AseLight->attnend = (float)atof(tk->token[1]);
            }
        } else if (g_AseSect[1] == SECT_LIGHTTM) {
            if (!_stricmp(tk->token[0], "*TM_POS")) {
                x = (float)atof(tk->token[1]);
                y = (float)atof(tk->token[2]);
                z = (float)atof(tk->token[3]);
                t = x;
                x = -y;
                y = t;
                g_AseLight->pos.x = x;
                g_AseLight->pos.y = y;
                g_AseLight->pos.z = z;
            }
        } else if (g_AseSect[1] == SECT_TM) {
            if (!_stricmp(tk->token[0], "*TM_ROW0")) {
                x = (float)atof(tk->token[1]);
                y = (float)atof(tk->token[2]);
                z = (float)atof(tk->token[3]);
                t = x;
                x = -y;
                y = t;
                g_AseObject->tm0.x = x;
                g_AseObject->tm0.y = y;
                g_AseObject->tm0.z = z;
            } else if (!_stricmp(tk->token[0], "*TM_ROW1")) {
                x = (float)atof(tk->token[1]);
                y = (float)atof(tk->token[2]);
                z = (float)atof(tk->token[3]);
                t = x;
                x = -y;
                y = t;
                g_AseObject->tm1.x = -x;
                g_AseObject->tm1.y = -y;
                g_AseObject->tm1.z = -z;
            } else if (!_stricmp(tk->token[0], "*TM_ROW2")) {
                x = (float)atof(tk->token[1]);
                y = (float)atof(tk->token[2]);
                z = (float)atof(tk->token[3]);
                t = x;
                x = -y;
                y = t;
                g_AseObject->tm2.x = x;
                g_AseObject->tm2.y = y;
                g_AseObject->tm2.z = z;
            } else if (!_stricmp(tk->token[0], "*TM_ROW3")) {
                x = (float)atof(tk->token[1]);
                y = (float)atof(tk->token[2]);
                z = (float)atof(tk->token[3]);
                t = x;
                x = -y;
                y = t;
                g_AseObject->tm3.x = x;
                g_AseObject->tm3.y = y;
                g_AseObject->tm3.z = z;
            }
        }
    } else if (g_AseDepth == 3) {
        g_AseSect[4] = 0;
        if (g_AseSect[3] != SECT_RGBMUL)
            g_AseSect[3] = 0;
        if (g_AseSect[2] == SECT_DIFFUSE) {
            if (!_stricmp(tk->token[0], "*BITMAP")) {
                strcpy(g_AseMtlDefs[g_AseMtl].sub[g_AseSub].bitmap[0], BaseName(tk->token[1]));
            } else if (!_stricmp(tk->token[0], "*MAP_CLASS") && !_stricmp(tk->token[1], "RGB Multiply")) {
                g_AseSect[3] = SECT_RGBMUL;
            } else if (!_stricmp(tk->token[0], "*UVW_U_OFFSET")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].uoffset[0] = x;
            } else if (!_stricmp(tk->token[0], "*UVW_V_OFFSET")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].voffset[0] = x;
            } else if (!_stricmp(tk->token[0], "*UVW_U_TILING")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].utiling[0] = x;
            } else if (!_stricmp(tk->token[0], "*UVW_V_TILING")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].vtiling[0] = x;
            }
        } else if (g_AseSect[2] == SECT_OPACITY) {
            if (!_stricmp(tk->token[0], "*BITMAP")) {
                strcpy(g_AseMtlDefs[g_AseMtl].sub[g_AseSub].opacity[0], BaseName(tk->token[1]));
                if (!g_AseMtlDefs[g_AseMtl].sub[g_AseSub].bitmap[0][0])
                    strcpy(g_AseMtlDefs[g_AseMtl].sub[g_AseSub].bitmap[0], BaseName(tk->token[1]));
            } else if (!_stricmp(tk->token[0], "*MAP_CLASS") && !_stricmp(tk->token[1], "RGB Multiply")) {
                g_AseSect[3] = SECT_RGBMUL;
            }
        } else if (g_AseSect[2] == SECT_SUBMAT) {
            if (!_stricmp(tk->token[0], "*MATERIAL_NAME"))
                strcpy(g_AseMtlDefs[g_AseMtl].sub[g_AseSub].name, tk->token[1]);
            else if (!_stricmp(tk->token[0], "*MAP_DIFFUSE"))
                g_AseSect[3] = SECT_DIFFUSE;
            else if (!_stricmp(tk->token[0], "*MAP_OPACITY"))
                g_AseSect[3] = SECT_OPACITY;
            else if (!_stricmp(tk->token[0], "*MATERIAL_TWOSIDED"))
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].flags |= 1;
        } else if (g_AseSect[2] == SECT_VERTS) {
            if (!_stricmp(tk->token[0], "*MESH_VERTEX")) {
                v = &g_AseObject->verts[atoi(tk->token[1])];
                x = (float)atof(tk->token[2]);
                y = (float)atof(tk->token[3]);
                z = (float)atof(tk->token[4]);
                t = x;
                x = -y;
                y = t;
                v->x = x;
                v->y = y;
                v->z = z;
            }
        } else if (g_AseSect[2] == SECT_WEIGHTS) {
            if (!_stricmp(tk->token[0], "*MESH_WEIGHTSVERTEX")) {
                w = &g_AseObject->weights[atoi(tk->token[1])];
                w->bone[0] = (char)atoi(tk->token[2]);
                w->bone[1] = (char)atoi(tk->token[3]);
                w->bone[2] = (char)atoi(tk->token[4]);
                w->bone[3] = (char)atoi(tk->token[5]);
                if (w->bone[0] == -1 && w->bone[1] == -1 && w->bone[2] == -1
                        && w->bone[3] == -1 && g_WarnParentless) {
                    MessageBox(NULL, "Found parentless vert in physiqued ASE!!! Fix dat sheeeeet!!!", "WOOT!!", MB_OK);
                    g_WarnParentless = 0;
                }
                w->weight[0] = (float)atof(tk->token[6]);
                w->weight[1] = (float)atof(tk->token[7]);
                w->weight[2] = (float)atof(tk->token[8]);
                w->weight[3] = (float)atof(tk->token[9]);
            }
        } else if (g_AseSect[2] == SECT_TVERTS) {
            if (!_stricmp(tk->token[0], "*MESH_TVERT")) {
                v = &g_AseObject->tverts[atoi(tk->token[1])];
                v->x = (float)atof(tk->token[2]);
                v->y = (float)atof(tk->token[3]);
                v->z = (float)atof(tk->token[4]);
            }
        } else if (g_AseSect[2] == SECT_FACES) {
            if (!_stricmp(tk->token[0], "*MESH_FACE")) {
                f = &g_AseObject->faces[atoi(tk->token[1])];
                f->v[0] = atoi(tk->token[3]);
                f->v[1] = atoi(tk->token[5]);
                f->v[2] = atoi(tk->token[7]);
                f->v[3] = f->v[0];
                f->edge[0] = atoi(tk->token[9]);
                f->edge[1] = atoi(tk->token[11]);
                f->edge[2] = atoi(tk->token[13]);
                f->edge[3] = f->edge[0];
                n = tk->count - 17;
                for (i = 0; i < n; i++)
                    f->smooth |= 1 << atoi(tk->token[15 + i]);
                f->mtlid = atoi(tk->token[tk->count - 1]);
            }
        } else if (g_AseSect[2] == SECT_TFACES) {
            if (!_stricmp(tk->token[0], "*MESH_TFACE")) {
                f = &g_AseObject->faces[atoi(tk->token[1])];
                f->t[0] = atoi(tk->token[2]);
                f->t[1] = atoi(tk->token[3]);
                f->t[2] = atoi(tk->token[4]);
                f->t[3] = f->t[0];
            }
        } else if (g_AseSect[2] == SECT_CVERTS) {
            if (!_stricmp(tk->token[0], "*MESH_VERTCOL")) {
                c = &g_AseObject->cverts[atoi(tk->token[1])];
                r = (int)(atof(tk->token[2]) * 255.0);
                g = (int)(atof(tk->token[3]) * 255.0);
                *c = (((r << 8) + g) << 8) - (int)(atof(tk->token[4]) * -255.0);
            }
        } else if (g_AseSect[2] == SECT_CFACES) {
            if (!_stricmp(tk->token[0], "*MESH_CFACE")) {
                f = &g_AseObject->faces[atoi(tk->token[1])];
                f->c[0] = atoi(tk->token[2]);
                f->c[1] = atoi(tk->token[3]);
                f->c[2] = atoi(tk->token[4]);
            }
        }
    } else if (g_AseDepth == 4) {
        if (g_AseSect[4] != SECT_RGBMUL)
            g_AseSect[4] = 0;
        if (g_AseSect[3] == SECT_DIFFUSE) {
            if (!_stricmp(tk->token[0], "*BITMAP")) {
                strcpy(g_AseMtlDefs[g_AseMtl].sub[g_AseSub].bitmap[0], BaseName(tk->token[1]));
            } else if (!_stricmp(tk->token[0], "*UVW_U_OFFSET")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].uoffset[0] = x;
            } else if (!_stricmp(tk->token[0], "*UVW_V_OFFSET")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].voffset[0] = x;
            } else if (!_stricmp(tk->token[0], "*UVW_U_TILING")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].utiling[0] = x;
            } else if (!_stricmp(tk->token[0], "*UVW_V_TILING")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].vtiling[0] = x;
            } else if (!_stricmp(tk->token[0], "*MAP_CLASS") && !_stricmp(tk->token[1], "RGB Multiply")) {
                g_AseSect[4] = SECT_RGBMUL;
            }
        } else if (g_AseSect[3] == SECT_OPACITY) {
            if (!_stricmp(tk->token[0], "*BITMAP")) {
                strcpy(g_AseMtlDefs[g_AseMtl].sub[g_AseSub].opacity[0], BaseName(tk->token[1]));
                if (!g_AseMtlDefs[g_AseMtl].sub[g_AseSub].bitmap[0][0])
                    strcpy(g_AseMtlDefs[g_AseMtl].sub[g_AseSub].bitmap[0], BaseName(tk->token[1]));
            } else if (!_stricmp(tk->token[0], "*MAP_CLASS") && !_stricmp(tk->token[1], "RGB Multiply")) {
                g_AseSect[4] = SECT_RGBMUL;
            }
        } else if (g_AseSect[3] == SECT_RGBMUL) {
            if (!_stricmp(tk->token[0], "*MAP_SUBNO")) {
                g_AseSubNo = atoi(tk->token[1]);
            } else if (!_stricmp(tk->token[0], "*BITMAP")) {
                if (g_AseSect[2] == SECT_DIFFUSE) {
                    strcpy(g_AseMtlDefs[g_AseMtl].sub[g_AseSub].bitmap[g_AseSubNo], BaseName(tk->token[1]));
                    g_AseMtlDefs[g_AseMtl].sub[g_AseSub].mapflags |= 2;
                } else if (g_AseSect[2] == SECT_OPACITY) {
                    strcpy(g_AseMtlDefs[g_AseMtl].sub[g_AseSub].opacity[g_AseSubNo], BaseName(tk->token[1]));
                }
            } else if (!_stricmp(tk->token[0], "*UVW_U_OFFSET")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].uoffset[g_AseSubNo] = x;
            } else if (!_stricmp(tk->token[0], "*UVW_V_OFFSET")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].voffset[g_AseSubNo] = x;
            } else if (!_stricmp(tk->token[0], "*UVW_U_TILING")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].utiling[g_AseSubNo] = x;
            } else if (!_stricmp(tk->token[0], "*UVW_V_TILING")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].vtiling[g_AseSubNo] = x;
            }
        }
    } else if (g_AseDepth == 5) {
        if (g_AseSect[4] == SECT_RGBMUL) {
            if (!_stricmp(tk->token[0], "*MAP_SUBNO")) {
                g_AseSubNo = atoi(tk->token[1]);
            } else if (!_stricmp(tk->token[0], "*BITMAP")) {
                if (g_AseSect[3] == SECT_DIFFUSE) {
                    strcpy(g_AseMtlDefs[g_AseMtl].sub[g_AseSub].bitmap[g_AseSubNo], BaseName(tk->token[1]));
                    g_AseMtlDefs[g_AseMtl].sub[g_AseSub].mapflags |= 2;
                } else if (g_AseSect[3] == SECT_OPACITY) {
                    strcpy(g_AseMtlDefs[g_AseMtl].sub[g_AseSub].opacity[g_AseSubNo], BaseName(tk->token[1]));
                }
            } else if (!_stricmp(tk->token[0], "*UVW_U_OFFSET")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].uoffset[g_AseSubNo] = x;
            } else if (!_stricmp(tk->token[0], "*UVW_V_OFFSET")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].voffset[g_AseSubNo] = x;
            } else if (!_stricmp(tk->token[0], "*UVW_U_TILING")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].utiling[g_AseSubNo] = x;
            } else if (!_stricmp(tk->token[0], "*UVW_V_TILING")) {
                x = (float)atof(tk->token[1]);
                g_AseMtlDefs[g_AseMtl].sub[g_AseSub].vtiling[g_AseSubNo] = x;
            }
        }
    }
    AseBraces(tk);
    return 0;
}

// 0x42a910: reads the .ase file into the scene s: a first pass counts the
// objects and the lights, a second pass reads them; then the materials
// that the faces use are put in the list of the scene. Returns 3 when the
// file has no objects, else 0 (retail: xor eax,eax before the ret; our
// source had no return at the end, so the result was what eax held).
int ReadAse(ASESCENE *s, char *file)
{
    char buf[256];
    ASEMTLDEF *d;
    ASEOBJFACE *f;
    int nsub;
    int i, j;

    ProgOpen();
    ProgReset();
    ProgText("Parsing MAX file");
    ProgPump();
    memset(g_AseMtlDefs, 0, sizeof(g_AseMtlDefs));
    AseFree(s);
    g_AseScene = s;
    g_AseDepth = 0;
    g_AseNumItems2 = 0;
    g_AseNumObjects = 0;
    g_AseNumLights = 0;
    ParseTextFile(file, (PARSEFN)AseCountLine);
    g_AseNumItems = g_AseNumItems2;
    s->nobjects = g_AseNumObjects;
    if (!s->nobjects)
        return 3;
    s->objects = (ASEOBJ *)fmem_AllocNamed(s->nobjects * sizeof(ASEOBJ), 0x10, 0, "subobj");
    for (i = 0; i < s->nobjects; i++)
        AseObjClear(&s->objects[i]);
    s->nlights = g_AseNumLights;
    s->lights = (ASELIGHT *)fmem_AllocNamed(g_AseNumLights * sizeof(ASELIGHT), 0x10, 0, "light");
    for (i = 0; i < s->nlights; i++)
        AseLightClear(&s->lights[i]);
    g_AseDepth = 0;
    g_AseNumItems2 = 0;
    g_AseNumObjects = 0;
    g_AseNumLights = 0;
    g_AseMaxMtl = 0;
    g_WarnParentless = 1;
    g_WarnSubmaterials = 1;
    ParseTextFile(file, (PARSEFN)AseReadLine);
    g_WarnParentless = 1;
    for (i = 0; i < s->nobjects; i++)
        s->flags |= s->objects[i].flags;
    for (i = 0; i < s->nobjects; i++) {
        d = &g_AseMtlDefs[s->objects[i].matref];
        for (j = 0; j < s->objects[i].nfaces; j++) {
            if (d->sub[s->objects[i].faces[j].mtlid].name[0])
                d->sub[s->objects[i].faces[j].mtlid].used = 1;
            else
                d->used = 1;
        }
    }
    for (i = 0; i <= g_AseMaxMtl; i++) {
        d = &g_AseMtlDefs[i];
        nsub = 0;
        if (d->used) {
            g_AseMats[g_AseNumMats] = d->sub[0];
            strcpy(g_AseMats[g_AseNumMats].name, d->name);
            d->index = g_AseNumMats;
            g_AseNumMats++;
        }
        for (j = 0; j < 64; j++) {
            if (d->sub[j].used) {
                g_AseMats[g_AseNumMats] = d->sub[j];
                d->subindex[j] = g_AseNumMats;
                g_AseNumMats++;
                nsub++;
            }
        }
        if (nsub) {
            sprintf(buf, "Material: \"%s\"  %ld submaterials", d->name, nsub);
            ProgText(buf);
        } else if (d->used) {
            sprintf(buf, "Material: \"%s\"", d->name);
            ProgText(buf);
        }
    }
    s->nmats = g_AseNumMats;
    s->mats = (ASEMTL *)fmem_AllocNamed(g_AseNumMats * sizeof(ASEMTL), 0x10, 0, "submat");
    memcpy(s->mats, g_AseMats, s->nmats * sizeof(ASEMTL));
    for (i = 0; i < s->nobjects; i++) {
        d = &g_AseMtlDefs[s->objects[i].matref];
        for (j = 0; j < s->objects[i].nfaces; j++) {
            f = &s->objects[i].faces[j];
            if (d->sub[f->mtlid].name[0])
                f->mat = d->subindex[f->mtlid];
            else
                f->mat = d->index;
        }
    }
    ProgPump();
    s->unknown4c |= 1;
    return 0;
}
