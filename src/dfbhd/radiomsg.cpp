// radiomsg.cpp -- the radio messages of the helicopters and the convoys
// (H_BHawkN, DltB086C.wav): the eight radio slots, their save and load.
// Reconstructed for dfsrc from dfbhd.exe (0x443500..0x444960).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dialog.h"
#include "player.h"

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

extern OBJDEF *g_ObjDefs;                                        // 0x87a7c8, 0x7b8 bytes each

// A position and a yaw, copied as one block.
struct POSYAW {
    int x, y, z;
    int yaw;
};

extern "C" {
OBJECT *NewRadioObject(POSYAW *place, int id, int pathid);   // 0x443850
OBJECT *CopyToObjects(OBJECT *t);                            // 0x43c7d0
int LoadAnimMap(char *name, int magic, struct ANIMOBJ **obj); // 0x413260
void SetModelFns(void *model);                               // 0x414840 (animmap.c)
void Unknown414960(OBJECT *obj);                             // 0x414960
void Unknown415740(OBJECT *obj);                             // 0x415740
OBJECT *CopyToObjectsB(OBJECT *t);                           // 0x43c890
OBJECT *NewRadioHeli(POSYAW *place);                         // 0x443a80
void SetObjectBounds(OBJECT *obj);                           // 0x525640 (render.cpp)
void RadioConvoy(int id, int marker);                        // 0x443c20
void RadioHeli(int id, int marker);                          // 0x443df0
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
int ScSSNWave(int *id, char *name, int *range);              // 0x495730
}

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
            s[i].obj3 = (OBJECT *)ObjectNumber(g_RadioMsgs[i].obj3);
        else
            s[i].obj3 = 0;
        if (g_RadioMsgs[i].obj1)
            s[i].obj1 = (OBJECT *)ObjectNumber(g_RadioMsgs[i].obj1);
        else
            s[i].obj1 = 0;
        if (g_RadioMsgs[i].obj2)
            s[i].obj2 = (OBJECT *)ObjectNumber(g_RadioMsgs[i].obj2);
        else
            s[i].obj2 = 0;
        if (g_RadioMsgs[i].obj0)
            s[i].obj0 = (OBJECT *)ObjectNumber(g_RadioMsgs[i].obj0);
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
            g_RadioMsgs[i].obj3 = (OBJECT *)ObjectByNumber((int)s[i].obj3);
        if (s[i].obj1)
            g_RadioMsgs[i].obj1 = (OBJECT *)ObjectByNumber((int)s[i].obj1);
        if (s[i].obj2)
            g_RadioMsgs[i].obj2 = (OBJECT *)ObjectByNumber((int)s[i].obj2);
        if (s[i].obj0)
            g_RadioMsgs[i].obj0 = (OBJECT *)ObjectByNumber((int)s[i].obj0);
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

    if (g_PlayerState.player) {
        for (i = 0; i < g_NumObjects; i++, o++) {
            if (o->used && !(o->flags & 4) && o->side == 1 && g_PlayerState.player != o
                && (dx = abs(g_PlayerState.player->pos.x - o->pos.x)) <= 0x280000
                && (dy = abs(g_PlayerState.player->pos.y - o->pos.y)) <= 0x280000) {
                d = Distance(dx, dy, abs(g_PlayerState.player->pos.z - o->pos.z));
                if (d < bestdist) {
                    bestdist = d;
                    best = o;
                }
            }
        }
    }
    return best;
}

