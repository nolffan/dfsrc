// playertail.h -- the end of g_PlayerState (player.h): 0x96c6dc..0x96d0d8.
// These fields were globals of their own; the macros keep their names. A
// header of its own: the declarations of player.h change the code of
// scores.cpp's DrawEndGame (DFBHD.md: the number of declarations).

#ifndef PLAYERTAIL_H
#define PLAYERTAIL_H

#include "player.h"
struct PLAYERTAIL {
    int level;                                  // 0x96c6dc
    int shownlevel;                             // 0x96c6e0
    int sightzoom;                              // 0x96c6e4, the zoom of the lines of the sight
    int boboffset;                              // 0x96c6e8, the bob of the view (bms.cpp)
    int bobspeed;                               // 0x96c6ec
    int bobpush;                                // 0x96c6f0
    int targetkind;                             // 0x96c6f4, the targets of the player's helicopter
    int lasttarget;                             // 0x96c6f8
    OBJECT *targets[8];                         // 0x96c6fc
    OBJECT *lasttargets[8];                     // 0x96c71c, ClearKills clears it too
    RADIOQUEUE radio;                           // 0x96c73c (dbf.cpp)
    int firereadyframe;                         // 0x96c764
    int unknown4d8;                             // 0x96c768 (waypoint.cpp), counts down
    int unknown4dc;                             // 0x96c76c (clientmsg.cpp), a distance
    int unknown4e0;                             // 0x96c770
    char slots[0x960];                          // 0x96c774, 60 weapon slots (WPNSLOT, 0x28 bytes; dcb.cpp)
    int unknowne44;                             // 0x96d0d4
};
#define g_PlayerTail (*(PLAYERTAIL *)((char *)&g_PlayerState + 0x44c))

#define g_Level              (g_PlayerTail.level)
#define g_ShownLevel         (g_PlayerTail.shownlevel)
#define g_SightZoom          (g_PlayerTail.sightzoom)
#define g_BobOffset          (g_PlayerTail.boboffset)
#define g_BobSpeed           (g_PlayerTail.bobspeed)
#define g_BobPush            (g_PlayerTail.bobpush)
#define g_TargetKind         (g_PlayerTail.targetkind)
#define g_LastTarget         (g_PlayerTail.lasttarget)
#define g_Targets            (g_PlayerTail.targets)
#define g_LastTargets        (g_PlayerTail.lasttargets)
#define g_Radio              (g_PlayerTail.radio)
#define g_FireReadyFrame     (g_PlayerTail.firereadyframe)
#define g_96c768             (g_PlayerTail.unknown4d8)
#define g_96c76c             (g_PlayerTail.unknown4dc)
#define g_96c774             (g_PlayerTail.slots)

#endif
