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

// 0x446f10: appends src to dst (size bytes with the end). The test of the
// loop reads the character through a short (`*(short *)src & 0xff`): retail
// reads *src again for the copy (as grm.cpp CountLines).
void StrCat(char *dst, char *src, int size)
{
    if (dst) {
        while (*dst) {
            dst++;
            size--;
        }
        if (src) {
            while ((*(short *)src & 0xff) && size > 1) {
                *dst++ = *src++;
                size--;
            }
        }
        *dst = 0;
    }
}
