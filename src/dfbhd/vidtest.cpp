// vidtest.cpp -- the video test: the report of the video card that the
// test chose, the dialog of the test, the resolution test.
// Reconstructed for dfsrc from dfbhd.exe (0x4c7bf0..0x4c8b70). The name
// of the file is ours. Todo: the resolution test 0x4c8210.

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "game.h"

extern "C" {
char *MenuText(char *section, char *key);                    // 0x4b4e50

void VideoReport(HWND dlg, char *text, int best);
BOOL CALLBACK VideoTestDlgProc(HWND dlg, UINT msg, WPARAM wparam, LPARAM lparam);
}

extern VIDEOCARD g_VideoCards[];                             // 0xa04998
extern "C" char g_NoText[];                                  // 0x71e014 (dcb.cpp)
extern int g_VideoCard;                                      // 0x95b84c

char g_VideoText[0x200];                                     // 0xa04d10, the report
char g_GuidText[0x24];                                       // 0xa04f10, only sysinfo.cpp uses it
char g_VideoText2[0x400];                                    // 0xa04f34
HFONT g_VideoFont;                                           // 0xa05334
int g_BestCard;                                              // 0xa05338
int g_NumCards;                                              // 0xa0533c
int g_TestCard;                                              // 0xa05340
int g_Retest;                                                // 0xa05344, 1: test the resolutions again

// 0x4c7bf0: the report of the chosen video card in the dialog dlg (text
// is the buffer; the callers also give the recommended card, which it
// does not use).
void VideoReport(HWND dlg, char *text, int best)
{
    VIDEOCAPS *caps;

    caps = &g_VideoCards[g_TestCard].caps;
    *text = 0;
    sprintf(text, "\r\n%s:\r\n\r\n", g_TestCard >= 0 ? &g_VideoCards[g_TestCard] : 0);
    if (caps->vshaders && caps->pshaders)
        strcat(text, MenuText("Vidtest", "HAS_SHADERS"));
    if (caps->textures < 2)
        strcat(text, MenuText("Vidtest", "NO_MULTITEXTURES"));
    if (!caps->directx8)
        strcat(text, MenuText("Vidtest", "NO_DIRECTX8"));
    if (!caps->tnl)
        strcat(text, MenuText("Vidtest", "NO_TNL"));
    if (caps->win2k)
        strcat(text, MenuText("Vidtest", "RUNNING_WIN2K"));
    if (!caps->whql)
        strcat(text, MenuText("Vidtest", "NO_WHQL"));
    if (g_VideoCards[g_TestCard].caps.directx8 && g_VideoCards[g_TestCard].caps.textures > 1)
        strcat(text, MenuText("Vidtest", "MEETS_REQUIREMENTS"));
    SetDlgItemText(dlg, 0x4b1, text);
}

// 0x4c7e50: the dialog procedure of the video test: the list of the video
// cards (the buttons 0x44d..0x456), the recommended card (one with
// DirectX 8 and two texture stages, else one with DirectX 8, else one with
// two texture stages) and the report of the selected card. OK keeps the
// card (its name and driver) and asks for the resolution test.
BOOL CALLBACK VideoTestDlgProc(HWND dlg, UINT msg, WPARAM wparam, LPARAM lparam)
{
    int id;
    int i;

    switch (msg) {
    case WM_COMMAND:
        id = LOWORD(wparam);
        switch (id) {
        case IDOK:
            g_VideoCard = g_TestCard;
            strncpy(g_VideoSel.name, g_VideoCards[g_TestCard].name, 0x20);
            g_VideoSel.name[0x1f] = 0;
            strcpy(g_VideoSel.driver, g_VideoCards[g_TestCard].driver);
            g_Retest = 1;
            MessageBox(dlg, MenuText("Vidtest", "PREPARE_FOR_RESTEST"),
                MenuText("Vidtest", "RESOLUTION_TEST"), MB_ICONEXCLAMATION);
            DeleteObject(g_VideoFont);
            EndDialog(dlg, 1);
            return TRUE;
        case IDCANCEL:
            g_Retest = 0;
            DeleteObject(g_VideoFont);
            EndDialog(dlg, 0);
            break;
        case 0x44d: case 0x44e: case 0x44f: case 0x450: case 0x451:
        case 0x452: case 0x453: case 0x454: case 0x455: case 0x456:
            g_TestCard = id - 0x44d;
            VideoReport(dlg, g_VideoText2, g_BestCard);
            return TRUE;
        }
        break;
    case WM_INITDIALOG:
        SetWindowText(dlg, MenuText("Vidtest", "SELECT_DEVICE"));
        SetDlgItemText(dlg, 0x4b6, MenuText("Vidtest", "CHOOSE_CARD"));
        SetDlgItemText(dlg, 0x4b3, MenuText("Vidtest", "VIDEO_CARD_LIST"));
        SetDlgItemText(dlg, 0x4b5, MenuText("Vidtest", "INFORMATION"));
        g_BestCard = -1;
        for (i = 0; i < g_NumCards; i++)
            if (g_VideoCards[i].caps.directx8 && g_VideoCards[i].caps.textures >= 2) {
                g_BestCard = i;
                break;
            }
        if (g_BestCard == -1)
            for (i = 0; i < g_NumCards; i++)
                if (g_VideoCards[i].caps.directx8) {
                    g_BestCard = i;
                    break;
                }
        if (g_BestCard == -1)
            for (i = 0; i < g_NumCards; i++)
                if (g_VideoCards[i].caps.textures >= 2) {
                    g_BestCard = i;
                    break;
                }
        if (g_BestCard == -1) {
            g_TestCard = 0;
            SetDlgItemText(dlg, 0x4b4, MenuText("Vidtest", "NOTHING_SUITABLE"));
        } else {
            g_TestCard = g_BestCard;
            g_VideoFont = CreateFont(10, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
                OUT_TT_PRECIS, 0, 0, 0, "MS Sans Serif");
            SendDlgItemMessage(dlg, g_TestCard + 0x44d, WM_SETFONT, (WPARAM)g_VideoFont, 0);
            CheckRadioButton(dlg, 0x44d, 0x456, g_BestCard + 0x44d);
            if (g_NumCards > 1) {
                sprintf(g_VideoText, MenuText("Vidtest", "RECOMMENDATION"),
                    g_VideoCards[g_TestCard].name);
                SetDlgItemText(dlg, 0x4b4, g_VideoText);
            } else
                SetDlgItemText(dlg, 0x4b4, g_NoText);
        }
        for (i = 0; i < g_NumCards; i++)
            SetDlgItemText(dlg, 0x44d + i, g_VideoCards[i].name);
        for (i = g_NumCards; i < 3; i++)
            SetWindowLong(GetDlgItem(dlg, 0x44d + i), GWL_STYLE,
                GetWindowLong(GetDlgItem(dlg, 0x44d + i), GWL_STYLE) & ~WS_VISIBLE);
        VideoReport(dlg, g_VideoText, g_BestCard);
        return TRUE;
    }
    return FALSE;
}
