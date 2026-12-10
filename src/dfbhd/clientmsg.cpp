// clientmsg.cpp -- the handlers of the messages from the server to the
// client: the canned messages and the chat (STRCND*, STRCLI*), the fire
// missions, the emotes, the end of the mission, the state of the vehicles,
// the GOTO orders; and the builders of the messages of the client.
// Reconstructed for dfsrc from dfbhd.exe (0x41d6d0..0x424490); the
// eighteenth object of the link. The name of the file is ours. Only some
// functions are written.

#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "object.h"
#include "objtype.h"
#include "ammodef.h"
#include "weapon.h"
#include "game.h"
#include "client.h"

// The place of an artillery or smoke round.
struct ARTYPOS {
    int x, y, z;
    int radius;                                 // +0x0c
    int unknown10;
    int unknown14;
    int z2;                                     // +0x18
};

extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount(void);

extern "C" {
int InitPlayerList(int n);                                   // 0x428a70
int BuildJoin(char *buf, int size, JOININFO *join);
void Hook468480(int a, int b);                            // 0x468480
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
void SetCmdMode(int a);                                   // 0x45f8b0
void QueueCommand(int a, int b, int c, int d, int e);       // 0x45f8c0
void ScriptSay(void *effect, OBJECT *obj);                  // 0x4944f0
void PlayMenuSound(int sound);                                  // 0x4be3a0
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
int WeaponCount(void);                                            // 0x4ca980
int WeaponDefCrc(int slot);                                       // 0x4ca990
int BuildAmmoCrc(char *buf, int size, int slot, unsigned int key);
void SetAttrMask(unsigned short mask);                       // 0x418d80 (chardefs.cpp defines it with an unsigned int; this caller sees a short)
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
void NearestFlagBase(void);                                    // 0x4890f0
void FindObjectPlane(OBJECT *obj);                           // 0x475460
char *MenuText(char *section, char *key);                    // 0x4b4e50
void ShowText(char *text, int color, int time);              // 0x462cb0
char *ExpandText(char *text, char *a, char *b, char *c);     // 0x469890
void Report(char *text, int color, int unknown);             // 0x462eb0
int FindSoundSet(char *name, void *sets);                    // 0x562a40
void PlaySound3(int sound, VECTOR *pos, OBJECT *src);        // 0x4be5d0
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
void InitScoreScroll(void);                                    // 0x51a2b0
void SaveStatsFile(void);                                    // 0x51d380
void MsgPlayerValues(int from, char *msg, int len);
void SetPlayer24(PLAYER *p, int v);                          // 0x4288b0
int BuildStateMsg(int *buf, int size);                       // 0x428330
void MsgRemoveObjects(int from, char *msg, int len);
void MsgFilePart(int from, char *msg, int len);
void MsgSessionPart(int from, char *msg, int len);
void MsgTimeRequest(int from, char *msg);
void FreeObject(OBJECT *obj);                                // 0x4418b0
PLAYER *FindPlayerId(PLAYERLIST *l, int id);                 // 0x4287a0
int BuildTimeMsg(char *buf, int size, int a, int b, int c, int n);
int ClientRecv(char *msg, int len, unsigned int flags);
void ResendPacket(unsigned int seq);                        // 0x4254f0
void Nothing(void);                                          // 0x5382e0
void NetDispatch(CNetClient *net, int a, int b, void (*fn)(void), int c, void *data, int len, unsigned int flags); // 0x432b70
void CountReceived(void *a, int len);                        // 0x4323e0
int BuildText3(char *buf, int size, char *s, int a, int b, int c);
int BuildObjState(char *buf, int size, OBJECT *obj, int a);
int WriteObjState(OBJECT *obj, char *buf, int size, int a, int *len); // 0x485cc0
int BuildShot(char *buf, int size, OBJECT *obj, short a, short b, int v0, int v1,
              int v2, int v3, int v4, int v5, int d, int e, int f, int g, int h, char i);
int BuildObjName(char *buf, int size, short v, OBJECT *obj);
void SendShot(OBJECT *obj, short a, short b, int v0, int v1, int v2, int v3, int v4,
              int v5, int d, int e, int f, int g, int h, char i);
int RandomB(void);                                           // 0x55e780
int Crc32(void *p, int size);                             // 0x4c6010
int ReplaceText(char *text, char *key, char *value);
char *ExpandAB(char *text, char *a, char *b);
void KillObject(int id, int kind, int arg);
int SendObjFlag(OBJECT *obj, char v);
void MsgObjFlag(int from, char *msg);
void SendMark(int index, int on);
void ReloadWeapon(OBJECT *obj, int v);                      // 0x4c9e10
int AmmoBar(int scoped, int index);
int BuildNearList(char *buf, int size);
int ClientShot(PLACE *pl, OBJECT *obj, OBJECT *target, int flags, int weapon, char c, int d);
int IsThirdPerson(void);                                     // 0x52ce00
PLAYERAMMO *FindPlayer(OBJECT *obj);                         // 0x4b1650
int ServerPlayerReady(PLAYERAMMO *ammo, int a);                  // 0x499d40
void ServerFiredRound(struct SHOTINFO *shot);                        // 0x4a9bc0
OBJECT *GetRounds(void);                                 // 0x48e210
int FireShot(struct SHOTREQ *req);                      // 0x48e2c0
int WeaponItem(int i);                                       // 0x4cad60
WEAPONDEF *WeaponDef(int i);                                 // 0x4cab90 (weapon.cpp)
int BuildHit(char *buf, int size, OBJECT *obj, char a, short b, PLACE *pl, OBJECT *target,
             int c, int d, int e, char f, char g);
void Unknown4240c0(void);
SORTLIST *NewSortList(int max);                              // 0x4bd200
void FreeSortList(SORTLIST **list);                          // 0x4bd260
void Unknown487650(void);                                    // 0x487650
void MarkCounts(void *a);                                 // 0x432400
void ClearCounts(void *a);                                 // 0x432420
void ClientNetFrame(void);                                    // 0x4255d0
}

// The connection timer of neticon.cpp; CNetIcon::Update (0x427bd0) works
// on it.
class CNetTimer;
class CNetIcon {
public:
    void Update();
};

extern CNetTimer g_NetTimer;                                 // 0x71f288
extern SORTLIST *g_NearList;                                 // 0x7c72a0
extern int g_NumObjects;                                     // 0x683f10
extern int g_Ping;                                           // 0x71f4d0
extern int g_7c7200;                                         // 0x7c7200
extern int g_7c7240;                                         // 0x7c7240
extern unsigned long g_7c7264;                               // 0x7c7264
extern unsigned long g_7c7268;                               // 0x7c7268
extern int g_7c726c;                                         // 0x7c726c
extern int g_7c72ac;                                         // 0x7c72ac
// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_Unknown7c72bc (*(int *)((char *)&g_Clock + 0x04))  // 0x7c72bc
extern int g_GameState4;                                     // 0x7c71e8
extern int g_ClientUnknown6239e0;                            // 0x6239e0
extern int g_872360;                                         // 0x872360
#include "camera.h"                                     // g_CamMode .. g_CamHeight

// g_96c76c: a field of g_PlayerState (player.h)
extern int g_Seed;                                           // 0xe934f8 (fixmath.cpp)
extern unsigned short g_RoundId;                             // 0x9d7a7c (glass.cpp)

// A shot that is fired (0x5c bytes, 0x4a9bc0).
struct SHOTINFO {
    PLAYERAMMO *ammo;                           // +0x00
    int unknown04;                              // +0x04
    OBJECT *obj;                                // +0x08
    int flags;                                  // +0x0c
    int weapon;                                 // +0x10
    PLACE place;                                // +0x14
    PLACE place2;                               // +0x2c
    int unknown44;                              // +0x44
    int unknown48;                              // +0x48
    int unknown4c;                              // +0x4c
    int bar;                                    // +0x50
    char c;                                     // +0x54
    int d;                                      // +0x58
};

// An object and a byte (3 bytes in the messages).
struct OBJBYTE {
    unsigned short id;
    unsigned char v;
};

// Copies n bytes of the message to dst (if dst is not 0); returns n.
inline int GetBytes(void *dst, char *src, int n)
{
    if (dst)
        memcpy(dst, src, n);
    return n;
}

extern MARK g_ClientMarks[64];                               // 0x71e8d4 (dcb.cpp), not ocean.cpp's g_Marks

extern char g_ExpandBuf[];                                   // 0x71f2a8
extern "C" char g_NoText[];                                  // 0x71e014 (dcb.cpp)

extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8
extern int g_NumAmmoDefs;                                    // 0x683eec

// The messages that came too early (0x71f3a8).
class CFileList;

// A kept message.
struct FILEENTRY {
    char unknown00[0x10];
    void *data;                                 // +0x10
    int len;                                    // +0x14
};

extern "C" {
int Unknown423f90(void);
int NetRecv(char *buf, int size, int *len, int a, unsigned int *flags); // 0x432070
void FreeFile(FILEENTRY **f);                                // 0x432df0
void SendAcks(int a);                                   // 0x425690
FILEENTRY *FindFile(CFileList *l, unsigned int seq);         // 0x432e50
void AddFile(CFileList *l, unsigned int seq, void *data, int len); // 0x432d50
}

extern CFileList g_ClientFiles;                              // 0x71f3a8
// Fields of g_ClientFiles (0x71f3a8, a CFileList of netmsg.h): the head of
// the received files (+0x18) and unknown24.
#define g_71f3cc (*(int *)((char *)&g_ClientFiles + 0x24))       // 0x71f3cc
#define g_71f3c0 (*(int *)((char *)&g_ClientFiles + 0x18))       // 0x71f3c0
// Fields of g_NetTimer (0x71f288, neticon.cpp).
#define g_71f290 (*(int *)((char *)&g_NetTimer + 0x08))          // 0x71f290
#define g_71f294 (*(int *)((char *)&g_NetTimer + 0x0c))          // 0x71f294
#define g_71f2a4 (*(unsigned long *)((char *)&g_NetTimer + 0x1c)) // 0x71f2a4
#define g_71f4f0 NETCLIENT_FIELD(unsigned int, 0x1c)         // 0x71f4f0
#define g_71f4f4 NETCLIENT_FIELD(unsigned int, 0x20)         // 0x71f4f4
#define g_71f4f8 NETCLIENT_FIELD(unsigned int, 0x24)         // 0x71f4f8
#define g_71f4fc NETCLIENT_FIELD(unsigned long, 0x28)        // 0x71f4fc
extern int g_GameEvents;                                     // 0x7c71d8
#define g_7c6500 (*(char (*)[0x20])((char *)&g_Net + 0xa702c)) // 0x7c6500, the counts (NETCOUNTS)
extern unsigned long g_ClientTime1;                          // 0x7c7224
extern unsigned long g_ClientTime2;                          // 0x7c7228
extern int g_7c72a4;                                         // 0x7c72a4
extern int g_7c72a8;                                         // 0x7c72a8

// The description of the session (0xb0 bytes, gameloop.cpp).
struct SESSION {
    unsigned char key[32];                      // +0x00
    int id;                                     // +0x20
    int maxplayers;                             // +0x24
    int unknown28;                              // +0x28
    int port;                                   // +0x2c
    char name[32];                              // +0x30
    char unknown50[32];                         // +0x50
    char unknown70[32];                         // +0x70
    unsigned char key2[32];                     // +0x90

    void Reset(void);                                        // 0x4b43f0
};

extern "C" SESSION g_Session;                                    // 0x9fb150
extern int g_Unknown71e4bc;                                  // 0x71e4bc
extern int g_Unknown71e4c0;                                  // 0x71e4c0
extern char g_SessionName[];                                 // 0x9f2008
extern char g_Unknown9f1fe8[];                               // 0x9f1fe8
extern int g_ClientPolls;                                    // 0x7c7258
extern int g_7f2c28;                                         // 0x7f2c28

#include "databuf.h"                                         // CDataBuf, 0x4467e0..0x446c00
#include "stats.h"                                           // GAMESCORE, g_GameStats
#include "player.h"
#include "playertail.h"

extern CDataBuf g_ClientLock1;                               // 0x71f3e0 (dcb.cpp)
extern CDataBuf g_ClientLock2;                               // 0x71e7a0 (dcb.cpp)
#define g_StatsBuf g_ClientLock1
#define g_FileBuf g_ClientLock2
extern GAMESCORE g_GameStats;                                // 0x9f72e0
#define g_71f1a8 (g_GameOver.unknown00)                       // 0x71f1a8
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

extern void *g_ClientStats3;                                 // 0x7c7294 (client.cpp)
#define g_GameInfo (*(GAMEINFO **)&g_ClientStats3)

// A statistic of the game (0x7c7278).
struct STATENTRY {
    int a, b, c;
};

// A player of the game and its object (0x7c7280).
struct PLAYERREF {
    OBJECT *obj;
    PLAYER *player;
};

