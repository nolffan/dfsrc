// gameloop.cpp -- the frame of the game: the description of the session
// (its key, its id, its names), the loop that runs one frame of the game
// ("Game Loop"), the end of a game and the menus that the frame opens,
// the texts of the string tables, the fonts, the loading and reload
// screens, the respawn menu, the screenshots and the load of a mission.
// Reconstructed for dfsrc from dfbhd.exe (0x4b4380..0x4bd200): one
// object, from the constructor table entry 0x4b4380 to the <string>
// guard 0x4bd1e0. The static texts "&" of the text functions
// (0x63fc94..0x63fca8) are used through all of it: the functions that
// use them inline GameText and MenuText. The name of the file is ours.

#include "dfint.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <windows.h>
#include "object.h"
#include "game.h"
#include "nlib.h"
#ifdef DFSRC_MODERN
#include "modern.h"
#endif
#include "stats.h"
#include "session.h"
#include "netmsg.h"
#include "sky.h"
#include "player.h"
#include "menustack.h"
#include "display.h"

struct GImage;                                               // glib.h

extern "C" {
void InitGlassStates(void);
void FindObjectPlane(OBJECT *obj);                           // 0x475460 (bms.cpp)
void StrCopy(char *dst, char *src, int size);                // 0x446ed0
extern "C++" void Ghw_Log(const char *msg);                  // 0x5aaff0 (gversion.cpp)
char *CurrentMenu(void);                                     // 0x4bf250
void SetGameMenu(char *name);                                  // 0x4bf120
void FreeObject(OBJECT *obj);                                // 0x4418b0
int BuildUnknown423730(char *buffer, int size, int a);            // 0x423730
void NetSend(int msg, int a, int b, char *buffer, int size); // 0x4238a0
void ClientNetFrame(void);                                    // 0x4255d0
void Unknown423f90(void);                                    // 0x423f90
extern "C++" void ClearFarp(void);
void ShowReloadScreen(void);
void StopRecord(void);
void StopReplay(void);
extern "C++" int ServerSendAll(void);                       // 0x4a8060 (srvgame.cpp)
void FreePowerups(void);
void FreeAmmoDefs(void);
void CopyPlayerWeapons(void);
void EndMissionSounds2(void);
void CloseBank(void);
void snd_Unknown56ba30(void);
void FreeMissionSounds(void);
void Unknown4f65c0(void);
void FreeShaderMaterials(void);
void FreeWakeTextures(void);
void Unknown5382e0(void);
void FreeHudImages(void);
void FreeParticleTextures(void);
void ReleaseModels(void);
void FreeOceanMaterials(void);
void FreeTerrain(void);
void FreeWakeBuffers(void);
void FreeScorchBuffers(void);
void ParticlesRestore(void);
void ClearModelFrames(void);
void FreeOceanVB(void);
void ReleaseTerrain(void);
void FreeModelTargets(void);
void FreeShaderTargets(void);
void FreeCinemaTarget(void);
void FreeOceanTarget(void);
void FreeShadowTarget2(void);
void FreeTerrainTargets(void);
void ClearRipples(void);
void RunTriggers4(void);
void UpdatePilotStats(void);
void ServerRestart(void);
void FreeFont(GAMEFONT *font);                                   // 0x4f6b60
void FreeModels(void);
void Hook467a70(void);
void ResetTerrain(void);
void FreeScoreIcons(void);
void Unknown4f6560(void);
void ResetScorch(void);
void ClearWeatherModels(void);
void ResetHudState(void);
void FreeImages(void);
void FreeMapTexture(void);                                   // 0x46c1f0 (terrain.cpp)
void FreeEnvCubes(void);
void FreeAINodes(void);
void FreePaths(void);
void ClearItems(void);
void UpdateParticles(void);
void ClearDefModels(void);
extern "C++" int Ghw_DestroyAllObjects(void);
void FreeAnimMaps(void);
extern "C++" void Ghw_SetE9eeb8(DFINT a, DFINT b);               // 0x5ab250 (gversion.cpp)
int IsThirdPerson(void);
void UpdateObjectsLate(void);
int menus_Loaded(void);
void mouse_Read(void);
void NetUpdate(void);
void UpdateDialogs(int pause);                               // 0x443140 (missiondlg.cpp)
int SysTicks(void);
void TickClock(void);
int Get9dae04(void);
extern "C++" void Unknown461f90(int frame);
void Unknown4240c0(void);
void UpdateDelayedSounds(void);
void UpdateTimedSounds(void);
void StepLevel(void);
void ServerFrame(void);
int GetState4(void);                                          // 0x425830 (clientovr.cpp)
void Unknown472ab0(int frame);
extern "C++" void UpdateRadio(void);
void Unknown4f69f0(void);
extern "C++" void UpdateRipples(int x, int y, int z);
void SendFullPos(void);
void SendPos(void);
void FollowCamera(void);
void UpdateWeapons(void);
void SetParticleLight(int frame);
void UpdateTerrainLights(void);
void TickTextLogs(void);
void TakeEvents(int *p);
void UpdateDialogSounds(int frame);
extern "C++" void UpdateForceFeedback(int frame);
void EndMissionSounds(void);
void StartMission(int restart);
void MakeLoadScreen(void);

int GameLoop(void);
EFFECT *SpawnParticle(PARTICLE *particle, int flags);        // 0x55bf40
EFFECT *SpawnNamedEffect(DFINT a, int b, int x, int y, int z, char *name); // 0x55c130
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int a);          // 0x55f260
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);       // 0x560240
void TouchObject(OBJECT *obj);
extern "C++" void Unknown4ec190(OBJECT *obj);
char *GameText(char *section, char *key);
char *MenuTextDefault(char *section, char *key, char *def);
char *MenuText(char *section, char *key);
char *GameText2(char *section, char *key);
char *MenuText2Default(char *section, char *key, char *def);
void GameLoopInit(void);
void StartPointEffects(OBJECT *obj);
void Unknown4b5100(void);
int GetCammo(int character, int slot);                       // 0x418f20
int FindObjDef(int id);                                       // 0x466cc0
void LoadItem(int item);                                     // 0x43d6a0
void LoadItem770(void);
void DrawLoadScreen(int value);                              // 0x4b8ba0
void LoadVehicleItems(void);
void KillObject(int index, int a, int b);
void ResetHealth(OBJECT *obj);
void LoadAnimMap(char *name, int magic, int a);              // 0x413260
void SetModelFns(MODEL *model);
void NewAnimObj(OBJECT *obj);
int HasAction27(void);
extern "C++" void LoadRadioItems(void);
void ReloadObjects(int show);
void StartAllPointEffects(void);
void LoadFont(char *name, GAMEFONT *font, int scale);            // 0x4f6ba0
int FindImage(char *name);                                   // 0x4ea5d0
void ViewPoint(VIEWPORT *view, int *x, int *y);                    // 0x52ced0
void DrawBox(int image, int *box, int width, float scale, int color); // 0x4ead00
int TextWidth(char *text, GAMEFONT *font);                       // 0x4f7080
void DrawFontText(GAMEFONT *font, int x, int y, char *text, int a, int b); // 0x4f6cd0
void Report(char *text, int a, int b);                  // 0x462eb0
void UpdateMusic(void);
void DrawServerScreen(void);
void DrawGameFrame(void);
void LoadGameFonts(int width);
void DrawTextBox(VIEWPORT *view, int x, int y, int x2, int y2, char *text, int color);
void DrawTextBox2(VIEWPORT *view, int x, int y, int x2, int y2, char *text);
void DrawTextBox3(VIEWPORT *view, int x, int y, int x2, int y2, char *text, int color);
void TriggeredText(int id);
void Unknown4b5c20(void);
void GameLoopRestart(void);
DFINT GImage_New(void);                                        // 0x5acd30
void GImage_Delete(DFINT texture);                               // 0x5acdc0
void InitImage(IMAGE *image);                                // 0x4ed560
void LoadPicture(IMAGE *image, char *name);                    // 0x4ed1c0
void FreeImage(IMAGE *image);                                // 0x4ec3f0
int GImage_CreateTexture(GImage *img, void *data, int width, int height, int format, unsigned long flags); // 0x5ace40 (glib.h)
void GImage_SetName(DFINT texture, char *name);                   // 0x5acda0
void GImage_Draw(GImage *img, int *rect, unsigned long color);    // 0x5ace80 (glib.h)
void SetCamera(void *camera, CAMERA *view);                  // 0x4181a0
void DrawTerrainNear(void);
void ResetBlendMode(void);
void DrawLodView(int a);
void DrawTerrainLitNear(void);
void Unknown4fd330(void);
void DarkenScreen(int width, int height);
void DrawRain(void);
void DrawSnow(void);
void FlushObjects(void);

void ShowReloadScreen(void);
void RenderEnvFace(int unused, int face, int size);
void DrawViewText(VIEWPORT *view, int x, int y, int a, char *text, GAMEFONT *font, int color, int b); // 0x52dd90
void DrawRespawnMenu(void);
// GLib2 (glib.h, C++ linkage).
extern "C++" {
int Ghw_TestDevice();                                        // 0x5a9410
int Ghw_BeginScene();                                        // 0x5a9690
int Ghw_EndScene();                                          // 0x5a96e0
int Ghw_Present();                                           // 0x5a9760
void Ghw_SetClearColor(GCOLOR color);                        // 0x5a9d10
void Ghw_SetColor(GCOLOR color);                             // 0x5a9d20
void Ghw_SetClearZ(float z);                                 // 0x5a9d40
void Ghw_Clear(RECT *r, int flags);                          // 0x5a9dd0
void Ghw_GetViewport(RECT *r);                               // 0x5a9220
int Ghw_MoveToXY(int x, int y);                              // 0x5a9eb0
void Ghw_LineToXY(int x, int y);                             // 0x5aa0a0
class GMaterial;
GMaterial *Ghw_GetMaterial(int which);                       // 0x5a92e0
int Ghw_SelectMaterial(GMaterial *m, DWORD flags);           // 0x5a9ca0
void Ghw_LineXY(int x1, int y1, int x2, int y2);             // 0x5aa040
}
void DrawBar(int x, int y, int w, int h, int mark, int percent, int color);
void SetUnknown63fc38(int value);
extern "C++" int Ghw_Snapshot(struct tagRECT *rect, DWORD *out, int count, int mode);       // 0x5aa7e0
extern "C" void SetExtension(char *name, char *ext);         // 0x4c5f90 (tokfile.cpp)
void SaveTGA(char *name, void *pixels, int w, int h);        // 0x4b8910
void SavePCXShot(char *name);                                // 0x4b8550
void Screenshot(void);
void LoadProgress(int value);
void LoadProgressNow(void);
void LoadMessage(char *text, int line, int value);
void ServerInit(void);
void ServerStatusStart(void);
void Unknown4b8fb0(void);
int SameWord(char *a, char *b);                                 // 0x431c10
int BuildUnknown423580(char *buffer, int size, int a);            // 0x423580
void WriteServerInfo(DATABLOCK *block);
void ReadServerInfo(DATABLOCK *block);
void GetServerInfo(void);
void SetCmapPage(int a);
void PlayMenuSound(DFINT a);
void ToggleMap(void);
void Unknown4bc790(void);
IDNAME *FindIdName(IDNAME *list, int id);
IDNAME *FindNameId(IDNAME *list, char *name);
void Unknown4bd120(void);
int ByteSum(unsigned char *p, unsigned int size);
void EndGame(void);
void Unknown4b4900(void);
void Unknown4b4960(void);
}

class CScore;
// The icon of the connection (neticon.cpp; g_NetTimer is one).
class CNetIcon {
public:
    void Free(void);                                         // 0x427bb0
    void Draw();                                             // 0x427c40
    void Load();                                             // 0x427b20
};
// The score of the game from the server (score.cpp: only the method that
// this file calls).
struct CSCORE {
    void Reset(void);                                        // 0x4c24b0
    void Make(void);                                         // 0x4c2250
};


extern int g_Multiplayer;                                    // 0x9f2188
extern int g_IsHost;                                         // 0x9f2190
extern int g_9f2194;                                         // 0x9f2194
extern int g_MaxPlayers;                                     // 0x9f2198
extern int g_9f219c;                                         // 0x9f219c
extern int g_GameType;                                       // 0x9f21a4
extern char g_SessionName[];                                 // 0x9f2008
extern char g_9f1f62[];                                      // 0x9f1f62
extern char g_Unknown9f1fe8[];                               // 0x9f1fe8
extern int g_Unknowna34390;                                  // 0xa34390
extern int g_9ed5dc;                                         // 0x9ed5dc (serverstat.cpp)
#define g_Unknown9ed5dc g_9ed5dc
extern int g_7c7274;                                         // 0x7c7274 (client.cpp)
#define g_Unknown7c7274 g_7c7274
// The data and the length of g_Msg (0x71e0b8, a MSGBUF of client.h).
struct MSGBUF;
extern MSGBUF g_Msg;                                         // 0x71e0b8
#define g_Unknown71e0b8 ((char *)&g_Msg)                      // 0x71e0b8
#define g_Unknown71e4b8 (*(int *)((char *)&g_Msg + 0x400))    // 0x71e4b8
extern int g_Unknown71e4c0;                                  // 0x71e4c0
extern int g_Abort;                                  // 0x9f36a0
extern int g_SessionLost;                                  // 0x9f369c
extern "C" CSCORE g_Score;                                  // 0xa033c8 (score.cpp)
extern int g_Unknown9fa938;                                  // 0x9fa938
extern int g_GameState;                                      // 0x9f3704
extern char g_9f2f0d;                                 // 0x9f2f0d
// The connection timer of neticon.cpp (0x71f288); 0x427bb0 is
// CNetIcon::Free.
class CNetTimer;
extern CNetTimer g_NetTimer;                                 // 0x71f288
#define g_Client (*(CNetIcon *)&g_NetTimer)
extern int g_VideoMode;                                  // 0x95b850
extern int g_Unknown9f209c;                                  // 0x9f209c
extern int g_Unknown9f20a0;                                  // 0x9f20a0
extern GAMEFONT g_GameFonts[4];                                      // 0x95b9b0
extern OBJECT *g_Objects;                                    // 0x715900
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern OBJECT *g_Objects2;                                   // 0x715908
extern int g_Unknown9f211c;                                  // 0x9f211c
extern int g_Unknowna03398;                                  // 0xa03398
extern int g_Unknowna02248;                                  // 0xa02248
extern int g_Unknowna0224c;                                  // 0xa0224c
extern int g_Unknown9f3750;                                  // 0x9f3750
extern int g_Unknown9fb280;                                  // 0x9fb280
// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_Unknown7c72bc (*(int *)((char *)&g_Clock + 0x04))  // 0x7c72bc
#define g_Unknown7c72c0 (*(int *)((char *)&g_Clock + 0x08))  // 0x7c72c0
extern int g_Unknown9f3748;                                  // 0x9f3748
extern int g_Frame;                                          // 0x9f374c
extern int g_Unknown9dae0c;                                  // 0x9dae0c
#include "blk_client.h"
#include "blk_colors.h"
#include "blk_sums.h"
#include "blk_detail.h"
#define g_Unknown7c7248 (*(short *)&g_7c7248)
#define g_Unknown7c7246 (*(short *)&g_7c7246)
#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern int g_ShutDown;                                  // 0x95baf0
extern TEXTRES *g_MenuTexts;                                      // 0x95b8d4
extern TEXTRES *g_MenuTexts2;                                     // 0x95b8d8
extern TEXTRES *g_GameTexts;                                      // 0x95b8dc
extern int g_NumObjectsB;                                    // 0x70dddc
extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjects;                                     // 0x683f10
// Fields of g_MapHeader (0x715698, a MAPHEADER of items.cpp: 0x268 bytes).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698
#define g_Unknown71571c (*(int *)((char *)&g_MapHeader + 0x84)) // 0x71571c
extern unsigned char g_9f2150;                               // 0x9f2150, the character (client.cpp reads it as an int)
extern int g_LoadProgress;                                   // 0x9fb424
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8

extern int g_ScreenW;                                        // 0x95b8ac
extern int g_ScreenH;                                        // 0x95b8b0
extern "C" char g_Camera[];                                  // 0x715930 (render.cpp)

extern int g_ShotFlags;                                      // 0x95b9e8
extern char g_ShotDir[];                                     // 0x95ba70
#define g_MissionFile ((char *)&g_MapHeader + 0x4)           // 0x71569c
extern char g_CustomText[];                                  // 0x9f2224
extern char g_ServerName[];                                  // 0x9ed6b8
extern char g_ServerMission[];                               // 0x9edee0
extern int g_ServerGameType;                                 // 0x9f5290
extern char g_ServerText[];                                  // 0x9f9e98
extern DATABLOCK g_ClientLock2;                              // 0x71e7a0 (dcb.cpp)
extern DATABLOCK g_ServerLock2;                              // 0x9ea7b8 (serverlog.cpp)
#define g_ServerInfo g_ClientLock2
#define g_ServerData g_ServerLock2
extern int g_Unknown71e4bc;                                  // 0x71e4bc
extern DFINT g_Unknowna02210;                                  // 0xa02210
extern DFINT g_Unknowna0220c;                                  // 0xa0220c
#define g_Unknown96d0d4 (*(int *)((char *)&g_PlayerState + 0xe44)) // 0x96d0d4, the last field of g_PlayerState
extern int g_LoadLines;                                      // 0x9ededc
extern char g_LoadText[][256];                               // 0x9f52c0
extern int g_LoadLine[];                                     // 0x9fb200
extern int g_7c7270;                                         // 0x7c7270 (client.cpp)
#define g_Unknown7c7270 g_7c7270
extern int g_7c7250;                                         // 0x7c7250 (client.cpp)
#define g_Unknown7c7250 g_7c7250
extern int g_7c7254;                                         // 0x7c7254 (client.cpp)
#define g_Unknown7c7254 g_7c7254
extern int g_Poof;                                           // 0x7c724c (client.cpp)
#define g_Unknown7c724c g_Poof
extern int g_9ed5e8;                                         // 0x9ed5e8 (serverstat.cpp)
#define g_Unknown9ed5e8 g_9ed5e8
extern int g_ShotNumber;                                     // 0x9ed6d8
extern char g_NoText[];                                      // 0x71e014
extern int g_ClientStats2Count;                              // 0x7c7284 (client.cpp)
#define g_NumPlayers g_ClientStats2Count
struct PLAYERSLOT {
    int unknown00;
    struct PLAYERINFO {
        char unknown00[0x10];
        char used;                              // +0x10
        char unknown11[0x20 - 0x11];
        OBJECT *obj;                            // +0x20
    } *player;                                  // +0x04
};
extern void *g_ClientStats2;                                 // 0x7c7280 (client.cpp)
#define g_7c7280 (*(PLAYERSLOT **)&g_ClientStats2)

int g_Unknown63fc38 = 1;                                     // 0x63fc38 (.data)

