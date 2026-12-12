/* screen.c -- the screens of the menus ([SCREEN]): each pair of a block
 * is an item of the screen (its windows, its cursor, its scroll lists, the
 * music, the button groups and the callbacks of the game: init, uninit,
 * pump, render, BMS, CINE). screen_Bind gives the callbacks by their
 * names; screen_Open and screen_Close start and stop the items of a
 * screen.
 * Reconstructed for dfsrc from dfbhd.exe (0x56fe00..0x570ac0); a C object
 * of NovaLogic's C library.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nlib.h"

PRIMLIST g_Screens;
int g_PumpStep;
SCREENFUNC g_RenderFunc;
SCREENFUNC g_PumpFunc;
unsigned int g_PumpTime;

/* 0x56fe00 */
void screen_Init(void)
{
    g_Screens.items = 0;
    g_Screens.count = 0;
    g_Screens.capacity = 0;
}

/* 0x56fe20: adds a copy of the item. */
SCREENITEM *screen_Add(SCREENITEM *s, int type)
{
    SCREENITEM *p;

    p = fmem_Alloc(sizeof(SCREENITEM), 1, 0);
    if (p) {
        *p = *s;
        prim_Add(&g_Screens, (char *)p, p, type, screen_Destroy);
    }
    return s;
}

/* 0x56fe70: a block [SCREEN]: an item for each pair. */
int screen_Parse(MNUBLOCK *b)
{
    SCREENITEM s;
    unsigned int i, j;

    for (i = 0; i < b->count; i++) {
        memset(&s, 0, sizeof(s));
        strcpy(s.name, b->name);
        if (!_stricmp(b->pair[i].key, "SCROLL")) {
            s.type = SCR_SCROLL;
            strcpy(s.u.scroll.line, b->pair[i].value);
            if (!scroll_Split(s.u.scroll.line, s.u.scroll.b, s.u.scroll.c,
                              s.u.scroll.func, s.u.scroll.e, &s.u.scroll.n[1],
                              &s.u.scroll.n[2], &s.u.scroll.n[3], &s.u.scroll.n[0]))
                s.type = 0;
        } else if (!_stricmp(b->pair[i].key, "WND")) {
            s.type = SCR_WND;
            strcpy(s.u.name, b->pair[i].value);
        } else if (!_stricmp(b->pair[i].key, "BMS")) {
            s.type = SCR_BMS;
            strcpy(s.u.bms.name, b->pair[i].value);
            for (j = 0; j < b->count; j++)
                if (!_stricmp(b->pair[j].key, "BMS_CALLBACK")) {
                    strcpy(s.u.bms.func, b->pair[j].value);
                    break;
                }
        } else if (!_stricmp(b->pair[i].key, "CINE")) {
            s.type = SCR_CINE;
            strcpy(s.u.bms.name, b->pair[i].value);
            for (j = 0; j < b->count; j++)
                if (!_stricmp(b->pair[j].key, "CINE_CALLBACK")) {
                    strcpy(s.u.bms.func, b->pair[j].value);
                    break;
                }
        } else if (!_stricmp(b->pair[i].key, "MUSICVARNUM")) {
            s.type = SCR_MUSIC;
            s.u.music.var = atoi(b->pair[i].value);
            for (j = 0; j < b->count; j++)
                if (!_stricmp(b->pair[j].key, "MUSICVAL")) {
                    s.u.music.val = atoi(b->pair[j].value);
                    break;
                }
        } else if (!_stricmp(b->pair[i].key, "CURSOR")) {
            s.type = SCR_CURSOR;
            strcpy(s.u.name, b->pair[i].value);
        } else if (!_stricmp(b->pair[i].key, "INIT_CALLBACK")) {
            s.type = SCR_INIT;
            strcpy(s.u.cb.func, b->pair[i].value);
            for (j = 0; j < b->count; j++)
                if (!_stricmp(b->pair[j].key, "INIT_DATA")) {
                    strcpy(s.u.cb.data, b->pair[j].value);
                    break;
                }
        } else if (!_stricmp(b->pair[i].key, "GROUP")) {
            s.type = SCR_GROUP;
            s.u.group.group = atoi(b->pair[i].value);
            for (j = i + 1; j < b->count; j++)
                if (!_stricmp(b->pair[j].key, "GROUP_DEFAULT_BUTTON")) {
                    strcpy(s.u.group.button, b->pair[j].value);
                    break;
                }
        } else if (!_stricmp(b->pair[i].key, "PUMP")) {
            s.type = SCR_PUMP;
            strcpy(s.u.cb.func, b->pair[i].value);
            for (j = 0; j < b->count; j++)
                if (!_stricmp(b->pair[j].key, "PUMP_RATE")) {
                    s.u.pump.rate = (float)atof(b->pair[j].value);
                    break;
                }
        } else if (!_stricmp(b->pair[i].key, "UNINIT_CALLBACK")) {
            s.type = SCR_UNINIT;
            strcpy(s.u.cb.func, b->pair[i].value);
            for (j = 0; j < b->count; j++)
                if (!_stricmp(b->pair[j].key, "UNINIT_DATA")) {
                    strcpy(s.u.cb.data, b->pair[j].value);
                    break;
                }
        } else if (!_stricmp(b->pair[i].key, "RENDER_CALLBACK")) {
            s.type = SCR_RENDER;
            strcpy(s.u.cb.func, b->pair[i].value);
        } else if (!_stricmp(b->pair[i].key, "MUSICVAL")
                   || !_stricmp(b->pair[i].key, "INIT_DATA")
#ifdef DFSRC_MODERN
                   /* the companion key of GROUP is GROUP_DEFAULT_BUTTON
                    * (retail skips GROUP_DEF_BUTTON: RETAIL_BUGS.md) */
                   || !_stricmp(b->pair[i].key, "GROUP_DEFAULT_BUTTON")
#endif
                   || !_stricmp(b->pair[i].key, "GROUP_DEF_BUTTON")
                   || !_stricmp(b->pair[i].key, "PUMP_RATE")
                   || !_stricmp(b->pair[i].key, "UNINIT_DATA"))
            continue;
        if (!screen_Add(&s, 12))
            return 0;
    }
    return 1;
}

