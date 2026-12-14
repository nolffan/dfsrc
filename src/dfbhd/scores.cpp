// scores.cpp -- the screens of the scores: the icons of the score and of
// the map, the names of the missions, the slots and the fields of the
// statistics, the end of the game, the objectives, the emotes and the
// statistics file (Stats%03ld.txt).
// Reconstructed for dfsrc from dfbhd.exe (0x519180..0x51de90). The rows
// 0x51dc70..0x51de90 ("scorescr.cpp" in the map) are probably part of
// this object: 0x519180 and 0x51de40 use the one table of the icons.

#include "dfint.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "render.h"
#include "render1.h"
#include "player.h"
#include "stats.h"

extern "C" {
char *GameText(char *section, char *key);                    // 0x4b4dc0 (gameloop.cpp)
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
char *MenuTextDefault(char *section, char *key, char *def);  // 0x4b4e10 (gameloop.cpp)
void DrawTextBox3(VIEWPORT *view, int x, int y, int x2, int y2, char *text, int color); // 0x4b5b70
void ShowText(char *text, int a, int b);                // 0x462cb0
int Unknown43c150(char *file, void *hdr);                   // 0x43c150 (savegame.cpp)
void SaveFileName(int player, char *dir, int slot, char *file); // 0x4721d0 (mission.cpp)
int GetScore1(void);                                         // 0x425750 (clientovr.cpp)
void DrawProgressBar(int x0, int y0, int x1, int y1, int c1, int c2, float f, int a); // 0x50b390 (P9)
int file_SetDiskFirst(int on);                               // 0x563fa0 (nlib.h)
int file_Exists(char *name);                                 // 0x564040 (nlib.h)
void DrawEndGame(void);                                     // 0x51acd0
char *GameText2(char *section, char *key);                   // 0x4b4ea0 (gameloop.cpp)
void DrawTextBox2(VIEWPORT *view, int x, int y, int x2, int y2, char *text); // 0x4b5a50 (gameloop.cpp)
int MissionRating(void);                                     // 0x416eb0
char *AskTitle(void);                                        // 0x462290 (pilot.h)
char *AskAnswer(void);                                       // 0x4622a0 (pilot.h)
int Unknown4f7120(char *text, GAMEFONT *font, int x0, int y0, int x1, int y1, int a, int b, int start); // 0x4f7120
void GetTrigValues4458f0(int *a, int *b);                    // 0x4458f0 (trigger.h)
void GetTrigValues445910(int *a, int *b);                    // 0x445910 (trigger.h)
}
extern int g_Unknown9f36d0;                                  // 0x9f36d0 (pilot.h), the alpha of the boxes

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
}
extern int g_Frame;                                          // 0x9f374c
// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_Time7c72c8 (*(unsigned int *)((char *)&g_Clock + 0x10)) // 0x7c72c8
extern int g_TextColor;                                      // 0x9f3690
extern int g_ViewTop;                                        // 0x9f36e8
extern int g_9f2194;                                         // 0x9f2194 (pilot.h: C++ linkage)

extern OBJECT *g_PathObjects;                                // 0x71590c
extern int g_NumPathObjects;                                 // 0x70ddd8

// The integer square root, rounded by the FPU (objtype.h's ISqrt).
inline int ScoreSqrt(int n)
{
#ifdef DFSRC_NOASM
    n = dfsrc_isqrt(n);
#else
    __asm {
        fild n
        fsqrt
        fistp n
    }
#endif
    return n;
}

// A field (a column) of the statistics (0x14 bytes, at 0xd06708).
struct STATFIELD {
    char *text;                                 // +0x00
    int left;                                   // +0x04
    int x;                                      // +0x08, the middle
    int width;                                  // +0x0c
    int field;                                  // +0x10, the index in g_ScoreFields
};

// A field of the score (score.cpp, 8 bytes).
struct SCOREFIELD {
    int id;
    char kind;
};

// A line of the list of the players of the score (0xa4 bytes, at 0x9f73b8).
struct SCOREPLAYER {
    char name[0x40];
    int values[25];                             // +0x40, by the id of the field
};


// The columns of the statistics (0xd06700): one structure, as a store to
// a field makes the code read the count again (SetStatFields 0x519a70).
struct STATCOLUMNS {
    int left;                                   // 0xd06700
    int right;                                  // 0xd06704
    STATFIELD fields[24];                       // 0xd06708
    int count;                                  // 0xd068e8
};

STATCOLUMNS g_StatColumns;                                   // 0xd06700
#define g_StatLeft g_StatColumns.left
#define g_StatRight g_StatColumns.right
#define g_StatFields g_StatColumns.fields
#define g_NumStatFields g_StatColumns.count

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

// g_SaveCount is a field of g_Stats (0x9eaa30 + 0x7c, srvgame.cpp). The
// full GAMESTATS here changes DrawTeamLine 0x51a010, which reacts to the
// declarations of the translation unit (an open item in docs/DFBHD.md):
// thus only the start of GAMESTATS (srvgame.cpp has all of it).
struct GAMESTATS {
    char unknown00[0x7c];
    SAVECOUNT savecount;                        // +0x7c
};
extern GAMESTATS g_Stats;                                    // 0x9eaa30 (srvgame.cpp)
#define g_SaveCount (g_Stats.savecount)                      // 0x9eaaac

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
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698 (items.cpp)
#define g_WinDirective ((unsigned char *)&g_MapHeader + 0xbb)  // 0x715753, a field of g_MapHeader
#define g_LoseDirective ((unsigned char *)&g_MapHeader + 0xc3) // 0x71575b
int g_unkd0cec4;                                             // 0xd0cec4
char g_StatsTitle[0x100];                                    // 0xd0d2cc

extern int g_GameType;                                       // 0x9f21a4
extern char g_9f1f62[];                                      // 0x9f1f62, the name of the map
extern int g_ShowHelp, g_ShowLegend, g_ShowMap, g_Unknown9f36c4, g_Unknown9f36cc;
extern int g_9f25a4;                                         // 0x9f25a4
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_IsHost;                                         // 0x9f2190
// The colours of the texts (blk_colors.h). The file includes the header
// after DrawEndGame: with the macros of the header here, VC6 swaps two
// registers in DrawEndGame.
extern int g_TextColors[10];                                 // 0x9f3660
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
    g_ShowHelp = 0;
    g_ShowLegend = 0;
    g_ShowMap = 0;
    g_Unknown9f36c4 = 0;
    g_Unknown9f36cc = 0;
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
        SaveFileName(g_9f25a4, g_9f1f62, i, name);
        if (Unknown43c150(name, &hdr))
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
    SaveFileName(player, g_9f1f62, slot, name);
    if (!Unknown43c150(name, &hdr))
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
void ScoreSlot(int a, DFINT b)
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

// The counts of g_Stats that DrawMissionScore reads (srvgame.cpp's
// GAMESTATS, by offset: see above).
#define STATCOUNT(off) (*(int *)((char *)&g_Stats + (off)))

// 0x519600: the score of the end of a mission: the bonus of the
// objectives, the units of the enemy, of the team and of the friends, and
// the bonus of the saves. Retail bug: the last value of each line is
// written into text but not drawn.
void DrawMissionScore(VIEWPORT *view)
{
    extern int g_9f3710;
    char text[128];
    int top, y, bottom;
    int a, b, c;
    int pts;

    top = 0x118;
    y = top;
    bottom = 0x2f8;
    if (g_9f3710 && g_GameStats.winner == 1) {
        top = 0x8c;
        y = top;
        bottom = 0x26c;
    }
    y += 0x30;
    DrawTextBox2(view, 0x80, top, 0x380, bottom - 0x8c, MenuText("Score", "SCORE_TITLE"));
    a = STATCOUNT(0x48);
    b = STATCOUNT(0x04);
    pts = STATCOUNT(0x4c);
    DrawTextAt(&g_GameFonts[2], 200, y, MenuText("Epilog", "STREPILOG_OBJECTIVEBONUS"), -1, 1);
    sprintf(text, "%d/%d", a, b);
    DrawTextAt3(&g_GameFonts[2], 0x26c, y, text, -1, 1);
    sprintf(text, "%d", pts);
    y += 0x30;
    a = STATCOUNT(0x20) + STATCOUNT(0x50) + STATCOUNT(0x28) + STATCOUNT(0x58) + STATCOUNT(0x30) + STATCOUNT(0x60);
    *(int *)&view = STATCOUNT(0x08);
    if (a < 0)
        a = 0;
    else if (a > *(int *)&view)
        a = *(int *)&view;
    c = STATCOUNT(0x54) + STATCOUNT(0x5c) + STATCOUNT(0x64);
    DrawTextAt(&g_GameFonts[2], 200, y, MenuText("Epilog", "STREPILOG_ENEMYUNITS"), -1, 1);
    sprintf(text, "%d/%d", a, *(int *)&view);
    DrawTextAt3(&g_GameFonts[2], 0x26c, y, text, -1, 1);
    sprintf(text, "%d", c);
    a = STATCOUNT(0x38) + STATCOUNT(0x68);
    y += 0x30;
    c = STATCOUNT(0x3c) + STATCOUNT(0x6c);
    DrawTextAt(&g_GameFonts[2], 200, y, MenuText("Epilog", "STREPILOG_TEAMUNITS"), -1, 1);
    sprintf(text, "%d", a);
    DrawTextAt3(&g_GameFonts[2], 0x26c, y, text, -1, 1);
    sprintf(text, "%d", c);
    y += 0x30;
    a = STATCOUNT(0x40) + STATCOUNT(0x70);
    c = STATCOUNT(0x44) + STATCOUNT(0x74);
    DrawTextAt(&g_GameFonts[2], 200, y, MenuText("Epilog", "STREPILOG_FRIENDLYUNITS"), -1, 1);
    sprintf(text, "%d", a);
    DrawTextAt3(&g_GameFonts[2], 0x26c, y, text, -1, 1);
    sprintf(text, "%d", c);
    y += 0x30;
    a = g_SaveCount.used;
    c = MissionRating();
    DrawTextAt(&g_GameFonts[2], 200, y, MenuText("Epilog", "STREPILOG_SAVEGAME_BONUS"), -1, 1);
    sprintf(text, "%d", a);
    DrawTextAt3(&g_GameFonts[2], 0x26c, y, text, -1, 1);
    sprintf(text, "%d", c);
}

