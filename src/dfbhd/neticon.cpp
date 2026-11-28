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

extern "C" {
void Report(char *text, int color, int unknown);             // 0x462eb0
int PositionCrc(int x, int y, int z);                        // 0x4c6050
void InitImage(IMAGEFILE *img);                              // 0x4ed560
int LoadTGA(IMAGEFILE *img, char *name);                     // 0x4ecd70
void FreeImage(IMAGEFILE *img);                              // 0x4ec3f0
void *NewTexture(void);                                      // 0x5acd30
void CreateTexture(void *tex, void *data, int w, int h, int frameh, int format, int flags); // 0x5acf30
void NameTexture(void *tex, char *name);                     // 0x5acda0
void FreeTexture(void *tex);                                 // 0x5acdc0
void DrawTexture(void *tex, SRECT *r, int color, int frame); // 0x5acef0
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
// The last position that the client sent (0x71f4a8).
struct POSREC {
    int x, y, z;
    int time;
};

extern POSREC g_LastPos;                                     // 0x71f4a8
extern int g_7c72cc;                                         // 0x7c72cc

extern int g_Multiplayer;                                    // 0x9f2188
extern int g_ReplayLevelOn;                                  // 0x9f2194
extern int g_ScreenW;                                        // 0xf65520
extern int g_ScreenH;                                        // 0xf65524
extern OBJECT *g_Player;                                     // 0x96c290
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
        tex = NewTexture();
        if (tex) {
            CreateTexture(tex, img.data, img.width, img.height, img.height / 4, 0x451, 0x140000);
            NameTexture(tex, "ClientNetIcon");
        }
        FreeImage(&img);
    }
}

// 0x427bb0
void CNetIcon::Free()
{
    if (tex) {
        FreeTexture(tex);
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

    if (g_Multiplayer && g_ReplayLevelOn && (t = tex) != 0 && (a = alpha) != 0) {
        x = (int)(10.0f * (g_ScreenW * 0.0015625f));
        y = (int)(20.0f * (g_ScreenH * 0.00208333333f));
        w = (g_ScreenW << 5) / 800;
        h = (g_ScreenH << 4) / 600;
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
        DrawTexture(t, &r, a << 24, f);
    }
}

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

// 0x427d90: the server asks for the CRC of a position.
void MsgCheckPos(int from, int *msg)
{
    int x = *msg++;
    int y = *msg++;
    int z = *msg++;
    int crc = PositionCrc(x, y, z);

    g_Msg.len = BuildMsg4((int *)g_Msg.data, 0x400, x, y, z, crc);
    g_Net.Send(0x36, 1, -1, g_Msg.data, g_Msg.len);
}

// 0x427df0
void SendPoofState(void)
{
    ((int *)g_Msg.data)[0] = g_Poof == 0;
    ((int *)g_Msg.data)[1] = 0;
    SendMsg(0x38, 8);
}

// 0x427e40
void SendUnknown3b(int v)
{
    *(int *)g_Msg.data = v;
    SendMsg(0x3b, 4);
}

// 0x427e70
void SendUnknown41(int v)
{
    *(int *)g_Msg.data = v;
    SendMsg(0x41, 4);
}

// 0x427ea0
void SendPoof(void)
{
    if (g_Poof && (g_Player->flags & 2)) {
        ((int *)g_Msg.data)[0] = 0;
        ((int *)g_Msg.data)[1] = 0;
        SendMsg(0x38, 8);
    } else {
        ((int *)g_Msg.data)[0] = 1;
        ((int *)g_Msg.data)[1] = 1;
        SendMsg(0x38, 8);
    }
}

// 0x427f20
void MsgPoof(int from, int *msg)
{
    if (*msg) {
        g_Poof = 1;
        Report("!Poof!", g_ReportColor, 0x3a2);
    } else {
        g_Poof = 0;
        g_Player->flags &= ~2;
        Report("!Unpoof!", g_ReportColor, 0x3a2);
    }
}

// 0x427f80: the slots of the game (1: free; the server sends 0 or 2).
void MsgSlots(int from, unsigned char *msg)
{
    unsigned char n;
    unsigned char slot;
    unsigned char state;
    int i;

    for (i = 0; i < 60; i++)
        g_Slots[i] = 1;
    n = *msg++;
    for (i = 0; i < n; i++) {
        slot = *msg++;
        state = *msg++;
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
        g_Player->pos.x = x;
        g_Player->pos.y = y;
        g_Player->pos.z = z;
        g_Player->yaw = yaw;
        g_Player->pitch = pitch;
        g_Player->roll = roll;
        Report("!Presto!", g_ReportColor, 0x3a2);
    } else {
        Report("!Fizzle!", g_ReportColor, 0x3a2);
    }
}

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

// 0x4280f0: sends the position of the player.
void SendFullPos(void)
{
    POSREC pos;

    if (g_Multiplayer && g_Player && !g_ClientUnknown6239e0 && !(g_Player->flags & 4)) {
        g_LastPos.x = g_Player->pos.x;
        g_LastPos.y = g_Player->pos.y;
        g_LastPos.z = g_Player->pos.z;
        g_LastPos.time = g_7c72cc;
        pos.x = g_LastPos.x;
        pos.y = g_LastPos.y;
        pos.z = g_LastPos.z;
        pos.time = g_LastPos.time;
        g_Msg.len = BuildPosMsg((int *)g_Msg.data, 0x400, (int *)&pos);
        g_Net.Send(0x3e, 1, 0, g_Msg.data, g_Msg.len);
    }
}

// 0x428190: sends the move of the player since the last position.
void SendDeltaPos(void)
{
    if (g_Multiplayer && g_Player && !g_ClientUnknown6239e0 && !(g_Player->flags & 4)) {
        ((short *)g_Msg.data)[0] = g_Player->pos.x - g_LastPos.x;
        ((short *)g_Msg.data)[1] = g_Player->pos.y - g_LastPos.y;
        ((short *)g_Msg.data)[2] = g_Player->pos.z - g_LastPos.z;
        g_LastPos.x = g_Player->pos.x;
        g_LastPos.y = g_Player->pos.y;
        g_LastPos.z = g_Player->pos.z;
        g_Msg.len = 6;
        g_Net.Send(0x3d, 1, 0, g_Msg.data, 6);
    }
}

// 0x428230
void SendPos(void)
{
    if (g_Multiplayer && g_Player && !g_ClientUnknown6239e0 && !(g_Player->flags & 4)) {
        if (abs(g_Player->pos.x - g_LastPos.x) < 0x7fff
            && abs(g_Player->pos.y - g_LastPos.y) < 0x7fff
            && abs(g_Player->pos.z - g_LastPos.z) < 0x7fff)
            SendDeltaPos();
        else
            SendFullPos();
    }
}
