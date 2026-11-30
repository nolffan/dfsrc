// ocean.cpp -- the marks of the objects on the map (0x200), the sea and
// the sky that it reflects (ps.1.1 texm, sky1/sky2, w2a/w2b): its target,
// its vertex buffer and its draw.
// Reconstructed for dfsrc from dfbhd.exe (0x51de90..0x521600).

#include <string.h>
#include "render.h"

// A mark of an object (0x2c bytes).
struct MARK {
    int id;                                     // +0x00, -1: free
    char unknown04[0x24 - 0x04];
    int time;                                   // +0x24
    char unknown28[0x2c - 0x28];
};

D3DXMATRIX g_OceanMatrix;                                    // (an empty constructor, 0x51de90)
MARK g_Marks[0x200];                                         // 0xd068f8
GVertexBuffer g_OceanVB;                                     // 0xd787e8
GTarget *g_OceanTarget;                                      // 0xd96848
int g_OceanSize;                                             // 0xd9684c

extern int g_ShotFlags;                                      // 0x95b9e8
extern PLACE g_7f2dd8;                                       // 0x7f2dd8, the camera

// 0x51e030: counts down the time of the marks (of the first 256 only).
void UpdateMarks(int dt)
{
    MARK *m = g_Marks;
    int i;

    for (i = 0; i < 0x100; i++, m++) {
        if (m->id != -1) {
            m->time -= dt;
            if (m->time <= 0)
                m->id = -1;
        }
    }
}

// 0x51e070
void ClearMarks(void)
{
    MARK *m = g_Marks;
    int i;

    memset(m, 0, sizeof(g_Marks));
    for (i = 0; i < 0x200; i++, m++)
        m->id = -1;
}

// 0x51ea30: the target of the reflection: 256 or 512 pixels.
void CreateOceanTarget(void)
{
    g_OceanSize = g_ShotFlags ? 0x200 : 0x100;
    g_OceanTarget = GTarget_New(g_OceanSize, g_OceanSize);
    // 0x5b2560 is GMaterial::SetMode (folded with the method of the
    // targets).
    ((GMaterial *)g_OceanTarget)->SetMode(1);
}

// 0x51eb60
void FreeOceanTarget(void)
{
    if (g_OceanTarget) {
        GTarget_Delete(g_OceanTarget);
        g_OceanTarget = 0;
    }
}

// 0x51eb80
void FreeOceanVB(void)
{
    g_OceanVB.Free();
}

// 0x51eb90
void InitOceanVB(void)
{
    g_OceanVB.Init(0x1404c4, 0x40, 1000);
}

// 0x520f80: draws the sea from the camera.
void DrawOcean(void)
{
    PLACE p;

    p.pos.x = g_7f2dd8.pos.x;
    p.pos.y = g_7f2dd8.pos.y;
    p.pos.z = g_7f2dd8.pos.z;
    p.angle.x = g_7f2dd8.angle.x;
    p.angle.y = g_7f2dd8.angle.y;
    p.angle.z = g_7f2dd8.angle.z;
    DrawOceanFrom(&p);
}
