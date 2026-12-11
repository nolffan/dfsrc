// gpermute.cpp -- GLib2's materials: their textures and their blend, the
// table of the different texture stage descriptors ("permutations")
// that the materials share, and the selection of a material on the
// device.
// The copy of the mission editor (dfbhdmed.exe), from the game's file:
// the editor links an earlier version of GLib2. A function without an
// address in the editor is not in its image (the link of the editor does
// not keep it).
// Reconstructed for dfsrc from dfbhd.exe (0x5b23c0..0x5b5330).

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <d3d8.h>
#include "../dfbhd/glib.h"

GTexture *g_StageTex[32];           // dfbhd.exe 0xe9f728: the textures that SetColors names
BYTE g_ForceB[4];                   // dfbhd.exe 0xe9f7a8: the stages that override
BYTE g_ForceA[4];                   // dfbhd.exe 0xe9f7ac: those of the materials
BYTE g_StageMode[4];                // dfbhd.exe 0xe9f7b0: the mode of each stage now
int g_NumStages;                    // dfbhd.exe 0xe9f7b4
DWORD g_NumUsedStages;              // dfbhd.exe 0xe9f7b8
int g_NumPerms;                     // dfbhd.exe 0xe9f864
GPERMENTRY g_Perms[1024];           // dfbhd.exe 0xe9f868
GMaterial *g_MatList;               // dfbhd.exe 0xecc868
int g_SrcBlend;                     // dfbhd.exe 0xe9f7bc: the blend states now
int g_DestBlend;                    // dfbhd.exe 0xe9f7c0
int g_BlendOn;                      // dfbhd.exe 0xe9f7c4
GSTAGE g_CurStage[4];               // dfbhd.exe 0xe9f7c8
extern int g_83c;                   // dfbhd.exe 0xe9683c (glib.cpp)
GEMPTY g_GPermUnknown1;             // (dfbhd.exe 0x5b23c0): the initialisers are only `ret`
GEMPTY g_GPermUnknown2;             // (dfbhd.exe 0x5b23d0)
char g_e9f028[0x100];               // dfbhd.exe 0xe9f028: the text of the override
// dfbhd.exe 0xe9f128: the matrices that the stages name (GMaterial_Draw2D); gsys.cpp
// sets [0] and [1], texcache.cpp [2], [10] and [11], gsys.cpp [12] (a
// MATRIX of the game). The count is not known: 24 fill the space to
// g_StageTex.
D3DMATRIX g_StageMatrix[24];

GPERMDATA *MakePermutation(DWORD blend);                            // 0x4859e0
void SelectPermutation(GPERMDATA *perm);                            // 0x4855f0
GPERMENTRY *FindAlphaPermutation(DWORD blend, int alpha);       // 0x4853b0
void SelectBlend(GPERMDATA *perm);                              // 0x485450
GPERMDATA *MakeAlphaPermutation(DWORD blend, int alpha);       // 0x485c50
int GetOverridePermutation(int mode, GPERMDATA *p, int a);    // 0x486d30
int GetColorPermutation(DWORD blend, GPERMDATA *p, int stage, int n); // 0x4868f0
int GetAlphaPermutation(DWORD blend, GPERMDATA *p, int stage, int n); // 0x486ec0

// The type of MakePermutation's static descriptor (an empty destructor).
struct GPERMSTATIC : GPERMDATA {
    ~GPERMSTATIC() {}
};

// 0x484a80
void GMaterial::DestroyAll()
{
    g_NumPerms = 0;
    while (g_MatList)
        delete g_MatList;
    memset(g_StageTex, 0, sizeof(g_StageTex));
    *(DWORD *)g_ForceA = 0;
    *(DWORD *)g_ForceB = 0;
    *(DWORD *)g_StageMode = 0;
}

// 0x484ae0
int GMaterial::IsValid(GMaterial *m)
{
    GMaterial *p;

    for (p = g_MatList; p; p = p->m_pNext)
        if (p == m)
            return 1;
    return 0;
}

// 0x484b10
GMaterial::GMaterial() : GObject(2)
{
    m_Flags = (m_Flags & ~3) | 4;
    m_pTex = m_pTex2 = (GTexture *)(m_14 = m_Mode = 0);
    m_Color[0] = m_Color[1] = m_Color[2] = m_Color[3] = 0;
    m_Blend = 0;
    m_Alpha = 0;
    m_pPerm = 0;
    m_38 = 0;
    memset(m_StageA, 0, sizeof(m_StageA));
    memset(m_StageB, 0, sizeof(m_StageB));
    m_pNext = g_MatList;
    g_MatList = this;
}

// 0x484b70
GMaterial::~GMaterial()
{
    GMaterial *p;

    if (g_MatList == this) {
        g_MatList = m_pNext;
    } else {
        for (p = g_MatList; p; p = p->m_pNext)
            if (p->m_pNext == this)
                p->m_pNext = m_pNext;
    }
}

// (dfbhd.exe 0x5b2500; not placed in dfbhdmed.exe). The material takes its four textures from g_StageTex.
void GMaterial::SetColors(int a, int b, int c, int d)
{
    m_Flags |= 1;
    m_Color[0] = a;
    m_Color[1] = b;
    m_Color[2] = c;
    m_Color[3] = d;
}

// 0x484ba0
void GMaterial::SetTexture(GTexture *t)
{
    m_pTex = t;
}

// 0x484bb0
void GMaterial::SetTexture2(GTexture *t)
{
    m_pTex2 = t;
}

// (dfbhd.exe 0x5b2550; not placed in dfbhdmed.exe)
void GMaterial::Set14(int v)
{
    m_14 = v;
}

// (dfbhd.exe 0x5b2560; not placed in dfbhdmed.exe)
void GMaterial::SetMode(DWORD mode)
{
    m_Mode = mode;
}

// The entry of a blend mode: from the table, or made and added to it.
static GPERMENTRY *FindBlendPermutation(DWORD blend)
{
    GPERMENTRY *e;
    GPERMDATA *p;
    int i;

    blend &= 0x3fff;
    e = g_Perms;
    for (i = 0; i < g_NumPerms; i++, e++) {
        if (e->key == blend && e->perm.color[0] == 1) {
            SelectPermutation(&e->perm);
            return e;
        }
    }
    if (g_NumPerms < 1024) {
        p = MakePermutation(blend | 0x80000);
        if (p) {
            e->perm = *p;
            e->key = blend;
            g_NumPerms++;
            return e;
        }
    }
    return 0;
}

// 0x484bc0
void GMaterial::SetBlend(DWORD blend)
{
    m_Blend = blend;
    m_Alpha = 0;
    SetTextures();
    m_pPerm = FindBlendPermutation(blend);
}

// 0x484c80
void GMaterial::SetAlpha(int a, int b)
{
    m_Blend = a;
    m_Alpha = b;
    SetTextures();
    m_pPerm = FindAlphaPermutation(a, b);
}