// The globals of this file (.bss 0x9f22b0..0x9fb428), in the order of
// their addresses. VC6 does not keep this order (docs/DFBHD.md).
int g_SvrAirCfg[7];                                         // 0x9f22b0, the air weapons of the server: gun, hellfire, hydra, stinger, wings, ?, targeting
int g_Player9f2468;                                         // 0x9f2468
short g_9f246e;                                             // 0x9f246e
char g_9f2470[0x12c];                                       // 0x9f2470, the name of a saved game (mnumain.cpp; the size: the next global)
int g_Unknown9f259c;                                        // 0x9f259c
int g_Unknown9f25a0;                                        // 0x9f25a0
int g_9f25a4;                                               // 0x9f25a4
char g_9f25a9;                                              // 0x9f25a9
char g_HaveFgn2;                                            // 0x9f2f0c
char g_9f2f0d;                                              // 0x9f2f0d
unsigned char g_9f2f0e;                                     // 0x9f2f0e
char g_9f2f10;                                              // 0x9f2f10, the loading screen file exists (MakeLoadScreen)
char g_9f2f11[0x258];                                       // 0x9f2f11, the loadout of the player
int g_SideState[60];                                        // 0x9f316c, the size is not known (60 used)
int g_TextColors[10];                                       // 0x9f3660, the colours of the texts, a table (gblocks.h)
int g_FlagColor;                                            // 0x9f368c
int g_TextColor;                                            // 0x9f3690
int g_9f3694;                                               // 0x9f3694
int g_9f3698;                                               // 0x9f3698
int g_SessionLost;                                          // 0x9f369c, NetSessionLost 0x4ab650 sets it
int g_Abort;                                                // 0x9f36a0
int g_Unknown9f36a4;                                        // 0x9f36a4
int g_Unknown9f36a8;                                        // 0x9f36a8
int g_Unknown9f36ac;                                        // 0x9f36ac
int g_Unknown9f36b0;                                        // 0x9f36b0
int g_ShowHelp;                                             // 0x9f36b4
int g_ShowLegend;                                           // 0x9f36b8
int g_ShowMap;                                              // 0x9f36bc
int g_Unknown9f36c0;                                        // 0x9f36c0
int g_Unknown9f36c4;                                        // 0x9f36c4
int g_Unknown9f36c8;                                        // 0x9f36c8: 1: names, 2: marks
int g_Unknown9f36cc;                                        // 0x9f36cc
int g_Unknown9f36d0;                                        // 0x9f36d0
int g_Unknown9f36d4;                                        // 0x9f36d4
int g_9f36d8;                                               // 0x9f36d8
int g_9f36dc;                                               // 0x9f36dc, the left of the view
int g_9f36e0;                                               // 0x9f36e0
int g_9f36e4;                                               // 0x9f36e4
int g_ViewTop;                                              // 0x9f36e8
int g_ViewBottom;                                           // 0x9f36ec
int g_9f36f0;                                               // 0x9f36f0
int g_9f36f4;                                               // 0x9f36f4
int g_9f36f8;                                               // 0x9f36f8
int g_Unknown9f3700;                                        // 0x9f3700
int g_GameState;                                            // 0x9f3704
int g_9f3710;                                               // 0x9f3710
int g_9f3714;                                               // 0x9f3714, not a multiplayer game
int g_DebugFlags;                                           // 0x9f3718, 0x100: the rounds are not used
int g_9f371c;                                               // 0x9f371c
int g_Unknown9f3720;                                        // 0x9f3720
int g_Unknown9f3724;                                        // 0x9f3724
int g_Unknown9f3728;                                        // 0x9f3728
int g_Unknown9f372c;                                        // 0x9f372c
int g_Unknown9f3730;                                        // 0x9f3730, a count of frames
int g_Unknown9f3734;                                        // 0x9f3734
int g_Unknown9f3738;                                        // 0x9f3738
int g_ReplayTime;                                           // 0x9f3740
int g_Unknown9f3744;                                        // 0x9f3744
int g_Unknown9f3748;                                        // 0x9f3748
int g_Frame;                                                // 0x9f374c, the time of the game
int g_Unknown9f3750;                                        // 0x9f3750
STATEMSG g_StateMsg;                                        // 0x9f3754, netmsg.h
int g_Unknown9f528c;                                        // 0x9f528c
int g_ServerGameType;                                       // 0x9f5290
int g_Unknown9f5294;                                        // 0x9f5294
DFINT g_9f5298;                                               // 0x9f5298, the material of the screen
int g_Sums[6];                                              // 0x9f52a0, the sums that neticon.cpp sends (blk_sums.h)
int g_9f52b8;                                               // 0x9f52b8, the last view of the weapon (DrawGameFrame)
int g_MissionsOver;                                         // 0x9f52bc
char g_LoadText[32][256];                                   // 0x9f52c0, the lines of the loading screen
VIEWPORT g_Viewport;                                        // 0x9f72c0, game.h
int g_ViewStarted;                                          // 0x9f72d8, set when a mission starts
int g_Unknown9f72dc;                                        // 0x9f72dc
GAMESCORE g_GameStats;                                      // 0x9f72e0, stats.h
char g_ServerText[0x2a0];                                   // 0x9f9e98, StrCopy takes 512
char g_StateData1[0x800];                                   // 0x9fa138
int g_Unknown9fa938;                                        // 0x9fa938
char g_StateData2[0x800];                                   // 0x9fa93c
int g_EnvPos[3];                                            // 0x9fb13c
DFINT g_Unknown9fb148;                                        // 0x9fb148
int g_Unknown9fb14c;                                        // 0x9fb14c
extern "C" { SESSION g_Session; }                            // 0x9fb150, session.h
int g_LoadLine[32];                                         // 0x9fb200, by the line of g_LoadText
int g_Unknown9fb280;                                        // 0x9fb280
unsigned long g_LoadColor;                                  // 0x9fb284: of the picture of the loading screen
int g_9fb288;                                               // 0x9fb288
int g_9fb28c;                                               // 0x9fb28c
int g_Unknown9fb290;                                        // 0x9fb290
int g_9fb3d8;                                               // 0x9fb3d8, a mission is loading
int g_StateSize1;                                           // 0x9fb3dc
int g_StateSize2;                                           // 0x9fb3e0
int g_StateSize3;                                           // 0x9fb3e4
int g_StateMsgLen;                                          // 0x9fb3ec
int g_LoadDigits;                                           // 0x9fb3f4: the loading screen shows the percent
int g_Unknown9fb3f8;                                        // 0x9fb3f8, (g_GlassCount 0x9fb3f0 is below)
int g_Unknown9fb400;                                        // 0x9fb400
char g_EmptyText1[4];                                       // 0x9fb404, the empty texts of GameText and MenuText: the sizes are not known
char g_EmptyText2[8];                                       // 0x9fb408
char g_EmptyText3[8];                                       // 0x9fb410
int g_9fb418;                                               // 0x9fb418, the sway of the view is started
int g_9fb41c;                                               // 0x9fb41c
unsigned long g_LoadTick;                                   // 0x9fb420: the time of the last draw
int g_LoadProgress;                                         // 0x9fb424
unsigned int g_LoadShown;                                   // 0x9fb428: the percent of the bar
int g_LoadFrame;                                            // 0x9fb42c
int g_9fb430;                                               // 0x9fb430
unsigned long g_LoadInterval = 100;                         // 0x63fcac (.data)

// 0x4b43f0: clears the session and sets the number of players.
void SESSION::Reset(void)
{
    memset(this, 0, sizeof(*this));
    id = 0;
    maxplayers = g_MaxPlayers;
    if (!g_9f2194)
        maxplayers--;
    if (maxplayers > 51)
        maxplayers = 51;
    unknown28 = g_GameType;
}

// 0x4b4440: starts a session: on a server makes its keys and its id; on
// a client waits for the answer of the server.
void SESSION::Start(void)
{
    int i;
    int time;

    memset(this, 0, sizeof(*this));
    id = 0;
    maxplayers = g_MaxPlayers;
    if (!g_9f2194)
        maxplayers--;
    if (maxplayers > 51)
        maxplayers = 51;
    unknown28 = g_GameType;
    if (g_IsHost) {
        for (i = 0; i < 32; i++)
            key[i] = (unsigned char)((GetTickCount() * rand()) >> 8);
        id = (GetTickCount() * GetTickCount()) & 0xffff;
        while (!id)
            id = (GetTickCount() * GetTickCount()) & 0xffff;
        if (g_Multiplayer)
            flags = g_MpAttrib;
        else
            flags = 0x4204;
        StrCopy(name, g_SessionName, 32);
        StrCopy(unknown50, g_9f1f62, 32);
        StrCopy(game, g_Unknown9f1fe8, 32);
        for (i = 0; i < 32; i++)
            key2[i] = (unsigned char)((GetTickCount() * rand()) >> 8);
        g_Unknown7c7274 = ++g_Unknown9ed5dc;
        return;
    }
    g_Unknown71e4b8 = BuildUnknown423730(g_Unknown71e0b8, 0x400, 0);
    NetSend(0x39, 1, -1, g_Unknown71e0b8, g_Unknown71e4b8);
    g_Unknown71e4c0 = 0;
    time = GetTickCount();
    ClientNetFrame();
    while (!g_Unknown71e4c0) {
        int c;

        if (g_Abort)
            return;
        sys_Pump();
        c = key_Any();
        if (c && (char)c == 27) {
            g_Abort = 1;
            return;
        }
        Unknown423f90();
        if (g_SessionLost)
            return;
        if ((int)GetTickCount() - time > 50) {
            time = GetTickCount();
            ClientNetFrame();
        }
    }
}

// near: the blocks of the client and of the listen server are in the
// other order (VC6 puts the short block first; source shape not found).
// 0x4b4610: ends the game and frees what the mission loaded.
// near: retail puts the three calls of the server after the block of the
// client (the inverted condition gives the same code as ours).
void EndGame(void)
{
    int i;
    int reload;

    ClearFarp();
    g_Score.Reset();
    Ghw_Log("Sniper_Clear()\n");
    reload = 0;
    if (CurrentMenu() == "Post Menu") {
        if (g_Multiplayer && g_IsHost && (g_9f219c == 1 || g_9f219c == 2))
            reload = 0;
        else
            reload = 1;
    }
    if (!g_Unknown9fa938 && reload) {
        ShowReloadScreen();
        GetTickCount();
    }
    StopRecord();
    StopReplay();
    ServerSendAll();
    FreePowerups();
    FreeAmmoDefs();
    if (g_GameState == 8) {
        g_9f2f0d = 1;
        CopyPlayerWeapons();
    } else
        g_9f2f0d = 0;
    EndMissionSounds2();
    CloseBank();
    snd_Unknown56ba30();
    FreeMissionSounds();
    // the client's branch first, as retail lays it out
    if ((g_Multiplayer && g_IsHost && !g_9f2194) == 0) {
        g_Client.Free();
        Unknown4f65c0();
        FreeShaderMaterials();
        FreeWakeTextures();
        Unknown5382e0();
        FreeHudImages();
        Unknown5382e0();
        FreeParticleTextures();
        ReleaseModels();
        FreeOceanMaterials();
        Unknown5382e0();
        FreeTerrain();
        FreeWakeBuffers();
        FreeScorchBuffers();
        ParticlesRestore();
        ClearModelFrames();
        FreeOceanVB();
        Unknown5382e0();
        ReleaseTerrain();
        FreeModelTargets();
        FreeShaderTargets();
        FreeCinemaTarget();
        Unknown5382e0();
        FreeOceanTarget();
        FreeShadowTarget2();
        FreeTerrainTargets();
    } else {
        FreeParticleTextures();
        ReleaseModels();
        FreeTerrain();
    }
    ClearRipples();
    if (g_IsHost)
        RunTriggers4();
    g_Unknown9f209c = g_Sys.windowed;
    g_Unknown9f20a0 = g_VideoMode;
    if (!g_Multiplayer && g_GameStats.winner == 1)
        g_Player9f2468 = g_Unknown9f3744;
    UpdatePilotStats();
    if (g_IsHost)
        ServerRestart();
    FreeFont(&g_GameFonts[0]);
    FreeFont(&g_GameFonts[1]);
    FreeFont(&g_GameFonts[2]);
    FreeFont(&g_GameFonts[3]);
    FreeModels();
    Hook467a70();
    ResetTerrain();
    if (g_Unknown9fb148) {
        GImage_Delete(g_Unknown9fb148);
        g_Unknown9fb148 = 0;
    }
    FreeScoreIcons();
    Unknown4f6560();
    ResetScorch();
    ClearWeatherModels();
    ResetHudState();
    FreeImages();
    FreeMapTexture();
    FreeEnvCubes();
    FreeAINodes();
    FreePaths();
    for (i = 0; i < 256; i++)
        FreeObject(&g_Objects[i]);
    for (i = 0; i < 1200; i++)
        FreeObject(&g_ObjectsB[i]);
    for (i = 0; i < 1200; i++)
        FreeObject(&g_Objects2[i]);
    ClearItems();
    UpdateParticles();
    ClearDefModels();
    Ghw_DestroyAllObjects();
    FreeAnimMaps();
    mouse_SetHandler(0);
    ClipCursor(0);
    Ghw_SetE9eeb8(0, 0);
}

// 0x4b4900
void Unknown4b4900(void)
{
    if (IsThirdPerson()) {
        if (++g_Unknown9f25a0 > 10)
            g_Unknown9f25a0 = 0;
    } else if (++g_Unknown9f259c > 10) {
        if (g_Unknown9f211c)
            g_Unknown9f211c = 0;
        else {
            g_Unknown9f211c = 1;
            g_Unknown9f259c = 0;
        }
    }
}

// 0x4b4960
void Unknown4b4960(void)
{
    UpdateObjectsLate();
}

#ifdef DFSRC_MODERN
extern int g_MouseSpeed;                                     // 0x9f20e4 (links.cpp; not defined yet)

// The modern build: DFSRC_STATE_LOG=<file> (environment) writes the state
// of the world at each 625th frame of the game (10 s of the simulation):
// the objects alive and dead of each side, a sum of the places of the
// objects, the place and the direction of the player. The tests of the
// frame rate compare these lines (docs/MODERN.md).
static void StateProbe(void)
{
    static FILE *f;
    static int tried;
    int alive[4], dead[4];
    unsigned int sum;
    int i;
    OBJECT *o;
    char *p;

    if (!tried) {
        tried = 1;
        p = getenv("DFSRC_STATE_LOG");
        if (p && *p)
            f = fopen(p, "w");
    }
    if (!f || g_Frame % 625)
        return;
    memset(alive, 0, sizeof(alive));
    memset(dead, 0, sizeof(dead));
    sum = 0;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (!o->used)
            continue;
        if (o->health > 0)
            alive[o->side & 3]++;
        else
            dead[o->side & 3]++;
        sum = sum * 31 + o->pos.x;
        sum = sum * 31 + o->pos.y;
        sum = sum * 31 + o->pos.z;
    }
    fprintf(f, "frame %d alive %d %d %d %d dead %d %d %d %d sum %08x", g_Frame,
            alive[0], alive[1], alive[2], alive[3], dead[0], dead[1], dead[2], dead[3], sum);
    if (g_PlayerState.player)
        fprintf(f, " player %d %d %d yaw %d hp %d", g_PlayerState.player->pos.x,
                g_PlayerState.player->pos.y, g_PlayerState.player->pos.z,
                g_PlayerState.player->yaw, g_PlayerState.player->health);
    fprintf(f, " mousespeed %d padlook %d", g_MouseSpeed, g_PadLookTicks);
    fprintf(f, "\n");
    fflush(f);
}
#endif

// near: register allocation (retail keeps the mouse delta in esi and
// saves ebx only in the block that divides).
// 0x4b4970: one frame of the game. Returns 1 when it opened a menu.
int GameLoop(void)
{
    int x, y, dx, dy, n;
    int i;

    if (g_Unknowna03398 && g_Sys.active && g_AppActive) {
        sys_Pump();
        if (menus_Loaded()) {
            g_Unknown9f528c = 0;
            g_Unknown9fb14c = 0;
            g_Unknown9fb290 = 0;
            g_Unknown9f5294 = 0;
        } else {
            mouse_Read();
#ifdef DFSRC_MODERN
            // the right stick of the controller (xinput.c), for the n
            // frames of 16 ms of this draw
            pad_Look(&g_Mouse.dx, &g_Mouse.dy, g_Unknowna02248, g_MouseSpeed);
#endif
            x = g_Mouse.dx * 4;
            y = g_Mouse.dy * 4;
            n = g_Unknowna02248;
            dx = x / n;
            dy = y / n;
            n--;
            g_Unknown9fb14c = x - dx * n;
            g_Unknown9f528c = dx;
            g_Unknown9f5294 = y - dy * n;
            g_Unknown9fb290 = dy;
        }
    } else if (g_Unknowna0224c && g_Sys.active && g_AppActive) {
        g_Unknown9f528c = g_Unknown9fb14c;
        g_Unknown9fb290 = g_Unknown9f5294;
    }
    g_Mouse.dx = g_Unknown9f3750 + g_Unknown9f528c;
    g_Mouse.dy = g_Unknown9fb280 + g_Unknown9fb290;
    g_Unknown9f3750 = g_Unknown9f528c;
    g_Unknown9fb280 = g_Unknown9fb290;
    if (CurrentMenu())
        return 1;
    NetUpdate();
    if (!g_Unknown7c72bc) {
        UpdateDialogs(g_Unknown9f3748);
        g_Unknown9f3748 = 0;
        g_Frame++;
#ifdef DFSRC_MODERN
        StateProbe();
#endif
        if (!g_Unknown9dae0c)
            g_Unknown9dae0c = SysTicks();
    }
    TickClock();
    if (g_IsHost && !g_Unknown7c72bc && !g_Unknown7c72c0 && !Get9dae04()
        && g_ReplayTime > 0)
        g_ReplayTime--;
    sys_Pump();
    if (!menus_Loaded())
        Unknown461f90(g_Frame);
    Unknown4240c0();
    UpdateDelayedSounds();
    UpdateTimedSounds();
    StepLevel();
    if (g_IsHost && !g_Unknown7c72bc)
        ServerFrame();
    if (!GetState4() && (!g_Multiplayer || !g_9f3710)) {
        Unknown472ab0(g_Frame);
        UpdateRadio();
    }
    Unknown4f69f0();
    if (g_PlayerState.player)
        UpdateRipples(g_PlayerState.player->pos.x, g_PlayerState.player->pos.y, g_PlayerState.player->pos.z);
    if (g_Unknown7c7248 == g_Unknown7c7246)
        SendFullPos();
    else
        SendPos();
    if (g_CamTarget)
        FollowCamera();
    if (!g_Unknown7c72bc) {
        UpdateWeapons();
        SetParticleLight(g_Frame);
        UpdateTerrainLights();
    }
    TickTextLogs();
    if (++g_Unknown9fb400 >= 62) {
        g_Unknown9f3724 = g_Unknown9f3720;
        g_Unknown9f3720 = 0;
        g_Unknown9fb400 -= 62;
        g_Unknown9f3734 = g_Timer.ticks - g_Unknown9f3728;
        g_Unknown9f3728 = g_Timer.ticks;
        TakeEvents(&g_Unknown9f3738);
    }
    if (g_Unknowna0224c) {
        UpdateDialogSounds(g_Frame);
        UpdateForceFeedback(g_Frame);
    }
    g_Unknown9f372c++;
    if (g_GameState == 8)
        goto menu;
    if (g_GameState == 4) {
        if (!g_Multiplayer) {
            g_Unknown9f36b0 = 0;
            g_Unknown9f372c = 0;
            EndMissionSounds();
            CloseBank();
            for (i = 0; i < 256; i++)
                FreeObject(&g_Objects[i]);
            for (i = 0; i < 1200; i++)
                FreeObject(&g_ObjectsB[i]);
            for (i = 0; i < 1200; i++)
                FreeObject(&g_Objects2[i]);
            ClearItems();
            UpdateParticles();
            if (g_IsHost)
                RunTriggers4();
            g_Unknown9f209c = g_Sys.windowed;
            g_Unknown9f20a0 = g_VideoMode;
            if (!g_Multiplayer && g_GameStats.winner == 1)
                g_Player9f2468 = g_Unknown9f3744;
            UpdatePilotStats();
            ServerRestart();
            StartMission(1);
            return 0;
        }
        if (!g_IsHost) {
menu:
            SetGameMenu(g_GameLoopRec.name);
            return 1;
        }
    }
    if (g_ShutDown) {
        SetGameMenu(0);
        return 1;
    }
    if (!g_GameState)
        return 0;
    SetGameMenu(g_PostMenuRec.name);
    return 1;
}

// The files of the terrain of the mission. Retail calls MenuText and
// LoadMessage here (it expands them at each other place of StartMission).
char *MenuText(char *section, char *key);
extern "C" {
void LoadPolytrn(char *trn, char *env);                      // 0x5419b0
void InitTerrain(int water, int b);                          // 0x542300
}
#define g_715720 (*(int *)((char *)&g_MapHeader + 0x88))     // 0x715720
inline void LoadTerrainFiles2(void)
{
    char *text = MenuText("LoadingText", "STRLTEXT5");

    LoadMessage(text, 0xff8040, 10);
    LoadPolytrn(&*((char *)&g_MapHeader + 0x44), &*((char *)&g_MapHeader + 0xdc));
    if (g_715720 & 1)
        InitTerrain((*(int *)((char *)&g_MapHeader + 0x98) | 0xffff0000) << 15, g_715720 & 0x100000);
    else
        InitTerrain(0, g_715720 & 0x100000);
}

inline void LoadTerrainFiles(void)
{
    LoadTerrainFiles2();
}

// The texts of the game: the text of a key of a section of the string
// tables. With the flag 0x10000 of g_DebugFlags the game shows "&" for
// each text.

// 0x4b4dc0
char *GameText(char *section, char *key)
{
    static char none[] = "&";
    char **text;

    if (g_GameTexts) {
        if (g_DebugFlags & 0x10000)
            return none;
        text = (char **)text_Find(g_GameTexts, section, key);
        if (text && *text)
            return *text;
    }
    return g_EmptyText1;
}

// 0x4b4e10
char *MenuTextDefault(char *section, char *key, char *def)
{
    static char none[] = "&";
    char **text;

    if (g_MenuTexts) {
        if (g_DebugFlags & 0x10000)
            return none;
        text = (char **)text_Find(g_MenuTexts, section, key);
        if (text && *text)
            return *text;
    }
    return def;
}

// 0x4b4e50
char *MenuText(char *section, char *key)
{
    static char none[] = "&";
    char **text;
    // Dead locals: they make the source as large as retail's for the
    // inline budget (SetObjectNames calls the last MenuText).
    int dd = (int)key * 2;
    int de = (int)section * 3;
    int df = (int)key * 5;

    if (g_MenuTexts) {
        if (g_DebugFlags & 0x10000)
            return none;
        text = (char **)text_Find(g_MenuTexts, section, key);
        if (text && *text)
            return *text;
    }
    return g_EmptyText2;
}

// 0x4b4ea0
char *GameText2(char *section, char *key)
{
    static char none[] = "&";
    char **text;

    if (g_GameTexts) {
        if (g_DebugFlags & 0x10000)
            return none;
        text = (char **)text_Find(g_GameTexts, section, key);
        if (text && *text)
            return *text;
    }
    return g_EmptyText3;
}

// 0x4b4ef0: the text of the second menu table (it tests the first).
char *MenuText2Default(char *section, char *key, char *def)
{
    static char none[] = "&";
    char **text;

    if (g_MenuTexts) {
        if (g_DebugFlags & 0x10000)
            return none;
        text = (char **)text_Find(g_MenuTexts2, section, key);
        if (text && *text)
            return *text;
    }
    return def;
}