/* 0x570490 */
void screen_DestroyAll(void)
{
    Print("[SCREEN] - %d primatives were destroyed.", prim_Destroy(&g_Screens));
}

/* SCR_BMS and SCR_CINE have each their own branch with the same call:
 * VC6 joins the two blocks at the place of the second. The p++ that only
 * occurs when !g_ScreenChanged gives retail's registers and its jump past
 * the add. */
/* 0x5704b0: starts the items of the screen. */
void screen_Open(char *name, int value)
{
    int i;
    PRIM *p;
    SCREENITEM *s;

    g_ScreenChanged = 0;
    p = g_Screens.items;
    for (i = 0; i < g_Screens.count && !g_ScreenChanged; i++) {
        s = p->data;
        if (s && !_stricmp(s->name, name)) {
            if (s->type == SCR_WND)
                wnd_Open(s->u.name);
            else if (s->type == SCR_BMS) {
                if (s->u.bms.fn)
                    s->u.bms.fn(&s->u);
            } else if (s->type == SCR_CINE) {
                if (s->u.bms.fn)
                    s->u.bms.fn(&s->u);
            } else if (s->type == SCR_MUSIC)
                SetMusicVar(s->u.music.var, s->u.music.val);
            else if (s->type == 3)
                ;
            else if (s->type == SCR_CURSOR)
                cursor_Set(s->u.name);
            else if (s->type == SCR_PUMP)
                screen_SetPump(s);
            else if (s->type == SCR_RENDER)
                screen_SetRender(s);
        }
        if (!g_ScreenChanged)
            p++;
    }
    for (i = 0, p = g_Screens.items; i < g_Screens.count; p++, i++) {
        if (g_ScreenChanged)
            return;
        s = p->data;
        if (s && !_stricmp(s->name, name) && s->type == SCR_INIT && s->u.cb.fn)
            s->u.cb.fn(s);
    }
    if (g_ScreenChanged)
        return;
    button_Reset();
    for (i = 0, p = g_Screens.items; i < g_Screens.count; p++, i++) {
        s = p->data;
        if (s && !_stricmp(s->name, name) && s->type == SCR_GROUP)
            button_SetGroup(s->u.group.group, s->u.group.button);
    }
    for (i = 0, p = g_Screens.items; i < g_Screens.count; p++, i++) {
        s = p->data;
        if (s && !_stricmp(s->name, name) && s->type == SCR_SCROLL) {
            scroll_Open(s->u.scroll.line, s->u.scroll.b, s->u.scroll.c, s->u.scroll.fn,
                        s->u.scroll.e, s->u.scroll.n[1], s->u.scroll.n[0]);
            scroll_SetColours(s->u.scroll.line, s->u.scroll.n[2], s->u.scroll.n[3]);
            if (s->u.scroll.fn)
                value = s->u.scroll.fn(scroll_Find(s->u.scroll.line), -1);
            scroll_Select(s->u.scroll.line, value);
        }
    }
    image_FreeUnused();
}

