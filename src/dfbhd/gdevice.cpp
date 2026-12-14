// gdevice.cpp -- GLib2's hardware object: Direct3D 8, its adapters and
// its device, the reset of the device, the log file GHW.TXT, and the
// vertex and index buffers that are filled again from the start.
// Reconstructed for dfsrc from dfbhd.exe (0x5afcd0..0x5b23c0).

#include "dfint.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <d3d8.h>
#include "glib.h"
#include "display.h"
#ifdef DFSRC_MODERN
#include "modern.h"
#endif

extern "C" IDirect3D8 *WINAPI Direct3DCreate8(UINT sdk);
const char *Ghw_FormatName(D3DFORMAT f);                        // 0x5b8a30 (gobject.cpp)
const char *Ghw_DepthModeName(int mode);                        // 0x5b8c60 (gobject.cpp)

// A combination of the formats of the display, the back buffer and the
// depth buffer that GHW::ValidateDisplayMode tests (gdevice.cpp: the
// tables of the modes 1/0x10, 2 and 3/0x20).
struct GDISPFMT {
    D3DFORMAT display;
    D3DFORMAT back;
    D3DFORMAT depth;
    int stencil;                    // its stencil bits
    int opaque;                     // 1: back is display (no alpha)
};

// A display mode of a card with a known problem (0x12345678 matches any
// value): ok 0 refuses the mode.
#define GMODE_ANY 0x12345678
struct GMODEFIX {
    int width, height, mode, ok;
};

// The cards with known problems: a vendor and a range of devices (vendor
// -1 ends the table).
struct GCARDFIX {
    DWORD vendor;
    DWORD devLo, devHi;
    GMODEFIX *modes;
};

D3DADAPTER_IDENTIFIER8 g_DriverId;      // 0xe9c5d8: of adapter m_Adapter (SetWorkarounds)
char g_TexMemLine[256];                 // 0xe9ca04
int g_LogOpen;                          // 0xe9cb04
char g_InitLine[256];                   // 0xe9cb08
D3DADAPTER_IDENTIFIER8 g_AdapterInfoId; // 0xe9cc08
char g_AdapterName[1024];               // 0xe9d864
D3DADAPTER_IDENTIFIER8 g_AdapterNameId; // 0xe9dc68
D3DADAPTER_IDENTIFIER8 g_AdapterId;     // 0xe9e098
OSVERSIONINFO g_OSVersion;              // 0xe9e4c8
D3DDEVTYPE g_DevType = D3DDEVTYPE_HAL;  // 0x65be08

// The formats that GHW::ValidateDisplayMode tests, in this order: 32-bit
// display modes (mode 3 or 0x20), 16-bit modes with 24/32-bit depth (mode
// 2), 16-bit modes with 16-bit depth (mode 1 or 0x10).
GDISPFMT g_Fmt32[12] = {                // 0x65be10
    {D3DFMT_X8R8G8B8, D3DFMT_A8R8G8B8, D3DFMT_D24S8, 8, 0},
    {D3DFMT_X8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_D24S8, 8, 1},
    {D3DFMT_X8R8G8B8, D3DFMT_A8R8G8B8, D3DFMT_D24X4S4, 4, 0},
    {D3DFMT_X8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_D24X4S4, 4, 1},
    {D3DFMT_X8R8G8B8, D3DFMT_A8R8G8B8, D3DFMT_D32, 0, 0},
    {D3DFMT_X8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_D32, 0, 1},
    {D3DFMT_X8R8G8B8, D3DFMT_A8R8G8B8, D3DFMT_D24X8, 0, 0},
    {D3DFMT_X8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_D24X8, 0, 1},
    {D3DFMT_X8R8G8B8, D3DFMT_A8R8G8B8, D3DFMT_D16, 0, 0},
    {D3DFMT_X8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_D16, 0, 1},
    {D3DFMT_X8R8G8B8, D3DFMT_A8R8G8B8, D3DFMT_D15S1, 1, 0},
    {D3DFMT_X8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_D15S1, 1, 1},
};
int g_NumFmt32 = 12;                    // 0x65bf00
int g_unk65bf04 = 0;                    // 0x65bf04
GDISPFMT g_Fmt16Deep[20] = {            // 0x65bf08
    {D3DFMT_R5G6B5, D3DFMT_R5G6B5, D3DFMT_D24S8, 8, 1},
    {D3DFMT_R5G6B5, D3DFMT_R5G6B5, D3DFMT_D24X4S4, 4, 1},
    {D3DFMT_R5G6B5, D3DFMT_R5G6B5, D3DFMT_D32, 0, 1},
    {D3DFMT_R5G6B5, D3DFMT_R5G6B5, D3DFMT_D24X8, 0, 1},
    {D3DFMT_X1R5G5B5, D3DFMT_A1R5G5B5, D3DFMT_D24S8, 8, 0},
    {D3DFMT_X1R5G5B5, D3DFMT_X1R5G5B5, D3DFMT_D24S8, 8, 1},
    {D3DFMT_X1R5G5B5, D3DFMT_A1R5G5B5, D3DFMT_D24X4S4, 4, 0},
    {D3DFMT_X1R5G5B5, D3DFMT_X1R5G5B5, D3DFMT_D24X4S4, 4, 1},
    {D3DFMT_X1R5G5B5, D3DFMT_A1R5G5B5, D3DFMT_D32, 0, 0},
    {D3DFMT_X1R5G5B5, D3DFMT_X1R5G5B5, D3DFMT_D32, 0, 1},
    {D3DFMT_X1R5G5B5, D3DFMT_A1R5G5B5, D3DFMT_D24X8, 0, 0},
    {D3DFMT_X1R5G5B5, D3DFMT_X1R5G5B5, D3DFMT_D24X8, 0, 1},
    {D3DFMT_X4R4G4B4, D3DFMT_A4R4G4B4, D3DFMT_D24S8, 8, 0},
    {D3DFMT_X4R4G4B4, D3DFMT_X4R4G4B4, D3DFMT_D24S8, 8, 1},
    {D3DFMT_X4R4G4B4, D3DFMT_A4R4G4B4, D3DFMT_D24X4S4, 4, 0},
    {D3DFMT_X4R4G4B4, D3DFMT_X4R4G4B4, D3DFMT_D24X4S4, 4, 1},
    {D3DFMT_X4R4G4B4, D3DFMT_A4R4G4B4, D3DFMT_D32, 0, 0},
    {D3DFMT_X4R4G4B4, D3DFMT_X4R4G4B4, D3DFMT_D32, 0, 1},
    {D3DFMT_X4R4G4B4, D3DFMT_A4R4G4B4, D3DFMT_D24X8, 0, 0},
    {D3DFMT_X4R4G4B4, D3DFMT_X4R4G4B4, D3DFMT_D24X8, 0, 1},
};
int g_NumFmt16Deep = 20;                // 0x65c098
int g_unk65c09c = 0;                    // 0x65c09c
GDISPFMT g_Fmt16[10] = {                // 0x65c0a0
    {D3DFMT_R5G6B5, D3DFMT_R5G6B5, D3DFMT_D16, 0, 1},
    {D3DFMT_R5G6B5, D3DFMT_R5G6B5, D3DFMT_D15S1, 1, 1},
    {D3DFMT_X1R5G5B5, D3DFMT_A1R5G5B5, D3DFMT_D16, 0, 0},
    {D3DFMT_X1R5G5B5, D3DFMT_X1R5G5B5, D3DFMT_D16, 0, 1},
    {D3DFMT_X1R5G5B5, D3DFMT_A1R5G5B5, D3DFMT_D15S1, 1, 0},
    {D3DFMT_X1R5G5B5, D3DFMT_X1R5G5B5, D3DFMT_D15S1, 1, 1},
    {D3DFMT_X4R4G4B4, D3DFMT_A4R4G4B4, D3DFMT_D16, 0, 0},
    {D3DFMT_X4R4G4B4, D3DFMT_X4R4G4B4, D3DFMT_D16, 0, 1},
    {D3DFMT_X4R4G4B4, D3DFMT_A4R4G4B4, D3DFMT_D15S1, 1, 0},
    {D3DFMT_X4R4G4B4, D3DFMT_X4R4G4B4, D3DFMT_D15S1, 1, 1},
};
int g_NumFmt16 = 10;                    // 0x65c168
int g_unk65c16c = 0;                    // 0x65c16c

