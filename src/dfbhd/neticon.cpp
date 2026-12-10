// neticon.cpp -- the network icon of the client (it blinks while the
// server does not answer), the timer of the connection, and the handlers
// of some messages of the server: the CRC check of a position, the "poof"
// of the player (an admin who hides), the file transfers.
// Reconstructed for dfsrc from dfbhd.exe (0x427a30..0x429a40); the
// twenty-third object of the link. The name of the file is ours.

#include <stdlib.h>
#include <string.h>
#include "object.h"
#include "client.h"
#include "game.h"
#include "nlib.h"
#include "sky.h"
#include "player.h"

// A timer of the connection (0x20 bytes, 0x71f288).
class CNetTimer {
public:
    CNetTimer();
    ~CNetTimer();
    void Reset();
    void Stop();
    void Start();

    int running;                                // +0x00
    int unknown04;
    int unknown08;
    int unknown0c;
    int unknown10;
    int unknown14;
    int unknown18;
    unsigned long time;                         // +0x1c
};

// An image file (0x2c bytes).
struct IMAGEFILE {
    char unknown00[0x20];
    short width;                                // +0x20
    short height;                               // +0x22
    char unknown24[0x28 - 0x24];
    void *data;                                 // +0x28
};

// A rectangle of the screen.
struct SRECT {
    int left, top, right, bottom;
};

// The network icon.
class CNetIcon {
public:
    void Load();
    void Free();
    void Update();
    void Draw();

    int unknown00;
    void *tex;                                  // +0x04
    int frame;                                  // +0x08
    int count;                                  // +0x0c, the frames that it is shown
    int alpha;                                  // +0x10
    int blink;                                  // +0x14
    int blinkon;                                // +0x18
};

extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount(void);

class GImage;

extern "C" {
void Report(char *text, int color, int unknown);             // 0x462eb0
int Crc32More(int x, int y, int z);                        // 0x4c6050
void InitImage(IMAGEFILE *img);                              // 0x4ed560
int LoadTGA(IMAGEFILE *img, char *name);                     // 0x4ecd70
void FreeImage(IMAGEFILE *img);                              // 0x4ec3f0
void *GImage_New(void);                                      // 0x5acd30
int GImage_CreateFrames(GImage *img, void *data, int width, int height,
                        int frameHeight, int format, unsigned long flags); // 0x5acf30
void GImage_SetName(void *tex, char *name);                     // 0x5acda0
void GImage_Delete(void *tex);                                 // 0x5acdc0
void GImage_DrawFrame(GImage *img, int *rect, unsigned long color, int frame);  // 0x5acef0
int BuildMsg4(int *buf, int size, int a, int b, int c, int d);
void MsgCheckPos(int from, int *msg);
void SendPoofState(void);
void SendUnknown3b(int v);
void SendUnknown41(int v);
void SendPoof(void);
void MsgPoof(int from, int *msg);
void MsgSlots(int from, unsigned char *msg);
void MsgTeleport(int from, char *msg);
int BuildPosMsg(int *buf, int size, int *pos);
void SendFullPos(void);
void SendDeltaPos(void);
void SendPos(void);
}

extern int g_ClientUnknown6239e0;                            // 0x6239e0
extern int g_Slots[60];                                      // 0x870130
extern POSREC g_LastPos;                                     // 0x71f4a8

// The clock of the client (0x1c bytes, 0x7c72b8).
struct CLIENTCLOCK {
    int unknown00;
    int paused;                                 // +0x04
    int unknown08;
    int unknown0c;
    int frames;                                 // +0x10
    int time;                                   // +0x14
    int unknown18;
};

CLIENTCLOCK g_Clock;                                         // 0x7c72b8

extern int g_Multiplayer;                                    // 0x9f2188
extern int g_9f2194;                                         // 0x9f2194
extern int g_ReportColor;                                    // 0x9f3660
extern int g_Poof;                                           // 0x7c724c

CNetTimer g_NetTimer;                                        // 0x71f288

inline void CNetTimer::Reset()
{
    unknown04 = 0;
    unknown08 = 0;
    unknown0c = 0;
    unknown10 = 0;
    unknown14 = 0;
    unknown18 = 0;
    time = GetTickCount();
}

inline void CNetTimer::Stop()
{
    if (running) {
        Reset();
        running = 0;
    }
}

inline void CNetTimer::Start()
{
    Stop();
    Reset();
    running = 1;
}

inline CNetTimer::CNetTimer()
{
    memset(this, 0, sizeof(*this));
    Start();
}

inline CNetTimer::~CNetTimer()
{
    Stop();
}

// 0x427b20
void CNetIcon::Load()
{
    IMAGEFILE img;

    InitImage(&img);
    if (g_Multiplayer && !LoadTGA(&img, "neticon1.tga")) {
        tex = GImage_New();
        if (tex) {
            GImage_CreateFrames((GImage *)tex, img.data, img.width, img.height, img.height / 4, 0x451, 0x140000);
            GImage_SetName(tex, "ClientNetIcon");
        }
        FreeImage(&img);
    }
}

// 0x427bb0
void CNetIcon::Free()
{
    if (tex) {
        GImage_Delete(tex);
        tex = 0;
    }
}

// 0x427bd0
void CNetIcon::Update()
{
    if (count <= 0)
        return;
    if (--count == 0) {
        frame = 0;
        alpha = 0;
    } else if (count > 0x1f) {
        if (alpha < 0xff) {
            alpha += 0x40;
            if (alpha > 0xff)
                alpha = 0xff;
        }
    } else if (alpha > 10) {
        alpha -= 10;
    } else {
        alpha = 0;
    }
    if (--blink < 0) {
        blink = 10;
        blinkon = blinkon == 0;
    }
}

// 0x427c40
void CNetIcon::Draw()
{
    void *t;
    int a;
    int w;
    SRECT r;
    int x;
    int y;
    int h;
    int f;

    if (g_Multiplayer && g_9f2194 && (t = tex) != 0 && (a = alpha) != 0) {
        x = (int)(10.0f * (g_Sys.screenW * 0.0015625f));
        y = (int)(20.0f * (g_Sys.screenH * 0.00208333333f));
        w = (g_Sys.screenW << 5) / 800;
        h = (g_Sys.screenH << 4) / 600;
        if (count < 0x3e)
            f = 0;
        else if (blinkon)
            f = 0;
        else
            f = frame & 3;
        r.left = x;
        r.top = y;
        r.right = w + x;
        r.bottom = h + y;
        GImage_DrawFrame((GImage *)t, (int *)&r, a << 24, f);
    }
}

