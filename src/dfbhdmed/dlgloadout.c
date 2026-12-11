/*
 * dlgloadout.c: the "Weapon Loadouts" dialog of the mission editor.
 *
 * Range e04. The texts of this dialog come after the texts of the
 * dialog procedure 0x415350 in .data; the file can start before
 * 0x415350 (in the range before).
 */
#include <windows.h>
#include <string.h>
#include <stdlib.h>

#define IDC_LO_SCROLL 0x44a
#define IDC_LO_COMBO0 0x44b

/* A weapon definition (0x54 bytes) */
typedef struct MedWeapon {
    char name[64];
    int armory;             /* 0x40 */
    char pad[0x54 - 0x44];
} MedWeapon;

/* A mission (0x1951ec8 bytes) */
typedef struct MedMission {
    char data[0x1951ec8];
} MedMission;

char *med_444c60(char *section, char *key); // 0x444c60 (e11): a text of the text file
void med_424010(HWND combo, int kind, char *name); // 0x424010 (e05): fills a weapon combo box
void med_424510(int row, int status, HWND name, HWND combo); // 0x424510 (e05): shows a row of the weapon list

extern int g_849833c; // 0x849833c: the current mission
extern MedMission g_38a25a0[]; // 0x38a25a0: the missions
extern int *g_4bd928; // 0x4bd928: the status of each weapon while the dialog is open
extern int g_8c082a0; // 0x8c082a0: the number of weapons in the list
extern int g_8c05880; // 0x8c05880: the number of weapon definitions
extern MedWeapon g_8c058a0[]; // 0x8c058a0: the weapon definitions

/* 0x416170 */
/* near: retail puts the default return of the WM_COMMAND switch before
   the bodies of 0x44b and 0x44e (the compare chain of 0x3f7..0x44e); here
   the test of 0x44e is inverted and its body comes first. Tried: an explicit
   `default: return FALSE;` (at the end and before 0x44b), 0x44e before
   0x44b, 0x3f7 after the rows, the full code in each row case. */
