/* textload.c -- the start of the editor's textmgr.c: an earlier version of
 * the game's textmgr.c, which loads the text resources (medtext.bin).
 * Reconstructed for dfsrc from dfbhdmed.exe (0x48f150..0x48f200).
 *
 * The game's text_Load(name, id) has the relocation in place; the editor's
 * version has it in a function of its own, and a text_Load with one
 * argument. The functions after 0x48f200 (text_Entry, text_Find, ...) are
 * the rest of the same source file; they are not in this range.
 * The names here differ from the game's text_Load to prevent a second
 * definition of the symbol in the editor's library.
 */

#include <string.h>
#include "../dfbhd/nlib.h"

/* 0x48f150: makes the offsets of a loaded resource into pointers. */
void text_Relocate(TEXTRES *res)
{
    unsigned int i;
    char *base;
    TEXTLABELS *labels;
    TEXTENTRY *e;
    TEXTLABEL *l;

    res->labels = (TEXTLABELS *)((char *)res + (int)res->labels);
    base = (char *)&res->entry[res->count];
    for (i = 0, e = res->entry; i < res->count; i++, e++)
        e->text += (int)base;
    labels = res->labels;
    for (i = 0, l = labels->label; i < labels->count; i++, l++)
        l->name += (int)labels->label;
}

/* 0x48f1a0: loads the resource with the memory id "id". */
TEXTRES *text_LoadId(char *name, int id)
{
    TEXTRES *res;

    res = file_LoadFileEx(name);
    if (!res)
        return res;
    if (res == (TEXTRES *)-1)
        return 0;
    fmem_SetId(res, id);
    fmem_SetName(res, "TEXTMGR Resource");
    text_Relocate(res);
    return res;
}

/* 0x48f1f0 */
TEXTRES *text_LoadFile(char *name)
{
    return text_LoadId(name, -1);
}
