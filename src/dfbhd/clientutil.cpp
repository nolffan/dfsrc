// clientutil.cpp -- handlers of the messages of the server about the
// player: the text of a player, the targets that it has locked, the
// objects that it carries.
// Reconstructed for dfsrc from dfbhd.exe (0x41cb60..0x41d6d0); the
// seventeenth object of the link. The name of the file is ours. Only
// some functions are written.

#include "dfint.h"
#include <stdio.h>
#include <string.h>
#include "object.h"
#include "client.h"
#include "player.h"

extern "C" {
void MsgScores(int from, char *msg);
void MsgSoldier(int from, char *msg);
void MsgPlayerState(int from, char *msg);
void MsgGameOver(int from, char *msg);
extern "C++" void ClearFarp(void);                                    // 0x449410
void PlayMenuSound(DFINT sound);                                  // 0x4be3a0
void InitScoreScroll(void);                                    // 0x51a2b0
void NearestFlagBase(void);                                    // 0x4890f0
void DropObject(OBJECT *obj);                                // 0x43d420
void TakeObject(OBJECT *holder, OBJECT *obj);                // 0x43d310
void FreeObject(OBJECT *obj);                             // 0x4418b0
int FindObjDef(int id);                                      // 0x466cc0
void LoadItem(int item);                                     // 0x43d6a0
OBJINFO *NewObjInfo(OBJECT *obj);                            // 0x416880
int LoadAnimMap(char *name, int magic, struct ANIMOBJ **obj); // 0x413260
void SetModelFns(void *model);                               // 0x414840 (animmap.c)
void NewAnimObj(OBJECT *obj);                             // 0x414960
void TouchObject(OBJECT *obj);                             // 0x441a80
void SetupObject(OBJECT *obj);                             // 0x415740
void SelectSlotWeapon(int n, int unused);                    // 0x489680 (player.cpp)
void PlayerUse(OBJECT *obj, int unknown);                       // 0x489a30
void PickupWeapon(OBJECT *from, OBJECT *to);                   // 0x489a60
void MsgUnknown41d120(int from, int *msg);
void MsgUnlock(int from, int *msg);
void MsgPickUp(int from, int *msg);
void MsgGive(int from, int *msg);
}

#include "blk_client.h"
// The kill list of clientovr.cpp, seen as the score list.
#define g_NumScorePlayers g_7c6570
#define g_ScorePlayers ((SCOREPLAYER *)g_Kills)
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8
extern int g_NumObjects;                                     // 0x683f10
extern int g_NumObjectsB;                                    // 0x70dddc
extern int g_NumObjects2;                                    // 0x683f14
extern int g_GameType;                                       // 0x9f21a4
extern int g_ReplayTime;                                     // 0x9f3740
extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount(void);

extern int g_9f3710;                                         // 0x9f3710
#include "stats.h"                                           // g_GameStats 0x9f72e0
extern int g_a021c4;                                         // 0xa021c4
extern int g_9f2194;                                         // 0x9f2194
extern OBJECT *g_Objects;                                    // 0x715900
extern int g_95b8c4;                                         // 0x95b8c4
extern int g_IsHost;                                         // 0x9f2190

