// lod.cpp -- the levels of detail of the far terrain (CLod, render1.h:
// its vertex and index buffers, its two textures) and the names of the
// control registers of the models (LOD_FRAC, ...). Reconstructed for
// dfsrc from dfbhd.exe (0x4f3140..0x4f37f0). The name of the file is ours.

#include "dfint.h"
#include <math.h>
#include <string.h>
#include "render1.h"

extern "C" char g_NoText[];                                  // 0x71e014 (dcb.cpp)


CLod g_Lod;                                                  // 0xb5ba88 (0x4f3140)

// 0x4f3170
CLod::CLod()
{
    memset(this, 0, sizeof(*this));
    m_Dist = 500.0f;
}

// 0x4f31b0
void CLod::Restore()
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();

    dev->CreateIndexBuffer(0xc00, D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &m_pIB);
    m_pVB = 0;
    dev->CreateVertexBuffer(0x28a4, D3DUSAGE_WRITEONLY, 0x2c2, D3DPOOL_DEFAULT, &m_pVB);
    Fill();
}

// 0x4f3200
void CLod::LoadTextures()
{
    m_Tex = LoadTexture2(g_Sky.lodtex, g_NoText, 0, 0x100000);
    m_Tex2 = LoadTexture2(g_Sky.lodtex2, g_NoText, 0, 0x100000);
    if (m_Tex && m_Tex2)
        m_Mat = Ghw_NewMaterial2(m_Tex, m_Tex2, 0x20600, 2);
    else if (m_Tex)
        m_Mat = Ghw_NewMaterial(m_Tex, 0x20600);
    else
        m_Mat = 0;
    if (m_Mat)
        m_Mat->Set44(1, 0, 0, 0);
}

// 0x4f3290
void CLod::FreeTextures()
{
    Ghw_DestroyMaterial(m_Mat);
    Ghw_DestroyTexture(m_Tex);
    Ghw_DestroyTexture(m_Tex2);
    m_Mat = 0;
    m_Tex = 0;
    m_Tex2 = 0;
}

// 0x4f32c0
void CLod::Release()
{
    m_VB.Free();
    if (m_pIB) {
        m_pIB->Release();
        m_pIB = 0;
    }
    if (m_pVB) {
        m_pVB->Release();
        m_pVB = 0;
    }
}

// A vertex of the levels of detail (0x24 bytes).
struct LODVERT {
    float x, y, z;
    DWORD color;                                // +0x0c
    float unknown10;
    float u0, v0;                               // +0x14
    float u1, v1;                               // +0x1c
};

// 0x4f3300: the buffers: a cap of a sphere (radius 3840) of 17 rings of
// 17 points, from the centre; its height scaled to m_Dist.
void CLod::Fill()
{
    WORD *idx;
    LODVERT *v;
    int base, j, i;
    float s, k, h, a, x, z, r;

    if (!m_pIB || !m_pVB)
        return;
    if (m_pIB->Lock(0, 0, (BYTE **)&idx, 0) >= 0) {
        base = 0;
        for (j = 0; j < 16; j++) {
            for (i = 0; i < 16; i++) {
                *idx++ = base + i;
                *idx++ = i + 18 + base;
                *idx++ = i + 17 + base;
                *idx++ = base + i;
                *idx++ = i + 1 + base;
                *idx++ = i + 18 + base;
            }
            base += 17;
        }
        m_pIB->Unlock();
    }
    if (m_pVB->Lock(0, 0, (BYTE **)&v, 0) >= 0) {
        s = (float)sqrt(13107200.0);
        k = m_Dist / (3840.0f - s);
        for (j = 0; j < 17; j++) {
            r = j * 80.0f;
            h = ((float)sqrt(14745600.0f - r * r) - s) * k;
            for (i = 0; i < 17; i++) {
                a = i * 0.39269909262657166f;
                v->x = (float)sin(a) * j * 80.0f;
                x = v->x;
                v->y = h;
                v->z = (float)cos(a) * j * 80.0f;
                z = v->z;
                v->color = 0xff606060;
                v->unknown10 = 0.0f;
                v->u0 = x * 0.0020833334419876337f;
                v->v0 = z * 0.0020833334419876337f;
                v->u1 = x * 0.0009765625f;
                v->v1 = z * 0.0009765625f;
                v++;
            }
        }
        m_pVB->Unlock();
    }
}

// 0x4f34d0
void CLod::SetDist(float d)
{
    m_Dist = d;
    Fill();
}

extern "C" char g_Camera[];                                  // 0x715930 (render.cpp)
#define g_EyePos (*(VECTOR *)(g_Camera + 0x04))             // 0x715934
extern "C" void VecToD3D(D3DVECTOR *out, VECTOR *v);         // 0x55d5d0

static inline void LodMatrix(D3DMATRIX *m, float x, float y, float z)
{
    memset(m, 0, sizeof(*m));
    m->_11 = m->_22 = m->_33 = m->_44 = 1.0f;
    m->_41 = x;
    m->_42 = y;
    m->_43 = z;
}

