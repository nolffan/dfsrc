// dialog.h -- the declarations that the files of package P3 share: the
// dialogs, the mission speech, the triggers, the FARP, the aircraft AI, the
// weapons and the explosions (0x43d6a0..0x45c2b0). It also gives the
// globals and the functions of other packages that these files use, until
// their owners declare them.

#ifndef DIALOG_H
#define DIALOG_H

#include "object.h"
#include "objtype.h"
#include "weapon.h"
#include "script.h"
#include "nlib.h"

// A field of an object that object.h does not name yet (P0 owns it).
#define OBJ_FIELD(o, type, off) (*(type *)((char *)(o) + (off)))

extern OBJECT *g_Objects;                                    // 0x715900, 256
extern OBJECT *g_ObjectsB;                                   // 0x715904, 1200 static things
extern OBJECT *g_Objects2;                                   // 0x715908, 1200 vehicles
extern OBJECT *g_PathObjects;                                // 0x71590c, 768
extern OBJECT *g_ObjectsEnd;                                 // 0x715910, 128
extern int g_NumObjects;                                     // 0x683f10
extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjectsB;                                    // 0x70dddc
extern int g_NumPathObjects;                                 // 0x70ddd8
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_Replay;                                         // 0x9f2190

extern "C" {
void CountAliveGroups(void);                                    // 0x416a10
void SetGroupState2(int group);                                    // 0x416df0
void ResetObjects(void);                                    // 0x4742a0
EVENT *GetEvent(void);                                       // 0x494110
void FinishObject(OBJECT *obj);                              // 0x4a8230
int RemoveObjectScars(OBJECT *obj);                          // 0x528be0 (scorch.cpp)
int Random(void);                                            // 0x55e820
int CinemaRunning(void);                                     // 0x4eefb0
void GetCinemaPlace(PLACE *place);                            // 0x4ef050
void MoveListener(LISTENER *pos);                            // 0x4bd8f0
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int a);          // 0x55f260
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
OBJINFO *NewObjInfo(OBJECT *obj);                            // 0x416880
EFFECT *SpawnParticle(PARTICLE *particle, int flags);        // 0x55bf40
int ObjectNumber(OBJECT *obj);                               // 0x46e270 (mapfile.cpp)
int ObjectByNumber(int i);                                   // 0x46e2a0
int Distance(int adx, int ady, int adz);                     // 0x55e6a0
void LoadItem(int item);                                     // 0x43d6a0
int FindObjDef(int id);                                      // 0x466cc0
int FindWeaponIndex(char *name);                             // 0x4cacb0
WEAPONDEF *WeaponDef(int i);                                 // 0x4cab90
}

extern int g_9f217c;                                         // 0x9f217c, -1: easy, 1: hard
extern int g_9f2194;                                         // 0x9f2194
extern int g_CamMode;                                         // 0x7f2dd0
extern PLACE g_CamPlace;                                       // 0x7f2dd8

void ChangeTeam(OBJECT *obj, int from, int to);              // 0x40e050

// A mode of a vehicle (8 bytes, the tables from 0x626518).
struct VEHMODE {
    int id;                                     // +0x00
    int (*fn)(OBJECT *obj);                     // +0x04, 0: the mode ends
};

// The mode data of a vehicle (0x20 bytes, VEHAI+0x08).
struct VEHEXTRA {
    void *table;                                // +0x00, the current mode (VEHMODE, 0x626530...)
    int unknown04;                              // +0x04
    int unknown08;                              // +0x08
    int result;                                 // +0x0c, the result of the mode function
    int count;                                  // +0x10
    int unknown14;                              // +0x14
    int unknown18;                              // +0x18
    int unknown1c;                              // +0x1c
};

// The way of a vehicle (0x30 bytes, VEHAI+0x38).
struct VEHPATH {
    int mode;                                   // +0x00, 1: a path, 2: none, 3: a point
    int path;                                   // +0x04
    int node;                                   // +0x08
    OBJECT *nodeobj;                            // +0x0c
    VECTOR pos;                                 // +0x10, the point (mode 3)
    int speed;                                  // +0x1c, the speed to the point
    int heading;                                // +0x20
    int dist;                                   // +0x24, an estimate of the distance
    int unknown28;                              // +0x28
    int unknown2c;                              // +0x2c
};