#pragma auto_inline(off)
// 0x427d40: writes the four ints that fit in the size bytes of buf.
int BuildMsg4(int *buf, int size, int a, int b, int c, int d)
{
    int *p = buf;
    int *end = (int *)((char *)buf + size);

    if (++p < end)
        p[-1] = a;
    if (++p < end)
        p[-1] = b;
    if (++p < end)
        p[-1] = c;
    if (++p < end)
        p[-1] = d;
    return (char *)p - (char *)buf;
}
#pragma auto_inline(on)

// 0x427d90: the server asks for the CRC of a position.
void MsgCheckPos(int from, int *msg)
{
    char *p = (char *)msg;
    int x = MSGREAD(p, int);
    int y = MSGREAD(p, int);
    int z = MSGREAD(p, int);
    int crc;

    MSGTRACE(p);
    crc = Crc32More(x, y, z);
    g_Msg.len = BuildMsg4((int *)g_Msg.data, 0x400, x, y, z, crc);
    g_Net.Send(0x36, 1, -1, g_Msg.data, g_Msg.len);
}

// Sends the poof state to the server.
inline void SendPoofMsg(int a, int b)
{
    int *p = (int *)g_Msg.data;

    *p++ = a;
    *p++ = b;
    g_Msg.len = (char *)p - g_Msg.data;
    g_Net.Send(0x38, 1, -1, g_Msg.data, g_Msg.len);
}

// 0x427df0
void SendPoofState(void)
{
    if (g_Poof)
        SendPoofMsg(0, 0);
    else
        SendPoofMsg(1, 0);
}

// 0x427e40
void SendUnknown3b(int v)
{
    int *p = (int *)g_Msg.data;

    *p++ = v;
    g_Msg.len = (char *)p - g_Msg.data;
    g_Net.Send(0x3b, 1, -1, g_Msg.data, g_Msg.len);
}

// 0x427e70
void SendUnknown41(int v)
{
    int *p = (int *)g_Msg.data;

    *p++ = v;
    g_Msg.len = (char *)p - g_Msg.data;
    g_Net.Send(0x41, 1, -1, g_Msg.data, g_Msg.len);
}

// 0x427ea0
void SendPoof(void)
{
    if (g_Poof && (g_PlayerState.player->flags & 2))
        SendPoofMsg(0, 0);
    else
        SendPoofMsg(1, 1);
}

// 0x427f20
void MsgPoof(int from, int *msg)
{
    if (*msg) {
        g_Poof = 1;
        Report("!Poof!", g_ReportColor, 0x3a2);
    } else {
        g_Poof = 0;
        g_PlayerState.player->flags &= ~2;
        Report("!Unpoof!", g_ReportColor, 0x3a2);
    }
}

// 0x427f80: the slots of the game (1: free; the server sends 0 or 2).
void MsgSlots(int from, unsigned char *msg)
{
    unsigned char n;
    unsigned char slot;
    unsigned char state;
    unsigned int i;

    for (i = 0; i < 60; i++)
        g_Slots[i] = 1;
    n = MSGREADU(msg, unsigned char);
    for (i = 0; i < n; i++) {
        slot = MSGREADU(msg, unsigned char);
        state = MSGREADU(msg, unsigned char);
        if ((state == 0 || state == 2) && slot < 60)
            g_Slots[slot] = state;
    }
}

// 0x427ff0: the server moves the player.
void MsgTeleport(int from, char *msg)
{
    int x;
    int y;
    int z;
    int yaw;
    int pitch;
    int roll;

    if (MSGREAD(msg, int)) {
        x = MSGREAD(msg, int);
        y = MSGREAD(msg, int);
        z = MSGREAD(msg, int);
        yaw = MSGREAD(msg, int);
        pitch = MSGREAD(msg, int);
        roll = MSGREAD(msg, int);
        MSGTRACE(msg);
        g_PlayerState.player->pos.x = x;
        g_PlayerState.player->pos.y = y;
        g_PlayerState.player->pos.z = z;
        g_PlayerState.player->yaw = yaw;
        g_PlayerState.player->pitch = pitch;
        g_PlayerState.player->roll = roll;
        Report("!Presto!", g_ReportColor, 0x3a2);
    } else {
        Report("!Fizzle!", g_ReportColor, 0x3a2);
    }
}

#pragma auto_inline(off)
// 0x4280a0: the time, then the position.
int BuildPosMsg(int *buf, int size, int *pos)
{
    int *p = buf;
    int *end = (int *)((char *)buf + size);

    if (++p < end)
        p[-1] = pos[3];
    if (++p < end)
        p[-1] = pos[0];
    if (++p < end)
        p[-1] = pos[1];
    if (++p < end)
        p[-1] = pos[2];
    return (char *)p - (char *)buf;
}
#pragma auto_inline(on)

// 0x4280f0: sends the position of the player.
void SendFullPos(void)
{
    POSREC pos;

    if (g_Multiplayer && g_PlayerState.player && !g_ClientUnknown6239e0 && !(g_PlayerState.player->flags & 4)) {
        pos.x = g_PlayerState.player->pos.x;
        pos.y = g_PlayerState.player->pos.y;
        pos.z = g_PlayerState.player->pos.z;
        pos.time = g_Clock.time;
        g_LastPos = pos;
        g_Msg.len = BuildPosMsg((int *)g_Msg.data, 0x400, (int *)&pos);
        g_Net.Send(0x3e, 1, 0, g_Msg.data, g_Msg.len);
    }
}

#pragma auto_inline(off)
// 0x428190: sends the move of the player since the last position.
void SendDeltaPos(void)
{
    short dx;
    short dy;
    short dz;
    short *p;

    if (g_Multiplayer && g_PlayerState.player && !g_ClientUnknown6239e0 && !(g_PlayerState.player->flags & 4)) {
        dx = g_PlayerState.player->pos.x - g_LastPos.x;
        dy = g_PlayerState.player->pos.y - g_LastPos.y;
        dz = g_PlayerState.player->pos.z - g_LastPos.z;
        g_LastPos.x = g_PlayerState.player->pos.x;
        g_LastPos.y = g_PlayerState.player->pos.y;
        g_LastPos.z = g_PlayerState.player->pos.z;
        p = (short *)g_Msg.data;
        *p++ = dx;
        *p++ = dy;
        *p++ = dz;
        g_Msg.len = (char *)p - g_Msg.data;
        g_Net.Send(0x3d, 1, 0, g_Msg.data, g_Msg.len);
    }
}
#pragma auto_inline(on)

