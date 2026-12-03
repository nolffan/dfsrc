// cheats.cpp -- the checks of the players against cheats: the item
// definitions ("ItemDef Mod"), the CRCs of the definitions that a client
// sends.
// Reconstructed for dfsrc from dfbhd.exe (0x4b3700..0x4b4380). The name
// of the file is ours.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "nlib.h"
#include "server.h"

extern "C" {
void GetIdList(int **list, unsigned int *count);             // 0x514d40
void ServerKick(int id);                                     // 0x4a8120
}

// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_7c72cc (*(int *)((char *)&g_Clock + 0x14))         // 0x7c72cc

int g_9e0660;                                                // 0x9e0660 (netmsg.cpp clears it)

// 0x4b3fc0: the CRCs that the player pl sends (at most 50, from the
// number msg[0]) against those of the server.
void CheckCrcs(SVRPLAYER *pl, char *msg)
{
    int *crcs;
    unsigned int n;
    unsigned int i;
    unsigned int k;
    int crc;
    int v;
    int id;

    GetIdList(&crcs, &n);
    i = *(unsigned int *)msg;
    msg += 4;
    if (i < n) {
        for (k = 0; k < 50; k++, i++) {
            if (i >= n) {
                pl->crctime = g_7c72cc;
                return;
            }
            crc = crcs[i];
            v = MSGREAD(msg, int);
            if (v != crc) {
                id = pl->id;
                ServerCheat(id, 0x20, crc, v);
                ServerKick(id);
                if (pl && pl->used && !pl->bot && !pl->unknownade09)
                    ext_Call(pl->netconn, 0x20, 0);
            }
        }
        pl->crctime = g_7c72cc;
        return;
    }
    pl->crctime = g_7c72cc;
}