extern void *g_ClientStats1;                                 // 0x7c7278 (client.cpp)
#define g_7c7278 (*(STATENTRY **)&g_ClientStats1)
extern int g_ClientStats1Count;                              // 0x7c727c (client.cpp)
#define g_NumStats g_ClientStats1Count
extern void *g_ClientStats2;                                 // 0x7c7280 (client.cpp)
#define g_PlayerRefs (*(PLAYERREF **)&g_ClientStats2)
extern int g_ClientStats2Count;                              // 0x7c7284 (client.cpp)
#define g_NumPlayerRefs g_ClientStats2Count
extern int g_ClientUnknown71f4bc;                            // 0x71f4bc
extern int g_ClientConnected;                                // 0x71f4c0

extern char g_7c7236;                                        // 0x7c7236

extern OBJECT *g_7c721c;                                     // 0x7c721c
extern DOOR g_Doors[];                                       // 0x87a7d8
extern OBJECT g_SoundObj;                                    // 0x71e500, the place of a sound

extern int g_7c7250;                                         // 0x7c7250
extern int g_7c7270;                                         // 0x7c7270
extern int g_7c7274;                                         // 0x7c7274
extern NOTE g_Notes[16];                                     // 0x71e018

extern int g_GameType;                                       // 0x9f21a4

extern OBJECT *g_Objects;                                    // 0x715900
extern int g_ClientLevel;                                    // 0x71f4c8
extern char g_7c6524[];                                      // 0x7c6524
extern int g_ClientJoined;                                   // 0x7c71c8
extern unsigned char g_7c7234;                                    // 0x7c7234
extern char g_7c7235;                                        // 0x7c7235
extern char g_9f1f62[];                                      // 0x9f1f62
extern int g_9f217c;                                         // 0x9f217c
extern int g_Replay;                                         // 0x9f2190
extern int g_9f2194;                                         // 0x9f2194
extern int g_ReportColor2;                                   // 0x9f3674
extern int g_Unknown9f36c0;                                  // 0x9f36c0
extern int g_GameState;                                      // 0x9f3704
extern int g_9f3710;                                         // 0x9f3710
extern int g_ReplayTime;                                     // 0x9f3740
extern int g_MissionsOver;                                   // 0x9f52bc
extern char g_SoundBank[];                                  // 0x9fb900
extern int g_SoundDenied;                                    // 0xa021cc
extern int g_SoundOk;                                        // 0xa021c8
extern JOININFO g_Join;                                      // 0x71f418
extern PLAYER *g_Pilot;                                      // 0xa34828 (menu.h: a pilot of the menus, not client.h's PLAYER)
extern int g_9f2190;                                         // 0x9f2190
extern int g_MsCount;                                        // 0x7c723c, the ping time (client.cpp)
#define g_7c723c g_MsCount
extern int g_71f4c8;                                         // 0x71f4c8
extern int g_7c7250, g_7c7254;                               // 0x7c7250, 0x7c7254
extern unsigned short g_7c7244, g_7c7246, g_7c7248;          // 0x7c7244

// The score of the game from the server (score.cpp: only the method that
// this file calls).
struct CSCORE {
    void Read(char *data, int size);                         // 0x4c2680
};

extern "C" CSCORE g_Score;                                   // 0xa033c8 (score.cpp)

int g_Ping;                                                  // 0x71f4d0
CNetClient g_Net;                                            // 0x71f4d4 (0xa7050 bytes, to 0x7c6524)
char g_7c6524[0x40];                                         // 0x7c6524 (the size: to 0x7c6564)

// The canned messages of the server ("Canned Msg", STRCND*): $A and $B are
// the names of the objects of the message (STRCLI01: no object).
#define CANNEDTEXT(key) MenuText("Canned Msg", key)
#define NOBODY MenuText("Client", "STRCLI01")
// Copies the name of obj (or STRCLI01) to buf.
#define CANNEDNAME(buf, obj) \
    if (!(obj)) \
        strcpy(buf, NOBODY); \
    else \
        strcpy(buf, &OBJF(obj, char, 0xc8))
#define PLAYEROBJ g_PlayerState.player

extern int g_9f21c4;                                         // 0x9f21c4, the option mp_verbose (menus.cpp)
extern int g_ReportColor;                                    // 0x9f3660 (gameloop.cpp)
extern int g_Snd_FLAG_DO_OT;                                 // 0xa02140 (dbf.cpp)
extern int g_Snd_FLAG_PU_OT;                                 // 0xa02144
extern int g_Snd_FLAG_SV_OT;                                 // 0xa02148
extern int g_Snd_FLAG_DO_T;                                  // 0xa0214c
extern int g_Snd_FLAG_PU_T;                                  // 0xa02150
extern int g_Snd_FLAG_SV_T;                                  // 0xa02154
extern int g_Snd_FLAG_DO_P;                                  // 0xa02158
extern int g_Snd_FLAG_PU_P;                                  // 0xa0215c
extern int g_Snd_FLAG_SV_P;                                  // 0xa02160
extern int g_Snd_FLAG_VXDO_OT;                               // 0xa02164
extern int g_Snd_FLAG_VXPU_OT;                               // 0xa02168
extern int g_Snd_FLAG_VXSV_OT;                               // 0xa0216c
extern int g_Snd_FLAG_VXDO_T;                                // 0xa02170
extern int g_Snd_FLAG_VXPU_T;                                // 0xa02174
extern int g_Snd_FLAG_VXSV_T;                                // 0xa02178
extern int g_Snd_FLAG_VXDO_P;                                // 0xa0217c
extern int g_Snd_FLAG_VXPU_P;                                // 0xa02180
extern int g_Snd_FLAG_VXSV_P;                                // 0xa02184
extern int g_Snd_FLAG_WIN_OT;                                // 0xa02188
extern int g_Snd_FLAG_WIN_T;                                 // 0xa0218c
extern int g_Snd_FLAG_WIN_P;                                 // 0xa02190
extern int g_Snd_FLAG_VWIN_OT;                               // 0xa02194
extern int g_Snd_FLAG_VWIN_T;                                // 0xa02198
extern int g_Snd_FLAG_VWIN_P;                                // 0xa0219c
extern int g_Snd_PSP_THREAT_T;                               // 0xa021ac
extern int g_Snd_PSP_THREAT_OT;                              // 0xa021b0
extern int g_Snd_PSP_WIN;                                    // 0xa021b4
extern int g_Snd_PSP_LOST;                                   // 0xa021b8
extern int g_Snd_PSP_LOSTVX;                                 // 0xa021bc
extern int g_Snd_PSP_THREATVX_OT;                            // 0xa021c0


// The text with $A and $B replaced: the code of ExpandAB (0x423a30), but
// always inline. The cases 1 to 20 of MsgCanned, and one line of the case
// 47, have this code inline; the other cases call ExpandAB.
static inline char *ExpandNames(char *text, char *a, char *b)
{
    strcpy(g_ExpandBuf, text);
    if (a)
        ReplaceText(g_ExpandBuf, "$A", a);
    else
        ReplaceText(g_ExpandBuf, "$A", g_NoText);
    if (b)
        ReplaceText(g_ExpandBuf, "$B", b);
    else
        ReplaceText(g_ExpandBuf, "$B", g_NoText);
    return g_ExpandBuf;
}

extern "C" {
void MsgCanned(int from, char *msg);
int AddTimedSound(int sound, int time);                      // 0x4be220 (dbf.cpp)
void PlaySound2(int sound, VECTOR *pos);                     // 0x4be910 (dbf.cpp)
void AddDelayedSound(int sound, VECTOR *pos, int delay, int flags); // 0x4be5f0 (dbf.cpp)
void NearestBase(void);                                      // 0x489200 (player.cpp)
}

