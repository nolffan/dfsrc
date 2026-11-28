/* font.c -- the fonts of the menus ([FONT]: FILE, NORM_FG, NORM_BG,
 * LIT_FG, LIT_BG, DIS_FG, DIS_BG: the colours are names of [RGB]
 * primitives) over the fonts of GLib2.
 * Reconstructed for dfsrc from dfbhd.exe (0x573880..0x574480); a C object
 * of NovaLogic's C library. 0x573c30 and the functions after it are todo.
 */

#include <stdlib.h>
#include <string.h>
#include "nlib.h"

PRIMLIST g_Fonts;

/* 0x573880 */
void font_Init(void)
{
    g_Fonts.items = 0;
    g_Fonts.count = 0;
    g_Fonts.capacity = 0;
}

/* 0x5738a0: adds a copy of the font and loads its file. It gives f, not
 * the copy. */
FONTPRIM *font_Add(FONTPRIM *f, int type)
{
    FONTPRIM *p;
    void *data;

    p = fmem_Alloc(sizeof(FONTPRIM), 1, 0);
    if (p) {
        *p = *f;
        p->gfont = GFont_New();
        data = file_LoadFileEx(p->file);
        if (data) {
            GFont_Load(p->gfont, data);
            fmem_Free(data);
        }
        prim_Add(&g_Fonts, p->name, p, type, font_Destroy);
    }
    return f;
}

/* 0x573930: a block [FONT]. */
int font_Parse(MNUBLOCK *b)
{
    FONTPRIM f;
    unsigned int i;

    memset(&f, 0, sizeof(f));
    strcpy(f.name, b->name);
    for (i = 0; i < b->count; i++) {
        if (!_stricmp(b->pair[i].key, "FILE"))
            strcpy(f.file, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "NORM_FG"))
            strcpy(f.colour[0], b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "NORM_BG"))
            strcpy(f.colour[1], b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "LIT_FG"))
            strcpy(f.colour[2], b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "LIT_BG"))
            strcpy(f.colour[3], b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "DIS_FG"))
            strcpy(f.colour[4], b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "DIS_BG"))
            strcpy(f.colour[5], b->pair[i].value);
    }
    font_Colour(f.colour[0], &f.rgb[0]);
    font_Colour(f.colour[1], &f.rgb[1]);
    font_Colour(f.colour[2], &f.rgb[2]);
    font_Colour(f.colour[3], &f.rgb[3]);
    font_Colour(f.colour[4], &f.rgb[4]);
    font_Colour(f.colour[5], &f.rgb[5]);
    return font_Add(&f, 2) != 0;
}

/* 0x573b40: the destroy function of a font. */
void font_Destroy(void *f)
{
    if (f && ((FONTPRIM *)f)->gfont) {
        GFont_Free(((FONTPRIM *)f)->gfont);
        GFont_Delete(((FONTPRIM *)f)->gfont);
    }
}

/* 0x573b70 */
void font_DestroyAll(void)
{
    Print("[FONT] - %d primatives were destroyed.", prim_Destroy(&g_Fonts));
}

/* 0x573b90: the colour 0xRRGGBB of the [RGB] primitive. */
void font_Colour(char *name, unsigned int *rgb)
{
    RGBPRIM *c = rgb_Find(name);

    if (c && rgb)
        *rgb = (((c->red << 8) + c->green) << 8) + c->blue;
}

/* 0x573bd0: the font (0 for "" and "NULL"). */
FONTPRIM *font_Find(char *name)
{
    PRIM *p;

    if (strlen(name) && _stricmp(name, "NULL")) {
        p = prim_Find(&g_Fonts, name);
        if (p)
            return p->data;
        Print("ERROR - [FONT] primative (%s) was not found.", name);
    }
    return 0;
}
