// aiteam.cpp -- the teams of soldiers (CAITeam): the table of the teams,
// the members and their order, the team task, the orders of the player to
// his team (formation, spacing, hold fire...), the voice messages of the
// team and the save and load of the teams.
// Reconstructed for dfsrc from dfbhd.exe (0x40d740..0x40f280); the seventh
// object of the link.

#ifdef DFSRC_LINUX
/* On Linux C++ names of globals are not decorated with their type:
 * this file's global of this name is another than the other files'
 * (retail has two), so it has a name of its own (docs/PORTING.md). */
#define g_Teams g_Teams_6839bc
#endif
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "ainode.h"
#include "ai.h"
#include "player.h"

extern OBJECT *g_Objects;                                    // 0x715900
extern int g_NumObjects;                                     // 0x683f10

// The saved state of a team (0x110 bytes).
struct TEAMSAVE {
    int id;                                     // +0x00
    int formation;                              // +0x04 (unknown1c)
    int spacing;                                // +0x08 (unknown34)
    unsigned int flags;                         // +0x0c, the four orders
    TEAMTASKSAVE task;                          // +0x10
    char unknowne4[0x110 - 0xe4];
};

extern "C" {
void ClearPendingRoom(void);                                 // 0x40d2e0
int RoomPending(void);                                       // 0x40d2d0
void ResetTeamTasks(void);                                   // 0x5382e0
extern "C++" _AITeamTask *NewAutoAttackRoom(CAITeam *team);               // 0x40c430
_AITeamTask *CreateTeamTask(TEAMTASKSAVE *s, CAITeam *t);    // 0x40d650
void ScriptSquadEvent(int id, int voice, int message, int delay);       // 0x498200
VECTOR *AimPoint(OBJECT *obj, int a, int b, int dist);       // 0x480820
void RayEnd(OBJECT *obj, VECTOR *from, VECTOR *to);        // 0x4c3a30
void ThrowTeamGrenade(int mode);                             // 0x40e510
void InitTeams(void);
void FreeTeams(void);
int PlayerTeamId(void);
int TeamSize(int id);
void CompactTeams(void);
}

_AITeamTask *ChooseTeamTask(CAITeam *team, _AITeamTask *task); // 0x40b140

int g_NumTeams;                                              // 0x6839b8
CAITeam *g_Teams[64];                                        // 0x6839bc
int g_TeamIndex[64];                                         // 0x683abc

// 0x40d740
void InitTeams(void)
{
    ClearPendingRoom();
    memset(g_Teams, 0, sizeof(g_Teams));
    memset(g_TeamIndex, 0xff, sizeof(g_TeamIndex));
    g_NumTeams = 0;
}

// 0x40d770
void FreeTeams(void)
{
    int i;

    ResetTeamTasks();
    for (i = 0; i < 64; i++) {
        if (g_Teams[i])
            delete g_Teams[i];
        g_Teams[i] = 0;
        g_TeamIndex[i] = -1;
    }
}

// 0x40d7b0 (0x40e000 is FindTeam): the team with this id; a new one if
// there is none.
CAITeam *GetTeam(int id)
{
    CAITeam *team;

    if (g_TeamIndex[id] >= 0 && (team = g_Teams[g_TeamIndex[id]]) != 0)
        return team;
    g_TeamIndex[id] = g_NumTeams++;
    return g_Teams[g_TeamIndex[id]] = new CAITeam(id);
}

// 0x40d880 (0x40d850 is the deleting destructor)
CAITeam::~CAITeam()
{
    while (!members.empty())
        RemoveBrain(members.front());
}