// The GUIDs of the drivers (D3DADAPTER_IDENTIFIER8::DeviceIdentifier) that
// GHW::SetWorkarounds knows: four Voodoo drivers, NVIDIA drivers for the
// devices 0x20, 0x28 and 0x100..0x103, and a 3dfx driver that does not
// give the vendor of the card.
GUID g_GuidVoodoo2a = {0xd7b71cfa, 0x4342, 0x11cf, {0x7d, 0x63, 0x01, 0x20, 0xa7, 0xc2, 0xc9, 0x35}};  // 0x65c170
GUID g_GuidVoodoo2b = {0xd7b71cfa, 0x4342, 0x11cf, {0xcf, 0x67, 0x01, 0x20, 0xa6, 0xc2, 0xc9, 0x35}};  // 0x65c180
GUID g_GuidVoodoo2c = {0xd7b71cfa, 0x4342, 0x11cf, {0x7d, 0x63, 0x01, 0x20, 0xa5, 0xc2, 0xc9, 0x35}};  // 0x65c190
GUID g_GuidVoodoo2d = {0xd7b71cfa, 0x4342, 0x11cf, {0xee, 0x62, 0x01, 0x20, 0xa6, 0xc2, 0xc9, 0x35}};  // 0x65c1a0
GUID g_GuidNv20 = {0xd7b71e3e, 0x4360, 0x11cf, {0xdd, 0x73, 0x51, 0x25, 0xa6, 0xc2, 0xc9, 0x35}};  // 0x65c1b0
GUID g_GuidNv28 = {0xd7b71e3e, 0x4368, 0x11cf, {0xb0, 0x72, 0x03, 0x6a, 0xb5, 0xc2, 0xc9, 0x35}};  // 0x65c1c0
GUID g_GuidUnk1d0 = {0xd7b78e66, 0x3261, 0x11cf, {0x56, 0xe9, 0x20, 0x51, 0xa0, 0xc2, 0xc9, 0x35}};  // 0x65c1d0
GUID g_GuidUnk1e0 = {0xd7b78e66, 0x3265, 0x11cf, {0x93, 0x79, 0x15, 0xa0, 0xa0, 0xc2, 0xc9, 0x35}};  // 0x65c1e0
GUID g_GuidNv100 = {0xd7b71e3e, 0x4240, 0x11cf, {0x1f, 0x77, 0x20, 0x70, 0xbf, 0xc2, 0xcd, 0x35}};  // 0x65c1f0
GUID g_Guid3dfx = {0xd7b70ee0, 0x4340, 0x11cf, {0x7d, 0x63, 0x01, 0x20, 0xa5, 0xc2, 0xc9, 0x35}};  // 0x65c200

// The permutations that some cards must use for some blends (GHW::m_pForced).
GFORCEDPERM g_ForcedVoodoo3[] = {       // 0x65c210
    {0, 0, 0x631, 0x30},
    {-1, -1, 0xffffffff, 0xffffffff},
};
GFORCEDPERM g_ForcedVoodoo2[] = {       // 0x65c230
    {0, 0, 0x631, 0x30},
    {-1, -1, 0xffffffff, 0xffffffff},
};
GFORCEDPERM g_ForcedVoodoo2Old[] = {    // 0x65c250: the older drivers
    {0, 0, 0x631, 0x30},
    {1, 1, 0x600, 0x321000},
    {1, 1, 0x650, 0x321000},
    {-1, -1, 0xffffffff, 0xffffffff},
};
GFORCEDPERM g_ForcedRage[] = {          // 0x65c290
    {1, 0, 0x80600, 0x3011},
    {1, 0, 0x80650, 0x3011},
    {1, 0, 0x600, 0x3011},
    {1, 0, 0x650, 0x3011},
    {1, 0, 0x601, 0x3011},
    {1, 0, 0x651, 0x3011},
    {-1, -1, 0xffffffff, 0xffffffff},
};
GFORCEDPERM g_ForcedTristrip[] = {      // 0x65c300
    {0, 0, 0x251, 8},
    {0, 0, 0x231, 8},
    {-1, -1, 0xffffffff, 0xffffffff},
};

// The display modes of the cards with known problems.
GMODEFIX g_ModeFix0[] = {                 // 0x65c330
    {512, 384, GMODE_ANY, 1},
    {640, 480, GMODE_ANY, 1},
    {800, 600, GMODE_ANY, 1},
    {1024, 768, GMODE_ANY, 1},
    {1280, 1024, GMODE_ANY, 1},
    {1600, 1200, GMODE_ANY, 1},
    {-1, 0, 0, 0},
};
GMODEFIX g_ModeFix1[] = {                 // 0x65c3a0
    {512, 384, GMODE_ANY, 1},
    {640, 480, GMODE_ANY, 1},
    {800, 600, GMODE_ANY, 1},
    {1024, 768, GMODE_ANY, 1},
    {1280, 1024, GMODE_ANY, 1},
    {1600, 1200, GMODE_ANY, 1},
    {-1, 0, 0, 0},
};
GMODEFIX g_ModeFix2[] = {                 // 0x65c410
    {512, 384, GMODE_ANY, 1},
    {640, 480, GMODE_ANY, 1},
    {800, 600, GMODE_ANY, 1},
    {1024, 768, GMODE_ANY, 1},
    {-1, 0, 0, 0},
};
GMODEFIX g_ModeFix3[] = {                 // 0x65c460
    {512, 384, GMODE_ANY, 1},
    {640, 480, GMODE_ANY, 1},
    {800, 600, GMODE_ANY, 1},
    {1024, 768, GMODE_ANY, 1},
    {1280, 1024, GMODE_ANY, 0},
    {1600, 1200, GMODE_ANY, 0},
    {-1, 0, 0, 0},
};
GMODEFIX g_ModeFix4[] = {                 // 0x65c4d0
    {512, 384, GMODE_ANY, 1},
    {640, 480, GMODE_ANY, 1},
    {800, 600, GMODE_ANY, 1},
    {1024, 768, GMODE_ANY, 1},
    {1280, 1024, GMODE_ANY, 0},
    {1600, 1200, GMODE_ANY, 0},
    {-1, 0, 0, 0},
};
GMODEFIX g_ModeFix5[] = {                 // 0x65c540
    {640, 480, GMODE_ANY, 1},
    {800, 600, GMODE_ANY, 0},
    {1024, 768, GMODE_ANY, 0},
    {1280, 1024, GMODE_ANY, 0},
    {1600, 1200, GMODE_ANY, 0},
    {-1, 0, 0, 0},
};
GMODEFIX g_ModeFix6[] = {                 // 0x65c5a0
    {640, 480, GMODE_ANY, 1},
    {800, 600, GMODE_ANY, 1},
    {1024, 768, GMODE_ANY, 0},
    {1280, 1024, GMODE_ANY, 0},
    {1600, 1200, GMODE_ANY, 0},
    {-1, 0, 0, 0},
};
GMODEFIX g_ModeFix7[] = {                 // 0x65c600
    {640, 480, GMODE_ANY, 1},
    {800, 600, GMODE_ANY, 0},
    {1024, 768, GMODE_ANY, 0},
    {1280, 1024, GMODE_ANY, 0},
    {1600, 1200, GMODE_ANY, 0},
    {-1, 0, 0, 0},
};
GMODEFIX g_ModeFix8[] = {                 // 0x65c660
    {640, 480, GMODE_ANY, 1},
    {800, 600, GMODE_ANY, 1},
    {1024, 768, GMODE_ANY, 0},
    {1280, 1024, GMODE_ANY, 0},
    {1600, 1200, GMODE_ANY, 0},
    {-1, 0, 0, 0},
};
GCARDFIX g_CardFix[] = {                // 0x65c6c0
    {0x10de, 0x28, 0xa0, g_ModeFix4},
    {0x10de, 0x100, 0x103, g_ModeFix3},
    {0x10de, 0x110, 0x153, g_ModeFix2},
    {0x10de, 0x200, 0x200, g_ModeFix1},
    {0x10de, 0x250, 0x25f, g_ModeFix0},
    {0x121a, 1, 1, g_ModeFix5},
    {0x121a, 2, 2, g_ModeFix6},
    {0x121a, 3, 3, g_ModeFix7},
    {0x121a, 5, 5, g_ModeFix8},
    {0xffffffff, 0, 0, 0},
};

