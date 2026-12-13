/* url.cpp -- IBrowse.dll: the URLs: split a URL into its parts.
 * 0x1001b4c0.. in the retail DLL.
 */
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <mbstring.h>
#include "ibrowse.h"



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
    const char *p = s;
    int n = ibs_Len(pat);
    for (;;)
    {
        while (*p)
        {
            int d = *p - *pat;
            if (d < 0)
                d = -d;
            if (isalpha((unsigned char)*p))
            {
                if (d == 0 || d == -32)
                    break;
            }
            else if (d == 0)
                break;
            p++;
        }
        if (pat && !_mbsnbicmp((const unsigned char *)p, (const unsigned char *)pat, n))
            return p;
        if (!*p || !*++p)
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

/* 0x10042758: the blocks of Unicode and the font of each ([FONTMAP]) */
IBBLOCK g_Blocks[] = {
    { "Latin-1 Supplement", 0x0080, 0x00ff, 1 },
    { "Latin Extended-A", 0x0100, 0x017f, 2 },
    { "Latin Extended-B", 0x0180, 0x024f, 3 },
    { "IPA Extensions", 0x0250, 0x02af, 4 },
    { "Spacing Modifier Letters", 0x02b0, 0x02ff, 5 },
    { "Combining Diacritical Marks", 0x0300, 0x036f, 6 },
    { "Greek", 0x0370, 0x03ff, 7 },
    { "Cyrillic", 0x0400, 0x04ff, 9 },
    { "Cyrillic Supplement", 0x0500, 0x052f, 9 },
    { "Armenian", 0x0530, 0x058f, 10 },
    { "Hebrew", 0x0590, 0x05ff, 11 },
    { "Arabic", 0x0600, 0x06ff, 13 },
    { "Syriac", 0x0700, 0x074f, 71 },
    { "Thaana", 0x0780, 0x07bf, 72 },
    { "Devanagari", 0x0900, 0x097f, 15 },
    { "Bengali", 0x0980, 0x09ff, 16 },
    { "Gurmukhi", 0x0a00, 0x0a7f, 17 },
    { "Gujarati", 0x0a80, 0x0aff, 18 },
    { "Oriya", 0x0b00, 0x0b7f, 19 },
    { "Tamil", 0x0b80, 0x0bff, 20 },
    { "Telugu", 0x0c00, 0x0c7f, 21 },
    { "Kannada", 0x0c80, 0x0cff, 22 },
    { "Malayalam", 0x0d00, 0x0d7f, 23 },
    { "Sinhala", 0x0d80, 0x0dff, 73 },
    { "Thai", 0x0e00, 0x0e7f, 24 },
    { "Lao", 0x0e80, 0x0eff, 25 },
    { "Tibetan", 0x0f00, 0x0fff, 70 },
    { "Myanmar", 0x1000, 0x109f, 74 },
    { "Georgian", 0x10a0, 0x10ff, 26 },
    { "Hangul Jamo", 0x1100, 0x11ff, 28 },
    { "Ethiopic", 0x1200, 0x137f, 75 },
    { "Cherokee", 0x13a0, 0x13ff, 76 },
    { "Unified Canadian Aboriginal Syllabic", 0x1400, 0x167f, 77 },
    { "Ogham", 0x1680, 0x169f, 78 },
    { "Runic", 0x16a0, 0x16ff, 79 },
    { "Tagalog", 0x1700, 0x171f, 28 },
    { "Hanunoo", 0x1720, 0x173f, 28 },
    { "Buhid", 0x1740, 0x175f, 28 },
    { "Tagbanwa", 0x1760, 0x177f, 28 },
    { "Khmer", 0x1780, 0x17ff, 80 },
    { "Mongolian", 0x1800, 0x18af, 81 },
    { "Latin Extended Additional", 0x1e00, 0x1eff, 29 },
    { "Greek Extended", 0x1f00, 0x1fff, 30 },
    { "General Puncuation", 0x2000, 0x206f, 31 },
    { "Superscripts and Subscripts", 0x2070, 0x209f, 32 },
    { "Currency Symbols", 0x20a0, 0x20cf, 33 },
    { "Combining Diacritical Marks for Symbols", 0x20d0, 0x20ff, 34 },
    { "Letterlike Symbols", 0x2100, 0x214f, 35 },
    { "Number Forms", 0x2150, 0x218f, 36 },
    { "Arrows", 0x2190, 0x21ff, 37 },
    { "Mathmatical Operators", 0x2200, 0x22ff, 38 },
    { "Miscellaneous Technical", 0x2300, 0x23ff, 39 },
    { "Control Pictures", 0x2400, 0x243f, 40 },
    { "Optical Character Recognition", 0x2440, 0x245f, 41 },
    { "Enclosed Alphanumerics", 0x2460, 0x24ff, 42 },
    { "Box Drawing", 0x2500, 0x257f, 43 },
    { "Block Elements", 0x2580, 0x259f, 44 },
    { "Geometric Shapes", 0x25a0, 0x25ff, 45 },
    { "Miscellaneous Symbols", 0x2600, 0x26ff, 46 },
    { "Dingbats", 0x2700, 0x27bf, 47 },
    { "Micellaneous Mathmatical Symbols-A", 0x27c0, 0x27ef, 47 },
    { "Supplemental Arrows-A", 0x27f0, 0x27ff, 47 },
    { "Braille Patterns", 0x2800, 0x28ff, 82 },
    { "Supplemental Arrows-B", 0x2900, 0x297f, 47 },
    { "Micellaneous Mathmatical Symbols-A", 0x2900, 0x29ff, 47 },
    { "Suplemental Mathmatical Operators", 0x2a00, 0x2aff, 47 },
    { "CJK Radicals Supplement", 0x27c0, 0x27ef, 59 },
    { "Kangxi Radicals", 0x2f00, 0x2fdf, 59 },
    { "Ideographic Description Characters", 0x2ff0, 0x2fff, 59 },
    { "CJK Symbols and Punctuation", 0x3000, 0x303f, 48 },
    { "Hiragana", 0x3040, 0x309f, 49 },
    { "Katakana", 0x30a0, 0x30ff, 50 },
    { "Bopomofo", 0x3100, 0x312f, 51 },
    { "Hangul Compatibility Jamo", 0x3130, 0x318f, 52 },
    { "Kanbun", 0x3190, 0x319f, 53 },
    { "Bopomofo Extended", 0x31a0, 0x31bf, 51 },
    { "Enclosed CJK Letters and Months", 0x3200, 0x32ff, 54 },
    { "CJK Compatibility", 0x3300, 0x33ff, 55 },
    { "CJK Unified Ideographs Extension A", 0x3400, 0x4dbf, 59 },
    { "CJK Unified Ideographs", 0x4e00, 0x9faf, 59 },
    { "Yi Syllables", 0xa000, 0xa48f, 83 },
    { "Yi Radicals", 0xa490, 0xa4cf, 83 },
    { "Hangul Syllables", 0xac00, 0xd7af, 56 },
    { "CJK Compatibility Ideographs", 0xf900, 0xfaff, 61 },
    { 0, 0x0000, 0x0000, 0 },
};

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
