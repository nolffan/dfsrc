/*
 * dialogs.c: dialog procedures of the mission editor (0x40f170..0x41616c).
 * The area triggers, the groups, the events with their triggers and
 * actions, the layers, the about box, the briefing, the group rotation,
 * the terrain tiles.
 */
#include <windows.h>

#ifndef WM_MOUSEWHEEL
#define WM_MOUSEWHEEL 0x20a
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* the texts (textbin.c) */
char *textbin_Find(const char *section, const char *key); /* 0x444c60 */

/* the main window of the editor (the value of GetMed) */
typedef struct MedApp {
    char pad0[0x18];
    HINSTANCE hInstance;                /* +0x18 */
    int pad1c;
    HWND hwndMap;                       /* +0x20: the 2D map */
    char pad24[0x7c - 0x24];
    int tileSize;                       /* +0x7c: the size of a tile picture */
    char pad80[0x758670 - 0x80];
    int modified[3];                    /* +0x758670: one for each document */
    char pad75867c[0x76cb78 - 0x75867c];
    struct MedTileSet *tileSets[3];     /* +0x76cb78: one for each document */
    char pad76cb84[0x76ccac - 0x76cb84];
    struct MedBitmap {
        int data[11];
    } tileFrames[2];                    /* +0x76ccac: normal and selected */
} MedApp;

/* an area trigger of a mission */
typedef struct MedArea {
    char name[0x100];
    unsigned int flags;                 /* 1: mission area, 2: (0x491) */
    int color;
    char pad108[0x30];
} MedArea;                              /* 0x138 */

/* a group of a mission */
typedef struct MedGroup {
    char name[0x100];
    unsigned int flags;
    int pad104;
    int resource;                       /* +0x108: 0 = none */
    int size;                           /* +0x10c */
} MedGroup;                             /* 0x110 */

/* an item (an object) of a mission */
typedef struct MedItem {
    int type;                           /* 0x177d: a marker */
    int ssn;                            /* +0x4: the number of the item */
    int kind;                           /* +0x8: the class of the item (0x65: terrain tile) */
    int x;                              /* +0xc */
    int z;                              /* +0x10 */
    int pad14;
    int angle;                          /* +0x18: degrees */
    char pad1c[0x24 - 0x1c];
    int f24;                            /* +0x24 */
    char pad28[0x44 - 0x28];
    int group;                          /* +0x44 */
    int f48;                            /* +0x48 */
    int area;                           /* +0x4c: the area trigger of a marker */
    char pad50[0x74 - 0x50];
    int f74;                            /* +0x74 */
    int f78;                            /* +0x78 */
    int f7c;                            /* +0x7c */
    int pad80;
    int f84;                            /* +0x84 */
    int f88;                            /* +0x88 */
    int f8c;                            /* +0x8c */
    char pad90[0xcb - 0x90];
    signed char blink[2];               /* +0xcb: the blink groups */
    char padcd[0xd8 - 0xcd];
    int def;                            /* +0xd8: the index of the definition */
    int padDc;
    int fe0;                            /* +0xe0: the tile layer of a terrain tile */
    char pade4[0x108 - 0xe4];
    int tile;                           /* +0x108: the tile of a terrain tile */
    char pad10c[0x128 - 0x10c];
    int tileIndex;                      /* +0x128: the tile index of a terrain tile */
    char pad12c[0x16c - 0x12c];
    int event;                          /* +0x16c: the event of an event item (0x1775) */
    int pad170;
    int f174;                           /* +0x174 */
    int pad178;
} MedItem;                              /* 0x17c */

/* a trigger or an action of an event */
typedef struct MedCond {
    unsigned int flags;                 /* trigger: 1 false, 2 or, 4 xor */
    int type;
    int sub;                            /* trigger: the condition; action: the subtype */
    int values[4];
    int pad1c;
} MedCond;                              /* 0x20 */

/* an event of a mission */
typedef struct MedEvent {
    char name[0x40];
    unsigned int flags;                 /* 1 reset after, 2 pre mission, 4 post mission */
    int delay;                          /* +0x44 */
    int count;                          /* +0x48 */
    int numTriggers;                    /* +0x4c */
    int numActions;                     /* +0x50 */
    MedCond triggers[20];               /* +0x54 */
    MedCond actions[20];                /* +0x2d4 */
    int pad554[2];
} MedEvent;                             /* 0x55c */

/* a wav file list of a mission */
typedef struct MedWavList {
    char desc[0x100];
    char file[0x28];                    /* +0x100 */
} MedWavList;                           /* 0x128 */

/* a layer of a mission */
typedef struct MedLayer {
    char name[0x100];
    int color;                          /* +0x100 */
} MedLayer;                             /* 0x104 */

/* an open mission document */
typedef struct MedDoc {
    char pad0[0x4c4];
    unsigned int hiddenLayers;          /* +0x4c4: one bit for each layer */
    int defaultLayer;                   /* +0x4c8 */
    char pad4cc[0x4d4 - 0x4cc];
    int blueWaypoints[8];               /* +0x4d4: the WPN numbers of team blue */
    int redWaypoints[8];                /* +0x4f4: the WPN numbers of team red */
    char pad514[0x15c137c - 0x514];
    int numItems;                       /* +0x15c137c */
    MedItem items[8096];                /* +0x15c1380 */
    int numSelected;                    /* +0x18b0500 */
    int selected[(0x18e8984 - 0x18b0504) / 4]; /* +0x18b0504: the selected items */
    MedGroup groups[64];                /* +0x18e8984 */
    int numEvents;                      /* +0x18ecd84 */
    MedEvent events[256];               /* +0x18ecd88 */
    int pad1942988;
    MedWavList wavLists[32];            /* +0x194298c */
    MedLayer layers[32];                /* +0x1944e8c */
    MedArea areas[100];                 /* +0x1946f0c */
    char pad194e8ec[0x194f928 - 0x194e8ec];
    char briefing[0x100];               /* +0x194f928 */
    char pad194fa28[0x1951ec8 - 0x194fa28];
} MedDoc;                               /* 0x1951ec8 */

extern MedDoc g_38a25a0[3];             /* 0x38a25a0: the documents */
extern int g_849833c;                   /* 0x849833c: the current document */

#define DOC (g_38a25a0[g_849833c])

MedApp *GetMed(void);               /* 0x425ae0 */
void SaveTextFile2(HWND hDlg, MedDoc *doc); /* 0x41c6d0: print the area triggers */
void MedSelectItem(MedDoc *doc, int item); /* 0x43d280: select an item */
void SaveTextFile1(HWND hDlg, MedDoc *doc); /* 0x41c570: print the groups */
int IsItemVisible(MedDoc *doc, int item);  /* 0x419820: an item that can be selected */

/* ------------------------------------------------------------------ */
/* The area triggers (dialog EDITAREATRIGGERS) */

#define IDC_AREA_SELECTMARKERS  0x48f
#define IDC_AREA_PRINT          0x48e
#define IDC_AREA_FLAG2          0x491
#define IDC_AREA_COLOR          0x492
#define IDC_AREA_NAME           0x493
#define IDC_AREA_DESCLABEL      0x494
#define IDC_AREA_LIST           0x496
#define IDC_AREA_MISSION        0x497

int g_4bd940;                           /* 0x4bd940: the area trigger of the dialog */
int g_4bd8cc;                           /* 0x4bd8cc: 1 while the dialog sets its controls */

static __inline void SaveArea(HWND hDlg)
{
    char text[300];
    MedArea *area = &DOC.areas[g_4bd940];

    GetDlgItemTextA(hDlg, IDC_AREA_NAME, text, 250);
    strcpy(area->name, text);
    area->color = SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_GETCURSEL, 0, 0);
    area->flags = 0;
    if (IsDlgButtonChecked(hDlg, IDC_AREA_MISSION) == 1)
        area->flags |= 1;
    if (IsDlgButtonChecked(hDlg, IDC_AREA_FLAG2) == 1)
        area->flags |= 2;
}

/* 0x40f170 */
/* near: the jumps of the failed HIWORD tests of IDC_AREA_NAME and
   IDC_AREA_COLOR go to the return of IDCANCEL in retail, to the return of
   their own case here. Tried: early returns, break with a return after the
   inner switch, goto to a label after the EndDialog of IDCANCEL. With
   break in IDC_AREA_NAME and IDC_AREA_COLOR, `default: return FALSE;` in
   the inner switch and `return TRUE;` after it, the jumps are correct, but
   the default of the outer switch then gets its own return block. */
BOOL CALLBACK AreaTriggersDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char line[256];
    int i;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_AREA_PRINT:
            SaveTextFile2(hDlg, &DOC);
            return TRUE;
        case IDCANCEL:
            SaveArea(hDlg);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDOK:
            GetMed()->modified[g_849833c] = 1;
            SaveArea(hDlg);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_AREA_SELECTMARKERS:
            SaveArea(hDlg);
            for (i = 0; i < DOC.numItems; i++) {
                if (DOC.items[i].type == 0x177d && DOC.items[i].area == g_4bd940)
                    MedSelectItem(&DOC, i);
            }
            InvalidateRect(GetMed()->hwndMap, NULL, FALSE);
            UpdateWindow(GetMed()->hwndMap);
            return TRUE;
        case IDC_AREA_LIST:
            if (!g_4bd8cc)
                SaveArea(hDlg);
            else
                g_4bd8cc = 0;
            g_4bd940 = SendMessageA(GetDlgItem(hDlg, IDC_AREA_LIST), LB_GETCURSEL, 0, 0) + 1;
            SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_SETCURSEL, DOC.areas[g_4bd940].color, 0);
            CheckDlgButton(hDlg, IDC_AREA_MISSION, DOC.areas[g_4bd940].flags & 1);
            CheckDlgButton(hDlg, IDC_AREA_FLAG2, (DOC.areas[g_4bd940].flags >> 1) & 1);
            SetWindowTextA(GetDlgItem(hDlg, IDC_AREA_NAME), DOC.areas[g_4bd940].name);
            return TRUE;
        case IDC_AREA_NAME:
            if (HIWORD(wParam) == EN_CHANGE && !g_4bd8cc) {
                SaveArea(hDlg);
                SendDlgItemMessageA(hDlg, IDC_AREA_LIST, LB_DELETESTRING, g_4bd940 - 1, 0);
                sprintf(line, "%2i - %s", g_4bd940, DOC.areas[g_4bd940].name);
                SendDlgItemMessageA(hDlg, IDC_AREA_LIST, LB_INSERTSTRING, g_4bd940 - 1, (LPARAM)line);
                SendDlgItemMessageA(hDlg, IDC_AREA_LIST, LB_SETCURSEL, g_4bd940 - 1, 0);
            }
            return TRUE;
        case IDC_AREA_COLOR:
            if (HIWORD(wParam) == CBN_SELCHANGE && !g_4bd8cc) {
                SaveArea(hDlg);
                InvalidateRect(GetMed()->hwndMap, NULL, FALSE);
                UpdateWindow(GetMed()->hwndMap);
            }
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        SetWindowTextA(hDlg, textbin_Find("Dialog Message", "AREA_TRIGGERS"));
        SetDlgItemTextA(hDlg, IDC_AREA_DESCLABEL, textbin_Find("Dialog Message", "DESCRIPTION"));
        SetDlgItemTextA(hDlg, 0x3e8, textbin_Find("Dialog Message", "COLOR"));
        SetDlgItemTextA(hDlg, IDC_AREA_MISSION, textbin_Find("Dialog Message", "MISSION_AREA"));
        SetDlgItemTextA(hDlg, IDC_AREA_SELECTMARKERS, textbin_Find("Dialog Message", "SELECT_MARKERS"));
        SetDlgItemTextA(hDlg, IDC_AREA_PRINT, textbin_Find("Dialog Message", "PRINT_LIST"));
        SetDlgItemTextA(hDlg, IDOK, textbin_Find("Dialog Message", "OK"));
        for (i = 1; i < 100; i++) {
            sprintf(line, "%2i - %s", i, DOC.areas[i].name);
            SendMessageA(GetDlgItem(hDlg, IDC_AREA_LIST), LB_ADDSTRING, 0, (LPARAM)line);
        }
        SendMessageA(GetDlgItem(hDlg, IDC_AREA_LIST), LB_SETCURSEL, 0, 0);
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "ORANGE"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "BLACK"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "YELLOW"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "RED"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "GREEN"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "BLUE"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "GRAY"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "LTGRAY"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "PURPLE"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "CYAN"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "BROWN"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "AQUA"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "INDIGO"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "TAN"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "TEAL"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "DARKRED"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "WHITE"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_SETCURSEL, 0, 0);
        g_4bd940 = 1;
        g_4bd8cc = 1;
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* The groups (dialog EDITGROUPS) */

#define IDC_GROUP_DESCLABEL     0x4a9
#define IDC_GROUP_LIST          0x11f8
#define IDC_GROUP_NAME          0x11f9
#define IDC_GROUP_SIZE          0x11fa
#define IDC_GROUP_SELECT        0x11fb
#define IDC_GROUP_RESOURCE      0x11fd
#define IDC_GROUP_FLAG1         0x11fe
#define IDC_GROUP_FLAG2         0x11ff
#define IDC_GROUP_PRINT         0x1200

int g_4bd91c;                           /* 0x4bd91c: the group of the dialog */
int g_4bd904;                           /* 0x4bd904: 1 while the dialog sets its controls */

