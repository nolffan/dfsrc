/* textmgr.c -- the text resources: a file of strings (the game strings)
 * with groups of names (the labels) that find a string by its label and
 * its name.
 * Reconstructed for dfsrc from dfbhd.exe (0x565020..0x565200); a C object
 * of NovaLogic's C library.
 */

#include <string.h>
#include "nlib.h"

/* 0x565020: loads the resource and makes its offsets into pointers. */
TEXTRES *text_Load(char *name, int id)
{
    TEXTRES *res;
    unsigned int i;
    char *base;
    TEXTLABELS *labels;
    TEXTENTRY *e;
    TEXTLABEL *l;

    res = file_LoadFileEx(name);
    if (!res)
        return res;
    if (res == (TEXTRES *)-1)
        return 0;
    fmem_SetId(res, id);
    fmem_SetName(res, "TEXTMGR Resource");
    res->labels = (TEXTLABELS *)((char *)res + (int)res->labels);
    base = (char *)&res->entry[res->count];
    for (i = 0, e = res->entry; i < res->count; i++, e++)
        e->text += (int)base;
    labels = res->labels;
    for (i = 0, l = labels->label; i < labels->count; i++, l++)
        l->name += (int)labels->label;
    return res;
}

/* 0x5650b0 */
TEXTENTRY *text_Entry(TEXTRES *res, unsigned int i)
{
    if (!res)
        return 0;
    if (i >= res->count)
        return 0;
    return &res->entry[i];
}

/* 0x5650d0: the name i of the names of the labels. */
char *text_LabelName(TEXTRES *res, unsigned int i)
{
    char *s;
    unsigned int j;

    if (!res)
        return 0;
    if (i >= res->count)
        return 0;
    s = res->labels->label[0].name;
    for (j = 0; j < i; j++)
        s += strlen(s) + 1;
    return s;
}

/* 0x565110 */
unsigned int text_Count(TEXTRES *res)
{
    if (!res)
        return 0;
    return res->count;
}

/* 0x565120: the string "name" of the group "label" (k, a local of the inner
 * block, takes the home slot of label). */
TEXTENTRY *text_Find(TEXTRES *res, char *label, char *name)
{
    unsigned int n = 0;
    TEXTLABELS *labels;
    TEXTLABEL *l;
    char *s;
    unsigned int i, j;

    if (res) {
        labels = res->labels;
        l = labels->label;
        s = (char *)(l + labels->count);
        for (i = 0; i < labels->count; i++, l++) {
            if (!_stricmp(s, label)) {
                unsigned int k = n;

                s = l->name;
                for (j = 0; j < l->count; j++, k++) {
                    if (!_stricmp(s, name)) {
                        if (k < res->count)
                            return &res->entry[k];
                        return 0;
                    }
                    s += strlen(s) + 1;
                }
                return 0;
            }
            s += strlen(s) + 1;
            n += l->count;
        }
    }
    return 0;
}
