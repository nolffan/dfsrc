// dlgitems.cpp -- the items of the objects: the models, the removal of
// objects, the commands of the scripts on the objects of an identifier or
// a group (the side, the group, the health, the four values of the group).
// Reconstructed for dfsrc from dfbhd.exe (0x43d6a0..0x442130).

#include <stdlib.h>
#include <string.h>
#include <string>
#include "dialog.h"
#include "trigger.h"

// The 64 timers of the scripts (0x40 bytes each, 0x714440).
struct SCRIPTTIMER {
    char unknown00[0x0c];
    int time;                                   // +0x0c
    char unknown10[0x40 - 0x10];
};

extern SCRIPTTIMER g_ScriptTimers[64];                       // 0x714440

VECTOR g_CameraPos;                                          // 0x7f2e30
VECTOR g_CameraAngle;                                        // 0x7f2e40
int g_NumMarks;                                              // 0x7f5628
int g_Marks[0x100];                                          // 0x7f8228

// A condition on a rectangle of the map.
struct RECTCOND {
    int unknown00;                              // +0x00
    int type;                                   // +0x04, 12: side 2, 13: side 1
    int on;                                     // +0x08
    int x1;                                     // +0x0c
    int unknown10;                              // +0x10
    int x2;                                     // +0x14
    int y1;                                     // +0x18
    int y2;                                     // +0x1c
};

// A condition on an area.
struct AREACOND {
    char unknown00[0x0c];
    int id;                                     // +0x0c, the object
    int area;                                   // +0x10, the index of the area
};

void Unknown43e680(RECTCOND *c, OBJECT *obj);                // 0x43e680

void Unknown43e680(RECTCOND *c, OBJECT *obj);                // 0x43e680

// The place of an artillery or smoke strike.
struct ARTYPOS {
    int x, y, z;
    int radius;                                 // +0x0c
    int unknown10;
    int z2;                                     // +0x14
};

struct PARTDEF;
struct EFFECTPARAMS;

extern int g_e91d90;                                         // 0xe91d90, the smoke effect

int ChooseAnim(OBJECT *obj, int kind, int side, int flags);  // 0x43dc00

extern "C" {
PARTDEF *AmmoParticle(int id);                               // 0x40f280
void AddMarker(int x, int y, int z, int r, int kind, int flags, int perm, int value); // 0x43d1b0
void FireSmoke(OBJECT *obj, ARTYPOS *pos, int n);            // 0x43dd70
int FireRound(PLACE *place, OBJECT *owner, int speed);       // 0x48ed90
void PlaySoundDelayed(void *sound, VECTOR *pos, OBJECT *src); // 0x4be660
EFFECT *SpawnEffect(OBJECT *owner, EFFECTPARAMS *params, VECTOR *pos, int effect); // 0x55c0e0
int ReturnFlag(OBJECT *obj);                                 // 0x43e3d0
void Unknown475460(OBJECT *obj);                             // 0x475460
void ServerDoor(OBJECT *obj);                                // 0x4ace00
OBJECT *RayHit0(OBJECT *from, VECTOR *a, VECTOR *b);         // 0x4c3cb0
void Unknown416db0(int group);                               // 0x416db0
void Unknown416dd0(int group);                               // 0x416dd0
extern "C" void GroupHit(int group);                               // 0x416df0
}

// 0x43dc00: near: retail swaps ecx and edx (side, type). The animation of a hit (type 1: of the kind and side; 2: of
// the side; 3..5: fixed).
int ChooseAnim(OBJECT *obj, int kind, int side, int type)
{
    int anim = 0xb2;

    if (kind >= 32)
        kind = 0;
    if (side >= 4)
        side = 0;
    switch (type) {
    case 1:
        anim = side + 0xb2;
        if (kind) {
            int kinds[32] = {
                0, 1, 1, 1, 1, 3, 4, 9, 10, 5, 6, 11, 12, 2, 2, 8,
                7, 13, 14, 7, 7, 7, 8, 8, 8, 7, 7, 8, 8, 1, 1, 1,
            };

            anim += kinds[kind] * 4;
        }
        break;
    case 2:
        return side + 0xee;
    case 3:
        return 0xf2;
    case 4:
        return 0xf3;
    case 5:
        return 0xf4;
    }
    return anim;
}