// 0x428230
// near: retail puts the inline SendFullPos after the last test (jle to the
// call of SendDeltaPos at the end); if/else, the negated test and return
// give our layout.
void SendPos(void)
{
    if (g_Multiplayer && g_PlayerState.player && !g_ClientUnknown6239e0 && !(g_PlayerState.player->flags & 4)) {
        if ((abs(g_PlayerState.player->pos.x - g_LastPos.x) > 0x7ffe
            || abs(g_PlayerState.player->pos.y - g_LastPos.y) > 0x7ffe
            || abs(g_PlayerState.player->pos.z - g_LastPos.z) > 0x7ffe) != 0) {
            SendFullPos();
            return;
        }
        SendDeltaPos();
    }
}

// The state of the game that the client sends to the server (0x428330).
typedef int (*STATEFN)(void);

extern "C" {
STATEFN DebuggerPresent(void);                                    // 0x4c7b00
int Unknown467290(int a);                                    // 0x467290
void GetIdList(int **list, unsigned int *count);             // 0x514d40
int BuildStateMsg(int *buf, int size);
void MsgIdList(int from, unsigned int *msg);
}

extern OBJECT *g_Objects;                                    // 0x715900
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern OBJECT *g_Objects2;                                   // 0x715908

extern int g_7c729c;                                         // 0x7c729c, the number of the state message
STATEFN g_StateFn;                                           // 0x7c72b0
PLAYERLIST *g_PlayerList;                                    // 0x7c72b4
extern int g_9f52a0, g_9f52a4, g_9f52a8, g_ColorMapSum, g_9f52b0, g_9f52b4;
// The counts of the objects (items.cpp).
extern int g_NumObjects;                                     // 0x683f10
extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjectsB;                                    // 0x70dddc
#define g_683f10 g_NumObjects
#define g_683f14 g_NumObjects2
#define g_70dddc g_NumObjectsB
extern int g_683f10, g_683f14, g_70dddc;
extern float g_FogEnd;                                       // 0xb7fe58 (texcache.cpp)
#define g_b7fe58 (*(int *)&g_FogEnd)                         // the bits of the float
extern float g_FogStart;                                     // 0xb808c0 (texcache.cpp)

#define PUTINT(p, end, v) if (++(p) < (end)) (p)[-1] = (v)

// 0x428330: the state of the game, for the server.
// near: ours keeps 0 in ebx for the full function; retail has no zero
// register (ebx is pushed after the value of ok is known and popped after
// the first PUTINT). Retail keeps ok in edi with a copy in the slot of
// size (0xc), reads it again in the second loop, and then uses that slot
// for nmoving; npeople and nthings are in ecx in their loops. Tried: ok
// (and nmoving) in size, `nflag = 0` after the test of g_StateFn, an
// unsigned nflag, index loops (no zero register, but other loops).
int BuildStateMsg(int *buf, int size)
{
    int *p = buf;
    int *end = (int *)((char *)buf + size);
    int seq;
    int ok;
    int npeople;
    int nthings;
    int nmoving;
    int nflag;
    int i;
    int t;
    OBJECT *o;

    seq = g_7c729c++;
    nflag = 0;
    if (!g_StateFn)
        g_StateFn = DebuggerPresent();
    ok = g_StateFn ? g_StateFn() != 0 : 1;
    npeople = 0;
    for (i = 0, o = g_Objects; i < 0x100; i++, o++)
        if (o->def && o->used)
            npeople++;
    nthings = 0;
    for (i = 0, o = g_ObjectsB; i < 0x4b0; i++, o++)
        if (o->def && o->used) {
            nthings++;
            if (o->flags & 2)
                nflag++;
        }
    nmoving = 0;
    for (i = 0, o = g_Objects2; i < 0x4b0; i++, o++)
        if (o->def && o->used) {
            nmoving++;
            if (o->flags & 2)
                nflag++;
        }
    t = Unknown467290(0);
    PUTINT(p, end, seq);
    PUTINT(p, end, ok);
    PUTINT(p, end, g_Poof);
    PUTINT(p, end, g_Sky.water);
    PUTINT(p, end, g_Sky.unknown240);
    PUTINT(p, end, g_Sky.unknown244);
    PUTINT(p, end, g_Sky.unknown254);
    PUTINT(p, end, g_Sky.fogmode);
    PUTINT(p, end, g_Sky.fogdist);
    PUTINT(p, end, g_Sky.fogdistwant);
    PUTINT(p, end, g_Sky.unknown280);
    PUTINT(p, end, g_Sky.fov);
    PUTINT(p, end, g_Sky.fogdistmax);
    PUTINT(p, end, g_Sky.unknownabc);
    PUTINT(p, end, g_Sky.unknownac0);
    PUTINT(p, end, g_Sky.unknownac4);
    PUTINT(p, end, g_9f52a8);
    PUTINT(p, end, g_9f52a0);
    PUTINT(p, end, g_9f52a4);
    PUTINT(p, end, g_ColorMapSum);
    PUTINT(p, end, g_9f52b0);
    PUTINT(p, end, g_9f52b4);
    PUTINT(p, end, g_683f10);
    PUTINT(p, end, npeople);
    PUTINT(p, end, g_70dddc);
    PUTINT(p, end, nthings);
    PUTINT(p, end, g_683f14);
    PUTINT(p, end, nmoving);
    PUTINT(p, end, nflag);
    PUTINT(p, end, *(int *)&g_FogStart);
    PUTINT(p, end, g_b7fe58);
    PUTINT(p, end, t);
    return (char *)p - (char *)buf;
}

// 0x428610: the server asks for the ids of the list, from the index in
// the message; the answer has up to 50 of them. Retail reads count and
// list again in each pass of the loop: volatile reads.
void MsgIdList(int from, unsigned int *msg)
{
    unsigned int first = *msg;
    int *list;
    unsigned int count;
    unsigned int i;
    int *p;
    int *end;

    GetIdList(&list, &count);
    p = (int *)g_Msg.data + 1;
    *(int *)g_Msg.data = first;
    end = (int *)(g_Msg.data + 0x400);
    if (first < count)
        for (i = 0; i < 50; i++, first++) {
            if (first >= *(volatile unsigned int *)&count)
                break;
            PUTINT(p, end, (*(int * volatile *)&list)[first]);
        }
    g_Msg.len = (char *)p - g_Msg.data;
    g_Net.Send(0x40, 1, 0, g_Msg.data, g_Msg.len);
}

extern "C" {
PLAYER *AddPlayer(PLAYERLIST *l, int i);
void RemovePlayer(PLAYER *p);
PLAYER *GetPlayer(PLAYERLIST *l, int i);
PLAYER *FindPlayerKey(PLAYERLIST *l, int key);
PLAYER *FindPlayerId(PLAYERLIST *l, int id);
void SetPlayerName(PLAYER *p, char *s);
void SetPlayerText18(PLAYER *p, char *s);
void SetPlayerText1c(PLAYER *p, char *s);
void SetPlayerKey(PLAYER *p, int key);
void SetPlayerId(PLAYER *p, char id);
void SetPlayer11(PLAYER *p, char v);
void SetPlayer13(PLAYER *p, int a, char b);
void SetPlayer24(PLAYER *p, int v);
void SetPlayer29(PLAYER *p, char v);
PLAYERLIST *NewPlayerList(int count, int namesize, int size18, int size1c);
void LinkPlayers(PLAYERLIST *l);
int InitPlayerList(int n);
void FreePlayerList(void);
void StrCopy(char *dst, char *src, int size);                // 0x446ed0
}

