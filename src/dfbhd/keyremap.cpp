// keyremap.cpp -- the controls of the menus: the remap of the keys, the
// mouse and the joystick (keylist.k, def_keys.bin, default.key,
// userdef.key), the volumes and the options of the flight.
// Reconstructed for dfsrc from dfbhd.exe (0x4e28d0..0x4e7210). The name of
// the file is ours (the boundaries of the map, not proven). Written so
// far: the list of the keys and the volume sliders.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "menu.h"
#include "pilot.h"
#include "startup.h"
#include "display.h"

extern "C" struct FILESTATE g_File;                          // 0xf65680 (file.c)
#define g_FileSource (*(int *)((char *)&g_File + 0x14))      // 0xf65694, g_File.diskFirst

// A line of the list of the remap (0x12c bytes, at 0xa790f0): the bindings
// of a key of the player and their text.
struct REMAPLINE {
    int id;                                     // +0x00
    unsigned int flags;                         // +0x04
    int order;                                  // +0x08
    int order2;                                 // +0x0c
    short bind[4];                              // +0x10
    char bind1c;                                // +0x18
    char bind1d;                                // +0x19
    char unknown1a[0x1c - 0x1a];
    int cmd;                                    // +0x1c
    int index;                                  // +0x20, of the key of the player
    char desc[0x80];                            // +0x24
    char text[0x80];                            // +0xa4
    char sel[7];                                // +0x124, the buttons of the columns are selected
    char unknown12b;
};

// The globals of this file (menu.h; .bss 0xa78fa8..0xa87044).
int g_a78fa8;                                                // 0xa78fa8, the hat of the joystick: 1 turns, 2 weapons
int g_a78fac;                                                // 0xa78fac, the wheel of the mouse: 1 turbo, 2 weapons
int g_a78fb0;                                                // 0xa78fb0
int g_a78fb4;                                                // 0xa78fb4, the device of the remap
int g_a78fb8;                                                // 0xa78fb8
int g_a78fbc;                                                // 0xa78fbc
int g_a78fc0;                                                // 0xa78fc0
int g_a78fc4;                                                // 0xa78fc4
int g_a78fc8;                                                // 0xa78fc8 (not used)
int g_a78fcc;                                                // 0xa78fcc, the line that is remapped
int g_JoyAxes[8];                                            // 0xa78fd0, the axes of the joystick when the remap of an axis starts
char g_a78ff0[0x100];                                        // 0xa78ff0
REMAPLINE g_RemapLines[190];                                 // 0xa790f0 (the next global is at 0xa8702c)
unsigned int g_a8702c;                                       // 0xa8702c, the slot of the mouse handler of the remap
int g_a87034;                                                // 0xa87034
int g_a87038;                                                // 0xa87038
int g_a8703c;                                                // 0xa8703c
int g_a87040;                                                // 0xa87040, the version line of userdef.key was read
int CompareKeys(const void *a, const void *b);               // 0x4e42b0

// 0x4e28d0: the buttons "select_control": the device of the remap
// (PARAM1: 0 the keyboard, 1 the mouse, 2 the joystick); the name of
// the button without its last character is the text of the device.
int select_control(BUTTONPRIM *b, int state)
{
    char name[0x40];
    STRINGDATA *s;

    // The text in a local s (not in the argument list) makes VC6 push the
    // other arguments after the call of string_Find and pop its argument
    // with those of txt_SetBuffer, as retail.
    if (state) {
        g_a78fb4 = atoi(b->param1);
        strncpy(name, b->name, 0x40);
        name[strlen(name) - 1] = 0;
        switch (g_a78fb4) {
        case 0:
            s = (STRINGDATA *)string_Find("REMAP_Keyboard");
            txt_SetBuffer(name, s->text, 0x80, menus_TextDone, menus_TextDone);
            break;
        case 1:
            s = (STRINGDATA *)string_Find("REMAP_Mouse");
            txt_SetBuffer(name, s->text, 0x80, menus_TextDone, menus_TextDone);
            break;
        case 2:
            s = (STRINGDATA *)string_Find("REMAP_Joystick");
            txt_SetBuffer(name, s->text, 0x80, menus_TextDone, menus_TextDone);
            break;
        }
        Unknown4e39e0(g_a8703c, b->param2);
    }
    return 1;
}

// 0x4e29c0: copies the keys of the player into the commands of the game.
void SetGameKeys(void)
{
    PLAYER *p = g_Pilot;
    int i;

    for (i = 0; i < p->numKeys; i++) {
        KEYDEF *k = &p->keys[i];
        int n = k->cmd;

        g_KeyCmdDefs[n].flags = k->flags;
        g_KeyCmdDefs[n].key = k->bind[0];
        g_KeyCmdDefs[n].key3 = k->bind[1];
        g_KeyCmdDefs[n].key2 = k->bind[2];
        g_KeyCmdDefs[n].key4 = k->bind[3];
        g_KeyCmdDefs[n].button = k->bind1c;
        g_KeyCmdDefs[n].button2 = k->bind1d;
    }
}

int KeyFree(unsigned char key);                              // 0x4e49f0
int MouseFree(unsigned int bits);                            // 0x4e49a0
int JoyButtonFree(int button);                               // 0x4e4940
void remap_SetKey4(int k, int key);                          // 0x4e3270
void remap_SetButton(int k, int button);                     // 0x4e32f0

// Gives the button (or POV hat 0x81..0x84) b of the joystick to the line
// g_a78fb0, when no key that is not an axis has it. Returns 1 when it gives
// it.
inline int RemapJoy(int b)
{
    PLAYER *p = g_Pilot;
    int i;

    for (i = 0; i < p->numKeys; i++) {
        if (p->keys[i].flags & 0x800)
            continue;
        if ((unsigned char)p->keys[i].bind1d == b)
            return 0;
        if (!p->keys[i].bind1d && !p->keys[i].bind[1] && (unsigned char)p->keys[i].bind1c == b)
            return 0;
    }
    for (i = 0; i < g_Pilot->numKeys; i++) {
        if ((unsigned char)g_Pilot->keys[i].bind1d == b)
            g_Pilot->keys[i].bind1d = 0;
        if ((unsigned char)g_Pilot->keys[i].bind1c == b)
            g_Pilot->keys[i].bind1c = 0;
    }
    g_Pilot->keys[g_a78fb0].bind1c = b;
    Unknown4e37e0();
    Unknown4e39e0(g_a8703c, g_a78ff0);
    g_a78fb8 = 0;
    return 1;
}

