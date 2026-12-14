// render.cpp -- the lists of the things to draw: the objects of the
// world, the planes of the clip (render_TOC, render_VPT) and the items of
// the render.
// Reconstructed for dfsrc from dfbhd.exe (0x521600..0x526f80).

#include "dfint.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#ifdef DFSRC_MODERN
#include "display.h"
#endif
#include <stdio.h>
#include "render.h"
#include "sky.h"
#include "player.h"

// An item of the render (0x88 bytes, at 0xdef320).
struct RITEM {
    DFINT a;                                      // +0x00
    int time;                                   // +0x04
    VECTOR min;                                 // +0x08
    VECTOR max;                                 // +0x14
    VECTOR pos;                                 // +0x20
    MATRIX m;                                   // +0x2c
    int b;                                      // +0x6c
    int c;                                      // +0x70
    int c3;                                     // +0x74, c * 3
    int radius;                                 // +0x78
    int d;                                      // +0x7c
    DFINT unknown80;                              // +0x80
    int unknown84;                              // +0x84
};

D3DXMATRIX g_RenderView;                                     // (an empty constructor, 0x521600)
D3DXMATRIX g_RenderProj;                                     // (an empty constructor, 0x521610)
RITEM g_RenderItems[0x80];                                   // 0xdef320
int g_NumRenderItems2;                                       // 0xdf3720
int g_NumRenderItems;                                        // 0xdf3724
int g_ObjectMasks[0x4b1];                                    // 0xdc3e54

// A view through a portal of the render (0x14 bytes, at 0xdc5118): the
// views are drawn in the order of their distance, the farthest first.
struct RVIEW {
    OBJECT *obj;                                // +0x00
    char *part;                                 // +0x04, the part of the model (0x3c bytes)
    int dist;                                   // +0x08
    DFINT unknown0c;
    int unknown10;
};

int g_NumViews;                                              // 0xdc3e50
RVIEW g_Views[0x80];                                         // 0xdc5118 (?)
int g_d99164;                                                // 0xd99164
int g_d99168;                                                // 0xd99168, the size of g_RenderList
int g_d99214;                                                // 0xd99214
int g_d99338;                                                // 0xd99338
int g_d99210;                                                // 0xd99210
float g_RenderScale;                                         // 0xd99330

// A round (a bullet, a rocket) that is drawn in this frame (0x18 bytes, at
// 0xdc5b20; g_d99214 counts them).
struct RROUND {
    OBJECT *obj;                                // +0x00
    int unknown04;                              // +0x04, g_715ac0
    int clip;                                   // +0x08, the clip flags
    short x;                                    // +0x0c, the place in the view
    short y;                                    // +0x0e
    int z;                                      // +0x10
    int unknown14;
};

RROUND g_RenderRounds[4000];                                 // 0xdc5b20 (0x17700 bytes to 0xddd220)

// A part of kind 2 of the model of a vehicle in the world (0x1c bytes, at
// 0xd99340; g_NumVehParts counts them).
struct VEHPART {
    OBJECT *obj;                                // +0x00
    MODEL *model;                               // +0x04
    char *parts;                                // +0x08
    int index;                                  // +0x0c
    D3DXVECTOR3 pos;                            // +0x10, in the world
};

VEHPART g_VehParts[0x400];                                   // 0xd99340 (0x7000 bytes)
int g_NumVehParts;                                           // 0xdef314

// A link between the parts of kind 2 of two vehicles that are near each
// other (0x18 bytes, at 0xda0750): each pair has a link in each direction.
struct VEHLINK {
    OBJECT *obj;                                // +0x00
    int b;                                      // +0x04, byte +1 of the part
    int index;                                  // +0x08
    OBJECT *obj2;                               // +0x0c
    int index2;                                 // +0x10
    int b2;                                     // +0x14
};

VEHLINK g_VehLinks[0x800];                                   // 0xda0750 (0xc000 bytes to 0xdac750)
int g_NumVehLinks;                                           // 0xda074c

// The levels of detail of an object (OBJECT +0x30): four distances, a
// draw function and its data for each level.
typedef void (*LODFN)(void *data, int a, OBJECT *obj, int lod);
struct LODSET {
    char unknown00[0x1c];
    int num;                                    // +0x1c
    int dist[4];                                // +0x20
    char unknown30[0x70 - 0x30];
    LODFN fn[4];                                // +0x70
    char unknown80[0x90 - 0x80];
    void *data[4];                              // +0x90
    char unknowna0[0xb0 - 0xa0];
    int unknownb0;                              // +0xb0
};

int g_ForcedLod;                                             // 0xdef318, 1..4; 0: by the distance
float g_LodBlend;                                            // 0xdef31c

// The width and the height of the view (game.h's VIEWPORT).
struct VIEWPORT {
    int width;                                  // +0x00
    int height;                                 // +0x04
};
extern VIEWPORT g_Viewport;                                  // 0x9f72c0 (gameloop.cpp)

extern OBJECT *g_Objects2;                                   // 0x715908
#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern int g_Frame;                                          // 0x9f374c
extern int g_NumObjects2;                                    // 0x683f14
extern OBJECT *g_ObjectsEnd;                                 // 0x715910, 128 (dialog.h)
extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (main.cpp)
#define g_SmallFont (g_GameFonts[1])                         // 0x95b9bc
#include "blk_detail.h"
extern int g_ShotFlags;                                      // 0x95b9e8
extern OBJECT *g_Objects;                                    // 0x715900
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern int g_NumObjects;                                     // 0x683f10
extern int g_NumObjectsB;                                    // 0x70dddc
extern char g_RoundUsed[512];                                // 0x96eb50
// Fields of g_MapHeader (0x715698, a MAPHEADER of items.cpp: 0x268 bytes).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698
#define g_Unknown715720 (*(int *)((char *)&g_MapHeader + 0x88)) // 0x715720
int g_d96910;                                                // 0xd96910
int g_da0744;                                                // 0xda0744
extern int g_9f371c;                                         // 0x9f371c
extern int g_DebugFlags;                                     // 0x9f3718
int g_ddd2bc;                                                // 0xddd2bc
extern GHWCAPS g_GSysCaps;                                   // 0xb80720 (gsys.cpp)
extern int g_CtrlRegs[256];                                  // 0xb5baf4 (lod.cpp)

// A part of a model (0x3c bytes; MODEL +0xd0 counts them, +0xd4 points to
// them): +0x00 is its kind.
#define MODELNUMPARTS(m) (*(int *)((char *)(m) + 0xd0))
#define MODELPARTS(m) (*(char **)((char *)(m) + 0xd4))
#define OBJBYTE(o, off) (*((char *)(o) + (off)))
extern D3DXMATRIX g_b808c8;                                  // 0xb808c8

D3DXMATRIX g_ReflectMatrix;                                  // 0xd96918
int g_Reflecting;                                            // 0xd96868

struct RENTRY;
extern "C" {
int render_TOC(RENTRY *e);                                   // 0x522130
int render_VPT(int room, struct RPLANE *clip, int nclip);    // 0x5226b0
void Unknown4fd330(void);                                    // 0x4fd330 (render1.h)
void FlushObjects(void);                                     // 0x4f9e40 (render1.h)
void FindHulls(void);                                        // 0x4f3a30 (render1.h)
void DrawHulls(void);                                        // 0x4f3cf0 (render1.h)
D3DXMATRIX *FMulMatrix(D3DXMATRIX *a, D3DXMATRIX *b);        // 0x55d780 (fixmath.cpp)
void DrawParticles(void);                                    // 0x55cac0 (ptlfiles.cpp)
void DrawRenderList(void);                                   // 0x523810
void SetUnknownb7fefc(float v);                              // 0x4fedb0 (mdtcache.cpp: an int there)
void PushGMatrix(D3DXMATRIX *m);                             // 0x4f8fd0 (render1.h: MATRIX)
void SetGSys3(void (*fn)(OBJECT *obj), OBJECT *obj, int c);  // 0x4f9040 (render1.h: int)
void PopGState(void);                                        // 0x4f8f80 (render1.h)
void GetGClip(int *x, int *y, int *z);                       // 0x4f9df0 (render1.h)
void FPlaceMatrix(D3DXMATRIX *m, PLACE *place);              // 0x55db60 (fixmath.cpp)
void Unknown4fcbf0(MODEL *model, D3DXMATRIX *m);             // 0x4fcbf0 (P9)
int DepthAt(int x, int y, int z);                      // 0x540c80 (P11)
void DrawRoundsAndSoldiers(void);                            // 0x523c30
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160 (fixmath.cpp)
int GroundZ(int x, int y);                                   // 0x540900 (terrain.h)
void AddViewObjects(int flags);                              // 0x525800
int RandomD(void);                                           // 0x55e870 (fixmath.cpp)
void MatrixRow3(MATRIX *m, VECTOR *v);                       // 0x55e330 (fixmath.cpp)
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0 (fixmath.cpp)
int PointHidden(VECTOR *p, int h);                           // 0x543370 (tiles.cpp)
void D3DToVec(VECTOR *out, D3DVECTOR *v);                    // 0x55d610 (fixmath.cpp)
void FindVisibleRooms(void);                                 // 0x524c70
void FindStaticHit(VECTOR *pos, int *plane, int *hit);       // 0x4753a0 (bms.cpp)
void AddObjects(OBJECT *objs, int n, int flags, int objflags); // 0x525c20
int PlayerCanFire(OBJECT *obj);                              // 0x488920 (player.cpp)
struct WEAPONDEF *WeaponDef(int i);                          // 0x4cab90 (weapon.cpp)
void DrawFontText2(struct GAMEFONT *font, int x, int y, char *text, int color, int flags); // 0x4f6dc0 (render1.h)
void Unknown5382e0(...);                                     // 0x5382e0 (folded empty function; render1.h)
void Unknown4fcb70(void *l);                                 // 0x4fcb70 (texcache.cpp; render1.h: int)
void ClearUnknownbe8b70(void);                               // 0x4f9e20 (render1.h)
void SetEmissive(DWORD color);                               // 0x4fcd10 (render1.h)
void LightingOff(void);                                      // 0x4fb430 (render1.h)
void SetSeaView(int a, int forced);                          // 0x542f70 (tiles.cpp)
void DrawRainSplashes(void);                                    // 0x50f5a0 (models.cpp)
extern "C++" void DrawSunReflection(void);                                // 0x50ee90 (models.cpp)
extern "C++" void DrawSun(void);                                          // 0x50eb00 (models.cpp)
MODEL *ObjectModel(OBJECT *obj);                             // 0x43dd30 (dlgitems.cpp)
int VisibleParts(OBJECT *a, OBJECT *b, VECTOR *p, VECTOR *q, int h, int all, OBJECT **hit); // 0x4c3fa0 (scan.cpp)
// 0x715930: the camera (client.h's VIEW, 0x194 bytes). It is not in the
// .bss of a known object (bone.cpp's ends at 0x71592c, chardefs.cpp's
// starts at 0x715ac8); it is defined here, in the file that uses it most.
// Other files declare it with their own types (C linkage).
char g_Camera[0x194];                                        // 0x715930
#define g_715ac0 (*(int *)(g_Camera + 0x190))                // 0x715ac0, VIEW.scale
OBJECT *GetRounds(void);                                     // 0x48e210 (P5)
int ClipSphere(struct VIEW *v, VECTOR *p, int r);            // 0x4187e0 (chardefs.cpp)
}

#define OBJINT(o, off) (*(int *)((char *)(o) + (off)))
#define OBJHELD(obj) (*(unsigned int *)((char *)(obj) + 0x234))

// 0x521620 (near: the order of the stores of the corners, as DrawViewQuad):
// a quad over the whole view in the colour color with the alpha
// alpha (material 2).
void DrawAlphaQuad(void *cam, DWORD color, int alpha)
{
    static RVERTS<4> s;
    RVERTEX *v = s.v;
    RECT r;


    Ghw_GetViewport(&r);
    v[2].x = v[0].x = (float)r.left;
    v[1].y = v[0].y = (float)r.top;
    v[1].x = v[3].x = (float)r.right;
    v[3].y = v[2].y = (float)r.bottom;
    v[0].z = v[1].z = v[2].z = v[3].z = 0.5f;
    v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1.0f;
    v[0].diffuse = v[1].diffuse = v[2].diffuse = v[3].diffuse = alpha << 24 | color;
    v[0].specular = v[1].specular = v[2].specular = v[3].specular = 0;
    Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
    Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)v, 4);
}

#define CAMINT(off) (*(int *)(g_Camera + (off)))
#define OBJNAME(o) ((char *)(o) + 0xc8)

// 0x521760: the names of the 128 objects of g_ObjectsEnd over them, with a
// line from the object up to the name.
void DrawObjectNames(void)
{
    int cx;
    int cy;
    int focal;
    OBJECT *obj;
    int i;
    int s;
    int x;
    int y;
    VECTOR out;

    cx = CAMINT(0x44) << 16;
    cy = CAMINT(0x48) << 16;
    focal = CAMINT(0x40) << 16;
    obj = g_ObjectsEnd;
    for (i = 0; i < 0x80; i++, obj++) {
        if (!obj->used || !*(short *)(OBJNAME(obj) + 0x1e) || !OBJNAME(obj)[0])
            continue;
        TransformPoint((MATRIX *)(g_Camera + 0xbc), &obj->pos, &out);
        if (out.x < CAMINT(0x78))
            continue;
        s = FixedDiv(0x10000, out.x);
        s = FixedMul(s, focal);
        x = FixedMul(out.y, s);
        y = FixedMul(out.z, s);
        x = (cx - x) >> 16;
        y = (cy - y) >> 16;
        DrawViewLine(&g_Viewport, x, y, 0, x, y - (s >> 16), 0, 0xff00ff00);
        DrawFontText2(&g_SmallFont, x, y - (s >> 16) - 15, OBJNAME(obj), 0xff00ff00, 1);
    }
}

