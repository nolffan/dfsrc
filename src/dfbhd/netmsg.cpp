// netmsg.cpp -- the messages of the game through the network library: the
// queue of the messages that the host sends to itself (the loopback), the
// queue of the replay, the simulated loss of messages (a percentage), the
// rates of the connection types (MODEM to T3), the split of a command line
// into words, the network log file and the counters on the screen.
// Reconstructed for dfsrc from dfbhd.exe (0x4318c0..0x433010). The name of
// the file is ours.

#include "dfint.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <windows.h>
#include "object.h"
#include "game.h"
#include "netlib.h"
#include "netmsg.h"
#ifdef DFSRC_MODERN
#include "modern.h"
#endif


// 0x432f40
void NETQUEUE::Reset()
{
    count = 0;
    len = 0;
}

// Adds a message to the end of the queue.
inline int NETQUEUE::Put(void *src, int size)
{
    char *p;

    if (len + size + 4 < 0x2000) {
        p = data + len;
        *(int *)p = size;
        if (size > 0) {
            if (!src)
                goto fail;
            memcpy(p + 4, src, size);
        }
        len += size + 4;
        count++;
        return 0;
    }
fail:
    return -1;
}

// A connection type (0x18 bytes).
struct NETRATE {
    char *name;                                 // +0x00
    int id;                                     // +0x04
    float maxrate;                              // +0x08
    float rate;                                 // +0x0c
    float maxrate2;                             // +0x10
    float scale;                                // +0x14
};

extern "C" {
void LoadBanList(void);                                    // 0x4a4960
void FreeBanList(void);                                    // 0x4a49a0
int FindPlayerById(int id);                                      // 0x4b1610
void UnitsInit(void);                                    // 0x4b1cf0
void UnitsFree(void);                                    // 0x4b1d70
void DrawViewText(VIEWPORT *view, int x, int y, int a, char *text, GAMEFONT *font, int color, int b); // 0x52dd90
}

extern int g_9e0660;                                         // 0x9e0660
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_IsHost;                                         // 0x9f2190
extern struct OPTIONS g_Options;                             // 0xa341b8 (menu.h)
#define g_LanMode (*(int *)((char *)&g_Options + 0x3a8))  // 0xa34560: g_Options.lanmode
extern int g_LossIn;                                         // 0x9ed624, the percentage of the lost messages
extern int g_LossOut;                                        // 0x9ed628
extern int g_ClientLossIn;                                   // 0x7c7288
extern int g_ClientLossOut;                                  // 0x7c728c
extern VIEWPORT g_Viewport;                                  // 0x9f72c0
extern GAMEFONT g_GameFonts[4];                                  // 0x95b9b0

struct STATEHDR {
    char data[0x40];
};

extern STATEMSG g_StateMsg;                                  // 0x9f3754
extern int g_StateMsgLen;                                    // 0x9fb3ec
extern char g_StateData1[];                                  // 0x9fa138
extern char g_StateData2[];                                  // 0x9fa93c
extern char g_StateData3[];                                  // 0x9ed6dc
extern int g_StateSize1;                                     // 0x9fb3dc
extern int g_StateSize2;                                     // 0x9fb3e0
extern int g_StateSize3;                                     // 0x9fb3e4

NETQUEUE g_LoopQueue;                                        // 0x7f0c20
NETQUEUE g_ReplayQueue;                                      // 0x7ecbf0
PLACE g_7eebf8;                                              // 0x7eebf8: a place (dcb.cpp sets its position, psp.cpp all of it)
char g_RecvBuf[0x2000];                                      // 0x7eec10
void *g_RecvData;                                            // 0x7f0c10
int g_RecvSize;                                              // 0x7f0c14
int g_RecvFrom;                                              // 0x7f0c18
int g_7f2c28;                                                // 0x7f2c28, after g_LoopQueue (client.cpp, clientmsg.cpp: a time)
void *g_StatsBlock;                                          // 0x7f2c38
int g_KeepStats;                                             // 0x7f2c3c
int g_ShowNetCounts;                                         // 0x7f2c44

// The version of the network protocol (client.cpp sends it, server.cpp
// tests it); the first .data of this file.
int g_Version = 5;                                           // 0x625530
// 0x625534: 1, a global that is not known.
char *g_LogEol = "\r\n";                                     // 0x625538
char *g_LogName = "_netlog.txt";                             // 0x62553c

