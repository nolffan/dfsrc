/* dinput.h -- Linux: DirectInput 8 (the ANSI interfaces) as the game
 * uses it: the joystick and its force feedback (joystick.c, reverb.c).
 * Written from the DirectX 8 documentation: the method order of each
 * interface, the structures and the values are DirectInput's. The
 * implementation, on SDL2, is to come (docs/PORTING.md). */
#ifndef DFSRC_LINUX_DINPUT_H
#define DFSRC_LINUX_DINPUT_H

#include <windows.h>

#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* In C, a method's first parameter is the object (DXVK's THIS_ is empty) */
#ifdef __cplusplus
#define DI_THIS_
#define DI_THIS void
#else
#define DI_THIS_ INTERFACE *This,
#define DI_THIS INTERFACE *This
#endif

#define DI_OK S_OK
#define DI_NOTATTACHED S_FALSE
#define DI_PROPNOEFFECT S_FALSE
#define DI_DOWNLOADSKIPPED ((HRESULT)0x00000003L)
#define DI_EFFECTRESTARTED ((HRESULT)0x00000004L)
#define DIERR_INPUTLOST ((HRESULT)0x8007001EL)
#define DIERR_NOTACQUIRED ((HRESULT)0x8007000CL)
#define DIERR_INVALIDPARAM E_INVALIDARG
#define DIERR_DEVICENOTREG ((HRESULT)0x80040154L)
#define DIERR_UNSUPPORTED E_NOTIMPL

#define DIENUM_STOP 0
#define DIENUM_CONTINUE 1

#define DI8DEVCLASS_ALL 0
#define DI8DEVCLASS_DEVICE 1
#define DI8DEVCLASS_POINTER 2
#define DI8DEVCLASS_KEYBOARD 3
#define DI8DEVCLASS_GAMECTRL 4
#define DIEDFL_ALLDEVICES 0x00000000
#define DIEDFL_ATTACHEDONLY 0x00000001
#define DIEDFL_FORCEFEEDBACK 0x00000100

#define DIDC_ATTACHED 0x00000001
#define DIDC_POLLEDDEVICE 0x00000002
#define DIDC_EMULATED 0x00000004
#define DIDC_FORCEFEEDBACK 0x00000100

#define DISCL_EXCLUSIVE 0x00000001
#define DISCL_NONEXCLUSIVE 0x00000002
#define DISCL_FOREGROUND 0x00000004
#define DISCL_BACKGROUND 0x00000008

#define DIDFT_ALL 0x00000000
#define DIDFT_RELAXIS 0x00000001
#define DIDFT_ABSAXIS 0x00000002
#define DIDFT_AXIS 0x00000003
#define DIDFT_PSHBUTTON 0x00000004
#define DIDFT_TGLBUTTON 0x00000008
#define DIDFT_BUTTON 0x0000000C
#define DIDFT_POV 0x00000010
#define DIDFT_FFACTUATOR 0x01000000
#define DIDFT_ANYINSTANCE 0x00FFFF00
#define DIDFT_GETINSTANCE(n) ((WORD)((n) >> 8))
#define DIDOI_FFACTUATOR 0x00000001
#define DIDOI_FFEFFECTTRIGGER 0x00000002

#define DIPH_DEVICE 0
#define DIPH_BYOFFSET 1
#define DIPH_BYID 2
#define DIPROPAXISMODE_ABS 0
#define DIPROPAXISMODE_REL 1
#define DIPROPAUTOCENTER_OFF 0
#define DIPROPAUTOCENTER_ON 1
/* the properties: small integers in the place of a GUID's address */
#ifdef __cplusplus
#define MAKEDIPROP(prop) (*(const GUID *)(prop))
#else
#define MAKEDIPROP(prop) ((REFGUID)(prop))
#endif
#define DIPROP_BUFFERSIZE MAKEDIPROP(1)
#define DIPROP_AXISMODE MAKEDIPROP(2)
#define DIPROP_GRANULARITY MAKEDIPROP(3)
#define DIPROP_RANGE MAKEDIPROP(4)
#define DIPROP_DEADZONE MAKEDIPROP(5)
#define DIPROP_SATURATION MAKEDIPROP(6)
#define DIPROP_FFGAIN MAKEDIPROP(7)
#define DIPROP_FFLOAD MAKEDIPROP(8)
#define DIPROP_AUTOCENTER MAKEDIPROP(9)

