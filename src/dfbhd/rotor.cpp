// rotor.cpp -- the camera that follows a vehicle: its mode, the object
// that it follows, its place, the smoothed position and speed of the
// object, its angle and distance (the keys of the controls turn it).
// Reconstructed for dfsrc from dfbhd.exe (0x43b560..0x43c000). The name
// of the file is ours (from the first map); the object starts with its
// initialisers (0x43b560..0x43b5a0) and owns the .bss 0x7f2d98..0x7f2e24.

#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "object.h"
#include "vehicle.h"
#include "player.h"

// An object with an empty constructor (the initialisers 0x43b560,
// 0x43b570, 0x43b580 and 0x43b590).
struct ROTOREMPTY {
    ROTOREMPTY() {}
};

// A vector that is zero at the start (the initialiser 0x43b5a0).
struct ZVECTOR {
    int x, y, z;
    ZVECTOR() { x = 0; y = 0; z = 0; }
};

extern int g_ControlKeys;                                    // 0x87236c
extern int g_ShotFlags;                                      // 0x95b9e8 (main.cpp)
extern int g_Frame;                                          // 0x9f374c
extern int g_b63374;                                         // 0xb63374, the height of the water (not defined yet)
extern int g_b635d4;                                         // 0xb635d4, a random number of the frame (not defined yet)
#define g_CamShake (*(int *)((char *)&g_PlayerState + 0x190)) // 0x96c420, the shake of the view

extern "C" {
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750
int GroundHeight(int x, int y);                              // 0x5409a0
int Distance(int adx, int ady, int adz);                     // 0x55e6a0
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
void GunnerPlace(PLACE *out, OBJECT *obj);                   // 0x4d4590 (arty.cpp)
int SpheresHitObject(VECTOR *p, int *r, int kind, OBJECT *obj, VECTOR *out); // 0x47f2e0, a sphere against an object
int SetSoundOption(int value);                               // 0x562a30
}

ROTOREMPTY g_RotorEmpty1;
ROTOREMPTY g_RotorEmpty2;
ROTOREMPTY g_RotorEmpty3;
ROTOREMPTY g_RotorEmpty4;
ZVECTOR g_7f2e18;                                            // 0x7f2e18

int g_CamShakePitch;                                         // 0x7f2d98, the shake of the camera
int g_CamYaw;                                                // 0x7f2d9c, the yaw of the object
VECTOR g_CamMove;                                            // 0x7f2da0, the last move of the player (x 256)
int g_CamShakeYaw;                                           // 0x7f2dac
VECTOR g_CamSmooth;                                          // 0x7f2db0, the smoothed position of the object
int g_CamShakeRoll;                                          // 0x7f2dbc
VECTOR g_CamSpeed;                                           // 0x7f2dc0, the smoothed speed

// The state of the camera (0x7f2dd0, 0x44 bytes, cleared as one block).
int g_CamMode;                                               // 0x7f2dd0
OBJECT *g_CamTarget;                                         // 0x7f2dd4
PLACE g_CamPlace;                                            // 0x7f2dd8
VECTOR g_CamPos;                                             // 0x7f2df0, the fixed place of mode 3
int g_CamAngle;                                              // 0x7f2e08
int g_CamDist;                                               // 0x7f2e0c
int g_CamHeight;                                             // 0x7f2e10

// Moves p a quarter of the way to v.
inline void Ease(VECTOR *p, VECTOR *v)
{
    int dx, dy, dz;

    dx = (v->x - p->x + 4) >> 2;
    dy = (v->y - p->y + 4) >> 2;
    dz = (v->z - p->z + 4) >> 2;
    p->x += dx;
    p->y += dy;
    p->z += dz;
}

