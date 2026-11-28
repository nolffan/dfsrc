// clientmsg.cpp -- the handlers of the messages from the server to the
// client: the canned messages and the chat (STRCND*, STRCLI*), the fire
// missions, the emotes, the end of the mission, the state of the vehicles,
// the GOTO orders; and the builders of the messages of the client.
// Reconstructed for dfsrc from dfbhd.exe (0x41d6d0..0x424490); the
// eighteenth object of the link. The name of the file is ours. Only some
// functions are written.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "object.h"
#include "objtype.h"
#include "client.h"

// The place of an artillery or smoke round.
struct ARTYPOS {
    int x, y, z;
    int radius;                                 // +0x0c
    int unknown10;
    int z2;                                     // +0x14
};

extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount(void);

extern "C" {
int InitPlayerList(int n);                                   // 0x428a70
int BuildJoinMsg(char *buf, int size, struct JOININFO *info); // 0x422cd0
void Unknown468480(int a, int b);                            // 0x468480
void SendJoinInfo(void);
void Msg421980(int from, int a, int b);
void Msg4228e0(int from, int *msg);
void Msg422360(int from, int a, int b);
void Msg4229e0(int from, short *msg);
int ReadBytes(void *dst, char *src, int n);
void NetSend(int type, int a, int to, void *data, int len);
void Send13(short v);
void MsgObjSide(int from, short *msg);
void StrCopy(char *dst, char *src, int size);                // 0x446ed0
void Msg421ef0(int from, unsigned short *msg);
void MsgPingTime(int from, char *msg);
int BuildCharText(char *buf, int size, char c, char *s);
int BuildKeyMsg(char *buf, int size, char id, char *text);
int BuildText(char *buf, int size, char *s);
void FireArty(OBJECT *obj, struct ARTYPOS *pos, int kind);   // 0x43cb00
void FireSmoke(OBJECT *obj, struct ARTYPOS *pos, int kind);  // 0x43dd70
void Unknown45f8b0(int a);                                   // 0x45f8b0
void SetGameScreen(int a, int b, int c, int d, int e);       // 0x45f8c0
void ShowMessage(void *text);                                // 0x462cb0
void PlayEffect(void *effect, OBJECT *obj);                  // 0x4944f0
void *FormatText(char *group, char *id, int color, int unknown); // 0x4b4e50
void PlaySample(int sound);                                  // 0x4be3a0
void *FindSound(char *name, void *cache);                    // 0x562a40
void MsgJoined(int from, char *msg);
void MsgReplayTime(int from, short *msg);
void MsgArty(int from, char *msg);
void MsgFireMission(int from, char *msg);
void MsgUnknown420b20(int from, unsigned char *msg);
void MsgMissionOver(int from, char *msg);
void MsgSide(int from, char *msg);
void MsgUnknown420be0(int from, char *msg);
void MsgPlayerNames(int from, char *msg);
void MsgEmote(int from, unsigned char *msg);
void MsgEnd(int from, char *msg);
void MsgCrcRequest(int from, char *msg);
void MsgUnknown421070(int from, char *msg);
void MsgAttrMask(int from, char *msg);
void MsgServerInfo(int from, char *msg);
int CrcAll(void);                                            // 0x4ca980
int CrcSlot(int slot);                                       // 0x4ca990
int BuildUnknown4233d0(char *buf, int size, int a, int b);   // 0x4233d0
void SetAttrMask(unsigned int mask);                         // 0x418d80
int BuildObjId(int *buf, int size, OBJECT *obj);
int BuildShort(short *buf, int size, short v);
int BuildInt2(int *buf, int size, int a, int b);
int BuildUnknown423580(int *buf, int size, int v);
int BuildUnknown423710(int *buf, int size);
int BuildUnknown423730(int *buf, int size, int v);
void AddNote(NOTE *note);
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int a);          // 0x55f260
void DropObject(OBJECT *obj);                                // 0x43d420
void TakeObject(OBJECT *holder, OBJECT *obj);                // 0x43d310
void Unknown4890f0(void);                                    // 0x4890f0
void Unknown475460(OBJECT *obj);                             // 0x475460
char *MenuText(char *section, char *key);                    // 0x4b4e50
char *ExpandText(char *text, char *a, char *b, char *c);     // 0x469890
void Report(char *text, int color, int unknown);             // 0x462eb0
int FindSoundSet(char *name, void *sets);                    // 0x562a40
int PlaySoundSet(int soundset, VECTOR *pos, OBJECT *obj);    // 0x4be5d0
void MsgCarried(int from, char *msg);
void MsgJoinSide(int from, char *msg);
void MsgSoundName(int from, char *msg);
void MsgDoor(int from, char *msg);
void MsgPlayerInfo(int from, char *msg);
PLAYER *AddPlayer(PLAYERLIST *l, int i);                     // 0x428690
void RemovePlayer(PLAYER *p);                                // 0x4286f0
void SetPlayerName(PLAYER *p, char *s);                      // 0x4287d0
void SetPlayerText18(PLAYER *p, char *s);                    // 0x428800
void SetPlayerText1c(PLAYER *p, char *s);                    // 0x428830
void SetPlayerKey(PLAYER *p, int key);                       // 0x428860
void SetPlayerId(PLAYER *p, int id);                        // 0x428870
void SetPlayer11(PLAYER *p, int v);                         // 0x428880
void SetPlayer29(PLAYER *p, int v);                         // 0x4288c0
int SplitArgs(char *text, char *buf, char **argv);           // 0x431b70
int SameWord(char *a, char *b);                              // 0x431c10
EVENT *GetEvent(void);                                       // 0x494110
void ClientGoto(int from, char *text);
void MsgStats(int from, char *msg);
void MsgPlayers(int from, char *msg);
void MsgPlayerGone(int from, char *msg);
void MsgKilled(int from, char *msg, int len);
void MsgGameInfo(int from, char *msg, int len);
void MsgObjSide2(int from, char *msg);
void MsgCounter(int from, char *msg);
int Distance(int adx, int ady, int adz);                     // 0x55e6a0
void MsgGameOverStats(int from, char *msg, int len);
void Unknown51a2b0(void);                                    // 0x51a2b0
void Unknown51d380(void);                                    // 0x51d380
void MsgPlayerValues(int from, char *msg, int len);
void SetPlayer24(PLAYER *p, int v);                          // 0x4288b0
int BuildStateMsg(int *buf, int size);                       // 0x428330
}

