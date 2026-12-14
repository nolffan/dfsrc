// dcb.cpp -- the handlers of the messages from the server that create and
// change the objects of the client (the DCB, the data block of an
// object): new objects, their teams and classes, their deaths, the sounds
// and the items that the server sends.
// Reconstructed for dfsrc from dfbhd.exe (0x41a850..0x41cb60); the
// sixteenth object of the link. The name of the file is ours.

#include "dfint.h"
#include <stdio.h>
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
            while (1) {
                char c = *s;
                if (!c)
                    break;
                *d++ = c;
                s++;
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
    ~CFileList() { Free(); }                    // inline (netmsg.h)
    void Free();                                // 0x432e90 (netmsg.cpp)
    char unknown00[0x28];
};

// An empty class.
struct CLIENTEMPTY {
    CLIENTEMPTY() {}
};

#include "databuf.h"
#include "player.h"
#include "playertail.h"

extern char g_DefLoadout[6][0x258];                         // 0x643700 (menus.cpp), the default loadouts
// The data buffer of 0x4467e0..0x446c00 (databuf.cpp).
typedef CDataBuf CLock;

extern "C" {
void Error(char *message);                                   // 0x4c5ee0
OBJINFO *NewObjInfo(OBJECT *obj);                            // 0x416880
int SetCharValue(char id, char attr, float value);           // 0x419010
void EnableAttr(int attr, int on);                           // 0x418ea0
int CharAttrCheck(char id, int crc);                         // 0x419130
void Report(char *text, int color, int unknown);             // 0x462eb0
int FindObjDef(int id);                                      // 0x466cc0
void InitObject(OBJECT *obj);                                // 0x466ee0
struct EVENT *GetEvent(void);                                // 0x494110
void PlaySound2(DFINT unknown, VECTOR *pos);                  // 0x4be910
void SetMapHeader(int unknown);                              // 0x518630
void ClearMarks(void);                                    // 0x51e070
extern "C++" void AddMark(int id, unsigned char kind, unsigned char ci, unsigned char flags); // 0x51e0a0 (ocean.cpp)
// retail's caller below passes a short and three chars (its own declaration)
typedef void (*ADDMARK_DCB)(short a, char b, char c, char d);
void Unknown5382e0(short a, char b, char c, int d, int e, int f, int g, int h); // 0x5382e0
void SpawnEffect(OBJECT *owner, void *params, VECTOR *pos, int effect); // 0x55c0e0
DFINT FindSoundSet(char *name, void *sets);                    // 0x562a40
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
void FreeObject(OBJECT *obj);                             // 0x4418b0
void TouchObject(OBJECT *obj);                             // 0x441a80
void MsgPathObjects(int from, char *msg);
void MsgStart(int from, char *msg);
char *GameText2(char *section, char *key);                   // 0x4b4ea0
void MsgRespawnObj(int from, char *msg);
void ClearDialogQueue(void);                                    // 0x442c70
void Unknown4bd120(void);                                    // 0x4bd120
void SetObjectState(OBJECT *obj, int a);                      // 0x43e2f0
void HealObject(OBJECT *obj);                             // 0x441b30
void ResetCamera(void);                                    // 0x467880
PLAYERAMMO *FindPlayer(OBJECT *obj);                         // 0x4b1650
void SetNames(char *dst, char *name);                   // 0x4da470
void ClearWeapons(WEAPON *slots, OBJECT *owner);             // 0x4c9030
struct WPNSLOT;
void LoadWeaponSlots(WEAPON *slots, OBJECT *owner, WPNSLOT *list);  // 0x4c9160
void SlotsAmmo(WEAPON *slots, int *ammo, int a);         // 0x4c94b0
void ReloadWeapons(int *unused, WEAPON *slots, OBJECT *obj); // 0x4cd120
void SaveWeapons(WEAPON *slots, WEAPONSAVE *save);           // 0x4c90a0
void LoadWeapons(WEAPON *slots, WEAPONSAVE *save);           // 0x4c9060
int WeaponDefIndex(WEAPONDEF *def);                          // 0x4cad90
void ResetHud(void);                                    // 0x500f90
void SelectWeaponId(int a);                                   // 0x489570
void SelectWeapon(WEAPON *w);                               // 0x487270
void NearestBase(void);                                    // 0x489200
int BuildPosMsg(int *buf, int size, int *pos);               // 0x4280a0
void MsgShot(int from, char *msg);
int FireShot(SHOTREQ *req);                             // 0x48e2c0
WEAPONDEF *WeaponDef(int i);                                 // 0x4cab90 (weapon.cpp)
WEAPON *VehicleWeapon(OBJECT *obj);                          // 0x4d47b0
extern "C++" int DefaultAction(ACTION *action, WEAPON *weapon, OBJECT *target, VECTOR *pos); // 0x401100 (action.cpp)
// retail's calls below push three arguments: pos is what the stack holds
// (docs/RETAIL_BUGS.md)
typedef int (*DEFAULTACTION3)(ACTION *action, WEAPON *weapon, OBJECT *target);
void PlaySoundDelayed(DFINT sound, VECTOR *pos, OBJECT *src);  // 0x4be660
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
void MsgObject(int from, char *msg);
void FindObjectPlane(OBJECT *obj);                           // 0x475460
void MsgObjectB(int from, char *msg);
void MsgObjects2(int from, char *msg);
int NewDoor(void);                                           // 0x466df0
void LoadProgressNow(void);                                    // 0x4b8f30
void MsgText(int from, char *msg);
int PlayBells(char *text);                                   // 0x426020
void ShowText(char *text, int color, int unknown);           // 0x462cb0
void MsgObjState(int a, int b);                              // 0x485db0
void MsgRoundData(int a, int b);                             // 0x485eb0
void AddWaypoint(int a, int b, char *name, OBJECT *obj);     // 0x4873a0
}

extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount(void);

extern int g_NumObjects;                                     // 0x683f10
extern OBJECT *g_Objects2;                                   // 0x715908
extern int g_NumObjects2;                                    // 0x683f14
extern DOOR g_Doors[];                                       // 0x87a7d8
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern int g_NumObjectsB;                                    // 0x70dddc
extern OBJECT *g_PathObjects;                                // 0x71590c
extern int g_NumPathObjects;                                 // 0x70ddd8
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8
extern OBJECT *g_Objects;                                    // 0x715900
extern "C" MAPHDR g_MapHeader;                                   // 0x715698
#include "blk_client.h"
#include "blk_colors.h"
extern int g_Unknown9f36c0;                                  // 0x9f36c0
// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_7c72cc (*(int *)((char *)&g_Clock + 0x14))         // 0x7c72cc