// The connection types (0x625540).
NETRATE g_Rates[] = {
    { "MODEM", 0, 99999.0f, 33.0f, 99999.0f, 0.1f },
    { "60K_ISDN", 1, 99999.0f, 60.0f, 99999.0f, 1.0f / 9.0f },
    { "64K_ISDN", 2, 99999.0f, 64.0f, 99999.0f, 1.0f / 9.0f },
    { "80K_ISDN", 3, 99999.0f, 80.0f, 99999.0f, 1.0f / 9.0f },
    { "100K_ISDN", 4, 99999.0f, 100.0f, 99999.0f, 1.0f / 9.0f },
    { "128K_CABLEMODEM_DSL", 5, 99999.0f, 128.0f, 99999.0f, 1.0f / 9.0f },
    { "144K_CABLEMODEM_DSL", 6, 99999.0f, 144.0f, 99999.0f, 1.0f / 9.0f },
    { "192K_CABLEMODEM_DSL", 7, 99999.0f, 192.0f, 99999.0f, 1.0f / 9.0f },
    { "256K_CABLEMODEM_DSL", 8, 99999.0f, 256.0f, 99999.0f, 1.0f / 9.0f },
    { "350K_CABLEMODEM_DSL", 9, 99999.0f, 350.0f, 99999.0f, 1.0f / 9.0f },
    { "384K_CABLEMODEM_DSL", 10, 99999.0f, 384.0f, 99999.0f, 1.0f / 9.0f },
    { "512K_CABLEMODEM_DSL", 11, 99999.0f, 512.0f, 99999.0f, 1.0f / 9.0f },
    { "640K_CABLEMODEM_DSL", 12, 99999.0f, 640.0f, 99999.0f, 1.0f / 9.0f },
    { "768K_CABLEMODEM_DSL", 13, 99999.0f, 768.0f, 99999.0f, 1.0f / 9.0f },
    { "1MB_DSL", 14, 99999.0f, 1000.0f, 99999.0f, 1.0f / 9.0f },
    { "1_1MB_DSL", 15, 99999.0f, 1100.0f, 99999.0f, 1.0f / 9.0f },
    { "1_25MB_DSL", 16, 99999.0f, 1250.0f, 99999.0f, 1.0f / 9.0f },
    { "1_544MB_T1", 17, 99999.0f, 1544.0f, 99999.0f, 1.0f / 9.0f },
    { "44_736MB_T3", 18, 99999.0f, 44736.0f, 99999.0f, 1.0f / 9.0f },
    { 0, -1, 0.0f, 0.0f, 0.0f, 0.0f },
};