// 0x41cb60: the score list of the server: the players (a player that the
// client does not know is asked for with the message 0x22), then the
// teams.
void MsgScores(int from, char *msg)
{
    char *p;
    int n;
    int i;
    int id;
    int a, b, c;
    PLAYER *pl;
    SCOREPLAYER *e;
    char *q;
    char text[0x200];

    p = msg;
    g_7c6564 = MSGREADU(p, unsigned char);
    n = MSGREADU(p, char);
    if (n > 64)
        n = 64;
    g_NumScorePlayers = 0;
    for (i = 0; i < n; i++) {
        id = MSGREADU(p, char);
        a = MSGREADU(p, short);
        b = MSGREADU(p, short);
        c = MSGREADU(p, short);
        pl = GetPlayer(g_PlayerList, id);
        if (!pl) {
            q = g_Msg.data;
            *q++ = id;
            *q++ = 0x37;
            SendMsgEnd(0x22, q);
        } else {
            e = &g_ScorePlayers[g_NumScorePlayers++];
            if (*pl->text18) {
                sprintf(text, "%s %s", pl->text18, pl->name);
                StrCopy(e->name, text, 0x10);
            } else
                StrCopy(e->name, pl->name, 0x10);
            e->b = b;
            e->c = c;
            e->a = a;
            e->id = id;
        }
    }
    g_ScoreTeams.count = *p;
    p++;
    for (i = 0; i < g_ScoreTeams.count + 1; i++) {
        g_ScoreTeams.teams[i].a = MSGREADU(p, short);
        g_ScoreTeams.teams[i].b = MSGREADU(p, short);
        g_ScoreTeams.teams[i].c = MSGREADU(p, char);
        g_ScoreTeams.teams[i].d = MSGREADU(p, char);
    }
}

