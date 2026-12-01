// mnusingle.cpp -- the menus of the single player game: the lists of the
// missions and the campaigns, the briefing, the new game and the load of
// a saved game; the last options of the multiplayer host.
// Reconstructed for dfsrc from dfbhd.exe (0x4df180..0x4e1a90). The name of
// the file is ours; its start is not proven (menus_Backmp, 0x4df8d0,
// calls menus_Back, 0x4dc3e0, which mnumain.cpp inlines).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "menu.h"
#include "pilot.h"

extern int g_a78f10;                                         // 0xa78f10 (pilot.h)
extern int g_872144;                                         // 0x872144
extern short g_9f246e;                                       // 0x9f246e
extern int g_IsServer;                                       // 0x9f2188
extern int g_Multiplayer;                                    // 0x9f2190
extern int g_9f2194;                                         // 0x9f2194
extern int g_9f2198;                                         // 0x9f2198
extern int g_9f21a0;                                         // 0x9f21a0
extern int g_9f21a4;                                         // 0x9f21a4
extern int g_9f52bc;                                         // 0x9f52bc
extern int g_a3f5b8;                                         // 0xa3f5b8
extern "C" int g_FileSource;                                 // 0xf65694 (the C library)
extern "C" void SetExtension(char *name, char *ext);         // 0x4c5f90 (tokfile.cpp)

// 0x4df630 (near: registers, the scroll bar in edx, not eax): the names of
// the weapons of the multiplayer host in the
// texts "t<button><n>" of the visible lines of the scroll bar.
void Unknown4df630(void)
{
    TEXTPRIM *t;
    int i;
    int n;
    int first;
    int last;
    char name[256];

    if (g_a35644) {
        first = g_a35644->pos;
        last = g_a35644->items + first;
        n = 0;
        for (i = 0; i < g_NumWpnAvail; i++) {
            if (g_WpnAvail[i].used) {
                if (n >= first && n < last) {
                    sprintf(name, "t%s%d", g_a35644->button, n - first);
                    t = txt_Find(name);
                    if (!t)
                        return;
                    if (!t->fnt) {
                        t->fnt = font_Find(t->font);
                        if (!t->fnt)
                            return;
                    }
                    txt_SetBuffer(name, g_WpnAvail[i].name, strlen(g_WpnAvail[i].name),
                                  menus_TextDone, menus_TextDone);
                }
                if (++n >= last)
                    return;
            }
        }
    }
}

// 0x4df740: the button "hostgame_diff": the difficulty (-1..1).
void hostgame_diff(BUTTONPRIM *b, int state)
{
    if (!state) {
        g_Options.mp_difficulty += atoi(b->param1);
        if (g_Options.mp_difficulty < -1)
            g_Options.mp_difficulty = 1;
        else if (g_Options.mp_difficulty > 1)
            g_Options.mp_difficulty = -1;
    }
    b->unknown2ec = g_Options.mp_difficulty;
}

// 0x4df7c0: the button "hostgame_nw_login".
void hostgame_nw_login(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Options.hostrequiresnovaworldlogin)
            b->pending |= 4;
        else
            b->state = 0;
    } else {
        g_Options.hostrequiresnovaworldlogin = g_Options.hostrequiresnovaworldlogin == 0;
    }
}

// 0x4df800: the button "hostgame_skins".
void hostgame_skins(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Options.allowcustomskins)
            b->pending |= 4;
        else
            b->state = 0;
    } else {
        g_Options.allowcustomskins = g_Options.allowcustomskins == 0;
    }
}

// 0x4df840: the button "hostgame_internet_speed" (0..18; not on the
// local network).
void hostgame_internet_speed(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        b->unknown2ec = g_Options.nwisptype;
        if (g_Options.mp_service == 2)
            b->state = 3;
        else if (b->state == 3)
            b->state = 0;
    } else {
        g_Options.nwisptype += atoi(b->param1);
        if (g_Options.nwisptype < 0)
            g_Options.nwisptype = 18;
        else if (g_Options.nwisptype > 18)
            g_Options.nwisptype = 0;
    }
}

// 0x4df8d0: the button "menus_Backmp".
void menus_Backmp(BUTTONPRIM *b, int state)
{
    if (state) {
        SaveOptions();
        SavePlayers();
        menus_Back(b, state);
    }
}

