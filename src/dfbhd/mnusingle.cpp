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

extern int g_LoadoutMenu;                                    // 0x872144 (loadout.cpp)
extern char *g_LoadoutNames;                                 // 0x8700a4 (loadout.cpp)
extern char g_9f1f62[];                                      // 0x9f1f62
extern struct PFF *g_Pffs[];                                // 0x95b7f4 (main.cpp)
#define g_95b804 (g_Pffs[4])                                // 0x95b804, exp1.pff: Team Sabre
extern short g_9f246e;                                       // 0x9f246e
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_Replay;                                         // 0x9f2190
extern int g_9f2194;                                         // 0x9f2194
extern int g_MaxPlayers;                                     // 0x9f2198
extern int g_9f21a0;                                         // 0x9f21a0
extern int g_GameType;                                       // 0x9f21a4
extern int g_MissionsOver;                                   // 0x9f52bc
extern int g_a3f5b8;                                         // 0xa3f5b8
extern "C" struct FILESTATE g_File;                          // 0xf65680 (file.c)
#define g_FileSource (*(int *)((char *)&g_File + 0x14))      // 0xf65694, g_File.diskFirst
extern "C" void SetExtension(char *name, char *ext);         // 0x4c5f90 (tokfile.cpp)
extern int g_9f1fc4;                                         // 0x9f1fc4

// The globals of this file (.bss 0xa35800..0xa78f18). g_a78f10 has C
// linkage: pilot.h declares it in its extern "C" block.
int g_a35800;                                                // 0xa35800 (menu.h)
char g_SPLoadoutSecondary[0x80];                             // 0xa35804
int g_a35884;                                                // 0xa35884
IMAGEPRIM g_SlotImages[9];                                   // 0xa35888
int g_a35fb4;                                                // 0xa35fb4
CAMPAIGN g_Campaigns[128];                                   // 0xa35fb8
int g_a3f5b8;                                                // 0xa3f5b8 (the next global is at 0xa3f5fc)
int g_a3f5fc;                                                // 0xa3f5fc
char g_SPLoadoutPrimary[0x80];                               // 0xa3f600
SAVEGAME *g_CurMission;                                      // 0xa3f680 (the next global is at 0xa3f688)
SAVEGAME g_Saves[128];                                       // 0xa3f688
int g_a78e88;                                                // 0xa78e88
int g_a78e8c;                                                // 0xa78e8c
char g_SPLoadoutAccessory[0x80];                             // 0xa78e90
int g_a78f10;                                                // 0xa78f10 (pilot.h: C linkage)
int g_a78f14;                                                // 0xa78f14, in a block of MisList.txt
extern "C" int CountSaves(int slot, char *name);             // 0x4720e0 (mission.cpp)

extern "C" {
int HasExtension(char *name, char *ext);                     // 0x4c5e90 (tokfile.cpp)
int ReadMapHeader(char *name, void *h);                      // 0x416b10 (items.cpp)
int ReadPackMapHeader(char *name, void *h);                  // 0x416bb0 (items.cpp)
int ReadMapHeaderBlocks(char *name, void *h, void *block1, void *block2);     // 0x416c20 (items.cpp)
int ReadPackMapHeaderBlocks(char *name, void *h, void *block1, void *block2); // 0x416cf0 (items.cpp)
}
extern int g_NumPffs;                                        // 0x63b698 (main.cpp)

// The fields of the header of a map file (items.cpp's MAPHEADER, 0x268
// bytes) that the list of the missions reads.
#define MAPHDR_NAME(h) ((h) + 0x004)
#define MAPHDR_FLAGS(h) (*(unsigned int *)((h) + 0x088))
#define MAPHDR_BRIEF(h) ((h) + 0x128)

