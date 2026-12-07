// farp.cpp -- the FARP (the forward arming and refuelling point of the
// helicopters): the rearm points of farppos.def, the rearm of the bays
// (Hellfirecount, Stingercount), the shared file mapping of the FARP.
// Reconstructed for dfsrc from dfbhd.exe (0x446f60..0x449870).

#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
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

extern int g_FarpPosX;                                       // 0x817410
extern int g_FarpPosY;                                       // 0x817414
extern int g_FarpSizeX;                                      // 0x817418
extern int g_FarpSizeY;                                      // 0x81741c
extern unsigned int g_FarpColor;                             // 0x817420
extern unsigned int g_FarpFontColor;                         // 0x817424
extern unsigned int g_FarpHighlight;                         // 0x817428
extern unsigned int g_FarpGrayed;                            // 0x81742c
extern int g_FarpHydra[2];                                   // 0x817430
extern int g_FarpStinger[2];                                 // 0x817438
extern int g_FarpHellfire[2];                                // 0x817440
extern int g_FarpHardPoint[2];                               // 0x817448
extern int g_FarpArmX[14];                                   // 0x817464
extern int g_FarpArmY[14];                                   // 0x81749c
extern int g_FarpIconX[17];                                  // 0x8174d4
extern int g_FarpIconY[17];                                  // 0x817518
// The menu of the FARP (0x446fc0).
struct VIEWPORT;
struct GAMEFONT;
extern VIEWPORT g_Viewport;                                  // 0x9f72c0 (gameloop.cpp)
extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (main.cpp)
int g_FarpCounts[4];                                         // 0x817350, the counts of the weapons
int g_FarpHardPoints[30];                                    // 0x817398, the kind of each hard point
extern "C" {
void Hook467990(OBJECT *obj, char *bays);                    // 0x467990 (main.cpp)
void DrawTextBox3(VIEWPORT *view, int x, int y, int x2, int y2, char *text, int color); // 0x4b5b70
void DrawHudQuad(int x, int y, int w, int h, int tw, int th, int mat, unsigned int color); // 0x502a60 (hud.h)
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
void ViewPoint(VIEWPORT *view, int *x, int *y);              // 0x52ced0
void ViewPointInv(VIEWPORT *view, int *x, int *y);           // 0x52cf20
void DrawFontText(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6cd0
void DrawFontText2(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6dc0
void TextSize(char *text, GAMEFONT *font, int *width, int *height); // 0x4f70e0
void DrawViewLine(VIEWPORT *view, int x1, int y1, int a1, int x2, int y2, int a2, int color); // 0x52d600
}
#define FARPFONT(n) ((GAMEFONT *)((char *)g_GameFonts + (n) * 0x18))

// The colour of an item of the FARP: on or grayed.
#define FARPON(on) ((on) ? g_FarpColor : g_FarpGrayed)

// 0x446fc0: draws the menu of the FARP: its frame, its pieces (the fuel,
// the bays, the hard points of the helicopter and what they hold), the
// options (the selected one in the highlight colour, the ones that the
// server does not allow grayed), the instruction, the accept option with
// its hot key underlined and the counts of the weapons. 0 when it is not
// open or has no model.
// near: the place of two merged blocks in the tests of the options (4
// blocks, 7 bytes): retail keeps the `test; jne; color = g_FarpGrayed` of
// option 4 and of option 5 and jumps to them from options 1 and 2; ours
// keeps those of options 1 and 2 (not tried: other forms of the chain).
// In the loop of the hard points the volatile read of g_FarpGrayed makes
// VC6 keep g_FarpHighlight in ebx, as retail (without it VC6 keeps
// g_FarpGrayed in ebx).
int FarpDrawMenu(void)
{
    int x0;
    int y0;
    int w;
    int h;
    int sx;
    int sy;
    int n;
    int i;
    int dw;
    int dh;
    int tw;
    int th;
    int sw;
    int sh;
    unsigned int color;
    int *m;
    char *str;
    int x;
    int y;
    int x2;
    int y2;
    char text[64];

    if (!g_817644)
        return 0;
    Hook467990(g_PlayerState.player, g_817348);
    x0 = g_FarpPosX;
    y0 = g_FarpPosY;
    w = g_FarpSizeX;
    h = g_FarpSizeY;
    DrawTextBox3(&g_Viewport, x0 - 0x14, y0 - 0x14, x0 + w + 0x28, y0 + h + 0x28, "Farp", 0xff);
    m = g_FarpModels[0];
    if (!m[0])
        return 0;
    DrawHudQuad(x0, y0, m[1], m[2], w, h, m[0], g_FarpColor);
    sx = FixedDiv(w, m[1]);
    sy = FixedDiv(h, m[2]);
    if (!*(int *)g_817348 || !g_817450[4])
        n = 6;
    else {
        m = g_FarpModels[8];
        dw = FixedMul(sx, m[1]);
        dh = FixedMul(sy, m[2]);
        x = x0 + FixedMul(sx, g_FarpIconX[14]);
        y = y0 + FixedMul(sy, g_FarpIconY[14]);
        DrawHudQuad(x, y, m[1], m[2], dw, dh, m[0], g_FarpColor);
        n = 14;
    }
    m = g_FarpModels[5];
    dw = FixedMul(sx, m[1]);
    dh = FixedMul(sy, m[2]);
    x = x0 + FixedMul(sx, g_FarpIconX[7]);
    y = y0 + FixedMul(sy, g_FarpIconY[7]);
    DrawHudQuad(x, y,
        m[1], m[2], dw, dh, m[0], FARPON(g_817450[1]));
    x = x0 + FixedMul(sx, g_FarpIconX[8]);
    y = y0 + FixedMul(sy, g_FarpIconY[8]);
    DrawHudQuad(x, y,
        m[1], m[2], dw, dh, m[0], FARPON(g_817450[2]));
    x = x0 + FixedMul(sx, g_FarpIconX[9]);
    y = y0 + FixedMul(sy, g_FarpIconY[9]);
    DrawHudQuad(x, y,
        m[1], m[2], dw, dh, m[0], FARPON(g_817450[3]));
    m = g_FarpModels[6];
    dw = FixedMul(sx, m[1]);
    dh = FixedMul(sy, m[2]);
    x = x0 + FixedMul(sx, g_FarpIconX[10]);
    y = y0 + FixedMul(sy, g_FarpIconY[10]);
    DrawHudQuad(x, y,
        m[1], m[2], dw, dh, m[0], FARPON(g_817450[1]));
    x = x0 + FixedMul(sx, g_FarpIconX[11]);
    y = y0 + FixedMul(sy, g_FarpIconY[11]);
    DrawHudQuad(x, y,
        m[1], m[2], dw, dh, m[0], FARPON(g_817450[2]));
    x = x0 + FixedMul(sx, g_FarpIconX[12]);
    y = y0 + FixedMul(sy, g_FarpIconY[12]);
    DrawHudQuad(x, y,
        m[1], m[2], dw, dh, m[0], FARPON(g_817450[3]));
    color = FARPON(g_817450[4]);
    m = g_FarpModels[7];
    dw = FixedMul(sx, m[1]);
    dh = FixedMul(sy, m[2]);
    x = x0 + FixedMul(sx, g_FarpIconX[13]);
    y = y0 + FixedMul(sy, g_FarpIconY[13]);
    DrawHudQuad(x, y, m[1], m[2], dw, dh, m[0], color);
    for (i = 0; i < n; i++) {
        switch (g_FarpHardPoints[i]) {
        case 5:
            m = g_FarpModels[4];
            if (g_817450[3])
                color = g_FarpHighlight;
            else
                color = *(volatile unsigned int *)&g_FarpGrayed;
            break;
        case 3:
            m = g_FarpModels[2];
            if (g_817450[1])
                color = g_FarpHighlight;
            else
                color = *(volatile unsigned int *)&g_FarpGrayed;
            break;
        case 1:
            m = g_FarpModels[3];
            if (g_817450[2])
                color = g_FarpHighlight;
            else
                color = *(volatile unsigned int *)&g_FarpGrayed;
            break;
        default:
            continue;
        }
        if (m) {
            dw = FixedMul(sx, m[1]);
            dh = FixedMul(sy, m[2]);
            x = x0 + FixedMul(sx, g_FarpArmX[i]);
            y = y0 + FixedMul(sy, g_FarpArmY[i]);
            DrawHudQuad(x, y, m[1], m[2], dw, dh, m[0], color);
        }
    }
    m = g_FarpModels[1];
    sw = FixedMul(sx, m[1]);
    sh = FixedMul(sy, m[2]);
    for (i = 0; i < 7; i++) {
        x = x0 + FixedMul(sx, g_FarpIconX[i]);
        y = y0 + FixedMul(sy, g_FarpIconY[i]);
        color = g_FarpFontColor;
        if (i == g_81734c) {
            color = g_FarpHighlight;
            DrawHudQuad(x, y, m[1], m[2], sw, sh, m[0], g_FarpHighlight);
        }
        sprintf(text, "fp_Opt%1d", i + 1);
        str = MenuText("farp", text);
        if (i == 1) {
            if (!g_817450[1])
                color = g_FarpGrayed;
        } else if (i == 2) {
            if (!g_817450[2])
                color = g_FarpGrayed;
        } else if (i == 3) {
            if (!g_817450[3])
                color = g_FarpGrayed;
        } else if (i == 4) {
            if (!g_817450[4])
                color = g_FarpGrayed;
        } else if (i == 5) {
            if (!g_817450[1] || !g_817450[2] || !g_817450[3])
                color = g_FarpGrayed;
        } else if (i == 6) {
            if (!g_817450[1] || !g_817450[2] || !g_817450[3] || !g_817450[4])
                color = g_FarpGrayed;
        }
        x += 0x1e;
        ViewPoint(&g_Viewport, &x, &y);
        DrawFontText(FARPFONT(2), x, y, str, color, 0);
    }
    color = g_FarpFontColor;
    x = x0 + FixedMul(sx, g_FarpIconX[16]);
    y = y0 + FixedMul(sy, g_FarpIconY[16]);
    str = MenuText("farp", "Fp_instruct");
    ViewPoint(&g_Viewport, &x, &y);
    DrawFontText(FARPFONT(1), x, y, str, color, 0);
    if (g_81734c == 7)
        color = g_FarpHighlight;
    x = x0 + FixedMul(sx, g_FarpIconX[15]);
    y = y0 + FixedMul(sy, g_FarpIconY[15]);
    str = MenuText("farp", "fp_accept");
    ViewPoint(&g_Viewport, &x, &y);
    DrawFontText2(FARPFONT(2), x, y, str, color, 0);
    TextSize(str, FARPFONT(2), &tw, &th);
    text[0] = str[0];
    text[1] = 0;
    TextSize(text, FARPFONT(2), &x2, &y2);
    x -= tw / 2;
    y2 += y;
    x2 += x;
    y = y2;
    ViewPointInv(&g_Viewport, &x, &y);
    ViewPointInv(&g_Viewport, &x2, &y2);
    x += 2;
    x2 += 2;
    y2 -= 5;
    y -= 5;
    ViewPoint(&g_Viewport, &x, &y);
    ViewPoint(&g_Viewport, &x2, &y2);
    DrawViewLine(&g_Viewport, x, y, 0, x2, y, 0, color);
    sprintf(text, "%d", g_FarpCounts[0]);
    x = x0 + FixedMul(sx, g_FarpHydra[0]);
    y = y0 + FixedMul(sy, g_FarpHydra[1]);
    ViewPoint(&g_Viewport, &x, &y);
    DrawFontText2(FARPFONT(2), x, y, text, g_817450[1] ? g_FarpHighlight : g_FarpGrayed, 0);
    sprintf(text, "%d", g_FarpCounts[1]);
    x = x0 + FixedMul(sx, g_FarpStinger[0]);
    y = y0 + FixedMul(sy, g_FarpStinger[1]);
    ViewPoint(&g_Viewport, &x, &y);
    DrawFontText2(FARPFONT(2), x, y, text, g_817450[2] ? g_FarpHighlight : g_FarpGrayed, 0);
    sprintf(text, "%d", g_FarpCounts[2]);
    x = x0 + FixedMul(sx, g_FarpHellfire[0]);
    y = y0 + FixedMul(sy, g_FarpHellfire[1]);
    ViewPoint(&g_Viewport, &x, &y);
    DrawFontText2(FARPFONT(2), x, y, text, g_817450[3] ? g_FarpHighlight : g_FarpGrayed, 0);
    sprintf(text, "%d", g_FarpCounts[3]);
    x = x0 + FixedMul(sx, g_FarpHardPoint[0]);
    y = y0 + FixedMul(sy, g_FarpHardPoint[1]);
    ViewPoint(&g_Viewport, &x, &y);
    DrawFontText2(FARPFONT(2), x, y, text, g_FarpHighlight, 0);
    return 1;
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

// 0x447af0: near: one byte. Refuels and rearms the helicopter of the player.
// Two locals with the value of g_Replay (`replay` for the first test,
// `client` for the test in the else) keep retail's second test: the size and
// all instructions are retail's. What is left: the `jne` of the first test
// goes to the `cmp` after the second test, retail's goes to the second test
// (75 45 / 75 49). Tried without result: one local (VC6 drops the second
// test fully), g_Replay read again in the else or in the two tests (other
// registers), an unsigned `client`, `client = replay != 0`, `host =
// !replay`, a ternary, the reversed condition with the branches exchanged,
// a `switch (replay)` that falls through, an inline function for the block.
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
            int client = g_Replay;
            OBJECT *player = g_PlayerState.player;

            if (!replay && g_9f2194 && obj == player) {
                g_Msg.len = BuildObjState(g_Msg.data, 0x400, player, 2);
                if (g_Msg.len > 0)
                    NetSend(10, 1, -1, g_Msg.data, g_Msg.len);
            } else if (client && obj == player)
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

// 0x447e00: near: one byte, as 0x447af0 (the target of the first `jne`:
// 75 42 / 75 46; read the note there). The helicopter of the player lands at the FARP (it is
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
        int client = g_Replay;
        OBJECT *player = g_PlayerState.player;

        if (!replay && g_9f2194 && obj == player) {
            g_Msg.len = BuildObjState(g_Msg.data, 0x400, player, 2);
            if (g_Msg.len > 0)
                NetSend(10, 1, -1, g_Msg.data, g_Msg.len);
        } else if (client && obj == player)
            LimitLoadout(obj);
    }
    FarpPlayer(obj);
}

// 0x447f20: rearms (1), unloads one (-1) or all (0) of the bays of a
// helicopter.
int FarpBays(OBJECT *obj, int how)
{
    int bay;

    if (!g_71e4f1)
        return 0;
    if (how == 1) {
        bay = FreeBay(obj);
        if (bay == -1)
            return 0;
        SetBay(obj, 3, bay);
        return 1;
    }
    if (how == -1) {
        bay = FindBayWeapon(obj, 3);
        if (bay == -1)
            return 0;
        ClearBay(obj, bay);
        return 1;
    }
    if (how == 0) {
        bay = FindBayWeapon(obj, 3);
        if (bay != -1) {
            do {
                ClearBay(obj, bay);
            } while ((bay = FindBayWeapon(obj, 3)) != -1);
        } else
            return 0;
    }
    return 1;
}

// 0x447fd0: the same for the weapon 1 of the bays.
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

// 0x448080: the same for the weapon 5 of the bays.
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

// The loadouts of the options 5 and 6 of the FARP menu (14 bays).
int g_FarpLoadout5[14] = { 3, 3, 1, 1, 5, 5, 0, 0, 0, 0, 0, 0, 0, 0 }; // 0x626168
int g_FarpLoadout6[14] = { 3, 3, 1, 1, 5, 5, 3, 3, 1, 1, 3, 3, 5, 5 }; // 0x6261a0

extern int g_WingSound;                                      // 0xa02010 (dbf.cpp), the sound of the menu
extern int g_Snd_FARP_INCDEC;                                // 0xa02014 (dbf.cpp)
extern "C" {
void ClearBays(OBJECT *obj);                                 // 0x43ad70 (helicopter.cpp)
int SetWings(OBJECT *obj, int keep);                         // 0x43b030 (helicopter.cpp)
void ResetCommands(void);                                    // 0x462230 (overlay.cpp)
void Screenshot(void);                                       // 0x4b8360 (gameloop.cpp)
void PlaySoundVolume(int sound, VECTOR *pos, int volume);    // 0x4be930 (dbf.cpp)
}

// A change of the FARP menu: its sound, then the end of the key.
#define FARPDONE(sound)                                         \
    {                                                           \
        PlaySoundVolume(sound, &obj->pos, 0xff);                \
        ResetCommands();                                        \
        return 1;                                               \
    }

// 0x448130: a key in the FARP menu (when it is open): the options 1..8
// (the keys 0x151..0x158), up and down (0x150, 0x14f), more and less
// (0x14d, 0x14c), select (0x14e), clear (0x14b), close (0x14a, 0x15)
// and the screenshot (2). Retail bug: the key of option 1 (0x152) tests
// the setting of option 2. The select key plays its sound two times.
// near: retail pushes ebx and edi after the first tests, and repeats the
// end of more cases.
extern "C" int FarpMenuKey(int key, int b, int c, int d, int e)
{
    OBJECT *obj = g_PlayerState.player;

    if (!g_9f2194)
        return 0;
    if (!g_817644)
        return 0;
    if (obj->flags & 4) {
        g_817644 = 0;
        g_CmdFilter = 0;
        return 0;
    }
    switch (key) {
    case 2:
        Screenshot();
        ResetCommands();
        return 1;
    case 0x15:
    case 0x14a:
        RearmHeli(obj);
        FarpLand(obj);
        SaveBays(obj, (struct BAYSAVE *)g_817348);
        ResetCommands();
        return 1;
    case 0x14b:
        ClearBays(obj);
        PlaySoundVolume(g_WingSound, &obj->pos, 0xff);
        break;
    case 0x14c:
        switch (g_81734c) {
        case 1:
            if (FarpBays(obj, -1))
                FARPDONE(g_Snd_FARP_INCDEC);
            break;
        case 2:
            if (FarpBays1(obj, -1))
                FARPDONE(g_Snd_FARP_INCDEC);
            break;
        case 3:
            if (FarpBays5(obj, -1))
                FARPDONE(g_Snd_FARP_INCDEC);
            break;
        case 4:
            if (*(int *)g_817348 && g_ServerInfo.aircfg[4]) {
                SetWings(obj, 0);
                FARPDONE(g_Snd_FARP_INCDEC);
            }
            break;
        }
        break;
    case 0x14d:
        switch (g_81734c) {
        case 1:
            if (FarpBays(obj, 1))
                FARPDONE(g_Snd_FARP_INCDEC);
            break;
        case 2:
            if (FarpBays1(obj, 1))
                FARPDONE(g_Snd_FARP_INCDEC);
            break;
        case 3:
            if (FarpBays5(obj, 1))
                FARPDONE(g_Snd_FARP_INCDEC);
            break;
        case 4:
            if (!*(int *)g_817348 && g_ServerInfo.aircfg[4]) {
                SetWings(obj, 0);
                FARPDONE(g_Snd_FARP_INCDEC);
            }
            break;
        case 7:
            RearmHeli(obj);
            PlaySoundVolume(g_Snd_FARP_INCDEC, &obj->pos, 0xff);
            FarpLand(obj);
            SaveBays(obj, (struct BAYSAVE *)g_817348);
            ResetCommands();
            return 1;
        }
        break;
    case 0x14e:
        switch (g_81734c) {
        case 1:
            if (FarpBays(obj, 1))
                PlaySoundVolume(g_Snd_FARP_INCDEC, &obj->pos, 0xff);
            break;
        case 2:
            if (FarpBays1(obj, 1))
                PlaySoundVolume(g_Snd_FARP_INCDEC, &obj->pos, 0xff);
            break;
        case 3:
            if (FarpBays5(obj, 1))
                PlaySoundVolume(g_Snd_FARP_INCDEC, &obj->pos, 0xff);
            break;
        case 4:
            if (g_ServerInfo.aircfg[4]) {
                SetWings(obj, 0);
                PlaySoundVolume(g_Snd_FARP_INCDEC, &obj->pos, 0xff);
            }
            break;
        case 5:
            LoadBays(obj, g_FarpLoadout5);
            RearmHeli(obj);
            PlaySoundVolume(g_Snd_FARP_INCDEC, &obj->pos, 0xff);
            break;
        case 6:
            LoadBays(obj, g_FarpLoadout6);
            RearmHeli(obj);
            PlaySoundVolume(g_Snd_FARP_INCDEC, &obj->pos, 0xff);
            break;
        case 7:
            RearmHeli(obj);
            PlaySoundVolume(g_Snd_FARP_INCDEC, &obj->pos, 0xff);
            FarpLand(obj);
            SaveBays(obj, (struct BAYSAVE *)g_817348);
            break;
        default:
            LoadBays(obj, g_FarpBays);
            RearmHeli(obj);
            FarpLand(obj);
            break;
        }
        FARPDONE(g_Snd_FARP_INCDEC);
    case 0x14f:
        if (++g_81734c > 7)
            g_81734c = 0;
        if (!g_817450[1] && g_81734c == 1)
            g_81734c = 2;
        if (!g_817450[2] && g_81734c == 2)
            g_81734c = 3;
        if (!g_817450[3] && g_81734c == 3)
            g_81734c = 4;
        if (!g_817450[4] && g_81734c == 4)
            g_81734c = 5;
        if ((!g_817450[1] || !g_817450[2] || !g_817450[3]) && g_81734c == 5)
            g_81734c = 6;
        if ((!g_817450[1] || !g_817450[2] || !g_817450[3] || !g_817450[4]) && g_81734c == 6)
            g_81734c = 7;
        FARPDONE(g_WingSound);
    case 0x150:
        if (--g_81734c < 0)
            g_81734c = 7;
        if ((!g_817450[1] || !g_817450[2] || !g_817450[3] || !g_817450[4]) && g_81734c == 6)
            g_81734c = 5;
        if ((!g_817450[1] || !g_817450[2] || !g_817450[3]) && g_81734c == 5)
            g_81734c = 4;
        if (!g_817450[4] && g_81734c == 4)
            g_81734c = 3;
        if (!g_817450[3] && g_81734c == 3)
            g_81734c = 2;
        if (!g_817450[2] && g_81734c == 2)
            g_81734c = 1;
        if (!g_817450[1] && g_81734c == 1)
            g_81734c = g_817450[1];
        FARPDONE(g_WingSound);
    case 0x151:
        if (g_81734c == 0) {
            LoadBays(obj, g_FarpBays);
            RearmHeli(obj);
            FarpLand(obj);
            ResetCommands();
            return 1;
        }
        g_81734c = 0;
        FARPDONE(g_WingSound);
    case 0x152:
        if (!g_817450[2])
            break;
        if (g_81734c == 1) {
            if (FarpBays(obj, 1))
                FARPDONE(g_Snd_FARP_INCDEC);
            break;
        }
        g_81734c = 1;
        FARPDONE(g_WingSound);
    case 0x153:
        if (!g_817450[2])
            break;
        if (g_81734c == 2) {
            if (FarpBays1(obj, 1))
                FARPDONE(g_Snd_FARP_INCDEC);
            break;
        }
        g_81734c = 2;
        FARPDONE(g_WingSound);
    case 0x154:
        if (!g_817450[3])
            break;
        if (g_81734c == 3) {
            if (FarpBays5(obj, 1))
                FARPDONE(g_Snd_FARP_INCDEC);
            break;
        }
        g_81734c = 3;
        FARPDONE(g_WingSound);
    case 0x155:
        if (!g_817450[4])
            break;
        if (g_81734c == 4) {
            if (g_ServerInfo.aircfg[4]) {
                SetWings(obj, 0);
                FARPDONE(g_Snd_FARP_INCDEC);
            }
            break;
        }
        g_81734c = 4;
        FARPDONE(g_WingSound);
    case 0x156:
        if (!g_817450[2] || !g_817450[1] || !g_817450[3])
            break;
        if (g_81734c == 5) {
            LoadBays(obj, g_FarpLoadout5);
            RearmHeli(obj);
            FARPDONE(g_Snd_FARP_INCDEC);
        }
        g_81734c = 5;
        FARPDONE(g_WingSound);
    case 0x157:
        if (!g_817450[2] || !g_817450[1] || !g_817450[3] || !g_817450[4])
            break;
        if (g_81734c == 6) {
            LoadBays(obj, g_FarpLoadout6);
            RearmHeli(obj);
            FARPDONE(g_Snd_FARP_INCDEC);
        }
        g_81734c = 6;
        FARPDONE(g_WingSound);
    case 0x158:
        switch (g_81734c) {
        case 0:
        case 5:
        case 6:
        case 7:
            ClearBays(obj);
            PlaySoundVolume(g_WingSound, &obj->pos, 0xff);
            break;
        case 1:
            if (FarpBays(obj, 0))
                FARPDONE(g_Snd_FARP_INCDEC);
            break;
        case 2:
            if (FarpBays1(obj, 0))
                FARPDONE(g_Snd_FARP_INCDEC);
            break;
        case 3:
            if (FarpBays5(obj, 0))
                FARPDONE(g_Snd_FARP_INCDEC);
            break;
        case 4:
            if (g_ServerInfo.aircfg[4]) {
                SetWings(obj, 0);
                FARPDONE(g_Snd_FARP_INCDEC);
            }
            break;
        }
        break;
    }
    ResetCommands();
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
// Tried in the m7 round, without result: dx, dy and len in the block of
// the loop, o as the first local, other names for o, the order of the loop
// steps.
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

// 0x448cf0: the nearest FARP to pos (not the FARP of the player); pos
// becomes its place. 0 if there is none.
// near: retail loads pos->y first (the order of the first loads). Tried: the
// orders of the three loads and of *found = 0, a VECTOR copy of pos.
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
// near: only the immediate of the four colours is different. Retail adds
// 0xffffff00 to r (81 c7 00 ff ff ff), our compiler adds 0xff00 (it
// keeps only the bits that the two shifts do not remove). fndiff shows
// no difference (it hides immediates); exematch does. Tried, all give
// 0xff00: r - 0x100, r + 0xffffff00, (-1 << 8) + r, (0xff << 8) + r,
// 0xff000000 + (r << 16) + ..., * 256 for the shifts, an unsigned r, an
// inline function (expression or statements), cl 8168, 8447 and 8799.
// A separate statement n = ... - 0x100 changes the schedule.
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
