// oedmain.cpp -- the object editor: the message loop, the recent files
// and the settings (oed.ini and the registry).
// Reconstructed for dfsrc from df4oed.exe (0x432510..). The name of the
// file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <shlwapi.h>
#include "oed.h"

#pragma auto_inline(off)

extern HACCEL g_hAccel;                         // 0x10fe31c
extern char g_ExeDir[];                         // 0x10ff040
extern char g_TexturePath[];                    // 0x10fed2c
extern char g_IniFile[];                        // 0x10fef38
extern int g_HardwareDevice;                    // 0x10fe7e8
extern char g_FuncsName[];                      // 0x10fe090
void SavePresets(char *file);                   // 0x437370
void LoadFuncs(char *file);                     // 0x437bd0
void FuncsSetMode(int mode);                    // 0x439da0
void FuncsSetName(char *name);                  // 0x439db0

// The words of a line of a text file (0x7c bytes).
typedef struct LINEWORDS {
    int count;
    char *word[30];
} LINEWORDS;
int ReadIni(char *file, int (*line)(LINEWORDS *w, int n));       // 0x4403f0
void SetTexturePath(char *path);                // 0x416fb0
extern HGDIOBJ g_hFont;                         // 0x10fe3b4
extern int g_10fe1e8;                           // 0x10fe1e8
void InitEditor(HINSTANCE hInst, LPSTR cmd);    // 0x4365d0
void RenderFrame(HWND hwnd);                    // 0x413e00
extern HMENU g_hMainMenu;                       // 0x10fe30c
extern HMENU g_hViewMenu;                       // 0x10fe310
extern HMENU g_hRenderMenu;                     // 0x10fe314
extern int g_InsertMode;                        // 0x14d57f8
extern int g_ShowNormals;                       // 0x14d5808
extern DWORD g_ViewFlags;                       // 0x14d57b0
extern int g_RenderStyle;                       // 0x14d5800
extern int g_LightStyle;                        // 0x14d5804
void DrawPage(RECT rc, HDC hdc, MODEL *m, int mode);            // 0x40f850
extern int g_ViewMode;                          // 0x14d57f4
extern int g_Printing;                          // 0x14d5ccc
extern int g_RenderMode;                        // 0x14d5cd0 (oedrender.cpp)

// A file of the list of the recent files.
typedef struct RECENTFILE {
    int type;                   // 1: .3da, 2: the 'h' .3da files, 3: .ase
    char name[264];
} RECENTFILE;                   // 0x10c bytes

#define NUM_RECENT 4
RECENTFILE g_Recent[NUM_RECENT];                // 0x10fe7f8

int g_BgColor[3];                               // 0x4bef10
int g_SkyColor[3];                              // 0x4bef1c
int g_GroundColor[3];                           // 0x4bef28
int g_Dir1Enable;                               // 0x4bef34
int g_Dir1Color[3];                             // 0x4bef38
int g_Dir2Enable;                               // 0x4bef44
int g_Dir2Color[3];                             // 0x4bef48
int g_FogEnable;                                // 0x4bef54
char g_CubeMap[256];                            // 0x4bef58

// 0x432510: gets and dispatches one message; FALSE at WM_QUIT.
BOOL PumpMessage(void)
{
    MSG msg;

    if (!GetMessage(&msg, NULL, 0, 0))
        return FALSE;
    if (g_hResultsDlg && IsDialogMessage(g_hResultsDlg, &msg))
        return TRUE;
    if (g_hDestroyDlg && IsDialogMessage(g_hDestroyDlg, &msg))
        return TRUE;
    if (g_hCtrlTestDlg && IsDialogMessage(g_hCtrlTestDlg, &msg))
        return TRUE;
    if (!TranslateAccelerator(g_hFrameWnd, g_hAccel, &msg)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return TRUE;
}

// 0x4325b0: dispatches the messages that wait (not WM_QUIT).
void PumpMessages(void)
{
    MSG msg;

    while (PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE) && msg.message != WM_QUIT)
        PumpMessage();
}

