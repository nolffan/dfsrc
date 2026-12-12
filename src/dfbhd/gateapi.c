/* gateapi.c -- the in-game browser interface ("GATEAPI"): the text
   functions (lines, tokens, numbers), the requests to a server (a thread
   sends a coded text over UDP until the reply comes), the reply's "VAR"
   lines, the UDP sockets and the code of the texts. dfbhdlc.exe does not
   have this object. Reconstructed for dfsrc from
   dfbhd.exe (0x5b8cd0..0x5baaf0). Plain /O2: the code has no frame
   pointers, and /G6 changes the instruction order. */

#include <windows.h>
#include <ctype.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gateapi.h"

/* Of the network library (dplay.cpp's DPLAYERROR has the layout of
   GATEERROR). */
GATEERROR *dplay_FindError(GATEERROR *t, long code);    /* 0x5bbbb0 */
void net_StrCopy(char *dst, const char *src, int size); /* 0x5bfb40 */

/* The state (.bss 0xecd97c..0xecdb98). VC6 orders a file's statics by
   their names: these names give the retail order. */
static int g_initialized;               /* 0xecd97c */
static GATEREQ *g_tail;                 /* 0xecd980 */
static GATEREQ *g_head;                 /* 0xecd984 */
static int g_numrequests;               /* 0xecd988 */
static char g_szError[512];             /* 0xecd98c: the last Winsock error */
static int *g_opt;                      /* 0xecdb8c */
static int g_WSAInit;                   /* 0xecdb90 */
static int g_holdrand;                  /* 0xecdb94 */

int g_GateOptions[11];                  /* 0xf664e0 */

/* The options of gate_Open's socket. */
#define GATE_OPTIONS(port) (g_opt = g_GateOptions, \
    *g_opt++ = GATEOPT_PORT, *g_opt++ = (port), \
    *g_opt++ = GATEOPT_SNDBUF, *g_opt++ = 0x10000, \
    *g_opt++ = GATEOPT_RCVBUF, *g_opt++ = 0x10000, \
    *g_opt++ = GATEOPT_BROADCAST, *g_opt++ = 0, \
    *g_opt++ = GATEOPT_SEARCH, *g_opt++ = 1, \
    *g_opt = 0, g_GateOptions)

#define GATE_ERR(e) { e, #e }

/* DFSRC_LC: dfbhdlc.exe has the data of this file (the tables below), but
   none of its code: socket.cpp has its copy of gate_StrEqual. */
#ifndef DFSRC_LC
/* 0x5b8cd0: the loop is while (1) with the test of size as the first
 * break (retail does not rotate it):
 * copies the first line of s (at most size - 1 characters) to
 * line; *next is the start of the next line. The length, or -1. */
int gate_ReadLine(char *s, char **next, char *line, int size)
{
    char *p;
    int n;

    if (!s)
        return -1;
    if (!line)
        return -1;
    if (size < 1)
        return -1;
    p = s;
    if (!*s) {
        if (next)
            *next = s;
        return -1;
    }
    n = 0;
    while (1) {
        if (size <= 1)
            break;
        if (!*p || *p == '\n')
            break;
        if (*p == '\r') {
            if (p[1] == '\n')
                n++;
            break;
        }
        *line++ = *p++;
        n++;
        size--;
    }
    *line = 0;
    if (next)
        *next = s + n + 1;
    return n;
}

/* 0x5b8d60 (near: registers): splits s into words (a word in quotes can have spaces) in
 * buf; argv gets the start of each word. The number of words. */
int gate_Tokenize(char *s, char *buf, char **argv)
{
    char *p;
    int word;
    int quote;
    int n;

    p = buf;
    word = 0;
    if (!s)
        return 0;
    p = buf;
    if (!buf)
        return 0;
    if (!argv)
        return 0;
    {
    quote = 0;
    n = 0;
    while (*s)
    {
        if (!isspace(*s) || quote) {
            if ((word == 0)) {
                ++n;
                *argv++ = p;
                word = 1;
            }
            if (*s == '"')
                quote = !quote;
            else if (*s == '\\')
                *p++ = '\\';
            else
                *p++ = *s;
        } else if (word) {
            *p++ = 0;
            word = 0;
        }
        s++;
    }
    if (word)
        *p = 0;
    return n;
    }
}

/* 0x5b8e40: 1 if a and b are equal (the case is ignored). */
int gate_StrEqual(const char *a, const char *b)
{
    if (a && b) {
        for (; *a && *b; a++, b++) {
            if (toupper(*a) != toupper(*b))
                break;
        }
        if (!*a && !*b)
            return 1;
    }
    return 0;
}

/* 0x5b8ea0: a character constant ('c'). */
int gate_CharConst(char *s, int *value, int *len)
{
    if (*s != '\'')
        return 0;
    if (!s[1])
        return 0;
    if (s[2] != '\'')
        return 0;
    *value = s[1];
    if (len)
        *len = 3;
    return 1;
}

/* 0x5b8ee0: a hexadecimal constant ($1f, 0x1f or 1fh). */
int gate_HexConst(char *s, int *value, int *len)
{
    char buf[256];
    char *p;
    int n;
    int suffix;
    int digits;

    digits = 0;
    suffix = 0;
    n = 0;
    p = buf;
    if (*s == '$') {
        s++;
        n = 1;
    } else if (*s != '0')
        suffix = 1;
    else if (s[1] != 'x' && s[1] != 'X')
        suffix = 1;
    else {
        s += 2;
        n = 2;
    }
    while (isdigit(*s) || (*s >= 'A' && *s <= 'F') || (*s >= 'a' && *s <= 'f')) {
        *p++ = *s++;
        digits = 1;
        n++;
        if (*s == '.')
            return 0;
    }
    if (suffix) {
        if (*s != 'h' && *s != 'H')
            return 0;
        n++;
    } else if (isalpha(*s) && *s != 'h' && *s != 'H')
        return 0;
    *p = 0;
    if (!digits)
        return 0;
    p = buf;
    *value = 0;
    while (*p) {
        if (*p == 'h' || *p == 'H')
            p++;
        else if (isdigit(*p))
            *value = *value * 16 + *p - '0';
        else if (isupper(*p))
            *value = *value * 16 + *p - 'A' + 10;
        else
            *value = *value * 16 + *p - 'a' + 10;
        p++;
    }
    if (len)
        *len = n;
    return 1;
}

