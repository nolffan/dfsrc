// dcb.cpp -- the handlers of the messages from the server that create and
// change the objects of the client (the DCB, the data block of an
// object): new objects, their teams and classes, their deaths, the sounds
// and the items that the server sends.
// Reconstructed for dfsrc from dfbhd.exe (0x41a850..0x41cb60); the
// sixteenth object of the link. The name of the file is ours.

#include <string.h>
#include "object.h"
#include "weapon.h"
#include "ammodef.h"
#include "client.h"

// The header of the map (items.cpp's MAPHEADER, 0x268 bytes).
struct MAPHDR {
    char unknown000[0x84];
    int unknown84;                              // +0x84
    char unknown088[0x268 - 0x88];
};

#pragma pack(push, 1)
// A path object in a message of the server (0x1c bytes).
struct PATHOBJ {
    short def;                                  // +0x00
    int x, y, z;                                // +0x02
    int yaw;                                    // +0x0e, in 1/65536
    char side;                                  // +0x12
    int radius;                                 // +0x13
    char unknown11;                             // +0x17
    int pathid;                                 // +0x18
};
#pragma pack(pop)

struct PATHOBJMSG {
    short first;
    short count;
    PATHOBJ objs[1];
};

// A door of the table at 0x87a7d8 (0x18 bytes).
struct DOORSLOT {
    int state;                                  // +0x00, 0 closed, 2 open
    int open;                                   // +0x04
    int unknown08;                              // +0x08
    int unknown0c;                              // +0x0c
    OBJECT *obj;                                // +0x10
    int index;                                  // +0x14, 1..numdoors
};

// The arguments of an effect (0x84 bytes, 0x55c0e0).
struct EFFECTARGS {
    char unknown00[0x18];
    VECTOR vel;                                 // +0x18
    char unknown24[0x84 - 0x24];
};

static inline void CopyNote(NOTE *d, NOTE *s)
{
    if (d)
        *d = *s;
}

// Copies at most n - 2 characters of s to d.
static inline void CopyText(char *d, char *s, int n)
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
void Report(char *text, int color, int unknown);             // 0x462eb0
int FindObjDef(int id);                                      // 0x466cc0
void InitObject(OBJECT *obj);                                // 0x466ee0
void *GetUnknown494110(void);                                // 0x494110
void PlaceObject(int unknown, VECTOR *pos);                  // 0x4be910
void SetMapHeader(int unknown);                              // 0x518630
void Unknown51e070(void);                                    // 0x51e070
void Unknown51e0a0(short a, char b, char c, char d);         // 0x51e0a0
void Unknown5382e0(short a, char b, char c, int d, int e, int f, int g, int h); // 0x5382e0
void SpawnEffect(OBJECT *owner, void *params, VECTOR *pos, int effect); // 0x55c0e0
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
void Unknown441a80(OBJECT *obj);                             // 0x441a80
void MsgPathObjects(int from, char *msg);
void MsgShot(int from, char *msg);
int Unknown48e2c0(SHOTREQ *req);                             // 0x48e2c0
WEAPONDEF *FindWeaponDef(int id);                            // 0x4cab90
WEAPON *Unknown4d47b0(OBJECT *obj);                          // 0x4d47b0
int DefaultAction(ACTION *action, WEAPON *weapon, OBJECT *target); // 0x401100
void PlaySoundDelayed(int sound, VECTOR *pos, OBJECT *src);  // 0x4be660
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
void MsgObject(int from, char *msg);
void Unknown475460(OBJECT *obj);                             // 0x475460
void MsgObjectB(int from, char *msg);
void MsgObjects2(int from, char *msg);
int NewDoor(void);                                           // 0x466df0
void Unknown4b8f30(void);                                    // 0x4b8f30
void MsgText(int from, char *msg);
int PlayBells(char *text);                                   // 0x426020
void ShowText(char *text, int color, int unknown);           // 0x462cb0
void Unknown485db0(int a, int b);                            // 0x485db0
void Unknown485eb0(int a, int b);                            // 0x485eb0
void AddWaypoint(int a, int b, char *name, OBJECT *obj);     // 0x4873a0
}

extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount(void);

extern OBJECT *g_Player;                                     // 0x96c290
extern int g_NumObjects;                                     // 0x683f10
extern OBJECT *g_Objects2;                                   // 0x715908
extern int g_NumObjects2;                                    // 0x683f14
extern DOORSLOT g_Doors[];                                   // 0x87a7d8
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern int g_NumObjectsB;                                    // 0x70dddc
extern OBJECT *g_PathObjects;                                // 0x71590c
extern int g_NumPathObjects;                                 // 0x70ddd8
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8
extern OBJECT *g_Objects;                                    // 0x715900
extern MAPHDR g_MapHeader;                                   // 0x715698
extern int g_PlayerFlag20;                                   // 0x96c3e8
extern int g_PlayerFlag40;                                   // 0x96c3e4
extern int g_PlayerDeathTime;                                // 0x96c3d8
extern int g_96c42c;                                         // 0x96c42c
extern int g_TextColors[];                                   // 0x9f3660
extern int g_Replay;
extern int g_e934f8;                                         // 0xe934f8
extern unsigned short g_9d7a7c;                              // 0x9d7a7c
extern int g_7c7298;                                         // 0x7c7298
extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8                                         // 0x9f2190
extern int g_Time;                                           // 0x9f374c
extern char g_SoundCache[];                                  // 0x9fb900
extern int g_RespawnEffect;                                  // 0xa02138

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
    ClearCharValue(*msg);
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
    int *p = (int *)g_Msg.data;
    int key = *(int *)msg;

    *p++ = CharAttrCheck(OBJF(g_Player, unsigned char, 0x244), key);
    SendMsgEnd(0x1c, p);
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
            StrCopy(&OBJF(obj, char, 0xc8), p, 0x10);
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
        SpawnEffect(0, 0, &pos, sound);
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

// 0x41b6b0: a static thing that the server sends.
// near: the order of the first stores and one addition to p.
void MsgObjectB(int from, char *msg)
{
    char *p;
    short id;
    short def;
    char *name;
    int flags;
    int x, y, z;
    int yaw, pitch;
    int mask;
    char side;
    unsigned short goal;
    unsigned short carrier;
    char doors;
    char ue6;
    int home1, home2;
    char u285, u284;
    OBJECT *obj;

    if (g_ClientLevel < 3)
        g_ClientLevel = 3;
    p = msg;
    id = MSGREAD(p, short);
    def = MSGREAD(p, short);
    name = p;
    p += strlen(p) + 1;
    flags = MSGREAD(p, int);
    x = MSGREAD(p, int);
    y = MSGREAD(p, int);
    z = MSGREAD(p, int);
    mask = MSGREAD(p, int);
    yaw = MSGREAD(p, short) << 16;
    pitch = MSGREAD(p, short) << 16;
    side = MSGREAD(p, char);
    goal = MSGREAD(p, unsigned short);
    carrier = MSGREAD(p, unsigned short);
    doors = MSGREAD(p, char);
    ue6 = MSGREAD(p, char);
    home1 = MSGREAD(p, int);
    home2 = MSGREAD(p, int);
    u285 = MSGREAD(p, char);
    u284 = MSGREAD(p, char);
    obj = &g_ObjectsB[id];
    Unknown4b8f30();
    memset(obj, 0, sizeof(OBJECT));
    obj->flags = flags;
    obj->pos.x = x;
    obj->pos.y = y;
    obj->pos.z = z;
    obj->yaw = yaw;
    obj->pitch = pitch;
    obj->hitmask = mask;
    obj->side = side;
    OBJF(obj, short, 0xe6) = ue6;
    OBJF(obj, char, 0x285) = u285;
    OBJF(obj, char, 0x284) = u284;
    if (goal)
        obj->unknown134 = (int)&g_Objects[goal - 1];
    if (carrier)
        obj->carrier = &g_Objects[carrier - 1];
    obj->used = FindObjDef(def);
    obj->def = &g_ObjDefs[obj->used];
    obj->func22c = OBJF(&g_ObjDefs[obj->used], OBJFN, 0x10c);
    obj->func224 = OBJF(&g_ObjDefs[obj->used], OBJFN, 0x12c);
    OBJF(obj, OBJFN, 0x228) = OBJF(&g_ObjDefs[obj->used], OBJFN, 0x130);
    if (obj->def->kind == 0x1012)
        obj->doormask = doors;
    if (obj->def->flags & 0x100000) {
        NewObjInfo(obj);
        strcpy(&OBJF(obj, char, 0xc8), name);
        if (obj->info) {
            obj->info->home.x = home1;
            obj->info->home.y = home2;
        }
    }
    Unknown441a80(obj);
    if (flags & 4) {
        obj->health = 0;
        obj->flags |= 8;
    }
    if (id >= g_NumObjectsB)
        g_NumObjectsB = id + 1;
}

