/* xnhttp.c -- NovaLogic's xn library: an HTTP/1.0 client. A worker thread
 * (xnthread) gets the asset; xnhttp_Poll gives the events to the caller's
 * callback in the caller's thread. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xn.h"

/* a place for a breakpoint: an empty statement, but the inline assembly
 * gives the function a frame pointer (retail) */
#define XN_BREAK() __asm nop

/* 0x1001f2e0: the default of the URL options of xnhttp_Create */
static const char *xnhttp_szEmpty = g_xnEmpty;

/* 0x1000e3b0: splits a URL in its site, its file name and its parameters */
int xnhttp_ParseUrl(const char *url, char *site, char *file, char *param)
{
    char buf[1024];
    char save;
    char *slash, *q, *p;
    OFSTRUCT of;
    int dots;
    unsigned long addr;

    *site = 0;
    *file = 0;
    *param = 0;
    strcpy(buf, url);
    if (_strnicmp(buf, "file://", 7) == 0) {
        strcpy(file, buf + 7);
        return 1;
    }
    if (_strnicmp(buf, "http://", 7) == 0) {
        strcpy(site, buf + 7);
        slash = strchr(site, '/');
        if (slash == NULL)
            return 1;
        strcpy(file, slash + 1);
        *slash = 0;
        q = strchr(file, '?');
        if (q == NULL)
            return 1;
    } else {
        if (OpenFile(buf, &of, OF_EXIST) != HFILE_ERROR) {
            strcpy(file, buf);
            return 1;
        }
        slash = strchr(buf, '/');
        if (slash != NULL) {
            save = *slash;
            *slash = 0;
        }
        dots = 0;
        for (p = buf; *p; p++)
            if (*p == '.')
                dots++;
        addr = xntcp_Resolve(buf, 1);
        if (dots >= 1 && addr != INADDR_NONE) {
            strcpy(site, buf);
            if (slash != NULL)
                strcpy(file, slash + 1);
        } else {
            *site = g_xnEmpty[0];
            if (slash != NULL)
                *slash = save;
            strcpy(file, buf);
        }
        q = strchr(file, '?');
        if (q == NULL)
            return 1;
    }
    *q = 0;
    strcpy(param, q + 1);
    return 1;
}

/* 0x1000e600: the request (the request line, the headers, and the
 * parameters of a POST) */
int xnhttp_BuildRequest(XNHTTP *h, char *out, int size)
{
    char tmp[4096];
    XNCOOKIEJAR *jar;
    XNCOOKIE *c;
    XNHTTPPARAM *p;

    if (h == NULL)
        return -1;
    jar = h->cookies;
    if (out == NULL)
        return -1;
    if (size < 1)
        return -1;
    if (h->file == NULL)
        return -1;
    if (h->site == NULL)
        return -1;
    *out = 0;
    if (h->method == XNHTTP_GET) {
        sprintf(tmp, "GET");
        if (!xnstr_Cat(out, tmp, size))
            return -1;
    } else if (h->method == XNHTTP_POST) {
        sprintf(tmp, "POST");
        if (!xnstr_Cat(out, tmp, size))
            return -1;
    } else
        return -1;
    sprintf(tmp, " /%s", h->file);
    if (!xnstr_Cat(out, tmp, size))
        return -1;
    if (h->param != NULL && *h->param) {
        sprintf(tmp, "?%s", h->param);
        if (!xnstr_Cat(out, tmp, size))
            return -1;
    }
    sprintf(tmp, " HTTP/1.0\r\n");
    if (!xnstr_Cat(out, tmp, size))
        return -1;
    sprintf(tmp, "Host: %s\r\n", h->site);
    if (!xnstr_Cat(out, tmp, size))
        return -1;
    if (jar != NULL) {
        xnmutex_Lock(jar->mutex);
        for (c = jar->first; c != NULL; c = c->next) {
            sprintf(tmp, "Cookie: %s=%s;\r\n", c->name, c->value);
            if (!xnstr_Cat(out, tmp, size))
                return -1;
        }
        xnmutex_Unlock(jar->mutex);
    }
    sprintf(tmp, "\r\n");
    if (!xnstr_Cat(out, tmp, size))
        return -1;
    if (h->method == XNHTTP_POST) {
        for (p = h->params; p != NULL; p = p->next) {
            sprintf(tmp, "%s=%s", p->name, p->value);
            if (!xnstr_Cat(out, tmp, size))
                return -1;
            if (p->next != NULL) {
                sprintf(tmp, "&");
                if (!xnstr_Cat(out, tmp, size))
                    return -1;
            }
        }
        sprintf(tmp, "\r\n");
        if (!xnstr_Cat(out, tmp, size))
            return -1;
    }
    return 0;
}

/* 0x1000e880: sends the request (512 bytes at a time) */
int xnhttp_Send(XNHTTP *h, const char *req)
{
    char num[512];
    char msg[512];
    int left, sent, n, r;
    const char *p;
    XNTHREAD *t;

    p = req;
    left = strlen(req);
    t = h->thread;
    sent = 0;
    p = req;
    while (!t->stop) {
        if (left <= 0) {
            if (sent == 1)
                sprintf(msg, "Send %s byte.",
                        xnstr_FormatNumber(num, sizeof(num), sent));
            else
                sprintf(msg, "Send %s bytes.",
                        xnstr_FormatNumber(num, sizeof(num), sent));
            xnhttp_SetMessage(h, msg);
            return 0;
        }
        n = left;
        if (n > 512)
            n = 512;
        r = xntcp_Send(h->tcp, p, n);
        if (r < 0) {
            h->state = -1;
            t->stop = 1;
            sprintf(msg, "send() returned \"%s\".", g_xnError);
            xnhttp_SetMessage(h, msg);
            h->error = 1;
            return -1;
        }
        if (r > 0)
            Sleep(1);
        else {
            p += n;
            left -= n;
            sent += n;
            h->state = 2;
        }
    }
    return -1;
}

