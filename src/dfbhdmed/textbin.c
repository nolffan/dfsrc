/* textbin.c -- the texts of the editor: the strings of the text resource
 * ("Bad Texttool String" when a string is missing) and the table of the
 * dialog names of a .DBF file.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x444c50..0x444ec5). The name
 * of the file comes from the "textbin.c" string of the memory blocks.
 */

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "../dfbhd/nlib.h"

void SetExtension(char *name, char *ext);                   /* 0x444f70 (tokfile.c) */

/* The table of the dialog names (0x1004 bytes): name[0] is "null", the
 * names of the file start at name[1]. */
typedef struct DLGNAMES {
    int count;                          /* +0x00, the names of the file */
    char name[128][32];                 /* +0x04 */
} DLGNAMES;

/* The header of a .DBF file (0x1c bytes). */
typedef struct DBFHEADER {
    int unknown00[3];
    unsigned int count0c;               /* +0x0c, the 0x20-byte blocks */
    int unknown10;
    unsigned int dialogs;               /* +0x14, the dialogs */
    int unknown18;
} DBFHEADER;

/* A dialog of a .DBF file (0x34 bytes). */
typedef struct DBFDIALOG {
    int unknown00;
    char name[0x18];                    /* +0x04 */
    unsigned int count1c;               /* +0x1c, the 0x44-byte blocks */
    int unknown20[5];
} DBFDIALOG;

char g_TextBad[0x80];                                       /* 0x5c0e64 */
TEXTRES *g_TextRes;                                         /* 0x5c0ee4 */

/* 0x444c50: sets the text resource of the editor. */
void textbin_SetRes(TEXTRES *res)
{
    g_TextRes = res;
}

/* 0x444c60: the string name of the group label; "Bad Texttool String
 * (name)" when there is no such string. */
char *textbin_Find(char *label, char *name)
{
    TEXTENTRY *e;

    sprintf(g_TextBad, "Bad Texttool String (%s)", name);
    if (g_TextRes && label && name) {
        e = text_Find(g_TextRes, label, name);
        if (e && e->text && *e->text)
            return e->text;
    }
    return g_TextBad;
}

/* 0x444cb0: a new table of dialog names, without names. */
DLGNAMES *textbin_NewNames(void)
{
    DLGNAMES *t;
    int i;

    t = (DLGNAMES *)fmem_AllocNamed(0x1004, 0x10, 0, "textbin.c");
    sprintf(t->name[0], "null");
    for (i = 1; i < 128; i++)
        sprintf(t->name[i], "[%.2i undefined]", i);
    t->count = 0;
    return t;
}

/* 0x444d10: the table of the dialog names of the .DBF file of file.
 * Retail bug: the file is not closed. */
DLGNAMES *textbin_LoadNames(char *file)
{
    char name[256];
    char block44[0x44];
    char block20[0x20];
    DBFDIALOG dialog;
    DBFHEADER header;
    DLGNAMES *t;
    FILE *f;
    unsigned int i;
    unsigned int j;

    strcpy(name, file);
    SetExtension(name, "DBF");
    t = textbin_NewNames();
    f = fopen(name, "rb");
    if (!f)
        return t;
    fread(&header, 0x1c, 1, f);
    if (header.count0c > 128) {
        header.count0c = 128;
        MessageBoxA(0, "Max Number of Dialogs Exceeded.  Excess Dialogs Ignored", "Warning", 0);
    }
    for (i = 0; i < header.count0c; i++)
        fread(block20, 0x20, 1, f);
    for (j = 0; j < header.dialogs; j++) {
        fread(&dialog, 0x34, 1, f);
        strcpy(t->name[j + 1], dialog.name);
        t->count++;
        for (i = 0; i < dialog.count1c; i++)
            fread(block44, 0x44, 1, f);
    }
    return t;
}
