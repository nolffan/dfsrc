// netqueue.h -- a queue of the messages of netmsg.cpp in one block: the
// loopback queue of the host and the queue of the replay.
// Reconstructed for dfsrc from dfbhd.exe.

#ifndef NETQUEUE_H
#define NETQUEUE_H

#include <string.h>

// A queue of messages in one block (0x2008 bytes): each message is its
// length (an int) and its bytes. g_LoopQueue (0x7f0c20) and g_ReplayQueue
// (0x7ecbf0) of netmsg.cpp.
class NETQUEUE {
public:
    NETQUEUE() { memset(this, 0, sizeof(*this)); Reset(); }
    ~NETQUEUE() { Reset(); }
    void Reset();                                           // 0x432f40
    int Put(void *data, int size);
    int Get(void *buf, int size, int *got);                 // 0x432f50

    char data[0x2000];
    int len;                                    // +0x2000, the bytes used
    int count;                                  // +0x2004, the messages
};

extern NETQUEUE g_LoopQueue;                                 // 0x7f0c20 (netmsg.cpp)

#endif