/* 0x1000e9e0: reads the reply into the receive buffer until the server
 * closes the connection */
int xnhttp_Receive(XNHTTP *h, char *buf, int size)
{
    char num2[512];
    char err[512];
    char num[512];
    char msg[512];
    DWORD last;
    XNTHREAD *t;
    int len;
    int total, r, need, n;
    DWORD now;

    total = 0;
    t = h->thread;
    h->length = 0;
    last = GetTickCount();
    while (!t->stop) {
        if (h->callback != NULL)
            h->callback(h, 8, NULL, 0);
        len = size;
        r = xntcp_Recv(h->tcp, buf, &len);
        if (r < 0) {
            h->state = -1;
            t->stop = 1;
            xntcp_SetError();
            sprintf(err, "recv() returned \"%s\".", g_xnError);
            xnhttp_SetMessage(h, err);
            h->error = 1;
            return -1;
        }
        if (r > 0) {
            Sleep(1);
            continue;
        }
        if (len == 0) {
            n = h->length;
            if (n != h->bufferSize && xnhttp_SetBuffer(h, n) < 0) {
                h->state = -1;
                t->stop = 1;
                sprintf(err, "Unable to allocate %s bytes for buffer.",
                        xnstr_FormatNumber(num, sizeof(num), n));
                xnhttp_SetMessage(h, err);
                h->error = 1;
                return -1;
            }
            if (h->buffer != NULL)
                h->buffer[h->length] = 0;
            if (h->hd.contentLength != 0)
                sprintf(msg, "%ld%% (%s bytes [%ldK]) of %s bytes [%ldK] received.",
                        total * 100 / h->hd.contentLength,
                        xnstr_FormatNumber(num, sizeof(num), total),
                        (total + 1023) >> 10,
                        xnstr_FormatNumber(num2, sizeof(num2),
                                           h->hd.contentLength),
                        (h->hd.contentLength + 1023) >> 10);
            else if (total == 1)
                sprintf(msg, "%s byte received.",
                        xnstr_FormatNumber(num, sizeof(num), total));
            else
                sprintf(msg, "%s bytes [%ldK] received.",
                        xnstr_FormatNumber(num, sizeof(num), total),
                        (total + 1023) >> 10);
            xnhttp_SetMessage(h, msg);
            return 0;
        }
        need = h->length + len;
        h->state = 4;
        if (h->bufferSize < need) {
            n = h->bufferSize + 0x8000;
            if (n < need)
                n += (unsigned)(need - n + 0x7fff) / 0x8000 * 0x8000;
            if (xnhttp_SetBuffer(h, n) < 0) {
                h->state = -1;
                t->stop = 1;
                sprintf(err, "Unable to allocate %s bytes for buffer.",
                        xnstr_FormatNumber(num, sizeof(num), n));
                xnhttp_SetMessage(h, err);
                h->error = 1;
                return -1;
            }
        }
        memcpy(h->buffer + h->length, buf, len);
        h->length += len;
        total += len;
        now = GetTickCount();
        if (now - last > 50 && h->buffer != NULL) {
            h->buffer[h->length] = 0;
            if (xnhttp_SplitHeader(h)) {
                h->buffer[h->length] = 0;
                total += 4 - h->headerLength;
            }
            xnhttp_SetProgress(h);
            last = now;
            if (h->hd.contentLength != 0)
                sprintf(msg, "%ld%% (%s bytes [%ldK]) of %s bytes [%ldK] received.",
                        total * 100 / h->hd.contentLength,
                        xnstr_FormatNumber(num, sizeof(num), total),
                        (total + 1023) >> 10,
                        xnstr_FormatNumber(num2, sizeof(num2),
                                           h->hd.contentLength),
                        (h->hd.contentLength + 1023) >> 10);
            else if (total == 1)
                sprintf(msg, "%s byte received.",
                        xnstr_FormatNumber(num, sizeof(num), total));
            else
                sprintf(msg, "%s bytes [%ldK] received.",
                        xnstr_FormatNumber(num, sizeof(num), total),
                        (total + 1023) >> 10);
            xnhttp_SetMessage(h, msg);
        }
    }
    return -1;
}

/* The task of the worker thread: gets the asset (a local file, or an HTTP
 * request and its reply) into the receive buffer. buf (size bytes) holds the
 * request and the data of each recv(). */