// The buffer of the statistics of the end of the game (0x71f3e0).
class CDataBuf {
public:
    char *Data(void);                                        // 0x446910
    int Length(void);                                        // 0x446920
    void Reset(int a);                                       // 0x446930
    void Seek(int a, int pos);                               // 0x446960
    void Write(void *data, int size);                        // 0x446ad0
};

// A column of the statistics (8 bytes).
struct STATSCOLUMN {
    int kind;                                   // +0x00
    char flags;                                 // +0x04
};

// A player of the statistics (0xa4 bytes).
struct STATSPLAYER {
    int id;                                     // +0x00
    char name[0x20];                            // +0x04, "name clan"
    char side;                                  // +0x24
    char unknown25;                             // +0x25
    int unknown28;                              // +0x28
    int unknown2c;                              // +0x2c
    int unknown30;                              // +0x30
    int unknown34;                              // +0x34
    int unknown38;                              // +0x38
    int unknown3c;                              // +0x3c
    int unknown40;                              // +0x40
    int values[24];                             // +0x44, one for each column
};

// The statistics of the end of the game (0x9f72e0).
struct GAMESTATS {
    int kind;                                   // +0x00
    int unknown04;                              // +0x04
    int unknown08;                              // +0x08
    int numcols;                                // +0x0c
    STATSCOLUMN cols[24];                       // +0x10
    int numplayers;                             // +0xd0
    STATSPLAYER players[64];                    // +0xd4
    int numteams;                               // +0x29d4
    int teams[8][24];                           // +0x29d8
};

extern CDataBuf g_StatsBuf;                                  // 0x71f3e0
extern GAMESTATS g_GameStats;                                // 0x9f72e0
extern int g_71f1a8;                                         // 0x71f1a8
extern int g_95baf4;                                         // 0x95baf4
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_7c71f0;                                         // 0x7c71f0

extern OBJECT *g_CounterObj;                                 // 0x7c7204
extern int g_CounterKind;                                    // 0x7c7208
extern int g_CounterState;                                   // 0x7c720c
extern int g_CounterTime;                                    // 0x7c7210
extern int g_CounterTime2;                                   // 0x7c7214
extern int g_CounterTime3;                                   // 0x7c7218

// The game information of the server (0xcc bytes, 0x7c7294).
struct GAMEINFO {
    int kind;                                   // +0x00
    char name[32];                              // +0x04
    char text[32];                              // +0x24
    int values[15];                             // +0x44
    int count;                                  // +0x80
    int extra0;                                 // +0x84
    int extra[17];                              // +0x88
};

extern GAMEINFO *g_GameInfo;                                 // 0x7c7294

// A statistic of the game (0x7c7278).
struct STATENTRY {
    int a, b, c;
};

// A player of the game and its object (0x7c7280).
struct PLAYERREF {
    OBJECT *obj;
    PLAYER *player;
};

extern STATENTRY *g_Stats;                                   // 0x7c7278
extern int g_NumStats;                                       // 0x7c727c
extern PLAYERREF *g_PlayerRefs;                              // 0x7c7280
extern int g_NumPlayerRefs;                                  // 0x7c7284
extern int g_ClientUnknown71f4bc;                            // 0x71f4bc
extern int g_ClientConnected;                                // 0x71f4c0

extern char g_7c7236;                                        // 0x7c7236

// Copies the text at src (at most size bytes) to dst, if dst is not 0;
// returns the size of the text with its end.
inline int ReadText(char *dst, char *src, int size)
{
    int n = strlen(src);

    if (dst)
        StrCopy(dst, src, size);
    return n + 1;
}

extern OBJECT *g_Player;                                     // 0x96c290
extern OBJECT *g_7c721c;                                     // 0x7c721c
extern DOOR g_Doors[];                                       // 0x87a7d8
extern OBJECT g_SoundObj;                                    // 0x71e500, the place of a sound

extern int g_7c7250;                                         // 0x7c7250
extern int g_7c7270;                                         // 0x7c7270
extern int g_7c7274;                                         // 0x7c7274
extern NOTE g_Notes[16];                                     // 0x71e018

// The settings of the server (0x71e4c8).
struct SERVERINFO {
    int unknown00;
    int unknown04;
    int unknown08;
    int gametype;                               // +0x0c
    int unknown10;
    int unknown14;
    int unknown18;
    int unknown1c;
    int unknown20;
    int unknown24;
    char unknown28;
    char unknown29;
    char unknown2a;
    char unknown2b;
    char unknown2c;
    char unknown2d;
    char unknown2e;
};

extern SERVERINFO g_ServerInfo;                              // 0x71e4c8
extern int g_GameType;                                       // 0x9f21a4

