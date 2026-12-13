// oedgame.cpp -- the object editor: the link to the 3D code of the game
// for the rendered view: the start and the end of the renderer, the load
// of a .3di model, the draw of the primitives of the lights (as wake.cpp
// of the game), and the name of the program of the functions.
// Reconstructed for dfsrc from df4oed.exe (0x439ae0..0x439de0). The names
// of the file and of the functions are ours.

#include <windows.h>
#include <shlwapi.h>
#include <string.h>
#include <d3d8.h>
#include "glib.h"

struct OBJECT;
struct OEDSTATE;
extern OEDSTATE g_Oed;                          // 0x14d57b0 (oedcad.cpp, see oed.h)
#define g_RenderStyle (((int *)&g_Oed)[0x50 / 4])  // 0x14d5800

extern int g_GSysMode;                          // 0x10fe7f0, 1: no features of the card, 2, 3: all
extern GTarget *g_CubeTarget;                   // 0x10fe7ec
extern char g_CubeMap[256];                     // 0x4bef58 (oedmain.cpp)

extern "C" void InitLights(void);               // 0x41df40 (lights.cpp)
extern "C" void ResetLights(void);              // 0x41df90 (lights.cpp)
extern "C" void FreeLights(void);               // 0x41dfd0 (lights.cpp)
void DrawHalos(void);                           // 0x41ee00
void InitGSys(int n);                           // 0x4193e0 (gsys.cpp)
extern "C" void SetGSysFlags(int flags);        // 0x417080 (gsys.cpp)
void InitGSysTextures(void);                    // 0x417110 (gsys.cpp)
void CreateEnvCubes(void);                      // 0x41b250 (gsys.cpp)
void RenderCubeMap(float x, float y, float z, void (*face)(int, int, int)); // 0x419650 (gsys.cpp)
extern "C" void FreeEnvCubes(void);             // 0x419580 (gsys.cpp)
void LoadCubeMap(char *name);                   // 0x417400
extern "C" float SetFloat64b4f0(float v);       // 0x417480 (texcache.cpp)
extern "C" void SetGameFog(float start, float end, int mode); // 0x4174a0 (texcache.cpp)
void SetUnknown4e6e2c(float v);                 // 0x418fe0 (texcache.cpp)
extern "C" void ResetGpmModels(int flags);      // 0x42fa40 (gpm.cpp)
extern "C" void FreeModels(void);               // 0x42faa0 (gpm.cpp)
class CModel;
CModel *LoadGpmModel(char *name, int *loaded);  // 0x42fac0 (gpm.cpp)
extern "C" void RestoreModels(void);            // 0x42fbe0 (gpm.cpp)
extern "C" void SetModelDetail(int detail);     // 0x42ce40 (gpm.cpp)
extern "C" void ReleaseModels(void);            // 0x42cea0 (gpm.cpp)
extern "C" void ClearModelFrames(void);         // 0x42cec0 (gpm.cpp)
void InitModelBuffers(void);                    // 0x4324f0 (gpm.cpp)

#pragma auto_inline(off)

int g_LoadTime;                                 // 0x1cc3bfc, the time of the last load (ms)
int g_LoadStart;                                // 0x1cc3c10
GVertexBuffer g_WakeVB;                         // 0x1cc3c2c
GIndexBuffer g_WakeIB;                          // 0x1cc3c14
char g_FuncsName[260];                          // 0x1cc3c48, the program of the functions
int g_FuncsMode;                                // 0x1cc3d4c

// 0x439ae0
void RenderShutdown(void)
{
    ResetLights();
    FreeLights();
    g_WakeIB.Free();
    g_WakeVB.Free();
    FreeEnvCubes();
    Ghw_DestroyAllObjects();
}

// 0x439b10: loads the model of the .3di file; 0 if it fails.
void *RenderLoad3di(char *name)
{
    int loaded;
    void *m;

    g_LoadStart = Ghw_GetStat(1);
    g_LoadTime = 0;
    SetModelDetail(g_RenderStyle);
    m = LoadGpmModel(name, &loaded);
    if (m) {
        InitModelBuffers();
        RestoreModels();
        g_LoadTime = Ghw_GetStat(1) - g_LoadStart;
    }
    return m;
}

// 0x439b80
void RenderFree3di(void)
{
    ReleaseModels();
    ClearModelFrames();
    FreeModels();
}

// 0x439b90
void RenderHalos(void)
{
    DrawHalos();
}

// 0x439ba0: the editor draws all the lights.
extern "C" int ObjectMask(OBJECT *obj, int bit)
{
    return 1;
}

// 0x439bb0
void RenderInit(void)
{
    InitGSys(1000);
    SetFloat64b4f0(0.1f);
    switch (g_GSysMode) {
    case 1:
        SetGSysFlags(15);
        ResetGpmModels(15);
        break;
    case 2:
        SetGSysFlags(14);
        ResetGpmModels(14);
        break;
    case 3:
        SetGSysFlags(0);
        ResetGpmModels(0);
        break;
    }
    CreateEnvCubes();
    InitGSysTextures();
    RenderCubeMap(0, 0, 0, 0);
    SetGameFog(0.2f, 1000.0f, 0);
    LoadCubeMap(g_CubeMap);
    g_CubeTarget = GTarget_New(256, 256);
    g_WakeVB.Init(0x2c2, 0x24, 0x400);
    g_WakeIB.Init(0x400);
    InitLights();
    SetUnknown4e6e2c(1.0f);
}

// 0x439c80: draws vertices (0x24 bytes each) through the buffer.
extern "C" void DrawWakePrims(int type, void *verts, unsigned count)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    unsigned start;
    void *data;

    dev->SetVertexShader(0x2c2);
    dev->SetStreamSource(0, g_WakeVB.m_pVB, 0x24);
    if (g_WakeVB.Lock(count, &start, &data))
        return;
    memcpy(data, verts, count * 0x24);
    g_WakeVB.Unlock();
    if (type == D3DPT_TRIANGLELIST)
        dev->DrawPrimitive(D3DPT_TRIANGLELIST, start, count / 3);
    else if (type == D3DPT_TRIANGLESTRIP)
        dev->DrawPrimitive(D3DPT_TRIANGLESTRIP, start, count - 2);
    else if (type == D3DPT_TRIANGLEFAN)
        dev->DrawPrimitive(D3DPT_TRIANGLEFAN, start, count - 2);
    else if (type == D3DPT_LINELIST)
        dev->DrawPrimitive(D3DPT_LINELIST, start, count / 2);
    else if (type == D3DPT_LINESTRIP)
        dev->DrawPrimitive(D3DPT_LINESTRIP, start, count - 1);
}

// 0x439da0
void FuncsSetMode(int mode)
{
    g_FuncsMode = mode;
}

// 0x439db0: the program of the functions is ss.exe in the folder name.
void FuncsSetName(char *name)
{
    strcpy(g_FuncsName, name);
    PathAppend(g_FuncsName, "ss.exe");
}
