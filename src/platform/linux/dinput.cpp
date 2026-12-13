// dinput.cpp -- Linux: DirectInput 8 on SDL2, for the game's joystick and
// its force feedback (joystick.c, reverb.c).
//
// A device is an SDL joystick. When SDL knows it as a game controller (an
// Xbox or PlayStation pad), its sticks, triggers, buttons and pad are
// given as Windows' DirectInput driver gives an Xbox pad: X and Y the left
// stick, Rx and Ry the right one, Z the two triggers (32767 at rest, up
// with the left, down with the right), the buttons A B X Y LB RB Back
// Start LS RS, the pad as POV 0. Another joystick gives its axes in SDL's
// order as X Y Z Rx Ry Rz and the two sliders, its hats as POVs. The axes
// have DirectInput's default range, 0..65535.
//
// Force feedback is the pad's rumble: a constant force or a periodic one
// at its magnitude (times the gain) for its duration; a spring's centring
// is not felt.
//
// The objects are C++ classes whose virtual functions are the interfaces'
// methods, in their order: the C code of the game calls them through
// lpVtbl with the object first, as C++ does (DXVK Native's Direct3D is
// called the same way).
#include <windows.h>
#include <dinput.h>
#include <SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" {
const GUID IID_IDirectInput8A = { 0xbf798030, 0x483a, 0x4da2, { 0xaa, 0x99, 0x5d, 0x64, 0xed, 0x36, 0x97, 0x00 } };
const GUID GUID_ConstantForce = { 0x13541c20, 0x8e33, 0x11d0, { 0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35 } };
const GUID GUID_RampForce = { 0x13541c21, 0x8e33, 0x11d0, { 0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35 } };
const GUID GUID_Square = { 0x13541c22, 0x8e33, 0x11d0, { 0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35 } };
const GUID GUID_Sine = { 0x13541c23, 0x8e33, 0x11d0, { 0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35 } };
const GUID GUID_Triangle = { 0x13541c24, 0x8e33, 0x11d0, { 0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35 } };
const GUID GUID_Spring = { 0x13541c27, 0x8e33, 0x11d0, { 0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35 } };
const GUID GUID_XAxis = { 0xa36d02e0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
const GUID GUID_YAxis = { 0xa36d02e1, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };

// The data formats: the game passes c_dfDIJoystick2 to SetDataFormat, and
// only the address matters here (GetDeviceState fills DIJOYSTATE2).
const DIDATAFORMAT c_dfDIJoystick = { sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT), 1, sizeof(DIJOYSTATE), 0, NULL };
const DIDATAFORMAT c_dfDIJoystick2 = { sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT), 1, sizeof(DIJOYSTATE2), 0, NULL };
}

