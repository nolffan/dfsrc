// cmap.h -- the command map: its buttons and its state. The buttons
// and the scroll bars themselves are drawn by neticon.cpp (P1).
// Owner: P2.

#ifndef CMAP_H
#define CMAP_H

// A button of the command map (0x54 bytes, 0x7e76c8; neticon.cpp has the
// whole structure).
struct BUTTON {
    int used;                                   // +0x00
    char text[0x20];                            // +0x04
    void *image;                                // +0x24
    int state;                                  // +0x28, the frame of the image
    char unknown2c[0x4c - 0x2c];
    int bar;                                    // +0x4c, the index of its scroll bar (or of its line)
    int group;                                  // +0x50, the page of the map that made it
};

#define CMAP_BUTTONS 256

extern BUTTON *g_CurButton;                                  // 0x7c72d8
extern int g_NumButtons;                                     // 0x7e3fa0
extern BUTTON g_Buttons[CMAP_BUTTONS];                       // 0x7e76c8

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

#endif
