// trigger.h -- the triggers of a mission (triggers.cpp, package P3).

#ifndef TRIGGER_H
#define TRIGGER_H

#include <stdio.h>
#include "script.h"

// An action of a trigger (0x20 bytes).
struct TRIGACTION {
    int unknown00;                              // +0x00
    int type;                                   // +0x04
    int arg;                                    // +0x08
    int unknown0c;                              // +0x0c
    int unknown10;                              // +0x10
    int unknown14;                              // +0x14
    int unknown18;                              // +0x18
    int unknown1c;                              // +0x1c
};

// A trigger (0x18 bytes).
struct TRIGGER {
    unsigned char flags;                        // +0x00
    char unknown01[0x04 - 0x01];
    TRIGACTION *conds;                          // +0x04, the conditions
    TRIGACTION *actions;                        // +0x08
    short rearm;                                // +0x0c, the time until it can fire again
    short rearmdelay;                           // +0x0e
    short wait;                                 // +0x10, the time until its actions run
    short delay;                                // +0x12
    char fired;                                 // +0x14
    char numconds;                              // +0x15
    char numactions;                            // +0x16
    char unknown17;
};

// Fields of g_MapHeader (0x715698, a MAPHEADER of items.cpp: 0x268 bytes).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698
#define g_NumAreas (*(short *)((char *)&g_MapHeader + 0x240)) // 0x7158d8
extern AREA g_Areas[];                                       // 0x70dde8
extern int g_NumTriggers;                                    // 0x8172dc
extern TRIGGER *g_Triggers;                                  // 0x8172e0, "Events"
extern int g_NumConds;                                       // 0x8172e4
extern TRIGACTION *g_Conds;                                  // 0x8172e8, "Triggers"
extern int g_NumActions;                                     // 0x8172ec
extern TRIGACTION *g_Actions;                                // 0x8172f0, "Actions"
extern int g_8172f4;                                         // 0x8172f4
extern int g_TriggerPhase;                                   // 0x80e8d4
extern int g_7fc4c4;                                         // 0x7fc4c4
extern int g_8172d8;                                         // 0x8172d8
extern int g_80dacc;                                         // 0x80dacc
extern int g_80e0d0;                                         // 0x80e0d0

extern "C" {
void ResetOutTime(void);                                     // 0x43cf80
void UpdateOutTime(void);                                    // 0x43cf90
void RunTrigger(TRIGGER *t);                                 // 0x444e60
void UpdateTriggers(void);                                   // 0x444f80
int HasAction27(void);                                       // 0x444ff0
void RunTriggers2(void);                                     // 0x445050
void RunTriggers4(void);                                     // 0x445090
void GetTrigValues4458f0(int *a, int *b);                    // 0x4458f0
void GetTrigValues445910(int *a, int *b);                    // 0x445910
void ResolveAreas(void);                                     // 0x445930
void ResolveActionAreas(void);                               // 0x445a40
void LoadTriggers(FILE *f);                                  // 0x445b40
void ClearTriggers(void);                                    // 0x445cf0
void StartEffectObjects(int id);                             // 0x446730
void PathNodeReached(int who, int path, int node);           // 0x444960
void PathNodeScript(unsigned int id, int path, int node);    // 0x444990
void SetTrigBit4449c0(int a, int b);                         // 0x4449c0
void SetTrigBit4449f0(int a, int b);                         // 0x4449f0
void SetTrigBit444a20(int a, int b);                         // 0x444a20
void SetTrigBit444a50(unsigned int a, int b);                // 0x444a50
void SetTrigBit444a80(unsigned int a, int b);                // 0x444a80
void SetTrigBit444ab0(unsigned int a, int b);                // 0x444ab0
void SetTrigBit444ae0(int b, unsigned int a);                // 0x444ae0
void SetTrigBit444b10(int b, unsigned int a);                // 0x444b10
void SetTrigBit444b40(int b, unsigned int a);                // 0x444b40
void SetTrigBit444b70(unsigned int a, unsigned int b);       // 0x444b70
void SetTrigBit444bb0(unsigned int a, unsigned int b);       // 0x444bb0
void SetTrigBit444bf0(unsigned int a, unsigned int b);       // 0x444bf0
void RunAction(TRIGACTION *a);                               // 0x445e20
}

#endif
