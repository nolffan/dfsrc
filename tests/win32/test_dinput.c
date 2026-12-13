/* tests/win32/test_dinput.c -- checks of DirectInput 8 on SDL2
 * (src/platform/linux/dinput.cpp), from C as the game's joystick.c calls
 * it (through lpVtbl, the object first), on SDL's virtual joysticks: a
 * game pad, whose state is set as a player's hands would. */
#include <windows.h>
#include <dinput.h>
#include <SDL.h>

#include <stdio.h>
#include <string.h>

static int g_Fail, g_Count;
#define CHECK(x) do { g_Count++; if (!(x)) { g_Fail++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

static GUID g_Found;
static int g_NFound;
static char g_Name[MAX_PATH];

static BOOL CALLBACK enum_cb(LPCDIDEVICEINSTANCE di, LPVOID ref)
{
    (void)ref;
    g_Found = di->guidInstance;
    snprintf(g_Name, sizeof(g_Name), "%s", di->tszProductName);
    g_NFound++;
    return DIENUM_CONTINUE;
}

static int g_Axes;
static BOOL CALLBACK count_axes(LPCDIDEVICEOBJECTINSTANCE oi, LPVOID ref)
{
    (void)oi; (void)ref;
    g_Axes++;
    return DIENUM_CONTINUE;
}

