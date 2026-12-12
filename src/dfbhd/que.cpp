// que.cpp -- the message queues of the network library: a ring of 0x1000
// copies of messages, locked with a flag.
// Reconstructed for dfsrc from dfbhd.exe (0x5c18f0..0x5c1bd0); the last
// object of the network library, before libcmt.

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "netlib.h"

// 0x5c18f0
void que_Init(QUE *q)
{
    q->entries = (QUEENTRY *)net_Alloc(QUE_ENTRIES * sizeof(QUEENTRY), 0, "que->QueBuffer");
    memset(q->entries, 0, QUE_ENTRIES * sizeof(QUEENTRY));
    q->tail = q->head = q->entries;
    q->count = 0;
    q->lock = 0;
}

// 0x5c1930
void que_Log(const char *msg, int count)
{
    if (g_NetSock.dump && g_NetSock.dumpfile)
        fprintf(g_NetSock.dumpfile, "\n***** %s [num msgs = %d] *****\n\n", msg, count);
}

// 0x5c1960. When the queue has no entries, it stays locked (see
// docs/RETAIL_BUGS.md).
void que_Free(QUE *q)
{
    QUEENTRY *e;
    int i;

    while (q->lock)
        Sleep(0);
    e = q->entries;
    q->lock = 1;
    if (e) {
        for (i = 0; i < QUE_ENTRIES; i++, e++) {
            if (e->buffer) {
                net_Free(e->buffer);
                e->buffer = 0;
            }
        }
        net_Free(q->entries);
        q->entries = 0;
        q->head = 0;
        q->tail = 0;
        q->lock = 0;
    }
#ifdef DFSRC_MODERN
    q->lock = 0;    // also for a queue without entries (RETAIL_BUGS.md)
#endif
}

// 0x5c19e0: adds a copy of data. With limit 1, a queue of 0x800 or more
// messages takes no more.
// near: register allocation. Retail: q in ebx, 0 in ebp (`xor %ebp,%ebp`
// is its first instruction after `push %ebp`), size in edi, e in esi.
// After the store of user1 and the load of e->buffer it copies e to ebp
// (`mov %esi,%ebp`); thus it has no zero register from there
// (`test %eax,%eax`, `movl $0x0,(%esi)`, `movl $0x0,0x10(%ebx)` at the
// end, and the early exits are not joined with the end). It adds 0x10 to
// ebp after the call of net_Alloc. Ours keeps 0 in a register to the end.
// Wave 6 found two forms that each give a part of retail's code:
// (1) `next = e;` after the store of user1 and `next++;` BEFORE the
// memcpy: retail's registers (ebx, ebp, esi, edi), but VC6 makes
// `lea 0x10(%esi),%edx` of the copy and the increment, keeps 0 in ebp and
// joins the exits (239 bytes).
// (2) `next = q->tail; if (!next) ...; next->user1 = user1; e = next;`
// and `next++;` before the memcpy: the copy, the tests and the stores of
// 0 as retail (257 bytes), but the registers are rotated (q in ebp, 0 and
// then the copy in edi, size in esi, the entry in ebx).
// Not found: a form with the copy of (2) and the registers of (1).
// Earlier: next = e before the stores and next++ after the memcpy (no
// change: VC6 makes one variable of e and next).
void que_Add(void *data, int size, QUE *q, int user1, int user2, int limit)
{
    QUEENTRY *e;
    QUEENTRY *next;

    while (q->lock)
        Sleep(0);
    q->lock = 1;
    if (!size) {
        q->lock = 0;
        return;
    }
    if (limit == 1 && q->count >= 0x800) {
        q->lock = 0;
        return;
    }
    if (q->count >= 0xff6) {
        que_Log("QUE FULL", q->count);
        q->lock = 0;
        return;
    }
    e = q->tail;
    if (!e) {
        que_Log("QUE BUFFER IS NULL", q->count);
        q->lock = 0;
        return;
    }
    e->user1 = user1;
    e->size = size;
    e->user2 = user2;
    if (e->buffer) {
        net_Free(e->buffer);
        e->buffer = 0;
    }
    e->buffer = net_Alloc(size, 0, "entry->buffer");
    memcpy(e->buffer, data, size);
    next = e + 1;
    if (next >= q->entries + QUE_ENTRIES)
        next = q->entries;
    q->tail = next;
    q->count++;
    q->lock = 0;
}

// 0x5c1af0: takes the oldest message; 0 if there is none.
int que_Get(void *data, int *size, QUE *q, int *user1, int *user2)
{
    QUEENTRY *e;
    QUEENTRY *next;

    while (q->lock)
        Sleep(0);
    e = q->head;
    q->lock = 1;
    if (e == q->tail) {
        q->lock = 0;
        return 0;
    }
    next = e + 1;
    if (next >= q->entries + QUE_ENTRIES)
        next = q->entries;
    if (user1)
        *user1 = e->user1;
    if (user2)
        *user2 = e->user2;
    *size = e->size;
    memcpy(data, e->buffer, e->size);
    net_Free(e->buffer);
    e->buffer = 0;
    q->head = next;
    if (--q->count < 0)
        que_Log("NEGATIVE QUE COUNT", q->count);
    q->lock = 0;
    return 1;
}
