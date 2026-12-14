// server.h -- the game server (serverlog.cpp, server.cpp and the files
// after them): the record of a player on the server, the state of the
// server. Owner: package P6.

#ifndef SERVER_H
#define SERVER_H

#include "dfint.h"
#include <time.h>
#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include "object.h"
#include "netmsg.h"
#include "weapon.h"

// A message buffer (as client.h's).
struct MSGBUF {
    char data[0x400];
    int len;                                    // +0x400
};

// Reads a value of type T from the message p and moves p past it.
#define MSGREAD(p, T) (*(T *)(((p) += sizeof(T)) - sizeof(T)))
#ifndef MSGREADU
// The same read with the address as an unsigned number (client.h).
#define MSGREADU(p, T) (*(T *)((unsigned)((p) += sizeof(T)) - sizeof(T)))
#endif
#ifndef MSGTRACE
// A trace of the read pointer p after a read: a call in a branch that only
// the optimizer removes (the local flag is 0; the front end does not remove
// it). VC6 removes the branch only after its copy propagation and its dead
// store pass, thus it keeps each increment of p before a trace as one
// instruction: it does not fold it into the address of the next read, and
// it keeps the last increment also when nothing uses p after it (MsgEmote
// 0x420c80, MsgWaypoint 0x41c5f0). `if (0)` and a const flag do not do
// this: the front end removes them. MsgReadTrace is not defined and no code
// calls it.
void MsgReadTrace(const void *p);
#define MSGTRACE(p) { int msgtrace = 0; if (msgtrace) MsgReadTrace(p); }
#endif

extern "C" void StrCopy(char *dst, char *src, int size);    // 0x446ed0
extern "C" void StrCat(char *dst, char *src, int size);     // 0x446f10

// Reads a value of type T from the message p and moves p past it (an
// inline function: the reads of retail).
template <class T> inline T Get(char *&p, T *)
{
    T v = *(T *)p;
    p += sizeof(T);
    return v;
}
#define GET(p, T) Get(p, (T *)0)

// Writes the int v at p if it fits before end; moves p past it.
inline void PutInt(char *&p, char *end, int v)
{
    p += sizeof(int);
    if (p < end)
        ((int *)p)[-1] = v;
}

// Writes the short v at p if it fits before end; moves p past it.
inline void PutShort(char *&p, char *end, short v)
{
    p += sizeof(short);
    if (p < end)
        ((short *)p)[-1] = v;
}

// Writes the char c at p if it fits before end; moves p past it.
inline void PutChar(char *&p, char *end, char c)
{
    if (++p < end)
        p[-1] = c;
}

// Writes the text s (an empty text if s is 0) at p, as much of it as fits
// before end; moves p past it.
inline void PutText(char *&p, char *end, char *s)
{
    int n = end - p;

    if (n > 0) {
        if (s)
            StrCopy(p, s, n);
        else
            *p = 0;
        p += strlen(p) + 1;
    }
}

// The state of the server and the time in each state (0x4c bytes,
// g_ServerStatus at 0x9e4748).
struct SVRSTATUS {
    int state;                                  // +0x00
    int start;                                  // +0x04
    int time;                                   // +0x08, of the last change
    int times[4];                               // +0x0c, in the states 1..4
    int count4;                                 // +0x1c
    int count1;                                 // +0x20, from 4 to 1
    char text[0x20];                            // +0x24
    int unknown44;                              // +0x44, the most players (MAXPLAYERS)
    int unknown48;                              // +0x48, the most players at one time (MOSTPLAYERS)

    SVRSTATUS()
    {
        memset(this, 0, sizeof(*this));
        Reset();
    }
    ~SVRSTATUS()
    {
        Reset();
    }
    void Reset(void)
    {
        state = 0;
        start = GetTickCount();
        time = 0;
        times[0] = 0;
        times[1] = 0;
        times[2] = 0;
        times[3] = 0;
        count4 = 0;
        count1 = 0;
        text[0] = 0;
        unknown44 = 0;
        unknown48 = 0;
#ifdef DFSRC_NOASM
        ;
#else
        __asm nop;                              // the breakpoint of a debug build
#endif
    }
    void SetState(int s);
};

// Three counts of the server (g_ServerCounts 0x9e06a8, serverlog.cpp).
struct SVRCOUNTS {
    int a, b, c;
    SVRCOUNTS()
    {
        a = 0;
        b = 0;
        c = 0;
    }
};

extern SVRCOUNTS g_ServerCounts;                             // 0x9e06a8 (serverlog.cpp)

// A team of the server (0xe8 bytes; 70 at g_Teams 0x9e06b8).
struct SVRTEAM {
    char name[0x20];                            // +0x00
    int values[(0xdc - 0x20) / 4];              // +0x20, the statistics of the team
    int points;                                 // +0xdc, the sum of the points of its players
    int count;                                  // +0xe0, the players in the game
    int unknowne4;                              // +0xe4, the frames with players
};

// A punt of the punt log (0x5c bytes; 256 at g_Punts 0x9e4bb8).
struct PUNT {
    char reason;                                // +0x00, 0: not used
    time_t time;                                // +0x04
    char name[0x10];                            // +0x08
    unsigned int ip;                            // +0x18
    unsigned int crc;                           // +0x1c, of the player
    unsigned int servercrc;                     // +0x20
    char file[0x10];                            // +0x24
    char mission[0x5c - 0x34];                  // +0x34
};

// A place of a player (0x10 bytes).
struct SPAWNPT {
    int x, y, z;
    int n;
};

// A record of the network statistics of a player (0x10 bytes).
struct NETREC {
    int time;                                   // +0x00
    int a;                                      // +0x04
    int b;                                      // +0x08
    int c;                                      // +0x0c
};

// The network statistics of a player (0x40 bytes, SVRPLAYER+0xaee40):
// the counts since start and their rates in each second.
struct NETSTATS {
    unsigned int start;                         // +0x00, GetTickCount
    unsigned int elapsed;                       // +0x04
    int count8;                                 // +0x08
    int countc;                                 // +0x0c
    int count10;                                // +0x10
    int count;                                  // +0x14
    int min;                                    // +0x18
    int max;                                    // +0x1c
    int rate8;                                  // +0x20
    int ratec;                                  // +0x24
    int rate10;                                 // +0x28
    int rate;                                   // +0x2c
    int mid;                                    // +0x30, (min + max) / 2
    NETREC *recs;                               // +0x34
    int maxrecs;                                // +0x38
    int nrecs;                                  // +0x3c

