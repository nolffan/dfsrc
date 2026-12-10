/* text.c -- the texts of the menus ([TEXT]: WND, STRING, FONT, ALIGNMENT,
 * X, Y, WIDTH, HEIGHT, SCALE, INTENSITY): a string of the resource, or a
 * line of text entry with a cursor, a selection, a clipboard and an undo.
 * Reconstructed for dfsrc from dfbhd.exe (0x574240..0x575210); a C object
 * of NovaLogic's C library.
 */

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "nlib.h"

int g_TextBlinkTime = 32;
int g_TextBlink = 32;
TEXTPRIM *g_TextEntry = 0;

PRIMLIST g_Texts;
char g_TextOrig[256];
int g_UndoSel;
char g_UndoText[256];
int g_UndoCursor;
char g_Clipboard[256];

/* 0x574240 */
void txt_Init(void)
{
    g_Texts.items = 0;
    g_Texts.count = 0;
    g_Texts.capacity = 0;
}

/* 0x574260: copies the string src (and its end) to dst; the two may
 * overlap. */
void txt_Move(char *dst, char *src)
{
    int n;

    if (dst > src) {
        n = !*src ? 0 : strlen(src);
        src += n;
        dst += n;
        n++;
        while (n--)
            *dst-- = *src--;
    } else {
        while (*src)
            *dst++ = *src++;
        *dst = *src;
    }
}

/* 0x5742c0: removes the selected characters. */
void txt_DeleteSel(TEXTPRIM *t)
{
    if (t->cursor != t->sel) {
        char *end = t->text + (t->cursor > t->sel ? t->cursor : t->sel);
        txt_Move(t->text + (t->cursor < t->sel ? t->cursor : t->sel), end);
        t->sel = t->cursor = t->cursor < t->sel ? t->cursor : t->sel;
    }
}

/* 0x574320: copies the selected characters to the clipboard. */
void txt_Copy(TEXTPRIM *t)
{
    char *src, *dst;
    int n;

    if (t->cursor != t->sel) {
        src = t->text + (t->cursor < t->sel ? t->cursor : t->sel);
        dst = g_Clipboard;
        n = (t->cursor > t->sel ? t->cursor : t->sel) -
            (t->cursor < t->sel ? t->cursor : t->sel);
        if (n > 254)
            n = 254;
        while (n--)
            *dst++ = *src++;
        *dst = 0;
    }
}

/* 0x574380: inserts the clipboard at the cursor (as much as fits). */
void txt_Paste(TEXTPRIM *t)
{
    int n;
    char *dst, *src;

    n = strlen(g_Clipboard);
    if ((int)(strlen(t->text) + n) >= t->size)
        n = t->size - strlen(t->text);
    if (n > 0) {
        src = g_Clipboard;
        dst = t->text + t->cursor;
        txt_Move(dst + n, dst);
        while (n--)
            *dst++ = *src++;
    }
}

/* 0x574400: adds a copy of the text, and puts it in its window. */
TEXTPRIM *txt_Add(TEXTPRIM *t, int type)
{
    WNDPRIM *w;
    TEXTPRIM *p;

    w = wnd_Find(t->wnd);
    p = fmem_Alloc(sizeof(TEXTPRIM), 1, 0);
    if (p) {
        *p = *t;
        prim_Add(&g_Texts, p->name, p, type, txt_Destroy);
        p->cursor = 0;
        p->sel = 0;
        if (w)
            prim_Add(&w->prims, p->name, p, type, 0);
    }
    return p;
}

/* 0x574480: a block [TEXT]. */
int txt_Parse(MNUBLOCK *b)
{
    TEXTPRIM t;
    unsigned int i;

    memset(&t, 0, sizeof(t));
    t.scale = 1.0f;
    t.intensity = 0x10000;
    strcpy(t.name, b->name);
    for (i = 0; i < b->count; i++) {
        if (!_stricmp(b->pair[i].key, "WND"))
            strcpy(t.wnd, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "STRING"))
            strcpy(t.string, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "FONT"))
            strcpy(t.font, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "ALIGNMENT")) {
            if (strstr(b->pair[i].value, "LEFT"))
                t.align = 0;
            if (strstr(b->pair[i].value, "CENTER"))
                t.align = 1;
            if (strstr(b->pair[i].value, "RIGHT"))
                t.align = 2;
            if (strstr(b->pair[i].value, "MULTI") ||
                strstr(b->pair[i].value, "MULTI_LEFT"))
                t.align = 3;
            if (strstr(b->pair[i].value, "MULTI_CENTER"))
                t.align = 4;
            if (strstr(b->pair[i].value, "MULTI_RIGHT"))
                t.align = 5;
        } else if (!_stricmp(b->pair[i].key, "X"))
            t.x = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "Y"))
            t.y = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "WIDTH"))
            t.w = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "HEIGHT"))
            t.h = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "SCALE"))
            t.scale = (float)atof(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "INTENSITY"))
            t.intensity = (int)(atof(b->pair[i].value) * 65536.0);
    }
    return txt_Add(&t, PRIM_TEXT) != 0;
}

