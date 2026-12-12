/*
 * process.c -- runs another program (PACK.EXE, the new UPDATE.EXE, the
 * commands of the update) and waits for its end.
 *
 * The one C file of Visual C++ .NET 2002 (cl 13.00) in the image: its
 * neighbours are of Visual C++ 6.0.
 */
#include <windows.h>
#include "update.h"

/* 0x4048e0: runs cmd with its output to the file out */
int RunRedirected(char *cmd, int wait, int *code, char *out)
{
    DWORD exitCode;
    PROCESS_INFORMATION pi;
    STARTUPINFO si;
    HANDLE h;
    BOOL ok;

    h = CreateFile(out, GENERIC_READ | GENERIC_WRITE,
                   FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CREATE_ALWAYS,
                   FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return (int)h;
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
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.cbReserved2 = 0;
    si.lpReserved2 = NULL;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = h;
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    ok = CreateProcess(NULL, cmd, NULL, NULL, FALSE,
                       CREATE_SEPARATE_WOW_VDM | HIGH_PRIORITY_CLASS,
                       NULL, NULL, &si, &pi);
    if (code)
        *code = GetLastError();
    CloseHandle(h);
    if (!ok)
        return -1;
    if (wait) {
        exitCode = STILL_ACTIVE;
        while (exitCode == STILL_ACTIVE)
            GetExitCodeProcess(pi.hProcess, &exitCode);
        if (code)
            *code = exitCode;
    }
    return 0;
}

/* 0x404a10: runs cmd; with wait, gives its exit code */
int RunProcess(char *cmd, int wait)
{
    DWORD exitCode;
    PROCESS_INFORMATION pi;
    STARTUPINFO si;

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
    if (!CreateProcess(NULL, cmd, NULL, NULL, FALSE,
                       CREATE_SEPARATE_WOW_VDM | NORMAL_PRIORITY_CLASS,
                       NULL, NULL, &si, &pi))
        return -1;
    if (!wait)
        return 0;
    exitCode = STILL_ACTIVE;
    while (exitCode == STILL_ACTIVE)
        GetExitCodeProcess(pi.hProcess, &exitCode);
    return exitCode;
}
