// main.cpp -- the game's start-up: the command line, the hardware and the
// files of the game, the error boxes, the CPU report, and the small
// functions that the frame of the game calls.
// Reconstructed for dfsrc from dfbhd.exe (0x467640..0x46acb0).

#include "dfint.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "startup.h"
#include "netlib.h"
#include "sky.h"
#include "trace.h"
#include "display.h"
#ifdef DFSRC_MODERN
#include "modern.h"
#endif

// The records of the menus that the game runs (mnumain.cpp, mnupost.cpp).
extern MENUREC g_MainMenuRec;                                // 0x647cf0
extern MENUREC g_PreMenuRec;                                 // 0x648b30

extern PLAYERSTATE g_PlayerState;                            // 0x96c290
extern char *g_SwapWarning;                                  // 0x626c90 (farp.cpp)
extern char *g_626c88;                                       // 0x626c88 (farp.cpp)
extern int g_ShotRate;                                       // 0x95b9ec
extern int g_PuntLog;                                        // 0x9ed5f4
extern int g_ShowNetCounts;                                  // 0x7f2c44
extern char g_NwCfgServer[0x40];                             // 0x9651d8 (novaworld.cpp)
extern int g_NwCfgPort;                                      // 0x965218 (novaworld.cpp)
extern int g_LoadDigits;                                     // 0x9fb3f4
extern char g_9f25a9;                                        // 0x9f25a9
extern char g_9f25a8, g_9f25aa, g_9f25ab;                    // 0x9f25a8, 0x9f25aa, 0x9f25ab (not defined yet)
extern int g_7f2c30, g_7f2c34;                               // 0x7f2c30, 0x7f2c34 (not defined yet)
extern char *g_SwapCaption;                                  // 0x626c94 (farp.cpp)
extern int g_9f2114;                                         // 0x9f2114 (links.cpp): the force feedback is on
void OpenFarpMap(void);                                      // 0x449390 (farp.cpp)
extern "C" {
void InitSinTable(void);                                     // 0x55e350 (fixmath.cpp)
int joy_Init(HINSTANCE hInst, HWND hWnd);                    // 0x56b4d0 (joystick.c)
void InitBfstMatrix(void);                                   // 0x48db30 (effects.cpp)
void InitOrgMatrix(void);                                    // 0x48db70 (effects.cpp)
void LoadNwConfig(void);                                     // 0x485520 (novaworld.cpp)
int VideoCardChanged(void);                                  // 0x4c7b90 (sysinfo.cpp)
int VideoResTest(void);                                     // 0x4c8210 (vidtest.cpp)
void Unknown4bd570(void);                                    // 0x4bd570 (dbf.cpp)
void InitFont(GAMEFONT *font);                               // 0x4f6b40 (grm.cpp)
void LoadTeamNames(void);                                    // 0x4a5860 (srvgame.cpp)
void Nothing3(char *text);                                   // 0x5382e0 (a folded empty function)
void SetUnknown63fc38(int value);                            // 0x4b8350
void SetHudMode(int mode);                                   // 0x501830
void ServerLog(struct SVRPLAYER *pl, char *a, char *b);      // 0x498410
void UpdateMemoryStatus(void);                               // 0x4c6f20
void MakeMapDump(char *name, int version);                 // 0x4c7190
__declspec(dllimport) char InitDll(char (*a)(void), bool (*b)(char, char, char), char (*c)(void)); // APIClient.dll
__declspec(dllimport) char GetActiveCover(void);             // APIClient.dll
char ApiTrue(void);                                          // 0x46a110
bool ApiRegister(char a, char b, char c);                    // 0x46a120
}
extern FMATRIX g_DrawMatrices[50];                           // 0x96d208 (effects.cpp)
extern "C" {
int FindRenderItemAxis(VECTOR *p, int *strength, VECTOR *dir); // 0x526550 (render.cpp)
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0 (fixmath.cpp)
void FPlaceMatrix(FMATRIX *m, PLACE *place);                 // 0x55db60 (fixmath.cpp)
void FTranslation(FMATRIX *m, float x, float y, float z);   // 0x55d680 (fixmath.cpp)
void FRotationX(FMATRIX *m, float a);                        // 0x55d6c0 (fixmath.cpp)
void FRotationY(FMATRIX *m, float a);                        // 0x55d700 (fixmath.cpp)
void FRotationZ(FMATRIX *m, float a);                        // 0x55d740 (fixmath.cpp)
FMATRIX *FMulMatrix(FMATRIX *a, FMATRIX *b);                 // 0x55d780 (fixmath.cpp)
void DrawModels(GMODEL *model, FMATRIX *m);                  // 0x4ffb20
void DrawModels2(GMODEL *model, FMATRIX *m);                 // 0x4ffba0
void DrawSway(GMODEL *model, int unused, OBJECT *obj);       // 0x467d70
}

// The .data of this file.
GUID g_GameGuid = { 0x60d0491c, 0xeba8, 0x415a, { 0xa9, 0x76, 0x16, 0xe7, 0xea, 0xd8, 0xf8, 0xc1 } }; // 0x63b608
int g_GameVersion = 0x1050005;                               // 0x63b618
char *g_a63b61c = "fsaSyAof";                                // 0x63b61c, the 8 bytes at the end of dfvplr.sav (menus.cpp)

// The resource files that the game opens (.data 0x63b628), the first
// entry is empty.
char g_PffNames[][16] = {                                    // 0x63b628
    "",
    "exp4.pff",
    "exp3.pff",
    "exp2.pff",
    "exp1.pff",
    "localres.pff",
    "resource.pff",
};
int g_NumPffs = sizeof(g_PffNames) / sizeof(g_PffNames[0]);  // 0x63b698

// The globals of this file (.bss 0x95b7e8..0x95d484). The globals that
// pilot.h declares (g_95b9e4, g_MultiPlayer) have C linkage.
float g_Score2Avg;                                           // 0x95b7e8
float g_Score3Avg;                                           // 0x95b7ec
int g_ScrollLock;                                            // 0x95b7f0
PFF *g_Pffs[7];                                              // 0x95b7f4, one for each name of g_PffNames
int g_NumLock;                                               // 0x95b810
char g_CpuVendor[0x10];                                      // 0x95b818
int g_CpuFamily;                                             // 0x95b828
int g_CpuCount;                                              // 0x95b82c
int g_CpuMMX;                                                // 0x95b830
int g_Cpu3DNow;                                              // 0x95b834
int g_CpuSIMD;                                               // 0x95b838
int g_VideoMem;                                              // 0x95b83c
int g_95b840;                                                // 0x95b840 (the next global is at 0x95b84c)
int g_VideoCard;                                             // 0x95b84c
int g_VideoMode;                                             // 0x95b850, the resolution (the next global is at 0x95b858)
int g_ResAvail[11];                                          // 0x95b858, the resolutions of the device (11: the loop of 0x4dbc10; the next global is at 0x95b8ac)
int g_ScreenW;                                               // 0x95b8ac
int g_ScreenH;                                               // 0x95b8b0
int g_DefBits;                                               // 0x95b8b4, the depth
int g_Device;                                                // 0x95b8b8
int g_95b8bc;                                                // 0x95b8bc
float g_GameGamma;                                           // 0x95b8c0
int g_95b8c4;                                                // 0x95b8c4
char g_GameDir[4];                                           // 0x95b8c8
int g_HaveCD;                                                // 0x95b8cc
TEXTRES *g_ErrText;                                          // 0x95b8d0
TEXTRES *g_MenuTexts;                                        // 0x95b8d4
TEXTRES *g_MenuTexts2;                                       // 0x95b8d8
TEXTRES *g_GameTexts;                                        // 0x95b8dc (the next global is at 0x95b9b0)
GAMEFONT g_GameFonts[4];                                     // 0x95b9b0 ([1] is g_SmallFont)
int g_95b9e4;                                                // 0x95b9e4 (pilot.h: C linkage)
int g_ShotFlags;                                             // 0x95b9e8 (the next global is at 0x95ba70)
char g_ShotDir[0x80];                                        // 0x95ba70
int g_ShutDown;                                              // 0x95baf0, 1: ShutDown has run
int g_95baf4;                                                // 0x95baf4
int g_Mods;                                                  // 0x95baf8
int g_MultiPlayer;                                           // 0x95bafc (pilot.h: C linkage)
char g_95bb00[4];                                            // 0x95bb00, the first characters of CC.BIN (client.cpp)
int g_95bb04;                                                // 0x95bb04, g_95bb00 coded
int g_95bb08;                                                // 0x95bb08 (the next global is at 0x95bb14)
int g_95bb0c;                                                // 0x95bb0c
int g_Unknown95bb14;                                         // 0x95bb14
int g_95bb18;                                                // 0x95bb18
extern "C" {
int g_MakeShadows;                                           // 0x95bb1c (polytrn2.cpp: C linkage)
}
char g_AssetsCd[4];                                          // 0x95bb20, the first 2 bytes of assets.cd
char g_95bb24[0x20];                                         // 0x95bb24, the name of the map of the system
int g_NumErrors;                                             // 0x95bb44
int g_95bb48;                                                // 0x95bb48, an argument of the host of a game (mnupost.cpp)
char g_VersionText[0x20];                                    // 0x95bb4c
char g_95bb8c[0x80];                                         // 0x95bb8c, the title of the window
int g_CapsLock;                                              // 0x95bcf0
char g_Expanded[0x100];                                      // 0x95bcf4
char g_ErrorLine[0x100];                                     // 0x95bdf4 (the next global is at 0x95c1f8)
ERRORREC g_Errors[64];                                       // 0x95c1f8
// The size is not known: the next address that the code uses is 0x95d478.
char g_95d3f8[0x80];                                         // 0x95d3f8, the name of the pilot (client.cpp)
int g_Windowed;                                              // 0x95d47c
int g_Bits;                                                  // 0x95d480
char g_95d484[0x28];                                         // 0x95d484, a name of the state message (mnupost.cpp; the size to g_AutoRes)
int g_AutoRes;                                               // 0x95d4ac

