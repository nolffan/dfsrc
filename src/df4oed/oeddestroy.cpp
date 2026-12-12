// oeddestroy.cpp -- two modeless dialogs of the object editor: the Object
// Destroy Sequence (OBJDESTROY: plays the five stages of the destruction
// of an object) and the Results (RESULTS: a list of messages).
// Reconstructed for dfsrc from df4oed.exe (0x401680..0x401de0). The name
// of the file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <commctrl.h>
#include "oed.h"

#pragma optimize("p", on)

#define IDC_DESTROY_LENGTH      1185
#define IDC_DESTROY_SPACING     1186
#define IDC_DESTROY_SLIDER      1187
#define IDC_DESTROY_TIME        1188
#define IDC_DESTROY_TOTAL       1189
#define IDC_DESTROY_PLAY        1190
#define IDC_RESULTS_LIST        1180

#define DESTROY_TIMER           0x2345
#define WM_RESULTS_ADD          (WM_USER + 1)

HWND g_hResultsDlg;                             // 0x10fe300
HWND g_hDestroyDlg;                             // 0x10fe304

char g_DestroyText[260];                 // 0x4d0b60
int g_DestroySteps;                      // 0x4d0c60, the range of the slider
unsigned int g_DestroyTicks;             // 0x4d0c64
float g_DestroyTotal;                    // 0x4d0c68, seconds
int g_DestroyPlay;                       // 0x4d0c6c
float g_DestroyTime;                     // 0x4d0c70, seconds
float g_DestroySpacing;                  // 0x4d0c74, seconds
float g_DestroyLength;                   // 0x4d0c78, seconds

// 16.16 of a part 0..1.
#define DESTROY_FIX(f) ((f) < 0.0f ? 0 : (f) > 1.0f ? 0x10000 : (int)((f) * 65536.0f))

// 0x401680
BOOL CALLBACK DestroyDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    BOOL init = FALSE;
    BOOL text = FALSE;
    BOOL stages = FALSE;
    BOOL ret = FALSE;
    float f;

    switch (msg) {
    case WM_INITDIALOG:
        g_DestroyLength = 1.0f;
        g_DestroySpacing = 0.5f;
        g_DestroyTime = 0.0f;
        g_DestroyPlay = 0;
        SetDlgItemText(hDlg, IDC_DESTROY_PLAY, "Play");
        SetTimer(hDlg, DESTROY_TIMER, 50, NULL);
        init = TRUE;
        goto range;

    case WM_TIMER:
        if (wParam == DESTROY_TIMER && g_DestroyPlay) {
            g_DestroyTime += 0.05f;
            if (g_DestroyTime > g_DestroyTotal) {
                g_DestroyTime = 0.0f;
                SendDlgItemMessage(hDlg, IDC_DESTROY_SLIDER, TBM_SETPOS, TRUE, 0);
                text = TRUE;
            } else if ((g_DestroyTicks++ & 3) == 0) {
                SendDlgItemMessage(hDlg, IDC_DESTROY_SLIDER, TBM_SETPOS, TRUE,
                    (int)(g_DestroyTime / g_DestroyTotal * (float)g_DestroySteps));
                text = TRUE;
            }
            stages = TRUE;
        }
        ret = TRUE;
        break;

    case WM_HSCROLL:
        if ((HWND)lParam == GetDlgItem(hDlg, IDC_DESTROY_SLIDER)) {
            text = TRUE;
            stages = TRUE;
            g_DestroyTime = (float)SendDlgItemMessage(hDlg, IDC_DESTROY_SLIDER, TBM_GETPOS, 0, 0)
                / (float)g_DestroySteps * g_DestroyTotal;
        }
        ret = TRUE;
        break;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_DESTROY_LENGTH:
            GetDlgItemText(hDlg, IDC_DESTROY_LENGTH, g_DestroyText, 10);
            g_DestroyLength = (float)atof(g_DestroyText);
            break;
        case IDOK:
        case IDCANCEL:
            DestroyWindow(hDlg);
            g_hDestroyDlg = NULL;
            return TRUE;
        case IDC_DESTROY_SPACING:
            GetDlgItemText(hDlg, IDC_DESTROY_SPACING, g_DestroyText, 10);
            g_DestroySpacing = (float)atof(g_DestroyText);
            break;
        case IDC_DESTROY_PLAY:
            g_DestroyPlay = !g_DestroyPlay;
            if (g_DestroyPlay)
                SetDlgItemText(hDlg, IDC_DESTROY_PLAY, "Pause");
            else
                SetDlgItemText(hDlg, IDC_DESTROY_PLAY, "Play");
            return TRUE;
        default:
            return FALSE;
        }
        ret = TRUE;
