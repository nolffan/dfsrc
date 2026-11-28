// netapi.cpp -- the interface of the network library to the game
// ("NetAPI"): the list of the sessions that a search found, the choice of
// the driver (DirectPlay, dplay.cpp, or the sockets, inet.cpp) and the
// functions of the game, which call the functions of the driver.
// Reconstructed for dfsrc from dfbhd.exe (0x5baaf0..0x5bb2a0).

#include <string.h>
#include <windows.h>
#include "netlib.h"

int g_NetPlayerId = 0;                                       // 0x65dcb0
int g_NetLocalId = 0;                                        // 0x65dcb4
int g_NetFromId = 0;                                         // 0x65dcb8
int g_NetPlayers = 0;                                        // 0x65dcbc
int g_unk65dcc0 = 0;                                         // 0x65dcc0
int g_NetReceived = 0;                                       // 0x65dcc4
int g_NetSysMsgs = 0;                                        // 0x65dcc8
void *g_NetMsgData = 0;                                      // 0x65dccc
int g_NetMsgSize = 0;                                        // 0x65dcd0
unsigned int g_NetRetries = 0;                               // 0x65dcd4
int g_NetIsHost = 0;                                         // 0x65dcd8
void *g_NetJoinUserData = 0;                                 // 0x65dcdc
int g_NetJoinUserSize = 0;                                   // 0x65dce0
int g_unk65dce4 = 0xf22;                                     // 0x65dce4
int g_unk65dce8 = 0xf22;                                     // 0x65dce8
int g_unk65dcec = 0;                                         // 0x65dcec
NETDRIVER *g_NetDriver = &g_DPlayDriver;                     // 0x65dcf0

NetAPI g_NetAPI;                                             // 0xecdb98 (0x5baaf0: its initialiser)
NETDRIVER *g_NetPrevDriver;                                  // 0xecdc24

// 0x5bab30: gives each session its index in the list.
void netapi_Renumber(NetAPI *api)
{
    NETAPISESSION *s;
    int i;

    if (!api)
        return;
    i = 0;
    for (s = api->first; s; s = s->next)
        s->index = i++;
}

// 0x5bab50: adds a session to the end of the list.
NETAPISESSION *netapi_AddSession(NetAPI *api, const char *name, GUID *instance, GUID *guid,
    int password, int numplayers, int maxplayers, int u0, int u1, int u2, int u3,
    int a, int b)
{
    NETAPISESSION *s;
    int size;

    if (!api)
        return 0;
    if (name)
        size = strlen(name) + sizeof(NETAPISESSION) + 1;
    else
        size = sizeof(NETAPISESSION) + 1;
    s = (NETAPISESSION *)net_Alloc(size, 0, "NetAPISession");
    if (!s)
        return 0;
    memset(s, 0, size);
    s->name = (char *)(s + 1);
    if (name)
        strcpy(s->name, name);
    else
        s->name[0] = 0;
    if (instance)
        s->instance = *instance;
    if (guid)
        s->guid = *guid;
    s->password = password;
    s->numplayers = numplayers;
    s->maxplayers = maxplayers;
    s->user[0] = u0;
    s->user[1] = u1;
    s->user[2] = u2;
    s->user[3] = u3;
    s->u50 = 0;
    s->u54 = 0;
    s->api = api;
    s->prev = api->last;
    s->next = 0;
    if (s->prev)
        s->prev->next = s;
    else
        api->first = s;
    if (s->next)
        s->next->prev = s;
    else
        api->last = s;
    api->count++;
    netapi_Renumber(api);
    api->changed = 1;
    return s;
}

// 0x5bacb0: removes a session from the list and frees it.
void netapi_FreeSession(NETAPISESSION **ps)
{
    NetAPI *api;

    if (!*ps)
        return;
    api = (*ps)->api;
    if ((*ps)->prev)
        (*ps)->prev->next = (*ps)->next;
    else
        api->first = (*ps)->next;
    if ((*ps)->next)
        (*ps)->next->prev = (*ps)->prev;
    else
        api->last = (*ps)->prev;
    api->count--;
    net_Free(*ps);
    *ps = 0;
    netapi_Renumber(api);
    api->changed = 1;
    *ps = 0;
}

// 0x5bad20: the session with the instance GUID.
NETAPISESSION *netapi_FindSession(NetAPI *api, GUID *instance)
{
    NETAPISESSION *s;

    if (api && instance) {
        for (s = api->first; s; s = s->next) {
            if (!memcmp(&s->instance, instance, sizeof(GUID)))
                return s;
        }
    }
    return 0;
}

// 0x5bad60
NetAPI::NetAPI()
{
    memset(this, 0, sizeof(*this));
    Open(0);
}

// 0x5bad90
NetAPI::~NetAPI()
{
    Close();
}

// 0x5bada0: 0, or 1 (the driver does not start).
int NetAPI::Open(int driver)
{
    NETDRIVER *d;

    Close();
    u08 = 0;
    memset(&guid, 0, sizeof(guid));
    onbusy = 0;
    onjoin = 0;
    onremove = 0;
    u28 = 0;
    onsys52 = 0;
    onsys53 = 0;
    first = 0;
    last = 0;
    count = 0;
    changed = 0;
    clientbadmsgs = 0;
    netbadmsgs = 0;
    memset(&stats, 0, sizeof(stats));
    memset(&echo, 0, sizeof(echo));
    memset(&master, 0, sizeof(master));
    if (driver == 1)
        d = &g_DPlayDriver;
    else
        d = driver == 2 ? &g_InetDriver : 0;
    g_NetPrevDriver = g_NetDriver;
    g_NetDriver = d;
    if (d && d->Init() < 0)
        return 1;
    init = 1;
    return 0;
}

