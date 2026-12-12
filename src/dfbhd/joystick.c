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


void joy_SetBit(unsigned int i);
void joy_ClearBit(unsigned int i);
void joy_Select(JOYDEV *d);
JOYDEV *joy_Add(int type, char *name, char *product, GUID *inst, GUID *prod, UINT id);
void joy_FreeAll(void);
void joy_Done(void);

/* Not static: the game reads them (menu.h, pilot.h). Not communal: they
 * are in the .bss of this object, thus they have an initialiser. */
JOYCAPS2 g_JoyCaps = {0};               /* at 0xe93730, of the selected joystick */
JOYSTATE g_JoyState = {0};              /* at 0xe937d8 */
static JOYLIST s_Devices;               /* at 0xe93820 */
JOYDEV *g_JoySel = 0;                   /* at 0xe9382c, the selected joystick */
LPDIRECTINPUT8 g_DirectInput = 0;        /* at 0xe93830 */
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
    g_JoyState.axis[0] = 0;
    g_JoyState.axis[1] = 0;
    g_JoyState.axis[2] = 0;
    g_JoyState.axis[3] = 0;
    g_JoyState.axis[4] = 0;
    g_JoyState.axis[5] = 0;
    g_JoyState.axis[6] = 0;
    g_JoyState.axis[7] = 0;
    g_JoyState.bits[0] = 0;
    g_JoyState.bits[1] = 0;
    g_JoyState.bits[2] = 0;
    g_JoyState.bits[3] = 0;
    g_JoyState.bits[4] = 0;
    g_JoyState.bits[5] = 0;
    g_JoyState.bits[6] = 0;
    g_JoyState.bits[7] = 0;
    g_JoyState.bits[8] = 0;
    g_JoyState.bits[9] = 0;
}

/* 0x56a8e0: the mask first (retail's registers): the index written twice. */
__inline void joy_SetBit(unsigned int i)
{
    if (!(g_JoyState.bits[i >> 5] & (1 << (i & 31))))
        g_JoyState.bits[i >> 5] |= 1 << (i & 31);
}

/* 0x56a910 */
__inline void joy_ClearBit(unsigned int i)
{
    DWORD m = 1 << (i & 31);
    DWORD *p = &g_JoyState.bits[i >> 5];

    if (*p & m)
        *p &= ~m;
}

/* 0x56a940: selects a joystick (0 none) and copies its description. */
void joy_Select(JOYDEV *d)
{
    g_JoyCaps.has[0] = 0;
    g_JoyCaps.has[1] = 0;
    g_JoyCaps.has[2] = 0;
    g_JoyCaps.has[3] = 0;
    g_JoyCaps.has[4] = 0;
    g_JoyCaps.has[5] = 0;
    g_JoyCaps.has[6] = 0;
    g_JoyCaps.has[7] = 0;
    g_JoyCaps.name[0] = 0;
    g_JoyCaps.product[0] = 0;
    memset(&g_JoyCaps.guidInstance, 0, sizeof(GUID));
    memset(&g_JoyCaps.guidProduct, 0, sizeof(GUID));
    if (!d) {
        g_JoySel = 0;
        return;
    }
    g_JoySel = d;
    if (d->flags & 1)
        g_JoyCaps.has[0] = 1;
    if (d->flags & 2)
        g_JoyCaps.has[1] = 1;
    if (d->flags & 4)
        g_JoyCaps.has[2] = 1;
    if (d->flags & 8)
        g_JoyCaps.has[3] = 1;
    if (d->flags & 0x10)
        g_JoyCaps.has[4] = 1;
    if (d->flags & 0x20)
        g_JoyCaps.has[5] = 1;
    if (d->flags & 0x40)
        g_JoyCaps.has[6] = 1;
    if (d->flags & 0x80)
        g_JoyCaps.has[7] = 1;
    strcpy(g_JoyCaps.name, d->name);
    strcpy(g_JoyCaps.product, d->product);
    g_JoyCaps.guidInstance = d->guidInstance;
    g_JoyCaps.guidProduct = d->guidProduct;
}