// 0x5218a0: draws obj at the level of detail of its distance dist (or at
// the forced level), with the draw function of its definition (OBJDEF
// +0x114) or of the level.
void DrawObjectLod(OBJECT *obj, int dist, int a)
{
    LODSET *l;
    int lod;
    LODFN fn;
    LODFN deffn;
    int d;

    l = *(LODSET **)((char *)obj + 0x30);
    if (!l)
        return;
    if (g_ForcedLod) {
        lod = g_ForcedLod - 1;
        g_LodBlend = 0;
        fn = 0;
    } else {
        d = (int)(dist * g_RenderScale);
        if (d <= 0xc000)
            return;
        if (d > l->dist[0] || l->num == 1) {
            lod = 0;
            g_LodBlend = 0;
            fn = l->fn[0];
        } else if (d > l->dist[1]) {
            g_LodBlend = (float)(d - l->dist[1]) / (l->dist[0] - l->dist[1]);
            lod = 1;
            fn = l->fn[1];
        } else if (d > l->dist[2]) {
            g_LodBlend = (float)(d - l->dist[2]) / (l->dist[1] - l->dist[2]);
            lod = 2;
            fn = l->fn[2];
        } else if (d > l->dist[3]) {
            g_LodBlend = (float)(d - l->dist[3]) / (l->dist[2] - l->dist[3]);
            lod = 3;
            fn = l->fn[3];
        } else {
            g_LodBlend = (float)(d - l->dist[3]) / (l->dist[2] - l->dist[3]);
            lod = 3;
            fn = l->fn[3];
            if (!fn) {
                g_LodBlend = (float)(d - l->dist[2]) / (l->dist[1] - l->dist[2]);
                lod = 2;
                fn = l->fn[2];
                if (!fn) {
                    g_LodBlend = (float)(d - l->dist[1]) / (l->dist[0] - l->dist[1]);
                    lod = 1;
                    fn = l->fn[1];
                    if (!fn) {
                        g_LodBlend = 0;
                        fn = l->fn[0];
                        lod = 0;
                    }
                }
            }
        }
    }
    deffn = *(LODFN *)((char *)obj->def + 0x114);
    if (deffn) {
        if (l->data[lod] && fn)
            deffn(l->data[lod], a, obj, lod);
    } else if (g_ForcedLod) {
        if (g_ForcedLod > l->num)
            return;
        switch (g_ForcedLod) {
        case 1:
            fn = l->fn[0];
            break;
        case 2:
            fn = l->fn[1];
            break;
        case 3:
            fn = l->fn[2];
            break;
        case 4:
            fn = l->fn[3];
            break;
        default:
            return;
        }
        if (fn)
            fn(l->data[g_ForcedLod - 1], a, obj, g_ForcedLod - 1);
    } else if (l->data[lod] && fn)
        fn(l->data[lod], a, obj, lod);
    if (l->unknownb0)
        DrawLightGlares(obj, (CModel *)l);
}

// The clamp of a fade to the control register r: 0 before the start,
// 0x10000 after the end.
#define SETFADEREG(r, f)                \
    if (f < 0.0f)                       \
        g_CtrlRegs[r] = 0;              \
    else if (f > 1.0f)                  \
        g_CtrlRegs[r] = 0x10000;        \
    else                                \
        g_CtrlRegs[r] = (int)(f * 65536.0f)

// 0x521ad0: the control registers 62..67 of the fade of obj (after the
// delay OBJECT +0x154 from the time +0x150): five stages of the length of
// the definition (OBJDEF +0x174, 50 frames) that start each a step (+0x178,
// 25 frames) after the last, and the whole fade. Returns the whole fade.
float SetFadeRegs(OBJECT *obj)
{
    int total;
    int step;
    int t;
    float f;

    g_CtrlRegs[63] = 0;
    g_CtrlRegs[64] = 0;
    g_CtrlRegs[65] = 0;
    g_CtrlRegs[66] = 0;
    g_CtrlRegs[67] = 0;
    g_CtrlRegs[62] = 0;
    total = 50;
    step = 25;
    if (OBJINT(obj, 0x154)) {
        if (g_Frame - OBJINT(obj, 0x150) < OBJINT(obj, 0x154))
            return 0.0f;
        OBJINT(obj, 0x154) = 0;
        OBJINT(obj, 0x150) = g_Frame;
    }
    if (OBJINT(obj->def, 0x174))
        total = OBJINT(obj->def, 0x174);
    if (OBJINT(obj->def, 0x178))
        step = OBJINT(obj->def, 0x178);
    t = g_Frame - OBJINT(obj, 0x150);
    f = (float)t / (float)total;
    SETFADEREG(63, f);
    f = (float)(t - step) / (float)total;
    SETFADEREG(64, f);
    f = (float)(t - step * 2) / (float)total;
    SETFADEREG(65, f);
    f = (float)(t - step * 3) / (float)total;
    SETFADEREG(66, f);
    f = (float)(t - step * 4) / (float)total;
    SETFADEREG(67, f);
    f = (float)t / (float)(step * 4 + total);
    SETFADEREG(62, f);
    return f;
}

// The fade of the model of an object (OBJDEF +0x168).
struct DEFFADE {
    char unknown00[0x168];
    float length;                               // +0x168
    float delay;                                // +0x16c
};
#define DEFFADEOF(d) ((DEFFADE *)(d))

// 0x521d80: draws obj at the distance dist: its model (or the model of
// its fade, OBJECT +0x2c, while it fades to the model +0x30) at the level
// of detail of the distance.
void DrawObject(OBJECT *obj, int dist, int a)
{
    LODSET *l;
    int lod;
    LODFN fn;
    LODFN deffn;
    int d;
    float f;
    float t;

    if (!(obj->flags & 8) || !(l = *(LODSET **)((char *)obj + 0x2c)))
        l = (LODSET *)obj->model;
    if (obj->flags & 1)
        l = (LODSET *)ObjectModel(obj);
    if (!l)
        return;
    if ((obj->flags & 8) && OBJINT(obj, 0x30)) {
        f = SetFadeRegs(obj);
        if (DEFFADEOF(obj->def)->delay == 0.0f) {
            if (f < 1.0f) {
                if (!(f < DEFFADEOF(obj->def)->length))
                    DrawObjectLod(obj, dist, a);
            } else {
                OBJINT(obj, 0x2c) = OBJINT(obj, 0x30);
                OBJINT(obj, 0x30) = 0;
                l = *(LODSET **)((char *)obj + 0x2c);
            }
        } else {
            t = (float)(g_Frame - OBJINT(obj, 0x150));
            if (!(t < DEFFADEOF(obj->def)->delay)) {
                if (t - DEFFADEOF(obj->def)->delay < DEFFADEOF(obj->def)->length)
                    DrawObjectLod(obj, dist, a);
                else {
                    OBJINT(obj, 0x2c) = OBJINT(obj, 0x30);
                    OBJINT(obj, 0x30) = 0;
                    l = *(LODSET **)((char *)obj + 0x2c);
                }
            }
        }
    }
    g_AnimRegs[4] = obj->side;
    if (g_ForcedLod) {
        lod = g_ForcedLod - 1;
        g_LodBlend = 0;
        fn = 0;
    } else {
        d = (int)(dist * g_RenderScale);
        if (d <= 0xc000)
            return;
        if (d > l->dist[0] || l->num == 1) {
            lod = 0;
            g_LodBlend = 0;
            fn = l->fn[0];
        } else if (d > l->dist[1]) {
            g_LodBlend = (float)(d - l->dist[1]) / (l->dist[0] - l->dist[1]);
            lod = 1;
            fn = l->fn[1];
        } else if (d > l->dist[2]) {
            g_LodBlend = (float)(d - l->dist[2]) / (l->dist[1] - l->dist[2]);
            lod = 2;
            fn = l->fn[2];
        } else if (d > l->dist[3]) {
            g_LodBlend = (float)(d - l->dist[3]) / (l->dist[2] - l->dist[3]);
            lod = 3;
            fn = l->fn[3];
        } else {
            g_LodBlend = (float)(d - l->dist[3]) / (l->dist[2] - l->dist[3]);
            lod = 3;
            fn = l->fn[3];
            if (!fn) {
                g_LodBlend = (float)(d - l->dist[2]) / (l->dist[1] - l->dist[2]);
                lod = 2;
                fn = l->fn[2];
                if (!fn) {
                    g_LodBlend = (float)(d - l->dist[1]) / (l->dist[0] - l->dist[1]);
                    lod = 1;
                    fn = l->fn[1];
                    if (!fn) {
                        g_LodBlend = 0;
                        fn = l->fn[0];
                        lod = 0;
                    }
                }
            }
        }
    }
    deffn = *(LODFN *)((char *)obj->def + 0x114);
    if (deffn) {
        if (l->data[lod] && fn)
            deffn(l->data[lod], a, obj, lod);
    } else if (g_ForcedLod) {
        if (g_ForcedLod > l->num)
            return;
        switch (g_ForcedLod) {
        case 1:
            fn = l->fn[0];
            break;
        case 2:
            fn = l->fn[1];
            break;
        case 3:
            fn = l->fn[2];
            break;
        case 4:
            fn = l->fn[3];
            break;
        default:
            return;
        }
        if (fn)
            fn(l->data[g_ForcedLod - 1], a, obj, g_ForcedLod - 1);
    } else if (l->data[lod] && fn)
        fn(l->data[lod], a, obj, lod);
    if (OBJINT(obj, 0x28c) && !(g_DebugFlags & 0x80000))
        DrawObjectScars(obj, lod);
    if (l->unknownb0)
        Unknown5382e0(obj, l);
}

// 0x5220c0: draws the player when he is in or on obj.
void DrawPlayerIn(OBJECT *obj)
{
    OBJECT *saved = g_CamTarget;

    g_CamTarget = 0;
    if (g_PlayerState.player->carrier == obj
        || (OBJHELD(g_PlayerState.player) && &g_Objects2[OBJHELD(g_PlayerState.player) >> 20] == obj))
        DrawObject(g_PlayerState.player, 0xc80000, 0);
    g_CamTarget = saved;
}

// An object in the list of the objects to draw (0x18 bytes, at 0xdac750;
// g_d99168 counts them).
struct RENTRY {
    OBJECT *obj;                                // +0x00
    int frame;                                  // +0x04, g_715ac0
    int clip;                                   // +0x08, the clip flags
    short x;                                    // +0x0c, the place in the view
    short y;                                    // +0x0e
    int z;                                      // +0x10
    int flags;                                  // +0x14, 1: draw it in two passes (it has views)
};
// The lowest z of a mesh (MESH +0x28).
#define MESHMINZ(m) (*(int *)((char *)(m) + 0x28))
#define MESHMAXZ(m) (*(int *)((char *)(m) + 0x2c))

// A plane of the clip (Direct3D space): a x + b y + c z + d.
struct RPLANE {
    float a, b, c, d;
};

// A convex volume: its planes (render_VPT).
struct RPLANESET {
    RPLANE *planes;                             // +0x00
    int num;                                    // +0x04
};

RPLANESET g_PlaneSets[0x200];                                // 0xde52c0
int g_NumPlaneSets;                                          // 0xde62c0
RPLANE g_FrustumPlanes[0x800];                               // 0xddd2c0
int g_NumFrustumPlanes;                                      // 0xde62c4
RPLANE g_ViewPlanes[0x800];                                  // 0xde62c8
RPLANESET g_ViewSets[0x200];                                 // 0xdee2c8
int g_NumViewSets;                                           // 0xdef2c8
int g_NumViewPlanes;                                         // 0xdef2cc
VEHLINK *g_LinkList[0x10];                                   // 0xdef2d0
int g_NumLinkList;                                           // 0xdef310
char g_VptMsg[0x400];                                        // 0xda0344

// A part of kind 2 (a portal), 3 or 5 of a model (0x3c bytes): its
// vertices, the planes of its faces and its faces.
struct RPORTALFACE {
    unsigned char v;                            // +0x00, the first vertex
    unsigned char unknown01[2];
    unsigned char plane;                        // +0x03
    unsigned short edges[3];                    // +0x04: two vertices, bit 15 the direction
    short unknown0a;
};

struct RPORTAL {
    unsigned char kind;                         // +0x00
    unsigned char a;                            // +0x01, the rooms on its two sides
    unsigned char b;                            // +0x02
    char unknown03[0x14 - 0x03];
    int nverts;                                 // +0x14
    D3DXVECTOR3 *verts;                         // +0x18
    int unknown1c;
    RPLANE *planes;                             // +0x20
    int nfaces;                                 // +0x24
    RPORTALFACE *faces;                         // +0x28
    char unknown2c[0x3c - 0x2c];
};

// The state of render_VPT (0xddd220).
struct VPTSTATE {
    D3DXVECTOR3 eye;                            // +0x00
    D3DXMATRIX m;                               // +0x0c, the place of obj
    OBJECT *obj;                                // +0x4c
    RPORTAL *parts;                             // +0x50
    int nparts;                                 // +0x54
    unsigned int mask;                          // +0x58, the rooms that can be seen
    int depth;                                  // +0x5c
    int room;                                   // +0x60
    int unknown64;                              // +0x64
    int unknown68;                              // +0x68
    int count;                                  // +0x6c, the items in the views (render_TOC)
    int frustums;                               // +0x70, 1: keep the volumes of the views
    int unknown74;                              // +0x74
    int viewthrus;                              // +0x78
    int recurse;                                // +0x7c
    int haveplane;                              // +0x80, the plane below is used
    D3DXVECTOR3 pt;                             // +0x84, a point of the plane
    D3DXVECTOR3 nrm;                            // +0x90, its normal
};

VPTSTATE g_Vpt;                                              // 0xddd220

// The point p (with the radius r) is in one of the n volumes of sets.
inline int InPlaneSets(RPLANESET *sets, int n, D3DVECTOR *p, float r)
{
    RPLANE *pl;
    int i, j;

    for (i = 0; i < n; i++, sets++) {
        pl = sets->planes;
        for (j = 0; j < sets->num; j++, pl++) {
            if (p->z * pl->c + p->x * pl->a + p->y * pl->b + pl->d < -r)
                break;
        }
        if (j >= sets->num)
            return 1;
    }
    return 0;
}

