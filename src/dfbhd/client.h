// client.h -- the structures of package P1 (docs/DFBHD.md): the character
// classes, the view of the renderer that chardefs.cpp tests against, the
// object blocks (DCB) and the network client and its overlays.

#ifndef CLIENT_H
#define CLIENT_H

#include <string.h>
#include "vecmath.h"

extern "C" void StrCopy(char *dst, char *src, int size);    // 0x446ed0

// A character class of "charattr.def" (0x7c bytes, g_CharAttrs at
// 0x715b80).
// An entry of the table of the handlers of the messages of the client
// (0x10 bytes, g_ClientTable of dcb.cpp; BuildIndex of netmsg.cpp
// indexes it by the type).
struct CLIENTMSGFN {
    int type;                                   // +0x00
    char *text;                                 // +0x04, not 0
    void *fn;                                   // +0x08
    int unknown0c;
};

struct CHARATTR {
    int used;                                   // +0x00
    char id;                                    // +0x04, 1..14
    char unknown05[0x08 - 0x05];
    float stealth;                              // +0x08, attribute 2
    float hpbonus;                              // +0x0c, attribute 3
    float manabonus;                            // +0x10, attribute 4
    float recoil;                               // +0x14, attribute 5
    float reload;                               // +0x18, attribute 9
    float xhair;                                // +0x1c, attribute 6
    float xhairdx;                              // +0x20, attribute 8
    float scope;                                // +0x24, attribute 7
    int flags;                                  // +0x28, attribute 0: the bits of "ATTRIBUTES"
    int jungle;                                 // +0x2c, attribute 10
    int desert;                                 // +0x30, attribute 11
    int arctic;                                 // +0x34, attribute 12
    int run;                                    // +0x38, attribute 13
    char unknown3c[0x7c - 0x3c];
};

// A clip plane of the view: the normal (10.22 fixed point) and the
// distance.
struct VIEWPLANE {
    int x, y, z, d;
};

// The view of the renderer (only the fields that P1 uses).
struct VIEW {
    char unknown00[0x40];
    int focal;                                  // +0x40
    char unknown44[0x4c - 0x44];
    int cx;                                     // +0x4c, the centre of the screen (16.16)
    int cy;                                     // +0x50
    char unknown54[0x6c - 0x54];
    VIEWPLANE planes[5];                        // +0x6c, near, left, right, top, bottom
    char unknownbc[0x18c - 0xbc];
    int clip;                                   // +0x18c, the clip flags of the last test
    int scale;                                  // +0x190, the size of the last sphere on the screen
};

// Reads a value of type T from the message p and moves p past it.
#define MSGREAD(p, T) (*(T *)(((p) += sizeof(T)) - sizeof(T)))
// The same read with the address as an unsigned number: VC6 then keeps
// each increment of p as one instruction after its read and does not fold
// it into the offsets of the reads (a loop: MsgStats 0x421780).
#ifndef MSGREADU
#define MSGREADU(p, T) (*(T *)((unsigned)((p) += sizeof(T)) - sizeof(T)))
#endif
// Writes the value v of type T to the message p and moves p past it.
#ifndef MSGWRITE
#define MSGWRITE(p, T, v) (*(T *)(((p) += sizeof(T)) - sizeof(T)) = (v))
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

// A function of an object definition with the object only (0x11c).
typedef void (*OBJFN1)(struct OBJECT *obj);

// A field of an object that object.h does not name yet.
#define OBJF(o, T, off) (*(T *)((char *)(o) + (off)))

// The join request of the client (0x90 bytes, 0x71f418).
struct JOININFO {
    int unknown00;
    int unknown04;
    int unknown08;
    int unknown0c;
    int unknown10;
    int version;                                // +0x14
    int unknown18;                              // +0x18
    int unknown1c;
    int unknown20;
    int unknown24;
    char name[8];                               // +0x28
    char player[0x20];                          // +0x30
    char unknown50[0x90 - 0x50];
};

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

// Copies the text at src (at most size bytes) to dst, if dst is not 0;
// returns the size of the text with its end.
inline int ReadText(char *dst, char *src, int size)
{
    int n = strlen(src);

    if (dst)
        StrCopy(dst, src, size);
    return n + 1;
}

// The settings of the game that the server sends (0x30 bytes, 0x71e4c8).
struct SERVERINFO {
    int timeLimit;                              // +0x00
    int kothTime;                               // +0x04 (0x71e4cc)
    int replayMode;                             // +0x08 (0x71e4d0)
    int gametype;                               // +0x0c
    int maxLives;                               // +0x10 (0x71e4d8)
    int maxKills;                               // +0x14 (0x71e4dc)
    int timeout;                                // +0x18 (0x71e4e0)
    int startDelay;                             // +0x1c (0x71e4e4)
    int destroyBuildings;                       // +0x20 (0x71e4e8)
    int deathMessages;                          // +0x24 (0x71e4ec)
    unsigned char aircfg[8];                    // +0x28 (0x71e4f0): the FARP
                                                // options and the loadout
                                                // of the helicopters (7 are sent)
};