// 0x41b950: an object (a soldier or a thing of the main list) that the
// server sends. It counts the object in g_NumObjectsB with its index in
// g_ObjectsB (docs/RETAIL_BUGS.md).
// near: the order of the stores of the short fields, one addition to p.
void MsgObject(int from, char *msg)
{
    char *p;
    short id;
    short def;
    char *name;
    int flags;
    int x, y, z;
    int yaw, pitch;
    char side;
    short goal;
    short carrier;
    short uea;
    unsigned char ue8;
    short uee;
    unsigned char uec;
    short uf2;
    unsigned char uf0;
    short uf4;
    OBJECT *obj;
    int n;

    p = msg;
    id = MSGREAD(p, short);
    def = MSGREAD(p, short);
    name = p;
    p += strlen(p) + 1;
    flags = MSGREAD(p, int);
    x = MSGREAD(p, int);
    y = MSGREAD(p, int);
    z = MSGREAD(p, int);
    yaw = MSGREAD(p, short) << 16;
    pitch = MSGREAD(p, short) << 16;
    side = MSGREAD(p, char);
    goal = MSGREAD(p, short);
    carrier = MSGREAD(p, short);
    uea = MSGREAD(p, short);
    ue8 = MSGREAD(p, unsigned char);
    uee = MSGREAD(p, short);
    uec = MSGREAD(p, unsigned char);
    uf2 = MSGREAD(p, short);
    uf0 = MSGREAD(p, unsigned char);
    uf4 = MSGREAD(p, short);
    obj = &g_Objects[id];
    memset(obj, 0, sizeof(OBJECT));
    OBJF(obj, short, 0xf4) = uf4;
    OBJF(obj, short, 0xe8) = ue8;
    OBJF(obj, short, 0xec) = uec;
    OBJF(obj, short, 0xea) = uea;
    OBJF(obj, short, 0xf0) = uf0;
    OBJF(obj, short, 0xee) = uee;
    obj->flags = flags;
    OBJF(obj, short, 0xf2) = uf2;
    obj->pos.y = y;
    obj->pos.x = x;
    obj->pitch = pitch;
    obj->pos.z = z;
    obj->yaw = yaw;
    obj->side = side;
    if (goal)
        obj->unknown134 = (int)&g_Objects[goal - 1];
    if (carrier)
        obj->carrier = &g_Objects[carrier - 1];
    obj->used = FindObjDef(def);
    obj->def = &g_ObjDefs[obj->used];
    obj->model = OBJF(&g_ObjDefs[obj->used], MODEL *, 0xbc);
    obj->unknown2c = OBJF(&g_ObjDefs[obj->used], int, 0xc0);
    OBJF(obj, int, 0x30) = OBJF(&g_ObjDefs[obj->used], int, 0xc4);
    OBJF(obj, int, 0x154) = OBJF(&g_ObjDefs[obj->used], int, 0x170);
    if (OBJF(obj->def, OBJFN, 0x10c))
        obj->func22c = OBJF(&g_ObjDefs[obj->used], OBJFN, 0x10c);
    if (OBJF(obj->def, OBJFN, 0x12c))
        obj->func224 = OBJF(&g_ObjDefs[obj->used], OBJFN, 0x12c);
    if (OBJF(obj->def, OBJFN, 0x130))
        OBJF(obj, OBJFN, 0x228) = OBJF(&g_ObjDefs[obj->used], OBJFN, 0x130);
    if (obj->def->flags & 0x100000) {
        NewObjInfo(obj);
        strcpy(&OBJF(obj, char, 0xc8), name);
    }
    n = ((char *)obj - (char *)g_ObjectsB) / sizeof(OBJECT);
    if (n >= g_NumObjectsB)
        g_NumObjectsB = n + 1;
    Unknown441a80(obj);
    Unknown475460(obj);
}

