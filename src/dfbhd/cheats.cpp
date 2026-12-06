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
#include "sky.h"

extern "C" {
void GetIdList(int **list, unsigned int *count);             // 0x514d40
void ServerKick(int id);                                     // 0x4a8120
}

// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_7c72cc (*(int *)((char *)&g_Clock + 0x14))         // 0x7c72cc

int g_9e0660;                                                // 0x9e0660, the mean of g_MI (netmsg.cpp clears it)

// The values of the quality of the server (MI1..MI3 of ServerReport) of
// the last five frames. One structure: a store to an entry makes VC6 read
// the index again, and the sums address the three arrays from one pointer
// (UpdateServerMI 0x4b40b0, ServerReport 0x4ad230).
struct MIVALUES {
    unsigned int mi1[5];                        // +0x00 (0x9e0664), from the frame time
    unsigned int mi2[5];                        // +0x14 (0x9e0678), from the pings
    unsigned int mi3[5];                        // +0x28 (0x9e068c), from the acknowledgements
    int index;                                  // +0x3c (0x9e06a0), the entry that is written next
};
MIVALUES g_MI;                                               // 0x9e0664

extern "C" {
void Error(char *message);                                   // 0x4c5ee0
void ServerLogLine(char *text);                              // 0x499080 (serverlog.cpp)
}
extern int g_9f52a4;                                         // 0x9f52a4 (gameloop.cpp), the sum of the detail map
extern int g_9f52a8;                                         // 0x9f52a8 (gameloop.cpp), the sum of the colour map
extern int g_ColorMapSum;                                    // 0x9f52ac (gameloop.cpp)
extern int g_9f52b0;                                         // 0x9f52b0 (gameloop.cpp)
extern int g_9f52b4;                                         // 0x9f52b4 (gameloop.cpp), the sum of the file
extern int g_CountMarked;                                    // 0x9ed60c (units.cpp)
extern int g_9ed618;                                         // 0x9ed618 (srvgame.cpp)

// The player pl cheated: a line (fmt, its name) to log, the cheat of the
// kind (a, b), then the kick; the client is told why. (A macro: retail
// repeats the code in full.)
#define CHEATKICK(pl, log, fmt, kind, a, b) { \
    int id; \
    sprintf(buf, fmt, (pl)->name); \
    log(buf); \
    id = (pl)->id; \
    ServerCheat(id, kind, a, b); \
    ServerKick(id); \
    if ((pl) && (pl)->used && !(pl)->bot && !(pl)->unknownade09) \
        ext_Call((pl)->netconn, kind, 0); \
}

