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

// A point with a fourth part (0x10 bytes; VECTOR4 of bms.cpp).
struct VEC4 {
    int x, y, z, w;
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
int SpheresHitObject(struct VEC4 *pts, int *radius, int n, OBJECT *obj, struct VEC4 *push); // 0x47f2e0 (bms.cpp)
int SetSoundOption(int value);                               // 0x562a30
}

ROTOREMPTY g_RotorEmpty1;
ROTOREMPTY g_RotorEmpty2;
ROTOREMPTY g_RotorEmpty3;
ROTOREMPTY g_RotorEmpty4;
ZVECTOR g_7f2e18;                                            // 0x7f2e18

// The globals of the camera have zero initialisers: then VC6 puts them in
// the .bss in the order of their definitions (retail's order), with each
// structure at a multiple of 8. Without initialisers their order comes
// from their names. UpdateCamera and FollowCamera read the state of the
// camera through g_CamMode (see CAM), thus the order must not change.
int g_CamShakePitch = 0;                                     // 0x7f2d98, the shake of the camera
int g_CamYaw = 0;                                            // 0x7f2d9c, the yaw of the object
VECTOR g_CamMove = { 0 };                                    // 0x7f2da0, the last move of the player (x 256)
int g_CamShakeYaw = 0;                                       // 0x7f2dac
VECTOR g_CamSmooth = { 0 };                                  // 0x7f2db0, the smoothed position of the object
int g_CamShakeRoll = 0;                                      // 0x7f2dbc
VECTOR g_CamSpeed = { 0 };                                   // 0x7f2dc0, the smoothed speed
int g_7f2dcc = 0;                                            // 0x7f2dcc, not used

// The state of the camera (0x7f2dd0, 0x44 bytes, cleared as one block).
int g_CamMode = 0;                                           // 0x7f2dd0
OBJECT *g_CamTarget = 0;                                     // 0x7f2dd4
PLACE g_CamPlace = { 0 };                                    // 0x7f2dd8
VECTOR g_CamPos = { 0 };                                     // 0x7f2df0, the fixed place of mode 3
int g_CamPosYaw = 0;                                         // 0x7f2dfc, the angles of the fixed place (zero)
int g_CamPosPitch = 0;                                       // 0x7f2e00
int g_CamPosRoll = 0;                                        // 0x7f2e04
int g_CamAngle = 0;                                          // 0x7f2e08
int g_CamDist = 0;                                           // 0x7f2e0c
int g_CamHeight = 0;                                         // 0x7f2e10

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

// The state of the camera is one structure in retail (ClearCamera clears
// it as one block, and UpdateCamera has retail's registers only when its
// parts are members of one structure). Other files name its parts as
// separate globals, thus this file reads them through the first part. The
// order of the definitions of the globals (see there) keeps this correct.
// When the other files can change: make one global of this structure.
struct CAMERA {
    int mode;                                                // 0x00
    OBJECT *target;                                          // 0x04
    PLACE place;                                             // 0x08
    PLACE fixed;                                             // 0x20, the fixed place of mode 3
    int angle;                                               // 0x38
    int dist;                                                // 0x3c
    int height;                                              // 0x40
};
#define CAM ((CAMERA *)&g_CamMode)