D3DADAPTER_IDENTIFIER8 g_CapsId;        // 0xe9bc70
char g_GhwLine[260];                    // 0xe9c09c
D3DADAPTER_IDENTIFIER8 g_ModeId;        // 0xe9c1a0: of adapter g_ModeIdAdapter
unsigned g_ModeIdAdapter;               // 0xe9c5cc
int g_ModeIdValid;                      // 0xe9c5d0

// 0x5afcd0. Makes the Direct3D object and writes its adapters to the log.
int GHW::Create()
{
    HMODULE h;
    unsigned i;
    char line[4096];

    if (m_pD3D) {
        Log("Error: GLib has already been initted\n");
        return 0xffff8000;
    }
    g_OSVersion.dwOSVersionInfoSize = sizeof(OSVERSIONINFO);
    GetVersionEx(&g_OSVersion);
    switch (g_OSVersion.dwPlatformId) {
    case VER_PLATFORM_WIN32_WINDOWS:
        if (g_OSVersion.dwMinorVersion > 0)
            m_OS = 2;
        else
            m_OS = 1;
        break;
    case VER_PLATFORM_WIN32_NT:
        if (g_OSVersion.dwMajorVersion <= 4)
            m_OS = 3;
        if (g_OSVersion.dwMajorVersion == 5) {
            if (g_OSVersion.dwMinorVersion > 0)
                m_OS = 5;
            else
                m_OS = 4;
        }
        break;
    default:
        m_OS = 0;
        break;
    }
    h = LoadLibrary("dpnhpast.dll");
    if (!h) {
        Log("Error: DirectX 8.1 not detected\n");
        return 0xffff8002;
    }
    Log("DXVersion: DirectX 8.1 detected\n");
    FreeLibrary(h);
    m_pD3D = Direct3DCreate8(D3D_SDK_VERSION);
    if (!m_pD3D) {
        Log("Error: Could not create Direct3D8 object\n");
        return 0xffff8003;
    }
    m_NumAdapters = m_pD3D->GetAdapterCount();
    for (i = 0; i < m_NumAdapters; i++) {
        m_pD3D->GetAdapterIdentifier(i, D3DENUM_NO_WHQL_LEVEL, &g_AdapterId);
        sprintf(line, "Device %ld:  %s\n", i, g_AdapterId.Description);
        Log(line);
        sprintf(line, "           %s\n", g_AdapterId.Driver);
        Log(line);
        sprintf(line, "           %ld.%ld.%ld.%ld\n",
                HIWORD(g_AdapterId.DriverVersion.HighPart),
                LOWORD(g_AdapterId.DriverVersion.HighPart),
                HIWORD(g_AdapterId.DriverVersion.LowPart),
                LOWORD(g_AdapterId.DriverVersion.LowPart));
        Log(line);
        sprintf(line, "           %04X %04X %04X\n", g_AdapterId.VendorId,
                g_AdapterId.DeviceId, g_AdapterId.SubSysId);
        Log(line);
        sprintf(line, "           %08X-%04X-%04X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X\n",
                g_AdapterId.DeviceIdentifier.Data1, g_AdapterId.DeviceIdentifier.Data2,
                g_AdapterId.DeviceIdentifier.Data3, g_AdapterId.DeviceIdentifier.Data4[0],
                g_AdapterId.DeviceIdentifier.Data4[1], g_AdapterId.DeviceIdentifier.Data4[2],
                g_AdapterId.DeviceIdentifier.Data4[3], g_AdapterId.DeviceIdentifier.Data4[4],
                g_AdapterId.DeviceIdentifier.Data4[5], g_AdapterId.DeviceIdentifier.Data4[6],
                g_AdapterId.DeviceIdentifier.Data4[7]);
        Log(line);
    }
    Log("<BREAK>");
    return 0;
}

// 0x5aff60
int GHW::Release()
{
    if (!m_pD3D)
        return 0xffff8001;
    do
        ;
    while (m_pD3D->Release());
    m_pD3D = 0;
    return 0;
}

// 0x5aff80
unsigned GHW::GetAdapterCount()
{
    return m_NumAdapters;
}

// 0x5aff90
const char *GHW::GetAdapterName(unsigned n)
{
    if (!m_pD3D)
        return 0;
    if (n >= m_NumAdapters)
        return 0;
    m_pD3D->GetAdapterIdentifier(n, D3DENUM_NO_WHQL_LEVEL, &g_AdapterNameId);
    g_AdapterName[0] = 0;
    sprintf(g_AdapterName, "%s", g_AdapterNameId.Description);
    return g_AdapterName;
}

// 0x5affe0. The GUID of an adapter.
int GHW::GetAdapterInfo(unsigned n, void *guid)
{
    if (!m_pD3D)
        return 0xffff8001;
    if (n >= m_NumAdapters)
        return 0xffff0100;
    if (!guid)
        return 0xffff0100;
    m_pD3D->GetAdapterIdentifier(n, D3DENUM_NO_WHQL_LEVEL, &g_AdapterInfoId);
    *(GUID *)guid = g_AdapterInfoId.DeviceIdentifier;
    return 0;
}

