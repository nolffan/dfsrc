/* gateapi.c -- the in-game browser interface ("GATEAPI"): the text
   functions (lines, tokens, numbers) and the interface to the browser.
   dfbhdlc.exe does not have this object. Reconstructed for dfsrc from
   dfbhd.exe (0x5b8cd0..0x5baaf0). Plain /O2: the code has no frame
   pointers, and /G6 changes the instruction order. */

#include <ctype.h>
#include <string.h>
#include "gateapi.h"

/* 0x5b8cd0 (near: retail saves ebx, esi and edi before the first test;
   registers): copies the first line of s (at most size - 1 characters) to
   line; *next is the start of the next line. The length, or -1. */
int gate_ReadLine(char *s, char **next, char *line, int size)
{
    char *p;
    int n;

    if (!s)
        return -1;
    if (!line)
        return -1;
    if (size < 1)
        return -1;
    if (!*s) {
        if (next)
            *next = s;
        return -1;
    }
    p = s;
    n = 0;
    while (size > 1 && *p && *p != '\n') {
        if (*p == '\r') {
            if (p[1] == '\n')
                n++;
            break;
        }
        *line++ = *p++;
        n++;
        size--;
    }
    *line = 0;
    if (next)
        *next = s + n + 1;
    return n;
}

/* 0x5b8d60 (near: registers): splits s into words (a word in quotes can have spaces) in
   buf; argv gets the start of each word. The number of words. */
int gate_Tokenize(char *s, char *buf, char **argv)
{
    char *p;
    int word;
    int quote;
    int n;

    p = buf;
    word = 0;
    if (!s)
        return 0;
    if (!buf)
        return 0;
    if (!argv)
        return 0;
    quote = 0;
    n = 0;
    while (*s) {
        if (!isspace(*s) || quote) {
            if (!word) {
                *argv++ = p;
                n++;
                word = 1;
            }
            if (*s == '"')
                quote = !quote;
            else if (*s == '\\')
                *p++ = '\\';
            else
                *p++ = *s;
        } else if (word) {
            *p++ = 0;
            word = 0;
        }
        s++;
    }
    if (word)
        *p = 0;
    return n;
}

/* 0x5b8e40: 1 if a and b are equal (the case is ignored). */
int gate_StrEqual(const char *a, const char *b)
{
    if (a && b) {
        for (; *a && *b; a++, b++) {
            if (toupper(*a) != toupper(*b))
                break;
        }
        if (!*a && !*b)
            return 1;
    }
    return 0;
}

/* 0x5b8ea0: a character constant ('c'). */
int gate_CharConst(char *s, int *value, int *len)
{
    if (*s != '\'')
        return 0;
    if (!s[1])
        return 0;
    if (s[2] != '\'')
        return 0;
    *value = s[1];
    if (len)
        *len = 3;
    return 1;
}

/* 0x5b8ee0..0x5baaf0: todo. */
