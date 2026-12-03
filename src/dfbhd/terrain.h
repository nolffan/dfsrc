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
    char unknown40[0xbc - 0x40];
    int up[3];                                  // +0xbc, a row of the view (16.16)
    char unknownc8[0xdc - 0xc8];
    int side[3];                                // +0xdc, a row of the view (16.16)
    char unknowne8[0xfc - 0xe8];
    D3DXMATRIX matrix;                          // +0xfc, the view matrix
};

// The view that the terrain is drawn from (0x74 bytes).
struct TERRAINVIEW {
    D3DXMATRIX matrix;                          // +0x00
    D3DXVECTOR3 eye;                            // +0x40
    float fov;                                  // +0x4c
    float unknown50;                            // +0x50
    float unknown54;                            // +0x54
    float farclip;                              // +0x58
    int unknown5c;
    int unknown60;
    int unknown64;
    int unknown68;
    int unknown6c;
    int unknown70;
};

// A foliage of the polygon terrain (0x218 bytes, a "foliage" ... "end"
// block of the settings).
struct FOLIAGE {
    char graphic[0x100];                        // +0x000
    int lower;                                  // +0x100, color_lower
    int upper;                                  // +0x104, color_upper
    char match[4];                              // +0x108 (up to 7 values: see RETAIL_BUGS.md)
    char file[0x100];                           // +0x10c, stampdown_file
    int color;                                  // +0x20c, stampdown_color
    int radius;                                 // +0x210, stampdown_radius (16.16)
    int attrib;                                 // +0x214, 1: forceon
};

// The settings of the polygon terrain of a map (the file of LoadSky), and
// the 16x16 cells of its sectors (one structure: a store to a cell makes
// VC6 load the shift again).
struct POLYTRN {
    char unknown000[0x100];                     // +0x000, the depth map
    char colormap[0x100];                       // +0x100
    char detailmap[0x100];                      // +0x200
    char charmap[0x200];                        // +0x300
    char polydata[0x100];                       // +0x500
    char tga[0x100];                            // +0x600
    char tsd[0x100];                            // +0x700
    char til[0x100];                            // +0x800
    char til2[0x100];                           // +0x900
    char foliagemap[0x200];                     // +0xa00
    int left;                                   // +0xc00
    int up;                                     // +0xc04
    int cells[16][16];                          // +0xc08
    int unknown1008[2];                         // +0x1008
    int unknown1010;                            // +0x1010
    int unknown1014[8];                         // +0x1014
    int unknown1034;                            // +0x1034
    int unknown1038;                            // +0x1038
    int shiftx;                                 // +0x103c
    int shifty;                                 // +0x1040
    FOLIAGE foliage[4];                         // +0x1044
};

extern POLYTRN g_Polytrn;                                    // 0xe8ef48 (polytrnmp.cpp)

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
}
void LoadTerrainMaps(void);                                  // 0x5417a0 (C++: its new has an unwind state)

// The edges of the four quarters of the height map (g_PolyFiles.quarters
// 0xe72044, polytrn2.cpp): whether a quarter wraps at its own edge in x
// and in y.
struct QUARTER {
    int wrapx;                                  // +0x00
    int wrapy;                                  // +0x04
};

// A sector of the map (0x0c bytes).
struct SECTOR {
    int x;                                      // +0x00, the corner (16.16)
    int y;                                      // +0x04, the corner (16.16, negated)
    int unknown08;
};

// The sectors of a multiplayer map as the server sends them: a header and
// the sectors.
struct SECTORDATA {
    int magic;                                  // +0x00, '0lit'
    unsigned int count;                         // +0x04
    int size;                                   // +0x08
    int unknown0c;
    SECTOR sectors[1];                          // +0x10
};

// The files and the settings of the polygon terrain that InitPolytrn
// (0x53f1b0) copies from the start of a POLYTRN (0x103c bytes).
struct POLYFILES {
    char depthmap[0x100];                       // +0x000
    char colormap[0x100];                       // +0x100
    char detailmap[0x100];                      // +0x200
    char charmap[0x300];                        // +0x300
    char tga[0x100];                            // +0x600, the colours of the sectors
    char tsd[0x100];                            // +0x700, the names of the tile sets
    char unknown800[0x200];
    char foliagemap[0x610];                     // +0xa00
    int unknown1010;                            // +0x1010
    QUARTER quarters[4];                        // +0x1014, the edges of the four quarters
    int scale;                                  // +0x1034
    int bigtargets;                             // +0x1038
};

extern POLYFILES g_PolyFiles;                                // 0xe71030 (polytrn2.cpp)

#endif
