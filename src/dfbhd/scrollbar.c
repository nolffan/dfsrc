/* scrollbar.c -- the scroll bars of the menus: the styles ([SCROLLBAR]:
 * UP_BTN, DN_BTN, ITEMS, COLOR1, COLOR2, CALLBACK, BUTTON, FLAGS) and the
 * scroll bars that a screen opens between its two buttons.
 * Reconstructed for dfsrc from dfbhd.exe (0x575210..0x576400); a C object
 * of NovaLogic's C library.
 */

#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "nlib.h"
#include "display.h"

static SCROLLSTYLE *s_Styles = 0;

PRIMLIST g_Scrolls;

/* 0x575210 */
void scroll_Init(void)
{
    g_Scrolls.items = 0;
    g_Scrolls.count = 0;
    g_Scrolls.capacity = 0;
}

/* 0x575230 */
void scroll_DestroyAll(void)
{
    SCROLLSTYLE *s;

    Print("[SCROLLBAR] - %d primatives were destroyed.", prim_Destroy(&g_Scrolls));
    while (s_Styles) {
        s = s_Styles;
        s_Styles = s->next;
        fmem_Free(s);
    }
}

/* 0x575270 */
SCROLLPRIM *scroll_Add(SCROLLPRIM *s, int type)
{
    SCROLLPRIM *p;

    p = fmem_Alloc(sizeof(SCROLLPRIM), 1, 0);
    if (p) {
        *p = *s;
        prim_Add(&g_Scrolls, p->name, p, type, 0);
    }
    return p;
}

/* 0x5752c0: a block [SCROLLBAR]: a style. */
int scroll_Parse(MNUBLOCK *b)
{
    SCROLLSTYLE *s;
    unsigned int i;
    char *tok;

    s = fmem_Alloc(sizeof(SCROLLSTYLE), 1, 0);
    if (s) {
        memset(s, 0, sizeof(SCROLLSTYLE));
        strcpy(s->name, b->name);
        for (i = 0; i < b->count; i++) {
            if (!_stricmp(b->pair[i].key, "UP_BTN"))
                strcpy(s->up, b->pair[i].value);
            else if (!_stricmp(b->pair[i].key, "DN_BTN"))
                strcpy(s->down, b->pair[i].value);
            else if (!_stricmp(b->pair[i].key, "ITEMS"))
                s->items = atoi(b->pair[i].value);
            else if (!_stricmp(b->pair[i].key, "COLOR1"))
                font_Colour(b->pair[i].value, &s->colour1);
            else if (!_stricmp(b->pair[i].key, "COLOR2"))
                font_Colour(b->pair[i].value, &s->colour2);
            else if (!_stricmp(b->pair[i].key, "CALLBACK"))
                strcpy(s->callback, b->pair[i].value);
            else if (!_stricmp(b->pair[i].key, "BUTTON"))
                strcpy(s->button, b->pair[i].value);
            else if (!_stricmp(b->pair[i].key, "FLAGS")) {
                char sep[] = "+|";

                tok = strtok(b->pair[i].value, sep);
                while (tok) {
                    if (strstr(tok, "NO_BORDER"))
                        s->flags |= 1;
                    tok = strtok(0, sep);
                }
            }
        }
        s->next = s_Styles;
        s_Styles = s;
    }
    return 1;
}

/* 0x575530: the fields of the style of that name. */
int scroll_Split(char *name, char *up, char *down, char *callback, char *button,
                 int *items, int *colour1, int *colour2, int *flags)
{
    SCROLLSTYLE *s;

    for (s = s_Styles; s; s = s->next) {
        if (!_stricmp(name, s->name)) {
            memcpy(up, s->up, 32);
            memcpy(down, s->down, 32);
            memcpy(button, s->button, 32);
            memcpy(callback, s->callback, 32);
            *items = s->items;
            *colour1 = s->colour1;
            *colour2 = s->colour2;
            *flags = s->flags;
            return 1;
        }
    }
    return 0;
}

/* 0x5755d0 */
SCROLLPRIM *scroll_Find(char *name)
{
    PRIM *p = prim_Find(&g_Scrolls, name);

    if (p)
        return p->data;
    return 0;
}

/* 0x5755f0: opens the scroll bar between the buttons up and down (one
 * above the other, or side by side).
 * near: retail keeps horiz in ebp and items in esi. */
