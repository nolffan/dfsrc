/* ibgl.cpp -- IBGL.dll: the entry points */
#include <windows.h>
#include "ibgl.h"

static IBGlDll *s_dll;          /* 0x10020d84 */
static void *s_mutex;           /* 0x10020d88 */

/* 0x10002050 */
extern "C" __declspec(dllexport) int ibdll_MsgHandler(IBDLLMSG *msg)
{
    int a, b;

    if (s_dll == NULL)
        return -1;
    xnmutex_Lock(s_mutex);
    if (msg != NULL) {
        switch (msg->type) {
        case IBDLL_GETVERSION:
            if (msg->a == 0)
                break;
            if (s_dll->GetVersion(&a) < 0)
                break;
            *(int *)msg->a = a;
            xnmutex_Unlock(s_mutex);
            return 0;
        case IBDLL_SETPAGE:
            if (msg->a == 0)
                break;
            if ((unsigned int)msg->b < 1)
                break;
            if (s_dll->SetPage((const char *)msg->a, msg->b) < 0)
                break;
            xnmutex_Unlock(s_mutex);
            return 0;
        case IBDLL_COMMAND:
            if (msg->a == 0)
                break;
            if ((unsigned int)msg->b < 1)
                break;
            if (s_dll->Command((const char *)msg->a, msg->b, msg->c,
                               msg->d) < 0)
                break;
            xnmutex_Unlock(s_mutex);
            return 0;
        case IBDLL_GETPAGE:
            if (s_dll->GetPage((char **)&a, &b) < 0)
                break;
            msg->a = a;
            msg->b = b;
            xnmutex_Unlock(s_mutex);
            return 0;
        }
    }
    xnmutex_Unlock(s_mutex);
    return -1;
}

/* 0x100021d0 */
BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        xnet_Init();
        s_mutex = xnmutex_Create();
        s_dll = IBGlDll_Create();
        return TRUE;
    case DLL_PROCESS_DETACH:
        IBGlDll_Destroy(&s_dll);
        xnmutex_Destroy(s_mutex);
        s_mutex = NULL;
        xnet_Shutdown();
        break;
    }
    return TRUE;
}

/* 0x10004bc0 */
int IBGlDll::GetVersion(int *version)
{
    if (version == NULL)
        return -1;
    *version = 0x10000;
    return 0;
}
