// dplay.cpp -- the DirectPlay driver of NetAPI (g_DPlayDriver): the
// lobby addresses of the four service providers (TCP/IP, modem, serial,
// IPX), the search for sessions, the host and the join of a session, the
// players, the messages and the names of the DirectPlay errors.
// Reconstructed for dfsrc from dfbhd.exe (0x5bb2a0..0x5bc920).

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <dplay.h>
#include <dplobby.h>
#include "netlib.h"

// The name of a DirectPlay error.
struct DPLAYERROR {
    HRESULT code;                               // +0x00
    const char *name;                           // +0x04
};

extern "C" {
int dplay_Init(void);
void dplay_Shutdown(void);
int dplay_OpenTcp(NETOPEN *o);
int dplay_OpenModem(void *p);
int dplay_OpenSerial(void *p);
int dplay_OpenIpx(void);
void dplay_Disconnect(void);
int dplay_Enum(void);
void dplay_StopEnum(void);
int dplay_Join(NETAPISESSION *s, const char *password);
int dplay_Host(const char *name, int unused, int maxplayers, const char *password,
               int u0, int u1, int u2, int u3);
void dplay_Leave(void);
int dplay_CreatePlayer(const char *name, int host, void *data, int size);
int dplay_DestroyPlayer(void);
int dplay_GetMessageCount(void);
void *dplay_Receive(void);
int dplay_Send(void *data, int size);
int dplay_Send2(void *data, int size);
int dplay_SendTo(void *data, int size, int to);
int dplay_SendTo2(void *data, int size, int to);
int dplay_SendAll(void *data, int size);
char *dplay_GetPlayerName(int id);
int dplay_SetPlayerName(int id, char *name);
int dplay_GetLocalId(int seconds);
int dplay_GetPlayerAddr(int id, int *addr);
int dplay_GetPlayerAddrPort(int id, int *addr, unsigned short *port);
void dplay_Nop(void);
int dplay_Zero(void);
}

// 0x65dd08: the names of the errors (it has no end entry: see
// docs/RETAIL_BUGS.md).
DPLAYERROR g_DPlayErrors[] = {
    { DPERR_ALREADYINITIALIZED, "DPERR_ALREADYINITIALIZED" },
    { DPERR_ACCESSDENIED, "DPERR_ACCESSDENIED" },
    { DPERR_ACTIVEPLAYERS, "DPERR_ACTIVEPLAYERS" },
    { DPERR_BUFFERTOOSMALL, "DPERR_BUFFERTOOSMALL" },
    { DPERR_CANTADDPLAYER, "DPERR_CANTADDPLAYER" },
    { DPERR_CANTCREATEGROUP, "DPERR_CANTCREATEGROUP" },
    { DPERR_CANTCREATEPLAYER, "DPERR_CANTCREATEPLAYER" },
    { DPERR_CANTCREATESESSION, "DPERR_CANTCREATESESSION" },
    { DPERR_CAPSNOTAVAILABLEYET, "DPERR_CAPSNOTAVAILABLEYET" },
    { DPERR_EXCEPTION, "DPERR_EXCEPTION" },
    { DPERR_GENERIC, "DPERR_GENERIC" },
    { DPERR_INVALIDFLAGS, "DPERR_INVALIDFLAGS" },
    { DPERR_INVALIDOBJECT, "DPERR_INVALIDOBJECT" },
    { DPERR_INVALIDPARAM, "DPERR_INVALIDPARAM" },
    { DPERR_INVALIDPARAMS, "DPERR_INVALIDPARAMS" },
    { DPERR_INVALIDPLAYER, "DPERR_INVALIDPLAYER" },
    { DPERR_INVALIDGROUP, "DPERR_INVALIDGROUP" },
    { DPERR_NOCAPS, "DPERR_NOCAPS" },
    { DPERR_NOCONNECTION, "DPERR_NOCONNECTION" },
    { DPERR_NOMEMORY, "DPERR_NOMEMORY" },
    { DPERR_OUTOFMEMORY, "DPERR_OUTOFMEMORY" },
    { DPERR_NOMESSAGES, "DPERR_NOMESSAGES" },
    { DPERR_NONAMESERVERFOUND, "DPERR_NONAMESERVERFOUND" },
    { DPERR_NOPLAYERS, "DPERR_NOPLAYERS" },
    { DPERR_NOSESSIONS, "DPERR_NOSESSIONS" },
    { DPERR_PENDING, "DPERR_PENDING" },
    { DPERR_SENDTOOBIG, "DPERR_SENDTOOBIG" },
    { DPERR_TIMEOUT, "DPERR_TIMEOUT" },
    { DPERR_UNAVAILABLE, "DPERR_UNAVAILABLE" },
    { DPERR_UNSUPPORTED, "DPERR_UNSUPPORTED" },
    { DPERR_BUSY, "DPERR_BUSY" },
    { DPERR_USERCANCEL, "DPERR_USERCANCEL" },
    { DPERR_NOINTERFACE, "DPERR_NOINTERFACE" },
    { DPERR_CANNOTCREATESERVER, "DPERR_CANNOTCREATESERVER" },
    { DPERR_PLAYERLOST, "DPERR_PLAYERLOST" },
    { DPERR_SESSIONLOST, "DPERR_SESSIONLOST" },
    { DPERR_UNINITIALIZED, "DPERR_UNINITIALIZED" },
    { DPERR_NONEWPLAYERS, "DPERR_NONEWPLAYERS" },
    { DPERR_INVALIDPASSWORD, "DPERR_INVALIDPASSWORD" },
    { DPERR_CONNECTING, "DPERR_CONNECTING" },
    { DPERR_BUFFERTOOLARGE, "DPERR_BUFFERTOOLARGE" },
    { DPERR_CANTCREATEPROCESS, "DPERR_CANTCREATEPROCESS" },
    { DPERR_APPNOTSTARTED, "DPERR_APPNOTSTARTED" },
    { DPERR_INVALIDINTERFACE, "DPERR_INVALIDINTERFACE" },
    { DPERR_NOSERVICEPROVIDER, "DPERR_NOSERVICEPROVIDER" },
    { DPERR_UNKNOWNAPPLICATION, "DPERR_UNKNOWNAPPLICATION" },
    { DPERR_NOTLOBBIED, "DPERR_NOTLOBBIED" },
    { DPERR_SERVICEPROVIDERLOADED, "DPERR_SERVICEPROVIDERLOADED" },
    { DPERR_ALREADYREGISTERED, "DPERR_ALREADYREGISTERED" },
    { DPERR_NOTREGISTERED, "DPERR_NOTREGISTERED" },
    { DPERR_AUTHENTICATIONFAILED, "DPERR_AUTHENTICATIONFAILED" },
    { DPERR_CANTLOADSSPI, "DPERR_CANTLOADSSPI" },
    { DPERR_ENCRYPTIONFAILED, "DPERR_ENCRYPTIONFAILED" },
    { DPERR_SIGNFAILED, "DPERR_SIGNFAILED" },
    { DPERR_CANTLOADSECURITYPACKAGE, "DPERR_CANTLOADSECURITYPACKAGE" },
    { DPERR_ENCRYPTIONNOTSUPPORTED, "DPERR_ENCRYPTIONNOTSUPPORTED" },
    { DPERR_CANTLOADCAPI, "DPERR_CANTLOADCAPI" },
    { DPERR_NOTLOGGEDIN, "DPERR_NOTLOGGEDIN" },
    { DPERR_LOGONDENIED, "DPERR_LOGONDENIED" },
};

