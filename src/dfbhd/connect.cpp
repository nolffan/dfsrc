// connect.cpp -- the client side of the socket layer of the network
// library: the join thread, the answers of the server, the queues of the
// client and the search for sessions.
// Reconstructed for dfsrc from dfbhd.exe (0x5c0990..0x5c18f0).

#include <process.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "netlib.h"
#include "dfsrc_net.h"

void *g_ConnectData;                                         // 0xee0458
int g_ConnectDataSize;                                       // 0xee045c

// 0x5c0990: sends the join request (0x1020) of the session.
void connect_SendJoin(int to)
{
    NETJOIN *p = (NETJOIN *)g_NetSock.sysbuffer;

    p->type = 0x1020;
    p->size = sizeof(NETJOIN);
    p->guid = g_NetSock.desc.guid;
    strcpy(p->name, g_NetSock.desc.password);
    p->id = g_NetSock.sessionid;
    socket_Send(g_NetSock.sysbuffer, p->size, to);
}

// 0x5c0a20
void connect_Join(int addr, short port)
{
    g_NetSock.server.state = 2;
    g_NetSock.server.active = 1;
    g_NetSock.server.joinaddr = addr;
    if (g_NetSock.direct) {
        g_NetSock.connect.serveraddr = addr;
        g_NetSock.serverport = port;
    } else {
        g_NetSock.connect.serveraddr = g_NetSock.localaddr;
    }
    connect_Begin();
}

// 0x5c0a70: the answer of the server to the join request.
// near: registers: retail keeps size in ebx and r in ebp. The local n gives
// retail's add of -0x14 (size -= 0x14 gives sub). Tried (no change): other
// names of n, r and size; n in the block; the size test as its own if.
void connect_HandleJoinReply(int addr, int port, NETJOINREPLY *r, int size)
{
    void *p;
    int n;

    if (size < sizeof(NETJOINREPLY) || r->size < sizeof(NETJOINREPLY)
        || r->type != 0x1021 || r->key != g_NetSock.sessionid)
        return;
    if (r->result == 1) {
        if (g_ConnectData) {
            net_Free(g_ConnectData);
            g_ConnectData = 0;
        }
        n = size - sizeof(NETJOINREPLY);
        g_ConnectDataSize = 0;
        if (n > 0) {
            p = net_Alloc(n, 0, "connect_data_ptr");
            if (p) {
                memcpy(p, r + 1, n);
                g_ConnectDataSize = n;
                g_ConnectData = p;
            }
        }
        g_NetSock.connect.hostid = r->hostid;
        g_NetSock.connect.key = r->key;
        g_NetSock.connect.seed = r->seed;
        connect_Join(addr, port);
        g_NetSock.connectresult = 0;
        g_NetSock.connectdone = 1;
        return;
    }
    if (r->result == 2) {
        g_NetSock.connect.hostid = -1;
        if (r->reason == 1)
            g_NetSock.connectresult = 0xf;
        else
            g_NetSock.connectresult = r->reason == 3 ? 5 : 0x300;
    }
    g_NetSock.connectdone = 1;
}

// 0x5c0bb0: the address of the session that the search found.
int connect_FindSession(NETSESSIONDESC *desc)
{
    NETSESSION *s;
    int i;

    s = (NETSESSION *)g_NetSock.sessionbuffer;
    for (i = 0; i < 0x20; i++, s++) {
        if (s->used && !memcmp(&s->desc.instance, &desc->instance, sizeof(GUID))) {
            g_NetSock.sessionaddr = s->addr;
            if (g_NetSock.direct)
                g_SendPort = s->port;
            return 1;
        }
    }
    return 0;
}

// 0x5c0c20: the join thread: sends the join request each second until
// the server answers.
void connect_Thread(void *arg)
{
    u_long from;
    int size;
    int port;

    while (!g_NetSock.connectdone) {
        while (socket_Pending()) {
            socket_Receive(g_NetSock.sysbuffer, g_NetSock.buffersize, &from, (unsigned short *)&port, &size);
            if (from)
                connect_HandleJoinReply(from, port, (NETJOINREPLY *)g_NetSock.sysbuffer, size);
        }
        connect_SendJoin(g_NetSock.sessionaddr);
        if (g_NetSock.connectdone)
            break;
        Sleep(1000);
    }
    if (g_NetSock.stopconnect)
        g_NetSock.connecting = 0;
    _endthread();
}