/* 0x1000ee20 */
void xnhttp_GetAsset(XNHTTP *h, char *buf, int size)
{
    XNFILE *f;
    XNTHREAD *t;
    char time[64];
    char msg[512];
    XNTCPOPT opts[32];
    char site[512];
    char file[512];
    char param[512];
    char num[512];
    char name[512];
    int r;
    unsigned long addr;
    unsigned long ms, sec, min, days, el;
    XNLOG *log;

    if (g_xnet == NULL)
        return;
    if (h->state == -1 || h->state == 5)
        return;
    t = h->thread;
    if (t->stop)
        return;
    h->start = GetTickCount();
    sprintf(msg, "Looking up URL \"%s\"", h->url);
    xnhttp_SetMessage(h, msg);
    if (!xnhttp_ParseUrl(h->url, site, file, param)) {
        h->state = -1;
        t->stop = 1;
        sprintf(msg, "Unable to parse URL \"%s\"", h->url);
        xnhttp_SetMessage(h, msg);
        h->error = 1;
        return;
    }
    if (t->stop)
        return;
    if (xnhttp_SetOption(h, XNHTTP_SITE, site) < 0) {
        h->state = -1;
        t->stop = 1;
        sprintf(msg, "Unable to set site var to \"%s\"", site);
        xnhttp_SetMessage(h, msg);
        h->error = 1;
        return;
    }
    if (xnhttp_SetOption(h, XNHTTP_FILE, file) < 0) {
        h->state = -1;
        t->stop = 1;
        sprintf(msg, "Unable to set filename var to \"%s\"", file);
        xnhttp_SetMessage(h, msg);
        h->error = 1;
        return;
    }
    if (xnhttp_SetOption(h, XNHTTP_PARAM, param) < 0) {
        h->state = -1;
        t->stop = 1;
        sprintf(msg, "Unable to set param string var to \"%s\"", param);
        xnhttp_SetMessage(h, msg);
        h->error = 1;
        return;
    }
    if (t->stop)
        return;
    if (*h->site == 0) {
        /* a local file */
        int fsize;
        char *p;
        int left;

        sprintf(msg, "Loading \"%s\"", h->file);
        xnhttp_SetMessage(h, msg);
        f = xnfile_Open(g_xnet->pool, h->file, XNFILE_READ | XNFILE_SHARE, 0);
        if (f == NULL) {
            h->state = -1;
            t->stop = 1;
            sprintf(msg, "Unable to open file \"%s\".", file);
            xnhttp_SetMessage(h, msg);
            h->error = 1;
            return;
        }
        fsize = f->size;
        buf = (char *)xnmem_Allocate(g_xnet->pool, fsize + 1, XNMEM_ZERO,
                                      "XNFILE buffer");
        if (buf == NULL) {
            xnfile_Close(f);
            h->state = -1;
            t->stop = 1;
            sprintf(msg, "Unable to allocate memory for file \"%s\".", file);
            xnhttp_SetMessage(h, msg);
            h->error = 1;
            return;
        }
        left = fsize;
        p = buf;
        if (t->stop)
            return;
        while (1) {
            if (left == 0)
                break;
            size = left;
            if (size > 512)
                size = 512;
            r = xnfile_Read(f, p, size);
            if (r != size) {
                xnmem_Free(buf);
                xnfile_Close(f);
                h->state = -1;
                t->stop = 1;
                sprintf(msg, "Unable to read from file \"%s\".", file);
                xnhttp_SetMessage(h, msg);
                h->error = 1;
                return;
            }
            p += r;
            left -= r;
            Sleep(1);
            if (t->stop)
                return;
        }
        xnfile_Close(f);
        buf[fsize] = 0;
        if (t->stop)
            return;
        if (xnhttp_SetBuffer(h, fsize) < 0) {
            h->state = -1;
            t->stop = 1;
            sprintf(msg, "Unabled to set buffer size to %s bytes.",
                    xnstr_FormatNumber(num, sizeof(num), fsize));
            xnhttp_SetMessage(h, msg);
            xnmem_Free(buf);
            h->error = 1;
            return;
        }
        memcpy(h->buffer, buf, fsize);
        h->length = fsize;
        xnmem_Free(buf);
        h->state = 5;
        t->stop = 1;
    } else {
        /* HTTP */
        h->state = 1;
        sprintf(msg, "Contacting \"%s\"", h->site);
        xnhttp_SetMessage(h, msg);
        if (t->stop)
            return;
        opts[0].type = 1;
        opts[0].value = 0;
        opts[1].type = 0;
        h->tcp = xntcp_Create(opts);
        if (h->tcp == NULL) {
            h->state = -1;
            t->stop = 1;
            sprintf(msg, "xntcp_Create() failed.");
            xnhttp_SetMessage(h, msg);
            h->error = 1;
            return;
        }
        sprintf(msg, "Looking up site \"%s\"", site);
        xnhttp_SetMessage(h, msg);
        if (t->stop)
            return;
        addr = xntcp_Resolve(h->site, 1);
        if (t->stop)
            return;
        sprintf(msg, "Connecting to \"%s\"", site);
        xnhttp_SetMessage(h, msg);
        if (t->stop)
            return;
        while (1) {
            r = xntcp_Connect(h->tcp, addr, 80);
            if (r < 0) {
                h->state = -1;
                t->stop = 1;
                sprintf(msg, "connect() returned \"%s\".", g_xnError);
                xnhttp_SetMessage(h, msg);
                xntcp_Destroy(h->tcp);
                h->tcp = NULL;
                h->error = 1;
                return;
            }
            if (r <= 0)
                break;
            if (t->stop)
                return;
        }
        if (t->stop) {
            h->error = 1;
            return;
        }
        sprintf(msg, "Connected to \"%s\"", site);
        xnhttp_SetMessage(h, msg);
        r = xnhttp_BuildRequest(h, buf, size);
        if (h->method == XNHTTP_POST)
            XN_BREAK();
        if (r < 0) {
            sprintf(msg, "Page request buffer is too small.");
            xnhttp_SetMessage(h, msg);
            xntcp_Destroy(h->tcp);
            h->tcp = NULL;
            return;
        }
        log = h->log;
        if (log != NULL && (log->flags & XNLOG_ON)) {
            xnlog_Write(log, "------------------");
            xnlog_Write(log, "Sending:");
            xnlog_Write(log, "------------------");
            xnlog_Write(log, buf);
            xnlog_Write(log, g_xnEmpty);
        }
        r = xnhttp_Send(h, buf);
        if (t->stop)
            return;
        if (r < 0) {
            xntcp_Destroy(h->tcp);
            h->tcp = NULL;
            return;
        }
        h->state = 3;
        if (t->stop)
            return;
        sprintf(msg, "Waiting for reply from \"%s\"", site);
        xnhttp_SetMessage(h, msg);
        r = xnhttp_Receive(h, buf, size);
        if (t->stop)
            return;
        if (r < 0) {
            xntcp_Destroy(h->tcp);
            h->tcp = NULL;
            return;
        }
        xntcp_Destroy(h->tcp);
        h->tcp = NULL;
        h->state = 5;
        t->stop = 1;
        log = h->log;
        if (log != NULL && (log->flags & XNLOG_ON)) {
            xnlog_Write(log, "------------------");
            xnlog_Write(log, "Retrieved:");
            xnlog_Write(log, "------------------");
            xnlog_Write(log, h->buffer);
            xnlog_Write(log, g_xnEmpty);
        }
        xnhttp_SplitHeader(h);
    }
    /* the time that the get took. (retail: "days" is the hours modulo 24,
     * and it also gives the hours field) */
    el = GetTickCount() - h->start;
    h->elapsed = el;
    time[0] = 0;
    ms = (long)el % 1000;
    el = (long)el / 1000;
    sec = (long)el % 60;
    el = (long)el / 60;
    min = (long)el % 60;
    el = (long)el / 60;
    days = (long)el % 24;
    if ((long)days > 1)
        sprintf(msg, "%ld days ", days);
    else if ((long)days > 0)
        sprintf(msg, "%ld day ", days);
    else
        msg[0] = 0;
    strcat(time, msg);
    if ((long)days > 1)
        sprintf(msg, "%2.2ld:", days);
    else
        msg[0] = 0;
    strcat(time, msg);
    sprintf(msg, "%2.2ld:", min);
    strcat(time, msg);
    sprintf(msg, "%2.2ld:", sec);
    strcat(time, msg);
    sprintf(msg, "%3.3ld", ms);
    strcat(time, msg);
    sprintf(msg, "Done (%s bytes [%ldK]) %s",
            xnstr_FormatNumber(num, sizeof(num), h->length),
            (h->length + 1023) >> 10, time);
    xnhttp_SetMessage(h, msg);
    if (h->cache) {
        if (++h->cacheCount == 0)
            h->cacheCount = 1;
        if (!xndir_Exists("cache"))
            xndir_Create("cache");
        sprintf(name, "cache\\%8.8lx.bin", h->cacheCount);
        xnfile_Save(name, h->buffer, h->bufferSize);
    }
    xnhttp_SetDone(h);
}

