// mdtcache.cpp -- the cache of the .mdt model files and the drawing of
// the model meshes (GSys). Reconstructed for dfsrc from dfbhd.exe
// (0x4fcbd0..0x5009c0). The name of the file is ours.

#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <windows.h>
#include <mmsystem.h>
#include <d3dx8math.h>
#include "render1.h"
#include "matcolor.h"

GTexture *g_GSysGray;                                        // 0xbea740
GTexture *g_GSysPhong;                                       // 0xbea760

// The initialiser 0x4fcbd0 is only `ret` (a class with an empty
// constructor; not known yet).
struct MDTUNKNOWN {
    int unknown00;
    MDTUNKNOWN() {}
};
MDTUNKNOWN g_MdtUnknown;                                     // (0x4fcbd0)

int g_Unknownb807b8;                                         // 0xb807b8
int g_Unknownb7a03c;                                         // 0xb7a03c
char g_Unknownbe96e0[0x1000];                                // 0xbe96e0, the matrices of the parts (64; the next global is at 0xbea6e0)
// 0xb7fefc and g_ShaderBones (0xb7ff10) are parts of g_Unknownb7fe60
// (texcache.cpp, 0xb7fe60..0xb80718): Unknown4fedc0 gives
// g_Unknownb7fe60[0x24..0x27] to the vertex shaders as the constant 18,
// and its w is g_Unknownb7fefc. As a global of its own it stayed 0 in
// the constant, and the models drawn with the shaders were black.
extern int g_Unknownb7fe60[0x22e];                           // 0xb7fe60 (texcache.cpp)
#define g_Unknownb7fefc (g_Unknownb7fe60[0x27])              // 0xb7fefc
RECT g_GClip;                                                // 0xbe8bb0
// 0xbe8a70 (texcache.cpp). Not a D3DXMATRIX: an array of those has an
// initialiser (the vector constructor), and the only initialiser of this
// object is empty (0x4fcbd0).
D3DMATRIX g_Unknownbe8a70[4];
int g_AnimRegs[16];                                          // 0xbe8b70
D3DXMATRIX g_Unknownbea700;                                  // 0xbea700 (texcache.cpp), view * projection
D3DXMATRIX g_Unknownbea768;                                  // 0xbea768 (texcache.cpp), the view
// 0xbea7a0 is _43 of g_Unknownbea768 (the view): Unknown4fb880 sets it
// to the size of the box of the shadows after it sets the view. As a
// float of its own, the views of the shadows had no z offset.
#define g_Unknownbea7a0 (g_Unknownbea768._43)                // 0xbea7a0

extern GHWCAPS g_GSysCaps;                                   // 0xb80720 (gsys.cpp)
#define GSYSCAP(off) (*(int *)((char *)&g_GSysCaps + (off)))
extern int g_Unknownb807bc;                                  // 0xb807bc (texcache.cpp)
int g_Wireframe;                                             // 0xbea810

// 0x4fcbe0
void ResetUnknownb807b8(void)
{
    g_Unknownb807b8 = 0;
}

// A matrix of floats (world.h's FMATRIX).
struct MDTMATRIX {
    float m[16];
};
// A bone of a mesh set (0xe8 bytes) and its copy in the frame with the
// matrix and the position in the space of the camera (0x134 bytes).
struct MDTBONE {
    char unknown00[0x20];
    float pos[3];                               // +0x20
    char unknown2c[0x40 - 0x2c];
    MDTMATRIX matrix;                             // +0x40
    char unknown80[0xe8 - 0x80];
};
struct MDTVIEWBONE {
    MDTBONE bone;                               // +0x00
    MDTMATRIX matrix;                             // +0xe8
    float pos[3];                               // +0x128
};
// The mesh set of a model (MODEL +0x90; model.h's MESHSET).
struct MDTSET {
    char unknown00[0x68];
    int numbones;                               // +0x68
    MDTBONE *bones;                             // +0x6c
};
struct MDTMODEL {
    char unknown00[0x90];
    MDTSET *set;                                // +0x90
};
MDTVIEWBONE g_ViewBones[64];                                 // 0xbe8d00
extern "C" {
MDTMATRIX *FMulMatrix(MDTMATRIX *a, MDTMATRIX *b);                 // 0x55d780 (fixmath.cpp)
MDTMATRIX *FMatrixInvert(MDTMATRIX *m);                          // 0x55d920 (fixmath.cpp)
}

// 0x4fcbf0: the bones of a model in the space of the camera m. (The step
// of v is the last statement of the body, not in the for.)
void Unknown4fcbf0(MDTMODEL *model, MDTMATRIX *m)
{
    MDTSET *set = model->set;
    MDTVIEWBONE *v;
    MDTBONE *b;
    MDTMATRIX inv;
    float x, y, z;
    int i;

    g_Unknownb807b8 = 0;
    v = g_ViewBones;
    for (i = 0; i < set->numbones; i++) {
        b = &set->bones[i];
        v->bone = *b;
        inv = *FMatrixInvert(m);
        v->matrix = *FMulMatrix(&inv, &b->matrix);
        x = b->pos[0];
        y = b->pos[1];
        z = b->pos[2];
        g_Unknownb807b8++;
        v->pos[0] = inv.m[8] * z + inv.m[4] * y + inv.m[0] * x;
        v->pos[1] = inv.m[9] * z + inv.m[5] * y + inv.m[1] * x;
        v->pos[2] = inv.m[10] * z + inv.m[6] * y + inv.m[2] * x;
        v++;
    }
}

// g_Material (0xb80830): the colours 7..10 of g_MatColorBlock (matcolor.h).
DWORD g_Emissive = 0xffffff;                                 // 0x64b500

// 0x4fcd10: the emissive colour of the material: each component under
// 0x40 is multiplied by 4, the others are full.
void SetEmissive(DWORD color)
{
    DWORD c = 0xffffff;

    if (((unsigned char *)&color)[2] < 0x40)
        ((unsigned char *)&c)[2] = ((unsigned char *)&color)[2] << 2;
    if (((unsigned char *)&color)[1] < 0x40)
        ((unsigned char *)&c)[1] = ((unsigned char *)&color)[1] << 2;
    if (((unsigned char *)&color)[0] < 0x40)
        ((unsigned char *)&c)[0] = ((unsigned char *)&color)[0] << 2;
    g_Emissive = c;
    g_Material.Emissive = D3DXCOLOR(((unsigned char *)&c)[2] * (1.0f / 255),
                                    ((unsigned char *)&c)[1] * (1.0f / 255),
                                    (int)(c & 0xff) * (1.0f / 255), 0.0f);
}

// 0x4fcdd0: the diffuse and the ambient colours of the material.
void SetMaterialColors(DWORD diffuse, DWORD ambient)
{
    g_Material.Diffuse = D3DXCOLOR(((unsigned char *)&diffuse)[2] * (1.0f / 255),
                                   ((unsigned char *)&diffuse)[1] * (1.0f / 255),
                                   ((unsigned char *)&diffuse)[0] * (1.0f / 255), 0.0f);
    g_Material.Ambient = D3DXCOLOR(((unsigned char *)&ambient)[2] * (1.0f / 255),
                                   ((unsigned char *)&ambient)[1] * (1.0f / 255),
                                   ((unsigned char *)&ambient)[0] * (1.0f / 255), 0.0f);
}

static const D3DMATRIX s_Identity = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f
};                                                           // 0x611dc0
// 0xb80a38: in retail the field ambient of g_SceneLights (texcache.cpp),
// which SetSceneLights sets; not a global of its own.
struct SCENELIGHTS;
extern SCENELIGHTS g_SceneLights;                            // 0xb80a10 (texcache.cpp)
#define g_AmbientColor (*(D3DCOLORVALUE *)((char *)&g_SceneLights + 0x28)) // 0xb80a38

// 0x4fd330: the states after the draw of the models: the texture stages,
// the sources of the material colours, the light and a white material
// with the ambient colour.
void Unknown4fd330(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    D3DMATERIAL8 mat;

    Ghw_Draw2D(0, 1, (int)&s_Identity);
    Ghw_Draw2D(1, 1, (int)&s_Identity);
    if (GSYSCAP(0x50)) {
        Ghw_Draw2D(2, 1, (int)&s_Identity);
        Ghw_Draw2D(3, 1, (int)&s_Identity);
    }
    dev->SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_MATERIAL);
    dev->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE, D3DMCS_MATERIAL);
    dev->SetRenderState(D3DRS_EMISSIVEMATERIALSOURCE, D3DMCS_MATERIAL);
    dev->SetRenderState(D3DRS_AMBIENT, 0xffffff);
    dev->SetRenderState(D3DRS_LIGHTING, TRUE);
    memset(&mat, 0, sizeof(mat));
    mat.Diffuse.r = 1.0f;
    mat.Diffuse.g = 1.0f;
    mat.Diffuse.b = 1.0f;
    mat.Diffuse.a = 1.0f;
    mat.Ambient = g_AmbientColor;
    mat.Ambient.a = 0.0f;
    dev->SetMaterial(&mat);
}

// A material of the model draw (0x98 bytes): its flags, the count of its
// frames and the control register that picks one, the flicker of its
// colour and the control value of its alpha.
// A stage list entry of a material (0x2c bytes).
struct MDTSTAGE {
    GMaterial *mat;                             // +0x00
    unsigned char flags;                        // +0x04, 1: the material flag 0x400000
    char unknown05;
    unsigned char flags2;                       // +0x06, 4: the second colour
    unsigned char blend;                        // +0x07
    DWORD shader;                               // +0x08, the vertex shader (0: none)
    char unknown0c[0x20 - 0x0c];
    unsigned char ambient[2];                   // +0x20, the sum of two colours of the table
    unsigned char emissive[2];                  // +0x22
    unsigned char diffuse;                      // +0x24
    unsigned char scale;                        // +0x25, above 1: a colour that scales the others
    unsigned char alpha[2];                     // +0x26, the product of two alphas of the table
    unsigned char ambientsrc;                   // +0x28
    unsigned char emissivesrc;                  // +0x29
    unsigned char unknown2a;                    // +0x2a
    unsigned char light;                        // +0x2b, the ambient light
};
struct MDTMAT {
    char unknown00[0x10];
    union {
        unsigned char flags;                    // +0x10, 0x10: animated, 2, 4: alpha references
        unsigned int allflags;                  // +0x10, as the masks of g_GState see them
    };
    char unknown14[0x16 - 0x14];
    char frames;                                // +0x16
    char reg;                                   // +0x17
    DWORD color18;                              // +0x18
    char unknown1c[0x2c - 0x1c];
    DWORD color2c;                              // +0x2c
    char unknown30[0x3a - 0x30];
    unsigned char alpha;                        // +0x3a
    unsigned char alpharef;                     // +0x3b
    char unknown3c;
    char big;                                   // +0x3d, the material is 0x130 bytes
    char unknown3e[0x50 - 0x3e];
    unsigned char wave[2][8];                   // +0x50, the waves u and v of the texture
    FLICKER flicker;                            // +0x60
    CTRLSPEC ctrl;                              // +0x6c
    char unknown74[0x78 - 0x74];
    MDTSTAGE *stages[3];                        // +0x78, plain, +0x7c, +0x80
    unsigned char slot[4];                      // +0x84, the stage of each texture
    GTexture *tex[4];                           // +0x88
};
// The second waves of a big material (0x130 bytes: big is set).
#define MATWAVE2(m, i) ((unsigned char *)(m) + 0xe8 + (i) * 8)
// A queued draw of a mesh (0x68 bytes).
struct MDTDRAW {
    int mesh;                                   // +0x00
    D3DMATRIX matrix;                           // +0x04
    int unknown44;                              // +0x44
    MDTMAT **pmat;                              // +0x48
    float dist;                                 // +0x4c
    MDTMAT *mat;                                // +0x50
    D3DCOLORVALUE color;                        // +0x54
    float alpha;                                // +0x64
};
MDTDRAW g_Draws[0x1000];                                     // 0xb80a70
extern int g_Unknownb7a040;                                  // 0xb7a040 (gsys.cpp), the count of g_Draws

