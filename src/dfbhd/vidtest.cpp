// vidtest.cpp -- the video test: the report of the video card that the
// test chose, the dialog of the test, the resolution test.
// Reconstructed for dfsrc from dfbhd.exe (0x4c7bf0..0x4c8b70). The name
// of the file is ours.

#include "dfint.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "game.h"
#include "menu.h"

// GLib2 (glib.h; menu.h does not declare them).
int Ghw_Init(DFINT a, HWND hwnd, int b, int width, int height, int c,
             int windowed, int d, int e);                       // 0x5a8a70
void Ghw_Shutdown();                                            // 0x5a8f80
int Ghw_GetModes(int a, int b, int c, int d);                   // 0x5ab230

extern "C" {
char *MenuText(char *section, char *key);                    // 0x4b4e50

void VideoReport(HWND dlg, char *text, int best);
int VideoResTest(void);
LRESULT Nop44dbe0(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam); // 0x44dbe0 (a folded empty function)
void DefaultVideo(int *cfg);                                 // 0x467b40 (main.cpp)
void DefaultVideo2(int *cfg);                                // 0x467ca0
void SaveOptions(void);                                      // 0x4d7900 (menus.cpp)
extern int g_Unknown95b844;                                  // 0x95b844: the video test runs (not defined yet)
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

// The options of the video test (fields of g_Options).
#define VT_RES (*(unsigned int *)((char *)&g_Options + 0x5c))    // 0xa34214, the tested resolutions
#define VT_CAPS(off) (*(int *)((char *)&g_Options + (off)))      // the caps of the device

// The resolution w x h (bit of VT_RES, index res) is tested on the card
// of the test: the mode of the device, or a start of the device.
inline void TestResolution(HINSTANCE inst, HWND wnd, int w, int h, unsigned int bit, int res)
{
    int r;

#ifdef DFSRC_MODERN
    /* the modern build: the list of the modes of the adapter is the list
     * of the menu (display.cpp); a full-screen test of the old sizes
     * fails when the system cannot change the mode (a window, Wine) */
    VT_RES |= bit;
    g_Options.unknown084 = res;
    return;
#endif
    r = Ghw_GetModes(g_TestCard, w, h, 3);
    if (r == -0x7ff1) {
        if (Ghw_Init((DFINT)inst, wnd, g_TestCard, w, h, 1, 0, 3, 0))
            goto fail;
        sys_SetWndHook(Nop44dbe0);
        sys_Pump();
        Ghw_Present();
        sys_Pump();
        Ghw_Shutdown();
        sys_Pump();
    } else if (r)
        goto fail;
    VT_RES |= bit;
    g_Options.unknown084 = res;
    return;
fail:
    VT_RES &= ~bit;
}

// The text of a detail level (0 Low/Off, 1 Normal, 2 High).
#define LEVEL3(v, a, b, c) ((v) == (a) ? "Low" : (v) == (b) ? "Normal" : (v) == (c) ? "High" : "Unknown")

// The text of a resolution index.
inline char *ResText(int res)
{
    switch (res) {
    case 1:
        return "320x240";
    case 2:
        return "400x300";
    case 3:
        return "512x384";
    case 4:
        return "640x480";
    case 5:
        return "800x600";
    case 6:
        return "1024x768";
    case 7:
        return "1280x1024";
    case 8:
        return "1600x1200";
    case 9:
        return "1920x1440";
    case 10:
        return "2048x1536";
    }
    return "Unknown";
}

// 0x4c8210: the video test (unless _VIDTEST.TXT is there): the dialog of
// the cards, then the resolutions 640x480 to 1280x1024 on the chosen
// card, the default details of the card and the report of the test.
// near: retail puts the blocks of the early returns after the end, and
// keeps 0 in ebx.
int VideoResTest(void)
{
    char *pass;
    char *fail;
    HANDLE h;
    HWND top;
    HWND wnd;
    HINSTANCE inst;
    int r;
    int shaders;
    VIDEOCAPS *caps;
    char *res640, *res800, *res1024, *res1280;
    const char *s1, *s2, *s3, *s4, *s5, *s6, *s7, *s8, *s9, *s10, *s11, *s12, *s13, *s14;
    WIN32_FIND_DATA fd2;
    WIN32_FIND_DATA fd;

    caps = &g_VideoCards[g_TestCard].caps;
    g_Unknown95b844 = 1;
    pass = MenuText("Vidtest", "PASS");
    if (!pass)
        pass = "PASS";
    fail = MenuText("Vidtest", "FAIL");
    if (!fail)
        fail = "FAIL";
    h = FindFirstFile("_VIDTEST.TXT", &fd);
    if (h != INVALID_HANDLE_VALUE) {
        if (!FindNextFile(h, &fd2) && !(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            FindClose(h);
            return 1;
        }
        FindClose(h);
    }
    inst = g_Sys.hInst;
    top = g_Sys.hWnd;
    wnd = CreateWindowEx(0, "STATIC", 0, 0x17000004, 0, 0, CW_USEDEFAULT, CW_USEDEFAULT, top, 0, inst, 0);
    if (!DialogBoxParam(inst, "VIDEO_TEST", wnd, VideoTestDlgProc, 0)) {
        DestroyWindow(wnd);
        ShowWindow(top, SW_MAXIMIZE);
        return 0;
    }
    VT_RES = 0;
    g_Options.unknown084 = 0;
    sys_SetWndHook(0);
    input_HideCursor();
    TestResolution(inst, wnd, 640, 480, 2, 4);
    TestResolution(inst, wnd, 800, 600, 4, 5);
    TestResolution(inst, wnd, 1024, 768, 8, 6);
    TestResolution(inst, wnd, 1280, 1024, 0x10, 7);
    g_Options.hw3d_matchz = 1;
#ifdef DFSRC_MODERN
    /* the modern build: 32 bits only (hw3d_matchz 1 makes the button of
     * the bit depth grey); the caps of the card from a device in a window */
    g_Options.bit_depth = 3;
    r = Ghw_Init((DFINT)inst, wnd, g_TestCard, 640, 480, 1, 1, 3, 0);
#else
    r = Ghw_GetModes(g_TestCard, 640, 480, 2);
    if ((!r || r == -0x7ff1) && !(r = Ghw_Init((int)inst, wnd, g_TestCard, 640, 480, 1, 0, 2, 0))) {
        g_Options.hw3d_matchz = r;
        Ghw_Shutdown();
    }
    r = Ghw_Init((int)inst, wnd, g_TestCard, 640, 480, 1, 0, 3, 0);
#endif
    DefaultVideo(&g_Options.terrain_detail);
    DefaultVideo2(&g_Options.unknown13c[0]);
    if (g_Options.unknown104) {
        VT_RES |= 0x20;
        g_Options.unknown084 = 8;
    }
    if (!VT_CAPS(0xd8))
        g_Options.game_res = 4;
    else if (!VT_CAPS(0xe0) || (g_Options.game_res = 6, !VT_CAPS(0xdc)))
        g_Options.game_res = 5;
    if (!r)
        Ghw_Shutdown();
    input_ShowCursor();
    if (!VT_RES) {
        MessageBox(wnd, MenuText("Vidtest", "RESOLUTION_TEST_FAILED"), 0, 0x10010);
        g_Options.hw3d_name[0] = 0;
        g_Options.hw3d_guid[0] = 0;
        DestroyWindow(wnd);
        return 0;
    }
    SaveOptions();
    if (!caps->vshaders || (shaders = 1, !caps->pshaders))
        shaders = 0;
    res1280 = (VT_RES & 0x10) ? pass : fail;
    res1024 = (VT_RES & 8) ? pass : fail;
    res800 = (VT_RES & 4) ? pass : fail;
    res640 = (VT_RES & 2) ? pass : fail;
    s14 = LEVEL3(g_Options.unknown13c[5], 0, 1, 2);
    s13 = g_Options.unknown13c[4] == 0 ? "Off" : g_Options.unknown13c[4] == 1 ? "Normal" : g_Options.unknown13c[4] == 3 ? "High" : "Unknown";
    s12 = LEVEL3(g_Options.unknown13c[3], 1, 2, 3);
    s11 = g_Options.unknown13c[2] == 0 ? "High" : g_Options.unknown13c[2] == 1 ? "Normal" : g_Options.unknown13c[2] == 2 ? "Low" : "Unknown";
    s10 = LEVEL3(g_Options.unknown13c[1], 0, 1, 2);
    switch (g_Options.unknown13c[0]) {
    case 0:
        s9 = "Low";
        break;
    case 1:
        s9 = "Normal";
        break;
    case 2:
        s9 = "High";
        break;
    case 3:
        s9 = "Highest";
        break;
    default:
        s9 = "Unknown";
    }
    s8 = ResText(g_Options.unknown084);
    s7 = LEVEL3(g_Options.particle_density, 0, 1, 2);
    s6 = g_Options.shadow_quality == 0 ? "Off" : g_Options.shadow_quality == 1 ? "Normal" : g_Options.shadow_quality == 3 ? "High" : "Unknown";
    s5 = LEVEL3(g_Options.water_quality, 1, 2, 3);
    s4 = g_Options.texture_res == 0 ? "High" : g_Options.texture_res == 1 ? "Normal" : g_Options.texture_res == 2 ? "Low" : "Unknown";
    s3 = LEVEL3(g_Options.object_detail, 0, 1, 2);
    switch (g_Options.terrain_detail) {
    case 0:
        s2 = "Low";
        break;
    case 1:
        s2 = "Normal";
        break;
    case 2:
        s2 = "High";
        break;
    case 3:
        s2 = "Highest";
        break;
    default:
        s2 = "Unknown";
    }
    s1 = ResText(g_Options.game_res);
    sprintf(g_VideoText, MenuText("Vidtest", "RESOLUTION_TEST_PASSED"), res640,
            caps->directx8 ? "Detected" : "Not Detected", res800,
            caps->tnl ? "Detected" : "Not Detected", res1024,
            caps->textures >= 2 ? "Detected" : "Not Detected", res1280,
            shaders ? "Detected" : "Not Detected", s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11, s12,
            s13, s14);
    MessageBox(wnd, g_VideoText, MenuText("Vidtest", "RESOLUTION_TEST_COMPLETE"), 0x10030);
    DestroyWindow(wnd);
    ShowWindow(top, SW_MAXIMIZE);
    return 1;
}