/* 0x1000f8a0: the text of the status, for the callback */
void xnhttp_SetMessage(XNHTTP *h, const char *text)
{
    if (h == NULL)
        return;
    xnmutex_Lock(h->mutex);
    if (text == NULL)
        h->message[0] = 0;
    else
        xnstr_Copy(h->message, text, sizeof(h->message));
    h->events |= XNHTTP_EV_MESSAGE;
    xnmutex_Unlock(h->mutex);
}

/* 0x1000f8f0 */
void xnhttp_SetProgress(XNHTTP *h)
{
    if (h == NULL)
        return;
    xnmutex_Lock(h->mutex);
    h->events |= XNHTTP_EV_PROGRESS;
    xnmutex_Unlock(h->mutex);
}

/* 0x1000f920 */
void xnhttp_SetHeaderDone(XNHTTP *h)
{
    if (h == NULL)
        return;
    xnmutex_Lock(h->mutex);
    h->events |= XNHTTP_EV_HEADER;
    xnmutex_Unlock(h->mutex);
}

/* 0x1000f950 */
void xnhttp_SetDone(XNHTTP *h)
{
    if (h == NULL)
        return;
    xnmutex_Lock(h->mutex);
    h->events = (h->events & ~XNHTTP_EV_PROGRESS) | XNHTTP_EV_DONE;
    xnmutex_Unlock(h->mutex);
}

/* 0x1000f980: starts to get url (method: XNHTTP_GET or XNHTTP_POST) */
int xnhttp_Get(XNHTTP *h, const char *url, int method)
{
    char msg[512];

    if (h == NULL)
        return -1;
    if (method < 0)
        return -1;
    if (method > 2)
        return -1;
    if (method == 0)
        return -1;
    if (xnhttp_Run(h, 0) < 0)
        return -1;
    h->method = method;
    h->headerDone = 0;
    if (xnhttp_SetOption(h, XNHTTP_URL, url) < 0)
        return -1;
    if (xnhttp_SetOption(h, XNHTTP_SITE, g_xnEmpty) < 0)
        return -1;
    if (xnhttp_SetOption(h, XNHTTP_FILE, g_xnEmpty) < 0)
        return -1;
    if (xnhttp_SetOption(h, XNHTTP_PARAM, g_xnEmpty) < 0)
        return -1;
    h->message[0] = 0;
    h->events = 0;
    h->state = 0;
    h->error = 0;
    xnhttp_SetHeader(h, NULL, 0);
    if (h->callback != NULL)
        h->callback(h, 1, NULL, 0);
    if (xnhttp_Run(h, 1) < 0) {
        if (h->callback != NULL)
            h->callback(h, 6, NULL, 0);
        return -1;
    }
    if (h->callback != NULL) {
        sprintf(msg, "Getting \"");
        xnstr_Cat(msg, url, sizeof(msg));
        xnstr_Cat(msg, "\"", sizeof(msg));
        h->callback(h, 2, msg, strlen(msg) + 1);
    }
    return 0;
}