namespace {

// a device's instance GUID: a fixed prefix, then SDL's instance id
const GUID kInstanceBase = { 0x64665352, 0x4c4e, 0x5844, { 0, 0, 0, 0, 0, 0, 0, 0 } };

GUID instance_guid(SDL_JoystickID id)
{
    GUID g = kInstanceBase;
    memcpy(g.Data4, &id, sizeof(id));
    return g;
}

bool same(const GUID &a, const GUID &b) { return memcmp(&a, &b, sizeof(GUID)) == 0; }

LONG axis_of(Sint16 v) { return (LONG)v + 32768; }       // -32768..32767 as 0..65535

DWORD pov_of(Uint8 hat)
{
    switch (hat) {
    case SDL_HAT_UP: return 0;
    case SDL_HAT_RIGHTUP: return 4500;
    case SDL_HAT_RIGHT: return 9000;
    case SDL_HAT_RIGHTDOWN: return 13500;
    case SDL_HAT_DOWN: return 18000;
    case SDL_HAT_LEFTDOWN: return 22500;
    case SDL_HAT_LEFT: return 27000;
    case SDL_HAT_LEFTUP: return 31500;
    default: return 0xffffffff;     // centred
    }
}

class Device;

class Effect final : public IDirectInputEffect {
public:
    Effect(Device *dev, const GUID &type) : m_Ref(1), m_Dev(dev), m_Type(type), m_Magnitude(0),
                                            m_Gain(DI_FFNOMINALMAX), m_Duration(INFINITE) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void **out) override { *out = nullptr; return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++m_Ref; }
    ULONG STDMETHODCALLTYPE Release() override
    {
        ULONG r = --m_Ref;
        if (!r) {
            Stop();
            delete this;
        }
        return r;
    }
    HRESULT STDMETHODCALLTYPE Initialize(HINSTANCE, DWORD, REFGUID) override { return DI_OK; }
    HRESULT STDMETHODCALLTYPE GetEffectGuid(LPGUID g) override { *g = m_Type; return DI_OK; }
    HRESULT STDMETHODCALLTYPE GetParameters(LPDIEFFECT, DWORD) override { return DIERR_UNSUPPORTED; }
    HRESULT STDMETHODCALLTYPE SetParameters(LPCDIEFFECT e, DWORD flags) override;
    HRESULT STDMETHODCALLTYPE Start(DWORD iterations, DWORD flags) override;
    HRESULT STDMETHODCALLTYPE Stop() override;
    HRESULT STDMETHODCALLTYPE GetEffectStatus(LPDWORD status) override { *status = 0; return DI_OK; }
    HRESULT STDMETHODCALLTYPE Download() override { return DI_OK; }
    HRESULT STDMETHODCALLTYPE Unload() override { return DI_OK; }
    HRESULT STDMETHODCALLTYPE Escape(void *) override { return DIERR_UNSUPPORTED; }

private:
    ULONG m_Ref;
    Device *m_Dev;
    GUID m_Type;
    LONG m_Magnitude;   // 0..10000
    DWORD m_Gain;
    DWORD m_Duration;   // µs, or INFINITE
};