// DrawGameOverlays (0x51cc20) calls it.
#pragma auto_inline(off)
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
        DrawProgressBar(x0, y0, x1, y1, color, color, 1.0f - t * (1.0f / 2880.0f), 1);
    }
    DrawTextAt2(&g_GameFonts[1], x, y + 15, MenuText("Overlays", "STROVER91"), color, 1);
}
#pragma auto_inline(on)

// 0x519a40
void StartScores(void)
{
    file_SetDiskFirst(1);
    g_ShowHelp = 0;
    if (g_Multiplayer && g_GameType != 2)
        DrawEndGame();
}

// The columns, the players and the values of the teams of g_GameStats
// (stats.h), as this file sees them: a player starts at its name.
#define g_ScoreFields ((SCOREFIELD *)g_GameStats.cols)       // 0x9f72f0
#define g_ScorePlayers ((SCOREPLAYER *)g_GameStats.players[0].name) // 0x9f73b8
#define g_TeamValues (g_GameStats.teams)                     // 0x9f9cb8, by the id of the field

// 0x519a70: the columns of the statistics between left and right: the
// names of the players, then one column for each field of the score.
// near: registers (retail keeps the index of the first loop in edi and
// keeps ebx to the end; 5 bytes).
void SetStatFields(int left, int right)
{
    SCOREFIELD f;
    int width;
    int x;
    int rest;
    char key[0x100];
    char *text;
    int w;
    char def[0x100];
    int total;
    int namew;
    int i;
    width = right - left;

    g_StatLeft = left;
    g_NumStatFields = 0;
    namew = 100;
    i = 0;
    while (i < g_GameStats.numplayers) {
        int tw = TextWidth(g_ScorePlayers[i].name, &g_GameFonts[1]);
        w = (tw << 10) / ((int *)&g_Viewport)[0];
        if (w > namew)
            namew = w;
        ++i;
    }
    namew += 10;
    total = 0;
    for (i = 0; i < g_GameStats.numcols; i++) {
        f = g_ScoreFields[i];
        if (!g_unkd068f0 && !g_ShowMarks) {
            if (!f.kind)
                continue;
            sprintf(key, "STROVER_STATFIELD%02ld", f.id);
            sprintf(def, "!STROVER_STATFIELD%02ld", f.id);
        } else {
            sprintf(key, "STROVER_STATFIELDSMALL%02ld", f.id);
            sprintf(def, "!STROVER_STATFIELDSMALL%02ld", f.id);
        }
        text = MenuTextDefault("Overlays", key, def);
        w = (TextWidth(text, &g_GameFonts[1]) << 10) / ((int *)&g_Viewport)[0];
        if (w < 40)
            w = 40;
        g_StatFields[g_NumStatFields].text = text;
        w += 10;
        g_StatFields[g_NumStatFields].width = w;
        g_StatFields[g_NumStatFields].field = i;
        g_NumStatFields++;
        total += w;
    }
    rest = width - total - namew;
    if (rest > 0) {
        g_StatLeft += rest >> 2;
        rest = (rest >> 1) / (g_NumStatFields + 1);
        for (i = 0; i < g_NumStatFields; i++)
            g_StatFields[i].width += rest;
        namew += rest;
    }
    x = g_StatLeft + namew;
    for (i = 0; i < g_NumStatFields; i++) {
        g_StatFields[i].left = x;
        g_StatFields[i].x = x + g_StatFields[i].width / 2;
        x += g_StatFields[i].width;
    }
    g_StatRight = x;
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

// 0x519e00: the line of the statistics of a player at y: the name and
// the value of each field.
void DrawStatLine(int player, int y, int color)
{
    char text[0x400];
    int i;

    sprintf(text, "%s", g_ScorePlayers[player].name);
    {
        int px, py;

        py = y;
        px = g_StatLeft;
        ViewPoint(&g_Viewport, &px, &py);
        DrawFontText(&g_GameFonts[1], px, py + g_ViewTop, text, color, 0x101);
    }
    for (i = 0; i < g_NumStatFields; i++) {
        int fx, fy;
        int field = g_StatFields[i].field;

        switch (g_ScoreFields[field].id) {
        case 19:
            sprintf(text, "%i", g_ScorePlayers[player].values[field]);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
        case 30:
            if (g_ScorePlayers[player].values[field] != -1)
                sprintf(text, "%i", g_ScorePlayers[player].values[field]);
            else
                strcpy(text, "-");
            break;
        case 5:
            sprintf(text, "%2i:%02i", g_ScorePlayers[player].values[field] / 60,
                    g_ScorePlayers[player].values[field] % 60);
            break;
        default:
            strcpy(text, "??");
            break;
        }
        fy = y;
        fx = g_StatFields[i].x;
        ViewPoint(&g_Viewport, &fx, &fy);
        DrawFontText2(&g_GameFonts[1], fx, fy + g_ViewTop, text, color, 1);
    }
}

// 0x51a010: the line of the statistics of a team at y: its name, the
// value of each field and a line above and below.
void DrawTeamLine(int team, int y, int color)
{
    char text[0x400];
    int i;

    {
        char *name;
        int px, py;

        switch (team) {
        case 0:
            name = MenuText("client", "strcli19");
            break;
        case 1:
            name = MenuText("client", "strcli05");
            break;
        case 2:
            name = MenuText("client", "strcli06");
            break;
        case 3:
            name = MenuText("client", "strcli17");
            break;
        case 4:
            name = MenuText("client", "strcli18");
            break;
        default:
            name = MenuText("client", "strcli01");
            break;
        }
        py = y;
        px = g_StatLeft;
        ViewPoint(&g_Viewport, &px, &py);
        DrawFontText(&g_GameFonts[1], px, py + g_ViewTop, name, color, 1);
    }
    for (i = 0; i < g_NumStatFields; i++) {
        int fx, fy;
        int field = g_StatFields[i].field;

        switch (g_ScoreFields[field].id) {
        case 19:
            sprintf(text, "%i", g_TeamValues[team][field]);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
        case 30:
            if (g_TeamValues[team][field] != -1)
                sprintf(text, "%i", g_TeamValues[team][field]);
            else
                strcpy(text, "-");
            break;
        case 5:
            sprintf(text, "%2i:%02i", g_TeamValues[team][field] / 60,
                    g_TeamValues[team][field] % 60);
            break;
        default:
            strcpy(text, "??");
            break;
        }
        fy = y;
        fx = g_StatFields[i].x;
        ViewPoint(&g_Viewport, &fx, &fy);
        DrawFontText2(&g_GameFonts[1], fx, fy + g_ViewTop, text, color, 1);
    }
    DrawViewLineB(&g_Viewport, g_StatLeft, y - 4, 0, g_StatRight, y - 4, 0, color);
    DrawViewLineB(&g_Viewport, g_StatLeft, y + 0x14, 0, g_StatRight, y + 0x14, 0, color);
}

// 0x51a2b0: the pages of the list of the players.
void InitScoreScroll(void)
{
#ifdef DFSRC_NOASM
    ;
#else
    __asm nop
#endif
    if (g_GameType != 1 && g_GameType != 3 && g_GameType != 7 && g_GameType != 5
        && g_GameType != 6 && g_GameType != 8) {
        g_ScrollPos = 0;
        g_ScrollMin = 0;
        if (g_GameStats.numplayers <= 0x11)
            g_ScrollMax = 0;
        else
            g_ScrollMax = (g_GameStats.numplayers > 0x22) + 1;
    } else {
        g_ScrollPos = 2;
        g_ScrollMin = 0;
        g_ScrollMax = (g_GameStats.numplayers > 0x20) + 3;
    }
}

extern int g_ViewBottom;                                     // 0x9f36ec

// 0x51a330: the end of the game: its title in a box and, in the games of
// teams, the score of each team. near: retail keeps a call of MenuText
// in each branch of the winner, and the code of the winner is at the end
// of the function (each branch jumps back); VC6 shares one call and keeps
// the code in its place. Tried: `goto` to a block after the return with a
// call and a `goto` back in each branch (VC6 gives the same code as the
// if/else chain). The same class as EndCondText.
void DrawGameOver(void)
{
    char text[0x200];
    int color = g_TextColor;
    int teams;
    char *title;
    char *name;

    SetStatFields(0x28, 0x3d8);
    if (g_GameType != 1 && g_GameType != 3 && g_GameType != 7
        && g_GameType != 5 && g_GameType != 6 && g_GameType != 8) {
        teams = 0;
        title = MenuTextDefault("Overlays", "STROVER_MISSIONOVER", "!Mission Over");
    } else {
        teams = 1;
        if (g_GameStats.winner == 1)
            title = MenuText("Overlays", "STROVER32");
        else if (g_GameStats.winner == 2)
            title = MenuText("Overlays", "STROVER33");
        else if (g_GameStats.winner == 3)
            title = MenuText("Overlays", "STROVER61");
        else if (g_GameStats.winner == 4)
            title = MenuText("Overlays", "STROVER62");
        else
            title = MenuText("Overlays", "STROVER34");
    }
    DrawTextBox3(&g_Viewport, 8, g_ViewTop + 8, 0x3f7, g_ViewBottom - 8, title, 0xff);
    DrawTextAt2(&g_GameFonts[3], 0x200, 300, title, color, 1);
    if (teams) {
        name = MenuTextDefault("Overlays", "STROVER_BLUETEAM", "!Blue Team");
        sprintf(text, "%s : %ld", name, g_GameStats.bluescore);
        DrawTextAt2(&g_GameFonts[3], 0x200, 0x19c, text, color, 1);
        name = MenuTextDefault("Overlays", "STROVER_REDTEAM", "!Red Team");
        sprintf(text, "%s : %ld", name, g_GameStats.redscore);
        DrawTextAt2(&g_GameFonts[3], 0x200, 0x1bc, text, color, 1);
    }
}

// The end of the game that the server sends (client.h).
struct GAMEOVER {
    int unknown00;                              // 0x71f1a8
    unsigned long time;                         // 0x71f1ac, GetTickCount when it came
    int winner;                                 // 0x71f1b0
    int unknown0c;                              // 0x71f1b4
    int unknown10;                              // 0x71f1b8
    int side;                                   // 0x71f1bc
    int unknown18;                              // 0x71f1c0
    char name1[0x10];                           // 0x71f1c4
    char name2[0x10];                           // 0x71f1d4
    int unknown3c;                              // 0x71f1e4
    int stats1[17];                             // 0x71f1e8
    int unknown84;                              // 0x71f22c
    int stats2[12];                             // 0x71f230
    char unknownb8[0xd8 - 0xb8];
    int unknownd8;                              // 0x71f280
};

extern GAMEOVER g_GameOver;                                  // 0x71f1a8 (client.h)
#define g_ClockTime (*(unsigned int *)((char *)&g_Clock + 0x18)) // 0x7c72d0

extern "C" {
char *MenuText2Default(char *section, char *key, char *def); // 0x4b4ef0 (gameloop.cpp)
void DrawTeamScores(void);                                   // 0x51a530
}

// The title of the top players of a team.
inline char *TeamTopText(int team)
{
    switch (team) {
    case 0:
        return MenuText("Overlays", "TOPNEUTRAL");
    case 1:
        return MenuText("Overlays", "TOPBLUE");
    case 2:
        return MenuText("Overlays", "TOPRED");
    case 3:
        return MenuText("Overlays", "TOPYELLOW");
    case 4:
        return MenuText("Overlays", "TOPVIOLET");
    default:
        return MenuText("Overlays", "TOPPLAYERS");
    }
}

// A text in the middle of the view at y (in the units of the view). It is
// not used: DrawTeamScores has the blocks in place. Keep it: DrawEndGame is
// identical only with this declaration before it.
inline void ScoreText(int x, int y, char *text, int color)
{
    ViewPoint(&g_Viewport, &x, &y);
    DrawFontText2(&g_GameFonts[1], x, g_ViewTop + y, text, color, 1);
}

// near (wave 6): the registers of first, last, y and color, and the order
// of the blocks in the page loop.
// - Retail has first in ebx, last in edi and y in esi from the set-up to
//   the page loop. It stores first and last in their slots after each
//   assignment and loads them again at the top of the loop. It keeps
//   color in its slot only, and npages in eax from the set-up to the
//   first test of the loop. Ours gives ebx to color and keeps last and
//   npages in memory.
// - The cause is the use count: with one use of color less in the page
//   loop (a test, not a correct source), VC6 gives the registers to first,
//   last and y, as retail (but last in esi and y in edi). The source form
//   that gives retail's counts is not found.
// - Retail puts the `else` arm of `first == last && !first` (with the
//   text block that follows it) and the cases 1.. of the two team
//   switches after the tests of all pages. Ours has them in the source
//   order. A switch written in place and one text call after the chain
//   do not give this order.
// - Retail's first text block has py above px; the three blocks that
//   follow have px above py; ours is the reverse. The order of the
//   declarations does not change this.
// Done in wave 6: `last = numplayers - 1` is written again for page 3,
// the page 4 test compares with last, and the text blocks are written in
// place (retail adds g_ViewTop and py in two orders).
// 0x51a530: the end of a game of teams: the box with the title of the
// winner, the top players of each team (by the page g_ScrollPos: 0 the
// team of the player, 1 the other team, 2 both teams with the line of
// the team, 3 and 4 the players 1..25 and 26..50 of all teams) and the
// keys of the pages.
void DrawTeamScores(void)
{
    int npages;
    int n;
    int lineh;
    int team;
    int c;
    int last;
    int count;
    int maxlines;
    int first;
    int page;
    char *title;
    int y;
    int i;
    char text[0x80];
    int color = g_TextColor;

    SetStatFields(0x28, 0x3d8);
    if (g_GameStats.winner == 1)
        title = MenuText("Overlays", "STROVER32");
    else if (g_GameStats.winner == 2)
        title = MenuText("Overlays", "STROVER33");
    else if (g_GameStats.winner == 3)
        title = MenuText("Overlays", "STROVER61");
    else if (g_GameStats.winner == 4)
        title = MenuText("Overlays", "STROVER62");
    else
        title = MenuText("Overlays", "STROVER34");
    MenuTextDefault("Overlays", "STROVER_ENDGAME", "!End Game");
    DrawTextBox3(&g_Viewport, 8, g_ViewTop + 8, 0x3f7, g_ViewBottom, title, 0xff);
    npages = 1;
    first = 0;
    last = g_GameStats.numplayers - 1;
    y = 0x28;
    if (g_ScrollPos == 3) {
        first = 0;
        last = g_GameStats.numplayers - 1;
        if (last > 0x18)
            last = 0x18;
    } else if (g_ScrollPos == 4) {
        first = 0x19;
        last = 0x31;
        if (g_GameStats.numplayers - 1 < last)
            last = g_GameStats.numplayers - 1;
    } else if (g_ScrollPos == 2)
        npages = 2;
    count = g_GameStats.numplayers;
    maxlines = 0x20;
    if (g_ScrollPos == 2)
        maxlines = 10;
    else if (g_ScrollPos == 3)
        maxlines = 0x19;
    else if (g_ScrollPos == 4)
        maxlines = 0x19;
    else
        count = 0x20;
    for (page = 0; page < npages; page++) {
        n = 0;
        if (g_ScrollPos == 3) {
            team = 0;
            lineh = 0x13;
            if (first == last && !first)
                sprintf(text, MenuTextDefault("Overlays", "TOPPLAYERS", "!Top Players"));
            else
                sprintf(text, MenuTextDefault("Overlays", "TOPPLAYERS_XXXTOXXX", "!Top Players (%ld-%ld)"), first + 1, last + 1);
            {
                int py, px;

                py = y;
                px = 0x200;
                ViewPoint(&g_Viewport, &px, &py);
                DrawFontText2(&g_GameFonts[1], px, g_ViewTop + py, text, color, 1);
            }
        } else if (g_ScrollPos == 4) {
            team = 0;
            lineh = 0x13;
            if (first == last && !first)
                sprintf(text, MenuTextDefault("Overlays", "TOPPLAYERS", "!Top Players"));
            else
                sprintf(text, MenuTextDefault("Overlays", "TOPPLAYERS_XXXTOXXX", "!Top Players (%ld-%ld)"), first + 1, last + 1);
            {
                int px, py;

                py = y;
                px = 0x200;
                ViewPoint(&g_Viewport, &px, &py);
                DrawFontText2(&g_GameFonts[1], px, g_ViewTop + py, text, color, 1);
            }
        } else if (g_ScrollPos == 2) {
            lineh = 0x14;
            team = (page != 0) + 1;
            sprintf(text, TeamTopText(team));
            {
                int px, py;

                py = y;
                px = 0x200;
                ViewPoint(&g_Viewport, &px, &py);
                DrawFontText2(&g_GameFonts[1], px, g_ViewTop + py, text, color, 1);
            }
        } else {
            if (g_ScrollPos == 0) {
                team = g_PlayerState.player->side;
                lineh = 0x14;
            } else if (g_ScrollPos == 1) {
                team = (g_PlayerState.player->side == 1) + 1;
                lineh = 0x14;
            }
            sprintf(text, TeamTopText(team));
            {
                int px, py;

                py = y;
                px = 0x200;
                ViewPoint(&g_Viewport, &px, &py);
                DrawFontText2(&g_GameFonts[1], px, py + g_ViewTop, text, color, 1);
            }
        }
        DrawStatHeader(y += 0x19, color);
        y += 0x2a;
        for (i = 0; i < count; i++) {
            char side;

            if (i >= g_GameStats.numplayers)
                break;
            if (i < first || i > last)
                continue;
            if (team && g_GameStats.players[i].side != team)
                continue;
            if (++n > maxlines) {
                y += lineh;
                break;
            }
            side = g_GameStats.players[i].side;
            if (side == 1)
                c = 0xff00afff;
            else if (side == 2)
                c = 0xffff0000;
            else if (side == 3)
                c = 0xffffff00;
            else if (side == 4)
                c = 0xffff027f;
            else
                c = color;
            if (i == g_GameOver.unknown18) {
                int t;

                c = c >> 1 & 0xff7f7f7f;
                t = (g_ClockTime - 8) & 0x3f;
                if (t > 0x20)
                    t = 0x3f - t;
                ((unsigned char *)&c)[2] += (0xff - ((unsigned char *)&c)[2]) * t >> 5;
                ((unsigned char *)&c)[1] += (0xff - ((unsigned char *)&c)[1]) * t >> 5;
                ((unsigned char *)&c)[0] += (0xff - ((unsigned char *)&c)[0]) * t >> 5;
            }
            DrawStatLine(i, y, c);
            y += lineh;
        }
        if (g_ScrollPos == 2) {
            y += lineh >> 1;
            if (!page)
                DrawTeamLine(1, y, 0xff00afff);
            else
                DrawTeamLine(2, y, 0xffff0000);
            y += lineh;
        }
        y += lineh;
    }
    if (g_ScrollMax) {
        sprintf(text, MenuText2Default("Text", "PAGE", "!Page %i of %i"), g_ScrollPos + 1, g_ScrollMax + 1);
        {
            int px, py;

            py = 0x2b8;
            px = 0x200;
            ViewPoint(&g_Viewport, &px, &py);
            DrawFontText2(&g_GameFonts[1], px, py + g_ViewTop, text, color, 1);
        }
        sprintf(text, MenuText2Default("Text", "CHANGE_SCREEN", "!PgUp and PgDn to change pages"));
        {
            int px, py;

            py = 0x2ca;
            px = 0x200;
            ViewPoint(&g_Viewport, &px, &py);
            DrawFontText2(&g_GameFonts[1], px, py + g_ViewTop, text, color, 1);
        }
    }
    sprintf(text, MenuText2Default("Text", "MPSCREENKEYS", "!Press 'A' for advanced stats, 'S' to save to file"));
    {
        int px, py;

        py = 0x2dc;
        px = 0x200;
        ViewPoint(&g_Viewport, &px, &py);
        DrawFontText2(&g_GameFonts[1], px, py + g_ViewTop, text, color, 1);
    }
}

// 0x51acd0: the end of the game: the box, a page of 17 top players with
// the lines of their statistics (the player of the end blinks) and the
// number of the page. In the games of teams, DrawTeamScores; in the first
// six seconds, DrawGameOver.
void DrawEndGame(void)
{
    char text[0x200];
    int color = g_TextColor;
    int first, last;
    char *title;

    if (g_GameOver.unknown00 && GetTickCount() - g_GameOver.time >= 6000) {
        if (g_GameType == 1 || g_GameType == 3 || g_GameType == 7
            || g_GameType == 5 || g_GameType == 6 || g_GameType == 8) {
            DrawTeamScores();
            return;
        }
        SetStatFields(0x28, 0x3f0);
        first = g_ScrollPos * 17;
        last = first + 16;
        if (last >= g_GameStats.numplayers)
            last = g_GameStats.numplayers - 1;
        title = MenuTextDefault("Overlays", "STROVER_ENDGAME", "!End Game");
        DrawTextBox3(&g_Viewport, 8, g_ViewTop + 8, 0x3f7, g_ViewBottom - 8, title, 0xff);
        if (first == last && !first)
            sprintf(text, MenuTextDefault("Overlays", "TOPPLAYERS", "!Top Players"));
        else
            sprintf(text, MenuTextDefault("Overlays", "TOPPLAYERS_XXXTOXXX", "!Top Players (%ld-%ld)"), first + 1, last + 1);
        {
            int px, py;

            py = 0x1c;
            px = 0x200;
            ViewPoint(&g_Viewport, &px, &py);
            DrawFontText2(&g_GameFonts[1], px, g_ViewTop + py, text, color, 1);
        }
        DrawStatHeader(0x3c, color);
        {
            int y;

            for (y = 0x66; first <= last; y += 0x19, first++) {

                color = g_TextColor;
                if (first == g_GameOver.unknown18) {
                    int c;
                    int t;

                    c = color >> 1 & 0xff7f7f7f;
                    t = (g_ClockTime - 8) & 0x3f;
                    if (t > 0x20)
                        t = 0x3f - t;
                    ((unsigned char *)&c)[2] += (0xff - ((unsigned char *)&c)[2]) * t >> 5;
                    ((unsigned char *)&c)[1] += (0xff - ((unsigned char *)&c)[1]) * t >> 5;
                    ((unsigned char *)&c)[0] += (0xff - ((unsigned char *)&c)[0]) * t >> 5;
                    color = c;
                }
                DrawStatLine(first, y, color);
            }
        }
        if (g_ScrollMax) {
            int px, py;

            sprintf(text, MenuText2Default("Text", "PAGE", "!Page %i of %i"), g_ScrollPos + 1, g_ScrollMax + 1);
            py = 0x2bc;
            px = 0x200;
            ViewPoint(&g_Viewport, &px, &py);
            DrawFontText2(&g_GameFonts[1], px, py + g_ViewTop, text, color, 1);
            sprintf(text, MenuText2Default("Text", "CHANGE_SCREEN", "!PgUp and PgDn to change pages"));
            py = 0x2d0;
            px = 0x200;
            ViewPoint(&g_Viewport, &px, &py);
            DrawFontText2(&g_GameFonts[1], px, py + g_ViewTop, text, color, 1);
        }
    } else
        DrawGameOver();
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

#include "blk_colors.h"
// 0x51b120: the box of the question to quit.
void DrawQuitBox(VIEWPORT *view)
{
    int color = g_ChatColor;

    DrawTextBox3(view, 0x118, 0x154, 0x2e8, 0x1ac, 0, 0xff);
    if (g_Multiplayer) {
        if (g_IsHost)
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
    if (g_Multiplayer) {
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

// A condition of the end of a game: its kind and its value.
struct ENDCOND {
    int kind;
    int value;
};

// 0x51b3f0: the text of a condition of the end of the game. Retail bug:
// a condition of an unknown kind is given to sprintf as its format.
// near (retail 408 bytes, ours 216): retail has a whole call of sprintf and
// its own return in each case; VC6 joins the tails here. Retail calls
// MenuTextDefault before it pushes the value (the text is in a local first).
// Tried: the nested call (332 bytes: the value is pushed first), `break`
// in place of `return`, a local of its own in each case, a dead trace
// after the switch.
void EndCondText(char *out, ENDCOND *cond)
{
    int v = cond->value;
    char *fmt;

    switch (cond->kind) {
    case 0:
        fmt = MenuTextDefault("Overlays", "STROVER_ENDGAMECOND_XP", "!?? %ld");
        sprintf(out, fmt, v);
        return;
    case 1:
        fmt = MenuTextDefault("Overlays", "STROVER_ENDGAMECOND_ENEMYKILLS", "!?? %ld");
        sprintf(out, fmt, v);
        return;
    case 2:
        fmt = MenuTextDefault("Overlays", "STROVER_ENDGAMECOND_ZONETIME", "!?? %ld");
        sprintf(out, fmt, v);
        return;
    case 3:
        fmt = MenuTextDefault("Overlays", "STROVER_ENDGAMECOND_BLUETGTS", "!?? %ld");
        sprintf(out, fmt, v);
        return;
    case 4:
        fmt = MenuTextDefault("Overlays", "STROVER_ENDGAMECOND_REDTGTS", "!?? %ld");
        sprintf(out, fmt, v);
        return;
    case 5:
        fmt = MenuTextDefault("Overlays", "STROVER_ENDGAMECOND_FLAGS", "!?? %ld");
        sprintf(out, fmt, v);
        return;
    case 6:
        fmt = MenuTextDefault("Overlays", "STROVER_ENDGAMECOND_BLUEFLAGS", "!?? %ld");
        sprintf(out, fmt, v);
        return;
    case 7:
        fmt = MenuTextDefault("Overlays", "STROVER_ENDGAMECOND_REDFLAGS", "!?? %ld");
        sprintf(out, fmt, v);
        return;
    case 8:
        fmt = MenuTextDefault("Overlays", "STROVER_ENDGAMECOND_TIMELIMIT", "!?? %ld");
        sprintf(out, fmt, v);
        return;
    default:
#ifdef DFSRC_MODERN
        sprintf(out, "!?? %ld", v);     // not the condition as the format (RETAIL_BUGS.md)
#else
        sprintf(out, (char *)cond, v);
#endif
    }
}

// The score of the game from the server (score.cpp, 0x12c bytes: the
// fields and the methods that this file uses).
struct CSCORE {
    int used;                                   // +0x00
    char name[32];                              // +0x04
    char mission[64];                           // +0x24
    int gametype;                               // +0x64
    int maxplayers;                             // +0x68
    int time;                                   // +0x6c
    int start;                                  // +0x70
    int values[29];                             // +0x74
    int count;                                  // +0xe8

    int Value(int i);                                        // 0x4c24d0
    int Time(void);                                          // 0x4c2500
    struct SCOREPAIR *Pair(int i);                           // 0x4c2520 (score.cpp)
};

extern "C" CSCORE g_Score;                                   // 0xa033c8 (score.cpp)
#include "blk_client.h"

extern "C" {
int HaveMarks(void);                                         // 0x441be0 (dlgitems.cpp)
void DrawMPBriefing(void);                                   // 0x51b5b0
}

// 0x51b5b0 (near: registers): the briefing of a game of the network (4 pages): the server
// and the conditions to win (pages 0 and 1), the rules of the kind of
// game (page 0), the points and the penalties (page 1), and the
// explanations of the points (pages 2 and 3).
void DrawMPBriefing(void)
{
    int v;
    int n;
    int x1;
    int y0;
    int x0;
    int y1;
    int skip;
    int i;
    int ty;
    int tx;
    char key[0x40];
    char def[0x40];
    char line[0x100];
    char cond[0x100];
    char text[0x1000];

    x0 = 0xaa;
    y0 = 0x4c;
    x1 = 0x356;
    y1 = 0x2b4;
    DrawTextBox3(&g_Viewport, 0xaa, 0x4c, 0x356, 0x2b4, 0, 0xff);
    x0 += 0x2a;
    y0 += 0x26;
    x1 -= 0x2a;
    y1 -= 0x30;
    ViewPoint(&g_Viewport, &x0, &y0);
    ViewPoint(&g_Viewport, &x1, &y1);
    if (!g_Score.used)
        return;
    tx = 0xf0;
    ty = 0;
    ViewPoint(&g_Viewport, &tx, &ty);
    GFont_SetTab(g_GameFonts[1].font, tx);
    text[0] = 0;
    if (g_BriefPage < 2) {
        unsigned int t, sec, min;

        t = (unsigned int)g_Score.Time() / 1000;
        sec = t % 60;
        t /= 60;
        min = t % 60;
        t /= 60;

        sprintf(line, "%s\t%s\r\n", MenuTextDefault("Overlays", "STROVER_SERVERNAME", "!Servername:"), g_Score.name);
        strcat(text, line);
        sprintf(line, "%s\t%s\r\n", MenuTextDefault("Overlays", "STROVER_MISSIONNAME", "!Missionname:"), g_Score.mission);
        strcat(text, line);
        sprintf(line, "%s\t%ld %2.2ld:%2.2ld:%2.2ld\r\n", MenuTextDefault("Overlays", "STROVER_UPTIME", "!Uptime:"),
                t / 24, t % 24, min, sec);
        strcat(text, line);
        sprintf(line, "%s\t%s\r\n", MenuTextDefault("Overlays", "STROVER_GAMETYPE", "!Gametype:"),
                GameTypeName(g_Score.gametype));
        strcat(text, line);
        sprintf(line, "%s\t%ld\r\n", MenuTextDefault("Overlays", "STROVER_MAXPLAYERSALLOWED", "!Max Players:"),
                g_Score.maxplayers);
        strcat(text, line);
        sprintf(line, "%s\t%ld\r\n", MenuTextDefault("Overlays", "STROVER_NUMPLAYERS", "!Num Players:"), g_7c6570);
        strcat(text, line);
        strcat(text, "\r\n");
        n = g_Score.count;
        for (i = 0; i < n; i++) {
            EndCondText(cond, (ENDCOND *)g_Score.Pair(i));
            if (!i)
                sprintf(line, "%s\t%s\r\n", MenuTextDefault("Overlays", "STROVER_ENDGAMECOND_TITLEWIN", "!Win Condition:"), cond);
            else
                sprintf(line, "\t%s\r\n", cond);
            strcat(text, line);
        }
        strcat(text, "\r\n\r\n\r\n\r\n");
    }
    switch (g_BriefPage) {
    case 0:
        switch (g_GameType) {
        case 0:
            strcat(text, MenuTextDefault("Overlays", "STROVER_RULES_DM", "!"));
            break;
        case 1:
            strcat(text, MenuTextDefault("Overlays", "STROVER_RULES_TDM", "!"));
            if (HaveMarks()) {
                strcat(text, "\r\n\r\n");
                strcat(text, MenuTextDefault("Overlays", "STROVER_RULES_PSPGAMES", "!"));
            }
            break;
        case 4:
            strcat(text, MenuTextDefault("Overlays", "STROVER_RULES_KOTH", "!"));
            break;
        case 3:
            strcat(text, MenuTextDefault("Overlays", "STROVER_RULES_TKOTH", "!"));
            if (HaveMarks()) {
                strcat(text, "\r\n\r\n");
                strcat(text, MenuTextDefault("Overlays", "STROVER_RULES_PSPGAMES", "!"));
            }
            break;
        case 7:
            strcat(text, MenuTextDefault("Overlays", "STROVER_RULES_CTF", "!"));
            break;
        case 5:
            strcat(text, MenuTextDefault("Overlays", "STROVER_RULES_SD", "!"));
            if (HaveMarks()) {
                strcat(text, "\r\n\r\n");
                strcat(text, MenuTextDefault("Overlays", "STROVER_RULES_PSPGAMES", "!"));
            }
            break;
        case 6:
            strcat(text, MenuTextDefault("Overlays", "STROVER_RULES_AD", "!"));
            if (HaveMarks()) {
                strcat(text, "\r\n\r\n");
                strcat(text, MenuTextDefault("Overlays", "STROVER_RULES_PSPGAMES", "!"));
            }
            break;
        case 8:
            strcat(text, MenuTextDefault("Overlays", "STROVER_RULES_FB", "!"));
            break;
        }
        break;
    case 1:
        sprintf(line, "%s\r\n", MenuTextDefault("Overlays", "STROVER_RULEPOINTS", "!Points:"));
        strcat(text, line);
        for (i = 0; i <= 28; i++) {
            if (i == 8 && !g_Score.Value(7))
                continue;
            v = g_Score.Value(i);
            if (v > 0) {
                sprintf(key, "STROVER_STATVAR%02ld", i);
                sprintf(def, "!STROVER_STATVAR%02ld", i);
                if (i == 26 || i == 27)
                    sprintf(line, "%s:\t%ld %s\r\n", MenuTextDefault("Overlays", key, def), v,
                            MenuTextDefault("Overlays", "METERS", "!meters"));
                else
                    sprintf(line, "%s:\t%+ld\r\n", MenuTextDefault("Overlays", key, def), v);
                strcat(text, line);
            }
        }
        strcat(text, "\r\n");
        sprintf(line, "%s\r\n", MenuTextDefault("Overlays", "STROVER_RULEPENALTIES", "!Penalties:"));
        strcat(text, line);
        for (i = 0; i <= 28; i++) {
            if (i == 8 && !g_Score.Value(7))
                continue;
            v = g_Score.Value(i);
            if (v < 0) {
                sprintf(key, "STROVER_STATVAR%02ld", i);
                sprintf(def, "!STROVER_STATVAR%02ld", i);
                if (i == 26 || i == 27)
                    sprintf(line, "%s:\t%ld %s\r\n", MenuTextDefault("Overlays", key, def), v,
                            MenuTextDefault("Overlays", "METERS", "!meters"));
                else
                    sprintf(line, "%s:\t%+ld\r\n", MenuTextDefault("Overlays", key, def), v);
                strcat(text, line);
            }
        }
        break;
    case 2:
    case 3:
        // Retail bug: the keys of the penalties have no default text
        // (the key itself is given as the default, without the '!').
        skip = g_BriefPage != 2 ? 8 : 0;
        n = 8;
        for (i = 0; i <= 28; i++) {
            v = g_Score.Value(i);
            if (v > 0 && --skip < 0 && --n >= 0) {
                sprintf(key, "STROVER_STATVAR%02ld", i);
                sprintf(def, "!STROVER_STATVAR%02ld", i);
                sprintf(line, "<b>%s<-b>\r\n", MenuTextDefault("Overlays", key, def));
                strcat(text, line);
                sprintf(key, "STROVER_STATVAREXP%02ld", i);
                sprintf(def, "!STROVER_STATVAREXP%02ld", i);
                sprintf(line, "%s\r\n\r\n", MenuTextDefault("Overlays", key, def));
                strcat(text, line);
            }
        }
        for (i = 0; i <= 28; i++) {
            v = g_Score.Value(i);
            if (v < 0 && --skip < 0 && --n >= 0) {
                sprintf(key, "STROVER_STATVAR%02ld", i);
                sprintf(def, "STROVER_STATVAR%02ld", i);
                sprintf(line, "<b>%s<-b>\r\n", MenuTextDefault("Overlays", key, def));
                strcat(text, line);
                sprintf(key, "STROVER_STATVAREXP%02ld", i);
                sprintf(def, "STROVER_STATVAREXP%02ld", i);
                sprintf(line, "%s\r\n\r\n", MenuTextDefault("Overlays", key, def));
                strcat(text, line);
            }
        }
        break;
    }
    n = Unknown4f7120(text, &g_GameFonts[1], x0, y0, x1, y1, 0, -1, 0);
    if (n)
        g_BriefPages[g_BriefPage + 1] = n;
    {
        int px, py;

        sprintf(line, MenuText2Default("Text", "PAGE", "!Page %i of %i"), g_BriefPage + 1, 4);
        py = 0x2bc;
        px = 0x200;
        ViewPoint(&g_Viewport, &px, &py);
        DrawFontText2(&g_GameFonts[1], px, py + g_ViewTop, line, -1, 1);
        sprintf(line, MenuText2Default("Text", "CHANGE_SCREEN", "!PgUp and PgDn to change pages"));
        py = 0x2d0;
        px = 0x200;
        ViewPoint(&g_Viewport, &px, &py);
        DrawFontText2(&g_GameFonts[1], px, py + g_ViewTop, line, -1, 1);
    }
}

extern int g_9f36dc;                                         // 0x9f36dc, the left of the view
int g_ChatScroll;                                            // 0xd0caa4

// 0x51c3b0: the box of the chat (STROVER43): the 16 lines of the logs 2
// and 3 side by side. "xa + 2" in the calls (VC6 moves it out of the
// loop) and "k > -1" give retail's slots of the sums and its test of the
// loop. near: retail keeps xb in -0x8, the slot of y (here xb is in the
// slot of xb + 2); thus retail stores the zeros of x and x2 as
// immediates and loads the arguments in another order. Tried: other
// names of xb and y, "x = x2 = 0" and other orders, xb and y in two
// blocks (worse).
void DrawChatBox(VIEWPORT *view)
{
    int h;
    int b;
    int xa, xb;
    int c;
    int top, bottom;
    int x, x2;
    int y;
    int k;

    if (!g_Unknown9f36c4)
        return;
    h = ((int *)view)[0] * 12 / 640;
    b = ((int *)view)[0] * 120 / 1024;
    xa = ((int *)view)[0] * 32 / 1024;
    xb = ((int *)view)[0] * 512 / 1024;
    c = ((int *)view)[0] * 10 / 1024;
    top = g_9f36dc + g_ChatScroll + b;
    bottom = h * 16 + g_9f36dc + g_ChatScroll + b;
    x = 0;
    x2 = 0;
    ViewPointInv(view, &x, &top);
    ViewPointInv(view, &x2, &bottom);
    top -= 0x20;
    bottom += 0x20;
    DrawTextBox3(&g_Viewport, 8, top, 0x3f8, bottom, MenuText("Overlays", "STROVER43"), 0xff);
    y = 0;
    for (k = 15; k > -1; k--) {
        DrawMenuTextFlags(view, xa + 2, y + g_9f36dc + c + b, 0, g_TextLogs[2].lines[k].text, &g_GameFonts[1], g_TextLogs[2].lines[k].color, 0, 0x100);
        DrawMenuTextFlags(view, xb + 2, y + g_9f36dc + c + b, 0, g_TextLogs[3].lines[k].text, &g_GameFonts[1], g_TextLogs[3].lines[k].color, 0, 0x100);
        y += h;
    }
}

// 0x51c580: the last four lines of the log of the text (or of the log
// of the replay).
void DrawTextLog(VIEWPORT *view, int x, int unused, int y)
{
    int i;
    int ty;

    if (!g_9f2194) {
        ty = y + 8;
        for (i = 0; i < 4; i++, ty += 0x18) {
            if (g_TextLogs[0].lines[3 - i].text[0])
                DrawViewTextFlags(view, x, ty, 0, g_TextLogs[0].lines[3 - i].text, &g_GameFonts[1], g_TextLogs[0].lines[3 - i].color, 0, 0x100);
        }
    } else {
        ty = y + 8;
        for (i = 3; i > -1; i--) {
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

// DrawGameOverlays (0x51cc20) calls it.
#pragma auto_inline(off)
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
#pragma auto_inline(on)

// near: retail keeps x in edi and the bit of the objective in ebx in the
// second loop; ours has them in the other registers. Tried: bit = done &
// bit, the operands of the tests, bit in the block or unsigned, the order
// of the declarations and of the loop increments, x = x + 0x18.
// 0x51c8a0: the box of the objectives of the mission at x, y: a box for
// each objective that is shown, with a red cross when it is done.
void DrawObjectives(VIEWPORT *view, int x, int y)
{
    char title[0x40];
    char key[0x40];
    int heights[8];
    int shown, done;
    int a, b;
    int total;
    int w, maxw;
    int i, c, bit;
    int *h;
    char *text;

    if (g_GameType != 2)
        return;
    strcpy(title, MenuText("Overlays", "STROVER_MISSIONOBJECTIVES"));
    GetTrigValues4458f0(&done, &a);
    GetTrigValues445910(&shown, &b);
    maxw = 0;
    total = 0;
    for (i = 1, h = heights; i < 9; i++, h++) {
        c = g_WinDirective[i];
        if (!c || c == 0xff)
            break;
        if (shown & (1 << i)) {
            sprintf(key, "STRWINCOND%03i", c);
            text = GameText2("WinConditions", key);
            TextSize(text, &g_GameFonts[2], &w, h);
            *h = (*h << 10) / ((int *)&g_Viewport)[0];
            if (w > maxw)
                maxw = w;
            total += *h;
        }
    }
    w = TextWidth(title, &g_GameFonts[2]);
    if (w > maxw)
        maxw = w;
    DrawTextBox3(view, x, y - 0x18, (maxw << 10) / ((int *)&g_Viewport)[0] + x + 0x48,
                 total + y + 0x30, 0, g_Unknown9f36d0);
    x += 0x18;
    DrawViewTextA(view, x, y, 0, title, &g_GameFonts[1], (g_Unknown9f36d0 << 24) + 0xffffff, 0);
    y += 0x18;
    for (i = 1, h = heights; i < 9; i++, h++) {
        c = g_WinDirective[i];
        if (!c || c == 0xff)
            return;
        bit = 1 << i;
        if (shown & bit) {
            bit &= done;
            DrawViewLineA(view, x, y, x + 0x10, y, 0xffe0e0e0, g_Unknown9f36d0);
            DrawViewLineA(view, x + 0x10, y, x + 0x10, y + 0x10, 0xffe0e0e0, g_Unknown9f36d0);
            DrawViewLineA(view, x + 0x10, y + 0x10, x, y + 0x10, 0xffe0e0e0, g_Unknown9f36d0);
            DrawViewLineA(view, x, y + 0x10, x, y, 0xffe0e0e0, g_Unknown9f36d0);
            if (bit) {
                DrawViewLineA(view, x, y, x + 0x10, y + 0x10, 0xffff0000, g_Unknown9f36d0);
                DrawViewLineA(view, x + 1, y, x + 0x10, y + 0xf, 0xffff0000, g_Unknown9f36d0);
                DrawViewLineA(view, x, y + 1, x + 0xf, y + 0x10, 0xffff0000, g_Unknown9f36d0);
                DrawViewLineA(view, x + 0x10, y, x, y + 0x10, 0xffff0000, g_Unknown9f36d0);
                DrawViewLineA(view, x + 0xf, y, x, y + 0xf, 0xffff0000, g_Unknown9f36d0);
                DrawViewLineA(view, x + 0x10, y + 1, x + 1, y + 0x10, 0xffff0000, g_Unknown9f36d0);
            }
            sprintf(key, "STRWINCOND%03i", c);
            text = GameText2("WinConditions", key);
            DrawViewTextA(view, x + 0x18, y - 2, 0, text, &g_GameFonts[2],
                          (bit ? 0x808080 : 0xffffff) + (g_Unknown9f36d0 << 24), 0);
            y += *h;
        }
    }
}

// A command of the keys (pilot.h's KEYCMD, 0x64 bytes): +0x10 and +0x12
// are its two keys.
struct KEYCMDENTRY {
    char unknown00[0x10];
    short key;                                  // +0x10
    short key2;                                 // +0x12
    char unknown14[0x64 - 0x14];
};
extern "C" {
extern KEYCMDENTRY g_KeyCmdDefs[768];                        // 0x627bf0 (pilot.cpp)
void KeyCmdName(KEYCMDENTRY *cmd, char *out);                // 0x45c2b0 (pilot.h)
int GetPing16(void);                                         // 0x425850 (clientovr.cpp)
int GetState4(void);                                         // 0x425830 (clientovr.cpp)
extern "C++" int Unknown4e9330(void);                                     // 0x4e9330 (mnupost.cpp)
void DrawOverlay(DFINT unknown);                               // 0x425380 (clientovr.cpp)
void DrawHelp(void);                                         // 0x45e4c0
void TextSize(char *text, GAMEFONT *font, int *width, int *height); // 0x4f70e0
void ViewPointInv(struct VIEWPORT *view, int *x, int *y);    // 0x52cf20 (vshaders.cpp)
void DoCommand(int cmd, int a, int b, int c, int flag);      // 0x460550 (overlay.cpp)
int Asking(void);                                            // 0x462820 (pilot.cpp)
void DrawViewText(struct VIEWPORT *view, int x, int y, int a, char *text, struct GAMEFONT *font, int color,
                  int align);                                // 0x52dd90 (vshaders.cpp)
void DrawMPBriefing(void);                                   // 0x51b5b0
}
extern int g_9f3710;                                         // 0x9f3710
extern int g_9f36f4;                                         // 0x9f36f4
extern int g_9f36f8;                                         // 0x9f36f8
extern int g_FlagColor;                                      // 0x9f368c
extern int g_Unknown9f36a4;                                  // 0x9f36a4
extern int g_Unknown9f36b0;                                  // 0x9f36b0
extern int g_Unknown9f36d4;                                  // 0x9f36d4
extern int g_SessionLost;                                    // 0x9f369c
struct ASK;
extern "C" ASK g_Ask;
#define g_879b4c (*(int *)((char *)&g_Ask + 0x140)) // g_Ask+0x140; 0x879b4c, the line of the question
#define g_Unknown7c72bc (*(int *)((char *)&g_Clock + 0x04))  // 0x7c72bc

// 0x51cc20: the overlays of the game over the view: the time bar, the
// zone meter, the ping, the time of the round, the armory, the scores,
// the briefing, the objectives, the help, the message of the centre, the
// quit box, the scores of the end, the chat, the emotes, the lost session,
// the pause and the question.
// The text of an emote is a buffer of 0x80 bytes (its frame slot).
void DrawGameOverlays(VIEWPORT *view)
{
    char hdr[0x428];
    char tline[0x40];
    char name[0x20];
    int t;
    int color;
    int h;
    int i, n, y;
    char *ans;
    int len;

    if (!g_9f3710)
        DrawTimeBar(view, 0x200, g_9f36f4 + 0x50);
    DrawZoneMeter(view, 0x26e, 0x294);
    y = g_9f36f4 + 0x46;
    if (g_Multiplayer && !g_IsHost && !g_9f3710) {
        char line[0x40];

        t = GetPing16();
        if (t > 2) {
            sprintf(line, "%s (%i)", MenuText("Overlays", "STROVER54"), t);
            DrawTextAt3(&g_GameFonts[1], 1000, y, line, -1, 1);
        }
    }
    color = g_TextColor;
    t = GetState4();
    if (t) {
        DrawTextBox3(&g_Viewport, 0x106, 0xf, 0x2fa, 0x5f, 0, 0xff);
        sprintf(tline, "%s %i:%02i", MenuText("Overlays", "STROVER59"), t / 60, t % 60);
        DrawTextAt2(&g_GameFonts[2], 0x200, 0x1c, tline, color, 1);
        DrawTextAt2(&g_GameFonts[2], 0x200, 0x37, MenuText("Overlays", "STROVER63"), color, 1);
    }
    if (((g_PlayerState.player->flags & 0x1000000) || GetState4()) && !Unknown4e9330()) {
        char line[0x40];
        char armory[0x100];

        if (!g_KeyCmdDefs[217].key && !g_KeyCmdDefs[217].key2) {
            DrawViewText(view, 0x200, 0x118, 0, MenuText("Overlays", "STROVER_ARMORY_NOKEY"), &g_GameFonts[2],
                         g_FlagColor, 2);
        } else {
            KeyCmdName(&g_KeyCmdDefs[217], line);
            sprintf(armory, MenuText("Overlays", "STROVER_ARMORY_INFO"), line);
            DrawViewText(view, 0x200, 0x118, 0, armory, &g_GameFonts[2], g_FlagColor, 2);
        }
    }
    if (!(g_PlayerState.player->flags & 4))
        DrawOverlay((DFINT)view);
    if (g_Unknown9f36cc) {
        if (g_Multiplayer)
            DrawMPBriefing();
        else
            DrawBriefing();
    }
    if (g_Unknown9f36d0)
        DrawObjectives(view, 8, g_ViewTop + 0xa0);
    DrawHelp();
    if (g_unkd0c0f8) {
        t = g_Frame - g_unkd0c0f8;
        if (t > 0x136) {
            if (t > 0x174)
                g_unkd0c0f8 = 0;
        } else {
            int w;

            TextSize(g_unkd0c240, &g_GameFonts[1], &w, &h);
            ViewPointInv(view, &w, &h);
            w = w / 2 + 0x60;
            DrawTextBox3(view, 0x200 - w, 0x30, w + 0x200, h + 0x70, 0, 0xff);
            DrawTextAt2(&g_GameFonts[1], 0x200, 0x4c, g_unkd0c240, -1, 1);
        }
        if (g_unkd0cec4)
            g_unkd0cec4 = g_Frame;
    } else if (g_unkd0cec4) {
        DrawDirectives(&g_Viewport);
    }
    if (g_Unknown9f36a4) {
        int c = g_ChatColor;

        DrawTextBox3(view, 0x118, 0x154, 0x2e8, 0x1ac, 0, 0xff);
        if (g_Multiplayer) {
            if (g_IsHost)
                DrawTextAt2(&g_GameFonts[3], 0x200, 0x16c, MenuText("Overlays", "STROVER_QUITSERVER"), c, 1);
            else
                DrawTextAt2(&g_GameFonts[3], 0x200, 0x16c, MenuText("Overlays", "STROVER_QUITCLIENT"), c, 1);
        } else {
            DrawTextAt2(&g_GameFonts[3], 0x200, 0x16c, MenuText("Overlays", "STROVER5"), c, 1);
        }
        if (!g_Multiplayer) {
            n = 0;
            for (i = 1; i <= g_SaveCount.max; i++) {
                SaveFileName(g_9f25a4, g_9f1f62, i, name);
                if (Unknown43c150(name, hdr))
                    n++;
            }
            if (n)
                DrawSlots(view, 1);
        }
    }
    if (g_9f3710) {
        ((void (*)(VIEWPORT *))StartScores)(view);
    } else {
        if (g_Unknown9f36b0)
            DrawMissionScore(view);
        if (g_Unknown9f36c4)
            DrawChatBox(view);
        if (g_Unknown9f36d4) {
            char section[0x20];
            char emote[0x80];
            int c = g_TextColor;
            char *title = MenuTextDefault("Overlays", "STROVER_EMOTES", "!Emotes");

            DrawTextBox3(view, 0x80, 0xb4, 0x380, 0x226, title, 0xff);
            strcpy(section, "Emotes");
            for (i = 1, y = 0xeb; y < 0x1f9; i++, y += 0x1e) {
                sprintf(name, "EMO%i", i);
                sprintf(emote, "%i - %s", i, MenuText(section, name));
                DrawTextAt(&g_GameFonts[1], 0xc8, y, emote, c, 1);
            }
        }
    }
    if (g_SessionLost) {
        if (g_9f3710) {
            DoCommand(3, 0, 0, 0, 0);
        } else {
            int c = g_ReportColor2;

            DrawTextBox3(view, 0x136, 0xc8, 0x2ca, 0x12c, 0, 0xff);
            DrawTextAt2(&g_GameFonts[2], 0x200, 0xf0, MenuText("Overlays", "STROVER6"), c, 1);
        }
    }
    if (g_Unknown7c72bc) {
        int c = g_ChatColor;

        DrawTextBox3(view, 0x136, 0x140, 0x2ca, 0x1c0, 0, 0xff);
        DrawViewText(view, 0x200, 0x16c, 0, MenuText("Overlays", "STROVER7"), &g_GameFonts[3], c, 2);
    }
    if (Asking()) {
        if (Asking() != 3) {
            int c;

            y = g_9f36f8 - 0xa0;
            c = g_TextColor;
            DrawTextBox3(view, 0x32, y, 0x3ce, y + 0x40, AskTitle(), 0xff);
            ans = AskAnswer();
            len = strlen(ans);
            if (g_Time7c72c8 & 0x30) {
                ans[len] = '_';
                ans[len + 1] = 0;
            }
            DrawTextAt(&g_GameFonts[1], 0x52, y + 0x18, ans, c, 0x101);
            ans[len] = 0;
        } else {
            int k = g_879b4c;

            ans = AskAnswer();
            len = strlen(ans);
            if (g_Time7c72c8 & 0x30) {
                ans[len] = '_';
                ans[len + 1] = 0;
            }
            DrawTextAt(&g_GameFonts[2], 0xe6, k * 30 + 0x50, ans, -1, 1);
            ans[len] = 0;
        }
    }
}

// 0x51d360
void ToggleMarks(void)
{
    g_ShowMarks = !g_ShowMarks;
}

// A column of the statistics file: its width and the two lines of its
// title.
struct STATSFILECOL {
    int width;                                  // +0x00
    char title1[0x20];                          // +0x04
    char title2[0x20];                          // +0x24
};

int g_StatsFileNum;                                          // 0xd062f0, the number of the next file
char g_StatsDashes[0x100];                                   // 0xd0c134

// The name of a team.
inline char *StatsTeamName(int team)
{
    switch (team) {
    case 0:
        return MenuText("client", "strcli19");
    case 1:
        return MenuText("client", "strcli05");
    case 2:
        return MenuText("client", "strcli06");
    case 3:
        return MenuText("client", "strcli17");
    case 4:
        return MenuText("client", "strcli18");
    default:
        return MenuText("client", "strcli01");
    }
}

extern "C" {
void SaveStatsFile(void);                                    // 0x51d380
}

// 0x51d380 (near: retail does not reduce the index of the columns in the
// loops of the titles to a pointer): writes the statistics of the end of
// the game to the first
// free file Stats000.txt .. Stats998.txt: a table of the players (one
// table for all, and in the games of teams one for each team) with a
// column for each field of the score.
void SaveStatsFile(void)
{
    int c;
    FILE *f;
    int k;
    int t;
    int ncols;
    int team;
    int p;
    int i;
    int nteams;
    SYSTEMTIME st;
    char name[0x100];
    STATSFILECOL cols[20];
    char text[0x400];

    for (; g_StatsFileNum <= 999; g_StatsFileNum++) {
        sprintf(name, "Stats%03ld.txt", g_StatsFileNum);
        if (!file_Exists(name))
            break;
    }
#ifdef DFSRC_MODERN
    if (g_StatsFileNum > 999)   // Stats999.txt too (RETAIL_BUGS.md)
        return;
    f = fopen(name, "wt");
    if (!f)
        return;
#else
    if (g_StatsFileNum >= 999)
        return;
    f = fopen(name, "wt");
#endif
    GetLocalTime(&st);
    fprintf(f, "MP Game Stats - %i/%i/%i, %i:%02i:%02i\n\n", st.wMonth, st.wDay, st.wYear,
            st.wHour, st.wMinute, st.wSecond);
    fprintf(f, "%s\n\n", GameTypeName(g_GameType));
    g_unkd068f0 = 1;
    SetStatFields(0, 1000);
    g_unkd068f0 = 0;
    for (c = 0; c < 20; c++) {
        cols[c].width = 0;
        cols[c].title1[0] = 0;
        cols[c].title2[0] = 0;
    }
    strcpy(cols[0].title1, MenuText("Overlays", "STROVER36"));
    cols[0].width = strlen(cols[0].title1) + 4;
    for (p = 0; p < g_GameStats.numplayers; p++) {
        k = strlen(g_GameStats.players[p].name) + 4;
        if (k > cols[0].width)
            cols[0].width = k;
    }
    ncols = 1;
    for (c = 0; c < g_NumStatFields; c++) {
        char *s = g_StatFields[c].text;
        char *d;
        int a, b;

        d = cols[c + 1].title1;
        while (*s && *s != '\n' && *s != '\r')
            *d++ = *s++;
        *d = 0;
        while (*s == '\n' || *s == '\r')
            s++;
        d = cols[c + 1].title2;
        while (*s && *s != '\n' && *s != '\r')
            *d++ = *s++;
        *d = 0;
        a = strlen(cols[c + 1].title1) + 3;
        b = strlen(cols[c + 1].title2) + 3;
        cols[c + 1].width = a > b ? a : b;
        ncols++;
    }
    nteams = 1;
    if (g_GameType == 0 || g_GameType == 4 || g_GameType == 9)
        nteams = 0;
    nteams = nteams ? 3 : 1;
    for (t = 0; t < nteams; t++) {
        if (t == 0)
            team = 0;
        else if (t == 1)
            team = g_PlayerState.player->side;
        else if (t == 2)
            team = (g_PlayerState.player->side == 1) + 1;
        if (team)
            fprintf(f, "%s\n", StatsTeamName(team));
        for (c = 0; c < ncols; c++) {
            k = cols[c].width - 1;
            if (k > 0)
                memset(g_StatsDashes, '-', k);
            else
                k = 0;
            g_StatsDashes[k] = 0;
            fprintf(f, "%s+", g_StatsDashes);
        }
        fprintf(f, "\n");
        for (c = 0; c < ncols; c++) {
            int width = cols[c].width;
            char *s = cols[c].title1;
            int pad = (width - (int)strlen(s)) / 2;

            if (c && pad)
                fprintf(f, "%*s%-*s", pad, g_NoText, width - pad, s);
            else
                fprintf(f, "%-*s", width, s);
        }
        fprintf(f, "\n");
        for (c = 0; c < ncols; c++) {
            int width = cols[c].width;
            char *s = cols[c].title2;
            int pad = (width - (int)strlen(s)) / 2;

            if (c && pad)
                fprintf(f, "%*s%-*s", pad, g_NoText, width - pad, s);
            else
                fprintf(f, "%-*s", width, s);
        }
        fprintf(f, "\n");
        for (c = 0; c < ncols; c++) {
            k = cols[c].width - 1;
            if (k > 0)
                memset(g_StatsDashes, '-', k);
            else
                k = 0;
            g_StatsDashes[k] = 0;
            fprintf(f, "%s+", g_StatsDashes);
        }
        fprintf(f, "\n");
        for (p = 0; p < g_GameStats.numplayers; p++) {
            STATSPLAYER *pl = &g_GameStats.players[p];

            if (team && pl->side != team)
                continue;
            fprintf(f, "%-*s", cols[0].width, pl->name);
            for (i = 0; i < g_NumStatFields; i++) {
                int field = g_StatFields[i].field;
                int width;
                int pad;

                switch (g_ScoreFields[field].id) {
                case 19:
                    sprintf(text, "%i", g_ScorePlayers[p].values[field]);
                    break;
                case 1:
                case 2:
                case 3:
                case 4:
                case 6:
                case 7:
                case 8:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                case 15:
                case 16:
                case 17:
                case 18:
                case 20:
                case 21:
                case 22:
                case 23:
                case 24:
                case 25:
                case 26:
                case 27:
                case 28:
                case 29:
                case 30:
                    if (g_ScorePlayers[p].values[field] != -1)
                        sprintf(text, "%i", g_ScorePlayers[p].values[field]);
                    else
                        strcpy(text, "-");
                    break;
                case 5:
                    sprintf(text, "%i:%02i", g_ScorePlayers[p].values[field] / 60,
                            g_ScorePlayers[p].values[field] % 60);
                    break;
                default:
                    strcpy(text, "??");
                    break;
                }
                width = cols[i + 1].width;
                pad = (width - (int)strlen(text)) / 2;
                if (pad)
                    fprintf(f, "%*s%-*s", pad, g_NoText, width - pad, text);
                else
                    fprintf(f, "%-*s", width, text);
            }
            fprintf(f, "\n");
        }
        fprintf(f, "\n\n");
    }
    fclose(f);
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
    if (g_PlayerState.player->flags & 4)
        return;
    best = -1;
    for (i = 0; i < g_NumPathObjects; i++) {
        o = &g_PathObjects[i];
        if (o->def && o->radius && o->def->kind == 0x1776 && !o->side) {
            dx = abs(o->pos.x - g_PlayerState.player->pos.x);
            dy = abs(o->pos.y - g_PlayerState.player->pos.y);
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
#ifdef DFSRC_MODERN
    sprintf(text, "%s %i%%", MenuText("Overlays", "STROVER53"), best);  // retail: pct (RETAIL_BUGS.md)
#else
    sprintf(text, "%s %i%%", MenuText("Overlays", "STROVER53"), pct);
#endif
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
