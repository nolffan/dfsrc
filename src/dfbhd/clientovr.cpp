// clientovr.cpp -- the overlays of the network client: the score list and
// the kill list of a multiplayer game, the flag carriers, and the state of
// the game that the server sends (the scores of the two teams, the time).
// Reconstructed for dfsrc from dfbhd.exe (0x424490..0x4258d0); the
// twentieth object of the link. The name of the file is ours.

#include "object.h"
#include "client.h"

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
extern int g_Ping;                                           // 0x71f4d0

int g_OverlayMode;                                           // 0x7c6568
int g_GameState2;                                            // 0x7c71e0
int g_GameState3;                                            // 0x7c71e4
int g_GameState4;                                            // 0x7c71e8
int g_GameState1;                                            // 0x7c71ec
short g_Score1;                                              // 0x7c71f4
unsigned short g_Score2;                                     // 0x7c71f8
unsigned short g_Score3;                                     // 0x7c71fc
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