// The .data of this file (0x6239e0..0x624048, before its literals).
int g_ClientUnknown6239e0 = 1;                               // 0x6239e0
// 0x6239e4: 0, a global that is not known.

// The handlers of the messages that the client receives, by their type
// (client.cpp: BuildIndex). The list ends with a type 0 and no text.
extern "C" {
extern char g_NoText[];                                      // 0x71e014
void ClientGoto(void);
void Msg421980(void);
void Msg421ef0(void);
void Msg422360(void);
void Msg4228e0(void);
void Msg4229e0(void);
void MsgArty(void);
void MsgAttrMask(void);
void MsgCarried(void);
void MsgCheckPos(void);
void MsgCounter(void);
void MsgCrcRequest(void);
void MsgDoor(void);
void MsgEmote(void);
void MsgEnd(void);
void MsgFilePart(void);
void MsgFireMission(void);
void MsgGameInfo(void);
void MsgGameOver(void);
void MsgGameOverStats(void);
void MsgGive(void);
void MsgIdList(void);
void MsgJoinSide(void);
void MsgJoined(void);
void MsgKilled(void);
void MsgLeaveControl(void);
void MsgMissionOver(void);
void MsgObjFlag(void);
void MsgObjLinks(void);
void MsgObjSide(void);
void MsgObjSide2(void);
void MsgPickUp(void);
void MsgPingTime(void);
void MsgPlayerGone(void);
void MsgPlayerInfo(void);
void MsgPlayerNames(void);
void MsgPlayerState(void);
void MsgPlayerValues(void);
void MsgPlayers(void);
void MsgPoof(void);
void MsgRemoveObjects(void);
void MsgReplayTime(void);
void MsgScores(void);
void MsgServerInfo(void);
void MsgSessionPart(void);
void MsgSide(void);
void MsgSlots(void);
void MsgSoldier(void);
void MsgSoundName(void);
void MsgStats(void);
void MsgTakeControl(void);
void MsgTeleport(void);
void MsgTimeRequest(void);
void MsgUnknown41d120(void);
void MsgUnknown420b20(void);
void MsgUnknown420be0(void);
void MsgUnknown421070(void);
void MsgUnlock(void);
void SendJoinInfo(void);
void MsgCanned(void);
void MsgLoadout(void);
void Unknown427a10(void);
void MsgRound(void);
void dplay_Nop(void);
}
CLIENTMSGFN g_ClientTable[] = {                              // 0x6239e8
    { 6, g_NoText, (void *)MsgMapHeader, 0 },
    { 55, g_NoText, (void *)MsgRespawn, 0 },
    { 62, g_NoText, (void *)MsgClearCharValues, 0 },
    { 10, g_NoText, (void *)MsgStart, 0 },
    { 57, g_NoText, (void *)MsgOrder, 0 },
    { 59, g_NoText, (void *)MsgUnknown41b1b0, 0 },
    { 60, g_NoText, (void *)MsgUnknown41b1c0, 0 },
    { 61, g_NoText, (void *)MsgUnknown41b230, 0 },
    { 54, g_NoText, (void *)MsgCharCheck, 0 },
    { 7, g_NoText, (void *)MsgNewDcb, 0 },
    { 14, g_NoText, (void *)MsgDeath, 0 },
    { 34, g_NoText, (void *)MsgHit, 0 },
    { 35, g_NoText, (void *)MsgSound, 0 },
    { 36, g_NoText, (void *)MsgSay, 0 },
    { 38, g_NoText, (void *)MsgNote, 0 },
    { 8, g_NoText, (void *)MsgObjectB, 0 },
    { 30, g_NoText, (void *)MsgObject, 0 },
    { 11, g_NoText, (void *)MsgObjects2, 0 },
    { 28, g_NoText, (void *)MsgPathObjects, 0 },
    { 12, g_NoText, (void *)MsgUnknown41bf90, 0 },
    { 20, g_NoText, (void *)MsgUnknown41bfa0, 0 },
    { 21, g_NoText, (void *)MsgUnknown41bfb0, 0 },
    { 13, g_NoText, (void *)MsgUnknown41bfc0, 0 },
    { 18, g_NoText, (void *)MsgUnknown41bff0, 0 },
    { 65, g_NoText, (void *)MsgUnknown41c010, 0 },
    { 15, g_NoText, (void *)MsgText, 0 },
    { 3, g_NoText, (void *)MsgShot, 0 },
    { 46, g_NoText, (void *)MsgObjText, 0 },
    { 1, g_NoText, (void *)dplay_Nop, 0 },
    { 48, g_NoText, (void *)MsgWaypoint, 0 },
    { 64, g_NoText, (void *)MsgPing, 0 },
    { 16, g_NoText, (void *)MsgRespawnObj, 0 },
    { 17, g_NoText, (void *)MsgScores, 0 },
    { 19, g_NoText, (void *)MsgSoldier, 0 },
    { 22, g_NoText, (void *)MsgUnknown41d120, 0 },
    { 23, g_NoText, (void *)dplay_Nop, 0 },
    { 5, g_NoText, (void *)MsgPlayerState, 0 },
    { 24, g_NoText, (void *)MsgGameOver, 0 },
    { 53, g_NoText, (void *)MsgUnlock, 0 },
    { 51, g_NoText, (void *)MsgPickUp, 0 },
    { 50, g_NoText, (void *)MsgGive, 0 },
    { 25, g_NoText, (void *)MsgCanned, 0 },
    { 26, g_NoText, (void *)MsgJoined, 0 },
    { 27, g_NoText, (void *)MsgReplayTime, 0 },
    { 29, g_NoText, (void *)MsgArty, 0 },
    { 31, g_NoText, (void *)MsgFireMission, 0 },
    { 32, g_NoText, (void *)MsgUnknown420b20, 0 },
    { 33, g_NoText, (void *)MsgMissionOver, 0 },
    { 37, g_NoText, (void *)MsgSide, 0 },
    { 39, g_NoText, (void *)MsgUnknown420be0, 0 },
    { 40, g_NoText, (void *)MsgPlayerNames, 0 },
    { 41, g_NoText, (void *)MsgEmote, 0 },
    { 42, g_NoText, (void *)MsgEnd, 0 },
    { 43, g_NoText, (void *)MsgCarried, 0 },
    { 44, g_NoText, (void *)MsgCrcRequest, 0 },
    { 45, g_NoText, (void *)MsgUnknown421070, 0 },
    { 47, g_NoText, (void *)MsgJoinSide, 0 },
    { 63, g_NoText, (void *)MsgAttrMask, 0 },
    { 2, g_NoText, (void *)MsgServerInfo, 0 },
    { 49, g_NoText, (void *)MsgSoundName, 0 },
    { 52, g_NoText, (void *)MsgDoor, 0 },
    { 56, g_NoText, (void *)SendJoinInfo, 0 },
    { 58, g_NoText, (void *)MsgUnknown420be0, 0 },
    { 66, g_NoText, (void *)Msg421980, 0 },
    { 67, g_NoText, (void *)MsgPlayerInfo, 0 },
    { 68, g_NoText, (void *)ClientGoto, 0 },
    { 69, g_NoText, (void *)MsgStats, 0 },
    { 70, g_NoText, (void *)MsgObjFlag, 0 },
    { 71, g_NoText, (void *)MsgTakeControl, 0 },
    { 72, g_NoText, (void *)MsgLeaveControl, 0 },
    { 73, g_NoText, (void *)MsgPlayers, 0 },
    { 74, g_NoText, (void *)MsgPlayerGone, 0 },
    { 75, g_NoText, (void *)MsgKilled, 0 },
    { 76, g_NoText, (void *)MsgGameInfo, 0 },
    { 77, g_NoText, (void *)MsgObjSide2, 0 },
    { 78, g_NoText, (void *)MsgObjSide, 0 },
    { 79, g_NoText, (void *)dplay_Nop, 0 },
    { 80, g_NoText, (void *)MsgCounter, 0 },
    { 81, g_NoText, (void *)Msg421ef0, 0 },
    { 82, g_NoText, (void *)MsgObjLinks, 0 },
    { 83, g_NoText, (void *)MsgGameOverStats, 0 },
    { 84, g_NoText, (void *)MsgPingTime, 0 },
    { 88, g_NoText, (void *)MsgPlayerValues, 0 },
    { 85, g_NoText, (void *)Msg422360, 0 },
    { 86, g_NoText, (void *)MsgRound, 0 },
    { 87, g_NoText, (void *)MsgLoadout, 0 },
    { 89, g_NoText, (void *)Unknown427a10, 0 },
    { 90, g_NoText, (void *)MsgRemoveObjects, 0 },
    { 91, g_NoText, (void *)dplay_Nop, 0 },
    { 92, g_NoText, (void *)dplay_Nop, 0 },
    { 93, g_NoText, (void *)MsgFilePart, 0 },
    { 94, g_NoText, (void *)Msg4228e0, 0 },
    { 95, g_NoText, (void *)MsgCheckPos, 0 },
    { 96, g_NoText, (void *)MsgPoof, 0 },
    { 97, g_NoText, (void *)MsgSessionPart, 0 },
    { 98, g_NoText, (void *)dplay_Nop, 0 },
    { 99, g_NoText, (void *)MsgSlots, 0 },
    { 100, g_NoText, (void *)MsgTeleport, 0 },
    { 101, g_NoText, (void *)Msg4229e0, 0 },
    { 102, g_NoText, (void *)MsgTimeRequest, 0 },
    { 103, g_NoText, (void *)MsgIdList, 0 },
    { 0, 0, 0, 0 },
};
extern int g_DebugFlags;                                     // 0x9f3718
extern int g_9f371c;                                         // 0x9f371c
// g_96c774: a field of g_PlayerState (player.h)
extern int g_GameType;                                       // 0x9f21a4
extern int g_Multiplayer;                                    // 0x9f2188
extern PLACE g_7eebf8;                                       // 0x7eebf8 (netmsg.cpp)
extern unsigned long g_7c7264;                               // 0x7c7264
extern unsigned long g_7c7268;                               // 0x7c7268
// Fields of g_NetTimer (0x71f288, neticon.cpp).
class CNetTimer;
extern CNetTimer g_NetTimer;                                 // 0x71f288
#define g_71f290 (*(int *)((char *)&g_NetTimer + 0x08))          // 0x71f290
#define g_71f294 (*(int *)((char *)&g_NetTimer + 0x0c))          // 0x71f294
#define g_71f298 (*(int *)((char *)&g_NetTimer + 0x10))          // 0x71f298
#define g_71f2a4 (*(unsigned long *)((char *)&g_NetTimer + 0x1c)) // 0x71f2a4
union NEXTLINK;
#define g_7c7238 (*(short *)&g_NextLink)                     // 0x7c7238
extern int g_9f2194;                                         // 0x9f2194
extern int g_IsHost;                                         // 0x9f2190
extern int g_Seed;                                           // 0xe934f8 (fixmath.cpp)
extern unsigned short g_RoundId;                             // 0x9d7a7c (glass.cpp)
extern int g_7c7298;                                         // 0x7c7298
extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8                                         // 0x9f2190
extern int g_Frame;                                          // 0x9f374c
extern char g_SoundBank[];                                  // 0x9fb900
extern DFINT g_RespawnEffect;                                  // 0xa02138

