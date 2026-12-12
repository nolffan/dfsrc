/* cookie.cpp -- IBrowse.dll: the requests of the pages (HTTP or the
 * IBCMD plug-in commands) and the cookies. 0x100137c0..0x1001463c in the
 * retail DLL.
 */
#include <stdio.h>
#include <string.h>
#include <io.h>

/* the retail code calls the function, not the macro */
#undef _fileno
#include "ibrowse.h"

int ib_WildMatch(const char *s, const char *pattern);          /* 0x1001ada0 */


/* the hosts of the cookies, by the hash of the host name. RETAIL BUG:
 * ibcookie_Init clears 255 entries, but the index is (hash & 0xff), thus
 * the index 255 is the first word after the table. */
IBCOOKIEHOST *g_Cookies[255];           /* 0x10048058 */

/* the arguments of an IBCMD request with no '?' */
static char s_noArgs[4];                /* 0x10048608 */
static char s_noArgs2[4];               /* 0x1004860c */

/* a plug-in message of an IBCMD request */
typedef struct IBCMDMSG
{
    int type;                           /* 4: the command, 2: the result */
    char *data;
    unsigned len;
    const void *post;
    unsigned postlen;
    int unused[11];
} IBCMDMSG;

static __forceinline char *ib_Dup(const char *s)
{
    char *d = new char[strlen(s) + 1];
    strcpy(d, s);
    return d;
}

static __forceinline void ib_FreeUrlParts(IBURL *u)
{
    if (u->scheme)
    {
        delete u->scheme;
        u->scheme = 0;
    }
    if (u->host)
    {
        delete u->host;
        u->host = 0;
    }
    if (u->path)
    {
        delete u->path;
        u->path = 0;
    }
    if (u->params)
    {
        delete u->params;
        u->params = 0;
    }
    if (u->query)
    {
        delete u->query;
        u->query = 0;
    }
    if (u->fragment)
    {
        delete u->fragment;
        u->fragment = 0;
    }
}

/* 0x100137c0: the hash of a string (h * 33 + c, eight characters for
 * each pass) */
unsigned ib_Hash(const char *s, unsigned len)
{
    const char *p = s;
    unsigned h = 0;
    if (len > 0)
    {
        unsigned n = (len + 7) >> 3;
        switch (len & 7)
        {
        case 0: do { h = h * 33 + *p++;
        case 7:      h = h * 33 + *p++;
        case 6:      h = h * 33 + *p++;
        case 5:      h = h * 33 + *p++;
        case 4:      h = h * 33 + *p++;
        case 3:      h = h * 33 + *p++;
        case 2:      h = h * 33 + *p++;
        case 1:      h = h * 33 + *p++;
                } while (--n);
        }
    }
    return h;
}

/* 0x10013860 */
void ibcookie_Init(void)
{
    memset(g_Cookies, 0, sizeof(g_Cookies));
}

/* 0x10013880: send an IBCMD command to the current plug-in and keep its
 * answer as the page */
long ibcmd_Get(const char *cmd, const void *post, unsigned postlen, IBRESPONSE *r)
{
    IBCMDMSG msg;

    r->a = 0;
    r->b = 0;
    r->data = 0;
    r->len = 0;
    r->status = 0;
    long hr = 0;
    if (!ib_StrNICmp(cmd, "CURIBDLL", 8))
    {
    IBDLL *d = ibdll_Get(g_IbDll, 0, 0);
    if (d)
    {
    cmd += 8;
    if (*cmd == '?')
        cmd++;
    else
        cmd = s_noArgs;
    memset(&msg, 0, sizeof(msg));
    msg.type = 4;
    msg.data = (char *)cmd;
    msg.len = ib_strlen(cmd) + 1;
    msg.post = post;
    msg.postlen = postlen;
    ibdll_Send(d, &msg);
    memset(&msg, 0, sizeof(msg));
    msg.type = 2;
    if (ibdll_Send(d, &msg) >= 0 && msg.data && msg.len > 0)
    {
        unsigned n = ib_strlen(msg.data) + 1;
        r->data = new char[n];
        if (!r->data)
            return E_OUTOFMEMORY;
        memcpy(r->data, msg.data, n);
        r->len = n;
        r->status = 200;
        r->b = 0;
        r->a = 0;
    }
    }
    }
    return hr;
}

/* 0x100139d0: read a whole file. RETAIL BUG: when the memory is full, the
 * function closes the file two times. */
long ib_ReadFile(const char *name, char **data, unsigned *len)
{
    FILE *f = fopen(name, "rb");
    if (!f)
        return E_FAIL;
    *len = _filelength(_fileno(f));
    *data = new char[*len + 1];
    if (!*data)
    {
        *len = 0;
        fclose(f);
    }
    else
    {
        fread(*data, 1, *len, f);
        (*data)[*len] = 0;
    }
    fclose(f);
    return 0;
}