/* 0x5b90d0: an octal constant (017 or 17o; 0o is 0). */
int gate_OctConst(char *s, int *value, int *len)
{
    char buf[256];
    char *p;
    int suffix;
    int oflag;
    int digits;
    int n;

    n = 0;
    digits = 0;
    p = buf;
    suffix = 0;
    oflag = 0;
    if (*s != '0')
        suffix = 1;
    else {
        s++;
        n = 1;
    }
    while (*s >= '0' && *s <= '7') {
        *p++ = *s++;
        digits = 1;
        n++;
        if (*s == '.')
            return 0;
    }
    if (suffix) {
        if (*s != 'o' && *s != 'O')
            return 0;
        n++;
    } else {
        if (isdigit(*s))
            return 0;
        if (isalpha(*s)) {
            if (*s != 'o' && *s != 'O')
                return 0;
            n++;
            oflag = 1;
        }
    }
    *p = 0;
    if (!digits) {
        if (suffix || !oflag)
            return 0;
        *value = digits;
        if (len)
            *len = n;
        return 1;
    }
    p = buf;
    *value = 0;
    while (*p) {
        if (*p == 'o' || *p == 'O')
            p++;
        else
            *value = *value * 8 + *p - '0';
        p++;
    }
    if (len)
        *len = n;
    return 1;
}

/* 0x5b9270: a binary constant (%101 or 101b). */
int gate_BinConst(char *s, int *value, int *len)
{
    char buf[256];
    char *p;
    int suffix;
    int digits;
    int n;

    suffix = 0;
    n = 0;
    digits = 0;
    p = buf;
    if (*s != '%')
        suffix = 1;
    else {
        s++;
        n = 1;
    }
    while (*s == '0' || *s == '1') {
        *p++ = *s++;
        n++;
        digits = 1;
        if (*s == '.')
            return 0;
    }
    if (suffix) {
        if (*s != 'b' && *s != 'B')
            return 0;
        n++;
    } else {
        if (isdigit(*s))
            return 0;
        if (isalpha(*s)) {
            if (*s != 'b' && *s != 'B')
                return 0;
            n++;
        }
    }
    *p = 0;
    if (!digits)
        return 0;
    p = buf;
    *value = 0;
    while (*p) {
        if (*p == 'b' || *p == 'B')
            p++;
        else
            *value = *value * 2 + *p - '0';
        p++;
    }
    if (len)
        *len = n;
    return 1;
}

/* 0x5b93b0: a decimal constant (17 or 17d). */
int gate_DecConst(char *s, int *value, int *len)
{
    char buf[256];
    char *p;
    int digits;
    int n;

    n = 0;
    p = buf;
    digits = 0;
    while (isdigit(*s)) {
        digits = 1;
        *p++ = *s++;
        n++;
        if (*s == '.')
            return 0;
    }
    if (isalpha(*s)) {
        if (*s != 'd' && *s != 'D')
            return 0;
        n++;
    }
    *p = 0;
    if (!digits)
        return 0;
    *value = atol(buf);
    if (len)
        *len = n;
    return 1;
}

/* 0x5b94b0: a constant in one of the forms above. */
int gate_Constant(char *s, int *value, int *len)
{
    if (gate_CharConst(s, value, len))
        return 1;
    if (gate_HexConst(s, value, len))
        return 1;
    if (gate_OctConst(s, value, len))
        return 1;
    if (gate_BinConst(s, value, len))
        return 1;
    if (gate_DecConst(s, value, len))
        return 1;
    return 0;
}

/* 0x5b9540: the decimal digits at s; *end is the first other character. */
int gate_ReadNumber(char *s, int *value, char **end)
{
    int digits;
    int v;

    digits = 0;
    v = 0;
    while (isdigit(*s)) {
        v = v * 10 + *s - '0';
        digits = 1;
        s++;
    }
    if (!digits)
        return 0;
    *value = v;
    if (end)
        *end = s;
    return 1;
}

/* 0x5b95b0: an IP address (a.b.c.d); a is the low byte of *addr. */
int gate_ReadAddress(char *s, unsigned long *addr, char **end)
{
    int a;
    int b;
    int c;
    int d;
    char *p;

    p = s;
    if (!gate_ReadNumber(p, &a, &p))
        return 0;
    if (*p != '.')
        return 0;
    p++;
    if (!gate_ReadNumber(p, &b, &p))
        return 0;
    if (*p != '.')
        return 0;
    p++;
    if (!gate_ReadNumber(p, &c, &p))
        return 0;
    if (*p != '.')
        return 0;
    p++;
    if (!gate_ReadNumber(p, &d, &p))
        return 0;
    *addr = (a & 0xff) | (b & 0xff) << 8 | (c & 0xff) << 16 | (d & 0xff) << 24;
    if (end)
        *end = p;
    return 1;
}

/* 0x5b96b0: starts the interface once. */
int gate_Init(void)
{
    if (!g_initialized) {
#ifdef DFSRC_MODERN
        /* retail returns 0 also when WSAStartup fails (RETAIL_BUGS.md) */
        if (gate_Startup() < 0)
            return -1;
#else
        gate_Startup();
#endif
        g_initialized = 1;
    }
    return 0;
}

