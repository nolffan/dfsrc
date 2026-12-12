/* url.cpp -- IBrowse.dll: the URLs: split a URL into its parts.
 * 0x1001b4c0.. in the retail DLL.
 */
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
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

static __forceinline void ib_FreeUrl(IBURL *u)
{
    if (u->scheme)
        delete u->scheme;
    if (u->host)
        delete u->host;
    if (u->path)
        delete u->path;
    if (u->params)
        delete u->params;
    if (u->query)
        delete u->query;
    if (u->fragment)
        delete u->fragment;
}

/* 0x1001b830: the absolute URL of url on the page base. RETAIL BUG: a
 * path that starts with '/' takes the path of the base, and a relative
 * path does not keep the folder of the base (docs/RETAIL_BUGS.md). */
char *ib_ResolveUrl(const char *base, const char *url)
{
    IBURL u;
    IBURL b;
    char *r;

    if (!base)
        return ibs_Dup(url);
    ib_ParseUrl(url, &u);
    if (!u.scheme)
    {
        if (!u.host && !u.path && !u.params && !u.query && !u.fragment)
            return ibs_Dup(base);
        ib_ParseUrl(base, &b);
        r = ibs_Dup(b.scheme);
        r = ibs_Cat(r, "://");
        if (u.host)
        {
            r = ibs_Cat(r, u.host);
            r = ibs_Cat(r, "/");
            if (u.path)
                r = ibs_Cat(r, u.path);
            if (u.params)
                r = ibs_Cat(r, u.params);
            if (u.query)
                r = ibs_Cat(r, u.query);
        }
        else
        {
            if (b.host)
                r = ibs_Cat(r, b.host);
            if (u.path && u.relative)
            {
                if (b.host)
                    r = ibs_Cat(r, "/");
                r = ibs_Cat(r, u.path);
                if (u.params)
                    r = ibs_Cat(r, u.params);
                if (u.query)
                    r = ibs_Cat(r, u.query);
            }
            else
            {
                if (b.path)
                    r = ibs_Cat(r, b.path);
                if (u.params)
                    r = ibs_Cat(r, u.params);
                else if (b.params)
                    r = ibs_Cat(r, b.params);
                if (u.query)
                    r = ibs_Cat(r, u.query);
                else if (b.query)
                    r = ibs_Cat(r, b.query);
            }
        }
        ib_FreeUrl(&b);
    }
    else
        r = ibs_Dup(url);
    ib_FreeUrl(&u);
    return r;
}

/* 0x1001c1e0: draws text with a font of the browser; with utf8, each
 * character can come from the face of another block of Unicode */
int ib_DrawText(IBFONT *font, const unsigned char *text, IBSURFACE *s, void *pixels,
                RECT *rc, RECT *clip, unsigned long color, int unused, int utf8)
{
    RECT r;
    RECT g;
    unsigned short wc;
    unsigned short ch;
    IBFONT *f;

    if (!font || !text)
        return E_FAIL;
    CopyRect(&r, rc);
    while (*text)
    {
        if (utf8)
        {
            if (!ib_Utf8ToWide(text, 1, &wc, 1))
            {
                ch = wc = (char)*text;
                f = g_Fonts.GetFace(font, ch);
            }
            else
            {
                ch = wc;
                f = g_Fonts.GetFace(font, ch);
            }
        }
        else
        {
            ch = *text;
            f = font;
        }
        unsigned char c = (unsigned char)ch;
        SetRect(&g, 0, 0, 0, 0);
        g.left = f->x[c];
        if (f->abc[c].abcA < 0)
        {
            g.left += f->abc[c].abcA;
            g.right = f->abc[c].abcB + g.left;
            r.left += f->abc[c].abcA;
            r.right = f->abc[c].abcB + r.left;
        }
        else
        {
            g.right = f->abc[c].abcB + g.left + f->abc[c].abcA;
            r.right = f->abc[c].abcB + r.left + f->abc[c].abcA;
        }
        if ((int)f->abc[c].abcC > 0)
        {
            g.right += f->abc[c].abcC;
            r.right += f->abc[c].abcC;
        }
        g.bottom = f->height;
        if (f->flags & 0x20)
            ib_BlitGlyphAA(s->pitch, pixels, &r, clip, f->bmi->bV4Width << 2, f->bits, &g, 0, color);
        else
            ib_BlitGlyph(s->pitch, pixels, &r, clip, f->bmi->bV4Width << 2, f->bits, &g, 0, color);
        if (f->abc[c].abcC < 0)
            r.right += f->abc[c].abcC;
        r.left = r.right;
        if (utf8)
            text = ib_Utf8Next(text);
        else
            text++;
    }
    return 0;
}