// 0x5b0050. Makes the device: the window (windowed: the depth of the
// desktop is the mode), the first combination of formats of the mode that
// the adapter takes (else the next smaller mode), the multisampling, the
// swap effect, then the workarounds of the card and the log of its caps.
// a is not used; depth 0 is "NoZ" in the log. The test of the adapter
// takes adapter == m_NumAdapters (see RETAIL_BUGS.md).
// near: registers (retail keeps the adapter in ebp, the count in ebx and
// the index on the stack).
int GHW::Init(DFINT a, HWND hwnd, int adapter, int width, int height, int depth,
              int windowed, int mode, int aa)
{
    char line[1024];
    D3DCAPS8 dc;
    GHWCAPS caps;
    GDISPFMT *tbl;
    GDISPFMT *f;
    const char *win;
    const char *z;
    HDC dc2;
    HRESULT hr;
    int n, i, sel, modes;

    if (m_pDevice)
        return 0xffff8000;
    if (!m_pD3D)
        return 0xffff8003;
#ifdef DFSRC_MODERN
    if ((unsigned)adapter >= m_NumAdapters)     // retail: > (RETAIL_BUGS.md)
#else
    if ((unsigned)adapter > m_NumAdapters)
#endif
        return 0xffff0100;
    if (windowed) {
        dc2 = GetDC(hwnd);
        mode = GetDeviceCaps(dc2, BITSPIXEL);
        ReleaseDC(hwnd, dc2);
        win = "Windowed";
    } else {
        win = "Fullscreen";
    }
    z = depth ? "Z" : "NoZ";
    sprintf(g_InitLine, "CreateDevice:  device:%ld   %ldx%ld  %s  %s  %s  aa%ld\n", adapter,
            width, height, z, win, Ghw_DepthModeName(mode), aa);
    Log(g_InitLine);
    if (aa == 1)
        aa = 0;
    memset(&dc, 0, sizeof(dc));
    m_pD3D->GetDeviceCaps(adapter, g_DevType, &dc);
    if (!(dc.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) && (unsigned)width > 1024 && !windowed)
        return -1;
    for (;;) {
        if (mode == 1 || mode == 0x10) {
            tbl = g_Fmt16;
            n = g_NumFmt16;
        } else if (mode == 2) {
            tbl = g_Fmt16Deep;
            n = g_NumFmt16Deep;
        } else if (mode == 3 || mode == 0x20) {
            tbl = g_Fmt32;
            n = g_NumFmt32;
        } else {
            return 0xffff0100;
        }
        sel = -1;
        for (i = 0; i < n; i++) {
            f = &tbl[i];
            if (windowed && !f->opaque)
                continue;
            sprintf(g_InitLine, "Testing display format:   %s  %s  %s\n",
                    Ghw_FormatName(f->display), Ghw_FormatName(f->back),
                    Ghw_FormatName(f->depth));
            Log(g_InitLine);
            if (m_pD3D->CheckDeviceType(adapter, g_DevType, f->display, f->back, windowed) >= 0
                && m_pD3D->CheckDeviceFormat(adapter, g_DevType, f->display, D3DUSAGE_DEPTHSTENCIL,
                                             D3DRTYPE_SURFACE, f->depth) >= 0
                && m_pD3D->CheckDepthStencilMatch(adapter, g_DevType, f->display, f->back,
                                                  f->depth) >= 0) {
                sel = i;
                break;
            }
        }
        if (sel != -1)
            break;
        switch (mode) {
        case 3:
        case 0x20:
            mode = 2;
            break;
        case 2:
            mode = 1;
            break;
        case 1:
        case 0x10:
            Log("Unable to find any valid display combinations\n");
            return -1;
        }
    }
    Log("Found valid display combination\n");
    memset(&m_pp, 0, sizeof(m_pp));
    f = &tbl[sel];
    m_pp.BackBufferWidth = width;
    m_pp.BackBufferHeight = height;
    m_pp.BackBufferFormat = f->back;
    m_pp.BackBufferCount = 1;
    m_pp.hDeviceWindow = hwnd;
    m_pp.Windowed = windowed;
    m_pp.EnableAutoDepthStencil = TRUE;
    m_pp.AutoDepthStencilFormat = f->depth;
    CheckAAModes(&modes);
    if (modes)
        modes |= 2;
    if (modes & (1 << aa))
        m_pp.MultiSampleType = (D3DMULTISAMPLE_TYPE)aa;
    else
        m_pp.MultiSampleType = D3DMULTISAMPLE_NONE;
    if (windowed) {
        if (!m_pp.MultiSampleType)
            m_pp.SwapEffect = D3DSWAPEFFECT_COPY;
        else
            m_pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    } else {
        m_pp.SwapEffect = D3DSWAPEFFECT_FLIP;
        m_pp.FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
        m_pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    }
#ifdef DFSRC_MODERN
    // VSync of modern.ini (timing.c): retail presents at once. A window
    // with antialiasing has the swap effect DISCARD, which cannot wait.
    if (timing_VSync()) {
        if (!windowed)
            m_pp.FullScreen_PresentationInterval = D3DPRESENT_INTERVAL_ONE;
        else if (m_pp.SwapEffect == D3DSWAPEFFECT_COPY)
            m_pp.SwapEffect = D3DSWAPEFFECT_COPY_VSYNC;
    }
#endif
    hr = m_pD3D->CreateDevice(adapter, g_DevType, hwnd, D3DCREATE_MIXED_VERTEXPROCESSING,
                              &m_pp, &m_pDevice);
    if (hr < 0) {
        hr = m_pD3D->CreateDevice(adapter, g_DevType, hwnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING,
                                  &m_pp, &m_pDevice);
        if (hr < 0) {
            sprintf(g_InitLine, "Failed to initialize...  (%8X)\n", hr);
            Log(g_InitLine);
            return -1;
        }
    }
    if (!m_pDevice) {
        sprintf(g_InitLine, "Initialize returned NULL device...  (%8X)\n", hr);
        Log(g_InitLine);
        return -1;
    }
    m_Adapter = adapter;
    m_bColor32 = 1;
    m_Dirty = 1;
    m_150 = 4;
    m_bStencil = f->stencil;
    m_3c = f->display;
    m_40 = f->depth;
    SetWorkarounds();
    GetCaps(&caps, m_Adapter);
    if (m_Whql)
        Log("Driver:   WHQL certified\n");
    else
        Log("Driver:   non-WHQL certified\n");
    if (caps.streams)
        Log("Driver:   DX8 level\n");
    else if (caps.devCaps15)
        Log("Driver:   DX7 level\n");
    else if (caps.devCaps13)
        Log("Driver:   DX6 level\n");
    sprintf(line, "Supports: T&L:%s  HWVS:%s  HWPS:%s  PALSKIN:%s\n",
            caps.rangeFog ? "YES" : "NO", caps.vshaders ? "YES" : "NO",
            caps.pshaders ? "YES" : "NO", caps.blend ? "YES" : "NO");
    Log(line);
    Log("<BREAK>");
    return 0;
}

// 0x5b06b0. Before a reset: the game, the fonts, the render targets and
// the cube textures let go of what the device holds.
void GHW::Restore()
{
    if (m_pfnLost)
        m_pfnLost();
    GFont::RestoreAll();
    GTarget::LoseAll();
    GEnvCube::LoseAll();
}

// 0x5b06d0
int GHW::Reset()
{
    if (m_pDevice) {
        Log("Resetting device....\n");
        Restore();
        if (m_pDevice->Reset(&m_pp) == D3D_OK) {
            m_pDevice->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, FALSE);
            GEnvCube::RestoreAll();
            GTarget::RestoreAll();
            GFont::RestoreAll();
            GMaterial_ResetStates();
            if (m_pfnRestored)
                m_pfnRestored();
            return 0;
        }
    }
    return -1;
}

// 0x5b0750
int GHW::Shutdown()
{
    Log("Destroying device....\n");
    if (m_pDevice) {
        m_pDevice->Release();
        m_pDevice = 0;
    }
    return 0;
}

// The line of GHW::Log: retail saves the register of msg after the tests
// of the file, as for an inline function. The GUID branch goes to the
// fclose with a goto: VC6 makes a copy of the tail there, and does not
// merge the stack adjustments of fprintf and fclose.
inline int LogLine(FILE *f, const char *msg, GUID &m_Guid)
{
    if (!_stricmp(msg, "<GUID>")) {
        fprintf(f, "GUID:       %08X-%04X-%04X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X\n",
                m_Guid.Data1, m_Guid.Data2, m_Guid.Data3, m_Guid.Data4[0],
                m_Guid.Data4[1], m_Guid.Data4[2], m_Guid.Data4[3], m_Guid.Data4[4],
                m_Guid.Data4[5], m_Guid.Data4[6], m_Guid.Data4[7]);
        goto done;
    }
    if (!_stricmp(msg, "<BREAK>"))
        fprintf(f, "----------------------------------------------------------------\n");
    else
        fprintf(f, msg);
done:
    fclose(f);
    return 0;
}

// 0x5b0780.
// Adds a line to GHW.TXT; the first call writes its header.
// "<GUID>" writes the GUID of the adapter, "<BREAK>" a line of dashes.
int GHW::Log(const char *msg)
{
    FILE *f;
    SYSTEMTIME t;

    if (!g_LogOpen) {
        f = fopen("ghw.txt", "wt+");
        if (!f)
            return 0;
        GetLocalTime(&t);
        fprintf(f, "----------------------------------------------------------------\n");
        fprintf(f, "GHW.TXT - LOG FILE - %i/%i/%i, %i:%02i:%02i\n", t.wMonth, t.wDay,
                t.wYear, t.wHour, t.wMinute, t.wSecond);
        fprintf(f, "----------------------------------------------------------------\n");
        fprintf(f, "GLib2 Release Version\n");
        fprintf(f, "----------------------------------------------------------------\n");
        fprintf(f, "OS:        ");
        switch (m_OS) {
        case 1:
            fprintf(f, "Windows95\n");
            break;
        case 2:
            fprintf(f, "Windows98\n");
            break;
        case 3:
            fprintf(f, "WindowsNT\n");
            break;
        case 4:
            fprintf(f, "Windows2000\n");
            break;
        case 5:
            fprintf(f, "WindowsXP\n");
            break;
        default:
            fprintf(f, "OS_Other\n");
            break;
        }
        LogSysInfo(f);
        fprintf(f, "----------------------------------------------------------------\n");
        g_LogOpen = 1;
    } else {
        f = fopen("ghw.txt", "a");
    }
    if (f)
        return LogLine(f, msg, m_Guid);
    return 0;
}

