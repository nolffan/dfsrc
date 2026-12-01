// serverstat.cpp -- the state of the server for the browser and the
// reports: the game server key ("GameServerBaffleKey"), the players in
// each team, the punt log (punt.log), the cheats that the server finds.
// Reconstructed for dfsrc from dfbhd.exe (0x4ad230..0x4afa70). The name
// of the file is ours.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "game.h"
#include "server.h"

extern int g_9f21a4;                                         // 0x9f21a4, the kind of the game
extern SVRTEAM g_Teams[70];                                  // 0x9e06b8
extern char *g_PuntReasons[];                                // 0x63df3c

PUNT g_Punts[256];                                           // 0x9e4bb8

// A record of an event that the server keeps for its players (0x2c
// bytes; 256 at 0x9dae20; BuildRecord sends 0x29 bytes of it).
struct EVENTREC {
    int time;                                   // +0x00
    int obj;                                    // +0x04, the number + 1 of its object (0: none)
    char unknown08[0x2c - 0x08];
};

extern EVENTREC g_EventRecs[256];                            // 0x9dae20
extern int g_NumEventRecs;                                   // 0x9dda20
extern void *g_9ed5fc;                                       // 0x9ed5fc, a SORTLIST (srvgame.cpp)
extern int g_9ed5e8;                                         // 0x9ed5e8

extern "C" {
SORTLIST *NewSortList(int max);                              // 0x4bd200 (sortlist.cpp)
void FreeSortList(void **list);                              // 0x4bd260 (sortlist.cpp)
int Unknown4a33d0(EVENTREC *r, SVRPLAYER *pl);               // 0x4a33d0 (srvgame.cpp)
void ServerSendEvents(SVRPLAYER *pl);
}

// 0x4af590: the events since the last call that are not of the soldier
// of the player pl, at most 12, the most important first (message 3).
void ServerSendEvents(SVRPLAYER *pl)
{
    EVENTREC *r;
    SORTENTRY *e;
    int n;
    int i;

    if (!pl->unknownaee34)
        return;
    if (g_9ed5fc && ((SORTLIST *)g_9ed5fc)->max < 0x100)
        FreeSortList(&g_9ed5fc);
    if (!g_9ed5fc) {
        g_9ed5fc = NewSortList(0x100);
        if (!g_9ed5fc)
            return;
    } else
        ((SORTLIST *)g_9ed5fc)->Clear();
    for (n = g_NumEventRecs, r = g_EventRecs; n > 0; n--, r++)
        if (r->time > pl->unknownaee34) {
            if (!r->obj || &g_Objects[r->obj - 1] != pl->obj)
                ((SORTLIST *)g_9ed5fc)->Add(Unknown4a33d0(r, pl), (int)r, 0, 0);
        } else
            __asm nop;
    ((SORTLIST *)g_9ed5fc)->SortDown();
    if (((SORTLIST *)g_9ed5fc)->count > 0)
        for (i = 0, e = ((SORTLIST *)g_9ed5fc)->entries; i < ((SORTLIST *)g_9ed5fc)->count; i++, e++) {
            char *rec;

            if (i >= 12)
                break;
            rec = (char *)e->a;
            if (e->key < 0)
                break;
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            g_ServerMsg.len = BuildRecord(g_ServerMsg.data, sizeof(g_ServerMsg.data), rec);
            ServerSend(3, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
        }
    pl->unknownaee34 = g_9ed5e8;
}

// 0x4af6e0: counts the players in the game of each team.
void CountTeams(void)
{
    SVRPLAYER *pl;
    SVRTEAM *t;
    int i;

    if (!g_9f21a4 || g_9f21a4 == 4 || g_9f21a4 == 9)
        return;
    for (i = 70, t = g_Teams; i; i--, t++)
        t->count = 0;
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
        if (pl->used && pl->state == 8 && pl->obj) {
            t = &g_Teams[pl->team];
            if (!(pl->obj->flags & 4) && (pl->unknown68d0 & 1))
                t->count++;
        }
}

// 0x4af9b0: writes the punts to punt.log.
void WritePuntLog(void)
{
    FILE *f;
    unsigned int ip;
    int i;

    f = fopen("punt.log", "w");
    if (!f)
        return;
    for (i = 0; i < 256; i++) {
        if (!g_Punts[i].reason)
            continue;
        ip = g_Punts[i].ip;
        fprintf(f, "Player %s(%d.%d.%d.%d) was punted from mission %s for %s on %s", g_Punts[i].name,
                ip & 0xff, (ip >> 8) & 0xff, ((unsigned char *)&ip)[2], ip >> 24, g_Punts[i].mission,
                g_PuntReasons[g_Punts[i].reason], asctime(localtime(&g_Punts[i].time)));
        fprintf(f, "Player CRC = %X, Server CRC = %X, Filename = %s\n\n", g_Punts[i].crc,
                g_Punts[i].servercrc, g_Punts[i].file);
    }
    fclose(f);
}
