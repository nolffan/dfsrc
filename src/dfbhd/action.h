// action.h -- the action table (action.cpp) and the game structures that
// its functions touch. Only the fields that the code uses are named; the
// others keep their offsets.

#ifndef ACTION_H
#define ACTION_H

struct VECTOR {
    int x, y, z;                                // 16.16 fixed point
};

// A point of a model that effects start from (0x30 bytes).
struct USERPOINT {
    char unknown00[0x30];
};

struct MODEL {
    char unknown00[0xb0];
    int numpoints;                              // +0xb0
    USERPOINT *points;                          // +0xb4
};

struct ITEMDEF {
    char unknown00[0x30];
    int shake;                                  // +0x30
    int shakeamount;                            // +0x34
};

struct WEAPONSTATS {
    char unknown00[0x20];
    char unknown20;                             // +0x20
    char unknown21[3];
    char unknown24;                             // +0x24
};

// A weapon (or other carried item) definition.
struct WEAPONDEF {
    char unknown00[0x24];
    int item;                                   // +0x24
    char unknown28[0xc0 - 0x28];
    MODEL *fpmodel;                             // +0xc0, the first-person model
    char unknownc4[4];
    MODEL *model;                               // +0xc8
    char unknowncc[0x1b8 - 0xcc];
    int soundset;                               // +0x1b8
    char unknown1bc[0x1c8 - 0x1bc];
    WEAPONSTATS *stats;                         // +0x1c8
};

// A weapon that an object carries.
struct WEAPON {
    char unknown00;                             // +0x00
    char unknown01[0x24 - 1];
    int particle;                               // +0x24
    int particlemode;                           // +0x28
    int mode;                                   // +0x2c
    char unknown30[8];
    WEAPONDEF *def;                             // +0x38
    char unknown3c[0x59 - 0x3c];
    char unknown59;                             // +0x59
    char heat;                                  // +0x5a
};

// An object of the world (the player, a soldier, a vehicle...).
struct OBJECT {
    char unknown00[8];
    VECTOR pos;                                 // +0x08
    char unknown14[0x130 - 0x14];
    int attach;                                 // +0x130
    char unknown134[0x178 - 0x134];
    int weapondef;                              // +0x178
};

// The description of a particle effect to spawn (0x30 bytes).
struct PARTICLE {
    int type;                                   // +0x00
    int particle;                               // +0x04
    int unknown08;
    OBJECT *target;                             // +0x0c
    VECTOR pos;                                 // +0x10
    VECTOR dir;                                 // +0x1c
    int keep;                                   // +0x28
    WEAPON *weapon;                             // +0x2c
};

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

// A parsed script line: the keyword and its arguments.
struct TOKENS {
    int count;
    char *token[8];
};

ACTION *FindAction(char *name);
void InitAction(ACTION *action);
ACTION *FreeAction(void);
int DefaultAction(ACTION *action, WEAPON *weapon, OBJECT *target, VECTOR *pos);
int StartFade(ACTION *action, int value);
int SoundSetAction(ACTION *action, WEAPON *weapon, OBJECT *target, VECTOR *pos);
int SoundSetEndAction(ACTION *action, WEAPON *weapon, OBJECT *target, VECTOR *pos);
int ParticleAction(ACTION *action, WEAPON *weapon, OBJECT *target, int keep);
USERPOINT *ParticlePosition(PARTICLE *particle, OBJECT *target, ACTION *action, WEAPONDEF *def);
void UpdateFades(void);
ACTION *CurrentAction(void);
int ParseAction(TOKENS *tokens, int unused, char *prefix);

#endif