// 0x5b09a0. Not inline: GTexture::InitFromMemory calls it.
int GHW::GetTexOption()
{
    return m_TexOption;
}

// Two GUIDs are the same: the four dwords (objbase.h's operator== is a
// memcmp).
inline int GuidEqual(const GUID &a, const GUID &b)
{
    return ((const long *)&a)[0] == ((const long *)&b)[0]
        && ((const long *)&a)[1] == ((const long *)&b)[1]
        && ((const long *)&a)[2] == ((const long *)&b)[2]
        && ((const long *)&a)[3] == ((const long *)&b)[3];
}

// 0x5b09b0. Finds the texture memory, the DXT3 textures and the driver
// of the adapter of the device (g_DriverId), then sets the workarounds
// of the known cards and drivers (by vendor, device and driver build).
// The code after the early return -1 is a __forceinline function (VC6
// does not inline it with `inline` only): then VC6 saves ebp after the
// return, as retail does (found on the editor's copy, dfbhdmed 0x489b20).
static __forceinline int SetWorkaroundsTail(GHW *g)
{
    DWORD vendor, device, subsys;
    WORD build;

    vendor = g_DriverId.VendorId;
    device = g_DriverId.DeviceId;
    subsys = g_DriverId.SubSysId;
    build = (WORD)g_DriverId.DriverVersion.LowPart;
    g->m_Whql = g_DriverId.WHQLLevel != 0;
    g->m_Guid = g_DriverId.DeviceIdentifier;
    g->m_pModeFix = 0;
    if (GuidEqual(g->m_Guid, g_Guid3dfx)) {
        vendor = 0x121a;
        device = 2;
    }
    if (vendor == 0x12d2) {
    } else if (vendor == 0x10de) {
        g->Log("VENDOR_NVIDIA\n");
        if (build < 0x28a) {
            g->m_90 = 1;
            g->Log("Multilight workaround enabled\n");
        }
        if (build >= 4000 && build <= 0x10cb) {
            g->m_94 = 1;
            g->Log("Multipass workaround enabled\n");
        }
        switch (device) {
        case 0x20:
            if (GuidEqual(g_DriverId.DeviceIdentifier, g_GuidNv20))
                g->m_MaxTexSize = 0x100;
            break;
        case 0x28:
            if (GuidEqual(g_DriverId.DeviceIdentifier, g_GuidNv28)) {
                g->m_80 = 0;
                g->m_84 = 0;
            }
            break;
        case 0x100:
        case 0x101:
        case 0x103:
            if (GuidEqual(g_DriverId.DeviceIdentifier, g_GuidNv100)) {
                g->m_MaxTexSize = 0x100;
                g->Log("Texsize workaround enabled\n");
            }
            g->m_88 = 1;
            g->m_pModeFix = g_ModeFix3;
            break;
        case 0x150:
        case 0x151:
        case 0x152:
        case 0x153:
            g->m_pModeFix = g_ModeFix2;
            break;
        case 0x110:
        case 0x111:
        case 0x113:
            g->Log("StaticVB workaround enabled\n");
            g->m_8c = 1;
            break;
        case 0x200:
            g->m_pModeFix = g_ModeFix1;
            return 0;
        case 0x250: case 0x251: case 0x252: case 0x253:
        case 0x254: case 0x255: case 0x256: case 0x257:
        case 0x258: case 0x259: case 0x25a: case 0x25b:
        case 0x25c: case 0x25d: case 0x25e: case 0x25f:
            g->m_a0 = 1;
            break;
        }
        if (device >= 0x300)
            g->m_a4 = 1;
    } else if (vendor == 0x121a) {
        g->Log("VENDOR_3DFX\n");
        g->m_MaxTexSize = 0x100;
        g->m_b16Bit = 1;
        g->m_ForceStates = 1;
        switch (device) {
        case 1:
        case 3:
            g->m_NoStageOps = 1;
            g->m_6c = 1;
            break;
        case 2:
            g->m_pForced = g_ForcedVoodoo2;
            if (GuidEqual(g_DriverId.DeviceIdentifier, g_GuidVoodoo2a)
                || GuidEqual(g_DriverId.DeviceIdentifier, g_GuidVoodoo2b)
                || GuidEqual(g_DriverId.DeviceIdentifier, g_GuidVoodoo2c)
                || GuidEqual(g_DriverId.DeviceIdentifier, g_GuidVoodoo2d))
                g->m_pForced = g_ForcedVoodoo2Old;
            g->m_NoStageOps = 1;
            g->m_6c = 1;
            break;
        case 5:
            g->Log("VOODOO3\n");
            g->m_70 = 1;
            g->m_pForced = g_ForcedVoodoo3;
            g->m_NoStageOps = 1;
            g->m_6c = 1;
            break;
        }
    } else if (vendor == 0x1142) {
        g->m_NoStageOps = 1;
    } else if (vendor == 0x10d9) {
        g->m_NoStageOps = 1;
    } else if (vendor == 0x3d3d) {
    } else if (vendor == 0x104c) {
        g->Log("VENDOR_DIAMOND\n");
    } else if (vendor == 0x8086) {
        g->Log("VENDOR_INTEL\n");
        switch (device) {
        case 0x7800:
            if (subsys == 0x1001092)
                break;
        case 0x7121:
        case 0x7125:
            g->m_70 = 1;
            break;
        }
    } else if (vendor == 0x1163) {
        g->Log("VENDOR_DIAMOND\n");
    } else if (vendor == 0x102b) {
        g->Log("VENDOR_MATROX\n");
    } else if (vendor == 0x1002) {
        g->Log("VENDOR_ATI\n");
        switch (device) {
        case 0x4742:
            g->m_pForced = g_ForcedRage;
            g->m_NoStageOps = 1;
            break;
        case 0x4c42:
        case 0x4c49:
        case 0x4c4d:
        case 0x4c50:
        case 0x4c52:
            g->m_pForced = g_ForcedTristrip;
            g->Log("Tristrip workaround enabled\n");
            g->m_74 = 1;
            break;
        case 0x514c:
        case 0x514e:
        case 0x514f:
            g->m_a8 = 1;
            break;
        }
    } else if (vendor == 0x3d) {
        g->Log("VENDOR_REAL3D\n");
    } else if (vendor == 0x110b) {
        g->Log("VENDOR_LEADTEK\n");
    } else if (vendor == 0x105d) {
        g->Log("VENDOR_NUMBER9\n");
    }
    return 0;
}

int GHW::SetWorkarounds()
{
    m_b0 = m_pDevice->GetAvailableTextureMem();
    sprintf(g_TexMemLine, "Approx Tex Mem: %5.1fMb\n", (unsigned)m_b0 * (1.0f / 1048576.0f));
    Log(g_TexMemLine);
    memset(&m_Whql, 0, 0x50);
    m_TexOption = m_pD3D->CheckDeviceFormat(m_Adapter, g_DevType, (D3DFORMAT)m_3c, 0,
                                            D3DRTYPE_TEXTURE, D3DFMT_DXT3) >= 0;
    m_80 = 0.1f;
    m_84 = 0.1f;
    if (m_pD3D->GetAdapterIdentifier(m_Adapter, 0, &g_DriverId) < 0)
        return -1;
    return SetWorkaroundsTail(this);
}