CLIENTSTATE g_ClientState;                                   // 0x71e918 (0x41a850)
CFileList g_ClientFiles;                                     // 0x71f3a8 (0x41a870)
CLIENTEMPTY g_ClientEmpty;                                   // 0x41a8a0
CLock g_ClientLock1;                                         // 0x71f3e0 (0x41a8b0)
CLock g_ClientLock2;                                         // 0x71e7a0 (0x41a8e0)
MARK g_ClientMarks[64];                                      // 0x71e8d4, the marks of the players (client.cpp)
CLIENTCOUNTS g_ClientCounts;                                 // 0x71f3d0 (0x41a910)
// 0x71e014: the empty text that many files use (C linkage: the C library
// uses it too). Its place is before this file's other .bss; the size: the
// next global.
extern "C" { char g_NoText[4]; }                             // 0x71e014
NOTE g_Notes[16];                                            // 0x71e018
MSGBUF g_Msg;                                                // 0x71e0b8
int g_Unknown71e4bc;                                         // 0x71e4bc
int g_Unknown71e4c0;                                         // 0x71e4c0
SERVERINFO g_ServerInfo;                                     // 0x71e4c8
OBJECT g_SoundObj;                                           // 0x71e500, the place of a sound
char g_ExpandBuf[0x100];                                     // 0x71f2a8 (the size: up to g_ClientFiles)
GAMEOVER g_GameOver;                                         // 0x71f1a8
POSREC g_LastPos;                                            // 0x71f4a8
struct CLIENTBLOCK g_ClientBlock;                           // 0x71f4b8, the state of the client (gblocks.h)

