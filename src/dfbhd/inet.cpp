// inet.cpp -- the inet layer of the network library: the list of the
// memory blocks of the library (net_Alloc, net_Free) and its mutex, the
// driver of NetAPI for the sockets (g_InetDriver), NetFile.
// Reconstructed for dfsrc from dfbhd.exe (0x5bc920..0x5bd720).

#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "netlib.h"

// A mutex of the library (a handle in a block of its own).
class NetMutex {
public:
    HANDLE h;

    static NetMutex *Create(void);
    static void Destroy(NetMutex **m);
    int Lock(int timeout);
    int Unlock(void);
};

// The header of a memory block (0x10 bytes); the data and the name
// follow it.
struct NETBLOCK {
    NETBLOCK *next;                             // +0x00
    NETBLOCK *prev;                             // +0x04
    char *name;                                 // +0x08
    int size;                                   // +0x0c
};

// The list of the memory blocks (0x14 bytes, at 0xecdf68).
class NetMemList {
public:
    NetMutex *mutex;                            // +0x00
    NETBLOCK *tail;                             // +0x04
    NETBLOCK *head;                             // +0x08
    int count;                                  // +0x0c
    int total;                                  // +0x10

    NetMemList();
    ~NetMemList();
};

extern "C" char g_NoText[];                                  // 0x71e014, "" (dcb.cpp)

NetMemList g_NetMem;                                         // 0xecdf68 (0x5bc920: its initialiser)
extern "C" char *g_NetAllocName = g_NoText;               // 0x65e470
extern "C" int g_unk65e474 = 0;                              // 0x65e474

extern "C" {
int inet_Init(void);
void inet_Shutdown(void);
int inet_Open(NETOPEN *o);
void inet_Close(void);
int inet_Enum(void);
int inet_StopEnum(void);
int inet_Join(NETAPISESSION *s, const char *password);
int inet_Host(const char *name, int unused, int maxplayers, const char *password,
              int u0, int u1, int u2, int u3);
int inet_Leave(void);
int inet_CreatePlayer(const char *name, int host, void *data, int size);
int inet_DestroyPlayer(void);
int inet_Zero(void);
void *inet_Receive(void);
int inet_Send(void *data, int size);
int inet_SendTo(void *data, int size, int to);
char *inet_GetPlayerName(int id);
int inet_GetLocalId(void);
void inet_StopConnect(void);
int inet_SetPorts(short server, unsigned short local);
int inet_SetPortMode(int mode);
int inet_GetPort(unsigned long *port);
int inet_SetCompress(int on);
int inet_GetPlayerAddr(int id, int *addr);
int inet_SendRaw(void *data, int size, int to, short port);
int inet_Service(void);
int inet_GetPlayerAddrPort(int id, int *addr, unsigned short *port);
void inet_Update(void);
}

// 0x65e478: the driver of the sockets.
extern "C" NETDRIVER g_InetDriver = {
    inet_Init, inet_Shutdown, inet_Open, 0, 0, 0, inet_Close, inet_Enum,
    inet_StopEnum, inet_Join, inet_Host, inet_Leave, inet_CreatePlayer,
    inet_DestroyPlayer, inet_Zero, inet_Receive, inet_Send, inet_Send,
    inet_SendTo, inet_SendTo, (int (*)(void *, int))inet_Zero, inet_GetPlayerName,
    (int (*)(int, char *))inet_Zero,
    (int (*)(int))inet_GetLocalId, inet_StopConnect, inet_SetPorts, inet_SetPortMode,
    inet_GetPort, inet_SetCompress, inet_GetPlayerAddr, inet_SendRaw,
    inet_Service, inet_GetPlayerAddrPort, inet_Update,
};

extern "C" {
void *g_InetBuffer;                                          // 0xecdf84
char g_InetName[0x40];                                       // 0xecdf88
}

