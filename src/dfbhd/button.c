/* button.c -- the buttons of the menus ([BUTTON], *_CALLBACK): their
 * groups, the focus of the keys, the clicks of the mouse.
 * Reconstructed for dfsrc from dfbhd.exe (0x570fb0..0x572ea0); a C object
 * of NovaLogic's C library. Todo: button_UpdateAll 0x572670 and
 * button_DrawAll 0x5730f0.
 */

#include <stdlib.h>
#include <string.h>
#include "nlib.h"

int g_ButtonFocus = 0;
int g_ButtonLock = 0;
static unsigned int s_ClickTime = 0;
static int s_Buttons = 0;
int (*g_ButtonKeyFunc)(int key) = 0;

PRIMLIST g_MnuButtons;

/* A 2D vertex of GLib2 (0x28 bytes). */
typedef struct MNUVERTEX {
    float x, y, z, rhw;
    unsigned long color;
    unsigned long specular;
    float u0, v0, u1, v1;
} MNUVERTEX;

/* 0x570fb0 */
void button_Init(void)
{
    g_MnuButtons.items = 0;
    g_MnuButtons.count = 0;
    g_MnuButtons.capacity = 0;
}

/* 0x570fd0: the keys go to the text entry (1), not to the buttons. */
void button_SetFocus(int focus)
{
    g_ButtonFocus = focus;
}

/* 0x570fe0 */
void button_Lock(int lock)
{
    g_ButtonLock = lock;
    button_SetFocus(lock);
}

/* 0x571000: a filled rectangle of the 800 x 600 screen in one color (the
 * focus of a button): four 2D vertices of GLib2. */
void button_DrawRect(int x0, int y0, int x1, int y1, unsigned long color)
{
    static MNUVERTEX v[4];

    v[0].x = (float)(x0 * g_MnuScaleX + 0.5);
    v[0].y = (float)(y0 * g_MnuScaleY + 0.5);
    v[1].x = (float)(x1 * g_MnuScaleX + 0.5);
    v[1].y = v[0].y;
    v[2].x = v[0].x;
    v[2].y = (float)(y1 * g_MnuScaleY + 0.5);
    v[3].x = v[1].x;
    v[3].y = v[2].y;
    v[0].z = v[1].z = v[2].z = v[3].z = 0.5f;
    v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1.0f;
    v[0].specular = v[1].specular = v[2].specular = v[3].specular = 0;
    v[0].color = v[1].color = v[2].color = v[3].color = color;
    g_MnuGhw.fn[0x19](((int (*)())g_MnuGhw.fn[7])(6), 0x700000);
    g_MnuGhw.fn[0x2a](5, v, 4);
}

/* 0x571120: the place of the text of a button in its window, by the
 * alignment of its flags; a check box puts it beside its image, and the
 * text of the text entry scrolls to keep its cursor in the button.
 * near: retail keeps px in ebx and b in ebp, and loads the unset lo and hi
 * from the stack two times. */
