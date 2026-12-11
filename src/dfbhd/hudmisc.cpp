// hudmisc.cpp -- the HUD, the second part: the lines and triangles that
// the HUD draws, the switches of the HUD items, the malfunctions
// (Hud_Malfunction), the client texts (strcli*), the MFD picture
// (MFD1.PCX) and the take-over messages. Reconstructed for dfsrc from
// dfbhd.exe (0x506730..0x50b970). The name of the file is ours.

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "object.h"
#include "render1.h"
#include "hud.h"
#include "weapon.h"
#include "game.h"
#include "render.h"
#include "session.h"
#include <d3dx8math.h>
#include "player.h"
#include "playertail.h"

#ifndef OBJ_FIELD
#define OBJ_FIELD(o, type, off) (*(type *)((char *)(o) + (off)))
#endif

// The initialisers 0x506730 and 0x506740 are only `ret`: two globals of
// classes with empty constructors (not known yet).
struct HUDMISCUNKNOWN {
    int unknown00;
    HUDMISCUNKNOWN() {}
};
HUDMISCUNKNOWN g_HudMiscUnknown1;                            // (0x506730)
HUDMISCUNKNOWN g_HudMiscUnknown2;                            // (0x506740)

extern int g_HudItemOn[23];                                  // 0xbf6ddc (hud.cpp)
extern GMaterial *g_MfdMat;                                  // 0xbf57bc (hud.cpp)
extern "C" struct FILESTATE g_File;                          // 0xf65680 (file.c)
#define g_FileSource (*(int *)((char *)&g_File + 0x14))      // 0xf65694, g_File.diskFirst
extern unsigned char g_HudItemMask[23];                      // 0xbf6e38 (hud.cpp)

HUDVERT g_HudTris[0x200];                                    // 0xbeb058 (flushed above 0x1e7)
HUDVERT g_HudLines[0x200];                                   // 0xbf07b0 (flushed above 0x1ef)
unsigned g_NumHudLines;                                      // 0xbf6efc
unsigned g_NumHudTris;                                       // 0xbf6f00
int g_HudValue[23];                                          // 0xbf6e50

// 0x506750
void FlushHudPrims(void)
{
    if (!g_NumHudLines && !g_NumHudTris)
        return;
    Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x500000);
    if (g_NumHudTris)
        Ghw_DrawPrimitive(D3DPT_TRIANGLELIST, (GVERTEX *)g_HudTris, g_NumHudTris);
    if (g_NumHudLines)
        Ghw_DrawPrimitive(D3DPT_LINELIST, (GVERTEX *)g_HudLines, g_NumHudLines);
    g_NumHudLines = 0;
    g_NumHudTris = 0;
}

extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (main.cpp)
#define g_SmallFont (g_GameFonts[1])                         // 0x95b9bc
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_GameType;                                       // 0x9f21a4

// The outline of a model on the map (MODEL +0xd0: a count of parts of
// 0x3c bytes and the parts at +0xd4).
struct MAPFACE {
    unsigned char v[3];                         // +0x00
    unsigned char mat;                          // +0x03
    unsigned short edges[3];                    // +0x04, two vertices; 0x8000 a direction
    short unknown0a;
};
struct MAPMAT {
    float unknown00;
    float alpha;                                // +0x04, the face is drawn above 0.5
    char unknown08[0x10 - 0x08];
};
struct MAPPART {
    char kind;                                  // +0x00, 0 and 1 are drawn
    char unknown01[0x18 - 0x01];
    float (*verts)[3];                          // +0x18
    char unknown1c[0x20 - 0x1c];
    MAPMAT *mats;                               // +0x20
    int numfaces;                               // +0x24
    MAPFACE *faces;                             // +0x28
    char unknown2c[0x3c - 0x2c];
};
#define MAPPARTS(m) (*(int *)((char *)(m) + 0xd0))
#define MAPPARTP(m) (*(MAPPART **)((char *)(m) + 0xd4))
extern "C" float MapDistance(int size);                         // 0x540f10 (polytrnmp.cpp, P11)
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_7c72cc (*(int *)((char *)&g_Clock + 0x14))         // 0x7c72cc, 0x10: dim the player, 0x20: dim the others

// 0x5067d0 (near: registers and the edge search): the outline of an
// object on the map at the angle: its faces as
// triangles in the colour of its side, and the edges that only one face
// has as lines.
void DrawObjOutline(OBJECT *obj, int a, int b, int c, int d, unsigned angle, unsigned char alpha)
{
    unsigned short edges[128];
    D3DXVECTOR3 p;
    MODEL *model;
    MAPPART *part;
    MAPFACE *face;
    unsigned short *end;
    float s, sn, cs, x, z, f;
    DWORD color;
    HUDVERT *t;
    int i, j, k, m, n;
    unsigned short e;

    MapPoint(&p, &obj->place.pos);
    s = MapDistance(0x10000);
    f = (float)(angle >> 16) * 9.58738019107841e-05f;
    sn = (float)sin(f);
    cs = (float)cos(f);
    if (!alpha)
        alpha = 0xff;
    if (obj->side == 1)
        color = (alpha << 24) + 0x4050a0;
    else if (obj->side == 2)
        color = (alpha << 24) + 0xa05040;
    else if (!(obj->def->flags & 0x20000))
        color = (alpha << 24) + 0xa0a0a0;
    else
        color = (alpha << 24) + 0x60a060;
    if ((obj->def->flags & 0x20000) && !obj->side && OBJ_FIELD(obj, char, 0x266) && (g_7c72cc & 0x20)) {
        if (OBJ_FIELD(obj, char, 0x266) == 1)
            color = 0xff304080;
        else if (OBJ_FIELD(obj, char, 0x266) == 2)
            color = 0xff802020;
    }
    model = obj->model;
    for (i = 0; i < MAPPARTS(model); i++) {
        part = &MAPPARTP(model)[i];
        if (part->kind == 1 || part->kind == 0) {
            n = 0;
            end = edges;
            for (j = 0; j < part->numfaces; j++) {
                face = &part->faces[j];
                if (part->mats[face->mat].alpha > 0.5f) {
                    for (k = 0; k < 3; k++) {
                        e = face->edges[k];
                        for (m = 0; m < n; m++) {
                            if (!((e ^ edges[m]) & 0x7fff))
                                break;
                        }
                        if (m < n) {
                            end--;
                            n--;
                            edges[m] = *end;
                        } else {
                            *end++ = e;
                            n++;
                        }
                        x = s * part->verts[face->v[k]][0];
                        z = s * part->verts[face->v[k]][2];
                        t = &g_HudTris[g_NumHudTris];
                        t->x = z * sn + x * cs + p.x;
                        t->y = x * sn + p.y - z * cs;
                        t->z = 0.2f;
                        t->diffuse = color;
                        g_NumHudTris++;
                        t->specular = 0;
                        t->rhw = 0.5f;
                    }
                }
            }
            for (m = 0; m < n; m++) {
                e = edges[m];
                x = s * part->verts[e & 0xff][0];
                z = s * part->verts[e & 0xff][2];
                t = &g_HudLines[g_NumHudLines];
                t->x = z * sn + x * cs + p.x;
                t->y = x * sn + p.y - z * cs;
                t->z = 0.2f;
                t->diffuse = 0x80000000;
                t->specular = 0;
                t->rhw = 0.5f;
                x = s * part->verts[(e >> 8) & 0x7f][0];
                z = s * part->verts[(e >> 8) & 0x7f][2];
                t = &g_HudLines[g_NumHudLines + 1];
                g_NumHudLines += 2;
                t->x = z * sn + x * cs + p.x;
                t->y = x * sn + p.y - z * cs;
                t->z = 0.2f;
                t->diffuse = 0x80000000;
                t->specular = 0;
                t->rhw = 0.5f;
            }
        }
        if (g_NumHudLines + 0x10 > 0x1ff || g_NumHudTris + 0x18 > 0x1ff)
            FlushHudPrims();
    }
}

extern "C++" int IsFarp(OBJECT *obj);                          // 0x448e00 (farp.cpp)
extern "C" void PlaceMatrix(MATRIX *m, PLACE *place);         // 0x55eee0 (fixmath.cpp)
extern "C" void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out); // 0x560160 (fixmath.cpp)
extern GImage *g_HudImage1;                                  // 0xbeb050 (hud.cpp)
int g_MarkDim[6];                                            // 0xbf6e78, 0x10: no mark of the kind (3, 0, blue, red, -, 5)

// 0x506f00 (written from the draft): the mark of an object on the map
// (x1, y1 .. x2, y2) at the angle, of the size of its model (at least min
// pixels, at most 32), in the colour and of the kind (a frame of the HUD
// picture). Models with an outline draw it (DrawObjOutline).
void DrawObjMark(OBJECT *obj, int x1, int y1, int x2, int y2, int angle, int alpha, int color, int kind)
{
    MATRIX m;
    VECTOR v;
    D3DXVECTOR3 p;
    float pts[8];
    float min, w, h, r, fx1, fy1, fx2, fy2, a, sn, cs, hc, ws, hs, wc;
    MESH *mesh;
    int dim;

    min = 6.0f;
    if (!obj->def)
        return;
    PlaceMatrix(&m, &obj->place);
    TransformPoint(&m, &OBJ_FIELD(obj, VECTOR, 0x268), &v);
    v.z = OBJ_FIELD(obj, int, 4);
    MapPoint(&p, &v);
    if (p.z <= 100.0f)
        p.z = 100.0f;
    fx1 = (float)x1;
    if (p.x + p.z < fx1)
        return;
    fy1 = (float)y1;
    if (p.y + p.z < fy1)
        return;
    fx2 = (float)x2;
    if (fx2 < p.x - p.z)
        return;
    fy2 = (float)y2;
    if (fy2 < p.y - p.z)
        return;
    if (!obj->model)
        w = h = MapDistance(0xa0000);
    else {
        mesh = obj->model->mesh;
        w = MapDistance((mesh->maxx - mesh->minx) >> 1);
        mesh = obj->model->mesh;
        h = MapDistance((mesh->maxy - mesh->miny) >> 1);
    }
    if (obj->def->flags & 0x80000) {
        w = h = MapDistance(0x40000);
        angle = 0;
    } else if (obj->def->category == 5) {
        if (obj->model && MAPPARTP(obj->model)) {
            r = h + w;
            if (r + p.x < fx1 || r + p.y < fy1 || fx2 < p.x - r || fy2 < p.y - r)
                return;
            DrawObjOutline(obj, x1, y1, x2, y2, angle, alpha);
            return;
        }
    } else if (obj->def->category == 3) {
        w = h = MapDistance(0x20000);
        if (obj->flags & 4)
            angle = 0;
    } else {
        if (IsFarp(obj))
            w = h = MapDistance(0xc0000);
        else if (obj->def->flags & 0x20) {
            w = h = MapDistance(0x40000);
            min = 4.0f;
            angle = 0;
        } else if (obj->def->flags & 2) {
            w = h = MapDistance(0x10000);
            min = 3.0f;
        } else if (kind == 6 || kind == 2) {
            w = h = MapDistance(0x40000);
            if (kind == 6)
                min = 12.0f;
            angle = 0;
        }
        if (obj->def->flags & 0x20000) {
            min = 12.0f;
            if (!obj->side && OBJ_FIELD(obj, char, 0x266)) {
                if (g_7c72cc & 0x20) {
                    if (OBJ_FIELD(obj, char, 0x266) == 1)
                        color = 0xff304080;
                    else if (OBJ_FIELD(obj, char, 0x266) == 2)
                        color = 0xff802020;
                }
            } else if (g_7c72cc & 0x20)
                color = (color >> 1) & 0x7f7f7f7f;
        }
    }
    if (kind == 9) {
        w *= 1.2f;
        h *= 1.2f;
    } else if (kind) {
        if (w > h) {
            if (w > 32.0f) {
                h = 32.0f / w * h;
                w = 32.0f;
            }
        } else if (h > 32.0f) {
            w = 32.0f / h * w;
            h = 32.0f;
        }
    }
    if (w < min)
        w = min;
    if (h < min)
        h = min;
    r = h + w;
    if (r + p.x < fx1 || r + p.y < fy1 || p.x - r > fx2 || p.y - r > fy2)
        return;
    dim = 0;
    if (kind == 5 && (g_MarkDim[5] & 0x10))
        dim = 1;
    if ((color == (int)0xff204080 && (g_MarkDim[2] & 0x10)) || (color == (int)0xff802020 && (g_MarkDim[3] & 0x10)))
        dim = 1;
    if ((kind == 3 && (g_MarkDim[0] & 0x10)) || (kind == 0 && (g_MarkDim[1] & 0x10)) || dim)
        return;
    a = (float)((unsigned)angle >> 16) * 9.58738019107841e-05f;
    sn = (float)sin(a);
    cs = (float)cos(a);
    hc = cs * h;
    ws = sn * w;
    hs = h * sn;
    wc = cs * w;
    pts[0] = ws + (p.x - hc);
    pts[1] = p.y - hs - wc;
    pts[2] = ws + hc + p.x;
    pts[3] = hs + p.y - wc;
    pts[4] = hc + p.x - ws;
    pts[5] = wc + hs + p.y;
    pts[6] = p.x - hc - ws;
    pts[7] = wc + (p.y - hs);
    if ((char)alpha)
        color = (alpha << 24) + (color & 0xffffff);
    Ghw_SetZ(0.5f);
    GImage_DrawScaled(g_HudImage1, (int *)pts, color, kind);
}