/* 0x5747f0 */
void txt_DestroyAll(void)
{
    Print("[TEXT] - %d primatives were destroyed.", prim_Destroy(&g_Texts));
}

/* 0x574810 */
TEXTPRIM *txt_Find(char *name)
{
    PRIM *p = prim_Find(&g_Texts, name);

    if (p)
        return p->data;
    Print("ERROR - [TEXT] primative (%s) was not found.", name);
    return 0;
}

/* 0x574840: draws the text in its window; a text being edited has a
 * blinking cursor "_" at its end. */
void txt_Draw(TEXTPRIM *t)
{
    WNDPRIM *w;
    int x, y;
    int cw, ch;

    if (t) {
        x = t->x;
        y = t->y;
        w = wnd_Find(t->wnd);
        if (w) {
            x += w->x;
            y += w->y;
        }
        if (!t->fnt)
            t->fnt = font_Find(t->font);
        if (!t->str)
            t->str = (STRINGPRIM *)string_Find(t->string);
        if (!t->text && t->str) {
            t->text = t->str->text;
            t->size = strlen(t->text);
        }
        if (t->text && t->fnt) {
            if (t->align == 3 || t->align == 4 || t->align == 5)
                font_DrawWrap(t->text, t->fnt, x, y, t->w, t->h, t->state,
                              t->align, t->intensity, t->scale, t->skip);
            else {
                font_Print(t->text, t->fnt, &x, &y, t->state, t->align,
                           t->intensity, t->scale);
                g_TextBlink--;
                if (t->editing && g_TextBlink > 0) {
                    font_Size(t->text, t->fnt, &cw, &ch, t->scale);
                    x += cw;
                    font_Print("_", t->fnt, &x, &y, t->state, 0,
                               t->intensity, t->scale);
                }
                if (g_TextBlink < -g_TextBlinkTime)
                    g_TextBlink = g_TextBlinkTime;
            }
        }
    }
}

/* 0x574a40 */
void txt_DrawName(char *name)
{
    txt_Draw(txt_Find(name));
}

/* 0x574a60: draws the texts of the window. */
void txt_DrawAll(WNDPRIM *w)
{
    PRIM *p;
    int i;

    if (w) {
        p = w->prims.items;
        for (i = 0; i < w->prims.count; p++, i++)
            if (p->type == PRIM_TEXT)
                txt_DrawName(p->name);
    }
}

/* 0x574aa0: gives the text a buffer of entry and its callbacks. */
void txt_SetBuffer(char *name, char *buf, int size, TEXTFUNC enter, TEXTFUNC escape)
{
    TEXTPRIM *t = txt_Find(name);

    if (t) {
        t->text = buf;
        t->size = size;
        t->enter = enter;
        t->escape = escape;
        t->entry = 1;
    }
}

/* 0x574af0: starts the entry in the text. */
void txt_Activate(char *name)
{
    TEXTPRIM *t = txt_Find(name);

    if (t) {
        if (!t->entry) {
            Print("ERROR - [TEXT] Tried to activate (%s) but was not registered.", name);
            return;
        }
        if (g_TextEntry && !_stricmp(name, (char *)g_TextEntry))
            return;
        txt_End();
        g_TextEntry = t;
        g_TextBlink = 32;
        t->editing = 1;
        t->state = 0;
        g_TextEntry->cursor = strlen(t->text);
        g_TextEntry->sel = 0;
        strncpy(g_TextOrig, g_TextEntry->text, g_TextEntry->size);
        g_TextEntry->text[g_TextEntry->size - 1] = 0;
        button_SetFocus(1);
    }
}

/* 0x574be0: ends the entry. */
void txt_End(void)
{
    PRIM *p;
    TEXTPRIM *t;
    int i;

    p = g_Texts.items;
    for (i = 0; i < g_Texts.count; p++, i++) {
        t = p->data;
        if (t && t->editing) {
            t->editing = 0;
            t->state = 3;
        }
    }
    g_TextEntry = 0;
    button_SetFocus(0);
}

/* 0x574c40: inserts c at the cursor if the text stays narrower than its
 * box. */
int txt_Insert(TEXTPRIM *t, char c, int size)
{
    int w, h;

    if (t) {
        if (t->cursor != t->sel)
            txt_DeleteSel(t);
        if ((int)strlen(t->text) < size - 1) {
            txt_Move(t->text + t->cursor + 1, t->text + t->cursor);
            t->text[t->cursor] = c;
            t->sel = ++t->cursor;
            if (t->fnt)
                font_Size(t->text, t->fnt, &w, &h, t->scale);
            else
                font_Size(t->text, font_Find(t->font), &w, &h, t->scale);
            if (w > t->w) {
                t->cursor--;
                t->sel--;
                txt_Move(t->text + t->cursor, t->text + t->cursor + 1);
            }
            return 1;
        }
    }
    return 0;
}