/* 0x1000fb40 */
void xnhttp_Cancel(XNHTTP *h)
{
    char msg[512];

    if (h == NULL)
        return;
    xnhttp_Run(h, 0);
    if (h->state == -1 || h->state == 5)
        return;
    if (h->callback != NULL)
        h->callback(h, 6, NULL, 0);
    sprintf(msg, "Canceled.");
    h->state = -1;
    xnhttp_SetMessage(h, msg);
}

/* 0x1000fbb0: the task of the worker thread */
int xnhttp_Task(void *arg)
{
    XNHTTP *h = (XNHTTP *)arg;
    char buf[8192];

    xnmutex_Lock(h->mutex);
    xnmutex_Unlock(h->mutex);
    Sleep(1);
    xnhttp_GetAsset(h, buf, sizeof(buf));
    xnmutex_Lock(h->mutex);
    xnmutex_Unlock(h->mutex);
    return 0;
}

/* 0x1000fc10: when the buffer holds the whole header, moves it out of the
 * buffer and parses it */
int xnhttp_SplitHeader(XNHTTP *h)
{
    char *end;
    int n, left;

    if (h == NULL)
        return 0;
    if (h->headerDone)
        return 0;
    if (h->header != NULL)
        return 0;
    if (h->buffer == NULL)
        return 0;
    if (h->bufferSize < 5)
        return 0;
    if (!xnstr_MatchNoCase(h->buffer, "HTTP/", 0))
        return 0;
    end = strstr(h->buffer, "\r\n\r\n");
    if (end == NULL)
        return 0;
    n = end - h->buffer;
    if (n == 0)
        return 0;
    if (xnhttp_SetHeader(h, h->buffer, n) < 0)
        return 0;
    left = h->length - n - 4;
    h->headerDone = 1;
    if (left != 0)
        xnmem_Copy(h->buffer, h->buffer + n + 4, left);
    h->length = left;
    h->buffer[left] = 0;
    xnhttp_ParseHeader(h);
    xnhttp_SetHeaderDone(h);
    return 1;
}