// 0x506c20: the colour of a flag or a base of the game types 7 and 8 on
// the map (kind 2: the flags 0xffb..0xfff, kind 6: the bases
// 0x1002..0x1007).
// Retail keeps the last block of the flags (0xfff) and the equal block of
// the base 0x1006 apart: the stores of the flags have another type (int)
// than the stores of the bases (DWORD), thus VC6 does not merge them.
int FlagColor(OBJECT *obj, int *kind, DWORD *color)
{
    int type;

    if (!g_Multiplayer || (obj->flags & 2))
        return 0;
    if (g_GameType < 7 || g_GameType > 8)
        return 0;
    type = obj->def->kind;
    if (type == 0x1002 || type == 0x1004 || type == 0x1006 || type == 0x1007) {
        *kind = 6;
        type = obj->def->kind;
        if (type == 0x1002) {
            *color = 0xff304080;
            return 1;
        }
        if (type == 0x1004) {
            *color = 0xff802020;
            return 1;
        }
        if (type == 0x1006) {
            *color = 0xff208020;
            return 1;
        }
        *color = 0xff208020;
        return 1;
    }
    if (type == 0xffb || type == 0xffd || type == 0xfff) {
        *kind = 2;
        type = obj->def->kind;
        if (type == 0xffb) {
            *(int *)color = 0xff304080;
            return 1;
        }
        if (type == 0xffd) {
            *(int *)color = 0xff802020;
            return 1;
        }
        *(int *)color = 0xff208020;
        return 1;
    }
    return 0;
}

// A circle of the HUD (in screen pixels).
struct HUDCIRCLE {
    int x;                                      // +0x00
    int y;                                      // +0x04
    int z;                                      // +0x08
    int r;                                      // +0x0c
    DWORD color;                                // +0x10
    int unknown14;                              // +0x14
};

// 0x506d50: a circle as a line strip of 1..64 segments.
void DrawMapCircle(VIEWPORT *view, HUDCIRCLE *c)
{
    HUDVERT v[65];
    float r, step;
    DWORD color = c->color;
    int n, i;

    if (!color)
        return;
    r = (float)c->r;
    n = (int)(r * 6.28318f);
    if (n == 0)
        n = 1;
    else if (n > 64)
        n = 64;
    step = 6.28318f / n;
    for (i = 0; i <= n; i++) {
        float a = i * step;
        v[i].x = (float)sin(a) * r + c->x;
        v[i].y = (float)cos(a) * r + c->y;
        v[i].z = 0.5f;
        v[i].diffuse = color;
        v[i].specular = 0xff000000;
        v[i].rhw = 1.0f;
    }
    Ghw_SelectMaterial(Ghw_GetMaterial(1), 0);
    Ghw_DrawPrimitive(D3DPT_LINESTRIP, (GVERTEX *)v, n + 1);
}

// 0x506e30: the circle of an object on the map, in the colour of its side.
void DrawObjectCircle(OBJECT *obj, int a, int b, int c, int d, int alpha)
{
    VECTOR p;
    D3DXVECTOR3 s;
    HUDCIRCLE circle;

    p.x = obj->pos.x;
    p.y = obj->pos.y;
    p.z = obj->radius;
    MapPoint(&s, &p);
    circle.x = (int)s.x;
    circle.y = (int)s.y;
    circle.r = (int)s.z;
    switch (obj->side) {
    case 1:
        circle.color = ((alpha & 0xff) << 24) + 0x4060ff;
        break;
    case 2:
        circle.color = ((alpha & 0xff) << 24) + 0xff2020;
        break;
    default:
        circle.color = ((alpha & 0xff) << 24) + 0xffff20;
        break;
    }
    circle.unknown14 = 0;
    Ghw_SelectMaterial(Ghw_GetMaterial(1), 0x100000);
    DrawMapCircle(&g_Viewport, &circle);
}

// A rectangle of the screen in floats.
struct HUDRECT {
    float x1, y1, x2, y2;
};
// A point of the screen in floats, with a copy constructor that is not
// inlined (0x5092b0).
struct HUDPOINT {
    float x, y, z;
    HUDPOINT() {}
    HUDPOINT(const HUDPOINT &p);
};
extern "C" void DrawHudRectBox(HUDRECT r, HUDPOINT c, float size); // 0x507650

// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_7c72cc (*(int *)((char *)&g_Clock + 0x14))         // 0x7c72cc, 0x10: dim the player, 0x20: dim the others

// 0x507480: the mark of an object on the map, in the colour of its kind
// and of its side. near: VC6 makes the colour of side 2 or the rest
// without a jump (setne); retail keeps the jumps. Tried (the setne
// stays): if/else chains, goto to the call, a switch (other code), an
// inline function with the last colour as a parameter, dead locals and
// a dead HudTrace in the branches. `kind = 0;` in each branch removes the
// setne of category 5, but gives two stores of kind from a zero register.
void DrawMapObject(OBJECT *obj, int a, int b, int c, int d, int e, int f)
{
    int kind;
    DWORD color;
    OBJDEF *def = obj->def;

    if (!def)
        return;
    if (def->category == 5) {
        kind = 0;
        color = obj->side == 1 ? 0xff304080 : obj->side == 2 ? 0xff802020 : 0xff707070;
    } else if (def->category == 3) {
        kind = 3;
        color = obj->side == 1 ? 0xff304080 : obj->side == 2 ? 0xff802020 : 0xff208020;
        if ((obj->flags & 4) && obj == g_PlayerState.player && (g_7c72cc & 0x10))
            color = ((int)color >> 1) & 0x7f7f7f7f;
    } else if (def->category == 2) {
        if (!IsFarp(obj))
            return;
        kind = 5;
        color = 0xff808000;
    } else {
        if (def->flags & 0x20) {
            if (obj->carrier && obj->carrier->def->category == 1)
                return;
            if (obj->flags & 4)
                return;
            kind = 4;
            color = 0xff907000;
        } else if (!FlagColor(obj, &kind, &color)) {
            kind = 0;
            if (obj->side == 1)
                color = 0xff304080;
            else if (obj->side == 2)
                color = 0xff802020;
            else
                color = obj->side ? 0xff70d070 : 0xff208020;
        }
        if (obj->def->flags & 0x20000) {
            if (!obj->side && OBJ_FIELD(obj, char, 0x266)) {
                if (!(g_7c72cc & 0x20))
                    ;
                else if (OBJ_FIELD(obj, char, 0x266) == 1)
                    color = 0xff304080;
                else if (OBJ_FIELD(obj, char, 0x266) == 2)
                    color = 0xff802020;
            } else if (g_7c72cc & 0x20)
                color = ((int)color >> 1) & 0x7f7f7f7f;
        }
    }
    DrawObjMark(obj, a, b, c, d, e, f, color, kind);
}

#ifndef DFSRC_MODERN  /* hudblock.h */
int g_NumHudBlips;                                           // 0xbf00a0
#endif
#ifndef DFSRC_MODERN  /* hudblock.h */
OBJECT *g_HudBlips[64];                                      // 0xbf00b0
#endif
extern int g_NumHudTargets;                                  // 0xbea81c
extern char g_HitSectors[2][12];                             // 0xbf6920
extern "C" void SinCos(int angle, int *sin, int *cos);       // 0x55e750 (fixmath.cpp)

// A vertex of the ring of the HUD: a static local, its destructor at exit
// is empty (0x5079b0).
struct HUDRING {
    HUDVERT v[10];
    ~HUDRING() {}
};

// 0x507650: the ring of twelve sectors around the centre c: each sector
// in the colour of what is in it (0: nothing, 1: a blip, 2: a target or a
// hit that flashes). A retail bug: the colours of the third band are not
// set. near: the code is retail's; the frame is 0x20 bytes larger in
// retail and the stack slots are in another order.
void DrawHudRectBox(HUDRECT r, HUDPOINT c, float size)
{
    static HUDRING ring;
    int k;
    int ro;
    int *mark;
    int w;
    int m;
    int s;
    DWORD c1;
    int co;
    DWORD c2;
    int m6;
    int h;
    int ri;
    int angle;
    int b;
    int marks[12];
    DWORD colors[3][6];
    float rad[4];
    OBJECT *pl;
    int i, j;
    float fs, fc;

    w = 2;
    h = 0;
    ViewPoint(&g_Viewport, &w, &h);
    pl = g_PlayerState.player;
    memset(marks, 0, sizeof(marks));
    for (i = 0; i < g_NumHudBlips; i++) {
        if (g_HudBlips[i])
            marks[((unsigned)((int)(atan2((double)(g_HudBlips[i]->pos.x - pl->pos.x), (double)(pl->pos.y - g_HudBlips[i]->pos.y)) * 683565275.5764316) - pl->yaw - 0xaaaa800) >> 16) * 12 >> 16] = 1;
    }
    if (g_NumHudTargets) {
        for (i = 0; i < g_NumHudTargets; i++) {
            if (g_HudTargets[i].obj)
                marks[((unsigned)((int)(atan2((double)(g_HudTargets[i].obj->pos.x - pl->pos.x), (double)(pl->pos.y - g_HudTargets[i].obj->pos.y)) * 683565275.5764316) - pl->yaw - 0xaaaa800) >> 16) * 12 >> 16] = 2;
        }
    }
    if (!(g_GameFlags & 1)) {
        for (i = 0; i < 12; i++) {
            if (g_HitSectors[0][i] && (g_Frame & 8))
                marks[i] = 2;
        }
    }
    size -= w;
    Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x700000);
    rad[0] = size - 1.0f;
    rad[1] = size;
    rad[2] = w + size;
    rad[3] = rad[2] + 1.0f;
    colors[0][0] = 0xf0f0f;
    colors[0][1] = 0x807f7f7f;
    colors[0][2] = 0x807f7f7f;
    colors[0][3] = 0xf0f0f;
    colors[1][0] = 0xf0f0f;
    colors[1][1] = 0xffd0d000;
    colors[1][2] = 0xffd0d000;
    colors[1][3] = 0xf0f0f;
    colors[2][0] = 0x800f0f;
    colors[2][1] = 0xffff4040;
    colors[2][2] = 0xffff4040;
    colors[2][3] = 0x800f0f;
    mark = marks;
    angle = 0xaaaa800;
    for (k = 12; k; k--, mark++, angle += 0x15555000) {
        m = *mark;
        m6 = m * 6;
        for (b = 0; b < 3; b++) {
            j = angle;
            c1 = colors[0][m6 + b];
            c2 = colors[0][m6 + b + 1];
            for (i = 0; i < 10; i += 2, j += 0x5555400) {
                SinCos(j, &s, &co);
                fs = co * (1.0f / 0x400000);
                fc = s * (1.0f / 0x400000);
                ri = (int)(b == 0 ? rad[0] - m * 2 : rad[b]);
                ro = (int)(b == 2 ? m * 2 + rad[3] : rad[b + 1]);
                ring.v[i].x = ri * fs + c.x;
                ring.v[i].y = c.y - ri * fc;
                ring.v[i].z = 0.1f;
                ring.v[i].rhw = 1.0f;
                ring.v[i + 1].x = ro * fs + c.x;
                ring.v[i + 1].y = c.y - ro * fc;
                ring.v[i + 1].z = 0.1f;
                ring.v[i + 1].rhw = 1.0f;
                ring.v[i].diffuse = c1;
                ring.v[i + 1].diffuse = c2;
            }
            Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)ring.v, 10);
        }
    }
}