    void Reset(void)
    {
        memset(this, 0, sizeof(*this));
        recs = 0;
        maxrecs = 0;
        nrecs = 0;
        start = GetTickCount();
    }
    void Free(void)
    {
        if (recs) {
            free(recs);
            recs = 0;
        }
        maxrecs = 0;
        nrecs = 0;
    }
    void Update(void);                          // 0x49feb0
    void Add(int time, int a, int b, int c);    // 0x49ff50
};

// The state of the game that the server sends to the players (message
// 0x11, built by BuildUpdate).
struct UPDATEMSG {
    int flags;                                  // +0x000, the low byte is sent
    int count;                                  // +0x004, of items (at most 64)
    struct {
        int a;                                  // a char
        int b, c, d;                            // shorts
    } items[64];                                // +0x008
    int count2;                                 // +0x408, items2 has count2 + 1
    struct {
        int x, y;                               // shorts
        int a, b;                               // chars
    } items2[5];                                // +0x40c, by team (1..4)
};

// The record of a player on the server (0xaf33c bytes). The fields are
// written from the list of their offsets below; the gaps between them are
// "unknown" arrays (keep the list and the struct the same).
/* @fields SVRPLAYER
0x04 SVRPLAYER *prev
0x08 SVRPLAYER *next
0x0c int id
0x10 int netid                  // the id of the network library
0x18 OBJECT *obj                // the soldier of the player
0x00 struct SERVER *server          // the server of the player
0x1c char name[0x10]
0x2c char pcid[0x10]               // the PUBPCID of the join
0x88 int idle                      // cleared by each packet
0x94 int joincheck                 // of the PUBPCID: 1 bad, 2 banned
0x4d char nick[0x20]
0x70 int unknown70
0x74 int unknown74
0x78 int unknown78
0x80 int unknown80
0xb4 int unknownb4
0x90 unsigned char team
0xa0 int unknowna0
0xa4 int unknowna4
0xe0 WEAPON weapons[10][25]         // by slot and place
0x5ea0 char wpnames[60][0x28]       // +0: used, +1: the name of a weapon
0x6800 int ammo[30]
0x6878 int slotammo[10]
0x68a0 int charid                   // the class of the soldier
0x68a4 int charcrc
0x68c4 char used
0x68c5 char bot
0x68d0 unsigned char unknown68d0
0x68d8 unsigned int statetime   // GetTickCount of the last change of state
0x68dc unsigned int playtime    // in the states 3..7
0x68e0 unsigned int time8       // in the state 8
0x68e4 unsigned int time9       // in the state 9
0x68e8 int state
0x68f2 short unknown68f2
0x68fa short seq
0x68fc unsigned char masks[0x33]
0x692f unsigned char textlen
0x6930 char text[0x33]
0x6964 CNetClient net
0xad9b4 int netconn                 // the connection of the network library
0xad9bc char unknownad9bc
0xad9bd char unknownad9bd
0xad9c0 int unknownad9c0
0xad9fc int unknownad9fc
0xada10 unsigned char flags
0xad9f8 int unknownad9f8
0xada14 VECTOR spawn               // the place of the respawn
0xada30 int unknownada30
0xada44 int unknownada44
0xada7c int unknownada7c[4]
0xadb20 int unknownadb20
0xadb40 short score
0xadb48 char files[0x28]           // a CFileList (netmsg.h)
0xadb70 char unknownadb70[0x20]
0xadde0 int *unknownadde0
0xaddf0 unsigned int unknownaddf0
0xaddf4 unsigned int unknownaddf4
0xaddfc int unknownaddfc
0xade00 int unknownade00
0xaddf8 int unknownaddf8
0xade04 int unknownade04
0xade08 char unknownade08
0xade09 char unknownade09
0xade0a char unknownade0a
0xade0b char unknownade0b
0xaee34 int unknownaee34
0x68cc int unknown68cc
0x68ee short unknown68ee
0x68f0 short unknown68f0
0x68f4 short unknown68f4
0xadb24 int unknownadb24
0xadb28 int unknownadb28
0xad9c4 int cid                    // the CID of the player (the log of the cheats)
0xad9c8 int chid                   // its CHID
0xada38 int checkkey               // a random key of the check (message 0x2c)
0xada3c int weaponkey              // a random key of the weapon
0xada58 unsigned int pingfirst     // GetTickCount of the first ping
0xada5c unsigned int pingsent      // of the ping that waits for its answer (0: none)
0xada70 int pingid                 // the number of the last ping
0xadb2c int points
0xaee2c unsigned short frames       // the frames of the last update
0xaee2e unsigned short movetime    // the places of the speed check
0xadde4 int unknownadde4
0xadde8 int unknownadde8
0xaddec int unknownaddec
0xaee38 int unknownaee38
0xaee40 NETSTATS stats             // the network statistics
0xaee88 SPAWNPT spawnrec[64]         // the places of the player
0xaf288 int spawnnext                // the next record (64: the first)
0xaf28c int unknownaf28c
0xaf290 int unknownaf290
0xaf294 int unknownaf294
0xaf298 int unknownaf298
0xaf29c int unknownaf29c
0xaf2a0 int unknownaf2a0
0xaf2a4 char unknownaf2a4
0xaf2a5 char unknownaf2a5
0xaf2a8 int unknownaf2a8
0xaf2bc SVRSTATUS status            // the time in each state
0xaf2b4 int crctime                 // of the last CRC check
0xaf308 unsigned int unknownaf308
0xaf30c int acks                   // the acknowledgements sent
0xad9f4 int unknownad9f4
0xada60 int unknownada60
0xada64 int unknownada64
0xada68 int unknownada68
0xada6c int unknownada6c
0xada74 int unknownada74
0xade14 int unknownade14
0xade1c int unknownade1c
0xade20 char unknownade20[0x800]
0xae620 char unknownae620[0x800]
0xaee20 int unknownaee20
0xaf2ac int unknownaf2ac
0xaf2b0 int unknownaf2b0
0xaf2b8 int unknownaf2b8
0xaee24 int unknownaee24
0xaee28 int unknownaee28
0x68c9 char unknown68c9
0xad9cc char unknownad9cc[0x20]
0xada8c int unknownada8c
0xada90 int unknownada90
0xada94 int unknownada94
0xada98 int unknownada98
0xadaa8 int unknownadaa8
0xadaac int unknownadaac
0xadab0 int unknownadab0
0xadab4 int unknownadab4
0xadab8 int unknownadab8
0xadabc int unknownadabc
0xadac0 int unknownadac0
0xadac4 int unknownadac4
0xadaf4 int unknownadaf4
0xadaf8 int unknownadaf8
0xad9b8 int unknownad9b8
0x8c int unknown8c
0x3c char joinname[0x11]
0x84 int unknown84
0xb0 int unknownb0
0xada40 int unknownada40
0xada04 int unknownada04
0xada34 int unknownada34
*/
// @struct SVRPLAYER 0xaf33c
struct SVRPLAYER {
    struct SERVER *server;                      // +0x0, the server of the player
    SVRPLAYER *prev;                            // +0x4
    SVRPLAYER *next;                            // +0x8
    int id;                                     // +0xc
    int netid;                                  // +0x10, the id of the network library
    char unknown14[0x18 - 0x14];
    OBJECT *obj;                                // +0x18, the soldier of the player
    char name[0x10];                            // +0x1c
    char pcid[0x10];                            // +0x2c, the PUBPCID of the join
    char joinname[0x11];                        // +0x3c, the name of the join (ServerJoinPlayer)
    char nick[0x20];                            // +0x4d
    char unknown6d[0x70 - 0x6d];
    int unknown70;                              // +0x70
    int unknown74;                              // +0x74
    int unknown78;                              // +0x78, a medic request (its count)
    int unknown7c;                              // +0x7c
    int unknown80;                              // +0x80
    int unknown84;                              // +0x84, the free player with the largest is taken
    int idle;                                   // +0x88, cleared by each packet
    int unknown8c;                              // +0x8c, the frames in the game (ServerUpdatePlayers)
    unsigned char team;                         // +0x90
    char unknown91[0x94 - 0x91];
    int joincheck;                              // +0x94, of the PUBPCID: 1 bad, 2 banned
    char unknown98;                             // +0x98, a text of the join waits
    char unknown99[0x9c - 0x99];
    int group;                                  // +0x9c, the group of its soldier
    int unknowna0;                              // +0xa0
    int unknowna4;                              // +0xa4
    char unknowna8[0xb0 - 0xa8];
    int unknownb0;                              // +0xb0, the result of the join: 1 bad team, 2 other mod
    int unknownb4;                              // +0xb4
    char pcc[8];                                // +0xb8, the CRC of the player's files (a text)
    char pv[0x20];                              // +0xc0, the version of the player (a text)
    WEAPON weapons[10][25];                     // +0xe0, by slot and place
    char wpnames[60][0x28];                     // +0x5ea0, +0: used, +1: the name of a weapon
    int ammo[30];                               // +0x6800
    int slotammo[10];                           // +0x6878
    int charid;                                 // +0x68a0, the class of the soldier
    int charcrc;                                // +0x68a4
    char unknown68a8[0x68c4 - 0x68a8];
    char used;                                  // +0x68c4
    char bot;                                   // +0x68c5
    char unknown68c6;                           // +0x68c6
    char turn;                                  // +0x68c7, the next player in turn (SetPriorities)
    char unknown68c8;                           // +0x68c8
    char unknown68c9;                           // +0x68c9
    char unknown68ca[0x68cc - 0x68ca];
    int unknown68cc;                            // +0x68cc
    unsigned char unknown68d0;                  // +0x68d0
    char unknown68d1[0x68d4 - 0x68d1];
    int flagtime;                               // +0x68d4, the frames with a flag