#define DI_FFNOMINALMAX 10000
#define DI_DEGREES 100
#define DI_SECONDS 1000000
#define DIEFF_OBJECTIDS 0x00000001
#define DIEFF_OBJECTOFFSETS 0x00000002
#define DIEFF_CARTESIAN 0x00000010
#define DIEFF_POLAR 0x00000020
#define DIEFF_SPHERICAL 0x00000040
#define DIEP_DURATION 0x00000001
#define DIEP_SAMPLEPERIOD 0x00000002
#define DIEP_GAIN 0x00000004
#define DIEP_TRIGGERBUTTON 0x00000008
#define DIEP_TRIGGERREPEATINTERVAL 0x00000010
#define DIEP_AXES 0x00000020
#define DIEP_DIRECTION 0x00000040
#define DIEP_ENVELOPE 0x00000080
#define DIEP_TYPESPECIFICPARAMS 0x00000100
#define DIEP_STARTDELAY 0x00000200
#define DIEP_ALLPARAMS 0x000003FF
#define DIEP_START 0x20000000
#define DIEP_NORESTART 0x40000000
#define DIEP_NODOWNLOAD 0x80000000
#define DIEB_NOTRIGGER 0xFFFFFFFF
#define DIES_SOLO 0x00000001
#define DIES_NODOWNLOAD 0x80000000

typedef struct DIDEVCAPS {
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwDevType;
    DWORD dwAxes;
    DWORD dwButtons;
    DWORD dwPOVs;
    DWORD dwFFSamplePeriod;
    DWORD dwFFMinTimeResolution;
    DWORD dwFirmwareRevision;
    DWORD dwHardwareRevision;
    DWORD dwFFDriverVersion;
} DIDEVCAPS, *LPDIDEVCAPS;

typedef struct DIDEVICEINSTANCEA {
    DWORD dwSize;
    GUID guidInstance;
    GUID guidProduct;
    DWORD dwDevType;
    CHAR tszInstanceName[MAX_PATH];
    CHAR tszProductName[MAX_PATH];
    GUID guidFFDriver;
    WORD wUsagePage;
    WORD wUsage;
} DIDEVICEINSTANCE, DIDEVICEINSTANCEA, *LPDIDEVICEINSTANCE, *LPDIDEVICEINSTANCEA;
typedef const DIDEVICEINSTANCEA *LPCDIDEVICEINSTANCE, *LPCDIDEVICEINSTANCEA;

typedef struct DIDEVICEOBJECTINSTANCEA {
    DWORD dwSize;
    GUID guidType;
    DWORD dwOfs;
    DWORD dwType;
    DWORD dwFlags;
    CHAR tszName[MAX_PATH];
    DWORD dwFFMaxForce;
    DWORD dwFFForceResolution;
    WORD wCollectionNumber;
    WORD wDesignatorIndex;
    WORD wUsagePage;
    WORD wUsage;
    DWORD dwDimension;
    WORD wExponent;
    WORD wReportId;
} DIDEVICEOBJECTINSTANCE, DIDEVICEOBJECTINSTANCEA, *LPDIDEVICEOBJECTINSTANCE, *LPDIDEVICEOBJECTINSTANCEA;
typedef const DIDEVICEOBJECTINSTANCEA *LPCDIDEVICEOBJECTINSTANCE, *LPCDIDEVICEOBJECTINSTANCEA;

typedef struct DIDEVICEOBJECTDATA {
    DWORD dwOfs;
    DWORD dwData;
    DWORD dwTimeStamp;
    DWORD dwSequence;
    UINT_PTR uAppData;
} DIDEVICEOBJECTDATA, *LPDIDEVICEOBJECTDATA;
typedef const DIDEVICEOBJECTDATA *LPCDIDEVICEOBJECTDATA;

