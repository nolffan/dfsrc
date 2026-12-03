// cmap.cpp -- the command map: the list of the players, the waypoints and
// their orders, the chat, the server settings of each game type (the texts
// CMAP_* of "Cmap"), the names in the texts of the map ({PLAYER},
// {TEAMMATE}).
// Reconstructed for dfsrc from dfbhd.exe (0x429a40..0x42fa10). The name of
// the file is ours.

#include <stdio.h>
#include <string.h>
#include "object.h"
#include "cmap.h"
#include "nlib.h"
#include "session.h"
#include "player.h"


// The globals of this file (.bss 0x7cfe88..0x7d09b8, the first part).
int g_CmapMouseX;                                            // 0x7cfe88 (neticon.cpp)
int g_CmapMouseY;                                            // 0x7cfe8c (the next global is at 0x7cfe98)
int g_7cfe98;                                                // 0x7cfe98
int g_7cfe9c;                                                // 0x7cfe9c
int g_CmapBuildings;                                         // 0x7cfea0 (briefing.cpp: the switches of the map)
int g_CmapVehicles;                                          // 0x7cfea4
int g_CmapWaypoints;                                         // 0x7cfea8
int g_CmapPeople;                                            // 0x7cfeac
int g_CmapNames;                                             // 0x7cfeb0
int g_CmapGrid;                                              // 0x7cfeb4 (the next global is at 0x7cfebc)
int g_CmapSendToAll;                                         // 0x7cfebc (the next global is at 0x7cfec4)
int g_Scroll1;                                               // 0x7cfec4, the positions of the scroll bars
int g_Scroll2;                                               // 0x7cfec8
int g_Scroll3;                                               // 0x7cfecc
int g_Scroll4;                                               // 0x7cfed0
int g_Scroll5;                                               // 0x7cfed4
int g_CmapDone;                                              // 0x7cfed8
char g_CmapText[0x834];                                      // 0x7cfedc, the text with its names
// The count is not known: 13 of 0x34 bytes fill 0x7d0710..0x7d09b4, and
// the code uses 0x7d09b8.
CMAPPLAYER g_CmapPlayers[13];                                // 0x7d0710 (control.cpp)
extern OBJECT *g_Objects;                                    // 0x715900
extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (main.cpp)
#define g_SmallFont (g_GameFonts[1])                         // 0x95b9bc
extern char g_BuildingText[];                                // 0x7c73e4
extern char g_VehicleText[];                                 // 0x7e74c4
extern char g_ItemText[];                                    // 0x7e75c4
extern char g_InfoText[];                                    // 0x7c72e0
extern char g_SideText[];                                    // 0x7ecaec
extern CMAPLINE g_PlayerLines[32];                           // 0x7e3fa8
extern int g_NumPlayerLines;                                 // 0x7ecae8
extern VIEWPORT g_Viewport;                                  // 0x9f72c0
// The images of the weapon buttons: those of the scroll bars (neticon.cpp).
struct BUTTONIMG;
extern BUTTONIMG g_UpImage;                                  // 0x7cfdcc
extern BUTTONIMG g_DownImage;                                // 0x7cfddc
#define g_WeapImage1 ((char *)&g_UpImage)
#define g_WeapImage2 ((char *)&g_DownImage)

extern int g_Way1, g_Way2, g_Way3, g_Way4, g_Way5, g_Way6;   // 0x7e74a8..0x7e74bc
extern int g_OldWay1, g_OldWay2, g_OldWay3, g_OldWay4, g_OldWay5, g_OldWay6; // 0x7ecac8..0x7ecadc

extern int g_GameType;                                       // 0x9f21a4
extern char g_SettingsText[];                                // 0x7d3fa0, the text of the server settings

extern int g_Multiplayer;                                       // 0x9f2188
// The settings of the game from the server: fields of g_ServerInfo
// (0x71e4c8, a SERVERINFO of client.h).
struct SERVERINFO;
extern SERVERINFO g_ServerInfo;                              // 0x71e4c8 (dcb.cpp)
#define SERVERINFO_INT(off) (*(int *)((char *)&g_ServerInfo + (off)))
#define g_TimeLimit SERVERINFO_INT(0x00)                     // 0x71e4c8
#define g_KothTime SERVERINFO_INT(0x04)                      // 0x71e4cc
#define g_ReplayMode SERVERINFO_INT(0x08)                    // 0x71e4d0
#define g_MaxLives SERVERINFO_INT(0x10)                      // 0x71e4d8
#define g_MaxKills SERVERINFO_INT(0x14)                      // 0x71e4dc
#define g_Timeout SERVERINFO_INT(0x18)                       // 0x71e4e0
#define g_StartDelay SERVERINFO_INT(0x1c)                    // 0x71e4e4
#define g_DestroyBuildings SERVERINFO_INT(0x20)              // 0x71e4e8
#define g_DeathMessages SERVERINFO_INT(0x24)                 // 0x71e4ec
#define g_9fb174 (g_Session.maxplayers)                      // 0x9fb174 (session.h)
// The names of the settings of the command map (.data 0x624c8c, before
// the literals of this file). The plans of control.cpp: the role and the
// side.
char g_PlanNamesA[][0x20] = {                                // 0x624c8c
    "-", "!Runner", "!Defender", "!Assault", "!Recon",
};
char g_PlanNamesB[][0x20] = {                                // 0x624d2c
    "-", "!Left", "!Right", "!Front", "!Back",
};
char g_ReplayNames[][0x20] = {                               // 0x624dcc
    "!None", "!Infinite", "!Cycle", "!Mute All", "!Unmute All", "Talk",
};
char g_YesNo[][0x20] = {                                     // 0x624e8c
    "!Yes", "!No",
};