// near: the registers and the order of the blocks.
// 0x4e2a40: the button "pumpctrlremap": in each frame of the remap of the
// line g_a78fcc, the key, the mouse button or axis, or the joystick button,
// axis or hat that the player presses for the column that is selected.
// When the remap ends, the menu gets the mouse and the focus again.
// Retail sets no result (the screen pump ignores it), thus void. With int
// and no return at the end, VC6 drops the epilogue: the end falls into the
// loop of sel[2] and the game hangs when a remap starts.
extern "C" void pumpctrlremap(BUTTONPRIM *b, int a)
{
    int key;
    int i;
    unsigned int bits;
    int k;
    REMAPLINE *line;

    if (!g_a78fb8)
        return;
    key = key_Any();
    if ((char)key == 27) {
        g_a78fb8 = 0;
        key = 0;
    }
    if (g_RemapLines[g_a78fcc].sel[0]) {
        if (key) {
            do {
                if (KeyFree(key)) {
                    for (i = 0; i < g_Pilot->numKeys; i++) {
                        if (g_Pilot->keys[i].bind[1] == (unsigned char)key)
                            g_Pilot->keys[i].bind[1] = 0;
                        if (g_Pilot->keys[i].bind[0] == (unsigned char)key)
                            g_Pilot->keys[i].bind[0] = 0;
                    }
                    g_Pilot->keys[g_a78fb0].bind[0] = (unsigned char)key;
                    Unknown4e37e0();
                    Unknown4e39e0(g_a8703c, g_a78ff0);
                    g_a78fb8 = 0;
                }
            } while (key_Any());
        }
    } else if (g_RemapLines[g_a78fcc].sel[1]) {
        bits = g_a78fbc;
        if (bits) {
            for (i = 0; i < g_Pilot->numKeys; i++) {
                if (g_Pilot->keys[i].flags & 0x800)
                    continue;
                if (g_Pilot->keys[i].bind[3] & bits)
                    goto taken;
                if (!g_Pilot->keys[i].bind[3] && !g_Pilot->keys[i].bind[1]
                    && !(g_Pilot->keys[i].flags & 0x180) && (g_Pilot->keys[i].bind[2] & bits))
                    goto taken;
            }
            for (i = 0; i < g_Pilot->numKeys; i++) {
                if (g_Pilot->keys[i].bind[3] == (int)bits)
                    g_Pilot->keys[i].bind[3] = 0;
                if (g_Pilot->keys[i].bind[2] == (int)bits)
                    g_Pilot->keys[i].bind[2] = 0;
            }
            g_Pilot->keys[g_a78fb0].bind[2] = (short)bits;
            Unknown4e37e0();
            Unknown4e39e0(g_a8703c, g_a78ff0);
            g_a78fb8 = 0;
        }
    } else if (g_RemapLines[g_a78fcc].sel[4]) {
        joy_Update();
        for (k = 1; k < 0x81; k++)
            if ((g_JoyState.bits[(k - 1) >> 5] & (1 << ((k - 1) & 0x1f))) && RemapJoy(k))
                break;
        if (*(char *)&g_JoyState.bits[4] & 1)
            RemapJoy(0x81);
        else if (*(char *)&g_JoyState.bits[4] & 2)
            RemapJoy(0x82);
        else if (*(char *)&g_JoyState.bits[4] & 4)
            RemapJoy(0x83);
        else if (*(char *)&g_JoyState.bits[4] & 8)
            RemapJoy(0x84);
    } else if (g_RemapLines[g_a78fcc].sel[2]) {
        while ((key = key_Any()) != 0) {
            if ((char)key == 27) {
                g_a78fb8 = 0;
                break;
            }
            for (i = 0; i < g_Pilot->numKeys; i++) {
                if (g_Pilot->keys[i].bind[1] == (unsigned char)key)
                    break;
                if (!(g_Pilot->keys[i].flags & 0x800) && g_Pilot->keys[i].bind[0] == (unsigned char)key)
                    goto next;
            }
            for (i = 0; i < g_Pilot->numKeys; i++)
                if (g_Pilot->keys[i].bind[0] == (unsigned char)key)
                    g_Pilot->keys[i].bind[0] = 0;
            g_Pilot->keys[g_a78fb0].bind[1] = (unsigned char)key;
            g_Pilot->keys[g_a78fb0].bind1d = 0;
            g_Pilot->keys[g_a78fb0].bind[3] = 0;
            Unknown4e37e0();
            Unknown4e39e0(g_a8703c, g_a78ff0);
            g_a78fb8 = 0;
        next:
            ;
        }
    } else if (g_RemapLines[g_a78fcc].sel[3]) {
        if (g_a78fbc) {
            if (MouseFree(g_a78fbc)) {
                remap_SetKey4(g_a78fb0, g_a78fbc);
                g_a78fb8 = 0;
            } else
                g_a78fbc = 0;
        }
    } else if (g_RemapLines[g_a78fcc].sel[5]) {
        joy_Update();
        for (k = 1; k < 0x81; k++)
            if ((g_JoyState.bits[(k - 1) >> 5] & (1 << ((k - 1) & 0x1f))) && JoyButtonFree(k)) {
                remap_SetButton(g_a78fb0, k);
                g_a78fb8 = 0;
                break;
            }
    }
    if (0) {
    taken:
        g_a78fbc = 0;
    }
    if (!g_a78fb8) {
        mouse_AddHandler(0, &g_a8702c);
        button_Lock(0);
        button_SetFocus(0);
        line = &g_RemapLines[g_a78fcc];
        line->sel[0] = 0;
        line->sel[2] = 0;
        line->sel[1] = 0;
        line->sel[3] = 0;
        line->sel[4] = 0;
        line->sel[5] = 0;
        g_a78fbc = 0;
        g_a78fc0 = 0;
        g_a78fc4 = 0;
        line->sel[6] = 0;
        Unknown4e39e0(g_a8703c, g_a78ff0);
    }
}

// pumpctrlremap (above) calls these two; our compiler would inline them.
#pragma auto_inline(off)
// 0x4e3270: gives the key (the fourth binding) to the command k and takes
// it from the commands that have it as their third.
void remap_SetKey4(int k, int key)
{
    int i;

    short *p;

    // Retail clears the binding through a pointer (lea): the clear is a
    // memset of the binding (VC6 inlines it as one store through the
    // pointer). With *p = 0 VC6 folds the pointer into the address.
    for (i = 0; i < g_Pilot->numKeys; i++) {
        p = &g_Pilot->keys[i].bind[2];
        if (*p == key)
            memset(p, 0, sizeof(*p));
    }
    g_Pilot->keys[k].bind[3] = key;
    g_Pilot->keys[k].bind1d = 0;
    Unknown4e37e0();
    Unknown4e39e0(g_a8703c, g_a78ff0);
}

// 0x4e32f0: gives the button to the command k (and takes it from the
// commands that have it).
void remap_SetButton(int k, int button)
{
    int i;

    char *p;

    // The clear is a memset, as in remap_SetKey4.
    for (i = 0; i < g_Pilot->numKeys; i++) {
        p = &g_Pilot->keys[i].bind1c;
        if ((unsigned char)*p == button)
            memset(p, 0, sizeof(*p));
    }
    g_Pilot->keys[k].bind1d = button;
    Unknown4e37e0();
    Unknown4e39e0(g_a8703c, g_a78ff0);
}

#pragma auto_inline(on)

// 0x4e3370: the mouse handler of the remap: the button or the axis that
// the player moves.
void remap_Mouse(UINT event, int buttons)
{
    switch (event) {
    case 1:
        if (g_Mouse.dx | g_Mouse.dy)
            g_a78fc0 = abs(g_Mouse.dx) > abs(g_Mouse.dy) ? 0x100000 : 0x200000;
        break;
    case 2:
        g_a78fbc = 1;
        break;
    case 8:
        g_a78fbc = 2;
        break;
    case 0x20:
        g_a78fbc = 0x10;
        break;
    case 0x100:
        g_a78fbc = 0x400;
        break;
    case 0x200:
        g_a78fbc = 0x800;
        break;
    }
}

// 0x4e3420: the scroll bar "keylist_scroll": the list of the keys.
int keylist_scroll(SCROLLPRIM *s, int pos)
{
    if (pos == -1) {
        s->pos = 0;
        g_a8703c = 0;
        g_a87034 = s->items;
        Unknown4e39e0(0, g_a78ff0);
        return g_a87038;
    }
    if (g_a8703c != s->pos) {
        g_a8703c = s->pos;
        Unknown4e39e0(s->pos, s->button);
    }
    return 0;
}

// 0x4e3490: the buttons "Key_listDOWN" and "Key_listUP".
void Key_listDOWN(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, state);
        g_a8703c = b->scroll->pos;
        Unknown4e39e0(b->scroll->pos, b->param1);
    }
}

// 0x4e34e0: the lines of the list of the remap: the keys of the player
// that can be remapped (flag 0x800, not 0x20), with their texts, sorted
// (CompareKeys); their count.
int Unknown4e34e0(void)
{
    char mod[0x20];
    char key[0x20];
    int n;
    short i;
    KEYDEF *k;
    char *t;

    memset(g_RemapLines, 0, sizeof(g_RemapLines));
    n = 0;
    for (i = 0; i < g_Pilot->numKeys; i++) {
        k = &g_Pilot->keys[i];
        if ((k->flags & 0x20) || !(k->flags & 0x800))
            continue;
        g_RemapLines[n].id = k->id;
        g_RemapLines[n].flags = k->flags;
        g_RemapLines[n].order = k->order;
        g_RemapLines[n].order2 = k->order2;
        g_RemapLines[n].bind[0] = k->bind[0];
        g_RemapLines[n].bind[1] = k->bind[1];
        g_RemapLines[n].bind[2] = k->bind[2];
        g_RemapLines[n].bind[3] = k->bind[3];
        g_RemapLines[n].bind1c = k->bind1c;
        g_RemapLines[n].bind1d = k->bind1d;
        g_RemapLines[n].cmd = k->cmd;
        g_RemapLines[n].index = i;
        strcpy(g_RemapLines[n].desc, MenuText2Default("Text", k->name, g_KeyCmdDefs[k->cmd].text));
        KeyName(mod, key, k->bind[0]);
        if (k->bind[0]) {
            t = g_RemapLines[n].text;
            *t = 0;
            if (k->flags & 0x100)
                strcat(t, MenuText2Default("Keys", "Ctrl-", "XXCtrl - "));
            if (k->flags & 0x80)
                strcat(t, MenuText2Default("Keys", "Alt-", "XXAlt - "));
            if (k->bind[1] == 0x10)
                strcat(t, MenuText2Default("Keys", "Shift-", "XXShift - "));
            strcat(t, MenuText2Default("Keys", mod, key));
        }
        if (++n >= 190)
            break;
    }
    qsort(g_RemapLines, n, sizeof(REMAPLINE), CompareKeys);
    return n;
}

// 0x4e3780: the start of the screen of the remap (DATA: the name of the
// list of the keys).
int initkeyremap(SCREENITEM *s)
{
    strcpy(g_a78ff0, s->u.cb.data);
    g_a78fb4 = 0;
    g_a87038 = Unknown4e34e0();
    g_a03394 = g_Pilot->numKeys;
    return g_Pilot->numKeys;
}

