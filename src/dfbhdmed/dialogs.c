/*
 * dialogs.c: dialog procedures of the mission editor (0x40f170..0x415345).
 * The area triggers, the groups, the events with their triggers and
 * actions, the layers, the about box, the briefing, the group rotation,
 * the terrain tiles.
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the texts (textbin.c) */
char *med_444c60(const char *section, const char *key); /* 0x444c60 */

/* the main window of the editor (the value of med_425ae0) */
typedef struct MedApp {
    char pad0[0x20];
    HWND hwndMap;                       /* +0x20: the 2D map */
    char pad24[0x758670 - 0x24];
    int modified[3];                    /* +0x758670: one for each document */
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
    char pad4[0x40];
    int group;                          /* +0x44 */
    char pad48[4];
    int area;                           /* +0x4c: the area trigger of a marker */
    char pad50[0x17c - 0x50];
} MedItem;                              /* 0x17c */

/* an open mission document */
typedef struct MedDoc {
    char pad0[0x15c137c];
    int numItems;                       /* +0x15c137c */
    MedItem items[8096];                /* +0x15c1380 */
    char pad18b0500[0x18e8984 - 0x18b0500];
    MedGroup groups[64];                /* +0x18e8984 */
    char pad18ecd84[0x1946f0c - 0x18ecd84];
    MedArea areas[100];                 /* +0x1946f0c */
    char pad194e8ec[0x1951ec8 - 0x194e8ec];
} MedDoc;                               /* 0x1951ec8 */

extern MedDoc g_38a25a0[3];             /* 0x38a25a0: the documents */
extern int g_849833c;                   /* 0x849833c: the current document */

#define DOC (g_38a25a0[g_849833c])

MedApp *med_425ae0(void);               /* 0x425ae0 */
void med_41c6d0(HWND hDlg, MedDoc *doc); /* 0x41c6d0: print the area triggers */
void med_43d280(MedDoc *doc, int item); /* 0x43d280: select an item */
void med_41c570(HWND hDlg, MedDoc *doc); /* 0x41c570: print the groups */
int med_419820(MedDoc *doc, int item);  /* 0x419820: an item that can be selected */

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

static void SaveArea(HWND hDlg)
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
   inner switch. */
