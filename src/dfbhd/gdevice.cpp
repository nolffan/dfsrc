// gdevice.cpp -- GLib2's hardware object: Direct3D 8, its adapters and
// its device, the reset of the device, the log file GHW.TXT, and the
// vertex and index buffers that are filled again from the start.
// Reconstructed for dfsrc from dfbhd.exe (0x5afcd0..0x5b23c0).

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <d3d8.h>
#include "glib.h"

extern "C" IDirect3D8 *WINAPI Direct3DCreate8(UINT sdk);

int g_LogOpen;                          // 0xe9cb04
D3DADAPTER_IDENTIFIER8 g_AdapterInfoId; // 0xe9cc08
char g_AdapterName[1024];               // 0xe9d864
D3DADAPTER_IDENTIFIER8 g_AdapterNameId; // 0xe9dc68
D3DADAPTER_IDENTIFIER8 g_AdapterId;     // 0xe9e098
OSVERSIONINFO g_OSVersion;              // 0xe9e4c8
D3DDEVTYPE g_DevType = D3DDEVTYPE_HAL;  // 0x65be08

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

// 0x5b0780. near: retail does not merge the stack adjustments of the
// last fprintf and fclose, and pushes ebx later.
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
    if (!f)
        return 0;
    if (!_stricmp(msg, "<GUID>")) {
        fprintf(f, "GUID:       %08X-%04X-%04X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X\n",
                m_Guid.Data1, m_Guid.Data2, m_Guid.Data3, m_Guid.Data4[0],
                m_Guid.Data4[1], m_Guid.Data4[2], m_Guid.Data4[3], m_Guid.Data4[4],
                m_Guid.Data4[5], m_Guid.Data4[6], m_Guid.Data4[7]);
        fclose(f);
        return 0;
    }
    if (!_stricmp(msg, "<BREAK>"))
        fprintf(f, "----------------------------------------------------------------\n");
    else
        fprintf(f, msg);
    fclose(f);
    return 0;
}

// 0x5b09a0. Not inline: GTexture::InitFromMemory calls it.
int GHW::GetTexOption()
{
    return m_TexOption;
}

// 0x5b1730
void GHW::GetCurrentCaps(GHWCAPS *caps)
{
    GetCaps(caps, m_Adapter);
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