    unsigned int statetime;                     // +0x68d8, GetTickCount of the last change of state
    unsigned int playtime;                      // +0x68dc, in the states 3..7
    unsigned int time8;                         // +0x68e0, in the state 8
    unsigned int time9;                         // +0x68e4, in the state 9
    int state;                                  // +0x68e8
    char unknown68ec[0x68ee - 0x68ec];
    short unknown68ee;                          // +0x68ee
    short unknown68f0;                          // +0x68f0
    short unknown68f2;                          // +0x68f2
    short unknown68f4;                          // +0x68f4
    char unknown68f6[0x68fa - 0x68f6];
    short seq;                                  // +0x68fa
    unsigned char masks[0x33];                  // +0x68fc
    unsigned char textlen;                      // +0x692f
    char text[0x33];                            // +0x6930
    char unknown6963[0x6964 - 0x6963];
    CNetClient net;                             // +0x6964
    int netconn;                                // +0xad9b4, the connection of the network library
    int unknownad9b8;                           // +0xad9b8
    char unknownad9bc;                          // +0xad9bc
    char unknownad9bd;                          // +0xad9bd
    char unknownad9be[0xad9c0 - 0xad9be];
    int unknownad9c0;                           // +0xad9c0
    int cid;                                    // +0xad9c4, the CID of the player (the log of the cheats)
    int chid;                                   // +0xad9c8, its CHID
    char unknownad9cc[0x20];                    // +0xad9cc
    char unknownad9ec[0xad9f4 - 0xad9ec];
    int unknownad9f4;                           // +0xad9f4
    int unknownad9f8;                           // +0xad9f8
    int unknownad9fc;                           // +0xad9fc
    int jumped;                                 // +0xada00, set by the jump check of ServerCheckMoves
    int unknownada04;                           // +0xada04, the frames to the next icons (ServerUpdatePlayers)
    int unknownada08;                           // +0xada08, the start of the icons in turn (ServerSendIcons)
    int unknownada0c;                           // +0xada0c, the next vehicle of the icons (ServerSendIcons)
    unsigned char flags;                        // +0xada10
    char unknownada11[0xada14 - 0xada11];
    VECTOR spawn;                               // +0xada14, the place of the respawn
    char unknownada20[0xada2c - 0xada20];
    int spawntime;                              // +0xada2c, the clock of the last place (ServerCheckMoves)
    int unknownada30;                           // +0xada30
    int unknownada34;                           // +0xada34, a count down of 0x7c frames
    int checkkey;                               // +0xada38, a random key of the check (message 0x2c)
    int weaponkey;                              // +0xada3c, a random key of the weapon
    int unknownada40;                           // +0xada40, how the soldier died (ServerRemoveObject)
    int unknownada44;                           // +0xada44
    int fastcount;                              // +0xada48, the frames that were too fast
    int z0;                                     // +0xada4c, the height of the start
    int z1;                                     // +0xada50
    int unknownada54;                           // +0xada54
    unsigned int pingfirst;                     // +0xada58, GetTickCount of the first ping
    unsigned int pingsent;                      // +0xada5c, of the ping that waits for its answer (0: none)
    int unknownada60;                           // +0xada60
    int unknownada64;                           // +0xada64
    int unknownada68;                           // +0xada68
    int unknownada6c;                           // +0xada6c
    int pingid;                                 // +0xada70, the number of the last ping
    int unknownada74;                           // +0xada74
    int unknownada78;                           // +0xada78
    int unknownada7c[4];                        // +0xada7c
    int unknownada8c;                           // +0xada8c
    int unknownada90;                           // +0xada90
    int unknownada94;                           // +0xada94
    int unknownada98;                           // +0xada98
    char unknownada9c[0xadaa8 - 0xada9c];
    int unknownadaa8;                           // +0xadaa8
    int unknownadaac;                           // +0xadaac
    int unknownadab0;                           // +0xadab0
    int unknownadab4;                           // +0xadab4
    int unknownadab8;                           // +0xadab8
    int unknownadabc;                           // +0xadabc
    int unknownadac0;                           // +0xadac0
    int unknownadac4;                           // +0xadac4
    char unknownadac8[0xadaf4 - 0xadac8];
    int unknownadaf4;                           // +0xadaf4
    int unknownadaf8;                           // +0xadaf8
    char unknownadafc[0xadb20 - 0xadafc];
    int unknownadb20;                           // +0xadb20
    int unknownadb24;                           // +0xadb24
    int unknownadb28;                           // +0xadb28
    int points;                                 // +0xadb2c
    int unknownadb30;                           // +0xadb30
    int unknownadb34;                           // +0xadb34, the score of the last update (ServerSendUpdate)
    int priority;                               // +0xadb38, of the soldier to the player (SetPriorities)
    char unknownadb3c[0xadb40 - 0xadb3c];
    union {
        unsigned int ping;                      // +0xadb40, the time of the last ping
        short score;                            // +0xadb40
    };
    short lowpings;                             // +0xadb44, pings under g_MinPing in a row
    short highpings;                            // +0xadb46, pings over g_MaxPing in a row
    char files[0x28];                           // +0xadb48, a CFileList (netmsg.h)
    char unknownadb70[0x20];                    // +0xadb70
    char unknownadb90[0xaddc8 - 0xadb90];
    int unknownaddc8;                           // +0xaddc8
    char unknownaddcc[0xaddd4 - 0xaddcc];
    int unknownaddd4;                           // +0xaddd4
    char unknownaddd8[0xadde0 - 0xaddd8];
    int *unknownadde0;                          // +0xadde0
    DFINT unknownadde4;                           // +0xadde4
    DFINT unknownadde8;                           // +0xadde8
    int unknownaddec;                           // +0xaddec
    unsigned int unknownaddf0;                  // +0xaddf0
    unsigned int unknownaddf4;                  // +0xaddf4
    int unknownaddf8;                           // +0xaddf8
    int unknownaddfc;                           // +0xaddfc
    int unknownade00;                           // +0xade00
    int unknownade04;                           // +0xade04
    char unknownade08;                          // +0xade08
    char unknownade09;                          // +0xade09
    char unknownade0a;                          // +0xade0a
    char unknownade0b;                          // +0xade0b
    int unknownade0c;                           // +0xade0c
    char unknownade10[0xade14 - 0xade10];
    int unknownade14;                           // +0xade14
    char unknownade18[0xade1c - 0xade18];
    int unknownade1c;                           // +0xade1c
    char unknownade20[0x800];                   // +0xade20
    char unknownae620[0x800];                   // +0xae620
    int unknownaee20;                           // +0xaee20
    int unknownaee24;                           // +0xaee24
    int unknownaee28;                           // +0xaee28
    unsigned short frames;                      // +0xaee2c, the frames of the last update
    unsigned short movetime;                    // +0xaee2e, the places of the speed check
    short unknownaee30;                         // +0xaee30
    char unknownaee32;                          // +0xaee32
    char unknownaee33;
    int unknownaee34;                           // +0xaee34
    int unknownaee38;                           // +0xaee38
    int unknownaee3c;                           // +0xaee3c, 2 with g_9f2194, else 1
    NETSTATS stats;                             // +0xaee40, the network statistics
    char unknownaee80[0xaee84 - 0xaee80];
    char unknownaee84;                          // +0xaee84
    char unknownaee85[0xaee88 - 0xaee85];
    SPAWNPT spawnrec[64];                       // +0xaee88, the places of the player
    int spawnnext;                              // +0xaf288, the next record (64: the first)
    int unknownaf28c;                           // +0xaf28c
    int unknownaf290;                           // +0xaf290
    int unknownaf294;                           // +0xaf294
    int unknownaf298;                           // +0xaf298
    int unknownaf29c;                           // +0xaf29c
    int unknownaf2a0;                           // +0xaf2a0
    char unknownaf2a4;                          // +0xaf2a4
    char unknownaf2a5;                          // +0xaf2a5
    char unknownaf2a6[0xaf2a8 - 0xaf2a6];
    int unknownaf2a8;                           // +0xaf2a8
    int unknownaf2ac;                           // +0xaf2ac
    int unknownaf2b0;                           // +0xaf2b0
    int crctime;                                // +0xaf2b4, of the last CRC check
    int unknownaf2b8;                           // +0xaf2b8
    SVRSTATUS status;                           // +0xaf2bc, the time in each state
    unsigned int unknownaf308;                  // +0xaf308
    int acks;                                   // +0xaf30c, the acknowledgements sent
    unsigned int pings[10];                     // +0xaf310, the last pings
    unsigned int pingindex;                     // +0xaf338 (pings[10] is this field)
// @end
};