extern OBJECT *g_Objects;                                    // 0x715900
extern int g_ClientLevel;                                    // 0x71f4c8
extern char g_ServerName[];                                  // 0x7c6524
extern int g_ClientJoined;                                   // 0x7c71c8
extern char g_7c7234;                                        // 0x7c7234
extern char g_7c7235;                                        // 0x7c7235
extern int g_96c3e0;                                         // 0x96c3e0
extern int g_96c42c;                                         // 0x96c42c
extern char g_96c4b0;                                        // 0x96c4b0
extern char g_96c4b1;                                        // 0x96c4b1
extern int g_96c4c8;                                         // 0x96c4c8
extern char g_PlayerName2[];                                 // 0x9f1f62
extern int g_9f217c;                                         // 0x9f217c
extern int g_Replay;                                         // 0x9f2190
extern int g_ReplayLevelOn;                                  // 0x9f2194
extern int g_ReportColor2;                                   // 0x9f3674
extern int g_9f36c0;                                         // 0x9f36c0
extern int g_GameScreen;                                     // 0x9f3704
extern int g_9f3710;                                         // 0x9f3710
extern int g_ReplayTime;                                     // 0x9f3740
extern int g_MissionsOver;                                   // 0x9f52bc
extern char g_SoundCache[];                                  // 0x9fb900
extern int g_SoundDenied;                                    // 0xa021cc
extern int g_SoundOk;                                        // 0xa021c8
extern struct JOININFO g_JoinInfo;                           // 0x71f418
extern int g_71f4c8;                                         // 0x71f4c8
extern int g_9f2190;                                         // 0x9f2190
extern int g_7c723c;                                         // 0x7c723c, the ping time
extern int g_7c7250, g_7c7254;                               // 0x7c7250, 0x7c7254
extern short g_7c7244, g_7c7246, g_7c7248;                   // 0x7c7244

// An object of the game at 0xa033c8.
class CUnknowna033c8 {
public:
    void Unknown4c2680(int a, int b);                        // 0x4c2680
};

extern CUnknowna033c8 g_a033c8;                              // 0xa033c8

// 0x420970: the server accepts the client.
void MsgJoined(int from, char *msg)
{
    char *p = msg;

    g_ClientJoined = MSGREAD(p, int);
    if (g_ClientJoined >= 0 && g_ClientJoined) {
        p += 0x10;
        g_9f217c = MSGREAD(p, char);
        g_7c7234 = MSGREAD(p, char);
        g_7c7235 = MSGREAD(p, char);
        if (!g_PlayerList)
            InitPlayerList(g_7c7235);
    }
}

// 0x4209c0
void MsgReplayTime(int from, short *msg)
{
    if (g_Replay) {
        if (*msg < 0)
            g_ReplayTime = -1;
        else
            g_ReplayTime = *msg * 0x3e;
    }
}

// 0x420a00: an artillery or smoke round of another player.
void MsgArty(int from, char *msg)
{
    char *p;
    int kind;
    int sub;
    int id;
    ARTYPOS pos;
    OBJECT *obj;

    if (!g_Replay) {
        p = msg;
        kind = MSGREAD(p, char);
        sub = MSGREAD(p, char);
        id = MSGREAD(p, short);
        pos.x = MSGREAD(p, int);
        pos.y = MSGREAD(p, int);
        pos.z = MSGREAD(p, int);
        pos.radius = MSGREAD(p, short) << 16;
        // The retail compares the sign-extended id with 0xffff: an id of
        // -1 never gives "no object" (docs/RETAIL_BUGS.md).
        if (id == 0xffff)
            obj = 0;
        else
            obj = &g_Objects[id];
        pos.z2 = pos.z;
        if (kind == 0)
            FireArty(obj, &pos, sub);
        else if (kind == 2)
            FireSmoke(obj, &pos, sub);
    }
}

// 0x420ab0: the answer to a fire mission request.
void MsgFireMission(int from, char *msg)
{
    if (*msg) {
        PlaySample(g_SoundOk);
        ShowMessage(FormatText("Fire Missions", "REQUESTOK", g_ReportColor2, 0x3a2));
    } else {
        PlaySample(g_SoundDenied);
        ShowMessage(FormatText("Fire Missions", "REQUESTDENIED", g_ReportColor2, 0x3a2));
    }
}

// 0x420b20
void MsgUnknown420b20(int from, unsigned char *msg)
{
    g_96c4c8 = *msg;
}

// 0x420b40: the mission is over.
void MsgMissionOver(int from, char *msg)
{
    if (!g_Replay) {
        Unknown45f8b0(0);
        g_9f3710 = 1;
        g_GameScreen = 4;
        g_96c4b0 = 0;
        g_96c4b1 = 0;
        g_9f36c0 = 0;
        g_96c3e0 = 0;
        g_96c42c = 0;
    }
    g_MissionsOver++;
}

// 0x420b90: the side and the class of an object.
void MsgSide(int from, char *msg)
{
    OBJECT *obj;
    char c;

    if (!g_Replay) {
        c = msg[2];
        obj = &g_Objects[msg[0]];
        if (obj->used) {
            obj->side = msg[1];
            obj->wantspeed = c & 0x7f;
        }
    }
}

// 0x420be0
void MsgUnknown420be0(int from, char *msg)
{
    if (!g_Replay)
        SetGameScreen(3, 0, 0, 0, 0);
}

// 0x420c00: the names of the server and of the player.
void MsgPlayerNames(int from, char *msg)
{
    char *name2;

    if (!g_Replay) {
        if (g_ClientLevel < 1)
            g_ClientLevel = 1;
        name2 = msg + strlen(msg) + 1;
        strcpy(g_ServerName, msg);
        strcpy(g_PlayerName2, name2);
    }
}

// 0x420c80: an emote of a player.
void MsgEmote(int from, unsigned char *msg)
{
    char name[20];
    unsigned int emote;
    OBJECT *obj;
    int *anims;

    if (g_ReplayLevelOn) {
        emote = msg[0];
        sprintf(name, "EMO%i", emote);
        obj = &g_Objects[msg[1]];
        if (obj->used) {
            anims = *(int **)(OBJF(obj, char *, 0x27c) + 0x48);
            if (anims[emote + 0x14] != anims[0]) {
                OBJF(obj, int, 0x164) = emote + 0x14;
                OBJF(obj, int, 0x160) = 0;
            }
            PlayEffect(FindSound(name, g_SoundCache), obj);
        }
    }
}

// 0x420d20: the end of the game (the reason).
void MsgEnd(int from, char *msg)
{
    if (!g_Replay) {
        switch (*msg) {
        case 2:
            SetGameScreen(0x2e, 0, 0, 0, 0);
            return;
        case 3:
            g_GameScreen = 7;
            return;
        case 4:
            g_GameScreen = 9;
            return;
        case 5:
            g_GameScreen = 10;
            return;
        case 6:
            g_GameScreen = 11;
            return;
        }
        SetGameScreen(3, 0, 0, 0, 0);
    }
}

