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
#include "game.h"


// The globals of this file (.bss 0x7cfe7c..0x7d09b8, the first part).
int g_CmapDragging;                                          // 0x7cfe7c, 1: the right button moves the map
int g_CmapMoving;                                            // 0x7cfe80, 1: the left button moves a waypoint
OBJECT *g_CmapPicked;                                        // 0x7cfe84, the waypoint that the left button moves
int g_CmapMouseX;                                            // 0x7cfe88 (neticon.cpp)
int g_CmapMouseY;                                            // 0x7cfe8c
int g_CmapDragX;                                             // 0x7cfe90, the mouse at the last frame
int g_CmapDragY;                                             // 0x7cfe94
int g_7cfe98;                                                // 0x7cfe98
int g_7cfe9c;                                                // 0x7cfe9c
int g_CmapBuildings;                                         // 0x7cfea0 (briefing.cpp: the switches of the map)
int g_CmapVehicles;                                          // 0x7cfea4
int g_CmapWaypoints;                                         // 0x7cfea8
int g_CmapPeople;                                            // 0x7cfeac
int g_CmapNames;                                             // 0x7cfeb0
int g_CmapGrid;                                              // 0x7cfeb4
int g_CmapSendToAll;                                         // 0x7cfebc, 1: a click puts a new waypoint
BUTTON *g_CmapWayButton;                                     // 0x7cfec0, the button of the new waypoint
int g_Scroll1;                                               // 0x7cfec4, the positions of the scroll bars
int g_Scroll2;                                               // 0x7cfec8
int g_Scroll3;                                               // 0x7cfecc
int g_Scroll4;                                               // 0x7cfed0
int g_Scroll5;                                               // 0x7cfed4
int g_CmapDone;                                              // 0x7cfed8
char g_CmapText[0x804];                                      // 0x7cfedc, the text with its names
// The array has 16 lines. The element 17 is not used: it keeps the
// address after the lines (the end of the loops of CmapVonPage and
// CmapPlayersPage, 0x7d0a20) in this array. Without it, that address is
// another global of this file in our link, and the linked score gives
// that global to 0x7d0a20.
CMAPLINE g_VonLines[17];                                     // 0x7d06e0, the players of the page "VON" (control.cpp)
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
void CmapMapInput(VIEWPORT *v);                              // 0x429d90
void CmapMapPage(VIEWPORT *v);                               // 0x42a220
void CmapVonPage(VIEWPORT *v);                               // 0x42bb10
void CmapPlayersPage(VIEWPORT *v);                           // 0x42c000
void CmapTeamPage(VIEWPORT *v);                              // 0x42c620
void CmapBriefing(VIEWPORT *v);                              // 0x42fa10 (briefing.cpp)
}
extern "C" int GetState4(void);                                       // 0x425830
extern int g_CmapCursor;                                     // 0x7cfd5c (neticon.cpp's .bss): 1, 2, 3
extern int g_MouseEvents;                                    // 0x7cfd74 (neticon.cpp), bit 0: a click
extern OBJECT *g_CmapSel;                                    // 0x7cfd08 (neticon.cpp), the selected waypoint
extern "C" {
void MapToWorld(VIEWPORT *v, int *x, int *z);                // 0x46c190 (terrain.cpp)
int NearestMapPoint(int x, int y);                           // 0x46b950 (terrain.cpp)
OBJECT *AddWaypoint(int x, int y, char *name, OBJECT *owner); // 0x4873a0 (waypoint.cpp)
void AskText(char *title, char *text, void (*fn)(char *name), int max); // 0x4622b0 (overlay.cpp)
void CmapRename(char *name);                                 // 0x4304e0 (control.cpp)
void CmapShowWaypoint(VIEWPORT *v, OBJECT *way);             // 0x42aca0
void SetTerrainFlag(int v);                                  // 0x46aca0 (main.cpp)
void DrawMap(VIEWPORT *v, int x, int z, int zoom, int x1, int y1, int x2, int y2, int grid, int a, int b, unsigned int flags); // 0x46acb0 (terrain.cpp): draws the map
// briefing.cpp: the buttons of the page of the map
void CmapBuildings(int up);                                  // 0x42fc80
void CmapVehicles(int up);                                   // 0x42fcc0
void CmapWaypoints(int up);                                  // 0x42fd00
void CmapPeople(int up);                                     // 0x42fd40
void CmapNames(int up);                                      // 0x42fd80
void CmapGrid(int up);                                       // 0x42fdc0
void CmapZoomOut(void);                                      // 0x42fe00
void CmapZoomIn(void);                                       // 0x42fe30
void CmapSendToAll(int up);                                  // 0x42fe70
void CmapMakePerm(int up);                                   // 0x42feb0
// control.cpp: the buttons of a waypoint
void CmapSelect(void);                                       // 0x4300e0
void CmapSetDone(void);                                      // 0x4300f0
void CmapDelete(int up);                                     // 0x430270
void CmapSetOwner(void);                                     // 0x430320
void CmapAskRename(int up);                                  // 0x4303c0
void CmapScroll1(void);                                      // 0x430490
void CmapScroll2(void);                                      // 0x4304a0
void CmapSetPlanPart(int up);                                // 0x42fef0 (control.cpp)
void CmapSetPlan(int up);                                    // 0x430020 (control.cpp)
void HoverButtons(int x, int y);                             // 0x429310 (neticon.cpp)
void CmapUnmute(int up);                                     // 0x4300a0 (control.cpp)
void CmapMute(int up);                                       // 0x430410 (control.cpp)
int IsMarked2(OBJECT *obj);                                  // 0x426490 (client.cpp)
int IsMarked1(OBJECT *obj);                                  // 0x4264c0 (client.cpp)
}
// The images of the buttons of the page of the map (neticon.cpp's .bss).
extern char g_ResetImage[];                                  // 0x7cfe2c
extern char g_SendImage[];                                   // 0x7cfe3c
extern char g_PermImage[];                                   // 0x7cfe6c
extern char g_MuteImage[];                                   // 0x7cfe1c
extern char g_RecvImage[];                                   // 0x7cfe4c
extern int g_ButtonTextH;                                    // 0x7cfd80 (neticon.cpp)
extern int g_NumVonLines;                                    // 0x7c72dc (neticon.cpp's .bss)
extern int g_ReportColor2;                                   // 0x9f3674 (gameloop.cpp)
int g_7cfeb8;                                                // 0x7cfeb8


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