// 0x4df900: may the player play the campaigns (all of them for the
// pilot CS_SUPERFUZZY)?
int CampaignsOpen(void)
{
    CAMPAIGN *c;
    int max;

    max = 1;
    if (!_stricmp(g_Pilot->name, *GetText(g_GameText, "Menu", "CS_SUPERFUZZY"))) {
        g_Pilot->unknown3544 = 1;
        return 1;
    }
    if (g_a78e88) {
        for (c = g_Campaigns; c->name[0]; c++) {
            if (c->num > max)
                max = c->num;
            if (c->num == max && (c->flags & 4) && g_Pilot->progress[max - 1] < c->needed)
                return 0;
        }
        return 1;
    }
    return 0;
}

// 0x4df9a0: the button "briefing_adjust".
void briefing_adjust(BUTTONPRIM *b, int state)
{
    TEXTPRIM *t;
    int pos;

    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        pos = g_a3484c = b->scroll->pos;
        t = txt_Find(b->param2);
        if (t)
            t->skip = pos;
    }
}

// 0x4dfa00: the scroll bar "briefing_scroll".
int briefing_scroll(SCROLLPRIM *s, int pos)
{
    TEXTPRIM *t;
    int p;

    if (pos == -1) {
        s->pos = 0;
        strcpy(g_a34850, s->name);
        g_a348d4 = 1;
        return 1;
    }
    if (g_a3484c != s->pos) {
        p = g_a3484c = s->pos;
        t = txt_Find(s->button);
        if (t)
            t->skip = p;
    }
    return 0;
}

// 0x4dfa80: the scroll bar "misScroll_camp": the campaigns.
int misScroll_camp(SCROLLPRIM *s, int pos)
{
    int n;
    int i;

    if (pos == -1) {
        s->pos = g_a3f5fc;
        n = 0;
        for (i = 0; i < g_NumSaves; i++) {
            if (g_Saves[i].flags & 2)
                n++;
        }
        return n;
    }
    if (g_a3f5fc != s->pos) {
        g_a3f5fc = s->pos;
        Unknown4e1020(g_a3f5fc, s->button, 2);
    }
    return 0;
}

// 0x4dfaf0: the scroll bar "misScroll_ia": the instant actions.
int misScroll_ia(SCROLLPRIM *s, int pos)
{
    int n;
    int i;

    if (pos == -1) {
        s->pos = g_a35800;
        n = 0;
        for (i = 0; i < g_NumSaves; i++) {
            if (g_Saves[i].flags & 1)
                n++;
        }
        return n;
    }
    if (g_a35800 != s->pos) {
        g_a35800 = s->pos;
        Unknown4e1020(g_a35800, s->button, 1);
    }
    return 0;
}

// 0x4dfb60: the scroll bar "misScroll": the missions.
int misScroll(SCROLLPRIM *s, int pos)
{
    if (pos == -1) {
        s->pos = g_a34840;
        return g_NumSaves;
    }
    if (g_a34840 != s->pos) {
        g_a34840 = s->pos;
        Unknown4e1020(g_a34840, s->button, 0);
    }
    return 0;
}

// 0x4dfbb0: the buttons "misScrollDown_camp" and "misScrollUp_camp".
void misScrollDown_camp(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, state);
        g_a3f5fc = b->scroll->pos;
        Unknown4e1020(g_a3f5fc, b->param1, 2);
    }
}

// 0x4dfc00: the buttons "misScrollDown_ia" and "misScrollUp_ia".
void misScrollDown_ia(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, state);
        g_a35800 = b->scroll->pos;
        Unknown4e1020(g_a35800, b->param1, 1);
    }
}

// 0x4dfc50: the buttons "misScrollDown" and "misScrollUp".
void misScrollDown(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, state);
        g_a34840 = b->scroll->pos;
        Unknown4e1020(g_a34840, b->param1, 0);
    }
}

// 0x4dfec0: the button "SetMission_camp".
void SetMission_camp(BUTTONPRIM *b, int state)
{
    SetMission(b, state, &g_a3f5fc, 2);
}

// 0x4dfee0: the button "SetMission_ia".
void SetMission_ia(BUTTONPRIM *b, int state)
{
    SetMission(b, state, &g_a35800, 1);
}