// 0x467640
// The two tests jump to one "return 1" block after the "return 0" block.
int IsComanche(char *name)
{
    if (!_stricmp(name, "comanche"))
        goto yes;
    if (!_stricmp(name, "comanche2"))
        goto yes;
    return 0;
yes:
    return 1;
}

// 0x467680: loads the vehicles of the game and their definitions.
void LoadVehicleItems(void)
{
    LoadItem(FindObjDef(0x1194));
    LoadItem(FindObjDef(0x1195));
    LoadItem(FindObjDef(0x1196));
    LoadItem(FindObjDef(0x1197));
    LoadItem(FindObjDef(0x1198));
    LoadItem(FindObjDef(0x1132));
    LoadItem(FindObjDef(0x1133));
    LoadHeliControls(0x2a5a8ead);
    LoadFarpDef();
}

// 0x467710: the running averages of the two scores.
void UpdateScoreAvg(void)
{
    Hook4542b0();
    UpdateWakes();
    UpdateCinema();
    g_Score2Avg = ((short)GetScore2() + g_Score2Avg * 7.0f) * 0.125f;
    g_Score3Avg = ((short)GetScore3() + g_Score3Avg * 7.0f) * 0.125f;
}

// 0x467780: the health bars of the player (16.16) from the averages.
// near: retail stores max2 and keeps max on the x87 stack (8 bytes).
void UpdateHealthBars(void)
{
    float max;
    OBJDEF *def;
    float r;
    float max2;

    def = g_PlayerState.player->def;
    max = def->maxhealth;
    DEBUGTRACE(def);
    max2 = DEFSHORT(def, 0x15e);
    r = g_Score2Avg / max;
    if (r < 0.0f)
        g_b5bb04 = 0;
    else if (r > 1.0f)
        g_b5bb04 = 0x10000;
    else
        g_b5bb04 = (int)(r * 65536.0f);
    r = g_Score3Avg / max2;
    if (r < 0.0f)
        g_HealthBar2 = 0;
    else if (r > 1.0f)
        g_HealthBar2 = 0x10000;
    else
        g_HealthBar2 = (int)(r * 65536.0f);
}

// 0x467b40: the default video settings from the hardware and the speed of
// the processor (MHz: fast over 1050, slow under 680). near: ours keeps
// a zero in ebx for the whole function and spills one flag (fast); retail
// keeps fast in ebx and makes its zeros where it stores them. Tried: an
// early return for !cfg, other orders and types of the declarations.
void DefaultVideo(int *cfg)
{
    unsigned mhz;
    int fast, slow, big, fog;

    if (cfg) {
        memset(cfg, 0, 10 * sizeof(int));
        cfg[8] = 1;
        Ghw_GetDeviceCaps(&g_HwCaps);
        mhz = GetCpuSpeed() / 1000000;
        fast = (int)mhz > 1050;
        slow = (int)mhz < 680;
        big = 0x8000000 < (unsigned)HWCAPS(0x20);
        fog = 0;
        if (HWCAPS(0x48)) {
            if (HWCAPS(0x50) && HWCAPS(0x4c))
                fog = 1;
            cfg[6] = 1;
            cfg[2] = !big;
            if (slow) {
                cfg[1] = 0;
                cfg[3] = 1;
                cfg[4] = 0;
                cfg[5] = 0;
                cfg[7] = 1;
                cfg[0] = fog != 0;
                cfg[9] = 0;
            } else {
                cfg[0] = fog && fast ? 2 : 1;
                cfg[1] = (fast != 0) + 1;
                cfg[3] = (fog != 0) + 2;
                cfg[4] = fog && fast && big ? 3 : 2;
                cfg[5] = cfg[1];
                cfg[7] = 1;
                cfg[9] = 0;
            }
        } else {
            cfg[6] = 1;
            cfg[0] = 0;
            cfg[1] = 0;
            cfg[2] = 2;
            cfg[3] = 1;
            cfg[4] = 0;
            cfg[5] = 0;
            cfg[7] = 0;
            cfg[9] = 1;
        }
    }
}

// 0x467ca0: the default video settings of the menus from the hardware.
// near: retail keeps 2 in eax, ours in edi (scheduling). Tried: 2 + (x
// != 0), x ? 3 : 2, the order of the locals.
void DefaultVideo2(int *cfg)
{
    int big;
    int fog;

    if (cfg) {
        memset(cfg, 0, 10 * sizeof(int));
        cfg[8] = 1;
        Ghw_GetDeviceCaps(&g_HwCaps);
        big = (unsigned)HWCAPS(0x20) > 0x8000000;
        if (HWCAPS(0x48)) {
            fog = HWCAPS(0x50) && HWCAPS(0x4c);
            cfg[7] = 1;
#ifdef DFSRC_MODERN
            cfg[6] = DISPLAY_MAX_AA;    /* the highest antialiasing: 8 samples */
#else
            cfg[6] = 4;
#endif
            cfg[1] = 2;
            cfg[2] = 0;
            cfg[0] = (big != 0) + 2;
            cfg[4] = 3;
            cfg[5] = 2;
            cfg[9] = 0;
            cfg[3] = (fog != 0) + 2;
        } else {
#ifdef DFSRC_MODERN
            cfg[6] = DISPLAY_MAX_AA;
#else
            cfg[6] = 4;
#endif
            cfg[0] = 1;
            cfg[1] = 1;
            cfg[2] = 1;
            cfg[3] = 1;
            cfg[4] = 1;
            cfg[5] = 1;
            cfg[7] = 0;
            cfg[9] = 1;
        }
    }
}

// 0x467860
void ResetCamAngle(void)
{
    g_CamHeight = 0x10000;
    g_CamAngle = 0;
    g_CamDist = 0;
}

// 0x467880
void ResetCamera(void)
{
    ClearCamera();
    SetVehicleCamera(g_PlayerState.player, g_9f2134);
    ResetCamAngle();
}

// 0x4678c0: the cinematic of the mission (its .cin file).
void StartCinema(int skip)
{
    char name[0x80];

    strcpy(name, g_9f1f62);
    SetExtension(name, "cin");
    FreeCinema();
    if (!skip && !g_7fab10 && !g_Multiplayer) {
        PlayCinema(name);
        ResetCinemaTime();
        UpdateCinema();
    }
}

// 0x467940
void Hook467940(void)
{
    Nothing();
}

// 0x467950
void Hook467950(OBJECT *obj, int a, int b)
{
    Unknown480990(obj, a, b);
}

// 0x467970
void Hook467970(DFINT a, DFINT b)
{
    Unknown480460(a, b);
}

// 0x467990
void Hook467990(int a, int b)
{
    Nothing2(a, b);
}

// 0x4679b0: the light of an object: its flicker and the lights of the
// vehicle that it is in.
void ObjectLight(OBJECT *obj)
{
    char *v;
    int i;
    int kind;

    v = *(char **)((char *)obj + 0x34);
    i = ((obj->pos.x >> 14) + (obj->pos.y >> 14) + g_Sky.randindex + (obj->pos.z >> 15)) & 0xff;
    g_FlickerRand = g_Sky.randtable[i];
    g_FlickerRand2 = g_Sky.randtable2[i];
    if (v) {
        kind = *(int *)(*(char **)(v + 4) + 0x10);
        if (kind == 2) {
            g_b5bbe4 = *(unsigned int *)(v + 0x1dc) >> 16;
            g_b5bbe8 = *(unsigned int *)(v + 0x1e0) >> 16;
        } else if (kind == 1) {
            g_b5bbc0 = *(unsigned int *)(v + 0x1dc) >> 16;
            g_b5bbc4 = *(unsigned int *)(v + 0x1e0) >> 16;
        }
        if (!(obj->def->flags & 0x1000))
            g_b5bc04 = *(int *)(v + 0x1c8);
        g_b5bc08 = *(int *)(v + 0x1cc);
    }
}

// 0x467a70
void Hook467a70(void)
{
    FreeCinema();
}

// 0x467a80
void Hook467a80(void)
{
    UpdateCinema();
}

// 0x467a90
void Hook467a90(void)
{
    StepCinema();
}

// 0x467aa0
void Hook467aa0(void)
{
    DrawCinema();
}

// 0x467ab0
void Hook467ab0(void)
{
    DrawCinemaOver();
}

// 0x467ac0
int Hook467ac0(void)
{
    return CinemaRunning();
}