// 0x4e37e0: the texts of the bindings of the lines of the remap (the
// keys of the player without flag 0x20): Ctrl-, Alt-, Shift- and the key.
void Unknown4e37e0(void)
{
    char mod[0x20];
    char key[0x20];
    short n;
    short i;
    REMAPLINE *l;
    KEYDEF *k;
    char *t;

    if (!g_a87038)
        return;
    n = 0;
    l = g_RemapLines;
    for (i = 0; i < g_Pilot->numKeys; i++) {
        k = &g_Pilot->keys[l->index];
        if (k->flags & 0x20)
            continue;
        t = l->text;
        l->text[0] = 0;
        l->flags = k->flags;
        l->bind[0] = k->bind[0];
        l->bind[1] = k->bind[1];
        l->bind[2] = k->bind[2];
        l->bind[3] = k->bind[3];
        l->bind1c = k->bind1c;
        l->bind1d = k->bind1d;
        KeyName(mod, key, k->bind[0]);
        if (k->bind[0]) {
            *t = 0;
            if (k->flags & 0x100)
                strcat(t, MenuText2Default("Keys", "Ctrl-", "XXCtrl - "));
            if (k->flags & 0x80)
                strcat(t, MenuText2Default("Keys", "Alt-", "XXAlt - "));
            if (k->bind[1] == 0x10)
                strcat(t, MenuText2Default("Keys", "Shift-", "XXShift - "));
            strcat(t, MenuText2Default("Keys", mod, key));
        }
        n++;
        l = &g_RemapLines[n];
    }
}

// 0x4e39e0: the buttons <name>0, <name>1... of the list of the remap from
// the line pos: the command and the binding of the device g_a78fb4 (0 the
// keys, 1 the mouse, 2 the joystick), and the selection.
void Unknown4e39e0(int pos, char *name)
{
    char button[0x100];
    char text[0x80];
    BUTTONPRIM *b;
    REMAPLINE *l;
    int i;
    int c;

    switch (g_a78fb4) {
    case 0:
        for (i = 0; i < g_a87034; i++) {
            l = &g_RemapLines[pos + i];
            sprintf(button, "%s%d", name, i);
            b = button_Find(button);
            if (!b)
                continue;
            strncpy(b->unknown1e8, l->text, 0x80);
            txt_SetBuffer(button, l->desc, 0x80, menus_TextDone, menus_TextDone);
            b->unknown2ec = pos + i;
            if (b->group) {
                if (b->state == 2)
                    b->state = 0;
                if (l->sel[0])
                    b->state = 2;
            }
        }
        break;
    case 1:
        for (i = 0; i < g_a87034; i++) {
            l = &g_RemapLines[pos + i];
            sprintf(button, "%s%d", name, i);
            b = button_Find(button);
            if (!b)
                continue;
            text[0] = 0;
            switch (l->bind[2]) {
            case 2:
                strcat(text, MenuText2Default("Keys", "RIGHT", "XXRight"));
                break;
            case 1:
                strcat(text, MenuText2Default("Keys", "LEFT", "XXLeft"));
                break;
            case 0x10:
                strcat(text, MenuText2Default("Keys", "MIDDLE", "XXMiddle"));
                break;
            case 0x800:
                strcat(text, MenuText2Default("Keys", "MWHLDN", "XXMouse Whl Dn"));
                break;
            case 0x400:
                strcat(text, MenuText2Default("Keys", "MWHLUP", "XXMouse Whl Up"));
                break;
            }
            strncpy(b->unknown1e8, text, 0x80);
            txt_SetBuffer(button, l->desc, 0x80, menus_TextDone, menus_TextDone);
            if (b->group) {
                if (b->state == 2)
                    b->state = 0;
                // RETAIL BUG: the selection of the line that the button
                // showed before, not of the new line.
#ifdef DFSRC_MODERN
                if (l->sel[1])
#else
                if (g_RemapLines[b->unknown2ec].sel[1])
#endif
                    b->state = 2;
            }
            b->unknown2ec = pos + i;
        }
        break;
    case 2:
        for (i = 0; i < g_a87034; i++) {
            l = &g_RemapLines[pos + i];
            sprintf(button, "%s%d", name, i);
            b = button_Find(button);
            if (!b)
                continue;
            text[0] = 0;
            if (l->bind1c) {
                c = (unsigned char)l->bind1c;
                switch (c) {
                case 0x81:
                    sprintf(text, MenuText2Default("Keys", "Hat_up", "!Hat Up"), c);
                    break;
                case 0x82:
                    sprintf(text, MenuText2Default("Keys", "Hat_down", "!Hat Down"), c);
                    break;
                case 0x83:
                    sprintf(text, MenuText2Default("Keys", "Hat_left", "!Hat Left"), c);
                    break;
                case 0x84:
                    sprintf(text, MenuText2Default("Keys", "Hat_right", "!Hat Right"), c);
                    break;
                default:
                    sprintf(text, MenuText2Default("Keys", "JOYBUTTON", "!Button %d"), c);
                    break;
                }
            }
            strncpy(b->unknown1e8, text, 0x80);
            txt_SetBuffer(button, l->desc, 0x80, menus_TextDone, menus_TextDone);
            b->unknown2ec = pos + i;
            if (b->group) {
                if (b->state == 2)
                    b->state = 0;
                if (l->sel[4])
                    b->state = 2;
            }
        }
        break;
    }
}

// 0x4e3e40: the buttons of the five columns of the list of the remap from
// the line pos (<name>0.., <name>10.., <name>20.., <name>30.., <name>40..):
// the command, the key, the button of the mouse and the two bindings of
// the joystick, and their selection.
void Unknown4e3e40(int pos, char *name)
{
    char button[0x100];
    char key[0x20];
    char mod[0x20];
    char text[0x80];
    BUTTONPRIM *b;
    REMAPLINE *l;
    int i;

    for (i = 0; i < g_a87034; i++) {
        l = &g_RemapLines[pos + i];
        sprintf(button, "%s%d", name, i);
        b = button_Find(button);
        if (b) {
            strncpy(b->unknown1e8, l->text, 0xff);
            txt_SetBuffer(button, l->desc, 0x80, menus_TextDone, menus_TextDone);
            b->unknown2ec = pos + i;
            if (b->group) {
                if (b->state == 2)
                    b->state = 0;
                if (l->sel[0])
                    b->state = 2;
            }
        }
        sprintf(button, "%s%d", name, i + 10);
        b = button_Find(button);
        if (b) {
            text[0] = 0;
            if (l->bind[1]) {
                KeyName(mod, key, l->bind[1]);
                strcat(text, MenuText2Default("Keys", mod, key));
            }
            strncpy(b->unknown1e8, text, 0xff);
            b->unknown2ec = pos + i;
            if (b->group) {
                if (b->state == 2)
                    b->state = 0;
                if (l->sel[2])
                    b->state = 2;
            }
        }
        sprintf(button, "%s%d", name, i + 20);
        b = button_Find(button);
        if (b) {
            text[0] = 0;
            switch (l->bind[3]) {
            case 2:
                strcat(text, MenuText2Default("Keys", "RIGHT", "XXRight"));
                break;
            case 1:
                strcat(text, MenuText2Default("Keys", "LEFT", "XXLeft"));
                break;
            case 0x10:
                strcat(text, MenuText2Default("Keys", "MIDDLE", "XXMiddle"));
                break;
            case 0x800:
                strcat(text, MenuText2Default("Keys", "MWHLDN", "XXMouse Whl Dn"));
                break;
            case 0x400:
                strcat(text, MenuText2Default("Keys", "MWHLUP", "XXMouse Whl Up"));
                break;
            }
            strncpy(b->unknown1e8, text, 0xff);
            b->unknown2ec = pos + i;
            if (b->group) {
                if (b->state == 2)
                    b->state = 0;
                if (l->sel[3])
                    b->state = 2;
            }
        }
        sprintf(button, "%s%d", name, i + 30);
        b = button_Find(button);
        if (b) {
            text[0] = 0;
            if (l->bind1c)
                sprintf(text, "%d", (unsigned char)l->bind1c);
            strncpy(b->unknown1e8, text, 0xff);
            b->unknown2ec = pos + i;
        }
        sprintf(button, "%s%d", name, i + 40);
        b = button_Find(button);
        if (b) {
            text[0] = 0;
            if (l->bind1d)
                sprintf(text, "%d", (unsigned char)l->bind1d);
            strncpy(b->unknown1e8, text, 0xff);
            b->unknown2ec = pos + i;
            if (b->group) {
                if (b->state == 2)
                    b->state = 0;
                if (l->sel[5])
                    b->state = 2;
            }
        }
    }
}