/* 0x1000fcf0: reads the fields of the header */
void xnhttp_ParseHeader(XNHTTP *h)
{
    const char *p;
    char word[512];
    char name[512];
    char line[8192];
    char value[4096];
    const char *rest;
    char *q;
    int n;
    XNCOOKIEJAR *jar;

    if (g_xnet == NULL)
        return;
    xnhttp_ClearHeader(&h->hd);
    if (!h->headerDone)
        return;
    p = h->header;
    if (p == NULL)
        return;
    if (xnstr_GetLine(p, &p, line, sizeof(line) - 1) < 0)
        return;
    rest = line;
    if (!xnstr_MatchNoCase(line, "HTTP/", &rest))
        return;
    h->hd.flags |= 1;
    q = word;
    while (*rest && *rest != ' ')
        *q++ = *rest++;
    *q = 0;
    if (*rest)
        rest++;
    h->hd.version = (float)atof(word);
    q = word;
    while (*rest && *rest != ' ')
        *q++ = *rest++;
    *q = 0;
    if (*rest)
        rest++;
    h->hd.status = atoi(word);
    xnmem_SetString(g_xnet->pool, &h->hd.statusText, "_XNHTTPHEADER getstring",
                    rest);
    while (xnstr_GetLine(p, &p, line, sizeof(line) - 1) >= 0) {
        if (line[0] == 0)
            continue;
        rest = line;
        if (xnstr_MatchNoCase(line, "Date: ", &rest))
            xnmem_SetString(g_xnet->pool, &h->hd.date,
                            "_XNHTTPHEADER datestring", rest);
        else if (xnstr_MatchNoCase(line, "Server: ", &rest))
            xnmem_SetString(g_xnet->pool, &h->hd.server,
                            "_XNHTTPHEADER serverstring", rest);
        else if (xnstr_MatchNoCase(line, "MIME-Version: ", &rest))
            h->hd.mimeVersion = (float)atof(rest);
        else if (xnstr_MatchNoCase(line, "Content-Location: ", &rest)
                 || xnstr_MatchNoCase(line, "Location: ", &rest))
            xnmem_SetString(g_xnet->pool, &h->hd.location,
                            "_XNHTTPHEADER contentlocationstring", rest);
        else if (xnstr_MatchNoCase(line, "Last-Modified: ", &rest))
            xnmem_SetString(g_xnet->pool, &h->hd.lastModified,
                            "_XNHTTPHEADER lastmodifiedstring", rest);
        else if (xnstr_MatchNoCase(line, "Expires: ", &rest))
            xnmem_SetString(g_xnet->pool, &h->hd.expires,
                            "_XNHTTPHEADER expiresstring", rest);
        else if (xnstr_MatchNoCase(line, "ETag: ", &rest)) {
            xnstr_Unquote((char *)rest);
            xnmem_SetString(g_xnet->pool, &h->hd.etag,
                            "_XNHTTPHEADER etagstring", rest);
        } else if (xnstr_MatchNoCase(line, "Link: ", &rest))
            xnmem_SetString(g_xnet->pool, &h->hd.link,
                            "_XNHTTPHEADER linkstring", rest);
        else if (xnstr_MatchNoCase(line, "Accept-Ranges: ", &rest)) {
            if (xnstr_MatchNoCase(rest, "bytes", &rest))
                h->hd.acceptRanges = 1;
            else
                h->hd.acceptRanges = 0;
        } else if (xnstr_MatchNoCase(line, "Cache-Control: ", &rest))
            xnmem_SetString(g_xnet->pool, &h->hd.cacheControl,
                            "_XNHTTPHEADER cachecontrolstring", rest);
        else if (xnstr_MatchNoCase(line, "Transfer-Encoding: ", &rest))
            xnmem_SetString(g_xnet->pool, &h->hd.transferEncoding,
                            "_XNHTTPHEADER transferencodingstring", rest);
        else if (xnstr_MatchNoCase(line, "Content-Length: ", &rest))
            h->hd.contentLength = atoi(rest);
        else if (xnstr_MatchNoCase(line, "Connection: ", &rest))
            xnmem_SetString(g_xnet->pool, &h->hd.connection,
                            "_XNHTTPHEADER connectionstring", rest);
        else if (xnstr_MatchNoCase(line, "Keep-Alive: ", &rest))
            xnmem_SetString(g_xnet->pool, &h->hd.keepAlive,
                            "_XNHTTPHEADER keepalivestring", rest);
        else if (xnstr_MatchNoCase(line, "Content-Type: ", &rest)) {
            xnmem_SetString(g_xnet->pool, &h->hd.contentType,
                            "_XNHTTPHEADER contenttypestring", rest);
            if (xnstr_MatchNoCase(rest, "text/html", &rest))
                h->hd.type = 1;
            else if (xnstr_MatchNoCase(rest, "image/gif", &rest))
                h->hd.type = 2;
            else
                h->hd.acceptRanges = 0;   /* retail: not h->hd.type */
        } else if (xnstr_MatchNoCase(line, "Set-Cookie: ", &rest)) {
            jar = h->cookies;
            if (jar != NULL) {
                n = sizeof(name) - 1;
                q = name;
                while (*rest && *rest != '=') {
                    if (n > 0) {
                        *q = *rest;
                        n--;
                        q++;
                    }
                    rest++;
                }
                *q = 0;
                xnstr_Unquote(name);
                if (*rest == '=') {
                    rest++;
                    n = sizeof(value) - 1;
                    q = value;
                    while (*rest && *rest != ';') {
                        if (n > 0) {
                            *q = *rest;
                            n--;
                            q++;
                        }
                        rest++;
                    }
                    *q = 0;
                    xnstr_Unquote(value);
                    if (xncookie_Set(jar, name, value) < 0) {
                        XN_BREAK();
                    } else {
                        XN_BREAK();
                    }
                }
            }
        }
    }
}

/* 0x10010350: frees the strings of the parsed header */
void xnhttp_ClearHeader(XNHTTPHEADER *hd)
{
    hd->flags = 0;
    hd->version = 0;
    hd->status = 0;
    xnmem_SetString(NULL, &hd->statusText, NULL, NULL);
    xnmem_SetString(NULL, &hd->date, NULL, NULL);
    xnmem_SetString(NULL, &hd->server, NULL, NULL);
    hd->mimeVersion = 0;
    xnmem_SetString(NULL, &hd->location, NULL, NULL);
    xnmem_SetString(NULL, &hd->lastModified, NULL, NULL);
    xnmem_SetString(NULL, &hd->expires, NULL, NULL);
    xnmem_SetString(NULL, &hd->etag, NULL, NULL);
    xnmem_SetString(NULL, &hd->link, NULL, NULL);
    hd->acceptRanges = 0;
    xnmem_SetString(NULL, &hd->cacheControl, NULL, NULL);
    xnmem_SetString(NULL, &hd->transferEncoding, NULL, NULL);
    hd->contentLength = 0;
    xnmem_SetString(NULL, &hd->connection, NULL, NULL);
    xnmem_SetString(NULL, &hd->keepAlive, NULL, NULL);
    xnmem_SetString(NULL, &hd->contentType, NULL, NULL);
    hd->type = 0;
}

/* 0x10010420: gives the events to the callback (in the caller's thread) */
void xnhttp_Poll(XNHTTP *h)
{
    XNHTTPCALLBACK cb;
    int e;

    if (h == NULL)
        return;
    xnmutex_Lock(h->mutex);
    if (h->events & XNHTTP_EV_MESSAGE) {
        cb = h->callback;
        h->events &= ~XNHTTP_EV_MESSAGE;
        if (cb != NULL)
            cb(h, 2, h->message, strlen(h->message) + 1);
    }
    if (h->events & XNHTTP_EV_HEADER) {
        h->events &= ~XNHTTP_EV_HEADER;
        if (h->callback != NULL)
            h->callback(h, 4, h->header, h->headerLength);
    }
    if (h->events & XNHTTP_EV_DONE) {
        h->events &= ~(XNHTTP_EV_DONE | XNHTTP_EV_PROGRESS);
        if (h->callback != NULL)
            h->callback(h, 5, h->buffer, h->length);
    } else if (h->events & XNHTTP_EV_PROGRESS) {
        h->events &= ~(XNHTTP_EV_DONE | XNHTTP_EV_PROGRESS);
        if (h->callback != NULL)
            h->callback(h, 3, h->buffer, h->length);
    }
    if (h->error) {
        e = h->error;
        cb = h->callback;
        h->error = 0;
        if (cb != NULL && e == 1)
            cb(h, 7, NULL, 0);
    }
    xnmutex_Unlock(h->mutex);
}