// 0x4b4f40: the start of the menu "Game Loop".
void GameLoopInit(void)
{
    StartMission(0);
    g_Unknown9fb3f8 = 0;
}

// 0x4b4f60: starts the effects of the user points of the model of an
// object that have the name of its definition, or else its named effect.
void StartPointEffects(OBJECT *obj)
{
    MODEL *model;
    MODELPOINT *points;
    MODELPOINT *point;
    char *name;
    int i;
    int count;
    VECTOR v;
    PARTICLE p;

    model = obj->def->model;
    count = 0;
    if (model) {
        points = (MODELPOINT *)model->points;
        name = (char *)obj->def + 0x2b4;
        point = points;
        for (i = 0; i < model->numpoints; i++, point++) {
            memset(&p, 0, sizeof(p));
            p.unknown08 = (DFINT)((char *)obj->def + 0x294);
            if (_stricmp(point->name, name))
                continue;
            if (!(obj->flags & 0x80000)) {
                if (obj->unknown12c)
                    PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
                else if (obj->def && obj->def->unknown184)
                    PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
                else
                    PlaceMatrix(OBJMATRIX(obj), &obj->place);
            }
            v.x = point->pos.x;
            v.y = point->pos.y;
            v.z = point->pos.z;
            TransformPoint(OBJMATRIX(obj), &v, &p.pos);
            v.x = point->dir.x;
            v.y = point->dir.y;
            v.z = point->dir.z;
            TransformDir(OBJMATRIX(obj), &v, &p.dir);
            p.type = 2;
            p.target = obj;
            obj->effect = SpawnParticle(&p, 0);
            count++;
        }
        if (count)
            goto done;
    }
    obj->effect = SpawnNamedEffect((DFINT)obj, 0, obj->pos.x, obj->pos.y, obj->pos.z,
                                   (char *)obj->def + 0x294);
done:
    TouchObject(obj);
}

// Retail does not expand this function in StartMission.
#pragma auto_inline(off)
// 0x4b5100: the objects (things and vehicles) whose model has ... (+0xb8).
void Unknown4b5100(void)
{
    int i;
    OBJECT *obj;

    for (i = 0; i < g_NumObjectsB; i++) {
        obj = &g_ObjectsB[i];
        if (obj->used && obj->model && *(int *)((char *)obj->model + 0xb8))
            Unknown4ec190(obj);
    }
    for (i = 0; i < g_NumObjects2; i++) {
        obj = &g_Objects2[i];
        if (obj->used && obj->model && *(int *)((char *)obj->model + 0xb8))
            Unknown4ec190(obj);
    }
}
#pragma auto_inline(on)

// The index of an object in the object block.
#define OBJINDEX(obj) (((char *)(obj) - (char *)g_Objects) / sizeof(OBJECT))

// 0x4b5190: loads again the definitions of the objects of the mission
// and their models; show: show the progress.
void ReloadObjects(int show)
{
    int i;
    int item;
    int hide;
    OBJECT *obj;

    if (g_Multiplayer) {
        LoadItem(FindObjDef((int)(float)GetCammo(5, 10)));
        LoadItem(FindObjDef((int)(float)GetCammo(6, 10)));
        LoadItem(FindObjDef((int)(float)GetCammo(7, 10)));
        LoadItem(FindObjDef((int)(float)GetCammo(8, 10)));
        LoadItem(FindObjDef((int)(float)GetCammo(9, 10)));
        LoadItem(FindObjDef((int)(float)GetCammo(10, 10)));
        LoadItem(FindObjDef((int)(float)GetCammo(11, 10)));
        LoadItem(FindObjDef((int)(float)GetCammo(12, 10)));
    } else {
        switch (g_Unknown71571c) {
        case 1:
            item = FindObjDef((int)(float)GetCammo(g_9f2150, 10));
            break;
        case 2:
            item = FindObjDef((int)(float)GetCammo(g_9f2150, 12));
            break;
        default:
            item = FindObjDef((int)(float)GetCammo(g_9f2150, 11));
            break;
        }
        LoadItem(item);
    }
    LoadItem(FindObjDef(0x85f));
    LoadItem770();
    if (show)
        LoadProgress(g_LoadProgress);
    Unknown5382e0();
    if (show)
        LoadProgress(g_LoadProgress);
    LoadVehicleItems();
    if (show)
        LoadProgress(g_LoadProgress);
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++) {
        if (!obj->used)
            continue;
        hide = 0;
        if (!g_IsHost && !(obj->flags & 1) && (obj->flags & 0xc))
            hide = 1;
        LoadItem(obj->used);
        obj->def = OBJDEFAT(obj->used);
        obj->model = obj->def->model;
        obj->unknown2c = DEFFIELD(obj->def, 0xc0);
        OBJFIELD(obj, 0x30) = DEFFIELD(obj->def, 0xc4);
        OBJFIELD(obj, 0x154) = DEFFIELD(obj->def, 0x170);
        obj->health = obj->def->maxhealth;
        *(short *)((char *)obj + 0xe4) = *(short *)((char *)obj->def + 0x15e);
        TouchObject(obj);
        if (hide) {
            obj->flags &= ~0xc;
            obj->health = 0;
            KillObject(OBJINDEX(obj), 0, 1);
        }
    }
    if (show)
        LoadProgress(g_LoadProgress);
    for (i = 0, obj = g_Objects2; i < g_NumObjects2; i++, obj++) {
        if (!obj->used)
            continue;
        hide = 0;
        if (!g_IsHost && !(obj->flags & 1) && (obj->flags & 0xc))
            hide = 1;
        LoadItem(obj->used);
        obj->def = OBJDEFAT(obj->used);
        obj->model = obj->def->model;
        obj->unknown2c = DEFFIELD(obj->def, 0xc0);
        OBJFIELD(obj, 0x30) = DEFFIELD(obj->def, 0xc4);
        OBJFIELD(obj, 0x154) = DEFFIELD(obj->def, 0x170);
        obj->health = obj->def->maxhealth;
        *(short *)((char *)obj + 0xe4) = *(short *)((char *)obj->def + 0x15e);
        TouchObject(obj);
        if (hide) {
            obj->flags &= ~0xc;
            obj->health = 0;
            KillObject(OBJINDEX(obj), 0, 1);
        }
    }
    if (show)
        LoadProgress(g_LoadProgress);
    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++) {
        if (!obj->used)
            continue;
        hide = 0;
        if (!g_IsHost && !(obj->flags & 1) && (obj->flags & 0xc))
            hide = 1;
        if (obj->flags & 1)
            obj->used = FindObjDef((int)(float)GetCammo(*((unsigned char *)obj + 0x244), 10));
        LoadItem(obj->used);
        obj->def = OBJDEFAT(obj->used);
        obj->model = obj->def->model;
        obj->unknown2c = DEFFIELD(obj->def, 0xc0);
        OBJFIELD(obj, 0x30) = DEFFIELD(obj->def, 0xc4);
        ResetHealth(obj);
        *(short *)((char *)obj + 0xe4) = *(short *)((char *)obj->def + 0x15e);
        if (*((char *)obj->def + 0x9c)) {
            LoadAnimMap((char *)obj->def + 0x9c, 0x2a5a8ead, 0);
            SetModelFns(obj->def->model);
            SetModelFns((MODEL *)DEFFIELD(obj->def, 0xc8));
            NewAnimObj(obj);
        }
        TouchObject(obj);
        if (hide) {
            obj->flags &= ~0xc;
            obj->health = 0;
            KillObject(OBJINDEX(obj), 0, 1);
        }
    }
    if (HasAction27())
        LoadRadioItems();
}

// 0x4b5740: starts the effects of the user points of all the things and
// vehicles whose definition names one. Retail does not expand it in
// StartMission.
#pragma auto_inline(off)
void StartAllPointEffects(void)
{
    int i;

    for (i = 0; i < g_NumObjectsB; i++)
        if (g_ObjectsB[i].used && *((char *)g_ObjectsB[i].def + 0x294)
            && !(g_ObjectsB[i].def->flags & 2))
            StartPointEffects(&g_ObjectsB[i]);
    for (i = 0; i < g_NumObjects2; i++)
        if (g_Objects2[i].used && *((char *)g_Objects2[i].def + 0x294)
            && !(g_Objects2[i].def->flags & 2))
            StartPointEffects(&g_Objects2[i]);
}
#pragma auto_inline(on)

// 0x4b57e0: loads the fonts of the game for a screen width.
void LoadGameFonts(int width)
{
    char normal[32];
    char big[32];
    char impact22[32];
    char impact38[32];
    int base;
    int scale;

    FreeFont(&g_GameFonts[0]);
    FreeFont(&g_GameFonts[1]);
    FreeFont(&g_GameFonts[2]);
    FreeFont(&g_GameFonts[3]);
    base = 640;
    if (width <= 640) {
        sprintf(big, "Arial12b.fnt");
        sprintf(normal, "Arial14n.fnt");
        base = 640;
#ifdef DFSRC_MODERN
    /* any width (retail has no fonts for a width of 641..799 or 801..1023) */
    } else if (width < 1024) {
#else
    } else if (width == 800) {
#endif
        sprintf(big, "Arial14b.fnt");
        sprintf(normal, "Arial14n.fnt");
        base = 800;
    } else if (width >= 1024) {
        sprintf(big, "Arial16b.fnt");
        sprintf(normal, "Arial16n.fnt");
        base = 1024;
    }
    scale = (width << 16) / base;
    LoadFont(normal, &g_GameFonts[0], scale);
    LoadFont(big, &g_GameFonts[1], scale);
    sprintf(impact22, "Impac22b.fnt");
    scale = (width << 16) / 800;
    LoadFont(impact22, &g_GameFonts[2], scale);
    sprintf(impact38, "Impac38b.fnt");
    LoadFont(impact38, &g_GameFonts[3], scale);
}

// (Retail copies x, y, x2 and y2 into locals: the copies of y, x2 and y2
// get the slots of their arguments. The two tests of the text are two
// ifs with the same body: this gives retail's place of the merged block.)
// 0x4b5930: draws a box ("stdbox") from (x, y) to (x2, y2) with a text
// in it.
void DrawTextBox(VIEWPORT *view, int x, int y, int x2, int y2, char *text, int color)
{
    int px, py, qx, qy;
    int tx, ty;
    int box[4];
    int image;
    float scale;
    unsigned int width;
    unsigned int margin;

    px = x;
    py = y;
    qx = x2;
    qy = y2;
    tx = x + 15;
    ty = y + 2;
    image = FindImage("stdbox");
#ifdef DFSRC_MODERN
    scale = display_Width43(g_Viewport.width, g_Viewport.height) * 0.000625f;   /* the 4:3 width (display.cpp) */
#else
    scale = g_Viewport.width * 0.000625f;
#endif
    ViewPoint(view, &px, &py);
    ViewPoint(view, &qx, &qy);
    ViewPoint(view, &tx, &ty);
    box[0] = px;
    box[1] = py;
    box[2] = qx;
    box[3] = qy;
    if (!text) {
        DrawBox(image, box, 0, scale, color);
        return;
    }
    if (!*text) {
        DrawBox(image, box, 0, scale, color);
        return;
    }
    width = TextWidth(text, &g_GameFonts[1]) + 2;
    margin = (unsigned int)(scale * 12.0f);
    if (width > margin)
        width -= margin;
    DrawBox(image, box, width, scale, color);
    DrawFontText(&g_GameFonts[1], tx, ty, text, -1, 1);
}

// 0x4b5a50: the same with a wider margin and a fixed color.
void DrawTextBox2(VIEWPORT *view, int x, int y, int x2, int y2, char *text)
{
    int px, py, qx, qy;
    int tx, ty;
    int box[4];
    int image;
    float scale;
    unsigned int width;
    unsigned int margin;

    px = x;
    py = y;
    qx = x2;
    qy = y2;
    tx = x + 20;
    ty = y + 2;
    image = FindImage("stdbox");
#ifdef DFSRC_MODERN
    scale = display_Width43(g_Viewport.width, g_Viewport.height) * 0.000625f;   /* the 4:3 width (display.cpp) */
#else
    scale = g_Viewport.width * 0.000625f;
#endif
    ViewPoint(view, &px, &py);
    ViewPoint(view, &qx, &qy);
    ViewPoint(view, &tx, &ty);
    box[0] = px;
    box[1] = py;
    box[2] = qx;
    box[3] = qy;
    if (!text) {
        DrawBox(image, box, 0, scale, 0xff);
        return;
    }
    width = TextWidth(text, &g_GameFonts[1]) + 2;
    margin = (unsigned int)(scale * 24.0f);
    if (width > margin)
        width -= margin;
    DrawBox(image, box, width, scale, 0xff);
    DrawFontText(&g_GameFonts[1], tx, ty, text, -1, 0);
}

// 0x4b5b70
void DrawTextBox3(VIEWPORT *view, int x, int y, int x2, int y2, char *text, int color)
{
    DrawTextBox(view, x, y, x2, y2, text, color);
}

// 0x4b5ba0: shows the triggered text number id ("Triggered Text",
// "ID%03i").
void TriggeredText(int id)
{
    char key[32];
    char *text;

    sprintf(key, "ID%03i", id);
    text = GameText("Triggered Text", key);
    if (strlen(text))
        Report(text, -1, 0x3a2);
}

// 0x4b5c20
void Unknown4b5c20(void)
{
    Ghw_Present();
#ifdef DFSRC_NOASM
    ;
#else
    __asm emms
#endif
}

// 0x4b5c30: the fourth handler of the menu "Game Loop".
void GameLoopRestart(void)
{
    int i;
    OBJECT *obj;

    if (!g_Unknown7c72bc)
        UpdateMusic();
    if (g_9f2194 && g_IsHost && g_Multiplayer) {
        if (g_Unknown9f3700)
            DrawServerScreen();
        else
            DrawGameFrame();
    } else if (g_IsHost && g_Multiplayer)
        DrawServerScreen();
    else
        DrawGameFrame();
    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        obj->flags &= ~0x1800;
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
        obj->flags &= ~0x1800;
    g_Unknown9f3720++;
    g_Unknown9f3748 = 1;
}

// The functions that MakeLoadScreen calls.
struct GHWCAPS;
struct GHWCAPS;
extern "C++" void Ghw_GetDeviceCaps(GHWCAPS *caps);              // 0x5a9210 (glib.h: GHWCAPS *)
class GFont;
extern "C" {
int DrawWrappedText(char *text, GFont *f, int x0, int y0, int x1, int y1, int align, int color,
                    int start, int indent1, int indent2);    // 0x4f7360 (grm.cpp)
char *Substitute(char *text, char **args, int n);            // 0x4c7a40 (sysinfo.cpp)
}
// A font of GLib2 (glib.h; 0x1314 bytes): the methods that this file
// calls, and the fields of the software draw.
struct GFONTFILE;
class GFont {
public:
    GFont();                                                 // 0x5acf70
    ~GFont();                                                // 0x5acfb0
    int Load(GFONTFILE *data);                               // 0x5acff0
    int Free();                                              // 0x5ad9b0
    int SetTab(int tab);                                     // 0x5ada60
    char unknown0000[0x12f0];
    int keepcopy;                                            // +0x12f0
    void *buf;                                               // +0x12f4, the target of the software draw
    int pitch;                                               // +0x12f8
    char unknown12fc[0x1314 - 0x12fc];
};
extern char g_ServerName[];                                  // 0x9ed6b8
extern char g_ServerMission[];                               // 0x9edee0

// 0x4b5cf0: makes the texture of the loading screen: the picture of the
// mission (loadscrn.pcx in a multiplayer game); in a multiplayer game the
// texts are drawn into it: the server, the mission, the game type, the
// goals and the hints of the game type, and the message of the server.
// near: written from the Ghidra draft; the registers.
void MakeLoadScreen(void)
{
    char *title;
    char *goal;
    int teams;
    GFont *font1;
    GFont *font2;
    void *data1;
    void *data2;
    const char *name;
    char *colors[2];
    char orange[] = "<cFC8932>";
    char grey[] = "<cE0E0E0>\t";
    IMAGE img;
    char file[0x104];
    char text[0x200];
    char body[0x2000];
    int caps[0x60];

    Ghw_GetDeviceCaps((GHWCAPS *)caps);
    g_LoadColor = caps[6] ? 0xff7f7f7f : 0xffffffff;
    if (g_Unknown9fb148) {
        GImage_Delete(g_Unknown9fb148);
        g_Unknown9fb148 = 0;
    }
    name = g_Multiplayer ? "loadscrn.pcx" : g_9f1f62;
    strcpy(file, name);
    SetExtension(file, "pcx");
    if (file_ExistsEx(file))
        g_9f2f10 = 1;
    else {
        g_9f2f10 = 0;
        if (g_GameState == 8) {
            strcpy(file, "loadscrn.pcx");
            if (file_ExistsEx(file))
                goto load;
        }
        strcpy(file, "loadscrn.pcx");
    }
load:
    InitImage(&img);
    LoadPicture(&img, file);
    if (!img.data)
        return;
    if (g_Multiplayer) {
        if (g_IsHost)
            g_Score.Make();
        font1 = new GFont;
        font1->keepcopy = 1;
        data1 = file_LoadFileEx("Arials18.fnt");
        if (data1) {
            font2 = new GFont;
            font1->Load((GFONTFILE *)data1);
            font1->buf = img.data;
            font1->pitch = img.width;
            font1->SetTab(0);
            font2->keepcopy = 1;
            data2 = file_LoadFileEx("Arial22.fnt");
            if (data2) {
                font2->Load((GFONTFILE *)data2);
                font2->buf = img.data;
                font2->pitch = img.width;
                font2->SetTab(0);
            }
            switch (g_GameType) {
            case 0:
                title = MenuText("LoadingText", "LTGT_DM");
                goal = MenuText("LoadingText", "LT_PRIMARY_DM");
                teams = 0;
                break;
            case 1:
                title = MenuText("LoadingText", "LTGT_TDM");
                goal = MenuText("LoadingText", "LT_PRIMARY_TDM");
                teams = 1;
                break;
            case 2:
                title = MenuText("LoadingText", "LTGT_COOP");
                goal = MenuText("LoadingText", "LT_PRIMARY_COOP");
                teams = 1;
                break;
            case 3:
                title = MenuText("LoadingText", "LTGT_TKOTH");
                goal = MenuText("LoadingText", "LT_PRIMARY_TKOTH");
                teams = 1;
                break;
            case 4:
                title = MenuText("LoadingText", "LTGT_KOTH");
                goal = MenuText("LoadingText", "LT_PRIMARY_KOTH");
                teams = 0;
                break;
            case 5:
                title = MenuText("LoadingText", "LTGT_SD");
                goal = MenuText("LoadingText", "LT_PRIMARY_SD");
                teams = 1;
                break;
            case 6:
                title = MenuText("LoadingText", "LTGT_AD");
                goal = MenuText("LoadingText", "LT_PRIMARY_AD");
                teams = 1;
                break;
            case 7:
                title = MenuText("LoadingText", "LTGT_CTF");
                goal = MenuText("LoadingText", "LT_PRIMARY_CTF");
                teams = 1;
                break;
            case 8:
                title = MenuText("LoadingText", "LTGT_FB");
                goal = MenuText("LoadingText", "LT_PRIMARY_FB");
                teams = 1;
                break;
            default:
                title = goal = "??";
                teams = 0;
                break;
            }
            colors[0] = orange;
            colors[1] = grey;
            font1->SetTab(0x78);
            if (g_ServerName[0]) {
                text[0] = 0;
                sprintf(&text[strlen(text)], "<cFFFFFF>");
                sprintf(&text[strlen(text)], "%s", g_ServerName);
                sprintf(&text[strlen(text)], "<cFFFFFF>");
                DrawWrappedText(text, font2, 0x1c, 0x18, 0x304, 0x1f4, 3, -1, 0, 0, 1);
            }
            if (g_ServerMission[0]) {
                text[0] = 0;
                sprintf(&text[strlen(text)], "<cFFFFFF>");
                sprintf(&text[strlen(text)], "%s", g_ServerMission);
                sprintf(&text[strlen(text)], "<cFFFFFF>");
                DrawWrappedText(text, font2, 0x1c, 0x18, 0x304, 0x1f4, 4, -1, 0, 0, 1);
            }
            if (title[0]) {
                text[0] = 0;
                sprintf(&text[strlen(text)], "<cFFFFFF>");
                sprintf(&text[strlen(text)], "%s", title);
                sprintf(&text[strlen(text)], "<cFFFFFF>");
                DrawWrappedText(text, font2, 0x1c, 0x18, 0x304, 0x1f4, 5, -1, 0, 0, 1);
            }
            body[0] = 0;
            strcat(body, Substitute(goal, colors, 2));
            strcat(body, Substitute(MenuText("LoadingText", "LT_ARMORY"), colors, 2));
            if (teams) {
                strcat(body, Substitute(MenuText("LoadingText", "LT_MEDICS"), colors, 2));
                strcat(body, Substitute(MenuText("LoadingText", "LT_PSPS"), colors, 2));
            }
            strcat(body, Substitute(MenuText("LoadingText", "LT_EWEAPS"), colors, 2));
            strcat(body, Substitute(MenuText("LoadingText", "LT_MAPLEGEND"), colors, 2));
            DrawWrappedText(body, font1, 0x1c, 0x34, 0x304, 0x1f4, 3, -1, 0, 0, 1);
            if (g_ServerText[0]) {
                sprintf(body, "<c80E0FF>%s:\r\n<cFFFFFF>",
                        MenuTextDefault("LoadingText", "LT_SERVERMSG", "Message from Game Server"));
                strcat(body, g_ServerText);
                DrawWrappedText(body, font1, 0x1c, 0x210, 0x304, 0x244, 3, -1, 0, 0, 1);
            }
            font2->Free();
            delete font2;
            font1->Free();
            delete font1;
            if (data2)
                fmem_Free(data2);
            fmem_Free(data1);
        }
    }
    g_Unknown9fb148 = (int)GImage_New();
    if (g_Unknown9fb148) {
        GImage_CreateTexture((GImage *)g_Unknown9fb148, img.data, img.width, img.height, 0x600, 0x40000);
        GImage_SetName(g_Unknown9fb148, "Loadscrn");
    }
    FreeImage(&img);
}

