// radiomsg.cpp -- the radio messages of the helicopters and the convoys
// (H_BHawkN, DltB086C.wav): the eight radio slots, their save and load.
// Reconstructed for dfsrc from dfbhd.exe (0x443500..0x444960).

#include <stdlib.h>
#include <string.h>
#include "dialog.h"

// A radio slot (0x34 bytes, eight at 0x7fbb20). The save game has the
// same structure, with indexes for the pointers.
struct RADIOMSG {
    OBJECT *obj0;                               // +0x00
    OBJECT *obj1;                               // +0x04
    OBJECT *obj2;                               // +0x08
    OBJECT *obj3;                               // +0x0c
    VECTOR pos;                                 // +0x10
    int unknown1c;                              // +0x1c
    int unknown20;                              // +0x20, 9: free
    int unknown24;                              // +0x24
    int unknown28;                              // +0x28
    int unknown2c;                              // +0x2c
    int unknown30;                              // +0x30
};

// The global of the constructor 0x443500.
struct RADIOINIT {
    RADIOINIT() {}
};

RADIOINIT g_RadioInit;
RADIOMSG g_RadioMsgs[8];                                     // 0x7fbb20
int g_RadioActive;                                           // 0x7fbcc0

void UpdateRadioMsg(RADIOMSG *m);                             // 0x4440e0

// 0x443510: empties the radio slots.
void ClearRadio(void)
{
    int i;

    g_RadioActive = 0;
    for (i = 0; i < 8; i++) {
        g_RadioMsgs[i].unknown20 = 9;
        g_RadioMsgs[i].obj3 = 0;
        g_RadioMsgs[i].unknown24 = 0;
        g_RadioMsgs[i].obj1 = 0;
        g_RadioMsgs[i].obj2 = 0;
        g_RadioMsgs[i].obj0 = 0;
        g_RadioMsgs[i].unknown28 = 0;
        g_RadioMsgs[i].unknown2c = 0;
    }
}

// 0x443550: saves the radio slots.
void SaveRadio(RADIOMSG *s)
{
    int i;

    s->unknown30 = g_RadioActive;
    for (i = 0; i < 8; i++) {
        s[i].unknown20 = g_RadioMsgs[i].unknown20;
        s[i].unknown24 = g_RadioMsgs[i].unknown24;
        s[i].unknown28 = g_RadioMsgs[i].unknown28;
        s[i].unknown2c = g_RadioMsgs[i].unknown2c;
        s[i].pos = g_RadioMsgs[i].pos;
        s[i].unknown1c = g_RadioMsgs[i].unknown1c;
        if (g_RadioMsgs[i].obj3)
            s[i].obj3 = (OBJECT *)PointerToIndex((int)g_RadioMsgs[i].obj3);
        else
            s[i].obj3 = 0;
        if (g_RadioMsgs[i].obj1)
            s[i].obj1 = (OBJECT *)PointerToIndex((int)g_RadioMsgs[i].obj1);
        else
            s[i].obj1 = 0;
        if (g_RadioMsgs[i].obj2)
            s[i].obj2 = (OBJECT *)PointerToIndex((int)g_RadioMsgs[i].obj2);
        else
            s[i].obj2 = 0;
        if (g_RadioMsgs[i].obj0)
            s[i].obj0 = (OBJECT *)PointerToIndex((int)g_RadioMsgs[i].obj0);
        else
            s[i].obj0 = 0;
    }
}

// 0x443650: loads the radio slots.
void LoadRadio(RADIOMSG *s)
{
    int i;

    if (s == 0)
        return;
    g_RadioActive = s->unknown30;
    for (i = 0; i < 8; i++) {
        g_RadioMsgs[i].unknown20 = s[i].unknown20;
        g_RadioMsgs[i].unknown24 = s[i].unknown24;
        g_RadioMsgs[i].unknown28 = s[i].unknown28;
        g_RadioMsgs[i].unknown2c = s[i].unknown2c;
        g_RadioMsgs[i].pos = s[i].pos;
        g_RadioMsgs[i].unknown1c = s[i].unknown1c;
        if (s[i].obj3)
            g_RadioMsgs[i].obj3 = (OBJECT *)IndexToPointer((int)s[i].obj3);
        if (s[i].obj1)
            g_RadioMsgs[i].obj1 = (OBJECT *)IndexToPointer((int)s[i].obj1);
        if (s[i].obj2)
            g_RadioMsgs[i].obj2 = (OBJECT *)IndexToPointer((int)s[i].obj2);
        if (s[i].obj0)
            g_RadioMsgs[i].obj0 = (OBJECT *)IndexToPointer((int)s[i].obj0);
    }
}

// 0x443730: loads the items of the radio.
void LoadRadioItems(void)
{
    LoadItem(FindObjDef(0x11b1));
    LoadItem(FindObjDef(0x11a8));
    LoadItem(FindObjDef(0x501));
}

// 0x443770
int RadioActive(void)
{
    return g_RadioActive != 0;
}

// 0x443780: the nearest soldier of the player's side (2.5 units in x and
// y at most).
OBJECT *NearestFriend(void)
{
    OBJECT *best = 0;
    int bestdist = 0x40000000;
    OBJECT *o = g_Objects;
    int i;
    int dx;
    int dy;
    int d;

    if (g_Player) {
        for (i = 0; i < g_NumObjects; i++, o++) {
            if (o->used && !(o->flags & 4) && o->side == 1 && g_Player != o
                && (dx = abs(g_Player->pos.x - o->pos.x)) <= 0x280000
                && (dy = abs(g_Player->pos.y - o->pos.y)) <= 0x280000) {
                d = Distance(dx, dy, abs(g_Player->pos.z - o->pos.z));
                if (d < bestdist) {
                    bestdist = d;
                    best = o;
                }
            }
        }
    }
    return best;
}

// 0x444890: updates the radio slots and removes the free ones.
void UpdateRadio(void)
{
    int i;

    for (i = 0; i < g_RadioActive; i++) {
        if (g_RadioMsgs[i].unknown20 == 9) {
            memcpy(&g_RadioMsgs[i], &g_RadioMsgs[i + 1], (7 - i) * sizeof(RADIOMSG));
            g_RadioActive--;
            i--;
        } else
            UpdateRadioMsg(&g_RadioMsgs[i]);
    }
}