// 0x522130: render_TOC: the item e can be seen: in a volume of the
// clip, and not hidden behind the part of a view (a portal) of another
// object. When it cannot be seen, e->obj is 0 and the result is 1.
// near: the x87 order of the tests.
int render_TOC(RENTRY *e)
{
    D3DVECTOR p;
    float r;
    RVIEW *v;
    int i;
    float nr;
    D3DXVECTOR3 lo;
    D3DXVECTOR3 hi;
    D3DVECTOR c;
    D3DXMATRIX om;
    D3DVECTOR eye;
    D3DXMATRIX m;
    RPLANE back[0x20];
    RPLANE front[0x20];
    int nfront;
    int nback;
    int in;
    int j, k;
    int n;
    MESH *mesh;
    float x, y, z;
    RPLANESET *sets;
    RPLANE *pl;

    MatrixRow3((MATRIX *)&g_b808c8, (VECTOR *)&eye);
    VecToD3D(&p, &e->obj->pos);
    r = e->obj->radius * (1.0f / 65536.0f);
    if (g_NumPlaneSets && !g_Vpt.haveplane) {
        if (!InPlaneSets(g_PlaneSets, g_NumPlaneSets, &p, r)) {
            e->obj = 0;
            return 1;
        }
    } else if (g_Vpt.frustums && !g_Vpt.haveplane) {
        e->obj = 0;
        return 1;
    } else if (g_Vpt.haveplane
               && (g_Vpt.pt.x - p.x) * g_Vpt.nrm.x + (g_Vpt.pt.y - p.y) * g_Vpt.nrm.y
                  + (g_Vpt.pt.z - p.z) * g_Vpt.nrm.z > r) {
        if (!g_NumPlaneSets) {
            e->obj = 0;
            return 1;
        }
        if (!InPlaneSets(g_PlaneSets, g_NumPlaneSets, &p, r)) {
            e->obj = 0;
            return 1;
        }
    }
    for (i = 0, v = g_Views; i < g_NumViews; i++, v++) {
        if (v->obj == e->obj)
            continue;
        if (v->part[0] == 1 && !(g_ObjectMasks[v->obj - g_Objects2] & 0x80000000))
            continue;
        FPlaceMatrix(&m, &v->obj->place);
        in = 0;
        DrawModel((DFINT)v->part, (DFINT)&m, (DFINT)&eye, (DFINT)back, (DFINT)&nback, (DFINT)front, (DFINT)&nfront);
        if (nback >= 0x20 || nfront >= 0x20) {
            OutputDebugStringA("render_TOC() : too many planes generated!\n");
            Ghw_Log("render_TOC() : too many planes generated!\n");
        }
        for (j = 0; j < nfront; j++) {
            pl = &front[j];
            if (p.z * pl->c + p.y * pl->b + p.x * pl->a + pl->d > 0.0f)
                break;
        }
        if (j >= nfront)
            continue;
        nr = -r;
        for (j = 0; j < nback; j++) {
            pl = &back[j];
            x = p.z * pl->c + p.y * pl->b + p.x * pl->a + pl->d;
            if (x < 0.0f)
                in = 1;
            if (x > nr)
                break;
        }
        if (j >= nback) {
            n = v->unknown10;
            if (!n) {
                e->obj = 0;
                return 1;
            }
            if (InPlaneSets((RPLANESET *)v->unknown0c, n, &p, r))
                continue;
            e->obj = 0;
            return 1;
        }
        if (!in)
            continue;
        mesh = e->obj->model->mesh;
        lo.x = (float)-mesh->miny * (1.0f / 65536.0f);
        lo.y = MESHMINZ(mesh) * (1.0f / 65536.0f);
        lo.z = mesh->minx * (1.0f / 65536.0f);
        hi.x = (float)-mesh->maxy * (1.0f / 65536.0f);
        hi.y = MESHMAXZ(mesh) * (1.0f / 65536.0f);
        hi.z = mesh->maxx * (1.0f / 65536.0f);
        FPlaceMatrix(&om, &e->obj->place);
        for (k = 0; k < 8; k++) {
            x = k & 1 ? lo.x : hi.x;
            y = k & 2 ? lo.y : hi.y;
            z = k & 4 ? lo.z : hi.z;
            c.x = om._31 * z + om._11 * x + om._21 * y + om._41;
            c.y = om._32 * z + om._12 * x + om._22 * y + om._42;
            c.z = om._33 * z + om._13 * x + om._23 * y + om._43;
            for (j = 0; j < nback; j++) {
                pl = &back[j];
                if (c.z * pl->c + c.y * pl->b + c.x * pl->a + pl->d > 0.0f)
                    break;
            }
            if (j < nback)
                break;
        }
        if (k < 8)
            continue;
        n = v->unknown10;
        if (!n) {
            e->obj = 0;
            return 1;
        }
        sets = (RPLANESET *)v->unknown0c;
        for (k = 0; k < n; k++, sets++) {
            pl = sets->planes;
            for (j = 0; j < sets->num; j++, pl++) {
                if (p.z * pl->c + p.x * pl->a + p.y * pl->b + pl->d < nr)
                    break;
            }
            if (j >= sets->num)
                break;
        }
        if (k < n)
            continue;
        e->obj = 0;
        return 1;
    }
    g_Vpt.count++;
    return 0;
}

// A point of the part, moved by the place of the object.
inline D3DXVECTOR3 VptPoint(D3DXVECTOR3 *v)
{
    D3DXVECTOR3 r;

    r.x = v->z * g_Vpt.m._31 + v->y * g_Vpt.m._21 + v->x * g_Vpt.m._11 + g_Vpt.m._41;
    r.y = v->z * g_Vpt.m._32 + v->y * g_Vpt.m._22 + v->x * g_Vpt.m._12 + g_Vpt.m._42;
    r.z = v->x * g_Vpt.m._13 + v->z * g_Vpt.m._33 + v->y * g_Vpt.m._23 + g_Vpt.m._43;
    return r;
}

// 0x5226b0: render_VPT: the rooms that can be seen through the portals of
// the model of g_Vpt.obj from the room room, inside the volume of the
// nclip planes clip. Each portal that faces the eye makes a new volume
// (its edges, the planes of clip that cut it and its own plane); the
// volumes are kept (g_PlaneSets, g_ViewSets) and the search goes on in
// the room behind the portal.
// near: the x87 order of the products.
// The nearcheck FIELD and BIAS findings are the order of the terms
// of the sums (the same fields; only the rounding can change). Retail
// copies the planes to g_FrustumPlanes element by element and reads
// g_NumFrustumPlanes again in each step; ours makes `rep movs`.
int render_VPT(int room, RPLANE *clip, int nclip)
{
    int i;
    RPORTAL *part;
    unsigned char kind;
    RPORTALFACE *f;
    D3DXVECTOR3 v;
    D3DXVECTOR3 n;
    float dot;
    unsigned int mask;
    int other;
    int nv;
    int np;
    int j, k, c, q;
    int in;
    unsigned short e;
    D3DXVECTOR3 a, b, u, w, nrm;
    float len;
    D3DXVECTOR3 p0, pn;
    unsigned short edges[0x80];
    RPLANE planes[0x40];
    D3DXVECTOR3 tv[0x10];

    if (g_Vpt.depth > 10)
        return 0;
    for (i = 0; i < g_Vpt.nparts; i++) {
        part = &g_Vpt.parts[i];
        kind = part->kind;
        if (room) {
            if (kind != 3 && kind != 2 && kind != 5)
                continue;
            if (part->b != room && part->a != room)
                continue;
        } else if (kind != 2) {
            continue;
        }
        f = part->faces;
        v = VptPoint(&part->verts[f->v]);
        n.x = part->planes[f->plane].a * g_Vpt.m._11 + part->planes[f->plane].c * g_Vpt.m._31
              + part->planes[f->plane].b * g_Vpt.m._21;
        n.y = part->planes[f->plane].a * g_Vpt.m._12 + part->planes[f->plane].c * g_Vpt.m._32
              + part->planes[f->plane].b * g_Vpt.m._22;
        n.z = part->planes[f->plane].a * g_Vpt.m._13 + part->planes[f->plane].c * g_Vpt.m._33
              + part->planes[f->plane].b * g_Vpt.m._23;
        v.x = v.x - g_Vpt.eye.x;
        v.y = v.y - g_Vpt.eye.y;
        v.z = v.z - g_Vpt.eye.z;
        dot = v.x * n.x + v.z * n.z + v.y * n.y;
        if ((room && part->a == room ? -dot : dot) > 0.0f) {
            if (kind == 2 && room && room == g_Vpt.room) {
                g_Vpt.haveplane = 1;
                g_Vpt.pt.x = v.x + g_Vpt.eye.x;
                g_Vpt.pt.y = g_Vpt.eye.y + v.y;
                g_Vpt.pt.z = g_Vpt.eye.z + v.z;
                g_Vpt.nrm.x = n.x;
                g_Vpt.nrm.y = n.y;
                g_Vpt.nrm.z = n.z;
                g_Vpt.mask |= 1;
                if (g_Vpt.recurse && g_Vpt.depth < 1) {
                    g_Vpt.depth++;
                    render_VPT(0, clip, nclip);
                    g_Vpt.depth--;
                }
            }
            continue;
        }
        nv = part->nverts;
        for (j = 0; j < nv; j++)
            tv[j] = VptPoint(&part->verts[j]);
        mask = 0;
        for (k = 0; k < nclip; k++) {
            in = 0;
            for (j = 0; j < nv; j++) {
                if (tv[j].z * clip[k].c + tv[j].x * clip[k].a + tv[j].y * clip[k].b + clip[k].d < 0.0f) {
                    mask |= 1 << k;
                    in++;
                }
            }
            if (in >= nv)
                break;
        }
        if (k < nclip)
            continue;
        other = part->a;
        if (other == room)
            other = part->b;
        g_Vpt.mask |= 1 << other;
        np = 0;
        for (j = 0, f = part->faces; j < part->nfaces; j++, f++) {
            for (c = 0; c < 3; c++) {
                e = f->edges[c];
                for (q = 0; q < np; q++) {
                    if (!((edges[q] ^ e) & 0x7fff)) {
                        edges[q--] = edges[--np];
                        break;
                    }
                }
                if (q >= np)
                    edges[np++] = e;
            }
        }
        for (j = 0; j < np; j++) {
            e = edges[j];
            a = VptPoint(&part->verts[e & 0xff]);
            b = VptPoint(&part->verts[(e >> 8) & 0x7f]);
            u.x = b.x - a.x;
            u.y = b.y - a.y;
            u.z = b.z - a.z;
            w.x = g_Vpt.eye.x - a.x;
            w.y = g_Vpt.eye.y - a.y;
            w.z = g_Vpt.eye.z - a.z;
            if (dot > 0.0f) {
                if (e & 0x8000)
                    D3DXVec3Cross(&nrm, &u, &w);
                else
                    D3DXVec3Cross(&nrm, &w, &u);
            } else {
                if (e & 0x8000)
                    D3DXVec3Cross(&nrm, &w, &u);
                else
                    D3DXVec3Cross(&nrm, &u, &w);
            }
            len = D3DXVec3Length(&nrm);
            if (len != 0.0f) {
                len = 1.0f / len;
                nrm.x = len * nrm.x;
                nrm.y = len * nrm.y;
                nrm.z = len * nrm.z;
            } else {
                nrm.x = nrm.y = nrm.z = 0.0f;
            }
            planes[j].a = nrm.x;
            planes[j].b = nrm.y;
            planes[j].c = nrm.z;
            planes[j].d = -D3DXVec3Dot(&a, &nrm);
        }
        for (k = 0; k < nclip; k++) {
            if (mask & 1 << k)
                planes[np++] = clip[k];
        }
        f = part->faces;
        p0 = VptPoint(&part->verts[f->v]);
        pn.x = part->planes[f->plane].a * g_Vpt.m._11 + part->planes[f->plane].c * g_Vpt.m._31
               + part->planes[f->plane].b * g_Vpt.m._21;
        pn.y = part->planes[f->plane].a * g_Vpt.m._12 + part->planes[f->plane].c * g_Vpt.m._32
               + part->planes[f->plane].b * g_Vpt.m._22;
        pn.z = part->planes[f->plane].a * g_Vpt.m._13 + part->planes[f->plane].c * g_Vpt.m._33
               + part->planes[f->plane].b * g_Vpt.m._23;
        if (dot > 0.0f) {
            planes[np].a = pn.x;
            planes[np].b = pn.y;
            planes[np].c = pn.z;
            planes[np].d = -(pn.z * p0.z + pn.y * p0.y + pn.x * p0.x);
        } else {
            planes[np].a = -pn.x;
            planes[np].b = -pn.y;
            planes[np].c = -pn.z;
            planes[np].d = pn.z * p0.z + pn.y * p0.y + pn.x * p0.x;
        }
        np++;
        if (np >= 0x40) {
            OutputDebugStringA("render_VPT() : too many planes generated!\n");
            Ghw_Log("render_VPT() : too many planes generated!\n");
        }
        if (room && (kind == 2 || kind == 5)) {
            if (g_Vpt.frustums) {
                if (kind == 5) {
                    for (q = 0; q < g_NumVehLinks; q++) {
                        if (g_VehLinks[q].obj == g_Vpt.obj && g_VehLinks[q].index == i)
                            break;
                    }
                    if (q < g_NumVehLinks && g_NumLinkList < 0x10)
                        g_LinkList[g_NumLinkList++] = &g_VehLinks[q];
                } else {
                    for (q = 0; q < np; q++)
                        g_FrustumPlanes[g_NumFrustumPlanes + q] = planes[q];
                    g_PlaneSets[g_NumPlaneSets].num = np;
                    g_PlaneSets[g_NumPlaneSets].planes = &g_FrustumPlanes[g_NumFrustumPlanes];
                    g_NumPlaneSets++;
                    g_NumFrustumPlanes += np;
                    if (g_NumPlaneSets >= 0x200) {
                        sprintf(g_VptMsg, "render_VPT() : too many global frustums generated! [%ld]\n", g_NumPlaneSets);
                        OutputDebugStringA(g_VptMsg);
                        Ghw_Log(g_VptMsg);
                    }
                    if (g_NumFrustumPlanes >= 0x800) {
                        sprintf(g_VptMsg, "render_VPT() : too many global frustum planes generated! [%ld]\n",
                                g_NumFrustumPlanes);
                        OutputDebugStringA(g_VptMsg);
                        Ghw_Log(g_VptMsg);
                    }
                }
                if (!g_Vpt.recurse)
                    continue;
            } else {
                if (kind == 5 || !g_Vpt.viewthrus)
                    continue;
                for (q = 0; q < np; q++)
                    g_ViewPlanes[g_NumViewPlanes + q] = planes[q];
                g_ViewSets[g_NumViewSets].num = np;
                g_ViewSets[g_NumViewSets].planes = &g_ViewPlanes[g_NumViewPlanes];
                g_NumViewSets++;
                g_NumViewPlanes += np;
                if (g_NumViewSets >= 0x200) {
                    sprintf(g_VptMsg, "render_VPT() : too many global viewthrus generated! [%ld]\n", g_NumViewSets);
                    OutputDebugStringA(g_VptMsg);
                    Ghw_Log(g_VptMsg);
                }
                if (g_NumViewPlanes >= 0x800) {
                    sprintf(g_VptMsg, "render_VPT() : too many global viewthru planes generated! [%ld]\n",
                            g_NumViewPlanes);
                    OutputDebugStringA(g_VptMsg);
                    Ghw_Log(g_VptMsg);
                }
                continue;
            }
        }
        g_Vpt.depth++;
        render_VPT(other, planes, np);
        g_Vpt.depth--;
    }
    return 0;
}