/* 0x5b96d0: stops the interface. */
void gate_Shutdown(void)
{
    if (g_initialized) {
        gate_Cleanup();
        g_initialized = 0;
    }
}

/* 0x5b96f0: the thread of a request: sends the text (coded) to the
 * server again after each interval until a reply comes, the time-out
 * passes or the request is stopped. */
void gate_Thread(void *arg)
{
    GATEREQ *req;
    int len;
    int port;
    unsigned long from;
    unsigned long start;
    char buf[512];
    unsigned long addr;
    unsigned long sent;
    unsigned long now;
    int n;

    req = (GATEREQ *)arg;
    gate_Lock(req->mutex);
    req->running = 1;
    req->state = 1;
    sent = 0;
    req->replylen = 0;
    gate_Unlock(req->mutex);
    addr = gate_Resolve(req->host);
    start = GetTickCount();
    while (!req->stop) {
        now = GetTickCount();
        if (now - start > req->timeout) {
            req->state = -1;
            break;
        }
        if (!sent || now - sent > req->interval) {
            net_StrCopy(buf, req->text, sizeof(buf));
            n = strlen(buf) + 1;
            gate_Encode(buf, n, "GATEAPI");
            gate_SendTo(req->sock, addr, req->port, buf, n);
            sent = GetTickCount();
        }
        from = 0;
        port = 0;
        len = 0xffff;
        if (gate_RecvFrom(req->sock, &from, &port, req->reply, &len) >= 0) {
            gate_Decode(req->reply, len, "GATEAPI");
            req->reply[len] = 0;
            req->state = 0;
            req->replylen = len + 1;
            break;
        }
        Sleep(10);
    }
    gate_Lock(req->mutex);
    req->running = 0;
    gate_Unlock(req->mutex);
    _endthread();
}

/* 0x5b9870 (near: registers; retail keeps 0 in esi and 1 in ebp): a new request: the text to send to host:port, the interval
 * between the sends and the time-out (ms), the first local port to try
 * (at least 0x1000). */
