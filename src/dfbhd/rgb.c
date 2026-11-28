/* rgb.c -- the colours of the menus ([RGB]: RED, GREEN, BLUE).
 * Reconstructed for dfsrc from dfbhd.exe (0x577e20..0x577fe0); a C object
 * of NovaLogic's C library.
 */

#include <stdlib.h>
#include <string.h>
#include "nlib.h"

PRIMLIST g_Rgbs;

/* 0x577e20 */
void rgb_Init(void)
{
    g_Rgbs.items = 0;
    g_Rgbs.count = 0;
    g_Rgbs.capacity = 0;
}

/* 0x577e40: adds a copy of the colour. */
RGBPRIM *rgb_Add(RGBPRIM *rgb, int unused)
{
    RGBPRIM *p;

    p = fmem_Alloc(sizeof(RGBPRIM), 1, 0);
    if (p) {
        *p = *rgb;
        prim_Add(&g_Rgbs, p->name, p, unused, 0);
    }
    return p;
}

/* 0x577e90: a block [RGB]. */
int rgb_Parse(MNUBLOCK *b)
{
    RGBPRIM rgb;
    unsigned int i;

    memset(&rgb, 0, sizeof(rgb));
    strcpy(rgb.name, b->name);
    for (i = 0; i < b->count; i++) {
        if (!_stricmp(b->pair[i].key, "RED"))
            rgb.red = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "GREEN"))
            rgb.green = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "BLUE"))
            rgb.blue = atoi(b->pair[i].value);
    }
    return rgb_Add(&rgb, 1) != 0;
}

/* 0x577f90 */
void rgb_DestroyAll(void)
{
    Print("[RGB] - %d primatives were destroyed.", prim_Destroy(&g_Rgbs));
}

/* 0x577fb0 */
RGBPRIM *rgb_Find(char *name)
{
    PRIM *p = prim_Find(&g_Rgbs, name);

    if (p)
        return p->data;
    Print("ERROR - [RGB] primative (%s) was not found.", name);
    return 0;
}
