// dlgitems.cpp -- the items of the objects: the models, the removal of
// objects, the commands of the scripts on the objects of an identifier or
// a group (the side, the group, the health, the four values of the group).
// Reconstructed for dfsrc from dfbhd.exe (0x43d6a0..0x442130).

#ifdef DFSRC_LINUX
/* On Linux C++ names of globals are not decorated with their type:
 * this file's global of this name is another than the other files'
 * (retail has two), so it has a name of its own (docs/PORTING.md). */
#define g_Marks g_Marks_7f8228
#endif
#include "dfint.h"
#include <math.h>
#include "hudblock.h"
#include <stdlib.h>
#include <string.h>
#include <string>
#include "dialog.h"
#include "trigger.h"
#include "ai.h"
#include "session.h"
#include "player.h"
#include "ammodef.h"

// The 64 timers of the scripts (0x40 bytes each, 0x714440).
struct SCRIPTTIMER {
    char unknown00[0x0c];
    int time;                                   // +0x0c
    char unknown10[0x40 - 0x10];
};

// The timers are in the state of the groups: g_Groups[n] + 0x10 (items.cpp).
#include "blk_items.h"
#define g_ScriptTimers ((SCRIPTTIMER *)((char *)g_Groups + 0x10)) // 0x714440

// A mark of the replay (0x28 bytes; savegame.cpp uses the marks).
struct REPLAYMARK {
    int flags;                                  // +0x00
    int kind;                                   // +0x04
    int x1, x2;                                 // +0x08
    int y1, y2;                                 // +0x10
    int z1, z2;                                 // +0x18
    DFINT value;                                  // +0x20
    int time;                                   // +0x24, the marks with a time
};

VECTOR g_CameraPos;                                          // 0x7f2e30
VECTOR g_CameraAngle;                                        // 0x7f2e40
REPLAYMARK g_Marks2[0xff];                                   // 0x7f2e50
int g_NumMarks;                                              // 0x7f5628
int g_7f569c;                                                // 0x7f569c
char g_LoadName[0x20];                                       // 0x7f5a30, the name of the saved game to load
REPLAYMARK g_Marks1[0xff];                                   // 0x7f5a50
// The size: to g_OutTime (0x7f832c).
int g_Marks[0x41];                                           // 0x7f8228
// The globals 0x7f832c..0x7fab14 that savegame.cpp uses (the timed marks
// of a replay, the state of a load).
int g_OutTime;                                               // 0x7f832c
REPLAYMARK g_TimedMarks[0xff];                               // 0x7f8330
int g_NumMarks1;                                             // 0x7fab08
int g_NumMarks2;                                             // 0x7fab0c
int g_7fab10;                                                // 0x7fab10
int g_LoadError;                                             // 0x7fab14, 1: failed, 2: no file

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

void ObjectAction(RECTCOND *c, OBJECT *obj);                 // 0x43e680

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
void FindObjectPlane(OBJECT *obj);                           // 0x475460
void ServerDoor(OBJECT *obj);                                // 0x4ace00
OBJECT *RayHit0(OBJECT *from, VECTOR *a, VECTOR *b);         // 0x4c3cb0
void SetGroupState0(int group);                               // 0x416db0
void SetGroupState1(int group);                               // 0x416dd0
extern "C" void SetGroupState2(int group);                               // 0x416df0
int EwepLeave(OBJECT *obj, OBJECT *veh);                     // 0x4d4480
void SetObjectPath(int id, int path, int node);              // 0x440900
int EnemyInView(OBJECT *obj, int range, unsigned int fov);   // 0x43de50
void SetGroupPath(int group, int path, int node);            // 0x43e0c0
void MoveGroupToMarker(int group, int id);                   // 0x43f040
void MoveObjectToMarker(int id, int marker);                 // 0x440cf0
int GetPlace(VECTOR *out, OBJECT *obj);                      // 0x441500
int GetEyePlace(VECTOR *out, OBJECT *obj);                   // 0x4416a0
void FreeObject(OBJECT *obj);                                // 0x4418b0
void FreeAnimObj(void *obj);                                 // 0x4148e0
void FreeModelInst(OBJECT *obj);                             // 0x4f6690
void DropObject(OBJECT *holder);                             // 0x43d420
void SendControl(OBJECT *obj, OBJECT *veh, int kind);        // 0x430de0
void LeaveControl(OBJECT *obj, OBJECT *veh, int kind);       // 0x430ee0
void FreeObjectEffect(OBJECT *obj);                          // 0x55ce50
void RemoveShadow(OBJECT *obj);                              // 0x534bd0
void RemoveLight(int id);                                    // 0x50cbb0
void ClearMark(OBJECT *obj);                                 // 0x4264f0
void ClearMineField(OBJECT *obj);                            // 0x4d5530
void ClearDialogSound(DFINT sound);                            // 0x4bdbc0
int EwepEnter(OBJECT *obj, OBJECT *veh, unsigned char seat, int force); // 0x4d43f0
WEAPON *VehicleWeapon(OBJECT *obj);                          // 0x4d47b0
int SaveGunner(OBJECT *obj, char *save, int event);          // 0x441f00
void ResetSoldier(OBJECT *obj, int kill);                    // 0x4771a0 (bms.cpp)
}

int NearestPathNode(OBJECT *obj, int path);                  // 0x406460
int RemoveBrain(OBJECT *obj);                                // 0x4096c0

extern "C" int LineOfFire(OBJECT *from, VECTOR *a, DFINT unknown, VECTOR *b); // 0x41a490
extern int g_Frame;                                          // 0x9f374c
extern int g_9f3710;                                         // 0x9f3710
extern int g_GameState;                                      // 0x9f3704
extern int g_7fab10;                                         // 0x7fab10

extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8 (itemdefs.cpp)
extern int g_NumObjDefs;                                     // 0x87a7cc (itemdefs.cpp)
extern "C" {
void Error(char *message);                                   // 0x4c5ee0 (tokfile.cpp)
void GetModelFns(int tag, void *draw, void *before);         // 0x48da20 (effects.cpp)
void *GetMatrixFn(int tag);                                  // 0x48dac0 (effects.cpp)
void SetNoShadowMask(int mask);                              // 0x518780 (gpm.cpp)
char *LoadGpmModel(char *name, int *size);                   // 0x5187a0 (gpm.cpp)
int LoadModel(char *file);                                   // 0x4f66d0 (grm.cpp)
}

#define MDL_INT(m, off) (*(int *)((m) + (off)))

// The functions of the parts of a loaded model from its tags (+0x40..).
inline void ModelFns(char *m)
{
    int scratch;

    GetModelFns(MDL_INT(m, 0x40), m + 0x70, &scratch);
    GetModelFns(MDL_INT(m, 0x44), m + 0x74, &scratch);
    GetModelFns(MDL_INT(m, 0x48), m + 0x78, &scratch);
    GetModelFns(MDL_INT(m, 0x4c), m + 0x7c, &scratch);
    MDL_INT(m, 0x80) = (int)GetMatrixFn(MDL_INT(m, 0x40));
}

#define DEF_PTR(i, off) (*(char **)((char *)&g_ObjDefs[i] + (off)))
#define DEF_STR(i, off) ((char *)&g_ObjDefs[i] + (off))