// 0x420db0: the place of an object that is carried (0xffb, 0xffd, 0xfff:
// the flags and the boxes), its holder and its carrier.
// near: the message reads (MSGREAD) and the registers.
void MsgCarried(int from, char *msg)
{
    char *p = msg;
    int id = MSGREAD(p, short);
    int flags = MSGREAD(p, unsigned char);
    int x = MSGREAD(p, int);
    int y = MSGREAD(p, int);
    int z = MSGREAD(p, int);
    int holder = MSGREAD(p, unsigned short);
    int carrier = MSGREAD(p, unsigned short);
    OBJECT *obj = &g_Objects[id];
    OBJDEF *def = obj->def;
    OBJECT *h;
    int moved;

    if (!def || (def->kind != 0xffb && def->kind != 0xffd && def->kind != 0xfff))
        return;
    if (!g_9f2190) {
        moved = obj->pos.x != x || obj->pos.y != y || obj->pos.z != z;
        obj->flags = (obj->flags & ~0xff) | flags;
        obj->pos.x = x;
        obj->pos.y = y;
        obj->pos.z = z;
        if (carrier)
            obj->carrier = &g_Objects[carrier - 1];
        else
            obj->carrier = 0;
        if (obj->unknown12c)
            PlaceMatrixEx(&OBJF(obj, MATRIX, 0x88), &obj->place, obj->unknown12c);
        else if (def->unknown184)
            PlaceMatrixEx(&OBJF(obj, MATRIX, 0x88), &obj->place, def->unknown184);
        else
            PlaceMatrix(&OBJF(obj, MATRIX, 0x88), &obj->place);
        if (holder) {
            h = &g_Objects[holder - 1];
            if (OBJF(obj, OBJECT *, 0x134) != h) {
                if (OBJF(obj, OBJECT *, 0x134))
                    DropObject(OBJF(obj, OBJECT *, 0x134));
                if (!OBJF(obj, OBJECT *, 0x134)) {
                    TakeObject(h, obj);
                    if (g_Player && h == g_Player && (g_GameType == 7 || g_GameType == 8))
                        Unknown4890f0();
                }
            }
            if (OBJF(obj, OBJECT *, 0x134)->holder != obj)
                TakeObject(h, obj);
        } else if (OBJF(obj, OBJECT *, 0x134))
            DropObject(OBJF(obj, OBJECT *, 0x134));
        if (moved)
            Unknown475460(obj);
    }
    if (g_GameType == 8 || g_GameType == 9) {
        if (holder)
            g_7c721c = &g_Objects[holder - 1];
        else
            g_7c721c = 0;
    }
}

// 0x421000: the server asks for the CRC of a weapon slot (-1: all).
void MsgCrcRequest(int from, char *msg)
{
    char *p;
    int slot;
    unsigned short key;
    int crc;
    char *q;

    if (!g_Replay) {
        p = msg;
        slot = MSGREAD(p, char);
        key = MSGREAD(p, unsigned short);
        if (slot == -1)
            crc = CrcAll();
        else
            crc = CrcSlot(slot);
        q = g_Msg.data;
        *q++ = slot;
        *(int *)q = crc ^ key;
        q += sizeof(int);
        SendMsgEnd(0x20, q);
    }
}

// 0x421070
void MsgUnknown421070(int from, char *msg)
{
    char *p;
    int a;
    unsigned short b;

    if (!g_Replay) {
        p = msg;
        a = MSGREAD(p, char);
        b = MSGREAD(p, unsigned short);
        g_Msg.len = BuildUnknown4233d0(g_Msg.data, 0x400, a, b);
        g_Net.Send(0x21, 1, -1, g_Msg.data, g_Msg.len);
    }
}

// 0x4210c0: a player joins a side (1) or leaves the game (2).
// near: the message read (MSGREAD).
void MsgJoinSide(int from, char *msg)
{
    char *p = msg;
    int kind = MSGREAD(p, char);
    char *name = p;
    int side;
    char *text;

    p += strlen(p) + 1;
    side = MSGREAD(p, char);

    if (kind == 1) {
        if (g_GameType != 0 && g_GameType != 4 && g_GameType != 9) {
            if (side == 1)
                text = MenuText("Client", "STRCLI12");
            else if (side == 2)
                text = MenuText("Client", "STRCLI13");
            else if (side == 3)
                text = MenuText("Client", "STRCLI14");
            else if (side == 4)
                text = MenuText("Client", "STRCLI15");
            else
                return;
        } else
            text = MenuText("Client", "STRCLI11");
    } else if (kind == 2)
        text = MenuText("Client", "STRCLI16");
    else
        return;
    text = ExpandText(text, name, 0, 0);
    if (text && *text)
        Report(text, 0xffafafaf, 0x3a2);
}

// 0x421180
void MsgAttrMask(int from, char *msg)
{
    SetAttrMask(*(unsigned short *)msg);
}

// 0x4211a0: the settings of the server.
void MsgServerInfo(int from, char *msg)
{
    char *p;

    if (g_ClientLevel < 1)
        g_ClientLevel = 1;
    p = msg;
    g_ServerInfo.unknown00 = MSGREAD(p, int);
    g_ServerInfo.unknown04 = MSGREAD(p, int);
    g_ServerInfo.unknown08 = MSGREAD(p, int);
    g_ServerInfo.gametype = MSGREAD(p, int);
    g_ServerInfo.unknown10 = MSGREAD(p, int);
    g_ServerInfo.unknown14 = MSGREAD(p, int);
    g_ServerInfo.unknown18 = MSGREAD(p, int);
    g_ServerInfo.unknown1c = MSGREAD(p, int);
    g_ServerInfo.unknown20 = MSGREAD(p, int);
    g_ServerInfo.unknown24 = MSGREAD(p, int);
    g_ServerInfo.unknown28 = MSGREAD(p, char);
    g_ServerInfo.unknown29 = MSGREAD(p, char);
    g_ServerInfo.unknown2a = MSGREAD(p, char);
    g_ServerInfo.unknown2b = MSGREAD(p, char);
    g_ServerInfo.unknown2c = MSGREAD(p, char);
    g_ServerInfo.unknown2d = MSGREAD(p, char);
    g_ServerInfo.unknown2e = MSGREAD(p, char);
    g_9f217c = MSGREAD(p, char);
    g_GameType = g_ServerInfo.gametype;
}