// The entry of the stages that the game gives: from the table, or added
// to it.
static GPERMENTRY *FindPermutation(GPERM *perm)
{
    GPERMENTRY *e;
    int i;

    if (!perm)
        return 0;
    e = g_Perms;
    for (i = 0; i < g_NumPerms; i++, e++) {
        if (e->key == (DWORD)-1 && !memcmp(&e->perm, perm, sizeof(GPERMDATA))) {
            SelectPermutation(&e->perm);
            return e;
        }
    }
    if (g_NumPerms >= 1024)
        return 0;
    e->perm = *perm;
    g_NumPerms++;
    e->key = (DWORD)-1;
    return e;
}

// (dfbhd.exe 0x5b2660; not placed in dfbhdmed.exe)
void GMaterial::SetPermutation(GPERM *perm, int pass)
{
    m_Blend = pass;
    m_Alpha = -1;
    SetTextures();
    m_pPerm = FindPermutation(perm);
}

// (dfbhd.exe 0x5b2720; not placed in dfbhdmed.exe)
void GMaterial::SetStage(int i, BYTE a, BYTE b)
{
    if (i >= 0 && i < 4) {
        m_StageA[i] = a;
        m_StageB[i] = b;
    }
}

// (dfbhd.exe 0x5b2740; not placed in dfbhdmed.exe)
void GMaterial::SetStages(BYTE a, BYTE b)
{
    int i;

    for (i = 0; i < 4; i++) {
        m_StageA[i] = a;
        m_StageB[i] = b;
    }
}

// (dfbhd.exe 0x5b2770; not placed in dfbhdmed.exe)
void GMaterial::ClearFlag4()
{
    m_Flags &= ~4;
}

// (dfbhd.exe 0x5b2780; not placed in dfbhdmed.exe)
void GMaterial::Set44(BYTE *v)
{
    m_Flags |= 2;
    if (v)
        *(DWORD *)m_44 = *(DWORD *)v;
    else
        m_44[0] = 0;
}

// (dfbhd.exe 0x5b27a0; not placed in dfbhdmed.exe)
void GMaterial::Set44(BYTE a, BYTE b, BYTE c, BYTE d)
{
    m_Flags |= 2;
    m_44[0] = a != 0;
    m_44[1] = b;
    m_44[2] = c;
    m_44[3] = d;
}

// (dfbhd.exe 0x5b27d0; not placed in dfbhdmed.exe)
void GMaterial::SetFilter(int f)
{
    g_NumStages = f;
}

// The texture of one stage.
static inline void SetStageTexture(int stage, GTexture *t)
{
    if (t) {
        t->Touch(g_Ghw.m_Frames);
        if (t->m_pTex)
            g_Ghw.m_pDevice->SetTexture(stage, t->m_pTex);
        else
            g_Ghw.m_pDevice->SetTexture(stage, 0);
        g_Ghw.m_TexClamp[stage] = ~t->m_Flags >> 1 & 1;
        g_Ghw.m_TexFlag1[stage] = t->m_Flags & 1;
    } else {
        g_Ghw.m_pDevice->SetTexture(stage, 0);
    }
}

// 0x484cc0. Sets the textures of the stages.
int GMaterial::SetTextures()
{
    GTexture *t0, *t1, *t2, *t3;

    if (!g_Ghw.m_pDevice)
        return -1;
    if (m_Flags & 1) {
        t0 = g_StageTex[m_Color[0]];
        t1 = g_StageTex[m_Color[1]];
        t2 = g_StageTex[m_Color[2]];
        t3 = g_StageTex[m_Color[3]];
    } else {
        t0 = m_pTex;
        t1 = m_pTex2;
        t2 = (GTexture *)m_14;
        t3 = (GTexture *)m_Mode;
    }
    // Retail bug: the messages of the overrides 1..3 show the texture of
    // stage 0 (see docs/RETAIL_BUGS.md).
    if (g_Ghw.m_Override[2]) {
        t0 = (GTexture *)g_Ghw.m_OverrideVal[2];
        sprintf(g_e9f028, "Override 0 - %8x\n", t0);
    }
    if (g_Ghw.m_Override[3]) {
        t1 = (GTexture *)g_Ghw.m_OverrideVal[3];
        sprintf(g_e9f028, "Override 1 - %8x\n", t0);
    }
    if (g_Ghw.m_Override[4]) {
        t2 = (GTexture *)g_Ghw.m_OverrideVal[4];
        sprintf(g_e9f028, "Override 2 - %8x\n", t0);
    }
    if (g_Ghw.m_Override[5]) {
        t3 = (GTexture *)g_Ghw.m_OverrideVal[5];
        sprintf(g_e9f028, "Override 3 - %8x\n", t0);
    }
    SetStageTexture(0, t0);
    SetStageTexture(1, t1);
    if (g_NumStages >= 3)
        SetStageTexture(2, t2);
    if (g_NumStages >= 4)
        SetStageTexture(3, t3);
    return 0;
}

// 0x484f70. The lighting of the material (m_44: on, the sources of the
// diffuse, emissive and ambient colours).
int GMaterial::SetLighting(DWORD flags)
{
    if (flags & 0x10000000) {
        g_Ghw.m_pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
    } else if (m_Flags & 2) {
        if (m_44[0]) {
            g_Ghw.m_pDevice->SetRenderState(D3DRS_LIGHTING, TRUE);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, m_44[1]);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE, m_44[3]);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_EMISSIVEMATERIALSOURCE, m_44[2]);
        } else {
            g_Ghw.m_pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
        }
    }
    return 0;
}

// 0x485010. The states of the four stages: the forced values of a stage
// (g_ForceA, g_ForceB), else those of the material.
int GMaterial::SetStageStates()
{
    int i, a;

    if (!(m_Flags & 4)) {
        GMaterial_Draw2D(0, 1, 0);
        GMaterial_Draw2D(1, 1, 0);
        GMaterial_Draw2D(2, 1, 0);
        GMaterial_Draw2D(3, 1, 0);
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (g_ForceA[i]) {
            a = g_ForceA[i];
            GMaterial_Draw2D(i, a, g_ForceB[i] ? (int)&g_StageMatrix[g_ForceB[i]] : 0);
        } else if (m_StageA[i]) {
            a = m_StageA[i];
            GMaterial_Draw2D(i, a, m_StageB[i] ? (int)&g_StageMatrix[m_StageB[i]] : 0);
        }
    }
    return 0;
}