// 0x43d6a0: loads the models of an object type (the model, the model of
// the far view, the damaged one, the "xb" of an "xa", the shadow and the
// model of the cockpit); a missing model is told.
// The scratch word is a local of the inline ModelFns (thus loaded gets the
// slot of item).
void LoadItem(int item)
{
    int tag;
    int missing;
    OBJDEF *def;
    int i;
    char *m;
    int loaded;
    char name[16];
    char text[128];

    tag = 0;
    missing = 0;
    if (item < 0 || item >= g_NumObjDefs)
        Error("Illegal Item Type, dcb_EnableItemType");
    i = item;
    def = &g_ObjDefs[i];
    if (DEF_PTR(i, 0xbc))
        return;
    if (*DEF_STR(i, 0x3c)) {
        if (OBJ_FIELD(&g_ObjDefs[i], int, 0x38) == 3)
            SetNoShadowMask(1);
        DEF_PTR(i, 0xbc) = LoadGpmModel(DEF_STR(i, 0x3c), &loaded);
        SetNoShadowMask(0);
        if (loaded) {
            m = DEF_PTR(i, 0xbc);
            ModelFns(m);
            tag = MDL_INT(m, 0x40);
        }
        if (!DEF_PTR(i, 0xbc))
            missing = 1;
    }
    if (*DEF_STR(i, 0x4c)) {
        DEF_PTR(i, 0xc0) = LoadGpmModel(DEF_STR(i, 0x4c), &loaded);
        if (loaded)
            ModelFns(DEF_PTR(i, 0xc0));
        if (!DEF_PTR(i, 0xc0) && *(short *)DEF_STR(i, 0x15c))
            missing++;
        sprintf(name, "%s", DEF_STR(i, 0x4c));
        _strlwr(name);
        if (name[strlen(name) - 2] == 'x' && name[strlen(name) - 1] == 'a') {
            name[strlen(name) - 1] = 'b';
            DEF_PTR(i, 0xc4) = LoadGpmModel(name, &loaded);
            if (loaded)
                ModelFns(DEF_PTR(i, 0xc4));
        }
    }
    if (!DEF_PTR(i, 0xc4) && *DEF_STR(i, 0x5c)) {
        DEF_PTR(i, 0xc4) = LoadGpmModel(DEF_STR(i, 0x5c), &loaded);
        if (loaded)
            ModelFns(DEF_PTR(i, 0xc4));
    }
    if (*DEF_STR(i, 0x6c)) {
        DEF_PTR(i, 0xc8) = LoadGpmModel(DEF_STR(i, 0x6c), &loaded);
        if (loaded)
            ModelFns(DEF_PTR(i, 0xc8));
    }
    if (*DEF_STR(i, 0x8c)) {
        DEF_PTR(i, 0xe4) = LoadGpmModel(DEF_STR(i, 0x8c), &loaded);
        if (loaded) {
            int scratch;

            m = DEF_PTR(i, 0xe4);
            tag = tag == 'org0' ? 'shd2' : 'shdw';
            GetModelFns(tag, m + 0x70, &scratch);
            GetModelFns(tag, m + 0x74, &scratch);
            GetModelFns(tag, m + 0x78, &scratch);
            GetModelFns(tag, m + 0x7c, &scratch);
            MDL_INT(m, 0x80) = (int)GetMatrixFn(MDL_INT(m, 0x40));
        }
    }
    if (*DEF_STR(i, 0xac)) {
        DEF_PTR(i, 0x100) = LoadGpmModel(DEF_STR(i, 0xac), &loaded);
        if (!DEF_PTR(i, 0x100))
            missing++;
    }
    if (OBJ_FIELD(&g_ObjDefs[i], int, 0x38) == 8 && DEF_PTR(i, 0xbc))
        OBJ_FIELD(&g_ObjDefs[i], int, 0x180) = 0x3c;
    if (OBJ_FIELD(&g_ObjDefs[i], int, 0x38) == 3)
        LoadModel(DEF_STR(i, 0x3c));
    if (missing) {
        sprintf(text, "Missing 3di(s) from %s/n", def);
        Error(text);
    }
}

// 0x43dc00: the animation of a hit (type 1: of the kind and side; 2: of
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
        anim = side + 0xee;
        break;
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

    if (g_PlayerState.player && obj->side != g_PlayerState.player->side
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

// 0x43de50: 1 if an enemy (a soldier, or a static thing of category 1 that
// moves) is in the range and in the view of an object and can be hit.
int EnemyInView(OBJECT *obj, int range, unsigned int fov)
{
    int dy;
    int dx;
    int side;
    VECTOR eye;
    VECTOR p;
    OBJECT *o;
    int i;
    int r;

    side = obj->side;
    eye.x = obj->pos.x;
    eye.y = obj->pos.y;
    eye.z = obj->pos.z + 0x4ccc;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (!o->used || (o->flags & 2) || !o->def || !o->model)
            continue;
        if (o->side == side && (g_GameFlags & 0x8000))
            continue;
        dx = o->pos.x - obj->pos.x;
        dy = o->pos.y - obj->pos.y;
        if (DIST(dx, dy, o->pos.z - obj->pos.z) > range)
            continue;
        if ((unsigned int)abs((int)(atan2((double)dy, (double)dx) * RAD2ANGLE) - obj->angle.x) > fov)
            continue;
        r = LineOfFire(obj, &eye, (DFINT)o, &o->pos);
        if (r > 0 && r <= 2)
            return 1;
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (!o->used || (o->flags & 6) || !o->def || !o->model)
            continue;
        if (o->side == side && (g_GameFlags & 0x8000))
            continue;
        if (o->def->category != 1)
            continue;
        dx = o->pos.x - obj->pos.x;
        dy = o->pos.y - obj->pos.y;
        if (DIST(dx, dy, o->pos.z - obj->pos.z) > range)
            continue;
        if ((unsigned int)abs((int)(atan2((double)dy, (double)dx) * RAD2ANGLE) - obj->angle.x) > fov)
            continue;
        p.x = o->pos.x;
        p.y = o->pos.y;
        p.z = o->pos.z + 0x10000;
        r = LineOfFire(obj, &eye, (DFINT)o, &p);
        if (r > 0 && r <= 2 && o->speed >= 0x1999)
            return 1;
    }
    return 0;
}

// 0x43e0c0: puts the soldiers and the static things of a group on a path,
// at a node (-1: the node nearest to each).
void SetGroupPath(int group, int path, int node)
{
    OBJECT *o;
    VEHAI *v;
    CAITeam *team;
    int i;
    int n;

    if (node == -1)
        n = -1;
    else
        n = node;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->group == group && o->info) {
            team = FindTeam(o->group);
            if (team)
                team->Reset(o->info->brain);
            if (o->info->brain)
                o->info->brain->ClearTask();
            UnuseNode(o);
            if (o->attach && !(o->flags & 1)) {
                EwepLeave(o, o->attached);
                OBJ_FIELD(o, int, 0xdc) = 0;
                o->weapondef = 0;
                OBJ_FIELD(o, short, 0xf4) = 0;
                OBJ_FIELD(o, int, 0x170) = 0;
            }
            o->info->mode = 1;
            o->info->path = path;
            OBJ_FIELD(o, int, 0xfc) = 0;
            if (n == -1)
                o->info->node = NearestPathNode(o, path);
            else
                o->info->node = n;
            v = VEHAI_OF(o);
            o->flags &= 0xf7ffbfff;
            if (v) {
                v->unknown38 = o->info->mode;
                v->path = o->info->path;
                v->node = o->info->node;
            }
        }
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->group == group && o->info) {
            o->info->mode = 1;
            o->info->path = path;
            if (n == -1)
                o->info->node = NearestPathNode(o, path);
            else
                o->info->node = n;
            v = VEHAI_OF(o);
            o->flags &= 0xf7ffbfff;
            if (v) {
                v->unknown38 = o->info->mode;
                v->path = o->info->path;
                v->node = o->info->node;
            }
        }
    }
}