typedef struct DIOBJECTDATAFORMAT {
    const GUID *pguid;
    DWORD dwOfs;
    DWORD dwType;
    DWORD dwFlags;
} DIOBJECTDATAFORMAT, *LPDIOBJECTDATAFORMAT;

typedef struct DIDATAFORMAT {
    DWORD dwSize;
    DWORD dwObjSize;
    DWORD dwFlags;
    DWORD dwDataSize;
    DWORD dwNumObjs;
    LPDIOBJECTDATAFORMAT rgodf;
} DIDATAFORMAT, *LPDIDATAFORMAT;
typedef const DIDATAFORMAT *LPCDIDATAFORMAT;

typedef struct DIJOYSTATE {
    LONG lX, lY, lZ, lRx, lRy, lRz;
    LONG rglSlider[2];
    DWORD rgdwPOV[4];
    BYTE rgbButtons[32];
} DIJOYSTATE, *LPDIJOYSTATE;

typedef struct DIJOYSTATE2 {
    LONG lX, lY, lZ, lRx, lRy, lRz;
    LONG rglSlider[2];
    DWORD rgdwPOV[4];
    BYTE rgbButtons[128];
    LONG lVX, lVY, lVZ, lVRx, lVRy, lVRz;
    LONG rglVSlider[2];
    LONG lAX, lAY, lAZ, lARx, lARy, lARz;
    LONG rglASlider[2];
    LONG lFX, lFY, lFZ, lFRx, lFRy, lFRz;
    LONG rglFSlider[2];
} DIJOYSTATE2, *LPDIJOYSTATE2;

#define DIJOFS_X 0
#define DIJOFS_Y 4
#define DIJOFS_Z 8
#define DIJOFS_RX 12
#define DIJOFS_RY 16
#define DIJOFS_RZ 20
#define DIJOFS_SLIDER(n) (24 + (n) * 4)
#define DIJOFS_POV(n) (32 + (n) * 4)
#define DIJOFS_BUTTON(n) (48 + (n))

typedef struct DIPROPHEADER {
    DWORD dwSize;
    DWORD dwHeaderSize;
    DWORD dwObj;
    DWORD dwHow;
} DIPROPHEADER, *LPDIPROPHEADER;
typedef const DIPROPHEADER *LPCDIPROPHEADER;

typedef struct DIPROPDWORD {
    DIPROPHEADER diph;
    DWORD dwData;
} DIPROPDWORD, *LPDIPROPDWORD;

typedef struct DIPROPRANGE {
    DIPROPHEADER diph;
    LONG lMin;
    LONG lMax;
} DIPROPRANGE, *LPDIPROPRANGE;

typedef struct DIENVELOPE {
    DWORD dwSize;
    DWORD dwAttackLevel;
    DWORD dwAttackTime;
    DWORD dwFadeLevel;
    DWORD dwFadeTime;
} DIENVELOPE, *LPDIENVELOPE;

typedef struct DIEFFECT {
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwDuration;
    DWORD dwSamplePeriod;
    DWORD dwGain;
    DWORD dwTriggerButton;
    DWORD dwTriggerRepeatInterval;
    DWORD cAxes;
    LPDWORD rgdwAxes;
    LPLONG rglDirection;
    LPDIENVELOPE lpEnvelope;
    DWORD cbTypeSpecificParams;
    LPVOID lpvTypeSpecificParams;
    DWORD dwStartDelay;
} DIEFFECT, *LPDIEFFECT;
typedef const DIEFFECT *LPCDIEFFECT;

typedef struct DICONSTANTFORCE {
    LONG lMagnitude;
} DICONSTANTFORCE, *LPDICONSTANTFORCE;

typedef struct DIRAMPFORCE {
    LONG lStart;
    LONG lEnd;
} DIRAMPFORCE, *LPDIRAMPFORCE;

typedef struct DIPERIODIC {
    DWORD dwMagnitude;
    LONG lOffset;
    DWORD dwPhase;
    DWORD dwPeriod;
} DIPERIODIC, *LPDIPERIODIC;

typedef struct DICONDITION {
    LONG lOffset;
    LONG lPositiveCoefficient;
    LONG lNegativeCoefficient;
    DWORD dwPositiveSaturation;
    DWORD dwNegativeSaturation;
    LONG lDeadBand;
} DICONDITION, *LPDICONDITION;

