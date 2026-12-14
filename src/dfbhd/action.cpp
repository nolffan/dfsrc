// action.cpp -- the action table: named actions (particle effects, sound
// sets, control-register fades, animations, functions), parsed from the
// game's action scripts. Reconstructed for dfsrc from dfbhd.exe
// (0x401000..0x401fd0); the first object of the link.
//
// The table is 512 entries of 0xbc bytes (0x663480), set up the first
// time it is searched. A script gives an action as
//
//     action <name>
//         particle <name>            soundset <name>   soundsetend <name>
//         particleuserpoint <name>   ctrlreg <name>    ctrlreginc <n>
//         delaystart <n|auto>        delay <n|auto>    anim <name>
//         function <name> [<n> ...]
//     end

#ifdef DFSRC_LINUX
/* On Linux C++ names of globals are not decorated with their type:
 * this file's global of this name is another than the other files'
 * (retail has two), so it has a name of its own (docs/PORTING.md). */
#define g_Actions g_Actions_663480
#endif
#include "dfint.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "action.h"
#include "player.h"

extern "C" int PlaySound3(DFINT soundset, VECTOR *pos, OBJECT *obj);   // 0x4be5d0
extern "C" WEAPONDEF *WeaponDef(int id);                            // 0x4cab90
extern "C" int IsThirdPerson(void);                                     // 0x52ce00
extern "C" int SpawnParticle(PARTICLE *particle, int flags);            // 0x55bf40
extern "C" ITEMDEF *GetAmmoDef(int id);                                 // 0x40f4f0
extern "C" void MuzzleLight(OBJECT *target, VECTOR *pos, int amount);      // 0x4ec330
extern "C" void VehicleEye(int *place, VECTOR *dir, int matrix[16], int attach, int, USERPOINT *point); // 0x4d3f30
extern "C" void ObjectMatrix(OBJECT *obj, USERPOINT *point, int matrix[16], VECTOR *pos,
                  int firstperson, int flags);               // 0x481100
extern "C" void PartPointPlace(VECTOR *pos, int matrix[16], VECTOR *dir, OBJECT *obj,
                   USERPOINT *point, MODEL *model);          // 0x4ebec0
extern "C" int FindParticle(char *name);                                // 0x55cb30
extern "C" DFINT FindSoundSet(char *name, void *sets);                    // 0x562a40
extern "C" int FindCtrlReg(char *name);                                 // 0x4f3770
extern "C" void Error(char *message);                                   // 0x4c5ee0

#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern int g_CtrlRegs[];                                     // 0xb5baf4
extern char g_SoundBank[];                                   // 0x9fb900
extern ACTIONFUNC g_ActionFuncs[];                           // 0x63b430
extern int g_NumActionFuncs;                                 // 0x63b4f4

// A running control-register fade: the register of the action goes up and
// down by the action's step.
struct FADE {
    ACTION *action;
    int count;
    int value;
    int step;
};

FADE g_Fades[30];                                            // 0x6632a0
ACTION g_Actions[512];                                       // 0x663480
int g_ActionsInit;                                           // 0x67ac80
int g_FadesInit;                                             // 0x67ac84
ACTION *g_CurAction;                                         // 0x67ac88

// 0x401000
ACTION *FindAction(char *name)
{
    ACTION *action = g_Actions;
    int i;

    if (!g_ActionsInit) {
        g_ActionsInit = 1;
        for (i = 0; i < 512; i++)
            InitAction(&g_Actions[i]);
    }
    for (i = 0; i < 512; i++, action++)
        if (action->name[0] && !_stricmp(name, action->name))
            return action;
    return 0;
}

// 0x4010b0
void InitAction(ACTION *action)
{
    memset(action, 0, sizeof(ACTION));
    action->handler = DefaultAction;
    action->soundset = 0;
    action->soundsetend = 0;
    action->unknown14 = -1;
    action->ctrlreginc = 0x2000;
}

// 0x4010e0
ACTION *FreeAction(void)
{
    ACTION *action = g_Actions;
    int i;

    for (i = 0; i < 512; i++, action++)
        if (!action->name[0])
            return action;
    return 0;
}