extern void *g_ClientStats2;                                 // 0x7c7280 (client.cpp)
#define g_PlayerRefs (*(HUDPLAYERREF **)&g_ClientStats2)
extern int g_ClientStats2Count;                              // 0x7c7284 (client.cpp)
extern int g_Unknown9fb3f8;                                  // 0x9fb3f8 (gameloop.cpp)
extern DWORD g_MarkColors[];                                 // 0x64b588 (hud.cpp)
extern "C" int HasCharAttr(char id, int bit);               // 0x418ec0 (chardefs.cpp)
struct PLAYER;
extern PLAYER *g_Pilot;                                      // 0xa34828 (menus.cpp)
#define g_PilotAutoCry (*(int *)((char *)g_Pilot + 0x3548))
void DrawFrameBox(float x0, float y0, float x1, float y1, int flag, unsigned char alpha); // 0x50b780
#define g_Time7c72d0 (*(unsigned int *)((char *)&g_Clock + 0x18)) // 0x7c72d0

// 0x5079c0 (near: registers of special and f): the players of a network
// game on the map: the team mates with
// a score as marks of kind 8 (14 when they flash), the special players as
// frames, the others as marks of kind 3. The players of the other side
// only when g_Unknown9fb3f8 is set.
void DrawMapPlayers(int a, int b, int c, int d, int e, int unused, int f)
{
    HUDPLAYERREF *ref;
    int i;
    OBJECT *obj;
    int special, x, y;
    DWORD color, c2;
    D3DXVECTOR3 p;

    if (!g_ClientStats2Count)
        return;
    if (!g_PlayerRefs)
        return;
    ref = g_PlayerRefs;
    for (i = 0; i < g_ClientStats2Count; i++, ref++) {
        if (!ref->player || !ref->player->used)
            continue;
        obj = ref->player->obj;
        if (!obj)
            continue;
        special = HasCharAttr(*((unsigned char *)obj + 0x244), 8);
        if (obj->side != g_PlayerState.player->side) {
            special = 0;
            if (!g_Unknown9fb3f8)
                continue;
        }
        color = g_MarkColors[obj->side == 1 ? 10 : obj->side == 2 ? 9 : 12];
        if (obj->flags & 4) {
            if (ref->player->score) {
                c2 = color;
                if (ref->obj == g_PlayerState.player && g_PilotAutoCry && !ref->player->flash)
                    DrawObjMark(obj, a, b, c, d, e, f, color, 8);
                else {
                if (ref->player->flash) {
                    DWORD c3 = color;
                    int t = (g_Time7c72d0 - 8) & 0x3f;
                    if (t > 32)
                        t = 63 - t;
                    ((unsigned char *)&c3)[2] = ((unsigned char *)&color)[2] + (((255 - ((unsigned char *)&color)[2]) * t) >> 5);
                    ((unsigned char *)&c3)[1] += ((255 - ((unsigned char *)&c3)[1]) * t) >> 5;
                    ((unsigned char *)&c3)[0] += ((255 - ((unsigned char *)&c3)[0]) * t) >> 5;
                    c2 = c3;
                }
                DrawObjMark(obj, a, b, c, d, e, f, c2, 14);
                }
            } else
                DrawObjMark(obj, a, b, c, d, e, f, color, 8);
        } else if (special) {
            float fx, fy;
            MapPoint(&p, &obj->place.pos);
            x = (int)p.x;
            y = (int)p.y;
            fx = (float)x;
            fy = (float)y;
            DrawFrameBox(fx + 0.5f - 4.0f, fy + 0.5f - 4.0f, fx + 4.5f, fy + 4.5f, 1, f);
        } else
            DrawObjMark(obj, a, b, c, d, e - obj->place.angle.x, f, color, 3);
    }
}

// A mark of the map (ocean.cpp's MARK, 0x2c bytes).
struct HUDMARK {
    int id;                                     // +0x00, the object; -1: free
    char unknown04[0x2c - 0x04];
};
struct MARK;
extern MARK g_Marks[];                                       // 0xd068f8 (ocean.cpp), 0x200
extern OBJECT *g_Objects;                                    // 0x715900
extern "C" {
int GetState1(void);                                         // 0x4257b0 (clientovr.cpp)
void PolytrnDrawMap(int *center, float *rect, float scale, int angle, int flat, DWORD color); // 0x540f30 (polytrnmp.cpp)
}

// The colour of a side on the map (1: blue, 2: red, else grey).
#define SIDECOLOR(side) ((side) == 1 ? 0xff4040ff : (side) == 2 ? 0xffff4040 : 0xffa0a0a0)
// A component of a colour towards 255 by t (0..32).
#define BRIGHTEN(c, i, t) (((unsigned char *)&(c))[i] += (0xff - ((unsigned char *)&(c))[i]) * (t) >> 5)

// The line of the map screen (two vertices): a static local, its
// destructor at exit is empty (0x508ad0).
struct HUDLINE {
    HUDVERT v[2];
    ~HUDLINE() {}
};

extern int g_Unknown9f36c0;                                  // 0x9f36c0 (gameloop.cpp): 1 small map, 2 full screen
extern int g_CompassNorth;                                   // 0xbf6ef4 (hud.cpp)
extern OBJECT *g_GridObj;                                    // 0xbf6ef8
#ifndef DFSRC_MODERN  /* hudblock.h */
extern OBJECT *g_MapObj;                                     // 0xbf01b0
#endif
extern OBJECT *g_PathObjects;                                // 0x71590c
extern int g_NumPathObjects;                                 // 0x70ddd8
extern char g_bf0058[];                                      // 0xbf0058 (hud.cpp), the HUD block
#define HUDB(off, type) (*(type *)(g_bf0058 + (off)))
extern int g_HudOn;                                          // 0xbf6b50 (hud.cpp)
extern DWORD g_HeightColor;                                  // 0xbf6ed8 (hud.cpp)
extern "C" void MapPointRotated(D3DXVECTOR3 *out, VECTOR *p, float c, float s); // 0x540de0 (polytrnmp.cpp)
#define g_CmapScale (((int *)&g_PlayerState.cmapzoom)[1])   // 0x96c400

