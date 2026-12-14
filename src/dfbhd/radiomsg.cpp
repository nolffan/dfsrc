// radiomsg.cpp -- the radio messages of the helicopters and the convoys
// (H_BHawkN, DltB086C.wav): the eight radio slots, their save and load.
// Reconstructed for dfsrc from dfbhd.exe (0x443500..0x444960).

#include "dfint.h"
#include <math.h>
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

extern int g_Frame;                                          // 0x9f374c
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
void NewAnimObj(OBJECT *obj);                             // 0x414960
void SetupObject(OBJECT *obj);                             // 0x415740
OBJECT *CopyToObjectsB(OBJECT *t);                           // 0x43c890
OBJECT *NewRadioHeli(POSYAW *place);                         // 0x443a80
void SetObjectBounds(OBJECT *obj);                           // 0x525640 (render.cpp)
void RadioConvoy(int id, int marker);                        // 0x443c20
void RadioHeli(int id, int marker);                          // 0x443df0
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
int ScSSNWave(int *id, char *name, int *range);              // 0x495730
void FreeObject(OBJECT *obj);                                // 0x4418b0 (dlgitems.cpp)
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
            g_RadioMsgs[i].obj3 = (OBJECT *)ObjectByNumber((DFINT)s[i].obj3);
        if (s[i].obj1)
            g_RadioMsgs[i].obj1 = (OBJECT *)ObjectByNumber((DFINT)s[i].obj1);
        if (s[i].obj2)
            g_RadioMsgs[i].obj2 = (OBJECT *)ObjectByNumber((DFINT)s[i].obj2);
        if (s[i].obj0)
            g_RadioMsgs[i].obj0 = (OBJECT *)ObjectByNumber((DFINT)s[i].obj0);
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
            NewAnimObj(o);
        }
        TouchObject(o);
        SetupObject(o);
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
        SetupObject(o);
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
    ResetObjects();
    f = NearestFriend();
    if (f) {
        marker = f->pathid;
        id = 100;
        ScSSNWave(&marker, "DltB086C.wav", &id);
    }
    OBJ_FIELD(r->obj0, int, 0x118) = 10000;
}

// 0x443df0: near: retail does not keep a zero in a register after
// NewRadioHeli: it clears eax for the three zero fields of each VEHMSG
// (after the vehicle index of the first one), keeps p.x in edi, tests v
// and obj3 with `test`, and stores the zero of unknown24 as an immediate.
// Ours keeps a zero in edi from NewRadioHeli on, thus p.x goes to a
// stack slot. The first different instruction: retail loads pl.pos.x into
// edi and pl.pos.z into esi before the zero stores of the angles; ours
// adds to pl.pos.z in memory. With `p = m->pos; p.z += 0x230000;` and
// the angle stores in the order z, y, x the head (the zero in edx) is
// retail's. Without the zero stores of the messages (or with only
// unknown04) the code outside the messages is retail's: thus retail's
// message zeros are not shared constants. Tried for them: a chain
// assignment, a zero local, an inline function (message by pointer),
// `memset` and `= { 7 }` (five or four dword stores, not removed), full
// aggregate initialisers and block-scoped messages (the frame becomes
// 0x30), p field by field in the orders x, y, z and y, z, x (the head
// then has no zero register).
// A radio slot for the object id: a Black Hawk comes from a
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
    pl.angle.z = 0;
    pl.angle.y = 0;
    pl.angle.x = 0x7fffff80;
    pl.pos.z += 0x500000;
    pl.pos.x += 0x2580000;
    r->pos = m->pos;
    p = m->pos;
    p.z += 0x230000;
    r->obj3 = NewRadioHeli((POSYAW *)&pl);
#ifdef DFSRC_MODERN
    if (!r->obj3)       // no helicopter was made (RETAIL_BUGS.md)
        return;
#endif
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
        ResetObjects();
    }
    OBJ_FIELD(r->obj0, int, 0x118) = 30000;
    r->unknown24 = 0;
}

// The length of a difference of two places.
inline int RadioDist(VECTOR *d)
{
    double z = d->z;
    double y = d->y;
    double x = d->x;

    return (int)sqrt(x * x + y * y + z * z);
}

