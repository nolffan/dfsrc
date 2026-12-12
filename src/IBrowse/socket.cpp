/* socket.cpp -- IBrowse.dll: the sockets of the HTTP client (Winsock 1.1,
 * a connect that does not block). 0x100103b0..0x10010b71 in the retail
 * DLL.
 */
#include <stdlib.h>
#include <string.h>
#include "ibrowse.h"

/* 0x100103b0 */
CIbSocket::CIbSocket()
{
    m_wsaOk = 0;
    int e = WSAStartup(0x102, &m_wsa);
    m_sock = INVALID_SOCKET;
    if (!e)
        m_wsaOk = 1;
}

/* 0x100103f0: the address of a host (a number, or a name: the names
 * found are kept) */
long CIbSocket::Resolve(const char *host, unsigned long *addr)
{
    if (!host)
        return E_FAIL;
    *addr = inet_addr(host);
    if (*addr == INADDR_NONE)
    {
        *addr = ibcfg_FindFont(host);
        if (!*addr)
        {
            struct hostent *h = gethostbyname(host);
            if (h)
            {
                unsigned long a = *(unsigned long *)h->h_addr_list[0];
                *addr = a;
                ibcfg_AddFont(host, a);
            }
            else
                return E_FAIL;
        }
    }
    return 0;
}

/* 0x10010460 */
long CIbSocket::Close()
{
    if (m_sock != INVALID_SOCKET)
        closesocket(m_sock);
    m_sock = INVALID_SOCKET;
    return 0;
}

/* 0x10010490 */
long CIbSocket::Send(const char *buf, int len)
{
    if (m_sock == INVALID_SOCKET)
        return E_FAIL;
    ib_Trace("SENT DATA\n");
    ib_Trace(buf, len);
    if (send(m_sock, buf, len, 0) == SOCKET_ERROR)
        return WSAGetLastError() == WSAETIMEDOUT ? 0x80bb0001 : E_FAIL;
    return 0;
}

/* 0x10010500: read the answer: the header (to the empty line) and the
 * data (to the Content-Length, or to the end). RETAIL BUG: on a socket
 * error, and when the memory is full, the function does not free the
 * receive buffer. */
long CIbSocket::Recv(char **hdr, char **data, unsigned *len)
{
    unsigned want;
    int n;

    *data = 0;
    want = 0xffffffff;
    *len = 0;
    char *buf = new char[0x4000];
    if (!buf)
        return E_OUTOFMEMORY;
    ib_Trace("RECEIVED DATA\n");
    for (;;)
    {
        for (;;)
        {
            if (g_Abort)
            {
                delete buf;
                if (*data)
                {
                    delete *data;
                    *data = 0;
                }
                *len = 0;
                return E_FAIL;
            }
            n = recv(m_sock, buf, 0x4000, 0);
            if (WSAGetLastError() != WSAEWOULDBLOCK)
                break;
            Sleep(30);
        }
        if (n == SOCKET_ERROR)
        {
            if (*data)
            {
                delete *data;
                *data = 0;
            }
            *data = 0;
            *len = 0;
            return E_FAIL;
        }
        if (!n)
            break;
        ib_Trace(buf, n);
        char *p = new char[*len + 1 + n];
        if (!p)
        {
            delete buf;
            return E_OUTOFMEMORY;
        }
        memcpy(p, *data, *len);
        memcpy(p + *len, buf, n);
        if (*data)
        {
            delete *data;
            *data = 0;
        }
        *data = p;
        *len += n;
        (*data)[*len] = 0;
        if (want == 0xffffffff && !ib_StrNICmp(*data, "HTTP", 4))
        {
            char *e = strstr(*data, "\r\n\r\n");
            if (e)
            {
                *hdr = new char[e - *data + 5];
                if (!*hdr)
                    goto nomem;
                memcpy(*hdr, *data, e - *data + 4);
                (*hdr)[e - *data + 4] = 0;
                memcpy(*data, e + 4, *data - e - 4 + *len);
                (*hdr)[e - *data + 4] = 0;
                *len += *data - e - 4;
                const char *cl = ib_StrIStr(*hdr, "CONTENT-LENGTH");
                if (cl)
                    want = atol(cl + 15);
                else
                {
                    ib_StrIStr(*hdr, "TRANSFER-ENCODING");
                    want = 0xfffffffe;
                }
            }
        }
        if (*len >= want)
        {
            delete buf;
            return 0;
        }
    }
    if (want == 0xffffffff && *data && !ib_StrNICmp(*data, "HTTP", 4))
    {
        char *e = strstr(*data, "\r\n\r\n");
        if (!e)
            e = strstr(*data, "\n\r\n\r");
        if (!e)
            e = strstr(*data, "\r\r");
        if (!e)
            e = strstr(*data, "\n\n");
        if (!e)
        {
            *hdr = new char[ib_strlen(*data) + 5];
            if (!*hdr)
                goto nomem;
            memcpy(*hdr, *data, ib_strlen(*data) + 4);
            (*hdr)[ib_strlen(*data) + 1] = 0;
        }
        else
        {
            *hdr = new char[e - *data + 9];
            if (!*hdr)
                goto nomem;
            memcpy(*hdr, *data, e - *data + ib_strlen(e));
            (*hdr)[e - *data + ib_strlen(e)] = 0;
            unsigned m = *data - e + *len - ib_strlen(e);
            memcpy(*data, e + ib_strlen(e), m);
            (*hdr)[e - *data + ib_strlen(e)] = 0;
            *len += *data - e - ib_strlen(e);
        }
        strcat(*hdr, "\r\n\r\n");
    }
    delete buf;
    return 0;
nomem:
    if (*data)
    {
        delete *data;
        *data = 0;
    }
    return E_OUTOFMEMORY;
}

/* 0x10010a10 */
CIbSocket::~CIbSocket()
{
    if (m_wsaOk)
        WSACleanup();
    if (m_sock != INVALID_SOCKET)
        closesocket(m_sock);
    m_sock = INVALID_SOCKET;
}

/* 0x10010a40: connect without blocking; wait up to 900 times 30 ms */
long CIbSocket::Connect(unsigned long *addr, unsigned short port)
{
    u_long nb = 1;
    struct sockaddr_in sa;

    if (m_sock != INVALID_SOCKET)
        closesocket(m_sock);
    m_sock = INVALID_SOCKET;
    m_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_sock == INVALID_SOCKET)
        return E_FAIL;
    sa.sin_family = AF_INET;
    sa.sin_port = htons(port);
    sa.sin_addr.s_addr = *addr;
    ioctlsocket(m_sock, FIONBIO, &nb);
    if (connect(m_sock, (struct sockaddr *)&sa, sizeof(sa)) == SOCKET_ERROR
        && WSAGetLastError() == WSAEWOULDBLOCK)
    {
        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 30000;
        int i = 0;
        int r;
        do
        {
            fd_set fs;
            fs.fd_array[0] = m_sock;
            fs.fd_count = 1;
            if (g_Abort)
                return E_FAIL;
            r = select(0, 0, &fs, 0, &tv);
            if (r == SOCKET_ERROR)
            {
                WSAGetLastError();
                return E_FAIL;
            }
            i++;
        } while (!r && i < 900);
    }
    return 0;
}
