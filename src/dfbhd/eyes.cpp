// eyes.cpp -- the meshes of the GRM models (GRMMESH, render1.h): their
// .MDT and .TGA files, the eyes (eyelimits, eyetexture) and the base
// texture. Reconstructed for dfsrc from dfbhd.exe (0x4f75e0..0x4f8500).
// The name of the file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "render1.h"
#include "tokfile.h"
#include <shlwapi.h>

// The initialiser 0x4f75e0 is only `ret` (a class with an empty
// constructor; not known yet).
struct EYESUNKNOWN {
    int unknown00;
    EYESUNKNOWN() {}
};
EYESUNKNOWN g_EyesUnknown;                                   // (0x4f75e0)

// 0x4f75f0
GRMMESH::GRMMESH()
{
    name[0] = 0;
    tex = 0;
    mat = 0;
    eyetex = 0;
    eyemat = 0;
    tex31c = 0;
    tex320 = 0;
    mat324 = 0;
    buf[0].data = 0;
    buf[0].unknown04 = 0;
    buf[0].unknown08 = 0;
    buf[1].data = 0;
    buf[1].unknown04 = 0;
    buf[1].unknown08 = 0;
    buf[2].data = 0;
    buf[2].unknown04 = 0;
    buf[2].unknown08 = 0;
}

// 0x4f84a0
void GRMMESH::FreeBufs()
{
    if (buf[0].data) {
        delete buf[0].data;
        buf[0].data = 0;
    }
    if (buf[1].data) {
        delete buf[1].data;
        buf[1].data = 0;
    }
    if (buf[2].data) {
        delete buf[2].data;
        buf[2].data = 0;
    }
}

// 0x4f7660: room for n more faces.
void GRMMESH::GrowFaces(int n)
{
    if (!buf[0].data) {
        if (n < 16)
            buf[0].unknown04 = 16;
        else
            buf[0].unknown04 = n;
        buf[0].data = new GRMFACE[buf[0].unknown04];
    } else if (n + 16 > buf[0].unknown04) {
        GRMFACE *p;
        buf[0].unknown04 += 16;
        p = new GRMFACE[buf[0].unknown04];
        memset(p, 0, buf[0].unknown04 * sizeof(GRMFACE));
        memcpy(p, buf[0].data, buf[0].unknown08 * sizeof(GRMFACE));
        delete buf[0].data;
        buf[0].data = p;
    }
}

// 0x4f7750: room for n more points.
void GRMMESH::GrowPoints(int n)
{
    if (!buf[1].data) {
        if (n < 16)
            buf[1].unknown04 = 16;
        else
            buf[1].unknown04 = n;
        buf[1].data = new GRMPOINT[buf[1].unknown04];
    } else if (n + 16 > buf[1].unknown04) {
        GRMPOINT *p;
        buf[1].unknown04 += 16;
        p = new GRMPOINT[buf[1].unknown04];
        memset(p, 0, buf[1].unknown04 * sizeof(GRMPOINT));
        memcpy(p, buf[1].data, buf[1].unknown08 * sizeof(GRMPOINT));
        delete buf[1].data;
        buf[1].data = p;
    }
}

// 0x4f7830: room for n more parts.
void GRMMESH::GrowParts(int n)
{
    if (!buf[2].data) {
        if (n < 16)
            buf[2].unknown04 = 16;
        else
            buf[2].unknown04 = n;
        buf[2].data = new GRMPART[buf[2].unknown04];
    } else if (n + 16 > buf[2].unknown04) {
        GRMPART *p;
        buf[2].unknown04 += 16;
        p = new GRMPART[buf[2].unknown04];
        memset(p, 0, buf[2].unknown04 * sizeof(GRMPART));
        memcpy(p, buf[2].data, buf[2].unknown08 * sizeof(GRMPART));
        delete buf[2].data;
        buf[2].data = p;
    }
}