// The soldier on the rope sways with the time.
inline void RadioSway(OBJECT *o)
{
    int s1, c1, s2, c2;
    int a, b;
    int x, y;

    SinCos2(g_Frame << 26, &s1, &c1);
    SinCos2(g_Frame << 22, &s2, &c2);
    a = FixedMul22(c1, 0xfa4fa40);
    b = FixedMul22(s1, 0xfa4fa40);
    x = FixedMul22(c2, a);
    y = FixedMul22(s2, b);
    if (abs(x) > 0xaaaaaa0)
        x = 0;
    OBJ_FIELD(o, int, 0x18c) = x >> 3;
    OBJ_FIELD(o, int, 0x198) = (x - y) >> 2;
}

// The two soldiers follow the leader (obj); obj is their leader.
#define RADIOFOLLOW(s, leader) \
    OBJ_FIELD((s)->info, int, 0x13c) = 0x7d; \
    OBJ_FIELD((s)->info, int, 0x140) = (leader)->pathid; \
    OBJ_FIELD((s)->info, OBJECT *, 0x134) = (leader); \
    OBJ_FIELD((s)->info, char, 0x108) = 2

// 0x4440e0: a step of a radio slot (unknown20 is the state): the
// helicopter comes to the marker (4, 5), lands its soldiers by the rope
// (6, 0: obj0 sways on the rope), they take the object (1, 2), the
// helicopter goes away (3, 7) and is removed with them (8; 9 is free).
// near: 24 bytes less than retail (not compared in detail: the image has
// data in the code at 0x444141).
void UpdateRadioMsg(RADIOMSG *m)
{
    VEHAI *ai;
    OBJECT *o;
    OBJECT *t;
    int d1, d2;
    int a;
    int s, c;
    VECTOR d;
    VEHMSG msg;

    ai = 0;
    if (m->obj3)
        ai = VEHAI_OF(m->obj3);
    switch (m->unknown20) {
    case 4:
        if (ai) {
            if (OBJ_FIELD(ai, int, 0x5c) && OBJ_FIELD(ai, int, 0x5c) < 0x280000) {
                msg.type = 11;
                msg.vehicle = ai - g_VehAIs;
                msg.unknown04 = 0;
                msg.unknown08 = 0;
                msg.value = 20;
                msg.unknown10 = 0;
                QueueVehMsg(&msg);
                m->unknown20 = 5;
            }
        }
    case 5:
        if (ai && OBJ_FIELD(ai, int, 0x5c) && OBJ_FIELD(ai, int, 0x5c) < 0x50000) {
            ai->unknown38 = 3;
            OBJ_FIELD(ai, VECTOR, 0x48) = m->pos;
            OBJ_FIELD(ai, int, 0x54) = 0x140000;
            msg.type = 11;
            msg.vehicle = ai - g_VehAIs;
            msg.unknown04 = 0;
            msg.unknown08 = 0;
            msg.value = 0;
            msg.unknown10 = 0;
            QueueVehMsg(&msg);
            m->unknown20 = 6;
        }
        if (m->obj0)
            RadioSway(m->obj0);
        break;
    case 6:
        if (ai) {
            d.x = m->obj0->pos.x - m->obj3->pos.x;
            d.y = m->obj0->pos.y - m->obj3->pos.y;
            a = 0x42000000 - (int)(atan2((double)d.y, (double)d.x) * -683565275.5764316);
            m->unknown1c = a;
            ai->unknown20c = a;
            SinCos2(a, &s, &c);
            OBJ_FIELD(ai, int, 0x48) = m->pos.x + FixedMul22(c, 0x1e0000);
            OBJ_FIELD(ai, int, 0x4c) = m->pos.y + FixedMul22(s, 0x1e0000);
            if (m->obj3->pos.z == OBJ_FIELD(m->obj3, int, 0x5c)) {
                RADIOFOLLOW(m->obj1, m->obj0);
                RADIOFOLLOW(m->obj2, m->obj1);
                m->unknown20 = 0;
                m->unknown28 = 0;
                return;
            }
        }
        break;
    case 7:
        if (ai) {
            ai->unknown38 = 3;
            if (m->obj3->pos.z < m->pos.z + 0x230000) {
                OBJ_FIELD(ai, int, 0x50) = m->pos.z + 0x370000;
                OBJ_FIELD(ai, int, 0x54) = 0x140000;
                return;
            }
            OBJ_FIELD(ai, int, 0x48) = m->pos.x + 0x2580000;
            OBJ_FIELD(ai, int, 0x50) = m->pos.z + 0x500000;
            OBJ_FIELD(ai, int, 0x54) = 0x140000;
            msg.type = 11;
            msg.vehicle = ai - g_VehAIs;
            msg.unknown04 = 0;
            msg.unknown08 = 0;
            msg.value = 120;
            msg.unknown10 = 0;
            QueueVehMsg(&msg);
            OBJ_FIELD(ai, int, 0x5c) = 0;
        }
        m->unknown20 = 8;
        return;
    case 8:
        if (!ai) {
            if (m->obj0) {
                FreeObject(m->obj0);
                m->obj0 = 0;
            }
            if (m->obj1) {
                FreeObject(m->obj1);
                OBJ_FIELD(m->obj1, int, 0x298) = 0;
                m->obj1 = 0;
            }
            if (m->obj2) {
                FreeObject(m->obj2);
                OBJ_FIELD(m->obj2, int, 0x298) = 0;
                m->obj2 = 0;
            }
            m->unknown20 = 9;
            return;
        }
        if (OBJ_FIELD(ai, int, 0x5c) && OBJ_FIELD(ai, int, 0x5c) < 0x1e0000) {
            if (m->obj0) {
                FreeObject(m->obj0);
                m->obj0 = 0;
            }
            if (m->obj1) {
                FreeObject(m->obj1);
                OBJ_FIELD(m->obj1, int, 0x298) = 0;
                m->obj1 = 0;
            }
            if (m->obj2) {
                FreeObject(m->obj2);
                OBJ_FIELD(m->obj2, int, 0x298) = 0;
                m->obj2 = 0;
            }
            FreeObject(m->obj3);
            OBJ_FIELD(m->obj3, int, 0x298) = 0;
            m->obj3 = 0;
            m->unknown20 = 9;
            return;
        }
        break;
    case 0:
        o = m->obj0;
        d.x = o->pos.x - m->obj1->pos.x;
        d.y = o->pos.y - m->obj1->pos.y;
        d.z = o->pos.z - m->obj1->pos.z;
        d1 = RadioDist(&d);
        RadioSway(o);
        m->unknown24 = 1;
        if (ai)
            ai->unknown20c = m->unknown1c;
        if (m->obj1->flags & 4)
            m->unknown20 = 1;
        if (d1 < 0x12000) {
            m->unknown20 = 1;
            m->unknown28 = 1;
        }
        if (m->unknown20 == 1) {
            m->unknown2c = 0;
            return;
        }
        break;
    case 1:
        if (!m->unknown2c) {
            m->unknown2c = g_Frame + 0x136;
            OBJ_FIELD(m->obj1->info, unsigned int, 0x34) |= 2;
        }
        if (ai)
            ai->unknown20c = m->unknown1c;
        if (g_Frame <= m->unknown2c)
            return;
        o = m->obj0;
        if (m->unknown28 == 1) {
            OBJ_FIELD(m->obj1, OBJECT *, 0x1ec) = m->obj1;
            t = m->obj1;
            OBJ_FIELD(o, OBJECT *, 0x1ec) = t;
        } else if (m->unknown28 == 2) {
            OBJ_FIELD(m->obj2, OBJECT *, 0x1ec) = m->obj2;
            t = m->obj2;
            OBJ_FIELD(o, OBJECT *, 0x1ec) = t;
        }
        if (m->obj1) {
            RADIOFOLLOW(m->obj1, m->obj3);
            OBJ_FIELD(m->obj1->info, unsigned int, 0x34) &= ~2;
        }
        if (m->obj2) {
            RADIOFOLLOW(m->obj2, m->obj3);
            OBJ_FIELD(m->obj2->info, unsigned int, 0x34) &= ~2;
        }
        m->unknown20 = 2;
        return;
    case 2:
        if (!m->obj3) {
            m->unknown20 = 3;
            return;
        }
        if (ai)
            ai->unknown20c = m->unknown1c;
        d.x = m->obj3->pos.x - m->obj1->pos.x;
        d.y = m->obj3->pos.y - m->obj1->pos.y;
        d.z = m->obj3->pos.z - m->obj1->pos.z;
        d1 = RadioDist(&d);
        d.x = m->obj3->pos.x - m->obj2->pos.x;
        d.y = m->obj3->pos.y - m->obj2->pos.y;
        d.z = m->obj3->pos.z - m->obj2->pos.z;
        d2 = RadioDist(&d);
        if (d1 < 0x20000)
            m->unknown20 = 3;
        if (d2 < 0x20000 && (m->obj1->flags & 4))
            m->unknown20 = 3;
        if ((m->obj2->flags & 4) && (m->obj1->flags & 4)) {
            m->unknown20 = 3;
            return;
        }
        break;
    case 3:
        m->unknown20 = 7;
        break;
    }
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