#define OBJ_FIELD(o, type, off) (*(type *)((char *)(o) + (off)))
#define OBJ_NAME(o) ((char *)(o) + 0xc8)

extern "C" {
char *MenuText(char *section, char *key);                    // 0x4b4e50
void DrawViewText(VIEWPORT *v, int x, int y, int a, char *text, GAMEFONT *font, int color, int align); // 0x52dd90
char *MapGridName(VECTOR *pos);                                 // 0x46c050
int TextWidth(char *text, GAMEFONT *font);                       // 0x4f7080
void DrawMenuText(VIEWPORT *v, int x, int y, int a, char *text, GAMEFONT *font, int color, int b); // 0x52de40
void CmapScroll3(void);                                      // 0x4304b0
void CmapSendWaypoint(void);                                 // 0x430100
void CmapSetWay(int up);                                     // 0x430450
void Nothing(void);                                          // 0x5382e0
// The pages of the command map that are not written yet (g_CmapPages).
void CmapMapInput(void);                                     // 0x429d90
void CmapMapPage(VIEWPORT *v);                               // 0x42a220
void CmapVonPage(VIEWPORT *v);                               // 0x42bb10
void CmapPlayersPage(VIEWPORT *v);                           // 0x42c000
void CmapTeamPage(VIEWPORT *v);                              // 0x42c620
void CmapBriefing(VIEWPORT *v);                              // 0x42fa10 (briefing.cpp)
}
extern "C" int GetState4(void);                                       // 0x425830