// 0x41d6d0: a canned message of the server: the kind (1..48), the indexes
// of two objects (-1: none) and a place or a number (two shorts). It shows
// the text of the kind with the names of the objects and plays the sounds
// of the flags and of the PSP bases. Each case has its own text local:
// then VC6 merges only the ends of the cases, as in retail.
// near: two things are left (wave 4).
// 1. The start: retail stores pos.x (`shl $0x10,%ecx; mov %ecx,-0x14(%ebp)`)
//    before it reads the second short; ours does the shift and the store
//    after that read. Tried: a volatile store of pos.x (changes all the
//    reads), `pos.x = ...; pos.x <<= 16;`, a store through a pointer, a
//    dead use of &pos after the store or at the end, `pos.z = 0` first or
//    after pos.y (gives a zero register).
// 2. The cases 41 and 42: retail keeps the PlayMenuSound(THREAT_T) block
//    in the case 42 and the case 41 jumps to its `jne`; ours keeps it in
//    the case 41. The cases 43 and 44 (the same source form) agree with
//    retail. Tried: `break` or `return` in each arm, the arms the other
//    way round, in one case or in the two.
// What made the other differences go (wave 4): retail has the code of
// ExpandAB inline in the cases 1 to 20 and in one line of the case 47, and
// calls it in the other cases. This is not the inline budget: VC6 inlines
// all the calls of a function or none (8 dead locals in ExpandAB: all 47
// inline; 9: none; 400 more calls in the caller change nothing). Thus the
// two forms are two functions (ExpandNames, always inline; ExpandAB, not
// inline). Each text has its own name buffers in its block (the blocks
// share the two stack slots): then VC6 merges only the tails that do not
// name a buffer, as retail. `color = obj1 == PLAYEROBJ ? -1 : 0xffafafaf`
// (a setne), a local for the result of ExpandAB before Report (the cases
// 24 and 46), and `snd = g_Snd_FLAG_DO_T;` before the second switch of the
// case 19. In the cases 1 to 3 the test for `break` and the choice of the
// colour are two `if`s (`if (obj1 == PLAYEROBJ) color = -1; else ...`):
// VC6 joins the tests and puts `color = -1` after the next jump, as retail.
void MsgCanned(int from, char *msg)
{
    char *p;
    int kind;
    int a, b;
    OBJECT *obj1;
    OBJECT *obj2;
    int color;
    int snd, vx;
    int n;
    VECTOR pos;
    char line[100];

    p = msg;
    kind = MSGREAD(p, char);
    a = MSGREAD(p, char);
    b = MSGREAD(p, char);
    pos.x = MSGREAD(p, short) << 16;
    pos.y = MSGREAD(p, short) << 16;
    MSGTRACE(p);
    obj1 = a >= 0 ? &g_Objects[a] : 0;
    obj2 = b >= 0 ? &g_Objects[b] : 0;
    pos.z = 0;
    if (!g_Multiplayer)
        return;
    switch (kind) {
    case 40:
        Report(CANNEDTEXT("STRCND44"), 0xffff0000, 0x3a2);
        break;
    case 38: {
            char *text = CANNEDTEXT("STRCND42");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name2, obj1);
            CANNEDNAME(name1, obj2);
            Report(ExpandNames(text, name2, name1), 0xff008cee, 0x3a2);
            break;
    }
    case 45: {
            char *text = CANNEDTEXT("STRCND45");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            CANNEDNAME(name2, obj2);
            Report(ExpandNames(text, name1, name2), 0xff008cee, 0x3a2);
            break;
    }
    case 39: {
            char *text = CANNEDTEXT("STRCND43");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            CANNEDNAME(name2, obj2);
            Report(ExpandNames(text, name1, name2), 0xff008cee, 0x3a2);
            break;
    }
    case 1: {
            if (obj1 != PLAYEROBJ && !g_9f21c4)
                break;
            if (obj1 == PLAYEROBJ)
                color = -1;
            else
                color = 0xffafafaf;
            char *text = CANNEDTEXT("STRCND01");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            Report(ExpandNames(text, name1, name2), color, 0x3a2);
            break;
    }
    case 2: {
            if (obj1 != PLAYEROBJ && !g_9f21c4)
                break;
            if (obj1 == PLAYEROBJ)
                color = -1;
            else
                color = 0xffafafaf;
            char *text = CANNEDTEXT("STRCND02");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            Report(ExpandNames(text, name1, name2), color, 0x3a2);
            break;
    }
    case 3: {
            if (obj1 != PLAYEROBJ && !g_9f21c4)
                break;
            if (obj1 == PLAYEROBJ)
                color = -1;
            else
                color = 0xffafafaf;
            char *text = CANNEDTEXT("STRCND03");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            Report(ExpandNames(text, name1, name2), color, 0x3a2);
            break;
    }
    case 4: {
            if (obj1 != PLAYEROBJ && obj2 != PLAYEROBJ && !g_9f21c4)
                break;
            color = obj1 == PLAYEROBJ || obj2 == PLAYEROBJ ? -1 : 0xffafafaf;
            char *text = CANNEDTEXT("STRCND04");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            CANNEDNAME(name2, obj2);
            Report(ExpandNames(text, name1, name2), color, 0x3a2);
            break;
    }
    case 5: {
            if (obj1 != PLAYEROBJ && obj2 != PLAYEROBJ && !g_9f21c4)
                break;
            color = obj1 == PLAYEROBJ || obj2 == PLAYEROBJ ? -1 : 0xffafafaf;
            char *text = CANNEDTEXT("STRCND05");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            CANNEDNAME(name2, obj2);
            Report(ExpandNames(text, name1, name2), color, 0x3a2);
            break;
    }
    case 6: {
            if (obj1 != PLAYEROBJ && obj2 != PLAYEROBJ && !g_9f21c4)
                break;
            color = obj1 == PLAYEROBJ || obj2 == PLAYEROBJ ? -1 : 0xffafafaf;
            char *text = CANNEDTEXT("STRCND06");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            CANNEDNAME(name2, obj2);
            Report(ExpandNames(text, name1, name2), color, 0x3a2);
            break;
    }
    case 7:
    case 8:
    case 9: {
            char *text = CANNEDTEXT("STRCND07");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            CANNEDNAME(name2, obj2);
            Report(ExpandNames(text, name1, name2), -1, 0x3a2);
            break;
    }
    case 10:
    case 11:
    case 12: {
            if (obj1 != PLAYEROBJ && obj2 != PLAYEROBJ && !g_9f21c4)
                break;
            color = obj1 == PLAYEROBJ || obj2 == PLAYEROBJ ? -1 : 0xffafafaf;
            char *text = CANNEDTEXT("STRCND08");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            CANNEDNAME(name2, obj2);
            Report(ExpandNames(text, name1, name2), color, 0x3a2);
            break;
    }
    case 32: {
            if (obj1 != PLAYEROBJ && obj2 != PLAYEROBJ && !g_9f21c4)
                break;
            char *text = CANNEDTEXT("STRCND36");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            CANNEDNAME(name2, obj2);
            Report(ExpandNames(text, name1, name2), 0xffffff00, 0x3a2);
            break;
    }
    case 33: {
            if (obj1 != PLAYEROBJ && obj2 != PLAYEROBJ && !g_9f21c4)
                break;
            char *text = CANNEDTEXT("STRCND37");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            CANNEDNAME(name2, obj2);
            Report(ExpandNames(text, name1, name2), 0xffffff00, 0x3a2);
            break;
    }
    case 34: {
            if (obj1 != PLAYEROBJ && obj2 != PLAYEROBJ && !g_9f21c4)
                break;
            char *text = CANNEDTEXT("STRCND38");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            CANNEDNAME(name2, obj2);
            Report(ExpandNames(text, name1, name2), 0xffffff00, 0x3a2);
            break;
    }
    case 13: {
            if (obj1 != PLAYEROBJ && obj2 != PLAYEROBJ && !g_9f21c4)
                break;
            color = obj1 == PLAYEROBJ || obj2 == PLAYEROBJ ? -1 : 0xffafafaf;
            char *text = CANNEDTEXT("STRCND09");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            CANNEDNAME(name2, obj2);
            Report(ExpandNames(text, name1, name2), color, 0x3a2);
            break;
    }
    case 14: {
            if (obj1 != PLAYEROBJ && obj2 != PLAYEROBJ && !g_9f21c4)
                break;
            color = obj1 == PLAYEROBJ || obj2 == PLAYEROBJ ? -1 : 0xffafafaf;
            char *text = CANNEDTEXT("STRCND10");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            CANNEDNAME(name2, obj2);
            Report(ExpandNames(text, name1, name2), color, 0x3a2);
            break;
    }
    case 15: {
            if (obj1 != PLAYEROBJ && obj2 != PLAYEROBJ && !g_9f21c4)
                break;
            color = obj1 == PLAYEROBJ || obj2 == PLAYEROBJ ? -1 : 0xffafafaf;
            char *text = CANNEDTEXT("STRCND11");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            CANNEDNAME(name2, obj2);
            Report(ExpandNames(text, name1, name2), color, 0x3a2);
            break;
    }
    case 16:
    case 17:
    case 18: {
            char *text = CANNEDTEXT("STRCND12");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            Report(ExpandNames(text, name1, name2), g_ReportColor, 0x3a2);
            break;
    }
    case 19:
        // A flag is captured.
        line[0] = 0;
        if (obj1->side == 2) {
            char *text = CANNEDTEXT("STRCND13");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandNames(text, name1, name2));
        } else if (obj1->side == 1) {
            char *text = CANNEDTEXT("STRCND14");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandNames(text, name1, name2));
        } else if (obj1->side == 3) {
            char *text = CANNEDTEXT("STRCND25");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandNames(text, name1, name2));
        } else if (obj1->side == 4) {
            char *text = CANNEDTEXT("STRCND26");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandNames(text, name1, name2));
        }
        if (line[0])
            Report(line, g_ReportColor, 0x3a2);
        if (obj1 == PLAYEROBJ) {
            switch (g_GameType) {
            case 7:
                snd = g_Snd_FLAG_DO_P;
                vx = g_Snd_FLAG_VXDO_P;
                break;
            case 8:
                snd = g_Snd_FLAG_WIN_P;
                vx = g_Snd_FLAG_VWIN_P;
                break;
            default:
                snd = 0;
                vx = 0;
                break;
            }
            if (snd)
                PlayMenuSound(snd);
        } else if (obj1->side == PLAYEROBJ->side) {
            // Retail bug: the sound of a capture of the own team is the
            // sound of a win, and the sound of other game types is the
            // capture sound (docs/RETAIL_BUGS.md).
            snd = g_Snd_FLAG_DO_T;
            switch (g_GameType) {
            case 7:
                snd = g_Snd_FLAG_WIN_T;
                vx = g_Snd_FLAG_VXDO_T;
                break;
            case 8:
                snd = g_Snd_FLAG_WIN_T;
                vx = g_Snd_FLAG_VWIN_T;
                break;
            default:
                vx = 0;
                break;
            }
            if (snd)
                PlaySound2(snd, &pos);
        } else {
            switch (g_GameType) {
            case 7:
                snd = g_Snd_FLAG_DO_OT;
                vx = g_Snd_FLAG_VXDO_OT;
                break;
            case 8:
                snd = g_Snd_FLAG_WIN_OT;
                vx = g_Snd_FLAG_VWIN_OT;
                break;
            default:
                snd = 0;
                vx = 0;
                break;
            }
            if (snd)
                PlaySound2(snd, &pos);
        }
        if (vx && AddTimedSound(vx, 0xe88))
            AddDelayedSound(vx, &PLAYEROBJ->pos, 0x3e, 2);
        if (obj1 == PLAYEROBJ || g_PlayerState.unknown240 == (int)obj2)
            NearestBase();
        break;
    case 20:
        // A flag is picked up.
        color = g_ReportColor;
        line[0] = 0;
        if (g_GameType == 8) {
            char *text = CANNEDTEXT("STRCND27");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandNames(text, name1, name2));
            if (obj1->side == 2)
                color = 0xffff0000;
            else if (obj1->side == 1)
                color = 0xff00afff;
            else if (obj1->side == 3)
                color = 0xffffff00;
            else if (obj1->side == 4)
                color = 0xffff027f;
        } else if (obj1->side == 2) {
            char *text = CANNEDTEXT("STRCND15");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandNames(text, name1, name2));
        } else if (obj1->side == 1) {
            char *text = CANNEDTEXT("STRCND16");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandNames(text, name1, name2));
        }
        if (line[0])
            Report(line, color, 0x3a2);
        if (obj1 == PLAYEROBJ) {
            snd = g_Snd_FLAG_PU_P;
            vx = g_GameType == 7 ? g_Snd_FLAG_VXPU_P : 0;
            if (snd)
                PlayMenuSound(snd);
        } else if (obj1->side == PLAYEROBJ->side) {
            snd = g_Snd_FLAG_PU_T;
            vx = g_GameType == 7 ? g_Snd_FLAG_VXPU_T : 0;
            if (snd)
                PlaySound2(snd, &pos);
        } else {
            snd = g_Snd_FLAG_PU_OT;
            vx = g_GameType == 7 ? g_Snd_FLAG_VXPU_OT : 0;
            if (snd)
                PlaySound2(snd, &pos);
        }
        if (vx && AddTimedSound(vx, 0xe88))
            AddDelayedSound(vx, &PLAYEROBJ->pos, 0x3e, 2);
        break;
    case 21:
        // A flag is saved.
        line[0] = 0;
        if (obj1->side == 2) {
            char *text = CANNEDTEXT("STRCND17");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
        } else if (obj1->side == 1) {
            char *text = CANNEDTEXT("STRCND18");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
        }
        if (line[0])
            Report(line, g_ReportColor, 0x3a2);
        if (obj1 == PLAYEROBJ) {
            PlayMenuSound(g_Snd_FLAG_SV_P);
            if (AddTimedSound(g_Snd_FLAG_VXSV_P, 0xe88))
                AddDelayedSound(g_Snd_FLAG_VXSV_P, &PLAYEROBJ->pos, 0x3e, 2);
        } else if (obj1->side == PLAYEROBJ->side) {
            PlaySound2(g_Snd_FLAG_SV_T, &pos);
            if (AddTimedSound(g_Snd_FLAG_VXSV_T, 0xe88))
                AddDelayedSound(g_Snd_FLAG_VXSV_T, &PLAYEROBJ->pos, 0x3e, 2);
        } else {
            PlaySound2(g_Snd_FLAG_SV_OT, &pos);
            if (AddTimedSound(g_Snd_FLAG_VXSV_OT, 0xe88))
                AddDelayedSound(g_Snd_FLAG_VXSV_OT, &PLAYEROBJ->pos, 0x3e, 2);
        }
        break;
    case 22: {
            color = obj1 == PLAYEROBJ ? -1 : 0xffafafaf;
            char *text = CANNEDTEXT("STRCND19");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
            Report(line, color, 0x3a2);
            break;
    }
    case 23: {
            color = obj1 == PLAYEROBJ ? -1 : 0xffafafaf;
            char *text = CANNEDTEXT("STRCND21");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
            Report(line, color, 0x3a2);
            break;
    }
    case 24: {
            color = obj1 == PLAYEROBJ || obj2 == PLAYEROBJ ? -1 : 0xffafafaf;
            char *text = CANNEDTEXT("STRCND22");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            CANNEDNAME(name2, obj2);
            char *t = ExpandAB(text, name1, name2);
            Report(t, color, 0x3a2);
            break;
    }
    case 25: {
            color = obj1 == PLAYEROBJ ? -1 : 0xffafafaf;
            char *text = CANNEDTEXT("STRCND28");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
            Report(line, color, 0x3a2);
            break;
    }
    case 26: {
            color = obj1 == PLAYEROBJ ? -1 : 0xffafafaf;
            char *text = CANNEDTEXT("STRCND29");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
            Report(line, color, 0x3a2);
            break;
    }
    case 48: {
            color = obj1 == PLAYEROBJ ? -1 : 0xffafafaf;
            char *text = CANNEDTEXT("STRCND48");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
            Report(line, color, 0x3a2);
            break;
    }
    case 27: {
            char *text = CANNEDTEXT("STRCND33");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
            Report(line, -1, 0x3a2);
            break;
    }
    case 28: {
            char *text = CANNEDTEXT("STRCND34");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
            Report(line, -1, 0x3a2);
            break;
    }
    case 29: {
            char *text = CANNEDTEXT("STRCND31");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
            Report(line, -1, 0x3a2);
            break;
    }
    case 30: {
            char *text = CANNEDTEXT("STRCND32");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
            Report(line, -1, 0x3a2);
            break;
    }
    case 31:
        Report(CANNEDTEXT("STRCND35"), -1, 0x3a2);
        break;
    case 35:
        Report(CANNEDTEXT("STRCND39"), -1, 0x3a2);
        break;
    case 36:
        Report(CANNEDTEXT("STRCND40"), -1, 0x3a2);
        break;
    case 37:
        Report(CANNEDTEXT("STRCND41"), -1, 0x3a2);
        break;
    case 41: {
            // The PSP bases.
            char *text = CANNEDTEXT("STRCND_PSP_BLUEWARNING");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
            Report(line, 0xff00afff, 0x3a2);
            if (PLAYEROBJ->side == 1) {
                PlayMenuSound(g_Snd_PSP_THREAT_T);
            } else {
                PlayMenuSound(g_Snd_PSP_THREAT_OT);
                if (AddTimedSound(g_Snd_PSP_THREATVX_OT, 0xe88))
                    AddDelayedSound(g_Snd_PSP_THREATVX_OT, &PLAYEROBJ->pos, 0x3e, 2);
            }
            break;
    }
    case 42: {
            char *text = CANNEDTEXT("STRCND_PSP_REDWARNING");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
            Report(line, 0xffff0000, 0x3a2);
            if (PLAYEROBJ->side == 2) {
                PlayMenuSound(g_Snd_PSP_THREAT_T);
            } else {
                PlayMenuSound(g_Snd_PSP_THREAT_OT);
                if (AddTimedSound(g_Snd_PSP_THREATVX_OT, 0xe88))
                    AddDelayedSound(g_Snd_PSP_THREATVX_OT, &PLAYEROBJ->pos, 0x3e, 2);
            }
            break;
    }
    case 43: {
            char *text = CANNEDTEXT("STRCND_PSP_BLUETAKEN");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
            Report(line, 0xff00afff, 0x3a2);
            if (PLAYEROBJ->side == 1) {
                PlayMenuSound(g_Snd_PSP_WIN);
            } else {
                PlayMenuSound(g_Snd_PSP_LOST);
                if (AddTimedSound(g_Snd_PSP_LOSTVX, 0xe88))
                    AddDelayedSound(g_Snd_PSP_LOSTVX, &PLAYEROBJ->pos, 0x3e, 2);
            }
            break;
    }
    case 44: {
            char *text = CANNEDTEXT("STRCND_PSP_REDTAKEN");
            char name1[0x200];
            char name2[0x200];
            CANNEDNAME(name1, obj1);
            strcpy(name2, NOBODY);
            sprintf(line, ExpandAB(text, name1, name2));
            Report(line, 0xffff0000, 0x3a2);
            if (PLAYEROBJ->side == 2) {
                PlayMenuSound(g_Snd_PSP_WIN);
            } else {
                PlayMenuSound(g_Snd_PSP_LOST);
                if (AddTimedSound(g_Snd_PSP_LOSTVX, 0xe88))
                    AddDelayedSound(g_Snd_PSP_LOSTVX, &PLAYEROBJ->pos, 0x3e, 2);
            }
            break;
    }
    case 46: {
        // The kills of a sniper: the number is the first short.
        char name2[0x200];

        n = pos.x >> 16;
        sprintf(name2, "%ld", n);
        if (n > 1) {
            char *text = CANNEDTEXT("STRCND_SSKBX");
            char name1[0x200];
            CANNEDNAME(name1, obj1);
            char *t = ExpandAB(text, name1, name2);
            Report(t, 0xff008cee, 0x3a2);
        } else {
            char *text = CANNEDTEXT("STRCND_SSKB1");
            char name1[0x200];
            CANNEDNAME(name1, obj1);
            char *t = ExpandAB(text, name1, name2);
            Report(t, 0xff008cee, 0x3a2);
        }
        break;
    }
    case 47: {
        char name1[0x200];

        n = pos.x >> 16;
        sprintf(name1, "%ld", n);
        if (n > 1)
            Report(ExpandNames(CANNEDTEXT("STRCND_YRSSKBX"), name1, 0), 0xff008cee, 0x3a2);
        else
            Report(ExpandAB(CANNEDTEXT("STRCND_YRSSKB1"), name1, 0), 0xff008cee, 0x3a2);
        break;
    }
    }
}