class Device final : public IDirectInputDevice8A {
public:
    explicit Device(int index) : m_Ref(1), m_Joy(nullptr), m_Pad(nullptr)
    {
        if (SDL_IsGameController(index))
            m_Pad = SDL_GameControllerOpen(index);
        m_Joy = m_Pad ? SDL_GameControllerGetJoystick(m_Pad) : SDL_JoystickOpen(index);
    }
    bool ok() const { return m_Joy != nullptr; }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void **out) override { *out = nullptr; return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++m_Ref; }
    ULONG STDMETHODCALLTYPE Release() override
    {
        ULONG r = --m_Ref;
        if (!r) {
            Rumble(0, 0, 0);
            if (m_Pad)
                SDL_GameControllerClose(m_Pad);
            else if (m_Joy)
                SDL_JoystickClose(m_Joy);
            delete this;
        }
        return r;
    }

    HRESULT STDMETHODCALLTYPE GetCapabilities(LPDIDEVCAPS caps) override
    {
        caps->dwFlags = DIDC_ATTACHED | DIDC_POLLEDDEVICE | (CanRumble() ? DIDC_FORCEFEEDBACK : 0);
        caps->dwDevType = 0x14;     // DI8DEVTYPE_GAMEPAD
        caps->dwAxes = (DWORD)NumAxes();
        caps->dwButtons = (DWORD)NumButtons();
        caps->dwPOVs = (DWORD)NumPovs();
        if (caps->dwSize >= sizeof(DIDEVCAPS)) {
            caps->dwFFSamplePeriod = 0;
            caps->dwFFMinTimeResolution = 0;
            caps->dwFirmwareRevision = 0;
            caps->dwHardwareRevision = 0;
            caps->dwFFDriverVersion = 0;
        }
        return DI_OK;
    }

    HRESULT STDMETHODCALLTYPE EnumObjects(LPDIENUMDEVICEOBJECTSCALLBACKA cb, LPVOID ref, DWORD flags) override
    {
        DWORD kinds = flags & 0xff;
        for (DWORD ofs = 0; ofs < DIJOFS_BUTTON(0) + 128; ofs++) {
            DIDEVICEOBJECTINSTANCEA oi;
            oi.dwSize = sizeof(oi);
            if (!Object(ofs, &oi))
                continue;
            if (kinds && !(oi.dwType & kinds & 0x1f))
                continue;
            if (cb(&oi, ref) == DIENUM_STOP)
                break;
        }
        return DI_OK;
    }

    HRESULT STDMETHODCALLTYPE GetProperty(REFGUID, LPDIPROPHEADER) override { return DIERR_UNSUPPORTED; }
    HRESULT STDMETHODCALLTYPE SetProperty(REFGUID, LPCDIPROPHEADER) override { return DI_PROPNOEFFECT; }
    HRESULT STDMETHODCALLTYPE Acquire() override { return DI_OK; }
    HRESULT STDMETHODCALLTYPE Unacquire() override { return DI_OK; }

    HRESULT STDMETHODCALLTYPE GetDeviceState(DWORD size, LPVOID data) override
    {
        DIJOYSTATE2 js;
        if (size != sizeof(DIJOYSTATE2) && size != sizeof(DIJOYSTATE))
            return DIERR_INVALIDPARAM;
        if (!SDL_JoystickGetAttached(m_Joy))
            return DIERR_INPUTLOST;
        memset(&js, 0, sizeof(js));
        for (int i = 0; i < 4; i++)
            js.rgdwPOV[i] = 0xffffffff;
        if (m_Pad) {
            SDL_GameController *p = m_Pad;
            js.lX = axis_of(SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTX));
            js.lY = axis_of(SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTY));
            js.lRx = axis_of(SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_RIGHTX));
            js.lRy = axis_of(SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_RIGHTY));
            // the triggers share Z, as Windows' driver of an Xbox pad
            js.lZ = 32767 + (SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_TRIGGERLEFT)
                             - SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_TRIGGERRIGHT)) / 2;
            static const SDL_GameControllerButton order[10] = {
                SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X,
                SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
                SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_CONTROLLER_BUTTON_BACK,
                SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_LEFTSTICK,
                SDL_CONTROLLER_BUTTON_RIGHTSTICK,
            };
            for (int i = 0; i < 10; i++)
                js.rgbButtons[i] = SDL_GameControllerGetButton(p, order[i]) ? 0x80 : 0;
            Uint8 hat = 0;
            if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_UP)) hat |= SDL_HAT_UP;
            if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) hat |= SDL_HAT_DOWN;
            if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) hat |= SDL_HAT_LEFT;
            if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) hat |= SDL_HAT_RIGHT;
            js.rgdwPOV[0] = pov_of(hat);
        } else {
            LONG *axes[8] = { &js.lX, &js.lY, &js.lZ, &js.lRx, &js.lRy, &js.lRz,
                              &js.rglSlider[0], &js.rglSlider[1] };
            int n = SDL_JoystickNumAxes(m_Joy);
            for (int i = 0; i < 8; i++)
                *axes[i] = i < n ? axis_of(SDL_JoystickGetAxis(m_Joy, i)) : (i < 2 ? 32767 : 0);
            n = SDL_JoystickNumButtons(m_Joy);
            for (int i = 0; i < n && i < 128; i++)
                js.rgbButtons[i] = SDL_JoystickGetButton(m_Joy, i) ? 0x80 : 0;
            n = SDL_JoystickNumHats(m_Joy);
            for (int i = 0; i < n && i < 4; i++)
                js.rgdwPOV[i] = pov_of(SDL_JoystickGetHat(m_Joy, i));
        }
        memcpy(data, &js, size);
        return DI_OK;
    }

    HRESULT STDMETHODCALLTYPE GetDeviceData(DWORD, LPDIDEVICEOBJECTDATA, LPDWORD n, DWORD) override
    {
        if (n)
            *n = 0;
        return DI_OK;
    }
    HRESULT STDMETHODCALLTYPE SetDataFormat(LPCDIDATAFORMAT fmt) override
    {
        return fmt == &c_dfDIJoystick2 || fmt == &c_dfDIJoystick ? DI_OK : DIERR_INVALIDPARAM;
    }
    HRESULT STDMETHODCALLTYPE SetEventNotification(HANDLE) override { return DI_OK; }
    HRESULT STDMETHODCALLTYPE SetCooperativeLevel(HWND, DWORD) override { return DI_OK; }

    HRESULT STDMETHODCALLTYPE GetObjectInfo(LPDIDEVICEOBJECTINSTANCEA oi, DWORD obj, DWORD how) override
    {
        if (how != DIPH_BYOFFSET)
            return DIERR_UNSUPPORTED;
        return Object(obj, oi) ? DI_OK : 0x80070002;    // DIERR_OBJECTNOTFOUND
    }

    HRESULT STDMETHODCALLTYPE GetDeviceInfo(LPDIDEVICEINSTANCEA di) override
    {
        Fill(di, SDL_JoystickInstanceID(m_Joy), m_Joy);
        return DI_OK;
    }
    HRESULT STDMETHODCALLTYPE RunControlPanel(HWND, DWORD) override { return DI_OK; }
    HRESULT STDMETHODCALLTYPE Initialize(HINSTANCE, DWORD, REFGUID) override { return DI_OK; }

    HRESULT STDMETHODCALLTYPE CreateEffect(REFGUID type, LPCDIEFFECT eff, LPDIRECTINPUTEFFECT *out,
                                           IUnknown *) override
    {
        *out = nullptr;
        if (!CanRumble())
            return DIERR_UNSUPPORTED;
        Effect *e = new Effect(this, type);
        if (eff)
            e->SetParameters(eff, DIEP_ALLPARAMS);
        *out = e;
        return DI_OK;
    }
    HRESULT STDMETHODCALLTYPE EnumEffects(DI_UNUSED_, LPVOID, DWORD) override { return DI_OK; }
    HRESULT STDMETHODCALLTYPE GetEffectInfo(DI_UNUSED_, REFGUID) override { return DIERR_UNSUPPORTED; }
    HRESULT STDMETHODCALLTYPE GetForceFeedbackState(LPDWORD s) override { *s = 0; return DI_OK; }
    HRESULT STDMETHODCALLTYPE SendForceFeedbackCommand(DWORD) override { Rumble(0, 0, 0); return DI_OK; }
    HRESULT STDMETHODCALLTYPE EnumCreatedEffectObjects(DI_UNUSED_, LPVOID, DWORD) override { return DI_OK; }
    HRESULT STDMETHODCALLTYPE Escape(void *) override { return DIERR_UNSUPPORTED; }
    HRESULT STDMETHODCALLTYPE Poll() override
    {
        SDL_JoystickUpdate();
        return DI_OK;
    }
    HRESULT STDMETHODCALLTYPE SendDeviceData(DWORD, LPCDIDEVICEOBJECTDATA, LPDWORD, DWORD) override { return DI_OK; }
    HRESULT STDMETHODCALLTYPE EnumEffectsInFile(LPCSTR, DI_UNUSED_, LPVOID, DWORD) override { return DI_OK; }
    HRESULT STDMETHODCALLTYPE WriteEffectToFile(LPCSTR, DWORD, DI_UNUSED_, DWORD) override { return DIERR_UNSUPPORTED; }
    HRESULT STDMETHODCALLTYPE BuildActionMap(DI_UNUSED_, LPCSTR, DWORD) override { return DIERR_UNSUPPORTED; }
    HRESULT STDMETHODCALLTYPE SetActionMap(DI_UNUSED_, LPCSTR, DWORD) override { return DIERR_UNSUPPORTED; }
    HRESULT STDMETHODCALLTYPE GetImageInfo(DI_UNUSED_) override { return DIERR_UNSUPPORTED; }

    // the motors: 0..65535 each, for ms (0: stop)
    void Rumble(Uint16 low, Uint16 high, Uint32 ms)
    {
        if (m_Pad)
            SDL_GameControllerRumble(m_Pad, low, high, ms);
        else if (m_Joy)
            SDL_JoystickRumble(m_Joy, low, high, ms);
    }

    static void Fill(LPDIDEVICEINSTANCEA di, SDL_JoystickID id, SDL_Joystick *joy)
    {
        SDL_JoystickGUID g = SDL_JoystickGetGUID(joy);
        DWORD size = di->dwSize;
        memset(di, 0, size);
        di->dwSize = size;
        di->guidInstance = instance_guid(id);
        memcpy(&di->guidProduct, g.data, sizeof(GUID));
        di->dwDevType = 0x14 | (0x02 << 8);     // a gamepad
        snprintf(di->tszInstanceName, sizeof(di->tszInstanceName), "%s", SDL_JoystickName(joy) ? SDL_JoystickName(joy) : "Joystick");
        snprintf(di->tszProductName, sizeof(di->tszProductName), "%s", di->tszInstanceName);
    }

