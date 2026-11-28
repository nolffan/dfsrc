/* sprite.c -- the sprites of the menus ([SPRITE]: an animated image in a
 * window: WND, IMAGE, X, Y, WIDTH, HEIGHT, RATE).
 * Reconstructed for dfsrc from dfbhd.exe (0x5779e0..0x577e20); a C object
 * of NovaLogic's C library.
 */

#include <stdlib.h>
#include <string.h>
#include "nlib.h"

PRIMLIST g_Sprites;

/* 0x5779e0 */
void sprite_Init(void)
{
    g_Sprites.items = 0;
    g_Sprites.count = 0;
    g_Sprites.capacity = 0;
}

/* 0x577a00: adds a copy of the sprite, also to its window. */
SPRITEPRIM *sprite_Add(SPRITEPRIM *s, int type)
{
    WNDPRIM *wnd = 0;
    SPRITEPRIM *p;

    if (strlen(s->wnd) && !_stricmp(s->wnd, "NULL"))
        wnd = wnd_Find(s->wnd);
    p = fmem_Alloc(sizeof(SPRITEPRIM), 1, 0);
    if (p) {
        *p = *s;
        prim_Add(&g_Sprites, p->name, p, type, 0);
        if (wnd)
            prim_Add(&wnd->prims, p->name, p, type, 0);
    }
    return p;
}

/* 0x577a90: a block [SPRITE]. */
int sprite_Parse(MNUBLOCK *b)
{
    SPRITEPRIM s;
    unsigned int i;

    memset(&s, 0, sizeof(s));
    strcpy(s.name, b->name);
    for (i = 0; i < b->count; i++) {
        if (!_stricmp(b->pair[i].key, "WND"))
            strcpy(s.wnd, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "IMAGE"))
            strcpy(s.image, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "X"))
            s.x = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "Y"))
            s.y = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "WIDTH"))
            s.w = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "HEIGHT"))
            s.h = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "RATE"))
            s.rate = atoi(b->pair[i].value);
    }
    return sprite_Add(&s, PRIM_SPRITE) != 0;
}

/* 0x577c60 */
void sprite_DestroyAll(void)
{
    Print("[SPRITE] - %d primatives were destroyed.", prim_Destroy(&g_Sprites));
}

/* 0x577c80 */
SPRITEPRIM *sprite_Find(char *name)
{
    PRIM *p = prim_Find(&g_Sprites, name);

    if (p)
        return p->data;
    Print("ERROR - [SPRITE] primative (%s) was not found.", name);
    return 0;
}

/* 0x577cb0: the next frame after RATE calls. */
void sprite_Animate(SPRITEPRIM *s)
{
    if (s) {
        if (++s->count >= s->rate) {
            s->count = 0;
            s->frame++;
            if (!s->img)
                s->img = image_Find(s->image);
            if (s->img && s->frame >= s->img->frames)
                s->frame = 0;
        }
    }
}

/* 0x577d10 */
void sprite_AnimateAll(WNDPRIM *wnd)
{
    PRIM *p;
    int i;

    if (wnd) {
        p = wnd->prims.items;
        for (i = 0; i < wnd->prims.count; p++, i++)
            if (p->type == PRIM_SPRITE)
                sprite_Animate(p->data);
    }
}

/* 0x577d50 */
void sprite_Draw(SPRITEPRIM *s, int x, int y)
{
    if (s) {
        if (!s->img)
            s->img = image_Find(s->image);
        if (s->img)
            image_Draw(s->img, s->x + x, s->y + y, s->w, s->h, s->frame, 1);
    }
}

/* 0x577db0 */
void sprite_DrawAll(WNDPRIM *wnd)
{
    PRIM *p;
    int i;

    if (wnd) {
        p = wnd->prims.items;
        for (i = 0; i < wnd->prims.count; p++, i++)
            if (p->type == PRIM_SPRITE)
                sprite_Draw(p->data, wnd->x, wnd->y);
    }
}

/* 0x577e00 */
void sprite_LoadImage(SPRITEPRIM *s)
{
    s->img = image_Load(s->image);
}