// 0x420970: the server accepts the client.
void MsgJoined(int from, char *msg)
{
    char *p = msg;

    g_ClientJoined = MSGREAD(p, int);
    if (g_ClientJoined >= 0 && g_ClientJoined) {
        char a, b, c;

        p += 0x10;
        a = MSGREAD(p, char);
        b = MSGREAD(p, char);
        c = MSGREAD(p, char);
        g_9f217c = a;
        g_7c7234 = b;
        g_7c7235 = c;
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
    int kind, sub, id, x, y, radius;
    ARTYPOS pos;
    OBJECT *obj;

    if (!g_Replay) {
        p = msg;
        kind = MSGREAD(p, char);
        sub = MSGREAD(p, char);
        id = MSGREAD(p, short);
        x = MSGREAD(p, int);
        y = MSGREAD(p, int);
        pos.z2 = MSGREAD(p, int);
        radius = MSGREAD(p, short) << 16;
        MSGTRACE(p);
        // The retail compares the sign-extended id with 0xffff: an id of
        // -1 never gives "no object" (docs/RETAIL_BUGS.md).
        if (id == 0xffff)
            obj = 0;
        else
            obj = &g_Objects[id];
        pos.x = x;
        pos.y = y;
        pos.z = pos.z2;
        pos.radius = radius;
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
        PlayMenuSound(g_SoundOk);
        ShowText(MenuText("Fire Missions", "REQUESTOK"), g_ReportColor2, 0x3a2);
    } else {
        PlayMenuSound(g_SoundDenied);
        ShowText(MenuText("Fire Missions", "REQUESTDENIED"), g_ReportColor2, 0x3a2);
    }
}

// 0x420b20
void MsgUnknown420b20(int from, unsigned char *msg)
{
    g_PlayerState.unknown238 = *msg;
}

// 0x420b40: the mission is over.
void MsgMissionOver(int from, char *msg)
{
    if (!g_Replay) {
        SetCmdMode(0);
        g_9f3710 = 1;
        g_GameState = 4;
        g_PlayerState.unknown220 = 0;
        g_PlayerState.unknown221 = 0;
        g_Unknown9f36c0 = 0;
        g_PlayerState.unknown150 = 0;
        g_PlayerState.unknown19c = 0;
    }
    g_MissionsOver++;
}

// 0x420b90: the side and the class of an object.
void MsgSide(int from, char *msg)
{
    OBJECT *obj;
    char *p;
    int id, side, c;

    if (!g_Replay) {
        p = msg;
        id = MSGREAD(p, char);
        side = MSGREAD(p, char);
        c = MSGREAD(p, char);
        MSGTRACE(p);
        obj = &g_Objects[id];
        if (obj->used) {
            obj->side = side;
            obj->wantspeed = c & 0x7f;
        }
    }
}

// 0x420be0
void MsgUnknown420be0(int from, char *msg)
{
    if (!g_Replay)
        QueueCommand(3, 0, 0, 0, 0);
}

// 0x420c00: the names of the server and of the player.
void MsgPlayerNames(int from, char *msg)
{
    char *name2;

    if (!g_Replay) {
        if (g_ClientLevel < 1)
            g_ClientLevel = 1;
        name2 = msg + strlen(msg) + 1;
        strcpy(g_7c6524, msg);
        strcpy(g_9f1f62, name2);
    }
}

// 0x420c80: an emote of a player.
void MsgEmote(int from, unsigned char *msg)
{
    char name[20];
    unsigned int emote;
    unsigned int id;
    OBJECT *obj;
    int *anims;
    void *snd;

    if (g_9f2194) {
        emote = MSGREAD(msg, unsigned char);
        id = MSGREAD(msg, unsigned char);
        MSGTRACE(msg);
        sprintf(name, "EMO%i", emote);
        obj = &g_Objects[id];
        if (obj->used) {
            anims = *(int **)(OBJF(obj, char *, 0x27c) + 0x48);
            if (anims[emote + 0x14] != anims[0]) {
                OBJF(obj, int, 0x164) = emote + 0x14;
                OBJF(obj, int, 0x160) = 0;
            }
            snd = (void *)FindSoundSet(name, g_SoundBank);
            ScriptSay(snd, obj);
        }
    }
}

// 0x420d20: the end of the game (the reason).
void MsgEnd(int from, char *msg)
{
    int reason;

    if (!g_Replay) {
        reason = *msg;
        if (reason == 1)
            QueueCommand(3, 0, 0, 0, 0);
        else if (reason == 2)
            QueueCommand(0x2e, 0, 0, 0, 0);
        else if (reason == 3)
            g_GameState = 7;
        else if (reason == 4)
            g_GameState = 9;
        else if (reason == 5)
            g_GameState = 10;
        else if (reason == 6)
            g_GameState = 11;
        else
            QueueCommand(3, 0, 0, 0, 0);
    }
}

// 0x420db0: the place of an object that is carried (0xffb, 0xffd, 0xfff:
// the flags and the boxes), its holder and its carrier.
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
    MSGTRACE(p);
    OBJECT *obj = &g_Objects[id];
    OBJDEF *def = obj->def;
    OBJECT *h;
    int moved;

    if (!def || (def->kind != 0xffb && def->kind != 0xffd && def->kind != 0xfff))
        return;
    if (!g_Replay) {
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
                    if (g_PlayerState.player && h == g_PlayerState.player && (g_GameType == 7 || g_GameType == 8))
                        NearestFlagBase();
                }
            }
            if (OBJF(obj, OBJECT *, 0x134)->holder != obj)
                TakeObject(h, obj);
        } else if (OBJF(obj, OBJECT *, 0x134))
            DropObject(OBJF(obj, OBJECT *, 0x134));
        if (moved)
            FindObjectPlane(obj);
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
        MSGTRACE(p);
        if (slot == -1) crc = WeaponCount() ^ key; else crc = WeaponDefCrc(slot) ^ key;
        q = g_Msg.data;
        *q++ = slot;
        *(int *)q = crc;
        q += sizeof(int);
        SendMsgEnd(0x20, q);
    }
}

// 0x421070
void MsgUnknown421070(int from, char *msg)
{
    char *p;
    int a;
    unsigned int b;

    if (!g_Replay) {
        p = msg;
        a = MSGREAD(p, char);
        b = MSGREAD(p, unsigned short);
        MSGTRACE(p);
        g_Msg.len = BuildAmmoCrc(g_Msg.data, 0x400, a, b);
        g_Net.Send(0x21, 1, -1, g_Msg.data, g_Msg.len);
    }
}

// 0x4210c0: a player joins a side (1) or leaves the game (2).
void MsgJoinSide(int from, char *msg)
{
    char *p = msg;
    int kind = MSGREAD(p, char);
    char *name = p;
    int side;
    char *text;

    p += strlen(p) + 1;
    side = *p;
    MSGTRACE(p);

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
    g_ServerInfo.timeLimit = MSGREAD(p, int);
    g_ServerInfo.kothTime = MSGREAD(p, int);
    g_ServerInfo.replayMode = MSGREAD(p, int);
    g_ServerInfo.gametype = MSGREAD(p, int);
    g_ServerInfo.maxLives = MSGREAD(p, int);
    g_ServerInfo.maxKills = MSGREAD(p, int);
    g_ServerInfo.timeout = MSGREAD(p, int);
    g_ServerInfo.startDelay = MSGREAD(p, int);
    g_ServerInfo.destroyBuildings = MSGREAD(p, int);
    g_ServerInfo.deathMessages = MSGREAD(p, int);
    g_ServerInfo.aircfg[0] = MSGREAD(p, char);
    g_ServerInfo.aircfg[1] = MSGREAD(p, char);
    g_ServerInfo.aircfg[2] = MSGREAD(p, char);
    g_ServerInfo.aircfg[3] = MSGREAD(p, char);
    g_ServerInfo.aircfg[4] = MSGREAD(p, char);
    g_ServerInfo.aircfg[5] = MSGREAD(p, char);
    g_ServerInfo.aircfg[6] = MSGREAD(p, char);
    g_9f217c = MSGREAD(p, char);
    g_GameType = g_ServerInfo.gametype;
}

// 0x421290: a sound by its name: 0 a sample, 1 a sound at a place.
void MsgSoundName(int from, char *msg)
{
    char *p;
    int kind;
    char *name;
    int x, y, z;
    int sound;

    if (g_9f2194) {
        p = msg;
        kind = MSGREAD(p, char);
        MSGTRACE(p);
        name = p;
        p += strlen(p) + 1;
        MSGTRACE(p);
        if (kind == 1) {
            x = MSGREAD(p, short) << 16;
            MSGTRACE(p);
            y = MSGREAD(p, short) << 16;
            MSGTRACE(p);
            z = MSGREAD(p, short) << 16;
            MSGTRACE(p);
        } else {
            x = 0;
            y = 0;
            z = 0;
        }
        sound = FindSoundSet(name, g_SoundBank);
        if (sound) {
            if (kind == 0)
                PlayMenuSound(sound);
            else if (kind == 1) {
                memset(&g_SoundObj, 0, sizeof(g_SoundObj));
                g_SoundObj.pos.x = x;
                g_SoundObj.pos.y = y;
                g_SoundObj.pos.z = z;
                PlaySound3(sound, &g_SoundObj.pos, &g_SoundObj);
            }
        }
    }
}

// 0x421360: the state of a door of an object (0 closed, 2 open).
// Retail switches with a jump table of the cases 0 to 3: the cases 1 and
// 3 have a dead use (a branch that only the back end removes).
void MsgDoor(int from, char *msg)
{
    char *p = msg;
    int id = MSGREAD(p, short);
    int state = MSGREAD(p, short);
    int part = MSGREAD(p, unsigned char);
    MSGTRACE(p);
    OBJECT *obj = &g_Objects[id];
    int i = obj->firstdoor - 1 + part;
    DOOR *door;

    if (obj && obj->def && i > -1 && part && part <= obj->def->numdoors) {
        door = &g_Doors[i];
        door->state = state;
        switch (state) {
        case 2:
            OBJF(door, int, 4) = 0x10000;
            break;
        case 0:
            OBJF(door, int, 4) = 0;
            break;
        case 1:
            MSGTRACE(door);
            break;
        case 3:
            MSGTRACE(door);
            break;
        }
        door->state = state;
    }
}