// 0x433260: puts a file at the top of the list of the recent files.
void AddRecentFile(char *file, int type)
{
    int i;

    for (i = 0; i < NUM_RECENT; i++) {
        if (!_stricmp(file, g_Recent[i].name)) {
            for (; i > 0; i--)
                g_Recent[i] = g_Recent[i - 1];
            strcpy(g_Recent[0].name, file);
            g_Recent[0].type = type;
            return;
        }
    }
    for (i = NUM_RECENT - 1; i > 0; i--)
        g_Recent[i] = g_Recent[i - 1];
    strcpy(g_Recent[0].name, file);
    g_Recent[0].type = type;
}

// 0x433320: writes the presets of the functions (funcs.pre).
void SaveFuncsFile(void)
{
    char path[260];

    strcpy(path, g_ExeDir);
    PathAppend(path, "funcs.pre");
    SavePresets(path);
}

// 0x433360: reads funcs.pre.
void LoadFuncsFile(void)
{
    char path[260];

    FuncsSetMode(1);
    FuncsSetName(g_FuncsName);
    strcpy(path, g_ExeDir);
    PathAppend(path, "funcs.pre");
    LoadFuncs(path);
}

char g_MenuText[292];                           // 0x1c82788
MENUITEMINFO g_MenuInfo;                        // 0x1c828ac

#define MENU_CHECK(on) ((on) ? MF_CHECKED : MF_UNCHECKED)

// The text of the menu item of a recent file.
#define RECENT_ITEM(n, fmt, id) \
    sprintf(g_MenuText, fmt, g_Recent[n].name); \
    if (g_Recent[n].type == 2) \
        strcat(g_MenuText, "  (all)"); \
    g_MenuInfo.dwTypeData = g_MenuText; \
    g_MenuInfo.cch = strlen(g_MenuText); \
    SetMenuItemInfo(g_hMainMenu, id, FALSE, &g_MenuInfo)

// 0x4333b0: the recent files and the check marks of the menus.
void UpdateMenus(void)
{
    UINT check;

    memset(&g_MenuInfo, 0, sizeof(g_MenuInfo));
    g_MenuInfo.cbSize = sizeof(MENUITEMINFO);
    g_MenuInfo.fMask = MIIM_TYPE;
    g_MenuInfo.fType = MFT_STRING;
    RECENT_ITEM(0, "&1  %s", 40061);
    RECENT_ITEM(1, "&2  %s", 40062);
    RECENT_ITEM(2, "&3  %s", 40063);
    RECENT_ITEM(3, "&4  %s", 40064);
    check = MENU_CHECK(g_InsertMode);
    CheckMenuItem(g_hMainMenu, 163, check);
    CheckMenuItem(g_hViewMenu, 163, check);
    CheckMenuItem(g_hMainMenu, 40019, MENU_CHECK(g_LayerMode == 0));
    CheckMenuItem(g_hMainMenu, 40020, MENU_CHECK(g_LayerMode == 1));
    CheckMenuItem(g_hMainMenu, 40022, MENU_CHECK(g_LayerMode == 2));
    CheckMenuItem(g_hMainMenu, 40018, MENU_CHECK(g_ShowNormals));
    CheckMenuItem(g_hMainMenu, 40014, MENU_CHECK(g_ViewMode == 0));
    CheckMenuItem(g_hMainMenu, 40015, MENU_CHECK(g_ViewMode == 1));
    CheckMenuItem(g_hMainMenu, 40016, MENU_CHECK(g_ViewMode == 2));
    CheckMenuItem(g_hMainMenu, 40017, MENU_CHECK(g_ViewMode == 4));
    CheckMenuItem(g_hMainMenu, 40039, MENU_CHECK(g_ViewFlags & 0x100));
    CheckMenuItem(g_hMainMenu, 40040, MENU_CHECK(g_ViewFlags & 0x200));
    CheckMenuItem(g_hMainMenu, 40060, MENU_CHECK(g_ViewFlags & 0x400));
    CheckMenuItem(g_hMainMenu, 40041, MENU_CHECK(g_ViewFlags & 0x800));
    CheckMenuItem(g_hMainMenu, 40042, MENU_CHECK(g_ViewFlags & 0x1000));
    CheckMenuItem(g_hMainMenu, 40043, MENU_CHECK(g_ViewFlags & 0x2000));
    CheckMenuItem(g_hMainMenu, 40065, MENU_CHECK(g_ViewFlags & 0x4000));
    CheckMenuItem(g_hMainMenu, 40073, MENU_CHECK(g_ViewFlags & 0x8000));
    CheckMenuItem(g_hMainMenu, 40074, MENU_CHECK(g_ViewFlags & 0x10000));
    check = MENU_CHECK(g_RenderStyle == 3);
    CheckMenuItem(g_hRenderMenu, 210, check);
    CheckMenuItem(g_hMainMenu, 210, check);
    check = MENU_CHECK(g_RenderStyle == 0);
    CheckMenuItem(g_hRenderMenu, 40023, check);
    CheckMenuItem(g_hMainMenu, 40023, check);
    check = MENU_CHECK(g_RenderStyle == 1);
    CheckMenuItem(g_hRenderMenu, 40024, check);
    CheckMenuItem(g_hMainMenu, 40024, check);
    check = MENU_CHECK(g_RenderStyle == 2);
    CheckMenuItem(g_hRenderMenu, 40025, check);
    CheckMenuItem(g_hMainMenu, 40025, check);
    check = MENU_CHECK(g_LightStyle == 0);
    CheckMenuItem(g_hRenderMenu, 40053, check);
    CheckMenuItem(g_hMainMenu, 40053, check);
    check = MENU_CHECK(g_LightStyle == 1);
    CheckMenuItem(g_hRenderMenu, 40055, check);
    CheckMenuItem(g_hMainMenu, 40055, check);
    check = MENU_CHECK(g_LightStyle == 2);
    CheckMenuItem(g_hRenderMenu, 40054, check);
    CheckMenuItem(g_hMainMenu, 40054, check);
    CheckRadioButton(g_hFrameWnd, 1006, 1008, 1006 + g_LayerMode);
}

