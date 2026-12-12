/* reverb.c -- the reverb file of the sound, and the force feedback of the
 * selected joystick (the effects of DirectInput: a constant force by a
 * direction, a periodic force, conditions; a list of the devices that
 * have them).
 * Reconstructed for dfsrc from dfbhd.exe (0x56bbd0..0x56c8e0); a C object
 * of NovaLogic's C library.
 */

#define DIRECTINPUT_VERSION 0x0800
#include <stdlib.h>
#include <math.h>
#include <dinput.h>
#include "nlib.h"

/* A device with force feedback (0x40 bytes). */
typedef struct FFDEV {
    struct FFDEV *next;
    struct FFDEV *prev;                 /* +0x04 */
    GUID guid;                          /* +0x08 */
    LPDIRECTINPUTDEVICE8 dev;           /* +0x18 */
    LPDIRECTINPUTEFFECT fx[5];          /* +0x1c */
    int caps[4];                        /* +0x30 */
} FFDEV;

extern LPDIRECTINPUTDEVICE8 g_JoyDevice;   /* joystick.c, at 0xf64ebc */

int g_FFOn = 1;

void *g_RevData;
int g_RevSize;

static LPDIRECTINPUT8 s_DI = 0;
static LPDIRECTINPUTDEVICE8 s_Dev = 0;
static LPDIRECTINPUTEFFECT s_Fx[5] = { 0 };
static int s_LastX = 0;
static int s_LastY = 0;
static int s_LastPeriodic = 0;
static int s_Have = 0;
static int s_Caps[4] = { 0 };
static int s_Paused = 0;
static int s_Unknown88 = 0;
static FFDEV *s_Head = 0;
static FFDEV *s_Tail = 0;
static int s_Count = 0;
static int s_Axes = 0;
static FFDEV *s_Cur = 0;

FFDEV *ff_Create(GUID *g);
void ff_Free(FFDEV *d);
void ff_Close(void);
void ff_Select(FFDEV *d);
void ff_SetForce(int x, int y);
void ff_SetSpring(int x, int y, unsigned int time, int shake);

/* 0x56bbd0: loads the reverb file. */
void *reverb_Load(char *name)
{
#ifdef DFSRC_MODERN
    /* retail tests the file with file_Exists, which does not look in the
     * PFF archives: the retail reverb.def (localres.pff) is never read
     * (docs/RETAIL_BUGS.md) */
    if (!file_ExistsEx(name))
        return 0;
#else
    if (!file_Exists(name))
        return 0;
#endif
    g_RevSize = file_RawLoaderEx(name, 0);
    if (g_RevSize == -1)
        return 0;
    g_RevData = fmem_AllocNamed(g_RevSize, 0x10, 0, "Reverb");
    if (!g_RevData)
        return 0;
    g_RevSize = file_RawLoaderEx(name, g_RevData);
    return g_RevData;
}

/* 0x56bc30: counts the axes that have force feedback (EnumObjects). */
BOOL CALLBACK ff_CountAxes(LPCDIDEVICEOBJECTINSTANCE o, LPVOID count)
{
    if (o->dwFlags & DIDOI_FFACTUATOR)
        (*(int *)count)++;
    return DIENUM_CONTINUE;
}

/* 0x56bc50: adds the device of the GUID to the list (on the joystick's
 * device of DirectInput) and makes its five effects: a constant force, a
 * spring (a constant force and a square wave with an envelope), a sine
 * wave, a shake (a square wave with an envelope). */
