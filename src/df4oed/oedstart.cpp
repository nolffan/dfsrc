// oedstart.cpp -- the object editor: the start of the editor: the
// folders and the files of the settings, the memory, the main window and
// its child windows, the renderer and the DIB of the rendering, and the
// choice of the device in the tool bar.
// Reconstructed for dfsrc from df4oed.exe (0x4365d0..0x436b40, and
// 0x4404f0). The names of the file and of the functions are ours.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <shlobj.h>
#include <shlwapi.h>
#include "oed.h"

#pragma auto_inline(off)

// The processor (sysinfo.cpp of the game, 0x43fef0; 0x104 bytes).
struct CPUSYSINFO {
    char unknown00[0x48];
    int simd;                   // +0x48
    char unknown4c[0x104 - 0x4c];
};
void GetSysInfo(CPUSYSINFO *info);                      // 0x43fef0

// The capabilities of the device (glib.h; 0x84 bytes).
struct GHWCAPS {
    char unknown00[0x4c];
    int vshaders;               // +0x4c
    int pshaders;               // +0x50
    char unknown54[0x84 - 0x54];
};
void Ghw_GetDeviceCaps(GHWCAPS *caps);                  // 0x47b9a0
int Ghw_Startup();                                      // 0x47c410
int Ghw_Init(int a, HWND hwnd, int b, int width, int height, int c,
             int windowed, int d, int e);               // 0x47cda0

extern "C" {
int fmem_Init(void);                                    // 0x486b30
void fmem_InitTemp(void);                               // 0x486b60
void file_Init(void);                                   // 0x486e00
}
void CpuInit(void);                                     // 0x43fc90
extern "C" void InitSinTable(void);                     // 0x41d420 (fixmath.cpp)
void SetSimd(int on);                                   // 0x4404f0

// The settings of the views (from g_ViewFlags, 0x14d57b0; the names of
// the fields that oedcad.cpp and oedlayer.cpp know are those of their
// globals).
struct VIEWSTATE {
    DWORD flags;                // +0x000, g_ViewFlags
    int unknown04;
    int unknown08;
    float unknown0c;
    float unknown10;
    float unknown14;
    float unknown18;
    float unknown1c;
    int unknown20;
    int unknown24;
    int unknown28;
    char unknown2c[0x44 - 0x2c];
    int unknown44;
    int unknown48;
    int unknown4c;
    int unknown50;
    int unknown54;
    int unknown58;
    int unknown5c;
    int unknown60;
    int layervisible[3][100];   // +0x064, g_LayerVisible
    int unknown514;
    int unknown518;
    int unknown51c;
};
LRESULT CALLBACK FrameWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam); // 0x4348e0
void LoadSettings(void);                                // 0x434150 (oedmain.cpp)
void UpdateMenus(void);                                 // 0x4333b0 (oedmain.cpp)
void LoadFuncsFile(void);                               // 0x433360 (oedmain.cpp)
HWND CreatePage(int left, int top, int right, int bottom);         // 0x413d40 (oedinfo.cpp)
HWND CreateItemInfo(int left, int top, int right, int bottom);     // 0x413a30 (oedinfo.cpp)
HWND CreateCenterInfo(int left, int top, int right, int bottom);   // 0x413970 (oedinfo.cpp)

extern char g_ExeDir[];                                 // 0x10ff040, the folder of the settings
extern char g_FuncsName[];                              // 0x10fe090, the folder of the program
extern char g_IniFile[];                                // 0x10fef38
extern char g_UserName[];                               // 0x10fe1ec
extern HMENU g_hMainMenu;                               // 0x10fe30c
extern HMENU g_hViewMenu;                               // 0x10fe310
extern HMENU g_hRenderMenu;                             // 0x10fe314
extern HMENU g_hRegMenu;                                // 0x10fe318
extern HACCEL g_hAccel;                                 // 0x10fe31c
extern int g_Indent;                                    // 0x10fe320 (oedinfo.cpp)
extern int g_LineHeight;                                // 0x10fe324 (oedinfo.cpp)
extern HGDIOBJ g_hFont;                                 // 0x10fe3b4, the DIB of the rendering
extern int g_HardwareDevice;                            // 0x10fe7e8
extern int g_10fe1e8;                                   // 0x10fe1e8
extern "C" HWND g_hMainWnd;                             // 0x10fdfec (pff.c)