BOOL CALLBACK LoadoutDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char *m = g_38a25a0[g_849833c].data;
    HWND h, hc;
    int pos, row, sel, cnt, idx, i, j;

    switch (msg) {
    case WM_VSCROLL:
        pos = GetScrollPos(GetDlgItem(hDlg, IDC_LO_SCROLL), SB_CTL);
        switch (LOWORD(wParam)) {
        case SB_LINEUP:
            pos--;
            break;
        case SB_LINEDOWN:
            pos++;
            break;
        case SB_PAGEUP:
            pos -= 8;
            break;
        case SB_PAGEDOWN:
            pos += 8;
            break;
        case SB_THUMBPOSITION:
        case SB_THUMBTRACK:
            pos = HIWORD(wParam);
            break;
        }
        if (pos < 0)
            pos = 0;
        if (pos > g_8c082a0 - 9)
            pos = g_8c082a0 - 9;
        SetScrollPos(GetDlgItem(hDlg, IDC_LO_SCROLL), SB_CTL, pos, TRUE);
        med_424510(pos, g_4bd928[pos], GetDlgItem(hDlg, 0x3e9), GetDlgItem(hDlg, 0x44b));
        pos++;
        med_424510(pos, g_4bd928[pos], GetDlgItem(hDlg, 0x3ea), GetDlgItem(hDlg, 0x44e));
        pos++;
        med_424510(pos, g_4bd928[pos], GetDlgItem(hDlg, 0x3eb), GetDlgItem(hDlg, 0x44f));
        pos++;
        med_424510(pos, g_4bd928[pos], GetDlgItem(hDlg, 0x3ec), GetDlgItem(hDlg, 0x450));
        pos++;
        med_424510(pos, g_4bd928[pos], GetDlgItem(hDlg, 0x3ed), GetDlgItem(hDlg, 0x451));
        pos++;
        med_424510(pos, g_4bd928[pos], GetDlgItem(hDlg, 0x3ee), GetDlgItem(hDlg, 0x452));
        pos++;
        med_424510(pos, g_4bd928[pos], GetDlgItem(hDlg, 0x3ef), GetDlgItem(hDlg, 0x453));
        pos++;
        med_424510(pos, g_4bd928[pos], GetDlgItem(hDlg, 0x3f0), GetDlgItem(hDlg, 0x454));
        pos++;
        med_424510(pos, g_4bd928[pos], GetDlgItem(hDlg, 0x3f1), GetDlgItem(hDlg, 0x455));
        return FALSE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        h = GetDlgItem(hDlg, 0x45a);
        sel = SendMessageA(h, CB_GETCURSEL, 0, 0);
        if (sel != -1)
            strcpy(m + 0x1f4, g_8c058a0[SendMessageA(h, CB_GETITEMDATA, sel, 0)].name);
        h = GetDlgItem(hDlg, 0x45b);
        sel = SendMessageA(h, CB_GETCURSEL, 0, 0);
        if (sel != -1)
            strcpy(m + 0x234, g_8c058a0[SendMessageA(h, CB_GETITEMDATA, sel, 0)].name);
        h = GetDlgItem(hDlg, 0x45c);
        sel = SendMessageA(h, CB_GETCURSEL, 0, 0);
        if (sel != -1)
            strcpy(m + 0x274, g_8c058a0[SendMessageA(h, CB_GETITEMDATA, sel, 0)].name);
            j = 0;
            for (i = 0; i < g_8c05880; i++) {
                if (g_8c058a0[i].armory) {
                    ((int *)(m + 0x2b4))[i] = g_4bd928[j];
                    j++;
                }
            }
            free(g_4bd928);
            g_4bd928 = NULL;
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            free(g_4bd928);
            g_4bd928 = NULL;
            EndDialog(hDlg, 1);
            return TRUE;
        case 0x3f5:
        hc = GetDlgItem(hDlg, IDC_LO_COMBO0);
        cnt = SendMessageA(hc, CB_GETCOUNT, 0, 0);
        idx = -1;
        for (i = 0; i < cnt; i++) {
            if (SendMessageA(hc, CB_GETITEMDATA, i, 0) == 1) {
                idx = i;
                break;
            }
        }
        if (idx == -1)
            break;
        SendMessageA(GetDlgItem(hDlg, 0x44b), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x44e), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x44f), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x450), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x451), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x452), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x453), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x454), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x455), CB_SETCURSEL, idx, 0);
        for (i = 0; i < g_8c082a0; i++)
            g_4bd928[i] = 1;
        break;
        case 0x3f6:
        hc = GetDlgItem(hDlg, IDC_LO_COMBO0);
        cnt = SendMessageA(hc, CB_GETCOUNT, 0, 0);
        idx = -1;
        for (i = 0; i < cnt; i++) {
            if (SendMessageA(hc, CB_GETITEMDATA, i, 0) == 0) {
                idx = i;
                break;
            }
        }
        if (idx == -1)
            break;
        SendMessageA(GetDlgItem(hDlg, 0x44b), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x44e), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x44f), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x450), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x451), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x452), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x453), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x454), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x455), CB_SETCURSEL, idx, 0);
        for (i = 0; i < g_8c082a0; i++)
            g_4bd928[i] = 0;
        break;
        case 0x3f7:
        hc = GetDlgItem(hDlg, IDC_LO_COMBO0);
        cnt = SendMessageA(hc, CB_GETCOUNT, 0, 0);
        idx = -1;
        for (i = 0; i < cnt; i++) {
            if (SendMessageA(hc, CB_GETITEMDATA, i, 0) == 2) {
                idx = i;
                break;
            }
        }
        if (idx == -1)
            break;
        SendMessageA(GetDlgItem(hDlg, 0x44b), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x44e), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x44f), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x450), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x451), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x452), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x453), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x454), CB_SETCURSEL, idx, 0);
        SendMessageA(GetDlgItem(hDlg, 0x455), CB_SETCURSEL, idx, 0);
        for (i = 0; i < g_8c082a0; i++)
            g_4bd928[i] = 2;
        break;
        case 0x44b: row = 0; goto change;
        case 0x44e: row = 1; goto change;
        case 0x44f: row = 2; goto change;
        case 0x450: row = 3; goto change;
        case 0x451: row = 4; goto change;
        case 0x452: row = 5; goto change;
        case 0x453: row = 6; goto change;
        case 0x454: row = 7; goto change;
        case 0x455: row = 8;
        change:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                row += GetScrollPos(GetDlgItem(hDlg, IDC_LO_SCROLL), SB_CTL);
                sel = SendMessageA(GetDlgItem(hDlg, LOWORD(wParam)), CB_GETCURSEL, 0, 0);
                if (sel != -1)
                    g_4bd928[row] = SendMessageA(GetDlgItem(hDlg, LOWORD(wParam)), CB_GETITEMDATA, sel, 0);
            }
            break;
        }
        break;

    case WM_INITDIALOG:
        SetDlgItemTextA(hDlg, 1118, med_444c60("Dialog Message", "LOADOUT_SP"));
        SetDlgItemTextA(hDlg, 1111, med_444c60("Dialog Message", "PRIMARY"));
        SetDlgItemTextA(hDlg, 1112, med_444c60("Dialog Message", "SIDEARM"));
        SetDlgItemTextA(hDlg, 1113, med_444c60("Dialog Message", "EXPLOSIVES"));
        SetDlgItemTextA(hDlg, 1117, med_444c60("Dialog Message", "LOADOUT_RESTRICT"));
        SetDlgItemTextA(hDlg, 1100, med_444c60("Dialog Message", "WEAPON"));
        SetDlgItemTextA(hDlg, 1101, med_444c60("Dialog Message", "STATUS"));
        SetDlgItemTextA(hDlg, 1013, med_444c60("Dialog Message", "WEAPONS_ON"));
        SetDlgItemTextA(hDlg, 1014, med_444c60("Dialog Message", "WEAPONS_OFF"));
        SetDlgItemTextA(hDlg, 1015, med_444c60("Dialog Message", "WEAPONS_ARMORY"));
        SetDlgItemTextA(hDlg, 1, med_444c60("Dialog Message", "OK"));
        SetDlgItemTextA(hDlg, 2, med_444c60("Dialog Message", "CANCEL"));
        med_424010(GetDlgItem(hDlg, 0x45a), 1, m + 0x1f4);
        med_424010(GetDlgItem(hDlg, 0x45b), 2, m + 0x234);
        med_424010(GetDlgItem(hDlg, 0x45c), 0, m + 0x274);
        g_4bd928 = (int *)malloc(g_8c082a0 * 4);
        memset(g_4bd928, 0, g_8c082a0 * 4);
        j = 0;
        for (i = 0; i < g_8c05880; i++) {
            if (g_8c058a0[i].armory) {
                g_4bd928[j] = ((int *)(m + 0x2b4))[i];
                j++;
            }
        }
        cnt = g_8c082a0 - 9;
        if (cnt < 0)
            cnt = 0;
        SetScrollRange(GetDlgItem(hDlg, IDC_LO_SCROLL), SB_CTL, 0, cnt, FALSE);
        med_424510(0, g_4bd928[0], GetDlgItem(hDlg, 0x3e9), GetDlgItem(hDlg, 0x44b));
        med_424510(1, g_4bd928[1], GetDlgItem(hDlg, 0x3ea), GetDlgItem(hDlg, 0x44e));
        med_424510(2, g_4bd928[2], GetDlgItem(hDlg, 0x3eb), GetDlgItem(hDlg, 0x44f));
        med_424510(3, g_4bd928[3], GetDlgItem(hDlg, 0x3ec), GetDlgItem(hDlg, 0x450));
        med_424510(4, g_4bd928[4], GetDlgItem(hDlg, 0x3ed), GetDlgItem(hDlg, 0x451));
        med_424510(5, g_4bd928[5], GetDlgItem(hDlg, 0x3ee), GetDlgItem(hDlg, 0x452));
        med_424510(6, g_4bd928[6], GetDlgItem(hDlg, 0x3ef), GetDlgItem(hDlg, 0x453));
        med_424510(7, g_4bd928[7], GetDlgItem(hDlg, 0x3f0), GetDlgItem(hDlg, 0x454));
        med_424510(8, g_4bd928[8], GetDlgItem(hDlg, 0x3f1), GetDlgItem(hDlg, 0x455));
        break;
    }
    return FALSE;
}
