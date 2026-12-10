// clientovr.cpp -- the overlays of the network client: the score list and
// the kill list of a multiplayer game, the flag carriers, and the state of
// the game that the server sends (the scores of the two teams, the time).
// Reconstructed for dfsrc from dfbhd.exe (0x424490..0x4258d0); the
// twentieth object of the link. The name of the file is ours.

#include <stdio.h>
#include <string.h>
#include "object.h"
#include "client.h"
#include "game.h"
#include "player.h"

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

    int Tick(int n);                            // 0x4324d0 (netmsg.cpp)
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
void DrawScores(VIEWPORT *view);                             // 0x424490
void DrawKillList(void);                                     // 0x424f70
int HostUnknownB4(void);                                    // 0x4a44a0
unsigned short HostHealth(void);                           // 0x4a44b0
unsigned short HostUnknownE4(void);                           // 0x4a44d0
int HostUnknown74(void);                                      // 0x4a4460
int ReplayState2(void);                                      // 0x4a4440
int HostUnknown78(void);                                      // 0x4a4480
int Get9dae04(void);                                      // 0x4a44f0
void ToggleOverlayMenu(void);                                    // 0x48b060
void DrawOverlay(int unknown);
void SendQueued(void);
void ResendPacket(unsigned int seq);
void ClientNetFrame(void);
void SendAcks(int mode);
int ListMissing(int *ids, int max, CNetClient *net, CFileList *files, int all); // 0x432ab0
int PutQueued(char *buf, int a, int b, int c, void *data, int len); // 0x431cb0
int SendToHost(void *buf, int len);                       // 0x432210
void CountSent(void *a, int len);                        // 0x4323c0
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

extern "C" {
char *MenuTextDefault(char *section, char *key, char *def);  // 0x4b4e10 (gameloop.cpp)
char *MenuText(char *section, char *key);                    // 0x4b4e50
void DrawTextBox3(VIEWPORT *view, int x, int y, int x2, int y2, char *text, int color); // 0x4b5b70
void DrawViewText(VIEWPORT *view, int x, int y, int a, char *text, GAMEFONT *font, int color, int b); // 0x52dd90
void DrawViewTextFlags(VIEWPORT *view, int x, int y, int a, char *text, GAMEFONT *font, int color, int align, int flags); // 0x52dec0
}

extern int g_Multiplayer;                                    // 0x9f2188
extern OBJECT *g_Objects;                                    // 0x715900
extern int g_7c656c;                                         // 0x7c656c, the page of the list
// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_7c72cc (*(int *)((char *)&g_Clock + 0x14))         // 0x7c72cc
extern int g_GameType;                                       // 0x9f21a4
extern int g_9f21c0;                                         // 0x9f21c0
extern int g_TeamColor;                                      // 0x9f366c
extern int g_ReportColor2;                                   // 0x9f3674
extern int g_TextColor;                                      // 0x9f3690
extern VIEWPORT g_Viewport;                                  // 0x9f72c0
extern GAMEFONT g_GameFonts[4];                                  // 0x95b9b0
extern int g_Replay;                                         // 0x9f2190
extern int g_9f3710;                                         // 0x9f3710
extern int g_SessionLost;                                    // 0x9f369c
extern int g_7f2c28;                                         // 0x7f2c28
extern unsigned long g_ClientTime0;                          // 0x7c7220
#define g_7c6500 (*(char (*)[0x20])((char *)&g_Net + 0xa702c)) // 0x7c6500, the counts (NETCOUNTS)
#define g_71f4ec NETCLIENT_FIELD(char, 0x18)                 // 0x71f4ec
#define g_71f4ed NETCLIENT_FIELD(char, 0x19)                 // 0x71f4ed
#define g_71f4ee NETCLIENT_FIELD(char, 0x1a)                 // 0x71f4ee
#define g_71f4f0 NETCLIENT_FIELD(unsigned int, 0x1c)         // 0x71f4f0
#define g_71f4f4 NETCLIENT_FIELD(unsigned int, 0x20)         // 0x71f4f4
#define g_71f4e0 NETCLIENT_FIELD(struct QUEUED *, 0x0c)      // 0x71f4e0
extern int g_7c725c;                                         // 0x7c725c
extern int g_DirtyLevel;                                     // 0x9f221c
extern int g_DirtyMode;                                      // 0x9f2220, 0: PRE, 1: POST
extern unsigned short g_7c7246;                              // 0x7c7246
extern int g_Ping;                                           // 0x71f4d0