// 0x467ad0
int Hook467ad0(int a, int b, int c, int d, int e)
{
    if (FarpMenuKey(a, b, c, d, e))
        return 1;
    if (WingmanMenuKey(a, b, c, d, e))
        return 1;
    return CinemaKey(a, b, c, d, e) != 0;
}

// The pivot of the model of a thing that sways (GMODEL +0x14: its floats at
// +0x64).
#define SWAYPIVOT(model) ((float *)(*(char **)((char *)(model) + 0x14) + 0x64))

// The strength of the wind at a place, 2 m above it.
static inline int SwayStrength(PLACE *pl, int *strength)
{
    VECTOR axis;
    VECTOR p;

    p.x = pl->pos.x;
    p.y = pl->pos.y;
    p.z = pl->pos.z + 0x20000;
    return FindRenderItemAxis(&p, strength, &axis);
}

// 0x467d70: the draw of a thing that sways in the wind of a helicopter
// (a tree): the part 1 turns about its pivot by the strength of the wind
// at the object and a sum of sines of the time and the place.
// near: registers and stack slots. The first different instruction is
// 0x467d7f: retail keeps &obj->place in ebx from the start (`lea
// 0x8(%esi),%ebx`) and model in edi; ours makes the address two times
// (eax, then edi) and keeps model in ebx. Retail's slots: the axis and
// the point w at -0x24, p at -0x30, m -0x78, place -0xb8, rot -0xf8,
// save -0x138; ours: p and w -0x2c, m, rot, save, place, axis -0x138.
// At the end retail adds `flds w.x; fadds m.m[12]`, ours `flds m.m[12];
// fadds w.x`, and retail's product with g_DrawMatrices[0].m[0] is `fld
// %st(3); fmuls`, ours `flds; fmul %st(4)`.
// Tried: pl initialised in its declaration (also as the first local),
// &obj->place in FPlaceMatrix; a PLACE *pl local and the body as an
// inline function with a pl parameter (the same code); other names for
// w; `m.m[12] = w.x + m.m[12]`; the order of the declarations of the
// matrices (m first changes the slots of the vectors, not the rest).
// Wave 4 found (these are in the source now): the pivot is read through
// the model each time (no pointer to +0x64: retail has `0x6c(%eax)`);
// the pivot values are in fx, fy, fz again (locals with two values give
// `flds m; fmul %st(n)`, new locals give `fld %st(n); fmuls m`); the
// point is a local structure of a block, of which VC6 keeps only x and y
// in memory (`fstp %st(3)` for z); the wind query is an inline function
// with its own p and axis, whose slots the point then shares (the frame
// is 0x138 only with this).
void DrawSway(GMODEL *model, int unused, OBJECT *obj)
{
    int strength;
    int a, b, c, d;
    int t;
    int s, co;
    int sum, y, z;
    float fx, fy, fz;
    FMATRIX m;
    FMATRIX save;
    FMATRIX rot;
    FMATRIX place;
    int i;

    FPlaceMatrix(&place, &obj->place);
    for (i = 0; i < model->numparts + 1; i++)
        g_DrawMatrices[i] = place;
    if (SwayStrength(&obj->place, &strength)) {
        a = strength;
        if (a > 0xc000)
            a = 0xc000;
        b = strength - 0x3000;
        if (b < 0)
            b = 0;
        else if (b > 0x4000)
            b = 0x4000;
        c = strength - 0x6000;
        if (c < 0)
            c = 0;
        else if (c > 0x4000)
            c = 0x4000;
        d = strength - 0x9000;
        if (d < 0)
            d = 0;
        else if (d > 0x4000)
            d = 0x4000;
        t = (obj->pos.x >> 14) + (obj->pos.y >> 14) + g_Frame + (obj->pos.z >> 14);
        SinCos2(t * 0xe000000, &s, &co);
        sum = FixedMul(s >> 11, a);
        SinCos2(t * 0xb000000, &s, &co);
        y = FixedMul(s >> 10, b);
        SinCos2(t * 0x8000000, &s, &co);
        z = FixedMul(s >> 10, c);
        SinCos2(t * 0x5000000, &s, &co);
        a = FixedMul(s >> 9, d);
        SinCos2(t * 0x2000000, &s, &co);
        sum = (FixedMul(s >> 12, strength) + a + sum) >> 4;
        y >>= 4;
        z >>= 4;
        fx = (float)sum;
        g_DrawMatrices[1].m[13] += fx * (1.0f / 1024.0f);
        fy = (float)y;
        g_DrawMatrices[1].m[12] += fy * (1.0f / 1024.0f);
        fz = (float)z;
        g_DrawMatrices[1].m[14] += fz * (1.0f / 1024.0f);
        save = g_DrawMatrices[1];
        save.m[14] = 0.0f;
        save.m[13] = 0.0f;
        save.m[12] = 0.0f;
        FTranslation(&m, -SWAYPIVOT(model)[0], -SWAYPIVOT(model)[1], -SWAYPIVOT(model)[2]);
        m.m[0] = 1.0f;
        m.m[5] = 1.0f;
        m.m[10] = 1.0f;
        FRotationY(&rot, fx * (6.2831855f / 65536.0f));
        m = *FMulMatrix(&m, &rot);
        FRotationX(&rot, fy * (6.2831855f / 65536.0f));
        m = *FMulMatrix(&m, &rot);
        FRotationZ(&rot, fz * (6.2831855f / 65536.0f));
        m = *FMulMatrix(&m, &rot);
        m = *FMulMatrix(&m, &save);
        {
            struct { float x, y, z; } w;

            fx = SWAYPIVOT(model)[0];
            fy = SWAYPIVOT(model)[1];
            fz = SWAYPIVOT(model)[2];
            w.x = fx * g_DrawMatrices[0].m[0] + fy * g_DrawMatrices[0].m[4]
               + fz * g_DrawMatrices[0].m[8] + g_DrawMatrices[0].m[12];
            w.y = fx * g_DrawMatrices[0].m[1] + fy * g_DrawMatrices[0].m[5]
               + fz * g_DrawMatrices[0].m[9] + g_DrawMatrices[0].m[13];
            w.z = fx * g_DrawMatrices[0].m[2] + fy * g_DrawMatrices[0].m[6]
               + fz * g_DrawMatrices[0].m[10] + g_DrawMatrices[0].m[14];
            m.m[12] += w.x;
            m.m[13] += w.y;
            m.m[14] += w.z;
        }
        g_DrawMatrices[1] = m;
    }
    if (model->flags & 1)
        DrawModels2(model, g_DrawMatrices);
    else
        DrawModels(model, g_DrawMatrices);
}

// 0x4681c0: all the parts with the matrix of the object (the same code
// as effects.cpp's TreeMatrices, 0x48d210).
MATRIX *ObjectMatrices(MODEL *model, OBJECT *obj)
{
    int i;

    if (obj->unknown12c)
        PlaceMatrixEx(&g_PartMatrices[0], &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(&g_PartMatrices[0], &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(&g_PartMatrices[0], &obj->place);
    g_PartMatrices[0].m[15] = 0;
    for (i = 1; i < *(int *)((char *)model + 0x48); i++)
        g_PartMatrices[i] = g_PartMatrices[0];
    return g_PartMatrices;
}

// 0x468260: the update of a thing that breaks: its death when the
// server says so (event 4) or when its health is gone.
void BreakUpdate(OBJECT *obj, int event, int arg)
{
    void *snd;

    GetEvent();
    if (!g_IsHost) {
        if (event == 4) {
            RemoveObject(obj);
            if ((snd = (void *)obj->def->deathsound) != 0)
                PlaySoundDelayed(snd, &obj->pos, obj);
            obj->flags |= 0xc;
            if (!obj->deathtime) {
                obj->deathtime = g_Frame;
                MapCrater(obj->pos.x, obj->pos.y, 8);
            }
        }
    } else if (obj->flags & 4) {
        obj->delay = 0x400;
    } else if (obj->health <= 0) {
        obj->health = 0;
        Destroyed(obj, -1);
        RemoveObject(obj);
        if ((snd = (void *)obj->def->deathsound) != 0)
            PlaySoundDelayed(snd, &obj->pos, obj);
        obj->flags |= 0xc;
        if (!obj->deathtime) {
            obj->deathtime = g_Frame;
            MapCrater(obj->pos.x, obj->pos.y, 8);
        }
        obj->delay = 0x400;
    } else {
        obj->delay = 0x40;
    }
}

// 0x468380: the models of the user points of an object (their names up
// to a space) go to OBJECT+0x18c.
// near: the stack slots of i and out are exchanged, and retail makes the
// zero (edx) before the lea of out. Tried: the order of the declarations,
// out set in the if or in the for, out[i] or an index in place of out++,
// i = 0 before or after the other statements.
void LoadPointModels(OBJECT *obj)
{
    int i;
    int *out;
    int size;
    MODEL *m;
    char name[0x20];

    m = obj->model;
    out = (int *)((char *)obj + 0x18c);
    if (m || (m = obj->def->model) != 0) {
        for (i = 0; i < *(int *)((char *)m + 0xb0); i++) {
            strcpy(name, (*(MODELPOINT **)((char *)m + 0xb4))[i].name);
            if (strstr(name, " "))
                *strstr(name, " ") = 0;
            *out++ = (int)LoadGpmModel(name, &size);
        }
    }
}

// 0x468460
void Hook468460(int a, int b, int c, int d)
{
    BuildSectorMsg(b, c, a, d);
}

// 0x468480
void Hook468480(int a, int b)
{
    ReadSectorMsg(a, b);
}

// The dot product of two fixed point vectors (16.16).
inline int DotFixed(VECTOR *a, VECTOR *b)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(a->x, b->x, a->y, b->y, a->z, b->z, 16, 0);
#else
    __asm {
        mov esi, a
        mov edi, b
        mov eax, [esi]
        imul dword ptr [edi]
        mov ebx, eax
        mov eax, [esi + 4]
        mov ecx, edx
        imul dword ptr [edi + 4]
        add ebx, eax
        mov eax, [esi + 8]
        adc ecx, edx
        imul dword ptr [edi + 8]
        add eax, ebx
        adc edx, ecx
        shrd eax, edx, 16
    }
#endif
}

// The dot product of a row of a matrix (2.30) and a vector, rounded.
inline int DotRow(int *row, VECTOR *v)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(row[0], v->x, row[1], v->y, row[2], v->z, 22, 0x200000);
#else
    __asm {
        mov esi, row
        mov edi, v
        mov eax, [esi]
        imul dword ptr [edi]
        mov ebx, eax
        mov eax, [esi + 4]
        mov ecx, edx
        imul dword ptr [edi + 4]
        add ebx, eax
        mov eax, [esi + 8]
        adc ecx, edx
        imul dword ptr [edi + 8]
        add eax, ebx
        adc edx, ecx
        add eax, 0x200000
        adc edx, 0
        shrd eax, edx, 22
    }
#endif
}

