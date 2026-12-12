/* button.c -- the buttons of the menus ([BUTTON], *_CALLBACK): their
 * groups, the focus of the keys, the clicks of the mouse.
 * Reconstructed for dfsrc from dfbhd.exe (0x570fb0..0x573880); a C object
 * of NovaLogic's C library.
 */

#include <stdlib.h>
#include <string.h>
#include "nlib.h"
#include "display.h"

int g_ButtonFocus = 0;
int g_ButtonLock = 0;
static unsigned int s_ClickTime = 0;
static int s_Buttons = 0;
static BUTTONPRIM *s_ClickButton = 0;
static int s_Drag = 0;
int (*g_ButtonKeyFunc)(int key) = 0;

PRIMLIST g_MnuButtons;
int g_TextWidths[256];      /* the width of each start of the text entry */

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
 * lo and hi are not set for a button without an image (retail loads them
 * from the stack).
 * near (2 bytes less): one block. For `*x += unknownd4` retail has `mov
 * %eax,%ecx; add %edx,%ecx; mov %ecx,(%ebx)`; ours adds into edx. Tried:
 * `*x = cw + unknownd4` and the operands in the other order (these put b
 * in ebx and x in ebp, 17 bytes more), `*x = *x + unknownd4`, a block
 * local for the sum, the order of the declarations. The same statement
 * gives retail's code in button_DrawText. Wave 5: a block local for the
 * old *x (668 bytes), a local for unknownd4 (647), the image test as a
 * nested if (no change). Wave 6: more forms of the statement (no change);
 * the flags /O2 only are correct for this file (SP4 and /G5 give no
 * function more). */
