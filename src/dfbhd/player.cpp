// player.cpp -- the player: his weapons and their modes, the target that
// he looks at, the sway of his aim, the overlay menu.
// Reconstructed for dfsrc from dfbhd.exe (0x4884f0..0x48b350). The name of
// the file is ours.

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "action.h"
#include "world.h"
#include "stats.h"
#include "grminst.h"

extern "C" {
void PlayerKeyEvent(int event, int arg);
void MenuMouse(int event, int arg);                          // 0x428b30 (neticon.cpp)
int menus_Loaded(void);                                      // 0x4dc2b0
int IsReady(WEAPON *w);                                      // 0x4c8ee0 (weapon.cpp)
int HasRounds(WEAPON *w, OBJECT *obj);                       // 0x4ca630 (weapon.cpp)
int CommandEvent(int event, int cmd, int a, int b, int c, int d, int joy); // 0x4640f0 (pilot.cpp)
void SetZoomFactor(float f);                                 // 0x488a10
int RandomB(void);                                           // 0x55e780
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
int ClientIdle(void);                                        // 0x4265a0
int menus_Loaded(void);                                      // 0x4dc2b0
void menus_FreeMenu(void);                                   // 0x4dc280
void menus_LoadMenu(char *file, void (*init)(void));         // 0x4dc1f0
void InitOverlayMenu(void);                                  // 0x4e9990

int AmmoCount(int cls, OBJECT *obj);                         // 0x4cd480
int WeaponAmmo(WEAPON *w, OBJECT *obj, int *ammo, int *clip); // 0x4cd520 (weapon.cpp)
void PlayMenuSound(int sound);                               // 0x4be3a0 (dbf.cpp)
void SelectSlotWeapon(int n);
void ResetWeaponSway(void);
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int scale);      // 0x55f260
void RotateMatrix(MATRIX *m, int yaw, int pitch, int roll);  // 0x55fe00
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
void MatrixAngles(PLACE *place, MATRIX *m);                  // 0x55e450 (fixmath.cpp)

int PlayerCanFire(OBJECT *obj);
void HudHitMark(OBJECT *obj, VECTOR *pos, int color);        // 0x50afb0
void PlayerHitFlash(OBJECT *obj, VECTOR *pos);
WEAPON *GiveWeapon(WEAPON *slots, OBJECT *owner, char *from); // 0x4c90e0
int BuildInt2(int *buf, int size, int a, int b);             // 0x423340
void NetSend(int type, int a, int to, void *data, int len);  // 0x4238a0
void SelectWeapon(WEAPON *w);                                // 0x487270
int PickupWeapon(OBJECT *obj, OBJECT *item);
void ToggleScope(void);
int Distance(int a, int b, int c);                           // 0x55e6a0
void NearestFlagBase(void);
int DropWeapon(OBJECT *obj);
int SelectWeaponId(int n);
void SendControl(OBJECT *obj, OBJECT *veh, int kind);        // 0x430de0 (control.cpp)
int WeaponDefIndex(WEAPONDEF *def);                          // 0x4cad90 (weapon.cpp)
void SendShot(OBJECT *obj, int a, int b, int v0, int v1, int v2, int v3, int v4,
              int v5, int x, int y, int z, int yaw, int pitch, int flags); // 0x423830 (clientmsg.cpp: short a, b, char flags)
void NearestBase(void);
void LowerWeapon(int raise);
void ResetZoom(void);
int WeaponMode1(void);
int WeaponMode2(void);
int WeaponReloading(void);
void SetTarget(OBJECT *obj);
void NewSway(void);
int PlayerUse(OBJECT *obj, int arg);
int UseObject(OBJECT *obj, int arg);
void CopyPlayerWeapons(void);
void StepLevel(void);
void ToggleOverlayMenu(void);
}