// 0x523370
void PrepareRender(void)
{
    FindVehicleParts();
    LinkVehicleParts();
    MarkVehicleParts();
}

// 0x523380: which kinds of parts (1, 2, 5) the models of the vehicles
// have.
void MarkVehicleParts(void)
{
    int i, j;
    OBJECT *o;
    MODEL *m;
    char *p;

    for (i = 0; i < g_NumObjects2; i++) {
        o = &g_Objects2[i];
        if (o->used && o->def && o->def->category == 5 && o->model && MODELPARTS(o->model)) {
            m = o->model;
            OBJBYTE(o, 0x1e4) = 0;
            OBJBYTE(o, 0x1e5) = 0;
            OBJBYTE(o, 0x1e6) = 0;
            OBJBYTE(o, 0x1e7) = 0;
            for (j = 0; j < MODELNUMPARTS(m); j++) {
                p = MODELPARTS(m) + j * 0x3c;
                if (*p == 2)
                    OBJBYTE(o, 0x1e5) = 1;
                if (*p == 5)
                    OBJBYTE(o, 0x1e6) = 1;
                if (*p == 1)
                    OBJBYTE(o, 0x1e4) = 1;
            }
        }
    }
}

// 0x523450: links the parts of kind 2 of two vehicles that are nearer
// than 0.8 (the parts become of kind 5) and removes them from the list.
// near (wave 5): the same size and instructions; only the place of one
// instruction is different. Retail stores the copy of the pointer to
// pos.x of part i (`mov %esi,-0x18(%ebp)`) before the start values of the
// pointers to pos.z and pos.y, ours after them. The body is in the inner
// loop (retail's layout), with the pointers a and b and the local n.
// Tried: the place of `a =` and `b =` (before the loops, before or after
// dx), g_VehParts[i] or a-> for each difference and for the test of obj:
// they change the bias of the pointer of j and the order of the start
// values, but none gives retail's order.
void LinkVehicleParts(void)
{
    int i, j;
    VEHLINK *l;
    VEHPART *a, *b;
    int n;
    float dx, dy, dz;

    g_NumVehLinks = 0;
    for (i = 0; i < g_NumVehParts; i++) {
        for (j = i + 1; j < g_NumVehParts; j++) {
            a = &g_VehParts[i];
            dx = a->pos.x - g_VehParts[j].pos.x;
            b = &g_VehParts[j];
            dy = a->pos.y - b->pos.y;
            dz = a->pos.z - b->pos.z;
            if ((float)sqrt(dx * dx + dy * dy + dz * dz) > 0.8f
                || a->obj == b->obj)
                continue;
            l = &g_VehLinks[g_NumVehLinks++];
            l->obj = a->obj;
            l->obj2 = b->obj;
            l->index = a->index;
            l->index2 = b->index;
            l->b = (unsigned char)a->parts[a->index * 0x3c + 1];
            l->b2 = (unsigned char)b->parts[b->index * 0x3c + 1];
            l = &g_VehLinks[g_NumVehLinks++];
            l->obj = b->obj;
            l->obj2 = a->obj;
            l->index = b->index;
            l->index2 = a->index;
            l->b = (unsigned char)b->parts[b->index * 0x3c + 1];
            l->b2 = (unsigned char)a->parts[a->index * 0x3c + 1];
            a->parts[a->index * 0x3c] = 5;
            b->parts[b->index * 0x3c] = 5;
            n = g_NumVehParts - 1;
            if (j != n)
                g_VehParts[j] = g_VehParts[n];
            g_NumVehParts = n - 1;
            if (i != g_NumVehParts)
                *a = g_VehParts[g_NumVehParts];
            i--;
            break;
        }
    }
}

// 0x523690: the parts of kind 2 of the models of the vehicles, with their
// place in the world.
void FindVehicleParts(void)
{
    int i, j;
    OBJECT *o;
    MODEL *m;
    char *p;
    VEHPART *v;
    D3DXMATRIX mat;
    D3DXVECTOR3 pos;

    g_NumVehParts = 0;
    for (i = 0; i < g_NumObjects2; i++) {
        o = &g_Objects2[i];
        if (o->used && o->def && o->def->category == 5 && o->model && MODELPARTS(o->model)) {
            m = o->model;
            FPlaceMatrix(&mat, &o->place);
            for (j = 0; j < MODELNUMPARTS(m); j++) {
                p = MODELPARTS(m) + j * 0x3c;
                if (*p == 2) {
                    v = &g_VehParts[g_NumVehParts++];
                    v->obj = o;
                    v->model = m;
                    v->parts = MODELPARTS(m);
                    v->index = j;
                    pos.x = mat._31 * ((float *)p)[3] + mat._11 * ((float *)p)[1] + mat._21 * ((float *)p)[2] + mat._41;
                    pos.y = mat._32 * ((float *)p)[3] + mat._12 * ((float *)p)[1] + mat._22 * ((float *)p)[2] + mat._42;
                    pos.z = mat._33 * ((float *)p)[3] + mat._13 * ((float *)p)[1] + mat._23 * ((float *)p)[2] + mat._43;
                    v->pos = pos;
                }
            }
        }
    }
}

RENTRY g_RenderList[4000];                                   // 0xdac750
extern int g_HiddenParts;                                    // 0x96d1c0 (effects.cpp)

// 0x523810 (near: retail reads the number of the parts of the type
// again through a copy of obj (mov esi,edx; mov 0x24(edx),eax), and puts
// the block of the two passes after the loop. Tried: an inline function
// for the number of the parts (no change), the arms of `if (e->flags &
// 1)` and of `if (pass)` the other way round (the block stays in the
// loop, and the sums of max change)): draws the objects of the list, with the shadows that fall on
// them. An object with the flag 1 is drawn in two passes (the part 0 in
// the lights of the objects, then the other parts in the lights of the
// world).
void DrawRenderList(void)
{
    RENTRY *e;
    OBJECT *obj;
    OBJECT *lit;
    MODEL *model;
    VECTOR min, max;
    int t0, u0, v0;
    int t1, u1, v1;
    int mask;
    int pass;
    int reflect;
    int last;
    int bits;
    int i, k;
    unsigned int held;
    int r;

    g_HiddenParts = 0;
    SetObjectLight();
    SetUnknownb7fefc(1.0f);
    for (i = 0; i < g_d99168; i++) {
        e = &g_RenderList[i];
        obj = e->obj;
        if (!obj)
            continue;
        mask = g_ObjectMasks[obj - g_Objects2];
        if (OBJBYTE(obj->def, 0x791))
            mask |= -1 << OBJBYTE(obj->def, 0x791);
        model = obj->model;
        SetLightView((DFINT)obj, 0);
        for (pass = 0; pass < 2; pass++) {
            if (e->flags & 1) {
                if (pass) {
                    g_HiddenParts = ~mask | 1;
                    SetWorldLight();
                } else {
                    g_HiddenParts = ~mask | 0xfffffffe;
                    SetObjectLight();
                }
            } else {
                if (pass)
                    continue;
                g_HiddenParts = ~mask;
                SetObjectLight();
            }
            reflect = 0;
            if (g_Reflecting && MESHMINZ(model->mesh) + obj->pos.z < g_Sky.water - 0x4000) {
                PushGMatrix(&g_ReflectMatrix);
                reflect = 1;
            }
            SetGSys3(DrawPlayerIn, obj, 0);
            r = obj->radius;
            min.x = obj->pos.x - r;
            min.y = obj->pos.y - r;
            min.z = obj->pos.z - r;
            max.x = r + obj->pos.x;
            max.y = r + obj->pos.y;
            max.z = obj->pos.z + r;
            if (g_ShadowDetail > 1 && !reflect) {
                if (FindLitShadows(&obj->pos, r)) {
                    SetBoxLights(&min, &max);
                    DrawObject(obj, e->frame, e->clip);
                    DisableFoundLights();
                    ShadowLightsOff();
                    last = pass > 0;
                    while (NextLitShadow(&lit, last)) {
                        if (pass > 0) {
                            bits = 0;
                            for (k = 0; k < 4; k++) {
                                held = OBJINT(lit, 0x234 + k * 4);
                                if (held && &g_Objects2[held >> 20] == obj)
                                    bits |= 1 << ((held >> 12) & 0x1f);
                            }
                            g_HiddenParts = ~(bits & mask) | 1;
                        }
                        GetGClip(&t0, &u0, &v0);
                        DrawObject(obj, e->frame, e->clip);
                        GetGClip(&t1, &u1, &v1);
                        g_da0744 += t1 - t0;
                        g_d96910++;
                    }
                    ShadowLightsOn();
                } else {
                    SetBoxLights(&min, &max);
                    DrawObject(obj, e->frame, e->clip);
                }
            } else {
                SetBoxLights(&min, &max);
                DrawObject(obj, e->frame, e->clip);
                if (reflect)
                    PopGState();
            }
        }
    }
    SetLightView(0, 0);
}

// 0x523b50: the lights of obj: those of the vehicle that holds it, or
// those of its place.
// near: the registers of the arguments of 0x540c80 (retail: z eax, y ecx,
// x edx; ours: edx, eax, ecx). The local r gives the last sum of retail.
// Tried without result: the depth in a local, a pointer to the position.
void SetObjectLights(OBJECT *obj)
{
    OBJECT *c;
    MODEL *m;
    VECTOR min, max;
    D3DXMATRIX mat;
    int r;

    if (OBJHELD(obj)) {
        int part;

        c = &g_Objects2[OBJHELD(obj) >> 20];
        m = c->model;
        part = (OBJHELD(obj) >> 12) & 0x1f;
        if (m) {
            FPlaceMatrix(&mat, &c->place);
            SetWorldLight();
            Unknown4fcbf0(m, &mat);
            SetLightView((DFINT)c, part);
        }
    } else {
        SetObjectLightAt(obj, DepthAt(obj->pos.x, obj->pos.y, obj->pos.z));
        SetLightView(0, 0);
    }
    r = obj->radius;
    min.x = obj->pos.x - r;
    min.y = obj->pos.y - r;
    min.z = obj->pos.z - r;
    max.x = obj->pos.x + r;
    max.y = obj->pos.y + r;
    max.z = obj->pos.z + r;
    SetBoxLights(&min, &max);
}

extern RENTRY g_RenderSoldiers[];                             // 0xd96960 (below)
extern "C" {
int BlockTileFlags(int x, int y);                            // 0x5407f0 (polytrnmp.cpp)
int Distance(int adx, int ady, int adz);                     // 0x55e6a0 (fixmath.cpp)
void ResetUnknownb807b8(void);                               // 0x4fcbe0 (render1.h)
}
#define OBJKIND164(o) (*(int *)((char *)(o) + 0x164))
#define CAMEYE (*(VECTOR *)(g_Camera + 4))                  // 0x715934

// 0x523c30: draws the rounds of the frame (with the shadows that fall on
// them) and then the soldiers; a soldier far from the eye fades out
// faster when he is in the cover of the tiles near him (a camouflage).
void DrawRoundsAndSoldiers(void)
{
    int i;
    RENTRY *e;
    int fade;
    OBJECT *obj;
    int reflect;
    int x, y;
    int d;
    int kind;
    int dx, dy, dz;

    g_HiddenParts = 0;
    SetUnknownb7fefc(1.0f);
    for (i = 0; i < g_d99214; i++) {
        e = (RENTRY *)&g_RenderRounds[i];
        if (!OBJHELD(e->obj) && render_TOC(e))
            continue;
        obj = e->obj;
        if (!obj)
            continue;
        SetObjectLights(obj);
        reflect = 0;
        if (g_Reflecting && obj->pos.z - obj->radius < g_Sky.water) {
            PushGMatrix(&g_ReflectMatrix);
            reflect = 1;
        }
        if (g_ShadowDetail > 2 && !reflect && obj->def && FindLitShadows(&obj->pos, obj->radius)) {
            OBJECT *lit;

            DrawObject(obj, e->frame, e->clip);
            DisableFoundLights();
            ShadowLightsOff();
            reflect = OBJHELD(obj) != 0;
            while (NextLitShadow(&lit, reflect)) {
                if (OBJHELD(lit) == OBJHELD(obj))
                    DrawObject(obj, e->frame, e->clip);
            }
            ShadowLightsOn();
        } else {
            DrawObject(obj, e->frame, e->clip);
            if (reflect)
                PopGState();
        }
    }
    for (i = 0; i < g_d99164; i++) {
        e = &g_RenderSoldiers[i];
        if (!OBJHELD(e->obj) && render_TOC(e))
            continue;
        obj = e->obj;
        if (!obj)
            continue;
        SetObjectLights(obj);
        SetLightView2((DFINT)obj, 0);
        fade = 1;
        if (obj->carrier) {
            fade = 0;
        } else {
            int t = 2;

            x = obj->pos.x;
            y = obj->pos.y;
            if (BlockTileFlags(x - 0x8000, y - 0x8000))
                t = 3;
            if (BlockTileFlags(x - 0x8000, y + 0x8000))
                t++;
            if (BlockTileFlags(x + 0x8000, y + 0x8000))
                t++;
            if (BlockTileFlags(x + 0x8000, y - 0x8000))
                t++;
            if (BlockTileFlags(x + 0xc000, y))
                t++;
            if (BlockTileFlags(x - 0xc000, y))
                t++;
            if (BlockTileFlags(x, y + 0xc000))
                t++;
            if (BlockTileFlags(x, y - 0xc000))
                t++;
            float f = t * 0.1f;

            dx = abs(obj->pos.x - CAMEYE.x);
            dy = abs(obj->pos.y - CAMEYE.y);
            dz = abs(obj->pos.z - CAMEYE.z);
            d = Distance(dx, dy, dz);
            kind = OBJKIND164(obj);
            if (kind == 0xe || kind >= 0x3c && kind <= 0x43) {
                if (d >= 0x500000) {
                    float s = (d - 0x500000) * (1.0f / 7864320.0f);

                    if (s > 1.0f)
                        s = 1.0f;
                    SetUnknownb7fefc(1.0f - (float)sin(s * f * 1.570795f) * 0.85f);
                    Ghw_SetStageOverride(6, 1);
                }
            } else if (kind == 0xd || kind >= 0x34 && kind <= 0x3b) {
                if (d >= 0xc80000) {
                    float s = (d - 0xc80000) * (1.0f / 26214400.0f);

                    if (s > 1.0f)
                        s = 1.0f;
                    SetUnknownb7fefc(1.0f - (float)sin(s * f * 1.570795f) * 0.7f);
                    Ghw_SetStageOverride(6, 1);
                }
            } else if (d >= 0x1900000) {
                float s = (d - 0x1900000) * (1.0f / 39321600.0f);

                if (s > 1.0f)
                    s = 1.0f;
                SetUnknownb7fefc(1.0f - (float)sin(s * f * 1.570795f) * 0.39999998f); // retail: 0x3ecccccc, not 0.4f
                Ghw_SetStageOverride(6, 1);
            }
        }
        DrawObject(e->obj, e->frame, e->clip);
        if (fade) {
            SetUnknownb7fefc(1.0f);
            Ghw_SetStageOverride(6, -1);
        }
    }
    SetLightView(0, 0);
    SetLightView2(0, 0);
    ResetUnknownb807b8();
}

