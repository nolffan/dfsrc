// ai.h -- the AI of the soldiers: the brain of each soldier (aibrain.cpp),
// its tasks (aitask.cpp) and the teams (aiteam.cpp) with their team tasks.
// Only the fields that the code uses are named; the others keep their
// offsets.

#ifndef AI_H
#define AI_H

#include <vector>
#include "object.h"
#include "ainode.h"

class CAIBrain;
class CAITeam;
class _AITask;
class _AITeamTask;

// A position with a constructor that does nothing (0x0c bytes).
struct VEC3 {
    int x, y, z;
    VEC3() {}
};

// The saved state of a task (0xb4 bytes). The first byte gives the class:
// 0x80 guard, 0x81 guard a teammate, 0x82 go to, 0x83 follow,
// 0x84 overwatch, 0x85 throw a grenade.
struct TASKSAVE {
    unsigned char type;
    char unknown01[3];
    int data[0x2c];                             // +0x04
};

// The saved state of a brain (0x130 bytes).
struct BRAINSAVE {
    int objid;                                  // +0x00
    int teamid;                                 // +0x04
    int unknown10;                              // +0x08
    int unknown14;                              // +0x0c
    int unknown18;                              // +0x10
    int unknown1c;                              // +0x14
    int unknown20;                              // +0x18
    int state;                                  // +0x1c
    int laststate;                              // +0x20
    int lasthealth;                             // +0x24
    int hurt1;                                  // +0x28
    int hurt2;                                  // +0x2c
    TASKSAVE task;                              // +0x30
    char unknowne4[0x130 - 0xe4];
};

// The saved state of a team task (0xd4 bytes). The first byte gives the
// class: 1 follow the leader, ...
struct TEAMTASKSAVE {
    unsigned char type;
    char unknown01[3];
    int data[0x34];                             // +0x04
};

// The brain of a soldier (0x3c bytes, OBJINFO+0x180).
class CAIBrain {
public:
    CAIBrain(OBJECT *obj);
    virtual ~CAIBrain();

    void SetTask(_AITask *t);
    void ClearTask();
    int Think(int *state);
    void ThrowGrenade(VECTOR *targets, int count, int a, int b);
    int Unknown409b90();
    void Save(BRAINSAVE *s);
    int Load(BRAINSAVE *s);
    void SetState(int s)
    {
        laststate = state;
        state = s;
    }

    OBJECT *obj;                                // +0x04
    CAITeam *team;                              // +0x08
    _AITask *task;                              // +0x0c
    int unknown10;                              // +0x10
    int unknown14;                              // +0x14
    int unknown18;                              // +0x18
    int unknown1c;                              // +0x1c
    int unknown20;                              // +0x20
    int state;                                  // +0x24
    int laststate;                              // +0x28
    int lasthealth;                             // +0x2c
    int hurt1;                                  // +0x30, 3/4 of the health
    int hurt2;                                  // +0x34, 1/2 of the health
    int result;                                 // +0x38, the last result of the task
};

// A team of soldiers (aiteam.cpp).
class CAITeam {
public:
    CAITeam(int i)
        : id(i), task(0), unknown1c(0), unknown20(0), unknown24(0), unknown28(0)
    {
        unknown2c = 1;
        unknown30 = 1;
        unknown34 = 0x34000;
    }
    virtual ~CAITeam();

    void AddBrain(CAIBrain *brain);             // 0x40d900
    int RemoveBrain(CAIBrain *brain);           // 0x40d9f0
    void ClearTask();                           // 0x40daf0
    void Reset(CAIBrain *except);               // 0x40db20
    int Update();                               // 0x40dbb0
    void Arrange();                             // 0x40dbf0
    CAIBrain *Leader()
    {
        return members.empty() ? 0 : members.front();
    }
    // Exchanges the members a and b; the key of the leader is 0.
    void Swap(int a, int b)
    {
        CAIBrain *ta = members[a];
        CAIBrain *tb = members[b];

        members[a] = tb;
        members[b] = ta;
        ta->unknown14 = b;
        tb->unknown14 = a;
        if (a == 0)
            tb->unknown1c = 0;
        if (b == 0)
            ta->unknown1c = 0;
    }

    int Unknown24();                            // 0x40df60
    void SetUnknown24(int v);                   // 0x40df70
    int Unknown28();                            // 0x40df80
    void SetUnknown2c(int v);                   // 0x40df90
    int Unknown34();                            // 0x40dff0

    int id;                                     // +0x04
    std::vector<CAIBrain *> members;            // +0x08
    _AITeamTask *task;                          // +0x18
    int unknown1c;                              // +0x1c
    int unknown20;                              // +0x20
    int unknown24;                              // +0x24
    int unknown28;                              // +0x28
    int unknown2c;                              // +0x2c
    int unknown30;                              // +0x30
    int unknown34;                              // +0x34
};

