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
#include "aipath.h"
#include "player.h"

#define RAD2ANGLE 683565275.57643158                // 0x611420, 2^31/pi

extern int g_Frame;                                          // 0x9f374c

extern "C" {
void FaceTo(OBJECT *obj, VECTOR *pos);                    // 0x475a30
void MoveState(OBJECT *obj, int *state);                     // 0x475f60
int Visible(OBJECT *obj, int a, AINODE *node, VECTOR *pos, int b); // 0x4c3e30
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
void SetSoldierGoal(OBJECT *obj, VECTOR *pos);                       // 0x484f90
extern "C++" int FindPath(OBJECT *obj, VECTOR *pos, int a, int b, unsigned short node); // 0x476d00
void DrawHudArrow(VECTOR *from, VECTOR *to, int color, int a);   // 0x501a60
void DrawHudCircle(VECTOR *pos, int radius, int color, int a);  // 0x501c80
void UpdateTeam(CAITeam *team);                              // 0x40d2f0
int FindObjDef(int id);                                      // 0x466cc0
void DrawObject(OBJECT *obj, int a, int b);                  // 0x521d80
void FlushObjects(void);                                     // 0x4f9e40
int RoomPending(void);
void ClearPendingRoom(void);
void ShowPendingRoom(void);
_AITeamTask *CreateTeamTask(TEAMTASKSAVE *s, CAITeam *t);
}

// The object definitions (0x7b8 bytes each).
struct OBJDEFREC {
    OBJDEF def;
#if defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ != 4
    char unknown798[0x7b8 - 0x798];     // (retail's 0x20 after an OBJDEF of 0x798)
#else
    char unknown798[0x7b8 - sizeof(OBJDEF)];
#endif
};

extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8

_AITeamTask *ChooseTeamTask(CAITeam *team, _AITeamTask *task);
_AITeamTask *NewAutoAttackRoom(CAITeam *team);
_AITeamTask *NewFollowLeader(CAITeam *team);
_AITeamTask *NewAttackRoom(CAITeam *team);
float AttackRoomPriority(CAITeam *team, bool force);

// The variables of the AI nodes (ainode.cpp), one for each team.
extern struct NODEVAR {
    int value;                                  // bit 0: the room is to be attacked
    int unknown[2];
} g_NodeVars[256];                                           // 0x6800b8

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
// One if for each name, each with its own call of Save: VC6 merges the
// calls; one condition with || gives other registers.
void _AITask::Save(TASKSAVE *s)
{
    memset(s, 0, sizeof(TASKSAVE));
    if (!_stricmp(GetName(), "_AITaskGuard")) {
        Save(s);
        return;
    }
    if (!_stricmp(GetName(), "_AITaskGuardTeammate")) {
        Save(s);
        return;
    }
    if (!_stricmp(GetName(), "_AITaskGoTo")) {
        Save(s);
        return;
    }
    if (!_stricmp(GetName(), "_AITaskFollow")) {
        Save(s);
        return;
    }
    if (!_stricmp(GetName(), "_AITaskOverwatch")) {
        Save(s);
        return;
    }
    if (!_stricmp(GetName(), "_AITaskThrowGrenade")) {
        Save(s);
        return;
    }
}

// 0x409f40
void _AITask::Load(TASKSAVE *s, CAIBrain *b, CAITeam *t)
{
}