// 0x43dd30: the model that the player sees for an object.
MODEL *ObjectModel(OBJECT *obj)
{
    MODEL *m;

    if (g_Player && obj->side != g_Player->side
        && (m = OBJ_FIELD(obj->def, MODEL *, 0xc8)) != 0)
        return m;
    if ((obj->flags & 8) && (m = (MODEL *)obj->unknown2c) != 0)
        return m;
    return obj->model;
}

// 0x43dd70: a smoke strike at pos (n rounds, at most 8): the effect, the
// sound, the marks of the replay and the rounds around it.
void FireSmoke(OBJECT *obj, ARTYPOS *pos, int n)
{
    PLACE r;
    int a;
    int b;

    if (n > 8)
        n = 8;
    SpawnEffect(0, 0, (VECTOR *)pos, g_e91d90);
    if (obj)
        PlaySoundDelayed(AmmoParticle(obj->wantspeed), (VECTOR *)pos, obj);
    else
        PlaySoundDelayed(AmmoParticle(0), (VECTOR *)pos, 0);
    AddMarker(pos->x, pos->y, pos->z, 0xc80000, 0, 0, 0, 0);
    r.pos = *(VECTOR *)pos;
    for (; n > 0; n--) {
        a = Random() << 16;
        b = Random() << 14;
        r.angle.x = pos->radius + a;
        r.angle.y = b;
        FireRound(&r, obj, (Random() | 0x100) * 30);
    }
}

// 0x43e2d0
void RemoveObject(OBJECT *obj)
{
    Unknown528be0(obj);
}

// 0x43e2f0: an object goes to a new state; the others forget it as their
// target.
void SetObjectState(OBJECT *obj, int state)
{
    OBJECT *o;
    int i;

    if (obj == 0)
        return;
    obj->unknown164 = state;
    obj->speed = 0;
    obj->anim = 0;
    if (obj != g_Player)
        OBJ_FIELD(obj, int, 0x248) = 0;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->used && o != obj && o->info->target == obj) {
            o->info->target = 0;
            o->info->flags &= ~0x40;
        }
    }
    Unknown4742a0();
}

// 0x43e370: sets a timer of the scripts (in seconds).
void SetScriptTimer(int n, int seconds)
{
    if (n >= 0 && n < 64)
        g_ScriptTimers[n].time = seconds * 256000 / 60 * 256 / 60;
}

// 0x43e3d0: near: retail keeps the height in edi for the two points
// (registers). A flag that is not at its home goes back to it (when it is
// near its home, it is only put there again). 1 if it moved.
int ReturnFlag(OBJECT *obj)
{
    OBJINFO *info;
    PLACE *place;
    VECTOR to;
    VECTOR from;
    int dx;
    int x;
    int y;
    int z;

    if (!obj)
        return 0;
    info = obj->info;
    if (!info)
        return 0;
    place = &obj->place;
    if (obj->pos.x == info->home.x && obj->pos.y == info->home.y
        && obj->pos.z == info->home.z && obj->yaw == OBJ_FIELD(info, int, 0x78))
        return 0;
    dx = obj->pos.x - info->home.x;
    if (Distance(abs(dx), abs(obj->pos.y - info->home.y), 0) < 0x20000
        && abs(obj->pos.z - obj->info->home.z) < 0x20000) {
        Unknown475460(obj);
        if (g_Replay && g_Multiplayer)
            ServerDoor(obj);
        return 0;
    }
    info = obj->info;
    obj->pos.x = info->home.x;
    obj->pos.y = info->home.y;
    obj->pos.z = info->home.z;
    obj->yaw = OBJ_FIELD(info, int, 0x78);
    if (obj->unknown12c)
        PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), place, obj->def->unknown184);
    else
        PlaceMatrix(&OBJ_FIELD(obj, MATRIX, 0x88), place);
    x = place->pos.x;
    y = place->pos.y;
    z = place->pos.z;
    from.x = x;
    from.y = y;
    from.z = z + 0x8000;
    to.x = x;
    to.y = y;
    to.z = z - 0xa0000;
    obj->carrier = RayHit0(obj, &from, &to);
    Unknown475460(obj);
    if (g_Replay && g_Multiplayer)
        ServerDoor(obj);
    return 1;
}