// 0x65dee0: the driver of DirectPlay.
extern "C" NETDRIVER g_DPlayDriver = {
    dplay_Init, dplay_Shutdown, dplay_OpenTcp, dplay_OpenModem, dplay_OpenSerial,
    dplay_OpenIpx, dplay_Disconnect, dplay_Enum, (int (*)(void))dplay_StopEnum,
    dplay_Join, dplay_Host, (int (*)(void))dplay_Leave, dplay_CreatePlayer,
    dplay_DestroyPlayer, dplay_GetMessageCount, dplay_Receive, dplay_Send,
    dplay_Send2, dplay_SendTo, dplay_SendTo2, dplay_SendAll, dplay_GetPlayerName,
    dplay_SetPlayerName, dplay_GetLocalId,
    dplay_Nop, (int (*)(short, unsigned short))dplay_Zero,
    (int (*)(int))dplay_Zero, (int (*)(unsigned long *))dplay_Zero,
    (int (*)(int))dplay_Zero, dplay_GetPlayerAddr,
    (int (*)(void *, int, int, short))dplay_Zero, dplay_Zero,
    dplay_GetPlayerAddrPort, dplay_Nop,
};

extern int g_unk65dcc0;                                      // 0x65dcc0, the messages sent

extern "C" {
DPCOMPORTADDRESS g_DPlayComPort;                             // 0xecdc28
LPDIRECTPLAY3A g_DPlay;                                      // 0xecdc3c
char g_DPlayAddress[0x100];                                  // 0xecdc40
LPDIRECTPLAYLOBBY2A g_DPlayLobby;                            // 0xecdd40
int g_unkecdd44;                                             // 0xecdd44
DPCAPS g_DPlayCaps;                                          // 0xecdd48
int g_unkecdd70[2];                                          // 0xecdd70
DPNAME g_DPlayName;                                          // 0xecdd78
DPSESSIONDESC2 g_DPlaySession;                               // 0xecdd88
void *g_DPlayBuffer;                                         // 0xecddd8
LPDIRECTPLAYLOBBYA g_DPlayLobby1;                            // 0xecdddc
char g_unkecdde0[0x100];                                     // 0xecdde0
char g_DPlayPlayerName[0x40];                                // 0xecdee0
int g_DPlayError;                                            // 0xecdf20
DWORD g_DPlayAddressSize;                                    // 0xecdf24
char g_DPlayModem[0x40];                                     // 0xecdf28
}

