// menuctrl.cpp -- the models of the menus: a list of loaded models
// (0xa116dc, 0x504 bytes each: "INITIAL=", "LOOP=", "LIGHT=" of their
// descriptions, a count of users), their release, and the mouse handler
// that starts their animations again.
// Reconstructed for dfsrc from dfbhd.exe (0x4d5ea0..0x4d6700 in the map;
// the list 0xa116dc is used from 0x4d57f0, thus the object can start
// there). The name of the file is ours.
// Todo: 0x4d5ea0 (the parser of a description).

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <d3dx8math.h>
#include "menu.h"
#include "display.h"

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

// The model of the renderer that the menus draw (world.h's GMODEL).
struct MENUGMODEL {
    char unknown00[0x10];
    int numparts;                               // +0x10
    char unknown14[0x20 - 0x14];
    short unknown20;                            // +0x20, the animation
    short frames;                               // +0x22
    char unknown24[0x3a - 0x24];
    short rate;                                 // +0x3a
    char unknown3c[0x50 - 0x3c];
    int flags;                                  // +0x50
};

// The box of a mesh (+0x20: x1, x2, y1, y2).
struct MENUMESH {
    char unknown00[0x20];
    int x1, x2;                                 // +0x20
    int y1, y2;                                 // +0x28
};

// A loaded model (render.h's CModel, render1.h's HULLMODEL: its lights
// at +0xb8).
struct MENUGPM {
    char unknown00[0x60];
    int radius;                                 // +0x60
    char unknown64[0x84 - 0x64];
    MENUMESH *mesh;                             // +0x84
    char unknown88[0x90 - 0x88];
    MENUGMODEL *lods[4];                        // +0x90
    char unknowna0[0xb8 - 0xa0];
    MODELLIGHTS *lights;                        // +0xb8
};

// A matrix of floats (Direct3D).
typedef D3DXMATRIX MENUMATRIX;
struct MENUFMATRIX {
    float m[16];
};

// The lights of the world (render.cpp's WORLDLIGHT, 0x60 bytes).
struct MENULIGHT {
    int type;
    float r0, g0, b0, a0;                       // +0x04
    char unknown14[0x38 - 0x14];
    float r1, g1, b1, a1;                       // +0x38
    float r2, g2, b2, a2;                       // +0x48
    float unknown58;                            // +0x58
    int unknown5c;
};

// A place of the camera of a menu model (MENUMODEL+0x4e0).
struct MENUCAMERA {
    int on;                                     // +0x00
    float eye[3];                               // +0x04
    float target[3];                            // +0x10
    float fov;                                  // +0x1c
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
    MENUCAMERA camera;                          // +0x4e0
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
void render_3di(int cursor, int b, int c, char *name, RECT *r);
void init_3di(char *name, char *file, int n, char **lines);
int FindCtrlReg(char *name);                                 // 0x4f3770 (lod.cpp)
void CreateEnvCubes(void);                                   // 0x4f94d0 (gsys.cpp)
void Unknown4f92c0(void);                                    // 0x4f92c0 (gsys.cpp)
void InitModelVB(void);                                      // 0x518a40 (gpm.cpp)
void RestoreModels(void);                                    // 0x518950 (gpm.cpp)
void Unknown4fcb70(MENULIGHT *l);                            // 0x4fcb70 (texcache.cpp)
void SetViewport3D(DWORD x, DWORD y, DWORD w, DWORD h);      // 0x4fb450
void FIdentity(void *m);                               // 0x55d650 (fixmath.cpp)
void SetWorldMatrix(MENUFMATRIX *m);                          // 0x4fc0e0 (texcache.cpp)
MENUMATRIX *FMatrixInvert(MENUMATRIX *m);                    // 0x55d920 (fixmath.cpp)
void SetViewMatrix(MENUMATRIX *m, float fov);                // 0x4fbcc0 (texcache.cpp)
void SetAllLights(void);                                     // 0x50d1a0 (lights.cpp)
void DisableAllLights(void);                                 // 0x50d3f0 (lights.cpp)
void EnableLight(int id);                                    // 0x50dda0 (lights.cpp)
void ResetBlendMode(void);                                   // 0x4f9d20
void SaveGClip(void);                                        // 0x4f9d40
void FlushObjects(void);                                     // 0x4f9e40
void DrawModels(MENUGMODEL *model, MENUFMATRIX *m);           // 0x4ffb20
void DrawModels2(MENUGMODEL *model, MENUFMATRIX *m);          // 0x4ffba0
#define g_Unknownf655a8 ((unsigned int)g_Timer.ticks)        // 0xf655a8, g_Timer.ticks (nlib.h)
}
extern int g_ScreenW;                                        // 0x95b8ac
extern int g_ScreenH;                                        // 0x95b8b0
extern int g_AnimRegs[16];                                   // 0xbe8b70 (mdtcache.cpp)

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