// 0x507d00: the map screen (g_Unknown9f36c0: 1 a small map at the top
// left, else the full screen): the terrain, the marks of the map, the
// players, the marked objects with their letters, the circles of the path
// objects of the kind 0x1776, the mark of the target and the line to it,
// the grid of 50 m with its letters and numbers (when north is up or
// down), and the grid reference of the map object. near: the x87 order of
// the rectangle of the target (retail loads the memory operand first) and
// the order of some loads.
void DrawMapScreen(void)
{
    int a0, a1, a2, a3;
    int s;
    float rect[4];
    int w, h;
    float cx, cy;
    int r;
    VECTOR pos;
    int angle;
    char letter;
    HUDMARK *m;
    int i, j, k, n, gs;
    OBJECT *obj;
    DWORD color;
    int tm, st;
    int fw, fh;
    D3DXVECTOR3 p;
    OBJECT *o;
    int frame;
    int sn, cs;
    float fc, fs, px, py, hf, ex, ey;
    int d;
    float f, half, gf;
    VECTOR a;
    D3DXVECTOR3 g;
    char buf[0x20];
    char text[0x40];
    float clip[4];
    D3DVIEWPORT8 vp;
    D3DVIEWPORT8 old;

    if (!g_MapObj)
        return;
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    static HUDLINE line;
    a0 = 0x80;
    a1 = 0x40;
    a2 = 0x60;
    a3 = 0x80;
    if (g_Unknown9f36c0 == 1) {
        s = 0x168;
        ViewPoint(&g_Viewport, &s, &s);
        if (s < 0x168)
            s = 0x168;
        rect[0] = 15.0f;
        rect[1] = 15.0f;
        rect[2] = rect[3] = s + 15.0f;
    } else {
        a0 = 0xff;
        rect[0] = 0.0f;
        rect[1] = 0.0f;
        rect[2] = (float)g_Viewport.width;
        a1 = 0x80;
        rect[3] = (float)g_Viewport.height;
        a2 = 0xff;
        a3 = 0xff;
    }
    w = 2;
    h = 10;
    ViewPoint(&g_Viewport, &w, &h);
    cx = (rect[2] + rect[0]) * 0.5f;
    cy = (rect[3] + rect[1]) * 0.5f;
    r = -w - (int)((rect[2] - rect[0]) * -0.5f);
    dev->GetViewport(&old);
    vp.X = (int)rect[0];
    vp.Y = (int)rect[1];
    vp.Width = (int)(rect[2] - rect[0]);
    vp.Height = (int)(rect[3] - rect[1]);
    vp.MinZ = 0.0f;
    *(DWORD *)&vp.MaxZ = 0x3f7ffe00;
    dev->SetViewport(&vp);
    Ghw_SetClipRect((RECT *)rect);
    pos = g_MapObj->pos;
    angle = g_CompassNorth + 0x40000000;
    PolytrnDrawMap((int *)&pos, rect, g_CmapScale * (1.0f / 65536), angle, 0, (a0 << 24) + 0x606060);
    DrawMarks((int)rect[0], (int)rect[1], (int)rect[2], (int)rect[3], angle, a2);
    DrawMapPlayers((int)rect[0], (int)rect[1], (int)rect[2], (int)rect[3], angle, 1, a2);
    FlushHudPrims();
    fw = 8;
    fh = 16;
    ViewPoint(&g_Viewport, &fw, &fh);
    letter = 'A';
    m = (HUDMARK *)g_Marks;
    for (i = 0x200; i; i--, m++) {
        if (m->id == -1)
            continue;
        obj = &g_Objects[m->id];
        if (!obj || !obj->def || !(OBJ_FIELD(obj->def, unsigned, 0x34) & 0x40000))
            continue;
        color = obj->side == 1 ? 0xff6060ff : obj->side == 2 ? 0xffff6060 : 0xff60ff60;
        tm = (g_Time7c72d0 - 8) & 0x3f;
        st = GetState1();
        if (tm > 32)
            tm = 63 - tm;
        if (st)
            tm = 0;
        if (obj->side == g_PlayerState.player->side) {
            BRIGHTEN(color, 2, tm);
            BRIGHTEN(color, 1, tm);
            BRIGHTEN(color, 0, tm);
        }
        sprintf(buf, "%c", letter);
        MapPoint(&p, &obj->place.pos);
        p.x -= fw >> 1;
        p.y -= fh >> 1;
        DrawFontText2(&g_SmallFont, (int)p.x, (int)p.y, buf, color, 1);
        letter++;
    }
    for (i = 0; i < g_NumPathObjects; i++) {
        o = &g_PathObjects[i];
        if (o->used && o->def->kind == 0x1776)
            DrawObjectCircle(o, (int)rect[0], (int)rect[1], (int)rect[2], (int)rect[3], a2);
    }
    if (g_HudOn && (!g_HudValue[5] || (g_HudValue[5] & 0x10)) && HUDB(0x171, char)) {
        float pts[8];

        color = g_HeightColor;
        frame = 7;
        SinCos(0xc0000040 - (int)(atan2((double)(HUDB(0x18c, int) - g_PlayerState.player->pos.x), (double)(g_PlayerState.player->pos.y - HUDB(0x190, int))) * -683565275.5764316), &sn, &cs);
        fc = cs * (1.0f / 0x400000);
        fs = sn * (-1.0f / 0x400000);
        px = fc * (r - h) + cx;
        py = fs * (r - h) + cy;
        hf = (float)h;
        MapPoint(&p, (VECTOR *)&HUDB(0x18c, int));
        ex = p.x - cx;
        ey = p.y - cy;
        d = (int)(ex * ex + ey * ey);
        if (d < (r - h) * (r - h)) {
            hf *= 0.75f;
            px = p.x;
            py = p.y;
            frame = 1;
            if (g_Time7c72d0 & 0x20)
                color = (color & 0xff000000) + ((color >> 1) & 0x7f7f7f);
        }
        line.v[0].x = cx;
        line.v[0].y = cy;
        line.v[0].z = 0.5f;
        line.v[0].diffuse = (color | 0xff800000) << 1;
        line.v[1].x = px;
        line.v[1].y = py;
        line.v[1].z = 0.5f;
        line.v[1].diffuse = (color | 0xff800000) << 1;
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x200000);
        Ghw_DrawPrimitive(D3DPT_LINELIST, (GVERTEX *)line.v, 2);
        pts[6] = px - hf * fc + hf * fs;
        pts[7] = py - hf * fs - hf * fc;
        pts[0] = px + (fs + fc) * hf;
        pts[1] = py + hf * fs - hf * fc;
        pts[2] = px + hf * fc - hf * fs;
        pts[3] = py + (fs + fc) * hf;
        pts[4] = px - hf * fc - hf * fs;
        pts[5] = py - hf * fs + hf * fc;
        GImage_DrawScaled(g_HudImage1, (int *)pts, color, frame);
    }
    FlushHudPrims();
    if (g_GridObj) {
        pos.x = g_GridObj->pos.x / 3276800 * 3276800;
        pos.y = g_GridObj->pos.y / 3276800 * 3276800;
    } else {
        pos.x = 0;
        pos.y = 0;
    }
    line.v[0].diffuse = (a1 << 24) + 0xffff7f;
    line.v[1].diffuse = (a1 << 24) + 0xffff7f;
    gs = 0x5a;
    ViewPoint(&g_Viewport, &gs, &gs);
    if (gs < 0x5a)
        gs = 0x5a;
    f = MapDistance(0x320000);
    if (!g_CompassNorth) {
        a.x = (g_PlayerState.player->pos.x / 3276800 - (gs >> 1)) * 3276800;
        a.y = (g_PlayerState.player->pos.y / 3276800 - (gs >> 1)) * 3276800;
        a.x -= 0x190000;
        MapPointRotated(&g, &a, 1.0f, 0.0f);
        k = (a.y - pos.y) / 3276800 - 1;
        n = a.x - pos.x;
        for (j = 0; j < gs; j++) {
            line.v[0].x = g.x;
            line.v[0].y = rect[1];
            line.v[1].x = g.x;
            line.v[1].y = rect[3];
            Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
            Ghw_DrawPrimitive(D3DPT_LINELIST, (GVERTEX *)line.v, 2);
            GridLetters(n, buf);
            DrawFontText2(&g_GameFonts[2], (int)(g.x + f * 0.5f - 2.0f), (int)rect[1], buf, (a3 << 24) + 0xffff7f, 0);
            n += 0x320000;
            g.x += f;
        }
        for (j = 0; j < gs; j++) {
            line.v[0].x = rect[0];
            line.v[0].y = g.y;
            line.v[1].x = rect[2];
            line.v[1].y = g.y;
            Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
            Ghw_DrawPrimitive(D3DPT_LINELIST, (GVERTEX *)line.v, 2);
            sprintf(buf, "%d", k);
            DrawFontText2(&g_GameFonts[2], (int)(rect[0] + 15.0f), (int)(g.y + f * 0.5f - 6.0f), buf, (a3 << 24) + 0xffff7f, 0);
            k++;
            g.y -= f;
        }
    } else if (g_CompassNorth == 0x80000000) {
        a.y = (g_PlayerState.player->pos.y / 3276800 - (gs >> 1)) * 3276800;
        a.x = (g_PlayerState.player->pos.x / 3276800 - (gs >> 1)) * 3276800 - 0x190000;
        MapPointRotated(&g, &a, -1.0f, 0.0f);
        k = (a.y - pos.y) / 3276800;
        n = a.x - pos.x - 0x320000;
        for (j = 0; j < gs; j++) {
            line.v[0].x = g.x;
            line.v[0].y = rect[1];
            line.v[1].x = g.x;
            line.v[1].y = rect[3];
            Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
            Ghw_DrawPrimitive(D3DPT_LINELIST, (GVERTEX *)line.v, 2);
            GridLetters(n, buf);
            DrawFontText2(&g_GameFonts[2], (int)(g.x + f * 0.5f - 2.0f), (int)rect[1], buf, (a3 << 24) + 0xffff7f, 0);
            n += 0x320000;
            g.x -= f;
        }
        for (j = 0; j < gs; j++) {
            line.v[0].x = rect[0];
            line.v[0].y = g.y;
            line.v[1].x = rect[2];
            line.v[1].y = g.y;
            Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
            Ghw_DrawPrimitive(D3DPT_LINELIST, (GVERTEX *)line.v, 2);
            sprintf(buf, "%d", k);
            DrawFontText2(&g_GameFonts[2], (int)(rect[0] + 15.0f), (int)(g.y + f * 0.5f - 6.0f), buf, (a3 << 24) + 0xffff7f, 0);
            k++;
            g.y += f;
        }
    }
    gf = g_MapObj->pos.y * (1.0f / 3276800.0f) - pos.y * (1.0f / 3276800.0f) - 1.0f;
    GridLetters(g_MapObj->pos.x - pos.x - 0x190000, buf);
    sprintf(text, "(%s,%d)", buf, (int)(gf > 0.0f ? gf + 1.0f : gf));
    DrawFontText2(&g_GameFonts[2], (int)(rect[2] - 50.0f), (int)(rect[3] - 25.0f), text, (a3 << 24) + 0xffff7f, 1);
    dev->SetViewport(&old);
    clip[0] = 0.0f;
    clip[1] = 0.0f;
    clip[2] = (float)g_Viewport.width;
    clip[3] = (float)g_Viewport.height;
    Ghw_SetClipRect((RECT *)clip);
}

// 0x508ae0: the map of the area x1, y1, x2, y2 in its box of the screen:
// the terrain, the marks of the map, the players, the marked objects with
// their letters (A, B, ...; with the value of GetState1 for the objects of
// the side of the player) and the lines through the place of the player.
void Unknown508ae0(int x1, int y1, int x2, int y2)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    int l, t, r, b;
    int cw, ch;
    int state;
    int center[3];
    int size;
    int tm;
    DWORD color;
    char letter;
    HUDMARK *m;
    int i;
    OBJECT *obj;
    float rect[4];
    D3DXVECTOR3 p;
    D3DVIEWPORT8 vp;
    HUDVERT v[4];
    char buf[32];
    D3DVIEWPORT8 old;

    l = 0x110;
    t = 0x90;
    r = 0x2f0;
    b = 0x270;
    ch = 20;
    cw = 12;
    state = GetState1();
    ViewPoint(&g_Viewport, &l, &t);
    ViewPoint(&g_Viewport, &r, &b);
    ViewPoint(&g_Viewport, &cw, &ch);
    rect[0] = (float)l;
    rect[1] = (float)t;
    rect[2] = (float)r;
    rect[3] = (float)b;
    dev->GetViewport(&old);
    vp.X = l;
    vp.Y = t;
    vp.Width = r - l;
    vp.Height = b - t;
    vp.MinZ = 0.0f;
    *(DWORD *)&vp.MaxZ = 0x3f7ffe00;
    dev->SetViewport(&vp);
    center[0] = (x1 + x2) >> 1;
    center[1] = (y1 + y2) >> 1;
    center[2] = g_PlayerState.player->place.pos.z;
    size = 0x960000;
    if (x2 - x1 > size)
        size = x2 - x1;
    if (y2 - y1 > size)
        size = y2 - y1;
    PolytrnDrawMap(center, rect, size * (1.0f / 65536) / (b - t) * 1.2f, 0x40000000, 0, 0xd0606060);
    Ghw_SetClipRect((RECT *)rect);
    DrawMarks((int)rect[0], (int)rect[1], (int)rect[2], (int)rect[3], 0x3fffffc0, 0xff);
    DrawMapPlayers((int)rect[0], (int)rect[1], (int)rect[2], (int)rect[3], 0x40000000, 1, 0xff);
    FlushHudPrims();
    letter = 'A';
    m = (HUDMARK *)g_Marks;
    for (i = 0x200; i; i--, m++) {
        if (m->id == -1)
            continue;
        obj = &g_Objects[m->id];
        if (!obj || !obj->def || !(OBJ_FIELD(obj->def, unsigned, 0x34) & 0x40000))
            continue;
        DrawMapObject(obj, l, t, r, b, 0x40000000 - obj->yaw, 0);
        FlushHudPrims();
        color = SIDECOLOR(obj->side);
        tm = (g_Time7c72d0 - 8) & 0x3f;
        if (tm > 32)
            tm = 63 - tm;
        if (state)
            tm = 0;
        if (obj->side == g_PlayerState.player->side) {
            BRIGHTEN(color, 2, tm);
            BRIGHTEN(color, 1, tm);
            BRIGHTEN(color, 0, tm);
        }
        sprintf(buf, "%c", letter);
        MapPoint(&p, &obj->place.pos);
        p.x -= cw >> 1;
        p.y -= ch >> 1;
        DrawFontText2(&g_SmallFont, (int)p.x, (int)p.y, buf, color, 1);
        if (state && obj->side == g_PlayerState.player->side) {
            sprintf(buf, "%ld", state);
            DrawFontText2(&g_SmallFont, (int)p.x, (int)(p.y - ch), buf, color, 1);
        }
        letter++;
    }
    if (g_PlayerState.player) {
        MapPoint(&p, &g_PlayerState.player->place.pos);
        tm = (g_Time7c72d0 - 8) & 0x3f;
        color = SIDECOLOR(g_PlayerState.player->side);
        if (tm > 32)
            tm = 63 - tm;
        ((unsigned char *)&color)[3] = 0x70;
        BRIGHTEN(color, 2, tm);
        BRIGHTEN(color, 1, tm);
        BRIGHTEN(color, 0, tm);
        v[0].x = rect[0];
        v[0].y = p.y;
        v[0].z = 0.5f;
        v[0].rhw = 1.0f;
        v[0].diffuse = color;
        v[1].x = rect[2];
        v[1].y = p.y;
        v[1].z = 0.5f;
        v[1].rhw = 1.0f;
        v[1].diffuse = color;
        v[2].x = p.x;
        v[2].y = rect[1];
        v[2].diffuse = color;
        v[2].z = 0.5f;
        v[2].rhw = 1.0f;
        v[3].x = p.x;
        v[3].y = rect[3];
        v[3].diffuse = color;
        v[3].z = 0.5f;
        v[3].rhw = 1.0f;
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x10300000);
        Ghw_DrawPrimitive(D3DPT_LINELIST, (GVERTEX *)v, 4);
    }
    FlushHudPrims();
    dev->SetViewport(&old);
    rect[2] = (float)g_Viewport.width;
    rect[0] = 0.0f;
    rect[3] = (float)g_Viewport.height;
    rect[1] = 0.0f;
    Ghw_SetClipRect((RECT *)rect);
}

// 0x5091e0: the box of the HUD between two points of the 3D view.
void DrawViewBox(int x1, int y1, int x2, int y2)
{
    int w, h;
    float size;
    HUDPOINT c;
    HUDRECT r;

    ViewPoint(&g_Viewport, &x1, &y1);
    ViewPoint(&g_Viewport, &x2, &y2);
    r.x1 = (float)x1;
    r.y1 = (float)y1;
    r.x2 = (float)x2;
    r.y2 = (float)y2;
    c.x = (r.x2 + r.x1) * 0.5f;
    c.y = (r.y2 + r.y1) * 0.5f;
    w = 4;
    h = 0;
    ViewPoint(&g_Viewport, &w, &h);
    size = (r.x2 - r.x1) * 0.5f - w;
    DrawHudRectBox(r, c, size);
}

// 0x5092b0
HUDPOINT::HUDPOINT(const HUDPOINT &p)
{
    x = p.x;
    y = p.y;
    z = p.z;
}

OBJECT *g_GridObj;                                           // 0xbf6ef8
#ifndef DFSRC_MODERN  /* hudblock.h */
extern OBJECT *g_MapObj;                                     // 0xbf01b0
#endif

