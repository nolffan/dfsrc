// waypoint.cpp -- the views of the scopes of the weapons (VIEWSTATE, two of
// them), the change of the weapon of the player, the waypoints that the
// players send and the cameras.
// Reconstructed for dfsrc from dfbhd.exe (0x487190..0x4884f0). The name of
// the file is ours.

#include <string.h>
#include "action.h"
#include "world.h"

// 0x487190, 0x4871a0: two empty initialisers (todo: their objects).

// 0x4871b0, 0x487210: the initialisers of the two views.
VIEWSTATE g_View;                                            // 0x96b618
VIEWSTATE g_View2;                                           // 0x96c230

extern "C" {
void SelectWeapon(WEAPON *w);                                // 0x487270
int IsThirdPerson(void);                                     // 0x52ce00
void PlayMenuSound(int sound);                                  // 0x4be3a0
int DropAngle(WEAPONDEF *def, int range, int *pdrop);        // 0x4cd8f0
void VehicleEye(PLACE *out, int a, MATRIX *m, OBJECT *vehicle, void *cam, int b); // 0x4d3f30

void EmptyWeapons(int unused, WEAPON *slots, OBJECT *obj);   // 0x4cd290
void SlotsAmmo(WEAPON *slots, int *ammo, int mode);          // 0x4c94b0
void ReloadWeapons(int unused, WEAPON *slots, OBJECT *obj);  // 0x4cd120
char *FindPlayer(OBJECT *obj);                               // 0x4b1650
void PlayerAmmoPowerup(OBJECT *obj);
void ChangeRange(int delta);
void CycleWeapon(int dir);
int ClampZoom(void);
void EyePlace(PLACE *out, OBJECT *obj, char *cam);
}

extern PLAYERSTATE g_PlayerState;                             // 0x96c290

extern int g_Multiplayer;                                    // 0x9f2188
extern int g_Replay;                                         // 0x9f2190
extern int g_SessionPort;                                    // 0x9fb17c (g_Session+0x2c)
extern int g_RangeSound;                                     // 0xa02024

// The weapon in the hands of an object.
#define CURWEAPON(obj) FIELD(obj, 0xdc, WEAPON *)

// 0x487570: the range of the sight of the weapon of the player (in steps
// of WEAPONDEF+0x38, at most WEAPONDEF+0x30; -1 is no range, except in a
// network game without the flag 0x10000) and its drop angle, that is
// added to the pitch of the player.
// near: retail reads WEAPON+0xc again for the test of the change; our
// compiler keeps the first read.
void ChangeRange(int delta)
{
    WEAPON *w;
    int max;
    int r;
    int old;

    if (IsThirdPerson() && (w = CURWEAPON(g_PlayerState.player)) != 0 && w->def
        && (max = w->def->unknown30) != 0) {
        r = delta + w->clips;
        if (r > max)
            r = max;
        if (g_Multiplayer && !(g_SessionPort & 0x10000)) {
            if (r < 0)
                r = 0;
        } else if (r < -1)
            r = -1;
        if (w->clips != r)
            PlayMenuSound(g_RangeSound);
        old = w->unknown08;
        w->clips = (char)r;
        if (r >= 0)
            w->unknown08 = DropAngle(w->def, w->def->clipsize * (char)r << 16, 0);
        else
            w->unknown08 = 0;
        if (old != w->unknown08)
            g_PlayerState.player->pitch += w->unknown08 - old;
    }
}

// 0x4880b0: the next (dir > 0) or the previous weapon of the player that
// is in his slots.
// near: retail has an epilogue of its own for the end of the loop
// (block order).
void CycleWeapon(int dir)
{
    WEAPONDEF *def;
    WEAPON *w;
    int start;
    int i;

    if (!g_PlayerState.player->attach && CURWEAPON(g_PlayerState.player)
        && (def = CURWEAPON(g_PlayerState.player)->def) != 0) {
        if (dir > 0)
            dir = 1;
        else if (dir < 0)
            dir = -1;
        else if (!dir)
            return;
        start = def->slot * 25 + def->index;
        i = start;
        for (;;) {
            i += dir;
            if (i >= 250)
                i = 0;
            else if (i < 0)
                i = 249;
            w = &g_PlayerState.weapons[i];
            if (w->def)
                break;
            if (i != start)
                continue;
            return;
        }
        if (i != start) {
            g_PlayerState.unknown14c = i;
            SelectWeapon(w);
        }
    }
}

// 0x488150: the ammunition powerup: the weapons of obj (the player, or
// his record on the server) are filled again.
void PlayerAmmoPowerup(OBJECT *obj)
{
    char *rec;

    if (g_Replay) {
        rec = FindPlayer(obj);
        if (rec) {
            EmptyWeapons((int)(rec + 0x6878), (WEAPON *)(rec + 0xe0), obj);
            SlotsAmmo((WEAPON *)(rec + 0xe0), (int *)(rec + 0x6800), FIELD(rec, 0x68a0, int));
            ReloadWeapons((int)(rec + 0x6878), (WEAPON *)(rec + 0xe0), obj);
            return;
        }
        if (obj == g_PlayerState.player) {
            EmptyWeapons((int)g_PlayerState.slotammo, g_PlayerState.weapons, obj);
            SlotsAmmo(g_PlayerState.weapons, g_PlayerState.ammo, FIELD(g_PlayerState.player, 0x244, int));
            ReloadWeapons((int)g_PlayerState.slotammo, g_PlayerState.weapons, obj);
        }
    } else if (obj == g_PlayerState.player) {
        EmptyWeapons((int)g_PlayerState.slotammo, g_PlayerState.weapons, obj);
        SlotsAmmo(g_PlayerState.weapons, g_PlayerState.ammo, FIELD(g_PlayerState.player, 0x244, int));
        ReloadWeapons((int)g_PlayerState.slotammo, g_PlayerState.weapons, obj);
    }
}

// 0x488260: the zoom of the weapon of the player (WEAPON+0x10) within
// 2..the maximum of its definition (+0x34); the maximum if it is 0.
int ClampZoom(void)
{
    WEAPON *w;
    int max;

    w = CURWEAPON(g_PlayerState.player);
    max = w->def->unknown34;
    if (!w->unknown10)
        w->unknown10 = max;
    if (w->unknown10 < 2)
        w->unknown10 = 2;
    else if (w->unknown10 > max)
        w->unknown10 = max;
    return w->unknown10;
}

// 0x488450: the place of the eye of obj: the place of the camera cam, the
// eye in a vehicle, or the position of the object with its eye offset
// (OBJECT+0x3c) and its pitch with the aim (OBJECT+0x68).
void EyePlace(PLACE *out, OBJECT *obj, char *cam)
{
    MATRIX m;

    if (cam && cam[0x58]) {
        *out = *(PLACE *)(cam + 0x40);
        return;
    }
    if (obj->attached && (obj->attached->def->flags & 0x20)) {
        VehicleEye(out, 0, &m, obj->attached, cam, 0);
        return;
    }
    out->pos.x = obj->pos.x + FIELD(obj, 0x3c, int);
    out->pos.y = obj->pos.y + FIELD(obj, 0x40, int);
    out->pos.z = obj->pos.z + FIELD(obj, 0x44, int);
    out->angle.x = obj->yaw;
    out->angle.y = obj->pitch + obj->spin;
    out->angle.z = obj->roll;
}