FFDEV *ff_Create(GUID *g)
{
    DIEFFECT e;
    DWORD axes[2] = { DIJOFS_X, DIJOFS_Y };
    LONG dir[2] = { 0, 0 };
    DICONSTANTFORCE cf = { 0 };
    DIPERIODIC per = { 10000, 0, 0, 50000 };
    DIENVELOPE env = { sizeof(DIENVELOPE), 0, 0, 0, 0 };
    DIPROPDWORD prop;
    FFDEV *d;

    if (!g)
        return 0;
    memset(&e, 0, sizeof(e));
    d = malloc(sizeof(FFDEV));
    if (!d)
        return 0;
    d->prev = s_Tail;
    d->next = 0;
    if (d->prev)
        d->prev->next = d;
    else
        s_Head = d;
    if (d->next)
        d->next->prev = d;
    else
        s_Tail = d;
    s_Count++;
    d->guid = *g;
    d->dev = 0;
    d->fx[0] = 0;
    d->fx[1] = 0;
    d->fx[2] = 0;
    d->fx[3] = 0;
    d->fx[4] = 0;
    d->caps[0] = 0;
    d->caps[1] = 0;
    d->caps[2] = 0;
    d->caps[3] = 0;
    d->dev = g_JoyDevice;
    prop.diph.dwSize = sizeof(DIPROPDWORD);
    prop.diph.dwHeaderSize = sizeof(DIPROPHEADER);
    prop.diph.dwObj = 0;
    prop.diph.dwHow = DIPH_DEVICE;
    prop.dwData = DIPROPAUTOCENTER_ON;
    IDirectInputDevice8_SetProperty(d->dev, DIPROP_AUTOCENTER, &prop.diph);
    IDirectInputDevice8_EnumObjects(d->dev, ff_CountAxes, &s_Axes, DIDFT_AXIS);

    e.dwSize = sizeof(e);
    e.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
    e.dwDuration = INFINITE;
    e.dwSamplePeriod = 0;
    e.dwGain = DI_FFNOMINALMAX;
    e.dwTriggerButton = DIEB_NOTRIGGER;
    e.dwTriggerRepeatInterval = 0;
    e.dwStartDelay = 0;
    e.cAxes = 2;
    e.rgdwAxes = axes;
    e.rglDirection = dir;
    e.lpEnvelope = 0;
    e.cbTypeSpecificParams = sizeof(cf);
    e.lpvTypeSpecificParams = &cf;
    d->caps[0] = IDirectInputDevice8_CreateEffect(d->dev, &GUID_ConstantForce, &e, &d->fx[0], 0) >= 0;

    e.dwSize = sizeof(e);
    e.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
    e.dwDuration = 1;
    e.dwSamplePeriod = 0;
    e.dwGain = DI_FFNOMINALMAX;
    e.dwTriggerButton = DIEB_NOTRIGGER;
    e.dwTriggerRepeatInterval = 0;
    e.dwStartDelay = 0;
    e.cAxes = 2;
    e.rgdwAxes = axes;
    e.rglDirection = dir;
    e.lpEnvelope = &env;
    e.cbTypeSpecificParams = sizeof(cf);
    e.lpvTypeSpecificParams = &cf;
    IDirectInputDevice8_CreateEffect(d->dev, &GUID_ConstantForce, &e, &d->fx[1], 0);

    e.dwSize = sizeof(e);
    e.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
    e.dwDuration = 1;
    e.dwSamplePeriod = 0;
    e.dwGain = DI_FFNOMINALMAX;
    e.dwTriggerButton = DIEB_NOTRIGGER;
    e.dwTriggerRepeatInterval = 0;
    e.dwStartDelay = 0;
    e.cAxes = 2;
    e.rgdwAxes = axes;
    e.rglDirection = dir;
    e.lpEnvelope = &env;
    e.cbTypeSpecificParams = sizeof(per);
    e.lpvTypeSpecificParams = &per;
    IDirectInputDevice8_CreateEffect(d->dev, &GUID_Square, &e, &d->fx[2], 0);
    if (d->fx[1] && d->fx[2])
        d->caps[1] = 1;
    else
        d->caps[1] = 0;

    e.dwSize = sizeof(e);
    e.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
    e.dwDuration = 1;
    e.dwSamplePeriod = 0;
    e.dwGain = DI_FFNOMINALMAX;
    e.dwTriggerButton = DIEB_NOTRIGGER;
    e.dwTriggerRepeatInterval = 0;
    e.dwStartDelay = 0;
    e.cAxes = 2;
    e.rgdwAxes = axes;
    e.rglDirection = dir;
    e.lpEnvelope = 0;
    e.cbTypeSpecificParams = sizeof(per);
    e.lpvTypeSpecificParams = &per;
    d->caps[2] = IDirectInputDevice8_CreateEffect(d->dev, &GUID_Sine, &e, &d->fx[3], 0) >= 0;

    e.dwSize = sizeof(e);
    e.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
    e.dwDuration = 1;
    e.dwSamplePeriod = 0;
    e.dwGain = DI_FFNOMINALMAX;
    e.dwTriggerButton = DIEB_NOTRIGGER;
    e.dwTriggerRepeatInterval = 0;
    e.dwStartDelay = 0;
    e.cAxes = 2;
    e.rgdwAxes = axes;
    e.rglDirection = dir;
    e.lpEnvelope = &env;
    e.cbTypeSpecificParams = sizeof(per);
    e.lpvTypeSpecificParams = &per;
    d->caps[3] = IDirectInputDevice8_CreateEffect(d->dev, &GUID_Square, &e, &d->fx[4], 0) >= 0;
    return d;
}