// 0x4fe6e0: a draw into the queue, with the frame of its material and its
// colour and alpha now.
void QueueDraw(int mesh, D3DMATRIX *m, int a, MDTMAT **pmat, float dist)
{
    MDTDRAW *d;
    MDTMAT *mat;
    unsigned t;

    if (g_Unknownb7a040 < 0x1000) {
        d = &g_Draws[g_Unknownb7a040];
        d->mesh = mesh;
        d->matrix = *m;
        d->unknown44 = a;
        d->pmat = pmat;
        d->dist = dist;
        d->mat = *pmat;
        if (g_GState->unknown08) {
            mat = *pmat;
            if ((mat->flags & 0x10) && mat->reg < 0x10)
                d->mat += g_AnimRegs[mat->reg] % mat->frames;
        }
        t = ((unsigned)g_Unknownb807bc << 8) / 1000;
        d->alpha = CtrlValue(&d->mat->ctrl, t);
        d->color = D3DXCOLOR(FlickerColorAt(&d->mat->flicker, t));
        g_Unknownb7a040++;
    }
}

// 0x4fd440
void SetUnknownb7a03c(int v)
{
    g_Unknownb7a03c = v;
    Ghw_SetE9e6b4(v);
}

// The colours (0xb807c0: 0, 1 of gsys.cpp, 2, 3 of the material, 4 the
// flicker) and the alphas (0xb79ffc: 0, 1 of gsys.cpp, 2 of the material,
// 3 its control value) that the stages of a material name by index.
#define g_MatColors ((D3DXCOLOR *)g_MatColorTab)
#define g_MatAlphas (g_MatAlphaTab)
struct SCENELIGHTS;
extern SCENELIGHTS g_SceneLights;                            // 0xb80a10 (texcache.cpp)
#define g_Unknownb80a6c (*(int *)((char *)&g_SceneLights + 0x5c)) // 0xb80a6c, 1: no lighting of the materials

// The material and the light states of a stage (0x54 bytes, cleared as one).
struct MDTLIGHT {
    D3DMATERIAL8 mat;                           // +0x00
    DWORD unknown44;                            // +0x44
    DWORD emissivesrc;                          // +0x48
    DWORD ambientsrc;                           // +0x4c
    DWORD ambient;                              // +0x50
};
#define COLORBYTE(v) ((v) >= 1.0f ? 0xff : (v) <= 0.0f ? 0 : (int)((v) * 255.0f + 0.5f))

// 0x4fcec0: the material of a stage from the tables of colours and alphas,
// and the light states.
// near (retail's size, 14 lines): the sum of the emissive colours. Retail
// loads the index +0x22 into ecx, then +0x23 into eax, and adds with
// `flds (%eax); fadds (%ecx)` (as for the ambient colours, which agree);
// ours has `flds (%ecx); fadds (%eax)`, and stores the blue of the ambient
// copy before the green. Tried: the operands in the other order (the
// indices are then loaded in the other order), D3DXColorAdd into a local,
// int locals and pointer locals for the two indices, two D3DXCOLOR locals.
void SetStageLight(MDTMAT *mat, MDTSTAGE *s)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    MDTLIGHT l;
    D3DXCOLOR *c;
    DWORD color;
    int r, g, b, a;

    memset(&l, 0, sizeof(l));
    g_Unknownb7a004 = mat->alpha * (1.0f / 255);
    color = mat->color18;
    g_Unknownb807e0 = D3DXCOLOR(((color >> 16) & 0xff) * (1.0f / 255), ((color >> 8) & 0xff) * (1.0f / 255),
                                (color & 0xff) * (1.0f / 255), 0.0f);
    color = mat->color2c;
    g_Unknownb807f0 = D3DXCOLOR(((color >> 16) & 0xff) * (1.0f / 255), ((color >> 8) & 0xff) * (1.0f / 255),
                                (color & 0xff) * (1.0f / 255), 0.0f);
    if (g_Unknownb80a6c) {
        l.unknown44 = 0;
        l.ambientsrc = 0;
        l.emissivesrc = 0;
        l.mat.Diffuse.a = g_MatAlphas[s->alpha[1]] * g_MatAlphas[s->alpha[0]] * *(float *)&g_Unknownb7fefc;
    } else {
        l.unknown44 = s->unknown2a;
        l.ambientsrc = s->ambientsrc;
        l.emissivesrc = s->emissivesrc;
        l.mat.Ambient = g_MatColors[s->ambient[0]] + g_MatColors[s->ambient[1]];
        l.mat.Emissive = g_MatColors[s->emissive[0]] + g_MatColors[s->emissive[1]];
        l.mat.Diffuse = g_MatColors[s->diffuse];
        l.mat.Diffuse.a = g_MatAlphas[s->alpha[1]] * g_MatAlphas[s->alpha[0]] * *(float *)&g_Unknownb7fefc;
        c = &g_MatColors[s->light];
        r = COLORBYTE(c->r);
        g = COLORBYTE(c->g);
        b = COLORBYTE(c->b);
        a = COLORBYTE(c->a);
        l.ambient = ((a << 8 | r) << 8 | g) << 8 | b;
        if (s->scale > 1) {
            c = &g_MatColors[s->scale];
            l.mat.Diffuse.r *= c->r;
            l.mat.Diffuse.g *= c->g;
            l.mat.Diffuse.b *= c->b;
            l.mat.Ambient.r *= c->r;
            l.mat.Ambient.g *= c->g;
            l.mat.Ambient.b *= c->b;
            l.mat.Emissive.r *= c->r;
            l.mat.Emissive.g *= c->g;
            l.mat.Emissive.b *= c->b;
        }
    }
    dev->SetMaterial(&l.mat);
    dev->SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_MATERIAL);
    dev->SetRenderState(D3DRS_EMISSIVEMATERIALSOURCE, l.emissivesrc);
    dev->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE, l.ambientsrc);
    dev->SetRenderState(D3DRS_AMBIENT, l.ambient);
    dev->SetRenderState(D3DRS_LIGHTING, TRUE);
}

extern GTexture *g_StageTex[32];                             // 0xe9f728 (gpermute.cpp)
extern D3DMATRIX g_StageMatrix[24];                          // 0xe9f128 (gpermute.cpp)
extern GEnvCube *g_EnvCube1;                                 // 0xb807a4 (gsys.cpp)
extern GEnvCube *g_EnvCube2;                                 // 0xbea748 (gsys.cpp)
extern GEnvCube *g_EnvCube3;                                 // 0xb807b4 (gsys.cpp)
extern GTarget *g_ModelTarget;                               // 0xbea74c (gsys.cpp)
extern GTarget *g_ModelTarget2;                              // 0xb79ff8 (gsys.cpp)
extern GTexture *g_GSysClip;                                 // 0xb808c4 (texcache.cpp)
extern int g_BlendModeAsked;                                 // 0xbea808
#define g_Unknownb80a10 (*(int *)&g_SceneLights)             // 0xb80a10 (texcache.cpp), the sun is on
extern DWORD g_Unknownb80710;                                // 0xb80710 (texcache.cpp)
extern DWORD g_Unknownb80714;                                // 0xb80714 (texcache.cpp)
D3DMATRIX *TexWaveMatrix(int t, unsigned char *u, unsigned char *v); // 0x518230 (gpm.cpp)

