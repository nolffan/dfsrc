/* winmm.c -- Linux: the multimedia timers of winmm (timeGetTime,
 * timeSetEvent), which drive the game's clock (sysmgr.c), and its
 * joystick functions, which find no joystick here: the joystick is
 * DirectInput's (to come, on SDL2). */
#include "win32_internal.h"

#include <mmsystem.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

DWORD timeGetTime(void)
{
    return GetTickCount();
}

MMRESULT timeBeginPeriod(UINT ms) { (void)ms; return TIMERR_NOERROR; }
MMRESULT timeEndPeriod(UINT ms) { (void)ms; return TIMERR_NOERROR; }

MMRESULT timeGetDevCaps(TIMECAPS *tc, UINT size)
{
    if (!tc || size < sizeof(*tc))
        return 97;  /* TIMERR_STRUCT */
    tc->wPeriodMin = 1;
    tc->wPeriodMax = 1000000;
    return TIMERR_NOERROR;
}

/* An event: a thread that calls the function at each period (or once),
 * on a clock that does not drift (the next time is the last one plus the
 * period). */
#define MAX_EVENTS 16
typedef struct {
    pthread_t thread;
    volatile int run;
    UINT id;
    UINT delay;
    UINT flags;
    LPTIMECALLBACK fn;
    DWORD_PTR user;
} event;

static event s_Events[MAX_EVENTS];
static pthread_mutex_t s_Lock = PTHREAD_MUTEX_INITIALIZER;
static UINT s_NextId = 1;

static void add_ms(struct timespec *t, UINT ms)
{
    t->tv_sec += ms / 1000;
    t->tv_nsec += (long)(ms % 1000) * 1000000L;
    if (t->tv_nsec >= 1000000000L) {
        t->tv_sec++;
        t->tv_nsec -= 1000000000L;
    }
}

static void *event_main(void *p)
{
    event *e = (event *)p;
    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);
    for (;;) {
        add_ms(&next, e->delay ? e->delay : 1);
        while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL) == EINTR)
            ;
        if (!e->run)
            break;
        e->fn(e->id, 0, e->user, 0, 0);
        if (!(e->flags & TIME_PERIODIC))
            break;
        /* behind by more than a period (the machine was busy): go on from
         * now, as Windows does not call the missed ones at once either */
        {
            struct timespec now;
            clock_gettime(CLOCK_MONOTONIC, &now);
            if (now.tv_sec > next.tv_sec + 1)
                next = now;
        }
    }
    return NULL;
}

MMRESULT timeSetEvent(UINT delay, UINT res, LPTIMECALLBACK fn, DWORD_PTR user, UINT flags)
{
    int i;
    (void)res;
    pthread_mutex_lock(&s_Lock);
    for (i = 0; i < MAX_EVENTS; i++)
        if (!s_Events[i].id)
            break;
    if (i == MAX_EVENTS) {
        pthread_mutex_unlock(&s_Lock);
        return 0;
    }
    s_Events[i].id = s_NextId++;
    s_Events[i].delay = delay;
    s_Events[i].flags = flags;
    s_Events[i].fn = fn;
    s_Events[i].user = user;
    s_Events[i].run = 1;
    if (pthread_create(&s_Events[i].thread, NULL, event_main, &s_Events[i]) != 0) {
        s_Events[i].id = 0;
        pthread_mutex_unlock(&s_Lock);
        return 0;
    }
    pthread_mutex_unlock(&s_Lock);
    return s_Events[i].id;
}

MMRESULT timeKillEvent(UINT id)
{
    int i;
    pthread_t t = 0;
    int self = 0;
    pthread_mutex_lock(&s_Lock);
    for (i = 0; i < MAX_EVENTS; i++)
        if (id && s_Events[i].id == id) {
            s_Events[i].run = 0;
            t = s_Events[i].thread;
            self = pthread_equal(t, pthread_self());
            break;
        }
    pthread_mutex_unlock(&s_Lock);
    if (i == MAX_EVENTS)
        return 97;  /* TIMERR_NOCANDO */
    /* the event's own function may kill it: then its thread ends by itself */
    if (self)
        pthread_detach(t);
    else
        pthread_join(t, NULL);
    pthread_mutex_lock(&s_Lock);
    s_Events[i].id = 0;
    pthread_mutex_unlock(&s_Lock);
    return TIMERR_NOERROR;
}

/* --- the joystick of winmm: none -------------------------------------- */

UINT joyGetNumDevs(void)
{
    return 0;
}

MMRESULT joyGetDevCapsA(UINT_PTR id, JOYCAPS *caps, UINT size)
{
    (void)id;
    if (caps && size)
        memset(caps, 0, size < sizeof(*caps) ? size : sizeof(*caps));
    return 167;     /* JOYERR_UNPLUGGED */
}

MMRESULT joyGetPosEx(UINT id, JOYINFOEX *ji)
{
    (void)id; (void)ji;
    return 167;
}