// 0x4f7930
void GRMMESH::FreeTextures()
{
    if (tex) {
        Ghw_DestroyTexture(tex);
        Ghw_DestroyMaterial(mat);
        tex = 0;
        mat = 0;
    }
    if (eyetex) {
        Ghw_DestroyTexture(eyetex);
        Ghw_DestroyMaterial(eyemat);
        eyetex = 0;
        eyemat = 0;
    }
    if (mat324) {
        Ghw_DestroyMaterial(mat324);
        Ghw_DestroyMaterial(mat328);
        Ghw_DestroyTexture(tex320);
        Ghw_DestroyTexture(tex31c);
        mat324 = 0;
        mat328 = 0;
        tex320 = 0;
        tex31c = 0;
    }
}

// 0x4f79e0: the textures of the mesh (the base texture as .TGA and its
// .MDT, the eye and the environment textures) and their materials.
void GRMMESH::LoadTextures()
{
    char base[MAX_PATH];
    char eye[MAX_PATH];
    char env[MAX_PATH];

    strcpy(base, name);
    strcpy(eye, eyename);
    strcpy(env, envname);
    PathStripPathA(base);
    PathStripPathA(eye);
    PathStripPathA(env);
    PathRemoveExtensionA(base);
    PathAddExtensionA(base, ".TGA");
    tex = LoadTexture(base, 0, 0x100000);
    PathRemoveExtensionA(base);
    PathAddExtensionA(base, ".MDT");
    eyetex = LoadTexture(base, 0, 0x100000);
    PathRemoveExtensionA(eye);
    PathAddExtensionA(eye, ".TGA");
    tex320 = LoadTexture(eye, 0, 0x100000);
    PathRemoveExtensionA(env);
    PathAddExtensionA(env, ".TGA");
    tex31c = LoadTexture(env, 0, 0x100000);
    mat = Ghw_NewMaterial(tex, 0x430);
    eyemat = Ghw_NewMaterial(eyetex, 0x430);
    mat324 = Ghw_NewMaterial2(tex320, tex31c, 0x431, 2);
    mat328 = Ghw_NewMaterial2(tex320, tex31c, 0x421, 2);
}

int g_Gesture;                                               // 0xb79e20