// 0x4b6bd0: shows the picture of the reload (mnurelod.pcx) on the two
// buffers of the screen.
void ShowReloadScreen(void)
{
    IMAGE image;
    int rect[4];
    DFINT texture;

    texture = GImage_New();
    if (!texture)
        return;
    InitImage(&image);
    LoadPicture(&image, "mnurelod.pcx");
    if (!image.data) {
        GImage_Delete(texture);
        return;
    }
    GImage_CreateTexture((GImage *)texture, image.data, image.width, image.height, 0x300600, 0x40000);
    GImage_SetName(texture, "mnurelod.pcx");
    FreeImage(&image);
    rect[0] = 0;
    rect[1] = 0;
    rect[2] = g_ScreenW;
    rect[3] = g_ScreenH;
    Ghw_BeginScene();
    Ghw_Clear(0, 3);
    GImage_Draw((GImage *)texture, rect, 0x7f7f7f);
    Ghw_EndScene();
    Ghw_Present();
    Ghw_BeginScene();
    Ghw_Clear(0, 3);
    GImage_Draw((GImage *)texture, rect, 0x7f7f7f);
    Ghw_EndScene();
    Ghw_Present();
    GImage_Delete(texture);
}

// 0x4b6cd0: renders one face (0..5) of the environment cube map from
// g_EnvPos.
void RenderEnvFace(int unused, int face, int size)
{
    CAMERA view;

    view.pos[0] = g_EnvPos[2];
    view.pos[1] = g_EnvPos[1];
    view.pos[2] = g_EnvPos[0];
    switch (face) {
    case 0:
        view.yaw = 0xc0000000;
        view.pitch = 0;
        break;
    case 1:
        view.yaw = 0x40000000;
        view.pitch = 0;
        break;
    case 2:
        view.yaw = 0;
        view.pitch = 0x40000000;
        break;
    case 3:
        view.yaw = 0;
        view.pitch = 0xc0000000;
        break;
    case 4:
        view.yaw = 0;
        view.pitch = 0;
        break;
    case 5:
        view.yaw = 0x80000000;
        view.pitch = 0;
        break;
    }
    view.roll = 0;
    view.width = size;
    view.height = size;
    view.left = 0;
    view.top = 0;
    view.right = size - 1;
    view.bottom = size - 1;
    view.fov = 0x5a0000;
    SetCamera(g_Camera, &view);
    face = g_Sky.fades[4].cur;
    ((unsigned char *)&face)[3] = 0xff;
    Ghw_SetClearColor(*(GCOLOR *)&face);
    Ghw_SetClearZ(0.999969482421875f);
    Ghw_Clear(0, 3);
    DrawTerrainNear();
    if (!Ghw_BeginScene()) {
        ResetBlendMode();
        DrawLodView(1);
        DrawTerrainLitNear();
        Unknown4fd330();
        DarkenScreen(size, size);
        DrawRain();
        DrawSnow();
        FlushObjects();
        Ghw_EndScene();
    }
}

// near: registers (y and the loop index are in the other registers).
// 0x4b6e00: the respawn menu of a cooperative game: the title of the
// side of the player, then the four classes (CQB, medic, sniper, gunner)
// with the players of each.
// near: retail keeps y in edi and i in esi (ours: the reverse; the order of
// the declarations and an index loop do not change it). The rest of the
// code is the same.
void DrawRespawnMenu(void)
{
    char *text;
    int y;
    int c;
    int i;
    PLAYERSLOT *slot;
    PLAYERSLOT::PLAYERINFO *player;
    OBJECT *obj;

    if (!g_GameType || g_GameType == 4 || g_GameType == 9)
        return;
    text = g_NoText;
    if (g_PlayerState.player)
        switch (g_PlayerState.player->side) {
        case 1:
            text = MenuText("client", "strcli05");
            break;
        case 2:
            text = MenuText("client", "strcli06");
            break;
        case 3:
            text = MenuText("client", "strcli17");
            break;
        case 4:
            text = MenuText("client", "strcli18");
            break;
        }
    DrawTextBox(&g_Viewport, 0x18, 0x40, 0xf0, 0x2c0, text, 0xff);
    y = 0x60;
    for (c = 5; c <= 8; c++) {
        text = g_NoText;
        switch (c) {
        case 5:
            text = MenuText("Overlays", "STROVR_CQB");
            break;
        case 6:
            text = MenuText("Overlays", "STROVR_MEDIC");
            break;
        case 7:
            text = MenuText("Overlays", "STROVR_SNIPER");
            break;
        case 8:
            text = MenuText("Overlays", "STROVR_GUNNER");
            break;
        }
        DrawViewText(&g_Viewport, 0x40, y, 0, text, &g_GameFonts[1], -0x60, 0);
        y += 0x12;
        for (i = 0, slot = g_7c7280; i < g_NumPlayers; i++, slot++) {
            player = slot->player;
            if (!player)
                continue;
            obj = player->obj;
            if (player->used && obj && !(obj->flags & 2)
                && (OBJFIELD(obj, 0x244) == c || OBJFIELD(obj, 0x244) == c + 4)) {
                DrawViewText(&g_Viewport, 0x40, y, 0, (char *)obj + 0xc8, &g_GameFonts[1],
                             0xff00ff00, 0);
                y += 0x10;
            }
        }
        y += 10;
    }
}

extern "C" {
int GetState1(void);                                         // 0x4257b0 (clientovr.cpp)
int GetState2(void);                                         // 0x4257d0
int GetState3(void);                                         // 0x4257f0
int HaveMarks(void);                                         // 0x441be0
void GetCameraPos(VECTOR *pos, VECTOR *angle);               // 0x441c20
extern "C++" void Unknown508ae0(int x1, int y1, int x2, int y2);          // 0x508ae0: the part of the map that the view shows
void KeyCmdName(void *cmd, char *out);                       // 0x45c2b0 (keynames.cpp)
extern char g_KeyCmdDefs[768 * 100];                         // 0x627bf0 (pilot.cpp: KEYCMD, 100 bytes)
void DrawRespawnOverlay(void);
void SetObjectNames(void);
}
#define KEYCMD_KEYS(i) ((short *)((char *)g_KeyCmdDefs + (i) * 100 + 0x10))
extern int g_9f3710;                                         // 0x9f3710

// The functions that DrawGameFrame calls.
extern "C" {
void Hook467a90(void);                                       // 0x467a90 (main.cpp, StepCinema)
void Hook467aa0(void);                                       // 0x467aa0 (main.cpp, DrawCinema)
void Hook467ab0(void);                                       // 0x467ab0 (main.cpp, DrawCinemaOver)
int Hook467ac0(void);                                        // 0x467ac0 (main.cpp, CinemaRunning)
void SetVehicleCamera(OBJECT *obj, int mode);                // 0x43bec0 (rotor.cpp)
void UpdateCamera(void);                                     // 0x43b5e0 (rotor.cpp)
int WeaponMode1(void);                                       // 0x488d90 (player.cpp)
int WeaponMode2(void);                                       // 0x488dc0 (player.cpp)
int ScriptSpeechUpdate(void);                                // 0x495910 (script.cpp)
void ApplySkyFog(void);                                      // 0x4f5450 (sky.cpp)
void NewSway(void);                                          // 0x489860 (player.cpp)
int ClampZoom(void);                                         // 0x488260 (waypoint.cpp)
float SetFloat64b4ec(float v);                               // 0x4fbc80 (texcache.cpp)
float SetFloat64b4f0(float v);                               // 0x4fbca0 (texcache.cpp)
void DrawWorldTerrain(int a);                                // 0x543110 (tiles.cpp)
void Unknown4f6a20(void);                                    // 0x4f6a20 (grm.cpp)
void DrawSightView(PLACE *p, int a, int b);                  // 0x52b160 (shaders.cpp)
void DrawZoomView(PLACE *p, int a);                          // 0x52b250 (shaders.cpp)
void DrawWideView(PLACE *p, int a);                          // 0x52b320 (shaders.cpp)
void DrawCameraView(void);                                   // 0x52b0d0 (shaders.cpp)
void SetViewport3D(DWORD x, DWORD y, DWORD w, DWORD h);      // 0x4fb450 (texcache.cpp)
struct D3DXMATRIX;
void SetViewMatrix(D3DXMATRIX *m, float fov);                // 0x4fbcc0 (texcache.cpp)
void DrawTerrainZoom(int zoom);                              // 0x542800 (tiles.cpp)
void SaveGClip(void);                                        // 0x4f9d40 (gsys.cpp)
void DiscardScorchBuffers(void);                             // 0x5271d0 (scorch.cpp)
void ResetViewClip(VIEWPORT *view);                          // 0x52e250 (vshaders.cpp)
void SaveLightScales(void);                                  // 0x50c9b0 (lights.cpp)
void SetAllLights(void);                                     // 0x50d1a0 (lights.cpp)
void DisableAllLights(void);                                 // 0x50d3f0 (lights.cpp)
void EndLightFades(void);                                    // 0x50c9f0 (lights.cpp)
void LightingOff(void);                                      // 0x4fb430 (texcache.cpp)
void DrawShaderTargets(void);                                // 0x52bdb0 (shaders.cpp)
void Hook52bf20(void);                                       // 0x52bf20 (shaders.cpp: a jump to DrawShaderTargets)
void DrawShaderRect(void);                                   // 0x52b050 (shaders.cpp)
void DrawShaderPass0(void);                                  // 0x52bf30 (shaders.cpp)
void DrawShaderPass1(void);                                  // 0x52bf40 (shaders.cpp)
int GetShaderVersion(void);                                  // 0x52a900 (shaders.cpp)
extern "C++" int Unknown501fc0(void);                                    // 0x501fc0
int DrawWingmanMenu(void);                                   // 0x4cdbc0 (wingman.cpp)
void ResetZoom(void);                                        // 0x4889f0 (player.cpp)
void DrawTerrainLit(int zoom);                               // 0x5428b0 (tiles.cpp)
void SetParticleScale(float scale);                          // 0x55d3e0 (ptlfiles.cpp)
struct RCAMERA;
void DrawWorld(struct RCAMERA *cam, int a);                  // 0x5247f0 (render.cpp)
void ShowPendingRoom(void);                                  // 0x40d430 (aitask.cpp)
void DrawSightLines(void);                                   // 0x488e20 (player.cpp)
void DrawFadeLines(void);                                    // 0x50ace0 (hudmisc.cpp)
void DrawObjectNames(void);                                  // 0x521760 (render.cpp)
void DrawViewQuad(DFINT a, int b, int c, DWORD color, int mode); // 0x5240b0 (render.cpp)
void DrawSunGlare(void);                                     // 0x50f490 (models.cpp)
void DrawMapScreen(void);                                    // 0x507d00
void DrawClientText(void);                                   // 0x427010 (client.cpp)
void DrawNetCounts(void);                                    // 0x432350 (netmsg.cpp)
void DrawGameOverlays(VIEWPORT *view);                       // 0x51cc20 (scores.cpp)
void menus_Unknown4dc160(void);                              // 0x4dc160 (mnumain.cpp)
}
extern "C++" {
void Ghw_SetZ(float z);                                      // 0x5a9d50 (glib.h)
void DrawScopeRing(void);                                    // 0x52c470 (shaders.cpp)
}
extern "C" char g_Camera[];                                  // 0x715930 (render.cpp)
#define g_CamRect ((int *)(g_Camera + 0x24))                 // 0x715954: left, top, right, bottom
#define g_CamFov (*(int *)(g_Camera + 0x3c))                 // 0x71596c
#define g_CamMatrix ((D3DXMATRIX *)(g_Camera + 0xfc))        // 0x715a2c
extern "C" int g_95b9e4;                                     // 0x95b9e4 (main.cpp)
extern int g_aa82d8;                                         // 0xaa82d8 (mnupost.cpp), the weapons dialog is open
extern int g_a033bc;                                         // 0xa033bc (dbf.cpp): the draw took long
extern int g_9f2134;                                         // 0x9f2134 (links.cpp), the camera of the vehicle
extern int g_7fab10;                                         // 0x7fab10 (dlgitems.cpp)
struct SKYINFO;
extern "C++" SKYINFO g_Sky;                                  // 0xb63320 (sky.h)
#define g_b63584 (*(int *)((char *)&g_Sky + 0x264)) // 0xb63584, g_Sky.fogdist, the range of the near objects
#define g_b63444 (*(int *)((char *)&g_Sky + 0x124)) // 0xb63444, g_Sky.fades[4].cur, the clear colour of the view
#define g_b635a0 (*(int *)((char *)&g_Sky + 0x280)) // 0xb635a0, g_Sky.unknown280, the field of view
#define g_715720 (*(int *)((char *)&g_MapHeader + 0x88))     // 0x715720
#define g_7c72d0 (*(int *)((char *)&g_Clock + 0x18))         // 0x7c72d0, the time
#define g_GameFlags (*(int *)((char *)&g_Session + 0x2c))    // 0x9fb17c
// Fields of g_PlayerState (player.h) that the frame uses.
#define PS_CAMSET (*(int *)((char *)&g_PlayerState + 0x168)) // 0x96c3f8, the camera of the vehicle is set
#define PS_SHAKE (*(int *)((char *)&g_PlayerState + 0x190))  // 0x96c420, the shake of the view
#define PS_FLASH (*(int *)((char *)&g_PlayerState + 0x194))  // 0x96c424
#define PS_FADE (*(int *)((char *)&g_PlayerState + 0x198))   // 0x96c428
// The fields of g_Viewport.
#define VIEWPORTF(i) (((int *)&g_Viewport)[i])               // 0x9f72c0 + 4 * i

// 0x4b7110: draws one frame of the game: the camera (the vehicle camera,
// the shake, the sway and the zoom of the weapon), the world or the
// cinema, the views of the weapon, the flashes of the view, the HUD, the
// overlays and the menus; then ends the scene and presents it.
// near: written from the Ghidra draft; the registers.
void DrawGameFrame(void)
{
    int cinema;
    int terrain;
    int lit;
    int zoom;
    int sway;
    int mode1;
    int mode2;
    int t;
    OBJECT *veh;
    char *text;
    char **entry;
    CAMERA cam;

    if (Ghw_TestDevice())
        return;
    mode1 = 0;
    if (!g_PlayerState.player)
        return;
    if (g_7fab10)
        return;
    cinema = Hook467ac0();
    terrain = !(g_9f371c & 2);
    lit = !(g_9f371c & 4);
    if (g_715720 & 0x10)
        g_9f371c |= 2;
    if (g_PlayerState.player->flags & 0x10) {
        if (g_PlayerState.player->flags & 4)
            SetVehicleCamera(g_PlayerState.player, 1);
    } else if ((g_PlayerState.player->flags & 4) || g_9f3710) {
        if (g_Multiplayer || g_GameStats.winner == 2) {
            if (g_CamTarget != g_PlayerState.player || g_CamMode != 1)
                SetVehicleCamera(g_PlayerState.player, 1);
            g_CamAngle = g_7c72d0 << 21;
            PS_CAMSET = 1;
        }
    } else if (PS_CAMSET) {
        SetVehicleCamera(g_PlayerState.player, g_9f2134);
        PS_CAMSET = 0;
    } else if (g_Multiplayer && (g_GameFlags & 0x40)
               && (g_CamTarget != g_PlayerState.player || g_CamMode))
        SetVehicleCamera(g_PlayerState.player, 0);
    mode2 = 0;
    if (IsThirdPerson()) {
        if (WeaponMode1())
            mode1 = 1;
        if (WeaponMode2())
            mode2 = 1;
    }
    zoom = 0;
    if (g_CamTarget == g_PlayerState.player && !g_CamMode && !mode1 && !mode2
        && !g_PlayerState.unknown220)
        zoom = 1;
    ScriptSpeechUpdate();
    ApplySkyFog();
    UpdateCamera();
    cam.pos[0] = g_CamPlace.pos.x;
    cam.pos[1] = g_CamPlace.pos.y;
    cam.pos[2] = g_CamPlace.pos.z;
    cam.yaw = g_CamPlace.angle.x;
    cam.pitch = g_CamPlace.angle.y;
    cam.roll = g_CamPlace.angle.z;
    cam.width = VIEWPORTF(0);
    cam.height = VIEWPORTF(1);
    cam.left = VIEWPORTF(2);
    cam.top = VIEWPORTF(3);
    cam.right = VIEWPORTF(4);
    cam.bottom = VIEWPORTF(5);
    if (PS_SHAKE) {
        t = PS_SHAKE >> 2;
        cam.pos[0] += (int)(sin(PS_SHAKE * 0.6666667f) * t);
        cam.pos[1] += (int)(cos(PS_SHAKE * 0.5f) * t);
        cam.pos[2] += (int)(sin(PS_SHAKE * 0.35714287f) * t);
    }
    sway = (unsigned char)g_PlayerState.unknown220;
    if (sway) {
        if (!g_9fb418) {
            g_9fb418 = 1;
            NewSway();
        }
        cam.yaw += g_PlayerState.swayx;
        cam.pitch += g_PlayerState.swayy;
        cam.fov = 0x140000;
    } else {
        veh = (OBJECT *)OBJFIELD(g_PlayerState.player, 0xdc);
        if (mode2)
            cam.fov = (int)(g_b635a0 * 0.8f);
        else if (mode1) {
            t = ClampZoom();
            cam.fov = (int)(1.0f / t * g_b635a0);
            if (veh)
                cam.pitch -= veh->pos.x;
        } else
#ifdef DFSRC_MODERN
            cam.fov = display_PlayerFov(g_b635a0);  /* the setting fov */
#else
            cam.fov = g_b635a0;
#endif
        g_9fb418 = 0;
    }
    t = (g_b63584 >> 16) + 1;
    SetFloat64b4ec((float)t);
    SetFloat64b4f0(0.2f);
    if (!cinema) {
        DrawWorldTerrain(terrain);
        Unknown4f6a20();
    }
    Unknown5382e0();
    if (g_PlayerState.unknown22c && !g_CamMode) {
        if (sway)
            DrawSightView((PLACE *)cam.pos, g_PlayerState.unknown22c != g_9f52b8, 0);
        else if (mode1)
            DrawZoomView((PLACE *)cam.pos, g_PlayerState.unknown22c != g_9f52b8);
        else if (mode2)
            DrawWideView((PLACE *)cam.pos, g_PlayerState.unknown22c != g_9f52b8);
        else
            DrawSightView((PLACE *)cam.pos, g_PlayerState.unknown22c != g_9f52b8, 1);
    } else if (mode1)
        DrawCameraView();
    g_9f52b8 = g_PlayerState.unknown22c;
    SetCamera(g_Camera, &cam);
    SetViewport3D(g_CamRect[0], g_CamRect[1], g_CamRect[2] - g_CamRect[0] + 1,
                  g_CamRect[3] - g_CamRect[1] + 1);
    SetViewMatrix(g_CamMatrix, g_CamFov * (1.0f / 65536.0f));
    if (cinema) {
        Hook467a90();
        if (Ghw_BeginScene())
            return;
        Hook467aa0();
    } else {
        if (terrain)
            DrawTerrainZoom(mode1);
        if (Ghw_BeginScene())
            return;
        ResetBlendMode();
        Unknown5382e0();
        DiscardScorchBuffers();
        ResetViewClip(&g_Viewport);
        SaveLightScales();
        SetAllLights();
        DisableAllLights();
        if (g_PlayerState.unknown22c && !g_CamMode) {
            Ghw_SetClearColor(GCOLOR(0));
            Ghw_SetClearZ(0.99996948f);
            Ghw_Clear(0, 3);
            LightingOff();
            if (g_PlayerState.unknown220) {
                DrawShaderTargets();
                DrawShaderRect();
            } else if (mode1)
                DrawShaderPass1();
            else if (mode2)
                Hook52bf20();
            else
                DrawShaderTargets();
            if (!g_ShowHelp) {
                Unknown501fc0();
                DrawWingmanMenu();
            }
            goto flashes;
        }
        if (mode1 && !g_PlayerState.unknown220 && !GetShaderVersion()) {
            DrawShaderPass0();
            if (!g_ShowHelp)
                Unknown501fc0();
            goto flashes;
        }
        Ghw_SetClearColor(GCOLOR(g_b63444));
        Ghw_SetClearZ(0.99996948f);
        Ghw_Clear(0, 3);
        if (g_Unknown9f36c0 != 2) {
            if (lit)
                DrawLodView(1);
            if (zoom)
                ResetZoom();
            if (terrain)
                DrawTerrainLit(mode1 || sway ? 1 : 0);
            SetViewport3D(g_CamRect[0], g_CamRect[1], g_CamRect[2] - g_CamRect[0] + 1,
                          g_CamRect[3] - g_CamRect[1] + 1);
            SetViewMatrix(g_CamMatrix, g_CamFov * (1.0f / 65536.0f));
            t = 0x10000 >> (2 - g_Unknown9f20c8);
            SetParticleScale(t * (1.0f / 65536.0f));
            DrawWorld((RCAMERA *)g_Camera, 0);
            ShowPendingRoom();
            LightingOff();
            if (g_PlayerState.unknown220)
                DrawShaderRect();
            else if (mode2)
                DrawSightLines();
            else if (mode1)
                DrawScopeRing();
            if (g_Multiplayer && (DrawFadeLines(), g_Multiplayer)
                && (g_PlayerState.player->flags & 4))
                DrawRespawnOverlay();
            else if (!g_CamMode && !(g_PlayerState.player->flags & 4)) {
                if (g_ShowHelp)
                    goto debug;
                Unknown501fc0();
            }
            if (!g_ShowHelp)
                DrawWingmanMenu();
        debug:
            if (g_DebugFlags & 0x1000)
                Unknown5382e0();
            else if (g_DebugFlags & 0x2000)
                Unknown5382e0();
            else if (g_DebugFlags & 0x4000)
                Unknown5382e0();
            else if (g_DebugFlags & 0x8000)
                Unknown5382e0();
            if (g_DebugFlags & 0x200000)
                Unknown5382e0();
            DrawObjectNames();
        flashes:
            Unknown5382e0();
            if (PS_FADE)
                DrawViewQuad((DFINT)&g_Viewport, g_9f36dc, g_9f36e0, PS_FADE * 0x1000000 + 0xffffff, 2);
            if (PS_FLASH && g_CamMode != 3)
                DrawViewQuad((DFINT)&g_Viewport, g_9f36dc, g_9f36e0, -1 - (PS_FLASH >> 1) * 0x101, 0);
            if (g_PlayerState.unknown19c)
                DrawViewQuad((DFINT)&g_Viewport, g_9f36dc, g_9f36e0,
                             -1 - (g_PlayerState.unknown19c >> 1) * 0x10100, 0);
            DrawSunGlare();
        }
        if (g_Unknown9f36c0) {
            if (g_PlayerState.player->flags & 4) {
                if (++g_Unknown9f36c0 > 2)
                    g_Unknown9f36c0 = 0;
            } else {
                LightingOff();
                DrawMapScreen();
            }
        }
    }
    if (g_95b9e4 && (g_ShotFlags & 2))
        Screenshot();
    if (g_9f2194)
        DrawClientText();
    DrawNetCounts();
    ((CNetIcon *)&g_NetTimer)->Draw();
    Ghw_SelectMaterial(Ghw_GetMaterial(1), 0x300000);
    Ghw_SetColor(GCOLOR(0));
    Ghw_SetZ(0.9f);
    Ghw_MoveToXY(0, 0);
    Ghw_LineToXY(VIEWPORTF(0) - 1, 0);
    Ghw_LineToXY(VIEWPORTF(0) - 1, VIEWPORTF(1) - 1);
    Ghw_LineToXY(0, VIEWPORTF(1) - 1);
    Ghw_LineToXY(0, 0);
    SaveGClip();
    Hook467ab0();
    EndLightFades();
    DrawGameOverlays(&g_Viewport);
    if (menus_Loaded()) {
        if (g_aa82d8) {
            DrawTextBox(&g_Viewport, 0x100, 0x40, 0x300, 0x2c0,
                        MenuText("Overlays", "STROVER_WNDTITLE_LOADOUT"), 0xff);
            if (g_Multiplayer)
                DrawRespawnMenu();
        }
        menus_Unknown4dc160();
    }
    Ghw_EndScene();
    Ghw_Present();
#ifdef DFSRC_NOASM
    ;
#else
    __asm emms
#endif
    g_9fb41c = 0;
    if (g_ViewStarted)
        g_a033bc = 1;
    g_ViewStarted = 0;
}