// 0x421400: sends the join request.
void SendJoinInfo(void)
{
    g_Msg.len = BuildJoin(g_Msg.data, 0x400, &g_Join);
    g_Net.Send(6, 1, -1, g_Msg.data, g_Msg.len);
}

// 0x421440: the changes of a player of the list (the flags say which
// fields follow; 0x80: the player is gone). Then asks for the next player
// if this one was asked for.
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
        MSGTRACE(p);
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
    OBJECT *obj = g_PlayerState.player;
    int argc;
    char buf[0x800];
    char *argv[0x40];

    argc = SplitArgs(text, buf, argv);
    if (argc >= 1 && SameWord(argv[0], "GOTO") && obj && argc == 4) {
        obj->pos.x = atol(argv[1]);
        obj->pos.y = atol(argv[2]);
        obj->pos.z = atol(argv[3]);
    }
}

// 0x421780: the statistics of the game (three values each).
void MsgStats(int from, char *msg)
{
    char *p;
    int n;
    STATENTRY *e;

    if (g_7c7278) {
        free(g_7c7278);
        g_7c7278 = 0;
    }
    p = msg;
    g_NumStats = 0;
    n = MSGREADU(p, short);
    if (n) {
        e = (STATENTRY *)malloc(n * sizeof(STATENTRY));
        g_7c7278 = e;
        if (e) {
            for (; n > 0; n--) {
                e->a = MSGREADU(p, int);
                e->b = MSGREADU(p, int);
                e->c = MSGREADU(p, int);
                e++;
                g_NumStats++;
            }
        }
    }
}

// 0x421810: the players of the game and their objects.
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
    MSGTRACE(p);
    if (n) {
        g_PlayerRefs = (PLAYERREF *)malloc(n * sizeof(PLAYERREF));
        if (g_PlayerRefs && g_PlayerList) {
            e = g_PlayerRefs;
            for (; n > 0; n--) {
                index = MSGREADU(p, char);
                id = MSGREADU(p, short);
                MSGTRACE(p);
                pl = GetPlayer(g_PlayerList, index);
                if (!pl)
                    pl = AddPlayer(g_PlayerList, index);
                e->obj = id != -1 ? &g_Objects[id] : 0;
                e->player = pl;
                e++;
                g_NumPlayerRefs++;
            }
        }
    }
}

// 0x4218f0: a player of the list is gone; asks for the list again.
// Retail loads g_7c7234 as a dword and masks the byte: the source read it
// through an int.
void MsgPlayerGone(int from, char *msg)
{
    int index = *msg;
    PLAYER *pl = GetPlayer(g_PlayerList, index);
    char *q;

    if (pl)
        SetPlayer13(pl, 0, 0);
    if (index != (*(int *)&g_7c7234 & 0xff)) {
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
    if (g_ClientLevel < 6)
        g_ClientLevel = 6;
    Hook468480(a, b);
}



// 0x4219b0: the objects in the message are destroyed; the client confirms
// it.
// near: the register and the order of the two int stores of the answer.
// Tried in the m7 round, without result: the other order of the two
// stores, MSGWRITE of the two values, locals for the two values, q set
// first. Wave 3: one copy of the two as a structure, the dead count n as
// the local of the first value (retail loads it into eax, which then
// gets the length 10).
void MsgKilled(int from, char *msg, int len)
{
    char *p = msg;
    char *end = msg + len;
    int first = MSGREAD(p, unsigned short);
    MSGTRACE(p);
    int n = (unsigned short *)end - (unsigned short *)p;
    OBJECT *obj;
    char *q;

    if (n > 0) {
        for (; n; n--) {
            obj = &g_Objects[MSGREADU(p, unsigned short)];
            obj->health = 0;
            if (!(obj->flags & 4)) {
                GetEvent()->kind = 0;
                if (obj->func22c)
                    obj->func22c(obj, 4, 1);
            }
        }
        *(int *)(g_Msg.data + 4) = g_ClientConnected;
        *(int *)g_Msg.data = g_ClientUnknown71f4bc;
        q = g_Msg.data + 8;
        MSGWRITE(q, short, first);
        SendMsgEnd(0x28, q);
    }
}

// 0x421a70: the game information of the server (0: none).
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
            MSGTRACE(p);
        }
        g_GameInfo = info;
    }
}

// 0x421c90: the side of an object; a player asks for the list again.
void MsgObjSide2(int from, char *msg)
{
    char *p = msg;
    int id = MSGREAD(p, short);
    OBJECT *obj = &g_Objects[id];
    char *q;

    p++;
    MSGTRACE(p);
    if (!g_Replay)
        obj->side = p[-1];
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
    char *p = (char *)msg;
    int id = MSGREAD(p, short);
    int o = MSGREAD(p, short);
    short *q;

    p++;
    MSGTRACE(p);
    if (!g_Replay)
        g_Objects[o].side = p[-1];
    q = (short *)g_Msg.data;
    *q++ = id + 1;
    SendMsgEnd(0x29, q);
}

// 0x421d90: the counter of an object (a timer that the HUD shows): the
// client keeps the one of the nearest object.
// The volatile read of time after the two calls gives retail's second load
// of time from its stack slot (without it VC6 copies the register). The
// kind is stored before the state: this gives retail's registers at the end.
void MsgCounter(int from, char *msg)
{
    char *p = msg;
    int id = MSGREAD(p, unsigned short);
    int kind = MSGREAD(p, unsigned char);
    int state = MSGREAD(p, unsigned char);
    int time = MSGREAD(p, unsigned char);
    int time2 = MSGREAD(p, unsigned char);
    MSGTRACE(p);
    OBJECT *obj = &g_Objects[id];
    int dx, dy, dz;
    int d1, d2;

    OBJF(obj, char, 0x266) = state;
    if (obj == g_CounterObj) {
        if (state != g_CounterState)
            g_CounterTime3 = time * 0x3e;
    } else if (g_CounterObj) {
        dx = abs(g_PlayerState.player->pos.x - g_CounterObj->pos.x);
        dy = abs(g_PlayerState.player->pos.y - g_CounterObj->pos.y);
        dz = abs(g_PlayerState.player->pos.z - g_CounterObj->pos.z);
        d1 = Distance(dx, dy, dz);
        dx = abs(g_PlayerState.player->pos.x - obj->pos.x);
        dy = abs(g_PlayerState.player->pos.y - obj->pos.y);
        dz = abs(g_PlayerState.player->pos.z - obj->pos.z);
        d2 = Distance(dx, dy, dz);
        if (d1 < d2 || d2 > 0x140000)
            return;
        g_CounterTime3 = *(volatile int *)&time * 0x3e;
    }
    g_CounterKind = kind;
    g_CounterState = state;
    g_CounterObj = obj;
    g_CounterTime = time * 0x3e;
    g_CounterTime2 = time2 * 0x3e;
}

// 0x421ef0: two values of a player of the list.
void Msg421ef0(int from, unsigned short *msg)
{
    char *p = (char *)msg;
    int id = MSGREAD(p, unsigned short);
    int v = MSGREAD(p, unsigned char);
    OBJECT *obj = &g_Objects[id];
    PLAYER *pl;

    MSGTRACE(p);
    pl = FindPlayerKey(g_PlayerList, (int)obj);
    if (pl)
        SetPlayer13(pl, v & 0x7f, (v >> 7) & 1);
}

// 0x421f50: a part of the statistics of the end of the game. The parts go
// into g_StatsBuf; the client asks for the next part, and reads the whole
// block when it has all of it.
void MsgGameOverStats(int from, char *msg, int len)
{
    char *p = msg;
    char *end = msg + len;
    int total = MSGREAD(p, unsigned short);
    MSGTRACE(p);
    int offset = MSGREAD(p, unsigned short);
    MSGTRACE(p);
    int n = end - p;
    short *q;
    int i, j;
    char text[0x200];
    char name[32];
    char clan[32];

    if (!offset)
        g_StatsBuf.Truncate(offset);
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
        g_GameStats.winner = MSGREAD(p, char);
        MSGTRACE(p);
        g_GameStats.bluescore = MSGREAD(p, short);
        MSGTRACE(p);
        g_GameStats.redscore = MSGREAD(p, short);
        MSGTRACE(p);
        g_GameStats.numcols = MSGREAD(p, char);
        MSGTRACE(p);
        for (i = 0; i < g_GameStats.numcols; i++) {
            g_GameStats.cols[i].kind = MSGREAD(p, char);
            MSGTRACE(p);
            g_GameStats.cols[i].flags = MSGREAD(p, char);
            MSGTRACE(p);
        }
        g_GameStats.numplayers = MSGREAD(p, char);
        MSGTRACE(p);
        for (i = 0; i < g_GameStats.numplayers; i++) {
            clan[0] = 0;
            name[0] = 0;
            g_GameStats.players[i].id = MSGREAD(p, char);
            MSGTRACE(p);
            p += ReadText(clan, p, 32);
            MSGTRACE(p);
            p += ReadText(name, p, 32);
            g_GameStats.players[i].side = MSGREAD(p, char);
            MSGTRACE(p);
            g_GameStats.players[i].unknown25 = MSGREAD(p, char);
            MSGTRACE(p);
            g_GameStats.players[i].unknown28 = MSGREAD(p, short);
            MSGTRACE(p);
            g_GameStats.players[i].unknown2c = MSGREAD(p, short);
            MSGTRACE(p);
            g_GameStats.players[i].unknown30 = MSGREAD(p, short);
            MSGTRACE(p);
            g_GameStats.players[i].unknown38 = MSGREAD(p, short);
            MSGTRACE(p);
            g_GameStats.players[i].unknown34 = MSGREAD(p, short);
            MSGTRACE(p);
            g_GameStats.players[i].unknown3c = MSGREAD(p, short);
            MSGTRACE(p);
            g_GameStats.players[i].unknown40 = MSGREAD(p, short);
            MSGTRACE(p);
            for (j = 0; j < g_GameStats.numcols; j++)
                g_GameStats.players[i].values[j] = MSGREAD(p, short);
            if (name[0])
                sprintf(text, "%s %s", name, clan);
            else
                strcpy(text, clan);
            StrCopy(g_GameStats.players[i].name, text, 16);
        }
        g_GameStats.numteams = MSGREAD(p, char);
        MSGTRACE(p);
        for (i = 0; i < g_GameStats.numteams; i++)
            for (j = 0; j < g_GameStats.numcols; j++)
                g_GameStats.teams[i][j] = MSGREAD(p, short);
    }
    g_71f1a8 = 1;
    InitScoreScroll();
    if (g_95baf4 && g_Multiplayer && !g_7c71f0) {
        g_7c71f0 = 1;
        SaveStatsFile();
    }
}

// 0x422270: the server measures the ping (the answer, or its own time).
void MsgPingTime(int from, char *msg)
{
    char *p = msg;
    int t = MSGREAD(p, int);
    char echo = MSGREAD(p, char);
    char *q;

    if (echo) {
        q = g_Msg.data;
        *(int *)q = t;
        q += sizeof(int);
        *q++ = 0;
        g_Msg.len = q - g_Msg.data;
        g_Net.Send(0x2c, 0, 0, g_Msg.data, g_Msg.len);
    } else
        g_7c723c = GetTickCount() - t;
    MSGTRACE(p);
}

// 0x4222d0: the values of the players of the list; the client answers
// with its state.
// near: retail computes end - p at each test; ours makes a counter of it
// (MSGREADU and MSGTRACE do not change it). See docs/DFBHD.md, "Not
// solved: the loops while (end - p > 0)".
// Tried in the m7 round, without result: MSGTRACE(end) at three places,
// MSGREAD in place of MSGREADU, while (end - p > 0), while (p < end).
// Tried in wave 2: (int)end - (int)p, MSGTRACE of left, of &left (left in
// memory, still a counter) and of end, the step of p in unsigned numbers
// (worse). ClientRecv (0x422a80) has the same loop. Wave 3: a dead branch
// that sets p or end from a call (still a counter), reads through inline
// functions with a `char *&` parameter (more counters).
void MsgPlayerValues(int from, char *msg, int len)
{
    char *p = msg;
    char *end = msg + len;
    int index;
    int v;
    int left;
    PLAYER *pl;

    left = end - p;
    while (left > 0) {
        index = MSGREADU(p, char);
        v = MSGREADU(p, unsigned short);
        MSGTRACE(p);
        pl = GetPlayer(g_PlayerList, index);
        if (pl && pl->used)
            SetPlayer24(pl, v);
        left = end - p;
    }
    g_Msg.len = BuildStateMsg((int *)g_Msg.data, 0x400);
    g_Net.Send(0x3f, 1, 0, g_Msg.data, g_Msg.len);
}

// 0x422360
void Msg422360(int from, int a, int b)
{
    g_Score.Read((char *)a, b);
}