// 0x40d900: adds brain to the team. A brain that can lead (not the player
// in a team of the player) goes first.
void CAITeam::AddBrain(CAIBrain *brain)
{
    CAITeam *old = brain->team;
    std::vector<CAIBrain *>::iterator it;
    int player;
    int i;

    if (old) {
        if (old == this)
            return;
        old->RemoveBrain(brain);
    }
    if (old != this) {
        player = 0;
        for (it = members.begin(); it != members.end(); it++) {
            if ((*it)->obj->flags & 1) {
                player = 1;
                break;
            }
        }
        // The result is tested as a char (test al,al).
        if (!(char)brain->Unknown409b90() || player) {
            members.push_back(brain);
            brain->unknown14 = members.size() - 1;
        } else {
            members.insert(members.begin(), brain);
            for (it = members.begin(), i = 0; it != members.end(); it++, i++)
                (*it)->unknown14 = i;
        }
        brain->team = this;
        brain->ClearTask();
        brain->unknown10 = unknown1c;
        brain->unknown18 = 0;
    }
}

// 0x40d9f0
int CAITeam::RemoveBrain(CAIBrain *brain)
{
    std::vector<CAIBrain *>::iterator it;
    int index;
    int busy;
    OBJECT *obj;

    if (brain->team == this) {
        index = brain->unknown14;
        busy = 0;
        for (it = members.begin(); it != members.end();) {
            if (*it == brain) {
                members.erase(it);
            } else {
                CAIBrain *b = *it;
                int n = b->unknown14;
                obj = b->obj;
                if (obj && !(obj->flags & 1) && obj->info->path == 0x7e)
                    busy = 1;
                if (n > index)
                    b->unknown14 = n - 1;
                it++;
            }
        }
        if (!busy)
            ClearTask();
        brain->ClearTask();
        brain->team = 0;
        return 1;
    }
    return 0;
}

// 0x40daf0
void CAITeam::ClearTask()
{
    std::vector<CAIBrain *>::iterator it;

    if (task)
        task = 0;
    for (it = members.begin(); it != members.end(); it++)
        (*it)->ClearTask();
}

// 0x40db20
void CAITeam::Reset(CAIBrain *except)
{
    std::vector<CAIBrain *>::iterator it;
    OBJECT *obj;

    for (it = members.begin(); it != members.end(); it++) {
        if (*it != except && (obj = (*it)->obj) != 0 && !(obj->flags & 1)
            && obj->info->path == 0x7e)
            goto done;
    }
    ClearTask();
done:
    unknown24 = 0;
    unknown28 = 0;
    unknown1c = 0;
    unknown20 = 0;
}

// 0x40dbb0
int CAITeam::Update()
{
    task = ChooseTeamTask(this, task);
    if (task && task->Update()) {
        if (task)
            delete task;
        task = 0;
    }
    return 1;
}