// 0x5bb2a0: the callback of EnumAddress: the name of the modem.
extern "C" BOOL FAR PASCAL dplay_ModemCallback(REFGUID type, DWORD size, LPCVOID data,
                                               LPVOID ctx)
{
    int r;

    r = memcmp(&type, &DPAID_Modem, sizeof(GUID));
    if (!r) {
        strcpy(g_DPlayModem, (const char *)data);
        return FALSE;
    }
    return TRUE;
}

// 0x5bb300 (near: registers and the compare of size): the name of the
// first modem (g_DPlayModem). Retail loads size into eax for the compare
// and loads the vtable of dp3 before the jump, which goes into the
// Release call. Tried (no change): "<= sizeof(buf) - 1", one && test,
// a signed compare, a copy of size, a goto to the Release; a volatile
// read gives the register load but moves the stack slots.
extern "C" void dplay_GetModemName(void)
{
    LPDIRECTPLAY3A dp3;
    LPDIRECTPLAY dp;
    DWORD size;
    GUID sp;
    char buf[0x400];

    sp = DPSPGUID_MODEM;
    g_DPlayModem[0] = 0;
    if (!g_DPlayLobby)
        return;
    if (DirectPlayCreate(&sp, &dp, 0))
        return;
    if (!dp->QueryInterface(IID_IDirectPlay3A, (LPVOID *)&dp3)) {
        size = 0;
        if (dp3->GetPlayerAddress(0, 0, &size) == DPERR_BUFFERTOOSMALL) {
            if (size < sizeof(buf)) {
                if (!dp3->GetPlayerAddress(0, buf, &size))
                    g_DPlayLobby->EnumAddress(dplay_ModemCallback, buf, size, 0);
            }
        }
        dp3->Release();
    }
    dp->Release();
}

// 0x5bb3f0 (near: one register: retail loads the vtable of g_DPlayLobby
// into ecx in the failure of CoCreateInstance, ours into edx; the test the
// other way and an own release of g_DPlayLobby1 there do not give it): 0, or
// 1 (DirectPlay does not start).
int dplay_Init(void)
{
    CoInitialize(0);
    g_DPlayLobby1 = 0;
    if (!DirectPlayLobbyCreate(0, &g_DPlayLobby1, 0, 0, 0)) {
        if (!g_DPlayLobby1->QueryInterface(IID_IDirectPlayLobby2A, (LPVOID *)&g_DPlayLobby)) {
            if (CoCreateInstance(CLSID_DirectPlay, 0, CLSCTX_INPROC_SERVER, IID_IDirectPlay3A,
                                 (LPVOID *)&g_DPlay)) {
                g_DPlayLobby->Release();
                g_DPlayLobby = 0;
            } else {
                g_DPlayBuffer = net_Alloc(0x8000, 0, "MessageBuffer");
                if (!g_DPlayBuffer) {
                    g_DPlay->Release();
                    g_DPlay = 0;
                    g_DPlayLobby->Release();
                    g_DPlayLobby = 0;
                    g_DPlayLobby1->Release();
                    g_DPlayLobby1 = 0;
                    return 1;
                }
                return 0;
            }
        }
        g_DPlayLobby1->Release();
        g_DPlayLobby1 = 0;
    }
    return 1;
}

// 0x5bb4d0
void dplay_Shutdown(void)
{
    if (g_DPlay) {
        g_DPlay->Release();
        g_DPlay = 0;
    }
    if (g_DPlayLobby) {
        g_DPlayLobby->Release();
        g_DPlayLobby = 0;
    }
    if (g_DPlayLobby1) {
        g_DPlayLobby1->Release();
        g_DPlayLobby1 = 0;
    }
    net_Free(g_DPlayBuffer);
    g_DPlayBuffer = 0;
}

// 0x5bb530: the connection through TCP/IP to the host o->name.
int dplay_OpenTcp(NETOPEN *o)
{
    DPCOMPOUNDADDRESSELEMENT addr[2];

    if (!g_NetAPI.init)
        return 1;
    if (g_NetAPI.state)
        g_NetAPI.Disconnect();
    addr[0].guidDataType = DPAID_ServiceProvider;
    addr[0].lpData = (LPVOID)&DPSPGUID_TCPIP;
    addr[0].dwDataSize = sizeof(GUID);
    addr[1].guidDataType = DPAID_INet;
    addr[1].lpData = (LPVOID)o->name;
    addr[1].dwDataSize = strlen(o->name) + 1;
    g_DPlayAddressSize = sizeof(g_DPlayAddress);
    if (g_DPlayLobby->CreateCompoundAddress(addr, 2, g_DPlayAddress, &g_DPlayAddressSize))
        return 1;
    if (g_DPlay->InitializeConnection(g_DPlayAddress, 0))
        return 1;
    g_NetAPI.state = 2;
    return 0;
}