void button_TextPos(WNDPRIM *w, BUTTONPRIM *b, char *text, int *x, int *y)
{
    int tw, th, cw;
    int flags = 0;
    char buf[256];
    int lo, hi;
    int align;

    *x = b->x + w->x;
    *y = b->y + w->y;
    strcpy(buf, text);
    if (g_TextEntry && !_stricmp(b->string, g_TextEntry->name))
        flags = 0x100;
    if (b->img) {
        lo = *x + 5;
        hi = *x + b->img->w - 5;
    } else {
        lo = tw;
        hi = tw;
    }
    font_SizeEx(text, b->fnt, &tw, &th, b->scale, flags);
    align = 1;
    if (b->flags & BTN_LEFT)
        align = 0;
    else if (b->flags & BTN_RIGHT)
        align = 2;
    if (!b->img)
        return;
    if (b->flags & BTN_CHECKBOX) {
        switch (align) {
        case 0:
            *x -= 5;
            break;
        case 1:
            *x += (unsigned int)b->img->w / 2;
            break;
        case 2:
            *x += b->img->w + 5;
            break;
        }
    } else {
        switch (align) {
        case 0:
            *x += 5;
            break;
        case 1:
            *x += (unsigned int)b->img->w / 2 - (tw >> 1);
            break;
        case 2:
            *x += b->img->w - tw - 5;
            break;
        }
        if (g_TextEntry && !_stricmp(b->string, g_TextEntry->name)) {
            cw = *x;
            *x = cw + g_TextEntry->unknownd4;
            g_TextEntry->unknownd4 = cw;
            buf[g_TextEntry->cursor] = 0;
            font_SizeEx(buf, b->fnt, &cw, &th, b->scale, flags);
            if (*x + cw < lo)
                *x = lo - cw;
            if (*x + cw > hi)
                *x = hi - cw;
            g_TextEntry->unknownd4 = *x - g_TextEntry->unknownd4;
        }
    }
    *y += (unsigned int)b->img->h / 2 / b->img->frames;
    font_SizeEx(" ", b->fnt, &cw, &th, b->scale, 0);
    *y -= th >> 1;
}

/* 0x5713b0: draws the text of a button in its window: the place as
 * button_TextPos; in a button with an image the text is cut at the left
 * and at the right to stay in the image.
 * near: the order of the loads and the registers of the two loops. */
void button_DrawText(WNDPRIM *w, BUTTONPRIM *b, char *text, int *x, int *y)
{
    int align;
    int tw;
    char ch[2];
    int flags;
    int cw;
    int hi;
    int th;
    char *p;
    int lo;
    char buf[256];

    flags = 0;
    if (g_TextEntry && !_stricmp(b->string, g_TextEntry->name))
        flags = 0x100;
    ch[1] = 0;
    *x = b->x + w->x;
    *y = b->y + w->y;
    strcpy(buf, text);
    if (b->img) {
        lo = *x + 5;
        hi = *x + b->img->w - 5;
    }
    font_SizeEx(text, b->fnt, &tw, &th, b->scale, flags);
    align = 1;
    if (b->flags & BTN_LEFT)
        align = 0;
    else if (b->flags & BTN_RIGHT)
        align = 2;
    if (b->img) {
        if (b->flags & BTN_CHECKBOX) {
            switch (align) {
            case 0:
                *x -= 5;
                align = 2;
                break;
            case 1:
                *x += (unsigned int)b->img->w / 2;
                break;
            case 2:
                *x += b->img->w + 5;
                align = 0;
                break;
            }
        } else {
            switch (align) {
            case 0:
                *x += 5;
                break;
            case 1:
                *x += (unsigned int)b->img->w / 2 - (tw >> 1);
                align = 0;
                break;
            case 2:
                *x += b->img->w - tw - 5;
                align = 0;
                break;
            }
            if (g_TextEntry && !_stricmp(b->string, g_TextEntry->name)) {
                cw = *x;
                *x = cw + g_TextEntry->unknownd4;
                g_TextEntry->unknownd4 = cw;
                buf[g_TextEntry->cursor] = 0;
                font_SizeEx(buf, b->fnt, &cw, &th, b->scale, flags);
                if (*x + cw < lo)
                    *x = lo - cw;
                if (*x + cw > hi)
                    *x = hi - cw;
                g_TextEntry->unknownd4 = *x - g_TextEntry->unknownd4;
            }
            strcpy(buf, text);
            p = text + 1;
            while (*x < lo) {
                ch[0] = buf[0];
                font_SizeEx(ch, b->fnt, &cw, &th, b->scale, flags);
                *x += cw;
                tw -= cw;
                strcpy(buf, p++);
            }
            while (*x + tw > hi) {
                buf[strlen(buf) - 1] = 0;
                font_SizeEx(buf, b->fnt, &tw, &th, b->scale, flags);
            }
        }
        *y += (unsigned int)b->img->h / 2 / b->img->frames - (th >> 1);
    }
    font_PrintEx(buf, b->fnt, x, y, b->state, align, b->intensity, b->scale, flags);
}