// 0x43e2d0
void RemoveObject(OBJECT *obj)
{
    RemoveObjectScars(obj);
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
    if (obj != g_PlayerState.player)
        OBJ_FIELD(obj, int, 0x248) = 0;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->used && o != obj && o->info->target == obj) {
            o->info->target = 0;
            o->info->flags &= ~0x40;
        }
    }
    ResetObjects();
}

// 0x43e370: sets a timer of the scripts (in seconds).
void SetScriptTimer(int n, int seconds)
{
    if (n >= 0 && n < 64)
        g_ScriptTimers[n].time = seconds * 256000 / 60 * 256 / 60;
}

// A flag that is not at its home goes back to it (when it is near its
// home, it is only put there again). 1 if it moved.
// near: only the two points of the ray. Retail loads x, y, z into ecx,
// edx, eax, copies z to edi, adds 0x8000 to eax (from.z, stored first) and
// subtracts 0xa0000 from edi (`sub`, to.z, stored last). Ours loads into
// eax, ecx, edi, makes from.z with `lea` and to.z with `add` of the
// negative constant (one instruction less).
// Tried in the m7 round, without result: z -= 0xa0000, to.z -= 0xa0000,
// struct copies of the position, no x/y/z locals, the stores of to before
// from, a dead use of z.
// Tried in wave 5: (1) Each form where z is a local gives our code again
// (a second local for the copy, `+=`/`-=` on the local or on from.z/to.z
// after the stores, an unsigned subtraction, a local VECTOR). (2) Forms
// without a z local (`to.z = from.z = place->pos.z; from.z += 0x8000;
// to.z -= 0xa0000;`) give retail's `sub` and the copy, but then z stays
// in edi, the copy gets the `sub`, and x and y are loaded late. (3) Two
// struct copies (`from = place->pos; to = place->pos;` and the two
// changes of z) give retail's last eight instructions, but the position
// is read two times (420 bytes). (4) `to = place->pos;` with from made
// of the fields of to gives `sub` on edi but from.z with `lea`.
// (5) The two points as members of one structure, and an inline function
// that fills a point: our code again.
// 0x43e3d0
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
        FindObjectPlane(obj);
        if (g_IsHost && g_Multiplayer)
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
    FindObjectPlane(obj);
    if (g_IsHost && g_Multiplayer)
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
                    ObjectAction(c, o);
            for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++)
                if (o->group == group)
                    ObjectAction(c, o);
            for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++)
                if (o->group == group)
                    ObjectAction(c, o);
            if (c->on == 5)
                SetGroupState2(group);
            else if (c->on == 6)
                SetGroupState0(group);
            else if (c->on == 22)
                SetGroupState1(group);
        }
    }
}

extern "C" {
void SoldierUpdate2(OBJECT *obj);                            // 0x477350
void SoldierInit2(OBJECT *obj, int event, int arg);          // 0x477310
void AttachTo(OBJECT *obj, int id);                          // 0x475920
}
void ClearAI98(VEHAI *ai, int flag);                         // 0x44ca10 (attach.cpp)

#define ACTARG(c, off) OBJ_FIELD(c, int, off)
// A flag of the AI of a soldier (OBJINFO +0x34) on or off.
#define INFOFLAG(obj, c, f) \
    if ((obj)->info) { \
        if (!ACTARG(c, 0x10)) \
            OBJ_FIELD((obj)->info, unsigned int, 0x34) &= ~(f); \
        else \
            OBJ_FIELD((obj)->info, unsigned int, 0x34) |= (f); \
    } \
    break
// A command of a vehicle.
#define VEHCMD(obj, t, v) \
    if (VEHAI_OF(obj)) { \
        msg.type = (t); \
        msg.vehicle = VEHAI_OF(obj) - g_VehAIs; \
        msg.unknown04 = 0; \
        msg.unknown08 = 0; \
        msg.value = (v); \
        msg.unknown10 = 0; \
        QueueVehMsg(&msg); \
    } \
    break

