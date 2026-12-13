// oedmain.cpp -- the object editor: the message loop, the recent files
// and the settings (oed.ini and the registry).
// Reconstructed for dfsrc from df4oed.exe (0x432510..). The name of the
// file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <shlwapi.h>
#include <shlobj.h>
#include "oed.h"

#pragma auto_inline(off)

extern HACCEL g_hAccel;                         // 0x10fe31c
extern char g_ExeDir[];                         // 0x10ff040
char g_EdTexturePath[256];                      // 0x10fed2c, the path of the textures of the editor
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
extern "C" int ParseTextFile(char *file, int (*line)(LINEWORDS *w, int n)); // 0x4403f0 (tokfile.cpp)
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
    ParseTextFile(g_IniFile, IniLine);
    key = OpenSettingsKey();
    if (key) {
        RegGetValue(key, "ExportPath", g_ExportDir);
        RegGetValue(key, "TexturePath", g_EdTexturePath);
        RegGetValue(key, "RenderCubeMap", g_CubeMap);
    }
    RegCloseSettings(key);
    SetTexturePath(g_EdTexturePath);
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
        RegSetString(key, "TexturePath", g_EdTexturePath);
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

char g_BrowsePath[MAX_PATH];                            // 0x1c82948
BROWSEINFO g_BrowseInfo;                                // 0x1c82a4c

// 0x434450: the folder dialog starts in the current directory and shows
// the path of the selected folder.
int CALLBACK BrowseCallbackProc(HWND hwnd, UINT msg, LPARAM lParam, LPARAM lpData)
{
    char path[MAX_PATH];

    switch (msg) {
    case BFFM_INITIALIZED:
        if (GetCurrentDirectory(MAX_PATH, path))
            SendMessage(hwnd, BFFM_SETSELECTION, TRUE, (LPARAM)path);
        break;
    case BFFM_SELCHANGED:
        if (SHGetPathFromIDList((LPITEMIDLIST)lParam, path))
            SendMessage(hwnd, BFFM_SETSTATUSTEXT, 0, (LPARAM)path);
        break;
    }
    return 0;
}

// 0x4344c0: a folder from the folder dialog, copied to path (path is not
// changed when no folder is selected).
void BrowseForFolder(HWND hwnd, char *path)
{
    LPMALLOC m;
    LPITEMIDLIST pidl;

    if (SUCCEEDED(SHGetMalloc(&m))) {
        g_BrowseInfo.hwndOwner = hwnd;
        g_BrowseInfo.pidlRoot = NULL;
        g_BrowseInfo.pszDisplayName = g_BrowsePath;
        g_BrowseInfo.lpszTitle = "Select Folder";
        g_BrowseInfo.ulFlags = BIF_RETURNONLYFSDIRS | BIF_DONTGOBELOWDOMAIN | BIF_STATUSTEXT;
        g_BrowseInfo.lpfn = BrowseCallbackProc;
        g_BrowseInfo.lParam = 0;
        g_BrowseInfo.iImage = 0;
        pidl = SHBrowseForFolder(&g_BrowseInfo);
        if (pidl) {
            if (SHGetPathFromIDList(pidl, g_BrowsePath))
                strcpy(path, g_BrowsePath);
            m->Free(pidl);
            m->Release();
        }
    }
}

// 0x434580: the "Options" dialog: the export path and the texture path.
BOOL CALLBACK OptionsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char path[0x200];

    switch (msg) {
    case WM_INITDIALOG:
        SetDlgItemText(hDlg, 0x4ad, g_ExportDir);
        SetDlgItemText(hDlg, 0x4ab, g_EdTexturePath);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            GetDlgItemText(hDlg, 0x4ad, g_ExportDir, MAX_PATH);
            GetDlgItemText(hDlg, 0x4ab, g_EdTexturePath, MAX_PATH);
            SetTexturePath(g_EdTexturePath);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 0);
            return TRUE;
        case 0x4ac:
            BrowseForFolder(hDlg, path);
            SetDlgItemText(hDlg, 0x4ab, path);
            return TRUE;
        case 0x4ae:
            BrowseForFolder(hDlg, path);
            SetDlgItemText(hDlg, 0x4ad, path);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// 0x4346f0
void Shutdown(void)
{
    if (g_hFont)
        DeleteObject(g_hFont);
    SaveFuncsFile();
}

// The window proc of the frame (0x4348e0).