// 0x43e570: an action on the objects of a group.
void GroupAction(RECTCOND *c)
{
    int group;
    OBJECT *o;
    int i;

    if (c->type == 3 && c->on) {
        group = c->x1;
        if (group) {
            for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++)
                if (o->group == group)
                    Unknown43e680(c, o);
            for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++)
                if (o->group == group)
                    Unknown43e680(c, o);
            for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++)
                if (o->group == group)
                    Unknown43e680(c, o);
            if (c->on == 5)
                GroupHit(group);
            else if (c->on == 6)
                Unknown416db0(group);
            else if (c->on == 22)
                Unknown416dd0(group);
        }
    }
}

// 0x43efa0: the soldiers of a side in a rectangle.
void SideInRect(RECTCOND *c)
{
    int side;
    int x1;
    int x2;
    int y1;
    int y2;
    OBJECT *o;
    int i;

    if (c->type == 12)
        side = 2;
    else if (c->type == 13)
        side = 1;
    else
        return;
    if (c->on) {
        x1 = c->x1;
        x2 = c->x2;
        y1 = c->y1;
        y2 = c->y2;
        for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
            if (o->side == side && o->pos.x >= x1 && o->pos.x <= x2
                && o->pos.y >= y1 && o->pos.y <= y2)
                Unknown43e680(c, o);
        }
    }
}

// 0x43f330: moves the listener of the sounds to the camera.
void UpdateListener(void)
{
    PLACE place;

    if (!g_9f2194)
        return;
    if (Unknown4eefb0()) {
        Unknown4ef050(&place);
        MoveListener((LISTENER *)&place);
        return;
    }
    if (!g_7f2dd0) {
        if (g_Player)
            MoveListener((LISTENER *)&g_Player->place);
    } else
        MoveListener((LISTENER *)&g_7f2dd8);
}

// 0x43f3a0: finishes the objects of a group.
void FinishGroup(int group)
{
    OBJECT *o;
    int i;

    if (group == 0 || !g_Replay)
        return;
    for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++)
        if (o->group == group)
            FinishObject(o);
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++)
        if (o->group == group)
            FinishObject(o);
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++)
        if (o->group == group)
            FinishObject(o);
    for (i = 0, o = g_PathObjects; i < g_NumPathObjects; i++, o++)
        if (o->group == group)
            FinishObject(o);
}

// 0x43f4a0: puts an object into a group.
void SetGroup(int id, int group)
{
    OBJECT *o;
    int i;

    if (id == 0)
        return;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->pathid == id) {
            ChangeTeam(o, o->group, group);
            o->group = group;
            return;
        }
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->pathid == id) {
            o->group = group;
            return;
        }
    }
    for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
        if (o->pathid == id) {
            o->group = group;
            return;
        }
    }
    Unknown416a10();
}

// The four values of a group (OBJECT+0x11c..0x122).
#define GROUPVALUE(off) \
    OBJECT *o; \
    int i; \
    if (group == 0) \
        return; \
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) \
        if (o->group == group) \
            OBJ_FIELD(o, short, off) = value; \
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) \
        if (o->group == group) \
            OBJ_FIELD(o, short, off) = value;

// 0x43f560
void SetGroupValue3(int group, int value)
{
    GROUPVALUE(0x122)
}

// 0x43f5e0
void SetGroupValue2(int group, int value)
{
    GROUPVALUE(0x120)
}

// 0x43f660
void SetGroupValue1(int group, int value)
{
    GROUPVALUE(0x11e)
}

// 0x43f6e0
void SetGroupValue0(int group, int value)
{
    GROUPVALUE(0x11c)
}

// The same for one object.
#define OBJECTVALUE(off) \
    OBJECT *o; \
    int i; \
    if (id == 0) \
        return; \
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) { \
        if (o->pathid == id) { \
            OBJ_FIELD(o, short, off) = value; \
            return; \
        } \
    } \
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) { \
        if (o->pathid == id) { \
            OBJ_FIELD(o, short, off) = value; \
            return; \
        } \
    }

