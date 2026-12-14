// triggers.cpp -- the triggers of a mission ("Triggers", "Actions",
// "Events", "WinConditions", "LoseConditions"): the bits of the events
// that the objects, the paths and the scripts set, and the tests of the
// conditions.
// Reconstructed for dfsrc from dfbhd.exe (0x444960..0x446c00).

#include "dfint.h"
#include <stdio.h>
#include "hudblock.h"
#include <string.h>
#include "dialog.h"
#include "trigger.h"
#include "player.h"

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
int g_80dac8;                                                // 0x80dac8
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

#ifdef DFSRC_MODERN
    /* (only the groups of the table: RETAIL_BUGS.md, "The path bits") */
    if ((unsigned int)who >= 0x40 || (unsigned int)path >= 0x80)
        return;
#endif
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


extern "C" {
void TriggerWaypoints(TRIGGER *t);                           // 0x444d90
void CycleCamera(int dir);                                   // 0x487f30 (waypoint.cpp)
}

// 0x444d90: the objects of the map that wait for the trigger t (+0x280: its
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
    for (i = 0; i < g_PlayerState.unknown23c; i++) {
        o = g_PlayerState.objects[i];
        if (OBJ_FIELD(o, short, 0x280) > 0 && OBJ_FIELD(o, short, 0x280) == n) {
            OBJ_FIELD(o, char, 0x288) = 1;
            for (j = i - 1; j >= 0; j--) {
                if (!OBJ_FIELD(g_PlayerState.objects[j], char, 0x287))
                    break;
                OBJ_FIELD(g_PlayerState.objects[j], char, 0x288) = 1;
            }
        }
    }
    o = ((OBJECT*)g_PlayerState.unknown240);
    if (o) {
        OBJECT *first = o;
        while (OBJ_FIELD(o, char, 0x288)) {
            CycleCamera(1);
            o = ((OBJECT*)g_PlayerState.unknown240);
            if (o == first)
                break;
        }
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

// 0x444f80: runs a quarter of the triggers (each frame another quarter).
void UpdateTriggers(void)
{
    int n = (g_NumTriggers + 7) >> 2;
    int i = g_TriggerPhase * n;
    int start;
    TRIGGER *t;

    if (g_TriggerPhase == 0)
        UpdateOutTime();
    t = &g_Triggers[i];
    for (start = i; i < g_NumTriggers && i < start + n; i++, t++) {
        if (!(t->flags & 6))
            RunTrigger(t);
    }
    g_TriggerPhase = (g_TriggerPhase + 1) & 3;
}

// 0x444f80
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

#include "session.h"
extern struct SCRIPTSTATE g_ScriptState;                     // 0x9d84c0 (script.cpp)
#include "blk_items.h"
extern int g_817644;                                         // 0x817644 (farp.cpp)
int RadioActive(void);                                       // 0x443770 (radiomsg.cpp)
int ObjectInArea(struct AREACOND *c);                        // 0x441250 (dlgitems.cpp)
extern "C" {
int GroupInArea(struct AREATEST *t);                         // 0x43cfc0 (savegame.cpp)
int GroupCarries(int group, int carried);                    // 0x43d0e0 (savegame.cpp)
int OutTime(void);                                           // 0x43cfb0 (savegame.cpp)
int SatchelInArea(int *args);                                // 0x4d5590 (landmine.cpp)
}

// The bit b of the row i of a table of bits.
#define TESTBIT(a, i, b) (((a)[i][(b) >> 5] & (1 << ((b) & 31))) != 0)
// A key of the control (g_ControlKeys) that the trigger takes.
inline int CtrlKey(unsigned int m)
{
    if (g_ControlKeys & m) {
        g_80dac8 ^= m;
        return 1;
    }
    return 0;
}

// 0x4450d0: a condition of a trigger (its kind +0x04 and its test +0x08):
// the bits of the events of the groups (1) and the objects (2), a
// trigger that fired (3), a variable of the script (4), the phase (5),
// the game (6) and the keys and the other states (7).
// near: retail shares the mask of the keys 0x20 and 0x21 (8 bytes).
int TestCond(TRIGACTION *c)
{
    TRIGGER *t;

    switch (c->type) {
    case 1:
        switch (c->arg) {
        case 1:
            return TESTBIT(g_TrigBits80dad0, c->unknown0c, c->unknown10);
        case 2:
            return TESTBIT(g_TrigBits80d0c8, c->unknown0c, c->unknown10);
        case 13:
            return TESTBIT(g_TrigBits816cd8, c->unknown0c, c->unknown10);
        case 3:
            return g_Groups[c->unknown0c].state == 2;
        case 14:
            return g_Groups[c->unknown0c].state == 1;
        case 4:
            if (g_Groups[c->unknown0c].alive <= 0)
                return 1;
            break;
        case 5:
            if (g_Groups[c->unknown0c].alive > 0)
                return 1;
            break;
        case 6:
            return c->unknown10 <= g_Groups[c->unknown0c].count - g_Groups[c->unknown0c].alive;
        case 7:
#ifdef DFSRC_MODERN
            /* (a number past the table: no bit, in place of a read past it) */
            if ((unsigned int)c->unknown0c >= 0x40 || (unsigned int)c->unknown10 >= 0x80)
                return 0;
#endif
            return (g_PathNodeBits[c->unknown0c * 0x80 + c->unknown10] & (1 << c->unknown14)) != 0;
        case 9:
            return g_Groups[c->unknown0c].count == g_Groups[c->unknown0c].alive;
        case 10:
            return GroupInArea((struct AREATEST *)c);
        case 11:
            return GroupCarries(c->unknown0c, c->unknown10);
        case 12:
            return c->unknown10 <= g_Groups[c->unknown0c].alive;
        case 16:
            return TESTBIT(g_TrigBits816ed8, c->unknown10, c->unknown0c);
        case 15:
            return TESTBIT(g_TrigBits80dcd0, c->unknown10, c->unknown0c);
        case 17:
            return TESTBIT(g_TrigBits7fc4c8, c->unknown10, c->unknown0c);
        }
        break;
    case 2:
        switch (c->arg) {
        case 16:
            return TESTBIT(g_TrigBits7fbcc4, c->unknown0c, c->unknown10);
        case 15:
            return TESTBIT(g_TrigBits80c8c8, c->unknown0c, c->unknown10);
        case 17:
            return TESTBIT(g_TrigBits80e0d4, c->unknown0c, c->unknown10);
        case 3:
            return HasAIState(c->unknown0c, 2);
        case 14:
            return HasAIState(c->unknown0c, 1);
        case 4:
            return IsAlive(c->unknown0c) == 0;
        case 5:
            return IsAlive(c->unknown0c);
        case 6:
            return DamageAtLeast(c->unknown0c, c->unknown10);
        case 7:
#ifdef DFSRC_MODERN
            /* (an object's number, 10000 or more: PathNodeScript keeps the
             * numbers under 0x80 only, so no bit; retail read past the
             * table, a crash on Linux) */
            if ((unsigned int)c->unknown0c >= 0x80 || (unsigned int)c->unknown10 >= 0x80)
                return 0;
#endif
            return (g_PathScriptBits[c->unknown0c * 0x80 + c->unknown10] & (1 << c->unknown14)) != 0;
        case 9:
            return FullHealth(c->unknown0c);
        case 10:
            return ObjectInArea((struct AREACOND *)c);
        case 11:
            return IsHeldByGroup(c->unknown0c, c->unknown10);
        case 12:
            return HealthAtLeast(c->unknown0c, c->unknown10);
        case 1:
            return TESTBIT(g_TrigBits80d2c8, c->unknown0c, c->unknown10);
        case 2:
            return TESTBIT(g_TrigBits80d6c8, c->unknown0c, c->unknown10);
        case 13:
            return TESTBIT(g_TrigBits80e8d8, c->unknown0c, c->unknown10);
        }
        break;
    case 3:
        t = &g_Triggers[c->unknown0c];
        if (t->fired && !t->wait)
            return 1;
        break;
    case 4:
        switch (c->arg) {
        case 1:
            return ((int *)&g_ScriptState)[c->unknown0c] == c->unknown10;
        case 2:
            return ((int *)&g_ScriptState)[c->unknown0c] < c->unknown10;
        case 3:
            return c->unknown10 < ((int *)&g_ScriptState)[c->unknown0c];
        case 4:
            return ((int *)&g_ScriptState)[c->unknown0c] <= c->unknown10;
        case 5:
            return c->unknown10 <= ((int *)&g_ScriptState)[c->unknown0c];
        }
        break;
    case 5:
        return g_626008;
    case 6:
        switch (c->arg) {
        case 2:
        case 3:
            return RadioActive();
        case 1:
            if (!g_Multiplayer)
                return (unsigned char)~g_GameFlags >> 5 & 1;
            break;
        }
        break;
    case 7:
        switch (c->arg) {
        case 0x12:
            return OBJ_FIELD(g_PlayerState.player->info, int, 0x34) & 0x200;
        case 0x13:
            return CtrlKey(0x4000000);
        case 0x25:
            return SatchelInArea((int *)c);
        case 0x15:
            return CtrlKey(0x10000000);
        case 0x14:
            return CtrlKey(0x8000000);
        case 0x16:
            return CtrlKey(0x400);
        case 0x17:
            return CtrlKey(0x800);
        case 0x18:
            return CtrlKey(0x1000);
        case 0x19:
            return CtrlKey(0x2000);
        case 0x1a:
            return ~g_bf01c8 & 1;
        case 0x1b:
            return g_bf01c8 & 1;
        case 0x1c:
            return CtrlKey(0x20000000);
        case 0x1d:
            return CtrlKey(0x4000);
        case 0x1e:
            return CtrlKey(0x8000);
        case 0x1f:
            return g_817644;
        case 0x20:
            return CtrlKey(1 << c->unknown0c);
        case 0x21:
            return CtrlKey(1 << (c->unknown0c + 15));
        case 0x22:
            return DialogQueued(c->unknown0c) == 0;
        case 0x23:
            return DialogDone(c->unknown0c);
        case 0x24:
            return c->unknown0c <= OutTime();
        }
        break;
    }
    return 0;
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
// near (252 of 254 bytes): retail makes a with lea from t->actions and
// then reads the type through it, and keeps the count of the areas in
// eax; ours reads the type with an index and uses ebx. Tried: a with
// "t->actions + j", the type in a local, a made after the test,
// g_Areas[k], ar set before the loop or first in the for, a declared
// in the loop, a made from a byte offset.
// Tried in wave 5: the area loop as a do-while in `if (g_NumAreas > 0)`
// (273 bytes), ar = &g_Areas[k] in the loop (254 bytes, more
// differences), a while loop with k and ar set before it (our code
// again), the id compared through t->actions[j] (254 bytes, more
// differences). Retail sets ar after the first test of the count; no
// form gave that.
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


struct RECTCOND;
void DoorUpdate(OBJECT *obj, int event, int arg);            // 0x404cb0 (objtype.cpp)
void GroupAction(RECTCOND *c);                               // 0x43e570 (dlgitems.cpp)
void SideInRect(RECTCOND *c);                                // 0x43efa0 (dlgitems.cpp)
void ObjectAIState(RECTCOND *c);                             // 0x440b40 (dlgitems.cpp)
extern int g_NumObjects2;                                    // 0x683f14 (items.cpp)
extern OBJECT *g_Objects2;                                   // 0x715908 (items.cpp)
extern int g_NumObjectsB;                                    // 0x70dddc (items.cpp)
extern OBJECT *g_ObjectsB;                                   // 0x715904 (items.cpp)
#define g_WinDirective ((unsigned char *)&g_MapHeader + 0xbb)  // 0x715753, a field of g_MapHeader
#define g_LoseDirective ((unsigned char *)&g_MapHeader + 0xc3) // 0x71575b
extern struct SCRIPTSTATE g_ScriptState;                     // 0x9d84c0 (script.cpp)
extern int g_9f3710;                                         // 0x9f3710 (gameloop.cpp)
extern DFINT g_Snd_NEW_GOAL;                                   // 0xa021a4 (dbf.cpp)
extern int g_PathScriptBits[];                               // 0x7fc8c8
extern int g_PathNodeBits[];                                 // 0x80ecd8
extern int g_8172d8, g_80dacc, g_80e0d0, g_8172f4;
#define g_ScriptVars ((int *)&g_ScriptState)                 // 0x9d84c0
#define g_WinShow (*((unsigned char *)&g_MapHeader + 0x106))  // 0x71579e
#define g_LoseShow (*((unsigned char *)&g_MapHeader + 0x107)) // 0x71579f
#define g_WinPoints ((unsigned char *)&g_MapHeader + 0x22b)  // 0x7158c3
extern "C" {
void ChangeGroup(int group, int newgroup);                   // 0x43cd80 (savegame.cpp)
void SetGroupSide(int group, int side);                      // 0x43ce50 (savegame.cpp; it takes a char)
int KillGroup(int group);                                    // 0x43d570 (savegame.cpp)
void SetGroupPath(int group, int path, int node);            // 0x43e0c0 (dlgitems.cpp)
void SetScriptTimer(int n, int seconds);                     // 0x43e370 (dlgitems.cpp)
void MoveGroupToMarker(int group, int id);                   // 0x43f040 (dlgitems.cpp)
void FinishGroup(int group);                                 // 0x43f3a0 (dlgitems.cpp)
void SetGroup(int id, int group);                            // 0x43f4a0 (dlgitems.cpp)
void SetGroupValue3(int group, int value);                   // 0x43f560
void SetGroupValue2(int group, int value);                   // 0x43f5e0
void SetGroupValue1(int group, int value);                   // 0x43f660
void SetGroupValue0(int group, int value);                   // 0x43f6e0
void SetObjectValue3(int id, int value);                     // 0x43f760
void SetObjectValue2(int id, int value);                     // 0x43f7d0
void SetObjectValue1(int id, int value);                     // 0x43f840
void SetObjectValue0(int id, int value);                     // 0x43f8b0
void SetObjectSide(int id, int side);                        // 0x43f920
void KillObjectId(int id);                                   // 0x43f9b0
void SetObjectPath(int id, int path, int node);              // 0x440900
void SetObjectTime(int id, int seconds);                     // 0x440aa0
void MoveObjectToMarker(int id, int marker);                 // 0x440cf0
void FinishObjectId(int id);                                 // 0x440f90
void RadioConvoy(int id, int marker);                        // 0x443c20 (radiomsg.cpp)
void RadioHeli(int id, int marker);                          // 0x443df0 (radiomsg.cpp)
void StartEffectObjects(int id);                             // 0x446730
int ScSSNUse(int *id);                                       // 0x494f20 (script.cpp)
void ServerGameOver(int winner);                             // 0x4a3540 (srvgame.cpp)
void CountScore(int unused, int points);                     // 0x4a5ab0 (srvgame.cpp)
char *GameText2(char *section, char *key);                   // 0x4b4ea0 (gameloop.cpp)
void TriggeredText(int id);                                  // 0x4b5ba0 (gameloop.cpp)
void PlayDialogNumber(int n);                                // 0x4be1f0 (dbf.cpp)
void PlaySound2(DFINT sound, VECTOR *pos);                     // 0x4be910 (dbf.cpp)
void SetHudOn(int on);                                       // 0x500f70 (hud.cpp)
void SetHudValue(int i, int v);                              // 0x50a990 (hudmisc.cpp)
void SetLightScale(int i, int on);                           // 0x50c010 (lights.cpp)
void ShowScoreText(char *text, int win);                     // 0x51c630 (scores.cpp; it takes two arguments)
void SetStatsTitle(char *title, int mode);                   // 0x51c660 (scores.cpp)
void SetStatsName(char *name);                               // 0x51c6a0 (scores.cpp)
void ShowObjective(int i, int win, int show);                // 0x51c6d0 (scores.cpp)

// 0x445e20: runs an action of a trigger.
void RunAction(TRIGACTION *a)
{
    int id;
    int i;
    OBJECT *o;
    char key[32];

    switch (a->type) {
    case 1:
        SetGroupPath(a->unknown0c, a->unknown10, a->unknown14);
        break;
    case 2:
        KillGroup(a->unknown0c);
        break;
    case 3:
        GroupAction((RECTCOND *)a);
        break;
    case 4:
        FinishGroup(a->unknown0c);
        break;
    case 5:
        switch (a->arg) {
        case 1:
            g_ScriptVars[a->unknown0c] = a->unknown10;
            break;
        case 2:
            g_ScriptVars[a->unknown0c] += a->unknown10;
            break;
        case 3:
            g_ScriptVars[a->unknown0c] -= a->unknown10;
            break;
        case 4:
            g_ScriptVars[a->unknown0c]++;
            break;
        case 5:
            g_ScriptVars[a->unknown0c]--;
            break;
        }
        break;
    case 6:
        TriggeredText(a->unknown0c);
        break;
    case 7:
        if (g_9f2194 && (a->unknown10 == 1 || !g_9f3710))
            PlayDialogNumber(a->unknown0c);
        break;
    case 8:
        ServerGameOver(1);
        break;
    case 9:
        ServerGameOver(2);
        break;
    case 10:
        ServerGameOver(0);
        break;
    case 0xb:
        SetScriptTimer(a->unknown0c, a->unknown10);
        break;
    case 0xc:
    case 0xd:
        SideInRect((RECTCOND *)a);
        break;
    case 0xe:
        if (!(g_7fc4c4 & (1 << a->unknown0c))) {
            g_7fc4c4 |= 1 << a->unknown0c;
            CountScore(a->unknown0c, g_WinPoints[a->unknown0c] * 100);
            if (!g_9f3710) {
                sprintf(key, "STRWINMSG%03i", g_WinDirective[a->unknown0c]);
                ShowScoreText(GameText2("WinConditions", key), 1);
            }
            if (g_WinShow & (1 << (a->unknown0c - 1))) {
                sprintf(key, "STRWINMSG%03i", g_WinDirective[a->unknown0c]);
                SetStatsTitle(GameText2("WinConditions", key), 1);
            }
        }
        break;
    case 0xf:
        g_8172d8 |= 1 << a->unknown0c;
        if (!g_9f3710) {
            sprintf(key, "STRLOSEMSG%03i", g_LoseDirective[a->unknown0c]);
            ShowScoreText(GameText2("LoseConditions", key), 0);
            SetStatsName(GameText2("LoseConditions", key));
            if ((1 << (a->unknown0c - 1)) & g_LoseShow) {
                sprintf(key, "STRLOSEMSG%03i", g_LoseDirective[a->unknown0c]);
                SetStatsTitle(GameText2("LoseConditions", key), 0);
            }
        }
        break;
    case 0x23:
        if (a->unknown10)
            g_80dacc |= 1 << a->unknown0c;
        else
            g_80dacc &= ~(1 << a->unknown0c);
        ShowObjective(a->unknown0c, 1, a->unknown10);
        if (g_PlayerState.player && a->unknown10)
            PlaySound2(g_Snd_NEW_GOAL, &g_PlayerState.player->pos);
        break;
    case 0x24:
        if (a->unknown10)
            g_80e0d0 |= 1 << a->unknown0c;
        else
            g_80e0d0 &= ~(1 << a->unknown0c);
        ShowObjective(a->unknown0c, 0, a->unknown10);
        break;
    case 0x10:
        SetGroupSide(a->unknown0c, a->unknown10);
        break;
    case 0x11:
        ChangeGroup(a->unknown0c, a->unknown10);
        break;
    case 0x12:
        MoveGroupToMarker(a->unknown0c, a->unknown10);
        break;
    case 0x13:
        SetObjectPath(a->unknown0c, a->unknown10, a->unknown14);
        break;
    case 0x14:
        KillObjectId(a->unknown0c);
        break;
    case 0x15:
        ObjectAIState((RECTCOND *)a);
        break;
    case 0x16:
        FinishObjectId(a->unknown0c);
        break;
    case 0x17:
        SetObjectTime(a->unknown0c, a->unknown10);
        break;
    case 0x18:
        SetObjectSide(a->unknown0c, a->unknown10);
        break;
    case 0x19:
        SetGroup(a->unknown0c, a->unknown10);
        break;
    case 0x1a:
        MoveObjectToMarker(a->unknown0c, a->unknown10);
        break;
    case 0x1b:
        StartEffectObjects(a->unknown0c);
        break;
    case 0x1c:
        switch (a->arg) {
        case 0x25:
            SetHudValue(a->unknown0c, a->unknown10);
            break;
        case 0x26:
            g_ControlKeys = 0;
            break;
        case 0x27:
            g_8172f4 = a->unknown0c == 0;
            break;
        }
        break;
    case 0x1e:
        id = a->unknown0c;
        for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++)
            if (o->group == id && o->func22c == DoorUpdate)
                DoorUpdate(o, 7, 0);
        for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++)
            if (o->group == id && o->func22c == DoorUpdate)
                DoorUpdate(o, 7, 0);
        break;
    case 0x1f:
        id = a->unknown0c;
        for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++)
            if (o->group == id && o->func22c == DoorUpdate)
                DoorUpdate(o, 8, 0);
        for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++)
            if (o->group == id && o->func22c == DoorUpdate)
                DoorUpdate(o, 8, 0);
        break;
    case 0x20:
#ifdef DFSRC_MODERN
        if ((unsigned int)a->unknown0c < 0x40)      /* (not past the table) */
#endif
        memset(&g_PathNodeBits[a->unknown0c * 0x80], 0, 0x80);
        break;
    case 0x21:
#ifdef DFSRC_MODERN
        if ((unsigned int)a->unknown0c < 0x80)      /* (not past the table) */
#endif
        memset(&g_PathScriptBits[a->unknown0c * 0x80], 0, 0x80);
        break;
    case 0x22:
        OBJ_FIELD(&g_Triggers[a->unknown0c], char, 0x14) = 0;
        break;
    case 0x25:
        ScSSNUse(&a->unknown0c);
        break;
    case 0x26:
        SetLightScale(a->unknown0c, a->unknown10);
        break;
    case 0x27:
        switch (a->arg) {
        case 1:
            RadioConvoy(a->unknown0c, a->unknown10);
            break;
        case 2:
            RadioHeli(a->unknown0c, a->unknown10);
            break;
        }
        break;
    case 0x28:
        SetHudOn(a->unknown0c);
        break;
    case 0x2a:
        SetObjectValue1(a->unknown0c, a->unknown10);
        break;
    case 0x2b:
        SetObjectValue0(a->unknown0c, a->unknown10);
        break;
    case 0x2c:
        SetObjectValue3(a->unknown0c, a->unknown10);
        break;
    case 0x2d:
        SetObjectValue2(a->unknown0c, a->unknown10);
        break;
    case 0x2e:
        SetGroupValue1(a->unknown0c, a->unknown10);
        break;
    case 0x2f:
        SetGroupValue0(a->unknown0c, a->unknown10);
        break;
    case 0x30:
        SetGroupValue3(a->unknown0c, a->unknown10);
        break;
    case 0x31:
        SetGroupValue2(a->unknown0c, a->unknown10);
        break;
    }
}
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
            p.keep = (DFINT)EffectObjectFn;
            p.weapon = (WEAPON *)obj;
            obj->effect = SpawnParticle(&p, 0);
        }
    }
}
