// terrain.cpp -- the terrain map: the place of the map in the world, the
// points of the map (a table of 16 bytes each), the textures of the map,
// and the update functions of some objects of the map.
// Reconstructed for dfsrc from dfbhd.exe (0x46acb0..0x46e1a0). The name of
// the file is ours.

#define PARTICLE_API
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "world.h"
#include "glib.h"
#include "gamefont.h"

// The opening of a door (0x18 bytes).
struct DOORANIM {
    int state;                                  // +0x00, 1 opening, 2 open, 3 closing, 0 closed
    int pos;                                    // +0x04, 0..0x10000
    int speed;                                  // +0x08
    int unknown0c;                              // +0x0c
    OBJECT *obj;                                // +0x10
    int door;                                   // +0x14
};

// The clip rectangle of a view (VIEWPORT, vshaders.cpp; game.h has only
// its width).
struct MAPVIEW {
    int unknown00;                              // +0x00
    int unknown04;                              // +0x04
    int left;                                   // +0x08
    int top;                                    // +0x0c
    int right;                                  // +0x10
    int bottom;                                 // +0x14
};

// A circle that DrawViewCircle draws (0x18 bytes).
struct MAPCIRCLE {
    int x;                                      // +0x00
    int y;                                      // +0x04
    int unknown08;                              // +0x08
    int radius;                                 // +0x0c
    int color;                                  // +0x10
    int unknown14;                              // +0x14
};

// An area of the map that is drawn as a circle.
struct MAPAREA {
    int unknown00;                              // +0x00
    int radius;                                 // +0x04, 16.16
    int x;                                      // +0x08, 16.16
    int z;                                      // +0x0c, 16.16
};

// A sound that a dialog plays (0x20 bytes; dbf.cpp).
struct DLGSOUND {
    OBJECT *obj;                                // +0x00, that makes it
    int sound;                                  // +0x04
    VECTOR *pos;                                // +0x08
    int unknown0c;                              // +0x0c
    int channel;                                // +0x10
    int kind;                                   // +0x14
    int volume;                                 // +0x18, 16.16
    short unknown1c;                            // +0x1c
};

struct GAMEFONT;

extern "C" {
void DrawViewLine(MAPVIEW *view, int x1, int y1, int a1, int x2, int y2, int a2, int color); // 0x52d600
void DrawMenuText(MAPVIEW *view, int x, int y, int a, char *text, GAMEFONT *font, int color, int align); // 0x52de40

void DrawViewCircle(MAPVIEW *view, MAPCIRCLE *c);           // 0x52e0a0
void DrawFrame(MAPVIEW *v, int x1, int y1, int x2, int y2, int a, int color); // 0x52e2c0
void DrawDiamond(MAPVIEW *v, int x, int y, int a, int size, int color); // 0x52e4e0
void DrawOctagon(MAPVIEW *v, int x, int y, int a, int size, int color); // 0x52e580
void DrawTriangle(MAPVIEW *v, int x, int y, int a, int size, int color); // 0x52e6c0
void DrawPlus(MAPVIEW *v, int x, int y, int a, int size, int color); // 0x52e730
void DrawCross(MAPVIEW *v, int x, int y, int a, int size, int color); // 0x52e780
void DrawMapMark(MAPVIEW *v, OBJECT *obj, int shape, unsigned int flags, int color);
void DrawMap(MAPVIEW *v, int x, int z, int zoom, int x1, int y1, int x2, int y2, int grid,
             int unused, int big, unsigned int flags);
void ViewPoint(MAPVIEW *view, int *x, int *y);               // 0x52ced0 (vshaders.cpp)
void DrawViewLineB(MAPVIEW *view, int x1, int y1, int a1, int x2, int y2, int a2, int color); // 0x52cf50
void ResetViewClip(MAPVIEW *view);                           // 0x52e250 (vshaders.cpp)
void SetViewClip(MAPVIEW *view, int x0, int y0, int x1, int y1); // 0x52e290
void DrawTextAt2(GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6c50

void DrawGridLineX(MAPVIEW *v, int y1, int y2, int x, char *label);
void DrawGridLineZ(MAPVIEW *v, int x1, int x2, int z, char *label);
void DrawMapLine(MAPVIEW *v, MAPAREA *a, MAPAREA *b, int flags);
void DrawMapArea(MAPVIEW *v, MAPAREA *a);
char *MapGridName(int *pos);
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
void DrawDoor(GMODEL *model, int unused, OBJECT *obj);       // 0x48d7d0 (effects.cpp)
MATRIX *DoorMatrices(MODEL *model, OBJECT *obj);             // 0x48d920 (effects.cpp)

int NearestMapPoint(int x, int y);
void MapToWorld(int unused, int *x, int *z);
void FreeMapTexture(void);
void PlayAmbientSounds(OBJECT *obj);
void PlayDialog(DLGSOUND *sound);                            // 0x4bda00 (dbf.cpp)
void ServerDoorState(OBJECT *obj, int door);                  // 0x4afea0
void TurnToTarget(OBJECT *obj);
void ObjectEffects(OBJECT *obj, int event, int arg);         // 0x46c230
int GroundHeight(int x, int y);                              // 0x5409a0
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int scale);      // 0x55f260
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
void DeathEffectUpdate(OBJECT *obj, int event, int arg);

void FloatOnCarrier(OBJECT *obj);
void RideCarrier(OBJECT *obj);
void RideCarrier2(OBJECT *obj);
void FallObject(OBJECT *obj);                                // 0x473490 (bms.cpp)
void LiftUpdate(OBJECT *obj, int event, int arg);
void SinkObject(OBJECT *obj);
void DoorModelFns(OBJECT *obj);
void UpdateDoorAnim(DOORANIM *d);
void Unknown46d670(OBJECT *obj);
void GullFly(OBJECT *obj);
void PrnhMove(OBJECT *obj);
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750
int PlaySound3(int soundset, VECTOR *pos, OBJECT *obj);     // 0x4be5d0 (dbf.cpp)
float SetFadeRegs(OBJECT *obj);                              // 0x521ad0
void Destroyed(OBJECT *obj, int how);                        // 0x4a58e0 (srvgame.cpp)
int SpawnPointEffects(OBJECT *obj, MODEL *model, char *point, char *name); // 0x55ced0 (ptlfiles.cpp)
void AddHole(void *list, VECTOR *pos, OBJECT *obj, int a, int b, int c, int d, int e); // 0x492c50 (glass.cpp)
}
extern int g_Multiplayer;                                    // 0x9f2188
struct SKYINFO;
extern "C++" SKYINFO g_Sky;                                  // 0xb63320 (sky.h)
#define g_Waterb63374 (*(int *)((char *)&g_Sky + 0x54)) // 0xb63374, g_Sky.water, the height of the water
extern OBJECT *g_Objects;                                    // 0x715900
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern OBJECT *g_PathObjects;                                // 0x71590c (items.cpp)
extern OBJECT *g_ObjectsEnd;                                 // 0x715910
extern int g_NumPathObjects;                                 // 0x70ddd8
extern int g_NumObjectsB;                                    // 0x70dddc
extern int g_GameType;                                       // 0x9f21a4
extern PLAYERSTATE g_PlayerState;                            // 0x96c290 (player.cpp)
// The marks of the map (ocean.cpp: MARK, 0x2c bytes each); this file reads
// the marks from the second on as MAPMARKs.
struct MARK { char bytes[0x2c]; };
extern "C++" MARK g_Marks[0x200];                            // (its file)
#define g_MapMarks ((struct MAPMARK *)((char *)&g_Marks + 0x2c)) // 0xd06924
extern int g_ChatColor;                                      // 0x9f3668
extern int g_TeamColor;                                      // 0x9f366c
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8 (neticon.cpp)
#define g_Time7c72c8 (*(unsigned int *)((char *)&g_Clock + 0x10)) // 0x7c72c8
struct AMMODEF;
extern AMMODEF *g_KzOrganicBlast;                            // 0xa0534c (weapon.cpp)
#define g_DestroyList1 ((void *)g_KzOrganicBlast)
struct AMMODEF;
extern AMMODEF *g_KzMItemBlast;                              // 0xa11490 (weapon.cpp)
extern int g_Unknowna0224c;                                  // 0xa0224c

// An effect of a definition that starts when the object is damaged
// (OBJDEF+0x3a4, five of 0x38 bytes).
struct DAMAGEFX {
    char on;                                    // +0x00
    char name[0x20];                            // +0x01, the effect
    char point[0x34 - 0x21];                    // +0x21, the user points of the model
    float level;                                // +0x34, it starts below this fade
};

extern int g_Replay;                                         // 0x9f2190
extern int g_a021e0;                                         // 0xa021e0, a sound set (dbf.cpp; not defined yet)
extern int g_ReportColor;                                    // 0x9f3660 (pilot.h)
extern int g_ShadowColor;                                    // 0x9f3664
extern int g_ReportColor2;                                   // 0x9f3674 (clientmsg.cpp)
extern int g_TextColor;                                      // 0x9f3690 (pilot.h)
extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (main.cpp)
#define g_SmallFont (g_GameFonts[1])                         // 0x95b9bc