// 0x4e42b0: the order of the keys of the list: by their flags, then by
// their order (0 is after the others).
int CompareKeys(const void *a, const void *b)
{
    KEYDEF *ka = (KEYDEF *)a;
    KEYDEF *kb = (KEYDEF *)b;
    int d;
    int oa, ob;

    d = ka->flags - kb->flags;
    if (d == 0) {
        oa = ka->order;
        ob = kb->order;
        if (!oa)
            oa = 999999;
        if (!ob)
            ob = 999999;
        d = oa - ob;
    }
    return d;
}

// 0x4e42e0: a line of a key file: the version, then the index, the
// command and the bindings of a key (hexadecimal).
int ParseKeyLine(TOKENS *t, int line)
{
    char ver[0x20];
    char *first;
    int i;
    int id;

    if (t) {
        first = t->token[0];
        if (!g_a87040) {
            sprintf(ver, "v-0x%08x", *(int *)"0133");
            if (!_stricmp(first, ver)) {
                g_a87040 = 1;
                return 0;
            }
        }
        i = atoi(t->token[0]);
        id = HexValue(t->token[1]);
        if (g_KeyDefs[i].id == id) {
            g_KeyDefs[i].bind[0] = HexValue(t->token[2]);
            g_KeyDefs[i].bind[1] = HexValue(t->token[3]);
            g_KeyDefs[i].bind[2] = HexValue(t->token[4]);
            g_KeyDefs[i].bind[3] = HexValue(t->token[5]);
            g_KeyDefs[i].bind1c = HexValue(t->token[6]);
            g_KeyDefs[i].bind1d = HexValue(t->token[7]);
        }
    }
    return 0;
}

// 0x4e43d0: writes the key map in keylist.key (a text: the version, then
// each key with its bindings and its description).
void WriteKeyList(void)
{
    char text[0x80];
    char line[0x100];
    char key[0x80];
    int i;
    FILE *f;
    char *s2;
    char *s3;
    char *s1;
    KEYDEF *d;

    DeleteFileA("keylist.key");
    f = fopen("keylist.key", "a+t");
    if (!f)
        return;
    sprintf(line, "v-0x%08x  %d If the Version is out of sync, the CommandCodes may not work sync\n",
            *(int *)"0133", g_NumKeys);
    fprintf(f, line);
    sprintf(line, "//Index ,    SEQ , Base Key,  Mod Key,  Mouse , MMouse,  Joy, MJoy,          Description\n");
    fprintf(f, line);
    for (i = 0; i < g_NumKeys; i++) {
        d = &g_KeyDefs[i];
        if (d->flags & 0x800000)
            s3 = " Action on Key Up only";
        else
            s3 = " ";
        if (d->flags & 0x800)
            s1 = "*";
        else
            s1 = " ";
        if (d->flags & 0x4000000)
            s2 = "*";
        else
            s2 = " ";
        key[0] = 0;
        KeyCmdName(&g_KeyCmdDefs[d->cmd], key);
        strcpy(text, MenuText2Default("Text", d->name, g_KeyCmdDefs[d->cmd].text));
        sprintf(line, "%4d,      0x%04x,   0x%04x,  0x%04x,   0x%04x, 0x%04x, 0x%02x, 0x%02x, %4d, %s%s, %27s    ,%s    %s\n",
                i, d->id, d->bind[0], d->bind[1], d->bind[2], d->bind[3],
                (unsigned char)d->bind1c, (unsigned char)d->bind1d, d->cmd, s1, s2, text, key, s3);
        fprintf(f, line);
    }
    fclose(f);
}

// 0x4e45c0: the key map of the game: def_keys.bin (a player), else the
// commands of the table that can be remapped (190 at most); then the keys
// of zboard.key (when the API is registered) and of default.key.
// g_KeyDefs[n].field (not a pointer d) gives retail's pointer; each branch
// stores its own count.
void LoadKeyDefs(void)
{
    PLAYER p;
    FILE *f;
    short i;
    int n;
    int old;

    f = fopen("def_keys.bin", "rb");
    if (f) {
        fseek(f, 0x10, SEEK_SET);
        fread(&p, sizeof(p), 1, f);
        memcpy(g_KeyDefs, p.keys, sizeof(g_KeyDefs));
        fclose(f);
        g_NumKeys = p.numKeys;
    } else {
        memset(g_KeyDefs, 0, sizeof(g_KeyDefs));
        n = 0;
        for (i = 0; i < 0x300; i++) {
            if (!(g_KeyCmdDefs[i].flags & 0x4000000))
                continue;
            g_KeyDefs[n].cmd = i;
            g_KeyDefs[n].id = g_KeyCmdDefs[i].id;
            g_KeyDefs[n].flags = g_KeyCmdDefs[i].flags;
            g_KeyDefs[n].order = g_KeyCmdDefs[i].type;
            g_KeyDefs[n].order2 = g_KeyCmdDefs[i].order;
            g_KeyDefs[n].bind[0] = g_KeyCmdDefs[i].key;
            g_KeyDefs[n].bind[1] = g_KeyCmdDefs[i].key3;
            g_KeyDefs[n].bind[2] = g_KeyCmdDefs[i].key2;
            g_KeyDefs[n].bind[3] = g_KeyCmdDefs[i].key4;
            g_KeyDefs[n].bind1c = g_KeyCmdDefs[i].button;
            g_KeyDefs[n].bind1d = g_KeyCmdDefs[i].button2;
            strcpy(g_KeyDefs[n].name, g_KeyCmdDefs[i].name);
            if (++n == 190)
                break;
        }
        g_NumKeys = n;
    }
    if (g_ApiRegistered) {
        old = g_FileSource;
        g_a87040 = 0;
        g_FileSource = 1;
        ParseFile("zboard.key", ParseKeyLine, 0);
        g_FileSource = old;
        g_a87040 = 1;
    }
    if (file_ExistsEx("default.key")) {
        old = g_FileSource;
        g_a87040 = 0;
        g_FileSource = 1;
        ParseFile("default.key", ParseKeyLine, 0);
        g_FileSource = old;
        g_a87040 = 1;
    }
}

// 0x4e47b0: the buttons "Key_default": the keys of the key file PARAM2
// (zboard.key, userdef.key, ...) for the keys of the player that have the
// same order (the keys of flag 0x20 only when the file has a version);
// without a press, the button is off for zboard.key when the API is not
// registered and for userdef.key when there is none.
void Key_default(BUTTONPRIM *b, int state)
{
    int old;
    int i;
    KEYDEF *d;
    KEYDEF *k;

    if (state) {
        g_a87040 = 0;
        if (b->param2) {
            old = g_FileSource;
            g_a87040 = 0;
            g_FileSource = 1;
            ParseFile(b->param2, ParseKeyLine, 0);
            g_FileSource = old;
            g_a87040 = 1;
        }
        for (i = 0; i < g_NumKeys; i++) {
            d = &g_KeyDefs[i];
            k = &g_Pilot->keys[i];
            if (!(d->flags & 0x20) || g_a87040) {
                if (k->order == d->order) {
                    k->flags = d->flags;
                    k->order = d->order;
                    k->order2 = d->order2;
                    k->bind[0] = d->bind[0];
                    k->bind[1] = d->bind[1];
                    k->bind[2] = d->bind[2];
                    k->bind[3] = d->bind[3];
                    k->bind1c = d->bind1c;
                    k->bind1d = d->bind1d;
                }
            }
        }
        Unknown4e37e0();
        Unknown4e39e0(g_a8703c, b->param1);
        return;
    }
    if (b->param2) {
        if (!_stricmp(b->param2, "zboard.key") && !g_ApiRegistered) {
            b->state = 3;
            b->image[0] = 0;
            b->string[0] = 0;
        }
        if (!_stricmp(b->param2, "userdef.key") && !file_Exists("userdef.key")) {
            b->state = 3;
            b->image[0] = 0;
            b->string[0] = 0;
        }
    }
}

// pumpctrlremap (0x4e2a40) calls these two; our compiler would inline them.
#pragma auto_inline(off)
// 0x4e4940: may the button of the joystick be given to a key? Not when a
// key that is not an axis (0x800) has it.
int JoyButtonFree(int button)
{
    int i;

    for (i = 0; i < g_Pilot->numKeys; i++) {
        if ((g_Pilot->keys[i].bind1d & 0xff) == button)
            return 1;
        if (!(g_Pilot->keys[i].flags & 0x800) && !g_Pilot->keys[i].bind1d
            && (unsigned char)g_Pilot->keys[i].bind1c == button)
            return 0;
    }
    return 1;
}

// 0x4e49a0: may the buttons of the mouse (bits) be given to a key? Not
// when a key that is not one of the axes (0x800) has one of them.
int MouseFree(unsigned int bits)
{
    int i;

    for (i = 0; i < g_Pilot->numKeys; i++) {
        if (bits & g_Pilot->keys[i].bind[3])
            return 1;
        if (!(g_Pilot->keys[i].flags & 0x800) && (bits & g_Pilot->keys[i].bind[2]))
            return 0;
    }
    return 1;
}

#pragma auto_inline(on)