// 0x4f34f0: the far terrain round the eye, in the colour of the clouds; the
// two textures move with the clouds.
void CLod::Draw()
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    int c;
    VECTOR v;
    D3DVECTOR d;
    D3DMATRIX m;
    D3DMATERIAL8 mat;

    if (!m_Mat)
        return;
    v.x = g_EyePos.x;
    v.y = g_EyePos.y;
    v.z = g_EyePos.z >> 2;
    VecToD3D(&d, &v);
    LodMatrix(&m, d.x, d.y, d.z);
    dev->SetTransform(D3DTS_WORLD, &m);
    Ghw_SetBlendMode(0);
    c = g_Sky.fades[1].cur;
    memset(&mat, 0, sizeof(mat));
    mat.Diffuse.a = 1.0f;
    mat.Ambient.r = ((unsigned char *)&c)[2] * (1.0f / 255);
    mat.Ambient.g = ((unsigned char *)&c)[1] * (1.0f / 255);
    mat.Ambient.b = (c & 0xff) * (1.0f / 255);
    dev->SetMaterial(&mat);
    dev->SetRenderState(D3DRS_AMBIENT, 0xffffff);
    Ghw_SelectMaterial(m_Mat, 0x300000);
    memset(&m, 0, sizeof(m));
    m._44 = 1.0f;
    m._33 = 1.0f;
    m._22 = 1.0f;
    m._11 = 1.0f;
    m._32 = m._31 = (g_Sky.cloudtime >> 10) * (1.0f / 1048576);
    Ghw_Draw2D(0, 8, (DFINT)&m);
    m._31 = (g_Sky.cloudtime >> 11) * (1.0f / 1048576);
    m._32 = (g_Sky.cloudtime >> 12) * (-1.0f / 1048576);
    Ghw_Draw2D(1, 8, (DFINT)&m);
    dev->SetStreamSource(0, m_pVB, sizeof(LODVERT));
    dev->SetIndices(m_pIB, 0);
    dev->SetVertexShader(0x2c2);
    dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0x121, 0, 0x200);
    Ghw_Draw2D(0, 1, 0);
    Ghw_Draw2D(1, 1, 0);
    Ghw_SelectMaterial(Ghw_GetMaterial(1), 0);
}

// 0x4f3740
void DrawLod(void)
{
    Ghw_SetBackColor(g_Sky.fades[4].cur);
    g_Lod.Draw();
    Ghw_SetBackColor(g_Sky.fades[3].cur);
}

// The control registers of the models, by name (0x20 bytes each).
char g_CtrlRegNames[][0x20] = {
    "LOD_FRAC", "LOD_FADE_IN", "LOD_FADE_OUT", "AUDIO_BEAT", "HUD_HEALTH",
    "HUD_MANA", "HUD_COMPASS", "WPN_TRIGGER", "WPN_HAMMER", "FLICKER", "SWING",
    "NVG_FLIP", "TALK", "DEATH", "ORG_GUNPITCH", "DOOR_00", "DOOR_01",
    "DOOR_02", "DOOR_03", "DOOR_04", "DOOR_05", "DOOR_06", "DOOR_07",
    "DOOR_08", "DOOR_09", "DOOR_10", "DOOR_11", "DOOR_12", "DOOR_13",
    "DOOR_14", "DOOR_15", "UPL_INTENSITY", "LIGHTSWITCH0", "LIGHTSWITCH1",
    "LIGHTSWITCH2", "LIGHTSWITCH3", "PARTICLE_ALPHA", "PARTICLE_RGB",
    "HELO_REAR_GEAR", "HELO_GEARDOORS", "HELO_GEAR", "HELO_GEARB",
    "HELO_BAYDOORS", "HELO_PCANOPY", "HELO_CPCANOPY", "HELO_ROTOR",
    "HELO_TAILROTOR", "HELO_PILOTYAW", "HELO_PILOTPITCH", "HELO_CPILOTYAW",
    "HELO_CPILOTPITCH", "HELO_GUNYAW", "HELO_GUNPITCH", "EWEAP_GUNYAW",
    "EWEAP_GUNPITCH", "WEAP_SPIN", "TRACER_SCALE", "TRACER_WIDTH",
    "VEHICLE_WHEELS", "VEHICLE_STEERING", "VEHICLE_GUNYAW", "VEHICLE_GUNPITCH",
    "OBJECT_DESTROY", "OBJECT_DESTROY01", "OBJECT_DESTROY02",
    "OBJECT_DESTROY03", "OBJECT_DESTROY04", "OBJECT_DESTROY05",
    "VEHICLE_SPECIAL1", "VEHICLE_SPECIAL2", "",
};                                                           // 0x64a598

// 0x4f3770: the number of the register; 0 if there is none.
int FindCtrlReg(char *name)
{
    int i;

    for (i = 0; g_CtrlRegNames[i][0]; i++) {
        if (!_stricmp(name, g_CtrlRegNames[i]))
            return i;
    }
    return 0;
}

// The values of the control registers (0xb5baf4).
int g_CtrlRegs[256];                                       // 0xb5baf4

// The names as 0x21 bytes each, as the clear has them.
struct CTRLNAME {
    char name[0x21];
};

// 0x4f37c0: clears the values of the registers. Two retail bugs: the
// names are 0x20 bytes apart, not 0x21, and the loop stops at the first
// name that is not empty (the first one), thus it clears nothing.
void ClearCtrlRegs(void)
{
    int i;

    for (i = 0; i < 256; i++) {
        if (((CTRLNAME *)g_CtrlRegNames)[i].name[0])
            break;
        g_CtrlRegs[i] = 0;
    }
}
