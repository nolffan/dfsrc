// eyes.cpp -- the meshes of the GRM models (GRMMESH, render1.h): their
// .MDT and .TGA files, the eyes (eyelimits, eyetexture) and the base
// texture. Reconstructed for dfsrc from dfbhd.exe (0x4f75e0..0x4f8500).
// The name of the file is ours.

#include <string.h>
#include "render1.h"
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