// 0x4b7a90: the overlay of a dead player: the timers (penalty, respawn
// point, medic) and the key that calls a medic; in a game without lives
// the respawn text, else the map zooms out from the player to the area of
// the marks, with the respawn text of the side.
// near: written from the Ghidra draft, not compared in detail.
void DrawRespawnOverlay(void)
{
    int n;
    char *text;
    int x0, y0, x1, y1;
    int hw, hh, cx, cy;
    float t, c, s;
    float x, y, w, h;
    VECTOR a, b;
    VECTOR p;
    char key[0x100];
    char buf[0x100];

    if (g_9f3710)
        return;
    DrawTextBox(&g_Viewport, 0x334, 0x60, 0x3fc, 0x2d0, 0, 0xff);
    n = GetState2();
    if (n) {
        sprintf(buf, "%i", n);
        DrawViewText(&g_Viewport, 0x398, 0xa0, 0, MenuText("Overlays", "STROVER_PENALTYTIMER"), &g_GameFonts[1], 0xffffff, 2);
        DrawViewText(&g_Viewport, 0x398, 0xb4, 0, buf, &g_GameFonts[3], 0xffffff, 2);
    }
    n = GetState1();
    if (n) {
        sprintf(buf, "%i", n);
        DrawViewText(&g_Viewport, 0x398, 0x104, 0, MenuText("Overlays", "STROVER_PSPRESPAWN"), &g_GameFonts[1], 0xffffff, 2);
        DrawViewText(&g_Viewport, 0x398, 0x118, 0, buf, &g_GameFonts[3], 0xffffff, 2);
    }
    n = GetState3();
    if (n && !OBJFIELD(g_PlayerState.player, 0x248)) {
        sprintf(buf, "%i", n);
        DrawViewText(&g_Viewport, 0x398, 0x168, 0, MenuText("Overlays", "STROVER_MEDICTIMER"), &g_GameFonts[1], 0xffffff, 2);
        DrawViewText(&g_Viewport, 0x398, 0x17c, 0, buf, &g_GameFonts[3], 0xffffff, 2);
        if (!KEYCMD_KEYS(216)[0] && !KEYCMD_KEYS(216)[1])
            DrawViewText(&g_Viewport, 0x398, 0x1cc, 0, MenuText("Overlays", "STROVER_CALLMEDIC_NOKEY"), &g_GameFonts[1], 0xffffff, 2);
        else {
            KeyCmdName(&g_KeyCmdDefs[216 * 100], key);
            sprintf(buf, MenuText("Overlays", "STROVER_CALLMEDIC"), key);
            DrawViewText(&g_Viewport, 0x398, 0x1cc, 0, buf, &g_GameFonts[1], 0xffffff, 2);
        }
    }
    if ((!g_GameType || g_GameType == 4 || g_GameType == 9) && !HaveMarks()) {
        DrawTextBox(&g_Viewport, 0xfc, 0x280, 0x304, 0x2c6, 0, 0xff);
        DrawViewText(&g_Viewport, 0x200, 0x294, 0, MenuText("Overlays", "STROVER_RESPAWN"), &g_GameFonts[3], 0xff00, 2);
        return;
    }
    if (g_Frame - g_PlayerState.deathtime < 0x3c)
        return;
    DrawTextBox(&g_Viewport, 0xd4, 0x60, 0x32c, 0x2e4, 0, 0xff);
    GetCameraPos(&a, &b);
    x0 = a.x;
    y0 = a.y;
    x1 = b.x;
    y1 = b.y;
    if (x0 > g_PlayerState.player->pos.x - 0x140000)
        x0 = g_PlayerState.player->pos.x - 0x140000;
    if (y0 > g_PlayerState.player->pos.y - 0x140000)
        y0 = g_PlayerState.player->pos.y - 0x140000;
    if (x1 < g_PlayerState.player->pos.x + 0x140000)
        x1 = g_PlayerState.player->pos.x + 0x140000;
    if (y1 < g_PlayerState.player->pos.y + 0x140000)
        y1 = g_PlayerState.player->pos.y + 0x140000;
    hw = (x1 - x0) >> 1;
    hh = (y1 - y0) >> 1;
    p = g_PlayerState.player->pos;
    cy = (y1 + y0) >> 1;
    cx = (x1 + x0) >> 1;
    t = ((float)(g_Frame - g_PlayerState.deathtime) - 60.0f) * (1.0f / 60.0f);
    if (t < 0.0f)
        t = 0.0f;
    else if (t > 1.0f)
        t = 1.0f;
    c = (float)cos(t * 1.570795f);
    s = (t * t + t) * 0.5f;
    x = cx * (1.0f - c) + p.x * c;
    w = hw * s;
    y = cy * (1.0f - c) + p.y * c;
    h = hh * s;
    Unknown508ae0((int)(x - w - 1048576.0f), (int)(y - h - 1048576.0f), (int)(w + x + 1048576.0f), (int)(h + y + 1048576.0f));
    DrawViewText(&g_Viewport, 0x200, 0x278, 0, MenuText("Overlays", "STROVER_RESPAWN"), &g_GameFonts[3], 0xffffff, 2);
    if (!HaveMarks())
        return;
    if (g_PlayerState.player->side == 1)
        text = MenuText("Overlays", "STROVER_RESPAWNBLUE");
    else if (g_PlayerState.player->side == 2)
        text = MenuText("Overlays", "STROVER_RESPAWNRED");
    else
        return;
    DrawViewText(&g_Viewport, 0x200, 0x2a0, 0, text, &g_GameFonts[3], 0xffffff, 2);
}

// 0x4b8180: draws a bar of percent (a black, grey and black frame, then
// the bar: green to 90, yellow to 100, red to 150, then blinking); mark:
// the width of 100% and a grey line there, or 0.
void DrawBar(int x, int y, int w, int h, int mark, int percent, int color)
{
    int origin[4];
    int rect[4];
    int end;
    int c;

    if (percent < 0)
        percent = 0;
    Ghw_GetViewport((RECT *)origin);
    rect[0] = origin[0] + x;
    rect[1] = origin[1] + y;
    rect[2] = rect[0] + w + 6;
    rect[3] = rect[1] + h + 6;
    Ghw_SetClearColor(GCOLOR(0));
    Ghw_Clear((RECT *)rect, 1);
    rect[0]++;
    rect[1]++;
    rect[2]--;
    rect[3]--;
    Ghw_SetClearColor(GCOLOR(0xc0c0c0));
    Ghw_Clear((RECT *)rect, 1);
    rect[0]++;
    rect[1]++;
    rect[2]--;
    rect[3]--;
    Ghw_SetClearColor(GCOLOR(0));
    Ghw_Clear((RECT *)rect, 1);
    if (mark)
        end = mark * percent / 100 + rect[0] + 2;
    else
        end = (rect[2] - rect[0]) * percent / 100 + rect[0] + 2;
    if (end < rect[2])
        rect[2] = end;
    Ghw_Clear((RECT *)rect, 1);
    if (mark) {
        Ghw_SetColor(GCOLOR(0xa0a0a0));
        Ghw_MoveToXY(rect[0] + mark + 1, rect[1]);
        Ghw_LineToXY(rect[0] + mark + 1, rect[3]);
    }
    rect[0]++;
    rect[1]++;
    rect[2]--;
    rect[3]--;
    if (percent <= 90)
        c = 0xff00;
    else if (percent <= 100)
        c = 0xe0e000;
    else if (percent <= 150)
        c = 0xff0000;
    else
        c = (GetTickCount() & 0x100) ? 0xff4040 : 0xa02020;
    if (color)
        c = color;
    Ghw_SetClearColor(GCOLOR(c));
    Ghw_Clear((RECT *)rect, 1);
}

// 0x4b8350
void SetUnknown63fc38(int value)
{
    g_Unknown63fc38 = value;
}

// Saves the screen in the TGA file name.
inline void SnapTGA(char *name)
{
    int rect[4];
    unsigned short w;
    unsigned short h;
    int size;
    void *buffer;

    Ghw_GetViewport((RECT *)rect);
    w = (unsigned short)(rect[2] - rect[0]);
    h = (unsigned short)(rect[3] - rect[1]);
    size = w * h;
    buffer = fmem_AllocNamed(size * 4, 0x20, 0, "Snap Buffer for TGA ss");
    if (buffer) {
        Ghw_Snapshot(0, (DWORD *)buffer, size, 1);
        SaveTGA(name, buffer, w, h);
        fmem_Free(buffer);
    }
}

// 0x4b8360: saves a screenshot: SS<n>.tga (or <dir>SS<n>.tga, numbered
// from g_ShotNumber) or SS<n>.pcx, in the first free number.
void Screenshot(void)
{
    char name[128];
    int i;

    if (g_ShotFlags & 2) {
        if (!g_ShotDir[0]) {
            for (i = 0; i < 99999; i++) {
                sprintf(name, "SS%0.5d.tga", i);
                if (!file_Exists(name))
                    break;
            }
            if (i < 99999) {
                SnapTGA(name);
            }
        } else if (g_ShotNumber != 99999) {
            sprintf(name, "%sSS%0.5d.tga", g_ShotDir, g_ShotNumber);
            SnapTGA(name);
            g_ShotNumber++;
        }
    } else {
        for (i = 0; i < 99999; i++) {
            sprintf(name, "SS%0.5d.pcx", i);
            if (!file_Exists(name))
                break;
        }
        if (i < 99999)
            SavePCXShot(name);
    }
}

// The header of a PCX file (0x80 bytes with its palette and filler).
#pragma pack(push, 1)
struct PCXHEADER {
    char manufacturer;                          // +0x00: 10
    char version;                               // +0x01: 5
    char encoding;                              // +0x02: 1, run lengths
    char bits;                                  // +0x03: 8
    short xmin, ymin, xmax, ymax;               // +0x04
    short hdpi, vdpi;                           // +0x0c
    char palette[48];                           // +0x10: not used (the function writes its own)
    char reserved;                              // +0x40
    char planes;                                // +0x41: 3 (red, green, blue)
    short bpl;                                  // +0x42: the bytes of a line of a plane
    short paltype;                              // +0x44
};
#pragma pack(pop)

// 0x4b8550: saves the screen to name (as .pcx): 24 bits in three planes,
// with run lengths.
// near: 926 of 956 bytes. Wave 6: the header is ONE structure of 0x46
// bytes with its own palette field (retail: at -0x70, the fields at
// -0x30..-0x2c are reserved, planes, bpl, paltype), the counter of the
// grey palette is an int, and ymax is set after ymin. What is left: (1)
// the frame is 0x1e8, retail's is 0x1ec (retail has one more dword
// between the scalars and hdr: r is at -0x80, hdr at -0x70; ours -0x7c
// and -0x6c); (2) from 0x4b86a7 the sequence of the fwrite calls is not
// compared yet (retail has more instructions there: the diff shows
// pushes and calls that ours does not have near 0x4b86cb), and the
// loops of the planes after it.
void SavePCXShot(char *name)
{
    char path[256];
    char filler[0x3a];
    char palette[48];
    RECT r;
    PCXHEADER hdr;
    FILE *f;
    unsigned char *pixels;
    unsigned char *line;
    unsigned char *src;
    unsigned char c;
    unsigned char b;
    char run;
    int v;
    int w, h, bpl, size, n, i, x, y;

    strcpy(path, name);
    SetExtension(path, "pcx");
    f = fopen(path, "wb");
    if (!f)
        return;
    Ghw_GetViewport(&r);
    w = r.right - r.left;
    h = r.bottom - r.top;
    bpl = w;
    if (w & 1)
        bpl = w + 1;
    size = h * w;
    pixels = (unsigned char *)fmem_AllocNamed(size * 4, 0x10, 0, "Snap Buffer for PCX ss");
    if (!pixels) {
        fclose(f);
        return;
    }
    Ghw_Snapshot(0, (DWORD *)pixels, size, 1);
    hdr.xmax = w - 1;
    hdr.hdpi = 75;
    hdr.vdpi = 75;
    hdr.bpl = bpl;
    hdr.manufacturer = 10;
    hdr.version = 5;
    hdr.encoding = 1;
    hdr.bits = 8;
    hdr.xmin = 0;
    hdr.ymin = 0;
    hdr.ymax = h - 1;
    hdr.reserved = 0;
    hdr.planes = 3;
    hdr.paltype = 1;
    v = 16;
    for (i = 0; i < 48; i += 3) {
        v--;
        palette[i] = v;
        palette[i + 1] = v;
        palette[i + 2] = v;
    }
    memset(filler, 0, sizeof(filler));
    fwrite(&hdr.manufacturer, 1, 1, f);
    fwrite(&hdr.version, 1, 1, f);
    fwrite(&hdr.encoding, 1, 1, f);
    fwrite(&hdr.bits, 1, 1, f);
    fwrite(&hdr.xmin, 2, 1, f);
    fwrite(&hdr.ymin, 2, 1, f);
    fwrite(&hdr.xmax, 2, 1, f);
    fwrite(&hdr.ymax, 2, 1, f);
    fwrite(&hdr.hdpi, 2, 1, f);
    fwrite(&hdr.vdpi, 2, 1, f);
    fwrite(palette, 48, 1, f);
    fwrite(&hdr.reserved, 1, 1, f);
    fwrite(&hdr.planes, 1, 1, f);
    fwrite(&hdr.bpl, 2, 1, f);
    fwrite(&hdr.paltype, 2, 1, f);
    fwrite(filler, sizeof(filler), 1, f);
    line = (unsigned char *)fmem_TempAlloc(0x2000);
    if (!line) {
        fmem_Free(pixels);
        fclose(f);
        return;
    }
    src = pixels;
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            line[x] = src[x * 4 + 2];
            line[w + x] = src[x * 4 + 1];
            line[w * 2 + x] = src[x * 4];
        }
        n = bpl * 3;
        for (i = 0; i < n; i += run) {
            c = line[i];
            for (run = 1; run < 63; run++)
                if (line[run + i] != c)
                    break;
            if (run + i > n)
                run = bpl * 3 - i;
            if (run == 1) {
                if ((c & 0xc0) == 0xc0) {
                    b = 0xc1;
                    fwrite(&b, 1, 1, f);
                }
            } else {
                b = run | 0xc0;
                fwrite(&b, 1, 1, f);
            }
            fwrite(&c, 1, 1, f);
        }
        src += w * 4;
    }
    fmem_TempFree(line);
    fmem_Free(pixels);
    fclose(f);
}

// The header of a TGA file (18 bytes).
#pragma pack(push, 1)
struct TGAHEADER {
    unsigned char idlen;                        // +0x00
    unsigned char cmaptype;                     // +0x01
    unsigned char type;                         // +0x02: 10, true colour with run lengths
    short cmapstart;                            // +0x03
    short cmaplen;                              // +0x05
    unsigned char cmapbits;                     // +0x07
    short xorg, yorg;                           // +0x08
    short width, height;                        // +0x0c
    unsigned char bits;                         // +0x10: 24
    unsigned char desc;                         // +0x11
};
#pragma pack(pop)

// 0x4b8910: saves pixels (w x h, 32 bits, from the top) to name (as .tga):
// 24 bits from the bottom, in packets of run lengths (at most 128 pixels).
// A packet can continue on the next line (up).
void SaveTGA(char *name, void *pixels, int w, int h)
{
    char path[256];
    unsigned char raw[128 * 3];
    TGAHEADER hdr;
    DWORD *p;
    DWORD c;
    unsigned char count;
    FILE *f;
    int x, y, k;

    strcpy(path, name);
    SetExtension(path, "tga");
    f = fopen(path, "wb");
    if (!f)
        return;
    hdr.idlen = 0;
    hdr.cmaptype = 0;
    hdr.cmapstart = 0;
    hdr.cmaplen = 0;
    hdr.cmapbits = 0;
    hdr.xorg = 0;
    hdr.yorg = 0;
    hdr.desc = 0;
    hdr.type = 10;
    hdr.width = w;
    hdr.height = h;
    hdr.bits = 24;
    fwrite(&hdr, sizeof(hdr), 1, f);
    for (y = h - 1; y >= 0; y--) {
        p = (DWORD *)pixels + y * w;
        for (x = 0; x < w; x++, p++) {
            count = 0;
            c = *p & 0xffffff;
            if (c == (p[1] & 0xffffff)) {
                while (1) {
                    if (count >= 127)
                        break;
                    count++;
                    x++;
                    p++;
                    if (x == w) {
                        x = 0;
                        y--;
                        p = (DWORD *)pixels + y * w;
                    }
                    if (c != (p[1] & 0xffffff))
                        break;
                }
                if (count) {
                    c = c << 8 | count | 0x80;
                    fwrite(&c, 4, 1, f);
                    continue;
                }
            }
            raw[1] = (unsigned char)(c >> 8);
            raw[2] = (unsigned char)(c >> 16);
            raw[0] = (unsigned char)c;
            if (c != (p[1] & 0xffffff)) {
                while (1) {
                    if (!((p[2] ^ p[1]) & 0xffffff) || count >= 127)
                        break;
                    count++;
                    x++;
                    p++;
                    if (x == w) {
                        x = 0;
                        y--;
                        p = (DWORD *)pixels + y * w;
                    }
                    c = *p & 0xffffff;
                    k = count * 3;
                    raw[k] = (unsigned char)c;
                    raw[k + 1] = (unsigned char)(c >> 8);
                    raw[k + 2] = (unsigned char)(c >> 16);
                    if (c == (p[1] & 0xffffff))
                        break;
                }
            }
            fwrite(&count, 1, 1, f);
            fwrite(raw, count + 1, 3, f);
        }
    }
    fclose(f);
}