// 0x4fd460 (near: registers): the states of the draw of the stage n of a
// material (the
// list of the stages by the mode of g_GState): the textures of the stages,
// the blend mode, the texture waves, the second colour, the material, the
// alpha reference, the alpha and the colour now. 0 when there is nothing
// to draw.
MDTSTAGE *SetMaterialStage(MDTMAT *mat, int n)
{
    MDTSTAGE *list, *stage;
    unsigned char *slot;
    GTexture **tex;
    DWORD blend, flags;
    unsigned t;
    int ref;

    Ghw_GetDevice();
    if (g_GState->unknown30)
        list = mat->stages[2];
    else if (g_GState->unknown28)
        list = mat->stages[1];
    else
        list = mat->stages[0];
    if (!list)
        return 0;
    stage = &list[n];
    if (n > 0) {
        if (!stage->mat)
            return 0;
        if (g_GState->unknown34)
            return 0;
    }
    if (g_GState->unknown08 && (mat->flags & 0x10) && mat->reg < 0x10) {
        if (!mat->big)
            mat = (MDTMAT *)((char *)mat + g_AnimRegs[mat->reg] % mat->frames * 0x98);
        else
            mat = (MDTMAT *)((char *)mat + g_AnimRegs[mat->reg] % mat->frames * 0x130);
    }
    if (g_GState->flags & mat->allflags)
        return 0;
    if ((g_GState->unknown04 & mat->allflags) != g_GState->unknown04)
        return 0;
    slot = mat->slot;
    tex = mat->tex;
    do {
        if (*slot)
            g_StageTex[*slot] = *tex;
        tex++;
        slot++;
    } while (slot - mat->slot < 4);
    g_StageTex[18] = (GTexture *)g_EnvCube2;
    g_StageTex[16] = (GTexture *)g_EnvCube3;
    g_StageTex[17] = (GTexture *)g_EnvCube1;
    if (g_ModelTarget)
        g_StageTex[19] = (GTexture *)g_ModelTarget;
    else
        g_StageTex[19] = g_StageTex[1];
    if (g_ModelTarget2)
        g_StageTex[20] = (GTexture *)g_ModelTarget2;
    else
        g_StageTex[20] = g_StageTex[3];
    g_StageTex[21] = g_GSysPhong;
    g_StageTex[25] = g_GSysClip;
    if (g_GState->unknown20) {
        g_StageTex[2] = (GTexture *)g_GState->unknown20;
        g_StageTex[1] = (GTexture *)g_GState->unknown20;
        g_StageTex[19] = (GTexture *)g_GState->unknown20;
    }
    blend = (mat->allflags >> 18) & 4;
    if (g_BlendModeAsked != 2 && g_BlendModeAsked != 3)
        blend = stage->blend;
    Ghw_SetBlendMode(blend);
    if (g_GState->unknown18) {
        if (mat->wave[0][0] || mat->wave[1][0])
            g_StageMatrix[8] = *TexWaveMatrix(((unsigned)g_Unknownb807bc << 8) / 1000, mat->wave[0], mat->wave[1]);
        if (mat->big && (*MATWAVE2(mat, 0) || *MATWAVE2(mat, 1)))
            g_StageMatrix[9] = *TexWaveMatrix(((unsigned)g_Unknownb807bc << 8) / 1000, MATWAVE2(mat, 0), MATWAVE2(mat, 1));
    }
    Ghw_Set83c(!(stage->flags2 & 4) || g_Unknownb80a10 ? g_Unknownb80714 : g_Unknownb80710);
    flags = 0;
    if (stage->flags & 1)
        flags = 0x400000;
    if (g_GState->unknown0c)
        Ghw_SelectMaterial(stage->mat, flags);
    else if (g_GState->unknown10)
        Ghw_SelectMaterial(g_GState->unknown10, flags);
    ref = g_GState->unknown38;
    if (ref)
        Ghw_SetAlphaRef(ref);
    else if (g_GState->unknown14) {
        if (mat->flags & 2)
            Ghw_SetAlphaRef(mat->alpharef);
        if (mat->flags & 4)
            Ghw_SetAlphaRef(-mat->alpharef);
    }
    if (g_GState->unknown1c) {
        t = ((unsigned)g_Unknownb807bc << 8) / 1000;
        g_Unknownb7a008 = CtrlValue(&mat->ctrl, t);
        g_Unknownb80800 = D3DXCOLOR(FlickerColorAt(&mat->flicker, t));
        SetStageLight(mat, stage);
    }
    return stage;
}

// 0x4fd840
void *GetUnknownbe96e0(void)
{
    return g_Unknownbe96e0;
}

// 0x4fedb0
void SetUnknownb7fefc(int v)
{
    g_Unknownb7fefc = v;
}

int g_Toggle64b504 = 1;                                      // 0x64b504
int g_Toggle64b508 = 1;                                      // 0x64b508

// 0x500980
void Toggle64b504(void)
{
    g_Toggle64b504 = !g_Toggle64b504;
}

// 0x5009a0
void Toggle64b508(void)
{
    g_Toggle64b508 = !g_Toggle64b508;
}

// 0x4ffb20
void DrawModels(int a, int b)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    DWORD fill;

    if (!g_Toggle64b508)
        return;
    if (g_Wireframe) {
        dev->GetRenderState(D3DRS_FILLMODE, &fill);
        dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
    }
    g_Unknownb807bc = timeGetTime();
    Unknown4ff0c0(a, b, 0, 0);
    Unknown4fd330();
    if (g_Wireframe)
        dev->SetRenderState(D3DRS_FILLMODE, fill);
}

// 0x4ffba0
void DrawModels2(int a, int b)
{
    if (g_Toggle64b504) {
        g_Unknownb807bc = timeGetTime();
        Unknown4ffd60(a, b, 0, 0);
        Unknown4fd330();
    }
}

// A part of a mesh of the model draw (0x48 bytes).
struct MDTPART {
    struct MDTGLISTS *lists;                    // +0x00, the primitives of the part
    int unknown04;
    struct MDTQMESH *qmesh;                     // +0x08, its buffers
    char unknown0c[0x1c - 0x0c];
    float pivot[3];                             // +0x1c, the point that the part turns around
    char unknown28[0x44 - 0x28];
    unsigned char world;                        // +0x44, the matrix is set as the world matrix
    unsigned char flags;                        // +0x45, drawn with the vertex shader
    char unknown46[0x48 - 0x46];
};
// A primitive of a rigid mesh (0x30 bytes and its nidx indices).
struct MDTPRIM {
    int tex;                                    // +0x00
    int first;                                  // +0x04, the first index
    unsigned short nidx;                        // +0x08
    short unknown0a;
    int strip;                                  // +0x0c, 1: a strip, 0: a list
    int vbase;                                  // +0x10
    int nverts;                                 // +0x14
    char bone0;                                 // +0x18
    char bone1;                                 // +0x19
    char unknown1a[0x30 - 0x1a];
};
// The two lists of primitives of a rigid mesh (the second one drawn after
// the first one).
struct MDTLISTS {
    MDTPRIM *p0;                                // +0x00
    int n0;                                     // +0x04
    MDTPRIM *p1;                                // +0x08
    int n1;                                     // +0x0c
};
// The buffers of a rigid mesh.
struct MDTBUFS {
    IDirect3DVertexBuffer8 *vb;                 // +0x00
    IDirect3DIndexBuffer8 *ib;                  // +0x04
    int vbase;                                  // +0x08
    int ibase;                                  // +0x0c
    int stride;                                 // +0x10
};
struct MDTRIGID {
    MDTLISTS *lists;                            // +0x00
    int unknown04;
    MDTBUFS *bufs;                              // +0x08
};
// A mesh of the model draw.
struct MDTMESH {
    char unknown00[0x10];
    int numparts;                               // +0x10
    MDTPART *parts;                             // +0x14
    char unknown18[0x54 - 0x18];
    MDTRIGID *rigid;                            // +0x54, of the type 2
    struct MDTANIM *anims;                      // +0x58, one for each part
    MDTMATRIX *bonemats;                        // +0x5c
    char unknown60[0x70 - 0x60];
    int type;                                   // +0x70, 2 or 3
};
extern "C" {
void Unknown500050(MDTMESH *m, int a, int b, int c, int mode); // 0x500050
void Unknown500750(MDTMESH *m, int a, int b, int c);         // 0x500750
}

int g_SoftwareBlend;                                         // 0xb80718
int g_BlendMode;                                             // 0xbea804
int g_BlendModeAsked;                                        // 0xbea808

// 0x4ffbe0: the blend of the vertices by their bones (0: none; 1: indexed
// in hardware, in software when the card cannot; 2: as 0; 3: three
// weights; 4: one weight). near: retail keeps the mode in ebx and the
// cases 0 and 4 share their tail; ours keeps it in edi.
void SetVertexBlend(int mode)
{
    IDirect3DDevice8 *dev;

    g_BlendModeAsked = mode;
    if (mode == 2)
        mode = 0;
    if (mode == g_BlendMode)
        return;
    dev = Ghw_GetDevice();
    switch (mode) {
    case 0:
        dev->SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
        dev->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);
        dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, FALSE);
        g_SoftwareBlend = 0;
        break;
    case 1:
        dev->SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
        dev->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);
        {
            int sw = !GSYSCAP(0x4c);

            dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, sw);
            g_BlendMode = mode;
            g_SoftwareBlend = sw != 0;
            return;
        }
    case 3:
        dev->SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_3WEIGHTS);
        dev->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, TRUE);
        {
            int sw = !GSYSCAP(0x54);

            dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, sw);
            g_BlendMode = mode;
            g_SoftwareBlend = sw != 0;
            return;
        }
    case 4:
        dev->SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_1WEIGHTS);
        dev->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);
        dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, FALSE);
        g_SoftwareBlend = 0;
        break;
    }
    g_BlendMode = mode;
}

#pragma auto_inline(off)
// 0x4ffd60: the draw of a mesh by its type (3: with the mode of the
// features of the card).
void Unknown4ffd60(int mesh, int a, int b, int c)
{
    MDTMESH *m = (MDTMESH *)mesh;
    int flags = GSYSCAP(0x4c);
    int i;

    for (i = 0; i < m->numparts; i++)
        flags |= m->parts[i].flags;
    if (m->type == 2) {
        Unknown500750(m, a, b, c);
        return;
    }
    if (m->type == 3)
        Unknown500050(m, a, b, c, flags ? 1 : GSYSCAP(0x54) ? 3 : GSYSCAP(0x48) ? 2 : 3);
}
#pragma auto_inline(on)

// A part of a skinned mesh: its vertices and its bones.
struct MDTSKIN {
    char unknown00[0x10];
    int first;                                  // +0x10, the first vertex
    unsigned count;                             // +0x14
    char bones[0x17];                           // +0x18
    char numbones;                              // +0x2f
};
// A vertex of a skinned mesh (0x38 bytes).
struct MDTVERT {
    char unknown00[0x38];
};
// The vertex buffer of the models (gpm.cpp: a static member of a
// template, CModelBuffers<CModel>::s_VB, 0xc51f88).
class CModel;
template <class T> class CModelBuffers {
public:
    static GVertexBuffer s_VB;
    static GIndexBuffer s_IB;
};
#define g_SkinVB CModelBuffers<CModel>::s_VB
struct SKINVERT; struct SKINOUT; struct D3DXMATRIX;
extern "C++" void SkinVertices(SKINVERT *in, SKINOUT *out, int n, D3DXMATRIX *m); // 0x536950 (P10)

// 0x4fff70: a skinned part in software: its bone matrices, its vertices
// transformed into the vertex buffer, and its stream. (The row 0x500000
// of the function table is inside it.)
void SkinPart(MDTSKIN *s, D3DMATRIX *mats, int a, IDirect3DIndexBuffer8 *ib, int b, MDTVERT *verts)
{
    unsigned start;
    void *data;
    IDirect3DDevice8 *dev;
    D3DMATRIX m[24];
    int i;

    dev = Ghw_GetDevice();
    data = 0;
    start = 0;
    for (i = 0; i < s->numbones; i++)
        m[i] = mats[s->bones[i]];
    if (g_SkinVB.Lock(s->count, &start, &data) >= 0) {
        SkinVertices((SKINVERT *)(verts + s->first), (SKINOUT *)data, s->count, (D3DXMATRIX *)m);
        g_SkinVB.Unlock(s->count);
    }
    dev->SetStreamSource(0, g_SkinVB.m_pVB, 0x2c);
    dev->SetIndices(ib, start);
    dev->SetVertexShader(0x252);
}

