// loadout.cpp -- the loadouts of the weapons (weapon.def: the weapons that
// the player can choose, their class, their kinds of soldier and their
// texts), the loadout of the pilot (a list of names) and the buttons of
// the loadout menu.
// Reconstructed for dfsrc from dfbhd.exe (0x45e5e0..0x45f7e0).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pilot.h"

extern "C" {
int ParseLoadout(TOKENS *t, int line);
}

// The names of the texts and of the accessory are those of menu.h (the
// menus use them).
int g_LoadoutAccessory;                                      // 0x8700a0
char *g_LoadoutNames;                                        // 0x8700a4
char g_LOAccessoryDesc[0x80];                                // 0x8700a8
int g_NumLoadouts;                                           // 0x870128
int g_LoadoutSecondary;                                      // 0x87012c
int g_Slots[60];                                             // 0x870130 (neticon.cpp)
char g_LOAccessory[0x80];                                    // 0x870220
char g_LOPrimary[0x80];                                      // 0x8702a0
char g_LOSecondaryDesc[0x80];                                // 0x870320
char g_LOPrimaryDesc[0x80];                                  // 0x8703a0
LOADOUT g_Loadouts[60];                                      // 0x870420
int g_LoadoutPrimary;                                        // 0x872040
char g_MaxSavesAvail[0x80];                                  // 0x872044
char g_LOSecondary[0x80];                                    // 0x8720c4
int g_LoadoutMenu;                                           // 0x872144
int g_LoadoutSub;                                            // 0x872148
int g_LoadoutState;                                          // 0x87214c
int g_LoadoutAction;                                         // 0x872150

// 0x45e5e0: reads weapon.def. The first loadout is "null".
void LoadLoadouts(void)
{
    memset(g_Loadouts, 0, sizeof(g_Loadouts));
    g_NumLoadouts = 1;
    strcpy(g_Loadouts[0].name, "null");
    ParseFile("weapon.def", ParseLoadout, 0x2a5a8ead);
}

// 0x45e640: a line of weapon.def. The lines of an "action" block and of
// the sub classes of a weapon are skipped.
int ParseLoadout(TOKENS *t, int line)
{
    char *key;
    int i;

    if (!t)
        return 0;
    key = t->token[0];
    switch (g_LoadoutState) {
    case 0:
        if (!_stricmp(key, "weapon")) {
            strcpy(g_Loadouts[g_NumLoadouts].name, t->token[1]);
            g_LoadoutState = 1;
            g_LoadoutAction = 0;
        }
        break;
    case 1:
        if (g_LoadoutAction) {
            if (!_stricmp(key, "END"))
                g_LoadoutAction = 0;
        } else if (!_stricmp(key, "END")) {
            if (g_LoadoutSub)
                g_LoadoutSub--;
            else if (g_Loadouts[g_NumLoadouts].subclasses)
                g_LoadoutSub = g_Loadouts[g_NumLoadouts].subclasses;
            if ((g_Loadouts[g_NumLoadouts].flags & 0x4000) && !g_MultiPlayer)
                g_Loadouts[g_NumLoadouts].classes = 0;
            g_NumLoadouts++;
            g_LoadoutState = 0;
        } else if (!_stricmp(key, "flags")) {
            for (i = 0; i < 15; i++) {
                if (!_stricmp(t->token[1], g_WeaponFlags[i].name)) {
                    g_Loadouts[g_NumLoadouts].flags |= g_WeaponFlags[i].flag;
                    break;
                }
            }
        } else if (!_stricmp(key, "action")) {
            g_LoadoutAction = 1;
        } else if (!g_LoadoutSub) {
            if (!_stricmp(key, "charfilter")) {
                if (!_stricmp(t->token[1], "cqb"))
                    g_Loadouts[g_NumLoadouts].classes |= 0x20;
                else if (!_stricmp(t->token[1], "medic"))
                    g_Loadouts[g_NumLoadouts].classes |= 0x40;
                else if (!_stricmp(t->token[1], "sniper"))
                    g_Loadouts[g_NumLoadouts].classes |= 0x80;
                else if (!_stricmp(t->token[1], "gunner"))
                    g_Loadouts[g_NumLoadouts].classes |= 0x100;
            } else if (!_stricmp(key, "loadout_selectable")) {
                g_Loadouts[g_NumLoadouts].selectable = 1;
            } else if (!_stricmp(key, "loadout_subclasses")) {
                g_Loadouts[g_NumLoadouts].subclasses = atoi(t->token[1]);
            } else if (!_stricmp(key, "loadout_menu_textid")) {
                g_Loadouts[g_NumLoadouts].text = MenuText("WepDes", t->token[1]);
            } else if (!_stricmp(key, "loadout_menu_ttdesc")) {
                strcpy(g_Loadouts[g_NumLoadouts].desc, t->token[1]);
            } else if (!_stricmp(key, "weapon_class")) {
                if (!_stricmp(t->token[1], "accessory"))
                    g_Loadouts[g_NumLoadouts].wclass = 0;
                else if (!_stricmp(t->token[1], "primary"))
                    g_Loadouts[g_NumLoadouts].wclass = 1;
                else if (!_stricmp(t->token[1], "secondary"))
                    g_Loadouts[g_NumLoadouts].wclass = 2;
                else if (!_stricmp(t->token[1], "grenade"))
                    g_Loadouts[g_NumLoadouts].wclass = 3;
            }
        }
        break;
    }
    return 0;
}