extern int g_9f72e0;                                         // 0x9f72e0
extern int g_Snd_DRY_CLAYSATCH;                              // 0xa02030 (dbf.cpp)
extern VECTOR g_CamSpeed;                                    // 0x7f2dc0 (rotor.cpp)
extern int g_FireReadyFrame;                                 // 0x96c764
extern int g_CamMode;                                         // 0x7f2dd0
extern OBJECT *g_Objects;                                    // 0x715900
extern int g_GameType;                                       // 0x9f21a4
extern VIEWSTATE g_View;                                     // 0x96b618 (waypoint.cpp)
extern VIEWSTATE g_View2;                                    // 0x96c230 (waypoint.cpp)

// A message to send (client.h).
struct MSGBUF {
    char data[0x400];
    int len;                                    // +0x400
};

extern MSGBUF g_Msg;                                         // 0x71e0b8

// The player and his weapons. The other files use its fields (they had
// globals of their own: g_Player, g_Ammo, g_SlotAmmo...).
PLAYERSTATE g_PlayerState;                                   // 0x96c290

WEAPON *g_SavedWeapon;                                       // 0x96b674
WEAPON g_SavedWeapons[250];                                  // 0x965858
int g_Level;                                                 // 0x96c6dc
int g_ShownLevel;                                            // 0x96c6e0
int g_BobOffset;                                             // 0x96c6e8, the bob of the view (bms.cpp)
int g_BobSpeed;                                              // 0x96c6ec
int g_BobPush;                                               // 0x96c6f0
int g_TargetKind;                                            // 0x96c6f4, the targets of the player's helicopter (helicopter.cpp)
int g_LastTarget;                                            // 0x96c6f8
OBJECT *g_Targets[8];                                        // 0x96c6fc
OBJECT *g_LastTargets[8];                                    // 0x96c71c, ClearKills clears it too
RADIOQUEUE g_Radio;                                          // 0x96c73c (dbf.cpp)

// The weapon in the hands of an object.
#define CURWEAPON(obj) FIELD(obj, 0xdc, WEAPON *)

// 0x488920: can obj fire its weapon? (the player: a weapon with a
// first-person model and its ammunition, not in a vehicle that the flag
// 0x7f2dd0 blocks; another object: not in a vehicle)
// Retail jumps from the test of the vehicle of another object to the last
// return 0: a goto to it gives the same code.
int PlayerCanFire(OBJECT *obj)
{
    WEAPON *w;
    WEAPONDEF *def;

    if (obj) {
        if (obj->flags & 4)
            return 0;
        w = CURWEAPON(obj);
        if (obj != g_PlayerState.player) {
            if (obj->attached)
                goto no;
            if (w && (def = w->def) != 0 && (def->flags & 0x10) && !AmmoCount(def->ammoclass, obj))
                return 0;
        } else {
            def = w ? w->def : 0;
            if (!def)
                return 0;
            if ((def->flags & 0x10) && !AmmoCount(def->ammoclass, obj))
                return 0;
            if (!w->def->fpmodel)
                return 0;
            if (obj->attached && (obj->attached->def->flags & 0x20) && g_CamMode)
no:             return 0;
        }
    }
    return 1;
}

// 0x488cc0: the scope of the weapon of the player in or out (the places
// at WEAPONDEF+0x7c and +0x94).
void ToggleScope(void)
{
    WEAPONDEF *def;

    if (g_PlayerState.player && CURWEAPON(g_PlayerState.player)
        && (def = CURWEAPON(g_PlayerState.player)->def) != 0 && (def->flags & 3) && !g_View.moving) {
        if (g_PlayerState.unknown150) {
            if (!g_View.start)
                g_View.Move(0xf, (VECTOR *)((char *)def + 0x94), (PLACE *)((char *)def + 0x7c));
            else
                g_View.Move(1, (VECTOR *)((char *)def + 0x94), (PLACE *)((char *)def + 0x7c));
            g_View.zoom = 0;
            g_PlayerState.unknown150 = 0;
            g_View.start = 1;
            return;
        }
        g_View.zoom = 1;
        def = CURWEAPON(g_PlayerState.player)->def;
        g_View.Move(0xf, (VECTOR *)((char *)def + 0x7c), (PLACE *)((char *)def + 0x94));
        g_View.start = 0;
    }
}