// 0x401100
int DefaultAction(ACTION *action, WEAPON *weapon, OBJECT *target, VECTOR *pos)
{
    if (!action)
        return 0;
#ifdef DFSRC_MODERN
    StartFade(action, 0);   // retail: the weapon pointer (RETAIL_BUGS.md)
#else
    StartFade(action, (int)weapon);
#endif
    if (!target)
        return 0;
    SoundSetAction(action, weapon, target, &target->pos);
    if (!weapon || weapon->unknown59 == 0x40)
        SoundSetEndAction(action, weapon, target, &target->pos);
    if (action->particle)
        ParticleAction(action, weapon, target, 0);
    if (weapon && weapon->mode == 2) {
        if (!weapon->heat && weapon->def->soundset)
            PlaySound3(weapon->def->soundset, &target->pos, target);
        weapon->heat += weapon->def->stats->unknown24 + weapon->def->stats->unknown20
            + weapon->unknown00 + 4;
        if (weapon->heat > 20)
            weapon->heat = 20;
    }
    return 0;
}

// 0x401230
int StartFade(ACTION *action, int value)
{
    int i;

    if (action->ctrlreg) {
        for (i = 0; i < 30; i++) {
            if (!g_Fades[i].action) {
                g_Fades[i].action = action;
                g_Fades[i].value = value;
                g_Fades[i].step = action->ctrlreginc;
                g_Fades[i].count = 1;
                return 0;
            }
        }
    }
    return 0;
}

// 0x401290
int SoundSetAction(ACTION *action, WEAPON *weapon, OBJECT *target, VECTOR *pos)
{
    if (action->soundset) {
        if (target == g_PlayerState.player) {
            PlaySound3(action->soundset, &target->pos, target);
            return 0;
        }
        PlaySound3(action->soundset, pos, target);
    }
    return 0;
}

// 0x4012d0
int SoundSetEndAction(ACTION *action, WEAPON *weapon, OBJECT *target, VECTOR *pos)
{
    if (action->soundsetend) {
        if (target == g_PlayerState.player) {
            PlaySound3(action->soundsetend, &target->pos, target);
            return 0;
        }
        PlaySound3(action->soundsetend, pos, target);
    }
    return 0;
}

// 0x401310
int ParticleAction(ACTION *action, WEAPON *weapon, OBJECT *target, DFINT keep)
{
    WEAPONDEF *def;
    int id;
    ITEMDEF *item;
    PARTICLE particle;

    if (!action->particle)
        return 0;
    if (weapon && weapon->def)
        def = weapon->def;
    else
        def = WeaponDef(target->weapondef);
    memset(&particle, 0, sizeof(particle));
    if (ParticlePosition(&particle, target, action, def))
        particle.type = 2;
    particle.particle = action->particle;
    particle.keep = keep;
    particle.weapon = weapon;
    particle.target = target;
    id = SpawnParticle(&particle, 0);
    if (weapon) {
        item = GetAmmoDef(def->item);
        if (item->shake && weapon->mode == 2)
            MuzzleLight(target, &particle.pos, item->shakeamount);
        if (keep) {
            weapon->particle = id;
            weapon->particlemode = weapon->mode;
        }
    }
    return 0;
}

// 0x4013f0
USERPOINT *ParticlePosition(PARTICLE *particle, OBJECT *target, ACTION *action, WEAPONDEF *def)
{
    int firstperson;
    VECTOR dir;
    int place[6];
    int matrix[16];
    USERPOINT *point;
    MODEL *model;

    if (g_PlayerState.player == target && !g_CamMode && !IsThirdPerson())
        firstperson = 1;
    else
        firstperson = 0;
    model = def->model;
    point = 0;
    if (model && action->point && model->numpoints)
        point = &model->points[action->point - 1];
    if (target == g_PlayerState.player && firstperson && def->fpmodel) {
        model = def->fpmodel;
        if (model && action->fppoint && model->points)
            point = &model->points[action->fppoint - 1];
    }
    if (!point || !model || !model->points) {
        particle->pos = target->pos;
        return point;
    }
    if (target->attach && (!def->fpmodel || !firstperson)) {
        memset(place, 0, sizeof(place));
        VehicleEye(place, &dir, matrix, target->attach, 0, point);
    } else {
        if (g_PlayerState.player == target)
            ObjectMatrix(target, point, matrix, (VECTOR *)place, firstperson, 0);
        else
            ObjectMatrix(target, point, matrix, (VECTOR *)place, 0, 0);
        if ((def->fpmodel && firstperson) || !target->attach)
            PartPointPlace((VECTOR *)place, matrix, &dir, target, point, model);
    }
    particle->pos = *(VECTOR *)place;
    particle->particle = action->particle;
    particle->dir = dir;
    particle->type = 2;
    return point;
}