extern char g_7c7235;                                        // 0x7c7235

// 0x428690: takes the entry i for a new player.
PLAYER *AddPlayer(PLAYERLIST *l, int i)
{
    PLAYER *p;

    if (l && i >= 0 && i < l->count) {
        p = &l->players[i];
        if (p->used)
            return p;
        p->used = 1;
        p->unknown11 = 0;
        p->name[0] = 0;
        p->text18[0] = 0;
        p->key = 0;
        p->unknown13 = 0;
        p->unknown24 = 0;
        p->unknown29 = 0;
        LinkPlayers(l);
        return p;
    }
    return 0;
}

// 0x4286f0
void RemovePlayer(PLAYER *p)
{
    PLAYERLIST *l;

    if (p) {
        l = p->list;
        p->used = 0;
        p->unknown11 = 0;
        p->name[0] = 0;
        p->text18[0] = 0;
        p->key = 0;
        p->unknown13 = 0;
        p->unknown24 = 0;
        p->unknown29 = 0;
        LinkPlayers(l);
    }
}

// 0x428730
PLAYER *GetPlayer(PLAYERLIST *l, int i)
{
    PLAYER *p;

    if (l && i >= 0 && i < l->count) {
        p = &l->players[i];
        return p->used ? p : 0;
    }
    return 0;
}

// 0x428770
PLAYER *FindPlayerKey(PLAYERLIST *l, int key)
{
    PLAYER *p;

    if (l)
        for (p = l->used.head; p; p = p->next)
            if (p->key == key)
                return p;
    return 0;
}

// 0x4287a0
PLAYER *FindPlayerId(PLAYERLIST *l, int id)
{
    PLAYER *p;

    if (l)
        for (p = l->used.head; p; p = p->next)
            if (p->id == id)
                return p;
    return 0;
}

// 0x4287d0
void SetPlayerName(PLAYER *p, char *s)
{
    if (s)
        StrCopy(p->name, s, p->list->namesize);
    else
        p->name[0] = 0;
}

// 0x428800
void SetPlayerText18(PLAYER *p, char *s)
{
    if (s)
        StrCopy(p->text18, s, p->list->size18);
    else
        p->text18[0] = 0;
}

// 0x428830
void SetPlayerText1c(PLAYER *p, char *s)
{
    if (s)
        StrCopy(p->text1c, s, p->list->size1c);
    else
        p->text1c[0] = 0;
}

// 0x428860
void SetPlayerKey(PLAYER *p, int key)
{
    p->key = key;
}

// 0x428870
void SetPlayerId(PLAYER *p, char id)
{
    p->id = id;
}

// 0x428880
void SetPlayer11(PLAYER *p, char v)
{
    p->unknown11 = v;
}

// 0x428890
void SetPlayer13(PLAYER *p, int a, char b)
{
    p->unknown13 = a;
    p->unknown28 = b;
}

// 0x4288b0
void SetPlayer24(PLAYER *p, int v)
{
    p->unknown24 = v;
}

// 0x4288c0
void SetPlayer29(PLAYER *p, char v)
{
    p->unknown29 = v;
}

// 0x4288d0: one block for the list, its entries and their texts.
// near (size exact, one instruction out of place): retail stores
// l->players at once, makes s from the register, and loads l->players
// again from memory after the store of size1c; the compare of the loop
// entry (`cmp %edx,%ebx`) is before that store, ours is after the load.
// Wave 6: `p++, i++` in the first loop, `i = 0` before the store of
// size1c and a volatile read of l->players after it give all but the
// place of the compare (the volatile read stops VC6 from moving the
// compare up). Thus retail's load is probably not a volatile one. Tried
// to get a plain load that VC6 does not forward (all forwarded, 266 or
// 268 bytes): the store through a cast (`*(int *)((char *)l + 0x28)`), a
// volatile store, s from `(PLAYER *)(l + 1)`, a dead trace call between
// the stores and the loop. Earlier: s from (PLAYER *)(l + 1), an inline
// function for the zero stores or the sizes (no change), a pointer to a
// chain or to the sizes (292 bytes), memset for the chains (273 bytes).
PLAYERLIST *NewPlayerList(int count, int namesize, int size18, int size1c)
{
    PLAYERLIST *l;
    PLAYER *p;
    char *s;
    int size;
    int i;

    if (count < 1)
        count = 1;
    if (namesize < 1)
        namesize = 1;
    if (size18 < 1)
        size18 = 1;
    if (size1c < 1)
        size1c = 1;
    size = (namesize + size18 + size1c + sizeof(PLAYER)) * count + sizeof(PLAYERLIST);
    l = (PLAYERLIST *)malloc(size);
    if (!l)
        return 0;
    memset(l, 0, size);
    l->players = (PLAYER *)(l + 1);
    s = (char *)(l->players + count);
    l->namesize = namesize;
    l->size18 = size18;
    i = 0;
    l->size1c = size1c;
    p = *(PLAYER *volatile *)&l->players;
    l->count = count;
    l->used.head = 0;
    l->used.tail = 0;
    l->used.count = 0;
    l->avail.head = 0;
    l->avail.tail = 0;
    l->avail.count = 0;
    for (; i < l->count; p++, i++) {
        p->index = i;
        p->name = s;
        p->list = l;
        p->prev = 0;
        p->next = 0;
        p->used = 0;
        p->unknown11 = 0;
        s += l->namesize;
        p->key = 0;
    }
    for (i = l->count, p = l->players; i > 0; i--, p++) {
        p->text18 = s;
        s += l->size18;
    }
    for (i = l->count, p = l->players; i > 0; i--, p++) {
        p->text1c = s;
        s += l->size1c;
    }
    LinkPlayers(l);
    return l;
}

#pragma auto_inline(off)
// 0x4289e0: puts each entry in the chain of the used or the free ones.
void LinkPlayers(PLAYERLIST *l)
{
    int n = l->count;
    PLAYER *p = l->players;
    int i;

    l->used.head = 0;
    l->used.tail = 0;
    l->used.count = 0;
    l->avail.head = 0;
    l->avail.tail = 0;
    l->avail.count = 0;
    for (i = 0; i < n; i++, p++) {
        if (p->used)
            l->used.Add(p);
        else
            l->avail.Add(p);
    }
}
#pragma auto_inline(on)

