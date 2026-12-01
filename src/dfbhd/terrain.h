// terrain.h -- the terrain of the renderer (polytrn.cpp, polytrn2.cpp,
// polytrnmp.cpp, tiles.cpp). Owner: package P11.

#ifndef TERRAIN_H
#define TERRAIN_H

#include <d3dx8math.h>
#include "vecmath.h"
#include "glib.h"

// The camera of the renderer (g_Camera, 0x715930; client.h's VIEW): only
// the fields that the terrain uses.
struct VIEWCAM {
    int unknown00;
    VECTOR pos;                                 // +0x04
    char unknown10[0x24 - 0x10];
    int x0, y0, x1, y1;                         // +0x24, the viewport
    char unknown34[0x3c - 0x34];
    int fov;                                    // +0x3c (16.16)
    char unknown40[0xfc - 0x40];
    D3DXMATRIX matrix;                          // +0xfc, the view matrix
};

// The view that the terrain is drawn from (0x74 bytes).
struct TERRAINVIEW {
    D3DXMATRIX matrix;                          // +0x00
    D3DXVECTOR3 eye;                            // +0x40
    float fov;                                  // +0x4c
    int unknown50;
    float unknown54;                            // +0x54
    float farclip;                              // +0x58
    int unknown5c;
    int unknown60;
    int unknown64;
    int unknown68;
    int unknown6c;
    int unknown70;
};

extern "C" {
// fixmath.cpp
void VecToD3D(D3DVECTOR *out, VECTOR *v);                    // 0x55d5d0
void D3DToVec(VECTOR *out, D3DVECTOR *v);                    // 0x55d610
// polytrn2.cpp
void DrawTerrain(TERRAINVIEW *v);                            // 0x53ac30
void FreeTerrainTextures(void);                              // 0x53d250
void FreeTerrainBuffers(void);                               // 0x53d2a0
void ReleaseTerrainBuffers(void);                            // 0x53d300
void RestoreTerrainStates(void);                             // 0x53d310
void CreateTerrainBuffers(void);                             // 0x53d340
void SetTerrainFog(CColor fog, GColor ambient);              // 0x53d3d0
void LoadTerrainTextures(void);                              // 0x53d580
void ResetTerrainMaps(void);                                 // 0x53f5e0
void ResetTerrainState(void);                                // 0x53f7d0
// polytrnmp.cpp
int GroundZ(int x, int y);                                   // 0x540900
void LoadTerrainMaps(void);                                  // 0x5417a0
}

#endif