// The task of a soldier. Update gives 0 while the task runs, 1 when it is
// done, 2 when it failed.
class _AITask {
public:
    _AITask(CAIBrain *b);
    _AITask() : brain(0), team(0) {}
    virtual const char *GetName();
    virtual ~_AITask();
    virtual int Update() = 0;
    virtual void Draw() {}
    virtual void Save(TASKSAVE *s);
    virtual void Load(TASKSAVE *s, CAIBrain *b, CAITeam *t);

    CAIBrain *brain;                            // +0x04
    CAITeam *team;                              // +0x08
};

struct GUARDDATA {
    int d[15];
};

class _AITaskGuard : public _AITask {
public:
    // brain again: the second store moves after the vtable (CreateTask).
    _AITaskGuard() { brain = 0; unknown48 = 0; }
    // To guard at pos (the team tasks of the rooms).
    _AITaskGuard(CAIBrain *b, VECTOR *pos) : _AITask(b), unknown48(1)
    {
        data.d[0] = pos->x;
        data.d[1] = pos->y;
        data.d[2] = pos->z;
    }
    virtual const char *GetName() { return "_AITaskGuard"; }
    virtual int Update();
    virtual void Draw();
    virtual void Save(TASKSAVE *s);
    virtual void Load(TASKSAVE *s, CAIBrain *b, CAITeam *t);

    GUARDDATA data;                             // +0x0c
    int unknown48;                              // +0x48
};

class _AITaskGuardTeammate : public _AITask {
public:
    _AITaskGuardTeammate(CAIBrain *b, VECTOR *pos);
    _AITaskGuardTeammate() {}
    virtual const char *GetName();
    virtual int Update();
    virtual void Draw();
    virtual void Save(TASKSAVE *s);
    virtual void Load(TASKSAVE *s, CAIBrain *b, CAITeam *t);

    VECTOR pos;                                 // +0x0c
    int state;                                  // +0x18, the state to move with
    int radius;                                 // +0x1c
    int arrived;                                // +0x20
    unsigned int time;                          // +0x24, the time to stop guarding
};

class _AITaskGoTo : public _AITask {
public:
    _AITaskGoTo() {}
    // To go to pos; the path of the object is made again (aitask.cpp).
    inline _AITaskGoTo(CAIBrain *b, VECTOR *p);
    virtual const char *GetName();
    virtual int Update();
    virtual void Draw();
    virtual void Save(TASKSAVE *s);
    virtual void Load(TASKSAVE *s, CAIBrain *b, CAITeam *t);

    VECTOR pos;                                 // +0x0c
    int state;                                  // +0x18
    int radius;                                 // +0x1c
};

class _AITaskFollow : public _AITask {
public:
    _AITaskFollow()
    {
        target = 0;
        target2 = 0;
    }
    // The distance d is replaced by the spacing of the team.
    _AITaskFollow(CAIBrain *b, OBJECT *t, int d, OBJECT *t2)
        : _AITask(b), target(t), dist(d), target2(t2)
    {
        dist = team->Unknown34();
    }
    virtual const char *GetName() { return "_AITaskFollow"; }
    virtual ~_AITaskFollow() { brain->obj->flags &= ~0x200000; }
    virtual int Update();
    virtual void Draw();
    virtual void Save(TASKSAVE *s);
    virtual void Load(TASKSAVE *s, CAIBrain *b, CAITeam *t);
    int Near(VECTOR *pos, int dist, int *state);

    OBJECT *target;                             // +0x0c
    int dist;                                   // +0x10
    OBJECT *target2;                            // +0x14
};

class _AITaskOverwatch : public _AITask {
public:
    _AITaskOverwatch() {}
    _AITaskOverwatch(CAIBrain *b) : _AITask(b) {}
    virtual const char *GetName() { return "_AITaskOverwatch"; }
    virtual int Update();
    virtual void Draw();
    virtual void Save(TASKSAVE *s);
    virtual void Load(TASKSAVE *s, CAIBrain *b, CAITeam *t);
};

class _AITaskThrowGrenade : public _AITask {
public:
    _AITaskThrowGrenade(CAIBrain *b, VECTOR *targets, int count, int a, int c)
        : _AITask(b)
    {
        unknown0c = a;
        points = new VEC3[count];
        memcpy(points, targets, count * sizeof(VEC3));
        numpoints = count;
        unknown38 = c;
        unknown30 = 1;
        unknown34 = 1;
        pos = *(VEC3 *)&b->obj->pos;
        unknown3c = 0;
        start = *(VEC3 *)&b->obj->pos;
    }
    _AITaskThrowGrenade()
    {
        numpoints = 0;
        points = 0;
    }
    virtual const char *GetName() { return "_AITaskThrowGrenade"; }
    virtual ~_AITaskThrowGrenade() { delete points; }
    virtual int Update();
    virtual void Draw();
    virtual void Save(TASKSAVE *s);
    virtual void Load(TASKSAVE *s, CAIBrain *b, CAITeam *t);