int scroll_Open(char *name, char *up, char *down, SCROLLFUNC fn, char *button,
                int items, unsigned int flags)
{
    BUTTONPRIM *a, *b;
    SCROLLPRIM *p;
    WNDPRIM *w;
    int horiz = -1;
    SCROLLPRIM s;

    a = button_Find(up);
    b = button_Find(down);
    if (!a || !b) {
        Print("ERROR - [SCROLLBAR] primative could not be registered because btns could not be found.");
        return 0;
    }
    if (!a->laidOut) {
        a->fnt = font_Find(a->font);
        a->str = (STRINGPRIM *)string_Find(a->string);
        hot_Layout(a);
    }
    if (!b->laidOut) {
        b->fnt = font_Find(b->font);
        b->str = (STRINGPRIM *)string_Find(b->string);
        hot_Layout(b);
    }
    if (a->y <= b->y && a->x == b->x)
        horiz = 0;
    if (a->x >= b->x && a->y == b->y)
        horiz = 1;
    else if (horiz == -1) {
        Print("ERROR - [SCROLLBAR] primative could not be registered because btn coordinates did not line-up vertically or horizontally.");
        return 0;
    }
    if (items < 1)
        items = 1;
    memset(&s, 0, sizeof(s));
    strncpy(s.name, name, 31);
    strncpy(s.wnd, a->wnd, 31);
    strncpy(s.button, button, 31);
    s.fn = fn;
    s.hidden = 0;
    s.border = 0x7f7f7f;
    s.colour = 0xffffff;
    s.max = 10;
    s.flags = flags;
    if (!horiz) {
        if (flags & 10) {
            s.y0 = a->y1 + 1;
            s.y1 = b->y0 - 1;
        } else {
            s.y0 = a->y1 + 3;
            s.y1 = b->y0 - 3;
        }
        s.x0 = a->x0;
        s.x1 = a->x1;
        s.tx = s.x0;
        s.ty = s.y0;
        s.tw = s.x1 - s.x0 - 1;
        s.th = (s.y1 - s.y0) / 10;
        if (s.th < 15)
            s.th = 15;
    } else {
        if (flags & 10) {
            s.x0 = b->x1 + 1;
            s.x1 = a->x0 - 1;
        } else {
            s.x0 = b->x1 + 3;
            s.x1 = a->x0 - 3;
        }
        s.y0 = a->y0;
        s.y1 = a->y1;
        s.tx = s.x0;
        s.ty = s.y0;
        s.tw = (s.x1 - s.x0) / 10;
        if (s.tw < 15)
            s.tw = 15;
        s.th = s.y1 - s.y0 - 1;
    }
    s.items = items;
    s.horiz = horiz;
    p = scroll_Find(name);
    if (!p)
        p = scroll_Add(&s, PRIM_SCROLL);
    else
        *p = s;
    w = wnd_Find(p->wnd);
    if (w)
        prim_Add(&w->prims, p->name, p, PRIM_SCROLL, 0);
    a->scroll = p;
    b->scroll = p;
    return 1;
}

/* 0x575980: the number of items: the size of the thumb and its step. */
void scroll_Select(char *name, int count)
{
    SCROLLPRIM *p = scroll_Find(name);

    if (p) {
        count -= p->items;
        if (count < 1) {
            p->max = 0;
            if (!p->horiz) {
                p->th = p->y1 - p->y0 - 3;
                if (p->th < 15)
                    p->th = 15;
                p->step = (float)(p->y1 - p->y0 - p->th);
                p->ext = (int)(p->step * (p->items - 1));
            } else {
                p->tw = p->x1 - p->x0;
                if (p->tw < 15)
                    p->tw = 15;
                p->step = (float)(p->x1 - p->tw - p->x0);
                p->ext = (int)(p->step * (p->items - 1));
            }
        } else {
            p->max = count;
            if (!p->horiz) {
                p->th = (p->y1 - p->y0) * p->items / (p->items + count);
                if (p->th < 15)
                    p->th = 15;
                p->step = (float)(p->y1 - p->y0 - p->th) / count;
                p->ext = (int)(p->step * (p->items - 1));
            } else {
                p->tw = (p->x1 - p->x0) * p->items / (p->items + count);
                if (p->tw < 15)
                    p->tw = 15;
                p->step = (float)(p->x1 - p->tw - p->x0) / count;
                p->ext = (int)(p->step * (p->items - 1));
            }
        }
        scroll_Move(p, 0);
    }
}

