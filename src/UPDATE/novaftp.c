/*
 * novaftp.c -- NovaLogic's FTP client, as UPDATE.EXE links it.
 *
 * A small FTP client on Windows Sockets 1.1, driven by the window
 * messages of WSAAsyncSelect. The caller's window procedure gives each
 * WM_FTP_SOCKET message to Ftp_OnSocket. The client sends progress to the
 * window with WM_FTP_STATUS. Each blocking step runs its own message loop;
 * WM_QUIT or WM_FTP_CANCEL in that loop stops the step.
 *
 * The transfers are active-mode: the client listens on a port of its own
 * (a random port from 3875 to 18874, then the next one for each transfer)
 * and sends PORT. NLST (Ftp_List) keeps the names in a buffer;
 * RETR (Ftp_Get) writes the file at its place in a file of the full size.
 *
 * With the log on, each command, each response and each error goes to
 * novaftp.log. When the log is larger than 96 KB, only its last 64 KB
 * stay.
 *
 * One of the three C objects of Visual C++ 6.0 (cl 12.00.8168) in the
 * image: its string literals are in .data.
 */
#include <windows.h>
#include <winsock.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <io.h>
#include <errno.h>
#include <process.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "update.h"

#define FTP_LOGFILE     "novaftp.log"
#define FTP_PORT_FIRST  3875            /* the range of the data ports */
#define FTP_PORT_END    18875
#define FTP_QUEUE       8               /* the responses that wait */

static int g_dnsDone;                   /* the lookup thread has ended */
static char g_dnsHost[2048];            /* the name that it looks up */
static char g_respCode[3];              /* the code of the last response */
static int g_ftpInit;
static int g_respQueued;                /* the lines in g_respQueue */
static char g_portCmd[32];              /* "PORT a,b,c,d," */
static char g_localFile[288];           /* the file of the transfer */
static char g_dataBuf[1024];            /* one recv of the data connection */
static SOCKET g_dataSock;               /* the data connection */
static char g_ftpError[512];            /* the last error message */
static char g_dataPeer[32];             /* "a.b.c.d:port" of the data peer */
static char g_respBuf[0x10000];         /* the responses */
static int g_listLen;                   /* the bytes in g_listBuf */
static char g_ctrlPeer[32];             /* "a.b.c.d:port" of the server */
static int g_respLen;                   /* the bytes that recv gave */
static int g_listMode;                  /* the transfer is a NLST */
static short g_port;                    /* the last data port */
static SOCKET g_listenSock;             /* the data port */
static int g_ftpLog;                    /* write novaftp.log */
static int g_ftpUnused;
static char g_logLine[512];
static long g_fileOffset;               /* the bytes of the file received */
static int g_ctrlEvent;                 /* FD_READ or FD_CONNECT came */
static SOCKET g_ctrlSock;               /* the control connection */
static int g_ctrlError;                 /* the error of that event */
static char g_respQueue[FTP_QUEUE][512];    /* lines of other codes */
static char g_listBuf[0x10000];         /* the names that NLST gave */

/* 0x401600: keeps the last 64 KB of the log when it is larger than 96 KB */
static void FtpTrimLog(void)
{
    FILE *fp;
    long size;
    char *buf;

    fp = fopen(FTP_LOGFILE, "rb");
    if (fp != NULL) {
        fseek(fp, 0, SEEK_END);
        size = ftell(fp);
        fclose(fp);
        if (size > 0x18000) {
            buf = malloc(0x10000);
            if (buf != NULL) {
                memset(buf, '@', 0x10000);
                fp = fopen(FTP_LOGFILE, "rb");
                if (fp != NULL) {
                    fseek(fp, -0x10000, SEEK_END);
                    fread(buf, 1, 0x10000, fp);
                    fclose(fp);
                    fp = fopen(FTP_LOGFILE, "wb");
                    if (fp != NULL) {
                        fwrite(buf, 1, 0x10000, fp);
                        fclose(fp);
                    }
                }
                free(buf);
            }
        }
    }
}

/* 0x401700: writes g_ftpError to the log */
static void FtpLogError(void)
{
    FILE *fp;

    if (g_ftpLog) {
        fp = fopen(FTP_LOGFILE, "a+");
        if (fp == NULL) {
            g_ftpLog = 0;
            return;
        }
        sprintf(g_logLine, "%s\n", g_ftpError);
        if (fwrite(g_logLine, 1, strlen(g_logLine), fp) != strlen(g_logLine)) {
            g_ftpLog = 0;
            return;
        }
        if (fclose(fp)) {
            g_ftpLog = 0;
            return;
        }
        FtpTrimLog();
    }
}