// near: one byte long; 21 instructions differ, in four places. All the
// stack slots and the other code agree with retail.
// 1. The shake at the end: retail keeps fs in memory (`fstps -0xc`, then
//    `flds -0xc; fmuls k` for each term) and schedules the store and the
//    loads freely (the store comes after the `imul` of the amplitude, each
//    load comes before the integer `add` of the term before it). `volatile`
//    gives the store and the loads, but in the order of the statements.
//    Without `volatile` VC6 keeps fs on the FPU stack (`fld %st(1)`), and
//    then x does not get the slot of fs and all the scalar slots move.
//    Tried for a float in memory that is not volatile (no change, fs stays
//    on the FPU stack): a dead use of fs and of its address, a first value
//    0.0f, a second value in a dead branch, `const`, a union with x, an
//    inline function with float parameters.
// 2. The same shake: retail loads g_b635d4 into ecx, ours into edx.
// 3. The last SinCos: retail has `lea -4,%ecx; push; lea -8,%edx; push`,
//    ours has edx then ecx. Tried: the yaw in a statement of its own, the
//    yaw as an assignment in the argument, other orders of the
//    declarations.
// 4. Mode 3: retail loads the x of the fixed place into eax after the
//    `add` of the y, ours loads it into edx before the `add`; then retail
//    loads the target into edx, ours into ecx. Tried: a local for the y,
//    the assignment in the argument, a local for the ground height.
// Facts that made the rest agree: the camera state is one structure (x
// goes to ebx, the mode to edi); the sum of the pushes, the sphere and the
// push are 16-byte vectors (retail keeps two parts of the sum in registers
// and stores each part again after each add); `i * 0x10000` gives the
// step in a stack slot; the locals of each block are declared in the
// block (their slots are shared); fs is the first local of the function.
// 0x43b5e0: the place of the camera of a vehicle. Mode 0: the place of
// the object (a soldier: the eye of the player or the place of the
// gunner), with the shake of the view; mode 1: behind the smoothed place
// at the distance g_CamHeight, nearer when it would go into the objects of
// the vehicle, above the water and the ground; mode 3: a fixed place
// beside the object, again when the object is far from it. Then the
// camera looks at the smoothed place, with the shake of the view.
void UpdateCamera(void)
{
    volatile float fs;
    int x = g_CamSmooth.x;
    int y = g_CamSmooth.y;
    int z = g_CamSmooth.z;

    if (!CAM->target || !g_PlayerState.player) {
        CAM->place.angle.x = 0;
        CAM->place.angle.y = 0;
        CAM->place.angle.z = 0;
        CAM->place.pos.x = 0;
        CAM->place.pos.y = 0;
        CAM->place.pos.z = 0;
        return;
    }
    if (!CAM->mode) {
        CAM->place.pos.x = CAM->target->pos.x;
        CAM->place.pos.y = CAM->target->pos.y;
        CAM->place.pos.z = CAM->target->pos.z;
        CAM->place.angle.z = CAM->target->roll;
        CAM->place.angle.x = CAM->target->yaw;
        CAM->place.angle.y = CAM->target->pitch;
        if (CAM->target->def->category != 3)
            CAM->place.pos.z += 0x10000;
        else if (g_PlayerState.player->attach)
            GunnerPlace(&CAM->place, g_PlayerState.player);
        else {
            CAM->place.pos.x += OBJ_FIELD(g_PlayerState.player, int, 0x3c);
            CAM->place.pos.y += OBJ_FIELD(g_PlayerState.player, int, 0x40);
            CAM->place.pos.z += OBJ_FIELD(g_PlayerState.player, int, 0x44);
            CAM->place.angle.y += g_PlayerState.player->spin;
            CAM->place.angle.z = (OBJ_FIELD(g_PlayerState.player, int, 0x84) >> 2) + g_PlayerState.player->counter;
        }
        if (g_CamShake) {
            int a = g_CamShake;

            if (a > 0x40)
                a = 0x40;
            g_CamShakeRoll = (((g_b635d4 * 2) >> 5) + g_CamShakeRoll * 7) >> 3;
            g_CamShakePitch = (((g_b635d4 << 17) >> 5) + g_CamShakePitch * 7) >> 3;
            g_CamShakeYaw = (((g_b635d4 << 9) >> 5) + g_CamShakeYaw * 7) >> 3;
            CAM->place.angle.z += (g_CamShakeRoll * a) >> 6;
            CAM->place.angle.y += (g_CamShakePitch * a) >> 6;
            CAM->place.angle.x += (g_CamShakeYaw * a) >> 6;
        }
    } else if (CAM->mode == 1) {
        int hit;
        int i;
        int k;
        int d;
        int lim;
        int g;
        OBJECT **list;
        PLACE p;
        MATRIX m;
        VEC4 out;
        VEC4 pt;
        VEC4 sum;

        if (g_PlayerState.player->flags & 4) {
            if (CAM->height > 0x70000)
                CAM->height -= 0x10000;
            else if (CAM->height > 0x30000) {
                if (CAM->height - 0x30000 > 8)
                    CAM->height -= (CAM->height - 0x30000) >> 3;
                else
                    CAM->height = 0x30000;
            }
        }
        p.pos.x = g_CamSmooth.x;
        p.pos.y = g_CamSmooth.y;
        p.pos.z = g_CamSmooth.z;
        p.angle.x = CAM->target->yaw + CAM->angle;
        p.angle.y = CAM->target->pitch + CAM->dist;
        p.angle.z = 0;
        PlaceMatrix(&m, &p);
        p.pos.x = 0x2000;
        p.pos.y = 0x2000;
        p.pos.z = 0x2000;
        TransformPoint(&m, &p.pos, &p.pos);
        x = p.pos.x;
        y = p.pos.y;
        z = p.pos.z;
        m.m[3] = x;
        m.m[7] = y;
        m.m[11] = z;
        if (OBJ_FIELD(CAM->target, int, 0x220) && CAM->height < 0x80000) {
            list = OBJ_FIELD(CAM->target, OBJECT **, 0x21c);
            hit = 0;
            sum.z = 0;
            sum.y = 0;
            sum.x = 0;
            for (i = 1; i < CAM->height >> 14; i++) {
                if (hit)
                    break;
                d = (i * 0x10000) >> 2;
                if (d > CAM->height)
                    d = CAM->height;
                p.pos.x = -d;
                p.pos.y = 0;
                p.pos.z = 0;
                TransformPoint(&m, &p.pos, &p.pos);
                pt.x = p.pos.x;
                pt.y = p.pos.y;
                pt.z = p.pos.z;
                pt.w = 0x4000;
                for (k = 0; k < OBJ_FIELD(CAM->target, int, 0x220); k++) {
                    if (SpheresHitObject(&pt, &pt.w, 2, list[k], &out)) {
                        sum.x += out.x;
                        sum.y += out.y;
                        sum.z += out.z;
                        hit = 1;
                    }
                }
            }
            if (hit == 1) {
                float len = (float)sqrt((float)sum.x * (float)sum.x + (float)sum.y * (float)sum.y + (float)sum.z * (float)sum.z);
                float dot = (float)fabs(sum.z / len * (m.m[8] * (1.0f / 4194304)) + sum.y / len * (m.m[4] * (1.0f / 4194304))
                                        + sum.x / len * (m.m[0] * (1.0f / 4194304)));

                if (dot < 0.01f)
                    dot = 0.01f;
                p.pos.x = (int)(len / dot) - d;
                if (p.pos.x > -0x4000)
                    p.pos.x = -0x4000;
                p.pos.y = 0;
                p.pos.z = 0;
                TransformPoint(&m, &p.pos, &p.pos);
            }
        } else {
            p.pos.x = -CAM->height;
            p.pos.y = 0;
            p.pos.z = 0;
            TransformPoint(&m, &p.pos, &p.pos);
        }
        lim = g_b63374 + 0x4000;
        if (g_PlayerState.player->pos.z > lim && p.pos.z < lim)
            p.pos.z = lim;
        if (g_PlayerState.player->flags & 0x10)
            g = 0;
        else
            g = GroundHeight(p.pos.x, p.pos.y) + 0x4000;
        if (p.pos.z < g)
            p.pos.z = g;
        CAM->place = p;
    }
    if (CAM->mode == 3) {
        int d;
        int c, s;

        CAM->place = CAM->fixed;
        d = Distance(abs(CAM->target->pos.x - CAM->fixed.pos.x), abs(CAM->target->pos.y - CAM->fixed.pos.y),
                     abs(CAM->target->pos.z - CAM->fixed.pos.z));
        if (!(g_ShotFlags & 4) && d > 0x140000) {
            SinCos(CAM->target->yaw - 0x71c71c0, &s, &c);
            CAM->fixed.pos.x = CAM->target->pos.x + FixedMul22(0x60000, c);
            CAM->fixed.pos.y = CAM->target->pos.y + FixedMul22(0x60000, s);
            CAM->fixed.pos.z = GroundHeight(CAM->fixed.pos.x, CAM->fixed.pos.y) + 0x10000;
            if (CAM->fixed.pos.z < CAM->target->pos.z)
                CAM->fixed.pos.z = CAM->target->pos.z;
        }
    }
    if (CAM->mode) {
    int dx, dy, dz;
    int yaw, pitch;
    int c, s;

    dx = x - CAM->place.pos.x;
    dy = y - CAM->place.pos.y;
    dz = z - CAM->place.pos.z;
    CAM->place.angle.x = yaw = (int)(atan2((double)dy, (double)dx) * (2147483648.0 / 3.14159265358979323846));
    SinCos(yaw, &s, &c);
    pitch = (int)(atan2((double)dz, (double)(FixedMul22(dx, c) + FixedMul22(dy, s)))
                  * (2147483648.0 / 3.14159265358979323846));
    CAM->place.angle.y = pitch;
    CAM->place.angle.z = 0;
    if (g_CamShake) {
        int a;
        double amp;
        float ff;
        int roll;

        a = g_CamShake * 4;
        if (a > 0xff)
            a = 0xff;
        fs = (float)g_CamShake;
        amp = (double)((((g_b635d4 & 0xff) + 0x40) * a) >> 8);
        CAM->place.angle.x += (int)(sin(fs * 0.4f) * amp);
        pitch += (int)(sin(fs * 0.2857143f) * amp);
        roll = (int)(sin(fs * 0.18181819f) * amp);
        ff = (float)g_Frame;
        pitch -= (int)(sin(ff * 0.7352941f) * amp) >> 2;
        CAM->place.angle.y = pitch;
        roll -= (int)(cos(ff * 0.86206901f) * amp) >> 2;
        CAM->place.angle.z = roll;
    }
    }
}

