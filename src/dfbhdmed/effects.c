/* effects.c -- the names of the effects of the mission editor: the
 * [effectdef] blocks of the particle files (*.ptl).
 * Reconstructed for dfsrc from dfbhdmed.exe (0x443ee0..0x444054). */

#include <string.h>

#define MAX_EFFECTS 0x100

/* A parsed line of a token file (the game's tokfile.h). */
typedef struct TOKENS {
    int count;
    char *token[30];
} TOKENS;

typedef struct STRENTRY {
    struct STRENTRY *prev;                      /* +0x00 */
    struct STRENTRY *next;                      /* +0x04 */
    void *list;                                 /* +0x08 */
    char *str;                                  /* +0x0c */
} STRENTRY;

typedef struct STRLIST {
    STRENTRY *first;                            /* +0x00 */
    STRENTRY *last;                             /* +0x04 */
    int count;                                  /* +0x08 */
} STRLIST;

STRLIST *FindFiles(char *pattern);                          /* 0x444060 */
int file_ExistsEx(char *name);                                /* 0x48fd40 */
void SetExtension(char *name, char *ext);                   /* 0x444f70 */
int ParseFile(char *name, int (*fn)(TOKENS *t, int line), int a); /* 0x444ff0 */

/* The names of the effects: the first is "NULL", an empty name ends the
 * list. */
char g_EffectNames[MAX_EFFECTS][0x40] = { "NULL" };          /* 0x4afe68 */
int g_EffectBlock;                                          /* 0x5fd868: 1 [effectdef], 2 [particledef] */
unsigned int g_NumEffects;                                         /* 0x5fd86c */

int effect_Parse(TOKENS *t, int line);

/* 0x443ee0: reads the names of the effects of all the particle files. */
void LoadEffectNames(void)
{
    STRLIST *l;
    STRENTRY *e;
    char *name;

    l = FindFiles("*.ptl");
    if (l) {
        for (e = l->first; e; e = e->next) {
            name = e->str;
            if (name && *name) {
                SetExtension(name, "ptl");
                g_EffectBlock = 0;
                g_NumEffects = 0;
                while (g_EffectNames[g_NumEffects][0])
                    g_NumEffects++;
                if (file_ExistsEx(name))
                    ParseFile(name, effect_Parse, 0x2a5a8ead);
            }
        }
    }
}

/* 0x443f70: a line of a particle file: the "id" of each [effectdef]
 * block is the name of an effect. */
int effect_Parse(TOKENS *t, int line)
{
    char *s;

    if (!t)
        return 1;
    if (!_stricmp(t->token[0], "[effectdef]")) {
        g_EffectBlock = 1;
        return 0;
    }
    if (!_stricmp(t->token[0], "[particledef]")) {
        g_EffectBlock = 2;
        return 0;
    }
    if (!_stricmp(t->token[0], "}")) {
        g_EffectBlock = 0;
        return 0;
    }
    if (!_stricmp(t->token[0], "id") && g_EffectBlock == 1) {
        s = t->token[2];
        if (*s && g_NumEffects < MAX_EFFECTS - 1) {
            strcpy(g_EffectNames[g_NumEffects], s);
            g_NumEffects++;
            g_EffectNames[g_NumEffects][0] = 0;
        }
    }
    return 0;
}
