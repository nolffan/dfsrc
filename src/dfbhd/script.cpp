// script.cpp -- the mission scripts: the conditions and the commands of a
// script (the table of their names at .data 0x63d0c8: a name of 12
// characters, the function and the count of its arguments), the speech of
// a script, the state that a save game keeps.
// Reconstructed for dfsrc from dfbhd.exe (0x494400..0x498260). The name
// of the file is ours.

#include "dfint.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "object.h"
#include "objtype.h"
#include "nlib.h"
#include "script.h"
#include "sky.h"
#include "player.h"
#include "stats.h"
#include "grminst.h"

extern "C" {
int SoundVolume(int dist, int range, int vol, int max);      // 0x563790 (sndtrig.c)
void *PickSetSound(char *name, int *a, int *b, int *c);     // 0x562a90
void PlaySound3(DFINT sound, VECTOR *pos, OBJECT *src);        // 0x4be5d0
void PlayBankSoundEx(DFINT sound, int a, int b);                 // 0x4be350
int IsAlive(int id);                                   // 0x441360
int HalfHealth(int id);                                   // 0x4413f0
extern "C++" int DoorIsOpen(OBJECT *obj);                              // 0x404c70
int TakeNearestGun(OBJECT *obj);                              // 0x4d4880
void UnuseNode(OBJECT *obj);                             // 0x407320
void EwepLeave(OBJECT *obj, int attach);                 // 0x4d4480
void QueueVehMsg(VEHMSG *msg);                               // 0x44b980
void SetObjectPath(int a, int b, int c);                     // 0x440900
void SetGroupPath(int a, int b, int c);                     // 0x43e0c0
void ShowText(char *text, int color, int time);          // 0x462cb0
void Report(char *text, int color, int time);           // 0x462eb0

int KillObjectId(int id);                                   // 0x43f9b0
int FinishObjectId(int id);                                   // 0x440f90
int KillGroup(int group);                                // 0x43d570
int FinishGroup(int group);                                // 0x43f3a0
void SetGameFog(float a, float b, int c);                 // 0x4fc100
void MoveGroupToMarker(int a, int b);                            // 0x43f040
void MoveObjectToMarker(int a, int b);                            // 0x440cf0
void StartEffectObjects(int id);                             // 0x446730
void ShotEffects(PLACE *pl, OBJECT *obj, int ammo);          // 0x4c95c0
int Random(void);                                            // 0x55e820
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750
int DropHeight(VECTOR *pos, int a, int b, int c);            // 0x472290
int SpawnParticle(PARTICLE *particle, int flags);            // 0x55bf40
char *AnimName(int id);                                      // 0x4114b0

void ScriptSpeech(void *sound);
void ScriptSay(char *name, OBJECT *obj);
int ScElapse(int *t);
int ScChain(int *t);
int ScPrevious(void);
int ScLink(int *n, int *t);
int ScOnTick(int *t);
int ScPast(int *t);
int ScBefore(int *t);
int ScOutside(void);
int ScSquadEvent(int *id);
int ScArea(int *id);
int ScArea3D(int *id);
int ScLocation(int *id);
int ScGroupDead(int *group);
int ScGroupAlive(int *group);
int ScSSNLoc(int *id, int *loc);
int ScSSNArea3D(int *id, int *area);
int ScSSNArea(int *id, int *area);
int ScSSNGun(int *id);
int ScEvent(int *n);
int ScMeRide(int *id);
int ScSSNRide(int *id);
int ScSSNRideSSN(int *id, int *id2);
int ScSSNDead(int *id);
int ScSSNAlive(int *id);
int ScSSNWounded(int *id);
int ScDoorOpen(int *group);
int ScTrue(int *v);
int ScFalse(int *v);
int ScEq(int *a, int *b);
int ScNe(int *a, int *b);
int ScLt(int *a, int *b);
int ScGt(int *a, int *b);
int ScLe(int *a, int *b);
int ScGe(int *a, int *b);
int ScRandom(int *n);
int ScNever(void);
int ScWeaponFired(int *n);
int ScWaveReady(void);
int ScSquadClear(void);
int ScSSNFace(int *id, int *face);
int ScSSNUse(int *id);
int ScSSNGuard(int *id, int *on);
int ScSSNTurn(int *id, int *yaw);
int ScSSN2SSN(int *id, int *node);
int ScSSNRelease(int *id);
int ScSSNCSpd(int *id, int *speed);
int ScSSNPSpd(int *id, int *speed);
int ScSSNtoWP(int *id, int *wp);
int ScGtoWP(int *group, int *wp);
int ScQuake(int *n);
int ScFlash(void);
int ScFarFlash(void);
int ScSet(int *a, int *b);
int ScAdd(int *a, int *b);
int ScSub(int *a, int *b);
int ScInc(int *a);
int ScDec(int *a);
int ScSS2SSN(int *sound, int *id);
int ScSound(int *sound, int *range, int *volume);
int ScNearAnim(int *anim);
int ScAnim(int *anim);
int ScFace(int *face);
int ScNearFace(int *face);
int ScSSNAnim(int *id, int *anim);
int ScWave(char *name, int *range);
int ScNearWave(char *name, int *range);
int ScSSNWave(int *id, char *name, int *range);
int ScSSNRadio(int *id, char *name);
int ScriptSpeechUpdate(void);
int ScText(char *text);
int ScTextN(char *text, int *n);
int ScConsol(char *text);
int ScConsolN(char *text, int *n);
int ScReport(char *text);
int ScReportN(char *text, int *n);
int ScKillSSN(int *id);
int ScRemoveSSN(int *id);
int ScKill(int *group);
int ScRemove(int *group);
int ScColorFade(int *t);
int ScSun(int *r, int *g, int *b);
int ScSky(int *r, int *g, int *b);
int ScGain(int *r, int *g, int *b);
int ScGround(int *r, int *g, int *b);
int ScCloud(int *r, int *g, int *b);
int ScCeiling(int *r, int *g, int *b);
int ScFloor(int *r, int *g, int *b);
int ScLightning(int *r, int *g, int *b);
int ScFogColor(int *r, int *g, int *b);
int ScSkyFogColor(int *r, int *g, int *b);
int ScFov(int *v);
int ScSkySpeed(int *v);
int ScSkyHeight(int *v);
int ScFogType(int *v);
int ScSunFade(int *v, int *t);
int ScMoveFog(int *v, int *t);
int ScFogDist(int *v);
int ScSSNMin(int *id, int *v);
int ScSSNSpawn(int *id, int *v);
int ScGroupSpawn(int *group, int *v);
int ScGroupHP(int *group, int *v);
int ScSSNHP(int *id, int *v);
int ScBlockFire(int *n, int *on);
int ScSSNMax(int *id, int *v);
int ScSSNAtt(int *id, int *v);
int ScGroupMin(int *group, int *v);
int ScGroupMax(int *group, int *v);
int ScGroupAtt(int *group, int *v);
int ScOpenDoors(int *group);
int ScCloseDoors(int *group);
int ScTeleport(int *a, int *b);
int ScTeleSSN(int *a, int *b);
int ScTargetFx(int *a);
int ScSound2Tgt(int *sound, int *tgt);
int ScAmmoRain(int *ammo);
int ScAmmoArea(int *ammo, int *area);
int ScFxRain(int *fx);
int ScFx2Tgt(int *fx, int *tgt);
int ScAmmo2Tgt(int *ammo, int *tgt);
int ScForceAnim(int *anim);
void ScriptSave(SCRIPTSTATE *s);
void ScriptLoad(SCRIPTSTATE *s);
void ScriptVars(void);
int ScriptInit(void);
int ScriptCompile(char *name, unsigned int **code, unsigned int *limit, char *text, int size);
int *GetMusicVar(int var);                                   // 0x561160 (sndbank.c)
int FindParticle(char *name);                                // 0x55cb30
DFINT FindSoundSet(char *name, void *bank);                    // 0x562a40 (sndtrig.c)
int AnimId(char *name);                                      // 0x4114f0 (animmap.c)
int FindAmmoDef(char *name);                                 // 0x40f520 (ammodef.cpp)
void SetExtension(char *name, char *ext);                     // 0x4c5f90
int ScriptTick(void);
int ScriptRun(DFINT code);
int ScriptFree(void);
void ScriptSquadEvent(int a, int b, int id, int time);
}

void DoorUpdate(OBJECT *obj, int event, int arg);            // 0x404cb0 (objtype.cpp)
extern "C" int FindBlendMode(char *name);                               // 0x4f6b00 (grm.cpp)
extern char g_SoundBank[];                                     // 0x9fb900
extern char g_SoundBank2[];                                    // 0x9fb9d0

extern int g_NumObjects;                                     // 0x683f10
extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjectsB;                                    // 0x70dddc
extern int g_NumPathObjects;                                 // 0x70ddd8
extern OBJECT *g_Objects;                                    // 0x715900
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern OBJECT *g_Objects2;                                   // 0x715908
extern OBJECT *g_PathObjects;                                // 0x71590c
extern AREA g_Areas[128];                                    // 0x70dde8
extern int g_NumRegions;                                     // 0x70ede8
extern REGION g_Regions[];                                   // 0x70edf0
#include "blk_items.h"
// Fields of g_MapHeader (0x715698, a MAPHEADER of items.cpp: 0x268 bytes).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698
#define g_NumEvents (*(int *)((char *)&g_MapHeader + 0xb4))  // 0x71574c
struct TRIGGER;
extern TRIGGER *g_Triggers;                                  // 0x8172e0 (triggers.cpp)
#define g_Events (*(char **)&g_Triggers)                     // 0x8172e0, 0x18 bytes each
// The AI of the vehicles: g_VehData.ais (0x818100 + 0xcc08, dialog.h).
struct VEHDATA;
extern VEHDATA g_VehData;                                    // 0x818100 (aiplane.cpp)
#define g_Vehicles ((char *)&g_VehData + 0xcc08)              // 0x824d08, 800 bytes each
extern int g_9f2194;                                         // 0x9f2194
extern int g_DialogVolume;                                   // 0x9f2138
extern LISTENER g_Listener;                                  // 0x9fbaa0
extern OBJECT *g_NearObject;                                 // 0x9d7b30

// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_ForceAnim (*(int *)((char *)&g_Clock + 0x0c))      // 0x7c72c4
int g_ColorFade;                                             // 0x9d7b1c
// The conditions and the commands of the scripts by their names, with the
// count of their arguments (.data 0x63d0c8, the first .data of this file).
SCRIPTCMD g_ScriptConds[] = {                                // 0x63d0c8
    { "previous", (SCRIPTFN)ScPrevious, 0 },
    { "chain", (SCRIPTFN)ScChain, 1 },
    { "link", (SCRIPTFN)ScLink, 2 },
    { "elapse", (SCRIPTFN)ScElapse, 1 },
    { "never", (SCRIPTFN)ScNever, 0 },
    { "past", (SCRIPTFN)ScPast, 1 },
    { "before", (SCRIPTFN)ScBefore, 1 },
    { "ontick", (SCRIPTFN)ScOnTick, 1 },
    { "random", (SCRIPTFN)ScRandom, 1 },
    { "outside", (SCRIPTFN)ScOutside, 0 },
    { "location", (SCRIPTFN)ScLocation, 1 },
    { "area", (SCRIPTFN)ScArea, 1 },
    { "area3D", (SCRIPTFN)ScArea3D, 1 },
    { "squadevent", (SCRIPTFN)ScSquadEvent, 1 },
    { "true", (SCRIPTFN)ScTrue, 1 },
    { "false", (SCRIPTFN)ScFalse, 1 },
    { "eq", (SCRIPTFN)ScEq, 2 },
    { "ne", (SCRIPTFN)ScNe, 2 },
    { "lt", (SCRIPTFN)ScLt, 2 },
    { "gt", (SCRIPTFN)ScGt, 2 },
    { "le", (SCRIPTFN)ScLe, 2 },
    { "ge", (SCRIPTFN)ScGe, 2 },
    { "waveready", (SCRIPTFN)ScWaveReady, 0 },
    { "groupdead", (SCRIPTFN)ScGroupDead, 1 },
    { "groupalive", (SCRIPTFN)ScGroupAlive, 1 },
    { "ssndead", (SCRIPTFN)ScSSNDead, 1 },
    { "ssnalive", (SCRIPTFN)ScSSNAlive, 1 },
    { "ssnwounded", (SCRIPTFN)ScSSNWounded, 1 },
    { "ssnride", (SCRIPTFN)ScSSNRide, 1 },
    { "ssnridessn", (SCRIPTFN)ScSSNRideSSN, 2 },
    { "meride", (SCRIPTFN)ScMeRide, 1 },
    { "event", (SCRIPTFN)ScEvent, 1 },
    { "ssngun", (SCRIPTFN)ScSSNGun, 1 },
    { "ssnloc", (SCRIPTFN)ScSSNLoc, 2 },
    { "ssnarea", (SCRIPTFN)ScSSNArea, 2 },
    { "ssnarea3D", (SCRIPTFN)ScSSNArea3D, 2 },
    { "dooropen", (SCRIPTFN)ScDoorOpen, 1 },
    { "weaponfired", (SCRIPTFN)ScWeaponFired, 1 },
};
SCRIPTCMD g_ScriptCmds[] = {                                 // 0x63d3c0
    { "SSNtoWP", (SCRIPTFN)ScSSNtoWP, 2 },
    { "GtoWP", (SCRIPTFN)ScGtoWP, 2 },
    { "kill", (SCRIPTFN)ScKill, 1 },
    { "remove", (SCRIPTFN)ScRemove, 1 },
    { "killSSN", (SCRIPTFN)ScKillSSN, 1 },
    { "removeSSN", (SCRIPTFN)ScRemoveSSN, 1 },
    { "teleport", (SCRIPTFN)ScTeleport, 2 },
    { "teleSSN", (SCRIPTFN)ScTeleSSN, 2 },
    { "targetfx", (SCRIPTFN)ScTargetFx, 1 },
    { "ammo2tgt", (SCRIPTFN)ScAmmo2Tgt, 2 },
    { "fx2tgt", (SCRIPTFN)ScFx2Tgt, 2 },
    { "ammorain", (SCRIPTFN)ScAmmoRain, 1 },
    { "ammoarea", (SCRIPTFN)ScAmmoArea, 2 },
    { "fxrain", (SCRIPTFN)ScFxRain, 1 },
    { "sound2tgt", (SCRIPTFN)ScSound2Tgt, 2 },
    { "flash", (SCRIPTFN)ScFlash, 0 },
    { "farflash", (SCRIPTFN)ScFarFlash, 0 },
    { "quake", (SCRIPTFN)ScQuake, 1 },
    { "set", (SCRIPTFN)ScSet, 2 },
    { "add", (SCRIPTFN)ScAdd, 2 },
    { "sub", (SCRIPTFN)ScSub, 2 },
    { "inc", (SCRIPTFN)ScInc, 1 },
    { "dec", (SCRIPTFN)ScDec, 1 },
    { "sound", (SCRIPTFN)ScSound, 3 },
    { "nearwave", (SCRIPTFN)ScNearWave, 2 },
    { "wave", (SCRIPTFN)ScWave, 2 },
    { "SSNwave", (SCRIPTFN)ScSSNWave, 3 },
    { "SSNradio", (SCRIPTFN)ScSSNRadio, 2 },
    { "nearanim", (SCRIPTFN)ScNearAnim, 1 },
    { "SS2SSN", (SCRIPTFN)ScSS2SSN, 2 },
    { "nearface", (SCRIPTFN)ScNearFace, 1 },
    { "face", (SCRIPTFN)ScFace, 1 },
    { "anim", (SCRIPTFN)ScAnim, 1 },
    { "forceanim", (SCRIPTFN)ScForceAnim, 1 },
    { "SSNanim", (SCRIPTFN)ScSSNAnim, 2 },
    { "GroupMin", (SCRIPTFN)ScGroupMin, 2 },
    { "GroupMax", (SCRIPTFN)ScGroupMax, 2 },
    { "GroupAtt", (SCRIPTFN)ScGroupAtt, 2 },
    { "GroupSpawn", (SCRIPTFN)ScGroupSpawn, 2 },
    { "GroupHP", (SCRIPTFN)ScGroupHP, 2 },
    { "SSNMin", (SCRIPTFN)ScSSNMin, 2 },
    { "SSNMax", (SCRIPTFN)ScSSNMax, 2 },
    { "SSNAtt", (SCRIPTFN)ScSSNAtt, 2 },
    { "SSNSpawn", (SCRIPTFN)ScSSNSpawn, 2 },
    { "SSNHP", (SCRIPTFN)ScSSNHP, 2 },
    { "report", (SCRIPTFN)ScReport, 1 },
    { "report#", (SCRIPTFN)ScReportN, 2 },
    { "text", (SCRIPTFN)ScText, 1 },
    { "text#", (SCRIPTFN)ScTextN, 2 },
    { "consol", (SCRIPTFN)ScConsol, 1 },
    { "consol#", (SCRIPTFN)ScConsolN, 2 },
    { "opendoors", (SCRIPTFN)ScOpenDoors, 1 },
    { "closedoors", (SCRIPTFN)ScCloseDoors, 1 },
    { "colorfade", (SCRIPTFN)ScColorFade, 1 },
    { "sun", (SCRIPTFN)ScSun, 3 },
    { "sky", (SCRIPTFN)ScSky, 3 },
    { "ground", (SCRIPTFN)ScGround, 3 },
    { "floor", (SCRIPTFN)ScFloor, 3 },
    { "ceiling", (SCRIPTFN)ScCeiling, 3 },
    { "lightning", (SCRIPTFN)ScLightning, 3 },
    { "cloud", (SCRIPTFN)ScCloud, 3 },
    { "fogcolor", (SCRIPTFN)ScFogColor, 3 },
    { "fog", (SCRIPTFN)ScFogColor, 3 },
    { "skyfogcolor", (SCRIPTFN)ScSkyFogColor, 3 },
    { "skyfog", (SCRIPTFN)ScSkyFogColor, 3 },
    { "fov", (SCRIPTFN)ScFov, 1 },
    { "skyspeed", (SCRIPTFN)ScSkySpeed, 1 },
    { "skyheight", (SCRIPTFN)ScSkyHeight, 1 },
    { "fogtype", (SCRIPTFN)ScFogType, 1 },
    { "fogdist", (SCRIPTFN)ScFogDist, 1 },
    { "movefog", (SCRIPTFN)ScMoveFog, 2 },
    { "sunfade", (SCRIPTFN)ScSunFade, 2 },
    { "gain", (SCRIPTFN)ScGain, 3 },
    { "ssnpspd", (SCRIPTFN)ScSSNPSpd, 2 },
    { "ssncspd", (SCRIPTFN)ScSSNCSpd, 2 },
    { "ssnuse", (SCRIPTFN)ScSSNUse, 1 },
    { "ssnrelease", (SCRIPTFN)ScSSNRelease, 1 },
    { "ssn2ssn", (SCRIPTFN)ScSSN2SSN, 2 },
    { "ssnface", (SCRIPTFN)ScSSNFace, 2 },
    { "squadclear", (SCRIPTFN)ScSquadClear, 0 },
    { "ssnturn", (SCRIPTFN)ScSSNTurn, 2 },
    { "ssnguard", (SCRIPTFN)ScSSNGuard, 2 },
    { "blockfire", (SCRIPTFN)ScBlockFire, 2 },
};
// The variables of the scripts (defined below ScriptInit).
extern int g_VarGameOver;
extern int g_VarWin;
extern int g_VarLose;
extern int g_VarHealth;
extern int g_VarMana;
extern int g_VarMove;
extern int g_VarFace;
extern int g_VarSSN;
extern int g_VarNearTSSN;
extern int g_VarNearDist;
extern int g_VarNearType;
extern int g_VarNearSSN;
extern int g_VarNearAtMax;
extern int g_VarNearEDMax;
extern int g_VarNearEDMin;
extern int g_VarNearFlying;
extern int g_VarNearGuard;
extern int g_VarNearBlind;
extern int g_VarNearCoward;
extern int g_VarNearWP;
extern int g_VarNearSubWP;
extern int g_VarNearGroup;
extern int g_VarNearTeam;
extern int g_VarNearMode;
extern int g_VarNearMove;
extern int g_VarNearFace;
extern int g_VarNearHP;
extern int g_VarNearFire;
extern int g_VarDeadDist;
extern int g_VarDeadType;
extern int g_VarDeadSSN;
extern int g_VarDeadMove;
extern int g_VarDeadGroup;
extern int g_VarBadDist;
extern int g_VarBadType;
extern int g_VarBadSSN;
extern int g_VarBadMove;
extern int g_VarBadGroup;
extern int g_VarTSSN;                                        // 0x9d7b20
struct SKYINFO;
extern "C++" SKYINFO g_Sky;                                  // 0xb63320 (sky.h)
#define g_b635d0 (*(int *)((char *)&g_Sky + 0x2b0)) // 0xb635d0, g_Sky.unknown2b0, the wind
extern int g_ScriptResult;
extern SCRIPTSTATE g_ScriptState;
extern int g_9dadbc;
extern int g_RandomValue;
extern int g_SquadA;
extern int g_SquadB;
extern int g_Unknown9d84a8;
// A variable of the scripts by its name (16 bytes).
struct SCRIPTVAR {
    char name[12];
    int *var;                                   // +0x0c
};
int g_NumScriptConds = sizeof(g_ScriptConds) / sizeof(g_ScriptConds[0]); // 0x63da3c
int g_NumScriptCmds = sizeof(g_ScriptCmds) / sizeof(g_ScriptCmds[0]);   // 0x63da40
int g_63da44[1] = { 0 };                                     // 0x63da44, not used

// The variables of the scripts by their names (.data 0x63da48).
SCRIPTVAR g_ScriptVarNames[] = {                             // 0x63da48
    { "result", &g_ScriptResult },
    { "ticks", &g_ScriptState.time },
    { "GameOver", &g_VarGameOver },
    { "Win", &g_VarWin },
    { "Lose", &g_VarLose },
    { "SquadSSN", &g_SquadA },
    { "SquadWho", &g_SquadB },
    { "wind", &g_b635d0 },
    { "NearTSSN", &g_VarNearTSSN },
    { "NearDist", &g_VarNearDist },
    { "NearType", &g_VarNearType },
    { "NearSSN", &g_VarNearSSN },
    { "NearAtMax", &g_VarNearAtMax },
    { "NearEDMax", &g_VarNearEDMax },
    { "NearEDMin", &g_VarNearEDMin },
    { "NearFlying", &g_VarNearFlying },
    { "NearGuard", &g_VarNearGuard },
    { "NearBlind", &g_VarNearBlind },
    { "NearCoward", &g_VarNearCoward },
    { "NearWP", &g_VarNearWP },
    { "NearSubWP", &g_VarNearSubWP },
    { "NearGroup", &g_VarNearGroup },
    { "NearTeam", &g_VarNearTeam },
    { "NearMode", &g_VarNearMode },
    { "NearMove", &g_VarNearMove },
    { "NearFace", &g_VarNearFace },
    { "NearHP", &g_VarNearHP },
    { "NearFire", &g_VarNearFire },
    { "DeadDist", &g_VarDeadDist },
    { "DeadType", &g_VarDeadType },
    { "DeadSSN", &g_VarDeadSSN },
    { "DeadMove", &g_VarDeadMove },
    { "DeadGroup", &g_VarDeadGroup },
    { "BadDist", &g_VarBadDist },
    { "BadType", &g_VarBadType },
    { "BadSSN", &g_VarBadSSN },
    { "BadMove", &g_VarBadMove },
    { "BadGroup", &g_VarBadGroup },
    { "seatbelt", &g_Unknown9d84a8 },
    { "health", &g_VarHealth },
    { "mana", &g_VarMana },
    { "move", &g_VarMove },
    { "face", &g_VarFace },
    { "SSN", &g_VarSSN },
    { "TSSN", &g_VarTSSN },
    { "RND", &g_RandomValue },
};
int g_NumScriptVarNames = sizeof(g_ScriptVarNames) / sizeof(g_ScriptVarNames[0]); // 0x63dd28
unsigned int *g_ScriptCode;                                  // 0x9d7b40
int g_ScriptPaused;                                          // 0x9d84a4
unsigned int *g_ScriptData;                                  // 0x9d7b3c
int g_Unknown9d7b48;                                         // 0x9d7b48
int g_Unknown9d7b68;                                         // 0x9d7b68
unsigned int g_ScriptStrLen;                                 // 0x9d7b80, the used bytes of g_ScriptStrings
char g_ScriptError[0x80];                                    // 0x9d7a98, the first error of the compiler
char g_TokenClass[256];                                      // 0x9d7b94
int g_ScriptNums[0x200];                                     // 0x9d7c94, the numbers of the scripts
unsigned int *g_ScriptEnd;                                   // 0x9d84b0
unsigned int g_ScriptNumCount;                               // 0x9d9d70, the used entries of g_ScriptNums
int g_Unknown9d9d94;                                         // 0x9d9d94
// The file of the mission (links.cpp). Before, this was g_MissionName,
// the title of scores.cpp (0xd0c650): the .wac file of the mission was
// never found and its script did not run.
extern char g_9f1f62[];                                      // 0x9f1f62
extern int g_GameState;                                      // 0x9f3704
int g_Unknown9d84a8;                                         // 0x9d84a8
int g_ScriptResult;                                          // 0x9d9d88
OBJECT *g_NearObject;                                        // 0x9d7b30
int g_SpeechRange;                                           // 0x9d7b38
int g_RandomValue;                                           // 0x9d7b44
int g_SquadA;                                                // 0x9d7b54
int g_SquadB;                                                // 0x9d7b78
int g_ScriptLine;                                            // 0x9d7b7c
int g_SpeechVolume;                                          // 0x9d84b4
int g_SquadIndex;                                            // 0x9d84b8
SCRIPTSTATE g_ScriptState;                                   // 0x9d84c0
void *g_SpeechFile;                                          // 0x9d9d68
int g_SpeechPitch;                                           // 0x9d9d80
void *g_SpeechWave;                                          // 0x9d9d90
void *g_Speech;                                              // 0x9dadc8
OBJECT *g_SpeechObj;                                         // 0x9dadcc
OBJECT *g_SpeechObj2;                                        // 0x9dadd0
// 0x9dadd4..0x9ddc10: the globals between this file's .bss and that of
// serverlog.cpp. Other files use them (srvgame.cpp, gameloop.cpp,
// client.cpp, the menus); they are put here by their address, not proven.
int g_Unknown9dae0c;                                         // 0x9dae0c (gameloop.cpp, srvgame.cpp)
int g_9dae10;                                                // 0x9dae10 (srvgame.cpp, dbf.cpp)
char g_LocalPort[0x20];                                      // 0x9dda70 (client.cpp, the menus; the size: the next global)
char g_9dda90[0x20];                                         // 0x9dda90 (the menus; the size: the next global)

