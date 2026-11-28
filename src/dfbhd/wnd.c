/* wnd.c -- the windows of the menus ([WND]: IMAGE, X, Y, WIDTH, HEIGHT,
 * ZORDER): the primitives in a window, their update and their drawing
 * by z order.
 * Reconstructed for dfsrc from dfbhd.exe (0x570ac0..0x570fb0); a C object
 * of NovaLogic's C library.
 */

#include <stdlib.h>
#include <string.h>
#include "nlib.h"

PRIMLIST g_Wnds;

/* 0x570ac0 */
void wnd_Init(void)
{
    g_Wnds.items = 0;
    g_Wnds.count = 0;
    g_Wnds.capacity = 0;
}

/* 0x570ae0: the destroy function of a window. */
void wnd_Destroy(void *w)
{
    if (w)
        prim_Clear(&((WNDPRIM *)w)->prims);
}

/* 0x570b00 */
WNDPRIM *wnd_Add(WNDPRIM *w, int type)
{
    WNDPRIM *p;

    p = fmem_Alloc(sizeof(WNDPRIM), 1, 0);
    if (p) {
        *p = *w;
        prim_Add(&g_Wnds, p->name, p, type, wnd_Destroy);
    }
    return p;
}

/* 0x570b50: a block [WND]. */
int wnd_Parse(MNUBLOCK *b)
{
    WNDPRIM w;
    unsigned int i;

    memset(&w, 0, sizeof(w));
    strcpy(w.name, b->name);
    for (i = 0; i < b->count; i++) {
        if (!_stricmp(b->pair[i].key, "IMAGE"))
            strcpy(w.image, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "X"))
            w.x = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "Y"))
            w.y = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "WIDTH"))
            w.w = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "HEIGHT"))
            w.h = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "ZORDER"))
            w.zorder = atoi(b->pair[i].value);
    }
    return wnd_Add(&w, PRIM_WND) != 0;
}

/* 0x570cf0 */
void wnd_DestroyAll(void)
{
    Print("[WND] - %d primatives were destroyed.", prim_Destroy(&g_Wnds));
}

/* 0x570d10: the window (0 for "" and "NULL"). */
WNDPRIM *wnd_Find(char *name)
{
    PRIM *p;

    if (strlen(name) && _stricmp(name, "NULL")) {
        p = prim_Find(&g_Wnds, name);
        if (p)
            return p->data;
        Print("ERROR - [WND] primative (%s) was not found.", name);
    }
    return 0;
}

/* 0x570d70: draws the open windows, z order 0 first. */
void wnd_DrawAll(void)
{
    PRIM *p;
    WNDPRIM *w;
    int z, i;

    for (z = 0; z <= 10; z++) {
        p = g_Wnds.items;
        for (i = 0; i < g_Wnds.count; p++, i++) {
            w = p->data;
            if (w && w->zorder == z && w->active == 1) {
                wnd_Draw(w);
                sprite_DrawAll(w);
                button_DrawAll(w);
                text_DrawAll(w);
                scroll_DrawAll(w);
            }
        }
    }
}

/* 0x570de0: updates the open windows until the screen changes, then the
 * keys of the text entry or of the buttons. */
void wnd_UpdateAll(void)
{
    PRIM *p;
    WNDPRIM *w;
    int i;

    p = g_Wnds.items;
    for (i = 0; i < g_Wnds.count; i++) {
        if (g_ScreenChanged)
            break;
        w = p->data;
        if (w && w->active == 1) {
            sprite_AnimateAll(w);
            button_UpdateAll(w);
            if (g_ScreenChanged)
                continue;
            scroll_UpdateAll(w);
            if (g_ScreenChanged)
                continue;
        }
        p++;
    }
    if (!g_ScreenChanged) {
        if (!g_TextEntry) {
            if (!g_ButtonFocus)
                button_Keys();
        } else
            text_Keys();
    }
}

/* 0x570e80: loads the image of the window and of its sprites. */
void wnd_Load(WNDPRIM *w)
{
    PRIM *p;
    int i;

    if (w) {
        w->img = image_Load(w->image);
        p = w->prims.items;
        for (i = 0; i < w->prims.count; p++, i++)
            if (p->type == PRIM_SPRITE && p->data)
                image_Load(((SPRITEPRIM *)p->data)->image);
    }
}

/* 0x570ed0 */
void wnd_Unload(WNDPRIM *w)
{
    PRIM *p;
    int i;

    if (w) {
        image_Unload(w->image);
        w->img = 0;
        p = w->prims.items;
        for (i = 0; i < w->prims.count; p++, i++)
            if (p->type == PRIM_SPRITE && p->data)
                image_Unload(((SPRITEPRIM *)p->data)->image);
    }
}

/* 0x570f20 */
void wnd_Open(char *name)
{
    WNDPRIM *w = wnd_Find(name);

    if (w) {
        wnd_Load(w);
        w->active = 1;
    }
}

/* 0x570f50 */
void wnd_Close(char *name)
{
    WNDPRIM *w = wnd_Find(name);

    if (w && w->active) {
        wnd_Unload(w);
        w->active = 0;
    }
}

/* 0x570f80 */
void wnd_Draw(WNDPRIM *w)
{
    if (w)
        image_DrawImage(w->img, w->x, w->y, w->w, w->h, 0);
}
