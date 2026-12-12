/* buf.c -- a growing text buffer (the "BUF memory buffer" blocks) */
#include <string.h>
#include <ctype.h>
#include "xn.h"
#include "buf.h"

const char *BUF_szNewLine = "\r\n";     /* 0x1001f040 */

/* 0x10001000 */
void BUF_Init(BUF *b, int grow, const char *name)
{
    if (b == NULL)
        return;
    if (grow < 1)
        grow = 1;
    b->grow = grow;
    b->data = NULL;
    b->alloc = 0;
    b->len = 0;
    b->pos = 0;
    if (name != NULL)
        xnstr_Copy(b->name, name, sizeof(b->name));
    else
        xnstr_Copy(b->name, "UNNAMED", sizeof(b->name));
}

/* 0x10001050: makes the text shorter (never longer) */
void BUF_Truncate(BUF *b, int len)
{
    if (b == NULL)
        return;
    if (len > b->len)
        len = b->len;
    if (b->pos > len)
        b->pos = len;
    b->len = len;
    if (b->data != NULL)
        b->data[len] = 0;
}

/* 0x10001080: makes the buffer size + 1 bytes (keeps the text) */
int BUF_SetSize(BUF *b, int size)
{
    char *p;

    if (b == NULL)
        return -1;
    if (size < 0)
        return -1;
    if (b->alloc == size)
        return 0;
    if (size == 0) {
        if (b->data != NULL)
            xnmem_Free(b->data);
        b->data = NULL;
        b->alloc = 0;
        return 0;
    }
    if (g_xnet == NULL)
        return -1;
    p = (char *)xnmem_Allocate(g_xnet->pool, size + 1, 0, "BUF memory buffer");
    if (p == NULL)
        return -1;
    if (b->data != NULL) {
        if (size <= b->len)
            memcpy(p, b->data, size);
        else {
            memcpy(p, b->data, b->len);
            if (size - b->alloc > 0)
                memset(p + b->len, 0, size - b->len);
        }
        p[size] = 0;
        xnmem_Free(b->data);
        b->data = p;
        b->alloc = size;
        return 0;
    }
    memset(p, 0, size + 1);
    b->data = p;
    b->alloc = size;
    return 0;
}

/* Replaces each find (any case) in the text with repl. Returns the number
 * of replacements. (retail: after a replacement it does not examine the
 * next character) */
/* 0x100011a0 */
int BUF_ReplaceNoCase(BUF *b, const char *find, const char *repl)
{
    char *p, *q;
    const char *f;
    int pos, count, diff, repllen, findlen, n, size, need, i;
    char *src, *dst;

    if (b == NULL)
        return 0;
    if (find == NULL)
        return 0;
    if (repl == NULL)
        return 0;
    p = b->data;
    if (p == NULL)
        return 0;
    findlen = strlen(find);
    repllen = strlen(repl);
    count = 0;
    pos = 0;
    diff = repllen - findlen;
    while (*p) {
        for (f = find, q = p; *q; q++, f++)
            if (toupper(*q) != toupper(*f))
                break;
        if (*f == 0) {
            n = strlen(p) - findlen + 1;
            if (diff != 0 && n != 0) {
                if (diff > 0) {
                    need = b->len + diff;
                    if (need >= b->alloc) {
                        for (size = b->grow; size < need; size += b->grow)
                            ;
                        if (BUF_SetSize(b, size) < 0)
                            return count;
                        p = b->data + pos;
                    }
                    src = p + strlen(p);
                    dst = src + diff;
                    for (i = n; i >= 0; i--)
                        *dst-- = *src--;
                    b->len += diff;
                } else {
                    dst = p + repllen;
                    src = p + findlen;
                    for (i = n; i >= 0; i--)
                        *dst++ = *src++;
                    b->len += diff;
                }
            }
            for (f = repl, q = p; *f; )
                *q++ = *f++;
            pos += repllen;
            p += repllen;
            count++;
        }
        p++;
        pos++;
    }
    return count;
}

/* 0x10001380: strstr, case-insensitive */
char *BUF_FindNoCase(const char *s, const char *sub)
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
                return (char *)p;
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

/* 0x100013f0: frees the buffer. (retail: it does not clear len) */
void BUF_Reset(BUF *b)
{
    if (b == NULL)
        return;
    if (b->alloc != 0) {
        if (b->data != NULL)
            xnmem_Free(b->data);
        b->data = NULL;
        b->alloc = 0;
    }
    b->pos = 0;
}

/* 0x10001430: writes n bytes at pos. Returns n */
int BUF_Write(BUF *b, const void *src, int n)
{
    int size, r;

    if (b == NULL)
        return -1;
    if (src == NULL)
        return -1;
    if (n < 0)
        n = 0;
    if (b->pos + n > b->alloc) {
        size = b->alloc + b->grow;
        while (b->pos + n > size)
            size += b->grow;
        r = BUF_SetSize(b, size);
        if (r < 0)
            return r;
    }
    if (n != 0)
        memcpy(b->data + b->pos, src, n);
    r = b->pos + n;
    b->pos = r;
    if (r > b->len) {
        b->len = r;
        b->data[b->len] = 0;
    }
    return n;
}

/* 0x100014d0 */
int BUF_WriteString(BUF *b, const char *s)
{
    if (s == NULL)
        return -1;
    return BUF_Write(b, s, strlen(s));
}

/* 0x10001500: the text and a new line */
int BUF_WriteLine(BUF *b, const char *s)
{
    int n, r;

    if (s == NULL)
        return -1;
    n = BUF_Write(b, s, strlen(s));
    if (n < 0)
        return n;
    r = BUF_Write(b, BUF_szNewLine, strlen(BUF_szNewLine));
    if (r < 0)
        return r;
    return r + n;
}
