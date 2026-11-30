// menuctrl.cpp -- the models of the menus: a list of loaded models
// (0xa116dc, 0x504 bytes each: "INITIAL=", "LOOP=", "LIGHT=" of their
// descriptions, a count of users), their release, and the mouse handler
// that starts their animations again.
// Reconstructed for dfsrc from dfbhd.exe (0x4d5ea0..0x4d6700 in the map;
// the list 0xa116dc is used from 0x4d57f0, thus the object can start
// there). The name of the file is ours.
// Todo: 0x4d5ea0 (the parser of a description), 0x4d57f0, 0x4d5ce0.

#include <string.h>
#include "menu.h"

// An animation of a menu model (0x24 bytes, MENUMODEL+0x3c4).
struct MENUANIM {
    int start;                                  // +0x00
    char unknown04[0x0c - 0x04];
    int frame;                                  // +0x0c
    char unknown10[0x24 - 0x10];
};

// A model of the menus (0x504 bytes).
struct MENUMODEL {
    char unknown000[0x104];
    char name[0x20];                            // +0x104
    int users;                                  // +0x124
    char unknown128[0x170 - 0x128];
    int restart;                                // +0x170
    char unknown174[0x3c4 - 0x174];
    MENUANIM anims[7];                          // +0x3c4
    char unknown4c0[0x4dc - 0x4c0];
    int numanims;                               // +0x4dc
    char unknown4e0[0x500 - 0x4e0];
    MENUMODEL *next;                            // +0x500
};

extern "C" {
void FreeModels(void);                                       // 0x518730
void ReleaseModels(void);                                    // 0x518980
void ClearModelFrames(void);                                 // 0x518a90
void FreeMenuModel(char *name);
void MenuModelMouse(UINT event, int buttons);
void Unknown4d66d0(void);
void Unknown4d66f0(void);
}

MENUMODEL *g_MenuModels;                                     // 0xa116dc
int g_a116e0;                                                // 0xa116e0
unsigned int g_MenuModelMouse;                               // 0xa116d8

// 0x4d65b0: a user of the model name is gone; the last one frees it (and
// with the last model, all the models of the renderer).
void FreeMenuModel(char *name)
{
    MENUMODEL *m;
    MENUMODEL *prev;
    MENUMODEL *cur;

    for (m = g_MenuModels; m; m = m->next) {
        if (_stricmp(m->name, name))
            continue;
        if (--m->users > 0)
            return;
        prev = 0;
        cur = g_MenuModels;
        while (m != cur) {
            prev = cur;
            cur = cur->next;
            if (!cur)
                return;
        }
        if (!prev)
            g_MenuModels = m->next;
        else
            prev->next = m->next;
        if (!g_MenuModels) {
            g_a116e0 = 0;
            FreeModels();
            ReleaseModels();
            ClearModelFrames();
        }
        fmem_Free(m);
        return;
    }
}

// 0x4d6670: the mouse handler of the menu models: a click (2) starts
// their animations again.
void MenuModelMouse(UINT event, int buttons)
{
    MENUMODEL *m;
    int i;

    switch (event) {
    case 2:
        for (m = g_MenuModels; m; m = m->next) {
            m->restart = 1;
            for (i = 0; i < m->numanims; i++)
                m->anims[i].frame = m->anims[i].start;
        }
        break;
    }
}

// 0x4d66d0
void Unknown4d66d0(void)
{
    g_MenuModelMouse = 0;
    mouse_AddHandler(MenuModelMouse, &g_MenuModelMouse);
}

// 0x4d66f0
void Unknown4d66f0(void)
{
    mouse_AddHandler(0, &g_MenuModelMouse);
}
