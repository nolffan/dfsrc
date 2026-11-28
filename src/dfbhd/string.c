/* string.c -- the strings of the menus ([STRING_RESOURCE]: FILE, a text
 * resource of textmgr.c): a primitive for each label of the resource, its
 * text and the position of its hot key ("{hot}" in the text).
 * Reconstructed for dfsrc from dfbhd.exe (0x56f250..0x56f560); a C object
 * of NovaLogic's C library.
 */

#include <stdio.h>
#include <string.h>
#include "nlib.h"

PRIMLIST g_Strings;
TEXTRES *g_StringRes;

/* 0x56f250 */
void string_Init(void)
{
    g_Strings.items = 0;
    g_Strings.count = 0;
    g_Strings.capacity = 0;
}

/* 0x56f270 */
void string_Destroy(void *p)
{
    STRINGPRIM *s = p;

    if (s) {
        fmem_Free(s->text);
        s->text = 0;
    }
}

/* 0x56f290: adds a copy of the string. */
STRINGPRIM *string_Add(STRINGPRIM *s, int type)
{
    STRINGPRIM *p;

    p = fmem_Alloc(sizeof(STRINGPRIM), 1, 0);
    if (p) {
        *p = *s;
        prim_Add(&g_Strings, p->name, p, type, string_Destroy);
    }
    return p;
}

/* near: retail does not rotate the loop that skips the empty entries. */
/* 0x56f2e0: a block [STRING_RESOURCE]: loads the resource and adds its
 * strings. */
int string_Parse(MNUBLOCK *b)
{
    STRINGPRIM s;
    char file[16];
    unsigned int i, n;
    int idx;
    TEXTENTRY *e;
    char *label;
    char *hot;

    memset(&s, 0, sizeof(s));
    file[0] = 0;
    for (i = 0; i < b->count; i++)
        if (!_stricmp(b->pair[i].key, "FILE"))
            strcpy(file, b->pair[i].value);
    if (!file[0]) {
        Print("ERROR - [STRING_RESOURCE] resource file not defined.");
        return 0;
    }
    g_StringRes = text_Load(file, 0x1000c000);
    if (!g_StringRes) {
        Print("ERROR - [STRING_RESOURCE] file (%s) could not be loaded.", file);
        return 0;
    }
    idx = 0;
    for (n = text_Count(g_StringRes); n; n--, idx++) {
    next:
        e = text_Entry(g_StringRes, idx);
        if (!e) {
            idx++;
            goto next;
        }
        label = text_LabelName(g_StringRes, idx);
        if (!label)
            continue;
        memset(&s, 0, sizeof(s));
        strncpy(s.name, label, 31);
        s.index = idx;
        if (e->text) {
            mnu_Alloc(&s.text, strlen(e->text) + 1, 4, "STRINGRC TEXT", 0x1000c100);
            sprintf(s.text, e->text);
        }
        if (s.text) {
            hot = strstr(s.text, "{hot}");
            if (hot) {
                s.hot = hot - s.text;
                *hot = 0;
                sprintf(s.text, "%s%s", s.text, hot + 5);
            } else
                s.hot = -1;
        }
        string_Add(&s, 3);
    }
    return 1;
}

/* 0x56f4c0 */
void string_DestroyAll(void)
{
    int n = prim_Destroy(&g_Strings);

    fmem_Free(g_StringRes);
    g_StringRes = 0;
    Print("[STRING_RESOURCE] - %d primatives were destroyed.", n);
}

/* 0x56f500: the string of a name (0 for "" and "NULL"). */
char *string_Find(char *name)
{
    PRIM *p = prim_Find(&g_Strings, name);

    if (strlen(name) && _stricmp(name, "NULL")) {
        if (p)
            return p->data;
        Print("ERROR - [STRING] primative (%s) was not found.", name);
    }
    return 0;
}
