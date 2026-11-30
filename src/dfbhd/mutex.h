// mutex.h -- the mutex class of the game (mutex.cpp) and the list of
// named memory blocks (memlist.cpp), package P3.

#ifndef MUTEX_H
#define MUTEX_H

#include <windows.h>

// A mutex (a handle). The network library has the same class (inet.cpp).
class Mutex {
public:
    HANDLE h;

    Mutex();
    ~Mutex() { Close(); }                       // (0x446e60: Close)
    int Create(void);
    void Close(void);
    int Lock(int timeout);
    int Unlock(void);
};

extern "C" {
void MemFree(void *p);                                       // 0x446d50
void StrCopy(char *dst, char *src, int size);                // 0x446ed0
void StrCat(char *dst, char *src, int size);                 // 0x446f10
}

#endif