// 0x5bae60
void NetAPI::Close(void)
{
    if (init) {
        if (g_NetDriver)
            g_NetDriver->Shutdown();
        FreeSessions();
        init = 0;
    }
}

// 0x5bae90
void NetAPI::SetGuid(GUID *g)
{
    if (!g) {
        memset(&guid, 0, sizeof(guid));
        return;
    }
    guid = *g;
}

// 0x5baed0
void NetAPI::GetGuid(GUID *g)
{
    *g = guid;
}

// 0x5baef0
void NetAPI::FreeSessions(void)
{
    NETAPISESSION *s;

    s = first;
    while (s) {
        netapi_FreeSession(&s);
        s = first;
    }
}

// 0x5baf20
void __stdcall NetAPI_Update(void)
{
    if (g_NetDriver && g_NetDriver->Update)
        g_NetDriver->Update();
}

// 0x5baf40
int __stdcall NetAPI_Open(NETOPEN *o)
{
    if (!g_NetDriver)
        return 1;
    return g_NetDriver->Open(o);
}

// 0x5baf60
int __stdcall NetAPI_Func0c(void *p)
{
    if (!g_NetDriver)
        return 1;
    return g_NetDriver->Func0c(p);
}

// 0x5baf80
int __stdcall NetAPI_Func10(void *p)
{
    if (!g_NetDriver)
        return 1;
    return g_NetDriver->Func10(p);
}

// 0x5bafa0
int __stdcall NetAPI_Func14(void)
{
    if (!g_NetDriver)
        return 1;
    return g_NetDriver->Func14();
}

// 0x5bafc0
void __stdcall NetAPI_Close(void)
{
    if (g_NetDriver)
        g_NetDriver->Close();
}

// 0x5bafd0
int __stdcall NetAPI_Enum(void)
{
    if (!g_NetDriver)
        return -1;
    return g_NetDriver->Enum();
}

// 0x5bafe0
int __stdcall NetAPI_Join(NETAPISESSION *s, const char *password)
{
    if (!g_NetDriver)
        return -1;
    return g_NetDriver->Join(s, password);
}

// 0x5bb010
int __stdcall NetAPI_Host(const char *name, int unused, int maxplayers, const char *password,
    int u0, int u1, int u2, int u3)
{
    if (!g_NetDriver)
        return -1;
    return g_NetDriver->Host(name, unused, maxplayers, password, u0, u1, u2, u3);
}

// 0x5bb050
void __stdcall NetAPI_Leave(void)
{
    if (g_NetDriver)
        g_NetDriver->Leave();
}

// 0x5bb060
int __stdcall NetAPI_CreatePlayer(const char *name, int host, void *data, int size)
{
    if (!g_NetDriver)
        return 0;
    return g_NetDriver->CreatePlayer(name, host, data, size);
}

// 0x5bb090 (near: registers): sends the message 0x4001 with the local id to a player.
void __stdcall NetAPI_SendId(int to)
{
    NETSYSMSG m;

    if (g_NetAPI.init) {
        m.id = g_NetLocalId;
        m.type = 0x4001;
        NetAPI_SendTo2(&m, sizeof(m), to);
    }
}

// 0x5bb0d0
void *__stdcall NetAPI_Receive(void)
{
    if (!g_NetDriver)
        return 0;
    return g_NetDriver->Receive();
}

// 0x5bb0e0
int __stdcall NetAPI_Send(void *data, int size)
{
    if (!g_NetDriver)
        return 0;
    return g_NetDriver->Send(data, size);
}

// 0x5bb100
int __stdcall NetAPI_SendTo(void *data, int size, int to)
{
    if (!g_NetDriver)
        return 0;
    return g_NetDriver->SendTo(data, size, to);
}

// 0x5bb130
int __stdcall NetAPI_SendTo2(void *data, int size, int to)
{
    if (!g_NetDriver)
        return 0;
    return g_NetDriver->SendTo2(data, size, to);
}

// 0x5bb160
int __stdcall NetAPI_GetLocalId(int arg)
{
    if (!g_NetDriver)
        return 0;
    return g_NetDriver->GetLocalId(arg);
}

// 0x5bb180
char *__stdcall NetAPI_GetPlayerName(int id)
{
    if (!g_NetDriver)
        return 0;
    return g_NetDriver->GetPlayerName(id);
}

// 0x5bb1a0
int __stdcall NetAPI_SetPorts(short server, unsigned short local)
{
    if (!g_NetDriver)
        return 0;
    return g_NetDriver->SetPorts(server, local);
}

// 0x5bb1c0
int __stdcall NetAPI_SetPortMode(int mode)
{
    if (!g_NetDriver)
        return 0;
    return g_NetDriver->SetPortMode(mode);
}

// 0x5bb1e0
int __stdcall NetAPI_GetPort(unsigned long *port)
{
    if (!g_NetDriver)
        return 0;
    return g_NetDriver->GetPort(port);
}

// 0x5bb200
int __stdcall NetAPI_SetCompress(int on)
{
    if (!g_NetDriver)
        return 0;
    return g_NetDriver->SetCompress(on);
}

// 0x5bb220
int __stdcall NetAPI_GetPlayerAddrPort(int id, int *addr, unsigned short *port)
{
    if (!g_NetDriver) {
        *addr = 0;
        *port = 0;
        return 0;
    }
    return g_NetDriver->GetPlayerAddrPort(id, addr, port);
}

// 0x5bb260
int __stdcall NetAPI_SendRaw(void *data, int size, int to, short port)
{
    if (!g_NetDriver)
        return 0;
    return g_NetDriver->SendRaw(data, size, to, port);
}

// 0x5bb290
int __stdcall NetAPI_Service(void)
{
    if (!g_NetDriver)
        return 0;
    return g_NetDriver->Service();
}
