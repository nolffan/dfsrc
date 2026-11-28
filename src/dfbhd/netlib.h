// netlib.h -- the network library of dfbhd.exe (0x5baaf0..0x5bd870 and on:
// NetAPISession, the DirectPlay message buffers, the inet layer, NetSock,
// the sockets, the compression, the connections and the message queues).
// Reconstructed for dfsrc. The library has C linkage.

#ifndef NETLIB_H
#define NETLIB_H

#include <string.h>
#include <winsock.h>

// A message of a queue (0x10 bytes).
struct QUEENTRY {
    void *buffer;                               // +0x00, a copy of the message
    int size;                                   // +0x04
    int user1;                                  // +0x08
    int user2;                                  // +0x0c
};

// A message queue: a ring of 0x1000 entries (que.cpp).
#define QUE_ENTRIES 0x1000
struct QUE {
    QUEENTRY *entries;                          // +0x00
    QUEENTRY *head;                             // +0x04, the next to get
    QUEENTRY *tail;                             // +0x08, the next to add
    int count;                                  // +0x0c
    int lock;                                   // +0x10
};

#ifdef __cplusplus
extern "C" {
#endif

// inet.cpp
void *net_Alloc(int size, int flags, const char *name);      // 0x5bc960
void net_Free(void *p);                                      // 0x5bca70
int netfile_Exists(const char *name);                        // 0x5bd600
void *netfile_Load(const char *name, int *size);             // 0x5bd680

// gateapi.c
int gate_StrEqual(const char *a, const char *b);             // 0x5b8e40

#ifdef __cplusplus
}
#endif

// The join request (0x1020) of a client (0x58 bytes).
struct NETJOIN {
    unsigned short type;                        // +0x00
    unsigned short size;                        // +0x02
    GUID guid;                                  // +0x04, of the session
    int id;                                     // +0x14
    char name[0x40];                            // +0x18
};

// The description of a session (0x100 bytes; DirectPlay's DPSESSIONDESC2
// has a similar start).
struct NETSESSIONDESC {
    unsigned long size;                         // +0x00, 0x100
    unsigned long flags;                        // +0x04, 8: a password
    unsigned long maxplayers;                   // +0x08
    unsigned long numplayers;                   // +0x0c
    char name[0x80];                            // +0x10
    char password[0x40];                        // +0x90
    GUID instance;                              // +0xd0
    GUID guid;                                  // +0xe0, of the application
    int uf0[4];                                 // +0xf0
};

// The data of a player that the caller gives (0x98 bytes).
struct NETPLAYERINFO {
    char name[0x80];                            // +0x00
    void *userbuffer;                           // +0x80
    unsigned long usersize;                     // +0x84
    char custid[16];                            // +0x88, from CUST_ID.DAT
};

// A connection of the server (0x20 bytes).
struct NETCONN {
    int used;                                   // +0x00
    int addr;                                   // +0x04
    int rectime;                                // +0x08, "RecTicks"
    int player;                                 // +0x0c
    int remote;                                 // +0x10
    int port;                                   // +0x14
    int key;                                    // +0x18, the id of the client
    int seed;                                   // +0x1c
};

// A player of the server (0xbc bytes).
struct NETPLAYER {
    NETPLAYERINFO info;                         // +0x00
    int remote;                                 // +0x98
    int used;                                   // +0x9c
    int id;                                     // +0xa0, 0x10000 + the index
    NETCONN *conn;                              // +0xa4
    int ua8;                                    // +0xa8
    int ticks;                                  // +0xac, the seconds of a remote player
    int received;                               // +0xb0
    int ub4;                                    // +0xb4
    int services;                               // +0xb8

};

// The state of the server ("NetSock.serverthread", 0x10c bytes).
struct NETSERVER {
    int active;                                 // +0x00
    NETSESSIONDESC desc;                        // +0x04
    int state;                                  // +0x104, 1 the host, 2 a client
    int joinaddr;                               // +0x108
};

