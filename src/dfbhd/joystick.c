/* joystick.c -- the joysticks: the devices of DirectInput (or of the
 * multimedia joystick functions when DirectInput is not there), a list of
 * them, the selected joystick, its axes and its buttons as bits (the
 * buttons 0..127, then the four directions of each POV hat).
 * Reconstructed for dfsrc from dfbhd.exe (0x56a540..0x56b940); a C object
 * of NovaLogic's C library.
 */

#define DIRECTINPUT_VERSION 0x0800
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <dinput.h>
#include "nlib.h"

/* A joystick of the list (0x88 bytes, then its two names). */
typedef struct JOYDEV {
    struct JOYDEV *next;                /* +0x00 */
    struct JOYDEV *prev;                /* +0x04 */
    int type;                           /* +0x08, JOY_DINPUT or JOY_WINMM */
    char *name;                         /* +0x0c */
    char *product;                      /* +0x10 */
    GUID guidInstance;                  /* +0x14 */
    GUID guidProduct;                   /* +0x24 */
    UINT id;                            /* +0x34, of joyGetPosEx */
    BYTE flags;                         /* +0x38: 1 attached, then its axes */
    BYTE unknown39[3];
    int unknown3c[8];
    DWORD pov[4];                       /* +0x5c */
    DWORD buttons[4];                   /* +0x6c */
    int unknown7c;
    LPDIRECTINPUTDEVICE8 dev;           /* +0x80 */
    int unknown84;
} JOYDEV;
#define JOY_DINPUT 1
#define JOY_WINMM 2
typedef struct JOYLIST {
    JOYDEV *head;
    JOYDEV *tail;
    int count;
} JOYLIST;
/* The description of the selected joystick (0xa8 bytes). */
typedef struct JOYCAPS2 {
    BYTE has[8];                        /* the bits of its flags */
    char name[64];                      /* +0x08 */
    char product[64];                   /* +0x48 */
    GUID guidInstance;                  /* +0x88 */
    GUID guidProduct;                   /* +0x98 */
} JOYCAPS2;
/* The axes and the bits of the buttons and of the POV hats. */
typedef struct JOYSTATE {
    int axis[8];
    DWORD bits[10];
} JOYSTATE;

void joy_SetBit(unsigned int i);
void joy_ClearBit(unsigned int i);
void joy_Select(JOYDEV *d);
JOYDEV *joy_Add(int type, char *name, char *product, GUID *inst, GUID *prod, UINT id);
void joy_FreeAll(void);
void joy_Done(void);

static JOYCAPS2 s_Caps;                 /* at 0xe93730, of the selected joystick */
static JOYSTATE s_Data;                 /* at 0xe937d8 */
static JOYLIST s_Devices;               /* at 0xe93820 */
static JOYDEV *s_Joy;                   /* at 0xe9382c, the selected joystick */
static LPDIRECTINPUT8 s_DirectInput;     /* at 0xe93830 */
static int s_Init;                      /* at 0xe93834 */
static HINSTANCE s_Inst;                /* at 0xe93838 */
static HWND s_Wnd;                      /* at 0xe9383c */

int g_JoyDeadZone = 3;                  /* at 0x65647c */
LPDIRECTINPUTDEVICE8 g_JoyDevice;        /* at 0xf64ebc */

/* 0x56a540: adds a device that DirectInput found. */
BOOL CALLBACK joy_EnumCallback(LPCDIDEVICEINSTANCE inst, LPVOID ref)
{
    joy_Add(JOY_DINPUT, (char *)inst->tszInstanceName, (char *)inst->tszProductName,
            (GUID *)&inst->guidInstance, (GUID *)&inst->guidProduct, -1);
    return DIENUM_CONTINUE;
}

/* near: retail inlines the bit functions only in the first branches (the
 * inline budget) and sets the "up" bit before the tests. */