// 0x4b8ba0: draws the loading screen: the picture, the bar of the
// percent (it moves to value + 10 by one each draw) and, with
// g_LoadDigits, the percent in segment digits. Not more than one draw
// in g_LoadInterval ms for the same value.
void DrawLoadScreen(int value)
{
    int x, y;
    int i;
    unsigned int digit;
    int seg;
    int rect[4];
    int bx, bw, by, bh;
    int sw, sh;

    if (GetTickCount() - g_LoadTick < g_LoadInterval) {
        if (g_LoadProgress == value && g_LoadShown >= (unsigned int)value)
            return;
    } else if (++g_LoadFrame > 7)
        g_LoadFrame = 0;
    g_LoadTick = GetTickCount();
    g_LoadProgress = value;
    if (g_LoadShown < (unsigned int)value + 10 && g_LoadShown < 100)
        g_LoadShown++;
    Ghw_BeginScene();
#ifdef DFSRC_MODERN
    Ghw_SetClearColor(GCOLOR(0));   /* the bars at the sides: black */
#endif
    Ghw_Clear(0, 3);
#ifdef DFSRC_MODERN
    display_Load43(1);  /* 4:3 in the centre, as the menus (display.cpp) */
#endif
    if (g_Unknown9fb148) {
        rect[0] = 0;
        rect[1] = 0;
        rect[2] = g_ScreenW;
        rect[3] = g_ScreenH;
#ifdef DFSRC_MODERN
        display_LoadRect(rect, g_ScreenW, g_ScreenH);
#endif
        GImage_Draw((GImage *)g_Unknown9fb148, rect, g_LoadColor);
    }
    by = 0x11e;
    bh = 0xf;
    bx = 0x170;
    bw = 0x2dc;
    ViewPoint(&g_Viewport, &bx, &bw);
    ViewPoint(&g_Viewport, &by, &bh);
    DrawBar(bx, bw, by, bh, 0, g_LoadShown, 0xffff5a00);
    if (g_LoadDigits) {
        sw = 6;
        sh = 12;
        ViewPoint(&g_Viewport, &sw, &sh);
        x = by / 2 - sh + bx;
        y = bh / 2 - sw + bw + 2;
        Ghw_SetColor(GCOLOR(0xffffffff));
        Ghw_SelectMaterial(Ghw_GetMaterial(1), 0x300000);
        for (i = 0; i < 3; i++) {
            // the segments: 1 top, 2 top right, 4 bottom right, 8 bottom,
            // 0x10 bottom left, 0x20 top left, 0x40 middle
            seg = 0;
            if (i == 0)
                digit = (unsigned int)g_LoadProgress / 100 % 10;
            else if (i == 1)
                digit = (unsigned int)g_LoadProgress / 10 % 10;
            else
                digit = (unsigned int)g_LoadProgress % 10;
            switch (digit) {
            case 0: seg = 0x3f; break;
            case 1: seg = 0x06; break;
            case 2: seg = 0x5b; break;
            case 3: seg = 0x4f; break;
            case 4: seg = 0x66; break;
            case 5: seg = 0x6d; break;
            case 6: seg = 0x7d; break;
            case 7: seg = 0x07; break;
            case 8: seg = 0x7f; break;
            case 9: seg = 0x6f; break;
            }
            if (i || digit) {
                if (seg & 0x01)
                    Ghw_LineXY(x + 1, y, x + sw, y);
                if (seg & 0x02)
                    Ghw_LineXY(x + sw, y + 1, x + sw, y + sw);
                if (seg & 0x04)
                    Ghw_LineXY(x + sw, y + sw + 1, x + sw, y + sh);
                if (seg & 0x08)
                    Ghw_LineXY(x + 1, y + sh, x + sw, y + sh);
                if (seg & 0x10)
                    Ghw_LineXY(x, y + sw + 1, x, y + sh);
                if (seg & 0x20)
                    Ghw_LineXY(x, y + 1, x, y + sw);
                if (seg & 0x40)
                    Ghw_LineXY(x + 1, y + sw, x + sw, y + sw);
            }
            x += sw + 2;
        }
    }
#ifdef DFSRC_MODERN
    display_Load43(0);
#endif
    Ghw_EndScene();
    Ghw_Present();
    sys_Pump();
}

// 0x4b8f10: shows the progress of the load.
void LoadProgress(int value)
{
    sys_Pump();
    if (!Ghw_TestDevice())
        DrawLoadScreen(value);
}

// 0x4b8f30
void LoadProgressNow(void)
{
    LoadProgress(g_LoadProgress);
}

// 0x4b8f50: adds a line to the texts of the loading screen and shows the
// progress.
void LoadMessage(char *text, int line, int value)
{
    if (g_Unknown9fb148) {
        if (*text) {
            sprintf(g_LoadText[g_LoadLines], text);
            g_LoadLine[g_LoadLines] = line;
            g_LoadLines++;
        }
        LoadProgress(value);
    }
}

// 0x4b8fb0
void Unknown4b8fb0(void)
{
    g_Unknown7c7270 = 0;
    g_Unknown7c7250 = 0;
    g_Unknown7c7254 = 0;
    g_Unknown7c724c = 0;
    g_Unknown9ed5e8 = 1;
    g_Unknown7c7274 = 0;
    g_Unknown9ed5dc = 0;
    ServerInit();
    if (g_IsHost)
        ServerStatusStart();
}

// Copies src (or "") into dst of size bytes; returns the address after
// the end of the string, or dst when size is 0.
inline char *PackString(char *dst, char *src, int size)
{
    if (size > 0) {
        if (src)
            StrCopy(dst, src, size);
        else
            *dst = 0;
        dst += strlen(dst) + 1;
    }
    return dst;
}

// The size is the difference of two pointers (end - buffer), and each
// length is p - buffer: VC6 folds these too late to remove the test of
// the size in PackString, as in retail.
// 0x4b9000: writes the description of the server to a data block
// (SERVERNAME, MISSIONNAME, GAMETYPE, CUSTOMTEXT).
void WriteServerInfo(DATABLOCK *block)
{
    char buffer[1024];
    char *p;
    char *end;

    end = buffer + sizeof(buffer);
    p = PackString(buffer, g_SessionName, end - buffer);
    block->WriteText("SERVERNAME");
    block->WriteInt(p - buffer);
    block->Write(buffer, p - buffer);
    if (g_GameType == 2)
        p = PackString(buffer, g_Unknown9f1fe8, end - buffer);
    else
        p = PackString(buffer, g_MissionFile, end - buffer);
    block->WriteText("MISSIONNAME");
    block->WriteInt(p - buffer);
    block->Write(buffer, p - buffer);
    *(int *)buffer = g_GameType;
    p = buffer + sizeof(int);
    block->WriteText("GAMETYPE");
    block->WriteInt(p - buffer);
    block->Write(buffer, p - buffer);
    p = PackString(buffer, g_CustomText, end - buffer);
    block->WriteText("CUSTOMTEXT");
    block->WriteInt(p - buffer);
    block->Write(buffer, p - buffer);
}

// 0x4b91d0: reads the description of the server from a data block.
void ReadServerInfo(DATABLOCK *block)
{
    char tag[512];
    char *p;
    char *end;
    char *next;
    int size;

    g_ServerName[0] = 0;
    g_ServerMission[0] = 0;
    g_ServerGameType = 0;
    g_ServerText[0] = 0;
    if (!block || !block->Data())
        return;
    p = block->Data();
    end = p + block->Length();
    while (p < end) {
        StrCopy(tag, p, sizeof(tag));
        p += strlen(p) + 1;
        size = *(int *)p;
        p += 4;
        next = p + size;
        if (SameWord(tag, "SERVERNAME"))
            StrCopy(g_ServerName, p, 32);
        else if (SameWord(tag, "MISSIONNAME"))
            StrCopy(g_ServerMission, p, 64);
        else if (SameWord(tag, "GAMETYPE")) {
            g_ServerGameType = *(int *)p;
            if (g_ServerGameType < 0)
                g_ServerGameType = 0;
            else if (g_ServerGameType > 8)
                g_ServerGameType = 8;
        } else if (SameWord(tag, "CUSTOMTEXT"))
            StrCopy(g_ServerText, p, 512);
        p = next;
    }
}

// 0x4b9330: gets the description of the server: on a server from its
// own data, on a client from the answer of the server.
void GetServerInfo(void)
{
    int time;
    char *data;
    int n;

    g_ServerInfo.Truncate(0);
    if (g_IsHost) {
        data = g_ServerData.Data();
        n = g_ServerData.Length();
        if (data && n > 0)
            g_ServerInfo.Write(data, n);
        ReadServerInfo(&g_ServerInfo);
        return;
    }
    g_Unknown71e4b8 = BuildUnknown423580(g_Unknown71e0b8, 0x400, 0);
    NetSend(0x33, 1, -1, g_Unknown71e0b8, g_Unknown71e4b8);
    g_Unknown71e4bc = 0;
    time = GetTickCount();
    ClientNetFrame();
    while (!g_Unknown71e4bc) {
        int c;

        if (g_Abort)
            break;
        sys_Pump();
        c = key_Any();
        if (c && (char)c == 27) {
            g_Abort = 1;
            break;
        }
        Unknown423f90();
        if (g_SessionLost)
            break;
        if ((int)GetTickCount() - time > 50) {
            time = GetTickCount();
            ClientNetFrame();
        }
    }
    if (g_Unknown71e4bc)
        ReadServerInfo(&g_ServerInfo);
    else
        ReadServerInfo(0);
}

// 0x4bc720: shows or hides the map.
void ToggleMap(void)
{
    g_ShowMap = !g_ShowMap;
    if (g_ShowMap) {
        if (!(g_PlayerState.player->flags & 0x1000000) && !GetState4())
            SetCmapPage(0);
        else
            SetCmapPage(4);
        PlayMenuSound(g_Unknowna02210);
    } else
        PlayMenuSound(g_Unknowna0220c);
    mouse_Read();
}

// 0x4bc790
void Unknown4bc790(void)
{
    if (++g_Unknown9f36c0 > 2)
        g_Unknown9f36c0 = 0;
}

#define FIELD(p, offset, type) (*(type *)((char *)(p) + (offset)))

unsigned int g_GlassCount;                                   // 0x9fb3f0
char g_GlassStates[0x4000];                                  // 0x9edf24

// The functions and globals that StartMission uses.
struct MAPHEADER;
struct SNDBANK;
struct SNDSET;
struct GImage;
extern "C" {
int ResetAINodes(void);                                      // 0x4066d0 (ainode.cpp)
void LoadMapAINodes(void);                                   // 0x408430 (aipath.cpp)
int InitPaths(void);                                         // 0x408540 (aipath.cpp)
void LoadAmmoDefs(char *file);                               // 0x40f2e0 (ammodef.cpp)
void InitAnimMaps(void);                                     // 0x412fc0 (animmap.c)
void StartObjects(void);                                     // 0x415590
int LoadMapHeader(char *name, int disk);                     // 0x415d50
extern "C++" int LoadMapItems(char *name, int disk);                     // 0x415f70: loads the mission file
void CountGroups(void);                                      // 0x416930
int ReadMapHeader(char *name, void *h);                      // 0x416b10 (MAPHEADER *)
int BuildText3(char *buf, int size, char *s, int a, int b, int c); // 0x422e00
void ClientReplayLevel(void);                                // 0x425980
void FreeClientStats(void);                                  // 0x4259c0
void ResetClientOverlay(void);                               // 0x425ac0
int ClientLeave(void);                                       // 0x425d80
int ClientConnect(void);                                     // 0x425e40
void ClientPoll(void);                                       // 0x4261c0
void SendLoadout(char id, char *list);                       // 0x4262d0
void SendUnknown30(void);                                    // 0x4279e0
void ResetClock(void);                                       // 0x428ae0
void ClearButtons(void);                                     // 0x428d80
int Unknown43c150(DFINT a, DFINT b);                             // 0x43c150
void ReportLoadError(void);                                  // 0x43c300
void RequestLoadSlot(int slot);                              // 0x43c4d0
void ClearTimedMarks(void);                                  // 0x43d150
void ClearMarks1(void);                                      // 0x43d190
void ClearMarks2(void);                                      // 0x43d1a0
void FindMarks(void);                                        // 0x441c60
void RunTriggers2(void);                                     // 0x445050
void ClearPlanes(void);                                      // 0x4498b0
void LoadoutAvail(int *out, int *def, char *names);          // 0x45f6e0
void SetCmdMode(int mode);                                   // 0x45f8b0
void ClearTextLogs(void);                                    // 0x4601b0
void ResetCommands(void);                                    // 0x462230
void LoadPlayerRec(char *name);                              // 0x464060
void StartRecord(void);                                      // 0x464080
void LoadDefSounds(void);                                    // 0x466fa0
void ResetCamera(void);                                      // 0x467880
void StartCinema(int skip);                                  // 0x4678c0
void FatalError2(char *text);                                // 0x469860
void AddError(int code, char *where, char *detail);          // 0x469c60
int ErrorCount(void);                                        // 0x469cd0
char *ErrorText(int i);                                      // 0x469ce0
void ResetObjects(void);                                     // 0x4742a0
int LoadPowerups(char *file);                                // 0x48b430
void PowerupObjects(void);                                   // 0x48c850
void ClearRounds(void);                                      // 0x48f190
void ServerClearPlayers(void);                               // 0x4991a0
void ServerFreeLists(void);                                  // 0x4a4500
void ServerInitTeams(void);                                  // 0x4a4940
void ServerRespawnAll(void);                                 // 0x4a4e30
void InitStats(void);                                        // 0x4a59d0
void JoinWaiting(void);                                      // 0x4a7cd0
void ClearServerCounts(void);                                // 0x4aaba0
void ServerSetHost(char *name, int a, int b, char charid);   // 0x4ab6a0
void Set9dda30(int v);                                       // 0x4ac220
void LoadMissionSounds(char *bank, char *bank2);             // 0x4bd620
void Unknown4be280(void);                                    // 0x4be280
int WeaponCount(void);                                       // 0x4ca980
void InitWeaponDefs(void);                                   // 0x4caa40
void ResetWeaponAnims(void);                                 // 0x4cab60
void LoadWeaponDefs(char *name);                             // 0x4cae50
void SetupWeaponDefs(void);                                  // 0x4ccb40
void InitWingmanMenu(void);                                  // 0x4cd9e0
void CopyString(char *dst, char *src, int size);             // 0x4d7590
void ApplyGameOptions(void);                                 // 0x4daf30
struct BOXIMAGE *NewImage(char *name);                       // 0x4ea580
void LoadBoxImage(struct BOXIMAGE *img, char *frame, char *tile, char *mono); // 0x4ea6e0
void InitWakeBuffers(void);                                  // 0x4ebb30
void LoadWakeTextures(void);                                 // 0x4ebb60
int LoadTGA(IMAGE *img, char *name);                         // 0x4ecd70
void InitCinemaTarget(void);                                 // 0x4ed720
void ResetHulls(void);                                       // 0x4f39b0
void ResetModels(void);                                      // 0x4f6540
void ResetUnknownb6a210(void);                               // 0x4f6550
void Unknown4f6590(void);                                    // 0x4f6590
void CreateModelTargets(void);                               // 0x4f65f0
void SetGSysFlags(int flags);                                // 0x4f9060
void SetGSysUnknown64b4fc(int v);                            // 0x4f90b0
void Unknown4f92c0(void);                                    // 0x4f92c0
void CreateEnvCubes(void);                                   // 0x4f94d0
void InitMfdVerts(void);                                     // 0x5015a0
void LoadWeatherModels(void);                                // 0x50e6f0
void SetLodScale(int mode);                                  // 0x518660
void ResetGpmModels(int flags);                              // 0x518690
void SetModelDetail(int detail);                             // 0x518790
void RestoreModels(void);                                    // 0x518950
void InitModelVB(void);                                      // 0x518a40
void InitScores(void);                                       // 0x519180
void InitOceanMaterials(void);                               // 0x51e650
void CreateOceanTarget(void);                                // 0x51ea30
void InitOceanVB(void);                                      // 0x51eb90
void PrepareRender(void);                                    // 0x523370
void ClearRenderItems(void);                                 // 0x526060
void InitScorch(void);                                       // 0x527050
void LoadScorchTextures(void);                               // 0x5270b0
void InitScorchBuffers(void);                                // 0x527110
void InitShaderCaps(void);                                   // 0x52a910
void InitShaderMaterials(void);                              // 0x52a9d0
void CreateShaderTargets(void);                              // 0x52afd0
void CreateShadowTarget2(void);                              // 0x536170
void SetRippleMode(int mode);                                // 0x536f80
void SetSun(int elev, int dist);                             // 0x5370e0
void RandomSun(void);                                        // 0x5371d0
void LoadPolytrn(char *trn, char *env);                      // 0x5419b0
void InitTerrain(int water, int b);                          // 0x542300
void LoadTerrainPart(int part);                              // 0x5424b0
void RestoreTerrain(void);                                   // 0x542510
void CreateTerrainTargets(void);                             // 0x542550
void SetTerrainColors(void);                                 // 0x5425e0
void ResetTerrain2(void);                                    // 0x542660
void ClearPair(int *a, int *b);                              // 0x5434e0
int InitParticles(unsigned int key);                         // 0x55c1d0 (ptlfiles.cpp): loads the particle definitions
void LoadStockEffects(void);                                 // 0x55c790
void ResetParticles(void);                                   // 0x55c800
void RestartParticles(void);                                 // 0x55ce80
void ParticlesLost(void);                                    // 0x55cea0
void SeedRandomC(int seed);                                  // 0x55e7c0
void SeedRandomB(int seed);                                  // 0x55e810
void SeedRandomD(int seed);                                  // 0x55e860
int PlayMusic(char *name, char *script, char *program);      // 0x560d70
void SetMusicVolume(int volume);                             // 0x561110
void SetMusicVar(int var, int val);                          // 0x561140
SNDSET *FindSoundSet(char *name, SNDBANK *bank);             // 0x562a40
void PlayMenuSound(DFINT sound);                               // 0x4be3a0
void fmem_Stats(int *count, unsigned int *used, unsigned int *wasted); // 0x563b40
TEXTRES *text_Load(char *name, int id);                      // 0x565020
void mouse_Center(void);                                     // 0x567880
int key_Any(void);                                           // 0x56a320
void key_Flush(void);                                        // 0x56a390
void joy_SetDeadZone(int n);                                 // 0x56b5a0
void Error(char *message);                                   // 0x4c5ee0
int GImage_CreateFrames(GImage *img, void *data, int width, int height,
                        int frameHeight, int format, DWORD flags); // 0x5acf30
void GImage_DrawFrame(GImage *img, int *rect, unsigned long color, int frame); // 0x5acef0
void PlayerKeyEvent(void);                               // 0x489b00 (player.cpp)
void Hook467940(void);                                       // 0x467940 (main.cpp)
void ReleaseRender(void);                                    // 0x4eb560
void RestoreRender(void);                                    // 0x4eb5e0
}
extern "C++" {
void LoadFarps(void);                                        // 0x446f60 (farp.cpp)
void LoadFarpModels(void);                                   // 0x448e30 (farp.cpp)
void ClearRadio(void);                                       // 0x443510 (radiomsg.cpp)
void InitCommands(void);                                     // 0x462360 (overlay.cpp)
int StartPlayer(void);                                       // 0x4884f0 (player.cpp)
// retail's caller pushes an argument that StartPlayer does not read
typedef int (*STARTPLAYER1)(int restart);
void StartStats(void);                                       // 0x4a51f0 (srvgame.cpp)
void InitGSys(int n);                                        // 0x4f90c0 (gsys.cpp)
void InitHud(void);                                          // 0x500bd0 (hud.cpp)
void LoadHudTextures(void);                                  // 0x501020 (hud.cpp)
class GTexture;
GMaterial *Ghw_CreateMaterial(GTexture *t, DWORD blend);         // 0x5a9ad0 (glib.h)
}
// The state of the server log (serverlog.cpp).
struct SVRSTATUS {
    void SetState(int s);                                    // 0x498510
};
extern SVRSTATUS g_ServerStatus;                             // 0x9e4748 (serverlog.cpp)
// Before, this file named it g_SvrStatus, a name that no file defines: the
// link gave it a stub, and g_ServerStatus never went to the state 3
// (playing). Then ServerFireMsg (0x499db0) refused the shots of the
// clients (docs/TOUR.md, the second tour).
#define g_SvrStatus g_ServerStatus
extern int g_GameVersion;                                    // 0x63b618 (main.cpp)
extern int g_ScreenH;                                        // 0x95b8b0 (main.cpp)
extern int g_95b9e0;                                         // 0x95b9e0
extern char g_95b9f0[];                                      // 0x95b9f0, the name of the record of the player
extern int g_NumEventRecs;                                   // 0x9dda20 (srvgame.cpp)
extern int g_EventRecNext;                                   // 0x9dda24 (srvgame.cpp)
extern int g_9dae04;                                         // 0x9dae04 (srvgame.cpp)
struct CLINKS;
extern "C++" CLINKS g_ServerLinks;
#define g_9e4734 (*(int *)((char *)&g_ServerLinks + 0xc)) // g_ServerLinks+0xc; 0x9e4734
#define g_9e4744 (*(int *)((char *)&g_ServerLinks + 0x1c)) // g_ServerLinks+0x1c; 0x9e4744
struct GAMESTATS;
extern "C++" GAMESTATS g_Stats;
#define g_SaveCounts ((unsigned char *)((char *)&g_Stats + 0x7c)) // g_Stats+0x7c; 0x9eaaac (savegame.cpp)
class CPtrArray;
extern "C++" CPtrArray g_ServerLinks2;
#define g_9eab14 (*(int *)((char *)&g_ServerLinks2 + 0xc)) // g_ServerLinks2+0xc; 0x9eab14
extern int g_9ed5d8;                                         // 0x9ed5d8 (serverstat.cpp)
extern int g_9ed5e0;                                         // 0x9ed5e0
extern int g_9ed5e4;                                         // 0x9ed5e4
extern int g_Player9f1f38;                                   // 0x9f1f38 (links.cpp)
extern int g_Player9f1f3c;                                   // 0x9f1f3c (links.cpp)
extern "C++" char g_PlayerName[0x10];                        // (its file)
#define g_9f1f28 ((char *)((char *)&g_PlayerName))           // 0x9f1f28
extern char g_9f1f51[];                                      // 0x9f1f51 (menus.cpp)
#define g_9f1f82 ((char *)((char *)&g_9f1f62 + 0x20))        // 0x9f1f82
extern int g_9f1fc4;                                         // 0x9f1fc4 (links.cpp)
extern char g_9f1fc8[];                                      // 0x9f1fc8, the music of the mission
extern int g_JoyOn;                                          // 0x9f20f0 (links.cpp)
extern int g_9f2120;                                         // 0x9f2120
extern int g_9f214c;                                         // 0x9f214c, the sun
extern int g_9f21b4;                                         // 0x9f21b4 (links.cpp)
extern int g_9f21dc;                                         // 0x9f21dc, the sun of a multiplayer game
extern int g_7c729c;                                         // 0x7c729c (client.cpp)
struct PLAYER;
extern PLAYER *g_Pilot;                                      // 0xa34828 (menus.cpp)
struct OPTIONS;
extern "C++" OPTIONS g_Options;
#define g_a34228 (*(int *)((char *)&g_Options + 0x70)) // g_Options+0x70; 0xa34228
#define g_a3422c (*(int *)((char *)&g_Options + 0x74)) // g_Options+0x74; 0xa3422c
#define g_a34378 (*(int *)((char *)&g_Options + 0x1c0)) // g_Options+0x1c0; 0xa34378, the volume of the music
extern int g_a35884;                                         // 0xa35884 (mnusingle.cpp)
struct SAVEGAME;
extern SAVEGAME *g_CurMission;                               // 0xa3f680 (mnusingle.cpp)
extern char g_DefLoadout[6][0x258];                          // 0x643700 (menus.cpp), the default loadouts
#define g_b6341c (*(int *)((char *)&g_Sky + 0xfc)) // 0xb6341c, g_Sky.fades[3].base
#define g_b63ddc (*(int *)((char *)&g_Sky + 0xabc)) // 0xb63ddc, g_Sky.unknownabc
struct FILESTATE;
extern "C" FILESTATE g_File;
#define g_f656e4 (*(int *)((char *)&g_File + 0x64)) // g_File+0x64; 0xf656e4
#define g_f656e8 (*(char ** *)((char *)&g_File + 0x68)) // g_File+0x68; 0xf656e8
extern char g_SoundBank[];                                   // 0x9fb900 (dbf.cpp)
#define MHF(T, off) (*(T *)((char *)&g_MapHeader + (off)))   // a field of g_MapHeader
#define SYSF(T, off) (*(T *)((char *)&g_Sys + (off)))        // a field of g_Sys (nlib.h)