/* 0x10010510 */
XNHTTP *xnhttp_Create(XNHTTPOPT *opts)
{
    void *mutex;
    XNTHREAD *thread;
    XNHTTP *h;
    int opt1;
    XNHTTPCALLBACK callback;
    XNCOOKIEJAR *cookies;
    const char *url, *site, *file, *param;
    XNLOG *log;
    int cache;

    if (g_xnet == NULL)
        return NULL;
    mutex = xnmutex_Create();
    if (mutex == NULL)
        return NULL;
    thread = xnthread_Create(0);
    if (thread == NULL) {
        xnmutex_Destroy(mutex);
        return NULL;
    }
    url = xnhttp_szEmpty;
    site = xnhttp_szEmpty;
    file = xnhttp_szEmpty;
    param = xnhttp_szEmpty;
    log = NULL;
    cache = 0;
    opt1 = 0;
    callback = NULL;
    cookies = NULL;
    if (opts != NULL) {
        /* the list is pairs of ints: a type, then its value */
        int *p = (int *)opts;
        int type;

        type = *p;
        if (type != 0) {
            p++;
            do {
                switch (type) {
                case 1: opt1 = *p; break;
                case 2: callback = (XNHTTPCALLBACK)*p; break;
                case XNHTTP_URL: url = (const char *)*p; break;
                case XNHTTP_SITE: site = (const char *)*p; break;
                case XNHTTP_FILE: file = (const char *)*p; break;
                case XNHTTP_PARAM: param = (const char *)*p; break;
                case 7: cookies = (XNCOOKIEJAR *)*p; break;
                case 8: log = (XNLOG *)*p; break;
                case 9: cache = *p; break;
                default:
                    xnthread_Destroy(thread);
                    xnmutex_Destroy(mutex);
                    return NULL;
                }
                type = p[1];
                p += 2;
            } while (type != 0);
        }
    }
    h = (XNHTTP *)xnmem_Allocate(g_xnet->pool, sizeof(XNHTTP), XNMEM_ZERO,
                                 "_XNHTTP");
    if (h == NULL) {
        xnthread_Destroy(thread);
        xnmutex_Destroy(mutex);
        return NULL;
    }
    h->mutex = mutex;
    h->thread = thread;
    h->events = 0;
    h->opt1 = opt1;
    h->callback = callback;
    h->url = NULL;
    h->site = NULL;
    h->file = NULL;
    h->param = NULL;
    h->method = 0;
    h->cookies = cookies;
    h->log = log;
    h->tcp = NULL;
    h->state = 0;
    h->start = 0;
    h->elapsed = 0;
    h->buffer = NULL;
    h->bufferSize = 0;
    h->length = 0;
    h->header = NULL;
    h->headerLength = 0;
    h->headerDone = 0;
    h->hd.flags = 0;
    h->hd.version = 0;
    h->hd.status = 0;
    h->hd.statusText = NULL;
    h->hd.date = NULL;
    h->hd.server = NULL;
    h->hd.mimeVersion = 0;
    h->hd.location = NULL;
    h->hd.lastModified = NULL;
    h->hd.expires = NULL;
    h->hd.etag = NULL;
    h->hd.link = NULL;
    h->hd.acceptRanges = 0;
    h->hd.cacheControl = NULL;
    h->hd.transferEncoding = NULL;
    h->hd.contentLength = 0;
    h->hd.connection = NULL;
    h->hd.keepAlive = NULL;
    h->hd.contentType = NULL;
    h->hd.type = 0;
    h->message[0] = 0;
    h->cacheCount = 0;
    h->cache = cache;
    if (xnhttp_SetOption(h, XNHTTP_URL, url) < 0) {
        xnhttp_Destroy(h);
        return NULL;
    }
    if (xnhttp_SetOption(h, XNHTTP_SITE, site) < 0) {
        xnhttp_Destroy(h);
        return NULL;
    }
    if (xnhttp_SetOption(h, XNHTTP_FILE, file) < 0) {
        xnhttp_Destroy(h);
        return NULL;
    }
    if (xnhttp_SetOption(h, XNHTTP_PARAM, param) < 0) {
        xnhttp_Destroy(h);
        return NULL;
    }
    if (xnthread_AddTask(thread, xnhttp_Task, h) == NULL) {
        xnhttp_Destroy(h);
        return NULL;
    }
    return h;
}

/* 0x10010820 */
void xnhttp_Destroy(XNHTTP *h)
{
    void *mutex;

    if (h == NULL || g_xnet == NULL)
        return;
    mutex = h->mutex;
    xnhttp_Run(h, 0);
    xnhttp_ClearParams(h);
    xnmem_SetString(NULL, &h->url, NULL, NULL);
    xnmem_SetString(NULL, &h->site, NULL, NULL);
    xnmem_SetString(NULL, &h->file, NULL, NULL);
    xnmem_SetString(NULL, &h->param, NULL, NULL);
    if (h->tcp != NULL) {
        xntcp_Destroy(h->tcp);
        h->tcp = NULL;
    }
    xnhttp_SetBuffer(h, 0);
    xnhttp_SetHeader(h, NULL, 0);
    xnhttp_ClearHeader(&h->hd);
    xnthread_Destroy(h->thread);
    h->thread = NULL;
    xnmem_Free(h);
    xnmutex_Destroy(mutex);
}

