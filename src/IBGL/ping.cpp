/* IBGL.dll: the ICMP ping of the game servers (0x1000c250-0x1000cb10).
 * A raw socket sends ICMP echo requests; a thread sends them and reads
 * the replies. The ping needs the rights to open a raw socket. */

#include <winsock2.h>
#include <windows.h>
#include <process.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "ibgl.h"

/* an ICMP echo message */
typedef struct ICMPECHO {
    unsigned char type;         /* 0x00: 8 request, 0 reply */
    unsigned char code;         /* 0x01 */
    unsigned short checksum;    /* 0x02 */
    unsigned short id;          /* 0x04: the process id */
    unsigned short seq;         /* 0x06 */
    unsigned long time;         /* 0x08: GetTickCount when sent */
} ICMPECHO;

/* 0x1000c250: opens a non-blocking raw ICMP socket */
int ping_OpenSocket(SOCKET *out)
{
    SOCKET s;
    u_long nb;

    s = WSASocket(AF_INET, SOCK_RAW, IPPROTO_ICMP, NULL, 0, 0);
    if (s == INVALID_SOCKET)
        return -1;
    nb = 1;
    if (ioctlsocket(s, FIONBIO, &nb) == SOCKET_ERROR) {
        closesocket(s);
        return -1;
    }
    if (out != NULL)
        *out = s;
    return 0;
}

/* 0x1000c2b0: the internet checksum */
unsigned short ping_Checksum(unsigned short *buf, int len)
{
    int nleft = len;
    unsigned long sum = 0;
    unsigned short *w = buf;

    while (nleft > 1) {
        sum += *w++;
        nleft -= 2;
    }
    if (nleft)
        sum += *(unsigned char *)w;
    sum = (sum >> 16) + (sum & 0xffff);
    sum += sum >> 16;
    return (unsigned short)~sum;
}

/* 0x1000c300: makes an echo request of size bytes */
void ping_MakeEcho(char *buf, int size, unsigned short seq)
{
    ICMPECHO *h = (ICMPECHO *)buf;

    h->type = 8;
    h->code = 0;
    h->checksum = 0;
    h->id = (unsigned short)GetCurrentProcessId();
    h->seq = seq;
    memset(buf + sizeof(ICMPECHO), 'A', size - sizeof(ICMPECHO));
    h->time = GetTickCount();
    h->checksum = ping_Checksum((unsigned short *)buf, size);
}

/* 0x1000c360: reads one IP packet; an echo reply sets the time of each
 * entry with the address from */
void IBGlPing::Reply(const char *buf, int len, unsigned long from)
{
    int hlen;
    ICMPECHO *h;
    IBGlPingEntry *e;

    hlen = (*(unsigned int *)buf & 0xf) * 4;
    if (len < (unsigned short)(hlen + 8))
        return;
    h = (ICMPECHO *)(buf + hlen);
    if (h->type != 0)
        return;
    if (h->id != (unsigned short)GetCurrentProcessId())
        return;
    for (e = head; e != NULL; e = e->next) {
        if (e->addr == from) {
            e->ms = GetTickCount() - h->time;
            e->status = 0;
        }
    }
}

/* 0x1000c3d0 */
IBGlPing *IBGlPing_Create(int resendTime, int numResendsMax,
                          int numMsBetweenSends, int sleepQuantum)
{
    IBGlPing *p;

    p = (IBGlPing *)malloc(sizeof(IBGlPing));
    if (p == NULL)
        return NULL;
    p->resendTime = resendTime;
    p->numResendsMax = numResendsMax;
    p->msBetweenSends = numMsBetweenSends;
    p->sleepQuantum = sleepQuantum;
    p->sendTime = GetTickCount() - p->msBetweenSends;
    p->created = GetTickCount();
    p->ok = ping_OpenSocket((SOCKET *)&p->sock) >= 0;
    p->busy = 0;
    p->waiting = 0;
    p->countTime = GetTickCount();
    p->running = 0;
    p->stop = 0;
    p->head = NULL;
    p->tail = NULL;
    p->count = 0;
    return p;
}