// The texts of the mission: the header of the mission and its file of
// texts (<mission>.bin, or medmssn.bin). It uses the locals hdr and name
// of StartMission (retail has one slot for each in its two copies).
#define LoadMissionTexts() \
    if (g_GameTexts) { \
        fmem_Free(g_GameTexts); \
        g_GameTexts = 0; \
    } \
    ReadMapHeader(g_9f1f62, hm.hdr); \
    g_9f1fc8[0] = 0; \
    if (g_f656e4 < 5) \
        strcpy(g_9f1fc8, *g_f656e8 + 4); \
    strcpy(name, g_9f1f62); \
    SetExtension(name, "bin"); \
    if (file_ExistsEx(name)) \
        g_GameTexts = text_Load(name, 0x3000); \
    else \
        g_GameTexts = text_Load("medmssn.bin", 0x3000)

// The terrain of the mission (full: from the files, else reset).
#define LoadMissionTerrain(full) \
    if (full) { \
        LoadTerrainFiles(); \
        LoadMessage(g_NoText, 0xff8040, 25); \
        Ghw_SetClearZ(0.99996948f); \
    } else \
        ResetTerrain2()

// The user stopped the load (the Escape key), or the game state is 2.
inline int LoadAborted(void)
{
    int key;

    if (g_GameState == 2) {
        g_Abort = 1;
        return 1;
    }
    sys_Pump();
    key = key_Any();
    if (key && (char)key == 0x1b) {
        g_Abort = 1;
        g_GameState = 1;
        return 1;
    }
    return 0;
}

// 0x4b9460: starts the mission (restart: again, without the load of the
// files): the server and the client, the loading screen, the mission file
// and its terrain, the definitions (ammunition, weapons, powerups), the
// objects, the textures and the targets of the graphics, the music; waits
// for a key after the load; then the player, the cinema and the triggers.
// near: 12959 of 12988 bytes (wave 6 compared the whole function with
// retail and made its structure agree: the order of the if/else arms, the
// one exit `done`, the inline LoadAborted, the macros that use the
// locals of this function, the calls that retail does not expand). What
// is left:
// 1. 0x4b9594: retail has `movb $0,g_MissionFile` after the memset
//    (ours: `mov %al`). Tried: two `if (full)`, a fill loop, strcpy
//    of "" (it changes the registers of the whole function).
// 2. (done: two `if (full)` blocks, one after the other; VC6 joins
//    them and moves the start of the second one up.)
// 3. 0x4b9828 and 0x4b99ec: the registers of the constants (retail
//    loads 0x10000 into ebx in the two arms of the first MenuText, and
//    keeps 0 in ebx and -1 in edi from 0x4b99ec).
// 4. 0x4bb863: retail has the block of `abort` there and one more copy
//    of the call of SetGameMenu at 0x4bc0b9 (ours merges the two). At
//    0x4bc058 retail keeps 0 in esi through the start of the loop of the
//    errors and sets esi to 0 again after that loop (0x4bc08e); the
//    counter of the Sleep loop is in edi and Sleep in ebx.
// 5. The stack slots: the frame is 0x914 as in retail. hdr, line and
//    mus are one structure (hm): ReadMapHeader writes a full MAPHEADER
//    (0x268 bytes) into hdr (0x68 bytes), and in retail the write goes
//    into line and mus, which come after hdr (docs/RETAIL_BUGS.md). As
//    separate arrays, our hdr came after crc, and the write went over
//    the frame. Now the slots of the arrays are those of retail, but
//    script and crc are exchanged (retail: script at -0x184). Retail has
//    w, h, tick, sy, rect2, name, img (ours: name is before sy). The
//    order of the declarations does not change them (the names can:
//    docs/DFBHD.md; tried for script).
void StartMission(int restart)
{
    int full;
    int errors;
    int i;
    int y;
    int count;
    unsigned int used;
    unsigned int wasted;
    int restore;
    unsigned int flags;
    int detail;
    int n;
    int sound;
    char *text;
    OBJECT *obj;
    int rect[4];
    char name[0x10];
    char crc[0x80];
    char script[0x80];
    struct {
#ifdef DFSRC_MODERN
        char hdr[0x268];    /* a full MAPHEADER (RETAIL_BUGS.md) */
#else
        char hdr[0x68];     /* retail: too small for ReadMapHeader */
#endif
        char line[0x100];   /* (retail writes the rest of the header here) */
        char mus[0x100];
    } hm;
    char buf[0x100];
    char load[0x428];

    full = restart == 0;
    g_9fb3d8 = 1;
    if (g_IsHost && (g_SvrStatus.SetState(1), g_IsHost)) {
        g_9ed5e0++;
        g_9ed5e4 = 0x3e;
        g_NumEventRecs = 0;
        g_EventRecNext = 0;
    }
    g_Abort = 0;
    FreeClientStats();
    ServerFreeLists();
    Ghw_Log("<BREAK>");
    Ghw_Log("Sniper_Start()\n");
    sys_Pump();
    mouse_Center();
    if (full)
        Ghw_SetE9eeb8((DFINT)Unknown5382e0, (DFINT)Unknown5382e0);
    else
        Ghw_SetE9eeb8((DFINT)ReleaseRender, (DFINT)RestoreRender);
    g_9fb288 = 100;
    g_9fb28c = 150;
    g_LoadLines = 0;
    g_Unknown9fa938 = 0;
    fmem_Stats(&count, &used, &wasted);
    Set9dda30(0);
    ServerSendAll();
    SeedRandomB(0x10101010);
    SeedRandomB(0x1a10101a);
    SeedRandomD(0x10101010);
    SeedRandomC(0x5adeada5);
    ResetViewClip(&g_Viewport);
    if (full) {
        memset(g_Sums, 0, sizeof(g_Sums));
        g_MissionFile[0] = 0;
    }
    if (g_JoyOn)
        joy_SetDeadZone(0x3f);
    if (full) {
        ApplyGameOptions();
        flags = 0;
        g_Unknown9f36c8 = 1;
        if (g_a34228)
            flags = 2;
        if (g_a3422c)
            flags |= 4;
        SetGSysFlags(flags);
    } else {
        if (*((char *)g_Pilot + 0x2464))
            CopyString(g_9f2f11, (char *)g_Pilot + 0x2464, 600);
        else if (g_CurMission && *((char *)g_CurMission + 0x51c))
            CopyString(g_9f2f11, (char *)g_CurMission + 0x51c, 600);
        else
            CopyString(g_9f2f11, g_DefLoadout[1], 600);
        if (g_CurMission)
            LoadoutAvail(g_SideState, (int *)((char *)g_CurMission + 0x61c), 0);
        else
            LoadoutAvail(g_SideState, 0, 0);
    }
    if (full) {
        if (g_Unknown9f20bc == 2)
            SetGSysUnknown64b4fc(0);
        else if (g_Unknown9f20bc == 1)
            SetGSysUnknown64b4fc(1);
        else
            SetGSysUnknown64b4fc(2);
        InitGSys(0x400);
        sys_Pump();
    }
    if (g_Multiplayer && g_IsHost) {
        if (!LoadMapHeader(g_9f1f62, g_9f1fc4))
            g_MissionFile[0] = 0;
    }
    if (g_IsHost) {
        g_ServerData.Truncate(0);
        WriteServerInfo(&g_ServerData);
        g_9ed5d8++;
    }
    if (g_9f2194)
        GetServerInfo();
    g_Score.Make();
    if (full)
        MakeLoadScreen();
    g_LoadTick = GetTickCount() - g_LoadInterval;
    g_LoadProgress = 0;
    g_LoadShown = 0;
    g_LoadFrame = 0;
    g_9fb430 = 0;
    g_Session.Start();
    if (g_Multiplayer && g_IsHost)
        ServerClearPlayers();
    ClientReplayLevel();
    LoadMessage(MenuText("LoadingText", "STRLTEXT1"), 0xff8040, 1);
    if (full) {
        if (!InitParticles(0x2a5a8ead))
            ((void (*)(char *))Unknown5382e0)("Fatal error loading particle definitions.");
        LoadMessage(MenuText("LoadingText", "STRLTEXT1"), 0xff8040, 2);
        LoadStockEffects();
        LoadMessage(MenuText("LoadingText", "STRLTEXT1"), 0xff8040, 3);
        ResetParticles();
        LoadMessage(MenuText("LoadingText", "STRLTEXT1"), 0xff8040, 4);
    }
    memset(&g_GameStats, 0, 0x2bb8);
    g_Unknown9f3744 = 0;
    if (g_95b9e4)
        LoadPlayerRec(g_95b9f0);
    SetCmdMode(0);
    ClearTextLogs();
    g_9f3710 = 0;
    g_7c729c = 0;
    if (g_9f246e > 0) {
        Unknown43c150((DFINT)g_9f2470, (DFINT)load);
        strncpy(g_9f1f62, load + 8, 0x20);
        g_9f246e = -1;
    }
    g_ReplayTime = -1;
    ServerSendAll();
    if (restart) {
        if (!LoadMapHeader(g_9f1f62, g_9f1fc4))
            FatalError2("Unable to load mission file!");
        if (!g_9f214c)
            SetSun(MHF(int, 0x100), MHF(int, 0xfc));
        else if (g_9f214c == 1)
            SetSun(0, 0);
        else if (g_9f214c == 2)
            RandomSun();
        LoadMissionTerrain(full);
        ServerSendAll();
        LoadMessage(MenuText("LoadingText", "STRLTEXT3"), 0xff8040, 20);
        if (!LoadMapItems(g_9f1f62, g_9f1fc4))
            FatalError2("Error while loading mission file!");
    } else {
        if (g_Multiplayer) {
            if (!g_IsHost) {
                LoadMessage(MenuText("LoadingText", "STRLTEXT2"), 0xff8040, 5);
                n = ClientLeave();
                if (n == 1)
                    goto loop;
                if (n == 2 || n == 3 || n == 4)
                    goto post;
                LoadMissionTerrain(full);
                LoadMessage(MenuText("LoadingText", "STRLTEXT3"), 0xff8040, 20);
                n = ClientConnect();
                if (n == 1) {
loop:
                    SetGameMenu(g_GameLoopRec.name);
                    goto done;
                }
                if (n == 2 || n == 3 || n == 4)
                    goto post;
                SetSun(MHF(int, 0x100), MHF(int, 0xfc));
                LoadMissionTexts();
                goto loaded;
post:
                g_GameState = 1;
                SetGameMenu(g_PostMenuRec.name);
                goto done;
            }
        } else if (g_9f2f0d != 1)
            ServerSetHost(g_9f1f28, g_Player9f1f38, g_Player9f1f3c, g_9f2150);
        LoadMessage(MenuText("LoadingText", "STRLTEXT1"), 0xff8040, 5);
        LoadMissionTexts();
        if (!LoadMapHeader(g_9f1f62, g_9f1fc4)) {
            sprintf(hm.line, "Unable to load mission file \"%s\"!", g_9f1f62);
            FatalError2(hm.line);
        }
        ServerSendAll();
        LoadMissionTerrain(full);
        ServerSendAll();
        if (g_Multiplayer) {
            if (!g_9f21dc)
                SetSun(MHF(int, 0x100), MHF(int, 0xfc));
            else if (g_9f21dc == 1)
                SetSun(0, 0);
            else if (g_9f21dc == 2)
                RandomSun();
        } else if (!g_9f214c)
            SetSun(MHF(int, 0x100), MHF(int, 0xfc));
        else if (g_9f214c == 1)
            SetSun(0, 0);
        else if (g_9f214c == 2)
            RandomSun();
        LoadMessage(MenuText("LoadingText", "STRLTEXT3"), 0xff8040, 20);
        LoadMapItems(g_9f1f62, g_9f1fc4);
        if (g_Multiplayer && g_GameType != 2 && g_9f21b4)
            g_ReplayTime = g_9f21b4 * 0xe88;
        ServerSendAll();
    }
loaded:
    sprintf(buf, "Mission:\"%s\" - \"%s\" - \"%s\" - \"%s\"\n", g_9f1f62, g_9f1f82, g_Unknown9f1fe8,
            GameText("info", "title"));
    Ghw_Log(buf);
    fmem_Stats(&count, &used, &wasted);
    LoadMessage(MenuText("LoadingText", "STRLTEXT4"), 0xff8040, 26);
    ResetAINodes();
    LoadMessage(MenuText("LoadingText", "STRLTEXT4"), 0xff8040, 27);
    LoadMapAINodes();
    LoadMessage(MenuText("LoadingText", "STRLTEXT4"), 0xff8040, 28);
    InitPaths();
    LoadMessage(MenuText("LoadingText", "STRLTEXT4"), 0xff8040, 29);
    fmem_Stats(&count, &used, &wasted);
    if (g_715720 & 2)
        g_b63ddc = MHF(int, 0x9c);
    if (g_715720 & 4)
        g_b6341c = MHF(int, 0xa0);
    if (g_715720 & 8)
        SetRippleMode(MHF(int, 0xb8));
    ServerSendAll();
    ClientPoll();
    if (full) {
        LoadMessage(MenuText("LoadingText", "STRLTEXT4"), 0xff8040, 30);
        flags = 0;
        if (g_a34228)
            flags = 2;
        if (g_a3422c)
            flags |= 4;
        ResetGpmModels(flags);
    }
    SetLodScale(g_Unknown9f20bc);
    if (full)
        ResetModels();
    else
        ResetUnknownb6a210();
    InitAnimMaps();
    if (full) {
        LoadMessage(g_NoText, 0xff8040, 31);
        LoadMissionSounds("dfvgame.lwf", "cdfvnew.lwf");
        fmem_Stats(&count, &used, &wasted);
        LoadAmmoDefs("ammo.def");
        fmem_Stats(&count, &used, &wasted);
        LoadMessage(g_NoText, 0xff8040, 34);
        InitWeaponDefs();
        fmem_Stats(&count, &used, &wasted);
        LoadWeaponDefs("weapon.def");
        fmem_Stats(&count, &used, &wasted);
    } else
        ResetWeaponAnims();
    fmem_Stats(&count, &used, &wasted);
    ReloadObjects(full);
    if (full)
        LoadMessage(g_NoText, 0xff8040, 32);
    fmem_Stats(&count, &used, &wasted);
    if (full) {
        if (LoadAborted())
            goto abort;
        LoadDefSounds();
    }
    if (g_9f1fc8[0]) {
        strcpy(hm.mus, g_9f1fc8);
        SetExtension(hm.mus, "sbf");
        strcpy(script, g_9f1fc8);
        SetExtension(script, "bin");
        PlayMusic(hm.mus, script, "dfvmusic");
    } else
        PlayMusic("GAMEMUS.SBF", "GAMEMUS.BIN", "dfvmusic");
    SetMusicVolume(g_a34378);
    SetMusicVar(1, MHF(int, 0x110));
    SetMusicVar(2, 0);
    SetMusicVar(3, 0);
    SetMusicVar(4, 0);
    SetMusicVar(5, 0);
    SetMusicVar(6, 0);
    SetMusicVar(7, 100);
    SetMusicVar(8, 0);
    SetMusicVar(9, 0);
    SetMusicVar(10, 0);
    SetMusicVar(11, 0);
    SetMusicVar(12, 0);
    if (full && g_Unknown9fb148) {
        LoadMessage(g_NoText, 0xff8040, 33);
        LoadMessage(g_NoText, 0xff8040, 35);
    }
    ClearPlanes();
    if (full)
        LoadMessage(g_NoText, 0xff8040, 36);
    StartObjects();
    if (full)
        LoadMessage(g_NoText, 0xff8040, 37);
    sprintf(crc, "Weapon Table CRC: %x", WeaponCount());
    Error(crc);
    if (LoadPowerups("powerup.def"))
        Error("Unable to load powerup.def");
    if (full)
        LoadMessage(g_NoText, 0xff8040, 38);
    Unknown5382e0();
    if (full)
        LoadMessage(g_NoText, 0xff8040, 39);
    LoadWeatherModels();
    ClearRounds();
    ClearRenderItems();
    InitHud();
    LoadFarps();
    InitWingmanMenu();
    ResetHulls();
    Unknown4be280();
    fmem_Stats(&count, &used, &wasted);
    SetupWeaponDefs();
    if (g_Multiplayer && g_9f2194)
        SendLoadout(0, g_9f2f11);
    fmem_Stats(&count, &used, &wasted);
    InitShaderCaps();
    if (full)
        LoadMessage(MenuText("LoadingText", "STRLTEXT6"), 0xff8040, 40);
    InitScorch();
    SetObjectNames();
    InitGlassStates();
    ServerSendAll();
    ClientPoll();
    if (full) {
        ServerSendAll();
        ClientPoll();
        LoadMessage(MenuText("LoadingText", "STRLTEXT8"), 0xff8040, 45);
        g_ReportColor = 0xffffffff;
        g_ShadowColor = 0xff010101;
        g_ReportColor2 = 0xffff0101;
        g_ChatColor = 0xff00ff00;
        g_TeamColor = 0xffa0c0ff;
        g_Color9f3670 = 0xffffff00;
        g_9f3678 = 0xffff40ff;
        g_Color9f367c = 0xffff6000;
        g_Unknown9f3680 = 0xff6f6f6f;
        g_9f3684 = 0xff4040ff;
        g_TextColor = 0xff00;
        g_9f3694 = 0x41018101;
        g_9f3698 = 0x1e093309;
        g_FlagColor = g_TextColors[g_9f2120];
    }
    if (g_IsHost) {
        g_9e4734 = 0;
        g_9e4744 = 0;
        g_9eab14 = 0;
    }
    ClearTimedMarks();
    ClearMarks1();
    ClearMarks2();
    ResetClientOverlay();
    ServerSendAll();
    ClientPoll();
    InitScores();
    if (!full)
        goto start;
    if (LoadAborted())
        goto abort;
    fmem_Stats(&count, &used, &wasted);
    LoadMessage(MenuText("LoadingText", "STRLTEXT9"), 0xff8040, 50);
    fmem_Stats(&count, &used, &wasted);
    if ((unsigned int)(g_MemSize - used) < 0xc00000)
        AddError(3, "Mission is too large", "Remove some object types and re-export");
    if (g_Unknown9fb148) {
        GImage_Delete(g_Unknown9fb148);
        g_Unknown9fb148 = 0;
    }
    if (!g_Multiplayer || !g_IsHost || g_9f2194) {
        restore = 0;
        SetModelDetail(1);
        CreateEnvCubes();
        LoadMessage(g_NoText, 0xff8040, 52);
        CreateTerrainTargets();
        LoadMessage(g_NoText, 0xff8040, 53);
        CreateShadowTarget2();
        LoadMessage(g_NoText, 0xff8040, 54);
        CreateOceanTarget();
        LoadMessage(g_NoText, 0xff8040, 54);
        Unknown5382e0();
        LoadMessage(g_NoText, 0xff8040, 55);
        InitCinemaTarget();
        LoadMessage(g_NoText, 0xff8040, 56);
        CreateShaderTargets();
        LoadMessage(g_NoText, 0xff8040, 57);
        CreateModelTargets();
        if (g_Unknown9fb148) {
            LoadMessage(g_NoText, 0xff8040, 58);
            LoadMessage(g_NoText, 0xff8040, 60);
        }
        ServerSendAll();
        ClientPoll();
        RestoreTerrain();
        LoadMessage(g_NoText, 0xff8040, 62);
        Unknown5382e0();
        LoadMessage(g_NoText, 0xff8040, 63);
        InitOceanVB();
        LoadMessage(g_NoText, 0xff8040, 63);
        InitModelVB();
        LoadMessage(g_NoText, 0xff8040, 64);
        ParticlesLost();
        LoadMessage(g_NoText, 0xff8040, 66);
        InitScorchBuffers();
        LoadMessage(g_NoText, 0xff8040, 68);
        InitWakeBuffers();
    } else {
        restore = 1;
        SetModelDetail(0);
    }
    MakeLoadScreen();
    Ghw_SetE9eeb8((DFINT)ReleaseRender, (DFINT)RestoreRender);
    LoadMessage(g_NoText, 0xff8040, 70);
    ServerSendAll();
    ClientPoll();
    if (LoadAborted()) {
abort:
        SetGameMenu(g_PostMenuRec.name);
        goto done;
    }
    if (!restore) {
        LoadWakeTextures();
        Unknown4f92c0();
        LoadMessage(g_NoText, 0xff8040, 72);
        LoadTerrainPart(0);
        LoadMessage(g_NoText, 0xff8040, 73);
        LoadTerrainPart(1);
        LoadMessage(g_NoText, 0xff8040, 74);
        LoadTerrainPart(2);
        LoadMessage(g_NoText, 0xff8040, 75);
        LoadTerrainPart(3);
        LoadMessage(g_NoText, 0xff8040, 76);
        LoadTerrainPart(4);
        LoadMessage(g_NoText, 0xff8040, 77);
        Unknown5382e0();
        LoadMessage(g_NoText, 0xff8040, 78);
        InitOceanMaterials();
        LoadMessage(g_NoText, 0xff8040, 78);
        RestoreModels();
        LoadMessage(g_NoText, 0xff8040, 79);
        RestartParticles();
        LoadMessage(g_NoText, 0xff8040, 80);
        LoadScorchTextures();
        LoadMessage(g_NoText, 0xff8040, 82);
        LoadHudTextures();
        LoadMessage(g_NoText, 0xff8040, 84);
        LoadFarpModels();
        LoadMessage(g_NoText, 0xff8040, 85);
        InitShaderMaterials();
        LoadMessage(g_NoText, 0xff8040, 86);
        Unknown4f6590();
        LoadMessage(g_NoText, 0xff8040, 87);
        ((CNetIcon *)&g_NetTimer)->Load();
        LoadMessage(g_NoText, 0xff8040, 88);
    } else {
        LoadTerrainPart(0);
        LoadMessage(g_NoText, 0xff8040, 73);
        RestoreModels();
        LoadMessage(g_NoText, 0xff8040, 79);
    }
#ifdef DFSRC_MODERN
    LoadGameFonts(display_Width43(g_Viewport.width, g_Viewport.height));   /* the size of a 4:3 screen (display.cpp) */
#else
    LoadGameFonts(g_Viewport.width);
#endif
    LoadMessage(g_NoText, 0xff8040, 90);
    LoadBoxImage(NewImage("stdbox"), "border.tga", "boxtile.tga", "monogram.tga");
    g_9f5298 = (DFINT)Ghw_CreateMaterial(0, 0x600221);
    ServerSendAll();
    ClientPoll();
    fmem_Stats(&count, &used, &wasted);
    if (ErrorCount()) {
        errors = ErrorCount();
        Ghw_BeginScene();
#ifdef DFSRC_MODERN
        Ghw_SetClearColor(GCOLOR(0));   /* the bars at the sides: black */
#endif
        Ghw_Clear(0, 3);
        if (g_Unknown9fb148) {
            rect[2] = g_ScreenW;
            rect[3] = g_ScreenH;
            rect[0] = 0;
            rect[1] = 0;
#ifdef DFSRC_MODERN
            display_LoadRect(rect, g_ScreenW, g_ScreenH);
#endif
            GImage_Draw((GImage *)g_Unknown9fb148, rect, g_LoadColor);
        }
#ifdef DFSRC_MODERN
        display_Load43(1);
#endif
        for (i = 0, y = 0xac; i < errors; i++, y += 0x18) {
            text = ErrorText(i);
            DrawViewText(&g_Viewport, 0x40, y, 0, text, &g_GameFonts[1], 0xffffff7f, 0);
        }
#ifdef DFSRC_MODERN
        display_Load43(0);
#endif
        Ghw_EndScene();
        Ghw_Present();
        for (i = 0; i < 10; i++) {
            sys_Pump();
            Sleep(500);
        }
        g_Unknown9fa938 = g_GameState = 1;
        SetGameMenu(g_PostMenuRec.name);
    } else {
start:
        if (g_9f2194) {
            int a, b;

            g_7c7250 = 0;
            g_7c7254 = 0;
            sys_Pump();
            ClearPair(&a, &b);
            g_Unknown71e4b8 = BuildText3(g_Unknown71e0b8, 0x400, g_9f1f51, a, b, g_GameVersion);
            NetSend(9, 1, -1, g_Unknown71e0b8, g_Unknown71e4b8);
            ClientNetFrame();
            sys_Pump();
        }
        if (full)
            LoadMessage(g_NoText, 0xff8040, 95);
        g_9f3714 = !g_Multiplayer;
        g_GameState = 0;
        g_DebugFlags = 0;
        g_Unknown9f36a4 = 0;
        g_9f36d8 = 0;
        if (g_IsHost) {
            g_NumEventRecs = 0;
            g_EventRecNext = 0;
            RunTriggers2();
            CountGroups();
            StartStats();
        }
        g_Score.Make();
        g_Frame = 0;
        InitCommands();
        ResetClock();
        ServerRespawnAll();
        ((STARTPLAYER1)StartPlayer)(restart);
        InitMfdVerts();
        g_DebugFlags &= ~0x80;
        g_9f371c &= ~0x3e;
        ClearButtons();
        if (g_PlayerState.player)
            ResetCamera();
        if (g_95b9e0)
            StartRecord();
        ResetCommands();
        if (g_PlayerState.player) {
            g_PlayerState.player->flags &= ~0x10;
            OBJFIELD(g_PlayerState.player, 0x248) = 0;
            g_PlayerState.player->flags &= ~2;
        }
        ResetObjects();
        if (g_PlayerState.player)
            g_PlayerState.player->flags |= 2;
        if (g_IsHost)
            JoinWaiting();
        SetTerrainColors();
        Unknown4b5100();
        if (!restart)
            LoadMessage(g_NoText, 0xff8040, 100);
        if (full && g_9f2f10 && !g_Multiplayer) {
            GImage *arrow;
            float sx;
            int w, h;
            unsigned long tick;
            float sy;
            int x, z;
            int rect2[4];
            IMAGE img;

            sx = SYSF(int, 0x40) * 0.0015625f;
            sy = SYSF(int, 0x44) * 0.0020833334f;
            InitImage(&img);
            key_Flush();
            mouse_SetHandler(0);
            LoadTGA(&img, "newarow1.tga");
            w = img.width * SYSF(int, 0x40) / 800;
            h = img.height * SYSF(int, 0x44) / 600;
            arrow = (GImage *)GImage_New();
            GImage_CreateFrames(arrow, img.data, img.width, img.height, img.height, 0x431, 0x140000);
            GImage_SetName((DFINT)arrow, ":newarow1.tga");
            FreeImage(&img);
            PlayMenuSound((DFINT)FindSoundSet("START_MISSION", (SNDBANK *)g_SoundBank));
            while (!key_Any()) {
                x = (int)(g_Mouse.x * sx);
                z = (int)(g_Mouse.y * sy);
                tick = GetTickCount();
                text = MenuText("LoadingText", "LT_Continue");
                Ghw_BeginScene();
#ifdef DFSRC_MODERN
                Ghw_SetClearColor(GCOLOR(0));   /* the bars at the sides: black */
#endif
                Ghw_Clear(0, 3);
                if (g_Unknown9fb148) {
                    rect[0] = 0;
                    rect[1] = 0;
                    rect[2] = g_ScreenW;
                    rect[3] = g_ScreenH;
#ifdef DFSRC_MODERN
                    display_LoadRect(rect, g_ScreenW, g_ScreenH);
#endif
                    GImage_Draw((GImage *)g_Unknown9fb148, rect, g_LoadColor);
                }
#ifdef DFSRC_MODERN
                display_Load43(1);
#endif
                if (tick & 0x200)
                    DrawViewText(&g_Viewport, 0x200, 0x2da, 0, text, &g_GameFonts[2], 0xffffffff, 2);
                else
                    DrawViewText(&g_Viewport, 0x200, 0x2da, 0, text, &g_GameFonts[2], 0xffff8080, 2);
                rect2[0] = x;
                rect2[1] = z;
                rect2[2] = x + w;
                rect2[3] = z + h;
                GImage_DrawFrame(arrow, rect2, 0xffffffff, 0);
#ifdef DFSRC_MODERN
                display_Load43(0);
#endif
                Ghw_EndScene();
                Ghw_Present();
                sys_Pump();
                if (g_Mouse.buttons)     /* 0xf655e8: g_Sys + 0x108 in retail's code */
                    break;
            }
            Ghw_BeginScene();
#ifdef DFSRC_MODERN
            Ghw_SetClearColor(GCOLOR(0));   /* the bars at the sides: black */
#endif
            Ghw_Clear(0, 3);
            if (g_Unknown9fb148) {
                rect[2] = g_ScreenW;
                rect[3] = g_ScreenH;
                rect[0] = 0;
                rect[1] = 0;
#ifdef DFSRC_MODERN
                display_LoadRect(rect, g_ScreenW, g_ScreenH);
#endif
                GImage_Draw((GImage *)g_Unknown9fb148, rect, g_LoadColor);
            }
            Ghw_EndScene();
            Ghw_Present();
            GImage_Delete((DFINT)arrow);
        }
        if (g_Unknown9fb148) {
            GImage_Delete(g_Unknown9fb148);
            g_Unknown9fb148 = 0;
        }
        Set9dda30(1);
        InitStats();
        mouse_SetHandler((MOUSEHANDLER)PlayerKeyEvent);
        if (!restart)
            Hook467940();
        StartCinema(restart);
        if (restart)
            Unknown5382e0();
        StartAllPointEffects();
        PowerupObjects();
        FindMarks();
        ClearRadio();
        if (full)
            PrepareRender();
        g_ViewStarted = 1;
        if (g_IsHost && (g_SvrStatus.SetState((unsigned)g_9dae04 > 0 ? 2 : 3), g_IsHost))
            ServerInitTeams();
        for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
            if (obj->used && OBJFIELD(obj, 0x224) != (int)Unknown5382e0 && OBJFIELD(obj, 0x224))
                ((void (*)(OBJECT *))OBJFIELD(obj, 0x224))(obj);
        g_SaveCounts[0] = MHF(unsigned char, 0x22b);
        if (g_SaveCounts[0] < 1)
            g_SaveCounts[0] = 1;
        else if (g_SaveCounts[0] > 9)
            g_SaveCounts[0] = 9;
        g_SaveCounts[1] = g_SaveCounts[0];
        Unknown4bd120();
        if (g_a35884 != -1) {
            RequestLoadSlot(g_a35884);
            g_a35884 = -1;
        }
        if (g_7fab10 && !g_Multiplayer)
            SendUnknown30();
        ReportLoadError();
        if (g_IsHost)
            ClearServerCounts();
    }
done:
    g_9fb3d8 = 0;
}