/* 0x4017b0 */
int Ftp_Init(HWND hwnd, int log)
{
    WSADATA wsa;
    int port;
    char unused[8];

    if (g_ftpInit) {
        sprintf(g_ftpError, "FTP_ERR: Attempt to reinitialize FTP module.");
        return 8;
    }
    g_ftpInit = 1;
    g_ftpLog = log;
    if (WSAStartup(0x101, &wsa)) {
        sprintf(g_ftpError, "WS_ERR: Cannot initialize Windows sockets module.");
        return WSASYSNOTREADY;
    }
    srand(time(NULL));
    port = rand() % 15000 + FTP_PORT_FIRST;
    g_ftpUnused = 0;
    g_respQueued = 0;
    g_listMode = 0;
    g_fileOffset = 0;
    g_listLen = 0;
    g_ctrlSock = INVALID_SOCKET;
    g_dataSock = INVALID_SOCKET;
    g_listenSock = INVALID_SOCKET;
    memset(g_respBuf, 0, sizeof(g_respBuf));
    g_port = port;
    return 0;
}

/* 0x4018a0 */
char *Ftp_GetError(void)
{
    return g_ftpError;
}

/* 0x4018b0: the message of a Windows Sockets error, in g_ftpError */
static void FtpWinsockError(int err)
{
    FILE *fp;

    switch (err) {
    case WSAEINTR:
        sprintf(g_ftpError, "WS_ERR: The (blocking) call was canceled through WSACancelBlockingCall.");
        break;
    case WSAEACCES:
        sprintf(g_ftpError, "WS_ERR: Socket permission denied.");
        break;
    case WSAEFAULT:
        sprintf(g_ftpError, "WS_ERR: The parameter is not contained in a valid part of the user address space.");
        break;
    case WSAEINVAL:
        sprintf(g_ftpError, "WS_ERR: The socket not bound, or an unknown flag specified, or MSG_OOB specified for a socket with SO_OOBINLINE, or invalid len.");
        break;
    case WSAEMFILE:
        sprintf(g_ftpError, "WS_ERR: Too many open sockets.");
        break;
    case WSAEWOULDBLOCK:
        sprintf(g_ftpError, "WS_ERR: The socket is marked as nonblocking and the receive operation would block.");
        break;
    case WSAEINPROGRESS:
        sprintf(g_ftpError, "WS_ERR: A blocking Windows Sockets 1.1 call is in progress.");
        break;
    case WSAEALREADY:
        sprintf(g_ftpError, "WS_ERR: Operation already in progress.");
        break;
    case WSAENOTSOCK:
        sprintf(g_ftpError, "WS_ERR: The descriptor is not a socket.");
        break;
    case WSAEDESTADDRREQ:
        sprintf(g_ftpError, "WS_ERR: Destination address required.");
        break;
    case WSAEMSGSIZE:
        sprintf(g_ftpError, "WS_ERR: The message was too large to fit into the specified buffer and was truncated.");
        break;
    case WSAEPROTOTYPE:
        sprintf(g_ftpError, "WS_ERR: Protocol wrong type for socket.");
        break;
    case WSAENOPROTOOPT:
        sprintf(g_ftpError, "WS_ERR: Bad protocol option.");
        break;
    case WSAEPROTONOSUPPORT:
        sprintf(g_ftpError, "WS_ERR: Protocol not supported.");
        break;
    case WSAESOCKTNOSUPPORT:
        sprintf(g_ftpError, "WS_ERR: Socket type not supported.");
        break;
    case WSAEOPNOTSUPP:
        sprintf(g_ftpError, "WS_ERR: OOB is not supported with this socket, or the socket supports only send operations.");
        break;
    case WSAEPFNOSUPPORT:
        sprintf(g_ftpError, "WS_ERR: Protocol family not supported.");
        break;
    case WSAEAFNOSUPPORT:
        sprintf(g_ftpError, "WS_ERR: Address family not supported by protocol family.");
        break;
    case WSAEADDRINUSE:
        sprintf(g_ftpError, "WS_ERR: Address already in use.");
        break;
    case WSAEADDRNOTAVAIL:
        sprintf(g_ftpError, "WS_ERR: Cannot assign requested address.");
        break;
    case WSAENETDOWN:
        sprintf(g_ftpError, "WS_ERR: The network subsystem has failed.");
        break;
    case WSAENETUNREACH:
        sprintf(g_ftpError, "WS_ERR: Network is unreachable.");
        break;
    case WSAENETRESET:
        sprintf(g_ftpError, "WS_ERR: The connection has been broken due to the remote host resetting.");
        break;
    case WSAECONNABORTED:
        sprintf(g_ftpError, "WS_ERR: The virtual circuit was terminated due to a time-out or other failure.");
        break;
    case WSAECONNRESET:
        sprintf(g_ftpError, "WS_ERR: The virtual circuit was reset by the remote side executing an abortive close.");
        break;
    case WSAENOBUFS:
        sprintf(g_ftpError, "WS_ERR: No buffer space available, queue full.");
        break;
    case WSAEISCONN:
        sprintf(g_ftpError, "WS_ERR: Socket is already connected.");
        break;
    case WSAENOTCONN:
        sprintf(g_ftpError, "WS_ERR: The socket is not connected.");
        break;
    case WSAESHUTDOWN:
        sprintf(g_ftpError, "WS_ERR: Can't recv on a socket after shutdown with how set to SD_RECEIVE or SD_BOTH.");
        break;
    case WSAETIMEDOUT:
        sprintf(g_ftpError, "WS_ERR: The connection has been dropped because of a network failure or the peer failed to respond.");
        break;
    case WSAECONNREFUSED:
        sprintf(g_ftpError, "WS_ERR: Connection refused.");
        break;
    case WSAEHOSTDOWN:
        sprintf(g_ftpError, "WS_ERR: Host is down.");
        break;
    case WSAEHOSTUNREACH:
        sprintf(g_ftpError, "WS_ERR: No route to host.");
        break;
    case WSAEPROCLIM:
        sprintf(g_ftpError, "WS_ERR: Too many processes.");
        break;
    case WSASYSNOTREADY:
        sprintf(g_ftpError, "WS_ERR: Network subsystem is unavailable.");
        break;
    case WSAVERNOTSUPPORTED:
        sprintf(g_ftpError, "WS_ERR: WINSOCK.DLL version out of range.");
        break;
    case WSANOTINITIALISED:
        sprintf(g_ftpError, "WS_ERR: A successful WSAStartup has not occurred");
        break;
    case WSAEDISCON:
        sprintf(g_ftpError, "WS_ERR: Graceful shutdown in progress.");
        break;
    case WSAHOST_NOT_FOUND:
        sprintf(g_ftpError, "WS_ERR: Host not found.");
        break;
    case WSATRY_AGAIN:
        sprintf(g_ftpError, "WS_ERR: Non-authoritative host not found.");
        break;
    case WSANO_RECOVERY:
        sprintf(g_ftpError, "WS_ERR: Non-recoverable error occurred during a database lookup.");
        break;
    default:
        sprintf(g_ftpError, "WS_ERR: Unknown Winsock error");
        break;
    }
    if (g_ftpLog) {
        fp = fopen(FTP_LOGFILE, "a+");
        if (fp == NULL) {
            g_ftpLog = 0;
            return;
        }
        sprintf(g_logLine, "%s\n", g_ftpError);
        if (fwrite(g_logLine, 1, strlen(g_logLine), fp) != strlen(g_logLine)) {
            g_ftpLog = 0;
            return;
        }
        if (fclose(fp)) {
            g_ftpLog = 0;
            return;
        }
        FtpTrimLog();
    }
}

