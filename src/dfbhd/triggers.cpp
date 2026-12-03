// triggers.cpp -- the triggers of a mission ("Triggers", "Actions",
// "Events", "WinConditions", "LoseConditions"): the bits of the events
// that the objects, the paths and the scripts set, and the tests of the
// conditions.
// Reconstructed for dfsrc from dfbhd.exe (0x444960..0x446c00).

#include <string.h>
#include "dialog.h"
#include "trigger.h"

unsigned int g_TrigBits7fbcc4[0x80][4];                      // 0x7fbcc4
unsigned int g_TrigBits7fc4c8[0x80][2];                      // 0x7fc4c8
int g_PathScriptBits[0x80 * 0x80];                            // 0x7fc8c8
unsigned int g_TrigBits80c8c8[0x80][4];                      // 0x80c8c8
unsigned int g_TrigBits80d0c8[0x40][2];                      // 0x80d0c8
unsigned int g_TrigBits80d2c8[0x80][2];                      // 0x80d2c8
unsigned int g_TrigBits80d6c8[0x80][2];                      // 0x80d6c8
unsigned int g_TrigBits80dad0[0x40][2];                      // 0x80dad0
unsigned int g_TrigBits80dcd0[0x80][2];                      // 0x80dcd0
unsigned int g_TrigBits80e0d4[0x80][4];                      // 0x80e0d4
unsigned int g_TrigBits80e8d8[0x80][2];                      // 0x80e8d8
int g_PathNodeBits[0x40 * 0x80];                              // 0x80ecd8
unsigned int g_TrigBits816cd8[0x40][2];                      // 0x816cd8
unsigned int g_TrigBits816ed8[0x80][2];                      // 0x816ed8
int g_7fc4c4;                                                // 0x7fc4c4
int g_80dacc;                                                // 0x80dacc
int g_80e0d0;                                                // 0x80e0d0
int g_TriggerPhase;                                          // 0x80e8d4
int g_8172d8;                                                // 0x8172d8
int g_NumTriggers;                                           // 0x8172dc
TRIGGER *g_Triggers;                                         // 0x8172e0
int g_NumConds;                                              // 0x8172e4
TRIGACTION *g_Conds;                                         // 0x8172e8
int g_NumActions;                                            // 0x8172ec
TRIGACTION *g_Actions;                                       // 0x8172f0
int g_8172f4;                                                // 0x8172f4
int g_626008 = 1;                                            // 0x626008, changes at each load

// 0x444960: an object reached the node of a path.
void PathNodeReached(int who, int path, int node)
{
    int i = who * 0x80;

    if (node < 32)
        g_PathNodeBits[i + path] |= 1 << node;
}

// 0x444990: the same for the scripts.
void PathNodeScript(unsigned int id, int path, int node)
{
    if (id < 0x80 && node < 32) {
        int i = id * 0x80 + path;
        g_PathScriptBits[i] |= 1 << node;
    }
}

#define SETBIT(a, i, b) (a)[i][(b) >> 5] |= 1 << ((b) & 31)

// 0x4449c0
void SetTrigBit4449c0(int a, int b)
{
    SETBIT(g_TrigBits80dad0, a, b);
}

// 0x4449f0
void SetTrigBit4449f0(int a, int b)
{
    SETBIT(g_TrigBits816cd8, a, b);
}

// 0x444a20
void SetTrigBit444a20(int a, int b)
{
    SETBIT(g_TrigBits80d0c8, a, b);
}

// 0x444a50
void SetTrigBit444a50(unsigned int a, int b)
{
    if (a < 0x80)
        SETBIT(g_TrigBits80d2c8, a, b);
}

// 0x444a80
void SetTrigBit444a80(unsigned int a, int b)
{
    if (a < 0x80)
        SETBIT(g_TrigBits80e8d8, a, b);
}

