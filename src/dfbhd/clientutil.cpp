// clientutil.cpp -- handlers of the messages of the server about the
// player: the text of a player, the targets that it has locked, the
// objects that it carries.
// Reconstructed for dfsrc from dfbhd.exe (0x41cb60..0x41d6d0); the
// seventeenth object of the link. The name of the file is ours. Only
// some functions are written.

#include "object.h"
#include "client.h"

extern "C" {
void Unlock(int target, int unknown);                        // 0x489680
void PickUp(OBJECT *obj, int unknown);                       // 0x489a30
void GiveObject(OBJECT *from, OBJECT *to);                   // 0x489a60
void MsgUnknown41d120(int from, int *msg);
void MsgUnlock(int from, int *msg);
void MsgPickUp(int from, int *msg);
void MsgGive(int from, int *msg);
}

extern OBJECT *g_Objects;                                    // 0x715900
extern int g_7c7230;                                         // 0x7c7230
extern int g_95b8c4;                                         // 0x95b8c4
extern OBJECT *g_Player;                                     // 0x96c290
extern int g_Replay;                                         // 0x9f2190

// 0x41d120
void MsgUnknown41d120(int from, int *msg)
{
    if (!g_Replay)
        g_95b8c4 = *msg;
}

// 0x41d600: the server ends the lock of the player on a target.
void MsgUnlock(int from, int *msg)
{
    int a = *msg++;
    int target = *msg;

    if (target && OBJF(g_Player, int, 0x110) == target) {
        Unlock(a, 0);
        OBJF(g_Player, int, 0x110) = 0;
        OBJF(g_Player, int, 0x10c) = 0;
    }
}

// 0x41d650
void MsgPickUp(int from, int *msg)
{
    OBJECT *obj = &g_Objects[*msg];

    if ((obj->flags & 1) && (obj->flags & 4) && !g_7c7230)
        PickUp(obj, 0);
}

// 0x41d690
void MsgGive(int from, int *msg)
{
    int a = *msg++;
    int b = *msg;

    GiveObject(&g_Objects[a], &g_Objects[b]);
}