/* 0x1001c3d0: the width of len characters */
int ib_TextWidth(IBFONT *f, const unsigned char *text, int len, int utf8)
{
    int w = 0;

    if (!text || !f)
        return 0;
    if (utf8)
    {
        int size = len * 2 + 2;
        unsigned short *wbuf = (unsigned short *)new char[size];
        if (wbuf)
        {
            memset(wbuf, 0, size);
            ib_Utf8ToWide(text, len + 1, wbuf, len + 1);
            w = g_Fonts.TextWidthW(f, wbuf);
            delete wbuf;
            return w;
        }
    }
    else
    {
        for (int i = len; i > 0; i--)
        {
            w += f->abc[*text].abcB + f->abc[*text].abcC + f->abc[*text].abcA;
            text++;
        }
    }
    return w;
}

/* 0x1001c490: inserts n bytes (n > 0) or removes -n bytes (n < 0) at pos
 * of a string of new */
void ib_StrSplice(char **str, int pos, int n)
{
    if (*str)
    {
        if (!n)
            return;
        int len = strlen(*str);
        if (len < pos)
            return;
        if (n <= 0)
        {
            char *d = *str + pos;
            char *s = *str - n + pos;
            while (*s)
                *d++ = *s++;
            *d = 0;
            return;
        }
        char *p = new char[strlen(*str) + n + 1];
        if (!p)
            return;
        memcpy(p, *str, pos);
        memcpy(p + pos + n, *str + pos, len - pos + 1);
        if (*str)
        {
            delete *str;
            *str = 0;
        }
        *str = p;
    }
    else if (n > 0)
    {
        *str = new char[n + 1];
        if (*str)
            memset(*str, 0, n + 1);
    }
}

/* 0x1001c5b0: finds pat in s, without case. RETAIL BUG: the test of the
 * first letter compares the absolute difference with -32, thus only the
 * same case finds a start (docs/RETAIL_BUGS.md). */
const char *ib_StrIStr(const char *s, const char *pat)
{
    int n = ibs_Len(pat);
    for (;;)
    {
        while (*s)
        {
            int d = *s - *pat;
            if (d < 0)
                d = -d;
            if (isalpha((unsigned char)*s))
            {
                if (d == 0 || d == -32)
                    break;
            }
            else if (d == 0)
                break;
            s++;
        }
        if (pat && !_mbsnbicmp((const unsigned char *)s, (const unsigned char *)pat, n))
            return s;
        if (!*s || !*++s)
            return 0;
    }
}

/* 0x1001c650: 1 when UTF-8 text has a character above 0xff */
int ib_HasWide(const char *s)
{
    if (!g_Utf8)
        return 0;
    if (!s)
        return 0;
    int n = strlen(s);
    unsigned short *w = (unsigned short *)new char[n * 2 + 2];
    if (w)
    {
        if (ib_Utf8ToWide((const unsigned char *)s, n + 1, w, n + 1))
        {
            for (int i = 0; i < n; i++)
            {
                if (w[i] & 0xff00)
                {
                    delete w;
                    return 1;
                }
            }
        }
        delete w;
    }
    return 0;
}

/* 0x1001c6e0: the font that [FONTMAP] gives for a character */
const char *ib_BlockFont(unsigned short ch, int fixed)
{
    for (IBBLOCK *b = g_Blocks; b->name; b++)
    {
        if (ch >= b->first && ch <= b->last)
        {
            if (fixed)
            {
                if (!ibs_Len(b->fixed))
                    return 0;
                return b->fixed;
            }
            if (!ibs_Len(b->prop))
                return 0;
            return b->prop;
        }
    }
    return 0;
}