// The bone matrices for the vertex shader: transposed (0..15) and
// inverted (16..31); the light direction of each bone in the row 3 of the
// first.
#define g_ShaderBones ((D3DMATRIX *)&g_Unknownb7fe60[0x2c])  // 0xb7ff10, 32 matrices
extern "C" {
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0 (fixmath.cpp)
void Unknown4fedc0(void);                                    // 0x4fedc0
}

// A stream of vertices of the model draw.
struct MDTSTREAM {
    IDirect3DVertexBuffer8 *vb;                 // +0x00
    IDirect3DIndexBuffer8 *ib;                  // +0x04
    int base;                                   // +0x08
    int ibase;                                  // +0x0c
    int stride;                                 // +0x10
    char unknown14[0x30 - 0x14];
    DWORD shader;                               // +0x30, the vertex shader of the blend in hardware
    MDTVERT *verts;                             // +0x34, the vertices for the blend in software
};

// The direction of the sun, as gsys.cpp's SunDir and SunDirF (they are
// inlined here).
static void SunDirFixed(VECTOR *v)
{
    int s, c;

    SinCos2(0x9ffff600, &s, &c);
    v->x = FixedMul(0xfc1c, s >> 6);
    v->y = 0x2c74;
    v->z = FixedMul(0xfc1c, -c >> 6);
}

static void SunDirInline(float *v)
{
    VECTOR d;

    SunDirFixed(&d);
    *(DWORD *)&v[0] = 0xbe31d000;
    v[1] = d.z * (1.0f / 65536);
    v[2] = d.x * (1.0f / 65536);
}

extern int g_Unknownb7fe60[0x22e];                           // 0xb7fe60 (texcache.cpp)
extern D3DXMATRIX g_Unknownb79eb8;                           // 0xb79eb8 (texcache.cpp), the projection
extern D3DXMATRIX g_b808c8;                                  // 0xb808c8 (texcache.cpp), the inverse view
extern float g_FogStart;                                     // 0xb808c0 (texcache.cpp)
extern float g_FogEnd;                                       // 0xb7fe58 (texcache.cpp)

// 0x4fedc0: the constants of the vertex shaders (the direction of the sun,
// the place of the camera, the fog) and of the pixel shaders. near: the
// schedule of the pushes around the fog and the last difference (x87
// instructions between the pushes). Tried without result: fog.z before
// fog.w.
void Unknown4fedc0(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    float zn;
    D3DXVECTOR4 c10(0.0f, 0.5f, 1.0f, 0.25f);
    D3DXVECTOR4 c13(10.0f, 0.5f, 0.0f, 0.0f);
    D3DXVECTOR3 dir(0.15f, -1.0f, 1.2f);
    D3DXVECTOR4 c14(-1.0f, 1.0f, 1.0f, 1.0f);
    D3DXVECTOR4 fog;
    D3DXVECTOR4 sun;
    D3DXVECTOR4 diff;
    D3DXVECTOR4 eye;
    D3DXVECTOR4 exp;

    dev->SetVertexShaderConstant(10, &c10, 1);
    SunDirInline((float *)&dir);
    D3DXVec3Normalize(&dir, &dir);
    sun.x = -dir.x;
    sun.y = -dir.y;
    sun.z = -dir.z;
    sun.w = 0.8f;
    dev->SetVertexShaderConstant(8, &g_Unknownb7fe60[0x18], 1);
    dev->SetVertexShaderConstant(11, &g_Unknownb7fe60[0x14], 1);
    dev->SetVertexShaderConstant(12, &g_Unknownb7fe60[0x10], 1);
    dev->SetVertexShaderConstant(13, &c13, 1);
    dev->SetVertexShaderConstant(14, &c14, 1);
    dev->SetVertexShaderConstant(15, &g_Unknownb7fe60[0x20], 1);
    dev->SetVertexShaderConstant(16, &sun, 1);
    eye.x = g_b808c8._41;
    eye.y = g_b808c8._42;
    eye.z = g_b808c8._43;
    eye.w = 1.0f;
    dev->SetVertexShaderConstant(17, &eye, 1);
    dev->SetVertexShaderConstant(18, &g_Unknownb7fe60[0x24], 1);
    exp.x = (float)(1.0 / log(2.0)) * (float)(log(64.0) / g_FogEnd);
    dev->SetVertexShaderConstant(19, &exp, 1);
    fog.x = zn = g_FogStart * g_Unknownb79eb8._33 + g_Unknownb79eb8._43;
    fog.y = 1.0f / (g_FogEnd * g_Unknownb79eb8._33 + g_Unknownb79eb8._43 - zn);
    fog.w = fog.y * 1.1f;
    fog.z = 1.0f;
    dev->SetVertexShaderConstant(20, &fog, 1);
    dev->SetPixelShaderConstant(4, &g_Unknownb7fe60[0x20], 1);
    dev->SetPixelShaderConstant(5, &g_Unknownb7fe60[0x18], 1);
    diff.x = *(float *)&g_Unknownb7fe60[0x10] - *(float *)&g_Unknownb7fe60[0x18];
    diff.y = *(float *)&g_Unknownb7fe60[0x11] - *(float *)&g_Unknownb7fe60[0x19];
    diff.z = *(float *)&g_Unknownb7fe60[0x12] - *(float *)&g_Unknownb7fe60[0x1a];
    diff.w = *(float *)&g_Unknownb7fe60[0x13] - *(float *)&g_Unknownb7fe60[0x1b];
    dev->SetPixelShaderConstant(6, &diff, 1);
}

// 0x4ffdf0: a skinned part in the vertex shader: its bone matrices, the
// direction of the sun in the space of each bone, and its stream.
void ShaderSkinPart(MDTSKIN *s, D3DXMATRIX *mats, IDirect3DVertexBuffer8 *vb, IDirect3DIndexBuffer8 *ib, MDTSTREAM *st, DWORD shader)
{
    IDirect3DDevice8 *dev;
    D3DXVECTOR3 dir;
    int i;

    dev = Ghw_GetDevice();
    SunDirInline((float *)&dir);
    D3DXVec3Normalize(&dir, &dir);
    dir.x *= -1.0f;
    dir.y *= -1.0f;
    dir.z *= -1.0f;
    for (i = 0; i < s->numbones; i++) {
        D3DXMatrixTranspose((D3DXMATRIX *)&g_ShaderBones[i], &mats[s->bones[i]]);
        D3DXMatrixInverse((D3DXMATRIX *)&g_ShaderBones[i + 16], 0, &mats[s->bones[i]]);
        D3DXVec3TransformNormal((D3DXVECTOR3 *)&g_ShaderBones[i]._41, &dir, (D3DXMATRIX *)&g_ShaderBones[i]);
        g_ShaderBones[i]._44 = 1.0f;
    }
    dev->SetVertexShaderConstant(0x20, g_ShaderBones, s->numbones * 4);
    Unknown4fedc0();
    dev->SetStreamSource(0, vb, st->stride);
    dev->SetIndices(ib, s->first + st->base);
    dev->SetVertexShader(shader);
}

extern int g_Unknown64b4f8;                                  // 0x64b4f8 (gsys.cpp), the passes of the textures
extern "C" {
MDTMATRIX *AnimateParts(MDTMESH *m, MDTMATRIX *mats, MDTMATRIX *world); // 0x4fd850
void FTranslation(MDTMATRIX *m, float x, float y, float z);  // 0x55d680 (fixmath.cpp)
void FRotationX(MDTMATRIX *m, float a);                      // 0x55d6c0 (fixmath.cpp)
void FRotationY(MDTMATRIX *m, float a);                      // 0x55d700 (fixmath.cpp)
void FRotationZ(MDTMATRIX *m, float a);                      // 0x55d740 (fixmath.cpp)
}

// The animation of a part of a mesh (0x5c bytes).
struct MDTANIM {
    unsigned int flags;                         // +0x00, see AnimateParts
    unsigned char parent;                       // +0x04, the part that it hangs from
    unsigned char part;                         // +0x05, the matrix of the part
    short unknown06;
    int bone;                                   // +0x08, the bone matrix (0: none)
    union {
        CTRLSPEC rot[3];                        // +0x0c, the angles about y, x, z (flag 4)
        float rate[3];                          // +0x0c, the turn rates about y, x, z (flag 2)
    };
    CTRLSPEC scale[3];                          // +0x24, x (or all three: flag 0x10), y, z
    char unknown3c[0x5c - 0x3c];
};
extern D3DXMATRIX g_b808c8;                                  // 0xb808c8 (texcache.cpp), the inverse view
#define g_PartMats ((MDTMATRIX *)g_Unknownbe96e0)            // 0xbe96e0

