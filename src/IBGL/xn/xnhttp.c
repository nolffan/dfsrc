/* xnhttp.c -- NovaLogic's xn library: an HTTP/1.0 client. A worker thread
 * (xnthread) gets the asset; xnhttp_Poll gives the events to the caller's
 * callback in the caller's thread. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "xn.h"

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
int xnhttp_Send(const char *req, XNHTTP *h)
{
    char num[512];
    char msg[512];
    int left, sent, n, r;
    const char *p;
    XNTHREAD *t;

    left = strlen(req);
    t = h->thread;
    sent = 0;
    p = req;
    if (t->stop)
        return -1;
    for (;;) {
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
        if (r < 0)
            break;
        if (r > 0)
            Sleep(1);
        else {
            p += n;
            left -= n;
            sent += n;
            h->state = 2;
        }
        if (t->stop)
            return -1;
    }
    h->state = -1;
    t->stop = 1;
    sprintf(msg, "send() returned \"%s\".", g_xnError);
    xnhttp_SetMessage(h, msg);
    h->error = 1;
    return -1;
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

/* 0x10010350: frees the strings of the parsed header */
void xnhttp_ClearHeader(XNHTTPHEADER *hd)
{
    hd->version = 0;
    hd->status = 0;
    hd->unused8 = 0;
    xnmem_SetString(NULL, &hd->get, NULL, NULL);
    xnmem_SetString(NULL, &hd->date, NULL, NULL);
    xnmem_SetString(NULL, &hd->server, NULL, NULL);
    hd->mime = 0;
    xnmem_SetString(NULL, &hd->lastModified, NULL, NULL);
    xnmem_SetString(NULL, &hd->expires, NULL, NULL);
    xnmem_SetString(NULL, &hd->etag, NULL, NULL);
    xnmem_SetString(NULL, &hd->cacheControl, NULL, NULL);
    xnmem_SetString(NULL, &hd->link, NULL, NULL);
    hd->contentLength = 0;
    xnmem_SetString(NULL, &hd->transferEncoding, NULL, NULL);
    xnmem_SetString(NULL, &hd->connection, NULL, NULL);
    hd->acceptRanges = 0;
    xnmem_SetString(NULL, &hd->keepAlive, NULL, NULL);
    xnmem_SetString(NULL, &hd->contentType, NULL, NULL);
    xnmem_SetString(NULL, &hd->contentLocation, NULL, NULL);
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
    int opt1 = 0;
    XNHTTPCALLBACK callback = NULL;
    XNCOOKIEJAR *cookies = NULL;
    const char *url, *site, *file, *param;
    int opt8 = 0, opt9 = 0;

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
    url = site = file = param = g_xnEmpty;
    if (opts != NULL) {
        for (; opts->type != 0; opts++) {
            switch (opts->type) {
            case 1: opt1 = opts->value; break;
            case 2: callback = (XNHTTPCALLBACK)opts->value; break;
            case XNHTTP_URL: url = (const char *)opts->value; break;
            case XNHTTP_SITE: site = (const char *)opts->value; break;
            case XNHTTP_FILE: file = (const char *)opts->value; break;
            case XNHTTP_PARAM: param = (const char *)opts->value; break;
            case 7: cookies = (XNCOOKIEJAR *)opts->value; break;
            case 8: opt8 = opts->value; break;
            case 9: opt9 = opts->value; break;
            default:
                xnthread_Destroy(thread);
                xnmutex_Destroy(mutex);
                return NULL;
            }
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
    h->opt8 = opt8;
    h->tcp = NULL;
    h->state = 0;
    memset(&h->unused44, 0, 0xb4 - 0x44);
    h->message[0] = 0;
    h->unused2bc = 0;
    h->opt9 = opt9;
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

/* 0x100108e0 */
int xnhttp_SetOption(XNHTTP *h, int type, const void *value)
{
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
        if (xnmem_SetString(g_xnet->pool, &h->url, "_XNHTTP url",
                value ? (const char *)value : g_xnEmpty) < 0)
            return -1;
        return 0;
    case XNHTTP_SITE:
        if (xnmem_SetString(g_xnet->pool, &h->site, "_XNHTTP site",
                value ? (const char *)value : g_xnEmpty) < 0)
            return -1;
        return 0;
    case XNHTTP_FILE:
        if (xnmem_SetString(g_xnet->pool, &h->file, "_XNHTTP filename",
                value ? (const char *)value : g_xnEmpty) < 0)
            return -1;
        return 0;
    case XNHTTP_PARAM:
        if (xnmem_SetString(g_xnet->pool, &h->param, "_XNHTTP paramstring",
                value ? (const char *)value : g_xnEmpty) < 0)
            return -1;
        return 0;
    case 7:
        h->cookies = (XNCOOKIEJAR *)value;
        return 0;
    case 8:
        h->opt8 = (int)value;
        return 0;
    case 9:
        /* (retail: it stores the value but returns -1) */
        h->opt9 = (int)value;
        break;
    }
    return -1;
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
        memcpy(b, h->buffer, size <= h->bufferSize ? size : h->bufferSize);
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