// 0x5092d0: the grid reference of the 50 m square of g_GridObj, from
// g_MapObj (letters and a number), at x, y of the 3D view.
void DrawGridRef(int x, int y, int color)
{
    float f;
    VECTOR g;
    char letters[0x40];
    char text[0x40];

    if (g_GridObj) {
        g.x = g_GridObj->pos.x / 3276800 * 3276800;
        g.y = g_GridObj->pos.y / 3276800 * 3276800;
    } else {
        g.x = 0;
        g.y = 0;
    }
    ViewPoint(&g_Viewport, &x, &y);
    f = g_MapObj->pos.y * (1.0f / 3276800.0f) - g.y * (1.0f / 3276800.0f) - 1.0f;
    GridLetters((int)((float)(g_MapObj->pos.x - 0x190000) - g.x), letters);
    sprintf(text, "(%s,%d)", letters, (int)(f > 0.0f ? f + 1.0f : f));
    DrawFontText3(&g_SmallFont, x, y, text, color, 1);
}

// The fan of the disc of the spin map: a static local, its destructor at
// exit is empty (0x50a000).
struct HUDFAN {
    HUDVERT v[34];
    ~HUDFAN() {}
};

extern OBJECT *g_PathObjects;                                // 0x71590c
extern int g_NumPathObjects;                                 // 0x70ddd8
extern char g_bf0058[];                                      // 0xbf0058 (hud.cpp), the HUD block
#define HUDB(off, type) (*(type *)(g_bf0058 + (off)))
extern int g_HudOn;                                          // 0xbf6b50 (hud.cpp)
extern GImage *g_HudImage2;                                  // 0xbf5d10 (hud.cpp)
extern DWORD g_HeightColor;                                  // 0xbf6ed8 (hud.cpp)
extern int g_HeightState;                                    // 0xbf6edc (hud.cpp)

// 0x5093e0: the spin map of the HUD in the box x1, y1 .. x2, y2 (the
// HUDSPINMAP* keys of hudpos.def): with back a dark disc, the map of the
// terrain turned with the map object, the circles of the path objects of
// the kind 0x1776, the players, the cross through the centre, the arrow to
// the waypoint (when the HUD value 14 permits it), the mark of the target
// (on the map when it is in the disc, else at the edge, flashing), and
// the mark of the height of the target at the left of the box. near: the
// x87 order of the arrow and of the rectangle, the registers of the colour
// and the player.
void DrawSpinMap(int x1, int y1, int x2, int y2, int back)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    static HUDFAN fan;
    WORD idx[96] = {
        0, 1, 2, 0, 2, 3, 0, 3, 4, 0, 4, 5,
        0, 5, 6, 0, 6, 7, 0, 7, 8, 0, 8, 9,
        0, 9, 10, 0, 10, 11, 0, 11, 12, 0, 12, 13,
        0, 13, 14, 0, 14, 15, 0, 15, 16, 0, 16, 17,
        0, 17, 18, 0, 18, 19, 0, 19, 20, 0, 20, 21,
        0, 21, 22, 0, 22, 23, 0, 23, 24, 0, 24, 25,
        0, 25, 26, 0, 26, 27, 0, 27, 28, 0, 28, 29,
        0, 29, 30, 0, 30, 31, 0, 31, 32, 0, 32, 1
    };
    float uv[4] = { 0, 0, 0, 0 };
    VECTOR pos;
    int yaw;
    float rect[4];
    float cx, cy;
    float scale, r;
    int w, h, i;
    int c, s;
    int angle;
    float fc, fs, px, py, hc, hs, ax, by, q;
    float hf, t, ex, ey;
    int d, frame;
    OBJECT *o, *pl;
    DWORD color;
    float pts[8];
    float pts2[8];
    D3DXVECTOR3 p;
    int box[4];
    int x, y, dx, dy;
    float clip[4];
    D3DVIEWPORT8 vp;
    D3DVIEWPORT8 old;

    if (!g_MapObj)
        return;
    pos = g_MapObj->pos;
    yaw = g_MapObj->yaw;
    ViewPoint(&g_Viewport, &x1, &y1);
    ViewPoint(&g_Viewport, &x2, &y2);
    rect[0] = (float)x1;
    rect[1] = (float)y1;
    rect[2] = (float)x2;
    rect[3] = (float)y2;
    cx = (rect[2] + rect[0]) * 0.5f;
    cy = (rect[3] + rect[1]) * 0.5f;
    dev->GetViewport(&old);
    vp.X = x1;
    vp.Y = y1;
    vp.Width = x2 - x1;
    vp.Height = y2 - y1;
    vp.MinZ = 0.0f;
    *(DWORD *)&vp.MaxZ = 0x3f7ffe00;
    dev->SetViewport(&vp);
    Ghw_SetClipRect((RECT *)rect);
    w = 2;
    h = 10;
    ViewPoint(&g_Viewport, &w, &h);
    scale = g_PlayerState.cmapzoom / ((x2 - x1) * 400.0f);
    r = (rect[2] - rect[0]) * 0.5f - w;
    if (back) {
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x600000);
        Ghw_SetColor(GColor(0));
        Ghw_SetZ(0.1f);
        Ghw_DrawRect(uv, rect);
        fan.v[0].x = cx;
        fan.v[0].y = cy;
        *(DWORD *)&fan.v[0].z = 0x3f7fffbd;
        fan.v[0].rhw = 1.0f;
        fan.v[0].diffuse = 0;
        for (i = 1, angle = 0; i < 34; i++, angle += 0x8000000) {
            SinCos(angle, &s, &c);
            fan.v[i].x = c * r * (1.0f / 0x400000) + cx;
            fan.v[i].y = s * r * (1.0f / 0x400000) + cy;
            *(DWORD *)&fan.v[i].z = 0x3f7fffbd;
            fan.v[i].rhw = 1.0f;
            fan.v[i].diffuse = 0;
        }
        Ghw_DrawIndexed(D3DPT_TRIANGLELIST, (GVERTEX *)fan.v, 33, idx, 96);
    }
    rect[0] = w + rect[0];
    rect[1] = w + rect[1];
    rect[2] -= w;
    rect[3] -= w;
    PolytrnDrawMap((int *)&pos, rect, scale, yaw, 1, 0xd0606060);
    if (g_HudImage1) {
        DrawMarks((int)rect[0], (int)rect[1], (int)rect[2], (int)rect[3], yaw, 0xff);
        for (i = 0; i < g_NumPathObjects; i++) {
            o = &g_PathObjects[i];
            if (o->used && o->def->kind == 0x1776)
                DrawObjectCircle(o, x1, y1, x2, y2, 0xff);
        }
        DrawMapPlayers((int)rect[0], (int)rect[1], (int)rect[2], (int)rect[3], yaw, 0, 0xff);
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
        fan.v[0].x = cx - r;
        fan.v[0].y = cy;
        fan.v[0].diffuse = 0x40ffffff;
        fan.v[1].x = r + cx;
        fan.v[1].y = cy;
        fan.v[1].diffuse = 0x40ffffff;
        fan.v[2].x = cx;
        fan.v[2].y = cy - r;
        fan.v[2].diffuse = 0x40ffffff;
        fan.v[3].x = cx;
        fan.v[3].y = r + cy;
        fan.v[3].diffuse = 0x40ffffff;
        Ghw_DrawPrimitive(D3DPT_LINELIST, (GVERTEX *)fan.v, 4);
        if ((!g_HudValue[14] || (g_HudValue[14] & 0x10)) && HUDB(0x10, int)) {
            pl = g_PlayerState.player;
            SinCos((int)(atan2((double)(HUDB(0x180, int) - pl->pos.x), (double)(pl->pos.y - HUDB(0x184, int))) * 683565275.5764316) - pl->yaw, &s, &c);
            fc = c * (1.0f / 0x400000);
            fs = s * (-1.0f / 0x400000);
            px = fc * (r - h) + cx;
            py = fs * (r - h) + cy;
            hc = h * fc;
            ax = px - hc;
            hs = h * fs;
            pts[6] = ax + hs;
            by = py - hs;
            pts[7] = by - hc;
            q = (fc + fs) * h;
            pts[0] = px + q;
            pts[1] = py + hs - hc;
            pts[2] = px + hc - hs;
            pts[3] = py + q;
            pts[4] = ax - hs;
            pts[5] = by + hc;
            GImage_DrawScaled(g_HudImage1, (int *)pts, 0xff808000, 7);
        }
        if (g_HudOn && (!g_HudValue[5] || (g_HudValue[5] & 0x10)) && HUDB(0x171, char)) {
            pl = g_PlayerState.player;
            color = g_HeightColor;
            frame = 7;
            SinCos((int)(atan2((double)(HUDB(0x18c, int) - pl->pos.x), (double)(pl->pos.y - HUDB(0x190, int))) * 683565275.5764316) - pl->yaw, &s, &c);
            fc = c * (1.0f / 0x400000);
            fs = s * (-1.0f / 0x400000);
            px = fc * (r - h) + cx;
            py = fs * (r - h) + cy;
            hf = (float)h;
            MapPoint(&p, (VECTOR *)&HUDB(0x18c, int));
            ex = p.x - cx;
            ey = p.y - cy;
            t = r - h;
            d = (int)(ex * ex + ey * ey);
            if (d < t * t) {
                hf *= 0.75f;
                px = p.x;
                py = p.y;
                frame = 1;
                if (g_Time7c72d0 & 0x20)
                    color = (color & 0xff000000) + ((color >> 1) & 0x7f7f7f);
            }
            fan.v[0].x = cx;
            fan.v[0].y = cy;
            fan.v[0].z = 0.5f;
            fan.v[0].diffuse = (color | 0xff800000) << 1;
            fan.v[1].x = px;
            fan.v[1].y = py;
            fan.v[1].z = 0.5f;
            fan.v[1].diffuse = (color | 0xff800000) << 1;
            Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x200000);
            Ghw_DrawPrimitive(D3DPT_LINELIST, (GVERTEX *)fan.v, 2);
            hc = hf * fc;
            ax = px - hc;
            hs = hf * fs;
            pts2[6] = ax + hs;
            by = py - hs;
            pts2[7] = by - hc;
            q = (fs + fc) * hf;
            pts2[0] = px + q;
            pts2[1] = hs + py - hc;
            pts2[2] = hc + px - hs;
            pts2[3] = py + q;
            pts2[4] = ax - hs;
            pts2[5] = by + hc;
            GImage_DrawScaled(g_HudImage1, (int *)pts2, color, frame);
        }
    }
    FlushHudPrims();
    clip[0] = 0.0f;
    clip[1] = 0.0f;
    clip[2] = (float)g_Viewport.width;
    clip[3] = (float)g_Viewport.height;
    Ghw_SetClipRect((RECT *)clip);
    dev->SetViewport(&old);
    if (g_HudOn && HUDB(0x171, char)) {
        x = x1 - ((x2 - x1) >> 5);
        y = (y1 + y2) >> 1;
        w = 10;
        h = 10;
        dx = 0;
        dy = 8;
        ViewPoint(&g_Viewport, &w, &h);
        ViewPoint(&g_Viewport, &dx, &dy);
        if (g_HeightState == 0)
            y -= dy;
        else if (g_HeightState == 1)
            y += dy;
        box[0] = x - w * 2;
        box[1] = y - h;
        box[2] = x;
        box[3] = y + h;
        GImage_DrawFrame(g_HudImage2, box, g_HeightColor, g_HeightState);
    }
}

extern "C" void DrawHudQuad(int x, int y, int w, int h, int tw, int th, GMaterial *mat, DWORD color); // 0x502a60
extern int g_Frame;                                          // 0x9f374c
extern int g_Unknownbf6eb0;                                  // 0xbf6eb0 (hud.cpp): the start of the fade
#ifndef DFSRC_MODERN  /* hudblock.h */
HUDICON *g_HudIcon;                                          // 0xbf01b4
#endif
HUDICON *g_LastHudIcon;                                      // 0xbf6eb4
int g_IconFade;                                              // 0xbf69b4, frames
int g_IconAlphaMin;                                          // 0xbf69ac
int g_IconAlphaMax;                                          // 0xbf69b0
int g_IconX;                                                 // 0xbf6ea8
int g_IconY;                                                 // 0xbf6eac