// 0x4850b0. The texture coordinates of a stage: their source (mode 2..5:
// the set 0..3; 8, 9: their own; 12..14: the camera space position;
// 16..18: the reflection vector) and their transform (matrix).
void GMaterial_Draw2D(int stage, int mode, int matrix)
{
    if (mode != g_StageMode[stage]) {
        switch (mode) {
        case 2:
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, 0);
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, 0);
            break;
        case 3:
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, 1);
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, 0);
            break;
        case 4:
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, 2);
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, 0);
            break;
        case 5:
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, 3);
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, 0);
            break;
        case 8:
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, stage);
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, 2);
            break;
        case 9:
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, stage);
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, 3);
            break;
        case 12:
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, 2);
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, 0x20000);
            break;
        case 13:
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, 3);
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, 0x20000);
            break;
        case 14:
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, 0x103);
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, 0x20000);
            break;
        case 16:
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, 2);
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, 0x30000);
            break;
        case 17:
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, 3);
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, 0x30000);
            break;
        case 18:
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, 0x103);
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, 0x30000);
            break;
        default:
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXCOORDINDEX, stage);
            g_Ghw.m_pDevice->SetTextureStageState(stage, D3DTSS_TEXTURETRANSFORMFLAGS, 0);
            break;
        }
        g_StageMode[stage] = mode;
    }
    if (matrix)
        g_Ghw.m_pDevice->SetTransform((D3DTRANSFORMSTATETYPE)(D3DTS_TEXTURE0 + stage),
                                      (D3DMATRIX *)matrix);
}

// 0x485260. Puts the material on the device.
int GMaterial::Select(DWORD flags)
{
    SetTextures();
    if (m_pPerm) {
        if (m_pPerm->perm.m_a4) {
            SelectBlend(&m_pPerm->perm);
            g_Ghw.m_pDevice->SetPixelShader(m_pPerm->perm.m_a4);
        } else {
            SelectPermutation(&m_pPerm->perm);
            g_Ghw.m_pDevice->SetPixelShader(0);
        }
        if (m_pPerm->perm.m_a8)
            g_Ghw.m_pDevice->SetVertexShader(m_pPerm->perm.m_a8);
    }
    SetLighting(flags);
    SetStageStates();
    flags |= m_Blend;
    g_Ghw.m_c0 = ~flags >> 20 & 1;
    g_Ghw.m_c4 = ~flags >> 21 & 1;
    g_Ghw.m_cc = flags & 0x20000;
    g_Ghw.m_c8 = flags & 0x40000;
    g_Ghw.m_d0 = flags & 0x10000;
    if (flags & 0x1000000)
        g_Ghw.m_TexFlag1[0] = 1;
    if (flags & 0x2000000)
        g_Ghw.m_TexFlag1[1] = 1;
    g_Ghw.m_f4 = g_83c;
    g_Ghw.m_InClear = m_38;
    g_Ghw.m_bReady = (flags & 0x400000) ? 1 : (g_Ghw.m_154 ? 2 : 3);
    if (g_Ghw.m_Override[1])
        g_Ghw.m_InClear = g_Ghw.m_OverrideVal[1];
    g_Ghw.Flush();
    return 0;
}

// 0x4853b0. The entry of a blend mode with an alpha mode: from the table,
// or made and added to it. Retail does not inline it into SetAlpha, which
// is before it (see docs/DFBHD.md, the facts of cl 8799).
#pragma auto_inline(off)
GPERMENTRY *FindAlphaPermutation(DWORD blend, int alpha)
{
    GPERMENTRY *e;
    GPERMDATA *p;
    int i;

    blend &= 0x3fff;
    e = g_Perms;
    for (i = 0; i < g_NumPerms; i++, e++) {
        if (e->key == blend && e->perm.color[0] >= 2 && e->m_04 == alpha) {
            SelectPermutation(&e->perm);
            return e;
        }
    }
    if (g_NumPerms < 1024) {
        p = MakeAlphaPermutation(blend | 0x80000, alpha);
        if (p) {
            e->perm = *p;
            e->key = blend;
            g_NumPerms++;
            return e;
        }
    }
    return 0;
}
#pragma auto_inline(on)

// 0x485450. The blend states of a descriptor (or of the override 6).
void SelectBlend(GPERMDATA *perm)
{
    GPERMDATA tmp;
    int force;

    force = g_Ghw.m_ForceStates;
    if (g_Ghw.m_Override[6]) {
        GetOverridePermutation(g_Ghw.m_OverrideVal[6], &tmp, 0);
        perm = &tmp;
    }
    if (force) {
        g_Ghw.m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, perm->color[3]);
        if (perm->color[3]) {
            g_Ghw.m_pDevice->SetRenderState(D3DRS_SRCBLEND, perm->color[1]);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_DESTBLEND, perm->color[2]);
        }
        g_BlendOn = perm->color[3];
    } else {
        if (perm->color[3] != (DWORD)g_BlendOn)
            g_Ghw.m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, perm->color[3]);
        g_BlendOn = perm->color[3];
        if (!perm->color[3])
            return;
        if (perm->color[1] == (DWORD)g_SrcBlend && perm->color[2] == (DWORD)g_DestBlend)
            return;
        g_Ghw.m_pDevice->SetRenderState(D3DRS_SRCBLEND, perm->color[1]);
        g_Ghw.m_pDevice->SetRenderState(D3DRS_DESTBLEND, perm->color[2]);
    }
    g_SrcBlend = perm->color[1];
    g_DestBlend = perm->color[2];
}

// Sets all the states of the device again (after a reset).
// near (125/124 bytes): retail loads 2 into eax and 1 into edx together,
// stores the three 2s, pushes &p, and then stores the 1s (edx) and the 0s
// (ecx) mixed, in the order of the statements below. Ours (the statements
// in the order of retail's stores) loads 1 into eax after the stores of 2
// and puts the five stores of 1 together before the push. Tried (wave 5,
// 12 orders): when a store of 1 comes before the last store of 2 in the
// source, VC6 loads 1 first into eax and 2 into ecx or edx (the constant
// with more stores gets eax), in each order of the statements; the
// m_ForceStates store first, last and between the 2s; the natural orders
// (colour 0..3, the two blocks of the stage in both orders, descending).
// Not tried: other types for the fields (a constant of another type is
// another constant for VC6), an inline function that fills the stage.
// 0x485570
void GMaterial_ResetStates()
{
    GPERMDATA p;
    int force;

    memset(g_StageTex, 0, sizeof(g_StageTex));
    force = g_Ghw.m_ForceStates;
    memset(&p, 0, sizeof(p));
    p.color[1] = 2;
    p.stage0.state[4] = 2;
    p.stage0.state[0] = 2;
    g_Ghw.m_ForceStates = 1;
    p.color[3] = 0;
    p.color[2] = 1;
    p.color[0] = 1;
    p.stage0.state[6] = 0;
    p.stage0.state[7] = 1;
    p.stage0.state[2] = 0;
    p.stage0.state[3] = 1;
    SelectPermutation(&p);
    g_Ghw.m_ForceStates = force;
}