// 0x5bc960: a block of size bytes (flags 1: cleared) with the name.
extern "C" void *net_Alloc(int size, int flags, const char *name)
{
    NETBLOCK *b;
    char *data;

    if (size < 1)
        size = 1;
    if (!name)
        name = g_NetAllocName;
    b = (NETBLOCK *)malloc(strlen(name) + size + 0x11);
    if (!b)
        return 0;
    data = (char *)(b + 1);
    if (flags & 1)
        memset(data, 0, size);
    b->name = data + size;
    strcpy(b->name, name);
    b->size = size;
    if (g_NetMem.mutex)
        g_NetMem.mutex->Lock(-1);
    b->next = g_NetMem.head;
    b->prev = 0;
    if (b->next)
        b->next->prev = b;
    else
        g_NetMem.tail = b;
    if (b->prev)
        b->prev->next = b;
    else
        g_NetMem.head = b;
    g_NetMem.count++;
    g_NetMem.total += size;
    if (g_NetMem.mutex)
        g_NetMem.mutex->Unlock();
    return data;
}

// 0x5bca70
extern "C" void net_Free(void *p)
{
    NETBLOCK *b;

    if (!p)
        return;
    b = (NETBLOCK *)p - 1;
    if (g_NetMem.mutex)
        g_NetMem.mutex->Lock(-1);
    if (b->next)
        b->next->prev = b->prev;
    else
        g_NetMem.tail = b->prev;
    if (b->prev)
        b->prev->next = b->next;
    else
        g_NetMem.head = b->next;
    g_NetMem.count--;
    g_NetMem.total -= b->size;
    if (g_NetMem.mutex)
        g_NetMem.mutex->Unlock();
    free(b);
}

// 0x5bcb00
NetMemList::NetMemList()
{
    memset(this, 0, sizeof(*this));
    mutex = NetMutex::Create();
    tail = 0;
    head = 0;
    count = 0;
    total = 0;
}

// 0x5bcb30: frees the blocks that are left.
NetMemList::~NetMemList()
{
    while (tail)
        net_Free(tail + 1);
    NetMutex::Destroy(&mutex);
}

// 0x5bcb60
extern "C" int inet_Init(void)
{
    netsock_Init();
    g_InetBuffer = net_Alloc(0x8000, 0, "MessageBuffer (inet_Init)");
    if (!g_InetBuffer) {
        netsock_Shutdown();
        return 1;
    }
    return 0;
}

// 0x5bcb90
extern "C" void inet_Shutdown(void)
{
    netsock_Shutdown();
    net_Free(g_InetBuffer);
    g_InetBuffer = 0;
}

// 0x5bcbb0
extern "C" int inet_Open(NETOPEN *o)
{
    if (netsock_Open(o->name))
        return 1;
    g_NetAPI.state = 2;
    return 0;
}

// 0x5bcbe0
extern "C" void inet_Close(void)
{
    if (g_NetAPI.init && g_NetAPI.state) {
        netsock_Close();
        g_NetAPI.state = 0;
    }
}

// 0x5bcc10: a session that the search found (the callback of
// netsock_Enum): it goes to the list of NetAPI.
extern "C" void inet_EnumCallback(void *session, void *ctx)
{
    NETSESSIONDESC *d;
    GUID g;
    int password;

    d = (NETSESSIONDESC *)session;
    if (!d)
        return;
    g_NetAPI.GetGuid(&g);
    if (memcmp(&g, &d->guid, sizeof(GUID)))
        return;
    if (netapi_FindSession(&g_NetAPI, &d->instance))
        return;
    password = 0;
    if (d->flags & 8)
        password = 1;
    netapi_AddSession(&g_NetAPI, d->name, &d->instance, &d->guid, password,
        d->numplayers, d->maxplayers, d->uf0[0], d->uf0[1], d->uf0[2], d->uf0[3], 0, 0);
}

// 0x5bccb0
extern "C" int inet_Enum(void)
{
    GUID g;
    NETSESSIONDESC desc;

    if (!g_NetAPI.init)
        return -1;
    g_NetAPI.GetGuid(&g);
    desc.guid = g;
    netsock_Enum(&desc, 0, inet_EnumCallback, 0, 0);
    return 0;
}

