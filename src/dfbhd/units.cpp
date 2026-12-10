// units.cpp -- the units of the players on the server: the messages of
// the flags and of the doors, the sequence numbers of the players, the
// search of a player (by its soldier, its number, its network id), the
// state of a player and the time in each state.
// Reconstructed for dfsrc from dfbhd.exe (0x4afa70..0x4b3700). The name
// of the file is ours.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "objtype.h"
#include "server.h"
#include "player.h"

extern DOOR g_Doors[];                                       // 0x87a7d8
int g_9e0650;                                                // 0x9e0650

struct VIEWPORT;
extern "C" {
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
void DrawTextBox3(VIEWPORT *view, int x, int y, int x2, int y2, char *text, int color); // 0x4b5b70
void DrawViewText(VIEWPORT *view, int x, int y, int a, char *text, GAMEFONT *font, int color, int align); // 0x52dd90
}
extern VIEWPORT g_Viewport;                                  // 0x9f72c0 (gameloop.cpp)
extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (main.cpp)
extern int g_TeamColor;                                      // 0x9f366c
extern int g_ReportColor2;                                   // 0x9f3674
extern int g_TextColor;                                      // 0x9f3690
extern int g_GameType;                                       // 0x9f21a4

// 0x4afa70: draws the list of the players of the server (at most 64, in
// four columns of 16): the number, a value by the type of the game and
// the name, in the color of the team.
void DrawPlayerList(void)
{
    int color;
    int text;
    SVRPLAYER *pl;
    int x;
    int y;
    int i;
    char buf[0x80];

    text = g_TextColor;
    DrawTextBox3(&g_Viewport, 100, 100, 0x39c, 0x29c, MenuText("Server", "STRSRV23"), 0xff);
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++) {
        if (i >= 64)
            continue;
        x = i / 16 * 200 + 130;
        y = (i % 16 + 6) * 30;
        if (!pl->used) {
            DrawViewText(&g_Viewport, x, y, 0, "--", &g_GameFonts[1], text, 0);
            continue;
        }
        if (g_GameType == 0 || g_GameType == 4 || g_GameType == 9)
            color = text;
        else if (pl->team == 1)
            color = g_TeamColor;
        else if (pl->team == 2)
            color = g_ReportColor2;
        else if (pl->team == 3)
            color = 0xffffff00;
        else if (pl->team == 4)
            color = 0xffff027f;
        else
            color = text;
        if (g_GameType == 0 || g_GameType == 1)
            sprintf(buf, "%2i %3i %s", i, pl->unknownadaf4, pl->name);
        else if (g_GameType == 4 || g_GameType == 3)
            sprintf(buf, "%2i %2i:%02i %s", i, pl->points / 60, pl->points % 60, pl->name);
        else if (g_GameType == 7 || g_GameType == 8 || g_GameType == 9)
            sprintf(buf, "%2i %2i %s", i, pl->unknownadaa8, pl->name);
        else
            sprintf(buf, "%2i %2i %s", i, 0, pl->name);
        DrawViewText(&g_Viewport, x, y, 0, buf, &g_GameFonts[1], color, 0);
    }
}

// 0x4afc80
void Toggle9e0650(void)
{
    g_9e0650 ^= 1;
}

extern "C++" int IsFarp(OBJECT *obj);                          // 0x448e00 (farp.cpp)
extern int g_Multiplayer;                                    // 0x9f2188

// The player of the object obj, or 0 (a count down).
static inline SVRPLAYER *PlayerOf(OBJECT *obj)
{
    SVRPLAYER *pl;
    int n;

    if (obj && g_Server)
        for (n = g_Server->count, pl = g_Server->players; n > 0; n--, pl++)
            if (pl->used && pl->obj == obj)
                return pl;
    return 0;
}

// 0x4aff40: the icon of the object obj on the map (-1: none), its color
// and its dead flag.
// near: registers (retail keeps icon in edx, ours keeps the flags of the
// definition in a stack slot).
void ObjectIcon(OBJECT *obj, char *icon, char *color, char *dead)
{
    unsigned int fl;
    int cls;
    unsigned char type;
    int id;
    OBJECT *c;
    SVRPLAYER *pl;
    char *st;
    OBJDEF *def;

    *icon = -1;
    *dead = ((unsigned)obj->flags >> 2) & 1;
    if (OBJ_FIELD(obj->def, unsigned int, 0x34) & 0x20000000)
        return;
    if (obj->side == 1)
        *color = 10;
    else
        *color = obj->side == 2 ? 9 : 12;
    def = obj->def;
    fl = OBJ_FIELD(def, unsigned int, 0x34);
    if (fl & 2) {
        if (g_Multiplayer)
            return;
        st = OBJ_FIELD(obj, char *, 0x198);
        if (!obj->model)
            return;
        if (OBJ_FIELD(st, int, 0x2c)) {
            *icon = 0x10;
            return;
        }
        if (OBJ_FIELD(st, int, 0x38) == 1)
            *icon = 0x11;
        return;
    }
    type = OBJ_FIELD(def, unsigned char, 0x166);
    if (type == 0xb) {
        if (!(obj->flags & 4))
            *icon = 9;
        return;
    }
    if (fl & 0x80000) {
        *icon = 0xd;
        return;
    }
    cls = OBJ_FIELD(def, int, 0x38);
    if (cls == 5) {
        if (!obj->model || !OBJ_FIELD(obj->model, int, 0xd4))
            return;
        *icon = 0;
        if (obj->side != 1 && obj->side != 2)
            *color = 0;
        return;
    }
    id = OBJ_FIELD(def, int, 0x30);
    switch (id) {
    case 0xffb:
    case 0xffd:
    case 0xfff:
    case 0x1000:
    case 0x1001:
        *icon = 2;
        id = OBJ_FIELD(obj->def, int, 0x30);
        if (id == 0xffb)
            *color = 10;
        else
            *color = id == 0xffd ? 9 : 12;
        return;
    case 0x1002:
    case 0x1004:
    case 0x1005:
    case 0x1006:
    case 0x1007:
        *icon = 6;
        id = OBJ_FIELD(obj->def, int, 0x30);
        if (id == 0x1002)
            *color = 10;
        else if (id == 0x1004)
            *color = 9;
        else
            *color = id == 0x1005 ? 9 : 12;
        return;
    }
    if (cls == 1) {
        if (obj->flags & 4)
            return;
        if (type >= 5 && type <= 8)
            *icon = 0xf;
        else if (type == 3)
            *icon = 0xb;
        else
            *icon = type == 4 ? 0x12 : 10;
        return;
    }
    if (fl & 0x8000) {
        if (!(obj->flags & 4))
            *icon = 0;
        return;
    }
    if (fl & 0x20) {
        if (obj->flags & 4)
            return;
        c = obj->carrier;
        if (c && OBJ_FIELD(c->def, int, 0x38) == 1)
            return;
        switch (id) {
        default:
            *icon = 4;
            *color = 8;
            return;
        case 0x74d:
        case 0x75e:
            *icon = 0xc;
            *color = 8;
            return;
        case 0x759:
        case 0x75f:
            *icon = 4;
            *color = 8;
            return;
        }
    }
    if (cls == 3) {
        if (!(obj->flags & 4)) {
            *icon = 3;
            return;
        }
        pl = PlayerOf(obj);
        if (!pl || !pl->unknown78 || (pl->unknown7c && !pl->unknown68c9))
            *icon = 8;
        else
            *icon = 0xe;
        return;
    }
    if (cls == 2 && IsFarp(obj)) {
        *icon = 5;
        *color = 6;
        return;
    }
    if (OBJ_FIELD(obj->def, unsigned int, 0x34) & 0x40000)
        *icon = 0;
}

extern OBJECT *g_Objects2;                                   // 0x715908, 1200 vehicles
extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjects;                                     // 0x683f10

