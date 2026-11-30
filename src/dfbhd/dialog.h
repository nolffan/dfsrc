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
extern OBJECT *g_Player;                                     // 0x96c290
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_Replay;                                         // 0x9f2190

extern "C" {
void Unknown416a10(void);                                    // 0x416a10
void Unknown4742a0(void);                                    // 0x4742a0
EVENT *GetEvent(void);                                       // 0x494110
void FinishObject(OBJECT *obj);                              // 0x4a8230
void Unknown528be0(OBJECT *obj);                             // 0x528be0
int Random(void);                                            // 0x55e820
int Unknown4eefb0(void);                                     // 0x4eefb0
void Unknown4ef050(PLACE *place);                            // 0x4ef050
void MoveListener(LISTENER *pos);                            // 0x4bd8f0
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int a);          // 0x55f260
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
OBJINFO *NewObjInfo(OBJECT *obj);                            // 0x416880
EFFECT *SpawnParticle(PARTICLE *particle, int flags);        // 0x55bf40
int PointerToIndex(int p);                                   // 0x46e270
int IndexToPointer(int i);                                   // 0x46e2a0
int Distance(int adx, int ady, int adz);                     // 0x55e6a0
void LoadItem(int item);                                     // 0x43d6a0
int FindObjDef(int id);                                      // 0x466cc0
int FindWeaponIndex(char *name);                             // 0x4cacb0
WEAPONDEF *WeaponDef(int i);                                 // 0x4cab90
}

extern int g_9f217c;                                         // 0x9f217c, -1: easy, 1: hard
extern int g_9f2194;                                         // 0x9f2194
extern int g_7f2dd0;                                         // 0x7f2dd0
extern PLACE g_7f2dd8;                                       // 0x7f2dd8

void ChangeTeam(OBJECT *obj, int from, int to);              // 0x40e050

// The AI of a vehicle (OBJECT+0x34).
struct VEHAI {
    char unknown00[0x04];
    char *def;                                  // +0x04
    char unknown08[0x10 - 0x08];
    int laststate;                              // +0x10
    int state;                                  // +0x14
    char unknown18[0x1c - 0x18];
    int mode;                                   // +0x1c
    char unknown20[0x30 - 0x20];
    int height;                                 // +0x30
    int height2;                                // +0x34, when it is dead or empty
    char unknown38[0x98 - 0x38];
    int unknown98;                              // +0x98
    OBJECT *target;                             // +0x9c
    int unknowna0;                              // +0xa0
    char unknowna4[0xbc - 0xa4];
    int unknownbc;                              // +0xbc
    int unknownc0;                              // +0xc0
    char unknownc4[0x208 - 0xc4];
    int ground;                                 // +0x208
    char unknown20c[0x218 - 0x20c];
    int unknown218;                             // +0x218
    int unknown21c;                             // +0x21c
    int unknown220;                             // +0x220
    char unknown224[0x314 - 0x224];
    char unknown314;                            // +0x314
    char unknown315[0x320 - 0x315];
};

extern VEHAI g_VehAIs[];                                     // 0x824d08, 800 bytes each

// The start of the data of the planes (0x818100; aiplane.cpp clears all
// 0x40c08 bytes of it): the queue of the commands of the vehicles.
struct VEHQUEUE {
    VEHMSG msgs[0x400];                         // +0x0000
    int count;                                  // +0x5000 (0x81d100)
};

extern VEHQUEUE g_VehQueue;                                  // 0x818100

// Puts a command into the queue (0x44b980).
inline void AddVehMsg(VEHMSG *msg)
{
    if (g_VehQueue.count < 0x400) {
        g_VehQueue.msgs[g_VehQueue.count] = *msg;
        g_VehQueue.count++;
    }
}

#define VEHAI_OF(o) OBJ_FIELD(o, VEHAI *, 0x34)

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
void SetObjectValue3(int id, short value);                   // 0x43f760
void SetObjectValue2(int id, short value);                   // 0x43f7d0
void SetObjectValue1(int id, short value);                   // 0x43f840
void SetObjectValue0(int id, short value);                   // 0x43f8b0
void SetObjectSide(int id, char side);                       // 0x43f920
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
void EffectObjectFn(void);                                   // 0x446700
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
    int unknown04;
    int unknown08;
    int unknown0c;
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
void SayDialog(int id, DLGENTRY *entry, int unknown, char **name); // 0x442f00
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
