// rockets.cpp -- the AI of the vehicles with rockets (SIDEWINDER,
// STINGER, AI_ROCKET, AI_LAW, %s.aip).
// Reconstructed for dfsrc from dfbhd.exe (0x4545a0..0x455050).

#include "dfint.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dialog.h"

extern "C" char g_Camera[];                                  // 0x715930 (render.cpp)
#define g_EyePos (*(VECTOR *)(g_Camera + 0x04))             // 0x715934
extern int g_Frame;                                          // 0x9f374c

extern "C" {
void RocketVehicleInit(OBJECT *obj);                         // 0x454a70
void GunVehicleInit(OBJECT *obj);                            // 0x4545a0
extern "C++" void SeatRiders(OBJECT *obj);                                // 0x4542c0 (guns.cpp)
int FindAmmoDef(char *name);                                 // 0x40f520 (ammodef.cpp)
void RocketVehicleEvent(OBJECT *obj, int kind, int b);       // 0x454870
void RocketVehicleEvent2(OBJECT *obj, int kind, int b);      // 0x454cd0
void PointEffects(OBJECT *obj, MODEL *model, char *name, int particle); // 0x454eb0
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);       // 0x560240
}

extern int g_IsHost;                                         // 0x9f2190
extern int g_Multiplayer;                                    // 0x9f2188

extern int g_8176d8;                                         // 0x8176d8, "SIDEWINDER" (aiplane.cpp)
extern int g_8176dc;                                         // 0x8176dc, "AI_ROCKET"
extern int g_8176e0;                                         // 0x8176e0, "AI_LAW"
extern int g_8176e4;                                         // 0x8176e4, "AI_STINGER"
extern int g_8180e8;                                         // 0x8180e8, "AI_LAW"
extern int g_8180ec;                                         // 0x8180ec, "ROCKET"
extern int g_8180f4;                                         // 0x8180f4, "AI_STINGER"
extern int g_8180fc;                                         // 0x8180fc, "STINGER"
extern int g_858d08;                                         // 0x858d08, the next of 16 update delays

extern char g_8176a0[0x38];                                  // 0x8176a0, the link of the lead vehicle
extern DFINT g_8180f0;                                         // 0x8180f0, the lead vehicle (aiplane.cpp)

