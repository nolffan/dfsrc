// mnustats.cpp -- the menus of the players: the change of the player (a
// copy of the players while the screen is open), the character, the face,
// the options of the player (autoreload, autocry), the texts of the
// statistics of the pilots (tPilotsStat%d, tPilotsStat%dmp).
// Reconstructed for dfsrc from dfbhd.exe (0x4e7210..0x4e7e00). The name of
// the file is ours (the boundaries of the map, not proven).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "menu.h"
#include "pilot.h"

// A text of the statistics of the pilots (0xb0 bytes): the name of the
// text element and its buffer.
struct STATTEXT {
    char name[0xa0];
    char text[0x10];                            // +0xa0
};

extern PLAYER g_SavedPlayers[5];                             // 0xa877e0
extern int g_SavedPilot;                                     // 0xa87048
extern STATTEXT g_PilotStats[11];                            // 0xa87050
extern STATTEXT g_PilotStatsMp[11];                          // 0xaa72b0
extern int g_FaceCount;                                      // 0x6488b8
extern int g_a346f4;                                         // 0xa346f4
extern int g_95b804;                                         // 0x95b804
extern int g_AutoRes;                                        // 0x95d4ac

void Unknown4e7400(void);                                    // 0x4e7400

// Adds the count n with the text of the string name ("%d%s ") to out.
#define ADDTIME(out, n, name) \
    { \
        STRINGDATA *s = (STRINGDATA *)string_Find(name); \
        if (s && s->text) { \
            sprintf(buf, "%d%s ", n, s->text); \
            strcat(out, buf); \
        } \
    }

// 0x4e7210: a time in seconds as text: days, hours, minutes and seconds
// (from the first that is not 0).
// near: retail keeps t in ebx and reads out from its parameter each time;
// ours keeps out in a register (69 bytes longer).
void FormatTime(int t, char *out)
{
    char buf[0x20];
    int n;

    *out = 0;
    n = t / 86400;
    if (n) {
        ADDTIME(out, n, "TIME_DAYS")
        t %= 86400;
    }
    n = t / 3600;
    if (n || *out) {
        ADDTIME(out, n, "TIME_HOURS")
        t %= 3600;
    }
    n = t / 60;
    if (n || *out) {
        ADDTIME(out, n, "TIME_MINUTES")
        t %= 60;
    }
    ADDTIME(out, t, "TIME_SECONDS")
}

// 0x4e76c0: the start of the screen of the players (DATA: the name of the
// group of the buttons of the players): keeps a copy of the players.
void initChangePlayer(SCREENITEM *s)
{
    char name[0x40];
    BUTTONPRIM *b;

    if (!g_aa7a40) {
        memcpy(g_SavedPlayers, g_Players, sizeof(g_Players));
        g_SavedPilot = g_Options.player_index;
    }
    sprintf(name, "%s%d", s->u.cb.data, g_Options.player_index);
    b = button_Find(name);
    if (b)
        button_SetGroup(b->group, name);
    Unknown4e7400();
}

// 0x4e7730: the text elements of the statistics of the pilots.
void Unknown4e7730(void)
{
    STATTEXT *t;
    int i;

    t = g_PilotStats;
    for (i = 0; i < 11; i++, t++) {
        sprintf(t->name, "tPilotsStat%d", i + 1);
        txt_SetBuffer(t->name, t->text, 0x10, 0, 0);
    }
    t = g_PilotStatsMp;
    for (i = 0; i < 11; i++, t++) {
        sprintf(t->name, "tPilotsStat%dmp", i + 1);
        txt_SetBuffer(t->name, t->text, 0x10, 0, 0);
    }
}

// 0x4e77b0: the button "changecharacter": the character of the player
// (5..12; 5..8 without g_95b804).
void changecharacter(BUTTONPRIM *b, int state)
{
    int index = g_Options.player_index;

    b->unknown2ec = g_Players[index].unknown14;
    if (state) {
        if (++g_Players[index].unknown14 > 12
            || (!g_95b804 && g_Players[index].unknown14 > 8))
            g_Players[index].unknown14 = 5;
    }
}

// 0x4e7820: the button "changeface": the face of the player (the frames
// of the image of the button; PARAM1 is the step, -1 or 1).
void changeface(BUTTONPRIM *b, int state)
{
    int index = g_Options.player_index;
    int i;

    if (state) {
        g_FaceCount = 0;
        for (i = 0; i < 5; i++) {
            if (elem_Image(b->image, i))
                g_FaceCount++;
        }
        if (g_FaceCount > 0)
            g_FaceCount--;
        if (atoi(b->param1) == -1) {
            if (--g_Players[index].unknown2264 < 0)
                g_Players[index].unknown2264 = g_FaceCount - 1;
        } else if (atoi(b->param1) == 1) {
            g_Players[index].unknown2264 = (g_Players[index].unknown2264 + 1) % g_FaceCount;
        }
    }
    b->unknown2ec = g_Players[index].unknown2264 % g_FaceCount;
}

// 0x4e7bc0: the button "delete_player": a new player in the place of the
// current one.
void delete_player(BUTTONPRIM *b, int state)
{
    int index;

    if (state) {
        index = g_Options.player_index;
        if (index < 5) {
            InitPlayer(&g_Players[index], "WPN_CAR15AUTO");
            strcpy(g_Players[index].name, *GetText(g_GameText, "Menu", "CS_NONAME"));
        }
        g_Pilot = &g_Players[g_Options.player_index];
        Unknown4e7400();
    }
}

// 0x4e7c70: the buttons "pchange_screen" and "player_changescreen": the
// end of the screen of the players (PARAM2 1: cancel, the copy of the
// players comes back); saves the options and the players.
void pchange_screen(BUTTONPRIM *b, int state)
{
    if (state) {
        if (atoi(b->param2) == 1) {
            memcpy(g_Players, g_SavedPlayers, sizeof(g_Players));
            g_Options.player_index = g_SavedPilot;
        } else
            g_a346f4 = 1;
        SaveOptions();
        SavePlayers();
        menus_Back(b, state);
    }
}

// 0x4e7ce0: the button "autoreload".
void autoreload(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown245c)
            b->state = 2;
        else
            b->state = 0;
        return;
    }
    if (state == 1)
        g_Pilot->unknown245c = !g_Pilot->unknown245c;
}

// 0x4e7d40: the button "autocry" (on when the value is 0).
void autocry(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (!g_Pilot->unknown3548)
            b->state = 2;
        else
            b->state = 0;
        return;
    }
    if (state == 1)
        g_Pilot->unknown3548 = !g_Pilot->unknown3548;
}

// 0x4e7da0: the button "changeloadout": keeps the copy of the players.
void changeloadout(BUTTONPRIM *b, int state)
{
    if (state) {
        g_aa7a40 = 1;
        change_screen(b, state);
    }
}

// 0x4e7dd0: deletes autores.bin (the resolution that the game tests) when
// the game has started with it.
void Unknown4e7dd0(void)
{
    if (g_AutoRes == 1 && g_GameState == 1) {
        g_GameState = 2;
        DeleteFile("autores.bin");
    }
}