// 0x4889f0: the zoom of the player back to 1.
void ResetZoom(void)
{
    if (!(g_PlayerState.player->flags & 4) && !g_GameStats.winner)
        SetZoomFactor(1.0f);
}

// 0x488d90: the weapon of the player has the mode 1 (WEAPONDEF+0x28 bit
// 0) and it is in use (0x96c3e0).
int WeaponMode1(void)
{
    WEAPONDEF *def;

    def = CURWEAPON(g_PlayerState.player) ? CURWEAPON(g_PlayerState.player)->def : 0;
    if (!def)
        return 0;
    return (def->flags & 1 ? -1 : 0) & g_PlayerState.unknown150;
}

// 0x488dc0: the same for the mode 2 (bit 1).
int WeaponMode2(void)
{
    WEAPONDEF *def;

    def = CURWEAPON(g_PlayerState.player) ? CURWEAPON(g_PlayerState.player)->def : 0;
    if (!def)
        return 0;
    return (def->flags & 2 ? -1 : 0) & g_PlayerState.unknown150;
}

// 0x488df0: the weapon of the player runs the action 4 (reload).
int WeaponReloading(void)
{
    WEAPON *w;

    w = CURWEAPON(g_PlayerState.player);
    if (!(w ? w->def : 0))
        return 0;
    return w->mode == 4;
}

// 0x4890c0: the object that the player looks at (not an enemy soldier).
void SetTarget(OBJECT *obj)
{
    if (!obj || !(obj->flags & 1) || obj->side == g_PlayerState.player->side)
        g_PlayerState.unknown240 = (int)obj;
}

// 0x4890f0: in the games of the types 7 and 8, the nearest base of the
// side of the player (the object kinds 0x1002, 0x1004, 0x1007, 0x1006 for
// the sides 1..4) is his target.
// near: retail keeps the player in edi (loaded again after the call) and
// the pointer and the counter of the loop in stack slots (as NearestBase).
void NearestFlagBase(void)
{
    int best;
    int i;
    OBJECT **p;
    OBJECT *b;
    int d;

    if ((g_GameType == 7 || g_GameType == 8) && g_PlayerState.unknown23c > 1) {
        best = 0x7fffffff;
        for (i = 0, p = g_PlayerState.objects; i < g_PlayerState.unknown23c; i++, p++) {
            b = *p;
            if (b && b->def
                && (g_PlayerState.player->side != 2 || b->def->kind == 0x1004)
                && (g_PlayerState.player->side != 1 || b->def->kind == 0x1002)
                && (g_PlayerState.player->side != 3 || b->def->kind == 0x1007)
                && (g_PlayerState.player->side != 4 || b->def->kind == 0x1006)) {
                d = Distance(abs(abs(g_PlayerState.player->pos.x - b->pos.x)),
                             abs(abs(g_PlayerState.player->pos.y - b->pos.y)), 0);
                if (d < best) {
                    g_PlayerState.unknown240 = (int)*p;
                    best = d;
                }
            }
        }
    }
}