// 0x409f50: moves to the first guard node (kind 7) of the team of the
// node that the soldier is at. (The node is read zero-extended into an
// int and used as an unsigned short.)
int _AITaskGuard::Update()
{
    OBJECT *obj = brain->obj;
    unsigned int node;
    TEAMNODES *nodes;

    brain->SetState(1);
    node = obj->info->ainode;
    if ((unsigned short)node != 0xffff && (unsigned short)node < g_AINodes.count) {
        nodes = GetTeamNodes(g_AINodes.data[(unsigned short)node].team);
        if (nodes && nodes->d.count > 0) {
            SortNodes(&obj->pos, nodes->d.data, nodes->d.count);
            FaceTo(obj, (VECTOR *)&g_AINodes.data[nodes->d.data[0]]);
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
        if (time <= (unsigned int)g_Frame)
            return 1;
    } else {
        arrived = 1;
        brain->SetState(1);
        time = g_Frame + 0x3a2;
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
    DrawHudArrow(&brain->obj->pos, &pos, 0xffffff, 0);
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
// target and st after it; retail also has `je` (not `jmp`) after near2 = 1.
// Tried: saved = st in the if, in a comma expression, after n; the test
// of target2 again (`if (target2 && n > 0)`: VC6 then keeps node in
// memory).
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
            FaceTo(brain->obj, &p);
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
#ifdef DFSRC_MODERN
                if (node == 0xffff || node >= g_AINodes.count)  // as the first test
#else
                if (node == 0)
#endif
                    FaceTo(brain->obj, &p);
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
    DrawHudArrow(&brain->obj->pos, &target->pos, 0xff00, 0);
    if (target2)
        DrawHudArrow(&brain->obj->pos, &target2->pos, 0xffff, 0);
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

// near: the loops end with a jump back to their test, as in aipath.cpp
// (docs/DFBHD.md, the 8799 objects); retail also puts the return 2 at
// the end of the function.
// 0x40a980: goes to the place nearest to the soldier from which it can
// throw at the best of the points, then turns to the point and throws.
// With unknown38 set, the points within 5.0 are thrown at from where the
// soldier is.
int _AITaskThrowGrenade::Update()
{
    int st = brain->state;
    OBJECT *obj;
    int index;
    int ok;
    int bestdist;
    int best;
    int i;
    int d;
    int distant;
    VECTOR v;
    int k;
    unsigned short prev;
    int found;
    VECTOR a;
    VECTOR m;
    VECTOR *p;
    int a1, a2;
    int sn, cs;
    int left;
    VECTOR dir;
    int x, y;

    if (!unknown30) {
        if (brain->obj) {
            if (brain->obj->unknown164 == 0x68 || brain->obj->unknown164 == 0x69
                || brain->obj->unknown164 == 0x6a || brain->obj->unknown164 == 0x6b)
                return 0;
            brain->SetState(1);
            brain->ClearTask();
        }
        return 1;
    }
    obj = brain->obj;
    if (!obj)
        return 2;
    index = OBJINDEX(obj);
    if (unknown34 || !g_ObjPaths[index].valid) {
        pos = *(VEC3 *)&obj->pos;
        ok = 1;
        bestdist = 0x7fffffff;
        best = 0;
        for (i = 0; i < numpoints; i++) {
            d = DIST(obj->pos.x - points[i].x, obj->pos.y - points[i].y, obj->pos.z - points[i].z);
            if (!unknown38 || d > 0x50000) {
                distant = 1;
                ok = 0;
            } else
                distant = 0;
            v = obj->pos;
            if (distant) {
                FindNodePath(obj, obj->info->ainode, FindNearestNode((VECTOR *)&points[i], 0x80000, 0));
                v = obj->pos;
                if (g_ObjPaths[index].nodes.count > 1) {
                    prev = g_ObjPaths[index].nodes.data[g_ObjPaths[index].nodes.count - 1];
                    k = g_ObjPaths[index].nodes.count - 1;
                    found = 0;
                    while (k > 0) {
                        if (Visible(obj, 0, &g_AINodes.data[g_ObjPaths[index].nodes.data[k]],
                                       (VECTOR *)&points[i], 0)) {
                            v = *(VECTOR *)&g_AINodes.data[g_ObjPaths[index].nodes.data[k]];
                            a = *(VECTOR *)&g_AINodes.data[prev];
                            while (DIST(v.x - a.x, v.y - a.y, v.z - a.z) > 0x4000) {
                                m.x = (a.x + v.x) >> 1;
                                m.y = (a.y + v.y) >> 1;
                                m.z = (a.z + v.z) >> 1;
                                if (Visible(obj, 0, (AINODE *)&m, (VECTOR *)&points[i], 0))
                                    v = m;
                                else
                                    a = m;
                            }
                            found = 1;
                        }
                        prev = g_ObjPaths[index].nodes.data[k];
                        k--;
                        if (found)
                            break;
                    }
                }
            }
            d = DIST(v.x - obj->pos.x, v.y - obj->pos.y, v.z - obj->pos.z);
            if (d < bestdist) {
                pos = *(VEC3 *)&v;
                bestdist = d;
                best = i;
            }
        }
        if (unknown38 && ok)
            unknown30 = 0;
        else
            unknown3c = best;
        if (unknown34) {
            FindPath(obj, (VECTOR *)&points[unknown3c], 0, 0, 0xffff);
            MoveState(obj, &st);
            brain->SetState(0x2c);
            obj->speed = 0x2c;
        }
        unknown34 = 0;
    }
    if (DIST(obj->pos.x - pos.x, obj->pos.y - pos.y, obj->pos.z - pos.z) > 0x20000) {
        if (!g_ObjPaths[OBJINDEX(brain->obj)].valid)
            FindPath(brain->obj, (VECTOR *)&points[unknown3c], 0, 0, 0xffff);
        MoveState(brain->obj, &st);
        brain->SetState(st);
        return 0;
    }
    p = (VECTOR *)&points[unknown3c];
    a1 = (int)(atan2((double)(p->y - obj->pos.y), (double)(p->x - obj->pos.x)) * RAD2ANGLE);
    a2 = (int)(atan2((double)(p->y - start.y), (double)(p->x - start.x)) * RAD2ANGLE);
    if (a1 < a2) {
        SinCos2(a1 + 0x40000000, &sn, &cs);
        left = 1;
    } else {
        SinCos2(a1 - 0x40000000, &sn, &cs);
        left = 0;
    }
    // The side of the throw; the result is not used.
    dir.x = 0x10000;
    dir.y = 0;
    dir.z = 0;
    x = FixedMul22(dir.x, cs) + FixedMul22(dir.y, sn);
    y = FixedMul22(-dir.x, sn) + FixedMul22(dir.y, cs);
    dir.x = x;
    dir.y = y;
    obj->pos = *(VECTOR *)&pos;
    SetSoldierGoal(obj, (VECTOR *)&points[unknown3c]);
    switch (unknown0c) {
    case 0:
        brain->SetState(left ? 0x68 : 0x69);
        break;
    case 1:
        brain->SetState(left ? 0x6a : 0x6b);
        break;
    }
    unknown30 = 0;
    unknown34 = 0;
    return 0;
}

// 0x40af70 (one copy of the identical Draw of four tasks)
void _AITaskThrowGrenade::Draw()
{
    DrawHudCircle(&brain->obj->pos, 0x30000, 0xff0000, 0);
}

void _AITaskGuard::Draw()
{
    DrawHudCircle(&brain->obj->pos, 0x30000, 0xff0000, 0);
}

void _AITaskGuardTeammate::Draw()
{
    DrawHudCircle(&brain->obj->pos, 0x30000, 0xff0000, 0);
}

void _AITaskOverwatch::Draw()
{
    DrawHudCircle(&brain->obj->pos, 0x30000, 0xff0000, 0);
}

struct GRENADESAVE {
    unsigned char type;
    char unknown01[0x0b];
    int unknown0c;                              // +0x0c
    VEC3 points[10];                            // +0x10
    VEC3 pos;                                   // +0x88
    VEC3 start;                                 // +0x94
    int numpoints;                              // +0xa0
    int unknown30;                              // +0xa4
    int unknown34;                              // +0xa8
    int unknown38;                              // +0xac
    int unknown3c;                              // +0xb0
};

// 0x40af90
void _AITaskThrowGrenade::Save(TASKSAVE *s)
{
    GRENADESAVE *g = (GRENADESAVE *)s;

    memset(s, 0, sizeof(TASKSAVE));
    g->type = 0x85;
    g->unknown0c = unknown0c;
    memcpy(g->points, points, numpoints * sizeof(VEC3));
    g->pos = pos;
    g->start = start;
    g->numpoints = numpoints;
    g->unknown30 = unknown30;
    g->unknown34 = unknown34;
    g->unknown38 = unknown38;
    g->unknown3c = unknown3c;
}

// 0x40b040
void _AITaskThrowGrenade::Load(TASKSAVE *s, CAIBrain *b, CAITeam *t)
{
    GRENADESAVE *g = (GRENADESAVE *)s;

    team = t;
    brain = b;
    unknown0c = g->unknown0c;
    numpoints = g->numpoints;
    points = new VEC3[numpoints];
    memcpy(points, g->points, numpoints * sizeof(VEC3));
    pos = g->pos;
    start = g->start;
    unknown30 = g->unknown30;
    unknown34 = g->unknown34;
    unknown38 = g->unknown38;
    unknown3c = g->unknown3c;
}

// 0x40b100
const char *_AITeamTask::GetName()
{
    return "_AITeamTask";
}

// 0x40b810 (0x40b110 is the deleting destructor)
_AITeamTask::~_AITeamTask()
{
    if (team->task == this)
        team->ClearTask();
}

// 0x40b140: the task that the team should do now: the current one, follow
// the leader, or attack a room.
_AITeamTask *ChooseTeamTask(CAITeam *team, _AITeamTask *task)
{
    _AITeamTask *t = task;
    int change = 0;
    float pri;

    UpdateTeam(team);
    if (t && (pri = t->Priority()) >= 1.0f)
        goto done;
    if (!t) {
        pri = 0.1f;
        change = 1;
    } else if (0.1f > pri) {
        pri = 0.1f;
        change = 1;
    } else if (pri >= 1.0f)
        goto done;
    if (AttackRoomPriority(team, 0) > pri)
        change = 2;
    else if (!change)
        goto done;
    if (t)
        delete t;
    switch (change) {
    case 2:
        t = NewAttackRoom(team);
        break;
    case 1:
        t = NewFollowLeader(team);
        break;
    }
done:
    return t;
}

// 0x40b200
// As _AITask::Save.
void _AITeamTask::Save(TEAMTASKSAVE *s)
{
    memset(s, 0, sizeof(TEAMTASKSAVE));
    if (!_stricmp(GetName(), "_AITeamTaskFollowLeader")) {
        Save(s);
        return;
    }
    if (!_stricmp(GetName(), "_AITeamTaskAttackRoom")) {
        Save(s);
        return;
    }
    if (!_stricmp(GetName(), "_AITeamTaskAutoAttackRoom")) {
        Save(s);
        return;
    }
}

// 0x40b270
void _AITeamTask::Load(TEAMTASKSAVE *s, CAITeam *t)
{
}

// 0x40b280
_AITeamTask *NewFollowLeader(CAITeam *team)
{
    return new _AITeamTaskFollowLeader(team, team->Unknown34());
}

// near: in Leader() retail calls the out-of-line vector::size (0x40d700);
// ours inlines it, and the registers differ from there (docs/DFBHD.md,
// the 8799 objects).
// 0x40b320: the members follow the leader: the second member follows
// the leader, each other member follows the leader and the nearest member
// before it.
int _AITeamTaskFollowLeader::Update()
{
    int n = team->members.size();
    CAIBrain *leader = team->Leader();
    int i;
    _AITask *t;
    VECTOR lp;
    int m;
    CAIBrain *b;
    int best;
    CAIBrain *nearest;
    int j;
    CAIBrain *o;
    int d;

    if (!team->Unknown24() && !team->Unknown28())
        team->Arrange();
    for (i = 1; i < n; i++) {
        t = team->members[i]->task;
        if (t && !_stricmp(t->GetName(), "_AITaskFollow")) {
            ((_AITaskFollow *)t)->target = leader->obj;
            if (i == 1)
                ((_AITaskFollow *)t)->target2 = 0;
            else
                ((_AITaskFollow *)t)->target2 = team->members[i - 1]->obj;
            ((_AITaskFollow *)t)->dist = unknown0c;
        }
    }
    lp = leader->obj->pos;
    m = team->members.size();
    for (i = 1; i < m; i++) {
        b = team->members[i];
        if (b->task)
            continue;
        if (i == 1) {
            b->SetTask(new _AITaskFollow(b, leader->obj, unknown0c, 0));
            continue;
        }
        best = DIST(b->obj->pos.x - lp.x, b->obj->pos.y - lp.y, b->obj->pos.z - lp.z);
        nearest = leader;
        for (j = 1; j < i; j++) {
            o = j < team->members.size() ? team->members[j] : 0;
            d = DIST(b->obj->pos.x - o->obj->pos.x, b->obj->pos.y - o->obj->pos.y,
                     b->obj->pos.z - o->obj->pos.z);
            if (d < best) {
                best = d;
                nearest = o;
            }
        }
        b->SetTask(new _AITaskFollow(b, leader->obj, unknown0c, nearest->obj));
    }
    for (; i < n; i++) {
        b = team->members[i];
        b->SetTask(new _AITaskOverwatch(b));
    }
    return 0;
}

// 0x40b760
_AITeamTask *NewAttackRoom(CAITeam *team)
{
    unsigned short node = team->Leader()->obj->info->ainode;

    return new _AITeamTaskAttackRoom(team, node, g_AINodes.data[node].team);
}

// 0x40b7f0
const char *_AITeamTaskAttackRoom::GetName()
{
    return "_AITeamTaskAttackRoom";
}

// 0x40b800
float _AITeamTaskAttackRoom::Priority()
{
    return AttackRoomPriority(team, 1);
}

// Retail calls AttackRoomPriority from ChooseTeamTask and from
// _AITeamTaskAttackRoom::Priority, which come before it; cl 8966 inlines
// it. The compiler of this object did not inline forward (docs/DFBHD.md);
// the pragma gives its decision.
#pragma auto_inline(off)

// 0x40b830: how much the team wants to attack a room: 0.75 when the leader
// has just gone from one room into another (with the room flag set).
float AttackRoomPriority(CAITeam *team, bool force)
{
    float pri = 0.0f;
    OBJECT *obj;
    unsigned short node, last;

    if (force)
        return 1.0f;
    obj = team->Leader()->obj;
    if (obj) {
        node = obj->info->ainode;
        last = obj->info->lastainode;
        if (node != 0xffff && node < g_AINodes.count && last != 0xffff && last < g_AINodes.count
            && g_AINodes.data[node].team != g_AINodes.data[last].team
            && (g_NodeVars[g_AINodes.data[node].team].value & 1))
            pri = 0.75f;
    }
    return pri;
}

#pragma auto_inline(on)

struct ATTACKROOMSAVE {
    unsigned char type;
    char unknown01[3];
    unsigned short node;                        // +0x04
    unsigned char room;                         // +0x06
    unsigned char count;                        // +0x07
    SHORTS10 nodes;                             // +0x08
    INTS5 unknown20;                            // +0x1c
    INTS5 unknown34;                            // +0x30
    int unknown48;                              // +0x44
    int unknown4c;                              // +0x48
    INTS10 unknown50;                           // +0x4c
    INTS10 unknown78;                           // +0x74
    INTS10 unknowna0;                           // +0x9c
};

struct AUTOATTACKSAVE {
    unsigned char type;
    char unknown01[3];
    unsigned short node;                        // +0x04
    unsigned char room;                         // +0x06
    unsigned char count;                        // +0x07
    int brain;                                  // +0x08, the id of the object
    VECTOR pos;                                 // +0x0c
    SHORTS10 nodes;                             // +0x18
    INTS5 unknown30;                            // +0x2c
    INTS5 unknown44;                            // +0x40
    int unknown58;                              // +0x54
    int unknown5c;                              // +0x58
    INTS10 unknown60;                           // +0x5c
    INTS10 unknown88;                           // +0x84
    INTS10 unknownb0;                           // +0xac
};

inline _AITaskGoTo::_AITaskGoTo(CAIBrain *b, VECTOR *p) : _AITask(b), pos(*p), state(0x24), radius(0x4000)
{
    g_ObjPaths[OBJINDEX(b->obj)].valid = 0;
}

extern "C" void Nothing(void);                               // 0x5382e0 (folded empty function)
extern unsigned short g_PendingRoom;                         // 0x61f884 (below)

// Sends the member b to node n: its task to go to n is changed (its path
// is made again when the place changes), else it gets a new one.
#define GOTONODE(b, n) \
    { \
        _AITask *t = (b)->task; \
        if (t && !_stricmp(t->GetName(), "_AITaskGoTo")) { \
            if (memcmp(&((_AITaskGoTo *)t)->pos, (n), sizeof(VECTOR))) \
                g_ObjPaths[OBJINDEX(t->brain->obj)].valid = 0; \
            ((_AITaskGoTo *)t)->pos = *(VECTOR *)(n); \
        } else \
            (b)->SetTask(new _AITaskGoTo((b), (VECTOR *)(n))); \
        (b)->obj->flags |= 0x200000; \
    }

// near: the order of the blocks; the constructor of the guard task has
// no loop of its (empty) array constructor here.
// 0x40b8f0: the members attack the room of the leader: state 0 frees the
// entry nodes (kind 6) of the room; states 3 and 4 send the members to
// the two nearest entries (by the side that the leader faces), then on to
// a free node near each, and make each member that is there guard it;
// state 5 waits 7.5 seconds after the last member; state 6 ends the task.
int _AITeamTaskAttackRoom::Update()
{
    OBJECT *lobj = team->Leader()->obj;
    unsigned short ln = lobj->info->ainode;
    int n = team->members.size();
    unsigned char r;
    TEAMNODES *tn;
    int i;
    int j;
    int k;
    int m;
    AINODE *a;
    AINODE *b;
    int x, y;
    int yaw;
    int d0, d1;
    int side;
    unsigned short v;
    unsigned int done;
    unsigned int alive;
    unsigned int bit;
    unsigned short *np;
    int *tp;
    CAIBrain *br;
    OBJECT *o;
    AINODE *nd;
    int dead;

    if (!lobj)
        return 2;
    r = g_AINodes.data[ln].team;
    if (r != room)
        return (unknown48 < 5) + 1;
    switch (unknown48) {
    case 0:
        unknown48 = 3;
        ((void (*)(OBJECT *, int))Nothing)(lobj, g_AINodes.data[lobj->info->ainode].team);
        tn = GetTeamNodes(g_AINodes.data[lobj->info->ainode].team);
        if (tn->e.count < 2) {
            unknown48 = 6;
            return 1;
        }
        for (i = 0; i < tn->e.count; i++)
            g_AINodes.data[tn->e.data[i]].flags &= 0x7f;
        if ((lobj->flags & 1) && !(g_NodeVars[g_AINodes.data[ln].team].value & 0x10)) {
            TeamEvent(team, g_PlayerState.player->info->brain, 1, 0, 0);
            g_NodeVars[g_AINodes.data[ln].team].value |= 0x10;
        }
    default:
        return 0;
    case 3:
    case 4:
        done = 0;
        alive = 0;
        bit = 1;
        if (!count) {
            tn = GetTeamNodes(g_AINodes.data[ln].team);
            SortNodes((VECTOR *)&g_AINodes.data[node], tn->e.data, tn->e.count);
            a = &g_AINodes.data[tn->e.data[1]];
            y = lobj->pos.y;
            x = lobj->pos.x;
            yaw = (unsigned int)lobj->yaw >> 24;
            b = &g_AINodes.data[tn->e.data[0]];
            d0 = ((unsigned int)(int)(atan2((double)(y - b->y), (double)(x - b->x)) * RAD2ANGLE) >> 24) - yaw;
            d1 = ((unsigned int)(int)(atan2((double)(y - a->y), (double)(x - a->x)) * RAD2ANGLE) >> 24) - yaw;
            side = abs(d1) <= abs(d0);
            m = team->members.size();
            for (i = 0; i < m; i++) {
                if (i & 1) {
                    ((unsigned short *)&unknown20)[i] = nodes.v[i] = tn->e.data[side];
                    v = tn->e.data[side];
                } else {
                    ((unsigned short *)&unknown20)[i] = nodes.v[i] = tn->e.data[1 - side];
                    v = tn->e.data[1 - side];
                }
                g_AINodes.data[v].flags |= 0x80;
                unknown50.v[i] = g_Frame;
                unknown78.v[i] = 0;
            }
            count = 1;
        }
        if (n > 0) {
            tp = unknown50.v;
            np = nodes.v;
            for (i = n; i; i--, np++, tp++, bit <<= 1) {
                br = team->members[np - nodes.v];
                o = br->obj;
                if ((unsigned int)(tp[10] + tp[0]) > (unsigned int)g_Frame)
                    continue;
                dead = o->flags & 1;
                if (!dead)
                    alive |= bit;
                if (unknown4c & bit) {
                    done |= bit;
                    if (!dead)
                        br->SetTask(new _AITaskGuard(br, (VECTOR *)&g_AINodes.data[np[10]]));
                    br->obj->flags &= ~0x200000;
                    continue;
                }
                nd = &g_AINodes.data[*np];
                if (DIST(o->pos.x - nd->x, o->pos.y - nd->y, o->pos.z - nd->z) > 0x20000) {
                    if (!(o->flags & 1))
                        GOTONODE(br, nd);
                    continue;
                }
                tn = GetTeamNodes(g_AINodes.data[lobj->info->ainode].team);
                SortNodes((VECTOR *)&g_AINodes.data[*np], tn->e.data, tn->e.count);
                k = tn->e.count;
                if (k > 3)
                    k = 3;
                for (j = 0; j < k; j++) {
                    if (!(g_AINodes.data[tn->e.data[j]].flags & 0x80)) {
                        v = tn->e.data[j];
                        *np = v;
                        g_AINodes.data[tn->e.data[j]].flags |= 0x80;
                        if (!(o->flags & 1))
                            GOTONODE(br, &g_AINodes.data[v]);
                        break;
                    }
                }
                if (j == k && !(o->flags & 1))
                    unknown4c |= bit;
            }
            if (done != alive)
                return 0;
        }
        unknown48 = 5;
        for (i = 0; i < n; i++)
            unknowna0.v[i] = g_Frame + 465.0;
        return 0;
    case 5:
        for (i = 0; i < n; i++) {
            if ((unsigned int)unknowna0.v[i] > (unsigned int)g_Frame)
                return 0;
            if (team->members[i]->obj->info->target) {
                for (i = 0; i < n; i++)
                    unknowna0.v[i] = g_Frame + 465.0;
                return 0;
            }
        }
        unknown48 = 6;
        return 0;
    case 6:
        if ((lobj->flags & 1) && !(g_NodeVars[r].value & 0x10))
            TeamEvent(team, 0, 2, 0, 0);
        for (i = 0; i < n; i++)
            team->members[i]->obj->flags &= ~0x200000;
        return 1;
    }
}

// 0x40c290: a line from each member to its node.
void _AITeamTaskAttackRoom::Draw()
{
    int i;

    if (count) {
        for (i = 0; i < (int)team->members.size(); i++)
            DrawHudArrow(&team->members[i]->obj->pos, (VECTOR *)&g_AINodes.data[nodes.v[i]], 0xff00, 0);
    }
}

// 0x40c300
void _AITeamTaskAttackRoom::Load(TEAMTASKSAVE *s, CAITeam *t)
{
    ATTACKROOMSAVE *a = (ATTACKROOMSAVE *)s;

    team = t;
    node = a->node;
    room = a->room;
    count = a->count;
    nodes = a->nodes;
    unknown20 = a->unknown20;
    unknown34 = a->unknown34;
    unknown48 = a->unknown48;
    unknown4c = a->unknown4c;
    unknown50 = a->unknown50;
    unknown78 = a->unknown78;
    unknowna0 = a->unknowna0;
}

// 0x40c390
void _AITeamTaskAttackRoom::Save(TEAMTASKSAVE *s)
{
    ATTACKROOMSAVE *a = (ATTACKROOMSAVE *)s;

    memset(s, 0, sizeof(TEAMTASKSAVE));
    a->type = 2;
    a->node = node;
    a->room = room;
    a->count = count;
    a->nodes = nodes;
    a->unknown20 = unknown20;
    a->unknown34 = unknown34;
    a->unknown48 = unknown48;
    a->unknown4c = unknown4c;
    a->unknown50 = unknown50;
    a->unknown78 = unknown78;
    a->unknowna0 = unknowna0;
}

// 0x40c430: a task to attack the room that the leader has just entered,
// if its node variable asks for it (bit 1) and it was not attacked yet
// (bit 3, set here).
_AITeamTask *NewAutoAttackRoom(CAITeam *team)
{
    CAIBrain *leader = team->Leader();
    unsigned short node;
    AINODE *n;
    int room;
    _AITeamTask *task;

    if (leader) {
        node = leader->obj->info->ainode;
        if (node != 0xffff && node < g_AINodes.count) {
            n = &g_AINodes.data[node];
            if (n->kind == 2 && n->team2 != n->team) {
                room = n->team2;
                if ((g_NodeVars[room].value & 2) && !(g_NodeVars[room].value & 8)) {
                    g_NodeVars[room].value |= 8;
                    if (room != -1) {
                        task = new _AITeamTaskAutoAttackRoom(team, node, room);
                        // RETAIL BUG: no test of the new task.
#ifdef DFSRC_MODERN
                        if (task)
#endif
                        task->Update();
                        return task;
                    }
                }
            }
        }
    }
    return 0;
}

// 0x40c530
const char *_AITeamTaskAutoAttackRoom::GetName()
{
    return "_AITeamTaskAutoAttackRoom";
}

// 0x40c540
float _AITeamTaskAutoAttackRoom::Priority()
{
    return 1.0f;
}

// near: the order of the blocks (as _AITeamTaskAttackRoom::Update).
// 0x40c580 (0x40c9bd is its catch block): the members attack the room that
// the leader entered: state 0 frees the entry nodes (kind 6); state 1 makes
// the second member throw grenades at the grenade nodes (kind 8) while the
// others follow him; state 2 waits for the throw, then guards for 5
// seconds; states 3 and 4 send the members into the room as
// _AITeamTaskAttackRoom does; state 5 waits; state 6 ends the task.
int _AITeamTaskAutoAttackRoom::Update()
{
    OBJECT *lobj = team->Leader()->obj;
    int n = team->members.size();
    TEAMNODES *tn;
    int i;
    int j;
    int k;
    int m;
    VECTOR *pts;
    unsigned short v;
    unsigned int done;
    unsigned int alive;
    unsigned int bit;
    unsigned short *np;
    int *tp;
    CAIBrain *br;
    OBJECT *o;
    AINODE *nd;
    int dead;
    _AITask *t;

    if (!lobj)
        return 2;
    switch (unknown58) {
    case 0:
        g_PendingRoom = 0xffff;
        unknown58 = 1;
        tn = GetTeamNodes(room);
        if (tn->e.count < 2) {
            unknown58 = 6;
            return 1;
        }
        for (i = 0; i < tn->e.count; i++)
            g_AINodes.data[tn->e.data[i]].flags &= 0x7f;
        if (lobj->flags & 1)
            TeamEvent(team, 0, 0x17, 0, 0);
        team->SetUnknown2c(1);
        team->SetUnknown24(0);
    case 1:
        brain = team->members[1];
        if (!brain) {
            unknown58 = 6;
            return 1;
        }
        tn = GetTeamNodes(room);
        if (tn->f.count < 1) {
            unknown58 = 6;
            return 1;
        }
        unknownb0.v[0] = 0;
        pts = new VECTOR[tn->f.count];
        for (i = 0; i < tn->f.count; i++) {
            pts[i].x = g_AINodes.data[tn->f.data[i]].x;
            pts[i].y = g_AINodes.data[tn->f.data[i]].y;
            pts[i].z = g_AINodes.data[tn->f.data[i]].z;
        }
        brain->obj->info->flags |= 1;
        pos.x = brain->obj->pos.x;
        pos.y = brain->obj->pos.y;
        pos.z = brain->obj->pos.z;
        brain->obj->flags &= ~0x200000;
        brain->ThrowGrenade(pts, tn->f.count, 0, 0);
        brain->obj->flags |= 0x100000;
        delete pts;
        for (i = 0; i < n; i++) {
            br = team->members[i];
            if (i != 1 && !(br->obj->flags & 1))
                br->SetTask(new _AITaskFollow(br, brain->obj, 0x10000, 0));
        }
        unknown58 = 2;
        break;
    case 2:
#if defined(DFSRC_LINUX)
        DFSRC_TRY {     // (src/platform/linux/seh.c)
#elif defined(DFSRC_CLANG)
        __try {
#else
        try {
#endif
            t = brain->task;
            if (t && !_stricmp(t->GetName(), "_AITaskThrowGrenade"))
                return 0;
            if (!unknownb0.v[0]) {
                brain->SetTask(new _AITaskGuard(brain, &pos));
                unknownb0.v[0] = g_Frame + 0x136;
                if (lobj->flags & 1) {
                    TeamEvent(team, brain, 0x18, 0, 0);
                    return 0;
                }
            } else if ((unsigned int)unknownb0.v[0] < (unsigned int)g_Frame) {
                brain->obj->info->flags &= ~1;
                brain->obj->flags &= ~0x100000;
                brain->obj->flags |= 0x200000;
                unknown58 = 3;
                brain->ClearTask();
                return 0;
            }
#if defined(DFSRC_LINUX)
        } DFSRC_EXCEPT {
#elif defined(DFSRC_CLANG)
        } __except (1 /* EXCEPTION_EXECUTE_HANDLER */) {
#else
        } catch (...) {
#endif
            // The task of the thrower is not valid: wait as above.
            if (!unknownb0.v[0])
                unknownb0.v[0] = g_Frame + 0x136;
            else if ((unsigned int)unknownb0.v[0] < (unsigned int)g_Frame)
                unknown58 = 3;
        }
        break;
    case 3:
    case 4:
        done = 0;
        alive = 0;
        bit = 1;
        if (!count) {
            if (lobj->flags & 1)
                TeamEvent(team, g_PlayerState.player->info->brain, 0x19, 0, 0);
            tn = GetTeamNodes(room);
            SortNodes((VECTOR *)&g_AINodes.data[node], tn->e.data, tn->e.count);
            for (i = 0; i < n; i++) {
                if (i & 1) {
                    ((unsigned short *)&unknown30)[i] = nodes.v[i] = tn->e.data[0];
                    v = tn->e.data[0];
                } else {
                    ((unsigned short *)&unknown30)[i] = nodes.v[i] = tn->e.data[1];
                    v = tn->e.data[1];
                }
                g_AINodes.data[v].flags |= 0x80;
                unknown60.v[i] = g_Frame;
                unknown88.v[i] = 0;
            }
            count = 1;
        }
        if (n > 0) {
            tp = unknown60.v;
            np = nodes.v;
            for (i = n; i; i--, np++, tp++, bit <<= 1) {
                br = team->members[np - nodes.v];
                o = br->obj;
                if ((unsigned int)(tp[10] + tp[0]) > (unsigned int)g_Frame)
                    continue;
                dead = o->flags & 1;
                if (!dead)
                    alive |= bit;
                if (unknown5c & bit) {
                    done |= bit;
                    if (!dead)
                        br->SetTask(new _AITaskGuard(br, (VECTOR *)&g_AINodes.data[np[10]]));
                    br->obj->flags &= ~0x200000;
                    continue;
                }
                nd = &g_AINodes.data[*np];
                if (DIST(o->pos.x - nd->x, o->pos.y - nd->y, o->pos.z - nd->z) > 0x20000) {
                    if (!(o->flags & 1))
                        GOTONODE(br, nd);
                    continue;
                }
                tn = GetTeamNodes(room);
                SortNodes((VECTOR *)&g_AINodes.data[*np], tn->e.data, tn->e.count);
                k = tn->e.count;
                if (k > 3)
                    k = 3;
                for (j = 0; j < k; j++) {
                    if (!(g_AINodes.data[tn->e.data[j]].flags & 0x80)) {
                        v = tn->e.data[j];
                        *np = v;
                        g_AINodes.data[tn->e.data[j]].flags |= 0x80;
                        if (!(o->flags & 1))
                            GOTONODE(br, &g_AINodes.data[v]);
                        break;
                    }
                }
                if (j == k && !(o->flags & 1))
                    unknown5c |= bit;
            }
            if (done != alive)
                return 0;
        }
        unknown58 = 5;
        for (i = 0; i < n; i++)
            unknownb0.v[i] = g_Frame + 465.0;
        return 0;
    case 5:
        for (i = 0; i < n; i++) {
            if ((unsigned int)unknownb0.v[i] > (unsigned int)g_Frame)
                return 0;
            if (team->members[i]->obj->info->target) {
                for (i = 0; i < n; i++)
                    unknownb0.v[i] = g_Frame + 465.0;
                return 0;
            }
        }
        unknown58 = 6;
        return 0;
    case 6:
        if (lobj->flags & 1)
            TeamEvent(team, 0, 0x1a, 0, 0);
        for (i = 0; i < n; i++)
            team->members[i]->obj->flags &= ~0x200000;
        return 1;
    }
    return 0;
}

// 0x40d0d0
void _AITeamTaskAutoAttackRoom::Draw()
{
    int i;

    if (count) {
        for (i = 0; i < (int)team->members.size(); i++)
            DrawHudArrow(&team->members[i]->obj->pos, (VECTOR *)&g_AINodes.data[nodes.v[i]], 0xff00, 0);
    }
}

// 0x40d140
void _AITeamTaskAutoAttackRoom::Load(TEAMTASKSAVE *s, CAITeam *t)
{
    AUTOATTACKSAVE *a = (AUTOATTACKSAVE *)s;
    OBJECT *obj;

    team = t;
    node = a->node;
    room = a->room;
    count = a->count;
    obj = FindObjectById(a->brain);
    if (obj)
        brain = obj->info->brain;
    pos = a->pos;
    nodes = a->nodes;
    unknown30 = a->unknown30;
    unknown44 = a->unknown44;
    unknown58 = a->unknown58;
    unknown5c = a->unknown5c;
    unknown60 = a->unknown60;
    unknown88 = a->unknown88;
    unknownb0 = a->unknownb0;
}

// 0x40d210
void _AITeamTaskAutoAttackRoom::Save(TEAMTASKSAVE *s)
{
    AUTOATTACKSAVE *a = (AUTOATTACKSAVE *)s;

    memset(s, 0, sizeof(TEAMTASKSAVE));
    a->type = 3;
    a->node = node;
    a->room = room;
    a->count = count;
    a->brain = brain->obj->pathid;
    a->pos = pos;
    a->nodes = nodes;
    a->unknown30 = unknown30;
    a->unknown44 = unknown44;
    a->unknown58 = unknown58;
    a->unknown5c = unknown5c;
    a->unknown60 = unknown60;
    a->unknown88 = unknown88;
    a->unknownb0 = unknownb0;
}

unsigned short g_PendingRoom = 0xffff;                       // 0x61f884

// 0x40d2d0
int RoomPending(void)
{
    return g_PendingRoom != 0xffff;
}

// 0x40d2e0
void ClearPendingRoom(void)
{
    g_PendingRoom = 0xffff;
}

// 0x40d2f0: when the leader (the player's team) enters a room that is to
// be attacked, tells the team (event 0x16, one time) and sets the room as
// the pending room if it was not attacked yet.
void UpdateTeam(CAITeam *team)
{
    CAIBrain *leader;
    OBJECT *obj;
    unsigned short node;
    unsigned char *room;

    if (!g_AINodes.count)
        return;
    leader = team->Leader();
    if (!leader)
        return;
    obj = leader->obj;
    if (!obj || !obj->info)
        return;
    node = obj->info->ainode;
    if (!(obj->flags & 1))
        return;
    if (team->task && !_stricmp(team->task->GetName(), "_AITeamTaskAutoAttackRoom"))
        return;
    g_PendingRoom = 0xffff;
    // RETAIL BUG: node is not tested against 0xffff and the node count.
#ifdef DFSRC_MODERN
    if (node == 0xffff || node >= g_AINodes.count)
        return;
#endif
    if (g_AINodes.data[node].kind != 2)
        return;
    room = &g_AINodes.data[node].team2;
    if (*room == g_AINodes.data[node].team)
        return;
    if (!(g_NodeVars[*room].value & 2) || !(obj->flags & 1))
        return;
    if (!(g_NodeVars[*room].value & 4)) {
        TeamEvent(team, g_PlayerState.player->info->brain, 0x16, 0, 0);
        room = &g_AINodes.data[node].team2;
        g_NodeVars[*room].value |= 4;
    }
    if (!(g_NodeVars[*room].value & 8))
        g_PendingRoom = *room;
}

// 0x40d430: puts a marker object at each node of kind 9 of the pending
// room.
void ShowPendingRoom(void)
{
    TEAMNODES *nodes;
    OBJECT marker;
    AINODE *n;
    int i;

    if (g_PendingRoom == 0xffff)
        return;
    nodes = GetTeamNodes(g_PendingRoom);
    if (!nodes)
        return;
    memset(&marker, 0, sizeof(OBJECT));
    marker.def = &((OBJDEFREC *)g_ObjDefs)[FindObjDef(0x85f)].def;
    marker.model = marker.def->model;
    for (i = 0; i < nodes->g.count; i++) {
        n = &g_AINodes.data[nodes->g.data[i]];
        marker.pos = *(VECTOR *)n;
        marker.yaw = (g_AINodes.data[nodes->g.data[i]].sectors & 0xf0) << 24;
        DrawObject(&marker, 0x1000000, 0);
    }
    FlushObjects();
}

// 0x40d530: a task from its save record. The default goes to the return
// of task (not "return task" in the case: VC6 then folds task to 0 and
// keeps no 0 in esi).
_AITask *CreateTask(TASKSAVE *s, CAIBrain *b, CAITeam *t)
{
    _AITask *task = 0;

    switch (s->type) {
    case 0x80:
        task = new _AITaskGuard;
        break;
    case 0x81:
        task = new _AITaskGuardTeammate;
        break;
    case 0x82:
        task = new _AITaskGoTo;
        break;
    case 0x83:
        task = new _AITaskFollow;
        break;
    case 0x84:
        task = new _AITaskOverwatch;
        break;
    case 0x85:
        task = new _AITaskThrowGrenade;
        break;
    default:
        goto done;
    }
    // RETAIL BUG: no test of the new task.
#ifdef DFSRC_MODERN
    if (task)
#endif
    task->Load(s, b, t);
done:
    return task;
}

// 0x40d650: a team task from its save record.
_AITeamTask *CreateTeamTask(TEAMTASKSAVE *s, CAITeam *t)
{
    _AITeamTask *task = 0;

    switch (s->type) {
    case 1:
        task = new _AITeamTaskFollowLeader;
        task->Load(s, t);
        break;
    case 2:
        task = new _AITeamTaskAttackRoom;
        task->Load(s, t);
        break;
    case 3:
        task = new _AITeamTaskAutoAttackRoom;
        task->Load(s, t);
        break;
    }
    return task;
}

// Not in the game: a pointer to the out-of-line std::vector<CAIBrain *>::size
// (0x40d700) that CAITeam::Leader calls in _AITeamTaskFollowLeader::Update
// 0x40b320 and CAITeam::Arrange 0x40dbf0. Our compiler inlines it there; this
// reference emits it and keeps it in the link.
#ifdef DFSRC_LINUX
std::vector<CAIBrain *>::size_type (std::vector<CAIBrain *>::*g_TeamMembersSize)() const =
#else
unsigned int (std::vector<CAIBrain *>::*g_TeamMembersSize)() const =
#endif
    &std::vector<CAIBrain *>::size;
