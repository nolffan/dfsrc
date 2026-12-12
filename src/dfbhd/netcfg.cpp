// netcfg.cpp -- the network settings and the master server of the modern
// build (src/dfsrc/dfsrc_net.h, docs/MULTIPLAYER.md). Not retail code: the
// scored build does not have this file's code.
//
// network.cfg, in the game directory, gives the master server
// (tools/dfmaster.py), the servers to ask in each search of "LAN IP"
// games (direct IP), and the NovaWorld gate. The game only reads the
// file; when there is none, it writes one with comments.
#ifdef DFSRC_MODERN

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "netlib.h"
#include "dfsrc_net.h"

#define NETCFG_FILE     "network.cfg"
#define MASTER_PORT     7597            // tools/dfmaster.py
#define GAME_PORT       0x4447          // the game port without an option
#define MAX_HOSTS       32
#define MAX_FOUND       128
#define MSG_LIST        0x10f0          // to the master: the list
#define MSG_LIST_REPLY  0x10f1          // the list: a count, then NETFOUND

// A server of network.cfg (a name, resolved at the first use).
struct NETCFGHOST {
    char name[0x40];
    unsigned short port;
    unsigned long addr;                         // network order; 0: not yet
    DWORD tried;                                // the time of the last lookup
};

// An entry of the list of the master.
#pragma pack(push, 1)
struct NETFOUND {
    unsigned long addr;                         // network order
    unsigned short port;
    unsigned short unused;
};
#pragma pack(pop)

static NETCFGHOST s_Master;
static int s_HaveMaster;
static NETCFGHOST s_Hosts[MAX_HOSTS];
static int s_NumHosts;
static NETFOUND s_Found[MAX_FOUND];
static int s_NumFound;
static char s_Lobby[0x20] = "dfbhd";

static const char s_Template[] =
    "# network.cfg -- the network settings of Delta Force: Black Hawk Down\n"
    "# (the modern build; docs/MULTIPLAYER.md). One setting on a line:\n"
    "# <name> = <value>. A line that starts with # is a comment.\n"
    "#\n"
    "# master = <host>[:<port>]\n"
    "#   The master server (tools/dfmaster.py, port 7597). A game that you\n"
    "#   host with the session type \"LAN IP\" tells the master about it, and\n"
    "#   the search for \"LAN IP\" games also shows the games of the master.\n"
    "#   It is also the NovaWorld gate when \"novaworld\" is not set.\n"
    "# host = <host>[:<port>]\n"
    "#   A server to ask in each search for \"LAN IP\" games (a direct IP\n"
    "#   connection). One line for each server. The port is the game port of\n"
    "#   the server (17479 when its options give no other).\n"
    "# novaworld = <host>[:<port>]\n"
    "#   The NovaWorld gate, for the session type \"NovaWorld\" (retail:\n"
    "#   novaworld.net:7597).\n"
    "# lobby = <name>\n"
    "#   The lobby name in the reports to the master (default dfbhd).\n"
    "#\n"
    "#master = master.example.org:7597\n"
    "#host = 192.0.2.10:17479\n";

// "host[:port]" into h (the port defport when there is none).
static void ParseHost(NETCFGHOST *h, const char *text, unsigned short defport)
{
    const char *c;
    int n;

    memset(h, 0, sizeof(*h));
    c = strchr(text, ':');
    n = c ? c - text : strlen(text);
    if (n >= (int)sizeof(h->name))
        n = sizeof(h->name) - 1;
    memcpy(h->name, text, n);
    h->name[n] = 0;
    h->port = c ? (unsigned short)atoi(c + 1) : defport;
    if (!h->port)
        h->port = defport;
}

// The address of h: resolved one time, and again each minute while the
// name has no address. 0 when there is none.
static unsigned long HostAddr(NETCFGHOST *h)
{
    unsigned long a;
    struct hostent *he;
    DWORD now;

    if (h->addr)
        return h->addr;
    now = GetTickCount();
    if (h->tried && now - h->tried < 60000)
        return 0;
    h->tried = now ? now : 1;
    a = inet_addr(h->name);
    if (a == INADDR_NONE || a == 0) {
        he = gethostbyname(h->name);
        if (!he || !he->h_addr_list[0])
            return 0;
        a = *(unsigned long *)he->h_addr_list[0];
    }
    h->addr = a;
    return a;
}

// The text without the white space at its start and its end.
static char *Trim(char *s)
{
    char *e;

    while (*s == ' ' || *s == '\t')
        s++;
    e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n'))
        *--e = 0;
    if (*s == '"' && e > s + 1 && e[-1] == '"') {
        e[-1] = 0;
        s++;
    }
    return s;
}

