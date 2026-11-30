// player.cpp -- the player: his weapons and their modes, the target that
// he looks at, the sway of his aim, the overlay menu.
// Reconstructed for dfsrc from dfbhd.exe (0x4884f0..0x48b350). The name of
// the file is ours.

#include <string.h>
#include <string>
#include "action.h"
#include "world.h"

extern "C" {
void SetZoomFactor(float f);                                 // 0x488a10
int RandomB(void);                                           // 0x55e780
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
int ClientIdle(void);                                        // 0x4265a0
int menus_Loaded(void);                                      // 0x4dc2b0
void menus_FreeMenu(void);                                   // 0x4dc280
void menus_LoadMenu(char *file, void (*init)(void));         // 0x4dc1f0
void InitOverlayMenu(void);                                  // 0x4e9990

int AmmoCount(int cls, OBJECT *obj);                         // 0x4cd480

int PlayerCanFire(OBJECT *obj);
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
extern int g_7f2dd0;                                         // 0x7f2dd0

// The player and his weapons (P1 and P7 declare the fields as globals of
// their own: g_Player, g_Ammo, g_SlotAmmo...).
PLAYERSTATE g_PlayerState;                                   // 0x96c290

WEAPON *g_SavedWeapon;                                       // 0x96b674
WEAPON g_SavedWeapons[250];                                  // 0x965858
int g_Level;                                                 // 0x96c6dc
int g_ShownLevel;                                            // 0x96c6e0

// The weapon in the hands of an object.
#define CURWEAPON(obj) FIELD(obj, 0xdc, WEAPON *)

// 0x488920: can obj fire its weapon? (the player: a weapon with a
// first-person model and its ammunition, not in a vehicle that the flag
// 0x7f2dd0 blocks; another object: not in a vehicle)
// near: retail jumps from the test of the vehicle of another object to
// the last return 0 (a merged tail).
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
                return 0;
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
            if (obj->attached && (obj->attached->def->flags & 0x20) && g_7f2dd0)
                return 0;
        }
    }
    return 1;
}

// 0x4889f0: the zoom of the player back to 1.
void ResetZoom(void)
{
    if (!(g_PlayerState.player->flags & 4) && !g_9f72e0)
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

// 0x489a30
int PlayerUse(OBJECT *obj, int arg)
{
    if (!obj)
        return 0;
    if (!ClientIdle())
        return 0;
    return UseObject(obj, arg);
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