// a * b / c with a 64-bit product.
inline int RayMulDiv(int a, int b, int c)
{
#ifdef DFSRC_NOASM
    return (int)((__int64)a * b / c);
#else
    __asm {
        mov eax, a
        imul b
        idiv c
    }
#endif
}

// The length of (x, y, z).
inline int RayDist(int x, int y, int z)
{
    double fz = z;
    double fy = y;
    double fx = x;

    return (int)sqrt(fx * fx + fy * fy + fz * fz);
}

#define OBJ_FIELD(o, type, off) (*(type *)((char *)(o) + (off)))

// A plane of a hull of a model part (0x10 bytes).
struct HULLPLANE {
    VECTOR n;
    int d;
};

#pragma warning(disable: 4035)
// 0x4684a0: the first of the n objects (from objs) that the line ray
// passes through: the objects near the line, then the convex hulls of the
// parts of their models (the line is clipped by their planes). 0 and the
// hit in ray (+0x5c, +0x60, +0x64) when one blocks the line; else 1.
// near: 42 bytes less than retail (the schedule of the loops).
int RayObjectParts(OBJECT *objs, int n, HITRAY *ray)
{
    int r = 1;
    int i, j, k, p;
    int rad;
    int t;
    int px, py, pz;
    int dx, dy, dz;
    int ds, de, a, sum;
    int hit;
    char *model;
    char *set;
    char *flags;
    char *part;
    char *hull;
    HULLPLANE *pl;
    OBJECT *o;
    VECTOR v;
    VECTOR s;
    VECTOR e;
    VECTOR d;
    VECTOR w;
    MATRIX inv;

    ray->t = ray->len;
    ray->hit = 0;
    for (i = 0; i < n; i++, objs++) {
        o = objs;
        if (!OBJ_FIELD(o, int, 0) || (o->flags & 2))
            continue;
        rad = o->radius;
        if (!rad)
            continue;
        if (ray->min.x > o->pos.x + rad || ray->max.x < o->pos.x - rad
            || ray->min.y > o->pos.y + rad || ray->max.y < o->pos.y - rad
            || ray->min.z > o->pos.z + rad || ray->max.z < o->pos.z - rad)
            continue;
        if (o == ray->from || o == ray->to || o == ray->fromholder || o == ray->toholder)
            continue;
        v.x = o->pos.x - ray->start.x;
        v.y = o->pos.y - ray->start.y;
        v.z = o->pos.z - ray->start.z;
        t = DotFixed(&v, &ray->dir);
        px = FixedMul(t, ray->dir.x) + ray->start.x;
        py = FixedMul(t, ray->dir.y) + ray->start.y;
        pz = FixedMul(t, ray->dir.z) + ray->start.z;
        dx = abs(px - o->pos.x);
        if (dx > rad)
            continue;
        dy = abs(py - o->pos.y);
        if (dy > rad)
            continue;
        dz = abs(pz - o->pos.z);
        if (dz > rad)
            continue;
        if (RayDist(dx, dy, dz) > rad)
            continue;
        if (!(o->flags & 8) || !(model = (char *)o->unknown2c))
            model = (char *)o->model;
        if (!model || !(set = OBJ_FIELD(model, char *, 0x84)) || !OBJ_FIELD(set, int, 0x60)
            || !OBJ_FIELD(set, int, 0x58))
            continue;
        if (!(o->flags & 0x80000)) {
            if (o->unknown12c)
                PlaceMatrixEx(OBJMATRIX(o), &o->place, o->unknown12c);
            else if (o->def && o->def->unknown184)
                PlaceMatrixEx(OBJMATRIX(o), &o->place, o->def->unknown184);
            else
                PlaceMatrix(OBJMATRIX(o), &o->place);
        }
        InvertMatrix(OBJMATRIX(o), &inv);
        w.x = ray->end.x + inv.m[3];
        w.y = ray->end.y + inv.m[7];
        w.z = ray->end.z + inv.m[11];
        e.x = DotRow(&inv.m[0], &w);
        e.y = DotRow(&inv.m[4], &w);
        e.z = DotRow(&inv.m[8], &w);
        flags = ((char *(*)(char *, OBJECT *, int))OBJ_FIELD(model, void *, 0x80))(set, o, 0);
        if (!flags)
            continue;
        hit = 0;
        part = OBJ_FIELD(set, char *, 0x4c);
        flags += 0x3c;
        for (j = 0; j < OBJ_FIELD(set, int, 0x48); j++, part += 0x80, flags += 0x40) {
            if (*flags & 1)
                continue;
            hull = OBJ_FIELD(part, char *, 0x20);
            for (k = 0; k < OBJ_FIELD(part, int, 0x1c); k++, hull += 0x60) {
                if (OBJ_FIELD(hull, int, 0) != 1)
                    continue;
                w.x = inv.m[3] + ray->start.x;
                w.y = ray->start.y + inv.m[7];
                w.z = ray->start.z + inv.m[11];
                s.x = DotRow(&inv.m[0], &w);
                s.y = DotRow(&inv.m[4], &w);
                s.z = DotRow(&inv.m[8], &w);
                w.y = ray->end.y + inv.m[7];
                w.x = ray->end.x + inv.m[3];
                w.z = ray->end.z + inv.m[11];
                e.x = DotRow(&inv.m[0], &w);
                e.y = DotRow(&inv.m[4], &w);
                e.z = DotRow(&inv.m[8], &w);
                pl = OBJ_FIELD(hull, HULLPLANE *, 0x4c);
                for (p = 0; p < OBJ_FIELD(hull, int, 0x48); p++, pl++) {
                    if (!pl)
                        continue;
                    ds = DotFixed(&pl->n, &s) + pl->d;
                    de = DotFixed(&pl->n, &e) + pl->d;
                    if (ds > 0) {
                        if (de > 0)
                            goto miss;
                    } else if (de <= 0) {
                        continue;
                    }
                    a = abs(ds) >> 2;
                    sum = (abs(de) >> 2) + a;
                    d.x = e.x - s.x;
                    d.y = e.y - s.y;
                    d.z = e.z - s.z;
                    if (!sum)
                        goto miss;
                    if (ds < 0) {
                        e.x = RayMulDiv(d.x, a, sum) + s.x;
                        e.y = RayMulDiv(d.y, a, sum) + s.y;
                        e.z = RayMulDiv(d.z, a, sum) + s.z;
                    } else {
                        s.x += RayMulDiv(d.x, a, sum);
                        s.y += RayMulDiv(d.y, a, sum);
                        s.z += RayMulDiv(d.z, a, sum);
                    }
                }
                hit = 1;
            miss:
                ;
            }
        }
        if (hit) {
            ray->hit = 1;
            ray->t = t;
            ray->index = i;
            return 0;
        }
    }
    return r;
}
#pragma warning(default: 4035)