// The players of the server (g_Server, 0x9ed600).
struct SVRLIST {
    SVRPLAYER *head;
    SVRPLAYER *tail;
    int count;
};

struct SERVER {
    int count;                                  // +0x00
    SVRPLAYER *players;                         // +0x04
    SVRLIST used;                               // +0x08
    SVRLIST free;                               // +0x14
};

// A soldier of a unit (0x14 bytes).
struct UNITNODE {
    struct UNIT *unit;                          // +0x00
    UNITNODE *prev;                             // +0x04
    UNITNODE *next;                             // +0x08
    int id;                                     // +0x0c
    OBJECT *obj;                                // +0x10
};

// The list of the units.
struct UNITLIST {
    struct UNIT *head;
    struct UNIT *tail;
    int count;
};

// A unit of the players.
struct UNIT {
    UNITLIST *list;                             // +0x00
    UNIT *prev;                                 // +0x04
    UNIT *next;                                 // +0x08
    int id;                                     // +0x0c
    char name[0x20];                            // +0x10
    char kind;                                  // +0x30
    char unknown31[0x34 - 0x31];
    UNITNODE *head;                             // +0x34
    UNITNODE *tail;                             // +0x38
    int count;                                  // +0x3c
};


// A lock (0x4467e0, its destructor 0x446850).
#include "databuf.h"
// The data buffer of 0x4467e0..0x446c00 (databuf.cpp).
typedef CDataBuf CLock;