// The AI of a vehicle (OBJECT+0x34).
struct VEHAI {
    OBJECT *obj;                                // +0x00, 0: the entry is free
    char *def;                                  // +0x04 (LoadPlaneDef)
    VEHEXTRA *extra;                            // +0x08 (VEHDATA)
    char *link;                                 // +0x0c
    int laststate;                              // +0x10
    int state;                                  // +0x14
    int unknown18;                              // +0x18
    int mode;                                   // +0x1c
    char unknown20[0x24 - 0x20];
    int flaretime;                              // +0x24
    int flare;                                  // +0x28, the next flare point
    int updates;                                // +0x2c, the count of the updates
    int height;                                 // +0x30
    int height2;                                // +0x34, when it is dead or empty
    int unknown38;                              // +0x38, the path data (VEHPATH, Unknown44d450)
    int path;                                   // +0x3c
    int node;                                   // +0x40
    OBJECT *nodeobj;                            // +0x44
    char unknown48[0x58 - 0x48];
    int unknown58;                              // +0x58
    int unknown5c;                              // +0x5c
    int unknown60;                              // +0x60
    char unknown64[0x98 - 0x64];
    int unknown98;                              // +0x98
    OBJECT *target;                             // +0x9c
    int unknowna0;                              // +0xa0
    int unknowna4;                              // +0xa4
    int unknowna8;                              // +0xa8
    char unknownac[0xb0 - 0xac];
    int unknownb0;                              // +0xb0
    int unknownb4;                              // +0xb4
    int unknownb8;                              // +0xb8
    int unknownbc;                              // +0xbc
    int unknownc0;                              // +0xc0
    int unknownc4;                              // +0xc4
    int unknownc8;                              // +0xc8
    int unknowncc;                              // +0xcc
    int unknownd0;                              // +0xd0
    char unknownd4[0xe0 - 0xd4];
    int numprim;                                // +0xe0
    VECTOR *prim[0x10];                         // +0xe4, the points of the primary weapons
    int numsec;                                 // +0x124
    VECTOR *sec[0x10];                          // +0x128, the points of the secondary weapons
    int numflares;                              // +0x168
    VECTOR *flares[0x10];                       // +0x16c, the flare points
    char unknown1ac[0x1b4 - 0x1ac];
    int unknown1b4;                             // +0x1b4
    char unknown1b8[0x200 - 0x1b8];
    int unknown200;                             // +0x200
    int unknown204;                             // +0x204
    int ground;                                 // +0x208
    int unknown20c;                             // +0x20c
    int unknown210;                             // +0x210
    int unknown214;                             // +0x214
    int unknown218;                             // +0x218
    int unknown21c;                             // +0x21c
    int unknown220;                             // +0x220
    char unknown224[0x234 - 0x224];
    void (*carryfn)(OBJECT *obj);               // +0x234, before the riders move
    int numseats;                               // +0x238
    struct {
        VECTOR *offset;                         // the place on the vehicle (0: none)
        OBJECT *obj;                            // the rider
    } seats[16];                                // +0x23c
    PLACE place;                                // +0x2bc
    int unknown2d4;                             // +0x2d4
    int unknown2d8;                             // +0x2d8
    char unknown2dc[0x314 - 0x2dc];
    char unknown314;                            // +0x314
    char unknown315[0x318 - 0x315];
    int unknown318;                             // +0x318
    char unknown31c[0x320 - 0x31c];
};

// A state of the AI of a vehicle (0x10 bytes, the table at 0x626388).
struct VEHSTATE {
    void (*enter)(OBJECT *obj);                 // +0x00
    void (*update)(OBJECT *obj);                // +0x04
    void (*leave)(OBJECT *obj);                 // +0x08
    void (*message)(OBJECT *obj, VEHMSG *msg);  // +0x0c
};

extern VEHSTATE g_VehStates[];                               // 0x626388 (aiplane.cpp)

// The two tables of the modes of the vehicles (aiplane.cpp); a mode of
// a vehicle points into them.
extern VEHMODE g_626518[];                                   // 0x626518
#define g_626520 (&g_626518[1])                              // 0x626520
#define g_626528 (&g_626518[2])                              // 0x626528
#define g_626530 (&g_626518[3])                              // 0x626530
extern VEHMODE g_626540[];                                   // 0x626540
#define g_626568 (&g_626540[5])                              // 0x626568

// The queue of the commands of the vehicles.
struct VEHQUEUE {
    VEHMSG msgs[0x400];                         // +0x0000
    int count;                                  // +0x5000 (0x81d100)
};