// 0x468cb0: the line from a to b: its direction, its length and its
// box; 1 if it is shorter than 16.
int MakeRay(HITRAY *ray, VECTOR *a, VECTOR *b, int h)
{
    VECTOR d;
    int len;
    float inv;

    memset(ray, 0, sizeof(HITRAY));
    d.x = b->x - a->x;
    d.y = b->y - a->y;
    d.z = b->z - a->z;
    len = RayLength(d.x, d.y, d.z);
    if (len < 16)
        return 1;
    ray->unknown40 = h;
    inv = 65536.0f / len;
    ray->dir.x = (int)(d.x * inv);
    ray->dir.y = (int)(d.y * inv);
    ray->dir.z = (int)(d.z * inv);
    ray->start.x = a->x;
    ray->start.y = a->y;
    ray->start.z = a->z;
    ray->end.x = b->x;
    ray->end.y = b->y;
    ray->end.z = b->z;
    ray->len = len;
    if (ray->start.x < ray->end.x) {
        ray->min.x = ray->start.x;
        ray->max.x = ray->end.x;
    } else {
        ray->min.x = ray->end.x;
        ray->max.x = ray->start.x;
    }
    if (ray->start.y < ray->end.y) {
        ray->min.y = ray->start.y;
        ray->max.y = ray->end.y;
    } else {
        ray->min.y = ray->end.y;
        ray->max.y = ray->start.y;
    }
    if (ray->start.z < ray->end.z) {
        ray->min.z = ray->start.z;
        ray->max.z = ray->end.z;
    } else {
        ray->min.z = ray->end.z;
        ray->max.z = ray->start.z;
    }
    return 0;
}

// 0x468de0: b can be seen from a.
int ObjectsVisible(OBJECT *a, OBJECT *b)
{
    PLACE pa;
    PLACE pb;

    GetPlace(&pa, a);
    GetPlace(&pb, b);
    return Visible(a, b, &pa.pos, &pb.pos, 0);
}

#pragma auto_inline(off)
// 0x468e20: opens the PFF files of the game (here, in MOD, or in dir);
// 0 if one of them is open.
int LoadPffs(char *dir)
{
    char path[0x80];
    int n;
    int i;

    n = 0;
    if (g_NumPffs > 0) {
        for (i = 0; i < g_NumPffs; i++)
            g_Pffs[i] = 0;
        for (i = 0; i < g_NumPffs; i++) {
            if ((g_Pffs[i] = pff_Load(g_PffNames[i])) == 0) {
                sprintf(path, "%s\\%s", "MOD", g_PffNames[i]);
                if ((g_Pffs[i] = pff_Load(path)) == 0) {
                    sprintf(path, "%s\\%s", dir, g_PffNames[i]);
                    g_Pffs[i] = pff_Load(path);
                }
            }
            if (g_Pffs[i]) {
                file_SetPff(i, g_Pffs[i]);
                n++;
            }
        }
        if (n)
            return 0;
    }
    return 1;
}
#pragma auto_inline(on)

// The line n of earlyerr.txt (the messages of the errors before the
// texts of the game are loaded) in a message box. The file is not closed
// (docs/RETAIL_BUGS.md).
// The line buffer is 0x200 bytes, but fgets reads 0x400 (a retail bug: the
// frame of GameInit, 0x468f10, has room for 0x200 bytes only).
inline void EarlyError(int n)
{
    char line[0x200];
    char text[0x400];
    FILE *f;
    int i = 0;

    f = fopen("earlyerr.txt", "rt");
#ifdef DFSRC_MODERN
    // retail: fgets of 0x400 bytes into the 0x200 bytes of line, the
    // file not closed, and no text when the file has no line n
    // (RETAIL_BUGS.md)
    sprintf(text, "Error %d", n);
    if (!f) {
        strcpy(text, "Error: Unable to open EARLYERR.TXT");
    } else {
        while (fgets(line, sizeof(line), f)) {
            if (i == n) {
                strncpy(text, line, sizeof(text) - 1);
                text[sizeof(text) - 1] = 0;
                break;
            }
            i++;
        }
        fclose(f);
    }
#else
    if (!f) {
        strcpy(text, "Error: Unable to open EARLYERR.TXT");
    } else {
        while (fgets(line, 0x400, f)) {
            if (i == n) {
                strncpy(text, line, 0x3ff);
                break;
            }
            i++;
        }
    }
#endif
    MessageBox(g_hWnd, text, g_NoText, 0);
}

int g_a346f0;                                                // 0xa346f0, after g_Options (not in it: ResetOptions clears 0x538 bytes)
extern "C" TOKENS Tokenize(char *line);                      // 0x4c64e0 (tokfile.cpp)

// A copy of a text of at most n - 1 characters (the loop of StrCopy).
inline void CopyText(char *dst, char *src, int n)
{
    if (!dst)
        return;
    if (!src) {
        *dst = 0;
        return;
    }
    while (1) {
        char c = *src;
        if (!c)
            break;
        *dst++ = c;
        src++;
        if (--n <= 1)
            break;
    }
    *dst = 0;
}

// 0x468f10: the settings of the start: the keys of the toggles, the
// options of the command line, the NovaWorld server of _devnova.txt, the
// memory and the names of the system, the CPU (no MMX: an error).
// near: the same code, but other stack slots: retail puts fd, fd2, help, then
// the line and text of EarlyError, ours help, fd, line, fd2, text; retail
// also exchanges the slots -4 and -8 (i). The names and the order of the
// declarations do not change them. A help buffer in the "/?" block or in an
// inline function moves it to the top of the frame.
// Wave 6: our compiler puts the buffers in the sequence of size / number
// of uses in the code (help 0xc0/2, fd 0x140/2, line 0x200/2, fd2 0x140/1,
// text 0x400/3). Proof: help[0x180] goes between fd and line; a second
// use of fd2 puts it between fd and line. Retail's sequence needs two
// uses of fd2 and one of help, but its code has one and two. Dead uses do
// not count (a dead trace block, dead loads, a pointer local for help, an
// inline function with the buffer as parameter, a block around the body).
int GameInit(void)
{
    CPUSYSINFO info;
    TOKENS tk;
    WIN32_FIND_DATA fd;
    WIN32_FIND_DATA fd2;
    char help[0xc0];
    HANDLE h;
    char *arg;
    int i;

    g_NetAPI.onbusy = sys_Pump;
    g_NetAPI.SetGuid(&g_GameGuid);
    g_ScrollLock = key_ScrollLock();
    g_CapsLock = key_CapsLock();
    g_NumLock = key_NumLock();
    key_SetNumLock(1);
    UpdateMemoryStatus();
    g_Device = 0;
    g_ShotRate = 2;
    g_95b8bc = 1;
    tk = Tokenize(GetCommandLine());
    for (i = 1; i < tk.count; i++) {
        arg = tk.token[i];
        if (!_stricmp(arg, "/D"))
            g_Mods = 1;
        if (!_stricmp(arg, "/WDM"))
            g_Options.audio_channels = 6;
        if (!_stricmp(arg, "/FRISK"))
            mem_SetDebug(1);
        if (!_stricmp(arg, "/mod") && i + 1 < tk.count) {
            arg = tk.token[++i];
            if (strlen(arg) < 12) {
                strcpy(g_PffNames[0], arg);
                strcat(g_PffNames[0], ".pff");
                strcpy(g_95d484, arg);
            }
        }
        if (!_stricmp(arg, "/betamp"))
            g_95b8bc = 1;
        if (!_stricmp(arg, "/noreload"))
            g_95bb18 = 1;
        if (!_stricmp(arg, "/w")) {
            g_Windowed = 1;
            g_a346f0 = 1;
        }
        if (!_stricmp(arg, "/autorestart"))
            g_AutoRes = 1;
        _stricmp(arg, "/L");
        if (!_stricmp(arg, "/BADPACKETS"))
            g_ShowNetCounts = 1;
        if (!_stricmp(arg, "/PUNT.TXT")) {
            g_PuntLog = 1;
            DeleteFile("_PUNT.TXT");
            ServerLog(0, "START", g_NoText);
        }
        if (!_stricmp(arg, "/shadowmap"))
            g_MakeShadows = 1;
        if (!_stricmp(arg, "/S"))
            g_95baf4 = 1;
        if (!_stricmp(arg, "/sys")) {
            SystemInfoBox();
            return 0;
        }
        if (!_stricmp(arg, "/?")) {
            sprintf(help, "%s\n%s\n%s\n%s\n%s\n%s\n%s",
                    "/d             - Read resources form directory instead of pff.",
                    "/r             - Record demo (single player only)",
                    "/p filename    - Playback demo.",
                    "/l             - Turn on error log.",
                    "/s             - Turn on save scores mode.",
                    "/vt\t\t\t- record tgas of playback./sys           - Get system information.",
                    "/?             - Show this list.");
            MessageBox(g_hWnd, help, "Command Line Parameters", 0);
            return 0;
        }
        if (!_stricmp(arg, "/NOSTAT"))
            SetUnknown63fc38(0);
        if (!_stricmp(arg, "/2"))
            g_VideoCard = 1;
        if (!_stricmp(arg, "/NOPARTICLES"))
            g_9f25a9 = 1;
        if (!_stricmp(arg, "/NOBLOOD"))
            g_9f25a8 = 1;
        if (!_stricmp(arg, "/NOCASINGS"))
            g_9f25aa = 1;
        if (!_stricmp(arg, "/NOSMOKE"))
            g_9f25ab = 1;
        if (!_stricmp(arg, "/VIDTEST"))
            g_95b840 = 1;
        if (!_stricmp(arg, "/NOHUD"))
            SetHudMode(0);
        if (!_stricmp(arg, "/NETLOG"))
            g_7f2c34 = 1;
        if (!_stricmp(arg, "/NETFLOW"))
            g_7f2c30 = 1;
        if (!_stricmp(arg, "/SYSDUMP"))
            sys_SetDump(1);
        if (!_stricmp(arg, "/NOSYSDUMP"))
            sys_SetDump(0);
        if (!_stricmp(arg, "/STACKTRACE"))
            g_TraceStack = 1;
        if (!_stricmp(arg, "/NOSTACKTRACE"))
            g_TraceStack = 0;
        if (!_stricmp(arg, "/LOADBAR"))
            g_LoadDigits = 1;
        if (!_stricmp(arg, "/AA") && i + 1 < tk.count) {
            arg = tk.token[++i];
            g_Device = atoi(arg);
        }
        if (!_stricmp(arg, "/TD"))
            g_95bb0c = 1;
        if (!_stricmp(arg, "/16"))
            g_Bits = 16;
        if (!_stricmp(arg, "/DUMP"))
            MakeMapDump("dfbhd", g_GameVersion);
    }
    h = FindFirstFile("_devnova.txt", &fd);
    if (h != INVALID_HANDLE_VALUE) {
        if (FindNextFile(h, &fd2)) {
            FindClose(h);
        } else if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            FindClose(h);
        } else {
            FindClose(h);
            CopyText(g_NwCfgServer, "65.211.238.229  ", 0x40);
            g_NwCfgPort = 0x1dad;
        }
    }
    g_Sys.tempMemSize = 0x200000;
    g_Sys.sysMemSize = 0x100000;
    g_Sys.timerRate = 50;
    g_Sys.title = g_95bb8c;
