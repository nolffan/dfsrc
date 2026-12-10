// camera.h -- the state of the camera (rotor.cpp, 0x7f2dd0, 0x44 bytes).
//
// The state is one structure in retail: ClearCamera (0x43b5c0) clears it
// as one block, and UpdateCamera has retail's registers only when its
// parts are members of one object. The old names of the parts are macros
// for the members.

#ifndef CAMERA_H
#define CAMERA_H

#include "vecmath.h"

struct OBJECT;

struct CAMSTATE {
    int mode;                                   // 0x00
    OBJECT *target;                             // 0x04
    PLACE place;                                // 0x08
    PLACE fixed;                                // 0x20, the fixed place of mode 3
    int angle;                                  // 0x38
    int dist;                                   // 0x3c
    int height;                                 // 0x40
};

extern "C++" CAMSTATE g_Cam;                      // 0x7f2dd0 (rotor.cpp)

#define g_CamMode (g_Cam.mode)                  // 0x7f2dd0
#define g_CamTarget (g_Cam.target)              // 0x7f2dd4
#define g_CamPlace (g_Cam.place)                // 0x7f2dd8
#define g_CamPos (g_Cam.fixed.pos)              // 0x7f2df0
#define g_CamPosYaw (g_Cam.fixed.angle.x)       // 0x7f2dfc
#define g_CamPosPitch (g_Cam.fixed.angle.y)     // 0x7f2e00
#define g_CamPosRoll (g_Cam.fixed.angle.z)      // 0x7f2e04
#define g_CamAngle (g_Cam.angle)                // 0x7f2e08
#define g_CamDist (g_Cam.dist)                  // 0x7f2e0c
#define g_CamHeight (g_Cam.height)              // 0x7f2e10

#endif
