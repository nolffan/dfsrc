// inet.cpp -- the inet layer of the network library: the list of the
// memory blocks of the library (net_Alloc, net_Free) and its mutex, the
// message buffers of the inet interface, NetFile.
// Reconstructed for dfsrc from dfbhd.exe (0x5bc920..0x5bd720).

#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "netlib.h"

// A mutex of the library (a handle in a block of its own).
class NetMutex {
public:
    HANDLE h;

    static NetMutex *Create(void);
    static void Destroy(NetMutex **m);
    int Lock(int timeout);
    int Unlock(void);
};

// The header of a memory block (0x10 bytes); the data and the name
// follow it.
struct NETBLOCK {
    NETBLOCK *next;                             // +0x00
    NETBLOCK *prev;                             // +0x04
    char *name;                                 // +0x08
    int size;                                   // +0x0c
};

// The list of the memory blocks (0x14 bytes, at 0xecdf68).
class NetMemList {
public:
    NetMutex *mutex;                            // +0x00
    NETBLOCK *tail;                             // +0x04
    NETBLOCK *head;                             // +0x08
    int count;                                  // +0x0c
    int total;                                  // +0x10

    NetMemList();
    ~NetMemList();
};

extern "C" char g_unk71e014[];                               // 0x71e014

NetMemList g_NetMem;                                         // 0xecdf68 (0x5bc920: its initialiser)
extern "C" char *g_NetAllocName = g_unk71e014;               // 0x65e470

// 0x5bc960: a block of size bytes (flags 1: cleared) with the name.
extern "C" void *net_Alloc(int size, int flags, const char *name)
{
    NETBLOCK *b;
    char *data;

    if (size < 1)
        size = 1;
    if (!name)
        name = g_NetAllocName;
    b = (NETBLOCK *)malloc(strlen(name) + size + 0x11);
    if (!b)
        return 0;
    data = (char *)(b + 1);
    if (flags & 1)
        memset(data, 0, size);
    b->name = data + size;
    strcpy(b->name, name);
    b->size = size;
    if (g_NetMem.mutex)
        g_NetMem.mutex->Lock(-1);
    b->next = g_NetMem.head;
    b->prev = 0;
    if (b->next)
        b->next->prev = b;
    else
        g_NetMem.tail = b;
    if (b->prev)
        b->prev->next = b;
    else
        g_NetMem.head = b;
    g_NetMem.count++;
    g_NetMem.total += size;
    if (g_NetMem.mutex)
        g_NetMem.mutex->Unlock();
    return data;
}

// 0x5bca70
extern "C" void net_Free(void *p)
{
    NETBLOCK *b;

    if (!p)
        return;
    b = (NETBLOCK *)p - 1;
    if (g_NetMem.mutex)
        g_NetMem.mutex->Lock(-1);
    if (b->next)
        b->next->prev = b->prev;
    else
        g_NetMem.tail = b->prev;
    if (b->prev)
        b->prev->next = b->next;
    else
        g_NetMem.head = b->next;
    g_NetMem.count--;
    g_NetMem.total -= b->size;
    if (g_NetMem.mutex)
        g_NetMem.mutex->Unlock();
    free(b);
}

// 0x5bcb00
NetMemList::NetMemList()
{
    memset(this, 0, sizeof(*this));
    mutex = NetMutex::Create();
    tail = 0;
    head = 0;
    count = 0;
    total = 0;
}

// 0x5bcb30: frees the blocks that are left.
NetMemList::~NetMemList()
{
    while (tail)
        net_Free(tail + 1);
    NetMutex::Destroy(&mutex);
}

// 0x5bcb60..0x5bd550: the message buffers of the inet interface (todo).

// 0x5bd550
NetMutex *NetMutex::Create(void)
{
    HANDLE h;
    NetMutex *m;

    h = CreateMutex(0, 0, 0);
    if (!h)
        return 0;
    m = (NetMutex *)malloc(sizeof(NetMutex));
    if (!m) {
        CloseHandle(h);
        return 0;
    }
    m->h = h;
    return m;
}

// 0x5bd590
void NetMutex::Destroy(NetMutex **m)
{
    if (*m) {
        if ((*m)->h) {
            CloseHandle((*m)->h);
            (*m)->h = 0;
        }
        free(*m);
        *m = 0;
    }
}

// 0x5bd5d0
int NetMutex::Lock(int timeout)
{
    if (!h)
        return -1;
    if (timeout == -1)
        timeout = INFINITE;
    return WaitForSingleObject(h, timeout) ? -1 : 0;
}

// (0x446eb0: the link folded it into an identical function of the game)
int NetMutex::Unlock(void)
{
    if (!h)
        return -1;
    return ReleaseMutex(h) ? 0 : -1;
}

// 0x5bd600: 1 if name is one file (not a directory).
extern "C" int netfile_Exists(const char *name)
{
    WIN32_FIND_DATA fd;
    WIN32_FIND_DATA next;
    HANDLE h;

    h = FindFirstFile(name, &fd);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    if (FindNextFile(h, &next)) {
        FindClose(h);
        return 0;
    }
    if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
        FindClose(h);
        return 0;
    }
    FindClose(h);
    return 1;
}

// 0x5bd680 (near: block order and registers; retail puts the success
// after the shared close): the file in a block of net_Alloc.
extern "C" void *netfile_Load(const char *name, int *size)
{
    HFILE f;
    LONG n;
    void *buf;
    long r;

    if (!name)
        return 0;
    f = _lopen(name, 0);
    if (f == HFILE_ERROR)
        return 0;
    n = _llseek(f, 0, 2);
    if (n != -1 && n && _llseek(f, 0, 0) >= 0) {
        buf = net_Alloc(n, 0, "file buffer (NetFile::Load)");
        if (buf) {
            r = _hread(f, buf, n);
            if (r == -1 || r != n) {
                net_Free(buf);
            } else {
                _lclose(f);
                if (size)
                    *size = n;
                return buf;
            }
        }
    }
    _lclose(f);
    return 0;
}