extern "C" {

// 0x429a40: the list of the players (32 lines from x, y; step: the height
// of a line): skip the first ones; flag: only those with the flag 1;
// side: only those of the side of the player; self: the player too.
// Returns the number of the players in the list.
// near: retail keeps y in a local and the flags in their slots (the
// registers and the order of the tests differ).
int ListPlayers(CMAPLINE *list, VIEWPORT *v, int x, int y, int unused, int step, int skip, int flag, int side, int self, int unused2)
{
    int x1, y1, x2, y2;
    int i, n;
    OBJECT *obj;
    CMAPLINE *l;
    char *name;
    char text[0x40];

    n = 0;
    obj = g_Objects;
    l = list;
    for (i = 0; i < 256; i++, obj++) {
        if (!obj->used)
            continue;
        if (!obj->info)
            continue;
        if (obj->flags & 2)
            continue;
        if (flag && !(obj->flags & 1))
            continue;
        if (side && obj->side != g_PlayerState.player->side)
            continue;
        if (!self && obj == g_PlayerState.player)
            continue;
        if (skip > 0) {
            skip--;
            continue;
        }
        name = OBJ_NAME(obj);
        if (!*name)
            name = MenuText("Cmap", "CMAP_ITEM_UNKNOWN");
        strcpy(text, name);
        x1 = x;
        x2 = x + 2;
        y1 = y;
        y2 = y + step;
        ViewPoint(v, &x1, &y1);
        ViewPoint(v, &x2, &y2);
        x2 += TextWidth(text, &g_SmallFont);
        strcpy(l->text, text);
        l->x1 = x1;
        l->y1 = y1;
        l->x2 = x2;
        l->y2 = y2;
        l->obj = obj;
        y += step;
        n++;
        l++;
    }
    for (i = n, l = &list[n]; i < 32; i++, l++) {
        x1 = x;
        y1 = y;
        ViewPoint(v, &x1, &y1);
        l->text[0] = 0;
        l->x1 = x1;
        l->y1 = y1;
        l->x2 = x1;
        l->y2 = y1;
        l->obj = 0;
        y += step;
    }
    return n;
}

// 0x429c60: shows a page of the command map: closes the page before it,
// removes all the buttons and scroll bars, and starts the page.
void SetCmapPage(int page)
{
    int i;

    if (g_CmapPage == page)
        return;
    if (g_CmapPage != -1)
        g_CmapPages[g_CmapPage].close();
    g_CmapPage = page;
    for (i = 0; i < CMAP_BUTTONS; i++)
        g_Buttons[i].used = 0;
    g_NumButtons = 0;
    g_HoverButton = 0;
    for (i = 0; i < g_NumScrollBars; i++) {
        FreeButton(g_ScrollBars[i].buttons[0]);
        FreeButton(g_ScrollBars[i].buttons[1]);
        FreeButton(g_ScrollBars[i].buttons[2]);
        FreeButton(g_ScrollBars[i].buttons[3]);
        FreeButton(g_ScrollBars[i].buttons[4]);
    }
    g_NumScrollBars = 0;
    g_LastButton = 0;
    g_CmapDone = 0;
    g_CmapPages[g_CmapPage].init();
}

// 0x429d80
void ResetCmap429d80(void)
{
    g_7cfe98 = 0;
    g_7cfe9c = 0;
}

void CmapInfoPlayer(VIEWPORT *v, OBJECT *obj, int x, int y);
void CmapInfoItem(VIEWPORT *v, OBJECT *obj, int x, int y);
void CmapInfoBuilding(VIEWPORT *v, OBJECT *obj, int x, int y);
void CmapInfoVehicle(VIEWPORT *v, OBJECT *obj, int x, int y);

// 0x42aa00: the page of the players: their list with a scroll bar, and
// the button "send to all" when no button of the page is left.
void CmapPlayers(VIEWPORT *v, int nbars)
{
    int all;
    int add;
    int n, i;
    SCROLLBAR *s;
    BUTTON *b;
    int x, y;
    char num[16];

    all = 0;
    add = 0;
    RemoveButtons(2);
    if (g_NumScrollBars < nbars)
        add = 1;
    n = 0;
    for (i = 0; i < CMAP_BUTTONS; i++) {
        if (g_Buttons[i].used && g_Buttons[i].group == 2)
            n++;
    }
    if (!n)
        all = 1;
    if (add) {
        s = NewBar(v, 0x3b0, 0xd8, 0x268, CmapScroll3, 0x40, 0x18);
        s->pos = g_Scroll3;
        PlaceThumb(s);
    }
    g_NumPlayerLines = ListPlayers(g_PlayerLines, v, 0x2d0, 0xd0, 0x100, 0x14, g_Scroll3, 1, 1, 1, 0);
    for (i = 0; i < 32; i++) {
        y = g_PlayerLines[i].y1;
        x = g_PlayerLines[i].x1;
        sprintf(num, "%ld", g_Scroll3 + i + 1);
        DrawMenuText(v, x - 11, y + 1, 0, num, &g_SmallFont, 0, 1);
        DrawMenuText(v, x - 12, y, 0, num, &g_SmallFont, 0x9600, 1);
        if (i < g_NumPlayerLines) {
            DrawMenuText(v, x + 1, y + 1, 0, g_PlayerLines[i].text, &g_SmallFont, 0, 0);
            DrawMenuText(v, x, y, 0, g_PlayerLines[i].text, &g_SmallFont, 0x9600, 0);
        }
    }
    if (all) {
        b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_SENDTOALL"), 0x2b0, 0x2b8, (BUTTONFN)CmapSendWaypoint, 0x118);
        b->group = 2;
    }
}

// 0x42b2b0: the information on an object of the map.
void CmapInfo(VIEWPORT *v, OBJECT *obj, int x, int y)
{
    OBJDEF *def;

    if (obj - g_Objects < 256)
        CmapInfoPlayer(v, obj, x, y);
    else if ((def = obj->def) != 0) {
        if (def->category == 7 || def->kind == 0x1775 || def->kind == 0x17c9)
            CmapInfoItem(v, obj, x, y);
        else if (def->category == 5)
            CmapInfoBuilding(v, obj, x, y);
        else if (def->category == 1)
            CmapInfoVehicle(v, obj, x, y);
    }
}

#pragma auto_inline(off)

// 0x42b370: the information on a player: the name, the side, and for
// the side of the player the place, the plan and the weapons.
void CmapInfoPlayer(VIEWPORT *v, OBJECT *obj, int x, int y)
{
    int x1;

    strcpy(g_InfoText, MenuText("Cmap", "CMAP_HEADING_SELECTED"));
    x1 = x + 20;
    DrawViewText(v, x1, y, 0, g_InfoText, &g_SmallFont, 0x9600, 0);
    y += 24;
    strcpy(g_InfoText, OBJ_NAME(obj));
    DrawViewText(v, x + 40, y, 0, g_InfoText, &g_SmallFont, 0x9600, 0);
    if (obj - g_Objects < 256) {
        if (obj->side == 1)
            strcpy(g_SideText, MenuText("Client", "STRCLI05"));
        if (obj->side == 0)
            strcpy(g_SideText, MenuText("Client", "STRCLI19"));
        if (obj->side == 2)
            strcpy(g_SideText, MenuText("Client", "STRCLI06"));
        if (obj->side == 4)
            strcpy(g_SideText, MenuText("Client", "STRCLI18"));
        if (obj->side == 3)
            strcpy(g_SideText, MenuText("Client", "STRCLI17"));
        y += 24;
        sprintf(g_InfoText, g_SideText);
        DrawViewText(v, x + 40, y, 0, g_InfoText, &g_SmallFont, 0x9600, 0);
    }
    if (obj->side == g_PlayerState.player->side) {
        y += 24;
        strcpy(g_InfoText, MapGridName(&obj->pos));
        DrawViewText(v, x + 40, y, 0, g_InfoText, &g_SmallFont, 0x9600, 0);
    }
    if (obj->side == g_PlayerState.player->side) {
        y += 48;
        sprintf(g_InfoText, MenuText("Cmap", "CMAP_HEADING_PLAN"));
        DrawViewText(v, x1, y, 0, g_InfoText, &g_SmallFont, 0x9600, 0);
        y += 24;
        if (obj->side != g_PlayerState.player->side)
            strcpy(g_InfoText, "-");
        else {
            g_InfoText[0] = 0;
            if (obj->info)
                sprintf(g_InfoText, obj->info->text);
            if (!g_InfoText[0])
                strcpy(g_InfoText, MenuText("Cmap", "CMAP_PLANNONE"));
        }
        DrawViewText(v, x + 40, y, 0, g_InfoText, &g_SmallFont, 0x9600, 0);
    }
    if (obj->side == g_PlayerState.player->side) {
        sprintf(g_InfoText, MenuText("Cmap", "CMAP_HEADING_WEAPONS"));
        y += 48;
        DrawViewText(v, x1, y, 0, g_InfoText, &g_SmallFont, 0x9600, 0);
    }
}

// 0x42b7b0: the information on a waypoint: its name, its place and its
// owner (when it is not the player).
void CmapInfoItem(VIEWPORT *v, OBJECT *obj, int x, int y)
{
    sprintf(g_ItemText, MenuText("Cmap", "CMAP_ITEM_WAYPOINT"));
    DrawViewText(v, x + 20, y, 0, g_ItemText, &g_SmallFont, 0x9600, 0);
    y += 24;
    sprintf(g_ItemText, OBJ_NAME(obj));
    DrawViewText(v, x + 40, y, 0, g_ItemText, &g_SmallFont, 0x9600, 0);
    y += 24;
    sprintf(g_ItemText, MapGridName(&obj->pos));
    DrawViewText(v, x + 40, y, 0, g_ItemText, &g_SmallFont, 0x9600, 0);
    if (obj->def->kind == 0x17c9) {
        if (!obj->unknown134) {
            y += 24;
            sprintf(g_ItemText, MenuText("Cmap", "CMAP_HEADING_OWNER"));
            DrawViewText(v, x + 20, y, 0, g_ItemText, &g_SmallFont, 0x9600, 0);
            sprintf(g_ItemText, MenuText("Cmap", "CMAP_ITEM_UNKNOWN"));
            y += 24;
            DrawViewText(v, x + 40, y, 0, g_ItemText, &g_SmallFont, 0x9600, 0);
        } else if ((OBJECT *)obj->unknown134 != g_PlayerState.player) {
            y += 24;
            sprintf(g_ItemText, MenuText("Cmap", "CMAP_HEADING_OWNER"));
            DrawViewText(v, x + 20, y, 0, g_ItemText, &g_SmallFont, 0x9600, 0);
            sprintf(g_ItemText, OBJ_NAME(obj->unknown134));
            y += 24;
            DrawViewText(v, x + 40, y, 0, g_ItemText, &g_SmallFont, 0x9600, 0);
        }
    }
}

// 0x42b970: the information on a building: its name and its place.
void CmapInfoBuilding(VIEWPORT *v, OBJECT *obj, int x, int y)
{
    sprintf(g_BuildingText, MenuText("Cmap", "CMAP_ITEM_BUILDING"));
    DrawViewText(v, x + 20, y, 0, g_BuildingText, &g_SmallFont, 0x9600, 0);
    y += 24;
    sprintf(g_BuildingText, OBJ_NAME(obj));
    DrawViewText(v, x + 40, y, 0, g_BuildingText, &g_SmallFont, 0x9600, 0);
    sprintf(g_BuildingText, MapGridName(&obj->pos));
    y += 24;
    DrawViewText(v, x + 40, y, 0, g_BuildingText, &g_SmallFont, 0x9600, 0);
}

// 0x42ba40: the information on a vehicle: its name and its place.
void CmapInfoVehicle(VIEWPORT *v, OBJECT *obj, int x, int y)
{
    sprintf(g_VehicleText, MenuText("Cmap", "CMAP_ITEM_VEHICLE"));
    DrawViewText(v, x + 20, y, 0, g_VehicleText, &g_SmallFont, 0x9600, 0);
    y += 24;
    sprintf(g_VehicleText, OBJ_NAME(obj));
    DrawViewText(v, x + 40, y, 0, g_VehicleText, &g_SmallFont, 0x9600, 0);
    sprintf(g_VehicleText, MapGridName(&obj->pos));
    y += 24;
    DrawViewText(v, x + 40, y, 0, g_VehicleText, &g_SmallFont, 0x9600, 0);
}

#pragma auto_inline(on)

// 0x42d480: the settings of the waypoints from those of the player.
void GetWaySettings(void)
{
    OBJINFO *info = g_PlayerState.player->info;

    g_OldWay1 = OBJ_FIELD(info, char, 0x10a);
    g_OldWay2 = OBJ_FIELD(info, char, 0x10b);
    g_OldWay3 = OBJ_FIELD(info, char, 0x10e);
    g_OldWay4 = OBJ_FIELD(info, char, 0x10f);
    g_OldWay5 = OBJ_FIELD(info, char, 0x10c);
    g_OldWay6 = OBJ_FIELD(info, char, 0x10d);
    g_Way1 = OBJ_FIELD(info, char, 0x10a);
    g_Way2 = OBJ_FIELD(info, char, 0x10b);
    g_Way3 = OBJ_FIELD(info, char, 0x10e);
    g_Way4 = OBJ_FIELD(info, char, 0x10f);
    g_Way5 = OBJ_FIELD(info, char, 0x10c);
    g_Way6 = OBJ_FIELD(info, char, 0x10d);
}

// A button of a weapon slot.
inline BUTTON *WeapButton(VIEWPORT *v, int x, int y)
{
    BUTTON *b;

    ViewPoint(v, &x, &y);
    b = AddButton(v, g_NoText, x, y, (BUTTONFN)Nothing);
    b->flags = b->flags & ~1 | 0x84;
    return b;
}

// 0x42d530: the page of the weapons: two buttons for each of the six
// slots and the button "request weapons" (the player may change his
// weapons only in some states).
// near: retail stores the flags of the second button after its image and
// its slot (scheduling).
void CmapWeapons(VIEWPORT *v)
{
    int want;
    int show;
    int n, i, y;
    BUTTON *b;

    want = 0;
    show = 0;
    if ((g_PlayerState.player->flags & 0x1000000) || GetState4())
        show = 1;
    RemoveButtons(0);
    n = 0;
    for (i = 0; i < CMAP_BUTTONS; i++) {
        if (g_Buttons[i].used && g_Buttons[i].group == 1)
            n++;
    }
    if (!n)
        want = 1;
    if (show) {
    for (y = 0xd4, i = 0; i < 6; y += 0x50, i++) {
        if (want) {
            b = WeapButton(v, 0x17c, y);
            b->image = g_WeapImage1;
            b->bar = i;
            b->group = 1;
            b = WeapButton(v, 0x17c, y + 0x1c);
            b->image = g_WeapImage2;
            b->bar = i;
            b->group = 1;
        }
    }
    if (want) {
        b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_REQUESTWEAP"), 0x150, 0x2b8, CmapSetWay, 0x12c);
        b->group = 1;
    }
    } else
        RemoveButtons(1);
    DrawButtons(v);
}

// 0x42d770: the text of the map with its names ({PLAYER}, {TEAMMATE}) in
// g_CmapText. The names are not replaced: retail compares them and does
// nothing.
char *ExpandNames(char *text)
{
    char key[32] = "";
    char *out;
    char *p;
    int n;

    if (!text)
        return 0;
    out = g_CmapText;
    while ((p = strchr(text, '{')) != 0) {
        n = p - text;
        strncpy(out, text, n);
        out += n;
        text = p + 1;
        p = strchr(text, '}');
        if (!p)
            break;
        n = p - text;
        strncpy(key, text, n);
        key[n] = 0;
        text = p + 1;
        if (_stricmp(key, "PLAYER"))
            _stricmp(key, "TEAMMATE");
    }
    strcpy(out, text);
    return g_CmapText;
}

char *GameSettings0(char *p);
char *GameSettings1(char *p);
char *GameSettings2(char *p);
char *GameSettings3(char *p);
char *GameSettings4(char *p);
char *GameSettings5(char *p);
char *GameSettings6(char *p);
char *GameSettings7(char *p);
char *GameSettings8(char *p);

// 0x42d860: the settings of a cooperative game.
char *GameSettings2(char *p)
{
    if (!g_Multiplayer)
        return p + sprintf(p, "\rn/a\r");
    p += sprintf(p, " %s\r", MenuText("Cmap", "CMAP_SS_COOP"));
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_GAME"), g_GameName);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_HOST"), g_HostName);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_REPLAY"), g_ReplayNames[g_ReplayMode]);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMEOUT"), g_Timeout);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_STARTDELAY"), g_StartDelay);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_TRACERS"), g_YesNo[!(g_GameFlags & 1)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_IFF"), g_YesNo[(g_GameFlags & 2) == 2]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BREAKX"), g_YesNo[!(g_GameFlags & 8)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_EXTERNALVIEW"), g_YesNo[!(g_GameFlags & 0x40)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_FFIRE"), g_YesNo[(g_GameFlags & 0x200) == 0x200]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_FTAGS"), g_YesNo[!(g_GameFlags & 0x400)]);
    return p + sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BLTSPRD"), g_YesNo[(g_GameFlags & 0x2000) == 0x2000]);
}