extern "C" {
void SetNames(char *dst, char *names);                       // 0x4da470 (menus.cpp)
int GetCammo(char id, char attr);                            // 0x418f20 (chardefs.cpp)
int FindObjDef(int id);                                      // 0x466cc0
void SetModelFns(void *model);                               // 0x414840 (animmap.c)
void ClearWeapons(WEAPON *slots, OBJECT *owner);             // 0x4c9030
void LoadWeaponSlots(WEAPON *slots, OBJECT *owner, WPNSLOT *list); // 0x4c9160
void SlotsAmmo(WEAPON *slots, int *ammo, int a);             // 0x4c94b0
int SetAmmo(int n, int cls, OBJECT *obj);                    // 0x4cd7e0
int SetWeaponAmmo(WEAPON *w, OBJECT *obj, int n);            // 0x4cd390
void ReloadWeapons(int *unused, WEAPON *slots, OBJECT *obj); // 0x4cd120
void SelectWeaponId(int a);                                  // 0x489570
void SelectWeapon(WEAPON *w);                                // 0x487270
}
// g_96c774: a field of g_PlayerState (player.h)
extern char g_DefLoadout[6][0x258];                          // 0x643700 (menus.cpp)
extern char g_9f2f11[0x258];                                 // 0x9f2f11 (not defined yet)
extern unsigned char g_9f2150;                               // 0x9f2150 (links.cpp; here an int)
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8

extern "C" void MsgLoadout(int from, char *msg);

// near: 4 bytes over; the address of the inner loop of the variants
// and the first read (the registers).
// 0x422380: the loadout of the player (message 87): the character, the
// selected weapon, two more weapons, three weapons with their rounds.
// The weapons and their variants go into the list of slots and into the
// default loadout; then the player gets the model of the character and
// the weapons.
void MsgLoadout(int from, char *msg)
{
    int weapon = 0;
    int len = 0;
    int chr;
    int sel;
    int w1;
    int w2;
    int count;
    int ammo[3];
    int rounds[3];
    char *p;
    int i;
    int j;
    int n;
    int k;
    WEAPONDEF *def;
    WPNSLOT *slot;
    WPNSLOT *slots = (WPNSLOT *)g_96c774;
    OBJDEF *odef;
    WEAPON *w;
    int idx;

    p = msg;
    chr = MSGREAD(p, char);
    sel = MSGREAD(p, char);
    w1 = MSGREAD(p, char);
    w2 = MSGREAD(p, char);
    for (i = 0; i < 3; i++)
        ammo[i] = MSGREAD(p, char);
    for (i = 0; i < 3; i++)
        rounds[i] = MSGREAD(p, char);
    MSGTRACE(p);
    memset(g_96c774, 0, 0x960);
    memset(g_DefLoadout[0], 0, 0x258);
    strcpy(slots[0].name, "WPN_KNIFE");
    slots[0].used = 1;
    n = 1;
    for (i = 0; i < 6; i++) {
        switch (i) {
        case 0:
            weapon = sel;
            break;
        case 1:
            weapon = w1;
            break;
        case 2:
            weapon = w2;
            break;
        case 3:
            weapon = ammo[0];
            break;
        case 4:
            weapon = ammo[1];
            break;
        case 5:
            weapon = ammo[2];
            break;
        }
        if (weapon > 0) {
            def = WeaponDef(weapon);
            if (def) {
                strncpy(slots[n].name, def->name, 0x20);
                slots[n].used = 1;
                count = *(int *)((char *)def + 0x290);
                n++;
                if (count) {
                    count++;
                    slot = &slots[n];
                    for (j = 1; j < count; j++) {
                        def = WeaponDef(weapon + j);
                        if (def) {
                            strncpy(slot->name, def->name, 0x20);
                            slot->used = 1;
                            n++;
                            slot++;
                        }
                    }
                }
            }
        }
    }
    if (chr == 6 || chr == 10) {
        memset(slots[n].name, 0, 0x20);
        strcpy(slots[n].name, "WPN_MEDPACK");
        slots[n].used = 1;
        n++;
    }
    for (i = 0; i < n; i++) {
        if (slots[i].used) {
            k = strlen(slots[i].name) + 1;
            memcpy(g_DefLoadout[0] + len, slots[i].name, k);
            len += k;
        }
    }
    SetNames(g_96c774, g_DefLoadout[0]);
    if (!g_Replay)
        memcpy(g_9f2f11, g_DefLoadout[0], 0x258);
    if (!g_PlayerState.player)
        return;
    OBJF(g_PlayerState.player, int, 0x244) = chr;
    if (!g_Replay)
        *(int *)&g_9f2150 = chr;
    idx = FindObjDef(GetCammo(OBJF(g_PlayerState.player, unsigned char, 0x244), 10));
    odef = OBJDEFAT(idx);
    g_PlayerState.player->def = odef;
    g_PlayerState.player->used = idx;
    g_PlayerState.player->model = odef->model;
    g_PlayerState.player->unknown2c = DEFFIELD(odef, 0xc0);
    OBJF(g_PlayerState.player, int, 0x30) = DEFFIELD(odef, 0xc4);
    SetModelFns(odef->model);
    SetModelFns((void *)DEFFIELD(odef, 0xc8));
    ClearWeapons(g_PlayerState.weapons, g_PlayerState.player);
    LoadWeaponSlots(g_PlayerState.weapons, g_PlayerState.player, slots);
    SlotsAmmo(g_PlayerState.weapons, g_PlayerState.ammo, OBJF(g_PlayerState.player, int, 0x244));
    for (i = 0; i < 3; i++) {
        if (ammo[i] > 0) {
            def = WeaponDef(ammo[i]);
            if (def) {
                SetAmmo(rounds[i], def->ammoclass, g_PlayerState.player);
                w = g_PlayerState.weapons;
                for (k = 0; k < 250; k++, w++)
                    if (w->def == def)
                        SetWeaponAmmo(w, g_PlayerState.player, rounds[i]);
            }
        }
    }
    memset(g_PlayerState.slotammo, 0, sizeof(g_PlayerState.slotammo));
    ReloadWeapons(g_PlayerState.slotammo, g_PlayerState.weapons, g_PlayerState.player);
    def = WeaponDef(sel);
    if (def)
        g_PlayerState.unknown14c = def->slot * 25 + def->index;
    SelectWeaponId(g_PlayerState.unknown14c);
    SelectWeapon(OBJF(g_PlayerState.player, WEAPON *, 0xdc));
}

// 0x4227c0: the objects in the message are removed, with their players.
// near: retail computes end - p at each test; ours makes a counter of it
// (MSGREADU and MSGTRACE do not change it). See docs/DFBHD.md, "Not
// solved: the loops while (end - p > 0)"; wave 2 also tried an unsigned
// char p or end, and len - (p - msg).
void MsgRemoveObjects(int from, char *msg, int len)
{
    char *p;
    char *end;
    int id;
    PLAYER *pl;

    if (!g_Replay) {
        p = msg;
        end = msg + len;
        if (end - p > 0) do {
            id = MSGREADU(p, short);
            FreeObject(&g_Objects[id]);
            pl = FindPlayerId(g_PlayerList, id);
            if (pl && pl->used)
                RemovePlayer(pl);
        } while (end - p > 0);
    }
}

// 0x422830: a part of a file of the server; the client asks for the next
// part.
void MsgFilePart(int from, char *msg, int len)
{
    char *p = msg;
    char *end = msg + len;
    int total;
    int offset;
    int n;
    int *q;
    int id;

    id = MSGREAD(p, int);
    total = MSGREAD(p, int);
    offset = MSGREAD(p, int);
    MSGTRACE(p);
    n = end - p;
    g_7c7270 = id;
    if (!offset)
        g_FileBuf.Truncate(offset);
    if (n > 0) {
        g_FileBuf.Seek(0, offset);
        g_FileBuf.Write(p, n);
    }
    offset += n;
    if (offset < total) {
        q = (int *)g_Msg.data;
        *q++ = g_7c7270;
        *q++ = offset;
        SendMsgEnd(0x33, q);
        return;
    }
    g_Unknown71e4bc = 1;
}

// 0x4228e0
void Msg4228e0(int from, int *msg)
{
    int v = *msg;

    g_7c7250 = v;
    g_7c7254 = v;
}

// 0x422900: a part of the description of the session; the client asks
// for the next part.
void MsgSessionPart(int from, char *msg, int len)
{
    char *p = msg;
    char *end = msg + len;
    int total;
    int offset;
    int n;
    int *q;
    int id;

    id = MSGREAD(p, int);
    total = MSGREAD(p, int);
    offset = MSGREAD(p, int);
    MSGTRACE(p);
    n = end - p;
    g_7c7274 = id;
    if (!offset)
        g_Session.Reset();
    if (n > 0)
        memcpy((char *)&g_Session + offset, p, n);
    offset += n;
    if (offset < total) {
        q = (int *)g_Msg.data;
        *q++ = g_7c7274;
        *q++ = offset;
        SendMsgEnd(0x39, q);
        return;
    }
    g_Unknown71e4c0 = 1;
    StrCopy(g_SessionName, g_Session.name, 0x20);
    StrCopy(g_9f1f62, g_Session.unknown50, 0x20);
    StrCopy(g_Unknown9f1fe8, g_Session.unknown70, 0x20);
}

// 0x4229e0
void Msg4229e0(int from, short *msg)
{
    char *p = (char *)msg;
    g_7c7244 = MSGREAD(p, short);
    g_7c7246 = MSGREAD(p, short);
    MSGTRACE(p);
    g_7c7248 = 0;
    __asm nop;
}

// 0x422a10: the server measures the time of the client.
void MsgTimeRequest(int from, char *msg)
{
    char *p = msg;
    int a = MSGREAD(p, int);
    int b = MSGREAD(p, int);
    int c = MSGREAD(p, int);

    MSGTRACE(p);
    g_Msg.len = BuildTimeMsg(g_Msg.data, 0x400, a, b, g_ClientPolls, c);
    g_Net.Send(0x3c, 1, -1, g_Msg.data, g_Msg.len);
    g_7c7248 = 0;
    g_7f2c28 = GetTickCount();
}

// 0x422a80: the filter of the messages from the server. A message starts
// with its sequence number and the number that the server acknowledges;
// sequence 0 lists the numbers that the server has lost. A message that
// comes too early is kept in g_ClientFiles. 1: the message is handled.
// near: registers. Retail keeps end in a stack slot (frame 0x14, three
// slots that no code uses), loads it into edi before the loop of the lost
// packets and computes end - p in each iteration; our loop counts end - p
// down in a register. MSGREADU and MSGTRACE give retail's reads of seq and
// ack. Tried: MSGTRACE(&end) (end in memory, but reloaded), MSGTRACE(end)
// in the loop, the loop in an inline function, block locals, an unused
// array.
int ClientRecv(char *msg, int len, unsigned int flags)
{
    char *p;
    char *end;
    unsigned long t;
    unsigned int seq;
    int ack;
    int found;
    unsigned int v;

    if (!msg || len < 8)
        return 0;
    end = msg + len;
    t = GetTickCount();
    if (flags & 0x10)
        g_GameEvents += len;
    p = msg;
    seq = MSGREADU(p, unsigned int);
    ack = MSGREADU(p, int);
    MSGTRACE(p);
    if (!seq && !(flags & 2)) {
        if (GetTickCount() >= g_71f2a4) {
            g_71f290 |= 1;
            g_71f294 = 0x9b;
        }
        found = 0;
        while (end - p > 0) {
            v = MSGREADU(p, unsigned int);
            if (!v)
                v = g_71f4f0 + 1;
            if (v == g_71f4f0 + 1)
                found = 1;
            ResendPacket(v);
        }
        if (found)
            g_71f4f0++;
        return 0;
    }
    if (!(flags & 2) && (flags & 0x10)) {
        if (seq <= g_71f4f4)
            return 0;
        if (seq > g_71f4f4 + 1) {
            if (GetTickCount() >= g_71f2a4) {
                g_71f290 |= 2;
                g_71f294 = 0x9b;
            }
            if (!FindFile(&g_ClientFiles, seq))
                AddFile(&g_ClientFiles, seq, msg, len);
            g_71f3cc = 1;
            if (seq > g_71f4f8) {
                NetDispatch(&g_Net, g_7c72a4, g_7c72a8, Nothing, 0, p, end - p, flags | 0x100);
                g_71f4f8 = seq;
            }
            return 0;
        }
    }
    g_71f4fc = t + 10000;
    g_Net.Ack(ack);
    if (!(flags & 2))
        CountReceived(&g_7c6500, len);
    g_ClientTime1 = t;
    g_ClientTime2 = t;
    g_71f4f4 = seq;
    if (seq > g_71f4f8)
        g_71f4f8 = seq;
    else
        flags |= 0x200;
    NetDispatch(&g_Net, g_7c72a4, g_7c72a8, Nothing, 0, p, end - p, flags);
    return 1;
}

// 0x422ca0: copies n bytes of the message (if dst is not 0); returns n.
int ReadBytes(void *dst, char *src, int n)
{
    char *p = src;

    if (dst)
        memcpy(dst, p, n);
    p += n;
    MSGTRACE(p);
    return p - src;
}

