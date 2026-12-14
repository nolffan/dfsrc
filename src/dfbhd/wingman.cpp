// wingman.cpp -- the wingman menu of the player: the orders to the
// players of the team (formation, spacing, fire), their texts ("hud",
// wm_*) and the place of the menu (wingpos.def, "WINGMANMENU").
// Reconstructed for dfsrc from dfbhd.exe (0x4cd9a0..0x4cf140). The name
// of the file is ours. The XCU entry 0x4cd9a0 opens it, the <string>
// guard 0x4cf120 ends it.
// Todo: 0x4cdbc0 (3995 bytes), 0x4cebf0.

#include "dfint.h"
#include <stdlib.h>
#include <string.h>
#include <string>
#include "object.h"
#include "tokfile.h"
#include "game.h"
#include "player.h"

extern "C" {
char *MenuText(char *section, char *key);                    // 0x4b4e50
void ParseFile(char *file, PARSEFN fn, int magic);           // 0x4c6230
void PlaySoundVolume(DFINT sound, VECTOR *pos, int volume);    // 0x4be930
int TeamSize(int id);                                        // 0x40e0c0
int PlayerTeamId(void);                                      // 0x40e0f0

void InitWingmanMenu(void);
int OpenWingmanMenu(OBJECT *obj);
void CloseWingmanMenu(OBJECT *obj);
int ParseWingPos(TOKENS *tokens, int line);
int HasWingmen(void);
}

extern int g_Multiplayer;                                    // 0x9f2188
extern DFINT g_WingSound;                                      // 0xa02010, the sound of the menu
extern "C" unsigned char g_CmdFilter;      // 0x872398 (overlay.cpp)
extern int g_8172f4;                                         // 0x8172f4

// The state of the wingman menu (0xa11628). Its destructor is empty. The
// constructor clears it with a memset: retail keeps the store of 0 before
// the store of 1 (the initialiser 0x4cd9a0).
struct WINGSTATE {
    int unknown00;
    int unknown04;
    WINGSTATE() { memset(this, 0, sizeof(*this)); unknown00 = 1; }
    ~WINGSTATE() {}
};

WINGSTATE g_WingState;                                       // 0xa11628
int g_WingItem;                                              // 0xa11638, the selected line
int g_WingX;                                                 // 0xa11640, the place of the menu
int g_WingY;                                                 // 0xa11644

// The texts of the menu (the section "hud" of the string table).
enum {
    WM_TITLE, WM_FLASHBANG, WM_FRAG, WM_GUARD, WM_REGROUP, WM_F2GUARD,
    WM_F2REGROUP, WM_TAKEDOWN, WM_FORMATION, WM_WEDGE, WM_ABREAST, WM_LINE,
    WM_ECHELON_LEFT, WM_ECHELON_RIGHT, WM_SPACING, WM_2_METERS, WM_5_METERS,
    WM_10_METERS, WM_HOLD_FIRE, WM_FIRE_AT_WILL, WM_F2HOLD_FIRE,
    WM_F2FIRE_AT_WILL, NUMWMTEXTS
};
char *g_WingText[NUMWMTEXTS];                                // 0xa11648
int g_WingOpen;                                              // 0xa116a0, the menu is open