// 0x4015d0
// The test of the loop is written 30 > i: i < 30 gives other registers
// for the add of value and step.
void UpdateFades(void)
{
    int step;
    int value;
    int i;

    if (!g_FadesInit) {
        for (i = 0; i < 30; i++) {
            g_Fades[i].action = 0;
            g_Fades[i].count = 0;
        }
        g_FadesInit = 1;
    }
    for (i = 0; 30 > i; i++) {
        if (!g_Fades[i].action || g_Fades[i].action < g_Actions || g_Fades[i].action > &g_Actions[511])
            continue;
        step = g_Fades[i].step;
        value = g_Fades[i].value + step;
        if (value < 0) {
            value = 0;
            step = -step;
            if (--g_Fades[i].count <= 0) {
                g_Fades[i].action = 0;
                continue;
            }
        } else if (value > 0xffff) {
            value = 0xffff;
            step = -step;
        }
        if (value > 0x10000)
            g_CtrlRegs[g_Fades[i].action->ctrlreg] = 0x10000;
        else
            g_CtrlRegs[g_Fades[i].action->ctrlreg] = value;
        g_Fades[i].value = value;
        g_Fades[i].step = step;
    }
}

// 0x401680
ACTION *CurrentAction(void)
{
    return g_CurAction;
}

static void ActionError(char *msg, char *name, char *what)
{
    sprintf(msg, "Error parsing action %s", name);
    if (what) {
        strcat(msg, ": ");
        strcat(msg, what);
    }
    Error(msg);
}

static ACTIONFUNC *FindActionFunc(char *name)
{
    int i;

    for (i = 0; i < g_NumActionFuncs; i++)
        if (!_stricmp(name, g_ActionFuncs[i].name))
            return &g_ActionFuncs[i];
    return 0;
}

