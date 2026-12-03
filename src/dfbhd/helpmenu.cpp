// helpmenu.cpp -- the help menu: the commands of the keyboard sorted by
// their category, one page for each category (more when a category has
// more than 23 commands), the page that is shown and its draw.
// Reconstructed for dfsrc from dfbhd.exe (0x45dcc0..0x45e5e0).

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pilot.h"

extern "C" {
int CompareKeyCmds(const void *a, const void *b);
}

// The icons of the legend of the map: the name of the text, the frame
// of the image, the size and the color (.data 0x626dc8, before the
// literals of keynames.cpp). "" ends the table.
extern "C" {
LEGENDICON g_MapLegend[] = {                                 // 0x626dc8
    { "hud_icon_person", 3, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_medic", 0, 3.0f, { 255, 255, 255, 255 } },
    { "hud_icon_persondead", 8, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_personmedicable", 14, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_waypoint", 1, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_armoury", 13, 0.8f, { 127, 127, 127, 127 } },
    { "hud_icon_emplaced", 4, 0.8f, { 127, 127, 127, 127 } },
    { "hud_icon_emplaced2", 12, 0.8f, { 127, 127, 127, 127 } },
    { "hud_icon_bldg", 0, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_vehicle", 10, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_watervehicle", 15, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_helo", 11, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_helopad", 5, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_flag", 2, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_flagbay", 6, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_psp", 0, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_bridge", 9, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_pwrmed", 16, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_pwrammo", 17, 1.0f, { 127, 127, 127, 127 } },
    { "hud_icon_plane", 18, 1.0f, { 127, 127, 127, 127 } },
    { "", 0, 0.0f, { 0, 0, 0, 0 } },
};
}

HELP g_Help;                                                 // 0x858d18
KEYCMD g_HelpKeys[768];                                      // 0x8598a0
// The text of the page that is shown: the title, the page number, then
// for each line the name of the command, its keys and its text.
char g_HelpText[120][0x80];                                  // 0x86c4a0

// 0x45dcc0: the text of the page that is shown.
// near: register allocation (ebx and edx are exchanged).
void BuildHelpPage(void)
{
    int k;
    int i;
    int n;

    memset(&g_HelpText, 0, sizeof(g_HelpText));
    sprintf(g_HelpText[0], MenuText2Default("Text", "HELPTITLE", "!Help - %s"),
            g_Help.pages[g_Help.page].title);
    sprintf(g_HelpText[1], MenuText2Default("Text", "PAGE", "!Page %i of %i"),
            g_Help.page + 1, g_Help.count);
    n = 2;
    k = g_Help.pages[g_Help.page].first;
    i = 0;
    while (i < 23) {                    // i is stepped after k, as in retail
        if (k <= g_Help.pages[g_Help.page].last) {
            strcpy(g_HelpText[n], g_HelpKeys[k].name);
            KeyCmdName(&g_HelpKeys[k], g_HelpText[n + 1]);
            strcpy(g_HelpText[n + 2], MenuText2Default("Text", g_HelpKeys[k].name, g_HelpKeys[k].text));
        }
        n += 3;
        k++;
        i++;
    }
}

// 0x45de30: the next page (next) or the one before.
void TurnHelpPage(int next)
{
    if (next) {
        g_Help.page = g_Help.page + 1 >= g_Help.count ? 0 : g_Help.page + 1;
        BuildHelpPage();
    } else if (g_Help.page > 0) {
        g_Help.page--;
        BuildHelpPage();
    } else {
        g_Help.page = g_Help.count - 1;
        BuildHelpPage();
    }
}

// 0x45de90: the order of the commands: by category, then by their order
// (0 is after the others).
int CompareKeyCmds(const void *a, const void *b)
{
    KEYCMD *ka = (KEYCMD *)a;
    KEYCMD *kb = (KEYCMD *)b;
    int d;
    int oa, ob;

    d = ka->type - kb->type;
    if (d == 0) {
        oa = ka->order;
        ob = kb->order;
        if (!oa)
            oa = 999999;
        if (!ob)
            ob = 999999;
        d = oa - ob;
    }
    return d;
}

// 0x45ded0: divides the sorted commands into pages.
// near: the order of the increment of i at the end of the loop.
void BuildHelpPages(void)
{
    char *title;
    int i;
    int type;
    int count;
    int last;
    int newpage;

    last = 0;
    count = 0;
    newpage = 0;
    memset(&g_Help, 0, sizeof(g_Help));
    i = 0;
    while (i < 768) {                   // i is stepped before newpage is cleared, as in retail
        type = g_HelpKeys[i].type;
        if (type) {
            if (type != last)
                newpage = 1;
            if (++count > 23 || newpage) {
                if (g_Help.count > 0)
                    g_Help.pages[g_Help.count - 1].last = i - 1;
                g_Help.pages[g_Help.count].type = type;
                switch (type) {
                case 0:
                    title = MenuText2Default("Text", "NULL", "!Null");
                    break;
                case 10:
                    title = MenuText2Default("Text", "SYSTEM", "!System");
                    break;
                case 2:
                    title = MenuText2Default("Text", "WEAPONS", "!Weapons");
                    break;
                case 3:
                    title = MenuText2Default("Text", "CAMERA", "!Camera");
                    break;
                case 4:
                    title = MenuText2Default("Text", "MAP", "!Map");
                    break;
                case 5:
                    title = MenuText2Default("Text", "COMMUNICATIONS", "!Communications");
                    break;
                case 6:
                    title = MenuText2Default("Text", "SERVER", "!Server");
                    break;
                case 7:
                    title = MenuText2Default("Text", "NOVALOGIC", "!NovaLogic");
                    break;
                case 8:
                    title = MenuText2Default("Text", "FARP", "!FARP Menu");
                    break;
                case 9:
                    title = MenuText2Default("Text", "CHEAT", "!Cheat");
                    break;
                case 1:
                    title = MenuText2Default("Text", "MOVEMENT", "!Movement");
                    break;
                case 11:
                    title = MenuText2Default("Text", "DEBUG", "!Debug");
                    break;
                case 12:
                    title = MenuText2Default("Text", "NodeEditor", "!NodeEditor");
                    break;
                case 13:
                    title = MenuText2Default("Text", "teammatemenu", "!teammatemenu");
                    break;
                default:
                    title = MenuText2Default("Text", "UNKNOWN", "!Unknown Type");
                    break;
                }
                strcpy(g_Help.pages[g_Help.count].title, title);
                g_Help.pages[g_Help.count].first = i;
                g_Help.count++;
                count = 1;
            }
        }
        last = type;
        i++;
        newpage = 0;
    }
    g_Help.pages[g_Help.count - 1].last = 767;
}

// 0x45e100: the help menu from the commands of the keyboard.
void InitHelp(void)
{
    KEYCMD *cmd;
    int i;

    memcpy(g_HelpKeys, g_KeyCmdDefs, sizeof(g_HelpKeys));
    cmd = g_HelpKeys;
    for (i = 0; i < 768; i++, cmd++) {
        if (!cmd->key && !cmd->key2)
            cmd->type = 0;
        if (cmd->type == 11)
            cmd->type = 0;
    }
    qsort(g_HelpKeys, 768, sizeof(KEYCMD), CompareKeyCmds);
    BuildHelpPages();
    BuildHelpPage();
}

// 0x45e170: an icon of the HUD image, turned by angle around (x, y).
void DrawHudIcon(int x, int y, int w, int h, int angle, unsigned int color, int frame)
{
    float v[8];
    float a, s, c;
    float fx;

    a = (float)(angle >> 16) * 9.58738e-05f;
    s = (float)sin(a);
    c = (float)cos(a);
    fx = (float)x;
    v[0] = fx - h * c + w * s;
    v[1] = y - h * s - w * c;
    v[2] = w * s + h * c + fx;
    v[3] = h * s + y - w * c;
    v[4] = h * c + fx - w * s;
    v[5] = w * c + h * s + y;
    v[6] = fx - h * c - w * s;
    v[7] = y - h * s + w * c;
    Ghw_SetZ(0.001f);
    GImage_DrawScaled(g_HudImage1, (int *)v, color, frame);
}

// 0x45e250: the legend of the map: its icons and their names.
// i and j are declared in the loop: they take the home slots of x and y.
void DrawMapLegend(int x, int y)
{
    LEGENDICON *icon;
    int dx, dy;
    int px, py;
    int unused, step;
    float w, h;
    unsigned char color[4];
    int t;

    icon = g_MapLegend;
    DrawTextBox3(&g_Viewport, x, y, x + 0x200, y + 0x2b2, MenuText("Hud", "hud_map_legend"), 0xff);
    dx = 32;
    dy = 8;
    ViewPoint(&g_Viewport, &dx, &dy);
    px = x + 48;
    py = y + 48;
    ViewPoint(&g_Viewport, &px, &py);
    step = 32;
    ViewPoint(&g_Viewport, &unused, &step);
    for (; icon->name[0]; icon++) {
        int i;
        int j;

        i = j = (int)(icon->size * 16.0f);
        ViewPoint(&g_Viewport, &j, &i);
        w = (float)j;
        h = (float)i;
        if (!_stricmp(icon->name, "hud_icon_medic")) {
            w = (float)((int)w >> 2);
            h = (float)((int)h >> 2);
            DrawFrameBox((float)px + 0.5f - w, (float)py + 0.5f - h,
                       (float)px + w + 0.5f, (float)py + h + 0.5f, 1, 0xff);
        } else {
            *(unsigned int *)color = *(unsigned int *)icon->color;
            if (!_stricmp(icon->name, "hud_icon_psp") || !_stricmp(icon->name, "hud_icon_waypoint")) {
                t = (g_Time7c72d0 - 8) & 0x3f;
                if (t > 32)
                    t = 63 - t;
                color[2] = (color[2] * t) >> 5;
                color[1] = (color[1] * t) >> 5;
                color[0] = (color[0] * t) >> 5;
            }
            DrawHudIcon(px, py, (int)w, (int)h, 0, *(unsigned int *)color, icon->frame);
        }
        DrawFontText(&g_SmallFont, px + dx, py - dy, MenuText("Hud", icon->name), g_TextColor, 1);
        py += step;
    }
}

// 0x45e4c0: the help menu (or the legend of the map).
void DrawHelp(void)
{
    char *text;
    int color;
    int y;
    int n;

    color = g_TextColor;
    if (g_ShowLegend) {
        DrawMapLegend(0x118, 10);
        return;
    }
    if (g_ShowHelp) {
        DrawTextBox3(&g_Viewport, 16, g_ViewTop + 16, 0x3f0, g_ViewBottom - 16, g_HelpText[0], 0xff);
        DrawTextAt2(&g_SmallFont, 0x200, 0x28, g_HelpText[0], color, 1);
        y = 0x5a;
        for (n = 3; n < 70; n += 3) {
            DrawTextAt(&g_SmallFont, 0x200, y, g_HelpText[n + 1], color, 1);
            DrawTextAt3(&g_SmallFont, 0x1d8, y, g_HelpText[n], color, 1);
            y += 25;
        }
        y += 10;
        DrawTextAt2(&g_SmallFont, 0x1d8, y, g_HelpText[1], color, 1);
        text = MenuText2Default("Text", "CHANGE_SCREEN", "!PgUp and PgDn to change pages");
        y += 25;
        DrawTextAt2(&g_SmallFont, 0x1d8, y, text, color, 1);
    }
}