/* 0x574d70: backspace (8) and delete (0x2e). */
void txt_Delete(TEXTPRIM *t, int key)
{
    if (t && *t->text) {
        if (t->cursor != t->sel) {
            txt_DeleteSel(t);
            return;
        }
        if (key == 8) {
            if (t->cursor > 0) {
                t->cursor--;
                txt_DeleteSel(t);
            }
        } else if (key == 0x2e) {
            t->cursor++;
            txt_DeleteSel(t);
        }
    }
}

/* 0x574dd0 */
void txt_SaveUndo(void)
{
    TEXTPRIM *t = g_TextEntry;

    strcpy(g_UndoText, t->text);
    g_UndoCursor = t->cursor;
    g_UndoSel = t->sel;
}

/* 0x574e20: the keys of the text entry.
 * The loop is a for with the test of the entry and of the key as the
 * initial value and as the step of a flag: this gives the saves of esi
 * and edi in the prologue and the full copy of the test at the bottom.
 * A while loop shares the call of key_Any between the two tests; an if
 * with a do-while saves esi and edi after the first tests. */
void txt_Keys(void)
{
    union {
        int i;
        KEYEVENT e;
    } k;
    int cursor, sel;
    char buf[256];
    int more;

    for (more = g_TextEntry && (k.i = key_Any()) != 0; more;
         more = g_TextEntry && (k.i = key_Any()) != 0) {
        if (isprint(k.e.ch)) {
            txt_SaveUndo();
            txt_Insert(g_TextEntry, k.e.ch, g_TextEntry->size);
            continue;
        }
        if (k.e.key == 8 || k.e.key == 0x2e) {
            txt_SaveUndo();
            txt_Delete(g_TextEntry, k.e.key);
        }
        if (k.e.key == 0x25) {
            if (g_TextEntry->cursor > 0)
                g_TextEntry->cursor--;
            if (!(k.e.flags & 0x200))
                g_TextEntry->sel = g_TextEntry->cursor;
        } else if (k.e.key == 0x27) {
            if (g_TextEntry->cursor < (int)strlen(g_TextEntry->text))
                g_TextEntry->cursor++;
            if (!(k.e.flags & 0x200))
                g_TextEntry->sel = g_TextEntry->cursor;
        }
        if (k.e.ch == 3) {
            txt_SaveUndo();
            txt_Copy(g_TextEntry);
        } else if (k.e.ch == 0x18) {
            txt_SaveUndo();
            txt_Copy(g_TextEntry);
            txt_DeleteSel(g_TextEntry);
        } else if (k.e.ch == 0x16) {
            txt_SaveUndo();
            if (g_TextEntry->cursor != g_TextEntry->sel)
                txt_DeleteSel(g_TextEntry);
            txt_Paste(g_TextEntry);
        }
        if (k.e.key == 0x24) {
            g_TextEntry->cursor = 0;
            if (!(k.e.flags & 0x200))
                g_TextEntry->sel = 0;
        } else if (k.e.key == 0x23) {
            g_TextEntry->cursor = strlen(g_TextEntry->text);
            if (!(k.e.flags & 0x200))
                g_TextEntry->sel = g_TextEntry->cursor;
        } else if (k.e.key == 0x1b) {
            if (g_TextEntry->escape) {
                strncpy(g_TextEntry->text, g_TextOrig, g_TextEntry->size);
                g_TextEntry->text[g_TextEntry->size - 1] = 0;
                g_TextEntry->escape();
            }
            txt_End();
        } else if (k.e.key == 0x0d) {
            if (g_TextEntry->enter)
                g_TextEntry->enter();
            txt_End();
        }
        if (k.e.ch == 0x1a) {
            cursor = g_UndoCursor;
            sel = g_UndoSel;
            strcpy(buf, g_UndoText);
            txt_SaveUndo();
            strcpy(g_TextEntry->text, buf);
            g_TextEntry->cursor = cursor;
            g_TextEntry->sel = sel;
        }
    }
}

/* 0x575150 */
void txt_SetText(char *name, char *text)
{
    TEXTPRIM *t = txt_Find(name);

    if (!t) {
        Print("ERROR - [TEXT] Tried to set text for (%s) but was not found.", name);
        return;
    }
    if (!t->entry) {
        Print("ERROR - [TEXT] Tried to activate (%s) but was not registered.", name);
        return;
    }
    strncpy(t->text, text, t->size);
    t->text[t->size - 1] = 0;
}

/* 0x5751c0 */
void txt_SetState(char *name, int state)
{
    TEXTPRIM *t;

    if (*name) {
        t = txt_Find(name);
        if (t)
            t->state = state;
    }
}

/* 0x5751f0 */
int txt_IsActive(void)
{
    return g_TextEntry != 0;
}

/* 0x575200 */
TEXTPRIM *txt_Active(void)
{
    return g_TextEntry;
}
