// server.cpp -- the game server: the keys of the session, a list of
// names with values, the requests of the clients and the checks of the
// players (the CRC checks, the speed hack), the bans.
// Reconstructed for dfsrc from dfbhd.exe (0x4991e0..0x4a3320). The name
// of the file is ours.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "server.h"

extern "C" {
void NameListNew(int max);
void NameListAdd(char *name, int value);
void NameListFind(char *name);
void NameListNext(char *name, int *value);
}

// The keys of the session (0x20 bytes): the last six random keys.
struct SVRKEYS {
    unsigned int keys[6];                       // +0x00
    int index;                                  // +0x18
    unsigned int count;                         // +0x1c

    SVRKEYS()
    {
        memset(this, 0, sizeof(*this));
        Reset();
    }
    void Reset(void)
    {
        memset(keys, 0, sizeof(keys));
        count = 0;
        index = 0;
        Add(NewKey());
    }
    static unsigned int NewKey(void)
    {
        unsigned int key = GetTickCount();

        key += rand();
        return (key & 0xffffff) + 0x1000000;
    }
    void Add(unsigned int key)
    {
        keys[index] = key;
        if (count < 6)
            count++;
    }
};

// 0x4991e0
SVRKEYS g_ServerKeys;                                        // 0x9eaa10

// An entry of the list of names (0x24 bytes).
struct NAMEENTRY {
    char name[32];
    int value;                                  // +0x20
};

// A list of names with a value (in one block with the entries).
struct NAMELIST {
    NAMEENTRY *entries;                         // +0x00
    int count;                                  // +0x04
    int max;                                    // +0x08
    int cur;                                    // +0x0c, of NameListNext
};

NAMELIST *g_NameList;                                        // 0x9ed5f8

// 0x499240: a new list for max names.
void NameListNew(int max)
{
    NAMELIST *list;
    int size;

    if (g_NameList) {
        free(g_NameList);
        g_NameList = 0;
    }
    if (max < 1)
        max = 1;
    size = max * sizeof(NAMEENTRY) + sizeof(NAMELIST);
    list = (NAMELIST *)malloc(size);
    if (!list)
        return;
    memset(list, 0, size);
    list->entries = (NAMEENTRY *)(list + 1);
    list->max = max;
    list->count = 0;
    list->cur = -1;
    g_NameList = list;
}

// A copy of a text of at most size characters with its end.
static inline void CopyText(char *d, char *s, int size)
{
    if (d) {
        while (size > 1 && *s) {
            *d++ = *s++;
            size--;
        }
        *d = 0;
    }
}

// 0x4992c0: adds a name and its value to the list.
void NameListAdd(char *name, int value)
{
    NAMEENTRY *e;

    if (!name || !g_NameList || g_NameList->count >= g_NameList->max)
        return;
    e = &g_NameList->entries[g_NameList->count++];
    CopyText(e->name, name, 32);
    e->value = value;
}

// 0x499320: the next name of NameListNext is name.
void NameListFind(char *name)
{
    NAMEENTRY *e;
    int i;

    if (!g_NameList)
        return;
    g_NameList->cur = -1;
    if (!name)
        return;
    for (i = 0, e = g_NameList->entries; i < g_NameList->max; e++, i++)
        if (!_stricmp(e->name, name)) {
            g_NameList->cur = i;
            return;
        }
}

// 0x499380: the next name of the list and its value, from the first
// after the last.
void NameListNext(char *name, int *value)
{
    NAMEENTRY *e;

    if (!g_NameList || !g_NameList->count)
        return;
    if (++g_NameList->cur >= g_NameList->count)
        g_NameList->cur = 0;
    e = &g_NameList->entries[g_NameList->cur];
    strcpy(name, e->name);
    *value = e->value;
}