// 0x43e680: an action of a trigger on an object (c->on is the action,
// +0x10.. its arguments): the settings of its AI (OBJINFO), the commands
// of a vehicle, its update and its flags.
// near: 40 bytes more than retail (the tests of OBJECT+0x38 and +0x34 are
// loaded again in retail).
void ObjectAction(RECTCOND *c, OBJECT *obj)
{
    VEHMSG msg;
    int i, m, n;
    float f;
    VEHAI *ai;

    switch (c->on) {
    case 1:
        if (obj->info)
            OBJ_FIELD(obj->info, int, 0x80) = ACTARG(c, 0x10);
        break;
    case 2:
        INFOFLAG(obj, c, 2);
    case 3:
        INFOFLAG(obj, c, 0x10);
    case 4:
        INFOFLAG(obj, c, 0x20);
    case 5:
        if (obj->info)
            OBJ_FIELD(obj->info, char, 0x108) = 2;
        VEHCMD(obj, 6, 2);
    case 22:
        if (obj->info) {
            OBJ_FIELD(obj->info, char, 0x108) = 1;
            OBJ_FIELD(obj->info, int, 0xf0) = 0xe88;
            if (VEHAI_OF(obj)) {
                msg.type = 6;
                msg.vehicle = VEHAI_OF(obj) - g_VehAIs;
                msg.unknown04 = 0;
                msg.unknown08 = 0;
                msg.value = 1;
                msg.unknown10 = 0;
                QueueVehMsg(&msg);
            }
        }
        break;
    case 6:
        if (obj->info)
            OBJ_FIELD(obj->info, char, 0x108) = 0;
        VEHCMD(obj, 6, 0);
    case 7:
        if (obj->info)
            OBJ_FIELD(obj->info, int, 0x104) = ACTARG(c, 0x10) * 0x10000 / 360;
        break;
    case 8:
        if (obj->info && ACTARG(c, 0x10)) {
            OBJ_FIELD(obj->info, int, 0x90) = 100 - ACTARG(c, 0x10);
            if (OBJ_FIELD(obj->info, int, 0x90) < 0)
                OBJ_FIELD(obj->info, int, 0x90) = 0;
        }
        break;
    case 9:
        if (obj->info)
            OBJ_FIELD(obj->info, int, 0x98) = (ACTARG(c, 0x10) << 16) / 100;
        break;
    case 10:
        if (obj->info)
            OBJ_FIELD(obj->info, int, 0xb0) = ACTARG(c, 0x10) * 62;
        break;
    case 11:
        if (obj->info)
            OBJ_FIELD(obj->info, int, 0xb4) = ACTARG(c, 0x10) * 62;
        break;
    case 12:
        if (obj->info)
            OBJ_FIELD(obj->info, int, 0xbc) = ACTARG(c, 0x10) * 62;
        break;
    case 13:
        if (obj->info)
            OBJ_FIELD(obj->info, int, 0xa0) = ACTARG(c, 0x10) * 256 / 360;
        break;
    case 14:
        INFOFLAG(obj, c, 0x100);
    case 15:
        INFOFLAG(obj, c, 1);
    case 16:
        INFOFLAG(obj, c, 0x200);
    case 17:
        INFOFLAG(obj, c, 0x400);
    case 18:
        INFOFLAG(obj, c, 0x800);
    case 19:
        INFOFLAG(obj, c, 0x200000);
    case 23:
        INFOFLAG(obj, c, 0x40000);
    case 25:
        INFOFLAG(obj, c, 0x100000);
    case 24:
        INFOFLAG(obj, c, 0x80000);
    case 20:
        INFOFLAG(obj, c, 0x8000);
    case 21:
        if (obj->info) {
            OBJ_FIELD(obj->info, unsigned int, 0x34) &= ~0x20000;
            if (!ACTARG(c, 0x10))
                OBJ_FIELD(obj->info, unsigned int, 0x34) &= ~0x10000;
            else
                OBJ_FIELD(obj->info, unsigned int, 0x34) |= 0x10000;
        }
        break;
    case 26:
        VEHCMD(obj, 9, ACTARG(c, 0x10));
    case 27:
        VEHCMD(obj, 8, ACTARG(c, 0x10));
    case 28:
        VEHCMD(obj, 7, ACTARG(c, 0x10));
    case 29:
        VEHCMD(obj, 10, ACTARG(c, 0x10));
    case 30:
        VEHCMD(obj, 11, ACTARG(c, 0x10));
    case 44:
        if (VEHAI_OF(obj))
            ClearAI98(VEHAI_OF(obj), ACTARG(c, 0x10));
        break;
    case 32:
        if (VEHAI_OF(obj))
            OBJ_FIELD(VEHAI_OF(obj), int, 0x1b4) = 1;
        break;
    case 33:
        if (VEHAI_OF(obj))
            OBJ_FIELD(VEHAI_OF(obj), int, 0x1b4) = 0;
        break;
    case 34:
        i = ACTARG(c, 0x10) - 1;
        m = ACTARG(c, 0x14);
        if (i > 1 || i < 0)
            break;
        f = ACTARG(c, 0x18) ? ACTARG(c, 0x18) * (1.0f / 65536.0f) : 0.0f;
        ai = VEHAI_OF(obj);
        if (ai && m <= 1 && m >= -1) {
            OBJ_FIELD(ai, int, 0x1b8 + i * 4) = m;
            n = (int)(65536.0f / f * 0.016f);
            if (!n)
                n = 1;
            OBJ_FIELD(ai, int, 0x1c0 + i * 4) = n;
        }
        break;
    case 43:
        if (!ACTARG(c, 0x10))
            obj->flags &= ~0x40000000;
        else
            obj->flags |= 0x40000000;
        break;
    case 40:
        if (!ACTARG(c, 0x10)) {
            OBJ_FIELD(obj, int, 0x224) = OBJ_FIELD(obj->def, int, 300);
            OBJ_FIELD(obj, int, 0x228) = OBJ_FIELD(obj->def, int, 0x130);
        } else {
            OBJ_FIELD(obj, void *, 0x224) = (void *)SoldierInit2;
        }
        break;
    case 41:
        OBJ_FIELD(obj->info, int, 0xa4) = ACTARG(c, 0x10) << 16;
        break;
    case 42:
        OBJ_FIELD(obj->info, int, 0xa8) = ACTARG(c, 0x10) << 16;
        OBJ_FIELD(obj->info, int, 0xac) = ACTARG(c, 0x14) << 16;
        break;
    case 31:
        if (OBJ_FIELD(obj, void *, 0x224) == (void *)SoldierUpdate2
            || OBJ_FIELD(obj, void *, 0x224) == (void *)SoldierInit2)
            AttachTo(obj, ACTARG(c, 0x10));
        break;
    case 45:
        VEHCMD(obj, 0x15, ACTARG(c, 0x10));
    case 46:
        VEHCMD(obj, 0x16, ACTARG(c, 0x10));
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
                ObjectAction(c, o);
        }
    }
}

// The matrix of an object after a change of its place.
inline void PlaceObjectMatrix(OBJECT *o)
{
    if (o->flags & 0x80000) {
        if (o->unknown12c)
            PlaceMatrixEx(&OBJ_FIELD(o, MATRIX, 0x88), &o->place, o->unknown12c);
        else if (o->def && o->def->unknown184)
            PlaceMatrixEx(&OBJ_FIELD(o, MATRIX, 0x88), &o->place, o->def->unknown184);
        else
            PlaceMatrix(&OBJ_FIELD(o, MATRIX, 0x88), &o->place);
    }
}

// 0x43f040: moves the objects of a group to the place of a marker.
void MoveGroupToMarker(int group, int id)
{
    OBJECT *m;
    OBJECT *o;
    int i;

    m = 0;
    for (i = 0, o = g_PathObjects; i < g_NumPathObjects; i++, o++) {
        if (o->def && o->def->kind == 0x17c8 && o->speed == id) {
            m = o;
            break;
        }
    }
    if (m) {
        for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
            if (o->used && o->group == group) {
                o->place = m->place;
                o->flags &= ~0x80000;
                if (m->flags & 0x20)
                    o->flags |= 0x20;
                PlaceObjectMatrix(o);
                FindObjectPlane(o);
                ResetSoldier(o, 0);
            }
        }
        for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
            if (o->used && o->group == group) {
                o->place = m->place;
                o->flags &= ~0x80000;
                PlaceObjectMatrix(o);
                FindObjectPlane(o);
            }
        }
        for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
            if (o->used && o->group == group) {
                o->place = m->place;
                o->flags &= ~0x80000;
                PlaceObjectMatrix(o);
                FindObjectPlane(o);
            }
        }
        ResetObjects();
    }
}

// 0x43f330: moves the listener of the sounds to the camera.
void UpdateListener(void)
{
    PLACE place;

    if (!g_9f2194)
        return;
    if (CinemaRunning()) {
        GetCinemaPlace(&place);
        MoveListener((LISTENER *)&place);
        return;
    }
    if (!g_CamMode) {
        if (g_PlayerState.player)
            MoveListener((LISTENER *)&g_PlayerState.player->place);
    } else
        MoveListener((LISTENER *)&g_CamPlace);
}