// 0x4545a0: the start of a vehicle with guns: as RocketVehicleInit, with
// a random delay of its fire; the vehicle in the AI state 16 leads (its
// link is g_8176a0).
void GunVehicleInit(OBJECT *obj)
{
    char name[0x10];
    VEHAI *ai;
    char *def;

    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    if (!g_8176e4) {
        g_8176e4 = FindAmmoDef("AI_STINGER");
        g_8176e0 = FindAmmoDef("AI_LAW");
        g_8180e8 = FindAmmoDef("AI_LAW");
        g_8176dc = FindAmmoDef("AI_ROCKET");
        g_8180f4 = FindAmmoDef("AI_STINGER");
        g_8180ec = FindAmmoDef("ROCKET");
        g_8176d8 = FindAmmoDef("SIDEWINDER");
        g_8180fc = FindAmmoDef("STINGER");
    }
    if (!obj->info)
        return;
    if (obj->info->unknown144[0]) {
        sprintf(name, "%s.aip", obj->info->unknown144);
        NewVehAI(obj, name);
    } else
        NewVehAI(obj, "XYZ.txt");
    ai = VEHAI_OF(obj);
    if (!ai)
        return;
    if (obj->model)
        ai->height = abs(OBJ_FIELD(obj->model->mesh, int, 0x28));
    if (OBJ_FIELD(obj, int, 0x30))
        ai->height2 = abs(OBJ_FIELD(OBJ_FIELD(OBJ_FIELD(OBJ_FIELD(obj, int, 0x30), int, 0x84), int, 0x4c), int, 0x50));
    else if (obj->unknown2c)
        ai->height2 = abs(OBJ_FIELD(OBJ_FIELD(OBJ_FIELD(obj->unknown2c, int, 0x84), int, 0x4c), int, 0x50));
    if (obj->info->mode) {
        ai->unknown38 = 1;
        ai->path = obj->info->path;
        ai->node = obj->info->node;
    }
    def = ai->def;
    if (OBJ_FIELD(def, int, 0x78))
        OBJ_FIELD(ai, int, 0xd8) = OBJ_FIELD(def, int, 0x7c);
    else
        OBJ_FIELD(ai, int, 0xd8) = 0;
    if (OBJ_FIELD(def, int, 0x98))
        OBJ_FIELD(ai, int, 0xdc) = OBJ_FIELD(def, int, 0x9c);
    else
        OBJ_FIELD(ai, int, 0xdc) = 0;
    ai->unknownc8 = OBJ_FIELD(def, int, 0xd4);
    ai->unknowncc = OBJ_FIELD(def, int, 0xc8);
    if (OBJ_FIELD(def, char, 0x8c) & 1) {
        OBJ_FIELD(ai, int, 0x1dc) = OBJ_FIELD(def, int, 0x90);
        OBJ_FIELD(ai, int, 0x1f4) = OBJ_FIELD(def, int, 0x90);
    } else if (OBJ_FIELD(def, char, 0xac) & 1) {
        OBJ_FIELD(ai, int, 0x1dc) = OBJ_FIELD(def, int, 0xb0);
        OBJ_FIELD(ai, int, 0x1f4) = OBJ_FIELD(def, int, 0xb0);
    }
    ai->unknownd0 = Random() % 20 << 16;
    if (ai->laststate == 0x10) {
        memset(g_8176a0, 0, sizeof(g_8176a0));
        ai->link = g_8176a0;
        g_8180f0 = (DFINT)obj;
        *(PLACE *)(ai->link + 4) = obj->place;
        *(PLACE *)(ai->link + 0x1c) = obj->place;
    }
    ai->mode = 0x10;
    obj->delay = g_858d08;
    if (++g_858d08 >= 0x10)
        g_858d08 = 0;
    g_VehStates[ai->laststate].enter(obj);
    if (*((char *)obj->def + 0x4f6))
        SeatRiders(obj);
}

// 0x454850
void Call454870(OBJECT *obj, int a, int b)
{
    RocketVehicleEvent(obj, a, b);
}

// The AI state of a vehicle is 13 or 15 (it falls or sinks).
static inline int Falling(VEHAI *ai)
{
    switch (ai->state) {
    case 13:
    case 15:
        return 1;
    }
    return 0;
}

// The AI state of a vehicle is 22 or 24.
static inline int Dead(VEHAI *ai)
{
    switch (ai->state) {
    case 22:
    case 24:
        return 1;
    }
    return 0;
}

// 0x454870: an event of a vehicle with rockets (0: its update, 1: a hit,
// 4: it is killed in a network game), then the change of its AI state.
void RocketVehicleEvent(OBJECT *obj, int kind, int b)
{
    VEHAI *ai = VEHAI_OF(obj);
    VEHMSG m;
    int c;

    if (!ai)
        return;
    if ((!OBJ_FIELD(ai, int, 0xd8) && !OBJ_FIELD(ai, int, 0xdc)) ||
        (!OBJ_FIELD(ai->def, int, 0x78) && !OBJ_FIELD(ai->def, int, 0x98))) {
        if (!ai->numseats)
            ai->unknownc4 = 1;
    }
    c = ai->unknownbc;
    if (ai->unknownc0 != c) {
        c = 2;
        if (!(ai->def[0x60] & c) && ai->laststate != 14)
            ai->state = 10;
    }
    ai->unknownc0 = c;
    switch (kind) {
    case 0:
        if (g_IsHost)
            g_VehStates[ai->laststate].update(obj);
        ai->updates++;
        obj->delay = ai->mode;
        break;
    case 1:
        m.type = 1;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 9;
        *(float *)&m.unknown08 = 0.0f;
        m.value = OBJ_FIELD(GetEvent(), int, 0x44);
        AddVehMsg(&m);
        break;
    case 4:
        if (!g_IsHost && g_Multiplayer) {
            obj->health = 0;
            g_VehStates[ai->laststate].update(obj);
            m.type = 0x14;
            m.vehicle = ai - g_VehAIs;
            m.unknown04 = 9;
            *(float *)&m.unknown08 = 0.0f;
            m.value = 0;
            AddVehMsg(&m);
        }
        break;
    }
    if (g_IsHost || Falling(ai)) {
        if (ai->state != ai->laststate) {
            g_VehStates[ai->laststate].leave(obj);
            g_VehStates[ai->state].enter(obj);
            ai->laststate = ai->state;
        }
    }
}