// 0x422cd0: the join request.
int BuildJoin(char *buf, int size, JOININFO *join)
{
    char *p = buf;
    char *end = buf + size;

    PutInt(p, end, join->unknown00);
    PutInt(p, end, join->unknown04);
    PutInt(p, end, join->unknown08);
    PutInt(p, end, join->unknown0c);
    PutInt(p, end, join->unknown10);
    PutInt(p, end, join->version);
    PutInt(p, end, join->unknown18);
    PutInt(p, end, join->unknown1c);
    PutInt(p, end, join->unknown20);
    PutInt(p, end, join->unknown24);
    PutText(p, end, join->name);
    PutInt(p, end, 0xb0);
    PutInt(p, end, OBJF(g_Pilot, int, 0x3548));
    PutText(p, end, join->player);
    return p - buf;
}

// 0x422e00: a text and three values.
int BuildText3(char *buf, int size, char *s, int a, int b, int c)
{
    char *end = buf + size;
    char *p = buf;

    PutText(p, end, s);
    PutInt(p, end, a);
    PutInt(p, end, b);
    PutInt(p, end, c);
    return p - buf;
}

// 0x422e70: the state of an object that is alive (0x485cc0 writes it).
// near: retail loads len into ecx and copies it to eax (MSGTRACE(end) gives
// the end - p of retail). Tried: len <= end - p, two ifs, p = p + len,
// MSGTRACE(p) after the copy, the copy through the return of memcpy, a local
// n = len (before the test and in the block), p + len <= end. Unknown4240c0
// inlines this function: a larger source (two ifs, MSGTRACE(p)) stops that.
int BuildObjState(char *buf, int size, OBJECT *obj, int a)
{
    char *p;
    char *end;
    int len;
    char tmp[0x400];

    if (!obj)
        return 0;
    if (!obj->health)
        return 0;
    if (obj->flags & 4)
        return 0;
    p = buf;
    end = buf + size;
    MSGTRACE(end);
    if (WriteObjState(obj, tmp, 0x400, a, &len) >= 0 && end - p >= len) {
        memcpy(p, tmp, len);
        p += len;
    }
    return p - buf;
}

// 0x422f00: a hit of a shot of obj at the place pl (the target, if any),
// with the place relative to obj.
int BuildHit(char *buf, int size, OBJECT *obj, char a, short b, PLACE *pl, OBJECT *target,
             int c, int d, int e, char f, char g)
{
    char *p = buf;
    char *end = buf + size;

    PutInt(p, end, g_7c7250);
    PutShort(p, end, (unsigned int)((char *)obj - (char *)g_Objects) / sizeof(OBJECT));
    PutChar(p, end, a);
    PutShort(p, end, b);
    PutInt(p, end, e);
    PutInt(p, end, pl->pos.x);
    PutInt(p, end, pl->pos.y);
    PutInt(p, end, pl->pos.z);
    PutInt(p, end, (unsigned int)pl->angle.x >> 16);
    PutInt(p, end, (unsigned int)pl->angle.y >> 16);
    if (target)
        PutShort(p, end, (unsigned int)((char *)target - (char *)g_Objects) / sizeof(OBJECT));
    else
        PutShort(p, end, -1);
    PutShort(p, end, c);
    PutChar(p, end, (char)d);
    PutChar(p, end, f);
    PutChar(p, end, g);
    if (obj) {
        PutShort(p, end, (short)pl->pos.x - (short)obj->pos.x);
        PutShort(p, end, (short)pl->pos.y - (short)obj->pos.y);
        PutShort(p, end, (short)pl->pos.z - (short)obj->pos.z);
        PutShort(p, end, (short)pl->angle.x - (short)obj->angle.x);
        PutShort(p, end, (short)pl->angle.y - (short)obj->angle.y);
    } else {
        PutShort(p, end, 0);
        PutShort(p, end, 0);
        PutShort(p, end, 0);
        PutShort(p, end, 0);
        PutShort(p, end, 0);
    }
    return p - buf;
}

// 0x4230d0: a char and a text.
int BuildCharText(char *buf, int size, char c, char *s)
{
    char *p = buf;
    char *end = buf + size;

    PutChar(p, end, c);
    PutText(p, end, s);
    return p - buf;
}

// 0x423130: the index of an object.
int BuildObjId(int *buf, int size, OBJECT *obj)
{
    char *p = (char *)buf;
    char *end = p + size;

    PutInt(p, end, (unsigned int)((char *)obj - (char *)g_Objects) / sizeof(OBJECT));
    return p - (char *)buf;
}

// 0x423170
int BuildShort(short *buf, int size, short v)
{
    char *p = (char *)buf;
    char *end = p + size;

    PutShort(p, end, v);
    return p - (char *)buf;
}

// 0x423190: a shot of an object (0x2f bytes). The key of the shot is new
// for each shot of a weapon that has one (obj+0x10c is not -1).
// Retail bug: without one, the key is not set and the message gets the
// value that the stack has (docs/RETAIL_BUGS.md).
int BuildShot(char *buf, int size, OBJECT *obj, short a, short b, int v0, int v1,
              int v2, int v3, int v4, int v5, int d, int e, int f, int g, int h, char i)
{
    char *p;
    char *end;
    int weapon;
    int key;
    int multi;

    if (v0 < 0)
        v0 = 0;
    if (v2 < 0)
        v2 = 0;
    if (v4 < 0)
        v4 = 0;
    if (v1 < 0)
        v1 = 0;
    if (v3 < 0)
        v3 = 0;
    if (v5 < 0)
        v5 = 0;
    weapon = OBJF(obj, int, 0x10c);
    if (weapon != -1) {
        OBJF(obj, int, 0x110) = RandomB();
        while (!OBJF(obj, int, 0x110))
            OBJF(obj, int, 0x110) = RandomB();
        key = OBJF(obj, int, 0x110);
    }
    multi = g_Multiplayer ? 0x2b98 : 0x9150;
    p = buf;
    end = buf + size;
    PutShort(p, end, a);
    PutShort(p, end, b);
    PutShort(p, end, v0);
    PutShort(p, end, v1);
    PutShort(p, end, v2);
    PutShort(p, end, v3);
    PutShort(p, end, v4);
    PutShort(p, end, v5);
    PutInt(p, end, (unsigned int)((char *)obj - (char *)g_Objects) / sizeof(OBJECT));
    PutInt(p, end, weapon);
    PutInt(p, end, key);
    PutInt(p, end, d);
    PutInt(p, end, e);
    PutInt(p, end, f);
    PutChar(p, end, g >> 24);
    PutChar(p, end, h >> 24);
    PutChar(p, end, i);
    PutInt(p, end, multi);
    return p - buf;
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
    int i;

    if (++p < end)
        p[-1] = id;
    for (i = 0; text[i]; i++) {
        if (++p < end)
            p[-1] = ((text[i] >> 4) | (text[i] << 4)) ^ 0xea;
    }
    if (++p < end)
        p[-1] = 0;
    return p - buf;
}

// 0x4233d0: the CRC of an ammunition definition (without its pointers),
// xor the key of the server.
// near: the order of the loads of the three fields.
int BuildAmmoCrc(char *buf, int size, int slot, unsigned int key)
{
    char *p;
    char *end;
    unsigned int crc;
    int a, b, c;

    if (slot < 0 || slot >= g_NumAmmoDefs)
        crc = 0;
    else {
        a = g_AmmoDefs[slot].unknown50;
        b = g_AmmoDefs[slot].unknown5c;
        c = (int)g_AmmoDefs[slot].effects;
        g_AmmoDefs[slot].unknown50 = 0;
        g_AmmoDefs[slot].unknown5c = 0;
        g_AmmoDefs[slot].effects = 0;
        crc = Crc32(&g_AmmoDefs[slot], sizeof(AMMODEF));
        g_AmmoDefs[slot].unknown50 = a;
        g_AmmoDefs[slot].unknown5c = b;
        g_AmmoDefs[slot].effects = (AMMOEFFECT *)c;
        crc ^= key;
    }
    p = buf;
    end = buf + size;
    PutChar(p, end, slot);
    PutInt(p, end, crc);
    PutInt(p, end, key);
    return p - buf;
}

// 0x4234a0: a text.
int BuildText(char *buf, int size, char *s)
{
    char *end = buf + size;
    char *p = buf;

    MSGTRACE(end);
    PutText(p, end, s);
    return p - buf;
}

// 0x4234f0: a short and the name and the place of an object.
int BuildObjName(char *buf, int size, short v, OBJECT *obj)
{
    char *p = buf;
    char *end = buf + size;

    PutShort(p, end, v);
    PutText(p, end, &OBJF(obj, char, 0xc8));
    PutInt(p, end, obj->pos.x);
    PutInt(p, end, obj->pos.y);
    PutInt(p, end, obj->pos.z);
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

// 0x4235b0: the objects of flag 1 near the player, the nearest first: one
// byte of each (the entries of g_NearList, sorted by the distance).
// near: 2 places. Retail's frame is 0x10 (two slots that no code uses;
// ours 8). Retail has the call of Clear after the last return (`jne` to
// it, and a `jmp` back to the loop); ours has it in line also with the
// `goto clear`, and with if/else. The count in a local, the distances in
// locals and the label for `return 0` give the other code of retail.
int BuildNearList(char *buf, int size)
{
    char *end = buf + size;
    char *p = buf;
    int i;
    int num;
    OBJECT *obj;
    int dx, dy, dz, d;
    SORTENTRY *e;
    int n;

    if (g_Replay || !g_PlayerState.player)
        return p - buf;
    num = g_NumObjects;
    if (g_NearList) {
        if (g_NearList->max < num)
            FreeSortList(&g_NearList);
    }
    if (g_NearList)
        goto clear;
    g_NearList = NewSortList(num);
    if (!g_NearList)
        goto fail;
fill:
    for (i = 0, obj = g_Objects; i <= g_NumObjects; i++, obj++) {
        if (obj->def && (obj->flags & 1) && obj != g_PlayerState.player) {
            dx = abs(obj->pos.x - g_PlayerState.player->pos.x);
            dy = abs(obj->pos.y - g_PlayerState.player->pos.y);
            dz = abs(obj->pos.z - g_PlayerState.player->pos.z);
            d = Distance(dx, dy, dz);
            g_NearList->Add(d, (int)obj, i, 0);
        }
    }
    g_NearList->Sort();
    for (e = g_NearList->entries, n = g_NearList->count; n > 0; n--, e++)
        PutChar(p, end, e->b);
    return p - buf;
clear:
    g_NearList->Clear();
    goto fill;
fail:
    return 0;
}

// 0x423710
int BuildUnknown423710(int *buf, int size)
{
    char *p = (char *)buf;
    char *end = p + size;

    PutInt(p, end, g_7c7250);
    return p - (char *)buf;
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

// 0x423760: the answer to the time request, padded with random bytes to
// n bytes (at most 0x200). Retail calls rand() also for a byte that does
// not fit.
int BuildTimeMsg(char *buf, int size, int a, int b, int c, int n)
{
    char *p = buf;
    char *end = buf + size;
    int i;

    MSGTRACE(end);
    if (n < 0)
        n = 0;
    else if (n > 0x200)
        n = 0x200;
    PutInt(p, end, a);
    PutInt(p, end, b);
    PutInt(p, end, c);
    for (i = p - buf; i < n; i++) {
        if (++p >= end)
            rand();
        else
            p[-1] = rand() >> 3;
    }
    return p - buf;
}

// 0x4237e0: a note replaces the note of the same id, or takes a free
// entry.
void AddNote(NOTE *note)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (!g_Notes[i].used || g_Notes[i].id == note->id) {
            g_Notes[i] = *note;
            return;
        }
    }
}

// 0x423830: sends a shot.
void SendShot(OBJECT *obj, short a, short b, int v0, int v1, int v2, int v3, int v4,
              int v5, int d, int e, int f, int g, int h, char i)
{
    g_Msg.len = BuildShot(g_Msg.data, 0x400, obj, a, b, v0, v1, v2, v3, v4, v5, d, e, f, g, h, i);
    g_Net.Send(0x18, 1, -1, g_Msg.data, g_Msg.len);
}

// 0x4238a0
void NetSend(int type, int a, int to, void *data, int len)
{
    g_Net.Send(type, a, to, data, len);
}