void button_TextPos(WNDPRIM *w, BUTTONPRIM *b, char *text, int *x, int *y)
{
    int align;
    int tw;
    int flags;
    int th;
    int hi;
    int cw;
    int lo;
    char buf[256];

    *x = b->x + w->x;
    flags = 0;
    *y = b->y + w->y;
    strcpy(buf, text);
    if (g_TextEntry && !_stricmp(b->string, g_TextEntry->name))
        flags = 0x100;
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
            *x += g_TextEntry->unknownd4;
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
 * near (9 bytes more): retail has the slots of cw and th the other way
 * round (cw 0x20, th 0x28) and one slot less (ours keeps the address of
 * buf for the copy in the first loop in a slot; retail has it in edx). In
 * the first loop retail loads *x again for the test after the copy; ours
 * keeps the sum in edx. Tried: other names for th, the order of the
 * declarations, cw as a local of the two blocks (much worse), `tw -= cw`
 * first, `strcpy(buf, p); p++;`, `&buf[0]`, a volatile read of *x in the
 * test (the loop is then nearer, but the zero register of the function
 * goes). */
void button_DrawText(WNDPRIM *w, BUTTONPRIM *b, char *text, int *x, int *y)
{
    int align;
    int tw;
    char ch[2];
    int flags;
    int th;
    int hi;
    int cw;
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
                *x += g_TextEntry->unknownd4;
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
            ch[1] = 0;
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
#ifdef DFSRC_MODERN
        if (fn && fn(sel, 0)) {     /* retail calls a null callback */
#else
        if (fn(sel, 0)) {
#endif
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

/* 0x572670: the mouse on the buttons of a window: the hover (sounds and
 * callbacks), the double click (DOUBLECLICK_CALLBACK, DOUBLECLICK_CALLBTN),
 * the place of the cursor of the text entry under the mouse, and the
 * press (on the release, or on the down with BTN_ACTIVE_ON_DOWN; a check
 * box changes its state). A callback ends the walk (g_ScreenChanged).
 * Retail does not step the primitive after it sets the cursor of the text
 * entry: the next index looks at the same button again.
 * near (1 byte less): one instruction. For the state of a button that the
 * mouse left, retail has `movsbl %al,%edx; and $4,%edx; shr $1,%edx`; ours
 * has `mov %al,%dl` (the open movsbl class of helicopter.cpp FreeBay).
 * Tried: `(char)f & 4u`, `/ 2`, a char local, an inline function with a
 * char parameter, a dead use of `(char)f` (this gives the movsbl, but with
 * other registers and `shr; and $2`). Wave 6: a char local with a cast to
 * int at the use, `(int)(char)f`, `/ 2` on the masked value (no change);
 * SP4 and /G5 give the same code. */
void button_UpdateAll(WNDPRIM *w)
{
    int i, n;
    PRIM *p;
    BUTTONPRIM *b, *d;
    POINT pt;
    CURSORPRIM *c;
    RECT r;
    int tx, ty, th;
    int mx;
    char buf[256];

    if (!w || g_ButtonLock)
        return;
    for (i = 0, p = w->prims.items; i < w->prims.count; i++) {
        if (g_ScreenChanged)
            return;
        if (p->type != PRIM_BUTTON || !(b = p->data)) {
            p++;
            continue;
        }
        pt.x = g_Mouse.x;
        pt.y = g_Mouse.y;
        c = cursor_Get();
#ifdef DFSRC_MODERN
        pt.x -= g_MnuOffsetX;       /* the menus in the centre (display.cpp) */
#endif
        pt.x = (int)(pt.x * g_MouseScaleX);
        pt.y = (int)(pt.y * g_MouseScaleY);
        r = *(RECT *)&b->x0;
        r.left += w->x;
        r.right += w->x;
        r.top += w->y;
        r.bottom += w->y;
        if (b->state != 3 && PtInRect(&r, pt) && (g_Mouse.buttons & 1)) {
            if (s_ClickButton == b && s_ClickTime && !(s_Buttons & 1)) {
                if (b->dblCallbackFn) {
                    b->dblCallbackFn(b, b->data);
                    s_ClickTime = 0;
                    s_ClickButton = 0;
                    return;
                }
                if (b->dblButton[0] && (d = button_Find(b->dblButton)) && d->callbackFn) {
                    if (g_TextEntry)
                        txt_End();
                    d->callbackFn(d, d->data);
                }
            }
            s_ClickButton = b;
            s_ClickTime = g_MnuFrames;
        }
        if (b->state == 2) {
            if (GetTickCount() < b->time) {
                p++;
                continue;
            }
            if (g_TextEntry && PtInRect(&r, pt) && (g_Mouse.buttons & 1)) {
                if (!s_Drag) {
                    strcpy(buf, g_TextEntry->text);
                    for (n = strlen(buf); n > 0;) {
                        buf[n] = 0;
                        font_SizeEx(buf, b->fnt, &g_TextWidths[n--], &th, b->scale, 0x100);
                    }
                    g_TextWidths[0] = 0;
                    s_Drag = 1;
                    button_TextPos(w, b, g_TextEntry->text, &tx, &ty);
                    pt.x -= tx;
                    for (n = strlen(g_TextEntry->text); n && g_TextWidths[n] > pt.x; n--)
                        ;
                    if (pt.x - g_TextWidths[n] > g_TextWidths[n + 1] - pt.x &&
                        n < (int)strlen(g_TextEntry->text))
                        n++;
                    if (!g_Keys.down[VK_SHIFT])
                        g_TextEntry->sel = n;
                    g_TextEntry->cursor = n;
#ifdef DFSRC_MODERN
                    p++;    /* retail does not step to the next primitive */
#endif
                    continue;
                }
                button_TextPos(w, b, g_TextEntry->text, &tx, &ty);
                mx = pt.x - tx;
                for (n = strlen(g_TextEntry->text); n && g_TextWidths[n] > mx; n--)
                    ;
                if (mx - g_TextWidths[n] > g_TextWidths[n + 1] - mx &&
                    n < (int)strlen(g_TextEntry->text))
                    n++;
                g_TextEntry->cursor = n;
            } else {
                s_Drag = 0;
            }
        }
        if (b->state != 3) {
            if (!(b->group & 0x80000000) && b->group && b->state == 2) {
                p++;
                continue;
            }
            if (PtInRect(&r, pt)) {
                if (!(b->pending & 0x10)) {
                    mnu_SoundHoverIn(b);
                    b->pending |= 0x10;
                    if (b->hoverInFn)
                        b->hoverInFn(b, b->data);
                }
                if (!(b->pending & 4))
                    b->state = 1;
                if (g_Mouse.buttons & 1) {
                    b->pending |= 1;
                    if (b->flags & BTN_ACTIVE_ON_DOWN)
                        b->pending = (b->pending & ~1) | 2;
                }
                if (!(g_Mouse.buttons & 1) && (b->pending & 1))
                    b->pending = (b->pending & ~1) | 2;
            } else {
                int f;

                b->pending &= ~1;
                f = b->pending;
                b->state = ((unsigned int)(char)f & 4) >> 1;
                if (f & 0x10) {
                    mnu_SoundHoverOut(b);
                    if (b->hoverOutFn)
                        b->hoverOutFn(b, b->data);
                    b->pending &= ~0x10;
                }
            }
            if (b->pending & 2) {
                b->pending &= ~2;
                if (b->flags & BTN_CHECKBOX)
                    b->pending ^= 4;
                else
                    b->time = GetTickCount() + 250;
                b->state = 2;
                mnu_SoundDown(b);
                if (b->callbackFn) {
                    if (b->group)
                        button_Select(b);
                    if (g_TextEntry && _stricmp(b->string, g_TextEntry->name))
                        txt_End();
                    b->callbackFn(b, b->data);
                    g_ScreenChanged = 1;
                    return;
                }
            }
        }
        if (g_ScreenChanged)
            continue;
        p++;
    }
}

/* 0x572ca0: the key of the next key event activates the button of an
 * active window that has it ([ESCAPECB], [ENTERCB]); the game can take
 * the key first (g_ButtonKeyFunc).
 * The walk stops when g_ScreenChanged is set; the pointers are stepped
 * only while it is not set. */
void button_Keys(void)
{
    int key;
    int i, j;
    PRIM *p, *q;
    WNDPRIM *w;
    BUTTONPRIM *b;

    key = key_Any();
    if (!key)
        return;
    if (g_ButtonKeyFunc && g_ButtonKeyFunc(key))
        return;
    for (i = 0, p = g_Wnds.items; i < g_Wnds.count; i++) {
        if (g_ScreenChanged)
            return;
        w = p->data;
        if (w && w->active == 1) {
            for (j = 0, q = w->prims.items; j < w->prims.count; j++) {
                if (g_ScreenChanged)
                    break;
                if (q->type != PRIM_BUTTON || !(b = q->data)) {
                    q++;
                    continue;
                }
                if (b->state == 2 && GetTickCount() < b->time) {
                    q++;
                    continue;
                }
                if (b->state != 3) {
                    if (key && ((KEYEVENT *)&key)->ch &&
                        toupper(((KEYEVENT *)&key)->ch) == b->key) {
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
                if (!g_ScreenChanged)
                    q++;
            }
        }
        if (!g_ScreenChanged)
            p++;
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

/* 0x5730f0: draws the buttons of a window: the image (or the image of
 * its element), the text (from a text entry, from the string of its
 * element, or from its string), the line under the hot key, and for the
 * button of the text entry the selection and the blinking cursor. Each
 * callback is told before (0x1000) and after (0x2000) the draw.
 */
void button_DrawAll(WNDPRIM *w)
{
    static int s_BlinkRate = 32;
    static int s_Blink = 32;
    char buf[255] = "";
    int i;
    PRIM *p;
    BUTTONPRIM *b;
    TEXTPRIM *t;
    int x, y;
    int tw, th;
    int align;
    unsigned long color;
    int lx, ly;
    int hx;
    int x0, x1, y0, y1;
    int lo, hi;
    int cw, ch;

    if (!w)
        return;
    for (i = 0, p = w->prims.items; i < w->prims.count; p++, i++) {
        if (p->type != PRIM_BUTTON || !(b = p->data))
            continue;
        if (b->callbackFn) {
            b->pending = (b->pending & ~0x2000) | 0x1000;
            b->callbackFn(b, 0);
        }
        x = w->x + b->x;
        y = b->y + w->y;
        if (b->image[0] && strlen(b->image) && _stricmp(b->image, "NULL"))
            b->img = elem_Image(b->image, b->unknown2ec);
        if (b->img)
            image_Draw(b->img, x, y, b->w, b->h, b->state, 0);
        if (!b->fnt && b->font[0])
            b->fnt = font_Find(b->font);
        if (b->string[0]) {
            if (b->flags & BTN_TEXT_ENTRY) {
                t = txt_Find(b->string);
                if (t && t->text)
                    strcpy(b->unknown1e8, t->text);
            } else if (!b->group) {
                if (b->callbackFn)
                    b->callbackFn(b, 0);
                b->str = (STRINGPRIM *)elem_String(b->string, b->unknown2ec);
#ifdef DFSRC_MODERN
                /* the size of the screen mode (CB_Resolution, display.cpp) */
                b->str = (STRINGPRIM *)display_ResString((void *)b->callbackFn, b->str);
#endif
            } else if (!b->str) {
                b->str = (STRINGPRIM *)string_Find(b->string);
            }
        }
        if (!b->str)
            strcpy(buf, b->unknown1e8);
        else
            strcpy(buf, b->str->text);
        if (b->fnt) {
            if (buf[0]) {
                font_Size(buf, b->fnt, &tw, &th, b->scale);
                align = 1;
                if (b->flags & BTN_LEFT)
                    align = 0;
                else if (b->flags & BTN_RIGHT)
                    align = 2;
                if (b->img) {
                    if (b->flags & BTN_CHECKBOX) {
                        switch (align) {
                        case 0:
                            x -= 5;
                            break;
                        case 1:
                            x += (unsigned int)b->img->w / 2;
                            break;
                        case 2:
                            x += b->img->w + 5;
                            break;
                        }
                    } else {
                        switch (align) {
                        case 0:
                            x += 5;
                            break;
                        case 1:
                            x += (unsigned int)b->img->w / 2;
                            break;
                        case 2:
                            x += b->img->w - 5;
                            break;
                        }
                    }
                    y += (unsigned int)b->img->h / 2 / b->img->frames - (th >> 1);
                }
                button_DrawText(w, b, buf, &x, &y);
                if (b->hotW) {
                    switch (b->state) {
                    case 0:
                        color = b->fnt->rgb[0];
                        break;
                    case 1:
                    case 2:
                        color = b->fnt->rgb[2];
                        break;
                    case 3:
                        color = b->fnt->rgb[4];
                        break;
                    }
                    g_MnuGhw.fn[0x1d](color);
                    ly = (int)((th - 2) * g_MnuScaleY + 0.5) + (int)(y * g_MnuScaleY + 0.5);
                    hx = b->hotX;
                    lx = (int)(x * g_MnuScaleX + 0.5);
                    g_MnuGhw.fn[0x27]((int)(hx * g_MnuScaleX + 0.5) + lx, ly,
                                      (int)((hx + b->hotW) * g_MnuScaleX + 0.5) + lx, ly);
                }
            }
            if (g_TextEntry && !_stricmp(b->string, g_TextEntry->name)) {
                button_TextPos(w, b, buf, &x, &y);
                buf[g_TextEntry->cursor] = 0;
                font_SizeEx(buf, b->fnt, &cw, &ch, b->scale, 0x100);
                y0 = y;
                y1 = y + ch;
                x0 = x + cw;
                if (g_TextEntry->cursor != g_TextEntry->sel) {
                    strcpy(buf, g_TextEntry->text);
                    buf[g_TextEntry->sel] = 0;
                    font_SizeEx(buf, b->fnt, &cw, &ch, b->scale, 0x100);
                    x1 = x + cw;
                    if (b->img) {
                        lo = w->x + b->x + 5;
                        hi = b->img->w + w->x + b->x - 5;
                        if (x0 < lo)
                            x0 = lo;
                        if (x1 < lo)
                            x1 = lo;
                        if (x0 > hi)
                            x0 = hi;
                        if (x1 > hi)
                            x1 = hi;
                    }
                    button_DrawRect(x0, y0, x1, y1, 0x323232);
                }
                strcpy(buf, g_TextEntry->text);
                s_Blink--;
                if (b->state == 2 && s_Blink > 0) {
                    if (b->img) {
                        lo = w->x + b->x + 5;
                        hi = b->img->w + w->x + b->x - 5;
                        if (x0 < lo)
                            x0 = lo;
                        if (x1 < lo)
                            x1 = lo;
                        if (x0 > hi)
                            x0 = hi;
                        if (x1 > hi)
                            x1 = hi;
                    }
                    button_DrawRect(x0 + 1, y0, x0 - 1, y1, 0xc8c8c8);
                }
                if (s_Blink < -s_BlinkRate)
                    s_Blink = s_BlinkRate;
            }
        }
        if (!b->laidOut)
            hot_Layout(b);
        if (b->callbackFn) {
            b->pending = (b->pending & ~0x1000) | 0x2000;
            b->callbackFn(b, 0);
        }
    }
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