#pragma function(sin, cos)
#define ID_DEVICE_DX6   40083
#define ID_DEVICE_DX7   40084
#define ID_DEVICE_DX8   40085
extern "C" double __cdecl sin(double) throw();
extern "C" double __cdecl cos(double) throw();
extern float g_ViewYaw;                         // 0x14d57bc (oedcad.cpp)
extern float g_ViewPitch;                       // 0x14d57c0 (oedcad.cpp)
extern float g_ViewZoom;                        // 0x14d57cc (oedcad.cpp)
extern int g_GridSize;                          // 0x14d5810 (oedcad.cpp)
extern float g_Center[3];                       // 0x14d57d0 (oeddlg.cpp)
extern int g_GSysMode;                          // 0x10fe7f0
extern int g_RenderValuesRedo;                  // 0x4bf05c (oedmatdlg.cpp)
extern HWND g_hItemInfo;                        // 0x10fe2f4 (oedstart.cpp)
extern HWND g_hCenterInfo;                      // 0x10fe2f8 (oedstart.cpp)
extern HWND g_hDeviceCombo;                     // 0x10fe3b0 (oedstart.cpp)
extern int g_Indent;                            // 0x10fe320 (oedinfo.cpp)
extern int g_LineHeight;                        // 0x10fe324 (oedinfo.cpp)
HWND g_hViewBtn[4];                      // 0x10fe328: XY, XZ, YZ, 3D
HWND g_hLayerBox;                        // 0x10fe338: "Layer By:"
HWND g_hLayerBtn[3];                     // 0x10fe33c: Objects, Materials, Bounding Obj
HWND g_hGridBox;                         // 0x10fe34c: "Grid:"
HWND g_hGridText;                        // 0x10fe350, the size of the grid
HWND g_hGridDown;                        // 0x10fe354: "-"
HWND g_hGridUp;                          // 0x10fe358: "+"
HWND g_hShowBox;                         // 0x10fe360: "Show:"
HWND g_hShowBtn[9];                      // 0x10fe364: Polys .. Text
HWND g_hRenderBtn[3];                    // 0x10fe38c: Wire, Render, Render All
HWND g_hLodBtn[4];                       // 0x10fe398: H, M, L, T
HWND g_hUnitBtn;                         // 0x10fe3a8: "1unit = 1m"
HWND g_hRenderCtrls;                     // 0x10fe3ac: "Update Textures"
float g_Render14d57b4;                   // 0x14d57b4
float g_Render14d57b8;                   // 0x14d57b8
int g_14d580c;                           // 0x14d580c
int g_LightVec[3];                       // 0x14d57dc, the direction of the light
int g_LightYaw;                          // 0x14d57e8
int g_LightPitch;                        // 0x14d57ec
int g_LightRoll;                         // 0x14d57f0
void ImportPcxDlg(HWND hwnd);                   // 0x411530 (oedfile.cpp)
BOOL ExportPcxDlg(HWND hwnd);                   // 0x4111c0 (oedfile.cpp)
void SetUnknown4b819c(int v);                   // 0x417500 (texcache.cpp)
void ToggleGSysGray(void);                      // 0x4170d0 (gsys.cpp)
extern "C" void SetGSysFlags(int flags);        // 0x417080 (gsys.cpp)
BOOL RenderTemp(int mode);                      // 0x412660 (oedrender.cpp)
BOOL RenderOpen3di(HWND hwnd);                  // 0x412830 (oedrender.cpp)
void RenderStop(void);                          // 0x412880 (oedrender.cpp)
void RenderRestart(void);                       // 0x4128c0 (oedrender.cpp)
void Open3daDlg(HWND hwnd, MODEL *m);           // 0x4105c0 (oedfile.cpp)
void OpenH3daDlg(HWND hwnd);                    // 0x410b20 (oedfile.cpp)
void OpenAseDlg(HWND hwnd, MODEL *m);           // 0x410db0 (oedfile.cpp)
BOOL Export3diDlg(HWND hwnd);                   // 0x410e30 (oedfile.cpp)
BOOL Save3daDlg(HWND hwnd, MODEL *m);           // 0x410f20 (oedfile.cpp)
BOOL SaveAllDlg(HWND hwnd);                     // 0x410fc0 (oedfile.cpp)
void Toggle64b504(void);                        // 0x4193c0 (mdtcache.cpp)
void OpenPresetsDlg(void);                      // 0x437f20 (oedfuncs.cpp)
int ReloadMesh(MODEL *m, float scale);          // 0x4278f0 (oedase.cpp)
BOOL CALLBACK OptionsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);          // 0x434580
BOOL CALLBACK GenInfoDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);          // 0x404760
BOOL CALLBACK RenderValuesDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);     // 0x4051f0
BOOL CALLBACK EditMaterialsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);    // 0x40ae70
BOOL CALLBACK EditLightingDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);     // 0x409e70
BOOL CALLBACK PartAnimDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);         // 0x4087f0

// The buttons of the frame send the commands of the menu again.
#define FORWARD(id) \
    SendMessage(g_hFrameWnd, WM_COMMAND, (id), 0); \
    SetFocus(g_hFrameWnd); \
    return 0

// Toggles a flag of the view and its check box.
#define VIEWFLAG(bit, n, box) \
    g_ViewFlags ^= (bit); \
    CheckDlgButton(hwnd, (box), (g_ViewFlags >> (n)) & 1); \
    InvalidateRect(g_hViewWnd, NULL, TRUE); \
    UpdateMenus(); \
    return 0