// 0x433b80: one line of oed.ini (NULL at the end of the file).
int IniLine(LINEWORDS *w, int n)
{
    int i;

    if (!w)
        return 1;
    if (!_stricmp(w->word[0], "HARDWARE_DEVICE")) {
        g_HardwareDevice = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "BACKGROUND_RED")) {
        g_BgColor[0] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "BACKGROUND_GREEN")) {
        g_BgColor[1] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "BACKGROUND_BLUE")) {
        g_BgColor[2] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "AMBIENT_RED")) {
        g_SkyColor[0] = atol(w->word[1]);
        g_GroundColor[0] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "AMBIENT_GREEN")) {
        g_SkyColor[1] = atol(w->word[1]);
        g_GroundColor[1] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "AMBIENT_BLUE")) {
        g_SkyColor[2] = atol(w->word[1]);
        g_GroundColor[2] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "SKY_RED")) {
        g_SkyColor[0] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "SKY_GREEN")) {
        g_SkyColor[1] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "SKY_BLUE")) {
        g_SkyColor[2] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "GROUND_RED")) {
        g_GroundColor[0] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "GROUND_GREEN")) {
        g_GroundColor[1] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "GROUND_BLUE")) {
        g_GroundColor[2] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "D1_ENABLE")) {
        g_Dir1Enable = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "D1_RED")) {
        g_Dir1Color[0] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "D1_GREEN")) {
        g_Dir1Color[1] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "D1_BLUE")) {
        g_Dir1Color[2] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "D2_ENABLE")) {
        g_Dir2Enable = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "D2_RED")) {
        g_Dir2Color[0] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "D2_GREEN")) {
        g_Dir2Color[1] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "D2_BLUE")) {
        g_Dir2Color[2] = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "FOG_ENABLE")) {
        g_FogEnable = atol(w->word[1]);
        return 0;
    }
    if (!_stricmp(w->word[0], "PREVFILE")) {
        i = atol(w->word[1]);
        strcpy(g_Recent[i].name, w->word[2] + 1);
        g_Recent[i].type = atol(w->word[3]);
    }
    return 0;
}

// 0x433fc0: opens (or makes) HKEY_CURRENT_USER\Software\Novalogic\OED\Settings.
HKEY OpenSettingsKey(void)
{
    HKEY soft = NULL, nova = NULL, oed = NULL, settings = NULL;
    DWORD disp;

    if (RegOpenKeyEx(HKEY_CURRENT_USER, "Software", 0, KEY_READ | KEY_WRITE, &soft) == ERROR_SUCCESS &&
        RegCreateKeyEx(soft, "Novalogic", 0, NULL, 0, KEY_READ | KEY_WRITE, NULL, &nova, &disp) == ERROR_SUCCESS &&
        RegCreateKeyEx(nova, "OED", 0, NULL, 0, KEY_READ | KEY_WRITE, NULL, &oed, &disp) == ERROR_SUCCESS)
        RegCreateKeyEx(oed, "Settings", 0, NULL, 0, KEY_READ | KEY_WRITE, NULL, &settings, &disp);
    if (soft)
        RegCloseKey(soft);
    if (nova)
        RegCloseKey(nova);
    if (oed)
        RegCloseKey(oed);
    return settings;
}

