// netsock.cpp -- the socket layer of the network library ("NetSock"): the
// options files (_nstmout.txt, _nsinv.txt, _nsnoj.txt), the open and the
// close of the socket, the host and the join of a session, the players and
// the connections of the server, the messages of the session.
// Reconstructed for dfsrc from dfbhd.exe (0x5bd720..0x5bfb40).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "netlib.h"

int g_NetTimeout = 0x78;                                     // 0x65e53c
int g_NetJoinable = 1;                                       // 0x65e540

NETSOCK g_NetSock;                                           // 0xecdfc8
int g_NetInvisible;                                          // 0xece40c

// 0x5bd720: the time-out of the connections from _nstmout.txt ("0",
// "NEVER" or "NONE": no time-out).
void netsock_LoadTimeout(void)
{
    int size;
    char buf[0x200];
    char *data;

    g_NetTimeout = 0x78;
    if (!netfile_Exists("_nstmout.txt"))
        return;
    data = (char *)netfile_Load("_nstmout.txt", &size);
    if (!data)
        return;
    net_StrCopy(buf, data, 0x1ff);
    net_Free(data);
    if (gate_StrEqual(buf, "0")) {
        g_NetTimeout = 0;
        return;
    }
    if (gate_StrEqual(buf, "NEVER")) {
        g_NetTimeout = 0;
        return;
    }
    if (gate_StrEqual(buf, "NONE")) {
        g_NetTimeout = 0;
        return;
    }
    size = atoi(buf);
    if (size >= 0)
        g_NetTimeout = size;
}

// 0x5bd810
void netsock_LoadInvisible(void)
{
    g_NetInvisible = 0;
    if (netfile_Exists("_nsinv.txt"))
        g_NetInvisible = 1;
}

// 0x5bd840
void netsock_LoadJoinable(void)
{
    g_NetJoinable = 1;
    if (netfile_Exists("_nsnoj.txt"))
        g_NetJoinable = 0;
}

// 0x5bd870
int netsock_Init(void)
{
    netsock_LoadTimeout();
    netsock_LoadInvisible();
    netsock_LoadJoinable();
    memset(&g_NetSock, 0, sizeof(g_NetSock));
    g_NetSock.init = 1;
    g_NetSock.sysbuffer = net_Alloc(0x10000, 0, "NetSock.sys_buffer");
    g_NetSock.userbuffer = net_Alloc(0x10000, 0, "NetSock.user_buffer");
    g_NetSock.buffersize = 0x10000;
    g_NetSock.sessionbuffer = net_Alloc(0x2200, 0, "NetSock.enumthread.SessionBuffer");
    memset(g_NetSock.sessionbuffer, 0, 0x2200);
    g_NetSock.localport = 0xf22;
    g_NetSock.serverport = 0xf22;
    return 0;
}

// 0x5bd910
int netsock_SetPorts(unsigned short local, short server)
{
    if (!g_NetSock.init)
        return 1;
    g_NetSock.localport = local;
    g_NetSock.serverport = server;
    return 0;
}

// 0x5bd940
int netsock_SetPortMode(int mode)
{
    if (!g_NetSock.init)
        return 1;
    g_NetSock.portmode = mode;
    return 0;
}

// 0x5bd960
int netsock_GetPort(unsigned long *port)
{
    if (!g_NetSock.init)
        return 1;
    if (!port)
        return 2;
    *port = g_NetSock.localport;
    return 0;
}

// 0x5bd990: opens the socket; name is the local address.
int netsock_Open(const char *name)
{
    int r;

    if (!g_NetSock.init)
        return 1;
    if (g_NetSock.enumrunning)
        netsock_StopEnum();
    if (name) {
        strcpy(g_NetSock.localname, name);
        g_NetSock.localaddr = net_Address(name, 1);
        g_NetSock.direct = g_NetSock.localaddr == -1;
    } else {
        g_NetSock.localname[0] = 0;
    }
    if (!g_NetSock.open) {
        if (g_NetSock.portmode)
            r = socket_Init(2, &g_NetSock.localport, g_NetSock.serverport);
        else
            r = socket_Init(1, &g_NetSock.localport, g_NetSock.serverport);
        if (r == 0) {
            g_NetSock.open = 1;
            compress_Init(0);
        } else {
            return 0x100;
        }
    }
    return 0;
}

