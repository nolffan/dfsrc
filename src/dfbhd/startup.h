// startup.h -- the game's start-up (main.cpp, package P4): the functions
// that it defines and the functions of other packages that it calls.
// The functions of the game have C linkage.

#ifndef STARTUP_H
#define STARTUP_H

#include "pilot.h"
#include "items.h"
#include "game.h"

// The length of a vector (fild, fsqrt, fistp; script.h's Length3).
inline int RayLength(int x, int y, int z)
{
    __asm {
        fild x
        fmul st, st(0)
        fild y
        fmul st, st(0)
        fild z
        fmul st, st(0)
        faddp st(1), st
        faddp st(1), st
        fsqrt
        fistp x
    }
    return x;
}

extern char g_Expanded[0x100];                              // 0x95bcf4
extern float g_Score2Avg;                                    // 0x95b7e8
extern float g_Score3Avg;                                    // 0x95b7ec
extern int g_CtrlRegs[256];                                  // 0xb5baf4 (lod.cpp)
#define g_b5bb04 (g_CtrlRegs[4])                             // 0xb5bb04
#define g_HealthBar2 (g_CtrlRegs[5])                         // 0xb5bb08

extern "C" {
// main.cpp
int IsComanche(char *name);                                  // 0x467640
void LoadVehicleItems(void);                                 // 0x467680
void UpdateScoreAvg(void);                                   // 0x467710
void UpdateHealthBars(void);                                 // 0x467780
void DefaultVideo(int *cfg);                                 // 0x467b40
void DefaultVideo2(int *cfg);                                // 0x467ca0
void ResetCamAngle(void);                                    // 0x467860
void ResetCamera(void);                                      // 0x467880
void StartCinema(int skip);                                  // 0x4678c0
void Hook467940(void);                                       // 0x467940
void Hook467950(OBJECT *obj, int a, int b);                  // 0x467950
void Hook467970(int a, int b);                               // 0x467970
void Hook467990(int a, int b);                               // 0x467990
void ObjectLight(OBJECT *obj);                               // 0x4679b0
void Hook467a70(void);                                       // 0x467a70
void Hook467a80(void);                                       // 0x467a80
void Hook467a90(void);                                       // 0x467a90
void Hook467aa0(void);                                       // 0x467aa0
void Hook467ab0(void);                                       // 0x467ab0
int Hook467ac0(void);                                        // 0x467ac0
int Hook467ad0(int a, int b, int c, int d, int e);           // 0x467ad0
MATRIX *ObjectMatrices(MODEL *model, OBJECT *obj);           // 0x4681c0
void BreakUpdate(OBJECT *obj, int event, int arg);           // 0x468260
void LoadPointModels(OBJECT *obj);                           // 0x468380
void Hook468460(int a, int b, int c, int d);                 // 0x468460
void Hook468480(int a, int b);                               // 0x468480
int RayObjectParts(OBJECT *objs, int n, HITRAY *ray);           // 0x4684a0
int MakeRay(HITRAY *ray, VECTOR *a, VECTOR *b, int h);       // 0x468cb0
int ObjectsVisible(OBJECT *a, OBJECT *b);                    // 0x468de0
int LoadPffs(char *dir);                                     // 0x468e20
void GameMain(char *cmdline);                                // 0x469760
void CheckCD(void);                                          // 0x4699d0
void FatalError(char *text);                                 // 0x469830
void FatalError2(char *text);                                // 0x469860
void SetGameOver(void);                                      // 0x469b00
int ListDevices(void);                                       // 0x469f70
void GameShutdown(void);                                     // 0x469b10
void SysDumpSaved(void);                                     // 0x469c30
void AddError(int code, char *where, char *detail);         // 0x469c60
int ErrorCount(void);                                    // 0x469cd0
char *ErrorText(int i);                                      // 0x469ce0
void ReadCCBin(char *out, int size);                         // 0x469d80
void SetDefFns(void);                                        // 0x469e50
char ApiTrue(void);                                          // 0x46a110
bool ApiRegister(char a, char b, char c);                    // 0x46a120
char *ExpandText(char *fmt, char *a, char *b, char *c);     // 0x469890
int GameStart(char *cmdline);                                // 0x46a160
void ShowErrorBox(char *caption, char *text);
void SystemInfoBox(void);                                    // 0x46a7d0
int SetVideoMode(int mode);                                  // 0x46aa10                // 0x46a790
void SetTerrainFlag(int v);                                  // 0x46aca0

// other packages
char *GuidText(GUID *guid);                                  // 0x4c7b30 (sysinfo.cpp)
LRESULT Nop44dbe0(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam); // 0x44dbe0 (a folded empty function)
void ResetViewClip(VIEWPORT *view);                          // 0x52e250 (vshaders.cpp)
void GetSysInfo(struct CPUSYSINFO *info);                             // 0x4c6620 (sysinfo.cpp)
void *LoadGpmModel(char *name, int *size);                   // 0x5187a0 (render.h: CModel *)
int LoadScore(void);                                         // 0x4c2130 (score.cpp)
void FreeScore(void);                                        // 0x4c2170
void AllocObjects(void);                                     // 0x416e10 (items.cpp)
void FreeObjects(void);                                      // 0x416e80
int LoadCharAttrs(void);                                     // 0x418a20 (chardefs.cpp)
int menus_Load(void);                                        // 0x4d77f0 (menus.cpp)
void LoadPlayers(void);                                      // 0x4da560
void menus_Free(void);                                       // 0x4d78c0
void SaveOptions(void);                                      // 0x4d7900
int Unknown4de010(char *name);                               // 0x4de010
void Unknown4b8fb0(void);                                    // 0x4b8fb0 (gameloop.cpp)
struct MENUREC;
void RunMenus(MENUREC *rec);                                 // 0x4beca0 (dbf.cpp)
void FreePowerups(void);                                     // 0x48b530 (powerup.cpp)
void FreeAmmoDefs(void);                                     // 0x40f460 (ammodef.cpp)
int CloseBank(void);                                         // 0x5610b0 (sndbank.c)
int FreeParticles(void);                                     // 0x55c1a0 (ptlfiles.cpp)
extern "C++" void ClearFarp(void);                           // 0x449410 (farp.cpp)
extern "C++" void CloseFarpMap(void);                                     // 0x449440
void WriteBanned(void);                                    // 0x4a30d0
int PageFileUsed(void);                                      // 0x4c6f90 (sysinfo.cpp)
void Unknown4c5f80(void);                                    // 0x4c5f80 (tokfile.cpp)
void Error(char *message);                                   // 0x4c5ee0
void ff_Close(void);                                         // 0x56c1d0 (reverb.c)
void joy_Done(void);                                         // 0x56b560 (joystick.c)
void StrCopy(char *dst, char *src, int size);                // 0x446ed0
struct OBJCLASS;
extern "C++" void SetObjectType(char *tag, OBJCLASS *def);  // 0x4063a0 (objtype.cpp)
void GetModelFns(int tag, void *draw, void *before);         // 0x48da20 (effects.cpp)
void SetObjectFns(char *name, OBJDEF *def);                 // 0x46e1a0 (P5)
void BuildSectorMsg(int a, int b, int c, int d);              // 0x5415a0
void ReadSectorMsg(int a, int b);                            // 0x541690
void GetPlace(PLACE *place, OBJECT *obj);                    // 0x441500
int Visible(OBJECT *a, OBJECT *b, VECTOR *p, VECTOR *q, int h); // 0x4c3e30 (scan.cpp)
__declspec(dllimport) char RegisterClient(int a);            // APIClient.dll
void LoadItem(int item);                                     // 0x43d6a0 (dialog.h)
void LoadHeliControls(int magic);                            // 0x4364d0 (helicopter.cpp: no argument)
extern "C++" void LoadFarpDef(void);                                      // 0x446f90 (farp.cpp)
void UpdateVehMsgs(void);                                    // 0x44b9c0 (retail calls the jump to it at 0x4542b0)
void UpdateWakes(void);                                      // 0x4ebcf0 (wake.cpp)
void UpdateCinema(void);                                     // 0x4eef70 (cinema.cpp)
void ResetCinemaTime(void);                                  // 0x4eefa0
int CinemaRunning(void);                                     // 0x4eefb0
void StepCinema(void);                                       // 0x4ef0d0
void DrawCinema(void);                                    // 0x4ef150
void DrawCinemaOver(void);                                    // 0x4ef1e0
int CinemaKey(int a, int b, int c, int d, int e);        // 0x4ef390
void FreeCinema(void);                                    // 0x4ed5f0
void PlayCinema(char *name);                              // 0x4ed780
unsigned short GetScore2(void);                              // 0x425770 (clientovr.cpp)
unsigned short GetScore3(void);                              // 0x425790
void ClearCamera(void);                                      // 0x43b5c0 (rotor.cpp)
void SetVehicleCamera(OBJECT *obj, int mode);                       // 0x43bec0
void SetExtension(char *name, char *ext);                    // 0x4c5f90 (tokfile.cpp)
void Unknown480990(OBJECT *obj, int a, int b);               // 0x480990 (bms.cpp)
void Unknown480460(int a, int b);                            // 0x480460
void Nothing2(int a, int b);                                 // 0x5382e0 (folded empty function)
void Nothing(void);                                          // 0x5382e0
int FarpMenuKey(int key, int b, int c, int d, int e);       // 0x448130 (farp.cpp)
int WingmanMenuKey(int a, int b, int c, int d, int e);        // 0x4cebf0
}