/* 0x1000c450 */
void IBGlPing::Count()
{
    IBGlPingEntry *e;
    int b, w;

    b = 0;
    w = 0;
    for (e = head; e != NULL; e = e->next) {
        if (e->status > 0)
            b++;
        if (e->status == 3)
            w++;
    }
    busy = b;
    waiting = w;
}

/* 0x1000c480: the percent of the entries with a reply */
int IBGlPing::PercentDone()
{
    IBGlPingEntry *e;
    int n, done;

    n = 0;
    done = 0;
    for (e = head; e != NULL; e = e->next) {
        n++;
        if (e->status < 0)
            ;
        else if (e->status > 0)
            ;
        else
            done++;
    }
    if (n > 0)
        return done * 100 / n;
    return 100;
}

/* 0x1000c4c0: the next step for one entry */
void IBGlPingEntry::Step(char *buf, int size)
{
    IBGlPing *p = ping;
    struct sockaddr_in to;
    struct hostent *h;
    unsigned long a;
    int n;

    if (status == 1) {
        addr = 0;
        a = inet_addr(name);
        if (a == INADDR_NONE) {
            h = gethostbyname(name);
            if (h == NULL) {
                status = -1;
                return;
            }
            a = *(unsigned long *)h->h_addr_list[0];
        }
        addr = a;
        status = 2;
    } else if (status == 2) {
        if (!p->ok) {
            status = -2;
            return;
        }
        if (GetTickCount() - p->sendTime <= (unsigned long)p->msBetweenSends)
            return;
        ping_MakeEcho(buf, size, (unsigned short)seq);
        seq++;
        to.sin_family = AF_INET;
        to.sin_addr.s_addr = addr;
        to.sin_port = 0;
        p->sendTime = GetTickCount();
        n = sendto(p->sock, buf, size, 0, (struct sockaddr *)&to, sizeof(to));
        if (n == SOCKET_ERROR) {
            n = WSAGetLastError();
            if (n == WSAEWOULDBLOCK || n == WSAEHOSTUNREACH)
                return;
            status = -3;
            return;
        }
        if (n == size) {
            sends++;
            status = 3;
            sendTime = GetTickCount();
        }
    } else if (status == 3) {
        if (GetTickCount() - sendTime > (unsigned long)p->resendTime)
            status = sends > p->numResendsMax ? -4 : 2;
    }
}

/* 0x1000c630 */
IBGlPingEntry *ping_Find(IBGlPing *p, const char *name)
{
    IBGlPingEntry *e;

    if (p == NULL)
        return NULL;
    if (name == NULL)
        return NULL;
    for (e = p->head; e != NULL; e = e->next)
        if (_stricmp(e->name, name) == 0)
            return e;
    return NULL;
}

/* 0x1000c680: the thread: sends, reads the replies, sleeps */
void ping_Thread(void *arg)
{
    IBGlPing *p = (IBGlPing *)arg;
    char buf[0x400];
    char packet[0x20];
    struct sockaddr_in from;
    int fromlen;
    IBGlPingEntry *e;
    int n;

    p->running = 1;
    while (!p->stop) {
        for (e = p->head; e != NULL; e = e->next) {
            e->Step(packet, sizeof(packet));
            if (p->stop)
                goto done;
        }
        if (p->stop)
            break;
        p->Count();
        if (p->waiting && p->ok) {
            fromlen = sizeof(from);
            while ((n = recvfrom(p->sock, buf, sizeof(buf), 0,
                                 (struct sockaddr *)&from, &fromlen)) != SOCKET_ERROR) {
                p->Reply(buf, n, from.sin_addr.s_addr);
                fromlen = sizeof(from);
            }
            WSAGetLastError();
        }
        if (p->busy == 0)
            break;
        if (p->sleepQuantum >= 0)
            Sleep(p->sleepQuantum);
    }
done:
    p->running = 0;
    _endthread();
}