// 0x5bda60
int netsock_Close(void)
{
    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (g_NetSock.server.active)
        netsock_Leave();
    if (g_NetSock.enumrunning)
        netsock_StopEnum();
    socket_Shutdown();
    g_NetSock.open = 0;
    return 0;
}

// 0x5bdab0
int netsock_Shutdown(void)
{
    int r;

    r = netsock_Close();
    g_NetSock.init = 0;
    net_Free(g_NetSock.sysbuffer);
    g_NetSock.sysbuffer = 0;
    net_Free(g_NetSock.userbuffer);
    g_NetSock.userbuffer = 0;
    net_Free(g_NetSock.sessionbuffer);
    g_NetSock.sessionbuffer = 0;
    return r;
}

// 0x5bdb00: hosts the session of desc.
int netsock_Host(NETSESSIONDESC *desc)
{
    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (!desc)
        return 2;
    if (desc->size != sizeof(NETSESSIONDESC))
        return 0x1000;
    memset(&g_NetSock.server, 0, sizeof(g_NetSock.server));
    g_NetSock.server.desc = *desc;
    g_NetSock.server.desc.numplayers = 0;
    if (g_NetSock.server.desc.name[0])
        g_NetSock.server.desc.flags |= 8;
    g_NetSock.players = (NETPLAYER *)net_Alloc(desc->maxplayers * sizeof(NETPLAYER), 0, "NetSock.serverthread.netsockplayerarray");
    if (!g_NetSock.players)
        return 3;
    g_NetSock.conns = (NETCONN *)net_Alloc(desc->maxplayers * sizeof(NETCONN), 0, "NetSock.serverthread.netsockconnectionarray");
    if (!g_NetSock.conns) {
        net_Free(g_NetSock.players);
        g_NetSock.players = 0;
        return 3;
    }
    memset(g_NetSock.players, 0, desc->maxplayers * sizeof(NETPLAYER));
    memset(g_NetSock.conns, 0, desc->maxplayers * sizeof(NETCONN));
    g_NetSock.seed = net_RandomSeed();
    netsock_NewConn(-1, -1, -1);
    netsock_InitQueues();
    g_NetSock.server.state = 1;
    g_NetSock.server.active = 1;
    return 0;
}

// 0x5bdc60: joins the session of desc. While the connection runs, it
// gives its state (9).
int netsock_Connect(NETSESSIONDESC *desc)
{
    int r;

    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (!desc)
        return 2;
    if (desc->size != sizeof(NETSESSIONDESC))
        return 0x1000;
    if (g_NetSock.connecting) {
        r = g_NetSock.connectresult;
        if (r != 9)
            g_NetSock.connecting = 0;
        return r;
    }
    memset(&g_NetSock.server, 0, sizeof(g_NetSock.server));
    g_NetSock.desc = *desc;
    g_NetSock.sessionid = net_RandomSeed();
    if (!connect_FindSession(desc))
        return 10;
    socket_Reopen();
    connect_Start();
    return g_NetSock.connectresult;
}

// 0x5bdd10
void netsock_StopConnect(void)
{
    if (g_NetSock.connecting) {
        g_NetSock.stopconnect = 1;
        g_NetSock.u168 = 1;
        do
            Sleep(10);
        while (g_NetSock.connecting);
    }
}

// 0x5bdd40: a free player, and its id.
NETPLAYER *netsock_FreePlayer(int *id)
{
    NETPLAYER *p;
    unsigned long i;

    p = g_NetSock.players;
    for (i = 0; i < g_NetSock.server.desc.maxplayers; i++, p++) {
        if (!p->used) {
            *id = i + 0x10000;
            return p;
        }
    }
    return 0;
}