// 0x4e49f0: may the key be given? Not when a command of the game that is
// not an axis has it.
int KeyFree(unsigned char key)
{
    int i;

    for (i = 0; i < g_Pilot->numKeys; i++) {
        if (g_Pilot->keys[i].flags & 0x4000800) {
            if (g_Pilot->keys[i].bind[1] == (short)key)
                return 1;
            if (g_Pilot->keys[i].bind[0] == (short)key)
                return 1;
        }
    }
    for (i = 0; i < 768; i++) {
        if (!(g_KeyCmdDefs[i].flags & 0x4000800)
            && ((short)key == g_KeyCmdDefs[i].key || (short)key == g_KeyCmdDefs[i].key3))
            return 0;
    }
    return 1;
}

// Clears the selection of the columns of the lines of the remap (not the
// second column).
inline void ClearRemapSel(void)
{
    int i;
    REMAPLINE *l = g_RemapLines;

    for (i = 0; i < g_a87038; i++, l++) {
        l->sel[0] = 0;
        l->sel[2] = 0;
        l->sel[3] = 0;
        l->sel[4] = 0;
        l->sel[5] = 0;
        l->sel[6] = 0;
    }
}

// The line of the button b is the line that is remapped.
inline void SelectRemapLine(BUTTONPRIM *b)
{
    g_a78fb8 = 1;
    g_a78fcc = b->unknown2ec;
    g_a78fb0 = g_RemapLines[b->unknown2ec].index;
}

// near: retail tests b before it pushes the registers (an early return),
// and its blocks of the device switch come in another order. `if (b)
// switch` and a result local (r = 0) do not change it.
// 0x4e4a70: the buttons "Input_remap" (DATA 0: the selection of the line,
// 1: the remap for the device), "Input_remapKM" and the others (DATA 3..8:
// the column of the remap): the line of the button waits for the new key,
// button or axis.
int Input_remap(BUTTONPRIM *b, int kind)
{
    if (!b)
        return 0;
    switch (kind) {
    case 0:
        if (g_a78fb8 == 1 && g_a78fb0 == g_RemapLines[b->unknown2ec].index) {
            b->state = 2;
            return 0;
        }
        if (b->state == 2)
            b->state = 0;
        return 0;
    case 1:
        switch (g_a78fb4) {
        case 0:
            ClearRemapSel();
            g_RemapLines[b->unknown2ec].sel[0] = 1;
            SelectRemapLine(b);
            button_SetFocus(1);
            button_Lock(1);
            break;
        case 1:
            ClearRemapSel();
            g_RemapLines[b->unknown2ec].sel[1] = 1;
            SelectRemapLine(b);
            button_SetFocus(1);
            button_Lock(1);
            mouse_AddHandler(remap_Mouse, &g_a8702c);
            break;
        case 2:
            ClearRemapSel();
            g_RemapLines[b->unknown2ec].sel[4] = 1;
            SelectRemapLine(b);
            button_Lock(1);
            button_SetFocus(1);
            break;
        }
        break;
    case 3:
        ClearRemapSel();
        g_RemapLines[b->unknown2ec].sel[0] = 1;
        SelectRemapLine(b);
        button_SetFocus(1);
        button_Lock(1);
        mouse_AddHandler(remap_Mouse, &g_a8702c);
        break;
    case 4:
        ClearRemapSel();
        g_RemapLines[b->unknown2ec].sel[2] = 1;
        SelectRemapLine(b);
        button_SetFocus(1);
        button_Lock(1);
        break;
    case 5:
        ClearRemapSel();
        g_RemapLines[b->unknown2ec].sel[3] = 1;
        SelectRemapLine(b);
        button_SetFocus(1);
        button_Lock(1);
        mouse_AddHandler(remap_Mouse, &g_a8702c);
        break;
    case 6:
        ClearRemapSel();
        g_RemapLines[b->unknown2ec].sel[4] = 1;
        SelectRemapLine(b);
        button_Lock(1);
        button_SetFocus(1);
        break;
    case 7:
        ClearRemapSel();
        g_RemapLines[b->unknown2ec].sel[5] = 1;
        SelectRemapLine(b);
        button_Lock(1);
        button_SetFocus(1);
        break;
    case 8:
        ClearRemapSel();
        g_RemapLines[b->unknown2ec].sel[6] = 1;
        SelectRemapLine(b);
        joy_Update();
        g_JoyAxes[0] = g_JoyState.axis[0];
        g_JoyAxes[1] = g_JoyState.axis[1];
        g_JoyAxes[2] = g_JoyState.axis[2];
        g_JoyAxes[3] = g_JoyState.axis[3];
        g_JoyAxes[4] = g_JoyState.axis[4];
        g_JoyAxes[5] = g_JoyState.axis[5];
        g_JoyAxes[6] = g_JoyState.axis[6];
        g_JoyAxes[7] = g_JoyState.axis[7];
        button_Lock(1);
        button_SetFocus(1);
        break;
    }
    return 0;
}

// 0x4e4f70: the scroll bar "Maplist_scroll": the keys of the player.
int Maplist_scroll(SCROLLPRIM *s, int pos)
{
    if (pos == -1) {
        s->pos = 0;
        Unknown4e39e0(g_a8703c, g_a78ff0);
        return g_Pilot->numKeys;
    }
    if (s) {
        g_a8703c = s->pos;
        Unknown4e3e40(s->pos, s->button);
    }
    return 0;
}

// 0x4e4fd0: the buttons "Map_listUP" and "Map_listDOWN".
void Map_listUP(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, state);
        g_a8703c = b->scroll->pos;
        Unknown4e3e40(b->scroll->pos, b->param1);
    }
}

// 0x4e5020: the scroll bar "MainVol_slider" (0..0xff).
int MainVol_slider(SCROLLPRIM *s, int pos)
{
    if (pos == -1) {
        s->pos = g_Options.windows_volume;
        return 0xff;
    }
    g_Options.windows_volume = pos;
    return 0;
}

// 0x4e5050: the buttons "Main_Volup" and "Main_Voldn".
void Main_Volup(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        g_Options.windows_volume = b->scroll->pos;
    }
}

// 0x4e5090: the scroll bar "FxVol_slider".
int FxVol_slider(SCROLLPRIM *s, int pos)
{
    if (pos == -1) {
        s->pos = g_Options.SFXLevel;
        return 0xff;
    }
    g_Options.SFXLevel = pos;
    return 0;
}

// 0x4e50c0: the buttons "FxVolup" and "FxVoldn".
void FxVolup(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        g_Options.SFXLevel = b->scroll->pos;
    }
}

// 0x4e5100: the scroll bar "MusVol_slider".
int MusVol_slider(SCROLLPRIM *s, int pos)
{
    if (pos == -1) {
        s->pos = g_Options.music_volume;
        return 0xff;
    }
    g_Options.music_volume = pos;
    SetMusicVolume(pos);
    return 0;
}

// 0x4e5140: the buttons "MusVolup" and "MusVoldn".
void MusVolup(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        g_Options.music_volume = b->scroll->pos;
        SetMusicVolume(g_Options.music_volume);
    }
}

// 0x4e5190: the scroll bar "DialVol_slider".
int DialVol_slider(SCROLLPRIM *s, int pos)
{
    if (pos == -1) {
        s->pos = g_Options.DialogueLevel;
        return 0xff;
    }
    g_Options.DialogueLevel = pos;
    return 0;
}

// 0x4e51c0: the buttons "DialVolup" and "DialVoldn".
void DialVolup(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        g_Options.DialogueLevel = b->scroll->pos;
    }
}

// 0x4e5200: the scroll bar "RotorVol_slider" (its text shows 0xff - the
// position).
int RotorVol_slider(SCROLLPRIM *s, int pos)
{
    char buf[12];

    if (pos == -1) {
        s->pos = g_Options.rotor_volume;
        return 0xff;
    }
    if (g_Options.rotor_volume != pos) {
        g_Options.rotor_volume = pos;
        sprintf(buf, "%3i", 0xff - pos);
        txt_SetText(s->button, buf);
    }
    return 0;
}

// 0x4e5270: the buttons "RotorVolup" and "RotorVoldn".
void RotorVolup(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        g_Options.rotor_volume = b->scroll->pos;
    }
}

// The index of the key of the pilot with the name name, or -1.
inline int PilotKey(char *name)
{
    int i;

    for (i = 0; i < g_Pilot->numKeys; i++) {
        if (!_stricmp(g_Pilot->keys[i].name, name))
            return i;
    }
    return -1;
}

