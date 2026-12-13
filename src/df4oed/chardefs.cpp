// chardefs.cpp -- the view of the camera: the set up of a view from a
// camera and the clip of a sphere against the planes of the view.
// The game's file (src/dfbhd/chardefs.cpp) in an older version, of which
// the object editor links the functions below (/OPT:REF).
// Reconstructed for dfsrc from df4oed.exe (0x414500..0x414b80). The
// functions are after the code of the editor (oedinfo.cpp) and before
// dxt.cpp.
//
// The view of this version has 0x50 more bytes before its matrices: the
// matrix of the view (2.22) is at +0x10c (dfbhd.exe: +0xbc) and the
// matrix of Direct3D at +0x14c (dfbhd.exe: +0xfc). This version does not
// calculate the planes of the view in the world.
//
// Retail stores each converted value and loads it again, as fixmath.cpp
// (0x416720..0x416f80): the float consistency of /Op.

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "object.h"
#include "client.h"
#include "sky.h"
#include "vecmath.h"

#pragma optimize("p", on)
#pragma function(tan, cos, sin, atan)     // calls, not the intrinsics

// The view that SetCamera starts from (game.h's CAMERA, 0x40 bytes).
struct VIEWSPEC {
    int unknown00;
    PLACE place;                                // +0x04
    int width;                                  // +0x1c
    int height;                                 // +0x20
    int left;                                   // +0x24
    int top;                                    // +0x28
    int right;                                  // +0x2c
    int bottom;                                 // +0x30
    int unknown34[2];
    int fov;                                    // +0x3c, 16.16 degrees
};

// A matrix of floats (Direct3D).
struct FMATRIX {
    float m[16];
};

extern "C" {
void SinCos2(int angle, int *sin, int *cos);                 // 0x41d480 (fixmath.cpp)
void IdentityMatrix(MATRIX *m);                              // 0x41f060 (fixmath.cpp)
void AxisMatrix(MATRIX *m, int axis, int c, int s);          // 0x41f080 (fixmath.cpp)
void TranslationMatrix(MATRIX *m, int x, int y, int z);      // 0x41f110 (fixmath.cpp)
void MulMatrix(MATRIX *a, MATRIX *b, MATRIX *out);           // 0x41f1e0 (fixmath.cpp)
void FIdentity(FMATRIX *m);                                  // 0x4167c0 (fixmath.cpp)
void FAxisMatrix(FMATRIX *m, int axis, int c, int s);        // 0x416cd0 (fixmath.cpp)
void FTranslation(FMATRIX *m, float x, float y, float z);    // 0x4167f0 (fixmath.cpp)
FMATRIX *FMulMatrix(FMATRIX *a, FMATRIX *b);                 // 0x416980 (fixmath.cpp)
void SetCamera(VIEW *v, VIEWSPEC *c);
int ClipSphere(VIEW *v, VECTOR *p, int r);
}

// The fields of a VIEW that client.h does not name.
#define VIEWF(v, T, off) (*(T *)((char *)(v) + (off)))