// 0x4cd9e0: loads the texts of the menu and its place (wingpos.def).
void InitWingmanMenu(void)
{
    g_WingOpen = 0;
    g_WingText[WM_TITLE] = MenuText("hud", "wm_title");
    g_WingText[WM_FLASHBANG] = MenuText("hud", "wm_flashbang");
    g_WingText[WM_FRAG] = MenuText("hud", "wm_frag");
    g_WingText[WM_GUARD] = MenuText("hud", "wm_guard");
    g_WingText[WM_REGROUP] = MenuText("hud", "wm_regroup");
    g_WingText[WM_F2GUARD] = MenuText("hud", "wm_f2guard");
    g_WingText[WM_F2REGROUP] = MenuText("hud", "wm_f2regroup");
    g_WingText[WM_TAKEDOWN] = MenuText("hud", "wm_takedown");
    g_WingText[WM_FORMATION] = MenuText("hud", "wm_formation");
    g_WingText[WM_WEDGE] = MenuText("hud", "wm_wedge");
    g_WingText[WM_ABREAST] = MenuText("hud", "wm_abreast");
    g_WingText[WM_LINE] = MenuText("hud", "wm_line");
    g_WingText[WM_ECHELON_LEFT] = MenuText("hud", "wm_echelon_left");
    g_WingText[WM_ECHELON_RIGHT] = MenuText("hud", "wm_echelon_right");
    g_WingText[WM_SPACING] = MenuText("hud", "wm_spacing");
    g_WingText[WM_2_METERS] = MenuText("hud", "wm_2_meters");
    g_WingText[WM_5_METERS] = MenuText("hud", "wm_5_meters");
    g_WingText[WM_10_METERS] = MenuText("hud", "wm_10_meters");
    g_WingText[WM_HOLD_FIRE] = MenuText("hud", "wm_hold_fire");
    g_WingText[WM_FIRE_AT_WILL] = MenuText("hud", "wm_fire_at_will");
    g_WingText[WM_F2HOLD_FIRE] = MenuText("hud", "wm_f2hold_fire");
    g_WingText[WM_F2FIRE_AT_WILL] = MenuText("hud", "wm_f2fire_at_will");
    ParseFile("wingpos.def", ParseWingPos, 0x2a5a8ead);
}

// The orders of the team of the player (aiteam.cpp).
int PlayerTeamSize(void);                                    // 0x40e720
int PlayerTeamUnknown24(void);                               // 0x40e150
void SetPlayerTeamUnknown24(int v);                          // 0x40e1c0
int PlayerTeamUnknown28(void);                               // 0x40e270
void SetPlayerTeamUnknown28(int v);                          // 0x40e2e0
int PlayerTeamUnknown2c(void);                               // 0x40e790
void SetPlayerTeamUnknown2c(int v);                          // 0x40e800
int PlayerTeamUnknown30(void);                               // 0x40e8f0
void SetPlayerTeamUnknown30(int v);                          // 0x40e960
void SetPlayerTeamFormation(int v);                          // 0x40e390
void SetPlayerTeamSpacing(int v);                            // 0x40e400
void ThrowTeamGrenade0(void);                                // 0x40e700
void ThrowTeamGrenade1(void);                                // 0x40e710
int PlayerTeamFollows(void);                                 // 0x40ec60
void ClearPlayerTeamTask(void);                              // 0x40ece0
void AttackPendingRoom(void);                                // 0x40ebc0
extern "C" {
int RoomPending(void);                                       // 0x40d2d0
void QueueCommand(int cmd, int target, int a, int b, int c); // 0x45f8c0
int WingmanMenuKey(int cmd, int a, int b, int c);
}
struct KEYCMD {
    short id;                                   // +0x00
    char unknown02[0x10 - 0x02];
    short key;                                  // +0x10
    char unknown12[0x64 - 0x12];
};
extern "C" KEYCMD g_KeyCmdDefs[768];                         // 0x627bf0 (pilot.cpp)
extern int g_Frame;                                          // 0x9f374c

