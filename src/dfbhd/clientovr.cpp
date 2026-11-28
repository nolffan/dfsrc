// clientovr.cpp -- the overlays of the network client: the score list and
// the kill list of a multiplayer game, the flag carriers, and the state of
// the game that the server sends (the scores of the two teams, the time).
// Reconstructed for dfsrc from dfbhd.exe (0x424490..0x4258d0); the
// twentieth object of the link. The name of the file is ours.

#include "object.h"
#include "client.h"

// A message that waits to be sent (0x71f4e0).
struct QUEUED {
    char unknown00[8];
    QUEUED *next;                               // +0x08
    unsigned int sent;                          // +0x0c, the packet that took it
    unsigned short b;                           // +0x10
    short unknown12;
    short len;                                  // +0x14
    unsigned char a;                            // +0x16
    char unknown17;
    int type;                                   // +0x18
    char data[1];                               // +0x1c

    void Unknown4324d0(int a);                  // 0x4324d0
};

// A packet of the client (0x2000 bytes).
struct PACKET {
    unsigned int seq;
    unsigned int ack;
    char data[0x2000 - 8];
};

class CFileList;
extern CFileList g_ClientFiles;                              // 0x71f3a8

extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount(void);

extern "C" {
void DrawScores(int unknown);                                // 0x424490
void DrawKillList(void);                                     // 0x424f70
int ReplayScore1(void);                                    // 0x4a44a0
unsigned short ReplayScore2(void);                           // 0x4a44b0
unsigned short ReplayScore3(void);                           // 0x4a44d0
int ReplayState1(void);                                      // 0x4a4460
int ReplayState2(void);                                      // 0x4a4440
int ReplayState3(void);                                      // 0x4a4480
int ReplayState4(void);                                      // 0x4a44f0
void LocalGameOver(void);                                    // 0x48b060
void DrawOverlay(int unknown);
void SendQueued(void);
void ResendPacket(unsigned int seq);
void ClientNetFrame(void);
void SendAcks(int mode);
int Unknown432ab0(int *ids, int max, CNetClient *net, CFileList *files, int all); // 0x432ab0
int PutQueued(char *buf, int a, int b, int c, void *data, int len); // 0x431cb0
int Unknown432210(void *buf, int len);                       // 0x432210
void Unknown4323c0(void *a, int len);                        // 0x4323c0
int GetScore1(void);
unsigned short GetScore2(void);
unsigned short GetScore3(void);
int GetState1(void);
int GetState2(void);
int GetState3(void);
void TakeEvents(int *out);
int GetState4(void);
int GetPing16(void);
void SendGameOver(int a, int b, int c);
}

extern int g_Multiplayer;                                    // 0x9f2188
extern int g_Replay;                                         // 0x9f2190
extern int g_9f3710;                                         // 0x9f3710
extern int g_Quit;                                           // 0x9f369c
extern int g_7f2c28;                                         // 0x7f2c28
extern unsigned long g_ClientTime0;                          // 0x7c7220
extern char g_7c6500[];                                      // 0x7c6500
extern char g_71f4ec;                                        // 0x71f4ec
extern char g_71f4ed;                                        // 0x71f4ed
extern char g_71f4ee;                                        // 0x71f4ee
extern unsigned int g_71f4f0;                                // 0x71f4f0
extern unsigned int g_71f4f4;                                // 0x71f4f4
extern struct QUEUED *g_71f4e0;                              // 0x71f4e0
extern int g_7c725c;                                         // 0x7c725c
extern int g_DirtyLevel;                                     // 0x9f221c
extern int g_DirtyMode;                                      // 0x9f2220, 0: PRE, 1: POST
extern unsigned short g_7c7246;                              // 0x7c7246
extern int g_Ping;                                           // 0x71f4d0

int g_OverlayMode;                                           // 0x7c6568
int g_GameState2;                                            // 0x7c71e0
int g_GameState3;                                            // 0x7c71e4
int g_GameState4;                                            // 0x7c71e8
int g_GameState1;                                            // 0x7c71ec
short g_Score1;                                              // 0x7c71f4
int g_Score2;                                                // 0x7c71f8
int g_Score3;                                                // 0x7c71fc
int g_GameEvents;                                            // 0x7c71d8

// 0x425380: the overlay of the multiplayer game: the scores (mode 0) or
// the kill list (mode 1).
void DrawOverlay(int unknown)
{
    if (g_Multiplayer && !g_9f3710) {
        if (g_OverlayMode == 0)
            DrawScores(unknown);
        else if (g_OverlayMode == 1)
            DrawKillList();
    }
}