// 0x444ab0
void SetTrigBit444ab0(unsigned int a, int b)
{
    if (a < 0x80)
        SETBIT(g_TrigBits80d6c8, a, b);
}

// 0x444ae0
void SetTrigBit444ae0(int b, unsigned int a)
{
    if (a < 0x80)
        SETBIT(g_TrigBits816ed8, a, b);
}

// 0x444b10
void SetTrigBit444b10(int b, unsigned int a)
{
    if (a < 0x80)
        SETBIT(g_TrigBits7fc4c8, a, b);
}

// 0x444b40
void SetTrigBit444b40(int b, unsigned int a)
{
    if (a < 0x80)
        SETBIT(g_TrigBits80dcd0, a, b);
}

// 0x444b70
void SetTrigBit444b70(unsigned int a, unsigned int b)
{
    if (a < 0x80 && b < 0x80)
        SETBIT(g_TrigBits7fbcc4, a, (int)b);
}

// 0x444bb0
void SetTrigBit444bb0(unsigned int a, unsigned int b)
{
    if (a < 0x80 && b < 0x80)
        SETBIT(g_TrigBits80e0d4, a, (int)b);
}

// 0x444bf0
void SetTrigBit444bf0(unsigned int a, unsigned int b)
{
    if (a < 0x80 && b < 0x80)
        SETBIT(g_TrigBits80c8c8, a, (int)b);
}

extern int g_ControlKeys;                                    // 0x87236c
extern int g_80dac8;                                         // 0x80dac8
#define g_715793 (*(char *)((char *)&g_MapHeader + 0xfb))    // 0x715793

extern "C" {
int TestTrigger(TRIGGER *t);                                 // 0x444c30
int TestCond(TRIGACTION *c);                                 // 0x4450d0
}

// 0x444c30: the conditions of a trigger, each joined to the result by the
// flags of the one before it (2: or, 4: xor, else and; bit 0 inverts a
// condition). With more than four conditions of the kind 4, the trigger
// also holds when 72 percent of them hold.
int TestTrigger(TRIGGER *t)
{
    int count;
    int hits;
    int vote;
    int total;
    int r;
    int c;
    int i;

    g_80dac8 = g_ControlKeys;
    count = 0;
    vote = 0;
    total = 0;
    hits = 0;
    if (!t->numconds)
        return 1;
    if (g_715793) {
        for (i = 0; i < t->numconds; i++) {
            if (t->conds[i].arg == 4)
                total++;
        }
        if (total > 4)
            vote = 1;
    }
    r = TestCond(t->conds);
    if (t->conds[0].unknown00 & 1)
        r ^= 1;
    if (vote && r) {
        if (t->conds[0].arg == 4)
            hits = 1;
        count = 1;
    }
    for (i = 1; i < t->numconds; i++) {
        c = TestCond(&t->conds[i]);
        if (t->conds[i].unknown00 & 1)
            c ^= 1;
        if (vote && c) {
            if (t->conds[i].arg == 4)
                hits++;
            count++;
        }
        if (t->conds[i - 1].unknown00 & 2)
            r |= c;
        else if (t->conds[i - 1].unknown00 & 4)
            r ^= c;
        else
            r &= c;
    }
    if (vote && !r) {
        if ((float)hits / total >= 0.72f)
            return count - hits >= t->numconds - total;
        return 0;
    }
    return r;
}

extern int g_96c4cc;                                         // 0x96c4cc (world.h: g_PlayerState)
extern OBJECT *g_96c4d0;                                     // 0x96c4d0
extern OBJECT *g_96c4d4[];                                   // 0x96c4d4

extern "C" {
void TriggerWaypoints(TRIGGER *t);                           // 0x444d90
void CycleCamera(int dir);                                   // 0x487f30 (waypoint.cpp)
}