int g_7c6564;                                                // 0x7c6564
int g_OverlayMode;                                           // 0x7c6568
int g_7c656c;                                                // 0x7c656c, the page of the list
int g_7c6570;                                               // 0x7c6570, the entries of the kill list
KILLENTRY g_Kills[64];                                       // 0x7c6574 (the score list of clientutil.cpp too)
SCORETEAMS g_ScoreTeams;                                     // 0x7c7174
int g_ClientJoined;                                          // 0x7c71c8
int g_GameState2;                                            // 0x7c71e0
int g_GameState3;                                            // 0x7c71e4
int g_GameState4;                                            // 0x7c71e8
int g_GameState1;                                            // 0x7c71ec
int g_7c71f0;                                               // 0x7c71f0
short g_Score1;                                              // 0x7c71f4
int g_Score2;                                                // 0x7c71f8
int g_Score3;                                                // 0x7c71fc
int g_GameEvents;                                            // 0x7c71d8

// The name of the class c of a player.
inline char *ClassName(int c)
{
    switch (c) {
    case 5:
    case 9:
        return MenuText("Overlays", "STROVR_CQB");
    case 6:
    case 10:
        return MenuText("Overlays", "STROVR_MEDIC");
    case 7:
    case 11:
        return MenuText("Overlays", "STROVR_SNIPER");
    case 8:
    case 12:
        return MenuText("Overlays", "STROVR_GUNNER");
    }
    return MenuText("Overlays", "STROVR_UNKNOWN");
}

extern "C++" int g_FlagColor;                                // (its file)
#define g_9f368c (*(int *)((char *)&g_FlagColor))            // 0x9f368c
extern OBJECT *g_7c721c;                                     // 0x7c721c, the flag carrier
// The score of an entry of the score list (in the name field of the kill
// list).
#define KILLSCORE(e) (*(int *)((e)->name + 0x20))

// The line of the score list at y.
#define SCORELINE(view, y, buf) \
    DrawViewText(view, 0x34d, y, 0, buf, &g_GameFonts[1], g_9f368c, 0)
#define SCORELINEF(view, y, buf) \
    DrawViewTextFlags(view, 0x34d, y, 0, buf, &g_GameFonts[1], g_9f368c, 0, 0x100)