int g_MainHeapSize;                                     // 0x10fdfe0
int g_TempHeapSize;                                     // 0x10fdfe4
int g_FileHeapSize;                                     // 0x10fdfe8
HINSTANCE g_hInstance2;                                 // 0x10fdff0
char g_ClassName[16];                                   // 0x10fe198
HINSTANCE g_hInstance;                                  // 0x10fe1ac
LPSTR g_CmdLine;                                        // 0x10fe1b0
HWND g_hFrameWnd;                                       // 0x10fe1b4
int g_10fe1e8;                                          // 0x10fe1e8
char g_UserName[256];                                   // 0x10fe1ec
HWND g_hViewWnd;                                        // 0x10fe2ec
HGDIOBJ g_hFont;                                        // 0x10fe3b4
char g_IniFile[MAX_PATH];                               // 0x10fef38
char g_ExeDir[MAX_PATH];                                // 0x10ff040, the folder of the settings
HWND g_hItemInfo;                                       // 0x10fe2f4
HWND g_hCenterInfo;                                     // 0x10fe2f8
HWND g_hDeviceCombo;                                    // 0x10fe3b0
void *g_DibBits;                                        // 0x10fe3b8
BITMAPINFOHEADER g_DibInfo;                             // 0x10fe3bc
RGBQUAD g_DibColors[256];                               // 0x10fe3e4, the colours after g_DibInfo
char g_ModuleFile[MAX_PATH];                            // 0x10fee30
char g_CurDir[MAX_PATH];                                // 0x10ff148
int g_Simd;                                             // 0x1cc85bc

// The devices that the tool bar can choose (the commands of the menu).
#define ID_DEVICE_DX6   40083
#define ID_DEVICE_DX7   40084
#define ID_DEVICE_DX8   40085
NAMEVAL g_DevicesDX6[] = {                              // 0x4b8c3c
    {"DX6 - RivaTNT2", ID_DEVICE_DX6},
    {"", -1},
};
NAMEVAL g_DevicesDX7[] = {                              // 0x4b8c4c
    {"DX6 - RivaTNT2", ID_DEVICE_DX6},
    {"DX7 - GeForce1, GeForce2", ID_DEVICE_DX7},
    {"", -1},
};
NAMEVAL g_DevicesDX8[] = {                              // 0x4b8c64
    {"DX6 - RivaTNT2", ID_DEVICE_DX6},
    {"DX7 - GeForce1, GeForce2", ID_DEVICE_DX7},
    {"DX8 - GeForce3, Radeon8500", ID_DEVICE_DX8},
    {"", -1},
};

// 0x433930: the first settings of the views.
void InitView(VIEWSTATE *v)
{
    int i;

    v->unknown0c = 1.0f;
    v->unknown14 = 1.0f;
    v->unknown18 = 1.0f;
    v->unknown28 = 0;
    v->unknown24 = 0;
    v->unknown20 = 0;
    v->flags = 0x7b00;
    v->unknown04 = 0;
    v->unknown08 = 0;
    v->unknown10 = 0.5f;
    v->unknown54 = 0;
    v->unknown1c = 6.0f;
    v->unknown44 = 0;
    v->unknown48 = 0;
    v->unknown4c = 0;
    v->unknown50 = 0;
    v->unknown58 = 1;
    v->unknown5c = 1;
    v->unknown60 = 32;
    v->unknown514 = 0xfffffff;
    v->unknown51c = 0;
    for (i = 0; i < 300; i++)
        v->layervisible[0][i] = 1;
}