/* 0x5717b0: adds a copy of the button, also to its window. */
BUTTONPRIM *button_Add(BUTTONPRIM *b, int type)
{
    WNDPRIM *wnd = wnd_Find(b->wnd);
    BUTTONPRIM *p = fmem_Alloc(sizeof(BUTTONPRIM), 1, 0);

    if (p) {
        *p = *b;
        prim_Add(&g_MnuButtons, p->name, p, type, button_Destroy);
        if (wnd)
            prim_Add(&wnd->prims, p->name, p, type, button_Destroy);
    }
    return p;
}

/* 0x571820: a block [BUTTON]. */
int button_Parse(MNUBLOCK *b)
{
    BUTTONPRIM s;
    unsigned int i;
    char *tok;

    memset(&s, 0, sizeof(s));
    s.scale = 1.0f;
    s.intensity = 0x10000;
    strcpy(s.name, b->name);
    for (i = 0; i < b->count; i++) {
        if (!_stricmp(b->pair[i].key, "WND"))
            strcpy(s.wnd, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "IMAGE"))
            strcpy(s.image, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "STRING"))
            strcpy(s.string, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "FONT"))
            strcpy(s.font, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "CALLBACK"))
            strcpy(s.callback, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "DOUBLECLICK_CALLBACK"))
            strcpy(s.dblCallback, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "DOUBLECLICK_CALLBTN"))
            strcpy(s.dblButton, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "IN_HOVER_CALLBACK"))
            strcpy(s.hoverIn, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "OUT_HOVER_CALLBACK"))
            strcpy(s.hoverOut, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "FLAGS")) {
            char delim[] = "+|";

            for (tok = strtok(b->pair[i].value, delim); tok; tok = strtok(0, delim)) {
                if (strstr(tok, "LEFT"))
                    s.flags |= BTN_LEFT;
                else if (strstr(tok, "CENTER"))
                    s.flags |= BTN_CENTER;
                else if (strstr(tok, "RIGHT"))
                    s.flags |= BTN_RIGHT;
                else if (strstr(tok, "ACTIVE_ON_DOWN"))
                    s.flags |= BTN_ACTIVE_ON_DOWN;
                else if (strstr(tok, "TEXT_ENTRY"))
                    s.flags |= BTN_TEXT_ENTRY;
                else if (strstr(tok, "NOGROUPINIT"))
                    s.flags |= BTN_NOGROUPINIT;
                else if (strstr(tok, "BROWSER"))
                    s.flags |= BTN_BROWSER;
                else if (strstr(tok, "CHECKBOX"))
                    s.flags |= BTN_CHECKBOX;
            }
        } else if (!_stricmp(b->pair[i].key, "GROUP")) {
            s.group = atoi(b->pair[i].value);
            if ((int)s.group < 0)
                s.group = abs((int)s.group) | 0x80000000;
        } else if (!_stricmp(b->pair[i].key, "X"))
            s.x = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "Y"))
            s.y = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "WIDTH"))
            s.w = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "HEIGHT"))
            s.h = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "SCALE"))
            s.scale = (float)atof(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "INTENSITY"))
            s.intensity = (int)(atof(b->pair[i].value) * 65536.0);
        else if (!_stricmp(b->pair[i].key, "SOUND"))
            strcpy(s.sndDown, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "IN_SOUND"))
            strcpy(s.sndHoverIn, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "OUT_SOUND"))
            strcpy(s.sndHoverOut, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "PARAM1"))
            strcpy(s.param1, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "PARAM2"))
            strcpy(s.param2, b->pair[i].value);
    }
    return button_Add(&s, PRIM_BUTTON) != 0;
}

/* 0x571dd0: a block [ESCAPECB]: a button without an image that the key escape
 * activates. */
