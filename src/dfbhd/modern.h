/* modern.h -- the modern build only (DFSRC_MODERN): the settings file
 * modern.ini, the frame clock and the frame limit (timing.c), the raw
 * mouse (rawmouse.c) and the XInput controller (xinput.c).
 * docs/MODERN.md, "Timing and input", tells the design.
 */
#ifndef DFSRC_MODERN_H
#define DFSRC_MODERN_H

#ifdef DFSRC_MODERN

#ifdef __cplusplus
extern "C" {
#endif

/* modcfg.c: modern.ini beside the exe. A key that is not in the file is
 * written with its default, thus the file shows all the settings. */
int cfg_GetInt(const char *section, const char *key, int def);
void cfg_SetInt(const char *section, const char *key, int value);
void cfg_GetString(const char *section, const char *key, const char *def,
                   char *out, int size);
const char *cfg_Path(void);
void cfg_ReadGame(void);                /* [Game], [Network]: the settings below */
extern int g_PoolMB;                    /* the memory of a mission (MB); retail 96 */
extern int g_SendTicks;                 /* ticks between the updates of the server; 0: retail */
extern int g_HoleSkip;                  /* skip a lost ordered packet that does not come again */
extern int g_ClientNpcFix;              /* a client does not move the NPCs itself */

/* timing.c */
void timing_Init(void);
void timing_Reset(void);                /* the time to now is not counted */
unsigned int timing_Elapsed16(void);    /* 1/16 ms since the last call */
void timing_Limit(int menus);           /* waits for the next frame */
int timing_VSync(void);
void timing_Frame(int steps, int ticks); /* statistics: one drawn frame */
extern int g_FrameLimit;                /* 0: no limit */
extern int g_DrawTicks;                 /* frames of the game since the last draw */
extern int g_TestDraws;                 /* DFSRC_TEST_DRAWS: draws in each frame (a test) */
extern int g_VSync;

/* rawmouse.c */
void rawmouse_Init(void *hwnd);
int rawmouse_Message(void *hwnd, unsigned int msg, unsigned int wParam, long lParam);
int rawmouse_Read(int *dx, int *dy);    /* 1: dx, dy are the raw movement */
void rawmouse_Flush(void);
extern int g_MouseSum[4];               /* the sums of the cursor dx, dy and of the raw dx, dy */

/* xinput.c */
void pad_Init(void);
void pad_Poll(int ingame, int steps);   /* once per frame, before the commands */
void pad_Look(int *dx, int *dy, int ticks, int speed); /* the right stick as mouse movement */
extern int g_PadLookTicks;              /* frames of the game with the right stick pushed */

#ifdef __cplusplus
}
#endif

#endif /* DFSRC_MODERN */
#endif /* DFSRC_MODERN_H */