// The state of the connection to a server (0x130 bytes).
struct NETCONNECT {
    int serveraddr;                             // +0x00
    int u04;                                    // +0x04
    int stop;                                   // +0x08
    int running;                                // +0x0c
    int joins;                                  // +0x10
    int joining;                                // +0x14
    int done;                                   // +0x18
    int result;                                 // +0x1c
    NETPLAYERINFO info;                         // +0x20
    unsigned long createtime;                   // +0xb8
    int id;                                     // +0xbc
    int destroying;                             // +0xc0
    int destroydone;                            // +0xc4
    unsigned long destroytime;                  // +0xc8
    int destroyid;                              // +0xcc
    int destroyresult;                          // +0xd0
    unsigned long destroytries;                 // +0xd4
    int leaving;                                // +0xd8
    int leavedone;                              // +0xdc
    unsigned long leavetime;                    // +0xe0
    int leaveresult;                            // +0xe4
    unsigned long leavetries;                   // +0xe8
    QUE recvq;                                  // +0xec
    QUE sendq;                                  // +0x100
    int hostid;                                 // +0x114, the player of the server
    unsigned long idle;                         // +0x118, the seconds without a message
    int serverdown;                             // +0x11c
    unsigned long idlecount;                    // +0x120
    int key;                                    // +0x124, our session id that the server gave back
    int seed;                                   // +0x128, of our connection
    unsigned long lasttick;                     // +0x12c
};

// The header of a message of the socket layer.
struct NETMSGHDR {
    unsigned short type;                        // +0x00
    unsigned short size;                        // +0x02
};

// The answer (0x1021) to a join request (0x14 bytes, then the data).
struct NETJOINREPLY {
    unsigned short type;                        // +0x00
    unsigned short size;                        // +0x02
    int key;                                    // +0x04
    short result;                               // +0x08, 1 accepted, 2 refused
    short reason;                               // +0x0a, 1 the password, 2 the GUID, 3 full or closed
    int seed;                                   // +0x0c
    int hostid;                                 // +0x10
};

// The answer (0x1031) to the creation of a player.
struct NETCREATEREPLY {
    unsigned short type;                        // +0x00
    unsigned short size;                        // +0x02, 0x10
    int result;                                 // +0x04, 0 created, 1 not
    int id;                                     // +0x08
    int key;                                    // +0x0c
};

// The creation of a player of a client (0x1030?): the data of the player,
// then its user data.
struct NETCREATE {
    unsigned short type;                        // +0x00
    unsigned short size;                        // +0x02
    int seed;                                   // +0x04
    int u08;                                    // +0x08
    NETPLAYERINFO info;                         // +0x0c
};

// The destruction of a player of a client, and its answer (0x1033).
struct NETDESTROY {
    unsigned short type;                        // +0x00
    unsigned short size;                        // +0x02
    int seed;                                   // +0x04
    int id;                                     // +0x08
};

// A message of the socket layer to the application: 0x1050 a new
// player, 0x1051 a player removed.
struct NETSYSMSG {
    unsigned short type;                        // +0x00
    unsigned short size;                        // +0x02, 8
    int id;                                     // +0x04
};

// The disconnection (0x1041).
struct NETDISCONNECT {
    unsigned short type;                        // +0x00
    unsigned short size;                        // +0x02, 0xc
    int key;                                    // +0x04
    int reason;                                 // +0x08
};

// The header of a message of the session (0xc bytes, then the data).
struct NETMSG {
    unsigned short type;                        // +0x00
    unsigned short size;                        // +0x02, with a header of 0x10 bytes
    int key;                                    // +0x04
    int u08;                                    // +0x08
};

// The echo request (0x1071) of a server browser.
struct NETECHO {
    unsigned short type;                        // +0x00
    unsigned short size;                        // +0x02, 0x30
    int addr;                                   // +0x04
    short port;                                 // +0x08
    int key;                                    // +0x0c
};

// The search for sessions (0x1010?) and the answer (0x1011).
struct NETENUMREQ {
    unsigned short type;                        // +0x00
    unsigned short size;                        // +0x02
    GUID guid;                                  // +0x04
    int version;                                // +0x14, 0x10004
};

struct NETENUMREPLY {
    unsigned short type;                        // +0x00
    unsigned short size;                        // +0x02
    GUID guid;                                  // +0x04
    int version;                                // +0x14
    NETSESSIONDESC desc;                        // +0x18
    int seed;                                   // +0x118
};

// The announce (0x40) of a session to a master server (0x30 bytes).
struct NETHEARTBEAT {
    int u00;                                    // +0x00
    unsigned short type;                        // +0x04, 0x40
    unsigned short port;                        // +0x06
    int addr;                                   // +0x08
    int key;                                    // +0x0c
    int u10[8];                                 // +0x10
};

