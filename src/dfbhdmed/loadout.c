/* loadout.c -- the loadouts of the weapons of the editor (weapon.def):
 * the parse of the file, the combo boxes of the weapons, the loadout
 * strings of the mission (the names of a loadout, each ended by a 0).
 * Reconstructed for dfsrc from dfbhdmed.exe (0x423b90..0x424808).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../dfbhd/nlib.h"

/* A parsed script line (tokfile.h of the game). */
typedef struct TOKENS {
    int count;
    char *token[30];
} TOKENS;
typedef int (*PARSEFN)(TOKENS *tokens, int line);

int ParseFile(char *file, PARSEFN fn, int magic);            /* 0x444ff0 */
char *textbin_Find(char *label, char *name);                   /* 0x444c60: a text of the text resource */
char *GetMed(void);                                      /* 0x425ae0: the state of the editor */
extern char g_4bd950[];                                      /* 0x4bd950: an empty string */

/* The text resource in the state of the editor. */
#define MED_TEXTS(m) (*(TEXTRES **)((m) + 0x75353c))

/* A weapon of weapon.def (0x54 bytes). */
typedef struct LOADOUT {
    char name[0x40];                    /* +0x00 */
    int selectable;                     /* +0x40 */
    int subclasses;                     /* +0x44 */
    char *text;                         /* +0x48 */
    int wclass;                         /* +0x4c: 0 accessory, 1 primary, 2 secondary, 3 grenade */
    int classes;                        /* +0x50 */
} LOADOUT;

int g_NumLoadouts;                                           /* 0x8c05880 */
LOADOUT g_Loadouts[128];                                     /* 0x8c058a0 */
int g_NumSelectable;                                         /* 0x8c082a0 */
int g_LoadoutSub = 0;                                        /* 0x567e54 */
int g_LoadoutState = 0;                                      /* 0x567e58 */
int g_LoadoutAction = 0;                                     /* 0x567e5c */
char g_LoadoutBuf[0x200];                                    /* 0x567c50 */
char g_SelectBuf[0x200];                                     /* 0x567a50 */

int ParseLoadout(TOKENS *t, int line);

/* 0x423b90: reads weapon.def. */
void LoadLoadouts(int magic)
{
    g_NumLoadouts = 0;
    g_NumSelectable = 0;
    memset(g_Loadouts, 0, sizeof(g_Loadouts));
    ParseFile("weapon.def", ParseLoadout, magic);
}

/* 0x423bd0: a line of weapon.def. The lines of an "action" block and of
 * the sub classes of a weapon are skipped. */
int ParseLoadout(TOKENS *t, int line)
{
    char *key;
    TEXTENTRY *e;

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
            g_NumLoadouts++;
            g_LoadoutState = 0;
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
            } else if (!_stricmp(key, "loadout_menu_textid")) {
                e = text_Find(MED_TEXTS(GetMed()), "WepDes", t->token[1]);
                if (e && e->text)
                    g_Loadouts[g_NumLoadouts].text = e->text;
                else
                    g_Loadouts[g_NumLoadouts].text = textbin_Find("Weapons", t->token[1]);
            } else if (!_stricmp(key, "loadout_selectable")) {
                g_Loadouts[g_NumLoadouts].selectable = 1;
                g_NumSelectable++;
            } else if (!_stricmp(key, "loadout_subclasses")) {
                g_Loadouts[g_NumLoadouts].subclasses = atoi(t->token[1]);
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

/* 0x424010: fills a combo box with the selectable weapons of a class and
 * selects the weapon of this name (else the first).
 * near: ebx and ebp are exchanged in the second loop (sel and the
 * pointer). Tried: other names and orders of the locals, an index loop,
 * a pointer in the first loop, "for (i = 0, l = g_Loadouts; ...)", a
 * second counter and a second pointer for the second loop. */
void FillLoadoutCombo(HWND combo, int wclass, char *name)
{
    LOADOUT *l;
    int i;
    int sel;
    int n;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 0; i < g_NumLoadouts; i++) {
        if (g_Loadouts[i].selectable && g_Loadouts[i].wclass == wclass) {
            n = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)g_Loadouts[i].text);
            SendMessageA(combo, CB_SETITEMDATA, n, i);
        }
    }
    sel = -1;
    if (name && *name) {
        l = g_Loadouts;
        for (i = 0; i < g_NumLoadouts; i++, l++) {
            if (!_stricmp(l->name, name)) {
                sel = SendMessageA(combo, CB_FINDSTRINGEXACT, 0, (LPARAM)l->text);
                SendMessageA(combo, CB_SETCURSEL, sel, 0);
            }
        }
    }
    if (sel == -1)
        SendMessageA(combo, CB_SETCURSEL, 0, 0);
}

/* 0x4240f0: the loadout of this name, -1 if there is none. */
int FindLoadout(char *name)
{
    int i;

    for (i = 0; i < g_NumLoadouts; i++) {
        if (!_stricmp(g_Loadouts[i].name, name))
            return i;
    }
    return -1;
}

/* 0x424130: the loadout string of a primary, a secondary and an
 * accessory: each name and the names of its sub classes (the weapons
 * that follow it), then the grenades and the knife. The length (with
 * the last 0) goes to size. */