// 0x4365d0: starts the editor.
void InitEditor(HINSTANCE hInst, LPSTR cmd)
{
    RECT rc;
    DWORD size;
    WNDCLASSEX wc;
    GHWCAPS caps;
    CPUSYSINFO info;
    HDC hdc;
    int sel;

    GetCurrentDirectory(MAX_PATH, g_CurDir);
    SHGetSpecialFolderPath(NULL, g_ExeDir, CSIDL_APPDATA, TRUE);
    PathAppend(g_ExeDir, "Novalogic");
    CreateDirectory(g_ExeDir, NULL);
    PathAppend(g_ExeDir, "OED");
    CreateDirectory(g_ExeDir, NULL);
    GetModuleFileName(NULL, g_ModuleFile, MAX_PATH);
    strcpy(g_FuncsName, g_ModuleFile);
    PathRemoveFileSpec(g_FuncsName);
    strcpy(g_IniFile, g_CurDir);
    PathAppend(g_IniFile, "Df4Oed.cfg");
    GetSysInfo(&info);
    SetSimd(info.simd);
    g_hInstance = hInst;
    g_CmdLine = cmd;
    LoadSettings();
    Ghw_Startup();
    g_MainHeapSize = 0x1900000;
    g_TempHeapSize = 0x500000;
    g_FileHeapSize = 0x500000;
    fmem_Init();
    fmem_InitTemp();
    file_Init();
    CpuInit();
    InitSinTable();
    InitView((VIEWSTATE *)&g_ViewFlags);
    strcpy(g_ClassName, "GOEeditor");
    g_hInstance2 = hInst;
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = FrameWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = g_hInstance;
    wc.hIcon = LoadIcon(g_hInstance, MAKEINTRESOURCE(115));
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)1;
    wc.lpszMenuName = NULL;
    wc.lpszClassName = g_ClassName;
    wc.hIconSm = LoadIcon(g_hInstance, MAKEINTRESOURCE(115));
    RegisterClassEx(&wc);
    g_hMainMenu = LoadMenu(hInst, MAKEINTRESOURCE(101));
    g_hAccel = LoadAccelerators(g_hInstance, MAKEINTRESOURCE(107));
    g_hFrameWnd = CreateWindowEx(0, g_ClassName, "Graphic Object Editor",
        WS_OVERLAPPEDWINDOW | WS_MAXIMIZE | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
        NULL, g_hMainMenu, hInst, NULL);
    g_hMainWnd = g_hFrameWnd;
    g_10fe1e8 = 1;
    ShowWindow(g_hFrameWnd, SW_MAXIMIZE);
    GetClientRect(g_hFrameWnd, &rc);
    g_hViewWnd = CreatePage(g_Indent * 21, g_LineHeight * 2 + g_LineHeight / 2,
        rc.right - g_Indent, rc.bottom - g_LineHeight / 2);
    g_hItemInfo = CreateItemInfo(g_Indent, g_LineHeight * 22, g_Indent * 20,
        rc.bottom - g_LineHeight / 2);
    g_hCenterInfo = CreateCenterInfo(g_Indent * 32, 0, g_Indent * 40,
        g_LineHeight * 3 + g_LineHeight / 3);
    SetTimer(g_hFrameWnd, 1, 600000, NULL);
    g_hViewMenu = LoadMenu(hInst, MAKEINTRESOURCE(102));
    g_hViewMenu = GetSubMenu(g_hViewMenu, 0);
    g_hRenderMenu = LoadMenu(hInst, MAKEINTRESOURCE(103));
    g_hRenderMenu = GetSubMenu(g_hRenderMenu, 0);
    g_hRegMenu = LoadMenu(hInst, MAKEINTRESOURCE(111));
    g_hRegMenu = GetSubMenu(g_hRegMenu, 0);
    UpdateMenus();
    UpdateWindow(g_hViewWnd);
    Ghw_Init((int)g_hInstance, g_hViewWnd, g_HardwareDevice, rc.right - g_Indent * 22,
        rc.bottom - g_LineHeight / 2 - (g_LineHeight * 2 + g_LineHeight / 2), 1, 1, 3, 0);
    GetClientRect(g_hViewWnd, &rc);
    g_DibInfo.biSize = sizeof(BITMAPINFOHEADER);
    g_DibInfo.biWidth = (rc.right - rc.left + 16) & 0xfffff0;
    g_DibInfo.biHeight = rc.top - rc.bottom;
    g_DibInfo.biPlanes = 1;
    g_DibInfo.biBitCount = 32;
    g_DibInfo.biCompression = BI_RGB;
    g_DibInfo.biSizeImage = 0;
    g_DibInfo.biXPelsPerMeter = 1000;
    g_DibInfo.biYPelsPerMeter = 1000;
    g_DibInfo.biClrUsed = 0;
    g_DibInfo.biClrImportant = 0;
    hdc = GetDC(g_hFrameWnd);
    g_hFont = CreateDIBSection(hdc, (BITMAPINFO *)&g_DibInfo, DIB_RGB_COLORS, &g_DibBits, NULL, 0);
    // Retail bug: DeleteDC on the DC of GetDC (not ReleaseDC).
    DeleteDC(hdc);
    if (!g_hFont)
        MessageBox(g_hFrameWnd, "Warning: Unable to create DIB for Rendering.", NULL, MB_OK);
    size = 255;
    GetUserName(g_UserName, &size);
    LoadFuncsFile();
    Ghw_GetDeviceCaps(&caps);
    if (caps.vshaders) {
        if (caps.pshaders && caps.vshaders) {
            ComboFill(g_hDeviceCombo, g_DevicesDX8);
            PostMessage(g_hFrameWnd, WM_COMMAND, ID_DEVICE_DX8, 0);
            sel = ID_DEVICE_DX8;
        } else {
            ComboFill(g_hDeviceCombo, g_DevicesDX7);
            PostMessage(g_hFrameWnd, WM_COMMAND, ID_DEVICE_DX7, 0);
            sel = ID_DEVICE_DX7;
        }
    } else {
        ComboFill(g_hDeviceCombo, g_DevicesDX6);
        PostMessage(g_hFrameWnd, WM_COMMAND, ID_DEVICE_DX6, 0);
        sel = ID_DEVICE_DX6;
    }
    ComboSelect(g_hDeviceCombo, sel);
}