// Selects one of the four models (the levels of detail).
#define SELMODEL(n) \
    if (g_CurModel == (n)) \
        return 0; \
    g_CurModel = (n); \
    CheckRadioButton(hwnd, 0x40a, 0x40d, 0x40a + (n)); \
    UpdateMenus(); \
    InvalidateRect(g_hItemInfo, NULL, TRUE); \
    InvalidateRect(g_hViewWnd, NULL, TRUE); \
    SetTitle(g_Models[g_CurModel].name); \
    return 0

// 0x434710: opens a file of the list of the recent files.
void OpenRecent(int n)
{
    char title[256];
    char dir[256];
    char *p;

    if (g_Recent[n].name[0]) {
        p = g_Recent[n].name;
        while (strstr(p, "\\"))
            p = strstr(p, "\\") + 1;
        strcpy(title, p);
        strcpy(dir, g_Recent[n].name);
        dir[p - g_Recent[n].name] = 0;
        SetCurrentDirectory(dir);
        if (g_Recent[n].type == 1) {
            Load3da(g_hFrameWnd, g_Recent[n].name, title, &g_Models[g_CurModel]);
            SetTitle(g_Models[g_CurModel].name);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            InvalidateRect(g_hItemInfo, NULL, TRUE);
            UpdateMenus();
        } else if (g_Recent[n].type == 2) {
            LoadH3da(g_hFrameWnd, g_Recent[n].name, title);
            SetTitle(g_Models[g_CurModel].name);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            InvalidateRect(g_hItemInfo, NULL, TRUE);
            UpdateMenus();
        } else if (g_Recent[n].type == 3) {
            LoadAse(g_hFrameWnd, g_Recent[n].name, title, &g_Models[g_CurModel]);
            SetTitle(g_Models[g_CurModel].name);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            InvalidateRect(g_hItemInfo, NULL, TRUE);
            UpdateMenus();
        }
    }
    SetCursor(LoadCursor(NULL, IDC_ARROW));
}

// 0x432600: the controls of the frame (WM_CREATE).
#define FRAMEBTN(text, style, x, y, w, h, id) \
    CreateWindowEx(0, "button", text, style, x, y, w, h, hwnd, (HMENU)(id), g_hInstance, NULL)