// 0x5bb640: the connection through the modem to the phone number.
int dplay_OpenModem(void *p)
{
    NETOPEN *o;
    DPCOMPOUNDADDRESSELEMENT addr[3];

    o = (NETOPEN *)p;
    if (!g_NetAPI.init)
        return 1;
    if (g_NetAPI.state)
        g_NetAPI.Disconnect();
    dplay_GetModemName();
    addr[0].guidDataType = DPAID_ServiceProvider;
    addr[0].lpData = (LPVOID)&DPSPGUID_MODEM;
    addr[0].dwDataSize = sizeof(GUID);
    addr[1].guidDataType = DPAID_Modem;
    addr[1].lpData = g_DPlayModem;
    addr[1].dwDataSize = strlen(g_DPlayModem) + 1;
    addr[2].guidDataType = DPAID_Phone;
    addr[2].lpData = (LPVOID)o->name;
    addr[2].dwDataSize = strlen(o->name) + 1;
    g_DPlayAddressSize = sizeof(g_DPlayAddress);
    if (g_DPlayLobby->CreateCompoundAddress(addr, 3, g_DPlayAddress, &g_DPlayAddressSize))
        return 1;
    if (g_DPlay->InitializeConnection(g_DPlayAddress, 0))
        return 1;
    g_NetAPI.state = 3;
    return 0;
}

// 0x5bb790: the connection through a serial port.
int dplay_OpenSerial(void *p)
{
    DPCOMPOUNDADDRESSELEMENT addr[2];

    if (!g_NetAPI.init)
        return 1;
    if (g_NetAPI.state)
        g_NetAPI.Disconnect();
    addr[0].guidDataType = DPAID_ServiceProvider;
    addr[0].lpData = (LPVOID)&DPSPGUID_SERIAL;
    addr[0].dwDataSize = sizeof(GUID);
    addr[1].guidDataType = DPAID_ComPort;
    g_DPlayComPort.dwComPort = ((DPCOMPORTADDRESS *)p)->dwComPort;
    g_DPlayComPort.dwBaudRate = ((DPCOMPORTADDRESS *)p)->dwBaudRate;
    g_DPlayComPort.dwStopBits = ((DPCOMPORTADDRESS *)p)->dwStopBits;
    g_DPlayComPort.dwParity = ((DPCOMPORTADDRESS *)p)->dwParity;
    g_DPlayComPort.dwFlowControl = ((DPCOMPORTADDRESS *)p)->dwFlowControl;
    addr[1].lpData = &g_DPlayComPort;
    addr[1].dwDataSize = sizeof(DPCOMPORTADDRESS);
    g_DPlayAddressSize = sizeof(g_DPlayAddress);
    if (g_DPlayLobby->CreateCompoundAddress(addr, 2, g_DPlayAddress, &g_DPlayAddressSize))
        return 1;
    if (g_DPlay->InitializeConnection(g_DPlayAddress, 0))
        return 1;
    g_NetAPI.state = 4;
    return 0;
}

// 0x5bb8c0: the connection through IPX.
int dplay_OpenIpx(void)
{
    DPCOMPOUNDADDRESSELEMENT addr[1];

    if (!g_NetAPI.init)
        return 1;
    if (g_NetAPI.state)
        g_NetAPI.Disconnect();
    addr[0].guidDataType = DPAID_ServiceProvider;
    addr[0].lpData = (LPVOID)&DPSPGUID_IPX;
    addr[0].dwDataSize = sizeof(GUID);
    g_DPlayAddressSize = sizeof(g_DPlayAddress);
    if (g_DPlayLobby->CreateCompoundAddress(addr, 1, g_DPlayAddress, &g_DPlayAddressSize))
        return 1;
    if (g_DPlay->InitializeConnection(g_DPlayAddress, 0))
        return 1;
    g_NetAPI.state = 1;
    return 0;
}

// 0x5bb990: a new DirectPlay object (a connection cannot be closed).
void dplay_Disconnect(void)
{
    if (g_NetAPI.init && g_NetAPI.state) {
        if (g_DPlay) {
            g_DPlay->Release();
            g_DPlay = 0;
        }
        if (CoCreateInstance(CLSID_DirectPlay, 0, CLSCTX_INPROC_SERVER, IID_IDirectPlay3A,
                             (LPVOID *)&g_DPlay)) {
            dplay_Shutdown();
            return;
        }
        g_NetAPI.state = 0;
    }
}

// 0x5bb9f0 (near: retail saves ebp and esi at the start; tried: the test
// of sd around the body, one && test, GUID pointer locals): the callback of
// EnumSessions: a session of the game goes to
// the list of NetAPI.
extern "C" BOOL FAR PASCAL dplay_EnumCallback(LPCDPSESSIONDESC2 sd, LPDWORD timeout, DWORD flags,
                                              LPVOID ctx)
{
    GUID g;

    int password;

    g_NetAPI.GetGuid(&g);
    if (!sd)
        return FALSE;
    if (!memcmp(&g, &sd->guidApplication, sizeof(GUID))) {
        if (!netapi_FindSession(&g_NetAPI, (GUID *)&sd->guidInstance)) {
            password = 0;
            if (sd->dwFlags & DPSESSION_PASSWORDREQUIRED)
                password = 1;
            netapi_AddSession(&g_NetAPI, sd->lpszSessionNameA, (GUID *)&sd->guidInstance,
                (GUID *)&sd->guidApplication, password, sd->dwCurrentPlayers, sd->dwMaxPlayers,
                sd->dwUser1, sd->dwUser2, sd->dwUser3, sd->dwUser4, 0, 0);
        }
    }
    return TRUE;
}

