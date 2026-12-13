// socket.cpp -- the UDP socket of the network library: Winsock, the
// options of the socket, the send and the receive of datagrams with a
// CRC-32 (hidden in the low bits of the first 32 bytes), the banned
// address ranges; then the compression (the functions of CMPRSS??.DLL,
// loaded at run time), the compressed send, the close of the socket and
// the name and address functions.
// Reconstructed for dfsrc from dfbhd.exe (0x5bfb40..0x5c0990).
//
// One object, not two (socket.cpp and compress.cpp): the .bss of the two
// parts is interleaved (0xece428..0xee0454), and socket_SendPort loads
// g_SendPort with a 32-bit mov only when the file defines it (VC6 knows
// the alignment of its own globals).

#include <string.h>
#include <io.h>
#include <winsock.h>
#include "netlib.h"

typedef void (*INITCOMPRESSION)(void);

// A range of banned addresses (host order).
struct ADDRRANGE {
    u_long start;
    u_long count;
};

ADDRRANGE g_BanRanges[1024];                                 // 0xece428
int g_SocketMode;                                            // 0xed0428
short g_PortStep;                                            // 0xed042c
COMPRESSBUFFER g_CompressBuffer;                             // 0xed0430
EXPANDBUFFER g_ExpandBuffer;                                 // 0xed0434
HINSTANCE g_hCompress;                                       // 0xed0438
SOCKET g_Socket;                                             // 0xed043c
char g_CompressData[0x10000];                                // 0xed0440
short g_SendPort;                                            // 0xee0440
void *g_SocketBuffer;                                        // 0xee0444
unsigned short g_Port;                                       // 0xee0448
int g_SocketBufSize;                                         // 0xee044c
int g_NumBanRanges;                                          // 0xee0450
int g_Compression;                                           // 0xee0454