extern SERVERINFO g_ServerInfo;                              // 0x71e4c8

// The end of the game that the server sends (0xdc bytes, 0x71f1a8).
struct GAMEOVER {
    int unknown00;                              // 0x71f1a8
    unsigned long time;                         // 0x71f1ac, GetTickCount when it came
    int winner;                                 // 0x71f1b0
    int unknown0c;                              // 0x71f1b4
    int unknown10;                              // 0x71f1b8
    int side;                                   // 0x71f1bc
    int unknown18;                              // 0x71f1c0
    char name1[0x10];                           // 0x71f1c4
    char name2[0x10];                           // 0x71f1d4
    int unknown3c;                              // 0x71f1e4
    int stats1[17];                             // 0x71f1e8
    int unknown84;                              // 0x71f22c
    int stats2[12];                             // 0x71f230
    char unknownb8[0xd8 - 0xb8];
    int unknownd8;                              // 0x71f280
};

extern GAMEOVER g_GameOver;                                  // 0x71f1a8

// The marks of a player (one byte each).
struct MARK {
    unsigned char marked : 1;
    unsigned char marked2 : 1;
};

// A message that the client sends (0x404 bytes).
struct MSGBUF {
    char data[0x400];
    int len;                                    // +0x400
};

// A note of the server (10 bytes; 16 of them at 0x71e018).
struct NOTE {
    char id;                                    // +0x00
    char used;                                  // +0x01
    char unknown02[8];
};

// A line of the text messages on the screen (0x88 bytes).
struct TEXTLINE {
    int time;                                   // +0x00, GetTickCount when it came
    int seq;                                    // +0x04
    char text[0x80];                            // +0x08
};

// The text messages of the client (0x88c bytes, 0x71e918).
struct CLIENTSTATE {
    TEXTLINE lines[16];                         // 0x71e918
    int count;                                  // +0x880 (0x71f198)
    int show;                                   // +0x884 (0x71f19c)
    int seq;                                    // +0x888 (0x71f1a0)
    CLIENTSTATE();
    void RemoveFirst();
};

inline CLIENTSTATE::CLIENTSTATE()
{
    memset(this, 0, sizeof(*this));
    show = 1;
}

// Removes the oldest line.
inline void CLIENTSTATE::RemoveFirst()
{
    if (count) {
        if (count == 1)
            count = 0;
        else {
            memmove(&lines[0], &lines[1], (count - 1) * sizeof(TEXTLINE));
            count--;
        }
    }
}

extern CLIENTSTATE g_ClientState;                            // 0x71e918

// Three counters that start at 0 (0x71f3d0).
struct CLIENTCOUNTS {
    int a;
    int b;
    int c;
    CLIENTCOUNTS() { a = 0; b = 0; c = 0; }
};

extern CLIENTCOUNTS g_ClientCounts;                          // 0x71f3d0

// The connection of the client to the server (0x71f4d4, 0xa7050 bytes;
// the fields: netmsg.h).
class CNetClient {
public:
    void Ack(unsigned int seq);                                       // 0x4325b0
    int Send(int type, unsigned int flags, int retries, void *data, int len); // 0x432640
    void Open(int mode);                        // 0x432510 (netmsg.cpp)

    char unknown00[0xa7050];
};

// The fields of g_Net (netmsg.h) that the client uses.
#define NETCLIENT_FIELD(type, off) (*(type *)((char *)&g_Net + (off)))

extern MSGBUF g_Msg;                                         // 0x71e0b8
extern CNetClient g_Net;                                     // 0x71f4d4

// Sends the len bytes of g_Msg to the server.
inline void SendMsg(int type, int len)
{
    g_Msg.len = len;
    g_Net.Send(type, 1, -1, g_Msg.data, len);
}

// Sends g_Msg to the server, up to end. VC6 folds the length into a
// constant, but it loads it into a register (mov $4,%eax; push %eax;
// ...; mov %eax,len); a constant length (SendMsg) is pushed as an
// immediate.
inline void SendMsgEnd(int type, void *end)
{
    g_Msg.len = (char *)end - g_Msg.data;
    g_Net.Send(type, 1, -1, g_Msg.data, g_Msg.len);
}

// Sends a message with no data. The length is 0 in a register (xor
// %eax,%eax; push %eax; ...; mov %eax,len) only when the code compares the
// write pointer with the end of the buffer, as the builders do, also when
// it writes nothing.
inline void SendEmptyMsg(int type)
{
    char *p = g_Msg.data;
    char *end = g_Msg.data + sizeof(g_Msg.data);

    if (p < end) {
    }
    SendMsgEnd(type, p);
}

extern "C" {
int SetCharValue(char id, char attr, float value);           // 0x419010
void EnableAttr(int attr, int on);                           // 0x418ea0
}

// Sets the attribute attr of all the classes to 0 and turns it off.
inline void ClearCharValue(char attr)
{
    int i;

    for (i = 1; i <= 14; i++)
        SetCharValue(i, attr, 0);
    EnableAttr(attr, 0);
}

