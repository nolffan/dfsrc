/* cursor.c -- the mouse cursor of the menus ([CURSOR]: SPRITE and the hot
 * spot X, Y).
 * Reconstructed for dfsrc from dfbhd.exe (0x577120..0x577570); a C object
 * of NovaLogic's C library.
 */

#include <stdlib.h>
#include <string.h>
#include "nlib.h"
#include "display.h"

PRIMLIST g_Cursors;
static CURSORPRIM *s_Cursor = 0;                                   /* 0xe93a8c */
static int s_CursorOn = 0;                                         /* 0xe93a90 */

/* The sprite of the cursor, the first time. */
static __inline void GetSprite(void)
{
    SPRITEPRIM *s;

    if (!s_Cursor->spr.name[0]) {
        s = sprite_Find(s_Cursor->sprite);
        if (s)
            s_Cursor->spr = *s;
    }
}

/* 0x577120 */
void cursor_Init(void)
{
    g_Cursors.items = 0;
    g_Cursors.count = 0;
    g_Cursors.capacity = 0;
}

/* 0x577140 */
CURSORPRIM *cursor_Add(CURSORPRIM *c, int type)
{
    CURSORPRIM *p;

    p = fmem_Alloc(sizeof(CURSORPRIM), 1, 0);
    if (p) {
        *p = *c;
        prim_Add(&g_Cursors, p->name, p, type, 0);
    }
    return p;
}

/* 0x577190: a block [CURSOR]. */
int cursor_Parse(MNUBLOCK *b)
{
    CURSORPRIM c;
    unsigned int i;

    memset(&c, 0, sizeof(c));
    strcpy(c.name, b->name);
    for (i = 0; i < b->count; i++) {
        if (!_stricmp(b->pair[i].key, "SPRITE"))
            strcpy(c.sprite, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "X"))
            c.hotX = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "Y"))
            c.hotY = atoi(b->pair[i].value);
    }
    return cursor_Add(&c, PRIM_CURSOR) != 0;
}

/* 0x5772b0 */
void cursor_DestroyAll(void)
{
    Print("[CURSOR] - %d primatives were destroyed.", prim_Destroy(&g_Cursors));
}

/* 0x5772d0 */
CURSORPRIM *cursor_Find(char *name)
{
    PRIM *p = prim_Find(&g_Cursors, name);

    if (p)
        return p->data;
    Print("ERROR - [CURSOR] primative (%s) was not found.", name);
    return 0;
}

/* 0x577300: follows the mouse and animates the sprite. */
void cursor_Update(void)
{
    if (s_Cursor) {
        GetSprite();
#ifdef DFSRC_MODERN
        s_Cursor->x = (int)((g_MouseX - g_MnuOffsetX - s_Cursor->hotX) * g_MouseScaleX);
#else
        s_Cursor->x = (int)((g_MouseX - s_Cursor->hotX) * g_MouseScaleX);
#endif
        s_Cursor->y = (int)((g_MouseY - s_Cursor->hotY) * g_MouseScaleY);
        sprite_Animate(&s_Cursor->spr);
    }
}

/* 0x5773b0 */
void cursor_Draw(void)
{
    if (s_Cursor) {
        GetSprite();
        if (s_Cursor->spr.image[0]) {
            s_Cursor->spr.x = s_Cursor->x;
            s_Cursor->spr.y = s_Cursor->y;
            sprite_Draw(&s_Cursor->spr, 0, 0);
        }
    }
}

/* 0x577430 */
void cursor_Hide(void)
{
    s_CursorOn = 0;
}

/* 0x577440 */
void cursor_Show(void)
{
    s_CursorOn = 1;
}

/* 0x577450 */
void cursor_Set(char *name)
{
    s_Cursor = cursor_Find(name);
    if (s_Cursor) {
        s_Cursor->spr.name[0] = 0;
        GetSprite();
        sprite_LoadImage(&s_Cursor->spr);
    }
    cursor_Show();
    cursor_Update();
}

/* 0x5774c0 */
void cursor_Clear(void)
{
    s_Cursor = 0;
    cursor_Hide();
}

/* 0x5774d0 */
CURSORPRIM *cursor_Get(void)
{
    return s_Cursor;
}

/* 0x5774e0: makes an image of the menus (one frame of GLib2) for a picture
 * of the game: its name, its width and height as text. */
void cursor_MakeImage(MNUPICTURE *p)
{
    IMAGEPRIM img;

    memset(&img, 0, sizeof(img));
    strncpy(img.name, p->name, 32);
    img.w = atoi(p->width);
    img.h = atoi(p->height);
    img.flags = 0x300600;
    img.frames = 1;
    img.gimage = GImage_New();
    img.state = 1;
    p->img = image_Add(&img, PRIM_IMAGE);
}
