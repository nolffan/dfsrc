// farp.cpp -- the FARP (the forward arming and refuelling point of the
// helicopters): the rearm points of farppos.def, the rearm of the bays
// (Hellfirecount, Stingercount), the shared file mapping of the FARP.
// Reconstructed for dfsrc from dfbhd.exe (0x446f60..0x449870).

#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "dialog.h"
#include "tokfile.h"
#include "client.h"
#include "player.h"
#include "vehicle.h"
#include "vecmath.h"

// The file mapping of the FARP.
struct FARPMAP {
    void *view;                                 // +0x00
    HANDLE handle;                              // +0x04
};

extern int g_GameType;                                       // 0x9f21a4
// The FARP options: fields of g_ServerInfo (client.h).
#define g_71e4f0 (*(char *)&g_ServerInfo.aircfg[0])           // 0x71e4f0
#define g_71e4f1 (*(char *)&g_ServerInfo.aircfg[1])           // 0x71e4f1
extern int g_RefuelSound;                                    // 0xa02018

OBJECT *g_FarpObject;                                        // 0x817340
int g_FarpDef;                                               // 0x817640
int g_817644;                                                // 0x817644
int g_817648;                                                // 0x817648
FARPMAP *g_FarpMap;                                          // 0x817654
int g_817650;                                                // 0x817650
FFSTATE g_FFState;                                           // 0x817658
FFSTATE *g_817684;                                           // 0x817684, its copy in the file mapping
int g_817688;                                                // 0x817688
// The name of the file mapping of the FARPs (main.cpp uses the
// pointers that follow it, 0x626c84..0x626c94: the version and the
// texts of the demo and of the virtual memory).
char *g_626c80 = "Delta Force";                              // 0x626c80
char *g_626c84 = "539";                                      // 0x626c84
char *g_626c88 = "Delta Force, ";                            // 0x626c88
char *g_DemoExpired = "This Demo version has expired.";      // 0x626c8c
char *g_SwapWarning = "Warning:  Your Windows Virtual Memory swap file is less than the minimum recommended size of 140Mb\r\n"
    "You may have to reduce video detail settings in the game in order to play the game.\r\n"
    "Please refer to the README.TXT for more information."; // 0x626c90 (main.cpp)
char *g_SwapCaption = "Delta Force";                         // 0x626c94 (main.cpp)
extern "C" unsigned char g_CmdFilter;      // 0x872398 (overlay.cpp)
char g_FarpNames[9][13];                                     // 0x8175c8
int g_FarpModels[9][3];                                      // 0x81755c

int ParseFarp(TOKENS *tokens, int line);                     // 0x448e70
extern "C" {
int FreeBay(OBJECT *obj);                                    // 0x43ad90
void ClearBay(OBJECT *obj, int bay);                         // 0x43ade0
int FindBayWeapon(OBJECT *obj, unsigned int weapon);         // 0x43ae00
int SetBay(OBJECT *obj, int weapon, int bay);                // 0x43ae40
void RearmHeli(OBJECT *obj);                                 // 0x43b080
int LoadBays(OBJECT *obj, int *bays);                        // 0x43b190
void SetHeliFlag10(OBJECT *obj);                             // 0x43b1f0
int GetState4(void);                                         // 0x425830
}

extern MSGBUF g_Msg;                                         // 0x71e0b8
int g_FarpBays[8];                                           // 0x817360

extern "C" {
int BuildObjState(char *buf, int size, OBJECT *obj, int a);  // 0x422e70
void NetSend(int type, int a, int to, void *data, int len);  // 0x4238a0
void LimitLoadout(OBJECT *obj);                             // 0x433040
void FillLoadout(OBJECT *obj);                             // 0x433160
void HealHeli(OBJECT *obj);                             // 0x433f10
void QueueRadio(OBJECT *obj, int sound);                     // 0x4be3f0
int ParseFile(char *file, PARSEFN fn, int magic);            // 0x4c6230
void LoadHudTex(char *name, int *model);                  // 0x502d10
void ff_StopAll(void);                                       // 0x56c840
int FarpCheck(VECTOR *pos, OBJECT **farp);                   // 0x448cf0
}