typedef BOOL (CALLBACK *LPDIENUMDEVICESCALLBACKA)(LPCDIDEVICEINSTANCEA, LPVOID);
typedef BOOL (CALLBACK *LPDIENUMDEVICEOBJECTSCALLBACKA)(LPCDIDEVICEOBJECTINSTANCEA, LPVOID);
#define LPDIENUMDEVICESCALLBACK LPDIENUMDEVICESCALLBACKA
#define LPDIENUMDEVICEOBJECTSCALLBACK LPDIENUMDEVICEOBJECTSCALLBACKA

typedef struct IDirectInputEffect IDirectInputEffect, *LPDIRECTINPUTEFFECT;
typedef struct IDirectInputDevice8A IDirectInputDevice8A, *LPDIRECTINPUTDEVICE8A;
typedef struct IDirectInput8A IDirectInput8A, *LPDIRECTINPUT8A;
typedef IDirectInputDevice8A IDirectInputDevice8, *LPDIRECTINPUTDEVICE8;
typedef IDirectInput8A IDirectInput8, *LPDIRECTINPUT8;
/* (the game's C code also names the device of DirectInput 1-7) */
typedef IDirectInputDevice8A IDirectInputDevice, *LPDIRECTINPUTDEVICE;

/* The interfaces. Methods that the game does not call have a placeholder
 * of the same size (a pointer) so that the order stays DirectInput's. */
typedef void *DI_UNUSED_;

#undef INTERFACE
#define INTERFACE IDirectInputEffect
DECLARE_INTERFACE_(IDirectInputEffect, IUnknown)
{
    STDMETHOD(QueryInterface)(DI_THIS_ REFIID iid, void **out) PURE;
    STDMETHOD_(ULONG, AddRef)(DI_THIS) PURE;
    STDMETHOD_(ULONG, Release)(DI_THIS) PURE;
    STDMETHOD(Initialize)(DI_THIS_ HINSTANCE inst, DWORD version, REFGUID guid) PURE;
    STDMETHOD(GetEffectGuid)(DI_THIS_ LPGUID guid) PURE;
    STDMETHOD(GetParameters)(DI_THIS_ LPDIEFFECT eff, DWORD flags) PURE;
    STDMETHOD(SetParameters)(DI_THIS_ LPCDIEFFECT eff, DWORD flags) PURE;
    STDMETHOD(Start)(DI_THIS_ DWORD iterations, DWORD flags) PURE;
    STDMETHOD(Stop)(DI_THIS) PURE;
    STDMETHOD(GetEffectStatus)(DI_THIS_ LPDWORD status) PURE;
    STDMETHOD(Download)(DI_THIS) PURE;
    STDMETHOD(Unload)(DI_THIS) PURE;
    STDMETHOD(Escape)(DI_THIS_ void *esc) PURE;
};
#undef INTERFACE