#define RAD2ANGLE 683565275.57643158                // 0x611420, 2^31/pi

// 0x494400: plays the speech of a script with the distance and the pan
// of the object that speaks. snd_Unknown56bba0 has char parameters in
// nlib.h; retail passes ints (it keeps the `and $0xff` of vol & 0xff), as
// missiondlg.cpp does with the same cast.
void ScriptSpeech(void *sound)
{
    int dx, dy, dz;
    int dist;
    int pan;
    int vol;

    if (g_SpeechObj == g_PlayerState.player) {
        dist = 0;
        pan = 0;
    } else {
        dx = g_SpeechObj->pos.x - g_Listener.x;
        dy = g_SpeechObj->pos.y - g_Listener.y;
        dz = g_SpeechObj->pos.z - g_Listener.z;
        dist = Length3(abs(dx), abs(dy), abs(dz));
        if (abs(dx) + abs(dy) < 0x4000)
            pan = 0;
        else
            pan = (unsigned int)(-g_Listener.yaw - (int)(atan2((double)dy, (double)dx) * -RAD2ANGLE)) >> 24;
    }
    vol = SoundVolume(dist, g_SpeechRange, g_SpeechVolume, g_SpeechVolume);
    g_Speech = (void *)((int (*)(int, void *, int, int, int, int))snd_Unknown56bba0)(0, sound, pan, vol >> 8, vol & 0xff, g_SpeechPitch);
}

// 0x4944f0: an object says a sound of the speech bank.
void ScriptSay(char *name, OBJECT *obj)
{
    if (g_Speech) {
        PlaySound3((DFINT)name, &obj->pos, obj);
        return;
    }
    snd_Unknown56ba40(0);
    if (g_SpeechWave)
        fmem_Free(g_SpeechWave);
    g_SpeechWave = 0;
    g_SpeechObj = obj;
    g_SpeechObj2 = obj;
    g_SpeechFile = PickSetSound(name, &g_SpeechPitch, &g_SpeechVolume, &g_SpeechRange);
    ScriptSpeech(g_SpeechFile);
}

// 0x494570: "elapse t": t after the line became true.
int ScElapse(int *t)
{
    if (g_ScriptState.times[g_ScriptLine] != -1
        && g_ScriptState.time - g_ScriptState.times[g_ScriptLine] - *t < 0)
        return 0;
    return 1;
}

// 0x4945a0: "chain t": t after the line before became true, when it
// became true after this one.
int ScChain(int *t)
{
    if (g_ScriptLine < 1)
        return 0;
    if (g_ScriptState.times[g_ScriptLine - 1] == -1)
        return 0;
    if (g_ScriptState.times[g_ScriptLine] - g_ScriptState.times[g_ScriptLine - 1] >= 0)
        return 0;
    return g_ScriptState.time - g_ScriptState.times[g_ScriptLine - 1] - *t >= 0;
}

// 0x4945f0: "previous"
int ScPrevious(void)
{
    int start;

    if (g_ScriptLine < 1)
        return 0;
    start = g_ScriptState.times[g_ScriptLine - 1];
    if (start == -1)
        return 0;
    if (g_ScriptState.times[g_ScriptLine] - start >= 0)
        return 0;
    return g_ScriptState.time - start >= 0;
}

// 0x494630: "link n t": as chain, with the line n lines away.
int ScLink(int *n, int *t)
{
    if (*n + g_ScriptLine < 1)
        return 0;
    if (g_ScriptState.times[*n + g_ScriptLine] == -1)
        return 0;
    if (g_ScriptState.times[g_ScriptLine] - g_ScriptState.times[*n + g_ScriptLine] >= 0)
        return 0;
    return g_ScriptState.time - g_ScriptState.times[*n + g_ScriptLine] - *t >= 0;
}

// 0x494680: "ontick t"
int ScOnTick(int *t)
{
    return !(g_ScriptState.time - *t);
}

// 0x4946a0: "past t"
int ScPast(int *t)
{
    return g_ScriptState.time - *t >= 0;
}

// 0x4946c0: "before t"
int ScBefore(int *t)
{
    return g_ScriptState.time - *t < 0;
}

// 0x4946e0: "outside": the player is not in a vehicle.
int ScOutside(void)
{
    return OBJ_FIELD(g_PlayerState.player, int, 0x234) == 0;
}

// 0x494700: "squadevent id"
int ScSquadEvent(int *id)
{
    int i;

    for (i = 0; i < 4; i++)
        if (g_ScriptState.squadon[i] && g_ScriptState.squadid[i] == *id) {
            g_SquadA = g_ScriptState.squada[i];
            g_SquadB = g_ScriptState.squadb[i];
            g_SquadIndex = i;
            return 1;
        }
    return 0;
}

// 0x494760: "area id": the player is in the area (x and y).
int ScArea(int *id)
{
    AREA *a = g_Areas;
    int i;

    if (*id)
        for (i = 0; i < 128; i++, a++)
            if (a->id == *id) {
                if (g_PlayerState.player->pos.x < a->x1 || g_PlayerState.player->pos.x > a->x2
                    || g_PlayerState.player->pos.y < a->y1)
                    return 0;
                return g_PlayerState.player->pos.y <= a->y2;
            }
    return 0;
}

// 0x4947c0: "area3D id": the player is in the area.
int ScArea3D(int *id)
{
    AREA *a = g_Areas;
    int i;

    if (*id)
        for (i = 0; i < 128; i++, a++)
            if (a->id == *id) {
                if (g_PlayerState.player->pos.x < a->x1 || g_PlayerState.player->pos.x > a->x2
                    || g_PlayerState.player->pos.y < a->y1 || g_PlayerState.player->pos.y > a->y2
                    || g_PlayerState.player->pos.z < a->z1)
                    return 0;
                return g_PlayerState.player->pos.z <= a->z2;
            }
    return 0;
}

// 0x494820: "location id"
int ScLocation(int *id)
{
    return g_PlayerState.location == *id;
}

// 0x494840: "groupdead g"
int ScGroupDead(int *group)
{
    return g_Groups[*group].alive <= 0;
}

// 0x494860: "groupalive g"
int ScGroupAlive(int *group)
{
    return g_Groups[*group].alive > 0;
}

// 0x494880: "ssnloc id loc": the location of an object.
int ScSSNLoc(int *id, int *loc)
{
    OBJECT *obj;
    int id0 = *id;
    int n, i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == id0)
            goto found;
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
        if (obj->pathid == id0)
            goto found;
    return 0;
found:
    n = 0;
    for (i = 0; i < g_NumRegions; i++)
        if (g_Regions[i].type == 5 && obj->pos.x > g_Regions[i].x1 && obj->pos.x < g_Regions[i].x2
            && obj->pos.y > g_Regions[i].y1 && obj->pos.y < g_Regions[i].y2
            && obj->pos.z > g_Regions[i].z1 && obj->pos.z < g_Regions[i].z2)
            n = g_Regions[i].id;
    if (OBJ_FIELD(obj, unsigned int, 0x234))
        n = OBJ_FIELD(g_Objects2[OBJ_FIELD(obj, unsigned int, 0x234) >> 20].def, short, 0x17e);
    return n == *loc;
}

// 0x494960: "ssnarea3D id area"
int ScSSNArea3D(int *id, int *area)
{
    AREA *a = g_Areas;
    OBJECT *obj;
    int n = *id;
    int i;

    int ar = *area;

    if (!n || !ar)
        return 0;
    for (i = 0; i < 128; i++, a++)
        if (a->id == ar)
            goto search;
    return 0;
search:
    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == n)
            goto found;
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
        if (obj->pathid == n)
            goto found;
    return 0;
found:
    if (obj->pos.x < a->x1 || obj->pos.x > a->x2 || obj->pos.y < a->y1
        || obj->pos.y > a->y2 || obj->pos.z < a->z1)
        return 0;
    return obj->pos.z <= a->z2;
}

// 0x494a10: "ssnarea id area"
int ScSSNArea(int *id, int *area)
{
    AREA *a = g_Areas;
    OBJECT *obj;
    int n = *id;
    int i;

    int ar = *area;

    if (!n || !ar)
        return 0;
    for (i = 0; i < 128; i++, a++)
        if (a->id == ar)
            goto search;
    return 0;
search:
    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == n)
            goto found;
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
        if (obj->pathid == n)
            goto found;
    return 0;
found:
    if (obj->pos.x < a->x1 || obj->pos.x > a->x2 || obj->pos.y < a->y1)
        return 0;
    return obj->pos.y <= a->y2;
}

// 0x494ab0: "ssngun id": the person is at a gun.
int ScSSNGun(int *id)
{
    OBJECT *obj;
    int n = *id;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == n) {
            if (!obj->attach || (obj->flags & 4))
                return 0;
            return 1;
        }
    return 0;
}

// 0x494b00: "event n"
int ScEvent(int *n)
{
    if (*n >= g_NumEvents)
        return 0;
    return g_Events[*n * 0x18 + 0x14];
}

// 0x494b30: "meride id": the player rides the vehicle.
int ScMeRide(int *id)
{
    if (!(g_PlayerState.player->flags & 4) && g_PlayerState.player->carrier && g_PlayerState.player->carrier->pathid == *id)
        return 1;
    return 0;
}

// 0x494b60: "ssnride id": a person rides the vehicle.
int ScSSNRide(int *id)
{
    OBJECT *obj;
    int n = *id;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (!(obj->flags & 4) && obj->carrier && obj->carrier->pathid == n)
            return 1;
    return 0;
}

// 0x494bb0: "ssnridessn id id2": the one rides the other.
int ScSSNRideSSN(int *id, int *id2)
{
    OBJECT *obj;
    int n = *id;
    int n2 = *id2;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if ((obj->pathid == n || obj->pathid == n2) && !(obj->flags & 4) && obj->carrier
            && (obj->carrier->pathid == n || obj->carrier->pathid == n2))
            return 1;
    return 0;
}

// 0x494c20: "ssndead id"
int ScSSNDead(int *id)
{
    return !IsAlive(*id);
}

// 0x494c40: "ssnalive id"
int ScSSNAlive(int *id)
{
    return IsAlive(*id);
}

// 0x494c60: "ssnwounded id"
int ScSSNWounded(int *id)
{
    return HalfHealth(*id);
}

// 0x494c80: "dooropen group"
int ScDoorOpen(int *group)
{
    OBJECT *obj;
    int g = *group;
    int i;

    for (i = 0, obj = g_Objects2; i < g_NumObjects2; i++, obj++)
        if (obj->group == g && obj->func22c == DoorUpdate)
            return DoorIsOpen(obj);
    return 0;
}

// 0x494cd0: "true v"
int ScTrue(int *v)
{
    return *v != 0;
}

// 0x494cf0: "false v"
int ScFalse(int *v)
{
    return *v == 0;
}

// 0x494d10: "eq a b"
int ScEq(int *a, int *b)
{
    return *a == *b;
}

// 0x494d30: "ne a b"
int ScNe(int *a, int *b)
{
    return *a != *b;
}

// 0x494d50: "lt a b"
int ScLt(int *a, int *b)
{
    return *a < *b;
}

// 0x494d70: "gt a b"
int ScGt(int *a, int *b)
{
    return *a > *b;
}

// 0x494d90: "le a b"
int ScLe(int *a, int *b)
{
    return *a <= *b;
}

// 0x494db0: "ge a b"
int ScGe(int *a, int *b)
{
    return *a >= *b;
}