// 0x4b3700: the report of the client of the player pl on its world (the
// message msg, 0x20 ints from its sequence number): each value that is not
// the server's kicks the player.
void CheckCheats(SVRPLAYER *pl, char *msg)
{
    int seq, interesting, imposter, water, f4, f5, water2, fogmode;
    int fogdist, fogdistwant, sky, fov, fogmax, fogabc, skyac0, skyac4;
    int terrain, f17, detail, colormap, terrain2, file, f22, f23;
    int curie2, curie1, curie4, curie3, marked, f29, f30, itemdef;
    char buf[0x80];

    seq = MSGREAD(msg, int);
    interesting = MSGREAD(msg, int);
    imposter = MSGREAD(msg, int);
    water = MSGREAD(msg, int);
    f4 = MSGREAD(msg, int);
    f5 = MSGREAD(msg, int);
    water2 = MSGREAD(msg, int);
    fogmode = MSGREAD(msg, int);
    fogdist = MSGREAD(msg, int);
    fogdistwant = MSGREAD(msg, int);
    sky = MSGREAD(msg, int);
    fov = MSGREAD(msg, int);
    fogmax = MSGREAD(msg, int);
    fogabc = MSGREAD(msg, int);
    skyac0 = MSGREAD(msg, int);
    skyac4 = MSGREAD(msg, int);
    terrain = MSGREAD(msg, int);
    f17 = MSGREAD(msg, int);
    detail = MSGREAD(msg, int);
    colormap = MSGREAD(msg, int);
    terrain2 = MSGREAD(msg, int);
    file = MSGREAD(msg, int);
    f22 = MSGREAD(msg, int);
    f23 = MSGREAD(msg, int);
    curie1 = MSGREAD(msg, int);
    curie2 = MSGREAD(msg, int);
    curie3 = MSGREAD(msg, int);
    curie4 = MSGREAD(msg, int);
    marked = MSGREAD(msg, int);
    f29 = MSGREAD(msg, int);
    f30 = MSGREAD(msg, int);
    itemdef = MSGREAD(msg, int);
    MSGTRACE(msg);
    if ((unsigned)pl->unknownaf2b0 >= (unsigned)seq)
        return;
    pl->unknownaf2ac = 0;
    pl->unknownaf2b0 = seq;
    if (interesting)
        CHEATKICK(pl, Error, "Interesting: Player:%s", 0x1a, 0, 0);
    if (imposter && !pl->unknownade09)
        CHEATKICK(pl, Error, "Imposter!!!: Player:%s", 0x1f, 0, 0);
    if (g_Sky.fogdistmax == 0x4000000) {
        if (g_Sky.fogmode != fogmode || g_Sky.fogdist != fogdist || g_Sky.fogdistwant != fogdistwant
            || fogmax > 0x4000000 || g_Sky.unknownabc != fogabc)
            CHEATKICK(pl, Error, "Fog!!!: Player:%s", 0xf, 0, 0);
    } else {
        if (g_Sky.fogmode != fogmode || g_Sky.fogdist != fogdist || g_Sky.fogdistwant != fogdistwant
            || fogmax > 0x4000000 || g_Sky.unknownabc != fogabc)
            CHEATKICK(pl, Error, "Fog!!!: Player:%s", 0xf, 0, 0);
    }
    if (g_Sky.water != water || g_Sky.unknown254 != water2)
        CHEATKICK(pl, Error, "Water!!!: Player:%s", 0xd, 0, 0);
    if (g_Sky.unknown280 != sky || g_Sky.fov != fov || g_Sky.unknownac0 != skyac0 || g_Sky.unknownac4 != skyac4)
        CHEATKICK(pl, Error, "Sky!!!: Player:%s", 0xe, 0, 0);
    if (terrain != g_9f52a8)
        CHEATKICK(pl, Error, "Terrain!!!: Player:%s", 8, 0, 0);
    if (detail != g_9f52a4)
        CHEATKICK(pl, Error, "Terrain!!!: Player:%s", 0xb, 0, 0);
    if (colormap != g_ColorMapSum)
        CHEATKICK(pl, Error, "Terrain!!!: Player:%s", 10, 0, 0);
    if (terrain2 != g_9f52b0)
        CHEATKICK(pl, Error, "Terrain!!!: Player:%s", 0xc, 0, 0);
    if (file != g_9f52b4)
        CHEATKICK(pl, Error, "Terrain!!!: Player:%s", 0x21, 0, 0);
    if (curie4 > curie3)
        CHEATKICK(pl, ServerLogLine, "Marie Curie: Player:%s ", 0x23, 0, 0);
    if (curie2 > curie1)
        CHEATKICK(pl, Error, "Marie Curie: Player:%s ", 0x23, 0, 0);
    if (marked > (g_CountMarked >> 1) + 1 + g_CountMarked)
        CHEATKICK(pl, Error, "Marie Curie: Player:%s ", 0x23, 0, 0);
    if (itemdef != g_9ed618)
        CHEATKICK(pl, Error, "ItemDef Mod: Player:%s ", 0x24, itemdef, g_9ed618);
}