// 0x429d90: the input of the page of the map: the right button moves the
// map, the left button selects a waypoint and moves it, or puts a new
// waypoint (after the button "new waypoint").
// near: registers of the test of the box (retail keeps the mouse x in ecx
// and the mouse y in eax; ours the reverse). The mouse is the first
// operand of each test, as in retail. Tried without result: other names,
// the other order of the copies in the drag block, locals for the mouse;
// in wave 2: the bounds as first operands (all four, or of x or y only).
void CmapMapInput(VIEWPORT *v)
{
    int x1, x2, y1, y2;
    int i;

    x1 = 0x30;
    y1 = 200;
    x2 = 0x280;
    y2 = 0x290;
    ViewPoint(v, &x1, &y1);
    ViewPoint(v, &x2, &y2);
    if (g_CmapMouseX > x1 && g_CmapMouseX < x2 && g_CmapMouseY > y1 && g_CmapMouseY < y2) {
        if (g_Mouse.buttons & 2) {
            if (g_CmapDragging) {
                int ax, ay, bx, by;

                ay = g_CmapMouseY;
                bx = g_CmapMouseX;
                ax = g_CmapDragX;
                by = g_CmapDragY;
                MapToWorld(v, &ax, &by);
                MapToWorld(v, &bx, &ay);
                g_7cfe98 += ax - bx;
                g_7cfe9c += by - ay;
                if (g_7cfe98 > 0x4000000)
                    g_7cfe98 = 0x4000000;
                else if (g_7cfe98 < -0x4000000)
                    g_7cfe98 = -0x4000000;
                if (g_7cfe9c > 0x4000000)
                    g_7cfe9c = 0x4000000;
                else if (g_7cfe9c < -0x4000000)
                    g_7cfe9c = -0x4000000;
            }
            g_CmapDragX = g_CmapMouseX;
            g_CmapDragY = g_CmapMouseY;
            g_CmapDragging = 1;
            g_CmapCursor = 1;
        } else {
            g_CmapDragging = 0;
            g_CmapCursor = 2;
        }
        if (g_MouseEvents & 1) {
            g_CmapDone = 0;
            for (i = 0; i < g_NumScrollBars; i++) {
                FreeButton(g_ScrollBars[i].buttons[0]);
                FreeButton(g_ScrollBars[i].buttons[1]);
                FreeButton(g_ScrollBars[i].buttons[2]);
                FreeButton(g_ScrollBars[i].buttons[3]);
                FreeButton(g_ScrollBars[i].buttons[4]);
            }
            g_NumScrollBars = 0;
            if (g_CmapSendToAll) {
                if (!g_CmapMoving) {
                    int ax, ay;

                    ax = g_CmapMouseX;
                    ay = g_CmapMouseY;
                    MapToWorld(v, &ax, &ay);
                    g_CmapSel = AddWaypoint(ax, ay, "WP", g_PlayerState.player);
                    RemoveButtons(2);
                    RemoveButtons(3);
                    CmapShowWaypoint(&g_Viewport, g_CmapSel);
                    AskText(MenuText("Cmap", "CMAP_WPNAME"), 0, CmapRename, 0x10);
                }
                g_CmapSendToAll = 0;
                g_CmapWayButton->state = 0;
            } else {
                if (!g_CmapMoving) {
                    g_CmapPicked = (OBJECT *)NearestMapPoint(g_CmapMouseX, g_CmapMouseY);
                    if (g_CmapPicked) {
                        g_CmapSel = g_CmapPicked;
                        RemoveButtons(2);
                        RemoveButtons(3);
                        CmapShowWaypoint(&g_Viewport, g_CmapPicked);
                        if (g_CmapPicked->def->category != 7 && g_CmapPicked->def->kind != 0x1775 && g_CmapPicked->def->kind != 0x17c9)
                            g_CmapPicked = 0;
                    }
                }
                if (g_CmapPicked && g_CmapMoving) {
                    int ax, ay, bx, by;

                    ax = g_CmapDragX;
                    ay = g_CmapDragY;
                    bx = g_CmapMouseX;
                    by = g_CmapMouseY;
                    MapToWorld(v, &ax, &ay);
                    MapToWorld(v, &bx, &by);
                    g_CmapPicked->pos.x += bx - ax;
                    g_CmapPicked->pos.y += by - ay;
                }
            }
            g_CmapDragX = g_CmapMouseX;
            g_CmapDragY = g_CmapMouseY;
            g_CmapMoving = 1;
        } else {
            g_CmapMoving = 0;
            g_CmapPicked = 0;
        }
    } else {
        g_CmapMoving = 0;
        g_CmapDragging = 0;
    }
    if (g_CmapSendToAll)
        g_CmapCursor = 3;
}