// 0x4238d0: replaces each key in the text (the case is not compared) with
// value; returns the number of keys. Retail bug: the move of the end of the
// text copies one byte after its end (docs/RETAIL_BUGS.md).
// near: the loops (retail moves pointers with an offset: it keeps key in
// edx, k in edi and p - key in the slot of text, calls toupper for the
// character of p first, and has grow at -8 and count at -4). Tried: an
// index for the compare loop (worse), the operands of != the other way
// round (no change).
int ReplaceText(char *text, char *key, char *value)
{
    int grow = strlen(value) - strlen(key);
    int count = 0;
    char *p = text;
    char *k;
    char *s;
    char *d;
    int n;

    while (*p) {
        for (k = key; p[k - key]; k++)
            if (toupper(p[k - key]) != toupper(*k))
                break;
        if (!*k) {
            count++;
            n = strlen(p) - strlen(key) + 1;
            if (grow && n) {
                if (grow > 0) {
                    s = p + strlen(p) + 1;
                    for (d = s + grow; n >= 0; n--)
                        *d-- = *s--;
                } else {
                    d = p + strlen(value);
                    for (s = p + strlen(key); n >= 0; n--)
                        *d++ = *s++;
                }
            }
            for (s = value, d = p; *s; )
                *d++ = *s++;
            p += strlen(value);
        } else
            p++;
    }
    return count;
}

// 0x423a30: the text with $A and $B replaced (0: an empty text), in a
// buffer of the client.
#pragma auto_inline(off)
char *ExpandAB(char *text, char *a, char *b)
{
    strcpy(g_ExpandBuf, text);
    if (a)
        ReplaceText(g_ExpandBuf, "$A", a);
    else
        ReplaceText(g_ExpandBuf, "$A", g_NoText);
    if (b)
        ReplaceText(g_ExpandBuf, "$B", b);
    else
        ReplaceText(g_ExpandBuf, "$B", g_NoText);
    return g_ExpandBuf;
}
#pragma auto_inline(on)

// 0x423ab0: an object is destroyed (the event kind, the argument of its
// function).
void KillObject(int id, int kind, int arg)
{
    OBJECT *obj = &g_Objects[id];

    obj->health = 0;
    if (!(obj->flags & 4)) {
        GetEvent()->kind = kind;
        if (obj->func22c)
            obj->func22c(obj, 4, arg);
    }
}

// 0x423b00: the index (0..39) of the ammunition bar of the player's
// weapon: from its clips and rounds, or from g_96c76c.
// near: the blocks are retail's (the division in each arm, `return 39`),
// but retail loads index into eax at the entry and keeps w in ecx; ours
// keeps w in eax and loads index where it returns it. Tried: index for
// the first result too, a local copy of index (esi is used), the clamps
// as assignments with one `return index` (worse). Wave 6: retail has one
// exit (pop, ret) for all returns of index and makes the two results of
// the divisions in eax. Tried: a result local set from index at the top
// (index is loaded at the entry, but the copy uses edx and scoped goes to
// esi), goto to one return, the tests of w nested or joined.
int AmmoBar(int scoped, int index)
{
    WEAPON *w = OBJF(g_PlayerState.player, WEAPON *, 0xdc);
    int d;
    int v;

    if (scoped) {
        if (!w)
            return index;
        if (w->def->flags & 1) {
            if (w->clips != -1)
                return 0;
            d = (g_96c76c + 0xc0000) / 0x190000;
            if (d < 0)
                return 0;
            if (d > 39)
                return 39;
            return d;
        }
    }
    if (w && (w->def->flags & 8)) {
        if (w->clips >= 0 && w->def->clipsize) {
            index = (w->clips * w->def->clipsize << 16) / 0x190000;
        } else {
            d = w->def->clipsize * OBJF(w->def, int, 0x30) << 16;
            v = g_96c76c;
            if (v < 0x320000)
                v = 0x320000;
            if (v > d)
                v = d;
            index = (v + 0xc0000) / 0x190000;
        }
        if (index < 0)
            return 0;
        if (index > 39)
            return 39;
    }
    return index;
}

// 0x423bf0: a shot of obj from the place pl: in a replay it is fired here;
// in a game the client sends it to the server (with the ammunition bar of
// the player, +0x80 in the third person view).
int ClientShot(PLACE *pl, OBJECT *obj, OBJECT *target, int flags, int weapon, char c, int d)
{
    unsigned char b = 0;
    WEAPONDEF *def = 0;
    OBJECT *objs;
    int e;
    int bar;
    int third;
    PLAYERAMMO *ammo;
    int id;
    int i;
    PLACE place;
    SHOTINFO shot;
    SHOTREQ req;

    if (g_PlayerState.player == obj) {
        third = IsThirdPerson();
        b = AmmoBar(third, 0xc);
    } else
        third = 0;
    bar = b + (third ? 0x80 : 0);
    e = g_Seed;
    if (g_Replay) {
        ammo = FindPlayer(obj);
        if (g_Multiplayer && g_9f2194 && obj == g_PlayerState.player && ammo) {
            if (!ServerPlayerReady(ammo, g_7c7250))
                return 0;
            OBJF(ammo, char, 0xade0a) = 0;
        }
        memset(&shot, 0, sizeof(shot));
        shot.flags = flags;
        shot.weapon = weapon;
        shot.ammo = ammo;
        shot.obj = obj;
        shot.place = *pl;
        shot.place2 = *pl;
        shot.unknown44 = 0;
        shot.unknown48 = g_RoundId;
        shot.bar = bar;
        shot.unknown4c = 0;
        shot.unknown04 = 0;
        shot.c = c;
        shot.d = d;
        ServerFiredRound(&shot);
        return 0;
    }
    objs = GetRounds();
    if (flags & 1)
        id = weapon;
    else if (flags & 2) {
        WeaponItem(weapon);
        def = WeaponDef(weapon);
        id = def->item;
    } else
        return 0;
    place = *pl;
    memset(&req, 0, sizeof(req));
    req.pl = pl;
    req.id = id;
    req.def = def;
    req.obj = obj;
    req.bar = bar;
    req.c = c;
    req.unknown18 = 0;
    req.unknown1c = 0;
    req.unknown20 = 0;
    req.unknown24 = 0;
    req.d = d;
    i = FireShot(&req);
    g_Msg.len = BuildHit(g_Msg.data, 0x400, obj, flags, weapon, &place, target,
                         OBJF(&objs[i], int, 0x48), OBJF(obj, short, 0xf4), e, bar, c);
    if (g_Msg.len > 0)
        g_Net.Send(3, 1, 0x10, g_Msg.data, g_Msg.len);
    return 0;
}

// 0x423e40: sends the state of an object (0xff: its type has flag 0x20).
int SendObjFlag(OBJECT *obj, char v)
{
    OBJBYTE m;

    m.id = (unsigned int)((char *)obj - (char *)g_Objects) / sizeof(OBJECT);
    if (obj->def->flags & 0x20)
        m.v = -1;
    else
        m.v = v;
    g_Net.Send(0x25, 1, -1, &m, 3);
    return 0;
}

// 0x423e90: the server sets the state of an object (of the player through
// ReloadWeapon).
void MsgObjFlag(int from, char *msg)
{
    OBJBYTE m;
    OBJECT *obj;

    GetBytes(&m, msg, 3);
    obj = &g_Objects[m.id];
    if (obj == g_PlayerState.player)
        ReloadWeapon(obj, m.v);
    else
        OBJF(obj, char, 0x215) = 0x50;
}

// 0x423f00
void Send13(short v)
{
    short *p = (short *)g_Msg.data;

    *p++ = v;
    g_Msg.len = (char *)p - g_Msg.data;
    g_Net.Send(0x13, 0, 0, g_Msg.data, g_Msg.len);
}

// 0x423f30: marks (on) or unmarks a player, and tells the server.
void SendMark(int index, int on)
{
    char *q;
    int v;

    if (index >= 1 && index < 64) {
        v = (on != 0) + 1;
        q = g_Msg.data;
        *q++ = index;
        *q++ = v;
        SendMsgEnd(0x14, q);
        *(unsigned char *)&g_ClientMarks[index] ^= v;
    }
}

// 0x423f90: reads the messages of the server, then the kept messages that
// are next in sequence; asks the server again for the lost ones (after
// 10 s). Returns the number of handled messages.
// (Named Unknown423f90 because client.cpp and gameloop.cpp call it so.)
// near: registers in the second loop (retail reads f->data into eax, ours
// into edx). Tried: the loop as while and with the call at its end, len
// from f->len, n += ... ? 1 : 0.
int Unknown423f90(void)
{
    int n = 0;
    FILEENTRY *f;
    unsigned int flags;
    int len;
    unsigned long t;
    char buf[0x2000];

    g_71f3cc = 0;
    while (NetRecv(buf, 0x2000, &len, 0, &flags) >= 0)
        if (ClientRecv(buf, len, flags | 0x10))
            n++;
    for (f = FindFile(&g_ClientFiles, g_71f4f4 + 1); f; f = FindFile(&g_ClientFiles, g_71f4f4 + 1)) {
        if (ClientRecv((char *)f->data, f->len, 0x24))
            n++;
        FreeFile(&f);
    }
    if (g_71f3cc) {
        if ((f = (FILEENTRY *)g_71f3c0) != 0)
            SendAcks(1);
    } else {
        t = GetTickCount();
        if (!g_Replay && t > g_71f4fc) {
            SendAcks(2);
            g_71f4fc = t + 10000;
        }
    }
    return n;
}

// 0x4240c0: the work of the client in each frame: the keep-alive, the
// messages of the server, the timers of the players and of the counter,
// and (every g_7c7246 frames) the state of the player, the check of the
// clock of the computer, the ping.
// (Named Unknown4240c0 because gameloop.cpp calls it so.)
// near: only the inline BuildObjState is different (the register of len,
// as in BuildObjState). The clock check: the nop and the separate time()
// local (now) give retail's code.
void Unknown4240c0(void)
{
    int i;
    PLAYERREF *r;
    PLAYER *pl;
    int *q;
    char *c;
    unsigned long t;

    if (g_7c7250 && ++g_7c7250 - g_7c7254 > 0x7440) {
        q = (int *)g_Msg.data;
        *q++ = g_7c7250;
        SendMsgEnd(0x34, q);
        g_7c7254 = g_7c7250;
    }
    g_7c72ac++;
    if (g_9f2194) {
        g_PlayerState.unknown220 = g_PlayerState.unknown221;
        if (!g_PlayerState.player || g_PlayerState.player->health <= 0 || g_9f3710 || (g_872360 & 0x1e) || g_CamMode == 1)
            g_PlayerState.unknown220 = 0;
    }
    ((CNetIcon *)&g_NetTimer)->Update();
    g_Ping++;
    if (Unknown423f90() > 0)
        g_Ping = 0;
    if (!g_Unknown7c72bc)
        Unknown487650();
    if (++g_7c7200 > 0x3e) {
        MarkCounts(g_7c6500);
        ClearCounts(g_7c6500);
        for (i = 0, r = g_PlayerRefs; i < g_NumPlayerRefs; i++, r++) {
            pl = r->player;
            if (pl && pl->used && pl->key && pl->unknown13 > 0)
                pl->unknown13--;
        }
        g_7c7200 = 0;
    }
    if (g_CounterTime3 < g_CounterTime)
        g_CounterTime3++;
    else if (g_CounterTime == g_CounterTime2) {
        g_CounterObj = 0;
        g_CounterTime3 = 0;
        g_CounterTime = 0;
        g_CounterTime2 = 0;
    }
    if (g_7c7248 > 0 && --g_7c7248)
        return;
    g_7c7248 = g_7c7246;
    if (g_Multiplayer && !g_Replay && !g_ClientUnknown6239e0 && !g_9f3710 && !g_GameState4) {
        g_Msg.len = BuildNearList(g_Msg.data, 0x400);
        g_Net.Send(0x35, 0, 0, g_Msg.data, g_Msg.len);
        g_Msg.len = BuildObjState(g_Msg.data, 0x400, g_PlayerState.player, 10);
        if (g_Msg.len > 0)
            g_Net.Send(0xa, 4, 0, g_Msg.data, g_Msg.len);
        if (!g_ClientUnknown6239e0)
            __asm nop;              // a breakpoint of the debug build
        if (!g_7c7264) {
            g_7c7268 = GetTickCount();
            g_7c7264 = GetTickCount();
            g_7c726c = time(0);
        } else {
            unsigned long t1, t2;
            unsigned int dt;
            int now;
            unsigned long dtick;
            int tm;

            t1 = GetTickCount();
            t2 = GetTickCount();
            now = time(0);
            dtick = t2 - g_7c7264;
            dt = now - g_7c726c;
            tm = time(0);
            if (dtick > 10000) {
                if (dt < 9) {
                    QueueCommand(3, 0, 0, 0, 0);
                    g_GameState = 6;
                }
                g_7c7268 = t1;
                g_7c7264 = t2;
                g_7c726c = tm;
            }
        }
    }
    if (g_Multiplayer && !g_Replay && !g_ClientUnknown6239e0 && !g_9f3710) {
        t = GetTickCount();
        if ((g_7c7240 -= g_7c7246) <= 0) {
            c = g_Msg.data;
            *(int *)c = t;
            c += sizeof(int);
            g_7c7240 = 0x3e;
            *c++ = 1;
            g_Msg.len = c - g_Msg.data;
            g_Net.Send(0x2c, 0, 0, g_Msg.data, g_Msg.len);
        }
    }
    ClientNetFrame();
}