// 0x428a70
int InitPlayerList(int n)
{
    if (g_PlayerList) {
        free(g_PlayerList);
        g_PlayerList = 0;
    }
    g_PlayerList = NewPlayerList(g_7c7235, 0x10, 0x10, 0x10);
    return (g_PlayerList != 0) - 1;
}

// 0x428ac0
void FreePlayerList(void)
{
    if (g_PlayerList) {
        free(g_PlayerList);
        g_PlayerList = 0;
    }
}

extern "C" {
void ResetClock(void);
void TickClock(void);
}

// 0x428ae0
void ResetClock(void)
{
    memset(&g_Clock, 0, sizeof(g_Clock));
}

// 0x428b00
void TickClock(void)
{
    g_Clock.frames++;
    if (!g_Clock.paused) {
        g_Clock.time++;
        if (!g_Clock.unknown08)
            g_Clock.unknown18++;
    }
}

// The buttons and the scroll bars of the command map (cmap.cpp).

// An image of a button: the frames are stacked, 4 of them.
struct BUTTONIMG {
    int width;                                  // +0x00
    int height;                                 // +0x04
    int unknown08;
    int tex;                                    // +0x0c
};

struct SCROLLBAR;

typedef void (*BUTTONFN)(int count);
typedef void (*SCROLLFN)(void);

// A button (0x54 bytes; 256 of them at 0x7e76c8).
struct BUTTON {
    int used;                                   // +0x00
    char text[0x20];                            // +0x04
    BUTTONIMG *image;                           // +0x24
    int state;                                  // +0x28, the frame of the image
    int hover;                                  // +0x2c, 1: the mouse is on it
    unsigned int flags;                         // +0x30
    int x1;                                     // +0x34
    int y1;                                     // +0x38
    int x2;                                     // +0x3c
    int y2;                                     // +0x40
    BUTTONFN click;                             // +0x44
    SCROLLFN leave;                             // +0x48
    int bar;                                    // +0x4c, the index of its scroll bar
    SCROLLBAR *scroll;                          // +0x50
};

// A scroll bar (0x4c bytes at 0x7d3ae0).
struct SCROLLBAR {
    int x1;                                     // +0x00
    int y1;                                     // +0x04
    int x2;                                     // +0x08
    int y2;                                     // +0x0c
    int tx1;                                    // +0x10, the track between the arrows
    int ty1;                                    // +0x14
    int tx2;                                    // +0x18
    int ty2;                                    // +0x1c
    int min;                                    // +0x20
    int max;                                    // +0x24
    int page;                                   // +0x28
    int pos;                                    // +0x2c
    int unknown30;
    BUTTON *up;                                 // +0x34
    BUTTON *pageup;                             // +0x38
    BUTTON *thumb;                              // +0x3c
    BUTTON *pagedown;                           // +0x40
    BUTTON *down;                               // +0x44
    SCROLLFN changed;                           // +0x48
};

// A page of the command map (0x44 bytes, cmap.cpp's table at 0x624ab0).
struct CMAPPAGE {
    char name[0x30];
    void (*init)(void);                         // +0x30
    void (*draw)(void);                         // +0x34
    void (*close)(void);                        // +0x38
    void (*input)(void);                        // +0x3c
    int unknown40;
};

extern "C" {
void MenuMouse(int event);
int DrawWrapped(VIEWPORT *v, char *text, GAMEFONT *font, int x1, int y1, int x2, int y2, int color, int skip, int nowrap);
void ClearButtons(void);
BUTTON *AddButton(VIEWPORT *v, char *text, int x, int y, BUTTONFN click);
void SizeButton(BUTTON *b, int w, int h);
void DrawButtons(VIEWPORT *v);
void HoverButtons(int x, int y);
SCROLLBAR *AddScrollBar(VIEWPORT *v, char *text, int x, int y, int y2, SCROLLFN changed);
void PlaceThumb(SCROLLBAR *s);
void DrawScrollBars(VIEWPORT *v);
void ScrollClick(int count);
int FontHeight(int c, GAMEFONT *font);                           // 0x4f70b0
int TextWidth(char *text, GAMEFONT *font);                       // 0x4f7080
void ViewPoint(VIEWPORT *v, int *x, int *y);                 // 0x52ced0
void DrawMenuText(VIEWPORT *v, int x, int y, int a, char *text, GAMEFONT *font, int color, int b); // 0x52de40
void DrawFrame(VIEWPORT *v, int x1, int y1, int x2, int y2, int a, int color); // 0x52e2c0
void FillFrame(VIEWPORT *v, int x1, int y1, int x2, int y2, int a, int color, int fill); // 0x52e340
class GMaterial;
extern "C++" int Ghw_SelectMaterial(GMaterial *m, DWORD flags); // 0x5a9ca0 (glib.cpp)
extern "C++" void Ghw_SetColor(GCOLOR color);                             // 0x5a9d20
extern "C++" int Ghw_DrawRect(const float *uv, const float *rect);                       // 0x5aa550
void PlayMenuSound(int sound);                                  // 0x4be3a0
void Nothing(void);                                          // 0x5382e0
}

extern VIEWPORT g_Viewport;                                  // 0x9f72c0 (gameloop.cpp)
extern int g_CmapMouseX;                                     // 0x7cfe88
extern int g_CmapMouseY;                                     // 0x7cfe8c
extern int g_MouseDown;                                      // 0x7cfd70
extern int g_MouseEvents;                                    // 0x7cfd74, bit 0: a click
extern int g_Repeat;                                         // 0x7cfd78
extern int g_ButtonLeft;                                     // 0x7cfd7c, the margins of the text
extern int g_ButtonTextH;                                    // 0x7cfd80
extern int g_ButtonRight;                                    // 0x7cfd9c
extern BUTTONIMG g_UpImage;                                  // 0x7cfdcc
extern BUTTONIMG g_DownImage;                                // 0x7cfddc
extern int g_7cfe98, g_7cfe9c;                               // 0x7cfe98, 0x7cfe9c (cmap.cpp)
extern int g_Scroll1, g_Scroll2, g_Scroll3, g_Scroll5;       // 0x7cfec4, 0x7cfec8, 0x7cfecc, 0x7cfed4
extern int g_CmapDone;                                       // 0x7cfed8
extern int g_7cfe98, g_7cfe9c, g_7cfec4, g_7cfec8, g_7cfecc, g_7cfed4, g_7cfed8;
extern CMAPPAGE g_CmapPages[];                               // 0x624ab0
BUTTON *g_CurButton;                                         // 0x7c72d8
char g_InfoText[0x100];                                      // 0x7c72e0 (cmap.cpp)
SCROLLBAR *g_CurScroll;                                      // 0x7c73e0
char g_BuildingText[0x100];                                  // 0x7c73e4 (cmap.cpp; the size is not known:
                                                             // 0x8920 bytes to g_CmapPage)