// Sends the position of the player to the server, in a game of several
// players.
static inline void SendPlayerPos(void)
{
    POSREC pos;

    if (g_Multiplayer && g_PlayerState.player && !g_ClientUnknown6239e0 && !(g_PlayerState.player->flags & 4)) {
        pos.x = g_PlayerState.player->pos.x;
        pos.y = g_PlayerState.player->pos.y;
        pos.z = g_PlayerState.player->pos.z;
        pos.time = g_7c72cc;
        g_LastPos = pos;
        g_Msg.len = BuildPosMsg((int *)g_Msg.data, 0x400, (int *)&pos);
        g_Net.Send(0x3e, 1, 0, g_Msg.data, g_Msg.len);
    }
}

// 0x41a930: the header of the map of the server.
void MsgMapHeader(int from, char *msg)
{
    g_MapHeader = *(MAPHDR *)msg;
    SetMapHeader(g_MapHeader.unknown84);
}

// 0x41a960
void MsgRespawn(int from, char *msg)
{
    g_PlayerState.unknown19c = 0xff;
    OBJF(g_PlayerState.player, int, 0x248) = 1;
    PlaySound2(g_RespawnEffect, &g_PlayerState.player->pos);
}

// 0x41a9a0: the server turns an attribute of the classes off.
void MsgClearCharValues(int from, char *msg)
{
    ClearCharValue(*msg);
}

// 0x41a9e0: the start of the player in the map: its place and its
// ammunition, the list of the objects of the map, then the first
// requests to the server.
// near (1839 of 1838 bytes, 513 instructions): one difference is left. In
// the loop of the waypoint names (0x41ab50) retail reads the identifier,
// adds 2 to the pointer, reads the name from (%esi) and adds 2 again after
// the two `lea`; ours reads the name from 2(%esi) and adds 2 two times
// later. Tried: `*(*(short **)&p)++`, `*(short *)(p += 2)`, the second add
// after the store of the object, the name read in the sprintf call.
// Wave 6, without result: MSGREAD for one or the two reads (two reads
// move p out of esi in all the function), `p++; p++`, a reference cast,
// `((short *)p)[1]`, a local pointer to the path object, the store of the
// object between the two reads.
// Done in wave 6: the identifier that is sent is the second short of an
// array of two (retail stores it at 0xe(%ebp) as 16 bits; a single short
// gives a 32-bit store at 0xc), the test of the flags 0x20 and 0x40 is two
// tests (one test of 0x60 puts the constant in dl before the loop), and
// the message 0x29 uses MSGWRITE (the store before the add gives `lea
// 0x2(%esi),%eax` for the length; retail has `mov $0x2,%eax`). The text of
// the name is a local before the strncpy call (retail pushes 15 after the
// call of GameText2 and has one `add $0x20,%esp`).
// Retail reloads g_PlayerState.player and g_PlayerState.unknownc4 after
// each store to g_PlayerState.bases[]: thus the globals 0x96c290..0x96c4d4
// are one structure.
void MsgStart(int from, char *msg)
{
    char *p;
    int seq;
    int x, y, z;
    int yaw, pitch, roll;
    int count;
    int n;
    int i;
    int id;
    int name;
    OBJECT *obj;
    char *q;
    char key[32];

    p = msg;
    seq = MSGREAD(p, int);
    x = MSGREAD(p, int);
    y = MSGREAD(p, int);
    z = MSGREAD(p, int);
    yaw = MSGREAD(p, short) << 16;
    pitch = MSGREAD(p, short) << 16;
    roll = MSGREAD(p, short) << 16;
    g_ClientUnknown71f4c4 = seq;
    for (i = 0; i < 30; i++)
        g_PlayerState.ammo[i] = MSGREAD(p, int);
    count = MSGREAD(p, short);
    if (!g_IsHost) {
        g_7eebf8.pos.x = x;
        g_7eebf8.pos.y = y;
        g_7eebf8.pos.z = z;
    }
    g_ClientUnknown6239e0 = 0;
    g_7c7264 = 0;
    g_7c7268 = 0;
    g_PlayerState.player->pos.x = x;
    g_PlayerState.player->pos.y = y;
    g_PlayerState.player->pos.z = z;
    g_PlayerState.player->yaw = yaw;
    g_PlayerState.player->pitch = pitch;
    g_PlayerState.player->roll = roll;
    g_PlayerState.player->flags &= ~2;
    SendPlayerPos();
    ReloadWeapons(g_PlayerState.slotammo, g_PlayerState.weapons, g_PlayerState.player);
    FindObjectPlane(g_PlayerState.player);
    if (g_GameType == 2) {
        g_PlayerState.unknown23c = count;
        for (i = 0; i < g_PlayerState.unknown23c; i++) {
            id = *(short *)p;
            p += sizeof(short);
            name = *(short *)p;
            p += sizeof(short);
            g_PlayerState.objects[i] = &g_PathObjects[id];
            sprintf(key, "STRWPNAME%03i", name);
            q = GameText2("WPNames", key);
            strncpy(&OBJF(&g_PathObjects[id], char, 0xc8), q, 15);
            OBJF(&g_PathObjects[id], char, 0xd7) = 0;
        }
    } else {
        n = 0;
        for (i = 0, obj = g_Objects2; i < g_NumObjects2; i++, obj++)
            if (obj->def && (obj->def->flags & 0x8000))
                g_PlayerState.objects[n++] = obj;
        for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
            if (obj->def) {
                if (obj->def->kind == 0xffd || obj->def->kind == 0xffb || obj->def->kind == 0xfff)
                    g_PlayerState.objects[n++] = obj;
                if (obj->def->flags & 0x8000)
                    g_PlayerState.objects[n++] = obj;
            }
        for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
            if (obj->def) {
                if (obj->def->kind == 0x1004 || obj->def->kind == 0x1002
                    || obj->def->kind == 0x1007 || obj->def->kind == 0x1006)
                    g_PlayerState.objects[n++] = obj;
                if (obj->def->kind == 0x1002 && g_PlayerState.player->side == 1 && g_PlayerState.unknownc4 < 32)
                    g_PlayerState.bases[g_PlayerState.unknownc4++] = obj;
                if (obj->def->kind == 0x1004 && g_PlayerState.player->side == 2 && g_PlayerState.unknownc4 < 32)
                    g_PlayerState.bases[g_PlayerState.unknownc4++] = obj;
                if (obj->def->kind == 0x1007 && g_PlayerState.player->side == 3 && g_PlayerState.unknownc4 < 32)
                    g_PlayerState.bases[g_PlayerState.unknownc4++] = obj;
                if (obj->def->kind == 0x1006 && g_PlayerState.player->side == 4 && g_PlayerState.unknownc4 < 32)
                    g_PlayerState.bases[g_PlayerState.unknownc4++] = obj;
            }
        for (i = 0, obj = g_PathObjects; i < g_NumPathObjects; i++, obj++)
            if (obj->def && (obj->def->kind == 0x178a || obj->def->kind == 0x178b
                             || obj->def->kind == 0x178c || obj->def->kind == 0x17cc
                             || obj->def->kind == 0x17cd))
                g_PlayerState.objects[n++] = obj;
        for (i = 0, obj = g_Objects2; i < g_NumObjects2; i++, obj++)
            if (obj->def && (obj->def->flags & 0x80000))
                g_PlayerState.objects[n++] = obj;
        g_PlayerState.unknown23c = n;
    }
    if (!g_IsHost) {
        q = g_Msg.data;
        *(int *)q = g_ClientUnknown71f4bc;
        q += sizeof(int);
        *(int *)q = g_ClientUnknown71f4c4;
        q += sizeof(int);
        *(short *)q = 0;
        q += sizeof(short);
        SendMsgEnd(0x28, q);
        q = g_Msg.data;
        MSGWRITE(q, short, 0);
        SendMsgEnd(0x29, q);
        SendEmptyMsg(0x2d);
        SendEmptyMsg(0x32);
        g_71f290 = 0;
        g_71f294 = 0;
        g_71f2a4 = GetTickCount() + 10000;
        g_71f298 = 0;
    }
    g_7c7236 = 0;
    q = g_Msg.data;
    *q++ = 0;
    *q++ = 0x37;
    SendMsgEnd(0x22, q);
    SendEmptyMsg(0x23);
    g_7c7238 = -1;
    if (!g_IsHost && g_9f2194 && g_NumObjectsB) {
        for (i = 0, obj = g_ObjectsB; i <= g_NumObjectsB; i++, obj++)
            if (obj->def && (obj->def->flags & 0x20 || obj->def->flags & 0x40)) {
                short s[2];

                s[1] = ((char *)obj - (char *)g_Objects) / sizeof(OBJECT);
                g_Net.Send(0x2a, 1, -1, &s[1], 2);
                if (obj->unknown134) {
                    s[1] = ((char *)obj->unknown134 - (char *)g_Objects) / sizeof(OBJECT);
                    g_Net.Send(0x2a, 1, -1, &s[1], 2);
                }
                g_7c7238 = i;
                break;
            }
    }
    SendPlayerPos();
}