// 0x5bdd80
NETPLAYER *netsock_NewPlayer(int *id, NETPLAYERINFO *info, int flags, int ctx, NETCONN *conn)
{
    int n;
    NETPLAYER *p;

    p = netsock_FreePlayer(&n);
    if (!p)
        return 0;
    memset(p, 0, sizeof(NETPLAYER));
    p->info = *info;
    if (p->info.usersize) {
        p->info.userbuffer = net_Alloc(p->info.usersize, 0, "player->Data.UserBuffer");
        memcpy(p->info.userbuffer, info->userbuffer, p->info.usersize);
    } else {
        p->info.userbuffer = 0;
    }
    p->used = 1;
    p->ctx = ctx;
    p->id = n;
    p->conn = conn;
    if (conn) {
        conn->player = 1;
        conn->ctx = ctx;
    }
    *id = n;
    if (flags & 1)
        g_NetSock.localplayer = p;
    if (!p->info.custid[0] && p->conn)
        sprintf(p->info.custid, "%08x:%04x", p->conn->addr, p->conn->port);
    return p;
}

// 0x5bde80
int netsock_AddPlayer(int *id, NETPLAYERINFO *info, int flags)
{
    if (netsock_NewPlayer(id, info, flags, 0, 0))
        g_NetSock.server.desc.numplayers++;
    return 0;
}

// 0x5bdeb0: the customer id of CUST_ID.DAT.
void netsock_ReadCustId(NETPLAYERINFO *info)
{
    char buf[16];
    FILE *f;
    int n;

    memset(info->custid, 0, sizeof(info->custid));
    f = fopen("CUST_ID.DAT", "r");
    if (f) {
        if (fgets(buf, 16, f)) {
            n = strlen(buf);
            if (buf[n - 1] == '\n')
                buf[n - 1] = 0;
            if (n > 15)
                n = 15;
            memcpy(info->custid, buf, n);
        }
        fclose(f);
    }
}

// 0x5bdf50: a player of a client: the server makes it.
int netsock_JoinPlayer(int *id, NETPLAYERINFO *info, int flags)
{
    g_NetSock.connect.joins++;
    g_NetSock.connect.done = 0;
    g_NetSock.connect.info = *info;
    netsock_ReadCustId(&g_NetSock.connect.info);
    g_NetSock.connect.joining = 1;
    while (!g_NetSock.connect.done) {
        connect_Receive();
        connect_Update();
        Sleep(0);
    }
    *id = g_NetSock.connect.id;
    return g_NetSock.connect.result == 1 ? 5 : 0;
}

// 0x5bdfe0
int netsock_CreatePlayer(int *id, NETPLAYERINFO *info, int flags)
{
    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (!id)
        return 2;
    if (!info)
        return 2;
    if (!g_NetSock.server.active)
        return 4;
    if (g_NetSock.server.state == 1) {
        netsock_AddPlayer(id, info, flags);
        return 0;
    }
    netsock_JoinPlayer(id, info, flags);
    return 0;
}

// 0x5be060
void netsock_EndHost(void)
{
    netsock_SendShutdown();
    netsock_StopQueues();
    netsock_RemoveAllPlayers();
    net_Free(g_NetSock.players);
    g_NetSock.players = 0;
    net_Free(g_NetSock.conns);
    g_NetSock.conns = 0;
    g_NetSock.server.active = 0;
}

// 0x5be0b0
void netsock_EndJoin(void)
{
    g_NetSock.connect.leavedone = 0;
    g_NetSock.connect.leavetime = 0x10000;
    g_NetSock.connect.leaving = 1;
    do {
        connect_Receive();
        connect_Update();
        Sleep(0);
    } while (!g_NetSock.connect.leavedone);
    connect_Stop();
    g_NetSock.server.active = 0;
}

// 0x5be100
int netsock_Leave(void)
{
    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (!g_NetSock.server.active)
        return 4;
    if (g_NetSock.server.state == 1) {
        netsock_EndHost();
        return 0;
    }
    netsock_EndJoin();
    return 0;
}

// 0x5be150: starts the search for the sessions of desc's GUID; the
// callback gets each session.
int netsock_Enum(NETSESSIONDESC *desc, int unused, NETENUMCALLBACK callback, void *ctx, int arg)
{
    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (!desc)
        return 2;
    if (!callback)
        return 2;
    if (g_NetSock.server.active)
        return 6;
    if (g_NetSock.enumrunning) {
        connect_ListSessions();
        return 7;
    }
    netsock_StopConnect();
    g_NetSock.enumcallback = callback;
    g_NetSock.enumctx = ctx;
    g_NetSock.enumarg = arg;
    g_NetSock.enumguid = desc->guid;
    connect_StartEnum();
    return 0;
}

