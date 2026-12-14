// action.h -- the action table (action.cpp) and the game structures that
// its functions touch. Only the fields that the code uses are named; the
// others keep their offsets.

#ifndef ACTION_H
#define ACTION_H

#include "dfint.h"
#include "object.h"
#include "weapon.h"
#include "tokfile.h"

struct ACTION;

typedef int (*ACTIONHANDLER)(ACTION *action, WEAPON *weapon, OBJECT *target, VECTOR *pos);

// One action (0xbc bytes).
struct ACTION {
    ACTIONHANDLER handler;                      // +0x00
    int param;                                  // +0x04, the function's arguments
    int soundset;                               // +0x08
    int soundsetend;                            // +0x0c
    unsigned short particle;                    // +0x10
    short unknown12;
    int unknown14;                              // -1 when set up
    int ctrlreg;                                // +0x18
    int ctrlreginc;                             // +0x1c
    int delaystart;                             // +0x20, -1 is "auto"
    int delay;                                  // +0x24, -1 is "auto"
    char fppoint;                               // +0x28, index + 1 of the user point
                                                // on the first-person model
    char point;                                 // +0x29, the same on the model
    char anim[64];                              // +0x2a
    char name[64];                              // +0x6a
    char userpoint[18];                         // +0xaa
};

// A named function that an action can call ("function <name> ...").
struct ACTIONFUNC {
    char *name;
    ACTIONHANDLER handler;
    int params;
};

ACTION *FindAction(char *name);
void InitAction(ACTION *action);
ACTION *FreeAction(void);
int DefaultAction(ACTION *action, WEAPON *weapon, OBJECT *target, VECTOR *pos);
int StartFade(ACTION *action, int value);
int SoundSetAction(ACTION *action, WEAPON *weapon, OBJECT *target, VECTOR *pos);
int SoundSetEndAction(ACTION *action, WEAPON *weapon, OBJECT *target, VECTOR *pos);
int ParticleAction(ACTION *action, WEAPON *weapon, OBJECT *target, DFINT keep);
USERPOINT *ParticlePosition(PARTICLE *particle, OBJECT *target, ACTION *action, WEAPONDEF *def);
void UpdateFades(void);
ACTION *CurrentAction(void);
int ParseAction(TOKENS *tokens, int unused, char *prefix);

#endif