// 0x41b110: an order to an object (0xaa, 0xab, 0xad).
// near: retail loads the flag byte with movsx; ours with xor and mov.
// Tried: char, signed char and volatile char reads, a cast to unsigned
// before the mask, >> then & 1, a char cast of the int field, / 32 in
// place of >> 5, a char cast of the masked value. Wave 5 (first
// difference: retail 0x41b182 `movsbl 0x100(%eax),%ecx`, ours `xor
// %ecx,%ecx; mov 0x100(%eax),%cl`): all these give the zero-extended
// load: an inline function with a char parameter, an inline function
// that returns the char, bit-fields (unsigned, int, bool, enum, signed
// char, int :8), `<< 26 >> 31`, a short or __int64 cast, a volatile
// char read.
void MsgOrder(int from, char *msg)
{
    char *p = msg;
    OBJECT *obj = &g_Objects[MSGREAD(p, short)];

    p += 2;
    MSGTRACE(p);
    if (obj) {
        switch (((short *)p)[-1]) {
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
        if (g_PlayerState.player == obj) {
            g_PlayerState.flag20 = (unsigned int)(OBJF(obj, signed char, 0x100) & 0x20) >> 5;
            g_PlayerState.flag40 = (unsigned int)(OBJF(obj, signed char, 0x100) & 0x40) >> 6;
        }
    }
}

// 0x41b1b0
void MsgUnknown41b1b0(int from, char *msg)
{
    ClearMarks();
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
    MSGTRACE(p);

    // the last value is read in the call (the permuter farm found it)
    Unknown5382e0(a, b, c, d, e, f, g, MSGREAD(p, unsigned char) << 24);
    MSGTRACE(p);
}

// 0x41b230
void MsgUnknown41b230(int from, char *msg)
{
    char *p = msg;
    short a = MSGREAD(p, short);
    char b = MSGREAD(p, char);
    char c = MSGREAD(p, char);
    MSGTRACE(p);
    char d = *p;

    ((ADDMARK_DCB)AddMark)(a, b, c, d);
}

// 0x41b270: the server checks the class of the player.
void MsgCharCheck(int from, char *msg)
{
    int *p = (int *)g_Msg.data;
    int key = *(int *)msg;

    *p++ = CharAttrCheck(OBJF(g_PlayerState.player, unsigned char, 0x244), key);
    SendMsgEnd(0x1c, p);
}

// 0x41b2c0: a new object (a DCB) from the server.
// The name is read with the inline ReadText of client.h.
void MsgNewDcb(int from, char *msg)
{
    char *p;
    int id;
    OBJECT *obj;
    int n;
    int s;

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
        n = MSGREAD(p, short);
        obj->used = FindObjDef(n);
        InitObject(obj);
        OBJF(obj, int, 0x48) = MSGREAD(p, int);
        p += ReadText(&OBJF(obj, char, 0xc8), p, 0x10);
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
        MSGTRACE(p);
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
    int id;

    if (!g_IsHost) {
        p = msg;
        id = MSGREAD(p, short);
        anim = MSGREAD(p, unsigned short);
        MSGTRACE(p);
        obj = &g_Objects[id];
        obj->health = 0;
        obj->anim = anim;
        obj->unknown15e = 0;
        if (obj->func22c)
            obj->func22c(obj, 4, 0);
        if (obj == g_PlayerState.player)
            g_PlayerState.deathtime = g_Frame;
    }
}

// 0x41b520
void MsgHit(int from, char *msg)
{
    char *p;
    OBJECT *obj;
    int n;
    int id;

    if (!g_IsHost) {
        p = msg;
        id = MSGREAD(p, short);
        n = MSGREAD(p, short);
        MSGTRACE(p);
        obj = &g_Objects[id];
        obj->health = 0;
        if (!(obj->flags & 4)) {
            OBJF(GetEvent(), int, 0x38) = n;
            if (obj->func22c)
                obj->func22c(obj, 4, 0);
        }
    }
}

// 0x41b580: a sound at a place.
// near: the schedule of the reads (retail stores pos.x after the second add
// and pushes esi later). Tried: all 81 forms of the four reads (MSGREAD,
// with volatile, MSGREADU), reads into locals first, MSGTRACE after each
// read.
void MsgSound(int from, char *msg)
{
    char *p;
    VECTOR pos;
    unsigned int sound;
    DFINT s;

    if (!g_IsHost) {
        p = msg;
        // The volatile reads keep the order of the reads and the stores.
        pos.x = MSGREAD(p, int);
        pos.y = MSGREAD(p, volatile int);
        pos.z = MSGREAD(p, volatile int);
        sound = MSGREAD(p, unsigned short);
        MSGTRACE(p);
        s = FindSoundSet(p, g_SoundBank);
        SpawnEffect(0, 0, &pos, sound);
        if (s)
            PlaySound2(s, &pos);
    }
}

// 0x41b5f0
void MsgSay(int from, char *msg)
{
    char *p = msg;

    if (!g_IsHost) {
        p += strlen(p) + 1;
        MSGTRACE(p);
        PlayerSay(OBJF(g_PlayerState.player, int, 0x244), msg, *(short *)p);
    }
}

// 0x41b630: a note of the server: it replaces the note of the same id, or
// takes a free entry.
void MsgNote(int from, char *msg)
{
    NOTE note;
    int i;

    if (!g_IsHost) {
        CopyNote(&note, (NOTE *)msg);
        for (i = 0; i < 16; i++)
            if (!g_Notes[i].used || g_Notes[i].id == note.id) {
                g_Notes[i] = note;
                return;
            }
    }
}

// 0x41b6b0: a static thing that the server sends.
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
    MSGTRACE(p);
    def = MSGREAD(p, short);
    MSGTRACE(p);
    name = p;
    p += strlen(p) + 1;
    MSGTRACE(p);
    flags = MSGREAD(p, int);
    MSGTRACE(p);
    x = MSGREAD(p, int);
    MSGTRACE(p);
    y = MSGREAD(p, int);
    MSGTRACE(p);
    z = MSGREAD(p, int);
    MSGTRACE(p);
    mask = MSGREAD(p, int);
    MSGTRACE(p);
    yaw = MSGREAD(p, short) << 16;
    MSGTRACE(p);
    pitch = MSGREAD(p, short) << 16;
    MSGTRACE(p);
    side = MSGREAD(p, char);
    MSGTRACE(p);
    goal = MSGREAD(p, unsigned short);
    MSGTRACE(p);
    carrier = MSGREAD(p, unsigned short);
    MSGTRACE(p);
    doors = MSGREAD(p, char);
    MSGTRACE(p);
    ue6 = MSGREAD(p, char);
    MSGTRACE(p);
    home1 = MSGREAD(p, int);
    MSGTRACE(p);
    home2 = MSGREAD(p, int);
    MSGTRACE(p);
    u285 = MSGREAD(p, char);
    MSGTRACE(p);
    u284 = MSGREAD(p, char);
    MSGTRACE(p);
    obj = &g_ObjectsB[id];
    LoadProgressNow();
    memset(obj, 0, sizeof(OBJECT));
    obj->flags = flags;
    obj->pos.x = x;
    obj->pos.y = y;
    obj->pos.z = z;
    obj->yaw = yaw;
    obj->hitmask = mask;
    obj->pitch = pitch;
    obj->side = side;
    OBJF(obj, short, 0xe6) = ue6;
    OBJF(obj, char, 0x285) = u285;
    OBJF(obj, char, 0x284) = u284;
    if (goal)
        obj->unknown134 = (DFINT)&g_Objects[goal - 1];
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
    TouchObject(obj);
    if (flags & 4) {
        obj->health = 0;
        obj->flags |= 8;
    }
    if (id >= g_NumObjectsB)
        g_NumObjectsB = id + 1;
}