// 0x444d90: near: retail tests the head in eax and copies it to esi after
// the tests (1 byte). The objects of the map that wait for the trigger t (+0x280: its
// number) are reached, with those before them that are linked (+0x287);
// then the reached ones at the head advance.
void TriggerWaypoints(TRIGGER *t)
{
    OBJECT *o;
    int n;
    int i;
    int j;

    n = t - g_Triggers;
    if (n < 0)
        return;
    for (i = 0; i < g_96c4cc; i++) {
        o = g_96c4d4[i];
        if (OBJ_FIELD(o, short, 0x280) > 0 && OBJ_FIELD(o, short, 0x280) == n) {
            OBJ_FIELD(o, char, 0x288) = 1;
            for (j = i - 1; j >= 0; j--) {
                if (!OBJ_FIELD(g_96c4d4[j], char, 0x287))
                    break;
                OBJ_FIELD(g_96c4d4[j], char, 0x288) = 1;
            }
        }
    }
    o = g_96c4d0;
    if (o && OBJ_FIELD(o, char, 0x288)) {
        do
            CycleCamera(1);
        while (g_96c4d0 != o && OBJ_FIELD(g_96c4d0, char, 0x288));
    }
}

// The actions of a trigger run.
inline void RunActions(TRIGGER *t)
{
    int i;

    g_ControlKeys = g_80dac8;
    for (i = 0; i < t->numactions; i++)
        RunAction(&t->actions[i]);
    TriggerWaypoints(t);
}

// 0x444e60: a trigger: when its conditions hold, its actions run (after its
// delay); a trigger with the flag 1 can fire again (after its rearm delay).
void RunTrigger(TRIGGER *t)
{
    if (!t)
        return;
    if (!t->wait && !t->rearm) {
        if (t->fired)
            return;
        if (!TestTrigger(t))
            return;
        t->fired = 1;
        if (t->delay)
            t->wait = t->delay;
        else
            RunActions(t);
        if (t->flags & 1) {
            if (t->rearmdelay) {
                t->rearm = t->rearmdelay;
                return;
            }
            t->fired = 0;
        }
        return;
    }
    if (t->wait) {
        t->wait -= 0x40;
        if (t->wait <= 0) {
            t->wait = 0;
            RunActions(t);
        }
    }
    if (t->rearm) {
        t->rearm -= 0x40;
        if (t->rearm <= 0) {
            t->rearm = 0;
            t->fired = 0;
        }
    }
}

// 0x444f80: near: retail compares the count in memory before the loop (1
// byte). Runs a quarter of the triggers (each frame another quarter).
void UpdateTriggers(void)
{
    int n = (g_NumTriggers + 7) >> 2;
    int i = g_TriggerPhase * n;
    TRIGGER *t;

    if (g_TriggerPhase == 0)
        UpdateOutTime();
    t = &g_Triggers[i];
    for (n += i; i < g_NumTriggers && i < n; i++, t++) {
        if (!(t->flags & 6))
            RunTrigger(t);
    }
    g_TriggerPhase = (g_TriggerPhase + 1) & 3;
}

// 0x444ff0: tests that a trigger has the action 0x27 with the argument 1
// or 2.
int HasAction27(void)
{
    TRIGGER *t;
    TRIGACTION *a;
    int i;
    int j;

    for (i = 0, t = g_Triggers; i < g_NumTriggers; i++, t++) {
        for (j = 0; j < t->numactions; j++) {
            a = &t->actions[j];
            if (a->type == 0x27 && (a->arg == 1 || a->arg == 2))
                return 1;
        }
    }
    return 0;
}

// 0x445050: runs the triggers with the flag 2.
void RunTriggers2(void)
{
    TRIGGER *t;
    int i;

    for (i = 0, t = g_Triggers; i < g_NumTriggers; i++, t++) {
        if (t->flags & 2)
            RunTrigger(t);
    }
}

// 0x445090: runs the triggers with the flag 4.
void RunTriggers4(void)
{
    TRIGGER *t;
    int i;

    for (i = 0, t = g_Triggers; i < g_NumTriggers; i++, t++) {
        if (t->flags & 4)
            RunTrigger(t);
    }
}