extern "C" {

// 0x431940
void NetNop(void)
{
}

// 0x431950: the send rate (the messages in each second) of a game type,
// and its kind.
int NetRateOfGame(int type, int *kind)
{
    int rate;

#ifdef DFSRC_MODERN
    // The community "64 Hz server patch": every type of game sends after
    // g_SendTicks ticks (retail: 12 on the internet, 1..12 on a LAN).
    // ServerSendTicks of [Network] in modern.ini; 0 keeps retail's rates.
    if (g_SendTicks) {
        if (kind)
            *kind = 1;
        return g_SendTicks;
    }
#endif
    switch (type) {
    case 0:
        rate = 1;
        if (kind)
            *kind = 0;
        break;
    case 2:
        if (g_IsHost) {
            if (g_LanMode == 1) {
                rate = 12;
                if (kind)
                    *kind = 1;
            } else if (g_LanMode == 2) {
                rate = 6;
                if (kind)
                    *kind = 2;
            } else if (g_LanMode == 4) {
                rate = 3;
                if (kind)
                    *kind = 4;
            } else {
                rate = 3;
                if (kind)
                    *kind = 4;
            }
            break;
        }
    case 3:
        rate = 6;
        if (kind)
            *kind = 2;
        break;
    case 1:
    case 4:
    case 5:
    case 6:
        rate = 12;
        if (kind)
            *kind = 1;
        break;
    default:
        rate = 1;
        if (kind)
            *kind = 1;
        break;
    }
    return rate;
}

// Finds a connection type.
inline NETRATE *FindRate(NETRATE *list, int id)
{
    NETRATE *r;

    if (list) {
        for (r = list; r->id >= 0; r++) {
            if (r->id == id)
                return r;
        }
    }
    return 0;
}

// 0x431a00: the messages that a connection type can take in each frame.
int NetRateMessages(int id, int half, int extra)
{
    float scale;
    NETRATE *r;
    int n, a, b;

    if (half == 1 || half == -1)
        scale = 0.5f;
    else
        scale = 1.0f;
    r = FindRate(g_Rates, id);
    n = 0;
    if (r) {
        a = (int)(r->rate * r->scale * scale * 0.5f);
        b = (int)(r->maxrate2 * r->scale * scale * (1.0f / 3.0f));
        n = (int)(r->maxrate * r->scale * scale);
        if (n > a)
            n = a;
        if (n > b)
            n = b;
    }
    if (n < 1)
        n = 1;
    if (extra)
        n++;
    if (n > 50)
        n = 50;
    return n;
}

// An entry of a list that BuildIndex indexes (0x10 bytes; the list ends
// with an entry whose second field is 0).
struct INDEXED {
    int index;                                  // +0x00
    int used;                                   // +0x04
    int unknown08;
    int unknown0c;
};

// 0x431ac0: makes the table of the pointers to the entries of a list by
// their index (the table is made again when its size changes).
int BuildIndex(INDEXED ***ptable, int *pcount, INDEXED *list)
{
    INDEXED **table;
    INDEXED *e;
    int n, max;

    if (!list) {
        table = 0;
        n = 0;
    } else {
        max = -1;
        for (e = list; e->used; e++) {
            if (e->index >= max)
                max = e->index;
        }
        if (max < 0) {
            table = 0;
            n = 0;
        } else {
            n = max + 1;
            if (n == *pcount)
                table = *ptable;
            else {
                table = (INDEXED **)malloc(n * sizeof(INDEXED *));
                if (!table)
                    return -1;
            }
            memset(table, 0, n * sizeof(INDEXED *));
            for (e = list; e->used; e++)
                table[e->index] = e;
        }
    }
    if (table != *ptable) {
        if (*ptable)
            free(*ptable);
        *ptable = table;
        *pcount = n;
    }
    return 0;
}

// 0x431b70: splits the text into words (a text in quotes is one word):
// the words are copied into buf and argv points to them. Returns the
// count of the words.
int SplitArgs(char *text, char *buf, char **argv)
{
    int n, quote, inword;

    if (!text)
        return 0;
    if (!buf)
        return 0;
    if (!argv)
        return 0;
    quote = 0;
    n = 0;
    inword = 0;
    for (; *text; text++) {
        if (*text == ' ' && !quote) {
            if (inword) {
                *buf++ = 0;
                inword = 0;
            }
            continue;
        }
        if (!inword) {
            n++;
            *argv++ = buf;
            inword = 1;
        }
        if (*text == '"')
            quote = !quote;
        else if (*text == '\\')
            *buf++ = *text;
        else
            *buf++ = *text;
    }
    if (inword)
        *buf = 0;
    return n;
}

// 0x431c10: compares two texts, the case ignored.
int SameWord(char *a, char *b)
{
    if (a && b) {
        while (toupper(*a) == toupper(*b) && *a && *b) {
            a++;
            b++;
        }
        if (!*a && !*b)
            return 1;
    }
    return 0;
}

// 0x431c90
void NetUpdate(void)
{
    if (g_Multiplayer)
        g_NetAPI.Update();
}

// 0x431cb0: writes the header of a queued message (the flags, the type,
// the length in one or two bytes) and its data. Returns the size.
int PutQueued(char *buf, int flags, char type, int unused, void *data, int size)
{
    char *p;
    unsigned char f;

    if (!data)
        size = 0;
    f = 0;
    if (flags & 2)
        f = 0x10;
    if (flags & 4)
        f |= 8;
    if (size) {
        if (size > 0xff)
            f |= 0x40;
        else if (size > 0)
            f |= 0x80;
    }
    p = buf;
    *p++ = f;
    *p++ = type;
    if ((f & 0xc0) == 0x40) {
        *(short *)p = size;
        p += 2;
    } else if ((f & 0xc0) == 0x80) {
        *p++ = size;
    }
    if (size > 0) {
        memcpy(p, data, size);
        p += size;
    }
    return p - buf;
}

// 0x431d40: builds the state message from its header and the data of the
// kind that the flags give.
void BuildStateMsg2(STATEHDR *hdr, unsigned int flags)
{
    char *p;
    int n;

    *(STATEHDR *)g_StateMsg.header = *hdr;
    if (!(flags & 0x800) && (flags & 0x400)) {
        if (flags & 1) {
            n = g_StateSize1;
            g_StateMsg.size = n;
            p = g_StateMsg.data;
            if (n > 0) {
                memcpy(p, g_StateData1, n);
                p += n;
            }
        } else if (flags & 0x1000) {
            n = g_StateSize2;
            g_StateMsg.size = n;
            p = g_StateMsg.data;
            if (n > 0) {
                memcpy(p, g_StateData2, n);
                p += n;
            }
        } else {
            n = g_StateSize3;
            g_StateMsg.size = n;
            p = g_StateMsg.data;
            if (n > 0) {
                memcpy(p, g_StateData3, n);
                p += n;
            }
        }
    } else {
        g_StateMsg.size = 0;
        p = g_StateMsg.data;
    }
    g_StateMsgLen = p - (char *)&g_StateMsg;
}

// 0x431e10: the next message for the host: first from the replay queue,
// then from the network. Returns 0, -1 (an error or a lost message) or
// -2 (no message).
int HostRecv(int *slot, void *buf, int size, int *len, int *source)
{
    int n, r;

    if (source)
        *source = 0;
    if (slot)
        *slot = 0;
    if (len)
        *len = 0;
    if (g_ReplayQueue.Get(g_RecvBuf, sizeof(g_RecvBuf), &n) >= 0) {
        g_RecvFrom = g_NetPlayerId;
        g_RecvData = g_RecvBuf;
        g_RecvSize = n;
        if (size < n)
            return -1;
        memcpy(buf, g_RecvBuf, n);
        if (len)
            *len = g_RecvSize;
        if (source)
            *source = 2;
        r = FindPlayerById(g_RecvFrom);
        if (!r)
            return -1;
        if (slot)
            *slot = r;
        return 0;
    }
    if (g_Multiplayer) {
        g_RecvData = g_NetAPI.Receive();
        if (!g_RecvData) {
            g_RecvFrom = 0;
            g_RecvSize = 0;
            return -2;
        }
        if (g_LossIn) {
            if (g_LossIn == 100)
                return -1;
            if ((rand() >> 2) % 101 < g_LossIn)
                return -1;
        }
        g_RecvFrom = g_NetFromId;
        g_RecvData = g_NetMsgData;
        g_RecvSize = g_NetMsgSize;
        if (size < g_NetMsgSize)
            return -1;
        memcpy(buf, g_NetMsgData, g_RecvSize);
        if (len)
            *len = g_RecvSize;
        if (source)
            *source = 1;
        r = FindPlayerById(g_RecvFrom);
        if (!r)
            return -1;
        if (slot)
            *slot = r;
        return 0;
    }
    return -2;
}

// 0x431fb0: sends a message to a player (to the loopback queue if it is
// the local player).
int HostSendTo(int to, void *data, int size)
{
    // The rest is in an else: without it the inlined Put's two failures
    // jump to the second "return -1".
    if (to == g_NetLocalId)
        return g_LoopQueue.Put(data, size);
    else {
        if (g_LossOut) {
            if (g_LossOut == 100)
                return -1;
            if ((rand() >> 2) % 101 < g_LossOut)
                return -1;
        }
        g_NetAPI.SendTo(data, size, to);
        return 0;
    }
}

// 0x432070: the next message for the client.
int NetRecv(void *buf, int size, int *len, int *from, int *source)
{
    int n;

    if (source)
        *source = 0;
    if (len)
        *len = 0;
    if (from)
        *from = -1;
    if (!g_IsHost && g_Multiplayer) {
        g_RecvData = g_NetAPI.Receive();
        if (!g_RecvData) {
            g_RecvFrom = 0;
            g_RecvSize = 0;
            return -2;
        }
        {
            if (g_ClientLossIn) {
                if (g_ClientLossIn == 100)
                    return -1;
                if ((rand() >> 2) % 101 < g_ClientLossIn)
                    return -1;
            }
            g_RecvFrom = g_NetFromId;
            g_RecvData = g_NetMsgData;
            g_RecvSize = g_NetMsgSize;
            if (size < g_NetMsgSize)
                return -1;
            memcpy(buf, g_NetMsgData, g_RecvSize);
            if (len)
                *len = g_RecvSize;
            if (from)
                *from = g_NetFromId;
            if (source)
                *source = 1;
            return 0;
        }
    } else if (g_LoopQueue.Get(g_RecvBuf, sizeof(g_RecvBuf), &n) >= 0) {
        g_RecvFrom = 0;
        g_RecvData = g_RecvBuf;
        g_RecvSize = n;
        if (size < n)
            return -1;
        memcpy(buf, g_RecvBuf, n);
        if (len)
            *len = g_RecvSize;
        if (from)
            *from = g_RecvFrom;
        if (source)
            *source = 2;
        return 0;
    }
    return -2;
}

// 0x432210: sends a message to the host (to the replay queue in a replay).
// The loss test is in an else: without it the two failures of the inline
// Put jump to the second "return -1".
int SendToHost(void *data, int size)
{
    if (g_IsHost) {
        if (g_ReplayQueue.Put(data, size))
            return -1;
        return 0;
    } else {
        if (g_ClientLossOut) {
            if (g_ClientLossOut == 100)
                return -1;
            if ((rand() >> 2) % 101 < g_ClientLossOut)
                return -1;
        }
        g_NetAPI.Send(data, size);
        return 0;
    }
}

// 0x4322c0: adds a line to the network log file.
void NetLog(char *file, char *text)
{
    int f;
    char line[0x800];

    f = _lopen(file, 0x11);
    if (f == -1) {
        f = _lcreat(file, 0);
        if (f == -1)
            return;
    }
    if (_llseek(f, 0, 2) != -1) {
        sprintf(line, "%s%s", text, g_LogEol);
        _hwrite(f, line, strlen(line));
    }
    _lclose(f);
}

// 0x432350: shows the counts of the bad messages.
void DrawNetCounts(void)
{
    char text[0x200];

    if (g_Multiplayer && g_ShowNetCounts) {
        sprintf(text, "S: %ld    C:%ld", g_NetAPI.netbadmsgs, g_NetAPI.clientbadmsgs);
        DrawViewText(&g_Viewport, 0x80, 0x180, 0, text, &g_GameFonts[1], -1, 0);
    }
}

// 0x4323c0: counts a message that was sent.
void CountSent(NETCOUNTS *c, int len)
{
    c->sent += len;
    c->nsent++;
}

// 0x4323e0: counts a message that was received.
void CountReceived(NETCOUNTS *c, int len)
{
    c->received += len;
    c->nreceived++;
}

// 0x432400: keeps the counts of the last period.
void MarkCounts(NETCOUNTS *c)
{
    c->lastsent = c->sent;
    c->lastreceived = c->received;
    c->lastnsent = c->nsent;
    c->lastnreceived = c->nreceived;
}

// 0x432420
void ClearCounts(NETCOUNTS *c)
{
    c->sent = 0;
    c->received = 0;
    c->nsent = 0;
    c->nreceived = 0;
}

// 0x432440: gives a message back to the free list of its connection.
void ReleaseQueued(QUEUED **pq)
{
    CNetClient *net;

    if (*pq && (*pq)->used) {
        net = (*pq)->owner;
        LIST_REMOVE(net->used, *pq)
        LIST_ADDTAIL(net->free, *pq)
        (*pq)->used = 0;
        *pq = 0;
    }
}

}

