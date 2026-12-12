/* prefs.c -- the preferences of the mission editor ("MED:prefs.c"): 20
 * settings and the names of the 10 recent files, in a .med text file.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x444310..0x4445fb). */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PREFS_NUMSET 20
#define PREFS_NUMRECENT 10

/* The preferences (0xa58 bytes). */
typedef struct PREFS {
    int version;                                /* +0x000, 1 */
    int unknown04;
    int set[PREFS_NUMSET];                      /* +0x008, "s<i>" */
    char recent[PREFS_NUMRECENT][0x100];        /* +0x058, "r<i>", the most recent first */
} PREFS;

/* A parsed line of a token file (the game's tokfile.h). */
typedef struct TOKENS {
    int count;
    char *token[30];
} TOKENS;

void *fmem_AllocNamed(int size, int unused1, int unused2, char *name); /* 0x48f480 */
int mem_FreeMem(void *p);                                   /* 0x48f5f0 */
int file_ExistsEx(char *name);                                /* 0x48fd40 */
char *GetMed(void);                                     /* 0x425ae0: the state of the editor */
void SetExtension(char *name, char *ext);                   /* 0x444f70 */
int ParseFile(char *name, int (*fn)(TOKENS *t, int line), int a); /* 0x444ff0 */

/* The preferences in the state of the editor. */
#define MED_PREFS (*(PREFS **)(GetMed() + 0x76d0e0))

/* 0x444310: new preferences with the version 1; 0 if there is no
 * memory. */
PREFS *prefs_Create(void)
{
    PREFS *p;

    p = (PREFS *)fmem_AllocNamed(sizeof(PREFS), 16, 0, "MED:prefs.c");
    if (p) {
        memset(p, 0, sizeof(PREFS));
        p->version = 1;
    }
    return p;
}

/* 0x444350: frees the preferences. (The editor also calls this
 * function for other blocks: the link folded their frees into it.) */
void prefs_Destroy(PREFS *p)
{
    if (p)
        mem_FreeMem(p);
}

/* 0x444360: writes the preferences to the file name (with the extension
 * .med). Gives 1, or 0 if it fails. */
int prefs_Save(PREFS *p, char *name)
{
    char file[0x100];
    FILE *f;
    int i;

    if (!p)
        return 0;
    strcpy(file, name);
    SetExtension(file, "med");
    f = fopen(file, "wt");
    if (!f)
        return 0;
    for (i = 0; i < PREFS_NUMSET; i++)
        fprintf(f, "s%d\t%d\n", i, p->set[i]);
    fprintf(f, "\n");
    for (i = 0; i < PREFS_NUMRECENT; i++)
        fprintf(f, "r%d\t\"%s\"\n", i, p->recent[i]);
    fclose(f);
    return 1;
}

int prefs_Parse(TOKENS *t, int line);

/* 0x444450: reads the preferences from the file name (with the extension
 * .med). Gives 1, or 0 if there is no file. */
int prefs_Load(PREFS *p, char *name)
{
    char file[0x100];

    if (p && name && *name) {
        strcpy(file, name);
        SetExtension(file, "med");
        if (file_ExistsEx(file)) {
            ParseFile(file, prefs_Parse, 0);
            return 1;
        }
    }
    return 0;
}

/* 0x4444e0: a line of the preferences file: "s<i> <value>" or
 * "r<i> <name>". */
int prefs_Parse(TOKENS *t, int line)
{
    PREFS *p;
    char *s;
    int i;

    p = MED_PREFS;
    if (!t)
        return 1;
    s = t->token[0];
    if (*s == 's') {
        i = atoi(s + 1);
        p->set[i] = atoi(t->token[1]);
    } else if (*s == 'r') {
        i = atoi(s + 1);
        strcpy(p->recent[i], t->token[1]);
    }
    return 0;
}

/* 0x444570: puts the name first in the list of the recent files (if it
 * is not in the list). */
void prefs_AddRecent(PREFS *p, char *name)
{
    int i;

    for (i = 0; i < PREFS_NUMRECENT; i++) {
        if (!_stricmp(name, p->recent[i]))
            return;
    }
    for (i = PREFS_NUMRECENT - 1; i > 0; i--)
        strcpy(p->recent[i], p->recent[i - 1]);
    strcpy(p->recent[0], name);
}
