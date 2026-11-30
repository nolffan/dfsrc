// flares.cpp -- the commands of the vehicles (the queue of VEHMSG) and the
// flares ("flare", "prim", "sec", GROUND_FLARE).
// Reconstructed for dfsrc from dfbhd.exe (0x44b6a0..0x44c380).

#include <stdlib.h>
#include <string.h>
#include "dialog.h"
#include "ammodef.h"

extern "C" {
int Unknown472290(VECTOR *pos, OBJECT *obj, int *out, int c);  // 0x472290
}


// 0x44b6a0: near: retail reads the kind of the definition again for the
// second compare (1 byte). Gives a free AI to the vehicle obj with the definition name,
// and finds the points of its weapons and flares in its model.
void NewVehAI(OBJECT *obj, char *name)
{
    VEHAI *ai;
    char *def;
    MODEL *model;
    USERPOINT *p;
    int i;

    ai = 0;
    for (i = 0; i < 0x100; i++) {
        if (!g_VehAIs[i].obj) {
            ai = &g_VehAIs[i];
            break;
        }
    }
    if (!ai)
        return;
    memset(ai, 0, sizeof(*ai));
    VEHAI_OF(obj) = ai;
    ai->obj = obj;
    ai->extra = &g_VehData.extra[i];
    memset(ai->extra, 0, sizeof(VEHEXTRA));
    def = LoadPlaneDef(name);
    ai->def = def;
    ai->state = ai->laststate = ai->unknown18 = *(int *)(def + 0x18);
    ai->unknownb0 = *(int *)(def + 0x1c);
    ai->unknownb4 = *(int *)(def + 0x20);
    ai->unknownc0 = *(int *)(def + 0x24);
    ai->unknown1b4 = *(int *)(def + 0x38);
    ai->unknown2d4 = -0x30000;
    ai->unknown2d8 = 0;
    if (*(int *)(def + 0x10) == 1 || *(int *)(def + 0x10) == 2) {
        ai->unknown318 = *(int *)(def + 0xb4);
        ai->unknown318 = *(int *)(def + 0x94);
    }
    ai->place = obj->place;
    model = obj->model;
    if (!model)
        return;
    for (i = 0, p = model->points; i < model->numpoints; i++, p++) {
        if (strncmp(p->unknown00 + 0x20, "prim", 4) == 0) {
            ai->prim[ai->numprim] = (VECTOR *)p;
            if (++ai->numprim == 0x10)
                break;
        }
    }
    model = obj->model;
    for (i = 0, p = model->points; i < model->numpoints; i++, p++) {
        if (strncmp(p->unknown00 + 0x20, "sec", 3) == 0) {
            ai->sec[ai->numsec] = (VECTOR *)p;
            if (++ai->numsec == 0x10)
                break;
        }
    }
    model = obj->model;
    for (i = 0, p = model->points; i < model->numpoints; i++, p++) {
        if (strncmp(p->unknown00 + 0x20, "flare", 5) == 0) {
            ai->flares[ai->numflares] = (VECTOR *)p;
            if (++ai->numflares == 0x10)
                break;
        }
    }
}

// 0x44b900: tests that a vehicle is 4 units above the ground at least (the
// vehicles of the kinds 3, 14, 15, 23 and 24 are never).
int AboveGround(OBJECT *obj)
{
    int *kind = OBJ_FIELD(obj, int *, 0x34);
    int out;

    if (kind == 0)
        return 0;
    switch (kind[4]) {
    case 3:
    case 14:
    case 15:
    case 23:
    case 24:
        return 0;
    }
    return obj->pos.z - Unknown472290(&obj->pos, obj, &out, 0) >= 0x40000;
}

// 0x44b980: puts a command into the queue.
void QueueVehMsg(VEHMSG *msg)
{
    AddVehMsg(msg);
}

// 0x44b9c0: gives the commands of the queue whose time has come to their
// vehicles (the AI state handles the command and can change the state).
void UpdateVehMsgs(void)
{
    VEHMSG *m;
    VEHAI *ai;
    int i;

    i = 0;
    if (g_VehQueue.count > 0) {
        m = g_VehQueue.msgs;
        do {
            *(float *)&m->unknown08 -= 0.016f;
            if (*(float *)&m->unknown08 <= 0.0f) {
                ai = &g_VehAIs[(unsigned short)m->vehicle];
                if (ai->obj) {
                    g_VehStates[ai->laststate].message(ai->obj, m);
                    if (ai->state != ai->laststate) {
                        g_VehStates[ai->laststate].leave(ai->obj);
                        g_VehStates[ai->state].enter(ai->obj);
                        ai->laststate = ai->state;
                    }
                }
                *m = g_VehQueue.msgs[g_VehQueue.count - 1];
                g_VehQueue.count--;
                i--;
                m--;
            }
            i++;
            m++;
        } while (i < g_VehQueue.count);
    }
}

// 0x44c0f0: a vehicle fires its flares (FLARE; GROUND_FLARE for the
// vehicles of the kind 2) from its flare points.
void FireFlares(OBJECT *obj)
{
    int weapon;
    VEHAI *ai = VEHAI_OF(obj);
    VECTOR v;
    PLACE place;
    MATRIX m;
    VECTOR *p;
    int i;

    if (!ai)
        return;
    weapon = obj->weapondef;
    if (((int *)ai->def)[4] == 2) {
        if (!g_GroundFlareAmmo)
            g_GroundFlareAmmo = FindAmmoDef("GROUND_FLARE");
        obj->weapondef = g_GroundFlareAmmo;
    } else {
        if (!g_FlareAmmo)
            g_FlareAmmo = FindAmmoDef("FLARE");
        obj->weapondef = g_FlareAmmo;
    }
    place = obj->place;
    if (ai->numflares) {
        if (obj->unknown12c)
            PlaceMatrixEx(&m, &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&m, &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&m, &obj->place);
        if (ai->flare >= ai->numflares)
            ai->flare = 0;
        for (i = ai->flare; i < ai->numflares; i++) {
            p = ai->flares[i];
            v.x = p->x;
            v.y = p->y;
            v.z = p->z;
            TransformPoint(&m, &v, &v);
            place.pos.x = v.x;
            place.pos.y = v.y;
            place.pos.z = v.z;
            ShotEffects(&place, obj, obj->weapondef);
        }
        ai->flare++;
        if (ai->flare >= ai->numflares)
            ai->flare = 0;
    } else
        ShotEffects(&place, obj, obj->weapondef);
    obj->weapondef = weapon;
}

// 0x44c2a0: the vehicles of the side of obj that are near it (100 units;
// the range that the callers give is not used)
// are alerted.
void AlertVehicles(OBJECT *obj, int range)
{
    OBJECT *o;
    VEHAI *ai;
    int dx;
    int dy;
    int dz;
    int n;
    int i;

    if (!VEHAI_OF(obj))
        return;
    n = g_NumObjectsB;
    for (i = 0, o = g_ObjectsB; i < n; i++, o++) {
        ai = VEHAI_OF(o);
        if (!o->used || !obj->info || o->side != obj->side || (o->flags & 4)
            || o->health <= 0 || o == obj || (o->flags & 1))
            continue;
        dx = o->pos.x - obj->pos.x;
        dy = o->pos.y - obj->pos.y;
        dz = o->pos.z - obj->pos.z;
        if (Distance(abs(dx), abs(dy), abs(dz)) <= 0x640000) {
            obj->info->unknown108 = 2;
            if (ai)
                ai->unknownbc = 2;
        }
    }
}
