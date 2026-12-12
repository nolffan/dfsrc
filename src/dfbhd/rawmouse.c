/* rawmouse.c -- the modern build only: the movement of the mouse from raw
 * input (WM_INPUT), in place of the movement of the cursor.
 *
 * Retail (mouse_Read, input.c) reads the position of the cursor and puts
 * the cursor back at (320, 240) of the window at each frame. Thus the
 * movement has the acceleration of Windows ("Enhance pointer precision")
 * and the speed of the pointer, and it stops at the edge of the screen in
 * a window. Raw input gives the counts of the mouse: no acceleration. With
 * the default speed of the pointer of Windows (6 of 11) and no
 * acceleration, one count is one pixel of the cursor: thus the speed of
 * the game stays the same by default.
 *
 * mouse_Read still puts the cursor back at the centre (the buttons and
 * the cursor stay in the window). The buttons and the wheel still come
 * from the messages of the window.
 *
 * [Mouse] of modern.ini:
 *   RawInput  1: raw input (default); 0: the cursor, as retail
 * When no WM_INPUT message comes (raw input not available), mouse_Read
 * uses the cursor, as retail.
 */

#ifdef DFSRC_MODERN

#include <windows.h>
#include "modern.h"

/* The raw input of user32 (Windows XP); the headers of VC6 do not have
 * it. */
#define DF_WM_INPUT 0x00ff
#define DF_RID_INPUT 0x10000003
#define DF_RIM_TYPEMOUSE 0
#define DF_MOUSE_MOVE_ABSOLUTE 1
#define DF_MOUSE_VIRTUAL_DESKTOP 2
#define DF_SM_CXVIRTUALSCREEN 78
#define DF_SM_CYVIRTUALSCREEN 79

typedef struct {
    USHORT usUsagePage;
    USHORT usUsage;
    DWORD dwFlags;
    HWND hwndTarget;
} DFRAWINPUTDEVICE;

typedef struct {
    DWORD dwType;
    DWORD dwSize;
    HANDLE hDevice;
    WPARAM wParam;
} DFRAWINPUTHEADER;

typedef struct {
    USHORT usFlags;
    USHORT pad;
    ULONG ulButtons;
    ULONG ulRawButtons;
    LONG lLastX;
    LONG lLastY;
    ULONG ulExtraInformation;
} DFRAWMOUSE;

typedef struct {
    DFRAWINPUTHEADER header;
    union {
        DFRAWMOUSE mouse;
        BYTE other[64];
    } data;
} DFRAWINPUT;

typedef BOOL (WINAPI *REGRAWFN)(const DFRAWINPUTDEVICE *, UINT, UINT);
typedef UINT (WINAPI *GETRAWFN)(HANDLE, UINT, LPVOID, PUINT, UINT);

int g_MouseSum[4];
static GETRAWFN s_GetRawInputData;
static int s_On;                        /* registered */
static int s_Seen;                      /* a WM_INPUT of the mouse came */
static long s_Dx, s_Dy;
static int s_HaveAbs;
static long s_AbsX, s_AbsY;
static DWORD s_LastRead;

void rawmouse_Init(void *hwnd)
{
    HMODULE user;
    REGRAWFN reg;
    DFRAWINPUTDEVICE dev;

    if (s_On || !cfg_GetInt("Mouse", "RawInput", 1))
        return;
    user = GetModuleHandle("user32.dll");
    if (!user)
        return;
    reg = (REGRAWFN)GetProcAddress(user, "RegisterRawInputDevices");
    s_GetRawInputData = (GETRAWFN)GetProcAddress(user, "GetRawInputData");
    if (!reg || !s_GetRawInputData)
        return;
    dev.usUsagePage = 1;                /* generic desktop */
    dev.usUsage = 2;                    /* mouse */
    dev.dwFlags = 0;                    /* the messages of the mouse stay */
    dev.hwndTarget = (HWND)hwnd;
    if (reg(&dev, 1, sizeof(dev)))
        s_On = 1;
}

/* WM_INPUT: adds the movement. The caller gives the message to
 * DefWindowProc after this. */
int rawmouse_Message(void *hwnd, unsigned int msg, unsigned int wParam, long lParam)
{
    DFRAWINPUT ri;
    UINT size = sizeof(ri);
    long x, y;

    if (!s_On || msg != DF_WM_INPUT)
        return 0;
    if (s_GetRawInputData((HANDLE)lParam, DF_RID_INPUT, &ri, &size,
                          sizeof(DFRAWINPUTHEADER)) == (UINT)-1)
        return 0;
    if (ri.header.dwType != DF_RIM_TYPEMOUSE)
        return 0;
    s_Seen = 1;
    if (ri.data.mouse.usFlags & DF_MOUSE_MOVE_ABSOLUTE) {
        /* a tablet or a remote desktop: 0..65535 over the screen */
        int w, h;

        if (ri.data.mouse.usFlags & DF_MOUSE_VIRTUAL_DESKTOP) {
            w = GetSystemMetrics(DF_SM_CXVIRTUALSCREEN);
            h = GetSystemMetrics(DF_SM_CYVIRTUALSCREEN);
        } else {
            w = GetSystemMetrics(SM_CXSCREEN);
            h = GetSystemMetrics(SM_CYSCREEN);
        }
        x = (long)(((__int64)ri.data.mouse.lLastX * w) / 65535);
        y = (long)(((__int64)ri.data.mouse.lLastY * h) / 65535);
        if (s_HaveAbs) {
            s_Dx += x - s_AbsX;
            s_Dy += y - s_AbsY;
        }
        s_AbsX = x;
        s_AbsY = y;
        s_HaveAbs = 1;
    } else {
        s_Dx += ri.data.mouse.lLastX;
        s_Dy += ri.data.mouse.lLastY;
    }
    return 1;
}

/* The movement since the last read. 0: no raw input; then the caller uses
 * the cursor. A movement older than half a second (the menus, a load) is
 * not given. */
int rawmouse_Read(int *dx, int *dy)
{
    DWORD now = GetTickCount();
    int stale = now - s_LastRead > 500;

    s_LastRead = now;
    if (!s_On || !s_Seen)
        return 0;
    *dx = stale ? 0 : s_Dx;
    *dy = stale ? 0 : s_Dy;
    s_Dx = 0;
    s_Dy = 0;
    return 1;
}

void rawmouse_Flush(void)
{
    s_Dx = 0;
    s_Dy = 0;
}

#endif /* DFSRC_MODERN */
