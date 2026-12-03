// briefing.cpp -- the briefing page of the command map (the text MBBRIEF
// of the mission), and the switches of the command map: what the map
// shows (buildings, vehicles, waypoints, people, names, grid lines) and
// its zoom.
// Reconstructed for dfsrc from dfbhd.exe (0x42fa10..0x42fef0; the
// boundaries are those of the map, not proven). The name of the file is
// ours.

#include <string.h>
#include "object.h"
#include "cmap.h"
#include "nlib.h"

extern int g_CmapBuildings;                                  // 0x7cfea0
extern int g_CmapVehicles;                                   // 0x7cfea4
extern int g_CmapWaypoints;                                  // 0x7cfea8
extern int g_CmapPeople;                                     // 0x7cfeac
extern int g_CmapNames;                                      // 0x7cfeb0
extern int g_CmapGrid;                                       // 0x7cfeb4
extern int g_CmapSendToAll;                                  // 0x7cfebc
extern int g_CmapZoom;                                       // 0x96c3fc
extern int g_CmapPerm;                                       // 0x96c408
// Fields of g_MapHeader (0x715698, a MAPHEADER of items.cpp: 0x268 bytes).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698
#define g_Unknown715720 (*(int *)((char *)&g_MapHeader + 0x88)) // 0x715720
extern char g_9f1f62[];                                      // 0x9f1f62, the name of the mission
extern int g_9f1fc4;                                         // 0x9f1fc4
extern TEXTRES *g_MissionText;                               // 0xa146e4
extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (main.cpp)
#define g_SmallFont (g_GameFonts[1])                         // 0x95b9bc

// The globals of this file (.bss 0x7d3ae0..0x7e3fa4).
SCROLLBAR g_ScrollBars[16];                                  // 0x7d3ae0 (cmap.h)
char g_SettingsText[0x10000];                                // 0x7d3fa0, the text of the right side (the briefing, the settings of the server)
int g_NumButtons;                                            // 0x7e3fa0 (cmap.h)
extern int g_Scroll4, g_Scroll5;                             // 0x7cfed0, 0x7cfed4

extern "C" {
char *ExpandNames(char *text);                               // 0x42d770
void CmapScroll4(void);                                      // 0x4304c0
void CmapScroll5(void);                                      // 0x4304d0

// 0x42fa10: the briefing page of the command map: the text MBBRIEF of the
// mission (MenuText of the mission's name) and the text at 0x7d3fa0, each
// with a scroll bar.
void CmapBriefing(VIEWPORT *v)
{
    char *text;
    SCROLLBAR *s;
    TEXTENTRY *e;
    char name[16];
    int n;

    text = g_NoText;
    memset(name, 0, sizeof(name));
    strncpy(name, g_9f1f62, 6);
    if (!g_9f1fc4) {
        e = text_Find(g_MissionText, "MBBRIEF", name);
        if (e && e->text)
            text = ExpandNames(e->text);
    }
    RemoveButtons(0);
    if (!g_NumScrollBars) {
        RemoveButtons(2);
        s = NewBar(v, 0x260, 0xd8, 0x2c0, CmapScroll4, 0x14, 0x10);
        s->pos = g_Scroll4;
        PlaceThumb(s);
        s = NewBar(v, 0x3b0, 0xd8, 0x2c0, CmapScroll5, 0x14, 0x10);
        s->pos = g_Scroll5;
        PlaceThumb(s);
    }
    n = DrawWrapped(v, text, &g_SmallFont, 0x40, 0xd8, 0x260, 0x2c0, 0x9600, g_Scroll4, 0);
    g_ScrollBars[0].min = 0;
    g_ScrollBars[0].max = n + 1;
    g_ScrollBars[0].page = 0x12;
    PlaceThumb(&g_ScrollBars[0]);
    n = DrawWrapped(v, g_SettingsText, &g_SmallFont, 0x2c0, 0xd8, 0x3c0, 0x2c0, 0x9600, g_Scroll5, 1);
    g_ScrollBars[1].min = 0;
    g_ScrollBars[1].max = n + 1;
    g_ScrollBars[1].page = 0x12;
    PlaceThumb(&g_ScrollBars[1]);
    DrawButtons(v);
    DrawScrollBars(v);
}

// 0x42fc80: the button of the buildings (state 0: it was pressed).
void CmapBuildings(int up)
{
    if (!up) {
        g_CurButton->state = !g_CurButton->state;
        g_CmapBuildings = g_CurButton->state != 0;
    }
}

// 0x42fcc0
void CmapVehicles(int up)
{
    if (!up) {
        g_CurButton->state = !g_CurButton->state;
        g_CmapVehicles = g_CurButton->state != 0;
    }
}

// 0x42fd00
void CmapWaypoints(int up)
{
    if (!up) {
        g_CurButton->state = !g_CurButton->state;
        g_CmapWaypoints = g_CurButton->state != 0;
    }
}

// 0x42fd40
void CmapPeople(int up)
{
    if (!up) {
        g_CurButton->state = !g_CurButton->state;
        g_CmapPeople = g_CurButton->state != 0;
    }
}

// 0x42fd80
void CmapNames(int up)
{
    if (!up) {
        g_CurButton->state = !g_CurButton->state;
        g_CmapNames = g_CurButton->state != 0;
    }
}

// 0x42fdc0
void CmapGrid(int up)
{
    if (!up) {
        g_CurButton->state = !g_CurButton->state;
        g_CmapGrid = g_CurButton->state != 0;
    }
}

// 0x42fe00: zooms the map out.
void CmapZoomOut(void)
{
    g_CmapZoom = (int)(g_CmapZoom * 0.9);
    if (g_CmapZoom < 0x4000)
        g_CmapZoom = 0x4000;
}

// 0x42fe30: zooms the map in.
void CmapZoomIn(void)
{
    g_CmapZoom = (int)(g_CmapZoom * 1.1);
    if (g_CmapZoom > 235930.0)
        g_CmapZoom = 0x39999;
}

// 0x42fe70
void CmapSendToAll(int up)
{
    if (!up) {
        g_CurButton->state = !g_CurButton->state;
        g_CmapSendToAll = g_CurButton->state != 0;
    }
}

// 0x42feb0
void CmapMakePerm(int up)
{
    if (!(g_Unknown715720 & 0x10) && !up) {
        g_CurButton->state = !g_CurButton->state;
        g_CmapPerm = g_CurButton->state;
    }
}

}