// 0x489200: in the games of the types 7 and 8, the nearest base of the
// side of the player (the object types 0xffb and 0xffd) is his target.
// near: retail keeps the pointer and the counter of the loop in stack
// slots and loads the player again after the call.
void NearestBase(void)
{
    int best;
    int i;
    OBJECT **p;
    OBJECT *b;
    int d;

    if ((g_GameType == 7 || g_GameType == 8) && g_PlayerState.unknown23c > 1) {
        best = 0x7fffffff;
        for (i = 0, p = g_PlayerState.objects; i < g_PlayerState.unknown23c; i++, p++) {
            b = *p;
            if (b && b->def && !(b->flags & 2)
                && (g_PlayerState.player->side != 2 || b->def->kind == 0xffb)
                && (g_PlayerState.player->side != 1 || b->def->kind == 0xffd)) {
                d = Distance(abs(abs(g_PlayerState.player->pos.x - b->pos.x)),
                             abs(abs(g_PlayerState.player->pos.y - b->pos.y)), 0);
                if (d < best) {
                    g_PlayerState.unknown240 = (int)*p;
                    best = d;
                }
            }
        }
    }
}

// 0x4892f0: the matrix and the place of the weapon of the player in the
// view: the place of the player (with the roll of the sway and twice the
// pitch of the aim), turned by WEAPONDEF+0x70, at the place WEAPONDEF+0x64
// with the recoil, the place of the view of the weapon and the smoothed
// speed of the camera (WEAPONDEF+0x7c when the player is dead or the game
// is over).
// Retail bug: with the flag 0x80000 it copies only 24 bytes of the matrix
// at OBJECT+0x88.
void ResetWeaponSway(void)
{
    OBJECT *pl;
    WEAPON *w;
    PLACE *p;
    int roll;
    int cx;
    int cy;
    int cz;
    VECTOR v;

    pl = g_PlayerState.player;
    w = CURWEAPON(pl);
    if (!w || !w->def)
        return;
    roll = pl->roll;
    pl->roll = (FIELD(pl, 0x84, int) >> 2) + FIELD(pl, 0x198, int);
    pl->pitch += pl->spin * 2;
    if (!(g_PlayerState.player->flags & 0x80000)) {
        if (pl->unknown12c)
            PlaceMatrixEx(&g_PlayerState.weaponmatrix, &pl->place, pl->unknown12c);
        else if (pl->def && pl->def->unknown184)
            PlaceMatrixEx(&g_PlayerState.weaponmatrix, &pl->place, pl->def->unknown184);
        else
            PlaceMatrix(&g_PlayerState.weaponmatrix, &pl->place);
    } else
        *(PLACE *)&g_PlayerState.weaponmatrix = FIELD(pl, 0x88, PLACE);
    pl->roll = roll;
    pl->pitch -= g_PlayerState.player->spin << 1;
    p = &FIELD(w->def, 0x64, PLACE);
    RotateMatrix(&g_PlayerState.weaponmatrix, p->angle.x, p->angle.y, p->angle.z);
    v.x = (p->pos.x << 8) + g_PlayerState.recoil.x;
    v.y = (p->pos.y << 8) + g_PlayerState.recoil.y;
    v.z = (p->pos.z << 8) + g_PlayerState.recoil.z;
    if (!(g_PlayerState.player->flags & 0x2000)
        && !(CURWEAPON(g_PlayerState.player) && CURWEAPON(g_PlayerState.player)->def
             && CURWEAPON(g_PlayerState.player)->mode == 4)) {
        v.x += g_PlayerState.weaponview.x;
        v.y += g_PlayerState.weaponview.y;
        v.z += g_PlayerState.weaponview.z;
    }
    cx = g_CamSpeed.x >> 7;
    cy = g_CamSpeed.y >> 7;
    cz = g_CamSpeed.z >> 7;
    if (cx > 0x400)
        cx = 0x400;
    if (cy > 0x400)
        cy = 0x400;
    if (cz > 0x1000)
        cz = 0x1000;
    if (cx < -0x400)
        cx = -0x400;
    if (cy < -0x400)
        cy = -0x400;
    if (cz < -0x1000)
        cz = -0x1000;
    v.x += cx;
    v.y += cy;
    v.z += cz;
    if ((g_PlayerState.player->flags & 4) || g_GameStats.winner)
        v = FIELD(w->def, 0x7c, VECTOR);
    TransformPoint(&g_PlayerState.weaponmatrix, &v, &v);
    g_PlayerState.weaponmatrix.m[3] = FIELD(g_PlayerState.player, 0x3c, int) + v.x;
    g_PlayerState.weaponmatrix.m[7] = FIELD(g_PlayerState.player, 0x40, int) + v.y;
    g_PlayerState.weaponmatrix.m[11] = FIELD(g_PlayerState.player, 0x44, int) + v.z;
    MatrixAngles(&g_PlayerState.weaponplace, &g_PlayerState.weaponmatrix);
}