// 0x41ccd0: a soldier (or another object with a data block) that the
// server sends. The counts of the three object lists take the id less
// 255 and 1455, one less than the start of the lists (docs/RETAIL_BUGS.md).
void MsgSoldier(int from, char *msg)
{
    char *p;
    short id;
    short def;
    char has;
    unsigned short flags;
    char side;
    int u48;
    char *name;
    unsigned short goal, carrier, attach;
    int x, y, z;
    int yaw, pitch;
    char u16c, u244;
    char i10e, i10a, i10b, i10c, i10d, i10f;
    char u124, u285, u284;
    OBJECT *obj;
    int n;

    p = msg;
    id = MSGREAD(p, short);
    MSGTRACE(p);
    def = MSGREAD(p, short);
    MSGTRACE(p);
    has = MSGREAD(p, char);
    MSGTRACE(p);
    side = MSGREAD(p, char);
    MSGTRACE(p);
    flags = MSGREAD(p, unsigned short);
    MSGTRACE(p);
    u48 = MSGREAD(p, int);
    MSGTRACE(p);
    name = p;
    p += strlen(p) + 1;
    MSGTRACE(p);
    goal = MSGREAD(p, unsigned short);
    MSGTRACE(p);
    carrier = MSGREAD(p, unsigned short);
    MSGTRACE(p);
    attach = MSGREAD(p, unsigned short);
    MSGTRACE(p);
    x = MSGREAD(p, int);
    MSGTRACE(p);
    y = MSGREAD(p, int);
    MSGTRACE(p);
    z = MSGREAD(p, int);
    MSGTRACE(p);
    yaw = MSGREAD(p, short) << 16;
    MSGTRACE(p);
    pitch = MSGREAD(p, short) << 16;
    MSGTRACE(p);
    u16c = MSGREAD(p, char);
    MSGTRACE(p);
    u244 = MSGREAD(p, char);
    MSGTRACE(p);
    i10e = MSGREAD(p, char);
    MSGTRACE(p);
    i10a = MSGREAD(p, char);
    MSGTRACE(p);
    i10b = MSGREAD(p, char);
    MSGTRACE(p);
    i10c = MSGREAD(p, char);
    MSGTRACE(p);
    i10d = MSGREAD(p, char);
    MSGTRACE(p);
    i10f = MSGREAD(p, char);
    MSGTRACE(p);
    p++;
    u124 = MSGREAD(p, char);
    MSGTRACE(p);
    u285 = MSGREAD(p, char);
    MSGTRACE(p);
    u284 = MSGREAD(p, char);
    MSGTRACE(p);
#ifdef DFSRC_MODERN
    // the ids come from the network: an object of the three lists, or the
    // message is ignored (RETAIL_BUGS.md)
    if (id < 0 || id >= 256 + 1200 + 1200)
        return;
    if (goal > 256 + 1200 + 1200)
        goal = 0;
    if (carrier > 256 + 1200 + 1200)
        carrier = 0;
    if (attach > 256 + 1200 + 1200)
        attach = 0;
#endif
    n = id;
    obj = &g_Objects[n];
    FreeObject(obj);
    memset(obj, 0, sizeof(OBJECT));
    if (!has)
        return;
    obj->flags = flags;
    obj->side = side;
    OBJF(obj, int, 0x48) = u48;
    obj->pos.x = x;
    obj->pos.y = y;
    obj->pos.z = z;
    obj->pitch = pitch;
    obj->wantspeed = u16c;
    OBJF(obj, int, 0x244) = u244;
    OBJF(obj, char, 0x124) = u124;
    obj->yaw = yaw;
    OBJF(obj, char, 0x285) = u285;
    OBJF(obj, char, 0x284) = u284;
    obj->used = FindObjDef(def);
    obj->def = &g_ObjDefs[obj->used];
    obj->func22c = OBJF(obj->def, OBJFN, 0x10c);
    obj->func224 = OBJF(obj->def, OBJFN, 0x12c);
    OBJF(obj, OBJFN, 0x228) = OBJF(obj->def, OBJFN, 0x130);
    LoadItem(obj->used);
    obj->model = obj->def->model;
    obj->unknown2c = OBJF(obj->def, int, 0xc0);
    OBJF(obj, int, 0x30) = OBJF(obj->def, int, 0xc4);
    OBJF(obj, int, 0x154) = OBJF(obj->def, int, 0x170);
    obj->health = obj->def->maxhealth;
    if (goal)
        obj->unknown134 = (DFINT)&g_Objects[goal - 1];
    if (carrier)
        obj->carrier = &g_Objects[carrier - 1];
    if (attach)
        obj->attached = &g_Objects[attach - 1];
    OBJF(obj, short, 0xe4) = OBJF(obj->def, short, 0x15e);
    if (obj->def->flags & 0x100000) {
        NewObjInfo(obj);
#ifdef DFSRC_MODERN
        // the name has 0x18 bytes (+0xc8..+0xdf, before the group)
        strncpy(&OBJF(obj, char, 0xc8), name, 0x17);
        OBJF(obj, char, 0xdf) = 0;
#else
        strcpy(&OBJF(obj, char, 0xc8), name);
#endif
        OBJF(obj->info, char, 0x10a) = i10a;
        OBJF(obj->info, char, 0x10b) = i10b;
        OBJF(obj->info, char, 0x10c) = i10c;
        OBJF(obj->info, char, 0x10d) = i10d;
        OBJF(obj->info, char, 0x10e) = i10e;
        OBJF(obj->info, char, 0x10f) = i10f;
    }
    switch (obj->def->category) {
    case 3:
        if (OBJF(obj->def, char, 0x9c)) {
            LoadAnimMap(&OBJF(obj->def, char, 0x9c), 0x2a5a8ead, 0);
            SetModelFns(obj->def->model);
            SetModelFns(OBJF(obj->def, void *, 0xc8));
            NewAnimObj(obj);
        }
        break;
    case 1:
        if (OBJF(obj->def, char, 0x9c)) {
            LoadAnimMap(&OBJF(obj->def, char, 0x9c), 0x2a5a8ead, 0);
            SetModelFns(obj->def->model);
            NewAnimObj(obj);
        }
        break;
    }
    TouchObject(obj);
#ifdef DFSRC_MODERN
    // the lists start at 256 and 1456 (AllocObjects); retail takes
    // 255 and 1455 (RETAIL_BUGS.md)
    if (id < 0x100) {
        if (n >= g_NumObjects)
            g_NumObjects = n + 1;
    } else if (id < 0x5b0) {
        if (n - 0x100 >= g_NumObjectsB)
            g_NumObjectsB = n - 0xff;
    } else if (id < 0xa60) {
        if (n - 0x5b0 >= g_NumObjects2)
            g_NumObjects2 = n - 0x5af;
    }
#else
    if (id < 0xff) {
        if (n >= g_NumObjects)
            g_NumObjects = n + 1;
    } else if (id < 0x5af) {
        if (n - 0xff >= g_NumObjectsB)
            g_NumObjectsB = n - 0xfe;
    } else if (id < 0xa5f) {
        if (n - 0x5af >= g_NumObjects2)
            g_NumObjects2 = n - 0x5ae;
    }
#endif
    SetupObject(obj);
    if (OBJF(obj->def, OBJFN1, 0x11c))
        OBJF(obj->def, OBJFN1, 0x11c)(obj);
}