// 0x5b1180. Tests a display mode of an adapter: the cards with known
// problems refuse some sizes, then the first combination of formats of
// the mode that the device takes. 0, 0xffff800f (no entry of the card
// allows it), -1 (no format), 0xffff0100 (an unknown mode). The first line
// is made but not written to the log.
// near: only the target of the jump of a refused mode (retail: the first
// "return -1" block, ours: the last one).
int GHW::ValidateDisplayMode(unsigned adapter, int width, int height, int mode)
{
    GCARDFIX *fix;
    int found;
    GDISPFMT *f;
    GMODEFIX *m;
    int sel;
    int n;
    int i;

    found = 0;
    if (!g_ModeIdValid || g_ModeIdAdapter != adapter) {
        if (FAILED(m_pD3D->GetAdapterIdentifier(adapter, D3DENUM_NO_WHQL_LEVEL, &g_ModeId)))
            return -1;
        g_ModeIdValid = 1;
        g_ModeIdAdapter = adapter;
    }
    sprintf(g_GhwLine, "ValidateDisplayMode:  device:%ld   %ldx%ld  %s\n", adapter, width,
            height, Ghw_DepthModeName(mode));
#ifdef DFSRC_MODERN
    Log(g_GhwLine);     // retail does not send the line (RETAIL_BUGS.md)
#endif
    for (fix = g_CardFix; fix->vendor != 0xffffffff; fix++) {
        if (g_ModeId.VendorId == fix->vendor && g_ModeId.DeviceId >= fix->devLo
            && g_ModeId.DeviceId <= fix->devHi) {
            m = fix->modes;
            if (m) {
                for (; m->width != -1; m++) {
                    if ((m->width == GMODE_ANY || m->width == width)
                        && (m->height == GMODE_ANY || m->height == height)
                        && (m->mode == GMODE_ANY || m->mode == mode)) {
                        if (m->ok)
                            found = 1;
                        if (!m->ok)
                            return -1;
                    }
                }
            }
            break;
        }
    }
    if (mode == 1 || mode == 0x10) {
        f = g_Fmt16;
        n = g_NumFmt16;
    } else if (mode == 2) {
        f = g_Fmt16Deep;
        n = g_NumFmt16Deep;
    } else if (mode == 3 || mode == 0x20) {
        f = g_Fmt32;
        n = g_NumFmt32;
    } else {
        return 0xffff0100;
    }
    sel = -1;
    for (i = 0; i < n; i++) {
        sprintf(g_GhwLine, "Testing display format:   %s  %s  %s\n", Ghw_FormatName(f[i].display),
                Ghw_FormatName(f[i].back), Ghw_FormatName(f[i].depth));
        Log(g_GhwLine);
        if (SUCCEEDED(m_pD3D->CheckDeviceType(adapter, g_DevType, f[i].display, f[i].back, FALSE))
            && SUCCEEDED(m_pD3D->CheckDeviceFormat(adapter, g_DevType, f[i].display,
                                                   D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_SURFACE,
                                                   f[i].depth))
            && SUCCEEDED(m_pD3D->CheckDepthStencilMatch(adapter, g_DevType, f[i].display,
                                                        f[i].back, f[i].depth))) {
            sel = i;
            break;
        }
    }
    if (sel == -1)
        return -1;
    else
    {
    return found ? 0 : 0xffff800f;
    }
}

// The sample counts 2..16 of multisampling that the device takes (bit n),
// for the format and the window of the device (inline in GetCaps).
inline void GHW::CheckAAModes(int *modes)
{
    BOOL windowed;
    D3DFORMAT fmt;
    unsigned i;
    HRESULT hr;

    windowed = m_pp.Windowed;
    fmt = m_pp.BackBufferFormat;
    *modes = 0;
    if (m_pD3D) {
        for (i = 2; i <= 16; i++) {
            hr = m_pD3D->CheckDeviceMultiSampleType(m_Adapter, g_DevType, fmt, windowed,
                                                    (D3DMULTISAMPLE_TYPE)i);
            if (hr == D3D_OK)
                *modes |= 1 << i;
            else if (hr != D3DERR_NOTAVAILABLE)
                Log("Error checking AA modes.\n");
        }
    } else {
        Log("m_pD3D not yet created in CheckAAModes\n");
    }
}

// 0x5b13e0. The capabilities of an adapter for the game (GHWCAPS).
int GHW::GetCaps(GHWCAPS *caps, unsigned adapter)
{
    D3DCAPS8 dc;
    int aa;

    memset(caps, 0, sizeof(GHWCAPS));
#ifdef DFSRC_MODERN
    if (adapter >= m_NumAdapters)               // retail: > (RETAIL_BUGS.md)
#else
    if (adapter > m_NumAdapters)
#endif
        return 0xffff0100;
    memset(&dc, 0, sizeof(dc));
    m_pD3D->GetDeviceCaps(adapter, g_DevType, &dc);
    caps->m_00 = 1;
    caps->m_04 = 1;
    if (dc.MaxTextureWidth)
        caps->maxTexWidth = dc.MaxTextureWidth;
    else
        caps->maxTexWidth = 0x100;
    if (dc.MaxTextureHeight)
        caps->maxTexHeight = dc.MaxTextureHeight;
    else
        caps->maxTexHeight = 0x100;
    if (dc.MaxTextureAspectRatio)
        caps->maxAspect = dc.MaxTextureAspectRatio;
    else
        caps->maxAspect = 8;
    if (dc.MaxSimultaneousTextures)
        caps->filter = dc.MaxSimultaneousTextures;
    else
        caps->filter = 1;
    caps->stageOps = (dc.TextureOpCaps & (D3DTEXOPCAPS_DISABLE | D3DTEXOPCAPS_SELECTARG2)) != 0;
    if (m_NoStageOps)
        caps->stageOps = 0;
    caps->devCaps1000 = dc.DevCaps & 0x1000;
    caps->m_20 = m_b0;
    if (m_MaxTexSize) {
        if (m_MaxTexSize < caps->maxTexWidth)
            caps->maxTexWidth = m_MaxTexSize;
        if (m_MaxTexSize < caps->maxTexHeight)
            caps->maxTexHeight = m_MaxTexSize;
    }
    caps->cubeMap = (dc.TextureCaps >> 11) & 1;
    caps->volumeMap = (dc.TextureCaps >> 13) & 1;
    caps->m_2c = 1;
    caps->win2k = m_OS == 4;
    caps->devCaps10 = (dc.DevCaps >> 10) & 1;
    caps->devCaps13 = (dc.DevCaps >> 13) & 1;
    caps->devCaps15 = (dc.DevCaps >> 15) & 1;
    caps->streams = dc.MaxStreams != 0;
    caps->pshaders = (dc.PixelShaderVersion & 0xffff) != 0;
    caps->vshaders = (dc.VertexShaderVersion & 0xffff) != 0;
    if (!caps->pshaders)
        caps->vshaders = 0;
    caps->blend = dc.MaxVertexBlendMatrixIndex > 0 && dc.MaxVertexBlendMatrices >= 0x18 ? 1 : 0;
    if (!dc.MaxVertexShaderConst)
        caps->vshaders = 0;
    caps->rangeFog = (dc.DevCaps >> 16) & 1;
    caps->caps2Bit17 = (dc.Caps2 >> 17) & 1;
    if (m_88)
        caps->m_58 = 0;
    else
        caps->m_58 = 1;
    if (m_8c)
        caps->m_64 = 0;
    else
        caps->m_64 = 1;
    if (m_90)
        caps->m_68 = 1;
    else
        caps->m_68 = 0;
    if (m_94)
        caps->m_6c = 1;
    else
        caps->m_6c = 0;
    if (m_a0)
        caps->m_70 = 1;
    else
        caps->m_70 = 0;
    if (m_a4)
        caps->m_74 = 1;
    else
        caps->m_74 = 0;
    if (m_a8)
        caps->m_78 = 1;
    else
        caps->m_78 = 0;
    caps->tableFog = (dc.RasterCaps >> 8) & 1;
    caps->rasterBit20 = (dc.RasterCaps >> 20) & 1;
    if (adapter == m_Adapter && m_pDevice) {
        CheckAAModes(&aa);
        if (aa)
            aa |= 2;
        caps->aaModes = aa;
    }
    if (m_pDevice && adapter == m_Adapter) {
        caps->whql = m_Whql;
        return 0;
    }
    if (SUCCEEDED(m_pD3D->GetAdapterIdentifier(adapter, 0, &g_CapsId)))
        caps->whql = g_CapsId.WHQLLevel != 0;
    return 0;
}

// 0x5b1730
void GHW::GetCurrentCaps(GHWCAPS *caps)
{
    GetCaps(caps, m_Adapter);
}

// The render states that Flush sets: the wanted ones from +0xc0, the
// ones that the device has from +0x104 (the same 17 dwords).
#define GHW_CUR(i) (((int *)m_104)[i])