extern DWORD g_HudColor;                                     // 0x64b5fc (hud.cpp)
extern "C" char *MenuText(char *section, char *key);         // 0x4b4e50 (gameloop.cpp)
RECT g_HealthBar;                                            // 0xbf6aa8: x, y, width, height
#ifndef DFSRC_MODERN  /* hudblock.h */
int g_HealthFrac;                                            // 0xbf00ac, 16.16
#endif

// 0x50a010: the bar of the health of the player (a frame and a bar in
// it), "Hud_Malfunction" under it and the health as a number above it.
// near: retail keeps the place of the text in its stack slots, ours in
// registers.
void DrawHealthBar(void)
{
    POINT p;
    POINT size;
    POINT t;
    char text[0x40];
    int w;
    char *s;

    p.x = g_HealthBar.left;
    p.y = g_HealthBar.top;
    size.x = g_HealthBar.right;
    size.y = g_HealthBar.bottom;
    ViewPoint(&g_Viewport, (int *)&p.x, (int *)&p.y);
    ViewPoint(&g_Viewport, (int *)&size.x, (int *)&size.y);
    w = FixedMul(g_HealthFrac, size.x);
    DrawFrame(&g_Viewport, p.x, p.y, p.x + size.x, p.y + size.y, 0, g_HudColor);
    FillBox(&g_Viewport, p.x + 1, p.y + 1, w + p.x, p.y + size.y - 1, 0, g_HudColor);
    p.x = p.x + (w + 1) / 2 - 3;
    p.y = p.y + size.y + 3;
    t = p;
    s = MenuText("hud", "Hud_Malfunction");
    if (!*s)
        s = "Hud_Malfunction";
    DrawFontText2(&g_SmallFont, t.x, t.y, s, g_HudColor, 1);
    p.x = g_HealthBar.left;
    p.y = g_HealthBar.top;
    ViewPoint(&g_Viewport, (int *)&p.x, (int *)&p.y);
    p.y -= 15;
    sprintf(text, "%d", g_PlayerState.player->health);
    DrawFontText(&g_SmallFont, p.x, p.y, text, g_HudColor, 1);
}

extern "C" int HasRounds(WEAPON *w, OBJECT *obj);            // 0x4ca630 (weapon.cpp)
// g_FireReadyFrame: a field of g_PlayerState (player.h)
RECT g_ChargeBar;                                            // 0xbf6ab8: x, y, width, height

// 0x50a190: the bar of the charge of the weapon of the player (of the
// weapons of the kind 3: 93 frames to full) and the charge in per cent.
void DrawChargeBar(void)
{
    int y, x, w, h;
    float f;
    int frac;
    char text[0x40];
    OBJECT *obj;
    WEAPON *wpn;
    int bar;

    obj = g_MapObj;
    if (obj != g_PlayerState.player || !g_HudIcon)
        return;
    wpn = OBJ_FIELD(obj, WEAPON *, 0xdc);
    if (!wpn || OBJ_FIELD(wpn->def, int, 0x288) != 3 || !g_FireReadyFrame)
        return;
    if (!HasRounds(wpn, obj))
        return;
    f = (g_Frame - g_FireReadyFrame) * (1.0f / 93.0f);
    if (f > 1.0f)
        f = 1.0f;
    frac = (int)(f * 65536.0f);
    x = g_ChargeBar.left;
    y = g_ChargeBar.top;
    w = g_ChargeBar.right;
    h = g_ChargeBar.bottom;
    ViewPoint(&g_Viewport, &x, &y);
    ViewPoint(&g_Viewport, &w, &h);
    bar = FixedMul(w, frac);
    DrawFrame(&g_Viewport, x, y, x + w, y + h, 0, g_HudColor);
    FillBox(&g_Viewport, x + 1, y + 1, bar + x, y + h - 1, 0, g_HudColor);
    x = g_ChargeBar.left;
    y = g_ChargeBar.top;
    ViewPoint(&g_Viewport, &x, &y);
    y -= 15;
    sprintf(text, "%d%c", (int)(f * 100.0f), '%');
    DrawFontText(&g_SmallFont, x, y, text, g_HudColor, 1);
}

class CWaveTables {
public:
    int Value(int wave, int phase);                             // 0x536dc0 (rstream1.cpp)
};
extern CWaveTables g_WaveTables;                             // 0xe142b0 (rstream1.cpp)
extern int g_ReportColor2;                                   // 0x9f3674 (clientmsg.cpp)
// pilot.h (its menu.h does not go with glib.h): a command of the keys
// (0x64 bytes).
struct KEYCMD;
extern "C" KEYCMD g_KeyCmdDefs[768];                         // 0x627bf0 (pilot.cpp)
extern "C" void KeyCmdName(KEYCMD *cmd, char *out);          // 0x45c2b0 (keynames.cpp)
#ifndef DFSRC_MODERN  /* hudblock.h */
int g_ShowHelpKey;                                           // 0xbf006c
#endif
HUDTEX g_HelpKeyTex;                                         // 0xbf6ba8
int g_HelpKeyTexX;                                           // 0xbf6cc4
int g_HelpKeyTexY;                                           // 0xbf6cc8
int g_HelpKeyX;                                              // 0xbf6ccc
int g_HelpKeyY;                                              // 0xbf6cd0

#ifndef DFSRC_MODERN  /* hudblock.h */
int g_HudRounds;                                             // 0xbf008c, -1: none
#endif
#ifndef DFSRC_MODERN  /* hudblock.h */
int g_HudClips;                                              // 0xbf0090, -1: none
#endif
#ifndef DFSRC_MODERN  /* hudblock.h */
extern unsigned char g_HudRoundsPer;                         // 0xbf01cb, rounds to one picture
#endif
int g_HudBaseX;                                              // 0xbf6aa0
int g_HudBaseY;                                              // 0xbf6aa4
int g_LastAmmoIcon;                                          // 0xbf6e98
int g_LastRounds;                                            // 0xbf6e9c
int g_AmmoFadeStart;                                         // 0xbf6ea0
int g_LastAmmo58;                                            // 0xbf6ea4

// 0x50a350: the ammunition of the icon: its picture and one picture for
// each round (or clip), faded in from the frame they changed.
void DrawAmmoIcons(void)
{
    int fade;
    int y, x;
    DWORD color;
    int dx, dy;
    DWORD base;
    int rounds, t, a, n, i, px, py;
    HUDTEX *tex;

    fade = g_IconFade;
    if (!fade || !g_HudIcon)
        return;
    rounds = g_HudRounds;
    if (rounds == -1 || g_HudClips == -1)
        return;
    if (g_LastAmmoIcon != g_HudIcon->unknown5c || g_LastRounds != rounds || g_LastAmmo58 != g_HudIcon->unknown58) {
        g_LastAmmoIcon = g_HudIcon->unknown5c;
        g_LastRounds = rounds;
        g_LastAmmo58 = g_HudIcon->unknown58;
        g_AmmoFadeStart = g_Frame;
    }
    t = g_Frame - g_AmmoFadeStart;
    if (t > fade)
        t = fade;
    a = g_IconAlphaMin - ((((t << 16) / fade - 1) >> 8) & 0xff) + 255;
    if (a > g_IconAlphaMax)
        a = g_IconAlphaMax;
    x = g_HudIcon->x2;
    y = g_HudIcon->y2;
    dx = g_HudIcon->dx;
    tex = &g_HudIcon->tex2;
    dy = g_HudIcon->dy;
    base = (g_IconAlphaMin << 24) | 0xffffff;
    if (g_HudIcon->tex1.mat)
        DrawHudQuad(g_HudIcon->x1 + g_HudBaseX, g_HudIcon->y1 + g_HudBaseY, g_HudIcon->tex1.width, g_HudIcon->tex1.height,
                    g_HudIcon->tex1.width, g_HudIcon->tex1.height, g_HudIcon->tex1.mat, base);
    color = (base & 0xffffff) | (a << 24);
    if (!tex->mat)
        return;
    n = g_HudIcon->mode != 1 ? g_HudClips : g_HudRounds;
    if (g_HudRoundsPer > 1)
        n = (n + 1) / g_HudRoundsPer;
    py = g_HudBaseY + y;
    px = g_HudBaseX + x;
    for (i = 0; i < n; i++) {
        DrawHudQuad(px, py, tex->width, tex->height, tex->width, tex->height, tex->mat, color);
        px += dx;
        py += dy;
    }
}

// 0x50a510: the key of the command 218 (the help), pulsing, and its
// texture. near: retail moves the time to eax before the shift.
void DrawHelpKey(void)
{
    HUDTEX *tex;
    POINT p;
    int a;
    char text[0x40];
    int color;

    if (!g_ShowHelpKey)
        return;
    p.x = g_HelpKeyX;
    p.y = g_HelpKeyY;
    color = g_ReportColor2;
    int t = (timeGetTime() * 256 / 1000 * 128) & 0xffff;
    a = g_WaveTables.Value(2, t);
    a = (a * 175 >> 16) + 80;
    color = (a << 24) + (color & 0xffffff);
    KeyCmdName((KEYCMD *)((char *)g_KeyCmdDefs + 218 * 0x64), text);
    ViewPoint(&g_Viewport, (int *)&p.x, (int *)&p.y);
    DrawFontTextA(&g_SmallFont, p.x, p.y, text, color, 1);
    tex = &g_HelpKeyTex;
    if (tex)
        DrawHudQuad(g_HelpKeyTexX, g_HelpKeyTexY, tex->width, tex->height, tex->width, tex->height, tex->mat, color);
}

extern int g_ChatColor;                                      // 0x9f3668
extern int g_TeamColor;                                      // 0x9f366c
#define g_Unknown96d0d4 (*(int *)((char *)&g_PlayerState + 0xe44)) // 0x96d0d4, the last field of g_PlayerState
#ifndef DFSRC_MODERN  /* hudblock.h */
extern char g_HudTeam;                                       // 0xbf01ca
#endif
int g_TeamTextX;                                             // 0xbf6b18
int g_TeamTextY;                                             // 0xbf6b1c

// 0x50ab20: the team of the player in the team games (strcli*), and in
// the game type 6 what it has to do.
void DrawTeamText(void)
{
    int y, x;
    DWORD color = g_HudColor;
    char *text;
    int w;

    x = g_TeamTextX;
    y = g_TeamTextY;
    ViewPoint(&g_Viewport, &x, &y);
    if (!g_GameType || g_GameType == 4 || g_GameType == 9 || !g_Multiplayer)
        return;
    switch (g_HudTeam) {
    case 0:
        text = MenuText("client", "strcli19");
        color = g_ChatColor;
        break;
    case 1:
        text = MenuText("client", "strcli05");
        color = g_TeamColor;
        break;
    case 2:
        text = MenuText("client", "strcli06");
        color = g_ReportColor2;
        break;
    case 3:
        text = MenuText("client", "strcli17");
        color = 0xffffff00;
        break;
    case 4:
        text = MenuText("client", "strcli18");
        color = 0xffff027f;
        break;
    default:
        text = MenuText("client", "strcli01");
        break;
    }
    DrawFontText(&g_SmallFont, x, y, text, color, 1);
    if (g_GameType != 6)
        return;
    w = 0;
    if (text)
        w = TextWidth(text, &g_SmallFont);
    if (g_Unknown96d0d4 & 2)
        text = MenuText("client", "strcli20");
    else if (g_Unknown96d0d4 & 1)
        text = MenuText("client", "strcli21");
    else
        return;
    if (text)
        DrawFontText(&g_SmallFont, w + x + 5, y, text, color, 1);
}

extern int g_Unknownbf6e90;                                  // 0xbf6e90 (hud.cpp): the start of the fade
HUDTEX g_StanceTex[5];                                       // 0xbf6bb4, the pictures of the stances
DWORD g_StanceColors[3];                                     // 0xbf6ca8, by the health
int g_StanceX;                                               // 0xbf6cb4
int g_StanceY;                                               // 0xbf6cb8
int g_StanceDX[5];                                           // 0xbf6cd4
int g_StanceDY[5];                                           // 0xbf6ce8
#ifndef DFSRC_MODERN  /* hudblock.h */
char g_Stance;                                               // 0xbf00a8
#endif
char g_StancePrev;                                           // 0xbf6e94
char g_StanceLast;                                           // 0xbf6e95