// 0x5be210
int netsock_StopEnum(void)
{
    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (!g_NetSock.enumrunning)
        return 8;
    g_NetSock.stopenum = 1;
    do
        Sleep(0);
    while (g_NetSock.enumrunning);
    return 0;
}

// 0x5be260
NETPLAYER *netsock_GetPlayer(unsigned long id)
{
    id -= 0x10000;
    if (id >= g_NetSock.server.desc.maxplayers)
        return 0;
    return g_NetSock.players[id].used ? &g_NetSock.players[id] : 0;
}

// 0x5be2a0
int netsock_HostPlayerInfo(int id, NETPLAYERINFO *info)
{
    NETPLAYER *p;

    p = netsock_GetPlayer(id);
    if (!p)
        return 0xb;
    memcpy(info, p, 0x88);
    return 0;
}

// 0x5be2d0
int netsock_SendTo(void *data, int size, int to, short port)
{
    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    return socket_SendPort(data, size, to, port);
}

// (0x44dbe0: the link folded it into an identical function of the game)
int netsock_ClientPlayerInfo(int id, NETPLAYERINFO *info)
{
    return 0;
}

// 0x5be310
int netsock_GetPlayerInfo(int id, NETPLAYERINFO *info)
{
    if (info)
        memset(info, 0, sizeof(NETPLAYERINFO));
    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (!g_NetSock.server.active)
        return 4;
    if (!info)
        return 2;
    if (g_NetSock.server.state == 1)
        return netsock_HostPlayerInfo(id, info);
    return netsock_ClientPlayerInfo(id, info);
}

// 0x5be390
int netsock_HostDestroyPlayer(int id)
{
    NETPLAYER *p;

    p = netsock_GetPlayer(id);
    if (!p)
        return 0xb;
    netsock_RemovePlayer(p);
    return 0;
}

// 0x5be3c0
int netsock_ClientDestroyPlayer(int id)
{
    g_NetSock.connect.destroyid = id;
    g_NetSock.connect.destroytime = 0x10000;
    g_NetSock.connect.destroydone = 0;
    g_NetSock.connect.destroying = 1;
    do {
        connect_Receive();
        connect_Update();
        Sleep(0);
    } while (!g_NetSock.connect.destroydone);
    return 0;
}

// 0x5be410
int netsock_DestroyPlayer(int id)
{
    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (!g_NetSock.server.active)
        return 4;
    if (g_NetSock.server.state == 1)
        return netsock_HostDestroyPlayer(id);
    return netsock_ClientDestroyPlayer(id);
}

// 0x5be470
int netsock_HostReceive(void *data, int *size, int *from)
{
    int user;
    int n;

    netsock_Poll();
    if (!que_Get(data, &n, &g_NetSock.recvq, &user, 0))
        return 0xc;
    *from = user;
    *size = n;
    return 0;
}

// 0x5be4c0
int netsock_ClientReceive(void *data, int *size, int *from)
{
    int user;
    int n;

    connect_Receive();
    if (!que_Get(data, &n, &g_NetSock.connect.recvq, &user, 0))
        return 0xc;
    *from = user;
    *size = n;
    return 0;
}

// 0x5be510
int netsock_Receive(void *data, int *size, int *from)
{
    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (!g_NetSock.server.active)
        return 4;
    if (!data)
        return 2;
    if (!size)
        return 2;
    if (g_NetSock.server.state == 1)
        return netsock_HostReceive(data, size, from);
    return netsock_ClientReceive(data, size, from);
}

// 0x5be580: a message of the server to a player.
int netsock_HostSend(void *data, int size, int to)
{
    NETPLAYER *p;
    NETMSG *msg;

    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (!g_NetSock.server.active)
        return 4;
    if (!data)
        return 2;
    if (!size)
        return 2;
    if (g_NetSock.server.state != 1)
        return 0xd;
    p = netsock_GetPlayer(to);
    if (!p)
        return 0xb;
    if (!p->conn)
        return 0xb;
    msg = (NETMSG *)g_NetSock.userbuffer;
    msg->type = 0x1081;
    msg->size = size + 0x10;
    msg->key = p->conn->u18;
    memcpy(msg + 1, data, size);
    que_Add(msg, msg->size, &g_NetSock.sendq, p->conn->addr, p->conn->port, 0);
    netsock_Flush();
    return 0;
}

