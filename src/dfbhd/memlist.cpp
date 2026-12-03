// memlist.cpp -- a list of named memory blocks with a mutex (the global
// list "Global").
// Reconstructed for dfsrc from dfbhd.exe (0x446c00..0x446de0).

#include <stdlib.h>
#include <string.h>
#include "mutex.h"

class MemList;

// The header of a memory block (0x1c bytes); the data follows it.
struct MEMBLOCK {
    MemList *list;                              // +0x00
    MEMBLOCK *prev;                             // +0x04
    MEMBLOCK *next;                             // +0x08
    int size;                                   // +0x0c
    char unknown10[0x1c - 0x10];
};

// A list of memory blocks (0x44 bytes).
class MemList {
public:
    char name[0x20];                            // +0x00
    int flags;                                  // +0x20, 1: the list is used, 2: lock the mutex
    Mutex mutex;                                // +0x24
    int unknown28;                              // +0x28
    int unknown2c;                              // +0x2c
    MEMBLOCK *head;                             // +0x30
    MEMBLOCK *tail;                             // +0x34
    int count;                                  // +0x38
    int total;                                  // +0x3c
    int unknown40;                              // +0x40

    MemList(char *name, int flags);
    ~MemList();
    void FreeAll(void);
};

char *g_MemListName = "UNNAMED";                             // 0x6260dc

MemList g_GlobalMem("Global", 3);                            // 0x8172f8 (0x446c00: its initialiser)

inline void MemList::FreeAll(void)
{
    MEMBLOCK *b;
    MEMBLOCK *prev;

    for (b = tail; b; b = prev) {
        prev = b->prev;
        MemFree(b + 1);
    }
    mutex.Close();
}

// 0x446c30
MemList::MemList(char *name, int flags)
{
    memset(this, 0, sizeof(*this));
    FreeAll();
    if (name)
        StrCopy(this->name, name, 0x20);
    else
        StrCopy(this->name, g_MemListName, 0x20);
    this->flags = flags;
    mutex.Create();
    unknown28 = 0;
    unknown2c = 0;
    head = 0;
    tail = 0;
    count = 0;
    total = 0;
    unknown40 = 0;
}

// 0x446ce0
MemList::~MemList()
{
    FreeAll();
}

void MemTrace(const void *p);
#define MEMTRACE(p) { int memtrace = 0; if (memtrace) MemTrace(p); }

// 0x446d50: frees a block of a list.
void MemFree(void *p)
{
    MEMBLOCK *b;
    MemList *list;
    Mutex *mutex;
    int lock;

    if (!p)
        return;
    b = (MEMBLOCK *)p - 1;
    list = b->list;
    if (list && (1 & list->flags)) {
        // the flags are read, then masked; a trace of the list between
        // (a debug build's) gives retail's code (the permuter farm found it)
        lock = list->flags;
        MEMTRACE(list);
        lock &= 2;
        mutex = &list->mutex;
        if (lock)
            mutex->Lock(-1);
        if (b->prev)
            b->prev->next = b->next;
        else
            list->head = b->next;
        if (b->next)
            b->next->prev = b->prev;
        else
            list->tail = b->prev;
        list->count--;
        list->total -= b->size;
        if (lock)
            mutex->Unlock();
    }
    free(b);
}

