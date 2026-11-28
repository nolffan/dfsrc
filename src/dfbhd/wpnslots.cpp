// wpnslots.cpp -- the weapons that the objects carry: ten slots of 25
// weapons (WEAPON, weapon.h), the start of a weapon, the actions that it
// runs (fire, reload, change), the save of the weapons.
// Reconstructed for dfsrc from dfbhd.exe (0x4c8b70..0x4ca7c0). The name
// of the file is ours ("wpnslots_loadall:"). Todo: SetWeapon 0x4c8b80,
// UpdateWeapon 0x4c8ca0 and the functions from 0x4c90e0.

#include "object.h"
#include "action.h"
#include "game.h"

extern "C" {
void SetWeapon(WEAPON *w, WEAPONDEF *def, OBJECT *owner);    // 0x4c8b80
void UpdateWeapon(WEAPON *w);                                // 0x4c8ca0
void UpdateWeapons(void);
int Fire(WEAPON *w);
int FireAt(WEAPON *w, int what, int arg);
int IsReady(WEAPON *w);
void Reload(WEAPON *w);
int Holster(WEAPON *w);
void Unholster(WEAPON *w);
WEAPON *AddWeapon(WEAPON *slots, WEAPONDEF *def, OBJECT *owner);
void ClearWeapons(WEAPON *slots, OBJECT *owner);
void LoadWeapons(WEAPON *slots, WEAPONSAVE *save);
void SaveWeapons(WEAPON *slots, WEAPONSAVE *save);
void Unknown45f9c0(int what, int time, int arg, int a, int b);  // 0x45f9c0
}

extern int g_NumObjects;                                     // 0x683f10
extern OBJECT *g_Objects;                                    // 0x715900
extern int g_Time;                                           // 0x9f374c

// The first item id of the powerups of the weapons (weapon.cpp).
int g_NextItemId = 9900;                                     // 0x642558

// The initialiser of the global 0x4c8b70 is empty.
struct WPNSTATE {
    WPNSTATE() {}
};

WPNSTATE g_WpnState;

// 0x4c8df0: runs the weapons of the objects.
void UpdateWeapons(void)
{
    OBJECT *obj;
    int i;

    obj = g_Objects;
    for (i = 0; i < g_NumObjects; i++, obj++)
        if (OBJFIELD(obj, 0xdc) && obj->used)
            UpdateWeapon((WEAPON *)OBJFIELD(obj, 0xdc));
}

// 0x4c8e30
int Fire(WEAPON *w)
{
    return FireAt(w, 0x95, 0);
}

// 0x4c8e50: starts the fire action of w.
int FireAt(WEAPON *w, int what, int arg)
{
    if (w) {
        w->unknown5b = (char)arg;
        if (w->def) {
            if (w->def->flags & 0x100) {
                switch (w->mode) {
                case 0:
                case 3:
                    w->next = 2;
                    return 1;
                case 2:
                    Unknown45f9c0(what, g_Time, arg, 0, 0);
                    return 1;
                case 1:
                    w->next = 5;
                    break;
                }
            } else if (w->mode == 0) {
                w->next = 2;
                return 1;
            } else if (w->mode == 1) {
                w->next = 5;
                return 1;
            }
        }
    }
    return 0;
}

// 0x4c8ee0: can w start an action?
int IsReady(WEAPON *w)
{
    if (!w)
        return 0;
    if (w->def->flags & 0x100) {
        if (w->mode == 0 || (w->mode > 1 && w->mode <= 3))
            return 1;
        return 0;
    }
    return w->mode == 0;
}

// 0x4c8f30: starts the reload action of w.
void Reload(WEAPON *w)
{
    if (w && !(w->unknown59 & 0x80) && (w->next == 0 || w->next == 1))
        w->next = 4;
}

// 0x4c8f60: puts w away (the action 7).
int Holster(WEAPON *w)
{
    if (!w || w->mode == 7)
        return 0;
    if (w->unknown59 == 4 || w->unknown59 == 0x40 || w->unknown59 == 0) {
        w->delay = 0;
        w->unknown04 = 0;
        w->unknown14 = 0;
        w->next = 7;
        w->last = 0;
        w->mode = 0;
        return 1;
    }
    w->next = 0;
    return 1;
}

// 0x4c8fb0: takes w out (the action 8).
void Unholster(WEAPON *w)
{
    if (w && w->mode != 8) {
        if (w->unknown59 != 4 && w->unknown59 != 0x40 && w->unknown59 != 0) {
            w->next = 0;
            return;
        }
        w->delay = 0;
        w->next = 8;
    }
}

// near: retail adds def->index from memory after the push of esi.
// 0x4c8ff0: the weapon of def in slots (0 when it is there already).
WEAPON *AddWeapon(WEAPON *slots, WEAPONDEF *def, OBJECT *owner)
{
    slots += def->slot * 25 + def->index;
    if (!slots->def) {
        SetWeapon(slots, def, owner);
        return slots;
    }
    return 0;
}

// 0x4c9030: clears the 250 weapons of slots.
void ClearWeapons(WEAPON *slots, OBJECT *owner)
{
    int i;

    for (i = 0; i < 250; i++)
        SetWeapon(&slots[i], 0, owner);
}

// 0x4c9060: the saved state of the 250 weapons.
void LoadWeapons(WEAPON *slots, WEAPONSAVE *save)
{
    int i;

    for (i = 0; i < 250; i++) {
        slots[i].unknown10 = save[i].unknown10;
        slots[i].clips = save[i].clips;
        slots[i].unknown08 = save[i].unknown08;
    }
}

// 0x4c90a0: saves the state of the 250 weapons.
void SaveWeapons(WEAPON *slots, WEAPONSAVE *save)
{
    int i;

    for (i = 0; i < 250; i++) {
        save[i].unknown10 = slots[i].unknown10;
        save[i].clips = slots[i].clips;
        save[i].unknown08 = slots[i].unknown08;
    }
}