int g_CmapPage;                                              // 0x7cfd04, -1: none
OBJECT *g_CmapSel;                                           // 0x7cfd08, the selected waypoint (control.cpp)
BUTTON *g_HoverButton;                                       // 0x7cfd60
BUTTON *g_LastButton;                                        // 0x7cfd64
int g_PressX;                                                // 0x7cfd68
int g_PressY;                                                // 0x7cfd6c
int g_MouseDown;                                             // 0x7cfd70
int g_MouseEvents;                                           // 0x7cfd74, bit 0: a click
int g_Repeat;                                                // 0x7cfd78
int g_ButtonLeft;                                            // 0x7cfd7c, the margins of the text
int g_ButtonTextH;                                           // 0x7cfd80
int g_ButtonRight;                                           // 0x7cfd9c
BUTTONIMG g_UpImage;                                         // 0x7cfdcc
BUTTONIMG g_DownImage;                                       // 0x7cfddc
extern SCROLLBAR g_ScrollBars[];                             // 0x7d3ae0
extern int g_NumButtons;                                     // 0x7e3fa0
extern int g_NumScrollBars;                                  // 0x7e74c0
extern BUTTON g_Buttons[256];                                // 0x7e76c8
extern GAMEFONT g_GameFonts[4];                                  // 0x95b9b0
extern int g_ClickSound;                                     // 0xa02208
extern char g_NoText[];                                      // 0x71e014

// 0x428b30: the mouse moves (1) or clicks (2) in the command map.
void MenuMouse(int event)
{
    if (event == 1) {
        g_CmapMouseX = g_MouseX * g_Viewport.width / 640;
        g_CmapMouseY = g_MouseY * g_Viewport.height / 480;
        if (g_CmapMouseX < 0)
            g_CmapMouseX = 0;
        else if (g_CmapMouseX >= g_Viewport.width)
            g_CmapMouseX = g_Viewport.width - 1;
        if (g_CmapMouseY < 0)
            g_CmapMouseY = 0;
        else if (g_CmapMouseY >= g_Viewport.height)
            g_CmapMouseY = g_Viewport.height - 1;
    } else if (event == 2) {
        g_MouseEvents |= 1;
    }
}

// 0x428be0: draws the text in the box, broken into lines at the spaces
// (nowrap: only at the ends of the lines); skips the first lines. Returns
// the number of lines.
int DrawWrapped(VIEWPORT *v, char *text, GAMEFONT *font, int x1, int y1, int x2, int y2, int color, int skip, int nowrap)
{
    int lines;
    int lineh;
    int y;
    int x;
    char *start;
    int len;
    int n;
    int w;
    int count;
    char sep;
    char c;
    char *s;
    char *d;
    char buf[256];

    lines = 0;
    lineh = FontHeight('A', font);
    ViewPoint(v, &x1, &y1);
    ViewPoint(v, &x2, &y2);
    x = x1;
    y = y1;
    start = text;
    sep = nowrap ? -1 : ' ';
    for (;;) {
        s = start;
        d = buf;
        n = 0;
        do {
            len = n;
            do {
                c = *s;
                *d++ = c;
                s++;
            } while (c != sep && c && c != '~' && c != '\r' && c != '\n');
            *--d = 0;
            w = TextWidth(buf, font);
            n = s - start;
            *d++ = ' ';
        } while (w < x2 - x1 && c != '~' && c != '\r' && c != '\n' && c);
        if (nowrap)
            len = n - 1;
        else if (w < x2 - x1)
            len = n - 1;
        count = len;
        if (skip > 0) {
            skip--;
        } else if (count > 0) {
            strncpy(buf, start, count);
            buf[count] = 0;
            if (y + lineh < y2) {
                DrawMenuText(v, x, y, 0, buf, font, color, 0);
                y = y + lineh + 2;
            }
        }
        start += count;
        if (c == '~' || c == '\r' || c == '\n')
            start++;
        lines++;
        if (!c)
            return lines;
    }
}

// 0x428d80: removes all the buttons and the scroll bars.
void ClearButtons(void)
{
    int i;

    g_7cfe98 = 0;
    g_7cfe9c = 0;
    g_Scroll1 = 0;
    g_Scroll2 = 0;
    g_Scroll5 = 0;
    g_Scroll3 = 0;
    if (g_CmapPage != -1)
        g_CmapPages[g_CmapPage].close();
    for (i = 0; i < 256; i++)
        g_Buttons[i].used = 0;
    g_NumButtons = 0;
    g_HoverButton = 0;
    for (i = 0; i < g_NumScrollBars; i++) {
        if (g_ScrollBars[i].up >= g_Buttons && g_ScrollBars[i].up < g_Buttons + 256) {
            g_ScrollBars[i].up->used = 0;
            g_NumButtons--;
        }
        if (g_ScrollBars[i].pageup >= g_Buttons && g_ScrollBars[i].pageup < g_Buttons + 256) {
            g_ScrollBars[i].pageup->used = 0;
            g_NumButtons--;
        }
        if (g_ScrollBars[i].thumb >= g_Buttons && g_ScrollBars[i].thumb < g_Buttons + 256) {
            g_ScrollBars[i].thumb->used = 0;
            g_NumButtons--;
        }
        if (g_ScrollBars[i].pagedown >= g_Buttons && g_ScrollBars[i].pagedown < g_Buttons + 256) {
            g_ScrollBars[i].pagedown->used = 0;
            g_NumButtons--;
        }
        if (g_ScrollBars[i].down >= g_Buttons && g_ScrollBars[i].down < g_Buttons + 256) {
            g_ScrollBars[i].down->used = 0;
            g_NumButtons--;
        }
    }
    g_NumScrollBars = 0;
    g_LastButton = 0;
    g_CmapDone = 0;
    g_CmapSel = 0;
}

// 0x428ea0: a button with a text; the last free entry.
BUTTON *AddButton(VIEWPORT *v, char *text, int x, int y, BUTTONFN click)
{
    int i;

    g_CurButton = 0;
    for (i = 0; i < 256; i++)
        if (!g_Buttons[i].used)
            g_CurButton = &g_Buttons[i];
    if (!g_CurButton)
        return 0;
    strcpy(g_CurButton->text, text);
    g_CurButton->used = 1;
    g_CurButton->x1 = x;
    g_CurButton->y1 = y;
    x += g_ButtonLeft;
    x += TextWidth(text, &g_GameFonts[1]);
    y += (g_ButtonTextH + 2) * v->width / 800;
    g_CurButton->x2 = g_ButtonRight + x;
    g_CurButton->y2 = y;
    g_CurButton->click = click;
    g_CurButton->leave = Nothing;
    g_CurButton->state = 0;
    g_CurButton->hover = 0;
    g_CurButton->flags = 1;
    g_CurButton->scroll = 0;
    g_NumButtons++;
    return g_CurButton;
}