// The weapon of the player becomes w (and its index, OBJECT+0x178).
inline void SetPlayerWeapon(OBJECT *pl, WEAPON *w)
{
    CURWEAPON(pl) = w;
    g_PlayerState.player->weapondef = WeaponDefIndex(CURWEAPON(g_PlayerState.player)->def);
}

// 0x489570: the player takes the weapon n (slot * 25 + place); without
// it, the first weapon of the slot; else his first weapon. 0 when he has
// none.
int SelectWeaponId(int n)
{
    OBJECT *pl;
    WEAPON *w;
    int slot;
    int idx;
    int i;

    pl = g_PlayerState.player;
    w = g_PlayerState.weapons;
    if (n != -1) {
        slot = n / 25;
        idx = n - slot * 25;
        if (pl && w[slot * 25 + idx].def) {
            SetPlayerWeapon(pl, &w[slot * 25 + idx]);
            return 1;
        }
        for (i = 0; i < 25; i++)
            if (w[slot * 25 + i].def) {
                if (pl)
                    SetPlayerWeapon(pl, &w[slot * 25 + i]);
                return 1;
            }
    }
    for (i = 0; i < 250; i++)
        if (w[i].def) {
            if (pl)
                SetPlayerWeapon(pl, &w[i]);
            return 1;
        }
    return 0;
}

// 0x489680: the player takes the next weapon of the slot of n (slot * 25
// + place) that he can fire; without a weapon in his hands, first the
// weapon n or his first weapon. The dry sound when the slot has none.
// near: retail keeps the player in ebx and n in its stack slot, and does
// not keep slot * 25 in a register (registers).
void SelectSlotWeapon(int n)
{
    WEAPON *w;
    WEAPONDEF *def;
    WEAPON *nw;
    int slot;
    int i;
    int base;
    int r;

    if (g_PlayerState.player->attach)
        return;
    slot = n / 25;
    n -= slot * 25;
    g_FireReadyFrame = 0;
    w = CURWEAPON(g_PlayerState.player);
    if (w && w->def && w->mode == 4 && w->def->slot == slot)
        return;
    if (!w || !w->def) {
        if (!SelectWeaponId(slot * 25 + n) && !SelectWeaponId(-1))
            return;
    }
    w = CURWEAPON(g_PlayerState.player);
    def = w->def;
    if (!g_PlayerState.player || !g_PlayerState.player->info)
        return;
    g_View.weapon = (def->flags & 3) ? w : 0;
    if (g_PlayerState.player->flags & 6)
        return;
    if (slot == def->slot) {
        i = def->index;
        n = i;
    } else {
        nw = &g_PlayerState.weapons[slot * 25 + n];
        if (nw->def && (FIELD(nw->def, 0x288, int) == 1 || FIELD(nw->def, 0x288, int) == 2
                        || AmmoCount(nw->def->ammoclass, g_PlayerState.player))) {
            g_PlayerState.unknown14c = slot * 25 + n;
            SelectWeapon(nw);
            return;
        }
        i = 0;
        n = 0;
    }
    base = slot * 25;
    do {
        i = (i + 1) % 25;
        nw = &g_PlayerState.weapons[base + i];
        if (nw->def) {
            r = WeaponAmmo(nw, g_PlayerState.player, 0, 0);
            if (FIELD(nw->def, 0x288, int) == 1 || FIELD(nw->def, 0x288, int) == 2 || r) {
                g_PlayerState.unknown14c = base + i;
                SelectWeapon(nw);
                return;
            }
        }
    } while (i != n);
    PlayMenuSound(g_Snd_DRY_CLAYSATCH);
}

