// oedase.cpp -- the object editor: the mesh files of 3D Studio: the .asc
// file (3D Studio R4 ASCII) and the .ase file (3D Studio MAX ASCII
// export): the scene, the index of the objects of an .asc file and the
// reload of the mesh of a model.
// Reconstructed for dfsrc from df4oed.exe (0x4278f0..0x42a910). The names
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
void AseMatClear(ASEMATDEF *m)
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
    if (s->mats)
        fmem_Free(s->mats);
    if (s->unknown58)
        fmem_Free(s->unknown58);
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
