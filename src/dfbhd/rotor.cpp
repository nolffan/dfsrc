// rotor.cpp -- the camera that follows a vehicle: its mode, the object
// that it follows, its place, the smoothed position and speed of the
// object, its angle and distance (the keys of the controls turn it).
// Reconstructed for dfsrc from dfbhd.exe (0x43b560..0x43c000). The name
// of the file is ours (from the first map); the object starts with its
// initialisers (0x43b560..0x43b5a0) and owns the .bss 0x7f2d98..0x7f2e24.

#include <string.h>
#include "object.h"
#include "vehicle.h"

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

extern OBJECT *g_Player;                                     // 0x96c290
extern int g_ControlKeys;                                    // 0x87236c

extern "C" {
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750
int GroundHeight(int x, int y);                              // 0x5409a0
int SetSoundOption(int value);                               // 0x562a30
}

ROTOREMPTY g_RotorEmpty1;
ROTOREMPTY g_RotorEmpty2;
ROTOREMPTY g_RotorEmpty3;
ROTOREMPTY g_RotorEmpty4;
ZVECTOR g_7f2e18;                                            // 0x7f2e18

int g_CamYaw;                                                // 0x7f2d9c, the yaw of the object
VECTOR g_CamMove;                                            // 0x7f2da0, the last move of the player (x 256)
VECTOR g_CamSmooth;                                          // 0x7f2db0, the smoothed position of the object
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

// 0x43bd80: follows the object of the camera: the smoothed speed (from the
// move of the player) and position.
// near: retail keeps v in memory (a frame of 0xc bytes) and adds the three
// parts of each step together.
void FollowCamera(void)
{
    OBJECT *p;
    VECTOR v;
    int dx, dy, dz;
    int yaw;

    if (!g_CamTarget)
        return;
    p = g_Player;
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
            int permTmp0 = g_CamPos.x;
            g_CamPos.z = 0x10000 + GroundHeight(permTmp0, g_CamPos.y);
            if (g_CamPos.z < g_CamTarget->pos.z)
                g_CamPos.z = g_CamTarget->pos.z;
            return;
        }
    }
    if (g_CamMode != mode) {
        g_CamMode = mode;
        if (g_Player && (g_Player->flags & 4))
            g_CamHeight = 0xa0000;
    }
}

}