// 0x43f760
void SetObjectValue3(int id, short value)
{
    OBJECTVALUE(0x122)
}

// 0x43f7d0
void SetObjectValue2(int id, short value)
{
    OBJECTVALUE(0x120)
}

// 0x43f840
void SetObjectValue1(int id, short value)
{
    OBJECTVALUE(0x11e)
}

// 0x43f8b0
void SetObjectValue0(int id, short value)
{
    OBJECTVALUE(0x11c)
}

// 0x43f920: sets the side of an object.
void SetObjectSide(int id, char side)
{
    OBJECT *o;
    int i;

    if (id == 0)
        return;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->pathid == id) {
            o->side = side;
            return;
        }
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->pathid == id) {
            o->side = side;
            return;
        }
    }
    for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
        if (o->pathid == id) {
            o->side = side;
            return;
        }
    }
}

// 0x43f9b0: kills an object.
void KillObjectId(int id)
{
    EVENT *ev = GetEvent();
    OBJECT *o;
    int i;

    if (id == 0)
        return;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->pathid == id) {
            o->health = 0;
            o->explosion = 0;
            o->anim = 0;
            *(int *)&ev->damage = 0;
            ((int *)ev)[0x44 / 4] = 0;
            o->func22c(o, 1, 0);
            return;
        }
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->pathid == id) {
            o->health = 0;
            *(int *)&ev->damage = 0;
            o->func22c(o, 1, 0);
            return;
        }
    }
    for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
        if (o->pathid == id) {
            o->health = 0;
            *(int *)&ev->damage = 0;
            o->func22c(o, 1, 0);
            return;
        }
    }
    for (i = 0, o = g_PathObjects; i < g_NumPathObjects; i++, o++) {
        if (o->pathid == id) {
            o->health = 0;
            *(int *)&ev->damage = 0;
            o->func22c(o, 4, 0);
            return;
        }
    }
}

// The data of a squib (OBJECT+0x18c, 0x88 bytes).
struct SQUIB {
    char unknown00[0x14];
    int unknown14;                              // +0x14 (OBJECT+0x1a0)
    char unknown18[0x88 - 0x18];
};

// 0x43fac0
void SquibInit(OBJECT *obj, int event, int arg)
{
    SQUIB *s = (SQUIB *)&obj->doormask;
    OBJDEF *def = obj->def;
    WEAPONDEF *wd;
    int w;

    memset(s, 0, sizeof(*s));
    if (OBJ_FIELD(def, char, 0x4f9)) {
        w = FindWeaponIndex(&OBJ_FIELD(def, char, 0x4f9));
        wd = WeaponDef(w);
        obj->weapondef = w;
        OBJ_FIELD(obj, short, 0xf4) = wd->item;
        obj->unknown16c = wd->item;
    }
    s->unknown14 = OBJ_FIELD(def, int, 0x798);
}

// 0x440aa0: sets the time of an object (in seconds).
void SetObjectTime(int id, int seconds)
{
    OBJECT *o;
    int i;
    int t;

    if (id == 0)
        return;
    t = seconds * 256000 / 60 * 256 / 60;
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->pathid == id) {
            o->unknown16c = t;
            return;
        }
    }
    for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
        if (o->pathid == id) {
            o->unknown16c = t;
            return;
        }
    }
}

// The state of the AI of an object.
inline void SetAIState(RECTCOND *c, OBJECT *o)
{
    Unknown43e680(c, o);
    if (!(o->flags & 1)) {
        if (c->on == 5)
            o->info->unknown108 = 2;
        else if (c->on == 6)
            o->info->unknown108 = 0;
        else if (c->on == 22) {
            o->info->unknown108 = 1;
            OBJ_FIELD(o->info, int, 0xf0) = 0xe88;
        }
    }
}