/* 0x56c050 */
void ff_Free(FFDEV *d)
{
    if (d) {
        if (s_Cur == d)
            ff_Select(0);
        if (d->prev)
            d->prev->next = d->next;
        else
            s_Head = d->next;
        if (d->next)
            d->next->prev = d->prev;
        else
            s_Tail = d->prev;
        s_Count--;
        if (d->fx[0]) {
            IDirectInputEffect_Release(d->fx[0]);
            d->fx[0] = 0;
        }
        if (d->fx[1]) {
            IDirectInputEffect_Release(d->fx[1]);
            d->fx[1] = 0;
        }
        if (d->fx[2]) {
            IDirectInputEffect_Release(d->fx[2]);
            d->fx[2] = 0;
        }
        if (d->fx[3]) {
            IDirectInputEffect_Release(d->fx[3]);
            d->fx[3] = 0;
        }
        if (d->fx[4]) {
            IDirectInputEffect_Release(d->fx[4]);
            d->fx[4] = 0;
        }
        d->dev = 0;
        free(d);
    }
}

static __inline FFDEV *ff_Find(GUID *g)
{
    FFDEV *d = 0;
    char *a, *b;
    int n;

    if (g) {
        d = s_Head;
        while (d) {
            a = (char *)&d->guid;
            n = 16;
            if (a) {
                b = (char *)g;
                while (*a == *b) {
                    if (n <= 0)
                        break;
                    a++;
                    b++;
                    n--;
                }
                if (!n)
                    break;
            }
            d = d->next;
            if (!d)
                break;
        }
    }
    return d;
}

/* 0x56c110: the force feedback of the selected joystick; -1 if it has
 * none.
 * near (180 of 182 bytes): only the compare loop of the inline ff_Find:
 * retail increments a second pointer b (inc %esi), ours keeps b - a
 * (sub %eax,%esi; mov 1(%esi,%eax),%bl). Tried: b set before the test of
 * a or of the first bytes, the order of the increments, a for loop with
 * the increments in its step, unsigned char, a dead use of b after the
 * loop, a separate inline compare function, b + 1 on an unsigned, a
 * dead use of b in the loop.
 * Tried in wave 5, each with our code again (182 bytes): for (;;) with
 * two breaks, a do-while in an if, `*a == *b && n > 0` as the condition,
 * b incremented as an integer, a[0] == b[0] with a = &a[1]. With the
 * parameter g as the second pointer (no b), the function has 174 bytes.
 * Not tried: the compare as a function of another object that the
 * compiler cannot change (a different count of pointers in the loop). */
int ff_Open(void)
{
    FFDEV *d;

    ff_Close();
    if (g_DirectInput && g_JoySel && (g_JoySel->flags & 0x80)) {
        s_DI = g_DirectInput;
        if (ff_Create(&g_JoySel->guidInstance)) {
            d = ff_Find(&g_JoySel->guidInstance);
            if (!d)
                ff_Select(0);
            else {
                ff_Select(d);
                return 0;
            }
        }
        ff_Select(0);
    }
    return -1;
}

/* 0x56c1d0 */
void ff_Close(void)
{
    if (s_Cur)
        ff_Free(s_Cur);
    s_DI = 0;
    s_Have = 0;
    s_Caps[0] = 0;
    s_Caps[1] = 0;
    s_Caps[2] = 0;
    s_Caps[3] = 0;
}

/* 0x56c210 */
void ff_Select(FFDEV *d)
{
    if (!d) {
        s_Have = 0;
        s_Caps[0] = 0;
        s_Caps[1] = 0;
        s_Caps[2] = 0;
        s_Caps[3] = 0;
        s_Paused = 0;
        s_Unknown88 = 0;
        s_Dev = 0;
        s_Fx[0] = 0;
        s_Fx[1] = 0;
        s_Fx[2] = 0;
        s_Fx[3] = 0;
        s_Fx[4] = 0;
        return;
    }
    s_Cur = d;
    s_Have = 1;
    s_Caps[0] = d->caps[0];
    s_Caps[1] = d->caps[1];
    s_Caps[2] = d->caps[2];
    s_Caps[3] = d->caps[3];
    s_Dev = d->dev;
    s_Fx[0] = d->fx[0];
    s_Fx[1] = d->fx[1];
    s_Fx[2] = d->fx[2];
    s_Fx[3] = d->fx[3];
    s_Fx[4] = d->fx[4];
}