/* 0x401c10: the error of the last Windows Sockets call, with the top bit */
static int FtpSocketError(void)
{
    int err;

    err = WSAGetLastError();
    FtpWinsockError(err);
    return err | 0x80000000;
}

/* 0x401c30: 1 when NLST gave the name */
int Ftp_InList(char *name)
{
    char entry[MAX_PATH];
    int found;
    int i;
    int j;
    char *p;

    if (!g_listLen)
        return 0;
    p = g_listBuf;
    found = 0;
    for (i = 0; i < g_listLen && !found; i += 2, p += 2) {
        j = 0;
        while (memcmp(p, "\r\n", 2)) {
            if (i >= g_listLen)
                break;
            entry[j++] = *p;
            i++;
            p++;
        }
        if (i >= g_listLen)
            break;
        entry[j] = 0;
        if (!strcmp(entry, name))
            found = 1;
    }
    return found;
}

/* 0x401d20: waits for the response of the server; a multi-line response
 * ends with the line "nnn text". Lines of other codes go to g_respQueue. */
static int FtpReadResponse(HWND hwnd)
{
    FILE *fp;
    u_long arg;
    MSG msg;
    int n;
    unsigned i;
    char *p;

    if (g_ftpLog) {
        fp = fopen(FTP_LOGFILE, "a+");
        if (fp == NULL)
            g_ftpLog = 0;
    }
    g_ctrlEvent = 0;
    g_ctrlError = 0;
    if (WSAAsyncSelect(g_ctrlSock, hwnd, WM_FTP_SOCKET, FD_READ) == SOCKET_ERROR)
        return FtpSocketError();
    n = recv(g_ctrlSock, g_respBuf, sizeof(g_respBuf), 0);
    if (n == SOCKET_ERROR && WSAGetLastError() != WSAEWOULDBLOCK)
        return FtpSocketError();
    for (;;) {
        while (g_ctrlEvent != FD_READ && n == SOCKET_ERROR) {
            if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT || msg.message == WM_FTP_CANCEL) {
                    sprintf(g_ftpError, "FTP_ERR: Cancelling connection due to user abort.");
                    FtpLogError();
                    return 4;
                }
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
        if (g_ctrlError)
            return FtpSocketError();
        if (n == SOCKET_ERROR)
            n = g_respLen;
        if (g_ftpLog) {
            g_respBuf[n++] = '\n';
            if ((int)fwrite(g_respBuf, 1, n, fp) != n)
                g_ftpLog = 0;
        }
        memset(&g_respBuf[n], 0, 4);
        if (g_respBuf[3] != '-')
            break;
        p = strstr(g_respBuf, "\r\n");
        while (p) {
            p += 2;
            if (p - g_respBuf >= n)
                goto more;
            if (p[3] == ' ')
                break;
            p = strstr(p, "\r\n");
        }
        if (p) {
            memmove(g_respBuf, p, strlen(p) + 1);
            break;
        }
more:
        n = SOCKET_ERROR;
        g_ctrlEvent = 0;
    }
    if (WSAAsyncSelect(g_ctrlSock, hwnd, 0, 0) == SOCKET_ERROR)
        return FtpSocketError();
    arg = 0;
    ioctlsocket(g_ctrlSock, FIONBIO, &arg);
    if (g_ftpLog) {
        if (fclose(fp))
            g_ftpLog = 0;
        FtpTrimLog();
    }
    if (g_respBuf[0] != '1' && g_respBuf[0] != '2' && g_respBuf[0] != '3') {
        sprintf(g_ftpError, "FTP_ERR: Server response %s (%d bytes)", g_respBuf, n);
        FtpLogError();
        return 10;
    }
    memcpy(g_respCode, g_respBuf, 3);
    for (i = 0; i < (unsigned)n; i++) {
        p = &g_respBuf[i + 2];
        if (g_respBuf[i] == '\r' && p[-1] == '\n' && p[3] == ' '
                && (*p == '1' || *p == '2' || *p == '3' || *p == '4' || *p == '5')
                && memcmp(g_respCode, p, 3)) {
            strcpy(g_respQueue[g_respQueued], p);
            g_respQueued++;
        }
    }
    return 0;
}