// 0x5240b0: a quad over the whole view in the colour color; mode selects
// the blend (0: material 3, 1 and 2: material 2).
// near: retail's frame has one more float slot (-0x4): it stores right
// there (fsts), pops it into v[1].x and copies the slot into v[3].x with
// an integer move. Tried: a float local t ("v[1].x = t = ...; v[3].x =
// t;", "v[1].x = v[3].x = t"), "v[3].x = v[1].x = ...", "v[3].x =
// v[1].x" and the reverse (VC6 gives the same code for each).
void DrawViewQuad(DFINT a, int b, int c, DWORD color, int mode)
{
    static RVERTS<4> s;
    RVERTEX *v = s.v;
    RECT r;

    Ghw_GetViewport(&r);
    v[2].x = v[0].x = (float)r.left;
    v[1].y = v[0].y = (float)r.top;
    v[1].x = v[3].x = (float)r.right;
    v[3].y = v[2].y = (float)r.bottom;
    v[0].z = v[1].z = v[2].z = v[3].z = 0.5f;
    v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1.0f;
    v[0].diffuse = v[1].diffuse = v[2].diffuse = v[3].diffuse = color;
    v[0].specular = v[1].specular = v[2].specular = v[3].specular = 0;
    switch (mode) {
    case 0:
        Ghw_SelectMaterial(Ghw_GetMaterial(3), 0x300000);
        break;
    case 1:
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
        break;
    case 2:
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
        break;
    }
    Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)v, 4);
}

// The lights of the world that texcache.cpp's Unknown4fcb70 sets (0x60
// bytes; shadow.cpp gives it all zero).
struct WORLDLIGHT {
    int unknown00;
    float r0, g0, b0, a0;                       // +0x04
    int unknown14;                              // +0x14
    char unknown18[0x38 - 0x18];
    float r1, g1, b1, a1;                       // +0x38
    float r2, g2, b2, a2;                       // +0x48
    float unknown58;                            // +0x58
    int unknown5c;
};

// 0x524200: the lights of the world for obj (SetObjectLight): the first
// colour by the light of obj (0x10000 - light / 2) and, when obj is under a
// roof (OBJECT +0x220), by the part of the four lines from it to the sky
// that nothing blocks. The first change of obj->pos.z is done through a
// pointer local to the field: VC6 then reads the field again and does not
// use the value that it copied to p.z.
void SetObjectLightAt(OBJECT *obj, int light)
{
    VECTOR p;
    WORLDLIGHT l;
    int c;
    int n;
    float f;
    int *z;

    p.x = obj->pos.x;
    p.y = obj->pos.y;
    p.z = obj->pos.z;
    z = &obj->pos.z;
    memset(&l, 0, sizeof(l));
    l.unknown00 = 1;
    c = g_Sky.fades[5].cur;
    light = 0x10000 - (light >> 1);
    n = 4;
    if (OBJINT(obj, 0x220)) {
        p.z += 0x640000;
        p.x -= 0x320000;
        *z += OBJINT(obj, 0x270);
        n -= !VisibleParts(obj, obj, &obj->pos, &p, 0, 1, 0);
        n -= !VisibleParts(obj, obj, &obj->pos, &p, 0x4000, 1, 0);
        n -= !VisibleParts(obj, obj, &obj->pos, &p, -0x4000, 1, 0);
        obj->pos.z -= OBJINT(obj, 0x270);
    }
    f = n * light * (1.0f / (4.0f * 65536.0f * 255.0f));
    l.r0 = ((unsigned char *)&c)[2] * f;
    l.g0 = ((unsigned char *)&c)[1] * f;
    l.b0 = (c & 0xff) * f;
    c = g_Sky.fades[6].cur;
    l.r1 = ((unsigned char *)&c)[2] * (1.0f / 255.0f);
    l.g1 = ((unsigned char *)&c)[1] * (1.0f / 255.0f);
    l.b1 = (c & 0xff) * (1.0f / 255.0f);
    c = g_Sky.fades[7].cur;
    l.r2 = ((unsigned char *)&c)[2] * (1.0f / 255.0f);
    l.g2 = ((unsigned char *)&c)[1] * (1.0f / 255.0f);
    l.b2 = (c & 0xff) * (1.0f / 255.0f);
    if (g_PlayerState.unknown22c && !g_CamMode) {
        float r;
        float g;
        float b;

        r = ((unsigned char *)&g_Sky.fades[8].cur)[2] * (1.0f / 400.0f);
        l.r1 = l.r1 * 0.25f + r;
        g = ((unsigned char *)&g_Sky.fades[8].cur)[1] * (1.0f / 400.0f);
        l.g1 = l.g1 * 0.25f + g;
        b = (g_Sky.fades[8].cur & 0xff) * (1.0f / 400.0f);
        l.b1 = l.b1 * 0.25f + b;
        l.r2 = l.r2 * 0.25f + r;
        l.g2 = l.g2 * 0.25f + g;
        l.b2 = l.b2 * 0.25f + b;
    }
    l.unknown58 = 1.0f;
    Unknown4fcb70(&l);
}

// 0x5244a0: the three colours of the objects in the lights of the world,
// with a quarter of their light and the colour of the flash added when it
// is on.
void SetObjectLight(void)
{
    WORLDLIGHT l;
    int c;

    memset(&l, 0, sizeof(l));
    l.unknown00 = 1;
    c = g_Sky.fades[5].cur;
    l.r0 = ((unsigned char *)&c)[2] * (1.0f / 255.0f);
    l.g0 = ((unsigned char *)&c)[1] * (1.0f / 255.0f);
    l.b0 = (c & 0xff) * (1.0f / 255.0f);
    c = g_Sky.fades[6].cur;
    l.r1 = ((unsigned char *)&c)[2] * (1.0f / 255.0f);
    l.g1 = ((unsigned char *)&c)[1] * (1.0f / 255.0f);
    l.b1 = (c & 0xff) * (1.0f / 255.0f);
    c = g_Sky.fades[7].cur;
    l.r2 = ((unsigned char *)&c)[2] * (1.0f / 255.0f);
    l.g2 = ((unsigned char *)&c)[1] * (1.0f / 255.0f);
    l.b2 = (c & 0xff) * (1.0f / 255.0f);
    if (g_PlayerState.unknown22c && !g_CamMode) {
        float r;
        float g;
        float b;

        r = ((unsigned char *)&g_Sky.fades[8].cur)[2] * (1.0f / 640.0f);
        l.r1 = l.r1 * 0.25f + r;
        g = ((unsigned char *)&g_Sky.fades[8].cur)[1] * (1.0f / 640.0f);
        l.g1 = l.g1 * 0.25f + g;
        b = (g_Sky.fades[8].cur & 0xff) * (1.0f / 640.0f);
        l.b1 = l.b1 * 0.25f + b;
        l.r2 = l.r2 * 0.25f + r;
        l.g2 = l.g2 * 0.25f + g;
        l.b2 = l.b2 * 0.25f + b;
    }
    l.unknown58 = 1.0f;
    Unknown4fcb70(&l);
}

// 0x524670: the two colours of the world in the lights of the world, with a
// quarter of their light and the colour of the flash added when it is on.
void SetWorldLight(void)
{
    WORLDLIGHT l;
    int c;

    memset(&l, 0, sizeof(l));
    l.unknown00 = 0;
    l.unknown14 = 0;
    c = g_Sky.fades[0].cur;
    l.r1 = ((unsigned char *)&c)[2] * (1.0f / 255.0f);
    l.g1 = ((unsigned char *)&c)[1] * (1.0f / 255.0f);
    l.b1 = (c & 0xff) * (1.0f / 255.0f);
    c = g_Sky.fades[2].cur;
    l.r2 = ((unsigned char *)&c)[2] * (1.0f / 255.0f);
    l.g2 = ((unsigned char *)&c)[1] * (1.0f / 255.0f);
    l.b2 = (c & 0xff) * (1.0f / 255.0f);
    if (g_PlayerState.unknown22c && !g_CamMode) {
        float r;
        float g;
        float b;

        r = ((unsigned char *)&g_Sky.fades[8].cur)[2] * (1.0f / 640.0f);
        l.r1 = l.r1 * 0.25f + r;
        g = ((unsigned char *)&g_Sky.fades[8].cur)[1] * (1.0f / 640.0f);
        l.g1 = l.g1 * 0.25f + g;
        b = (g_Sky.fades[8].cur & 0xff) * (1.0f / 640.0f);
        l.b1 = l.b1 * 0.25f + b;
        l.r2 = l.r2 * 0.25f + r;
        l.g2 = l.g2 * 0.25f + g;
        l.b2 = l.b2 * 0.25f + b;
    }
    l.unknown58 = 1.0f;
    Unknown4fcb70(&l);
}

// 0x5247f0 (near: as DrawReflection, retail pushes &g_ReflectMatrix before
// the float subtraction): draws the world from the camera cam: the frame, the rain, the
// objects, the sea, the scars, the particles, the water, and a quad of the
// colour of the water over the view when the camera is under the water.
void DrawWorld(RCAMERA *cam, int a)
{
    DWORD c;

    SetShadowTime(g_da0744, g_d96910);
    g_d99338 = g_d96910;
    g_d99210 = g_da0744;
    g_da0744 = 0;
    g_d96910 = 0;
#ifdef DFSRC_MODERN
    g_RenderScale = (g_Unknown9f20b8 * 0.33f + 0.34f) * display_LodScale(CAMINT(0x1c), CAMINT(0x20));
#else
    g_RenderScale = (g_Unknown9f20b8 * 0.33f + 0.34f) * (640.0f / CAMINT(0x1c));
#endif
    if (g_ShotFlags)
        g_RenderScale = 4.0f;
    ClearUnknownbe8b70();
    memset(&g_ReflectMatrix, 0, sizeof(g_ReflectMatrix));
    g_ReflectMatrix._11 = 0;
    g_ReflectMatrix._21 = 1.0f;
    g_ReflectMatrix._41 = 0.5f - g_Sky.water * (1.0f / 65536.0f);
    g_ReflectMatrix._31 = 0;
    g_ReflectMatrix._44 = 1.0f;
    g_ReflectMatrix = *FMulMatrix(&g_b808c8, &g_ReflectMatrix);
    g_Reflecting = 0;
    SetObjectLight();
    RenderFrame();
    DrawRain();
    if (g_Unknown715720 & 0x100000)
        DrawRainSplashes();
    FlushObjects();
    DrawRenderList();
    DrawRoundsAndSoldiers();
    DrawHulls();
    SetObjectLight();
    if (!(g_9f371c & 8) || g_ddd2bc)
        SetSeaView(0, g_ddd2bc);
    FlushObjects();
    DrawLightHalos(1);
    if (!(g_9f371c & 8) || g_ddd2bc)
        SetSeaView(1, g_ddd2bc);
    if (!(g_DebugFlags & 0x80000))
        DrawVisibleScars();
    DrawParticles();
    FlushObjects();
    if (g_Sky.water)
        DrawSunReflection();
    FlushObjects();
    if (cam->pos.z <= g_Sky.water) {
        c = g_Sky.unknown254;
        if (!g_GSysCaps.stageOps)
            c = (c >> 1) & 0x7f7f7f;
        DrawAlphaQuad(cam, (c >> 1) & 0x7f7f7f, 0x80);
    }
    SetEmissive(0xff404040);
    DrawSun();
    FlushObjects();
    SetEmissive(g_Sky.fades[8].cur);
    LightingOff();
}

// 0x5249f0: the views of the frame: the scale of the details, the views
// sorted by their distance (14 at most), then the objects of the three
// lists. a: not 0 for the reflection in the water.
void RenderViews(int a)
{
    RVIEW t;
    int n;
    int i;
    int j;

    g_d99164 = 0;
    g_d99168 = 0;
    g_d99214 = 0;
    g_NumViews = 0;
#ifdef DFSRC_MODERN
    g_RenderScale = (g_Unknown9f20b8 * 0.33f + 0.34f) * display_LodScale(g_Viewport.width, g_Viewport.height);
#else
    g_RenderScale = (g_Unknown9f20b8 * 0.33f + 0.34f) * (640.0f / g_Viewport.width);
#endif
    if (g_ShotFlags)
        g_RenderScale = 4.0f;
    AddViewObjects(0x2000000);
    n = g_NumViews;
    for (i = 0; i < n; i++) {
        for (j = 0; j < g_NumViews - 1; j++) {
            if (g_Views[j].dist < g_Views[j + 1].dist) {
                t = g_Views[j];
                g_Views[j] = g_Views[j + 1];
                g_Views[j + 1] = t;
            }
        }
    }
    if (g_NumViews > 14)
        g_NumViews = 14;
    FindVisibleRooms();
    if (!a) {
        AddObjects(g_Objects2, g_NumObjects2, 0x2000000, 0);
        AddObjects(g_Objects, g_NumObjects, 0x2000000, 0);
        AddObjects(g_ObjectsB, g_NumObjectsB, 0x2000000, 0);
    } else {
        AddObjects(g_Objects2, g_NumObjects2, 0, 0);
        AddObjects(g_Objects, g_NumObjects, 0, 0);
        AddObjects(g_ObjectsB, g_NumObjectsB, 0, 0);
    }
}

