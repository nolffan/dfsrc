// mutex.cpp -- the mutex class of the game, and the copy and the append
// of a text with a size limit.
// Reconstructed for dfsrc from dfbhd.exe (0x446de0..0x446f60).

#include <string.h>
#include "mutex.h"

// 0x446de0
Mutex::Mutex()
{
    memset(this, 0, sizeof(*this));
    Create();
}

// 0x446e20
int Mutex::Create(void)
{
    HANDLE m;

    Close();
    m = CreateMutex(0, 0, 0);
    if (!m)
        return -1;
    h = m;
    return 0;
}

// 0x446e60
void Mutex::Close(void)
{
    if (h) {
        CloseHandle(h);
        h = 0;
    }
}

// 0x446e80
int Mutex::Lock(int timeout)
{
    if (!h)
        return -1;
    if (timeout == -1)
        timeout = INFINITE;
    return WaitForSingleObject(h, timeout) ? -1 : 0;
}

// 0x446eb0
int Mutex::Unlock(void)
{
    if (!h)
        return -1;
    return ReleaseMutex(h) ? 0 : -1;
}

// 0x446ed0
// Copies src to dst (size bytes with the end).
void StrCopy(char *dst, char *src, int size)
{
    if (!dst || size < 1)
        return;
    if (!src) {
        *dst = 0;
        return;
    }
    while (size > 1 && *src) {
        *dst++ = *src++;
        size--;
    }
    *dst = 0;
}

// 0x446f10: near: retail reads *src again for the copy (1 byte). Retail
// keeps dst in eax and has one shared exit: "char *StrCat(...) { if (dst)
// { ... } return dst; }" gives both (a header change, not done), but the
// copy still uses the value of the test. Tried for the reload: the loop
// "while (*src) { if (size <= 1) break; ... }", a do-while after
// "if (src && *src)", for (; *src; src++), subscripts, a const src, a
// local count, "*dst = *src; dst++; src++;".
// Appends src to dst (size bytes with the end).
void StrCat(char *dst, char *src, int size)
{
    if (!dst)
        return;
    while (*dst) {
        dst++;
        size--;
    }
    if (src) {
        while (*src && size > 1) {
            *dst++ = *src++;
            size--;
        }
    }
    *dst = 0;
}