// A text with a shadow: the shadow one pixel up and to the left.
inline void ShadowText(MAPVIEW *v, int x, int y, char *text, GAMEFONT *font, int color, int shadow, int align)
{
    DrawMenuText(v, x - 1, y - 1, 0, text, font, shadow, align);
    DrawMenuText(v, x, y, 0, text, font, color, align);
}

// The matrix of an object (OBJECT+0x88).
#define OBJMATRIX(obj) FIELD(obj, 0x88, MATRIX)

// v modulo n for a negative v (n - 1 - v is unsigned).
#define WRAP(v, n) if ((v) < 0) (v) += (unsigned)((n) - 1 - (v)) / (n) * (n)

// A point of the map (0x10 bytes).
struct MAPPOINT {
    int x;                                      // +0x00
    int y;                                      // +0x04
    int unknown08;                              // +0x08
    int id;                                     // +0x0c
};

int g_WorldX0;                                               // 0x95d5f8
int g_WorldZ0;                                               // 0x95d5fc
int g_MapX0;                                                 // 0x95d600
int g_MapZ0;                                                 // 0x95d604
int g_MapRange;                                              // 0x95d608, the half size of the map (16.16)
int g_MapScale;                                              // 0x95d60c
char g_GridName[16];                                         // 0x95d61c
GTexture *g_MapTexture;                                      // 0x95d614
GMaterial *g_MapMaterial;                                    // 0x95d62c
GMaterial *g_MapMaterial2;                                   // 0x95d618, the map of the permanent marks
MAPPOINT g_MapPoints[1024];                                  // 0x95d630
int g_NumMapPoints;                                          // 0x961630
int g_TerrainFlag;                                           // 0x961634 (main.cpp SetTerrainFlag)
int g_SelectedShape;                                         // 0x961638
int g_MapIconSize;                                           // 0x95d610

// A mark of the map that the command map adds (0x2c bytes, 510 at
// 0xd06924): the number of its object (-1: none), its color, its shape and
// its flags (2: it blinks).
struct MAPMARK {
    int obj;                                    // +0x00
    char unknown04[0x1c - 0x04];
    int color;                                  // +0x1c
    unsigned char shape;                        // +0x20
    unsigned char flags;                        // +0x21
    char unknown22[0x2c - 0x22];
};

// 0x46acb0: the map in the view v from (x1, y1) to (x2, y2) about the
// world point (x, z) at the zoom zoom: its texture, the grid with its names
// (grid), the marks, the objects of the paths, the bases of the player, the
// player and his flag, the zones and the flags of the games of the types
// 3, 4, 7 and 8, the selected object; the north arrow (grid). big draws the
// marks twice as large; flags (with 0x8000; else 0x1f) selects what is
// drawn (see DrawMapMark).
// near: ours is 200 bytes smaller (the tests of the blink of the selected
// object are shared).
void DrawMap(MAPVIEW *v, int x, int z, int zoom, int x1, int y1, int x2, int y2, int grid,
             int unused, int big, unsigned int flags)
{
    int w;
    int ax;
    int ay;
    int bx;
    int by;
    int cx;
    int cy;
    int dx;
    int dy;
    int scale;
    int range;
    float hw;
    float hh;
    float u;
    float t;
    unsigned int fl;
    unsigned int f2;
    int color;
    int gx;
    int gy;
    int i;
    int c;
    int pos;
    OBJECT *o;
    OBJECT *prev;
    MAPMARK *m;
    char name[0x10];
    float uv[4];
    float rect[4];

    w = v->unknown00;
    ax = x1;
    ay = y1;
    bx = x2;
    by = y2;
    cx = x1;
    cy = y1;
    dx = x2;
    dy = y2;
    fl = flags;
    if (!(flags & 0x8000))
        fl = 0x1f;
    g_NumMapPoints = 0;
    ViewPoint(v, &ax, &ay);
    ViewPoint(v, &bx, &by);
    ViewPoint(v, &cx, &cy);
    ViewPoint(v, &dx, &dy);
    scale = (zoom << 10) / w;
    range = ((dx - cx >> 1) + 1) * scale;
    hw = (float)(dx - cx) * (float)scale * 7.4505806e-09f;
    hh = (float)(dy - cy) * (float)scale * 7.4505806e-09f;
    Ghw_SelectMaterial(g_PlayerState.cmapperm ? g_MapMaterial2 : g_MapMaterial, 0x300000);
    Ghw_SetColor(GColor(0xff7f7f7f));
    u = (float)(x & 0x3ffffff) * 1.4901161e-08f;
    t = (float)(-z & 0x3ffffff) * 1.4901161e-08f;
    uv[0] = u - hw;
    uv[1] = t - hh;
    uv[2] = u + hw;
    uv[3] = t + hh;
    rect[0] = (float)cx;
    rect[1] = (float)cy;
    rect[2] = (float)dx;
    rect[3] = (float)dy;
    Ghw_DrawRect(uv, rect);
    SetViewClip(v, cx, cy, dx, dy);
    g_WorldX0 = x;
    g_WorldZ0 = z;
    g_MapZ0 = dy + cy >> 1;
    g_MapX0 = dx + cx >> 1;
    g_MapIconSize = w * 5 / 1024;
    if (big)
        g_MapIconSize <<= 1;
    g_MapScale = scale;
    g_MapRange = range;
    if (grid) {
        gx = (g_PlayerState.player->pos.x >> 16) / 100;
        gy = (g_PlayerState.player->pos.y >> 16) / 100;
        pos = (gx * 5 - 120) * 0x140000;
        for (i = gx - 14; i - gx - 10 < 0x18; i++) {
            c = i;
            WRAP(c, 0x2be);
            if (c < 26)
                sprintf(name, "%c", c + 'A');
            else
                sprintf(name, "%c%c", c / 26 + '@', c % 26 + 'A');
            DrawGridLineX(v, cy, dy, pos, name);
            pos += 0x640000;
        }
        pos = (gy * 5 - 100) * 0x140000;
        for (i = 40; i; i--) {
            c = pos;
            WRAP(c, 0x27100000);
            c = 10 - c / 0x640000;
            WRAP(c, 100);
            sprintf(name, "%d", c);
            DrawGridLineZ(v, cx, dx, pos, name);
            pos += 0x640000;
        }
    }
    for (m = g_MapMarks; m < g_MapMarks + 510; m++) {
        if (m->obj == -1)
            continue;
        if (!(m->flags & 2)) {
            color = m->color;
            f2 = fl;
        } else {
            if (!(g_Time7c72c8 & 0x10))
                continue;
            color = 0xffffff00;
            f2 = fl | 0x100;
        }
        DrawMapMark(v, &g_Objects[m->obj], m->shape, f2, color);
    }
    o = g_PathObjects;
    for (i = 0; i < g_NumPathObjects; i++, o++) {
        if (o->used && FIELD(o, 0xe6, short) && (o != (OBJECT *)g_PlayerState.unknown240 || (g_Time7c72c8 & 0x10)))
            DrawMapMark(v, o, FIELD(o, 0xe6, short), fl, 0);
    }
    if (fl & 8) {
        for (i = 0; i < g_PlayerState.unknown23c; i++) {
            o = g_PlayerState.objects[i];
            if (o && o->def) {
                if (!(o->def->flags & 0x8000)) {
                    if (&g_PlayerState.objects[i] > &g_PlayerState.objects[0] && g_GameType == 2)
                        DrawMapLine(v, (MAPAREA *)o, (MAPAREA *)prev, fl);
                } else if (o->health > 0) {
                    switch (o->side) {
                    case 0:
                        color = 0xff00ff00;
                        break;
                    case 1:
                        color = 0xff00afff;
                        break;
                    case 2:
                        color = 0xffff0000;
                        break;
                    case 3:
                        color = 0xffffff00;
                        break;
                    case 4:
                        color = 0xffff027f;
                        break;
                    default:
                        color = 0xffff8000;
                        break;
                    }
                    if (o == (OBJECT *)g_PlayerState.unknown240) {
                        if (g_Time7c72c8 & 0x10)
                            DrawMapMark(v, o, 6, fl | 0x100, color);
                    } else
                        DrawMapMark(v, o, 6, fl | 0x100, color);
                }
            }
            prev = o;
        }
    }
    o = g_ObjectsEnd;
    for (i = 128; i; i--, o++) {
        if (o->used && FIELD(o, 0xe6, short) && (o != (OBJECT *)g_PlayerState.unknown240 || (g_Time7c72c8 & 0x10)))
            DrawMapMark(v, o, FIELD(o, 0xe6, short), fl, 0);
    }
    DrawMapMark(v, g_PlayerState.player, 5, fl, 0);
    if (g_PlayerState.player && (o = FIELD(g_PlayerState.player, 0x174, OBJECT *)) != 0 && o->def) {
        c = o->def->kind;
        if (c == 0xfff)
            color = 0xff00ff00;
        else if (c == 0xffd)
            color = 0xffff0000;
        else if (c == 0xffb)
            color = 0xff00afff;
        else
            goto modes;
        DrawMapMark(v, g_PlayerState.player, 8, fl | 0x100, color);
    }
modes:
    if (g_Multiplayer) {
        switch (g_GameType) {
        case 3:
        case 4:
            o = g_PathObjects;
            for (i = 0; i < g_NumPathObjects; i++, o++)
                if (o->used && o->def->kind == 0x1776)
                    DrawMapArea(v, (MAPAREA *)o);
            break;
        case 7:
        case 8:
            o = g_ObjectsB;
            for (i = 0; i < g_NumObjectsB; i++, o++) {
                if (!o->used || (o->flags & 2))
                    continue;
                c = o->def->kind;
                if (c == 0x1002 || c == 0x1004 || c == 0x1006 || c == 0x1007) {
                    if (o != (OBJECT *)g_PlayerState.unknown240 || (g_Time7c72c8 & 0x10))
                        DrawMapMark(v, o, 1, fl, 0);
                } else if ((c == 0xffb || c == 0xffd || c == 0xfff)
                           && (o != (OBJECT *)g_PlayerState.unknown240 || (g_Time7c72c8 & 0x10)))
                    DrawMapMark(v, o, 8, fl, 0);
            }
            break;
        }
    }
    if ((fl & 0x4000) && g_TerrainFlag
        && (!(((OBJECT *)g_TerrainFlag)->flags & 1) || ((OBJECT *)g_TerrainFlag)->side == g_PlayerState.player->side))
        DrawMapMark(v, (OBJECT *)g_TerrainFlag, g_SelectedShape, fl, 0);
    ResetViewClip(v);
    if (grid) {
        DrawViewLineB(v, x2 - 0x32, y1 + 0x14, 0, x2 - 0x32, y1 + 0x46, 0, g_TextColor);
        DrawViewLineB(v, x2 - 0x32, y1 + 0x14, 0, x2 - 0x28, y1 + 0x28, 0, g_TextColor);
        DrawViewLineB(v, x2 - 0x32, y1 + 0x14, 0, x2 - 0x3c, y1 + 0x28, 0, g_TextColor);
        DrawTextAt2(&g_SmallFont, x2 - 0x46, y1 + 0x14, "N", g_TextColor, 1);
    }
}

