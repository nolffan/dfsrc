// cinema.cpp -- the cut scenes: the scripts (PRIMARYCAMERA_INDEX,
// CHAPTERMARKER, LETTERBOX, TELETYPE, TEXTFADE, EDITFADE), the actors of a
// scene (actor.cpp), the cameras, the time of a scene and its font
// (couri20b.fnt). Reconstructed for dfsrc from dfbhd.exe
// (0x4ed580..0x4efd52). The name of the file is ours.

#include <stdio.h>
#include <string.h>
#include "object.h"
#include "render1.h"

extern OBJECT *g_Player;                                     // 0x96c290
extern int g_Unknown7f2dd0;                                  // 0x7f2dd0
extern PLACE g_Unknown7f2dd8;                                // 0x7f2dd8
extern int g_Unknowna033c0;                                  // 0xa033c0

FILE *g_CinemaFile;                                          // 0xb5a470, the script that is saved
CActor *g_Actors;                                         // 0xb5a478
int g_CinemaOn;                                              // 0xb5b908
int g_Unknownb5b90c;                                         // 0xb5b90c
int g_CinemaMode;                                            // 0xb5b900
int g_Unknownb5ba78;                                         // 0xb5ba78
int g_CinemaTime;                                            // 0xb5b400
int g_CinemaStart;                                           // 0xb5b3f8
int g_CinemaEnd;                                             // 0xb5b3dc
int g_CinemaCamera;                                          // 0xb5b3fc
CINECAMERA g_CinemaCameras[32];                              // 0xb5b910

// 0x4eef70
void UpdateCinema(void)
{
    g_Unknownb5ba78 = 0;
    if (g_CinemaOn) {
        Unknown4f0500();
        switch (g_CinemaMode) {
        case 1:
            Unknown4ef9b0();
            break;
        case 2:
            Unknown4f2cd0();
            break;
        }
    }
}

// 0x4eefa0
void ResetCinemaTime(void)
{
    g_CinemaTime = -1;
}

// The first and the last time of the actors; at the end, the scene stops.
static inline int CinemaEnded(void)
{
    CActor *a;

    g_CinemaStart = 0x40000000;
    g_CinemaEnd = 0;
    for (a = g_Actors; a; a = a->next) {
        if (a->time < g_CinemaStart)
            g_CinemaStart = a->time;
        if (a->time + a->length > g_CinemaEnd)
            g_CinemaEnd = a->time + a->length;
    }
    if (g_CinemaTime >= g_CinemaEnd) {
        g_CinemaOn = 0;
        g_Unknownb5b90c = 0;
        g_Unknowna033c0 = 0;
        return 1;
    }
    return 0;
}

// 0x4eefb0: 1 while a scene runs.
int CinemaRunning(void)
{
    if (!g_CinemaOn)
        return 0;
    return !CinemaEnded();
}

// 0x4ef050: the place of the camera of the scene.
void GetCinemaPlace(PLACE *place)
{
    if (g_CinemaCamera)
        *place = g_CinemaCameras[g_CinemaCamera].place;
    else if (!g_Unknown7f2dd0)
        *place = g_Player->place;
    else
        *place = g_Unknown7f2dd8;
}

// 0x4ef0b0
int CinemaCameraOn(void)
{
    if (!g_CinemaOn)
        return 0;
    return g_CinemaCamera != 0;
}

// 0x4ef0d0
void StepCinema(void)
{
    if (!g_CinemaOn)
        return;
    if (!CinemaEnded())
        Unknown4f0bf0();
}

int g_CinemaTargetWidth;                                     // 0xb5a594
int g_CinemaTargetHeight;                                    // 0xb5b8e4
GTarget *g_CinemaTarget;                                     // 0xb5b880
GMaterial *g_CinemaMat;                                      // 0xb5a9dc

// 0x4ed720
void InitCinemaTarget(void)
{
    g_CinemaTargetWidth = 0x40;
    g_CinemaTargetHeight = 0x20;
    g_CinemaTarget = GTarget_New(0x40, 0x20);
    g_CinemaMat = Ghw_CreateMaterial(0, 0x621);
}

// 0x4ed760
void FreeCinemaTarget(void)
{
    if (g_CinemaTarget) {
        GTarget_Delete(g_CinemaTarget);
        g_CinemaTarget = 0;
    }
}

// 0x4f05b0: the actors of the time, those without flag 1 first.
void DrawActors(void)
{
    CActor *a;

    for (a = g_Actors; a; a = a->next) {
        if (!(a->flags & 1) && g_CinemaTime >= a->time && g_CinemaTime <= a->time + a->length)
            a->Draw();
    }
    for (a = g_Actors; a; a = a->next) {
        if ((a->flags & 1) && g_CinemaTime >= a->time && g_CinemaTime <= a->time + a->length)
            a->Draw();
    }
}
