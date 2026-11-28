// aitask.cpp -- the tasks of the soldiers' brains: guard, guard a teammate,
// go to, follow, overwatch, throw a grenade; and the tasks of the teams:
// follow the leader, attack a room, attack the rooms by themselves. Each
// task saves itself to, and loads itself from, a record of the save game.
// Reconstructed for dfsrc from dfbhd.exe (0x409e00..0x40d740); the sixth
// object of the link.

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "ainode.h"
#include "ai.h"

// The path of each object (0x20 bytes, 0x6819a8; aipath.cpp).
struct OBJPATH {
    ARRAY<unsigned short> nodes;                // +0x00
    int valid;                                  // +0x0c
    char unknown10[0x10];
};

extern OBJPATH g_ObjPaths[];                                 // 0x6819a8
extern OBJECT *g_Objects;                                    // 0x715900
extern unsigned int g_GameTime;                              // 0x9f374c

#define OBJINDEX(o) (((unsigned int)(o) - (unsigned int)g_Objects) / sizeof(OBJECT))

extern "C" {
void MoveToPos(OBJECT *obj, VECTOR *pos);                    // 0x475a30
void MoveState(OBJECT *obj, int *state);                     // 0x475f60
int FindPath(OBJECT *obj, VECTOR *pos, int a, int b, unsigned short node); // 0x476d00
void DrawLine(VECTOR *from, VECTOR *to, int color, int a);   // 0x501a60
void DrawCircle(VECTOR *pos, int radius, int color, int a);  // 0x501c80
}

// The saved fields of the tasks (TASKSAVE).
struct GUARDSAVE {
    unsigned char type;
    char unknown01[0x0b];
    GUARDDATA data;                             // +0x0c
    int unknown48;                              // +0x48
};

struct GUARDTEAMMATESAVE {
    unsigned char type;
    char unknown01[0x0b];
    VECTOR pos;                                 // +0x0c
    int state;                                  // +0x18
    int radius;                                 // +0x1c
    int arrived;                                // +0x20
    unsigned int time;                          // +0x24
};

struct GOTOSAVE {
    unsigned char type;
    char unknown01[0x0b];
    VECTOR pos;                                 // +0x0c
    int state;                                  // +0x18
    int radius;                                 // +0x1c
};

struct FOLLOWSAVE {
    unsigned char type;
    char unknown01[0x0b];
    int target;                                 // +0x0c, the id of the object
    int dist;                                   // +0x10
    int target2;                                // +0x14
};

// 0x409e00
_AITask::_AITask(CAIBrain *b)
    : brain(b), team(b->team)
{
}

// 0x409e20
const char *_AITask::GetName()
{
    return "_AITask";
}

// 0x409e60 (0x409e30 is the deleting destructor)
_AITask::~_AITask()
{
    if (brain->task == this)
        brain->ClearTask();
}

// 0x409e80
// near: retail loads the vtable into eax for the first five GetName calls
// and edx for the call of Save; ours alternates eax and edx.
void _AITask::Save(TASKSAVE *s)
{
    memset(s, 0, sizeof(TASKSAVE));
    if (_stricmp(GetName(), "_AITaskGuard") && _stricmp(GetName(), "_AITaskGuardTeammate")
        && _stricmp(GetName(), "_AITaskGoTo") && _stricmp(GetName(), "_AITaskFollow")
        && _stricmp(GetName(), "_AITaskOverwatch") && _stricmp(GetName(), "_AITaskThrowGrenade"))
        return;
    Save(s);
}

// 0x409f40
void _AITask::Load(TASKSAVE *s, CAIBrain *b, CAITeam *t)
{
}

// near: retail has a second xor eax,eax (the two returns are not merged).
// 0x409f50: moves to the first guard node (kind 7) of the team of the
// node that the soldier is at.
int _AITaskGuard::Update()
{
    OBJECT *obj = brain->obj;
    unsigned short node;
    TEAMNODES *nodes;

    brain->SetState(1);
    node = obj->info->ainode;
    if (node != 0xffff && node < g_AINodes.count) {
        nodes = GetTeamNodes(g_AINodes.data[node].team);
        if (nodes && nodes->d.count > 0) {
            SortNodes(&obj->pos, nodes->d.data, nodes->d.count);
            MoveToPos(obj, (VECTOR *)&g_AINodes.data[nodes->d.data[0]]);
            obj->flags |= 0x100000;
            return 0;
        }
    }
    obj->flags &= ~0x100000;
    return 0;
}

// 0x40a000
void _AITaskGuard::Save(TASKSAVE *s)
{
    GUARDSAVE *g = (GUARDSAVE *)s;

    memset(s, 0, sizeof(TASKSAVE));
    g->type = 0x80;
    g->data = data;
    g->unknown48 = unknown48;
}