// 0x4fd850: the matrices of the parts of a mesh (g_PartMats) from the
// matrices mats and the animations of the parts, then multiplied by
// world. The flags of an animation: 1: animated, else only the parent;
// 0x10: one scale, 0x20: three scales; then one of 2: turns at the rates,
// 4: the angles of the controls (8: in the order z, x, y), 0x100: faces
// the camera, 0x200: faces the camera and stays upright.
// near (148 bytes less): the x87 code; retail keeps the points of the
// parts in stack slots and its sums in other temporaries (named per
// branch here so that the branches are not merged). Retail's frame is
// 0x208 (ours 0x1a8): 24 more scalar slots. Wave 6: the branch of a part
// that is not animated agrees but for the stack slots (the three sums in
// locals, then the three adds: retail computes y, z, x). Left: in the
// branch of flag 4 retail computes x and y into the temporaries -0xe4 and
// -0xe0 and keeps z in st(0), ours computes y, z, x; retail has `cmp
// %edi,%ecx` for `if (bm)` after the add at 0x4fd958 (ours uses the flags
// of the add). The nearcheck FIELD findings are this order of the sums,
// not wrong fields.
MDTMATRIX *AnimateParts(MDTMESH *m, MDTMATRIX *mats, MDTMATRIX *world)
{
    MDTPART *pv;
    MDTMATRIX *bm;
    MDTMATRIX *p;
    int i, parent, part;
    unsigned int flags;
    float timef;
    float sx, sy, sz;
    float x, y, z;
    float wx, wy, wz;
    float ux, uy, uz;
    float ax, ay, az;
    float bx, by, bz;
    float vx2, vy2, vz2;
    float vx4, vy4, vz4;
    float vxd, vyd, vzd;
    float vxn, vyn, vzn;
    MDTMATRIX inv;
    MDTMATRIX pm;
    MDTMATRIX t;
    MDTMATRIX r;
    MDTMATRIX sm;

    if (m->anims) {
        timef = (float)(unsigned int)g_Unknownb807bc * 0.0062831854f;
        for (i = 0; i < m->numparts; i++) {
            parent = m->anims[i].parent;
            part = m->anims[i].part;
            if (m->anims[i].bone > 0) {
                bm = &m->bonemats[m->anims[i].bone];
                if (bm)
                    inv = *FMatrixInvert(bm);
            } else {
                bm = 0;
            }
            g_PartMats[i] = mats[i];
            if (m->anims[i].flags & 1) {
                sx = sy = sz = 1.0f;
                if (m->anims[i].flags & 0x10) {
                    if (m->anims[i].scale[0].kind)
                        sx = sy = sz = CtrlValueNow(&m->anims[i].scale[0]) * (1.0f / 65536.0f);
                } else if (m->anims[i].flags & 0x20) {
                    if (m->anims[i].scale[0].kind)
                        sx = CtrlValueNow(&m->anims[i].scale[0]) * (1.0f / 65536.0f);
                    if (m->anims[i].scale[1].kind)
                        sy = CtrlValueNow(&m->anims[i].scale[1]) * (1.0f / 65536.0f);
                    if (m->anims[i].scale[2].kind)
                        sz = CtrlValueNow(&m->anims[i].scale[2]) * (1.0f / 65536.0f);
                }
                flags = m->anims[i].flags;
                if (flags & 2) {
                    pm = mats[part];
                    pm.m[12] = pm.m[13] = pm.m[14] = 0.0f;
                    pv = &m->parts[part];
                    FTranslation(&t, -(sx * pv->pivot[0]), -(sy * pv->pivot[1]), -(sz * pv->pivot[2]));
                    t.m[10] = sz;
                    t.m[0] = sx;
                    t.m[5] = sy;
                    if (bm)
                        t = *FMulMatrix(&t, bm);
                    if (m->anims[i].rate[2] != 0.0f) {
                        FRotationZ(&r, timef * m->anims[i].rate[2]);
                        t = *FMulMatrix(&t, &r);
                    }
                    if (m->anims[i].rate[1] != 0.0f) {
                        FRotationX(&r, timef * m->anims[i].rate[1]);
                        t = *FMulMatrix(&t, &r);
                    }
                    if (m->anims[i].rate[0] != 0.0f) {
                        FRotationY(&r, timef * m->anims[i].rate[0]);
                        t = *FMulMatrix(&t, &r);
                    }
                    if (bm)
                        t = *FMulMatrix(&t, &inv);
                    t = *FMulMatrix(&t, &pm);
                    pv = &m->parts[part];
                    x = pv->pivot[0];
                    y = pv->pivot[1];
                    z = pv->pivot[2];
                    p = &g_PartMats[parent];
                    vx2 = z * p->m[8] + y * p->m[4] + x * p->m[0] + p->m[12];
                    vy2 = z * p->m[9] + y * p->m[5] + x * p->m[1] + p->m[13];
                    vz2 = z * p->m[10] + y * p->m[6] + x * p->m[2] + p->m[14];
                    t.m[12] += vx2;
                    t.m[13] += vy2;
                    t.m[14] += vz2;
                    g_PartMats[i] = t;
                } else if (flags & 4) {
                    pm = mats[part];
                    pm.m[12] = pm.m[13] = pm.m[14] = 0.0f;
                    pv = &m->parts[part];
                    FTranslation(&t, -(sx * pv->pivot[0]), -(sy * pv->pivot[1]), -(sz * pv->pivot[2]));
                    t.m[0] = sx;
                    t.m[5] = sy;
                    t.m[10] = sz;
                    if (bm)
                        t = *FMulMatrix(&t, bm);
                            if (m->anims[i].flags & 8) {
                        if (m->anims[i].rot[2].kind) {
                            FRotationZ(&r, CtrlValueNow(&m->anims[i].rot[2]) * 1.4980282e-06f);
                            t = *FMulMatrix(&t, &r);
                        }
                        if (m->anims[i].rot[1].kind) {
                            FRotationX(&r, CtrlValueNow(&m->anims[i].rot[1]) * 1.4980282e-06f);
                            t = *FMulMatrix(&t, &r);
                        }
                        if (m->anims[i].rot[0].kind) {
                            FRotationY(&r, CtrlValueNow(&m->anims[i].rot[0]) * 1.4980282e-06f);
                            t = *FMulMatrix(&t, &r);
                        }
                    } else {
                        if (m->anims[i].rot[0].kind) {
                            FRotationY(&r, CtrlValueNow(&m->anims[i].rot[0]) * 1.4980282e-06f);
                            t = *FMulMatrix(&t, &r);
                        }
                        if (m->anims[i].rot[1].kind) {
                            FRotationX(&r, CtrlValueNow(&m->anims[i].rot[1]) * 1.4980282e-06f);
                            t = *FMulMatrix(&t, &r);
                        }
                        if (m->anims[i].rot[2].kind) {
                            FRotationZ(&r, CtrlValueNow(&m->anims[i].rot[2]) * 1.4980282e-06f);
                            t = *FMulMatrix(&t, &r);
                        }
                    }
                    if (bm)
                        t = *FMulMatrix(&t, &inv);
                    t = *FMulMatrix(&t, &pm);
                    pv = &m->parts[part];
                    x = pv->pivot[0];
                    y = pv->pivot[1];
                    z = pv->pivot[2];
                    p = &g_PartMats[parent];
                    vx4 = y * p->m[4] + z * p->m[8] + x * p->m[0] + p->m[12];
                    vy4 = y * p->m[5] + x * p->m[1] + z * p->m[9] + p->m[13];
                    vz4 = y * p->m[6] + x * p->m[2] + z * p->m[10] + p->m[14];
                    t.m[12] += vx4;
                    t.m[13] += vy4;
                    t.m[14] += vz4;
                    g_PartMats[i] = t;
                } else if (flags & 0x100) {
                    pv = &m->parts[i];
                    x = pv->pivot[0];
                    y = pv->pivot[1];
                    z = pv->pivot[2];
                    wx = z * mats[i].m[8] + x * mats[i].m[0] + y * mats[i].m[4] + mats[i].m[12];
                    wy = z * mats[i].m[9] + y * mats[i].m[5] + x * mats[i].m[1] + mats[i].m[13];
                    wz = z * mats[i].m[10] + y * mats[i].m[6] + x * mats[i].m[2] + mats[i].m[14];
                    g_PartMats[i] = *(MDTMATRIX *)&g_b808c8;
                    ax = z * sz * g_b808c8._31 + y * sy * g_b808c8._21 + x * sx * g_b808c8._11;
                    ay = z * sz * g_b808c8._32 + y * sy * g_b808c8._22 + x * sx * g_b808c8._12;
                    az = z * sz * g_b808c8._33 + y * sy * g_b808c8._23 + x * sx * g_b808c8._13;
                    g_PartMats[i].m[12] = wx - ax;
                    g_PartMats[i].m[13] = wy - ay;
                    g_PartMats[i].m[14] = wz - az;
                    memset(&sm, 0, sizeof(sm));
                    sm.m[5] = sy;
                    sm.m[0] = sx;
                    sm.m[10] = sz;
                    g_PartMats[i] = *FMulMatrix(&sm, &g_PartMats[i]);
                } else if (flags & 0x200) {
                    pv = &m->parts[i];
                    x = pv->pivot[0];
                    y = pv->pivot[1];
                    z = pv->pivot[2];
                    ux = z * mats[i].m[8] + x * mats[i].m[0] + y * mats[i].m[4] + mats[i].m[12];
                    uy = z * mats[i].m[9] + y * mats[i].m[5] + x * mats[i].m[1] + mats[i].m[13];
                    uz = z * mats[i].m[10] + y * mats[i].m[6] + x * mats[i].m[2] + mats[i].m[14];
                    g_PartMats[i] = *(MDTMATRIX *)&g_b808c8;
                    bx = z * g_b808c8._31 + y * g_b808c8._21 + x * g_b808c8._11;
                    by = z * g_b808c8._32 + y * g_b808c8._22 + x * g_b808c8._12;
                    bz = z * g_b808c8._33 + y * g_b808c8._23 + x * g_b808c8._13;
                    g_PartMats[i].m[12] = ux - bx;
                    g_PartMats[i].m[13] = uy - by;
                    g_PartMats[i].m[14] = uz - bz;
                    g_PartMats[i].m[4] = 0.0f;
                    g_PartMats[i].m[5] = 1.0f;
                    g_PartMats[i].m[6] = 0.0f;
                    g_PartMats[i].m[8] = -(g_PartMats[i].m[2] * g_PartMats[i].m[5]);
                    g_PartMats[i].m[9] = g_PartMats[i].m[4] * g_PartMats[i].m[2] - g_PartMats[i].m[6] * g_PartMats[i].m[0];
                    g_PartMats[i].m[10] = g_PartMats[i].m[0] * g_PartMats[i].m[5] - g_PartMats[i].m[1] * g_PartMats[i].m[4];
                } else {
                    pm = mats[part];
                    pm.m[12] = pm.m[13] = pm.m[14] = 0.0f;
                    pv = &m->parts[part];
                    FTranslation(&t, -(sx * pv->pivot[0]), -(sy * pv->pivot[1]), -(sz * pv->pivot[2]));
                    t.m[0] = sx;
                    t.m[5] = sy;
                    t.m[10] = sz;
                    t = *FMulMatrix(&t, &pm);
                    pv = &m->parts[part];
                    x = pv->pivot[0];
                    y = pv->pivot[1];
                    z = pv->pivot[2];
                    p = &g_PartMats[parent];
                    vxd = z * p->m[8] + y * p->m[4] + x * p->m[0] + p->m[12];
                    vyd = z * p->m[9] + y * p->m[5] + x * p->m[1] + p->m[13];
                    vzd = z * p->m[10] + y * p->m[6] + x * p->m[2] + p->m[14];
                    t.m[12] += vxd;
                    t.m[13] += vyd;
                    t.m[14] += vzd;
                    g_PartMats[i] = t;
                }
                g_PartMats[i].m[15] = mats[part].m[15];
            } else {
                pv = &m->parts[part];
                x = pv->pivot[0];
                y = pv->pivot[1];
                z = pv->pivot[2];
                pm = mats[part];
                pm.m[12] = pm.m[13] = pm.m[14] = 0.0f;
                FTranslation(&t, -x, -y, -z);
                t = *FMulMatrix(&t, &pm);
                p = &g_PartMats[parent];
                vxn = z * p->m[8] + y * p->m[4] + x * p->m[0] + p->m[12];
                vyn = z * p->m[9] + y * p->m[5] + x * p->m[1] + p->m[13];
                vzn = z * p->m[10] + y * p->m[6] + x * p->m[2] + p->m[14];
                t.m[12] += vxn;
                t.m[13] += vyn;
                t.m[14] += vzn;
                g_PartMats[i] = t;
                g_PartMats[i].m[15] = mats[part].m[15];
            }
        }
        if (world) {
            for (i = 0; i < m->numparts; i++) {
                if (mats[i].m[15] != 0.0f)
                    g_PartMats[i] = *FMulMatrix(&g_PartMats[i], world);
                else
                    g_PartMats[i].m[15] = 0.0f;
            }
        }
        return g_PartMats;
    }
    if (!world)
        return mats;
    for (i = 0; i < m->numparts; i++) {
        if (mats[i].m[15] != 0.0f)
            g_PartMats[i] = *FMulMatrix(&mats[i], world);
        else
            g_PartMats[i].m[15] = 0.0f;
    }
    return g_PartMats;
}