// An array of pointers that grows (control.cpp's CPtrArray).
class CPtrArray {
public:
    void **Add(void *p);                        // 0x4317e0
    void Init(int g);                           // 0x431680
    int grow;                                   // +0x00
    int max;                                    // +0x04
    void **data;                                // +0x08
    int count;                                  // +0x0c

    CPtrArray();                                // 0x431640
    ~CPtrArray();                               // 0x4316c0
    int Get(int i, void **out);                 // 0x431850
};

// The filters of a message that the server sends to its players
// (ServerSend, g_SendFlags).
#define SEND_PLAYER     0x0001  // only to g_SendPlayer
#define SEND_NOTPLAYER  0x0002  // not to g_SendPlayer
#define SEND_STATE89    0x0004  // only to the players in the states 8, 9
#define SEND_NOTBOT     0x0008  // not to the bots
#define SEND_TEAM       0x0010  // only to the team g_SendTeam
#define SEND_NOTMASK    0x0020  // not to the players with the mask bit
#define SEND_BOT        0x0040  // only to the bots
#define SEND_CLASS      0x0080  // only to the soldiers of a class with attribute 8
#define SEND_KEY        0x0100  // only to the players of the key g_SendKey

extern SERVER *g_Server;                                     // 0x9ed600
extern int g_SendFlags;                                      // 0x9e4798
extern SVRPLAYER *g_SendPlayer;                              // 0x9e479c
extern int g_SendTeam;                                       // 0x9e47a0
extern int g_SendMaskIndex;                                  // 0x9e47a4
extern int g_SendMask;                                       // 0x9e47a8
extern DFINT g_SendKey;                                        // 0x9e47ac
extern MSGBUF g_ServerMsg;                                   // 0x9e47b0

// A text buffer that texts are added to.
struct TEXTBUF {
    char *start;                                // +0x00
    int size;                                   // +0x04
    char *end;                                  // +0x08
    char *cur;                                  // +0x0c
};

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
    unsigned int Get(unsigned int i)
    {
        if (i >= count)
            return 0;
        return keys[i];
    }
    void Add(unsigned int key)
    {
        keys[index] = key;
        if (count < 6)
            count++;
    }
};

extern SVRKEYS g_ServerKeys;                                 // 0x9eaa10 (server.cpp)

// The player i of the server, or 0 (as ServerGetPlayer 0x4b15e0, an
// inline copy).
static inline SVRPLAYER *PlayerAt(int i)
{
    if (i < 0)
        return 0;
    if (i >= g_Server->count)
        return 0;
    return &g_Server->players[i];
}

// An artillery strike (0x10 bytes; 16 at 0x9ddcc8, server.cpp).
struct STRIKE {
    OBJECT *obj;                                // +0x00, of the player
    int x;                                      // +0x04
    int z;                                      // +0x08
    int time;                                   // +0x0c, > 0: in use
};

// A record of an event that the server keeps for its players (0x2c
// bytes; 256 at 0x9dae20; BuildRecord sends 0x29 bytes of it).
struct EVENTREC {
    int time;                                   // +0x00
    int obj;                                    // +0x04, the number + 1 of its object (0: none)
    VECTOR pos;                                 // +0x08
    int yaw;                                    // +0x14
    int pitch;                                  // +0x18
    int weapon;                                 // +0x1c, the id of the weapon
    int seed;                                   // +0x20, the random seed
    short round;                                // +0x24, a short of the round (+0x48)
    char flags;                                 // +0x26
    char bar;                                   // +0x27
    char c;                                     // +0x28
    char unknown29[0x2c - 0x29];
};

// The statistics of a player or a team (0x98 bytes; score.cpp, P7).
struct PLAYERSTATS {
    int stat[0x25];                             // +0x00, by event 1..27
    int dirty;                                  // +0x94

    void Clear(void);                           // 0x4bf540
    int Get(int what, int def);                 // 0x4bf550 (score.cpp)
};

// The time as a text, without the end of the line.
static inline char *TimeText(char *buf)
{
    time_t t;
    char *p;
    int n;

    if (buf) {
        time(&t);
        strcpy(buf, ctime(&t));
        n = strlen(buf);
        if (n > 0)
            for (p = &buf[n - 1]; n > 0; ) {
                if (isdigit(*p))
                    break;
                n--;
                *p-- = 0;
            }
    }
    return buf;
}

extern int g_PuntLog;                                        // 0x9ed5f4
extern "C" void NetLog(char *file, char *text);       // 0x4322c0

// A line of the punt log: the time, the player and two texts (ServerLog
// 0x498410; retail inlines it into ServerCrcCheck 0x49b850 too).
inline void PuntLog(SVRPLAYER *pl, char *a, char *b)
{
    char line[512];
    char now[512];

    TimeText(now);
    if (pl)
        sprintf(line, "%s : %2.2ld : \"%s\" : %s : %s", now, pl->id, pl->name, a, b);
    else
        sprintf(line, "%s : %s : %s", now, a, b);
    if (g_PuntLog)
        NetLog("_PUNT.TXT", line);
}

// A shot that a client fired (0x5c bytes, from clientmsg.cpp's message).
struct SHOTINFO {
    SVRPLAYER *pl;                              // +0x00, the player that fired (0: the server)
    int flags04;                                // +0x04, bit 0: a shot of the player
    OBJECT *obj;                                // +0x08, the soldier or the vehicle
    int flags;                                  // +0x0c, bit 0: weapon is an ammunition, bit 1: the id of the weapon
    int weapon;                                 // +0x10
    PLACE place;                                // +0x14
    PLACE place2;                               // +0x2c
    DFINT unknown44;                              // +0x44
    int round;                                  // +0x48, the number of the round
    int unknown4c;                              // +0x4c
    unsigned int bar;                           // +0x50
    char c;                                     // +0x54
    OBJECT *target;                             // +0x58
};

// The functions of the server (C linkage).
// The addresses of the players (one structure: retail loads the count
// again after the copy of a name).
struct ADDRS {
    int count;                                  // 0x9dddd8
    int unknown04;                              // 0x9ddddc, 1: write banned.txt
    unsigned int addrs[0x200];                  // 0x9ddde0
    char names[0x200][0x10];                    // 0x9de5e0
};

extern ADDRS g_Addr;                                         // 0x9dddd8 (srvgame.cpp)