// The data of the vehicles and the planes (0x818100, 0x40c08 bytes:
// ClearPlanes clears all of it).
struct VEHDATA {
    VEHQUEUE queue;                             // +0x00000 (0x818100)
    char planedefs[0x80][0xf8];                 // +0x05004 (0x81d104), the plane definitions (%s.aip)
    int numplanedefs;                           // +0x0cc04 (0x824d04)
    VEHAI ais[0x100];                           // +0x0cc08 (0x824d08), 800 bytes each
    VEHEXTRA extra[0x100];                      // +0x3ec08 (0x856d08), VEHAI+0x08 of each
};

extern VEHDATA g_VehData;                                    // 0x818100 (aiplane.cpp)
#define g_VehQueue g_VehData.queue
#define g_VehAIs g_VehData.ais

// Puts a command into the queue (0x44b980).
inline void AddVehMsg(VEHMSG *msg)
{
    if (g_VehQueue.count < 0x400) {
        g_VehQueue.msgs[g_VehQueue.count] = *msg;
        g_VehQueue.count++;
    }
}

#define VEHAI_OF(o) OBJ_FIELD(o, VEHAI *, 0x34)

// The link of a vehicle to its leader (0x38 bytes, VEHAI+0x0c).
struct VEHLINK {
    int mode;                                   // +0x00, 0 none, 1, 2 follow, 3 escort, 4 go to
    PLACE start;                                // +0x04
    PLACE goal;                                 // +0x1c
    OBJECT *target;                             // +0x34
};

#define VEHLINK_OF(ai) ((VEHLINK *)(ai)->link)

// aiplane.cpp
extern "C" char *LoadPlaneDef(char *name);                   // 0x44b500

// explode.cpp
extern "C" void MoveRiders(OBJECT *obj);                     // 0x455c50

// attach.cpp
extern "C" {
void ForgetVehObject(OBJECT *obj);                           // 0x44d1a0
int Unknown44d360(OBJECT *obj, int a);                       // 0x44d360
}
int GroundAround(OBJECT *obj);                               // 0x44d2b0

// explode.cpp
void SetVehicleTarget(OBJECT *obj, OBJECT *target);          // 0x4573e0
void KillObjectBy(OBJECT *obj, int arg);                     // 0x45bfb0

// flares.cpp
extern int g_FlareAmmo;                                      // 0x858d0c (aiplane.cpp)
extern int g_GroundFlareAmmo;                                // 0x858d10 (aiplane.cpp)

extern "C" {
void QueueVehMsg(VEHMSG *msg);                               // 0x44b980
void UpdateVehMsgs(void);                                    // 0x44b9c0
void NewVehAI(OBJECT *obj, char *name);                      // 0x44b6a0
void FireFlares(OBJECT *obj);                                // 0x44c0f0
void AlertVehicles(OBJECT *obj, int range);                  // 0x44c2a0
void ShotEffects(PLACE *pl, OBJECT *obj, int ammo);          // 0x4c95c0
}

// dlgitems.cpp
extern "C" {
MODEL *ObjectModel(OBJECT *obj);                              // 0x43dd30
void RemoveObject(OBJECT *obj);                              // 0x43e2d0
void SetObjectState(OBJECT *obj, int state);                 // 0x43e2f0
void SetScriptTimer(int n, int seconds);                     // 0x43e370
void UpdateListener(void);                                   // 0x43f330
void FinishGroup(int group);                                 // 0x43f3a0
void SetGroup(int id, int group);                            // 0x43f4a0
void SetGroupValue3(int group, int value);                   // 0x43f560
void SetGroupValue2(int group, int value);                   // 0x43f5e0
void SetGroupValue1(int group, int value);                   // 0x43f660
void SetGroupValue0(int group, int value);                   // 0x43f6e0
void SetObjectValue3(int id, int value);                     // 0x43f760
void SetObjectValue2(int id, int value);                     // 0x43f7d0
void SetObjectValue1(int id, int value);                     // 0x43f840
void SetObjectValue0(int id, int value);                     // 0x43f8b0
void SetObjectSide(int id, int side);                        // 0x43f920
void KillObjectId(int id);                                     // 0x43f9b0
void SquibInit(OBJECT *obj, int event, int arg);             // 0x43fac0
void SetObjectTime(int id, int seconds);                     // 0x440aa0
void FinishObjectId(int id);                                 // 0x440f90
int IsHeldByGroup(int id, int group);                        // 0x441050
int HealthAtLeast(int id, int n);                            // 0x4410a0
int DamageAtLeast(int id, int n);                            // 0x441130
int FullHealth(int id);                                      // 0x4411e0
int IsAlive(int id);                                         // 0x441360
int HalfHealth(int id);                                      // 0x4413f0
int HasAIState(int id, int state);                           // 0x441490
int AttachPoint(VECTOR *out, OBJECT *obj);                   // 0x441800
void TouchObject(OBJECT *obj);                               // 0x441a80
void UntouchObject(OBJECT *obj);                             // 0x441ab0
void ResetHealth(OBJECT *obj);                               // 0x441ad0
void HealObject(OBJECT *obj);                                // 0x441b30
int MaxHealth(OBJECT *obj);                                  // 0x441b90
int HaveMarks(void);                                         // 0x441be0
int NumMarks(void);                                          // 0x441bf0
int GetMark(int n);                                          // 0x441c00
void GetCameraPos(VECTOR *pos, VECTOR *angle);               // 0x441c20
void FindMarks(void);                                        // 0x441c60
int SaveObjectLinks(OBJECT *obj, char *save, int event);     // 0x441da0
int SaveObjectLinks2(OBJECT *obj, char *save, int event);    // 0x441ea0
int LoadObjectInfo(OBJECT *obj, char *save, int event);      // 0x441ec0
int SaveEffectObject(OBJECT *obj, char *save, int event);    // 0x442070
void EffectObjectFn(EFFECT *effect, OBJECT *obj);            // 0x446700
}