extern int g_ArriveSound;                                    // 0xa0200c
char g_817348[4];                                            // 0x817348, the bays when it arrived
int g_81734c;                                                // 0x81734c
int g_817450[5];                                             // 0x817450, the settings of the FARP
extern int g_SvrAirCfg[5];                                      // 0x9f22b0, those of the server
// The FARP options (0x71e4f0: g_71e4f0, g_71e4f1, ...), read as fields of
// 8 bits.
struct FARPOPTS {
    unsigned int refuel : 8;
    unsigned int rearm : 8;
    unsigned int unknown : 16;                  // g_71e4f2, g_71e4f3
    unsigned int opt4 : 8;
};

#define g_FarpOpts (*(FARPOPTS *)g_ServerInfo.aircfg)         // 0x71e4f0
#define g_71e4f2 (g_ServerInfo.aircfg[2])                     // 0x71e4f2
#define g_71e4f3 (g_ServerInfo.aircfg[3])                     // 0x71e4f3

extern "C" {
int FarpDistance(OBJECT *obj);                               // 0x448bc0
int FarpArrive(OBJECT *obj);                                 // 0x447c70
void SaveBays(OBJECT *obj, struct BAYSAVE *s);               // 0x43b140
}

// 0x446f60: reads the FARP positions.
void LoadFarps(void)
{
    g_817644 = 0;
    g_CmdFilter = 0;
    g_FarpObject = 0;
    ParseFile("farppos.def", ParseFarp, 0x2a5a8ead);
}

// 0x446f90: loads the definition of the FARP.
void LoadFarpDef(void)
{
    g_FarpDef = FindObjDef(0x1104);
    LoadItem(g_FarpDef);
    if (!g_Multiplayer)
        g_817648 = 0;
}

// Sends the state of the player's object to the server.
inline void SendPlayerState(OBJECT *obj, int kind)
{
    if (g_Multiplayer && !g_Replay && g_9f2194 && obj == g_PlayerState.player) {
        g_Msg.len = BuildObjState(g_Msg.data, 0x400, g_PlayerState.player, kind);
        if (g_Msg.len > 0)
            NetSend(10, 1, -1, g_Msg.data, g_Msg.len);
    }
}

// 0x447af0: near: the compiler drops the second test of `replay` (4
// bytes). Refuels and rearms the helicopter of the player.
int FarpRefuel(OBJECT *obj)
{
    if (obj == g_PlayerState.player) {
        QueueRadio(obj, g_RefuelSound);
        if (g_71e4f0)
            SetBay(obj, 6, 500);
        HealHeli(obj);
        SendPlayerState(obj, 3);
        RearmHeli(obj);
        if (g_Multiplayer) {
            int replay = g_Replay;
            OBJECT *player = g_PlayerState.player;

            if (!replay && g_9f2194 && obj == player) {
                g_Msg.len = BuildObjState(g_Msg.data, 0x400, player, 2);
                if (g_Msg.len > 0)
                    NetSend(10, 1, -1, g_Msg.data, g_Msg.len);
            } else if (replay && obj == player)
                LimitLoadout(obj);
        }
    }
    return 0;
}

// 0x447c10: tests the player against the FARP of a multiplayer game.
void FarpPlayer(OBJECT *obj)
{
    VECTOR pos;

    if (g_Multiplayer && obj == g_PlayerState.player && !GetState4() && g_GameType != 2) {
        pos = obj->pos;
        FarpCheck(&pos, &g_FarpObject);
    }
}

// 0x447c70: the helicopter of the player arrives at the FARP (once): it is
// healed and rearmed; the settings of the FARP come from the server in a
// replay, else from the options.
int FarpArrive(OBJECT *obj)
{
    if (obj != g_PlayerState.player)
        return 0;
    if (g_817644)
        return 1;
    g_817644 = 1;
    QueueRadio(obj, g_ArriveSound);
    g_81734c = 0;
    g_CmdFilter = 8;
    if (g_71e4f0)
        SetBay(obj, 6, 500);
    HealHeli(obj);
    SaveBays(obj, (struct BAYSAVE *)g_817348);
    RearmHeli(obj);
    if (g_Multiplayer) {
        LimitLoadout(obj);
        SendPlayerState(obj, 3);
    }
    if (g_Replay) {
        g_817450[0] = g_SvrAirCfg[0];
        g_817450[1] = g_SvrAirCfg[1];
        g_817450[2] = g_SvrAirCfg[2];
        g_817450[3] = g_SvrAirCfg[3];
        g_817450[4] = g_SvrAirCfg[4];
        return 0;
    }
    g_817450[0] = g_FarpOpts.refuel;
    g_817450[1] = g_FarpOpts.rearm;
    g_817450[2] = g_71e4f2;
    g_817450[3] = g_71e4f3;
    g_817450[4] = g_FarpOpts.opt4;
    return 0;
}