#ifdef DFSRC_MODERN
    // Retail has 96 MB (128 MB with the flag 1): a large mission stops with
    // "Mission is too large". The modern build has 512 MB (MissionMemoryMB
    // of [Game] in modern.ini) and the exe is large address aware.
    cfg_ReadGame();
    g_Sys.memSize = (g_PoolMB << 20) + (g_ShotFlags & 1 ? 0x2000000 : 0);
#else
    g_Sys.memSize = g_ShotFlags & 1 ? 0x8000000 : 0x6000000;
#endif
    g_Sys.mapName = g_95bb24;
    g_Sys.version = g_95d3f8;
    g_Sys.unknown0c = 1;
    g_Timer.step = 1;           /* 0xf655ac (g_Sys + 0xcc in retail's code) */
    g_ShutDown = 0;
    sys_SetDumpFile("SYSDUMP.TXT");
    sprintf(g_95bb8c, g_626c88);
    sprintf(g_95bb24, "%s%i_%i_%i_%i", "R", 1, 5, 0, 5);
    sprintf(g_VersionText, "V%i.%i.%i", 1, 5, 0);
    g_95bb48 = 0x1050005;
    sprintf(g_95d3f8, "V%i.%i.%i.%i", 1, 5, 0, 5);
    GetSysInfo(&info);
    strcpy(g_CpuVendor, info.vendor);
    g_CpuFamily = info.family;
    g_CpuCount = info.numcpus;
    g_CpuMMX = info.mmx;
    g_Cpu3DNow = info.amd3dnow;
    g_CpuSIMD = info.simd;
    g_VideoMem = (info.physmem + 0xc0000) >> 20;
    if (!g_CpuMMX)
        EarlyError(0);
    return 1;
}

// 0x469760: the game: the start, the menus, the end.
void GameMain(char *cmdline)
{
    LoadScore();
    AllocObjects();
    sys_SetDumpFile("SYSDUMP.TXT");
    _strupr(cmdline);
    if (GameStart(cmdline) == 1) {
        LoadCharAttrs();
        if (g_AutoRes == 1 && file_Exists("autores.bin")) {
            menus_Load();
            LoadPlayers();
            if (Unknown4de010("autores.bin")) {
                g_Pilot = &g_Players[g_Options.player_index];
                g_MissionsOver = 0;
                Unknown4b8fb0();
                menus_Free();
                RunMenus(&g_PreMenuRec);
            } else {
                RunMenus(&g_MainMenuRec);
            }
        } else {
            RunMenus(&g_MainMenuRec);
        }
    }
    SaveOptions();
    GameShutdown();
    FreeObjects();
    FreeScore();
}

// 0x469830: a fatal error: the message, then the exit.
void FatalError(char *text)
{
    Ghw_EndScene();
    Ghw_Shutdown();
    MessageBox(g_hWnd, text, "Program Error", 0);
    sys_Exit();
}

// 0x469860 (the same code as 0x469830)
void FatalError2(char *text)
{
    Ghw_EndScene();
    Ghw_Shutdown();
    MessageBox(g_hWnd, text, "Program Error", 0);
    sys_Exit();
}

#pragma auto_inline(off)
// 0x4699d0: the game runs from its CD (dfbhdi.BIK of 300 MB or more on
// a CDFS volume named DFBHD).
void CheckCD(void)
{
    DWORD maxlen;
    DWORD flags;
    DWORD serial;
    char root[0x20];
    char path[0x80];
    char volname[0x100];
    char fsname[0x100];
    FILE *f;
    int size;

#if defined(DFSRC_MODERN) || defined(DFSRC_LC)
    /* No CD check: the files of the disc are in dfbhd\ beside the game
     * (docs/MODERN.md). dfbhdlc.exe has no CD check either. */
    g_HaveCD = 1;
    return;
#endif
    g_HaveCD = 0;
    sprintf(path, "%s\\%s\\%s", g_GameDir, "dfbhd", "dfbhdi.BIK");
    f = fopen(path, "rb");
    if (f) {
        fseek(f, 0, SEEK_END);
        size = ftell(f);
        fclose(f);
        if (size >= 300000000) {
            sprintf(root, "%s\\", g_GameDir);
            GetVolumeInformation(root, volname, 0x100, &serial, &maxlen, &flags, fsname, 0x100);
            if (!_strnicmp(volname, "DFBHD", 8) && !strcmp(fsname, "CDFS"))
                g_HaveCD = 1;
        }
    }
}
#pragma auto_inline(on)

// 0x469b00
void SetGameOver(void)
{
    g_GameState = 2;
}

// 0x469b10: the end of the game: frees everything, puts the keyboard
// lights back.
void GameShutdown(void)
{
    char msg[0x100];
    int i;

    sys_SetOnDestroy(0);
    FreePowerups();
    FreeAmmoDefs();
    snd_Unknown56ba30();
    CloseBank();
    Sleep(100);
    snd_Shutdown();
    Sleep(100);
    FreeParticles();
    ClearFarp();
    CloseFarpMap();
    ff_Close();
    joy_Done();
    Ghw_Shutdown();
    Ghw_Release();
    sys_Pump();
    Sleep(100);
    g_NetAPI.Close();
    WriteBanned();
    input_ShowCursor();
    g_ShutDown = 1;
    DeleteFile("lstartup.htm");
    ((void (*)(int))key_ScrollLockOff)(g_ScrollLock);
    key_SetNumLock(g_NumLock);
    ((void (*)(int))key_CapsLockOff)(g_CapsLock);
    sprintf(msg, "Total Memory Used: %ldMb", (unsigned int)PageFileUsed() >> 20);
    Error(msg);
    Unknown4c5f80();
    for (i = 0; i < g_NumPffs; i++) {
        if (g_Pffs[i]) {
            pff_Free(g_Pffs[i]);
            g_Pffs[i] = 0;
        }
    }
}

// 0x469c30
void SysDumpSaved(void)
{
    input_ShowCursor();
    MessageBox(g_hWnd, "SYSDUMP.TXT saved", "Program Error", 0);
    input_HideCursor();
}

// 0x469c60
void AddError(int code, char *where, char *detail)
{
    if (g_NumErrors < 64) {
        g_Errors[g_NumErrors].code = code;
        g_Errors[g_NumErrors].where = where;
        if (detail)
            strcpy(g_Errors[g_NumErrors].detail, detail);
        else
            g_Errors[g_NumErrors].detail[0] = 0;
        g_NumErrors++;
    }
}

// 0x469cd0
int ErrorCount(void)
{
    return g_NumErrors;
}

#pragma auto_inline(off)
// 0x469f70: the 3D devices (at most 3); 0 and a message if there is
// none.
int ListDevices(void)
{
    int caps[0x21];
    GUID guid;
    int r;
    int i;

    memset(g_Devices, 0, sizeof(g_Devices));
    memset(caps, 0, sizeof(caps));
    g_NumCards = 0;
    r = Ghw_Startup();
    if (r) {
        if (r != -32766) {
            if (r == -32765)
                MessageBox(0, MenuText("Vidtest", "GHWINIT_ERR"),
                           MenuText("Vidtest", "INIT3DHWDEVICELIST"), MB_ICONERROR);
            else
                MessageBox(0, MenuText("Vidtest", "GHWINIT_ERR"),
                           MenuText("Vidtest", "INIT3DHWDEVICELIST"), MB_ICONERROR);
        } else {
            MessageBox(0, MenuText("Vidtest", "GHWINIT_ERR_D3DVERSION"),
                       MenuText("Vidtest", "INIT3DHWDEVICELIST"), MB_ICONERROR);
        }
        return 0;
    }
    g_NumCards = Ghw_GetAdapterCount();
    if (g_NumCards > 3)
        g_NumCards = 3;
    if (g_NumCards) {
        for (i = 0; i < g_NumCards; i++) {
            strcpy(g_Devices[i].name, Ghw_GetAdapterName(i));
            Ghw_GetCaps(i, caps);
            memcpy(g_Devices[i].caps, caps, sizeof(caps));
            Ghw_GetAdapterInfo(i, &guid);
            strcpy(g_Devices[i].guid, GuidText(&guid));
        }
        return 1;
    }
    MessageBox(0, MenuText("Vidtest", "NO_3DCARDS"),
               MenuText("Vidtest", "INIT3DHWDEVICELIST"), MB_ICONERROR);
    return 0;
}
#pragma auto_inline(on)