// 0x494dd0: "random n": true one time in n.
int ScRandom(int *n)
{
    int r;

#ifdef DFSRC_NOASM
    {
        unsigned int e = dfsrc_rol(g_ScriptState.seed, 9);

        e += (e & 0x80000000u) ? 0x1abb09u : 0;
        g_ScriptState.seed = e;
        r = (int)(unsigned int)(((uint64_t)(e << 16) * (unsigned int)*n) >> 32) + 1;
        g_RandomValue = r;
    }
#else
    __asm {
        push edx
        mov eax, g_ScriptState.seed
        rol eax, 9
        mov edx, eax
        sar edx, 31
        and edx, 0x1abb09
        add eax, edx
        mov edx, n
        mov g_ScriptState.seed, eax
        mov edx, [edx]
        shl eax, 16
        mul edx
        inc edx
        mov r, edx
        mov g_RandomValue, edx
        pop edx
    }
#endif
    return r == 1;
}

// 0x494e20: "never": the line is not true yet.
int ScNever(void)
{
    return g_ScriptState.times[g_ScriptLine] == -1;
}

// 0x494e40: "weaponfired n"
int ScWeaponFired(int *n)
{
    if (*n >= 10)
        return 0;
    return g_ScriptState.fired[*n];
}

// 0x494e60: "waveready": no speech plays.
int ScWaveReady(void)
{
    return g_Speech == 0;
}

// 0x494e70: "squadclear"
int ScSquadClear(void)
{
    int i = g_SquadIndex;

    g_ScriptState.squada[i] = 0;
    g_ScriptState.squadb[i] = 0;
    g_ScriptState.squadid[i] = 0;
    g_ScriptState.squadon[i] = 0;
    g_SquadA = 0;
    g_SquadB = 0;
    return 0;
}

// 0x494eb0: "ssnface id face"
int ScSSNFace(int *id, int *face)
{
    OBJECT *obj;
    FACESTATE *f;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == *id) {
            if (OBJ_FIELD(obj, unsigned short, 0x15c)) {
                f = (FACESTATE *)&GRMINST::all[OBJ_FIELD(obj, unsigned short, 0x15c) & 0x7fff];
                f->face = *face;
                f->time = 80;
            }
            return 0;
        }
    return 1;
}

// 0x494f20: "ssnuse id": the person takes the gun next to it.
int ScSSNUse(int *id)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == *id) {
            if (!obj->attach)
                OBJ_FIELD(obj, int, 0xdc) = TakeNearestGun(obj);
            return 0;
        }
    return 1;
}

// 0x494f80: "ssnguard id on"
int ScSSNGuard(int *id, int *on)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == *id) {
            if (*on)
                obj->info->flags |= 2;
            else
                obj->info->flags &= ~2;
            return 0;
        }
    return 1;
}

// 0x494fe0: "ssnturn id yaw"
int ScSSNTurn(int *id, int *yaw)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == *id) {
            obj->wantyaw = ((90 - *yaw) << 16) / 360 << 16;
            return 0;
        }
    return 1;
}

// 0x495050: "ssn2ssn id node": the persons go to a node.
int ScSSN2SSN(int *id, int *node)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == *id) {
            UnuseNode(obj);
            obj->info->path = 0x7d;
            obj->info->node = *node;
            obj->info->goal = 0;
        }
    return 1;
}

// 0x4950d0: "ssnrelease id": the person leaves its gun.
int ScSSNRelease(int *id)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == *id) {
            if (obj->attach) {
                EwepLeave(obj, obj->attach);
                if (!(obj->flags & 1)) {
                    OBJ_FIELD(obj, int, 0xdc) = 0;
                    obj->weapondef = 0;
                    OBJ_FIELD(obj, short, 0xf4) = 0;
                    OBJ_FIELD(obj, int, 0x170) = 0;
                }
                if (obj->info->path == 0x7d) {
                    obj->info->path = 0;
                    obj->info->mode = 0;
                }
            }
            return 0;
        }
    return 1;
}

// 0x495160: "ssncspd id speed": the speed of a vehicle.
int ScSSNCSpd(int *id, int *speed)
{
    OBJECT *obj;
    VEHMSG msg;
    int n = *id;
    int i;

    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
        if (obj->pathid == n) {
            if (OBJ_FIELD(obj, char *, 0x34)) {
                msg.vehicle = (short)((OBJ_FIELD(obj, char *, 0x34) - g_Vehicles) / 800);
                msg.type = 10;
                msg.unknown04 = 0;
                msg.unknown08 = 0;
                msg.value = *speed;
                msg.unknown10 = 0;
                QueueVehMsg(&msg);
            }
            return 1;
        }
    return 0;
}

// 0x4951f0: "ssnpspd id speed"
int ScSSNPSpd(int *id, int *speed)
{
    OBJECT *obj;
    VEHMSG msg;
    int n = *id;
    int i;

    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
        if (obj->pathid == n) {
            if (OBJ_FIELD(obj, char *, 0x34)) {
                msg.vehicle = (short)((OBJ_FIELD(obj, char *, 0x34) - g_Vehicles) / 800);
                msg.type = 11;
                msg.unknown04 = 0;
                msg.unknown08 = 0;
                msg.value = *speed;
                msg.unknown10 = 0;
                QueueVehMsg(&msg);
            }
            return 1;
        }
    return 0;
}

// 0x495280: "SSNtoWP id wp"
int ScSSNtoWP(int *id, int *wp)
{
    SetObjectPath(*id, *wp, -1);
    return 0;
}

// 0x4952a0: "GtoWP group wp"
int ScGtoWP(int *group, int *wp)
{
    SetGroupPath(*group, *wp, -1);
    return 0;
}

// 0x4952c0: "quake n"
int ScQuake(int *n)
{
    g_Sky.quake = *n * 6;
    return 0;
}

// 0x4952e0: "flash"
int ScFlash(void)
{
    g_Sky.flash = 16;
    return 0;
}

// 0x4952f0: "farflash"
int ScFarFlash(void)
{
    g_Sky.farflash = 32;
    return 0;
}

// 0x495300: "set a b"
int ScSet(int *a, int *b)
{
    return *a = *b;
}

// 0x495310: "add a b"
int ScAdd(int *a, int *b)
{
    return *a += *b;
}

// 0x495330: "sub a b"
int ScSub(int *a, int *b)
{
    if (*a < *b)
        *a = 0;
    else
        *a -= *b;
    return *a;
}

// 0x495360: "inc a"
int ScInc(int *a)
{
    return ++*a;
}

// 0x495370: "dec a"
int ScDec(int *a)
{
    if (*a)
        --*a;
    return *a;
}

// 0x495390: "SS2SSN sound id": a sound at an object.
int ScSS2SSN(int *sound, int *id)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == *id)
            goto found;
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
        if (obj->pathid == *id)
            goto found;
    for (i = 0, obj = g_Objects2; i < g_NumObjects2; i++, obj++)
        if (obj->pathid == *id)
            goto found;
    for (i = 0, obj = g_PathObjects; i < g_NumPathObjects; i++, obj++)
        if (obj->pathid == *id)
            goto found;
    return 1;
found:
    if (g_9f2194)
        PlaySound3(*sound, &obj->pos, obj);
    return 0;
}

// 0x495450: "sound sound range volume"
int ScSound(int *sound, int *range, int *volume)
{
    if (g_9f2194)
        PlayBankSoundEx(*sound, *range << 16, *volume);
    return 0;
}

// 0x495480: "nearanim anim"
int ScNearAnim(int *anim)
{
    if (!g_NearObject)
        return 1;
    g_NearObject->unknown164 = *anim;
    return 0;
}

// 0x4954b0: "anim anim"
int ScAnim(int *anim)
{
    if (!g_PlayerState.player)
        return 1;
    g_PlayerState.player->unknown164 = *anim;
    return 0;
}

// 0x4954e0: "face face"
int ScFace(int *face)
{
    FACESTATE *f;

    if (!g_PlayerState.player)
        return 1;
    if (OBJ_FIELD(g_PlayerState.player, unsigned short, 0x15c)) {
        f = (FACESTATE *)&GRMINST::all[OBJ_FIELD(g_PlayerState.player, unsigned short, 0x15c) & 0x7fff];
        f->face = *face;
        f->time = 80;
    }
    return 0;
}

// 0x495530: "nearface face"
int ScNearFace(int *face)
{
    FACESTATE *f;

    if (!g_NearObject)
        return 1;
    if (OBJ_FIELD(g_NearObject, unsigned short, 0x15c)) {
        f = (FACESTATE *)&GRMINST::all[OBJ_FIELD(g_NearObject, unsigned short, 0x15c) & 0x7fff];
        f->face = *face;
        f->time = 80;
    }
    return 0;
}

// 0x495580: "SSNanim id anim"
int ScSSNAnim(int *id, int *anim)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == *id) {
            obj->unknown164 = *anim;
            return 0;
        }
    return 1;
}

// 0x4955d0: "wave name range": the player says a wave file.
int ScWave(char *name, int *range)
{
    if (!g_PlayerState.player)
        return 1;
    snd_Unknown56ba40(g_Speech);
    if (g_SpeechWave)
        fmem_Free(g_SpeechWave);
    g_SpeechObj = g_PlayerState.player;
    g_SpeechObj2 = g_PlayerState.player;
    g_SpeechWave = wav_Load(name);
    g_SpeechPitch = 0x10000;
    g_SpeechRange = *range << 16;
    g_SpeechVolume = (g_DialogVolume * 210 + 0x80) >> 8;
    if (!g_SpeechWave)
        return 1;
    ScriptSpeech(g_SpeechWave);
    return 0;
}

// 0x495680: "nearwave name range"
int ScNearWave(char *name, int *range)
{
    if (!g_NearObject)
        return 1;
    snd_Unknown56ba40(g_Speech);
    if (g_SpeechWave)
        fmem_Free(g_SpeechWave);
    g_SpeechObj = g_NearObject;
    g_SpeechObj2 = g_NearObject;
    g_SpeechWave = wav_Load(name);
    g_SpeechPitch = 0x10000;
    g_SpeechRange = *range << 16;
    g_SpeechVolume = (g_DialogVolume * 210 + 0x80) >> 8;
    if (!g_SpeechWave)
        return 1;
    ScriptSpeech(g_SpeechWave);
    return 0;
}

// 0x495730: "SSNwave id name range"
int ScSSNWave(int *id, char *name, int *range)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == *id) {
            snd_Unknown56ba40(g_Speech);
            if (g_SpeechWave)
                fmem_Free(g_SpeechWave);
            g_SpeechObj = obj;
            g_SpeechObj2 = obj;
            g_SpeechWave = wav_Load(name);
            g_SpeechRange = *range << 16;
            g_SpeechPitch = 0x10000;
            g_SpeechVolume = (g_DialogVolume * 210 + 0x80) >> 8;
            if (!g_SpeechWave)
                return 1;
            ScriptSpeech(g_SpeechWave);
            return 0;
        }
    return 1;
}

// near: retail pushes the name in each branch and jumps to one call of
// wav_Load; the order of the stores after it.
// 0x495800: "SSNradio id name": a radio message of a person (0: of
// nobody) that the player hears.
// near: retail loads name before the stores of g_SpeechObj in each branch
// and merges only the calls of wav_Load; ours merges the load and the
// push too. Tried: the other order of the two stores (worse).
// Wave 5: the cause is the scratch registers of the second branch
// (found:). Retail has there g_Speech in eax, the player in ecx and name
// in edx (first difference: retail 0x495889 `mov g_Speech,%eax`, ours
// `%ecx`); the first branch has ecx, edx, eax in both. Ours gives the two
// branches the same registers, thus VC6 joins `mov name; push; call`. No
// change from: an inline function for the five statements, the body of
// the second branch in the loop with a goto to the end, the first branch
// at the end through a goto; `if (*id)` with the branches in the other
// order is larger (267 bytes).
int ScSSNRadio(int *id, char *name)
{
    OBJECT *obj = g_Objects;
    int i;

    if (!*id) {
        snd_Unknown56ba40(g_Speech);
        if (g_SpeechWave)
            fmem_Free(g_SpeechWave);
        g_SpeechObj = g_PlayerState.player;
        g_SpeechObj2 = 0;
        g_SpeechWave = wav_Load(name);
    } else {
        for (i = 0; i < g_NumObjects; i++, obj++)
            if (obj->pathid == *id)
                goto found;
        return 1;
found:
        snd_Unknown56ba40(g_Speech);
        if (g_SpeechWave)
            fmem_Free(g_SpeechWave);
        g_SpeechObj = g_PlayerState.player;
        g_SpeechObj2 = obj;
        g_SpeechWave = wav_Load(name);
    }
    g_SpeechRange = 0x640000;
    g_SpeechPitch = 0x10000;
    g_SpeechVolume = (g_DialogVolume * 210 + 0x80) >> 8;
    if (!g_SpeechWave)
        return 1;
    ScriptSpeech(g_SpeechWave);
    return 0;
}