// 0x42db30: the settings of a deathmatch.
char *GameSettings0(char *p)
{
    p += sprintf(p, " %s\r", MenuText("Cmap", "CMAP_SS_DM"));
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_GAME"), g_GameName);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_HOST"), g_HostName);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMELIMIT"), g_TimeLimit);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXPLRS"), g_9fb174);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_REPLAY"), g_ReplayNames[g_ReplayMode]);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXKILLS"), g_MaxKills);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMEOUT"), g_Timeout);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_STARTDELAY"), g_StartDelay);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DSTRYBLD"), g_YesNo[g_DestroyBuildings]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DEATHMSG"), g_YesNo[g_DeathMessages]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_TRACERS"), g_YesNo[!(g_GameFlags & 1)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_EXTERNALVIEW"), g_YesNo[!(g_GameFlags & 0x40)]);
    return p + sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BLTSPRD"), g_YesNo[(g_GameFlags & 0x2000) == 0x2000]);
}

// 0x42ddd0: the settings of a team deathmatch.
char *GameSettings1(char *p)
{
    p += sprintf(p, " %s\r", MenuText("Cmap", "CMAP_SS_TDM"));
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_GAME"), g_GameName);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_HOST"), g_HostName);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMELIMIT"), g_TimeLimit);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXPLRS"), g_9fb174);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_REPLAY"), g_ReplayNames[g_ReplayMode]);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXLIVES"), g_MaxLives);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXKILLS"), g_MaxKills);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMEOUT"), g_Timeout);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_STARTDELAY"), g_StartDelay);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DSTRYBLD"), g_YesNo[g_DestroyBuildings]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DEATHMSG"), g_YesNo[g_DeathMessages]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_TRACERS"), g_YesNo[!(g_GameFlags & 1)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_IFF"), g_YesNo[(g_GameFlags & 2) == 2]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_CHOOSETEAMS"), g_YesNo[(g_GameFlags & 4) == 4]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BREAKX"), g_YesNo[!(g_GameFlags & 8)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_EXTERNALVIEW"), g_YesNo[!(g_GameFlags & 0x40)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_FFIRE"), g_YesNo[(g_GameFlags & 0x200) == 0x200]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_FTAGS"), g_YesNo[!(g_GameFlags & 0x400)]);
    return p + sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BLTSPRD"), g_YesNo[(g_GameFlags & 0x2000) == 0x2000]);
}