// 0x524b50: the world in the water, upside down.
// near: retail puts a push and two stores before the float subtraction.
// Tried without result: an inline function with a pointer to the matrix,
// the value in a local before the memset, volatile stores.
void DrawReflection(void)
{
    Unknown4fd330();
    SetObjectLight();
    memset(&g_ReflectMatrix, 0, sizeof(g_ReflectMatrix));
    g_ReflectMatrix._11 = 0;
    g_ReflectMatrix._21 = 1.0f;
    g_ReflectMatrix._41 = 0.5f - g_Sky.water * (1.0f / 65536.0f);
    g_ReflectMatrix._31 = 0;
    g_ReflectMatrix._44 = 1.0f;
    g_ReflectMatrix = *FMulMatrix(&g_b808c8, &g_ReflectMatrix);
    g_Reflecting = 1;
    DrawRenderList();
    DrawRoundsAndSoldiers();
    FlushObjects();
    if (g_Detail >= 3) {
        FindHulls();
        Nothing();
        DrawHulls();
        DrawParticles();
        FlushObjects();
        DrawLightHalos(1);
    }
}

// 0x524c10: not 0 when the bit of the object is set (and for an object
// out of the table).
int ObjectMask(OBJECT *obj, int bit)
{
    int i = obj - g_Objects2;

    if (i < 0)
        return 1;
    if (i > 0x4b0)
        return 1;
    return (g_ObjectMasks[i] & (1 << bit)) != 0;
}

// The start of render_VPT for obj: the eye and the place of obj, the
// parts of its model.
inline void VptStart(OBJECT *obj)
{
    MODEL *model = obj->model;

    MatrixRow3((MATRIX *)&g_b808c8, (VECTOR *)&g_Vpt.eye);
    FPlaceMatrix(&g_Vpt.m, &obj->place);
    g_Vpt.obj = obj;
    g_Vpt.parts = (RPORTAL *)MODELPARTS(model);
    g_Vpt.nparts = MODELNUMPARTS(model);
}

#define CAMPLANES ((RPLANE *)(g_Camera + 0x13c))             // 0x715a6c

// 0x524c70: the masks of the rooms of the objects that can be seen: from
// outside (through the portals of the objects with views), or from
// inside the static objects that hold the eye. near: the stores of the
// masks and the registers.
void FindVisibleRooms(void)
{
    int i;
    RENTRY *e;
    int k;
    int n;
    int start;
    OBJECT *objs[4];
    int plane[16];
    OBJECT *obj;
    RVIEW *v;
    int part;
    int j;
    MESH *mesh;
    int z;
    VEHLINK *l;

    memset(g_ObjectMasks, 0, 0x4b0 * sizeof(int));
    for (i = 0, v = g_Views; i < g_NumViews; i++, v++) {
        if (v->part[0] == 1)
            g_ObjectMasks[v->obj - g_Objects2] |= 0x40000000;
    }
    FindStaticHit((VECTOR *)(g_Camera + 4), plane, &n);
    g_Vpt.frustums = 0;
    g_Vpt.haveplane = 0;
    g_NumPlaneSets = 0;
    g_NumFrustumPlanes = 0;
    g_Vpt.viewthrus = 0;
    g_NumViewSets = 0;
    g_NumViewPlanes = 0;
    g_NumLinkList = 0;
    g_Vpt.unknown64 = 0;
    g_Vpt.unknown68 = 0;
    g_Vpt.count = 0;
    g_ddd2bc = 0;
    if (!plane[0]) {
        for (i = 0, v = g_Views; i < g_NumViews; i++, v++) {
            if (v->part[0] == 1)
                g_ObjectMasks[v->obj - g_Objects2] |= 0x80000000;
        }
        for (i = 0; i < g_d99168; i++) {
            e = &g_RenderList[i];
            obj = e->obj;
            k = obj - g_Objects2;
            if (!(g_ObjectMasks[k] & 0x40000000))
                continue;
            g_Vpt.viewthrus = 1;
            start = g_NumViewSets;
            VptStart(obj);
            g_Vpt.mask = 1;
            g_Vpt.depth = 0;
            g_Vpt.frustums = 0;
            g_Vpt.unknown74 = 1;
            g_Vpt.room = 0;
            g_Vpt.recurse = 0;
            render_VPT(0, CAMPLANES, 5);
            if (g_Vpt.unknown74)
                g_Vpt.mask |= 0x80000000;
            g_ObjectMasks[k] |= g_Vpt.mask;
            g_Vpt.viewthrus = 0;
            for (j = 0, v = g_Views; j < g_NumViews; j++, v++) {
                if (v->obj == e->obj && v->part[0] == 1) {
                    v->unknown0c = (DFINT)&g_ViewSets[start];
                    v->unknown10 = g_NumViewSets - start;
                }
            }
        }
        for (i = 0; i < g_d99168; i++) {
            e = &g_RenderList[i];
            k = e->obj - g_Objects2;
            if (!render_TOC(e) && !(g_ObjectMasks[k] & 0x40000000))
                g_ObjectMasks[k] = OBJBYTE(e->obj, 0x1e5) ? 0xfffffff : 1;
        }
        return;
    }
    for (j = 0; j < 4; j++)
        objs[j] = plane[j] & 0xffff ? &g_Objects2[(unsigned)plane[j] >> 20] : 0;
    for (j = 0; j < n; j++) {
        obj = objs[j];
        part = (plane[j] >> 12) & 0x1f;
        k = obj - g_Objects2;
        if (!obj)
            continue;
        VptStart(obj);
        g_Vpt.depth = 0;
        g_Vpt.frustums = 1;
        g_Vpt.mask = 1 << part;
        g_Vpt.unknown74 = 0;
        g_Vpt.room = part;
        g_Vpt.recurse = (obj->def->flags >> 27) & 1;
        render_VPT(part, CAMPLANES, 5);
        if (g_Vpt.unknown74)
            g_Vpt.mask |= 0x80000000;
        g_ObjectMasks[k] |= g_Vpt.mask;
        mesh = obj->model->mesh;
        z = obj->pos.z;
        if (MESHMAXZ(mesh) + z > g_Sky.water && MESHMINZ(mesh) + z < g_Sky.water)
            g_ddd2bc = 1;
    }
    for (i = 0; i < g_NumLinkList; i++) {
        l = g_LinkList[i];
        obj = l->obj2;
        part = l->b2;
        k = obj - g_Objects2;
        VptStart(obj);
        g_Vpt.mask = 1 << part;
        g_Vpt.depth = 0;
        g_Vpt.frustums = 1;
        g_Vpt.unknown74 = 0;
        g_Vpt.room = part;
        g_Vpt.recurse = (obj->def->flags >> 27) & 1;
        render_VPT(part, CAMPLANES, 5);
        if (g_Vpt.unknown74)
            g_Vpt.mask |= 0x80000000;
        g_ObjectMasks[k] |= g_Vpt.mask;
        if (g_ObjectMasks[k] & 0xffffffe) {
            z = obj->pos.z;
            if (z + OBJINT(obj, 0x270) + OBJINT(obj, 0x274) > g_Sky.water
                && z - OBJINT(obj, 0x274) + OBJINT(obj, 0x270) < g_Sky.water)
                g_ddd2bc = 1;
        }
    }
    for (i = 0; i < g_d99168; i++) {
        e = &g_RenderList[i];
        obj = e->obj;
        k = obj - g_Objects2;
        if (obj == objs[0] || obj == objs[1] || obj == objs[2] || obj == objs[3])
            continue;
        if (g_ObjectMasks[k] & 0xfffffff)
            continue;
        if (!obj || render_TOC(e))
            continue;
        if (e->flags & 1) {
            VptStart(e->obj);
            g_Vpt.mask = 1;
            g_Vpt.depth = 0;
            g_Vpt.frustums = 0;
            g_Vpt.unknown74 = 1;
            g_Vpt.room = 0;
            g_Vpt.recurse = 0;
            render_VPT(0, CAMPLANES, 5);
            if (g_Vpt.unknown74)
                g_Vpt.mask |= 0x80000000;
            g_ObjectMasks[k] |= g_Vpt.mask;
        } else {
            g_ObjectMasks[k] = 0xfffffff;
        }
    }
}

// 0x5253f0: the views of the frame (without the scale of the details of
// RenderViews), the objects of the three lists, the scars, the hulls and
// the rounds near the camera that are in the view.
void RenderFrame(void)
{
    RVIEW t;
    int n;
    int i;
    int j;
    OBJECT *r;
    int rad;
    int clip;
    int k;
    char *used;
    VECTOR out;

    g_d99164 = 0;
    g_d99168 = 0;
    g_d99214 = 0;
    g_NumViews = 0;
    AddViewObjects(0);
    n = g_NumViews;
    for (i = 0; i < n; i++) {
        for (j = 0; j < g_NumViews - 1; j++) {
            if (g_Views[j].dist < g_Views[j + 1].dist) {
                t = g_Views[j];
                g_Views[j] = g_Views[j + 1];
                g_Views[j + 1] = t;
            }
        }
    }
    if (g_NumViews > 14)
        g_NumViews = 14;
    FindVisibleRooms();
    AddObjects(g_Objects2, g_NumObjects2, 0, 0);
    AddObjects(g_Objects, g_NumObjects, 0, 0);
    AddObjects(g_ObjectsB, g_NumObjectsB, 0, 0);
    Unknown5382e0();
    FindVisibleScars();
    FindHulls();
    r = GetRounds();
    used = g_RoundUsed;
    for (k = 0; k < 0x200; k++, used++, r++) {
        if (!*used)
            continue;
        if (abs(r->pos.x - ((VECTOR *)(g_Camera + 4))->x) > g_Sky.fogdist)
            continue;
        if (abs(r->pos.y - ((VECTOR *)(g_Camera + 4))->y) > g_Sky.fogdist)
            continue;
        if (abs(r->pos.z - ((VECTOR *)(g_Camera + 4))->z) > g_Sky.fogdist)
            continue;
        if (r->delay <= 0 || (r->partmask & 1) || !r->used || !r->model)
            continue;
        rad = r->model->unknown60 << 2;
        TransformPoint((MATRIX *)(g_Camera + 0xbc), &r->pos, &out);
        if (abs(out.x) >= g_Sky.fogdist)
            continue;
        clip = ClipSphere((struct VIEW *)g_Camera, &out, rad);
        if (clip == 1)
            continue;
        g_RenderRounds[g_d99214].obj = r;
        g_RenderRounds[g_d99214].unknown04 = g_715ac0;
        g_RenderRounds[g_d99214].clip = clip;
        g_RenderRounds[g_d99214].x = (short)(out.x >> 16);
        g_RenderRounds[g_d99214].y = (short)(out.y >> 16);
        g_RenderRounds[g_d99214].z = out.z;
        g_d99214++;
    }
}

// The integer square root, rounded by the FPU (objtype.h's ISqrt).
inline int RenderSqrt(int n)
{
#ifdef DFSRC_NOASM
    n = dfsrc_isqrt(n);
#else
    __asm {
        fild n
        fsqrt
        fistp n
    }
#endif
    return n;
}

// (x * x + y * y + z * z) >> 16 with a 64-bit sum.
#pragma warning(disable: 4035)
inline int RenderLenSq(int x, int y, int z)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(x, x, y, y, z, z, 16, 0);
#else
    __asm {
        mov eax, x
        imul x
        mov ebx, eax
        mov ecx, edx
        mov eax, y
        imul y
        add ebx, eax
        adc ecx, edx
        mov eax, z
        imul z
        add eax, ebx
        adc edx, ecx
        shrd eax, edx, 16
    }
#endif
}
#pragma warning(default: 4035)


// near: the registers (retail: obj esi, the box values ebx, miny edi; ours
// obj edi, the box values esi, miny ebx). Tried without result: other
// names, the centre written in place of the minimum, a local for the box
// value.
// 0x525640: the centre (OBJECT
// +0x268) and the radius (+0x274) of the box
// of the model of obj, scaled by the scale of the object or of its
// definition.
void SetObjectBounds(OBJECT *obj)
{
    int scale = 0;
    int s;
    int *b;
    int minx, miny, minz;
    int maxx, maxy, maxz;
    int cx, cy, cz;
    int ex, ey, ez;

    if (!obj || !obj->model)
        return;
    if ((s = obj->unknown12c) != 0 || (s = obj->def->unknown184) != 0)
        scale = s;
    b = *(int **)((char *)obj->model + 0x84);
    minx = miny = minz = 0x40000000;
    maxx = maxy = maxz = 0xc0000000;
    if (b[6] < minx)
        minx = b[6];
    if (b[8] < miny)
        miny = b[8];
    if (b[10] < minz)
        minz = b[10];
    if (b[7] > maxx)
        maxx = b[7];
    if (b[9] > maxy)
        maxy = b[9];
    if (b[11] > maxz)
        maxz = b[11];
    cx = minx + ((maxx - minx) >> 1);
    cy = miny + ((maxy - miny) >> 1);
    cz = minz + ((maxz - minz) >> 1);
    ex = abs(maxx - cx) >> 4;
    ey = abs(maxy - cy) >> 4;
    ez = abs(maxz - cz) >> 4;
    OBJINT(obj, 0x268) = cx;
    OBJINT(obj, 0x26c) = cy;
    OBJINT(obj, 0x270) = cz;
    if (scale) {
        OBJINT(obj, 0x268) = FixedMul(OBJINT(obj, 0x268), scale);
        OBJINT(obj, 0x26c) = FixedMul(OBJINT(obj, 0x26c), scale);
        OBJINT(obj, 0x270) = FixedMul(OBJINT(obj, 0x270), scale);
        ex = FixedMul(ex, scale);
        ey = FixedMul(ey, scale);
        ez = FixedMul(ez, scale);
    }
    OBJINT(obj, 0x274) = RenderSqrt(RenderLenSq(ex, ey, ez)) << 12;
}

// The soldiers to draw in this frame (g_d99164 counts them).
RENTRY g_RenderSoldiers[0x1aa];                              // 0xd96960
#define OBJWEAPON(o) OBJINT(o, 0x178)
#define OBJWEAPONMODEL(o) OBJINT(o, 0x170)
#define WEAPONDEFMODEL(d) (*(int *)((char *)(d) + 0xc8))