// 0x440b40: sets the state of the AI of an object.
void ObjectAIState(RECTCOND *c)
{
    OBJECT *o;
    int id;
    int i;

    if (c->type == 21 && c->on && (id = c->x1) != 0) {
        for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
            if (o->pathid == id) {
                SetAIState(c, o);
                return;
            }
        }
        for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
            if (o->pathid == id) {
                SetAIState(c, o);
                return;
            }
        }
        for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
            if (o->pathid == id) {
                SetAIState(c, o);
                return;
            }
        }
    }
}

// 0x440f90: finishes an object.
void FinishObjectId(int id)
{
    OBJECT *o;
    int i;

    if (id == 0 || !g_Replay)
        return;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->pathid == id) {
            FinishObject(o);
            return;
        }
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->pathid == id) {
            FinishObject(o);
            return;
        }
    }
    for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
        if (o->pathid == id) {
            FinishObject(o);
            return;
        }
    }
    for (i = 0, o = g_PathObjects; i < g_NumPathObjects; i++, o++) {
        if (o->pathid == id) {
            FinishObject(o);
            return;
        }
    }
}

// 0x441050: tests that the holder of an object is in a group.
int IsHeldByGroup(int id, int group)
{
    OBJECT *o;
    int i;

    if (id == 0)
        return 0;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->pathid == id) {
            if (o->holder == 0)
                return 0;
            return o->holder->group == group;
        }
    }
    return 0;
}

// 0x4410a0: tests that the health of an object is at least n.
int HealthAtLeast(int id, int n)
{
    OBJECT *o;
    int i;

    if (id == 0)
        return 0;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->pathid == id)
            return o->health >= n;
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->pathid == id)
            return o->health >= n;
    }
    return 0;
}

// 0x441130: tests that an object lost at least n points of health.
int DamageAtLeast(int id, int n)
{
    OBJECT *o;
    int i;

    if (id == 0)
        return 0;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->pathid == id)
            return o->health <= o->def->maxhealth - n;
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->pathid == id)
            return o->health <= o->def->maxhealth - n;
    }
    return 0;
}

// 0x4411e0: tests that an object has its full health.
int FullHealth(int id)
{
    OBJECT *o;
    int i;

    if (id == 0)
        return 0;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->pathid == id) {
            if (o->def == 0)
                return 0;
            return o->health >= o->def->maxhealth;
        }
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->pathid == id) {
            if (o->def == 0)
                return 0;
            return o->health >= o->def->maxhealth;
        }
    }
    return 0;
}

// 0x441250: tests that an object is in an area.
int ObjectInArea(AREACOND *c)
{
    AREA *ar = &g_Areas[c->area];
    int id = c->id;
    int x1;
    int x2;
    int y1;
    int y2;
    int z1;
    int z2;
    OBJECT *o;
    int i;

    if (id == 0)
        return 0;
    x1 = ar->x1;
    x2 = ar->x2;
    y1 = ar->y1;
    y2 = ar->y2;
    if (!(ar->unknown1c & 2)) {
        z1 = -0x40000000;
        z2 = 0x40000000;
    } else {
        z1 = ar->z1;
        z2 = ar->z2;
    }
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->pathid == id && o->pos.x >= x1 && o->pos.x <= x2
            && o->pos.y >= y1 && o->pos.y <= y2
            && o->pos.z >= z1 && o->pos.z <= z2)
            return 1;
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->pathid == id && o->pos.x >= x1 && o->pos.x <= x2
            && o->pos.y >= y1 && o->pos.y <= y2
            && o->pos.z >= z1 && o->pos.z <= z2)
            return 1;
    }
    return 0;
}

// 0x441360: tests that an object is not destroyed.
int IsAlive(int id)
{
    OBJECT *o;
    int i;

    if (id == 0)
        return 0;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->pathid == id)
            return !(o->flags & 4);
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->pathid == id)
            return !(o->flags & 4);
    }
    for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
        if (o->pathid == id)
            return !(o->flags & 4);
    }
    return 0;
}

// 0x4413f0: tests that an object has lost half of its health.
int HalfHealth(int id)
{
    OBJECT *o;
    int i;

    if (id == 0)
        return 0;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->pathid == id)
            return o->health <= (short)(o->def->maxhealth >> 1);
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->pathid == id)
            return o->health <= (short)(o->def->maxhealth >> 1);
    }
    for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
        if (o->pathid == id)
            return o->health <= (short)(o->def->maxhealth >> 1);
    }
    return 0;
}

