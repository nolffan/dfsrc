// aibrain.cpp -- the brain of a soldier (CAIBrain): it keeps the soldier's
// team and current task, runs the task each update, tells the team when
// the soldier is hurt, and saves and loads the brains of all objects.
// Reconstructed for dfsrc from dfbhd.exe (0x409640..0x409e00); the fifth
// object of the link.

#include <string.h>
#include <string>
#include "ai.h"

extern OBJECT *g_Objects;                                    // 0x715900
extern int g_NumObjects;                                     // 0x683f10

// 0x409640: the brain of obj; a new one if it has none.
CAIBrain *GetBrain(OBJECT *obj)
{
    if (!obj || !obj->info || !obj->info->brain)
        return new CAIBrain(obj);
    return obj->info->brain;
}

// 0x4096c0: removes the brain of obj (a dead soldier). The last living
// member of its team (not the leader) guards the position of obj.
int RemoveBrain(OBJECT *obj)
{
    CAIBrain *brain;
    CAITeam *team;
    CAIBrain *other;
    _AITask *task;
    int i;

    if (!obj || !obj->info || !(brain = obj->info->brain))
        return 1;
    team = brain->team;
    if (team) {
        for (i = team->members.size() - 1; i > 0; i--) {
            other = team->members[i];
            if (other != brain && !(other->obj->flags & 1)) {
                if (other) {
                    task = new _AITaskGuardTeammate(other, &obj->pos);
                    other->SetTask(task);
                }
                break;
            }
        }
    }
    delete brain;
    return 1;
}

// 0x4097d0
CAIBrain::CAIBrain(OBJECT *o)
    : obj(o), team(0), task(0), unknown10(0), unknown14(0), unknown18(0),
      unknown1c(0), unknown20(0), state(0)
{
    o->info->brain = this;
    if (obj->def) {
        hurt1 = obj->def->maxhealth * 3 >> 2;
        hurt2 = obj->def->maxhealth >> 1;
        lasthealth = obj->def->maxhealth;
    } else {
        hurt1 = 0x7fffffff;
        hurt2 = 0x7fffffff;
        lasthealth = 0x7fffffff;
    }
}

// 0x409860 (the deleting destructor)
CAIBrain::~CAIBrain()
{
    ClearTask();
    if (team)
        team->RemoveBrain(this);
    if (obj && obj->info && obj->info->brain == this)
        obj->info->brain = 0;
}

// 0x4098c0
void CAIBrain::SetTask(_AITask *t)
{
    if (task)
        delete task;
    task = t;
}

// 0x4098f0
void CAIBrain::ClearTask()
{
    if (task)
        task = 0;
}

// Not defined: a dead use of the address of ret that only the back end
// removes. It keeps ret in its stack slot, as in retail.
void ThinkTrace(bool *ret);

// 0x409900: updates the team and runs the task; tells the team when the
// soldier falls below 3/4 or 1/2 of its health.
int CAIBrain::Think(int *pstate)
{
    CAITeam *t = team;
    bool ret = false;

    { int trace = 0; if (trace) ThinkTrace(&ret); }

    if (t)
        t->Update();
    if ((obj->flags & 1) || (t && (t->Leader()->obj->flags & 1))) {
        if (obj->health && lasthealth > hurt1 && obj->health < hurt1 && obj->health > hurt2)
            TeamEvent(t, this, 4, 5, 0);
        else if (obj->health && lasthealth > hurt2 && obj->health < hurt2)
            TeamEvent(t, this, 0x1b, 5, 0);
    }
    lasthealth = obj->health;
    if (task) {
        state = *pstate;
        result = task->Update();
        if (result && result == 1) {
            ClearTask();
            ret = false;
        } else {
            ret = true;
            *pstate = state;
        }
    }
    return ret;
}

// 0x409a10
// near: the order of the store of points and the copy (instruction
// scheduling) and the reload of b in the inline constructor (ai.h; only
// this file uses the constructor, a change of the header is not tried).
void CAIBrain::ThrowGrenade(VECTOR *targets, int count, int a, int b)
{
    SetTask(new _AITaskThrowGrenade(this, targets, count, a, b));
}

// 0x409b90
int CAIBrain::Unknown409b90()
{
    if (!(obj->flags & 1) && obj->info->path == 0x7e)
        return 0;
    return 1;
}

// 0x409bb0
void CAIBrain::Save(BRAINSAVE *s)
{
    memset(s, 0, sizeof(BRAINSAVE));
    s->unknown1c = unknown1c;
    s->unknown20 = unknown20;
    s->unknown10 = unknown10;
    s->objid = obj->pathid;
    s->lasthealth = lasthealth;
    s->laststate = laststate;
    s->state = state;
    s->unknown18 = unknown18;
    s->unknown14 = unknown14;
    s->hurt2 = hurt2;
    s->hurt1 = hurt1;
    if (team)
        s->teamid = team->id;
    if (task)
        task->Save(&s->task);
}

// 0x409c30
int CAIBrain::Load(BRAINSAVE *s)
{
    obj = FindObjectById(s->objid);
    if (!obj)
        return 0;
    unknown1c = s->unknown1c;
    unknown20 = s->unknown20;
    unknown10 = s->unknown10;
    lasthealth = s->lasthealth;
    laststate = s->laststate;
    state = s->state;
    unknown18 = s->unknown18;
    unknown14 = s->unknown14;
    hurt2 = s->hurt2;
    hurt1 = s->hurt1;
    task = CreateTask(&s->task, this, team);
    return 1;
}

// 0x409cb0: saves the brains of all objects (0xff for an object with no
// brain) and gives the size of the save.
int SaveBrains(BRAINSAVE *s)
{
    int i = 0;

    if (s && g_NumObjects > 0) {
        for (; i < g_NumObjects; s++, i++) {
            if (g_Objects[i].info && g_Objects[i].info->brain)
                g_Objects[i].info->brain->Save(s);
            else
                memset(s, 0xff, sizeof(BRAINSAVE));
        }
    }
    return g_NumObjects * sizeof(BRAINSAVE);
}

// 0x409d30
void LoadBrains(BRAINSAVE *save, unsigned int size)
{
    int i;
    OBJECT *obj;
    BRAINSAVE *s = save;

    if (size >= g_NumObjects * sizeof(BRAINSAVE)) {
        for (i = 0; i < g_NumObjects; s++, i++) {
            obj = &g_Objects[i];
            if (obj->info && obj->info->brain) {
                if (obj->info->brain->Load(s)) {
                    JoinTeam(FindTeam(s->teamid), obj);
                } else {
                    operator delete(obj->info->brain);
                    obj->info->brain = 0;
                }
            }
        }
    }
}