// 0x5bcd30
extern "C" int inet_StopEnum(void)
{
    return netsock_StopEnum();
}

// 0x5bcd40: 0 joined, 1 (9) ?, -2 (0xf) ?, -3 (5) ?, -1 failed.
extern "C" int inet_Join(NETAPISESSION *s, const char *password)
{
    GUID g;
    NETSESSIONDESC desc;
    int r;

    if (!g_NetAPI.init)
        return -1;
    if (!s)
        return -1;
    inet_StopEnum();
    memset(&desc, 0, sizeof(desc));
    desc.size = sizeof(desc);
    desc.instance = s->instance;
    g_NetAPI.GetGuid(&g);
    desc.guid = g;
    if (password)
        strcpy(desc.password, password);
    else
        desc.password[0] = 0;
    g_NetIsHost = 0;
    r = netsock_Connect(&desc);
    if (r) {
        if (r == 9)
            return 1;
        if (r == 0xf)
            return -2;
        return r == 5 ? -3 : -1;
    }
    return 0;
}

// 0x5bce90
extern "C" int inet_Host(const char *name, int unused, int maxplayers, const char *password,
                         int u0, int u1, int u2, int u3)
{
    GUID g;
    NETSESSIONDESC desc;

    if (!g_NetAPI.init)
        return 0;
    memset(&desc, 0, sizeof(desc));
    desc.size = sizeof(desc);
    desc.flags = 7;
    desc.maxplayers = maxplayers;
    desc.uf0[0] = u0;
    desc.uf0[1] = u1;
    desc.uf0[2] = u2;
    desc.uf0[3] = u3;
    if (password)
        strcpy(desc.password, password);
    else
        desc.password[0] = 0;
    g_NetAPI.GetGuid(&g);
    desc.guid = g;
    strcpy(desc.name, name);
    netsock_Host(&desc);
    g_NetIsHost = 1;
    return 0;
}

// 0x5bcfd0
extern "C" int inet_Leave(void)
{
    return netsock_Leave();
}

// 0x5bcfe0
extern "C" int inet_CreatePlayer(const char *name, int host, void *data, int size)
{
    NETPLAYERINFO info;
    int flags;

    flags = 0;
    if (g_NetAPI.init) {
        if (host)
            flags = 1;
        memset(&info, 0, sizeof(info));
        strcpy(info.name, name);
        info.userbuffer = data;
        info.usersize = size;
        if (netsock_CreatePlayer(&g_NetPlayerId, &info, flags))
            return 1;
        if (host)
            g_NetLocalId = g_NetPlayerId;
    }
    return 0;
}

// 0x5bd0a0
extern "C" int inet_DestroyPlayer(void)
{
    if (g_NetAPI.init)
        netsock_DestroyPlayer(g_NetPlayerId);
    return 0;
}

// (0x44dbe0: the link folded it into an identical function of the game)
extern "C" int inet_Zero(void)
{
    return 0;
}

// 0x5bd0c0: a message of the socket layer to the application. The store
// of g_NetFromId comes first in the case 0x1050 (found by the permuter
// farm): then edi is pushed at the start and m stays in ecx, as in retail.
extern "C" void inet_SysMessage(NETSYSMSG *m)
{
    NETPLAYERINFO info;

    g_NetSysMsgs++;
    switch (m->type) {
    case 0x1050:
        g_NetFromId = m->id;
        g_NetPlayers++;
        g_NetAPI.joins++;
        memset(&info, 0, sizeof(info));
        netsock_GetPlayerInfo(g_NetFromId, &info);
        g_NetJoinUserData = info.userbuffer;
        g_NetJoinUserSize = info.usersize;
        if (g_NetAPI.onjoin) {
            g_NetAPI.onjoin();
            return;
        }
        break;
    case 0x1051:
        if (g_NetIsHost) {
            g_NetFromId = m->id;
            g_NetPlayers--;
            if (g_NetAPI.onremove) {
                g_NetAPI.onremove();
                return;
            }
        }
        break;
    case 0x1052:
        if (g_NetAPI.onsys52) {
            g_NetAPI.onsys52();
            return;
        }
        break;
    case 0x1053:
        if (g_NetAPI.onsys53) {
            g_NetAPI.onsys53(m->id);
            return;
        }
        break;
    }
}