// 0x46a110
char ApiTrue(void)
{
    return 1;
}

// 0x46a120
bool ApiRegister(char a, char b, char c)
{
    if (a == 1 && b == 14 && c == 1)
        g_ApiRegistered = 1;
    if (RegisterClient(0))
        return true;
    return false;
}

// The second value of CC.BIN (0 without the file).
inline int ReadCCValue(void)
{
    FILE *f;
    int v;

    f = fopen("CC.BIN", "rb");
    if (!f)
        return 0;
    fread(&v, 1, 4, f);
    fread(&v, 1, 4, f);
    fclose(f);
    return v;
}

// A byte of g_95bb00 that VC6 does not join with the byte next to it.
#define CCBYTE(i) (((volatile char *)g_95bb00)[i])

// 0x46a160 (near: retail loads byte 0 of g_95bb00 before the second shl,
// ours before the third; all four bytes volatile load them in source
// order, bytes 0 and 1 not volatile are one load; tried also 1 and 0
// volatile, 0 first in the or, int locals): the
// start of the game: the memory, the input, the files and
// the texts of the game, the API client, the CD and CC.BIN, the system,
// the 3D device, the definitions and the fonts; 0 if the game cannot run.
int GameStart(char *cmdline)
{
    CPUSYSINFO info;
    char dir[0x80];
    FILE *f;

    if (fmem_Init() == -1) {
        EarlyError(2);
        return 0;
    }
    fmem_InitTemp();
    fmem_InitSys();
    InitSinTable();
    key_Init();
    file_Init();
    joy_Init((HINSTANCE)g_f65500, g_hWnd);
    if (ff_Open() == -1)
        g_9f2114 = 0;
    OpenFarpMap();
    g_ApiRegistered = 0;
    if (InitDll(ApiTrue, ApiRegister, ApiTrue) && RegisterClient(1) && !GetActiveCover())
        RegisterClient(0);
    sys_Pump();
    Nothing();
    ServerInit();
    InitClient();
    InitBfstMatrix();
    InitOrgMatrix();
    *(int *)g_AssetsCd = 0;
    f = fopen("assets.cd", "rb");
    if (f) {
        fread(g_AssetsCd, 2, 1, f);
        fclose(f);
    }
    strcpy(g_GameDir, g_AssetsCd);
#ifdef DFSRC_MODERN
    /* No disc: the files of the disc (the movies, CC.BIN) are read from
     * dfbhd\ in the game directory, not from the drive of assets.cd. */
    strcpy(g_GameDir, ".");
#endif
    CheckCD();
    ReadCCBin(g_95bb00, 4);
    g_95bb04 = (((g_95bb00[3] << 8 | g_95bb00[2]) << 8 | g_95bb00[1]) << 8 | CCBYTE(0)) ^ 0xabadabad;
    g_95bb08 = ReadCCValue();
    SortKeyCmds();
    Nothing();
    g_Sys.noScreenSave = 1;
    sprintf(dir, "%s\\%s", g_GameDir, "dfbhd");
    if (LoadPffs(dir)) {
        EarlyError(3);
        sys_Exit();
    }
    if (g_Mods)
        file_SetDiskFirst(1);
    g_ErrText = text_Load("gameerr.bin", 0x1000);
    if (!g_ErrText)
        EarlyError(4);
    g_MenuTexts = text_Load("gametext.bin", 0x1000);
    if (!g_MenuTexts)
        Nothing3("Unable to load game strings");
    g_MenuTexts2 = text_Load("keyhelp.bin", 0x1000);
    if (!g_MenuTexts2)
        Nothing3("Unable to load keyboard map strings");
    LoadKeyDefs();
    LoadNwConfig();
    LoadLoadouts();
    LoadOptions();
#ifdef DFSRC_MODERN
    /* the window mode of dfv.cfg (/w gives a window) */
    if (!g_Windowed)
        g_Windowed = g_Options.windowed;
#endif
    GetSysInfo(&info);
    if ((info.pagefree & 0xfff00000) < 0x8c00000)
        MessageBox(0, g_SwapWarning, g_SwapCaption, 0);
    if (!ListDevices())
        return 0;
    if ((g_95b840 || VideoCardChanged()) && !VideoResTest())
        return 0;
    SetResolutions();
    Unknown4bd570();
    if (!LoadItemDefs("items.def", 0x2a5a8ead))
        Nothing3("Unable to load items.def");
    LoadItemNames(g_MenuTexts);
    LoadItemHealth("hparmdta.csv", 0x2a5a8ead);
    InitFont(&g_GameFonts[0]);
    InitFont(&g_GameFonts[1]);
    InitFont(&g_GameFonts[2]);
    InitFont(&g_GameFonts[3]);
    SetDefFns();
    LoadTeamNames();
    sys_SetOnDestroy(SetGameOver);
    sys_SetOnCrash(SysDumpSaved);
    sys_SetOnExit(Nothing);
    g_DefBits = g_Options.bit_depth;
    g_Device = g_Options.antialias_mode;
    SetVideoMode(g_Options.game_res);
    input_HideCursor();
    g_DsChannels = g_Options.audio_channels;
    snd_Init();
    // keyboard.c's key_ScrollLockOff takes no argument; retail gives 0.
    ((void (*)(int))key_ScrollLockOff)(0);
    return 1;
}

// 0x46a760: a message box with the cursor shown.
int ErrorBox(HWND hwnd, char *text, char *caption, int type)
{
    int r;

    input_ForceCursor();
    r = MessageBox(hwnd, text, caption, type);
    input_HideCursor();
    return r;
}

// 0x46a790
void ShowErrorBox(char *caption, char *text)
{
    HWND hwnd;

    if (!caption)
        caption = "NULL";
    if (!text)
        text = "NULL";
    hwnd = g_hWnd;
    input_ForceCursor();
    MessageBox(hwnd, text, caption, 0);
    input_HideCursor();
}

// 0x46a7d0: the box of the information of the system.
void SystemInfoBox(void)
{
    CPUSYSINFO info;
    char cache[0x40];
    char mmx[0x40];
    char vendor[0x40];
    char physfree[0x40];
    char ncpu[0x40];
    char pagefree[0x40];
    char cpu[0x40];
    char pagemem[0x40];
    char physmem[0x40];
    char os[0x100];
    char msg[0x200];

    GetSysInfo(&info);
    if (info.os == 1)
        sprintf(os, "OS: Windows %i.%i, %s", info.major, info.minor, info.csd);
    else if (info.os == 2)
        sprintf(os, "OS: NT %i.%i, %s", info.major, info.minor, info.csd);
    sprintf(ncpu, "Num CPU's: %i", info.numcpus);
    sprintf(vendor, "CPU Vendor: %s", info.vendor);
    sprintf(cpu, "CPU type/family/model/stepping: %i/%i/%i/%i", info.type, info.family,
            info.model, info.stepping);
    if (info.cache)
        sprintf(cache, "L1 chip cache: %iK/%iK (code/data)\nL2 chip cache: %iK", info.l1data,
                info.l1code, info.l2);
    else
        sprintf(cache, "chip cache: unknown");
    sprintf(mmx, "MMX/3DNow/SIMD: %i/%i/%i", info.mmx, info.amd3dnow, info.simd);
    sprintf(physmem, "Physical Mem: %iK", info.physmem >> 10);
    sprintf(physfree, "  Available: %iK", info.physfree >> 10);
    sprintf(pagemem, "Page File Mem: %iK", info.pagemem >> 10);
    sprintf(pagefree, "  Available: %iK", info.pagefree >> 10);
    sprintf(msg, "%s\n%s\n%s\n%s\n%s\n%s\n%s\n%s\n%s\n%s", os, ncpu, vendor, cpu, cache, mmx,
            physmem, physfree, pagemem, pagefree);
    MessageBox(g_hWnd, msg, "System Information", 0);
}