static __inline void SaveGroup(HWND hDlg)
{
    char text[300];
    MedGroup *group = &DOC.groups[g_4bd91c];

    GetDlgItemTextA(hDlg, IDC_GROUP_NAME, text, 250);
    strcpy(group->name, text);
    group->resource = SendMessageA(GetDlgItem(hDlg, IDC_GROUP_RESOURCE), CB_GETCURSEL, 0, 0);
    if (IsDlgButtonChecked(hDlg, IDC_GROUP_FLAG1) == 1)
        group->flags |= 1;
    else
        group->flags &= ~1;
    if (IsDlgButtonChecked(hDlg, IDC_GROUP_FLAG2) == 1)
        group->flags |= 2;
    else
        group->flags &= ~2;
}

/* 0x40fca0 */
BOOL CALLBACK GroupsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char line[256];
    int i;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_GROUP_LIST:
            if (!g_4bd904)
                SaveGroup(hDlg);
            else
                g_4bd904 = 0;
            g_4bd91c = SendMessageA(GetDlgItem(hDlg, IDC_GROUP_LIST), LB_GETCURSEL, 0, 0) + 1;
            sprintf(line, textbin_Find("Dialog Message", "SIZE"), DOC.groups[g_4bd91c].size);
            SetWindowTextA(GetDlgItem(hDlg, IDC_GROUP_SIZE), line);
            SendMessageA(GetDlgItem(hDlg, IDC_GROUP_RESOURCE), CB_SETCURSEL, DOC.groups[g_4bd91c].resource, 0);
            CheckDlgButton(hDlg, IDC_GROUP_FLAG1, DOC.groups[g_4bd91c].flags & 1);
            CheckDlgButton(hDlg, IDC_GROUP_FLAG2, (DOC.groups[g_4bd91c].flags >> 1) & 1);
            SetWindowTextA(GetDlgItem(hDlg, IDC_GROUP_NAME), DOC.groups[g_4bd91c].name);
            return TRUE;
        case IDOK:
            GetMed()->modified[g_849833c] = 1;
            SaveGroup(hDlg);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            SaveGroup(hDlg);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_GROUP_NAME:
            if (HIWORD(wParam) == EN_CHANGE && !g_4bd904) {
                SaveGroup(hDlg);
                SendDlgItemMessageA(hDlg, IDC_GROUP_LIST, LB_DELETESTRING, g_4bd91c - 1, 0);
                sprintf(line, "%2i - %s", g_4bd91c, DOC.groups[g_4bd91c].name);
                SendDlgItemMessageA(hDlg, IDC_GROUP_LIST, LB_INSERTSTRING, g_4bd91c - 1, (LPARAM)line);
                SendDlgItemMessageA(hDlg, IDC_GROUP_LIST, LB_SETCURSEL, g_4bd91c - 1, 0);
            }
            return TRUE;
        case IDC_GROUP_PRINT:
            SaveTextFile1(hDlg, &DOC);
            return TRUE;
        case IDC_GROUP_SELECT:
            for (i = 0; i < DOC.numItems; i++) {
                if (DOC.items[i].group == g_4bd91c && IsItemVisible(&DOC, i))
                    MedSelectItem(&DOC, i);
            }
            InvalidateRect(GetMed()->hwndMap, NULL, FALSE);
            UpdateWindow(GetMed()->hwndMap);
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        SetWindowTextA(hDlg, textbin_Find("Dialog Message", "GROUPS"));
        SetDlgItemTextA(hDlg, IDC_GROUP_DESCLABEL, textbin_Find("Dialog Message", "DESCRIPTION"));
        SetDlgItemTextA(hDlg, IDC_GROUP_SELECT, textbin_Find("Dialog Message", "SELECT_MEMBERS"));
        SetDlgItemTextA(hDlg, IDC_GROUP_PRINT, textbin_Find("Dialog Message", "PRINT_LIST"));
        SetDlgItemTextA(hDlg, IDOK, textbin_Find("Dialog Message", "OK"));
        for (i = 1; i < 64; i++) {
            sprintf(line, "%2i - %s", i, DOC.groups[i].name);
            SendMessageA(GetDlgItem(hDlg, IDC_GROUP_LIST), LB_ADDSTRING, 0, (LPARAM)line);
        }
        SendMessageA(GetDlgItem(hDlg, IDC_GROUP_LIST), LB_SETCURSEL, 0, 1);
        SendMessageA(GetDlgItem(hDlg, IDC_GROUP_RESOURCE), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Med Resources", "NONE"));
        for (i = 1; i < 64; i++) {
            sprintf(line, "%2i - %s", i, DOC.groups[i].name);
            SendMessageA(GetDlgItem(hDlg, IDC_GROUP_RESOURCE), CB_ADDSTRING, 0, (LPARAM)line);
        }
        g_4bd91c = 1;
        g_4bd904 = 1;
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* A trigger of an event (dialog EVENTTRIGGERS) */


/* a type of trigger or of action, with the list of its conditions */
typedef struct MedCondType {
    int type;                           /* -1 ends the table */
    int *subs;                          /* -1 ends the list */
} MedCondType;

extern MedCondType g_4ab718[];          /* 0x4ab718: the trigger types */
extern MedCond *g_8c0a208;              /* 0x8c0a208: the trigger of the dialog */
extern int g_8c0a20c;                   /* 0x8c0a20c: 1 when the trigger dialog was cancelled */

void med_4312a0(char **labels, int *values, int type, int cond, int *enable); /* 0x4312a0 */
void med_434fd0(HWND hDlg, MedCond *trigger, int *values); /* 0x434fd0 */
char *med_4323e0(int type);             /* 0x4323e0: the name of a trigger type */
char *med_432d40(int type, int cond);   /* 0x432d40: the name of a trigger condition */
void SelectComboData(HWND hCombo, int data); /* 0x43eae0: select the entry with this data */

#define IDC_TRIG_TYPE           0x10cc
#define IDC_TRIG_COND           0x10cd
#define IDC_TRIG_TRUE           0x10ce
#define IDC_TRIG_FALSE          0x10cf
#define IDC_TRIG_LABEL1         0x10d0
#define IDC_TRIG_LABEL2         0x10d1
#define IDC_TRIG_LABEL3         0x10d2
#define IDC_TRIG_LABEL4         0x10d3
#define IDC_TRIG_VALUE1         0x10d4
#define IDC_TRIG_VALUE2         0x10d5
#define IDC_TRIG_VALUE3         0x10d6
#define IDC_TRIG_VALUE4         0x10d7
#define IDC_TRIG_AND            0x10d8
#define IDC_TRIG_OR             0x10d9
#define IDC_TRIG_XOR            0x10da

int g_4bd918;                           /* 0x4bd918: the trigger type of the dialog */
int g_4bd8c8;                           /* 0x4bd8c8: the trigger condition of the dialog */

static __inline int GetComboData(HWND hDlg, int id)
{
    int sel = SendMessageA(GetDlgItem(hDlg, id), CB_GETCURSEL, 0, 0);

    return SendMessageA(GetDlgItem(hDlg, id), CB_GETITEMDATA, sel, 0);
}

/* 0x410520 */
BOOL CALLBACK EventTriggerDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char *labels[4];
    int values[4];
    int enable;
    int *subs;
    int sel;
    int i;
    HWND hCombo;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDCANCEL:
            g_8c0a20c = 1;
            EndDialog(hDlg, 0);
            return TRUE;
        case IDOK:
            GetMed()->modified[g_849833c] = 1;
            g_8c0a208->type = GetComboData(hDlg, IDC_TRIG_TYPE);
            g_8c0a208->sub = GetComboData(hDlg, IDC_TRIG_COND);
            if (IsDlgButtonChecked(hDlg, IDC_TRIG_TRUE) == 1)
                g_8c0a208->flags &= ~1;
            else
                g_8c0a208->flags |= 1;
            g_8c0a208->values[0] = GetComboData(hDlg, IDC_TRIG_VALUE1);
            g_8c0a208->values[1] = GetComboData(hDlg, IDC_TRIG_VALUE2);
            g_8c0a208->values[2] = GetComboData(hDlg, IDC_TRIG_VALUE3);
            g_8c0a208->values[3] = GetComboData(hDlg, IDC_TRIG_VALUE4);
            if (IsDlgButtonChecked(hDlg, IDC_TRIG_OR) == 1)
                g_8c0a208->flags |= 2;
            else
                g_8c0a208->flags &= ~2;
            if (IsDlgButtonChecked(hDlg, IDC_TRIG_XOR) == 1)
                g_8c0a208->flags |= 4;
            else
                g_8c0a208->flags &= ~4;
            g_8c0a20c = 0;
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_TRIG_TYPE:
            sel = GetComboData(hDlg, IDC_TRIG_TYPE);
            if (sel == g_4bd918)
                break;
            g_4bd918 = sel;
            g_4bd8c8 = 0;
            med_4312a0(labels, values, sel, 0, &enable);
            med_434fd0(hDlg, g_8c0a208, values);
            SetDlgItemTextA(hDlg, IDC_TRIG_LABEL1, labels[0]);
            SetDlgItemTextA(hDlg, IDC_TRIG_LABEL2, labels[1]);
            SetDlgItemTextA(hDlg, IDC_TRIG_LABEL3, labels[2]);
            SetDlgItemTextA(hDlg, IDC_TRIG_LABEL4, labels[3]);
            for (i = 0; g_4ab718[i].type != -1; i++) {
                if (g_4ab718[i].type == g_4bd918) {
                    subs = g_4ab718[i].subs;
                    break;
                }
            }
            hCombo = GetDlgItem(hDlg, IDC_TRIG_COND);
            EnableWindow(hCombo, enable);
            SendMessageA(hCombo, CB_RESETCONTENT, 0, 0);
            for (; *subs != -1; subs++) {
                sel = SendMessageA(hCombo, CB_ADDSTRING, 0, (LPARAM)med_432d40(g_4bd918, *subs));
                SendMessageA(hCombo, CB_SETITEMDATA, sel, *subs);
            }
            SelectComboData(hCombo, g_4bd8c8);
            break;
        case IDC_TRIG_COND:
            sel = GetComboData(hDlg, IDC_TRIG_COND);
            if (sel == g_4bd8c8)
                break;
            g_4bd8c8 = sel;
            med_4312a0(labels, values, g_4bd918, sel, &enable);
            med_434fd0(hDlg, g_8c0a208, values);
            SetDlgItemTextA(hDlg, IDC_TRIG_LABEL1, labels[0]);
            SetDlgItemTextA(hDlg, IDC_TRIG_LABEL2, labels[1]);
            SetDlgItemTextA(hDlg, IDC_TRIG_LABEL3, labels[2]);
            SetDlgItemTextA(hDlg, IDC_TRIG_LABEL4, labels[3]);
            EnableWindow(GetDlgItem(hDlg, IDC_TRIG_COND), enable);
            break;
        }
        break;
    case WM_INITDIALOG:
        SetWindowTextA(hDlg, textbin_Find("Dialog Message", "EVENT_TRIGGER"));
        SetDlgItemTextA(hDlg, 0x4ac, textbin_Find("Dialog Message", "TRIGGER_TYPE"));
        SetDlgItemTextA(hDlg, 0x4ad, textbin_Find("Dialog Message", "TRIGGER_CONDITION"));
        SetDlgItemTextA(hDlg, 0x4ab, textbin_Find("Dialog Message", "TRIGGER_IF"));
        SetDlgItemTextA(hDlg, IDC_TRIG_TRUE, textbin_Find("Dialog Message", "TRUE"));
        SetDlgItemTextA(hDlg, IDC_TRIG_FALSE, textbin_Find("Dialog Message", "FALSE"));
        SetDlgItemTextA(hDlg, 0x4ae, textbin_Find("Dialog Message", "TRIGGER_VARIABLES"));
        SetDlgItemTextA(hDlg, 0x4af, textbin_Find("Dialog Message", "LOGIC"));
        SetDlgItemTextA(hDlg, IDC_TRIG_AND, textbin_Find("Dialog Message", "AND"));
        SetDlgItemTextA(hDlg, IDC_TRIG_XOR, textbin_Find("Dialog Message", "XOR"));
        SetDlgItemTextA(hDlg, IDC_TRIG_OR, textbin_Find("Dialog Message", "OR"));
        SetDlgItemTextA(hDlg, IDCANCEL, textbin_Find("Dialog Message", "CANCEL"));
        SetDlgItemTextA(hDlg, IDOK, textbin_Find("Dialog Message", "OK"));
        SetWindowLongA(GetDlgItem(hDlg, IDC_TRIG_XOR), GWL_STYLE,
            GetWindowLongA(GetDlgItem(hDlg, IDC_TRIG_XOR), GWL_STYLE) & ~WS_VISIBLE);
        g_4bd918 = g_8c0a208->type;
        g_4bd8c8 = g_8c0a208->sub;
        hCombo = GetDlgItem(hDlg, IDC_TRIG_TYPE);
        SendMessageA(hCombo, CB_RESETCONTENT, 0, 0);
        subs = g_4ab718[0].subs;
        for (i = 0; g_4ab718[i].type != -1; i++) {
            sel = SendMessageA(hCombo, CB_ADDSTRING, 0, (LPARAM)med_4323e0(g_4ab718[i].type));
            SendMessageA(hCombo, CB_SETITEMDATA, sel, g_4ab718[i].type);
            if (g_4ab718[i].type == g_4bd918)
                subs = g_4ab718[i].subs;
        }
        SelectComboData(hCombo, g_4bd918);
        hCombo = GetDlgItem(hDlg, IDC_TRIG_COND);
        SendMessageA(hCombo, CB_RESETCONTENT, 0, 0);
        for (; *subs != -1; subs++) {
            sel = SendMessageA(hCombo, CB_ADDSTRING, 0, (LPARAM)med_432d40(g_4bd918, *subs));
            SendMessageA(hCombo, CB_SETITEMDATA, sel, *subs);
        }
        SelectComboData(hCombo, g_4bd8c8);
        if (g_8c0a208->flags & 1)
            CheckRadioButton(hDlg, IDC_TRIG_TRUE, IDC_TRIG_FALSE, IDC_TRIG_FALSE);
        else
            CheckRadioButton(hDlg, IDC_TRIG_TRUE, IDC_TRIG_FALSE, IDC_TRIG_TRUE);
        med_4312a0(labels, values, g_4bd918, g_4bd8c8, &enable);
        med_434fd0(hDlg, g_8c0a208, values);
        SetDlgItemTextA(hDlg, IDC_TRIG_LABEL1, labels[0]);
        SetDlgItemTextA(hDlg, IDC_TRIG_LABEL2, labels[1]);
        SetDlgItemTextA(hDlg, IDC_TRIG_LABEL3, labels[2]);
        SetDlgItemTextA(hDlg, IDC_TRIG_LABEL4, labels[3]);
        if (g_8c0a208->flags & 2)
            CheckRadioButton(hDlg, IDC_TRIG_AND, IDC_TRIG_XOR, IDC_TRIG_OR);
        else if (g_8c0a208->flags & 4)
            CheckRadioButton(hDlg, IDC_TRIG_AND, IDC_TRIG_XOR, IDC_TRIG_XOR);
        else
            CheckRadioButton(hDlg, IDC_TRIG_AND, IDC_TRIG_XOR, IDC_TRIG_AND);
        hCombo = GetDlgItem(hDlg, IDC_TRIG_COND);
        EnableWindow(hCombo, enable);
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* An action of an event (dialog EVENTACTIONS) */

