/* strlist.c -- a list of strings of the mission editor (_STRINGLIST):
 * the editor keeps the names of the files that it finds in it.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x444a50..0x444bd9). */

#include <string.h>

typedef struct STRLIST STRLIST;

/* An entry of a list: its text follows it. */
typedef struct STRENTRY {
    struct STRENTRY *prev;                      /* +0x00 */
    struct STRENTRY *next;                      /* +0x04 */
    STRLIST *list;                              /* +0x08 */
    char *str;                                  /* +0x0c, points to text */
    char text[1];                               /* +0x10 */
} STRENTRY;

/* A list of strings (0x0c bytes). */
struct STRLIST {
    STRENTRY *first;                            /* +0x00 */
    STRENTRY *last;                             /* +0x04 */
    int count;                                  /* +0x08 */
};

void *med_4364b0(char *name, int size);                     /* 0x4364b0: a named allocation */
void med_4365f0(void *p);                                   /* 0x4365f0: frees it */
int med_421c80(char *a, char *b);                           /* 0x421c80: not 0 if the strings are equal */

/* 0x444a50: a new, empty list; 0 if there is no memory. */
STRLIST *strlist_Create(void)
{
    STRLIST *l;

    l = (STRLIST *)med_4364b0("_STRINGLIST", sizeof(STRLIST));
    if (!l)
        return 0;
    l->first = 0;
    l->last = 0;
    l->count = 0;
    return l;
}

/* Takes the entry out of its list and frees it. */
static __inline void strlist_Remove(STRENTRY *e)
{
    STRLIST *l;

    if (e) {
        l = e->list;
        if (e->prev)
            e->prev->next = e->next;
        else
            l->first = e->next;
        if (e->next)
            e->next->prev = e->prev;
        else
            l->last = e->prev;
        l->count--;
        med_4365f0(e);
    }
}

/* 0x444a80: frees the entries and the list. */
void strlist_Free(STRLIST *l)
{
    if (l) {
        while (l->last)
            strlist_Remove(l->last);
        med_4365f0(l);
    }
}

/* 0x444ae0: adds a copy of the string at the end of the list; gives the
 * new entry, or 0. */
STRENTRY *strlist_Add(STRLIST *l, char *s)
{
    STRENTRY *e;

    if (!l)
        return 0;
    if (!s)
        return 0;
    e = (STRENTRY *)med_4364b0("_STRINGLIST_ENTRY", strlen(s) + 1 + 0x10);
    if (!e)
        return 0;
    e->prev = 0;
    e->next = 0;
    e->str = e->text;
    e->list = l;
    strcpy(e->str, s);
    e->prev = l->last;
    e->next = 0;
    if (e->prev)
        e->prev->next = e;
    else
        l->first = e;
    if (e->next)
        e->next->prev = e;
    else
        l->last = e;
    l->count++;
    return e;
}

/* 0x444ba0: the entry of the string, or 0. */
STRENTRY *strlist_Find(STRLIST *l, char *s)
{
    STRENTRY *e;

    if (l && s) {
        for (e = l->first; e; e = e->next) {
            if (med_421c80(e->str, s))
                return e;
        }
    }
    return 0;
}