// near: the registers and the order of the blocks.
// 0x424490: the score list of the multiplayer game: the count of the
// players, then by the type of the game the scores of the first players
// (with the player when he is not one of them), of the teams (2 or 4),
// the times of the teams or the flags; and the flag carrier.
void DrawScores(VIEWPORT *view)
{
    int y;
    int n;
    int i;
    int mine;
    int t;
    KILLENTRY *e;
    char buf[0x40];
    char text[0x200];

    sprintf(buf, "%s %i", MenuText("Client", "STRCLI04"), g_7c6570);
    SCORELINE(view, 0x177, buf);
    y = 0x18b;
    if (g_GameType == 2) {
        n = g_7c6570;
        if (n > 8)
            n = 8;
        for (i = 0; i < n; i++) {
            sprintf(buf, "%3i %s", KILLSCORE(&g_Kills[i]), g_Kills[i].name);
            SCORELINE(view, y, buf);
            y += 15;
        }
    } else if (g_GameType == 0 || g_GameType == 4 || g_GameType == 9) {
        n = g_7c6570;
        if (n > 8)
            n = 8;
        mine = 0;
        for (i = 0; i < n; i++) {
            e = &g_Kills[i];
            if (&g_Objects[e->obj] == g_PlayerState.player)
                mine = 1;
            if (g_7c6564 & 2)
                sprintf(buf, "%2i:%02i %s", KILLSCORE(e) / 60, KILLSCORE(e) % 60, e->name);
            else
                sprintf(buf, "%3i %s", KILLSCORE(e), e->name);
            SCORELINEF(view, y, buf);
            y += 15;
        }
        if (!mine) {
            for (i = n; i < g_7c6570; i++) {
                if (&g_Objects[g_Kills[i].obj] == g_PlayerState.player) {
                    e = &g_Kills[i];
                    if (g_7c6564 & 2)
                        sprintf(buf, "%2i:%02i %s", KILLSCORE(e) / 60, KILLSCORE(e) % 60, e->name);
                    else
                        sprintf(buf, "%3i %s", KILLSCORE(e), e->name);
                    SCORELINEF(view, y, buf);
                    y += 15;
                    break;
                }
            }
        }
    } else if (g_GameType == 1) {
        sprintf(buf, "%3i %s", g_ScoreTeams.teams[1].a, MenuText("Client", "STRCLI05"));
        SCORELINE(view, 0x18b, buf);
        sprintf(buf, "%3i %s", g_ScoreTeams.teams[2].a, MenuText("Client", "STRCLI06"));
        SCORELINE(view, 0x19a, buf);
        y = 0x1a9;
        if (g_ScoreTeams.count == 4) {
            sprintf(buf, "%3i %s", g_ScoreTeams.teams[3].a, MenuText("Client", "STRCLI17"));
            SCORELINE(view, y, buf);
            sprintf(buf, "%3i %s", g_ScoreTeams.teams[4].a, MenuText("Client", "STRCLI18"));
            SCORELINE(view, 0x1b8, buf);
            y = 0x1c7;
        }
    } else if (g_GameType == 3) {
        t = g_ScoreTeams.teams[1].a;
        if (g_ScoreTeams.teams[1].c)
            sprintf(buf, "%2i:%02i %s (%i)", t / 60, t % 60, MenuText("Client", "STRCLI05"), g_ScoreTeams.teams[1].c);
        else
            sprintf(buf, "%2i:%02i %s", t / 60, t % 60, MenuText("Client", "STRCLI05"));
        SCORELINE(view, 0x18b, buf);
        t = g_ScoreTeams.teams[2].a;
        if (g_ScoreTeams.teams[2].c)
            sprintf(buf, "%2i:%02i %s (%i)", t / 60, t % 60, MenuText("Client", "STRCLI06"), g_ScoreTeams.teams[2].c);
        else
            sprintf(buf, "%2i:%02i %s", t / 60, t % 60, MenuText("Client", "STRCLI06"));
        SCORELINE(view, 0x19a, buf);
        y = 0x1a9;
        if (g_ScoreTeams.count == 4) {
            t = g_ScoreTeams.teams[3].a;
            if (g_ScoreTeams.teams[3].c)
                sprintf(buf, "%2i:%02i %s (%i)", t / 60, t % 60, MenuText("Client", "STRCLI17"), g_ScoreTeams.teams[3].c);
            else
                sprintf(buf, "%2i:%02i %s", t / 60, t % 60, MenuText("Client", "STRCLI17"));
            SCORELINE(view, y, buf);
            t = g_ScoreTeams.teams[4].a;
            if (g_ScoreTeams.teams[4].c)
                sprintf(buf, "%2i:%02i %s (%i)", t / 60, t % 60, MenuText("Client", "STRCLI18"), g_ScoreTeams.teams[4].c);
            else
                sprintf(buf, "%2i:%02i %s", t / 60, t % 60, MenuText("Client", "STRCLI18"));
            SCORELINE(view, 0x1b8, buf);
            y = 0x1c7;
        }
    } else if (g_GameType == 7 || g_GameType == 5) {
        sprintf(buf, "%i %s %i)", g_ScoreTeams.teams[1].a, MenuText("Client", "STRCLI07"), g_ScoreTeams.teams[2].d);
        SCORELINE(view, 0x18b, buf);
        sprintf(buf, "%i %s %i)", g_ScoreTeams.teams[2].a, MenuText("Client", "STRCLI08"), g_ScoreTeams.teams[1].d);
        SCORELINE(view, 0x19a, buf);
        y = 0x1a9;
    } else if (g_GameType == 6) {
        if (g_ScoreTeams.teams[2].d)
            sprintf(buf, "%i %s %i)", g_ScoreTeams.teams[1].a, MenuText("Client", "STRCLI07"), g_ScoreTeams.teams[2].d);
        else
            sprintf(buf, "%i %s %i)", g_ScoreTeams.teams[2].a, MenuText("Client", "STRCLI08"), g_ScoreTeams.teams[1].d);
        SCORELINE(view, 0x18b, buf);
        y = 0x19a;
    } else if (g_GameType == 8) {
        sprintf(buf, "%3i %s", g_ScoreTeams.teams[1].a, MenuText("Client", "STRCLI05"));
        SCORELINE(view, 0x18b, buf);
        sprintf(buf, "%3i %s", g_ScoreTeams.teams[2].a, MenuText("Client", "STRCLI06"));
        SCORELINE(view, 0x19a, buf);
        y = 0x1a9;
        if (g_ScoreTeams.count == 4) {
            sprintf(buf, "%3i %s", g_ScoreTeams.teams[3].a, MenuText("Client", "STRCLI17"));
            SCORELINE(view, y, buf);
            sprintf(buf, "%3i %s", g_ScoreTeams.teams[4].a, MenuText("Client", "STRCLI18"));
            SCORELINE(view, 0x1b8, buf);
            y = 0x1c7;
        }
    }
    if ((g_GameType == 8 || g_GameType == 9) && g_7c721c) {
        sprintf(text, MenuTextDefault("Overlays", "STROVER_FLAGCARRIER", "!FlagCarrier:"));
        strcat(text, "  ");
        strcat(text, (char *)g_7c721c + 0xc8);
        SCORELINEF(view, y, text);
    }
}