// 0x4b3fc0: the CRCs that the player pl sends (at most 50, from the
// number msg[0]) against those of the server.
// near: retail's frame has 0x18 bytes (three dwords that no instruction
// uses) and p at -0xc; ours has 0x8 bytes and puts p in the slot of pl
// (other registers follow). Tried: MSGTRACE after the reads, a dead
// array; the reads are retail's (MSGREADU in the loop).
void CheckCrcs(SVRPLAYER *pl, char *msg)
{
    int *crcs;
    unsigned int n;
    unsigned int i;
    unsigned int k;
    int crc;
    int v;
    int id;
    char *p;

    GetIdList(&crcs, &n);
    i = *(unsigned int *)msg;
    p = msg + 4;
    if (i < n) {
        for (k = 0; k < 50; k++, i++) {
            if (i >= n) {
                pl->crctime = g_7c72cc;
                return;
            }
            crc = crcs[i];
            v = MSGREADU(p, int);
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

extern int g_Multiplayer;                                    // 0x9f2188 (links.cpp)
extern int g_Replay;                                         // 0x9f2190 (links.cpp)
extern int g_9fb3d8;                                         // 0x9fb3d8 (gameloop.cpp), a mission is loading
extern int g_9f3710;                                         // 0x9f3710 (gameloop.cpp)
extern int g_9dae04;                                         // 0x9dae04 (srvgame.cpp)
extern unsigned int g_a033a8;                                // 0xa033a8 (dbf.cpp), the frames in 16000 units

// 0x4b40b0: the three values of the quality of the server (MI1..MI3 of
// ServerReport) for this frame: MI1 from the frame time, MI2 from the
// pings, MI3 from the acknowledgements of the players. g_9e0660 is the
// mean of the three over the last five frames.
void UpdateServerMI(void)
{
    unsigned int pingsum = 0;
    unsigned int i = 0;
    unsigned int s1 = 0;
    unsigned int s2 = 0;
    unsigned int s3 = 0;
    unsigned int n = 0;
    unsigned int acks = 0;
    unsigned int sum;
    unsigned int k;
    int v;
    unsigned int u;
    float r;
    SVRPLAYER *pl;

    if (!g_Multiplayer || !g_Replay)
        return;
    if (g_9fb3d8 || g_9f3710 || g_9dae04) {
        g_9e0660 = 0;
        g_MI.index = 0;
        memset(g_MI.mi1, 0, sizeof(g_MI.mi1));
        memset(g_MI.mi2, 0, sizeof(g_MI.mi2));
        memset(g_MI.mi3, 0, sizeof(g_MI.mi3));
        return;
    }
    if (++g_MI.index >= 5)
        g_MI.index = 0;
    v = g_a033a8;
    if (v > 16)
        v = 16;
    v = 256 - (v << 4);
    if (v < 1)
        v = 1;
    else if (v > 255)
        v = 255;
    g_MI.mi1[g_MI.index] = v;
    for (pl = g_Server->players; i < (unsigned int)g_Server->count; pl++, i++) {
        if (pl->used && !pl->bot && !pl->unknownade0b && pl->unknown8c >= 0x744) {
            acks += pl->acks;
            n++;
            pl->acks = 0;
            sum = 0;
            for (k = 0; k < 10; k++)
                sum += pl->pings[k];
            pingsum += sum / 10;
        }
    }
    if (!n) {
        g_MI.mi2[g_MI.index] = 0;
        g_MI.mi3[g_MI.index] = 0;
    } else {
        u = pingsum / n;
        if (u < 201)
            u = 201;
        u -= 200;
        if (u > 800)
            u = 800;
        u = u * 255 / 800;
        if (u < 1)
            u = 1;
        g_MI.mi2[g_MI.index] = u;
        r = (float)acks / n;
        if (r > 2.0f)
            r = 2.0f;
        u = (unsigned int)(0.5f * (r * 255.0f));
        if (u < 1)
            u = 1;
        g_MI.mi3[g_MI.index] = u;
    }
    for (k = 0; k < 5; k++) {
        s1 += g_MI.mi1[k];
        s2 += g_MI.mi2[k];
        s3 += g_MI.mi3[k];
    }
    g_9e0660 = (s3 / 5 + s2 / 5 + s1 / 5) / 3;
}