// 0x5c0ce0
int connect_Start(void)
{
    g_NetSock.connectdone = 0;
    g_NetSock.stopconnect = 0;
    memset(&g_NetSock.connect, 0, sizeof(g_NetSock.connect));
    _beginthread(connect_Thread, 0, 0);
    g_NetSock.connecting = 1;
    g_NetSock.connectresult = 9;
    return 0;
}

// 0x5c0d30: the answer to the creation of our player.
void connect_HandleCreateReply(NETCREATEREPLY *r)
{
    if (!g_NetSock.connect.joining)
        return;
#ifdef DFSRC_MODERN
    // a success with another key is not the answer to our request; retail
    // ends the wait with it (RETAIL_BUGS.md). A failure ends the wait, as
    // in retail.
    if (r->result == 0 && g_NetSock.connect.key != r->key)
        return;
#endif
    g_NetSock.connect.joining = 0;
    g_NetSock.connect.result = r->result;
    g_NetSock.connect.id = 0;
    g_NetSock.connect.done = 1;
    if (r->result == 0 && g_NetSock.connect.key == r->key) {
        g_NetSock.connect.joining = 0;
        g_NetSock.connect.result = r->result;
        g_NetSock.connect.id = r->id;
        g_NetSock.connect.done = 1;
    }
}

// 0x5c0da0: a message of the server.
void connect_HandleData(NETMSG *m, int from)
{
    if (!g_NetSock.stopclientdata && g_NetSock.connect.key == m->key) {
        que_Add(m + 1, m->size - 0x10, &g_NetSock.connect.recvq, g_NetSock.connect.hostid, 0, 1);
        connect_Update();
    }
}

// 0x5c0df0
void connect_DestroyDone(int result)
{
    g_NetSock.connect.destroying = 0;
    g_NetSock.connect.destroyresult = result;
    g_NetSock.connect.destroydone = 1;
}

// 0x5c0e10
void connect_HandleDestroyReply(NETDESTROY *r)
{
    if (r->seed == g_NetSock.connect.key && g_NetSock.connect.destroying)
        connect_DestroyDone(r->id);
}

// 0x5c0e40
void connect_LeaveDone(int result)
{
    g_NetSock.connect.leaving = 0;
    g_NetSock.connect.leaveresult = result;
    g_NetSock.connect.leavedone = 1;
}

// 0x5c0e60
void connect_HandleDisconnect(NETDISCONNECT *r)
{
    if (r->key == g_NetSock.connect.key && g_NetSock.connect.leaving)
        connect_LeaveDone(r->reason);
}

// 0x5c0e90: the server ends (0x1052).
void connect_HandleShutdown(void)
{
    NETMSGHDR *msg;

    msg = (NETMSGHDR *)g_NetSock.sysbuffer;
    msg->type = 0x1052;
    msg->size = 4;
    que_Add(msg, 4, &g_NetSock.connect.recvq, 0, 0, 0);
    g_NetSock.connect.serverdown = 1;
    connect_Update();
}

// 0x5c0ed0: a message of the server, in the system buffer.
void connect_Dispatch(int from)
{
    void *msg;

    if (from != g_NetSock.server.joinaddr)
        return;
    msg = g_NetSock.sysbuffer;
    switch (((NETMSGHDR *)msg)->type) {
    case 0x1031:
        connect_HandleCreateReply((NETCREATEREPLY *)msg);
        break;
    case 0x1033:
        connect_HandleDestroyReply((NETDESTROY *)msg);
        break;
    case 0x1041:
        connect_HandleDisconnect((NETDISCONNECT *)msg);
        break;
    case 0x1052:
        connect_HandleShutdown();
        break;
    case 0x1081:
        connect_HandleData((NETMSG *)msg, from);
        break;
    case 0x1012:
        netsock_PingReply((NETPINGREPLY *)msg);
        break;
    case 0x1072:
        netsock_Nop(msg);
        break;
    case 0x1021:
    case 0x1071:
        break;
    default:
        g_NetAPI.clientbadmsgs++;
        break;
    }
    g_NetSock.connect.idle = 0;
    g_NetSock.connect.idlecount = 0;
}