void CmapPlayers(VIEWPORT *v, int nbars);
void CmapInfo(VIEWPORT *v, OBJECT *obj, int x, int y);

// A switch of the page of the map: a text button that shows its state.
inline BUTTON *SwitchButton(char *text, int x, int y, BUTTONFN fn)
{
    BUTTON *b;
    int w, h;

    ViewPoint(&g_Viewport, &x, &y);
    b = AddButton(&g_Viewport, text, x, y, fn);
    h = 0;
    w = 0x98;
    ViewPoint(&g_Viewport, &w, &h);
    SizeButton(b, w, h);
    return b;
}

// A text button with the size set in place and without the flag 0x20.
inline BUTTON *PlainButton(char *text, int x, int y, BUTTONFN fn, int width)
{
    BUTTON *b;
    int w, h;

    ViewPoint(&g_Viewport, &x, &y);
    b = AddButton(&g_Viewport, text, x, y, fn);
    h = 0;
    w = width;
    ViewPoint(&g_Viewport, &w, &h);
    if (w)
        b->x2 = b->x1 + w;
    if (h)
        b->y2 = b->y1 + h;
    return b;
}

// Gives a button an image of size x size (0: the size of the button).
inline void ButtonImage(BUTTON *b, void *image, int size)
{
    b->flags |= 4;
    b->image = image;
    if (size) {
        b->x2 = b->x1 + size;
        b->y2 = b->y1 + size;
    }
    b->flags &= ~1;
}

