// scores.cpp -- the screens of the scores: the icons of the score and of
// the map, the names of the missions, the slots and the fields of the
// statistics, the end of the game, the objectives, the emotes and the
// statistics file (Stats%03ld.txt).
// Reconstructed for dfsrc from dfbhd.exe (0x519180..0x51de90). The rows
// 0x51dc70..0x51de90 ("scorescr.cpp" in the map) are probably part of
// this object: 0x519180 and 0x51de40 use the one table of the icons.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "render.h"
#include "render1.h"

extern "C" {
char *GameText(char *section, char *key);                    // 0x4b4dc0 (gameloop.cpp)
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
void DrawTextBox3(VIEWPORT *view, int x, int y, int x2, int y2, char *text, int color); // 0x4b5b70
void Unknown462cb0(char *text, int a, int b);                // 0x462cb0
void Unknown519360(int a, int b, int c);                     // 0x519360
}

// An icon of the score and of the map (0x24 bytes; the last has id -1).
struct SCOREICON {
    int id;                                     // +0x00
    GImage *img;                                // +0x04
    char name[0x1c];                            // +0x08
};

SCOREICON g_ScoreIcons[] = {                                 // 0x64c5f0
    { 1, 0, "plate1.tga" },
    { 2, 0, "roun_icn.tga" },
    { 3, 0, "clip_icn.tga" },
    { 4, 0, "prone.tga" },
    { 5, 0, "crouch.tga" },
    { 6, 0, "stand.tga" },
    { 4091, 0, "blu_flag.tga" },
    { 4093, 0, "red_flag.tga" },
    { 4095, 0, "grn_flag.tga" },
    { 4097, 0, "yel_flag.tga" },
    { 4096, 0, "vlt_flag.tga" },
    { 7, 0, "map_tria.tga" },
    { 8, 0, "map_boxx.tga" },
    { 11, 0, "map_cros.tga" },
    { 12, 0, "map_xxxx.tga" },
    { 18, 0, "map_crt1.tga" },
    { 9, 0, "map_fdot.tga" },
    { 10, 0, "map_fdot.tga" },
    { 13, 0, "map_fdot.tga" },
    { 14, 0, "map_pers.tga" },
    { 15, 0, "map_crc2.tga" },
    { 16, 0, "map_med2.tga" },
    { 17, 0, "map_diam.tga" },
    { 65535, 0, "knif_icn.tga" },
    { -1, 0, "" }
};

char g_StatsName[0x100];                                     // 0xd06300
int g_ShowMarks;                                             // 0xd068ec
int g_unkd068f0;                                             // 0xd068f0
int g_unkd0c0f8;                                             // 0xd0c0f8
int g_StatsMode;                                             // 0xd0c128
GMaterial *g_ScoreMat;                                       // 0xd0c12c
int g_unkd0c234;                                             // 0xd0c234
char g_unkd0c240[0x40];                                      // 0xd0c240
char g_MissionName[0x40];                                    // 0xd0c650
int g_ScrollPos;                                             // 0xd0c690
int g_ScrollMin;                                             // 0xd0c694
int g_ScrollMax;                                             // 0xd0c698
int g_ScoreTabs[16];                                         // 0xd0c6a0
int g_unkd0cea0;                                             // 0xd0cea0
char g_unkd0cea4;                                            // 0xd0cea4
int g_unkd0cec4;                                             // 0xd0cec4
char g_StatsTitle[0x100];                                    // 0xd0d2cc

extern int g_GameType;                                       // 0x9f21a4
extern char g_9f1f62[];                                      // 0x9f1f62, the name of the map
extern int g_9f36b4, g_9f36b8, g_9f36bc, g_9f36c4, g_9f36cc;
extern int g_9f25a4;                                         // 0x9f25a4
extern int g_NumPlayers;                                     // 0x9f73b0
extern int g_IsServer;                                       // 0x9f2188
extern int g_Multiplayer;                                    // 0x9f2190
extern int g_9f3668;                                         // 0x9f3668, a colour
extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0