static inline DWORD StanceColor(void)
{
    if (g_HealthFrac > 0xc000)
        return g_StanceColors[0];
    if (g_HealthFrac > 0x6fff)
        return g_StanceColors[1];
    return g_StanceColors[2];
}

// 0x50a600: the picture of the stance of the player (in the colour of its
// health), faded in from the frame it changed over the picture of the
// stance before. The pictures are scaled to 128 units. near: retail puts
// the blocks of the first two colours after the x offset (out of line).
void DrawStanceIcon(void)
{
    DWORD color;
    int s;
    int t, e, a, w, ox, oy;

    if (!g_IconFade || !g_StanceTex[0].mat || !g_StanceTex[1].mat || !g_StanceTex[2].mat
        || !g_StanceTex[3].mat || !g_StanceTex[4].mat)
        return;
    color = StanceColor();
    if (g_StanceLast != g_Stance) {
        g_StancePrev = g_StanceLast;
        g_StanceLast = g_Stance;
        g_Unknownbf6e90 = g_Frame;
    }
    t = g_Frame - g_Unknownbf6e90;
    if (t > g_IconFade)
        t = g_IconFade;
    e = 255 - ((((t << 16) / g_IconFade - 1) >> 8) & 0xff);
    a = g_IconAlphaMin + e;
    if (a > 255)
        a = 255;
    color |= a << 24;
    s = g_StanceTex[0].width;
    if (s < g_StanceTex[0].height)
        s = g_StanceTex[0].height;
    s = FixedDiv(0x80, s);
    w = FixedMul(g_StanceTex[0].width, s);
    if (w > 0x80)
        return;
    ox = w < 0x7f ? (0x80 - w) / 2 : 0;
    w = FixedMul(g_StanceTex[0].height, s);
    if (w > 0x80)
        return;
    oy = w < 0x7f ? (0x80 - w) / 2 : 0;
    DrawHudQuad(g_StanceDX[g_Stance] + g_StanceX + ox, g_StanceDY[g_Stance] + g_StanceY + oy,
                g_StanceTex[g_Stance].width, g_StanceTex[g_Stance].height,
                FixedMul(g_StanceTex[g_Stance].width, s), FixedMul(g_StanceTex[g_Stance].height, s),
                g_StanceTex[g_Stance].mat, color);
    if (e) {
        DrawHudQuad(g_StanceDX[g_StancePrev] + g_StanceX + ox, g_StanceDY[g_StancePrev] + g_StanceY + oy,
                    g_StanceTex[g_StancePrev].width, g_StanceTex[g_StancePrev].height,
                    FixedMul(g_StanceTex[g_StancePrev].width, s), FixedMul(g_StanceTex[g_StancePrev].height, s),
                    g_StanceTex[g_StancePrev].mat, (color & 0xffffff) | ((e >> 2) << 24));
    }
}

// Never defined: a dead use that only the back end removes.
void HudTrace(int v);

// 0x50a8e0: the icon, faded in from the frame it changed.
// near: retail keeps icon in edi and turns it into tex (add 0xe0), and
// keeps the alpha maximum in esi; ours keeps icon in esi and reads tex
// by displacement. A dead use of 255 - b (HudTrace) keeps retail's order
// of the alpha (VC6 reassociates 255 - b + avg without it); the fields of
// tex are read into locals before the test, as retail does. The sum in
// a new local b gives retail's eax. Tried for tex: a dead use of tex.
// Wave 5 (first difference: retail pushes edi at 0x50a8e9, before the
// first jump, and has `add $0xe0,%edi` at 0x50a957): a local for
// g_IconAlphaMax gives icon in edi and the maximum in esi, but edi is
// then pushed alone at the entry, esi late, and h goes in edi. No add
// from: an inline function with a HUDTEX parameter (with locals, or with
// direct reads of the fields: that form pushes the two registers at the
// entry but reads the fields in another order), tex set before the
// computation, the other order of the declarations or of the three
// reads. `icon = (HUDICON *)&icon->tex` gives the add, but after two
// reads (183 bytes).
void DrawWeaponIcon(void)
{
    HUDICON *icon;
    HUDTEX *tex;
    GMaterial *mat;
    int w, h;
    int t, a, b;

    if (!g_IconFade)
        return;
    icon = g_HudIcon;
    if (!icon)
        return;
    if (g_LastHudIcon != icon) {
        g_LastHudIcon = icon;
        g_Unknownbf6eb0 = g_Frame;
    }
    t = g_Frame - g_Unknownbf6eb0;
    if (t > g_IconFade)
        t = g_IconFade;
    if (!t)
        t = 1;
    a = 255 - ((((t << 16) / g_IconFade - 1) >> 8) & 0xff);
    { int hudtrace = 0; if (hudtrace) HudTrace(a); }
    b = (g_IconAlphaMin + g_IconAlphaMax) / 2 + a;
    if (b > g_IconAlphaMax)
        b = g_IconAlphaMax;
    tex = &icon->tex;
    mat = tex->mat;
    w = tex->width;
    h = tex->height;
    if (mat)
        DrawHudQuad(g_IconX, g_IconY, w, h, w, h, mat, (b << 24) | 0xffffff);
}

// 0x50a990
void SetHudValue(int i, int v)
{
    int j;

    g_HudValue[i] = v;
    for (j = 0; j < 23; j++)
        g_HudItemOn[j] = g_HudItemMask[j] & 1;
}

int g_FadeLines1X;                                           // 0xbf6a88
int g_FadeLines1Y;                                           // 0xbf6a8c
int g_FadeLines2X;                                           // 0xbf6a90
int g_FadeLines2Y;                                           // 0xbf6a94

// 0x50ace0: the two lists of lines, the last first; the lines of the
// first list fade out in their last 186 frames.
void DrawFadeLines(void)
{
    int y, x;
    int step, i, a;

    step = g_Viewport.width * 12 / 640;
    if (!g_FadeLines1[1].time && !g_FadeLines2[1].time)
        return;
    x = g_FadeLines1X;
    y = g_FadeLines1Y;
    ViewPoint(&g_Viewport, &x, &y);
    for (i = 3; i > 0; i--) {
        a = g_FadeLines1[i].time * 255 / 186;
        if (a < 0)
            a = 0;
        if (a > 255)
            a = 255;
        if (a > 0) {
            DrawFontTextA(&g_SmallFont, x, y, g_FadeLines1[i].text, (g_FadeLines1[i].color & 0xffffff) + (a << 24), 0x101);
            y += step;
        }
    }
    x = g_FadeLines2X;
    y = g_FadeLines2Y;
    ViewPoint(&g_Viewport, &x, &y);
    for (i = 3; i > 0; i--) {
        a = g_FadeLines2[i].time * 255 / 186;
        if (a < 0)
            a = 0;
        if (a > 255)
            a = 255;
        if (a > 0) {
            DrawFontTextA(&g_SmallFont, x, y, g_FadeLines2[i].text, g_FadeLines2[i].color, 0x101);
            y += step;
        }
    }
}

// 0x50ae50: the items of the HUD for the game type (a bit of their masks).
void SetHudItems(int bit)
{
    int i;

    for (i = 0; i < 23; i++)
        g_HudItemOn[i] = (g_HudItemMask[i] & (1 << bit)) != 0;
}

#pragma auto_inline(off)
// 0x507c50: the letters of the grid square of x (50 m squares: A..Z,
// then AA..ZZ; negative x counts down from ZZ).
void GridLetters(int x, char *buf)
{
    int k = -1;
    int n = x / 3276800;

    if (n == 0 && x < 0) {
        n = 675;
        k = 0;
    } else if (n < 0) {
        n += 675;
        k = 0;
    } else if (n >= 676) {
        n %= 676;
    }
    if (n >= 0 && n < 26)
        sprintf(buf, "%c", n + 'A');
    if (n >= 26)
        sprintf(buf, "%c%c", n / 26 + 'A' + k, n % 26 + 'A');
}
#pragma auto_inline(on)

// A hit on the player that the HUD shows (0x18 bytes, 128 at 0xbf5d20).
struct HUDHIT {
    int kind;                                   // +0x00
    VECTOR pos;                                 // +0x04
    int time;                                   // +0x10, frames to show
    int arg;                                    // +0x14
};
extern unsigned short g_HitSides[4];                         // 0xbeaf48 (hud.cpp): the four sides
extern int g_Unknownbf5d20[0x300];                           // 0xbf5d20 (hud.cpp): HUDHIT[128]

// 0x50afb0: a hit from the point pos: its side (of four, from the angle of
// the player) and a free entry of the hits.
void AddHudHit(int kind, VECTOR *pos, int arg)
{
    HUDHIT *h;
    int dir, i;

    if (g_GameFlags & 1)
        return;
    dir = (int)(atan2((double)(pos->x - g_PlayerState.player->place.pos.x), (double)(g_PlayerState.player->place.pos.y - pos->y)) * 683565275.5764316);
    g_HitSides[(unsigned int)(dir - g_PlayerState.player->place.angle.x - 0x1fffffe0) >> 30] = 0x1f;
    h = (HUDHIT *)g_Unknownbf5d20;
    for (i = 0; i < 128; i++, h++) {
        if (!h->time) {
            h->pos = *pos;
            h->kind = kind;
            h->time = 0x3e;
            h->arg = arg;
            return;
        }
    }
}

extern int g_Unknownbf6ef0;                                  // 0xbf6ef0 (hud.cpp): the frame of the last update
extern "C" void UpdateMarks(int dt);                         // 0x51e030 (ocean.cpp, render.h)
// The sectors of the hits for the HUD: 12 sectors around the player, of
// the hits of kind 0 and of kind 1.
char g_HitSectors[2][12];                                    // 0xbf6920

