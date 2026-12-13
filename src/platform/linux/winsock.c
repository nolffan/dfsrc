/* winsock.c -- Linux: the part of Winsock that POSIX has not: the start
 * and the end (nothing to do), the errors in Winsock's numbers, and the
 * functions of another name. */
#include <winsock.h>

#include <errno.h>
#include <fcntl.h>
#include <string.h>

int WSAStartup(WORD version, WSADATA *data)
{
    if (data) {
        memset(data, 0, sizeof(*data));
        data->wVersion = version;
        data->wHighVersion = 0x0202;
        strcpy(data->szDescription, "dfsrc: POSIX sockets");
        strcpy(data->szSystemStatus, "Running");
        data->iMaxSockets = 1024;
        data->iMaxUdpDg = 65467;
    }
    return 0;
}

int WSACleanup(void)
{
    return 0;
}

static __thread int t_WsaError;

/* errno to Winsock's error: WSABASEERR + the BSD number, by name (Linux's
 * numbers are not BSD's) */
static int wsa_error(int e)
{
    switch (e) {
    case 0: return 0;
    case EINTR: return WSAEINTR;
    case EBADF: return WSAEBADF;
    case EACCES: return WSAEACCES;
    case EFAULT: return WSAEFAULT;
    case EINVAL: return WSAEINVAL;
    case EMFILE: return WSAEMFILE;
    case EWOULDBLOCK: return WSAEWOULDBLOCK;
    case EINPROGRESS: return WSAEINPROGRESS;
    case EALREADY: return WSAEALREADY;
    case ENOTSOCK: return WSAENOTSOCK;
    case EDESTADDRREQ: return WSAEDESTADDRREQ;
    case EMSGSIZE: return WSAEMSGSIZE;
    case EPROTOTYPE: return WSAEPROTOTYPE;
    case ENOPROTOOPT: return WSAENOPROTOOPT;
    case EPROTONOSUPPORT: return WSAEPROTONOSUPPORT;
    case ESOCKTNOSUPPORT: return WSAESOCKTNOSUPPORT;
    case EOPNOTSUPP: return WSAEOPNOTSUPP;
    case EPFNOSUPPORT: return WSAEPFNOSUPPORT;
    case EAFNOSUPPORT: return WSAEAFNOSUPPORT;
    case EADDRINUSE: return WSAEADDRINUSE;
    case EADDRNOTAVAIL: return WSAEADDRNOTAVAIL;
    case ENETDOWN: return WSAENETDOWN;
    case ENETUNREACH: return WSAENETUNREACH;
    case ENETRESET: return WSAENETRESET;
    case ECONNABORTED: return WSAECONNABORTED;
    case ECONNRESET: return WSAECONNRESET;
    case ENOBUFS: return WSAENOBUFS;
    case EISCONN: return WSAEISCONN;
    case ENOTCONN: return WSAENOTCONN;
    case ESHUTDOWN: return WSAESHUTDOWN;
    case ETOOMANYREFS: return WSAETOOMANYREFS;
    case ETIMEDOUT: return WSAETIMEDOUT;
    case ECONNREFUSED: return WSAECONNREFUSED;
    case ELOOP: return WSAELOOP;
    case ENAMETOOLONG: return WSAENAMETOOLONG;
    case EHOSTDOWN: return WSAEHOSTDOWN;
    case EHOSTUNREACH: return WSAEHOSTUNREACH;
    case ENOTEMPTY: return WSAENOTEMPTY;
    case EUSERS: return WSAEUSERS;
    case EDQUOT: return WSAEDQUOT;
    case ESTALE: return WSAESTALE;
    case EREMOTE: return WSAEREMOTE;
    default: return WSAEINVAL;
    }
}

/* The last error: set by WSASetLastError, otherwise errno's. (Windows
 * keeps one per thread, which errno is too.) */
int WSAGetLastError(void)
{
    if (t_WsaError) {
        int e = t_WsaError;
        t_WsaError = 0;
        return e;
    }
    return wsa_error(errno);
}

void WSASetLastError(int e)
{
    t_WsaError = e;
}

int closesocket(SOCKET s)
{
    return close(s);
}

/* FIONBIO by fcntl; FIONREAD as it is. FIONBIO and FIONREAD are Linux's
 * values here (the game takes them from this header). */
int ioctlsocket(SOCKET s, long cmd, unsigned long *arg)
{
    if (cmd == (long)FIONBIO) {
        int fl = fcntl(s, F_GETFL, 0);
        if (fl < 0)
            return SOCKET_ERROR;
        fl = *arg ? (fl | O_NONBLOCK) : (fl & ~O_NONBLOCK);
        return fcntl(s, F_SETFL, fl) < 0 ? SOCKET_ERROR : 0;
    }
    if (cmd == (long)FIONREAD) {
        int n = 0;
        if (ioctl(s, FIONREAD, &n) < 0)
            return SOCKET_ERROR;
        *arg = (unsigned long)n;
        return 0;
    }
    errno = EINVAL;
    return SOCKET_ERROR;
}