// 0x41d120
void MsgUnknown41d120(int from, int *msg)
{
    if (!g_IsHost)
        g_95b8c4 = *msg;
}

// 0x41d140: the state of the player that the server sends: the counters,
// the flags, the health, the state of the game, the object that holds the
// player.
void MsgPlayerState(int from, char *msg)
{
    char *p;
    unsigned char flags;
    unsigned short holder;
    unsigned char s2;
    unsigned char s3;
    unsigned char s1;
    unsigned char sc1;
    short health;
    short mana;
    int t;
    OBJECT *obj;

#ifdef DFSRC_NOASM
    ;
#else
    __asm nop;                  // retail: the registers saved first, then a nop
#endif
    p = msg;
    g_ClientCounts.a = MSGREAD(p, int);
    g_ClientCounts.b = MSGREAD(p, int);
    g_ClientCounts.c = MSGREAD(p, int);
    flags = MSGREAD(p, unsigned char);
    holder = MSGREAD(p, unsigned short);
    MSGREAD(p, char);
    MSGREAD(p, char);
    s2 = MSGREAD(p, unsigned char);
    s3 = MSGREAD(p, unsigned char);
    s1 = MSGREAD(p, unsigned char);
    sc1 = MSGREAD(p, unsigned char);
    health = MSGREAD(p, short);
    mana = MSGREAD(p, short);
    t = MSGREAD(p, short);
    MSGTRACE(p);
    if (flags & 4) {
        g_GameState2 = s2;
        g_GameState4 = 0;
        g_GameState3 = s3 & 0x7f;
        g_GameState1 = s1;
    } else {
        g_GameState2 = 0;
        g_GameState4 = s2;
        g_GameState1 = 0;
    }
    g_Score1 = sc1 << 6;
    g_Score2 = health;
    g_Score3 = mana;
    if (g_PlayerState.player) {
        g_PlayerState.player->flags &= ~0xff;
        g_PlayerState.player->flags |= flags;
        g_PlayerState.player->health = health;
        OBJF(g_PlayerState.player, short, 0xe4) = mana;
        if (!holder || !(obj = &g_Objects[holder - 1])->def)
            obj = 0;
        if (obj && !g_PlayerState.player->holder && (g_GameType == 7 || g_GameType == 8))
            NearestFlagBase();
        if (g_PlayerState.player->holder != obj) {
            if (g_PlayerState.player->holder)
                DropObject(g_PlayerState.player);
            if (obj)
                TakeObject(g_PlayerState.player, obj);
        }
    }
    if (!g_IsHost) {
        if (t < 0)
            g_ReplayTime = -1;
        else
            g_ReplayTime = t * 62;
    }
}

