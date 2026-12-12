/* xnthread.c -- NovaLogic's xn library: a worker thread that calls its
 * tasks again and again */
#include <windows.h>
#include <process.h>
#include "xn.h"

/* 0x10011590 */
static void xnthread_Proc(void *arg)
{
    XNTHREAD *t = (XNTHREAD *)arg;
    XNTASK *task, *next;

    t->running = 1;
    while (!t->stop) {
        xnmutex_Lock(t->mutex);
        for (task = t->first; task != NULL; task = next) {
            next = task->next;
            if (task->func(task->arg) <= 0) {
                t->stop = 1;
                break;
            }
        }
        xnmutex_Unlock(t->mutex);
        if (t->stop)
            break;
        xnthread_Sleep(t->sleep);
    }
    t->running = 0;
    _endthread();
}

/* 0x10011610 */
XNTHREAD *xnthread_Create(int sleep)
{
    void *m;
    XNTHREAD *t;

    if (g_xnet == NULL)
        return NULL;
    m = xnmutex_Create();
    if (m == NULL)
        return NULL;
    t = (XNTHREAD *)xnmem_Allocate(g_xnet->pool, sizeof(XNTHREAD), XNMEM_ZERO,
                                   "_XNTHREAD");
    if (t == NULL) {
        xnmutex_Destroy(m);
        return NULL;
    }
    t->mutex = m;
    t->sleep = sleep;
    t->running = 0;
    t->stop = 0;
    return t;
}

/* 0x10011670 */
void xnthread_Destroy(XNTHREAD *t)
{
    xnthread_Run(t, 0);
    xnmutex_Destroy(t->mutex);
    t->mutex = NULL;
    xnmem_Free(t);
}

/* 0x100116a0: starts the thread (run), else stops it and waits */
int xnthread_Run(XNTHREAD *t, int run)
{
    if (run) {
        t->stop = 0;
        if (!t->running) {
            if (_beginthread(xnthread_Proc, 0, t) == -1)
                return -1;
        }
    } else {
        t->stop = 1;
        while (t->running)
            xnthread_Sleep(t->sleep >> 1);
    }
    return 0;
}

/* 0x10011700 */
XNTASK *xnthread_AddTask(XNTHREAD *t, int (*func)(void *), void *arg)
{
    XNTASK *task;

    if (g_xnet == NULL)
        return NULL;
    if (func == NULL)
        return NULL;
    task = (XNTASK *)xnmem_Allocate(g_xnet->pool, sizeof(XNTASK), XNMEM_ZERO,
                                    "_XNTHREAD_TASK");
    if (task == NULL)
        return NULL;
    task->func = func;
    task->arg = arg;
    xnmutex_Lock(t->mutex);
    task->thread = t;
    task->prev = t->last;
    task->next = NULL;
    if (task->prev != NULL)
        task->prev->next = task;
    else
        t->first = task;
    if (task->next != NULL)
        task->next->prev = task;
    else
        t->last = task;
    t->count++;
    xnmutex_Unlock(t->mutex);
    return task;
}

/* 0x100117a0 */
void xnthread_Sleep(unsigned int ms)
{
    Sleep(ms);
}
