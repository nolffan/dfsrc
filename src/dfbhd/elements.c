/* elements.c -- the elements of the menus ([ELEMENTS]: the primitives of
 * a screen by name and type) and the lists of named primitives that every
 * kind of primitive keeps.
 * Reconstructed for dfsrc from dfbhd.exe (0x577570..0x5779e0); a C object
 * of NovaLogic's C library.
 */

#include <stdlib.h>
#include <string.h>
#include "nlib.h"

PRIMLIST g_Elements;

/* 0x577570 */
void elem_Init(void)
{
    g_Elements.items = 0;
    g_Elements.count = 0;
    g_Elements.capacity = 0;
}

/* 0x577590: adds a copy of the element. Its destroy function is Print
 * (see docs/RETAIL_BUGS.md). */
ELEMPRIM *elem_Add(ELEMPRIM *e, int type)
{
    ELEMPRIM *p;

    p = fmem_Alloc(sizeof(ELEMPRIM), 1, 0);
    if (p) {
        *p = *e;
#ifdef DFSRC_MODERN
        /* no destroy function: retail gives Print, which prints the name
         * of the element as a format (RETAIL_BUGS.md) */
        prim_Add(&g_Elements, p->name, p, type, 0);
#else
        prim_Add(&g_Elements, p->name, p, type, (void (*)(void *))Print);
#endif
    }
    return p;
}

/* 0x5775e0: a block [ELEMENTS]: TYPE, then name=index pairs. */
int elem_Parse(MNUBLOCK *b)
{
    ELEMPRIM e;
    unsigned int i;

    memset(&e, 0, sizeof(e));
    strcpy(e.name, b->name);
    for (i = 0; i < b->count; i++) {
        if (!_stricmp(b->pair[i].key, "TYPE")) {
            if (!_stricmp(b->pair[i].value, "TEXT"))
                e.type = 0;
            else if (!_stricmp(b->pair[i].value, "IMAGE"))
                e.type = 1;
            break;
        }
    }
    for (i = 0; i < b->count; i++) {
        if (_stricmp(b->pair[i].key, "TYPE")) {
            e.index = atoi(b->pair[i].value);
            switch (e.type) {
            case 0:
                strcpy(e.target, b->pair[i].key);
                break;
            case 1:
                strcpy(e.target, b->pair[i].key);
                break;
            }
            if (!elem_Add(&e, PRIM_ELEMENT))
                return 0;
        }
    }
    return 1;
}

/* 0x577740 */
void elem_DestroyAll(void)
{
    Print("[ELEMENTS] - %d primatives were destroyed.", prim_Destroy(&g_Elements));
}

/* 0x577760: the string of the element (name, index), else the string
 * "name". */
char *elem_String(char *name, int index)
{
    PRIM *p;
    ELEMPRIM *e;
    int i;

    p = g_Elements.items;
    for (i = 0; i < g_Elements.count; p++, i++)
        if (!_stricmp(p->name, name) && (e = p->data) && e->index == index)
            return string_Find(e->target);
    return string_Find(name);
}

/* 0x5777d0: as elem_String, for an image. */
IMAGEPRIM *elem_Image(char *name, int index)
{
    PRIM *p;
    ELEMPRIM *e;
    int i;

    p = g_Elements.items;
    for (i = 0; i < g_Elements.count; p++, i++)
        if (!_stricmp(p->name, name) && (e = p->data) && e->index == index)
            return image_Find(e->target);
    return image_Find(name);
}

/* 0x577840 */
PRIM *prim_Find(PRIMLIST *list, char *name)
{
    PRIM *p;
    int i;

    if (list) {
        p = list->items;
        for (i = 0; i < list->count; p++, i++)
            if (!_stricmp(p->name, name))
                return p;
    }
    return 0;
}

/* 0x577890: adds a primitive (the list grows by 100). */
PRIM *prim_Add(PRIMLIST *list, char *name, void *data, int type, void (*destroy)(void *))
{
    PRIM *items;

    if (list->count >= list->capacity) {
        if (!list->items)
            items = fmem_Alloc((list->capacity + 100) * sizeof(PRIM), 1, 0);
        else
            items = fmem_Realloc(list->items, (list->capacity + 100) * sizeof(PRIM), 1);
        if (!items)
            return 0;
        list->items = items;
        list->capacity += 100;
    }
    strncpy(list->items[list->count].name, name, 31);
    list->items[list->count].data = data;
    list->items[list->count].type = type;
    list->items[list->count].list = list;
    list->items[list->count].destroy = destroy;
    return &list->items[++list->count - 1];
}

/* 0x577960 */
int prim_Clear(PRIMLIST *list)
{
    fmem_Free(list->items);
    list->capacity = 0;
    list->count = 0;
    return 1;
}

/* 0x577980: frees the primitives and their data (gives their count). */
int prim_Destroy(PRIMLIST *list)
{
    int count = list->count;
    int i;

    for (i = 0; i < list->count; i++) {
        if (list->items[i].destroy)
            list->items[i].destroy(list->items[i].data);
        fmem_Free(list->items[i].data);
    }
    fmem_Free(list->items);
    list->capacity = 0;
    list->count = 0;
    return count;
}