// 0x4253c0: sends the waiting messages in one packet.
// near: registers (q and next are swapped).
void SendQueued(void)
{
    unsigned long now;
    PACKET pkt;
    QUEUED *e;
    QUEUED *next;
    char *q;

    if (g_71f4ec || g_Quit)
        return;
    now = GetTickCount();
    if (!g_71f4ee && !g_71f4ed)
        return;
    pkt.seq = ++g_71f4f0;
    pkt.ack = g_71f4f4;
    e = g_71f4e0;
    q = pkt.data;
    while (e) {
        next = e->next;
        if (!e->sent) {
            if ((char *)&pkt + sizeof(pkt) - q < e->len + 10)
                next = 0;
            else {
                e->sent = g_71f4f0;
                q += PutQueued(q, e->type, e->a, e->b, e->data, e->len);
            }
        }
        e = next;
    }
    if (Unknown432210(&pkt, q - (char *)&pkt) >= 0) {
        Unknown4323c0(g_7c6500, q - (char *)&pkt);
        g_ClientTime0 = now;
    }
    if (g_7f2c28) {
        GetTickCount();
        g_7f2c28 = 0;
    }
    g_71f4ed = 0;
    g_71f4ee = 0;
}

// 0x4254f0: sends the messages of the packet seq again.
void ResendPacket(unsigned int seq)
{
    PACKET pkt;
    char *q;
    QUEUED *e;

    if (seq <= 0 || g_71f4ec || g_Quit)
        return;
    GetTickCount();
    pkt.seq = seq;
    q = pkt.data;
    pkt.ack = g_71f4f4;
    for (e = g_71f4e0; e; e = e->next)
        if (e->sent == seq)
            q += PutQueued(q, e->type, e->a, e->b, e->data, e->len);
    if (Unknown432210(&pkt, q - (char *)&pkt) >= 0)
        Unknown4323c0(g_7c6500, q - (char *)&pkt);
    if (seq == g_71f4f0 + 1 && !g_71f4ee)
        g_71f4f0++;
}

// 0x4255d0: the network work of the client in each frame: the packets
// that the "dirty" test sends again (DIRTYUPSTREAM), the waiting messages.
// near: the order of the first loads.
void ClientNetFrame(void)
{
    unsigned int last = g_71f4f0;
    int n;
    QUEUED *e;
    QUEUED *next;

    if (!g_Replay && !g_7c725c && g_DirtyLevel && !g_DirtyMode) {
        n = last - g_DirtyLevel;
        if (n > 0)
            ResendPacket(n);
    }
    SendQueued();
    if (!g_Replay && !g_7c725c && g_DirtyLevel && g_DirtyMode) {
        if (last == g_71f4f0)
            n = g_71f4f0 - g_DirtyLevel;
        else
            n = g_71f4f0 - g_DirtyLevel - 1;
        if (n > 1)
            ResendPacket(n);
    }
    for (e = g_71f4e0; e; e = next) {
        next = e->next;
        if (e->sent)
            e->Unknown4324d0(g_7c7246);
    }
}

// 0x425690: sends the ids of the packets that came (all of them in the
// mode 2) as a packet without a number.
void SendAcks(int mode)
{
    PACKET pkt;
    char *q;
    int n;
    int i;
    int all;
    int ids[32];

    if (g_71f4ec || g_Quit)
        return;
    pkt.ack = g_71f4f4;
    pkt.seq = 0;
    all = 0;
    q = pkt.data;
    if (mode == 2)
        all = 1;
    n = Unknown432ab0(ids, 32, &g_Net, &g_ClientFiles, all);
    for (i = 0; i < n; i++)
        PutInt(q, (char *)&pkt + sizeof(pkt), ids[i]);
    if (Unknown432210(&pkt, q - (char *)&pkt) >= 0)
        Unknown4323c0(g_7c6500, q - (char *)&pkt);
}

// 0x425750
int GetScore1(void)
{
    if (g_Replay)
        return ReplayScore1();
    return g_Score1;
}

// 0x425770
unsigned short GetScore2(void)
{
    if (g_Replay)
        return ReplayScore2();
    return g_Score2;
}

// 0x425790
unsigned short GetScore3(void)
{
    if (g_Replay)
        return ReplayScore3();
    return g_Score3;
}

// 0x4257b0
int GetState1(void)
{
    if (!g_Multiplayer)
        return 0;
    if (g_Replay)
        return ReplayState1();
    return g_GameState1;
}

// 0x4257d0
int GetState2(void)
{
    if (!g_Multiplayer)
        return 0;
    if (g_Replay)
        return ReplayState2();
    return g_GameState2;
}

// 0x4257f0
int GetState3(void)
{
    if (!g_Multiplayer)
        return 0;
    if (g_Replay)
        return ReplayState3();
    return g_GameState3;
}

// 0x425810
void TakeEvents(int *out)
{
    *out = g_GameEvents;
    g_GameEvents = 0;
}

// 0x425830
int GetState4(void)
{
    if (!g_Multiplayer)
        return 0;
    if (g_Replay)
        return ReplayState4();
    return g_GameState4;
}

// 0x425850: the ping in 1/16 seconds... (16 * ms / 1000).
int GetPing16(void)
{
    return (g_Ping << 4) / 1000;
}

// 0x425870
void SendGameOver(int a, int b, int c)
{
    int *p;

    if (g_Multiplayer) {
        if (a >= 0 && b >= 0 && c >= 0) {
            p = (int *)g_Msg.data;
            *p++ = 0;
            SendMsgEnd(0x16, p);
        }
    } else {
        LocalGameOver();
    }
}