// 0x5b1750. Gives the device the render states and the texture stage
// states that changed since the last flush (all of them when m_Dirty is
// set): the depth write and the depth function, the alpha test, the fog, the
// specular light, the filters and the addresses of the four stages, the
// texture factor, the cull mode, the stencil mode (with a stencil
// buffer) and the fog colour.
// near: registers: in the four blocks of m_TexClamp retail reads the
// member into ebp (the register of f) and compares it there; ours reads
// it into eax. Tried: f = m_TexClamp[i] before the test (also in the
// test, and with a second local), `? 2 : 1`, `!!x + 1`, an if/else, an
// inline function for the three calls.
int GHW::Flush()
{
    int f;

    if (m_c0 != GHW_CUR(0) || m_Dirty)
        m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, m_c0 != 0);
    if (m_c4 != GHW_CUR(1) || m_Dirty)
        m_pDevice->SetRenderState(D3DRS_ZFUNC, m_c4 ? m_150 : D3DCMP_ALWAYS);
    if (m_cc != GHW_CUR(3) || m_Dirty)
        m_pDevice->SetRenderState(D3DRS_FOGENABLE, m_cc != 0);
    if (m_c8 != GHW_CUR(2) || m_Dirty)
        m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE, m_c8 != 0);
    if (m_d0 != GHW_CUR(4) || m_Dirty)
        m_pDevice->SetRenderState(D3DRS_SPECULARENABLE, m_d0 != 0);
    if (m_f4 != GHW_CUR(13) || m_Dirty)
        m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, m_f4);
    if (m_bReady != GHW_CUR(16) || m_Dirty)
        m_pDevice->SetRenderState(D3DRS_CULLMODE, m_bReady);
    if (m_TexClamp[0] != GHW_CUR(5) || m_Dirty) {
        f = (m_TexClamp[0] != 0) + 1;
#ifdef DFSRC_MODERN
        display_SetFilter(m_pDevice, 0, f);   /* the anisotropic filter */
#else
        m_pDevice->SetTextureStageState(0, D3DTSS_MINFILTER, f);
        m_pDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, f);
        m_pDevice->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTEXF_POINT);
#endif
    }
    if (m_TexClamp[1] != GHW_CUR(6) || m_Dirty) {
        f = (m_TexClamp[1] != 0) + 1;
#ifdef DFSRC_MODERN
        display_SetFilter(m_pDevice, 1, f);   /* the anisotropic filter */
#else
        m_pDevice->SetTextureStageState(1, D3DTSS_MINFILTER, f);
        m_pDevice->SetTextureStageState(1, D3DTSS_MAGFILTER, f);
        m_pDevice->SetTextureStageState(1, D3DTSS_MIPFILTER, D3DTEXF_POINT);
#endif
    }
    if (m_TexClamp[2] != GHW_CUR(7) || m_Dirty) {
        f = (m_TexClamp[2] != 0) + 1;
#ifdef DFSRC_MODERN
        display_SetFilter(m_pDevice, 2, f);   /* the anisotropic filter */
#else
        m_pDevice->SetTextureStageState(2, D3DTSS_MINFILTER, f);
        m_pDevice->SetTextureStageState(2, D3DTSS_MAGFILTER, f);
        m_pDevice->SetTextureStageState(2, D3DTSS_MIPFILTER, D3DTEXF_POINT);
#endif
    }
    if (m_TexClamp[3] != GHW_CUR(8) || m_Dirty) {
        f = (m_TexClamp[3] != 0) + 1;
#ifdef DFSRC_MODERN
        display_SetFilter(m_pDevice, 3, f);   /* the anisotropic filter */
#else
        m_pDevice->SetTextureStageState(3, D3DTSS_MINFILTER, f);
        m_pDevice->SetTextureStageState(3, D3DTSS_MAGFILTER, f);
        m_pDevice->SetTextureStageState(3, D3DTSS_MIPFILTER, D3DTEXF_POINT);
#endif
    }
    if (m_TexFlag1[0] != GHW_CUR(9) || m_Dirty) {
        f = m_TexFlag1[0] ? D3DTADDRESS_CLAMP : D3DTADDRESS_WRAP;
        m_pDevice->SetTextureStageState(0, D3DTSS_ADDRESSU, f);
        m_pDevice->SetTextureStageState(0, D3DTSS_ADDRESSV, f);
        m_pDevice->SetTextureStageState(0, D3DTSS_ADDRESSW, f);
    }
    if (m_TexFlag1[1] != GHW_CUR(10) || m_Dirty) {
        f = m_TexFlag1[1] ? D3DTADDRESS_CLAMP : D3DTADDRESS_WRAP;
        m_pDevice->SetTextureStageState(1, D3DTSS_ADDRESSU, f);
        m_pDevice->SetTextureStageState(1, D3DTSS_ADDRESSV, f);
        m_pDevice->SetTextureStageState(1, D3DTSS_ADDRESSW, f);
    }
    if (m_TexFlag1[2] != GHW_CUR(11) || m_Dirty) {
        f = m_TexFlag1[2] ? D3DTADDRESS_CLAMP : D3DTADDRESS_WRAP;
        m_pDevice->SetTextureStageState(2, D3DTSS_ADDRESSU, f);
        m_pDevice->SetTextureStageState(2, D3DTSS_ADDRESSV, f);
        m_pDevice->SetTextureStageState(2, D3DTSS_ADDRESSW, f);
    }
    if (m_TexFlag1[3] != GHW_CUR(12) || m_Dirty) {
        f = m_TexFlag1[3] ? D3DTADDRESS_CLAMP : D3DTADDRESS_WRAP;
        m_pDevice->SetTextureStageState(3, D3DTSS_ADDRESSU, f);
        m_pDevice->SetTextureStageState(3, D3DTSS_ADDRESSV, f);
        m_pDevice->SetTextureStageState(3, D3DTSS_ADDRESSW, f);
    }
    if ((m_InClear != GHW_CUR(14) || m_Dirty) && m_bStencil) {
        switch (m_InClear) {
        case 0:
            m_pDevice->SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
            m_pDevice->SetRenderState(D3DRS_STENCILREF, 0);
            m_pDevice->SetRenderState(D3DRS_STENCILMASK, 0xffffffff);
            m_pDevice->SetRenderState(D3DRS_STENCILWRITEMASK, 0xffffffff);
            m_pDevice->SetRenderState(D3DRS_STENCILFAIL, D3DSTENCILOP_KEEP);
            m_pDevice->SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
            break;
        case 1:
            m_pDevice->SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
            m_pDevice->SetRenderState(D3DRS_STENCILREF, 0);
            m_pDevice->SetRenderState(D3DRS_STENCILMASK, 0xffffffff);
            m_pDevice->SetRenderState(D3DRS_STENCILFAIL, D3DSTENCILOP_REPLACE);
            m_pDevice->SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_REPLACE);
            break;
        case 2:
            m_pDevice->SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
            m_pDevice->SetRenderState(D3DRS_STENCILREF, 0);
            m_pDevice->SetRenderState(D3DRS_STENCILMASK, 0xffffffff);
            m_pDevice->SetRenderState(D3DRS_STENCILFAIL, D3DSTENCILOP_INCRSAT);
            m_pDevice->SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_INCRSAT);
            break;
        case 3:
            m_pDevice->SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
            m_pDevice->SetRenderState(D3DRS_STENCILREF, 0);
            m_pDevice->SetRenderState(D3DRS_STENCILMASK, 0xffffffff);
            m_pDevice->SetRenderState(D3DRS_STENCILFAIL, D3DSTENCILOP_DECRSAT);
            m_pDevice->SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_DECRSAT);
            break;
        case 4:
            m_pDevice->SetRenderState(D3DRS_STENCILFUNC, D3DCMP_LESS);
            m_pDevice->SetRenderState(D3DRS_STENCILREF, 0);
            m_pDevice->SetRenderState(D3DRS_STENCILMASK, 0xffffffff);
            m_pDevice->SetRenderState(D3DRS_STENCILFAIL, D3DSTENCILOP_REPLACE);
            m_pDevice->SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_REPLACE);
            break;
        case 5:
            m_pDevice->SetRenderState(D3DRS_STENCILFUNC, D3DCMP_LESS);
            m_pDevice->SetRenderState(D3DRS_STENCILREF, 0);
            m_pDevice->SetRenderState(D3DRS_STENCILMASK, 0xffffffff);
            m_pDevice->SetRenderState(D3DRS_STENCILFAIL, D3DSTENCILOP_KEEP);
            m_pDevice->SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
            break;
        }
    }
    if (m_ClearColor != GHW_CUR(15) || m_Dirty)
        m_pDevice->SetRenderState(D3DRS_FOGCOLOR, m_ClearColor);
    memcpy(m_104, &m_c0, 0x44);
    m_Dirty = 0;
    return 0;
}