// 0x46b5c0: the line of the grid of the map at the world x (from y1 to
// y2 in the view), and the label of the next line (50 m on) at its top.
void DrawGridLineX(MAPVIEW *v, int y1, int y2, int x, char *label)
{
    int mx;

    x -= g_WorldX0;
    if (abs(x) <= g_MapRange) {
        mx = (FixedDiv(x, g_MapScale) >> 16) + g_MapX0;
        DrawViewLine(v, mx, y1, 0, mx, y2, 0, g_TextColor);
        x += 0x320000;
        if (abs(x) <= g_MapRange) {
            mx = (FixedDiv(x, g_MapScale) >> 16) + g_MapX0;
            if (label && mx - 16 >= v->left && mx + 16 <= v->right)
                ShadowText(v, mx, y1 + 1, label, &g_SmallFont, g_ReportColor, g_ShadowColor, 2);
        }
    }
}

// 0x46b6d0: the line of the grid of the map at the world z (from x1 to
// x2 in the view), and the label of the next line at its left.
void DrawGridLineZ(MAPVIEW *v, int x1, int x2, int z, char *label)
{
    int my;

    z -= g_WorldZ0;
    if (abs(z) <= g_MapRange) {
        my = g_MapZ0 - (FixedDiv(z, g_MapScale) >> 16);
        DrawViewLine(v, x1, my, 0, x2, my, 0, g_TextColor);
        z += 0x320000;
        if (abs(z) <= g_MapRange) {
            my = g_MapZ0 - (FixedDiv(z, g_MapScale) >> 16) - 5;
            if (label && my >= v->top && my + 10 <= v->bottom)
                ShadowText(v, x1 + 2, my + 1, label, &g_SmallFont, g_ReportColor, g_ShadowColor, 0);
        }
    }
}

// 0x46bf60: the circle of an area on the map. The radius is in a local
// before the zeros (thus v is loaded after them).
void DrawMapArea(MAPVIEW *v, MAPAREA *a)
{
    int dz;
    int color;
    int dx;
    int x;
    int y;
    MAPCIRCLE c;
    int r;

    if (a) {
        color = g_ReportColor2;
        dx = a->x - g_WorldX0;
        dz = a->z - g_WorldZ0;
        if (abs(dx) <= g_MapRange && abs(dz) <= g_MapRange) {
            x = FixedDiv(dx, g_MapScale);
            y = FixedDiv(dz, g_MapScale);
            x = (x >> 16) + g_MapX0;
            y = g_MapZ0 - (y >> 16);
            r = FixedDiv(a->radius, g_MapScale) >> 16;
            c.unknown14 = 0;
            c.unknown08 = 0;
            c.radius = r;
            c.color = color;
            c.x = x;
            c.y = y;
            DrawViewCircle(v, &c);
        }
    }
}

// 0x46b7e0: a line on the map from a to b; with the flag 0x1000 it has a
// dark outline.
void DrawMapLine(MAPVIEW *v, MAPAREA *a, MAPAREA *b, int flags)
{
    int dz;
    int dx;
    int x1;
    int y1;
    int x2;
    int y2;

    dx = a->x - g_WorldX0;
    dz = a->z - g_WorldZ0;
    x1 = FixedDiv(dx, g_MapScale);
    y1 = FixedDiv(dz, g_MapScale);
    x1 = (x1 >> 16) + g_MapX0;
    y1 = g_MapZ0 - (y1 >> 16);
    dx = b->x - g_WorldX0;
    dz = b->z - g_WorldZ0;
    x2 = FixedDiv(dx, g_MapScale);
    y2 = FixedDiv(dz, g_MapScale);
    x2 = (x2 >> 16) + g_MapX0;
    y2 = g_MapZ0 - (y2 >> 16);
    if (flags & 0x1000) {
        DrawViewLine(v, x1 - 1, y1, 0, x2 - 1, y2, 0, 0x10101);
        DrawViewLine(v, x1 + 1, y1, 0, x2 + 1, y2, 0, 0x10101);
        DrawViewLine(v, x1, y1 - 1, 0, x2, y2 - 1, 0, 0x10101);
        DrawViewLine(v, x1, y1 + 1, 0, x2, y2 + 1, 0, 0x10101);
    }
    DrawViewLine(v, x1, y1, 0, x2, y2, 0, g_TextColor);
}

// 0x46b950: the id of the point of the map that is nearest to (x, y)
// (nearer than 1000 squared), or 0.
int NearestMapPoint(int x, int y)
{
    int best;
    int id;
    int d;
    int dx;
    int dy;
    int i;

    best = 1000;
    id = 0;
    d = 0;
    for (i = 0; i < g_NumMapPoints; i++) {
        dx = abs(g_MapPoints[i].x - x);
        dy = abs(g_MapPoints[i].y - y);
        d = dy * dy + dx * dx;
        if (d < best) {
            best = d;
            id = g_MapPoints[i].id;
        }
    }
    return id;
}