// 0x441490: tests the state of the brain of an object.
int HasAIState(int id, int state)
{
    OBJECT *o;
    int i;

    if (id == 0)
        return 0;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->pathid == id) {
            if (o->info == 0)
                return 0;
            return o->info->unknown108 == state;
        }
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->pathid == id) {
            if (o->info == 0)
                return 0;
            return o->info->unknown108 == state;
        }
    }
    return 0;
}

// 0x441a80: marks an object as changed.
void TouchObject(OBJECT *obj)
{
    if (obj) {
        if (OBJ_FIELD(obj, char, 0x267))
            OBJ_FIELD(obj, char, 0x267) = 0;
        OBJ_FIELD(obj, char, 0x267) = 1;
    }
}

// 0x441ab0
void UntouchObject(OBJECT *obj)
{
    if (obj && OBJ_FIELD(obj, char, 0x267))
        OBJ_FIELD(obj, char, 0x267) = 0;
}

// 0x441ad0: gives an object its full health.
void ResetHealth(OBJECT *obj)
{
    obj->health = MaxHealth(obj);
}

// 0x441b30: heals an object to its full health.
void HealObject(OBJECT *obj)
{
    short h = MaxHealth(obj);

    if (obj->health < h)
        obj->health = h;
}

// 0x441b90: the full health of an object (the player's changes with the
// difficulty of a single player game).
int MaxHealth(OBJECT *obj)
{
    short h = 0;

    if (obj->def) {
        h = obj->def->maxhealth;
        if (!g_Multiplayer && obj == g_Player) {
            if (g_9f217c == -1)
                h *= 2;
            else if (g_9f217c == 1)
                h /= 2;
        }
    }
    return h;
}

// 0x441be0
int HaveMarks(void)
{
    return g_NumMarks > 0;
}

// 0x441bf0
int NumMarks(void)
{
    return g_NumMarks;
}

// 0x441c00
int GetMark(int n)
{
    if (n < g_NumMarks)
        return g_Marks[n];
    return 0;
}

// 0x441c20
void GetCameraPos(VECTOR *pos, VECTOR *angle)
{
    *pos = g_CameraPos;
    *angle = g_CameraAngle;
}

// Tests that an object has a model.
inline int HasModel(OBJECT *obj)
{
    MODEL *m = obj->model;

    if (m == 0 && (obj->flags & 4))
        m = (MODEL *)obj->unknown2c;
    return m != 0;
}

// 0x441800: near: retail has a redundant "je; jne" after the test of
// OBJECT+0x2c (2 bytes). The point of an object where its attachment is (OBJECT+0x268)
// in the world. Returns 2 when the object has no model (its position).
int AttachPoint(VECTOR *out, OBJECT *obj)
{
    MATRIX m;

    if (!HasModel(obj)) {
        out->x = obj->pos.x;
        out->y = obj->pos.y;
        out->z = obj->pos.z;
        return 2;
    }
    if (obj->unknown12c)
        PlaceMatrixEx(&m, &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(&m, &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(&m, &obj->place);
    TransformPoint(&m, &OBJ_FIELD(obj, VECTOR, 0x268), out);
    return 1;
}

// 0x441c60: near: retail keeps some of the limits in registers and
// walks a pointer to OBJECT+0x08. Finds the marks of the map (the vehicles and the things with
// the flag 0x40000) and the rectangle around them.
void FindMarks(void)
{
    OBJECT *o;
    int i;

    g_NumMarks = 0;
    g_CameraPos.x = 0x40000000;
    g_CameraPos.y = 0x40000000;
    g_CameraPos.z = 0;
    g_CameraAngle.x = -0x40000000;
    g_CameraAngle.y = -0x40000000;
    g_CameraAngle.z = 0;
    for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
        if (o->def && (o->def->flags & 0x40000)) {
            g_Marks[g_NumMarks++] = (int)o;
            if (o->pos.x < g_CameraPos.x)
                g_CameraPos.x = o->pos.x;
            if (o->pos.y < g_CameraPos.y)
                g_CameraPos.y = o->pos.y;
            if (o->pos.x > g_CameraAngle.x)
                g_CameraAngle.x = o->pos.x;
            if (o->pos.y > g_CameraAngle.y)
                g_CameraAngle.y = o->pos.y;
        }
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->def && (o->def->flags & 0x40000)) {
            g_Marks[g_NumMarks++] = (int)o;
            if (o->pos.x < g_CameraPos.x)
                g_CameraPos.x = o->pos.x;
            if (o->pos.y < g_CameraPos.y)
                g_CameraPos.y = o->pos.y;
            if (o->pos.x > g_CameraAngle.x)
                g_CameraAngle.x = o->pos.x;
            if (o->pos.y > g_CameraAngle.y)
                g_CameraAngle.y = o->pos.y;
        }
    }
}