#define INTERFACE IDirectInputDevice8A
DECLARE_INTERFACE_(IDirectInputDevice8A, IUnknown)
{
    STDMETHOD(QueryInterface)(DI_THIS_ REFIID iid, void **out) PURE;
    STDMETHOD_(ULONG, AddRef)(DI_THIS) PURE;
    STDMETHOD_(ULONG, Release)(DI_THIS) PURE;
    STDMETHOD(GetCapabilities)(DI_THIS_ LPDIDEVCAPS caps) PURE;
    STDMETHOD(EnumObjects)(DI_THIS_ LPDIENUMDEVICEOBJECTSCALLBACKA cb, LPVOID ref, DWORD flags) PURE;
    STDMETHOD(GetProperty)(DI_THIS_ REFGUID prop, LPDIPROPHEADER ph) PURE;
    STDMETHOD(SetProperty)(DI_THIS_ REFGUID prop, LPCDIPROPHEADER ph) PURE;
    STDMETHOD(Acquire)(DI_THIS) PURE;
    STDMETHOD(Unacquire)(DI_THIS) PURE;
    STDMETHOD(GetDeviceState)(DI_THIS_ DWORD size, LPVOID data) PURE;
    STDMETHOD(GetDeviceData)(DI_THIS_ DWORD size, LPDIDEVICEOBJECTDATA data, LPDWORD n, DWORD flags) PURE;
    STDMETHOD(SetDataFormat)(DI_THIS_ LPCDIDATAFORMAT fmt) PURE;
    STDMETHOD(SetEventNotification)(DI_THIS_ HANDLE ev) PURE;
    STDMETHOD(SetCooperativeLevel)(DI_THIS_ HWND w, DWORD flags) PURE;
    STDMETHOD(GetObjectInfo)(DI_THIS_ LPDIDEVICEOBJECTINSTANCEA oi, DWORD obj, DWORD how) PURE;
    STDMETHOD(GetDeviceInfo)(DI_THIS_ LPDIDEVICEINSTANCEA di) PURE;
    STDMETHOD(RunControlPanel)(DI_THIS_ HWND owner, DWORD flags) PURE;
    STDMETHOD(Initialize)(DI_THIS_ HINSTANCE inst, DWORD version, REFGUID guid) PURE;
    STDMETHOD(CreateEffect)(DI_THIS_ REFGUID guid, LPCDIEFFECT eff, LPDIRECTINPUTEFFECT *out,
                            IUnknown *outer) PURE;
    STDMETHOD(EnumEffects)(DI_THIS_ DI_UNUSED_ cb, LPVOID ref, DWORD type) PURE;
    STDMETHOD(GetEffectInfo)(DI_THIS_ DI_UNUSED_ info, REFGUID guid) PURE;
    STDMETHOD(GetForceFeedbackState)(DI_THIS_ LPDWORD state) PURE;
    STDMETHOD(SendForceFeedbackCommand)(DI_THIS_ DWORD cmd) PURE;
    STDMETHOD(EnumCreatedEffectObjects)(DI_THIS_ DI_UNUSED_ cb, LPVOID ref, DWORD flags) PURE;
    STDMETHOD(Escape)(DI_THIS_ void *esc) PURE;
    STDMETHOD(Poll)(DI_THIS) PURE;
    STDMETHOD(SendDeviceData)(DI_THIS_ DWORD size, LPCDIDEVICEOBJECTDATA data, LPDWORD n, DWORD flags) PURE;
    STDMETHOD(EnumEffectsInFile)(DI_THIS_ LPCSTR file, DI_UNUSED_ cb, LPVOID ref, DWORD flags) PURE;
    STDMETHOD(WriteEffectToFile)(DI_THIS_ LPCSTR file, DWORD n, DI_UNUSED_ effects, DWORD flags) PURE;
    STDMETHOD(BuildActionMap)(DI_THIS_ DI_UNUSED_ fmt, LPCSTR user, DWORD flags) PURE;
    STDMETHOD(SetActionMap)(DI_THIS_ DI_UNUSED_ fmt, LPCSTR user, DWORD flags) PURE;
    STDMETHOD(GetImageInfo)(DI_THIS_ DI_UNUSED_ header) PURE;
};
#undef INTERFACE

#define INTERFACE IDirectInput8A
DECLARE_INTERFACE_(IDirectInput8A, IUnknown)
{
    STDMETHOD(QueryInterface)(DI_THIS_ REFIID iid, void **out) PURE;
    STDMETHOD_(ULONG, AddRef)(DI_THIS) PURE;
    STDMETHOD_(ULONG, Release)(DI_THIS) PURE;
    STDMETHOD(CreateDevice)(DI_THIS_ REFGUID guid, LPDIRECTINPUTDEVICE8A *out, IUnknown *outer) PURE;
    STDMETHOD(EnumDevices)(DI_THIS_ DWORD type, LPDIENUMDEVICESCALLBACKA cb, LPVOID ref, DWORD flags) PURE;
    STDMETHOD(GetDeviceStatus)(DI_THIS_ REFGUID guid) PURE;
    STDMETHOD(RunControlPanel)(DI_THIS_ HWND owner, DWORD flags) PURE;
    STDMETHOD(Initialize)(DI_THIS_ HINSTANCE inst, DWORD version) PURE;
    STDMETHOD(FindDevice)(DI_THIS_ REFGUID cls, LPCSTR name, LPGUID out) PURE;
    STDMETHOD(EnumDevicesBySemantics)(DI_THIS_ LPCSTR user, DI_UNUSED_ fmt, DI_UNUSED_ cb, LPVOID ref, DWORD flags) PURE;
    STDMETHOD(ConfigureDevices)(DI_THIS_ DI_UNUSED_ cb, DI_UNUSED_ params, DWORD flags, LPVOID ref) PURE;
};
#undef INTERFACE

