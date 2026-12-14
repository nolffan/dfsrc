/* textmgr.c -- the text resources: a file of strings (the game strings)
 * with groups of names (the labels) that find a string by its label and
 * its name.
 * Reconstructed for dfsrc from dfbhd.exe (0x565020..0x565200); a C object
 * of NovaLogic's C library.
 */

#include <stddef.h>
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
#if defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ != 4
    /* 64-bit: the file is retail's 32-bit layout (offsets of 4 bytes where
     * the structures have pointers): its structures are made again in the
     * pointers' size, in one block with a copy of the file (the strings)
     * after them; the file's block is freed. */
    {
        unsigned char *file = (unsigned char *)res;
        unsigned int fsize = (unsigned int)g_File.size, n, ln, loff, k;
        size_t head, size;
        TEXTRES *out;
        unsigned char *copy;
        unsigned int v;

        memcpy(&loff, file + 4, 4);
        memcpy(&n, file + 12, 4);
        memcpy(&ln, file + loff, 4);
        size_t names = (size_t)loff + 4 + 8 * (size_t)ln, nsize;

        head = offsetof(TEXTRES, entry) + (size_t)n * sizeof(TEXTENTRY);
        head = (head + 7) & ~(size_t)7;
        /* (the names of the labels follow the labels, as text_Find reads
         * them: a copy of the file's from there to its end) */
        nsize = names < fsize ? fsize - names : 0;
        size = head + offsetof(TEXTLABELS, label) + (size_t)ln * sizeof(TEXTLABEL) + nsize;
        size = (size + 7) & ~(size_t)7;
        out = (TEXTRES *)fmem_AllocNamed((int)(size + fsize), 4, 0, "TEXTMGR Resource");
        if (!out) {
            fmem_Free(res);
            return 0;
        }
        copy = (unsigned char *)out + size;
        memcpy(copy, file, fsize);
        memcpy((unsigned char *)out + head + offsetof(TEXTLABELS, label) + (size_t)ln * sizeof(TEXTLABEL),
               file + names, nsize);
        fmem_Free(res);
        memcpy(&out->unknown00, copy, 4);
        memcpy(&out->unknown08, copy + 8, 4);
        out->count = n;
        out->labels = (TEXTLABELS *)((unsigned char *)out + head);
        /* the entries: their offsets from the end of the file's entries */
        for (k = 0; k < n; k++) {
            unsigned char *fe = copy + 16 + 16 * k;

            memcpy(&v, fe, 4);
            out->entry[k].text = (char *)(copy + 16 + 16 * n + v);
            memcpy(out->entry[k].unknown04, fe + 4, 12);
        }
        /* the labels: their offsets from the file's first label */
        out->labels->count = ln;
        for (k = 0; k < ln; k++) {
            unsigned char *fl = copy + loff + 4 + 8 * k;

            memcpy(&v, fl, 4);
            out->labels->label[k].name = (char *)(copy + loff + 4 + v);
            memcpy(&out->labels->label[k].count, fl + 4, 4);
        }
        fmem_SetId(out, id);
        return out;
    }
#endif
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
