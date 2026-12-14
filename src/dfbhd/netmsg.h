// netmsg.h -- the messages of the game through the network library
// (netmsg.cpp): the reliable messages of a connection (CNetClient), the
// counters of the bytes, the lists of the files and of the identifiers.
// Owner: P2.

#ifndef NETMSG_H
#define NETMSG_H

class CNetClient;

#include "dfint.h"
#include "netqueue.h"

// A message that waits for its acknowledgement (0x29c bytes).
struct QUEUED {
    CNetClient *owner;                          // +0x00
    QUEUED *prev;                               // +0x04
    QUEUED *next;                               // +0x08
    unsigned int seq;                           // +0x0c, the packet that took it
    unsigned short sent;                        // +0x10
    short retries;                              // +0x12, -1: until it is acknowledged
    short len;                                  // +0x14
    unsigned char type;                         // +0x16
    char used;                                  // +0x17
    unsigned int flags;                         // +0x18
    char data[0x280];                           // +0x1c

    int Tick(int n);                            // 0x4324d0
};

// A list of the messages.
struct QUEUELIST {
    QUEUED *head;
    QUEUED *tail;
    int count;
};

// Removes the message q from the list l (macros: q is evaluated again
// at each use).
#define LIST_REMOVE(l, q) \
    { \
        if ((q)->prev) \
            (q)->prev->next = (q)->next; \
        else \
            (l).head = (q)->next; \
        if ((q)->next) \
            (q)->next->prev = (q)->prev; \
        else \
            (l).tail = (q)->prev; \
        (l).count--; \
    }

// Adds the message q to the end of the list l.
#define LIST_ADDTAIL(l, q) \
    { \
        (q)->prev = (l).tail; \
        (q)->next = 0; \
        if ((q)->prev) \
            (q)->prev->next = (q); \
        else \
            (l).head = (q); \
        if ((q)->next) \
            (q)->next->prev = (q); \
        else \
            (l).tail = (q); \
        (l).count++; \
    }

// The reliable messages of a connection (0xa7050 bytes; the client's is
// at 0x71f4d4).
class CNetClient {
public:
    QUEUELIST free;                             // +0x00
    QUEUELIST used;                             // +0x0c
    char full;                                  // +0x18
    char unknown19;
    char changed;                               // +0x1a
    char unknown1b;
    int unknown1c;                              // +0x1c
    int unknown20;                              // +0x20
    int unknown24;                              // +0x24
    unsigned long time;                         // +0x28
    QUEUED slots[0x400];                        // +0x2c
    char unknowna702c[0x20];
    int mode;                                   // +0xa704c

    void Open(int mode);                        // 0x432510
    void Ack(unsigned int seq);                 // 0x4325b0
    int Send(int type, unsigned int flags, int retries, void *data, int len); // 0x432640
};

// The counters of the bytes of a connection (0x20 bytes).
struct NETCOUNTS {
    int sent;                                   // +0x00
    int received;                               // +0x04
    int lastsent;                               // +0x08
    int lastreceived;                           // +0x0c
    int nsent;                                  // +0x10
    int nreceived;                              // +0x14
    int lastnsent;                              // +0x18
    int lastnreceived;                          // +0x1c
};

// A key of an identifier (0x10 bytes).
struct IDKEY {
    IDKEY *next;                                // +0x00
    IDKEY *prev;                                // +0x04
    int key;                                    // +0x08
    int count;                                  // +0x0c
};

// An identifier and its keys (0x18 bytes).
struct IDENTRY {
    int id;                                     // +0x00
    int count;                                  // +0x04
    int unknown08;
    IDKEY *head;                                // +0x0c
    IDKEY *tail;                                // +0x10
    int nkeys;                                  // +0x14
};

// The identifiers and their keys.
struct IDTABLE {
    int maxids;                                 // +0x00
    IDENTRY *ids;                               // +0x04
    int nids;                                   // +0x08
    int maxkeys;                                // +0x0c
    IDKEY *keys;                                // +0x10
    int nkeys;                                  // +0x14
    int maxper;                                 // +0x18, the keys of one identifier
};

class CFileList;

// A request of a file part (the lists of CFileList).
struct FILEREQ {
    CFileList *owner;                           // +0x00
    FILEREQ *prev;                              // +0x04
    FILEREQ *next;                              // +0x08
    int pending;                                // +0x0c, in the first list
};

// A file that was received (0x18 bytes and its data).
struct FILEENTRY {
    CFileList *owner;                           // +0x00
    FILEENTRY *prev;                            // +0x04
    FILEENTRY *next;                            // +0x08
    int seq;                                    // +0x0c
    void *data;                                 // +0x10
    int len;                                    // +0x14
};

struct FILEREQLIST {
    FILEREQ *head;
    FILEREQ *tail;
    int count;
};

struct FILELIST {
    FILEENTRY *head;
    FILEENTRY *tail;
    int count;
};

// The files of a connection (0x28 bytes).
class CFileList {
public:
    FILEREQLIST pending;                        // +0x00
    FILEREQLIST done;                           // +0x0c
    FILELIST files;                             // +0x18
    int unknown24;                              // +0x24

    CFileList();                                // 0x432e70
    ~CFileList() { Free(); }
    void Free();                                // 0x432e90
    void Reset();                               // 0x432f30
};

#ifdef DFSRC_MODERN
extern "C" FILEENTRY *NextOrderedFile(CFileList *l, unsigned int *cursor, unsigned int highest);
#endif

// A handler of a message type.
struct MSGHANDLER {
    int unknown00;
    int unknown04;
    void (*fn)(int from, char *data, int len);  // +0x08
};

typedef void (*MSGFUNC)(int from, char *data, int len);

extern "C" {
void CountSent(NETCOUNTS *c, int len);                       // 0x4323c0
void CountReceived(NETCOUNTS *c, int len);                   // 0x4323e0
void MarkCounts(NETCOUNTS *c);                               // 0x432400
void ClearCounts(NETCOUNTS *c);                              // 0x432420
void ReleaseQueued(QUEUED **pq);                             // 0x432440
int AddIdKey(IDTABLE *t, int id, int key);                   // 0x4327a0
void BeginSession(void);                                     // 0x432880
void EndSession(void);                                       // 0x4328b0
int IsFile(char *name);                                      // 0x4328e0
int OpenLog(char *name, int *file, int mode);                // 0x432950
void WriteLogLine(int file, char *text);                     // 0x4329d0
void CloseLog(int file);                                     // 0x432a10
short PackInt(int v);                                        // 0x432a20
int UnpackInt(short v);                                      // 0x432a70
int ListMissing(int *ids, int max, CNetClient *net, CFileList *files, int all); // 0x432ab0
void NetDispatch(CNetClient *net, MSGHANDLER **table, unsigned int n, MSGFUNC deflt,
                 DFINT from, char *data, int len, unsigned int flags); // 0x432b70
void ReleaseFileReq(FILEREQ **pr, int del);                  // 0x432c50
FILEENTRY *AddFile(CFileList *l, int seq, void *data, int len); // 0x432d50
void FreeFile(FILEENTRY **pf);                               // 0x432df0
FILEENTRY *FindFile(CFileList *l, int seq);         // 0x432e50
}

// The state message of the game (g_StateMsg 0x9f3754, gameloop.cpp): a
// header of 0x40 bytes, the size of the data and the data (at most 0x800
// bytes are copied). Its size is not known: 0x1b38 bytes are free to the
// next global (0x9f528c).
struct STATEMSG {
    char header[0x40];
    short size;                                 // +0x40
    char data[0x1af6];                          // +0x42
};

#endif