// The CPU, the memory and the system (0x104 bytes; GetSysInfo).
struct CPUSYSINFO {
    char vendor[0x30];                          // +0x00
    int type;                                   // +0x30
    int family;                                 // +0x34
    int model;                                  // +0x38
    int stepping;                               // +0x3c
    int mmx;                                    // +0x40
    int amd3dnow;                               // +0x44
    int simd;                                   // +0x48
    int unknown4c;
    int cache;                                  // +0x50, 0: unknown
    int l1code;                                 // +0x54
    int l1data;                                 // +0x58
    int l2;                                     // +0x5c
    int numcpus;                                // +0x60
    unsigned int physmem;                       // +0x64
    unsigned int physfree;                      // +0x68
    unsigned int pagemem;                       // +0x6c
    unsigned int pagefree;                      // +0x70
    int os;                                     // +0x74, 1 Windows, 2 NT
    int major;                                  // +0x78
    int minor;                                  // +0x7c
    int unknown80;
    char csd[0x80];                             // +0x84
};

// A 3D device of the video test (0x128 bytes; 3 at 0xa04998).
struct GHWDEV {
    char name[0x80];                            // +0x00
    char guid[0x24];                            // +0x80
    int caps[0x21];                             // +0xa4
};

// An error of the start-up (0x48 bytes; 64 at 0x95c1f8).
struct ERRORREC {
    int code;                                   // 1 memory, 2 file, 3 too much memory
    char *where;                                // +0x04
    char detail[0x40];                          // +0x08
};