// 0x43bd80: follows the object of the camera: the smoothed speed (from the
// move of the player) and position.
// near: retail keeps v in memory (a frame of 0xc bytes) and does each step
// of the ease for the three parts together (three `sub mem,reg`, three
// add 4, three sar 2, three `add reg,mem`); it also keeps 0x1000000 in ecx.
// Retail does not keep the parts of g_CamSmooth in registers between the
// `sub` and the `add`: ours does. Tried: the ease written in the function
// (through a pointer to v, with a VECTOR d, with `d = v` and compound
// operators), Ease with one operator for each statement, Ease with v by
// value, Ease that changes v in place through its pointer, Ease with a
// structure copy of v first, a class with operators -=, += and >>=. An
// array `int v[3]` gives retail's frame and retail's first 40
// instructions, but VC6 keeps two of its three parts in registers.
void FollowCamera(void)
{
    OBJECT *p;
    VECTOR v;
    int dx, dy, dz;
    int yaw;

    if (!CAM->target)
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
    v.x = OBJ_FIELD(p, int, 0x3c) + CAM->target->pos.x;
    v.y = OBJ_FIELD(p, int, 0x40) + CAM->target->pos.y;
    v.z = OBJ_FIELD(p, int, 0x44) + CAM->target->pos.z;
    yaw = CAM->target->yaw;
    if (g_ControlKeys & 0x10)
        CAM->angle -= 0x1000000;
    if (g_ControlKeys & 0x40)
        CAM->angle += 0x1000000;
    Ease(&g_CamSmooth, &v);
    g_CamYaw = yaw;
}

// 0x43bec0: the camera follows obj (mode 0: from the inside; 3: from a
// fixed place beside it).
void SetVehicleCamera(OBJECT *obj, int mode)
{
    int c, s;

    if (!obj)
        return;
    if (CAM->target != obj) {
        CAM->target = obj;
        CAM->angle = 0;
        CAM->dist = 0x4000000;
        CAM->height = 0x30000;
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
            CAM->mode = mode;
            SinCos(CAM->target->yaw - 0x71c71c0, &s, &c);
            g_CamPos.x = CAM->target->pos.x + FixedMul22(0x60000, c);
            g_CamPos.y = CAM->target->pos.y + FixedMul22(0x60000, s);
            int x = g_CamPos.x;
            g_CamPos.z = GroundHeight(x, g_CamPos.y) + 0x10000;
            if (g_CamPos.z < CAM->target->pos.z)
                g_CamPos.z = CAM->target->pos.z;
            return;
        }
    }
    if (CAM->mode != mode) {
        CAM->mode = mode;
        if (g_PlayerState.player && (g_PlayerState.player->flags & 4))
            CAM->height = 0xa0000;
    }
}

}