// near: in Leader() retail calls the out-of-line vector::size (0x40d700),
// as _AITeamTaskFollowLeader::Update does; ours inlines it, and the
// registers differ (docs/DFBHD.md, the 8799 objects).
// 0x40dbf0: puts the members in their order: the first member that can
// lead goes to the front, then the members by rank (unknown18) and by
// their distance from the leader (unknown1c). unknown20 becomes the first
// member with a rank; such a member that is more than 3.0 from the
// members before it (and 1.0 more than before) loses its rank.
void CAITeam::Arrange()
{
    int n;
    int i;
    CAIBrain *b;
    int index;
    CAIBrain *leader;
    VECTOR lp;
    int last;
    int maxrank;
    char sorted;
    int key;
    int rank;
    int best;
    int bestkey;
    int bestrank;
    int j;
    int d;
    int dz;

    n = members.size();
    if (n <= 1)
        return;
    for (i = 0; i < n; i++) {
        b = members[i];
        if ((char)b->Unknown409b90() && i) {
            index = b->unknown14;
            if (index) {
                members[index] = members[0];
                members[0] = b;
                members[index]->unknown14 = index;
                b->unknown14 = 0;
            }
            break;
        }
    }
    leader = Leader();
    lp = leader->obj->pos;
    last = 0;
    maxrank = 0;
    unknown20 = -1;
    sorted = 1;
    for (i = 0; i < n; i++) {
        b = members[i];
        dz = abs(lp.z - b->obj->pos.z);
        key = Distance(abs(lp.x - b->obj->pos.x), abs(lp.y - b->obj->pos.y), dz) + dz
            + (members[i]->unknown14 << 18);
        b->unknown1c = key;
        rank = b->unknown18;
        if (rank > maxrank) {
            maxrank = rank;
            if (unknown20 == -1)
                unknown20 = i;
        } else if (rank < maxrank || key < last)
            sorted = 0;
        last = key;
    }
    if (!sorted) {
        for (i = 0; i < n - 1; i++) {
            b = members[i];
            bestrank = b->unknown18;
            bestkey = b->unknown1c;
            best = 0;
            for (j = i + 1; j < n; j++) {
                rank = members[j]->unknown18;
                key = members[j]->unknown1c;
                if (rank < bestrank || (rank == bestrank && key < bestkey)) {
                    best = j;
                    bestkey = key;
                    bestrank = rank;
                }
            }
            if (best && i != best)
                Swap(i, best);
        }
        unknown20 = -1;
        for (i = 1; i < n; i++)
            if (members[i]->unknown18) {
                unknown20 = i;
                break;
            }
    }
    if (unknown20 == -1)
        unknown20 = n;
    for (i = unknown20; i < n; i++) {
        b = members[i];
        lp = b->obj->pos;
        best = -1;
        for (j = 0; j < unknown20; j++) {
            d = DIST(lp.x - members[j]->obj->pos.x, lp.y - members[j]->obj->pos.y,
                     lp.z - members[j]->obj->pos.z);
            if (d < best || best == -1)
                best = d;
        }
        if (best > b->unknown20 + 0x10000 && b->unknown20 != -1) {
            if (best > 0x30000) {
                if (i != unknown20)
                    Swap(i, unknown20);
                unknown20++;
                b->unknown18 = 0;
            }
        } else if (best < b->unknown20 || b->unknown20 == -1)
            b->unknown20 = best;
    }
}

// 0x40df60
int CAITeam::Unknown24()
{
    return unknown24;
}

// 0x40df70
void CAITeam::SetUnknown24(int v)
{
    unknown24 = v;
    unknown28 = v;
}

// 0x40df80
int CAITeam::Unknown28()
{
    return unknown28;
}

// 0x40df90: sets bit 0 of the flags of the members (not v) and the hold
// fire orders.
void CAITeam::SetUnknown2c(int v)
{
    int n = members.size();
    int i;

    for (i = 0; i < n; i++) {
        if (!v)
            members[i]->obj->info->flags |= 1;
        else
            members[i]->obj->info->flags &= ~1;
    }
    unknown2c = v;
    unknown30 = v;
}

// 0x40dff0
int CAITeam::Unknown34()
{
    return unknown34;
}

// 0x40e000
CAITeam *FindTeam(int id)
{
    return GetTeam(id);
}

// 0x40e020
void JoinTeam(CAITeam *team, OBJECT *obj)
{
    if (obj && obj->info && obj->info->brain)
        team->AddBrain(obj->info->brain);
}

// 0x40e050
void ChangeTeam(OBJECT *obj, int from, int to)
{
    CAITeam *team;

    if (obj->info && obj->info->brain) {
        team = GetTeam(from);
        if (team)
            team->RemoveBrain(obj->info->brain);
        obj->info->brain->ClearTask();
        team = GetTeam(to);
        if (team)
            team->AddBrain(obj->info->brain);
    }
}

// 0x40e0c0
int TeamSize(int id)
{
    CAITeam *team = GetTeam(id);

    if (team)
        return team->members.size();
    return 0;
}

// The id of the team of the player, or 0. Retail has the layout of a
// do-while loop behind a test of the count (the found code follows the
// loop) and keeps the count in a register of its own.
inline int PlayerTeam()
{
    int n = g_NumTeams;
    int i = 0;

    if (n > 0) {
        do {
            if (g_PlayerState.player && g_PlayerState.player->info && g_PlayerState.player->info->brain
                && g_PlayerState.player->info->brain->team == g_Teams[i])
                return g_Teams[i]->id;
        } while (++i < n);
    }
    return 0;
}

// 0x40e0f0
int PlayerTeamId(void)
{
    return PlayerTeam();
}