// 0x4324d0: counts down the retries of a message. Returns 1 when they
// are used up.
int QUEUED::Tick(int n)
{
    if (seq && retries >= 0) {
        if (retries > n)
            retries -= n;
        else {
            retries = 0;
            return 1;
        }
    }
    return 0;
}

// 0x432510: clears the connection and puts all the messages in the free
// list.
void CNetClient::Open(int m)
{
    QUEUED *q;
    int i;

    memset(this, 0, sizeof(*this));
    free.head = 0;
    free.tail = 0;
    free.count = 0;
    used.head = 0;
    used.tail = 0;
    used.count = 0;
    full = 0;
    changed = 0;
    time = GetTickCount() + 10000;
    q = slots;
    for (i = 0x400; i; i--) {
        q->owner = this;
        q->used = 0;
        LIST_ADDTAIL(free, q)
        q++;
    }
    unknown1c = 0;
    unknown20 = 0;
    unknown24 = 0;
    mode = m;
}

// 0x4325b0: frees the messages that the packets up to seq took.
void CNetClient::Ack(unsigned int seq)
{
    QUEUED *q, *next;

    for (q = used.head; q; q = next) {
        next = q->next;
        if (q->seq && q->seq <= seq) {
            LIST_REMOVE(used, q)
            LIST_ADDTAIL(free, q)
            q->used = 0;
        }
    }
}