// near: retail keeps 0 in ebx through the function (cmp ebx in place of
// test, and stores of ebx). snd_Unknown56bad0 takes ints here (the cast, as
// in ScriptSpeech). Tried: the early return and one if block (the same).
// 0x495910: the speech of a script in each frame: it ends when its
// object is gone, and follows the object.
int ScriptSpeechUpdate(void)
{
    int dx, dy, dz;
    int dist;
    int pan;
    int vol;

    if (g_Speech) {
        if (!g_SpeechObj || !g_SpeechObj->def || (g_SpeechObj->flags & 4)) {
            snd_Unknown56ba40(g_Speech);
            g_Speech = 0;
            g_SpeechObj = 0;
            g_SpeechObj2 = 0;
        }
        g_Speech = (void *)snd_Unknown56bb80(g_Speech);
        if (!g_Speech) {
            if (g_SpeechWave)
                fmem_Free(g_SpeechWave);
            g_SpeechWave = 0;
            return 0;
        }
        if (g_SpeechObj == g_PlayerState.player) {
            dist = 0;
            pan = 0;
        } else {
            dx = g_SpeechObj->pos.x - g_Listener.x;
            dy = g_SpeechObj->pos.y - g_Listener.y;
            dz = g_SpeechObj->pos.z - g_Listener.z;
            dist = Length3(abs(dx), abs(dy), abs(dz));
            if (abs(dx) + abs(dy) < 0x4000)
                pan = 0;
            else
                pan = (unsigned int)(-g_Listener.yaw - (int)(atan2((double)dy, (double)dx) * -RAD2ANGLE)) >> 24;
        }
        vol = SoundVolume(dist, g_SpeechRange, g_SpeechVolume, g_SpeechVolume);
        ((int (*)(void *, int, int, int, int))snd_Unknown56bad0)(g_Speech, pan, vol >> 8, vol & 0xff, g_SpeechPitch);
    }
    return 0;
}

// 0x495a70: "text text"
int ScText(char *text)
{
    ShowText(text, -1, 0x3a2);
    return 0;
}

// 0x495a90: "text# text n"
int ScTextN(char *text, int *n)
{
    char buf[128];

    sprintf(buf, "%s %i", text, *n);
    ShowText(buf, -1, 0x3a2);
    return 0;
}

// 0x495ad0: "consol text"
int ScConsol(char *text)
{
    Report(text, -1, 0x3a2);
    return 0;
}

// 0x495af0: "consol# text n"
int ScConsolN(char *text, int *n)
{
    char buf[128];

    sprintf(buf, "%s %i", text, *n);
    Report(buf, -1, 0x3a2);
    return 0;
}

// 0x495b30: "report text": a message box; Cancel ends the game.
int ScReport(char *text)
{
    if (ErrorBox(g_hWnd, text, "Script Report", 1) != 1)
        sys_Exit();
    return 0;
}

// 0x495b60: "report# text n"
int ScReportN(char *text, int *n)
{
    char buf[128];

    sprintf(buf, "%s %i", text, *n);
    if (ErrorBox(g_hWnd, buf, "Script Report", 1) != 1)
        sys_Exit();
    return 0;
}

// 0x495bb0: "killSSN id"
int ScKillSSN(int *id)
{
    KillObjectId(*id);
    return 0;
}

// 0x495bd0: "removeSSN id"
int ScRemoveSSN(int *id)
{
    FinishObjectId(*id);
    return 0;
}

// 0x495bf0: "kill group"
int ScKill(int *group)
{
    KillGroup(*group);
    return 0;
}

// 0x495c10: "remove group"
int ScRemove(int *group)
{
    FinishGroup(*group);
    return 0;
}

// 0x495c30: "colorfade t": the time of the colour changes (in seconds).
int ScColorFade(int *t)
{
    g_ColorFade = *t * 62;
    return 0;
}

// 0x495c50: "sun r g b"
int ScSun(int *r, int *g, int *b)
{
    g_Sky.fades[5].color = (((*r << 8) + *g) << 8) + *b;
    StartColorFade(&g_Sky.fades[5], g_ColorFade);
    return 0;
}

// 0x495c90: "sky r g b"
int ScSky(int *r, int *g, int *b)
{
    g_Sky.fades[6].color = (((*r << 8) + *g) << 8) + *b;
    StartColorFade(&g_Sky.fades[6], g_ColorFade);
    return 0;
}

// 0x495cd0: "gain r g b"
int ScGain(int *r, int *g, int *b)
{
    g_Sky.fades[8].color = (((*r << 8) + *g) << 8) + *b;
    StartColorFade(&g_Sky.fades[8], g_ColorFade);
    return 0;
}

// 0x495d10: "ground r g b"
int ScGround(int *r, int *g, int *b)
{
    g_Sky.fades[7].color = (((*r << 8) + *g) << 8) + *b;
    StartColorFade(&g_Sky.fades[7], g_ColorFade);
    return 0;
}

// 0x495d50: "cloud r g b"
int ScCloud(int *r, int *g, int *b)
{
    g_Sky.fades[1].color = (((*r << 8) + *g) << 8) + *b;
    StartColorFade(&g_Sky.fades[1], g_ColorFade);
    return 0;
}

// 0x495d90: "ceiling r g b"
int ScCeiling(int *r, int *g, int *b)
{
    g_Sky.fades[0].color = (((*r << 8) + *g) << 8) + *b;
    StartColorFade(&g_Sky.fades[0], g_ColorFade);
    return 0;
}

// 0x495dd0: "floor r g b"
int ScFloor(int *r, int *g, int *b)
{
    g_Sky.fades[2].color = (((*r << 8) + *g) << 8) + *b;
    StartColorFade(&g_Sky.fades[2], g_ColorFade);
    return 0;
}

// 0x495e10: "lightning r g b"
int ScLightning(int *r, int *g, int *b)
{
    g_Sky.lightning = (((*r << 8) + *g) << 8) + *b;
    return 0;
}

// 0x495e40: "fogcolor r g b" and "fog r g b"
int ScFogColor(int *r, int *g, int *b)
{
    g_Sky.fades[3].color = (((*r << 8) + *g) << 8) + *b;
    StartColorFade(&g_Sky.fades[3], g_ColorFade);
    return 0;
}

// 0x495e80: "skyfogcolor r g b" and "skyfog r g b"
int ScSkyFogColor(int *r, int *g, int *b)
{
    g_Sky.fades[4].color = (((*r << 8) + *g) << 8) + *b;
    StartColorFade(&g_Sky.fades[4], g_ColorFade);
    return 0;
}

// 0x495ec0: "fov v"
int ScFov(int *v)
{
    g_Sky.fov = *v << 16;
    return 0;
}

// 0x495ee0: "skyspeed v"
int ScSkySpeed(int *v)
{
    g_Sky.skyspeed = *v << 10;
    return 0;
}

// 0x495f00: "skyheight v"
int ScSkyHeight(int *v)
{
    g_Sky.skyheight = *v << 16;
    return 0;
}

// 0x495f20: "fogtype v"
int ScFogType(int *v)
{
    g_Sky.fogmode = *v;
    SetGameFog(0.5f, g_Sky.fogdist * (1.0f / 65536.0f), g_Sky.fogmode);
    return 0;
}

// 0x495f50: "sunfade v t"
int ScSunFade(int *v, int *t)
{
    int want = *v << 16;
    int time = *t * 62;

    if (!time)
        time = 1;
    if (want > 0x640000)
        want = 0x640000;
    g_Sky.sunfadewant = want;
    g_Sky.sunfadestep = abs((time >> 1) - g_Sky.sunfade + want) / time;
    return 0;
}

// 0x495fb0: "movefog v t"
int ScMoveFog(int *v, int *t)
{
    int want = *v << 16;
    int time = *t * 62;

    if (want > g_Sky.fogdistmax)
        want = g_Sky.fogdistmax;
    if (want < 0x20000)
        want = 0x20000;
    if (!time)
        time = 1;
    g_Sky.fogdistwant = want;
    g_Sky.fogdiststep = abs((time >> 1) - g_Sky.fogdist + want) / time;
    return 0;
}

// 0x496020: "fogdist v"
int ScFogDist(int *v)
{
    int want = *v << 16;

    if (want > g_Sky.fogdistmax)
        want = g_Sky.fogdistmax;
    if (want < 0x20000)
        want = 0x20000;
    g_Sky.fogdistwant = want;
    g_Sky.fogdiststep = abs(want - g_Sky.fogdist);
    return 0;
}

// 0x496060: "SSNMin id v"
int ScSSNMin(int *id, int *v)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == *id) {
            if (obj->info)
                OBJ_FIELD(obj->info, int, 0xa8) = *v << 16;
            return 0;
        }
    return 1;
}

// 0x4960b0: "SSNSpawn id v"
int ScSSNSpawn(int *id, int *v)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == *id) {
            OBJ_FIELD(obj, short, 0x206) = *v;
            return 0;
        }
    return 1;
}

// 0x496100: "GroupSpawn group v"
int ScGroupSpawn(int *group, int *v)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->group == *group)
            OBJ_FIELD(obj, short, 0x206) = *v;
    return 1;
}

// 0x496160: "GroupHP group v"
int ScGroupHP(int *group, int *v)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->group == *group)
            obj->health = *v;
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
        if (obj->group == *group)
            obj->health = *v;
    for (i = 0, obj = g_Objects2; i < g_NumObjects2; i++, obj++)
        if (obj->group == *group)
            obj->health = *v;
    return 1;
}

// near: registers (the object and the counter of the loops swap eax and
// ecx).
// 0x496210: "SSNHP id v". Each loop has its own store and return: VC6
// joins the three.
int ScSSNHP(int *id, int *v)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == *id) {
            obj->health = *v;
            return 0;
        }
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
        if (obj->pathid == *id) {
            obj->health = *v;
            return 0;
        }
    for (i = 0, obj = g_Objects2; i < g_NumObjects2; i++, obj++)
        if (obj->pathid == *id) {
            obj->health = *v;
            return 0;
        }
    return 1;
}

// 0x4962a0: "blockfire n on"
int ScBlockFire(int *n, int *on)
{
    if (*n >= 10)
        return 0;
    g_ScriptState.blockfire[*n] = *on != 0;
    return 1;
}

// 0x4962d0: "SSNMax id v"
int ScSSNMax(int *id, int *v)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == *id) {
            if (obj->info)
                OBJ_FIELD(obj->info, int, 0xac) = *v << 16;
            return 0;
        }
    return 1;
}

// 0x496320: "SSNAtt id v"
int ScSSNAtt(int *id, int *v)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->pathid == *id) {
            if (obj->info)
                OBJ_FIELD(obj->info, int, 0xa4) = *v << 16;
            return 0;
        }
    return 1;
}

// 0x496370: "GroupMin group v"
int ScGroupMin(int *group, int *v)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->group == *group && obj->info)
            OBJ_FIELD(obj->info, int, 0xa8) = *v << 16;
    return 0;
}

// 0x4963d0: "GroupMax group v"
int ScGroupMax(int *group, int *v)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->group == *group && obj->info)
            OBJ_FIELD(obj->info, int, 0xac) = *v << 16;
    return 0;
}

// 0x496430: "GroupAtt group v"
int ScGroupAtt(int *group, int *v)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->group == *group && obj->info)
            OBJ_FIELD(obj->info, int, 0xa4) = *v << 16;
    return 0;
}

// 0x496490: "opendoors group"
int ScOpenDoors(int *group)
{
    OBJECT *obj;
    int g = *group;
    int i;

    for (i = 0, obj = g_Objects2; i < g_NumObjects2; i++, obj++)
        if (obj->group == g && obj->func22c == DoorUpdate)
            DoorUpdate(obj, 7, 0);
    return 0;
}

// 0x4964f0: "closedoors group"
int ScCloseDoors(int *group)
{
    OBJECT *obj;
    int g = *group;
    int i;

    for (i = 0, obj = g_Objects2; i < g_NumObjects2; i++, obj++)
        if (obj->group == g && obj->func22c == DoorUpdate)
            DoorUpdate(obj, 8, 0);
    return 0;
}

// 0x496550: "teleport a b"
int ScTeleport(int *a, int *b)
{
    MoveGroupToMarker(*a, *b);
    return 0;
}

// 0x496570: "teleSSN a b"
int ScTeleSSN(int *a, int *b)
{
    MoveObjectToMarker(*a, *b);
    return 0;
}

// 0x496590: "targetfx a"
int ScTargetFx(int *a)
{
    StartEffectObjects(*a);
    return 0;
}

// The target of a script number (a path object of the kind 0x17c8).
static inline OBJECT *FindTarget(int id)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_PathObjects; i < g_NumPathObjects; i++, obj++)
        if (obj->def && obj->def->kind == 0x17c8 && obj->speed == id)
            return obj;
    return 0;
}

// 0x4965b0: "sound2tgt sound tgt"
int ScSound2Tgt(int *sound, int *tgt)
{
    OBJECT *obj = FindTarget(*tgt);

    if (!obj)
        return 1;
    if (!*sound)
        return 1;
    PlaySound3(*sound, &obj->pos, obj);
    return 0;
}