static __forceinline int ib_IsLeap(int y)
{
    return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

/* 0x1001c750: an HTTP date (RFC 1123, RFC 850 or asctime) to seconds from
 * 1970 */
long ib_ParseDate(const char *date)
{
    long t = 0;
    char *day, *mon, *year, *hh, *mm, *ss;
    char *buf = new char[ibs_Len(date) + 1];
    strcpy(buf, date);
    char *tok = strtok(buf, " \t");
    if ((tok && (!_mbsnbicmp((unsigned char *)tok, (const unsigned char *)"Monday", 6)
                 || !_mbsnbicmp((unsigned char *)tok, (const unsigned char *)"Tuesday", 7)
                 || !_mbsnbicmp((unsigned char *)tok, (const unsigned char *)"Wednesday", 9)
                 || !_mbsnbicmp((unsigned char *)tok, (const unsigned char *)"Thursday", 8)))
        || !ib_StrNICmp(tok, "Friday", 6)
        || !ib_StrNICmp(tok, "Saturday", 8)
        || !ib_StrNICmp(tok, "Sunday", 6))
    {
        strtok(0, " ,\t");
        day = strtok(0, " -\t");
        mon = strtok(0, " -\t");
        year = strtok(0, " \t");
        hh = strtok(0, " :\t");
        mm = strtok(0, " :\t");
        ss = strtok(0, " \t");
    }
    else if (tok[3] == ',')
    {
        day = strtok(0, " \t");
        mon = strtok(0, " \t");
        year = strtok(0, " \t");
        hh = strtok(0, " :\t");
        mm = strtok(0, " :\t");
        ss = strtok(0, " \t");
    }
    else
    {
        day = strtok(0, " \t");
        mon = strtok(0, " \t");
        hh = strtok(0, " :\t");
        mm = strtok(0, " :\t");
        ss = strtok(0, " \t");
        year = strtok(0, " \t");
    }
    int y = atol(year);
    for (int i = 1970; i < y; i++)
    {
        t += 365 * 86400;
        if (ib_IsLeap(i))
            t += 86400;
    }
    if (mon && !_mbsnbicmp((unsigned char *)mon, (const unsigned char *)"Jan", 3))
        ;
    else if (mon && !_mbsnbicmp((unsigned char *)mon, (const unsigned char *)"Feb", 3))
        t += 31 * 86400;
    else
    {
        if (ib_IsLeap(y))
            t += 86400;
        if (mon && !_mbsnbicmp((unsigned char *)mon, (const unsigned char *)"Mar", 3))
            t += 59 * 86400;
        else if (mon && !_mbsnbicmp((unsigned char *)mon, (const unsigned char *)"Apr", 3))
            t += 90 * 86400;
        else if (mon && !_mbsnbicmp((unsigned char *)mon, (const unsigned char *)"May", 3))
            t += 120 * 86400;
        else if (mon && !_mbsnbicmp((unsigned char *)mon, (const unsigned char *)"Jun", 3))
            t += 151 * 86400;
        else if (!ib_StrNICmp(mon, "Jul", 3))
            t += 181 * 86400;
        else if (!ib_StrNICmp(mon, "Aug", 3))
            t += 212 * 86400;
        else if (!ib_StrNICmp(mon, "Sep", 3))
            t += 243 * 86400;
        else if (!ib_StrNICmp(mon, "Oct", 3))
            t += 273 * 86400;
        else if (!ib_StrNICmp(mon, "Nov", 3))
            t += 304 * 86400;
        else if (!ib_StrNICmp(mon, "Dec", 3))
            t += 334 * 86400;
    }
    t += (atol(day) - 1) * 86400;
    t += atol(hh) * 3600;
    t += atol(mm) * 60;
    t += atol(ss);
    delete buf;
    return t;
}

/* 0x1001cbd0: adds a font name of the pages */
void ibcfg_AddFont(const char *name, int font)
{
    IBFONTNAME e;
    if (!name)
        e.name = (char *)name;
    else
    {
        e.name = new char[strlen(name) + 1];
        strcpy(e.name, name);
    }
    e.font = font;
    g_FontMap.Add(0, &e);
}
