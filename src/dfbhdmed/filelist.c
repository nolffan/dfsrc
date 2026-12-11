/* filelist.c -- the list of the names of the files of the mission editor
 * that match a pattern: in the directories of the game and in its
 * archives.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x444060..0x44430c). */

#include <string.h>

typedef struct STRENTRY STRENTRY;

typedef struct STRLIST {
    STRENTRY *first;                            /* +0x00 */
    STRENTRY *last;                             /* +0x04 */
    int count;                                  /* +0x08 */
} STRLIST;

/* A file of a directory list of 0x421490. */
typedef struct DIRFILE {
    char unknown00[0x04];
    struct DIRFILE *next;                       /* +0x04 */
    char unknown08[0x04];
    char *name;                                 /* +0x0c */
} DIRFILE;

typedef struct DIRLIST {
    DIRFILE *first;                             /* +0x00 */
} DIRLIST;

/* An entry of an archive (0x24 bytes): its name at +0x10. */
typedef struct ARCENTRY {
    char unknown00[0x10];
    char name[0x24 - 0x10];                     /* +0x10 */
} ARCENTRY;

/* An open archive (pff): the number of its entries and the entries. */
typedef struct ARCHIVE {
    char unknown00[0x8c];
    int count;                                  /* +0x8c */
    char unknown90[0x98 - 0x90];
    ARCENTRY *entries;                          /* +0x98 */
} ARCHIVE;

STRLIST *strlist_Create(void);                              /* 0x444a50 */
void strlist_Free(STRLIST *l);                              /* 0x444a80 */
STRENTRY *strlist_Add(STRLIST *l, char *s);                 /* 0x444ae0 */
STRENTRY *strlist_Find(STRLIST *l, char *s);                /* 0x444ba0 */
DIRLIST *med_421490(char *pattern, int flags);              /* 0x421490: the files of the directory */
void med_4218d0(DIRLIST *d);                                /* 0x4218d0: frees the list */
void med_421ce0(char *name);                                /* 0x421ce0: the name without its path */
int med_421d30(char *name, char *pattern);                  /* 0x421d30: not 0 if the name matches */

extern int g_8c0a274;                                       /* 0x8c0a274: the files of the directories */
extern ARCHIVE *g_8c0a268;                                  /* 0x8c0a268: the archive of the game */
extern ARCHIVE *g_8c0a280[16];                              /* 0x8c0a280: the archives of the mods */
extern int g_8c0a2cc;                                       /* 0x8c0a2cc: there are archives of mods */

/* 0x444060: the names (without path, each one time) of the files that
 * match the pattern; 0 if there are none or there is no memory.
 * near: in the loops of the archives retail loads the list into esi one
 * time for strlist_Find and strlist_Add (ours loads it two times), and
 * retail puts the fail exits at the end. Retail pushes the list from eax
 * for the free after the count test and from ecx (one more load) at the
 * fail exits of the archives: two calls in the source that VC6 joins.
 * Tried: a fail block in each loop, a second free after a label, nested
 * ifs with one "return 0" at the end, "l = 0" after the free: each one
 * gives more uses of the list, and VC6 then keeps it in edi. */
STRLIST *FindFiles(char *pattern)
{
    STRLIST *l;
    DIRLIST *d;
    DIRFILE *f;
    ARCHIVE *a;
    ARCHIVE **pa;
    ARCENTRY *e;
    int i, j;
    char name[0x200];
    char path[0x400];

    if (!pattern)
        return 0;
    l = strlist_Create();
    if (!l)
        return 0;
    if (g_8c0a274 || (!g_8c0a268 && !g_8c0a2cc)) {
        d = med_421490(pattern, 0x400);
        if (d) {
            for (f = d->first; f; f = f->next) {
                strcpy(path, f->name);
                med_421ce0(path);
                if (!strlist_Find(l, path) && !strlist_Add(l, path)) {
                    med_4218d0(d);
                    strlist_Free(l);
                    return 0;
                }
            }
            med_4218d0(d);
        }
    }
    if (g_8c0a268) {
        a = g_8c0a268;
        e = a->entries;
        for (i = 0; i < a->count; i++, e++) {
            if (med_421d30(e->name, pattern)) {
                strcpy(name, e->name);
                med_421ce0(name);
                if (!strlist_Find(l, name) && !strlist_Add(l, name))
                    goto fail;
            }
        }
    }
    if (g_8c0a2cc) {
        for (j = 0, pa = g_8c0a280; j < 16; j++, pa++) {
            a = *pa;
            if (a) {
                e = a->entries;
                for (i = 0; i < a->count; i++, e++) {
                    if (med_421d30(e->name, pattern)) {
                        strcpy(name, e->name);
                        med_421ce0(name);
                        if (!strlist_Find(l, name) && !strlist_Add(l, name))
                            goto fail;
                    }
                }
            }
        }
    }
    if (l->count)
        return l;
fail:
    strlist_Free(l);
    return 0;
}