// 0x46b9c0: the mark of obj on the map in the view v (shape: 1..8, a
// circle, a diamond, a plus, an arrow, a frame, a ring and a cross, a
// triangle) in the color of its side (unless the flag 0x100), with a dark
// edge (the flag 0x1000 draws it) and its name (0x20). The flags select
// the kinds of objects that are shown (1 static things, 2 vehicles, 8
// buildings and guns, 0x10 flags, 4 the players). The point goes into the
// list of the points of the map. The selected object (g_TerrainFlag)
// blinks with the flag 0x4000.
// near: our compiler joins the tests of the kinds that test the same flag.
void DrawMapMark(MAPVIEW *v, OBJECT *obj, int shape, unsigned int flags, int color)
{
    int s;
    int kind;
    int dx;
    int dy;
    int mx;
    int my;
    int i;
    int x;
    int y;
    int c;
    int named;
    int sn;
    int cs;
    MAPCIRCLE circle;

    s = shape;
    if (!obj)
        return;
    if (obj == (OBJECT *)g_PlayerState.unknown240 && !(g_Time7c72c8 & 0x10))
        return;
    if (!obj->def)
        return;
    kind = obj->def->category;
    if (kind == 5 && !(flags & 1))
        return;
    if (kind == 2 && !(flags & 1))
        return;
    if (kind == 1 && !(flags & 2))
        return;
    if (kind == 7 && !(flags & 8))
        return;
    kind = obj->def->kind;
    if (kind == 0x1775 && !(flags & 8))
        return;
    if (kind == 0x178a && !(flags & 8))
        return;
    if (kind == 0x178b && !(flags & 8))
        return;
    if (kind == 0x178c && !(flags & 8))
        return;
    if (kind == 0x17c9 && !(flags & 8))
        return;
    if (kind == 0x17cc && !(flags & 8))
        return;
    if (kind == 0x17cd && !(flags & 8))
        return;
    if (kind == 0xffb && !(flags & 0x10))
        return;
    if (kind == 0xffd && !(flags & 0x10))
        return;
    if (kind == 0xfff && !(flags & 0x10))
        return;
    if ((int)(obj - g_Objects) < 256 && !(flags & 4))
        return;
    if (obj == (OBJECT *)g_TerrainFlag)
        g_SelectedShape = shape;
    if (!(flags & 0x100)) {
        if (obj->def->category == 3) {
            if (obj->side == g_PlayerState.player->side) {
                if (obj == g_PlayerState.player)
                    color = 0xffff8000;
                else
                    color = g_ChatColor;
            } else
                color = g_ReportColor2;
        } else {
            switch (obj->side) {
            case 0:
                color = g_ChatColor;
                break;
            case 1:
                color = g_TeamColor;
                break;
            case 2:
                color = g_ReportColor2;
                break;
            case 3:
                color = 0xffffff00;
                break;
            case 4:
                color = 0xffff027f;
                break;
            }
        }
    }
    dx = obj->pos.x - g_WorldX0;
    dy = obj->pos.y - g_WorldZ0;
    if (abs(dx) > (g_MapRange >> 2) + g_MapRange || abs(dy) > g_MapRange)
        return;
    my = g_MapZ0 - (FixedDiv(dy, g_MapScale) >> 16);
    mx = (FixedDiv(dx, g_MapScale) >> 16) + g_MapX0;
    if (mx < v->left - 0x28 || mx > v->right + 8 || my < v->top - 8 || my > v->bottom + 8)
        return;
    if (g_NumMapPoints < 1024) {
        g_MapPoints[g_NumMapPoints].x = mx;
        g_MapPoints[g_NumMapPoints].y = my;
        g_MapPoints[g_NumMapPoints].unknown08 = shape;
        g_MapPoints[g_NumMapPoints].id = (int)obj;
        g_NumMapPoints++;
    }
    i = 4;
    if (flags & 0x1000)
        i = 0;
    s--;
    named = flags & 0x20;
    for (; i <= 4; i++) {
        x = mx;
        y = my;
        if (i < 4) {
            if (i == 0)
                y = my - 1;
            else if (i == 1)
                x = mx + 1;
            else if (i == 2)
                y = my + 1;
            else if (i == 3)
                x = mx - 1;
            if (obj == (OBJECT *)g_TerrainFlag && (flags & 0x4000) && ((g_Time7c72c8 + 8) & 0x20))
                c = color >> 1 & 0x7f7f7f;
            else
                c = 0x10101;
        } else {
            c = color;
            if (obj == (OBJECT *)g_TerrainFlag && (flags & 0x4000) && ((g_Time7c72c8 + 8) & 0x20))
                c = color | 0x808080;
        }
        switch (s) {
        case 0:
            DrawOctagon(v, x, y, 0, g_MapIconSize, c);
            break;
        case 1:
            DrawOctagon(v, x, y, 0, g_MapIconSize, c);
            break;
        case 2:
            DrawDiamond(v, x, y, 0, g_MapIconSize, c);
            break;
        case 3:
            DrawPlus(v, x, y, 0, g_MapIconSize, c);
            break;
        case 4:
            if (!(obj->flags & 4)) {
                DrawOctagon(v, x, y, 0, g_MapIconSize, c);
                SinCos2(obj->yaw, &sn, &cs);
                DrawViewLine(v, x, y, 0, (g_MapIconSize * cs >> 21) + x, y - (g_MapIconSize * sn >> 21), 0, c);
            } else
                DrawCross(v, x, y, 0, g_MapIconSize, c);
            break;
        case 5:
            DrawFrame(v, x - g_MapIconSize, y - g_MapIconSize, g_MapIconSize + x, g_MapIconSize + y, 0, c);
            break;
        case 6:
            circle.x = x;
            circle.y = y;
            circle.unknown08 = 0;
            circle.radius = g_MapIconSize;
            circle.color = c;
            circle.unknown14 = 0;
            DrawViewCircle(v, &circle);
            DrawCross(v, x, y, 0, g_MapIconSize, c);
            break;
        case 7:
            DrawTriangle(v, x, y, 0, g_MapIconSize, c);
            break;
        }
        if (named && FIELD(obj, 0xc8, char))
            DrawMenuText(v, g_MapIconSize + x, y, 0, &FIELD(obj, 0xc8, char), &g_SmallFont, c, 0);
    }
}

// 0x46c050: the name of the square of the grid of the map at the world
// position pos (x, z): the column letters (A..Z, then AA..), then the row
// number (from 1 at the north edge; squares of 100 m).
char *MapGridName(int *pos)
{
    char row[4];
    int c;
    int r;
    char col[4];

    c = (pos[0] + 0x3e80000) >> 16;
    WRAP(c, 70200);
    c /= 100;
    WRAP(c, 702);
    if (c < 26)
        sprintf(col, "%c", c + 'A');
    else
        sprintf(col, "%c%c", c / 26 + '@', c % 26 + 'A');
    r = 0x3e80000 - pos[1];
    WRAP(r, 0x27100000);
    sprintf(row, "%d", r / 0x640000 + 1);
    sprintf(g_GridName, "%s%s", col, row);
    return g_GridName;
}

// 0x46c190: a position of the map to the world (16.16).
void MapToWorld(int unused, int *x, int *z)
{
    int dx;
    int dz;

    dx = *x - g_MapX0;
    dz = g_MapZ0 - *z;
    dx = FixedMul(dx, g_MapScale);
    dz = FixedMul(dz, g_MapScale);
    *x = (dx << 16) + g_WorldX0;
    *z = (dz << 16) + g_WorldZ0;
}

// 0x46c1f0: frees the material and the texture of the map.
void FreeMapTexture(void)
{
    if (g_MapMaterial) {
        Ghw_DestroyMaterial(g_MapMaterial);
        g_MapMaterial = 0;
    }
    if (g_MapTexture) {
        Ghw_DestroyTexture(g_MapTexture);
        g_MapTexture = 0;
    }
}

// 0x46c230: the effects of the damage of obj: with the flag 8, the fade
// of the damaged model (the server sends the destruction once; each
// effect of OBJDEF+0x3a4 once below its level; a static object at the
// full fade notifies the two lists once); without the flags 4 and 8, the
// effect "pfx0" of OBJDEF+0x4bd once and the ambient sounds.
// Retail bug: it tests obj for 0, then reads obj->flags anyway.
void ObjectEffects(OBJECT *obj, int event, int arg)
{
    MODEL *damaged = (MODEL *)obj->unknown2c;
    float fade;
    int i;
    DAMAGEFX *e;

    if (obj && (obj->flags & 8)) {
        fade = SetFadeRegs(obj);
        if (g_Multiplayer && g_Replay && !(FIELD(obj, 0x284, char) & 0x20)) {
            Destroyed(obj, 0);
            FIELD(obj, 0x284, char) |= 0x20;
        }
        if (damaged && fade < 1.0f) {
            for (i = 0; i < 5; i++) {
                e = &((DAMAGEFX *)((char *)obj->def + 0x3a4))[i];
                if (e->on && !(1 << i & FIELD(obj, 0x284, char)) && fade > e->level) {
                    SpawnPointEffects(obj, damaged, e->point, e->name);
                    FIELD(obj, 0x284, char) |= 1 << i;
                }
            }
        } else if (g_Replay && !(FIELD(obj, 0x284, char) & 0x80) && obj->def->category == 5) {
            FIELD(obj, 0x284, char) |= 0x80;
            AddHole(g_DestroyList1, &obj->pos, obj, 0, 0, 0, 0, 0);
            AddHole(g_KzMItemBlast, &obj->pos, obj, 0, 0, 0, 0, 0);
        }
    }
    if (!(obj->flags & 0xc)) {
        MODEL *model = obj->model;

        if (!(FIELD(obj, 0x284, char) & 0x40) && model && *((char *)obj->def + 0x4bd)) {
            SpawnPointEffects(obj, model, "pfx0", (char *)obj->def + 0x4bd);
            FIELD(obj, 0x284, char) |= 0x40;
        }
        if (g_Unknowna0224c)
            PlayAmbientSounds(obj);
    }
}

// 0x46c3d0: the seven ambient sounds of obj (OBJDEF+0x234) at its place
// moved by OBJECT+0x268.
void PlayAmbientSounds(OBJECT *obj)
{
    int kind;
    int i;
    VECTOR pos;
    DLGSOUND s;

    switch (obj->def->category) {
    case 2:
    case 5:
    case 6:
        kind = 0x1f;
        break;
    case 7:
        kind = 0x3e;
        break;
    case 4:
        kind = 0x48;
        break;
    case 1:
    case 3:
    case 8:
    case 9:
        kind = 10;
        break;
    default:
        kind = 10;
        break;
    }
    pos = obj->pos;
    pos.x += FIELD(obj, 0x268, int);
    pos.y += FIELD(obj, 0x26c, int);
    pos.z += FIELD(obj, 0x270, int);
    s.kind = kind;
    s.obj = obj;
    s.pos = &pos;
    s.unknown0c = 0;
    s.volume = 0x10000;
    s.unknown1c = -1;
    for (i = 0; i < 7; i++)
        if ((&obj->def->ambient)[i]) {
            s.sound = (&obj->def->ambient)[i];
            s.channel = i + 1;
            PlayDialog(&s);
        }
}