// 0x43f3a0: finishes the objects of a group.
void FinishGroup(int group)
{
    OBJECT *o;
    int i;

    if (group == 0 || !g_IsHost)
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
    CountAliveGroups();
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
void SetObjectValue3(int id, int value)
{
    OBJECTVALUE(0x122)
}

// 0x43f7d0
void SetObjectValue2(int id, int value)
{
    OBJECTVALUE(0x120)
}

// 0x43f840
void SetObjectValue1(int id, int value)
{
    OBJECTVALUE(0x11e)
}

// 0x43f8b0
void SetObjectValue0(int id, int value)
{
    OBJECTVALUE(0x11c)
}

// 0x43f920: sets the side of an object.
void SetObjectSide(int id, int side)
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
#define RAD2ANGLE 683565275.57643158                // 0x611420, 2^31/pi

struct SQUIB {
    int speed;                                  // +0x00 (OBJECT+0x18c)
    int start;                                  // +0x04 (OBJECT+0x190), the frame of the start
    int steps;                                  // +0x08 (OBJECT+0x194)
    int target;                                 // +0x0c (OBJECT+0x198)
    char unknown10[0x14 - 0x10];
    int unknown14;                              // +0x14 (OBJECT+0x1a0)
    WEAPONDEF *weapon;                          // +0x18 (OBJECT+0x1a4)
    char unknown1c[0x2c - 0x1c];
    VECTOR mid;                                 // +0x2c (OBJECT+0x1b8), the top of the curve
    VECTOR from;                                // +0x38 (OBJECT+0x1c4)
    VECTOR step;                                // +0x44 (OBJECT+0x1d0)
    VECTOR dir;                                 // +0x50 (OBJECT+0x1dc)
    char unknown5c[0x88 - 0x5c];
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

extern "C" {
void Destroyed(OBJECT *obj, int how);                        // 0x4a58e0 (srvgame.cpp)
void IdentityMatrix(MATRIX *m);                              // 0x55e960 (fixmath.cpp)
void RotateMatrix(MATRIX *m, int yaw, int pitch, int roll);  // 0x55fe00 (fixmath.cpp)
int FindAmmoDef(char *name);                                 // 0x40f520 (ammodef.cpp)
}

// 0x43fb40: the function of a squib: when it starts (4), it takes the
// place of the object of its path identifier (OBJECT+0x164) as its
// target, and a copy of it flies on a curve to it.
// near (990 of 1005 bytes): retail has the end of the function (the
// store of the delay and the return) a third time, after the loop that
// finds a free object; ours jumps to the end there. Tried: the return in
// the loop written as `if (i >= 0x4b0) { ...; return; }`, a do-while loop
// with a goto to the code after it, a dead trace call after the return,
// the search in an inline function (the saved registers then come late).
// The start of the squib is in an `if (event == 4)` block that ends with
// its own return: this gives retail's second copy of the end.
void SquibUpdate(OBJECT *obj, int event, int arg)
{
    SQUIB *s;
    OBJECT *o;
    int id;
    int i;
    int d;
    int n;
    int angle;
    int x;
    VECTOR step;
    MATRIX m;

    if (event == 4) {
        s = (SQUIB *)&obj->doormask;
        s->target = 0;
        if (g_Multiplayer && g_IsHost)
            Destroyed(obj, 0);
        id = OBJ_FIELD(obj, int, 0x164);
        if (id) {
            for (i = 0, o = g_PathObjects; i < g_NumPathObjects; i++, o++) {
                if (o->used && o->pathid == id) {
                    if (OBJ_FIELD(o->def, char, 0x539))
                        s->target = id;
                    else
                        s->target = OBJ_FIELD(o, int, 0x164);
                    break;
                }
            }
            s->dir.x = o->pos.x - obj->pos.x;
            s->dir.y = o->pos.y - obj->pos.y;
            s->dir.z = o->pos.z - obj->pos.z;
            d = Distance(abs(s->dir.x), abs(s->dir.y), abs(s->dir.z));
            if (d < OBJ_FIELD(obj->def, int, 0x794)) {
                step.x = 0;
                step.y = 0;
                step.z = 0;
                s->steps = 1;
            } else {
                n = d / OBJ_FIELD(obj->def, int, 0x794);
                step.x = s->dir.x / n;
                s->steps = n;
                step.y = s->dir.y / n;
                step.z = s->dir.z / n;
            }
            s->start = g_Frame;
            s->speed = OBJ_FIELD(obj->def, int, 0x790);
            s->from = obj->pos;
            s->step = step;
            IdentityMatrix(&m);
            if (d) {
                s->dir.x = FixedDiv(s->dir.x, d);
                s->dir.y = FixedDiv(s->dir.y, d);
                s->dir.z = FixedDiv(s->dir.z, d);
                x = s->dir.x;
                angle = (int)(atan2((double)s->dir.y, (double)x) * RAD2ANGLE);
                if (x <= 0) {
                    angle += 0x7fffff80;
                    RotateMatrix(&m, 0, 0x3fffffc0, 0);
                } else
                    RotateMatrix(&m, 0, 0xc0000040, 0);
            } else {
                s->dir.x = 0;
                s->dir.y = 0x10000;
                s->dir.z = 0;
            }
            RotateMatrix(&m, -(obj->pitch + angle), 0, 0);
            TransformPoint(&m, &s->dir, &s->dir);
            s->mid.x = (obj->pos.x + o->pos.x) / 2 - FixedMul(s->dir.x, d * 2);
            s->mid.y = (obj->pos.y + o->pos.y) / 2 - FixedMul(s->dir.y, d * 2);
            s->mid.z = (o->pos.z + obj->pos.z) / 2 - FixedMul(s->dir.z, d * 2);
            if (OBJ_FIELD(obj->def, char, 0x539))
                OBJ_FIELD(obj, short, 0xf4) = FindAmmoDef(&OBJ_FIELD(obj->def, char, 0x539));
            if (OBJ_FIELD(obj, int, 0x178))
                s->weapon = WeaponDef(OBJ_FIELD(obj, int, 0x178));
            else
                s->weapon = 0;
            if (OBJ_FIELD(obj, short, 0xf4)) {
                i = 0;
                o = g_ObjectsB;
                do {
                    if (!o->used && !OBJ_FIELD(o, int, 0x298))
                        goto found;
                    i++;
                    o++;
                } while (i < 0x4b0);
                obj->delay = 0x7ffffff;
                return;
            found:
                if (i + 1 > g_NumObjectsB)
                    g_NumObjectsB = i + 1;
                if (o) {
                    *o = *obj;
                    OBJ_FIELD(o, int, 0x150) = g_Frame;
                }
            }
        }
        obj->delay = 0x7ffffff;
        return;
    }
    obj->delay = 0x7ffffff;
}

struct HITRAY2;
// A line through the objects (client.h's RAY, 0x70 bytes).
struct SQUIBRAY {
    VECTOR start;                               // +0x00
    VECTOR end;                                 // +0x0c
    VECTOR dir;                                 // +0x18
    int len;                                    // +0x24
    VECTOR min;                                 // +0x28
    VECTOR max;                                 // +0x34
    int unknown40;                              // +0x40
    OBJECT *from;                               // +0x44
    OBJECT *to;                                 // +0x48
    OBJECT *fromholder;                         // +0x4c
    OBJECT *toholder;                           // +0x50
    int faceflags;                              // +0x54
    int facekind;                               // +0x58
    int hit;                                    // +0x5c
    int t;                                      // +0x60
    int index;                                  // +0x64
    int part;                                   // +0x68
    int unknown6c;                              // +0x6c
};
extern "C" {
void RandomSpread(int *x, int *y, int spread);               // 0x48e250 (rounds.cpp)
int MakeRay(SQUIBRAY *ray, VECTOR *a, VECTOR *b, int h);          // 0x468cb0 (main.cpp)
int Unknown543350(VECTOR *a, VECTOR *b, VECTOR *out);        // 0x543350 (tiles.cpp)
int GroundHeight(int x, int y);                              // 0x5409a0 (polytrnmp.cpp)
int RayWater(SQUIBRAY *ray);                                      // 0x41a690 (sight.cpp)
int RayObjectsEx(OBJECT *objs, int n, SQUIBRAY *ray, int flag);  // 0x4c42d0 (scan.cpp)
int TerrainTypeAt(int x, int y);                             // 0x5406c0 (polytrnmp.cpp)
int RoundDamage(OBJECT *r, OBJECT *obj, HITRAY2 *hit);       // 0x4907e0 (rounds.cpp)
int PlaySound3(DFINT soundset, VECTOR *pos, OBJECT *obj);      // 0x4be5d0 (dbf.cpp)
}
extern int g_Unknowna0224c;                                  // 0xa0224c (dbf.cpp)
struct SKYINFO;
extern "C++" SKYINFO g_Sky;                                  // 0xb63320 (sky.h)
#define g_b63374 (*(int *)((char *)&g_Sky + 0x54)) // 0xb63374, g_Sky.water, the height of the water
extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8 (ammodef.cpp)

// The sound of the dialog channels (dbf.cpp's PlayDialog 0x4bda00).
struct SQUIBSOUND {
    OBJECT *obj;                                // +0x00
    int sound;                                  // +0x04
    VECTOR *pos;                                // +0x08
    VECTOR *vel;                                // +0x0c
    int channel;                                // +0x10
    int count;                                  // +0x14
    int volume;                                 // +0x18
    short unknown1c;                            // +0x1c
};
extern "C" void PlayDialog(SQUIBSOUND *sound);               // 0x4bda00 (dbf.cpp)

// The nearest hit of the line of a squib (a RAY and the hit).
struct SQUIBHIT {
    SQUIBRAY ray;                                    // +0x00
    int hit;                                    // +0x70
    int t;                                      // +0x74
    int index;                                  // +0x78
    int part;                                   // +0x7c
    int unknown80;                              // +0x80
};

#define SQUIB_HIT(h, r)                                         \
    {                                                           \
        (r).end.x = FixedMul(best, dir.x) + (r).start.x;        \
        (r).end.y = FixedMul(best, dir.y) + (r).start.y;        \
        (r).end.z = FixedMul(best, dir.z) + (r).start.z;        \
        (h).ray.start = (r).start;                              \
        (h).ray.end = (r).end;                                  \
        (h).ray.dir = (r).dir;                                  \
        (h).ray.len = (r).len;                                  \
        (h).ray.faceflags = (r).faceflags;                      \
        (h).ray.facekind = (r).facekind;                        \
        (h).hit = 1;                                            \
        (h).t = (r).t;                                          \
        (h).index = (r).index;                                  \
        (h).part = (r).part;                                    \
        (h).unknown80 = (r).unknown6c;                  \
    }

// 0x43ff30 ("squib"): the frame of the copy of a squib: for each step of
// its time, a line from its place along its direction (with a random
// spread) to the terrain, the water and the objects; the effect and the
// sound of the nearest hit, the damage to an object; then the next step
// of the curve. At the last step it frees the copy and kills its target.
// near: registers (obj in esi) and the order of the copies of the hit.
void SquibMove(OBJECT *obj)
{
    SQUIB *s = (SQUIB *)&obj->doormask;
    AMMODEF *ad;
    WEAPONDEF *weapon;
    int time;
    int best;
    int kind;
    int mat;
    int facekind;
    int target;
    DFINT snd;
    int dz;
    int dh;
    int rx;
    int ry;
    AMMOEFFECT *e;
    VECTOR dir;
    VECTOR end;
    SQUIBRAY ray;
    SQUIBHIT hit;
    MATRIX m;

    if (!OBJ_FIELD(obj, int, 0x150))
        return;
    ad = &g_AmmoDefs[OBJ_FIELD(obj, short, 0xf4)];
    time = g_Frame - s->start;
    weapon = s->weapon;
    while (time && time >= s->speed) {
        memset(&hit, 0, sizeof(SQUIBRAY));
        IdentityMatrix(&m);
        dir = s->dir;
        RandomSpread(&rx, &ry, s->unknown14);
        RotateMatrix(&m, rx, ry, 0);
        TransformPoint(&m, &dir, &dir);
        end.x = s->from.x + dir.x * 100;
        end.y = s->from.y + dir.y * 100;
        end.z = s->from.z + dir.z * 100;
        MakeRay(&ray, &s->from, &end, 0);
        ray.from = obj;
        best = Length3(end.x - ray.start.x, end.y - ray.start.y, end.z - ray.start.z);
        kind = -1;
        if (Unknown543350(&ray.start, &ray.end, &end) != 1) {
            if (best > ray.len) {
                dh = GroundHeight(ray.end.x, ray.end.y);
                if (ray.end.z < dh) {
                    dz = ray.start.z > ray.end.z ? ray.start.z - ray.end.z : ray.end.z - ray.start.z;
                    if (dz <= 0x1999)
                        best = 100;
                    else {
                        dh = ray.start.z > dh ? ray.start.z - dh : dh - ray.start.z;
                        best = FixedMul(ray.len, FixedDiv(dh, dz));
                    }
                }
            }
            kind = 0;
        }
        if (g_b63374 && !RayWater(&ray) && ray.t < best) {
            best = ray.t;
            kind = 4;
            SQUIB_HIT(hit, ray);
        }
        if (!RayObjectsEx(g_Objects, g_NumObjects, &ray, 1) && ray.t <= best) {
            best = ray.t;
            kind = 3;
            facekind = ray.facekind;
            SQUIB_HIT(hit, ray);
        }
        if (!RayObjectsEx(g_Objects2, g_NumObjects2, &ray, 1) && ray.t < best) {
            best = ray.t;
            kind = 1;
            facekind = ray.facekind;
            SQUIB_HIT(hit, ray);
        }
        if (!RayObjectsEx(g_ObjectsB, g_NumObjectsB, &ray, 1) && ray.t < best) {
            best = ray.t;
            kind = 2;
            facekind = ray.facekind;
            SQUIB_HIT(hit, ray);
        }
        if (kind == -1)
            mat = 0;
        else {
            switch (kind) {
            case 0:
                mat = TerrainTypeAt(end.x, end.y) + 4;
                break;
            case 1:
            case 2:
                end = ray.end;
                mat = facekind + 4;
                break;
            case 3:
                end = ray.end;
                mat = facekind + 4;
                if (hit.hit)
                    RoundDamage(obj, &g_Objects[hit.index], (HITRAY2 *)&hit);
                break;
            case 4:
                end = ray.end;
                mat = 11;
                break;
            }
            if (mat) {
                e = &ad->effects[mat];
                if (e->sound) {
                    PARTICLE p;
                    memset(&p, 0, sizeof(p));
                    p.pos = end;
                    p.dir = dir;
                    p.type = 2;
                    p.particle = e->sound;
                    SpawnParticle(&p, 0);
                }
                snd = (DFINT)ad->effects[mat].particle;
                if (snd)
                    PlaySound3(snd, &end, 0);
            }
        }
        s->from.x += s->step.x;
        s->from.y += s->step.y;
        s->from.z += s->step.z;
        time -= s->speed;
        if (s->steps-- == 0) {
            target = s->target;
            FreeObject(obj);
            if (target)
                KillObjectId(target);
            else if (weapon && weapon->sound2)
                PlaySoundDelayed((void *)weapon->sound2, &s->mid, obj);
        } else {
            snd = weapon ? OBJ_FIELD(weapon->actions[2], int, 0x0c) : ad->unknown50;
            if (snd)
                PlaySoundDelayed((void *)snd, &s->mid, obj);
        }
    }
    s->start = g_Frame - time;
    if (g_Unknowna0224c && weapon && weapon->sound1) {
        SQUIBSOUND snd;
        snd.obj = obj;
        snd.sound = weapon->sound1;
        snd.pos = &s->mid;
        snd.vel = 0;
        snd.channel = 0;
        snd.count = 10;
        snd.volume = 0x10000;
        snd.unknown1c = -1;
        PlayDialog(&snd);
    }
}

// 0x440900: puts the object of an identifier (a soldier or a static
// thing) on a path, at a node (-1: the node nearest to it).
void SetObjectPath(int id, int path, int node)
{
    OBJECT *o;
    VEHAI *v;
    CAITeam *team;
    int i;
    int n;

    if (node == -1)
        n = -1;
    else
        n = node;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o->pathid == id && o->info) {
            team = FindTeam(o->group);
            if (team)
                team->Reset(o->info->brain);
            if (o->info->brain)
                o->info->brain->ClearTask();
            UnuseNode(o);
            if (o->attach) {
                EwepLeave(o, o->attached);
                OBJ_FIELD(o, int, 0xdc) = 0;
                o->weapondef = 0;
                OBJ_FIELD(o, short, 0xf4) = 0;
                OBJ_FIELD(o, int, 0x170) = 0;
            }
            o->info->mode = 1;
            o->info->path = path;
            OBJ_FIELD(o, int, 0xfc) = 0;
            if (n == -1)
                o->info->node = NearestPathNode(o, path);
            else
                o->info->node = n;
            v = VEHAI_OF(o);
            if (v) {
                v->unknown38 = o->info->mode;
                v->path = o->info->path;
                v->node = o->info->node;
            }
            return;
        }
    }
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (o->pathid == id && o->info) {
            o->info->mode = 1;
            o->info->path = path;
            if (n == -1)
                o->info->node = NearestPathNode(o, path);
            else
                o->info->node = n;
            v = VEHAI_OF(o);
            if (v) {
                v->unknown38 = o->info->mode;
                v->path = o->info->path;
                v->node = o->info->node;
            }
            return;
        }
    }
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
    ObjectAction(c, o);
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