// 0x5bba90 (near: retail branches where this gives a setcc: it jumps back
// to the first "return -1". The tests the other way and a switch keep the
// setcc; a goto to a label at the first return removes it, but VC6 then
// keeps the last copy of the return, not the first)
int dplay_Enum(void)
{
    GUID g;
    HRESULT hr;

    if (!g_NetAPI.init)
        return -1;
    memset(&g_DPlaySession, 0, sizeof(g_DPlaySession));
    g_DPlaySession.dwSize = sizeof(g_DPlaySession);
    g_NetAPI.GetGuid(&g);
    g_DPlaySession.guidApplication = g;
    hr = g_DPlay->EnumSessions(&g_DPlaySession, 0, dplay_EnumCallback, 0,
        DPENUMSESSIONS_AVAILABLE | DPENUMSESSIONS_ASYNC | DPENUMSESSIONS_PASSWORDREQUIRED
        | DPENUMSESSIONS_RETURNSTATUS);
    if (hr) {
        if (hr != DPERR_CONNECTING)
            return -1;
        return 1;
    }
    return 0;
}

// 0x5bbb30
void dplay_StopEnum(void)
{
    GUID g;

    if (g_DPlay) {
        memset(&g_DPlaySession, 0, sizeof(g_DPlaySession));
        g_DPlaySession.dwSize = sizeof(g_DPlaySession);
        g_NetAPI.GetGuid(&g);
        g_DPlaySession.guidApplication = g;
        g_DPlay->EnumSessions(&g_DPlaySession, 0, dplay_EnumCallback, 0,
            DPENUMSESSIONS_AVAILABLE | DPENUMSESSIONS_ASYNC | DPENUMSESSIONS_STOPASYNC
            | DPENUMSESSIONS_PASSWORDREQUIRED | DPENUMSESSIONS_RETURNSTATUS);
    }
}

// 0x5bbbb0
extern "C" DPLAYERROR *dplay_FindError(DPLAYERROR *t, HRESULT code)
{
    if (t) {
        while (t->name) {
            if (t->code == code)
                return t;
            t++;
        }
    }
    return 0;
}

// 0x5bbbe0
extern "C" void dplay_ErrorText(char *buf, DPLAYERROR *t, HRESULT code)
{
    DPLAYERROR *e;

    if (!buf)
        return;
    e = dplay_FindError(t, code);
    if (e) {
        strcpy(buf, e->name);
        return;
    }
    sprintf(buf, "<%ld>", code);
}

// 0x5bbc40
extern "C" void dplay_ErrorName(HRESULT code, char *buf)
{
    dplay_ErrorText(buf, g_DPlayErrors, code);
}

// 0x5bbc60: 0 joined, 1 connecting, -2 the password, -3 no new players,
// -1 another error (g_DPlayError).
int dplay_Join(NETAPISESSION *s, const char *password)
{
    char text[0x200];
    HRESULT hr;

    g_DPlayError = 0;
    if (!g_NetAPI.init) {
        g_DPlayError = -1;
        return -1;
    }
    if (!s) {
        g_DPlayError = -2;
        return -1;
    }
    memset(&g_DPlaySession, 0, sizeof(g_DPlaySession));
    g_DPlaySession.dwSize = sizeof(g_DPlaySession);
    g_DPlaySession.guidInstance = s->instance;
    if (password && *password)
        g_DPlaySession.lpszPasswordA = (LPSTR)password;
    g_NetIsHost = 0;
    hr = g_DPlay->Open(&g_DPlaySession, DPOPEN_JOIN | DPOPEN_RETURNSTATUS);
    if (hr) {
        dplay_ErrorName(hr, text);
        if (hr == DPERR_ACCESSDENIED) {
            g_DPlayError = -3;
            return -1;
        }
        if (hr == DPERR_ALREADYINITIALIZED) {
            g_DPlayError = -4;
            return -1;
        }
        if (hr == DPERR_AUTHENTICATIONFAILED) {
            g_DPlayError = -5;
            return -1;
        }
        if (hr == DPERR_CANTLOADCAPI) {
            g_DPlayError = -6;
            return -1;
        }
        if (hr == DPERR_CANTLOADSECURITYPACKAGE) {
            g_DPlayError = -7;
            return -1;
        }
        if (hr == DPERR_CANTLOADSSPI) {
            g_DPlayError = -8;
            return -1;
        }
        if (hr == DPERR_CONNECTING)
            return 1;
        if (hr == DPERR_ENCRYPTIONFAILED) {
            g_DPlayError = -9;
            return -1;
        }
        if (hr == DPERR_INVALIDFLAGS) {
            g_DPlayError = -11;
            return -1;
        }
        if (hr == DPERR_INVALIDPARAMS) {
            g_DPlayError = -12;
            return -1;
        }
        if (hr == DPERR_INVALIDPASSWORD) {
            g_DPlayError = -13;
            return -2;
        }
        if (hr == DPERR_LOGONDENIED) {
            g_DPlayError = -14;
            return -1;
        }
        if (hr == DPERR_NOCONNECTION) {
            g_DPlayError = -15;
            return -1;
        }
        if (hr == DPERR_NONEWPLAYERS) {
            g_DPlayError = -16;
            return -3;
        }
        if (hr == DPERR_SIGNFAILED) {
            g_DPlayError = -17;
            return -1;
        }
        if (hr == DPERR_TIMEOUT) {
            g_DPlayError = -18;
            return -1;
        }
        if (hr == DPERR_UNINITIALIZED) {
            g_DPlayError = -19;
            return -1;
        }
        if (hr == DPERR_USERCANCEL) {
            g_DPlayError = -20;
            return -1;
        }
        g_DPlayError = -21;
        return -1;
    }
    return 0;
}