GATEREQ *gate_Open(char *host, int port, char *text, int interval, int timeout, int localport)
{
    GATESOCK *sock;
    GATEREQ *req;
    HANDLE mutex;
    int size;

    if (!host)
        return 0;
    if (!text)
        return 0;
    if (localport < 0x1000)
        localport = 0x1000;
    if (!g_initialized && gate_Init() < 0)
        return 0;
    mutex = gate_MutexCreate();
    if (!mutex) {
        if (!g_numrequests)
            gate_Shutdown();
        return 0;
    }
    while (!(sock = gate_SockOpen(GATE_OPTIONS(localport)))) {
        /* retail bug: the test is always false (0 or 1 >= 0xffff) */
#ifdef DFSRC_MODERN
        if (++localport >= 0xffff) {
#else
        if (!++localport >= 0xffff) {
#endif
            gate_MutexClose(mutex);
            if (!g_numrequests)
                gate_Shutdown();
            return 0;
        }
    }
    size = sizeof(GATEREQ) + strlen(host) + strlen(text) + 2;
    req = (GATEREQ *)malloc(size);
    if (!req) {
        gate_SockClose(sock);
        gate_MutexClose(mutex);
        if (!g_numrequests)
            gate_Shutdown();
        return 0;
    }
    memset(req, 0, size);
    req->reply = req->buf;
    req->host = req->buf + sizeof(req->buf);
    req->text = req->host + strlen(host) + 1;
    strcpy(req->host, host);
    req->port = port;
    strcpy(req->text, text);
    req->timeout = timeout;
    req->interval = interval;
    req->mutex = mutex;
    req->sock = sock;
    req->running = 0;
    req->stop = 0;
    req->state = 0;
    req->replylen = 0;
    req->next = g_head;
    req->prev = 0;
    if (g_head)
        g_head->prev = req;
    else
        g_tail = req;
    if (req->prev)
        req->prev->next = req;
    else
        g_head = req;
    g_numrequests++;
    return req;
}

/* 0x5b9b60: stops and frees a request. */
void gate_Close(GATEREQ *req)
{
    if (!req)
        return;
    if (gate_IsRunning(req))
        gate_Stop(req);
    gate_SockClose(req->sock);
    req->sock = 0;
    gate_MutexClose(req->mutex);
    req->mutex = 0;
    if (req->next)
        req->next->prev = req->prev;
    else
        g_tail = req->prev;
    if (req->prev)
        req->prev->next = req->next;
    else
        g_head = req->next;
    g_numrequests--;
    free(req);
    if (!g_numrequests)
        gate_Shutdown();
}

/* 0x5b9c00: starts the thread of a request. */
int gate_Start(GATEREQ *req)
{
    int r;

    if (!req)
        return -1;
    if (!req->running) {
        gate_Lock(req->mutex);
        req->running = 0;
        req->stop = 0;
        r = _beginthread(gate_Thread, 0, req);
        gate_Unlock(req->mutex);
        if (r == -1)
            return -1;
        while (!gate_IsRunning(req))
            Sleep(0);
    }
    return 0;
}

/* 0x5b9c80: stops the thread of a request and waits for it. */
int gate_Stop(GATEREQ *req)
{
    if (!req)
        return -1;
    if (req->running) {
        gate_Lock(req->mutex);
        req->stop = 1;
        gate_Unlock(req->mutex);
        while (gate_IsRunning(req))
            Sleep(0);
    }
    return 0;
}

/* 0x5b9ce0: -1 (time-out or no request), 1 (running) or 0. */
int gate_Status(GATEREQ *req)
{
    if (!req)
        return -1;
    if (req->state < 0)
        return -1;
    return req->running != 0;
}

/* 0x5b9d10 */
int gate_IsRunning(GATEREQ *req)
{
    if (!req)
        return 0;
    return req->running;
}

/* 0x5b9d20 */
int gate_HasReply(GATEREQ *req)
{
    if (!req)
        return 0;
    return req->replylen > 0;
}

/* 0x5b9d40: a copy of the reply (free it with gate_FreeReply). */
char *gate_GetReply(GATEREQ *req, int *len)
{
    char *p;

    if (!req) {
        if (len)
            *len = 0;
        return 0;
    }
    if (!gate_HasReply(req)) {
        if (len)
            *len = 0;
        return 0;
    }
    p = (char *)malloc(req->replylen);
    if (!p) {
        if (len)
            *len = 0;
        return 0;
    }
    memcpy(p, req->reply, req->replylen);
    if (len)
        *len = req->replylen;
    return p;
}

/* 0x5b9dd0 */
void gate_FreeReply(char *p)
{
    if (p)
        free(p);
}

/* 0x5b9de0: the value of the line "VAR name value" of a reply: type 0 a
 * text (out is size bytes), 1 a constant, 2 an IP address. */
int gate_GetVar(char *reply, char *name, int type, void *out, int size)
{
    char *next;
    int value;
    int n;
    char *argv[32];
    char line[1024];
    char buf[1024];

    if (!reply || !name || type < 0 || type > 2 || !out || (type == 0 && size < 1))
        return -1;
    next = reply;
    for (n = gate_ReadLine(reply, &next, line, sizeof(line)); n >= 0;
         n = gate_ReadLine(next, &next, line, sizeof(line))) {
        if (!line[0])
            continue;
        if (line[0] == '/' && line[1] == '/')
            continue;
        n = gate_Tokenize(line, buf, argv);
        if (n <= 0)
            continue;
        if (n <= 2)
            continue;
        if (!gate_StrEqual(argv[0], "VAR"))
            continue;
        if (!gate_StrEqual(argv[1], name))
            continue;
        if (type == 0) {
            net_StrCopy((char *)out, argv[2], size);
            return 0;
        }
        if (type == 1) {
            if (gate_Constant(argv[2], &value, 0))
                *(int *)out = value;
            return 0;
        }
        if (type == 2) {
            if (gate_ReadAddress(argv[2], (unsigned long *)&value, 0)) {
                *(int *)out = value;
                return 0;
            }
            *(int *)out = 0;
            return 0;
        }
    }
    return -1;
}
#endif /* DFSRC_LC */

/* The CRC-32 (polynomial 0x04c11db7, MSB first) of the datagrams, as
   socket.cpp has it. */
unsigned long g_GateCrcTable[256] = {   /* 0x65d3f8 */
    0x00000000, 0x04c11db7, 0x09823b6e, 0x0d4326d9,
    0x130476dc, 0x17c56b6b, 0x1a864db2, 0x1e475005,
    0x2608edb8, 0x22c9f00f, 0x2f8ad6d6, 0x2b4bcb61,
    0x350c9b64, 0x31cd86d3, 0x3c8ea00a, 0x384fbdbd,
    0x4c11db70, 0x48d0c6c7, 0x4593e01e, 0x4152fda9,
    0x5f15adac, 0x5bd4b01b, 0x569796c2, 0x52568b75,
    0x6a1936c8, 0x6ed82b7f, 0x639b0da6, 0x675a1011,
    0x791d4014, 0x7ddc5da3, 0x709f7b7a, 0x745e66cd,
    0x9823b6e0, 0x9ce2ab57, 0x91a18d8e, 0x95609039,
    0x8b27c03c, 0x8fe6dd8b, 0x82a5fb52, 0x8664e6e5,
    0xbe2b5b58, 0xbaea46ef, 0xb7a96036, 0xb3687d81,
    0xad2f2d84, 0xa9ee3033, 0xa4ad16ea, 0xa06c0b5d,
    0xd4326d90, 0xd0f37027, 0xddb056fe, 0xd9714b49,
    0xc7361b4c, 0xc3f706fb, 0xceb42022, 0xca753d95,
    0xf23a8028, 0xf6fb9d9f, 0xfbb8bb46, 0xff79a6f1,
    0xe13ef6f4, 0xe5ffeb43, 0xe8bccd9a, 0xec7dd02d,
    0x34867077, 0x30476dc0, 0x3d044b19, 0x39c556ae,
    0x278206ab, 0x23431b1c, 0x2e003dc5, 0x2ac12072,
    0x128e9dcf, 0x164f8078, 0x1b0ca6a1, 0x1fcdbb16,
    0x018aeb13, 0x054bf6a4, 0x0808d07d, 0x0cc9cdca,
    0x7897ab07, 0x7c56b6b0, 0x71159069, 0x75d48dde,
    0x6b93dddb, 0x6f52c06c, 0x6211e6b5, 0x66d0fb02,
    0x5e9f46bf, 0x5a5e5b08, 0x571d7dd1, 0x53dc6066,
    0x4d9b3063, 0x495a2dd4, 0x44190b0d, 0x40d816ba,
    0xaca5c697, 0xa864db20, 0xa527fdf9, 0xa1e6e04e,
    0xbfa1b04b, 0xbb60adfc, 0xb6238b25, 0xb2e29692,
    0x8aad2b2f, 0x8e6c3698, 0x832f1041, 0x87ee0df6,
    0x99a95df3, 0x9d684044, 0x902b669d, 0x94ea7b2a,
    0xe0b41de7, 0xe4750050, 0xe9362689, 0xedf73b3e,
    0xf3b06b3b, 0xf771768c, 0xfa325055, 0xfef34de2,
    0xc6bcf05f, 0xc27dede8, 0xcf3ecb31, 0xcbffd686,
    0xd5b88683, 0xd1799b34, 0xdc3abded, 0xd8fba05a,
    0x690ce0ee, 0x6dcdfd59, 0x608edb80, 0x644fc637,
    0x7a089632, 0x7ec98b85, 0x738aad5c, 0x774bb0eb,
    0x4f040d56, 0x4bc510e1, 0x46863638, 0x42472b8f,
    0x5c007b8a, 0x58c1663d, 0x558240e4, 0x51435d53,
    0x251d3b9e, 0x21dc2629, 0x2c9f00f0, 0x285e1d47,
    0x36194d42, 0x32d850f5, 0x3f9b762c, 0x3b5a6b9b,
    0x0315d626, 0x07d4cb91, 0x0a97ed48, 0x0e56f0ff,
    0x1011a0fa, 0x14d0bd4d, 0x19939b94, 0x1d528623,
    0xf12f560e, 0xf5ee4bb9, 0xf8ad6d60, 0xfc6c70d7,
    0xe22b20d2, 0xe6ea3d65, 0xeba91bbc, 0xef68060b,
    0xd727bbb6, 0xd3e6a601, 0xdea580d8, 0xda649d6f,
    0xc423cd6a, 0xc0e2d0dd, 0xcda1f604, 0xc960ebb3,
    0xbd3e8d7e, 0xb9ff90c9, 0xb4bcb610, 0xb07daba7,
    0xae3afba2, 0xaafbe615, 0xa7b8c0cc, 0xa379dd7b,
    0x9b3660c6, 0x9ff77d71, 0x92b45ba8, 0x9675461f,
    0x8832161a, 0x8cf30bad, 0x81b02d74, 0x857130c3,
    0x5d8a9099, 0x594b8d2e, 0x5408abf7, 0x50c9b640,
    0x4e8ee645, 0x4a4ffbf2, 0x470cdd2b, 0x43cdc09c,
    0x7b827d21, 0x7f436096, 0x7200464f, 0x76c15bf8,
    0x68860bfd, 0x6c47164a, 0x61043093, 0x65c52d24,
    0x119b4be9, 0x155a565e, 0x18197087, 0x1cd86d30,
    0x029f3d35, 0x065e2082, 0x0b1d065b, 0x0fdc1bec,
    0x3793a651, 0x3352bbe6, 0x3e119d3f, 0x3ad08088,
    0x2497d08d, 0x2056cd3a, 0x2d15ebe3, 0x29d4f654,
    0xc5a92679, 0xc1683bce, 0xcc2b1d17, 0xc8ea00a0,
    0xd6ad50a5, 0xd26c4d12, 0xdf2f6bcb, 0xdbee767c,
    0xe3a1cbc1, 0xe760d676, 0xea23f0af, 0xeee2ed18,
    0xf0a5bd1d, 0xf464a0aa, 0xf9278673, 0xfde69bc4,
    0x89b8fd09, 0x8d79e0be, 0x803ac667, 0x84fbdbd0,
    0x9abc8bd5, 0x9e7d9662, 0x933eb0bb, 0x97ffad0c,
    0xafb010b1, 0xab710d06, 0xa6322bdf, 0xa2f33668,
    0xbcb4666d, 0xb8757bda, 0xb5365d03, 0xb1f740b4,
};

/* The names of the Winsock errors. */
GATEERROR g_GateErrors[] = {            /* 0x65d7f8 */
    GATE_ERR(WSAEINTR),
    GATE_ERR(WSAEBADF),
    GATE_ERR(WSAEACCES),
    GATE_ERR(WSAEFAULT),
    GATE_ERR(WSAEINVAL),
    GATE_ERR(WSAEMFILE),
    GATE_ERR(WSAEWOULDBLOCK),
    GATE_ERR(WSAEINPROGRESS),
    GATE_ERR(WSAEALREADY),
    GATE_ERR(WSAENOTSOCK),
    GATE_ERR(WSAEDESTADDRREQ),
    GATE_ERR(WSAEMSGSIZE),
    GATE_ERR(WSAEPROTOTYPE),
    GATE_ERR(WSAENOPROTOOPT),
    GATE_ERR(WSAEPROTONOSUPPORT),
    GATE_ERR(WSAESOCKTNOSUPPORT),
    GATE_ERR(WSAEOPNOTSUPP),
    GATE_ERR(WSAEPFNOSUPPORT),
    GATE_ERR(WSAEAFNOSUPPORT),
    GATE_ERR(WSAEADDRINUSE),
    GATE_ERR(WSAEADDRNOTAVAIL),
    GATE_ERR(WSAENETDOWN),
    GATE_ERR(WSAENETUNREACH),
    GATE_ERR(WSAENETRESET),
    GATE_ERR(WSAECONNABORTED),
    GATE_ERR(WSAECONNRESET),
    GATE_ERR(WSAENOBUFS),
    GATE_ERR(WSAEISCONN),
    GATE_ERR(WSAENOTCONN),
    GATE_ERR(WSAESHUTDOWN),
    GATE_ERR(WSAETOOMANYREFS),
    GATE_ERR(WSAETIMEDOUT),
    GATE_ERR(WSAECONNREFUSED),
    GATE_ERR(WSAELOOP),
    GATE_ERR(WSAENAMETOOLONG),
    GATE_ERR(WSAEHOSTDOWN),
    GATE_ERR(WSAEHOSTUNREACH),
    GATE_ERR(WSAENOTEMPTY),
    GATE_ERR(WSAEPROCLIM),
    GATE_ERR(WSAEUSERS),
    GATE_ERR(WSAEDQUOT),
    GATE_ERR(WSAESTALE),
    GATE_ERR(WSAEREMOTE),
    GATE_ERR(WSAEDISCON),
    GATE_ERR(WSASYSNOTREADY),
    GATE_ERR(WSAVERNOTSUPPORTED),
    GATE_ERR(WSANOTINITIALISED),
    GATE_ERR(WSAHOST_NOT_FOUND),
    GATE_ERR(WSATRY_AGAIN),
    GATE_ERR(WSANO_RECOVERY),
    GATE_ERR(WSANO_DATA),
    GATE_ERR(WSANO_ADDRESS),
    { 0, 0 }
};
char *g_GateUnknown = "???";            /* 0x65d9a0 (not used) */

/* The multiplier of the generator of gate_Encode. */
int g_GateMul = 0x4b05731;              /* 0x65dcac */

#ifndef DFSRC_LC
/* 0x5b9fa0: puts the name of the last Winsock error in g_szError. */
void gate_SockError(void)
{
    GATEERROR *e;
    int err;

    err = WSAGetLastError();
    e = dplay_FindError(g_GateErrors, err);
    if (!e)
        sprintf(g_szError, "<%ld>", err);
    else
        strcpy(g_szError, e->name);
}


/* 0x5ba000 (near: registers; retail counts down in ebp, keeps data in a
 * stack slot of its own (push ecx) and c in ecx; ours spills c. The copy
 * with the offset data - src is retail's. Wave 6: retail uses all seven
 * registers in the first loop (thus data is in memory): c stays in cl,
 * its copy in ebx gets `and $0xff`, and the `& 0xff` of the index is a
 * second `and`. Ours always writes c to a parameter slot and reads 4
 * bytes back, for each type of c (char, unsigned char, unsigned long with
 * a byte store) and with `n = len` before the tests. With no c (`^
 * (data[src - start] = *src)`) the byte stays in cl but there is only
 * one `and`): the datagram of len bytes of src in dst (*size bytes): a
 * header of 4 bytes (the CRC; from 32 bytes it is hidden in the low bits
 * of the first 32 bytes, and the header has those bits). *size gets the
 * size of the datagram. */
int gate_Pack(unsigned char *src, int len, unsigned char *dst, int *size)
{
    unsigned char *data;
    unsigned char *start = src;
    unsigned char *p;
    unsigned long crc;
    unsigned long bits;
    unsigned char c;
    int n;
    int i;

    if (!len)
        return -1;
    if (len > *size - 4)
        return -1;
    data = dst + 4;
    crc = 0xffffffff;
    n = len;
    do {
        c = *src;
        data[src - start] = c;
        crc = (crc << 8) ^ g_GateCrcTable[((crc >> 24) ^ c) & 0xff];
        src++;
    } while (--n);
    if (len < 32) {
        bits = crc;
    } else {
        bits = 0;
        p = data;
        for (i = 0; i < 32; i++) {
            c = *p;
            bits |= (c & 1) << i;
            *p = ((c ^ (unsigned char)crc) & 1) ^ c;
            crc >>= 1;
            p++;
        }
    }
    *(unsigned long *)dst = bits;
    *size = len + 4;
    return 0;
}

/* 0x5ba0c0 (near: ours is 41 bytes longer, as socket_Receive): checks a datagram (n bytes; a header of 4 bytes, or of p[9]
 * bytes if the first 4 are 0) and copies its data to dst (*size bytes).
 * *size gets the size of the data. */
int gate_Unpack(unsigned char *p, int n, unsigned char *dst, int *size)
{
    int hdr;
    int len;
    unsigned char *q;
    unsigned char *d;
    unsigned long crc;
    unsigned long bits;
    unsigned char c;
    int i;

    crc = *(unsigned long *)p;
    hdr = crc ? 4 : p[9];
    len = n - hdr;
    if (len > *size)
        return -1;
    if (len >= 32) {
        if (hdr != 4)
            crc = ((unsigned long *)p)[1];
        bits = 0;
        q = p + hdr;
        for (i = 0; i < 32; i++) {
            c = *q;
            bits |= (c & 1) << i;
            *q = ((c ^ (unsigned char)crc) & 1) ^ c;
            crc >>= 1;
            q++;
        }
        if (hdr == 4)
            ((unsigned long *)p)[0] = bits;
        else
            ((unsigned long *)p)[1] = bits;
    }
    q = p + hdr;
    d = dst;
    crc = 0xffffffff;
    do {
        c = *q;
        *d = c;
        crc = (crc << 8) ^ g_GateCrcTable[((crc >> 24) ^ c) & 0xff];
        d++;
        q++;
    } while (--len > 0);
    if (crc != (hdr == 4 ? ((unsigned long *)p)[0] : ((unsigned long *)p)[1]) || n <= hdr) {
        if (hdr > 4) {
            /* an old header of 4 bytes whose CRC was hidden in the bytes
               4..35: hide it again, take the low bits of the bytes 4..35 */
            crc = ((unsigned long *)p)[1];
            bits = 0;
            q = p + hdr;
            for (i = 0; i < 32; i++) {
                c = *q;
                bits |= (c & 1) << i;
                *q = ((c ^ (unsigned char)crc) & 1) ^ c;
                crc >>= 1;
                q++;
            }
            ((unsigned long *)p)[1] = bits;
            bits = 0;
            q = p + 4;
            for (i = 0; i < 32; i++) {
                c = *q;
                *q = c & 0xfe;
                bits |= (c & 1) << i;
                q++;
            }
            *(unsigned long *)p = bits;
            q = p + 4;
            d = dst;
            len = n - 4;
            crc = 0xffffffff;
            do {
                c = *q;
                *d = c;
                crc = (crc << 8) ^ g_GateCrcTable[((crc >> 24) ^ c) & 0xff];
                d++;
                q++;
            } while (--len > 0);
            hdr = 4;
        }
        if (crc != *(unsigned long *)p)
            return -1;
        if (n <= hdr)
            return -1;
    }
    *size = n - hdr;
    return 0;
}

/* 0x5ba290: starts Winsock 1.1. The local has 0x194 bytes in retail
 * (WSADATA has 0x190 bytes; the last 4 bytes are not used). */
int gate_Startup(void)
{
    struct {
        WSADATA wsa;
        int unused;
    } data;

    if (!g_WSAInit) {
        if (WSAStartup(0x101, &data.wsa))
            return -1;
        g_WSAInit = 1;
    }
    return 0;
}

/* 0x5ba2d0 */
void gate_Cleanup(void)
{
    if (g_WSAInit) {
        WSACleanup();
        g_WSAInit = 0;
    }
}

/* 0x5ba2f0: a new UDP socket (not blocking). opts is a list of pairs
 * (option, value) that ends with 0: GATEOPT_PORT, GATEOPT_SNDBUF,
 * GATEOPT_RCVBUF, GATEOPT_BROADCAST, GATEOPT_SEARCH (from the port & 0xfff,
 * try each 0x1000th port), GATEOPT_USER. The loop reads the values with a
 * pointer that is one int after the option, as retail. */
GATESOCK *gate_SockOpen(int *opts)
{
    GATESOCK *sock;
    SOCKET s;
    int sndbuf;
    int rcvbuf;
    int broadcast;
    int search;
    int user;
    struct sockaddr_in sa;
    unsigned long arg;
    int port;
    int size;
    int opt;
    int *val;

    if (!g_WSAInit)
        return 0;
    port = 0x400;
    sndbuf = 0x10000;
    rcvbuf = 0x10000;
    broadcast = 1;
    search = 0;
    user = 0;
    if (opts && (opt = *opts) != 0) {
        val = opts + 1;
        do {
            switch (opt) {
            case GATEOPT_PORT:
                port = *val;
                break;
            case GATEOPT_SNDBUF:
                sndbuf = *val;
                break;
            case GATEOPT_RCVBUF:
                rcvbuf = *val;
                break;
            case GATEOPT_BROADCAST:
                broadcast = *val;
                break;
            case GATEOPT_SEARCH:
                search = *val;
                break;
            case GATEOPT_USER:
                user = *val;
                break;
            default:
                return 0;
            }
            opt = val[1];
            val += 2;
        } while (opt);
    }
    s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == INVALID_SOCKET) {
        gate_SockError();
        return 0;
    }
    arg = 1;
    if (ioctlsocket(s, FIONBIO, &arg) == SOCKET_ERROR) {
        gate_SockError();
        closesocket(s);
        return 0;
    }
    if (setsockopt(s, SOL_SOCKET, SO_SNDBUF, (char *)&sndbuf, 4) == SOCKET_ERROR) {
        gate_SockError();
        closesocket(s);
        return 0;
    }
    if (setsockopt(s, SOL_SOCKET, SO_RCVBUF, (char *)&rcvbuf, 4) == SOCKET_ERROR) {
        gate_SockError();
        closesocket(s);
        return 0;
    }
    if (setsockopt(s, SOL_SOCKET, SO_BROADCAST, (char *)&broadcast, 4) == SOCKET_ERROR) {
        gate_SockError();
        closesocket(s);
        return 0;
    }
    if (search) {
        port &= 0xfff;
        sa.sin_family = AF_INET;
        sa.sin_port = htons((u_short)port);
        sa.sin_addr.s_addr = 0;
        while (bind(s, (struct sockaddr *)&sa, sizeof(sa)) == SOCKET_ERROR) {
            port += 0x1000;
            if ((unsigned int)port > 0xffff) {
                gate_SockError();
                closesocket(s);
                return 0;
            }
            sa.sin_family = AF_INET;
            sa.sin_port = htons((u_short)port);
            sa.sin_addr.s_addr = 0;
        }
    } else {
        sa.sin_family = AF_INET;
        sa.sin_port = htons((u_short)port);
        sa.sin_addr.s_addr = 0;
        if (bind(s, (struct sockaddr *)&sa, sizeof(sa)) == SOCKET_ERROR) {
            gate_SockError();
            closesocket(s);
            return 0;
        }
    }
    size = sizeof(GATESOCK) + sndbuf + rcvbuf;
    sock = (GATESOCK *)malloc(size);
    if (!sock) {
        closesocket(s);
        return 0;
    }
    memset(sock, 0, size);
    sock->sendbuf = (char *)(sock + 1);
    sock->recvbuf = sock->sendbuf + sndbuf;
    sock->s = s;
    sock->port = port;
    sock->sendsize = sndbuf;
    sock->recvsize = rcvbuf;
    sock->user = user;
    return sock;
}