// 0x454a50
void Call454a70(OBJECT *obj)
{
    RocketVehicleInit(obj);
}

// 0x454a70: the start of a vehicle with rockets: the ids of the rounds,
// its AI from <name>.aip (or XYZ.txt), its heights, its path, its weapons.
void RocketVehicleInit(OBJECT *obj)
{
    char name[0x10];
    VEHAI *ai;
    char *def;
    DFINT m;

    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    if (!g_8176e4) {
        g_8176e4 = FindAmmoDef("AI_STINGER");
        g_8176e0 = FindAmmoDef("AI_LAW");
        g_8180e8 = FindAmmoDef("AI_LAW");
        g_8176dc = FindAmmoDef("AI_ROCKET");
        g_8180f4 = FindAmmoDef("AI_STINGER");
        g_8180ec = FindAmmoDef("ROCKET");
        g_8176d8 = FindAmmoDef("SIDEWINDER");
        g_8180fc = FindAmmoDef("STINGER");
    }
    if (!obj->info)
        return;
    if (obj->info->unknown144[0]) {
        sprintf(name, "%s.aip", obj->info->unknown144);
        NewVehAI(obj, name);
    } else
        NewVehAI(obj, "XYZ.txt");
    ai = VEHAI_OF(obj);
    if (!ai)
        return;
    def = ai->def;
    if (OBJ_FIELD(def, int, 0x14) != 1) {
        if (obj->model)
            ai->height = abs(OBJ_FIELD(obj->model->mesh, int, 0x28));
        m = OBJ_FIELD(obj, int, 0x30);
        if (!m)
            m = obj->unknown2c;
        if (m)
            ai->height2 = abs(OBJ_FIELD(OBJ_FIELD(OBJ_FIELD(m, int, 0x84), int, 0x4c), int, 0x50));
    }
    if (obj->info->mode) {
        ai->unknown38 = 1;
        ai->path = obj->info->path;
        ai->node = obj->info->node;
    }
    if (OBJ_FIELD(def, int, 0x78))
        OBJ_FIELD(ai, int, 0xd8) = OBJ_FIELD(def, int, 0x7c);
    else
        OBJ_FIELD(ai, int, 0xd8) = 0;
    if (OBJ_FIELD(def, int, 0x98))
        OBJ_FIELD(ai, int, 0xdc) = OBJ_FIELD(def, int, 0x9c);
    else
        OBJ_FIELD(ai, int, 0xdc) = 0;
    ai->unknownc8 = OBJ_FIELD(def, int, 0xc4);
    ai->unknowncc = OBJ_FIELD(def, int, 0xc0);
    if (OBJ_FIELD(def, char, 0x8c) & 1) {
        OBJ_FIELD(ai, int, 0x1dc) = OBJ_FIELD(def, int, 0x90);
        OBJ_FIELD(ai, int, 0x1f4) = OBJ_FIELD(def, int, 0x90);
    } else if (OBJ_FIELD(def, char, 0xac) & 1) {
        OBJ_FIELD(ai, int, 0x1dc) = OBJ_FIELD(def, int, 0xb0);
        OBJ_FIELD(ai, int, 0x1f4) = OBJ_FIELD(def, int, 0xb0);
    }
    ai->mode = 0x10;
    obj->delay = g_858d08;
    if (++g_858d08 >= 0x10)
        g_858d08 = 0;
    g_VehStates[ai->laststate].enter(obj);
    if (*((char *)obj->def + 0x4f6))
        SeatRiders(obj);
}