private:
    bool CanRumble() const
    {
        return SDL_JoystickHasRumble(m_Joy) == SDL_TRUE;
    }
    int NumAxes() const { return m_Pad ? 5 : (SDL_JoystickNumAxes(m_Joy) > 8 ? 8 : SDL_JoystickNumAxes(m_Joy)); }
    int NumButtons() const { return m_Pad ? 10 : SDL_JoystickNumButtons(m_Joy); }
    int NumPovs() const { return m_Pad ? 1 : (SDL_JoystickNumHats(m_Joy) > 4 ? 4 : SDL_JoystickNumHats(m_Joy)); }

    // the object at an offset of DIJOYSTATE2, if the device has it
    bool Object(DWORD ofs, LPDIDEVICEOBJECTINSTANCEA oi)
    {
        static const DWORD axis_ofs[8] = { DIJOFS_X, DIJOFS_Y, DIJOFS_Z, DIJOFS_RX, DIJOFS_RY,
                                           DIJOFS_RZ, DIJOFS_SLIDER(0), DIJOFS_SLIDER(1) };
        static const char *const axis_name[8] = { "X Axis", "Y Axis", "Z Axis", "X Rotation",
                                                  "Y Rotation", "Z Rotation", "Slider", "Slider" };
        DWORD size = oi->dwSize ? oi->dwSize : sizeof(*oi);
        memset(oi, 0, size);
        oi->dwSize = size;
        oi->dwOfs = ofs;
        for (int i = 0; i < 8; i++)
            if (ofs == axis_ofs[i]) {
                bool has = m_Pad ? i < 5 : i < NumAxes();
                if (!has)
                    return false;
                oi->dwType = DIDFT_ABSAXIS | ((DWORD)i << 8) | (CanRumble() && i < 2 ? DIDFT_FFACTUATOR : 0);
                oi->dwFlags = CanRumble() && i < 2 ? DIDOI_FFACTUATOR : 0;
                snprintf(oi->tszName, sizeof(oi->tszName), "%s", axis_name[i]);
                return true;
            }
        for (int i = 0; i < 4; i++)
            if (ofs == (DWORD)DIJOFS_POV(i)) {
                if (i >= NumPovs())
                    return false;
                oi->dwType = DIDFT_POV | ((DWORD)i << 8);
                snprintf(oi->tszName, sizeof(oi->tszName), "Hat Switch");
                return true;
            }
        if (ofs >= (DWORD)DIJOFS_BUTTON(0) && ofs < (DWORD)DIJOFS_BUTTON(128)) {
            int i = (int)(ofs - DIJOFS_BUTTON(0));
            if (i >= NumButtons())
                return false;
            oi->dwType = DIDFT_PSHBUTTON | ((DWORD)i << 8);
            snprintf(oi->tszName, sizeof(oi->tszName), "Button %d", i);
            return true;
        }
        return false;
    }

    ULONG m_Ref;
    SDL_Joystick *m_Joy;
    SDL_GameController *m_Pad;
};