// The meshes of a skinned mesh (type 3; MDTMESH +0x54).
struct MDTSKINNED {
    MDTLISTS *lists;                            // +0x00 (the primitives are MDTSKIN)
    int unknown04;
    MDTSTREAM *stream;                          // +0x08
};
extern int g_NumFound;                                       // 0xbf6f08 (lights.cpp)
extern int g_FoundLights[];                                  // 0xc4af4c (lights.cpp)
#define g_SunColor ((float *)((char *)&g_SceneLights + 4))   // 0xb80a14 (texcache.cpp)
extern "C" {
int LightVisible(int id);                                    // 0x50d230 (render.h)
int GetLightConsts(int id, float *pos, float *color, float *atten); // 0x50d2a0 (render.h)
}

// A skinned part with the blend of the card: the matrices of its bones
// as the world matrices, and its stream.
static inline void HwSkinPart(MDTSKIN *s, D3DMATRIX *mats, IDirect3DVertexBuffer8 *vb, IDirect3DIndexBuffer8 *ib, MDTSTREAM *st, DWORD shader)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    int i;

    for (i = 0; i < s->numbones; i++)
        dev->SetTransform(D3DTS_WORLDMATRIX(i), &mats[s->bones[i]]);
    dev->SetStreamSource(0, vb, st->stride);
    dev->SetIndices(ib, s->first + st->base);
    dev->SetVertexShader(shader);
}

// 0x500050: a skinned mesh (type 3) in the mode of SetVertexBlend (1: the
// vertex shader, with up to three lights of the stage; 2: in software; 3:
// the blend of the card): for each pass of the textures, the parts of its
// two lists. A stage with the flag 1 is drawn again for each light that
// is found. A retail bug: a list of triangles is drawn with one vertex
// less than a strip (p->count, not p->count + 1).
// near (retail's size and slots; i, j and reg are locals of their blocks).
// Left: (1) retail's zero register after SetMaterialStage (`xor %edx,%edx`
// for the tests of stage and g_NumFound, i = 0, j = 0); tried: i = 0 before
// the test, `j = i`, `g_NumFound > 0`. (2) The two copies of the draw code
// are exchanged (retail loads the vtable before the `jne` of p->strip in
// the copy after the else); the else first and `continue` do not change
// it. (3) The bone loop: retail's pointer is at _44. (4) Case 2: retail
// loads the vtable after the stores of the identity.
// The nearcheck FIELD finding (0x3d0 for 0x3c4) is the bone loop
// pointer at _44: the same matrices g_ShaderBones[i + 16].
void Unknown500050(MDTMESH *m, int a, int b, int c, int mode)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    MDTLISTS *lists = ((MDTSKINNED *)m->rigid)->lists;
    MDTSTREAM *st = ((MDTSKINNED *)m->rigid)->stream;
    IDirect3DVertexBuffer8 *vb = st->vb;
    IDirect3DIndexBuffer8 *ib = st->ib;
    D3DMATRIX *mats;
    MDTSKIN *p;
    MDTSTAGE *stage;
    DWORD shader;
    int list, pass, n, r, g;

    if (!vb)
        return;
    SetVertexBlend(mode);
    mats = (D3DMATRIX *)AnimateParts(m, (MDTMATRIX *)a, (MDTMATRIX *)b);
    switch (mode) {
    case 1:
        if (g_GState->unknown28 || g_GState->unknown30)
            return;
        {
            float c9[4];

            dev->SetVertexShaderConstant(0, g_Unknownb7fe60, 4);
            c9[0] = 1023.0f;
            c9[1] = 1.0f;
            c9[2] = 255.0f;
            c9[3] = 0.0f;
            dev->SetVertexShaderConstant(9, c9, 1);
            r = (int)(g_SunColor[0] * -255.0f);
            g = (int)(g_SunColor[1] * -255.0f);
            Ghw_Set83c(GColor((int)(g_SunColor[2] * 255.0f) - (r << 16) - (g << 8)));
        }
        break;
    case 2:
        SetVertexBlend(2);
        g_SkinVB.m_Discard = 1;
        {
            D3DXMATRIX id;

            dev->SetTransform(D3DTS_WORLD, D3DXMatrixIdentity(&id));
        }
        break;
    }
    for (list = 0; list < 2; list++) {
        for (pass = 0; pass < g_Unknown64b4f8; pass++) {
            if (list == 0) {
                n = lists->n0;
                p = (MDTSKIN *)lists->p0;
            } else {
                n = lists->n1;
                p = (MDTSKIN *)lists->p1;
            }
            for (; n > 0; n--) {
                stage = SetMaterialStage((MDTMAT *)((MDTPRIM *)p)->tex, pass);
                if (stage) {
                    switch (mode) {
                    case 1:
                        shader = stage->shader;
                        if ((stage->flags2 & 2) && g_NumFound) {
                            float pos[4], color[4], atten[4];
                            int i = 0;
                            int reg = 0x16;

                            for (int j = 0; j < g_NumFound; j++) {
                                if (LightVisible(g_FoundLights[j]) && !GetLightConsts(g_FoundLights[j], pos, color, atten)) {
                                    dev->SetVertexShaderConstant(reg - 1, pos, 1);
                                    dev->SetVertexShaderConstant(reg, color, 1);
                                    dev->SetVertexShaderConstant(reg + 1, atten, 1);
                                    i++;
                                    reg += 3;
                                }
                                if (reg >= 0x1f)
                                    break;
                            }
                            shader = (&stage->shader)[i];
                        }
                        ShaderSkinPart(p, (D3DXMATRIX *)mats, vb, ib, st, shader);
                        if (pass > 0)
                            dev->SetPixelShaderConstant(5, &g_Unknownb7fe60[0x28], 1);
                        else
                            dev->SetPixelShaderConstant(5, &g_Unknownb7fe60[0x18], 1);
                        break;
                    case 2:
                        SkinPart(p, mats, (int)vb, ib, (int)st, st->verts);
                        break;
                    case 3:
                        HwSkinPart(p, mats, vb, ib, st, st->shader);
                        break;
                    }
                    if (stage->flags2 & 1) {
                        for (int j = 0; j < g_NumFound; j++) {
                            float pos[4], color[4], atten[4];

                            if (LightVisible(g_FoundLights[j]) && !GetLightConsts(g_FoundLights[j], pos, color, atten)) {
                                dev->SetVertexShaderConstant(0x15, pos, 1);
                                dev->SetVertexShaderConstant(0x16, color, 1);
                                dev->SetVertexShaderConstant(0x17, atten, 1);
                                if (mode == 1) {
                                    for (int i = 0; i < p->numbones; i++) {
                                        D3DXVec3TransformCoord((D3DXVECTOR3 *)&g_ShaderBones[i]._41, (D3DXVECTOR3 *)pos, (D3DXMATRIX *)&g_ShaderBones[i + 16]);
                                        g_ShaderBones[i]._44 = 1.0f;
                                    }
                                    dev->SetVertexShaderConstant(0x20, g_ShaderBones, p->numbones * 4);
                                }
                                if (!((MDTPRIM *)p)->strip) {
                                    dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, p->count, ((MDTPRIM *)p)->first + st->ibase, ((MDTPRIM *)p)->nidx / 3);
                                    g_GClip.left += ((MDTPRIM *)p)->nidx / 3;
                                    g_GClip.top += p->count + 1;
                                    g_GClip.right++;
                                } else {
                                    dev->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, p->count + 1, ((MDTPRIM *)p)->first + st->ibase, ((MDTPRIM *)p)->nidx - 2);
                                    g_GClip.left += ((MDTPRIM *)p)->nidx - 2;
                                    g_GClip.top += p->count + 1;
                                    g_GClip.bottom++;
                                }
                            }
                        }
                    } else {
                        if (!((MDTPRIM *)p)->strip) {
                            dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, p->count, ((MDTPRIM *)p)->first + st->ibase, ((MDTPRIM *)p)->nidx / 3);
                            g_GClip.left += ((MDTPRIM *)p)->nidx / 3;
                            g_GClip.top += p->count + 1;
                            g_GClip.right++;
                        } else {
                            dev->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, p->count + 1, ((MDTPRIM *)p)->first + st->ibase, ((MDTPRIM *)p)->nidx - 2);
                            g_GClip.left += ((MDTPRIM *)p)->nidx - 2;
                            g_GClip.top += p->count + 1;
                            g_GClip.bottom++;
                        }
                    }
                }
                p = (MDTSKIN *)((char *)p + sizeof(MDTPRIM) + ((MDTPRIM *)p)->nidx * 2);
            }
        }
    }
    SetVertexBlend(0);
    Ghw_Draw2D(0, 1, (int)&s_Identity);
}