// 0x4458f0
void GetTrigValues4458f0(int *a, int *b)
{
    *a = g_7fc4c4;
    *b = g_8172d8;
}

// 0x445910
void GetTrigValues445910(int *a, int *b)
{
    *a = g_80dacc;
    *b = g_80e0d0;
}

// 0x445930: near: the loop shape differs (24 bytes). The conditions on an area: the identifier of the area becomes
// its index; a condition on an empty or unknown area is removed.
void ResolveAreas(void)
{
    TRIGGER *t;
    TRIGACTION *c;
    int *p;
    int i;
    int j;
    int k;

    for (i = 0, t = g_Triggers; i < g_NumTriggers; i++, t++) {
        for (j = 0; j < t->numconds; j++) {
            c = &t->conds[j];
            p = 0;
            if ((c->type == 1 || c->type == 2) && c->arg == 10)
                p = &c->unknown10;
            else if (c->type == 7 && c->arg == 0x25)
                p = &c->unknown0c;
            if (p == 0)
                continue;
            for (k = 0; k < g_NumAreas; k++) {
                if (g_Areas[k].id == *p) {
                    if (g_Areas[k].x1 == g_Areas[k].x2 || g_Areas[k].y1 == g_Areas[k].y2) {
                        c->type = 0;
                        t->conds[j].arg = 0;
                    } else
                        *p = k;
                    break;
                }
            }
            if (k == g_NumAreas) {
                t->conds[j].type = 0;
                t->conds[j].arg = 0;
            }
        }
    }
}

// 0x445a40: the actions on an area: the area is copied into the action;
// an action on an empty or unknown area is removed. (Retail writes the
// index of the area to +0x0c and then x1 to the same field.)
void ResolveActionAreas(void)
{
    TRIGGER *t;
    TRIGACTION *a;
    AREA *ar;
    int i;
    int j;
    int k;

    for (i = 0, t = g_Triggers; i < g_NumTriggers; i++, t++) {
        for (j = 0; j < t->numactions; j++) {
            a = &t->actions[j];
            if (a->type == 0xc || a->type == 0xd) {
                for (k = 0, ar = g_Areas; k < g_NumAreas; k++, ar++) {
                    if (ar->id == a->unknown0c) {
                        if (ar->x1 == ar->x2 || ar->y1 == ar->y2) {
                            a->type = 0;
                        } else {
                            a->unknown0c = k;
                            t->actions[j].unknown0c = ar->x1;
                            t->actions[j].unknown14 = ar->y1;
                            t->actions[j].unknown18 = ar->x2;
                            t->actions[j].unknown1c = ar->y2;
                        }
                        break;
                    }
                }
                if (k == g_NumAreas)
                    t->actions[j].type = 0;
            }
        }
    }
}

// 0x445b40: loads the triggers from a file (f), or from the open file of
// file.c (f is 0).
void LoadTriggers(FILE *f)
{
    int size1;
    int size2;
    int size3;
    int i;

    ClearTriggers();
    if (f) {
        fread(&g_NumTriggers, 4, 1, f);
        fread(&g_NumConds, 4, 1, f);
        fread(&g_NumActions, 4, 1, f);
    } else {
        file_ReadEx(&g_NumTriggers, 4);
        file_ReadEx(&g_NumConds, 4);
        file_ReadEx(&g_NumActions, 4);
    }
    size1 = g_NumTriggers * sizeof(TRIGGER);
    size2 = g_NumConds * sizeof(TRIGACTION);
    size3 = g_NumActions * sizeof(TRIGACTION);
    g_Triggers = (TRIGGER *)fmem_AllocNamed(size1, 0x10, 0, "Events");
    g_Conds = (TRIGACTION *)fmem_AllocNamed(size2, 0x10, 0, "Triggers");
    g_Actions = (TRIGACTION *)fmem_AllocNamed(size3, 0x10, 0, "Actions");
    if (f) {
        fread(g_Triggers, size1, 1, f);
        fread(g_Conds, size2, 1, f);
        fread(g_Actions, size3, 1, f);
    } else {
        file_ReadEx(g_Triggers, size1);
        file_ReadEx(g_Conds, size2);
        file_ReadEx(g_Actions, size3);
    }
    for (i = 0; i < g_NumTriggers; i++) {
        g_Triggers[i].conds = &g_Conds[(int)g_Triggers[i].conds];
        g_Triggers[i].actions = &g_Actions[(int)g_Triggers[i].actions];
    }
    ResolveAreas();
    ResolveActionAreas();
    g_8172f4 = 0;
    g_TriggerPhase = 0;
    g_626008 ^= 1;
}

