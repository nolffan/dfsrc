// server.cpp -- the game server: the keys of the session, a list of
// names with values, the requests of the clients and the checks of the
// players (the CRC checks, the speed hack), the bans.
// Reconstructed for dfsrc from dfbhd.exe (0x4991e0..0x4a3320). The name
// of the file is ours.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "server.h"

extern "C" {
void NameListNew(int max);
void NameListAdd(char *name, int value);
void NameListFind(char *name);
void NameListNext(char *name, int *value);
}

// The keys of the session (0x20 bytes): the last six random keys.
struct SVRKEYS {
    unsigned int keys[6];                       // +0x00
    int index;                                  // +0x18
    unsigned int count;                         // +0x1c

    SVRKEYS()
    {
        memset(this, 0, sizeof(*this));
        Reset();
    }
    void Reset(void)
    {
        memset(keys, 0, sizeof(keys));
        count = 0;
        index = 0;
        Add(NewKey());
    }
    static unsigned int NewKey(void)
    {
        unsigned int key = GetTickCount();

        key += rand();
        return (key & 0xffffff) + 0x1000000;
    }
    void Add(unsigned int key)
    {
        keys[index] = key;
        if (count < 6)
            count++;
    }
};

// 0x4991e0
SVRKEYS g_ServerKeys;                                        // 0x9eaa10

// An entry of the list of names (0x24 bytes).
struct NAMEENTRY {
    char name[32];
    int value;                                  // +0x20
};

// A list of names with a value (in one block with the entries).
struct NAMELIST {
    NAMEENTRY *entries;                         // +0x00
    int count;                                  // +0x04
    int max;                                    // +0x08
    int cur;                                    // +0x0c, of NameListNext
};

NAMELIST *g_NameList;                                        // 0x9ed5f8

// 0x499240: a new list for max names.
void NameListNew(int max)
{
    NAMELIST *list;
    int size;

    if (g_NameList) {
        free(g_NameList);
        g_NameList = 0;
    }
    if (max < 1)
        max = 1;
    size = max * sizeof(NAMEENTRY) + sizeof(NAMELIST);
    list = (NAMELIST *)malloc(size);
    if (!list)
        return;
    memset(list, 0, size);
    list->entries = (NAMEENTRY *)(list + 1);
    list->max = max;
    list->count = 0;
    list->cur = -1;
    g_NameList = list;
}

// A copy of a text of at most size characters with its end.
static inline void CopyText(char *d, char *s, int size)
{
    if (d) {
        while (size > 1 && *s) {
            *d++ = *s++;
            size--;
        }
        *d = 0;
    }
}

// 0x4992c0: adds a name and its value to the list.
void NameListAdd(char *name, int value)
{
    NAMEENTRY *e;

    if (!name || !g_NameList || g_NameList->count >= g_NameList->max)
        return;
    e = &g_NameList->entries[g_NameList->count++];
    CopyText(e->name, name, 32);
    e->value = value;
}

// 0x499320: the next name of NameListNext is name.
void NameListFind(char *name)
{
    NAMEENTRY *e;
    int i;

    if (!g_NameList)
        return;
    g_NameList->cur = -1;
    if (!name)
        return;
    for (i = 0, e = g_NameList->entries; i < g_NameList->max; e++, i++)
        if (!_stricmp(e->name, name)) {
            g_NameList->cur = i;
            return;
        }
}

// 0x499380: the next name of the list and its value, from the first
// after the last.
void NameListNext(char *name, int *value)
{
    NAMEENTRY *e;

    if (!g_NameList || !g_NameList->count)
        return;
    if (++g_NameList->cur >= g_NameList->count)
        g_NameList->cur = 0;
    e = &g_NameList->entries[g_NameList->cur];
    strcpy(name, e->name);
    *value = e->value;
}

extern "C" {
void Unknown485b30(int a, int b, int c);                     // 0x485b30
}

extern int g_9ed5d8;                                         // 0x9ed5d8
extern int g_9ed5dc;                                         // 0x9ed5dc

int g_SendFlags;                                             // 0x9e4798
SVRPLAYER *g_SendPlayer;                                     // 0x9e479c
int g_SendTeam;                                              // 0x9e47a0
int g_SendMaskIndex;                                         // 0x9e47a4
unsigned char g_SendMask;                                    // 0x9e47a8
int g_SendKey;                                               // 0x9e47ac
MSGBUF g_ServerMsg;                                          // 0x9e47b0