// 0x500750: a rigid mesh (type 2): for each pass of the textures, the
// primitives of its two lists, each one with the matrices of its two
// bones. The counts of the frame are in g_GClip (indices, vertices,
// lists, strips).
void Unknown500750(MDTMESH *m, int a, int b, int c)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    MDTBUFS *bufs = m->rigid->bufs;
    MDTLISTS *lists = m->rigid->lists;
    IDirect3DVertexBuffer8 *vb = bufs->vb;
    IDirect3DIndexBuffer8 *ib = bufs->ib;
    D3DMATRIX *mats;
    MDTPRIM *p;
    int list, pass, n;

    if (!vb)
        return;
    mats = (D3DMATRIX *)AnimateParts(m, (MDTMATRIX *)a, (MDTMATRIX *)b);
    SetVertexBlend(4);
    for (list = 0; list < 2; list++) {
        for (pass = 0; pass < g_Unknown64b4f8; pass++) {
            if (list == 0) {
                n = lists->n0;
                p = lists->p0;
            } else {
                n = lists->n1;
                p = lists->p1;
            }
            for (; n > 0; n--) {
                if (SetMaterialStage((MDTMAT *)p->tex, pass)) {
                    dev->SetTransform(D3DTS_WORLDMATRIX(0), &mats[p->bone0]);
                    dev->SetTransform(D3DTS_WORLDMATRIX(1), &mats[p->bone1]);
                    dev->SetStreamSource(0, vb, bufs->stride);
                    dev->SetIndices(ib, bufs->vbase + p->vbase);
                    dev->SetVertexShader(0x216);
                    if (!p->strip) {
                        dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, p->nverts, p->first + bufs->ibase, p->nidx / 3);
                        g_GClip.left += p->nidx / 3;
                        g_GClip.top += p->nverts + 1;
                        g_GClip.right++;
                    } else {
                        dev->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, p->nverts, p->first + bufs->ibase, p->nidx - 2);
                        g_GClip.left += p->nidx - 2;
                        g_GClip.top += p->nverts + 1;
                        g_GClip.bottom++;
                    }
                }
                p = (MDTPRIM *)((char *)p + sizeof(MDTPRIM) + p->nidx * 2);
            }
        }
    }
    SetVertexBlend(0);
    Ghw_Draw2D(0, 1, (int)&s_Identity);
}

// The buffers of a queued mesh (MDTDRAW +0x44): those of the fixed
// function and those of the vertex shader, and the vertex format.
struct MDTQBUFS {
    IDirect3DVertexBuffer8 *vb;                 // +0x00
    IDirect3DIndexBuffer8 *ib;                  // +0x04
    int vbase;                                  // +0x08
    int ibase;                                  // +0x0c
    int stride;                                 // +0x10
    int blend;                                  // +0x14, the vertex blend
};
struct MDTQMESH {
    MDTQBUFS fixed;                             // +0x00
    MDTQBUFS shader;                            // +0x18
    DWORD fvf;                                  // +0x30
};
// A queued draw and its distance, to sort.
struct MDTSORT {
    MDTDRAW *d;
    float dist;
};
extern "C" int PackColor(float r, float g, float b);         // 0x4fc310 (texcache.cpp)
extern GSTATE g_GStates[256];                                // 0xb7a248 (gsys.cpp)
#define g_Unknownb80a14 ((float *)((char *)&g_SceneLights + 4)) // 0xb80a14 (texcache.cpp), the colour of the sun

// The primitive of a queued draw.
#define QPRIM(d) ((MDTPRIM *)(d)->pmat)

// 0x4fe810: the queued draws (g_Draws), far ones
// first: for each one its buffers, its matrices (or the constants of its
// vertex shader) and each pass of its material.
void Unknown4fe810(void)
{
    MDTSORT *list, *l, t;
    IDirect3DDevice8 *dev;
    MDTDRAW *d;
    MDTQBUFS *b;
    MDTQMESH *q;
    MDTSTAGE *st;
    D3DXMATRIX m;
    IDirect3DIndexBuffer8 *ib;
    DWORD vs;
    int i, j, k, pass, shader, blend;

    list = (MDTSORT *)malloc(g_Unknownb7a040 * sizeof(MDTSORT));
    for (i = 0; i < g_Unknownb7a040; i++) {
        list[i].d = &g_Draws[i];
        list[i].dist = g_Draws[i].dist;
    }
    for (i = 0; i < g_Unknownb7a040; i++) {
        l = list;
        for (j = 0; j < g_Unknownb7a040 - i - 1; j++, l++) {
            if (l[0].dist < l[1].dist) {
                MDTSORT *a = &l[0], *n = &l[1];

                t = *a;
                *a = *n;
                *n = t;
            }
        }
    }
    g_GState[1] = g_GState[0];
    g_GState++;
    g_GState->unknown1c = 0;
    dev = Ghw_GetDevice();
    Unknown4fedc0();
    for (k = 0; k < g_Unknownb7a040; k++) {
        d = list[k].d;
        q = (MDTQMESH *)d->unknown44;
        if (d->mat->stages[0]->shader) {
            vs = ((MDTMAT *)QPRIM(d)->tex)->stages[0]->shader;
            b = &q->shader;
            shader = 1;
        } else {
            vs = q->fvf;
            b = &q->fixed;
            shader = 0;
        }
        ib = b->ib;
        blend = b->blend;
        dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, blend);
        g_SoftwareBlend = blend != 0;
        if (shader) {
            IDirect3DDevice8 *dev2 = Ghw_GetDevice();
            D3DXMatrixMultiply(&m, (D3DXMATRIX *)&d->matrix, &g_Unknownbea700);
            D3DXMatrixTranspose(&m, &m);
            dev2->SetVertexShaderConstant(0, &m, 4);
            D3DXMatrixTranspose(&m, (D3DXMATRIX *)&d->matrix);
            dev2->SetVertexShaderConstant(4, &m, 4);
            D3DXMatrixInverse(&m, 0, (D3DXMATRIX *)&d->matrix);
            dev2->SetVertexShaderConstant(0x28, &m, 4);
            Ghw_Set83c(PackColor(g_Unknownb80a14[0], g_Unknownb80a14[1], g_Unknownb80a14[2]));
        } else
            dev->SetTransform(D3DTS_WORLD, &d->matrix);
        for (pass = 0; pass < g_Unknown64b4f8; pass++) {
            st = SetMaterialStage(d->mat, pass);
            if (!st)
                continue;
            if (shader) {
                vs = st->shader;
                dev->SetVertexShader(vs);
                if (pass > 0)
                    dev->SetPixelShaderConstant(5, &g_Unknownb7fe60[0x28], 1);
                else
                    dev->SetPixelShaderConstant(5, &g_Unknownb7fe60[0x18], 1);
                if (g_GSysCaps.m_6c) {
                    if (g_GState->unknown28) {
                        D3DXMATRIX ms[2];
                        IDirect3DDevice8 *dev2 = Ghw_GetDevice();
                        D3DXMatrixMultiply(&ms[0], (D3DXMATRIX *)&d->matrix, (D3DXMATRIX *)&g_Unknownbe8a70[3]);
                        D3DXMatrixTranspose(&ms[0], &ms[0]);
                        D3DXMatrixTranspose(&ms[1], (D3DXMATRIX *)&d->matrix);
                        dev2->SetVertexShaderConstant(0, ms, 8);
                        D3DXMatrixInverse(&ms[0], 0, (D3DXMATRIX *)&d->matrix);
                        dev2->SetVertexShaderConstant(0x28, ms, 4);
                    } else {
                        D3DXMATRIX ms[2];
                        IDirect3DDevice8 *dev2 = Ghw_GetDevice();
                        D3DXMatrixMultiply(&ms[0], (D3DXMATRIX *)&d->matrix, (D3DXMATRIX *)&g_Unknownbe8a70[pass]);
                        D3DXMatrixTranspose(&ms[0], &ms[0]);
                        D3DXMatrixTranspose(&ms[1], (D3DXMATRIX *)&d->matrix);
                        dev2->SetVertexShaderConstant(0, ms, 8);
                        D3DXMatrixInverse(&ms[0], 0, (D3DXMATRIX *)&d->matrix);
                        dev2->SetVertexShaderConstant(0x28, ms, 4);
                    }
                }
            }
            g_Unknownb7a008 = d->alpha;
            g_Unknownb80800 = d->color;
            SetStageLight(d->mat, st);
            dev->SetStreamSource(0, b->vb, b->stride);
            dev->SetVertexShader(vs);
            dev->SetIndices(ib, QPRIM(d)->vbase + b->vbase);
            if (!QPRIM(d)->strip) {
                dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, QPRIM(d)->nverts + 1, QPRIM(d)->first + b->ibase, QPRIM(d)->nidx / 3);
                g_GClip.left += QPRIM(d)->nidx / 3;
                g_GClip.top += QPRIM(d)->nverts + 1;
                g_GClip.right++;
            } else {
                dev->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, QPRIM(d)->nverts + 1, QPRIM(d)->first + b->ibase, QPRIM(d)->nidx - 2);
                g_GClip.left += QPRIM(d)->nidx - 2;
                g_GClip.top += QPRIM(d)->nverts + 1;
                g_GClip.bottom++;
            }
        }
    }
    if (g_GState > g_GStates)
        g_GState--;
    Ghw_Draw2D(0, 1, (int)&s_Identity);
    free(list);
    g_Unknownb7a040 = 0;
    dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, 0);
    g_SoftwareBlend = 0;
}

// A primitive of a part (0x28 bytes and its nidx indices).
struct MDTGPRIM {
    MDTMAT *mat;                                // +0x00
    int first;                                  // +0x04, the first index
    unsigned short nidx;                        // +0x08
    short unknown0a;
    int strip;                                  // +0x0c, 1: a strip, 0: a list
    int vbase;                                  // +0x10
    int nverts;                                 // +0x14
    char unknown18[0x28 - 0x18];
};
// The two lists of primitives of a part: the first one is drawn now, the
// second one is queued (or drawn after the first one).
struct MDTGLISTS {
    MDTGPRIM *p0;                               // +0x00
    int n0;                                     // +0x04
    MDTGPRIM *p1;                               // +0x08
    int n1;                                     // +0x0c
};
#define NEXTGPRIM(p) ((MDTGPRIM *)((char *)(p) + sizeof(MDTGPRIM) + (p)->nidx * 2))
extern int g_NumSet;                                         // 0xc4ef50 (lights.cpp)
struct GHWCAPS;
extern "C++" GHWCAPS g_GSysCaps;
#define g_Unknownb80768 (*(int *)((char *)&g_GSysCaps + 0x48)) // g_GSysCaps+0x48; 0xb80768 (texcache.cpp's .bss)
extern "C" {
void SetLightView2(int owner, int owner2);                   // 0x50d210 (render.h)
int EnableFoundLights(void);                                 // 0x50d6c0 (render.h)
void QueueDraw(int mesh, D3DMATRIX *m, int a, MDTMAT **pmat, float dist); // 0x4fe6e0
}