// 0x4340a0
void RegSetInt(HKEY key, char *name, DWORD value)
{
    RegSetValueEx(key, name, 0, REG_DWORD, (BYTE *)&value, 4);
}

// 0x4340c0
void RegSetString(HKEY key, char *name, char *value)
{
    RegSetValueEx(key, name, 0, REG_SZ, (BYTE *)value, lstrlen(value) + 1);
}

// 0x4340f0
void RegGetValue(HKEY key, char *name, void *value)
{
    DWORD type;
    DWORD size;

    size = 0;
    RegQueryValueEx(key, name, NULL, &type, NULL, &size);
    RegQueryValueEx(key, name, NULL, &type, (BYTE *)value, &size);
}

// 0x434140
void RegCloseSettings(HKEY key)
{
    if (key)
        RegCloseKey(key);
}

// 0x434150: the default settings, then oed.ini and the registry.
void LoadSettings(void)
{
    HKEY key;

    g_BgColor[0] = 128;
    g_BgColor[1] = 128;
    g_BgColor[2] = 128;
    g_SkyColor[0] = 32;
    g_SkyColor[1] = 36;
    g_SkyColor[2] = 40;
    g_GroundColor[0] = 40;
    g_GroundColor[1] = 36;
    g_GroundColor[2] = 32;
    g_Dir1Color[0] = 255;
    g_Dir1Color[1] = 255;
    g_Dir1Color[2] = 192;
    g_Dir2Color[0] = 192;
    g_Dir2Color[1] = 192;
    g_Dir2Color[2] = 255;
    g_HardwareDevice = 0;
    ReadIni(g_IniFile, IniLine);
    key = OpenSettingsKey();
    if (key) {
        RegGetValue(key, "ExportPath", g_ExportDir);
        RegGetValue(key, "TexturePath", g_TexturePath);
        RegGetValue(key, "RenderCubeMap", g_CubeMap);
    }
    RegCloseSettings(key);
    SetTexturePath(g_TexturePath);
    UpdateMenus();
}

// 0x434240: writes oed.ini and the registry.
void SaveSettings(void)
{
    FILE *f;
    int i;
    HKEY key;

    f = fopen(g_IniFile, "w");
    if (f) {
        fprintf(f, "HARDWARE_DEVICE   %i\n", g_HardwareDevice);
        fprintf(f, "BACKGROUND_RED   %i\n", g_BgColor[0]);
        fprintf(f, "BACKGROUND_GREEN %i\n", g_BgColor[1]);
        fprintf(f, "BACKGROUND_BLUE  %i\n", g_BgColor[2]);
        fprintf(f, "SKY_RED       %i\n", g_SkyColor[0]);
        fprintf(f, "SKY_GREEN     %i\n", g_SkyColor[1]);
        fprintf(f, "SKY_BLUE      %i\n", g_SkyColor[2]);
        fprintf(f, "GROUND_RED    %i\n", g_GroundColor[0]);
        fprintf(f, "GROUND_GREEN  %i\n", g_GroundColor[1]);
        fprintf(f, "GROUND_BLUE   %i\n", g_GroundColor[2]);
        fprintf(f, "D1_ENABLE  %i\n", g_Dir1Enable);
        fprintf(f, "D1_RED     %i\n", g_Dir1Color[0]);
        fprintf(f, "D1_GREEN   %i\n", g_Dir1Color[1]);
        fprintf(f, "D1_BLUE    %i\n", g_Dir1Color[2]);
        fprintf(f, "D2_ENABLE  %i\n", g_Dir2Enable);
        fprintf(f, "D2_RED     %i\n", g_Dir2Color[0]);
        fprintf(f, "D2_GREEN   %i\n", g_Dir2Color[1]);
        fprintf(f, "D2_BLUE    %i\n", g_Dir2Color[2]);
        fprintf(f, "FOG_ENABLE  %i\n", g_FogEnable);
        for (i = 0; i < NUM_RECENT; i++)
            fprintf(f, "PREVFILE  %i \"*%s\" %i\n", i, g_Recent[i].name, g_Recent[i].type);
        fclose(f);
    }
    key = OpenSettingsKey();
    if (key) {
        RegSetInt(key, "MyValue", 45);
        RegSetString(key, "ExportPath", g_ExportDir);
        RegSetString(key, "TexturePath", g_TexturePath);
        RegSetString(key, "RenderCubeMap", g_CubeMap);
    }
    RegCloseSettings(key);
}