// 0x421290: a sound by its name: 0 a sample, 1 a sound at a place.
// near: the message read (MSGREAD).
void MsgSoundName(int from, char *msg)
{
    char *p;
    int kind;
    char *name;
    int x, y, z;
    int sound;

    if (g_ReplayLevelOn) {
        p = msg;
        kind = MSGREAD(p, char);
        name = p;
        p += strlen(p) + 1;
        if (kind == 1) {
            x = MSGREAD(p, short) << 16;
            y = MSGREAD(p, short) << 16;
            z = MSGREAD(p, short) << 16;
        } else {
            x = 0;
            y = 0;
            z = 0;
        }
        sound = FindSoundSet(name, g_SoundCache);
        if (sound) {
            if (kind == 0)
                PlaySample(sound);
            else if (kind == 1) {
                memset(&g_SoundObj, 0, sizeof(g_SoundObj));
                g_SoundObj.pos.x = x;
                g_SoundObj.pos.y = y;
                g_SoundObj.pos.z = z;
                PlaySoundSet(sound, &g_SoundObj.pos, &g_SoundObj);
            }
        }
    }
}

// 0x421360: the state of a door of an object (0 closed, 2 open).
// near: the message read (MSGREAD).
void MsgDoor(int from, char *msg)
{
    char *p = msg;
    OBJECT *obj = &g_Objects[MSGREAD(p, short)];
    int state = MSGREAD(p, short);
    int part = MSGREAD(p, unsigned char);
    int i = obj->firstdoor - 1 + part;
    DOOR *door;

    if (obj && obj->def && i > -1 && part && part <= obj->def->numdoors) {
        door = &g_Doors[i];
        door->state = state;
        switch (state) {
        case 0:
            OBJF(door, int, 4) = 0;
            break;
        case 2:
            OBJF(door, int, 4) = 0x10000;
            break;
        case 1:
        case 3:
            break;
        }
        door->state = state;
    }
}

// 0x421400: sends the join request.
void SendJoinInfo(void)
{
    g_Msg.len = BuildJoinMsg(g_Msg.data, 0x400, &g_JoinInfo);
    g_Net.Send(6, 1, -1, g_Msg.data, g_Msg.len);
}

// 0x421440: the changes of a player of the list (the flags say which
// fields follow; 0x80: the player is gone). Then asks for the next player
// if this one was asked for.
// near: the message read (MSGREAD) of the last field.
void MsgPlayerInfo(int from, char *msg)
{
    char *p = msg;
    unsigned char index = MSGREAD(p, unsigned char);
    unsigned char flags = MSGREAD(p, unsigned char);
    char gone = flags & 0x80;
    unsigned char id;
    OBJECT *obj;
    PLAYER *pl;
    char *s;
    unsigned char v;
    char *q;
    char name[16];
    char text[16];

    if (!gone) {
        id = MSGREAD(p, unsigned char);
        obj = &g_Objects[id];
    } else {
        id = 0xff;
        obj = 0;
    }
    pl = GetPlayer(g_PlayerList, index);
    if (gone) {
        if (pl) {
            RemovePlayer(pl);
            if (obj) {
                OBJF(obj, char, 0xc8) = 0;
                OBJF(obj, char, 0x17c) = 0;
                obj->side = 0;
            }
        }
    } else {
        if (pl || (pl = AddPlayer(g_PlayerList, index)) != 0) {
            SetPlayerKey(pl, (int)obj);
            if (obj)
                SetPlayerId(pl, id);
            else
                SetPlayerId(pl, -1);
        }
        if (flags & 1) {
            p += ReadText(name, p, 16);
            if (pl) {
                SetPlayerName(pl, name);
                if (obj)
                    StrCopy(&OBJF(obj, char, 0xc8), name, 16);
            }
        }
        if (flags & 2) {
            p += ReadText(text, p, 16);
            if (pl) {
                SetPlayerText18(pl, text);
                if (obj)
                    StrCopy(&OBJF(obj, char, 0x17c), text, 16);
            }
        }
        if (flags & 0x10) {
            s = p;
            p += strlen(p) + 1;
            if (pl)
                SetPlayerText1c(pl, s);
        }
        if (flags & 4) {
            gone = MSGREAD(p, char);
            if (pl) {
                SetPlayer11(pl, gone);
                if (obj)
                    obj->side = gone;
            }
        }
        if (flags & 8) {
            v = MSGREAD(p, unsigned char);
            if (pl)
                SetPlayer13(pl, v & 0x7f, (char)v >> 7 & 1);
        }
        if (flags & 0x20) {
            gone = MSGREAD(p, char);
            if (pl)
                SetPlayer29(pl, gone);
        }
    }
    if (index == g_7c7236) {
        if (g_7c7236 >= 0 && g_7c7236 < g_7c7235) {
            q = g_Msg.data;
            *q++ = ++g_7c7236;
            *q++ = 0x37;
            SendMsgEnd(0x22, q);
        } else
            g_7c7236 = -1;
    }
}

// 0x4216f0: the console command GOTO x y z moves the player.
void ClientGoto(int from, char *text)
{
    OBJECT *obj = g_Player;
    int argc;
    char buf[0x800];
    char *argv[0x40];

    argc = SplitArgs(text, buf, argv);
    if (argc >= 1 && SameWord(argv[0], "GOTO") && obj && argc == 4) {
        obj->pos.x = atoi(argv[1]);
        obj->pos.y = atoi(argv[2]);
        obj->pos.z = atoi(argv[3]);
    }
}