// 0x4dff00: the buttons "SetCampaign_chooser", "Chooser_UP" and
// "Chooser_DN": the campaign (PARAM1 is the step); the chooser shows its
// name.
void SetCampaign_chooser(BUTTONPRIM *b, int state)
{
    STRINGDATA *s;
    char **t;
    int step;

    if (state) {
        step = atoi(b->param1);
        g_Pilot->campaign += step;
        b->state = 0;
        g_CurMission = 0;
        g_a3f5b8 = 0;
        s = (STRINGDATA *)string_Find("SELECT_MISSION");
        if (s && s->text)
            txt_SetBuffer("tSP_MisBrief", s->text, strlen(s->text), menus_TextDone, menus_TextDone);
    }
    if (g_Pilot->campaign > g_Pilot->numCampaigns)
        g_Pilot->campaign = 1;
    if (g_Pilot->campaign <= 0)
        g_Pilot->campaign = 1;
    if (!_stricmp(b->name, "bCAMP_Chooser")) {
        sprintf(b->unknown1e8, "CAMPAIGN_NAME%02d", g_Pilot->campaign);
        t = GetText(g_GameText, "Menu", b->unknown1e8);
        if (t)
            strcpy(b->unknown1e8, *t);
    }
}

// 0x4e02c0: the button "MissionHoverIn_camp".
void MissionHoverIn_camp(BUTTONPRIM *b, int state)
{
    MissionHover(b, state, &g_a3f5fc, 2);
}

// 0x4e02e0: the button "MissionHoverIn_ia".
void MissionHoverIn_ia(BUTTONPRIM *b, int state)
{
    MissionHover(b, state, &g_a35800, 1);
}

// 0x4e0300: the hover of a mission of the host's list.
void MissionHoverIn(BUTTONPRIM *b, int state)
{
    MissionHover(b, state, &g_a35800, 0);
}

// 0x4e0320: the button "newgame_HoverOut".
void newgame_HoverOut(BUTTONPRIM *b, int state)
{
    STRINGPRIM *s;

    if (state) {
        s = (STRINGPRIM *)string_Find("SELECT_MISSION");
        if (s && s->text)
            txt_SetBuffer(b->param2, s->text, strlen(s->text), menus_TextDone, menus_TextDone);
    }
}

// 0x4e0370: the button "newgame_Start": starts the mission (after its
// video, the first time).
void newgame_Start(BUTTONPRIM *b, int state)
{
    if (state == 1) {
        if (!_stricmp(g_9f1f62, "Hyena.MMX")) {
            change_screen(b, 2);
            return;
        }
        if ((g_CurMission->flags & 0x40) && !(g_CurMission->flags & 1)) {
            if (!g_a78f10) {
                g_a78f10 = 1;
                PlayMovie(g_CurMission->unknown110);
                return;
            }
            g_a78f10 = 0;
        }
        g_872144 = 0;
        SavePlayers();
        menus_StopSound();
        SetGameOptions();
        g_9f246e = 0;
        g_IsServer = 0;
        g_Multiplayer = 1;
        g_9f2194 = 1;
        g_9f2198 = 1;
        g_9f21a0 = 1;
        g_9f21a4 = 2;
        g_9f52bc = 0;
        Unknown4b8fb0();
        if (!g_IsServer)
            ApplyServerOptions();
        screen_Close(g_Screens0[g_a0338c]);
        SetGameMenu("Game Loop");
        g_a03388 = 1;
    }
}

// 0x4e0480: the button "SP_changeloadout".
void SP_changeloadout(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (b && !g_CurMission)
            b->state = 3;
        else if (b->state == 3)
            b->state = 0;
    } else {
        change_screen(b, state);
    }
}

// 0x4e04d0: the button "mis_UseDefaultLoadout": the loadout of the
// mission.
void mis_UseDefaultLoadout(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (!g_CurMission)
            b->state = 3;
        else if (b->state == 3)
            b->state = 0;
    } else if (g_CurMission) {
        if (g_CurMission->loadout[0]) {
            CopyString(g_Pilot->loadout[0], g_CurMission->loadout, 0x258);
            SetLoadout(g_Pilot->loadout[0]);
            Unknown4e1180(g_Pilot->loadout[0]);
        }
    }
}