/* 0x56a570: the four direction bits of a POV hat (its angle in hundredths
 * of a degree; 0xffff in the low word is the centre) from the bit base. */
void joy_SetPov(DWORD pov, int base)
{
    int up = base;
    int down = base + 1;
    int left = base + 2;
    int right = base + 3;

    if ((pov & 0xffff) != 0xffff) {
    if ((int)pov <= 2200) {
            joy_SetBit(up); joy_ClearBit(down); joy_ClearBit(left); joy_ClearBit(right);
        } else if ((int)pov <= 6800) {
            joy_SetBit(up); joy_ClearBit(down); joy_ClearBit(left); joy_SetBit(right);
        } else if ((int)pov <= 11200) {
            joy_ClearBit(up); joy_ClearBit(down); joy_ClearBit(left); joy_SetBit(right);
        } else if ((int)pov <= 15000) {
            joy_ClearBit(up); joy_SetBit(down); joy_ClearBit(left); joy_SetBit(right);
        } else if ((int)pov <= 20200) {
            joy_ClearBit(up); joy_SetBit(down); joy_ClearBit(left); joy_ClearBit(right);
        } else if ((int)pov <= 24800) {
            joy_ClearBit(up); joy_SetBit(down); joy_SetBit(left); joy_ClearBit(right);
        } else if ((int)pov <= 29200) {
            joy_ClearBit(up); joy_ClearBit(down); joy_SetBit(left); joy_ClearBit(right);
        } else if ((int)pov <= 33800) {
            joy_SetBit(up); joy_ClearBit(down); joy_SetBit(left); joy_ClearBit(right);
        } else {
            joy_SetBit(up); joy_ClearBit(down); joy_ClearBit(left); joy_ClearBit(right);
        }
    } else {
        joy_ClearBit(up);
        joy_ClearBit(up);
        joy_ClearBit(right);
        joy_ClearBit(down);
        joy_ClearBit(left);
    }
}

/* 0x56a880: clears the axes and the bits. */
void joy_ClearState(void)
{
    s_Data.axis[0] = 0;
    s_Data.axis[1] = 0;
    s_Data.axis[2] = 0;
    s_Data.axis[3] = 0;
    s_Data.axis[4] = 0;
    s_Data.axis[5] = 0;
    s_Data.axis[6] = 0;
    s_Data.axis[7] = 0;
    s_Data.bits[0] = 0;
    s_Data.bits[1] = 0;
    s_Data.bits[2] = 0;
    s_Data.bits[3] = 0;
    s_Data.bits[4] = 0;
    s_Data.bits[5] = 0;
    s_Data.bits[6] = 0;
    s_Data.bits[7] = 0;
    s_Data.bits[8] = 0;
    s_Data.bits[9] = 0;
}

/* near: registers (i in ecx). */
/* 0x56a8e0 */
__inline void joy_SetBit(unsigned int i)
{
    DWORD *p = &s_Data.bits[i >> 5];
    DWORD m = 1 << (i & 31);

    if (!(*p & m))
        *p |= m;
}

/* 0x56a910 */
__inline void joy_ClearBit(unsigned int i)
{
    DWORD m = 1 << (i & 31);
    DWORD *p = &s_Data.bits[i >> 5];

    if (*p & m)
        *p &= ~m;
}

