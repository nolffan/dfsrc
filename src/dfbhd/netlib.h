// netlib.h -- the network library of dfbhd.exe (0x5baaf0..0x5bd870 and on:
// NetAPISession, the DirectPlay message buffers, the inet layer, NetSock,
// the sockets, the compression, the connections and the message queues).
// Reconstructed for dfsrc. The library has C linkage.

#ifndef NETLIB_H
#define NETLIB_H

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

// The join request (0x1020) of a client (0x58 bytes).
struct NETJOIN {
    unsigned short type;                        // +0x00
    unsigned short size;                        // +0x02
    GUID guid;                                  // +0x04, of the session
    int id;                                     // +0x14
    char name[0x40];                            // +0x18
};

// gateapi.c
int gate_StrEqual(const char *a, const char *b);             // 0x5b8e40

// netsock.cpp
extern int g_LocalAddr;                                      // 0xecdff0
extern int g_NetJoining;                                     // 0xecdff4
extern int g_NetState;                                       // 0xece0f8
extern int g_JoinAddr;                                       // 0xece0fc
extern char g_PlayerName[];                                  // 0xece1c8
extern GUID g_SessionGuid;                                   // 0xece218
extern int g_SessionId;                                      // 0xece23c
extern int g_ServerAddr;                                     // 0xece288
extern void *g_NetPacket;                                    // 0xece3b8
extern int g_NetDump;                                        // 0xece3c4
extern struct _iobuf *g_NetDumpFile;                         // 0xece3c8
extern short g_ServerPort;                                   // 0xece3cc
extern int g_NetDirect;                                      // 0xece404

// socket.cpp
extern int g_SocketPort;                                     // 0xed0428
void net_StrCopy(char *dst, const char *src, int size);      // 0x5bfb40
int socket_Open(int port, struct sockaddr_in *addr);         // 0x5bfd10
int socket_Send(void *data, int size, int to);               // 0x5bff30
int socket_SendPacket(void *data, int size, int to, int compressed); // 0x5c0040

// compress.cpp
extern SOCKET g_Socket;                                      // 0xed043c
int compress_Init(const char *dll);                          // 0x5c05e0
void compress_Shutdown(void);                                // 0x5c0700
int socket_Shutdown(void);                                   // 0x5c0730
int socket_Reopen(void);                                     // 0x5c0780
u_long socket_Pending(void);                                 // 0x5c07c0
int compress_Send(void *data, unsigned int size, int to);    // 0x5c07f0
int compress_SendFlags(void *data, unsigned int size, int to, short flags); // 0x5c0860
u_long net_Address(const char *name, int lookup);            // 0x5c08a0
char *net_AddressName(struct in_addr addr, char *buf, int size, int lookup); // 0x5c08f0
unsigned int net_RandomSeed(void);                           // 0x5c0950
void netsock_SendJoin(int to);                               // 0x5c0990
void netsock_Join(int addr, short port);                     // 0x5c0a20

// connect.cpp
void connect_Start(void);                                    // 0x5c14b0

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