// missiondlg.cpp
struct DLGVOLUME;

// A dialog of the dialog file.
struct DLGENTRY {
    int unknown00;                              // +0x00
    char name[0x1c];                            // +0x04
};

struct DLGNODE {
    DLGENTRY *entry;                            // +0x00
    DLGNODE *next;                              // +0x04
};

// A dialog in the queue (0x10 bytes).
struct DLGQUEUED {
    DLGENTRY *entry;                            // +0x00
    unsigned int part;                          // +0x04, the next part
    unsigned int time;                          // +0x08, the frames to wait; bit 31: the pause after a part
    int paused;                                 // +0x0c
};

// The dialogs of the mission (0x7fb380, 0x1f0 bytes).
struct MISSIONDLG {
    int unknown00;                              // +0x00
    DLGNODE *list;                              // +0x04
    int unknown08;                              // +0x08
    void *buffer;                               // +0x0c
    int max;                                    // +0x10
    int (*volume)(DLGVOLUME *);                 // +0x14
    void (*text)(char *);                       // +0x18
    unsigned int queued;                        // +0x1c
    DLGQUEUED queue[16];                        // +0x20
    char bank[0xd0];                            // +0x120, the sound bank
};

extern MISSIONDLG g_MissionDlg;                              // 0x7fb380
extern unsigned int g_DialogNames;                           // 0x7fb570
extern char *g_DialogNameList[];                             // 0x7fb578
extern void *g_RadioSound;                                   // 0x7fab7c
extern int g_RadioA;                                         // 0x7fab70
extern unsigned int g_RadioCount;                                    // 0x7fab74
extern int g_RadioB;                                         // 0x7fab78

extern "C" {
void CloseSoundBank(struct SNDBANK *bank);                   // 0x562700
int DialogQueued(int n);                                     // 0x443330
void FreeDialogs(void);                                      // 0x442890
int PlayNamedDialog(char *name);                             // 0x442900
int StopNamedDialog(char *name);                             // 0x442a90
void SetDialogMax(int n);                                    // 0x442c40
void SetDialogVolumeFn(int (*fn)(DLGVOLUME *));              // 0x442c50
void SetDialogTextFn(void (*fn)(char *));                    // 0x442c60
void ClearDialogQueue(void);                                 // 0x442c70
void PlayerSay(int id, char *name, int unknown);             // 0x442c90
void SayDialog(int id, DLGENTRY *entry, int part, int *time); // 0x442f00
int DialogDone(int n);                                       // 0x4433c0
void RadioSpeech(int on);                                    // 0x4434a0
}

// dlgmgr.cpp
extern "C" {
void EditIncrease1(void);                                    // 0x442130
void EditPrev(void);                                         // 0x442140
void EditNext(void);                                         // 0x442160
void EditDecrease1(void);                                    // 0x442180
void EditDecrease(int n);                                    // 0x442190
void EditIncreaseBig(void);                                  // 0x4422c0
void EditDecreaseBig(void);                                  // 0x4422d0
void EditIncrease(int n);                                    // 0x4422e0
void EditIncrease15(void);                                   // 0x442420
void EditDecrease15(void);                                   // 0x442430
}

#endif
