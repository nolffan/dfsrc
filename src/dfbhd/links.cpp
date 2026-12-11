// links.cpp -- a class of two lists that grow: entries of three ints
// (found by their first two) and entries of five ints.
// Reconstructed for dfsrc from dfbhd.exe (0x4c54c0..0x4c5e90). The name
// of the file is ours; its boundary with scan.cpp is not proven.

#include <stdlib.h>
#include <string.h>
#include "game.h"

// The .bss of this object (0x9e4798..0x9f22a8, the table of the
// translation units). Most of it is the state of the game and its
// settings. The size of an array that no code reads to its end comes from
// the address of the next global; it is not known.
int g_LossIn;                                                // 0x9ed624, the percentage of the lost messages (netmsg.cpp)
int g_LossOut;                                               // 0x9ed628
int g_CheckTurn;                                             // 0x9ed62c (server.cpp)
int g_DoorNext;                                              // 0x9ed648 (psp.cpp)
char g_ServerName[0x20];                                     // 0x9ed6b8 (gameloop.cpp)
int g_ShotNumber;                                            // 0x9ed6d8
char g_StateData3[0x800];                                    // 0x9ed6dc (netmsg.cpp)
int g_LoadLines;                                             // 0x9ededc (gameloop.cpp)
char g_ServerMission[0x40];                                  // 0x9edee0
// 0x9f1f28..0x9f325c: one block of 0x1334 bytes that autores.bin keeps
// (mnumain.cpp). It continues in gameloop.cpp's .bss: thus it is not
// one structure here.
char g_PlayerName[0x10];                                     // 0x9f1f28 (chardefs.cpp, mnumain.cpp)
int g_Player9f1f38;                                          // 0x9f1f38 (chardefs.cpp)
int g_Player9f1f3c;                                          // 0x9f1f3c
char g_9f1f62[0x62];                                         // 0x9f1f62, the name of the mission or the map
int g_9f1fc4;                                                // 0x9f1fc4
char g_Unknown9f1fe8[0x20];                                  // 0x9f1fe8
char g_SessionName[0x20];                                    // 0x9f2008
char g_9f2028[0x74];                                         // 0x9f2028, the password of the game; size not known
int g_Unknown9f209c;                                         // 0x9f209c (gameloop.cpp)
int g_Unknown9f20a0;                                         // 0x9f20a0
int g_Unknown9f20b4;                                         // 0x9f20b4 (polytrnmp.cpp, tiles.cpp)
int g_Unknown9f20b8;                                         // 0x9f20b8, a detail setting (hull.cpp, render.cpp)
int g_Unknown9f20bc;                                         // 0x9f20bc, a detail setting (gameloop.cpp, ocean.cpp)
int g_Detail;                                                // 0x9f20c0 (render.cpp)
int g_ShadowDetail;                                          // 0x9f20c4 (bms.cpp, shadow.cpp, tiles.cpp)
int g_Unknown9f20c8;                                         // 0x9f20c8, the detail of the particles (cinema.cpp)
int g_TerrainHigh;                                           // 0x9f20d0 (tiles.cpp)
int g_9f20d4;                                                // 0x9f20d4 (render.cpp)
int g_9f20dc;                                                // 0x9f20dc (mnumain.cpp)
int g_9f20e0;                                                // 0x9f20e0
int g_JoyOn;                                                 // 0x9f20f0 (pilot.h)
int g_InvertAxis1;                                           // 0x9f20f4
int g_9f20f8;                                                // 0x9f20f8 (mnumain.cpp)
int g_InvertAxis2;                                           // 0x9f20fc
int g_9f2100;                                                // 0x9f2100 (mnumain.cpp)
int g_InvertAxis3;                                           // 0x9f2104
int g_9f210c;                                                // 0x9f210c (mnumain.cpp)
int g_9f2110;                                                // 0x9f2110
int g_9f2114;                                                // 0x9f2114
int g_ApiRegistered;                                         // 0x9f2118 (startup.h)
int g_Unknown9f211c;                                         // 0x9f211c (gameloop.cpp)
int g_Unknown9f2124;                                         // 0x9f2124, a bit number (hud.cpp)
int g_9f2128;                                                // 0x9f2128 (shaders.cpp)
int g_9f212c;                                                // 0x9f212c
int g_9f2134;                                                // 0x9f2134, the camera of the vehicle (startup.h: main.cpp, menus.cpp)
int g_DialogVolume;                                          // 0x9f2138 (dbf.cpp)
int g_SoundVolume;                                           // 0x9f213c
int g_Player9f2148;                                          // 0x9f2148 (chardefs.cpp)
unsigned char g_9f2150;                                      // 0x9f2150, the character (gameloop.cpp; client.cpp reads an int)
int g_OptionNoFlags;                                         // 0x9f2154 (client.cpp, srvgame.cpp)
int g_OptionNoRecoil;                                        // 0x9f2158
int g_OptionNoXhair;                                         // 0x9f215c
int g_OptionNoScope;                                         // 0x9f2160
int g_9f2170;                                                // 0x9f2170 (helicopter.cpp)
int g_9f217c;                                                // 0x9f217c, -1: easy, 1: hard
int g_AutoReload;                                            // 0x9f2184 (weapon.cpp)
int g_Multiplayer;                                           // 0x9f2188
int g_9f218c;                                                // 0x9f218c, 1: the server
int g_Replay;                                                // 0x9f2190
int g_9f2194;                                                // 0x9f2194, 0: a dedicated server; also the sounds are on
int g_MaxPlayers;                                            // 0x9f2198
int g_9f219c;                                                // 0x9f219c, the kind of the session
int g_9f21a0;                                                // 0x9f21a0
int g_GameType;                                              // 0x9f21a4
int g_9f21a8;                                                // 0x9f21a8 (server.cpp)
int g_9f21ac;                                                // 0x9f21ac
int g_9f21b4;                                                // 0x9f21b4
int g_9f21b8;                                                // 0x9f21b8
int g_9f21bc;                                                // 0x9f21bc
int g_9f21c0;                                                // 0x9f21c0 (clientovr.cpp)
int g_9f21d0;                                                // 0x9f21d0, the time of the game (minutes)
int g_9f21d4;                                                // 0x9f21d4
int g_9f21d8;                                                // 0x9f21d8
int g_FlagReturn;                                            // 0x9f21e4 (objtype.cpp, savegame.cpp)
char g_9f21e8;                                               // 0x9f21e8 (srvgame.cpp)
int g_9f21f8;                                                // 0x9f21f8, the PUBPCID check is on
int g_MinPing;                                               // 0x9f220c (server.cpp)
int g_MinPingOn;                                             // 0x9f2210
int g_MaxPing;                                               // 0x9f2214
int g_MaxPingOn;                                             // 0x9f2218
int g_DirtyLevel;                                            // 0x9f221c (clientcmd.cpp, clientovr.cpp)
int g_DirtyMode;                                             // 0x9f2220, 0: PRE, 1: POST
char g_CustomText[0x80];                                     // 0x9f2224 (gameloop.cpp); size not known (0x84 to the end of the .bss)