/* 0x570720: stops the items of the screen. */
void screen_Close(char *name)
{
    int i;
    PRIM *p;
    SCREENITEM *s;

    g_PumpFunc = 0;
    g_RenderFunc = 0;
    g_PumpStep = 0;
    g_PumpTime = 0;
    for (i = 0, p = g_Screens.items; i < g_Screens.count; p++, i++) {
        s = p->data;
        if (s && !_stricmp(s->name, name) && s->type == SCR_UNINIT && s->u.cb.fn)
            s->u.cb.fn(s);
    }
    image_KeepAll();
    for (i = 0, p = g_Screens.items; i < g_Screens.count; p++, i++) {
        s = p->data;
        if (s && !_stricmp(s->name, name)) {
            if (s->type == SCR_WND)
                wnd_Close(s->u.name);
            else if (s->type == SCR_MUSIC)
                ;
            else if (s->type == 3)
                ;
            else if (s->type == SCR_CURSOR)
                ((void (*)(char *))cursor_Clear)(s->u.name);
        }
    }
}

/* 0x570800: gives the callbacks of the game to the items by their names
 * (the table ends with an empty name); writes an error for each callback
 * that has no function. */
void screen_Bind(SCREENCB *cb)
{
    int i;
    PRIM *p;
    SCREENITEM *s;

    for (; cb && cb->name[0]; cb++) {
        for (i = 0, p = g_Screens.items; i < g_Screens.count; p++, i++) {
            s = p->data;
            if (!s)
                continue;
            switch (s->type) {
            case SCR_BMS:
                if (!_stricmp(s->u.bms.func, cb->name))
                    s->u.bms.fn = cb->fn;
                break;
            case SCR_CINE:
                if (!_stricmp(s->u.bms.func, cb->name))
                    s->u.bms.fn = cb->fn;
                break;
            case SCR_SCROLL:
                if (!_stricmp(s->u.scroll.func, cb->name))
                    s->u.scroll.fn = cb->fn;
                break;
            case SCR_INIT:
                if (!_stricmp(s->u.cb.func, cb->name))
                    s->u.cb.fn = cb->fn;
                break;
            case SCR_PUMP:
                if (!_stricmp(s->u.cb.func, cb->name))
                    s->u.cb.fn = cb->fn;
                break;
            case SCR_UNINIT:
                if (!_stricmp(s->u.cb.func, cb->name))
                    s->u.cb.fn = cb->fn;
                break;
            case SCR_RENDER:
                if (!_stricmp(s->u.cb.func, cb->name))
                    s->u.cb.fn = cb->fn;
                break;
            }
        }
    }
    for (i = 0, p = g_Screens.items; i < g_Screens.count; p++, i++) {
        s = p->data;
        if (!s)
            continue;
        switch (s->type) {
        case SCR_BMS:
            if (!s->u.bms.fn)
                Print("ERROR - [SCREEN] BMS callback function (%s) not found.", s->u.bms.func);
            break;
        case SCR_CINE:
            if (!s->u.bms.fn)
                Print("ERROR - [SCREEN] CINE callback function (%s) not found.", s->u.bms.func);
            break;
        case SCR_SCROLL:
            if (!s->u.scroll.fn)
                Print("ERROR - [SCREEN] SCROLL callback function (%s) not found.", s->u.scroll.func);
            break;
        case SCR_INIT:
            if (!s->u.cb.fn)
                Print("ERROR - [SCREEN] MENUINIT callback function (%s) not found.", s->u.cb.func);
            break;
        case SCR_PUMP:
            if (!s->u.cb.fn)
                Print("ERROR - [SCREEN] CODEPUMP callback function (%s) not found.", s->u.cb.func);
            break;
        case SCR_UNINIT:
            if (!s->u.cb.fn)
                Print("ERROR - [SCREEN] MENUUNINIT callback function (%s) not found.", s->u.cb.func);
            break;
        }
    }
}

/* 0x570a30: the pump of the screen: its function and its step in ticks
 * of the timer (PUMP_RATE in seconds). */
void screen_SetPump(SCREENITEM *s)
{
    g_PumpFunc = s->u.cb.fn;
    g_PumpStep = (int)(s->u.pump.rate * 60.0f);
    g_PumpTime = g_Timer.ticks - (int)(s->u.pump.rate * 60.0f);
}

/* 0x570a70 */
void screen_SetRender(SCREENITEM *s)
{
    g_RenderFunc = s->u.cb.fn;
}

/* 0x570a80 */
void screen_Pump(void)
{
    if (g_PumpFunc && (unsigned int)g_Timer.ticks > g_PumpTime) {
        g_PumpFunc();
        g_PumpTime = g_PumpStep + g_Timer.ticks;
    }
}

/* 0x570ab0 */
void screen_Render(void)
{
    if (g_RenderFunc)
        g_RenderFunc();
}