// 0x4855f0. Puts the blend and the stages of a descriptor on the device;
// color[0] is the count of its stages.
void SelectPermutation(GPERMDATA *p)
{
    SelectBlend(p);
    if (p->color[0] >= 1) {
        g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, p->stage0.state[0]);
        g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, p->stage0.state[2]);
        g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, p->stage0.state[3]);
        g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, p->stage0.state[4]);
        g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, p->stage0.state[6]);
        g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG2, p->stage0.state[7]);
        g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_RESULTARG,
                                              p->stage0.state[8] ? D3DTA_TEMP : D3DTA_CURRENT);
        g_CurStage[0] = p->stage0;
    }
    if (p->color[0] >= 2) {
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_ALPHAOP, p->stage1.state[0]);
        if (p->stage1.state[1])
            g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_ALPHAARG0, p->stage1.state[1]);
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_ALPHAARG1, p->stage1.state[2]);
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_ALPHAARG2, p->stage1.state[3]);
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_COLOROP, p->stage1.state[4]);
        if (p->stage1.state[5])
            g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_COLORARG0, p->stage1.state[5]);
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_COLORARG1, p->stage1.state[6]);
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_COLORARG2, p->stage1.state[7]);
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_RESULTARG,
                                              p->stage1.state[8] ? D3DTA_TEMP : D3DTA_CURRENT);
        g_CurStage[1] = p->stage1;
    } else {
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    }
    if (p->color[0] >= 3) {
        g_Ghw.m_pDevice->SetTextureStageState(2, D3DTSS_ALPHAOP, p->stage2.state[0]);
        g_Ghw.m_pDevice->SetTextureStageState(2, D3DTSS_ALPHAARG1, p->stage2.state[2]);
        g_Ghw.m_pDevice->SetTextureStageState(2, D3DTSS_ALPHAARG2, p->stage2.state[3]);
        g_Ghw.m_pDevice->SetTextureStageState(2, D3DTSS_COLOROP, p->stage2.state[4]);
        g_Ghw.m_pDevice->SetTextureStageState(2, D3DTSS_COLORARG1, p->stage2.state[6]);
        g_Ghw.m_pDevice->SetTextureStageState(2, D3DTSS_COLORARG2, p->stage2.state[7]);
        g_Ghw.m_pDevice->SetTextureStageState(2, D3DTSS_RESULTARG,
                                              p->stage2.state[8] ? D3DTA_TEMP : D3DTA_CURRENT);
        g_CurStage[2] = p->stage2;
    } else if (g_NumStages + 1 >= 3) {
        g_Ghw.m_pDevice->SetTextureStageState(2, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        g_Ghw.m_pDevice->SetTextureStageState(2, D3DTSS_COLOROP, D3DTOP_DISABLE);
    }
    if (p->color[0] >= 4) {
        g_Ghw.m_pDevice->SetTextureStageState(3, D3DTSS_ALPHAOP, p->stage3.state[0]);
        g_Ghw.m_pDevice->SetTextureStageState(3, D3DTSS_ALPHAARG1, p->stage3.state[2]);
        g_Ghw.m_pDevice->SetTextureStageState(3, D3DTSS_ALPHAARG2, p->stage3.state[3]);
        g_Ghw.m_pDevice->SetTextureStageState(3, D3DTSS_COLOROP, p->stage3.state[4]);
        g_Ghw.m_pDevice->SetTextureStageState(3, D3DTSS_COLORARG1, p->stage3.state[6]);
        g_Ghw.m_pDevice->SetTextureStageState(3, D3DTSS_COLORARG2, p->stage3.state[7]);
        g_Ghw.m_pDevice->SetTextureStageState(3, D3DTSS_RESULTARG,
                                              p->stage3.state[8] ? D3DTA_TEMP : D3DTA_CURRENT);
        g_CurStage[3] = p->stage3;
    } else if (g_NumStages + 1 >= 4) {
        g_Ghw.m_pDevice->SetTextureStageState(3, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        g_Ghw.m_pDevice->SetTextureStageState(3, D3DTSS_COLOROP, D3DTOP_DISABLE);
    }
    g_NumUsedStages = p->color[0];
}

// 0x4859e0. The stage descriptor of a blend that the device can draw:
// a forced one (GHW::m_pForced), else the first combination of the
// override, colour and alpha modes (with and then without flag 0x80000)
// that ValidateDevice accepts, else the modes 0. The value of the
// descriptor keeps the combination.
GPERMDATA *MakePermutation(DWORD blend)
{
    static GPERMSTATIC s;
    GFORCEDPERM *f;
    int pass, i, j, k;
    int lastI, lastJ, lastK;
    DWORD passes;
    DWORD code;
    DWORD m;

    if (g_Ghw.m_pForced) {
        for (f = g_Ghw.m_pForced; f->blend != 0xffffffff; f++) {
            if (f->blend == (blend & ~0x80000) && f->m_0 == 0) {
                g_Ghw.Log("Forced Permutation Match S\n");
                m = f->modes;
                GetOverridePermutation(blend, &s, (m >> 8) & 0xf);
                GetColorPermutation(blend, &s, 0, (m >> 4) & 0xf);
                GetAlphaPermutation(blend & ~0x80000, &s, 0, m & 0xf);
                SelectPermutation(&s);
                s.value = m;
                return &s;
            }
        }
    }
    memset(&s, 0, sizeof(GPERMDATA));
    s.color[0] = 1;
    for (pass = 0; pass < 2; pass++) {
        i = 0;
        do {
            lastI = GetOverridePermutation(blend, &s, i);
            j = 0;
            do {
                lastJ = GetColorPermutation(blend, &s, 0, j);
                k = 0;
                do {
                    if (pass == 0 && g_Ghw.m_bColor32)
                        lastK = GetAlphaPermutation(blend, &s, 0, k);
                    else
                        lastK = GetAlphaPermutation(blend & ~0x80000, &s, 0, k);
                    code = pass * 0x80000000 + i * 0x100 + j * 0x10 + k;
                    SelectPermutation(&s);
                    if (g_Ghw.m_pDevice->ValidateDevice(&passes) == 0) {
                        s.value = code;
                        return &s;
                    }
                    k++;
                } while (!lastK);
                j++;
            } while (!lastJ);
            i++;
        } while (!lastI);
    }
    GetColorPermutation(blend, &s, 0, 0);
    GetOverridePermutation(blend, &s, 0);
    GetAlphaPermutation(blend, &s, 0, 0);
    SelectPermutation(&s);
    s.value = 0;
    return &s;
}

// 0x485c50. The stage descriptor of a blend with an alpha mode (see
// FindAlphaPermutation): a forced one (GHW::m_pForced: "DS" two stages,
// "DC" three stages), else the first combination of the modes of two
// stages (not on the cards of GHW::m_6c; alpha 7 and 8 change the colour
// of the second stage, flag 0x2000 adds a third stage, flag 0x1000 takes
// the first combination), else of three stages (with a pass count of 1),
// again with any result after the first time. Alpha 6 tries two and three
// stages of its own. The value of the descriptor keeps the combination.
// near: retail is 197 bytes larger (the stack slots of the counters, the
// returns of the values) and keeps m_pForced in ebx. Retail keeps the
// outer counters (i, j, k) in stack slots (it stores 0 and loads it again
// for the push), the inner ones (l, n) in ebx and esi, and alpha0 in the
// slot of the parameter alpha. `volatile` outer counters give 3111 bytes
// but other registers (not kept).
GPERMDATA *MakeAlphaPermutation(DWORD blend, int alpha)
{
    static GPERMSTATIC s;
    GFORCEDPERM *f;
    DWORD passes;
    DWORD mask, color1, alpha0, m, code, a2, m8, m4;
    int pass, i, j, k, l, n, o, p;
    int lastI, lastJ, lastK, lastL, lastN, lastO, lastP;
    int done, has2000;

    f = g_Ghw.m_pForced;
    memset(&s, 0, sizeof(GPERMDATA));
    mask = 0xfff7ffff;
    done = 0;
    if (alpha == 6) {
        if (!g_Ghw.m_6c) {
            s.color[0] = 2;
            if (!(blend & 0x400)) {
                alpha0 = 0x400;
                mask = blend;
            } else {
                alpha0 = blend & 0xfff7ffff;
                mask = 0xe00;
            }
            for (pass = 0; pass < 2; pass++) {
                i = 0;
                do {
                    lastI = GetOverridePermutation(blend, &s, i);
                    j = 0;
                    do {
                        lastJ = GetColorPermutation(0xd0, &s, 0, j);
                        k = 0;
                        do {
                            lastK = GetAlphaPermutation(alpha0, &s, 0, k);
                            l = 0;
                            do {
                                lastL = GetColorPermutation(0xe0, &s, 1, l);
                                n = 0;
                                do {
                                    lastN = GetAlphaPermutation(mask, &s, 1, n);
                                    SelectPermutation(&s);
                                    if (g_Ghw.m_pDevice->ValidateDevice(&passes) == 0) {
                                        s.value = (((i * 16 + j) * 16 + k) * 16 + l) * 16 + n;
                                        return &s;
                                    }
                                    n++;
                                } while (!lastN);
                                l++;
                            } while (!lastL);
                            k++;
                        } while (!lastK);
                        j++;
                    } while (!lastJ);
                    i++;
                } while (!lastI);
            }
        }
        s.color[0] = 3;
        for (pass = 0; pass < 2; pass++) {
            i = 0;
            do {
                lastI = GetOverridePermutation(blend, &s, i);
                j = 0;
                do {
                    lastJ = GetColorPermutation(0x30, &s, 0, j);
                    k = 0;
                    do {
                        lastK = GetAlphaPermutation(0x400, &s, 0, k);
                        l = 0;
                        do {
                            lastL = GetColorPermutation(0xe0, &s, 1, l);
                            n = 0;
                            do {
                                lastN = GetAlphaPermutation(0xe00, &s, 1, n);
                                o = 0;
                                do {
                                    lastO = GetColorPermutation(blend, &s, 2, o);
                                    p = 0;
                                    do {
                                        lastP = GetAlphaPermutation(blend & 0xfff7ffff, &s, 2, p);
                                        g_Ghw.m_Dirty = 1;
                                        SelectPermutation(&s);
                                        if (g_Ghw.m_pDevice->ValidateDevice(&passes) == 0) {
                                            s.value = (((((i * 16 + j) * 16 + k) * 16 + l) * 16
                                                        + n) * 16 + o) * 16 + p;
                                            return &s;
                                        }
                                        p++;
                                    } while (!lastP);
                                    o++;
                                } while (!lastO);
                                n++;
                            } while (!lastN);
                            l++;
                        } while (!lastL);
                        k++;
                    } while (!lastK);
                    j++;
                } while (!lastJ);
                i++;
            } while (!lastI);
        }
        s.color[0] = 1;
        GetColorPermutation(blend, &s, 0, 0);
        GetOverridePermutation(blend, &s, 0);
        GetAlphaPermutation(blend, &s, 0, 0);
        SelectPermutation(&s);
        s.value = 0;
        return &s;
    }
    if (f) {
        for (; f->blend != 0xffffffff; f++) {
            if (f->blend == (blend & 0xfff7ffff) && f->m_0) {
                m = f->modes;
                if (!f->m_4) {
                    g_Ghw.Log("Forced Permutation Match DS\n");
                    GetOverridePermutation(blend, &s, (m >> 16) & 0xf);
                    GetColorPermutation(blend, &s, 0, (m >> 12) & 0xf);
                    GetAlphaPermutation(f->blend & blend & 0x80000 ? blend : blend & 0xfff7ffff,
                                        &s, 0, (m >> 8) & 0xf);
                    GetColorPermutation((blend & 0xf0) == 0x20 ? 0xffffffff : 0xf0, &s, 1,
                                        (m >> 4) & 0xf);
                    GetAlphaPermutation(0xf00, &s, 1, m & 0xf);
                } else {
                    g_Ghw.Log("Forced Permutation Match DC\n");
                    GetOverridePermutation(blend, &s, (m >> 24) & 0xf);
                    GetColorPermutation(0x30, &s, 0, (m >> 20) & 0xf);
                    GetAlphaPermutation(0x400, &s, 0, (m >> 16) & 0xf);
                    GetColorPermutation(0xf0, &s, 1, (m >> 12) & 0xf);
                    GetAlphaPermutation(0xf00, &s, 1, (m >> 8) & 0xf);
                    GetColorPermutation(blend, &s, 2, (m >> 4) & 0xf);
                    GetAlphaPermutation(blend & 0xfff7ffff, &s, 2, m & 0xf);
                }
                SelectPermutation(&s);
                s.value = m;
                return &s;
            }
        }
    }
    for (;;) {
        if (!g_Ghw.m_6c) {
            color1 = 0xffffffff;
            mask = 0xffffffff;
            s.color[0] = 2;
            if (alpha == 7) {
                color1 = blend + 0x80000000;
            } else if (alpha != 8) {
                if ((blend & 0xf0) == 0x60)
                    color1 = 0x60;
                else
                    color1 = (blend & 0xf0) == 0x20 ? 0xffffffff : 0xf0;
            }
            has2000 = blend & 0x2000;
            for (pass = 0; pass < 2; pass++) {
                i = 0;
                do {
                    lastI = GetOverridePermutation(blend, &s, i);
                    j = 0;
                    do {
                        lastJ = GetColorPermutation(blend, &s, 0, j);
                        k = 0;
                        do {
                            if (!has2000) {
                                if (pass == 1 && g_Ghw.m_bColor32)
                                    a2 = blend;
                                else
                                    a2 = blend & 0xfff7ffff;
                            } else if (pass == 1 && g_Ghw.m_bColor32) {
                                a2 = 0x2000;
                            } else {
                                a2 = 0x2000;
                            }
                            lastK = GetAlphaPermutation(a2, &s, 0, k);
                            l = 0;
                            do {
                                lastL = GetColorPermutation(color1, &s, 1, l);
                                n = 0;
                                do {
                                    if (pass == 0 && g_Ghw.m_bColor32)
                                        a2 = (blend & 0x80000) + 0xf00;
                                    else
                                        a2 = 0xf00;
                                    lastN = GetAlphaPermutation(a2, &s, 1, n);
                                    code = i * 0x10000 + j * 0x1000 + k * 0x100 + l * 0x10 + n;
                                    if (!has2000) {
                                        if (blend & 0x1000) {
                                            s.color[0] = 2;
                                            GetAlphaPermutation(0x1000, &s, 1, 0);
                                            SelectPermutation(&s);
                                            s.value = code;
                                            return &s;
                                        }
                                        SelectPermutation(&s);
                                        if (g_Ghw.m_pDevice->ValidateDevice(&passes) == 0 || done) {
                                            if (g_Ghw.m_70) {
                                                if (s.stage1.state[6] == 1)
                                                    passes = 0xffffffff;
                                                if (s.stage1.state[2] == 1)
                                                    passes = 0xffffffff;
                                            }
                                            if (passes != 0xffffffff || done) {
                                                s.value = code;
                                                return &s;
                                            }
                                        }
                                    } else {
                                        s.color[0] = 3;
                                        o = 0;
                                        do {
                                            lastO = GetAlphaPermutation(0x2000, &s, 2, o);
                                            p = 0;
                                            do {
                                                lastP = GetColorPermutation(0xffffffff, &s, 2, p);
                                                SelectPermutation(&s);
                                                if (g_Ghw.m_pDevice->ValidateDevice(&passes) == 0
                                                    || done) {
                                                    s.value = code;
                                                    return &s;
                                                }
                                                p++;
                                            } while (!lastP);
                                            o++;
                                        } while (!lastO);
                                    }
                                    n++;
                                } while (!lastN);
                                l++;
                            } while (!lastL);
                            k++;
                        } while (!lastK);
                        j++;
                    } while (!lastJ);
                    i++;
                } while (!lastI);
            }
        }
        has2000 = blend & 0x2000;
        s.color[0] = 3;
        m8 = mask & 0xf00;
        m4 = mask & blend;
        for (pass = 0; pass < 2; pass++) {
            i = 0;
            do {
                lastI = GetOverridePermutation(blend, &s, i);
                j = 0;
                do {
                    lastJ = GetColorPermutation(0x30, &s, 0, j);
                    k = 0;
                    do {
                        lastK = GetAlphaPermutation(has2000 ? 0x80000001 : 0x400, &s, 0, k);
                        l = 0;
                        do {
                            lastL = GetColorPermutation(0xf0, &s, 1, l);
                            n = 0;
                            do {
                                lastN = GetAlphaPermutation(m8, &s, 1, n);
                                o = 0;
                                do {
                                    lastO = GetColorPermutation(blend, &s, 2, o);
                                    p = 0;
                                    do {
                                        lastP = GetAlphaPermutation(m4, &s, 2, p);
                                        g_Ghw.m_Dirty = 1;
                                        SelectPermutation(&s);
                                        if (g_Ghw.m_pDevice->ValidateDevice(&passes) == 0) {
                                            if (g_Ghw.m_70 && s.stage1.state[6] == 1) {
                                                passes = 0xffffffff;
                                            } else if (passes == 1) {
                                                s.value = i * 0x1000000 + j * 0x100000
                                                        + k * 0x10000 + l * 0x1000 + n * 0x100
                                                        + o * 0x10 + p;
                                                return &s;
                                            }
                                        }
                                        p++;
                                    } while (!lastP);
                                    o++;
                                } while (!lastO);
                                n++;
                            } while (!lastN);
                            l++;
                        } while (!lastL);
                        k++;
                    } while (!lastK);
                    j++;
                } while (!lastJ);
                i++;
            } while (!lastI);
        }
        done = 1;
    }
}

// 0x4868f0. The colour operation and arguments of the stage for the mode of the
// blend (bits 4..7; blend -1: a plain texture) and its alternative n
// (state 0: the operation, 2 and 3: the arguments; arg is the texture
// for stage 0 and for flag 0x80000000, else the current colour).
// Returns 1 when n is the last alternative. (Compiled alone, the merge
// of its equal blocks is not that of retail; in this file it is.)
int GetColorPermutation(DWORD blend, GPERMDATA *p, int stage, int n)
{
    int arg;
    DWORD mode;

    arg = stage ? 1 : 2;
    if (blend & 0x80000000)
        arg = 2;
    if (blend == 0xffffffff) {
        if (n == 0) {
            (&p->stage0)[stage].state[0] = 2;
            (&p->stage0)[stage].state[2] = 1;
            (&p->stage0)[stage].state[3] = 0;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[0] = 3;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = 1;
            return 1;
        }
    }
    mode = blend & 0xf0;
    if (mode == 0x0) {
        if (n == 0) {
            (&p->stage0)[stage].state[0] = 3;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = 3;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[0] = 3;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = 0;
            return 0;
        }
        else if (n == 2) {
            (&p->stage0)[stage].state[0] = 2;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = 0;
            return 0;
        }
        else if (n == 3) {
            (&p->stage0)[stage].state[0] = 2;
            (&p->stage0)[stage].state[2] = arg;
            (&p->stage0)[stage].state[3] = 0;
            return 1;
        }
    }
    else if (mode == 0x10) {
        if (n == 0) {
            (&p->stage0)[stage].state[0] = 3;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = 3;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[0] = 3;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = 0;
            return 0;
        }
        else if (n == 2) {
            (&p->stage0)[stage].state[0] = 2;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = 0;
            return 1;
        }
    }
    else if (mode == 0x20) {
        if (n == 0) {
            (&p->stage0)[stage].state[0] = 3;
            (&p->stage0)[stage].state[2] = arg;
            (&p->stage0)[stage].state[3] = 0;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[0] = 3;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = 0;
            return 0;
        }
        else if (n == 2) {
            (&p->stage0)[stage].state[0] = 2;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = 0;
            return 1;
        }
    }
    else if (mode == 0x30) {
        if (n == 0) {
            (&p->stage0)[stage].state[0] = 2;
            (&p->stage0)[stage].state[2] = arg;
            (&p->stage0)[stage].state[3] = 1;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[0] = 3;
            (&p->stage0)[stage].state[2] = 1;
            (&p->stage0)[stage].state[3] = arg;
            return 0;
        }
        else if (n == 2) {
            (&p->stage0)[stage].state[0] = 3;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = arg;
            return 0;
        }
        else if (n == 3) {
            (&p->stage0)[stage].state[0] = 2;
            (&p->stage0)[stage].state[2] = arg;
            (&p->stage0)[stage].state[3] = 0;
            return 1;
        }
    }
    else if (mode == 0x40) {
        if (n == 0) {
            (&p->stage0)[stage].state[0] = 4;
            (&p->stage0)[stage].state[2] = arg;
            (&p->stage0)[stage].state[3] = 3;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[0] = 4;
            (&p->stage0)[stage].state[2] = 3;
            (&p->stage0)[stage].state[3] = arg;
            return 0;
        }
        else if (n == 2) {
            (&p->stage0)[stage].state[0] = 4;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = arg;
            return 0;
        }
        else if (n == 3) {
            (&p->stage0)[stage].state[0] = 4;
            (&p->stage0)[stage].state[2] = arg;
            (&p->stage0)[stage].state[3] = 0;
            return 1;
        }
    }
    else if (mode == 0x50) {
        if (n == 0) {
            (&p->stage0)[stage].state[0] = 4;
            (&p->stage0)[stage].state[2] = arg;
            (&p->stage0)[stage].state[3] = 0;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[0] = 4;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = arg;
            return 0;
        }
        else if (n == 2) {
            (&p->stage0)[stage].state[0] = 3;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = arg;
            return 0;
        }
        else if (n == 3) {
            (&p->stage0)[stage].state[0] = 2;
            (&p->stage0)[stage].state[2] = arg;
            (&p->stage0)[stage].state[3] = 0;
            return 1;
        }
    }
    else if (mode == 0x60) {
        if (n == 0) {
            (&p->stage0)[stage].state[0] = 2;
            (&p->stage0)[stage].state[2] = 2;
            (&p->stage0)[stage].state[3] = 1;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[0] = 3;
            (&p->stage0)[stage].state[2] = 1;
            (&p->stage0)[stage].state[3] = 2;
            return 0;
        }
        else if (n == 2) {
            (&p->stage0)[stage].state[0] = 3;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = 2;
            return 0;
        }
        else if (n == 3) {
            (&p->stage0)[stage].state[0] = 2;
            (&p->stage0)[stage].state[2] = 2;
            (&p->stage0)[stage].state[3] = 0;
            return 1;
        }
    }
    else if (mode == 0xf0) {
        if (n == 0) {
            (&p->stage0)[stage].state[0] = 4;
            (&p->stage0)[stage].state[2] = 1;
            (&p->stage0)[stage].state[3] = 2;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[0] = 4;
            (&p->stage0)[stage].state[2] = 2;
            (&p->stage0)[stage].state[3] = 1;
            return 1;
        }
    }
    else if (mode == 0xe0) {
        if (n == 0) {
            (&p->stage0)[stage].state[0] = 10;
            (&p->stage0)[stage].state[2] = 1;
            (&p->stage0)[stage].state[3] = 2;
            return 1;
        }
    }
    else if (mode == 0xd0) {
        if (n == 0) {
            (&p->stage0)[stage].state[0] = 7;
            (&p->stage0)[stage].state[2] = 0;
            (&p->stage0)[stage].state[3] = 2;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[0] = 7;
            (&p->stage0)[stage].state[2] = 2;
            (&p->stage0)[stage].state[3] = 0;
            return 1;
        }
    }
    return 1;
}

// 0x486d30. The blend states of an override mode (0..13: the source and
// destination blends and their enable); a is the alpha of mode 2.
int GetOverridePermutation(int mode, GPERMDATA *p, int a)
{
    mode &= 0xf;
    if (mode == 0) {
        p->color[1] = 2;
        p->color[2] = 1;
        p->color[3] = 0;
    } else if (mode == 1) {
        p->color[1] = 5;
        p->color[2] = 6;
        p->color[3] = 1;
    } else if (mode == 2) {
        if (!a) {
            p->color[1] = D3DBLEND_ONE;
            p->color[2] = D3DBLEND_ONE;
            p->color[3] = TRUE;
            return 0;
        }
        if (a == 1) {
            p->color[1] = D3DBLEND_SRCALPHA;
            p->color[2] = D3DBLEND_ONE;
            p->color[3] = TRUE;
            return 0;
        }
        p->color[1] = D3DBLEND_SRCALPHA;
        p->color[2] = D3DBLEND_INVSRCALPHA;
        p->color[3] = TRUE;
    } else if (mode == 3) {
        p->color[1] = 1;
        p->color[2] = 6;
        p->color[3] = 1;
    } else if (mode == 4) {
        p->color[1] = 9;
        p->color[2] = 2;
        p->color[3] = 1;
    } else if (mode == 5) {
        p->color[1] = 5;
        p->color[2] = 1;
        p->color[3] = 1;
    } else if (mode == 6) {
        p->color[1] = 1;
        p->color[2] = 3;
        p->color[3] = 1;
    } else if (mode == 7) {
        p->color[1] = 1;
        p->color[2] = 2;
        p->color[3] = 1;
    } else if (mode == 8) {
        p->color[1] = 9;
        p->color[2] = 3;
        p->color[3] = 1;
    } else if (mode == 9) {
        p->color[1] = 3;
        p->color[2] = 1;
        p->color[3] = 1;
    } else if (mode == 10) {
        p->color[1] = 3;
        p->color[2] = 2;
        p->color[3] = 1;
    } else if (mode == 11) {
        p->color[1] = 2;
        p->color[2] = 5;
        p->color[3] = 1;
    } else if (mode == 12) {
        p->color[1] = 2;
        p->color[2] = 6;
        p->color[3] = 1;
    } else if (mode == 13) {
        p->color[1] = 5;
        p->color[2] = 3;
        p->color[3] = 1;
    }
    return 1;
}

// 0x486ec0. The alpha operation and arguments of the stage for the
// mode of the blend (bits 8..13; blend -1: a plain texture) and its
// alternative n, as GetColorPermutation; spec is the temporary register
// on a device with 32-bit colour, else the specular colour.
int GetAlphaPermutation(DWORD blend, GPERMDATA *p, int stage, int n)
{
    int arg, spec;

    if (blend == 0xffffffff) {
        if (n == 0) {
            (&p->stage0)[stage].state[4] = 2;
            (&p->stage0)[stage].state[6] = 1;
            (&p->stage0)[stage].state[7] = 0;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[4] = 3;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = 1;
            return 1;
        }
    }
    arg = stage ? 1 : 2;
    spec = g_Ghw.m_bColor32 ? 5 : 4;
    if (blend == 0x1000) {
        (&p->stage0)[stage].state[4] = 4;
        (&p->stage0)[stage].state[6] = 1;
        (&p->stage0)[stage].state[7] = 1;
        return 1;
    }
    if (blend == 0x80000001) {
        (&p->stage0)[stage].state[4] = 4;
        (&p->stage0)[stage].state[6] = 2;
        (&p->stage0)[stage].state[7] = 0x22;
        return 1;
    }
    blend &= 0x3f00;
    if (blend == 0x100) {
        if (n == 0) {
            (&p->stage0)[stage].state[4] = 2;
            (&p->stage0)[stage].state[6] = 3;
            (&p->stage0)[stage].state[7] = 0;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[4] = 3;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = 3;
            return 1;
        }
    }
    else if (blend == 0x200) {
        if (n == 0) {
            (&p->stage0)[stage].state[4] = 3;
            (&p->stage0)[stage].state[6] = 3;
            (&p->stage0)[stage].state[7] = 0;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[4] = 2;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = 3;
            return 0;
        }
        else if (n == 2) {
            (&p->stage0)[stage].state[4] = 2;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = 0;
            return 0;
        }
        else if (n == 3) {
            (&p->stage0)[stage].state[4] = 3;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = 0;
            return 0;
        }
        else if (n == 4) {
            (&p->stage0)[stage].state[4] = 4;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = 0;
            return 0;
        }
        else if (n == 5) {
            (&p->stage0)[stage].state[4] = 4;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = 3;
            return 0;
        }
        else if (n == 6) {
            (&p->stage0)[stage].state[4] = 4;
            (&p->stage0)[stage].state[6] = 3;
            (&p->stage0)[stage].state[7] = 0;
            return 0;
        }
        else if (n == 7) {
            (&p->stage0)[stage].state[4] = 4;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = 2;
            return 0;
        }
        else if (n == 8) {
            (&p->stage0)[stage].state[4] = 4;
            (&p->stage0)[stage].state[6] = 2;
            (&p->stage0)[stage].state[7] = 0;
            return 1;
        }
    }
    else if (blend == 0x300) {
        if (n == 0) {
            (&p->stage0)[stage].state[4] = spec;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = 3;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[4] = spec;
            (&p->stage0)[stage].state[6] = 3;
            (&p->stage0)[stage].state[7] = 0;
            return 1;
        }
    }
    else if (blend == 0x400) {
        if (n == 0) {
            (&p->stage0)[stage].state[4] = 2;
            (&p->stage0)[stage].state[6] = arg;
            (&p->stage0)[stage].state[7] = 1;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[4] = 3;
            (&p->stage0)[stage].state[6] = 1;
            (&p->stage0)[stage].state[7] = arg;
            return 0;
        }
        else if (n == 2) {
            (&p->stage0)[stage].state[4] = 2;
            (&p->stage0)[stage].state[6] = arg;
            (&p->stage0)[stage].state[7] = 0;
            return 0;
        }
        else if (n == 3) {
            (&p->stage0)[stage].state[4] = 3;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = arg;
            return 0;
        }
        else if (n == 4) {
            (&p->stage0)[stage].state[4] = 4;
            (&p->stage0)[stage].state[6] = 3;
            (&p->stage0)[stage].state[7] = arg;
            return 0;
        }
        else if (n == 5) {
            (&p->stage0)[stage].state[4] = 4;
            (&p->stage0)[stage].state[6] = arg;
            (&p->stage0)[stage].state[7] = 3;
            return 0;
        }
        else if (n == 6) {
            (&p->stage0)[stage].state[4] = 4;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = arg;
            return 0;
        }
        else if (n == 7) {
            (&p->stage0)[stage].state[4] = 4;
            (&p->stage0)[stage].state[6] = arg;
            (&p->stage0)[stage].state[7] = 0;
            return 1;
        }
    }
    else if (blend == 0x500) {
        if (n == 0) {
            (&p->stage0)[stage].state[4] = spec;
            (&p->stage0)[stage].state[6] = arg;
            (&p->stage0)[stage].state[7] = 3;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[4] = spec;
            (&p->stage0)[stage].state[6] = 3;
            (&p->stage0)[stage].state[7] = arg;
            return 1;
        }
    }
    else if (blend == 0x600) {
        if (n == 0) {
            (&p->stage0)[stage].state[4] = spec;
            (&p->stage0)[stage].state[6] = arg;
            (&p->stage0)[stage].state[7] = 0;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[4] = spec;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = arg;
            return 1;
        }
    }
    else if (blend == 0x700) {
        if (n == 0) {
            (&p->stage0)[stage].state[4] = 4;
            (&p->stage0)[stage].state[6] = arg | 0x20;
            (&p->stage0)[stage].state[7] = 0;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[4] = 4;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = arg | 0x20;
            return 1;
        }
    }
    else if (blend == 0x800) {
        if (n == 0) {
            (&p->stage0)[stage].state[4] = 0x18;
            (&p->stage0)[stage].state[6] = arg;
            (&p->stage0)[stage].state[7] = 3;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[4] = 0x18;
            (&p->stage0)[stage].state[6] = 3;
            (&p->stage0)[stage].state[7] = arg;
            return 1;
        }
    }
    else if (blend == 0x900) {
        if (n == 0) {
            (&p->stage0)[stage].state[4] = 0x18;
            (&p->stage0)[stage].state[6] = arg;
            (&p->stage0)[stage].state[7] = 0;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[4] = 0x18;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = arg;
            return 1;
        }
    }
    else if (blend == 0xf00) {
        if (n == 0) {
            (&p->stage0)[stage].state[4] = spec;
            (&p->stage0)[stage].state[6] = 1;
            (&p->stage0)[stage].state[7] = 2;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[4] = spec;
            (&p->stage0)[stage].state[6] = 2;
            (&p->stage0)[stage].state[7] = 1;
            return 1;
        }
    }
    else if (blend == 0xe00) {
        if (n == 0) {
            (&p->stage0)[stage].state[4] = 0xa;
            (&p->stage0)[stage].state[6] = 1;
            (&p->stage0)[stage].state[7] = 2;
            return 1;
        }
    }
    else if (blend == 0xd00) {
        if (n == 0) {
            (&p->stage0)[stage].state[4] = 7;
            (&p->stage0)[stage].state[6] = 0;
            (&p->stage0)[stage].state[7] = 2;
            return 0;
        }
        else if (n == 1) {
            (&p->stage0)[stage].state[4] = 7;
            (&p->stage0)[stage].state[6] = 2;
            (&p->stage0)[stage].state[7] = 0;
            return 1;
        }
    }
    else if (blend == 0x1000) {
        (&p->stage0)[stage].state[4] = 4;
        (&p->stage0)[stage].state[6] = 1;
        (&p->stage0)[stage].state[7] = 1;
        return 1;
    }
    else if (blend == 0x2000) {
        (&p->stage0)[stage].state[4] = spec;
        (&p->stage0)[stage].state[6] = arg;
        (&p->stage0)[stage].state[7] = arg | 0x20;
        return 1;
    }
    return 1;
}