extern MedCondType g_4ab808[];          /* 0x4ab808: the action types */
extern MedCond *g_8c09c58;              /* 0x8c09c58: the action of the dialog */
extern int g_8c09c5c;                   /* 0x8c09c5c: 1 when the action dialog was cancelled */

void med_431a70(char **labels, int *values, MedCond *action, int *enable); /* 0x431a70 */
void med_434e90(HWND hDlg, MedCond *action, int *values); /* 0x434e90 */
char *med_4324c0(int type);             /* 0x4324c0: the name of an action type */
char *med_432940(int type, int sub);    /* 0x432940: the name of an action subtype */
void med_435620(HWND hCombo);           /* 0x435620 */
void med_4361b0(HWND hCombo);           /* 0x4361b0 */

#define IDC_ACT_TYPE            0x1130
#define IDC_ACT_LABEL1          0x1131
#define IDC_ACT_LABEL2          0x1132
#define IDC_ACT_LABEL3          0x1133
#define IDC_ACT_LABEL4          0x1134
#define IDC_ACT_VALUE1          0x1135
#define IDC_ACT_VALUE2          0x1136
#define IDC_ACT_VALUE3          0x1137
#define IDC_ACT_VALUE4          0x1138
#define IDC_ACT_SUB             0x1139

MedCond g_4bd8e0;                       /* 0x4bd8e0: the action before the dialog */

/* 0x410d30 */
BOOL CALLBACK EventActionDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char *labels[4];
    int values[4];
    int enable;
    int *subs;
    int sel;
    int value;
    int i;
    HWND hCombo;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDCANCEL:
            *g_8c09c58 = g_4bd8e0;
            g_8c09c5c = 1;
            EndDialog(hDlg, 0);
            return TRUE;
        case IDOK:
            GetMed()->modified[g_849833c] = 1;
            g_8c09c58->type = GetComboData(hDlg, IDC_ACT_TYPE);
            g_8c09c58->sub = GetComboData(hDlg, IDC_ACT_SUB);
            g_8c09c58->values[0] = GetComboData(hDlg, IDC_ACT_VALUE1);
            g_8c09c58->values[1] = GetComboData(hDlg, IDC_ACT_VALUE2);
            g_8c09c58->values[2] = GetComboData(hDlg, IDC_ACT_VALUE3);
            g_8c09c58->values[3] = GetComboData(hDlg, IDC_ACT_VALUE4);
            g_8c09c5c = 0;
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_ACT_TYPE:
            sel = GetComboData(hDlg, IDC_ACT_TYPE);
            if (sel == g_8c09c58->type)
                break;
            g_8c09c58->type = sel;
            g_8c09c58->sub = 0;
            med_431a70(labels, values, g_8c09c58, &enable);
            med_434e90(hDlg, g_8c09c58, values);
            SetDlgItemTextA(hDlg, IDC_ACT_LABEL1, labels[0]);
            SetDlgItemTextA(hDlg, IDC_ACT_LABEL2, labels[1]);
            SetDlgItemTextA(hDlg, IDC_ACT_LABEL3, labels[2]);
            SetDlgItemTextA(hDlg, IDC_ACT_LABEL4, labels[3]);
            for (i = 0; g_4ab808[i].type != -1; i++) {
                if (g_4ab808[i].type == g_8c09c58->type) {
                    subs = g_4ab808[i].subs;
                    break;
                }
            }
            hCombo = GetDlgItem(hDlg, IDC_ACT_SUB);
            SendMessageA(hCombo, CB_RESETCONTENT, 0, 0);
            for (; *subs != -1; subs++) {
                sel = SendMessageA(hCombo, CB_ADDSTRING, 0, (LPARAM)med_432940(g_8c09c58->type, *subs));
                SendMessageA(hCombo, CB_SETITEMDATA, sel, *subs);
            }
            SelectComboData(hCombo, g_8c09c58->sub);
            EnableWindow(hCombo, enable);
            break;
        case IDC_ACT_SUB:
            sel = GetComboData(hDlg, IDC_ACT_SUB);
            if (sel == g_8c09c58->sub)
                break;
            g_8c09c58->sub = sel;
            med_431a70(labels, values, g_8c09c58, &enable);
            med_434e90(hDlg, g_8c09c58, values);
            SetDlgItemTextA(hDlg, IDC_ACT_LABEL1, labels[0]);
            SetDlgItemTextA(hDlg, IDC_ACT_LABEL2, labels[1]);
            SetDlgItemTextA(hDlg, IDC_ACT_LABEL3, labels[2]);
            SetDlgItemTextA(hDlg, IDC_ACT_LABEL4, labels[3]);
            break;
        case IDC_ACT_VALUE2:
            if (HIWORD(wParam) != CBN_SELCHANGE)
                break;
            hCombo = GetDlgItem(hDlg, IDC_ACT_TYPE);
            sel = SendMessageA(hCombo, CB_GETCURSEL, 0, 0);
            sel = SendMessageA(hCombo, CB_GETITEMDATA, sel, 0);
            if (sel == 1 || sel == 0x13) {
                hCombo = GetDlgItem(hDlg, IDC_ACT_VALUE2);
                sel = SendMessageA(hCombo, CB_GETCURSEL, 0, 0);
                value = SendMessageA(hCombo, CB_GETITEMDATA, sel, 0);
                hCombo = GetDlgItem(hDlg, IDC_ACT_VALUE3);
                if (value == 0x7d)
                    med_435620(hCombo);
                else
                    med_4361b0(hCombo);
                SelectComboData(hCombo, g_8c09c58->values[2]);
            }
            break;
        }
        break;
    case WM_INITDIALOG:
        SetWindowTextA(hDlg, textbin_Find("Dialog Message", "EVENT_ACTION"));
        SetDlgItemTextA(hDlg, 0x113a, textbin_Find("Dialog Message", "ACTION_TYPE"));
        SetDlgItemTextA(hDlg, 0x113b, textbin_Find("Dialog Message", "ACTION_SUBTYPE"));
        SetDlgItemTextA(hDlg, 0x113c, textbin_Find("Dialog Message", "ACTION_VARIABLES"));
        SetDlgItemTextA(hDlg, IDCANCEL, textbin_Find("Dialog Message", "CANCEL"));
        SetDlgItemTextA(hDlg, IDOK, textbin_Find("Dialog Message", "OK"));
        g_4bd8e0 = *g_8c09c58;
        hCombo = GetDlgItem(hDlg, IDC_ACT_TYPE);
        SendMessageA(hCombo, CB_RESETCONTENT, 0, 0);
        subs = g_4ab808[0].subs;
        for (i = 0; g_4ab808[i].type != -1; i++) {
            sel = SendMessageA(hCombo, CB_ADDSTRING, 0, (LPARAM)med_4324c0(g_4ab808[i].type));
            SendMessageA(hCombo, CB_SETITEMDATA, sel, g_4ab808[i].type);
            if (g_4ab808[i].type == g_8c09c58->type)
                subs = g_4ab808[i].subs;
        }
        SelectComboData(hCombo, g_8c09c58->type);
        hCombo = GetDlgItem(hDlg, IDC_ACT_SUB);
        SendMessageA(hCombo, CB_RESETCONTENT, 0, 0);
        for (; *subs != -1; subs++) {
            sel = SendMessageA(hCombo, CB_ADDSTRING, 0, (LPARAM)med_432940(g_8c09c58->type, *subs));
            SendMessageA(hCombo, CB_SETITEMDATA, sel, *subs);
        }
        SelectComboData(hCombo, g_8c09c58->sub);
        med_431a70(labels, values, g_8c09c58, &enable);
        EnableWindow(hCombo, enable);
        med_434e90(hDlg, g_8c09c58, values);
        SetDlgItemTextA(hDlg, IDC_ACT_LABEL1, labels[0]);
        SetDlgItemTextA(hDlg, IDC_ACT_LABEL2, labels[1]);
        SetDlgItemTextA(hDlg, IDC_ACT_LABEL3, labels[2]);
        SetDlgItemTextA(hDlg, IDC_ACT_LABEL4, labels[3]);
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* The events (dialog EDITEVENTS) */

char *med_4331e0(MedCond *trigger, int last); /* 0x4331e0: the text of a trigger */
char *med_4343b0(MedCond *action);      /* 0x4343b0: the text of an action */

#define IDC_EVENT_LIST          0x1068
#define IDC_EVENT_NAME          0x1069
#define IDC_EVENT_COUNT         0x106a
#define IDC_EVENT_RESET         0x106b
#define IDC_EVENT_DELAY         0x106c
#define IDC_EVENT_TRIGGERS      0x106d
#define IDC_EVENT_ACTIONS       0x106e
#define IDC_EVENT_DELETE        0x106f
#define IDC_EVENT_PRINT         0x1070
#define IDC_EVENT_PRINTALL      0x1071
#define IDC_EVENT_TRIGDELETE    0x1072
#define IDC_EVENT_ACTDELETE     0x1073
#define IDC_EVENT_PRE           0x1074
#define IDC_EVENT_POST          0x1075
#define IDC_EVENT_COPY          0x1076
#define IDC_EVENT_PASTE         0x1077
#define IDC_EVENT_TRIGCOPY      0x1078
#define IDC_EVENT_TRIGPASTE     0x1079
#define IDC_EVENT_ACTCOPY       0x107a
#define IDC_EVENT_ACTPASTE      0x107b
#define IDC_EVENT_UP            0x3f5
#define IDC_EVENT_DOWN          0x404

/* 0x411450 */
void ShowEvent(HWND hDlg, int ev)
{
    char text[300];
    MedEvent *event = &DOC.events[ev];
    int i;
    int last;

    sprintf(text, "%i", event->count);
    SetDlgItemTextA(hDlg, IDC_EVENT_COUNT, text);
    sprintf(text, "%i", event->delay);
    SetDlgItemTextA(hDlg, IDC_EVENT_DELAY, text);
    CheckDlgButton(hDlg, IDC_EVENT_RESET, event->flags & 1);
    CheckDlgButton(hDlg, IDC_EVENT_PRE, (event->flags >> 1) & 1);
    CheckDlgButton(hDlg, IDC_EVENT_POST, (event->flags >> 2) & 1);
    SendMessageA(GetDlgItem(hDlg, IDC_EVENT_TRIGGERS), LB_RESETCONTENT, 0, 0);
    for (i = 0; i < event->numTriggers; i++) {
        last = 0;
        if (i == event->numTriggers - 1)
            last = 1;
        sprintf(text, "(%i) %s", i, med_4331e0(&event->triggers[i], last));
        SendMessageA(GetDlgItem(hDlg, IDC_EVENT_TRIGGERS), LB_ADDSTRING, 0, (LPARAM)text);
    }
    if (event->numTriggers < 20)
        SendMessageA(GetDlgItem(hDlg, IDC_EVENT_TRIGGERS), LB_ADDSTRING, 0, (LPARAM)textbin_Find("Triggers", "NEW_TRIGGER"));
    SendMessageA(GetDlgItem(hDlg, IDC_EVENT_ACTIONS), LB_RESETCONTENT, 0, 0);
    for (i = 0; i < event->numActions; i++) {
        sprintf(text, "(%i) %s", i, med_4343b0(&event->actions[i]));
        SendMessageA(GetDlgItem(hDlg, IDC_EVENT_ACTIONS), LB_ADDSTRING, 0, (LPARAM)text);
    }
    if (event->numActions < 20)
        SendMessageA(GetDlgItem(hDlg, IDC_EVENT_ACTIONS), LB_ADDSTRING, 0, (LPARAM)textbin_Find("Triggers", "NEW_ACTION"));
    SetDlgItemTextA(hDlg, IDC_EVENT_NAME, event->name);
}