// 0x525c20: the n objects from objs (with all the flags objflags, their types
// with all the flags flags) that the camera can see: the soldiers
// (category 3) into g_RenderSoldiers with the model of their weapon, the
// other objects (not the buildings) into g_RenderRounds. An object that
// another object holds is drawn only when that part is drawn. With the
// flag 0x2000000 (the views) the vehicles of some kinds under the water
// are not drawn.
// near: the test of g_9f371c (as AddViewObjects); `lea (ebx,edx)` for
// r + fogdist (ours (edx,ebx)); retail's zero in ebx from the test of the
// player on (tried: `w = 0` in an else, a model local that gets 0 in the
// else). The pointer is the parameter objs and the count a copy of n (no
// bias). The third parameter is for the flags of the type and 0x2000000,
// the fourth one for the flags of the object.
void AddObjects(OBJECT *objs, int n, int flags, int objflags)
{
    VECTOR c;
    VECTOR v;
    D3DXVECTOR3 eye;
    MATRIX m;
    MODEL *model;
    int test;
    int r;
    int clip;
    int vis;
    int k;
    int i;
    unsigned int *h;
    OBJECT *o;
    struct WEAPONDEF *w;
    int height;
    unsigned char t;

    c.x = 0;
    c.y = 0;
    c.z = 0;
    MatrixRow3((MATRIX *)&g_b808c8, (VECTOR *)&eye);
    test = (unsigned)((char)~g_9f371c & 2) >> 1;
    for (i = n; i > 0; i--, objs++) {
        if (!objs->used)
            continue;
        if (objs->flags & 2)
            continue;
        model = objs->model;
        if (!model)
            continue;
        if (objflags && (objs->flags & objflags) != objflags)
            continue;
        r = objs->radius;
        if (abs(objs->pos.x - ((VECTOR *)(g_Camera + 4))->x) > r + g_Sky.fogdist)
            continue;
        if (abs(objs->pos.y - ((VECTOR *)(g_Camera + 4))->y) > r + g_Sky.fogdist)
            continue;
        if (flags) {
            if (!objs->def)
                continue;
            if ((objs->def->flags & flags) != flags)
                continue;
        }
        if (OBJHELD(objs)) {
            vis = 0;
            h = &OBJHELD(objs);
            for (k = 4; k; k--, h++) {
                if (*h) {
                    o = &g_Objects2[*h >> 20];
                    if (g_ObjectMasks[o - g_Objects2] & (1 << ((*h >> 12) & 0x1f)))
                        vis = 1;
                }
            }
            if (!vis)
                continue;
        }
        if (objs->def->category == 5)
            continue;
        if (objs->def->category == 3) {
            TransformPoint((MATRIX *)(g_Camera + 0xbc), &objs->pos, &v);
            if (abs(v.x) >= g_Sky.fogdist + r)
                continue;
            clip = ClipSphere((struct VIEW *)g_Camera, &v, r);
            if (clip == 1)
                continue;
            if (g_715ac0 <= 0xc000)
                continue;
            if (!(flags & 0x2000000)) {
                if (OBJBYTE(objs, 0x127)) {
                    OBJBYTE(objs, 0x127)--;
                } else {
                    if (test && !PointHidden(&objs->pos, r))
                        continue;
                    OBJBYTE(objs, 0x127) = (RandomD() & 7) + 0x10;
                }
            }
            if (objs == g_PlayerState.player)
                OBJWEAPONMODEL(objs) = 0;
            if (OBJWEAPON(objs) && PlayerCanFire(objs) && (w = WeaponDef(OBJWEAPON(objs))) != 0)
                OBJWEAPONMODEL(objs) = WEAPONDEFMODEL(w);
            else
                OBJWEAPONMODEL(objs) = 0;
            g_RenderSoldiers[g_d99164].obj = objs;
            g_RenderSoldiers[g_d99164].frame = g_715ac0;
            g_RenderSoldiers[g_d99164].clip = clip;
            g_RenderSoldiers[g_d99164].x = (short)(v.x >> 16);
            g_RenderSoldiers[g_d99164].y = (short)(v.y >> 16);
            g_RenderSoldiers[g_d99164].z = v.z;
            g_d99164++;
            continue;
        }
        if (!OBJINT(objs, 0x274))
            SetObjectBounds(objs);
        r = OBJINT(objs, 0x274);
        PlaceMatrix(&m, &objs->place);
        TransformPoint(&m, (VECTOR *)((char *)objs + 0x268), &c);
        TransformPoint((MATRIX *)(g_Camera + 0xbc), &c, &v);
        if (abs(v.x) >= g_Sky.fogdist + r)
            continue;
        clip = ClipSphere((struct VIEW *)g_Camera, &v, r);
        if (clip == 1)
            continue;
        if (!(flags & 0x2000000)) {
            if (OBJBYTE(objs, 0x127)) {
                OBJBYTE(objs, 0x127)--;
            } else {
                if (test && !PointHidden(&c, r))
                    continue;
                OBJBYTE(objs, 0x127) = (RandomD() & 7) + 0x10;
            }
        } else if (objs->def->category == 1) {
            height = MESHMAXZ(model->mesh) - MESHMINZ(model->mesh);
            t = OBJBYTE(objs->def, 0x166);
            if (t == 3 || t == 4) {
                if (c.z - g_Sky.water < height >> 1)
                    continue;
            } else if (t < 5 || t > 8) {
                if (c.z - g_Sky.water < -height)
                    continue;
            }
        }
        g_RenderRounds[g_d99214].obj = objs;
        g_RenderRounds[g_d99214].unknown04 = g_715ac0;
        g_RenderRounds[g_d99214].clip = clip;
        g_RenderRounds[g_d99214].x = (short)(v.x >> 16);
        g_RenderRounds[g_d99214].y = (short)(v.y >> 16);
        g_RenderRounds[g_d99214].z = v.z;
        g_d99214++;
    }
}

// A part of a model of a building that is a view (a portal): its kind
// (+0x00: 0 or 1), its centre (+0x04), its radius (+0x10) and the scale
// of its distance (+0x2c).
#define VIEWPART_POS(p) ((float *)((p) + 0x04))
#define VIEWPART_RADIUS(p) (*(float *)((p) + 0x10))
#define VIEWPART_SCALE(p) (*(float *)((p) + 0x2c))



// 0x525800: the objects of g_Objects2 (with all the flags flags) that the
// camera can see: into the list of the objects to draw; the buildings
// (category 5) out of the range of the hidden ones (a random delay of 16
// to 23 frames before the next test); the views of their models that are
// near enough into the list of the views.
// near: 3 places. Retail loads g_9f371c as an int, then `not cl; movsbl
// cl,eax; and 2; shr 1` (ours loads the byte zero-extended); tried: a char
// local for the inverse, `~(char)g`, an inline function with a char
// parameter. Retail's `f * scale` uses f up (fmuls); ours keeps f and
// removes it after __ftol; tried: `if (!(f > 0.01f)) continue;`, f in
// the block, `f *= scale`, `f = f * scale * k`. The views are written
// through g_Views[g_NumViews] and the parts through `i * 0x3c`.
void AddViewObjects(int flags)
{
    OBJECT *obj = g_Objects2;
    int n = g_NumObjects2;
    VECTOR c;
    VECTOR v;
    VECTOR w;
    D3DXVECTOR3 eye;
    D3DXVECTOR3 p, t;
    MATRIX m;
    D3DXMATRIX fm;
    int test;
    int dx, dy;
    int r;
    int clip;
    RENTRY *e;
    RVIEW *rv;
    char *part;
    int i, off;
    float ex, ey, ez;

    c.x = 0;
    c.y = 0;
    c.z = 0;
    MatrixRow3((MATRIX *)&g_b808c8, (VECTOR *)&eye);
    test = (unsigned)((char)~g_9f371c & 2) >> 1;
    for (; n > 0; n--, obj++) {
        if (!obj->used)
            continue;
        dx = abs(obj->pos.x - ((VECTOR *)(g_Camera + 4))->x);
        if (dx > obj->radius + g_Sky.fogdist)
            continue;
        dy = abs(obj->pos.y - ((VECTOR *)(g_Camera + 4))->y);
        if (dy > obj->radius + g_Sky.fogdist)
            continue;
        if (!obj->def)
            continue;
        if (flags && (obj->def->flags & flags) != flags)
            continue;
        if (obj->def->category != 5)
            continue;
        if (!obj->model)
            continue;
        if (!OBJINT(obj, 0x274))
            SetObjectBounds(obj);
        r = OBJINT(obj, 0x274);
        PlaceMatrix(&m, &obj->place);
        TransformPoint(&m, (VECTOR *)((char *)obj + 0x268), &c);
        TransformPoint((MATRIX *)(g_Camera + 0xbc), &c, &v);
        if (abs(v.x) >= g_Sky.fogdist + r)
            continue;
        clip = ClipSphere((struct VIEW *)g_Camera, &v, r);
        if (clip == 1)
            continue;
        if (!(flags & 0x2000000)) {
            if (OBJBYTE(obj, 0x127)) {
                OBJBYTE(obj, 0x127)--;
            } else {
                if (test && !PointHidden(&c, r))
                    continue;
                OBJBYTE(obj, 0x127) = (RandomD() & 7) + 0x10;
            }
        }
        e = &g_RenderList[g_d99168++];
        e->obj = obj;
        e->frame = g_715ac0;
        e->clip = clip;
        e->x = (short)(v.x >> 16);
        e->y = (short)(v.y >> 16);
        e->z = v.z;
        e->flags = 0;
        if (dx >= 0xfa0000 || dy >= 0xfa0000 || g_NumViews >= 0x80)
            continue;
        if (!MODELPARTS(obj->model))
            continue;
        FPlaceMatrix(&fm, &obj->place);
        for (i = 0; i < MODELNUMPARTS(obj->model); i++) {
            part = MODELPARTS(obj->model) + i * 0x3c;
            if (*part)
                e->flags = 1;
            if (*part != 0 && *part != 1)
                continue;
            t.x = fm._31 * VIEWPART_POS(part)[2] + fm._11 * VIEWPART_POS(part)[0] + fm._21 * VIEWPART_POS(part)[1] + fm._41;
            t.y = fm._32 * VIEWPART_POS(part)[2] + fm._12 * VIEWPART_POS(part)[0] + fm._22 * VIEWPART_POS(part)[1] + fm._42;
            t.z = fm._33 * VIEWPART_POS(part)[2] + fm._13 * VIEWPART_POS(part)[0] + fm._23 * VIEWPART_POS(part)[1] + fm._43;
            p = t;
            D3DToVec(&w, &p);
            TransformPoint((MATRIX *)(g_Camera + 0xbc), &w, &w);
            if (ClipSphere((struct VIEW *)g_Camera, &w, (int)(VIEWPART_RADIUS(part) * 65536.0f)) == 1)
                continue;
            ex = p.x - eye.x;
            ey = p.y - eye.y;
            ez = p.z - eye.z;
            float f = VIEWPART_RADIUS(part) * VIEWPART_RADIUS(part) / (ez * ez + ey * ey + ex * ex);
            if (!(f > 0.01f))
                continue;
            g_Views[g_NumViews].obj = obj;
            g_Views[g_NumViews].part = part;
            g_Views[g_NumViews].dist = (int)(f * VIEWPART_SCALE(part) * 16777216.0f);
            g_Views[g_NumViews].unknown0c = 0;
            g_Views[g_NumViews].unknown10 = 0;
            if (++g_NumViews >= 0x80)
                break;
        }
    }
}

// 0x526060
void ClearRenderItems(void)
{
    g_NumRenderItems = 0;
    g_NumRenderItems2 = 0;
}

// 0x526070
int AddRenderItem(DFINT a, int b, int c, int d)
{
    RITEM *p = &g_RenderItems[g_NumRenderItems++];

    memset(p, 0, sizeof(RITEM));
    p->a = a;
    p->c = c;
    p->b = b;
    p->c3 = c * 3;
    p->d = d;
    p->time = g_Frame;
    p->unknown80 = 0;
    p->unknown84 = 0;
    return (p - g_RenderItems) | 0x8000;
}

// 0x5260f0: moves the item id (that a made) to the matrix m.
// near: the registers of the last sum (retail adds pos.z to r in esi; ours
// r to pos.z in edi) and the place of the store of min.y. Tried without
// result: pos.z + r, r += pos.z, the sums without r, other names, max.y
// before min.y.
void MoveRenderItem(int id, DFINT a, MATRIX *m, int radius, int d)
{
    int i = id & 0x7fff;
    RITEM *p = &g_RenderItems[i];
    int r;

    if (i < g_NumRenderItems && p->a == a) {
        p->m = *m;
        p->radius = radius;
        p->pos.x = m->m[3];
        p->pos.y = m->m[7];
        p->pos.z = m->m[11];
        p->min.x = p->pos.x - p->c3 - radius;
        r = p->c3 + radius;
        p->max.x = p->pos.x + r;
        p->min.y = p->pos.y - p->c3 - radius;
        p->max.y = p->pos.y + r;
        p->min.z = p->pos.z - p->c3 - radius;
        r += p->pos.z;
        p->max.z = r;
        p->d = d;
        p->time = g_Frame;
    }
}

extern "C" {
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0 (fixmath.cpp)
int TerrainTypeAt(int x, int y);                             // 0x5406c0 (polytrnmp.cpp)
EFFECT *SpawnEffect(OBJECT *owner, EFFECTPARAMS *params, VECTOR *pos, int effect); // 0x55c0e0 (ptlfiles.cpp)
void SetEffectDir(EFFECT *effect, VECTOR *pos, int a);       // 0x55d210 (ptlfiles.cpp: two arguments there)
void StopEffect2(EFFECT *effect);                            // 0x55d250 (ptlfiles.cpp)
void TerrainFn543500(int x, int y, int c, float strength);   // 0x543500 (tiles.cpp): a splash
}
// The effects of the wash of the rotors (ptlfiles.cpp: Effect_RwDust,
// Effect_RwWater, Effect_RwSnow, Effect_RwGrass and 0xe91e44).
extern int g_LodMin;                                         // 0xe91e34, Effect_RwDust
extern int g_Effect_RwWater;                                 // 0xe91e38
extern int g_Effect_RwSnow;                                  // 0xe91e3c
extern int g_Effect_RwGrass;                                 // 0xe91e40
extern int g_LodMax;                                         // 0xe91e44
#define g_Unknown7c72bc (*(int *)((char *)&g_Clock + 0x04))  // 0x7c72bc
#define g_Unknown7c72c0 (*(int *)((char *)&g_Clock + 0x08))  // 0x7c72c0
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8 (neticon.cpp)