// 0x5bbf60 (near: retail branches for the last test of hr and jumps back
// to the "return -1" before it, where this gives a setcc (as dplay_Enum);
// "!=" with the returns the other way and an else do not change it): 0
// created, 1 connecting, -2 the password, -1 an error. Retail stores the
// results of GetCaps in the slot of maxplayers (volatile here, else VC6
// removes the stores).
int dplay_Host(const char *name, int unused, int maxplayers, const char *password,
               int u0, int u1, int u2, int u3)
{
    GUID g;
    DPSESSIONDESC2 desc;
    HRESULT hr;

    if (g_NetAPI.init) {
        memset(&desc, 0, sizeof(desc));
        desc.dwSize = sizeof(desc);
        g_NetAPI.GetGuid(&g);
        desc.guidApplication = g;
        desc.dwFlags = DPSESSION_KEEPALIVE;
        if (!g_NetAPI.u08)
            desc.dwFlags = DPSESSION_KEEPALIVE | DPSESSION_DIRECTPLAYPROTOCOL;
        desc.lpszSessionNameA = (LPSTR)name;
        desc.dwMaxPlayers = maxplayers;
        desc.dwUser1 = u0;
        desc.dwUser2 = u1;
        desc.dwUser3 = u2;
        desc.dwUser4 = u3;
        if (password && *password)
            desc.lpszPasswordA = (LPSTR)password;
        hr = g_DPlay->Open(&desc, DPOPEN_CREATE);
        if (hr) {
            if (hr == DPERR_ACCESSDENIED)
                return -1;
            if (hr == DPERR_ALREADYINITIALIZED)
                return -1;
            if (hr == DPERR_AUTHENTICATIONFAILED)
                return -1;
            if (hr == DPERR_CANTLOADCAPI)
                return -1;
            if (hr == DPERR_CANTLOADSECURITYPACKAGE)
                return -1;
            if (hr == DPERR_CANTLOADSSPI)
                return -1;
            if (hr == DPERR_CONNECTING)
                return 1;
            if (hr == DPERR_ENCRYPTIONFAILED)
                return -1;
            if (hr == DPERR_INVALIDFLAGS)
                return -1;
            if (hr == DPERR_INVALIDPARAMS)
                return -1;
            if (hr == DPERR_INVALIDPASSWORD)
                return -2;
            return -1;
        }
        g_NetIsHost = 1;
        memset(&g_DPlayCaps, 0, sizeof(g_DPlayCaps));
        g_DPlayCaps.dwSize = sizeof(g_DPlayCaps);
        *(volatile int *)&maxplayers = g_DPlay->GetCaps(&g_DPlayCaps, 0);
        *(volatile int *)&maxplayers = g_DPlay->GetCaps(&g_DPlayCaps, DPGETCAPS_GUARANTEED);
    }
    return 0;
}

// 0x5bc130 (retail keeps the store of the result: volatile)
void dplay_Leave(void)
{
    volatile HRESULT hr;

    if (g_DPlay)
        hr = g_DPlay->Close();
}

// 0x5bc150: 0 created, 1 an error.
int dplay_CreatePlayer(const char *name, int host, void *data, int size)
{
    DWORD flags;
    HRESULT hr;

    flags = 0;
    if (g_NetAPI.init) {
        memset(&g_DPlayName, 0, sizeof(g_DPlayName));
        g_DPlayName.dwSize = sizeof(g_DPlayName);
        g_DPlayName.lpszShortNameA = (LPSTR)name;
        if (host && !g_NetAPI.u08)
            flags = DPPLAYER_SERVERPLAYER;
        hr = g_DPlay->CreatePlayer((LPDPID)&g_NetPlayerId, &g_DPlayName, 0, data, size, flags);
        if (host)
            g_NetLocalId = g_NetPlayerId;
        if (hr && hr != DPERR_ACCESSDENIED) {
            if (hr == DPERR_CANTADDPLAYER)
                return 1;
            if (hr == DPERR_CANTCREATEPLAYER)
                return 1;
            if (hr == DPERR_INVALIDFLAGS)
                return 1;
            if (hr == DPERR_INVALIDPARAMS)
                return 1;
            if (hr == DPERR_NOCONNECTION)
                return 1;
            return 1;
        }
    }
    return 0;
}