/* 0x402070: removes the first queued response */
static void FtpPopQueue(void)
{
    int i;
    int n;

    n = --g_respQueued;
    for (i = 0; i < n; i++)
        strcpy(g_respQueue[i], g_respQueue[i + 1]);
}

/* 0x4020c0: takes the first queued response */
static int FtpUseQueue(void)
{
    FILE *fp;

    if (g_ftpLog) {
        fp = fopen(FTP_LOGFILE, "a+");
        if (fp == NULL) {
            g_ftpLog = 0;
        } else {
            if (fwrite(g_respQueue[0], 1, strlen(g_respQueue[0]), fp) != strlen(g_respQueue[0]))
                g_ftpLog = 0;
            if (g_ftpLog) {
                sprintf(g_logLine, "Using Server response queue data\n");
                if (fwrite(g_logLine, 1, strlen(g_logLine), fp) != strlen(g_logLine))
                    g_ftpLog = 0;
            }
        }
        if (fclose(fp))
            g_ftpLog = 0;
        FtpTrimLog();
    }
    if (g_respQueue[0][0] != '1' && g_respQueue[0][0] != '2' && g_respQueue[0][0] != '3') {
        sprintf(g_ftpError, "FTP_ERR: %s", g_respQueue[0]);
        FtpLogError();
        FtpPopQueue();
        return 10;
    }
    FtpPopQueue();
    return 0;
}

/* 0x4021e0 */
static int FtpGetResponse(HWND hwnd)
{
    if (g_respQueued)
        return FtpUseQueue();
    return FtpReadResponse(hwnd);
}

/* 0x402200: sends a command and waits for its response */
static int FtpCommand(HWND hwnd, char *cmd)
{
    FILE *fp;

    if (g_ftpLog) {
        fp = fopen(FTP_LOGFILE, "a+");
        if (fp == NULL || fwrite(cmd, 1, strlen(cmd), fp) != strlen(cmd))
            g_ftpLog = 0;
        if (fclose(fp))
            g_ftpLog = 0;
        FtpTrimLog();
    }
    if (send(g_ctrlSock, cmd, strlen(cmd), 0) == SOCKET_ERROR)
        return FtpSocketError();
    return FtpGetResponse(hwnd);
}

/* 0x4022c0 */
static char *FtpAddr(struct in_addr addr)
{
    return inet_ntoa(addr);
}

/* 0x4022d0: the thread of the name lookup */
static void __cdecl FtpLookupThread(void *arg)
{
    *(struct hostent **)arg = gethostbyname(g_dnsHost);
    g_dnsDone = 1;
}

/* 0x4022f0: looks up a name in a thread, and runs the messages meanwhile */
static int FtpLookup(char *host, struct hostent **he)
{
    MSG msg;

    g_dnsDone = 0;
    strcpy(g_dnsHost, host);
    if (_beginthread(FtpLookupThread, 0, he) == -1) {
        sprintf(g_ftpError, "FTP_ERR: Unable to thread DNS lookup.");
        FtpLogError();
        return 0x8000000b;
    }
    while (!g_dnsDone) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT || msg.message == WM_FTP_CANCEL) {
                sprintf(g_ftpError, "FTP_ERR: Cancelling connection due to user abort.");
                FtpLogError();
                return 4;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return 0;
}

/* 0x4023f0: connects to the server and logs in (anonymous, with the
 * password wizard@novalogic.com, when user and pass are NULL) */