// 0x4e52b0: the screen "init_controls": the use of the hat of the joystick
// (1 the collective and the turns, 2 the collective and the weapons, else
// 0) and of the wheel of the mouse (1 the turbo of the collective, 2 the
// weapons) from the bindings of the pilot.
void init_controls(SCREENITEM *s)
{
    int hat = 1;
    int hatw = 1;
    int wheel = 1;
    int wheelw = 1;
    int i;

    i = PilotKey("collective_inc");
    if (i == -1 || g_Pilot->keys[i].bind1c != (char)0x81) {
        hat = 0;
        hatw = 0;
    }
    i = PilotKey("collective_dec");
    if (i == -1 || g_Pilot->keys[i].bind1c != (char)0x82) {
        hat = 0;
        hatw = 0;
    }
    i = PilotKey("turn_left");
    if (i == -1 || g_Pilot->keys[i].bind1c != (char)0x83)
        hat = 0;
    i = PilotKey("turn_right");
    if (i == -1 || g_Pilot->keys[i].bind1c != (char)0x84)
        hat = 0;
    i = PilotKey("cycleweaponP");
    if (i == -1 || g_Pilot->keys[i].bind1c != (char)0x83)
        hatw = 0;
    i = PilotKey("cycleweaponN");
    if (i == -1 || g_Pilot->keys[i].bind1c != (char)0x84)
        hatw = 0;
    if (hat)
        g_a78fa8 = 1;
    else
        g_a78fa8 = hatw ? 2 : 0;
    i = PilotKey("collectiveturbo_inc");
    if (i == -1 || g_Pilot->keys[i].bind[2] != 0x400)
        wheel = 0;
    i = PilotKey("collectiveturbo_dec");
    if (i == -1 || g_Pilot->keys[i].bind[2] != 0x800)
        wheel = 0;
    i = PilotKey("cycleweaponN");
    if (i == -1 || g_Pilot->keys[i].bind[2] != 0x400)
        wheelw = 0;
    i = PilotKey("cycleweaponP");
    if (i == -1 || g_Pilot->keys[i].bind[2] != 0x800)
        wheelw = 0;
    if (wheel)
        g_a78fac = 1;
    else
        g_a78fac = wheelw ? 2 : 0;
    if (!g_Pilot->unknown243c)
        g_Pilot->unknown243c = 2;
}

// 0x4e5710: the buttons "flightctrl_set": the mode of the flight controls
// (PARAM1: 1..4).
void flightctrl_set(BUTTONPRIM *b, int state)
{
    int mode;

    if (state) {
        mode = atoi(b->param1);
        g_Pilot->unknown243c = mode;
        switch (mode) {
        case 3:
            g_Pilot->unknown2434 = 2;
            break;
        case 2:
            g_Pilot->unknown2434 = 1;
            break;
        case 1:
            g_Pilot->unknown2434 = 0;
            break;
        case 4:
            g_Pilot->unknown243c = 4;
            break;
        default:
            g_Pilot->unknown243c = 0;
            break;
        }
        return;
    }
    if (g_Pilot->unknown243c == atoi(b->param1)) {
        b->state = 2;
        return;
    }
    if (g_Pilot->unknown243c != atoi(b->param1) && b->state == 2)
        b->state = 0;
}

// 0x4e5820: the buttons "view_set": the view (PARAM1: 1..3).
void view_set(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2434 == atoi(b->param1) - 1)
            b->state = 2;
        else if (b->state == 2)
            b->state = 0;
        return;
    }
    g_Pilot->unknown2434 = atoi(b->param1) - 1;
    if (g_Pilot->unknown2434 < 0)
        g_Pilot->unknown2434 = 0;
    else if (g_Pilot->unknown2434 > 2)
        g_Pilot->unknown2434 = 2;
    switch (g_Pilot->unknown2434) {
    case 0:
        g_Pilot->unknown243c = 1;
        break;
    case 1:
        g_Pilot->unknown243c = 2;
        break;
    case 2:
        g_Pilot->unknown243c = 3;
        break;
    }
    b->unknown2ec = g_Pilot->unknown2434;
}

// 0x4e5930: the buttons "targeting_set" (PARAM1: 1..2).
void targeting_set(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2438 == atoi(b->param1) - 1)
            b->state = 2;
        else
            b->state = 0;
        return;
    }
    g_Pilot->unknown2438 = atoi(b->param1) - 1;
    if (g_Pilot->unknown2438 < 0)
        g_Pilot->unknown2438 = 0;
    else if (g_Pilot->unknown2438 > 1)
        g_Pilot->unknown2438 = 1;
    b->unknown2ec = g_Pilot->unknown2438;
}

// 0x4e59e0: the button "mouseonoff".
int mouseonoff(BUTTONPRIM *b, int state)
{
    if (state)
        g_Pilot->unknown23f4 ^= state;
    b->unknown2ec = g_Pilot->unknown23f4;
    return 0;
}

// 0x4e5a10: the button "joystickonoff" (grey without a joystick).
int joystickonoff(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Pilot->unknown2400 ^= state;
    } else if (!g_JoyCaps.has[0]) {
        b->state = 3;
        g_Pilot->unknown2400 = 0;
    }
    b->unknown2ec = g_Pilot->unknown2400;
    return 0;
}

// 0x4e5a70: the button "flipmouse".
void flipmouse(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown23fc)
            b->pending |= 4;
        else
            b->state = 0;
    } else {
        g_Pilot->unknown23fc ^= state;
    }
}

// 0x4e5ab0: the button "wdmsound": six channels or two; restarts the
// sound.
void wdmsound(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Options.audio_channels == 6)
            b->pending |= 4;
        else
            b->state = 0;
    } else {
        g_Options.audio_channels = g_Options.audio_channels == 6 ? 2 : 6;
        snd_Unknown56ba30();
        menus_StopSound();
        Sleep(100);
        snd_Shutdown();
        Sleep(100);
        g_DsChannels = g_Options.audio_channels;
        snd_Init();
        menus_Unknown4e92a0();
    }
}

// 0x4e5b30: the button "flipjoystick".
void flipjoystick(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2448 == 1) {
            txt_SetState(b->param2, 3);
            b->state = 3;
        } else {
            txt_SetState(b->param2, 0);
            if (g_Pilot->unknown2404)
                b->pending |= 4;
            if (b->state == 3)
                b->state = 0;
        }
    } else {
        g_Pilot->unknown2404 ^= state;
        b->unknown2ec = g_Pilot->unknown2404;
    }
}

// 0x4e5bd0: the buttons "flight_control": the device of the flight
// (PARAM1: 1 the mouse, 2 the joystick, 3 both; 1 without a joystick).
void flight_control(BUTTONPRIM *b, int state)
{
    int n = atoi(b->param1);

    if (state == 0) {
        if (!g_JoyCaps.has[0]) {
            g_Pilot->unknown2448 = 1;
            if (n & 2) {
                if (b->state != 3) {
                    txt_SetState(b->param2, 3);
                    b->state = 3;
                }
            } else if (n == 1 && b->state != 2) {
                txt_SetState(b->param2, 0);
                b->state = 2;
            }
        } else {
            txt_SetState(b->param2, 0);
            if (g_Pilot->unknown2448 == n)
                b->state = 2;
        }
        return;
    }
    g_Pilot->unknown2448 = n;
    if (g_Pilot->unknown2448 < 1)
        g_Pilot->unknown2448 = 1;
    else if (g_Pilot->unknown2448 > 3)
        g_Pilot->unknown2448 = 3;
    switch (g_Pilot->unknown2448) {
    case 1:
        g_Pilot->unknown23f4 = 1;
        g_Pilot->unknown2400 = 0;
        g_Pilot->unknown2444 = 1;
        g_Pilot->unknown2438 = 0;
        break;
    case 2:
        g_Pilot->unknown23f4 = 0;
        g_Pilot->unknown2400 = 1;
        g_Pilot->unknown2444 = 2;
        g_Pilot->unknown2438 = 1;
        break;
    case 3:
        g_Pilot->unknown23f4 = 1;
        g_Pilot->unknown2400 = 1;
        g_Pilot->unknown2444 = 2;
        g_Pilot->unknown2438 = 0;
        break;
    }
}

// 0x4e5d90: the button "target_device": the device of the targeting
// (PARAM1 is the step; 1..2).
void target_device(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2444 == 1) {
            b->pending |= 4;
        } else if (b->state == 2) {
            b->pending ^= 4;
            b->state = 0;
        }
        return;
    }
    if (g_Pilot->unknown2448 == 1)
        return;
    g_Pilot->unknown2444 += atoi(b->param1);
    if (g_Pilot->unknown2444 > 2)
        g_Pilot->unknown2444 = 1;
    if (g_Pilot->unknown2444 == 2 && !(g_Pilot->unknown2448 & 1))
        g_Pilot->unknown23f4 = 0;
    else
        g_Pilot->unknown23f4 = 1;
}

// 0x4e5e50: the button "throttleonoff" (grey without a throttle axis).
void throttleonoff(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (!g_JoyCaps.has[1]) {
            txt_SetState(b->param2, 3);
            b->state = 3;
            g_Pilot->unknown2408 = 0;
        } else if (g_Pilot->unknown2448 == 1) {
            txt_SetState(b->param2, 3);
            b->state = 3;
        } else {
            if (g_Pilot->unknown2408)
                b->pending |= 4;
            if (b->state == 3) {
                txt_SetState(b->param2, 0);
                b->state = 0;
            }
        }
    } else {
        g_Pilot->unknown2408 ^= state;
        b->unknown2ec = g_Pilot->unknown2408;
    }
}