// 0x45eac0: the loadout of this name, -1 if there is none.
int FindLoadout(char *name)
{
    int i;

    for (i = 0; i < g_NumLoadouts; i++) {
        if (!_stricmp(g_Loadouts[i].name, name))
            return i;
    }
    return -1;
}

// The kind of soldier of the pilot as a bit of LOADOUT.classes (all of
// them in a multiplayer game).
static inline unsigned int ClassMask(void)
{
    int c;

    if (g_a78e8c)
        return 0xffffffff;
    c = g_Pilot->unknown14;
    if (c >= 5 && c <= 8)
        return 1 << c;
    if (c >= 9 && c <= 12)
        return 1 << (c - 4);
    return 0;
}

// 0x45eb10: the primary, the secondary and the accessory of a loadout
// (names, each ended by a 0, then a 0); the first that the pilot can
// choose of each class, or else the next one.
// The loops test found before the name (`!found && *names`).
void SetLoadout(char *loadout)
{
    unsigned int mask;
    char *names;
    int found;
    int i;
    int c;

    names = loadout;
    if (g_a78e8c) {
        mask = 0xffffffff;
    } else {
        c = g_Pilot->unknown14;
        if (c >= 5 && c <= 8)
            mask = 1 << c;
        else if (c >= 9 && c <= 12)
            mask = 1 << (c - 4);
        else
            mask = 0;
    }
    g_LoadoutPrimary = 0;
    g_LoadoutSecondary = 0;
    g_LoadoutAccessory = 0;
    found = 0;
    while (!found && *names) {
        i = FindLoadout(names);
        if (i != -1 && g_Loadouts[i].wclass == 1 && g_Loadouts[i].selectable
            && (g_Loadouts[i].classes & mask)) {
            g_LoadoutPrimary = i;
            found = 1;
        }
        names += strlen(names) + 1;
    }
    found = 0;
    while (!found && *names) {
        i = FindLoadout(names);
        if (i != -1 && g_Loadouts[i].wclass == 2 && g_Loadouts[i].selectable
            && (g_Loadouts[i].classes & mask)) {
            g_LoadoutSecondary = i;
            found = 1;
        }
        names += strlen(names) + 1;
    }
    found = 0;
    while (!found && *names) {
        i = FindLoadout(names);
        if (i != -1 && g_Loadouts[i].wclass == 0 && g_Loadouts[i].selectable
            && (g_Loadouts[i].classes & mask)) {
            g_LoadoutAccessory = i;
            found = 1;
        }
        names += strlen(names) + 1;
    }
    if (!g_LoadoutPrimary)
        NextLoadout(0, &g_LoadoutPrimary, 1, 1);
    if (!g_LoadoutSecondary)
        NextLoadout(0, &g_LoadoutSecondary, 2, 1);
    if (!g_LoadoutAccessory)
        NextLoadout(0, &g_LoadoutAccessory, 0, 1);
}

// 0x45edb0: the texts and the descriptions of the chosen weapons.
void LoadoutTexts(char *names)
{
    STRINGDATA *none;
    STRINGDATA *s;
    char *text;

    none = (STRINGDATA *)string_Find("NONE");
    text = g_Loadouts[g_LoadoutPrimary].text;
    if (!text)
        text = none->text;
    strcpy(g_LOPrimary, text);
    s = (STRINGDATA *)string_Find(g_Loadouts[g_LoadoutPrimary].desc);
    if (s)
        strcpy(g_LOPrimaryDesc, s->text);
    else
        strcpy(g_LOPrimaryDesc, g_NoText);
    text = g_Loadouts[g_LoadoutSecondary].text;
    if (!text)
        text = none->text;
    strcpy(g_LOSecondary, text);
    s = (STRINGDATA *)string_Find(g_Loadouts[g_LoadoutSecondary].desc);
    if (s)
        strcpy(g_LOSecondaryDesc, s->text);
    else
        strcpy(g_LOSecondaryDesc, g_NoText);
    text = g_Loadouts[g_LoadoutAccessory].text;
    if (!text)
        text = none->text;
    strcpy(g_LOAccessory, text);
    s = (STRINGDATA *)string_Find(g_Loadouts[g_LoadoutAccessory].desc);
    if (s)
        strcpy(g_LOAccessoryDesc, s->text);
    else
        strcpy(g_LOAccessoryDesc, g_NoText);
}