/* 0x411680 */
void SaveEvent(HWND hDlg, int ev)
{
    char text[80];
    MedEvent *event = &DOC.events[ev];

    GetDlgItemTextA(hDlg, IDC_EVENT_NAME, event->name, 60);
    GetDlgItemTextA(hDlg, IDC_EVENT_COUNT, text, 60);
    event->count = atoi(text);
    GetDlgItemTextA(hDlg, IDC_EVENT_DELAY, text, 60);
    event->delay = atoi(text);
    if (IsDlgButtonChecked(hDlg, IDC_EVENT_RESET) == 1)
        event->flags |= 1;
    else
        event->flags &= ~1;
    if (IsDlgButtonChecked(hDlg, IDC_EVENT_PRE) == 1)
        event->flags |= 2;
    else
        event->flags &= ~2;
    if (IsDlgButtonChecked(hDlg, IDC_EVENT_POST) == 1)
        event->flags |= 4;
    else
        event->flags &= ~4;
}

/* 0x411770 */
/* near: the registers of the start (retail keeps the document offset in edx,
   here in eax). Tried: memcpy for the exchange, pointers to the events. */
int MoveEventUp(int ev)
{
    MedEvent tmp;
    int i, j;
    int *p;

    if (ev - 1 < 0)
        return 0;
    tmp = DOC.events[ev];
    DOC.events[ev] = DOC.events[ev - 1];
    DOC.events[ev - 1] = tmp;
    for (i = 0; i < DOC.numEvents; i++) {
        for (j = 0; j < DOC.events[i].numTriggers; j++) {
            if (DOC.events[i].triggers[j].type == 3) {
                if (DOC.events[i].triggers[j].values[0] == ev)
                    DOC.events[i].triggers[j].values[0]--;
                else if (DOC.events[i].triggers[j].values[0] == ev - 1)
                    DOC.events[i].triggers[j].values[0]++;
            }
        }
        for (j = 0; j < DOC.events[i].numActions; j++) {
            if (DOC.events[i].actions[j].type == 0x22) {
                if (DOC.events[i].actions[j].values[0] == ev)
                    DOC.events[i].actions[j].values[0]--;
                else if (DOC.events[i].actions[j].values[0] == ev - 1)
                    DOC.events[i].actions[j].values[0]++;
            }
        }
    }
    for (i = 0; i < DOC.numItems; i++) {
        if (DOC.items[i].type == 0x1775) {
            p = &DOC.items[i].event;
            if (*p == ev)
                (*p)--;
            else if (*p == ev - 1)
                (*p)++;
        }
    }
    return 1;
}

/* 0x4118e0 */
/* near: as MoveEventUp. */
int MoveEventDown(int ev)
{
    MedEvent tmp;
    int i, j;
    int *p;

    if (ev + 1 >= DOC.numEvents)
        return 0;
    tmp = DOC.events[ev];
    DOC.events[ev] = DOC.events[ev + 1];
    DOC.events[ev + 1] = tmp;
    for (i = 0; i < DOC.numEvents; i++) {
        for (j = 0; j < DOC.events[i].numTriggers; j++) {
            if (DOC.events[i].triggers[j].type == 3) {
                if (DOC.events[i].triggers[j].values[0] == ev)
                    DOC.events[i].triggers[j].values[0]++;
                else if (DOC.events[i].triggers[j].values[0] == ev + 1)
                    DOC.events[i].triggers[j].values[0]--;
            }
        }
        for (j = 0; j < DOC.events[i].numActions; j++) {
            if (DOC.events[i].actions[j].type == 0x22) {
                if (DOC.events[i].actions[j].values[0] == ev)
                    DOC.events[i].actions[j].values[0]++;
                else if (DOC.events[i].actions[j].values[0] == ev + 1)
                    DOC.events[i].actions[j].values[0]--;
            }
        }
    }
    for (i = 0; i < DOC.numItems; i++) {
        if (DOC.items[i].type == 0x1775) {
            p = &DOC.items[i].event;
            if (*p == ev)
                (*p)++;
            else if (*p == ev + 1)
                (*p)--;
        }
    }
    return 1;
}

extern int g_8c09c60;                   /* 0x8c09c60: 1 when g_8c09c64 holds an event */
extern MedEvent g_8c09c64;              /* 0x8c09c64: the copied event */
extern int g_8c0a1c0;                   /* 0x8c0a1c0: 1 when g_8c0a1c4 holds a trigger */
extern MedCond g_8c0a1c4;               /* 0x8c0a1c4: the copied trigger */
extern int g_8c0a1e4;                   /* 0x8c0a1e4: 1 when g_8c0a1e8 holds an action */
extern MedCond g_8c0a1e8;               /* 0x8c0a1e8: the copied action */

void MedDeleteEvent(MedDoc *doc, int ev);   /* 0x43da70: delete an event */
void MedInsertEvent(MedDoc *doc, MedEvent *event, int ev); /* 0x43dc70: paste an event */
void MedDeleteTrigger(MedDoc *doc, int ev, int trigger); /* 0x43ddb0: delete a trigger */
void InsertRec1(MedDoc *doc, int ev, int trigger, MedCond *copy); /* 0x43de90: paste a trigger */
void RemoveRec2(MedDoc *doc, int ev, int action); /* 0x43df50: delete an action */
void InsertRec2(MedDoc *doc, int ev, int action, MedCond *copy); /* 0x43e030: paste an action */
void SaveEventFile(HWND hDlg, MedDoc *doc, int ev); /* 0x41cdf0: print an event */
void SaveEventListFile(HWND hDlg, MedDoc *doc); /* 0x41cf60: print all events */

int g_4bd8d4;                           /* 0x4bd8d4: the event of the dialog, -1 none */

static __inline void FillEventList(HWND hDlg)
{
    char text[128];
    int i;

    SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_RESETCONTENT, 0, 0);
    for (i = 0; i < DOC.numEvents; i++) {
        sprintf(text, "(%i) %s", i, DOC.events[i].name);
        SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_ADDSTRING, 0, (LPARAM)text);
    }
    if (DOC.numEvents < 256)
        SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_ADDSTRING, 0, (LPARAM)textbin_Find("Triggers", "NEW_EVENT"));
}

/* 0x411a60 */
/* near: the order of the instructions around the three copies to the clipboards
   (the shl and the rep movsl come before the pushes in retail). Tried: the flag
   before the copy, memcpy. */
