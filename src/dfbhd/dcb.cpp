// dcb.cpp -- the handlers of the messages from the server that create and
// change the objects of the client (the DCB, the data block of an
// object): new objects, their teams and classes, their deaths, the sounds
// and the items that the server sends.
// Reconstructed for dfsrc from dfbhd.exe (0x41a850..0x41cb60); the
// sixteenth object of the link. The name of the file is ours.

#include <string.h>
#include "object.h"
#include "client.h"

// The state of the client messages (0x88c bytes, 0x71e918).
struct CLIENTSTATE {
    char unknown000[0x884];
    int unknown884;                             // +0x884 (0x71f19c)
    int unknown888;
    CLIENTSTATE();
};

inline CLIENTSTATE::CLIENTSTATE()
{
    memset(this, 0, sizeof(*this));
    unknown884 = 1;
}

// The header of the map (items.cpp's MAPHEADER, 0x268 bytes).
struct MAPHDR {
    char unknown000[0x84];
    int unknown84;                              // +0x84
    char unknown088[0x268 - 0x88];
};

// A note of the server (10 bytes; 16 of them at 0x71e018).
struct NOTE {
    char id;                                    // +0x00
    char used;                                  // +0x01
    char unknown02[8];
};

static inline void CopyNote(NOTE *d, NOTE *s)
{
    if (d)
        *d = *s;
}

// Copies at most n - 2 characters of s to d.
static inline void StrCopy(char *d, char *s, int n)
{
    n--;
    if (d) {
        if (s) {
            while (*s) {
                *d++ = *s++;
                if (--n <= 1)
                    break;
            }
        }
        *d = 0;
    }
}

// A list of files (fileutil.cpp).
class CFileList {
public:
    CFileList();                                // 0x432e70
    ~CFileList();                               // 0x432e90
    char unknown00[0x28];
};

// An empty class.
struct CLIENTEMPTY {
    CLIENTEMPTY() {}
};

// A lock (0x4467e0).
class CLock {
public:
    CLock();                                    // 0x4467e0
    ~CLock();                                   // 0x446850
    char unknown00[0x10];
};

// Three counters that start at 0 (0x71f3d0).
struct CLIENTCOUNTS {
    int a;
    int b;
    int c;
    CLIENTCOUNTS() { a = 0; b = 0; c = 0; }
};

extern "C" {
void Error(char *message);                                   // 0x4c5ee0
OBJINFO *NewObjInfo(OBJECT *obj);                            // 0x416880
int SetCharValue(char id, char attr, float value);           // 0x419010
void EnableAttr(int attr, int on);                           // 0x418ea0
int CharAttrCheck(char id, int crc);                         // 0x419130
void CopyName(char *d, char *s, int n);                      // 0x446ed0
void Report(char *text, int color, int unknown);             // 0x462eb0
int FindObjDef(int id);                                      // 0x466cc0
void InitObject(OBJECT *obj);                                // 0x466ee0
void *GetUnknown494110(void);                                // 0x494110
void PlaceObject(int unknown, VECTOR *pos);                  // 0x4be910
void SetMapHeader(int unknown);                              // 0x518630
void Unknown51e070(void);                                    // 0x51e070
void Unknown51e0a0(short a, char b, char c, char d);         // 0x51e0a0
void Unknown5382e0(short a, char b, char c, int d, int e, int f, int g, int h); // 0x5382e0
void PlaySound3D(int a, int b, VECTOR *pos, int sound);      // 0x55c0e0
int FindSound(char *name, void *cache);                      // 0x562a40
void PlayerSay(int id, char *text, int unknown);             // 0x442c90
void MsgMapHeader(int from, char *msg);
void MsgRespawn(int from, char *msg);
void MsgClearCharValues(int from, char *msg);
void MsgOrder(int from, char *msg);
void MsgUnknown41b1b0(int from, char *msg);
void MsgUnknown41b1c0(int from, char *msg);
void MsgUnknown41b230(int from, char *msg);
void MsgCharCheck(int from, char *msg);
void MsgNewDcb(int from, char *msg);
void MsgDeath(int from, char *msg);
void MsgHit(int from, char *msg);
void MsgSound(int from, char *msg);
void MsgSay(int from, char *msg);
void MsgNote(int from, char *msg);
void MsgUnknown41bf90(int from, char *msg);
void MsgUnknown41bfa0(int from, char *msg);
void MsgUnknown41bfb0(int from, char *msg);
void MsgUnknown41bfc0(int from, char *msg);
void MsgUnknown41bff0(int from, int a, int b);
void MsgUnknown41c010(int from, int a, int b);
void MsgObjText(int from, char *msg);
void MsgWaypoint(int from, char *msg);
void MsgPing(int from, char *msg);
void Unknown4418b0(OBJECT *obj);                             // 0x4418b0
void Unknown485db0(int a, int b);                            // 0x485db0
void Unknown485eb0(int a, int b);                            // 0x485eb0
void AddWaypoint(int a, int b, char *name, OBJECT *obj);     // 0x4873a0
}

extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount(void);

extern OBJECT *g_Player;                                     // 0x96c290
extern int g_NumObjects;                                     // 0x683f10
extern OBJECT *g_Objects;                                    // 0x715900
extern MAPHDR g_MapHeader;                                   // 0x715698
extern int g_PlayerFlag20;                                   // 0x96c3e8
extern int g_PlayerFlag40;                                   // 0x96c3e4
extern int g_PlayerDeathTime;                                // 0x96c3d8
extern int g_96c42c;                                         // 0x96c42c
extern int g_Replay;                                         // 0x9f2190
extern int g_Time;                                           // 0x9f374c
extern char g_SoundCache[];                                  // 0x9fb900
extern int g_RespawnEffect;                                  // 0xa02138
extern CNetClient g_Net;                                     // 0x71f4d4

CLIENTSTATE g_ClientState;                                   // 0x71e918 (0x41a850)
CFileList g_ClientFiles;                                     // 0x71f3a8 (0x41a870)
CLIENTEMPTY g_ClientEmpty;                                   // 0x41a8a0
CLock g_ClientLock1;                                         // 0x71f3e0 (0x41a8b0)
CLock g_ClientLock2;                                         // 0x71e7a0 (0x41a8e0)
CLIENTCOUNTS g_ClientCounts;                                 // 0x71f3d0 (0x41a910)
NOTE g_Notes[16];                                            // 0x71e018
MSGBUF g_Msg;                                                // 0x71e0b8
int g_ClientUnknown71f4b8;                                   // 0x71f4b8
int g_ClientUnknown71f4bc;                                   // 0x71f4bc
int g_ClientUnknown71f4c0;                                   // 0x71f4c0
int g_ClientLevel;                                           // 0x71f4c8

// 0x41a930: the header of the map of the server.
void MsgMapHeader(int from, char *msg)
{
    g_MapHeader = *(MAPHDR *)msg;
    SetMapHeader(g_MapHeader.unknown84);
}

// 0x41a960
void MsgRespawn(int from, char *msg)
{
    g_96c42c = 0xff;
    OBJF(g_Player, int, 0x248) = 1;
    PlaceObject(g_RespawnEffect, &g_Player->pos);
}

// 0x41a9a0: the server turns an attribute of the classes off.
void MsgClearCharValues(int from, char *msg)
{
    char attr = *msg;
    int i;

    for (i = 1; i <= 14; i++)
        SetCharValue(i, attr, 0);
    EnableAttr(attr, 0);
}

// 0x41b110: an order to an object (0xaa, 0xab, 0xad).
void MsgOrder(int from, char *msg)
{
    OBJECT *obj = &g_Objects[MSGREAD(msg, short)];

    if (obj) {
        switch (MSGREAD(msg, short)) {
        case 0xad:
            OBJF(obj, int, 0x100) &= ~0x60;
            break;
        case 0xab:
            OBJF(obj, int, 0x100) = OBJF(obj, int, 0x100) & ~0x40 | 0x20;
            break;
        case 0xaa:
            OBJF(obj, int, 0x100) = OBJF(obj, int, 0x100) & ~0x20 | 0x40;
            break;
        }
        if (g_Player == obj) {
            g_PlayerFlag20 = (OBJF(obj, char, 0x100) & 0x20) >> 5;
            g_PlayerFlag40 = (OBJF(obj, char, 0x100) & 0x40) >> 6;
        }
    }
}