/* the C calls: (p)->lpVtbl->Method(p, ...) */
#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirectInput8_Release(p) (p)->lpVtbl->Release(p)
#define IDirectInput8_CreateDevice(p, a, b, c) (p)->lpVtbl->CreateDevice(p, a, b, c)
#define IDirectInput8_EnumDevices(p, a, b, c, d) (p)->lpVtbl->EnumDevices(p, a, b, c, d)
#define IDirectInputDevice8_Release(p) (p)->lpVtbl->Release(p)
#define IDirectInputDevice8_GetCapabilities(p, a) (p)->lpVtbl->GetCapabilities(p, a)
#define IDirectInputDevice8_EnumObjects(p, a, b, c) (p)->lpVtbl->EnumObjects(p, a, b, c)
#define IDirectInputDevice8_GetProperty(p, a, b) (p)->lpVtbl->GetProperty(p, a, b)
#define IDirectInputDevice8_SetProperty(p, a, b) (p)->lpVtbl->SetProperty(p, a, b)
#define IDirectInputDevice8_Acquire(p) (p)->lpVtbl->Acquire(p)
#define IDirectInputDevice8_Unacquire(p) (p)->lpVtbl->Unacquire(p)
#define IDirectInputDevice8_GetDeviceState(p, a, b) (p)->lpVtbl->GetDeviceState(p, a, b)
#define IDirectInputDevice8_SetDataFormat(p, a) (p)->lpVtbl->SetDataFormat(p, a)
#define IDirectInputDevice8_SetCooperativeLevel(p, a, b) (p)->lpVtbl->SetCooperativeLevel(p, a, b)
#define IDirectInputDevice8_GetObjectInfo(p, a, b, c) (p)->lpVtbl->GetObjectInfo(p, a, b, c)
#define IDirectInputDevice8_CreateEffect(p, a, b, c, d) (p)->lpVtbl->CreateEffect(p, a, b, c, d)
#define IDirectInputDevice8_Poll(p) (p)->lpVtbl->Poll(p)
#define IDirectInputDevice_Release(p) (p)->lpVtbl->Release(p)
#define IDirectInputDevice_Unacquire(p) (p)->lpVtbl->Unacquire(p)
#define IDirectInputEffect_Release(p) (p)->lpVtbl->Release(p)
#define IDirectInputEffect_SetParameters(p, a, b) (p)->lpVtbl->SetParameters(p, a, b)
#define IDirectInputEffect_Start(p, a, b) (p)->lpVtbl->Start(p, a, b)
#define IDirectInputEffect_Stop(p) (p)->lpVtbl->Stop(p)
#endif

/* the identifiers and the data format of a joystick (DIJOYSTATE2):
 * defined by the implementation (src/platform/linux/) */
extern const GUID IID_IDirectInput8A;
extern const GUID GUID_ConstantForce;
extern const GUID GUID_RampForce;
extern const GUID GUID_Square;
extern const GUID GUID_Sine;
extern const GUID GUID_Triangle;
extern const GUID GUID_Spring;
extern const GUID GUID_XAxis;
extern const GUID GUID_YAxis;
extern const DIDATAFORMAT c_dfDIJoystick;
extern const DIDATAFORMAT c_dfDIJoystick2;
#define IID_IDirectInput8 IID_IDirectInput8A

HRESULT DirectInput8Create(HINSTANCE inst, DWORD version, REFIID iid, LPVOID *out, IUnknown *outer);

#ifdef __cplusplus
}
#endif

#endif /* DFSRC_LINUX_DINPUT_H */