// 0x4e5f30: the button "reverse_throttle".
void reverse_throttle(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2448 == 1 || !g_Pilot->unknown2408) {
            txt_SetState(b->param2, 3);
            b->state = 3;
        } else {
            if (g_Pilot->unknown2414)
                b->pending |= 4;
            if (b->state == 3) {
                txt_SetState(b->param2, 0);
                b->state = 0;
            }
        }
    } else {
        g_Pilot->unknown2414 ^= state;
        b->unknown2ec = g_Pilot->unknown2414;
    }
}

// 0x4e5fe0: the button "rudderonoff" (grey without a rudder axis).
void rudderonoff(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2448 == 1 || !g_JoyCaps.has[2]) {
            txt_SetState(b->param2, 3);
            b->state = 3;
        } else {
            if (g_Pilot->unknown2418)
                b->pending |= 4;
            if (b->state == 3) {
                txt_SetState(b->param2, 0);
                b->state = 0;
            }
        }
    } else {
        g_Pilot->unknown2418 ^= state;
        b->unknown2ec = g_Pilot->unknown2418;
    }
}

// 0x4e6090: the button "reverse_rudder".
void reverse_rudder(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2448 == 1 || !g_Pilot->unknown2418) {
            txt_SetState(b->param2, 3);
            b->state = 3;
        } else {
            if (g_Pilot->unknown2410)
                b->pending |= 4;
            if (b->state == 3) {
                txt_SetState(b->param2, 0);
                b->state = 0;
            }
        }
    } else {
        g_Pilot->unknown2410 ^= state;
        b->unknown2ec = g_Pilot->unknown2410;
    }
}

// 0x4e6140: the button "joyforcefeedback" (grey without force feedback).
void joyforcefeedback(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (!g_JoyCaps.has[7]) {
            txt_SetState(b->param2, 3);
            b->state = 3;
            g_Pilot->unknown240c = 0;
        } else if (g_Pilot->unknown2448 == 1) {
            txt_SetState(b->param2, 3);
            b->state = 3;
        } else {
            if (g_Pilot->unknown240c)
                b->pending |= 4;
            if (b->state == 3) {
                txt_SetState(b->param2, 0);
                b->state = 0;
            }
        }
    } else {
        g_Pilot->unknown240c ^= state;
        b->unknown2ec = g_Pilot->unknown240c;
    }
}

// The index of the key of the player with the command id; -1 if none.
inline int FindPilotKey(int id)
{
    int i;

    for (i = 0; i < g_Pilot->numKeys; i++) {
        if (g_Pilot->keys[i].id == id)
            return i;
    }
    return -1;
}

// Gives the axis (flag 0x1000) to the key k alone.
inline void SetAxisKey(int k)
{
    int i;

    for (i = 0; i < g_Pilot->numKeys; i++) {
        if (g_Pilot->keys[i].flags & 0x1000) {
            g_Pilot->keys[i].flags &= ~0x1000;
            g_Pilot->keys[i].bind1d = 0;
        }
    }
    g_Pilot->keys[k].flags &= 0xffc00fff;
    g_Pilot->keys[k].flags |= 0x1000;
    Unknown4e37e0();
    Unknown4e39e0(g_a8703c, g_a78ff0);
}

// 0x4e6220: the button "mix_fantail": the rudder axis turns the tail
// rotor (command 0x10b) or not (0x10d).
// near: in the loop of SetAxisKey retail stores bind1d before the flags
// (through a pointer) and counts in ebx; registers.
void mix_fantail(BUTTONPRIM *b, int state)
{
    int k;

    if (state == 0) {
        if (g_Pilot->unknown2448 == 1) {
            txt_SetState(b->param2, 3);
            b->state = 3;
            return;
        }
        if (!g_Pilot->unknown244c && g_a78fa8 != 1 && !g_Pilot->unknown2418)
            mix_fantail(b, 1);
        if (g_Pilot->unknown244c)
            b->pending |= 4;
        if (b->state == 3) {
            txt_SetState(b->param2, 0);
            b->state = 0;
        }
        return;
    }
    g_Pilot->unknown244c ^= atoi(b->param1);
    if (g_Pilot->unknown244c) {
        k = FindPilotKey(0x10b);
        if (k != -1)
            SetAxisKey(k);
    } else {
        k = FindPilotKey(0x10d);
        if (k != -1)
            SetAxisKey(k);
    }
}

// 0x4e6460: the button "hat_switch".
void hat_switch(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2448 == 1) {
            txt_SetState(b->param2, 3);
            b->state = 3;
        } else {
            if (g_Pilot->unknown2450)
                b->pending |= 4;
            if (b->state == 3) {
                txt_SetState(b->param2, 0);
                b->state = 0;
            }
        }
    } else {
        g_Pilot->unknown2450 ^= state;
    }
}

// 0x4e64e0: the button "target_friendlies".
void target_friendlies(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2438 == 1) {
            g_Pilot->unknown2440 = 0;
            txt_SetState(b->param2, 3);
            b->state = 3;
            b->pending &= ~4;
        } else if (b->state == 3) {
            txt_SetState(b->param2, 0);
            b->state = 0;
        }
        if (g_Pilot->unknown2440)
            b->pending |= 4;
    } else {
        g_Pilot->unknown2440 ^= state;
    }
}

// 0x4e6580: the button "altaslagl": the type of the altitude lock.
int altaslagl(BUTTONPRIM *b, int state)
{
    if (state)
        g_Options.AltLockType ^= state;
    b->unknown2ec = g_Options.AltLockType;
    return g_Options.AltLockType;
}

// 0x4e65c0: the button "altlckonoff".
int altlckonoff(BUTTONPRIM *b, int state)
{
    if (state)
        g_Options.AltLock ^= state;
    b->unknown2ec = g_Options.AltLock;
    return g_Options.AltLock;
}

// 0x4e6600: the button "slip_control".
void slip_control(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2454 == 1) {
            b->pending |= 4;
        } else if (b->state == 2) {
            b->pending ^= 4;
            b->state = 0;
        }
    } else {
        g_Pilot->unknown2454 ^= state;
    }
    b->unknown2ec = g_Pilot->unknown2454;
}

// 0x4e66a0: the button "limit_cyclic".
void limit_cyclic(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2458 == 1) {
            b->pending |= 4;
        } else if (b->state == 2) {
            b->pending ^= 4;
            b->state = 0;
        }
    } else {
        g_Pilot->unknown2458 ^= state;
    }
    b->unknown2ec = g_Pilot->unknown2458;
}

// 0x4e6740: the button "rotor_damage".
void rotor_damage(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2460 == 1) {
            b->pending |= 4;
        } else if (b->state == 2) {
            b->pending ^= 4;
            b->state = 0;
        }
    } else {
        g_Pilot->unknown2460 ^= state;
    }
    b->unknown2ec = g_Pilot->unknown2460;
}

// 0x4e67e0: the button "difficulty" (-1..1, PARAM1 is the step).
void difficulty(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Pilot->unknown23cc += atoi(b->param1);
        if (g_Pilot->unknown23cc < -1)
            g_Pilot->unknown23cc = 1;
        else if (g_Pilot->unknown23cc > 1)
            g_Pilot->unknown23cc = -1;
    }
    b->unknown2ec = g_Pilot->unknown23cc;
}

// 0x4e6890: plays a Bink video (from the current directory, else from
// the directory dfbhd of the game), not with the option no_anim.
void PlayMovie(char *name)
{
    OFSTRUCT of;
    char path[0x200];

    if (g_Options.no_anim == 1)
        return;
    if (OpenFile(name, &of, OF_EXIST) != HFILE_ERROR)
        sprintf(path, "%s", name);
    else
        sprintf(path, "%s\\%s\\%s", g_GameDir, "dfbhd", name);
    PlayBink(path);
}

// 0x4e6920: the button "playintro".
int playintro(BUTTONPRIM *b, int state)
{
    if (state)
        g_Pilot->intro ^= state;
    b->unknown2ec = g_Pilot->intro;
    return g_Pilot->intro;
}

// 0x4e6960: the button "playcredits".
int playcredits(BUTTONPRIM *b, int state)
{
    if (state)
        g_Pilot->unknown23f0 ^= state;
    b->unknown2ec = g_Pilot->unknown23f0;
    return g_Pilot->unknown23f0;
}

