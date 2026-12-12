/* url.cpp -- IBrowse.dll: the URLs: split a URL into its parts.
 * 0x1001b4c0.. in the retail DLL.
 */
#include <mbstring.h>
#include "ibrowse.h"

typedef struct IBURL
{
    char *scheme;       /* "http" */
    char *host;         /* "www.novaworld.net" (with the port) */
    char *path;         /* "/dir/page.html" */
    char *params;       /* ";..." */
    char *query;        /* "?..." */
    char *fragment;     /* "#..." */
    int relative;       /* the path does not start with '/' */
} IBURL;

int ib_StrNICmp(const char *a, const char *b, size_t n);        /* 0x1001b2b0 */

/* 0x1001b4c0 */
void ib_ParseUrl(const char *url, IBURL *u)
{
    memset(u, 0, sizeof(*u));
    char *s = ibs_Dup(url);
    char *buf = s;

    char *hash = strchr(s, '#');
    if (hash)
    {
        u->fragment = new char[strlen(hash) + 1];
        strcpy(u->fragment, hash);
        *hash = 0;
    }

    char *p = strchr(s, ':');
    if (p)
    {
        *p = 0;
        if (!_mbsspnp((unsigned char *)s, (const unsigned char *)"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ+-."))
        {
            size_t n = p - s;
            u->scheme = new char[n + 1];
            memcpy(u->scheme, s, n);
            u->scheme[p - s] = 0;
            s = p + 1;
        }
        else
            *p = ':';
    }

    if (s && !_mbsnbicmp((unsigned char *)s, (const unsigned char *)"//", 2))
    {
        if (u->scheme && !_mbscmp((unsigned char *)u->scheme, (const unsigned char *)"file"))
        {
            p = strchr(s, '?');
            if (p)
            {
                while (*p != '/')
                    p--;
                if (p != s + 1)
                {
                    size_t n = p - s;
                    u->host = new char[n - 1];
                    memcpy(u->host, s + 2, n - 2);
                    u->host[p - s - 2] = 0;
                }
            }
            else
            {
                p = strchr(s, '/');
                if (p && p != s)
                {
                    size_t n = p - s;
                    u->host = new char[n - 1];
                    memcpy(u->host, s + 2, n - 2);
                    u->host[p - s - 2] = 0;
                }
            }
            s += 2;
            if (u->host)
                s += strlen(u->host);
        }
        else
        {
            p = s + 2;
            while (*p && *p != '/')
                p++;
            size_t n = p - s;
            u->host = new char[n - 1];
            memcpy(u->host, s + 2, n - 2);
            u->host[p - s - 2] = 0;
            s += ibs_Len(u->host) + 2;
        }
    }

    char *query = strchr(s, '?');
    if (query)
    {
        u->query = new char[strlen(query) + 1];
        strcpy(u->query, query);
        *query = 0;
    }
    char *params = strchr(s, ';');
    if (params)
    {
        u->params = new char[strlen(params) + 1];
        strcpy(u->params, params);
        *params = 0;
    }
    if (*s != '/')
    {
        u->relative = 1;
        u->path = new char[strlen(s) + 1];
        strcpy(u->path, s);
    }
    else
    {
        u->path = new char[strlen(s) + 1];
        strcpy(u->path, s);
    }
    if (buf)
        delete buf;
}