// 0x401690
// near (2296 of 2352 bytes). Wave 6 found: "function" keeps the count of
// its parameters (tokens->count - 2) in a local and the switch is on that
// local (cases 1 to 4); before, the switch was on tokens->count.
// Left: ours keeps the constant 0 in edi for the whole function (the
// "g_CurAction = 0" of "end" and the "i = 0" of the function search share
// it; without that store the tests are retail's "mov; test"). Retail
// stores the eax that _stricmp returned (it knows that eax is 0 and has no
// `xor %eax,%eax` before the `ret`), and edi is only the index of the
// function search. Because of the zero register, ours merges the error
// block of "soundsetend" with that of "ctrlreg", and the two
// "delaystart" blocks share their atoi tails in the other direction
// (retail jumps from the first block into the second). Tried for the
// store: `return (int)(g_CurAction = 0)`, the 0 through a local, the
// result of _stricmp through a local (VC6 makes it the constant again);
// the function search with a result local, with a `break`, and with an
// index function (adds a test of the index).
int ParseAction(TOKENS *tokens, int unused, char *prefix)
{
    char name[64];
    char msg[256];
    char *key;
    ACTION *action;
    ACTIONFUNC *func;
    int n;

    if (tokens) {
    key = tokens->token[0];
    if (!_stricmp(key, "action")) {
        if (g_CurAction) {
            ActionError(msg, tokens->token[1], "forgot an end");
            return 1;
        }
        if (prefix) {
            strcpy(name, prefix);
            strcat(name, "_");
            strcat(name, tokens->token[1]);
        } else
            strcpy(name, tokens->token[1]);
        action = FindAction(name);
        if (!action)
            action = FreeAction();
        if (!action) {
            ActionError(msg, tokens->token[1], "ran out of action table space");
            return 1;
        }
        InitAction(action);
        strcpy(action->name, name);
        g_CurAction = action;
        return 0;
    }
    if (!_stricmp(key, "end")) {
        g_CurAction = 0;
        return 0;
    }
    if (!g_CurAction)
        return 0;
    if (!_stricmp(key, "particle")) {
        int particle = FindParticle(tokens->token[1]);
        if (!particle) {
            sprintf(msg, "Couldn't find %s (%s) for action (%s)", key, tokens->token[1], g_CurAction->name);
            Error(msg);
            return 1;
        }
        g_CurAction->particle = particle;
    } else if (!_stricmp(key, "particleuserpoint")) {
        strcpy(g_CurAction->userpoint, tokens->token[1]);
    } else if (!_stricmp(key, "soundset")) {
        DFINT soundset = FindSoundSet(tokens->token[1], g_SoundBank);
        if (!soundset) {
            sprintf(msg, "Couldn't find %s (%s) for action (%s)", key, tokens->token[1], g_CurAction->name);
            Error(msg);
            return 1;
        }
        g_CurAction->soundset = soundset;
    } else if (!_stricmp(key, "soundsetend")) {
        DFINT soundset = FindSoundSet(tokens->token[1], g_SoundBank);
        if (!soundset) {
            sprintf(msg, "Couldn't find %s (%s) for action (%s)", key, tokens->token[1], g_CurAction->name);
            Error(msg);
            return 1;
        }
        g_CurAction->soundsetend = soundset;
    } else if (!_stricmp(key, "delaystart")) {
        g_CurAction->delaystart = !_stricmp("auto", tokens->token[1]) ? -1 : atoi(tokens->token[1]);
    } else if (!_stricmp(key, "delay") || !_stricmp(key, "delayend")) {
        g_CurAction->delay = !_stricmp("auto", tokens->token[1]) ? -1 : atoi(tokens->token[1]);
    } else if (!_stricmp(key, "ctrlreginc")) {
        g_CurAction->ctrlreginc = atoi(tokens->token[1]);
    } else if (!_stricmp(key, "ctrlreg")) {
        int ctrlreg = FindCtrlReg(tokens->token[1]);
        if (!ctrlreg) {
            sprintf(msg, "Couldn't find %s (%s) for action (%s)", key, tokens->token[1], g_CurAction->name);
            Error(msg);
            return 1;
        }
        g_CurAction->ctrlreg = ctrlreg;
    } else if (!_stricmp(key, "anim")) {
        strcpy(g_CurAction->anim, tokens->token[1]);
    } else if (!_stricmp(key, "function")) {
        func = FindActionFunc(tokens->token[1]);
        if (!func) {
            g_CurAction->handler = DefaultAction;
            sprintf(msg, "Couldn't find %s (%s) for action (%s)", key, tokens->token[1], g_CurAction->name);
            Error(msg);
            return 0;
        }
        g_CurAction->handler = func->handler;
        n = tokens->count - 2;
        if (n < func->params) {
            sprintf(msg, "Couldn't find %s (%s) for action (%s)", "bad function params", tokens->token[1], g_CurAction->name);
            Error(msg);
            return 1;
        }
        switch (n) {
        case 1:
            g_CurAction->param = atoi(tokens->token[2]);
            break;
        case 2:
            g_CurAction->param = atoi(tokens->token[2]) << 16;
            g_CurAction->param |= atoi(tokens->token[3]) & 0xffff;
            break;
        case 3:
            g_CurAction->param = atoi(tokens->token[2]) << 16;
            g_CurAction->param |= (unsigned char)atoi(tokens->token[3]) << 8;
            g_CurAction->param |= atoi(tokens->token[4]) & 0xff;
            break;
        case 4:
            g_CurAction->param = atoi(tokens->token[2]) << 24;
            g_CurAction->param |= (atoi(tokens->token[3]) & 0xff) << 16;
            g_CurAction->param |= (unsigned char)atoi(tokens->token[4]) << 8;
            g_CurAction->param |= atoi(tokens->token[5]) & 0xff;
            break;
        }
    } else if (!_stricmp(key, "delaystart")) {
        g_CurAction->delaystart = !_stricmp("auto", tokens->token[1]) ? -1 : atoi(tokens->token[1]);
    } else if (!_stricmp(key, "delay") || !_stricmp(key, "delayend")) {
        g_CurAction->delay = !_stricmp("auto", tokens->token[1]) ? -1 : atoi(tokens->token[1]);
    }
    }
    return 0;
}
