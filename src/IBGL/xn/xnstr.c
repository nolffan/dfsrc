/* xnstr.c -- NovaLogic's xn library: string functions.
 *
 * Every function accepts NULL pointers and returns a neutral value for
 * them. The sizes are buffer sizes in bytes, the terminating NUL included.
 */
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "xn.h"

/* 0x1000cb10 */
void xnstr_Copy(char *dst, const char *src, int size)
{
    if (dst == NULL || size < 1)
        return;
    if (src == NULL) {
        *dst = 0;
        return;
    }
    while (size > 1 && *src) {
        *dst++ = *src++;
        size--;
    }
    *dst = 0;
}

/* 0x1000cb50: appends src; 1 if all of src fits */
/* NEAR (94 vs 92 bytes): in retail the else arm loads s from the stack
 * slot of the dst parameter (the original dst), and the walk uses dst's
 * register. A separate walker (d = dst, also as an initializer or a for
 * loop), s = src before the if, `s = dst` as an initializer, and
 * `return (src == NULL || *s == 0)` do not give it (cl 8799 probes). */
int xnstr_Cat(char *dst, const char *src, int size)
{
    const char *s;

    if (dst == NULL)
        return 0;
    while (*dst) {
        dst++;
        size--;
    }
    if (src != NULL) {
        s = src;
        while (*s && size > 1) {
            *dst++ = *s++;
            size--;
        }
    } else
        s = dst;
    *dst = 0;
    if (src == NULL || *s == 0)
        return 1;
    return 0;
}

/* 0x1000cbb0: 1 if a and b are the same, case aside */
int xnstr_SameNoCase(const char *a, const char *b)
{
    if (a == NULL || b == NULL)
        return 0;
    while (*a) {
        if (*b == 0)
            break;
        if (toupper(*a) != toupper(*b))
            break;
        a++;
        b++;
    }
    if (*a != 0 || *b != 0)
        return 0;
    return 1;
}

/* 0x1000cc10: 1 if s starts with prefix (case-insensitive); *rest is
 * where the compare stopped */
int xnstr_MatchNoCase(const char *s, const char *prefix, const char **rest)
{
    if (rest != NULL)
        *rest = s;
    if (s == NULL)
        return 0;
    if (prefix == NULL)
        return 0;
    while (*s && *prefix) {
        if (toupper(*s) != toupper(*prefix))
            break;
        s++;
        prefix++;
    }
    if (rest != NULL)
        *rest = s;
    return *prefix == 0;
}

/* 0x1000cc90: 1 if s ends with suffix */
int xnstr_EndsWith(const char *s, const char *suffix)
{
    int n1 = strlen(s);
    int n2 = strlen(suffix);
    const char *p1 = s + n1 - 1;
    const char *p2 = suffix + n2 - 1;

    while (n1 > 0 && n2 > 0) {
        if (*p1 != *p2)
            return 0;
        p1--;
        p2--;
        n1--;
        n2--;
    }
    return n2 == 0;
}

/* 0x1000ccf0: 1 if s ends with suffix (case-insensitive) */
int xnstr_EndsWithNoCase(const char *s, const char *suffix)
{
    int n1 = strlen(s);
    int n2 = strlen(suffix);
    const char *p1 = s + n1 - 1;
    const char *p2 = suffix + n2 - 1;

    while (n1 > 0 && n2 > 0) {
        char c = toupper(*p1);
        if (c != (char)toupper(*p2))
            return 0;
        p1--;
        p2--;
        n1--;
        n2--;
    }
    return n2 == 0;
}

/* Splits a command line into words at white space (quotes group words; the
 * quotes are dropped). The words are copied to buf, and argv gets a pointer
 * to each. Returns the number of words. */
/* 0x1000cd70 */
int xnstr_SplitArgs(const char *src, char *buf, char **argv)
{
    int inword = 0;
    int inquote;
    int count;

    if (src == NULL)
        return 0;
    if (buf == NULL)
        return 0;
    if (argv == NULL)
        return 0;
    inquote = 0;
    count = 0;
    while (*src) {
        if (isspace(*src) && !inquote) {
            if (inword) {
                *buf++ = 0;
                inword = 0;
            }
        } else {
            if (!inword) {
                count++;
                *argv++ = buf;
                inword = 1;
            }
            if (*src == '"')
                inquote = !inquote;
            else if (*src == '\\')
                *buf++ = *src;
            else
                *buf++ = *src;
        }
        src++;
    }
    if (inword)
        *buf = 0;
    return count;
}

/* 0x1000ce50: copies one line of src (to CR LF, LF or the end) into dst;
 * *next is the start of the next line. Returns the length, or -1. */