/* 0x5ba5a0 */
void gate_SockClose(GATESOCK *sock)
{
    if (sock) {
        closesocket(sock->s);
        free(sock);
    }
}

/* 0x5ba5c0: sends len bytes of buf to addr:port. */
int gate_SendTo(GATESOCK *sock, unsigned long addr, int port, char *buf, int len)
{
    struct sockaddr_in sa;
    int n;

    if (!g_WSAInit)
        return -1;
    if (!sock)
        return -1;
    n = sock->sendsize;
    if (gate_Pack((unsigned char *)buf, len, (unsigned char *)sock->sendbuf, &n) < 0)
        return -1;
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = addr;
    sa.sin_port = htons((u_short)port);
    if (sendto(sock->s, sock->sendbuf, n, 0, (struct sockaddr *)&sa, sizeof(sa)) == SOCKET_ERROR) {
        gate_SockError();
        return -1;
    }
    return 0;
}

/* 0x5ba670: receives a datagram in buf (*len bytes): 0, -2 if none
 * waits, -1 on an error. */
int gate_RecvFrom(GATESOCK *sock, unsigned long *addr, int *port, char *buf, int *len)
{
    struct sockaddr_in sa;
    int salen;
    int n;

    if (!sock)
        return -1;
    salen = sizeof(sa);
    n = recvfrom(sock->s, sock->recvbuf, sock->recvsize, 0, (struct sockaddr *)&sa, &salen);
    if (n == SOCKET_ERROR) {
        if (WSAGetLastError() == WSAEWOULDBLOCK)
            return -2;
        gate_SockError();
        return -1;
    }
    if (gate_Unpack((unsigned char *)sock->recvbuf, n, (unsigned char *)buf, len) < 0)
        return -1;
    *addr = sa.sin_addr.s_addr;
    *port = ntohs(sa.sin_port);
    return 0;
}

