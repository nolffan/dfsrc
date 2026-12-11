/* meddlg.c -- dialogs of the mission editor: the item attributes
 * (dialog 102), the numeric move/copy (NUMERICMC) and the waypoint list
 * (EDITWAYPOINTS).
 * Reconstructed for dfsrc from dfbhdmed.exe (0x409280..0x40f16e). These
 * three functions are a part of a larger C file of the editor (the
 * main window and the dialogs, 0x401000..0x41fe16): its string run
 * and its use of "Dialog Message" continue before and after them.
 */

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The waypoint lists of a mission (0x60c bytes). */
typedef struct WAYPOINT {
    char name[0x500];                           /* +0x000 */
    unsigned int flags;                         /* +0x500: 1 no loop, 2 blue team, 4 red team */
    int color;                                  /* +0x504: the item data of the colour combo */
    int count;                                  /* +0x508 */
    int points[64];                             /* +0x50c: the SSNs of the markers */
} WAYPOINT;

/* An item of a mission (0x17c bytes). */
typedef struct MEDITEM {
    int type;                                   /* +0x000 */
    char unknown004[0x17c - 0x4];
} MEDITEM;

/* A mission (0x1951ec8 bytes). */
typedef struct MISSION {
    char unknown0000000[0x15c137c];
    int numitems;                               /* +0x15c137c */
    MEDITEM items[8096];                        /* +0x15c1380 */
    int numsel;                                 /* +0x18b0500 */
    int sel[8096];                              /* +0x18b0504: the selected items */
    WAYPOINT waypoints[128];                    /* +0x18b8384 */
    char unknown18e8984[0x1951ec8 - 0x18e8984];
} MISSION;

/* The editor (0x8498380): the main window and the state of each mission. */
typedef struct MEDAPP {
    char unknown000000[0x20];
    HWND hwndMap;                               /* +0x000020 */
    char unknown000024[0x758670 - 0x24];
    int modified[1];                            /* +0x758670: one for each mission */
} MEDAPP;

/* A colour of the combo boxes (0x24 bytes). */
typedef struct MEDCOLOR {
    char name[0x20];                            /* +0x00: the key in "Colors" */
    int value;                                  /* +0x20 */
} MEDCOLOR;

#define NUM_COLORS          23

extern MISSION g_38a25a0[];                                     /* 0x38a25a0, the missions */
extern int g_849833c;                                           /* 0x849833c, the current mission */
extern MEDCOLOR g_4a8644[NUM_COLORS];                           /* 0x4a8644, the colours */

char *med_444c60(char *section, char *key);                     /* 0x444c60 (e10?), a text of the language file */
MEDAPP *med_425ae0(void);                                       /* 0x425ae0, the editor */
int med_43d280(MISSION *m, int ssn);                            /* 0x43d280, select an item */
void med_43eae0(HWND combo, int data);                          /* 0x43eae0, select the combo entry with this item data */
void med_41c830(HWND hDlg, MISSION *m);                         /* 0x41c830, print the waypoint list to a text file */

#define CURMISSION          g_38a25a0[g_849833c]

/* The control ids of NUMERICMC (dfbhdmed.rc). */
#define IDC_NUM_DX          3000
#define IDC_NUM_DY          3001
#define IDC_NUM_DZ          3002
#define IDC_NUM_COPY        3003
#define IDC_NUM_MOVE        3004
#define IDC_NUM_DXFRAC      3010
#define IDC_NUM_DYFRAC      3011
#define IDC_NUM_DZFRAC      3012

/* The result of NUMERICMC: move (1) or copy (0), the offsets in 16.16
 * fixed point, and 1 when the user cancelled. */
int g_NumMove;                                                  /* 0x8c09c40 */
int g_NumDX;                                                    /* 0x8c09c44 */
int g_NumDY;                                                    /* 0x8c09c48 */
int g_NumDZ;                                                    /* 0x8c09c4c */
int g_NumCancel;                                                /* 0x8c09c50 */