// 0x4c54c0: the constructor.
CLINKS::CLINKS()
{
    memset(this, 0, sizeof(*this));
    Reset();
}

// 0x4c5520: frees the two lists.
void CLINKS::Free(void)
{
    Resize(0);
    Resize2(0);
}

// 0x4c5540: the destructor.
CLINKS::~CLINKS()
{
    Reset();
}

// 0x4c5590: gives the first list room for n entries; -1 when there is no
// memory.
int CLINKS::Resize(int n)
{
    LINK *p;
    LINK *old;

    if (n < 0)
        return -1;
    if (max == n)
        return 0;
    if (!n) {
        if (links)
            free(links);
        links = 0;
        max = 0;
        return 0;
    }
    p = (LINK *)malloc(n * sizeof(LINK));
    if (!p)
        return -1;
    old = links;
    if (old) {
        if (n <= max) {
            if (n > 0)
                memcpy(p, old, n * sizeof(LINK));
        } else {
            memcpy(p, old, max * sizeof(LINK));
            memset(p + max, 0, (n - max) * sizeof(LINK));
        }
        free(links);
    } else
        memset(p, 0, n * sizeof(LINK));
    links = p;
    max = n;
    if (count > n)
        count = n;
    return 0;
}

// 0x4c56d0: the entry of a and b (a new one with the value c).
LINK *CLINKS::Add(int a, int b, int c)
{
    LINK *link;

    link = Find(a, b);
    if (link)
        return link;
    if (count == max && Resize(max + grow) < 0)
        return 0;
    link = &links[count++];
    memset(link, 0, sizeof(LINK));
    link->a = a;
    link->b = b;
    link->value = c;
    return link;
}

// 0x4c5750: gives the second list room for n entries; -1 when there is
// no memory.
int CLINKS::Resize2(int n)
{
    LINK2 *p;
    LINK2 *old;

    if (n < 0)
        return -1;
    if (max2 == n)
        return 0;
    if (!n) {
        if (links2)
            free(links2);
        links2 = 0;
        max2 = 0;
        return 0;
    }
    p = (LINK2 *)malloc(n * sizeof(LINK2));
    if (!p)
        return -1;
    old = links2;
    if (old) {
        if (n <= max2) {
            if (n > 0)
                memcpy(p, old, n * sizeof(LINK2));
        } else {
            memcpy(p, old, max2 * sizeof(LINK2));
            memset(p + max2, 0, (n - max2) * sizeof(LINK2));
        }
        free(links2);
    } else
        memset(p, 0, n * sizeof(LINK2));
    links2 = p;
    max2 = n;
    if (count2 > n)
        count2 = n;
    return 0;
}