// 0x40a040
void _AITaskGuard::Load(TASKSAVE *s, CAIBrain *b, CAITeam *t)
{
    GUARDSAVE *g = (GUARDSAVE *)s;

    team = t;
    brain = b;
    data = g->data;
    unknown48 = g->unknown48;
}

// 0x40a070
_AITaskGuardTeammate::_AITaskGuardTeammate(CAIBrain *b, VECTOR *p)
    : _AITask(b)
{
    OBJECT *leader = team->Leader()->obj;
    unsigned short node;

    pos = *p;
    node = FindNearestNode(p, 0x80000, 0);
    if (node != 0xffff && node < g_AINodes.count)
        radius = g_AINodes.data[node].radius << 12;
    else
        radius = 0x18000;
    state = 0x24;
    arrived = 0;
    g_ObjPaths[OBJINDEX(b->obj)].valid = 0;
    if (leader->flags & 1)
        TeamEvent(team, b, 6, 0, 0);
}

// 0x40a160
const char *_AITaskGuardTeammate::GetName()
{
    return "_AITaskGuardTeammate";
}

// 0x40a170: goes to the position and stays there for 0x3a2 ticks.
int _AITaskGuardTeammate::Update()
{
    OBJECT *obj = brain->obj;
    int dist;
    int st;

    dist = DIST(obj->pos.x - pos.x, obj->pos.y - pos.y, obj->pos.z - pos.z);
    st = state;
    if (dist > radius && !arrived) {
        if (!g_ObjPaths[OBJINDEX(brain->obj)].valid
            && !FindPath(brain->obj, &pos, 0, 0, 0xffff))
            return 2;
        MoveState(brain->obj, &st);
        brain->SetState(st);
        return 0;
    }
    if (arrived) {
        brain->SetState(1);
        if (time <= g_GameTime)
            return 1;
    } else {
        arrived = 1;
        brain->SetState(1);
        time = g_GameTime + 0x3a2;
    }
    return 0;
}

// 0x40a290
void _AITaskGuardTeammate::Save(TASKSAVE *s)
{
    GUARDTEAMMATESAVE *g = (GUARDTEAMMATESAVE *)s;

    memset(s, 0, sizeof(TASKSAVE));
    g->type = 0x81;
    g->pos = pos;
    g->state = state;
    g->radius = radius;
    g->arrived = arrived;
    g->time = time;
}

// 0x40a2e0
void _AITaskGuardTeammate::Load(TASKSAVE *s, CAIBrain *b, CAITeam *t)
{
    GUARDTEAMMATESAVE *g = (GUARDTEAMMATESAVE *)s;

    team = t;
    brain = b;
    pos = g->pos;
    state = g->state;
    radius = g->radius;
    arrived = g->arrived;
    time = g->time;
}

// 0x40a330
const char *_AITaskGoTo::GetName()
{
    return "_AITaskGoTo";
}

// 0x40a340
int _AITaskGoTo::Update()
{
    OBJECT *obj;
    int st = state;

    if (team->Unknown24() || (brain->unknown14 > 1 && team->Unknown28())) {
        brain->SetState(1);
        return 3;
    }
    obj = brain->obj;
    if (DIST(obj->pos.x - pos.x, obj->pos.y - pos.y, obj->pos.z - pos.z) <= radius)
        return 1;
    if (!g_ObjPaths[OBJINDEX(obj)].valid && !FindPath(obj, &pos, 0, 0, 0xffff))
        return 2;
    MoveState(brain->obj, &st);
    brain->SetState(st);
    return 0;
}

// 0x40a460
void _AITaskGoTo::Draw()
{
    DrawLine(&brain->obj->pos, &pos, 0xffffff, 0);
}

// 0x40a480
void _AITaskGoTo::Save(TASKSAVE *s)
{
    GOTOSAVE *g = (GOTOSAVE *)s;

    memset(s, 0, sizeof(TASKSAVE));
    g->type = 0x82;
    g->pos = pos;
    g->state = state;
    g->radius = radius;
}

// 0x40a4c0
void _AITaskGoTo::Load(TASKSAVE *s, CAIBrain *b, CAITeam *t)
{
    GOTOSAVE *g = (GOTOSAVE *)s;

    team = t;
    brain = b;
    pos = g->pos;
    state = g->state;
    radius = g->radius;
}