/* 0x575b20 */
void scroll_Move(SCROLLPRIM *s, int delta)
{
    scroll_MoveEx(s, delta, 1);
}

/* 0x575b40: moves the position by delta and the thumb with it. */
void scroll_MoveEx(SCROLLPRIM *s, int delta, int notify)
{
    int pos, v;

    if (s && !s->hidden) {
        s->pos += delta;
        if (s->pos < 0)
            s->pos = 0;
        else if (s->pos > s->max)
            s->pos = s->max;
        pos = s->pos;
        if (!s->horiz) {
            v = (int)(s->pos * s->step) + s->y0;
            s->ty = v;
            if (v < s->y0)
                s->ty = s->y0;
            else if (v > s->y1 - s->th)
                s->ty = s->y1 - s->th;
        } else {
            v = (int)(s->pos * s->step) + s->x0;
            s->tx = v;
            if (v < s->x0)
                s->tx = s->x0;
            else if (v > s->x1 - s->tw)
                s->tx = s->x1 - s->tw;
        }
        if (s->fn && notify)
            s->fn(s, pos);
    }
}

/* 0x575c30: drags the thumb to the point x, y. The product with max in each
 * branch gives retail's fimul; the stores after it. */
void scroll_Drag(char *name, int x, int y)
{
    SCROLLPRIM *s = scroll_Find(name);
    int old;
    float f;

    if (s) {
        old = s->pos;
        if (!s->horiz) {
            y -= s->th >> 1;
            x = s->tx;
            if (y < s->y0)
                y = s->y0;
            else if (y > s->y1 - s->th)
                y = s->y1 - s->th;
        } else {
            y = s->ty;
            x -= s->tw >> 1;
            if (x < s->x0)
                x = s->x0;
            else if (x > s->x1 - s->tw)
                x = s->x1 - s->tw;
        }
        if (!s->horiz)
            f = (float)(y - s->y0) / (s->y1 - s->th - s->y0) * s->max;
        else
            f = (float)(x - s->x0) / (s->x1 - s->tw - s->x0) * s->max;
        s->ty = y;
        s->tx = x;
        s->pos = (int)f;
        if (old != s->pos && s->fn)
            s->fn(s, s->pos);
    }
}

/* 0x575d40 */
void scroll_SetColours(char *name, unsigned int colour, unsigned int border)
{
    SCROLLPRIM *s = scroll_Find(name);

    if (s) {
        s->border = border;
        s->colour = colour;
    }
}

/* 0x575d70: the mouse on the scroll bars of a window: a press on the
 * thumb (or on its line when the thumb has no EXT) starts a drag, which
 * goes on 10 pixels beside the bar. */
void scroll_UpdateAll(WNDPRIM *w)
{
    int i;
    PRIM *p;
    SCROLLPRIM *s;
    int old;
    POINT pt;
    CURSORPRIM *c;
    RECT r;

    if (!w)
        return;
    for (i = 0, p = w->prims.items; i < w->prims.count; p++, i++) {
        if (p->type != PRIM_SCROLL || !(s = p->data) || s->hidden)
            continue;
        old = s->pos;
        pt.x = g_Mouse.x;
        pt.y = g_Mouse.y;
        c = cursor_Get();
        if (c) {
            pt.x += c->hotX;
            pt.y += c->hotY;
        }
#ifdef DFSRC_MODERN
        pt.x -= g_MnuOffsetX;       /* the menus in the centre (display.cpp) */
#endif
        pt.x = (int)(pt.x * g_MouseScaleX) - w->x;
        pt.y = (int)(pt.y * g_MouseScaleY) - w->y;
        r = *(RECT *)&s->x0;
        if (s->drag) {
            if (!s->horiz) {
                r.left -= 10;
                r.right += 10;
            } else {
                r.top -= 10;
                r.bottom += 10;
            }
        }
        if (PtInRect(&r, pt)) {
            r.left = s->tx;
            r.top = s->ty;
            r.right = s->tx + s->tw;
            r.bottom = s->ty + s->th;
            if (!s->horiz) {
                if (!s->ext) {
                    r.top = s->y0;
                    r.bottom = s->y1;
                } else {
                    r.top += (s->th >> 1) - s->ext;
                    r.bottom += s->ext - (s->th >> 1);
                }
                if (s->drag) {
                    r.left -= 10;
                    r.right += 10;
                }
            } else {
                if (!s->ext) {
                    r.left = s->x0;
                    r.right = s->x1;
                } else {
                    r.left += (s->tw >> 1) - s->ext;
                    r.right += s->ext - (s->tw >> 1);
                }
                if (s->drag) {
                    r.top -= 10;
                    r.bottom += 10;
                }
            }
            if (PtInRect(&r, pt) && s->drag)
                scroll_Drag(s->name, pt.x, pt.y);
            else if (!(g_Mouse.buttons & 1) && s->drag) {
                if (!s->horiz)
                    pt.y = pt.y < r.top ? r.top : r.bottom;
                else
                    pt.x = pt.x < r.left ? r.left : r.right;
                scroll_Drag(s->name, pt.x, pt.y);
            }
            if (!g_ButtonLock && (g_Mouse.buttons & 1))
                s->drag = 1;
            else
                s->drag = 0;
        } else if ((g_Mouse.buttons & 1) && s->drag)
            scroll_Drag(s->name, pt.x, pt.y);
        else
            s->drag = 0;
        if (old == s->pos && s->fn)
            s->fn(s, s->pos);
    }
}