// 0x443850: a new object of the definition id at a place (x, y, z, yaw):
// a soldier of side 1 with the default values of the AI.
OBJECT *NewRadioObject(POSYAW *place, int id, int pathid)
{
    OBJINFO info;
    OBJECT t;
    OBJECT *o;
    OBJDEF *def;

    memset(&t, 0, sizeof(t));
    id = FindObjDef(id);
    t.pos = *(VECTOR *)place;
    t.angle.x = place->yaw;
    t.angle.y = 0;
    t.angle.z = 0;
    t.used = id;
    t.pathid = pathid;
    t.def = def = (OBJDEF *)((char *)g_ObjDefs + id * 0x7b8);
    t.side = 1;
    t.group = 0;
    OBJ_FIELD(&t, char, 0x285) = 0;
    OBJ_FIELD(&t, short, 0xe6) = 0;
    t.func22c = OBJ_FIELD(def, OBJFN, 0x10c);
    t.func224 = OBJ_FIELD(def, OBJFN, 0x12c);
    OBJ_FIELD(&t, OBJFN, 0x228) = OBJ_FIELD(def, OBJFN, 0x130);
    memset(&info, 0, sizeof(info));
    t.delay = 0x3f;
    t.info = &info;
    OBJ_FIELD(&info, int, 0x114) = 0;
    info.unknown108 = 2;
    OBJ_FIELD(&info, int, 0x80) = 0;
    OBJ_FIELD(&info, int, 0x84) = 0;
    OBJ_FIELD(&info, int, 0x90) = 100;
    info.chance = 0x8000;
    OBJ_FIELD(&info, int, 0x9c) = 0x8000;
    OBJ_FIELD(&info, int, 0xa4) = 0x320000;
    OBJ_FIELD(&info, int, 0xa8) = 0;
    OBJ_FIELD(&info, int, 0xac) = 0;
    info.fov = 0x4000;
    OBJ_FIELD(&info, int, 0xa0) = 0xe;
    OBJ_FIELD(&info, int, 0xb0) = 0x26c;
    OBJ_FIELD(&info, int, 0xb4) = 0x7c;
    info.firedelay = 0x26c;
    OBJ_FIELD(&info, int, 0xbc) = 0x26c;
    OBJ_FIELD(&info, int, 0xc0) = 0x136;
    info.ainode = 0xffff;
    info.lastainode = 0xffff;
    o = CopyToObjects(&t);
    if (o) {
        o->info->obj = o;
        o->model = o->def->model;
        OBJ_FIELD(o, int, 0x2c) = OBJ_FIELD(o->def, int, 0xc0);
        OBJ_FIELD(o, int, 0x30) = OBJ_FIELD(o->def, int, 0xc4);
        OBJ_FIELD(o, short, 0xe4) = OBJ_FIELD(o->def, short, 0x15e);
        ResetHealth(o);
        if (OBJ_FIELD(o->def, char, 0x9c)) {
            LoadAnimMap(&OBJ_FIELD(o->def, char, 0x9c), 0x2a5a8ead, 0);
            SetModelFns(o->def->model);
            Unknown414960(o);
        }
        TouchObject(o);
        Unknown415740(o);
        if (OBJ_FIELD(o->def, OBJFN, 0x11c))
            ((void (*)(OBJECT *))OBJ_FIELD(o->def, OBJFN, 0x11c))(o);
    }
    return o;
}

// 0x443a80: a new Black Hawk of the radio ("H_BHawkN", path 11000) at a
// place.
OBJECT *NewRadioHeli(POSYAW *place)
{
    OBJECT t;
    OBJINFO info;
    OBJECT *o;
    OBJDEF *def;
    int id;

    memset(&t, 0, sizeof(t));
    id = FindObjDef(0x501);
    t.pos = *(VECTOR *)place;
    t.angle.x = place->yaw;
    t.angle.y = 0;
    t.angle.z = 0;
    t.used = id;
    t.def = def = (OBJDEF *)((char *)g_ObjDefs + id * 0x7b8);
    t.side = 1;
    t.group = 0;
    t.pathid = 11000;
    OBJ_FIELD(&t, char, 0x285) = 0;
    OBJ_FIELD(&t, short, 0xe6) = 0;
    t.func22c = OBJ_FIELD(def, OBJFN, 0x10c);
    t.func224 = OBJ_FIELD(def, OBJFN, 0x12c);
    OBJ_FIELD(&t, OBJFN, 0x228) = OBJ_FIELD(def, OBJFN, 0x130);
    memset(&info, 0, sizeof(info));
    t.delay = 0;
    t.info = &info;
    sprintf(&OBJ_FIELD(&info, char, 0x144), "H_BHawkN");
    o = CopyToObjectsB(&t);
    if (o) {
        o->model = o->def->model;
        OBJ_FIELD(o, int, 0x2c) = OBJ_FIELD(o->def, int, 0xc0);
        OBJ_FIELD(o, int, 0x30) = OBJ_FIELD(o->def, int, 0xc4);
        ResetHealth(o);
        OBJ_FIELD(o, short, 0xe4) = OBJ_FIELD(o->def, short, 0x15e);
        TouchObject(o);
        Unknown415740(o);
        if (OBJ_FIELD(o->def, OBJFN, 0x11c))
            ((void (*)(OBJECT *))OBJ_FIELD(o->def, OBJFN, 0x11c))(o);
        if (o->info) {
            o->info->obj = o;
            strncpy(&OBJ_FIELD(o->info, char, 0x144), &OBJ_FIELD(&info, char, 0x144), 0x10);
        }
        SetObjectBounds(o);
    }
    return o;
}