// The ping (0x1012) and its answer.
struct NETPING {
    unsigned short type;                        // +0x00
    unsigned short timehi;                      // +0x02
    unsigned short size;                        // +0x04
    unsigned short timelo;                      // +0x06
};

struct NETPINGREPLY {
    NETPING ping;                               // +0x00
    unsigned short port;                        // +0x08
    int addr;                                   // +0x0c
};

// The callback of the search for sessions: an entry of the session
// buffer (0x110 bytes) and the context.
typedef void (*NETENUMCALLBACK)(void *session, void *ctx);

// The state of the socket layer ("NetSock", 0x444 bytes, at 0xecdfc8).
struct NETSOCK {
    int init;                                   // +0x000
    int open;                                   // +0x004
    char localname[0x20];                       // +0x008
    int localaddr;                              // +0x028
    NETSERVER server;                           // +0x02c
    int enumrunning;                            // +0x138
    int stopenum;                               // +0x13c
    NETENUMCALLBACK enumcallback;               // +0x140
    void *enumctx;                              // +0x144
    int enumarg;                                // +0x148
    GUID enumguid;                              // +0x14c
    void *sessionbuffer;                        // +0x15c, "NetSock.enumthread.SessionBuffer"
    int sessionaddr;                            // +0x160, of the session to join
    int connecting;                             // +0x164
    int connectdone;                            // +0x168
    int connectresult;                          // +0x16c
    NETSESSIONDESC desc;                        // +0x170, of the session to join
    int stopconnect;                            // +0x270
    int sessionid;                              // +0x274
    int u278;                                   // +0x278
    NETCONN *conns;                             // +0x27c
    NETPLAYER *players;                         // +0x280
    NETPLAYER *localplayer;                     // +0x284
    unsigned char u288;                         // +0x288
    unsigned char stopqueues;                   // +0x289
    unsigned char queues;                       // +0x28a, the queues run
    unsigned char u28b;                         // +0x28b
    int u28c;                                   // +0x28c
    QUE recvq;                                  // +0x290
    QUE sendq;                                  // +0x2a4
    unsigned long lasttick;                     // +0x2b8
    int seed;                                   // +0x2bc
    NETCONNECT connect;                         // +0x2c0
    void *sysbuffer;                            // +0x3f0
    void *userbuffer;                           // +0x3f4
    int buffersize;                             // +0x3f8
    int dump;                                   // +0x3fc
    struct _iobuf *dumpfile;                    // +0x400
    unsigned short serverport;                  // +0x404
    unsigned short localport;                   // +0x406
    int portmode;                               // +0x408
    int compress;                               // +0x40c
    int u410;                                   // +0x410
    int u414;                                   // +0x414
    int stopclientdata;                         // +0x418
    int pinging;                                // +0x41c
    int pingresult;                             // +0x420, 0x30 an answer, 0x31 no answer
    unsigned short pingport;                    // +0x424
    int pingaddr;                               // +0x428
    unsigned long pingtime;                     // +0x42c, the start, then the time of the answer
    unsigned long pinglast;                     // +0x430
    unsigned short pingreplyport;               // +0x434
    int pingreplyaddr;                          // +0x438
    int direct;                                 // +0x43c, the local address was not found
    int losepackets;                            // +0x440, LOSEPCKT.NFO
};

// A session that the search found, in the list of NetAPI (0x58 bytes,
// "NetAPISession"; the name follows it).
struct NETAPISESSION {
    class NetAPI *api;                          // +0x00
    NETAPISESSION *prev;                        // +0x04
    NETAPISESSION *next;                        // +0x08
    int index;                                  // +0x0c
    char *name;                                 // +0x10
    GUID instance;                              // +0x14
    GUID guid;                                  // +0x24, of the application
    int password;                               // +0x34
    int numplayers;                             // +0x38
    int maxplayers;                             // +0x3c
    int user[4];                                // +0x40
    int u50;                                    // +0x50
    int u54;                                    // +0x54
};

// The counters of the socket (socket.cpp).
struct NETSTATS {
    int errors;                                 // +0x00
    int received;                               // +0x04
    int banned;                                 // +0x08
    int toolong;                                // +0x0c
    int badcrc;                                 // +0x10
    int noexpand;                               // +0x14
    int ok;                                     // +0x18
};

// The answer to the echo of a server browser.
struct NETECHOSTATE {
    int on;                                     // +0x00
    int key;                                    // +0x04

    NETECHOSTATE() { memset(this, 0, sizeof(*this)); }
};