BOOL CALLBACK EventsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char line[128];
    int sel;
    int n;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDCANCEL:
            EndDialog(hDlg, 0);
            return TRUE;
        case IDOK:
            GetMed()->modified[g_849833c] = 1;
            if (g_4bd8d4 != -1)
                SaveEvent(hDlg, g_4bd8d4);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_EVENT_UP:
            g_4bd8d4 = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_GETCURSEL, 0, 0);
            if (MoveEventUp(g_4bd8d4)) {
                FillEventList(hDlg);
                g_4bd8d4--;
                SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_SETCURSEL, g_4bd8d4, 0);
                ShowEvent(hDlg, g_4bd8d4);
            }
            break;
        case IDC_EVENT_DOWN:
            g_4bd8d4 = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_GETCURSEL, 0, 0);
            if (MoveEventDown(g_4bd8d4)) {
                FillEventList(hDlg);
                g_4bd8d4++;
                SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_SETCURSEL, g_4bd8d4, 0);
                ShowEvent(hDlg, g_4bd8d4);
            }
            break;
        case IDC_EVENT_LIST:
            if (HIWORD(wParam) != LBN_SELCHANGE)
                return TRUE;
            if (g_4bd8d4 != -1)
                SaveEvent(hDlg, g_4bd8d4);
            g_4bd8d4 = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_GETCURSEL, 0, 0);
            if (g_4bd8d4 == DOC.numEvents) {
                n = DOC.numEvents;
                DOC.numEvents = n + 1;
                memset(&DOC.events[n], 0, sizeof(MedEvent));
                sprintf(DOC.events[n].name, textbin_Find("Triggers", "EVENT_NUM"), n);
                FillEventList(hDlg);
                SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_SETCURSEL, g_4bd8d4, 0);
            }
            ShowEvent(hDlg, g_4bd8d4);
            return TRUE;
        case IDC_EVENT_NAME:
            if (HIWORD(wParam) != EN_CHANGE)
                return TRUE;
            if (g_4bd8d4 >= DOC.numEvents)
                return TRUE;
            SaveEvent(hDlg, g_4bd8d4);
            SendDlgItemMessageA(hDlg, IDC_EVENT_LIST, LB_DELETESTRING, g_4bd8d4, 0);
            sprintf(line, "(%i) %s", g_4bd8d4, DOC.events[g_4bd8d4].name);
            SendDlgItemMessageA(hDlg, IDC_EVENT_LIST, LB_INSERTSTRING, g_4bd8d4, (LPARAM)line);
            SendDlgItemMessageA(hDlg, IDC_EVENT_LIST, LB_SETCURSEL, g_4bd8d4, 0);
            return TRUE;
        case IDC_EVENT_TRIGGERS:
            if (HIWORD(wParam) != LBN_DBLCLK)
                return TRUE;
            if (g_4bd8d4 != -1)
                SaveEvent(hDlg, g_4bd8d4);
            sel = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_TRIGGERS), LB_GETCURSEL, 0, 0);
            g_8c0a208 = &DOC.events[g_4bd8d4].triggers[sel];
            DialogBoxParamA(GetMed()->hInstance, "EVENTTRIGGERS", GetMed()->hwndMap, EventTriggerDlgProc, 0);
            if (!g_8c0a20c && sel == DOC.events[g_4bd8d4].numTriggers)
                DOC.events[g_4bd8d4].numTriggers++;
            ShowEvent(hDlg, g_4bd8d4);
            return TRUE;
        case IDC_EVENT_ACTIONS:
            if (HIWORD(wParam) != LBN_DBLCLK)
                return TRUE;
            if (g_4bd8d4 != -1)
                SaveEvent(hDlg, g_4bd8d4);
            sel = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_ACTIONS), LB_GETCURSEL, 0, 0);
            g_8c09c58 = &DOC.events[g_4bd8d4].actions[sel];
            DialogBoxParamA(GetMed()->hInstance, "EVENTACTIONS", GetMed()->hwndMap, EventActionDlgProc, 0);
            if (!g_8c09c5c && sel == DOC.events[g_4bd8d4].numActions)
                DOC.events[g_4bd8d4].numActions++;
            ShowEvent(hDlg, g_4bd8d4);
            return TRUE;
        case IDC_EVENT_DELETE:
            if (MessageBoxA(hDlg, textbin_Find("Dialog Message", "DELETE_EVENT_?"),
                    textbin_Find("Dialog Message", "EVENTS"), MB_YESNO | MB_ICONQUESTION) == IDNO)
                return TRUE;
            g_4bd8d4 = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_GETCURSEL, 0, 0);
            MedDeleteEvent(&DOC, g_4bd8d4);
            if (DOC.numEvents == 0) {
                DOC.numEvents = 1;
                memset(&DOC.events[0], 0, sizeof(MedEvent));
                sprintf(DOC.events[0].name, textbin_Find("Triggers", "EVENT_NUM"), 0);
                g_4bd8d4 = 0;
            }
            FillEventList(hDlg);
            SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_SETCURSEL, g_4bd8d4, 0);
            ShowEvent(hDlg, g_4bd8d4);
            return TRUE;
        case IDC_EVENT_PRINT:
            g_4bd8d4 = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_GETCURSEL, 0, 0);
            if (g_4bd8d4 != -1)
                SaveEvent(hDlg, g_4bd8d4);
            SaveEventFile(hDlg, &DOC, g_4bd8d4);
            return TRUE;
        case IDC_EVENT_TRIGDELETE:
            if (g_4bd8d4 != -1)
                SaveEvent(hDlg, g_4bd8d4);
            sel = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_TRIGGERS), LB_GETCURSEL, 0, 0);
            if (sel == -1)
                return TRUE;
            if (sel >= DOC.events[g_4bd8d4].numTriggers)
                return TRUE;
            if (MessageBoxA(hDlg, textbin_Find("Dialog Message", "DELETE_TRIGGER_?"),
                    textbin_Find("Dialog Message", "EVENTS"), MB_YESNO | MB_ICONQUESTION) == IDNO)
                return TRUE;
            MedDeleteTrigger(&DOC, g_4bd8d4, sel);
            ShowEvent(hDlg, g_4bd8d4);
            return TRUE;
        case IDC_EVENT_TRIGCOPY:
            if (g_4bd8d4 != -1)
                SaveEvent(hDlg, g_4bd8d4);
            sel = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_TRIGGERS), LB_GETCURSEL, 0, 0);
            if (sel == -1)
                return TRUE;
            if (sel >= DOC.events[g_4bd8d4].numTriggers)
                return TRUE;
            g_8c0a1c4 = DOC.events[g_4bd8d4].triggers[sel];
            g_8c0a1c0 = 1;
            EnableWindow(GetDlgItem(hDlg, IDC_EVENT_TRIGPASTE), TRUE);
            return TRUE;
        case IDC_EVENT_TRIGPASTE:
            if (g_4bd8d4 != -1)
                SaveEvent(hDlg, g_4bd8d4);
            if (!g_8c0a1c0)
                return TRUE;
            sel = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_TRIGGERS), LB_GETCURSEL, 0, 0);
            if (sel == -1)
                return TRUE;
            if (sel > DOC.events[g_4bd8d4].numTriggers)
                return TRUE;
            InsertRec1(&DOC, g_4bd8d4, sel, &g_8c0a1c4);
            ShowEvent(hDlg, g_4bd8d4);
            return TRUE;
        case IDC_EVENT_ACTDELETE:
            if (g_4bd8d4 != -1)
                SaveEvent(hDlg, g_4bd8d4);
            sel = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_ACTIONS), LB_GETCURSEL, 0, 0);
            if (sel == -1)
                return TRUE;
            if (sel >= DOC.events[g_4bd8d4].numActions)
                return TRUE;
            if (MessageBoxA(hDlg, textbin_Find("Dialog Message", "DELETE_ACTION_?"),
                    textbin_Find("Dialog Message", "EVENTS"), MB_YESNO | MB_ICONQUESTION) == IDNO)
                return TRUE;
            RemoveRec2(&DOC, g_4bd8d4, sel);
            ShowEvent(hDlg, g_4bd8d4);
            return TRUE;
        case IDC_EVENT_ACTCOPY:
            if (g_4bd8d4 != -1)
                SaveEvent(hDlg, g_4bd8d4);
            sel = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_ACTIONS), LB_GETCURSEL, 0, 0);
            if (sel == -1)
                return TRUE;
            if (sel >= DOC.events[g_4bd8d4].numActions)
                return TRUE;
            g_8c0a1e8 = DOC.events[g_4bd8d4].actions[sel];
            g_8c0a1e4 = 1;
            EnableWindow(GetDlgItem(hDlg, IDC_EVENT_ACTPASTE), TRUE);
            return TRUE;
        case IDC_EVENT_ACTPASTE:
            if (g_4bd8d4 != -1)
                SaveEvent(hDlg, g_4bd8d4);
            if (!g_8c0a1e4)
                return TRUE;
            sel = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_ACTIONS), LB_GETCURSEL, 0, 0);
            if (sel == -1)
                return TRUE;
            if (sel > DOC.events[g_4bd8d4].numActions)
                return TRUE;
            InsertRec2(&DOC, g_4bd8d4, sel, &g_8c0a1e8);
            ShowEvent(hDlg, g_4bd8d4);
            return TRUE;
        case IDC_EVENT_COPY:
            g_4bd8d4 = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_GETCURSEL, 0, 0);
            if (g_4bd8d4 >= DOC.numEvents)
                return TRUE;
            g_8c09c64 = DOC.events[g_4bd8d4];
            g_8c09c60 = 1;
            EnableWindow(GetDlgItem(hDlg, IDC_EVENT_PASTE), TRUE);
            return TRUE;
        case IDC_EVENT_PASTE:
            if (!g_8c09c60)
                return TRUE;
            g_4bd8d4 = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_GETCURSEL, 0, 0);
            MedInsertEvent(&DOC, &g_8c09c64, g_4bd8d4);
            FillEventList(hDlg);
            SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_SETCURSEL, g_4bd8d4, 0);
            ShowEvent(hDlg, g_4bd8d4);
            return TRUE;
        case IDC_EVENT_PRINTALL:
            g_4bd8d4 = SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_GETCURSEL, 0, 0);
            if (g_4bd8d4 != -1)
                SaveEvent(hDlg, g_4bd8d4);
            SaveEventListFile(hDlg, &DOC);
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        SetWindowTextA(hDlg, textbin_Find("Dialog Message", "EVENTS"));
        SetDlgItemTextA(hDlg, 0x4a6, textbin_Find("Dialog Message", "NAME"));
        SetDlgItemTextA(hDlg, IDC_EVENT_PRE, textbin_Find("Dialog Message", "PRE_MISSION_EVENT"));
        SetDlgItemTextA(hDlg, IDC_EVENT_POST, textbin_Find("Dialog Message", "POST_MISSION_EVENT"));
        SetDlgItemTextA(hDlg, IDC_EVENT_RESET, textbin_Find("Dialog Message", "RESET_AFTER"));
        SetDlgItemTextA(hDlg, 0x4a7, textbin_Find("Dialog Message", "DELAY_SEC"));
        SetDlgItemTextA(hDlg, 0x3e8, textbin_Find("Dialog Message", "IF_TRIGGERS"));
        SetDlgItemTextA(hDlg, IDC_EVENT_TRIGDELETE, textbin_Find("Dialog Message", "DELETE"));
        SetDlgItemTextA(hDlg, IDC_EVENT_TRIGCOPY, textbin_Find("Dialog Message", "COPY"));
        SetDlgItemTextA(hDlg, IDC_EVENT_TRIGPASTE, textbin_Find("Dialog Message", "PASTE"));
        SetDlgItemTextA(hDlg, 0x4a8, textbin_Find("Dialog Message", "THEN_ACTIONS"));
        SetDlgItemTextA(hDlg, IDC_EVENT_ACTDELETE, textbin_Find("Dialog Message", "DELETE"));
        SetDlgItemTextA(hDlg, IDC_EVENT_ACTCOPY, textbin_Find("Dialog Message", "COPY"));
        SetDlgItemTextA(hDlg, IDC_EVENT_ACTPASTE, textbin_Find("Dialog Message", "PASTE"));
        SetDlgItemTextA(hDlg, IDC_EVENT_DELETE, textbin_Find("Dialog Message", "DELETE_EVENT"));
        SetDlgItemTextA(hDlg, IDC_EVENT_COPY, textbin_Find("Dialog Message", "COPY_EVENT"));
        SetDlgItemTextA(hDlg, IDC_EVENT_PASTE, textbin_Find("Dialog Message", "PASTE_EVENT"));
        SetDlgItemTextA(hDlg, IDC_EVENT_PRINT, textbin_Find("Dialog Message", "PRINT_EVENT"));
        SetDlgItemTextA(hDlg, IDC_EVENT_PRINTALL, textbin_Find("Dialog Message", "PRINT_ALL"));
        SetDlgItemTextA(hDlg, IDC_EVENT_UP, textbin_Find("Dialog Message", "EVENT_UP"));
        SetDlgItemTextA(hDlg, IDC_EVENT_DOWN, textbin_Find("Dialog Message", "EVENT_DOWN"));
        SetDlgItemTextA(hDlg, IDOK, textbin_Find("Dialog Message", "OK"));
        SetWindowLongA(GetDlgItem(hDlg, IDC_EVENT_PRE), GWL_STYLE,
            GetWindowLongA(GetDlgItem(hDlg, IDC_EVENT_PRE), GWL_STYLE) & ~WS_VISIBLE);
        SetWindowLongA(GetDlgItem(hDlg, IDC_EVENT_POST), GWL_STYLE,
            GetWindowLongA(GetDlgItem(hDlg, IDC_EVENT_POST), GWL_STYLE) & ~WS_VISIBLE);
        if (DOC.numEvents == 0) {
            DOC.numEvents = 1;
            memset(&DOC.events[0], 0, sizeof(MedEvent));
            sprintf(DOC.events[0].name, textbin_Find("Triggers", "EVENT_NUM"), 0);
        }
        if (g_8c09c60)
            EnableWindow(GetDlgItem(hDlg, IDC_EVENT_PASTE), TRUE);
        else
            EnableWindow(GetDlgItem(hDlg, IDC_EVENT_PASTE), FALSE);
        if (g_8c0a1c0)
            EnableWindow(GetDlgItem(hDlg, IDC_EVENT_TRIGPASTE), TRUE);
        else
            EnableWindow(GetDlgItem(hDlg, IDC_EVENT_TRIGPASTE), FALSE);
        if (g_8c0a1e4)
            EnableWindow(GetDlgItem(hDlg, IDC_EVENT_ACTPASTE), TRUE);
        else
            EnableWindow(GetDlgItem(hDlg, IDC_EVENT_ACTPASTE), FALSE);
        SendMessageA(GetDlgItem(hDlg, IDC_EVENT_LIST), LB_SETCURSEL, 0, 0);
        g_4bd8d4 = 0;
        FillEventList(hDlg);
        ShowEvent(hDlg, 0);
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* The unknown items (dialog INTEGRITYCHECK) */

void MedClearSelection(MedDoc *doc);           /* 0x43d240: clear the selection */
int FindObjDef(int type);               /* 0x423a70: the definition of an item type */

/* 0x412f90 */
BOOL CALLBACK IntegrityDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char text[100];
    int i;
    int n;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 0x1196:
            MedClearSelection(&DOC);
            for (i = 0; i < DOC.numItems; i++) {
                if (!FindObjDef(DOC.items[i].type))
                    MedSelectItem(&DOC, i);
            }
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 0);
            return TRUE;
        case IDOK:
            EndDialog(hDlg, 1);
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        n = 0;
        for (i = 0; i < DOC.numItems; i++) {
            if (!FindObjDef(DOC.items[i].type)) {
                sprintf(text, "%i", i);
                SendMessageA(GetDlgItem(hDlg, 0x1195), LB_ADDSTRING, 0, (LPARAM)text);
                n++;
            }
        }
        sprintf(text, textbin_Find("Dialog Message", "UNKNOWN_ITEMS"), n);
        SetDlgItemTextA(hDlg, 0x1194, text);
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* The wav file lists (dialog WAVLISTS) */

#define IDC_WAV_LIST            0x125c
#define IDC_WAV_DESC            0x125f
#define IDC_WAV_FILE            0x1261

int g_4bd910;                           /* 0x4bd910: the wav list of the dialog */
int g_4bd8c4;                           /* 0x4bd8c4: 1 while the dialog sets its controls */

/* 0x413180 */
BOOL CALLBACK WavListsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char line[256];
    int i;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_WAV_LIST:
            if (!g_4bd8c4) {
                GetDlgItemTextA(hDlg, IDC_WAV_DESC, DOC.wavLists[g_4bd910].desc, 0x50);
                GetDlgItemTextA(hDlg, IDC_WAV_FILE, DOC.wavLists[g_4bd910].file, 0x10);
            } else
                g_4bd8c4 = 0;
            g_4bd910 = SendMessageA(GetDlgItem(hDlg, IDC_WAV_LIST), LB_GETCURSEL, 0, 0);
            SetWindowTextA(GetDlgItem(hDlg, IDC_WAV_DESC), DOC.wavLists[g_4bd910].desc);
            SetWindowTextA(GetDlgItem(hDlg, IDC_WAV_FILE), DOC.wavLists[g_4bd910].file);
            return TRUE;
        case IDOK:
            GetMed()->modified[g_849833c] = 1;
            GetDlgItemTextA(hDlg, IDC_WAV_DESC, DOC.wavLists[g_4bd910].desc, 0x50);
            GetDlgItemTextA(hDlg, IDC_WAV_FILE, DOC.wavLists[g_4bd910].file, 0x10);
            EndDialog(hDlg, 1);
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        for (i = 0; i < 32; i++) {
            sprintf(line, "%2i - %s", i + 1, DOC.wavLists[i].desc);
            SendMessageA(GetDlgItem(hDlg, IDC_WAV_LIST), LB_ADDSTRING, 0, (LPARAM)line);
        }
        SendMessageA(GetDlgItem(hDlg, IDC_WAV_LIST), LB_SETCURSEL, 0, 0);
        SetWindowTextA(GetDlgItem(hDlg, IDC_WAV_DESC), DOC.wavLists[g_4bd910].desc);
        SetWindowTextA(GetDlgItem(hDlg, IDC_WAV_FILE), DOC.wavLists[g_4bd910].file);
        g_4bd910 = 0;
        g_4bd8c4 = 1;
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* The visible layers (dialog VISIBLELAYERS) */

void DrawMap(MedDoc *doc);           /* 0x417100: apply the visible layers */

#define IDC_LAYER_CHECK         0x12c0  /* 32 check boxes */
#define IDC_LAYER_SHOWALL       0x12f3
#define IDC_LAYER_HIDEALL       0x12f4
#define IDC_LAYER_DEFAULT       0x12f5

int g_4bd914;                           /* 0x4bd914: 1 while the dialog sets its controls */

static __inline void CheckLayers(HWND hDlg)
{
    int i;

    for (i = 0; i < 32; i++)
        CheckDlgButton(hDlg, IDC_LAYER_CHECK + i, !(DOC.hiddenLayers & (1 << i)));
}

/* 0x413450 */
/* near: the merge of the equal case tails. Retail joins IDC_LAYER_DEFAULT and
   IDC_LAYER_HIDEALL to the tail of the check boxes; here IDC_LAYER_SHOWALL
   joins IDC_LAYER_HIDEALL. Tried: all 120 orders of the cases. */