// 0x41bc30: the vehicles and the moving things that the server sends,
// count of them from the index first, with their doors.
// near: retail adds to p after each of the first reads; our compiler folds
// the first two additions into the offsets.
void MsgObjects2(int from, char *msg)
{
    char *p;
    int first;
    int count;
    int i;
    int j;
    int n;
    int def;
    int d;
    OBJECT *obj;
    DOORSLOT *door;

    if (g_ClientLevel < 2)
        g_ClientLevel = 2;
    Unknown4b8f30();
    p = msg;
    first = MSGREAD(p, short);
    count = MSGREAD(p, short);
    for (i = 0; i < count; i++) {
        obj = &g_Objects2[first + i];
        memset(obj, 0, sizeof(OBJECT));
        def = MSGREAD(p, short);
        if (def) {
            obj->pos.x = *(int *)p;
            p += sizeof(int);
            obj->pos.y = *(int *)p;
            p += sizeof(int);
            obj->pos.z = *(int *)p;
            p += sizeof(int);
            obj->yaw = *(short *)p << 16;
            p += sizeof(short);
            obj->pitch = *(short *)p << 16;
            p += sizeof(short);
            obj->hitmask = *(int *)p;
            p += sizeof(int);
            obj->side = *(char *)p;
            p += sizeof(char);
            obj->flags = *(char *)p;
            p += sizeof(char);
            OBJF(obj, short, 0xe6) = *(unsigned char *)p;
            p += sizeof(unsigned char);
            OBJF(obj, char, 0x285) = *(char *)p;
            p += sizeof(char);
            OBJF(obj, char, 0x284) = *(char *)p;
            p += sizeof(char);
            def = FindObjDef(def);
            obj->used = def;
            obj->def = &g_ObjDefs[def];
            obj->func22c = OBJF(&g_ObjDefs[def], OBJFN, 0x10c);
            obj->func224 = OBJF(&g_ObjDefs[def], OBJFN, 0x12c);
            OBJF(obj, OBJFN, 0x228) = OBJF(&g_ObjDefs[def], OBJFN, 0x130);
            if (obj->def->flags & 0x80) {
                n = obj->def->numdoors;
                for (j = 1; j <= n; j++) {
                    d = NewDoor();
                    if (j == 1)
                        obj->firstdoor = d;
                    if (d > -1) {
                        door = &g_Doors[d];
                        door->unknown0c = OBJF(obj->def, int, 0x7a0);
                        door->unknown08 = OBJF(obj->def, int, 0x79c);
                        door->obj = obj;
                        door->index = j;
                        if (obj->hitmask & (1 << j)) {
                            door->state = 2;
                            door->open = OBJF(obj->def, int, 0x7a0);
                        } else {
                            door->state = 0;
                            door->open = 0;
                        }
                    }
                }
            }
            Unknown441a80(obj);
        }
    }
    if (first + count >= g_NumObjects2)
        g_NumObjects2 = first + count;
}