// 0x50a9d0: counts down the hits and marks the sectors that they come
// from (and the four sides). A retail bug: a hit of kind 0xff marks the
// sectors from the index of the hit to 11 with the index of the loop of
// the hits, thus the loop skips the hits after it.
void UpdateHudHits(int frame)
{
    HUDHIT *h;
    OBJECT *view;
    unsigned dir;
    int dt, i;

    if (g_Unknownbf6ef0 == frame)
        return;
    dt = frame - g_Unknownbf6ef0;
    memset(g_HitSectors[0], 0, sizeof(g_HitSectors[0]));
    memset(g_HitSectors[1], 0, sizeof(g_HitSectors[1]));
    view = g_MapObj;
    g_Unknownbf6ef0 = frame;
    h = (HUDHIT *)g_Unknownbf5d20;
    for (i = 0; i < 128; i++, h++) {
        if (h->time) {
            if (h->time > dt) {
                dir = (int)(atan2((double)(h->pos.x - view->place.pos.x), (double)(view->place.pos.y - h->pos.y)) * 683565275.5764316) - view->place.angle.x - 0xaaaa800;
                h->time -= dt;
                if (h->arg == 0)
                    g_HitSectors[0][(dir >> 16) * 12 >> 16] |= 1;
                else if (h->arg == 1)
                    g_HitSectors[1][(dir >> 16) * 12 >> 16] |= 1;
                else if (h->arg == 0xff) {
                    for (; i < 12; i++)
                        g_HitSectors[0][i] |= 1;
                }
            } else
                h->time = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        if (g_HitSides[i]) {
            if (g_HitSides[i] > dt)
                g_HitSides[i] -= dt;
            else
                g_HitSides[i] = 0;
        }
    }
    UpdateMarks(dt);
}

extern OBJECT *g_CounterObj;                                 // 0x7c7204: what the player takes over
extern int g_ChatColor;                                      // 0x9f3668 (gameloop.cpp)
extern "C" {
WEAPON *VehicleWeapon(OBJECT *obj);                          // 0x4d47b0 (arty.cpp)
int Visible(OBJECT *a, OBJECT *b, VECTOR *p, VECTOR *q, int h); // 0x4c3e30 (scan.cpp)
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160 (fixmath.cpp)
}
extern "C" char g_Camera[];                                  // 0x715930 (render.cpp)
#define g_ViewMatrix (*(MATRIX *)(g_Camera + 0xbc))          // 0x7159ec
#define OBJDEFFN(def, off) (*(void (**)(OBJECT *))((char *)(def) + (off)))
#define WEAPONTITLE(def) (*(char **)((char *)(def) + 0x284))

// The length of a vector (fild, fsqrt, fistp; script.h's Length3).
inline int HudLength3(int x, int y, int z)
{
    __asm {
        fild x
        fmul st, st(0)
        fild y
        fmul st, st(0)
        fild z
        fmul st, st(0)
        faddp st(1), st
        faddp st(1), st
        fsqrt
        fistp x
    }
    return x;
}

// 0x50b050: the labels of the user points of the objects near g_MapObj
// ("sit": attach, "control", "USEGUN": the name of the weapon) that it can
// see, closer than 8 m (in the chat colour closer than 5 m). near: the
// code is retail's; the stack slots of the locals are in another order
// (for example obj: ours -0x34, retail -0x30; the VECTOR pos at
// ours -0x30 is at retail's -0x28). Retail's slots from -0x4 down:
// color, text, model, pt, list and i, j, pos, dz, obj, dy, size, v, m.
// The order of the declarations does not change our slots (tried: that
// order, and two others). Ours from -0x4 down: color, text, pt, model,
// i, j, list, size, pos, obj, dz, v, dy, m. Wave 6, without result (same
// slots): the names v1..ve in retail's order, the locals of the inner
// loop declared in its block, pt->name without the local. Changes of the
// use counts change the order but also the code (obj->model in the
// PartPointMatrix call, v.x and v.y without x and y, a list pointer that
// steps).
void DrawUserPointLabels(void)
{
    int color;
    char *text;
    char *name;
    USERPOINT *pt;
    OBJECT **list;
    int n;
    int j;
    VECTOR pos;
    int dz;
    MODEL *model;
    int dy;
    int size[2];
    VECTOR v;
    MATRIX m;
    OBJECT *obj;
    WEAPON *w;
    int i;
    int dx;
    int dist;
    int x, y;

    n = OBJ_FIELD(g_MapObj, int, 0x220);
    list = OBJ_FIELD(g_MapObj, OBJECT **, 0x21c);
    if (!n)
        return;
    if (g_MapObj->attached && g_MapObj->attached->def && (g_MapObj->attached->def->flags & 0x20))
        return;
    for (i = 0; i < n; i++) {
        obj = list[i];
        if (!obj->def || !obj->model)
            continue;
        if ((obj->def->flags & 0x20) && obj->unknown134)
            continue;
        if ((obj->def->flags & 0x40) && obj->unknown134)
            continue;
        if (obj->flags & 4)
            continue;
        if (OBJDEFFN(obj->def, 0x118))
            OBJDEFFN(obj->def, 0x118)(obj);
        UpdateObjMatrix(obj);
        model = obj->model;
        pt = model->points;
        for (j = 0; j < model->numpoints; j++, pt++) {
            name = pt->name;
            if (!_stricmp(name, "sit")) {
                text = "attach";
            } else if (!_stricmp(name, "control")) {
                text = "control";
            } else if (!_stricmp(name, "USEGUN")) {
                w = VehicleWeapon(obj);
                if (w)
                    text = WEAPONTITLE(w->def);
                else
                    text = "UseGun";
            } else {
                continue;
            }
            if (!text)
                continue;
            PartPointMatrix(&m, OBJMATRIX(obj), obj, (struct PARTPOINT *)pt, (struct GMODELINST *)model);
            pos.x = m.m[3];
            pos.y = m.m[7];
            pos.z = m.m[11] + 0x3000;
            dz = m.m[11] - g_MapObj->pos.z;
            dy = m.m[7] - g_MapObj->pos.y;
            dx = m.m[3] - g_MapObj->pos.x;
            dist = HudLength3(dx, dy, dz);
            if (dist >= 0x80000)
                continue;
            if (!Visible(obj, obj->carrier ? obj->carrier : g_MapObj, &g_MapObj->pos, &pos, 0))
                continue;
            TransformPoint(&g_ViewMatrix, &pos, &v);
            color = g_ReportColor2;
            if (dist < 0x50000)
                color = g_ChatColor;
            if (HudProject(&v))
                continue;
            x = v.x;
            y = v.y;
            TextSize(text, &g_SmallFont, &size[0], &size[1]);
            DrawFrame(&g_Viewport, x - size[0] / 2, y - 2, x + size[0] / 2 + 5, y + size[1] + 1, 0, color);
            DrawFontText2(&g_SmallFont, x, y, text, color, 1);
        }
    }
}

extern int g_CounterState;                                   // 0x7c720c
extern int g_CounterTime2;                                   // 0x7c7214
extern int g_CounterTime3;                                   // 0x7c7218
extern "C" char *MenuTextDefault(char *section, char *key, char *def); // 0x4b4e10 (gameloop.cpp)
extern "C" void DrawProgressBar(int x1, int y1, int x2, int y2, DWORD c1, DWORD c2, float frac, int vertical); // 0x50b390

// 0x50b390: a bar in the box x1, y1 .. x2, y2: the frame in c2, a black
// inside and the part frac of it in c1 (from the left, or from the centre
// when centred).
void DrawProgressBar(int x1, int y1, int x2, int y2, DWORD c1, DWORD c2, float frac, int centred)
{
    HUDVERT v[12];
    unsigned short idx[18] = {0, 1, 2, 1, 3, 2, 4, 5, 6, 5, 7, 6, 8, 9, 10, 9, 11, 10};
    int i;

    memset(v, 0, sizeof(v));
    for (i = 0; i < 12; i++) {
        v[i].z = 0.5f;
        v[i].rhw = 1.0f;
        v[i].specular = 0xff000000;
    }
    for (i = 0; i < 4; i++) {
        v[i].x = (float)((i & 1) ? x1 : x2);
        v[i].y = (float)((i & 2) ? y1 : y2);
        v[i].diffuse = c2;
    }
    for (i = 4; i < 8; i++) {
        v[i].x = (float)((i & 1) ? x1 + 1 : x2 - 1);
        v[i].y = (float)((i & 2) ? y1 + 1 : y2 - 1);
        v[i].diffuse = 0xff000000;
    }
    for (i = 8; i < 12; i++) {
        if (centred)
            v[i].x = ((i & 1) ? (x2 - x1 - 4) * frac * -0.5f : (x2 - x1 - 4) * frac * 0.5f) + (x2 + x1) / 2;
        else
            v[i].x = (i & 1) ? x1 + 2 : (x2 - x1 - 4) * frac + (x1 + 2);
        v[i].y = (float)((i & 2) ? y1 + 2 : y2 - 2);
        v[i].diffuse = c1;
    }
    Ghw_SelectMaterial(Ghw_GetMaterial(1), 0x700000);
    Ghw_DrawIndexed(D3DPT_TRIANGLELIST, (GVERTEX *)v, 12, idx, 18);
}

// 0x50b5c0: the bar of the take-over of an object and its text.
void DrawTakeOver(void)
{
    int bottom, left, right, top;
    char text[0x80];
    DWORD color;

    left = 16;
    top = 180;
    right = 200;
    bottom = 196;
    if (!g_CounterTime2)
        return;
    if (g_CounterState == 1)
        color = g_TeamColor;
    else if (g_CounterState == 2)
        color = g_ReportColor2;
    else
        color = g_HudColor;
    ViewPoint(&g_Viewport, &left, &top);
    ViewPoint(&g_Viewport, &right, &bottom);
    DrawProgressBar(left, top, right, bottom, color, color, (float)g_CounterTime3 / g_CounterTime2, 0);
    if (g_CounterObj->def->flags & 0x40000) {
        if (g_CounterObj->def->category == 5)
            sprintf(text, MenuTextDefault("Overlays", "STROVER_TAKINGOVERBLDPSP", "!Taking over building PSP"));
        else if (g_CounterObj->def->category == 1)
            sprintf(text, MenuTextDefault("Overlays", "STROVER_TAKINGOVERVEHPSP", "!Taking over vehicle PSP"));
        else
            sprintf(text, MenuTextDefault("Overlays", "STROVER_TAKINGOVERPSP", "!Taking over spawn point"));
    } else {
        if (g_CounterObj->def->category == 5)
            sprintf(text, MenuTextDefault("Overlays", "STROVER_TAKINGOVERBLD", "!Taking over building"));
        else if (g_CounterObj->def->category == 1)
            sprintf(text, MenuTextDefault("Overlays", "STROVER_TAKINGOVERVEH", "!Taking over vehicle"));
        else
            sprintf(text, MenuTextDefault("Overlays", "STROVER_TAKINGOVEROBJ", "!Taking over object"));
    }
    DrawFontText(&g_SmallFont, left, bottom + 2, text, color, 1);
}

// 0x50ae90: the texture of the MFD screens (MFD1.PCX). A retail bug:
// when its sides are not powers of 2, the picture is not freed and the
// file source is not restored.
void LoadMfdTexture(void)
{
    int source = g_FileSource;
    IMAGEFILE pic;
    GTexture *tex;

    g_FileSource = 1;
    InitImage(&pic);
    if (LoadPicture(&pic, "MFD1.PCX")) {
        g_FileSource = source;
        return;
    }
    tex = Ghw_CreateTexture("MFD1.PCX", pic.data, pic.width, pic.height, 0, 0x40000);
    if (pic.width == (pic.width & ~(pic.width - 1)) && pic.height == (pic.height & ~(pic.height - 1))) {
        FreeImage(&pic);
        g_FileSource = source;
        g_MfdMat = Ghw_CreateMaterial(tex, 0x400450);
    }
}

int g_NumHudTargets;                                         // 0xbea81c

// 0x50af40: the target, or its new position. Retail bug: a new target goes
// to [count + 1], but the search looks at [0..count - 1] (docs/RETAIL_BUGS.md).
void AddHudTarget(OBJECT *obj)
{
    HUDTARGET *t;
    int i;

    if (g_NumHudTargets) {
        t = g_HudTargets;
        for (i = 0; i < g_NumHudTargets; t++, i++) {
            if (t->obj == obj) {
                t->pos = obj->pos;
                return;
            }
        }
    }
    if (g_NumHudTargets != 64) {
        t = &g_HudTargets[++g_NumHudTargets];
        t->obj = obj;
        t->pos = obj->pos;
    }
}

// 0x50b780: a frame around the box x0, y0 .. x1, y1 (a quad over the box,
// two red bars across it).
void DrawFrameBox(float x0, float y0, float x1, float y1, int flag, unsigned char alpha)
{
    HUDVERT v[12];
    unsigned short idx[18] = {0, 1, 2, 1, 3, 2, 4, 5, 6, 5, 7, 6, 8, 9, 10, 9, 11, 10};
    float w, h, cx, cy;
    int i;

    w = (x1 - x0) * 0.125f;
    h = (y1 - y0) * 0.125f;
    cx = (x0 + x1) * 0.5f;
    cy = (y0 + y1) * 0.5f;
    memset(v, 0, sizeof(v));
    for (i = 0; i < 12; i++) {
        v[i].z = 0.5f;
        v[i].rhw = 1.0f;
        v[i].specular = 0xff000000;
    }
    for (i = 0; i < 4; i++) {
        v[i].x = (i & 1) ? x0 : x1;
        v[i].y = (i & 2) ? y0 : y1;
        v[i].diffuse = (alpha << 24) + 0xffffff;
    }
    for (i = 4; i < 8; i++) {
        v[i].x = (i & 1) ? cx - w : cx + w;
        v[i].y = (i & 2) ? h + y0 : y1 - h;
        v[i].diffuse = (alpha << 24) + 0xff0000;
    }
    for (i = 8; i < 12; i++) {
        v[i].x = (i & 1) ? w + x0 : x1 - w;
        v[i].y = (i & 2) ? cy - h : cy + h;
        v[i].diffuse = (alpha << 24) + 0xff0000;
    }
    if (flag)
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x400000);
    else
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x700000);
    Ghw_DrawIndexed(D3DPT_TRIANGLELIST, (GVERTEX *)v, 12, idx, 18);
}