// 0x46c4b0: obj (a gun) turns to its target yaw (OBJECT+0x14c) and pitch
// (+0x19c); the speed of the yaw (+0x198) grows and falls by an eighth of
// the maximum (OBJDEF+0x794); +0x174 is the turn of this frame.
void TurnToTarget(OBJECT *obj)
{
    int yaw;
    int d;
    int ad;
    int max;
    int speed;
    int pitch;

    FIELD(obj, 0x174, int) = 0;
    yaw = obj->place.angle.x;
    if (yaw != FIELD(obj, 0x14c, int)) {
        speed = FIELD(obj, 0x198, int);
        d = (FIELD(obj, 0x14c, int) - yaw) >> 16;
        ad = abs(d);
        max = FIELD(obj->def, 0x794, int);
        if (ad > max * 8) {
            if (speed < max)
                FIELD(obj, 0x198, int) = speed + (max >> 3);
        } else if (speed > max >> 3)
            FIELD(obj, 0x198, int) = speed - (max >> 3);
        if (ad < speed)
            obj->place.angle.x = FIELD(obj, 0x14c, int);
        else {
            if (d > 0)
                obj->place.angle.x = yaw + (speed << 16);
            else {
                obj->place.angle.x = yaw - (speed << 16);
                speed = -speed;
            }
            FIELD(obj, 0x174, int) = speed << 16;
        }
    }
    pitch = obj->place.angle.y;
    if (pitch != FIELD(obj, 0x19c, int)) {
        max = FIELD(obj->def, 0x794, int);
        d = (FIELD(obj, 0x19c, int) - pitch) >> 16;
        if (abs(d) < max) {
            obj->place.angle.y = FIELD(obj, 0x19c, int);
            return;
        }
        if (d > 0)
            obj->place.angle.y = pitch + (max << 16);
        else
            obj->place.angle.y = pitch - (max << 16);
    }
}

// 0x46c5b0: the fall of a crane (objtype.cpp, C++ linkage there): it falls
// faster each frame to the ground (under its partner, by the box of the
// model of the partner); there it is dead and its update becomes
// ObjectEffects.
// The model is in a local and each abs reads m->mesh->parts (this gives
// the model in eax).
void CraneFall(OBJECT *obj, int event, int arg)
{
    int h;
    MODEL *m;

    h = GroundHeight(obj->pos.x, obj->pos.y);
    if (obj->partner) {
        m = obj->partner->model;
        h += abs(FIELD(m->mesh->parts, 0x50, int)) - abs(FIELD(m->mesh->parts, 0x54, int));
    }
    obj->vel.z -= 0x10000;
    obj->pos.z += obj->vel.z;
    if (obj->pos.z <= h) {
        obj->health = -1;
        obj->delay = 0;
        obj->func224 = ObjectEffects;
        FIELD(obj, 0x228, int) = 0;
        obj->pos.z = h;
    }
}

// 0x46c650: the death effect of obj (OBJDEF+0x2c4) rises along the z of
// its matrix (OBJECT+0x88, made once, scaled by OBJECT+0x12c or else
// OBJDEF+0x184) by 4 each frame from OBJECT+0x1e0 to OBJECT+0x1dc; then
// the update ends.
void DeathEffectUpdate(OBJECT *obj, int event, int arg)
{
    VECTOR v;

    if (!(obj->flags & 0x80000)) {
        if (obj->unknown12c)
            PlaceMatrixEx(&OBJMATRIX(obj), &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&OBJMATRIX(obj), &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&OBJMATRIX(obj), &obj->place);
        obj->flags |= 0x80000;
    }
    v.x = 0;
    v.y = 0;
    if (FIELD(obj, 0x1e0, unsigned int) < FIELD(obj, 0x1dc, unsigned int)) {
        v.z = FIELD(obj, 0x1e0, int);
        TransformPoint(&OBJMATRIX(obj), &v, &v);
        SpawnNamedEffect(obj, 0, OBJMATRIX(obj).m[3], OBJMATRIX(obj).m[7], OBJMATRIX(obj).m[11], obj->def->effect);
        FIELD(obj, 0x1e0, int) += 0x40000;
    } else {
        v.z = FIELD(obj, 0x1dc, int);
        SpawnNamedEffect(obj, 0, OBJMATRIX(obj).m[3], OBJMATRIX(obj).m[7], OBJMATRIX(obj).m[11], obj->def->effect);
        obj->func224 = 0;
        FIELD(obj, 0x228, int) = 0;
    }
}

#define RAD2ANGLE 683565275.57643158                // 0x611420, 2^31/pi