// 0x41b950: an object (a soldier or a thing of the main list) that the
// server sends. It counts the object in g_NumObjectsB with its index in
// g_ObjectsB (g_Objects + 256; for an id below 256 the unsigned index is
// very large: docs/RETAIL_BUGS.md).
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
    MSGTRACE(p);
    def = MSGREAD(p, short);
    MSGTRACE(p);
    name = p;
    p += strlen(p) + 1;
    MSGTRACE(p);
    flags = MSGREAD(p, int);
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
    side = MSGREAD(p, char);
    MSGTRACE(p);
    goal = MSGREAD(p, short);
    MSGTRACE(p);
    carrier = MSGREAD(p, short);
    MSGTRACE(p);
    uea = MSGREAD(p, short);
    MSGTRACE(p);
    ue8 = MSGREAD(p, unsigned char);
    MSGTRACE(p);
    uee = MSGREAD(p, short);
    MSGTRACE(p);
    uec = MSGREAD(p, unsigned char);
    MSGTRACE(p);
    uf2 = MSGREAD(p, short);
    MSGTRACE(p);
    uf0 = MSGREAD(p, unsigned char);
    MSGTRACE(p);
    uf4 = MSGREAD(p, short);
    MSGTRACE(p);
#ifdef DFSRC_MODERN
    // the id, the goal and the carrier come from the network: an object
    // of the three lists (g_Objects, g_ObjectsB, g_Objects2: 256 + 1200 +
    // 1200), or the message is ignored (RETAIL_BUGS.md)
    if (id < 0 || id >= 256 + 1200 + 1200)
        return;
    if (goal < 0 || goal > 256 + 1200 + 1200)
        goal = 0;
    if (carrier < 0 || carrier > 256 + 1200 + 1200)
        carrier = 0;
#endif
    obj = &g_Objects[id];
    memset(obj, 0, sizeof(OBJECT));
    OBJF(obj, short, 0xf4) = uf4;
    OBJF(obj, short, 0xe8) = ue8;
    OBJF(obj, short, 0xea) = uea;
    OBJF(obj, short, 0xec) = uec;
    OBJF(obj, short, 0xee) = uee;
    OBJF(obj, short, 0xf0) = uf0;
    OBJF(obj, short, 0xf2) = uf2;
    obj->flags = flags;
    obj->pos.x = x;
    obj->pos.y = y;
    obj->pos.z = z;
    obj->yaw = yaw;
    obj->pitch = pitch;
    obj->side = side;
    if (goal)
        obj->unknown134 = (DFINT)&g_Objects[goal - 1];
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
#ifdef DFSRC_MODERN
        // the name has 0x18 bytes (+0xc8..+0xdf, before the group)
        strncpy(&OBJF(obj, char, 0xc8), name, 0x17);
        OBJF(obj, char, 0xdf) = 0;
#else
        strcpy(&OBJF(obj, char, 0xc8), name);
#endif
    }
#ifdef DFSRC_MODERN
    // an object before g_ObjectsB does not count in g_NumObjectsB; retail
    // divides as an unsigned value, and an id below 256 gives a very
    // large count (RETAIL_BUGS.md)
    if (obj >= g_ObjectsB) {
        n = obj - g_ObjectsB;
        if (n >= g_NumObjectsB)
            g_NumObjectsB = n + 1;
    }