// 0x440cf0: moves the object of an identifier to the place of a marker.
void MoveObjectToMarker(int id, int marker)
{
    OBJECT *m;
    OBJECT *o;
    int i;

    m = 0;
    for (i = 0, o = g_PathObjects; i < g_NumPathObjects; i++, o++) {
        if (o->def && o->def->kind == 0x17c8 && o->speed == marker) {
            m = o;
            break;
        }
    }
    if (m) {
        for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
            if (o->used && o->pathid == id) {
                o->place = m->place;
                OBJ_FIELD(o, PLACE, 0x54) = m->place;
                o->flags &= ~0x80000;
                if (m->flags & 0x20)
                    o->flags |= 0x20;
                PlaceObjectMatrix(o);
                FindObjectPlane(o);
                ResetObjects();
                ResetSoldier(o, 0);
                return;
            }
        }
        for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
            if (o->used && o->pathid == id) {
                o->place = m->place;
                OBJ_FIELD(o, PLACE, 0x54) = m->place;
                o->flags &= ~0x80000;
                PlaceObjectMatrix(o);
                FindObjectPlane(o);
                ResetObjects();
                return;
            }
        }
        for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
            if (o->used && o->pathid == id) {
                o->place = m->place;
                OBJ_FIELD(o, PLACE, 0x54) = m->place;
                o->flags &= ~0x80000;
                PlaceObjectMatrix(o);
                FindObjectPlane(o);
                ResetObjects();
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

    if (id == 0 || !g_IsHost)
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

// The model of an object, or of its parts (flag 4).
inline MODEL *PlaceModel(OBJECT *obj)
{
    if (obj->model)
        return obj->model;
    if ((obj->flags & 4) && obj->unknown2c)
        return (MODEL *)obj->unknown2c;
    return 0;
}

// 0x441500: the point of an object that the others aim at: 4, a random
// point of a building; 3, its position (no model); 2, the point of the
// object; 1, the aim point of its definition (a point of the model).
int GetPlace(VECTOR *out, OBJECT *obj)
{
    OBJDEF *def;
    MODEL *m;
    unsigned int r;
    char c;

    def = obj->def;
    if (def && def->category == 3) {
        r = g_Frame + obj->pathid * 36;
        if (r & 0x80) {
            out->x = obj->pos.x + (OBJ_FIELD(obj, int, 0x3c) >> 2);
            out->y = obj->pos.y + (OBJ_FIELD(obj, int, 0x40) >> 2);
            out->z = obj->pos.z + (OBJ_FIELD(obj, int, 0x44) >> 1);
        } else {
            out->x = obj->pos.x + (OBJ_FIELD(obj, int, 0x3c) >> 1);
            out->y = obj->pos.y + (OBJ_FIELD(obj, int, 0x40) >> 1);
            out->z = obj->pos.z + OBJ_FIELD(obj, int, 0x44);
        }
        r &= 0x60;
        out->x += (r - 0x40) * 64;
        out->y += (r - 0x20) * 64;
        return 4;
    }
    m = PlaceModel(obj);
    if (!m) {
        out->x = obj->pos.x;
        out->y = obj->pos.y;
        out->z = obj->pos.z;
        return 3;
    }
    if (!(obj->flags & 0x80000)) {
        if (obj->unknown12c)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->unknown12c);
        else if (def && def->unknown184)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, def->unknown184);
        else
            PlaceMatrix(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place);
    }
    if (obj->def && (c = OBJ_FIELD(obj->def, char, 0x4f4)) != 0) {
        TransformPoint(&OBJ_FIELD(obj, MATRIX, 0x88), (VECTOR *)&m->points[c - 1], out);
        return 1;
    }
    TransformPoint(&OBJ_FIELD(obj, MATRIX, 0x88), &OBJ_FIELD(obj, VECTOR, 0x268), out);
    return 2;
}