// The CRC-32 (polynomial 0x04c11db7, MSB first) of the datagrams.
unsigned long g_CrcTable[256] = {                            // 0x65e748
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

// 0x5bfb40: copies at most size - 1 characters and a 0. The form of
// StrCopy (mutex.cpp): a NULL src has its own store and return (one test
// of src around the loop gives other registers and a late push of esi).
void net_StrCopy(char *dst, const char *src, int size)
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

#ifdef DFSRC_LC
#include <ctype.h>

// dfbhdlc.exe 0x5b9c80: dfbhdlc.exe has no gateapi.c, and this file has the
// copy of gate_StrEqual that the network library calls (the same code).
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
#endif

// 0x5bfb80
int socket_GetSendBuf(void)
{
    int len;
    int size;

    len = 4;
    if (getsockopt(g_Socket, SOL_SOCKET, SO_SNDBUF, (char *)&size, &len) == SOCKET_ERROR)
        return 0;
    return size;
}

// 0x5bfbc0: sets the size of the send buffer and allows broadcasts.
int socket_SetSendBuf(int size)
{
    int on;

    on = 1;
    if (setsockopt(g_Socket, SOL_SOCKET, SO_SNDBUF, (char *)&size, 4) == SOCKET_ERROR)
        return WSAGetLastError();
    if (setsockopt(g_Socket, SOL_SOCKET, SO_BROADCAST, (char *)&on, 4) == SOCKET_ERROR)
        return WSAGetLastError();
    return 0;
}

// 0x5bfc20
int socket_GetRecvBuf(void)
{
    int len;
    int size;

    len = 4;
    if (getsockopt(g_Socket, SOL_SOCKET, SO_RCVBUF, (char *)&size, &len) == SOCKET_ERROR)
        return 0;
    return size;
}

// 0x5bfc60
int socket_SetRecvBuf(int size)
{
    if (setsockopt(g_Socket, SOL_SOCKET, SO_RCVBUF, (char *)&size, 4) == SOCKET_ERROR)
        return WSAGetLastError();
    return 0;
}

// 0x5bfc90: the buffers of the socket.
int socket_CommonInit(void)
{
    int r;
    int send;
    int recv;

    recv = 0;
    if ((r = socket_SetSendBuf(0x10000)) != 0)
        return r;
    send = socket_GetSendBuf();
    if (g_Port) {
        if ((r = socket_SetRecvBuf(0x10000)) != 0)
            return r;
        recv = socket_GetRecvBuf();
    }
    g_SocketBufSize = (send > recv ? send : recv) + 12;
    g_SocketBuffer = net_Alloc(g_SocketBufSize, 0, "local_buffer (socket_CommonInit)");
    if (!g_SocketBuffer)
        return WSAEFAULT;
    g_NumBanRanges = 0;
    return 0;
}

// 0x5bfd10: opens the socket and binds it to *port. With mode 1 and port
// 0, it tries 32 random ports; else the next ports (g_PortStep apart)
// while the port is in use. 1 on an error.
int socket_Open(int mode, unsigned short *port)
{
    u_long on;
    struct sockaddr_in sa;
    int random;
    int tries;
    unsigned short p;

    random = 0;
    g_Socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (g_Socket == INVALID_SOCKET)
        return 1;
    on = 1;
    if (ioctlsocket(g_Socket, FIONBIO, &on) == SOCKET_ERROR)
        return 1;
    sa.sin_addr.s_addr = 0;
    sa.sin_family = AF_INET;
    if (mode == 1) {
        tries = 0;
        if (*port == 0)
            random = 1;
        do {
            if (random)
                *port = (unsigned short)(((GetTickCount() * GetTickCount() + GetTickCount()) & 0x7fff) + 0x8000);
            sa.sin_port = htons(*port);
            if (bind(g_Socket, (struct sockaddr *)&sa, sizeof(sa)) != SOCKET_ERROR)
                return 0;
            tries++;
        } while (random && tries < 32);
        return 1;
    }
    p = *port;
    sa.sin_port = htons(p);
    while (bind(g_Socket, (struct sockaddr *)&sa, sizeof(sa)) == SOCKET_ERROR) {
        if (WSAGetLastError() != WSAEADDRINUSE)
            return 1;
        p += g_PortStep;
        if (p > 0xffff)
            return 1;
        sa.sin_port = htons(p);
    }
    *port = p;
    return 0;
}

// 0x5bfe80: starts Winsock and opens the socket.
int socket_Init(int mode, unsigned short *port, short sendport)
{
    WSADATA wd;

    if (WSAStartup(0x101, &wd))
        return WSAGetLastError();
    g_PortStep = 0x1000;
    if (port)
        g_Port = *port;
    else
        g_Port = 0;
    if (socket_Open(mode, &g_Port) == 1)
        return WSAGetLastError();
    if (port)
        *port = g_Port;
    g_SocketMode = mode;
    g_SendPort = sendport;
    return socket_CommonInit();
}

// 0x5bff30 (near: register allocation; retail counts down size in ebp,
// reads size from its argument slot after the loop and keeps c in cl; ours
// keeps size in ebx and c on the stack. A dead use of &size (as MSGTRACE)
// keeps size in memory, but c stays on the stack. Tried also: n tested in
// place of size, n-- in the body, the operands of the CRC):
// sends a datagram with a header of 4 bytes (the CRC).
int socket_Send(void *data, int size, int to)
{
    struct sockaddr_in sa;
    unsigned char *src;
    unsigned char *dst;
    unsigned long crc;
    unsigned long bits;
    unsigned char c;
    int n;
    int i;

    if (!size)
        return 0;
    if (size > g_SocketBufSize - 4)
        return WSAEMSGSIZE;
    src = (unsigned char *)data;
    dst = (unsigned char *)g_SocketBuffer + 4;
    crc = 0xffffffff;
    n = size;
    do {
        c = *src;
        *dst = c;
        crc = (crc << 8) ^ g_CrcTable[((crc >> 24) ^ c) & 0xff];
        dst++;
        src++;
    } while (--n);
    if (size < 32) {
        bits = crc;
    } else {
        bits = 0;
        dst = (unsigned char *)g_SocketBuffer + 4;
        for (i = 0; i < 32; i++) {
            c = *dst;
            bits |= (c & 1) << i;
            *dst = ((c ^ (unsigned char)crc) & 1) ^ c;
            crc >>= 1;
            dst++;
        }
    }
    *(unsigned long *)g_SocketBuffer = bits;
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = to;
    sa.sin_port = htons(g_SendPort);
    if (sendto(g_Socket, (char *)g_SocketBuffer, size + 4, 0, (struct sockaddr *)&sa, sizeof(sa)) == SOCKET_ERROR)
        return WSAGetLastError();
    return 0;
}

// The header of a datagram of 12 bytes: 0, the CRC, then these.
struct SOCKHDR {
    char compressed;
    char size;
    short unused;
};

// 0x5c0040: sends a datagram with a header of 12 bytes. The header is a
// local of 12 bytes of which only the last four are set (retail's frame).
// near (16 bytes more), as socket_Send: retail counts n down in ebp (it
// also holds the size for the first tests: n = size comes first), reads
// size from its argument slot after the loop, and keeps c in cl with the
// source in edi and the destination in esi (`lea 0xc(%ecx),%esi`); ours
// keeps size in ebx, the destination in ecx and c in the dead slot of
// data. Tried: a dead use of &size (size stays in memory, n in edi), c as
// int, unsigned long and char with `(c & 0xff)` (char: 291 bytes, one
// `and`; retail has two), the loop as an inline function CopyCrc.
int socket_SendPacket(void *data, int size, int to, int compressed)
{
    struct sockaddr_in sa;
    struct {
        unsigned long zero;
        unsigned long crc;
        SOCKHDR h;
    } hdr;
    unsigned char *src;
    unsigned char *dst;
    unsigned long crc;
    unsigned long bits;
    int n;
    int i;

    n = size;
    if (!n)
        return 0;
    if (n > g_SocketBufSize - 4)
        return WSAEMSGSIZE;
    src = (unsigned char *)data;
    dst = (unsigned char *)g_SocketBuffer + 12;
    crc = 0xffffffff;
    do {
        unsigned char c = *src;

        *dst = c;
        crc = (crc << 8) ^ g_CrcTable[((crc >> 24) ^ c) & 0xff];
        dst++;
        src++;
    } while (--n);
    if (size < 32) {
        bits = crc;
    } else {
        bits = 0;
        dst = (unsigned char *)g_SocketBuffer + 12;
        for (i = 0; i < 32; i++) {
            unsigned char c = *dst;

            bits |= (c & 1) << i;
            *dst = ((c ^ (unsigned char)crc) & 1) ^ c;
            crc >>= 1;
            dst++;
        }
    }
    hdr.h.size = 12;
    hdr.h.compressed = compressed != 0;
    ((unsigned long *)g_SocketBuffer)[0] = 0;
    ((unsigned long *)g_SocketBuffer)[1] = bits;
    ((SOCKHDR *)g_SocketBuffer)[2] = hdr.h;
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = to;
    sa.sin_port = htons(g_SendPort);
    if (sendto(g_Socket, (char *)g_SocketBuffer, size + 12, 0, (struct sockaddr *)&sa, sizeof(sa)) == SOCKET_ERROR)
        return WSAGetLastError();
    return 0;
}

// 0x5c0160: socket_Send to another port (the 32-bit load of the old port
// comes from the definition of g_SendPort in this file).
int socket_SendPort(void *data, int size, int to, short port)
{
    short old = g_SendPort;
    int r;

    g_SendPort = port;
    r = socket_Send(data, size, to);
    g_SendPort = old;
    return r;
}

// 0x5c01a0: 1 when addr is in a banned range (a binary search). The loop
// tests found first: VC6 then joins "hi = mid - 1" with the first
// "hi = count - 1".
int socket_IsBanned(u_long addr)
{
    int lo;
    int hi;
    int mid;
    int found;
    u_long a;

    if (!g_NumBanRanges)
        return 0;
    a = ntohl(addr);
    found = 0;
    lo = 0;
    hi = g_NumBanRanges - 1;
    while (!found && hi >= lo) {
        mid = (lo + hi) >> 1;
        if (a > g_BanRanges[mid].start + g_BanRanges[mid].count)
            lo = mid + 1;
        else if (a < g_BanRanges[mid].start)
            hi = mid - 1;
        else
            found = 1;
    }
    return found;
}

// 0x5c0200 (near: 11 bytes longer; registers: retail keeps n in ebp, the
// buffer in esi, the key of the first loop in edx): receives a datagram,
// checks its CRC (of the header of 4 or of 12 bytes) and expands it.
// Found: one call of WSAGetLastError (retail returns its value). Tried: a
// separate local for the key of the first loop.
int socket_Receive(void *data, int max, u_long *from, unsigned short *port, int *size)
{
    int hdr;
    int n;
    int len;
    int salen;
    struct sockaddr_in sa;
    unsigned char *p;
    unsigned char *dst;
    unsigned long crc;
    unsigned long bits;
    unsigned char c;
    int i;

    salen = sizeof(sa);
    n = recvfrom(g_Socket, (char *)g_SocketBuffer, g_SocketBufSize, 0, (struct sockaddr *)&sa, &salen);
    if (n == SOCKET_ERROR) {
        *from = 0;
        *port = 0;
        *size = 0;
        int err = WSAGetLastError();

        if (err == WSAEWOULDBLOCK)
            goto done;
        g_NetAPI.stats.errors++;
        return err;
    }
    g_NetAPI.stats.received++;
    if (socket_IsBanned(sa.sin_addr.s_addr)) {
        *from = 0;
        *port = 0;
        *size = 0;
        g_NetAPI.stats.banned++;
        return 0x66;
    }
    p = (unsigned char *)g_SocketBuffer;
    crc = *(unsigned long *)p;
    hdr = crc ? 4 : p[9];
    len = n - hdr;
    if (max < len) {
        *from = 0;
        *port = 0;
        *size = 0;
        g_NetAPI.stats.toolong++;
        return WSAEMSGSIZE;
    }
    if (len >= 32) {
        if (hdr != 4)
            crc = ((unsigned long *)p)[1];
        bits = 0;
        p += hdr;
        for (i = 0; i < 32; i++) {
            c = *p;
            bits |= (c & 1) << i;
            *p = ((c ^ (unsigned char)crc) & 1) ^ c;
            crc >>= 1;
            p++;
        }
        if (hdr == 4)
            ((unsigned long *)g_SocketBuffer)[0] = bits;
        else
            ((unsigned long *)g_SocketBuffer)[1] = bits;
        p = (unsigned char *)g_SocketBuffer;
        len = n - hdr;
    }
    {
        unsigned char *src = p + hdr;
        dst = (unsigned char *)data;
        crc = 0xffffffff;
        do {
            c = *src;
            *dst = c;
            crc = (crc << 8) ^ g_CrcTable[((crc >> 24) ^ c) & 0xff];
            dst++;
            src++;
        } while (--len > 0);
    }
    p = (unsigned char *)g_SocketBuffer;
    if (crc == (hdr == 4 ? ((unsigned long *)p)[0] : ((unsigned long *)p)[1]) && n > hdr)
        goto good;
    if (hdr > 4) {
        // An old header of 4 bytes whose CRC was hidden in the bytes
        // 4..35: hide it again, take the low bits of the bytes 4..35.
        crc = ((unsigned long *)p)[1];
        bits = 0;
        p += hdr;
        for (i = 0; i < 32; i++) {
            c = *p;
            bits |= (c & 1) << i;
            *p = ((c ^ (unsigned char)crc) & 1) ^ c;
            crc >>= 1;
            p++;
        }
        hdr = 4;
        ((unsigned long *)g_SocketBuffer)[1] = bits;
        bits = 0;
        p = (unsigned char *)g_SocketBuffer + 4;
        for (i = 0; i < 32; i++) {
            c = *p;
            *p = c & 0xfe;
            bits |= (c & 1) << i;
            p++;
        }
        *(unsigned long *)g_SocketBuffer = bits;
        {
            unsigned char *src = (unsigned char *)g_SocketBuffer + 4;
            dst = (unsigned char *)data;
            len = n - 4;
            crc = 0xffffffff;
            do {
                c = *src;
                *dst = c;
                crc = (crc << 8) ^ g_CrcTable[((crc >> 24) ^ c) & 0xff];
                dst++;
                src++;
            } while (--len > 0);
        }
        p = (unsigned char *)g_SocketBuffer;
    }
    if (crc != *(unsigned long *)p || n <= hdr) {
        *from = 0;
        *port = 0;
        *size = 0;
        g_NetAPI.stats.badcrc++;
        return WSAEFAULT;
    }
good:
    if (hdr > 4 && (p[8] & 1)) {
        if (!g_Compression) {
            *from = 0;
            *port = 0;
            *size = 0;
            g_NetAPI.stats.noexpand++;
            return 0x6a;
        }
        len = g_ExpandBuffer(data, g_CompressData, sizeof(g_CompressData));
        memcpy(data, g_CompressData, len);
        *from = sa.sin_addr.s_addr;
        *port = ntohs(sa.sin_port);
        *size = len;
        g_NetAPI.stats.ok++;
        return 0;
    }
    *from = sa.sin_addr.s_addr;
    *port = ntohs(sa.sin_port);
    *size = n - hdr;
done:
    g_NetAPI.stats.ok++;
    return 0;
}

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
    if (g_Port) {
        if (closesocket(g_Socket))
            return WSAGetLastError();
        if (socket_Open(g_SocketMode, &g_Port) == 1)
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

// 0x5c0860: compress_Send to another port.
int compress_SendPort(void *data, unsigned int size, int to, short port)
{
    short old = g_SendPort;
    int r;

    g_SendPort = port;
    r = compress_Send(data, size, to);
    g_SendPort = old;
    return r;
}

// near (76/70 bytes): retail keeps the 0 of the result in edi (pushed in
// the prologue) and returns inet_addr's value from eax. Tried: "addr = 0"
// in the branch (then addr goes in esi), a local r = 0 (VC6 folds it),
// r set in the success path (then edi is pushed late), a dead "if (t)".
// Wave 5 (first difference: retail pushes edi at 0x5c08a5; the zero is
// `xor %edi,%edi` after the load of lookup, and `mov %edi,%eax` is the
// shared return): also no result from `h = 0; if (lookup) h = ...; if (h)
// return ...; return (u_long)h;`, from `if (lookup) h = ...; else h = 0;`
// (VC6 makes the 0 a constant in both) and from a struct in_addr local
// (as `addr = 0`: 78 bytes, the result copied to esi).
// 0x5c08a0: the address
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
#ifdef DFSRC_NOASM
    {
        uint64_t t = dfsrc_rdtsc();
        *phi = (unsigned int)(t >> 32);
        *plo = (unsigned int)t;
    }
#else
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
#endif
    return GetTickCount() + lo + hi;
}