// 0x5c1050: the creation of our player (0x1030).
void connect_SendCreate(void)
{
    NETCREATE *m;

    m = (NETCREATE *)g_NetSock.sysbuffer;
    m->type = 0x1030;
    m->size = sizeof(NETCREATE);
    m->seed = g_NetSock.connect.seed;
    m->u08 = g_NetSock.connect.joins;
    m->info = g_NetSock.connect.info;
    if (g_NetSock.connect.info.usersize) {
        m->size = (unsigned short)(g_NetSock.connect.info.usersize + sizeof(NETCREATE));
        memcpy((char *)g_NetSock.sysbuffer + sizeof(NETCREATE), g_NetSock.connect.info.userbuffer, g_NetSock.connect.info.usersize);
    }
    socket_Send(g_NetSock.sysbuffer, m->size, g_NetSock.server.joinaddr);
}

// 0x5c10e0
void connect_SendDestroy(void)
{
    NETDESTROY *m;

    m = (NETDESTROY *)g_NetSock.sysbuffer;
    m->type = 0x1032;
    m->size = sizeof(NETDESTROY);
    m->seed = g_NetSock.connect.seed;
    m->id = g_NetSock.connect.destroyid;
    socket_Send(g_NetSock.sysbuffer, sizeof(NETDESTROY), g_NetSock.server.joinaddr);
}

// 0x5c1120
void connect_SendLeave(void)
{
    NETSYSMSG *m;

    m = (NETSYSMSG *)g_NetSock.sysbuffer;
    m->type = 0x1040;
    m->size = sizeof(NETSYSMSG);
    m->id = g_NetSock.connect.seed;
    socket_Send(g_NetSock.sysbuffer, sizeof(NETSYSMSG), g_NetSock.server.joinaddr);
}

// 0x5c1160
void connect_RetryCreate(void)
{
    if (g_NetSock.connect.createtime > 1000) {
        g_NetSock.connect.createtime = 0;
        connect_SendCreate();
    }
    g_NetSock.connect.createtime++;
}

// 0x5c1190
void connect_RetryDestroy(void)
{
    if (g_NetSock.connect.serverdown) {
        connect_DestroyDone(2);
        return;
    }
    if (g_NetSock.connect.destroytime > 500) {
        g_NetSock.connect.destroytime = 0;
        connect_SendDestroy();
    }
    g_NetSock.connect.destroytime++;
    if (++g_NetSock.connect.destroytries > 0x4b)
        connect_DestroyDone(2);
}

// 0x5c11f0
void connect_RetryLeave(void)
{
    if (g_NetSock.connect.serverdown) {
        connect_LeaveDone(2);
        return;
    }
    if (g_NetSock.connect.leavetime > 0x19) {
        g_NetSock.connect.leavetime = 0;
        connect_SendLeave();
    }
    g_NetSock.connect.leavetime++;
    if (++g_NetSock.connect.leavetries > 0x4b)
        connect_LeaveDone(2);
}

// 0x5c1240: tells the application that the server is silent (0x1053).
void connect_PostIdle(int seconds)
{
    NETSYSMSG *msg;

    msg = (NETSYSMSG *)g_NetSock.sysbuffer;
    msg->type = 0x1053;
    msg->size = sizeof(NETSYSMSG);
    msg->id = seconds;
    que_Add(msg, sizeof(NETSYSMSG), &g_NetSock.connect.recvq, 0, 0, 0);
    connect_Update();
}

// 0x5c1280
void connect_SendQueued(void)
{
    int port;
    int addr;
    int size;

    while (que_Get(g_NetSock.sysbuffer, &size, &g_NetSock.connect.sendq, &addr, &port))
        socket_SendPort(g_NetSock.sysbuffer, size, addr, port);
}

// 0x5c12f0
void connect_StartQueues(void)
{
    g_NetSock.connect.running = 1;
    g_NetSock.connect.lasttick = GetTickCount();
}

