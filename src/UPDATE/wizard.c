/*
 * wizard.c -- the dialogs of the NovaLogic Update Wizard: the welcome page,
 * the progress page, the license and the "Contacting" animation.
 *
 * One of the three C objects of Visual C++ 6.0 (cl 12.00.8168).
 */
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock.h>
#include "update.h"

/* 0x403ab0: the first page: what the update does */
BOOL CALLBACK WelcomeDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char s1[128];
    char s2[128];
    char s3[128];
    HWND h;
    HWND hText;
    DWORD mins;
    DWORD hours;

    switch (msg) {
    case WM_INITDIALOG:
        CenterWindow(hDlg);
        SetWindowText(hDlg, szTitle);
        h = GetDlgItem(hDlg, 0x3ea);
        SetWindowText(h, szWelcome);
        h = GetDlgItem(hDlg, 0x3eb);
        SetWindowText(h, szClickNext);
        if (g_hwndApp != (HWND)-1) {
            hText = GetDlgItem(hDlg, 0x3ec);
            sprintf(s1, "%s", szWillClose);
            sprintf(s2, s1, g_upd.product);
            SetWindowText(hText, s2);
        }
        if (!g_upd.pack) {
            sprintf(s2, "%s", szBytesToGet);
            sprintf(s1, s2, g_upd.totalBytes);
            h = GetDlgItem(hDlg, 0x3ed);
            SetWindowText(h, s1);
        } else {
            h = GetDlgItem(hDlg, 0x3ed);
            SetWindowText(h, szForcePack);
            EnableWindow(GetDlgItem(hDlg, 0x3fe), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x3ff), FALSE);
        }
        h = GetDlgItem(hDlg, 0x400);
        SetWindowText(h, szCompressQ);
        h = GetDlgItem(hDlg, 0x3fe);
        SetWindowText(h, szYes);
        h = GetDlgItem(hDlg, 0x3ff);
        SetWindowText(h, szNo);
        if (!g_upd.compress)
            CheckRadioButton(hDlg, 0x3fe, 0x3ff, 0x3ff);
        else
            CheckRadioButton(hDlg, 0x3fe, 0x3ff, 0x3fe);

        s1[0] = 0;
        h = GetDlgItem(hDlg, 0x409);
        mins = g_upd.totalBytes / 2304 / 60;
        hours = mins / 60;
        mins = mins % 60;
        if (hours > 1)
            sprintf(s1, "%d %s", hours, szHours);
        else if (hours == 1)
            sprintf(s1, "%d %s", hours, szHour);
        if (s1[0])
            sprintf(s2, "%s %d %s", s1, mins, szMinutes);
        else if (mins)
            sprintf(s2, "%d %s", mins, szMinutes);
        else
            sprintf(s2, szLessMinute);
        sprintf(s3, "%s %s", szDlTime288, s2);
        SetWindowText(h, s3);

        s1[0] = 0;
        h = GetDlgItem(hDlg, 0x40a);
        mins = g_upd.totalBytes / 5760 / 60;
        hours = mins / 60;
        mins = mins % 60;
        if (hours > 1)
            sprintf(s1, "%d %s", hours, szHours);
        else if (hours == 1)
            sprintf(s1, "%d %s", hours, szHour);
        if (s1[0])
            sprintf(s2, "%s %d %s", s1, mins, szMinutes);
        else if (mins)
            sprintf(s2, "%d %s", mins, szMinutes);
        else
            sprintf(s2, szLessMinute);
        sprintf(s3, "%s %s", szDlTimeIsdn, s2);
        SetWindowText(h, s3);
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 0x402:
            if (IsDlgButtonChecked(hDlg, 0x3fe))
                g_upd.compress = 1;
            EndDialog(hDlg, 1);
            return TRUE;
        case 0x401:
            EndDialog(hDlg, 0);
            return TRUE;
        }
    }
    return FALSE;
}

/* 0x403ed0: the connect step: now only goes to the download step */
static int Wiz_ConnectStep(HWND hDlg)
{
    PostMessage(g_upd.hwndDlg, WM_WIZ_DOWNLOAD, 0, 0);
    return 1;
}

