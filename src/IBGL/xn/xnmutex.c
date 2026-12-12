/* xnmutex.c -- NovaLogic's xn library: mutexes */
#include <windows.h>
#include "xn.h"

/* 0x1000daa0 */
void *xnmutex_Create(void)
{
    return CreateMutex(NULL, FALSE, NULL);
}

/* 0x1000dab0 */
void xnmutex_Destroy(void *mutex)
{
    if (mutex != NULL)
        CloseHandle(mutex);
}

/* 0x1000dac0 */
void xnmutex_Lock(void *mutex)
{
    if (mutex != NULL)
        WaitForSingleObject(mutex, INFINITE);
}

/* 0x1000dae0 */
void xnmutex_Unlock(void *mutex)
{
    if (mutex != NULL)
        ReleaseMutex(mutex);
}
