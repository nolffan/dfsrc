// rendutil.cpp -- the renderer, small parts: the meshes of the GRM models
// ("xxx") and the clip rectangle. Reconstructed for dfsrc from dfbhd.exe
// (0x4f8500..0x4f8ec0). The name of the file is ours.

#include <stdlib.h>
#include <string.h>
#include <d3dx8math.h>
#include "render1.h"
#include "tokfile.h"

RECT g_RendRect;                                             // 0xb79e28

extern "C" {
int file_ExistsEx(char *name);                               // 0x564200 (nlib.h)
int file_FileSizeEx(char *name);                             // 0x5646d0 (nlib.h)
int file_RawLoaderEx(char *name, void *buf);                 // 0x564b30 (nlib.h)
}

char g_MeshNames[64][0x20];                                  // 0xb79230
int g_NumMeshNames;                                          // 0xb79a30
char g_MeshLine[1004];                                       // 0xb79a34
TOKENS g_MeshTokens;                                         // 0xb79e38
D3DXMATRIX g_Unknownb79eb8;                                  // 0xb79eb8, the projection (texcache.cpp, ocean.cpp)

// 0x4f80a0: the words of a line of a mesh file (tokfile.cpp's Tokenize
// without the comments; a method that does not use this).
TOKENS GRMMESH::Tokens(char *line)
{
    int i;
    int n;
    int start;
    int quote;
    char *p;

    g_MeshTokens.count = 0;
    if (line) {
        n = strlen(line);
        if (n) {
            if (n > 1000)
                n = 1000;
            for (i = 0; i < n; i++)
                g_MeshLine[i] = line[i];
            g_MeshLine[i] = 0;
            quote = 0;
            start = 1;
            for (i = 0; i <= n; i++) {
                p = &g_MeshLine[i];
                if ((*p == ' ' || *p == ',' || *p == '\t') && !quote) {
                    *p = 0;
                    start = 1;
                } else if (*p == '"' && !quote) {
                    quote = 1;
                    start = quote;
                    *p = 0;
                } else if (*p == '"') {
                    quote = 0;
                    start = 1;
                    *p = 0;
                } else {
                    if (start)
                        g_MeshTokens.token[g_MeshTokens.count++] = p;
                    start = 0;
                }
                if (g_MeshTokens.count >= 30)
                    break;
            }
        }
    }
    return g_MeshTokens;
}

// 0x4f81a0: reads a text file of the mesh line by line (CR LF). The test
// of the loop comes after e = p (this keeps the loop unrotated, as in
// retail). near: retail keeps data in esi for the end of the loop (it loads
// it again after the copy of the tokens); ours reads it from its slot at
// the end and the return of an error. Tried in wave 2: volatile err.
int GRMMESH::LoadText(char *name)
{
    int size;
    int err;
    int line;
    char *data, *p, *e, *end;
    TOKENS tokens;

    if (!file_ExistsEx(name))
        return 1;
    size = file_FileSizeEx(name);
    if (size == -1)
        return 1;
    data = (char *)malloc(size);
    if (!data)
        return 2;
    file_RawLoaderEx(name, data);
    p = data;
    end = data + size;
    err = 0;
    line = 1;
    while (1) {
        e = p;
        if (p >= end)
            break;
        while (!(*e == '\r' && e[1] == '\n')) {
            if (e >= end) {
                e--;
                break;
            }
            e++;
        }
        *e = 0;
        tokens = Tokens(p);
        p = e + 2;
        if (tokens.count && tokens.token[0][0] != '/')
            err = ParseLine(&tokens, line);
        line++;
        if (err) {
            free(data);
            return err;
        }
    }
    err = ParseLine(0, line);
    free(data);
    return err;
}

// 0x4f82f0: the mesh from its text file; the faces and the entries of
// the parts get the numbers of their names.
int GRMMESH::Load(char *name)
{
    GRMPART *p;
    int i, j, k, n;
    int err;

    params[0] = 0.35f;
    params[1] = 0.5f;
    params[2] = 0.65f;
    params[3] = 0.5f;
    params[4] = 0.04f;
    params[5] = 0.06f;
    params[6] = 0.03f;
    params[7] = 0.01f;
    err = LoadText(name);
    if (err)
        return err;
    CollectNames();
    for (i = 0; i < buf[0].unknown08; i++) {
        ((GRMFACE *)buf[0].data)[i].id = 0;
        for (k = 0; k < g_NumMeshNames; k++) {
            if (!_stricmp(((GRMFACE *)buf[0].data)[i].name, g_MeshNames[k]))
                ((GRMFACE *)buf[0].data)[i].id = k;
        }
    }
    for (n = 0; n < buf[2].unknown08; n++) {
        p = &((GRMPART *)buf[2].data)[n];
        for (j = 0; j < p->numentries; j++) {
            for (k = 0; k < g_NumMeshNames; k++) {
                if (!_stricmp(p->entries[j].name, g_MeshNames[k])) {
                    p->entries[j].id = k;
                    break;
                }
            }
        }
    }
    return 0;
}