/* 0x403ef0: the progress page: each step is a message to it */
BOOL CALLBACK ProgressDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    static int s_connect;
    static int s_download;
    static int s_cleanup;
    static int s_done;
    static int s_pack;
    char buf[128];
    HWND h;
    int i;

    switch (msg) {
    case WM_INITDIALOG:
        s_connect = 0;
        s_download = 0;
        s_cleanup = 0;
        s_done = 0;
        s_pack = 0;
        g_upd.hwndDlg = hDlg;
        CenterWindow(hDlg);
        EnableWindow(GetDlgItem(hDlg, 0x402), FALSE);
        if (lParam && *(char *)lParam) {
            /* RETAIL BUG: "%d" takes the string szTerritory */
            sprintf(buf, "%s - %d [%s]", szTitle, szTerritory, (char *)lParam);
            SetWindowText(hDlg, buf);
            buf[0] = 0;
        } else {
            SetWindowText(hDlg, szTitle);
        }
        h = GetDlgItem(hDlg, 0x3ec);
        SetWindowText(h, NULL);
        h = GetDlgItem(hDlg, 0x3ed);
        SetWindowText(h, NULL);
        h = GetDlgItem(hDlg, 0x3f3);
        SetWindowText(h, "0%");
        h = GetDlgItem(hDlg, 0x3f5);
        SetWindowText(h, "0%");
        h = GetDlgItem(hDlg, 0x3f6);
        SetWindowText(h, szBytesFile);
        h = GetDlgItem(hDlg, 0x3f7);
        SetWindowText(h, szBytesTotal);
        h = GetDlgItem(hDlg, 0x3f8);
        SetWindowText(h, szTimeLeft);
        h = GetDlgItem(hDlg, 0x3f9);
        SetWindowText(h, szRate);
        h = GetDlgItem(hDlg, 0x404);
        SetWindowText(h, szPctFile);
        h = GetDlgItem(hDlg, 0x405);
        SetWindowText(h, szPctAll);
        h = GetDlgItem(hDlg, 0x3f2);
        SendMessage(h, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
        SendMessage(h, PBM_SETSTEP, 1, 0);
        SendMessage(h, PBM_SETPOS, 0, 0);
        if (g_hwndApp != (HWND)-1) {
            PostMessage(g_hwndApp, WM_CLOSE, 0, 0);
            Sleep(1000);
            for (;;) {
                for (i = 5; i; i--) {
                    if (!IsWindow(g_hwndApp))
                        break;
                    Sleep(3000);
                }
                if (!IsWindow(g_hwndApp))
                    break;
                sprintf(buf, "%s", szAttemptsClose);
                sprintf(g_msg, buf, g_upd.product, g_upd.product);
                MessageBox(NULL, g_msg, szTitle, MB_OK);
            }
            g_upd.run = 1;
        }
        if (!g_upd.pack) {
            if (Wiz_Start(hDlg))
                PostMessage(g_upd.hwndDlg, WM_WIZ_CONNECT, 0, 0);
        } else {
            PostMessage(g_upd.hwndDlg, WM_WIZ_PACK, 0, 0);
        }
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 0x402:
            Ftp_EndTransfer(g_hwndMain);
            Wiz_FtpClose();
            PostMessage(g_hwndMain, WM_MAIN_CLOSE, 0, 0);
            DestroyWindow(hDlg);
            return TRUE;
        case 0x401:
            if (MessageBox(NULL, szCancelQLong, szTitle,
                           MB_YESNO | MB_ICONEXCLAMATION) == IDNO)
                return TRUE;
            Ftp_EndTransfer(g_hwndMain);
            Wiz_FtpClose();
            g_upd.cancel = 1;
            PostMessage(g_hwndMain, WM_MAIN_CLOSE, 0, 0);
            PostMessage(g_hwndMain, WM_FTP_CANCEL, 0, 0);
            DestroyWindow(hDlg);
            return TRUE;
        }
        break;

    case WM_WIZ_CONNECT:
        if (s_connect)
            return TRUE;
        s_connect = 1;
        h = GetDlgItem(hDlg, 0x3ec);
        if (g_upd.status == -1) {
            SetWindowText(h, szErrorOccured);
            return TRUE;
        }
        SetWindowText(h, szContacting);
        Wiz_ConnectStep(hDlg);
        SetWindowText(h, NULL);
        return TRUE;

    case WM_WIZ_DOWNLOAD:
        if (s_download)
            return TRUE;
        s_download = 1;
        h = GetDlgItem(hDlg, 0x3ec);
        if (g_upd.status == -1) {
            SetWindowText(h, szErrorOccured);
            return TRUE;
        }
        SetWindowText(h, szDownloading);
        Wiz_Download();
        return TRUE;

    case WM_WIZ_CLEANUP:
        if (s_cleanup)
            return TRUE;
        s_cleanup = 1;
        h = GetDlgItem(hDlg, 0x3ed);
        if (g_upd.status == -1) {
            SetWindowText(h, szErrorOccured);
            return TRUE;
        }
        SetWindowText(h, szCleaningUp);
        Wiz_Cleanup();
        return TRUE;

    case WM_WIZ_DONE:
        if (s_done)
            return TRUE;
        s_done = 1;
        if (g_upd.territory[0]) {
            DestroyWindow(hDlg);
            PostMessage(g_hwndMain, WM_MAIN_INFO, 0, (LPARAM)g_upd.territory);
            return TRUE;
        }
        if (g_upd.status == -1) {
            h = GetDlgItem(hDlg, 0x3ed);
            SetWindowText(h, szErrorOccured);
        } else {
            h = GetDlgItem(hDlg, 0x3ed);
            SetWindowText(h, szComplete);
            EnableWindow(GetDlgItem(hDlg, 0x401), FALSE);
            EnableWindow(GetDlgItem(hDlg, 0x402), TRUE);
        }
        if (g_upd.flags & 1) {
            Ftp_EndTransfer(g_hwndMain);
            Wiz_FtpClose();
            PostMessage(g_hwndMain, WM_MAIN_CLOSE, 0, 0);
            DestroyWindow(hDlg);
        }
        return TRUE;

    case WM_WIZ_PACK:
        if (s_pack)
            return TRUE;
        s_pack = 1;
        Wiz_Pack();
        PostMessage(g_upd.hwndDlg, WM_WIZ_DONE, 0, 0);
        return TRUE;
    }
    return FALSE;
}