// 0x4416a0: near: the same code with other scratch registers (the matrix
// calls, the point of the model). The point of an object that sees: 1, a point of a building or
// the eye point of its definition (a point of the model); 2, 0.75 above its
// position; 3, its position.
int GetEyePlace(VECTOR *out, OBJECT *obj)
{
    char c;
    MODEL *m;

    if (obj->def) {
        if (obj->def->category == 3) {
            out->x = obj->pos.x + (OBJ_FIELD(obj, int, 0x3c) >> 2);
            out->y = obj->pos.y + (OBJ_FIELD(obj, int, 0x40) >> 2);
            out->z = obj->pos.z + (OBJ_FIELD(obj, int, 0x44) >> 1);
            return 1;
        }
        m = PlaceModel(obj);
        if (m) {
            if (!(obj->flags & 0x80000)) {
                if (obj->unknown12c)
                    PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->unknown12c);
                else if (obj->def->unknown184)
                    PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->def->unknown184);
                else
                    PlaceMatrix(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place);
            }
            if (obj->def && (c = OBJ_FIELD(obj->def, char, 0x4f5)) != 0) {
                TransformPoint(&OBJ_FIELD(obj, MATRIX, 0x88), (VECTOR *)&m->points[c - 1], out);
                return 1;
            }
            *out = obj->pos;
            out->z += 0xc000;
            return 2;
        }
    }
    *out = obj->pos;
    return 3;
}

