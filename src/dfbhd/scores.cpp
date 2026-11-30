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
void ShowText(char *text, int a, int b);                // 0x462cb0
int ReadSaveHeader(char *file, void *hdr);                   // 0x43c150 (savegame.cpp)
void SaveGameName(int player, char *dir, int slot, char *file); // 0x4721d0 (mission.cpp)
int GetScore1(void);                                         // 0x425750 (clientovr.cpp)
void Unknown50b390(int x0, int y0, int x1, int y1, int c1, int c2, float f, int a); // 0x50b390 (P9)
int file_SetDiskFirst(int on);                               // 0x563fa0 (nlib.h)
void UpdateScores(void);                                     // 0x51acd0
char *GameText2(char *section, char *key);                   // 0x4b4ea0 (gameloop.cpp)
void DrawTextBox2(VIEWPORT *view, int x, int y, int x2, int y2, char *text); // 0x4b5a50 (gameloop.cpp)
char *AskTitle(void);                                        // 0x462290 (pilot.h)
char *AskAnswer(void);                                       // 0x4622a0 (pilot.h)
int Unknown4f7120(char *text, GAMEFONT *font, int x0, int y0, int x1, int y1, int a, int b, int start); // 0x4f7120
}

extern "C" {
extern char g_NoText[];                                      // 0x71e014
}

// pilot.h (P4; it cannot be included with render.h): a line of a log of
// text, and the logs.
struct LOGLINE {
    char text[0x78];
    int color;                                  // +0x78
    int time;                                   // +0x7c, the frames that it stays
};

struct TEXTLOG {
    LOGLINE lines[40];
    int count;
};

extern "C" {
extern TEXTLOG g_TextLogs[4];                                // 0x873800
extern int g_ReplayLevelOn;                                  // 0x9f2194
extern int g_Frame;                                          // 0x9f374c
extern unsigned int g_Time7c72c8;                            // 0x7c72c8
extern int g_TextColor;                                      // 0x9f3690
extern int g_ViewTop;                                        // 0x9f36e8
}

extern OBJECT *g_Player;                                     // 0x96c290
extern OBJECT *g_PathObjects;                                // 0x71590c
extern int g_NumPathObjects;                                 // 0x70ddd8

// The integer square root, rounded by the FPU (objtype.h's ISqrt).
inline int ScoreSqrt(int n)
{
    __asm {
        fild n
        fsqrt
        fistp n
    }
    return n;
}

// A field (a column) of the statistics (0x14 bytes, at 0xd06708).
struct STATFIELD {
    char *text;                                 // +0x00
    int unknown04;                              // +0x04
    int x;                                      // +0x08
    int unknown0c[2];
};

int g_StatLeft;                                              // 0xd06700
int g_StatRight;                                             // 0xd06704
STATFIELD g_StatFields[20];                                  // 0xd06708
int g_NumStatFields;                                         // 0xd068e8

// The header of a saved game (0x428 bytes).
struct SAVEHEADER {
    char unknown00[0x20];
    char name[0x50 - 0x20];                     // +0x20
    int time;                                   // +0x50, in 1/62 seconds
    char unknown54[0x428 - 0x54];
};

// The counts of the save games (savegame.cpp, 0x9eaaac).
struct SAVECOUNT {
    unsigned char max;                          // +0x00
    unsigned char used;                         // +0x01
    char unknown02[2];
};

extern SAVECOUNT g_SaveCount;                                // 0x9eaaac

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
int g_BriefPage;                                             // 0xd0c234
int g_BriefPages[10];                                        // 0xd0c100, the first line of each page
char g_unkd0c240[0x40];                                      // 0xd0c240
char g_MissionName[0x40];                                    // 0xd0c650
int g_ScrollPos;                                             // 0xd0c690
int g_ScrollMin;                                             // 0xd0c694
int g_ScrollMax;                                             // 0xd0c698
int g_ScoreTabs[16];                                         // 0xd0c6a0
int g_unkd0cea0;                                             // 0xd0cea0
char g_unkd0cea4;                                            // 0xd0cea4
char g_Directive[0x400];                                     // 0xd0cecc
int g_DirectiveTime;                                         // 0xd0c648, the frames that it stays
unsigned char g_WinDirective[8];                             // 0x715753
unsigned char g_LoseDirective[8];                            // 0x71575b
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
    g_BriefPage = 0;
}