#else
    n = ((char *)obj - (char *)g_ObjectsB) / sizeof(OBJECT);
    if (n >= g_NumObjectsB)
        g_NumObjectsB = n + 1;
#endif
    TouchObject(obj);
    FindObjectPlane(obj);
}

// 0x41bc30: the vehicles and the moving things that the server sends,
// count of them from the index first, with their doors.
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
    DOOR *door;

    if (g_ClientLevel < 2)
        g_ClientLevel = 2;
    LoadProgressNow();
    p = msg;
    first = MSGREADU(p, short);
    count = MSGREADU(p, short);
    for (i = 0; i < count; i++) {
        obj = &g_Objects2[first + i];
        memset(obj, 0, sizeof(OBJECT));
        def = MSGREADU(p, short);
        if (def) {
            obj->pos.x = MSGREADU(p, int);
            obj->pos.y = MSGREADU(p, int);
            obj->pos.z = MSGREADU(p, int);
            obj->yaw = MSGREADU(p, short) << 16;
            obj->pitch = MSGREADU(p, short) << 16;
            obj->hitmask = MSGREADU(p, int);
            obj->side = MSGREADU(p, char);
            obj->flags = MSGREADU(p, char);
            OBJF(obj, short, 0xe6) = MSGREADU(p, unsigned char);
            OBJF(obj, char, 0x285) = MSGREADU(p, char);
            OBJF(obj, char, 0x284) = MSGREADU(p, char);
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
            TouchObject(obj);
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
        TouchObject(obj);
    }
    if (m->count + m->first >= g_NumPathObjects)
        g_NumPathObjects = m->count + m->first;
}

// 0x41bf90
void MsgUnknown41bf90(int from, char *msg)
{
    g_ClientDone = 1;
}

// 0x41bfa0
void MsgUnknown41bfa0(int from, char *msg)
{
    g_ClientUnknown71f4bc = *(int *)msg;
}

// 0x41bfb0
void MsgUnknown41bfb0(int from, char *msg)
{
    g_ClientConnected = *(int *)msg;
}

// 0x41bfc0
void MsgUnknown41bfc0(int from, char *msg)
{
    if (!g_IsHost)
        FreeObject(&g_Objects[*(short *)msg]);
}

// 0x41bff0
void MsgUnknown41bff0(int from, int a, int b)
{
    MsgObjState(a, b);
}

// 0x41c010
void MsgUnknown41c010(int from, int a, int b)
{
    MsgRoundData(a, b);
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
        Report(text, g_ReportColor, 0x3a2);
    else if (kind == 1)
        ShowText(text, g_TeamColor, 0x3a2);
    else if (kind == 2)
        ShowText(text, g_ChatColor, 0x3a2);
    else if (kind == 3)
        ShowText(text, g_Color9f3670, 0x3a2);
    else if (kind == 4)
        ShowText(text, g_TeamColor, 0x3a2);
    else if (kind == 5)
        ShowText(text, g_TeamColor, 0x3a2);
    else if (kind == 7)
        Report(text, g_ReportColor, 0x3a2);
    else if (kind == 8)
        Report(text, g_Color9f367c, 0x3a2);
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
// near: retail adds the third speed in ebx (it loads params.vel.z, adds and
// stores it; ours adds to memory), and it keeps id in the slot -0x4 (with
// the item of the weapon), x and y in -0x8 and -0xc and z in -0x18; ours
// keeps x, y, z in the first three and id in -0x18. The names z1..z4 give
// the slots of the four angle values. Tried: other orders of the
// declarations (no change), id = def->item (id then goes to -0x14),
// params.vel.z = params.vel.z + ... Wave 6: the stack slots are now
// retail's; the only difference is the third speed (0x41c3ad: `mov
// -0xc4(%ebp),%ebx`, `add %eax,%ebx`, the store after the pushes).
// Without result: a block local for the sum (same code), a local that
// gets the speed first (962 bytes: the constant 0x10000 moves to edi),
// the operands exchanged, casts to long, unsigned and __int64, a read
// through `*(int *)&`.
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

    if (g_IsHost)
        return;
    p = msg;
    flags = MSGREAD(p, unsigned char);
    id = MSGREAD(p, unsigned char);
    g_Seed = MSGREAD(p, int);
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
        int z2, z1, z3, z4;                     // sin, cos of the yaw; sin, cos of the pitch

        g_RoundId = key;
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
        FireShot(&req);
        ammo = &g_AmmoDefs[id];
        if (ammo->unknown50)
            PlaySoundDelayed(ammo->unknown50, &place.pos, obj);
        if (ammo->unknown54) {
            memset(&params, 0, sizeof(params));
            SinCos2(place.angle.x, &z2, &z1);
            SinCos2(place.angle.y, &z3, &z4);
            params.vel.x += FixedMul22(FixedMul22(z1, z4), 0x10000);
            params.vel.y += FixedMul22(FixedMul22(z2, z4), 0x10000);
            params.vel.z = params.vel.z + FixedMul22(z3, 0x10000);
            SpawnEffect(obj, &params, &place.pos, ammo->unknown54);
        }
    } else if (flags & 2) {
        WEAPONDEF *def;
        int item;
        WEAPON local;

        def = WeaponDef(id);
        if (!def)
            return;
        item = def->item;
        if (obj->attached) {
            if (obj->attached->def->flags & 0x20)
                w = VehicleWeapon(obj->attached);
            w->mode = 2;
            w->unknown59 = 0x40;
            OBJF(w, PLACE, 0x40) = place;
            OBJF(w, char, 0x58) = 1;
            w->unknown5b = c;
            OBJF(w, int, 0x5c) = 0;
            ((DEFAULTACTION3)DefaultAction)(def->actions[2], w, obj);
            ((DEFAULTACTION3)DefaultAction)(def->actions[3], w, obj);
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
            ((DEFAULTACTION3)DefaultAction)(def->actions[2], w, obj);
            ((DEFAULTACTION3)DefaultAction)(def->actions[3], w, obj);
            OBJF(w, int, 0x5c) = 0;
            OBJF(w, char, 0x58) = 0;
            if (OBJF(def, int, 0x44) == 1)
                OBJF(obj, char, 0x216) = 0x28;
            if (OBJF(def, int, 0x44) == 2)
                OBJF(obj, char, 0x215) = 8;
        }
        g_RoundId = key;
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
        FireShot(&req);
    }
}

// 0x41c590: the text of the team order of an object.
void MsgObjText(int from, char *msg)
{
    char *p = msg;
    OBJECT *obj = &g_Objects[MSGREAD(p, short)];

    MSGTRACE(p);
    if (obj->used && obj->info)
        CopyText(obj->info->text, p, 0x20);
}