// The announce to a master server.
struct NETMASTER {
    int on;                                     // +0x00
    int key;                                    // +0x04
    int addr;                                   // +0x08
    int port;                                   // +0x0c
    int localaddr;                              // +0x10
    int localport;                              // +0x14

    NETMASTER() { memset(this, 0, sizeof(*this)); }
};

typedef void (*NETNOTIFY)(void);

// The application side of the network library (0x8c bytes, at 0xecdb98).
class NetAPI {
public:
    int init;                                   // +0x00
    int state;                                  // +0x04, 2: open
    int u08;                                    // +0x08
    GUID guid;                                  // +0x0c, of the application
    NETNOTIFY onbusy;                           // +0x1c, the send queue is full
    NETNOTIFY onjoin;                           // +0x20, a player joined
    NETNOTIFY onremove;                         // +0x24, a player was removed
    NETNOTIFY u28;                              // +0x28
    NETNOTIFY onsys52;                          // +0x2c, the message 0x1052
    void (*onsys53)(int id);                    // +0x30, the message 0x1053
    NETAPISESSION *first;                       // +0x34
    NETAPISESSION *last;                        // +0x38
    int count;                                  // +0x3c
    int changed;                                // +0x40
    int clientbadmsgs;                          // +0x44
    int netbadmsgs;                             // +0x48
    int joins;                                  // +0x4c
    NETSTATS stats;                             // +0x50
    NETECHOSTATE echo;                          // +0x6c
    NETMASTER master;                           // +0x74

    NetAPI();                                   // 0x5bad60
    ~NetAPI();                                  // 0x5bad90
    int Open(int driver);                       // 0x5bada0, 1 DirectPlay, 2 the sockets
    void Close(void);                           // 0x5bae60
    void SetGuid(GUID *g);                      // 0x5bae90
    void GetGuid(GUID *g);                      // 0x5baed0
    void FreeSessions(void);                    // 0x5baef0
};

// The open of a driver: the first field is the name of the local host.
struct NETOPEN {
    const char *name;                           // +0x00
};

// The functions of a driver of NetAPI (0x88 bytes): 0x65dee0 DirectPlay
// (msgbuf.cpp), 0x65e478 the sockets (inet.cpp).
struct NETDRIVER {
    int (*Init)(void);                                          // +0x00
    void (*Shutdown)(void);                                     // +0x04
    int (*Open)(NETOPEN *o);                                    // +0x08
    int (*Func0c)(void *p);                                     // +0x0c
    int (*Func10)(void *p);                                     // +0x10
    int (*Func14)(void);                                        // +0x14
    void (*Close)(void);                                        // +0x18
    int (*Enum)(void);                                          // +0x1c
    int (*StopEnum)(void);                                      // +0x20
    int (*Join)(NETAPISESSION *s, const char *password);        // +0x24
    int (*Host)(const char *name, int unused, int maxplayers, const char *password,
                int u0, int u1, int u2, int u3);                // +0x28
    int (*Leave)(void);                                         // +0x2c
    int (*CreatePlayer)(const char *name, int host, void *data, int size); // +0x30
    int (*DestroyPlayer)(void);                                 // +0x34
    int (*u38)(void);                                           // +0x38
    void *(*Receive)(void);                                     // +0x3c
    int (*Send)(void *data, int size);                          // +0x40
    int (*Send2)(void *data, int size);                         // +0x44
    int (*SendTo)(void *data, int size, int to);                // +0x48
    int (*SendTo2)(void *data, int size, int to);               // +0x4c
    int (*u50)(void);                                           // +0x50
    char *(*GetPlayerName)(int id);                             // +0x54
    int (*u58)(void);                                           // +0x58
    int (*GetLocalId)(int arg);                                 // +0x5c
    void (*StopConnect)(void);                                  // +0x60
    int (*SetPorts)(short server, unsigned short local);        // +0x64
    int (*SetPortMode)(int mode);                               // +0x68
    int (*GetPort)(unsigned long *port);                        // +0x6c
    int (*SetCompress)(int on);                                 // +0x70
    int (*GetPlayerAddr)(int id, int *addr);                    // +0x74
    int (*SendRaw)(void *data, int size, int to, short port);   // +0x78
    int (*Service)(void);                                       // +0x7c
    int (*GetPlayerAddrPort)(int id, int *addr, unsigned short *port); // +0x80
    void (*Update)(void);                                       // +0x84
};

