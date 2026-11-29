/* font.c -- the fonts of the menus ([FONT]: FILE, NORM_FG, NORM_BG,
 * LIT_FG, LIT_BG, DIS_FG, DIS_BG: the colours are names of [RGB]
 * primitives) over the fonts of GLib2.
 * Reconstructed for dfsrc from dfbhd.exe (0x573880..0x574240); a C object
 * of NovaLogic's C library.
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

int g_FontAlign;

/* 0x573c30: draws the text at x, y of the 800 x 600 screen (dimmed when
 * g_MnuGhwState[6] is set). */
void font_DrawEx(char *text, FONTPRIM *f, int x, int y, unsigned int fg,
                 unsigned int bg, int unused, float scale, int flags)
{
    int sx, sy;

    sx = (int)(x * g_MnuScaleX + 0.5);
    sy = (int)(y * g_MnuScaleY + 0.5);
    if (g_MnuGhwState[6])
        fg = (fg >> 1) & 0x7f7f7f;
    GFont_Draw(f->gfont, (float)sx, (float)sy, fg | 0xff000000, text,
               g_MnuScaleX * scale, g_MnuScaleY * scale, flags | 0x100);
}

/* 0x573cd0 */
void font_Draw(char *text, FONTPRIM *f, int x, int y, unsigned int fg,
               unsigned int bg, int unused, float scale)
{
    font_DrawEx(text, f, x, y, fg, bg, unused, scale, 0);
}

/* 0x573d10: the number of lines of the text in a box of width x height,
 * and the number of lines that fit.
 * near: the registers of i, w and space, and retail keeps text in eax. */
void font_Lines(char *text, FONTPRIM *f, int width, int height, float scale,
                int *fit, int *lines)
{
    int i = 0, w = 0, space = 0, total = 0;
    char *start = text;
    char *p;
    char c;
    int lw, lh;
    int size[2];

    if (!f || !text)
        return;
    *fit = 0;
    *lines = 0;
    if (height <= 0)
        height = 0x10000;
    if (width <= 0)
        width = 0x10000;
    for (;;) {
        p = text + i;
        if (text[i] == ' ')
            space = i;
        GFont_CharSize(f->gfont, text[i], size);
        w += (int)(size[0] * scale);
        if (w > width) {
            if (space) {
                i = space;
                p = text + space;
            }
        } else if (*p != '\n' && *p != 0) {
            i++;
            continue;
        }
        (*lines)++;
        c = *p;
        *p = 0;
        font_Size(start, f, &lw, &lh, scale);
        *p = c;
        if (!text[i])
            break;
        total += lh;
        if (total + lh <= height)
            *fit = *lines;
        w = 0;
        start = p + 1;
        space = 0;
        i++;
    }
    if (total <= height)
        *fit = *lines;
}

/* 0x573e50: draws the text in a box, broken at the spaces, from the line
 * skip; align 4 centres it on x, 5 ends it at x.
 * near: the registers (retail keeps f in edi) and the order of the tests. */
void font_DrawWrap(char *text, FONTPRIM *f, int x, int y, int width, int height,
                   int state, int align, int unused, float scale, int skip)
{
    int i, w = 0, space = 0, line = 0;
    int dx = x, dy = y, maxy = y + height;
    unsigned int fg, bg;
    char *start;
    char *p;
    char c;
    int lw, lh;
    int size[2];

    if (!f || !text || !x || !y)
        return;
    if (!height)
        maxy = 0x10000;
    if (!width)
        width = 0x10000;
    switch (state) {
    case 0:
        fg = f->rgb[0];
        bg = f->rgb[1];
        break;
    case 1:
    case 2:
        fg = f->rgb[2];
        bg = f->rgb[3];
        break;
    case 3:
        fg = f->rgb[4];
        bg = f->rgb[5];
        break;
    }
    i = 0;
    start = text;
    for (;;) {
        p = text + i;
        if (text[i] == ' ')
            space = i;
        GFont_CharSize(f->gfont, text[i], size);
        w += (int)(size[0] * scale);
        if (w > width) {
            if (space) {
                p = text + space;
                i = space;
            }
        } else if (*p != '\n' && *p != 0) {
            i++;
            continue;
        }
        line++;
        if (line > skip) {
            c = *p;
            *p = 0;
            font_Size(start, f, &lw, &lh, scale);
            if (align == 4)
                dx = x - (lw >> 1);
            else if (align == 5)
                dx = x - lw;
            g_FontAlign = align;
            font_Draw(start, f, dx, dy, fg, bg, unused, scale);
            *p = c;
            if (!text[i])
                return;
            dy += lh;
            if (lh + dy > maxy)
                return;
        }
        space = 0;
        start = p + 1;
        w = 0;
        i++;
    }
}

/* 0x574060 */
void font_Size(char *text, FONTPRIM *f, int *w, int *h, float scale)
{
    font_SizeEx(text, f, w, h, scale, 0);
}

/* 0x574090: the size of the text on the 800 x 600 screen. */
void font_SizeEx(char *text, FONTPRIM *f, int *w, int *h, float scale, int unused)
{
    int size[2];
    GFONTOPT opt;

    memset(&opt, 0, sizeof(opt));
    opt.one = 1;
    if (f && f->gfont) {
        GFont_Measure(f->gfont, text, size, &opt);
        if (w)
            *w = (int)(size[0] * scale);
        if (h)
            *h = (int)(size[1] * scale);
    }
}

/* 0x574110 */
void font_Print(char *text, FONTPRIM *f, int *x, int *y, int state, int align,
                int unused, float scale)
{
    font_PrintEx(text, f, x, y, state, align, unused, scale, 0);
}

/* 0x574150: draws the text at *x, *y; align 1 centres it on *x, 2 ends it
 * at *x (and *x is changed). */
void font_PrintEx(char *text, FONTPRIM *f, int *x, int *y, int state, int align,
                  int unused, float scale, int flags)
{
    int w, h;
    unsigned int fg, bg;

    if (!f || !text || !x || !y)
        return;
    font_SizeEx(text, f, &w, &h, scale, flags);
    switch (align) {
    case 1:
        *x -= w >> 1;
        break;
    case 2:
        *x -= w;
        break;
    }
    g_FontAlign = align;
    switch (state) {
    case 0:
        fg = f->rgb[0];
        bg = f->rgb[1];
        break;
    case 1:
    case 2:
        fg = f->rgb[2];
        bg = f->rgb[3];
        break;
    case 3:
        fg = f->rgb[4];
        bg = f->rgb[5];
        break;
    }
    font_DrawEx(text, f, *x, *y, fg, bg, unused, scale, flags);
}