// 0x424f70: the kill list: the kills of each player, in two columns by
// side (with the class of the players of our side) or in columns of 16,
// and the ping of each player.
// near: retail keeps the shared call of the class names at the last case
// (the default), we at the first. A default case in the switch, the switch
// written here with a store to cls in each case (both keep the first copy),
// and a key local with one call (a mov to eax in each case) do not give it.
void DrawKillList(void)
{
    char side;
    char *cls;
    int i;
    PLAYER *pl;
    int color;
    int n1;
    int n2;
    int x;
    OBJECT *obj;
    int teams;
    int color0;
    int y;
    int a, b, c1, c2;
    char *key;
    char buf[0x80];
    char ms[0x40];
    char tmp[0x200];

    color0 = g_TextColor;
    pl = 0;
    key = MenuTextDefault("Overlays", "STROVER_KILLLIST", "!Kill List");
    DrawTextBox3(&g_Viewport, 100, 0x44, 0x39c, 0x2bc, key, 0xff);
    sprintf(buf, MenuText("Client", "STRCLI09"));
    sprintf(ms, MenuTextDefault("Client", "MS", "ms"));
    DrawViewText(&g_Viewport, 0x200, 0x78, 0, buf, &g_GameFonts[1], color0, 2);
    teams = 1;
    if (g_GameType == 0 || g_GameType == 4 || g_GameType == 9)
        teams = 0;
    n1 = 0;
    n2 = 0;
    cls = 0;
    for (i = 0; i < g_7c6570; i++) {
        obj = &g_Objects[g_Kills[i].obj];
        if (g_Multiplayer)
            pl = FindPlayerKey(g_PlayerList, (int)obj);
        if (pl && !pl->used)
            pl = 0;
        if (teams) {
            c1 = g_TeamColor;
            c2 = g_ReportColor2;
            b = 2;
            a = 1;
            if (g_9f21c0 > 2 && (g_7c72cc & 0x80)) {
                a = 3;
                b = 4;
                c1 = 0xffffff00;
                c2 = 0xffff027f;
            }
            side = OBJF(obj, char, 0xf6);
            if (side == a) {
                x = 0x82;
                y = (n1 - g_7c656c * 17) * 28 + 0xa0;
                n1++;
                color = c1;
            } else if (side == b) {
                x = 0x200;
                y = (n2 - g_7c656c * 17) * 28 + 0xa0;
                n2++;
                color = c2;
            } else
                continue;
            if (side == OBJF(g_PlayerState.player, char, 0xf6)) {
                cls = ClassName(OBJF(obj, int, 0x244));
            }
        } else {
            x = (i / 16) * 250 + 0x82;
            y = (i % 16 - g_7c656c * 17) * 28 + 0xa0;
            color = color0;
        }
        sprintf(buf, "%02ld #%02ld %s", i + 1, g_Kills[i].kills, g_Kills[i].name);
        if (cls) {
            sprintf(tmp, " (%s)", cls);
            strcat(buf, tmp);
            cls = 0;
        }
        if (pl && pl->unknown24) {
            sprintf(tmp, " [%ld%s]", pl->unknown24, ms);
            strcat(buf, tmp);
        }
        if (y >= 0xa0 && y <= 0x27c)
            DrawViewTextFlags(&g_Viewport, x, y, 0, buf, &g_GameFonts[1], color, 0, 0x100);
    }
}