// 0x45ef90: the names of the chosen weapons and of their sub classes, and
// the grenades and the knife, each ended by a 0, then a 0.
// near: retail keeps the offset of the weapon (i * 0x78) in ebx, the
// address of the name in edx and in the slot -4 (the loop loads it from
// there), p in edx and the counter in the home slot of out. Tried:
// g_Loadouts[i].name in the strcpy and the strlen (w set before, between
// or after them), w->subclasses for the count.
void LoadoutNames(char *out)
{
    LOADOUT *w;
    char *p;
    int n;
    int i;

    i = g_LoadoutPrimary;
    w = &g_Loadouts[i];
    strcpy(out, w->name);
    p = out + strlen(w->name) + 1;
    for (n = g_Loadouts[i].subclasses; n; n--) {
        w++;
        strcpy(p, w->name);
        p += strlen(w->name) + 1;
    }
    i = g_LoadoutSecondary;
    w = &g_Loadouts[i];
    strcpy(p, w->name);
    p += strlen(w->name) + 1;
    for (n = g_Loadouts[i].subclasses; n; n--) {
        w++;
        strcpy(p, w->name);
        p += strlen(w->name) + 1;
    }
    i = g_LoadoutAccessory;
    w = &g_Loadouts[i];
    strcpy(p, w->name);
    p += strlen(w->name) + 1;
    for (n = g_Loadouts[i].subclasses; n; n--) {
        w++;
        strcpy(p, w->name);
        p += strlen(w->name) + 1;
    }
    strcpy(p, "WPN_GRENADEFB");
    p += strlen("WPN_GRENADEFB") + 1;
    strcpy(p, "WPN_GRENADEHE");
    p += strlen("WPN_GRENADEHE") + 1;
    strcpy(p, "WPN_GRENADESM");
    p += strlen("WPN_GRENADESM") + 1;
    strcpy(p, "WPN_KNIFE");
    p += strlen("WPN_KNIFE") + 1;
    *p = 0;
}

// 0x45f230: the start of the loadout menu.
void LoadoutMenuStart(void)
{
    STRINGDATA *s;

    if (g_a78f10) {
        newgame_Start(0, 1);
        g_ScreenChanged = 1;
        g_a34714 = 1;
        g_a34718 = 1;
        g_LoadoutMenu = 0;
        return;
    }
    if (g_CurMission) {
        s = (STRINGDATA *)string_Find("MAX_SAVES_AVAIL");
        if (s && s->text)
            sprintf(g_MaxSavesAvail, s->text, MISSIONSAVES(g_CurMission));
    }
    g_LoadoutNames = g_Pilot->loadout[0];
    g_LoadoutMenu = 1;
    SetLoadout(g_LoadoutNames);
    LoadoutTexts(g_LoadoutNames);
}

// 0x45f2e0: the loadout of the kind of soldier of the pilot.
void ClassLoadout(void)
{
    int c;

    c = g_Pilot->unknown14;
    if (c >= 5 && c <= 8)
        g_LoadoutNames = g_Pilot->loadout[c - 4];
    else if (c >= 9 && c <= 12)
        g_LoadoutNames = g_Pilot->loadout[c - 8];
    SetLoadout(g_LoadoutNames);
    LoadoutTexts(g_LoadoutNames);
}

// 0x45f350: chooses the weapon i: its text and description, and the
// loadout of the pilot.
// Retail bug: a weapon of class 3 (a grenade) leaves text and desc
// without a value (docs/RETAIL_BUGS.md).
void SelectLoadout(BUTTONPRIM *b, int i)
{
    LOADOUT *w;
    STRINGDATA *none;
    STRINGDATA *s;
    char *text;
    char *desc;
    char *src;

    w = &g_Loadouts[i];
    none = (STRINGDATA *)string_Find("NONE");
    switch (w->wclass) {
    case 0:
        text = g_LOAccessory;
        desc = g_LOAccessoryDesc;
        break;
    case 1:
        text = g_LOPrimary;
        desc = g_LOPrimaryDesc;
        break;
    case 2:
        text = g_LOSecondary;
        desc = g_LOSecondaryDesc;
        break;
#ifdef DFSRC_MODERN
    default:        // a grenade: no text of its own (RETAIL_BUGS.md)
        LoadoutNames(g_LoadoutNames);
        return;
#endif
    }
    src = w->text;
    if (!src)
        src = none->text;
    strcpy(text, src);
    s = (STRINGDATA *)string_Find(w->desc);
    if (s)
        strcpy(desc, s->text);
    else
        *desc = 0;
    LoadoutNames(g_LoadoutNames);
}