int Ftp_Connect(HWND hwnd, char *host, int unused, char *user, char *pass)
{
    struct hostent *he;
    int opt;
    u_long arg;
    int len;
    struct sockaddr_in addr;
    struct sockaddr_in local;
    MSG msg;
    char cmd[128];
    char userName[256];
    char password[256];
    FILE *fp;
    u_long ip;
    u_short port;
    int r;

    if (g_ctrlSock != INVALID_SOCKET) {
        sprintf(g_ftpError, "FTP_ERR: Cannot reconnect until previous connection terminated.");
        FtpLogError();
        return 9;
    }
    ip = inet_addr(host);
    if (ip == INADDR_NONE) {
        if (g_ftpLog) {
            fp = fopen(FTP_LOGFILE, "a+");
            if (fp == NULL) {
                g_ftpLog = 0;
            } else {
                sprintf(g_logLine, "Attempting DNS lookup on %s\n", host);
                if (fwrite(g_logLine, 1, strlen(g_logLine), fp) != strlen(g_logLine))
                    g_ftpLog = 0;
            }
            if (fclose(fp))
                g_ftpLog = 0;
            FtpTrimLog();
        }
        he = NULL;
        r = FtpLookup(host, &he);
        if (r)
            return r;
        if (he == NULL)
            return FtpSocketError();
        ip = *(u_long *)he->h_addr_list[0];
    }
    if (g_ftpLog) {
        fp = fopen(FTP_LOGFILE, "a+");
        if (fp == NULL) {
            g_ftpLog = 0;
        } else {
            sprintf(g_logLine, "IP address for %s is: $%X\n", host, ip);
            if (fwrite(g_logLine, 1, strlen(g_logLine), fp) != strlen(g_logLine))
                g_ftpLog = 0;
        }
        if (fclose(fp))
            g_ftpLog = 0;
        FtpTrimLog();
    }
    if (user == NULL)
        strcpy(userName, "anonymous");
    else
        strcpy(userName, user);
    if (pass == NULL)
        strcpy(password, "wizard@novalogic.com");
    else
        strcpy(password, pass);
    g_ctrlSock = socket(AF_INET, SOCK_STREAM, 0);
    if (g_ctrlSock == INVALID_SOCKET)
        return FtpSocketError();
    opt = 1;
    setsockopt(g_ctrlSock, SOL_SOCKET, SO_KEEPALIVE, (char *)&opt, sizeof(opt));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = ip;
    addr.sin_port = htons(21);
    if (g_ftpLog) {
        fp = fopen(FTP_LOGFILE, "a+");
        if (fp == NULL) {
            g_ftpLog = 0;
        } else {
            sprintf(g_logLine, "Connecting to ftp server\n");
            if (fwrite(g_logLine, 1, strlen(g_logLine), fp) != strlen(g_logLine))
                g_ftpLog = 0;
        }
        if (fclose(fp))
            g_ftpLog = 0;
        FtpTrimLog();
    }
    g_ctrlEvent = 0;
    g_ctrlError = 0;
    if (WSAAsyncSelect(g_ctrlSock, hwnd, WM_FTP_SOCKET, FD_CONNECT) == SOCKET_ERROR)
        return FtpSocketError();
    if (connect(g_ctrlSock, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR
            && WSAGetLastError() != WSAEWOULDBLOCK)
        return FtpSocketError();
    while (g_ctrlEvent != FD_CONNECT) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT || msg.message == WM_FTP_CANCEL) {
                sprintf(g_ftpError, "FTP_ERR: Cancelling connection due to user abort.");
                FtpLogError();
                return 4;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    if (g_ctrlError)
        return FtpSocketError();
    if (WSAAsyncSelect(g_ctrlSock, hwnd, 0, 0) == SOCKET_ERROR)
        return FtpSocketError();
    arg = 0;
    ioctlsocket(g_ctrlSock, FIONBIO, &arg);
    port = addr.sin_port;
    strcpy(g_ctrlPeer, FtpAddr(addr.sin_addr));
    strcat(g_ctrlPeer, ":");
    sprintf(g_ctrlPeer + strlen(g_ctrlPeer), "%d", port);
    PostMessage(hwnd, WM_FTP_STATUS, FTP_CONNECTED, (LPARAM)g_ctrlPeer);
    if (g_ftpLog) {
        fp = fopen(FTP_LOGFILE, "a+");
        if (fp == NULL) {
            g_ftpLog = 0;
        } else {
            sprintf(g_logLine, "Received ftp server control connection from %s\n", g_ctrlPeer);
            if (fwrite(g_logLine, 1, strlen(g_logLine), fp) != strlen(g_logLine))
                g_ftpLog = 0;
        }
        if (fclose(fp))
            g_ftpLog = 0;
        FtpTrimLog();
    }
    r = FtpGetResponse(hwnd);
    if (r)
        return r;
    strcpy(cmd, "USER ");
    strcat(cmd, userName);
    strcat(cmd, "\r\n");
    r = FtpCommand(hwnd, cmd);
    if (r)
        return r;
    strcpy(cmd, "PASS ");
    strcat(cmd, password);
    strcat(cmd, "\r\n");
    r = FtpCommand(hwnd, cmd);
    if (r)
        return r;
    len = sizeof(local);
    getsockname(g_ctrlSock, (struct sockaddr *)&local, &len);
    sprintf(g_portCmd, "PORT %d,%d,%d,%d,",
            local.sin_addr.s_addr & 0xff, (local.sin_addr.s_addr >> 8) & 0xff,
            (local.sin_addr.s_addr >> 16) & 0xff, local.sin_addr.s_addr >> 24);
    PostMessage(hwnd, WM_FTP_STATUS, FTP_LOGIN, FTP_LOGGEDIN);
    return 0;
}

/* 0x402b20 */
int Ftp_Close(void)
{
    struct linger lin;

    lin.l_onoff = 1;
    lin.l_linger = 0;
    if (g_ctrlSock != INVALID_SOCKET) {
        setsockopt(g_ctrlSock, SOL_SOCKET, SO_LINGER, (char *)&lin, sizeof(lin));
        if (closesocket(g_ctrlSock) == SOCKET_ERROR)
            return FtpSocketError();
        g_ctrlSock = INVALID_SOCKET;
    }
    return 0;
}

/* 0x402b80 */
int Ftp_Shutdown(void)
{
    if (Ftp_Close())
        return FtpSocketError();
    g_ftpInit = 0;
    if (WSACleanup())
        return FtpSocketError();
    return 0;
}

/* 0x402bb0: closes the data port and the data connection */
static void FtpCloseData(void)
{
    struct linger lin;

    lin.l_onoff = 1;
    lin.l_linger = 0;
    if (g_listenSock != INVALID_SOCKET) {
        setsockopt(g_listenSock, SOL_SOCKET, SO_LINGER, (char *)&lin, sizeof(lin));
        closesocket(g_listenSock);
    }
    if (g_dataSock != INVALID_SOCKET) {
        setsockopt(g_dataSock, SOL_SOCKET, SO_LINGER, (char *)&lin, sizeof(lin));
        closesocket(g_dataSock);
    }
    g_listenSock = INVALID_SOCKET;
    g_dataSock = INVALID_SOCKET;
    g_listMode = 0;
}

/* 0x402c40: CWD dir, then NLST into g_listBuf */
int Ftp_List(HWND hwnd, char *dir)
{
    struct sockaddr_in addr;
    char port[16];
    char cmd[128];
    int r;

    if (g_ctrlSock == INVALID_SOCKET) {
        sprintf(g_ftpError, "FTP_ERR: Cannot invoke FTP commands until connected.");
        FtpLogError();
        return 4;
    }
    strcpy(cmd, "CWD ");
    strcat(cmd, dir);
    strcat(cmd, "\r\n");
    r = FtpCommand(hwnd, cmd);
    if (r)
        return r;
    if (g_listenSock != INVALID_SOCKET) {
        sprintf(g_ftpError, "FTP_ERR: Cannot invoke another file transfer until current transfer is complete.");
        FtpLogError();
        return 0x80000005;
    }
    g_port++;
    if (g_port >= FTP_PORT_END)
        g_port = FTP_PORT_FIRST;
    sprintf(port, "%d,%d\r\n", (g_port >> 8) & 0xff, g_port & 0xff);
    g_listenSock = socket(AF_INET, SOCK_STREAM, 0);
    if (g_listenSock == INVALID_SOCKET)
        return FtpSocketError();
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(g_port);
    if (bind(g_listenSock, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR)
        return FtpSocketError();
    if (WSAAsyncSelect(g_listenSock, hwnd, WM_FTP_SOCKET, FD_READ | FD_ACCEPT | FD_CLOSE) == SOCKET_ERROR)
        return FtpSocketError();
    if (listen(g_listenSock, 5) == SOCKET_ERROR)
        return FtpSocketError();
    strcpy(cmd, "TYPE A\r\n");
    r = FtpCommand(hwnd, cmd);
    if (r) {
        FtpCloseData();
        return r;
    }
    strcpy(cmd, g_portCmd);
    strcat(cmd, port);
    r = FtpCommand(hwnd, cmd);
    if (r) {
        FtpCloseData();
        return r;
    }
    g_listMode = 1;
    strcpy(cmd, "NLST\r\n");
    r = FtpCommand(hwnd, cmd);
    if (r) {
        FtpCloseData();
        return r;
    }
    return 0;
}

/* 0x402f40: RETR remote into local, a new file of the given size */
int Ftp_Get(HWND hwnd, char *remote, char *local, long size, int unused)
{
    struct sockaddr_in addr;
    char port[16];
    char cmd[128];
    int fd;
    int r;

    if (g_ctrlSock == INVALID_SOCKET) {
        sprintf(g_ftpError, "FTP_ERR: Cannot invoke FTP commands until connected.");
        FtpLogError();
        return 0x80000004;
    }
    if (g_listenSock != INVALID_SOCKET) {
        sprintf(g_ftpError, "FTP_ERR: Cannot invoke another file transfer until current transfer is complete.");
        FtpLogError();
        return 0x80000005;
    }
    if (strlen(local) > MAX_PATH) {
        sprintf(g_ftpError, "FTP_ERR: File name %s too long.", local);
        FtpLogError();
        FtpCloseData();
        return 6;
    }
    strcpy(g_localFile, local);
    if (_access(local, 0) == 0 && remove(local)) {
        sprintf(g_ftpError, "FTP_ERR: Error deleting %s", local);
        FtpLogError();
        return 0x80000007;
    }
    fd = _creat(local, _S_IREAD | _S_IWRITE);
    if (fd == -1) {
        sprintf(g_ftpError, "FTP_ERR: Error creating %s", local);
        FtpLogError();
        return 0x80000007;
    }
    if (_chsize(fd, size)) {
        sprintf(g_ftpError, "FTP_ERR: Error setting %s to size of %d bytes", local, size);
        FtpLogError();
        return 0x80000007;
    }
    if (_close(fd)) {
        sprintf(g_ftpError, "FTP_ERR: Error closing file %s.", local);
        FtpLogError();
        return 0x80000007;
    }
    g_port++;
    if (g_port >= FTP_PORT_END)
        g_port = FTP_PORT_FIRST;
    sprintf(port, "%d,%d\r\n", (g_port >> 8) & 0xff, g_port & 0xff);
    g_listenSock = socket(AF_INET, SOCK_STREAM, 0);
    if (g_listenSock == INVALID_SOCKET)
        return FtpSocketError();
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(g_port);
    if (bind(g_listenSock, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR)
        return FtpSocketError();
    if (WSAAsyncSelect(g_listenSock, hwnd, WM_FTP_SOCKET, FD_READ | FD_ACCEPT | FD_CLOSE) == SOCKET_ERROR)
        return FtpSocketError();
    if (listen(g_listenSock, 5) == SOCKET_ERROR)
        return FtpSocketError();
    strcpy(cmd, "TYPE I\r\n");
    r = FtpCommand(hwnd, cmd);
    if (r) {
        FtpCloseData();
        return r;
    }
    strcpy(cmd, g_portCmd);
    strcat(cmd, port);
    r = FtpCommand(hwnd, cmd);
    if (r) {
        FtpCloseData();
        return r;
    }
    strcpy(cmd, "RETR ");
    strcat(cmd, remote);
    strcat(cmd, "\r\n");
    r = FtpCommand(hwnd, cmd);
    if (r) {
        FtpCloseData();
        return r;
    }
    return 0;
}

/* 0x403320: stops the transfer after an error */
static void FtpAbort(HWND hwnd)
{
    if (g_listenSock != INVALID_SOCKET || g_dataSock != INVALID_SOCKET) {
        FtpCloseData();
        PostMessage(hwnd, WM_FTP_STATUS, FTP_STATE, FTP_FAILED);
        FtpLogError();
    }
}

/* 0x403360 */
void Ftp_EndTransfer(HWND hwnd)
{
    if (g_listenSock != INVALID_SOCKET || g_dataSock != INVALID_SOCKET)
        FtpCloseData();
}

/* 0x403380: the data connection has closed; sets the size of the file */
static void FtpTransferDone(HWND hwnd)
{
    int fd;
    FILE *fp;

    if (g_ftpLog) {
        fp = fopen(FTP_LOGFILE, "a+");
        if (fp == NULL) {
            g_ftpLog = 0;
        } else {
            sprintf(g_logLine, "Waiting for ftp server final disposition\n");
            if (fwrite(g_logLine, 1, strlen(g_logLine), fp) != strlen(g_logLine))
                g_ftpLog = 0;
        }
        if (fclose(fp))
            g_ftpLog = 0;
        FtpTrimLog();
    }
    FtpGetResponse(hwnd);
    closesocket(g_listenSock);
    g_listenSock = INVALID_SOCKET;
    closesocket(g_dataSock);
    g_dataSock = INVALID_SOCKET;
    if (g_listMode) {
        PostMessage(hwnd, WM_FTP_STATUS, FTP_STATE, FTP_DONE);
        g_listMode = 0;
        return;
    }
    fd = _open(g_localFile, _O_RDWR | _O_BINARY);
    if (fd == -1) {
        sprintf(g_ftpError, "FTP_ERR: Error opening %s.", g_localFile);
        FtpAbort(hwnd);
        return;
    }
    if (_filelength(fd) > g_fileOffset && _chsize(fd, g_fileOffset)) {
        sprintf(g_ftpError, "FTP_ERR: Error truncating %s to %d bytes.", g_localFile, g_fileOffset);
        FtpAbort(hwnd);
        return;
    }
    if (_close(fd)) {
        sprintf(g_ftpError, "FTP_ERR: Error closing %s.", g_localFile);
        FtpAbort(hwnd);
        return;
    }
    PostMessage(hwnd, WM_FTP_STATUS, FTP_STATE, FTP_DONE);
}

/* 0x403520: an event of the data connection */
static void FtpOnData(HWND hwnd, SOCKET s, LPARAM lParam)
{
    FILE *fp;
    u_long avail;
    int n;

    if ((WSAGETSELECTEVENT(lParam) & FD_READ) == FD_READ) {
        if (WSAGETSELECTERROR(lParam)) {
            FtpWinsockError(WSAGETSELECTERROR(lParam));
            FtpAbort(hwnd);
        } else {
            n = recv(s, g_dataBuf, sizeof(g_dataBuf), 0);
            if (n == SOCKET_ERROR) {
                FtpSocketError();
                FtpAbort(hwnd);
            } else if (g_listMode) {
                memcpy(g_listBuf + g_listLen, g_dataBuf, n);
                g_listLen += n;
            } else {
                fp = fopen(g_localFile, "r+b");
                if (fp == NULL) {
                    sprintf(g_ftpError, "FTP_ERR: Error opening %s for update: %s (Size=%d)",
                            g_localFile, strerror(errno), n);
                    FtpAbort(hwnd);
                } else {
                    if (fseek(fp, g_fileOffset, SEEK_SET)) {
                        sprintf(g_ftpError, "FTP_ERR: Error seeking within %s for update.", g_localFile);
                        fclose(fp);
                        FtpAbort(hwnd);
                    }
                    if ((int)fwrite(g_dataBuf, 1, n, fp) != n) {
                        sprintf(g_ftpError, "FTP_ERR: Error writing to %s for update.", g_localFile);
                        fclose(fp);
                        FtpAbort(hwnd);
                    }
                    if (fclose(fp)) {
                        sprintf(g_ftpError, "FTP_ERR: Error closing %s after update.", g_localFile);
                        FtpAbort(hwnd);
                    }
                }
                g_fileOffset += n;
                PostMessage(hwnd, WM_FTP_STATUS, FTP_BYTES, g_fileOffset);
            }
        }
    }
    if ((WSAGETSELECTEVENT(lParam) & FD_CLOSE) == FD_CLOSE) {
        if (g_ftpLog) {
            fp = fopen(FTP_LOGFILE, "a+");
            if (fp == NULL) {
                g_ftpLog = 0;
            } else {
                sprintf(g_logLine, "ftp server data connection closed\n");
                if (fwrite(g_logLine, 1, strlen(g_logLine), fp) != strlen(g_logLine))
                    g_ftpLog = 0;
            }
            if (fclose(fp))
                g_ftpLog = 0;
            FtpTrimLog();
        }
        if (WSAGETSELECTERROR(lParam)) {
            FtpWinsockError(WSAGETSELECTERROR(lParam));
            FtpAbort(hwnd);
            return;
        }
        ioctlsocket(s, FIONREAD, &avail);
        if (avail == 0) {
            FtpTransferDone(hwnd);
            return;
        }
        PostMessage(hwnd, WM_FTP_SOCKET, s, FD_CLOSE);
    }
}

/* 0x4037e0: an event of the control connection */
static void FtpOnControl(HWND hwnd, SOCKET s, LPARAM lParam)
{
    u_long avail;
    int n;

    if ((WSAGETSELECTEVENT(lParam) & FD_READ) == FD_READ) {
        g_respLen = 0;
        g_ctrlError = WSAGETSELECTERROR(lParam);
        if (!g_ctrlError) {
            if (ioctlsocket(s, FIONREAD, &avail))
                avail = 0;
            if (avail) {
                g_ctrlEvent = FD_READ;
                n = recv(s, g_respBuf, sizeof(g_respBuf), 0);
                if (n == SOCKET_ERROR)
                    g_ctrlError = WSAGetLastError();
                else
                    g_respLen += n;
            }
        }
    }
    if ((WSAGETSELECTEVENT(lParam) & FD_CONNECT) == FD_CONNECT) {
        g_ctrlError = WSAGETSELECTERROR(lParam);
        g_ctrlEvent = FD_CONNECT;
    }
}

/* 0x403880: an event of the data port: the server connects */
static void FtpOnListen(HWND hwnd, SOCKET s, LPARAM lParam)
{
    struct sockaddr_in addr;
    FILE *fp;
    int len;
    u_short port;

    if ((WSAGETSELECTEVENT(lParam) & FD_ACCEPT) == FD_ACCEPT) {
        if (WSAGETSELECTERROR(lParam)) {
            FtpWinsockError(WSAGETSELECTERROR(lParam));
            FtpAbort(hwnd);
            return;
        }
        len = sizeof(addr);
        g_dataSock = accept(s, (struct sockaddr *)&addr, &len);
        if (g_dataSock == INVALID_SOCKET) {
            FtpSocketError();
            FtpAbort(hwnd);
        }
        port = addr.sin_port;
        strcpy(g_dataPeer, FtpAddr(addr.sin_addr));
        strcat(g_dataPeer, ":");
        sprintf(g_dataPeer + strlen(g_dataPeer), "%d", port);
        PostMessage(hwnd, WM_FTP_STATUS, FTP_DATA, (LPARAM)g_dataPeer);
        if (g_listMode)
            g_listLen = 0;
        else
            g_fileOffset = 0;
        if (g_ftpLog) {
            fp = fopen(FTP_LOGFILE, "a+");
            if (fp == NULL) {
                g_ftpLog = 0;
            } else {
                sprintf(g_logLine, "Received ftp server data connection from %s\n", g_dataPeer);
                if (fwrite(g_logLine, 1, strlen(g_logLine), fp) != strlen(g_logLine))
                    g_ftpLog = 0;
            }
            if (fclose(fp))
                g_ftpLog = 0;
            FtpTrimLog();
        }
    }
}

/* 0x403a50: the window procedure gives each WM_FTP_SOCKET message here */
void Ftp_OnSocket(HWND hwnd, SOCKET s, LPARAM lParam)
{
    if (s == g_ctrlSock)
        FtpOnControl(hwnd, s, lParam);
    else if (s == g_dataSock)
        FtpOnData(hwnd, s, lParam);
    else if (s == g_listenSock)
        FtpOnListen(hwnd, s, lParam);
}