// 0x425380: the overlay of the multiplayer game: the scores (mode 0) or
// the kill list (mode 1).
void DrawOverlay(int unknown)
{
    if (g_Multiplayer && !g_9f3710) {
        if (g_OverlayMode == 0)
            DrawScores((VIEWPORT *)unknown);
        else if (g_OverlayMode == 1)
            DrawKillList();
    }
}

// 0x4253c0: sends the waiting messages in one packet.
// near: registers (q and next are swapped).
// Tried in the m7 round, without result: the order of the declarations,
// other names for q and next, the test written the other way, next in the
// block of the loop, q set before e.
// Wave 5: retail has a nop after `g_7f2c28 = 0` (`__asm nop`, now in the
// source: the size is exact). Left (first difference at retail 0x425429):
// retail keeps q in esi (pushed before the loop) and next in edi, and
// computes `len + 10` in edx and the room in ecx; ours has q in edi, next
// in esi, the length in ecx and the room in edx. No change from: a `for`,
// a do-while, q set first, a local for the end, for the room or for the
// length, the compare written the other way, `&pkt.data[n]`, `&pkt + 1`,
// int and unsigned casts. A loop on `cur = e; e = e->next` gives q in esi
// but other code for the test.
void SendQueued(void)
{
    unsigned long now;
    PACKET pkt;
    QUEUED *e;
    QUEUED *next;
    char *q;

    if (g_71f4ec || g_SessionLost)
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
    if (SendToHost(&pkt, q - (char *)&pkt) >= 0) {
        CountSent(g_7c6500, q - (char *)&pkt);
        g_ClientTime0 = now;
    }
    if (g_7f2c28) {
        GetTickCount();
        g_7f2c28 = 0;
        __asm nop;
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

    if (seq <= 0 || g_71f4ec || g_SessionLost)
        return;
    GetTickCount();
    pkt.seq = seq;
    q = pkt.data;
    pkt.ack = g_71f4f4;
    for (e = g_71f4e0; e; e = e->next)
        if (e->sent == seq)
            q += PutQueued(q, e->type, e->a, e->b, e->data, e->len);
    if (SendToHost(&pkt, q - (char *)&pkt) >= 0)
        CountSent(g_7c6500, q - (char *)&pkt);
    if (seq == g_71f4f0 + 1 && !g_71f4ee)
        g_71f4f0++;
}

// 0x4255d0: the network work of the client in each frame: the packets
// that the "dirty" test sends again (DIRTYUPSTREAM), the waiting messages.
void ClientNetFrame(void)
{
    unsigned int last = g_71f4f0;
    int n;
    QUEUED *e;
    QUEUED *next;

    if (!g_Replay && !g_7c725c && g_DirtyLevel && !g_DirtyMode) {
        n = g_71f4f0 - g_DirtyLevel;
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
            e->Tick(g_7c7246);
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

    if (g_71f4ec || g_SessionLost)
        return;
    pkt.ack = g_71f4f4;
    pkt.seq = 0;
    all = 0;
    q = pkt.data;
    if (mode == 2)
        all = 1;
    n = ListMissing(ids, 32, &g_Net, &g_ClientFiles, all);
    for (i = 0; i < n; i++)
        PutInt(q, (char *)&pkt + sizeof(pkt), ids[i]);
    if (SendToHost(&pkt, q - (char *)&pkt) >= 0)
        CountSent(g_7c6500, q - (char *)&pkt);
}

// 0x425750
int GetScore1(void)
{
    if (g_Replay)
        return HostUnknownB4();
    return g_Score1;
}

// 0x425770
unsigned short GetScore2(void)
{
    if (g_Replay)
        return HostHealth();
    return g_Score2;
}

// 0x425790
unsigned short GetScore3(void)
{
    if (g_Replay)
        return HostUnknownE4();
    return g_Score3;
}

// 0x4257b0
int GetState1(void)
{
    if (!g_Multiplayer)
        return 0;
    if (g_Replay)
        return HostUnknown74();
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
        return HostUnknown78();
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
        return Get9dae04();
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
        ToggleOverlayMenu();
    }
}