// 0x41c5f0: a waypoint of a player.
void MsgWaypoint(int from, char *msg)
{
    char *p = msg;
    int a, b;

    p += strlen(p) + 1;
    MSGTRACE(p);
    a = MSGREAD(p, int);
    MSGTRACE(p);
    b = MSGREAD(p, int);
    MSGTRACE(p);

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

// 0x41c680: an object (or the player) comes back to life at a place.
void MsgRespawnObj(int from, char *msg)
{
    char *p;
    int id;
    int a;
    int x, y, z;
    int yaw, pitch, roll;
    OBJECT *obj;
    PLAYERAMMO *ammo;

    p = msg;
    id = MSGREAD(p, short);
    a = MSGREAD(p, short);
    x = MSGREAD(p, int);
    y = MSGREAD(p, int);
    z = MSGREAD(p, int);
    yaw = MSGREAD(p, int);
    pitch = MSGREAD(p, int);
    roll = MSGREAD(p, int);
    MSGTRACE(p);
    obj = &g_Objects[id];
    obj->carrier = 0;
    ClearDialogQueue();
    if (!(obj->flags & 4))
        return;
    if (obj == g_PlayerState.player) {
        int *q;

        g_PlayerState.unknown220 = 0;
        g_PlayerState.unknown221 = 0;
        g_Unknown9f36c0 = 0;
        g_PlayerState.unknown150 = 0;
        g_PlayerState.flag40 = 0;
        g_PlayerState.flag20 = 0;
        g_PlayerState.unknown240 = 0;
        g_PlayerState.unknown19c = 0;
        Unknown4bd120();
        g_ClientUnknown6239e0 = 0;
        q = (int *)g_Msg.data;
        *q++ = g_7c72cc;
        SendMsgEnd(0x1f, q);
        if (!g_IsHost) {
            SetObjectState(obj, a);
            g_DebugFlags &= ~0x80;
            g_9f371c &= ~0x3e;
            g_PlayerState.player->flags &= ~0x10;
            obj->flags &= ~0xc;
            obj->model = obj->def->model;
            obj->unknown2c = OBJF(obj->def, int, 0xc0);
            obj->func224 = OBJF(obj->def, OBJFN, 0x12c);
            OBJF(obj, OBJFN, 0x228) = OBJF(obj->def, OBJFN, 0x130);
            obj->partmask = 0;
            obj->health = 1;
            HealObject(obj);
            obj->aim.y = y;
            obj->pos.y = y;
            obj->aim.z = z;
            obj->pos.z = z;
            obj->aim.x = x;
            obj->pos.x = x;
            OBJF(obj, int, 0x60) = yaw;
            obj->yaw = yaw;
            obj->motion[0] = 0;
            obj->motion[1] = 0;
            obj->motion[2] = 0;
            OBJF(obj, int, 0x80) = 0;
            obj->motion[3] = 0;
            obj->motion[4] = 0;
            FindObjectPlane(obj);
            if (OBJF(obj->def, OBJFN1, 0x11c))
                OBJF(obj->def, OBJFN1, 0x11c)(obj);
            ResetCamera();
        }
    } else {
        obj->pos.x = x;
        obj->pos.y = y;
        obj->pos.z = z;
        obj->yaw = yaw;
        obj->pitch = pitch;
        obj->roll = roll;
        obj->motion[0] = 0;
        obj->motion[1] = 0;
        obj->motion[2] = 0;
        OBJF(obj, int, 0x80) = 0;
        obj->motion[3] = 0;
        obj->motion[4] = 0;
        obj->func224 = OBJF(obj->def, OBJFN, 0x12c);
        OBJF(obj, OBJFN, 0x228) = OBJF(obj->def, OBJFN, 0x130);
        obj->model = obj->def->model;
        obj->unknown2c = OBJF(obj->def, int, 0xc0);
        obj->flags &= ~0xc;
        obj->partmask = 0;
        obj->health = 1;
        OBJF(obj, int, 0x100) = 0;
        HealObject(obj);
        if (OBJF(obj->def, OBJFN1, 0x11c))
            OBJF(obj->def, OBJFN1, 0x11c)(obj);
    }
    if (!OBJF(obj, int, 0x248)) {
        if (g_IsHost) {
            ammo = FindPlayer(obj);
            SetNames((char *)ammo + 0x5ea0, g_DefLoadout[0]);
            ClearWeapons((WEAPON *)((char *)ammo + 0xe0), obj);
            LoadWeaponSlots((WEAPON *)((char *)ammo + 0xe0), obj, (WPNSLOT *)((char *)ammo + 0x5ea0));
            SlotsAmmo((WEAPON *)((char *)ammo + 0xe0), ammo->ammo, OBJF(ammo, int, 0x68a0));
            ReloadWeapons(ammo->slots, (WEAPON *)((char *)ammo + 0xe0), obj);
        } else if (g_PlayerState.player == obj) {
            SaveWeapons(g_PlayerState.weapons, g_PlayerState.save);
            SetNames(g_96c774, g_DefLoadout[0]);
            memset(g_PlayerState.slotammo, 0, sizeof(g_PlayerState.slotammo));
            ClearWeapons(g_PlayerState.weapons, obj);
            LoadWeaponSlots(g_PlayerState.weapons, obj, (WPNSLOT *)g_96c774);
            SlotsAmmo(g_PlayerState.weapons, g_PlayerState.ammo, OBJF(g_PlayerState.player, int, 0x244));
            ReloadWeapons(g_PlayerState.slotammo, g_PlayerState.weapons, obj);
            LoadWeapons(g_PlayerState.weapons, g_PlayerState.save);
        }
        if (g_PlayerState.player == obj) {
            ResetHud();
            SelectWeaponId(g_PlayerState.unknown14c);
            SelectWeapon(OBJF(g_PlayerState.player, WEAPON *, 0xdc));
            g_PlayerState.player->weapondef = WeaponDefIndex(OBJF(g_PlayerState.player, WEAPON *, 0xdc)->def);
        }
    } else {
        ResetHud();
        if (g_PlayerState.player == obj) {
            ResetHud();
            SelectWeaponId(g_PlayerState.unknown14c);
            SelectWeapon(OBJF(g_PlayerState.player, WEAPON *, 0xdc));
            g_PlayerState.player->weapondef = WeaponDefIndex(OBJF(g_PlayerState.player, WEAPON *, 0xdc)->def);
        }
    }
    if (g_PlayerState.player == obj && (g_GameType == 7 || g_GameType == 8))
        NearestBase();
    OBJF(obj, int, 0x248) = 0;
    SendPlayerPos();
}