// 0x42e1d0: the settings of king of the hill.
char *GameSettings4(char *p)
{
    p += sprintf(p, " %s\r", MenuText("Cmap", "CMAP_SS_KOTH"));
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_GAME"), g_GameName);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_HOST"), g_HostName);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMELIMIT"), g_TimeLimit);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_KOTHTIME"), g_KothTime);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXPLRS"), g_9fb174);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_REPLAY"), g_ReplayNames[g_ReplayMode]);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXLIVES"), g_MaxLives);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMEOUT"), g_Timeout);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_STARTDELAY"), g_StartDelay);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DSTRYBLD"), g_YesNo[g_DestroyBuildings]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DEATHMSG"), g_YesNo[g_DeathMessages]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_TRACERS"), g_YesNo[!(g_GameFlags & 1)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_EXTERNALVIEW"), g_YesNo[!(g_GameFlags & 0x40)]);
    return p + sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BLTSPRD"), g_YesNo[(g_GameFlags & 0x2000) == 0x2000]);
}

// 0x42e4a0: the settings of team king of the hill.
char *GameSettings3(char *p)
{
    p += sprintf(p, " %s\r", MenuText("Cmap", "CMAP_SS_TKOTH"));
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_GAME"), g_GameName);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_HOST"), g_HostName);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMELIMIT"), g_TimeLimit);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_KOTHTIME"), g_KothTime);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXPLRS"), g_9fb174);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_REPLAY"), g_ReplayNames[g_ReplayMode]);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXLIVES"), g_MaxLives);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMEOUT"), g_Timeout);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_STARTDELAY"), g_StartDelay);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DSTRYBLD"), g_YesNo[g_DestroyBuildings]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DEATHMSG"), g_YesNo[g_DeathMessages]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_TRACERS"), g_YesNo[!(g_GameFlags & 1)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_IFF"), g_YesNo[(g_GameFlags & 2) == 2]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_CHOOSETEAMS"), g_YesNo[(g_GameFlags & 4) == 4]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BREAKX"), g_YesNo[!(g_GameFlags & 8)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_EXTERNALVIEW"), g_YesNo[!(g_GameFlags & 0x40)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_FFIRE"), g_YesNo[(g_GameFlags & 0x200) == 0x200]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_FTAGS"), g_YesNo[!(g_GameFlags & 0x400)]);
    return p + sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BLTSPRD"), g_YesNo[(g_GameFlags & 0x2000) == 0x2000]);
}