// near: one block (5 instructions). After the first switch retail stores
// the flags and the state of the button two instructions later (after
// the two pushes of the next MenuText, and after the stores of the next
// x and y). The second and the third switch agree. Tried: the order of
// the two statements, 0x20 and 0x200 as two statements. Wave 5: retail
// has the stores in the order flags, y, x, state, where ours has flags,
// state, y, x. Tried: a local for the state (other registers), the two
// statements as one comma expression and as an inline function (no
// change), the state through a pointer local (state, then `orl`), the
// flags through a pointer local (`orl` first). The nearcheck TWIN
// findings of this function are pairings (the callbacks have one shape).
// 0x42a220: draws the page of the map: the map, its switches and its
// buttons (zoom, new waypoint), and the selected waypoint.
// The switches set their state before the flags 0x20 and 0x200 (the
// inline functions SwitchButton and PlainButton do not set 0x20): retail
// reads the switch global before the flags of the button. The dead locals
// d1 to d8 make the function larger for the inline budget: without them
// VC6 refuses the last TextButton, which retail has inline.
void CmapMapPage(VIEWPORT *v)
{
    unsigned int flags;
    int n;
    int i;
    int size;
    BUTTON *b;
    // dead: for the inline budget
    int d1 = (int)v * 2, d2 = (int)v * 3, d3 = (int)v * 5, d4 = (int)v * 7;
    int d5 = (int)v * 2, d6 = (int)v * 3, d7 = (int)v * 5, d8 = (int)v * 7;

    flags = 0xd010;
    if (g_CmapNames)
        flags = 0xd012;
    if (g_CmapGrid)
        flags |= 1;
    if (g_CmapPeople)
        flags |= 8;
    if (g_CmapWaypoints)
        flags |= 4;
    if (g_CmapVehicles)
        flags |= 0x20;
    if (g_7cfeb8)
        flags |= 0x2000;
    SetTerrainFlag((int)g_CmapSel);
    DrawMap(v, g_PlayerState.player->pos.x + g_7cfe98, g_PlayerState.player->pos.y + g_7cfe9c,
        g_PlayerState.cmapzoom, 0x30, 200, 0x280, 0x290, g_CmapBuildings, 0, 1, flags);
    n = 0;
    for (i = 0; i < CMAP_BUTTONS; i++) {
        if (g_Buttons[i].used && g_Buttons[i].group == 0)
            n++;
    }
    if (!n) {
        b = SwitchButton(MenuText("Cmap", "CMAP_BTN_GRIDLINES"), 0x30, 0x29c, CmapBuildings);
        b->state = g_CmapBuildings != 0;
        b->flags |= 0x220;
        b = SwitchButton(MenuText("Cmap", "CMAP_BTN_NAMES"), 0x30, 0x2bc, CmapVehicles);
        b->state = g_CmapVehicles != 0;
        b->flags |= 0x220;
        b = SwitchButton(MenuText("Cmap", "CMAP_BTN_PEOPLE"), 0xd0, 0x29c, CmapWaypoints);
        b->state = g_CmapWaypoints != 0;
        b->flags |= 0x220;
        b = PlainButton(MenuText("Cmap", "CMAP_BTN_WAYPOINTS"), 0xd0, 0x2bc, CmapPeople, 0x98);
        b->state = g_CmapPeople != 0;
        b->flags |= 0x220;
        b = PlainButton(MenuText("Cmap", "CMAP_BTN_VEHICLES"), 0x170, 0x29c, CmapNames, 0x98);
        b->state = g_CmapNames != 0;
        b->flags |= 0x220;
        b = PlainButton(MenuText("Cmap", "CMAP_BTN_BUILDINGS"), 0x170, 0x2bc, CmapGrid, 0x98);
        b->state = g_CmapGrid != 0;
        b->flags |= 0x220;
        size = (g_ButtonTextH + 2) * v->width / 800;
        b = TextButton(&g_Viewport, "W", 0x210, 0x29c, CmapSendToAll, 0x20);
        g_CmapWayButton = b;
        ButtonImage(b, g_SendImage, size);
        b = PlainButton("D", 0x210, 0x2bc, CmapMakePerm, 0x20);
        b->state = g_PlayerState.cmapperm;
        b->flags |= 0x20;
        ButtonImage(b, g_PermImage, size);
        b = TextButton(&g_Viewport, "><", 0x238, 0x29c, (BUTTONFN)ResetCmap429d80, 0x20);
        ButtonImage(b, g_ResetImage, size);
        TextButton(&g_Viewport, "+", 0x260, 0x29c, (BUTTONFN)CmapZoomOut, 0x20);
        TextButton(&g_Viewport, "-", 0x260, 0x2bc, (BUTTONFN)CmapZoomIn, 0x20);
    }
    DrawButtons(v);
    DrawScrollBars(v);
    if (g_CmapDone)
        CmapPlayers(v, 1);
    else if (g_CmapSel)
        CmapInfo(v, g_CmapSel, 0x2ac, 200);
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

// 0x42aca0: the buttons of the selected object of the map, from the bottom
// up: for a player "bozo" and "set waypoint", for a waypoint "send to",
// "delete", "rename", "make permanent" and "set waypoint".
void CmapShowWaypoint(VIEWPORT *v, OBJECT *obj)
{
    BUTTON *b;
    int y;

    if (!obj || g_CmapPage == 1)
        return;
    y = 0x2b8;
    if (obj - g_Objects < 256) {
        if (obj->flags & 1) {
            b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_BOZO"), 0x2b0, y, (BUTTONFN)Nothing, 0x118);
            b->group = 2;
            y -= 0x20;
        }
        if (obj->side == g_PlayerState.player->side) {
            b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_SETWAY"), 0x2b0, y, (BUTTONFN)CmapSelect, 0x118);
            b->group = 2;
            y -= 0x20;
        }
    }
    if (obj->def) {
        if (obj->def->category == 7 || obj->def->kind == 0x1775) {
            b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_SETWAY"), 0x2b0, y, (BUTTONFN)CmapSelect, 0x118);
            b->group = 2;
            y -= 0x20;
        }
        if (obj->def->kind == 0x17c9) {
            if (g_Multiplayer) {
                b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_SENDTO"), 0x2b0, y, (BUTTONFN)CmapSetDone, 0x118);
                b->group = 2;
                y -= 0x20;
            }
            b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_DELETE"), 0x2b0, y, CmapDelete, 0x118);
            b->group = 2;
            y -= 0x20;
            b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_RENAME"), 0x2b0, y, CmapAskRename, 0x118);
            b->group = 2;
            y -= 0x20;
            if ((OBJECT *)obj->unknown134 != g_PlayerState.player) {
                b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_MAKEPERM"), 0x2b0, y, (BUTTONFN)CmapSetOwner, 0x118);
                b->group = 2;
                y -= 0x20;
            }
            b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_SETWAY"), 0x2b0, y, (BUTTONFN)CmapSelect, 0x118);
            b->group = 2;
            y -= 0x20;
        }
        if (obj->def->kind == 0xffb || obj->def->kind == 0xffd) {
            b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_SETWAY"), 0x2b0, y, (BUTTONFN)CmapSelect, 0x118);
            b->group = 2;
            y -= 0x20;
        }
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

// A button of the pages of the players: the place is in the
// coordinates of the page.
inline BUTTON *VonButton(char *text, int x, int y, BUTTONFN fn)
{
    ViewPoint(&g_Viewport, &x, &y);
    return AddButton(&g_Viewport, text, x, y, fn);
}

// 0x42bb10: the page of the voice chat (VON): the players with their
// numbers, the selected one between brackets, and the buttons "talk",
// "mute all" and "unmute all".
// The locals of the loop are block locals (y has a register), and the
// three buttons come from an inline function (their x and y share the
// slots of the loop). The name of the line in a pointer local gives the
// loop pointer the base +0.
void CmapVonPage(VIEWPORT *v)
{
    int i;
    int bracket;
    SCROLLBAR *s;
    BUTTON *b;
    char num[16];
    char text[256];

    RemoveButtons(0);
    if (!g_NumScrollBars) {
        s = NewBar(v, 0x260, 0xd8, 0x2a0, CmapScroll1, 0x40, 0x10);
        s->pos = g_Scroll1;
        PlaceThumb(s);
    }
    g_NumVonLines = ListPlayers(g_VonLines, v, 0x50, 0xf0, 0x100, 0x1c, g_Scroll1, 1, 0, 1, 0);
    bracket = g_ReportColor2;
    sprintf(text, MenuText("Cmap", "CMAP_HEADING_NAME"));
    DrawViewText(v, 0x50, 0xcc, 0, text, &g_SmallFont, 0x9600, 0);
    DrawViewText(v, 0x142, 0xc4, 0, MenuText("Cmap", "CMAP_COL_VIOCECHAT"), &g_SmallFont, 0x9600, 2);
    DrawViewText(v, 0x142, 0xd4, 0, MenuText("Cmap", "CMAP_COL_RECIPIENT"), &g_SmallFont, 0x9600, 2);
    DrawViewText(v, 0x1b0, 0xc4, 0, MenuText("Cmap", "CMAP_COL_PLAYER"), &g_SmallFont, 0x9600, 2);
    DrawViewText(v, 0x1b0, 0xd4, 0, MenuText("Cmap", "CMAP_COL_MUTED"), &g_SmallFont, 0x9600, 2);
    DrawViewText(v, 0x21e, 0xc4, 0, MenuText("Cmap", "CMAP_COL_PLAYER"), &g_SmallFont, 0x9600, 2);
    DrawViewText(v, 0x21e, 0xd4, 0, MenuText("Cmap", "CMAP_COL_LISTENING"), &g_SmallFont, 0x9600, 2);
    for (i = 0; i < 16; i++) {
        OBJECT *obj;
        int x, y;
        int color;

        obj = g_VonLines[i].obj;
        x = g_VonLines[i].x1;
        y = g_VonLines[i].y1;
        sprintf(num, "%ld", g_Scroll1 + i + 1);
        if (!obj)
            color = 0x9600;
        else
            color = obj == g_CmapSel ? 0xff00 : 0x9600;
        DrawMenuText(v, x - 4, y + 1, 0, num, &g_SmallFont, 0, 1);
        DrawMenuText(v, x - 5, y, 0, num, &g_SmallFont, color, 1);
        if (i < g_NumVonLines) {
            char *name = g_VonLines[i].text;

            color = 0x9600;
            if (obj == g_CmapSel) {
                DrawMenuText(v, g_VonLines[i].x1, y, 0, "[", &g_SmallFont, bracket, 1);
                DrawMenuText(v, g_VonLines[i].x2, y, 0, "]", &g_SmallFont, bracket, 0);
                color = 0xff00;
            }
            DrawMenuText(v, x + 1, y + 1, 0, name, &g_SmallFont, 0, 0);
            DrawMenuText(v, x, y, 0, name, &g_SmallFont, color, 0);
        }
    }
    if (g_Multiplayer) {
        b = VonButton(g_ReplayNames[5], 0x210, 700, (BUTTONFN)Nothing);
        b->leave = Nothing;
        b->flags |= 0x20;
    }
    b = VonButton(g_ReplayNames[3], 0x38, 700, (BUTTONFN)Nothing);
    b->flags |= 0x20;
    b = VonButton(g_ReplayNames[4], 0xf8, 700, (BUTTONFN)Nothing);
    b->flags |= 0x20;
    if (g_CmapDone)
        CmapPlayers(v, 2);
    else if (g_CmapSel)
        CmapInfo(v, g_CmapSel, 0x2ac, 200);
    HoverButtons(g_CmapMouseX, g_CmapMouseY);
    DrawButtons(v);
    DrawScrollBars(v);
}

// 0x42c000: the page of the players: the players with their numbers,
// the selected one between brackets, and for each other player the
// switches "receive waypoints" and "text chat".
// The locals of the loop are block locals (y has a register). The name
// of the line in a pointer local gives the loop pointer the base +0. The
// corners and the bar of a switch are set through pointers to the
// fields: retail does each of these statements fully before the next,
// and reads the flags again after them.
void CmapPlayersPage(VIEWPORT *v)
{
    int i;
    int bracket;
    int *p, *q, *bar;
    SCROLLBAR *s;
    BUTTON *b;
    char num[16];
    char text[256];

    RemoveButtons(0);
    if (!g_NumScrollBars) {
        s = NewBar(v, 0x260, 0xd8, 0x2a0, CmapScroll1, 0x40, 0x10);
        s->pos = g_Scroll1;
        PlaceThumb(s);
    }
    g_NumVonLines = ListPlayers(g_VonLines, v, 0x50, 0xf0, 0x100, 0x1c, g_Scroll1, 1, 0, 1, 0);
    bracket = g_ReportColor2;
    sprintf(text, MenuText("Cmap", "CMAP_HEADING_NAME"));
    DrawViewText(v, 0x50, 0xcc, 0, text, &g_SmallFont, 0x9600, 0);
    sprintf(text, MenuText("Cmap", "CMAP_RECEIVE"));
    DrawViewText(v, 0x14c, 0xc4, 0, text, &g_SmallFont, 0x9600, 2);
    sprintf(text, MenuText("Cmap", "CMAP_WAYPOINTS"));
    DrawViewText(v, 0x14c, 0xd4, 0, text, &g_SmallFont, 0x9600, 2);
    sprintf(text, MenuText("Cmap", "CMAP_MUTE"));
    DrawViewText(v, 0x1c9, 0xc4, 0, text, &g_SmallFont, 0x9600, 2);
    sprintf(text, MenuText("Cmap", "CMAP_TEXT_CHAT"));
    DrawViewText(v, 0x1c9, 0xd4, 0, text, &g_SmallFont, 0x9600, 2);
    for (i = 0; i < 16; i++) {
        OBJECT *obj;
        int x, y;
        int color;

        obj = g_VonLines[i].obj;
        x = g_VonLines[i].x1;
        y = g_VonLines[i].y1;
        sprintf(num, "%ld", g_Scroll1 + i + 1);
        if (!obj)
            color = 0x9600;
        else
            color = obj == g_CmapSel ? 0xff00 : 0x9600;
        DrawMenuText(v, x - 4, y + 1, 0, num, &g_SmallFont, 0, 1);
        DrawMenuText(v, x - 5, y, 0, num, &g_SmallFont, color, 1);
        if (i < g_NumVonLines) {
            char *name = g_VonLines[i].text;

            color = 0x9600;
            if (obj == g_CmapSel) {
                DrawMenuText(v, g_VonLines[i].x1, y, 0, "[", &g_SmallFont, bracket, 1);
                DrawMenuText(v, g_VonLines[i].x2, y, 0, "]", &g_SmallFont, bracket, 0);
                color = 0xff00;
            }
            DrawMenuText(v, x + 1, y + 1, 0, name, &g_SmallFont, 0, 0);
            DrawMenuText(v, x, y, 0, name, &g_SmallFont, color, 0);
            y -= 2;
            if (obj != g_PlayerState.player) {
                x = v->width * 0x13c / 1024;
                if (IsMarked2(obj)) {
                    b = AddButton(&g_Viewport, "Recv", x, y, CmapUnmute);
                    b->state = 0;
                } else {
                    b = AddButton(&g_Viewport, "No Recv", x, y, CmapUnmute);
                    b->state = 1;
                }
                b->image = g_RecvImage;
                b->flags |= 4;
                p = &b->x1;
                q = &b->x2;
                bar = &b->bar;
                *bar = i;
                q[0] = p[0] + 0x10;
                q[1] = p[1] + 0x10;
                b->flags &= ~1;
                b->flags |= 0x80;
                x = v->width * 0x1b9 / 1024;
                if (IsMarked1(obj)) {
                    b = AddButton(&g_Viewport, "Recv", x, y, CmapMute);
                    b->state = 1;
                } else {
                    b = AddButton(&g_Viewport, "No Recv", x, y, CmapMute);
                    b->state = 0;
                }
                b->image = g_MuteImage;
                b->flags |= 4;
                p = &b->x1;
                q = &b->x2;
                bar = &b->bar;
                *bar = i;
                q[0] = p[0] + 0x10;
                q[1] = p[1] + 0x10;
                b->flags &= ~1;
                b->flags |= 0x80;
            }
        }
    }
    if (g_Multiplayer) {
        b = VonButton(g_ReplayNames[5], 0x210, 0x2bc, (BUTTONFN)Nothing);
        b->leave = Nothing;
        b->flags |= 0x20;
    }
    b = VonButton(g_ReplayNames[3], 0x38, 0x2bc, (BUTTONFN)Nothing);
    b->flags |= 0x20;
    b = VonButton(g_ReplayNames[4], 0xf8, 0x2bc, (BUTTONFN)Nothing);
    b->flags |= 0x20;
    if (g_CmapDone)
        CmapPlayers(v, 2);
    else if (g_CmapSel)
        CmapInfo(v, g_CmapSel, 0x2ac, 200);
    HoverButtons(g_CmapMouseX, g_CmapMouseY);
    DrawButtons(v);
    DrawScrollBars(v);
}

// 0x42c620: the page of the team: the players of the side of the player
// with their numbers and their plans (the team orders), and the buttons
// of the plan of the player or of the selected team mate.
// near: the stack slots and the registers of the loop.
void CmapTeamPage(VIEWPORT *v)
{
    int i;
    CMAPLINE *l;
    OBJECT *obj;
    int x, y, tx;
    int color;
    int bracket;
    int mate;
    int add;
    int n;
    char *key;
    SCROLLBAR *s;
    BUTTON *b;
    char num[16];
    char text[256];

    mate = 0;
    RemoveButtons(0);
    n = 0;
    for (i = 0; i < CMAP_BUTTONS; i++) {
        if (g_Buttons[i].used && g_Buttons[i].group == 3)
            n++;
    }
    add = n == 0;
    if (!g_NumScrollBars) {
        s = NewBar(v, 0x260, 0xd8, 0x268, CmapScroll2, 0x40, 0xe);
        s->pos = g_Scroll2;
        PlaceThumb(s);
    }
    g_NumVonLines = ListPlayers(g_VonLines, v, 0x50, 0xf0, 0x100, 0x1c, g_Scroll2, 0, 1, 1, 0);
    bracket = g_ReportColor2;
    sprintf(text, MenuText("Cmap", "CMAP_HEADING_NAME"));
    DrawViewText(v, 0x50, 0xcc, 0, text, &g_SmallFont, 0x9600, 0);
    sprintf(text, MenuText("Cmap", "CMAP_HEADING_WEAPON"));
    DrawViewText(v, 0x102, 0xcc, 0, text, &g_SmallFont, 0x9600, 0);
    sprintf(text, MenuText("Cmap", "CMAP_HEADING_PLAN"));
    DrawViewText(v, 0x1d0, 0xcc, 0, text, &g_SmallFont, 0x9600, 0);
    for (i = 0, l = g_VonLines; l < g_VonLines + 14; i++, l++) {
        x = l->x1;
        y = l->y1;
        obj = l->obj;
        sprintf(num, "%ld", g_Scroll2 + i + 1);
        if (!obj)
            color = 0x9600;
        else
            color = obj == g_CmapSel ? 0xff00 : 0x9600;
        DrawMenuText(v, x - 4, y + 1, 0, num, &g_SmallFont, 0, 1);
        DrawMenuText(v, x - 5, y, 0, num, &g_SmallFont, color, 1);
        if (i < g_NumVonLines) {
            color = 0x9600;
            if (obj == g_CmapSel) {
                DrawMenuText(v, l->x1, y, 0, "[", &g_SmallFont, bracket, 1);
                DrawMenuText(v, l->x2, y, 0, "]", &g_SmallFont, bracket, 0);
                color = 0xff00;
                mate = 1;
            }
            DrawMenuText(v, x + 1, y + 1, 0, l->text, &g_SmallFont, 0, 0);
            DrawMenuText(v, x, y, 0, l->text, &g_SmallFont, color, 0);
            // The column of the weapon has no text.
            text[0] = 0;
            color = obj == g_CmapSel ? 0xff00 : 0x9600;
            tx = v->width * 0xb2 / 1024 + x;
            DrawMenuText(v, tx + 1, y + 1, 0, text, &g_SmallFont, 0, 0);
            DrawMenuText(v, tx, y, 0, text, &g_SmallFont, color, 0);
            color = obj == g_CmapSel ? 0xff00 : 0x9600;
            if (obj->side == g_PlayerState.player->side) {
                text[0] = 0;
                if (obj->info) {
                    if (obj->flags & 1)
                        sprintf(text, obj->info->text);
                    else {
                        switch (obj->info->order) {
                        case 1:
                            key = "S_HPHF";
                            break;
                        case 2:
                            key = "S_HPCM";
                            break;
                        case 3:
                            key = "S_HP";
                            break;
                        default:
                            key = "S_NONE";
                            break;
                        }
                        strcpy(text, MenuText("TeamOrders", key));
                    }
                }
                if (!text[0])
                    strcpy(text, MenuText("Cmap", "CMAP_PLANNONE"));
            } else
                strcpy(text, "-");
            tx = v->width * 0x180 / 1024 + x;
            DrawMenuText(v, tx + 1, y + 1, 0, text, &g_SmallFont, 0, 0);
            DrawMenuText(v, tx, y, 0, text, &g_SmallFont, color, 0);
        }
    }
    if (g_CmapDone)
        CmapPlayers(v, 2);
    else if (g_CmapSel)
        CmapInfo(v, g_CmapSel, 0x2ac, 200);
    if (g_CmapSel) {
        if (g_CmapSel == g_PlayerState.player) {
            DrawViewText(v, 0x50, 0x280, 0, MenuText("Cmap", "CMAP_SETPLAN"), &g_SmallFont, 0x9600, 0);
            if (add) {
                b = TextButton(&g_Viewport, g_PlanNamesA[0], 0x38, 0x298, CmapSetPlanPart, 0x20);
                b->bar = 0;
                b->group = 3;
                b = TextButton(&g_Viewport, g_PlanNamesA[1], 100, 0x298, CmapSetPlanPart, 0x7c);
                b->bar = 1;
                b->group = 3;
                b = TextButton(&g_Viewport, g_PlanNamesA[2], 0xec, 0x298, CmapSetPlanPart, 0x7c);
                b->bar = 2;
                b->group = 3;
                b = TextButton(&g_Viewport, g_PlanNamesA[3], 0x174, 0x298, CmapSetPlanPart, 0x7c);
                b->bar = 3;
                b->group = 3;
                b = TextButton(&g_Viewport, g_PlanNamesA[4], 0x1fc, 0x298, CmapSetPlanPart, 0x7c);
                b->bar = 4;
                b->group = 3;
                b = TextButton(&g_Viewport, g_PlanNamesB[0], 0x38, 0x2b8, CmapSetPlanPart, 0x20);
                b->bar = 0x10;
                b->group = 3;
                b = TextButton(&g_Viewport, g_PlanNamesB[1], 100, 0x2b8, CmapSetPlanPart, 0x7c);
                b->bar = 0x11;
                b->group = 3;
                b = TextButton(&g_Viewport, g_PlanNamesB[2], 0xec, 0x2b8, CmapSetPlanPart, 0x7c);
                b->bar = 0x12;
                b->group = 3;
                b = TextButton(&g_Viewport, g_PlanNamesB[3], 0x174, 0x2b8, CmapSetPlanPart, 0x7c);
                b->bar = 0x13;
                b->group = 3;
                b = TextButton(&g_Viewport, g_PlanNamesB[4], 0x1fc, 0x2b8, CmapSetPlanPart, 0x7c);
                b->bar = 0x14;
                b->group = 3;
            }
        } else if (mate) {
            DrawViewText(v, 0x50, 0x280, 0, MenuText("Cmap", "CMAP_SETTEAMMATE"), &g_SmallFont, 0x9600, 0);
            if (add) {
                b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_NOORDER"), 0x38, 0x298, CmapSetPlan, 0x118);
                b->bar = 0;
                b->group = 3;
                b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_HPHF"), 0x158, 0x298, CmapSetPlan, 0x118);
                b->bar = 1;
                b->group = 3;
                b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_HPCM"), 0x38, 0x2b8, CmapSetPlan, 0x118);
                b->bar = 2;
                b->group = 3;
                b = TextButton(&g_Viewport, MenuText("Cmap", "CMAP_BTN_HP"), 0x158, 0x2b8, CmapSetPlan, 0x118);
                b->bar = 3;
                b->group = 3;
            }
        }
    }
    DrawButtons(v);
    DrawScrollBars(v);
}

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
// The flags of the second button are set again after its image and its
// slot: retail stores them there (the store of WeapButton is folded).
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
            b->flags = b->flags & ~1 | 0x84;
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
    { "!Map", ResetCmap429d80, CmapMapPage, Nothing, (void (*)(void))CmapMapInput, 0 },
    { "VON", Nothing, CmapVonPage, Nothing, Nothing, 0 },
    { "!Players", Nothing, CmapPlayersPage, Nothing, Nothing, 0 },
    { "!Team", Nothing, CmapTeamPage, Nothing, Nothing, 0 },
    { "!Weapons", GetWaySettings, CmapWeapons, Nothing, Nothing, 4 },
    { "!Mission", CmapSettings, CmapBriefing, Nothing, Nothing, 4 },
    { "", 0, 0, 0, 0, 0 },
};