// A line of sight from a to b, tested against the objects (0x70 bytes).
struct RAY {
    VECTOR start;                               // +0x00
    VECTOR end;                                 // +0x0c
    VECTOR dir;                                 // +0x18, the unit vector (16.16)
    int len;                                    // +0x24
    VECTOR min;                                 // +0x28, the box of the line
    VECTOR max;                                 // +0x34
    int unknown40;                              // +0x40
    struct OBJECT *from;                        // +0x44, the objects at the two ends: not tested
    union {
        struct OBJECT *to;                      // +0x48
        int unknown48;
    };
    struct OBJECT *fromholder;                  // +0x4c, from->holder
    struct OBJECT *toholder;                    // +0x50, to->holder
    int faceflags;                              // +0x54, the flags of the face that is hit
    int facekind;                               // +0x58, its kind (MESHFACE+0x28)
    int hit;                                    // +0x5c, a face is hit
    int t;                                      // +0x60, where the line is blocked
    int index;                                  // +0x64, the object that is hit
    int part;                                   // +0x68, its part
    char unknown6c[0x70 - 0x6c];
};

// The square root of an integer (fild, fsqrt, fistp). objtype.h has the
// same function.
#ifndef OBJTYPE_H
inline int ISqrt(int v)
{
    __asm {
        fild v
        fsqrt
        fistp v
    }
    return v;
}
#endif

// The last position that the client sent (0x71f4a8).
struct POSREC {
    int x, y, z;
    int time;
};

// A shot that the client asks for (0x2c bytes, 0x48e2c0).
struct SHOTREQ {
    PLACE *pl;                                  // +0x00
    struct OBJECT *obj;                         // +0x04
    int id;                                     // +0x08
    struct WEAPONDEF *def;                      // +0x0c
    int bar;                                    // +0x10
    char c;                                     // +0x14
    int unknown18;                              // +0x18
    int unknown1c;                              // +0x1c
    int unknown20;                              // +0x20
    int unknown24;                              // +0x24
    int d;                                      // +0x28
};

// A player of the score list (0x30 bytes, 0x7c6574).
struct SCOREPLAYER {
    char name[0x20];                            // +0x00
    int b;                                      // +0x20
    int c;                                      // +0x24
    int a;                                      // +0x28
    int id;                                     // +0x2c
};

// An entry of the kill list (0x30 bytes, 0x7c6574).
struct KILLENTRY {
    char name[0x28];                            // +0x00
    int obj;                                    // +0x28, the index of the object
    int kills;                                  // +0x2c
};

// A team of the score list (0x10 bytes, 0x7c7178).
struct SCORETEAM {
    int a;                                      // +0x00
    int b;                                      // +0x04
    int d;                                      // +0x08
    int c;                                      // +0x0c
};

// The teams of the score list (0x7c7174).
struct SCORETEAMS {
    int count;                                  // the number of teams - 1
    SCORETEAM teams[5];                         // (the size: up to 0x7c71c8)
};

extern SCORETEAMS g_ScoreTeams;                              // 0x7c7174

// A player of the list of the server (0x2c bytes).
struct PLAYERLIST;

struct PLAYER {
    PLAYERLIST *list;                           // +0x00
    PLAYER *prev;                               // +0x04
    PLAYER *next;                               // +0x08
    int index;                                  // +0x0c
    char used;                                  // +0x10
    char unknown11;                             // +0x11
    unsigned char id;                           // +0x12
    unsigned char unknown13;                    // +0x13
    char *name;                                 // +0x14
    char *text18;                               // +0x18
    char *text1c;                               // +0x1c, the PCID (the id of the player's computer)
    int key;                                    // +0x20
    int unknown24;                              // +0x24
    char unknown28;                             // +0x28
    char unknown29;                             // +0x29
};

// A chain of the players of the list.
struct PLAYERCHAIN {
    PLAYER *head;
    PLAYER *tail;
    int count;

    void Add(PLAYER *p);
};

// The players of the server (0x2c bytes and the entries and texts that
// follow them in the same block).
struct PLAYERLIST {
    int count;                                  // +0x00
    int namesize;                               // +0x04
    int size1c;                                 // +0x08
    int size18;                                 // +0x0c
    PLAYERCHAIN used;                           // +0x10
    PLAYERCHAIN avail;                          // +0x1c, the free entries
    PLAYER *players;                            // +0x28
};

inline void PLAYERCHAIN::Add(PLAYER *p)
{
    PLAYER *last = tail;

    p->prev = last;
    p->next = 0;
    if (last)
        last->next = p;
    else
        head = p;
    if (p->next)
        p->next->prev = p;
    else
        tail = p;
    count++;
}

extern PLAYERLIST *g_PlayerList;                             // 0x7c72b4

extern "C" {
PLAYER *GetPlayer(PLAYERLIST *l, int i);                     // 0x428730
PLAYER *FindPlayerKey(PLAYERLIST *l, int key);               // 0x428770
void SetPlayer13(PLAYER *p, int a, char b);                  // 0x428890
}

#endif