BOOL CALLBACK AreaTriggersDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char line[256];
    int i;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_AREA_PRINT:
            med_41c6d0(hDlg, &DOC);
            return TRUE;
        case IDCANCEL:
            SaveArea(hDlg);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDOK:
            med_425ae0()->modified[g_849833c] = 1;
            SaveArea(hDlg);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_AREA_SELECTMARKERS:
            SaveArea(hDlg);
            for (i = 0; i < DOC.numItems; i++) {
                if (DOC.items[i].type == 0x177d && DOC.items[i].area == g_4bd940)
                    med_43d280(&DOC, i);
            }
            InvalidateRect(med_425ae0()->hwndMap, NULL, FALSE);
            UpdateWindow(med_425ae0()->hwndMap);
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
                InvalidateRect(med_425ae0()->hwndMap, NULL, FALSE);
                UpdateWindow(med_425ae0()->hwndMap);
            }
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        SetWindowTextA(hDlg, med_444c60("Dialog Message", "AREA_TRIGGERS"));
        SetDlgItemTextA(hDlg, IDC_AREA_DESCLABEL, med_444c60("Dialog Message", "DESCRIPTION"));
        SetDlgItemTextA(hDlg, 0x3e8, med_444c60("Dialog Message", "COLOR"));
        SetDlgItemTextA(hDlg, IDC_AREA_MISSION, med_444c60("Dialog Message", "MISSION_AREA"));
        SetDlgItemTextA(hDlg, IDC_AREA_SELECTMARKERS, med_444c60("Dialog Message", "SELECT_MARKERS"));
        SetDlgItemTextA(hDlg, IDC_AREA_PRINT, med_444c60("Dialog Message", "PRINT_LIST"));
        SetDlgItemTextA(hDlg, IDOK, med_444c60("Dialog Message", "OK"));
        for (i = 1; i < 100; i++) {
            sprintf(line, "%2i - %s", i, DOC.areas[i].name);
            SendMessageA(GetDlgItem(hDlg, IDC_AREA_LIST), LB_ADDSTRING, 0, (LPARAM)line);
        }
        SendMessageA(GetDlgItem(hDlg, IDC_AREA_LIST), LB_SETCURSEL, 0, 0);
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "ORANGE"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "BLACK"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "YELLOW"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "RED"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "GREEN"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "BLUE"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "GRAY"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "LTGRAY"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "PURPLE"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "CYAN"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "BROWN"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "AQUA"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "INDIGO"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "TAN"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "TEAL"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "DARKRED"));
        SendDlgItemMessageA(hDlg, IDC_AREA_COLOR, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", "WHITE"));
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

static void SaveGroup(HWND hDlg)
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
            sprintf(line, med_444c60("Dialog Message", "SIZE"), DOC.groups[g_4bd91c].size);
            SetWindowTextA(GetDlgItem(hDlg, IDC_GROUP_SIZE), line);
            SendMessageA(GetDlgItem(hDlg, IDC_GROUP_RESOURCE), CB_SETCURSEL, DOC.groups[g_4bd91c].resource, 0);
            CheckDlgButton(hDlg, IDC_GROUP_FLAG1, DOC.groups[g_4bd91c].flags & 1);
            CheckDlgButton(hDlg, IDC_GROUP_FLAG2, (DOC.groups[g_4bd91c].flags >> 1) & 1);
            SetWindowTextA(GetDlgItem(hDlg, IDC_GROUP_NAME), DOC.groups[g_4bd91c].name);
            return TRUE;
        case IDOK:
            med_425ae0()->modified[g_849833c] = 1;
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
            med_41c570(hDlg, &DOC);
            return TRUE;
        case IDC_GROUP_SELECT:
            for (i = 0; i < DOC.numItems; i++) {
                if (DOC.items[i].group == g_4bd91c && med_419820(&DOC, i))
                    med_43d280(&DOC, i);
            }
            InvalidateRect(med_425ae0()->hwndMap, NULL, FALSE);
            UpdateWindow(med_425ae0()->hwndMap);
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        SetWindowTextA(hDlg, med_444c60("Dialog Message", "GROUPS"));
        SetDlgItemTextA(hDlg, IDC_GROUP_DESCLABEL, med_444c60("Dialog Message", "DESCRIPTION"));
        SetDlgItemTextA(hDlg, IDC_GROUP_SELECT, med_444c60("Dialog Message", "SELECT_MEMBERS"));
        SetDlgItemTextA(hDlg, IDC_GROUP_PRINT, med_444c60("Dialog Message", "PRINT_LIST"));
        SetDlgItemTextA(hDlg, IDOK, med_444c60("Dialog Message", "OK"));
        for (i = 1; i < 64; i++) {
            sprintf(line, "%2i - %s", i, DOC.groups[i].name);
            SendMessageA(GetDlgItem(hDlg, IDC_GROUP_LIST), LB_ADDSTRING, 0, (LPARAM)line);
        }
        SendMessageA(GetDlgItem(hDlg, IDC_GROUP_LIST), LB_SETCURSEL, 0, 1);
        SendMessageA(GetDlgItem(hDlg, IDC_GROUP_RESOURCE), CB_ADDSTRING, 0, (LPARAM)med_444c60("Med Resources", "NONE"));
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
        SetWindowTextA(hDlg, med_444c60("Dialog Message", "ABOUT"));
        SetDlgItemTextA(hDlg, 0x434, med_444c60("Dialog Message", "ABOUT_MED"));
        SetDlgItemTextA(hDlg, 0x433, med_444c60("Dialog Message", "ABOUT_VERSION"));
        SetDlgItemTextA(hDlg, 0x4e5, "2.06b");
        SetDlgItemTextA(hDlg, 0x431, med_444c60("Dialog Message", "ABOUT_CODER"));
        SetDlgItemTextA(hDlg, 0x432, med_444c60("Dialog Message", "ABOUT_COPYRIGHT"));
        SetDlgItemTextA(hDlg, 0x435, med_444c60("Dialog Message", "ABOUT_HELP"));
        return TRUE;
    }
    return FALSE;
}