// 0x41d320: the end of the game: the winner, the names, the statistics.
void MsgGameOver(int from, char *msg)
{
    char *p;

    if (!g_IsHost)
        g_9f3710 = 1;
    p = msg;
    g_GameOver.winner = MSGREAD(p, char);
    g_GameOver.unknown0c = MSGREAD(p, short);
    g_GameOver.unknown10 = MSGREAD(p, short);
    g_GameOver.side = MSGREAD(p, char);
    g_GameOver.unknown18 = MSGREAD(p, char);
    p += ReadText(g_GameOver.name1, p, 0x10);
    p += ReadText(g_GameOver.name2, p, 0x10);
    g_GameOver.unknown3c = MSGREAD(p, char);
    g_GameOver.stats1[0] = MSGREAD(p, short);
    g_GameOver.stats1[1] = MSGREAD(p, short);
    g_GameOver.stats1[2] = MSGREAD(p, short);
    g_GameOver.stats1[3] = MSGREAD(p, short);
    g_GameOver.stats1[4] = MSGREAD(p, short);
    g_GameOver.stats1[5] = MSGREAD(p, short);
    g_GameOver.stats1[6] = MSGREAD(p, short);
    g_GameOver.stats1[7] = MSGREAD(p, short);
    g_GameOver.stats1[8] = MSGREAD(p, short);
    g_GameOver.stats1[9] = MSGREAD(p, short);
    g_GameOver.stats1[10] = MSGREAD(p, short);
    g_GameOver.stats1[11] = MSGREAD(p, short);
    g_GameOver.stats1[12] = MSGREAD(p, short);
    g_GameOver.stats1[13] = MSGREAD(p, short);
    g_GameOver.stats1[14] = MSGREAD(p, short);
    g_GameOver.stats1[15] = MSGREAD(p, short);
    g_GameOver.stats1[16] = MSGREAD(p, short);
    g_GameOver.stats2[0] = MSGREAD(p, short);
    g_GameOver.stats2[1] = MSGREAD(p, short);
    g_GameOver.stats2[2] = MSGREAD(p, short);
    g_GameOver.stats2[3] = MSGREAD(p, short);
    g_GameOver.stats2[4] = MSGREAD(p, short);
    g_GameOver.stats2[5] = MSGREAD(p, short);
    g_GameOver.stats2[6] = MSGREAD(p, short);
    g_GameOver.stats2[7] = MSGREAD(p, short);
    g_GameOver.stats2[8] = MSGREAD(p, short);
    g_GameOver.stats2[9] = MSGREAD(p, short);
    g_GameOver.stats2[10] = MSGREAD(p, short);
    g_GameOver.stats2[11] = MSGREAD(p, short);
    g_GameOver.unknownd8 = MSGREAD(p, short);
    MSGTRACE(p);
    g_GameOver.side = g_GameOver.unknown3c;
    ClearFarp();
    if (g_GameOver.winner == g_GameOver.side)
        PlayMenuSound(g_a021c4);
    g_GameOver.unknown00 = 0;
    g_GameOver.time = GetTickCount();
    g_GameStats.winner = g_GameOver.winner;
    g_GameStats.bluescore = g_GameOver.unknown0c;
    g_GameStats.redscore = g_GameOver.unknown10;
    g_GameStats.numplayers = 0;
    InitScoreScroll();
    if (g_9f2194) {
        char *q = g_Msg.data;

        *(short *)q = 0;
        q += sizeof(short);
        SendMsgEnd(0x2b, q);
    }
}

// 0x41d600: the server ends the lock of the player on a target.
void MsgUnlock(int from, int *msg)
{
    char *p = (char *)msg;
    int a = MSGREAD(p, int);
    int target = MSGREAD(p, int);

    MSGTRACE(p);
    if (target && OBJF(g_PlayerState.player, int, 0x110) == target) {
        SelectSlotWeapon(a, 0);
        OBJF(g_PlayerState.player, int, 0x110) = 0;
        OBJF(g_PlayerState.player, int, 0x10c) = 0;
    }
}

// 0x41d650
void MsgPickUp(int from, int *msg)
{
    OBJECT *obj = &g_Objects[*msg];

    if ((obj->flags & 1) && (obj->flags & 4) && !g_7c7230)
        PlayerUse(obj, 0);
}

// 0x41d690
void MsgGive(int from, int *msg)
{
    char *p = (char *)msg;
    int a = MSGREAD(p, int);
    int b = MSGREAD(p, int);
    MSGTRACE(p);

    PickupWeapon(&g_Objects[a], &g_Objects[b]);
}
