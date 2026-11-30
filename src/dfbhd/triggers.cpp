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
int g_PathNodeBits[0x80 * 0x80];                              // 0x80ecd8
unsigned int g_TrigBits816cd8[0x40][2];                      // 0x816cd8
unsigned int g_TrigBits816ed8[0x80][2];                      // 0x816ed8

// 0x444960: near: retail ORs into the array in memory. An object reached the node of a path.
void PathNodeReached(int who, int path, int node)
{
    if (node < 32)
        g_PathNodeBits[who * 0x80 + path] |= 1 << node;
}

// 0x444990: near (as 0x444960). The same for the scripts.
void PathNodeScript(unsigned int id, int path, int node)
{
    if (id < 0x80 && node < 32)
        g_PathScriptBits[id * 0x80 + path] |= 1 << node;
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