// 0x5bc220
int dplay_DestroyPlayer(void)
{
    if (!g_NetAPI.init)
        return 0;
    return g_DPlay->DestroyPlayer(g_NetPlayerId);
}

// 0x5bc240 (near: the tree of the switch; retail tests 0x103 first, and
// keeps that case, which ours drops; one more empty case 0x104 is much
// worse): a
// system message of DirectPlay. The cases without code keep a dead load
// (id) so that the compiler keeps their labels.
extern "C" void dplay_SysMessage(DPMSG_GENERIC *m)
{
    DPID id;

    switch (m->dwType) {
    case DPSYS_CREATEPLAYERORGROUP:
        g_NetFromId = ((DPMSG_CREATEPLAYERORGROUP *)m)->dpId;
        g_NetJoinUserData = ((DPMSG_CREATEPLAYERORGROUP *)m)->lpData;
        g_NetJoinUserSize = ((DPMSG_CREATEPLAYERORGROUP *)m)->dwDataSize;
        g_NetAPI.SendId(g_NetFromId);
        g_NetPlayers++;
        g_NetAPI.joins++;
        if (g_NetAPI.onjoin)
            g_NetAPI.onjoin();
        break;
    case DPSYS_DESTROYPLAYERORGROUP:
        if (g_NetIsHost) {
            g_NetFromId = ((DPMSG_DESTROYPLAYERORGROUP *)m)->dpId;
            g_NetPlayers--;
            if (g_NetAPI.onremove)
                g_NetAPI.onremove();
        } else if (((DPMSG_DESTROYPLAYERORGROUP *)m)->dpId == (DPID)g_NetLocalId) {
            g_NetFromId = ((DPMSG_DESTROYPLAYERORGROUP *)m)->dpId;
            if (g_NetAPI.onsys52)
                g_NetAPI.onsys52();
        }
        break;
    case DPSYS_ADDPLAYERTOGROUP:
        id = ((DPMSG_ADDPLAYERTOGROUP *)m)->dpIdPlayer;
        break;
    case 0x20:                                  // DPSYS_DELETEGROUP
        id = ((DPMSG_ADDPLAYERTOGROUP *)m)->dpIdPlayer;
        break;
    case DPSYS_DELETEPLAYERFROMGROUP:
        id = ((DPMSG_ADDPLAYERTOGROUP *)m)->dpIdPlayer;
        break;
    case DPSYS_SESSIONLOST:
        if (g_NetAPI.u28)
            g_NetAPI.u28();
        break;
    case DPSYS_HOST:
        id = ((DPMSG_ADDPLAYERTOGROUP *)m)->dpIdPlayer;
        break;
    case DPSYS_SETPLAYERORGROUPNAME:
        id = ((DPMSG_ADDPLAYERTOGROUP *)m)->dpIdPlayer;
        break;
    }
    g_NetSysMsgs++;
}

// 0x5bc390 (retail keeps the store of the result: volatile)
int dplay_GetMessageCount(void)
{
    DWORD n;
    volatile HRESULT hr;

    if (!g_NetAPI.init)
        return 0;
    hr = g_DPlay->GetMessageCount(g_NetPlayerId, &n);
    return n;
}

// 0x5bc3d0: the next message of a player (the system messages are
// handled here).
void *dplay_Receive(void)
{
    DWORD size;
    DPID to;
    HRESULT hr;

    size = 0x8000;
    to = g_NetPlayerId;
    if (g_NetAPI.init && dplay_GetMessageCount()) {
        hr = g_DPlay->Receive((LPDPID)&g_NetFromId, &to, DPRECEIVE_TOPLAYER, g_DPlayBuffer, &size);
        g_NetMsgData = g_DPlayBuffer;
        g_NetMsgSize = size;
        if (!hr) {
            g_NetReceived++;
            if (!g_NetFromId) {
                dplay_SysMessage((DPMSG_GENERIC *)g_DPlayBuffer);
                return dplay_Receive();
            }
            return g_DPlayBuffer;
        }
    }
    return 0;
}

// 0x5bc470: to the host.
int dplay_Send(void *data, int size)
{
    HRESULT hr;

    if (!g_NetAPI.init)
        return 0;
    g_NetRetries = 0;
    while (g_NetRetries <= 0x800) {
        hr = g_DPlay->Send(g_NetPlayerId, g_NetLocalId, 0, data, size);
        if (hr != DPERR_BUSY) {
            if (!hr) {
                g_unk65dcc0++;
                return 0;
            }
            return 1;
        }
        g_NetRetries++;
        if (g_NetAPI.onbusy)
            g_NetAPI.onbusy();
    }
    return 2;
}

