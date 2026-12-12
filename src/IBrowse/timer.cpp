/* timer.cpp -- IBrowse.dll: a one-shot timer in its own thread.
 * 0x10012700..0x100128de in the retail DLL.
 */
#include <process.h>
#include "ibrowse.h"

/* 0x10012700 */
IBTimer::IBTimer()
{
    m_ctx = 0;
}

/* empty (the retail link folds it with the others into 0x10012710) */
IBTimer::~IBTimer()
{
}

/* 0x10012720: stop the thread; wait while the callback does not run */
void IBTimer::Stop()
{
    if (m_ctx)
    {
        m_stop = 1;
        SetEvent(m_ctx->event);
        while (m_ctx && !m_busy)
            Sleep(0);
    }
}

/* 0x10012760: wait for the period; a Reset starts the period again */
static void __cdecl ib_TimerProc(void *p)
{
    IBTIMERCTX *c = (IBTIMERCTX *)p;
    DWORD r;
    do
    {
        c->owner->m_busy = 0;
        r = WaitForSingleObject(c->event, c->period);
        if (c->owner->m_stop || r == WAIT_TIMEOUT)
            break;
    } while (r != WAIT_FAILED);
    if (!c->owner->m_stop)
    {
        c->owner->m_busy = 1;
        try
        {
            c->proc(c->owner, c->a, c->b);
        }
        catch (...)
        {
        }
        c->owner->m_busy = 0;
    }
    CloseHandle(c->event);
    c->owner->m_ctx = 0;
    delete c;
}

/* 0x10012820 */
long IBTimer::Reset()
{
    if (m_ctx)
        SetEvent(m_ctx->event);
    return 0;
}

/* 0x10012840 */
long IBTimer::Start(unsigned long period, IBTIMERPROC proc, int a, int b)
{
    if (m_ctx)
        Stop();
    m_ctx = new IBTIMERCTX;
    if (!m_ctx)
        return E_OUTOFMEMORY;
    m_ctx->owner = this;
    m_ctx->a = a;
    m_ctx->b = b;
    m_ctx->period = period;
    m_ctx->proc = proc;
    m_ctx->event = CreateEventA(0, FALSE, FALSE, 0);
    m_stop = 0;
    if (_beginthread(ib_TimerProc, 0, m_ctx) == (uintptr_t)-1)
    {
        if (m_ctx)
        {
            delete m_ctx;
            m_ctx = 0;
        }
        return E_FAIL;
    }
    return 0;
}

/* the trace of the data that goes on the network (http.cpp): empty in the
 * release build (the retail link folds it with the other empty functions) */
void ib_Trace(const char *fmt, ...)
{
}
