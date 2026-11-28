// ai.h -- the AI of the soldiers: the brain of each soldier (aibrain.cpp),
// its tasks (aitask.cpp) and the teams (aiteam.cpp) with their team tasks.
// Only the fields that the code uses are named; the others keep their
// offsets.

#ifndef AI_H
#define AI_H

#include <vector>
#include "object.h"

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
    virtual ~CAITeam();

    void Update();                              // 0x40dbb0
    void RemoveBrain(CAIBrain *brain);          // 0x40d9f0
    CAIBrain *Leader()
    {
        return members.empty() ? 0 : members.front();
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
    _AITaskGuard(CAIBrain *b) : _AITask(b) {}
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


// The functions of the game have C linkage: a call to them cannot throw
// (/GX), thus it needs no unwind state.
extern "C" {
OBJECT *FindObjectById(int id);                              // 0x43c040
_AITask *CreateTask(TASKSAVE *s, CAIBrain *b, CAITeam *t);   // 0x40d530
CAITeam *FindTeam(int id);                                   // 0x40e000
void JoinTeam(CAITeam *team, OBJECT *obj);                   // 0x40e020
void TeamEvent(CAITeam *team, CAIBrain *brain, int a, int b, int c); // 0x40ea50
}

#endif
