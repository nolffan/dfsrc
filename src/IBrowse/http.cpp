/* http.cpp -- IBrowse.dll: the HTTP client (GET and POST over HTTP/1.0
 * with Keep-Alive, one connection for each host) and its sockets.
 * 0x1000ee70..0x10010b71 in the retail DLL.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>
#include "ibrowse.h"

int g_CacheAll;                         /* 0x10048644 */

/* 0x1000ee70: one "Set-Cookie:" line to a cookie. RETAIL BUG: for
 * "expires", the function copies 29 characters from the start of the
 * attribute name, not from its value, and then skips 29 characters after
 * the end of the value. */
long CIbHttp::ParseCookie(const char *s, IBCOOKIE *c)
{
    const char *p;
    unsigned n;

    memset(c, 0, sizeof(IBCOOKIE));
    n = 0;
    p = s;
    while (*p != '=' && *p != '\r' && *p)
    {
        p++;
        n++;
    }
    if (*p != '=')
        goto fail;
    c->name = new char[n + 1];
    memcpy(c->name, s, n);
    c->name[n] = 0;
    p++;
    n = 0;
    s = p;
    while (*p != ';' && *p != '\r' && *p)
    {
        p++;
        n++;
    }
    c->value = new char[n + 1];
    memcpy(c->value, s, n);
    c->value[n] = 0;
    for (;;)
    {
        p++;
        while (isspace(*p))
            p++;
        for (s = p; *p != '=' && *p != '\r' && *p; p++)
            ;
        if (!ib_StrNICmp(s, "EXPIRES", 7))
        {
            if (*p != '=')
                goto fail;
            for (p++; *p != ';' && *p != '\r' && *p; p++)
                ;
            c->expires = new char[30];
            memcpy(c->expires, s, 29);
            c->expires[29] = 0;
            p += 29;
        }
        else if (!ib_StrNICmp(s, "PATH", 4))
        {
            if (*p != '=')
                goto fail;
            p++;
            n = 0;
            s = p;
            while (*p != ';' && *p != '\r' && *p)
            {
                p++;
                n++;
            }
            c->path = new char[n + 1];
            memcpy(c->path, s, n);
            c->path[n] = 0;
        }
        else if (!ib_StrNICmp(s, "DOMAIN", 6))
        {
            if (*p != '=')
                goto fail;
            p++;
            n = 0;
            s = p;
            while (*p != ';' && *p != '\r' && *p)
            {
                p++;
                n++;
            }
            c->domain = new char[n + 1];
            memcpy(c->domain, s, n);
            c->domain[n] = 0;
        }
        else if (!ib_StrNICmp(s, "SECURE", 6))
        {
            c->secure = 1;
            p += 6;
        }
        if (!ib_StrNICmp(p, "\r\n", 2))
            return 0;
    }
fail:
    return E_FAIL;
}