#pragma auto_inline(off)
#ifdef DFSRC_MODERN
// The modern build: mode is an index of the list of the screen modes of the
// adapter (display.cpp); g_Windowed is the window mode (0 full screen, 1
// a window, 2 a borderless window: docs/MODERN.md, "The display").
int SetVideoMode(int mode)
{
    int r;
    int w, h;
    int bits;
    int windowed;

    windowed = g_Windowed;
    Ghw_Shutdown();
    sys_SetWndHook(0);
    display_ModeSize(mode, &w, &h);
    if (g_Bits)
        bits = g_Bits;
    else
        bits = g_DefBits;
    display_SetWindowStyle(g_hWnd, windowed);
    if (windowed)
        display_PlaceWindow(g_hWnd, w, h, windowed);
    if (g_Device)
        r = Ghw_Init(g_f65500, g_hWnd, g_VideoCard, w, h, 1, windowed != 0, bits, g_Device);
    else
        r = Ghw_Init(g_f65500, g_hWnd, g_VideoCard, w, h, 1, windowed != 0, bits,
                     g_Options.antialias_mode);
    if (r)
        return 0;
    if (windowed)       /* again: Ghw_Init sizes the window to the back buffer */
        display_PlaceWindow(g_hWnd, w, h, windowed);
    Ghw_SetClearZ(0.99997f);
    Ghw_SetAlphaRef(0x80);
    sys_SetWndHook(Nop44dbe0);
    Ghw_SetGammaRamp(g_GameGamma);
    g_VideoMode = mode;
    g_ScreenW = w;
    g_ScreenH = h;
    ((int *)&g_Viewport)[0] = w;
    ((int *)&g_Viewport)[1] = h;
    g_SysWidth = w;
    g_SysHeight = h;
    g_SysWindowed = windowed != 0;
    ResetViewClip(&g_Viewport);
    g_9f36e0 = h;
    g_9f36e4 = h;
    g_9f36dc = 0;
    g_ViewTop = 0;
    g_9f36f4 = 0;
    g_ViewBottom = 0x300;
    g_9f36f0 = 0x300;
    g_9f36f8 = 0x300;
    return 1;
}
#else
// 0x46aa10: the video mode (3..10: 512x384 .. 2048x1536); 0 if the
// hardware does not take it.
// Retail bug: the centred window is clamped at left and right, not at
// left and top (docs/RETAIL_BUGS.md).
// near: register allocation (retail keeps windowed in ebx and a copy at
// -0x8, bits at -0x4, mode at 8(%ebp), w and h in esi and edi, and the
// address of GetWindowRect in ebx; its frame is 0x28 bytes, ours 0x24:
// ours keeps windowed only at -0x4 and bits in a register).
int SetVideoMode(int mode)
{
    RECT win;
    RECT desk;
    int r;
    int w, h;
    int bits;
    int windowed;

    windowed = g_Windowed;
    Ghw_Shutdown();
    sys_SetWndHook(0);
    switch (mode) {
    case 3:
        w = 512;
        h = 384;
        break;
    case 4:
        w = 640;
        h = 480;
        break;
    case 5:
        w = 800;
        h = 600;
        break;
    case 6:
        w = 1024;
        h = 768;
        break;
    case 7:
        w = 1280;
        h = 1024;
        break;
    case 8:
        w = 1600;
        h = 1200;
        break;
    case 9:
        w = 1920;
        h = 1440;
        break;
    case 10:
        w = 2048;
        h = 1536;
        break;
    default:
        h = mode;
        w = mode;
        break;
    }
    if (g_Bits)
        bits = g_Bits;
    else
        bits = g_DefBits;
    if (!windowed)
        SetWindowLong(g_hWnd, GWL_STYLE, GetWindowLong(g_hWnd, GWL_STYLE) & 0xff3fffff);
    if (g_Device)
        r = Ghw_Init(g_f65500, g_hWnd, g_VideoCard, w, h, 1, windowed, bits, g_Device);
    else
        r = Ghw_Init(g_f65500, g_hWnd, g_VideoCard, w, h, 1, windowed, bits, g_Options.antialias_mode);
    if (r)
        return 0;
    if (windowed) {
        GetWindowRect(GetDesktopWindow(), &desk);
        GetWindowRect(g_hWnd, &win);
        desk.left = (win.left - win.right - desk.left + desk.right) >> 1;
        desk.top = (win.top - win.bottom - desk.top + desk.bottom) >> 1;
        if (desk.left < 0)
            desk.left = 0;
        if (desk.right < 0)
            desk.right = 0;
        MoveWindow(g_hWnd, desk.left, desk.top, win.right - win.left, win.bottom - win.top, 1);
    }
    Ghw_SetClearZ(0.99997f);
    Ghw_SetAlphaRef(0x80);
    sys_SetWndHook(Nop44dbe0);
    Ghw_SetGammaRamp(g_GameGamma);
    g_VideoMode = mode;
    g_ScreenW = w;
    g_ScreenH = h;
    ((int *)&g_Viewport)[0] = w;
    ((int *)&g_Viewport)[1] = h;
    g_SysWidth = w;
    g_SysHeight = h;
    g_SysWindowed = windowed;
    ResetViewClip(&g_Viewport);
    g_9f36e0 = h;
    g_9f36e4 = h;
    g_9f36dc = 0;
    g_ViewTop = 0;
    g_9f36f4 = 0;
    g_ViewBottom = 0x300;
    g_9f36f0 = 0x300;
    g_9f36f8 = 0x300;
    return 1;
}
#endif
#pragma auto_inline(on)

// 0x46aca0 (its global is in terrain.cpp's .bss: this function can be
// the first of terrain.cpp)
void SetTerrainFlag(DFINT v)
{
    g_TerrainFlag = v;
}

// 0x469890: fmt with $A, $B and $C replaced by a, b and c.
char *ExpandText(char *fmt, char *a, char *b, char *c)
{
    int n;

    g_Expanded[0] = 0;
    if (strlen(fmt)) {
        n = 0;
        while (*fmt) {
            if (*fmt == '$' && fmt[1] == 'A') {
                if (a) {
                    strcpy(&g_Expanded[n], a);
                    n += strlen(a);
                }
                fmt += 2;
            } else if (*fmt == '$' && fmt[1] == 'B') {
                if (b) {
                    strcpy(&g_Expanded[n], b);
                    n += strlen(b);
                }
                fmt += 2;
            } else if (*fmt == '$' && fmt[1] == 'C') {
                if (c) {
                    strcpy(&g_Expanded[n], c);
                    n += strlen(c);
                }
                fmt += 2;
            } else {
                g_Expanded[n] = *fmt;
                fmt++;
                n++;
            }
        }
        g_Expanded[n] = 0;
    }
    return g_Expanded;
}

// 0x469ce0: the text of the error i.
// Retail bug: another code than 1..3 leaves msg without a value.
char *ErrorText(int i)
{
    char *msg;

    if (i < g_NumErrors) {
        switch (g_Errors[i].code) {
        case 1:
            msg = "Memory allocation failed";
            break;
        case 2:
            msg = "Critical file not found";
            break;
        case 3:
            msg = "Too much memory allocated";
            break;
#ifdef DFSRC_MODERN
        default:
            msg = "Error";  // RETAIL_BUGS.md
            break;
#endif
        }
        if (g_Errors[i].detail[0])
            sprintf(g_ErrorLine, "%s: %s - '%s'", g_Errors[i].where, msg, g_Errors[i].detail);
        else
            sprintf(g_ErrorLine, "%s: %s", g_Errors[i].where, msg);
        return g_ErrorLine;
    }
    return 0;
}

#pragma auto_inline(off)
// 0x469d80: the first two characters of CC.BIN.
void ReadCCBin(char *out, int size)
{
    char path[0x80];
    char buf[0x40];
    char *p;
    FILE *f;

    if (out && size >= 1) {
        memset(out, 0, size);
        p = buf;
        sprintf(path, "%s\\%s\\%s", g_GameDir, "dfbhd", "CC.BIN");
        f = fopen(path, "rb");
        if (f) {
            if (fread(buf, 1, 1, f) > 0) {
                p = buf + 1;
                if (fread(buf + 1, 1, 1, f) > 0)
                    p = buf + 2;
            }
            fclose(f);
        }
        *p = 0;
        StrCopy(out, buf, size);
    }
}
#pragma auto_inline(on)

#pragma auto_inline(off)
// 0x469e50: the functions of each definition from its names.
void SetDefFns(void)
{
    OBJDEF *def;
    char *name;
    int tag;
    int i;

    for (i = 0; i < g_NumObjDefs; i++) {
        def = &g_ObjDefs[i];
        if (*((char *)def + 0x104))
            SetObjectType((char *)def + 0x104, (OBJCLASS *)def);
        else
            SetObjectType("Null", (OBJCLASS *)def);
        name = (char *)&g_ObjDefs[i] + 0x110;
        if (*name) {
            ((char *)&tag)[0] = name[3];
            ((char *)&tag)[1] = name[2];
            ((char *)&tag)[2] = name[1];
            ((char *)&tag)[3] = name[0];
            GetModelFns(tag, (char *)&g_ObjDefs[i] + 0x114, (char *)&g_ObjDefs[i] + 0x118);
        } else {
            DEFINT(&g_ObjDefs[i], 0x114) = 0;
            DEFINT(&g_ObjDefs[i], 0x118) = 0;
        }
        def = &g_ObjDefs[i];
        if (*((char *)def + 0x124))
            SetObjectFns((char *)def + 0x124, def);
        else
            SetObjectFns("Null", def);
        def = &g_ObjDefs[i];
        if (*((char *)def + 0x140))
            FindElemFns((char *)def + 0x140, (char *)def);
        else
            FindElemFns("Null", (char *)def);
    }
}
#pragma auto_inline(on)
