/* ibdll.cpp -- IBrowse.dll: the page plug-ins (IBDLL). A page with the
 * comment <!--IBDLL:<dll> ...--> is made by a DLL with the export
 * ibdll_MsgHandler (for example IBGL.dll, docs/IBGL.md). The browser keeps
 * a list of the loaded DLLs; a mutex protects the list and each call.
 * 0x100158a0..0x10015c98 in the retail DLL.
 */
#include <stdio.h>
#include <stdlib.h>
#include "ibrowse.h"

int ib_StrCmp(const char *a, const char *b);                    /* 0x1001b280 */

/* 0x100158a0 */
void ib_WriteProfileInt(const char *section, const char *key, int value, const char *file)
{
    char buf[28];

    sprintf(buf, "%d", value);
    WritePrivateProfileStringA(section, key, buf, file);
}

/* 0x100158e0 */
IBDLLMGR *ibdll_Create(void)
{
    IBDLLMGR *m = (IBDLLMGR *)malloc(sizeof(IBDLLMGR));
    if (!m)
        return 0;
    m->mutex = CreateMutexA(0, FALSE, 0);
    m->head = 0;
    m->tail = 0;
    m->count = 0;
    m->current = 0;
    return m;
}

/* 0x10015920 */
void ibdll_Remove(IBDLL *d)
{
    if (!d)
        return;
    IBDLLMGR *m = d->mgr;
    WaitForSingleObject(m->mutex, INFINITE);
    if (m->current == d)
        m->current = 0;
    if (d->prev)
        d->prev->next = d->next;
    else
        m->head = d->next;
    if (d->next)
        d->next->prev = d->prev;
    else
        m->tail = d->prev;
    m->count--;
    if (d->module)
    {
        FreeLibrary(d->module);
        d->module = 0;
    }
    free(d);
    ReleaseMutex(m->mutex);
}

/* 0x100159a0 */
void ibdll_Unload(IBDLLMGR *m)
{
    if (!m)
        return;
    while (m->tail)
        ibdll_Remove(m->tail);
}

/* 0x100159d0 */
IBDLL *ibdll_Find(IBDLLMGR *m, const char *name)
{
    if (!m)
        return 0;
    if (!name)
        return 0;
    for (IBDLL *d = m->head; d; d = d->next)
    {
        if (!ib_StrCmp(d->name, name))
            return d;
    }
    return 0;
}

/* 0x10015a20 */
int ibdll_Send(IBDLL *d, void *msg)
{
    if (!d)
        return -1;
    IBDLLMGR *m = d->mgr;
    if (!msg)
        return -1;
    if (!d->fn)
        return -1;
    WaitForSingleObject(m->mutex, INFINITE);
    d->fn(msg);
    ReleaseMutex(m->mutex);
    return 0;
}

/* 0x10015a70 */
void ibdll_Free(IBDLLMGR *m)
{
    if (!m)
        return;
    while (m->tail)
        ibdll_Remove(m->tail);
    if (m->mutex)
    {
        CloseHandle(m->mutex);
        m->mutex = 0;
    }
    free(m);
}

/* 0x10015ac0 */
IBDLL *ibdll_Load(IBDLLMGR *m, const char *name)
{
    IBDLLMSG msg;
    int version;

    if (!m)
        return 0;
    if (!name)
        return 0;
    WaitForSingleObject(m->mutex, INFINITE);
    IBDLL *d = ibdll_Find(m, name);
    if (d)
    {
        ReleaseMutex(m->mutex);
        return d;
    }
    HMODULE module = LoadLibraryA(name);
    if (!module)
    {
        ReleaseMutex(m->mutex);
        return 0;
    }
    IBDLLMSGFN fn = (IBDLLMSGFN)GetProcAddress(module, "ibdll_MsgHandler");
    if (!fn)
    {
        FreeLibrary(module);
        ReleaseMutex(m->mutex);
        return 0;
    }
    memset(&msg, 0, sizeof(msg));
    msg.type = 1;
    msg.version = &version;
    fn(&msg);
    if (version != 0x10000)
    {
        FreeLibrary(module);
        ReleaseMutex(m->mutex);
        return 0;
    }
    d = (IBDLL *)malloc(ib_strlen(name) + 1 + 0x18);
    if (!d)
    {
        FreeLibrary(module);
        ReleaseMutex(m->mutex);
        return 0;
    }
    d->name = d->namebuf;
    d->module = module;
    d->fn = fn;
    strcpy(d->name, name);
    d->mgr = m;
    d->prev = m->tail;
    d->next = 0;
    if (d->prev)
        d->prev->next = d;
    else
        m->head = d;
    if (d->next)
        d->next->prev = d;
    else
        m->tail = d;
    m->count++;
    ReleaseMutex(m->mutex);
    return d;
}

/* 0x10015c50: the plug-in of a name (loaded if needed); with no name, the
 * current one */
IBDLL *ibdll_Get(IBDLLMGR *m, const char *name, int setcurrent)
{
    if (!m)
        return 0;
    if (!name)
        return m->current;
    IBDLL *d = ibdll_Find(m, name);
    if (!d)
    {
        d = ibdll_Load(m, name);
        if (!d)
            return 0;
    }
    if (setcurrent)
        m->current = d;
    return d;
}
