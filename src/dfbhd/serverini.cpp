// serverini.cpp -- the ban list of the server in a text file ("VERSION 1",
// then "BAN <id> <name>" lines; "//" starts a comment): its load and its
// save.
// Reconstructed for dfsrc from dfbhd.exe (0x4865a0..0x487190). The name of
// the file is ours.

#include <windows.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <io.h>
#include <fcntl.h>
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
// near (3 bytes less): 1. retail has the file in esi and the size in ebx
// (ours the reverse), and tests the size read after the jump of the error
// path. 2. retail has the free and `return 0` of a wrong version in its
// place (the test of list jumps back to it); ours puts it at the end.
// 3. the two inline copies of SameText have each other's form. Tried: one
// test with `||` (the block goes to the end), `if (version == 1) goto ok;`
// (worse), `else if (n == size) goto read;` (worse); two full blocks give
// two copies (12 bytes more).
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
bad:
        free(text);
        return 0;
    }
    list = (NAMELIST *)malloc(sizeof(NAMELIST));
    if (!list)
        goto bad;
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

// The rule of the head of the ban list (.data 0x63ca18).
char *g_BanRule = "//---------------------------------------------------\r\n";

// A line of the ban list file: the text goes through buf.
#define PUTLINE(f, buf, s) \
    strcpy(buf, s); \
    _hwrite(f, buf, strlen(buf))

// 0x4868e0: the save of the ban list into the file (an old file is cut to
// nothing first): the comments of the head, the version and the BAN
// lines (with the name of the player when there is one). The result is 0,
// or -1 when the file cannot be written.
int NAMELIST::Save(char *file)
{
    HANDLE h;
    int fd;
    HFILE f;
    NAMEVALUE *v;
    WIN32_FIND_DATA next;
    WIN32_FIND_DATA found;
    char buf[0x200];

    if (!file)
        return -1;
    h = FindFirstFile(file, &found);
    if (h != INVALID_HANDLE_VALUE) {
        if (FindNextFile(h, &next))
            FindClose(h);
        else if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            FindClose(h);
        else {
            FindClose(h);
            fd = _open(file, _O_WRONLY | _O_TRUNC);
            if (fd == -1)
                return -1;
            _close(fd);
        }
    }
    f = _lopen(file, OF_WRITE | OF_SHARE_EXCLUSIVE);
    if (f == HFILE_ERROR && (f = _lcreat(file, 0)) == HFILE_ERROR)
        return -1;
    PUTLINE(f, buf, g_BanRule);
    PUTLINE(f, buf, "// NovaLogic Ban List File\r\n");
    PUTLINE(f, buf, g_BanRule);
    PUTLINE(f, buf, "\r\n");
    PUTLINE(f, buf, "// This file contains a list of PCID's (Public Customer ID's)\r\n");
    PUTLINE(f, buf, "// that you, as a game server host, chose to exclude from\r\n");
    PUTLINE(f, buf, "// joining your game server.\r\n");
    PUTLINE(f, buf, "//\r\n");
    PUTLINE(f, buf, "// This file loads into memory when the game is run, and\r\n");
    PUTLINE(f, buf, "// is modified by the game server when people are BANNED or UNBANNED using\r\n");
    PUTLINE(f, buf, "// the BAN and UNBAN commands on the ~ command line in the game.\r\n");
    PUTLINE(f, buf, "//\r\n");
    PUTLINE(f, buf, "// Do not modify this file while the game is running!\r\n");
    PUTLINE(f, buf, "//\r\n");
    PUTLINE(f, buf, "// You must run your server as a NOVAWORLD server with the REQUIRES NOVAWORLD LOGIN\r\n");
    PUTLINE(f, buf, "// feature turned on for this ban list to operate.\r\n");
    PUTLINE(f, buf, "\r\n");
    PUTLINE(f, buf, "\r\n");
    sprintf(buf, "VERSION %ld\r\n", 1);
    _hwrite(f, buf, strlen(buf));
    PUTLINE(f, buf, "\r\n");
    PUTLINE(f, buf, "\r\n");
    PUTLINE(f, buf, "// Usage:  BAN \"<pcid goes here>\" \"<optional player name>\"\r\n");
    PUTLINE(f, buf, "//\r\n");
    PUTLINE(f, buf, "// Example:\r\n");
    PUTLINE(f, buf, "// BAN \"A-MM-WXXIB2\" \"Knightmare\"\r\n");
    PUTLINE(f, buf, "// BAN \"A-WC-WXXIAD\"\r\n");
    PUTLINE(f, buf, "\r\n");
    for (v = head; v; v = v->next) {
        if (*v->value)
            sprintf(buf, "BAN \"%s\" \"%s\"\r\n", v->name, v->value);
        else
            sprintf(buf, "BAN \"%s\"\r\n", v->name);
        _hwrite(f, buf, strlen(buf));
    }
    _lclose(f);
    return 0;
}