/* 0x576090: draws the scroll bars of a window: a border (no NO_BORDER)
 * and the thumb, filled with lines.
 * near: retail keeps w in ebx and the right edge in edi (the left edge and
 * wx on the stack). */
void scroll_DrawAll(WNDPRIM *w)
{
    int i;
    PRIM *p;
    SCROLLPRIM *s;
    int wx, wy;
    int tx, ty, tw, th;
    int x, y;
    RECT r;

    if (!w)
        return;
    g_MnuGhw.fn[0x19](((int (*)())g_MnuGhw.fn[7])(1), 0x300000);
    for (i = 0, p = w->prims.items; i < w->prims.count; p++, i++) {
        if (p->type != PRIM_SCROLL || !(s = p->data) || s->hidden)
            continue;
        r = *(RECT *)&s->x0;
        wx = (int)(w->x * g_MnuScaleX + 0.5);
        r.left = (int)(r.left * g_MnuScaleX + 0.5) + wx;
        r.right = (int)(r.right * g_MnuScaleX + 0.5) + wx;
        wy = (int)(w->y * g_MnuScaleY);
        r.top = (int)(r.top * g_MnuScaleY + 0.5) + wy - 1;
        r.bottom = (int)(r.bottom * g_MnuScaleY + 0.5) + wy - 1;
        if (!(s->flags & 1)) {
            g_MnuGhw.fn[0x1d](s->border);
            g_MnuGhw.fn[0x27](r.left, r.top, r.right, r.top);
            g_MnuGhw.fn[0x27](r.left, r.bottom, r.right + 1, r.bottom);
            g_MnuGhw.fn[0x27](r.left, r.top, r.left, r.bottom);
            g_MnuGhw.fn[0x27](r.right, r.top, r.right, r.bottom);
        }
        if (!s->colour)
            continue;
        g_MnuGhw.fn[0x1d](s->colour);
        tx = s->tx + w->x;
        ty = s->ty + w->y;
        if (tx < s->x0 + w->x + 2)
            tx = s->x0 + w->x + 2;
        else if (tx > s->x1 + w->x - 1)
            tx = s->x1 + w->x - 1;
        if (ty < s->y0 + w->y + 2)
            ty = s->y0 + w->y + 2;
        else if (ty > s->y1 + w->y - 1)
            ty = s->y1 + w->y - 1;
        if (s->flags & 1) {
            tw = (int)((s->tw + 4) * g_MnuScaleX + 0.5);
            th = (int)((s->th + 4) * g_MnuScaleY);
            tx = (int)((tx - 2) * g_MnuScaleX + 0.5);
            ty = (int)((ty - 2) * g_MnuScaleY);
        } else {
            tw = (int)((s->tw - 2) * g_MnuScaleX + 0.5);
            th = (int)((s->th - 2) * g_MnuScaleY);
            tx = (int)(tx * g_MnuScaleX + 0.5);
            ty = (int)(ty * g_MnuScaleY);
        }
        if (!s->horiz) {
            for (x = r.left + 3; x < r.right - 2; x++)
                g_MnuGhw.fn[0x27](x, ty, x, ty + th);
        } else {
            for (y = r.top + 3; y < r.bottom - 2; y++)
                g_MnuGhw.fn[0x27](tx, y, tx + tw, y);
        }
    }
}