// 0x4df180: the list of the missions (g_Saves) for the game types in mask:
// the maps of the packs, then the maps (*.bms) of the disk. The title and
// the briefing come from the text file of the map (<map>.bin), else from
// the header of the map. Returns the count.
int ListMissions(unsigned int mask)
{
    int n;
    int i;
    int j;
    PFF *pff;
    HANDLE h;
    char *p;
    STRINGPRIM *none;
    TEXTENTRY *e;
    char hdr[0x268];
    WIN32_FIND_DATA fd;

    memset(g_Saves, 0, sizeof(g_Saves));
    n = 0;
    for (i = 0; i < g_NumPffs; i++) {
        pff = file_GetPff(i);
        if (!pff)
            continue;
        for (j = 0; j < (int)pff->hdr.count; j++) {
            if (!HasExtension(((PFFENTRY *)pff->entries)[j].name, ".bms"))
                continue;
            ReadMapHeader(((PFFENTRY *)pff->entries)[j].name, hdr);
            if (!(mask & MAPHDR_FLAGS(hdr)))
                continue;
            strncpy(g_Saves[n].name, ((PFFENTRY *)pff->entries)[j].name, 0x104);
            g_Saves[n].valid = 0;
            strcpy(g_Saves[n].desc, g_Saves[n].name);
            SetExtension(g_Saves[n].desc, "bin");
            if (pff_Exists(g_Saves[n].desc, pff))
                g_Saves[n].image = text_Load(g_Saves[n].desc, 0x2000);
            if (g_Saves[n].image) {
                e = text_Find((TEXTRES *)g_Saves[n].image, "Info", "TITLE");
                if (e && e->text) {
                    strcpy(g_Saves[n].text, e->text);
                } else {
                    p = strchr(g_Saves[n].desc, '.');
                    if (p)
                        *p = 0;
                    g_Saves[n].text[0] = 0;
                }
                e = text_Find((TEXTRES *)g_Saves[n].image, "Info", "BRIEFING");
                if (e && e->text) {
                    g_Saves[n].brief2 = e->text;
                } else {
                    none = (STRINGPRIM *)string_Find("NO_BRIEFING");
                    if (none && none->text)
                        g_Saves[n].brief2 = none->text;
                }
            } else {
                if (MAPHDR_NAME(hdr)[0]) {
                    strncpy(g_Saves[n].desc, MAPHDR_NAME(hdr), 0xff);
                } else {
                    p = strchr(g_Saves[n].desc, '.');
                    if (p)
                        *p = 0;
                    g_Saves[n].text[0] = 0;
                }
                none = (STRINGPRIM *)string_Find("NO_BRIEFING");
                if (none && none->text)
                    g_Saves[n].brief2 = none->text;
            }
            n++;
        }
    }
    h = FindFirstFile("*.bms", &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            ReadPackMapHeader(fd.cFileName, hdr);
            if (mask & MAPHDR_FLAGS(hdr)) {
                strncpy(g_Saves[n].name, fd.cFileName, 0x104);
                g_Saves[n].valid = 1;
                strcpy(g_Saves[n].desc, g_Saves[n].name);
                SetExtension(g_Saves[n].desc, "bin");
                if (file_Exists(g_Saves[n].desc))
                    g_Saves[n].image = text_Load(g_Saves[n].desc, 0x2000);
                if (g_Saves[n].image) {
                    e = text_Find((TEXTRES *)g_Saves[n].image, "Info", "TITLE");
                    if (e && e->text) {
                        strcpy(g_Saves[n].text, e->text);
                    } else {
                        p = strchr(g_Saves[n].desc, '.');
                        if (p)
                            *p = 0;
                        g_Saves[n].text[0] = 0;
                    }
                    e = text_Find((TEXTRES *)g_Saves[n].image, "Info", "BRIEFING");
                    if (e && e->text) {
                        g_Saves[n].brief2 = e->text;
                    } else {
                        none = (STRINGPRIM *)string_Find("NO_BRIEFING");
                        if (none && none->text)
                            g_Saves[n].brief2 = none->text;
                    }
                } else {
                    if (MAPHDR_NAME(hdr)[0]) {
                        strncpy(g_Saves[n].desc, MAPHDR_NAME(hdr), 0xff);
                    } else {
                        p = strchr(g_Saves[n].desc, '.');
                        if (p)
                            *p = 0;
                        g_Saves[n].text[0] = 0;
                    }
                    if (MAPHDR_BRIEF(hdr)[0]) {
                        strncpy(g_Saves[n].brief, MAPHDR_BRIEF(hdr), 0xff);
                    } else {
                        none = (STRINGPRIM *)string_Find("NO_BRIEFING");
                        if (none && none->text)
                            g_Saves[n].brief2 = none->text;
                    }
                }
                n++;
                }
        } while (FindNextFile(h, &fd));
        FindClose(h);
    }
    return n;
}