// 0x441da0: near: retail loads `save` before the test of `event` (6
// bytes). The save (event 1) and the load (event 0) of the pointers of
// an object.
int SaveObjectLinks(OBJECT *obj, char *save, int event)
{
    if (event == 0) {
        if (obj->info == 0 && (obj->def->flags & 0x100000))
            NewObjInfo(obj);
        OBJ_FIELD(obj, int, 0x1ac) = IndexToPointer(OBJ_FIELD(obj, int, 0x1ac));
        OBJ_FIELD(obj, int, 0x1dc) = IndexToPointer(OBJ_FIELD(obj, int, 0x1dc));
        OBJ_FIELD(obj, int, 0x1e0) = IndexToPointer(OBJ_FIELD(obj, int, 0x1e0));
        OBJ_FIELD(obj, int, 0x1e4) = IndexToPointer(OBJ_FIELD(obj, int, 0x1e4));
        OBJ_FIELD(obj, int, 0x1ec) = IndexToPointer(OBJ_FIELD(obj, int, 0x1ec));
        return 0;
    }
    if (event == 1) {
        OBJ_FIELD(save, int, 0x53c) = PointerToIndex(OBJ_FIELD(obj, int, 0x1ac));
        OBJ_FIELD(save, int, 0x56c) = PointerToIndex(OBJ_FIELD(obj, int, 0x1dc));
        OBJ_FIELD(save, int, 0x570) = PointerToIndex(OBJ_FIELD(obj, int, 0x1e0));
        OBJ_FIELD(save, int, 0x574) = PointerToIndex(OBJ_FIELD(obj, int, 0x1e4));
        OBJ_FIELD(save, int, 0x57c) = PointerToIndex(OBJ_FIELD(obj, int, 0x1ec));
    }
    return 0;
}

// 0x441ea0
int SaveObjectLinks2(OBJECT *obj, char *save, int event)
{
    SaveObjectLinks(obj, save, event);
    return 0;
}

// The links of an object (OBJECT+0x1e0, 0x24 bytes).
struct LINKS {
    int unknown[9];
};

// 0x441ec0: near: the order of the two set-up instructions of the
// `rep stos`.
int LoadObjectInfo(OBJECT *obj, char *save, int event)
{
    if (event == 0) {
        memset(&obj->damage[0x1e0 - 0x1d4], 0, sizeof(LINKS));
        if (obj->info == 0 && (obj->def->flags & 0x100000))
            NewObjInfo(obj);
    }
    return 0;
}

// 0x442070: the save of an object with a particle effect: the load starts
// the effect again.
int SaveEffectObject(OBJECT *obj, char *save, int event)
{
    PARTICLE p;

    if (event == 0) {
        if (OBJ_FIELD(save, int, 0x50c)) {
            memset(&p, 0, sizeof(p));
            p.type = 1;
            p.unknown08 = (int)&obj->doormask;
            p.pos = obj->pos;
            p.weapon = (struct WEAPON *)obj;
            p.keep = (int)EffectObjectFn;
            SpawnParticle(&p, 0);
        }
    } else if (event == 1 && obj->effect) {
        OBJ_FIELD(save, int, 0x50c) = 1;
    }
    return 0;
}
