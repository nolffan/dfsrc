/* ibutil.cpp -- IBrowse.dll: small helpers: the input hooks, a string
 * copy, UTF-8, the HTTP date and the string compares that accept null.
 * 0x1001aec0..0x1001b2f9 in the retail DLL.
 */
#include <stdio.h>
#include <time.h>
#include <mbstring.h>
#include "ibrowse.h"

/* 0x1001aec0 */
void ib_SetMouseHook(IBInputHook *h)
{
    g_Browser->SetMouseHook(h);
}

/* 0x1001aee0 */
void ib_SetKeyHook(IBInputHook *h)
{
    g_Browser->SetKeyHook(h);
}

/* 0x1001af00 */
int ib_StrDup(const char *s, char **out)
{
    *out = ibs_Dup(s);
    return 0;
}

/* 0x1001af50: UTF-8 to UTF-16 (1 to 3 bytes a character); 0 on bad text */
int ib_Utf8ToWide(const unsigned char *src, int srclen, unsigned short *dst, int dstlen)
{
    const unsigned char *p = src;
    unsigned short *d = dst;
    int n = srclen < dstlen ? srclen : dstlen;
    const unsigned char *end = src + n;
    while (p < end)
    {
        unsigned short c = *p;
        if (c < 0x80)
        {
            p++;
            *d = c;
        }
        else
        {
            if (c < 0xc0 || c > 0xfd)
                return 0;
            if ((c & 0xf0) == 0xe0)
            {
                unsigned short c1 = p[1];
                unsigned short c2 = p[2];
                if ((c1 & 0xc0) != 0x80)
                    return 0;
                if ((c2 & 0xc0) != 0x80)
                    return 0;
                *d = (((c << 6) | (c1 & 0x3f)) << 6) | (c2 & 0x3f);
                p += 3;
            }
            else
            {
                if ((c & 0xe0) != 0xc0)
                    return 0;
                unsigned short c1 = p[1];
                if ((c1 & 0xc0) != 0x80)
                    return 0;
                *d = ((c & 0x1f) << 6) | (c1 & 0x3f);
                p += 2;
            }
        }
        d++;
    }
    return n;
}

/* 0x1001b030: the next character of UTF-8 text */
const unsigned char *ib_Utf8Next(const unsigned char *p)
{
    if (!p)
        return p;
    unsigned char c = *p;
    if (!c)
        return p;
    if (c >= 0x80 && c >= 0xc0 && c <= 0xfd)
    {
        if ((c & 0xf0) == 0xe0)
        {
            if ((*++p & 0xc0) == 0x80 && (p[1] & 0xc0) == 0x80)
                return p + 2;
            return p;
        }
        if ((c & 0xe0) == 0xc0)
        {
            if ((*++p & 0xc0) == 0x80)
                return p + 1;
            return p;
        }
    }
    return p + 1;
}

/* 0x1001b0a0 */
int ib_IsSpace(char c)
{
    if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
        return 1;
    return 0;
}

/* 0x1001b0c0: "Sun, 01 Jan 2003 12:00:00 GMT" */
int ib_HttpDate(long t, char *out, unsigned size)
{
    const char *months[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                               "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    struct tm *tm = gmtime(&t);

    *out = 0;
    switch (tm->tm_wday)
    {
    case 0: strcat(out, "Sun, "); break;
    case 1: strcat(out, "Mon, "); break;
    case 2: strcat(out, "Tue, "); break;
    case 3: strcat(out, "Wed, "); break;
    case 4: strcat(out, "Thu, "); break;
    case 5: strcat(out, "Fri, "); break;
    case 6: strcat(out, "Sat, "); break;
    }
    sprintf(out + 5, "%02d %s %04d %02d:%02d:%02d GMT", tm->tm_mday,
            months[tm->tm_mon], tm->tm_year + 1900, tm->tm_hour, tm->tm_min,
            tm->tm_sec);
    return 0;
}

/* 0x1001b280 */
int ib_StrCmp(const char *a, const char *b)
{
    if (!a)
        return b != 0;
    if (!b)
        return -1;
    return _mbscmp((const unsigned char *)a, (const unsigned char *)b);
}

/* 0x1001b2b0 */
int ib_StrNICmp(const char *a, const char *b, size_t n)
{
    if (!a)
        return b != 0;
    if (!b)
        return -1;
    return _mbsnbicmp((const unsigned char *)a, (const unsigned char *)b, n);
}

/* 0x1001b2e0 */
unsigned ib_strlen(const char *s)
{
    if (!s)
        return 0;
    return strlen(s);
}