/* 0x100108e0
 * NEAR (292 vs 296 bytes, same instructions): VC6 merges the four
 * xnmem_SetString calls into one tail; retail puts that tail in the last
 * case (XNHTTP_PARAM), ours in the first. The check after the switch
 * (`if (r < 0) return -1; return 0;`) gives a setge form; `return 0` in
 * each case and a ?: argument are larger. */
int xnhttp_SetOption(XNHTTP *h, int type, const void *value)
{
    int r;

    if (g_xnet == NULL || h == NULL)
        return -1;
    switch (type) {
    case 1:
        h->opt1 = (int)value;
        return 0;
    case 2:
        h->callback = (XNHTTPCALLBACK)value;
        return 0;
    case XNHTTP_URL:
        if (value != NULL)
            r = xnmem_SetString(g_xnet->pool, &h->url, "_XNHTTP url",
                                (const char *)value);
        else
            r = xnmem_SetString(g_xnet->pool, &h->url, "_XNHTTP url", g_xnEmpty);
        if (r < 0)
            return -1;
        break;
    case XNHTTP_SITE:
        if (value != NULL)
            r = xnmem_SetString(g_xnet->pool, &h->site, "_XNHTTP site",
                                (const char *)value);
        else
            r = xnmem_SetString(g_xnet->pool, &h->site, "_XNHTTP site", g_xnEmpty);
        if (r < 0)
            return -1;
        break;
    case XNHTTP_FILE:
        if (value != NULL)
            r = xnmem_SetString(g_xnet->pool, &h->file, "_XNHTTP filename",
                                (const char *)value);
        else
            r = xnmem_SetString(g_xnet->pool, &h->file, "_XNHTTP filename", g_xnEmpty);
        if (r < 0)
            return -1;
        break;
    case XNHTTP_PARAM:
        if (value != NULL)
            r = xnmem_SetString(g_xnet->pool, &h->param, "_XNHTTP paramstring",
                                (const char *)value);
        else
            r = xnmem_SetString(g_xnet->pool, &h->param, "_XNHTTP paramstring", g_xnEmpty);
        if (r < 0)
            return -1;
        break;
    case 7:
        h->cookies = (XNCOOKIEJAR *)value;
        break;
    case 8:
        h->log = (XNLOG *)value;
        break;
    case 9:
        /* (retail: it stores the value but returns -1) */
        h->cache = (int)value;
        return -1;
    default:
        return -1;
    }
    return 0;
}

/* 0x10010a30: makes the receive buffer size + 1 bytes (keeps its data) */
int xnhttp_SetBuffer(XNHTTP *h, int size)
{
    char *b;

    if (g_xnet == NULL)
        return -1;
    if (h == NULL)
        return -1;
    if (size < 0)
        return -1;
    if (h->bufferSize == size)
        return 0;
    if (size == 0) {
        if (h->buffer != NULL)
            xnmem_Free(h->buffer);
        h->buffer = NULL;
        h->bufferSize = 0;
        return 0;
    }
    b = (char *)xnmem_Allocate(g_xnet->pool, size + 1, XNMEM_ZERO,
                               "_XNHTTP memory buffer");
    if (b == NULL)
        return -1;
    memset(b, 0, size + 1);
    if (h->buffer != NULL) {
        if (size <= h->bufferSize)
            memcpy(b, h->buffer, size);
        else
            memcpy(b, h->buffer, h->bufferSize);
        xnmem_Free(h->buffer);
    }
    h->buffer = b;
    h->bufferSize = size;
    return 0;
}

/* 0x10010b20: keeps a copy of the header (NULL frees it) */
int xnhttp_SetHeader(XNHTTP *h, const char *text, int len)
{
    char *b;

    if (g_xnet == NULL)
        return -1;
    if (h == NULL)
        return -1;
    if (h->headerLength == len) {
        if (h->header != NULL && text != NULL)
            memcpy(h->header, text, len);
        return 0;
    }
    if (len != 0) {
        b = (char *)xnmem_Allocate(g_xnet->pool, len + 1, 0,
                                   "_XNHTTP header_ptr");
        if (b == NULL)
            return -1;
        memset(b, 0, len + 1);
        if (text != NULL)
            memcpy(b, text, len);
        b[len] = 0;
    } else
        b = NULL;
    if (h->header != NULL)
        xnmem_Free(h->header);
    h->header = b;
    h->headerLength = len;
    return 0;
}

/* 0x10010c00: starts or stops the worker thread */
int xnhttp_Run(XNHTTP *h, int run)
{
    if (h == NULL)
        return -1;
    xnthread_Run(h->thread, run);
    return 0;
}

/* 0x10010c20 */
void xnhttp_RemoveParam(XNHTTPPARAM *p)
{
    XNHTTP *h;

    if (p == NULL)
        return;
    h = p->http;
    if (p->prev != NULL)
        p->prev->next = p->next;
    else
        h->params = p->next;
    if (p->next != NULL)
        p->next->prev = p->prev;
    else
        h->paramsLast = p->prev;
    h->paramCount--;
}

/* 0x10010c70 */
void xnhttp_ClearParams(XNHTTP *h)
{
    if (h == NULL)
        return;
    while (h->paramsLast != NULL)
        xnhttp_RemoveParam(h->paramsLast);
}