// 0x5192f0: the number of the saved games.
int CountSavedGames(void)
{
    int n = 0;
    int i;
    char name[0x20];
    SAVEHEADER hdr;

    for (i = 1; i <= g_SaveCount.max; i++) {
        SaveGameName(g_9f25a4, g_9f1f62, i, name);
        if (ReadSaveHeader(name, &hdr))
            n++;
    }
    return n;
}

// 0x519360: the text of a slot of the saved games: its name and its time.
// Retail does not inline it into ScoreSlot.
#pragma auto_inline(off)
void SlotInfo(int player, int slot, char *out)
{
    char *fmt;
    int h, m;
    int t;
    char name[0x20];
    char text[0x40];
    SAVEHEADER hdr;

    if (!out)
        return;
    *out = 0;
    fmt = MenuText("Overlays", "STROVER_SLOTINFO");
    SaveGameName(player, g_9f1f62, slot, name);
    if (!ReadSaveHeader(name, &hdr))
        return;
    h = hdr.time / 223200;
    t = hdr.time - h * 223200;
    m = t / 3720;
    sprintf(text, "%s", fmt);
    t -= m * 3720;
    sprintf(out, text, slot, hdr.name, h, m, t / 62);
}
#pragma auto_inline(on)

// 0x519460
void ScoreSlot(int a, int b)
{
    SlotInfo(g_9f25a4, a, (char *)b);
}

// 0x519480: the list of the slots of the saved games, to load or to
// save.
void DrawSlots(VIEWPORT *view, int load)
{
    char *left = 0;
    char *title;
    int i;
    char text[0x40];
    char slot[0x40];

    if (load) {
        title = MenuText("Overlays", "STROVER_SLOTTITLE_LOAD");
    } else {
        title = MenuText("Overlays", "STROVER_SLOTTITLE_SAVE");
        left = MenuText("Score", "SCORE_SAVES_LEFT");
    }
    DrawTextBox2(view, 0x80, 0x3c, 0x380, CountSavedGames() * 24 + 0x8c, title);
    if (!MenuText("Overlays", "STROVER_SLOTINFO"))
        return;
    if (left) {
        sprintf(text, left, g_SaveCount.used);
        DrawTextAt(&g_GameFonts[1], 200, 0x50, text, -1, 1);
    }
    for (i = 1; i <= g_SaveCount.max; i++) {
        SlotInfo(g_9f25a4, i, slot);
        DrawTextAt(&g_GameFonts[1], 200, i * 24 + 0x50, slot, g_TextColor, 1);
    }
}

// 0x519940: the bar of the time that is left, and its title.
void DrawTimeBar(VIEWPORT *view, int x, int y)
{
    int y0, x0, t;
    int color;

    t = GetScore1();
    if (!t)
        return;
    color = t <= 0x8c0 ? 0xff00ff00 : 0xffff0000;
    if (100 - t * 100 / 2880 > 0) {
        int x1, y1;

        x0 = x - 100;
        y0 = y;
        x1 = x + 100;
        y1 = y + 10;
        ViewPoint(view, &x0, &y0);
        ViewPoint(view, &x1, &y1);
        Unknown50b390(x0, y0, x1, y1, color, color, 1.0f - t * (1.0f / 2880.0f), 1);
    }
    DrawTextAt2(&g_GameFonts[1], x, y + 15, MenuText("Overlays", "STROVER91"), color, 1);
}

// 0x519a40
void StartScores(void)
{
    file_SetDiskFirst(1);
    g_9f36b4 = 0;
    if (g_IsServer && g_GameType != 2)
        UpdateScores();
}