// 0x42e8a0: the settings of capture the flag.
char *GameSettings7(char *p)
{
    p += sprintf(p, " %s\r", MenuText("Cmap", "CMAP_SS_CTF"));
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_GAME"), g_GameName);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_HOST"), g_HostName);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMELIMIT"), g_TimeLimit);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXPLRS"), g_9fb174);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_REPLAY"), g_ReplayNames[g_ReplayMode]);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXLIVES"), g_MaxLives);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXKILLS"), g_MaxKills);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMEOUT"), g_Timeout);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_STARTDELAY"), g_StartDelay);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DSTRYBLD"), g_YesNo[g_DestroyBuildings]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DEATHMSG"), g_YesNo[g_DeathMessages]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_TRACERS"), g_YesNo[!(g_GameFlags & 1)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_IFF"), g_YesNo[(g_GameFlags & 2) == 2]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_CHOOSETEAMS"), g_YesNo[(g_GameFlags & 4) == 4]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BREAKX"), g_YesNo[!(g_GameFlags & 8)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_EXTERNALVIEW"), g_YesNo[!(g_GameFlags & 0x40)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_FFIRE"), g_YesNo[(g_GameFlags & 0x200) == 0x200]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_FTAGS"), g_YesNo[!(g_GameFlags & 0x400)]);
    return p + sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BLTSPRD"), g_YesNo[(g_GameFlags & 0x2000) == 0x2000]);
}