// 0x4e69a0: the button "play_bink_now": PARAM1 is the video; PARAM2, if
// it is not 0, is the mission (campaign * 100 + mission) that the player
// must have done before (the pilot CS_SUPERFUZZY sees all of them).
int play_bink_now(BUTTONPRIM *b, int state)
{
    int need;

    if (state == 0) {
        if (b->state != 3 && (need = atoi(b->param2)) != 0) {
            if (!_stricmp(g_Pilot->name, *GetText(g_GameText, "Menu", "CS_SUPERFUZZY"))) {
                b->param2[0] = 0;
                return 0;
            }
            if (g_Pilot->progress[need / 100] < need % 100)
                hostgame_use_stat_srvr(b, 0);
        }
        return 0;
    }
    PlayMovie(b->param1);
    return 0;
}

// 0x4e6ae0: the button "playcreditsnow".
int playcreditsnow(BUTTONPRIM *b, int state)
{
    if (state) {
        ScreenGoto("Credits");
        return 1;
    }
    return 0;
}

// 0x4e6b10: sets the new mode of the screen (the lower resolutions if it
// fails) and starts the menus again.
void menus_SetVideo(void)
{
    int ok;

    menus_Free();
    g_a34710 = 0;
#ifdef DFSRC_MODERN
    /* the modern build: any mode can have antialiasing; when a mode
     * fails, the next smaller one of the list */
    ok = SetVideoMode(g_Options.game_res);
    while (!ok && g_Options.game_res > 1) {
        g_Options.game_res--;
        display_SelectMode(g_Options.game_res);
        ok = SetVideoMode(g_Options.game_res);
    }
#else
    if (g_Options.game_res >= 7)
        g_Options.antialias_mode = 1;
    ok = SetVideoMode(g_Options.game_res);
    while (!ok && g_Options.game_res > 4) {
        ok = SetVideoMode(g_Options.game_res);
        if (!ok) {
            switch (g_Options.game_res) {
            case 5:
                g_Options.res800x600 = 0;
                break;
            case 6:
                g_Options.res1024x768 = 0;
                break;
            case 7:
                g_Options.res1280x1024 = 0;
                break;
            case 8:
                g_Options.res1600x1200 = 0;
                break;
            case 9:
                g_Options.res1920x1440 = 0;
                break;
            case 10:
                g_Options.res2048x1536 = 0;
                break;
            }
            if (g_Options.game_res == g_Options.unknown084)
                g_Options.unknown084--;
        }
        if (g_Options.game_res > 4)
            g_Options.game_res--;
    }
#endif
    g_a34708 = 0;
    g_a34714 = 1;
    g_a34718 = g_Menus.top;
    menus_Start();
}

// 0x4e6c20: the button "CB_Resolution": the next resolution that the
// device has (0..10).
// Retail bug: below 0 it goes to 11, which is after the end of
// g_ResAvail (11 entries).
int CB_Resolution(BUTTONPRIM *b, int state)
{
    int old = g_Options.game_res;
    int res = g_Options.game_res;
    int i;

#ifdef DFSRC_MODERN
    /* the modern build: the modes of the adapter (display.cpp); the
     * button shows the size */
    if (state) {
        res = display_NextMode(old, atoi(b->param1));
        g_Options.game_res = res;
        display_SelectMode(res);
    }
    b->unknown2ec = res;
    if (b->string[0])
        display_SetResButton((void *)CB_Resolution, res);
    return res;
#endif
    b->unknown2ec = old;
    if (state) {
        for (i = 0; i < 11; i++) {
            res += atoi(b->param1);
            if (res >= 11)
                res = 0;
            else if (res < 0)
#ifdef DFSRC_MODERN
                res = 10;       // the last of the 11 entries (RETAIL_BUGS.md)
#else
                res = 11;
#endif
            if (res == old)
                break;
            if (g_ResAvail[res]) {
                b->unknown2ec = res;
                g_Options.game_res = res;
                return res;
            }
        }
    }
    return old;
}

// 0x4e6ca0: the button "CB_FSAntiAlias": the next mode of the
// antialiasing that the device has (grey without one, or above
// 1024x768).
void CB_FSAntiAlias(BUTTONPRIM *b, int state)
{
    int old = g_Options.antialias_mode;
    int mode = old;
    int i;

    if (state == 0) {
#ifdef DFSRC_MODERN
        /* the modern build: antialiasing at each resolution */
        if (g_Options.aaModes) {
#else
        if ((g_Options.unknown100 || g_Options.unknown104) && g_Options.aaModes
            && g_Options.game_res < 7) {
#endif
            txt_SetState(b->param2, 0);
            b->unknown2ec = old;
            b->state = 0;
        } else {
            txt_SetState(b->param2, 3);
            b->state = 3;
            b->unknown2ec = 1;
        }
        return;
    }
    state = atoi(b->param1);
    for (i = 0; i < 16; i++) {
        mode += state;
        if (mode == old)
            break;
        if (mode < 1)
            mode = g_Options.unknown13c[6];
        else if (mode > g_Options.unknown13c[6])
            mode = 1;
        if (g_Options.aaModes & (1 << mode)) {
            g_Options.antialias_mode = mode;
            break;
        }
    }
    b->unknown2ec = mode;
}

// 0x4e6da0: the button "CB_BitDepth" (2..3; grey with hw3d_matchz).
void CB_BitDepth(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (b && g_Options.hw3d_matchz)
            b->state = 3;
    } else {
        g_Options.bit_depth += atoi(b->param1);
        if (g_Options.bit_depth < 2)
            g_Options.bit_depth = 3;
        else if (g_Options.bit_depth > 3)
            g_Options.bit_depth = 2;
    }
    b->unknown2ec = g_Options.bit_depth;
}

// 0x4e6e40: the scroll bar "Gamma_slider" (0.5..2.0 in steps of 0.1;
// hidden if the device has no gamma ramp).
int Gamma_slider(SCROLLPRIM *s, int pos)
{
    float g;

    if (pos == -1) {
        if (g_Options.canGamma) {
            s->pos = (int)((float)((g_GameGamma - 0.5) * 10.0) + 0.5f);
            return 16;
        }
        s->hidden = 1;
        return 0;
    }
    g = (float)((unsigned int)pos * 0.1 + 0.5);
    if (g_GameGamma != g) {
        g_GameGamma = g;
        Ghw_SetGammaRamp(g);
    }
    return 0;
}

// 0x4e6ee0: the button "CB_Gamma".
void CB_Gamma(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        g_GameGamma = (float)(b->scroll->pos * 0.1 + 0.5);
    } else if (!g_Options.canGamma) {
        b->state = 3;
    }
}

// 0x4e6f50: the button "CB_TerrainDetail".
void CB_TerrainDetail(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Options.terrain_detail += atoi(b->param1);
        if (g_Options.terrain_detail < 0)
            g_Options.terrain_detail = g_Options.unknown13c[0];
        else if (g_Options.terrain_detail > g_Options.unknown13c[0])
            g_Options.terrain_detail = 0;
    }
    b->unknown2ec = g_Options.terrain_detail;
}

// 0x4e6fc0: the button "CB_ObjectDetail".
void CB_ObjectDetail(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Options.object_detail += atoi(b->param1);
        if (g_Options.object_detail < 0)
            g_Options.object_detail = g_Options.unknown13c[1];
        else if (g_Options.object_detail > g_Options.unknown13c[1])
            g_Options.object_detail = 0;
    }
    b->unknown2ec = g_Options.object_detail;
}

// 0x4e7030: the button "CB_TextureQuality" (from the limit to 2).
void CB_TextureQuality(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Options.texture_res += atoi(b->param1);
        if (g_Options.texture_res < g_Options.unknown13c[2])
            g_Options.texture_res = 2;
        else if (g_Options.texture_res > 2)
            g_Options.texture_res = g_Options.unknown13c[2];
    }
    b->unknown2ec = g_Options.texture_res;
}

// 0x4e70b0: the button "CB_WaterQuality" (1..the limit).
void CB_WaterQuality(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Options.water_quality += atoi(b->param1);
        if (g_Options.water_quality < 1)
            g_Options.water_quality = g_Options.unknown13c[3];
        else if (g_Options.water_quality > g_Options.unknown13c[3])
            g_Options.water_quality = 1;
    }
    b->unknown2ec = g_Options.water_quality;
}

// 0x4e7130: the button "CB_ShadowQuality".
void CB_ShadowQuality(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Options.shadow_quality += atoi(b->param1);
        if (g_Options.shadow_quality < 0)
            g_Options.shadow_quality = g_Options.unknown13c[4];
        else if (g_Options.shadow_quality > g_Options.unknown13c[4])
            g_Options.shadow_quality = 0;
    }
    b->unknown2ec = g_Options.shadow_quality;
}

// 0x4e71a0: the button "CB_ParticleDensity".
void CB_ParticleDensity(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Options.particle_density += atoi(b->param1);
        if (g_Options.particle_density < 0)
            g_Options.particle_density = g_Options.unknown13c[5];
        else if (g_Options.particle_density > g_Options.unknown13c[5])
            g_Options.particle_density = 0;
    }
    b->unknown2ec = g_Options.particle_density;
}