/* starts the thread */
__forceinline int IBGlPing::Start()
{
    stop = 0;
    if (!running && _beginthread(ping_Thread, 0, this) == -1)
        return -1;
    return 0;
}

/* stops the thread (and waits up to 0.6 s) */
__forceinline int IBGlPing::Stop()
{
    int i;

    if (!running) {
        /* retail has a "nop" here, in each copy of this function
         * (IBGlPing::Thread, IBGlPing::RemoveAll): __asm nop gives it,
         * and also stops the inlining of Thread into IBGlPing_Destroy
         * (as in retail). The original form is not known; possibly a
         * macro (xnet_Idle in the xn library is also "nop; ret"). */
        __asm nop
        return 0;
    }
    stop = 1;
    i = 0;
    Sleep(6);
    for (; running && i < 100; i++)
        Sleep(6);
    stop = 0;
    return 0;
}

/* 0x1000c7c0 */
#pragma auto_inline(off)
int IBGlPing::Thread(int start)
{
    if (start)
        return Start();
    return Stop();
}
#pragma auto_inline(on)

/* 0x1000c840: starts the thread again when there is work */
void IBGlPing::Update()
{
    unsigned long now = GetTickCount();

    if (now - countTime < 100)
        return;
    countTime = now;
    Count();
    if (busy && !running && !stop)
        Start();
}

/* 0x1000c890 */
IBGlPingEntry *ping_AddName(IBGlPing *p, const char *name)
{
    IBGlPingEntry *e;

    if (p == NULL)
        return NULL;
    if (name == NULL)
        return NULL;
    e = ping_Find(p, name);
    if (e != NULL)
        return e;
    p->Thread(0);
    e = (IBGlPingEntry *)malloc(sizeof(IBGlPingEntry) + strlen(name) + 1);
    if (e == NULL)
        return NULL;
    e->name = (char *)(e + 1);
    strcpy(e->name, name);
    e->status = 1;
    e->addr = 0;
    e->seq = 0;
    e->sends = 0;
    e->sendTime = 0;
    e->ms = 0;
    e->ping = p;
    e->prev = p->tail;
    e->next = NULL;
    if (e->prev != NULL)
        e->prev->next = e;
    else
        p->head = e;
    if (e->next != NULL)
        e->next->prev = e;
    else
        p->tail = e;
    p->count++;
    p->Count();
    return e;
}

/* 0x1000c960 */
IBGlPingEntry *IBGlPing_Add(IBGlPing *ping, unsigned long addr)
{
    char name[0x200];
    IBGlPingEntry *e;

    if (ping == NULL)
        return NULL;
    if (addr == 0)
        return NULL;
    sprintf(name, "%ld.%ld.%ld.%ld", addr & 0xff, (addr >> 8) & 0xff,
            (addr >> 16) & 0xff, addr >> 24);
    e = ping_AddName(ping, name);
    if (e == NULL)
        return NULL;
    e->addr = addr;
    e->status = 2;
    return e;
}

__forceinline void IBGlPingEntry::Remove()
{
    IBGlPing *p = ping;

    p->Stop();
    if (prev != NULL)
        prev->next = next;
    else
        p->head = next;
    if (next != NULL)
        next->prev = prev;
    else
        p->tail = prev;
    p->count--;
    free(this);
}

/* 0x1000c9f0
 * NEAR (211 vs 211 bytes): retail keeps this in edi (spilled) and the
 * entry in ebx; ours the other way. A for loop, a local in the loop body
 * and `e = head` before the loop do not change it. */
void IBGlPing::RemoveAll()
{
    IBGlPingEntry *e;

    Stop();
    while ((e = head) != NULL)
        e->Remove();
}

/* 0x1000cad0 */
void IBGlPing_Destroy(IBGlPing **ping)
{
    if (*ping == NULL)
        return;
    (*ping)->Thread(0);
    (*ping)->RemoveAll();
    if ((*ping)->ok)
        closesocket((*ping)->sock);
    free(*ping);
    *ping = NULL;
}