BOOL CALLBACK VisibleLayersDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char line[256];
    int id;
    int i;

    switch (msg) {
    case WM_COMMAND:
        switch (id = LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            EndDialog(hDlg, 1);
            return TRUE;
        case 0x12c0: case 0x12c1: case 0x12c2: case 0x12c3:
        case 0x12c4: case 0x12c5: case 0x12c6: case 0x12c7:
        case 0x12c8: case 0x12c9: case 0x12ca: case 0x12cb:
        case 0x12cc: case 0x12cd: case 0x12ce: case 0x12cf:
        case 0x12d0: case 0x12d1: case 0x12d2: case 0x12d3:
        case 0x12d4: case 0x12d5: case 0x12d6: case 0x12d7:
        case 0x12d8: case 0x12d9: case 0x12da: case 0x12db:
        case 0x12dc: case 0x12dd: case 0x12de: case 0x12df:
            if (IsDlgButtonChecked(hDlg, id) == 1)
                DOC.hiddenLayers &= ~(1 << (id - IDC_LAYER_CHECK));
            else
                DOC.hiddenLayers |= 1 << (id - IDC_LAYER_CHECK);
            DOC.hiddenLayers &= ~(1 << DOC.defaultLayer);
            CheckLayers(hDlg);
            DrawMap(&DOC);
            return TRUE;
        case IDC_LAYER_SHOWALL:
            DOC.hiddenLayers = 0;
            DOC.hiddenLayers &= ~(1 << DOC.defaultLayer);
            CheckLayers(hDlg);
            DrawMap(&DOC);
            return TRUE;
        case IDC_LAYER_DEFAULT:
            if (g_4bd914) {
                g_4bd914 = 0;
                return TRUE;
            }
            DOC.defaultLayer = SendMessageA(GetDlgItem(hDlg, IDC_LAYER_DEFAULT), CB_GETCURSEL, 0, 0);
            DOC.hiddenLayers &= ~(1 << DOC.defaultLayer);
            CheckLayers(hDlg);
            DrawMap(&DOC);
            return TRUE;
        case IDC_LAYER_HIDEALL:
            DOC.hiddenLayers = 0xffffffff;
            DOC.hiddenLayers &= ~(1 << DOC.defaultLayer);
            CheckLayers(hDlg);
            DrawMap(&DOC);
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        SetWindowTextA(hDlg, textbin_Find("Dialog Message", "VISIBLE_LAYERS"));
        SetDlgItemTextA(hDlg, 0x4b5, textbin_Find("Dialog Message", "LAYER_VISIBILITY"));
        SetDlgItemTextA(hDlg, 0x4b6, textbin_Find("Dialog Message", "DEFAULT_LAYER"));
        SetDlgItemTextA(hDlg, IDC_LAYER_SHOWALL, textbin_Find("Dialog Message", "SHOW_ALL"));
        SetDlgItemTextA(hDlg, IDC_LAYER_HIDEALL, textbin_Find("Dialog Message", "HIDE_ALL"));
        SetDlgItemTextA(hDlg, IDOK, textbin_Find("Dialog Message", "OK"));
        for (i = 0; i < 32; i++) {
            if (strlen(DOC.layers[i].name))
                sprintf(line, "%2i - %s", i + 1, DOC.layers[i].name);
            else
                sprintf(line, textbin_Find("Dialog Message", "LAYERNAME"), i + 1);
            SetDlgItemTextA(hDlg, IDC_LAYER_CHECK + i, line);
            SendMessageA(GetDlgItem(hDlg, IDC_LAYER_DEFAULT), CB_ADDSTRING, 0, (LPARAM)line);
        }
        SendMessageA(GetDlgItem(hDlg, IDC_LAYER_DEFAULT), CB_SETCURSEL, DOC.defaultLayer, 0);
        DOC.hiddenLayers &= ~(1 << DOC.defaultLayer);
        CheckLayers(hDlg);
        g_4bd914 = 1;
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* The layer names (dialog LAYERNAMES) */

/* a color of the editor */
typedef struct MedColor {
    COLORREF rgb;
    char name[32];
} MedColor;

extern MedColor g_Colors[23];           /* 0x4a8640 (map2d.c): the colors (ORANGE, BLACK, ...) */

#define IDC_LNAME_COLOR         0x4d6
#define IDC_LNAME_LIST          0x1324
#define IDC_LNAME_NAME          0x1326

int g_4bd900;                           /* 0x4bd900: the layer of the dialog */
int g_4bd908;                           /* 0x4bd908: 1 while the dialog sets its controls */

/* 0x4139b0 */
BOOL CALLBACK LayerNamesDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char line[256];
    int i;
    int sel;
    HWND hCombo;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_LNAME_COLOR:
            if (HIWORD(wParam) == CBN_SELCHANGE && !g_4bd908) {
                sel = SendDlgItemMessageA(hDlg, IDC_LNAME_COLOR, CB_GETCURSEL, 0, 0);
                DOC.layers[g_4bd900].color = SendDlgItemMessageA(hDlg, IDC_LNAME_COLOR, CB_GETITEMDATA, sel, 0);
                InvalidateRect(GetMed()->hwndMap, NULL, FALSE);
                UpdateWindow(GetMed()->hwndMap);
            }
            return TRUE;
        case IDOK:
            GetMed()->modified[g_849833c] = 1;
            GetDlgItemTextA(hDlg, IDC_LNAME_NAME, DOC.layers[g_4bd900].name, 0x50);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_LNAME_LIST:
            if (!g_4bd908)
                GetDlgItemTextA(hDlg, IDC_LNAME_NAME, DOC.layers[g_4bd900].name, 0x50);
            else
                g_4bd908 = 0;
            g_4bd900 = SendMessageA(GetDlgItem(hDlg, IDC_LNAME_LIST), LB_GETCURSEL, 0, 0);
            SetWindowTextA(GetDlgItem(hDlg, IDC_LNAME_NAME), DOC.layers[g_4bd900].name);
            SelectComboData(GetDlgItem(hDlg, IDC_LNAME_COLOR), DOC.layers[g_4bd900].color);
            return TRUE;
        case IDC_LNAME_NAME:
            if (HIWORD(wParam) == EN_CHANGE && !g_4bd908) {
                GetDlgItemTextA(hDlg, IDC_LNAME_NAME, DOC.layers[g_4bd900].name, 0x50);
                SendDlgItemMessageA(hDlg, IDC_LNAME_LIST, LB_DELETESTRING, g_4bd900, 0);
                sprintf(line, "%2i - %s", g_4bd900 + 1, DOC.layers[g_4bd900].name);
                SendDlgItemMessageA(hDlg, IDC_LNAME_LIST, LB_INSERTSTRING, g_4bd900, (LPARAM)line);
                SendDlgItemMessageA(hDlg, IDC_LNAME_LIST, LB_SETCURSEL, g_4bd900, 0);
            }
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        SetWindowTextA(hDlg, textbin_Find("Dialog Message", "LAYER_NAMES"));
        SetDlgItemTextA(hDlg, 0x1325, textbin_Find("Dialog Message", "NAME"));
        SetDlgItemTextA(hDlg, 0x1327, textbin_Find("Dialog Message", "Color"));
        SetDlgItemTextA(hDlg, IDOK, textbin_Find("Dialog Message", "OK"));
        for (i = 0; i < 32; i++) {
            sprintf(line, "%2i - %s", i + 1, DOC.layers[i].name);
            SendMessageA(GetDlgItem(hDlg, IDC_LNAME_LIST), LB_ADDSTRING, 0, (LPARAM)line);
        }
        SendMessageA(GetDlgItem(hDlg, IDC_LNAME_LIST), LB_SETCURSEL, 0, 0);
        g_4bd900 = 0;
        g_4bd908 = 1;
        hCombo = GetDlgItem(hDlg, IDC_LNAME_COLOR);
        for (i = 0; i < 23; i++) {
            sel = SendMessageA(hCombo, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", g_Colors[i].name));
            SendMessageA(hCombo, CB_SETITEMDATA, sel, i);
        }
        SelectComboData(hCombo, DOC.layers[g_4bd900].color);
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* The waypoint names (dialog WAYPOINTNAMES) */

#define IDC_WPN_RED             0x1392  /* 8 edit boxes */
#define IDC_WPN_BLUE            0x139c  /* 8 edit boxes */

/* 0x413e40 */
BOOL CALLBACK WaypointNamesDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char text[100];
    int i;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            for (i = 0; i < 8; i++) {
                GetMed()->modified[g_849833c] = 1;
                GetDlgItemTextA(hDlg, IDC_WPN_RED + i + 10, text, 32);
                DOC.blueWaypoints[i] = atoi(text);
                GetDlgItemTextA(hDlg, IDC_WPN_RED + i, text, 32);
                DOC.redWaypoints[i] = atoi(text);
            }
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 1);
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        for (i = 0; i < 8; i++) {
            sprintf(text, "%i", DOC.blueWaypoints[i]);
            SetDlgItemTextA(hDlg, IDC_WPN_RED + i + 10, text);
            sprintf(text, "%i", DOC.redWaypoints[i]);
            SetDlgItemTextA(hDlg, IDC_WPN_RED + i, text);
        }
        return TRUE;
    }
    return FALSE;
}

/* 0x413fd0 */
BOOL CALLBACK AboutDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            EndDialog(hDlg, 1);
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        SetWindowTextA(hDlg, textbin_Find("Dialog Message", "ABOUT"));
        SetDlgItemTextA(hDlg, 0x434, textbin_Find("Dialog Message", "ABOUT_MED"));
        SetDlgItemTextA(hDlg, 0x433, textbin_Find("Dialog Message", "ABOUT_VERSION"));
        SetDlgItemTextA(hDlg, 0x4e5, "2.06b");
        SetDlgItemTextA(hDlg, 0x431, textbin_Find("Dialog Message", "ABOUT_CODER"));
        SetDlgItemTextA(hDlg, 0x432, textbin_Find("Dialog Message", "ABOUT_COPYRIGHT"));
        SetDlgItemTextA(hDlg, 0x435, textbin_Find("Dialog Message", "ABOUT_HELP"));
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* The briefing (dialog EDITBRIEFING) */

/* 0x4140d0 */
BOOL CALLBACK BriefingDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDCANCEL:
            EndDialog(hDlg, 1);
            return TRUE;
        case IDOK:
            GetMed()->modified[g_849833c] = 1;
            GetDlgItemTextA(hDlg, 0x3e9, DOC.briefing, 0x100);
            EndDialog(hDlg, 1);
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        SetWindowTextA(hDlg, textbin_Find("Dialog Message", "BRIEFING"));
        SetDlgItemTextA(hDlg, 0x4cd, textbin_Find("Dialog Message", "BRIEFING"));
        SetDlgItemTextA(hDlg, IDCANCEL, textbin_Find("Dialog Message", "CANCEL"));
        SetDlgItemTextA(hDlg, IDOK, textbin_Find("Dialog Message", "OK"));
        SetDlgItemTextA(hDlg, 0x3e9, DOC.briefing);
        SendDlgItemMessageA(hDlg, 0x3e9, EM_LIMITTEXT, 0xff, 0);
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* The rotation of the selected items (dialog GROUPROTATE) */

void med_SaveUndoRotate(MedApp *app, int angle, int flag); /* 0x42d6f0: rotate the selection */
extern unsigned int g_8498300;          /* 0x8498300: the options of the editor */

/* 0x414210 */
void RotateSelection(int *saved, MedDoc *doc, int cx, int cz, int angle)
{
    double a, c, s;
    int i;

    a = -(angle * 0.017453);
    c = cos(a);
    s = sin(a);
    for (i = 0; i < doc->numSelected; i++) {
        doc->items[doc->selected[i]].x = (int)(saved[i * 3] * c - saved[i * 3 + 1] * s) + cx;
        doc->items[doc->selected[i]].z = (int)(saved[i * 3] * s + saved[i * 3 + 1] * c) + cz;
        doc->items[doc->selected[i]].angle = (saved[i * 3 + 2] + angle) % 360;
    }
}

int g_4bd8d0;                           /* 0x4bd8d0: the centre x of the selection */
int g_4bd92c;                           /* 0x4bd92c: the centre z of the selection */
int g_4bd930;                           /* 0x4bd930: the angle of the dialog */
MedDoc *g_4bd93c;                       /* 0x4bd93c: the document of the dialog */
int *g_4bd948;                          /* 0x4bd948: x, z and angle of each selected item */

/* 0x4142e0 */
/* near: at the end of the free of g_4bd948, retail stores the NULL before
   the pop of esi, here after it (the failed test of g_4bd948 jumps to the
   return block of case 0x404 here). IDOK with `break`, `default: return
   FALSE;` in the inner switch and `return TRUE;` after the outer switch
   gives retail's free and return, but the default of the outer switch then
   gets its own return block. Tried also: an inline function for the free,
   an early return. */