/* 0x5ba720: the address of a host (a.b.c.d or a name). */
unsigned long gate_Resolve(char *host)
{
    unsigned long addr;
    struct hostent *h;

    if ((addr = inet_addr(host)) == INADDR_NONE) {
        h = gethostbyname(host);
        if (h)
            addr = *(unsigned long *)h->h_addr_list[0];
    }
    return addr;
}

/* 0x5ba750: codes len bytes of buf with the key. */
void gate_Encode(char *buf, int len, char *key)
{
    unsigned char a;
    unsigned char b;
    int odd;

    if (!buf || len < 1)
        return;
    g_holdrand = gate_KeyHash(key);
    g_holdrand = (g_GateMul * g_holdrand + 1) & 0xffff;
    a = (unsigned char)g_holdrand;
    g_holdrand = (g_GateMul * g_holdrand + 1) & 0xffff;
    b = (unsigned char)g_holdrand;
    g_holdrand = (g_GateMul * g_holdrand + 1) & 0xffff;
    odd = g_holdrand & 1;
    gate_AddKey(buf, len, key);
    if (odd)
        gate_Reverse(buf, len);
    gate_AddRamp(buf, len, a, b);
    gate_AddRandom(buf, len);
}

/* 0x5ba7f0: the reverse of gate_Encode. */
void gate_Decode(char *buf, int len, char *key)
{
    unsigned char a;
    unsigned char b;
    int odd;

    if (!buf || len < 1)
        return;
    g_holdrand = gate_KeyHash(key);
    g_holdrand = (g_GateMul * g_holdrand + 1) & 0xffff;
    a = (unsigned char)g_holdrand;
    g_holdrand = (g_GateMul * g_holdrand + 1) & 0xffff;
    b = (unsigned char)g_holdrand;
    g_holdrand = (g_GateMul * g_holdrand + 1) & 0xffff;
    odd = g_holdrand & 1;
    gate_SubRandom(buf, len);
    gate_SubRamp(buf, len, a, b);
    if (odd)
        gate_Reverse(buf, len);
    gate_SubKey(buf, len, key);
}