HRESULT Effect::SetParameters(LPCDIEFFECT e, DWORD flags)
{
    if (!e)
        return DIERR_INVALIDPARAM;
    if (flags & DIEP_GAIN)
        m_Gain = e->dwGain;
    if (flags & DIEP_DURATION)
        m_Duration = e->dwDuration;
    if ((flags & DIEP_TYPESPECIFICPARAMS) && e->lpvTypeSpecificParams) {
        if (same(m_Type, GUID_ConstantForce) && e->cbTypeSpecificParams >= sizeof(DICONSTANTFORCE))
            m_Magnitude = labs(((const DICONSTANTFORCE *)e->lpvTypeSpecificParams)->lMagnitude);
        else if (e->cbTypeSpecificParams >= sizeof(DIPERIODIC))
            m_Magnitude = (LONG)((const DIPERIODIC *)e->lpvTypeSpecificParams)->dwMagnitude;
    }
    if (flags & DIEP_START)
        Start(1, 0);
    return DI_OK;
}

HRESULT Effect::Start(DWORD iterations, DWORD flags)
{
    (void)iterations; (void)flags;
    double s = (double)m_Magnitude / DI_FFNOMINALMAX * (double)m_Gain / DI_FFNOMINALMAX;
    if (s > 1.0)
        s = 1.0;
    Uint16 v = (Uint16)(s * 65535.0);
    // durations in µs; INFINITE: until Stop (SDL's longest, renewed by the game's next Start)
    Uint32 ms = m_Duration == INFINITE ? 0xffffffffu : (m_Duration + 999) / 1000;
    if (same(m_Type, GUID_ConstantForce))
        m_Dev->Rumble(v, v, ms);
    else if (same(m_Type, GUID_Sine))
        m_Dev->Rumble(v, 0, ms);         // a slow wave: the big motor
    else
        m_Dev->Rumble(0, v, ms);         // a shake: the small one
    return DI_OK;
}