/* 0x56c2e0: a constant force by the direction x, y (-10000..10000). */
void ff_SetForce(int x, int y)
{
    LONG dir[2];
    DIEFFECT e;
    DICONSTANTFORCE cf;
    int mag;

    if (!g_FFOn || !s_Fx[0])
        return;
    if (x < -10000)
        x = -10000;
    else if (x > 10000)
        x = 10000;
    if (y < -10000)
        y = -10000;
    else if (y > 10000)
        y = 10000;
    if (x == s_LastX && y == s_LastY)
        return;
    memset(&e, 0, sizeof(e));
    mag = 0;
    dir[0] = x;
    dir[1] = y;
    if (x || y) {
        mag = (int)sqrt((double)y * y + (double)x * x);
        if (mag < 0)
            mag = 0;
        else if (mag > 10000)
            mag = 10000;
    }
    cf.lMagnitude = mag;
    e.dwSize = sizeof(e);
    e.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
    e.dwDuration = INFINITE;
    e.cAxes = 2;
    e.rglDirection = dir;
    e.lpEnvelope = 0;
    e.cbTypeSpecificParams = sizeof(cf);
    e.lpvTypeSpecificParams = &cf;
    IDirectInputDevice8_Acquire(s_Dev);
    IDirectInputEffect_SetParameters(s_Fx[0], &e, DIEP_START | DIEP_TYPESPECIFICPARAMS | DIEP_DIRECTION | DIEP_DURATION);
    s_LastX = x;
    s_LastY = y;
}

/* 0x56c430 */
void ff_StopForce(void)
{
    ff_SetForce(0, 0);
}

/* 0x56c440: a spring by the direction x, y (its magnitude 0..10000) for
 * the time (INFINITE: for ever), and with shake a periodic force of half
 * the magnitude that fades in that time. */
void ff_SetSpring(int x, int y, unsigned int time, int shake)
{
    LONG dir[2];
    DIPERIODIC p;
    DIENVELOPE env;
    DIEFFECT e;
    DICONSTANTFORCE cf;
    int mag, half;
    unsigned int dur;

    if (!g_FFOn || !s_Fx[1] || !s_Fx[2])
        return;
    memset(&env, 0, sizeof(env));
    memset(&p, 0, sizeof(p));
    memset(&e, 0, sizeof(e));
    dir[0] = x;
    dir[1] = y;
    if (!x && !y) {
        mag = 0;
        half = 0;
    } else {
        mag = (int)sqrt((double)y * y + (double)x * x);
        if (mag < 0)
            mag = 0;
        else if (mag > 10000)
            mag = 10000;
        half = mag >> 1;
    }
    dur = time == INFINITE ? INFINITE : time / 2;
    cf.lMagnitude = mag;
    e.dwSize = sizeof(e);
    e.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
    e.dwDuration = INFINITE;
    if (time != INFINITE)
        e.dwDuration = dur;
    e.cAxes = 2;
    e.rglDirection = dir;
    e.lpEnvelope = 0;
    e.cbTypeSpecificParams = sizeof(cf);
    e.lpvTypeSpecificParams = &cf;
    IDirectInputDevice8_Acquire(s_Dev);
    IDirectInputEffect_SetParameters(s_Fx[1], &e, DIEP_START | DIEP_TYPESPECIFICPARAMS | DIEP_DIRECTION | DIEP_DURATION);
    if (shake) {
        p.dwMagnitude = half;
        p.lOffset = 0;
        p.dwPhase = 0;
        p.dwPeriod = 50000;
        env.dwSize = sizeof(env);
        env.dwAttackLevel = half;
        env.dwAttackTime = 0;
        env.dwFadeLevel = 0;
        env.dwFadeTime = time == INFINITE ? 0 : time;
        e.dwSize = sizeof(e);
        e.dwFlags = DIEFF_OBJECTIDS | DIEFF_OBJECTOFFSETS;
        e.dwDuration = time == INFINITE ? INFINITE : time;
        e.cAxes = 0;
        e.rglDirection = 0;
        e.lpEnvelope = &env;
        e.cbTypeSpecificParams = sizeof(p);
        e.lpvTypeSpecificParams = &p;
        IDirectInputEffect_SetParameters(s_Fx[2], &e, DIEP_START | DIEP_TYPESPECIFICPARAMS | DIEP_ENVELOPE | DIEP_DURATION);
    }
}