// 0x4f8500: the names of the entries of all parts, each once ("xxx" is
// the first).
// near: retail stores g_NumMeshNames = 1 as an immediate within the copy
// of "xxx", keeps 0 in ebx, and loads g_NumMeshNames again at the head of
// the name loop; ours keeps it in eax from the store. Tried: the store
// before strcpy, a volatile read in the loop test (both worse). Wave 6:
// break and `if (k == g_NumMeshNames)`, a found flag, `>=` with the
// increment as a separate statement (no better).
void GRMMESH::CollectNames()
{
    GRMPART *p;
    char *name;
    int i, j, k;

    strcpy(g_MeshNames[0], "xxx");
    g_NumMeshNames = 1;
    for (i = 0; i < buf[2].unknown08; i++) {
        p = &((GRMPART *)buf[2].data)[i];
        for (j = 0; j < p->numentries; j++) {
            name = p->entries[j].name;
            for (k = 0; k < g_NumMeshNames; k++) {
                if (!_stricmp(name, g_MeshNames[k]))
                    goto found;
            }
            strcpy(g_MeshNames[g_NumMeshNames++], name);
found:
            ;
        }
    }
}

// 0x4f8610: the parts of the two names (-1: none; each takes the other
// when it has none).
void GRMMESH::FindParts(char *a, char *b)
{
    int i;

    part1 = part0 = -1;
    for (i = 0; i < buf[2].unknown08; i++) {
        if (!_stricmp(((GRMPART *)buf[2].data)[i].name, a))
            part0 = i;
        if (!_stricmp(((GRMPART *)buf[2].data)[i].name, b))
            part1 = i;
    }
    if (part0 == -1)
        part0 = part1;
    if (part1 == -1)
        part1 = part0;
}

// The entry of the part with the id of a face, or 0.
static GRMPARTENTRY *FindEntry(GRMPART *p, char id)
{
    int i;

    for (i = 0; i < p->numentries; i++) {
        if (p->entries[i].id == id)
            return &p->entries[i];
    }
    return 0;
}

// 0x4f86c0: the texture place of a face, moved by the entries of its id
// in the two parts (part0 by 1 - t, part1 by t).
void GRMMESH::FaceUV(GRMFACE *f, float *u, float *v, float t)
{
    GRMPARTENTRY *e;
    float du = 0;
    float dv;
    char id;

    *u = f->u;
    *v = f->v;
    id = f->id;
    dv = 0;
    if (id) {
        if (part0 >= 0) {
            e = FindEntry(&((GRMPART *)buf[2].data)[part0], id);
            if (e) {
                du = (1.0f - t) * e->u;
                dv = (1.0f - t) * e->v;
            }
        }
        if (part1 >= 0) {
            e = FindEntry(&((GRMPART *)buf[2].data)[part1], id);
            if (e) {
                du += t * e->u;
                dv = t * e->v + dv;
            }
        }
    }
    *u += du;
    *v += dv;
}

// 0x4f87d0
void GRMMESH::SetUnknown378(float a, float b)
{
    unknown378 = a;
    unknown37c = b;
}

// 0x4f87f0
void SetRendRect(RECT *r)
{
    g_RendRect = *r;
}

// The corners of a vertex of the screen (z 0.5, rhw 1, a grey colour).
#define EYEVERT(c, px, py, tu, tv, su, sv) \
    (c).x = (px); \
    (c).y = (py); \
    (c).z = 0.5f; \
    (c).rhw = 1.0f; \
    (c).diffuse = 0xff808080; \
    (c).specular = 0; \
    (c).u0 = (tu); \
    (c).v0 = (tv); \
    (c).u1 = (su); \
    (c).v1 = (sv)