// 0x5bc500: to the host, guaranteed.
int dplay_Send2(void *data, int size)
{
    HRESULT hr;

    if (!g_NetAPI.init)
        return 0;
    g_NetRetries = 0;
    while (g_NetRetries <= 0x800) {
        hr = g_DPlay->Send(g_NetPlayerId, g_NetLocalId, DPSEND_GUARANTEED, data, size);
        if (hr != DPERR_BUSY) {
            if (!hr) {
                g_unk65dcc0++;
                return 0;
            }
            return 1;
        }
        g_NetRetries++;
        if (g_NetAPI.onbusy)
            g_NetAPI.onbusy();
    }
    return 2;
}

// 0x5bc590
int dplay_SendTo(void *data, int size, int to)
{
    HRESULT hr;

    if (!g_NetAPI.init)
        return 0;
    g_NetRetries = 0;
    while (g_NetRetries <= 0x800) {
        hr = g_DPlay->Send(g_NetPlayerId, to, 0, data, size);
        if (hr != DPERR_BUSY) {
            if (!hr) {
                g_unk65dcc0++;
                return 0;
            }
            return 1;
        }
        g_NetRetries++;
        if (g_NetAPI.onbusy)
            g_NetAPI.onbusy();
    }
    return 2;
}

// 0x5bc630: guaranteed.
int dplay_SendTo2(void *data, int size, int to)
{
    HRESULT hr;

    if (!g_NetAPI.init)
        return 0;
    g_NetRetries = 0;
    while (g_NetRetries <= 0x800) {
        hr = g_DPlay->Send(g_NetPlayerId, to, DPSEND_GUARANTEED, data, size);
        if (hr != DPERR_BUSY) {
            if (!hr) {
                g_unk65dcc0++;
                return 0;
            }
            return 1;
        }
        g_NetRetries++;
        if (g_NetAPI.onbusy)
            g_NetAPI.onbusy();
    }
    return 2;
}

// 0x5bc6d0: to all the players.
int dplay_SendAll(void *data, int size)
{
    HRESULT hr;

    if (!g_NetAPI.init)
        return 0;
    g_NetRetries = 0;
    while (g_NetRetries <= 0x800) {
        hr = g_DPlay->Send(g_NetPlayerId, DPID_ALLPLAYERS, 0, data, size);
        if (hr != DPERR_BUSY) {
            if (!hr) {
                g_unk65dcc0++;
                return 0;
            }
            return 1;
        }
        g_NetRetries++;
        if (g_NetAPI.onbusy)
            g_NetAPI.onbusy();
    }
    return 2;
}

// 0x5bc760
char *dplay_GetPlayerName(int id)
{
    DWORD size;
    DPNAME *n;

    if (g_NetAPI.init) {
        size = 0;
        g_DPlay->GetPlayerName(id, 0, &size);
        n = (DPNAME *)net_Alloc(size, 0, "DPNAME");
        memset(n, 0, size);
        n->dwSize = sizeof(DPNAME);
        if (!g_DPlay->GetPlayerName(id, n, &size)) {
            strcpy(g_DPlayPlayerName, n->lpszShortNameA);
            net_Free(n);
            return g_DPlayPlayerName;
        }
        net_Free(n);
    }
    return 0;
}

// 0x5bc820
int dplay_SetPlayerName(int id, char *name)
{
    if (!g_NetAPI.init)
        return 0;
    memset(&g_DPlayName, 0, sizeof(g_DPlayName));
    g_DPlayName.dwSize = sizeof(g_DPlayName);
    g_DPlayName.lpszShortNameA = name;
    return g_DPlay->SetPlayerName(id, &g_DPlayName, 0);
}

// 0x5bc870: waits (seconds) for the message 0x4001 of the host, which
// gives the local id.
int dplay_GetLocalId(int seconds)
{
    unsigned long now;
    unsigned long end;
    short *m;

    if (!g_NetAPI.init)
        return -1;
    g_NetLocalId = 0;
    now = GetTickCount();
    end = now + seconds * 1000;
    while (now < end) {
        if (g_NetAPI.onbusy)
            g_NetAPI.onbusy();
        m = (short *)g_NetAPI.Receive();
        if (m && *m == 0x4001) {
            g_NetLocalId = ((NETSYSMSG *)m)->id;
            return 0;
        }
        now = GetTickCount();
    }
    return -2;
}

// 0x5bc8f0
int dplay_GetPlayerAddr(int id, int *addr)
{
    *addr = 0;
    return 0;
}

// 0x5bc900
int dplay_GetPlayerAddrPort(int id, int *addr, unsigned short *port)
{
    *addr = 0;
    *port = 0;
    return 0;
}

// (0x5382e0: the link folded it into an identical function of the game)
void dplay_Nop(void)
{
}

// (0x44dbe0: the link folded it into an identical function of the game)
int dplay_Zero(void)
{
    return 0;
}