/* 0x5ba890 */
void gate_Reverse(char *buf, int len)
{
    char *end;
    char c;
    int n;

    if (!buf || len < 1)
        return;
    end = buf + len - 1;
    for (n = len >> 1; n > 0; n--) {
        c = *buf;
        *buf = *end;
        *end = c;
        buf++;
        end--;
    }
}

/* 0x5ba8c0 */
void gate_AddRamp(char *buf, int len, unsigned char a, unsigned char b)
{
    int i;

    if (!buf || len < 1)
        return;
    for (i = 0; i < len; i++) {
        buf[i] += (unsigned char)i + a;
        a += b;
    }
}

/* 0x5ba900 */
void gate_SubRamp(char *buf, int len, unsigned char a, unsigned char b)
{
    int i;

    if (!buf || len < 1)
        return;
    for (i = 0; i < len; i++) {
        buf[i] -= (unsigned char)i + a;
        a += b;
    }
}

/* 0x5ba940 */
void gate_AddKey(char *buf, int len, char *key)
{
    int n;
    int i;

    if (!buf || len < 1)
        return;
    n = strlen(key);
    if (n <= 0)
        return;
    for (i = 0; i < len; i++)
        buf[i] += key[i % n];
}

/* 0x5ba990 */
void gate_SubKey(char *buf, int len, char *key)
{
    int n;
    int i;

    if (!buf || len < 1)
        return;
    n = strlen(key);
    if (n <= 0)
        return;
    for (i = 0; i < len; i++)
        buf[i] -= key[i % n];
}