// 0x4e0560: the button "loadsavedgame".
void loadsavedgame(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (!g_a35fb4)
            b->state = 3;
    } else {
        ScreenGoto(b->param1);
    }
}

// 0x4e05a0: the button "newgame_PreStartJump".
void newgame_PreStartJump(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (!g_CurMission)
            b->state = 3;
        else if (b->state == 3)
            b->state = 0;
    } else {
        ScreenGoto("Loadout_SP");
    }
}

// 0x4e14a0: the screen "uninitnewgame": the pictures of the missions.
void uninitnewgame(void)
{
    int i;

    for (i = 0; i < g_NumSaves; i++) {
        if (g_Saves[i].image) {
            fmem_Free(g_Saves[i].image);
            g_Saves[i].image = NULL;
            g_Saves[i].unknown514 = 0;
        }
    }
}

// 0x4e14f0: the button "newgame_LoadGame".
void newgame_LoadGame(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (!g_a35fb4)
            b->state = 3;
        else if (b->state == 3)
            b->state = 0;
    } else {
        ScreenGoto("LoadGame_SP");
    }
}

// 0x4e1540: the button "exitLoadGameSP": the pictures of the slots.
void exitLoadGameSP(void)
{
    int i;

    for (i = 0; i < 9; i++) {
        if (g_SlotImages[i].gimage) {
            image_Free(&g_SlotImages[i]);
            g_SlotImages[i].gimage = NULL;
        }
    }
}

// 0x4e1570: the screen "initLoadGameSP": the banner of the mission and
// the pictures (LoadSlot_<n>, the .pcx of the saved game) of the slots
// <data><n> that have a saved game.
void initLoadGameSP(SCREENITEM *s)
{
    TEXTPRIM *t;
    int old;
    int i;
    char file[32];

    t = txt_Find("tSP_LoadGameBanner");
    memset(g_SlotImages, 0, sizeof(g_SlotImages));
    if (t && g_CurMission) {
        t->str = 0;
        t->text = g_CurMission->text ? g_CurMission->text : g_CurMission->name;
    }
    old = g_FileSource;
    g_FileSource = 1;
    for (i = 0; i < 9; i++) {
        sprintf(g_a3537c, "%s%d", s->u.cb.data, i);
        if (!button_Find(g_a3537c))
            continue;
        SaveGameName(g_Options.player_index, (char *)g_CurMission, i + 1, file);
        if (!file[0] || !file_ExistsEx(file))
            continue;
        sprintf(g_SlotImages[i].name, "LoadSlot_%d", i + 1);
        SetExtension(file, "pcx");
        strncpy(g_SlotImages[i].file, file, 15);
        g_SlotImages[i].frames = 1;
        g_SlotImages[i].flags = 0x300600;
    }
    g_FileSource = old;
    g_a35884 = -1;
}

// 0x4e16b0: the label of a slot of the saved games (LOADSLOT_LABEL: the
// slot and the time of the game). Retail does not inline it into
// SetLoadGame.
#pragma auto_inline(off)
void SlotLabel(int player, int slot, char *out)
{
    SAVEHDR hdr;
    char file[32];
    STRINGPRIM *s;
    int t;
    int h;
    int m;

    if (!out)
        return;
    *out = 0;
    s = (STRINGPRIM *)string_Find("LOADSLOT_LABEL");
    if (!s || !s->text)
        return;
    SaveGameName(player, g_9f1f62, slot, file);
    if (!ReadSaveHeader(file, &hdr))
        return;
    t = hdr.time;
    h = t / 223200;
    t -= h * 223200;
    m = t / 3720;
    t -= m * 3720;
    sprintf(out, s->text, slot, h, m, t / 62);
}
#pragma auto_inline(on)

// 0x4e17a0: the buttons of the slots of the saved games.
void SetLoadGame(BUTTONPRIM *b, int state)
{
    char name[16];
    char *p;
    int slot;

    slot = atoi(b->param1);
    if (state == 0) {
        sprintf(name, "b_LG%d", slot);
        b->unknown1e8[0] = 0;
        SlotLabel(g_Options.player_index, slot, b->unknown1e8);
        if (b->unknown1e8[0]) {
            p = strstr(b->unknown1e8, "- ");
            if (p)
                strcpy(b->unknown1e8, p + 2);
        } else {
            b->state = 3;
        }
        if (slot == g_a35884)
            b->state = 2;
    } else {
        g_a35884 = slot;
    }
}