// 0x5c1310: receives and handles the datagrams of the server.
void connect_Receive(void)
{
    unsigned short port;
    u_long from;
    int size;
    int keep;

    if (g_NetSock.connect.stop)
        return;
    while (socket_Pending()) {
        socket_Receive(g_NetSock.sysbuffer, g_NetSock.buffersize, &from, &port, &size);
        if (g_NetSock.losepackets)
            keep = (rand() >> 4) & g_NetSock.losepackets;
        else
            keep = 1;
        if (from && keep)
            connect_Dispatch(from);
    }
}

// 0x5c1390: the retries, the silence of the server and the ping.
void connect_Update(void)
{
    unsigned long t;

    if (g_NetSock.connect.stop)
        return;
    connect_SendQueued();
    if (g_NetSock.connect.joining)
        connect_RetryCreate();
    if (g_NetSock.connect.destroying)
        connect_RetryDestroy();
    if (g_NetSock.connect.leaving)
        connect_RetryLeave();
    t = GetTickCount();
    if (t > g_NetSock.connect.lasttick + 1000) {
        g_NetSock.connect.lasttick = t;
        if (++g_NetSock.connect.idle > 0xf && !g_NetSock.connect.serverdown
            && ++g_NetSock.connect.idlecount >= 0xf) {
            g_NetSock.connect.idlecount = 0;
            connect_PostIdle(g_NetSock.connect.idle);
        }
    }
    netsock_Ping(t);
    if (g_NetTimeout && g_NetSock.connect.idle > (unsigned long)g_NetTimeout && !g_NetSock.connect.serverdown)
        connect_HandleShutdown();
}

// 0x5c1460
void connect_FreeQueues(void)
{
    que_Free(&g_NetSock.connect.recvq);
    que_Free(&g_NetSock.connect.sendq);
    g_NetSock.connect.running = 0;
}

// 0x5c1490
int connect_Stop(void)
{
    g_NetSock.connect.stop = 1;
    if (g_NetSock.connect.running)
        connect_FreeQueues();
    return 0;
}

// 0x5c14b0
int connect_Begin(void)
{
    connect_Stop();
    g_NetSock.connect.running = 0;
    g_NetSock.connect.stop = 0;
    que_Init(&g_NetSock.connect.recvq);
    que_Init(&g_NetSock.connect.sendq);
    netsock_LoadLosePackets();
    connect_StartQueues();
    return 0;
}

// 0x5c14f0: the search request (0x1010); with the direct addressing, to
// 16 ports 0x1000 apart.
void connect_SendEnum(int to)
{
    NETENUMREQ *m;
    short port;
    int i;

    m = (NETENUMREQ *)g_NetSock.sysbuffer;
    m->type = 0x1010;
    m->size = sizeof(NETENUMREQ);
    m->guid = g_NetSock.enumguid;
    m->version = 0x10004;
    if (g_NetSock.direct) {
        port = g_SendPort;
        for (i = 0; i < 16; i++) {
            socket_Send(g_NetSock.sysbuffer, m->size, to);
            g_SendPort += 0x1000;
        }
        g_SendPort = port;
        return;
    }
    socket_Send(g_NetSock.sysbuffer, sizeof(NETENUMREQ), to);
}

// 0x5c15a0: announces the session to the master server.
void connect_SendHeartbeat(void)
{
    int on;
    int addr;
    int port;
    int laddr;
    int lport;
    NETHEARTBEAT m;

    on = g_NetAPI.master.on;
    addr = g_NetAPI.master.addr;
    port = g_NetAPI.master.port;
    laddr = g_NetAPI.master.localaddr;
    lport = g_NetAPI.master.localport;
    if (on && addr && port && laddr && lport) {
        memset(&m, 0, sizeof(m));
        m.u00 = 0;
        m.type = 0x40;
        m.addr = laddr;
        m.port = lport;
        m.key = g_NetAPI.master.key;
        socket_SendPort(&m, sizeof(m), addr, port);
    }
}