// The matrix of the place of obj, scaled by OBJECT+0x12c or else by
// OBJDEF+0x184.
inline void ObjectPlaceMatrix(MATRIX *m, OBJECT *obj)
{
    if (obj->unknown12c)
        PlaceMatrixEx(m, &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(m, &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(m, &obj->place);
}

// The length of (x, y) (16.16), rounded by the FPU.
inline int FixedLength2(int x, int y)
{
    int l = FixedMul(x, x) + FixedMul(y, y);

    __asm {
        fild l
        fsqrt
        fistp l
    }
    return l;
}

// 0x46c780: a part of an object that falls (a tree, a pole): it turns
// (OBJECT+0x1da: the flag 0xf0 turns it the other way, 2 stops the pitch)
// and moves with its speed to the ground, where it bounces once. Its
// length is the sum of the heights of its parts from +0x1db that are not
// gone. When its top hits the ground, it lies on the ground: its death
// effect (OBJDEF+0x2c4) starts along it and its update becomes
// DeathEffectUpdate.
// near: stack slots (retail keeps len in the slot of obj) and registers.
void PartUpdate(OBJECT *obj)
{
    int len;
    int landed;
    int i;
    int g;
    int z;
    int dx;
    int dy;
    int dz;
    int l;
    int fall;
    VECTOR tip;
    MATRIX m;

    landed = 0;
    len = 0;
    for (i = FIELD(obj, 0x1db, unsigned char); i < FIELD(obj->def, 0xcc, char); i++)
        if (!(obj->partmask & (1 << i)))
            len += FIELD(&obj->model->mesh->parts[i], 0x54, int) - FIELD(&obj->model->mesh->parts[i], 0x50, int);
    if (FIELD(obj, 0x1da, char) & 0xf0)
        obj->yaw -= 0x1000000;
    else
        obj->yaw += 0x1000000;
    if (!(FIELD(obj, 0x1da, char) & 2)) {
        if ((unsigned int)obj->pitch > 0x40000000)
            FIELD(obj, 0x1dc, int) -= 0x1000000;
        else
            FIELD(obj, 0x1dc, int) += 0x1000000;
        obj->pitch = FIELD(obj, 0x1e0, int) + FIELD(obj, 0x1dc, int) + obj->pitch;
    }
    if (FIELD(obj, 0x1da, char) & 3) {
        obj->vel.x >>= 1;
        obj->vel.y >>= 1;
        if (obj->vel.z < 0)
            obj->vel.z = 0;
    }
    g = GroundHeight(obj->pos.x, obj->pos.y) + 0x4000;
    z = obj->pos.z + obj->vel.z;
    if (z > g && obj->vel.z) {
        obj->pos.x += obj->vel.x;
        obj->pos.y += obj->vel.y;
        obj->pos.z = z;
        obj->vel.z -= 0x8000;
    } else {
        if (!FIELD(obj, 0x125, char)) {
            obj->vel.x >>= 2;
            obj->vel.y >>= 2;
            obj->vel.z = -obj->vel.z >> 3;
            FIELD(obj, 0x125, char) = 1;
        }
        landed = 1;
        obj->pos.z = g;
        if (!(FIELD(obj, 0x1da, char) & 1))
            SpawnNamedEffect(0, 0, obj->pos.x, obj->pos.y, g, obj->def->effect);
    }
    ObjectPlaceMatrix(&m, obj);
    tip.x = 0;
    tip.y = 0;
    tip.z = len;
    TransformPoint(&m, &tip, &tip);
    g = GroundHeight(tip.x, tip.y) + 0x4000;
    if (tip.z < g) {
        SpawnNamedEffect(0, 0, tip.x, tip.y, g, obj->def->effect);
        if (landed) {
            dx = tip.x - obj->pos.x;
            dy = tip.y - obj->pos.y;
            dz = g - obj->pos.z;
            l = FixedLength2(dx, dy);
            obj->pitch = 0x40000000 - (int)(atan2((double)dz, (double)(l << 8)) * RAD2ANGLE);
            obj->yaw = (int)(atan2((double)dy, (double)dx) * RAD2ANGLE);
            ObjectPlaceMatrix(&m, obj);
            tip.x = 0;
            tip.y = 0;
            tip.z = len;
            TransformPoint(&m, &tip, &tip);
        }
        fall = 1;
        FIELD(obj, 0x1dc, int) = 0;
        if (!FIELD(obj, 0x125, char)) {
            if (!landed) {
                obj->vel.x >>= 1;
                obj->vel.y >>= 1;
                obj->vel.z = -obj->vel.z >> 3;
                FIELD(obj, 0x1e0, int) = -FixedMul(FIELD(obj, 0x1e0, int), 0x3333);
                FIELD(obj, 0x125, char)++;
                fall = 0;
                goto flags;
            }
        } else if (!landed)
            goto flags;
        dx = tip.x - obj->pos.x;
        dy = tip.y - obj->pos.y;
        dz = g - obj->pos.z;
        l = FixedLength2(dx, dy);
        obj->yaw = (int)(atan2((double)dy, (double)dx) * RAD2ANGLE);
        obj->pitch = 0x40000000 - (int)(atan2((double)dz, (double)(l << 8)) * RAD2ANGLE);
        FIELD(obj, 0x1dc, int) = len;
        len >>= 1;
        FIELD(obj, 0x1e0, int) = len;
        ObjectPlaceMatrix(&m, obj);
        for (; len > 0; len -= 0x40000) {
            tip.x = 0;
            tip.y = 0;
            tip.z = len;
            TransformPoint(&m, &tip, &tip);
            SpawnNamedEffect(obj, 0, tip.x, tip.y, tip.z, obj->def->effect);
        }
        FIELD(obj, 0x228, int) = 0;
        obj->func224 = DeathEffectUpdate;
        return;
    }
    fall = 0;
flags:
    FIELD(obj, 0x1da, char) = fall * 2 + landed | FIELD(obj, 0x1da, char) & 0xfc;
}

// 0x46cc40: obj rests on the object that carries it (OBJECT+0x13c): it
// moves and turns with it (from the place of the carrier in the last
// frame, OBJECT+0x54). When the carrier sinks (its flag 4), obj falls.
// near: retail keeps rz in edi over the calls of SinCos2 (registers).
// Retail stores the first difference of each rotation (t) at once and
// uses its slot as the new rx. Tried: dx, dy, dz again for rx, ry, rz;
// new locals for each step of the first three rotations (smaller).
// Wave 5: retail has one more stack slot (0x34). It keeps products and
// adds them later (cy*ry goes to a slot, the sum with sy*rx is made in
// the second rotation; the difference of the second rotation is made
// after the three calls of SinCos2). rz is in edi (the register of dz) to
// the second rotation, then it is copied to a slot. Tried: an inline
// function for a rotation (reference and pointer parameters: 975, 973
// bytes), a new local for each result and no copies (940 bytes: VC6 then
// makes each sum at once), dz for the first rz with and without a copy
// (937, 940, 977 bytes).
void RideCarrier(OBJECT *obj)
{
    OBJECT *c;
    VECTOR *pos;
    int dx;
    int dy;
    int dz;
    int dyaw;
    int dpitch;
    int droll;
    int rx;
    int ry;
    int rz;
    int t;
    int sy;
    int cy;
    int sp;
    int cp;
    int sr;
    int cr;

    pos = &obj->pos;
    FIELD(obj, 0x54, PLACE) = *(PLACE *)pos;
    c = obj->carrier;
    if (c) {
        dyaw = c->yaw - FIELD(c, 0x60, int);
        dpitch = c->pitch - FIELD(c, 0x64, int);
        droll = c->roll - FIELD(c, 0x68, int);
        dx = c->pos.x - FIELD(c, 0x54, int);
        dy = c->pos.y - FIELD(c, 0x58, int);
        dz = c->pos.z - FIELD(c, 0x5c, int);
        if (dx || dy || dz) {
            pos->x += dx;
            obj->pos.y += dy;
            obj->pos.z += dz;
        }
        if (droll || dpitch || dyaw) {
            rx = ((pos->x - c->pos.x) << 8) + 0x7f;
            ry = ((obj->pos.y - c->pos.y) << 8) + 0x7f;
            rz = ((obj->pos.z - c->pos.z) << 8) + 0x7f;
            SinCos2(FIELD(c, 0x60, int), &sy, &cy);
            SinCos2(FIELD(c, 0x64, int), &sp, &cp);
            SinCos2(FIELD(c, 0x68, int), &sr, &cr);
            sy = -sy;
            sp = -sp;
            sr = -sr;
            t = FixedMul22(cy, rx) - FixedMul22(sy, ry);
            ry = FixedMul22(sy, rx) + FixedMul22(cy, ry);
            rx = t;
            t = FixedMul22(cp, rx) - FixedMul22(sp, rz);
            rz = FixedMul22(sp, rx) + FixedMul22(cp, rz);
            rx = t;
            t = FixedMul22(cr, ry) - FixedMul22(sr, rz);
            rz = FixedMul22(sr, ry) + FixedMul22(cr, rz);
            ry = t;
            SinCos2(c->roll, &sr, &cr);
            SinCos2(c->pitch, &sp, &cp);
            SinCos2(c->yaw, &sy, &cy);
            t = FixedMul22(cr, ry) - FixedMul22(sr, rz);
            rz = FixedMul22(sr, ry) + FixedMul22(cr, rz);
            ry = t;
            t = FixedMul22(cp, rx) - FixedMul22(sp, rz);
            rz = FixedMul22(sp, rx) + FixedMul22(cp, rz);
            rx = t;
            t = FixedMul22(cy, rx) - FixedMul22(sy, ry);
            ry = FixedMul22(sy, rx) + FixedMul22(cy, ry);
            rx = t;
            obj->pos.x = (rx >> 8) + c->pos.x;
            obj->pos.y = (ry >> 8) + c->pos.y;
            obj->pos.z = (rz >> 8) + c->pos.z;
            obj->yaw += dyaw;
            SinCos2(c->yaw - FIELD(obj, 0x60, int), &sy, &cy);
            obj->pitch += FixedMul22(cy, dpitch) - FixedMul22(sy, droll);
            obj->roll += FixedMul22(sy, dpitch) + FixedMul22(cy, droll);
        }
        if (c->flags & 4) {
            FIELD(obj, 0x125, char) = 1;
            obj->func224 = (OBJFN)FallObject;
            FIELD(obj, 0x228, int) = 0;
            obj->vel.z = -0x4000;
            obj->carrier = 0;
        }
    }
    if (obj->flags & 0x80000) {
        if (obj->unknown12c)
            PlaceMatrixEx(&OBJMATRIX(obj), &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&OBJMATRIX(obj), &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&OBJMATRIX(obj), &obj->place);
    }
    if (!(obj->flags & 0xc) && g_Unknowna0224c)
        PlayAmbientSounds(obj);
}

// 0x46d010: as RideCarrier, for an object whose matrix is made again only
// when it moves (the flag 0x80000 of OBJECT+0x20 is cleared).
// near: as RideCarrier (registers).
void RideCarrier2(OBJECT *obj)
{
    OBJECT *c;
    VECTOR *pos;
    int dx;
    int dy;
    int dz;
    int dyaw;
    int dpitch;
    int droll;
    int rx;
    int ry;
    int rz;
    int t;
    int sy;
    int cy;
    int sp;
    int cp;
    int sr;
    int cr;

    pos = &obj->pos;
    FIELD(obj, 0x54, PLACE) = *(PLACE *)pos;
    c = obj->carrier;
    if (c) {
        dyaw = c->yaw - FIELD(c, 0x60, int);
        dpitch = c->pitch - FIELD(c, 0x64, int);
        droll = c->roll - FIELD(c, 0x68, int);
        dx = c->pos.x - FIELD(c, 0x54, int);
        dy = c->pos.y - FIELD(c, 0x58, int);
        dz = c->pos.z - FIELD(c, 0x5c, int);
        if (dx || dy || dz) {
            pos->x += dx;
            obj->pos.y += dy;
            obj->pos.z += dz;
            obj->flags &= ~0x80000;
        }
        if (droll || dpitch || dyaw) {
            rx = ((pos->x - c->pos.x) << 8) + 0x7f;
            ry = ((obj->pos.y - c->pos.y) << 8) + 0x7f;
            rz = ((obj->pos.z - c->pos.z) << 8) + 0x7f;
            SinCos2(FIELD(c, 0x60, int), &sy, &cy);
            SinCos2(FIELD(c, 0x64, int), &sp, &cp);
            SinCos2(FIELD(c, 0x68, int), &sr, &cr);
            sy = -sy;
            sp = -sp;
            sr = -sr;
            t = FixedMul22(cy, rx) - FixedMul22(sy, ry);
            ry = FixedMul22(sy, rx) + FixedMul22(cy, ry);
            rx = t;
            t = FixedMul22(cp, rx) - FixedMul22(sp, rz);
            rz = FixedMul22(sp, rx) + FixedMul22(cp, rz);
            rx = t;
            t = FixedMul22(cr, ry) - FixedMul22(sr, rz);
            rz = FixedMul22(sr, ry) + FixedMul22(cr, rz);
            ry = t;
            SinCos2(c->roll, &sr, &cr);
            SinCos2(c->pitch, &sp, &cp);
            SinCos2(c->yaw, &sy, &cy);
            t = FixedMul22(cr, ry) - FixedMul22(sr, rz);
            rz = FixedMul22(sr, ry) + FixedMul22(cr, rz);
            ry = t;
            t = FixedMul22(cp, rx) - FixedMul22(sp, rz);
            rz = FixedMul22(sp, rx) + FixedMul22(cp, rz);
            rx = t;
            t = FixedMul22(cy, rx) - FixedMul22(sy, ry);
            ry = FixedMul22(sy, rx) + FixedMul22(cy, ry);
            rx = t;
            obj->pos.x = (rx >> 8) + c->pos.x;
            obj->pos.y = (ry >> 8) + c->pos.y;
            obj->pos.z = (rz >> 8) + c->pos.z;
            obj->yaw += dyaw;
            SinCos2(c->yaw - FIELD(obj, 0x60, int), &sy, &cy);
            obj->pitch += FixedMul22(cy, dpitch) - FixedMul22(sy, droll);
            obj->roll += FixedMul22(sy, dpitch) + FixedMul22(cy, droll);
            obj->flags &= ~0x80000;
        }
    }
    if (!(obj->flags & 0x80000)) {
        if (obj->unknown12c)
            PlaceMatrixEx(&OBJMATRIX(obj), &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&OBJMATRIX(obj), &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&OBJMATRIX(obj), &obj->place);
        obj->flags |= 0x80000;
    }
}

// 0x46d3e0: an object that floats with the object at OBJECT+0x170: its
// height and its roll from the height.
void FloatOnCarrier(OBJECT *obj)
{
    OBJECT *p;
    int s;
    int c;

    p = FIELD(obj, 0x170, OBJECT *);
    obj->vel.x = 0;
    obj->vel.y = 0;
    obj->vel.z = 0;
    obj->holder = 0;
    if (p) {
        obj->vel.y = p->vel.y;
        obj->pos.y += p->vel.y;
    }
    SinCos2(obj->pos.y << 11, &s, &c);
    obj->roll = c * 4;
}

// 0x46d440: a lift: it faces up (yaw 0x40000000) or down (0xc0000000) and
// moves by its speed (OBJECT+0x160) / 64 each frame, or with the object at
// OBJECT+0x170; its speed goes to the wanted speed (+0x16c) by OBJDEF+0x790
// (twice that when the flag 4 is set).
// near: retail moves down with an add to memory and keeps -(speed >> 6) in
// edx (source shape not found). Tried: d = -(speed >> 6) for both stores,
// "pos.y -= d", the store as the operand of the +=, the up arm as
// "vel.y = speed >> 6; pos.y += vel.y", "step + speed". Wave 3: the down
// arm through a pointer to vel.y gives the add to memory, but no copy in
// edx (209 bytes); `speed += step` for the last store changes nothing, and
// one store after the two arms is worse (221). Wave 5: the first place
// that differs is the start of the two arms of `if (up)`: ours has one
// `mov %esi,%eax` before the `je` for the two arms, retail has `mov
// 0xc(%ecx),%edx; mov %esi,%eax` in the up arm and `mov %esi,%edx` in the
// down arm. A store through `int *vy = &obj->vel.y` and the add of
// `obj->vel.y` (or the reverse) gives retail's `mov reg,0x70(%ecx); mov
// reg,reg2; add reg2,0xc(%ecx)` in the down arm, but with eax and edx
// exchanged, because the copy of speed stays before the `je` (211 bytes).
// No effect at all (the same code): d or up as the variable of the two
// arms, chains, `pos.y = pos.y + (vel.y = ...)`, a reload of with->vel.y
// into d, `speed += step`.
void LiftUpdate(OBJECT *obj, int event, int arg)
{
    int up;
    int speed;
    int d;
    int step;
    OBJECT *with;

    if ((unsigned int)obj->yaw < 0x80000000) {
        up = 1;
        obj->yaw = 0x40000000;
    } else {
        up = 0;
        obj->yaw = 0xc0000000;
    }
    speed = FIELD(obj, 0x160, int);
    if (speed) {
        if (up) {
            d = speed >> 6;
            obj->vel.y = d;
            obj->pos.y += d;
        } else {
            obj->vel.y = -(speed >> 6);
            obj->pos.y += obj->vel.y;
        }
    } else {
        with = FIELD(obj, 0x170, OBJECT *);
        if (with) {
            if (with->vel.y) {
                obj->vel.y = with->vel.y;
                obj->pos.y += with->vel.y;
            }
        } else
            obj->vel.y = 0;
    }
    if (speed != FIELD(obj, 0x16c, int)) {
        step = FIELD(obj->def, 0x790, int);
        d = FIELD(obj, 0x16c, int) - speed;
        if (obj->flags & 4)
            step <<= 1;
        if (abs(d) < step) {
            FIELD(obj, 0x160, int) = FIELD(obj, 0x16c, int);
            return;
        }
        if (d > 0)
            FIELD(obj, 0x160, int) = speed + step;
        else
            FIELD(obj, 0x160, int) = speed - step;
    }
}

// 0x46d520: an object that sinks: its pitch grows with its time
// (OBJECT+0x218), then it goes down faster; under -16 it ends.
void SinkObject(OBJECT *obj)
{
    int t;

    t = obj->delay * 300;
    if (t > 0x10000) {
        obj->pitch = 0x40000000;
        obj->pos.z -= 0xc00;
    } else {
        obj->pitch = t << 14;
        obj->pos.z -= 0x400;
    }
    if (obj->pos.z < -0x100000)
        obj->delay = 0xfffffff;
}

// 0x46d580: the model of obj is drawn as an object with doors.
void DoorModelFns(OBJECT *obj)
{
    MODEL *m;

    m = obj->def->model;
    if (m) {
        FIELD(m, 0x70, MODELDRAWFN) = DrawDoor;
        FIELD(obj->def->model, 0x74, MODELDRAWFN) = DrawDoor;
        FIELD(obj->def->model, 0x78, MODELDRAWFN) = DrawDoor;
        FIELD(obj->def->model, 0x7c, MODELDRAWFN) = DrawDoor;
        FIELD(obj->def->model, 0x80, MODELMATRIXFN2) = DoorMatrices;
    }
}

// 0x46d5e0: the opening and the closing of a door; the server is told
// of the end.
void UpdateDoorAnim(DOORANIM *d)
{
    if (d->state == 1) {
        d->pos += d->speed;
        if (d->pos >= 0x10000) {
            d->pos = 0x10000;
            d->state = 2;
            if (g_Replay)
                ServerDoorState(d->obj, d->door);
        }
    } else if (d->state == 3) {
        d->pos -= d->speed;
        if (d->pos <= 0) {
            d->pos = 0;
            d->state = 0;
            if (g_Replay)
                ServerDoorState(d->obj, d->door);
        }
    }
}

// 0x46d670
void Unknown46d670(OBJECT *obj)
{
    int t;
    OBJECT *target;

    target = obj->info->target;
    if (!(obj->flags & 4)) {
        if (!g_Replay) {
            TurnToTarget(obj);
            return;
        }
        if (obj->unknown18c) {
            if (target) {
                TurnToTarget(obj);
                return;
            }
            TurnToTarget(obj);
            if (!obj->holder) {
                t = -obj->turning;
                obj->turning = t;
                obj->wantyaw = t + obj->unknown18c;
                obj->state = obj->unknown190;
            }
        }
    }
}

// 0x46d6f0: the flight of a seagull ("sgul"): alive, it flies forward
// (OBJECT+0x6c, +0x70) at the height +0x198, turns to its target yaw and
// rolls (+0x18c) from side to side; dead, it falls (+0x19c) and bounces
// on the ground with a sound.
// near: registers and the order of the loads of the moves (retail adds
// state to z in eax; it loads motion[0] before pos.x). Tried: the moves
// as x = m + x and x = x + m, motion[0] in a local, a pointer to pos.
// Wave 4: the first different instruction is 0x46d72b (retail `add
// %ecx,%eax`, ours `lea (%ecx,%eax),%edx`): a local for z (`d = pos.z;
// d += state; pos.z = d;`) gives the same lea. All six orders of the
// two moves and of `speed = obj->speed` in the flight part, with the two
// orders of `speed + counter`, give 34 to 36 different instructions (35
// here): the y move before the x move stores x first, as retail, but y
// then is in ebx (retail: edx, loaded after the add of x).
void GullFly(OBJECT *obj)
{
    int g;
    int speed;
    int d;
    int step;

    if (obj->flags & 4) {
        g = GroundHeight(obj->pos.x, obj->pos.y) + 0x1000;
        if (obj->pos.z >= g) {
            obj->pos.z += obj->state;
            obj->state -= 0xa7;
        }
        if (obj->pos.z <= g) {
            if (obj->state < -0x1000)
                PlaySound3(g_a021e0, &obj->pos, obj);
            obj->pos.z = g;
            obj->state = -obj->state >> 3;
            obj->motion[0] >>= 2;
            obj->motion[1] >>= 2;
        } else {
            obj->pos.x += obj->motion[0];
            obj->pos.y += obj->motion[1];
        }
        if (obj->state < -0x14e) {
            if (obj->unknown18c > 0x30000000)
                obj->unknown18c -= 0x2000000;
            if (obj->unknown18c < 0x30000000)
                obj->unknown18c += 0x2000000;
        } else {
            if (obj->unknown18c > 0)
                obj->unknown18c -= 0x2000000;
            if (obj->unknown18c < 0)
                obj->unknown18c += 0x2000000;
        }
        return;
    }
    obj->pos.x += obj->motion[0];
    obj->pos.y += obj->motion[1];
    speed = obj->speed;
    if (obj->pos.z < obj->counter)
        obj->pos.z += speed >> 9;
    else if (obj->pos.z > speed + obj->counter)
        obj->pos.z -= speed >> 9;
    d = obj->wantyaw - obj->yaw;
    if (obj->rank) {
        if (d > 0x800000)
            d = 0x800000;
        else if (d < -0x800000)
            d = -0x800000;
    } else {
        if (d > 0x80000)
            d = 0x80000;
        else if (d < -0x80000)
            d = -0x80000;
        if (obj->pos.z < obj->counter)
            obj->pos.z += speed >> 9;
    }
    obj->yaw += d;
    step = (speed < 0x30000 ? 0x1000000 : 0) + 0x2000000;
    if (!obj->unknown194) {
        if (obj->unknown190) {
            obj->unknown18c += step;
            if (obj->unknown18c > 0x18000000)
                obj->unknown190 = 0;
        } else {
            obj->unknown18c -= step;
            if (obj->unknown18c < (int)0xe8000000)
                obj->unknown190 = 1;
        }
    } else {
        if (obj->unknown18c > 0)
            obj->unknown18c -= step;
        if (obj->unknown18c < 0)
            obj->unknown18c += step;
    }
}

// The speed of obj (OBJECT+0x160) goes to want by OBJDEF+0x790; its motion
// in x and y follows its yaw.
inline void PengSpeed(OBJECT *obj, int want)
{
    int cur;
    int step;
    int d;
    int sn;
    int cs;

    cur = obj->speed;
    if (cur != want) {
        step = FIELD(obj->def, 0x790, int);
        d = want - cur;
        if (abs(d) < step)
            obj->speed = want;
        else {
            if (d > 0)
                cur += step;
            else
                cur -= step;
            obj->speed = cur;
        }
    }
    if (obj->speed) {
        SinCos(obj->yaw, &sn, &cs);
        obj->motion[0] = FixedMul22(obj->speed, cs) >> 6;
        obj->motion[1] = FixedMul22(obj->speed, sn) >> 6;
    } else {
        obj->motion[0] = 0;
        obj->motion[1] = 0;
    }
}

// obj turns to its target yaw by OBJDEF+0x794 degrees; +0x174 is the turn
// of this frame.
inline void PengTurn(OBJECT *obj)
{
    int s;
    int yaw;
    int t;
    int d;

    s = FIELD(obj->def, 0x794, int);
    FIELD(obj, 0x174, int) = 0;
    yaw = obj->yaw;
    if (yaw != obj->wantyaw) {
        t = FIELD(obj->def, 0x794, int);
        d = (obj->wantyaw - yaw) >> 16;
        if (abs(d) < t)
            obj->yaw = obj->wantyaw;
        else {
            if (d <= 0) {
                obj->yaw = yaw - (t << 16);
                t = -t;
            } else
                obj->yaw = (t << 16) + yaw;
            FIELD(obj, 0x174, int) = t << 16;
        }
    }
    FIELD(obj->def, 0x794, int) = s;
}

// 0x46d950: the move of a penguin ("peng") in its state (OBJECT+0x19c): 0
// it walks, 1 it jumps (up by +0x198, down to the water 0xb63374), 2 it
// runs on its belly, 3 it slides down to the ground, 4 it stands up. It
// rocks from side to side (+0x18c, +0x190, +0x194: the phases). Dead, it
// falls on its side.
// near: registers.
void PengMove(OBJECT *obj)
{
    unsigned int u;
    int z;
    int g;

    if (obj->flags & 4) {
        FIELD(obj, 0x18c, int) = 0;
        FIELD(obj, 0x190, int) = 0;
        FIELD(obj, 0x194, int) = 0;
        if ((unsigned int)obj->roll < 0x40000000)
            obj->roll += 0x3000000;
        return;
    }
    if (obj->state == 0) {
        PengSpeed(obj, 0x8000);
        obj->pos.y += obj->motion[1];
        obj->pos.x += obj->motion[0];
        PengTurn(obj);
        obj->pos.z = GroundHeight(obj->pos.x, obj->pos.y) + 0x1000;
        FIELD(obj, 0x18c, int) += 0x40000;
        FIELD(obj, 0x190, int) += (obj->speed + 0x4000) * 16;
        FIELD(obj, 0x194, int) += 0x60000;
        obj->pitch = 0;
    } else if (obj->state == 1) {
        obj->speed = 0x24000;
        PengSpeed(obj, 0x24000);
        z = obj->pos.z + obj->counter;
        obj->pos.x += obj->motion[0];
        obj->counter -= 0xa7;
        obj->pos.y += obj->motion[1];
        obj->pos.z = z;
        if (z <= g_Waterb63374 - 0x1000)
            obj->counter = 0;
        obj->pitch -= 0x2000000;
    } else if (obj->state == 2) {
        PengSpeed(obj, 0x24000);
        obj->pos.y += obj->motion[1];
        obj->pos.x += obj->motion[0];
        PengTurn(obj);
        FIELD(obj, 0x18c, int) += obj->speed * 4 + 0x40000;
        FIELD(obj, 0x190, int) += obj->speed * 8 + 0x40000;
        FIELD(obj, 0x194, int) = 0;
        obj->pitch = 0xc8000000;
    } else if (obj->state == 3) {
        obj->speed = 0x30000;
        PengSpeed(obj, 0x30000);
        obj->pos.x += obj->motion[0];
        obj->pos.y += obj->motion[1];
        obj->pos.z += obj->counter;
        obj->counter -= 0xa7;
        g = GroundHeight(obj->pos.x, obj->pos.y);
        if (obj->pos.z <= g) {
            if (obj->counter < 0)
                obj->counter = 0;
            obj->pos.z = g;
        }
        obj->pitch = 0xe0000000;
    } else if (obj->state == 4) {
        PengSpeed(obj, 0x8000);
        obj->pos.x += obj->motion[0];
        obj->pos.y += obj->motion[1];
        obj->pos.z = GroundHeight(obj->pos.x, obj->pos.y) + 0x2000;
        if (obj->speed <= 0x8000 && obj->pitch < 0)
            obj->pitch += 0xc000000;
        if (obj->pitch > 0)
            obj->pitch = 0;
    }
    u = FIELD(obj, 0x190, int) - 0x400000 & 0x1ff0000;
    if (u > 0x1000000)
        obj->roll = (0x1800000 - u) * -8;
    else
        obj->roll = (u - 0x800000) * -8;
}

// 0x46df40: the move of a boat ("prnh"): it rocks (OBJECT+0x18c, +0x190);
// sunk, it rolls over. Its speed (+0x160) goes to the speed of its
// throttle (+0x19c, which falls with time; with OBJINFO+0x5c not below
// 0x60 while it goes ahead) at the rate OBJDEF+0x790; it turns to its
// target yaw at OBJDEF+0x794 degrees a frame (four times that with
// OBJINFO+0x5c). +0x198 is the phase of its wake.
// near: retail loads OBJINFO+0x5c before OBJDEF+0x794 (scheduling).
// Tried: the flag in a local, s in each branch, s before the moves, the
// store of +0x174 before the test, s * 4, <<=, a comma expression. Wave
// 3: the flag in a local (in a block, or t) and locals for info and def
// give retail's order of the two loads but change the code of the moves
// before them (581 bytes).
void PrnhMove(OBJECT *obj)
{
    int want;
    int cur;
    int d;
    int c;
    int s;
    int t;

    obj->pos.z += obj->unknown18c;
    obj->unknown18c += obj->unknown190;
    obj->pitch = -obj->unknown18c << 18;
    if (obj->flags & 4) {
        if ((unsigned int)obj->roll < 0x40000000) {
            obj->roll += 0x1000000;
            obj->counter &= 0x1ff0000;
            if (obj->counter > 0x100000)
                obj->counter -= 0x100000;
        }
        return;
    }
    if (FIELD(obj->info, 0x5c, int)) {
        if (abs(obj->wantyaw - obj->yaw) < 0x40000000) {
            if (obj->state > 0xe0)
                obj->state -= 2;
            else if (obj->state > 0x60)
                obj->state -= 8;
        } else {
            if (obj->state > 0xe0)
                obj->state -= 2;
            else if (obj->state > 0)
                obj->state -= 8;
        }
    } else {
        if (obj->state > 0xe0)
            obj->state -= 2;
        else if (obj->state > 0)
            obj->state -= 8;
    }
    want = (obj->state << 12) + obj->wantspeed;
    cur = obj->speed;
    if (cur != want) {
        int rate;

        d = want - cur;
        rate = FIELD(obj->def, 0x790, int);
        if (abs(d) < rate)
            obj->speed = want;
        else {
            if (d > 0)
                cur += rate;
            else
                cur -= rate;
            obj->speed = cur;
        }
    }
    if (obj->speed) {
        SinCos(obj->yaw, &s, &c);
        obj->motion[0] = FixedMul22(obj->speed, c) >> 6;
        obj->motion[1] = FixedMul22(obj->speed, s) >> 6;
    } else {
        obj->motion[0] = 0;
        obj->motion[1] = 0;
    }
    obj->pos.x += obj->motion[0];
    obj->pos.y += obj->motion[1];
    s = FIELD(obj->def, 0x794, int);
    if (FIELD(obj->info, 0x5c, int))
        FIELD(obj->def, 0x794, int) = s << 2;
    FIELD(obj, 0x174, int) = 0;
    if (obj->yaw != obj->wantyaw) {
        t = FIELD(obj->def, 0x794, int);
        d = (obj->wantyaw - obj->yaw) >> 16;
        if (abs(d) < t)
            obj->yaw = obj->wantyaw;
        else {
            if (d > 0)
                obj->yaw += t << 16;
            else {
                obj->yaw -= t << 16;
                t = -t;
            }
            FIELD(obj, 0x174, int) = t << 16;
        }
    }
    FIELD(obj->def, 0x794, int) = s;
    obj->counter += obj->speed * 4 + 0x20000;
}