/* 0x10013a60: the answer of an IBCMD command, as data */
long ibcmd_GetData(const char *cmd, char **data, unsigned *len)
{
    IBCMDMSG msg;

    long hr = 0;
    if (!ib_StrNICmp(cmd, "CURIBDLL", 8))
    {
    IBDLL *d = ibdll_Get(g_IbDll, 0, 0);
    if (d)
    {
    cmd += 8;
    if (*cmd == '?')
        cmd++;
    else
        cmd = s_noArgs2;
    memset(&msg, 0, sizeof(msg));
    msg.type = 4;
    msg.data = (char *)cmd;
    msg.len = ib_strlen(cmd) + 1;
    ibdll_Send(d, &msg);
    memset(&msg, 0, sizeof(msg));
    msg.type = 2;
    if (ibdll_Send(d, &msg) >= 0 && msg.data && msg.len > 0)
    {
        unsigned n = ib_strlen(msg.data) + 1;
        *data = new char[n];
        if (!*data)
            return E_OUTOFMEMORY;
        memcpy(*data, msg.data, n);
        *len = n;
    }
    }
    }
    return hr;
}

/* 0x10013b80: get a page (an IBCMD command or HTTP) */
long ib_Fetch(const char *base, const char *url, const char *post, char **data, unsigned *len)
{
    IBRESPONSE r;
    long hr;

    r.a = 0;
    r.b = 0;
    r.data = 0;
    r.len = 0;
    *data = 0;
    r.status = 0;
    *len = 0;
    char *full = ib_ResolveUrl(base, url);
    unsigned postlen = 0;
    if (post)
        postlen = ib_strlen(post) + 1;
    if (!ib_StrNICmp(full, "IBCMD", 5))
        hr = ibcmd_Get(full + 8, post, postlen, &r);
    else
        hr = g_Http.Request(full, post, postlen, &r);
    *data = r.data;
    *len = r.len;
    if (full)
        delete full;
    return hr;
}

/* 0x10013c40: the thread of an asynchronous request */
unsigned long WINAPI ib_FetchProc(void *p)
{
    IBFETCH *f = (IBFETCH *)p;
    char *full = 0;
    char *data = 0;
    unsigned len;

    if (!ibrowse_IsAsleep())
    {
        long hr = ib_Fetch(f->base, f->url, f->post, &data, &len);
        if (!ibrowse_IsAsleep())
        {
            full = ib_ResolveUrl(f->base, f->url);
            f->done(hr, full, f->ctx, data, len);
        }
        if (data)
            delete data;
        if (full)
            delete full;
    }
    if (f->post)
    {
        delete f->post;
        f->post = 0;
    }
    if (f->base)
    {
        delete f->base;
        f->base = 0;
    }
    if (f->url)
    {
        delete f->url;
        f->url = 0;
    }
    delete f;
    return 0;
}

/* 0x10013d10: keep the cookies of a page. A cookie with the name and the
 * path of a kept one replaces its value. */
long ibcookie_Set(const char *url, IBCOOKIE *list, unsigned count)
{
    IBURL u;
    char *host;
    IBCOOKIEHOST *n;

    ib_ParseUrl(url, &u);
    if (!u.host)
        host = 0;
    else
        host = ib_Dup(u.host);
    unsigned h = ib_Hash(host, ib_strlen(host));
    for (n = g_Cookies[h & 0xff]; n; n = n->next)
        if (n->hash == h)
            break;
    if (!n)
    {
        n = new IBCOOKIEHOST;
        if (!n)
            return E_OUTOFMEMORY;
        n->next = g_Cookies[h & 0xff];
        g_Cookies[h & 0xff] = n;
        n->list = (IBCOOKIE *)operator new(count * sizeof(IBCOOKIE));
        if (!n->list)
            return E_OUTOFMEMORY;
        n->count = count;
        memcpy(n->list, list, count * sizeof(IBCOOKIE));
        n->count = count;
        n->hash = h;
    }
    else if (count)
    {
        IBCOOKIE *c = list;
        unsigned k = count;
        do
        {
            int found = 0;
            for (unsigned i = 0; i < n->count; i++)
            {
                if (c->name && !ib_StrCmp(n->list[i].name, c->name)
                    && (!ib_StrCmp(n->list[i].path, c->path)
                        || (!ib_StrCmp(n->list[i].path, "/") && !ib_strlen(c->path))
                        || (!ib_StrCmp(c->path, "/") && !ib_strlen(n->list[i].path))))
                {
                    if (n->list[i].value)
                    {
                        delete n->list[i].value;
                        n->list[i].value = 0;
                    }
                    n->list[i].value = c->value;
                    if (c->name)
                    {
                        delete c->name;
                        c->name = 0;
                    }
                    if (c->domain)
                    {
                        delete c->domain;
                        c->domain = 0;
                    }
                    if (c->path)
                    {
                        delete c->path;
                        c->path = 0;
                    }
                    if (c->expires)
                    {
                        delete c->expires;
                        c->expires = 0;
                    }
                    found = 1;
                }
            }
            if (!found)
            {
                IBCOOKIE t = *c;
                IBCOOKIE *a = (IBCOOKIE *)operator new((n->count + 1) * sizeof(IBCOOKIE));
                memcpy(a, n->list, n->count * sizeof(IBCOOKIE));
                if (n->list)
                {
                    delete n->list;
                    n->list = 0;
                }
                n->list = a;
                a[n->count] = t;
                n->count++;
            }
            c++;
        } while (--k);
    }
    ib_FreeUrlParts(&u);
    if (host)
        delete host;
    return 0;
}