// 0x443c20: a radio slot for the object id: two soldiers come from a
// marker to it ("DltB086C.wav" to the nearest friend of the player).
void RadioConvoy(int id, int marker)
{
    OBJECT *o;
    OBJECT *m;
    RADIOMSG *r;
    OBJECT *f;
    int n;
    int i;

    n = g_RadioActive;
    o = 0;
    for (i = 0; i < g_NumObjects; i++) {
        if (g_Objects[i].pathid == id) {
            o = &g_Objects[i];
            break;
        }
    }
    if (!o)
        return;
    m = 0;
    for (i = 0; i < g_NumPathObjects; i++) {
        if (g_PathObjects[i].def && g_PathObjects[i].def->kind == 0x17c8
            && g_PathObjects[i].speed == marker) {
            m = &g_PathObjects[i];
            break;
        }
    }
    if (!m || g_RadioActive >= 8)
        return;
    r = &g_RadioMsgs[g_RadioActive++];
    r->obj0 = o;
    r->unknown20 = 0;
    r->unknown28 = 0;
    r->obj1 = NewRadioObject((POSYAW *)&m->pos, 0x11b1, 12000);
    OBJ_FIELD(r->obj1->info, int, 0xa4) = 0;
    r->obj1->info->path = 0x7d;
    r->obj1->info->node = o->pathid;
    r->obj1->info->goal = o;
    r->obj1->info->unknown108 = 2;
    r->obj2 = NewRadioObject((POSYAW *)&m->pos, 0x11a8, 12001);
    r->obj2->info->path = 0x7d;
    r->obj2->info->node = r->obj1->pathid;
    r->obj2->info->goal = r->obj1;
    r->obj2->info->unknown108 = 2;
    Unknown4742a0();
    f = NearestFriend();
    if (f) {
        marker = f->pathid;
        id = 100;
        ScSSNWave(&marker, "DltB086C.wav", &id);
    }
    OBJ_FIELD(r->obj0, int, 0x118) = 10000;
}

// 0x443df0: near: retail keeps a zero in edx from the entry (the compares
// and the two zero angles); the same size. A radio slot for the object id: a Black Hawk comes from a
// marker (0x258 units in x, 0x50 above it) with two soldiers. Retail uses
// the helicopter before it tests that there is one.
void RadioHeli(int id, int marker)
{
    PLACE pl;
    VEHMSG msg;
    VECTOR p;
    OBJECT *o;
    OBJECT *m;
    RADIOMSG *r;
    VEHAI *v;
    int i;
    int s;
    int c;

    o = 0;
    for (i = 0; i < g_NumObjects; i++) {
        if (g_Objects[i].pathid == id) {
            o = &g_Objects[i];
            break;
        }
    }
    if (!o)
        return;
    m = 0;
    for (i = 0; i < g_NumPathObjects; i++) {
        if (g_PathObjects[i].def && g_PathObjects[i].def->kind == 0x17c8
            && g_PathObjects[i].speed == marker) {
            m = &g_PathObjects[i];
            break;
        }
    }
    if (!m || g_RadioActive >= 8)
        return;
    r = &g_RadioMsgs[g_RadioActive++];
    r->obj0 = o;
    r->unknown20 = 4;
    pl = m->place;
    pl.angle.x = 0x7fffff80;
    pl.angle.y = 0;
    pl.angle.z = 0;
    pl.pos.z += 0x500000;
    pl.pos.x += 0x2580000;
    r->pos = m->pos;
    p.x = m->pos.x;
    p.y = m->pos.y;
    p.z = m->pos.z + 0x230000;
    r->obj3 = NewRadioHeli((POSYAW *)&pl);
    v = VEHAI_OF(r->obj3);
    if (v) {
        v->unknown38 = 3;
        OBJ_FIELD(v, VECTOR, 0x48) = p;
        OBJ_FIELD(v, int, 0x54) = 0x140000;
        msg.type = 7;
        msg.vehicle = v - g_VehAIs;
        msg.unknown04 = 0;
        msg.unknown08 = 0;
        msg.value = 5;
        msg.unknown10 = 0;
        QueueVehMsg(&msg);
        msg.type = 11;
        msg.vehicle = v - g_VehAIs;
        msg.unknown04 = 0;
        msg.unknown08 = 0;
        msg.value = 120;
        msg.unknown10 = 0;
        QueueVehMsg(&msg);
    }
    r->obj3->doormask = 0xcccccc0;
    if (r->obj3) {
        pl = r->obj3->place;
        SinCos2(pl.angle.x, &s, &c);
        pl.pos.x += FixedMul22(c, 0x4000);
        pl.pos.y += FixedMul22(s, 0x4000);
        pl.pos.y -= 0x2000;
        pl.pos.x -= 0x2000;
        pl.pos.z -= 0x18000;
        pl.angle.x -= 0x3fffffc0;
        r->obj1 = NewRadioObject((POSYAW *)&pl, 0x11b1, 12000);
        r->obj1->carrier = r->obj3;
        OBJ_FIELD(r->obj1->info, int, 0xa4) = 0;
        pl.pos.x += 0x4000;
        pl.pos.y += 0x4000;
        r->obj2 = NewRadioObject((POSYAW *)&pl, 0x11a8, 12001);
        r->obj2->carrier = r->obj3;
        Unknown4742a0();
    }
    OBJ_FIELD(r->obj0, int, 0x118) = 30000;
    r->unknown24 = 0;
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
