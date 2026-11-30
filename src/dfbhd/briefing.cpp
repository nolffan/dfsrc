// briefing.cpp -- the briefing page of the command map (the text MBBRIEF
// of the mission), and the switches of the command map: what the map
// shows (buildings, vehicles, waypoints, people, names, grid lines) and
// its zoom.
// Reconstructed for dfsrc from dfbhd.exe (0x42fa10..0x42fef0; the
// boundaries are those of the map, not proven). The name of the file is
// ours. Written so far: 0x42fc80..0x42fef0.

#include "object.h"
#include "cmap.h"

extern int g_CmapBuildings;                                  // 0x7cfea0
extern int g_CmapVehicles;                                   // 0x7cfea4
extern int g_CmapWaypoints;                                  // 0x7cfea8
extern int g_CmapPeople;                                     // 0x7cfeac
extern int g_CmapNames;                                      // 0x7cfeb0
extern int g_CmapGrid;                                       // 0x7cfeb4
extern int g_CmapSendToAll;                                  // 0x7cfebc
extern int g_CmapZoom;                                       // 0x96c3fc
extern int g_CmapPerm;                                       // 0x96c408
extern int g_Unknown715720;                                  // 0x715720

extern "C" {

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