// 0x5c1620
NETSESSION *connect_FindSessionAddr(int addr, short port)
{
    NETSESSION *s;
    int i;

    s = (NETSESSION *)g_NetSock.sessionbuffer;
    for (i = 0; i < 0x20; i++, s++) {
        if (s->addr == addr && s->port == port)
            return s;
    }
    return 0;
}

// 0x5c1650
NETSESSION *connect_FreeSession(void)
{
    NETSESSION *s;
    int i;

    s = (NETSESSION *)g_NetSock.sessionbuffer;
    for (i = 0; i < 0x20; i++, s++) {
        if (!s->used) {
            s->desc.instance.Data1 = i + 0x100;
            return s;
        }
    }
    return 0;
}

// 0x5c1680: a session that the search found. Without an instance GUID,
// the address and the port make one.
void connect_AddSession(NETSESSIONDESC *desc, int addr, short port)
{
    NETSESSION *s;
    int r;
    GUID zero;

    s = connect_FindSessionAddr(addr, port);
    if (!s) {
        s = connect_FreeSession();
        if (!s)
            return;
    }
    s->desc = *desc;
    s->addr = addr;
    s->port = port;
    s->u10c = 0;
    s->used = 1;
    memset(&zero, 0, sizeof(zero));
    r = memcmp(&s->desc.instance, &zero, sizeof(zero));
    if (r == 0) {
        s->desc.instance.Data1 = addr;
        s->desc.instance.Data2 = port;
    }
}

// 0x5c1720: gives each session to the callback of the search.
void connect_ListSessions(void)
{
    NETSESSION *s;
    int i;

    s = (NETSESSION *)g_NetSock.sessionbuffer;
    for (i = 0; i < 0x20; i++, s++) {
        if (s->used)
            g_NetSock.enumcallback(&s->desc, g_NetSock.enumctx);
    }
}

// 0x5c1760: the answer (0x1011) to the search request.
void connect_HandleEnumReply(int addr, short port)
{
    NETENUMREPLY *r;

    r = (NETENUMREPLY *)g_NetSock.sysbuffer;
    if (r->type == 0x1011 && r->size == sizeof(NETENUMREPLY)
        && !memcmp(&r->desc.guid, &g_NetSock.enumguid, sizeof(GUID)))
        connect_AddSession(&r->desc, addr, port);
}

// 0x5c17b0: the search thread: sends the search request each 2 seconds.
void connect_EnumThread(void *arg)
{
    u_long from;
    int port;
    int size;
    NETHOST *h;
    unsigned int n;

    n = 0;
    connect_SendHeartbeat();
    connect_SendEnum(g_NetSock.localaddr);
    for (h = g_NetHosts; h; h = h->next)
        connect_SendEnum(h->addr);
#ifdef DFSRC_MODERN
    // the search for "LAN IP" games (the broadcast) also asks the servers
    // of network.cfg and of the list of the master server
    if (g_NetSock.direct)
        DfsrcNetEnum(1);
#endif
    while (!g_NetSock.stopenum) {
        while (socket_Pending()) {
            socket_Receive(g_NetSock.sysbuffer, g_NetSock.buffersize, &from, (unsigned short *)&port, &size);
#ifdef DFSRC_MODERN
            if (from && DfsrcNetHandle(g_NetSock.sysbuffer, size, from, port))
                continue;
#endif
            if (from)
                connect_HandleEnumReply(from, port);
        }
        if (++n > 100) {
            n = 0;
            connect_SendHeartbeat();
            connect_SendEnum(g_NetSock.localaddr);
            for (h = g_NetHosts; h; h = h->next)
                connect_SendEnum(h->addr);
#ifdef DFSRC_MODERN
            if (g_NetSock.direct)
                DfsrcNetEnum(0);
#endif
        }
        Sleep(20);
        connect_ListSessions();
    }
    g_NetSock.enumrunning = 0;
    _endthread();
}

// 0x5c18b0
int connect_StartEnum(void)
{
    g_NetSock.stopenum = 0;
    memset(g_NetSock.sessionbuffer, 0, 0x2200);
    _beginthread(connect_EnumThread, 0, 0);
    g_NetSock.enumrunning = 1;
    return 0;
}