// 0x4ff0c0: the parts of a mesh: for each part with a matrix, its lights,
// its vertex shader constants or its world matrix, then for each pass of
// the textures the primitives of its first list (a stage with the flag 1
// is drawn again for each light that is found, at most four). The
// primitives of the second list go into the queue (g_Draws) with the
// depth of the part, or with the flag 1 of c (or the state +0x2c) they
// are drawn now with the first stage.
// near (1 byte less): retail keeps the part in esi (saved in -0x10) and
// qm in ebx; ebx is also bufs in the loop of the primitives, loaded again
// from the slot of qm at the end of the body only. Ours keeps the part in
// ebx. Retail loads lists->n0 into a register for the test of j. Tried:
// `bufs = &qm->fixed` before the pass loop and at the end of the body
// (retail's registers at the start, part not saved, 5 bytes less),
// m->parts[i] at each use (worse), locals of the second loop in its block.
void Unknown4ff0c0(int mesh, int a, int b, int c)
{
    MDTMESH *m = (MDTMESH *)mesh;
    IDirect3DDevice8 *dev;
    IDirect3DVertexBuffer8 *lastvb;
    MDTMATRIX *pm;
    MDTPART *part;
    MDTQMESH *qm;
    MDTQBUFS *bufs;
    MDTGLISTS *lists;
    MDTGPRIM *prim;
    MDTSTAGE *st;
    DWORD vs;
    int any, i, j, k, n, pass, blend;
    float depth;
    float pos[4], color[4], atten[4];
    D3DXMATRIX m1;

    dev = Ghw_GetDevice();
    lastvb = 0;
    pm = AnimateParts(m, (MDTMATRIX *)a, (MDTMATRIX *)b);
    any = 0;
    for (i = 0; i < m->numparts; i++) {
        if (pm[i].m[15] != 0.0f && m->parts[i].flags)
            any = 1;
    }
    if (any)
        Unknown4fedc0();
    for (i = 0; i < m->numparts; i++) {
        if (pm[i].m[15] == 0.0f)
            continue;
        part = &m->parts[i];
        qm = part->qmesh;
        lists = part->lists;
        SetLightView2(0, i);
        EnableFoundLights();
        if (part->flags) {
            blend = qm->shader.blend;
            dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, blend);
            g_SoftwareBlend = blend != 0;
            IDirect3DDevice8 *dev2 = Ghw_GetDevice();
            D3DXMatrixMultiply(&m1, (D3DXMATRIX *)&pm[i], &g_Unknownbea700);
            D3DXMatrixTranspose(&m1, &m1);
            dev2->SetVertexShaderConstant(0, &m1, 4);
            D3DXMatrixTranspose(&m1, (D3DXMATRIX *)&pm[i]);
            dev2->SetVertexShaderConstant(4, &m1, 4);
            D3DXMatrixInverse(&m1, 0, (D3DXMATRIX *)&pm[i]);
            dev2->SetVertexShaderConstant(0x28, &m1, 4);
            Ghw_Set83c(g_Unknownb80714);
        }
        if (part->world || g_GState->unknown24) {
            blend = qm->fixed.blend;
            dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, blend);
            g_SoftwareBlend = blend != 0;
            dev->SetTransform(D3DTS_WORLD, (D3DMATRIX *)&pm[i]);
        }
        for (pass = 0; pass < g_Unknown64b4f8; pass++) {
            prim = lists->p0;
            for (j = 0; j < lists->n0; j++, prim = NEXTGPRIM(prim)) {
                st = SetMaterialStage(prim->mat, pass);
                if (!st)
                    continue;
                bufs = &qm->fixed;
                if (g_GState->unknown24) {
                    vs = ((MDTQMESH *)bufs)->fvf;
                } else if (st->shader) {
                    if (st->flags2 & 4)
                        vs = (&st->shader)[g_Unknownb80a10 != 0];
                    else
                        vs = st->shader;
                    bufs = &((MDTQMESH *)bufs)->shader;
                    if (pass > 0)
                        dev->SetPixelShaderConstant(5, &g_Unknownb7fe60[0x28], 1);
                    else
                        dev->SetPixelShaderConstant(5, &g_Unknownb7fe60[0x18], 1);
                    if (g_GSysCaps.m_6c) {
                        if (g_GState->unknown28) {
                            D3DXMATRIX ms[2];
                            IDirect3DDevice8 *dev2 = Ghw_GetDevice();
                            D3DXMatrixMultiply(&ms[0], (D3DXMATRIX *)&pm[i], (D3DXMATRIX *)&g_Unknownbe8a70[3]);
                            D3DXMatrixTranspose(&ms[0], &ms[0]);
                            D3DXMatrixTranspose(&ms[1], (D3DXMATRIX *)&pm[i]);
                            dev2->SetVertexShaderConstant(0, ms, 8);
                            D3DXMatrixInverse(&ms[0], 0, (D3DXMATRIX *)&pm[i]);
                            dev2->SetVertexShaderConstant(0x28, ms, 4);
                        } else {
                            D3DXMATRIX ms[2];
                            IDirect3DDevice8 *dev2 = Ghw_GetDevice();
                            D3DXMatrixMultiply(&ms[0], (D3DXMATRIX *)&pm[i], (D3DXMATRIX *)&g_Unknownbe8a70[pass]);
                            D3DXMatrixTranspose(&ms[0], &ms[0]);
                            D3DXMatrixTranspose(&ms[1], (D3DXMATRIX *)&pm[i]);
                            dev2->SetVertexShaderConstant(0, ms, 8);
                            D3DXMatrixInverse(&ms[0], 0, (D3DXMATRIX *)&pm[i]);
                            dev2->SetVertexShaderConstant(0x28, ms, 4);
                        }
                    }
                } else {
                    vs = ((MDTQMESH *)bufs)->fvf;
                }
                blend = bufs->blend;
                dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, blend);
                g_SoftwareBlend = blend != 0;
                dev->SetStreamSource(0, bufs->vb, bufs->stride);
                lastvb = bufs->vb;
                dev->SetVertexShader(vs);
                dev->SetIndices(bufs->ib, bufs->vbase + prim->vbase);
                if (st->flags2 & 1) {
                    n = 0;
                    for (k = 0; k < g_NumSet; k++) {
                        if (LightVisible(g_FoundLights[k]) && !GetLightConsts(g_FoundLights[k], pos, color, atten)) {
                            if (++n > 4)
                                break;
                            dev->SetVertexShaderConstant(0x15, pos, 1);
                            dev->SetVertexShaderConstant(0x16, color, 1);
                            dev->SetVertexShaderConstant(0x17, atten, 1);
                            if (g_Unknownb80768) {
                                if (!prim->strip) {
                                    dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, prim->nverts + 1, bufs->ibase + prim->first, prim->nidx / 3);
                                    g_GClip.left += prim->nidx / 3;
                                    g_GClip.top += prim->nverts + 1;
                                    g_GClip.right++;
                                } else {
                                    dev->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, prim->nverts + 1, bufs->ibase + prim->first, prim->nidx - 2);
                                    g_GClip.left += prim->nidx - 2;
                                    g_GClip.top += prim->nverts + 1;
                                    g_GClip.bottom++;
                                }
                            }
                        }
                    }
                } else if (!prim->strip) {
                    dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, prim->nverts + 1, bufs->ibase + prim->first, prim->nidx / 3);
                    g_GClip.left += prim->nidx / 3;
                    g_GClip.top += prim->nverts + 1;
                    g_GClip.right++;
                } else {
                    dev->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, prim->nverts + 1, bufs->ibase + prim->first, prim->nidx - 2);
                    g_GClip.left += prim->nidx - 2;
                    g_GClip.top += prim->nverts + 1;
                    g_GClip.bottom++;
                }
            }
        }
    }
    if (!g_GState->unknown28) {
        for (i = 0; i < m->numparts; i++) {
            if (pm[i].m[15] == 0.0f)
                continue;
            part = &m->parts[i];
            qm = part->qmesh;
            lists = part->lists;
            prim = lists->p1;
            if (!(c & 1) && !g_GState->unknown2c) {
                depth = g_Unknownbea768._23 * pm[i].m[13] + g_Unknownbea768._13 * pm[i].m[12]
                        + g_Unknownbea768._33 * pm[i].m[14] + g_Unknownbea7a0;
                for (j = 0; j < lists->n1; j++, prim = NEXTGPRIM(prim)) {
                    if (!(prim->mat->allflags & g_GState->flags)
                        && (g_GState->unknown04 & prim->mat->allflags) == g_GState->unknown04)
                        QueueDraw((int)part, (D3DMATRIX *)&pm[i], (int)qm, (MDTMAT **)prim, depth - j * 1e-05f);
                }
            } else {
                if (part->flags) {
                    IDirect3DDevice8 *dev2 = Ghw_GetDevice();
                    D3DXMatrixMultiply(&m1, (D3DXMATRIX *)&pm[i], &g_Unknownbea700);
                    D3DXMatrixTranspose(&m1, &m1);
                    dev2->SetVertexShaderConstant(0, &m1, 4);
                    D3DXMatrixTranspose(&m1, (D3DXMATRIX *)&pm[i]);
                    dev2->SetVertexShaderConstant(4, &m1, 4);
                    D3DXMatrixInverse(&m1, 0, (D3DXMATRIX *)&pm[i]);
                    dev2->SetVertexShaderConstant(0x28, &m1, 4);
                }
                if (part->world)
                    dev->SetTransform(D3DTS_WORLD, (D3DMATRIX *)&pm[i]);
                dev->SetTransform(D3DTS_WORLD, (D3DMATRIX *)&pm[i]);
                for (j = 0; j < lists->n1; j++, prim = NEXTGPRIM(prim)) {
                    st = SetMaterialStage(prim->mat, 0);
                    if (!st)
                        continue;
                    if (!g_GState->unknown24 && st->shader)
                        bufs = &qm->shader;
                    else
                        bufs = &qm->fixed;
                    if (bufs->vb != lastvb) {
                        dev->SetStreamSource(0, bufs->vb, bufs->stride);
                        lastvb = bufs->vb;
                    }
                    dev->SetIndices(bufs->ib, bufs->vbase + prim->vbase);
                    if (!prim->strip) {
                        dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, prim->nverts + 1, bufs->ibase + prim->first, prim->nidx / 3);
                        g_GClip.left += prim->nidx / 3;
                        g_GClip.top += prim->nverts + 1;
                        g_GClip.right++;
                    } else {
                        dev->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, prim->nverts + 1, bufs->ibase + prim->first, prim->nidx - 2);
                        g_GClip.left += prim->nidx - 2;
                        g_GClip.top += prim->nverts + 1;
                        g_GClip.bottom++;
                    }
                }
            }
        }
    }
    dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, 0);
    g_SoftwareBlend = 0;
}