/* 0x56c610 */
void ff_StopSpring(void)
{
    ff_SetSpring(0, 0, 0, 1);
}

/* 0x56c630: a periodic force of the magnitude v (0..10000). */
void ff_SetPeriodic(int v)
{
    DIPERIODIC p;
    DIEFFECT e;

    if (!g_FFOn || !s_Fx[3])
        return;
    if (v < 0)
        v = 0;
    else if (v > 10000)
        v = 10000;
    if (v != s_LastPeriodic) {
        memset(&p, 0, sizeof(p));
        memset(&e, 0, sizeof(e));
        p.dwMagnitude = v;
        p.lOffset = 0;
        p.dwPhase = 0;
        p.dwPeriod = 50000;
        e.dwSize = sizeof(e);
        e.dwFlags = DIEFF_OBJECTIDS | DIEFF_OBJECTOFFSETS;
        e.dwDuration = INFINITE;
        e.cAxes = 0;
        e.rglDirection = 0;
        e.lpEnvelope = 0;
        e.cbTypeSpecificParams = sizeof(p);
        e.lpvTypeSpecificParams = &p;
        e.dwStartDelay = 0;
        IDirectInputDevice8_Acquire(s_Dev);
        IDirectInputEffect_SetParameters(s_Fx[3], &e, DIEP_START | DIEP_TYPESPECIFICPARAMS | DIEP_DURATION);
        s_LastPeriodic = v;
    }
}

/* 0x56c710 */
void ff_StopPeriodic(void)
{
    ff_SetPeriodic(0);
}

/* 0x56c720: a shake of the magnitude v (0..10000) that fades in time
 * (-1: for ever). */
void ff_SetShake(int v, unsigned int time)
{
    DIPERIODIC p;
    DIENVELOPE env;
    DIEFFECT e;

    if (!g_FFOn)
        return;
    if (v < 0)
        v = 0;
    else if (v > 10000)
        v = 10000;
    if (s_Fx[4]) {
        memset(&env, 0, sizeof(env));
        memset(&p, 0, sizeof(p));
        memset(&e, 0, sizeof(e));
        p.dwMagnitude = v;
        p.lOffset = 0;
        p.dwPhase = 0;
        p.dwPeriod = 50000;
        env.dwSize = sizeof(env);
        env.dwAttackLevel = v;
        env.dwAttackTime = 0;
        env.dwFadeLevel = 0;
        env.dwFadeTime = time == INFINITE ? 0 : time;
        e.dwSize = sizeof(e);
        e.dwFlags = DIEFF_OBJECTIDS | DIEFF_OBJECTOFFSETS;
        e.dwDuration = time == INFINITE ? INFINITE : time;
        e.cAxes = 0;
        e.rglDirection = 0;
        e.lpEnvelope = &env;
        e.cbTypeSpecificParams = sizeof(p);
        e.lpvTypeSpecificParams = &p;
        IDirectInputEffect_SetParameters(s_Fx[4], &e, DIEP_START | DIEP_TYPESPECIFICPARAMS | DIEP_ENVELOPE | DIEP_DURATION);
    }
}

/* 0x56c830 */
void ff_StopShake(void)
{
    ff_SetShake(0, -1);
}

/* 0x56c840: stops all the effects. */
void ff_StopAll(void)
{
    ff_StopForce();
    ff_StopSpring();
    ff_StopPeriodic();
    ff_StopShake();
}

/* 0x56c860: pauses the effects (on) or starts them again. */
void ff_Pause(int on)
{
    if (s_DI) {
        s_Paused = on;
        if (!on && !s_Unknown88 && g_FFOn) {
            if (s_Dev)
                IDirectInputDevice8_Acquire(s_Dev);
            if (s_Fx[0])
                IDirectInputEffect_Start(s_Fx[0], 1, DIES_NODOWNLOAD);
            if (s_Fx[3])
                IDirectInputEffect_Start(s_Fx[3], 1, DIES_NODOWNLOAD);
        } else if (s_Dev)
            IDirectInputDevice8_Unacquire(s_Dev);
    }
}
