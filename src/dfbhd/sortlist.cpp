// sortlist.cpp -- a list of entries of four values that is sorted by the
// first value (a Shell sort, the gaps 1, 4, 13, 40...).
// Reconstructed for dfsrc from dfbhd.exe (0x4bd200..0x4bd560). The name
// of the file is ours.

#include "dfint.h"
#include <stdlib.h>
#include <string.h>
#include "game.h"

extern "C" {
SORTLIST *NewSortList(int max);
void FreeSortList(SORTLIST **list);
}

// 0x4bd200: a new list for max entries (in one block with the header).
SORTLIST *NewSortList(int max)
{
    int size;
    SORTLIST *list;

    if (max < 0)
        max = 0;
    size = max * sizeof(SORTENTRY) + sizeof(SORTLIST);
    list = (SORTLIST *)malloc(size);
    if (!list)
        return 0;
    memset(list, 0, size);
    list->entries = (SORTENTRY *)(list + 1);
    list->max = max;
    list->count = 0;
    return list;
}

// 0x4bd260
void FreeSortList(SORTLIST **list)
{
    if (*list) {
        free(*list);
        *list = 0;
    }
}

// 0x4bd280: adds an entry; 0 when the list is full.
SORTENTRY *SORTLIST::Add(int key, DFINT a, DFINT b, int c)
{
    SORTENTRY *e;

    if (count >= max)
        return 0;
    e = &entries[count++];
    e->key = key;
    e->a = a;
    e->b = b;
    e->c = c;
    return e;
}

// 0x4bd2c0: clears all the entries.
void SORTLIST::Clear(void)
{
    int i;

    for (i = 0; i < max; i++)
        memset(&entries[i], 0, sizeof(SORTENTRY));
    count = 0;
}

// 0x4bd300: sorts the entries by their keys, the largest last.
void SORTLIST::Sort(void)
{
    int h;
    int i;
    int j;
    SORTENTRY v;

    for (h = 1; h <= count / 9; h = 3 * h + 1)
        ;
    for (; h > 0; h /= 3)
        for (i = h + 1; i <= count; i++) {
            v = entries[i - 1];
            j = i;
            while (j > h) {
                if (entries[j - h - 1].key < v.key)
                    break;
                entries[j - 1] = entries[j - h - 1];
                j -= h;
            }
            entries[j - 1] = v;
        }
}

// 0x4bd430: sorts the entries by their keys, the largest first.
void SORTLIST::SortDown(void)
{
    int h;
    int i;
    int j;
    SORTENTRY v;

    for (h = 1; h <= count / 9; h = 3 * h + 1)
        ;
    for (; h > 0; h /= 3)
        for (i = h + 1; i <= count; i++) {
            v = entries[i - 1];
            j = i;
            while (j > h) {
                if (entries[j - h - 1].key >= v.key)
                    break;
                entries[j - 1] = entries[j - h - 1];
                j -= h;
            }
            entries[j - 1] = v;
        }
}
