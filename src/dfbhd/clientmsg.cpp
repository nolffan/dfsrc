// clientmsg.cpp -- the handlers of the messages from the server to the
// client: the canned messages and the chat (STRCND*, STRCLI*), the fire
// missions, the emotes, the end of the mission, the state of the vehicles,
// the GOTO orders; and the builders of the messages of the client.
// Reconstructed for dfsrc from dfbhd.exe (0x41d6d0..0x424490); the
// eighteenth object of the link. The name of the file is ours. Only some
// functions are written.

#include <stdio.h>
#include <string.h>
#include "object.h"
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
}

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

// 0x421400: sends the join request.
void SendJoinInfo(void)
{
    g_Msg.len = BuildJoinMsg(g_Msg.data, 0x400, &g_JoinInfo);
    g_Net.Send(6, 1, -1, g_Msg.data, g_Msg.len);
}

// 0x421980
void Msg421980(int from, int a, int b)
{
    if (g_71f4c8 < 6)
        g_71f4c8 = 6;
    Unknown468480(a, b);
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

// 0x421ef0: two values of a player of the list.
void Msg421ef0(int from, unsigned short *msg)
{
    unsigned short v = msg[1];
    PLAYER *pl = FindPlayerKey(g_PlayerList, (int)&g_Objects[msg[0]]);

    if (pl)
        SetPlayer13(pl, (unsigned char)v & 0x7f, (unsigned char)v >> 7);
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