// near: the registers of the first MoveState call and the load order of
// target and st after it.
// 0x40a500: follows the target, and the second target when the first is
// near.
int _AITaskFollow::Update()
{
    unsigned short node = 0xffff;
    int st;
    int saved;
    VECTOR p;
    int near1, near2;
    int n;

    if (team->Unknown24() || (brain->unknown14 > 1 && team->Unknown28())) {
        brain->SetState(1);
        return 3;
    }
    if (target->info)
        node = target->info->ainode;
    st = brain->state;
    if (!FindPath(brain->obj, &target->pos, 0, 0, node))
        node = 0xffff;
    MoveState(brain->obj, &st);
    saved = st;
    if (target) {
        n = brain->unknown14;
        switch (team->unknown1c) {
        case 3:
            p = target->pos;
            break;
        case 4:
            p = target->pos;
            break;
        case 5:
            p = target->pos;
            break;
        case 6:
            p = target->pos;
            break;
        default:
            p = target->pos;
            break;
        }
        if (node == 0xffff || node >= g_AINodes.count)
            MoveToPos(brain->obj, &p);
        near1 = 0;
        near2 = 0;
        if (Near(&p, dist * n, &st) == 1) {
            near1 = 1;
            if (!target2) {
                near2 = 1;
            } else if (n > 0) {
                switch (team->unknown1c) {
                case 3:
                    p = target2->pos;
                    break;
                case 4:
                    p = target2->pos;
                    break;
                case 5:
                    p = target2->pos;
                    break;
                case 6:
                    p = target2->pos;
                    break;
                default:
                    p = target2->pos;
                    break;
                }
                // RETAIL BUG: the test is for node 0, not for no node.
                if (node == 0)
                    MoveToPos(brain->obj, &p);
                st = saved;
                if (Near(&p, dist, &st))
                    near2 = 1;
            }
        } else if (target2 && n > 0) {
            Near(&target2->pos, dist, &st);
        }
    }
    brain->SetState(st);
    if (st == 1) {
        if (near1 && near2) {
            brain->obj->flags &= ~0x100000;
            return 0;
        }
        brain->obj->flags |= 0x100000;
    }
    return 0;
}

// 0x40a760: 1 when the soldier is within dist of pos (it then stops);
// further than 2 * dist it runs (flag 0x200000).
int _AITaskFollow::Near(VECTOR *pos, int dist, int *st)
{
    OBJECT *obj = brain->obj;
    int d = DIST(obj->pos.x - pos->x, obj->pos.y - pos->y, obj->pos.z - pos->z);

    if (d < dist + 0x10000) {
        brain->obj->flags &= ~0x200000;
        if (d < dist) {
            *st = 1;
            return 1;
        }
        if (*st != 1) {
            *st = 0x2c;
            return 0;
        }
    } else if (d > dist * 2) {
        brain->obj->flags |= 0x200000;
    }
    return 0;
}

// 0x40a810
void _AITaskFollow::Draw()
{
    DrawLine(&brain->obj->pos, &target->pos, 0xff00, 0);
    if (target2)
        DrawLine(&brain->obj->pos, &target2->pos, 0xffff, 0);
}

// 0x40a860
void _AITaskFollow::Save(TASKSAVE *s)
{
    FOLLOWSAVE *f = (FOLLOWSAVE *)s;

    memset(s, 0, sizeof(TASKSAVE));
    f->type = 0x83;
    if (target)
        f->target = target->pathid;
    if (target2)
        f->target2 = target2->pathid;
    f->dist = dist;
}

// 0x40a8b0
void _AITaskFollow::Load(TASKSAVE *s, CAIBrain *b, CAITeam *t)
{
    FOLLOWSAVE *f = (FOLLOWSAVE *)s;
    OBJECT *obj;

    team = t;
    brain = b;
    if (f->target) {
        obj = FindObjectById(f->target);
        if (obj)
            target = obj;
    }
    if (f->target2) {
        obj = FindObjectById(f->target2);
        if (obj)
            target2 = obj;
    }
    dist = f->dist;
}

// 0x40a920
int _AITaskOverwatch::Update()
{
    brain->SetState(1);
    return 0;
}

// 0x40a940
void _AITaskOverwatch::Save(TASKSAVE *s)
{
    memset(s, 0, sizeof(TASKSAVE));
    s->type = 0x84;
}

// 0x40a960
void _AITaskOverwatch::Load(TASKSAVE *s, CAIBrain *b, CAITeam *t)
{
    team = t;
    brain = b;
}

// 0x40af70 (one copy of the identical Draw of four tasks)
void _AITaskThrowGrenade::Draw()
{
    DrawCircle(&brain->obj->pos, 0x30000, 0xff0000, 0);
}

void _AITaskGuard::Draw()
{
    DrawCircle(&brain->obj->pos, 0x30000, 0xff0000, 0);
}

void _AITaskGuardTeammate::Draw()
{
    DrawCircle(&brain->obj->pos, 0x30000, 0xff0000, 0);
}

void _AITaskOverwatch::Draw()
{
    DrawCircle(&brain->obj->pos, 0x30000, 0xff0000, 0);
}