// 0x4418b0: frees an object: its animation, model, effects, shadow, light,
// vehicle data and brain; the others forget it; then it is cleared.
void FreeObject(OBJECT *obj)
{
    OBJECT *veh;

    if (!obj)
        return;
    if (OBJ_FIELD(obj, int, 0x27c))
        FreeAnimObj(obj);
    if (OBJ_FIELD(obj, short, 0x15c))
        FreeModelInst(obj);
    if (g_bf01bc == obj)
        g_bf01bc = 0;
    if (obj->def && obj->def->category == 3) {
        if (!g_9f3710)
            DropObject(obj);
        if (g_GameState != 4 && !g_7fab10)
            SendControl(obj, obj->attached, 2);
    }
    RemoveObjectScars(obj);
    if (obj->effect)
        FreeObjectEffect(obj);
    RemoveShadow(obj);
    if (OBJ_FIELD(obj, unsigned short, 0x158))
        RemoveLight(OBJ_FIELD(obj, unsigned short, 0x158));
    ForgetVehObject(obj);
    if (VEHAI_OF(obj)) {
        memset(VEHAI_OF(obj), 0, 800);
        VEHAI_OF(obj) = 0;
    }
    if (obj->flags & 1)
        ClearMark(obj);
    if (obj->info && obj->info->brain)
#ifdef DFSRC_NOASM
        ;
#else
        __asm nop;                              // a breakpoint of the debug build
#endif
    RemoveBrain(obj);
    if (obj->info)
        memset(obj->info, 0, sizeof(OBJINFO));
    if (OBJ_FIELD(obj, char, 0x285) && !(obj->def->flags & 0x20))
        ClearMineField(obj);
    if (obj->unknown134 && obj->def && (obj->def->flags & 0x20))
        LeaveControl((OBJECT *)obj->unknown134, obj, 2);
    veh = obj->attached;
    if (veh && veh->def && (veh->def->flags & 0x20))
        LeaveControl(obj, veh, 2);
    if (OBJ_FIELD(obj, char, 0x267))
        OBJ_FIELD(obj, char, 0x267) = 0;
    memset(obj, 0, sizeof(OBJECT));
    OBJ_FIELD(obj, char, 0x124) = (char)0xff;
    OBJ_FIELD(obj, int, 0x298) = ObjectNumber(obj);
    ClearDialogSound((DFINT)obj);
    if (g_PlayerState.unknown184 == obj)
        g_PlayerState.unknown184 = 0;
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
        if (!g_Multiplayer && obj == g_PlayerState.player) {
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
DFINT GetMark(int n)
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

// 0x441800: the point of an object where its attachment is (OBJECT+0x268)
// in the world. Returns 2 when the object has no model (its position).
// The test of the inlined PlaceModel gives retail's "je; jne".
int AttachPoint(VECTOR *out, OBJECT *obj)
{
    MATRIX m;

    if (!PlaceModel(obj)) {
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

// 0x441c60: finds the marks of the map (the vehicles and the things with
// the flag 0x40000) and the rectangle around them. The object is
// `&g_Objects2[i]` in the loop: this gives retail's pointer to OBJECT+0x08.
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
    for (i = 0; i < g_NumObjects2; i++) {
        o = &g_Objects2[i];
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
    for (i = 0; i < g_NumObjectsB; i++) {
        o = &g_ObjectsB[i];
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
// Tried in the m7 round, without result: a switch, else if, a dead use of
// save in the branch of event 0, a local copy of save.
int SaveObjectLinks(OBJECT *obj, char *save, int event)
{
    if (event == 0) {
        if (obj->info == 0 && (obj->def->flags & 0x100000))
            NewObjInfo(obj);
        OBJ_FIELD(obj, int, 0x1ac) = ObjectByNumber(OBJ_FIELD(obj, int, 0x1ac));
        OBJ_FIELD(obj, int, 0x1dc) = ObjectByNumber(OBJ_FIELD(obj, int, 0x1dc));
        OBJ_FIELD(obj, int, 0x1e0) = ObjectByNumber(OBJ_FIELD(obj, int, 0x1e0));
        OBJ_FIELD(obj, int, 0x1e4) = ObjectByNumber(OBJ_FIELD(obj, int, 0x1e4));
        OBJ_FIELD(obj, int, 0x1ec) = ObjectByNumber(OBJ_FIELD(obj, int, 0x1ec));
        return 0;
    }
    if (event == 1) {
        OBJ_FIELD(save, int, 0x53c) = ObjectNumber(OBJ_FIELD(obj, OBJECT *, 0x1ac));
        OBJ_FIELD(save, int, 0x56c) = ObjectNumber(OBJ_FIELD(obj, OBJECT *, 0x1dc));
        OBJ_FIELD(save, int, 0x570) = ObjectNumber(OBJ_FIELD(obj, OBJECT *, 0x1e0));
        OBJ_FIELD(save, int, 0x574) = ObjectNumber(OBJ_FIELD(obj, OBJECT *, 0x1e4));
        OBJ_FIELD(save, int, 0x57c) = ObjectNumber(OBJ_FIELD(obj, OBJECT *, 0x1ec));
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

// 0x441ec0: clears the links of obj and gives it an OBJINFO if its
// definition asks for one. The loop that clears the links (VC6 makes a
// `rep stos` of it) gives retail's order of the set-up; a memset does not.
int LoadObjectInfo(OBJECT *obj, char *save, int event)
{
    if (event == 0) {
        LINKS *l = (LINKS *)&obj->damage[0x1e0 - 0x1d4];
        for (int i = 0; i < 9; i++)
            l->unknown[i] = 0;
        if (obj->info == 0 && (obj->def->flags & 0x100000))
            NewObjInfo(obj);
    }
    return 0;
}

// near: retail keeps save in ebx and obj in esi from the entry (it saves
// ebx, esi and edi in the prologue, before the jump of the event test);
// ours loads obj and save again in each branch (esi and ecx, then edx and
// esi) and saves the registers after the test. Tried (wave 5, no change):
// `return 0` at the end of the event 0 branch and a separate `if (event ==
// 1)`, local copies of obj and save with initialisers (VC6 removes them);
// a switch (worse: sub, dec). This is the open class of docs/DFBHD.md
// (SetGameMenu, FreeParticles).
// 0x441f00: the save (event 1) and the load (event 0) of a soldier that can
// use a weapon of a vehicle: its weapon, and the vehicle and the weapon that
// it uses.
int SaveGunner(OBJECT *obj, char *save, int event)
{
    WEAPONDEF *wd;
    OBJECT *veh;
    int i;
    int n;

    if (event == 0) {
        if (OBJ_FIELD(obj->def, char, 0x4f9)) {
            i = FindWeaponIndex(&OBJ_FIELD(obj->def, char, 0x4f9));
            wd = WeaponDef(i);
            obj->weapondef = i;
            OBJ_FIELD(obj, short, 0xf4) = wd->item;
            OBJ_FIELD(obj, WEAPONDEF *, 0x1dc) = wd;
            OBJ_FIELD(obj, char, 0x1b0) = (char)0xff;
            OBJ_FIELD(obj, int, 0x1b4) = wd->unknown34;
            obj->unknown190 = wd->unknown10;
            OBJ_FIELD(obj, int, 0x1c8) = 0;
        }
        OBJ_FIELD(obj, int, 0x20c) = 0;
        veh = (OBJECT *)obj->unknown134;
        if (veh) {
            if (veh == g_PlayerState.player) {
                n = OBJ_FIELD(save, int, 0x524);
                EwepEnter(veh, obj, OBJ_FIELD(obj, unsigned char, 0x212), 1);
                obj->turning = (DFINT)&g_PlayerState.weapons[n];
                return 0;
            }
            EwepEnter(veh, obj, OBJ_FIELD(obj, unsigned char, 0x212), 1);
            OBJ_FIELD(obj->unknown134, WEAPON *, 0xdc) = VehicleWeapon(obj);
            return 0;
        }
    } else if (event == 1) {
        if (obj->turning) {
            wd = ((WEAPON *)obj->turning)->def;
            if (wd)
                OBJ_FIELD(save, int, 0x524) = *(int *)wd * 25 + ((int *)wd)[1];
            else
                OBJ_FIELD(save, int, 0x524) = g_PlayerState.unknown14c;
        }
        if (obj->unknown134) {
            OBJ_FIELD(save, int, 0x570) = ObjectNumber((OBJECT *)obj->unknown1e0);
            return 0;
        }
        OBJ_FIELD(save, int, 0x570) = 0;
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
            p.unknown08 = (DFINT)&obj->doormask;
            p.pos = obj->pos;
            p.weapon = (struct WEAPON *)obj;
            p.keep = (DFINT)EffectObjectFn;
            SpawnParticle(&p, 0);
        }
    } else if (event == 1 && obj->effect) {
        OBJ_FIELD(save, int, 0x50c) = 1;
    }
    return 0;
}
