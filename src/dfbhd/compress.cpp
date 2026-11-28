// compress.cpp -- the compression of the network library (the functions of
// CMPRSS??.DLL, loaded at run time), the compressed send, the close of the
// socket and the name and address functions.
// Reconstructed for dfsrc from dfbhd.exe (0x5c05e0..0x5c0a70).

#include <string.h>
#include <io.h>
#include <winsock.h>
#include "netlib.h"

typedef void (*INITCOMPRESSION)(void);
typedef int (*COMPRESSBUFFER)(void *src, int size, void *dst, int max);
typedef int (*EXPANDBUFFER)(void *src, int size, void *dst, int max);

COMPRESSBUFFER g_CompressBuffer;                             // 0xed0430
EXPANDBUFFER g_ExpandBuffer;                                 // 0xed0434
HINSTANCE g_hCompress;                                       // 0xed0438
SOCKET g_Socket;                                             // 0xed043c
char g_CompressData[0x10000];                                // 0xed0440
short g_SendFlags;                                           // 0xee0440
void *g_SocketBuffer;                                        // 0xee0444
struct sockaddr_in g_BroadcastAddr;                          // 0xee0448
int g_Compression;                                           // 0xee0454

// 0x5c05e0: loads the compression DLL (the first CMPRSS??.DLL when dll is
// 0). 0, or 0x67 (no DLL), 0x68 (it does not load), 0x69 (a function is
// missing).
int compress_Init(const char *dll)
{
    char name[260];
    struct _finddata_t fd;
    long h;
    INITCOMPRESSION init;

    g_CompressBuffer = 0;
    g_ExpandBuffer = 0;
    if (!dll) {
        h = _findfirst("CMPRSS??.DLL", &fd);
        _findclose(h);
        if (h == -1)
            return 0x67;
        dll = fd.name;
    }
    strcpy(name, dll);
    g_hCompress = LoadLibrary(name);
    if (!g_hCompress)
        return 0x68;
    init = (INITCOMPRESSION)GetProcAddress(g_hCompress, "init_compression");
    g_CompressBuffer = (COMPRESSBUFFER)GetProcAddress(g_hCompress, "compress_buffer");
    g_ExpandBuffer = (EXPANDBUFFER)GetProcAddress(g_hCompress, "expand_buffer");
    if (init && g_CompressBuffer && g_ExpandBuffer) {
        init();
        g_Compression = 1;
        return 0;
    }
    FreeLibrary(g_hCompress);
    return 0x69;
}

// 0x5c0700
void compress_Shutdown(void)
{
    if (g_Compression) {
        g_Compression = 0;
        g_CompressBuffer = 0;
        g_ExpandBuffer = 0;
        FreeLibrary(g_hCompress);
    }
}

// 0x5c0730: closes the socket and Winsock.
int socket_Shutdown(void)
{
    if (closesocket(g_Socket))
        return WSAGetLastError();
    if (WSACleanup())
        return WSAGetLastError();
    if (g_SocketBuffer) {
        net_Free(g_SocketBuffer);
        g_SocketBuffer = 0;
    }
    compress_Shutdown();
    return 0;
}

// 0x5c0780
int socket_Reopen(void)
{
    if (g_BroadcastAddr.sin_family) {
        if (closesocket(g_Socket))
            return WSAGetLastError();
        if (socket_Open(g_SocketPort, &g_BroadcastAddr) == 1)
            return WSAGetLastError();
    }
    return 0;
}

// 0x5c07c0: the count of bytes that wait on the socket.
u_long socket_Pending(void)
{
    u_long n;

    if (ioctlsocket(g_Socket, FIONREAD, &n) == SOCKET_ERROR)
        return 0;
    return n;
}

// 0x5c07f0: sends data compressed, or as it is when that is not smaller.
int compress_Send(void *data, unsigned int size, int to)
{
    int bits;
    unsigned int bytes;

    if (!g_Compression)
        return 0x6a;
    bits = g_CompressBuffer(data, size, g_CompressData, sizeof(g_CompressData));
    bytes = bits >> 3;
    if (bits & 7)
        bytes++;
    if (bytes + 12 >= size + 4)
        return socket_Send(data, size, to);
    return socket_SendPacket(g_CompressData, bytes, to, 1);
}

// 0x5c0860
int compress_SendFlags(void *data, unsigned int size, int to, short flags)
{
    short old = g_SendFlags;
    int r;

    g_SendFlags = flags;
    r = compress_Send(data, size, to);
    g_SendFlags = old;
    return r;
}

// 0x5c08a0 (near: retail keeps the 0 of the result in edi): the address
// of a name ("1.2.3.4", or a host name when lookup is set). INADDR_NONE
// for "255.255.255.255", 0 when it is not found.
u_long net_Address(const char *name, int lookup)
{
    u_long addr;
    struct hostent *h;

    if (gate_StrEqual(name, "255.255.255.255"))
        return INADDR_NONE;
    addr = inet_addr(name);
    if (addr == INADDR_NONE) {
        if (lookup && (h = gethostbyname(name)) != 0)
            return *(u_long *)h->h_addr_list[0];
        return 0;
    }
    return addr;
}

// 0x5c08f0: the text of an address (the host name when lookup is set).
char *net_AddressName(struct in_addr addr, char *buf, int size, int lookup)
{
    char *name;
    struct hostent *h;

    if (!buf || size < 1)
        return 0;
    if (!lookup) {
        name = inet_ntoa(addr);
    } else {
        h = gethostbyaddr((char *)&addr, 4, AF_INET);
        if (!h)
            goto none;
        name = h->h_name;
    }
    if (!name) {
none:
        *buf = 0;
        return buf;
    }
    net_StrCopy(buf, name, size);
    return buf;
}

// 0x5c0950: a random number from the time stamp counter and the time.
unsigned int net_RandomSeed(void)
{
    unsigned int lo;
    unsigned int hi;
    unsigned int *phi;
    unsigned int *plo;

    phi = &hi;
    plo = &lo;
    __asm {
        push eax
        push edx
        push ecx
        _emit 0x0f
        _emit 0x31
        mov ecx, phi
        mov [ecx], edx
        mov ecx, plo
        mov [ecx], eax
        pop ecx
        pop edx
        pop eax
    }
    return GetTickCount() + lo + hi;
}

// 0x5c0990: sends the join request (0x1020) of the session.
void netsock_SendJoin(int to)
{
    NETJOIN *p = (NETJOIN *)g_NetPacket;

    p->type = 0x1020;
    p->size = sizeof(NETJOIN);
    p->guid = g_SessionGuid;
    strcpy(p->name, g_PlayerName);
    p->id = g_SessionId;
    socket_Send(g_NetPacket, p->size, to);
}

// 0x5c0a20
void netsock_Join(int addr, short port)
{
    g_NetState = 2;
    g_NetJoining = 1;
    g_JoinAddr = addr;
    if (g_NetDirect) {
        g_ServerAddr = addr;
        g_ServerPort = port;
    } else {
        g_ServerAddr = g_LocalAddr;
    }
    connect_Start();
}