// 0x496630: "ammorain ammo": a round falls next to the player.
int ScAmmoRain(int *ammo)
{
    PLACE pl;
    unsigned int r;

    if (!*ammo)
        return 1;
#ifdef DFSRC_NOASM
    {
        unsigned int e = dfsrc_rol(g_ScriptState.seed, 9);

        g_ScriptState.seed = e + ((e & 0x80000000u) ? 0x1abb09u : 0);
    }
#else
    __asm {
        push edx
        mov eax, g_ScriptState.seed
        rol eax, 9
        mov edx, eax
        sar edx, 31
        and edx, 0x1abb09
        add eax, edx
        mov edx, ammo
        mov g_ScriptState.seed, eax
        pop edx
    }
#endif
    r = g_ScriptState.seed;
    pl.angle.x = 0;
    pl.angle.y = 0xc0000040;
    pl.pos.x = g_PlayerState.player->pos.x + ((int)(r << 8) >> 15) * 25;
    pl.pos.y = g_PlayerState.player->pos.y + ((int)(r << 16) >> 15) * 25;
    pl.pos.z = g_PlayerState.player->pos.z + ((r & 0xffffff00) + 0x30000) * 10;
    ShotEffects(&pl, g_PlayerState.player, *ammo);
    return 0;
}

// near: retail adds the offsets into the registers of x1 and y1.
// 0x4966e0: "ammoarea ammo area": a round falls in the area.
// near: registers: retail adds w to x in place (add %ecx,%edi); ours adds x
// into w (the order of the locals and x = x + w give the same).
int ScAmmoArea(int *ammo, int *area)
{
    AREA *a = g_Areas;
    PLACE pl;
    int i;
    int x, y, w, h, d;

    if (*ammo) {
        i = 0;
        while (i < 128) {
            if (a->id != *area) {
                i++, a++;
            } else {
                w = a->x2;              // dead stores: retail loads x2 and y2 first
                x = a->x1;
                h = a->y2;
                y = a->y1;
                w = a->x2 - x;
                h = a->y2 - y;
                w = FixedMul(w, Random());
                h = FixedMul(h, Random());
                x += w;
                y += h;
                pl.angle.x = 0;
                pl.angle.y = 0xc0000040;
                pl.pos.x = x;
                pl.pos.y = y;
                pl.pos.z = a->z1 + 0x1900000;
                d = FixedMul(0x320000, Random());
                pl.pos.z = DropHeight(&pl.pos, 0, 0, 0) + d + 0xc80000;
                ShotEffects(&pl, 0, *ammo);
                return 0;
            }
        }
    }
    return 1;
}

// 0x4967d0: "fxrain fx": a particle effect next to the player.
int ScFxRain(int *fx)
{
    PARTICLE p;

    if (!*fx)
        return 1;
    memset(&p, 0, sizeof(p));
#ifdef DFSRC_NOASM
    {
        unsigned int e = dfsrc_rol(g_ScriptState.seed, 9);

        g_ScriptState.seed = e + ((e & 0x80000000u) ? 0x1abb09u : 0);
    }
#else
    __asm {
        push edx
        mov eax, g_ScriptState.seed
        rol eax, 9
        mov edx, eax
        sar edx, 31
        and edx, 0x1abb09
        add eax, edx
        mov edx, fx
        mov g_ScriptState.seed, eax
        pop edx
    }
#endif
    p.particle = *fx;
    p.pos.x = g_PlayerState.player->pos.x + ((int)g_ScriptState.seed >> 16) * 6;
    p.pos.y = g_PlayerState.player->pos.y + ((int)(g_ScriptState.seed << 16) >> 16) * 6;
    p.pos.z = g_PlayerState.player->pos.z + 0x80000;
    p.type = 1;
    p.target = g_PlayerState.player;
    p.dir.x = 0;
    p.dir.y = 0;
    p.dir.z = -0x8000;
    p.unknown08 = 0;
    SpawnParticle(&p, 0);
    return 0;
}

// near: the order of the loads and stores of p.particle and p.pos (retail
// stores p.particle after two loads of the position). The two cosines are
// an array: thus VC6 puts sy and sp (not the cosines) in the home slots of
// fx and tgt, as retail. Tried: the four statements in other orders, the
// position field by field. Wave 5 (first difference: retail 0x496942
// `mov (%esi),%edx; mov 0x4(%esi),%eax` before the store of p.particle):
// all 24 orders of the four statements, an inline function for them
// (with the arguments in the two orders), locals for *fx and for
// &obj->pos: the same code as now. A VECTOR local for the position gives
// three loads first, but with esi for *fx.
// Wave 6: no change from: the position field by field, memcpy,
// obj->place.pos, an inline helper with pointers; target before type and
// a VECTOR temporary give more differences.
// 0x4968a0: "fx2tgt fx tgt": a particle effect at a target, in its
// direction.
int ScFx2Tgt(int *fx, int *tgt)
{
    OBJECT *obj = FindTarget(*tgt);
    PARTICLE p;
    int sp, sy;
    int c[2];

    if (!obj)
        return 1;
    if (!*fx)
        return 1;
    memset(&p, 0, sizeof(p));
    SinCos(obj->yaw, &sy, &c[0]);
    SinCos(obj->pitch, &sp, &c[1]);
    p.particle = *fx;
    p.pos = obj->pos;
    p.type = 1;
    p.target = g_PlayerState.player;
    p.dir.x = FixedMul22(c[0], c[1]) >> 6;
    p.dir.y = FixedMul22(sy, c[1]) >> 6;
    p.dir.z = sp >> 6;
    p.unknown08 = 0;
    SpawnParticle(&p, 0);
    return 0;
}

// 0x4969c0: "ammo2tgt ammo tgt": a round from a target.
int ScAmmo2Tgt(int *ammo, int *tgt)
{
    OBJECT *obj = FindTarget(*tgt);
    PLACE pl;

    if (!obj)
        return 1;
    if (!*ammo)
        return 1;
    pl.angle.x = obj->angle.x;
    pl.angle.y = obj->angle.y;
    pl.pos.x = obj->pos.x;
    pl.pos.y = obj->pos.y;
    pl.pos.z = obj->pos.z;
    ShotEffects(&pl, obj, *ammo);
    return 0;
}

// 0x496a70: "forceanim anim"
int ScForceAnim(int *anim)
{
    char buf[128];

    if (!*anim)
        sprintf(buf, "force anim OFF");
    else
        sprintf(buf, "force anim_%s", AnimName(*anim));
    Report(buf, -1, 0x3a2);
    g_ForceAnim = *anim;
    return 0;
}

// 0x496ae0: copies the state of the scripts to a save game.
void ScriptSave(SCRIPTSTATE *s)
{
    *s = g_ScriptState;
}

// 0x496b00: the state of the scripts from a save game.
void ScriptLoad(SCRIPTSTATE *s)
{
    g_ScriptState = *s;
}

// A script file: it compiles the text of the file to the code.
static inline void LoadScriptFile(char *name, unsigned int **code, unsigned int *data)
{
    int size;
    char *text;
    int n;

    if (!file_ExistsEx(name))
        return;
    size = file_RawLoaderEx(name, 0);
    if (size == -1)
        return;
    text = (char *)fmem_TempAlloc(size);
    if (!text)
        return;
    n = file_RawLoaderEx(name, text);
    if (!n)
        return;
    ScriptCompile(name, code, data, text, n);
    fmem_TempFree(text);
}

// The stores of 7 come after the first store of 5 in the source: VC6 moves
// them to the front (the value in al), and thus keeps 5 in dl.
// 0x496b20: loads the scripts of the mission: game.wac, then the .wac
// file of the mission; and runs them one time.
int ScriptInit(void)
{
    char name[32];
    unsigned int *code;
    unsigned int *data;
    int i;

    if (g_SpeechWave)
        fmem_Free(g_SpeechWave);
    g_SpeechWave = 0;
    g_Speech = 0;
    g_SpeechObj = 0;
    g_SpeechObj2 = 0;
    g_Unknown9d84a8 = 0;
    if (g_ScriptCode)
        fmem_Free(g_ScriptCode);
    memset(g_TokenClass, 0, sizeof(g_TokenClass));
    g_ScriptCode = 0;
    g_TokenClass[0x0e] = 8;
    g_TokenClass[0x0d] = 8;
    g_TokenClass[0x72] = 5;
    g_TokenClass[0x73] = 7;
    g_TokenClass[0x17] = 7;
    g_TokenClass[0x76] = 7;
    g_TokenClass[0x59] = 7;
    g_TokenClass[0x5a] = 7;
    g_TokenClass[0x5b] = 7;
    g_TokenClass[0x5c] = 7;
    g_TokenClass[0x58] = 7;
    g_TokenClass[0x4d] = 7;
    g_TokenClass[0x4e] = 7;
    g_TokenClass[0x4f] = 7;
    g_TokenClass[0x50] = 7;
    g_TokenClass[0x15] = 3;
    g_TokenClass[0x16] = 8;
    g_TokenClass[0x18] = 8;
    g_TokenClass[0x19] = 3;
    g_TokenClass[0x1a] = 1;
    g_TokenClass[0x1b] = 1;
    g_TokenClass[0x1c] = 8;
    g_TokenClass[0x1d] = 1;
    g_TokenClass[0x02] = 8;
    g_TokenClass[0x55] = 8;
    g_TokenClass[0x1e] = 8;
    g_TokenClass[0x48] = 8;
    g_TokenClass[0x46] = 8;
    g_TokenClass[0x10] = 5;
    g_TokenClass[0x01] = 1;
    g_TokenClass[0x0f] = 3;
    g_TokenClass[0x03] = 6;
    g_TokenClass[0x74] = 3;
    g_TokenClass[0x75] = 3;
    g_TokenClass[0x63] = 4;
    g_TokenClass[0x11] = 4;
    g_TokenClass[0x12] = 4;
    g_TokenClass[0x13] = 4;
    g_TokenClass[0x14] = 4;
    g_TokenClass[0x56] = 5;
    g_TokenClass[0x45] = 1;
    g_TokenClass[0x57] = 6;
    g_TokenClass[0x66] = 2;
    g_TokenClass[0x67] = 2;
    g_TokenClass[0x6c] = 2;
    g_TokenClass[0x6d] = 6;
    g_ScriptError[0] = 0;
    g_ScriptCode = (unsigned int *)fmem_AllocNamed(0x4000, 0x10, 0, "WacScript");
    code = g_ScriptCode;
    g_ScriptData = g_ScriptCode ? g_ScriptCode + 0xff4 : 0;
    g_ScriptLine = 0;
    g_ScriptStrLen = 0;
    g_ScriptNums[0] = 0;
    g_ScriptNumCount = 1;
    data = g_ScriptData;
    LoadScriptFile("game.wac", &code, data);
    strcpy(name, g_9f1f62);
    SetExtension(name, "wac");
    LoadScriptFile(name, &code, g_ScriptData);
    *code++ = 0x78787878;
    g_ScriptEnd = code;
    g_Unknown9d7b48 = g_ScriptLine;
    g_Unknown9d9d94 = g_ScriptNumCount;
    g_Unknown9d7b68 = g_ScriptStrLen;
    memset(g_ScriptState.vars, 0, sizeof(g_ScriptState.vars));
    memset(g_ScriptState.times, -1, sizeof(g_ScriptState.times));
    if (g_GameState != 8)
        memset(g_ScriptState.gvars, 0, sizeof(g_ScriptState.gvars));
    g_ForceAnim = 0;
    g_ScriptPaused = 0;
    g_ScriptState.unknown1894 = -1;
    g_ScriptState.time = -1;
    g_ScriptState.seed = 0x12333333;
    g_ColorFade = 0;
    for (i = 0; i < 10; i++) {
        g_ScriptState.fired[i] = 0;
        g_ScriptState.blockfire[i] = 0;
    }
    g_SquadA = 0;
    g_SquadB = 0;
    g_SquadIndex = 0;
    for (i = 0; i < 4; i++) {
        g_ScriptState.squadon[i] = 0;
        g_ScriptState.squada[i] = 0;
        g_ScriptState.squadb[i] = 0;
        g_ScriptState.squadid[i] = 0;
    }
    ScriptTick();
    return 0;
}

char g_ScriptStrings[0x1010];                                // 0x9d9dac, the texts of the scripts

// The first error of the compiler, with the name of the file and the line.
#define SCRIPTERROR(msg) \
    if (!g_ScriptError[0]) \
        sprintf(g_ScriptError, "%s (%d) %s", name, line, msg)