// 0x40e150
int PlayerTeamUnknown24(void)
{
    CAITeam *team = GetTeam(PlayerTeam());

    if (team)
        return team->unknown24;
    return 0;
}

// 0x40e1c0
void SetPlayerTeamUnknown24(int v)
{
    CAITeam *team = GetTeam(PlayerTeam());

    if (team) {
        team->unknown24 = v;
        team->unknown28 = v;
        if (v)
            TeamEvent(team, g_PlayerState.player->info->brain, 0x12, 0, 0);
        else
            TeamEvent(team, g_PlayerState.player->info->brain, 0x14, 0, 0);
    }
}

// 0x40e270
int PlayerTeamUnknown28(void)
{
    CAITeam *team = GetTeam(PlayerTeam());

    if (team)
        return team->unknown28;
    return 0;
}

// 0x40e2e0
void SetPlayerTeamUnknown28(int v)
{
    CAITeam *team = GetTeam(PlayerTeam());

    if (team) {
        if (!team->unknown24)
            team->unknown28 = v;
        if (v)
            TeamEvent(team, g_PlayerState.player->info->brain, 0x13, 0, 0);
        else
            TeamEvent(team, g_PlayerState.player->info->brain, 0x15, 0, 0);
    }
}

// 0x40e390
void SetPlayerTeamFormation(int v)
{
    CAITeam *team = GetTeam(PlayerTeam());

    if (team)
        team->unknown1c = v;
}

// 0x40e400
void SetPlayerTeamSpacing(int v)
{
    CAITeam *team = GetTeam(PlayerTeam());

    if (team) {
        team->unknown34 = v * 0x10000 + 0x14000;
        if (team->task && !strcmp(team->task->GetName(), "_AITeamTaskFollowLeader"))
            ((_AITeamTaskFollowLeader *)team->task)->unknown0c = team->unknown34;
        switch (v) {
        case 2:
            TeamEvent(team, 0, 0xb, 0, 0);
            break;
        case 5:
            TeamEvent(team, 0, 0xc, 0, 0);
            break;
        case 10:
            TeamEvent(team, 0, 0xd, 0, 0);
            break;
        }
    }
}

// near: the PlayerTeam loop (as in its other users); retail also copies
// the dividend of the second and third FixedDiv to a stack slot.
// 0x40e510: the second member of the team of the player throws a grenade
// (mode 0 or 1) at the middle of the player and the point that he aims
// at.
void ThrowTeamGrenade(int mode)
{
    CAITeam *team = GetTeam(PlayerTeam());
    CAIBrain *b;
    VECTOR d;
    VECTOR *aim;
    int len;

    if (!team || (int)team->members.size() <= 1)
        return;
    b = team->members.size() > 1 ? team->members[1] : 0;
    if (!b)
        return;
    switch (mode) {
    case 0:
        TeamEvent(team, g_PlayerState.player->info->brain, 9, 0, 0);
        break;
    case 1:
        TeamEvent(team, g_PlayerState.player->info->brain, 10, 0, 0);
        break;
    }
    aim = AimPoint(g_PlayerState.player, 0, 1, 0x640000);
    RayEnd(g_PlayerState.player, &g_PlayerState.player->pos, aim);
    d.x = g_PlayerState.player->pos.x - aim->x;
    d.y = g_PlayerState.player->pos.y - aim->y;
    d.z = g_PlayerState.player->pos.z - aim->z;
    len = (int)sqrt((double)d.x * d.x + (double)d.y * d.y + (double)d.z * d.z);
    if (len) {
        d.x = FixedDiv(d.x, len);
        int y = d.y;                // retail loads each field before its call
        d.y = FixedDiv(y, len);
        int z = d.z;
        d.z = FixedDiv(z, len);
    } else {
        d.z = 0;
        d.y = 0;
        d.x = 0;
    }
    d.x = (d.x >> 1) + aim->x;
    d.y = (d.y >> 1) + aim->y;
    d.z = (d.z >> 1) + aim->z;
    b->ThrowGrenade(&d, 1, mode, 1);
}

