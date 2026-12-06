// actor.cpp -- the actors of the cut scenes (the list at 0xb5a478 that
// cinema.cpp fills): find the actor of an id, delete the actors of a
// scene; the colour argument of the renderer; the default settings of the
// cut scenes.
// Reconstructed for dfsrc from dfbhd.exe (0x41a710..0x41a850); the
// fifteenth object of the link. The name of the file is ours.

#include "client.h"

// An actor of a cut scene.
class CActor {
public:
    virtual void v00();
    virtual void v04();
    virtual void v08();
    virtual void v0c();
    virtual void v10();
    virtual void v14();
    virtual void v18();
    virtual void v1c();
    virtual void v20();
    virtual int Type();                         // +0x24
    ~CActor();                                  // 0x4f04b0

    int time;                                   // +0x04, when it started
    char unknown08[0x10 - 0x08];
    int scene;                                  // +0x10, 1: of the current scene
    char unknown14[0x1c - 0x14];
    CActor *next;                               // +0x1c
    int id;                                     // +0x20
};

// A colour that is given by value.
class CColor {
public:
    CColor(unsigned long c);
    unsigned long color;
};

// The default settings of the cut scenes (0x718178).
struct CINEMASETTINGS {
    int unknown00;
    int unknown04;
    int unknown08;
    int unknown0c;
    int unknown10;
    int unknown14;
    int unknown18;
    int unknown1c;
    int unknown20;
    int unknown24;
    CINEMASETTINGS();
};

// The globals of this file whose classes have an empty constructor.
struct CINEMAPOINT {
    int x, y, z;
    CINEMAPOINT() {}
};

inline CINEMASETTINGS::CINEMASETTINGS()
{
    unknown00 = 1;
    unknown04 = 1;
    unknown08 = 7;
    unknown0c = 7;
    unknown10 = 1;
    unknown14 = 1;
    unknown18 = 1;
    unknown1c = 1;
    unknown20 = 1;
    unknown24 = 1;
}

extern "C" {
CActor *FindActor(int id);
void DeleteSceneActors(void);
}

extern CActor *g_Actors;                                     // 0xb5a478

CINEMAPOINT g_CinemaPoint1;                                  // 0x41a710 (its initialiser)
CINEMAPOINT g_CinemaPoint2;                                  // 0x41a720
CINEMAPOINT g_CinemaPoint3;                                  // 0x41a730
unsigned char g_Unknown71816c;                               // 0x71816c (cinema.cpp)
int g_ActorTime;                                            // 0x718174
CINEMASETTINGS g_CinemaSettings;                             // 0x718178 (0x41a740)
CINEMAPOINT g_CinemaPoint4;                                  // 0x41a780
CINEMAPOINT g_CinemaPoint5;                                  // 0x41a790

// 0x41a7a0
CColor::CColor(unsigned long c)
{
    color = c;
}

// 0x41a7b0: the newest actor of type 3 with this id; an older one only
// if there is no other.
// near: retail tests best (edi) after best = age; ours tests age (eax).
// best = age before found = a removes one of the two differences.
// Tried (no change): if ((best = age) < 0); the test written as
// "if ((age < 0 || age >= best) && found) continue;" before the body.
CActor *FindActor(int id)
{
    CActor *a;
    CActor *found = 0;
    int best = 0x1000;
    int age;

    for (a = g_Actors; a; a = a->next) {
        if (a->Type() == 3 && a->id == id) {
            age = g_ActorTime - a->time;
            if ((age >= 0 && age < best) || !found) {
                best = age;
                found = a;
                if (best < 0)
                    best = 0x1000;
            }
        }
    }
    return found;
}

// 0x41a810: deletes the actors of the scene, except those of type 10.
void DeleteSceneActors(void)
{
    CActor *a;
    CActor *next;

    for (a = g_Actors; a; a = next) {
        next = a->next;
        if (a->scene == 1 && a->Type() != 10)
            delete a;
    }
}