// 0x519ca0: the titles of the fields of the statistics and their frame,
// at y.
void DrawStatHeader(int y, int color)
{
    char *title = MenuText("Overlays", "STROVER36");
    int i;
    int c;

    {
        int px, py;

        py = y;
        px = g_StatLeft;
        ViewPoint(&g_Viewport, &px, &py);
        DrawFontText(&g_GameFonts[1], px, py + g_ViewTop, title, color, 1);
    }
    for (i = 0; i < g_NumStatFields; i++) {
        char *text;
        int fx, fy;

        text = g_StatFields[i].text;
        fy = y;
        fx = g_StatFields[i].x;
        ViewPoint(&g_Viewport, &fx, &fy);
        DrawFontText2(&g_GameFonts[1], fx, fy + g_ViewTop, text, color, 1);
    }
    c = ((unsigned)color >> 1) & 0x7f7f7f | 0xff000000;
    DrawViewLineB(&g_Viewport, g_StatLeft, y - 3, 0, g_StatRight, y - 3, 0, c);
    DrawViewLineB(&g_Viewport, g_StatLeft, y - 3, 0, g_StatLeft, y + 0x26, 0, c);
    DrawViewLineB(&g_Viewport, g_StatRight, y - 3, 0, g_StatRight, y + 0x26, 0, c);
    DrawViewLineB(&g_Viewport, g_StatLeft, y + 0x26, 0, g_StatRight, y + 0x26, 0, c);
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

// 0x51b020: the name of a kind of game.
char *GameTypeName(int type)
{
    switch (type) {
    case 2:
        return MenuText("Overlays", "STROVER28");
    case 0:
    case 9:
        return MenuText("Overlays", "STROVER29");
    case 1:
        return MenuText("Overlays", "STROVER64");
    case 4:
        return MenuText("Overlays", "STROVER30");
    case 3:
        return MenuText("Overlays", "STROVER48");
    case 7:
        return MenuText("Overlays", "STROVER31");
    case 5:
        return MenuText("Overlays", "STROVER56");
    case 6:
        return MenuText("Overlays", "STROVER57");
    case 8:
        return MenuText("Overlays", "STROVER58");
    default:
        return g_NoText;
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

// 0x51b1b0: the box of a question and the answer that is typed, with a
// blinking cursor.
void DrawAskBox(VIEWPORT *view, int x, int y)
{
    int color = g_TextColor;
    char *text;
    int n;

    DrawTextBox3(view, x, y, 0x400 - x, y + 0x40, AskTitle(), 0xff);
    text = AskAnswer();
    n = strlen(text);
    if (g_Time7c72c8 & 0x30) {
        text[n] = '_';
        text[n + 1] = 0;
    }
    DrawTextAt(&g_GameFonts[1], x + 0x20, y + 0x18, text, color, 0x101);
    text[n] = 0;
}

// 0x51b240: the pages of the briefing: 0 to the first, 1 and -1 to the
// next and the previous.
void BriefingPage(int d)
{
    if (!d) {
        memset(g_BriefPages, 0, sizeof(g_BriefPages));
        g_BriefPage = 0;
        return;
    }
    if (g_IsServer) {
        if (d > 0)
            g_BriefPage = (g_BriefPage + d) % 4;
        else if (d < 0)
            g_BriefPage = (g_BriefPage + d + 4) % 4;
    } else if (d == 1) {
        if (g_BriefPage <= 8 && g_BriefPages[g_BriefPage + 1])
            g_BriefPage++;
    } else if (d == -1) {
        if (g_BriefPage)
            g_BriefPage--;
    }
}

// 0x51b2f0: the page of the briefing.
void DrawBriefing(void)
{
    int x0, y0, x1, y1;
    int start = g_BriefPages[g_BriefPage];
    char *text;
    int n;

    x0 = 200;
    y0 = 40;
    x1 = 0x338;
    y1 = 0x2d8;
    DrawTextBox3(&g_Viewport, 200, 40, 0x338, 0x2d8, 0, 0xff);
    x0 += 35;
    y0 += 35;
    x1 -= 35;
    y1 -= 35;
    ViewPoint(&g_Viewport, &x0, &y0);
    ViewPoint(&g_Viewport, &x1, &y1);
    text = GameText("info", "briefing2");
    if (!*text)
        text = GameText("info", "briefing");
    n = Unknown4f7120(text, &g_GameFonts[1], x0, y0, x1, y1, 0, -1, start);
    if (n)
        g_BriefPages[g_BriefPage + 1] = n;
}

// 0x51c580: the last four lines of the log of the text (or of the log
// of the replay).
// near: the order of the first loads, and the registers of the arguments.
void DrawTextLog(VIEWPORT *view, int x, int unused, int y)
{
    int i;
    int ty = y + 8;

    if (!g_ReplayLevelOn) {
        for (i = 0; i < 4; i++) {
            if (g_TextLogs[0].lines[3 - i].text[0])
                DrawViewTextFlags(view, x, ty, 0, g_TextLogs[0].lines[3 - i].text, &g_GameFonts[1], g_TextLogs[0].lines[3 - i].color, 0, 0x100);
            ty += 0x18;
        }
    } else {
        for (i = 3; i >= 0; i--) {
            if (g_TextLogs[1].lines[i].text[0])
                DrawViewTextFlags(view, x, ty, 0, g_TextLogs[1].lines[i].text, &g_GameFonts[1], g_TextLogs[1].lines[i].color, 0, 0x100);
            ty += 0x18;
        }
    }
}

// 0x51c630
void ShowScoreText(char *text)
{
    if (text && *text)
        ShowText(text, -1, 0x3a2);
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

// 0x51c6d0: the message of a new objective (to win, or to lose) i.
void ShowObjective(int i, int win, int show)
{
    char *text;
    char key[0x40];

    if (!show)
        return;
    if (win) {
        sprintf(key, "STRWINDIRECTIVE%03i", g_WinDirective[i]);
        text = GameText2("WinConditions", key);
        if (strlen(text) <= 1)
            text = 0;
    } else {
        sprintf(key, "STRLOSEDIRECTIVE%03i", g_LoseDirective[i]);
        text = GameText2("LoseConditions", key);
        if (strlen(text) <= 1)
            text = 0;
    }
    ShowText(MenuText("Misc", "STRMISC_NEWOBJECTIVE"), -1, 0x3a2);
    if (text)
        ShowText(text, -1, 0x3a2);
}

// 0x51c7b0: the box of the directives of the mission.
void DrawDirectives(VIEWPORT *view)
{
    int w;

    if (g_Frame - g_unkd0cec4 > g_DirectiveTime + 0x174) {
        g_unkd0cec4 = 0;
        g_DirectiveTime = 0;
        return;
    }
    if (g_GameType == 2 && g_Directive[0]) {
        w = ((TextWidth(g_Directive, &g_GameFonts[2]) << 10) / ((int *)&g_Viewport)[0]) / 2 + 0x40;
        DrawTextBox3(view, 0x200 - w, 0x30, w + 0x200, 0x84, MenuText("Overlays", "STROVER_WNDTITLE_DIRECTIVES"), 0xff);
        DrawViewText(view, 0x240 - w, 0x50, 0, g_Directive, &g_GameFonts[2], -1, 0);
        g_DirectiveTime = strlen(g_Directive) * 4;
    }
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

// 0x51dc70: how near the player is to the middle of a zone (kind 6006)
// of the game types 3 and 4, in percent.
// Retail bug: the text shows the percent of the last zone that the player
// is in, not the largest (docs/RETAIL_BUGS.md).
void DrawZoneMeter(VIEWPORT *view, int x, int y)
{
    int dx, best, i, dy, pct, color;
    OBJECT *o;
    char text[0x40];

    color = g_TextColor;
    if (g_GameType != 4 && g_GameType != 3)
        return;
    if (g_Player->flags & 4)
        return;
    best = -1;
    for (i = 0; i < g_NumPathObjects; i++) {
        o = &g_PathObjects[i];
        if (o->def && o->radius && o->def->kind == 0x1776 && !o->side) {
            dx = abs(o->pos.x - g_Player->pos.x);
            dy = abs(o->pos.y - g_Player->pos.y);
            if (dx <= o->radius && dy <= o->radius) {
                int d = ScoreSqrt(FixedMul(dx, dx) + FixedMul(dy, dy)) << 8;

                if (d <= g_PathObjects[i].radius) {
                    pct = (g_PathObjects[i].radius - d) * 100 / g_PathObjects[i].radius;
                    if (pct > best)
                        best = pct;
                }
            }
        }
    }
    if (best == -1)
        return;
    DrawTextBox3(&g_Viewport, x, y, x + 0x12c, y + 0x50, 0, 0xff);
    sprintf(text, "%s %i%%", MenuText("Overlays", "STROVER53"), pct);
    DrawViewText(view, x + 0x96, y + 0x1e, 0, text, &g_GameFonts[1], color, 2);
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
