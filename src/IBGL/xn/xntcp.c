/* xntcp.c -- NovaLogic's xn library: TCP sockets (non-blocking) */
#include <winsock2.h>
#include "xn.h"

/* 0x10010fc0 */
XNTCP *xntcp_Create(XNTCPOPT *opts)
{
    int option;
    SOCKET s;
    u_long arg;
    XNTCP *t;

    if (g_xnet == NULL)
        return NULL;
    if (!g_xnWinsock)
        return NULL;
    option = 0;
    if (opts != NULL) {
        for (; opts->type != 0; opts++) {
            switch (opts->type) {
            case 1:
                option = opts->value;
                break;
            default:
                return NULL;
            }
        }
    }
    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        xntcp_SetError();
        return NULL;
    }
    arg = 1;
    if (ioctlsocket(s, FIONBIO, &arg) == SOCKET_ERROR) {
        xntcp_SetError();
        closesocket(s);
        return NULL;
    }
    t = (XNTCP *)xnmem_Allocate(g_xnet->pool, sizeof(XNTCP), XNMEM_ZERO, "_XNTCP");
    if (t == NULL) {
        closesocket(s);
        return NULL;
    }
    t->option = option;
    t->sock = s;
    t->connected = 0;
    t->addr = 0;
    t->port = 0;
    return t;
}

/* 0x100110a0 */
void xntcp_Destroy(XNTCP *t)
{
    if (t != NULL) {
        xntcp_Disconnect(t);
        closesocket(t->sock);
        xnmem_Free(t);
    }
}

/* 0x100110d0: 0 when connected, 1 while the connect goes on, -1 */
int xntcp_Connect(XNTCP *t, unsigned long addr, int port)
{
    struct sockaddr_in sa;
    int e;

    if (t == NULL)
        return -1;
    if (t->connected) {
        if (t->addr == addr || t->port == port)
            return 0;
        return -1;
    }
    sa.sin_addr.s_addr = addr;
    sa.sin_family = AF_INET;
    sa.sin_port = htons((u_short)port);
    WSASetLastError(0);
    if (connect(t->sock, (struct sockaddr *)&sa, sizeof(sa)) == SOCKET_ERROR) {
        e = WSAGetLastError();
        if (e != WSAEISCONN) {
            if (e == WSAEWOULDBLOCK || e == WSAEINVAL)
                return 1;
            xntcp_SetError();
            return -1;
        }
    }
    t->addr = addr;
    t->port = port;
    t->connected = 1;
    return 0;
}

/* 0x100111a0 */
int xntcp_Disconnect(XNTCP *t)
{
    if (t == NULL)
        return -1;
    if (t->connected) {
        if (shutdown(t->sock, SD_SEND) == SOCKET_ERROR) {
            xntcp_SetError();
            return -1;
        }
        t->connected = 0;
    }
    return 0;
}

/* 0x100111e0: 0 when sent, 1 when it must be sent again, -1 */
int xntcp_Send(XNTCP *t, const char *buf, int len)
{
    if (!g_xnWinsock)
        return -1;
    if (t == NULL)
        return -1;
    if (!t->connected)
        return -1;
    WSASetLastError(0);
    if (send(t->sock, buf, len, 0) == SOCKET_ERROR) {
        if (WSAGetLastError() != WSAEWOULDBLOCK) {
            xntcp_SetError();
            return -1;
        }
        return 1;
    }
    return 0;
}

/* 0x10011250: *len in, the bytes received out (0 when the server closed);
 * 1 when nothing is there yet, -1 */
int xntcp_Recv(XNTCP *t, char *buf, int *len)
{
    int n;

    if (!g_xnWinsock)
        return -1;
    if (t == NULL)
        return -1;
    if (!t->connected)
        return -1;
    WSASetLastError(0);
    n = *len;
    n = recv(t->sock, buf, n, 0);
    if (n == SOCKET_ERROR) {
        if (WSAGetLastError() != WSAEWOULDBLOCK) {
            xntcp_SetError();
            return -1;
        }
        return 1;
    }
    if (n == 0) {
        t->connected = 0;
        *len = 0;
        return 0;
    }
    *len = n;
    return 0;
}