#define SETFONT(h) SendMessage(h, WM_SETFONT, (WPARAM)GetStockObject(ANSI_VAR_FONT), 0)
void CreateFrameControls(HWND hwnd)
{
    HDC dc;
    TEXTMETRIC tm;
    int cw, lh, y, h, x;

    dc = GetDC(hwnd);
    SelectObject(dc, GetStockObject(SYSTEM_FIXED_FONT));
    GetTextMetrics(dc, &tm);
    g_Indent = cw = tm.tmAveCharWidth;
    g_LineHeight = lh = tm.tmExternalLeading + tm.tmHeight;
    ReleaseDC(hwnd, dc);

    y = lh / 2;
    h = lh * 7 / 4;
    x = cw;
    g_hViewBtn[0] = FRAMEBTN("XY", 0x50021009, x, y, cw * 3, h, 1001);
    g_hViewBtn[1] = FRAMEBTN("XZ", 0x50001009, x + cw * 3, y, cw * 3, h, 1002);
    g_hViewBtn[2] = FRAMEBTN("YZ", 0x50001009, x + cw * 6, y, cw * 3, h, 1003);
    g_hViewBtn[3] = FRAMEBTN("3D", 0x50001009, x + cw * 9, y, cw * 3, h, 1004);
    SETFONT(g_hViewBtn[0]);
    SETFONT(g_hViewBtn[1]);
    SETFONT(g_hViewBtn[2]);
    SETFONT(g_hViewBtn[3]);
    g_ViewMode = 0;
    CheckRadioButton(hwnd, 1001, 1004, 1001);

    x = cw * 15;
    g_hLodBtn[0] = FRAMEBTN("H", 0x50021009, x, y, cw * 3, h, 1034);
    g_hLodBtn[1] = FRAMEBTN("M", 0x50001009, x + cw * 3, y, cw * 3, h, 1035);
    g_hLodBtn[2] = FRAMEBTN("L", 0x50001009, x + cw * 6, y, cw * 3, h, 1036);
    g_hLodBtn[3] = FRAMEBTN("T", 0x50001009, x + cw * 9, y, cw * 3, h, 1037);
    SETFONT(g_hLodBtn[0]);
    SETFONT(g_hLodBtn[1]);
    SETFONT(g_hLodBtn[2]);
    SETFONT(g_hLodBtn[3]);
    g_CurModel = 0;
    CheckRadioButton(hwnd, 1034, 1037, 1034);

    x = cw * 45;
    g_hRenderBtn[0] = FRAMEBTN("Wire", 0x50021009, x, y, cw * 8, h, 1040);
    g_hRenderBtn[1] = FRAMEBTN("Render", 0x50001009, x + cw * 8, y, cw * 8, h, 1041);
    g_hRenderBtn[2] = FRAMEBTN("Render All", 0x50001009, x + cw * 16, y, cw * 9, h, 1042);
    g_RenderMode = 0;
    SETFONT(g_hRenderBtn[0]);
    SETFONT(g_hRenderBtn[1]);
    SETFONT(g_hRenderBtn[2]);
    CheckRadioButton(hwnd, 1040, 1042, 1040);

    g_hUnitBtn = FRAMEBTN("1unit = 1m", 0x50000002, x + cw * 28, y, cw * 12, h, 1046);
    SETFONT(g_hUnitBtn);
    g_Scale = 0.3084f;
    g_hRenderCtrls = FRAMEBTN("Update Textures", 0x50020000, x + cw * 66, y, cw * 14, h, 1047);
    SETFONT(g_hRenderCtrls);
    ShowWindow(g_hRenderCtrls, SW_HIDE);

    g_hDeviceCombo = CreateWindowEx(0, "combobox", "Compatibility Mode", 0x50020003,
                                    x + cw * 40, y, cw * 24, lh * 70 / 4, hwnd, (HMENU)1500,
                                    g_hInstance, NULL);
    SETFONT(g_hDeviceCombo);
    ShowWindow(g_hDeviceCombo, SW_SHOW);

    g_hLayerBox = FRAMEBTN("Layer By:", 0x50020007, cw, y + lh * 2, cw * 19, lh * 9 / 2, 1005);
    g_hLayerBtn[0] = FRAMEBTN("Objects", 0x50000009, cw * 2, y + lh * 2 + lh, cw * 16, lh, 1006);
    g_hLayerBtn[1] = FRAMEBTN("Materials", 0x50000009, cw * 2, y + lh * 2 + lh * 2, cw * 16, lh, 1007);
    g_hLayerBtn[2] = FRAMEBTN("Bounding Obj", 0x50000009, cw * 2, y + lh * 2 + lh * 3, cw * 16, lh, 1008);
    SETFONT(g_hLayerBox);
    SETFONT(g_hLayerBtn[0]);
    SETFONT(g_hLayerBtn[1]);
    SETFONT(g_hLayerBtn[2]);
    g_LayerMode = 0;
    CheckRadioButton(hwnd, 1006, 1008, 1006);

    x = y + lh * 7 - lh / 4;
    g_hGridBox = FRAMEBTN("Grid:", 0x50020007, cw, x, cw * 19, lh * 3, 1011);
    x += lh / 4 + lh;
    g_hGridText = CreateWindowEx(0, "Static", "1", 0x50000000, cw * 2, x, cw * 4, lh,
                                 hwnd, (HMENU)1012, g_hInstance, NULL);
    g_hGridDown = FRAMEBTN("-", 0x50000000, cw * 6, x, cw * 3, lh, 1013);
    g_hGridUp = FRAMEBTN("+", 0x50000000, cw * 9, x, cw * 3, lh, 1014);
    g_GridSize = 1;
    g_14d580c = 1;
    SETFONT(g_hGridBox);
    SETFONT(g_hGridText);
    SETFONT(g_hGridDown);
    SETFONT(g_hGridUp);

    // Retail gives the box its top as its height.
    y += lh * 10;
    g_hShowBox = FRAMEBTN("Show:", 0x50020007, cw, y, cw * 19, y, 1016);
    g_hShowBtn[0] = FRAMEBTN("Polys", 0x50000003, cw * 2, y + lh, cw * 12, lh, 1017);
    g_hShowBtn[1] = FRAMEBTN("Faces", 0x50000003, cw * 2, y + lh * 2, cw * 12, lh, 1018);
    g_hShowBtn[2] = FRAMEBTN("Only Smooth", 0x50000003, cw * 2, y + lh * 3, cw * 14, lh, 1045);
    g_hShowBtn[3] = FRAMEBTN("Center pts", 0x50000003, cw * 2, y + lh * 4, cw * 15, lh, 1019);
    g_hShowBtn[4] = FRAMEBTN("Attach pts", 0x50000003, cw * 2, y + lh * 5, cw * 15, lh, 1020);
    g_hShowBtn[5] = FRAMEBTN("Bounding", 0x50000003, cw * 2, y + lh * 6, cw * 15, lh, 1021);
    g_hShowBtn[6] = FRAMEBTN("Lights", 0x50000003, cw * 2, y + lh * 7, cw * 12, lh, 1022);
    g_hShowBtn[7] = FRAMEBTN("UserPoints", 0x50000003, cw * 2, y + lh * 8, cw * 12, lh, 1023);
    g_hShowBtn[8] = FRAMEBTN("Text", 0x50000003, cw * 2, y + lh * 9, cw * 12, lh, 1024);
    SETFONT(g_hShowBox);
    SETFONT(g_hShowBtn[0]);
    SETFONT(g_hShowBtn[1]);
    SETFONT(g_hShowBtn[2]);
    SETFONT(g_hShowBtn[3]);
    SETFONT(g_hShowBtn[4]);
    SETFONT(g_hShowBtn[5]);
    SETFONT(g_hShowBtn[6]);
    SETFONT(g_hShowBtn[7]);
    SETFONT(g_hShowBtn[8]);
    g_ViewFlags = 0x5b00;
    CheckDlgButton(hwnd, 1017, BST_CHECKED);
    CheckDlgButton(hwnd, 1018, BST_CHECKED);
    CheckDlgButton(hwnd, 1019, BST_CHECKED);
    CheckDlgButton(hwnd, 1020, BST_CHECKED);
    CheckDlgButton(hwnd, 1022, BST_CHECKED);
}
#undef FRAMEBTN
#undef SETFONT

