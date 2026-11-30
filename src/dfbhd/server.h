// server.h -- the game server (serverlog.cpp, server.cpp and the files
// after them): the record of a player on the server, the state of the
// server. Owner: package P6.

#ifndef SERVER_H
#define SERVER_H

#include "object.h"

// The record of a player on the server (0xaf33c bytes).
struct SVRPLAYER {
    char unknown00[0x0c];
    int id;                                     // +0x0c
    char unknown10[0x1c - 0x10];
    char name[0x20];                            // +0x1c
    char unknown3c[0xaf33c - 0x3c];
};

// The players of the server (g_Server, 0x9ed600).
struct SERVER {
    int count;                                  // +0x00
    SVRPLAYER *players;                         // +0x04
};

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
    int unknown44;                              // +0x44
    int unknown48;                              // +0x48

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
    }
    void SetState(int s);
};

// A lock (0x4467e0, its destructor 0x446850).
class CLock {
public:
    CLock();                                    // 0x4467e0
    ~CLock();                                   // 0x446850
    char unknown00[0x10];
};

// The class of 0x431640 (its destructor 0x4316c0).
class CUnknown431640 {
public:
    CUnknown431640();                           // 0x431640
    ~CUnknown431640();                          // 0x4316c0
    char unknown00[0x10];
};

#ifndef OBJ_FIELD
#define OBJ_FIELD(o, type, off) (*(type *)((char *)(o) + (off)))
#endif

#endif
