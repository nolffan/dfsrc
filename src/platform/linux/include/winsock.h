/* winsock.h -- Linux: Winsock 1.1 on the POSIX sockets. A SOCKET is a
 * file descriptor; the WSA error codes keep their Winsock values, and
 * WSAGetLastError translates errno to them (src/platform/linux/,
 * docs/PORTING.md). */
#ifndef DFSRC_LINUX_WINSOCK_H
#define DFSRC_LINUX_WINSOCK_H

#include <windows.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int SOCKET;
/* u_char, u_short, u_int, u_long: glibc's <sys/types.h> (u_long has 64
 * bits on 64-bit Linux, 32 on Windows: see ioctlsocket) */
typedef struct sockaddr SOCKADDR, *PSOCKADDR, *LPSOCKADDR;
typedef struct sockaddr_in SOCKADDR_IN, *PSOCKADDR_IN, *LPSOCKADDR_IN;
typedef struct hostent HOSTENT, *PHOSTENT, *LPHOSTENT;
typedef struct in_addr IN_ADDR;

#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
#ifndef INADDR_NONE
#define INADDR_NONE 0xffffffff
#endif

#define WSADESCRIPTION_LEN 256
#define WSASYS_STATUS_LEN 128
typedef struct WSAData {
    WORD wVersion;
    WORD wHighVersion;
    char szDescription[WSADESCRIPTION_LEN + 1];
    char szSystemStatus[WSASYS_STATUS_LEN + 1];
    unsigned short iMaxSockets;
    unsigned short iMaxUdpDg;
    char *lpVendorInfo;
} WSADATA, *LPWSADATA;

int WSAStartup(WORD version, WSADATA *data);
int WSACleanup(void);
int WSAGetLastError(void);
void WSASetLastError(int e);
int closesocket(SOCKET s);
int ioctlsocket(SOCKET s, long cmd, unsigned long *arg);   /* (u_long) */

/* the Winsock error codes (WSABASEERR 10000 + the BSD errno) */
#define WSABASEERR 10000
#define WSAEINTR 10004
#define WSAEBADF 10009
#define WSAEACCES 10013
#define WSAEFAULT 10014
#define WSAEINVAL 10022
#define WSAEMFILE 10024
#define WSAEWOULDBLOCK 10035
#define WSAEINPROGRESS 10036
#define WSAEALREADY 10037
#define WSAENOTSOCK 10038
#define WSAEDESTADDRREQ 10039
#define WSAEMSGSIZE 10040
#define WSAEPROTOTYPE 10041
#define WSAENOPROTOOPT 10042
#define WSAEPROTONOSUPPORT 10043
#define WSAESOCKTNOSUPPORT 10044
#define WSAEOPNOTSUPP 10045
#define WSAEPFNOSUPPORT 10046
#define WSAEAFNOSUPPORT 10047
#define WSAEADDRINUSE 10048
#define WSAEADDRNOTAVAIL 10049
#define WSAENETDOWN 10050
#define WSAENETUNREACH 10051
#define WSAENETRESET 10052
#define WSAECONNABORTED 10053
#define WSAECONNRESET 10054
#define WSAENOBUFS 10055
#define WSAEISCONN 10056
#define WSAENOTCONN 10057
#define WSAESHUTDOWN 10058
#define WSAETOOMANYREFS 10059
#define WSAETIMEDOUT 10060
#define WSAECONNREFUSED 10061
#define WSAELOOP 10062
#define WSAENAMETOOLONG 10063
#define WSAEHOSTDOWN 10064
#define WSAEHOSTUNREACH 10065
#define WSAENOTEMPTY 10066
#define WSAEPROCLIM 10067
#define WSAEUSERS 10068
#define WSAEDQUOT 10069
#define WSAESTALE 10070
#define WSAEREMOTE 10071
#define WSAEDISCON 10101
#define WSASYSNOTREADY 10091
#define WSAVERNOTSUPPORTED 10092
#define WSANOTINITIALISED 10093
#define WSAHOST_NOT_FOUND 11001
#define WSATRY_AGAIN 11002
#define WSANO_RECOVERY 11003
#define WSANO_DATA 11004
#define WSANO_ADDRESS WSANO_DATA

#ifdef __cplusplus
}

/* Winsock's lengths are int, POSIX's socklen_t */
inline int getsockopt(SOCKET s, int level, int name, char *val, int *len)
{ return ::getsockopt(s, level, name, val, (socklen_t *)len); }
inline int recvfrom(SOCKET s, char *buf, int n, int flags, struct sockaddr *from, int *len)
{ return (int)::recvfrom(s, buf, n, flags, from, (socklen_t *)len); }
inline int getsockname(SOCKET s, struct sockaddr *a, int *len)
{ return ::getsockname(s, a, (socklen_t *)len); }
inline SOCKET accept(SOCKET s, struct sockaddr *a, int *len)
{ return ::accept(s, a, (socklen_t *)len); }
#endif

#endif /* DFSRC_LINUX_WINSOCK_H */