// 0x4339b0: the printer dialog; the DC of the printer, or NULL.
HDC AskPrinter(void)
{
    PRINTDLG pd;

    pd.hwndOwner = g_hFrameWnd;
    pd.nFromPage = 1;
    pd.nToPage = 1;
    pd.nMinPage = 1;
    pd.nMaxPage = 1;
    pd.nCopies = 1;
    pd.lStructSize = sizeof(PRINTDLG);
    pd.hDevMode = NULL;
    pd.hDevNames = NULL;
    pd.hDC = NULL;
    pd.Flags = PD_RETURNDC | PD_NOPAGENUMS;
    pd.hInstance = NULL;
    pd.lCustData = 0;
    pd.lpfnPrintHook = NULL;
    pd.lpfnSetupHook = NULL;
    pd.lpPrintTemplateName = NULL;
    pd.lpSetupTemplateName = NULL;
    pd.hPrintTemplate = NULL;
    pd.hSetupTemplate = NULL;
    if (PrintDlg(&pd) == TRUE)
        return pd.hDC;
    return NULL;
}

DOCINFO g_DocInfo = { sizeof(DOCINFO), "CAD: Printing", NULL, NULL, 0 }; // 0x4b8c84

// 0x433a40: prints the page of the current model.
void PrintPage(void)
{
    HDC hdc;
    RECT rc;

    hdc = AskPrinter();
    if (!hdc)
        return;
    rc.left = 0;
    rc.top = 0;
    rc.right = GetDeviceCaps(hdc, HORZRES);
    rc.bottom = GetDeviceCaps(hdc, VERTRES);
    g_Printing = 1;
    if (StartDoc(hdc, &g_DocInfo) > 0 && StartPage(hdc) > 0) {
        DrawPage(rc, hdc, &g_Models[g_CurModel], g_ViewMode);
        if (EndPage(hdc) > 0)
            EndDoc(hdc);
    }
    g_Printing = 0;
    DeleteDC(hdc);
    InvalidateRect(g_hViewWnd, NULL, TRUE);
}

char g_Title[256];                              // 0x1c828e0

// 0x433b10: the caption of the frame: the version and the name of the file.
void SetTitle(char *name)
{
    if (!name || !*name)
        sprintf(g_Title, "Df4OED v%s.%02d%s", "1.05", 2, "e");
    else
        sprintf(g_Title, "Df4OED v%s.%02d%s - %s", "1.05", 2, "e", name);
    SendMessage(g_hFrameWnd, WM_SETTEXT, 0, (LPARAM)g_Title);
}

// 0x4346f0
void Shutdown(void)
{
    if (g_hFont)
        DeleteObject(g_hFont);
    SaveFuncsFile();
}

// 0x436b40
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmd, int show)
{
    DWORD old;
    MSG msg;
    int quit;

    while (!VirtualProtect(WinMain, 0xaf000, PAGE_EXECUTE_READWRITE, &old))
        ;
    InitEditor(hInst, cmd);
    SetTitle(NULL);
    UpdateWindow(g_hFrameWnd);
    quit = 0;
    for (;;) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE)) {
            if (msg.message == WM_QUIT)
                quit = -1;
            if (!PumpMessage()) {
                PostQuitMessage(0);
                Shutdown();
                return msg.wParam;
            }
        } else {
            if (g_RenderMode && (g_10fe1e8 || g_hDestroyDlg || g_hCtrlTestDlg))
                RenderFrame(g_hViewWnd);
            Sleep(0);
        }
        if (quit) {
            Shutdown();
            return msg.wParam;
        }
    }
}