/* 0x40e110 */
BOOL CALLBACK NumericMCDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char buf[100];

    switch (msg) {
    case WM_INITDIALOG:
        if (g_NumMove)
            CheckRadioButton(hDlg, IDC_NUM_COPY, IDC_NUM_MOVE, IDC_NUM_MOVE);
        else
            CheckRadioButton(hDlg, IDC_NUM_COPY, IDC_NUM_MOVE, IDC_NUM_COPY);
        sprintf(buf, "%i", g_NumDX >> 16);
        SetDlgItemText(hDlg, IDC_NUM_DX, buf);
        sprintf(buf, "%i", g_NumDY >> 16);
        SetDlgItemText(hDlg, IDC_NUM_DY, buf);
        sprintf(buf, "%i", g_NumDZ >> 16);
        SetDlgItemText(hDlg, IDC_NUM_DZ, buf);
        sprintf(buf, "%i", g_NumDX & 0xffff);
        SetDlgItemText(hDlg, IDC_NUM_DXFRAC, buf);
        sprintf(buf, "%i", g_NumDY & 0xffff);
        SetDlgItemText(hDlg, IDC_NUM_DYFRAC, buf);
        sprintf(buf, "%i", g_NumDZ & 0xffff);
        SetDlgItemText(hDlg, IDC_NUM_DZFRAC, buf);
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            g_NumMove = IsDlgButtonChecked(hDlg, IDC_NUM_MOVE) == BST_CHECKED;
            GetDlgItemText(hDlg, IDC_NUM_DX, buf, 98);
            g_NumDX = atoi(buf) << 16;
            GetDlgItemText(hDlg, IDC_NUM_DXFRAC, buf, 98);
            g_NumDX += atoi(buf) & 0xffff;
            GetDlgItemText(hDlg, IDC_NUM_DY, buf, 98);
            g_NumDY = atoi(buf) << 16;
            GetDlgItemText(hDlg, IDC_NUM_DYFRAC, buf, 98);
            g_NumDY += atoi(buf) & 0xffff;
            GetDlgItemText(hDlg, IDC_NUM_DZ, buf, 98);
            g_NumDZ = atoi(buf) << 16;
            GetDlgItemText(hDlg, IDC_NUM_DZFRAC, buf, 98);
            g_NumDZ += atoi(buf) & 0xffff;
            g_NumCancel = 0;
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            g_NumCancel = 1;
            EndDialog(hDlg, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

/* The control ids of EDITWAYPOINTS (dfbhdmed.rc). */
#define IDC_WP_COLORTEXT    1000
#define IDC_WP_DESCTEXT     1194
#define IDC_WP_LIST         4100
#define IDC_WP_NAME         4101
#define IDC_WP_SIZE         4102
#define IDC_WP_SELECT       4104
#define IDC_WP_COLOR        4105
#define IDC_WP_NOLOOP       4106
#define IDC_WP_BLUE         4107
#define IDC_WP_RED          4108
#define IDC_WP_PRINT        4109

int g_4bd920;                                                   /* 0x4bd920, 1: do not save the controls */
int g_4bd934;                                                   /* 0x4bd934, the current waypoint list */

/* Copy the controls of EDITWAYPOINTS into the current waypoint list. */
static __inline void SaveWaypoint(HWND hDlg)
{
    char text[300];
    int sel;
    WAYPOINT *wp = &CURMISSION.waypoints[g_4bd934];

    GetDlgItemText(hDlg, IDC_WP_NAME, text, 250);
    strcpy(wp->name, text);
    sel = SendDlgItemMessage(hDlg, IDC_WP_COLOR, CB_GETCURSEL, 0, 0);
    wp->color = SendDlgItemMessage(hDlg, IDC_WP_COLOR, CB_GETITEMDATA, sel, 0);
    if (IsDlgButtonChecked(hDlg, IDC_WP_NOLOOP) == BST_CHECKED)
        wp->flags |= 1;
    else
        wp->flags &= ~1;
    if (IsDlgButtonChecked(hDlg, IDC_WP_BLUE) == BST_CHECKED)
        wp->flags |= 2;
    else
        wp->flags &= ~2;
    if (IsDlgButtonChecked(hDlg, IDC_WP_RED) == BST_CHECKED)
        wp->flags |= 4;
    else
        wp->flags &= ~4;
}

/* 0x40e3e0 */
BOOL CALLBACK EditWaypointsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HWND combo;
    int n;
    int i;
    char text[256];

    switch (msg) {
    case WM_INITDIALOG:
        SetWindowText(hDlg, med_444c60("Dialog Message", "WAYPOINTS"));
        SetDlgItemText(hDlg, IDC_WP_DESCTEXT, med_444c60("Dialog Message", "DESCRIPTION"));
        SetDlgItemText(hDlg, IDC_WP_COLORTEXT, med_444c60("Dialog Message", "COLOR"));
        SetDlgItemText(hDlg, IDC_WP_NOLOOP, med_444c60("Dialog Message", "WAYPOINT_NOLOOP"));
        SetDlgItemText(hDlg, IDC_WP_BLUE, med_444c60("Dialog Message", "WAYPOINT_BLUE"));
        SetDlgItemText(hDlg, IDC_WP_RED, med_444c60("Dialog Message", "WAYPOINT_RED"));
        SetDlgItemText(hDlg, IDC_WP_SELECT, med_444c60("Dialog Message", "SELECT_MARKERS"));
        SetDlgItemText(hDlg, IDC_WP_PRINT, med_444c60("Dialog Message", "PRINT_LIST"));
        SetDlgItemText(hDlg, IDOK, med_444c60("Dialog Message", "OK"));
        for (n = 1; n < 128; n++) {
            sprintf(text, "%2i - %s", n, CURMISSION.waypoints[n].name);
            SendMessage(GetDlgItem(hDlg, IDC_WP_LIST), LB_ADDSTRING, 0, (LPARAM)text);
        }
        SendMessage(GetDlgItem(hDlg, IDC_WP_LIST), LB_SETCURSEL, 0, 0);
        combo = GetDlgItem(hDlg, IDC_WP_COLOR);
        for (i = 0; i < NUM_COLORS; i++) {
            n = SendMessage(combo, CB_ADDSTRING, 0, (LPARAM)med_444c60("Colors", g_4a8644[i].name));
            SendMessage(combo, CB_SETITEMDATA, n, i);
        }
        /* retail bug: i is NUM_COLORS here, not the first waypoint list */
        med_43eae0(combo, CURMISSION.waypoints[i].color);
        CheckDlgButton(hDlg, IDC_WP_NOLOOP, CURMISSION.waypoints[i].flags & 1);
        CheckDlgButton(hDlg, IDC_WP_BLUE, (CURMISSION.waypoints[i].flags >> 1) & 1);
        CheckDlgButton(hDlg, IDC_WP_RED, (CURMISSION.waypoints[i].flags >> 2) & 1);
        g_4bd934 = 1;
        g_4bd920 = 1;
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            med_425ae0()->modified[g_849833c] = 1;
            SaveWaypoint(hDlg);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            SaveWaypoint(hDlg);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_WP_LIST:
            if (!g_4bd920)
                SaveWaypoint(hDlg);
            else
                g_4bd920 = 0;
            g_4bd934 = SendMessage(GetDlgItem(hDlg, IDC_WP_LIST), LB_GETCURSEL, 0, 0) + 1;
            if (g_4bd934 >= 125 && g_4bd934 <= 127) {
                EnableWindow(GetDlgItem(hDlg, IDC_WP_NAME), FALSE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_COLOR), FALSE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_NOLOOP), FALSE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_BLUE), FALSE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_RED), FALSE);
            } else {
                EnableWindow(GetDlgItem(hDlg, IDC_WP_NAME), TRUE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_COLOR), TRUE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_NOLOOP), TRUE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_BLUE), TRUE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_RED), TRUE);
            }
            sprintf(text, med_444c60("Dialog Message", "SIZE"), CURMISSION.waypoints[g_4bd934].count);
            SetWindowText(GetDlgItem(hDlg, IDC_WP_SIZE), text);
            med_43eae0(GetDlgItem(hDlg, IDC_WP_COLOR), CURMISSION.waypoints[g_4bd934].color);
            CheckDlgButton(hDlg, IDC_WP_NOLOOP, CURMISSION.waypoints[g_4bd934].flags & 1);
            CheckDlgButton(hDlg, IDC_WP_BLUE, (CURMISSION.waypoints[g_4bd934].flags >> 1) & 1);
            CheckDlgButton(hDlg, IDC_WP_RED, (CURMISSION.waypoints[g_4bd934].flags >> 2) & 1);
            SetWindowText(GetDlgItem(hDlg, IDC_WP_NAME), CURMISSION.waypoints[g_4bd934].name);
            return TRUE;
        case IDC_WP_NAME:
            if (HIWORD(wParam) == EN_CHANGE && !g_4bd920) {
                SaveWaypoint(hDlg);
                SendDlgItemMessage(hDlg, IDC_WP_LIST, LB_DELETESTRING, g_4bd934 - 1, 0);
                sprintf(text, "%2i - %s", g_4bd934, CURMISSION.waypoints[g_4bd934].name);
                SendDlgItemMessage(hDlg, IDC_WP_LIST, LB_INSERTSTRING, g_4bd934 - 1, (LPARAM)text);
                SendDlgItemMessage(hDlg, IDC_WP_LIST, LB_SETCURSEL, g_4bd934 - 1, 0);
            }
            return TRUE;
        case IDC_WP_SELECT:
            SaveWaypoint(hDlg);
            for (i = 0; i < CURMISSION.waypoints[g_4bd934].count; i++)
                med_43d280(&CURMISSION, CURMISSION.waypoints[g_4bd934].points[i]);
            InvalidateRect(med_425ae0()->hwndMap, NULL, FALSE);
            UpdateWindow(med_425ae0()->hwndMap);
            return TRUE;
        case IDC_WP_PRINT:
            med_41c830(hDlg, &CURMISSION);
            return TRUE;
        case IDC_WP_COLOR:
            if (HIWORD(wParam) == CBN_SELCHANGE && !g_4bd920) {
                SaveWaypoint(hDlg);
                InvalidateRect(med_425ae0()->hwndMap, NULL, FALSE);
                UpdateWindow(med_425ae0()->hwndMap);
            }
            return TRUE;
        case IDC_WP_NOLOOP:
            if (!g_4bd920) {
                SaveWaypoint(hDlg);
                InvalidateRect(med_425ae0()->hwndMap, NULL, FALSE);
                UpdateWindow(med_425ae0()->hwndMap);
            }
            return TRUE;
        }
        break;
    }
    return FALSE;
}