// 0x447e00: near: as 0x447af0, the compiler drops the second test of
// `replay` (4 bytes). The helicopter of the player lands at the FARP (it is
// refuelled once); in a multiplayer game it looks for the nearest FARP.
void FarpLand(OBJECT *obj)
{
    if (obj != g_PlayerState.player)
        return;
    if (obj->flags & 4) {
        g_FarpObject = 0;
        return;
    }
    if (!g_817644)
        return;
    g_817644 = 0;
    g_CmdFilter = 0;
    SetHeliFlag10(obj);
    QueueRadio(obj, g_RefuelSound);
    if (!g_Multiplayer)
        return;
    {
        int replay = g_Replay;
        OBJECT *player = g_PlayerState.player;

        if (!replay && g_9f2194 && obj == player) {
            g_Msg.len = BuildObjState(g_Msg.data, 0x400, player, 2);
            if (g_Msg.len > 0)
                NetSend(10, 1, -1, g_Msg.data, g_Msg.len);
        } else if (replay && obj == player)
            LimitLoadout(obj);
    }
    FarpPlayer(obj);
}

// 0x447f20: near: retail shares the `return 0` of the second branch with
// the third (tail merge). Rearms (1), unloads one (-1) or all (0) of the bays of a
// helicopter.
int FarpBays(OBJECT *obj, int how)
{
    int bay;

    if (!g_71e4f1)
        return 0;
    switch (how) {
    case 1:
        bay = FreeBay(obj);
        if (bay == -1)
            return 0;
        SetBay(obj, 3, bay);
        return 1;
    case -1:
        bay = FindBayWeapon(obj, 3);
        if (bay == -1)
            return 0;
        ClearBay(obj, bay);
        return 1;
    case 0:
        bay = FindBayWeapon(obj, 3);
        if (bay == -1)
            return 0;
        do {
            ClearBay(obj, bay);
        } while ((bay = FindBayWeapon(obj, 3)) != -1);
        break;
    }
    return 1;
}

// 0x447fd0: near: as 0x447f20 (the shared `return 0`). The same for the
// weapon 1 of the bays.
int FarpBays1(OBJECT *obj, int how)
{
    int bay;

    if (!g_71e4f2)
        return 0;
    if (how == 1) {
        bay = FreeBay(obj);
        if (bay == -1)
            return 0;
        SetBay(obj, 1, bay);
        return 1;
    }
    if (how == -1) {
        bay = FindBayWeapon(obj, 1);
        if (bay == -1)
            return 0;
        ClearBay(obj, bay);
        return 1;
    }
    if (how == 0) {
        bay = FindBayWeapon(obj, 1);
        if (bay != -1) {
            do {
                ClearBay(obj, bay);
            } while ((bay = FindBayWeapon(obj, 1)) != -1);
        } else
            return 0;
    }
    return 1;
}

// 0x448080: near: as 0x447f20 (the shared `return 0`). The same for the
// weapon 5 of the bays.
int FarpBays5(OBJECT *obj, int how)
{
    int bay;

    if (!g_71e4f3)
        return 0;
    if (how == 1) {
        bay = FreeBay(obj);
        if (bay == -1)
            return 0;
        SetBay(obj, 5, bay);
        return 1;
    }
    if (how == -1) {
        bay = FindBayWeapon(obj, 5);
        if (bay == -1)
            return 0;
        ClearBay(obj, bay);
        return 1;
    }
    if (how == 0) {
        bay = FindBayWeapon(obj, 5);
        if (bay != -1) {
            do {
                ClearBay(obj, bay);
            } while ((bay = FindBayWeapon(obj, 5)) != -1);
        } else
            return 0;
    }
    return 1;
}

// 0x448b90
void FarpCheckPlayer(OBJECT *obj)
{
    if (obj == g_PlayerState.player && FarpDistance(obj) <= 0x1800)
        FarpArrive(obj);
}