// 0x42eca0: the settings of search and destroy.
char *GameSettings5(char *p)
{
    p += sprintf(p, " %s\r", MenuText("Cmap", "CMAP_SS_SANDD"));
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_GAME"), g_GameName);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_HOST"), g_HostName);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMELIMIT"), g_TimeLimit);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXPLRS"), g_9fb174);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_REPLAY"), g_ReplayNames[g_ReplayMode]);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXLIVES"), g_MaxLives);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXKILLS"), g_MaxKills);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMEOUT"), g_Timeout);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_STARTDELAY"), g_StartDelay);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DSTRYBLD"), g_YesNo[g_DestroyBuildings]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DEATHMSG"), g_YesNo[g_DeathMessages]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_TRACERS"), g_YesNo[!(g_GameFlags & 1)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_IFF"), g_YesNo[(g_GameFlags & 2) == 2]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_CHOOSETEAMS"), g_YesNo[(g_GameFlags & 4) == 4]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BREAKX"), g_YesNo[!(g_GameFlags & 8)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_EXTERNALVIEW"), g_YesNo[!(g_GameFlags & 0x40)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_FFIRE"), g_YesNo[(g_GameFlags & 0x200) == 0x200]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_FTAGS"), g_YesNo[!(g_GameFlags & 0x400)]);
    return p + sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BLTSPRD"), g_YesNo[(g_GameFlags & 0x2000) == 0x2000]);
}