/* 0x5ba9e0 */
void gate_AddRandom(char *buf, int len)
{
    int i;

    if (!buf || len < 1)
        return;
    for (i = 0; i < len; i++) {
        g_holdrand = (g_GateMul * g_holdrand + 1) & 0xffff;
        *buf++ += (char)g_holdrand;
    }
}

/* 0x5baa20 */
void gate_SubRandom(char *buf, int len)
{
    int i;

    if (!buf || len < 1)
        return;
    for (i = 0; i < len; i++) {
        g_holdrand = (g_GateMul * g_holdrand + 1) & 0xffff;
        *buf++ -= (char)g_holdrand;
    }
}

/* 0x5baa60: the hash of a key. */
int gate_KeyHash(char *key)
{
    int h;
    int n;
    int i;

    if (!key)
        return 0xcb4;
    n = strlen(key);
    h = 0;
    for (i = 0; i < n; i++)
        h += key[i] * key[i] + i;
    return h + n + 50;
}

/* 0x5baaa0 */
HANDLE gate_MutexCreate(void)
{
    return CreateMutex(0, 0, 0);
}

/* 0x5baab0 */
void gate_MutexClose(HANDLE h)
{
    if (h)
        CloseHandle(h);
}

/* 0x5baac0 */
void gate_Lock(HANDLE h)
{
    if (h)
        WaitForSingleObject(h, INFINITE);
}

/* 0x5baae0 */
void gate_Unlock(HANDLE h)
{
    if (h)
        ReleaseMutex(h);
}
#endif /* DFSRC_LC */