#pragma auto_inline(off)
// 0x45f440: the next weapon of this class (dir 1, or the one before: -1)
// that the pilot can choose.
void NextLoadout(BUTTONPRIM *b, int *sel, int wclass, int dir)
{
    unsigned int mask;
    int i;

    mask = ClassMask();
    // Retail reads *sel again in each loop (volatile gives that load).
    for (i = *sel + dir; ; i += dir) {
        if (g_Loadouts[i].wclass == wclass && g_Loadouts[i].selectable
            && (g_Loadouts[i].classes & mask)
            && (!g_a78e8c || (g_CurMission && MISSIONWEAPON(g_CurMission, i) == 1)))
            break;
        if (i < 0)
            i = g_NumLoadouts - 1;
        else if (i >= g_NumLoadouts)
            i = 0;
        if (i == *(volatile int *)sel)
            break;
    }
    *sel = i;
    SelectLoadout(b, i);
}
#pragma auto_inline(on)

// 0x45f510
void LoadoutPrimary(BUTTONPRIM *b, int dir)
{
    if (dir)
        NextLoadout(b, &g_LoadoutPrimary, 1, dir);
}

// 0x45f530
void LoadoutSecondary(BUTTONPRIM *b, int dir)
{
    if (dir)
        NextLoadout(b, &g_LoadoutSecondary, 2, dir);
}

// 0x45f550
void LoadoutItem(BUTTONPRIM *b, int dir)
{
    if (dir)
        NextLoadout(b, &g_LoadoutAccessory, 0, dir);
}

// 0x45f570: the name of the weapon of a button ('P', 'S' or 'A').
// Retail bug: another tag leaves i without a value.
void LoadoutButtonName(BUTTONPRIM *b)
{
    int i;
    char c;

    c = b->param1[0];
    if (c == 'P')
        i = g_LoadoutPrimary;
    else if (c == 'S')
        i = g_LoadoutSecondary;
    else if (c == 'A')
        i = g_LoadoutAccessory;
#ifdef DFSRC_MODERN
    else
        return;     // RETAIL_BUGS.md
#endif
    sprintf(b->image, "i%s", g_Loadouts[i].name);
}

// 0x45f5c0: the button that takes the loadout of the mission.
void LoadoutFromMission(BUTTONPRIM *b, int state)
{
    if (!state) {
        if (g_a78e8c && g_CurMission) {
            if (b->state == 3)
                b->state = 0;
        } else {
            b->state = 3;
        }
    } else if (g_CurMission->loadout[0]) {
        CopyString(g_Pilot->loadout[0], g_CurMission->loadout, 600);
        SetLoadout(g_Pilot->loadout[0]);
        LoadoutTexts(g_Pilot->loadout[0]);
    }
}

// 0x45f660: a button of the kinds of soldier.
void LoadoutClass(BUTTONPRIM *b, int state)
{
    changecharacter(b, state);
    if (state)
        ClassLoadout();
}

// 0x45f6e0: the weapons that a mission gives (1) from its list (a name, a
// 0, the value), from def, or all of them. The sub classes of a weapon
// take its value.
void LoadoutAvail(int *out, int *def, char *names)
{
    LOADOUT *w;
    char *p;
    int sub;
    int v;
    int i;

    sub = 0;
    if (names && *names) {
        for (i = 0; i < 60; i++) {
            w = &g_Loadouts[i];
            if (!sub) {
                v = 1;
                if (w->name[0]) {
                    sub = w->subclasses;
                    p = names;
                    while (*p) {
                        if (!_stricmp(p, w->name))
                            break;
                        p += strlen(p) + 2;
                    }
                    if (*p)
                        v = p[strlen(p) + 1];
                }
            } else {
                sub--;
            }
            out[i] = v;
        }
    } else if (def) {
        for (i = 0; i < 60; i++) {
            if (!sub) {
                v = def[i];
                sub = g_Loadouts[i].subclasses;
            } else {
                sub--;
            }
            out[i] = v;
        }
    } else {
        for (i = 0; i < 60; i++)
            out[i] = 1;
    }
}
