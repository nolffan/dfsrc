// lod.cpp -- the levels of detail of the far terrain (CLod, render1.h:
// its vertex and index buffers, its two textures) and the names of the
// control registers of the models (LOD_FRAC, ...). Reconstructed for
// dfsrc from dfbhd.exe (0x4f3140..0x4f37f0). The name of the file is ours.
// df4oed.exe: the game's file (src/dfbhd/lod.cpp), of which the object
// editor links the functions below (/OPT:REF), at its own addresses.

#include <math.h>
#include <string.h>
#include "render1.h"

extern "C" char g_NoText[];                                  // 0x71e014 (dcb.cpp)


/* The object editor has no g_Lod (CLod). */

// A vertex of the levels of detail (0x24 bytes).
struct LODVERT {
    float x, y, z;
    DWORD color;                                // +0x0c
    float unknown10;
    float u0, v0;                               // +0x14
    float u1, v1;                               // +0x1c
};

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

// 0x416770
// dfbhd.exe 0x4f3770: the number of the register; 0 if there is none.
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