// Sends the message of the server to the player pl only.
inline void SendToPlayer(SVRPLAYER *pl, int type, void *end)
{
    g_ServerMsg.len = (char *)end - g_ServerMsg.data;
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    ServerSend(type, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x499c50: the player waits (state 4).
void ServerPlayerWait(SVRPLAYER *pl)
{
    if (pl->state != 1)
        SetPlayerState(pl, 4);
}

// 0x499c70: the player waits for the server (state 6): it gets the time
// of the server (message 0x14).
void ServerPlayerSync(SVRPLAYER *pl)
{
    int *p;

    if (pl->state == 1)
        return;
    SetPlayerState(pl, 6);
    p = (int *)g_ServerMsg.data;
    *p++ = GetTickCount();
    SendToPlayer(pl, 0x14, p);
    pl->unknown68f2 = 0;
}

// 0x499cd0: the request of a player to join: its name and three values.
void ServerJoinRequest(SVRPLAYER *pl, char *msg)
{
    int *p;
    int a, b, c;

    if (pl->state == 8 || !pl->obj)
        return;
    p = (int *)(msg + strlen(msg) + 1);
    a = *p++;
    b = *p++;
    c = *p++;
    ServerJoin(pl, msg, a, b, c);
}

// 0x499d20
void Unknown499d20(int a, int b, int c)
{
    Unknown485b30(a, b, c);
}

// 0x499d40: 1 if the player can do the action of the time t.
int ServerPlayerReady(SVRPLAYER *pl, int t)
{
    if (!pl)
        return 0;
    if (!t)
        return 0;
    if (!pl->unknownade08) {
        if (!pl->unknownaddf4)
            return 0;
        if (GetTickCount() - pl->unknownaddf4 < 500)
            return 0;
    } else {
        if (!pl->unknownade00)
            return 0;
        if (t <= pl->unknownade00)
            return 0;
    }
    return 1;
}

extern "C" {
int CharAttrCheck(char id, int crc);                         // 0x419130
void ServerLogLine(char *text);                              // 0x499080
int Unknown485a40(int a, char *buf, int size, int b, int *len); // 0x485a40
int ReadBytes(void *dst, char *src, int n);                  // 0x422ca0
void ReloadWeapon(OBJECT *obj, int n);                       // 0x4c9e10
}

extern int g_7c72cc;                                         // 0x7c72cc
extern int g_Multiplayer;                                    // 0x9f2188
extern char g_LogText[];                                     // 0x9ea80c
extern OBJECT *g_Player;                                     // 0x96c290
extern CPtrArray g_ServerLinks2;                             // 0x9eab08
extern CLock g_ServerLock;                                   // 0x9eaad0
extern CLock g_ServerLock2;                                  // 0x9ea7b8
extern char g_Session[0xb0];                                 // 0x9fb150
extern int g_9f217c;                                         // 0x9f217c
extern int g_9f2198;                                         // 0x9f2198
extern int g_9f21b4;                                         // 0x9f21b4
extern int g_9f21b8;                                         // 0x9f21b8
extern int g_9f219c;                                         // 0x9f219c
extern int g_9f21a4;                                         // 0x9f21a4
extern int g_9f21a8;                                         // 0x9f21a8
extern int g_9f21ac;                                         // 0x9f21ac
extern int g_9f21bc;                                         // 0x9f21bc
extern int g_9f21d0;                                         // 0x9f21d0
extern int g_9f21d4;                                         // 0x9f21d4
extern int g_9f21d8;                                         // 0x9f21d8
extern int g_9f22b0;                                         // 0x9f22b0
extern int g_9f22b4;                                         // 0x9f22b4
extern int g_9f22b8;                                         // 0x9f22b8
extern int g_9f22bc;                                         // 0x9f22bc
extern int g_9f22c0;                                         // 0x9f22c0
extern int g_9f22c4;                                         // 0x9f22c4
extern int g_9f22c8;                                         // 0x9f22c8
extern int g_NumObjects;                                     // 0x683f10

// The score of the game (0xa033c8).
class CScore {
public:
    void Update(void);                          // 0x4c2250
    int Build(char *buf, int size, int *len);   // 0x4c2550
};

extern SVRTEAM g_Teams[70];                                  // 0x9e06b8 (srvgame.cpp)
extern int g_GameType;                                       // 0x9f21a4
extern int g_CheckTurn;                                      // 0x9ed62c (units.cpp)
extern "C" int RandomB(void);                                // 0x55e780 (fixmath.cpp)
extern "C" WEAPONDEF *WeaponDef(int i);                      // 0x4cab90 (weapon.cpp)
extern CScore g_Score;                                       // 0xa033c8
extern int g_Replay;                                         // 0x9f2190
extern int g_9dae04;                                         // 0x9dae04

// An artillery strike that a player called (0x10 bytes).
struct STRIKE {
    OBJECT *obj;                                // +0x00, of the player
    int x;                                      // +0x04
    int z;                                      // +0x08
    int time;                                   // +0x0c, > 0: in use
};

STRIKE g_Strikes[16];                                        // 0x9ddcc8
int g_TargetX;                                               // 0x9dddc8
int g_TargetZ;                                               // 0x9dddcc
int g_TargetTime;                                            // 0x9dddd0
int g_StrikesLeft;                                           // 0x9dddd4

// 0x49a2f0: the text of a player after its ':' to out, and to out2 with
// the name of the player before it.
void ServerPlayerText(SVRPLAYER *pl, char *text, char *out, int n, char *out2, int n2)
{
    char *p;

    for (p = text; *p != ':' && *p; p++)
        ;
    if (*p == ':')
        p++;
    else
        p = text;
    if (out && n > 1) {
        *out = 0;
        StrCat(out, p, n);
    }
    if (out2 && n2 > 1) {
        *out2 = 0;
        StrCat(out2, pl->name, n2);
        StrCat(out2, ": ", n2);
        StrCat(out2, p, n2);
    }
}

// 0x49aa00: adds the text s to the buffer b; returns where it is.
char *TextBufAdd(TEXTBUF *b, char *s)
{
    char *p = b->cur;
    int n = b->end - b->cur;

    if (n <= 0)
        return p;
    if (s)
        StrCopy(b->cur, s, n);
    else
        *b->cur = 0;
    b->cur += strlen(b->cur) + 1;
    return p;
}

// 0x49aa60: the respawn record of a player starts again at its place.
void ServerSpawnReset(SVRPLAYER *pl, int *msg)
{
    int n = *msg;

    pl->unknownada30 = 0;
    memset(pl->spawnrec, 0, sizeof(pl->spawnrec));
    pl->spawnrec[0].x = pl->spawn.x;
    pl->spawnrec[0].y = pl->spawn.y;
    pl->spawnrec[0].z = pl->spawn.z;
    pl->spawnnext = 1;
    pl->unknownaf28c = 0;
    pl->obj->pos.x = pl->spawn.x;
    pl->obj->pos.y = pl->spawn.y;
    pl->obj->pos.z = pl->spawn.z;
    pl->unknownaf29c = 0;
    pl->unknownaf298 = 0;
    pl->unknownaf2a0 = 0;
    pl->unknownaf290 = g_7c72cc;
    pl->unknownaf294 = 1;
    pl->unknownaf2a4 = 0;
    pl->unknownaf2a5 = 0;
    if (n) {
        pl->spawnrec[0].n = n - 1;
        pl->unknownaf2a8 = n - 1;
    } else {
        pl->spawnrec[0].n = 0;
        pl->unknownaf2a8 = 0;
    }
}

// 0x49ab40: a player asks to respawn (at the vehicle id, or 0).
void ServerRespawnRequest(SVRPLAYER *pl, unsigned short *msg)
{
    OBJECT *me = pl->obj;
    int id = *msg;
    OBJECT *obj;

    if (!me) {
        sprintf(g_LogText, "server_ProcessClientRequestRespawn (): Restart, dcb == NULL, ID: %i!", pl->netid);
        ServerLogLine(g_LogText);
        return;
    }
    if (id > 0) {
        if (pl->unknownada44 || pl->unknown74 || id > 0xa5f)
            return;
        obj = &g_Objects[id];
        if (!obj->def || !(obj->def->flags & 0x40000) || obj->side != me->side || !obj)
            return;
    }
    if (me->flags & 4) {
        if (!pl->unknown70)
            ServerRespawn(pl, id);
    } else if (!g_Multiplayer)
        ServerRespawn(pl, id);
}

// 0x49ac00: a player asks for the object id (message 0x13).
void ServerObjectRequest(SVRPLAYER *pl, short *msg)
{
    int id = *msg;
    OBJECT *obj;

    if (id < 0 || id > 0x5b0 || !pl->obj)
        return;
    obj = &g_Objects[id];
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    g_ServerMsg.len = BuildObject(g_ServerMsg.data, sizeof(g_ServerMsg.data), pl, obj);
    ServerSend(0x13, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x49ac70: a player calls an artillery strike at its place; the answer
// (message 0x1f) is 1 if a strike was free.
void ServerArtyRequest(SVRPLAYER *pl)
{
    char *p;
    int i;

    if (g_StrikesLeft > 0)
        for (i = 0; i < 16; i++)
            if (g_Strikes[i].time <= 0) {
                g_Strikes[i].time = 0x500;
                g_Strikes[i].obj = pl->obj;
                g_Strikes[i].x = pl->obj->pos.x;
                g_Strikes[i].z = pl->obj->pos.y;
                g_StrikesLeft--;
                p = g_ServerMsg.data;
                *p++ = 1;
                SendToPlayer(pl, 0x1f, p);
                return;
            }
    p = g_ServerMsg.data;
    *p++ = 0;
    SendToPlayer(pl, 0x1f, p);
}

// 0x49b450: the animation of the soldier of a player (message 0x39 to
// the players in the states 8, 9).
void ServerPlayerAnim(SVRPLAYER *pl, char *msg)
{
    short *p;
    short anim;

    if (!g_Replay || !pl->obj)
        return;
    anim = *(short *)msg;
    g_SendFlags = SEND_STATE89;
    p = (short *)g_ServerMsg.data;
    *p++ = OBJINDEX(pl->obj);
    *p++ = anim;
    g_ServerMsg.len = (char *)p - g_ServerMsg.data;
    ServerSend(0x39, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x49b4c0: the check of the class of the soldier of a player.
void ServerCharCheck(SVRPLAYER *pl)
{
    CharAttrCheck(pl->charid, pl->charcrc);
    pl->unknownad9f8 = 0;
}

// 0x49b4f0: the class of the soldier of a player.
void ServerSetChar(SVRPLAYER *pl, char *msg)
{
    int id;
    OBJECT *obj;

    if (!g_Replay)
        return;
    obj = pl->obj;
    id = MSGREAD(msg, int);
    if ((obj->flags & 0x1000000) || g_9dae04) {
        pl->charid = id;
        OBJ_FIELD(obj, int, 0x244) = id;
    }
}

// 0x49b6b0: the target of the artillery.
void ServerSetTarget(SVRPLAYER *pl, char *msg)
{
    int x = MSGREAD(msg, short);
    int z = *(short *)msg;

    g_TargetX = x << 16;
    g_TargetZ = z << 16;
    g_TargetTime = 0x40;
}

// 0x49b6e0: an emote of a player (message 0x29, once).
void ServerPlayerEmote(SVRPLAYER *pl, char *msg)
{
    char m[2];
    OBJECT *obj = pl->obj;

    if (!obj || (obj->flags & 4) || pl->unknown80)
        return;
    memset(m, 0, sizeof(m));
    m[0] = *msg;
    m[1] = (char)OBJINDEX(obj);
    g_SendFlags = SEND_STATE89;
    ServerSend(0x29, 0, 0, m, 2);
    pl->unknown80 = 2;
}

// Sends the message of the server of length len to the player pl only.
inline void SendLenToPlayer(SVRPLAYER *pl, int type)
{
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    ServerSend(type, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x49c020: a player asks for the information of the player msg[0]
// (message 0x43).
void ServerPlayerInfoRequest(SVRPLAYER *pl, char *msg)
{
    char c = MSGREAD(msg, char);
    unsigned char a = MSGREAD(msg, unsigned char);
    int i = c;
    SVRPLAYER *other;

    if (i < 0 || i >= g_Server->count)
        return;
    other = &g_Server->players[i];
    if (!other)
        return;
    g_ServerMsg.len = BuildPlayerInfo(g_ServerMsg.data, sizeof(g_ServerMsg.data), other, a);
    SendLenToPlayer(pl, 0x43);
}

// 0x49c0a0: the state of the game to the player pl (message 0x49).
void ServerSendState(SVRPLAYER *pl)
{
    g_ServerMsg.len = BuildState(g_ServerMsg.data, sizeof(g_ServerMsg.data), pl, 1);
    SendLenToPlayer(pl, 0x49);
}

// 0x49c0f0
void ServerCommand2(SVRPLAYER *pl, char *msg)
{
    ServerCommand(pl, msg);
}

// 0x49c110: a message about the weapon of an object (message 0x46 to the
// players in the states 8, 9); the replay reloads it.
void ServerWeaponMsg(SVRPLAYER *pl, char *msg, int len)
{
    struct {
        unsigned short obj;
        unsigned char weapon;
    } m;
    OBJECT *obj;

    ReadBytes(&m, msg, 3);
    obj = &g_Objects[m.obj];
    if (!obj || !obj->def)
        return;
    g_SendFlags = SEND_STATE89;
    ServerSend(0x46, 1, -1, &m, len);
    if (g_Replay && g_Player != pl->obj)
        ReloadWeapon(obj, m.weapon);
}

// 0x49c1a0: a player asks for a sound (message 0x4b to the players in
// the states 8, 9 and to pl).
void ServerSoundRequest(SVRPLAYER *pl, char *msg)
{
    int a = MSGREAD(msg, int);
    int b = MSGREAD(msg, int);
    int c = MSGREAD(msg, short);

    g_ServerMsg.len = BuildObjectRange(g_ServerMsg.data, sizeof(g_ServerMsg.data), a, b, c);
    if (g_ServerMsg.len > 0) {
        g_SendFlags = SEND_PLAYER | SEND_STATE89;
        g_SendPlayer = pl;
        ServerSend(0x4b, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// 0x49c200: a player asks for the object of the link id (message 0x4e).
void ServerLinkRequest(SVRPLAYER *pl, unsigned short *msg)
{
    int id = *msg;
    OBJECT *obj;
    char *p;

    if (g_ServerLinks2.Get(id, (void **)&obj) < 0 || !obj)
        return;
    p = g_ServerMsg.data;
    *(unsigned short *)p = id;
    p += 2;
    *(unsigned short *)p = OBJINDEX(obj);
    p += 2;
    *p++ = obj->side;
    g_ServerMsg.len = p - g_ServerMsg.data;
    if (g_ServerMsg.len > 0) {
        g_SendFlags = SEND_PLAYER | SEND_STATE89;
        g_SendPlayer = pl;
        ServerSend(0x4e, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// 0x49c290: a player asks for a block of the data of the server (message
// 0x53).
void ServerBlockRequest(SVRPLAYER *pl, unsigned short *msg)
{
    g_ServerMsg.len = BuildBlock(g_ServerMsg.data, sizeof(g_ServerMsg.data), *msg);
    if (g_ServerMsg.len > 0)
        SendLenToPlayer(pl, 0x53);
}

// 0x49c470: the score of the game to the player pl (message 0x55).
void ServerScoreRequest(SVRPLAYER *pl)
{
    int len;
    int n;

    g_Score.Update();
    n = g_Score.Build(g_ServerMsg.data, sizeof(g_ServerMsg.data), &len) < 0 ? 0 : len;
    g_ServerMsg.len = n;
    if (n > 0)
        SendLenToPlayer(pl, 0x55);
}

// 0x49c4e0: the numbers of the free objects to the player pl (message
// 0x5a).
void ServerFreeObjects(SVRPLAYER *pl)
{
    char *p = g_ServerMsg.data;
    char *end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
    int i;

    for (i = 0; i < g_NumObjects; i++)
        if (!g_Objects[i].used)
            PutShort(p, end, i);
    g_ServerMsg.len = p - g_ServerMsg.data;
    SendLenToPlayer(pl, 0x5a);
}

// 0x49c560: a player asks for the data of the server from msg[1] (if its
// key msg[0] is the current one; message 0x5d).
void ServerDataRequest(SVRPLAYER *pl, char *msg)
{
    int key, from;

    int *p = (int *)msg;

    key = *p++;
    from = *p++;

    if (key != g_9ed5d8)
        from = 0;
    g_ServerMsg.len = BuildData(g_ServerMsg.data, sizeof(g_ServerMsg.data), from);
    if (g_ServerMsg.len > 0)
        SendLenToPlayer(pl, 0x5d);
}

// 0x49c5c0
void ServerPlayerTime(SVRPLAYER *pl, int *msg)
{
    int t = *msg;

    if (pl->unknownade08 && t >= pl->unknownaddf8 && t >= pl->unknownade04)
        pl->unknownade04 = t;
}

// 0x49c5f0: the text of a player (at most 0x33 characters).
void ServerPlayerTextMsg(SVRPLAYER *pl, char *msg, int len)
{
    char *end = msg + len;

    pl->textlen = 0;
    while (end - msg > 0) {
        msg++;
        if (pl->textlen < 0x33) {
            pl->text[pl->textlen] = msg[-1];
            pl->textlen++;
        }
    }
}

// 0x49c640
void ServerPlayerTime2(SVRPLAYER *pl, int *msg)
{
    int end = *msg + 15;
    int t = pl->unknownade00;

    if (t && *msg >= t && end > t) {
        pl->unknownade0a = 1;
        pl->unknownade00 = end;
    }
}

// 0x49c680: a player asks for the session from msg[1] (if its key msg[0]
// is the current one; message 0x61).
void ServerSessionRequest(SVRPLAYER *pl, char *msg)
{
    int key, from;

    int *p = (int *)msg;

    key = *p++;
    from = *p++;

    if (key != g_9ed5dc)
        from = 0;
    g_ServerMsg.len = BuildSession(g_ServerMsg.data, sizeof(g_ServerMsg.data), from);
    if (g_ServerMsg.len > 0)
        SendLenToPlayer(pl, 0x61);
}

// 0x49d4c0: an empty message 0x59 to the player pl.
void ServerSendEmpty59(SVRPLAYER *pl)
{
    char *p = g_ServerMsg.data;
    char *end = g_ServerMsg.data + sizeof(g_ServerMsg.data);

    if (p < end) {
    }
    SendToPlayer(pl, 0x59, p);
}

// 0x49d870: the message of an id and three flags.
int BuildPlayerFlags(char *buf, int size, short id, char a, char b, char c)
{
    char *p = buf;
    char *end = buf + size;

    PutShort(p, end, id);
    PutChar(p, end, a);
    PutChar(p, end, b);
    PutChar(p, end, c);
    return p - buf;
}

// 0x49db60: the message of a place, a value and the name of rec.
int BuildNamed(char *buf, int size, int *v, short s, char *rec)
{
    char *p = buf;
    char *end = buf + size;

    PutInt(p, end, v[0]);
    PutInt(p, end, v[1]);
    PutInt(p, end, v[2]);
    PutShort(p, end, s);
    PutText(p, end, rec + 4);
    return p - buf;
}

// 0x49e130: a coded block (Unknown485a40) as the message.
int BuildCoded(char *buf, int size, int a, int b)
{
    char *p = buf;
    char *end = buf + size;
    char tmp[0x400];
    int len;

    if (Unknown485a40(a, tmp, sizeof(tmp), b, &len) >= 0 && end - p >= len) {
        memcpy(p, tmp, len);
        p += len;
    }
    return p - buf;
}

// 0x49e260: the message of a text, a place and a value.
int BuildTextPlace(char *buf, int size, char *text, int x, int y, int z, short s)
{
    char *p = buf;
    char *end = buf + size;

    PutText(p, end, text);
    PutInt(p, end, x);
    PutInt(p, end, y);
    PutInt(p, end, z);
    PutShort(p, end, s);
    return p - buf;
}

// 0x49e2e0: the message of an object, a value and the place of the
// object.
int BuildObjectPlace(char *buf, int size, OBJECT *obj, short s)
{
    char *p = buf;
    char *end = buf + size;

    PutShort(p, end, OBJINDEX(obj));
    PutShort(p, end, s);
    PutInt(p, end, obj->pos.x);
    PutInt(p, end, obj->pos.y);
    PutInt(p, end, obj->pos.z);
    PutInt(p, end, obj->angle.x);
    PutInt(p, end, obj->angle.y);
    PutInt(p, end, obj->angle.z);
    return p - buf;
}

// 0x49f920: the message of an object and four flags.
int BuildObjFlags(char *buf, int size, OBJECT *obj, char a, char b, char c, char d)
{
    char *p = buf;
    char *end = buf + size;

    PutShort(p, end, OBJINDEX(obj));
    PutChar(p, end, a);
    PutChar(p, end, b);
    PutChar(p, end, c);
    PutChar(p, end, d);
    return p - buf;
}

// 0x49fa60: the id and the score of each player in the game.
int BuildScores(char *buf, int size)
{
    char *p = buf;
    char *end = buf + size;
    SVRPLAYER *pl;
    int i;

    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
        if (pl->used && pl->state == 8) {
            PutChar(p, end, (char)pl->id);
            PutShort(p, end, pl->score);
        }
    return p - buf;
}

// 0x49fad0: the data of the server (g_ServerLock2) from from, at most
// 200 bytes.
int BuildData(char *buf, int size, int from)
{
    char *p = buf;
    char *end = buf + size;
    int n;

    if (from < 0)
        from = 0;
    else if (from > g_ServerLock2.Length())
        from = g_ServerLock2.Length();
    n = g_ServerLock2.Length() - from;
    if (n > 200)
        n = 200;
    PutInt(p, end, g_9ed5d8);
    PutInt(p, end, g_ServerLock2.Length());
    PutInt(p, end, from);
    if (n > 0 && end - p >= n) {
        memcpy(p, g_ServerLock2.Data() + from, n);
        p += n;
    }
    return p - buf;
}

// 0x49fbb0: the description of the session from from, at most 200 bytes.
int BuildSession(char *buf, int size, int from)
{
    char *p = buf;
    char *end = buf + size;
    int n;

    if (from < 0)
        from = 0;
    else if ((unsigned int)from > sizeof(g_Session))
        from = sizeof(g_Session);
    n = sizeof(g_Session) - from;
    if (n > 200)
        n = 200;
    PutInt(p, end, g_9ed5dc);
    PutInt(p, end, sizeof(g_Session));
    PutInt(p, end, from);
    if (n > 0 && end - p >= n) {
        memcpy(p, (char *)&g_Session + from, n);
        p += n;
    }
    return p - buf;
}

// 0x49fc50: the time, two values and random bytes to the length n.
int BuildRandom(char *buf, int size, int unused, int a, int n, int b)
{
    char *p = buf;
    char *end = buf + size;
    int i;

    PutInt(p, end, GetTickCount());
    PutInt(p, end, a);
    PutInt(p, end, b);
    if (p - buf < n)
        for (i = n - (p - buf); i; i--)
            PutChar(p, end, rand() >> 3);
    return p - buf;
}

// 0x49e1a0: the message of a record (0x29 bytes).
int BuildRecord(char *buf, int size, char *rec)
{
    char *p = buf;
    char *end = buf + size;

    PutChar(p, end, OBJ_FIELD(rec, char, 0x26));
    PutChar(p, end, OBJ_FIELD(rec, char, 0x1c));
    PutInt(p, end, OBJ_FIELD(rec, int, 0x20));
    PutInt(p, end, OBJ_FIELD(rec, int, 0x08));
    PutInt(p, end, OBJ_FIELD(rec, int, 0x0c));
    PutInt(p, end, OBJ_FIELD(rec, int, 0x10));
    PutShort(p, end, OBJ_FIELD(rec, int, 0x14) >> 16);
    PutShort(p, end, OBJ_FIELD(rec, int, 0x18) >> 16);
    PutShort(p, end, OBJ_FIELD(rec, short, 0x04));
    PutShort(p, end, OBJ_FIELD(rec, short, 0x24));
    PutChar(p, end, OBJ_FIELD(rec, char, 0x27));
    PutChar(p, end, OBJ_FIELD(rec, char, 0x28));
    return p - buf;
}

// 0x49ed10: the message of three flags and a place (16.16, as shorts).
int BuildFlagsPlace(char *buf, int size, char a, char b, char c, int x, int z)
{
    char *p = buf;
    char *end = buf + size;

    PutChar(p, end, a);
    PutChar(p, end, b);
    PutChar(p, end, c);
    PutShort(p, end, x >> 16);
    PutShort(p, end, z >> 16);
    return p - buf;
}

// 0x49ed70: the message of n and, if n > 0, four values of the player pl,
// its id and the number of the players.
int BuildPlayerPlace(char *buf, int size, int n, SVRPLAYER *pl)
{
    char *p = buf;
    char *end = buf + size;
    char count;

    PutInt(p, end, n);
    if (n > 0) {
        PutInt(p, end, pl->unknownada7c[0]);
        PutInt(p, end, pl->unknownada7c[1]);
        PutInt(p, end, pl->unknownada7c[2]);
        PutInt(p, end, pl->unknownada7c[3]);
        PutChar(p, end, g_9f217c);
        PutChar(p, end, (char)pl->id);
        count = g_9f2198;
        if (count > g_Server->count)
            count = g_Server->count;
        PutChar(p, end, count);
    }
    return p - buf;
}

// 0x49ee10: the message of two flags, an object (-1: none) and a place
// (v, its z moved by dz) with an angle.
int BuildHitMsg(char *buf, int size, char a, unsigned char b, OBJECT *obj, int *v, int dz)
{
    char *p = buf;
    char *end = buf + size;

    PutChar(p, end, a);
    PutChar(p, end, b);
    if (obj)
        PutShort(p, end, OBJINDEX(obj));
    else
        PutShort(p, end, -1);
    if (v) {
        PutInt(p, end, v[0]);
        PutInt(p, end, v[1]);
        PutInt(p, end, v[2] + dz);
        PutShort(p, end, (unsigned int)v[3] >> 16);
    } else {
        PutInt(p, end, 0);
        PutInt(p, end, 0);
        PutInt(p, end, dz);
        PutShort(p, end, 0);
    }
    return p - buf;
}

// 0x49eef0: the message of an object, a flag, its place and the objects
// that it is attached to (their numbers + 1, 0: none).
int BuildObjectLinks(char *buf, int size, int a, OBJECT *obj)
{
    char *p = buf;
    char *end = buf + size;

    PutShort(p, end, OBJINDEX(obj));
    PutChar(p, end, a);
    PutInt(p, end, obj->pos.x);
    PutInt(p, end, obj->pos.y);
    PutInt(p, end, obj->pos.z);
    if (obj->unknown134)
        PutShort(p, end, OBJINDEX(obj->unknown134) + 1);
    else
        PutShort(p, end, 0);
    if (obj->carrier)
        PutShort(p, end, OBJINDEX(obj->carrier) + 1);
    else
        PutShort(p, end, 0);
    return p - buf;
}

// 0x49f100: the message of a kind, a text and (kind 1) a place.
int BuildTextVector(char *buf, int size, int kind, char *text, int *v)
{
    char *p = buf;
    char *end = buf + size;

    PutChar(p, end, kind);
    PutText(p, end, text);
    if (kind == 1) {
        PutShort(p, end, v[0] >> 16);
        PutShort(p, end, v[1] >> 16);
        PutShort(p, end, v[2] >> 16);
    }
    return p - buf;
}

// 0x49efd0: the settings of the game.
int BuildSettings(char *buf, int size)
{
    char *p = buf;
    char *end = buf + size;

    PutInt(p, end, g_9f21b4);
    PutInt(p, end, g_9f21b8);
    PutInt(p, end, g_9f219c);
    PutInt(p, end, g_9f21a4);
    PutInt(p, end, g_9f21a8);
    PutInt(p, end, g_9f21ac);
    PutInt(p, end, g_9f21bc);
    PutInt(p, end, g_9f21d0);
    PutInt(p, end, g_9f21d4);
    PutInt(p, end, g_9f21d8);
    PutChar(p, end, g_9f22b0);
    PutChar(p, end, g_9f22b4);
    PutChar(p, end, g_9f22b8);
    PutChar(p, end, g_9f22bc);
    PutChar(p, end, g_9f22c0);
    PutChar(p, end, g_9f22c4);
    PutChar(p, end, g_9f22c8);
    PutChar(p, end, g_9f217c);
    return p - buf;
}

// 0x49f560: the numbers of the objects (at most 33) from i whose value
// +0x294 is in lo..hi and that are destroyed; the first short is the
// number after the last one.
int BuildObjectRange(char *buf, int size, unsigned int lo, unsigned int hi, int i)
{
    char *p = buf;
    char *end = buf + size;
    OBJECT *obj;
    unsigned int v;
    int n;

    if (i < 0)
        return 0;
    if (i > 0xa5f)
        return 0;
    p += 2;
    for (n = 0; i <= 0xa5f; i++) {
        obj = &g_Objects[i];
        v = OBJ_FIELD(obj, unsigned int, 0x294);
        if (v < lo || v > hi || !obj->used || !obj->def || (obj->flags & 1))
            continue;
        if (!(obj->flags & 0xc) && obj->health > 0)
            continue;
        PutShort(p, end, i);
        if (++n > 0x20) {
            i++;
            break;
        }
    }
    *(short *)buf = i;
    return p - buf;
}

// 0x49bbf0: the name of a player to its team (message 0x2e to the players
// of the team in the states 8, 9).
void ServerPlayerName(SVRPLAYER *pl, char *name)
{
    char *nick = pl->nick;
    char *p = g_ServerMsg.data;
    char *end = g_ServerMsg.data + sizeof(g_ServerMsg.data);

    if (nick)
        StrCopy(nick, name, 0x20);
    g_SendFlags = SEND_TEAM | SEND_STATE89;
    g_SendTeam = pl->team;
    PutShort(p, end, OBJINDEX(pl->obj));
    PutText(p, end, nick);
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0x2e, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x49b750: a player mutes (bit 1) or unmutes another player (bit 2:
// the voice); the answer is message 0x19.
void ServerMuteRequest(SVRPLAYER *pl, char *msg)
{
    int i = MSGREAD(msg, char);
    unsigned char b = MSGREAD(msg, unsigned char);
    SVRPLAYER *other;
    int id;
    int kind;
    unsigned char m;

    if (i < 0 || i >= g_Server->count)
        return;
    other = &g_Server->players[i];
    if (!other || !other->used)
        return;
    id = other->obj - g_Objects;
    if (!other->bot) {
        m = pl->masks[i] ^= b;
        if (b == 1)
            kind = 0x1c - ((m & 1) != 0);
        else if (b == 2)
            kind = 0x1e - ((m & 2) != 0);
        else
            return;
    } else
        kind = 0x1f;
    g_SendPlayer = pl;
    g_SendFlags = SEND_PLAYER;
    g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), kind, id, 0, 0, 0);
    ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// The reader of a message: its data, its length, its end and the place of
// the next read (as ROUNDDATA, novaworld.cpp).
struct MSGREADER {
    char *data;
    int len;
    char *end;
    char *cur;
};

// 0x4a1900: the reader r of the message data (len bytes).
void ReaderInit(MSGREADER *r, char *data, int len)
{
    r->data = data;
    r->len = len;
    r->end = data + len;
    r->cur = data;
}

// 0x4a1920: a ping to the player pl (message 0x40: its number); a ping
// that has no answer yet is sent again with the same number.
// near: retail pushes esi and edi before the test of g_Replay.
void ServerPing(SVRPLAYER *pl)
{
    int *p;

    if (g_Replay) {
        if (!pl->pingfirst)
            pl->pingfirst = GetTickCount();
        if (!pl->pingsent) {
            pl->pingid++;
            pl->pingsent = GetTickCount();
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            p = (int *)g_ServerMsg.data;
            *p++ = pl->pingid;
        } else {
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            p = (int *)g_ServerMsg.data;
            *p++ = pl->pingid;
        }
        g_ServerMsg.len = (char *)p - g_ServerMsg.data;
        ServerSend(0x40, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// 0x4a19c0: a text of the kind kind to the player pl (message 0xf).
// near: retail loads kind into al after the store of pl (ours: cl before).
void ServerTextTo(SVRPLAYER *pl, int kind, char *text)
{
    char *p;
    char *end;

    if (g_Replay && text && strlen(text)) {
        g_SendPlayer = pl;
        g_ServerMsg.data[0] = kind;
        g_SendFlags = SEND_PLAYER;
        p = g_ServerMsg.data + 1;
        end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
        PutText(p, end, text);
        g_ServerMsg.len = p - g_ServerMsg.data;
        ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// 0x4a1f30: an explosion of the type type at place (message 0x1d to the
// players in the states 8, 9 that are not bots).
void ExplodeAt(int type, PLACE *place, int size)
{
    if (g_Replay) {
        g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
        g_ServerMsg.len = BuildHitMsg(g_ServerMsg.data, sizeof(g_ServerMsg.data), 0, size,
                                      (OBJECT *)type, (int *)place, 0);
        ServerSend(0x1d, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
        Unknown43cb00(type, place, size);
    }
}

// 0x4a1f90: in turn, each human player in the game gets the random key of
// the check (message 0x2c: 0xff and the key), or a random key of his
// weapon.
// near: retail loads the key as an int and stores 0xff late (the order of
// the stores of the message).
void ServerCheckKeys(void)
{
    SVRPLAYER *pl;
    int i;
    char *p;
    char *end;

    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
        if (pl->used && !pl->bot && pl->state == 8 && pl->obj && !(pl->obj->flags & 4)) {
            if (g_CheckTurn) {
                if (!pl->checkkey)
                    pl->checkkey = RandomB();
                g_SendFlags = SEND_PLAYER;
                g_SendPlayer = pl;
                p = g_ServerMsg.data;
                end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
                PutChar(p, end, (char)0xff);
                PutShort(p, end, pl->checkkey);
                g_ServerMsg.len = p - g_ServerMsg.data;
                ServerSend(0x2c, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
            } else if (WeaponDef(pl->obj->weapondef) && !pl->weaponkey)
                pl->weaponkey = RandomB();
        }
    g_CheckTurn ^= 1;
}

// 0x4a2ae0: the points of each team: the sum of the points of its players
// in the game (not in the games of the types 0, 4, 9).
void UpdateTeamPoints(void)
{
    int i;
    SVRTEAM *t;
    SVRPLAYER *pl;

    if (g_GameType == 0 || g_GameType == 4 || g_GameType == 9)
        return;
    CountTeams();
    for (i = 0, t = g_Teams; i < 70; i++, t++) {
        t->points = 0;
        if (t->count > 0)
            t->unknowne4++;
        else
            t->unknowne4 = 0;
    }
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
        if (pl->used && pl->state == 8) {
            t = &g_Teams[pl->obj->side];
            t->points += pl->points;
        }
}

// 0x4a30d0: the addresses and the names of the players to banned.txt.
// Retail bug: the file is not closed.
void WriteBanned(void)
{
    int ip;
    FILE *f;
    int i;
    char buf[0x40];

    if (g_Addr.count && g_Addr.unknown04) {
        f = fopen("banned.txt", "w");
        if (f)
            for (i = 0; i < g_Addr.count; i++) {
                ip = g_Addr.addrs[i];
                sprintf(buf, "%i.%i.%i.%i", ip & 0xff, (ip >> 8) & 0xff, (ip >> 16) & 0xff, (ip >> 24) & 0xff);
                fprintf(f, "%20s   \"%s\"\n", buf, g_Addr.names[i]);
            }
    }
}