// 0x454cb0
void Call454cd0(OBJECT *obj, int a, int b)
{
    RocketVehicleEvent2(obj, a, b);
}

// 0x454cd0: the same for another kind of vehicle (the states 19, 23; 22
// and 24 change in a network game; a hit is a message 1 of kind 0).
void RocketVehicleEvent2(OBJECT *obj, int kind, int b)
{
    VEHAI *ai = VEHAI_OF(obj);
    VEHMSG m;
    int c;

    if (!ai)
        return;
    if ((!OBJ_FIELD(ai, int, 0xd8) && !OBJ_FIELD(ai, int, 0xdc)) ||
        (!OBJ_FIELD(ai->def, int, 0x78) && !OBJ_FIELD(ai->def, int, 0x98))) {
        if (!ai->numseats)
            ai->unknownc4 = 1;
    }
    c = ai->unknownbc;
    if (ai->unknownc0 != c) {
        c = 2;
        if (!(ai->def[0x60] & c) && ai->laststate != 23)
            ai->state = 19;
    }
    ai->unknownc0 = c;
    switch (kind) {
    case 0:
        if (g_IsHost)
            g_VehStates[ai->laststate].update(obj);
        ai->updates++;
        obj->delay = ai->mode;
        break;
    case 1:
        m.type = 1;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        *(float *)&m.unknown08 = 0.0f;
        m.value = OBJ_FIELD(GetEvent(), int, 0x44);
        AddVehMsg(&m);
        break;
    case 4:
        if (!g_IsHost && g_Multiplayer) {
            obj->health = 0;
            g_VehStates[ai->laststate].update(obj);
            m.type = 0x14;
            m.vehicle = ai - g_VehAIs;
            m.unknown04 = 9;
            *(float *)&m.unknown08 = 0.0f;
            m.value = 0;
            AddVehMsg(&m);
        }
        break;
    }
    if (g_IsHost || Dead(ai)) {
        if (ai->state != ai->laststate) {
            g_VehStates[ai->laststate].leave(obj);
            g_VehStates[ai->state].enter(obj);
            ai->laststate = ai->state;
        }
    }
}

// 0x454eb0: starts the effect particle at the user points with the name
// name of a model of obj, when obj is near the eye (75 units; 150 in one
// frame of four).
void PointEffects(OBJECT *obj, MODEL *model, char *name, int particle)
{
    int range;
    VECTOR v;
    PARTICLE p;
    MATRIX m;
    char *pt;
    int i;
    int dx;
    int dy;

    if (!model)
        return;
    memset(&p, 0, sizeof(p));
    pt = (char *)model->points;
    range = (g_Frame & 3) ? 0x12c0000 : 0x2580000;
    dx = obj->pos.x - g_EyePos.x;
    dy = obj->pos.y - g_EyePos.y;
    if (Distance(abs(dx), abs(dy), 0) > range)
        return;
    if (obj->unknown12c)
        PlaceMatrixEx(&m, &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(&m, &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(&m, &obj->place);
    memset(&p, 0, sizeof(p));
    p.particle = particle;
    for (i = 0; i < model->numpoints; i++, pt += 0x30) {
        if (_stricmp(pt + 0x20, name))
            continue;
        v.x = ((VECTOR *)pt)->x;
        v.y = ((VECTOR *)pt)->y;
        v.z = ((VECTOR *)pt)->z;
        TransformPoint(&m, &v, &v);
        p.pos.x = v.x;
        p.pos.y = v.y;
        p.pos.z = v.z;
        v.x = ((VECTOR *)(pt + 0xc))->x;
        v.y = ((VECTOR *)(pt + 0xc))->y;
        v.z = ((VECTOR *)(pt + 0xc))->z;
        TransformDir(&m, &v, &v);
        p.dir.x = v.x;
        p.dir.y = v.y;
        p.dir.z = v.z;
        p.type = 2;
        p.target = obj;
        SpawnParticle(&p, 0);
    }
}
