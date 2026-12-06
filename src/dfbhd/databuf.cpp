// databuf.cpp -- a buffer of data that grows (CDataBuf): the messages and
// the statistics of the network game are written into it.
// Reconstructed for dfsrc from dfbhd.exe (0x4467e0..0x446c00).

#include <stdlib.h>
#include <string.h>
#include "databuf.h"

extern "C" char g_NoText[];                                  // 0x71e014, "" (dcb.cpp)

// The copy of StrCopy (mutex.cpp) that this file inlines.
static inline void CopyText(char *dst, char *src, int size)
{
    if (!dst || size < 1)
        return;
    if (src) {
        while (size > 1 && *src) {
            *dst++ = *src++;
            size--;
        }
    }
    *dst = 0;
}

// 0x4467e0
CDataBuf::CDataBuf()
{
    memset(this, 0, sizeof(*this));
    Init(0x400, 0);
}

// 0x446850: frees the data (the destructor).
void CDataBuf::Free(void)
{
    SetSize(0);
    pos = 0;
}

// 0x446870: empties the buffer; it grows by grow bytes.
void CDataBuf::Init(int grow, char *name)
{
    if (grow < 1)
        grow = 1;
    SetSize(0);
    data = 0;
    size = 0;
    len = 0;
    pos = 0;
    this->grow = grow;
    if (name)
        CopyText(this->name, name, 0x20);
    else
        CopyText(this->name, g_NoText, 0x20);
}

// 0x446910
char *CDataBuf::Data(void)
{
    return data;
}

// 0x446920
int CDataBuf::Length(void)
{
    return len;
}

// 0x446930: cuts the data to n bytes.
void CDataBuf::Truncate(int n)
{
    if (n < 0)
        n = 0;
    if (n > len)
        n = len;
    len = n;
    if (pos > n)
        pos = n;
}

// 0x446960: near: retail loads the field first and adds the offset (the
// operands of 2 adds). A local (n = pos; n += offset) gives that order in
// one branch, but when both branches use it, VC6 merges their tails (65
// bytes). Tried for the second add: offset = len + offset, a cast, a
// second local (also with another name), a ternary, a switch, a dead
// use of the local (before the clamp, after it, after the store). Moves the position (whence 0: from
// the start, 1: from the position, 2: from the end).
int CDataBuf::Seek(int whence, int offset)
{
    if (whence == 0) {
        if (offset < 0)
            offset = 0;
        return pos = offset;
    }
    if (whence == 1) {
        int n = pos;
        n += offset;
        if (n < 0)
            n = 0;
        return pos = n;
    }
    if (whence == 2) {
        offset += len;
        if (offset < 0)
            offset = 0;
        return pos = offset;
    }
    return -1;
}

// 0x4469b0: changes the size of the block (the new bytes are zero).
int CDataBuf::SetSize(int n)
{
    char *p;

    if (n < 0)
        return -1;
    if (size == n)
        return 0;
    if (n == 0) {
        if (data)
            free(data);
        data = 0;
        size = 0;
        return 0;
    }
    p = (char *)malloc(n + 1);
    if (!p)
        return -1;
    if (data) {
        if (n <= size)
            memcpy(p, data, n);
        else {
            memcpy(p, data, size);
            memset(p + size, 0, n - size + 1);
        }
        free(data);
    } else
        memset(p, 0, n + 1);
    data = p;
    size = n;
    return 0;
}

// 0x446ad0: writes n bytes at the position.
int CDataBuf::Write(void *src, int n)
{
    int r;
    int s;

    if (!src)
        return -1;
    if (n < 0)
        n = 0;
    if (pos + n > size) {
        for (s = size + grow; s < pos + n; s += grow)
            ;
        r = SetSize(s);
        if (r < 0)
            return r;
    }
    if (n)
        memcpy(data + pos, src, n);
    if (pos + n > len) {
        len = pos + n;
        data[pos + n] = 0;
        pos = len;
    } else
        pos += n;
    return n;
}

// 0x446b70
int CDataBuf::WriteChar(char c)
{
    return Write(&c, 1);
}

// 0x446b90
int CDataBuf::WriteShort(short s)
{
    return Write(&s, 2);
}

// 0x446bb0
int CDataBuf::WriteInt(int i)
{
    return Write(&i, 4);
}

// 0x446bd0: writes a text with its end.
int CDataBuf::WriteText(char *text)
{
    if (!text)
        return -1;
    return Write(text, strlen(text) + 1);
}