// 0x40e700
void ThrowTeamGrenade0(void)
{
    ThrowTeamGrenade(0);
}

// 0x40e710
void ThrowTeamGrenade1(void)
{
    ThrowTeamGrenade(1);
}

// 0x40e720
int PlayerTeamSize(void)
{
    CAITeam *team = GetTeam(PlayerTeam());

    if (team)
        return team->members.size();
    return 0;
}

// 0x40e790
int PlayerTeamUnknown2c(void)
{
    CAITeam *team = GetTeam(PlayerTeam());

    if (team)
        return team->unknown2c;
    return 0;
}

// 0x40e800
void SetPlayerTeamUnknown2c(int v)
{
    CAITeam *team = GetTeam(PlayerTeam());
    int n, i;

    if (team) {
        n = team->members.size();
        for (i = 0; i < n; i++) {
            if (!v)
                team->members[i]->obj->info->flags |= 1;
            else
                team->members[i]->obj->info->flags &= ~1;
        }
        team->unknown2c = v;
        team->unknown30 = v;
        if (v)
            TeamEvent(team, g_PlayerState.player->info->brain, 0xe, 0, 0);
        else
            TeamEvent(team, g_PlayerState.player->info->brain, 0xf, 0, 0);
    }
}

// 0x40e8f0
int PlayerTeamUnknown30(void)
{
    CAITeam *team = GetTeam(PlayerTeam());

    if (team)
        return team->unknown30;
    return 0;
}

// 0x40e960
void SetPlayerTeamUnknown30(int v)
{
    CAITeam *team = GetTeam(PlayerTeam());
    int n, i;

    if (team) {
        n = team->members.size();
        for (i = 2; i < n; i++) {
            if (!v)
                team->members[i]->obj->info->flags |= 1;
            else
                team->members[i]->obj->info->flags &= ~1;
        }
        team->unknown30 = v;
        if (v)
            TeamEvent(team, g_PlayerState.player->info->brain, 0x10, 0, 0);
        else
            TeamEvent(team, g_PlayerState.player->info->brain, 0x11, 0, 0);
    }
}

// 0x40ea50: a voice message of a member of the team (a random one when
// brain is 0), in the voice of its kind of soldier.
void TeamEvent(CAITeam *team, CAIBrain *brain, int message, int delay, int unused)
{
    int voice;

    if (!team) {
        if (!brain)
            return;
    } else if (!brain) {
        brain = team->members[rand() % (int)team->members.size()];
    }
    switch (brain->obj->def->kind) {
    case 0x683:
        voice = 5;
        break;
    case 0x6da:
        voice = 6;
        break;
    case 0x6d8:
        voice = 9;
        break;
    case 0x6d0:
    case 0x6e3:
        voice = 2;
        break;
    case 0x6ec:
        voice = 10;
        break;
    case 0x6d3:
    case 0x6eb:
        voice = 4;
        break;
    case 0x6d1:
    case 0x6e4:
        voice = 3;
        break;
    case 0x11a2:
        voice = 8;
        break;
    default:
        voice = 0;
        break;
    case 0x14b4:
    case 0x14b6:
    case 0x14b7:
        voice = 1;
        break;
    }
    if (!delay)
        delay = 0x1e;
    ScriptSquadEvent(brain->obj->pathid, voice, message, delay);
}

// 0x40ebc0: the team of the player attacks the pending room.
void AttackPendingRoom(void)
{
    CAITeam *team = GetTeam(PlayerTeam());

    if (team && RoomPending()) {
        team->ClearTask();
        team->task = NewAutoAttackRoom(team);
    }
}

// 0x40ec60
// (The ?: on team->task gives retail's load of the task into ecx.)
int PlayerTeamFollows(void)
{
    CAITeam *team = GetTeam(PlayerTeam());

    if (!team)
        return 0;
    return team->task ? _stricmp(team->task->GetName(), "_AITeamTaskFollowLeader") != 0 : 0;
}

// 0x40ece0
void ClearPlayerTeamTask(void)
{
    CAITeam *team = GetTeam(PlayerTeam());

    if (team)
        team->ClearTask();
}