// 0x448bc0: near: retail keeps the object in ecx and dx in esi (registers).
// The distance of the player to the nearest other FARP, in its
// radii (16.16); 0x7fffffff when there is none. The length is in x and y
// only (1/256 of the units, in the FPU).
int FarpDistance(OBJECT *obj)
{
    int i;
    OBJECT *best;
    int x;
    int y;
    int z;
    OBJECT *o;
    unsigned int min;
    unsigned int dx;
    unsigned int dy;
    int len;
    int found;
    VECTOR v;

    if (obj == g_PlayerState.player) {
        x = obj->pos.x;
        y = obj->pos.y;
        z = obj->pos.z;
        found = 0;
        min = 0xffffffff;
        best = 0;
        for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
            if (o->used != g_FarpDef || o == g_FarpObject)
                continue;
            dx = abs(x - o->pos.x);
            dy = abs(y - o->pos.y);
            if (dx > min || dy > min)
                continue;
            v.z = z - o->pos.z;
            v.x = (int)dx >> 8;
            v.y = (int)dy >> 8;
            len = FixedMul(v.x, v.x) + FixedMul(v.y, v.y);
            __asm {
                fild len
                fsqrt
                fistp len
            }
            len <<= 16;
            if ((unsigned int)len <= min) {
                min = len;
                best = o;
                found = 1;
            }
        }
        if (found)
            return FixedDiv(min, OBJ_FIELD(best, int, 0x274) + 0x578000);
    }
    return 0x7fffffff;
}

// 0x448cf0: near: retail loads pos->y first (the order of the first
// loads). The nearest FARP to pos (not the FARP of the player); pos
// becomes its place. 0 if there is none.
int FarpCheck(VECTOR *pos, OBJECT **found)
{
    int i;
    int x;
    int y;
    int z;
    unsigned int best;
    unsigned int dist;
    VECTOR d;
    OBJECT *o;

    x = pos->x;
    y = pos->y;
    z = pos->z;
    *found = 0;
    best = 0xffffffff;
    for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
        if (o->used != g_FarpDef || o == g_FarpObject)
            continue;
        dist = abs(x - o->pos.x);
        if (dist > best)
            continue;
        d.x = (int)dist >> 8;
        dist = abs(y - o->pos.y);
        if (dist > best)
            continue;
        d.y = (int)dist >> 8;
        d.z = z - o->pos.z;
        dist = ISqrt(FixedMul(d.x, d.x) + FixedMul(d.y, d.y)) << 16;
        if (dist <= best) {
            best = dist;
            *found = o;
        }
    }
    if (*found) {
        pos->x = (*found)->pos.x;
        pos->y = (*found)->pos.y;
        pos->z = (*found)->pos.z;
        return 1;
    }
    return 0;
}

// 0x448e00: tests that an object is a FARP.
int IsFarp(OBJECT *obj)
{
    if (g_Multiplayer && obj == g_FarpObject)
        return 0;
    return (int)obj->used == g_FarpDef;
}

// 0x448e30: loads the models of the FARP.
void LoadFarpModels(void)
{
    int i;

    for (i = 0; i < 9; i++) {
        if (strlen(g_FarpNames[i]))
            LoadHudTex(g_FarpNames[i], g_FarpModels[i]);
    }
}

// The values of farppos.def (the menu of the FARP).
int g_FarpPosX;                                              // 0x817410
int g_FarpPosY;                                              // 0x817414
int g_FarpSizeX;                                             // 0x817418
int g_FarpSizeY;                                             // 0x81741c
unsigned int g_FarpColor;                                    // 0x817420
unsigned int g_FarpFontColor;                                // 0x817424
unsigned int g_FarpHighlight;                                // 0x817428
unsigned int g_FarpGrayed;                                   // 0x81742c
int g_FarpHydra[2];                                          // 0x817430
int g_FarpStinger[2];                                        // 0x817438
int g_FarpHellfire[2];                                       // 0x817440
int g_FarpHardPoint[2];                                      // 0x817448
int g_FarpArmX[14];                                          // 0x817464, "ARMHP"
int g_FarpArmY[14];                                          // 0x81749c
int g_FarpIconX[17];                                         // 0x8174d4, "iconpos"
int g_FarpIconY[17];                                         // 0x817518

// A colour of three values 0..255 (an alpha of 0xff).
#define FARPRGB(r, g, b) ((((((r) - 0x100) << 8) + (g)) << 8) + (b))