BOOL CALLBACK GroupRotateDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    unsigned int flag;
    int i;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 3:
            g_4bd930 = (unsigned int)GetDlgItemInt(hDlg, 0x3e9, NULL, TRUE) % 360;
            RotateSelection(g_4bd948, g_4bd93c, g_4bd8d0, g_4bd92c, g_4bd930);
            DrawMap(&DOC);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 1);
            RotateSelection(g_4bd948, g_4bd93c, g_4bd8d0, g_4bd92c, 0);
            if (g_4bd948) {
                free(g_4bd948);
                g_4bd948 = NULL;
            }
            return TRUE;
        case IDOK:
            flag = g_8498300 & 0x800000;
            RotateSelection(g_4bd948, g_4bd93c, g_4bd8d0, g_4bd92c, 0);
            med_SaveUndoRotate(GetMed(), g_4bd930, flag);
            EndDialog(hDlg, 1);
            if (g_4bd948) {
                free(g_4bd948);
                g_4bd948 = NULL;
            }
            return TRUE;
        case 0x3f5:
            g_4bd930 = (g_4bd930 - 1) % 360;
            SetDlgItemInt(hDlg, 0x3e9, g_4bd930, TRUE);
            RotateSelection(g_4bd948, g_4bd93c, g_4bd8d0, g_4bd92c, g_4bd930);
            DrawMap(&DOC);
            return TRUE;
        case 0x4d3:
            g_4bd930 = (g_4bd930 - 30) % 360;
            SetDlgItemInt(hDlg, 0x3e9, g_4bd930, TRUE);
            RotateSelection(g_4bd948, g_4bd93c, g_4bd8d0, g_4bd92c, g_4bd930);
            DrawMap(&DOC);
            return TRUE;
        case 0x407:
            g_4bd930 = (g_4bd930 + 30) % 360;
            SetDlgItemInt(hDlg, 0x3e9, g_4bd930, TRUE);
            RotateSelection(g_4bd948, g_4bd93c, g_4bd8d0, g_4bd92c, g_4bd930);
            DrawMap(&DOC);
            return TRUE;
        case 0x404:
            g_4bd930 = (g_4bd930 + 1) % 360;
            SetDlgItemInt(hDlg, 0x3e9, g_4bd930, TRUE);
            RotateSelection(g_4bd948, g_4bd93c, g_4bd8d0, g_4bd92c, g_4bd930);
            DrawMap(&DOC);
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        SetWindowTextA(hDlg, textbin_Find("Menu Text", "GROUP_ROTATE"));
        SetDlgItemTextA(hDlg, 0x4d4, textbin_Find("Dialog Message", "ROTATION_AMOUNT"));
        SetDlgItemTextA(hDlg, IDOK, textbin_Find("Dialog Message", "OK"));
        SetDlgItemTextA(hDlg, IDCANCEL, textbin_Find("Dialog Message", "CANCEL"));
        SetDlgItemTextA(hDlg, 3, textbin_Find("Dialog Message", "APPLY"));
        g_4bd93c = &DOC;
        g_4bd948 = malloc(g_4bd93c->numSelected * 12);
        if (!g_4bd948) {
            MessageBoxA(GetMed()->hwndMap, textbin_Find("Dialog Message", "NOT_ENOUGH_MEMORY"), NULL, 0);
            return FALSE;
        }
        g_4bd92c = 0;
        g_4bd8d0 = 0;
        for (i = 0; i < g_4bd93c->numSelected; i++) {
            g_4bd8d0 += g_4bd93c->items[g_4bd93c->selected[i]].x;
            g_4bd92c += g_4bd93c->items[g_4bd93c->selected[i]].z;
        }
        g_4bd8d0 /= g_4bd93c->numSelected;
        g_4bd92c /= g_4bd93c->numSelected;
        for (i = 0; i < g_4bd93c->numSelected; i++) {
            g_4bd948[i * 3] = g_4bd93c->items[g_4bd93c->selected[i]].x - g_4bd8d0;
            g_4bd948[i * 3 + 1] = g_4bd93c->items[g_4bd93c->selected[i]].z - g_4bd92c;
            g_4bd948[i * 3 + 2] = g_4bd93c->items[g_4bd93c->selected[i]].angle;
        }
        g_4bd930 = 0;
        SetDlgItemInt(hDlg, 0x3e9, 0, TRUE);
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* The selection of a blink group (dialog SELECTBLINKGROUP) */

MedDoc *g_4bd8d8;                       /* 0x4bd8d8: the document of the dialog */

/* 0x414710 */
BOOL CALLBACK SelectBlinkGroupDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    int group;
    int i;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            GetMed()->modified[g_849833c] = 1;
            group = GetDlgItemInt(hDlg, 0x4df, NULL, FALSE);
            if (group) {
                for (i = 0; i < g_4bd8d8->numItems; i++) {
                    if (IsItemVisible(g_4bd8d8, i) &&
                        (g_4bd8d8->items[i].blink[0] == group || g_4bd8d8->items[i].blink[1] == group))
                        MedSelectItem(g_4bd8d8, i);
                }
            }
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 1);
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        g_4bd8d8 = &DOC;
        return TRUE;
    }
    return FALSE;
}

/* 0x414820 */
int IsOption800000(void)
{
    return (g_8498300 >> 23) & 1;
}

/* ------------------------------------------------------------------ */
/* The terrain tiles (dialog of 0x414830) */

typedef struct MedTileSet {
    int count;                          /* the number of tiles */
} MedTileSet;

typedef struct MedTile {
    char pad0[8];
    unsigned char index;                /* +0x8 */
    char pad9;
    short layer;                        /* +0xa */
} MedTile;

#define IDC_TILE_LIST           0x401
#define IDC_TILE_LAYER          0x409

void med_4309d0(struct MedBitmap *frame, HDC hdc, int x, int y, int w, int h); /* 0x4309d0 */
void DrawTileImage(HDC hdc, MedTileSet *set, int tile, int x, int y); /* 0x4257a0 */
MedTile *GetMapTile(MedTileSet *set, int tile); /* 0x425730 */
int med_430880(MedApp *app);            /* 0x430880 */

/* 0x414830 */
/* near: the base and index registers of the two lea of the MoveWindow
   position (tried: offset first in the sums), the slots of two locals, one
   load that VC6 keeps here but retail reads again (the tile index after the
   test > 7), and the load of wParam at the start of WM_COMMAND. The order
   of the terms of the centre offset (right - right - left + left) is the
   retail order. */
BOOL CALLBACK TerrainTileDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    RECT rcList;
    RECT rcDlg;
    char line[256];
    char text[256];
    MedDoc *doc;
    DRAWITEMSTRUCT *dis;
    struct MedBitmap *frame;
    HDC hdc;
    int offset;
    int sel;
    int top;
    int item;
    int i;

    switch (msg) {
    case WM_INITDIALOG:
        doc = &DOC;
        SendMessageA(GetDlgItem(hDlg, IDC_TILE_LIST), LB_SETITEMHEIGHT, 0, 0x44);
        SendMessageA(GetDlgItem(hDlg, IDC_TILE_LIST), LB_RESETCONTENT, 0, 0);
        GetClientRect(GetDlgItem(hDlg, IDC_TILE_LIST), &rcList);
        GetClientRect(hDlg, &rcDlg);
        offset = (rcDlg.right - rcList.right - rcDlg.left + rcList.left) / 2;
        MoveWindow(GetDlgItem(hDlg, IDC_TILE_LIST), rcList.left + offset - 3, rcList.top + offset + 35,
                   rcList.right - rcList.left + 4, rcList.bottom - rcList.top + 3, FALSE);
        for (i = 0; i < GetMed()->tileSets[g_849833c]->count; i++)
            SendMessageA(GetDlgItem(hDlg, IDC_TILE_LIST), LB_ADDSTRING, 0, i);
        SendMessageA(GetDlgItem(hDlg, IDC_TILE_LIST), LB_SETCURSEL,
                     doc->items[doc->selected[doc->numSelected - 1]].tileIndex, 0);
        if (doc->items[doc->selected[doc->numSelected - 1]].tileIndex > 7) {
            offset = doc->items[doc->selected[doc->numSelected - 1]].tileIndex;
            if (offset >= GetMed()->tileSets[g_849833c]->count - 7)
                SendMessageA(GetDlgItem(hDlg, IDC_TILE_LIST), LB_SETTOPINDEX, GetMed()->tileSets[g_849833c]->count - 7, 0);
            else
                SendMessageA(GetDlgItem(hDlg, IDC_TILE_LIST), LB_SETTOPINDEX, offset, 0);
        }
        SendMessageA(GetDlgItem(hDlg, IDC_TILE_LAYER), CB_RESETCONTENT, 0, 0);
        /* retail bug: only 31 of the 32 layers go into the list */
        for (i = 0; i < 31; i++) {
            if (strlen(doc->layers[i].name))
                sprintf(line, "%2i - %s", i + 1, doc->layers[i].name);
            else
                sprintf(line, textbin_Find("Dialog Message", "LAYERNAME"), i + 1);
            SendMessageA(GetDlgItem(hDlg, IDC_TILE_LAYER), CB_ADDSTRING, 0, (LPARAM)line);
        }
        SendMessageA(GetDlgItem(hDlg, IDC_TILE_LAYER), CB_SETCURSEL,
                     doc->items[doc->selected[doc->numSelected - 1]].fe0, 0);
        ShowWindow(GetDlgItem(hDlg, IDC_TILE_LIST), SW_SHOW);
        EnableWindow(GetDlgItem(hDlg, IDC_TILE_LIST), TRUE);
        InvalidateRect(GetDlgItem(hDlg, IDC_TILE_LIST), NULL, FALSE);
        return TRUE;
    case WM_DRAWITEM:
        if (wParam == IDC_TILE_LIST) {
            dis = (DRAWITEMSTRUCT *)lParam;
            sel = dis->itemState & ODS_SELECTED;
            item = dis->itemData;
            hdc = GetDC(GetDlgItem(hDlg, IDC_TILE_LIST));
            SendMessageA(GetDlgItem(hDlg, IDC_TILE_LIST), LB_GETITEMRECT, item, (LPARAM)&rcList);
            frame = &GetMed()->tileFrames[sel];
            if (frame)
                med_4309d0(frame, dis->hDC, rcList.left - 2, rcList.top,
                           rcList.right - rcList.left + 2, rcList.bottom - rcList.top);
            sprintf(text, "%s (%.2d) ", "Terrain Tile", item);
            rcList.left++;
            rcList.top += 2;
            DrawTextA(hdc, text, -1, &rcList, DT_SINGLELINE | DT_NOCLIP);
            rcList.left--;
            rcList.top -= 2;
            DrawTileImage(hdc, GetMed()->tileSets[g_849833c], item,
                       rcList.left + GetMed()->tileSize * 27 / 2, rcList.top + 2);
            ReleaseDC(GetDlgItem(hDlg, IDC_TILE_LIST), hdc);
        }
        /* fall through */
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            sel = SendMessageA(GetDlgItem(hDlg, IDC_TILE_LIST), LB_GETCURSEL, 0, 0);
            doc = &DOC;
            GetMed()->modified[g_849833c] = 1;
            if (sel != -1 && sel != doc->items[doc->selected[doc->numSelected - 1]].type - 3) {
                for (i = 0; i < doc->numSelected; i++) {
                    if (doc->items[doc->selected[i]].kind == 0x65 && doc->items[doc->selected[i]].type >= 3) {
                        GetMapTile(GetMed()->tileSets[g_849833c], doc->items[doc->selected[i]].tile)->index = sel;
                        doc->items[doc->selected[i]].tileIndex = (unsigned char)sel;
                        doc->items[doc->selected[i]].type = sel + 3;
                    }
                }
            }
            sel = SendMessageA(GetDlgItem(hDlg, IDC_TILE_LAYER), CB_GETCURSEL, 0, 0);
            if (sel != doc->items[doc->selected[doc->numSelected - 1]].fe0) {
                for (i = 0; i < doc->numSelected; i++) {
                    GetMapTile(GetMed()->tileSets[g_849833c], doc->items[doc->selected[i]].tile)->layer = sel;
                    doc->items[doc->selected[i]].fe0 = (unsigned short)sel;
                }
            }
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 1);
            return TRUE;
        }
        break;
    case WM_MOUSEWHEEL:
        i = (short)HIWORD(wParam) / 120;
        if (i && med_430880(GetMed())) {
            top = SendMessageA(GetDlgItem(hDlg, IDC_TILE_LIST), LB_GETTOPINDEX, 0, 0);
            SendMessageA(GetDlgItem(hDlg, IDC_TILE_LIST), LB_SETTOPINDEX, top - i, 0);
        }
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------------ */
/* The search of the items (dialog SELECTSSN) */

/* a definition of an item */
typedef struct MedDef {
    char name[0x2c];
    char model[0x358 - 0x2c];           /* +0x2c: the 3DI file */
} MedDef;                               /* 0x358 */

extern MedDef *g_8c082c0;               /* 0x8c082c0: the definitions */
extern char g_8c05480[];                /* 0x8c05480: a line of text */
extern int g_4a7160;                    /* 0x4a7160: the class filter, 0 for all */
extern int g_4a7164;                    /* 0x4a7164: only the items that 0x43f560 marks */
extern int g_4a7168;                    /* 0x4a7168: 1 for the SSN first */
extern int g_4a716c;                    /* 0x4a716c: the first field filter, -1 for none */
extern int g_4a7170;                    /* 0x4a7170: the value of the first field filter */
extern int g_4a7174;                    /* 0x4a7174: the second field filter, -1 for none */
extern int g_4a7178;                    /* 0x4a7178: the value of the second field filter */

int ItemIsUsed(MedDoc *doc, MedItem *item); /* 0x43f560 */

static __inline int *ItemField(MedItem *item, int field)
{
    switch (field) {
    case 1: return &item->fe0;
    case 10: return &item->f84;
    case 11: return &item->f8c;
    case 12: return &item->f88;
    case 13: return &item->group;
    case 14: return &item->f24;
    case 16: return &item->f74;
    case 17: return &item->f78;
    case 18: return &item->f7c;
    case 19: return &item->f48;
    case 20: return &item->area;
    case 21: return &item->f174;
    }
    return NULL;
}

/* 0x414f80 */
void FillItemList(HWND hDlg)
{
    char mark[256];
    MedItem *item;
    MedDef *def;
    char *model;
    int *field;
    int idx;
    int i;

    idx = SendMessageA(GetDlgItem(hDlg, 0x50a), CB_GETCURSEL, 0, 0);
    g_4a716c = SendMessageA(GetDlgItem(hDlg, 0x50a), CB_GETITEMDATA, idx, 0);
    idx = SendMessageA(GetDlgItem(hDlg, 0x50d), CB_GETCURSEL, 0, 0);
    g_4a7174 = SendMessageA(GetDlgItem(hDlg, 0x50d), CB_GETITEMDATA, idx, 0);
    g_4a7170 = GetDlgItemInt(hDlg, 0x3e8, NULL, TRUE);
    g_4a7178 = GetDlgItemInt(hDlg, 0x3e9, NULL, TRUE);
    SendMessageA(GetDlgItem(hDlg, 0x430), LB_RESETCONTENT, 0, 0);
    for (i = 0; i < DOC.numItems; i++) {
        item = &DOC.items[i];
        if (g_4a7160 && item->kind != g_4a7160)
            continue;
        if (g_4a716c != -1) {
            field = ItemField(item, g_4a716c);
            if (field && *field != g_4a7170)
                continue;
        }
        if (g_4a7174 != -1) {
            field = ItemField(item, g_4a7174);
            if (field && *field != g_4a7178)
                continue;
        }
        mark[0] = 0;
        if (g_4a7164) {
            if (!ItemIsUsed(&DOC, item))
                continue;
            strcpy(mark, "*");
        } else if (ItemIsUsed(&DOC, item)) {
            strcpy(mark, "*");
        }
        if (g_4a7168 == 1) {
            def = &g_8c082c0[item->def];
            model = def->model[0] ? def->model : "no 3DI";
            sprintf(g_8c05480, "SSN %.3d - %s%s [%s]", item->ssn, def->name, mark, model);
        } else {
            def = &g_8c082c0[item->def];
            model = def->model[0] ? def->model : "no 3DI";
            sprintf(g_8c05480, "%s%s [%s] - SSN %.3d", def->name, mark, model, item->ssn);
        }
        idx = SendMessageA(GetDlgItem(hDlg, 0x430), LB_ADDSTRING, 0, (LPARAM)g_8c05480);
        SendMessageA(GetDlgItem(hDlg, 0x430), LB_SETITEMDATA, idx, i);
    }
}