// The number that is the argument of a command: the index of its entry in
// g_ScriptNums (one entry for each value).
#define SCRIPTNUM() \
    v = g_ScriptNums[g_ScriptNumCount]; \
    for (j = 0; j <= g_ScriptNumCount; j++) \
        if (g_ScriptNums[j] == v) \
            break; \
    if (j == g_ScriptNumCount) \
        g_ScriptNumCount++; \
    if (g_ScriptNumCount >= 0x200) { \
        SCRIPTERROR("Out of num space"); \
        g_ScriptNumCount--; \
    } \
    *out = (unsigned int)&g_ScriptNums[j]

// near: registers (retail keeps the name in memory and the code pointer
// in ebx while it reads the arguments; ours keeps the name in ebx), thus
// VC6 does not join the tails of the error messages (169 bytes more).
// Retail jumps from "Unknown '%s'" into the code of an argument with ebx
// = j (docs/RETAIL_BUGS.md); this source goes to the next word.
// 0x496f00: compiles the text of a script file (.wac) to the code that
// ScriptRun runs: IF, THEN, ELSE, ENDIF, AND, OR, XOR, NOT, the conditions
// and the commands, and their arguments (the variables by name, M#, V#, G#,
// the effects, the faces, the sound sets, the animations, the ammunition,
// the texts and the numbers). It returns 1 when the code is full.
int ScriptCompile(char *name, unsigned int **code, unsigned int *limit, char *text, int size)
{
    int line;
    unsigned int *out;
    char *p;
    int nargs;
    char negate;
    int depth;
    int cond;
    char comb;
    char *end;
    int tok;
    int v;
    unsigned int i;
    unsigned int j;
    int k;
    char c;
    char buf[72];
    char cmd[80];
    char msg[128];
    unsigned int *ifpos[50];
    int ifline[50];

    out = *code;
    end = text + size;
    line = 1;
    cond = 0;
    comb = 0;
    negate = 0;
    depth = 0;
    nargs = 0;
    for (p = text; p < end; ) {
        if (out <= limit) {
            c = *p++;
            if (c == '\r') {
                line++;
            } else if (c > ' ' && c != ',' && c != '(' && c != ')') {
                if (c != ';' && c != '/') {
                    i = 0;
                    if (c == '"') {
                        while (i < 64) {
                            if (p >= end)
                                break;
                            buf[i++] = c;
                            c = *p;
                            if (c == '"') {
                                p++;
                                break;
                            }
                            if (c < ' ')
                                break;
                            p++;
                        }
                    } else {
                        while (i < 64) {
                            if (p > end)
                                break;
                            if (c > '`')
                                c -= 0x20;
                            buf[i++] = c;
                            c = *p;
                            if (c <= ' ' || c == ',' || c == ';' || c == '/' || c == ')' || c == '(')
                                break;
                            p++;
                        }
                    }
                    buf[i] = '-';
                    buf[i + 1] = '-';
                    buf[i + 2] = '-';
                    tok = (((((buf[0] << 8) + buf[1]) << 8) + buf[2]) << 8) + buf[3];
                    buf[i] = 0;
                    while (nargs) {
                        for (j = 0; j < (unsigned int)g_NumScriptVarNames; j++)
                            if (!_stricmp(g_ScriptVarNames[j].name, buf)) {
                                *out = (unsigned int)g_ScriptVarNames[j].var;
                                goto arg;
                            }
                        if (buf[0] == 'M' && buf[1] >= '0' && buf[1] <= '9') {
                            *out = (unsigned int)GetMusicVar(atoi(&buf[1]));
                            if (!*out)
                                *out = (unsigned int)&g_9dadbc;
                            goto arg;
                        } else if (buf[0] == 'V' && buf[1] >= '0' && buf[1] <= '9') {
                            k = atoi(&buf[1]);
                            if (k >= 0x100) {
                                SCRIPTERROR("V# too big");
                                k = 0xff;
                            }
                            *out = (unsigned int)&g_ScriptState.vars[k];
                            goto arg;
                        } else if (buf[0] == 'G' && buf[1] >= '0' && buf[1] <= '9') {
                            k = atoi(&buf[1]);
                            if (k >= 0x100) {
                                SCRIPTERROR("G# too big");
                                k = 0xff;
                            }
                            *out = (unsigned int)&g_ScriptState.gvars[k];
                            goto arg;
                        } else if (buf[0] == 'E' && buf[1] == 'F' && buf[2] == 'F') {
                            g_ScriptNums[g_ScriptNumCount] = FindParticle(buf);
                            if (!g_ScriptNums[g_ScriptNumCount]) {
                                SCRIPTERROR("Unknown effect");
                                g_ScriptNums[g_ScriptNumCount] = 0;
                            }
                            goto num;
                        } else if (buf[0] == 'F' && buf[1] == 'X' && buf[2] == '_') {
                            g_ScriptNums[g_ScriptNumCount] = FindParticle(&buf[3]);
                            if (!g_ScriptNums[g_ScriptNumCount]) {
                                SCRIPTERROR("Unknown FX_");
                                g_ScriptNums[g_ScriptNumCount] = 0;
                            }
                            goto num;
                        } else if (buf[0] == 'F' && buf[1] == 'A' && buf[2] == 'C') {
                            g_ScriptNums[g_ScriptNumCount] = FindBlendMode(&buf[5]);
                            if (g_ScriptNums[g_ScriptNumCount] == -1) {
                                SCRIPTERROR("Unknown face expression");
                                g_ScriptNums[g_ScriptNumCount] = 0;
                            }
                            goto num;
                        } else if (buf[0] == 'S') {
                            k = 1;
                            if (buf[1] == 'S' && buf[2] == '_')
                                k = 3;
                            g_ScriptNums[g_ScriptNumCount] = FindSoundSet(&buf[k], g_SoundBank);
                            if (!g_ScriptNums[g_ScriptNumCount])
                                g_ScriptNums[g_ScriptNumCount] = FindSoundSet(&buf[k], g_SoundBank2);
                            if (!g_ScriptNums[g_ScriptNumCount]) {
                                SCRIPTERROR("Unknown Soundset");
                                g_ScriptNums[g_ScriptNumCount] = 0;
                            }
                            goto num;
                        } else if (buf[0] == 'A' && buf[1] == 'N' && buf[2] == 'I') {
                            g_ScriptNums[g_ScriptNumCount] = AnimId(buf);
                            if (g_ScriptNums[g_ScriptNumCount] == -1) {
                                SCRIPTERROR("Unknown anim_???");
                                g_ScriptNums[g_ScriptNumCount] = 0;
                            }
                            goto num;
                        } else if (buf[0] == 'A' && buf[1] == 'M' && buf[2] == 'M') {
                            g_ScriptNums[g_ScriptNumCount] = FindAmmoDef(&buf[5]);
                            if (!g_ScriptNums[g_ScriptNumCount]) {
                                SCRIPTERROR("Unknown ammo_???");
                                g_ScriptNums[g_ScriptNumCount] = 0;
                            }
                            goto num;
                        } else if (buf[0] == '"') {
                            k = g_ScriptStrLen;
                            for (char *s = &buf[1]; *s; s++) {
                                g_ScriptStrings[g_ScriptStrLen] = *s;
                                if (g_ScriptStrLen < 0x100f)
                                    g_ScriptStrLen++;
                            }
                            g_ScriptStrings[g_ScriptStrLen] = 0;
                            if (g_ScriptStrLen < 0x100f)
                                g_ScriptStrLen++;
                            if (g_ScriptStrLen >= 0x1000)
                                SCRIPTERROR("Out of string space");
                            *out = (unsigned int)&g_ScriptStrings[k];
                            goto arg;
                        } else if ((buf[0] >= '0' && buf[0] <= '9') || buf[0] == '-') {
                            g_ScriptNums[g_ScriptNumCount] = atoi(buf);
                        num:
                            SCRIPTNUM();
                            goto arg;
                        }
                        sprintf(msg, "%s is missing parameter", cmd);
                        SCRIPTERROR(msg);
                        SCRIPTERROR("Missing Parameter");
                        *out++ = (unsigned int)&g_9dadbc;
                        nargs--;
                    }
                    switch (tok) {
                    case 'ELSE':
                        if (cond) {
                            SCRIPTERROR("ELSE before THEN");
                            break;
                        }
                        *out++ = 'E' << 24;
                        if (!depth) {
                            SCRIPTERROR("ELSE without IF");
                            break;
                        }
                        depth--;
                        *ifpos[depth] |= out - g_ScriptCode;
                        ifpos[depth] = out - 1;
                        ifline[depth] = line;
                        depth++;
                        break;
                    case 'AND-':
                        if (comb || negate) {
                            SCRIPTERROR("Unexpected AND");
                            break;
                        }
                        comb = 'A';
                        break;
                    case 'ENDI':
                        if (!depth) {
                            SCRIPTERROR("Unexpected ENDIF");
                            break;
                        }
                        depth--;
                        *ifpos[depth] |= out - g_ScriptCode;
                        break;
                    case 'IF--':
                        if (cond) {
                            SCRIPTERROR("Unexpected IF");
                            break;
                        }
                        *out++ = g_ScriptLine + ('I' << 24);
                        cond = 1;
                        if (++g_ScriptLine >= 0x400)
                            SCRIPTERROR("Out of IF space");
                        break;
                    case 'NOT-':
                        if (negate) {
                            SCRIPTERROR("Unexpected NOT");
                            break;
                        }
                        negate = (char)0x80;
                        break;
                    default:
                        for (j = 0; j < (unsigned int)g_NumScriptConds; j++)
                            if (!_stricmp(g_ScriptConds[j].name, buf)) {
                                strcpy(cmd, buf);
                                nargs = g_ScriptConds[j].nargs;
                                *out++ = ((((comb + (unsigned char)negate) << 8) + nargs) << 16) + j;
                                comb = 0;
                                negate = 0;
                                goto next;
                            }
                        for (j = 0; j < (unsigned int)g_NumScriptCmds; j++)
                            if (!_stricmp(g_ScriptCmds[j].name, buf)) {
                                strcpy(cmd, buf);
                                nargs = g_ScriptCmds[j].nargs;
                                *out++ = ((((comb + (unsigned char)negate) << 8) + nargs) << 16) + j + 0x8000;
                                comb = 0;
                                negate = 0;
                                goto next;
                            }
                        sprintf(msg, "Unknown '%s'", buf);
                        SCRIPTERROR(msg);
                        break;
                    case 'XOR-':
                        if (comb || negate) {
                            SCRIPTERROR("Unexpected XOR");
                            break;
                        }
                        comb = 'X';
                        break;
                    case 'THEN':
                        if (!cond || negate) {
                            SCRIPTERROR("THEN without IF");
                            break;
                        }
                        ifpos[depth] = out;
                        *out++ = 'T' << 24;
                        ifline[depth] = line;
                        depth++;
                        cond = 0;
                        break;
                    case 'OR--':
                        if (comb || negate) {
                            SCRIPTERROR("Unexpected OR");
                            break;
                        }
                        comb = 'O';
                        break;
                    }
                    continue;
                arg:
                    out++;
                    nargs--;
                next:
                    ;
                } else {
                    while (*p != '\r' && p < end)
                        p++;
                }
            }
        } else {
            SCRIPTERROR("Over Buffersize");
            *code = out;
            fmem_Free(text);
            return 1;
        }
    }
    for (; depth; depth--) {
        if (!g_ScriptError[0])
            sprintf(g_ScriptError, "%s (%d) %s", name, ifline[depth - 1], "Missing ENDIF");
        *ifpos[depth - 1] |= out - g_ScriptCode;
    }
    *code = out;
    return 0;
}