// 0x5be680: a message of a client to the server.
int netsock_ClientSend(void *data, int size)
{
    NETMSG *msg;

    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (!g_NetSock.server.active)
        return 4;
    if (!data)
        return 2;
    if (!size)
        return 2;
    if (g_NetSock.server.state != 2)
        return 0xe;
    msg = (NETMSG *)g_NetSock.userbuffer;
    msg->type = 0x1080;
    msg->size = size + 0x10;
    msg->key = g_NetSock.connect.key;
    memcpy(msg + 1, data, size);
    que_Add(msg, msg->size, &g_NetSock.connect.sendq, g_NetSock.connect.serveraddr, g_NetSock.serverport, 0);
    connect_Update();
    return 0;
}

// 0x5be740
int netsock_GetLocalId(int *id)
{
    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (!g_NetSock.server.active)
        return 4;
    if (!id)
        return 2;
    if (g_NetSock.server.state == 1) {
        *id = g_NetSock.localplayer->id;
        return 0;
    }
    *id = g_NetSock.connect.localid;
    return 0;
}

// 0x5be7a0
int netsock_SetOption(int value)
{
    g_NetSock.u40c = value;
    return 0;
}

// 0x5be7b0: the address of a player (id -1 and addr -1: the dump).
int netsock_GetPlayerAddr(int id, int *addr)
{
    NETPLAYER *p;

    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (!g_NetSock.server.active)
        return 4;
    if (g_NetSock.server.state != 1)
        return 0xd;
    if (!addr)
        return 2;
    if (id == -1 && (int)addr == -1)
        netsock_Dump();
    p = netsock_GetPlayer(id);
    if (!p)
        return 0xb;
    if (!p->conn) {
        *addr = 0;
        return 0;
    }
    *addr = p->conn->addr;
    return 0;
}

// 0x5be840
int netsock_GetPlayerAddrPort(int id, int *addr, unsigned short *port)
{
    NETPLAYER *p;

    if (addr)
        *addr = 0;
    if (port)
        *port = 0;
    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    if (!g_NetSock.server.active)
        return 4;
    if (g_NetSock.server.state != 1)
        return 0xd;
    if (!addr)
        return 2;
    if (id == -1 && (int)addr == -1)
        netsock_Dump();
    p = netsock_GetPlayer(id);
    if (!p)
        return 0xb;
    if (!p->conn) {
        *addr = 0;
        *port = 0;
        return 0;
    }
    *addr = p->conn->addr;
    *port = p->conn->port;
    return 0;
}

// 0x5be910
int netsock_Service(void)
{
    if (!g_NetSock.init)
        return 1;
    if (!g_NetSock.open)
        return 0x200;
    netsock_ServicePlayers();
    return 0;
}

// 0x5be940: sends the ping again each 1.5 seconds; no answer in 10
// seconds ends it.
void netsock_Ping(unsigned long time)
{
    NETPING m;

    if (!g_NetSock.pinging)
        return;
    if (time > g_NetSock.pingtime + 10000) {
        g_NetSock.pinging = 0;
        g_NetSock.pingresult = 0x31;
        if (!g_NetSock.server.active)
            netsock_EndJoin();
        return;
    }
    if (time > g_NetSock.pinglast + 1500) {
        memset(&m, 0, sizeof(m));
        g_NetSock.pinglast = time;
        m.timehi = (unsigned short)(time >> 16);
        m.timelo = (unsigned short)time;
        m.type = 0x1012;
        m.size = 0x14;
        socket_SendPort(&m, sizeof(m), g_NetSock.pingaddr, g_NetSock.pingport);
    }
}

// 0x5be9f0: the answer to the ping.
void netsock_PingReply(NETPINGREPLY *m)
{
    unsigned long t;

    if (!g_NetSock.pinging)
        return;
    t = GetTickCount() - (m->ping.timehi << 16) - m->ping.timelo;
    g_NetSock.pinging = 0;
    g_NetSock.pingresult = 0x30;
    g_NetSock.pingtime = t;
    g_NetSock.pingreplyport = m->port;
    g_NetSock.pingreplyaddr = m->addr;
    if (!g_NetSock.server.active)
        netsock_EndJoin();
}