extern "C" {
void ServerPlayerWait(SVRPLAYER *pl);                                  // 0x499c50
void ServerPlayerSync(SVRPLAYER *pl);                                  // 0x499c70
void ServerJoinRequest(SVRPLAYER *pl, char *msg);                      // 0x499cd0
void Unknown499d20(int a, int b, int c);                               // 0x499d20
int ServerPlayerReady(SVRPLAYER *pl, int t);                           // 0x499d40
void ServerArtyRequest(SVRPLAYER *pl);                                // 0x49ac70
void ServerPlayerAnim(SVRPLAYER *pl, char *msg);                     // 0x49b450
void ServerCharCheck(SVRPLAYER *pl);                                   // 0x49b4c0
void ServerSetChar(SVRPLAYER *pl, char *msg);                          // 0x49b4f0
void ServerPickupRequest(SVRPLAYER *pl, int *msg);                     // 0x49b530
void ServerSetTarget(SVRPLAYER *pl, char *msg);                      // 0x49b6b0
void ServerPlayerTextPlace(SVRPLAYER *pl, char *msg);                      // 0x49bca0
void ServerPlayerEmote(SVRPLAYER *pl, char *msg);                      // 0x49b6e0
void ServerDoorRequest(SVRPLAYER *pl, char *msg);                      // 0x49be50
void ServerPlayerText(SVRPLAYER *pl, char *text, char *out, int n, char *out2, int n2); // 0x49a2f0
char *TextBufAdd(TEXTBUF *b, char *s);                                 // 0x49aa00
void ServerSpawnReset(SVRPLAYER *pl, int *msg);                        // 0x49aa60
void ServerRespawnRequest(SVRPLAYER *pl, unsigned short *msg);         // 0x49ab40
void ServerObjectRequest(SVRPLAYER *pl, short *msg);                   // 0x49ac00
void ServerPlayerInfoRequest(SVRPLAYER *pl, char *msg);               // 0x49c020
void ServerSendState(SVRPLAYER *pl);                                   // 0x49c0a0
void ServerCommand2(SVRPLAYER *pl, char *msg);                         // 0x49c0f0
void ServerWeaponMsg(SVRPLAYER *pl, char *msg, int len);               // 0x49c110
void ServerSoundRequest(SVRPLAYER *pl, char *msg);                     // 0x49c1a0
void ServerLinkRequest(SVRPLAYER *pl, unsigned short *msg);            // 0x49c200
void ServerBlockRequest(SVRPLAYER *pl, unsigned short *msg);                  // 0x49c290
void ServerPingTime(SVRPLAYER *pl, char *msg);                         // 0x49c2e0
void ServerBan(int i);                                                  // 0x4a1d90
void ServerPlayerStats(SVRPLAYER *pl, char *msg, int len);             // 0x49c6e0
void ServerCrcCheck(SVRPLAYER *pl, char *msg);                         // 0x49b850
int BuildObjectStates(char *buf, int size, SVRPLAYER *pl);             // 0x49df60
void ServerAmmoCrcCheck(SVRPLAYER *pl, char *msg);                     // 0x49ba00
void ServerMedicRequest(SVRPLAYER *pl);                                 // 0x49c8a0
void ServerScoreRequest(SVRPLAYER *pl);                                // 0x49c470
void ServerFreeObjects(SVRPLAYER *pl);                                 // 0x49c4e0
void ServerDataRequest(SVRPLAYER *pl, char *msg);                      // 0x49c560
void ServerPlayerTime(SVRPLAYER *pl, int *msg);                        // 0x49c5c0
void ServerPlayerTextMsg(SVRPLAYER *pl, char *msg, int len);           // 0x49c5f0
void ServerPlayerTime2(SVRPLAYER *pl, int *msg);                       // 0x49c640
void ServerSessionRequest(SVRPLAYER *pl, char *msg);                   // 0x49c680
void ServerSendEmpty59(SVRPLAYER *pl);                                 // 0x49d4c0
int BuildPlayerFlags(char *buf, int size, short id, char a, char b, char c); // 0x49d870
int BuildNamed(char *buf, int size, int *v, short s, char *rec);       // 0x49db60
int BuildCoded(char *buf, int size, int a, int b);                     // 0x49e130
int BuildTextPlace(char *buf, int size, char *text, int x, int y, int z, int s); // 0x49e260
int BuildObjectPlace(char *buf, int size, OBJECT *obj, short s);       // 0x49e2e0
int BuildRecord(char *buf, int size, char *rec);                       // 0x49e1a0
void ServerMuteRequest(SVRPLAYER *pl, char *msg);                      // 0x49b750
void ServerPlayerName(SVRPLAYER *pl, char *name);                      // 0x49bbf0
int BuildObject(char *buf, int size, SVRPLAYER *pl, OBJECT *obj);      // 0x49e460
int BuildObjFlags(char *buf, int size, OBJECT *obj, char a, char b, char c, char d); // 0x49f920
int BuildFlagsPlace(char *buf, int size, char a, char b, char c, int x, int z); // 0x49ed10
int BuildPlayerPlace(char *buf, int size, int n, SVRPLAYER *pl);       // 0x49ed70
int BuildHitMsg(char *buf, int size, char a, unsigned char b, OBJECT *obj, int *v, int dz); // 0x49ee10
int BuildObjectLinks(char *buf, int size, int a, OBJECT *obj);        // 0x49eef0
int BuildTextVector(char *buf, int size, int kind, char *text, int *v); // 0x49f100
int BuildSettings(char *buf, int size);                                 // 0x49efd0
int BuildPlayerInfo(char *buf, int size, SVRPLAYER *pl, int a);       // 0x49f1a0
int BuildState(char *buf, int size, SVRPLAYER *pl, int a);             // 0x49f400
int BuildObjectRange(char *buf, int size, unsigned int lo, unsigned int hi, int i);// 0x49f560
int BuildScores(char *buf, int size);                                   // 0x49fa60
int BuildData(char *buf, int size, int from);                          // 0x49fad0
int BuildSession(char *buf, int size, int from);                       // 0x49fbb0
int BuildBlock(char *buf, int size, int from);                         // 0x49f990
struct MSGREADER;
void ReaderInit(MSGREADER *r, char *data, int len);                    // 0x4a1900
void ServerPing(SVRPLAYER *pl);                                        // 0x4a1920
void ServerTextTo(SVRPLAYER *pl, int kind, char *text);               // 0x4a19c0
void ExplodeAt(DFINT type, PLACE *place, int size);                      // 0x4a1f30
void ServerCheckKeys(void);                                            // 0x4a1f90
void UpdateTeamPoints(void);                                           // 0x4a2ae0
void ServerCheckGameOver(void);                                        // 0x4a2ba0
void ServerCheckZones(void);                                           // 0x4a26b0
void WriteBanned(void);                                                // 0x4a30d0
struct ARTYPOS;
void FireArty(OBJECT *obj, ARTYPOS *pos, int n);                       // 0x43cb00
int ServerCommand(SVRPLAYER *pl, char *msg);                           // 0x4a0670
void ServerRespawn(SVRPLAYER *pl, int id);                             // 0x4a95f0
int BuildRandom(char *buf, int size, DFINT unused, int a, int n, int b);  // 0x49fc50
int ServerSend(int type, int flags, int retries, void *data, int len); // 0x49fcd0
void ServerJoin(SVRPLAYER *pl, char *name, int a, int b, int c);       // 0x49ff90
void ServerEffect(VECTOR *pos, int effect, DFINT soundset);             // 0x4a3330
int HostUnknown74(void);                                               // 0x4a4460
int HostUnknown78(void);                                               // 0x4a4480
int HostUnknownB4(void);                                               // 0x4a44a0
short HostHealth(void);                                                // 0x4a44b0
short HostUnknownE4(void);                                             // 0x4a44d0
int Get9dae04(void);                                                   // 0x4a44f0
void ServerFreeLists(void);                                            // 0x4a4500
void ServerInitTeam(int team);                                         // 0x4a4670
void ServerInitTeams(void);                                            // 0x4a4940
void LoadBanList(void);                                                // 0x4a4960
void FreeBanList(void);                                                // 0x4a49a0
void LoadTeamNames(void);                                              // 0x4a5860
void Destroyed(OBJECT *obj, int how);                                  // 0x4a58e0
void CountKill(OBJECT *obj);                                           // 0x4a5940
void CountScore(int unused, int points);                               // 0x4a5ab0
void Killed(OBJECT *obj, OBJECT *other, float how);                      // 0x4a5f90
void ObjectGone(OBJECT *obj);                                          // 0x4a6010
void PlayerKilledPlayer(int unused, OBJECT *killer, OBJECT *victim);   // 0x4a60a0
void ShowServerCounts(void);                                           // 0x4a6ab0
void TakeWeapon(OBJECT *obj, OBJECT *from);                            // 0x4a6c00
void ServerText(char *text, short v);                                  // 0x4a6cb0
void JoinWaiting(void);                                                // 0x4a7cd0
void ServerTextPlace(char *rec, int *v);                               // 0x4a8000
void FinishObject(OBJECT *obj);                                        // 0x4a8230
void ServerReloadPlayer(SVRPLAYER *pl);                                // 0x4a9540
void ServerResetGame(void);                                            // 0x4a95c0
int GetPlayerStat(int id, unsigned char n);                            // 0x4a9b70
void ServerSmoke(OBJECT *obj, int *pos);                               // 0x4aa810
void ServerHit(OBJECT *obj, OBJECT *other, int x, int z);              // 0x4aa880
void ServerPlayerUnused(OBJECT *obj);                                  // 0x4aa990
void ClearServerCounts(void);                                          // 0x4aaba0
void SetStrikesLeft(int unused, int n);                                // 0x4ab690
void ServerSetHost(char *name, int a, int b, char charid);             // 0x4ab6a0
void GivePlayerWeapons(SVRPLAYER *pl);                                 // 0x4ac1a0
void Set9dda30(int v);                                                 // 0x4ac220
void WebText(char *dst, char *src);                                    // 0x4ac880
void Toggle9dda38(void);                                               // 0x4ac940
int Toggle9dda34(void);                                                // 0x4ac950
int ToggleReport(void);                                                // 0x4ac960
void ServerDoor(OBJECT *obj);                                          // 0x4ace00
void ServerSendUpdate(void);                                           // 0x4ace70
void Toggle9e0650(void);                                               // 0x4afc80
void ServerFlagEvent(OBJECT *flag, int how, OBJECT *obj);              // 0x4afd70
void ServerFlagCaptured(OBJECT *flag, OBJECT *obj);                    // 0x4afe00
void ServerDoorState(OBJECT *obj, int n);                              // 0x4afea0
short NextSeq(SVRPLAYER *pl);                                          // 0x4b1340
short ResetSeq(SVRPLAYER *pl);                                         // 0x4b1360
WEAPON *PlayerWeapons(OBJECT *obj);                                    // 0x4b1380
SVRPLAYER *ServerGetPlayer(int i);                                           // 0x4b15e0
SVRPLAYER *FindPlayerById(int netid);                                  // 0x4b1610
SVRPLAYER *FindPlayer(OBJECT *obj);                                    // 0x4b1650
void ServerSortPlayers(SERVER *s);                                     // 0x4b1540
void ServerAddLink(DFINT a, int b, DFINT c);                                // 0x4b18f0
void UnitScore(OBJECT *obj, OBJECT *soldier);                          // 0x4b1a00
UNITNODE *UnitAdd(UNIT *unit, OBJECT *obj);                            // 0x4b1aa0
void UnitRemove(UNITNODE **pnode);                                     // 0x4b1b40
void UnitFree(UNIT **punit);                                           // 0x4b1c40
void UnitsInit(void);                                                  // 0x4b1cf0
void UnitsFree(void);                                                  // 0x4b1d70
void SendTextToPlayer(SVRPLAYER *pl, char *text);                      // 0x4b1dc0
void SendTextToKey(DFINT key, char *text);                               // 0x4b1e50
void SendTextToTeam(int team, char *text);                             // 0x4b1ee0
void CountStaticObjects(void);                                         // 0x4b0930
int BuildFreeSides(char *buf, int size);                               // 0x4b2bf0
void ServerAddPlace(SVRPLAYER *pl, SPAWNPT *pt);                       // 0x4b2c60
void ServerSendIcons(int n);                                           // 0x4b02b0
void ServerPlaceMsg(SVRPLAYER *pl, int *msg);                          // 0x4b33f0
void ServerMoveMsg(SVRPLAYER *pl, char *msg);                          // 0x4b3430
void ServerSyncStart(SVRPLAYER *pl, int on);                           // 0x4b1810
void ServerDoorEvent(OBJECT *obj);                                     // 0x4afc90
void ServerSetSide(OBJECT *obj, int side);                             // 0x4b1920
void ServerUpdatePlayers(void);                                        // 0x4b09c0
void CheckCheats(SVRPLAYER *pl, char *msg);                            // 0x4b3700
void ServerPlayerStep(SVRPLAYER *pl);                                  // 0x4ae070
int ServerFiredRound(struct SHOTINFO *shot);                           // 0x4a9bc0 (srvgame.cpp)
void ServerFireMsg(SVRPLAYER *pl, char *msg);                           // 0x499db0
void ServerChatMsg(SVRPLAYER *pl, char *msg);                           // 0x49a370
void ServerJoinMsg(SVRPLAYER *pl, int *msg);                            // 0x4993f0
void CheckCrcs(SVRPLAYER *pl, char *msg);                              // 0x4b3fc0
void CountTeams(void);                                                 // 0x4af6e0
void WritePuntLog(void);                                               // 0x4af9b0
OBJECT *NearestEnemy(SVRPLAYER *pl);                                   // 0x4a7d20
void ServerObjectKilled(OBJECT *killer, OBJECT *obj);                  // 0x4aa710
void KillInBox(int x0, int y0, int z0, int x1, int y1, int z1);       // 0x4a6860
int ServerAddAddress(struct ADDRREC *rec);                             // 0x4a6980
void ServerPickup(OBJECT *obj, OBJECT *item);                          // 0x4a3f00
void ServerKick(int id);                                               // 0x4a8120
void ServerCheckMoves(SVRPLAYER *pl);                                  // 0x4a20a0
void ServerSendOptions(int id);                                        // 0x4a50d0
void SetPlayerState(SVRPLAYER *pl, int state);                         // 0x4b1690
SERVER *ServerNew(int count);                                          // 0x4b13d0
void ServerCheckSpeed(SVRPLAYER *pl);                                  // 0x4b34d0
void ServerCheat(int id, char kind, int a, int b);                     // 0x4af790
void MakeGameStats(int over, int winner);                              // 0x4a3960 (srvgame.cpp)
void ServerRestart(void);                                              // 0x4a3180
void ServerSetWeapons(SVRPLAYER *pl, char *msg);                       // 0x49bd90
void ServerNextDoor(void);                                             // 0x4acd10
int BuildUpdate(char *buf, int size, UPDATEMSG *u);                    // 0x49e380
UNIT *UnitNew(UNITLIST *list, char *name, char kind);                  // 0x4b1ba0
void ServerSendAcks(SVRPLAYER *pl, int mode);                          // 0x4a4380
int ReplayState2(void);                                                // 0x4a4440
void ServerJoinCB(void);                                               // 0x4a7b90
void ServerResetPlayer(SVRPLAYER *pl, int keep);                       // 0x4b0820
void ServerSetDelay(int delay);                                         // 0x4ab750
void NetSessionLost(void);                                             // 0x4ab650
void ServerInit(void);                                                 // 0x4a49b0
int SetPlayerTeam(SVRPLAYER *pl, char *pass, int team, int bycount);  // 0x4ac230 (psp.cpp)
int BuildPlayerState(char *buf, int size, SVRPLAYER *pl);             // 0x49d6f0
int BuildObjectInfo(char *buf, int size, DFINT unused, OBJECT *obj);     // 0x49d8c0
int BuildObjectFull(char *buf, int size, short id, OBJECT *obj);       // 0x49dbe0
int BuildPlayerStatus(char *buf, int size, SVRPLAYER *pl);            // 0x49e7a0
int BuildPlayerInfo2(char *buf, int size, SVRPLAYER *pl, int a);      // 0x49f630
void ServerShutdown(void);                                             // 0x4a4530
int StatValue(int stat, int *v, int n);                                // 0x4a37d0
void ServerResendPacket(SVRPLAYER *pl, unsigned int seq);             // 0x4a4200
int ServerPacket(SVRPLAYER *pl, char *msg, int len, unsigned int flags);  // 0x49d500
void ServerSendQueued(SVRPLAYER *pl);                                  // 0x4a4030
char *ClassText(int c);                                                // 0x4a82a0
int BuildObjectState(char *buf, int size, OBJECT *obj, short a, short b, char c, short d, char e, short f, char g, short h); // 0x49de00
void ObjectKilled(OBJECT *obj, OBJECT *other, float how);                // 0x4a5e60
struct SHOTARGS;
int RecordShot(SHOTARGS *a);                                           // 0x4aa570
void PlaceAtPathObject(OBJECT *obj, int kind);                         // 0x4aba80
void UpdateStrikes(void);                                              // 0x4acb30
void UpdateBots(void);                                                 // 0x4a7e00
void DrawPlayerList(void);                                             // 0x4afa70
void ListUnits(SVRPLAYER *pl);                                         // 0x4b1f70
void ServerSendLoadout(SVRPLAYER *pl);                                 // 0x49ca60
void ServerThrowRequest(SVRPLAYER *pl, char *msg);                     // 0x49ad20
void ObjectIcon(OBJECT *obj, char *icon, char *color, char *dead);     // 0x4aff40
void ServerRemovePlayer(SVRPLAYER *pl);                                // 0x4a7900
void ServerGameOver(int winner);                                       // 0x4a3540
void ServerRespawnAll(void);                                           // 0x4a4e30
void UnitCreate(SVRPLAYER *pl, char *name);                            // 0x4b2180
void UnitJoin(SVRPLAYER *pl, UNIT *unit);                              // 0x4b2440
void UnitInvite(SVRPLAYER *pl, int n);                                 // 0x4b2720
int BuildGameStats(char *buf, int size, SVRPLAYER *pl);               // 0x49e980
void ServerCheckPlayers(void);                                         // 0x4a1a50
}