#ifdef __cplusplus
extern "C" {
#endif

// netapi.cpp
extern NetAPI g_NetAPI;                                      // 0xecdb98
extern NETDRIVER *g_NetPrevDriver;                           // 0xecdc24
extern int g_NetPlayerId;                                    // 0x65dcb0, of the last player created
extern int g_NetLocalId;                                     // 0x65dcb4
extern int g_NetFromId;                                      // 0x65dcb8, of the last message
extern int g_NetPlayers;                                     // 0x65dcbc
extern int g_NetReceived;                                    // 0x65dcc4
extern int g_NetSysMsgs;                                     // 0x65dcc8
extern void *g_NetMsgData;                                   // 0x65dccc
extern int g_NetMsgSize;                                     // 0x65dcd0
extern unsigned int g_NetRetries;                            // 0x65dcd4
extern int g_NetIsHost;                                      // 0x65dcd8
extern void *g_NetJoinUserData;                              // 0x65dcdc
extern int g_NetJoinUserSize;                                // 0x65dce0
extern NETDRIVER *g_NetDriver;                               // 0x65dcf0
NETAPISESSION *netapi_AddSession(NetAPI *api, const char *name, GUID *instance, GUID *guid,
    int password, int numplayers, int maxplayers, int u0, int u1, int u2, int u3,
    int a, int b);                                           // 0x5bab50
NETAPISESSION *netapi_FindSession(NetAPI *api, GUID *instance); // 0x5bad20
void netapi_Renumber(NetAPI *api);                           // 0x5bab30
void netapi_FreeSession(NETAPISESSION **ps);                 // 0x5bacb0

// netapi.cpp: the functions of the game (__stdcall), through g_NetDriver
void __stdcall NetAPI_Update(void);                          // 0x5baf20
int __stdcall NetAPI_Open(NETOPEN *o);                       // 0x5baf40
int __stdcall NetAPI_Func0c(void *p);                        // 0x5baf60
int __stdcall NetAPI_Func10(void *p);                        // 0x5baf80
int __stdcall NetAPI_Func14(void);                           // 0x5bafa0
void __stdcall NetAPI_Close(void);                           // 0x5bafc0
int __stdcall NetAPI_Enum(void);                             // 0x5bafd0
int __stdcall NetAPI_Join(NETAPISESSION *s, const char *password); // 0x5bafe0
int __stdcall NetAPI_Host(const char *name, int unused, int maxplayers, const char *password,
    int u0, int u1, int u2, int u3);                         // 0x5bb010
void __stdcall NetAPI_Leave(void);                           // 0x5bb050
int __stdcall NetAPI_CreatePlayer(const char *name, int host, void *data, int size); // 0x5bb060
void __stdcall NetAPI_SendId(int to);                        // 0x5bb090
void *__stdcall NetAPI_Receive(void);                        // 0x5bb0d0
int __stdcall NetAPI_Send(void *data, int size);             // 0x5bb0e0
int __stdcall NetAPI_SendTo(void *data, int size, int to);   // 0x5bb100
int __stdcall NetAPI_SendTo2(void *data, int size, int to);  // 0x5bb130
int __stdcall NetAPI_GetLocalId(int arg);                    // 0x5bb160
char *__stdcall NetAPI_GetPlayerName(int id);                // 0x5bb180
int __stdcall NetAPI_SetPorts(short server, unsigned short local); // 0x5bb1a0
int __stdcall NetAPI_SetPortMode(int mode);                  // 0x5bb1c0
int __stdcall NetAPI_GetPort(unsigned long *port);           // 0x5bb1e0
int __stdcall NetAPI_SetCompress(int on);                    // 0x5bb200
int __stdcall NetAPI_GetPlayerAddrPort(int id, int *addr, unsigned short *port); // 0x5bb220
int __stdcall NetAPI_SendRaw(void *data, int size, int to, short port); // 0x5bb260
int __stdcall NetAPI_Service(void);                          // 0x5bb290

// dplay.cpp
extern NETDRIVER g_DPlayDriver;                              // 0x65dee0

// inet.cpp
extern void *g_InetBuffer;                                   // 0xecdf84
extern char g_InetName[0x40];                                // 0xecdf88
extern NETDRIVER g_InetDriver;                               // 0x65e478

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

// netsock.cpp
extern NETSOCK g_NetSock;                                    // 0xecdfc8
extern int g_NetTimeout;                                     // 0x65e53c
extern int g_NetJoinable;                                    // 0x65e540
extern int g_NetInvisible;                                   // 0xece40c
extern void *g_NetJoinData;                                  // 0xece41c
// An address more for the search for sessions (a list).
struct NETHOST {
    int u00;                                    // +0x00
    NETHOST *next;                              // +0x04
    int addr;                                   // +0x08
};

extern struct NETHOST *g_NetHosts;                                  // 0xece410
extern int g_NetJoinDataSize;                                // 0xece420
void netsock_LoadTimeout(void);                              // 0x5bd720
void netsock_LoadInvisible(void);                            // 0x5bd810
void netsock_LoadJoinable(void);                             // 0x5bd840
int netsock_Init(void);                                      // 0x5bd870
int netsock_SetPorts(unsigned short local, short server);    // 0x5bd910
int netsock_SetPortMode(int mode);                           // 0x5bd940
int netsock_GetPort(unsigned long *port);                    // 0x5bd960
int netsock_Open(const char *name);                          // 0x5bd990
int netsock_Close(void);                                     // 0x5bda60
int netsock_Shutdown(void);                                  // 0x5bdab0
int netsock_Host(NETSESSIONDESC *desc);                      // 0x5bdb00
int netsock_Connect(NETSESSIONDESC *desc);                   // 0x5bdc60
void netsock_StopConnect(void);                              // 0x5bdd10
NETPLAYER *netsock_FreePlayer(int *id);                      // 0x5bdd40
NETPLAYER *netsock_NewPlayer(int *id, NETPLAYERINFO *info, int flags, int remote, NETCONN *conn); // 0x5bdd80
int netsock_AddPlayer(int *id, NETPLAYERINFO *info, int flags); // 0x5bde80
void netsock_ReadCustId(NETPLAYERINFO *info);                // 0x5bdeb0
int netsock_JoinPlayer(int *id, NETPLAYERINFO *info, int flags); // 0x5bdf50
int netsock_CreatePlayer(int *id, NETPLAYERINFO *info, int flags); // 0x5bdfe0
void netsock_EndHost(void);                                  // 0x5be060
void netsock_EndJoin(void);                                  // 0x5be0b0
int netsock_Leave(void);                                     // 0x5be100
int netsock_Enum(NETSESSIONDESC *desc, int unused, NETENUMCALLBACK callback, void *ctx, int arg); // 0x5be150
int netsock_StopEnum(void);                                  // 0x5be210
NETPLAYER *netsock_GetPlayer(unsigned long id);                       // 0x5be260
int netsock_HostPlayerInfo(int id, NETPLAYERINFO *info);     // 0x5be2a0
int netsock_SendTo(void *data, int size, int to, short port); // 0x5be2d0
int netsock_ClientPlayerInfo(int id, NETPLAYERINFO *info);   // folded into 0x44dbe0
int netsock_GetPlayerInfo(int id, NETPLAYERINFO *info);      // 0x5be310
int netsock_HostDestroyPlayer(int id);                       // 0x5be390
int netsock_ClientDestroyPlayer(int id);                     // 0x5be3c0
int netsock_DestroyPlayer(int id);                           // 0x5be410
int netsock_HostReceive(void *data, int *size, int *from);   // 0x5be470
int netsock_ClientReceive(void *data, int *size, int *from); // 0x5be4c0
int netsock_Receive(void *data, int *size, int *from);       // 0x5be510
int netsock_HostSend(void *data, int size, int to);          // 0x5be580
int netsock_ClientSend(void *data, int size);                // 0x5be680
int netsock_GetLocalId(int *id);                             // 0x5be740
int netsock_SetCompress(int on);                             // 0x5be7a0
int netsock_GetPlayerAddr(int id, int *addr);                // 0x5be7b0
int netsock_GetPlayerAddrPort(int id, int *addr, unsigned short *port); // 0x5be840
int netsock_Service(void);                                   // 0x5be910
void netsock_Ping(unsigned long time);                       // 0x5be940
void netsock_PingReply(NETPINGREPLY *m);                         // 0x5be9f0
void netsock_Dump(void);                                     // 0x5beb40
void netsock_Echo(NETECHO *msg);                             // 0x5bea60
void netsock_Nop(void *msg);                                 // 0x5beac0
void netsock_LoadLosePackets(void);                          // 0x5bead0
int netsock_SendData(void *data, int size, int to, short port); // 0x5bec20
void netsock_SendShutdown(void);                             // 0x5bec70
void netsock_RemoveAllPlayers(void);                         // 0x5bece0
void netsock_DropConn(int addr, int port);                   // 0x5bed20
void netsock_EnumReply(NETENUMREQ *msg, int addr, int port); // 0x5bed50
void netsock_JoinReply(short result, short reason, int addr, int port, int key, int seed, void *data, int size); // 0x5bee20
NETCONN *netsock_FindConn(int addr, int port);               // 0x5beec0
NETCONN *netsock_ReuseConn(int addr, int port, int key);     // 0x5bef00
void netsock_InitConn(NETCONN *c, int addr, int port, int key); // 0x5bef60
void netsock_HandleJoin(NETJOIN *msg, int addr, int port);   // 0x5befe0
void netsock_SendCreateReply(int addr, int port, int result, int id, int key); // 0x5bf1b0
NETPLAYER *netsock_FindRemotePlayer(int addr, int port);     // 0x5bf200
void netsock_PostCreate(int id);                             // 0x5bf250
void netsock_LogJoin(NETPLAYER *p, int addr);                // 0x5bf290
void netsock_LogRemove(NETPLAYER *p, int addr);              // 0x5bf300
void netsock_HandleCreate(NETCREATE *msg, int addr, int port); // 0x5bf370
void netsock_HandleData(NETMSG *msg, int addr, int port);    // 0x5bf450
void netsock_SendDestroyReply(int addr, int port, int key, int result); // 0x5bf560
void netsock_HandleDestroy(NETDESTROY *msg, int addr, int port); // 0x5bf5a0
void netsock_SendDisconnect(int addr, int port, int key, int reason); // 0x5bf630
void netsock_FreeConn(NETCONN *c);                           // 0x5bf670
void netsock_HandleDisconnect(NETDISCONNECT *msg, int addr, int port); // 0x5bf6d0
void netsock_Dispatch(int addr, int port);                   // 0x5bf730
void netsock_TimeoutConn(NETCONN *c);                        // 0x5bf890
void netsock_ServiceConns(void);                             // 0x5bf8a0
void netsock_SendQueued(void);                               // 0x5bf910
void netsock_StartQueues(void);                              // 0x5bf980
void netsock_RemovePlayer(NETPLAYER *p);                     // 0x5bf4d0
void netsock_ServicePlayers(void);                           // 0x5bfaf0
void netsock_Poll(void);                                     // 0x5bf9a0
void netsock_Flush(void);                                    // 0x5bfa30
void netsock_FreeQueues(void);                               // 0x5bfa70
int netsock_StopQueues(void);                                // 0x5bfa90
NETCONN *netsock_NewConn(int addr, int port, int key);       // 0x5befa0
int netsock_InitQueues(void);                                // 0x5bfab0

// socket.cpp
extern int g_SocketMode;                                     // 0xed0428
void net_StrCopy(char *dst, const char *src, int size);      // 0x5bfb40
int socket_GetSendBuf(void);                                 // 0x5bfb80
int socket_SetSendBuf(int size);                             // 0x5bfbc0
int socket_GetRecvBuf(void);                                 // 0x5bfc20
int socket_SetRecvBuf(int size);                             // 0x5bfc60
int socket_CommonInit(void);                                 // 0x5bfc90
int socket_Open(int mode, unsigned short *port);             // 0x5bfd10
int socket_Init(int mode, unsigned short *port, short sendport); // 0x5bfe80
int socket_Send(void *data, int size, int to);               // 0x5bff30
int socket_SendPacket(void *data, int size, int to, int compressed); // 0x5c0040
int socket_SendPort(void *data, int size, int to, short port); // 0x5c0160
int socket_IsBanned(u_long addr);                            // 0x5c01a0
int socket_Receive(void *data, int max, u_long *from, unsigned short *port, int *size); // 0x5c0200

// compress.cpp
typedef int (*COMPRESSBUFFER)(void *src, int size, void *dst, int max);
typedef int (*EXPANDBUFFER)(void *src, void *dst, int max);
extern COMPRESSBUFFER g_CompressBuffer;                      // 0xed0430
extern EXPANDBUFFER g_ExpandBuffer;                          // 0xed0434
extern SOCKET g_Socket;                                      // 0xed043c
extern char g_CompressData[0x10000];                         // 0xed0440
extern short g_SendPort;                                     // 0xee0440
extern void *g_SocketBuffer;                                 // 0xee0444
extern unsigned short g_Port;                                // 0xee0448
extern int g_Compression;                                    // 0xee0454
int compress_Init(const char *dll);                          // 0x5c05e0
void compress_Shutdown(void);                                // 0x5c0700
int socket_Shutdown(void);                                   // 0x5c0730
int socket_Reopen(void);                                     // 0x5c0780
u_long socket_Pending(void);                                 // 0x5c07c0
int compress_Send(void *data, unsigned int size, int to);    // 0x5c07f0
int compress_SendPort(void *data, unsigned int size, int to, short port); // 0x5c0860
u_long net_Address(const char *name, int lookup);            // 0x5c08a0
char *net_AddressName(struct in_addr addr, char *buf, int size, int lookup); // 0x5c08f0
unsigned int net_RandomSeed(void);                           // 0x5c0950

// connect.cpp
// An entry of the session buffer (0x20 entries): a session that the
// search found.
struct NETSESSION {
    int addr;                                   // +0x00
    short port;                                 // +0x04
    NETSESSIONDESC desc;                        // +0x08
    int used;                                   // +0x108
    int u10c;                                   // +0x10c
};

extern void *g_ConnectData;                                  // 0xee0458
extern int g_ConnectDataSize;                                // 0xee045c
void connect_SendJoin(int to);                               // 0x5c0990
void connect_Join(int addr, short port);                     // 0x5c0a20
void connect_HandleJoinReply(int addr, int port, NETJOINREPLY *r, int size); // 0x5c0a70
int connect_FindSession(NETSESSIONDESC *desc);               // 0x5c0bb0
void connect_Thread(void *arg);                              // 0x5c0c20
int connect_Start(void);                                     // 0x5c0ce0
void connect_HandleCreateReply(NETCREATEREPLY *r);           // 0x5c0d30
void connect_HandleData(NETMSG *m, int from);                // 0x5c0da0
void connect_DestroyDone(int result);                        // 0x5c0df0
void connect_HandleDestroyReply(NETDESTROY *r);              // 0x5c0e10
void connect_LeaveDone(int result);                          // 0x5c0e40
void connect_HandleDisconnect(NETDISCONNECT *r);             // 0x5c0e60
void connect_HandleShutdown(void);                           // 0x5c0e90
void connect_Dispatch(int from);                             // 0x5c0ed0
void connect_SendCreate(void);                               // 0x5c1050
void connect_SendDestroy(void);                              // 0x5c10e0
void connect_SendLeave(void);                                // 0x5c1120
void connect_RetryCreate(void);                              // 0x5c1160
void connect_RetryDestroy(void);                             // 0x5c1190
void connect_RetryLeave(void);                               // 0x5c11f0
void connect_PostIdle(int seconds);                          // 0x5c1240
void connect_SendQueued(void);                               // 0x5c1280
void connect_StartQueues(void);                              // 0x5c12f0
void connect_Receive(void);                                  // 0x5c1310
void connect_Update(void);                                   // 0x5c1390
int connect_Stop(void);                                      // 0x5c1490
void connect_FreeQueues(void);                               // 0x5c1460
int connect_Begin(void);                                     // 0x5c14b0
void connect_ListSessions(void);                             // 0x5c1720
void connect_SendEnum(int to);                               // 0x5c14f0
void connect_SendHeartbeat(void);                            // 0x5c15a0
NETSESSION *connect_FindSessionAddr(int addr, short port);   // 0x5c1620
NETSESSION *connect_FreeSession(void);                       // 0x5c1650
void connect_AddSession(NETSESSIONDESC *desc, int addr, short port); // 0x5c1680
void connect_HandleEnumReply(int addr, short port);          // 0x5c1760
void connect_EnumThread(void *arg);                          // 0x5c17b0
int connect_StartEnum(void);                                 // 0x5c18b0

// que.cpp
void que_Init(QUE *q);                                       // 0x5c18f0
void que_Log(const char *msg, int count);                    // 0x5c1930
void que_Free(QUE *q);                                       // 0x5c1960
void que_Add(void *data, int size, QUE *q, int user1, int user2, int limit); // 0x5c19e0
int que_Get(void *data, int *size, QUE *q, int *user1, int *user2);         // 0x5c1af0

#ifdef __cplusplus
}
#endif

#endif