/* Takes a device out of the list and frees it. */
static __inline void joy_Free(JOYDEV *d)
{
    if (d == g_JoySel)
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

/* 0x56aab0: adds a joystick to the list: a device of DirectInput (its
 * axes and POV hats by GetObjectInfo, force feedback) or a joystick of
 * joyGetDevCaps; the two names follow the structure.
 * The two information structures are a union (retail has one area of
 * the stack for the two). The local `size` keeps the constants 0x89 and
 * 1 apart, as in retail.
 * near: 449 of 452 instructions (1311 of 1321 bytes). In the four
 * sums with a strlen retail has `lea 1(%edx,%ecx)` (the strlen is the
 * index); ours has `lea 1(%ecx,%edx)`. Retail sets the flag 0x80 through
 * eax (mov, or, mov); ours has `orl` on the field. Tried for the sums:
 * the operands in the other sequence, parentheses, casts to int and to
 * unsigned, a local for strlen + 1, &d->name[n] (the base and the index
 * change with the allocation of the registers, not with the source).
 * Tried for the flag: a local for the flags. */
JOYDEV *joy_Add(int type, char *name, char *product, GUID *inst, GUID *prod, UINT id)
{
    JOYDEV *d;
    DIDEVCAPS caps;
    union {
        DIDEVICEOBJECTINSTANCE oi;
        JOYCAPS jc;
    } u;
    unsigned size;

    if (!name || !product)
        return 0;
    if (type == JOY_DINPUT) {
        if (!g_DirectInput || !inst || !prod)
            return 0;
        if (IDirectInput8_CreateDevice(g_DirectInput, inst, &g_JoyDevice, 0) < 0)
            return 0;
        if (IDirectInputDevice8_SetDataFormat(g_JoyDevice, &c_dfDIJoystick2) < 0) {
            IDirectInputDevice8_Release(g_JoyDevice);
            g_JoyDevice = 0;
            return 0;
        }
        if (IDirectInputDevice8_SetCooperativeLevel(g_JoyDevice, s_Wnd, DISCL_EXCLUSIVE | DISCL_FOREGROUND) < 0) {
            IDirectInputDevice8_Release(g_JoyDevice);
            g_JoyDevice = 0;
            return 0;
        }
        size = strlen(name) + sizeof(JOYDEV) + 1;
        d = malloc(size + strlen(product) + 1);
        if (!d) {
            IDirectInputDevice8_Release(g_JoyDevice);
#ifdef DFSRC_MODERN
            g_JoyDevice = 0;    /* as the other failure paths (RETAIL_BUGS.md) */
#endif
            return 0;
        }
        d->name = (char *)(d + 1);
        d->product = d->name + strlen(name) + 1;
        d->type = JOY_DINPUT;
        strcpy(d->name, name);
        strcpy(d->product, product);
        d->guidInstance = *inst;
        d->guidProduct = *prod;
        d->id = -1;
        d->flags = 0;
        d->dev = g_JoyDevice;
        d->rzOffset = 0;
        d->buttons[0] = 0;
        d->buttons[1] = 0;
        d->buttons[2] = 0;
        d->buttons[3] = 0;
        d->axis[0] = 0;
        d->axis[1] = 0;
        d->axis[3] = 0;
        d->axis[4] = 0;
        d->axis[2] = 0x3ff;
        d->axis[5] = 0;
        d->pov[0] = 0xffff;
        d->pov[1] = 0xffff;
        d->pov[2] = 0xffff;
        d->pov[3] = 0xffff;
        d->prev = s_Devices.tail;
        d->next = 0;
        if (d->prev)
            d->prev->next = d;
        else
            s_Devices.head = d;
        if (d->next)
            d->next->prev = d;
        else
            s_Devices.tail = d;
        s_Devices.count++;
        caps.dwSize = sizeof(caps);
        if (IDirectInputDevice8_GetCapabilities(g_JoyDevice, &caps) >= 0 && (caps.dwFlags & DIDC_ATTACHED))
            d->flags |= 1;
        if (d->flags & 1) {
            u.oi.dwSize = sizeof(u.oi);
            if (IDirectInputDevice8_GetObjectInfo(g_JoyDevice, &u.oi, DIJOFS_SLIDER(0), DIPH_BYOFFSET) >= 0)
                d->flags |= 2;
            u.oi.dwSize = sizeof(u.oi);
            if (IDirectInputDevice8_GetObjectInfo(g_JoyDevice, &u.oi, DIJOFS_RZ, DIPH_BYOFFSET) >= 0)
                d->flags |= 4;
            u.oi.dwSize = sizeof(u.oi);
            if (IDirectInputDevice8_GetObjectInfo(g_JoyDevice, &u.oi, DIJOFS_POV(0), DIPH_BYOFFSET) >= 0)
                d->flags |= 8;
            u.oi.dwSize = sizeof(u.oi);
            if (IDirectInputDevice8_GetObjectInfo(g_JoyDevice, &u.oi, DIJOFS_POV(1), DIPH_BYOFFSET) >= 0)
                d->flags |= 0x10;
            u.oi.dwSize = sizeof(u.oi);
            if (IDirectInputDevice8_GetObjectInfo(g_JoyDevice, &u.oi, DIJOFS_POV(2), DIPH_BYOFFSET) >= 0)
                d->flags |= 0x20;
            u.oi.dwSize = sizeof(u.oi);
            if (IDirectInputDevice8_GetObjectInfo(g_JoyDevice, &u.oi, DIJOFS_POV(3), DIPH_BYOFFSET) >= 0)
                d->flags |= 0x40;
            if (caps.dwFlags & DIDC_FORCEFEEDBACK)
                d->flags |= 0x80;
        }
        return d;
    }
    if (type == JOY_WINMM) {
        size = strlen(name) + sizeof(JOYDEV) + 1;
        d = malloc(size + strlen(product) + 1);
        if (!d)
            return 0;
        d->name = (char *)(d + 1);
        d->product = d->name + strlen(name) + 1;
        d->type = JOY_WINMM;
        strcpy(d->name, name);
        strcpy(d->product, product);
        memset(&d->guidInstance, 0, sizeof(GUID));
        memset(&d->guidProduct, 0, sizeof(GUID));
        d->guidInstance.Data1 = id;
        d->guidProduct.Data1 = id;
        d->id = id;
        d->flags = 0;
        d->dev = 0;
        d->rzOffset = 0;
        d->buttons[0] = 0;
        d->buttons[1] = 0;
        d->buttons[2] = 0;
        d->buttons[3] = 0;
        d->axis[0] = 0;
        d->axis[1] = 0;
        d->axis[3] = 0;
        d->axis[4] = 0;
        d->axis[2] = 0x3ff;
        d->axis[5] = 0;
        d->pov[0] = 0xffff;
        d->pov[1] = 0xffff;
        d->pov[2] = 0xffff;
        d->pov[3] = 0xffff;
        d->prev = s_Devices.tail;
        d->next = 0;
        if (d->prev)
            d->prev->next = d;
        else
            s_Devices.head = d;
        if (d->next)
            d->next->prev = d;
        else
            s_Devices.tail = d;
        s_Devices.count++;
        memset(&u.jc, 0, sizeof(u.jc));
        if (!joyGetDevCaps(id, &u.jc, sizeof(u.jc))) {
            d->flags |= 1;
            if (u.jc.wCaps & JOYCAPS_HASZ)
                d->flags |= 2;
            if (u.jc.wCaps & JOYCAPS_HASR)
                d->flags |= 4;
            if (u.jc.wCaps & JOYCAPS_HASPOV)
                d->flags |= 8;
        }
        if (d->flags & 1) {
            joy_Read(d);
            d->rzOffset = 0x8000 - d->axis[5];
        }
        return d;
    }
    return 0;
}

/* 0x56afe0: makes the list of the joysticks. */
void joy_Enumerate(void)
{
    char name[512];
    int i, n;
    JOYDEV *d;

    joy_FreeAll();
    if (g_DirectInput) {
        IDirectInput8_EnumDevices(g_DirectInput, DI8DEVCLASS_GAMECTRL, joy_EnumCallback, 0,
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

/* 0x56b180: reads the axes, the buttons and the POV hats of a joystick
 * (DirectInput or joyGetPosEx); its flag 1 says that it answers. */
void joy_Read(JOYDEV *d)
{
    JOYINFOEX ji;
    DIJOYSTATE2 js;
    int i;

    if (!d)
        return;
    d->pov[0] = 0xffff;
    d->pov[1] = 0xffff;
    d->pov[2] = 0xffff;
    d->pov[3] = 0xffff;
    d->buttons[0] = 0;
    d->buttons[1] = 0;
    d->buttons[2] = 0;
    d->buttons[3] = 0;
    d->axis[0] = 0;
    d->axis[1] = 0;
    d->axis[3] = 0;
    d->axis[4] = 0;
    d->axis[2] = 0x3ff;
    d->axis[5] = 0;
    if (d->type == JOY_DINPUT) {
        if (!(d->flags & 1) || !d->dev)
            return;
        i = IDirectInputDevice8_Acquire(d->dev);
        if (i != DI_OK && i != S_FALSE)
            return;
        if (IDirectInputDevice8_Poll(d->dev) < 0)
            return;
        memset(&js, 0, sizeof(js));
        js.rgdwPOV[0] = 0xffff;
        js.rgdwPOV[1] = 0xffff;
        js.rgdwPOV[2] = 0xffff;
        js.rgdwPOV[3] = 0xffff;
        js.lX = 0;
        js.lY = 0;
        js.lZ = 0;
        js.lRz = 0;
        js.lRx = 0;
        js.lRy = 0;
        js.rglSlider[0] = -1023;
        js.rglSlider[1] = 0;
        if (IDirectInputDevice8_GetDeviceState(d->dev, sizeof(js), &js) < 0)
            return;
        for (i = 0; i < 128; i++)
            d->buttons[i >> 5] |= (js.rgbButtons[i] >> 7) << (i & 31);
        if (d->flags & 8)
            d->pov[0] = js.rgdwPOV[0];
        if (d->flags & 0x10)
            d->pov[1] = js.rgdwPOV[1];
        if (d->flags & 0x20)
            d->pov[2] = js.rgdwPOV[2];
        if (d->flags & 0x40)
            d->pov[3] = js.rgdwPOV[3];
        d->axis[0] = js.lX;
        d->axis[1] = js.lY;
        d->axis[2] = js.rglSlider[0];
        d->axis[5] = js.lRz;
        d->axis[3] = js.lRx;
        d->axis[4] = js.lRy;
        d->axis[6] = js.lZ;
        d->axis[7] = js.rglSlider[1];
    } else if (d->type == JOY_WINMM) {
        memset(&ji, 0, sizeof(ji));
        ji.dwSize = sizeof(ji);
        ji.dwFlags = JOY_RETURNALL | JOY_RETURNCENTERED;
        ji.dwButtons = 0;
        ji.dwXpos = 0;
        ji.dwYpos = 0;
        ji.dwZpos = 0x3ff;
        ji.dwRpos = -d->rzOffset;
        ji.dwUpos = 0;
        ji.dwVpos = 0;
        ji.dwPOV = 0xffff;
        if (joyGetPosEx(d->id, &ji)) {
            d->flags &= ~1;
            return;
        }
        d->flags |= 1;
        if (ji.dwButtons & JOY_BUTTON1)
            d->buttons[0] |= 0x2;
        if (ji.dwButtons & JOY_BUTTON2)
            d->buttons[0] |= 0x4;
        if (ji.dwButtons & JOY_BUTTON3)
            d->buttons[0] |= 0x8;
        if (ji.dwButtons & JOY_BUTTON4)
            d->buttons[0] |= 0x10;
        if (ji.dwButtons & JOY_BUTTON5)
            d->buttons[0] |= 0x20;
        if (ji.dwButtons & JOY_BUTTON6)
            d->buttons[0] |= 0x40;
        if (ji.dwButtons & JOY_BUTTON7)
            d->buttons[0] |= 0x80;
        if (ji.dwButtons & JOY_BUTTON8)
            d->buttons[0] |= 0x100;
        if (ji.dwButtons & JOY_BUTTON9)
            d->buttons[0] |= 0x200;
        if (ji.dwButtons & JOY_BUTTON10)
            d->buttons[0] |= 0x400;
        if (ji.dwButtons & JOY_BUTTON11)
            d->buttons[0] |= 0x800;
        if (ji.dwButtons & JOY_BUTTON12)
            d->buttons[0] |= 0x1000;
        if (ji.dwButtons & JOY_BUTTON13)
            d->buttons[0] |= 0x2000;
        if (ji.dwButtons & JOY_BUTTON14)
            d->buttons[0] |= 0x4000;
        if (ji.dwButtons & JOY_BUTTON15)
            d->buttons[0] |= 0x8000;
        if (ji.dwButtons & JOY_BUTTON16)
            d->buttons[0] |= 0x10000;
        d->axis[0] = (short)ji.dwXpos;
        d->axis[1] = (short)ji.dwYpos;
        d->axis[3] = 0;
        d->axis[4] = 0;
        if (d->flags & 2)
            d->axis[2] = (short)ji.dwZpos;
        if (d->flags & 4)
            d->axis[5] = (short)d->rzOffset + (short)ji.dwRpos;
        if (d->flags & 8)
            d->pov[0] = ji.dwPOV & 0xffff;
    }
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
                           (LPVOID *)&g_DirectInput, 0) < 0)
        g_DirectInput = 0;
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
    if (g_DirectInput) {
        IDirectInput8_Release(g_DirectInput);
        g_DirectInput = 0;
    }
    s_Init = 0;
}

/* 0x56b5a0 */
void joy_SetDeadZone(int n)
{
    g_JoyDeadZone = n;
}

/* An axis of 0..0xffff as -1023..1023, with a dead zone of 0x800 around
 * the centre. */
static __inline int joy_Scale(int v)
{
    v -= 0x8000;
    if (v < 0) {
        v += 0x800;
        if (v > 0)
            v = 0;
        v = (v * 2182 + 0x8000) >> 16;
    }
    if (v > 0) {
        v -= 0x800;
        if (v < 0)
            v = 0;
        v = (v * 2182 + 0x8000) >> 16;
    }
    return v & 0xffff;
}

/* 0x56b5b0: reads the selected joystick and makes its axes and bits (the
 * buttons, then the POV hats); the bits 160..319 keep only the buttons
 * that are still down. */
void joy_Update(void)
{
    JOYDEV *d = g_JoySel;
    int i;

    if (!d) {
        joy_ClearState();
        return;
    }
    joy_Read(d);
    if (!(d->flags & 1)) {
        joy_ClearState();
        return;
    }
    for (i = 0; i < 128; i++) {
        if (d->buttons[i >> 5] & (1 << (i & 31)))
            joy_SetBit(i);
        else
            joy_ClearBit(i);
    }
    if (d->flags & 8)
        joy_SetPov(d->pov[0], 0x80);
    if (d->flags & 0x10)
        joy_SetPov(d->pov[1], 0x84);
    if (d->flags & 0x20)
        joy_SetPov(d->pov[2], 0x88);
    if (d->flags & 0x40)
        joy_SetPov(d->pov[3], 0x8c);
    g_JoyState.axis[0] = joy_Scale(d->axis[0]);
    g_JoyState.axis[1] = joy_Scale(d->axis[1]);
    g_JoyState.axis[2] = joy_Scale(d->axis[2]);
    g_JoyState.axis[3] = joy_Scale(d->axis[5]);
    g_JoyState.axis[4] = joy_Scale(d->axis[3]);
    g_JoyState.axis[5] = joy_Scale(d->axis[4]);
    g_JoyState.axis[6] = (short)d->axis[6];
    g_JoyState.axis[7] = (short)d->axis[7];
    g_JoyState.bits[5] &= g_JoyState.bits[0];
    g_JoyState.bits[6] &= g_JoyState.bits[1];
    g_JoyState.bits[7] &= g_JoyState.bits[2];
    g_JoyState.bits[8] &= g_JoyState.bits[3];
    g_JoyState.bits[9] &= g_JoyState.bits[4];
}