// 0x42f0a0: the settings of attack and defend.
char *GameSettings6(char *p)
{
    p += sprintf(p, " %s\r", MenuText("Cmap", "CMAP_SS_AANDD"));
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_GAME"), g_GameName);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_HOST"), g_HostName);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMELIMIT"), g_TimeLimit);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXPLRS"), g_9fb174);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_REPLAY"), g_ReplayNames[g_ReplayMode]);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXLIVES"), g_MaxLives);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXKILLS"), g_MaxKills);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMEOUT"), g_Timeout);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_STARTDELAY"), g_StartDelay);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DSTRYBLD"), g_YesNo[g_DestroyBuildings]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DEATHMSG"), g_YesNo[g_DeathMessages]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_TRACERS"), g_YesNo[!(g_GameFlags & 1)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_IFF"), g_YesNo[(g_GameFlags & 2) == 2]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_CHOOSETEAMS"), g_YesNo[(g_GameFlags & 4) == 4]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BREAKX"), g_YesNo[!(g_GameFlags & 8)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_EXTERNALVIEW"), g_YesNo[!(g_GameFlags & 0x40)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_FFIRE"), g_YesNo[(g_GameFlags & 0x200) == 0x200]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_FTAGS"), g_YesNo[!(g_GameFlags & 0x400)]);
    return p + sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BLTSPRD"), g_YesNo[(g_GameFlags & 0x2000) == 0x2000]);
}

// 0x42f4a0: the settings of flagball.
char *GameSettings8(char *p)
{
    p += sprintf(p, " %s\r", MenuText("Cmap", "CMAP_SS_FBALL"));
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_GAME"), g_GameName);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_HOST"), g_HostName);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMELIMIT"), g_TimeLimit);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXPLRS"), g_9fb174);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_REPLAY"), g_ReplayNames[g_ReplayMode]);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXLIVES"), g_MaxLives);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_MAXKILLS"), g_MaxKills);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_TIMEOUT"), g_Timeout);
    p += sprintf(p, " %s %ld\r", MenuText("Cmap", "CMAP_SS_STARTDELAY"), g_StartDelay);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DSTRYBLD"), g_YesNo[g_DestroyBuildings]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_DEATHMSG"), g_YesNo[g_DeathMessages]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_TRACERS"), g_YesNo[!(g_GameFlags & 1)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_IFF"), g_YesNo[(g_GameFlags & 2) == 2]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_CHOOSETEAMS"), g_YesNo[(g_GameFlags & 4) == 4]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BREAKX"), g_YesNo[!(g_GameFlags & 8)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_EXTERNALVIEW"), g_YesNo[!(g_GameFlags & 0x40)]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_FFIRE"), g_YesNo[(g_GameFlags & 0x200) == 0x200]);
    p += sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_FTAGS"), g_YesNo[!(g_GameFlags & 0x400)]);
    return p + sprintf(p, " %s %s\r", MenuText("Cmap", "CMAP_SS_BLTSPRD"), g_YesNo[(g_GameFlags & 0x2000) == 0x2000]);
}

// 0x42f8a0: the text of the settings of the server (g_SettingsText, the
// right side of the briefing page) for the game type; removes the scroll
// bars.
void CmapSettings(void)
{
    char *p;
    int i;

    p = g_SettingsText + sprintf(g_SettingsText, "%s\r", MenuText("Cmap", "CMAP_SETTINGS"));
    switch (g_GameType) {
    case 2:
        GameSettings2(p);
        break;
    case 0:
        GameSettings0(p);
        break;
    case 1:
        GameSettings1(p);
        break;
    case 4:
        GameSettings4(p);
        break;
    case 3:
        GameSettings3(p);
        break;
    case 7:
        GameSettings7(p);
        break;
    case 5:
        GameSettings5(p);
        break;
    case 6:
        GameSettings6(p);
        break;
    case 8:
        GameSettings8(p);
        break;
    }
    for (i = 0; i < g_NumScrollBars; i++) {
        FreeButton(g_ScrollBars[i].buttons[0]);
        FreeButton(g_ScrollBars[i].buttons[1]);
        FreeButton(g_ScrollBars[i].buttons[2]);
        FreeButton(g_ScrollBars[i].buttons[3]);
        FreeButton(g_ScrollBars[i].buttons[4]);
    }
    g_NumScrollBars = 0;
}

}

// The pages of the command map (cmap.h's CMAPPAGE): the name, then the
// functions init, draw, close and input (Nothing: none), and a flag.
CMAPPAGE g_CmapPages[7] = {                                  // 0x624ab0
    { "!Map", ResetCmap429d80, CmapMapPage, Nothing, CmapMapInput, 0 },
    { "VON", Nothing, CmapVonPage, Nothing, Nothing, 0 },
    { "!Players", Nothing, CmapPlayersPage, Nothing, Nothing, 0 },
    { "!Team", Nothing, CmapTeamPage, Nothing, Nothing, 0 },
    { "!Weapons", GetWaySettings, CmapWeapons, Nothing, Nothing, 4 },
    { "!Mission", CmapSettings, CmapBriefing, Nothing, Nothing, 4 },
    { "", 0, 0, 0, 0, 0 },
};