// 0x4348e0: the retail code keeps the floats in memory (/Op) and aligns
// its frame to 8 bytes (here: text is aligned to 8).
#pragma optimize("p", on)
LRESULT CALLBACK FrameWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    __declspec(align(8)) char text[100];
    PAINTSTRUCT ps;
    double grid;
    float step;
    float f;
    float t1, t2, t3;
    int mode;
    int r;

    switch (msg) {
    case WM_CREATE:
        CreateFrameControls(hwnd);
        return 0;
    case WM_ACTIVATE:
        g_10fe1e8 = LOWORD(wParam) != 0;
        break;
    case WM_PAINT:
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        InvalidateRect(g_hViewWnd, NULL, TRUE);
        return 0;
    case WM_DESTROY:
        SaveSettings();
        KillTimer(g_hFrameWnd, 1);
        PostQuitMessage(0);
        return 0;
    case WM_CLOSE:
    case WM_QUERYENDSESSION:
        if (g_Models[0].nobjects || g_Models[1].nobjects || g_Models[2].nobjects
            || g_Models[3].nobjects) {
            if (MessageBox(hwnd, "Are you sure you wish to exit?", "Exit",
                    MB_YESNO | MB_ICONQUESTION) == IDNO)
                return 0;
        }
        break;
    case WM_TIMER:
        if (wParam == 1)
            return 0;
        break;
    case WM_KEYDOWN:
        switch (wParam) {
        case VK_SPACE:
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return 0;
        case VK_F1:
            SendMessage(g_hFrameWnd, WM_COMMAND, 40014, 0);
            return 0;
        case VK_F2:
            SendMessage(g_hFrameWnd, WM_COMMAND, 40015, 0);
            return 0;
        case VK_F3:
            SendMessage(g_hFrameWnd, WM_COMMAND, 40016, 0);
            return 0;
        case VK_F4:
            SendMessage(g_hFrameWnd, WM_COMMAND, 40017, 0);
            return 0;
        case VK_LEFT:
        case VK_RIGHT:
            grid = g_GridSize;
            step = (float)(grid / 16.0);
            if (wParam == VK_LEFT)
                step = -step;
            switch (g_ViewMode) {
            case 0:
            case 1:
                g_Center[0] -= step;
                break;
            case 2:
                g_Center[1] -= step;
                break;
            case 4:
                f = (float)sin(g_ViewYaw);
                g_Center[0] += f * step;
                f = (float)cos(g_ViewYaw);
                g_Center[1] -= f * step;
                break;
            }
            InvalidateRect(g_hCenterInfo, NULL, TRUE);
            InvalidateRect(g_hViewWnd, NULL, !g_RenderMode);
            return 0;
        case VK_UP:
        case VK_DOWN:
            grid = g_GridSize;
            step = (float)(grid / 16.0);
            if (wParam == VK_DOWN)
                step = -step;
            switch (g_ViewMode) {
            case 0:
                g_Center[1] -= step;
                break;
            case 1:
            case 2:
                g_Center[2] -= step;
                break;
            case 4:
                f = (float)-(sin(g_ViewPitch) * cos(g_ViewYaw));
                g_Center[0] -= f * step;
                f = (float)-(sin(g_ViewPitch) * sin(g_ViewYaw));
                g_Center[1] -= f * step;
                f = (float)cos(g_ViewPitch);
                g_Center[2] -= f * step;
                break;
            }
            InvalidateRect(g_hCenterInfo, NULL, TRUE);
            InvalidateRect(g_hViewWnd, NULL, !g_RenderMode);
            return 0;
        case VK_NUMPAD4:
            g_ViewYaw -= 0.1f;
            InvalidateRect(g_hViewWnd, NULL, !g_RenderMode);
            return 0;
        case VK_NUMPAD6:
            g_ViewYaw += 0.1f;
            InvalidateRect(g_hViewWnd, NULL, !g_RenderMode);
            return 0;
        case VK_NUMPAD8:
            g_ViewPitch -= 0.1f;
            InvalidateRect(g_hViewWnd, NULL, !g_RenderMode);
            return 0;
        case VK_NUMPAD2:
            g_ViewPitch += 0.1f;
            InvalidateRect(g_hViewWnd, NULL, !g_RenderMode);
            return 0;
        case VK_PRIOR:
        case VK_NUMPAD9:
        case VK_ADD:
            g_ViewZoom *= 1.1f;
            if (g_ViewZoom > 1000.0f) {
                g_ViewZoom = 1000.0f;
                return 0;
            }
            InvalidateRect(g_hViewWnd, NULL, !g_RenderMode);
            return 0;
        case VK_NEXT:
        case VK_NUMPAD3:
        case VK_SUBTRACT:
            g_ViewZoom *= 0.9f;
            if (g_ViewZoom < 0.01) {
                g_ViewZoom = 0.01f;
                return 0;
            }
            InvalidateRect(g_hViewWnd, NULL, !g_RenderMode);
            return 0;
        }
        break;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 0x6f:
            g_14d580c ^= 1;
            UpdateMenus();
            return 0;
        case 0x92:
            if (g_GridSize < 1024)
                g_GridSize <<= 1;
            sprintf(text, "%i", g_GridSize);
            SetWindowText(g_hGridText, text);
            if (g_ShowNormals)
                InvalidateRect(g_hViewWnd, NULL, TRUE);
            return 0;
        case 0x93:
            if (g_GridSize > 1)
                g_GridSize >>= 1;
            sprintf(text, "%i", g_GridSize);
            SetWindowText(g_hGridText, text);
            if (g_ShowNormals)
                InvalidateRect(g_hViewWnd, NULL, TRUE);
            return 0;
        case 0x73:
            DialogBoxParam(g_hInstance, "GetCenter", g_hFrameWnd, GetCenterDlgProc, 0);
            InvalidateRect(g_hCenterInfo, NULL, TRUE);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return 0;
        case 0xd8:
            if (!g_RenderMode)
                return 0;
            RenderStop();
            CheckRadioButton(hwnd, 0x410, 0x412, 0x410);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return 0;
        case 0xd0:
            if (g_RenderMode != 1) {
                RenderStop();
                g_Render14d57b8 = 0;
                g_Render14d57b4 = 0;
                g_RenderMode = RenderTemp(2);
                if (g_RenderMode) {
                    g_RenderMode = 1;
                    CheckRadioButton(hwnd, 0x410, 0x412, 0x411);
                }
            }
            return 0;
        case 0xe0:
            if (g_RenderMode != 2) {
                RenderStop();
                g_Render14d57b8 = 0;
                g_Render14d57b4 = 0;
                g_RenderMode = RenderTemp(1);
                if (g_RenderMode) {
                    g_RenderMode = 2;
                    CheckRadioButton(hwnd, 0x410, 0x412, 0x412);
                }
            }
            return 0;
        case 0xf0:
            mode = g_RenderMode;
            if (mode) {
                RenderStop();
                RenderTemp(3);
                g_RenderMode = mode;
            }
            return 0;
        case 0xe6:
            if (ReloadMesh(&g_Models[g_CurModel], g_Scale))
                MessageBox(hwnd, "Error loading ASE file.", "OED", MB_OK);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return 0;
        case 0x3e9:
            FORWARD(40014);
        case 0x3ea:
            FORWARD(40015);
        case 0x3eb:
            FORWARD(40016);
        case 0x3ec:
            FORWARD(40017);
        case 1006:
            FORWARD(40019);
        case 1007:
            FORWARD(40020);
        case 1008:
            FORWARD(40022);
        case 1011:
        case 1012:
            SetFocus(g_hFrameWnd);
            return 0;
        case 1013:
            FORWARD(0x93);
        case 1014:
            FORWARD(0x92);
        case 1017:
            FORWARD(40039);
        case 1018:
            FORWARD(40040);
        case 1019:
            FORWARD(40041);
        case 1020:
            FORWARD(40042);
        case 1021:
            FORWARD(40043);
        case 1022:
            FORWARD(40065);
        case 1023:
            FORWARD(40073);
        case 1024:
            FORWARD(40074);
        case 1034:
            FORWARD(40032);
        case 1035:
            FORWARD(40033);
        case 1036:
            FORWARD(40034);
        case 1037:
            FORWARD(40035);
        case 1040:
            SendMessage(g_hFrameWnd, WM_COMMAND, 0xd8, 0);
            ShowWindow(g_hRenderCtrls, SW_HIDE);
            SetFocus(g_hFrameWnd);
            return 0;
        case 1041:
            SendMessage(g_hFrameWnd, WM_COMMAND, 0xd0, 0);
            ShowWindow(g_hRenderCtrls, SW_SHOW);
            SetFocus(g_hFrameWnd);
            return 0;
        case 1042:
            SendMessage(g_hFrameWnd, WM_COMMAND, 0xe0, 0);
            ShowWindow(g_hRenderCtrls, SW_SHOW);
            SetFocus(g_hFrameWnd);
            return 0;
        case 1044:
            FORWARD(0xe6);
        case 1045:
            FORWARD(40060);
        case 1046:
            if (g_Scale == 1.0) {
                g_Scale = 0.3084f;
                CheckDlgButton(hwnd, 0x416, 0);
            } else {
                g_Scale = 1.0f;
                CheckDlgButton(hwnd, 0x416, 1);
            }
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            UpdateMenus();
            return 0;
        case 1047:
            FORWARD(0xf0);
        case 1500:
            if (HIWORD(wParam) != CBN_SELCHANGE)
                return 0;
            FORWARD(ComboGetData(g_hDeviceCombo));
        case 40001:
            ModelClear(&g_Models[0]);
            ModelClear(&g_Models[1]);
            ModelClear(&g_Models[2]);
            ModelClear(&g_Models[3]);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            InvalidateRect(g_hItemInfo, NULL, TRUE);
            return 0;
        case 40002:
            OpenH3daDlg(hwnd);
            SetTitle(g_Models[g_CurModel].name);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            InvalidateRect(g_hItemInfo, NULL, TRUE);
            UpdateMenus();
            return 0;
        case 40003:
            SaveAllDlg(hwnd);
            UpdateMenus();
            return 0;
        case 40004:
            ModelClear(&g_Models[g_CurModel]);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            InvalidateRect(g_hItemInfo, NULL, TRUE);
            return 0;
        case 40007:
            ModelClear(&g_Models[g_CurModel]);
            g_Models[g_CurModel].version = 2;
            OpenAseDlg(hwnd, &g_Models[g_CurModel]);
            SetTitle(g_Models[g_CurModel].name);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            InvalidateRect(g_hItemInfo, NULL, TRUE);
            UpdateMenus();
            return 0;
        case 40008:
            // The retail code gives the current model too.
            ((BOOL (*)(HWND, MODEL *))Export3diDlg)(hwnd, &g_Models[g_CurModel]);
            UpdateMenus();
            return 0;
        case 40009:
            if (g_RenderMode)
                return 0;
            g_Render14d57b8 = 0;
            g_Render14d57b4 = 0;
            g_RenderMode = RenderOpen3di(g_hFrameWnd);
            if (!g_RenderMode)
                return 0;
            g_RenderMode = 1;
            CheckRadioButton(hwnd, 0x410, 0x412, 0x411);
            return 0;
        case 40013:
            SendMessage(g_hFrameWnd, WM_CLOSE, 0, 0);
            return 0;
        case 40014:
            g_ViewMode = 0;
            CheckRadioButton(hwnd, 0x3e9, 0x3ec, 0x3e9);
            UpdateMenus();
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return 0;
        case 40015:
            g_ViewMode = 1;
            CheckRadioButton(hwnd, 0x3e9, 0x3ec, 0x3ea);
            UpdateMenus();
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return 0;
        case 40016:
            g_ViewMode = 2;
            CheckRadioButton(hwnd, 0x3e9, 0x3ec, 0x3eb);
            UpdateMenus();
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return 0;
        case 40017:
            g_ViewMode = 4;
            CheckRadioButton(hwnd, 0x3e9, 0x3ec, 0x3ec);
            UpdateMenus();
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return 0;
        case 40018:
            g_ShowNormals ^= 1;
            UpdateMenus();
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return 0;
        case 40019:
            g_LayerMode = 0;
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            InvalidateRect(g_hItemInfo, NULL, TRUE);
            UpdateMenus();
            return 0;
        case 40020:
            g_LayerMode = 1;
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            InvalidateRect(g_hItemInfo, NULL, TRUE);
            UpdateMenus();
            return 0;
        case 40022:
            g_LayerMode = 2;
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            InvalidateRect(g_hItemInfo, NULL, TRUE);
            UpdateMenus();
            return 0;
        case 40026:
            DialogBoxParam(g_hInstance, "GenInfo", g_hFrameWnd, GenInfoDlgProc, 0);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return 0;
        case 40027:
            r = DialogBoxParam(g_hInstance, "EditMaterials", g_hFrameWnd, EditMaterialsDlgProc, 0);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            if (r)
                RenderRestart();
            return 0;
        case 40028:
            DialogBoxParam(g_hInstance, "RenderValues", g_hFrameWnd, RenderValuesDlgProc, 0);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            if (g_RenderValuesRedo)
                RenderRestart();
            return 0;
        case 40029:
            DialogBoxParam(g_hInstance, "MemoryStack", g_hFrameWnd, MemoryStackDlgProc, 0);
            return 0;
        case 40030:
            DialogBoxParam(g_hInstance, "ObjectInformation", g_hFrameWnd, ModelInfoDlgProc, 0);
            return 0;
        case 40031:
            ImportPcxDlg(hwnd);
            return 0;
        case 40032:
            SELMODEL(0);
        case 40033:
            SELMODEL(1);
        case 40034:
            SELMODEL(2);
        case 40035:
            SELMODEL(3);
        case 40036:
            Open3daDlg(hwnd, &g_Models[g_CurModel]);
            SetTitle(g_Models[g_CurModel].name);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            InvalidateRect(g_hItemInfo, NULL, TRUE);
            UpdateMenus();
            return 0;
        case 40037:
            Save3daDlg(hwnd, &g_Models[g_CurModel]);
            UpdateMenus();
            return 0;
        case 40038:
            PrintPage();
            return 0;
        case 40039:
            VIEWFLAG(0x100, 8, 0x3f9);
        case 40040:
            VIEWFLAG(0x200, 9, 0x3fa);
        case 40041:
            VIEWFLAG(0x800, 11, 0x3fb);
        case 40042:
            VIEWFLAG(0x1000, 12, 0x3fc);
        case 40043:
            VIEWFLAG(0x2000, 13, 0x3fd);
        case 40050:
            DialogBoxParam(g_hInstance, "LayerVisibility", g_hFrameWnd, LayerDlgProc, 0);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return 0;
        case 40053:
            g_LightStyle = 0;
            UpdateMenus();
            return 0;
        case 40054:
            g_LightStyle = 2;
            UpdateMenus();
            return 0;
        case 40055:
            g_LightStyle = 1;
            UpdateMenus();
            return 0;
        case 40059:
            ExportPcxDlg(hwnd);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            return 0;
        case 40060:
            VIEWFLAG(0x400, 10, 0x415);
        case 40061:
            OpenRecent(0);
            return 0;
        case 40062:
            OpenRecent(1);
            return 0;
        case 40063:
            OpenRecent(2);
            return 0;
        case 40064:
            OpenRecent(3);
            return 0;
        case 40065:
            VIEWFLAG(0x4000, 14, 0x3fe);
        case 40066:
            r = DialogBoxParam(g_hInstance, "EditLighting", g_hFrameWnd, EditLightingDlgProc, 0);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            if (r)
                RenderRestart();
            return 0;
        case 40067:
            r = DialogBoxParam(g_hInstance, "EditPartAnimation", g_hFrameWnd, PartAnimDlgProc, 0);
            InvalidateRect(g_hViewWnd, NULL, TRUE);
            if (r)
                RenderRestart();
            return 0;
        case 40073:
            VIEWFLAG(0x8000, 15, 0x3ff);
        case 40074:
            VIEWFLAG(0x10000, 16, 0x400);
        case 40075:
            SetUnknown4b819c(1);
            return 0;
        case 40076:
            SetUnknown4b819c(2);
            return 0;
        case 40077:
            OpenDestroyDlg();
            return 0;
        case 40078:
            OpenCtrlTestDlg();
            return 0;
        case 40079:
            DialogBoxParam(g_hInstance, "Options", g_hFrameWnd, OptionsDlgProc, 0);
            return 0;
        case 40080:
            OpenPresetsDlg();
            return 0;
        case 40081:
            SetUnknown4b819c(3);
            return 0;
        case ID_DEVICE_DX6:
            SetGSysFlags(7);
            if (g_GSysMode == 1)
                return 0;
            g_GSysMode = 1;
            if (!g_RenderMode)
                return 0;
            SendMessage(g_hFrameWnd, WM_COMMAND, 0xf0, 0);
            return 0;
        case ID_DEVICE_DX7:
            SetGSysFlags(1);
            if (g_GSysMode == 2)
                return 0;
            g_GSysMode = 2;
            if (!g_RenderMode)
                return 0;
            SendMessage(g_hFrameWnd, WM_COMMAND, 0xf0, 0);
            return 0;
        case ID_DEVICE_DX8:
            SetGSysFlags(0);
            if (g_GSysMode == 3)
                return 0;
            g_GSysMode = 3;
            if (!g_RenderMode)
                return 0;
            SendMessage(g_hFrameWnd, WM_COMMAND, 0xf0, 0);
            return 0;
        case 40086:
            Toggle64b504();
            return 0;
        case 40087:
            g_LightStyle = 3;
            f = (100.0f / g_ViewZoom + 0.1f) * 65536.0f;
            t1 = (float)(cos(g_ViewPitch) * cos(g_ViewYaw));
            t2 = (float)(cos(g_ViewPitch) * sin(g_ViewYaw));
            t3 = (float)sin(g_ViewPitch);
            g_LightVec[0] = (int)(t1 * f);
            g_LightVec[1] = (int)(t2 * f);
            g_LightVec[2] = (int)(t3 * f);
            g_LightYaw = (int)((g_ViewYaw + 3.14159265) * 0.5 / 3.1415926539 * 65535.0) << 16;
            g_LightPitch = (int)(-g_ViewPitch * 0.5 / 3.1415926539 * 65535.0) << 16;
            g_LightRoll = 0;
            UpdateMenus();
            return 0;
        case 40088:
            ToggleGSysGray();
            return 0;
        }
        break;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}
#pragma optimize("", on)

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