range:
        g_DestroyTotal = g_DestroySpacing * 5.0f + g_DestroyLength;
        g_DestroySteps = (int)(g_DestroyTotal * 100.0f);
        if (g_DestroySteps < 1)
            g_DestroySteps = 1;
        SendDlgItemMessage(hDlg, IDC_DESTROY_SLIDER, TBM_SETRANGE, TRUE, MAKELONG(0, g_DestroySteps));
        SendDlgItemMessage(hDlg, IDC_DESTROY_SLIDER, TBM_SETTICFREQ, 100, 0);
        if (init) {
            sprintf(g_DestroyText, "%1.2f", g_DestroyLength);
            SetDlgItemText(hDlg, IDC_DESTROY_LENGTH, g_DestroyText);
            sprintf(g_DestroyText, "%1.2f", g_DestroySpacing);
            SetDlgItemText(hDlg, IDC_DESTROY_SPACING, g_DestroyText);
        }
        text = TRUE;
        break;

    default:
        return ret;
    }
    if (text) {
        sprintf(g_DestroyText, "%1.2f", g_DestroyTime);
        SetDlgItemText(hDlg, IDC_DESTROY_TIME, g_DestroyText);
        sprintf(g_DestroyText, "%1.2f", g_DestroyTotal);
        SetDlgItemText(hDlg, IDC_DESTROY_TOTAL, g_DestroyText);
    }
    if (stages) {
        f = (g_DestroyTime - g_DestroySpacing * 0.0f) / g_DestroyLength;
        g_CtrlRegs[CR_OBJECT_DESTROY + 1] = DESTROY_FIX(f);
        f = (g_DestroyTime - g_DestroySpacing * 1.0f) / g_DestroyLength;
        g_CtrlRegs[CR_OBJECT_DESTROY + 2] = DESTROY_FIX(f);
        f = (g_DestroyTime - g_DestroySpacing * 2.0f) / g_DestroyLength;
        g_CtrlRegs[CR_OBJECT_DESTROY + 3] = DESTROY_FIX(f);
        f = (g_DestroyTime - g_DestroySpacing * 3.0f) / g_DestroyLength;
        g_CtrlRegs[CR_OBJECT_DESTROY + 4] = DESTROY_FIX(f);
        f = (g_DestroyTime - g_DestroySpacing * 4.0f) / g_DestroyLength;
        g_CtrlRegs[CR_OBJECT_DESTROY + 5] = DESTROY_FIX(f);
        f = g_DestroyTime / (g_DestroySpacing * 4.0f + g_DestroyLength);
        g_CtrlRegs[CR_OBJECT_DESTROY + 0] = DESTROY_FIX(f);
    }
    return ret;
}

// 0x401d00
void ResultsReset(void)
{
    if (g_hResultsDlg)
        SendDlgItemMessage(g_hResultsDlg, IDC_RESULTS_LIST, LB_RESETCONTENT, 0, 0);
}

// 0x401d20
BOOL CALLBACK ResultsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            DestroyWindow(hDlg);
            g_hResultsDlg = NULL;
            return TRUE;
        }
        break;
    case WM_RESULTS_ADD:
        SendDlgItemMessage(hDlg, IDC_RESULTS_LIST, LB_ADDSTRING, 0, lParam);
        InvalidateRect(GetDlgItem(hDlg, IDC_RESULTS_LIST), NULL, FALSE);
        return TRUE;
    }
    return FALSE;
}

// 0x401da0
void ResultsAdd(const char *s)
{
    if (g_hResultsDlg)
        SendMessage(g_hResultsDlg, WM_RESULTS_ADD, 0, (LPARAM)s);
}

// 0x401dc0
void ResultsClose(void)
{
    if (g_hResultsDlg)
        DestroyWindow(g_hResultsDlg);
    g_hResultsDlg = NULL;
}