    int unknown0c;                              // +0x0c
    VEC3 *points;                               // +0x10
    VEC3 pos;                                   // +0x14
    VEC3 start;                                 // +0x20
    int numpoints;                              // +0x2c
    int unknown30;                              // +0x30
    int unknown34;                              // +0x34
    int unknown38;                              // +0x38
    int unknown3c;                              // +0x3c
};


struct SHORTS10 {
    unsigned short v[10];
};

struct INTS5 {
    int v[5];
};

struct INTS10 {
    int v[10];
};

// The task of a team. Priority gives how much the team wants the task
// (0..1); Update gives 0 while the task runs.
class _AITeamTask {
public:
    _AITeamTask(CAITeam *t) : team(t) {}
    _AITeamTask() : team(0) {}
    virtual const char *GetName();
    virtual ~_AITeamTask();
    virtual float Priority() = 0;
    virtual int Update() = 0;
    virtual void Draw() {}
    virtual void Save(TEAMTASKSAVE *s);
    virtual void Load(TEAMTASKSAVE *s, CAITeam *t);

    CAITeam *team;                              // +0x04
};

class _AITeamTaskFollowLeader : public _AITeamTask {
public:
    _AITeamTaskFollowLeader(CAITeam *t, int u)
        : _AITeamTask(t), formation(-1), unknown0c(u)
    {
        formation = team->unknown1c;
        if (formation == -1)
            formation = 1;
        team->unknown1c = formation;
    }
    _AITeamTaskFollowLeader() {}
    virtual const char *GetName() { return "_AITeamTaskFollowLeader"; }
    virtual float Priority() { return 0.2f; }
    virtual int Update();
    virtual void Save(TEAMTASKSAVE *s)
    {
        memset(s, 0, sizeof(TEAMTASKSAVE));
        s->type = 1;
        s->data[1] = unknown0c;
        s->data[0] = formation;
    }
    virtual void Load(TEAMTASKSAVE *s, CAITeam *t)
    {
        team = t;
        unknown0c = s->data[1];
        formation = s->data[0];
    }

    int formation;                              // +0x08
    int unknown0c;                              // +0x0c
};

class _AITeamTaskAttackRoom : public _AITeamTask {
public:
    _AITeamTaskAttackRoom(CAITeam *t, unsigned short n, unsigned char r)
        : _AITeamTask(t), node(n), room(r), count(0),
          unknown48(0), unknown4c(0)
    {
    }
    _AITeamTaskAttackRoom() {}
    virtual const char *GetName();
    virtual float Priority();
    virtual int Update();
    virtual void Draw();
    virtual void Save(TEAMTASKSAVE *s);
    virtual void Load(TEAMTASKSAVE *s, CAITeam *t);

    unsigned short node;                        // +0x08
    unsigned char room;                         // +0x0a
    unsigned char count;                        // +0x0b, the members with a node
    SHORTS10 nodes;                             // +0x0c, the node of each member
    INTS5 unknown20;                            // +0x20
    INTS5 unknown34;                            // +0x34
    int unknown48;                              // +0x48
    int unknown4c;                              // +0x4c
    INTS10 unknown50;                           // +0x50
    INTS10 unknown78;                           // +0x78
    INTS10 unknowna0;                           // +0xa0
};

class _AITeamTaskAutoAttackRoom : public _AITeamTask {
public:
    _AITeamTaskAutoAttackRoom(CAITeam *t, unsigned short n, unsigned char r)
        : _AITeamTask(t), node(n), room(r), count(0), unknown58(0), unknown5c(0)
    {
    }
    _AITeamTaskAutoAttackRoom() {}
    virtual const char *GetName();
    virtual float Priority();
    virtual int Update();
    virtual void Draw();
    virtual void Save(TEAMTASKSAVE *s);
    virtual void Load(TEAMTASKSAVE *s, CAITeam *t);

    unsigned short node;                        // +0x08
    unsigned char room;                         // +0x0a
    unsigned char count;                        // +0x0b
    CAIBrain *brain;                            // +0x0c
    VECTOR pos;                                 // +0x10
    SHORTS10 nodes;                             // +0x1c
    INTS5 unknown30;                            // +0x30
    INTS5 unknown44;                            // +0x44
    int unknown58;                              // +0x58
    int unknown5c;                              // +0x5c
    INTS10 unknown60;                           // +0x60
    INTS10 unknown88;                           // +0x88
    INTS10 unknownb0;                           // +0xb0
};

// The functions of the game have C linkage: a call to them cannot throw
// (/GX), thus it needs no unwind state.
extern "C" {
OBJECT *FindObjectById(int id);                              // 0x43c040
_AITask *CreateTask(TASKSAVE *s, CAIBrain *b, CAITeam *t);   // 0x40d530
CAITeam *FindTeam(int id);                                   // 0x40e000
void JoinTeam(CAITeam *team, OBJECT *obj);                   // 0x40e020
void TeamEvent(CAITeam *team, CAIBrain *brain, int message, int delay, int unused); // 0x40ea50
}

#endif