// 0x4bc7b0: the names of the objects of g_ObjectsB on the map (OBJECT+0xc8,
// from the section "Overlays"): the flags of the sides (with their
// marks, OBJECT+0xe6) and the vehicles and the places of the missions.
void SetObjectNames(void)
{
    OBJECT *o;
    int i;

    o = g_ObjectsB;
    for (i = 0; i < 0xc60; i++, o++) {
        if (!o->def)
            continue;
        if (FIELD(o->def, 0x34, int) & 0x8000) {
            if (FIELD(o->def, 0x38, int) == 5) {
                if (!OBJSHORT(o, 0xe6))
                    OBJSHORT(o, 0xe6) = 6;
            } else if (!OBJSHORT(o, 0xe6))
                OBJSHORT(o, 0xe6) = 4;
            if (o->side == 1)
                strcpy((char *)o + 0xc8, MenuText("Overlays", "STROVER71"));
            else if (o->side == 2)
                strcpy((char *)o + 0xc8, MenuText("Overlays", "STROVER72"));
            continue;
        }
        switch (FIELD(o->def, 0x30, int)) {
        case 0xffd:
            strcpy((char *)o + 0xc8, MenuText("Overlays", "STROVER19"));
            break;
        case 0xffb:
            strcpy((char *)o + 0xc8, MenuText("Overlays", "STROVER20"));
            break;
        case 0xfff:
            strcpy((char *)o + 0xc8, MenuText("Overlays", "STROVER60"));
            break;
        case 0x1002:
            strcpy((char *)o + 0xc8, MenuText("Overlays", "STROVER21"));
            break;
        case 0x1004:
            strcpy((char *)o + 0xc8, MenuText("Overlays", "STROVER22"));
            break;
        case 0x1007:
            strcpy((char *)o + 0xc8, MenuText("Overlays", "STROVER67"));
            break;
        case 0x1006:
            strcpy((char *)o + 0xc8, MenuText("Overlays", "STROVER68"));
            break;
        case 0x178a:
            strcpy((char *)o + 0xc8, MenuText("Overlays", "STROVER23"));
            if (!OBJSHORT(o, 0xe6))
                OBJSHORT(o, 0xe6) = 3;
            break;
        case 0x178b:
            strcpy((char *)o + 0xc8, MenuText("Overlays", "STROVER24"));
            if (!OBJSHORT(o, 0xe6))
                OBJSHORT(o, 0xe6) = 3;
            break;
        case 0x178c:
            strcpy((char *)o + 0xc8, MenuText("Overlays", "STROVER25"));
            if (!OBJSHORT(o, 0xe6))
                OBJSHORT(o, 0xe6) = 3;
            break;
        case 0x17cc:
            strcpy((char *)o + 0xc8, MenuText("Overlays", "STROVER69"));
            if (!OBJSHORT(o, 0xe6))
                OBJSHORT(o, 0xe6) = 3;
            break;
        case 0x17cd:
            strcpy((char *)o + 0xc8, MenuText("Overlays", "STROVER70"));
            if (!OBJSHORT(o, 0xe6))
                OBJSHORT(o, 0xe6) = 3;
            break;
        }
    }
}

// 0x4bced0: the panes of glass of the buildings (category 5: the faces
// of the type 8 of their meshes, 16 at most for each, +0x190): their
// codes (the number of the object, the part) and their states; then the
// objects are reset (the buildings last).
// near: the registers of the outer loop (retail keeps obj in a frame slot
// and tests the pointers with test; ours keeps a zero register).
void InitGlassStates(void)
{
    int i;
    int j;
    int n;
    int g;
    OBJECT *obj;
    MESH *mesh;
    MESHPART *part;
    char *f;
    int *code;

    g_GlassCount = 1;
    for (i = 0; i < g_NumObjects2; i++) {
        obj = &g_Objects2[i];
        if (!obj->def || obj->def->category != 5 || !obj->model)
            continue;
        mesh = obj->model->mesh;
        if (!mesh || !FIELD(mesh, 0x60, int))
            continue;
        {
            part = mesh->parts;
            n = 0;
            for (g = 0; g < mesh->numparts; g++, part++) {
                f = FIELD(part, 0x20, char *);
                code = &FIELD(obj, 0x190, int) + n;
                for (j = 0; j < FIELD(part, 0x1c, int); j++, f += 0x60) {
                    if (*(int *)f == 8) {
                        if (n >= 16)
                            break;
                        *code++ = ((((int)(obj - g_Objects2) & 0xfff) << 8) + (g & 0x1f)) << 12;
                        n++;
                        if (g_GlassCount >= 0x4000)
                            break;
                        g_GlassStates[g_GlassCount++] = f[4];
                    }
                }
            }
        }
    }
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
        if (obj->used)
            FindObjectPlane(obj);
    for (i = 0, obj = g_Objects2; i < g_NumObjects2; i++, obj++)
        if (obj->used && obj->def->category != 5)
            FindObjectPlane(obj);
}

// 0x4bd0a0: the entry of id in a list that ends with a null name.
IDNAME *FindIdName(IDNAME *list, int id)
{
    if (list)
        for (; list->name; list++)
            if (list->id == id)
                return list;
    return 0;
}

// near: retail keeps a pointer to the name of the entry (8 bytes
// longer; source shape not found). Retail: lea 4(esi),eax next to the
// test of list->name, then the call reads (eax). Tried: "while (*(p =
// &list->name))" (a second load, no lea), "p = &list->name" in the body,
// the comma form, (&list->name)[0]. Wave 3: the comma form and a for loop
// with a volatile read through p (the load moves into the body, no lea).
// Wave 6: a volatile read of *p in the call, a for loop that sets p again
// in its step, the test of `*(int *)p`, and a dead trace of p (a branch
// that only the back end removes) all give two loads of 4(%esi) and no
// lea.
// 0x4bd0d0: the entry of name (any case) in the same list.
IDNAME *FindNameId(IDNAME *list, char *name)
{
    if (list)
        while (list->name) {
            if (!_stricmp(list->name, name))
                return list;
            list++;
        }
    return 0;
}

// Retail does not expand this function in StartMission.
#pragma auto_inline(off)
// 0x4bd120: in a game of type 6, finds the first vehicle or thing whose
// definition has the flag 0x8000: 1 when it is of the side of the player,
// else 2.
void Unknown4bd120(void)
{
    int i;
    OBJECT *obj;

    g_Unknown96d0d4 = 0;
    if (g_GameType != 6)
        return;
    g_Unknown96d0d4 = 0;
    for (i = 0, obj = g_Objects2; i < g_NumObjects2; i++, obj++)
        if (obj->def && (obj->def->flags & 0x8000))
            goto found;
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
        if (obj->def && (obj->def->flags & 0x8000))
            goto found;
    return;
found:
    g_Unknown96d0d4 = (obj->side != g_PlayerState.player->side) + 1;
}
#pragma auto_inline(on)

// 0x4bd1c0: the sum of the first half of the bytes of a block.
int ByteSum(unsigned char *p, unsigned int size)
{
    int sum;
    unsigned int n;

    sum = 0;
    for (n = size / 2; n; n--)
        sum += *p++;
    return sum;
}

// 0x63fc40: the record of the menu "Game Loop", the game itself, which
// RunMenus (dbf.cpp) runs: its start, its frame, its end. SetGameMenu
// takes its name, the first field: the address of the record.
MENUREC g_GameLoopRec = {                                    // 0x63fc40
    "Game Loop", (DFINT)GameLoopInit, (DFINT)GameLoop, (DFINT)Unknown4b4960,
    GameLoopRestart, (DFINT)EndGame, "no menu"
};