// 0x4f8820: the eyes into the render target of the size of g_RendRect.
// Pass 1 (else 0): a grey background, then the triangles of the mesh with
// the eye texture (1) or the base texture (0). Pass 0 then adds the two
// pupils (params 0, 1 and 2, 3; the half size is params 4, 5), moved by
// where the eyes look (unknown378, unknown37c). near: retail keeps the
// first two faces in esi and edi and loads t again for each call (ours
// keeps t in edi); the stack slots of the vertices.
void GRMMESH::DrawEyes(float t, int pass)
{
    int i;
    GRMFACE *f0, *f1, *f2;
    float u0, v0, u1, v1, u2, v2;
    float a, b;
    int x0, y0, x1, y1;
    GVERTEXDATA v[4];
    GVERTEXDATA va;
    GVERTEXDATA vb;
    float pos[4];
    float uv[4];
    GVERTEXDATA vc;

    if (pass)
        Ghw_SelectMaterial(eyemat, 0x700000);
    else
        Ghw_SelectMaterial(mat, 0x700000);
    pos[0] = 0.0f;
    pos[1] = 0.0f;
    pos[2] = (float)g_RendRect.right;
    pos[3] = (float)g_RendRect.bottom;
    uv[0] = 0.0f;
    uv[1] = 0.0f;
    uv[2] = 1.0f;
    uv[3] = 1.0f;
    Ghw_SetColor(GColor(0xe0808080));
    Ghw_SetZ(0.5f);
    Ghw_DrawRect(uv, pos);
    Ghw_SetColor(GColor(0xff808080));
    for (i = 0; i < buf[1].unknown08; i++) {
        f0 = &((GRMFACE *)buf[0].data)[((GRMPOINT *)buf[1].data)[i].face[0]];
        f1 = &((GRMFACE *)buf[0].data)[((GRMPOINT *)buf[1].data)[i].face[1]];
        f2 = &((GRMFACE *)buf[0].data)[((GRMPOINT *)buf[1].data)[i].face[2]];
        FaceUV(f0, &u0, &v0, t);
        FaceUV(f1, &u1, &v1, t);
        FaceUV(f2, &u2, &v2, t);
        EYEVERT(va, (float)(int)(g_RendRect.right * u0), (float)(int)(g_RendRect.bottom * v0), f0->u, f0->v, 0.0f, 0.0f);
        v[0] = va;
        EYEVERT(vb, (float)(int)(g_RendRect.right * u1), (float)(int)(g_RendRect.bottom * v1), f1->u, f1->v, 0.0f, 0.0f);
        v[1] = vb;
        EYEVERT(vc, (float)(int)(g_RendRect.right * u2), (float)(int)(g_RendRect.bottom * v2), f2->u, f2->v, 0.0f, 0.0f);
        v[2] = vc;
        Ghw_DrawPrimitive(D3DPT_TRIANGLELIST, (GVERTEX *)v, 3);
    }
    if (pass)
        return;

    Ghw_SelectMaterial(mat324, 0x700000);
    GetTickCount();
    a = unknown378;
    b = unknown37c;
    u0 = a + params[0] - params[4];
    v0 = b + params[1] - params[5];
    u1 = params[4] + params[0] + a;
    v1 = params[5] + params[1] + b;
    x0 = (int)(g_RendRect.right * u0);
    y0 = (int)(g_RendRect.bottom * v0);
    x1 = (int)(g_RendRect.right * u1);
    y1 = (int)(g_RendRect.bottom * v1);
    EYEVERT(vc, (float)x0, (float)y0, u0, v0, 0.0f, 0.0f);
    v[0] = vc;
    EYEVERT(vc, (float)x1, (float)y0, u1, v0, 1.0f, 0.0f);
    v[1] = vc;
    EYEVERT(vc, (float)x0, (float)y1, u0, v1, 0.0f, 1.0f);
    v[2] = vc;
    EYEVERT(vc, (float)x1, (float)y1, u1, v1, 1.0f, 1.0f);
    v[3] = vc;
    Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)v, 4);

    u0 = a + params[2] - params[4];
    v0 = b + params[3] - params[5];
    u1 = params[4] + params[2] + a;
    v1 = b + params[5] + params[3];
    x0 = (int)(g_RendRect.right * u0);
    y0 = (int)(g_RendRect.bottom * v0);
    x1 = (int)(g_RendRect.right * u1);
    y1 = (int)(g_RendRect.bottom * v1);
    EYEVERT(vc, (float)x0, (float)y0, u0, v0, 0.0f, 0.0f);
    v[0] = vc;
    EYEVERT(vc, (float)x1, (float)y0, u1, v0, 1.0f, 0.0f);
    v[1] = vc;
    EYEVERT(vc, (float)x0, (float)y1, u0, v1, 0.0f, 1.0f);
    v[2] = vc;
    EYEVERT(vc, (float)x1, (float)y1, u1, v1, 1.0f, 1.0f);
    v[3] = vc;
    Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)v, 4);
}