// 0x445cf0: frees the triggers and clears the bits of the events.
void ClearTriggers(void)
{
    if (g_Triggers) {
        fmem_Free(g_Triggers);
        g_Triggers = 0;
    }
    if (g_Conds) {
        fmem_Free(g_Conds);
        g_Conds = 0;
    }
    if (g_Actions) {
        fmem_Free(g_Actions);
        g_Actions = 0;
    }
    memset(g_PathNodeBits, 0, sizeof(g_PathNodeBits));
    memset(g_PathScriptBits, 0, sizeof(g_PathScriptBits));
    memset(g_TrigBits80dad0, 0, sizeof(g_TrigBits80dad0));
    memset(g_TrigBits80d0c8, 0, sizeof(g_TrigBits80d0c8));
    memset(g_TrigBits816cd8, 0, sizeof(g_TrigBits816cd8));
    memset(g_TrigBits816ed8, 0, sizeof(g_TrigBits816ed8));
    memset(g_TrigBits80dcd0, 0, sizeof(g_TrigBits80dcd0));
    memset(g_TrigBits7fc4c8, 0, sizeof(g_TrigBits7fc4c8));
    memset(g_TrigBits80d2c8, 0, sizeof(g_TrigBits80d2c8));
    memset(g_TrigBits80d6c8, 0, sizeof(g_TrigBits80d6c8));
    memset(g_TrigBits80e8d8, 0, sizeof(g_TrigBits80e8d8));
    memset(g_TrigBits7fbcc4, 0, sizeof(g_TrigBits7fbcc4));
    memset(g_TrigBits80c8c8, 0, sizeof(g_TrigBits80c8c8));
    g_NumTriggers = 0;
    g_NumConds = 0;
    g_NumActions = 0;
    memset(g_TrigBits80e0d4, 0, sizeof(g_TrigBits80e0d4));
    g_7fc4c4 = 0;
    g_8172d8 = 0;
    g_80dacc = 0;
    g_80e0d0 = 0;
    g_8172f4 = 0;
    ResetOutTime();
}

// 0x446700: the effect of an object ends.
void EffectObjectFn(EFFECT *effect, OBJECT *obj)
{
    if (obj && effect == obj->effect)
        obj->effect = 0;
}

// 0x446730: starts the effects of the effect objects (0x17c8) with the
// identifier id.
void StartEffectObjects(int id)
{
    PARTICLE p;
    OBJECT *obj = g_PathObjects;
    int i;

    memset(&p, 0, sizeof(p));
    for (i = 0; i < g_NumPathObjects; i++, obj++) {
        if (obj->def && obj->def->kind == 0x17c8 && obj->speed == id) {
            p.name = (char *)&obj->doormask;
            p.particle = 0;
            p.target = obj;
            p.type = 1;
            p.pos = obj->pos;
            p.dir.x = 0;
            p.dir.y = 0;
            p.dir.z = 0;
            p.keep = (int)EffectObjectFn;
            p.weapon = (WEAPON *)obj;
            obj->effect = SpawnParticle(&p, 0);
        }
    }
}