// 0x448e70: one line of farppos.def: the place and the size of the menu
// of the FARP, its pieces, icons, hard points and colours, and the places
// of the counts of the weapons.
int ParseFarp(TOKENS *tokens, int line)
{
    int n;
    int g;

    if (!tokens)
        return 0;
    if (!_stricmp(tokens->token[0], "FARPPOSX"))
        g_FarpPosX = (int)atof(tokens->token[1]);
    if (!_stricmp(tokens->token[0], "FARPPOSY"))
        g_FarpPosY = (int)atof(tokens->token[1]);
    if (!_stricmp(tokens->token[0], "FARPSIZEX"))
        g_FarpSizeX = (int)atof(tokens->token[1]);
    if (!_stricmp(tokens->token[0], "FARPSIZEY")) {
        g_FarpSizeY = (int)atof(tokens->token[1]);
    } else if (!_stricmp(tokens->token[0], "displaypiece")) {
        n = (int)atof(tokens->token[1]);
        strcpy(g_FarpNames[n], tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "iconpos")) {
        n = (int)atof(tokens->token[1]);
        g_FarpIconX[n] = (int)atof(tokens->token[2]);
        g_FarpIconY[n] = (int)atof(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "ARMHP")) {
        n = (int)atof(tokens->token[1]);
        g_FarpArmX[n] = (int)atof(tokens->token[2]);
        g_FarpArmY[n] = (int)atof(tokens->token[3]);
    } else if (!_stricmp(tokens->token[0], "FARPCOLOR")) {
        n = (int)atof(tokens->token[1]);
        g = (int)atof(tokens->token[2]);
        g_FarpColor = FARPRGB(n, g, (int)atof(tokens->token[3]));
    } else if (!_stricmp(tokens->token[0], "FARPGRAYED")) {
        n = (int)atof(tokens->token[1]);
        g = (int)atof(tokens->token[2]);
        g_FarpGrayed = FARPRGB(n, g, (int)atof(tokens->token[3]));
    } else if (!_stricmp(tokens->token[0], "fontcolor")) {
        n = (int)atof(tokens->token[1]);
        g = (int)atof(tokens->token[2]);
        g_FarpFontColor = FARPRGB(n, g, (int)atof(tokens->token[3]));
    } else if (!_stricmp(tokens->token[0], "highlight")) {
        n = (int)atof(tokens->token[1]);
        g = (int)atof(tokens->token[2]);
        g_FarpHighlight = FARPRGB(n, g, (int)atof(tokens->token[3]));
    } else if (!_stricmp(tokens->token[0], "Hydracount")) {
        g_FarpHydra[0] = (int)atof(tokens->token[1]);
        g_FarpHydra[1] = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "Stingercount")) {
        g_FarpStinger[0] = (int)atof(tokens->token[1]);
        g_FarpStinger[1] = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "Hellfirecount")) {
        g_FarpHellfire[0] = (int)atof(tokens->token[1]);
        g_FarpHellfire[1] = (int)atof(tokens->token[2]);
    } else if (!_stricmp(tokens->token[0], "HardPointcount")) {
        g_FarpHardPoint[0] = (int)atof(tokens->token[1]);
        g_FarpHardPoint[1] = (int)atof(tokens->token[2]);
    }
    return 0;
}

// Maps the shared memory.
inline void *MapShared(void)
{
    FARPMAP *m;

    m = g_FarpMap = (FARPMAP *)malloc(sizeof(FARPMAP));
    m->handle = CreateFileMapping((HANDLE)0xffffffff, 0, PAGE_READWRITE, 0, 0x2c, g_626c80);
    if (m->handle == 0)
        return 0;
    return m->view = MapViewOfFile(m->handle, FILE_MAP_WRITE, 0, 0, 0);
}

// 0x4492e0: rearms the helicopter of the player at the FARP of a
// multiplayer game and tells the server.
void FarpRearmPlayer(OBJECT *obj)
{
    if (g_Multiplayer && obj == g_PlayerState.player) {
        if (!g_817648) {
            FillLoadout(obj);
            return;
        }
        LoadBays(obj, g_FarpBays);
        RearmHeli(obj);
        if (!g_Replay) {
            if (g_9f2194 && obj == g_PlayerState.player) {
                g_Msg.len = BuildObjState(g_Msg.data, 0x400, g_PlayerState.player, 2);
                if (g_Msg.len > 0)
                    NetSend(10, 1, -1, g_Msg.data, g_Msg.len);
            }
        } else
            LimitLoadout(obj);
    }
}

// 0x449390: opens the shared memory of the FARP.
void OpenFarpMap(void)
{
    ff_StopAll();
    g_817684 = (FFSTATE *)MapShared();
    memset(g_817684, 0, sizeof(g_FFState));
    memset(&g_FFState, 0, sizeof(g_FFState));
    g_817650 = 0;
    g_817688 = 0;
}