// 0x489860: a new random direction of the sway of the aim.
void NewSway(void)
{
    int c;
    int s;
    int a;

    a = RandomB() << 16;
    SinCos2(a, &c, &s);
    g_PlayerState.swayx = c * 8;
    g_PlayerState.swayy = s * 8;
}

// 0x4898b0: the flashes of a hit on the player.
void PlayerHitFlash(OBJECT *obj, VECTOR *pos)
{
    char *e;

    FIELD(&g_PlayerState, 0x194, int) += 0x78;
    if (FIELD(&g_PlayerState, 0x194, int) > 0xff)
        FIELD(&g_PlayerState, 0x194, int) = 0xff;
    FIELD(&g_PlayerState, 0x190, int) += 10;
    if (FIELD(&g_PlayerState, 0x190, int) > 0xff)
        FIELD(&g_PlayerState, 0x190, int) = 0xff;
    if (obj == g_PlayerState.player)
        HudHitMark(obj, pos, 0xff);
    else
        HudHitMark(obj, pos, 0);
    e = (char *)GRMINST::all + (FIELD(g_PlayerState.player, 0x15c, unsigned short) & 0x7fff) * 100;
    FIELD(e, 0x2c, int) = 6;
    FIELD(e, 0x30, int) = 10;
}

// 0x489940: obj throws its weapon (the next one of the player, if he
// changes) one unit in front of it; a weapon with the flag 0x40 cannot be
// thrown. The player leaves the vehicle that he controls.
// near: retail loads the item id of def after the stack fix of the call
// of WeaponDefIndex (scheduling).
int DropWeapon(OBJECT *obj)
{
    WEAPON *w;
    WEAPONDEF *def;
    int x;
    int y;
    int z;
    int f;
    int c;
    int s;

    w = CURWEAPON(obj);
    def = w ? w->def : 0;
    if (!def)
        return 0;
    if (g_PlayerState.player->attached && g_PlayerState.player->attached->unknown134 == (int)g_PlayerState.player)
        SendControl(g_PlayerState.player, g_PlayerState.player->attached, 2);
    if (g_PlayerState.next)
        w = g_PlayerState.next;
    def = w->def;
    if (def->flags & 0x40)
        return 0;
    SinCos2(obj->yaw, &s, &c);
    x = obj->pos.x + FixedMul22(0x10000, c);
    y = obj->pos.y + FixedMul22(0x10000, s);
    z = obj->pos.z;
    f = ((unsigned int)obj->flags & 0x10 | 0x20) >> 4;
    SendShot(obj, def->itemid, WeaponDefIndex(def), 0, 0, 0, 0, 0, 0, x, y, z,
             obj->yaw, obj->pitch, f);
    return 1;
}

// 0x489a30
int PlayerUse(OBJECT *obj, int arg)
{
    if (!obj)
        return 0;
    if (!ClientIdle())
        return 0;
    return UseObject(obj, arg);
}

// 0x489a60: the player picks up the weapon item: the server is told.
int PickupWeapon(OBJECT *obj, OBJECT *item)
{
    WEAPON *w;

    if (obj == g_PlayerState.player && obj && item && !(obj->flags & 4) && !FIELD(item, 0x125, char)) {
        w = GiveWeapon(g_PlayerState.weapons, g_PlayerState.player, (char *)item);
        if (w) {
            g_Msg.len = BuildInt2((int *)g_Msg.data, sizeof(g_Msg.data), (unsigned int)((char *)item - (char *)g_Objects) / sizeof(OBJECT), -1);
            NetSend(0x19, 1, -1, g_Msg.data, g_Msg.len);
            SelectWeapon(w);
            return 1;
        }
    }
    return 0;
}