// 0x414500
// dfbhd.exe 0x4181a0: sets up a view from a camera: the focal length from
// the field of view, the planes of the view (2.22: near, left, right, top,
// bottom), the size and the centre of the screen, the place, and the
// matrix of the view (fixed point and Direct3D). This version calculates
// the planes only when the size or the field of view changes.
void SetCamera(VIEW *v, VIEWSPEC *c)
{
    int w;
    int h;
    int half;
    int focal;
    int ca;
    int sa;
    int cb;
    int sb;
    MATRIX mz;
    MATRIX mx;
    MATRIX my;
    MATRIX mt;
    FMATRIX rz;
    FMATRIX rx;
    FMATRIX ry;
    FMATRIX t;
    double a;
    double b;

    w = c->right - c->left + 1;
    h = c->bottom - c->top + 1;
    if (w != VIEWF(v, int, 0x34) || h != VIEWF(v, int, 0x38) || c->fov != VIEWF(v, int, 0x3c)) {
        half = c->fov >> 1;
        a = half * (0.01745329 / 65536.0);
        focal = (int)(w / 2.0 / tan(a) + 0.5);
        ca = (int)(cos(a) * 4194304.0);
        sa = (int)(sin(a) * 4194304.0);
        b = atan((float)((h + 1) >> 1) / (float)focal);
        cb = (int)(cos(b) * 4194304.0);
        sb = (int)(sin(b) * 4194304.0);
        v->planes[0].x = 0x400000;
        v->planes[0].y = 0;
        v->planes[0].z = 0;
        v->planes[0].d = 0x800;
        v->planes[1].x = sa;
        v->planes[1].y = -ca;
        v->planes[1].z = 0;
        v->planes[1].d = 0;
        v->planes[2].x = v->planes[1].x;
        v->planes[2].y = -v->planes[1].y;
        v->planes[2].z = 0;
        v->planes[2].d = 0;
        v->planes[3].x = sb;
        v->planes[3].y = 0;
        v->planes[3].z = -cb;
        v->planes[3].d = 0;
        v->planes[4].x = v->planes[3].x;
        v->planes[4].y = 0;
        v->planes[4].z = -v->planes[3].z;
        v->planes[4].d = 0;
        v->focal = focal;
    }
    VIEWF(v, int, 0x34) = c->right - c->left + 1;
    VIEWF(v, int, 0x38) = c->bottom - c->top + 1;
    VIEWF(v, int, 0x44) = (VIEWF(v, int, 0x34) >> 1) + c->left;
    VIEWF(v, int, 0x48) = (VIEWF(v, int, 0x38) >> 1) + c->top;
    v->cx = VIEWF(v, int, 0x44) << 16;
    v->cy = VIEWF(v, int, 0x48) << 16;
    VIEWF(v, int, 0) = c->unknown00;
    VIEWF(v, PLACE, 4) = c->place;
    VIEWF(v, int, 0x1c) = c->width;
    VIEWF(v, int, 0x20) = c->height;
    VIEWF(v, int, 0x24) = c->left;
    VIEWF(v, int, 0x28) = c->top;
    VIEWF(v, int, 0x2c) = c->right;
    VIEWF(v, int, 0x30) = c->bottom;
    VIEWF(v, int, 0x3c) = c->fov;
    SinCos2(VIEWF(v, int, 0x10), &VIEWF(v, int, 0x58), &VIEWF(v, int, 0x54));
    SinCos2(VIEWF(v, int, 0x14), &VIEWF(v, int, 0x60), &VIEWF(v, int, 0x5c));
    SinCos2(VIEWF(v, int, 0x18), &VIEWF(v, int, 0x68), &VIEWF(v, int, 0x64));
    IdentityMatrix(&VIEWF(v, MATRIX, 0x10c));
    AxisMatrix(&mz, 2, VIEWF(v, int, 0x54), -VIEWF(v, int, 0x58));
    AxisMatrix(&mx, 1, VIEWF(v, int, 0x5c), -VIEWF(v, int, 0x60));
    AxisMatrix(&my, 0, VIEWF(v, int, 0x64), -VIEWF(v, int, 0x68));
    TranslationMatrix(&mt, -VIEWF(v, int, 4), -VIEWF(v, int, 8), -VIEWF(v, int, 0xc));
    MulMatrix(&mt, &VIEWF(v, MATRIX, 0x10c), &VIEWF(v, MATRIX, 0x10c));
    MulMatrix(&mz, &VIEWF(v, MATRIX, 0x10c), &VIEWF(v, MATRIX, 0x10c));
    MulMatrix(&mx, &VIEWF(v, MATRIX, 0x10c), &VIEWF(v, MATRIX, 0x10c));
    MulMatrix(&my, &VIEWF(v, MATRIX, 0x10c), &VIEWF(v, MATRIX, 0x10c));
    FIdentity(&VIEWF(v, FMATRIX, 0x14c));
    FAxisMatrix(&rz, 2, VIEWF(v, int, 0x54), VIEWF(v, int, 0x58));
    FAxisMatrix(&rx, 1, VIEWF(v, int, 0x5c), VIEWF(v, int, 0x60));
    FAxisMatrix(&ry, 0, VIEWF(v, int, 0x64), VIEWF(v, int, 0x68));
    FTranslation(&t, VIEWF(v, int, 8) * (1.0f / 65536.0f), -VIEWF(v, int, 0xc) * (1.0f / 65536.0f),
                 -VIEWF(v, int, 4) * (1.0f / 65536.0f));
    VIEWF(v, FMATRIX, 0x14c) = *FMulMatrix(&VIEWF(v, FMATRIX, 0x14c), &t);
    VIEWF(v, FMATRIX, 0x14c) = *FMulMatrix(&VIEWF(v, FMATRIX, 0x14c), &rz);
    VIEWF(v, FMATRIX, 0x14c) = *FMulMatrix(&VIEWF(v, FMATRIX, 0x14c), &rx);
    VIEWF(v, FMATRIX, 0x14c) = *FMulMatrix(&VIEWF(v, FMATRIX, 0x14c), &ry);
}

// The far distance of the view (16.16): 2000. The game uses the end of
// the fog of the sky (g_Sky.fogdist); the editor has no sky.
int g_FogDist = 0x7d00000;                                   // 0x4b78ac

// 0x414950
// dfbhd.exe 0x4187e0: the clip flags of a sphere against the planes of the
// view (1: outside); a sphere that is not outside is projected to the
// screen.
int ClipSphere(VIEW *v, VECTOR *p, int r)
{
    int y;
    int z;
    int clip;
    int d;
    int n;
    int s;
    int x;

    clip = 0;
    x = p->x;
    y = p->y;
    z = p->z;
    v->clip = 1;
    d = FixedMul22(x, v->planes[0].x) - v->planes[0].d;
    if (d < -r)
        return 1;
    if (d - r > g_FogDist)
        return 1;
    n = FixedMul(r, 0x12000);
    if (d <= n)
        clip = 2;
    d = FixedMul22(v->planes[1].x, x) + FixedMul22(v->planes[1].y, y);
    if (d < -r)
        return 1;
    if (d <= n)
        clip |= 4;
    d = FixedMul22(v->planes[2].x, x) + FixedMul22(v->planes[2].y, y);
    if (d < -r)
        return 1;
    if (d <= n)
        clip |= 8;
    d = FixedMul22(v->planes[3].x, x) + FixedMul22(v->planes[3].z, z);
    if (d < -r)
        return 1;
    if (d <= n)
        clip |= 0x10;
    d = FixedMul22(v->planes[4].x, x) + FixedMul22(v->planes[4].z, z);
    if (d < -r)
        return 1;
    if (d <= n)
        clip |= 0x20;
    if (x < r) {
        v->clip = 0x3e;
        v->scale = 0x4000000;
        return 0x3e;
    }
    s = FixedDiv(0x10000, x);
    s = FixedMul(s, v->focal << 16);
    n = FixedMul(s, r);
    v->clip = clip;
    v->scale = n;
    p->x = v->cx - FixedMul(y, s);
    p->y = v->cy - FixedMul(z, s);
    p->z = x;
    return clip;
}

#pragma optimize("", on)