/* 0x100140d0: the cookies of a host */
long ibcookie_GetHost(const char *host, IBCOOKIE **list, unsigned *count)
{
    *count = 0;
    *list = 0;
    unsigned h = ib_Hash(host, ib_strlen(host));
    for (IBCOOKIEHOST *n = g_Cookies[h & 0xff]; n; n = n->next)
    {
        if (n->hash == h)
        {
            *list = n->list;
            *count = n->count;
            return 0;
        }
    }
    return 0;
}

/* 0x10014140: the value of a cookie of the host of url. With no buffer,
 * *size is the length of the value. */
long ibcookie_GetValue(const char *url, const char *name, char *buf, unsigned *size)
{
    IBURL u;
    unsigned i = 0;

    if (!url || (ib_ParseUrl(url, &u), !u.host))
        return E_FAIL;
    long hr = E_FAIL;
    char *host = ib_Dup(u.host);
    unsigned h = ib_Hash(host, ib_strlen(host));
    for (IBCOOKIEHOST *n = g_Cookies[h & 0xff]; n; n = n->next)
    {
        if (n->hash == h)
        {
            for (; i < n->count; i++)
            {
                if (!ib_StrCmp(n->list[i].name, name))
                {
                    IBCOOKIE *c = &n->list[i];
                    if (c)
                    {
                        if (!buf)
                        {
                            if (!ib_StrCmp(c->name, name))
                                *size = ib_strlen(c->value);
                        }
                        else
                        {
                            unsigned m = *size;
                            if (ib_strlen(c->value) + 1 < m)
                                m = ib_strlen(c->value) + 1;
                            memcpy(buf, c->value, m);
                        }
                        hr = 0;
                    }
                    break;
                }
            }
            break;
        }
    }
    if (host)
        delete host;
    ib_FreeUrlParts(&u);
    return hr;
}

/* 0x10014330: the cookies of the host of url whose names agree with the
 * pattern, as "name\0value\0..." With no buffer, *size is the length.
 * RETAIL BUG: with no buffer, the function clears one byte at address 0. */
long ibcookie_GetAll(const char *url, const char *pattern, char *buf, unsigned *size)
{
    IBURL u;
    unsigned left;
    long total = 0;

    if (!url)
        return E_FAIL;
    if (!buf)
        *size = 1;
    else
        left = *size;
    memset(buf, 0, *size);
    ib_ParseUrl(url, &u);
    char *host;
    if (!u.host)
        host = 0;
    else
        host = ib_Dup(u.host);
    unsigned h = ib_Hash(host, ib_strlen(host));
    for (IBCOOKIEHOST *n = g_Cookies[h & 0xff]; n; n = n->next)
    {
        if (n->hash == h)
        {
            unsigned ofs = 0;
            for (unsigned i = 0; i < n->count; i++)
            {
                IBCOOKIE *c = &n->list[i];
                if (!ib_WildMatch(c->name, pattern))
                    continue;
                if (!buf)
                {
                    *size += ib_strlen(c->value) + ib_strlen(c->name) + 2;
                    continue;
                }
                unsigned m = left;
                if (ib_strlen(c->name) + 1 < m)
                    m = ib_strlen(c->name) + 1;
                memcpy(buf + ofs, c->name, m);
                left += -1 - ib_strlen(c->name);
                if ((int)left < 0)
                    left = 0;
                ofs += ib_strlen(c->name) + 1;
                m = left;
                if (ib_strlen(c->value) + 1 < m)
                    m = ib_strlen(c->value) + 1;
                memcpy(buf + ofs, c->value, m);
                left += -1 - ib_strlen(c->value);
                if ((int)left < 0)
                    left = 0;
                ofs += ib_strlen(c->value) + 1;
                total += ib_strlen(c->name) + ib_strlen(c->value) + 2;
            }
            break;
        }
    }
    if (host)
        delete host;
    ib_FreeUrlParts(&u);
    return total;
}