// 0x5bd1d0 (near: retail keeps the 0 in esi, for the two stores of 0 and
// as `cmp %esi` for the tests of g_NetAPI.init and g_NetFromId; ours uses
// immediates and test. Tried in wave 2: == 0, a local zero, an inline
// helper for the two stores): the next message of a player (the messages
// of the socket layer are handled here).
extern "C" void *inet_Receive(void)
{
    int size;

    size = 0x8000;
    g_NetMsgData = g_InetBuffer;
    g_NetMsgSize = 0;
    if (!g_NetAPI.init)
        return 0;
    while (!netsock_Receive(g_InetBuffer, &size, &g_NetFromId)) {
        g_NetReceived++;
        g_NetMsgData = g_InetBuffer;
        g_NetMsgSize = size;
        if (g_NetFromId)
            return g_NetMsgData;
        inet_SysMessage((NETSYSMSG *)g_InetBuffer);
        g_NetMsgData = g_InetBuffer;
        g_NetMsgSize = 0;
    }
    return 0;
}

// 0x5bd270: 0 sent, 1 failed, 2 the queue stayed full.
extern "C" int inet_Send(void *data, int size)
{
    int r;

    if (!g_NetAPI.init)
        return 0;
    g_NetRetries = 0;
    while (g_NetRetries <= 0x800) {
        r = netsock_ClientSend(data, size);
        if (r != 0x10)
            return r != 0;
        g_NetRetries++;
        if (g_NetAPI.onbusy)
            g_NetAPI.onbusy();
    }
    return 2;
}

// 0x5bd2e0
extern "C" int inet_SendTo(void *data, int size, int to)
{
    int r;

    if (!g_NetAPI.init)
        return 0;
    g_NetRetries = 0;
    while (g_NetRetries <= 0x800) {
        r = netsock_HostSend(data, size, to);
        if (r != 0x10)
            return r != 0;
        g_NetRetries++;
        if (g_NetAPI.onbusy)
            g_NetAPI.onbusy();
    }
    return 2;
}

// 0x5bd360
extern "C" char *inet_GetPlayerName(int id)
{
    NETPLAYERINFO info;

    if (g_NetAPI.init && !netsock_GetPlayerInfo(id, &info)) {
#ifdef DFSRC_MODERN
        // the name has up to 0x80 bytes, g_InetName 0x40 (RETAIL_BUGS.md)
        strncpy(g_InetName, info.name, sizeof(g_InetName) - 1);
        g_InetName[sizeof(g_InetName) - 1] = 0;
#else
        strcpy(g_InetName, info.name);
#endif
        return g_InetName;
    }
    return 0;
}

// 0x5bd3d0
extern "C" int inet_GetLocalId(void)
{
    return netsock_GetLocalId(&g_NetLocalId) ? -2 : 0;
}

// 0x5bd3f0
extern "C" void inet_StopConnect(void)
{
    netsock_StopConnect();
}

// 0x5bd400
extern "C" int inet_SetPorts(short server, unsigned short local)
{
    return netsock_SetPorts(local, server) != 0;
}

// 0x5bd420
extern "C" int inet_SetPortMode(int mode)
{
    return netsock_SetPortMode(mode) != 0;
}

// 0x5bd440
extern "C" int inet_GetPort(unsigned long *port)
{
    return netsock_GetPort(port) != 0;
}

// 0x5bd460
extern "C" int inet_SetCompress(int on)
{
    return netsock_SetCompress(on) != 0;
}

// 0x5bd480
extern "C" int inet_GetPlayerAddr(int id, int *addr)
{
    int r;

    r = netsock_GetPlayerAddr(id, addr);
    if (!r)
        return 0;
    return r == 0xb ? 4 : 1;
}