// 0x519180: frees the icons; the name of the mission of a campaign.
void InitScores(void)
{
    char key[0x20];
    SCOREICON *icon;
    int c, m;

    for (icon = g_ScoreIcons; icon->id != -1; icon++) {
        if (icon->img) {
            GImage_Delete(icon->img);
            icon->img = 0;
        }
    }
    Ghw_DestroyMaterial(g_ScoreMat);
    g_ScoreMat = 0;
    g_ScoreMat = Ghw_CreateMaterial(0, 0x200);
    g_MissionName[0] = 0;
    if (g_GameType == 2) {
        key[0] = g_9f1f62[1];
        key[1] = g_9f1f62[2];
        key[2] = 0;
        c = atoi(key);
        key[0] = g_9f1f62[4];
        key[1] = g_9f1f62[5];
        key[2] = 0;
        m = atoi(key);
        sprintf(key, "STR_VC%02iM%02i", c, m);
        strcpy(g_MissionName, GameText("Mission Names", key));
    }
    g_9f36b4 = 0;
    g_9f36b8 = 0;
    g_9f36bc = 0;
    g_9f36c4 = 0;
    g_9f36cc = 0;
    g_unkd0cea0 = 0;
    g_unkd0cea4 = 0;
    g_ScrollPos = 0;
    g_ScrollMin = 0;
    g_ScrollMax = 0;
    g_ShowMarks = 0;
    g_unkd068f0 = 0;
    g_unkd0c0f8 = 0;
    g_unkd0c240[0] = 0;
    g_StatsTitle[0] = 0;
    g_StatsName[0] = 0;
    g_unkd0cec4 = 0;
    g_unkd0c234 = 0;
}

// 0x519460
void ScoreSlot(int a, int b)
{
    Unknown519360(g_9f25a4, a, b);
}

// 0x51a2b0: the pages of the list of the players.
void InitScoreScroll(void)
{
    __asm nop
    if (g_GameType != 1 && g_GameType != 3 && g_GameType != 7 && g_GameType != 5
        && g_GameType != 6 && g_GameType != 8) {
        g_ScrollPos = 0;
        g_ScrollMin = 0;
        if (g_NumPlayers <= 0x11)
            g_ScrollMax = 0;
        else
            g_ScrollMax = (g_NumPlayers > 0x22) + 1;
    } else {
        g_ScrollPos = 2;
        g_ScrollMin = 0;
        g_ScrollMax = (g_NumPlayers > 0x20) + 3;
    }
}

// 0x51b120: the box of the question to quit.
void DrawQuitBox(VIEWPORT *view)
{
    int color = g_9f3668;

    DrawTextBox3(view, 0x118, 0x154, 0x2e8, 0x1ac, 0, 0xff);
    if (g_IsServer) {
        if (g_Multiplayer)
            DrawTextAt2(&g_GameFonts[3], 0x200, 0x16c, MenuText("Overlays", "STROVER_QUITSERVER"), color, 1);
        else
            DrawTextAt2(&g_GameFonts[3], 0x200, 0x16c, MenuText("Overlays", "STROVER_QUITCLIENT"), color, 1);
    } else
        DrawTextAt2(&g_GameFonts[3], 0x200, 0x16c, MenuText("Overlays", "STROVER5"), color, 1);
}

// 0x51c630
void ShowScoreText(char *text)
{
    if (text && *text)
        Unknown462cb0(text, -1, 0x3a2);
}

// 0x51c660
void SetStatsTitle(char *title, int mode)
{
    strcpy(g_StatsTitle, title);
    g_StatsMode = mode;
}

// 0x51c6a0
void SetStatsName(char *name)
{
    strcpy(g_StatsName, name);
}

// 0x51d360
void ToggleMarks(void)
{
    g_ShowMarks = !g_ShowMarks;
}

// 0x51dc30: scrolls the list; it wraps at its ends.
void ScrollScores(int n)
{
    g_ScrollPos += n;
    if (g_ScrollPos < g_ScrollMin)
        g_ScrollPos = g_ScrollMax;
    else if (g_ScrollPos > g_ScrollMax)
        g_ScrollPos = g_ScrollMin;
}

// 0x51de20: both values come from the one table.
void GetScoreTab(int i, int *a, int *b)
{
    *a = g_ScoreTabs[i];
    *b = g_ScoreTabs[i];
}

// 0x51de40
void FreeScoreIcons(void)
{
    SCOREICON *icon;

    for (icon = g_ScoreIcons; icon->id != -1; icon++) {
        if (icon->img) {
            GImage_Delete(icon->img);
            icon->img = 0;
        }
    }
    Ghw_DestroyMaterial(g_ScoreMat);
    g_ScoreMat = 0;
}