int xnstr_GetLine(const char *src, const char **next, char *dst, int size)
{
    const char *p;
    int n;

    if (src == NULL)
        return -1;
    if (dst == NULL)
        return -1;
    if (size < 1)
        return -1;
    p = src;
    if (*p == 0) {
        if (next != NULL)
            *next = src;
        return -1;
    }
    n = 0;
    while (1) {
        if (size <= 1 || *p == 0 || *p == '\n')
            break;
        if (*p == '\r') {
            if (p[1] == '\n')
                n++;
            break;
        }
        *dst++ = *p++;
        n++;
        size--;
    }
    *dst = 0;
    if (next != NULL) {
        if (*p == 0)
            *next = src + n;
        else
            *next = src + n + 1;
    }
    return n;
}

/* 0x1000cee0: strstr, case-insensitive */
char *xnstr_FindNoCase(const char *s, const char *sub)
{
    const char *p = s;
    const char *a, *b;
    char c;

    while (*p) {
        a = p;
        b = sub;
        while (*a) {
            c = *b;
            if (c == 0)
                break;
            if (toupper(*a) != toupper(c))
                break;
            a++;
            b++;
        }
        if (*b == 0)
            return (char *)p;
        p++;
    }
    return NULL;
}

/* 0x1000cf50: the last match of sub in s, case-insensitive */
char *xnstr_FindLastNoCase(const char *s, const char *sub)
{
    char *p, *q;

    if (s == NULL)
        return NULL;
    if (sub == NULL)
        return NULL;
    p = xnstr_FindNoCase(s, sub);
    if (p == NULL)
        return NULL;
    while (1) {
        q = xnstr_FindNoCase(p + 1, sub);
        if (q == NULL)
            break;
        p = q;
    }
    return p;
}

/* 0x1000cfa0: replaces each find in str with repl, in place. Returns the
 * number of replacements. */
int xnstr_Replace(char *str, const char *find, const char *repl)
{
    int count = 0;
    int diff = strlen(repl) - strlen(find);
    const char *f, *s;
    char *src, *dst;
    int n, i;

    while (*str) {
        for (f = find, s = str; *s && *s == *f; s++, f++)
            ;
        if (*f == 0) {
            count++;
            n = strlen(str) - strlen(find) + 1;
            if (diff != 0 && n != 0) {
                if (diff > 0) {
                    src = str + strlen(str) + 1;
                    dst = src + diff;
                    for (i = n; i >= 0; i--)
                        *dst-- = *src--;
                } else {
                    dst = str + strlen(repl);
                    src = str + strlen(find);
                    for (i = 0; i <= n; i++)
                        *dst++ = *src++;
                }
            }
            for (f = repl, dst = str; *f; )
                *dst++ = *f++;
            str += strlen(repl);
        } else
            str++;
    }
    return count;
}

/* 0x1000d0d0: xnstr_Replace, case-insensitive */
int xnstr_ReplaceNoCase(char *str, const char *find, const char *repl)
{
    int count = 0;
    int diff = strlen(repl) - strlen(find);
    const char *f, *s;
    char *src, *dst;
    int n, i;

    while (*str) {
        for (f = find, s = str; *s && toupper(*s) == toupper(*f); s++, f++)
            ;
        if (*f == 0) {
            count++;
            n = strlen(str) - strlen(find) + 1;
            if (diff != 0 && n != 0) {
                if (diff > 0) {
                    src = str + strlen(str) + 1;
                    dst = src + diff;
                    for (i = n; i >= 0; i--)
                        *dst-- = *src--;
                } else {
                    dst = str + strlen(repl);
                    src = str + strlen(find);
                    for (i = 0; i <= n; i++)
                        *dst++ = *src++;
                }
            }
            for (f = repl, dst = str; *f; )
                *dst++ = *f++;
            str += strlen(repl);
        } else
            str++;
    }
    return count;
}

/* 0x1000d230: n in decimal with a comma every three digits */
char *xnstr_FormatNumber(char *buf, int size, int n)
{
    char tmp[512];
    int digits, d;

    if (buf == NULL)
        return NULL;
    if (size < 1)
        return buf;
    *buf = 0;
    if (n == 0) {
        xnstr_Cat(buf, "0", size);
        return buf;
    }
    digits = 0;
    do {
        d = n % 10;
        n /= 10;
        if (digits == 3) {
            xnstr_Cat(buf, ",", size);
            digits = 0;
        }
        sprintf(tmp, "%c", d + '0');
        xnstr_Cat(buf, tmp, size);
        digits++;
    } while (n);
    xnmem_Reverse(buf, strlen(buf));
    return buf;
}

/* 0x1000d320: removes the quotes around s; 1 if it had them */
int xnstr_Unquote(char *s)
{
    int len = strlen(s);

    if (len >= 2 && s[0] == '"' && s[len - 1] == '"') {
        s[len - 1] = 0;
        len--;
        xnmem_Copy(s, s + 1, len);
        return 1;
    }
    return 0;
}
