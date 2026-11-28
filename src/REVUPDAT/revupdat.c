/*
 * REVUPDAT.EXE -- NovaLogic's update helper (1999). Reconstructed for dfsrc.
 *
 * UPDATE.EXE, the online updater, cannot replace itself while it runs: it
 * downloads its new version as update.new and starts this program, with
 * its own command line. This program writes update.inf (an empty [UPDATE]
 * section), waits, puts update.new in the place of update.exe, and starts
 * "update.exe <window> <command line>" again. Its window is minimised and
 * only shows the errors.
 *
 * Visual C++ 6.0 (cl 12.00.8168), /O2, the static C runtime.
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define WM_DOUPDATE     (WM_USER + 10)

HINSTANCE g_hInstance;
HWND g_hWnd;
char *g_lpCmdLine;

/* Starts `cmdline`. With `wait`, waits for it to end and returns its exit
 * code; else returns 0. -1 if it cannot be started.
 *
 * near: the retail code tests CreateProcess's result with `cmp esi,eax`
 * (esi holds the zero that the NULL arguments push) where ours has `test
 * eax,eax`, and it sets each constant return value before `pop edi`, not
 * after. No compiler revision or flag that we hold changes either, nor do
 * the forms of the test tried (== FALSE, == NULL, a variable, !). */
int RunProcess(char *cmdline, int wait)
{
    STARTUPINFO si;
    PROCESS_INFORMATION pi;
    DWORD code;

    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    si.lpReserved = NULL;
    si.lpDesktop = NULL;
    si.lpTitle = NULL;
    si.dwX = 0;
    si.dwY = 0;
    si.dwXSize = 0;
    si.dwYSize = 0;
    si.dwXCountChars = 0;
    si.dwYCountChars = 0;
    si.dwFillAttribute = 0;
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_SHOWNORMAL;
    si.cbReserved2 = 0;
    si.lpReserved2 = NULL;
    si.hStdInput = NULL;
    si.hStdOutput = NULL;
    si.hStdError = NULL;
    if (CreateProcess(NULL, cmdline, NULL, NULL, FALSE,
                      CREATE_SEPARATE_WOW_VDM | NORMAL_PRIORITY_CLASS,
                      NULL, NULL, &si, &pi) == FALSE)
        return -1;
    if (!wait)
        return 0;
    code = STILL_ACTIVE;
    do
        GetExitCodeProcess(pi.hProcess, &code);
    while (code == STILL_ACTIVE);
    return code;
}

void CenterWindow(HWND hWnd)
{
    RECT desktop;
    RECT window;
    int width;
    int height;

    GetWindowRect(GetDesktopWindow(), &desktop);
    GetWindowRect(hWnd, &window);
    height = window.bottom - window.top;
    width = window.right - window.left;
    MoveWindow(hWnd, ((desktop.right - desktop.left) >> 1) - (width >> 1),
               ((desktop.bottom - desktop.top) >> 1) - (height >> 1),
               width, height, TRUE);
}

void Fail(char *message)
{
    if (message)
        MessageBox(g_hWnd, message, "Update Revision Control", MB_TOPMOST);
    PostQuitMessage(1);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    WNDCLASSEX wc;
    MSG msg;

    g_lpCmdLine = lpCmdLine;
    g_hInstance = hInstance;
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = "UpdateRev";
    wc.hIconSm = NULL;
    RegisterClassEx(&wc);
    g_hWnd = CreateWindowEx(0, "UpdateRev", "UpdateRev", WS_OVERLAPPEDWINDOW,
                            0, 0, 0, 0, NULL, NULL, hInstance, NULL);
    if (g_hWnd == NULL)
        GetLastError();
    else
        CenterWindow(g_hWnd);
    ShowWindow(g_hWnd, SW_MINIMIZE);
    UpdateWindow(g_hWnd);
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    char buffer[128];
    DWORD written;
    HANDLE file;

    switch (message) {
    case WM_CREATE:
        SetWindowText(hWnd, "Update Revision Control");
        PostMessage(hWnd, WM_DOUPDATE, 0, 0);
        return 0;
    case WM_SIZE:
        ShowWindow(hWnd, SW_MINIMIZE);
        SetActiveWindow(hWnd);
        return 0;
    case WM_DOUPDATE:
        file = CreateFile("update.inf", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                          FILE_ATTRIBUTE_NORMAL, NULL);
        if (file != INVALID_HANDLE_VALUE) {
            memset(buffer, 0, sizeof(buffer));
            sprintf(buffer, "[UPDATE]%c%cDAT=0%c%c", 13, 10, 13, 10);
            WriteFile(file, buffer, strlen(buffer), &written, NULL);
            CloseHandle(file);
        }
        file = CreateFile("update.new", GENERIC_READ, 0, NULL, OPEN_EXISTING,
                          FILE_ATTRIBUTE_NORMAL, NULL);
        if (file != INVALID_HANDLE_VALUE) {
            CloseHandle(file);
            Sleep(2000);
            if (!DeleteFile("update.exe")) {
                sprintf(buffer, "ERROR: Could not delete 'Update.exe'. (%lu)", GetLastError());
                Fail(buffer);
            }
            if (!MoveFile("update.new", "update.exe")) {
                sprintf(buffer, "ERROR: Could not move 'Update.new' to 'Update.exe'. (%lu)", GetLastError());
                Fail(buffer);
            }
            DeleteFile("update.new");
        }
        sprintf(buffer, "update.exe %lu %s", hWnd, g_lpCmdLine);
        if (RunProcess(buffer, 0)) {
            sprintf(buffer, "ERROR: Could not re-launch 'Update.exe'.");
            Fail(buffer);
        }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}
