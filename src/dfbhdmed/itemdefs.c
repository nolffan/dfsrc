/* itemdefs.c -- the definitions of the objects of the editor (items.def):
 * the load of the definitions, the search by id and by name, the names
 * from the text resource.
 * Reconstructed for dfsrc from dfbhdmed.exe. The file starts before
 * 0x423900 (the parsers of the lines, 0x422760 and 0x422790, are in the
 * range of e05); this part is 0x423900..0x423b87.
 */

#include <stdio.h>
#include <string.h>
#include "../dfbhd/nlib.h"

typedef struct TOKENS TOKENS;
typedef int (*PARSEFN)(TOKENS *tokens, int line);

int ParseFile(char *file, PARSEFN fn, int magic);            /* 0x444ff0 */
void Error(char *message);                                   /* 0x444ed0 */
void FreeObjDefs(void);                                       /* 0x422720 (e05): frees the definitions */
int CountObjDef(TOKENS *t, int line);                         /* 0x422760 (e05): the first pass of items.def */
int ParseObjDef(TOKENS *t, int line);                         /* 0x422790 (e05): the second pass of items.def */

/* An object definition of the editor (0x358 bytes). */
typedef struct MEDOBJDEF {
    char unknown00[0x20];
    int kind;                           /* +0x20, the id */
    char unknown24[0x358 - 0x24];
} MEDOBJDEF;

/* The second array of the definitions (0x94 bytes): the name first. */
typedef struct MEDOBJNAME {
    char name[0x94];
} MEDOBJNAME;

extern MEDOBJNAME *g_8c082a4;                                /* 0x8c082a4 (e05) */
extern int g_8c082a8;                                        /* 0x8c082a8 (e05) */
extern MEDOBJDEF *g_8c082ac;                                 /* 0x8c082ac (e05) */
extern MEDOBJNAME *g_8c082b0;                                /* 0x8c082b0 (e05) */
extern int g_8c082b4;                                        /* 0x8c082b4 (e05) */
extern MEDOBJDEF *g_8c082c0;                                 /* 0x8c082c0 (e05) */
extern int g_8c082c4;                                        /* 0x8c082c4 (e05) */

/* 0x423900: reads items.def in two passes. */
int LoadItemDefs(char *file, int magic)
{
    FreeObjDefs();
    g_8c082a8 = 0;
    ParseFile(file, CountObjDef, magic);
    g_8c082b4 = g_8c082c4 = g_8c082a8 = 1000;
    g_8c082c0 = (MEDOBJDEF *)fmem_AllocNamed(1000 * sizeof(MEDOBJDEF), 0x10, 0, "Item Defs");
    g_8c082b0 = (MEDOBJNAME *)fmem_AllocNamed(g_8c082b4 * sizeof(MEDOBJNAME), 0x10, 0, "Item Defs 2");
    if (g_8c082c0) {
        memset(g_8c082c0, 0, g_8c082c4 * sizeof(MEDOBJDEF));
        memset(g_8c082b0, 0, g_8c082b4 * sizeof(MEDOBJNAME));
        g_8c082a8 = 0;
        g_8c082ac = g_8c082c0;
        g_8c082a4 = g_8c082b0;
        ParseFile(file, ParseObjDef, magic);
        return 1;
    }
    Error("Item Defs - Out of Memory!");
    return 0;
}

/* 0x423a20: the definition of this name, 0 if there is none. */
int FindObjDefName(char *name)
{
    int i;

    for (i = 0; i < g_8c082c4; i++) {
        if (!_stricmp(name, g_8c082b0[i].name))
            return i;
    }
    return 0;
}

/* 0x423a70: the definition of this id, 0 if there is none (and for the
 * id 101). */
int FindObjDef(int id)
{
    int i;

    if (id != 101) {
        for (i = 0; i < g_8c082c4; i++) {
            if (g_8c082c0[i].kind == id)
                return i;
        }
    }
    return 0;
}

/* 0x423ab0: the name of the definition of this id, 0 if there is none. */
MEDOBJNAME *FindObjDefNameOf(int id)
{
    int i;

    if (id != 101) {
        for (i = 0; i < g_8c082c4; i++) {
            if (g_8c082c0[i].kind == id)
                return &g_8c082b0[i];
        }
    }
    return 0;
}

/* 0x423b00: the names of the definitions from the text resource. */
void LoadItemNames(TEXTRES *res)
{
    TEXTENTRY *e;
    char key[0x20];
    int i;

    if (!res)
        return;
    for (i = 0; i < g_8c082c4; i++) {
        sprintf(key, "STR_ITEM%.4d", g_8c082c0[i].kind);
        e = text_Find(res, "ItemNames", key);
        if (e && e->text)
            strncpy(g_8c082b0[i].name, e->text, 0x3f);
    }
}