/* 0x1000f170: send a form (POST) on the connection and read the answer */
long CIbHttp::Post(CIbSocket *s, const char *post, unsigned postlen, IBRESPONSE *r,
                   IBURL *u, const char *url)
{
    IBCOOKIE *cookies;
    unsigned count;
    char *value;
    IBCOOKIE c;

    char *buf = new char[postlen + 0x1001];
    if (!buf)
        return E_OUTOFMEMORY;
    int n = sprintf(buf, "POST %s HTTP/1.0\r\n", u->path);
    n += sprintf(buf + n, "Host: %s\r\n", u->host);
    n += sprintf(buf + n, "Accept: text/html\r\n");
    n += sprintf(buf + n, "Accept-Language: en\r\n");
    n += sprintf(buf + n, "User-Agent: NovaLogic IBrowse 2.0\r\n");
    n += sprintf(buf + n, "Connection: Keep-Alive\r\n");
    n += sprintf(buf + n, "Content-Length: %d\r\n", postlen);
    n += sprintf(buf + n, "Content-type: application/x-www-form-urlencoded\r\n");
    char *host;
    if (!u->host)
        host = 0;
    else
    {
        host = new char[strlen(u->host) + 1];
        strcpy(host, u->host);
    }
    ibcookie_GetHost(host, &cookies, &count);
    for (unsigned i = 0; i < count; i++)
    {
        ib_StrDup(cookies[i].value, &value);
        n += sprintf(buf + n, "Cookie: %s=%s;", cookies[i].name, value);
        if (value)
        {
            delete value;
            value = 0;
        }
        n += sprintf(buf + n, "\r\n");
    }
    if (host)
        delete host;
    n += sprintf(buf + n, "\r\n");
    memcpy(buf + n, post, postlen);
    ib_Callback(4, (int)"Web site found, waiting for reply ...", 0);
    long hr = s->Send(buf, n + postlen);
    if (hr < 0)
    {
        if (buf)
            delete buf;
        return hr;
    }
    if (buf)
    {
        delete buf;
        buf = 0;
    }
    hr = s->Recv(&buf, &r->data, &r->len);
    if (hr >= 0)
    {
        r->cache = g_CacheAll;
        if (!buf)
        {
            r->status = 100;
            ib_ErrPrintf("Mime Header Not Detected: %s", (int)url);
            hr = 1;
        }
        else
        {
            char *p = buf;
            while (!isspace(*p) && *p)
                p++;
            if (atol(p) > 299)
                hr = E_FAIL;
            p = (char *)ib_StrIStr(buf, "CONTENT-TYPE");
            if (p)
            {
                for (p += 12; isspace(*p) || *p == ':'; p++)
                    ;
                if (!ib_StrNICmp(p, "image", 5))
                    r->cache = 1;
            }
            p = (char *)ib_StrIStr(buf, "LAST-MODIFIED");
            if (p)
            {
                for (p += 13; isspace(*p) || *p == ':'; p++)
                    ;
                r->mtime = ib_ParseDate(p);
            }
            else
                r->mtime = time((time_t *)&r->mtime);
            IBCOOKIE *list = 0;
            unsigned size = 0;
            unsigned num = 0;
            p = buf;
            while ((p = (char *)ib_StrIStr(p, "SET-COOKIE")) != 0)
            {
                for (p += 12; isspace(*p) || *p == ':'; p++)
                    ;
                if (ParseCookie(p, &c) < 0)
                    continue;
                IBCOOKIE *a = (IBCOOKIE *)new char[size + sizeof(IBCOOKIE)];
                memcpy(a, list, size);
                if (list)
                    delete list;
                *(IBCOOKIE *)((char *)a + size) = c;
                num++;
                size += sizeof(IBCOOKIE);
                list = a;
            }
            if (list)
            {
                ibcookie_Set(url, list, num);
                delete list;
            }
        }
        if (buf)
            delete buf;
    }
    return hr;
}

/* 0x1000f6b0: the connection to the host of the URL; a new one when there
 * is none */
IBNode<IBCONN> *CIbHttp::Connect(IBURL *u)
{
    IBCONN c;
    unsigned long addr;
    char msg[256];

    if (!u->host)
        return 0;
    IBNode<IBCONN> *n;
    for (n = m_conns.m_head; n; n = n->next)
        if (!ib_StrCmp(u->host, n->data.host))
            goto done;
    CIbSocket *s = new CIbSocket;
    c.sock = s;
    if (s && u->host && s->Resolve(u->host, &addr) >= 0)
    {
        if (s->Connect(&addr, 80) < 0)
        {
            sprintf(msg, "Error connecting to %s ...", u->host);
            ib_Callback(4, (int)msg, 0);
            delete s;
        }
        else
        {
            if (!u->host)
                c.host = 0;
            else
            {
                c.host = new char[strlen(u->host) + 1];
                strcpy(c.host, u->host);
            }
            c.mutex = CreateMutexA(0, 0, 0);
            c.refs = 0;
            n = m_conns.Add(0, &c);
            goto done;
        }
    }
    return 0;
done:
    return n;
}