// 0x432640: queues a message. When no message is free, it takes the one
// with the fewest retries.
int CNetClient::Send(int type, unsigned int flags, int retries, void *data, int len)
{
    QUEUED *q, *p;

    if (full)
        return 0;
    if (len > 0x280)
        goto fail;
    if (!free.head) {
        q = 0;
        for (p = used.head; p; p = p->next) {
            if (p->retries != -1 && (!q || p->retries < q->retries))
                q = p;
        }
        if (!q) {
fail:
            if (retries == -1)
                full = 1;
            return -1;
        }
        LIST_REMOVE(used, q)
    } else {
        q = free.head;
        LIST_REMOVE(free, q)
    }
    q->used = 1;
    LIST_ADDTAIL(used, q)
    q->type = type;
    q->seq = 0;
    q->len = len;
    q->sent = 0;
    if (flags & 4) {
        retries = 0;
        flags &= ~3;
    }
    if (flags & 2) {
        retries = -1;
        flags |= 3;
    } else if (retries == -1)
        flags |= 3;
    q->retries = retries;
    q->flags = flags;
    if (len > 0 && data)
        memcpy(q->data, data, len);
    changed = 1;
    return 0;
}

extern "C" {

// Finds an identifier.
inline IDENTRY *FindId(IDTABLE *t, int id)
{
    IDENTRY *e = t->ids;
    int i;

    for (i = t->nids; i > 0; i--) {
        if (e->id == id)
            return e;
        e++;
    }
    return 0;
}

// Finds a key of an identifier.
inline IDKEY *FindKey(IDENTRY *e, int key)
{
    IDKEY *k;

    for (k = e->head; k; k = k->next) {
        if (k->key == key)
            return k;
    }
    return 0;
}

// 0x4327a0: counts a key of an identifier.
int AddIdKey(IDTABLE *t, int id, int key)
{
    IDENTRY *e;
    IDKEY *k;

    if (!t)
        return -1;
    e = FindId(t, id);
    if (!e) {
        if (t->nids == t->maxids)
            return -1;
        e = &t->ids[t->nids++];
        e->id = id;
        e->count = 0;
        e->unknown08 = 0;
        e->head = 0;
        e->tail = 0;
        e->nkeys = 0;
    }
    k = FindKey(e, key);
    if (!k) {
        if (e->nkeys >= t->maxper)
            return -1;
        if (t->nkeys == t->maxkeys)
            return -1;
        k = &t->keys[t->nkeys++];
        k->next = 0;
        k->key = key;
        k->count = 0;
        k->prev = 0;
#ifdef DFSRC_MODERN
        k->next = e->head;  // link the old head (RETAIL_BUGS.md)
#endif
        e->head = k;
        if (k->next)
            k->next->prev = k;
        else
            e->tail = k;
        e->nkeys++;
    }
    e->count++;
    k->count++;
    return 0;
}

// 0x432880: the start of a session: the statistics are kept when their
// block exists.
void BeginSession(void)
{
    g_KeepStats = g_StatsBlock != 0;
    LoadBanList();
    UnitsInit();
    g_9e0660 = 0;
}

// 0x4328b0: the end of a session.
void EndSession(void)
{
    if (g_StatsBlock) {
        free(g_StatsBlock);
        g_StatsBlock = 0;
    }
    g_KeepStats = 0;
    FreeBanList();
    UnitsFree();
}

// 0x4328e0: tests that the name is one file (not a directory, not a
// pattern of more than one file).
int IsFile(char *name)
{
    HANDLE h;
    WIN32_FIND_DATA fd;
    WIN32_FIND_DATA next;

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

// 0x432950: opens a log file: mode 1 to write it from the start, mode 2
// to add to its end.
int OpenLog(char *name, int *file, int mode)
{
    int f;

    if (!name)
        return -1;
    if (mode == 1)
        f = _lopen(name, 0);
    else if (mode == 2)
        f = _lopen(name, 0x11);
    else
        return -1;
    if (f == -1) {
        f = _lcreat(name, 0);
        if (f == -1)
            return -1;
    }
    if (mode == 2 && _llseek(f, 0, mode) == -1) {
        _lclose(f);
        return -1;
    }
    if (file)
        *file = f;
    return 0;
}

// 0x4329d0: writes a line to a log file.
void WriteLogLine(int file, char *text)
{
    _hwrite(file, text, strlen(text));
    _hwrite(file, g_LogEol, strlen(g_LogEol));
}

// 0x432a10
void CloseLog(int file)
{
    _lclose(file);
}

// 0x432a20: packs an int into 16 bits: a mantissa of 12 bits, a shift
// in the bits 1..3 and the sign in bit 0.
short PackInt(int v)
{
    short r;

#ifdef DFSRC_NOASM
    {
        unsigned int e = (unsigned int)v ^ (unsigned int)(v >> 31);
        unsigned int s = (unsigned int)v >> 31;
        /* (bsr of 0 leaves ecx as it was in retail: any shift gives 0 back) */
        int b = e ? 31 - __builtin_clz(e) : 0;
        unsigned int sh = (b < 15 ? 0 : (unsigned int)(b - 15)) | 1;

        r = (short)(((e >> sh) & 0xfffffff0u) | (sh & 14) | s);
    }
#else
    __asm {
        push eax
        push ebp
        push ecx
        push edx
        mov eax, v
        mov ebp, eax
        sar ebp, 31
        xor eax, ebp
        shr ebp, 31
        bsr ecx, eax
        sub ecx, 15
        rcr edx, 1
        sar edx, 31
        not edx
        and ecx, edx
        or ecx, 1
        shr eax, cl
        and ecx, 14
        or ecx, ebp
        and eax, 0xfffffff0
        or eax, ecx
        pop edx
        pop ecx
        pop ebp
        mov r, ax
        pop eax
    }
#endif
    return r;
}

// 0x432a70: the int of PackInt.
int UnpackInt(short v)
{
    int r;

#ifdef DFSRC_NOASM
    {
        unsigned int u = (unsigned short)v;
        unsigned int m = (u & 0xfff0) << ((u & 15) | 1);

        r = (int)(m ^ (unsigned int)((u & 1) ? -1 : 0));
    }
#else
    __asm {
        push eax
        push ecx
        push ebp
        xor eax, eax
        mov ax, v
        mov ecx, eax
        mov ebp, eax
        and ecx, 15
        and eax, 0xfff0
        ror ebp, 1
        or ecx, 1
        sar ebp, 31
        shl eax, cl
        xor eax, ebp
        pop ebp
        pop ecx
        mov r, eax
        pop eax
    }
#endif
    return r;
}

// 0x432ab0: lists the sequence numbers of the files that did not come
// (after the last one that the connection took). Returns the count.
int ListMissing(int *ids, int max, CNetClient *net, CFileList *files, int all)
{
    int seq, n, left, last;
    FILEENTRY *f, *best;
    int *p;

    seq = net->unknown20 + 1;
    p = ids;
    *p++ = seq;
    left = max - 1;
    n = 1;
    if (left > 0) {
        if (all) {
            *p++ = 0;
            n = 2;
            left--;
        }
        f = files->files.head;
        if (f) {
            best = f;
            last = f->seq;
            for (f = f->next; f; f = f->next) {
                if (f->seq > last) {
                    best = f;
                    last = f->seq;
                }
            }
            if (best) {
                for (seq++; left && seq < best->seq; seq++) {
                    if (!FindFile(files, seq)) {
                        *p++ = seq;
                        n++;
                        left--;
                    }
                }
            }
        }
    }
    return n;
}

// A dead use of a value: a call in a branch that only the optimizer
// removes (client.h has the same macro). MsgReadTrace is not defined.
void MsgReadTrace(const void *p);
#define MSGTRACE(p) { int msgtrace = 0; if (msgtrace) MsgReadTrace(p); }
#define MSGREADU(p, T) (*(T *)((unsigned)((p) += sizeof(T)) - sizeof(T)))

// The handler of a message type, or 0.
static inline MSGHANDLER *FindHandler(MSGHANDLER **table, unsigned int n, unsigned int type)
{
    if (table && type < n)
        return table[type];
    return 0;
}

// 0x432b70: gives each message of a packet to the handler of its type.
// The end of the data is a member of a local structure of 0x10 bytes (the
// other members are not known), as in server.cpp.
void NetDispatch(CNetClient *net, MSGHANDLER **table, unsigned int n, MSGFUNC deflt,
                 DFINT from, char *data, int len, unsigned int flags)
{
    char *p;
    struct {
        int unknown00;
        int unknown04;
        char *end;
        int unknown0c;
    } w;
    unsigned char f, type;
    int size, ok;
    MSGHANDLER *h;

    p = data;
    w.end = data + len;
    while (1) {
        if (p >= w.end)
            break;
        f = MSGREADU(p, unsigned char);
        type = MSGREADU(p, unsigned char);
        if ((f & 0xc0) == 0x80) {
            p++;
            size = ((unsigned char *)p)[-1];
        } else if ((f & 0xc0) == 0x40) {
            p += 2;
            size = ((unsigned short *)p)[-1];
        } else
            size = 0;
        MSGTRACE(&w);
        if (f & 0x10)
            net->unknown19 = 1;
        ok = 1;
        if (f & 8) {
            if (!(flags & 0x100) && (flags & 0x200))
                ok = 0;
        } else if (flags & 0x100)
            ok = 0;
        if (!(((flags & 0x100) && !(f & 8)) || !ok)) {
            h = FindHandler(table, n, type);
            if (h) {
                h->fn(from, p, size);
                p += size;
                continue;
            }
            if (deflt)
                deflt(from, p, size);
        }
        p += size;
    }
}

// 0x432c50: takes a request out of its list: frees it (del) or moves it
// to the list of the requests that are done.
void ReleaseFileReq(FILEREQ **pr, int del)
{
    CFileList *l;

    if (!*pr)
        return;
    if (!del && !(*pr)->pending)
        return;
    l = (*pr)->owner;
    if ((*pr)->pending)
        LIST_REMOVE(l->pending, *pr)
    else
        LIST_REMOVE(l->done, *pr)
    if (del) {
        free(*pr);
        *pr = 0;
        return;
    }
    (*pr)->owner = l;
#ifdef DFSRC_MODERN
    (*pr)->prev = l->done.tail;     // retail: the pending tail (RETAIL_BUGS.md)
#else
    (*pr)->prev = l->pending.tail;
#endif
    (*pr)->next = 0;
    if ((*pr)->prev)
        (*pr)->prev->next = *pr;
    else
        l->done.head = *pr;
    if ((*pr)->next)
        (*pr)->next->prev = *pr;
    else
        l->done.tail = *pr;
    l->done.count++;
    (*pr)->pending = 0;
    *pr = 0;
}

// 0x432d50: adds a copy of a file to the list.
FILEENTRY *AddFile(CFileList *l, int seq, void *data, int len)
{
    FILEENTRY *f;

    f = (FILEENTRY *)malloc(len + sizeof(FILEENTRY));
    if (!f)
        return 0;
    memset(f, 0, len + sizeof(FILEENTRY));
    f->len = len;
    f->data = f + 1;
    f->owner = l;
    f->seq = seq;
    memcpy(f->data, data, len);
    LIST_ADDTAIL(l->files, f)
    return f;
}

// 0x432df0
void FreeFile(FILEENTRY **pf)
{
    CFileList *l;

    if (*pf) {
        l = (*pf)->owner;
        LIST_REMOVE(l->files, *pf)
        free(*pf);
        *pf = 0;
    }
}

// 0x432e50
FILEENTRY *FindFile(CFileList *l, int seq)
{
    FILEENTRY *f;

    for (f = l->files.head; f; f = f->next) {
        if (f->seq == seq)
            return f;
    }
    return 0;
}

#ifdef DFSRC_MODERN
// The next packet in order (cursor + 1) of the queue of the packets that
// came too early. Retail stops when that packet does not come again: the
// player then stays frozen until he joins again (docs/RETAIL_BUGS.md).
// The modern build skips the hole when 6 or more packets wait and the
// hole is more than 32 packets old: it continues from the lowest packet
// in the queue (the "hole skip" of the community patches; HoleSkip of
// [Network] in modern.ini). Late packets of the hole are then old
// (seq <= cursor) and are dropped.
FILEENTRY *NextOrderedFile(CFileList *l, unsigned int *cursor, unsigned int highest)
{
    FILEENTRY *f, *low;

    f = FindFile(l, *cursor + 1);
    if (f || !g_HoleSkip)
        return f;
    if (l->files.count < 6 || highest - *cursor <= 32 || !l->files.head)
        return 0;
    low = l->files.head;
    for (f = low->next; f; f = f->next)
        if ((unsigned int)f->seq < (unsigned int)low->seq)
            low = f;
    *cursor = low->seq - 1;
    return low;
}
#endif

}

// 0x432e70
CFileList::CFileList()
{
    memset(this, 0, sizeof(*this));
    Reset();
}

// 0x432e90: frees the requests and the files.
void CFileList::Free()
{
    FILEREQ *r;
    FILEENTRY *f;

    while ((r = pending.head) != 0)
        ReleaseFileReq(&r, 1);
    while ((r = done.head) != 0)
        ReleaseFileReq(&r, 1);
    while ((f = files.head) != 0)
        FreeFile(&f);
}

// 0x432f30
void CFileList::Reset()
{
    files.head = 0;
    files.tail = 0;
    files.count = 0;
}

// 0x432f50: takes the first message of the queue into buf (size bytes at
// most). Returns 0, -1 (no room) or -2 (the queue is empty).
int NETQUEUE::Get(void *buf, int size, int *got)
{
    int n, rest, ret, i;
    char *next;
    char *s;

    if (!count)
        return -2;
    n = *(int *)data;
    ret = 0;
    next = data + 4;
    s = next;
    next += n;
    if (got)
        *got = n;
    if (n > 0) {
        if (!buf)
            ret = -1;
        else if (size < n)
            ret = -1;
        else
            memcpy(buf, s, n);
    }
    rest = len - n - 4;
    for (i = 0; i < rest; i++)
        data[i] = next[i];
    len += -4 - n;
    count--;
    return ret;
}