// 0x41b1b0
void MsgUnknown41b1b0(int from, char *msg)
{
    Unknown51e070();
}

// 0x41b1c0
void MsgUnknown41b1c0(int from, char *msg)
{
    char *p = msg;
    short a = MSGREAD(p, short);
    char b = MSGREAD(p, char);
    char c = MSGREAD(p, char);
    int d = MSGREAD(p, int);
    int e = MSGREAD(p, int);
    int f = MSGREAD(p, int);
    int g = MSGREAD(p, unsigned char) << 24;
    int h = MSGREAD(p, unsigned char) << 24;

    Unknown5382e0(a, b, c, d, e, f, g, h);
}

// 0x41b230
void MsgUnknown41b230(int from, char *msg)
{
    char *p = msg;
    short a = MSGREAD(p, short);
    char b = MSGREAD(p, char);
    char c = MSGREAD(p, char);
    char d = MSGREAD(p, char);

    Unknown51e0a0(a, b, c, d);
}

// 0x41b270: the server checks the class of the player.
void MsgCharCheck(int from, char *msg)
{
    *(int *)g_Msg.data = CharAttrCheck(OBJF(g_Player, unsigned char, 0x244), *(int *)msg);
    g_Msg.len = 4;
    g_Net.Send(0x1c, 1, -1, g_Msg.data, g_Msg.len);
}

// 0x41b2c0: a new object (a DCB) from the server.
void MsgNewDcb(int from, char *msg)
{
    char *p;
    int id;
    OBJECT *obj;
    int len;
    short s;

    if (g_ClientLevel < 4)
        g_ClientLevel = 4;
    p = msg;
    id = MSGREAD(p, short);
    obj = &g_Objects[id];
    if (obj->used) {
        Report("ERROR! Tried to erase a DCB!!", -1, 0x3a2);
        Error("ERROR! Tried to erase a DCB!!");
        return;
    }
    memset(obj, 0, sizeof(OBJECT));
    if (MSGREAD(p, char)) {
        NewObjInfo(obj);
        if (!obj->info)
            return;
        obj->used = FindObjDef(MSGREAD(p, short));
        InitObject(obj);
        OBJF(obj, int, 0x48) = MSGREAD(p, int);
        len = strlen(p);
        if (&OBJF(obj, char, 0xc8))
            CopyName(&OBJF(obj, char, 0xc8), p, 0x10);
        p += len + 1;
        obj->flags = MSGREAD(p, unsigned short);
        obj->pos.x = MSGREAD(p, int);
        obj->pos.y = MSGREAD(p, int);
        obj->pos.z = MSGREAD(p, int);
        obj->yaw = MSGREAD(p, int);
        obj->side = MSGREAD(p, char);
        obj->wantspeed = MSGREAD(p, char);
        OBJF(obj, int, 0x244) = MSGREAD(p, char);
        OBJF(obj->info, int, 0x80) = MSGREAD(p, char);
        OBJF(obj->info, char, 0x10e) = MSGREAD(p, char);
        OBJF(obj->info, char, 0x10a) = MSGREAD(p, char);
        OBJF(obj->info, char, 0x10b) = MSGREAD(p, char);
        OBJF(obj->info, char, 0x10c) = MSGREAD(p, char);
        OBJF(obj->info, char, 0x10d) = MSGREAD(p, char);
        OBJF(obj->info, char, 0x10f) = MSGREAD(p, char);
        p++;
        OBJF(obj, char, 0x124) = MSGREAD(p, char);
        OBJF(obj, char, 0x285) = MSGREAD(p, char);
        OBJF(obj, char, 0x284) = MSGREAD(p, char);
        s = MSGREAD(p, short);
        if (s)
            obj->attached = &g_Objects[s - 1];
    }
    if (id >= g_NumObjects)
        g_NumObjects = id + 1;
}