int button_ParseEscape(MNUBLOCK *b)
{
    BUTTONPRIM s;
    unsigned int i;

    memset(&s, 0, sizeof(s));
    s.scale = 1.0f;
    s.intensity = 0x10000;
    s.key = VK_ESCAPE;
    strcpy(s.name, b->name);
    for (i = 0; i < b->count; i++) {
        if (!_stricmp(b->pair[i].key, "WND"))
            strcpy(s.wnd, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "CALLBACK"))
            strcpy(s.callback, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "SOUND"))
            strcpy(s.sndDown, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "PARAM1"))
            strcpy(s.param1, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "PARAM2"))
            strcpy(s.param2, b->pair[i].value);
    }
    return button_Add(&s, PRIM_BUTTON) != 0;
}

/* 0x571f40: a block [ENTERCB]: a button without an image that the key enter
 * activates. */
int button_ParseEnter(MNUBLOCK *b)
{
    BUTTONPRIM s;
    unsigned int i;

    memset(&s, 0, sizeof(s));
    s.scale = 1.0f;
    s.intensity = 0x10000;
    s.key = VK_RETURN;
    strcpy(s.name, b->name);
    for (i = 0; i < b->count; i++) {
        if (!_stricmp(b->pair[i].key, "WND"))
            strcpy(s.wnd, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "CALLBACK"))
            strcpy(s.callback, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "SOUND"))
            strcpy(s.sndDown, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "PARAM1"))
            strcpy(s.param1, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "PARAM2"))
            strcpy(s.param2, b->pair[i].value);
    }
    return button_Add(&s, PRIM_BUTTON) != 0;
}

/* 0x5720b0 */
void button_DestroyAll(void)
{
    Print("[BUTTON] - %d primatives were destroyed.", prim_Destroy(&g_MnuButtons));
}

/* 0x5720d0: the destroy function of a button: its image. */
void button_Destroy(void *b)
{
    image_Free(((BUTTONPRIM *)b)->img);
}

/* 0x5720f0 */
BUTTONPRIM *button_Find(char *name)
{
    PRIM *p = prim_Find(&g_MnuButtons, name);

    if (p)
        return p->data;
    Print("ERROR - [BUTTON] primative (%s) was not found.", name);
    return 0;
}

/* 0x572120: gives the callbacks of the game to the buttons by their
 * names (the table ends with an empty name); a sound "NULL" is no sound;
 * writes an error for each callback that has no function. */
void button_Bind(BUTTONCB *cb)
{
    int i;
    PRIM *p;
    BUTTONPRIM *b;

    for (; cb && cb->name[0]; cb++) {
        for (i = 0, p = g_MnuButtons.items; i < g_MnuButtons.count; p++, i++) {
            b = p->data;
            if (!b)
                continue;
            if (!_stricmp(b->callback, cb->name)) {
                b->callbackFn = cb->fn;
                b->data = cb->data;
            }
            if (!_stricmp(b->dblCallback, cb->name))
                b->dblCallbackFn = cb->fn;
            if (!_stricmp(b->hoverIn, cb->name))
                b->hoverInFn = cb->fn;
            if (!_stricmp(b->hoverOut, cb->name))
                b->hoverOutFn = cb->fn;
        }
    }
    for (i = 0, p = g_MnuButtons.items; i < g_MnuButtons.count; p++, i++) {
        b = p->data;
        if (!b)
            continue;
        if (!strlen(b->sndDown) || !_stricmp(b->sndDown, "NULL"))
            b->sndDown[0] = 0;
        if (!strlen(b->sndHoverIn) || !_stricmp(b->sndHoverIn, "NULL"))
            b->sndHoverIn[0] = 0;
        if (!strlen(b->sndHoverOut) || !_stricmp(b->sndHoverOut, "NULL"))
            b->sndHoverOut[0] = 0;
    }
    for (i = 0, p = g_MnuButtons.items; i < g_MnuButtons.count; p++, i++) {
        b = p->data;
        if (!b)
            continue;
        if (strlen(b->callback) && !b->callbackFn && _stricmp(b->callback, "NULL"))
            Print("ERROR - [BUTTON] activate callback function (%s) not found.", b->callback);
        if (strlen(b->dblCallback) && !b->dblCallbackFn && _stricmp(b->dblCallback, "NULL"))
            Print("ERROR - [BUTTON] double click callback function (%s) not found.", b->dblCallback);
        if (strlen(b->hoverIn) && !b->hoverInFn && _stricmp(b->hoverIn, "NULL"))
            Print("ERROR - [BUTTON] hover in callback function (%s) not found.", b->hoverIn);
        if (strlen(b->hoverOut) && !b->hoverOutFn && _stricmp(b->hoverOut, "NULL"))
            Print("ERROR - [BUTTON] hover out callback function (%s) not found.", b->hoverOut);
    }
}