/* 0x404550: the license page */
BOOL CALLBACK LicenseDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HWND h;
    char *p;

    switch (msg) {
    case WM_INITDIALOG:
        h = GetDlgItem(hDlg, 0x3fc);
        p = malloc(strlen(szLicense1) + strlen(szLicense2) + 16);
        if (p) {
            strcpy(p, szLicense1);
            strcat(p, szLicense2);
            SetWindowText(h, p);
            CenterWindow(hDlg);
            free(p);
        }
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
    }
    return FALSE;
}

/* 0x404660: "Contacting update server": an animation while it works */
BOOL CALLBACK ContactDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char buf[128];
    HWND h;

    switch (msg) {
    case WM_INITDIALOG:
        g_upd.hwndDlg = hDlg;
        h = GetDlgItem(hDlg, 0x3fa);
        if (Animate_Open(h, MAKEINTRESOURCE(0x6c)))
            Animate_Play(h, 0, -1, -1);
        h = GetDlgItem(hDlg, 0x3fc);
        SetWindowText(hDlg, szTitle);
        if (g_upd.dlg[0]) {
            sprintf(g_msg, szContactFor, g_upd.dlg);
            SetWindowText(h, g_msg);
        } else {
            SetWindowText(h, szContactServer);
        }
        CenterWindow(hDlg);
        return TRUE;

    case WM_DESTROY:
        h = GetDlgItem(hDlg, 0x3fa);
        Animate_Close(h);
        g_upd.prevBytes = 0;
        g_upd.fileBytes = 0;
        g_upd.newBytes = 0;
        return TRUE;

    case WM_COMMAND:
        switch (wParam) {
        case IDCANCEL:
            h = GetDlgItem(hDlg, 0x3fa);
            Animate_Close(h);
            Ftp_EndTransfer(g_hwndMain);
            g_upd.cancel = 1;
            PostMessage(g_hwndMain, WM_FTP_CANCEL, 0, 0);
            DestroyWindow(hDlg);
            return TRUE;
        }
        break;

    case WM_DLG_ANIM:
        h = GetDlgItem(hDlg, 0x3fa);
        Animate_Close(h);
        h = GetDlgItem(hDlg, 0x3fa);
        if (Animate_Open(h, MAKEINTRESOURCE(0x6d)))
            Animate_Play(h, 0, -1, -1);
        return TRUE;

    case WM_DLG_READ:
        h = GetDlgItem(hDlg, 0x407);
        sprintf(buf, "%lu %s", g_upd.bytesRead, szBytesRead);
        SetWindowText(h, buf);
        return TRUE;
    }
    return FALSE;
}
