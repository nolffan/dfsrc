/*
 * process.c -- RunProcess, the one function of REVUPDAT.EXE that is not
 * in revupdat.c. Reconstructed for dfsrc.
 *
 * The Rich header has one object without a @comp.id: a compiler older than
 * VC6. Visual C++ 5.0 (cl 11.00.7303) puts each constant return value
 * before `pop edi`, as retail does; VC6 puts it after. UPDATE.EXE has a
 * later copy of this function (src/UPDATE/process.c).
 *
 * near: the retail code tests CreateProcess's result with `cmp eax,esi`
 * (esi holds the zero that the NULL arguments push) where ours has `test
 * eax,eax`. The forms of the test tried (== FALSE, == NULL, a variable, !,
 * one exit) do not change it.
 */
#include <windows.h>
#include <string.h>

/* Starts `cmdline`. With `wait`, waits for it to end and returns its exit
 * code; else returns 0. -1 if it cannot be started. */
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
