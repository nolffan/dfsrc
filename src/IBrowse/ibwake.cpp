/* ibwake.cpp -- IBrowse.dll: the sleep state, the callbacks to the game,
 * the abort flag and the shell open. 0x100189e0..0x10018b1b in the retail
 * DLL.
 */
#include "ibrowse.h"
#include <shellapi.h>

HANDLE g_hWakeEvent;                    /* 0x10048638 */
int g_NoWakeEvent;                      /* 0x1004863c */
int g_Abort;                            /* 0x10048640 */
void (*g_Callbacks[8])(void);           /* 0x1004864c */
int g_Sleeping;                         /* 0x1004866c */

typedef void (*IBCALLBACKFN)(int arg);

/* 0x100189e0 */
int ibrowse_IsAsleep(void)
{
    if (g_RenderOff || g_Sleeping)
        return 1;
    return 0;
}

/* 0x10018a00: RETAIL BUG: index 8 writes g_Sleeping (docs/RETAIL_BUGS.md) */
int ibrowse_SetCallbackFn(int which, void (*fn)(void))
{
    if (which > 8)
        return E_FAIL;
    g_Callbacks[which] = fn;
    return 0;
}

/* 0x10018a20: callbacks 1 and 5 with wait set stop the browser thread
 * until the game wakes it again */
void ib_Callback(int which, int arg, int wait)
{
    if (g_RenderOff || g_Sleeping || g_Abort)
        return;
    if (wait && !g_NoWakeEvent && (which == 5 || which == 1))
    {
        ResetEvent(g_hWakeEvent);
        Sleep(500);
        IBCALLBACKFN fn = (IBCALLBACKFN)g_Callbacks[which];
        if (fn)
            fn(arg);
        if (!ibrowse_IsAsleep() && !g_Abort)
            WaitForSingleObject(g_hWakeEvent, INFINITE);
        return;
    }
    IBCALLBACKFN fn = (IBCALLBACKFN)g_Callbacks[which];
    if (fn)
        fn(arg);
}

/* 0x10018ad0 */
int ib_ShellOpen(const char *file)
{
    ShellExecuteA(0, 0, file, 0, 0, 0);
    return 0;
}

/* 0x10018af0 */
void ib_SetAbort(int abort)
{
    g_Abort = abort;
    SetEvent(g_hWakeEvent);
    if (abort && g_Browser)
        g_Browser->Clear();
}