extern ERRORREC g_Errors[64];                           // 0x95c1f8
extern int g_NumErrors;                                  // 0x95bb44
extern char g_ErrorLine[0x100];                               // 0x95bdf4
extern char g_GameDir[];                                     // 0x95b8c8
extern int g_ApiRegistered;                                  // 0x9f2118
extern int g_TerrainFlag;                                    // 0x961634 (terrain.cpp)
extern int g_AutoRes;                                        // 0x95d4ac
extern int g_a341b8;                                         // 0xa341b8, the pilot of g_Players
extern int g_MissionsOver;                                   // 0x9f52bc
extern int g_ShutDown;                                       // 0x95baf0, 1: ShutDown has run (not client.cpp's g_Quit)
extern int g_ScrollLock;                                     // 0x95b7f0
extern int g_NumLock;                                        // 0x95b810
extern int g_CapsLock;                                       // 0x95bcf0
extern int g_NumPffs;                                        // 0x63b698
extern PFF *g_Pffs[];                                        // 0x95b7f4
extern char g_PffNames[][16];                                // 0x63b628
extern MATRIX g_PartMatrices[50];                            // 0x96dec8 (effects.cpp)
#define g_HwCaps (*(GHWCAPS *)((char *)&g_Options + 0x90))    // 0xa34248, OPTIONS+0x90
#define HWCAPS(offset) (*(int *)((char *)&g_HwCaps + (offset)))
// glib.cpp, gversion.cpp: C++ linkage.
struct GHWCAPS;
int Ghw_EndScene();                                          // 0x5a96e0
void Ghw_Shutdown();                                         // 0x5a8f80
void Ghw_GetDeviceCaps(GHWCAPS *caps);                       // 0x5a9210
unsigned GetCpuSpeed();                                      // 0x5af1a0 (gsysinfo.cpp)
int Ghw_Release();                                           // 0x5ab1c0
int Ghw_Startup();                                           // 0x5ab1a0
unsigned Ghw_GetAdapterCount();                              // 0x5ab1d0
const char *Ghw_GetAdapterName(unsigned n);                  // 0x5ab1e0
int Ghw_GetAdapterInfo(unsigned n, void *info);              // 0x5ab1f0
int Ghw_GetCaps(int n, void *caps);                          // 0x5ab210
int Ghw_Init(int a, HWND hwnd, int b, int width, int height, int c,
             int windowed, int d, int e);                    // 0x5a8a70