// 0x428fd0
void SizeButton(BUTTON *b, int w, int h)
{
    if (w)
        b->x2 = b->x1 + w;
    if (h)
        b->y2 = b->y1 + h;
}

// Draws the frame of the image of a button at x, y. An inline function:
// each expansion has its own rectangles, and the colour object is a
// local, thus VC6 keeps the colour in a register across the first call.
inline void DrawButtonImage(BUTTONIMG *img, int x, int y, int frame, unsigned long color)
{
    float uv[4];
    float rc[4];
    GCOLOR c(color);

    uv[0] = 0;
    uv[1] = frame * 0.25f;
    uv[2] = 1.0f;
    uv[3] = (frame + 1) * 0.25f;
    rc[0] = x + 0.5f;
    rc[1] = y + 0.5f;
    rc[2] = img->width + (float)x + 0.5f;
    rc[3] = img->height + (float)y + 0.5f;
    Ghw_SelectMaterial((GMaterial *)img->tex, 0x300000);
    Ghw_SetColor(c);
    Ghw_DrawRect(uv, rc);
}

// near (777 of 777 bytes, 4 instructions): in the arm without 0x80,
// retail loads the width of the image, then x2, then x1, and subtracts
// the width first; ours loads x1, x2, the width and subtracts x1 first.
// Found in wave 5: the image is read from the button each time (this
// gives the bias +0x24 of the loop pointer), the inline function above,
// `left` for the start of the text, `x = b->x1 + 2` before `y += 2`,
// `&=` and a new read for the flags at the end, y1 read again for the
// centre. Tried for the rest (no change): a local for the image, for the
// width or for the two sizes, the terms of the difference in each order,
// two statements, x1 in x first (other registers).
// 0x429000
void DrawButtons(VIEWPORT *v)
{
    BUTTON *b;
    int i;
    int color;
    int frame;
    int x;
    int y;
    int w;
    int left;
    unsigned int flags;

    for (i = 0x100, b = g_Buttons; i; i--, b++) {
        if (!b->used)
            continue;
        flags = b->flags;
        y = b->y1;
        if (flags & 0x200)
            color = b->state ? 0xff00 : 0x4b00;
        else
            color = 0x9600;
        if ((flags & 5) == 4) {
            frame = b->state;
            if (b->hover == 1)
                frame += 2;
            if (flags & 0x80) {
                y += 2;
                x = (b->x2 + b->x1 - b->image->width) >> 1;
            } else {
                x = (b->x2 - b->image->width - b->x1 + 1) / 2 - 1 + b->x1;
                y = (b->y2 - b->image->height - b->y1 + 1) / 2 - 1 + b->y1;
            }
            DrawButtonImage(b->image, x, y, frame, 0xff7f7f7f);
        } else if ((flags & 5) == 5) {
            frame = b->state;
            if (b->hover == 1)
                frame += 2;
            x = b->x1 + 2;
            y += 2;
            DrawButtonImage(b->image, x, y, frame, 0xff7f7f7f);
            left = b->image->width + 2 + x;
            w = TextWidth(b->text, &g_GameFonts[3]);
            if (b->flags & 0x40)
                x = b->x2 - g_ButtonRight - w;
            else if (b->flags & 0x20)
                x = (b->x2 - w + left) >> 1;
            else
                x = left;
            DrawMenuText(v, x, y, 0, b->text, &g_GameFonts[3], color, 0);
        } else if ((flags & 5) == 1) {
            w = TextWidth(b->text, &g_GameFonts[3]);
            if (b->flags & 0x40)
                x = b->x2 - g_ButtonRight - w;
            else if (b->flags & 0x20)
                x = (b->x2 + b->x1 - w) >> 1;
            else
                x = b->x1 + g_ButtonLeft;
            y += 2;
            DrawMenuText(v, x, y, 0, b->text, &g_GameFonts[3], color, 0);
        }
        b->flags &= ~0x1000;
        if (!(b->flags & 0x80))
            DrawFrame(v, b->x1, b->y1, b->x2 + 1, b->y2 + 1, 0, 0xff00);
    }
}

// near: retail keeps g_HoverButton in ecx and the address of the button
// in edx (ours: the other way), and reloads the two globals in the other
// order. Tried: a pointer to the button (as a local, as the loop
// variable), the operands of the compares.
// Wave 5: a local for the hover button with the global set after the
// loop (341 bytes: the second store goes), with a pointer loop (336).
// 0x429310: the mouse is at x, y.
void HoverButtons(int x, int y)
{
    int i;

    g_HoverButton = 0;
    for (i = 0; i < 256; i++)
        if (g_Buttons[i].used && x >= g_Buttons[i].x1 && x <= g_Buttons[i].x2
            && y >= g_Buttons[i].y1 && y <= g_Buttons[i].y2)
            g_HoverButton = &g_Buttons[i];
    if (g_HoverButton != g_LastButton) {
        if (g_LastButton)
            g_LastButton->hover = 0;
        if (g_HoverButton) {
            if (!(g_HoverButton->flags & 0x100))
                g_HoverButton->hover = 1;
            g_PressX = x;
            g_PressY = y;
        }
        g_Repeat = 0;
    } else {
        if (g_HoverButton && !(g_HoverButton->flags & 0x100)) {
            g_HoverButton->hover = 1;
            if (g_MouseDown == 1 && g_MouseEvents != 1) {
                g_CurButton = g_HoverButton;
                PlayMenuSound(g_ClickSound);
                g_HoverButton->click(g_Repeat);
                g_HoverButton->flags |= 0x1000;
                g_Repeat++;
            } else {
                g_PressX = x;
                g_PressY = y;
            }
        }
        if (g_MouseEvents) {
            g_CurButton = g_HoverButton;
            g_LastButton = g_HoverButton;
            return;
        }
    }
    if (g_LastButton) {
        if (!(g_LastButton->flags & 0x100)) {
            g_CurButton = g_LastButton;
            g_LastButton->leave();
        }
        g_Repeat = 0;
    }
    g_CurButton = g_HoverButton;
    g_LastButton = g_HoverButton;
}

