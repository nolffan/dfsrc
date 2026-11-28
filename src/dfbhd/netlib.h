// netlib.h -- the network library of dfbhd.exe (0x5baaf0..0x5bd870 and on:
// NetAPISession, the DirectPlay message buffers, the inet layer, NetSock,
// the sockets, the compression, the connections and the message queues).
// Reconstructed for dfsrc. The library has C linkage.

#ifndef NETLIB_H
#define NETLIB_H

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

// netsock.cpp
extern int g_NetDump;                                        // 0xece3c4
extern struct _iobuf *g_NetDumpFile;                         // 0xece3c8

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
