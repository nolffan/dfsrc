/* mmsystem.h -- Linux: the timers and the joystick of winmm (implemented
 * in src/platform/linux/, docs/PORTING.md). */
#ifndef DFSRC_LINUX_MMSYSTEM_H
#define DFSRC_LINUX_MMSYSTEM_H
#include <windows.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef UINT MMRESULT;
typedef void (*LPTIMECALLBACK)(UINT id, UINT msg, DWORD_PTR user, DWORD_PTR dw1, DWORD_PTR dw2);
DWORD timeGetTime(void);
MMRESULT timeBeginPeriod(UINT ms);
MMRESULT timeEndPeriod(UINT ms);
MMRESULT timeGetDevCaps(TIMECAPS *tc, UINT size);
MMRESULT timeSetEvent(UINT delay, UINT res, LPTIMECALLBACK fn, DWORD_PTR user, UINT flags);
MMRESULT timeKillEvent(UINT id);

#define MAXPNAMELEN 32
#define MAX_JOYSTICKOEMVXDNAME 260
#define JOYERR_NOERROR 0
#define JOYSTICKID1 0
#define JOY_RETURNX 0x1
#define JOY_RETURNY 0x2
#define JOY_RETURNZ 0x4
#define JOY_RETURNR 0x8
#define JOY_RETURNU 0x10
#define JOY_RETURNV 0x20
#define JOY_RETURNPOV 0x40
#define JOY_RETURNBUTTONS 0x80
#define JOY_RETURNCENTERED 0x400
#define JOY_RETURNALL (JOY_RETURNX | JOY_RETURNY | JOY_RETURNZ | JOY_RETURNR | JOY_RETURNU | JOY_RETURNV | JOY_RETURNPOV | JOY_RETURNBUTTONS)
#define JOYCAPS_HASZ 0x1
#define JOYCAPS_HASR 0x2
#define JOYCAPS_HASU 0x4
#define JOYCAPS_HASV 0x8
#define JOYCAPS_HASPOV 0x10
#define JOY_POVCENTERED ((WORD)-1)
#define JOY_BUTTON1 0x1
#define JOY_BUTTON2 0x2
#define JOY_BUTTON3 0x4
#define JOY_BUTTON4 0x8
#define JOY_BUTTON5 0x10
#define JOY_BUTTON6 0x20
#define JOY_BUTTON7 0x40
#define JOY_BUTTON8 0x80
#define JOY_BUTTON9 0x100
#define JOY_BUTTON10 0x200
#define JOY_BUTTON11 0x400
#define JOY_BUTTON12 0x800
#define JOY_BUTTON13 0x1000
#define JOY_BUTTON14 0x2000
#define JOY_BUTTON15 0x4000
#define JOY_BUTTON16 0x8000
typedef struct joycaps_tag {
    WORD wMid, wPid;
    CHAR szPname[MAXPNAMELEN];
    UINT wXmin, wXmax, wYmin, wYmax, wZmin, wZmax;
    UINT wNumButtons, wPeriodMin, wPeriodMax;
    UINT wRmin, wRmax, wUmin, wUmax, wVmin, wVmax;
    UINT wCaps, wMaxAxes, wNumAxes, wMaxButtons;
    CHAR szRegKey[MAXPNAMELEN];
    CHAR szOEMVxD[MAX_JOYSTICKOEMVXDNAME];
} JOYCAPS, JOYCAPSA;
typedef struct joyinfoex_tag {
    DWORD dwSize, dwFlags, dwXpos, dwYpos, dwZpos, dwRpos, dwUpos, dwVpos;
    DWORD dwButtons, dwButtonNumber, dwPOV, dwReserved1, dwReserved2;
} JOYINFOEX;
UINT joyGetNumDevs(void);
MMRESULT joyGetDevCapsA(UINT_PTR id, JOYCAPS *caps, UINT size);
MMRESULT joyGetPosEx(UINT id, JOYINFOEX *ji);
#define joyGetDevCaps joyGetDevCapsA
#ifdef __cplusplus
}
#endif
#endif