// 0x41b4a0: the death of an object.
void MsgDeath(int from, char *msg)
{
    char *p;
    OBJECT *obj;
    unsigned short anim;

    if (!g_Replay) {
        p = msg;
        obj = &g_Objects[MSGREAD(p, short)];
        anim = MSGREAD(p, unsigned short);
        obj->health = 0;
        obj->anim = anim;
        obj->unknown15e = 0;
        if (obj->func22c)
            obj->func22c(obj, 4, 0);
        if (obj == g_Player)
            g_PlayerDeathTime = g_Time;
    }
}

// 0x41b520
void MsgHit(int from, char *msg)
{
    char *p;
    OBJECT *obj;
    short n;

    if (!g_Replay) {
        p = msg;
        obj = &g_Objects[MSGREAD(p, short)];
        n = MSGREAD(p, short);
        obj->health = 0;
        if (!(obj->flags & 4)) {
            OBJF(GetUnknown494110(), int, 0x38) = n;
            if (obj->func22c)
                obj->func22c(obj, 4, 0);
        }
    }
}

// 0x41b580: a sound at a place.
void MsgSound(int from, char *msg)
{
    char *p;
    VECTOR pos;
    unsigned short sound;
    int s;

    if (!g_Replay) {
        p = msg;
        pos.x = MSGREAD(p, int);
        pos.y = MSGREAD(p, int);
        pos.z = MSGREAD(p, int);
        sound = MSGREAD(p, unsigned short);
        s = FindSound(p, g_SoundCache);
        PlaySound3D(0, 0, &pos, sound);
        if (s)
            PlaceObject(s, &pos);
    }
}

// 0x41b5f0
void MsgSay(int from, char *msg)
{
    if (!g_Replay)
        PlayerSay(OBJF(g_Player, int, 0x244), msg, *(short *)(msg + strlen(msg) + 1));
}

// 0x41b630: a note of the server: it replaces the note of the same id, or
// takes a free entry.
void MsgNote(int from, char *msg)
{
    NOTE note;
    NOTE *n;
    int i;

    if (!g_Replay) {
        CopyNote(&note, (NOTE *)msg);
        i = 0;
        for (n = g_Notes; n->used && n->id != note.id; i++) {
            n++;
            if (n >= &g_Notes[16])
                return;
        }
        g_Notes[i] = note;
    }
}

// 0x41bf90
void MsgUnknown41bf90(int from, char *msg)
{
    g_ClientUnknown71f4b8 = 1;
}

// 0x41bfa0
void MsgUnknown41bfa0(int from, char *msg)
{
    g_ClientUnknown71f4bc = *(int *)msg;
}

// 0x41bfb0
void MsgUnknown41bfb0(int from, char *msg)
{
    g_ClientUnknown71f4c0 = *(int *)msg;
}

// 0x41bfc0
void MsgUnknown41bfc0(int from, char *msg)
{
    if (!g_Replay)
        Unknown4418b0(&g_Objects[*(short *)msg]);
}

// 0x41bff0
void MsgUnknown41bff0(int from, int a, int b)
{
    Unknown485db0(a, b);
}

// 0x41c010
void MsgUnknown41c010(int from, int a, int b)
{
    Unknown485eb0(a, b);
}

// 0x41c590: the text of the team order of an object.
void MsgObjText(int from, char *msg)
{
    char *p = msg;
    OBJECT *obj = &g_Objects[MSGREAD(p, short)];

    if (obj->used && obj->info)
        StrCopy(obj->info->text, p, 0x20);
}

// 0x41c5f0: a waypoint of a player.
void MsgWaypoint(int from, char *msg)
{
    char *p = msg + strlen(msg) + 1;
    int a = MSGREAD(p, int);
    int b = MSGREAD(p, int);

    AddWaypoint(a, b, msg, &g_Objects[*(short *)(p + 4)]);
}

// 0x41c640: the answer to a ping of the server.
void MsgPing(int from, char *msg)
{
    ((int *)g_Msg.data)[0] = *(int *)msg;
    ((int *)g_Msg.data)[1] = GetTickCount();
    g_Msg.len = 8;
    g_Net.Send(5, 1, -1, g_Msg.data, g_Msg.len);
}