// 0x40ed70: saves the teams and gives the size of the save.
// near (same size, one instruction in another place): retail has the
// add $0xc of the pointer s before the store of &g_Teams[0] in the slot
// of s; ours has the store first. The index k (s[k], as LoadTeams) gives
// retail's pointer (s + 0xc) and slots, and the memset of the flags keeps
// the orl of the first flag. Tried for the order: k = 0 in other places
// and in the for, the declarations in the other order, other names for
// k, a do-while, the test of g_Teams[i] before the copy to team.
// Wave 5, no change of the order (first difference: retail 0x40ed9a
// `add $0xc,%esi` then `movl $g_Teams,0x8(%ebp)`; ours the reverse): an
// unsigned k, k in the block, `i = 0` before `k = 0`, `for (k = 0, i = 0`,
// a `while`, `continue`, `s[k++].id`, `if (s)` with the loop's own test of
// n, a local `d = &s[k]` for the memset and the id, a count-down count
// with i. An explicit pointer `t = g_Teams` (in the for or before it)
// moves its store before `push %edi`, also not retail's place.
int SaveTeams(TEAMSAVE *s)
{
    int n;
    int i;
    int k;
    CAITeam *team;

    CompactTeams();
    n = g_NumTeams;
    k = 0;
    if (s && n > 0) {
        for (i = 0; i < n; i++) {
            team = g_Teams[i];
            if (team) {
                memset(&s[k], 0, sizeof(TEAMSAVE));
                s[k].spacing = team->unknown34;
                s[k].formation = team->unknown1c;
                memset(&s[k].flags, 0, sizeof(s[k].flags));
                if (team->unknown24)
                    s[k].flags |= 1;
                if (team->unknown28)
                    s[k].flags |= 2;
                if (team->unknown2c)
                    s[k].flags |= 4;
                if (team->unknown30)
                    s[k].flags |= 8;
                if (team->task)
                    team->task->Save(&s[k].task);
                s[k].id = g_Teams[i]->id;
                k++;
            }
        }
    }
    return n * sizeof(TEAMSAVE);
}

// 0x40ee50: retail sets no result (eax holds what the code left in it,
// and the caller in mapfile.cpp does not use it), thus void.
void LoadTeams(TEAMSAVE *s, unsigned int size)
{
    int n;
    int i;
    OBJECT *obj;
    CAITeam *team;

    if (size % sizeof(TEAMSAVE) == 0) {
        n = size / sizeof(TEAMSAVE);
        for (i = 0; i < g_NumObjects; i++) {
            obj = &g_Objects[i];
            if (obj && obj->info && obj->info->brain && obj->info->brain->team)
                obj->info->brain->team->RemoveBrain(obj->info->brain);
        }
        for (i = 0; i < n; i++) {
            team = GetTeam(s[i].id);
            team->unknown1c = s[i].formation;
            team->unknown34 = s[i].spacing;
            team->unknown24 = s[i].flags & 1;
            team->unknown28 = s[i].flags >> 1 & 1;
            team->unknown2c = s[i].flags >> 2 & 1;
            team->unknown30 = s[i].flags >> 3 & 1;
            team->task = CreateTeamTask(&s[i].task, team);
        }
    }
}

// 0x40ef30: removes the teams with no members. Retail moves the list with
// memcpy on overlapping memory; the inline copy goes forward, thus it
// works.
void CompactTeams(void)
{
    int n = g_NumTeams;
    int i, j;
    CAITeam *team;

    for (i = 0; i < n; i++) {
        team = g_Teams[i];
        if (team->members.empty()) {
            memcpy(&g_Teams[i], &g_Teams[i + 1], (63 - i) * sizeof(CAITeam *));
            n--;
            g_NumTeams--;
            for (j = 0; j < 64; j++) {
                if (g_TeamIndex[j] > i)
                    g_TeamIndex[j]--;
                else if (g_TeamIndex[j] == i)
                    g_TeamIndex[j] = -1;
            }
            i--;
            if (team)
                delete team;
        }
    }
}