extern "C" {
struct GAMEFONT;
struct VIEWPORT;
void TextSize(char *text, GAMEFONT *font, int *width, int *height); // 0x4f70e0 (grm.cpp)
void ViewPointInv(VIEWPORT *view, int *x, int *y);           // 0x52cf20
void ViewPoint(VIEWPORT *view, int *x, int *y);              // 0x52ced0
void DrawTextBox3(VIEWPORT *view, int x, int y, int x2, int y2, char *text, int color); // 0x4b5b70 (gameloop.cpp)
void DrawFontText(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6cd0 (grm.cpp)
int DrawWingmanMenu(void);
}
extern "C++" GAMEFONT g_GameFonts[4];                        // (its file)
#define g_GameFont (*(GAMEFONT *)((char *)&g_GameFonts + 0xc)) // 0x95b9bc
extern VIEWPORT g_Viewport;                                  // 0x9f72c0
extern int g_FlagColor;                                      // 0x9f368c

// The width of a line of the menu (in *w, the widest) and its height.
__forceinline void WingLineSize(char *text, int *w, int *h, int lineh)
{
    int tw, th;

    TextSize(text, &g_GameFont, &tw, &th);
    ViewPointInv(&g_Viewport, &tw, &th);
    if (*w < tw)
        *w = tw;
    *h += lineh;
}

// A line of the menu at x, y: its number, then its text.
__forceinline void WingLine(int x, int y, int nw, char *num, char *text, int color)
{
    int px, py;

    px = x + 0x14;
    py = y;
    ViewPoint(&g_Viewport, &px, &py);
    DrawFontText(&g_GameFont, px, py, num, color, 0);
    px = nw + 0x14 + x;
    py = y;
    ViewPoint(&g_Viewport, &px, &py);
    DrawFontText(&g_GameFont, px, py, text, color, 0);
}

// 0x4cdbc0: the draw of the wingman menu (at g_WingX, g_WingY): its box
// and the lines of its page (the orders, the formation, the spacing);
// an order that the team cannot do is grey.
// near: written from the Ghidra draft, not compared in detail.
int DrawWingmanMenu(void)
{
    int x, y;
    int w, h;
    int nw, lineh;
    int color;

    x = g_WingX;
    y = g_WingY;
    color = g_FlagColor;
    if (!g_WingOpen)
        return 0;
    TextSize(g_WingText[WM_TITLE], &g_GameFont, &w, &h);
    ViewPointInv(&g_Viewport, &w, &h);
    TextSize("W) ", &g_GameFont, &nw, &lineh);
    ViewPointInv(&g_Viewport, &nw, &lineh);
    if (!g_WingItem) {
        WingLineSize(g_WingText[WM_TAKEDOWN], &w, &h, lineh);
        WingLineSize(PlayerTeamUnknown2c() ? g_WingText[WM_HOLD_FIRE] : g_WingText[WM_FIRE_AT_WILL], &w, &h, lineh);
        WingLineSize(PlayerTeamUnknown30() ? g_WingText[WM_F2HOLD_FIRE] : g_WingText[WM_F2FIRE_AT_WILL], &w, &h, lineh);
        WingLineSize(PlayerTeamUnknown24() || PlayerTeamFollows() ? g_WingText[WM_REGROUP] : g_WingText[WM_GUARD], &w, &h, lineh);
        WingLineSize(PlayerTeamUnknown28() ? g_WingText[WM_F2REGROUP] : g_WingText[WM_F2GUARD], &w, &h, lineh);
        WingLineSize(g_WingText[WM_SPACING], &w, &h, lineh);
        WingLineSize(g_WingText[WM_FLASHBANG], &w, &h, lineh);
        WingLineSize(g_WingText[WM_FRAG], &w, &h, lineh);
    } else if (g_WingItem == 1) {
        WingLineSize(g_WingText[WM_ABREAST], &w, &h, lineh);
        WingLineSize(g_WingText[WM_LINE], &w, &h, lineh);
        WingLineSize(g_WingText[WM_WEDGE], &w, &h, lineh);
        WingLineSize(g_WingText[WM_ECHELON_LEFT], &w, &h, lineh);
        WingLineSize(g_WingText[WM_ECHELON_RIGHT], &w, &h, lineh);
    } else if (g_WingItem == 2) {
        WingLineSize(g_WingText[WM_2_METERS], &w, &h, lineh);
        WingLineSize(g_WingText[WM_5_METERS], &w, &h, lineh);
        WingLineSize(g_WingText[WM_10_METERS], &w, &h, lineh);
    }
    DrawTextBox3(&g_Viewport, x, y, w + x, h + y, g_WingText[WM_TITLE], 0xff);
    y += 0x1c;
    if (!g_WingItem) {
        color = RoomPending() ? g_FlagColor : 0x7f7f7f;
        WingLine(x, y, nw, "1)", g_WingText[WM_TAKEDOWN], color);
        y += lineh;
        color = PlayerTeamSize() != 1 ? g_FlagColor : 0x7f7f7f;
        WingLine(x, y, nw, "2)", PlayerTeamUnknown2c() ? g_WingText[WM_HOLD_FIRE] : g_WingText[WM_FIRE_AT_WILL], color);
        y += lineh;
        color = PlayerTeamSize() > 2 ? g_FlagColor : 0x7f7f7f;
        WingLine(x, y, nw, "3)", PlayerTeamUnknown30() ? g_WingText[WM_F2HOLD_FIRE] : g_WingText[WM_F2FIRE_AT_WILL], color);
        y += lineh;
        color = PlayerTeamSize() != 1 ? g_FlagColor : 0x7f7f7f;
        WingLine(x, y, nw, "4)", PlayerTeamUnknown24() || PlayerTeamFollows() ? g_WingText[WM_REGROUP] : g_WingText[WM_GUARD], color);
        y += lineh;
        color = PlayerTeamSize() > 2 ? g_FlagColor : 0x7f7f7f;
        WingLine(x, y, nw, "5)", PlayerTeamUnknown28() ? g_WingText[WM_F2REGROUP] : g_WingText[WM_F2GUARD], color);
        y += lineh;
        color = PlayerTeamSize() != 1 ? g_FlagColor : 0x7f7f7f;
        WingLine(x, y, nw, "6)", g_WingText[WM_SPACING], color);
        y += lineh;
        WingLine(x, y, nw, "7)", g_WingText[WM_FLASHBANG], color);
        y += lineh;
        WingLine(x, y, nw, "8)", g_WingText[WM_FRAG], color);
    } else if (g_WingItem == 1) {
        WingLine(x, y, nw, "1)", g_WingText[WM_ABREAST], color);
        y += lineh;
        WingLine(x, y, nw, "2)", g_WingText[WM_LINE], color);
        y += lineh;
        WingLine(x, y, nw, "3)", g_WingText[WM_WEDGE], color);
        y += lineh;
        WingLine(x, y, nw, "4)", g_WingText[WM_ECHELON_LEFT], color);
        WingLine(x, y + lineh, nw, "5)", g_WingText[WM_ECHELON_RIGHT], color);
    } else if (g_WingItem == 2) {
        WingLine(x, y, nw, "1)", g_WingText[WM_2_METERS], color);
        y += lineh;
        WingLine(x, y, nw, "2)", g_WingText[WM_5_METERS], color);
        WingLine(x, y + lineh, nw, "3)", g_WingText[WM_10_METERS], color);
    }
    return 1;
}

// 0x4ceb60: opens the menu for the player (not on a server); 1 if it is
// open already.
int OpenWingmanMenu(OBJECT *obj)
{
    if (obj == g_PlayerState.player && !g_Multiplayer) {
        if (g_WingOpen)
            return 1;
        g_CmdFilter = 0;
        g_WingItem = 0;
        g_WingOpen = 1;
        PlaySoundVolume(g_WingSound, &obj->pos, 0xff);
    }
    return 0;
}

// 0x4cebc0: closes the menu of the player.
void CloseWingmanMenu(OBJECT *obj)
{
    if (obj == g_PlayerState.player && g_WingOpen) {
        g_WingOpen = 0;
        g_CmdFilter = 0;
    }
}


// 0x4cebf0: the commands of the wingman menu (0x12d..0x136, the lines 1 to
// 9 of its three pages: the orders, the formation, the spacing) and the
// number keys; 0x15 and 300 close it. 1 when the command is taken.
int WingmanMenuKey(int cmd, int a, int b, int c)
{
    OBJECT *player;
    int r;

    player = g_PlayerState.player;
    r = 0;
    if (!g_WingOpen)
        return 0;
    switch (cmd) {
    case 0x15:
        if (player == g_PlayerState.player) {
            g_WingOpen = 0;
            g_CmdFilter = 0;
        }
        r = 1;
        break;
    case 300:
        if (player == g_PlayerState.player) {
            g_WingOpen = 0;
            g_CmdFilter = 0;
        }
        r = 1;
        break;
    case 0x12d:
        switch (g_WingItem) {
        case 0:
            if (RoomPending())
                AttackPendingRoom();
            r = 1;
            break;
        case 1:
            SetPlayerTeamFormation(3);
            r = 1;
            break;
        case 2:
            SetPlayerTeamSpacing(2);
            r = 1;
            break;
        }
        break;
    case 0x12e:
        switch (g_WingItem) {
        case 0:
            if (PlayerTeamSize() > 1)
                SetPlayerTeamUnknown2c(PlayerTeamUnknown2c() == 0);
            r = 1;
            break;
        case 1:
            SetPlayerTeamFormation(1);
            r = 1;
            break;
        case 2:
            SetPlayerTeamSpacing(5);
            r = 1;
            break;
        }
        break;
    case 0x12f:
        switch (g_WingItem) {
        case 0:
            if (PlayerTeamSize() > 2)
                SetPlayerTeamUnknown30(PlayerTeamUnknown30() == 0);
            r = 1;
            break;
        case 1:
            SetPlayerTeamFormation(4);
            r = 1;
            break;
        case 2:
            SetPlayerTeamSpacing(10);
            r = 1;
            break;
        }
        break;
    case 0x130:
        switch (g_WingItem) {
        case 0:
            if (PlayerTeamSize() > 1) {
                if (PlayerTeamFollows())
                    ClearPlayerTeamTask();
                else
                    SetPlayerTeamUnknown24(PlayerTeamUnknown24() == 0);
            }
            r = 1;
            break;
        case 1:
            SetPlayerTeamFormation(5);
            r = 1;
            break;
        case 2:
            r = 0;
            break;
        }
        break;
    case 0x131:
        switch (g_WingItem) {
        case 0:
            if (PlayerTeamSize() > 2)
                SetPlayerTeamUnknown28(PlayerTeamUnknown28() == 0);
            r = 1;
            break;
        case 1:
            SetPlayerTeamFormation(6);
            r = 1;
            break;
        case 2:
            r = 0;
            break;
        }
        break;
    case 0x132:
        switch (g_WingItem) {
        case 0:
            g_WingItem = 2;
            return 1;
        case 1:
            r = 0;
            break;
        case 2:
            r = 0;
            break;
        }
        break;
    case 0x133:
        switch (g_WingItem) {
        case 0:
            ThrowTeamGrenade0();
            r = 1;
            break;
        case 1:
            r = 0;
            break;
        case 2:
            r = 0;
            break;
        }
        break;
    case 0x134:
        switch (g_WingItem) {
        case 0:
            ThrowTeamGrenade1();
            r = 1;
            break;
        case 1:
            r = 0;
            break;
        case 2:
            r = 0;
            break;
        }
        break;
    case 0x135:
        switch (g_WingItem) {
        case 0:
            r = 0;
            break;
        case 1:
            r = 0;
            break;
        case 2:
            r = 0;
            break;
        }
        break;
    case 0x136:
        switch (g_WingItem) {
        case 0:
            r = 0;
            break;
        case 1:
            r = 0;
            break;
        case 2:
            r = 0;
            break;
        }
        break;
    default:
        switch (g_KeyCmdDefs[cmd].key) {
        case '1':
            QueueCommand(0x12d, g_Frame, a, b, c);
            return 1;
        case '2':
            QueueCommand(0x12e, g_Frame, a, b, c);
            return 1;
        case '3':
            QueueCommand(0x12f, g_Frame, a, b, c);
            return 1;
        case '4':
            QueueCommand(0x130, g_Frame, a, b, c);
            return 1;
        case '5':
            QueueCommand(0x131, g_Frame, a, b, c);
            return 1;
        case '6':
            QueueCommand(0x132, g_Frame, a, b, c);
            return 1;
        case '7':
            QueueCommand(0x133, g_Frame, a, b, c);
            return 1;
        case '8':
            QueueCommand(0x134, g_Frame, a, b, c);
            return 1;
        case '9':
            QueueCommand(0x135, g_Frame, a, b, c);
            return 1;
        case '0':
            QueueCommand(0x136, g_Frame, a, b, c);
            return 1;
        }
        return 0;
    }
    if (r) {
        if (g_WingItem == 2) {
            if (PlayerTeamUnknown24())
                SetPlayerTeamUnknown24(PlayerTeamUnknown24() == 0);
            if (PlayerTeamUnknown28())
                SetPlayerTeamUnknown28(PlayerTeamUnknown28() == 0);
        }
        if (player == g_PlayerState.player && g_WingOpen) {
            g_WingOpen = 0;
            g_CmdFilter = 0;
        }
    }
    return r;
}

// 0x4cf0a0: a line of wingpos.def: "WINGMANMENU x y".
int ParseWingPos(TOKENS *tokens, int line)
{
    if (tokens && !_stricmp(tokens->token[0], "WINGMANMENU")) {
        g_WingX = (int)atof(tokens->token[1]);
        g_WingY = (int)atof(tokens->token[2]);
    }
    return 0;
}

// 0x4cf0f0: has the player a team with members?
int HasWingmen(void)
{
    if (g_8172f4)
        return 0;
    return TeamSize(PlayerTeamId()) != 0;
}