/* a field that the conditions of the search can test */
typedef struct MedFieldName {
    int field;                          /* the value for ItemField, -1 for none */
    char *name;                         /* the key of the text, NULL at the end */
} MedFieldName;

extern MedFieldName g_4a7408[];         /* 0x4a7408: the fields of the conditions */

void med_LoadButtonImage(char *model, HDC hdc, int x, int y); /* 0x42c120: draw the picture of a model */

#define IDC_FIND_SELECT         0x42e
#define IDC_FIND_PRINT          0x42f
#define IDC_FIND_LIST           0x430
#define IDC_FIND_FIND           0x431
#define IDC_FIND_SORTSSN        0x442
#define IDC_FIND_SORTTYPE       0x443
#define IDC_FIND_EVENTS         0x445
#define IDC_FIND_COND1          0x50a
#define IDC_FIND_COND2          0x50d
#define IDC_FIND_FOLIAGE        0xaf0   /* the first of the nine class buttons */
#define IDC_FIND_ALL            0xaf8   /* the last of the nine class buttons */

/* set the class filter from the class buttons */
static __inline void GetClassFilter(HWND hDlg)
{
    if (IsDlgButtonChecked(hDlg, 0xaf0) == 1)
        g_4a7160 = 9;
    else if (IsDlgButtonChecked(hDlg, 0xaf1) == 1)
        g_4a7160 = 2;
    else if (IsDlgButtonChecked(hDlg, 0xaf2) == 1)
        g_4a7160 = 3;
    else if (IsDlgButtonChecked(hDlg, 0xaf3) == 1)
        g_4a7160 = 5;
    else if (IsDlgButtonChecked(hDlg, 0xaf4) == 1)
        g_4a7160 = 1;
    else if (IsDlgButtonChecked(hDlg, 0xaf5) == 1)
        g_4a7160 = 6;
    else if (IsDlgButtonChecked(hDlg, 0xaf6) == 1)
        g_4a7160 = 10;
    else if (IsDlgButtonChecked(hDlg, 0xaf7) == 1)
        g_4a7160 = 4;
    else if (IsDlgButtonChecked(hDlg, 0xaf8) == 1)
        g_4a7160 = 0;
}

/* 0x415350 */
BOOL CALLBACK FindItemsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    RECT rc;
    PAINTSTRUCT ps;
    char model[256];
    int sel[256];
    HWND hCombo;
    HDC hdc;
    int n;
    int i;

    switch (msg) {
    case WM_COMMAND:
        GetClientRect(hDlg, &rc);
        rc.left = rc.right - 210;
        rc.right -= 10;
        rc.bottom = rc.top + 260;
        rc.top += 10;
        switch (LOWORD(wParam)) {
        case IDCANCEL:
            EndDialog(hDlg, 0);
            return TRUE;
        case IDOK:
            GetClassFilter(hDlg);
            g_4a7164 = IsDlgButtonChecked(hDlg, IDC_FIND_EVENTS) == 1;
            n = SendMessageA(GetDlgItem(hDlg, IDC_FIND_LIST), LB_GETSELCOUNT, 0, 0);
            SendMessageA(GetDlgItem(hDlg, IDC_FIND_LIST), LB_GETSELITEMS, 256, (LPARAM)sel);
            for (i = 0; i < n; i++)
                MedSelectItem(&DOC, SendMessageA(GetDlgItem(hDlg, IDC_FIND_LIST), LB_GETITEMDATA, sel[i], 0));
            InvalidateRect(GetMed()->hwndMap, NULL, FALSE);
            UpdateWindow(GetMed()->hwndMap);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_FIND_SELECT:
            n = SendMessageA(GetDlgItem(hDlg, IDC_FIND_LIST), LB_GETSELCOUNT, 0, 0);
            SendMessageA(GetDlgItem(hDlg, IDC_FIND_LIST), LB_GETSELITEMS, 256, (LPARAM)sel);
            for (i = 0; i < n; i++)
                MedSelectItem(&DOC, SendMessageA(GetDlgItem(hDlg, IDC_FIND_LIST), LB_GETITEMDATA, sel[i], 0));
            InvalidateRect(GetMed()->hwndMap, NULL, FALSE);
            UpdateWindow(GetMed()->hwndMap);
            return TRUE;
        case IDC_FIND_PRINT:
            GetDlgItem(hDlg, IDC_FIND_LIST);
            return TRUE;
        case IDC_FIND_LIST:
            InvalidateRect(hDlg, &rc, TRUE);
            return TRUE;
        case IDC_FIND_SORTSSN:
            g_4a7168 = 1;
            FillItemList(hDlg);
            break;
        case IDC_FIND_SORTTYPE:
            g_4a7168 = 2;
            FillItemList(hDlg);
            break;
        case IDC_FIND_EVENTS:
            g_4a7164 = IsDlgButtonChecked(hDlg, IDC_FIND_EVENTS) == 1;
            switch (g_4a7160) {
            case 2:
                SendMessageA(hDlg, WM_COMMAND, 0xaf1, 0);
                return TRUE;
            case 3:
                SendMessageA(hDlg, WM_COMMAND, 0xaf2, 0);
                return TRUE;
            case 5:
                SendMessageA(hDlg, WM_COMMAND, 0xaf3, 0);
                return TRUE;
            case 1:
                SendMessageA(hDlg, WM_COMMAND, 0xaf4, 0);
                return TRUE;
            case 6:
                SendMessageA(hDlg, WM_COMMAND, 0xaf5, 0);
                return TRUE;
            case 10:
                SendMessageA(hDlg, WM_COMMAND, 0xaf6, 0);
                return TRUE;
            case 4:
                SendMessageA(hDlg, WM_COMMAND, 0xaf7, 0);
                return TRUE;
            case 0x65:
                SendMessageA(hDlg, WM_COMMAND, 0xaf8, 0);
                return TRUE;
            default:
                SendMessageA(hDlg, WM_COMMAND, 0xaf0, 0);
                return TRUE;
            }
        case 0xaf0:
            g_4a7160 = 9;
            FillItemList(hDlg);
            return TRUE;
        case 0xaf1:
            g_4a7160 = 2;
            FillItemList(hDlg);
            return TRUE;
        case 0xaf2:
            g_4a7160 = 3;
            FillItemList(hDlg);
            return TRUE;
        case 0xaf3:
            g_4a7160 = 5;
            FillItemList(hDlg);
            return TRUE;
        case 0xaf4:
            g_4a7160 = 1;
            FillItemList(hDlg);
            return TRUE;
        case 0xaf5:
            g_4a7160 = 6;
            FillItemList(hDlg);
            return TRUE;
        case 0xaf6:
            g_4a7160 = 10;
            FillItemList(hDlg);
            return TRUE;
        case 0xaf7:
            g_4a7160 = 4;
            FillItemList(hDlg);
            return TRUE;
        case 0xaf8:
            g_4a7160 = 0;
            FillItemList(hDlg);
            return TRUE;
        case IDC_FIND_FIND:
            FillItemList(hDlg);
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        SetDlgItemTextA(hDlg, 0x4b4, textbin_Find("Dialog Message", "TYPE"));
        SetDlgItemTextA(hDlg, 0xaf0, textbin_Find("Dialog Message", "FOLIAGE"));
        SetDlgItemTextA(hDlg, 0xaf1, textbin_Find("Dialog Message", "DECORATIONS"));
        SetDlgItemTextA(hDlg, 0xaf2, textbin_Find("Dialog Message", "PEOPLE"));
        SetDlgItemTextA(hDlg, 0xaf3, textbin_Find("Dialog Message", "BUILDINGS"));
        SetDlgItemTextA(hDlg, 0xaf4, textbin_Find("Dialog Message", "VEHICLES"));
        SetDlgItemTextA(hDlg, 0xaf5, textbin_Find("Dialog Message", "OBJECTS"));
        SetDlgItemTextA(hDlg, 0xaf6, textbin_Find("Dialog Message", "POWERUP"));
        SetDlgItemTextA(hDlg, 0xaf7, textbin_Find("Dialog Message", "MARKERS"));
        SetDlgItemTextA(hDlg, 0xaf8, textbin_Find("Dialog Message", "ALLSSN"));
        SetDlgItemTextA(hDlg, IDC_FIND_EVENTS, textbin_Find("Dialog Message", "HIDE_NOEVENT_SSN"));
        SetDlgItemTextA(hDlg, IDC_FIND_FIND, textbin_Find("Dialog Message", "FIND"));
        SetDlgItemTextA(hDlg, 0x509, textbin_Find("Dialog Message", "CONDITION"));
        SetDlgItemTextA(hDlg, 0x50c, textbin_Find("Dialog Message", "CONDITION"));
        SetDlgItemTextA(hDlg, 0x50b, textbin_Find("Dialog Message", "EQUAL"));
        SetDlgItemTextA(hDlg, 0x50e, textbin_Find("Dialog Message", "EQUAL"));
        SetWindowTextA(hDlg, textbin_Find("Dialog Message", "SELECTSSN"));
        SetDlgItemTextA(hDlg, IDC_FIND_SELECT, textbin_Find("Dialog Message", "SELECT_MARKERS"));
        SetDlgItemTextA(hDlg, IDC_FIND_PRINT, textbin_Find("Dialog Message", "PRINT_LIST"));
        SetDlgItemTextA(hDlg, IDOK, textbin_Find("Dialog Message", "OK"));
        hCombo = GetDlgItem(hDlg, IDC_FIND_COND1);
        SendMessageA(hCombo, CB_RESETCONTENT, 0, 0);
        for (i = 0; g_4a7408[i].name; i++) {
            n = SendMessageA(hCombo, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Dialog Message", g_4a7408[i].name));
            SendMessageA(hCombo, CB_SETITEMDATA, n, g_4a7408[i].field);
        }
        SelectComboData(hCombo, g_4a716c);
        SetDlgItemInt(hDlg, 0x3e8, g_4a7170, TRUE);
        hCombo = GetDlgItem(hDlg, IDC_FIND_COND2);
        SendMessageA(hCombo, CB_RESETCONTENT, 0, 0);
        for (i = 0; g_4a7408[i].name; i++) {
            n = SendMessageA(hCombo, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Dialog Message", g_4a7408[i].name));
            SendMessageA(hCombo, CB_SETITEMDATA, n, g_4a7408[i].field);
        }
        SelectComboData(hCombo, g_4a7174);
        SetDlgItemInt(hDlg, 0x3e9, g_4a7178, TRUE);
        switch (g_4a7168) {
        case 1:
            CheckRadioButton(hDlg, IDC_FIND_SORTSSN, IDC_FIND_SORTTYPE, IDC_FIND_SORTSSN);
            break;
        case 2:
            CheckRadioButton(hDlg, IDC_FIND_SORTSSN, IDC_FIND_SORTTYPE, IDC_FIND_SORTTYPE);
            break;
        }
        switch (g_4a7160) {
        case 2:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf1);
            break;
        case 3:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf2);
            break;
        case 5:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf3);
            break;
        case 1:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf4);
            break;
        case 6:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf5);
            SendMessageA(hDlg, WM_COMMAND, 0xaf5, 0);
            break;
        case 10:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf6);
            SendMessageA(hDlg, WM_COMMAND, 0xaf6, 0);
            break;
        case 4:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf7);
            SendMessageA(hDlg, WM_COMMAND, 0xaf7, 0);
            break;
        case 0:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf8);
            SendMessageA(hDlg, WM_COMMAND, 0xaf8, 0);
            break;
        default:
            CheckRadioButton(hDlg, 0xaf0, 0xaf8, 0xaf0);
            break;
        }
        CheckDlgButton(hDlg, IDC_FIND_EVENTS, g_4a7164 != 0);
        return TRUE;
    case WM_PAINT:
        hdc = BeginPaint(hDlg, &ps);
        GetClientRect(hDlg, &rc);
        n = SendMessageA(GetDlgItem(hDlg, IDC_FIND_LIST), LB_GETCURSEL, 0, 0);
        if (n != -1) {
            GetClassFilter(hDlg);
            i = SendMessageA(GetDlgItem(hDlg, IDC_FIND_LIST), LB_GETITEMDATA, n, 0);
            if (i != -1) {
                strcpy(model, g_8c082c0[DOC.items[i].def].model);
                if (model[0])
                    med_LoadButtonImage(model, hdc, rc.right - 210, rc.top + 10);
            }
        }
        EndPaint(hDlg, &ps);
        return TRUE;
    }
    return FALSE;
}