// 0x429470: a scroll bar of five buttons: the arrows, the track above
// and below the thumb, and the thumb.
// It returns the scroll bar: this gives the order of the last two stores.
SCROLLBAR *AddScrollBar(VIEWPORT *v, char *text, int x, int y, int y2, SCROLLFN changed)
{
    BUTTON *b;

    g_ScrollBars[g_NumScrollBars].x1 = x;
    g_ScrollBars[g_NumScrollBars].y1 = y;
    g_ScrollBars[g_NumScrollBars].x2 = g_UpImage.width + x;
    g_ScrollBars[g_NumScrollBars].y2 = y2;
    g_ScrollBars[g_NumScrollBars].tx1 = x;
    g_ScrollBars[g_NumScrollBars].ty1 = g_UpImage.height - 1 + y;
    g_ScrollBars[g_NumScrollBars].tx2 = g_UpImage.width + x;
    g_ScrollBars[g_NumScrollBars].ty2 = y2 - g_DownImage.height;
    b = AddButton(v, g_NoText, x - 1, y, ScrollClick);
    b->flags |= 4;
    b->image = &g_UpImage;
    b->bar = g_NumScrollBars;
    b->flags &= ~1;
    b->flags |= 0x80;
    b->scroll = &g_ScrollBars[g_NumScrollBars];
    g_ScrollBars[g_NumScrollBars].up = b;
    b = AddButton(v, g_NoText, x, g_UpImage.height + y, ScrollClick);
    b->bar = g_NumScrollBars;
    b->flags = 0x80;
    b->scroll = &g_ScrollBars[g_NumScrollBars];
    g_ScrollBars[g_NumScrollBars].pageup = b;
    b = AddButton(v, g_NoText, x, g_UpImage.height + y, ScrollClick);
    b->bar = g_NumScrollBars;
    b->flags = 0x80;
    b->scroll = &g_ScrollBars[g_NumScrollBars];
    g_ScrollBars[g_NumScrollBars].thumb = b;
    b = AddButton(v, g_NoText, x, g_UpImage.height + y, ScrollClick);
    b->bar = g_NumScrollBars;
    b->flags = 0x80;
    b->scroll = &g_ScrollBars[g_NumScrollBars];
    g_ScrollBars[g_NumScrollBars].pagedown = b;
    b = AddButton(v, g_NoText, x - 1, y2 - g_DownImage.height + 1, ScrollClick);
    b->flags |= 4;
    b->image = &g_DownImage;
    b->bar = g_NumScrollBars;
    b->flags &= ~1;
    b->flags |= 0x80;
    b->scroll = &g_ScrollBars[g_NumScrollBars];
    g_ScrollBars[g_NumScrollBars].down = b;
    g_ScrollBars[g_NumScrollBars].changed = changed;
    g_CurScroll = &g_ScrollBars[g_NumScrollBars];
    g_NumScrollBars++;
    return g_CurScroll;
}

// 0x4296e0: places the thumb and the track buttons at the position.
void PlaceThumb(SCROLLBAR *s)
{
    int x1 = s->tx1 + 1;
    int x2 = s->tx2 - 2;
    int top = s->ty1 + 3;
    int bottom = s->ty2;
    int h = bottom - top;
    int off = s->pos - s->min;
    int a = off * h / (s->max - s->min) + top;
    int b = (s->page + off) * h / (s->max - s->min) + top;

    if (b > bottom)
        b = bottom;
    s->pageup->x1 = x1;
    s->pageup->y1 = top;
    s->pageup->x2 = x2;
    s->pageup->y2 = a;
    s->thumb->x1 = x1;
    s->thumb->y1 = a;
    s->thumb->x2 = x2;
    s->thumb->y2 = b;
    s->pagedown->x1 = x1;
    s->pagedown->y1 = b;
    s->pagedown->x2 = x2;
    s->pagedown->y2 = bottom;
}

// 0x4297a0
void DrawScrollBars(VIEWPORT *v)
{
    int i;
    int x1;
    int y1;
    int x2;
    int y2;
    int h;
    int range;
    int off;
    int a;
    int b;

    for (i = 0; i < g_NumScrollBars; i++) {
        x1 = g_ScrollBars[i].tx1;
        y1 = g_ScrollBars[i].ty1 + 2;
        x2 = g_ScrollBars[i].tx2 - 1;
        y2 = g_ScrollBars[i].ty2 + 1;
        DrawFrame(v, x1, y1, x2, y2, 0, 0x9600);
        x1++;
        x2--;
        y1++;
        y2--;
        h = y2 - y1;
        range = g_ScrollBars[i].max - g_ScrollBars[i].min;
        if (!range)
            range = 1;
        off = g_ScrollBars[i].pos - g_ScrollBars[i].min;
        a = off * h / range + y1;
        b = (g_ScrollBars[i].page + off) * h / range + y1;
        if (b > y2)
            b = y2;
        FillFrame(v, x1, a, x2, b, 0, 0x9600, 0x4b00);
    }
}

// 0x429890: a button of a scroll bar is pressed (count: the frames that
// it is held; the arrows and the track wait 10 frames to repeat).
void ScrollClick(int count)
{
    SCROLLBAR *s = &g_ScrollBars[g_CurButton->bar];
    int dy;
    int old;
    int y1, y2;

    if (g_CurButton != s->thumb && count > 0 && count < 10)
        return;
    g_CurScroll = s;
    if (g_CurButton == s->up) {
        if (s->pos > s->min) {
            s->pos--;
            s->changed();
            PlaceThumb(s);
        }
    } else if (g_CurButton == s->down) {
        if (s->page + s->pos < s->max) {
            s->pos++;
            s->changed();
            PlaceThumb(s);
        }
    } else if (g_CurButton == s->pageup) {
        s->pos -= s->page;
        if (s->pos < 0)
            s->pos = 0;
        s->changed();
        PlaceThumb(s);
    } else if (g_CurButton == s->pagedown) {
        s->pos += s->page;
        if (s->pos + s->page > s->max)
            s->pos = s->max - s->page;
        if (s->pos < 0)
            s->pos = 0;
        s->changed();
        PlaceThumb(s);
    } else if (g_CurButton == s->thumb) {
        y2 = s->ty2;
        dy = g_CmapMouseY - g_PressY;
        y1 = s->ty1 + 3;
        if (dy > 0) {
            s->pos += (s->max - s->min) * dy / (y2 - y1);
            if (s->pos + s->page > s->max)
                s->pos = s->max - s->page;
            if (s->pos < 0)
                s->pos = 0;
            old = s->thumb->y1;
            PlaceThumb(s);
            g_PressY += s->thumb->y1 - old;
            s->changed();
        } else if (dy < 0) {
            s->pos += (s->max - s->min) * dy / (y2 - y1);
            if (s->pos < 0)
                s->pos = 0;
            old = s->thumb->y1;
            PlaceThumb(s);
            g_PressY += s->thumb->y1 - old;
            s->changed();
        }
    }
}