// 0x4d57f0: the draw of the menu model name in the rectangle r, or, with
// cursor, at the place of the mouse r (on all the screen): the camera of
// the model (MENUMODEL+0x4e0), else a camera in front of its box; the
// lights of the model; the frame of its control registers.
// near (1261 / 1250 bytes): with the cursor, retail divides by the int
// aspect with fidivl 0x14(%ebp), stores x and y to slots (-0x20, -0x1c),
// keeps the tangent on the x87 stack until y is stored (fstp %st(0)) and
// stores the second sum to the slot of y before the store of world.m[12];
// ours has fildl and fdivrp, keeps y on the stack and uses the tangent up.
// The vectors of the lights are in other stack slots. Tried: locals for
// the two sums (no change). The two constants of the tangent are now
// retail's (a local for the angle in radians stops the fold).
void render_3di(int cursor, int b, int c, char *name, RECT *r)
{
    double rad;
    MENUMODEL *m;
    MENUGPM *model;
    int i;
    float s;
    float fov;
    double t;
    int aspect;
    float w, h;
    float x, y;
    D3DXVECTOR3 v;
    D3DXVECTOR3 up;
    D3DXVECTOR3 dir;
    MENUFMATRIX parts[50];
    MENUFMATRIX world;
    MENULIGHT l;
    MENUMATRIX view;

    if (!g_a116e0) {
        CreateEnvCubes();
        Unknown4f92c0();
        InitModelVB();
        RestoreModels();
        memset(&l, 0, sizeof(l));
        l.type = 0;
        l.r0 = 0;
        l.g0 = 0;
        l.b0 = 0;
        l.r1 = 128.0f / 255.0f;
        l.g1 = 128.0f / 255.0f;
        l.b1 = 128.0f / 255.0f;
        l.r2 = 0;
        l.g2 = 0;
        l.b2 = 0;
        l.unknown58 = 1.0f;
        Unknown4fcb70(&l);
        g_a116e0 = 1;
    }
    for (m = g_MenuModels; m; m = m->next)
        if (!_stricmp(m->name, name))
            goto found;
    return;
found:
    model = m->model;
    if (!cursor)
#ifdef DFSRC_MODERN
        /* the menus in the centre of a wide screen (display.cpp) */
        SetViewport3D(r->left + g_MnuOffsetX, r->top, r->right - r->left, r->bottom - r->top);
#else
        SetViewport3D(r->left, r->top, r->right - r->left, r->bottom - r->top);
#endif
    else
        SetViewport3D(0, 0, g_ScreenW, g_ScreenH);
    GColor red(0xff0000);
    Ghw_SetClearZ(0.999f);
    Ghw_SetClearColor(red);
    Ghw_Clear(0, 2);
    FIdentity(&world);
    SetWorldMatrix(&world);
    FIdentity(&view);
    if (m->camera.on) {
        fov = m->camera.fov;
        v.x = m->camera.target[0] - m->camera.eye[0];
        v.y = m->camera.target[1] - m->camera.eye[1];
        v.z = m->camera.target[2] - m->camera.eye[2];
        s = 1.0f / D3DXVec3Length(&v);
        dir = s * v;
        D3DXVECTOR3 yaxis(0.0f, 1.0f, 0.0f);
        D3DXVec3Cross(&v, &yaxis, &dir);
        D3DXVec3Cross(&up, &dir, &v);
        view._11 = v.x;
        view._12 = v.y;
        view._13 = v.z;
        view._21 = up.x;
        view._22 = up.y;
        view._23 = up.z;
        view._31 = dir.x;
        view._32 = dir.y;
        view._33 = dir.z;
        view._41 = m->camera.eye[0];
        view._42 = m->camera.eye[1];
        view._43 = m->camera.eye[2];
    } else {
        view._11 = -1.0f;
        view._13 = 0;
        view._31 = 0;
        view._33 = -1.0f;
        fov = 90.0f;
        view._41 = (model->mesh->x2 + model->mesh->x1) * (0.5f / 65536.0f);
        view._42 = -(model->mesh->y2 + model->mesh->y1) * (0.5f / 65536.0f);
        view._43 = (float)(model->radius * (1.0 / 65536.0) / tan(0.7853981633974483));
    }
    view = *FMatrixInvert(&view);
    if (cursor) {
        r->right = r->left + 10;
        r->bottom = r->top + 10;
        SetViewMatrix(&view, fov);
        rad = fov * 0.017453292519943295;
        t = tan(rad * 0.5);
        aspect = g_ScreenW / g_ScreenH;
        w = (float)g_ScreenW;
        x = (float)((r->left / (w * 0.5f) - 1.0f) * t / aspect);
        h = (float)g_ScreenH;
        y = (float)((1.0f - r->top / (h * 0.5f)) * t);
        world.m[12] = y * view._21 + x * view._11 + view._41;
        world.m[13] = (y * view._22 + x * view._12 + view._42) / (w / h);
    } else
        SetViewMatrix(&view, fov);
    for (i = 0; i < model->lods[0]->numparts; i++)
        parts[i] = world;
    SetAllLights();
    DisableAllLights();
    for (i = 0; i < m->numlights; i++)
        EnableLight(m->lights[i]);
    if (model->lods[0]->rate && &model->lods[0]->unknown20) {
        g_AnimRegs[1] = g_Unknownf655a8 / (unsigned int)model->lods[0]->rate;
        g_AnimRegs[1] %= model->lods[0]->frames;
    }
    MenuModelFrame(cursor, b, m);
    ResetBlendMode();
    if (model->lods[0]->flags & 1)
        DrawModels2(model->lods[0], parts);
    else
        DrawModels(model->lods[0], parts);
    FlushObjects();
    SaveGClip();
    DisableAllLights();
    if (!cursor)
        SetViewport3D(0, 0, g_ScreenW, g_ScreenH);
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
#ifdef DFSRC_MODERN
            if (m->numlights >= 16)     // the 16 lights of a menu model
                break;
#endif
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

// 0x4d5ea0: the menu model name of the file file with the n lines of its
// description: "LIGHT=" (RED=, GREEN=, BLUE=, X=, Y=, Z=, ATTENUATION=),
// "CTRLREG=", "MOUSE_IN_CTRLREG=", "LBUTTON_CTRLREG=" (SLOT=, TYPE=,
// START=, END=, DELTA=, RATE=, LOOP=, INITIAL=) and "CAMERA=" (X=, Y=,
// Z=, TX=, TY=, TZ=, FOV=), the fields separated by ';'. A retail bug: the
// camera adds one to the count of the MOUSE_IN_CTRLREG registers.
// The three copies are memcpy (not strcpy); pos is set to zero with
// memset after the defaults of the colour and the radius.
void init_3di(char *name, char *file, int n, char **lines)
{
    unsigned long color;
    char *buf;
    float radius;
    MENUMODEL *m;
    int i;
    int len;
    char *tok;
    MENUCTRL *c;
    int pos[3];

    m = LoadMenuModel(name, file);
    if (!m)
        return;
    for (i = 0; i < n; i++) {
        if (!_strnicmp(lines[i], "LIGHT=", 6)) {
            buf = (char *)fmem_Alloc(strlen(lines[i] + 6) + 1, 1, 0);
            if (buf) {
                memcpy(buf, lines[i] + 6, strlen(lines[i] + 6) + 1);
                color = 0;
                ((unsigned char *)&color)[3] = 0xff;
                radius = 1024.0f;
                memset(pos, 0, sizeof(pos));
                for (tok = strtok(buf, ";"); tok; tok = strtok(0, ";")) {
                    if (!_strnicmp(tok, "RED=", 4))
                        ((unsigned char *)&color)[2] = (unsigned char)atol(tok + 4);
                    else if (!_strnicmp(tok, "GREEN=", 6))
                        ((unsigned char *)&color)[1] = (unsigned char)atol(tok + 6);
                    else if (!_strnicmp(tok, "BLUE=", 5))
                        ((unsigned char *)&color)[0] = (unsigned char)atol(tok + 5);
                    else if (!_strnicmp(tok, "X=", 2))
                        pos[0] = atoi(tok + 2) << 16;
                    else if (!_strnicmp(tok, "Y=", 2))
                        pos[1] = atoi(tok + 2) << 16;
                    else if (!_strnicmp(tok, "Z=", 2))
                        pos[2] = atoi(tok + 2) << 16;
                    else if (!_strnicmp(tok, "ATTENUATION=", 12))
                        radius = (float)atof(tok + 12);
                }
                fmem_Free(buf);
            }
#ifdef DFSRC_MODERN
            if (m->numlights < 16)      // the 16 lights of a menu model
                m->lights[m->numlights++] = AddLight(pos, (int)(radius * 65536.0f), GColor(color), 1, -1);
#else
            m->lights[m->numlights] = AddLight(pos, (int)(radius * 65536.0f), GColor(color), 1, -1);
            m->numlights++;
#endif
        } else if (_strnicmp(lines[i], "CTRLREG=", 8) && _strnicmp(lines[i], "MOUSE_IN_CTRLREG=", 17)
                   && _strnicmp(lines[i], "LBUTTON_CTRLREG=", 16)) {
            if (!_strnicmp(lines[i], "CAMERA=", 7)) {
                buf = (char *)fmem_Alloc(strlen(lines[i] + 7) + 1, 1, 0);
                if (buf) {
                    memcpy(buf, lines[i] + 7, strlen(lines[i] + 7) + 1);
                    m->camera.fov = 90.0f;
                    for (tok = strtok(buf, ";"); tok; tok = strtok(0, ";")) {
                        if (!_strnicmp(tok, "X=", 2))
                            m->camera.eye[0] = (float)atof(tok + 2);
                        else if (!_strnicmp(tok, "Y=", 2))
                            m->camera.eye[1] = (float)atof(tok + 2);
                        else if (!_strnicmp(tok, "Z=", 2))
                            m->camera.eye[2] = (float)atof(tok + 2);
                        else if (!_strnicmp(tok, "TX=", 3))
                            m->camera.target[0] = (float)atof(tok + 3);
                        else if (!_strnicmp(tok, "TY=", 3))
                            m->camera.target[1] = (float)atof(tok + 3);
                        else if (!_strnicmp(tok, "TZ=", 3))
                            m->camera.target[2] = (float)atof(tok + 3);
                        else if (!_strnicmp(tok, "FOV=", 4))
                            m->camera.fov = (float)atof(tok + 4);
                    }
#ifndef DFSRC_MODERN
                    m->numctrls2++;     // not a register (RETAIL_BUGS.md)
#endif
                    fmem_Free(buf);
                }
                m->camera.on = 1;
            }
        } else {
            if (!_strnicmp(lines[i], "CTRLREG=", 8)) {
                c = &m->ctrls[m->numctrls];
                len = 8;
            } else if (!_strnicmp(lines[i], "MOUSE_IN_CTRLREG=", 17)) {
                c = &m->ctrls2[m->numctrls2];
                len = 17;
            } else {
                c = &m->anims[m->numanims];
                len = 16;
            }
#ifdef DFSRC_MODERN
            // each list has 8 entries
            if ((len == 8 && m->numctrls >= 8) || (len == 17 && m->numctrls2 >= 8)
                || (len == 16 && m->numanims >= 8))
                continue;
#endif
            buf = (char *)fmem_Alloc(strlen(lines[i] + len) + 1, 1, 0);
            if (buf) {
                memcpy(buf, lines[i] + len, strlen(lines[i] + len) + 1);
                for (tok = strtok(buf, ";"); tok; tok = strtok(0, ";")) {
                    if (!_strnicmp(tok, "SLOT=", 5))
                        c->reg = FindCtrlReg(tok + 5);
                    else if (!_strnicmp(tok, "TYPE=", 5))
                        c->kind = 1;
                    else if (!_strnicmp(tok, "START=", 6))
                        c->start = (float)atof(tok + 6);
                    else if (!_strnicmp(tok, "END=", 4))
                        c->end = (float)atof(tok + 4);
                    else if (!_strnicmp(tok, "DELTA=", 6))
                        c->step = (float)atof(tok + 6);
                    else if (!_strnicmp(tok, "RATE=", 5))
                        c->delay = atol(tok + 5);
                    else if (!_strnicmp(tok, "LOOP=", 5))
                        c->loop = atol(tok + 5);
                    else if (!_strnicmp(tok, "INITIAL=", 8))
                        c->value = (float)atof(tok + 8);
                }
                if (!_strnicmp(lines[i], "CTRLREG=", 8))
                    m->numctrls++;
                else if (!_strnicmp(lines[i], "MOUSE_IN_CTRLREG=", 17))
                    m->numctrls2++;
                else
                    m->numanims++;
                fmem_Free(buf);
            }
        }
    }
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