// 0x421780: the statistics of the game (three values each).
// near: the message read (MSGREAD).
void MsgStats(int from, char *msg)
{
    char *p;
    int n;
    STATENTRY *e;

    if (g_Stats) {
        free(g_Stats);
        g_Stats = 0;
    }
    p = msg;
    g_NumStats = 0;
    n = MSGREAD(p, short);
    if (n) {
        e = (STATENTRY *)malloc(n * sizeof(STATENTRY));
        g_Stats = e;
        if (e) {
            for (; n > 0; n--) {
                e->a = MSGREAD(p, int);
                e->b = MSGREAD(p, int);
                e->c = MSGREAD(p, int);
                e++;
                g_NumStats++;
            }
        }
    }
}

// 0x421810: the players of the game and their objects.
// near: the message read (MSGREAD) and the registers.
void MsgPlayers(int from, char *msg)
{
    char *p;
    int n;
    int index;
    int id;
    PLAYER *pl;
    PLAYERREF *e;

    if (g_PlayerRefs) {
        free(g_PlayerRefs);
        g_PlayerRefs = 0;
    }
    p = msg;
    g_NumPlayerRefs = 0;
    n = MSGREAD(p, char);
    if (n) {
        e = (PLAYERREF *)malloc(n * sizeof(PLAYERREF));
        g_PlayerRefs = e;
        if (e && g_PlayerList) {
            for (; n > 0; n--) {
                index = MSGREAD(p, char);
                id = MSGREAD(p, short);
                pl = GetPlayer(g_PlayerList, index);
                if (!pl)
                    pl = AddPlayer(g_PlayerList, index);
                e->player = pl;
                e->obj = id != -1 ? &g_Objects[id] : 0;
                e++;
                g_NumPlayerRefs++;
            }
        }
    }
}

// 0x4218f0: a player of the list is gone; asks for the list again.
// near: retail loads g_7c7234 with mov and and $0xff.
void MsgPlayerGone(int from, char *msg)
{
    int index = *msg;
    PLAYER *pl = GetPlayer(g_PlayerList, index);
    char *q;

    if (pl)
        SetPlayer13(pl, 0, 0);
    if (index != (unsigned char)g_7c7234) {
        q = g_Msg.data;
        *q++ = index;
        *q++ = 0x37;
        SendMsgEnd(0x22, q);
        SendEmptyMsg(0x23);
    }
}

// 0x421980
void Msg421980(int from, int a, int b)
{
    if (g_71f4c8 < 6)
        g_71f4c8 = 6;
    Unknown468480(a, b);
}

// 0x4219b0: the objects in the message are destroyed; the client confirms
// it.
// near: the message read (MSGREAD) and the registers.
void MsgKilled(int from, char *msg, int len)
{
    unsigned short *p = (unsigned short *)msg;
    unsigned short *end = (unsigned short *)(msg + len);
    int first = *p++;
    int n = end - p;
    OBJECT *obj;
    short *q;

    if (n > 0) {
        for (; n; n--) {
            obj = &g_Objects[*p++];
            obj->health = 0;
            if (!(obj->flags & 4)) {
                GetEvent()->kind = 0;
                if (obj->func22c)
                    obj->func22c(obj, 4, 1);
            }
        }
        *(int *)g_Msg.data = g_ClientUnknown71f4bc;
        *(int *)(g_Msg.data + 4) = g_ClientConnected;
        q = (short *)(g_Msg.data + 8);
        *q++ = first;
        SendMsgEnd(0x28, q);
    }
}

// 0x421a70: the game information of the server (0: none).
// near: the message read (MSGREAD).
void MsgGameInfo(int from, char *msg, int len)
{
    GAMEINFO *info;
    char *p;

    if (!len) {
        if (g_GameInfo) {
            free(g_GameInfo);
            g_GameInfo = 0;
        }
    } else {
        info = (GAMEINFO *)malloc(sizeof(GAMEINFO));
        if (!info)
            return;
        memset(info, 0, sizeof(GAMEINFO));
        p = msg;
        info->kind = MSGREAD(p, char);
        p += ReadText(info->name, p, 32);
        p += ReadText(info->text, p, 32);
        info->values[0] = MSGREAD(p, int);
        info->values[1] = MSGREAD(p, int);
        info->values[2] = MSGREAD(p, int);
        info->values[3] = MSGREAD(p, int);
        info->values[4] = MSGREAD(p, int);
        info->values[5] = MSGREAD(p, int);
        info->values[6] = MSGREAD(p, int);
        info->values[7] = MSGREAD(p, int);
        info->values[8] = MSGREAD(p, int);
        info->values[9] = MSGREAD(p, int);
        info->values[10] = MSGREAD(p, int);
        info->values[11] = MSGREAD(p, int);
        info->values[12] = MSGREAD(p, int);
        info->values[13] = MSGREAD(p, int);
        info->values[14] = MSGREAD(p, int);
        info->count = MSGREAD(p, unsigned char);
        if (info->count) {
            info->extra0 = MSGREAD(p, char);
            info->extra[0] = MSGREAD(p, int);
            info->extra[1] = MSGREAD(p, int);
            info->extra[2] = MSGREAD(p, int);
            info->extra[3] = MSGREAD(p, int);
            info->extra[4] = MSGREAD(p, int);
            info->extra[5] = MSGREAD(p, int);
            info->extra[6] = MSGREAD(p, int);
            info->extra[7] = MSGREAD(p, int);
            info->extra[8] = MSGREAD(p, int);
            info->extra[9] = MSGREAD(p, int);
            info->extra[10] = MSGREAD(p, int);
            info->extra[11] = MSGREAD(p, int);
            info->extra[12] = MSGREAD(p, int);
            info->extra[13] = MSGREAD(p, int);
            info->extra[14] = MSGREAD(p, int);
            info->extra[15] = MSGREAD(p, int);
            info->extra[16] = MSGREAD(p, int);
        }
        g_GameInfo = info;
    }
}