// 0x4f7be0: one line of a .GRM text file: the textures, the vertices
// (their UV and name), the triangles, the gestures and their parameters,
// the eyes. A retail bug: an index is tested with > against the count,
// not >=. The names are given to sprintf as the format. near: retail
// returns at a null t before it pushes edi (an epilogue of its own; 15
// epilogues, here 14: the null t jumps to the last one). Tried: the body
// in `if (t) { ... }`. Wave 3: the form of ParseItemHealth (the code
// after the test as an inline member of a derived structure, `inline` and
// `__forceinline`) is not inlined here (too large: 24 bytes and a call);
// the locals in a block after the test and `return (int)t;` change
// nothing. A new declaration before the function changes its registers.
#ifdef DFSRC_MODERN
// The modern build: the indexes are tested against the count and the size
// of each array, and the names are copied (with their size), not given to
// sprintf as the format (RETAIL_BUGS.md).
#define GRM_BAD(i, b) ((i) < 0 || (i) >= (b).unknown08 || (i) >= (b).unknown04 || !(b).data)
#define GRM_NAME(d, s) (strncpy((d), (s), sizeof(d) - 1), (d)[sizeof(d) - 1] = 0)
#else
#define GRM_BAD(i, b) ((i) > (b).unknown08)
#define GRM_NAME(d, s) sprintf((d), (s))
#endif
int GRMMESH::ParseLine(TOKENS *t, int line)
{
    int i;
    char *a, *b;

    if (!t)
        return 0;
    if (!_stricmp(t->token[0], "basetexture")) {
        strcpy(name, t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "eyetexture")) {
        b = t->token[2];
        a = t->token[1];
        if (!*a || !*b)
            return 0;
        strcpy(eyename, a);
        strcpy(envname, b);
        return 0;
    }
    if (!_stricmp(t->token[0], "vertices")) {
        i = atoi(t->token[1]);
        GrowFaces(i);
        buf[0].unknown08 = i;
        return 0;
    }
    if (!_stricmp(t->token[0], "vertex")) {
        i = atoi(t->token[1]);
        if (GRM_BAD(i, buf[0]))
            return 0;
        ((GRMFACE *)buf[0].data)[i].u = (float)atof(t->token[2]);
        ((GRMFACE *)buf[0].data)[i].v = (float)atof(t->token[3]);
        ((GRMFACE *)buf[0].data)[i].unknown08 = 0;
        GRM_NAME(((GRMFACE *)buf[0].data)[i].name, t->token[4]);
        return 0;
    }
    if (!_stricmp(t->token[0], "triangles")) {
        i = atoi(t->token[1]);
        GrowPoints(i);
        buf[1].unknown08 = i;
        return 0;
    }
    if (!_stricmp(t->token[0], "tri")) {
        i = atoi(t->token[1]);
        if (GRM_BAD(i, buf[1]))
            return 0;
        ((int *)buf[1].data)[i * 3 + 0] = atoi(t->token[2]);
        ((int *)buf[1].data)[i * 3 + 1] = atoi(t->token[3]);
        ((int *)buf[1].data)[i * 3 + 2] = atoi(t->token[4]);
        return 0;
    }
    if (!_stricmp(t->token[0], "gestures")) {
        i = atoi(t->token[1]);
        GrowParts(i);
        buf[2].unknown08 = i;
        return 0;
    }
    if (!_stricmp(t->token[0], "gesture")) {
        i = atoi(t->token[1]);
#ifdef DFSRC_MODERN
        if (GRM_BAD(i, buf[2]))
            return 0;
#endif
        GRM_NAME(((GRMPART *)buf[2].data)[i].name, t->token[2]);
        g_Gesture = i;
        return 0;
    }
    if (!_stricmp(t->token[0], "parameters")) {
#ifdef DFSRC_MODERN
        if (GRM_BAD(g_Gesture, buf[2]))
            return 0;
        i = atoi(t->token[1]);
        ((GRMPART *)buf[2].data)[g_Gesture].numentries = i < 0 ? 0 : i > 32 ? 32 : i;
#else
        ((GRMPART *)buf[2].data)[g_Gesture].numentries = atoi(t->token[1]);
#endif
        return 0;
    }
    if (!_stricmp(t->token[0], "parm")) {
#ifdef DFSRC_MODERN
        GRMPART *p;

        if (GRM_BAD(g_Gesture, buf[2]))
            return 0;
        p = &((GRMPART *)buf[2].data)[g_Gesture];
        i = atoi(t->token[1]);
        if (i < 0 || i >= p->numentries || i >= 32)
            return 0;
#else
        GRMPART *p = &((GRMPART *)buf[2].data)[g_Gesture];

        i = atoi(t->token[1]);
        if (i > p->numentries)
            return 0;
#endif
        p->entries[i].u = (float)atof(t->token[2]);
        p->entries[i].v = (float)atof(t->token[3]);
        GRM_NAME(p->entries[i].name, t->token[4]);
        return 0;
    }
    if (!_stricmp(t->token[0], "eyes"))
        return 0;
    if (!_stricmp(t->token[0], "eyesize")) {
        params[4] = (float)atof(t->token[1]);
        params[5] = (float)atof(t->token[2]);
        return 0;
    }
    if (!_stricmp(t->token[0], "eye1center")) {
        params[0] = (float)atof(t->token[1]);
        params[1] = (float)atof(t->token[2]);
        return 0;
    }
    if (!_stricmp(t->token[0], "eye2center")) {
        params[2] = (float)atof(t->token[1]);
        params[3] = (float)atof(t->token[2]);
        return 0;
    }
    if (!_stricmp(t->token[0], "eyelimits")) {
        params[6] = (float)atof(t->token[1]);
        params[7] = (float)atof(t->token[2]);
    }
    return 0;
}