/* 0x56a940: selects a joystick (0 none) and copies its description. */
void joy_Select(JOYDEV *d)
{
    memset(&s_Caps.guidProduct, 0, sizeof(GUID));
    memset(&s_Caps.guidInstance, 0, sizeof(GUID));
    s_Caps.has[0] = 0;
    s_Caps.has[1] = 0;
    s_Caps.has[2] = 0;
    s_Caps.has[3] = 0;
    s_Caps.has[4] = 0;
    s_Caps.has[5] = 0;
    s_Caps.has[6] = 0;
    s_Caps.has[7] = 0;
    s_Caps.name[0] = 0;
    s_Caps.product[0] = 0;
    if (!d) {
        s_Joy = 0;
        return;
    }
    s_Joy = d;
    if (d->flags & 1)
        s_Caps.has[0] = 1;
    if (d->flags & 2)
        s_Caps.has[1] = 1;
    if (d->flags & 4)
        s_Caps.has[2] = 1;
    if (d->flags & 8)
        s_Caps.has[3] = 1;
    if (d->flags & 0x10)
        s_Caps.has[4] = 1;
    if (d->flags & 0x20)
        s_Caps.has[5] = 1;
    if (d->flags & 0x40)
        s_Caps.has[6] = 1;
    if (d->flags & 0x80)
        s_Caps.has[7] = 1;
    strcpy(s_Caps.name, d->name);
    strcpy(s_Caps.product, d->product);
    s_Caps.guidInstance = d->guidInstance;
    s_Caps.guidProduct = d->guidProduct;
}

/* Takes a device out of the list and frees it. */
static __inline void joy_Free(JOYDEV *d)
{
    if (d == s_Joy)
        joy_Select(0);
    if (d->prev)
        d->prev->next = d->next;
    else
        s_Devices.head = d->next;
    if (d->next)
        d->next->prev = d->prev;
    else
        s_Devices.tail = d->prev;
    s_Devices.count--;
    IDirectInputDevice_Unacquire(d->dev);
    if (d->dev) {
        IDirectInputDevice_Release(d->dev);
        d->dev = 0;
    }
    free(d);
}

/* 0x56afe0: makes the list of the joysticks. */
void joy_Enumerate(void)
{
    char name[512];
    int i, n;
    JOYDEV *d;

    joy_FreeAll();
    if (s_DirectInput) {
        IDirectInput8_EnumDevices(s_DirectInput, DI8DEVCLASS_GAMECTRL, joy_EnumCallback, 0,
                                 DIEDFL_ATTACHEDONLY);
        return;
    }
    n = joyGetNumDevs();
    if (!n)
        return;
    for (i = 0; i < n; i++) {
        sprintf(name, "#%ld", i + 1);
        d = joy_Add(JOY_WINMM, name, name, 0, 0, i);
        if (!d)
            return;
        if (!(d->flags & 1))
            joy_Free(d);
    }
}

/* 0x56b0f0: frees the list of the joysticks. */
void joy_FreeAll(void)
{
    JOYDEV *d;

    while ((d = s_Devices.head) != 0)
        joy_Free(d);
}

/* 0x56b4a0: the first joystick that works, else the last one. */
JOYDEV *joy_Best(void)
{
    JOYDEV *d, *best;

    best = 0;
    for (d = s_Devices.head; d; d = d->next)
        if ((d->flags & 1) && (!best || !(best->flags & 1)))
            best = d;
    return best;
}

/* 0x56b4d0: starts DirectInput and selects a joystick. */
int joy_Init(HINSTANCE hInst, HWND hWnd)
{
    if (s_Init)
        joy_Done();
    s_Inst = hInst;
    s_Wnd = hWnd;
    joy_Select(0);
    joy_ClearState();
    if (DirectInput8Create(hInst, DIRECTINPUT_VERSION, &IID_IDirectInput8,
                           (LPVOID *)&s_DirectInput, 0) < 0)
        s_DirectInput = 0;
    joy_Enumerate();
    joy_Select(joy_Best());
    g_JoyDeadZone = 3;
    s_Init = 1;
    return 0;
}

/* 0x56b560: frees the joysticks and DirectInput. */
void joy_Done(void)
{
    if (!s_Init)
        return;
    joy_FreeAll();
    if (s_DirectInput) {
        IDirectInput8_Release(s_DirectInput);
        s_DirectInput = 0;
    }
    s_Init = 0;
}

/* 0x56b5a0 */
void joy_SetDeadZone(int n)
{
    g_JoyDeadZone = n;
}