/* 0x1000f8d0 */
CIbHttp *CIbHttp::Init()
{
    /* an inline call: two stores in the source give another order of
     * the stores and the push of 0x102 (cl 13.10) */
    m_conns.Init();
    m_wsaOk = 0;
    int e = WSAStartup(0x102, &m_wsa);
    if (!e)
        m_wsaOk = 1;
    m_mutex = CreateMutexA(0, 0, 0);
    return this;
}

/* 0x1000f920 */
void CIbHttp::Shutdown()
{
    CloseHandle(m_mutex);
    if (m_wsaOk)
        WSACleanup();
    m_conns.Clear();
}

/* free the connection when nobody uses it */
static __forceinline void ibhttp_Release(CIbHttp *h, IBNode<IBCONN> *n)
{
    ReleaseMutex(n->data.mutex);
    if (--n->data.refs < 1)
    {
        CloseHandle(n->data.mutex);
        n->data.sock->Close();
        if (n->data.sock)
        {
            delete n->data.sock;
            n->data.sock = 0;
        }
        if (n->data.host)
        {
            delete n->data.host;
            n->data.host = 0;
        }
        h->m_conns.Remove(n);
    }
}

/* 0x1000f950: get a page. With mtime, the server answers 304 when the
 * page did not change. */
long CIbHttp::Get(const char *url, long mtime, IBRESPONSE *r)
{
    IBURL u;
    long hr = E_FAIL;

    ib_ParseUrl(url, &u);
    if (!ib_StrNICmp(u.scheme, "http", 4))
    {
        WaitForSingleObject(m_mutex, INFINITE);
        IBNode<IBCONN> *n = Connect(&u);
        if (!n)
        {
            ibs_FreeUrl(&u);
            ReleaseMutex(m_mutex);
            return E_FAIL;
        }
        n->data.refs++;
        WaitForSingleObject(n->data.mutex, INFINITE);
        r->mtime = 0;
        r->cache = 0;
        r->data = 0;
        r->len = 0;
        r->status = 0;
        hr = Fetch(n->data.sock, url, &u, mtime, r);
        ibhttp_Release(this, n);
        ReleaseMutex(m_mutex);
    }
    ibs_FreeUrl(&u);
    return hr;
}

/* 0x1000fba0: send a form */
long CIbHttp::Request(const char *url, const char *post, unsigned postlen, IBRESPONSE *r)
{
    IBURL u;
    long hr = E_FAIL;

    ib_ParseUrl(url, &u);
    if (!ib_StrNICmp(u.scheme, "http", 4))
    {
        WaitForSingleObject(m_mutex, INFINITE);
        IBNode<IBCONN> *n = Connect(&u);
        if (!n)
        {
            ibs_FreeUrl(&u);
            ReleaseMutex(m_mutex);
            return E_FAIL;
        }
        n->data.refs++;
        WaitForSingleObject(n->data.mutex, INFINITE);
        r->mtime = 0;
        r->cache = 0;
        r->data = 0;
        r->len = 0;
        r->status = 0;
        hr = Post(n->data.sock, post, postlen, r, &u, url);
        ibhttp_Release(this, n);
        ReleaseMutex(m_mutex);
    }
    ibs_FreeUrl(&u);
    return hr;
}

/* 0x1000fe00: send a GET on the connection and read the answer. A 301 or
 * 302 gets the new place. RETAIL BUG: for a 301 or a 302 the function
 * does not free the header. */