int main(void)
{
    LPDIRECTINPUT8 di = NULL;
    LPDIRECTINPUTDEVICE8 dev = NULL;
    DIDEVCAPS caps;
    DIDEVICEOBJECTINSTANCE oi;
    DIJOYSTATE2 js;
    int idx;
    SDL_Joystick *vj;

    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    CHECK(DirectInput8Create(NULL, DIRECTINPUT_VERSION, &IID_IDirectInput8, (void **)&di, NULL) == DI_OK && di);
    if (!di)
        return 1;
    /* no joystick yet */
    g_NFound = 0;
    CHECK(IDirectInput8_EnumDevices(di, DI8DEVCLASS_GAMECTRL, enum_cb, NULL, DIEDFL_ATTACHEDONLY) == DI_OK);
    CHECK(g_NFound == 0);
    /* a virtual game pad: 6 axes, 15 buttons, a hat */
    idx = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 1);
    CHECK(idx >= 0);
    vj = SDL_JoystickOpen(idx);
    CHECK(vj != NULL);
    g_NFound = 0;
    IDirectInput8_EnumDevices(di, DI8DEVCLASS_GAMECTRL, enum_cb, NULL, DIEDFL_ATTACHEDONLY);
    CHECK(g_NFound == 1);
    CHECK(IDirectInput8_CreateDevice(di, &g_Found, &dev, NULL) == DI_OK && dev);
    if (!dev)
        return 1;
    CHECK(IDirectInputDevice8_SetDataFormat(dev, &c_dfDIJoystick2) == DI_OK);
    CHECK(IDirectInputDevice8_SetCooperativeLevel(dev, NULL, DISCL_EXCLUSIVE | DISCL_FOREGROUND) == DI_OK);
    caps.dwSize = sizeof(caps);
    CHECK(IDirectInputDevice8_GetCapabilities(dev, &caps) == DI_OK && (caps.dwFlags & DIDC_ATTACHED));
    CHECK(caps.dwButtons == 10 && caps.dwPOVs == 1 && caps.dwAxes == 5);
    /* joystick.c's tests of the objects, by their offsets */
    oi.dwSize = sizeof(oi);
    CHECK(IDirectInputDevice8_GetObjectInfo(dev, &oi, DIJOFS_POV(0), DIPH_BYOFFSET) == DI_OK);
    CHECK(IDirectInputDevice8_GetObjectInfo(dev, &oi, DIJOFS_POV(1), DIPH_BYOFFSET) < 0);
    CHECK(IDirectInputDevice8_GetObjectInfo(dev, &oi, DIJOFS_SLIDER(0), DIPH_BYOFFSET) < 0);
    CHECK(IDirectInputDevice8_GetObjectInfo(dev, &oi, DIJOFS_RX, DIPH_BYOFFSET) == DI_OK);
    g_Axes = 0;
    IDirectInputDevice8_EnumObjects(dev, count_axes, NULL, DIDFT_AXIS);
    CHECK(g_Axes == 5);
    CHECK(IDirectInputDevice8_Acquire(dev) == DI_OK);

    /* at rest: the sticks in the middle, Z (the triggers) in the middle,
     * the pad's POV centred */
    SDL_JoystickSetVirtualAxis(vj, SDL_CONTROLLER_AXIS_LEFTX, 0);
    SDL_JoystickSetVirtualAxis(vj, SDL_CONTROLLER_AXIS_LEFTY, 0);
    IDirectInputDevice8_Poll(dev);
    memset(&js, 0xcc, sizeof(js));
    CHECK(IDirectInputDevice8_GetDeviceState(dev, sizeof(js), &js) == DI_OK);
    CHECK(js.lX == 32768 && js.lY == 32768 && js.rgdwPOV[0] == 0xffffffff && js.rgbButtons[0] == 0);
    CHECK(js.lZ >= 32766 && js.lZ <= 32768);
    /* the left stick to the right, A, the pad up-right, the left trigger */
    SDL_JoystickSetVirtualAxis(vj, SDL_CONTROLLER_AXIS_LEFTX, 32767);
    SDL_JoystickSetVirtualAxis(vj, SDL_CONTROLLER_AXIS_TRIGGERLEFT, 32767);
    SDL_JoystickSetVirtualButton(vj, SDL_CONTROLLER_BUTTON_A, 1);
    SDL_JoystickSetVirtualButton(vj, SDL_CONTROLLER_BUTTON_START, 1);
    /* (a virtual pad's d-pad is four buttons, in SDL's order of a pad's) */
    SDL_JoystickSetVirtualButton(vj, SDL_CONTROLLER_BUTTON_DPAD_UP, 1);
    SDL_JoystickSetVirtualButton(vj, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, 1);
    IDirectInputDevice8_Poll(dev);
    CHECK(IDirectInputDevice8_GetDeviceState(dev, sizeof(js), &js) == DI_OK);
    CHECK(js.lX == 65535 && js.rgbButtons[0] == 0x80 && js.rgbButtons[7] == 0x80 && js.rgbButtons[1] == 0);
    CHECK(js.rgdwPOV[0] == 4500);
    CHECK(js.lZ > 49000);
    /* the effects: made only when the pad can rumble (a virtual one cannot) */
    {
        LPDIRECTINPUTEFFECT fx = NULL;
        DIEFFECT e;
        DICONSTANTFORCE cf = { 5000 };
        DWORD axes[2] = { DIJOFS_X, DIJOFS_Y };
        LONG dir[2] = { 0, 0 };
        memset(&e, 0, sizeof(e));
        e.dwSize = sizeof(e);
        e.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
        e.dwDuration = INFINITE;
        e.dwGain = DI_FFNOMINALMAX;
        e.cAxes = 2;
        e.rgdwAxes = axes;
        e.rglDirection = dir;
        e.cbTypeSpecificParams = sizeof(cf);
        e.lpvTypeSpecificParams = &cf;
        if (caps.dwFlags & DIDC_FORCEFEEDBACK) {
            CHECK(IDirectInputDevice8_CreateEffect(dev, &GUID_ConstantForce, &e, &fx, NULL) == DI_OK && fx);
            if (fx) {
                CHECK(IDirectInputEffect_Start(fx, 1, 0) == DI_OK);
                IDirectInputEffect_Release(fx);
            }
        } else {
            CHECK(IDirectInputDevice8_CreateEffect(dev, &GUID_ConstantForce, &e, &fx, NULL) < 0 && !fx);
        }
    }
    /* unplugged: the state is lost */
    SDL_JoystickClose(vj);
    SDL_JoystickDetachVirtual(idx);
    CHECK(IDirectInputDevice8_GetDeviceState(dev, sizeof(js), &js) == DIERR_INPUTLOST);
    IDirectInputDevice8_Unacquire(dev);
    CHECK(IDirectInputDevice8_Release(dev) == 0);
    CHECK(IDirectInput8_Release(di) == 0);
    printf("%d checks, %d failed (%s)\n", g_Count, g_Fail, g_Name);
    return g_Fail != 0;
}
