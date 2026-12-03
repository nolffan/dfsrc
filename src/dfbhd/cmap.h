// cmap.h -- the command map: its buttons, its scroll bars, its pages and
// its state. The buttons and the scroll bars themselves are made and drawn
// by neticon.cpp (P1), which has the same structures.
// Owner: P2.

#ifndef CMAP_H
#define CMAP_H

struct BUTTON;
struct SCROLLBAR;
struct VIEWPORT;
#include "gamefont.h"

typedef void (*BUTTONFN)(int count);
typedef void (*SCROLLFN)(void);

// A button of the command map (0x54 bytes, 0x7e76c8).
struct BUTTON {
    int used;                                   // +0x00
    char text[0x20];                            // +0x04
    void *image;                                // +0x24
    int state;                                  // +0x28, the frame of the image
    int hover;                                  // +0x2c, 1: the mouse is on it
    unsigned int flags;                         // +0x30
    int x1;                                     // +0x34
    int y1;                                     // +0x38
    int x2;                                     // +0x3c
    int y2;                                     // +0x40
    BUTTONFN click;                             // +0x44
    SCROLLFN leave;                             // +0x48
    int bar;                                    // +0x4c, the index of its scroll bar (or of its line)
    int group;                                  // +0x50, the page of the map that made it
};

// A scroll bar of the command map (0x4c bytes, 0x7d3ae0).
struct SCROLLBAR {
    int x1;                                     // +0x00
    int y1;                                     // +0x04
    int x2;                                     // +0x08
    int y2;                                     // +0x0c
    int tx1;                                    // +0x10, the track between the arrows
    int ty1;                                    // +0x14
    int tx2;                                    // +0x18
    int ty2;                                    // +0x1c
    int min;                                    // +0x20
    int max;                                    // +0x24
    int page;                                   // +0x28
    int pos;                                    // +0x2c
    int unknown30;
    BUTTON *buttons[5];                         // +0x34: up, page up, thumb, page down, down
    SCROLLFN changed;                           // +0x48
};

// A page of the command map (0x44 bytes, the table at 0x624ab0).
struct CMAPPAGE {
    char name[0x30];
    void (*init)(void);                         // +0x30
    void (*draw)(VIEWPORT *v);                  // +0x34
    void (*close)(void);                        // +0x38
    void (*input)(void);                        // +0x3c
    int unknown40;
};

// A line of a list of the command map (0x34 bytes): the text and its box.
struct CMAPLINE {
    char text[0x20];                            // +0x00
    int x1;                                     // +0x20
    int y1;                                     // +0x24
    int x2;                                     // +0x28
    int y2;                                     // +0x2c
    OBJECT *obj;                                // +0x30
};

// A player in the list of the command map (0x34 bytes, 0x7d0710).
struct CMAPPLAYER {
    OBJECT *obj;
    char unknown04[0x34 - 0x04];
};

#define CMAP_BUTTONS 256

extern BUTTON *g_CurButton;                                  // 0x7c72d8
extern int g_NumButtons;                                     // 0x7e3fa0
extern BUTTON g_Buttons[CMAP_BUTTONS];                       // 0x7e76c8
extern int g_NumScrollBars;                                     // 0x7e74c0
extern SCROLLBAR g_ScrollBars[];                                // 0x7d3ae0
extern int g_CmapPage;                                       // 0x7cfd04, -1: none
extern CMAPPAGE g_CmapPages[];                               // 0x624ab0
extern BUTTON *g_HoverButton;                                // 0x7cfd60
extern BUTTON *g_LastButton;                                 // 0x7cfd64
extern int g_CmapDone;                                       // 0x7cfed8

// neticon.cpp (P1)
extern "C" {
int DrawWrapped(VIEWPORT *v, char *text, GAMEFONT *font, int x1, int y1, int x2, int y2, int color, int skip, int nowrap); // 0x428be0
BUTTON *AddButton(VIEWPORT *v, char *text, int x, int y, BUTTONFN click); // 0x428ea0
void SizeButton(BUTTON *b, int w, int h);                    // 0x428fd0
void DrawButtons(VIEWPORT *v);                               // 0x429000
SCROLLBAR *AddScrollBar(VIEWPORT *v, char *text, int x, int y, int y2, SCROLLFN changed); // 0x429470
void PlaceThumb(SCROLLBAR *s);                               // 0x4296e0
void DrawScrollBars(VIEWPORT *v);                            // 0x4297a0
void ViewPoint(VIEWPORT *v, int *x, int *y);                 // 0x52ced0
}

extern "C" char g_NoText[];                                  // 0x71e014

// A scroll bar of a page of the map (x, y: its top; y2: its bottom).
inline SCROLLBAR *NewBar(VIEWPORT *v, int x, int y, int y2, SCROLLFN fn, int max, int page)
{
    int x2 = 0;
    SCROLLBAR *s;

    ViewPoint(v, &x, &y);
    ViewPoint(v, &x2, &y2);
    s = AddScrollBar(v, g_NoText, x, y, y2, fn);
    s->min = 0;
    s->max = max;
    s->page = page;
    PlaceThumb(s);
    return s;
}

// A button with a text at x, y (w, h: its size, 0: from the text).
inline BUTTON *TextButton(VIEWPORT *v, char *text, int x, int y, BUTTONFN fn, int width)
{
    BUTTON *b;
    int w, h;

    ViewPoint(v, &x, &y);
    b = AddButton(v, text, x, y, fn);
    h = 0;
    w = width;
    ViewPoint(v, &w, &h);
    if (w)
        b->x2 = b->x1 + w;
    if (h)
        b->y2 = b->y1 + h;
    b->flags |= 0x20;
    return b;
}

// Removes the buttons of a page of the map.
inline void RemoveButtons(int group)
{
    int i;

    for (i = 0; i < CMAP_BUTTONS; i++) {
        if (g_Buttons[i].used && g_Buttons[i].group == group) {
            g_Buttons[i].used = 0;
            g_NumButtons--;
        }
    }
}

// Frees a button of a scroll bar.
inline void FreeButton(BUTTON *b)
{
    if (b >= g_Buttons && b < g_Buttons + CMAP_BUTTONS) {
        b->used = 0;
        g_NumButtons--;
    }
}

#endif