// The variables of the scripts that ScriptVars fills from the world (the
// table of their names is at 0x63da48: "GameOver", "Win", "NearDist", ...).
int g_VarGameOver;                                           // 0x9d9d7c
int g_VarWin;                                                // 0x9d9d74
int g_VarLose;                                               // 0x9d7b34
int g_VarHealth;                                             // 0x9d7b8c, "health"
int g_VarMana;                                               // 0x9d7a90, "mana"
int g_VarMove;                                               // 0x9d7b50, "move"
int g_VarFace;                                               // 0x9d7b90, "face"
int g_VarSSN;                                                // 0x9d84a0, "SSN"
int g_VarNearTSSN;                                           // 0x9d7a94
int g_VarNearDist;                                           // 0x9dadc4
int g_VarNearType;                                           // 0x9d7b4c
int g_VarNearSSN;                                            // 0x9d7b88
int g_VarNearAtMax;                                          // 0x9d7b74
int g_VarNearEDMax;                                          // 0x9d7b60
int g_VarNearEDMin;                                          // 0x9d7b70
int g_VarNearFlying;                                         // 0x9d9d5c
int g_VarNearGuard;                                          // 0x9d7b84
int g_VarNearBlind;                                          // 0x9d9d60
int g_VarNearCoward;                                         // 0x9d9d8c
int g_VarNearWP;                                             // 0x9d9da8
int g_VarNearSubWP;                                          // 0x9d84ac
int g_VarNearGroup;                                          // 0x9d8498
int g_VarNearTeam;                                           // 0x9d9d9c
int g_VarNearMode;                                           // 0x9d7b18
int g_VarNearMove;                                           // 0x9d7b2c
int g_VarNearFace;                                           // 0x9d9d98
int g_VarNearHP;                                             // 0x9d9d78
int g_VarNearFire;                                           // 0x9d849c
int g_VarDeadDist;                                           // 0x9d9da4
int g_VarDeadType;                                           // 0x9d9d6c
int g_VarDeadSSN;                                            // 0x9d7b6c
int g_VarDeadMove;                                           // 0x9d7b28
int g_VarDeadGroup;                                          // 0x9d7b58
int g_VarBadDist;                                            // 0x9d9d64
int g_VarBadType;                                            // 0x9dadc0
int g_VarBadSSN;                                             // 0x9d9d84
int g_VarBadMove;                                            // 0x9d7b5c
int g_VarBadGroup;                                           // 0x9d9da0
int g_VarTSSN;                                               // 0x9d7b20, "TSSN"
OBJECT *g_DeadObj;                                           // 0x9d7b24, the nearest dead soldier
OBJECT *g_BadObj;                                            // 0x9d7b64, the nearest enemy (side 2)
int g_9dadbc;                                                // 0x9dadbc
#define g_b63584 (*(int *)((char *)&g_Sky + 0x264)) // 0xb63584, g_Sky.fogdist, the range of the near objects
// The faces of the soldiers (0x64 bytes each; the index is OBJECT+0x15c).
struct SCRIPTFACE {
    int id;
    char unknown04[0x64 - 0x04];
};
// 0xb63e34: the field +0x24 (the face) of GRMINST::all (0xb63e10, 0x64
// bytes each, grminst.h). Before, our source had a name of its own, that
// no file defines (a stub of zeros): the script variables "face" and
// "nearface" were always 0.
#define g_b63e34 ((SCRIPTFACE *)((char *)GRMINST::all + 0x24))
extern GAMESCORE g_GameStats;                                // 0x9f72e0 (gameloop.cpp)
extern "C" int SoldierFlag212(OBJECT *obj);                  // 0x481320 (bms.cpp)
extern "C" int Distance(int dx, int dy, int dz);             // 0x55e6a0

// 0x497a90: the variables of the scripts that come from the world: the
// end of the game, the player (health, mana, move, face, SSN), the
// nearest dead soldier, the nearest enemy and the nearest soldier in the
// range g_b63584 (their distances in units of 0x10000), and the values
// of the nearest soldier.
// near: registers (retail keeps the player in ecx and 0 in ebx; ours the
// player in ebx and 0 in esi). Tried: a local for the player in the loop.
void ScriptVars(void)
{
    OBJECT *obj;
    int i;
    int dx, dy, dz;
    int d;

    g_VarGameOver = g_GameStats.winner != 0;
    g_VarWin = g_GameStats.winner == 1;
    g_VarLose = g_GameStats.winner == 2;
    obj = g_Objects;
    if (g_PlayerState.player) {
        g_VarHealth = g_PlayerState.player->health;
        g_VarMana = OBJ_FIELD(g_PlayerState.player, short, 0xe4);
        g_VarMove = OBJ_FIELD(g_PlayerState.player, int, 0x164);
        g_VarSSN = g_PlayerState.player->pathid;
        if (OBJ_FIELD(g_PlayerState.player, unsigned short, 0x15c))
            g_VarFace = g_b63e34[OBJ_FIELD(g_PlayerState.player, unsigned short, 0x15c) & 0x7fff].id;
        else
            g_VarFace = -1;
    } else {
        g_VarHealth = 0;
        g_VarMana = 0;
        g_VarMove = 0;
        g_VarFace = 0;
        g_Unknown9d84a8 = 0;
    }
    g_VarDeadDist = g_b63584 * 2;
    g_DeadObj = 0;
    g_VarDeadSSN = 0;
    g_VarDeadType = 0;
    g_VarDeadMove = 0;
    g_VarDeadGroup = 0;
    g_VarBadDist = g_b63584 * 2;
    g_BadObj = 0;
    g_VarBadSSN = 0;
    g_VarBadType = 0;
    g_VarBadMove = 0;
    g_VarBadGroup = 0;
    g_VarNearDist = g_b63584 * 2;
    g_NearObject = 0;
    g_VarNearHP = 0;
    g_VarNearSSN = 0;
    g_VarNearFlying = 0;
    g_VarNearGuard = 0;
    g_VarNearBlind = 0;
    g_VarNearCoward = 0;
    g_VarNearWP = 0;
    g_VarNearSubWP = 0;
    g_VarNearGroup = 0;
    g_VarNearTeam = 0;
    g_VarNearMode = 0;
    g_VarNearType = 0;
    g_VarNearMove = 0;
    g_VarNearFace = 0;
    g_VarNearFire = 0;
    g_VarNearTSSN = 0;
    g_9dadbc = 0;
    if (g_PlayerState.player) {
        for (i = 0; i < g_NumObjects; i++, obj++) {
            if (!obj->used || !OBJ_FIELD(obj->def, int, 0x790) || g_PlayerState.player == obj)
                continue;
            dx = abs(g_PlayerState.player->pos.x - obj->pos.x);
            if (dx > g_b63584)
                continue;
            dy = abs(g_PlayerState.player->pos.y - obj->pos.y);
            if (dy > g_b63584)
                continue;
            dz = g_PlayerState.player->pos.z - obj->pos.z;
            if (obj->flags & 4) {
                d = Distance(dx, dy, abs(dz));
                if (d < g_VarDeadDist) {
                    g_VarDeadDist = d;
                    g_DeadObj = obj;
                }
            } else if (obj->side == 2) {
                d = Distance(dx, dy, abs(dz));
                if (d < g_VarBadDist) {
                    g_VarBadDist = d;
                    g_BadObj = obj;
                }
            }
            d = Distance(dx, dy, abs(dz));
            if (d < g_VarNearDist) {
                g_VarNearDist = d;
                g_NearObject = obj;
            }
        }
        if (g_BadObj) {
            g_VarBadType = OBJ_FIELD(g_BadObj->def, int, 0x790);
            g_VarBadSSN = g_BadObj->pathid;
            g_VarBadMove = OBJ_FIELD(g_BadObj, int, 0x164);
            g_VarBadGroup = g_BadObj->group;
        }
        if (g_DeadObj) {
            g_VarDeadType = OBJ_FIELD(g_DeadObj->def, int, 0x790);
            g_VarDeadSSN = g_DeadObj->pathid;
            g_VarDeadMove = OBJ_FIELD(g_DeadObj, int, 0x164);
            g_VarDeadGroup = g_DeadObj->group;
        }
        if (g_NearObject) {
            g_VarNearHP = g_NearObject->health;
            g_VarNearType = OBJ_FIELD(g_NearObject->def, int, 0x790);
            g_VarNearSSN = g_NearObject->pathid;
            g_VarNearAtMax = OBJ_FIELD(g_NearObject->info, int, 0xa4) >> 16;
            g_VarNearEDMax = OBJ_FIELD(g_NearObject->info, int, 0xac) >> 16;
            g_VarNearEDMin = OBJ_FIELD(g_NearObject->info, int, 0xa8) >> 16;
            g_VarNearBlind = g_NearObject->info->flags & 1;
            g_VarNearCoward = (g_NearObject->info->flags >> 16) & 1;
            g_VarNearFlying = (g_NearObject->info->flags >> 18) & 1;
            g_VarNearGuard = (g_NearObject->info->flags >> 1) & 1;
            g_VarNearMove = OBJ_FIELD(g_NearObject, int, 0x164);
            if (OBJ_FIELD(g_NearObject, unsigned short, 0x15c))
                g_VarNearFace = g_b63e34[OBJ_FIELD(g_NearObject, unsigned short, 0x15c) & 0x7fff].id;
            else
                g_VarNearFace = -1;
            g_VarNearFire = OBJ_FIELD(g_NearObject, int, 0x118);
            g_VarNearMode = SoldierFlag212(g_NearObject);
            if (g_NearObject->info) {
                g_VarNearWP = OBJ_FIELD(g_NearObject->info, int, 0x13c);
                g_VarNearSubWP = OBJ_FIELD(g_NearObject->info, int, 0x140);
                g_VarNearGroup = g_NearObject->group;
                g_VarNearTeam = g_NearObject->side;
                if (OBJ_FIELD(g_NearObject->info, OBJECT *, 0x5c))
                    g_VarNearTSSN = OBJ_FIELD(g_NearObject->info, OBJECT *, 0x5c)->pathid;
                else
                    g_VarNearTSSN = 0;
            }
        }
    }
    g_VarNearDist >>= 16;
    g_VarDeadDist >>= 16;
    g_VarBadDist >>= 16;
}

// 0x497f50: the scripts in each frame: they run at each 64th frame.
int ScriptTick(void)
{
    if (++g_ScriptState.unknown1894 & 0x3f)
        return 0;
    if (g_ScriptPaused)
        return 0;
    g_ScriptState.time++;
    return ScriptRun((DFINT)g_ScriptCode);
}

// The result r of an operation is a local of its own that has no first
// value (retail loads it from the slot of the parameter before the loop: an
// operation with more than six arguments would use the value that is
// there).
// 0x497f90: runs the compiled script: each word is an operation (the
// high byte: 'E' a jump, 'I' the number of a line, 'T' a jump when the
// condition is false, else a condition or a command, combined with 'A',
// 'O', 'X'), the arguments follow it; "xxxx" ends it.
int ScriptRun(DFINT code)
{
    unsigned int *p;
    unsigned int op;
    SCRIPTFN fn;
    int kind;
    int i;
    int r;

    ScriptVars();
    p = (unsigned int *)code;
    g_ScriptResult = 0;
    g_ScriptLine = 0;
    for (op = *p; op != 0x78787878; op = *++p) {
        kind = (int)op >> 24;
        switch (kind & 0xff) {
        case 'E':
            p = &g_ScriptCode[(op & 0xffffff) - 1];
            break;
        case 'I':
            g_ScriptLine = op & 0xffffff;
            break;
        case 'T':
            if (!g_ScriptResult)
                p = &g_ScriptCode[(op & 0xffffff) - 1];
            else
                g_ScriptState.times[g_ScriptLine] = g_ScriptState.time;
            break;
        default:
            if (op & 0x8000)
                fn = g_ScriptCmds[op & 0x7fff].fn;
            else
                fn = g_ScriptConds[op & 0x7fff].fn;
            switch (((int)op >> 16) & 0xff) {
            case 0:
                r = ((int (*)(void))fn)();
                break;
            case 1:
                r = ((int (*)(int))fn)(p[1]);
                p += 1;
                break;
            case 2:
                r = ((int (*)(int, int))fn)(p[1], p[2]);
                p += 2;
                break;
            case 3:
                r = ((int (*)(int, int, int))fn)(p[1], p[2], p[3]);
                p += 3;
                break;
            case 4:
                r = ((int (*)(int, int, int, int))fn)(p[1], p[2], p[3], p[4]);
                p += 4;
                break;
            case 5:
                r = ((int (*)(int, int, int, int, int))fn)(p[1], p[2], p[3], p[4], p[5]);
                p += 5;
                break;
            case 6:
                r = ((int (*)(int, int, int, int, int, int))fn)(p[1], p[2], p[3], p[4], p[5], p[6]);
                p += 6;
                break;
            }
            if (op & 0x80000000)
                r = !r;
            switch (kind & 0x7f) {
            case 'A':
                g_ScriptResult &= r;
                break;
            case 'O':
                g_ScriptResult |= r;
                break;
            case 'X':
                g_ScriptResult ^= r;
                break;
            default:
                g_ScriptResult = r;
                break;
            }
            break;
        }
    }
    for (i = 0; i < 4; i++)
        if (g_ScriptState.squadon[i])
            g_ScriptState.squadon[i]--;
    memset(g_ScriptState.fired, 0, sizeof(g_ScriptState.fired));
    return 0;
}

// 0x4981b0: frees the script and its speech.
int ScriptFree(void)
{
    if (g_SpeechWave)
        fmem_Free(g_SpeechWave);
    g_SpeechWave = 0;
    g_Speech = 0;
    g_SpeechObj = 0;
    g_SpeechObj2 = 0;
    g_Unknown9d84a8 = 0;
    if (g_ScriptCode)
        fmem_Free(g_ScriptCode);
    g_ScriptCode = 0;
    return 0;
}

// 0x498200: a squad event for the scripts, in the slot that has the least
// time left.
void ScriptSquadEvent(int a, int b, int id, int time)
{
    int best = 0;
    int min = 10000;
    int i;

    for (i = 0; i < 4; i++)
        if (g_ScriptState.squadon[i] < min) {
            min = g_ScriptState.squadon[i];
            best = i;
        }
    g_ScriptState.squada[best] = a;
    g_ScriptState.squadb[best] = b;
    g_ScriptState.squadid[best] = id;
    g_ScriptState.squadon[best] = time;
}
