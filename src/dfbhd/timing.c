/* timing.c -- the modern build only: the clock of the frames and the
 * frame limit.
 *
 * The game runs its simulation at a fixed rate (RunMenus, dbf.cpp): steps
 * of 4 ms, the frame function of the menu (GameLoop in a mission) at each
 * fourth step (16 ms, 62.5 Hz), then one draw. Retail measures the time
 * with GetTickCount and smooths it with a mean of 1/8 at each frame. The
 * modern build gives RunMenus the exact time of the high-resolution
 * counter, in the same units (1/16 ms): the sum of the steps is the real
 * time at each frame rate. The limit waits before each frame.
 *
 * [Timing] of modern.ini:
 *   FrameLimit  60, 120, 144, 240 or 0 (no limit); default 0
 *   VSync       1: the present waits for the vertical blank; default 0
 *   MenuLimit   the limit in the menus when FrameLimit is 0; default 240
 * DFSRC_TIMING_LOG=<file> (environment): one line each second (the frames,
 * the steps of the simulation and the time), for the tests.
 * DFSRC_TEST_DRAWS=<n> (environment, a test): n draws of the mission in
 * each frame, thus draws without a frame of the game between them, as at
 * a frame rate above 62.5.
 */

#ifdef DFSRC_MODERN

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "modern.h"

int g_FrameLimit;
int g_VSync;
int g_DrawTicks;
int g_TestDraws = 1;
static int s_MenuLimit;

static LARGE_INTEGER s_Freq;            /* counts each second */
static __int64 s_Last;                  /* the count at the last Elapsed16 */
static __int64 s_Rem;                   /* the rest of the last division */
static __int64 s_Next;                  /* the start of the next frame */
static int s_Init;

static FILE *s_Log;
static __int64 s_LogStart;
static __int64 s_LogLast;
static unsigned int s_LogFrames;
static unsigned int s_LogSteps;
static unsigned int s_LogTicks;
static unsigned int s_TotalSteps;
static unsigned int s_TotalTicks;
static unsigned int s_TotalFrames;

static __int64 Now(void)
{
    LARGE_INTEGER c;

    QueryPerformanceCounter(&c);
    return c.QuadPart;
}

void timing_Init(void)
{
    char *log;

    if (s_Init)
        return;
    s_Init = 1;
    if (!QueryPerformanceFrequency(&s_Freq) || s_Freq.QuadPart < 1000)
        s_Freq.QuadPart = 0;            /* then GetTickCount (ms) */
    g_FrameLimit = cfg_GetInt("Timing", "FrameLimit", 0);
    if (g_FrameLimit < 0)
        g_FrameLimit = 0;
    if (g_FrameLimit > 0 && g_FrameLimit < 20)
        g_FrameLimit = 20;
    g_VSync = cfg_GetInt("Timing", "VSync", 0) != 0;
    s_MenuLimit = cfg_GetInt("Timing", "MenuLimit", 240);
    if (s_MenuLimit < 0)
        s_MenuLimit = 0;
    if (s_MenuLimit > 0 && s_MenuLimit < 20)
        s_MenuLimit = 20;
    log = getenv("DFSRC_TEST_DRAWS");
    if (log && atoi(log) > 1)
        g_TestDraws = atoi(log);
    log = getenv("DFSRC_TIMING_LOG");
    if (log && *log) {
        s_Log = fopen(log, "w");
        if (s_Log)
            fprintf(s_Log, "# limit %d vsync %d menulimit %d freq %ld draws %d\n", g_FrameLimit,
                    g_VSync, s_MenuLimit, (long)s_Freq.QuadPart, g_TestDraws);
    }
    timing_Reset();
    s_LogStart = s_LogLast = s_Last;
}

static __int64 Count(void)
{
    if (!s_Freq.QuadPart)
        return GetTickCount();
    return Now();
}

static __int64 Freq(void)
{
    return s_Freq.QuadPart ? s_Freq.QuadPart : 1000;
}

void timing_Reset(void)
{
    if (!s_Init)
        timing_Init();
    s_Last = Count();
    s_Rem = 0;
    s_Next = s_Last;
}

/* The time since the last call in 1/16 ms, without loss: the rest of the
 * division goes into the next call. */
unsigned int timing_Elapsed16(void)
{
    __int64 now = Count();
    __int64 d = (now - s_Last) * 16000 + s_Rem;
    __int64 q = d / Freq();

    s_Rem = d - q * Freq();
    s_Last = now;
    if (q > 0x7fffffff)
        q = 0x7fffffff;
    return (unsigned int)q;
}

int timing_VSync(void)
{
    if (!s_Init)
        timing_Init();
    return g_VSync;
}

/* Waits until the start of the next frame of the limit. Sleep(1) while
 * more than 2 ms stay (the timer of the game sets a period of 1 ms), then
 * a spin. After a long frame the cadence starts again from now. */
void timing_Limit(int menus)
{
    int limit = g_FrameLimit;
    __int64 period, now, left;

    if (!s_Init)
        timing_Init();
    if (menus && (!limit || (s_MenuLimit && limit > s_MenuLimit)))
        limit = s_MenuLimit;
    if (limit <= 0)
        return;
    period = Freq() / limit;
    now = Count();
    if (now - s_Next > period || s_Next - now > period)
        s_Next = now;                   /* late (or the clock jumped) */
    for (;;) {
        now = Count();
        left = s_Next - now;
        if (left <= 0)
            break;
        if (left * 1000 > 2 * Freq())
            Sleep(1);
        else
            Sleep(0);
    }
    s_Next += period;
}

/* One drawn frame: steps is the count of the 4 ms steps, ticks the count
 * of the calls of the frame function of the menu. */
void timing_Frame(int steps, int ticks)
{
    __int64 now;

    s_TotalFrames++;
    s_TotalSteps += steps;
    s_TotalTicks += ticks;
    if (!s_Log)
        return;
    s_LogFrames++;
    s_LogSteps += steps;
    s_LogTicks += ticks;
    now = Count();
    if ((now - s_LogLast) >= Freq()) {
        fprintf(s_Log, "t %.3f frames %u steps %u ticks %u total %u %u %u mouse %d %d raw %d %d\n",
                (double)(now - s_LogStart) / (double)Freq(), s_LogFrames, s_LogSteps,
                s_LogTicks, s_TotalFrames, s_TotalSteps, s_TotalTicks, g_MouseSum[0],
                g_MouseSum[1], g_MouseSum[2], g_MouseSum[3]);
        fflush(s_Log);
        s_LogLast = now;
        s_LogFrames = 0;
        s_LogSteps = 0;
        s_LogTicks = 0;
    }
}

#endif /* DFSRC_MODERN */
