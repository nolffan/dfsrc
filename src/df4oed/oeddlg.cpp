// oeddlg.cpp -- small dialogs of the object editor: GetCenter (a point,
// X Y Z), MemoryStack and StatusDialog.
// Reconstructed for dfsrc from df4oed.exe (0x4023a0..0x402590). The name
// of the file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include "oed.h"

#pragma auto_inline(off)

#define IDC_CENTER_X            2900
#define IDC_CENTER_Y            2901
#define IDC_CENTER_Z            2902
#define IDC_STATUS_TEXT         3700

float g_Center[3];                              // 0x14d57d0

// 0x4023a0
BOOL CALLBACK GetCenterDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char buf[20];

    switch (msg) {
    case WM_INITDIALOG:
        sprintf(buf, "%f", g_Center[0]);
        SetDlgItemText(hDlg, IDC_CENTER_X, buf);
        sprintf(buf, "%f", g_Center[1]);
        SetDlgItemText(hDlg, IDC_CENTER_Y, buf);
        sprintf(buf, "%f", g_Center[2]);
        SetDlgItemText(hDlg, IDC_CENTER_Z, buf);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            GetDlgItemText(hDlg, IDC_CENTER_X, buf, 18);
            g_Center[0] = (float)atof(buf);
            GetDlgItemText(hDlg, IDC_CENTER_Y, buf, 18);
            g_Center[1] = (float)atof(buf);
            GetDlgItemText(hDlg, IDC_CENTER_Z, buf, 18);
            g_Center[2] = (float)atof(buf);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// 0x402510
BOOL CALLBACK MemoryStackDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    return FALSE;
}

// 0x402520
BOOL CALLBACK StatusDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_INITDIALOG:
        SetDlgItemText(hDlg, IDC_STATUS_TEXT, "");
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// 0x411c20: five empty functions; the retail link folds them into one.
// They are in this file and not in oedinfo.cpp or oedrender.cpp, because
// cl removes a call to an empty function of the same file.
void DrawPageOverlay(HDC hdc)
{
}

void RenderHookA(void)
{
}

void RenderHookB(void)
{
}

void RenderLoadGrm(const char *name)
{
}

// InitGSys (0x4193e0) calls it with 1 (dfbhd.exe 0x5382e0).
void GSysUnknown(int v)
{
}

// gpm.cpp's ReleaseModels calls it (C linkage, as in render.h).
extern "C" void Nothing(void)
{
}