/* 0x5723f0: selects a button of a group (the others of the group are
 * not selected) when its callback agrees; the buttons of the linked group
 * (bit 31) show that the group has a selection. */
int button_Select(BUTTONPRIM *b)
{
    unsigned int group = b->group;
    unsigned int linked = group | 0x80000000;
    int i, r;
    PRIM *p;
    BUTTONPRIM *o;

    if (linked == group)
        return 1;
    for (i = 0, p = g_MnuButtons.items; i < g_MnuButtons.count; p++, i++) {
        o = p->data;
        if (o && o->group == group) {
            if (o == b)
                o->state = 2;
            else
                o->state = 0;
        }
    }
    r = b->callbackFn ? b->callbackFn(b, 0) : 1;
    if (!r)
        b->state = 0;
    for (i = 0, p = g_MnuButtons.items; i < g_MnuButtons.count; p++, i++) {
        o = p->data;
        if (o && o->group == linked) {
            if (r)
                o->state = 0;
            else
                o->state = 3;
        }
    }
    return r;
}

/* 0x5724e0: the first selection of a group: the button of that name, or
 * the first whose callback agrees; then its callback is called. */
void button_SetGroup(int group, char *button)
{
    BUTTONPRIM *sel;
    unsigned int linked;
    int i;
    PRIM *p;
    BUTTONPRIM *b;
    BUTTONFUNC fn;

    if (!group)
        return;
    sel = 0;
    linked = group | 0x80000000;
    for (i = 0, p = g_MnuButtons.items; i < g_MnuButtons.count; p++, i++) {
        b = p->data;
        if (!b)
            continue;
        if (b->group == (unsigned int)group) {
            b->state = 0;
            if (!sel) {
                if (button) {
                    if (!_stricmp(b->name, button)) {
                        b->state = 2;
                        sel = b;
                    }
                } else if (b->callbackFn && b->callbackFn(b, 0)) {
                    b->state = 2;
                    sel = b;
                }
            }
        } else if (b->group == linked)
            b->state = 3;
    }
    if (sel) {
        fn = sel->callbackFn;
        if (!sel->flags && fn)
            fn(sel, sel->data);
        if (fn(sel, 0)) {
            for (i = 0, p = g_MnuButtons.items; i < g_MnuButtons.count; p++, i++) {
                b = p->data;
                if (b && b->group == linked)
                    b->state = 0;
            }
        }
    }
}

/* 0x572620: the end of a double click (30 frames) and the buttons of the
 * mouse of the last frame. */
void button_Timer(void)
{
    if (s_ClickTime && g_MnuFrames - s_ClickTime > 30)
        s_ClickTime = 0;
    s_Buttons = g_Mouse.buttons;
}

/* 0x572ca0: the key of the next key event activates the button of an
 * active window that has it ([ESCAPECB], [ENTERCB]); the game can take
 * the key first (g_ButtonKeyFunc).
 * near: retail keeps the window on the stack and walks the primitives
 * with two pointers; it skips the pointer steps when g_ScreenChanged is
 * set. */