// 0x43fc90: the family, the model, the stepping and MMX of the processor
// (cpuid 1), the number of processors (from the affinity mask of the
// process) and the memory.
int g_CpuFamily = 5;                                    // 0x4b9060
int g_NumCpus = 1;                                      // 0x4b9064
int g_CpuModel;                                         // 0x1cc8138
int g_CpuStepping;                                      // 0x1cc813c
int g_CpuMmx;                                           // 0x1cc8140

void CpuInit(void)
{
    DWORD procmask;
    DWORD sysmask;
    DWORD a;
    DWORD d;
    MEMORYSTATUS ms;

    __asm {
        pushad
        mov eax, 1
        cpuid
        mov a, eax
        mov d, edx
        popad
    }
    g_CpuFamily = (a >> 8) & 0xf;
    g_CpuModel = (a >> 4) & 0xf;
    g_CpuStepping = a & 0xf;
    g_CpuMmx = d & 0x800000;
    GetProcessAffinityMask(GetCurrentProcess(), &procmask, &sysmask);
    if (procmask == 1)
        g_NumCpus = procmask;
    else if (procmask == 3)
        g_NumCpus = 2;
    else if (procmask == 15)
        g_NumCpus = 4;
    memset(&ms, 0, sizeof(ms));
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatus(&ms);
}

// 0x4404f0: SIMD (SSE) of the processor.
void SetSimd(int on)
{
    g_Simd = on;
}