char *MakeLoadout(char *primary, char *secondary, char *accessory, short *size)
{
    char *p;
    LOADOUT *l;
    int i;
    int n;

    i = FindLoadout(primary);
    strcpy(g_LoadoutBuf, primary);
    p = g_LoadoutBuf + strlen(primary) + 1;
    n = g_Loadouts[i].subclasses;
    if (n) {
        l = &g_Loadouts[i];
        for (; n; n--) {
            l++;
            strcpy(p, l->name);
            p += strlen(l->name) + 1;
        }
    }
    i = FindLoadout(secondary);
    strcpy(p, secondary);
    p += strlen(secondary) + 1;
    n = g_Loadouts[i].subclasses;
    if (n) {
        l = &g_Loadouts[i];
        for (; n; n--) {
            l++;
            strcpy(p, l->name);
            p += strlen(l->name) + 1;
        }
    }
    i = FindLoadout(accessory);
    strcpy(p, accessory);
    p += strlen(accessory) + 1;
    n = g_Loadouts[i].subclasses;
    if (n) {
        l = &g_Loadouts[i];
        for (; n; n--) {
            l++;
            strcpy(p, l->name);
            p += strlen(l->name) + 1;
        }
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
    if (size)
        *size = p - g_LoadoutBuf + 1;
    return g_LoadoutBuf;
}

/* 0x424430: the string of the selectable weapons: each name and its
 * state (a byte). An empty string when all states are 1. */
char *MakeSelectable(int *states, short *size)
{
    char *p;
    int n;
    int i;

    n = 0;
    p = g_SelectBuf;
    for (i = 0; i < g_NumLoadouts; i++, states++) {
        if (g_Loadouts[i].selectable) {
            strcpy(p, g_Loadouts[i].name);
            p += strlen(g_Loadouts[i].name) + 1;
            *p++ = (char)*states;
            if (*states != 1)
                n++;
        }
    }
    *p = 0;
    if (!n) {
        g_SelectBuf[0] = 0;
        if (size)
            *size = 0;
    } else if (size) {
        *size = p - g_SelectBuf + 1;
    }
    return g_SelectBuf;
}

/* 0x424510: shows the selectable weapon number sel in the static text
 * and its state (off, on, armory only) in the combo box. */
void ShowSelectable(int sel, int state, HWND text, HWND combo)
{
    int i;
    int n;
    int count;

    n = -1;
    if (sel >= 0 && sel < g_NumSelectable) {
        for (i = 0; i < g_NumLoadouts; i++) {
            if (g_Loadouts[i].selectable) {
                n++;
                if (n == sel)
                    break;
            }
        }
        if (n != sel)
            return;
        EnableWindow(text, 1);
        SendMessageA(text, WM_SETTEXT, 0, (LPARAM)g_Loadouts[i].text);
        EnableWindow(combo, 1);
        SendMessageA(combo, CB_RESETCONTENT, 0, 0);
        n = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Dialog Message", "ALWAYS_OFF"));
        SendMessageA(combo, CB_SETITEMDATA, n, 0);
        n = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Dialog Message", "ALWAYS_ON"));
        SendMessageA(combo, CB_SETITEMDATA, n, 1);
        n = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Dialog Message", "ARMORY_ONLY"));
        SendMessageA(combo, CB_SETITEMDATA, n, 2);
        count = SendMessageA(combo, CB_GETCOUNT, 0, 0);
        for (i = 0; i < count; i++) {
            if (state == SendMessageA(combo, CB_GETITEMDATA, i, 0))
                SendMessageA(combo, CB_SETCURSEL, i, 0);
        }
    } else {
        EnableWindow(text, 0);
        SendMessageA(text, WM_SETTEXT, 0, (LPARAM)g_4bd950);
        EnableWindow(combo, 0);
        SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    }
}

/* 0x424690: hides the controls of the team and of the weather (of the
 * dialog 103). */
void HideTeamControls(HWND dlg)
{
    ShowWindow(GetDlgItem(dlg, 1005), SW_HIDE);
    ShowWindow(GetDlgItem(dlg, 1026), SW_HIDE);
    ShowWindow(GetDlgItem(dlg, 1029), SW_HIDE);
    ShowWindow(GetDlgItem(dlg, 1027), SW_HIDE);
    ShowWindow(GetDlgItem(dlg, 1028), SW_HIDE);
    ShowWindow(GetDlgItem(dlg, 1024), SW_HIDE);
    ShowWindow(GetDlgItem(dlg, 1031), SW_HIDE);
    ShowWindow(GetDlgItem(dlg, 1025), SW_HIDE);
    ShowWindow(GetDlgItem(dlg, 1030), SW_HIDE);
    ShowWindow(GetDlgItem(dlg, 1157), SW_HIDE);
    ShowWindow(GetDlgItem(dlg, 1156), SW_HIDE);
    ShowWindow(GetDlgItem(dlg, 1159), SW_HIDE);
    ShowWindow(GetDlgItem(dlg, 1160), SW_HIDE);
}

/* 0x424750: enables and shows the controls of the rates (of the
 * dialog 102). */
void ShowRateControls(HWND dlg)
{
    EnableWindow(GetDlgItem(dlg, 1259), 1);
    EnableWindow(GetDlgItem(dlg, 1258), 1);
    EnableWindow(GetDlgItem(dlg, 1257), 1);
    EnableWindow(GetDlgItem(dlg, 1256), 1);
    EnableWindow(GetDlgItem(dlg, 1029), 1);
    EnableWindow(GetDlgItem(dlg, 1023), 1);
    ShowWindow(GetDlgItem(dlg, 1259), SW_SHOW);
    ShowWindow(GetDlgItem(dlg, 1258), SW_SHOW);
    ShowWindow(GetDlgItem(dlg, 1257), SW_SHOW);
    ShowWindow(GetDlgItem(dlg, 1256), SW_SHOW);
    ShowWindow(GetDlgItem(dlg, 1029), SW_SHOW);
    ShowWindow(GetDlgItem(dlg, 1023), SW_SHOW);
}