void button_Keys(void)
{
    int key;
    int i, j;
    PRIM *p;
    WNDPRIM *w;
    BUTTONPRIM *b;

    key = key_Any();
    if (!key)
        return;
    if (g_ButtonKeyFunc && g_ButtonKeyFunc(key))
        return;
    for (i = 0, p = g_Wnds.items; i < g_Wnds.count && !g_ScreenChanged; p++, i++) {
        w = p->data;
        if (!w || w->active != 1)
            continue;
        for (j = 0; j < w->prims.count && !g_ScreenChanged; j++) {
            if (w->prims.items[j].type != PRIM_BUTTON || !(b = w->prims.items[j].data))
                continue;
            if (b->state == 2 && GetTickCount() < b->time)
                continue;
            if (b->state != 3) {
                if (key && ((KEYEVENT *)&key)->ch && toupper(((KEYEVENT *)&key)->ch) == b->key) {
                    b->pending |= 2;
                    key = 0;
                }
                if (b->pending & 2) {
                    b->state = 2;
                    b->pending &= ~2;
                    b->time = GetTickCount() + 250;
                    mnu_SoundDown(b);
                    if (b->callbackFn) {
                        if (b->group)
                            button_Select(b);
                        if (g_TextEntry)
                            txt_End();
                        b->callbackFn(b, b->data);
                        g_ScreenChanged = 1;
                    }
                }
            }
        }
    }
}

/* 0x572ea0: the rectangle of a button (its image, or its text with a
 * border of 5) and the place, the width and the key of the hot key of its
 * string ("{hot}"). */
void hot_Layout(BUTTONPRIM *b)
{
    int w, h;
    int x, y;
    int align;
    char *buf;

    if (!(b->flags & BTN_BROWSER) && !b->img && strlen(b->image) &&
        _stricmp(b->image, "NULL")) {
        b->img = image_Find(b->image);
        image_Load(b->image);
    }
    if (b->img) {
        b->x0 = b->x;
        b->y0 = b->y;
        b->x1 = b->x + b->img->w;
        b->y1 = (unsigned int)b->img->h / b->img->frames + b->y;
    } else if (b->fnt && b->str) {
        font_Size(b->str->text, b->fnt, &w, &h, b->scale);
        align = 1;
        if (b->flags & BTN_LEFT)
            align = 0;
        else if (b->flags & BTN_RIGHT)
            align = 2;
        x = b->x;
        y = b->y;
        switch (align) {
        case 1:
            x -= w >> 1;
            break;
        case 2:
            x -= w;
            break;
        }
        b->x0 = x - 5;
        b->y0 = y - 5;
        b->x1 = x + w + 5;
        b->y1 = y + h + 5;
    }
    if (b->str && b->str->hot != -1) {
        mnu_Alloc(&buf, b->str->hot + 2, 4, "char* Hot string", 0);
        if (buf) {
            strncpy(buf, b->str->text, b->str->hot);
            font_Size(buf, b->fnt, &w, &h, b->scale);
            b->hotX = w;
            memset(buf, 0, b->str->hot + 2);
            strncpy(buf, b->str->text + b->str->hot, 1);
            font_Size(buf, b->fnt, &w, &h, b->scale);
            b->hotW = w;
            b->key = toupper(*buf);
            fmem_Free(buf);
        }
    }
    b->laidOut = 1;
}

/* 0x5737e0: the buttons of the active windows are not selected; each
 * callback is asked (data 0) at the open of a screen. */
void button_Reset(void)
{
    int i, j;
    PRIM *p, *q;
    WNDPRIM *w;
    BUTTONPRIM *b;

    for (i = 0, p = g_Wnds.items; i < g_Wnds.count; p++, i++) {
        w = p->data;
        if (!w || w->active != 1)
            continue;
        for (j = 0, q = w->prims.items; j < w->prims.count; q++, j++) {
            if (q->type == PRIM_BUTTON && (b = q->data)) {
                b->state = 0;
                if (b->callbackFn)
                    b->callbackFn(b, 0);
            }
        }
    }
}