void Ghw_SetClearZ(float z);                                 // 0x5a9d40
void Ghw_SetAlphaRef(DWORD ref);                             // 0x5a9d60
void Ghw_SetGammaRamp(float gamma);                          // 0x5ab270

extern int g_Windowed;                                       // 0x95d47c
extern int g_Bits;                                           // 0x95d480
extern int g_DefBits;                                        // 0x95b8b4
extern int g_Device;                                         // 0x95b8b8
#define g_f65500 (*(int *)&g_Sys.hInst)                      // 0xf65500 (nlib.h)
extern int g_VideoCard;                                      // 0x95b84c
extern float g_GameGamma;                                        // 0x95b8c0
extern int g_VideoMode;                                      // 0x95b850
extern int g_ScreenW;                                        // 0x95b8ac
extern int g_ScreenH;                                        // 0x95b8b0
#define g_SysWidth (g_Sys.screenW)                           // 0xf65520 (nlib.h)
#define g_SysHeight (g_Sys.screenH)                          // 0xf65524
#define g_SysWindowed (g_Sys.windowed)                       // 0xf65528
extern int g_9f36dc;                                         // 0x9f36dc
extern int g_9f36e0;                                         // 0x9f36e0
extern int g_9f36e4;                                         // 0x9f36e4
extern int g_9f36f0;                                         // 0x9f36f0
extern int g_9f36f4;                                         // 0x9f36f4
extern int g_9f36f8;                                         // 0x9f36f8
extern int g_HaveCD;                                         // 0x95b8cc
// The video cards (sysinfo.cpp's VIDEOCARD, game.h: the same 0x128
// bytes) and their number (vidtest.cpp).
struct VIDEOCARD;
extern VIDEOCARD g_VideoCards[3];                            // 0xa04998 (sysinfo.cpp)
#define g_Devices (*(GHWDEV (*)[3])&g_VideoCards)
extern int g_NumCards;                                       // 0xa0533c (vidtest.cpp)
extern int g_CamAngle;                                       // 0x7f2e08
extern int g_CamDist;                                      // 0x7f2e0c
extern int g_CamHeight;                                       // 0x7f2e10
extern int g_9f2134;                                         // 0x9f2134 (not rotor.cpp's g_CamMode)
extern char g_9f1f62[];                                      // 0x9f1f62
extern int g_7fab10;                                         // 0x7fab10
#define g_FlickerRand (g_CtrlRegs[9])                       // 0xb5bb18
#define g_FlickerRand2 (g_CtrlRegs[10])                      // 0xb5bb1c
#define g_b5bbc0 (*(unsigned int *)&g_CtrlRegs[51])          // 0xb5bbc0
#define g_b5bbc4 (*(unsigned int *)&g_CtrlRegs[52])          // 0xb5bbc4
#define g_b5bbe4 (*(unsigned int *)&g_CtrlRegs[60])          // 0xb5bbe4
#define g_b5bbe8 (*(unsigned int *)&g_CtrlRegs[61])          // 0xb5bbe8
#define g_b5bc04 (g_CtrlRegs[68])                            // 0xb5bc04
#define g_b5bc08 (g_CtrlRegs[69])                            // 0xb5bc08

#endif