extern "C" void DfsrcNetLoad(char *nwserver, int size, int *nwport)
{
    FILE *f;
    char line[0x200];
    char *name;
    char *value;
    char *eq;
    NETCFGHOST gate;
    int haveGate = 0;

    s_HaveMaster = 0;
    s_NumHosts = 0;
    if (nwserver && size > 0)
        nwserver[0] = 0;
    if (nwport)
        *nwport = 0;
    f = fopen(NETCFG_FILE, "r");
    if (!f) {
        f = fopen(NETCFG_FILE, "w");
        if (f) {
            fputs(s_Template, f);
            fclose(f);
        }
        return;
    }
    while (fgets(line, sizeof(line), f)) {
        name = Trim(line);
        if (!*name || *name == '#' || (name[0] == '/' && name[1] == '/'))
            continue;
        eq = strchr(name, '=');
        if (!eq)
            continue;
        *eq = 0;
        value = Trim(eq + 1);
        name = Trim(name);
        if (!*value)
            continue;
        if (!_stricmp(name, "master")) {
            ParseHost(&s_Master, value, MASTER_PORT);
            s_HaveMaster = 1;
        } else if (!_stricmp(name, "host")) {
            if (s_NumHosts < MAX_HOSTS)
                ParseHost(&s_Hosts[s_NumHosts++], value, GAME_PORT);
        } else if (!_stricmp(name, "novaworld")) {
            ParseHost(&gate, value, MASTER_PORT);
            haveGate = 1;
        } else if (!_stricmp(name, "lobby")) {
            strncpy(s_Lobby, value, sizeof(s_Lobby) - 1);
            s_Lobby[sizeof(s_Lobby) - 1] = 0;
        }
    }
    fclose(f);
    if (!haveGate && s_HaveMaster) {
        gate = s_Master;
        haveGate = 1;
    }
    if (haveGate && nwserver && size > 0) {
        strncpy(nwserver, gate.name, size - 1);
        nwserver[size - 1] = 0;
        if (nwport)
            *nwport = gate.port;
    }
}

extern "C" int DfsrcNetMasterSet(void)
{
    return s_HaveMaster;
}

extern "C" int DfsrcNetMaster(unsigned long *addr, unsigned short *port)
{
    unsigned long a;

    if (!s_HaveMaster)
        return 0;
    a = HostAddr(&s_Master);
    if (!a)
        return 0;
    *addr = a;
    *port = s_Master.port;
    return 1;
}

extern "C" const char *DfsrcNetLobby(void)
{
    return s_Lobby;
}

// The search request (0x1010) of connect_SendEnum to one address and port.
static void SendEnum(unsigned long addr, unsigned short port)
{
    NETENUMREQ m;

    memset(&m, 0, sizeof(m));
    m.type = 0x1010;
    m.size = sizeof(m);
    m.guid = g_NetSock.enumguid;
    m.version = 0x10004;
    socket_SendPort(&m, sizeof(m), (int)addr, (short)port);
}

extern "C" void DfsrcNetEnum(int first)
{
    NETMSGHDR req;
    unsigned long a;
    unsigned short port;
    int i;

    if (first)
        s_NumFound = 0;
    if (DfsrcNetMaster(&a, &port)) {
        req.type = MSG_LIST;
        req.size = sizeof(req);
        socket_SendPort(&req, sizeof(req), (int)a, (short)port);
    }
    for (i = 0; i < s_NumHosts; i++) {
        a = HostAddr(&s_Hosts[i]);
        if (a)
            SendEnum(a, s_Hosts[i].port);
    }
    for (i = 0; i < s_NumFound; i++)
        SendEnum(s_Found[i].addr, s_Found[i].port);
}

extern "C" int DfsrcNetHandle(void *data, int size, unsigned long from, int port)
{
    NETMSGHDR *h = (NETMSGHDR *)data;
    NETFOUND *e;
    unsigned long ma;
    unsigned short mp;
    int count;
    int i;
    int j;

    if (size < 8 || h->type != MSG_LIST_REPLY || h->size != size)
        return 0;
    if (!DfsrcNetMaster(&ma, &mp) || ma != from || mp != (unsigned short)port)
        return 1;
    count = *(int *)((char *)data + 4);
    if (count < 0 || 8 + count * (int)sizeof(NETFOUND) > size)
        return 1;
    e = (NETFOUND *)((char *)data + 8);
    for (i = 0; i < count; i++, e++) {
        for (j = 0; j < s_NumFound; j++)
            if (s_Found[j].addr == e->addr && s_Found[j].port == e->port)
                break;
        if (j == s_NumFound && s_NumFound < MAX_FOUND)
            s_Found[s_NumFound++] = *e;
        SendEnum(e->addr, e->port);
    }
    return 1;
}

#endif /* DFSRC_MODERN */