// 0x5b1e00
GVertexBuffer::GVertexBuffer()
{
    memset(this, 0, sizeof(*this));
}

// 0x5b1e20
int GVertexBuffer::Init(DWORD fvf, unsigned stride, unsigned count)
{
    m_Stride = stride;
    m_pVB = 0;
    m_Pos = 0;
    m_Locked = 0;
    m_Discard = 1;
    m_Count = count;
    if (g_Ghw.m_pDevice->CreateVertexBuffer(stride * count,
            D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC, fvf, D3DPOOL_DEFAULT, &m_pVB))
        return -1;
    Ghw_StatAdd(8, m_Count * m_Stride);
    return 0;
}

// 0x5b1e90
int GVertexBuffer::Free()
{
    if (m_pVB) {
        Ghw_StatSub(8, m_Stride * m_Count);
        m_pVB->Release();
        m_pVB = 0;
        return 0;
    }
    return -1;
}

// 0x5b1ed0. Locks count vertices after the last ones, or from the start
// when they do not fit.
int GVertexBuffer::Lock(unsigned count, unsigned *start, void **data)
{
    BYTE *p;
    DWORD flags;

    *start = 0;
    p = 0;
    if (count > m_Count) {
        *data = 0;
        return -1;
    }
    if (m_Locked) {
        *data = 0;
        return -1;
    }
    m_LockCount = count;
    if (m_pVB) {
        flags = D3DLOCK_NOOVERWRITE | D3DLOCK_NOSYSLOCK;
        if (m_Discard || m_Pos + count > m_Count) {
            m_Discard = 0;
            m_Pos = 0;
            flags = D3DLOCK_DISCARD | D3DLOCK_NOSYSLOCK;
        }
        if (!m_pVB->Lock(m_Pos * m_Stride, count * m_Stride, &p, flags) && p) {
            m_Locked = 1;
            *start = m_Pos;
            m_Pos += m_LockCount;
            *data = p;
#ifdef DFSRC_MODERN
            display_Locked(this, p);
#endif
            return 0;
        }
    }
    return -1;
}

// 0x5b1fb0. Locks all the vertices after the last ones (from the start
// when fewer than 16 are left).
int GVertexBuffer::LockAll(unsigned *count, unsigned *start, void **data)
{
    BYTE *p;
    DWORD flags;

    p = 0;
    *start = 0;
    *count = 0;
    if (m_Locked) {
        *data = 0;
        return -1;
    }
    if (m_pVB) {
        flags = D3DLOCK_NOOVERWRITE | D3DLOCK_NOSYSLOCK;
        if (m_Discard || m_Pos + 16 > m_Count) {
            m_Discard = 0;
            m_Pos = 0;
            flags = D3DLOCK_DISCARD | D3DLOCK_NOSYSLOCK;
        }
        m_LockCount = m_Count - m_Pos;
        if (!m_pVB->Lock(m_Pos * m_Stride, m_LockCount * m_Stride, &p, flags) && p) {
            m_Locked = 1;
            *start = m_Pos;
            m_Pos += m_LockCount;
            *data = p;
            *count = m_LockCount;
#ifdef DFSRC_MODERN
            display_Locked(this, p);
#endif
            return 0;
        }
    }
    return -1;
}

// 0x5b2070
int GVertexBuffer::Unlock()
{
    HRESULT hr;

    if (m_Locked && m_pVB) {
#ifdef DFSRC_MODERN
        display_Unlocking(this, m_LockCount);
#endif
        hr = m_pVB->Unlock();
        m_Locked = 0;
        if (!hr)
            return 0;
    }
    return -1;
}

// 0x5b20a0. Gives back the vertices after the first `used'.
int GVertexBuffer::Unlock(unsigned used)
{
    HRESULT hr;

    if (m_Locked && m_pVB) {
#ifdef DFSRC_MODERN
        display_Unlocking(this, used < m_LockCount ? used : m_LockCount);
#endif
        hr = m_pVB->Unlock();
        if (used < m_LockCount)
            m_Pos += used - m_LockCount;
        m_Locked = 0;
        if (!hr)
            return 0;
    }
    return -1;
}

// 0x5b20f0
GIndexBuffer::GIndexBuffer()
{
    memset(this, 0, sizeof(*this));
}

// 0x5b2110
int GIndexBuffer::Init(unsigned count)
{
    m_pIB = 0;
    m_Pos = 0;
    m_Discard = 1;
    m_Locked = 0;
    m_Count = count;
    if (g_Ghw.m_pDevice->CreateIndexBuffer(count * 2,
            D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &m_pIB))
        return -1;
    Ghw_StatAdd(9, m_Count * 2);
    return 0;
}

// 0x5b2170
int GIndexBuffer::Free()
{
    if (m_pIB) {
        Ghw_StatSub(9, m_Count * 2);
        m_pIB->Release();
        m_pIB = 0;
        return 0;
    }
    return -1;
}

// 0x5b21a0
int GIndexBuffer::Lock(unsigned count, unsigned *start, void **data)
{
    BYTE *p;
    DWORD flags;

    *start = 0;
    p = 0;
    if (count > m_Count) {
        *data = 0;
        return -1;
    }
    if (m_Locked) {
        *data = 0;
        return -1;
    }
    m_LockCount = count;
    if (m_pIB) {
        flags = D3DLOCK_NOOVERWRITE | D3DLOCK_NOSYSLOCK;
        if (m_Discard || m_Pos + count > m_Count) {
            m_Discard = 0;
            m_Pos = 0;
            flags = D3DLOCK_DISCARD | D3DLOCK_NOSYSLOCK;
        }
        if (!m_pIB->Lock(m_Pos * 2, count * 2, &p, flags) && p) {
            m_Locked = 1;
            *start = m_Pos;
            m_Pos += m_LockCount;
            *data = p;
            return 0;
        }
    }
    return -1;
}

// 0x5b2270
int GIndexBuffer::LockAll(unsigned *count, unsigned *start, void **data)
{
    BYTE *p;
    DWORD flags;

    p = 0;
    *start = 0;
    *count = 0;
    if (m_Locked) {
        *data = 0;
        return -1;
    }
    if (m_pIB) {
        flags = D3DLOCK_NOOVERWRITE | D3DLOCK_NOSYSLOCK;
        if (m_Discard || m_Pos + 16 > m_Count) {
            m_Discard = 0;
            m_Pos = 0;
            flags = D3DLOCK_DISCARD | D3DLOCK_NOSYSLOCK;
        }
        m_LockCount = m_Count - m_Pos;
        if (!m_pIB->Lock(m_Pos * 2, m_LockCount * 2, &p, flags) && p) {
            m_Locked = 1;
            *start = m_Pos;
            m_Pos += m_LockCount;
            *data = p;
            *count = m_LockCount;
            return 0;
        }
    }
    return -1;
}

// 0x5b2340
int GIndexBuffer::Unlock()
{
    HRESULT hr;

    if (m_Locked && m_pIB) {
        hr = m_pIB->Unlock();
        m_Locked = 0;
        if (!hr)
            return 0;
    }
    return -1;
}

// 0x5b2370
int GIndexBuffer::Unlock(unsigned used)
{
    HRESULT hr;

    if (m_Locked && m_pIB) {
        hr = m_pIB->Unlock();
        if (used < m_LockCount)
            m_Pos += used - m_LockCount;
        m_Locked = 0;
        if (!hr)
            return 0;
    }
    return -1;
}