extern "C" {

// 0x43b5c0: clears the state of the camera.
void ClearCamera(void)
{
    memset(&g_CamMode, 0, 0x44);
}

// near: 85 bytes short (the order of the float terms of the shake and the
// registers of the loop of the objects). Retail computes the five terms
// of the shake in the order of the statements, keeps fs in memory as a
// float and keeps the amplitude and (float)g_Frame on the FPU stack; ours
// computes the sine of the frame before the pitch term and keeps fs on
// the stack. Tried (no change): a double local for the amplitude, the
// pitch in two statements, a dead use of the address of fs. A double
// local for the frame gives fmull (wrong). The CONST finding of nearcheck
// is noise.
// 0x43b5e0: the place of the camera of a vehicle. Mode 0: the place of
// the object (a soldier: the eye of the player or the place of the
// gunner), with the shake of the view; mode 1: behind the smoothed place
// at the distance g_CamHeight, nearer when it would go into the objects of
// the vehicle, above the water and the ground; mode 3: a fixed place
// beside the object, again when the object is far from it. Then the
// camera looks at the smoothed place, with the shake of the view.
void UpdateCamera(void)
{
    int x = g_CamSmooth.x;
    int y = g_CamSmooth.y;
    int z = g_CamSmooth.z;
    int a;
    int hit;
    int sx, sy, sz;
    int i;
    int k;
    int step;
    int d;
    int lim;
    int g;
    int s, c;
    int dx, dy, dz;
    int yaw, pitch, roll;
    float fs;
    int amp;
    OBJECT **list;
    PLACE p;
    MATRIX m;
    VECTOR sp;
    int r;
    VECTOR out;

    if (!g_CamTarget || !g_PlayerState.player) {
        g_CamPlace.angle.x = 0;
        g_CamPlace.angle.y = 0;
        g_CamPlace.angle.z = 0;
        g_CamPlace.pos.x = 0;
        g_CamPlace.pos.y = 0;
        g_CamPlace.pos.z = 0;
        return;
    }
    if (!g_CamMode) {
        g_CamPlace.pos.x = g_CamTarget->pos.x;
        g_CamPlace.pos.y = g_CamTarget->pos.y;
        g_CamPlace.pos.z = g_CamTarget->pos.z;
        g_CamPlace.angle.z = g_CamTarget->roll;
        g_CamPlace.angle.x = g_CamTarget->yaw;
        g_CamPlace.angle.y = g_CamTarget->pitch;
        if (g_CamTarget->def->category == 3) {
            if (!g_PlayerState.player->attach) {
                g_CamPlace.pos.x += OBJ_FIELD(g_PlayerState.player, int, 0x3c);
                g_CamPlace.pos.y += OBJ_FIELD(g_PlayerState.player, int, 0x40);
                g_CamPlace.pos.z += OBJ_FIELD(g_PlayerState.player, int, 0x44);
                g_CamPlace.angle.y += g_PlayerState.player->spin;
                g_CamPlace.angle.z = (OBJ_FIELD(g_PlayerState.player, int, 0x84) >> 2) + g_PlayerState.player->counter;
            } else
                GunnerPlace(&g_CamPlace, g_PlayerState.player);
        } else
            g_CamPlace.pos.z += 0x10000;
        if (g_CamShake) {
            a = g_CamShake;
            if (a > 0x40)
                a = 0x40;
            g_CamShakeRoll = (((g_b635d4 * 2) >> 5) + g_CamShakeRoll * 7) >> 3;
            g_CamShakePitch = (((g_b635d4 << 17) >> 5) + g_CamShakePitch * 7) >> 3;
            g_CamShakeYaw = (((g_b635d4 << 9) >> 5) + g_CamShakeYaw * 7) >> 3;
            g_CamPlace.angle.z += (g_CamShakeRoll * a) >> 6;
            g_CamPlace.angle.y += (g_CamShakePitch * a) >> 6;
            g_CamPlace.angle.x += (g_CamShakeYaw * a) >> 6;
        }
    } else if (g_CamMode == 1) {
        if (g_PlayerState.player->flags & 4) {
            if (g_CamHeight > 0x70000)
                g_CamHeight -= 0x10000;
            else if (g_CamHeight > 0x30000) {
                if (g_CamHeight - 0x30000 < 9)
                    g_CamHeight = 0x30000;
                else
                    g_CamHeight -= (g_CamHeight - 0x30000) >> 3;
            }
        }
        p.pos.x = g_CamSmooth.x;
        p.pos.y = g_CamSmooth.y;
        p.pos.z = g_CamSmooth.z;
        p.angle.x = g_CamTarget->yaw + g_CamAngle;
        p.angle.y = g_CamTarget->pitch + g_CamDist;
        p.angle.z = 0;
        PlaceMatrix(&m, &p);
        p.pos.x = 0x2000;
        p.pos.y = 0x2000;
        p.pos.z = 0x2000;
        TransformPoint(&m, &p.pos, &p.pos);
        m.m[3] = x = p.pos.x;
        m.m[7] = y = p.pos.y;
        m.m[11] = z = p.pos.z;
        if (!OBJ_FIELD(g_CamTarget, int, 0x220) || g_CamHeight > 0x7ffff) {
            p.pos.x = -g_CamHeight;
            p.pos.y = 0;
            p.pos.z = 0;
            TransformPoint(&m, &p.pos, &p.pos);
        } else {
            sx = 0;
            list = OBJ_FIELD(g_CamTarget, OBJECT **, 0x21c);
            hit = 0;
            sy = 0;
            sz = 0;
            dx = 0;
            i = 1;
            if ((int)(g_CamHeight & 0xffffc000) > 0x4000) {
                step = 0x10000;
                do {
                    if (hit)
                        break;
                    d = step >> 2;
                    if (g_CamHeight < d)
                        d = g_CamHeight;
                    p.pos.x = -d;
                    p.pos.y = 0;
                    p.pos.z = 0;
                    TransformPoint(&m, &p.pos, &p.pos);
                    sp = p.pos;
                    r = 0x4000;
                    for (k = 0; k < OBJ_FIELD(g_CamTarget, int, 0x220); k++) {
                        if (SpheresHitObject(&sp, &r, 2, list[k], &out)) {
                            sx += out.x;
                            sy += out.y;
                            sz += out.z;
                            hit = 1;
                        }
                    }
                    step += 0x10000;
                    i++;
                } while (i < g_CamHeight >> 14);
                if (hit == 1) {
                    p.pos.x = (int)sqrt((float)sx * (float)sx + (float)sy * (float)sy + (float)sz * (float)sz) - d;
                    if (p.pos.x > -0x4000)
                        p.pos.x = -0x4000;
                    p.pos.y = 0;
                    p.pos.z = 0;
                    TransformPoint(&m, &p.pos, &p.pos);
                }
            }
        }
        lim = g_b63374 + 0x4000;
        if (lim < g_PlayerState.player->pos.z && p.pos.z < lim)
            p.pos.z = lim;
        if (!(g_PlayerState.player->flags & 0x10))
            g = GroundHeight(p.pos.x, p.pos.y) + 0x4000;
        else
            g = 0;
        if (p.pos.z < g)
            p.pos.z = g;
        g_CamPlace = p;
    }
    if (g_CamMode == 3) {
        g_CamPlace = *(PLACE *)&g_CamPos;
        d = Distance(abs(g_CamTarget->pos.x - g_CamPos.x), abs(g_CamTarget->pos.y - g_CamPos.y),
                     abs(g_CamTarget->pos.z - g_CamPos.z));
        if (!(g_ShotFlags & 4) && d > 0x140000) {
            SinCos(g_CamTarget->yaw - 0x71c71c0, &s, &c);
            g_CamPos.x = g_CamTarget->pos.x + FixedMul22(0x60000, c);
            g_CamPos.y = g_CamTarget->pos.y + FixedMul22(0x60000, s);
            g_CamPos.z = GroundHeight(g_CamPos.x, g_CamPos.y) + 0x10000;
            if (g_CamPos.z < g_CamTarget->pos.z)
                g_CamPos.z = g_CamTarget->pos.z;
        }
    }
    if (!g_CamMode)
        return;
    dy = y - g_CamPlace.pos.y;
    dx = x - g_CamPlace.pos.x;
    dz = z - g_CamPlace.pos.z;
    g_CamPlace.angle.x = yaw = (int)(atan2((double)dy, (double)dx) * (2147483648.0 / 3.14159265358979323846));
    SinCos(yaw, &s, &c);
    pitch = (int)(atan2((double)dz, (double)(FixedMul22(dx, c) + FixedMul22(dy, s)))
                  * (2147483648.0 / 3.14159265358979323846));
    g_CamPlace.angle.y = pitch;
    g_CamPlace.angle.z = 0;
    if (g_CamShake) {
        a = g_CamShake * 4;
        if (a > 0xff)
            a = 0xff;
        fs = (float)g_CamShake;
        amp = (((g_b635d4 & 0xff) + 0x40) * a) >> 8;
        g_CamPlace.angle.x += (int)(sin(fs * 0.4f) * amp);
        pitch += (int)(sin(fs * 0.2857143f) * amp);
        roll = (int)(sin(fs * 0.18181819f) * amp);
        g_CamPlace.angle.y = pitch - ((int)(sin(g_Frame * 0.7352941f) * amp) >> 2);
        g_CamPlace.angle.z = roll - ((int)(cos(g_Frame * 0.86206901f) * amp) >> 2);
    }
}

// 0x43bd80: follows the object of the camera: the smoothed speed (from the
// move of the player) and position.
// near: retail keeps v in memory (a frame of 0xc bytes) and does each step
// of the ease for the three parts together (three `sub mem,reg`, three
// add 4, three sar 2, three `add reg,mem`); it also keeps 0x1000000 in ecx.
// Tried: the ease written in the function (through a pointer to v, with a
// VECTOR d, with `d = v` and compound operators), Ease with one operator
// for each statement, Ease with v by value. The VECTOR d forms give the
// 0x1000000 register but v stays in registers.
void FollowCamera(void)
{
    OBJECT *p;
    VECTOR v;
    int dx, dy, dz;
    int yaw;

    if (!g_CamTarget)
        return;
    p = g_PlayerState.player;
    dx = (p->pos.x - p->aim.x) << 8;
    dy = (p->pos.y - p->aim.y) << 8;
    dz = (p->pos.z - p->aim.z) << 8;
    g_CamSpeed.x += (g_CamMove.x - g_CamSpeed.x - dx + 16) >> 5;
    g_CamSpeed.y += (g_CamMove.y - g_CamSpeed.y - dy + 16) >> 5;
    g_CamSpeed.z += (g_CamMove.z - g_CamSpeed.z - dz + 16) >> 5;
    g_CamMove.x = dx;
    g_CamMove.y = dy;
    g_CamMove.z = dz;
    v.x = OBJ_FIELD(p, int, 0x3c) + g_CamTarget->pos.x;
    v.y = OBJ_FIELD(p, int, 0x40) + g_CamTarget->pos.y;
    v.z = OBJ_FIELD(p, int, 0x44) + g_CamTarget->pos.z;
    yaw = g_CamTarget->yaw;
    if (g_ControlKeys & 0x10)
        g_CamAngle -= 0x1000000;
    if (g_ControlKeys & 0x40)
        g_CamAngle += 0x1000000;
    Ease(&g_CamSmooth, &v);
    g_CamYaw = yaw;
}

// 0x43bec0: the camera follows obj (mode 0: from the inside; 3: from a
// fixed place beside it).
// near: retail loads g_CamTarget before it stores g_CamMode (registers).
void SetVehicleCamera(OBJECT *obj, int mode)
{
    int c, s;

    if (!obj)
        return;
    if (g_CamTarget != obj) {
        g_CamTarget = obj;
        g_CamAngle = 0;
        g_CamDist = 0x4000000;
        g_CamHeight = 0x30000;
        g_CamSmooth.x = obj->pos.x;
        g_CamSmooth.y = obj->pos.y;
        g_CamSmooth.z = obj->pos.z;
        g_CamYaw = obj->yaw;
    }
    if (!mode)
        SetSoundOption(2);
    else {
        SetSoundOption(4);
        if (mode == 3) {
            g_CamMode = mode;
            SinCos(g_CamTarget->yaw - 0x71c71c0, &s, &c);
            g_CamPos.x = g_CamTarget->pos.x + FixedMul22(0x60000, c);
            g_CamPos.y = g_CamTarget->pos.y + FixedMul22(0x60000, s);
            int x = g_CamPos.x;
            g_CamPos.z = GroundHeight(x, g_CamPos.y) + 0x10000;
            if (g_CamPos.z < g_CamTarget->pos.z)
                g_CamPos.z = g_CamTarget->pos.z;
            return;
        }
    }
    if (g_CamMode != mode) {
        g_CamMode = mode;
        if (g_PlayerState.player && (g_PlayerState.player->flags & 4))
            g_CamHeight = 0xa0000;
    }
}

}