// 0x421c90: the side of an object; a player asks for the list again.
// near: the message read (MSGREAD).
void MsgObjSide2(int from, char *msg)
{
    char *p = msg;
    int id = MSGREAD(p, short);
    OBJECT *obj = &g_Objects[id];
    char *q;

    if (!g_9f2190)
        obj->side = MSGREAD(p, char);
    if (obj->flags & 1) {
        q = g_Msg.data;
        *q++ = id;
        *q++ = 4;
        SendMsgEnd(0x22, q);
        SendEmptyMsg(0x23);
    }
}

// 0x421d20: the side of an object.
void MsgObjSide(int from, short *msg)
{
    short id = msg[0];
    short *p;

    if (!g_9f2190)
        g_Objects[msg[1]].side = (char)msg[2];
    p = (short *)g_Msg.data;
    *p++ = id + 1;
    SendMsgEnd(0x29, p);
}

// 0x421d90: the counter of an object (a timer that the HUD shows): the
// client keeps the one of the nearest object.
// near: the message read (MSGREAD).
void MsgCounter(int from, char *msg)
{
    char *p = msg;
    int id = MSGREAD(p, unsigned short);
    int kind = MSGREAD(p, unsigned char);
    int state = MSGREAD(p, unsigned char);
    int time = MSGREAD(p, unsigned char);
    int time2 = MSGREAD(p, unsigned char);
    OBJECT *obj = &g_Objects[id];
    int dx, dy, dz;
    int d1, d2;

    OBJF(obj, char, 0x266) = state;
    if (obj == g_CounterObj) {
        if (state != g_CounterState)
            g_CounterTime3 = time * 0x3e;
    } else if (g_CounterObj) {
        dx = abs(g_Player->pos.x - g_CounterObj->pos.x);
        dy = abs(g_Player->pos.y - g_CounterObj->pos.y);
        dz = abs(g_Player->pos.z - g_CounterObj->pos.z);
        d1 = Distance(dx, dy, dz);
        dx = abs(g_Player->pos.x - obj->pos.x);
        dy = abs(g_Player->pos.y - obj->pos.y);
        dz = abs(g_Player->pos.z - obj->pos.z);
        d2 = Distance(dx, dy, dz);
        if (d1 < d2 || d2 > 0x140000)
            return;
        g_CounterTime3 = time * 0x3e;
    }
    g_CounterTime2 = time2 * 0x3e;
    g_CounterTime = time * 0x3e;
    g_CounterState = state;
    g_CounterKind = kind;
    g_CounterObj = obj;
}

// 0x421ef0: two values of a player of the list.
void Msg421ef0(int from, unsigned short *msg)
{
    unsigned short v = msg[1];
    PLAYER *pl = FindPlayerKey(g_PlayerList, (int)&g_Objects[msg[0]]);

    if (pl)
        SetPlayer13(pl, (unsigned char)v & 0x7f, (unsigned char)v >> 7);
}

// 0x421f50: a part of the statistics of the end of the game. The parts go
// into g_StatsBuf; the client asks for the next part, and reads the whole
// block when it has all of it.
// near: the message read (MSGREAD) and the registers.
void MsgGameOverStats(int from, char *msg, int len)
{
    char *p = msg;
    char *end = msg + len;
    int total = MSGREAD(p, unsigned short);
    int offset = MSGREAD(p, unsigned short);
    int n = end - p;
    short *q;
    int i, j;
    STATSCOLUMN *col;
    STATSPLAYER *pl;
    int *v;
    char text[0x200];
    char name[32];
    char clan[32];

    if (!offset)
        g_StatsBuf.Reset(offset);
    if (n > 0) {
        g_StatsBuf.Seek(0, offset);
        g_StatsBuf.Write(p, n);
    }
    offset += n;
    if (offset < total) {
        q = (short *)g_Msg.data;
        *q++ = offset;
        SendMsgEnd(0x2b, q);
        return;
    }
    if (g_StatsBuf.Data() && g_StatsBuf.Length() > 0) {
        n = g_StatsBuf.Length();
        p = g_StatsBuf.Data();
        g_GameStats.kind = MSGREAD(p, char);
        g_GameStats.unknown04 = MSGREAD(p, short);
        g_GameStats.unknown08 = MSGREAD(p, short);
        g_GameStats.numcols = MSGREAD(p, char);
        for (i = 0, col = g_GameStats.cols; i < g_GameStats.numcols; i++, col++) {
            col->kind = MSGREAD(p, char);
            col->flags = MSGREAD(p, char);
        }
        g_GameStats.numplayers = MSGREAD(p, char);
        for (i = 0, pl = g_GameStats.players; i < g_GameStats.numplayers; i++, pl++) {
            clan[0] = 0;
            name[0] = 0;
            pl->id = MSGREAD(p, char);
            p += ReadText(clan, p, 32);
            p += ReadText(name, p, 32);
            pl->side = MSGREAD(p, char);
            pl->unknown25 = MSGREAD(p, char);
            pl->unknown28 = MSGREAD(p, short);
            pl->unknown2c = MSGREAD(p, short);
            pl->unknown30 = MSGREAD(p, short);
            pl->unknown38 = MSGREAD(p, short);
            pl->unknown34 = MSGREAD(p, short);
            pl->unknown3c = MSGREAD(p, short);
            pl->unknown40 = MSGREAD(p, short);
            for (j = 0, v = pl->values; j < g_GameStats.numcols; j++, v++)
                *v = MSGREAD(p, short);
            if (name[0])
                sprintf(text, "%s %s", name, clan);
            else
                strcpy(text, clan);
            StrCopy(pl->name, text, 16);
        }
        g_GameStats.numteams = MSGREAD(p, char);
        for (i = 0; i < g_GameStats.numteams; i++)
            for (j = 0, v = g_GameStats.teams[i]; j < g_GameStats.numcols; j++, v++)
                *v = MSGREAD(p, short);
    }
    g_71f1a8 = 1;
    Unknown51a2b0();
    if (g_95baf4 && g_Multiplayer && !g_7c71f0) {
        g_7c71f0 = 1;
        Unknown51d380();
    }
}

