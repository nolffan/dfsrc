// oedctrl.cpp -- the object editor: the helpers of the combo boxes and
// the name tables.
// Reconstructed for dfsrc from df4oed.exe (0x41ee10..). The name of the
// file is ours.

#include <windows.h>
#include "oed.h"

#pragma auto_inline(off)

// 0x41ee10: fills a combo box with the names of a table; the item data is
// the value.
void ComboFill(HWND hwnd, const NAMEVAL *t)
{
    int i, n;

    SendMessage(hwnd, CB_RESETCONTENT, 0, 0);
    for (i = 0; t[i].value != -1; i++) {
        n = SendMessage(hwnd, CB_ADDSTRING, 0, (LPARAM)t[i].name);
        SendMessage(hwnd, CB_SETITEMDATA, n, t[i].value);
    }
}

// 0x41ee70
void ComboFillDlg(HWND hDlg, int id, const NAMEVAL *t)
{
    ComboFill(GetDlgItem(hDlg, id), t);
}

// 0x41ee90: selects the item with the data; else the first item.
BOOL ComboSelect(HWND hwnd, int data)
{
    int n, i;

    n = SendMessage(hwnd, CB_GETCOUNT, 0, 0);
    for (i = 0; i < n; i++) {
        if (SendMessage(hwnd, CB_GETITEMDATA, i, 0) == data) {
            SendMessage(hwnd, CB_SETCURSEL, i, 0);
            return TRUE;
        }
    }
    SendMessage(hwnd, CB_SETCURSEL, 0, 0);
    return FALSE;
}

// 0x41ef10
void ComboSelectData(HWND hDlg, int id, int data)
{
    ComboSelect(GetDlgItem(hDlg, id), data);
}

// 0x41ef30: selects the first item whose data has a bit of flags.
BOOL ComboSelectFlags(HWND hDlg, int id, DWORD flags)
{
    HWND hwnd;
    int n, i;

    hwnd = GetDlgItem(hDlg, id);
    n = SendMessage(hwnd, CB_GETCOUNT, 0, 0);
    for (i = 0; i < n; i++) {
        if (flags & SendMessage(hwnd, CB_GETITEMDATA, i, 0)) {
            SendMessage(hwnd, CB_SETCURSEL, i, 0);
            return TRUE;
        }
    }
    SendMessage(hwnd, CB_SETCURSEL, 0, 0);
    return FALSE;
}

// 0x41efb0: the data of the selected item; -1 if there is none.
int ComboGetData(HWND hwnd)
{
    int i;

    i = SendMessage(hwnd, CB_GETCURSEL, 0, 0);
    if (i == CB_ERR)
        return -1;
    return SendMessage(hwnd, CB_GETITEMDATA, i, 0);
}

// 0x41efe0
int ComboGetDataDlg(HWND hDlg, int id)
{
    int i;

    i = SendDlgItemMessage(hDlg, id, CB_GETCURSEL, 0, 0);
    if (i == CB_ERR)
        return -1;
    return SendDlgItemMessage(hDlg, id, CB_GETITEMDATA, i, 0);
}

// 0x41f020: the name of a value; NULL if the table does not have it.
const char *FindName(const NAMEVAL *t, int value)
{
    int i;

    for (i = 0; t[i].value != -1; i++)
        if (t[i].value == value)
            return t[i].name;
    return NULL;
}