HRESULT Effect::Stop()
{
    m_Dev->Rumble(0, 0, 0);
    return DI_OK;
}

class DirectInput final : public IDirectInput8A {
public:
    DirectInput() : m_Ref(1) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void **out) override { *out = nullptr; return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++m_Ref; }
    ULONG STDMETHODCALLTYPE Release() override
    {
        ULONG r = --m_Ref;
        if (!r)
            delete this;
        return r;
    }

    HRESULT STDMETHODCALLTYPE CreateDevice(REFGUID guid, LPDIRECTINPUTDEVICE8A *out, IUnknown *) override
    {
        *out = nullptr;
        for (int i = 0; i < SDL_NumJoysticks(); i++) {
            if (!same(instance_guid(SDL_JoystickGetDeviceInstanceID(i)), guid))
                continue;
            Device *d = new Device(i);
            if (!d->ok()) {
                d->Release();
                return DIERR_DEVICENOTREG;
            }
            *out = d;
            return DI_OK;
        }
        return DIERR_DEVICENOTREG;
    }

    HRESULT STDMETHODCALLTYPE EnumDevices(DWORD type, LPDIENUMDEVICESCALLBACKA cb, LPVOID ref, DWORD flags) override
    {
        if (type != DI8DEVCLASS_ALL && type != DI8DEVCLASS_GAMECTRL)
            return DI_OK;
        SDL_JoystickUpdate();
        for (int i = 0; i < SDL_NumJoysticks(); i++) {
            DIDEVICEINSTANCEA di;
            SDL_Joystick *j = SDL_JoystickOpen(i);
            if (!j)
                continue;
            bool rumble = SDL_JoystickHasRumble(j) == SDL_TRUE;
            di.dwSize = sizeof(di);
            Device::Fill(&di, SDL_JoystickGetDeviceInstanceID(i), j);
            SDL_JoystickClose(j);
            if ((flags & DIEDFL_FORCEFEEDBACK) && !rumble)
                continue;
            if (cb(&di, ref) == DIENUM_STOP)
                break;
        }
        return DI_OK;
    }

    HRESULT STDMETHODCALLTYPE GetDeviceStatus(REFGUID) override { return DI_OK; }
    HRESULT STDMETHODCALLTYPE RunControlPanel(HWND, DWORD) override { return DI_OK; }
    HRESULT STDMETHODCALLTYPE Initialize(HINSTANCE, DWORD) override { return DI_OK; }
    HRESULT STDMETHODCALLTYPE FindDevice(REFGUID, LPCSTR, LPGUID) override { return DIERR_DEVICENOTREG; }
    HRESULT STDMETHODCALLTYPE EnumDevicesBySemantics(LPCSTR, DI_UNUSED_, DI_UNUSED_, LPVOID, DWORD) override { return DI_OK; }
    HRESULT STDMETHODCALLTYPE ConfigureDevices(DI_UNUSED_, DI_UNUSED_, DWORD, LPVOID) override { return DIERR_UNSUPPORTED; }

private:
    ULONG m_Ref;
};

} // namespace

extern "C" HRESULT DirectInput8Create(HINSTANCE, DWORD version, REFIID iid, LPVOID *out, IUnknown *)
{
    *out = nullptr;
    if (version < 0x0800 || !same(iid, IID_IDirectInput8A))
        return 0x8007047e;      // DIERR_OLDDIRECTINPUTVERSION / DIERR_NOINTERFACE
    if (SDL_InitSubSystem(SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) != 0)
        return E_FAIL;
    *out = static_cast<IDirectInput8A *>(new DirectInput());
    return DI_OK;
}