extern "C" {
// server.h declares the four flags as char; retail pushes the whole counts.
int BuildObjFlags(char *buf, int size, OBJECT *obj, int a, int b, int c, int d); // 0x49f920 (server.cpp)
int ServerSend(int type, int flags, int retries, void *data, int len); // 0x49fcd0 (server.cpp)
// server.h declares two arguments; retail gives three (0x4c5a46).
void ServerSetSide(OBJECT *obj, int side, int a);            // 0x4b1920
void UnitScore(OBJECT *obj, int a);                          // 0x4b1a00 (server.h: OBJECT *)
void ServerFlagEvent(OBJECT *flag, int how, int a);          // 0x4afd70 (server.h: OBJECT *)
void ServerFlagCaptured(OBJECT *flag, int a);                // 0x4afe00 (server.h: OBJECT *)
}
// The message of the server (server.h's MSGBUF).
struct LINKMSG {
    char data[0x400];
    int len;                                    // +0x400
};
struct MSGBUF;
extern MSGBUF g_ServerMsg;                                   // 0x9e47b0 (server.cpp)
#define g_LinkMsg (*(LINKMSG *)&g_ServerMsg)                   // as this file sees it
extern int g_SendFlags;                                      // 0x9e4798 (server.cpp)
extern "C" unsigned int g_Unknown9f22a8;                     // 0x9f22a8: the frames of a capture (not defined yet)

// 0x4c5890: the frame of the zones of the flags (the server): the second
// list holds the objects that a side captures (key, side, count to
// limit); the first one, the objects and the sides in their zones in
// this frame. A capture that goes to its limit changes the side of the
// object. A retail bug: without a capture time (0x9f22a8) the capture
// gives the value of a stale entry of the second list (l2) to
// ServerFlagCaptured.
// near: registers and stack slots (retail keeps the index of the second
// list beside its offset).
void CLINKS::Update(void)
{
    LINK2 *l2;
    int i;
    OBJECT *obj;
    int b;
    int side;
    LINK *link;
    unsigned int limit;
    int value;
    int changed;

    for (i = 0; i < count2;) {
        l2 = &links2[i];
        obj = (OBJECT *)l2->key;
        b = l2->b;
        side = obj->side;
        link = FindOther((int)obj, b);
        if (link) {
            l2->b = link->b;
            l2->count = 0;
            g_SendFlags = 4;
            g_LinkMsg.len = BuildObjFlags(g_LinkMsg.data, 0x400, obj, side, link->b, 0, 0);
            ServerSend(0x50, 1, -1, &g_LinkMsg, g_LinkMsg.len);
            i++;
            continue;
        }
        if (++l2->count < l2->limit) {
            g_SendFlags = 4;
            g_LinkMsg.len = BuildObjFlags(g_LinkMsg.data, 0x400, obj, side, b, l2->count, l2->limit);
            ServerSend(0x50, 1, -1, &g_LinkMsg, g_LinkMsg.len);
            Remove((int)obj);
            i++;
        } else {
            g_SendFlags = 4;
            g_LinkMsg.len = BuildObjFlags(g_LinkMsg.data, 0x400, obj, side, b, l2->count, l2->limit);
            ServerSend(0x50, 1, -1, &g_LinkMsg, g_LinkMsg.len);
            ServerSetSide(obj, b, l2->unknown10);
            UnitScore(obj, l2->unknown10);
            ServerFlagCaptured(obj, l2->unknown10);
            Remove((int)obj);
            Remove2((int)obj);
        }
    }
    while (count) {
        link = links;
        obj = (OBJECT *)link->a;
        b = link->b;
        side = obj->side;
        if (Find((int)obj, side)) {
            Remove((int)obj);
            continue;
        }
        if (!FindOther((int)obj, b)) {
            if (g_Unknown9f22a8) {
                if (obj->side)
                    ServerSetSide(obj, 0, link->value);
                UnitScore(obj, link->value);
                l2 = Find2((int)obj);
                if (l2) {
                    value = link->value;
                    if (l2->unknown10 != value) {
                        changed = 1;
                        l2->unknown10 = value;
                    } else
                        changed = 0;
                } else {
                    value = link->value;
                    limit = g_Unknown9f22a8;
                    l2 = Add2((int)obj, b, limit, value);
                    changed = 1;
                }
                if (l2 && changed) {
                    g_SendFlags = 4;
                    g_LinkMsg.len = BuildObjFlags(g_LinkMsg.data, 0x400, obj, side, b, l2->count, l2->limit);
                    ServerSend(0x50, 1, -1, &g_LinkMsg, g_LinkMsg.len);
                    ServerFlagEvent(obj, b, l2->unknown10);
                }
            } else {
                if (obj->side) {
                    ServerSetSide(obj, 0, link->value);
                    UnitScore(obj, link->value);
                }
                ServerSetSide(obj, b, link->value);
                UnitScore(obj, link->value);
                ServerFlagCaptured(obj, l2->unknown10);
            }
        }
        Remove((int)obj);
    }
}