// A key command of the table of pilot.cpp (100 bytes).
struct KEYCMDDEF {
    char unknown00[0x16];
    short key;                                  // +0x16
    short joy;                                  // +0x18, the bits of the buttons
    char unknown1a[0x64 - 0x1a];
};

extern int g_ShowMap;                                        // 0x9f36bc
// pilot.h has the C linkage and the type KEYCMD; this file uses only the
// fields above.
extern "C" KEYCMDDEF g_KeyCmdDefs[768];                      // 0x627bf0 (pilot.cpp)
extern int g_NumActiveCmds;                                  // 0x879bb8 (pilot.cpp)
extern int g_ActiveCmds[];                                   // 0x878c14 (overlay.cpp)
// The state of the keys: a field of g_Keys (keyboard.c, nlib.h).
struct KEYSTATE;
extern "C" KEYSTATE g_Keys;                                  // 0xf64ec0
#define g_KeyDown ((char *)&g_Keys + 0x0c)                   // 0xf64ecc
extern "C" struct MOUSESTATE g_Mouse;                        // 0xf655e0 (nlib.h)
#define g_JoyButtons (*(unsigned int *)((char *)&g_Mouse + 8)) // 0xf655e8, g_Mouse.buttons
extern int g_Frame;                                          // 0x9f374c
int g_FireReadyFrame;                                        // 0x96c764
int g_96c76c;                                                // 0x96c76c (clientmsg.cpp)
// 60 weapon slots (WPNSLOT, 0x28 bytes; dcb.cpp): to 0x96d0d4.
char g_96c774[0x960];                                        // 0x96c774
OBJECT *g_LastCamera;                                        // 0x96d0d8 (waypoint.cpp)

// 0x489b00: an event of the input: the command map takes the mouse; the
// event 8 notes the frame when the weapon in the hands (of the mode 3) is
// ready; then the commands whose key or button is down (or that have none)
// get the event, until one takes it.
void PlayerKeyEvent(int event, int arg)
{
    int i;
    int cmd;
    KEYCMDDEF *k;

    if (g_ShowMap) {
        switch (event) {
        case 1:
        case 2:
            MenuMouse(event, arg);
            return;
        case 8:
        case 32:
            return;
        }
    }
    if (menus_Loaded())
        return;
    if (event == 8) {
        if (!g_PlayerState.unknown220) {
            WEAPON *w = FIELD(g_PlayerState.player, 0xdc, WEAPON *);

            if (w && w->def) {
                if (FIELD(w->def, 0x288, int) == 3 && IsReady(w)
                    && HasRounds(FIELD(g_PlayerState.player, 0xdc, WEAPON *), g_PlayerState.player))
                    g_FireReadyFrame = g_Frame;
                else
                    g_FireReadyFrame = 0;
            }
        }
    } else if (event == 1)
        return;
    for (i = 0; i < g_NumActiveCmds; i++) {
        cmd = g_ActiveCmds[i];
        k = &g_KeyCmdDefs[cmd];
        if (k->key && g_KeyDown[k->key] && CommandEvent(event, cmd, 0, 0, 0, 0, 0))
            return;
        if (k->joy && (g_JoyButtons & k->joy) && CommandEvent(event, cmd, 0, 0, 0, 0, 0))
            return;
        if (!g_KeyCmdDefs[cmd].key && !g_KeyCmdDefs[cmd].joy && CommandEvent(event, cmd, 0, 0, 0, 0, 0))
            return;
    }
}

// 0x48b000: a copy of the weapons of the player and his weapon.
void CopyPlayerWeapons(void)
{
    if (g_PlayerState.weapons != g_SavedWeapons) {
        memcpy(g_SavedWeapons, g_PlayerState.weapons, sizeof(g_SavedWeapons));
        g_SavedWeapon = CURWEAPON(g_PlayerState.player);
    }
}

