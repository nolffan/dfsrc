/* textmgr.c -- the text resources of the mission editor: an earlier
 * version of the game's textmgr.c (text_Find calls a function for the
 * names of one label).
 * Reconstructed for dfsrc from dfbhdmed.exe (0x48f150..0x48f320); a C
 * object of the C library of the editor. The functions 0x48f150 (the
 * offsets into pointers), 0x48f1a0 (text_Load) and 0x48f1f0 are in the
 * range of another agent: they are not here yet.
 */

#include <string.h>
#include "../dfbhd/nlib.h"

/* 0x48f200 */
TEXTENTRY *text_Entry(TEXTRES *res, unsigned int i)
{
    if (!res)
        return 0;
    if (i >= res->count)
        return 0;
    return &res->entry[i];
}

/* 0x48f220: the string "name" of the group l; k is the index of the
 * first string of the group. */
TEXTENTRY *text_FindInLabel(TEXTRES *res, TEXTLABEL *l, char *name, unsigned int k)
{
    char *s = l->name;
    unsigned int j;

    for (j = 0; j < l->count; j++, k++) {
        if (!_stricmp(s, name))
            return text_Entry(res, k);
        s += strlen(s) + 1;
    }
    return 0;
}

/* 0x48f290: the string "name" of the group "label". */
TEXTENTRY *text_Find(TEXTRES *res, char *label, char *name)
{
    unsigned int n = 0;
    TEXTLABELS *labels;
    TEXTLABEL *l;
    char *s;
    unsigned int i;

    if (res) {
        labels = res->labels;
        l = labels->label;
        s = (char *)(l + labels->count);
        for (i = 0; i < labels->count; i++, l++) {
            if (!_stricmp(s, label))
                return text_FindInLabel(res, l, name, n);
            s += strlen(s) + 1;
            n += l->count;
        }
    }
    return 0;
}