// 0x4e1870: the button "loadgame_Start".
void loadgame_Start(BUTTONPRIM *b, int state)
{
    BUTTONPRIM *o;

    if (state == 0) {
        if (atoi(b->param1) == 1) {
            if (g_a35884 == -1)
                b->state = 3;
            else if (b->state == 3)
                b->state = 0;
        }
    } else if (g_a35884 != -1) {
        o = button_Find("bBASP_Accept");
        if (o) {
            exitLoadGameSP();
            Unknown4bf260("LoadGame_SP");
            newgame_Start(o, 1);
        }
    }
}

// 0x4e1930: the button "loadgame_image": the picture of a slot.
void loadgame_image(BUTTONPRIM *b, int state)
{
    BUTTONPRIM *o;
    int i;
    int disk;
    int st;

    i = atoi(b->param1);
    if (state == 0) {
        if (g_SlotImages[i].name[0]) {
            disk = g_File.diskFirst;
            file_SetDiskFirst(1);
            image_DrawImage(&g_SlotImages[i], b->x, b->y, 0xa8, 0x7f, 0);
            file_SetDiskFirst(disk);
        }
        o = button_Find(b->param2);
        st = b->state;
        if (st && o && o->state != 3)
            o->state = st;
    } else {
        g_a35884 = i;
    }
}

// 0x4e19e0: the button "menus_backloadout": the loadout of the mission.
void menus_backloadout(BUTTONPRIM *b, int state)
{
    if (state) {
        if (g_CurMission && g_CurMission->loadout[0]) {
            CopyString(g_Pilot->loadout[0], g_CurMission->loadout, 0x258);
            SetLoadout(g_Pilot->loadout[0]);
            Unknown4e1180(g_Pilot->loadout[0]);
        }
        menus_Backmp(b, state);
    }
}

// The callers of the two functions below are above them; retail does not
// inline them (see "The objects of cl 8799" in docs/DFBHD.md).
#pragma auto_inline(off)

// 0x4e1020: the ten buttons name0..name9 of a list of missions (kind:
// the bit of the flags of the entries; 0: none), from the entry pos.
void Unknown4e1020(int pos, char *name, int kind)
{
    int count;
    BUTTONPRIM *b;
    int i;
    STRINGPRIM *s;
    int n;
    int j;

    count = 0;
    j = 0;
    s = (STRINGPRIM *)string_Find("LOCALFILE_PREFIX");
    for (i = 0; i < 10; i++) {
        sprintf(g_a3537c, "%s%d", name, i);
        b = button_Find(g_a3537c);
        if (!b)
            return;
        n = pos + i;
        for (; j < g_NumSaves; j++) {
            if (kind && (g_Saves[j].flags & kind)) {
                if (count == n) {
                    if (g_Saves[j].valid && s && s->text)
                        strcpy(b->unknown1e8, s->text);
                    else
                        b->unknown1e8[0] = 0;
                    if (g_Saves[j].text[0])
                        strncat(b->unknown1e8, g_Saves[j].text, 0xff);
                    else
                        strncat(b->unknown1e8, g_Saves[j].desc, 0xff);
                    b->unknown2ec = n;
                    break;
                }
                count++;
            }
        }
        if (j >= g_NumSaves)
            b->unknown1e8[0] = 0;
    }
}

// 0x4e1180: the names of the weapons of the loadout (NONE for none).
void Unknown4e1180(char *loadout)
{
    STRINGPRIM *none;
    char *name;

    none = (STRINGPRIM *)string_Find("NONE");
    if (g_WpnAvail[g_LoadoutPrimary].name)
        sprintf(g_SPLoadoutPrimary, g_WpnAvail[g_LoadoutPrimary].name);
    else
        sprintf(g_SPLoadoutPrimary, none->text);
    name = g_WpnAvail[g_LoadoutSecondary].name;
    if (!name)
        name = none->text;
    sprintf(g_SPLoadoutSecondary, name);
    name = g_WpnAvail[g_LoadoutAccessory].name;
    if (name)
        sprintf(g_SPLoadoutAccessory, name);
    else
        sprintf(g_SPLoadoutAccessory, none->text);
}
#pragma auto_inline(on)
