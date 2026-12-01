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

// A control register that a menu model moves (0x24 bytes): from start
// to end by step, each delay milliseconds.
struct MENUCTRL {
    int reg;                                    // +0x00, of g_CtrlRegs
    int kind;                                   // +0x04, 1: it moves
    float start;                                // +0x08
    float end;                                  // +0x0c
    float step;                                 // +0x10
    float value;                                // +0x14
    unsigned int delay;                         // +0x18
    unsigned int last;                          // +0x1c, GetTickCount of the last step
    int loop;                                   // +0x20, at the end it starts again
};

// A light of a model (0x30 bytes).
struct MODELLIGHT {
    char flicker[0x1c];                         // +0x00, the name of a flicker ("": none)
    float radius;                               // +0x1c
    char unknown20[0x30 - 0x20];
};

// The lights of a model (CModel+0xb8).
struct MODELLIGHTS {
    char unknown00[0x24];
    int count;                                  // +0x24
    MODELLIGHT *lights;                         // +0x28
};

// A loaded model (render.h's CModel: its lights at +0xb8).
struct MENUGPM {
    char unknown00[0xb8];
    MODELLIGHTS *lights;                        // +0xb8
};

// A model of the menus (0x504 bytes).
struct MENUMODEL {
    char file[0x104];                           // +0x000, of the .gpm model
    char name[0x20];                            // +0x104
    int users;                                  // +0x124
    MENUGPM *model;                             // +0x128
    int lights[16];                             // +0x12c
    int numlights;                              // +0x16c
    int restart;                                // +0x170, the anims move
    MENUCTRL ctrls[8];                          // +0x174, "LOOP="
    int numctrls;                               // +0x294
    MENUCTRL ctrls2[8];                         // +0x298
    int numctrls2;                              // +0x3b8
    MENUCTRL anims[8];                          // +0x3bc, "INITIAL="
    int numanims;                               // +0x4dc
    char unknown4e0[0x500 - 0x4e0];
    MENUMODEL *next;                            // +0x500
};

extern "C" {
void FreeModels(void);                                       // 0x518730
void ReleaseModels(void);                                    // 0x518980
void ClearModelFrames(void);                                 // 0x518a90
void MenuModelFrame(int a, int b, MENUMODEL *m);
MENUMODEL *LoadMenuModel(char *name, char *file);
MENUGPM *LoadGpmModel(char *name, int *size);                // 0x5187a0 (gpm.cpp; render.h: CModel *)
int AddLight(int *pos, int radius, GColor color, int mode, int time); // 0x50ca40 (render.h: VECTOR *, int)
void SetLightFlicker(int id, char *flicker);                 // 0x50cc80 (render.h: int)
void FreeMenuModel(char *name);
void MenuModelMouse(UINT event, int buttons);
void Unknown4d66d0(void);
void Unknown4d66f0(void);
}

MENUMODEL *g_MenuModels;                                     // 0xa116dc
int g_a116e0;                                                // 0xa116e0
unsigned int g_MenuModelMouse;                               // 0xa116d8
extern int g_CtrlRegs[256];                                  // 0xb5baf4 (lod.cpp)

// 0x4d5670: moves the control registers of the model m: its anims until
// they are at their ends, then its ctrls (its ctrls2 when b is set and a
// is not).
void MenuModelFrame(int a, int b, MENUMODEL *m)
{
    unsigned int now;
    int moving;
    MENUCTRL *c;
    int n;
    int i;

    now = GetTickCount();
    moving = 0;
    if (m->restart) {
        for (i = 0; i < m->numanims; i++) {
            c = &m->anims[i];
            switch (c->kind) {
            case 1:
                if (c->step > 0.0f ? c->value > c->end : c->value < c->end)
                    break;
                moving = 1;
                if (c->delay + c->last <= now) {
                    c->last = now;
                    g_CtrlRegs[c->reg] = (int)c->value << 16;
                    c->value += c->step;
                }
                break;
            }
        }
        m->restart = moving;
    }
    if (b && !a)
        n = m->numctrls2;
    else
        n = m->numctrls;
    for (i = 0; i < n; i++) {
        if (b && !a)
            c = &m->ctrls2[i];
        else
            c = &m->ctrls[i];
        if (c->delay + c->last > now)
            continue;
        c->last = now;
        switch (c->kind) {
        case 1:
            if (c->step > 0.0f) {
                if (c->value > c->end) {
                    if (!c->loop)
                        break;
                    c->value = c->start;
                }
            } else {
                if (c->value < c->end) {
                    if (!c->loop)
                        break;
                    c->value = c->start;
                }
            }
            g_CtrlRegs[c->reg] = (int)c->value << 16;
            c->value += c->step;
            break;
        }
    }
}

// 0x4d5ce0: the menu model name of the .gpm file file (and the lights of
// the model); a model of a file that is loaded gets one user more.
MENUMODEL *LoadMenuModel(char *name, char *file)
{
    MENUMODEL *m;
    MODELLIGHT *l;
    int pos[3];
    int size;
    int i;

    for (m = g_MenuModels; m; m = m->next)
        if (!_stricmp(m->file, file)) {
            m->users++;
            return m;
        }
    m = (MENUMODEL *)fmem_Alloc(sizeof(MENUMODEL), 4, 0);
    if (!m)
        return 0;
    memset(m, 0, sizeof(MENUMODEL));
    strcpy(m->name, name);
    strcpy(m->file, file);
    m->model = LoadGpmModel(file, &size);
    if (!m->model) {
        fmem_Free(m);
        return 0;
    }
    g_a116e0 = 0;
    if (m->model->lights) {
        int n = m->model->lights->count;

        if (n >= 16)
            n = 16;
        for (i = 0; i < n; i++) {
            l = &m->model->lights->lights[i];
            memset(pos, 0, sizeof(pos));
            m->lights[m->numlights] = AddLight(pos, (int)(l->radius * 65536.0f), GColor(-1), 1, -1);
            if (l->flicker[0])
                SetLightFlicker(m->lights[m->numlights], l->flicker);
            m->numlights++;
        }
    }
    m->users = 1;
    m->next = g_MenuModels;
    g_MenuModels = m;
    return m;
}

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
                m->anims[i].value = m->anims[i].start;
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