// 0x48b030: the shown level goes to the level in steps of 10.
void StepLevel(void)
{
    if (g_Level != g_ShownLevel) {
        if (g_Level >= g_ShownLevel + 10)
            g_ShownLevel += 10;
        if (g_Level <= g_ShownLevel - 10)
            g_ShownLevel -= 10;
    }
}

// 0x48b060: the overlay menu (dfvovrly.mnu) on or off.
void ToggleOverlayMenu(void)
{
    if (g_PlayerState.player) {
        if (menus_Loaded()) {
            menus_FreeMenu();
            return;
        }
        menus_LoadMenu("dfvovrly.mnu", InitOverlayMenu);
    }
}

// 0x48b090: the weapon of the player down (raise 0) or up again.
// Retail bug: without a weapon it reads WEAPON+0x38 of a null pointer.
void LowerWeapon(int raise)
{
    WEAPON *w;
    PLACE low;

    low.pos.x = -100;
    low.pos.y = -20;
    low.pos.z = -300;
    g_View2.weapon = CURWEAPON(g_PlayerState.player);
    g_View2.start = raise == 0;
    if (raise) {
        w = CURWEAPON(g_PlayerState.player);
        if (!w || !w->def || !(w->def->flags & 0x80))
            g_View2.Move(0x1f, &low.pos, (PLACE *)((char *)w->def + 0x7c));
        else
            g_View2.Move(1, &low.pos, (PLACE *)((char *)w->def + 0x7c));
    } else
        g_View2.Move(0x1f, (VECTOR *)((char *)CURWEAPON(g_PlayerState.player)->def + 100), &low);
}

// 0x48b140: one step of the move of the view; the place of the view of
// the weapon (0x96c4a4).
void VIEWSTATE::Step(void)
{
    float c;

    if (!weapon) {
        moving = 0;
        return;
    }
    if (!weapon->def) {
        moving = 0;
        return;
    }
    if (step.x == 0.0f && step.y == 0.0f && step.z == 0.0f) {
        moving = 0;
        return;
    }
    target.x -= step.x;
    c = (float)cur.pos.x;
    if (fabs(target.x - c) < fabs(step.x)) {
        step.x = 0.0f;
        target.x = c;
    }
    target.y -= step.y;
    c = (float)cur.pos.y;
    if (fabs(target.y - c) < fabs(step.y)) {
        step.y = 0.0f;
        target.y = c;
    }
    target.z -= step.z;
    c = (float)cur.pos.z;
    if (fabs(target.z - c) < fabs(step.z)) {
        step.z = 0.0f;
        target.z = c;
    }
    g_PlayerState.weaponview.x = (int)((target.x - FIELD(weapon->def, 0x7c, int)) * 256.0f);
    g_PlayerState.weaponview.y = (int)((target.y - FIELD(weapon->def, 0x80, int)) * 256.0f);
    g_PlayerState.weaponview.z = (int)((target.z - FIELD(weapon->def, 0x84, int)) * 256.0f);
}

// 0x48b280: the move of the view from the place from to the position to
// in frames steps.
// near: retail has a frame of 0x20 bytes (one more aggregate of 12 bytes)
// and stores moving within the store of target.z.
void VIEWSTATE::Move(unsigned int frames, VECTOR *to, PLACE *from)
{
    float n;
    float d[3];

    if ((from->pos.x || from->pos.y || from->pos.z) && (to->x || to->y || to->z)) {
        cur = *from;
        d[0] = (float)to->x - from->pos.x;
        d[1] = (float)to->y - from->pos.y;
        d[2] = (float)to->z - from->pos.z;
        n = (float)frames;
        step.x = d[0] / n;
        step.y = d[1] / n;
        step.z = d[2] / n;
        target.x = (float)to->x;
        target.y = (float)to->y;
        moving = 1;
        target.z = (float)to->z;
    }
}
