// wingman.cpp -- the wingman menu of the player: the orders to the
// players of the team (formation, spacing, fire), their texts ("hud",
// wm_*) and the place of the menu (wingpos.def, "WINGMANMENU").
// Reconstructed for dfsrc from dfbhd.exe (0x4cd9a0..0x4cf140). The name
// of the file is ours. The XCU entry 0x4cd9a0 opens it, the <string>
// guard 0x4cf120 ends it.
// Todo: 0x4cdbc0 (3995 bytes), 0x4cebf0.

#include <stdlib.h>
#include <string.h>
#include <string>
#include "object.h"
#include "tokfile.h"
#include "game.h"

extern "C" {
char *MenuText(char *section, char *key);                    // 0x4b4e50
void ParseFile(char *file, PARSEFN fn, int magic);           // 0x4c6230
void PlaySoundVolume(int sound, VECTOR *pos, int volume);    // 0x4be930
int TeamSize(int id);                                        // 0x40e0c0
int PlayerTeamId(void);                                      // 0x40e0f0

void InitWingmanMenu(void);
int OpenWingmanMenu(OBJECT *obj);
void CloseWingmanMenu(OBJECT *obj);
int ParseWingPos(TOKENS *tokens, int line);
int HasWingmen(void);
}

extern OBJECT *g_Player;                                     // 0x96c290
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_WingSound;                                      // 0xa02010, the sound of the menu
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

// 0x4ceb60: opens the menu for the player (not on a server); 1 if it is
// open already.
int OpenWingmanMenu(OBJECT *obj)
{
    if (obj == g_Player && !g_Multiplayer) {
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
    if (obj == g_Player && g_WingOpen) {
        g_WingOpen = 0;
        g_CmdFilter = 0;
    }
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