long CIbHttp::Fetch(CIbSocket *s, const char *url, IBURL *u, long mtime, IBRESPONSE *r)
{
    IBCOOKIE *cookies;
    unsigned count;
    char *value;
    IBCOOKIE c;
    char msg[256];
    char date[256];

    sprintf(msg, "Connecting to %s ...", u->host);
    ib_Callback(4, (int)msg, 0);
    char *buf = new char[0x1001];
    if (!buf)
        return E_OUTOFMEMORY;
    int n;
    if (ib_strlen(u->path) > 0)
        n = sprintf(buf, "GET %s%s HTTP/1.0\r\n", u->path, u->query ? u->query : "");
    else
        n = sprintf(buf, "GET / HTTP/1.0\r\n");
    n += sprintf(buf + n, "Host: %s\r\n", u->host);
    n += sprintf(buf + n, "Accept: image/jpeg, image/x-pcx, image/pcx, image/png, text/html\r\n");
    n += sprintf(buf + n, "Accept-Language: en\r\n");
    n += sprintf(buf + n, "User-Agent: NovaLogic IBrowse 2.0\r\n");
    if (mtime)
    {
        ib_HttpDate(mtime, date, sizeof(date));
        n += sprintf(buf + n, "If-Modified-Since: %s\r\n", date);
    }
    n += sprintf(buf + n, "Connection: Keep-Alive\r\n");
    char *host;
    if (!u->host)
        host = 0;
    else
    {
        host = new char[strlen(u->host) + 1];
        strcpy(host, u->host);
    }
    ibcookie_GetHost(host, &cookies, &count);
    for (unsigned i = 0; i < count; i++)
    {
        ib_StrDup(cookies[i].value, &value);
        n += sprintf(buf + n, "Cookie: %s=%s;", cookies[i].name, value);
        if (value)
        {
            delete value;
            value = 0;
        }
        n += sprintf(buf + n, "\r\n");
    }
    if (host)
        delete host;
    n += sprintf(buf + n, "\r\n");
    ib_Callback(4, (int)"Web site found, waiting for reply ...", 0);
    long hr = s->Send(buf, n);
    if (hr < 0)
    {
        if (buf)
            delete buf;
        return hr;
    }
    if (buf)
    {
        delete buf;
        buf = 0;
    }
    hr = s->Recv(&buf, &r->data, &r->len);
    if (hr >= 0)
    {
        r->cache = g_CacheAll;
        if (!buf)
        {
            r->status = 100;
            ib_ErrPrintf("Mime Header Not Detected: %s", (int)url);
            hr = 1;
        }
        else
        {
            char *p = buf;
            while (!isspace(*p) && *p)
                p++;
            r->status = atol(p);
            if (r->status == 301 || r->status == 302)
            {
                p = (char *)ib_StrIStr(buf, "LOCATION");
                if (p)
                {
                    for (p += 8; isspace(*p) || *p == ':'; p++)
                        ;
                    while (isspace(*p))
                        p++;
                    return Get(strtok(p, "\r\n\t "), 0, r);
                }
            }
            else if (r->status == 304)
                return 1;
            if ((unsigned)r->status > 399)
                hr = E_FAIL;
            p = (char *)ib_StrIStr(buf, "CONTENT-TYPE");
            if (p)
            {
                for (p += 12; isspace(*p) || *p == ':'; p++)
                    ;
                if (!ib_StrNICmp(p, "image", 5))
                    r->cache = 1;
            }
            p = (char *)ib_StrIStr(buf, "LAST-MODIFIED");
            if (p)
            {
                for (p += 13; isspace(*p) || *p == ':'; p++)
                    ;
                r->mtime = ib_ParseDate(p);
            }
            else
                r->mtime = time((time_t *)&r->mtime);
            IBCOOKIE *list = 0;
            unsigned size = 0;
            unsigned num = 0;
            p = buf;
            while ((p = (char *)ib_StrIStr(p, "SET-COOKIE")) != 0)
            {
                for (p += 12; isspace(*p) || *p == ':'; p++)
                    ;
                if (ParseCookie(p, &c) < 0)
                    continue;
                IBCOOKIE *a = (IBCOOKIE *)new char[size + sizeof(IBCOOKIE)];
                memcpy(a, list, size);
                if (list)
                    delete list;
                *(IBCOOKIE *)((char *)a + size) = c;
                num++;
                size += sizeof(IBCOOKIE);
                list = a;
            }
            if (list)
            {
                ibcookie_Set(url, list, num);
                delete list;
            }
        }
        if (buf)
            delete buf;
    }
    return hr;
}