// 0x449410
void ClearFarp(void)
{
    memset(g_817684, 0, sizeof(g_FFState));
    memset(&g_FFState, 0, sizeof(g_FFState));
    ff_StopAll();
}

// 0x449440: closes the file mapping.
void CloseFarpMap(void)
{
    if (g_FarpMap) {
        UnmapViewOfFile(g_FarpMap->view);
        CloseHandle(g_FarpMap->handle);
    }
}

extern int g_9f2114;                                         // 0x9f2114 (links.cpp): the force feedback is on
extern "C" void SinCos(int angle, int *sin, int *cos);       // 0x55e750 (fixmath.cpp)

// The time step of an effect: count down.
#define FF_COUNT(b, n) { if ((b) > (n)) (b) -= (n); else (b) = 0; }

// 0x449470: the force feedback of the player's helicopter at the time t:
// a spring for each effect that starts (0xff: the rotor, the crash, the
// gear, the bays, a flare, the weapons of the wings), the copy to the
// FARP mapping, the count down of the effects and the shake (each 15
// frames).
void UpdateForceFeedback(int t)
{
    int f = 0;
    int n;
    int k;
    int c, s;
    int x, y;

    if (t < g_817650)
        g_817650 = t;
    n = t - g_817650;
    if (!n)
        return;
    g_817650 = t;
    if (g_FFState.spring == 0xff) {
        k = g_FFState.rotor;
        if (g_9f2114) {
            SinCos(g_FFState.angle, &s, &c);
            x = FixedMul22(s, k << 16);
            y = FixedMul22(c, k << 16);
            ff_SetSpring(x, y, 100000, 1);
        }
    }
    if (g_FFState.crash == 0xff && g_9f2114) {
        SinCos(0x7fffff80, &c, &s);
        x = FixedMul22(c, 0x2580000);
        y = FixedMul22(s, 0x2580000);
        ff_SetSpring(x, y, 100000, 0);
    }
    if (g_FFState.geardone == 0xff && g_9f2114) {
        SinCos(0, &c, &s);
        x = FixedMul22(c, 0x3200000);
        y = FixedMul22(s, 0x3200000);
        ff_SetSpring(x, y, 100000, 0);
    }
    if (g_FFState.baydone == 0xff && g_9f2114) {
        SinCos(0, &c, &s);
        x = FixedMul22(c, 0x3200000);
        y = FixedMul22(s, 0x3200000);
        ff_SetSpring(x, y, 100000, 0);
    }
    if (g_FFState.flare == 0xff && g_9f2114) {
        SinCos(0, &c, &s);
        x = FixedMul22(c, 0xc80000);
        y = FixedMul22(s, 0xc80000);
        ff_SetSpring(x, y, 100000, 0);
    }
    if (g_FFState.left == 0xff && g_9f2114) {
        SinCos(0x55555500, &c, &s);
        x = FixedMul22(c, 0x7d00000);
        y = FixedMul22(s, 0x7d00000);
        ff_SetSpring(x, y, 200000, 0);
    }
    if (g_FFState.right == 0xff && g_9f2114) {
        SinCos(0xaaaaab00, &c, &s);
        x = FixedMul22(c, 0x7d00000);
        y = FixedMul22(s, 0x7d00000);
        ff_SetSpring(x, y, 200000, 0);
    }
    if (g_817684)
        *g_817684 = g_FFState;
    FF_COUNT(g_FFState.spring, n);
    FF_COUNT(g_FFState.crash, n);
    FF_COUNT(g_FFState.geardone, n);
    FF_COUNT(g_FFState.baydone, n);
    FF_COUNT(g_FFState.flare, n);
    FF_COUNT(g_FFState.left, n);
    FF_COUNT(g_FFState.right, n);
    if (g_FFState.unknown25)
        f = 5000;
    if (g_FFState.baymove)
        f += 1000;
    if (g_FFState.gearmove)
        f += 2000;
    if (g_FFState.rumble)
        f += FixedMul(g_FFState.rumble, 2000);
    if (g_9f2114) {
        if (t < g_817688)
            g_817688 = t;
        if (t - g_817688 >= 15) {
            g_817688 = t;
            if (f)
                ff_SetPeriodic(f);
            else
                ff_StopPeriodic();
        }
    }
}