// Sends the icon of obj (message 0x3d) to g_SendPlayer; nonzero when the
// queue is full.
static inline int SendIcon(OBJECT *obj, char icon, char color, char dead)
{
    g_SendFlags = SEND_PLAYER;
    g_ServerMsg.len = BuildPlayerFlags(g_ServerMsg.data, sizeof(g_ServerMsg.data), OBJINDEX(obj), icon, color, dead);
    return ServerSend(0x3d, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x4b02b0: the icons of the map to the player n (message 0x3d for each
// object with an icon): once the vehicles (from the one where the queue
// was full), the objects of the map with the flag 0x40000, then each
// fourth static thing and soldier (from pl->unknownada08); in a game of
// the types 8, 9 the players that hold a flag.
// near: registers (retail keeps pl in edi and the index in ebx).
void ServerSendIcons(int n)
{
    SVRPLAYER *pl;
    OBJECT *obj;
    int i;
    int start;
    char icon;
    char color;
    char dead;

    pl = PlayerAt(n);
    if (!pl || !pl->used)
        return;
    start = pl->unknownada08;
    if (pl->flags & 1) {
        if (!pl->unknownada0c) {
            char *p = g_ServerMsg.data;
            char *end = g_ServerMsg.data + sizeof(g_ServerMsg.data);

            if (p < end) {
            }
            g_ServerMsg.len = p - g_ServerMsg.data;
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            ServerSend(0x3b, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
        }
        for (i = pl->unknownada0c, obj = &g_Objects2[i]; i < g_NumObjects2; i++, obj++) {
            if (!obj->used || !obj->def || (obj->flags & 2))
                continue;
            ObjectIcon(obj, &icon, &color, &dead);
            if (icon == -1)
                continue;
            if (OBJ_FIELD(obj, char, 0x289))
                color = OBJ_FIELD(obj, char, 0x289) + 0x20;
            dead |= 0x10;
            g_SendPlayer = pl;
            if (SendIcon(obj, icon, color, dead)) {
                pl->unknownada0c = i;
                return;
            }
        }
        pl->flags &= ~1;
        pl->unknownada0c = 0;
    }
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++) {
        if (!obj->used || !obj->def || !(obj->def->flags & 0x40000) || (obj->flags & 2))
            continue;
        ObjectIcon(obj, &icon, &color, &dead);
        if (icon == -1)
            continue;
        if (OBJ_FIELD(obj, char, 0x289))
            color = OBJ_FIELD(obj, char, 0x289) + 0x20;
        dead |= 0x10;
        g_SendPlayer = pl;
        if (SendIcon(obj, icon, color, dead))
            return;
    }
    for (i = start, obj = &g_ObjectsB[start]; i < g_NumObjectsB; i += 4, obj += 4) {
        if (!obj->used || !obj->def || (obj->flags & 2) || (obj->def->flags & 0x40000))
            continue;
        if (!g_Multiplayer && obj->side && obj->side != g_PlayerState.player->side)
            continue;
        ObjectIcon(obj, &icon, &color, &dead);
        if (icon == -1)
            continue;
        if (OBJ_FIELD(obj, char, 0x289))
            color = OBJ_FIELD(obj, char, 0x289) + 0x20;
        g_SendPlayer = pl;
        if (SendIcon(obj, icon, color, dead))
            return;
    }
    if (!g_Multiplayer)
        for (i = start, obj = &g_Objects[start]; i < g_NumObjects; i += 4, obj += 4) {
            if (!obj->used || !obj->def || (obj->flags & 3))
                continue;
            if (obj->side != g_PlayerState.player->side && !OBJ_FIELD(obj, char, 0x289))
                continue;
            ObjectIcon(obj, &icon, &color, &dead);
            if (icon == -1)
                continue;
            if (OBJ_FIELD(obj, char, 0x289))
                color = OBJ_FIELD(obj, char, 0x289) + 0x20;
            g_SendPlayer = pl;
            if (SendIcon(obj, icon, color, dead))
                return;
        }
    if (g_GameType == 8 || g_GameType == 9)
        for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++) {
            if (pl->flagtime <= 0x3c)
                continue;
            icon = 2;
            color = 0xc;
            dead = 0;
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            g_ServerMsg.len = BuildPlayerFlags(g_ServerMsg.data, sizeof(g_ServerMsg.data), OBJINDEX(pl->obj), icon, color, dead);
            ServerSend(0x3d, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
            if (ServerSend(0x3d, 0, 0, g_ServerMsg.data, g_ServerMsg.len))
                return;
        }
}

// 0x4afd70: a flag is taken (how 1) or returned (how 2) by obj (message
// 0x19 to the players in the states 8, 9).
void ServerFlagEvent(OBJECT *flag, int how, OBJECT *obj)
{
    int kind;
    int id;

    if (!flag || !flag->def || !(flag->def->flags & 0x40000))
        return;
    if (how == 2)
        kind = 0x2a;
    else if (how == 1)
        kind = 0x29;
    else
        return;
    id = obj ? OBJINDEX(obj) : -1;
    g_SendFlags = SEND_STATE89;
    g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), kind, id, 0, 0, 0);
    ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x4afe00: the flag is captured by obj (message 0x19 to the players in
// the states 8, 9).
void ServerFlagCaptured(OBJECT *flag, OBJECT *obj)
{
    int kind;
    int id;

    if (!flag || !flag->def || !(flag->def->flags & 0x40000))
        return;
    if (flag->side == 2)
        kind = 0x2c;
    else if (flag->side == 1)
        kind = 0x2b;
    else
        return;
    id = obj ? OBJINDEX(obj) : -1;
    g_SendFlags = SEND_STATE89;
    g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), kind, id, 0, 0, 0);
    ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x4afea0: the state of the door n of obj (message 0x34 to the players
// in the states 8, 9 that are not bots).
void ServerDoorState(OBJECT *obj, int n)
{
    int state;
    char *p;

    if (!obj)
        return;
    if (n <= obj->def->numdoors)
        state = g_Doors[obj->firstdoor + n - 1].state;
    else
        state = 0;
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    p = g_ServerMsg.data;
    *(short *)p = obj - g_Objects;
    p += 2;
    *(short *)p = state;
    p += 2;
    *p++ = n;
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0x34, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x4b1340: the next sequence number of the player.
short NextSeq(SVRPLAYER *pl)
{
    return ++pl->seq;
}

// 0x4b1360
short ResetSeq(SVRPLAYER *pl)
{
    pl->seq = 0;
    return 0;
}

// 0x4b1380: the weapons of the player of the object obj, or 0.
WEAPON *PlayerWeapons(OBJECT *obj)
{
    SVRPLAYER *pl = FindPlayer(obj);

    if (!pl)
        return 0;
    return pl->weapons[0];
}

// 0x4b15e0: the player i, or 0.
SVRPLAYER *ServerGetPlayer(int i)
{
    if (i < 0)
        return 0;
    if (i >= g_Server->count)
        return 0;
    return &g_Server->players[i];
}

// 0x4b1610: the player of the network id netid, or 0.
SVRPLAYER *FindPlayerById(int netid)
{
    int n = g_Server->count;
    SVRPLAYER *pl = g_Server->players;

    for (; n > 0; n--, pl++)
        if (pl->used && pl->netid == netid)
            return pl;
    return 0;
}

// 0x4b1650: the player of the object obj, or 0.
SVRPLAYER *FindPlayer(OBJECT *obj)
{
    SVRPLAYER *pl;
    int n;

    if (obj && g_Server)
        for (n = g_Server->count, pl = g_Server->players; n > 0; n--, pl++)
            if (pl->used && pl->obj == obj)
                return pl;
    return 0;
}

extern "C" {
void ScoreEvent(int a, OBJECT *obj, int kind, OBJECT *other, int b); // 0x4c14a0
}

extern int g_Replay;                                         // 0x9f2190
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_GameType;                                       // 0x9f21a4
extern CLINKS g_ServerLinks;                                 // 0x9e4728
int g_UnitIds;                                               // 0x9ed6ac

// 0x4b13d0: a new server of count players (1..0x33), all free.
SERVER *ServerNew(int count)
{
    SERVER *s;
    SVRPLAYER *pl;
    int size;
    int i;

    if (count < 1)
        return 0;
    if (count > 0x33)
        return 0;
    size = count * sizeof(SVRPLAYER) + sizeof(SERVER);
    s = (SERVER *)malloc(size);
    if (!s)
        return 0;
    memset(s, 0, size);
    s->players = (SVRPLAYER *)(s + 1);
    s->count = count;
    s->used.head = 0;
    s->used.tail = 0;
    s->used.count = 0;
    s->free.head = 0;
    s->free.tail = 0;
    s->free.count = 0;
    for (pl = s->players, i = 0; i < s->count; i++, pl++) {
        pl->server = s;
        pl->used = 0;
        pl->id = i;
        if (!i)
            pl->net.Open(5);
        else
            pl->net.Open(1);
        SetPlayerState(pl, 0);
        ((CFileList *)pl->files)->Reset();
        pl->textlen = 0;
        pl->unknown68d0 = 0;
        pl->unknownadde0 = 0;
        pl->unknownadde4 = 0;
        pl->unknownadde8 = 0;
        pl->unknownaddec = 0;
        pl->unknownade09 = 0;
        pl->unknownade08 = 0;
        pl->unknownade0a = 0;
        pl->unknownaee38 = 0;
        pl->stats.Reset();
    }
    ServerSortPlayers(s);
    return s;
}

// 0x4b1540: the lists of the used and of the free players.
void ServerSortPlayers(SERVER *s)
{
    int n = s->count;
    SVRPLAYER *pl = s->players;
    int i;

    s->used.head = 0;
    s->used.tail = 0;
    s->used.count = 0;
    s->free.head = 0;
    s->free.tail = 0;
    s->free.count = 0;
    for (i = 0; i < n; i++, pl++)
        if (pl->used)
            LIST_ADDTAIL(s->used, pl)
        else
            LIST_ADDTAIL(s->free, pl)
}

// 0x4b18f0: adds a link to the server's list.
void ServerAddLink(int a, int b, int c)
{
    if (g_Replay)
        g_ServerLinks.Add(a, b, c);
}

// 0x4b1a00: the score of a soldier of a player that killed obj.
void UnitScore(OBJECT *obj, OBJECT *soldier)
{
    SVRPLAYER *pl;

    if (!obj || !soldier || !g_Multiplayer || !g_GameType || g_GameType == 4 || g_GameType == 9)
        return;
    pl = FindPlayer(soldier);
    if (!pl)
        return;
    if (!obj->side)
        ScoreEvent(g_GameType, soldier, 7, 0, 0);
    else
        ScoreEvent(g_GameType, soldier, 8, 0, 0);
}

// 0x4b1aa0: adds the soldier obj to the unit.
UNITNODE *UnitAdd(UNIT *unit, OBJECT *obj)
{
    UNITNODE *node;

    if (!unit)
        return 0;
    if (!obj)
        return 0;
    node = (UNITNODE *)malloc(sizeof(UNITNODE));
    if (!node)
        return 0;
    memset(node, 0, sizeof(UNITNODE));
    node->id = ++g_UnitIds;
    node->obj = obj;
    node->unit = unit;
    LIST_ADDTAIL(*unit, node)
    return node;
}

// 0x4b1b40: removes the soldier *pnode from its unit.
void UnitRemove(UNITNODE **pnode)
{
    UNIT *unit;

    if (!*pnode)
        return;
    unit = (*pnode)->unit;
    LIST_REMOVE(*unit, *pnode)
    free(*pnode);
    *pnode = 0;
}

int g_UnitNumbers;                                           // 0x9ed6b0

// 0x4b1ba0: a new unit of the name name in the list.
UNIT *UnitNew(UNITLIST *list, char *name, char kind)
{
    UNIT *unit;

    if (!list)
        return 0;
    if (!name)
        return 0;
    unit = (UNIT *)malloc(sizeof(UNIT));
    if (!unit)
        return 0;
    memset(unit, 0, sizeof(UNIT));
    unit->id = ++g_UnitNumbers;
    StrCopy(unit->name, name, sizeof(unit->name));
    unit->kind = kind;
    unit->list = list;
    LIST_ADDTAIL(*list, unit)
    return unit;
}

UNITLIST *g_Units;                                           // 0x9ed6b4

// 0x4b1c40: frees the unit *punit and its soldiers. (Retail does not
// inline it into UnitsInit.)
#pragma auto_inline(off)
void UnitFree(UNIT **punit)
{
    UNITNODE *node;
    UNITLIST *list;

    if (!*punit)
        return;
    while ((node = (*punit)->head) != 0)
        UnitRemove(&node);
    list = (*punit)->list;
    LIST_REMOVE(*list, *punit)
    free(*punit);
    *punit = 0;
}
#pragma auto_inline(on)

// A new empty list of the units.
static inline UNITLIST *NewUnitList(void)
{
    UNITLIST *list = (UNITLIST *)malloc(sizeof(UNITLIST));

    if (!list)
        return 0;
    memset(list, 0, sizeof(UNITLIST));
    list->head = 0;
    list->tail = 0;
    list->count = 0;
    return list;
}

// 0x4b1cf0: a new empty list of the units.
void UnitsInit(void)
{
    UnitsFree();
    g_Units = NewUnitList();
}

// 0x4b1d70: frees the units.
void UnitsFree(void)
{
    UNIT *unit;

    if (!g_Units)
        return;
    while ((unit = g_Units->head) != 0)
        UnitFree(&unit);
    free(g_Units);
    g_Units = 0;
}

// Sends the text (message 0xf, kind 8) with the filters that are set.
static inline void SendText(char *text)
{
    char *p = g_ServerMsg.data;
    char *end = g_ServerMsg.data + sizeof(g_ServerMsg.data);

    PutChar(p, end, 8);
    PutText(p, end, text);
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
}

// Retail calls SendTextToPlayer (UnitCreate): the larger source of
// retail is not known.
#pragma auto_inline(off)
// 0x4b1dc0: a text to the player pl.
void SendTextToPlayer(SVRPLAYER *pl, char *text)
{
    g_SendPlayer = pl;
    g_SendFlags = SEND_PLAYER;
    SendText(text);
}
#pragma auto_inline(on)

// 0x4b1e50: a text to the players of the key (that are in the states
// 8, 9).
void SendTextToKey(int key, char *text)
{
    if (!key)
        return;
    g_SendKey = key;
    g_SendFlags = SEND_KEY | SEND_STATE89;
    SendText(text);
}

// 0x4b1ee0: a text to the team (in the states 8, 9).
void SendTextToTeam(int team, char *text)
{
    g_SendTeam = team;
    g_SendFlags = SEND_TEAM | SEND_STATE89;
    SendText(text);
}

extern int g_9dae04;                                         // 0x9dae04 (srvgame.cpp)
extern int g_9ed5e8;                                         // 0x9ed5e8

#define STATETRACE() { int statetrace = 0; if (statetrace) StateTrace(); }
extern void StateTrace(void);

// 0x4b1690: the player pl changes to the state s (-1..9); it adds the
// time in the last state.
// Retail has direct jump tables (state 0..9, s -1..9): the cases without
// work have a dead trace. The second switch ends with two nops (the
// default, then the end of the switch).
void SetPlayerState(SVRPLAYER *pl, int s)
{
    if (!pl || s < -1 || s > 9 || s == pl->state)
        return;
    switch (pl->state) {
    case 0:
        pl->statetime = GetTickCount();
        pl->playtime = 0;
        pl->time8 = 0;
        pl->time9 = 0;
        break;
    case 1:
    case 2:
        STATETRACE();
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        pl->playtime += GetTickCount() - pl->statetime;
        break;
    case 8:
        pl->time8 += GetTickCount() - pl->statetime;
        pl->unknownaee34 = 0;
        break;
    case 9:
        pl->time9 += GetTickCount() - pl->statetime;
        break;
    }
    pl->statetime = GetTickCount();
    pl->state = s;
    switch (s) {
    case -1:
    case 0:
    case 1:
    case 2:
    case 3:
    case 5:
    case 7:
        STATETRACE();
        break;
    case 4:
    case 6:
        pl->status.SetState(1);
        break;
    case 8:
        if ((unsigned int)g_9dae04 > 0)
            pl->status.SetState(2);
        else
            pl->status.SetState(3);
        pl->flags |= 1;
        pl->unknownaee34 = g_9ed5e8 - 1;
        break;
    case 9:
        pl->status.SetState(4);
        break;
    default:
        __asm nop;
    }
    __asm nop;
}

extern OBJECT *g_ObjectsB;                                   // 0x715904, 1200 static things
extern OBJECT *g_Objects2;                                   // 0x715908, 1200 vehicles
extern int g_SideState[60];                                  // 0x9f316c
int g_CountMarked;                                           // 0x9ed60c
int g_CountB;                                                // 0x9ed610
int g_Count2;                                                // 0x9ed614

// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_7c72cc (*(int *)((char *)&g_Clock + 0x14))         // 0x7c72cc

// 0x4b0820: clears the state of the player pl (also its pings and
// its places unless keep is set).
void ServerResetPlayer(SVRPLAYER *pl, int keep)
{
    if (!keep) {
        pl->pingfirst = 0;
        pl->pingsent = 0;
        pl->unknownada60 = 0;
        pl->unknownada64 = 0;
        pl->unknownada68 = 0;
        pl->unknownada6c = 0;
        pl->unknownada74 = 0;
        pl->pingid = 0;
    }
    pl->unknownad9f4 = 0x26c;
    pl->unknownad9f8 = 0;
    pl->unknownade14 = 0;
    pl->unknownade1c = 0x3e;
    pl->unknownaee20 = 0;
    memset(pl->unknownade20, 0, sizeof(pl->unknownade20));
    memset(pl->unknownae620, 0, sizeof(pl->unknownae620));
    memset(pl->spawnrec, 0, sizeof(pl->spawnrec));
    pl->spawnnext = 0;
    pl->unknownaf28c = 0;
    pl->unknownaf298 = 0;
    pl->unknownaf29c = 0;
    pl->unknownaf2a0 = 0;
    pl->unknownaf290 = g_7c72cc;
    pl->unknownaf294 = 1;
    pl->unknownaf2a4 = 0;
    pl->unknownaf2a5 = 0;
    if (!keep) {
        pl->spawnrec[0].n = 0;
        pl->unknownaf2a8 = 0;
    }
    pl->unknownaf2b0 = 0;
    pl->unknownaf2ac = 0;
    pl->crctime = g_7c72cc;
    pl->unknownaf2b8 = 0;
}

// 0x4b0930: counts the static things and the vehicles (and those that
// are marked).
void CountStaticObjects(void)
{
    OBJECT *obj;
    int n;

    g_CountMarked = 0;
    g_CountB = 0;
    g_Count2 = 0;
    for (n = 1200, obj = g_ObjectsB; n; n--, obj++)
        if (obj->def && obj->used) {
            g_CountB++;
            if (obj->flags & 2)
                g_CountMarked++;
        }
    for (n = 1200, obj = g_Objects2; n; n--, obj++)
        if (obj->def && obj->used) {
            g_Count2++;
            if (obj->flags & 2)
                g_CountMarked++;
        }
}

extern "C" {
int ext_Call(int a, int b, int c);                           // 0x56f1f0 (nlib.h)
int RandomB(void);                                           // 0x55e780 (fixmath.cpp)
int GetAttrMask(void);                                       // 0x418e20 (chardefs.cpp)
void GetIdList(int **list, unsigned int *count);             // 0x514d40
}
extern int g_9f3710;                                         // 0x9f3710 (gameloop.cpp)
struct OPTIONS;
extern "C++" OPTIONS g_Options;
#define g_a34548 (*(int *)((char *)&g_Options + 0x390)) // g_Options+0x390; 0xa34548
extern "C" char g_NoText[];                                  // 0x71e014, an empty text

// The player i (pl) cheated: the cheat of the kind (a, b), the kick; the
// client is told why. (A macro: retail repeats the code in full.)
#define KICKPLAYER(pl, i, kind, a, b) { \
    ServerCheat(i, kind, a, b); \
    ServerKick(i); \
    if ((pl) && (pl)->used && !(pl)->bot && !(pl)->unknownade09) \
        ext_Call((pl)->netconn, kind, 0); \
}

// The health of the soldier of pl goes to 0.
#define KILLSOLDIER(pl) { \
    OBJECT *o = (pl)->obj; \
    if (o && o->health > 0) { \
        o->health = 0; \
        (pl)->obj->explosion = 0; \
    } \
}

// 0x4b09c0: each frame of the server, for each player in the game (state
// 8): the checks of the cheats (the time of the places SPOS1, SPOS2, the
// answers to the pings ATT1, ATT2, the CRC checks), the pings, the keys
// of the checks, the CRCs to ask, and the icons of the map in turn.
// near: in the block of g_Replay ours keeps 0 in esi (and 1 in edi) for
// the two sends; retail keeps only 1 in esi and has 4 and 2 as constants
// in eax. The zero comes from the two lengths `p - g_ServerMsg.data`
// together with the two 0 arguments: with one length as `sizeof` there is
// no zero register, but that length is then an immediate (retail has it
// in eax). After that block the registers of the compare with n are
// exchanged (eax and ecx). Found: the message 0x67 is built before
// g_SendFlags is set; `m = n` before the add; the store of 0x1f through a
// pointer local keeps its place after the call of ServerSendIcons.
void ServerUpdatePlayers(void)
{
    SVRPLAYER *pl;
    OBJECT *obj;
    int i;
    int t;
    int *list;
    unsigned int n;
    int *p;
    short *sp;

    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++) {
        if (!pl->used || pl->unknownad9fc)
            continue;
        if (pl->unknownad9bc) {
            if (pl->unknownada34 <= 0)
                pl->unknownada34 = 0x7c;
            else
                pl->unknownada34--;
        }
        if (pl->state != 8) {
            if (g_Multiplayer)
                ServerResetPlayer(pl, 0);
            continue;
        }
        if (!g_9f3710 && !g_9dae04) {
            obj = pl->obj;
            if (obj && OBJ_FIELD(obj, int, 0xf8) > 0) {
                if (!g_Multiplayer)
                    OBJ_FIELD(obj, int, 0xf8) = 0;
                else
                    OBJ_FIELD(obj, int, 0xf8)--;
            }
        } else
            pl->unknownaf290 = g_7c72cc;
        if (g_Multiplayer && (!pl->bot || !pl->unknownade09) && pl->unknown8c >= 0x744) {
            if (pl->idle > 0x1e && !pl->unknownade0b) {
                ServerResetPlayer(pl, 1);
                if (pl->obj->health > 0) {
                    pl->obj->health = 0;
                    pl->obj->explosion = 0;
                }
            } else {
                if (pl->obj->flags & 4)
                    pl->unknownaf290 = g_7c72cc;
                else if (!pl->bot && !pl->unknownade0b && (t = pl->unknownaf290) != 0) {
                    if (g_7c72cc - t > 0x1d10) {
                        ServerCheat(i, 0x18, t, g_7c72cc);
                        ServerKick(i);
                        if (pl && pl->used && !pl->bot && !pl->unknownade09)
                            ext_Call(pl->netconn, 0x18, 0);
                        PuntLog(pl, "SPOS1", g_NoText);
                        KILLSOLDIER(pl);
                    } else if (g_7c72cc - t > 0x744 && pl->obj->health > 0) {
                        ServerCheat(i, 0x18, t, g_7c72cc);
                        if (pl && pl->used && !pl->bot && !pl->unknownade09)
                            ext_Call(pl->netconn, 0x18, 0);
                        PuntLog(pl, "SPOS2", g_NoText);
                        KILLSOLDIER(pl);
                    }
                }
                if (pl->unknownad9f8 >= 8) {
                    if (!pl->bot && !pl->unknownade0b && !pl->unknownad9fc) {
                        PuntLog(pl, "ATT1", g_NoText);
                        KICKPLAYER(pl, i, 0x10, 0, 0);
                    }
                } else if ((unsigned)pl->unknownada74 >= 8 && !pl->bot && !pl->unknownade0b && !pl->unknownad9fc) {
                    PuntLog(pl, "ATT2", g_NoText);
                    KICKPLAYER(pl, i, 0x18, 0, 0);
                }
                if ((unsigned)(g_7c72cc - pl->crctime) > 0x1d10 && !pl->bot && !pl->unknownade0b)
                    KICKPLAYER(pl, i, 0x22, 0, 0);
                if (--pl->unknownad9f4 <= 0) {
                    pl->unknownad9f4 = 0x26c;
                    pl->unknownad9f8++;
                    if (g_Replay) {
                        if (!pl->charcrc)
                            pl->charcrc = RandomB();
                        g_SendFlags = SEND_PLAYER;
                        g_SendPlayer = pl;
                        p = (int *)g_ServerMsg.data;
                        *p++ = pl->charcrc;
                        g_ServerMsg.len = (char *)p - g_ServerMsg.data;
                        ServerSend(0x36, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
                        g_SendFlags = SEND_PLAYER;
                        g_SendPlayer = pl;
                        sp = (short *)g_ServerMsg.data;
                        *sp++ = GetAttrMask();
                        g_ServerMsg.len = (char *)sp - g_ServerMsg.data;
                        ServerSend(0x3f, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
                    }
                    pl->unknownada74++;
                    ServerPing(pl);
                    if (!g_a34548) {
                        GetIdList(&list, &n);
                        {                        unsigned int m = n;

                        if ((unsigned)(pl->unknownaf2b8 += 0x32) >= m)
                            pl->unknownaf2b8 = 0;
                        }
                        p = (int *)g_ServerMsg.data;
                        *p++ = pl->unknownaf2b8;
                        g_ServerMsg.len = (char *)p - g_ServerMsg.data;
                        g_SendFlags = SEND_PLAYER;
                        g_SendPlayer = pl;
                        ServerSend(0x67, 1, 0, g_ServerMsg.data, g_ServerMsg.len);
                    } else
                        pl->crctime = g_7c72cc;
                }
            }
        }
        if (!pl->unknownada04) {
            int *c = &pl->unknownada04;

            ServerSendIcons(i);
            *c = 0x1f;
            if (++pl->unknownada08 >= 4)
                pl->unknownada08 = 0;
        } else
            pl->unknownada04--;
    }
}

// 0x4b2bf0: the sides whose state is 0 or 2: their count, then each
// number and state.
int BuildFreeSides(char *buf, int size)
{
    char *p = buf;
    char *end = buf + size;
    int *s;
    char n;
    int i;

    n = 0;
    for (s = g_SideState; s < &g_SideState[60]; s++)
        if (*s == 0 || *s == 2)
            n++;
    PutChar(p, end, n);
    i = 0;
    for (s = g_SideState; s < &g_SideState[60]; s++, i++)
        if (*s == 0 || *s == 2) {
            PutChar(p, end, i);
            PutChar(p, end, *s);
        }
    return p - buf;
}

// 0x4b33f0: a place of a player (msg: the number, then the place).
void ServerPlaceMsg(SVRPLAYER *pl, int *msg)
{
    SPAWNPT pt;
    char *p = (char *)msg;

    // The volatile reads keep the order of the reads and the stores.
    pt.n = MSGREAD(p, int);
    pt.x = MSGREAD(p, volatile int);
    pt.y = MSGREAD(p, volatile int);
    pt.z = MSGREAD(p, volatile int);
    MSGTRACE(p);
    ServerAddPlace(pl, &pt);
}

// 0x4b3430: a move of a player from its last place (msg: three shorts).
// near (150 bytes, the size of retail): retail reads x at (p) before
// two adds of p, keeps x in edx and i in ebx (pushed after the first
// test), and stores x and y at once; ours keeps i in edx. Tried: volatile
// reads (all, some), MSGTRACE, MSGREADU, a short pointer, locals x, y, z,
// x read before the increment, pt.n = 1 first, if/else in place of the
// early return.
void ServerMoveMsg(SVRPLAYER *pl, char *msg)
{
    SPAWNPT pt;
    int i;

    pt.x = MSGREAD(msg, short);
    pt.y = MSGREAD(msg, short);
    pt.z = MSGREAD(msg, short);
    pt.n = 1;
    if (!pl->unknownaf28c)
        return;
    i = 0x3f;
    if (pl->spawnnext)
        i = pl->spawnnext - 1;
    pt.x += pl->spawnrec[i].x;
    pt.y += pl->spawnrec[i].y;
    pt.z += pl->spawnrec[i].z;
    pt.n = pl->spawnrec[i].n + 1;
    ServerAddPlace(pl, &pt);
}

// 0x4b1810: the time synchronization of the player starts (on: with a
// random key) or stops (message 0x5e with the key).
void ServerSyncStart(SVRPLAYER *pl, int on)
{
    int *p;
    int key;

    if (on) {
        pl->unknownaddf0 = GetTickCount();
        pl->unknownaddf4 = 0;
        key = ((rand() & 0xff) << 16) + 1;
        pl->unknownaddf8 = key;
        pl->unknownade04 = key;
        pl->unknownaddfc = key;
        pl->unknownade00 = key;
        pl->unknownade08 = 1;
        p = (int *)g_ServerMsg.data;
        *p++ = key;
        g_ServerMsg.len = (char *)p - g_ServerMsg.data;
        g_SendFlags = SEND_PLAYER;
        g_SendPlayer = pl;
        ServerSend(0x5e, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
        return;
    }
    pl->unknownaddf4 = GetTickCount();
    pl->unknownaddf8 = 0;
    pl->unknownade04 = 0;
    pl->unknownade08 = 0;
    p = (int *)g_ServerMsg.data;
    *p++ = 0;
    g_ServerMsg.len = (char *)p - g_ServerMsg.data;
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    ServerSend(0x5e, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

extern CPtrArray g_ServerLinks2;                             // 0x9eab08

// 0x4afc90: a door opens or closes (message 0x19 to the players in the
// states 8, 9; then its place).
void ServerDoorEvent(OBJECT *obj)
{
    int kind;

    if (!obj || !obj->def)
        return;
    kind = obj->def->kind;
    if (kind == 0xffb)
        kind = 0x23;
    else if (kind == 0xffd)
        kind = 0x24;
    else if (kind == 0xfff)
        kind = 0x25;
    else
        return;
    g_SendFlags = SEND_STATE89;
    g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), kind, 0, 0, 0, 0);
    ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    SendDoor(obj);
}

// 0x4b1920: the object obj changes to the side (message 0x4d in a game
// of the network).
void ServerSetSide(OBJECT *obj, int side)
{
    SVRPLAYER *pl;
    char *p;

    if (!g_Replay || obj->side == side)
        return;
    obj->side = side;
    if (obj->flags & 1) {
        pl = FindPlayer(obj);
        if (pl) {
            pl->team = side;
            pl->unknownadb20 = 1;
        }
    }
    if (g_Multiplayer) {
        g_SendFlags = SEND_STATE89;
        p = g_ServerMsg.data;
        *(short *)p = OBJINDEX(obj);
        p += 2;
        *p++ = obj->side;
        g_ServerMsg.len = p - g_ServerMsg.data;
        if (g_ServerMsg.len > 0)
            ServerSend(0x4d, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
    g_ServerLinks2.Add(obj);
}

extern "C" {
int ext_Call(int a, int b, int c);                           // 0x56f1f0 (nlib.h)
int Distance(int a, int b, int c);                           // 0x55e6a0 (fixmath.cpp)
}

// The soldier of the player pl moved too far: the cheat kind is logged,
// the player is told and the soldier dies.
static inline void SpeedCheat(SVRPLAYER *pl, int id, int kind, int d)
{
    ServerCheat(id, kind, d, 0);
    if (pl->used && !pl->bot && !pl->unknownade09)
        ext_Call(pl->netconn, kind, 0);
    if (pl->obj->health > 0) {
        pl->obj->health = 0;
        pl->obj->explosion = 0;
    }
}

// 0x4b34d0: the check of the speed of the soldier of a player in the game:
// the distance on the ground (0x13) and the height (0x12) between its
// last place and the place movetime records before.
void ServerCheckSpeed(SVRPLAYER *pl)
{
    int id = pl->id;
    unsigned int n = pl->movetime;
    float limit = n * (1.0f / 12);
    SPAWNPT *b;
    SPAWNPT *a;
    int i;
    int d;
    int dx, dy, dz;

    if (!g_Multiplayer || !pl || pl->bot || pl->unknownade09 || !pl->obj || pl->state != 8 ||
        pl->obj == g_PlayerState.player || pl->obj->health <= 0 || pl->unknownada30 || !pl->unknownaf28c ||
        pl->unknownaf294 || pl->unknownaf2a0 || pl->unknownaf29c)
        return;
    if ((unsigned int)pl->spawnnext < n)
        return;
    i = pl->spawnnext - 1;
    b = &pl->spawnrec[i - n + 1];
    a = &pl->spawnrec[i];
    dx = abs(b->x - a->x);
    dy = abs(b->y - a->y);
    dz = abs(b->z - a->z);
    d = Distance(dx, dy, 0);
    if (d > (int)(limit * 786432.0f))
        SpeedCheat(pl, id, 0x13, d);
    else if (dz > (int)(limit * 786432.0f))
        SpeedCheat(pl, id, 0x12, dz);
}

extern "C" void UnitDisband(UNIT *unit);

extern "C" int PointInParts(OBJECT *obj, int x, int y, int z); // 0x484fc0 (bms.cpp)

// The place of the player pl is not possible: the cheat kind (a, b) is
// logged, the player is told and the soldier dies.
static inline void PlaceCheat(SVRPLAYER *pl, int id, int kind, int a, int b)
{
    ServerCheat(id, kind, a, b);
    if (pl->used && !pl->bot && !pl->unknownade09)
        ext_Call(pl->netconn, kind, 0);
    if (pl->obj->health > 0) {
        pl->obj->health = 0;
        pl->obj->explosion = 0;
    }
}

// The places of pl start again from the last one.
#define RESTARTPLACES(pl) { \
    last = (pl)->spawnrec[!(pl)->spawnnext ? 0x3f : (pl)->spawnnext - 1]; \
    memset((pl)->spawnrec, 0, sizeof((pl)->spawnrec)); \
    (pl)->spawnnext = 1; \
    (pl)->unknownaf28c = 1; \
    (pl)->unknownaf294 = 1; \
    (pl)->spawnrec[0] = last; \
}

void PlaceTrace(int *flags);     // never defined: no call is emitted

// 0x4b2c60: a new place pt of the soldier of the player pl (the number
// pt->n counts the frames of the client): the checks of the cheats on the
// numbers (0x1e), the height (0x12) and the distance on the ground (0x13)
// from the last place; then the place is recorded (64 in a ring) and the
// soldier moves to it.
// near: the same instructions as retail; only the stack slots of moving
// (retail -4) and k (retail -8) are exchanged. VC6 gives the slots by the
// count of the uses (5 for each of the two here; one use of k less gives
// retail's order). Tried without effect: the names, the order and the
// types of the declarations, a conditional expression for k, a chain
// assignment for moving, a dead first store of k, dead uses, a local for
// the last frame number, an inline function for RESTARTPLACES.
// The dead use of the address of flags keeps flags in its stack slot.
void ServerAddPlace(SVRPLAYER *pl, SPAWNPT *pt)
{
    OBJECT *obj;
    OBJECT *c;
    int k;
    int id;
    int moving;
    int next;
    int r;
    int flags;
    int dt;
    int dz;
    int dx;
    int dy;
    unsigned int d;
    SPAWNPT last;

    moving = 0;
    if (!g_Multiplayer || !pl)
        return;
    pl->unknownaf290 = g_7c72cc;
    if (pl->bot || !(obj = pl->obj) || pl->unknownade09)
        return;
    id = pl->id;
    pl->unknownaf290 = g_7c72cc;
    if ((unsigned)pt->n < (unsigned)pl->unknownaf2a8 && obj != g_PlayerState.player && !pl->unknownada30) {
        PlaceCheat(pl, id, 0x1e, pt->n, pl->unknownaf2a8);
        return;
    }
    if ((unsigned)pt->n > (unsigned)pl->unknownaf2a8)
        pl->unknownaf2a8 = pt->n;
    if (pl->unknownada30)
        return;
    r = PointInParts(obj, pt->x, pt->y, pt->z);
    if (!pl->obj->attach && !(pl->obj->flags & 0x400000) && !r) {
        if (pl->unknownaf29c) {
            RESTARTPLACES(pl);
            pl->unknownaf29c = 0;
            pl->unknownaf2a4 = 0;
            pl->unknownaf2a5 = 0;
        }
    } else
        pl->unknownaf29c = 1;
    c = pl->obj->carrier;
    if (c) {
        if (c->pos.x != OBJ_FIELD(c, int, 0x54) || c->pos.y != OBJ_FIELD(c, int, 0x58)
            || c->pos.z != OBJ_FIELD(c, int, 0x5c) || c->roll != OBJ_FIELD(c, int, 0x68)
            || c->yaw != OBJ_FIELD(c, int, 0x60) || c->pitch != OBJ_FIELD(c, int, 0x64)) {
            moving = 1;
            pl->unknownaf2a0 = 1;
            goto check;
        }
        moving = 0;
    }
    if (pl->unknownaf2a0) {
        RESTARTPLACES(pl);
        pl->unknownaf2a0 = 0;
        pl->unknownaf2a4 = 0;
        pl->unknownaf2a5 = 0;
    }
check:
    if (pl->unknownaf28c) {
        flags = pl->obj->flags;
        { int trace = 0; if (trace) PlaceTrace(&flags); }
        if (!(flags & 4) && pl->obj->health > 0) {
            if (!pl->spawnnext)
                k = 0x3f;
            else
                k = pl->spawnnext - 1;
            if ((unsigned)pt->n < (unsigned)pl->spawnrec[k].n) {
                PlaceCheat(pl, id, 0x1e, pt->n, pl->spawnrec[k].n);
                return;
            }
            dz = pt->z - pl->spawnrec[k].z;
            dt = pt->n - pl->spawnrec[k].n;
            if (!dt)
                dt = 1;
            if (!k || pl->unknownaf294) {
                if (abs(dz) > (dt * 5) << 17) {
                    PlaceCheat(pl, id, 0x12, dz, 0);
                    return;
                }
            } else if (pl->obj->attach || (flags & 0x400000) || r) {
                if (abs(dz) > (dt * 3) << 17) {
                    PlaceCheat(pl, id, 0x12, dz, 0);
                    return;
                }
            } else if (moving) {
                if (abs(dz) > dt << 20) {
                    PlaceCheat(pl, id, 0x12, dz, 0);
                    return;
                }
            } else if (pl->obj->carrier) {
                if (abs(dz) > (dt * 3) << 17) {
                    PlaceCheat(pl, id, 0x12, dz, 0);
                    return;
                }
            } else if (dz > dt * 0x6666) {
                if (dz >= dt * 0x14000 || (unsigned char)++pl->unknownaf2a5 > 3) {
                    PlaceCheat(pl, id, 0x12, dz, 0);
                    return;
                }
            } else if (dz < -((dt * 3) << 14)) {
                PlaceCheat(pl, id, 0x12, dz, 0);
                return;
            } else
                pl->unknownaf2a5 = 0;
            dx = abs(pt->x - pl->spawnrec[k].x);
            dy = abs(pt->y - pl->spawnrec[k].y);
            d = Distance(dx, dy, 0);
            if (!k || pl->unknownaf294) {
                if (d > (unsigned)((dt * 5) << 17)) {
                    PlaceCheat(pl, id, 0x13, d, 0);
                    return;
                }
            } else if (pl->obj->attach || (pl->obj->flags & 0x400000) || r) {
                if (d > (unsigned)(dt * 0x62000)) {
                    PlaceCheat(pl, id, 0x13, d, 0);
                    return;
                }
            } else if (moving) {
                if (d > (unsigned)(dt * 0x102000)) {
                    PlaceCheat(pl, id, 0x13, d, 0);
                    return;
                }
            } else if (pl->obj->carrier) {
                if (d > (unsigned)(dt * 0x62000)) {
                    PlaceCheat(pl, id, 0x13, d, 0);
                    return;
                }
            } else if (d > (unsigned)(dt * 0x3333)) {
                if (d < (unsigned)(dt << 17)) {
                    if ((unsigned char)++pl->unknownaf2a4 > 3) {
                        PlaceCheat(pl, id, 0x13, d, 0);
                        return;
                    }
                } else {
                    PlaceCheat(pl, id, 0x13, d, 0);
                    return;
                }
            } else
                pl->unknownaf2a4 = 0;
        }
    }
    next = pl->spawnnext;
    pl->spawnrec[next].x = pt->x;
    pl->spawnrec[next].y = pt->y;
    pl->spawnrec[next].z = pt->z;
    pl->spawnrec[next].n = pt->n;
    pl->unknownaf28c = 1;
    if (++pl->spawnnext >= 0x40) {
        pl->spawnnext = 0;
        pl->unknownaf294 = 0;
        pl->unknownaf2a4 = 0;
        pl->unknownaf2a5 = 0;
    }
    if (!pl->unknownaf2a0 && !pl->unknownaf29c) {
        pl->obj->pos.x = pt->x;
        pl->obj->pos.y = pt->y;
        pl->obj->pos.z = pt->z;
    }
}

// Sends a text (message 0xf, kind 8) to the team (in the states 8, 9),
// through a text buffer.
// Note for the nears ListUnits, UnitJoin, UnitInvite, UnitDisband (retail
// loads b.start before b.cur in these inlines): `start = *(char *volatile
// *)&b.start; len = b.cur - start;` gives retail's order of the loads, and
// `-(*(char *volatile *)&b.start - b.cur)` too, but both change the
// registers (ListUnits, UnitJoin) and none makes a function identical.
// Ten plain forms of the subtraction all give mov cur; sub start.
// Wave 5: at the first site of UnitJoin retail loads start into ecx and
// ours into edx (after `lea edx; lea eax; lea ecx` in both); at the second
// site ours agrees. Plain forms with inline members (Len, Cur() - Start(),
// two locals, a local len, the assignment in the argument, a MSGTRACE of
// b.start or b.cur) give `sub mem`. `ServerSend(0xf, 1, 0x50, b.start,
// b.cur - b.start)` gives retail's `mov start,%ecx; mov cur,%eax; sub
// %ecx,%eax`, but then pushes ecx where retail pushes the constant
// address of g_ServerMsg.data.
// The text senders of this file (a note for UnitCreate, UnitJoin,
// UnitInvite, UnitDisband, ListUnits). In retail each sender site is the
// same sequence: the stores of the text buffer (start, size 0x400, end,
// cur = data + 1), the byte 8, then a call of TextBufAdd (0x49aa00), then
// the length as start loaded before cur. The first site of ListUnits and
// of UnitInvite also calls ReaderInit (0x4a1900); the last site of
// ListUnits, of UnitCreate and one site of UnitInvite have the copy and
// strlen in line. Thus retail has one inline source (SendTextToPlayer,
// SendTextToKey, SendTextToTeam on an inline text buffer with inline
// Init and Add) and the differences between the sites are the inline
// budget of VC6. Tried: SendText written on a TEXTBUF with inline
// TextBufInit and TextBufAdd defined in this file (SendTextToPlayer, Key
// and Team stay identical), all sites through SendTextToX, the body of
// SendText in each SendTextToX, inline helpers for the length and the
// byte, 0 to 15 dummy statements in TextBufAdd. No form gave the call
// sequence of retail for one of the five functions; the nearest forms
// call Add at some sites, but not at the sites of retail.
static inline void SendUnitText(int team, char *text)
{
    TEXTBUF b;

    g_SendFlags = SEND_TEAM | SEND_STATE89;
    g_SendTeam = team;
    b.start = g_ServerMsg.data;
    b.size = sizeof(g_ServerMsg.data);
    b.end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
    b.cur = g_ServerMsg.data + 1;
    *b.start = 8;
    TextBufAdd(&b, text);
    g_ServerMsg.len = b.cur - ((volatile TEXTBUF &)b).start;
    ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
}

// Sends a text (message 0xf, kind 8) to the player pl through a text
// buffer.
static inline void SendPlayerText(SVRPLAYER *pl, char *text)
{
    TEXTBUF b;

    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    b.start = g_ServerMsg.data;
    b.size = sizeof(g_ServerMsg.data);
    b.end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
    b.cur = g_ServerMsg.data + 1;
    *b.start = 8;
    TextBufAdd(&b, text);
    g_ServerMsg.len = b.cur - ((volatile TEXTBUF &)b).start;
    ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x4b1f70: the units of the team of the player pl and their members
// (texts to pl).
// near (size exact): one register (retail loads b.start of the texts of
// the members into edx, here ecx). The volatile read of b.start in
// SendPlayerText gives retail's load of b.start before b.cur.
void ListUnits(SVRPLAYER *pl)
{
    char text[0x800];
    TEXTBUF m;
    TEXTBUF b;
    UNIT *u;
    UNITNODE *n;
    int count;

    count = 0;
    for (u = g_Units->head; u; u = u->next) {
        if (u->kind != pl->team)
            continue;
        count++;
        sprintf(text, "Unit (#%ld): \"%s\" (%ld member(s))", u->id, u->name, u->count);
        g_SendFlags = SEND_PLAYER;
        g_SendPlayer = pl;
        ReaderInit((MSGREADER *)&b, g_ServerMsg.data, sizeof(g_ServerMsg.data));
        PutChar(b.cur, b.end, 8);
        TextBufAdd(&b, text);
        g_ServerMsg.len = b.cur - b.start;
        ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
        for (n = u->head; n; n = n->next) {
            sprintf(text, "  (%ld) %s", ((SVRPLAYER *)n->obj)->id, ((SVRPLAYER *)n->obj)->name);
            SendPlayerText(pl, text);
        }
    }
    if (!count) {
        sprintf(text, "There are no units created on your team.");
        g_SendFlags = SEND_PLAYER;
        g_SendPlayer = pl;
        SendText(text);
    }
}

extern "C" int BuildCharText(char *buf, int size, char c, char *s); // 0x4230d0 (clientmsg.cpp)

// The player pl leaves its unit (a text to the team of the unit); an
// empty unit is disbanded.
static inline void LeaveUnit(SVRPLAYER *pl)
{
    UNITNODE *node = (UNITNODE *)pl->unknownadde0;
    UNIT *unit;
    char text[0x400];

    if (!node) {
        char none[0x400];

        sprintf(none, "You do not belong to a unit.");
        SendTextToPlayer(pl, none);
        return;
    }
    unit = node->unit;
    sprintf(text, "Player #%ld \"%s\" has left unit #%ld \"%s\".", pl->id, pl->name, unit->id, unit->name);
    g_SendTeam = unit->kind;
    g_SendFlags = SEND_TEAM | SEND_STATE89;
    g_ServerMsg.len = BuildCharText(g_ServerMsg.data, sizeof(g_ServerMsg.data), 8, text);
    ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
    UnitRemove(&node);
    pl->unknownadde0 = 0;
    if (!unit->count)
        UnitDisband(unit);
}

// near: retail calls UnitRemove here (the inline budget); ours inlines it.
// The name UnitRemove is correct. Hypothesis for UnitCreate, UnitJoin,
// UnitInvite, UnitDisband and ListUnits: retail has one inline source for
// all texts (SendTextToPlayer / Key / Team with an inline text buffer:
// init = 0x4a1900, add = 0x49aa00). A usual site in retail has the four
// stores of the init, `movb $8`, a call of 0x49aa00, then the length
// from b.start and b.cur. The first site of ListUnits and UnitInvite
// also calls 0x4a1900; the last site of ListUnits and UnitCreate is
// fully inline (StrCopy and strlen). Tried: inline definitions of the
// init and the add in this file with a TEXTBUF-based SendText (the three
// SendTextTo functions stay identical), the body in each function or in
// one inline, inline helpers for the length and the 8, 0..15 dummy
// locals in the add: no variant gave retail's sequence of calls for one
// of the five functions.
// 0x4b2180: the player pl makes the unit name for its team and joins it
// (it leaves its unit first).
void UnitCreate(SVRPLAYER *pl, char *name)
{
    UNIT *unit;
    UNITNODE *node;
    char text[0x800];

    unit = UnitNew(g_Units, name, pl->team);
    if (!unit) {
        sprintf(text, "Unable to create unit \"%s\"!", name);
        SendPlayerText(pl, text);
        return;
    }
    if (pl->unknownadde0)
        LeaveUnit(pl);
    node = UnitAdd(unit, (OBJECT *)pl);
    if (!node) {
        sprintf(text, "Unable to create unit \"%s\"!", name);
        SendPlayerText(pl, text);
        UnitFree(&unit);
        return;
    }
    pl->unknownadde0 = (int *)node;
    sprintf(text, "Unit \"%s\" created.", unit->name);
    g_SendTeam = unit->kind;
    g_SendFlags = SEND_TEAM | SEND_STATE89;
    SendText(text);
}

// 0x4b2440: the player pl joins the unit (of its team; it leaves its
// unit first).
// near (size exact): registers. The volatile reads of b.start in the
// inline senders give retail's loads; then retail loads b.start into ecx
// (here edx), and the registers of the next pushes follow.
void UnitJoin(SVRPLAYER *pl, UNIT *unit)
{
    UNITNODE *node;
    char text[0x800];

    if (pl->team != unit->kind) {
        sprintf(text, "Cannot join units of different teams.");
        SendPlayerText(pl, text);
        return;
    }
    node = UnitAdd(unit, (OBJECT *)pl);
    if (!node) {
        sprintf(text, "Unable to join unit \"%s\"!", unit->name);
        SendPlayerText(pl, text);
        return;
    }
    if (pl->unknownadde0)
        LeaveUnit(pl);
    pl->unknownadde0 = (int *)node;
    pl->unknownaddec = 0;
    pl->unknownadde4 = 0;
    pl->unknownadde8 = 0;
    sprintf(text, "Player #%ld \"%s\" has joined unit #%ld \"%s\".", pl->id, pl->name, unit->id, unit->name);
    SendUnitText(unit->kind, text);
}

// Sends a text (message 0xf, kind 8) to the players of the key (in the
// states 8, 9) through a text buffer.
static inline void SendKeyText(int key, char *text)
{
    TEXTBUF b;

    g_SendFlags = SEND_KEY | SEND_STATE89;
    g_SendKey = key;
    b.start = g_ServerMsg.data;
    b.size = sizeof(g_ServerMsg.data);
    b.end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
    b.cur = g_ServerMsg.data + 1;
    *b.start = 8;
    TextBufAdd(&b, text);
    g_ServerMsg.len = b.cur - ((volatile TEXTBUF &)b).start;
    ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x4b2720: the player pl invites the player n into its unit (a text to
// the unit and to n); n joins at once if it asked to join the unit.
// near: retail loads b.start before b.cur for the lengths of the texts
// (as UnitDisband): the volatile read in SendKeyText gives the load, but
// in edx (retail ecx); the first text (ReaderInit) still subtracts from
// memory.
void UnitInvite(SVRPLAYER *pl, int n)
{
    UNITNODE *node;
    UNIT *unit;
    SVRPLAYER *to;
    char text[0x400];
    TEXTBUF b;

    node = (UNITNODE *)pl->unknownadde0;
    if (!node) {
        char none[0x400];

        sprintf(none, "You do not belong to a unit.");
        g_SendFlags = SEND_PLAYER;
        g_SendPlayer = pl;
        ReaderInit((MSGREADER *)&b, g_ServerMsg.data, sizeof(g_ServerMsg.data));
        PutChar(b.cur, b.end, 8);
        TextBufAdd(&b, none);
        g_ServerMsg.len = b.cur - b.start;
        ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
        return;
    }
    unit = node->unit;
    to = PlayerAt(n);
    if (!to || !to->used) {
        sprintf(text, "Player #%ld doesn't exist.", n);
        SendPlayerText(pl, text);
        return;
    }
    to->unknownadde8 = (int)unit;
    if (unit == (UNIT *)to->unknownadde4) {
        UnitJoin(to, unit);
        return;
    }
    sprintf(text, "Player #%ld \"%s\" has invited player #%ld \"%s\" to join your unit.", pl->id, pl->name, to->id, to->name);
    if (unit)
        SendKeyText((int)unit, text);
    sprintf(text, "Unit #%ld \"%s\" has invited you to join.", unit->id, unit->name);
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = to;
    SendText(text);
    to->unknownaddec = 0x3c;
}

// 0x4b29d0: the unit is disbanded: each of its players leaves it (a text
// to the team for each), then the unit is freed.
// The second loop removes the node through a local (UnitRemove(&node),
// then the field of the player is set to 0, as LeaveUnit does): this
// gives retail's registers there, and the kind 8 of the texts in bl.
// near: 13 instructions, the registers of the second sprintf and
// SendUnitText only: retail loads unit->id into edx before the lea of
// the name (ours: the lea first, then the id into eax), and stores
// g_SendTeam before the pushes and g_SendFlags after them. Tried: the id
// in a local, the body of SendUnitText written in place with the team
// first, BuildCharText as LeaveUnit (a call, 34 bytes shorter).
void UnitDisband(UNIT *unit)
{
    char text[0x400];
    SVRPLAYER *pl;
    UNITNODE *node;
    int i;

    if (!unit)
        return;
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
        if (pl->used && pl->unknownadde0 && ((UNITNODE *)pl->unknownadde0)->unit == unit) {
            sprintf(text, "Player #%ld \"%s\" has left unit #%ld \"%s\".", pl->id, pl->name, unit->id, unit->name);
            SendUnitText(unit->kind, text);
        }
    sprintf(text, "Unit #%ld \"%s\" has been disbanded.", unit->id, unit->name);
    SendUnitText(unit->kind, text);
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
        if (pl->used && (node = (UNITNODE *)pl->unknownadde0) != 0 && node->unit == unit) {
            UnitRemove(&node);
            pl->unknownadde0 = 0;
        }
    UnitFree(&unit);
}