// 0x5bd4b0
extern "C" int inet_GetPlayerAddrPort(int id, int *addr, unsigned short *port)
{
    int r;

    r = netsock_GetPlayerAddrPort(id, addr, port);
    if (!r)
        return 0;
    return r == 0xb ? 4 : 1;
}

// 0x5bd4e0: the server checks its connections once a second.
extern "C" void inet_Update(void)
{
    unsigned long t;

    if (g_NetSock.server.active && g_NetSock.server.state == 1) {
        t = GetTickCount();
        if (t > g_NetSock.lasttick + 1000) {
            netsock_ServiceConns();
            g_NetSock.lasttick = t;
        }
    }
}

// 0x5bd520
extern "C" int inet_SendRaw(void *data, int size, int to, short port)
{
    return netsock_SendTo(data, size, to, port);
}

// 0x5bd540
extern "C" int inet_Service(void)
{
    return netsock_Service();
}

// 0x5bd550
NetMutex *NetMutex::Create(void)
{
    HANDLE h;
    NetMutex *m;

    h = CreateMutex(0, 0, 0);
    if (!h)
        return 0;
    m = (NetMutex *)malloc(sizeof(NetMutex));
    if (!m) {
        CloseHandle(h);
        return 0;
    }
    m->h = h;
    return m;
}

// 0x5bd590
void NetMutex::Destroy(NetMutex **m)
{
    if (*m) {
        if ((*m)->h) {
            CloseHandle((*m)->h);
            (*m)->h = 0;
        }
        free(*m);
        *m = 0;
    }
}

// 0x5bd5d0
int NetMutex::Lock(int timeout)
{
    if (!h)
        return -1;
    if (timeout == -1)
        timeout = INFINITE;
    return WaitForSingleObject(h, timeout) ? -1 : 0;
}

// (0x446eb0: the link folded it into an identical function of the game)
int NetMutex::Unlock(void)
{
    if (!h)
        return -1;
    return ReleaseMutex(h) ? 0 : -1;
}

// 0x5bd600: 1 if name is one file (not a directory).
extern "C" int netfile_Exists(const char *name)
{
    WIN32_FIND_DATA fd;
    WIN32_FIND_DATA next;
    HANDLE h;

    h = FindFirstFile(name, &fd);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    if (FindNextFile(h, &next)) {
        FindClose(h);
        return 0;
    }
    if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
        FindClose(h);
        return 0;
    }
    FindClose(h);
    return 1;
}

// 0x5bd680: the file in a block of net_Alloc.
// near: only the sequence of the last two blocks. Retail has `je` to the
// success block, which is after the free and the shared close; ours has
// `jne` to the free, which is after the success block. The registers are
// retail's (f in esi, n in edi) because each failure has its own close
// and return.
// Tried, all with the same code: the success test first (r != -1 && r ==
// n) with the free after it, a goto to a success block at the end, two
// separate tests of r, nested tests, a goto fail for the first failures
// to a label at the end. A goto into the block of the free exchanges
// the registers. A local object that closes the file in its destructor
// and an inline function for the read give other code.
extern "C" void *netfile_Load(const char *name, int *size)
{
    HFILE f;
    LONG n;
    void *buf;
    long r;

    if (!name)
        return 0;
    f = _lopen(name, 0);
    if (f == HFILE_ERROR)
        return 0;
    n = _llseek(f, 0, 2);
    if (n == -1 || !n || _llseek(f, 0, 0) < 0) {
        _lclose(f);
        return 0;
    }
    buf = net_Alloc(n, 0, "file buffer (NetFile::Load)");
    if (!buf) {
        _lclose(f);
        return 0;
    }
    r = _hread(f, buf, n);
    if (r == -1 || r != n) {
        net_Free(buf);
        _lclose(f);
        return 0;
    }
    _lclose(f);
    if (size)
        *size = n;
    return buf;
}