// 0x422270: the server measures the ping (the answer, or its own time).
void MsgPingTime(int from, char *msg)
{
    int t = MSGREAD(msg, int);
    char echo = MSGREAD(msg, char);
    char *p;

    if (!echo) {
        g_7c723c = GetTickCount() - t;
        return;
    }
    p = g_Msg.data;
    *(int *)p = t;
    p += sizeof(int);
    *p++ = 0;
    g_Msg.len = p - g_Msg.data;
    g_Net.Send(0x2c, 0, 0, g_Msg.data, g_Msg.len);
}

// 0x4222d0: the values of the players of the list; the client answers
// with its state.
// near: retail computes the first end - p; ours tests len.
void MsgPlayerValues(int from, char *msg, int len)
{
    char *p = msg;
    char *end = msg + len;
    int index;
    int v;
    PLAYER *pl;

    while (end - p > 0) {
        index = MSGREAD(p, char);
        v = MSGREAD(p, unsigned short);
        pl = GetPlayer(g_PlayerList, index);
        if (pl && pl->used)
            SetPlayer24(pl, v);
    }
    g_Msg.len = BuildStateMsg((int *)g_Msg.data, 0x400);
    g_Net.Send(0x3f, 1, 0, g_Msg.data, g_Msg.len);
}

// 0x422360
void Msg422360(int from, int a, int b)
{
    g_a033c8.Unknown4c2680(a, b);
}

// 0x4228e0
void Msg4228e0(int from, int *msg)
{
    int v = *msg;

    g_7c7250 = v;
    g_7c7254 = v;
}

// 0x4229e0
void Msg4229e0(int from, short *msg)
{
    g_7c7244 = *msg++;
    g_7c7246 = *msg++;
    g_7c7248 = 0;
}

// 0x422ca0: copies n bytes of the message (if dst is not 0); returns n.
int ReadBytes(void *dst, char *src, int n)
{
    char *p = src;

    if (dst)
        memcpy(dst, p, n);
    p += n;
    return p - src;
}

// 0x4230d0: a char and a text.
int BuildCharText(char *buf, int size, char c, char *s)
{
    char *p = buf;
    char *end = buf + size;
    int n;

    if (++p < end)
        p[-1] = c;
    n = end - p;
    if (n > 0) {
        if (s)
            StrCopy(p, s, n);
        else
            *p = 0;
        p += strlen(p) + 1;
    }
    return p - buf;
}

// 0x423130: the index of an object.
int BuildObjId(int *buf, int size, OBJECT *obj)
{
    int *p = buf;
    int *end = (int *)((char *)buf + size);

    if (++p < end)
        p[-1] = (unsigned int)((char *)obj - (char *)g_Objects) / sizeof(OBJECT);
    return (char *)p - (char *)buf;
}

// 0x423170
int BuildShort(short *buf, int size, short v)
{
    short *p = buf;
    short *end = (short *)((char *)buf + size);

    if (++p < end)
        p[-1] = v;
    return (char *)p - (char *)buf;
}

// 0x423340
int BuildInt2(int *buf, int size, int a, int b)
{
    int *p = buf;
    int *end = (int *)((char *)buf + size);

    if (++p < end)
        p[-1] = a;
    if (++p < end)
        p[-1] = b;
    return (char *)p - (char *)buf;
}

// 0x423370: an id and a key word (each letter with its halves swapped and
// xor 0xea).
int BuildKeyMsg(char *buf, int size, char id, char *text)
{
    char *p = buf;
    char *end = buf + size;

    if (++p < end)
        p[-1] = id;
    while (*text) {
        if (++p < end)
            p[-1] = ((*text >> 4) | (*text << 4)) ^ 0xea;
        text++;
    }
    if (++p < end)
        p[-1] = 0;
    return p - buf;
}

// 0x4234a0: a text.
int BuildText(char *buf, int size, char *s)
{
    char *p = buf;
    char *end = buf + size;
    int n = end - p;

    if (n > 0) {
        if (s)
            StrCopy(p, s, n);
        else
            *p = 0;
        p += strlen(p) + 1;
    }
    return p - buf;
}

// 0x423580
int BuildUnknown423580(int *buf, int size, int v)
{
    int *p = buf;
    int *end = (int *)((char *)buf + size);

    if (++p < end)
        p[-1] = g_7c7270;
    if (++p < end)
        p[-1] = v;
    return (char *)p - (char *)buf;
}

// 0x423710
int BuildUnknown423710(int *buf, int size)
{
    int *p = buf;
    int *end = (int *)((char *)buf + size);

    if (++p < end)
        p[-1] = g_7c7250;
    return (char *)p - (char *)buf;
}

// 0x423730
int BuildUnknown423730(int *buf, int size, int v)
{
    int *p = buf;
    int *end = (int *)((char *)buf + size);

    if (++p < end)
        p[-1] = g_7c7274;
    if (++p < end)
        p[-1] = v;
    return (char *)p - (char *)buf;
}

// 0x4237e0: a note replaces the note of the same id, or takes a free
// entry.
void AddNote(NOTE *note)
{
    NOTE *n;
    int i;

    i = 0;
    for (n = g_Notes; n->used && n->id != note->id; i++) {
        n++;
        if (n >= &g_Notes[16])
            return;
    }
    g_Notes[i] = *note;
}

// 0x4238a0
void NetSend(int type, int a, int to, void *data, int len)
{
    g_Net.Send(type, a, to, data, len);
}

// 0x423f00
void Send13(short v)
{
    short *p = (short *)g_Msg.data;

    *p++ = v;
    g_Msg.len = (char *)p - g_Msg.data;
    g_Net.Send(0x13, 0, 0, g_Msg.data, g_Msg.len);
}