// 0x5261a0: the wash of the rotors of the items of the render (strength d
// at least 0x2000) near the camera: dust, water, snow or grass where
// random rays down the axis of the rotor meet the ground, and splashes on
// the water under it. near (930 of 935 bytes): retail's frame is 0x50,
// ours 0x40 (16 bytes of locals are missing, perhaps a VECTOR and an int),
// and retail tests the two globals of the start in the other order.
void RenderItemWash(void)
{
    RITEM *r;
    int frame;
    int i, k;
    int dx, dy, dist;
    int strength, n;
    int a;
    int rad;
    int s, c;
    VECTOR p;
    int ax, ay, az;
    int half;
    int steps;
    int g;
    int kind;
    VECTOR q;
    float f;

    if (!g_9f20d4 || g_Unknown7c72bc || g_Unknown7c72c0)
        return;
    frame = g_Frame;
    for (i = 0; i < g_NumRenderItems; i++) {
        r = &g_RenderItems[i];
        if (r->d < 0x2000)
            continue;
        if (frame - r->time > 15)
            r->d /= 2;
        dx = abs(r->pos.x - ((VECTOR *)(g_Camera + 4))->x);
        dy = abs(r->pos.y - ((VECTOR *)(g_Camera + 4))->y);
        if (dx > dy)
            dist = dx + (dy >> 1);
        else
            dist = dy + (dx >> 1);
        if (dist > 0x2200000)
            continue;
        if (dist < 0x200000)
            strength = r->d;
        else
            strength = r->d - ((dist - 0x200000) >> 9);
        n = ((RandomD() & 0x7fff) + strength) >> 15;
        a = (RandomD() + (frame << 14)) << 12;
        for (k = n; k > 0; k--) {
            a -= 0x80000000;
            rad = r->b - 0x60000;
            rad = FixedMul(RandomD(), rad) + 0x50000;
            SinCos2(a, &s, &c);
            p.x = FixedMul22(c, rad);
            p.y = FixedMul22(s, rad);
            p.z = 0;
            TransformPoint(&r->m, &p, &p);
            ax = -r->m.m[8] >> 6;
            ay = -r->m.m[9] >> 6;
            az = -r->m.m[10] >> 6;
            half = r->radius >> 1;
            steps = (FixedMul(RandomD(), half) + (r->radius >> 1)) >> 16;
            for (; steps > 0; steps--) {
                p.x += ax;
                p.y += ay;
                p.z += az;
                g = GroundZ(p.x, p.y);
                if (g < g_Sky.water)
                    g = g_Sky.water;
                if (g > p.z)
                    break;
            }
            if (steps <= 0)
                continue;
            p.x -= ax;
            p.y -= ay;
            g_NumRenderItems2 = i | 0x8000;
            p.z += 0x1c000 - az;
            if (g == g_Sky.water) {
                kind = g_Effect_RwWater;
            } else {
                switch (TerrainTypeAt(p.x, p.y)) {
                case 2:
                    kind = g_Effect_RwGrass;
                    break;
                case 3:
                    kind = g_Effect_RwSnow;
                    break;
                case 5:
                    kind = g_LodMax;
                    break;
                default:
                    kind = g_LodMin;
                    break;
                }
            }
            if (kind != r->unknown84) {
                if (r->unknown80)
                    StopEffect2((EFFECT *)r->unknown80);
                r->unknown80 = 0;
                if (kind > 0)
                    r->unknown80 = (DFINT)SpawnEffect(0, 0, &p, kind);
                r->unknown84 = kind;
            }
            q = p;
            if (r->unknown80)
                SetEffectDir((EFFECT *)r->unknown80, &q, 0);
            g_NumRenderItems2 = 0;
        }
        if (g_Sky.water && !(g_Frame & 7)) {
            ax = -r->m.m[8] >> 6;
            ay = -r->m.m[9] >> 6;
            dist = r->pos.z - g_Sky.water;
            p.x = r->pos.x + FixedMul(ax, dist);
            p.y = r->pos.y + FixedMul(ay, dist);
            f = 1.0f - (float)dist / r->radius;
            if (f > 1.0f)
                f = 1.0f;
            else if (f <= 0.0f)
                continue;
            TerrainFn543500(p.x, p.y, 0, f);
        }
    }
}

// A use of v that only the back end of VC6 removes (docs/DFBHD.md: as the
// dead pointer increments). RenderTrace is not defined: no call is made.
void RenderTrace(int v);
#define RENDERTRACE(v) { int rendertrace = 0; if (rendertrace) RenderTrace(v); }

// 0x526550: the dead use of z (RENDERTRACE) stops VC6 from folding
// p->z - (pos.z - k) into p->z - pos.z + k, as in retail. The item of the render
// whose box holds p and whose axis
// (the third row of its matrix) passes near p (within its range c3): its
// id (index | 0x8000), the strength of the hit in *strength (1 at the
// axis, 0 at the range) and the direction from the axis to p in *dir; 0
// if none.
int FindRenderItemAxis(VECTOR *p, int *strength, VECTOR *dir)
{
    int i;
    RITEM *r;
    int ax, ay, az;
    int t;
    int x, y, z;
    int d;
    VECTOR v;

    for (i = 0; i < g_NumRenderItems; i++) {
        r = &g_RenderItems[i];
        if (r->d < 0x2000
            || p->x < r->min.x || p->y < r->min.y || p->z < r->min.z
            || p->x > r->max.x || p->y > r->max.y || p->z > r->max.z)
            continue;
        ax = -r->m.m[8] >> 6;
        ay = -r->m.m[9] >> 6;
        az = -r->m.m[10] >> 6;
        t = -FixedMul(ax, p->x) - FixedMul(ay, p->y) - FixedMul(az, p->z)
            + FixedMul(ax, r->pos.x) + FixedMul(ay, r->pos.y) + FixedMul(az, r->pos.z);
        x = r->pos.x - FixedMul(ax, t);
        y = r->pos.y - FixedMul(ay, t);
        z = r->pos.z - FixedMul(az, t);
        v.x = p->x - x;
        v.y = p->y - y;
        v.z = p->z - z;
        RENDERTRACE(z);
        d = RenderSqrt(FixedMul(v.x, v.x) + FixedMul(v.y, v.y)) << 8;
        if (d < r->c3) {
            *strength = (int)(65536.0f - d * 65536.0f / r->c3);
            d = FixedDiv(0x10000, d);
            dir->x = FixedMul(v.x, d);
            dir->y = FixedMul(v.y, d);
            dir->z = FixedMul(v.z, d);
            return (r - g_RenderItems) | 0x8000;
        }
    }
    return 0;
}

// 0x526780 (RENDERTRACE(z), as FindRenderItemAxis; the force read into
// fx and fy before the stores; y then x before GroundZ): the push of the
// item id (a rotor) on the point p, near its axis (the third row of its matrix): down near the axis, away from the
// axis further out. The point stays over the ground and over the water.
void RenderItemAxisForce(int id, VECTOR *p, VECTOR *force)
{
    int i;
    RITEM *r;
    int ax, ay, az;
    int t;
    int x, y, z;
    int d;
    int k;
    int f;
    int ground;
    VECTOR v;
    VECTOR n;

    i = id & 0x7fff;
    r = &g_RenderItems[i];
    if (!g_9f20d4 || i >= g_NumRenderItems || r->d < 0x2000
        || p->x < r->min.x || p->y < r->min.y || p->z < r->min.z
        || p->x > r->max.x || p->y > r->max.y || p->z > r->max.z)
        return;
    ax = -r->m.m[8] >> 6;
    ay = -r->m.m[9] >> 6;
    az = -r->m.m[10] >> 6;
    t = -FixedMul(ax, p->x) - FixedMul(ay, p->y) - FixedMul(az, p->z)
        + FixedMul(ax, r->pos.x) + FixedMul(ay, r->pos.y) + FixedMul(az, r->pos.z);
    x = r->pos.x - FixedMul(ax, t);
    y = r->pos.y - FixedMul(ay, t);
    z = r->pos.z - FixedMul(az, t);
    v.x = p->x - x;
    v.y = p->y - y;
    v.z = p->z - z;
    RENDERTRACE(z);
    d = RenderSqrt(FixedMul(v.x, v.x) + FixedMul(v.y, v.y)) << 8;
    if (d > 0x100) {
        k = FixedDiv(0x10000, d);
        n.x = FixedMul(v.x, k);
        n.y = FixedMul(v.y, k);
        n.z = FixedMul(v.z, k);
    } else {
        n.x = v.x << 4;
        n.y = v.y << 4;
        n.z = v.z << 4;
    }
    y = p->y;
    x = p->x;
    ground = GroundZ(x, y) + 0x1c000;
    if (g_Sky.water + 0x1c000 > ground)
        ground = g_Sky.water + 0x1c000;
    if (d < r->b) {
        if (t < r->radius >> 1) {
            f = (abs(t) << 8) / r->radius;
            force->z -= f <= 0xff ? FixedMul((0x100 - f) << 3, r->d) : 0;
        }
        if (force->z > 0)
            force->z -= 0x400;
        p->z -= 0x1000;
        if (p->z + force->z <= ground) {
            p->z = ground;
            force->z = 0;
            force->x += FixedMul(n.x, r->d) >> 6;
            force->y += FixedMul(n.y, r->d) >> 6;
        } else {
            force->x += FixedMul(n.x, r->d) >> 8;
            force->y += FixedMul(n.y, r->d) >> 8;
        }
    } else if (d < r->c) {
        int fx = force->x;
        int fy = force->y;
        force->x = fx - (fx >> 4) - (n.x >> 7);
        force->y = fy - (fy >> 4) - (n.y >> 7);
        if (force->z < 0x800)
            force->z += 0x80;
    }
    if (p->z <= ground) {
        p->z = ground;
        if (force->z < 0)
            force->z = 0;
    }
}

// 0x526b00: the item of the render (an id: index | 0x8000) whose box holds
// p and whose centre is the nearest, within its range (c3); 0 if none.
int FindRenderItem(VECTOR *p)
{
    unsigned int best = 0xffffffff;
    RITEM *found = 0;
    int i;
    RITEM *r;
    VECTOR v;

    if (g_NumRenderItems2)
        return g_NumRenderItems2;
    for (i = 0, r = g_RenderItems; i < g_NumRenderItems; i++, r++) {
        if (r->d >= 0x2000 && r->d
            && p->x >= r->min.x && p->y >= r->min.y && p->z >= r->min.z
            && p->x <= r->max.x && p->y <= r->max.y && p->z <= r->max.z) {
            v.x = r->pos.x - p->x;
            v.y = r->pos.y - p->y;
            v.z = r->pos.z - p->z;
            {
                unsigned int d = RenderSqrt(FixedMul22(v.x, v.x) + FixedMul22(v.y, v.y) + FixedMul22(v.z, v.z)) << 11;

                if (d < (unsigned int)r->c3 && d < best) {
                    best = d;
                    found = r;
                }
            }
        }
    }
    if (found)
        return (found - g_RenderItems) | 0x8000;
    return 0;
}

// 0x526c30: the item of the render nearest to p within range (not below
// p, and in the cone of its size); 0 if none.
RITEM *FindRenderItemNear(VECTOR *p, int range)
{
    RITEM *found = 0;
    int i;
    RITEM *r;
    int dx, dy, dz;
    int d;

    for (i = 0, r = g_RenderItems; i < g_NumRenderItems; i++, r++) {
        if (r->d >= 0x2000) {
            dx = abs(r->pos.x - p->x);
            if (dx <= range) {
                dy = abs(r->pos.y - p->y);
                if (dy <= range) {
                    dz = (r->pos.z - p->z) >> 1;
                    if (dz >= 0 && dz <= FixedMul(r->d, range)) {
                        d = RenderSqrt(FixedMul22(dx, dx) + FixedMul22(dy, dy) + FixedMul22(dz, dz)) << 11;
                        if (d < range) {
                            range = d;
                            found = r;
                        }
                    }
                }
            }
        }
    }
    return found;
}


// 0x526d20 (near, 601 of 601 bytes: retail keeps the second k in the
// slot of the first (-0xc), ours in the slot of az (-8). Tried: k at the
// level of the function (any order of the declarations, ten names: then
// k gets -4), k in the block of "if (f)" or of "dist > 0x100", another
// name. Wave 6: VC6 gives one slot to locals whose lives do not overlap.
// In retail the quotient of the first block shares -8 with az and k has
// -0xc in the two blocks. One k for the two blocks (in a block around
// them, or declared after the early return) shares the slot of az and gets
// -4, with fz at -8. With `az = FixedDiv(dist, r->c3)` too (k then cannot
// share with az) the order is k -4, fz -8, az -0xc: retail's is fz, az, k.
// Other names of k and one more use of az at the end do not change this
// order; k declared first in the block of "dist > 0x100" changes nothing):
// the push of the item id (a rotor) on the point p: the force
// (x and y away from the axis, z down) and the strength. The point stays
// over the ground and over the water.
void RenderItemForce(int id, VECTOR *p, VECTOR *force, int *strength)
{
    int i;
    RITEM *r;
    int ground;
    VECTOR v;
    int dist;
    int fz, f, az;
    int px, py;

    i = id & 0x7fff;
    r = &g_RenderItems[i];
    if (!g_9f20d4 || i >= g_NumRenderItems || r->d < 0x2000)
        return;
    v.x = p->x - r->pos.x;
    v.y = p->y - r->pos.y;
    v.z = p->z - r->pos.z;
    dist = RenderSqrt(FixedMul(v.x, v.x) + FixedMul(v.y, v.y)) << 8;
    fz = 0;
    f = 0;
    py = p->y;
    px = p->x;
    ground = GroundZ(px, py) + 0x1c000;
    if (g_Sky.water > ground)
        ground = g_Sky.water;
    az = abs(v.z);
    if (az <= r->c3 && dist < r->c3) {
        f = fz = 0x10000 - FixedDiv(az, r->c3);
        if (f < 0)
            fz = 0;
        force->z = -fz >> 2;
        if (dist > r->b) {
            int k;

            if (dist > r->c3)
                dist = r->c3;
            k = FixedDiv(v.z, dist) * 4;
            f -= FixedMul(k, FixedDiv(dist, r->c3));
        }
    }
    if (force->z + p->z <= ground) {
        p->z = ground;
        force->z = 0;
        fz = 0;
    }
    if (f) {
        if (dist > 0x100) {
            float z = (float)v.z;
            float y = (float)v.y;
            float x = (float)v.x;
            dist = (int)sqrt(x * x + y * y + z * z);
            if (dist) {
                int k;

                v.x = FixedDiv(v.x, dist);
                k = v.y;
                v.y = FixedDiv(k, dist);
                k = v.z;
                v.z = FixedDiv(k, dist);
            } else {
                v.z = 0;
                v.y = 0;
                v.x = 0;
            }
        } else {
            v.z = 0;
            v.y = 0;
            v.x = 0;
        }
        force->x = FixedMul(v.x, f) >> 4;
        force->y = FixedMul(v.y, f) >> 4;
    }
    f += fz;
    *strength = abs(f);
}