extern OBJECT *g_Objects;                                    // 0x715900

#ifndef OBJINDEX
#define OBJINDEX(o) (((unsigned int)(o) - (unsigned int)g_Objects) / sizeof(OBJECT))
#endif

extern int g_Multiplayer;                                    // 0x9f2188
extern int g_9f218c;                                         // 0x9f218c, 1: the server
extern "C" int NetRateOfGame(int type, int *kind);           // 0x431950 (netmsg.cpp)

// The send rate of the player pl (1 for a single game, a bot or a player
// with the flag +0xade0b; else the rate of the game type).
inline void SetSendRate(SVRPLAYER *pl)
{
    if (g_Multiplayer && !pl->bot && !pl->unknownade0b)
        pl->frames = pl->movetime = NetRateOfGame(g_9f218c, &pl->unknownaee38);
    else {
        pl->frames = pl->movetime = 1;
        pl->unknownaee38 = 0;
    }
    pl->unknownaee30 = 0;
}

// The place of a door to the players in the states 8, 9 (message 0x2b).
static inline void SendDoor(OBJECT *obj)
{
    int kind = obj->def->kind;

    if (kind == 0xffb || kind == 0xffd || kind == 0xfff) {
        g_SendFlags = SEND_STATE89;
        g_ServerMsg.len = BuildObjectLinks(g_ServerMsg.data, sizeof(g_ServerMsg.data), obj->flags & 0xff, obj);
        ServerSend(0x2b, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
    }
}

#ifndef OBJ_FIELD
#define OBJ_FIELD(o, type, off) (*(type *)((char *)(o) + (off)))
#endif

#endif
