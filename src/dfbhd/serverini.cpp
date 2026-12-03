// serverini.cpp -- the ban list of the server in a text file ("VERSION 1",
// then "BAN <id> <name>" lines; "//" starts a comment): its load and its
// save.
// Reconstructed for dfsrc from dfbhd.exe (0x4865a0..0x487190). The name of
// the file is ours.

#include <windows.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"

extern "C" {
int ReadTextLine(char *text, char **next, char *line, int size); // 0x4863c0 (novaworld.cpp)
int SplitWords(char *text, char *out, char **words);         // 0x486450 (novaworld.cpp)
NAMEVALUE *NameValueAdd(NAMELIST *list, char *name, char *value); // 0x4861c0 (novaworld.cpp)
extern char g_NoText[];                                      // 0x71e014, "" (dcb.cpp)

NAMELIST *NameListLoad(char *file);
}

// Is a the text b (the case ignored)? 0 for no text.
inline int SameText(char *a, char *b)
{
    if (!a || !b)
        return 0;
    for (; *a; a++, b++) {
        if (!*b || toupper(*a) != toupper(*b))
            break;
    }
    return !*a && !*b;
}

// 0x4865a0: the ban list of the file (0 when the file cannot be read or
// is not of the version 1).
// near: registers of the file and the size; retail tests the size read
// before the free of the error path.
NAMELIST *NameListLoad(char *file)
{
    HFILE f;
    long size;
    char *text;
    char *next;
    char *c;
    int version;
    int n;
    DWORD err;
    char *v;
    NAMELIST *list;
    char *words[64];
    char line[0x800];
    char msg[0x200];
    char buf[0x800];

    if (!file)
        return 0;
    f = _lopen(file, OF_READ);
    if (f == HFILE_ERROR)
        return 0;
    size = _llseek(f, 0, FILE_END);
    if (size != -1 && _llseek(f, 0, FILE_BEGIN) >= 0) {
        text = (char *)malloc(size + 1);
        if (text) {
            memset(text, 0, size + 1);
            n = _hread(f, text, size);
            if (n == -1) {
                err = GetLastError();
                FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 0, err,
                              MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), msg, sizeof(msg), 0);
                goto fail;
            }
            if (n == size)
                goto read;
fail:
            free(text);
        }
    }
    _lclose(f);
    return 0;
read:
    _lclose(f);
    text[size] = 0;
    version = 0;
    next = text;
    while (ReadTextLine(next, &next, line, sizeof(line)) >= 0) {
        c = strstr(line, "//");
        if (c)
            *c = 0;
        n = SplitWords(line, buf, words);
        if (n > 0 && n > 1 && SameText(words[0], "VERSION"))
            version = atoi(words[1]);
    }
    if (version != 1) {
        free(text);
        return 0;
    }
    list = (NAMELIST *)malloc(sizeof(NAMELIST));
    if (!list) {
        free(text);
        return 0;
    }
    memset(list, 0, sizeof(NAMELIST));
    list->head = 0;
    list->tail = 0;
    list->count = 0;
    next = text;
    while (ReadTextLine(next, &next, line, sizeof(line)) >= 0) {
        c = strstr(line, "//");
        if (c)
            *c = 0;
        n = SplitWords(line, buf, words);
        if (n > 0 && n > 1 && SameText(words[0], "BAN")) {
            v = n > 2 ? words[2] : g_NoText;
            if (*words[1])
                NameValueAdd(list, words[1], v);
        }
    }
    free(text);
    return list;
}