// 0x4df630 (near: registers: retail has the scroll bar in eax, first in
// edx and last in ecx; we edx, ecx, eax. Tried: last = first + items, n = 0
// first, a local for the scroll bar, other names, an early return): the names of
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
        for (i = 0; i < g_NumLoadouts; i++) {
            if (g_Loadouts[i].selectable) {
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
                    txt_SetBuffer(name, g_Loadouts[i].text, strlen(g_Loadouts[i].text),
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
// pilot CS_SUPERFUZZY)? Not inlined into initnewgame (the inline budget).
#pragma auto_inline(off)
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
#pragma auto_inline(on)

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

// 0x4dfca0: a button of the list of the missions (PARAM1 is the line, pos
// the first line of the list, kind the flag of the missions of the list:
// 1 the instant actions, 2 the missions of the campaign of the pilot).
// State 0 shows the mission of the line, else it is chosen.
void SetMission(BUTTONPRIM *b, int state, int *pos, int kind)
{
    SAVEGAME *s;
    int n;
    int i;
    int count;

    n = atoi(b->param1) + *pos;
    count = 0;
    for (i = 0; i < g_NumSaves; i++) {
        if (!kind || (g_Saves[i].flags & kind)
                && (g_Pilot->campaign == SAVECAMPAIGN(&g_Saves[i]) || (g_Saves[i].flags & 1))) {
            if (count == n) {
                s = &g_Saves[i];
                goto found;
            }
            count++;
        }
    }
    s = 0;
found:
    if (!state && b) {
        if (s && s->name[0] && !(s->flags & 0x80000000)) {
            if (strlen(s->text))
                strcpy(b->unknown1e8, s->text);
            else
                strcpy(b->unknown1e8, s->name);
            if (s != g_CurMission) {
                if (b->state == 2)
                    b->state = 0;
            } else if (g_a3f5b8) {
                b->state = 2;
            } else {
                b->state = 1;
            }
            return;
        }
        b->state = 3;
        b->str = 0;
        strcpy(b->unknown1e8, g_NoText);
        strcpy(b->string, g_NoText);
        return;
    }
    if (s && s != g_CurMission) {
        if (kind == 2)
            MissionHover(b, 2, &g_a3f5fc, kind);
        else if (kind == 1)
            MissionHover(b, 2, &g_a35800, kind);
    }
    g_a3f5b8 = 1;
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

// 0x4e0010 (near: esi and edi change places in the search loop, 9
// instructions; SetMission has the same loop and is identical. Tried:
// the operands of the tests, a local copy of kind): the hover of a button of the list of the missions (as
// SetMission): the mission of the line becomes the current mission, its
// briefing goes into the text PARAM2, its loadout to the pilot. Retail
// bug: in state 0 it reads the name of the mission without a test of the
// pointer (docs/RETAIL_BUGS.md).
void MissionHover(BUTTONPRIM *b, int state, int *pos, int kind)
{
    SAVEGAME *s;
    TEXTPRIM *t;
    SCROLLPRIM *sc;
    char *text;
    int n;
    int i;
    int count;
    int camp;
    int fit;
    int lines;

    n = atoi(b->param1) + *pos;
    count = 0;
    for (i = 0; i < g_NumSaves; i++) {
        if (!kind || (g_Saves[i].flags & kind)
                && (g_Pilot->campaign == SAVECAMPAIGN(&g_Saves[i]) || (g_Saves[i].flags & 1))) {
            if (count == n) {
                s = &g_Saves[i];
                goto found;
            }
            count++;
        }
    }
    s = 0;
found:
    if (!state) {
#ifdef DFSRC_MODERN
        if (!s || !s->name[0])  // no mission on the line (RETAIL_BUGS.md)
#else
        if (!s->name[0])
#endif
            b->state = 3;
        return;
    }
    if (state == 1 && g_a3f5b8)
        return;
    if (s == g_CurMission || !s || !s->name[0])
        return;
    t = txt_Find(b->param2);
    if (!t)
        return;
    if (!t->fnt) {
        t->fnt = font_Find(t->font);
        if (!t->fnt)
            return;
    }
    text = s->brief[0] ? s->brief : s->brief2;
    txt_SetBuffer(b->param2, text, strlen(text), menus_TextDone, menus_TextDone);
    strcpy(g_9f1f62, s->name);
    g_9f1fc4 = s->valid;
    g_CurMission = s;
    camp = SAVECAMPAIGN(g_CurMission);
    if (camp > 0) {
        g_Pilot->campaign = camp;
        if (g_Pilot->campaign > g_Pilot->numCampaigns)
            g_Pilot->campaign = 1;
        if (g_Pilot->campaign <= 0)
            g_Pilot->campaign = 1;
    }
    sc = scroll_Find(g_a34850);
    if (sc) {
        t->skip = 0;
        font_Lines(t->text, t->fnt, t->w, t->h, t->scale, &fit, &lines);
        sc->items = fit;
        sc->max = lines;
        scroll_Select(sc->name, lines);
        sc->pos = 0;
        g_a3484c = 0;
    }
    if (g_CurMission && g_CurMission->loadout[0]) {
        CopyString(g_Pilot->loadout[0], g_CurMission->loadout, 0x258);
        SetLoadout(g_Pilot->loadout[0]);
        Unknown4e1180(g_Pilot->loadout[0]);
    }
    g_a35fb4 = CountSaves(g_Options.player_index, g_CurMission->name);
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
        g_LoadoutMenu = 0;
        SavePlayers();
        menus_StopSound();
        SetGameOptions();
        g_9f246e = 0;
        g_Multiplayer = 0;
        g_Replay = 1;
        g_9f2194 = 1;
        g_MaxPlayers = 1;
        g_9f21a0 = 1;
        g_GameType = 2;
        g_MissionsOver = 0;
        Unknown4b8fb0();
        if (!g_Multiplayer)
            ApplyServerOptions();
        screen_Close(g_Menus.rec[g_Menus.top].next);
        SetGameMenu(g_GameLoopRec.name);
        g_Menus.unknown = 1;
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

// 0x4e05f0 (near: retail pushes ebx and esi after the test of t, we push
// esi before it and ebx in the block of FLAGS): a line of MisList.txt (the parser of ParseFile): the blocks
// "BEGIN MISSION" .. "END" of the campaigns and their fields.
int ParseMisList(TOKENS *t)
{
    char *w;
    int i;

    if (!t)
        return 0;
    w = t->token[0];
    switch (g_a78f14) {
    case 0:
        if (!_stricmp(w, "BEGIN") && !_stricmp(t->token[1], "MISSION"))
            g_a78f14 = 1;
        break;
    case 1:
        if (!_stricmp(w, "END")) {
            g_a78e88++;
            g_a78f14 = 0;
            return 0;
        }
        if (!_stricmp(w, "FILENAME")) {
            strcpy(g_Campaigns[g_a78e88].name, t->token[1]);
            return 0;
        }
        if (!_stricmp(w, "CAMPAIGN")) {
            g_Campaigns[g_a78e88].num = atoi(t->token[1]);
            return 0;
        }
        if (!_stricmp(w, "MISSION")) {
            g_Campaigns[g_a78e88].needed = atoi(t->token[1]);
            return 0;
        }
        if (!_stricmp(w, "FLAGS")) {
            for (i = 1; i < t->count; i++) {
                if (!_stricmp(t->token[i], "FINAL_MIS"))
                    g_Campaigns[g_a78e88].flags |= 4;
                if (!_stricmp(t->token[i], "FINAL_CAMP"))
                    g_Campaigns[g_a78e88].flags |= 0xc;
                if (!_stricmp(t->token[i], "INSTANT_ACTION"))
                    g_Campaigns[g_a78e88].flags |= 1;
                if (!_stricmp(t->token[i], "ALWAYS_AVAILABLE"))
                    g_Campaigns[g_a78e88].flags |= 0x10;
                if (!_stricmp(t->token[i], "CHECKPOINT"))
                    g_Campaigns[g_a78e88].flags |= 0x20;
                if (!_stricmp(t->token[i], "PLAY_BINK"))
                    g_Campaigns[g_a78e88].flags |= 0x40;
            }
            return 0;
        }
        if (!_stricmp(w, "PARAM1"))
            strcpy(g_Campaigns[g_a78e88].param1, t->token[1]);
        break;
    }
    return 0;
}

// Has the pilot played the mission needed of the campaign num to its end?
#define MISSIONDONE(r, c, m) \
    ((r)->used == (c) && (r)->unknown01 == (m) && (r)->unknown02 > (r)->unknown03)

// near (15 bytes less). Wave 4: g_Saves[n], g_Campaigns[idx] and the
// records of the pilot are indexed (no pointer locals); the campaigns are
// a `for` loop; one `locked` label. Left: (1) the pointer of the records
// is at +3 in retail (`lea 0xd7(%ecx)`), at +1 here; the order of the
// tests in MISSIONDONE and an inline function do not give it. (2) Retail
// loads the campaign and the mission of the save into edi at each turn
// (`mov -0x410(%ebx),%edi; cmp %edi,%ecx`), ours compares with memory.
// (3) After FindClose retail loads n into edi and returns it from a
// second epilogue; its zero register is esi. (4) In the first loop
// retail loads the flags before hdr[0x22a].
// 0x4e08d0: the list of the missions (g_Saves): the maps (*.bms) of the
// disk that are not of a type in mask, then the missions of the campaigns
// of MisList.txt that are in the packs, with their state for the pilot
// (1: open, 2: closed, 0x80000000: the mission before it is not done).
// Returns the count.
int ListCampaignMissions(int mask)
{
    int n;
    HANDLE h;
    int super;
    int i;
    PFF *pff;
    int idx;
    int maxnum;
    int done;
    int j;
    int k;
    char *dot;
    STRINGPRIM *none;
    TEXTENTRY *e;
    char block[0x258];
    WIN32_FIND_DATA fd;
    char hdr[0x268];

    memset(g_Saves, 0, sizeof(g_Saves));
    n = 0;
    maxnum = -1;
    h = FindFirstFile("*.bms", &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            block[0] = 0;
            ReadPackMapHeaderBlocks(fd.cFileName, hdr, g_Saves[n].loadout, block);
            if (mask & MAPHDR_FLAGS(hdr))
                continue;
            strncpy(g_Saves[n].name, fd.cFileName, 0x104);
            g_Saves[n].unknown518 = *(short *)(hdr + 0x242);
            LoadoutAvail((int *)(g_Saves[n].loadout + 0x100), 0, block);
            *(int *)(g_Saves[n].unknown728 + 0) = (unsigned char)hdr[0x22a];
            g_Saves[n].flags |= 1;
            g_Saves[n].valid = 1;
            *(int *)(g_Saves[n].unknown728 + 4) = (unsigned char)hdr[0x22b];
            strcpy(g_Saves[n].desc, g_Saves[n].name);
            SetExtension(g_Saves[n].desc, "bin");
            if (file_Exists(g_Saves[n].desc))
                g_Saves[n].image = text_Load(g_Saves[n].desc, 0x2000);
            if (g_Saves[n].image) {
                e = text_Find((TEXTRES *)g_Saves[n].image, "Info", "TITLE");
                if (e && e->text) {
                    strcpy(g_Saves[n].text, e->text);
                } else {
                    dot = strchr(g_Saves[n].desc, '.');
                    if (dot)
                        *dot = 0;
                    g_Saves[n].text[0] = 0;
                }
                e = text_Find((TEXTRES *)g_Saves[n].image, "Info", "BRIEFING");
                if (e && e->text) {
                    g_Saves[n].brief2 = e->text;
                } else {
                    none = (STRINGPRIM *)string_Find("NO_BRIEFING");
                    if (none && none->text)
                        g_Saves[n].brief2 = none->text;
                }
            } else {
                if (MAPHDR_NAME(hdr)[0]) {
                    strncpy(g_Saves[n].desc, MAPHDR_NAME(hdr), 0xff);
                } else {
                    dot = strchr(g_Saves[n].desc, '.');
                    if (dot)
                        *dot = 0;
                    g_Saves[n].text[0] = 0;
                }
                if (MAPHDR_BRIEF(hdr)[0]) {
                    strncpy(g_Saves[n].brief, MAPHDR_BRIEF(hdr), 0xff);
                } else {
                    none = (STRINGPRIM *)string_Find("NO_BRIEFING");
                    if (none && none->text)
                        g_Saves[n].brief2 = none->text;
                }
            }
            n++;
        } while (FindNextFile(h, &fd));
        FindClose(h);
    }
    g_a78e88 = 0;
    ParseFile("MisList.txt", (PARSEFN)ParseMisList, 0x2a5a8ead);
    if (!g_a78e88)
        return n;
    super = 0;
    if (!_stricmp(g_Pilot->name, *GetText(g_GameText, "Menu", "CS_SUPERFUZZY")))
        super = 1;
    for (i = 0; i < g_NumPffs; i++) {
        pff = file_GetPff(i);
        if (!pff)
            continue;
        for (idx = 0; g_Campaigns[idx].name[0]; idx++) {
            if (g_Campaigns[idx].num > maxnum)
                maxnum = g_Campaigns[idx].num;
            if (pff_Exists(g_Campaigns[idx].name, pff)) {
                block[0] = 0;
                ReadMapHeaderBlocks(g_Campaigns[idx].name, hdr, g_Saves[n].loadout, block);
                strncpy(g_Saves[n].name, g_Campaigns[idx].name, 0x20);
                g_Saves[n].unknown518 = *(short *)(hdr + 0x242);
                LoadoutAvail((int *)(g_Saves[n].loadout + 0x100), 0, block);
                *(int *)(g_Saves[n].unknown728 + 0) = (unsigned char)hdr[0x22a];
                SAVECAMPAIGN(&g_Saves[n]) = g_Campaigns[idx].num;
                *(int *)(g_Saves[n].unknown728 + 4) = (unsigned char)hdr[0x22b];
                *(int *)(g_Saves[n].name + 0x108) = g_Campaigns[idx].needed;
                g_Saves[n].flags = g_Campaigns[idx].flags;
                g_Saves[n].valid = 0;
                strcpy(g_Saves[n].unknown110, g_Campaigns[idx].param1);
                done = 0;
                for (j = 0; j < 128; j++)
                    if (MISSIONDONE(&PLAYERMISSIONS(g_Pilot)[j], SAVECAMPAIGN(&g_Saves[n]), *(int *)(g_Saves[n].name + 0x108))) {
                        done = 1;
                        break;
                    }
                if (super || done)
                    g_Saves[n].flags |= 1;
                if (!(g_Saves[n].flags & 1)) {
                    g_Saves[n].flags |= 2;
                    if (*(int *)(g_Saves[n].name + 0x108) != 1 && !(g_Campaigns[idx].flags & 0x10)) {
                        if (g_Campaigns[idx].flags & 0x20) {
                            for (k = idx - 1; k >= 0; k--) {
                                if (g_Campaigns[k].num != maxnum || (g_Campaigns[k].flags & 0x20))
                                    break;
                                done = 0;
                                for (j = 0; j < 128; j++)
                                    if (MISSIONDONE(&PLAYERMISSIONS(g_Pilot)[j], g_Campaigns[k].num, g_Campaigns[k].needed)) {
                                        done = 1;
                                        break;
                                    }
                                if (!done)
                                    goto locked;
                            }
                        } else {
                            done = 0;
                            for (j = 0; j < 128; j++)
                                if (MISSIONDONE(&PLAYERMISSIONS(g_Pilot)[j], SAVECAMPAIGN(&g_Saves[n]), *(int *)(g_Saves[n].name + 0x108) - 1)) {
                                    done = 1;
                                    break;
                                }
                            if (!done) {
locked:
                                g_Saves[n].flags |= 0x80000000;
                            }
                        }
                    }
                }
                strcpy(g_Saves[n].desc, g_Saves[n].name);
                SetExtension(g_Saves[n].desc, "bin");
                if (pff_Exists(g_Saves[n].desc, pff))
                    g_Saves[n].image = text_Load(g_Saves[n].desc, 0x2000);
                if (g_Saves[n].image) {
                    e = text_Find((TEXTRES *)g_Saves[n].image, "Info", "TITLE");
                    if (e && e->text) {
                        strcpy(g_Saves[n].text, e->text);
                    } else {
                        dot = strchr(g_Saves[n].desc, '.');
                        if (dot)
                            *dot = 0;
                        g_Saves[n].text[0] = 0;
                    }
                    e = text_Find((TEXTRES *)g_Saves[n].image, "Info", "BRIEFING");
                    if (e && e->text) {
                        g_Saves[n].brief2 = e->text;
                    } else {
                        none = (STRINGPRIM *)string_Find("NO_BRIEFING");
                        if (none && none->text)
                            g_Saves[n].brief2 = none->text;
                    }
                } else {
                    dot = strchr(g_Saves[n].desc, '.');
                    if (dot)
                        *dot = 0;
                    g_Saves[n].text[0] = 0;
                    none = (STRINGPRIM *)string_Find("NO_BRIEFING");
                    if (none && none->text)
                        g_Saves[n].brief2 = none->text;
                }
                n++;
                }
        }
    }
    return n;
}

// 0x4e1220: the screen "initnewgame": the list of the missions (of the
// names in its data, or of SELECT_MISSION), the saved games, the loadout
// of the pilot and the campaigns that it may play; the first time that
// all the campaigns are open, the credits and the movie of the end.
void initnewgame(SCREENITEM *s)
{
    char *p, *text;
    char list[64];
    int max, i;

    g_a34718 = g_Menus.top;
    if (g_a78f10)
        g_a78f10 = 0;
    g_a78e8c = 1;
    g_a35fb4 = 0;
    g_a35884 = -1;
    g_NumSaves = ListCampaignMissions(0xfe800000);
    if (CampaignsOpen() && !g_Pilot->unknown3544) {
        g_Pilot->unknown3544 = 1;
        SavePlayers();
        if (g_Pilot->unknown23f0) {
            ScreenGoto("Credits");
            PlayMovie("dfbhdo.BIK");
            g_ScreenChanged = 1;
            return;
        }
    }
    if (g_LoadoutMenu) {
        g_LoadoutMenu = 0;
        if (g_CurMission) {
            g_a35fb4 = CountSaves(g_Options.player_index, g_CurMission->name);
            text = g_CurMission->brief[0] ? g_CurMission->brief : g_CurMission->brief2;
            txt_SetBuffer("tSP_MisBrief", text, strlen(text), menus_TextDone, menus_TextDone);
        }
    } else {
        g_CurMission = 0;
        g_a3f5b8 = 0;
        text = string_Find("SELECT_MISSION");
        if (text && (text = ((STRINGPRIM *)text)->text) != 0)
            txt_SetBuffer("tSP_MisBrief", text, strlen(text), menus_TextDone, menus_TextDone);
        g_a35800 = 0;
        g_a3f5fc = 0;
        strcpy(list, s->u.cb.data);
        p = strtok(list, ",");
        if (p)
            Unknown4e1020(0, p, 2);
        p = strtok(0, ",");
        if (p)
            Unknown4e1020(0, p, 1);
        g_9f1f62[0] = 0;
    }
    g_LoadoutNames = g_Pilot->loadout[0];
    SetLoadout(g_LoadoutNames);
    Unknown4e1180(g_Pilot->loadout[0]);
    g_a03394 = g_NumSaves;
    max = 1;
    for (i = 0; i < g_a78e88; i++) {
        if (g_Campaigns[i].num > max)
            max = g_Campaigns[i].num;
    }
    if (g_95b804)
        g_Pilot->numCampaigns = max;
    else
        g_Pilot->numCampaigns = 1;
    if (g_Pilot->campaign > g_Pilot->numCampaigns)
        g_Pilot->campaign = 1;
    if (g_Pilot->campaign <= 0)
        g_Pilot->campaign = 1;
}

// 0x4e14a0: the screen "uninitnewgame": the pictures of the missions.
void uninitnewgame(void)
{
    int i;

    for (i = 0; i < g_NumSaves; i++) {
        if (g_Saves[i].image) {
            fmem_Free(g_Saves[i].image);
            g_Saves[i].image = NULL;
            g_Saves[i].brief2 = 0;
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
        SaveFileName(g_Options.player_index, (char *)g_CurMission, i + 1, file);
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
    SaveFileName(player, g_9f1f62, slot, file);
    if (!Unknown43c150(file, &hdr))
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
            MenuBack("LoadGame_SP");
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

// near: in the third block retail computes the index in ecx and loads
// none->text into edx; ours uses eax and ecx. Tried: the form of the
// first block, a pointer to the weapon, a second local, an index local,
// a ternary, "!= NULL", the else first.
// 0x4e1180: the names of the weapons of the loadout (NONE for none).
// near: in the third block retail calculates the index into ecx (ours:
// in eax) and loads the text of NONE into edx (ours: ecx). Tried in wave
// 6, all with the same code: a second name local, the assignment in the
// test, an early return, a pointer to the entry, a local for the index,
// `name = none->text` in the else block, the text of NONE in a local
// before the test (other code). The form of the second block (one
// sprintf) gives one call.
void Unknown4e1180(char *loadout)
{
    STRINGPRIM *none;
    char *name;

    none = (STRINGPRIM *)string_Find("NONE");
    if (g_Loadouts[g_LoadoutPrimary].text)
        sprintf(g_SPLoadoutPrimary, g_Loadouts[g_LoadoutPrimary].text);
    else
        sprintf(g_SPLoadoutPrimary, none->text);
    name = g_Loadouts[g_LoadoutSecondary].text;
    if (!name)
        name = none->text;
    sprintf(g_SPLoadoutSecondary, name);
    name = g_Loadouts[g_LoadoutAccessory].text;
    if (name)
        sprintf(g_SPLoadoutAccessory, name);
    else
        sprintf(g_SPLoadoutAccessory, none->text);
}
#pragma auto_inline(on)