// 0x41be50: the path objects (the nodes and the static things) that the
// server sends, count of them from the index first.
void MsgPathObjects(int from, char *msg)
{
    PATHOBJMSG *m = (PATHOBJMSG *)msg;
    OBJECT *obj;
    int i;
    int def;

    if (g_ClientLevel < 5)
        g_ClientLevel = 5;
    for (i = 0; i < m->count; i++) {
        obj = &g_PathObjects[m->first + i];
        memset(obj, 0, sizeof(OBJECT));
        obj->pos.x = m->objs[i].x;
        obj->pos.y = m->objs[i].y;
        obj->pos.z = m->objs[i].z;
        obj->yaw = m->objs[i].yaw << 16;
        obj->side = m->objs[i].side;
        obj->radius = m->objs[i].radius;
        OBJF(obj, short, 0xe6) = m->objs[i].unknown11;
        obj->pathid = m->objs[i].pathid;
        def = FindObjDef(m->objs[i].def);
        obj->used = def;
        obj->def = &g_ObjDefs[def];
        obj->func22c = OBJF(&g_ObjDefs[def], OBJFN, 0x10c);
        obj->func224 = OBJF(&g_ObjDefs[def], OBJFN, 0x12c);
        OBJF(obj, OBJFN, 0x228) = OBJF(&g_ObjDefs[def], OBJFN, 0x130);
        Unknown441a80(obj);
    }
    if (m->count + m->first >= g_NumPathObjects)
        g_NumPathObjects = m->count + m->first;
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

// 0x41c030: a text message of the server. The first byte is the kind of
// the text, 9 puts it in the lines of the text messages.
void MsgText(int from, char *msg)
{
    char kind = *msg;
    char *text = msg + 1;
    TEXTLINE *l;

    PlayBells(text);
    if (kind == 0)
        Report(text, g_TextColors[0], 0x3a2);
    else if (kind == 1)
        ShowText(text, g_TextColors[3], 0x3a2);
    else if (kind == 2)
        ShowText(text, g_TextColors[2], 0x3a2);
    else if (kind == 3)
        ShowText(text, g_TextColors[4], 0x3a2);
    else if (kind == 4)
        ShowText(text, g_TextColors[3], 0x3a2);
    else if (kind == 5)
        ShowText(text, g_TextColors[3], 0x3a2);
    else if (kind == 7)
        Report(text, g_TextColors[0], 0x3a2);
    else if (kind == 8)
        Report(text, g_TextColors[7], 0x3a2);
    else if (kind == 9) {
        while (g_ClientState.count >= 16)
            g_ClientState.RemoveFirst();
        l = &g_ClientState.lines[g_ClientState.count++];
        StrCopy(l->text, text, 0x80);
        l->time = GetTickCount();
        l->seq = ++g_ClientState.seq;
    } else
        Report(text, 0xff, 0x3a2);
}

// 0x41c1d0: a shot of another player: flags 1 a round of the ammunition
// definition id (with its sound and its effect), 2 a weapon (with the
// actions of its fire mode).
// near: one register (retail adds the third speed in %ebx).
void MsgShot(int from, char *msg)
{
    WEAPON *w = 0;
    char *p;
    int flags;
    int id;
    int x, y, z;
    int yaw, pitch;
    int sid;
    OBJECT *obj;
    int key;
    char c;
    PLACE place;
    SHOTREQ req;

    if (g_Replay)
        return;
    p = msg;
    flags = MSGREAD(p, unsigned char);
    id = MSGREAD(p, unsigned char);
    g_e934f8 = MSGREAD(p, int);
    x = MSGREAD(p, int);
    y = MSGREAD(p, int);
    z = MSGREAD(p, int);
    yaw = MSGREAD(p, unsigned short) << 16;
    pitch = MSGREAD(p, unsigned short) << 16;
    sid = MSGREAD(p, short);
    key = MSGREAD(p, unsigned short);
    g_7c7298 = MSGREAD(p, unsigned char);
    c = MSGREAD(p, char);
    obj = sid ? &g_Objects[sid - 1] : 0;
    place.pos.x = x;
    place.pos.y = y;
    place.pos.z = z;
    place.angle.x = yaw;
    place.angle.y = pitch;
    if (obj && !obj->used)
        return;
    if (flags & 1) {
        AMMODEF *ammo;
        EFFECTARGS params;
        int sy, cy, sp, cp;

        g_9d7a7c = key;
        memset(&req, 0, sizeof(req));
        req.pl = &place;
        req.obj = obj;
        req.id = id;
        req.def = 0;
        req.bar = g_7c7298;
        req.c = c;
        req.unknown18 = 0;
        req.unknown1c = 0;
        req.unknown20 = 0;
        req.unknown24 = 0;
        req.d = 0;
        Unknown48e2c0(&req);
        ammo = &g_AmmoDefs[id];
        if (ammo->unknown50)
            PlaySoundDelayed(ammo->unknown50, &place.pos, obj);
        if (ammo->unknown54) {
            memset(&params, 0, sizeof(params));
            SinCos2(place.angle.x, &sy, &cy);
            SinCos2(place.angle.y, &sp, &cp);
            params.vel.x += FixedMul22(FixedMul22(cy, cp), 0x10000);
            params.vel.y += FixedMul22(FixedMul22(sy, cp), 0x10000);
            params.vel.z += FixedMul22(sp, 0x10000);
            SpawnEffect(obj, &params, &place.pos, ammo->unknown54);
        }
    } else if (flags & 2) {
        WEAPONDEF *def;
        int item;
        WEAPON local;

        def = FindWeaponDef(id);
        if (!def)
            return;
        item = def->item;
        if (obj->attached) {
            if (obj->attached->def->flags & 0x20)
                w = Unknown4d47b0(obj->attached);
            w->mode = 2;
            w->unknown59 = 0x40;
            OBJF(w, PLACE, 0x40) = place;
            OBJF(w, char, 0x58) = 1;
            w->unknown5b = c;
            OBJF(w, int, 0x5c) = 0;
            DefaultAction(def->actions[2], w, obj);
            DefaultAction(def->actions[3], w, obj);
            OBJF(w, int, 0x5c) = 0;
            OBJF(w, char, 0x58) = 0;
        } else {
            w = OBJF(obj, WEAPON *, 0xdc);
            if (!w)
                w = &local;
            w->mode = 2;
            w->unknown59 = 0x40;
            OBJF(w, PLACE, 0x40) = place;
            OBJF(w, char, 0x58) = 1;
            w->def = def;
            w->unknown5b = c;
            OBJF(w, int, 0x5c) = 0;
            DefaultAction(def->actions[2], w, obj);
            DefaultAction(def->actions[3], w, obj);
            OBJF(w, int, 0x5c) = 0;
            OBJF(w, char, 0x58) = 0;
            if (OBJF(def, int, 0x44) == 1)
                OBJF(obj, char, 0x216) = 0x28;
            if (OBJF(def, int, 0x44) == 2)
                OBJF(obj, char, 0x215) = 8;
        }
        g_9d7a7c = key;
        memset(&req, 0, sizeof(req));
        req.pl = &place;
        req.obj = obj;
        req.id = item;
        req.def = def;
        req.bar = g_7c7298;
        req.c = c;
        req.unknown18 = 0;
        req.unknown1c = 0;
        req.unknown20 = 0;
        req.unknown24 = 0;
        req.d = 0;
        Unknown48e2c0(&req);
    }
}

// 0x41c590: the text of the team order of an object.
void MsgObjText(int from, char *msg)
{
    char *p = msg;
    OBJECT *obj = &g_Objects[MSGREAD(p, short)];

    if (obj->used && obj->info)
        CopyText(obj->info->text, p, 0x20);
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
    int *p = (int *)g_Msg.data;

    *p++ = *(int *)msg;
    *p++ = GetTickCount();
    SendMsgEnd(5, p);
}
