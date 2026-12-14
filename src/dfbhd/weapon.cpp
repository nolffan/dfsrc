// weapon.cpp -- the weapons: the weapons that the objects carry (ten slots
// of 25 weapons, WEAPON in weapon.h), their actions (fire, reload, change)
// and their save; the weapon definitions (weapon.def, "weapon2:"; 60
// definitions of 0x338 bytes, g_WeaponDefs 0xa05360), their parser, the
// anim objects, the powerups, the ammunition by class and by slot, the aim
// angles.
// Reconstructed for dfsrc from dfbhd.exe (0x4c8b70..0x4cd9a0). The name
// of the file is ours. One object: the XCU entry 0x4c8b70 opens it; its
// functions inline each other across the old boundary 0x4ca7c0
// (SetWeapon 0x4c8b80 inlines DropAngle 0x4cd8f0, 0x4c90e0 inlines
// WeaponDef 0x4cab90), and its .data 0x642558 is used by both halves.

#include "dfint.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "object.h"
#include "action.h"
#include "game.h"
#include "ammodef.h"
#include "objtype.h"
#include "player.h"

// The function that a particle of a weapon calls at its end.
typedef void (*PARTICLEDONE)(int particle, WEAPON *w);

// StartFade (action.cpp) as the weapons call it (three arguments).
typedef int (*FADEFN)(ACTION *action, WEAPON *w, OBJECT *owner);

extern "C" {
void Error(char *message);                                   // 0x4c5ee0
unsigned int Crc32(char *p, int n);                          // 0x4c6010
int FindObjDef(int id);                                      // 0x466cc0
OBJDEF *NewObjDef(void);                                     // 0x466e10
void SetPowerupDef(OBJDEF *def);                             // 0x48b3d0
void SetAnim(ANIMOBJ *obj, int anim);                        // 0x414b80 (animmap.c)
void StepAnim(ANIMOBJ *obj);                                 // 0x414640 (animmap.c)
int LoadAnimMap(char *name, int magic, ANIMOBJ **obj);       // 0x413260
int AnimId(char *name);                                      // 0x4114f0
int ActionCheck(ACTION *action);                             // 0x44dbe0 (return 0)
class GTexture;
extern "C++" GTexture *LoadTexture(char *name, int a, unsigned flags);                 // 0x4f9f30
PLAYERAMMO *FindPlayer(OBJECT *obj);                         // 0x4b1650
int VehicleAmmo(OBJECT *obj, int cls);                       // 0x4d47d0
int VehicleUseAmmo(int n, OBJECT *obj, int cls);             // 0x4d47e0
int VehicleAddAmmo(OBJECT *obj, int n, int cls);             // 0x4d4810
int VehicleSetAmmo(OBJECT *obj, int n, int cls);             // 0x4d4850
USERPOINT *FindUserPoint(MODEL *model, char *name);          // 0x518ab0
DFINT FindSoundSet(char *name, void *sets);                    // 0x562a40
class GMaterial; class GTexture;
#ifdef DFSRC_LINUX   /* (its DWORD: unsigned long on Windows, 32 bits on Linux) */
extern "C++" GMaterial *Ghw_CreateMaterial(GTexture *texture, unsigned int mode);
#else
extern "C++" GMaterial *Ghw_CreateMaterial(GTexture *texture, unsigned long mode);
#endif                   // 0x5a9ad0
void PrecacheSoundSet(int soundset, void *bank);             // 0x563140
void PrecacheModel(MODEL *model, int all);                   // 0x5382e0 (empty)
void ParseFile(char *file, PARSEFN fn, int magic);           // 0x4c6230
int ParseWeapon(TOKENS *tokens, int line);                         // 0x4cb040

void MakeWeaponPowerup(WEAPONDEF *def);
int WeaponCount(void);
unsigned int WeaponDefCrc(int i);
void InitWeaponDefs(void);
void ResetWeaponAnims(void);
WEAPONDEF *WeaponDef(int i);
WEAPONDEF *FindWeaponDef(DFINT id);
WEAPON *FindWeapon(WEAPONDEF *def, WEAPON *slots);
void PrecacheWeaponSounds(void);
int FindWeaponIndex(char *name);
WEAPONDEF *FindWeaponByName(char *name);
int WeaponItem(int i);
int WeaponDefIndex(WEAPONDEF *def);
void PrecacheWeapons(void);
void LoadWeaponDefs(char *name);
void WeaponError(char *name, char *item, char *param, char *text);
void FinishWeaponDef(WEAPONDEF *def);
void LoadWeaponTexture(char *name, WPNTEXTURE *tex, char *blend);
void SetupWeaponDefs(void);
void MakeDropTables(void);
int AmmoClass(char *name);
int GetAmmo(int cls, OBJECT *obj);
int UseAmmo(int n, int cls, OBJECT *obj);
void ReloadWeapons(DFINT unused, WEAPON *slots, OBJECT *obj);
void EmptyWeapons(DFINT unused, WEAPON *slots, OBJECT *obj);
int SetWeaponAmmo(WEAPON *w, OBJECT *obj, int n);
int GetSlotAmmo(int slot, OBJECT *obj);
void SetSlotAmmo(int slot, OBJECT *obj, int n);
int AmmoCount(int cls, OBJECT *obj);
int WeaponAmmo(WEAPON *w, OBJECT *obj, int *ammo, int *clip);
void UseRound(WEAPON *w, OBJECT *obj);
int TakeAmmo(int n, int cls, OBJECT *obj);
int AddAmmo(int n, int cls, OBJECT *obj);
int SetAmmo(int n, int cls, OBJECT *obj);
int ClampInt(int *v, int max, int min);
int DropAngle(WEAPONDEF *def, int range, int *drop);
}

extern int g_DebugFlags;                                     // 0x9f3718 (0x100: the rounds do not run out)
int g_MaxAmmo[30];                                           // 0xa11494, by class

extern int g_IsHost;                                         // 0x9f2190
extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8



// The ammunition of the satchels, the claymores and their kill zones.
AMMODEF *g_SatchelBoom;                                      // 0xa05348
AMMODEF *g_KzOrganicBlast;                                   // 0xa0534c
AMMODEF *g_Claymore;                                         // 0xa05350
AMMODEF *g_ClaymoreShrapnel;                                 // 0xa05354
AMMODEF *g_ClaymoreKillZone;                                 // 0xa05358
AMMODEF *g_KzDebrisBlast;                                    // 0xa11480
AMMODEF *g_KzM406HE;                                         // 0xa11484
AMMODEF *g_KzBite;                                           // 0xa11488
AMMODEF *g_KzMItemBlast;                                     // 0xa11490
AMMODEF *g_Satchel;                                          // 0xa1150c


extern char g_SoundBank[];                                   // 0x9fb900

extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8

WEAPONDEF g_WeaponDefs[NUMWEAPONDEFS];                       // 0xa05360
int g_WeaponsLoaded;                                         // 0xa11510
// The state of the parser of weapon.def.
struct WEAPONPARSE {
    int unknown00;                              // 0xa11518
    DFINT unknown04;                              // 0xa1151c
    DFINT unknown08;                              // 0xa11520
    int report;                                 // 0xa11524, the errors are written
    char text[255];                             // 0xa11528
};

WEAPONPARSE g_WeaponParse;                                   // 0xa11518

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
WEAPON *GiveWeapon(WEAPON *slots, OBJECT *owner, char *from);
void LoadWeaponSlots(WEAPON *slots, OBJECT *owner, WPNSLOT *list);
void SlotsAmmo(WEAPON *slots, int *ammo, int mode);
int WeaponRounds(WEAPONDEF *def, int mode);
void ShotEffects(PLACE *pl, OBJECT *obj, int ammo);
void WeaponParticleEnd(int particle, WEAPON *w);
int WeaponActionStep(ACTION *action, WEAPON *w, OBJECT *target, PARTICLEDONE done);
int WeaponActionStep2(ACTION *action, WEAPON *w, OBJECT *target, PARTICLEDONE done);
int WeaponActionEnd(ACTION *action, WEAPON *w, OBJECT *owner, PARTICLEDONE done);
int WeaponActionEnd2(ACTION *action, WEAPON *w, OBJECT *owner, PARTICLEDONE done);
int HasRounds(WEAPON *w, OBJECT *obj);
void ReloadWeapon(OBJECT *obj, int n);
int CmdActive(int what);                                 // 0x462830
void EyePlace(PLACE *pl, OBJECT *obj, WEAPON *w);     // 0x488450
int SoundLength(int sound);                                  // 0x4be1d0
void AddTimedMark(VECTOR *pos, int kind, int a, int flags, int b, DFINT c, int d); // 0x43d290
int PlaySound3(DFINT soundset, VECTOR *pos, OBJECT *obj);      // 0x4be5d0 (dbf.cpp)
void LowerWeapon(int raise);                                 // 0x48b090 (player.cpp)
int SendObjFlag(OBJECT *obj, int v);                         // 0x423e40 (clientmsg.cpp: a char)
WEAPON *VehicleWeapon(OBJECT *obj);                          // 0x4d47b0
int CanFire(WEAPON *w, OBJECT *obj);
int BelowWater(int z);                                       // 0x43c020
int ClientShot(PLACE *pl, OBJECT *obj, OBJECT *target, int flags, int weapon, char c, int d);  // 0x423bf0
void PlaySoundDelayed(DFINT sound, VECTOR *pos, OBJECT *src);  // 0x4be660
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
void SpawnEffect(OBJECT *owner, EFFECTPARAMS *params, VECTOR *pos, int effect); // 0x55c0e0
void MuzzleLight(OBJECT *target, VECTOR *pos, int amount);   // 0x4ec330
void QueueCommand2(int what, int time, int arg, int a, int b);  // 0x45f9c0
void MoveParticle(int particle, VECTOR *pos, USERPOINT *point);  // 0x55ce20
int IdleAction(ACTION *action, WEAPON *w, OBJECT *target, VECTOR *pos);            // 0x4c96e0
int EmptyIdleAction(ACTION *action, WEAPON *w, OBJECT *target, VECTOR *pos);       // 0x4c97e0
int FireAction(ACTION *action, WEAPON *w, OBJECT *target, VECTOR *pos);            // 0x4c98f0
int RecoilAction(ACTION *action, WEAPON *w, OBJECT *target, VECTOR *pos);          // 0x4c9b20
int ReloadAction(ACTION *action, WEAPON *w, OBJECT *target, VECTOR *pos);          // 0x4c9d70
int EmptyAction(ACTION *action, WEAPON *w, OBJECT *target, VECTOR *pos);           // 0x4c9f90
int SwitchToAction(ACTION *action, WEAPON *w, OBJECT *target, VECTOR *pos);        // 0x4c9fe0
int SwitchFromAction(ACTION *action, WEAPON *w, OBJECT *target, VECTOR *pos);      // 0x4ca0c0
int SwitchRankAction(ACTION *action, WEAPON *w, OBJECT *target, VECTOR *pos);      // 0x4ca230
}

extern unsigned short g_RoundId;                             // 0x9d7a7c (glass.cpp)
extern int g_9f212c;                                         // 0x9f212c
#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_AutoReload;                                     // 0x9f2184

// The handler of an action as UpdateWeapon calls it (three arguments).
typedef int (*WPNHANDLER)(ACTION *action, WEAPON *w, OBJECT *owner);

extern int g_NumObjects;                                     // 0x683f10
extern OBJECT *g_Objects;                                    // 0x715900
extern int g_Frame;                                          // 0x9f374c

// The .data of the object (0x642558): the first item id of the powerups
// of the weapons, the modes and their default handlers, the names of the
// flags of weapon.def, the classes of the soldiers (as masks and as
// indexes), the classes of ammunition.
int g_NextItemId = 9900;                                     // 0x642558

WPNMODE g_WeaponModes[9] = {                                 // 0x64255c
    { "idle", IdleAction },
    { "emptyidle", EmptyIdleAction },
    { "fire", FireAction },
    { "recoil", RecoilAction },
    { "reload", ReloadAction },
    { "empty", EmptyAction },
    { "switchto", SwitchToAction },
    { "switchfrom", SwitchFromAction },
    { "switchrank", SwitchRankAction },
};

extern "C" WPNNAME g_WeaponFlags[15] = {     // 0x6425a8
    { "Scoped", 0x1 },
    { "Sighted", 0x2 },
    { "Underwater", 0x4 },
    { "AutoLob", 0x8 },
    { "NoClipsNoDraw", 0x10 },
    { "Burst", 0x20 },
    { "NotDropable", 0x40 },
    { "Emplaced", 0x80 },
    { "Auto", 0x100 },
    { "norangecheck", 0x200 },
    { "Primary", 0x400 },
    { "Secondary", 0x800 },
    { "Sniper", 0x1000 },
    { "OkWhileJumping", 0x2000 },
    { "teamsabre", 0x4000 },
};

WPNNAME g_ClassMasks[4] = {                  // 0x642620
    { "cqb", 1 },
    { "medic", 2 },
    { "sniper", 4 },
    { "gunner", 8 },
};

WPNNAME g_ClassIndexes[4] = {                // 0x642640
    { "cqb", 0 },
    { "medic", 1 },
    { "sniper", 2 },
    { "gunner", 3 },
};

WPNNAME g_AmmoClasses[30] = {                // 0x642660
    { "CLASS_MANA", 1 },
    { "CLASS_HP", 2 },
    { "CLASS_45cal", 3 },
    { "CLASS_RGRENADE", 4 },
    { "CLASS_SGSHELL", 5 },
    { "CLASS_556MM", 6 },
    { "CLASS_556MMSAW", 7 },
    { "CLASS_762HPBT", 8 },
    { "CLASS_9mm", 9 },
    { "CLASS_GRENADEHE", 10 },
    { "CLASS_GRENADEFB", 11 },
    { "CLASS_GRENADESM", 12 },
    { "CLASS_GRENADECS", 13 },
    { "CLASS_9MMSMG", 14 },
    { "CLASS_762MMAUTO", 15 },
    { "CLASS_50CAL", 16 },
    { "CLASS_300MAG", 17 },
    { "CLASS_40MMNADE", 18 },
    { "CLASS_SATCHEL", 19 },
    { "CLASS_CLAYMORE", 20 },
    { "CLASS_AT4", 21 },
    { "CLASS_POWER1", 22 },
    { "CLASS_POWER2", 23 },
    { "CLASS_POWER3", 24 },
    { "CLASS_POWER4", 25 },
    { "CLASS_POWER5", 26 },
    { "CLASS_POWER6", 27 },
    { "CLASS_POWER7", 28 },
    { "CLASS_POWER8", 29 },
    { 0, 0 },
};

// The initialiser of the global 0x4c8b70 is empty.
struct WPNSTATE {
    WPNSTATE() {}
};

WPNSTATE g_WpnState;

// 0x4c8b80: sets w to a new weapon of def that owner carries.
void SetWeapon(WEAPON *w, WEAPONDEF *def, OBJECT *owner)
{
    if (!w)
        return;
    memset(w, 0, sizeof(WEAPON));
    w->mode = 0;
    w->next = 0;
    w->last = 0;
    w->def = def;
    w->owner = owner;
    w->clips = 0;
    if (!def)
        return;
    if (def->clipsize)
        w->clips = def->rounds / def->clipsize;
    if (def->flags & 3)
        w->unknown08 = DropAngle(def, (w->clips * def->clipsize) << 16, 0);
    else
        w->unknown08 = 0;
    w->unknown10 = def->unknown34;
}

// 0x4c8ca0: runs the action of w; changes to the next action when the
// action allows it.
void UpdateWeapon(WEAPON *w)
{
    ACTION *action;
    PARTICLE particle;
    USERPOINT *point;

    if (!w || !w->def)
        return;
    if (w->particle) {
        action = w->def->actions[w->particlemode];
        memset(&particle, 0, sizeof(particle));
        point = ParticlePosition(&particle, w->owner, action, w->def);
        if (point)
            particle.type = 2;
        MoveParticle(w->particle, &particle.pos, point);
        GetAmmoDef(w->def->item);
    }
    action = w->def->actions[w->mode];
    if (w->delay > 0)
        w->delay--;
    else if (w->mode != w->next && (w->unknown59 == 4 || w->unknown59 == 0)) {
        action = w->def->actions[w->next];
        if (w->mode != 6 && w->mode != 7)
            w->last = w->mode;
        w->mode = w->next;
        w->next = 0;
        w->delay = action->delaystart;
        w->unknown59 = 1;
        g_RoundId = 0xffff;
        ((WPNHANDLER)action->handler)(action, w, w->owner);
        return;
    } else if (w->mode != w->next && (w->unknown59 == 0x40 || w->unknown59 == 0)) {
        action = w->def->actions[w->next];
        if (w->mode != 6 && w->mode != 7)
            w->last = w->mode;
        w->mode = w->next;
        w->next = 0;
        w->delay = action->delaystart;
        w->unknown59 = 1;
        g_RoundId = 0xffff;
        ((WPNHANDLER)action->handler)(action, w, w->owner);
        w->unknown59 = 0x40;
        return;
    }
    ((WPNHANDLER)action->handler)(action, w, w->owner);
}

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
                    QueueCommand2(what, g_Frame, arg, 0, 0);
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

// 0x4c8ff0: the weapon of def in slots (0 when it is there already).
WEAPON *AddWeapon(WEAPON *slots, WEAPONDEF *def, OBJECT *owner)
{
    WEAPON *w;

    if (slots[def->slot * 25 + def->index].def)
        return 0;
    w = &slots[def->slot * 25 + def->index];
    SetWeapon(w, def, owner);
    return w;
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

// 0x4c90e0: the weapon of the definition that from names (its int at
// +0x178) in slots, started for owner if it is new. The place 0 of the
// slots gives from itself.
WEAPON *GiveWeapon(WEAPON *slots, OBJECT *owner, char *from)
{
    WEAPONDEF *def;
    WEAPON *w;
    int n;

    def = WeaponDef(*(int *)(from + 0x178));
    if (!def)
        return 0;
    n = def->slot * 25 + def->index;
    // The volatile read: retail loads from again from its stack slot.
    w = n ? &slots[n] : *(WEAPON *volatile *)&from;
    if (!w->def)
        SetWeapon(w, def, owner);
    return w;
}

// The weapon of slots of the definition i, if the object has it.
static WEAPON *SlotWeapon(WEAPON *slots, int i)
{
    WEAPONDEF *def;
    WEAPON *w;

    w = 0;
    if (i) {
        def = WeaponDef(i);
        if (def) {
            w = &slots[def->slot * 25 + def->index];
            if (!w->def)
                w = 0;
        }
    }
    return w;
}

// 0x4c9160: gives owner the weapons of the list list (60 entries) in
// slots. For the player, it also finds the weapon of the grenades
// (g_PlayerState.grenades): the M203 of the CAR-15 or of the M16, else the
// medical pack.
// near: the inlined AddWeapon (as AddWeapon) and the tail of the search
// for the medical pack (retail returns from its loop).
void LoadWeaponSlots(WEAPON *slots, OBJECT *owner, WPNSLOT *list)
{
    char text2[128];
    char text1[128];
    char text[128];
    WEAPONDEF *def;
    WEAPON *w;
    int n;
    int i;

    for (n = 0; n < 60; n++) {
        if (!list[n].used)
            continue;
        list[n].def = 0;
        i = FindWeaponIndex(list[n].name);
        if (i < 0) {
            sprintf(text1, "wpnslots_loadall: couldn't find wpn index %s", list[n].name);
            Error(text1);
            continue;
        }
        def = WeaponDef(i);
        if (!def) {
            sprintf(text, "wpnslots_loadall: couldn't find wpn %s", list[n].name);
            Error(text);
            continue;
        }
        list[n].def = def;
        if (!AddWeapon(slots, def, owner)) {
            sprintf(text2, "wpnslots_loadall: overloading wpn %s in category %i rank %i, with wpn %s",
                def->name, def->slot, def->index, list[n].name);
            Error(text2);
        }
    }
    if (owner != g_PlayerState.player)
        return;
    g_PlayerState.grenades = 0;
    g_PlayerState.grenades2 = 0;
    w = SlotWeapon(slots, FindWeaponIndex("WPN_CAR15M203HE"));
    if (!w) {
        w = SlotWeapon(slots, FindWeaponIndex("WPN_M16M203HE"));
        FindWeaponIndex("WPN_MEDPACK");
        if (!w)
            w = SlotWeapon(slots, FindWeaponIndex("WPN_MEDPACK"));
    }
    g_PlayerState.grenades = w;
}

// 0x4c94b0: the rounds of each class of ammunition (30 classes) that the
// weapons of slots give for the mode mode.
void SlotsAmmo(WEAPON *slots, int *ammo, int mode)
{
    WEAPONDEF *def;
    int n;
    int i;

    memset(ammo, 0, 30 * sizeof(int));
    for (i = 0; i < 250; i++) {
        def = slots[i].def;
        if (!def)
            continue;
        n = def->unknown10;
        switch (mode) {
        case 5:
        case 9:
            if (def->classrounds[0])
                n = def->classrounds[0];
            break;
        case 6:
        case 10:
            if (def->classrounds[1])
                n = def->classrounds[1];
            break;
        case 7:
        case 11:
            if (def->classrounds[2])
                n = def->classrounds[2];
            break;
        case 8:
        case 12:
            if (def->classrounds[3])
                n = def->classrounds[3];
            break;
        }
        ammo[def->ammoclass] += n;
    }
}

// 0x4c9550: the rounds of def for the mode mode: the modes 5..8 and 9..12
// are the soldier classes cqb, medic, sniper and gunner ("classrounds"
// of weapon.def), if their counts are set.
int WeaponRounds(WEAPONDEF *def, int mode)
{
    int n;

    n = 0;
    if (def) {
        n = def->unknown10;
        switch (mode) {
        case 5:
        case 9:
            if (def->classrounds[0])
                return def->classrounds[0];
            break;
        case 6:
        case 10:
            if (def->classrounds[1])
                return def->classrounds[1];
            break;
        case 7:
        case 11:
            if (def->classrounds[2])
                return def->classrounds[2];
            break;
        case 8:
        case 12:
            if (def->classrounds[3])
                return def->classrounds[3];
            break;
        }
    }
    return n;
}

// 0x4c95c0: the shot of obj from pl with the ammunition ammo: its sound,
// its effect (in the direction of pl) and the shake of the camera.
// near: the stack slots of the sines and cosines. Retail: cy in the home
// slot of pl, sp in that of ammo, sy at -8, cp at -4. With cy and sy at
// function scope and sp and cp in a block the frame slots are those of
// retail but sy (not cy) takes the home slot of pl. Tried: the order of
// the declarations and all the splits of the four locals between the
// function and an inner block.
void ShotEffects(PLACE *pl, OBJECT *obj, int ammo)
{
    EFFECTPARAMS params;
    AMMODEF *def;
    int sy, cy, sp, cp;

    ClientShot(pl, obj, 0, 1, ammo, 0, 0);
    def = &g_AmmoDefs[ammo];
    if (def->unknown50)
        PlaySoundDelayed(def->unknown50, &pl->pos, obj);
    if (!def->unknown54)
        return;
    memset(&params, 0, sizeof(params));
    SinCos2(pl->angle.x, &sy, &cy);
    SinCos2(pl->angle.y, &sp, &cp);
    *(int *)(params.unknown00 + 0x18) += FixedMul22(FixedMul22(cy, cp), 0x10000);
    *(int *)(params.unknown00 + 0x1c) += FixedMul22(FixedMul22(sy, cp), 0x10000);
    *(int *)(params.unknown00 + 0x20) += FixedMul22(sp, 0x10000);
    SpawnEffect(obj, &params, &pl->pos, def->unknown54);
    if (DEFFIELD(def, 0x30))
        MuzzleLight(obj, &pl->pos, DEFFIELD(def, 0x34));
}

// 0x4c96e0: the action of the mode idle: it starts the animation 1;
// without rounds in the clip, it reloads (when the automatic reload is on
// and there are rounds) or changes to the mode emptyidle.
int IdleAction(ACTION *action, WEAPON *w, OBJECT *owner, VECTOR *pos)
{
    int ammo;
    int clip;

    if (w->delay || !w->def || w->unknown59 == 4) {
        WeaponActionEnd(action, w, owner, 0);
        return 0;
    }
    if (w->def->animobj)
        SetAnim(w->def->animobj, 1);
    w->unknown59 = 4;
    if (w->def->unknown0c != -1) {
        ammo = AmmoCount(w->def->ammoclass, owner);
        if (w->def->ammoslot)
            clip = GetSlotAmmo(w->def->ammoslot, owner);
        else
            clip = w->rounds;
        if (!clip) {
            if (ammo <= 0 || !g_AutoReload) {
                w->next = 1;
                if (g_PlayerState.player != owner && w->def->unknown0c == 1)
                    g_PlayerState.unknown150 = 0;
                return 0;
            }
            Reload(w);
        }
    }
    return ((WPNHANDLER)DefaultAction)(action, w, owner);
}

// 0x4c97e0: the action of the mode emptyidle: it starts the animation 2;
// it reloads when there are rounds.
int EmptyIdleAction(ACTION *action, WEAPON *w, OBJECT *owner, VECTOR *pos)
{
    int ammo;
    int clip;

    if (w->delay || !w->def || w->unknown59 == 4) {
        WeaponActionEnd2(action, w, owner, 0);
        return 0;
    }
    if (w->def->animobj)
        SetAnim(w->def->animobj, 2);
    if (w->def->unknown0c != -1) {
        ammo = AmmoCount(w->def->ammoclass, owner);
        if (w->def->ammoslot)
            clip = GetSlotAmmo(w->def->ammoslot, owner);
        else
            clip = w->rounds;
        if (!clip) {
            if (ammo > 0)
                Reload(w);
            else {
                w->next = 1;
                if (g_PlayerState.player != owner && w->def->unknown0c == 1)
                    g_PlayerState.unknown150 = 0;
            }
        }
    }
    w->unknown59 = 4;
    return ((WPNHANDLER)DefaultAction)(action, w, owner);
}

// 0x4c98d0: the particle particle of w has ended.
void WeaponParticleEnd(int particle, WEAPON *w)
{
    if (particle == w->particle) {
        w->particle = 0;
        w->particlemode = 0;
    }
}

// 0x4c98f0: the action of the mode fire: at its start (when the weapon
// cannot fire it ends); the shot from the place of the weapon, the use of
// the round, the bursts (the flag "Burst": three shots), the change to
// the mode recoil, the particle, the noise of the shot, the sound and
// the heat of the weapon.
// Retail loads obj->weapondef again for the second test (after the store
// of a byte of obj): a volatile read gives it.
int FireAction(ACTION *action, WEAPON *w, OBJECT *obj, VECTOR *pos)
{
    PLACE pl;
    OBJECT *owner;
    OBJECT *o;
    int arg;
    int len;

    owner = w->owner;
    arg = *(int *)w->unknown5c;
    if (!owner)
        return 0;
    if (w->unknown59 == 1 && !CanFire(w, obj)) {
        w->delay = action->delay;
        o = w->owner;
        if (w->unknown59 == 2)
            SoundSetEndAction(action, w, o, &o->pos);
        w->unknown59 = 4;
        w->delay = 0;
        return 0;
    }
    if (w->delay || !w->def || w->unknown59 == 4) {
        WeaponActionEnd2(action, w, obj, 0);
        return 0;
    }
    if (obj) {
        memset(&pl, 0, sizeof(pl));
        if (g_WeaponDefs[obj->weapondef].attackanim == 1)
            *((char *)obj + 0x216) = 0x28;
        if (g_WeaponDefs[*(volatile int *)&obj->weapondef].attackanim == 2)
            *((char *)obj + 0x215) = 8;
        EyePlace(&pl, obj, w);
        ClientShot(&pl, owner, 0, 2, owner->weapondef, w->unknown5b, arg);
        if (w->def->unknown0c != -1)
            UseRound(w, owner);
        if (w->def->flags & 0x20) {
            if (!w->unknown04)
                w->unknown04 = 2;
            else
                w->unknown04--;
        }
        w->next = 3;
    }
    WeaponActionEnd(action, w, obj, WeaponParticleEnd);
    if (action->soundset) {
        len = SoundLength(action->soundset);
        if (len)
            AddTimedMark(&owner->pos, len, owner->side, 2, 0, (DFINT)owner, 0x3e);
    }
    if (!w->heat && w->def->soundset && obj)
        PlaySound3(w->def->soundset, &obj->pos, obj);
    w->heat += w->def->stats->unknown24 + w->def->stats->unknown20 + w->unknown00 + 4;
    if (w->heat > 20)
        w->heat = 20;
    w->delay = action->delay;
    o = w->owner;
    if (w->unknown59 == 2)
        SoundSetEndAction(action, w, o, &o->pos);
    w->unknown59 = 4;
    return 0;
}

// 0x4c9b20: the action of the mode recoil: the automatic fire of the
// player's weapon (the flag "Auto"), the particle, then the change to the
// next mode: reload, emptyidle, fire (a burst) or idle; and the kick of
// the player's view (g_PlayerState.recoil).
int RecoilAction(ACTION *action, WEAPON *w, OBJECT *obj, VECTOR *pos)
{
    OBJECT *owner;
    int vehicle;
    int kick;
    int clip;
    int ammo;

    vehicle = 0;
    owner = w->owner;
    if (w->def)
        kick = (unsigned char)g_AmmoDefs[w->def->item].unknowncb;
    else
        kick = 0x18;
    if (w->def->unknown0c == -1)
        clip = 1;
    else if (w->def->ammoslot)
        clip = GetSlotAmmo(w->def->ammoslot, obj);
    else
        clip = w->rounds;
    WeaponActionEnd(action, w, obj, 0);
    if (!w->def || w->unknown59 == 4 || (!action->delaystart && !action->delay)) {
        if ((w->delay == 1 || w->delay == 0) && owner == g_PlayerState.player && clip
            && (w->def->flags & 0x100) && w->unknown04 <= 0 && CmdActive(0x95))
            QueueCommand2(0x95, g_Frame, 0, 0, 0);
        if (action->delaystart || action->delay)
            return 0;
    }
    if (w->delay)
        return 0;
    if (obj->attached && (obj->attached->def->flags & 0x20))
        vehicle = 1;
    if (obj != g_PlayerState.player || (action->particle && w->mode == 3 && (g_9f212c & 1)) || vehicle)
        ParticleAction(action, w, owner, 0);
    w->unknown59 = 4;
    ammo = AmmoCount(w->def->ammoclass, obj);
    if (owner == g_PlayerState.player) {
        if (w->def->unknown0c != -1 && !clip) {
            if (ammo >= w->def->ammoper * w->def->unknown0c && g_AutoReload) {
                w->next = 4;
                return 0;
            }
            w->next = 1;
            if (g_PlayerState.player != obj && w->def->unknown0c == 1)
                g_PlayerState.unknown150 = 0;
            return 0;
        }
        w->next = w->unknown04 ? 2 : 0;
        if (kick) {
            int r;
            int a;
            int sn, cs;

            g_PlayerState.recoil.x = -0x800;
            r = 0x200;
            a = rand() << 17;
            SinCos2(a, &sn, &cs);
            g_PlayerState.recoil.y = FixedMul22(sn, r);
            g_PlayerState.recoil.z = FixedMul22(cs, r);
        }
    }
    w->delay = action->delay;
    return 0;
}

// 0x4c9d70: the action of the mode reload: at its start it sends the
// reload of w (its place in the slots); at its end it changes to idle.
// near: retail adds slot * 25 to index (ours: index to slot * 25). Tried:
// index + slot * 25, a def local, slot * 5 * 5, index in a local,
// 25 * slot, an inline function for the sum, a char parameter (as
// clientmsg.cpp has it: worse). Wave 6, all with the same code: unsigned
// casts, index - slot * -25, slot * 24 + slot + index, two statements
// with a local, inline functions with `index += slot * 25`, the sum as
// a pointer (char * + int, a [][25] array address).
int ReloadAction(ACTION *action, WEAPON *w, OBJECT *owner, VECTOR *pos)
{
    OBJECT *o;

    if (!(w->unknown59 & 0x80) && (w->unknown59 & 1)) {
        SendObjFlag(owner, w->def->slot * 25 + w->def->index);
        w->unknown59 |= 0x80;
    }
    WeaponActionEnd(action, w, owner, 0);
    if (!w->delay && w->def && w->unknown59 != 4) {
        w->delay = action->delay;
        o = w->owner;
        w->next = 0;
        if (w->unknown59 == 2)
            SoundSetEndAction(action, w, o, &o->pos);
        w->unknown59 = 4;
        w->unknown04 = 0;
    }
    return 0;
}

// 0x4c9e10: the reload of the weapon n (its place in the slots) of obj:
// the rounds of the clip go back to the ammunition, and a full clip (or
// what there is) comes from it.
void ReloadWeapon(OBJECT *obj, int n)
{
    WEAPON *w;
    int clip;
    int rounds;
    int ammo;

    if (obj->def->flags & 0x20)
        w = VehicleWeapon(obj);
    else {
        *((char *)obj + 0x215) = 0x50;
        if (g_IsHost && g_Multiplayer)
            w = (WEAPON *)((char *)FindPlayer(obj) + 0xe0) + n;
        else if (g_PlayerState.player == obj)
            w = &g_PlayerState.weapons[n];
        else
            return;
    }
    if (!w->def)
        return;
    w->unknown59 &= 0x7f;
    if (w->def->unknown0c == -1)
        return;
    if (w->def->ammoslot)
        clip = GetSlotAmmo(w->def->ammoslot, obj);
    else
        clip = w->rounds;
    if (clip)
        AddAmmo(clip * w->def->ammoper, w->def->ammoclass, obj);
    rounds = w->def->ammoper * w->def->unknown0c;
    ammo = AmmoCount(w->def->ammoclass, obj);
    if (rounds > ammo)
        rounds = ammo;
    TakeAmmo(rounds, w->def->ammoclass, obj);
    if (w->def->ammoslot)
        SetSlotAmmo(w->def->ammoslot, obj, rounds / w->def->ammoper);
    else
        w->rounds = rounds / w->def->ammoper;
}

// 0x4c9f90: the action of the mode empty: at its end it changes to
// emptyidle.
int EmptyAction(ACTION *action, WEAPON *w, OBJECT *owner, VECTOR *pos)
{
    WeaponActionEnd(action, w, owner, 0);
    if (!w->delay && w->def && w->unknown59 != 4) {
        w->delay = action->delay;
        w->next = 1;
        w->unknown59 = 4;
    }
    return 0;
}

// 0x4c9fe0: the action of the mode switchto: the weapon comes out; the
// time of the change (w->unknown14, g_PlayerState.switchtime for the player) counts
// up to 0 in steps of 30.
int SwitchToAction(ACTION *action, WEAPON *w, OBJECT *owner, VECTOR *pos)
{
    WeaponActionEnd(action, w, owner, 0);
    if (!w->delay && w->def && w->unknown59 != 4 && w->unknown59 != 0x40) {
        w->unknown14 = -900;
        if (owner == g_PlayerState.player)
            g_PlayerState.switchtime = -900;
        w->delay = action->delay;
        w->next = w->last;
        w->unknown59 = 4;
        return 0;
    }
    if (owner == g_PlayerState.player && g_PlayerState.next && (g_PlayerState.next->def->flags & 0x80))
        w->unknown14 = -901;
    if (w->unknown14 > 0) {
        w->unknown14 = 0;
        w->delay = 0;
        w->unknown59 = 4;
        if (owner == g_PlayerState.player)
            ActionCheck((ACTION *)DEFFIELD(w->def, 0xd4));
    } else {
        w->unknown14 += 30;
        w->delay = action->delay;
    }
    if (owner == g_PlayerState.player)
        g_PlayerState.switchtime = w->unknown14;
    return 0;
}

// 0x4ca0c0: the action of the mode switchfrom: the weapon goes away; at
// the end of the time the player's next weapon (g_PlayerState.next) becomes the
// weapon of the player and comes out (the mode switchto).
int SwitchFromAction(ACTION *action, WEAPON *w, OBJECT *owner, VECTOR *pos)
{
    WEAPON *cur;

    WeaponActionEnd(action, w, owner, 0);
    if (!w->delay && w->def && w->unknown59 != 4 && w->unknown59 != 0x40) {
        w->unknown14 = 0;
        if (owner == g_PlayerState.player) {
            g_PlayerState.switchtime = 0;
            ActionCheck(0);
        }
        w->delay = action->delay;
        w->next = w->last;
        w->unknown59 = 4;
        ((FADEFN)StartFade)(action, w, owner);
        return 0;
    }
    if (owner == g_PlayerState.player && g_PlayerState.next
        && (((WEAPON *)OBJFIELD(owner, 0xdc))->def->flags & 0x80))
        w->unknown14 = -901;
    if (w->unknown14 < -900) {
        w->unknown14 = 0;
        w->delay = 0;
        w->unknown59 = 4;
        if (owner != g_PlayerState.player)
            return 0;
        OBJFIELD(owner, 0xdc) = (int)g_PlayerState.next;
        g_PlayerState.next = 0;
        g_PlayerState.player->weapondef = WeaponDefIndex(((WEAPON *)OBJFIELD(owner, 0xdc))->def);
        cur = (WEAPON *)OBJFIELD(owner, 0xdc);
        if (cur && cur->mode != 6) {
            if (cur->unknown59 == 4 || cur->unknown59 == 0)
                cur->next = 6;
            else
                cur->next = 0;
        }
        LowerWeapon(1);
        w->unknown14 = -901;
    } else {
        w->unknown14 -= 30;
        w->delay = action->delay;
    }
    if (owner == g_PlayerState.player)
        g_PlayerState.switchtime = w->unknown14;
    return 0;
}

// 0x4ca230: the action of the mode switchrank: the player's next weapon
// of the same slot becomes the weapon of the player at once.
int SwitchRankAction(ACTION *action, WEAPON *w, OBJECT *owner, VECTOR *pos)
{
    if (w->delay || !w->def || w->unknown59 == 4) {
        WeaponActionEnd2(action, w, owner, 0);
        return 0;
    }
    if (owner == g_PlayerState.player && g_PlayerState.next) {
        OBJFIELD(owner, 0xdc) = (int)g_PlayerState.next;
        g_PlayerState.next = 0;
        g_PlayerState.player->weapondef = WeaponDefIndex(((WEAPON *)OBJFIELD(owner, 0xdc))->def);
        w->unknown14 = 0;
        g_PlayerState.switchtime = 0;
        if (!(((WEAPON *)OBJFIELD(owner, 0xdc))->def->flags & 3))
            g_PlayerState.unknown150 = 0;
        ActionCheck((ACTION *)DEFFIELD(w->def, 0xd4));
    }
    w->delay = action->delay;
    w->next = 0;
    w->unknown59 = 4;
    return 0;
}

// 0x4ca330: the step of an action of w: at its start (the state 1, or
// 0x40 for a repeat) it starts the animation of the action (for the
// player), its sound set and its fade, and the particle of the action
// (with the end function done); later it stops the animation. Retail
// does not inline it, nor the functions after it to CanFire.
#pragma auto_inline(off)
int WeaponActionStep(ACTION *action, WEAPON *w, OBJECT *target, PARTICLEDONE done)
{
    OBJECT *owner;

    owner = w->owner;
    if (w->unknown59 & 1) {
        w->unknown59 = 2;
        if (action->unknown14 != -1 && owner == g_PlayerState.player)
            SetAnim(w->def->animobj, action->unknown14);
        SoundSetAction(action, w, owner, &owner->pos);
        ((FADEFN)StartFade)(action, w, owner);
        if (done && !w->particle) {
            ParticleAction(action, w, owner, (DFINT)done);
            return 0;
        }
    } else if (w->unknown59 & 0x40) {
        w->unknown59 = 2;
        if (action->unknown14 != -1 && owner == g_PlayerState.player)
            SetAnim(w->def->animobj, action->unknown14);
        SoundSetAction(action, w, owner, &owner->pos);
        ((FADEFN)StartFade)(action, w, owner);
        if (action->particle && w->next == 3 && w->mode == 2) {
            ParticleAction(action, w, owner, (DFINT)done);
            return 0;
        }
    } else if (w->delay && action->unknown14 != -1 && owner == g_PlayerState.player)
        StepAnim(w->def->animobj);
    return 0;
}

// 0x4ca450: WeaponActionStep without the particle.
int WeaponActionStep2(ACTION *action, WEAPON *w, OBJECT *target, PARTICLEDONE done)
{
    OBJECT *owner;

    owner = w->owner;
    if (w->unknown59 & 1) {
        w->unknown59 = 2;
        if (action->unknown14 != -1 && owner == g_PlayerState.player)
            SetAnim(w->def->animobj, action->unknown14);
        ((FADEFN)StartFade)(action, w, owner);
        SoundSetAction(action, w, owner, &owner->pos);
    } else if (w->delay && action->unknown14 != -1 && owner == g_PlayerState.player)
        StepAnim(w->def->animobj);
    return 0;
}

// WeaponActionEnd, near: retail pushes the arguments once, before the test of particle, and
// keeps the call for the other objects apart (ours merges it with the
// first call). Tried: a ternary of the two calls, if/else, the test the
// other way, a local for the result, an inline function for the choice
// (no change); a ternary of the two functions (an indirect call).
// Ours also threads the two `particle = 1` to the call (no test of
// particle after them). The if / else of DrawVehicle (explode.cpp, the two
// DrawModels) gives pushes before the test: there the test is on memory.
// Tried in wave 5 (no change): the result in a local with one return in
// the block, and with one return for the function; an inline function
// that computes particle; an inline function with particle as parameter;
// `if (!particle) return WeaponActionStep2(...);` in the block and one
// call of WeaponActionStep after it.
// 0x4ca4e0: the step of an action of w. The particle of the player's
// weapon is drawn only in a vehicle that shows it (the flag 0x20 of its
// definition) or in the third person view.
// near: retail does not thread the jumps of particle: it sets ecx to 1,
// does `test %ecx,%ecx`, pushes the arguments one time, then `je` to the
// call of WeaponActionStep2 at the end of the function. It has three
// calls (the two calls of WeaponActionStep are not merged). Ours threads
// the jump of the second `particle = 1` and has the pushes two times.
// Tried in wave 6: if/else with returns or with a result local, the
// conditional operator (also for the function: an indirect call), a
// switch, `if (!particle) return Step2` with one `return Step` after the
// block, an early return for the other objects, the tests in an inline
// function (retail's registers edx and ecx, but threaded), an inline
// function with a reference or pointer for particle, a dead use of
// &particle (particle is then in memory). A test that VC6 cannot fold
// (`particle & 1`, or `particle |= 1` for the two assignments) gives
// retail's pushes before the branch, but `test $1,%cl` or `or $1,%ecx`,
// and the two calls of WeaponActionStep merged.
int WeaponActionEnd(ACTION *action, WEAPON *w, OBJECT *owner, PARTICLEDONE done)
{
    int particle;

    particle = 0;
    if (g_PlayerState.player == owner) {
        if (owner->attached && (owner->attached->def->flags & 0x20))
            particle = 1;
        if ((g_9f212c & 1) && (!g_PlayerState.unknown150 || g_CamMode))
            particle = 1;
        if (particle)
            return WeaponActionStep(action, w, owner, done);
        return WeaponActionStep2(action, w, owner, done);
    }
    return WeaponActionStep(action, w, owner, done);
}

// 0x4ca570: the step of an action of w without its particle; a repeat
// (the state 0x40) starts only the animation.
int WeaponActionEnd2(ACTION *action, WEAPON *w, OBJECT *target, PARTICLEDONE done)
{
    OBJECT *owner;

    owner = w->owner;
    if (w->unknown59 & 1) {
        w->unknown59 = 2;
        if (action->unknown14 != -1 && owner == g_PlayerState.player)
            SetAnim(w->def->animobj, action->unknown14);
        SoundSetAction(action, w, owner, &owner->pos);
        ((FADEFN)StartFade)(action, w, owner);
    } else if (w->unknown59 & 0x40) {
        w->unknown59 = 2;
        if (action->unknown14 != -1 && owner == g_PlayerState.player)
            SetAnim(w->def->animobj, action->unknown14);
    } else if (w->delay && action->unknown14 != -1 && owner == g_PlayerState.player)
        StepAnim(w->def->animobj);
    return 0;
}

// 0x4ca630: has w rounds (in its clip, or of its class that obj carries)?
int HasRounds(WEAPON *w, OBJECT *obj)
{
    OBJECT *owner;
    int clip;

    if (!w || !w->def)
        return 0;
    owner = w->owner;
    if (w->def->unknown0c != -1) {
        if (w->def->ammoslot)
            clip = GetSlotAmmo(w->def->ammoslot, owner);
        else
            clip = w->rounds;
        if (clip || AmmoCount(w->def->ammoclass, obj))
            return 1;
    } else if (AmmoCount(w->def->ammoclass, obj))
        return 1;
    return 0;
}

// 0x4ca6a0: can w fire for obj? Not in a jump (without "OkWhileJumping"),
// not under the water (without "Underwater": the mode empty); without
// rounds it changes to the mode emptyidle, or reloads (the mode recoil).
int CanFire(WEAPON *w, OBJECT *obj)
{
    OBJECT *owner;
    int clip;
    int n;

    if (!w)
        return 0;
    if (!w->def)
        return 0;
    owner = w->owner;
    if (!(w->def->flags & 0x2000) && obj && (obj->flags & 0x2000) && obj->motion[2] > 0)
        return 0;
    if ((owner->flags & 0x20000) && BelowWater(owner->pos.z) && !(w->def->flags & 4)) {
        w->next = 5;
        return 0;
    }
    if (w->def->unknown0c != -1) {
        if (w->def->ammoslot)
            clip = GetSlotAmmo(w->def->ammoslot, owner);
        else
            clip = w->rounds;
        if (clip)
            return 1;
        if (!AmmoCount(w->def->ammoclass, obj)) {
            w->next = 1;
            return 0;
        }
        w->next = 3;
        return 0;
    }
    n = AmmoCount(w->def->ammoclass, obj);
    if (g_DebugFlags & 0x100)
        return 1;
    if (n >= 0 && n < w->def->ammoper) {
        w->next = 1;
        return 0;
    }
    if (n > 0 && n < w->def->ammoper) {
        w->next = 1;
        return 0;
    }
    return 1;
}
#pragma auto_inline(on)



// The index of the item definition with the id id: 1 (found) or 0.
static int ObjDefIndex(int id, int *out)
{
    *out = FindObjDef(id);
    if (!*out)
        return 0;
    return 1;
}

#pragma auto_inline(off)
// 0x4ca7c0: makes the item definition of the powerup of def
// ("<name>-pwrup") with an item id that is free. Retail does not inline
// it into FinishWeaponDef.
// The text is 256 bytes and the frame has two slots: the item and the
// index that the inline search fills. The search returns 1 or 0: retail
// tests the index. The pointer to the old item is assigned in the argument
// of sprintf: its register (eax) then stays in use during the pushes, and
// the name and the text get ecx and edx, as retail.
void MakeWeaponPowerup(WEAPONDEF *def)
{
    char text[256];
    OBJDEF *item;
    OBJDEF *old;
    int id;
    int i;

    if (g_WeaponsLoaded)
        return;
    id = g_NextItemId + WeaponDefIndex(def);
    if (id > 9999) {
        Error("weapon2: error, exceeded allocated item.def range for weapons");
        return;
    }
    do {
        if (!ObjDefIndex(id, &i))
            break;
        sprintf(text, "weapon2: %s unable to assign type_id %i, item %s was there, trying higher",
            def->name, id, (old = &g_ObjDefs[i])->unknown00);
        Error(text);
        id++;
        g_NextItemId++;
    } while (id < 9999);
    if (id == 9999) {
        Error("weapon2: gave up trying to find a type id");
        return;
    }
    item = NewObjDef();
    if (!item)
        return;
    SetPowerupDef(item);
    strcpy(item->unknown00, def->name);
    strcat(item->unknown00, "-pwrup");
    item->kind = id;
    def->itemid = id;
    if (def->model)
        item->model = def->model;
    else if (def->fpmodel)
        item->model = def->fpmodel;
    else
        item->model = 0;
    *(MODEL **)item->unknownc0 = item->model;
}
#pragma auto_inline(on)

// 0x4ca980
int WeaponCount(void)
{
    return 42;
}

// 0x4ca990: the CRC of the definition i without its pointers.
unsigned int WeaponDefCrc(int i)
{
    WEAPONDEF *def;
    WEAPONDEF copy;

    def = WeaponDef(i);
    if (!def)
        return 0;
    copy = *def;
    copy.fpmodel = 0;
    copy.unknownc4 = 0;
    copy.model = 0;
    copy.unknowncc = 0;
    copy.animobj = 0;
    memset(copy.actions, 0, sizeof(copy.actions));
    return Crc32((char *)&copy, sizeof(copy));
}

// The first free definition.
static WEAPONDEF *NewWeaponDef(void)
{
    int i;

    for (i = 0; i < NUMWEAPONDEFS; i++)
        if (!g_WeaponDefs[i].name[0])
            return &g_WeaponDefs[i];
    return 0;
}

// 0x4caa40: clears the definitions and makes the default one ("null").
void InitWeaponDefs(void)
{
    WEAPONDEF *def;
    int i;

    def = g_WeaponDefs;
    for (i = NUMWEAPONDEFS; i; i--, def++) {
        memset(def, 0, sizeof(WEAPONDEF));
        def->unknown0c = 1;
        def->unknown10 = -1;
        def->slot = 0;
        memset(def->classrounds, 0, sizeof(def->classrounds));
        def->item = -1;
        def->fpmodel = 0;
        def->unknownc4 = 0;
        def->model = 0;
        def->unknowncc = 0;
        def->animobj = 0;
        def->unknown17c = 0;
        def->unknownbc = 80.0f;
    }
    def = NewWeaponDef();
    strcpy(def->name, "null");
    g_WeaponParse.unknown00 = 0;
    g_WeaponParse.unknown04 = 0;
    g_WeaponParse.unknown08 = 0;
    g_WeaponParse.report = 0;
    memset(g_WeaponParse.text, 0, sizeof(g_WeaponParse.text));
    FinishWeaponDef(def);
}

// 0x4cab60: sets the anim objects of the definitions to the animation 1.
void ResetWeaponAnims(void)
{
    int i;
    WEAPONDEF *def;

    def = g_WeaponDefs;
    for (i = NUMWEAPONDEFS; i; i--, def++)
        if (def->animobj)
            SetAnim(def->animobj, 1);
}

// 0x4cab90: the definition i (1..59), if it is loaded.
WEAPONDEF *WeaponDef(int i)
{
    if (i <= 0)
        return 0;
    if (i != i % NUMWEAPONDEFS)
        return 0;
    if (!g_WeaponDefs[i].name[0])
        return 0;
    return &g_WeaponDefs[i];
}

// 0x4cabe0: the loaded definition with the id id.
WEAPONDEF *FindWeaponDef(DFINT id)
{
    WEAPONDEF *def;
    int i;

    def = g_WeaponDefs;
    i = NUMWEAPONDEFS;
    while (!def->name[0] || def->id != id) {
        i--;
        def++;
        if (i <= 0)
            return 0;
    }
    return def;
}

// 0x4cac10: the weapon of slots that has the definition def.
WEAPON *FindWeapon(WEAPONDEF *def, WEAPON *slots)
{
    int i;

    for (i = 0; i < 250; i++)
        if (slots[i].def == def)
            return &slots[i];
    return 0;
}

// 0x4cac40: loads the sound sets of the actions of the definitions.
void PrecacheWeaponSounds(void)
{
    int i;
    int j;
    ACTION *action;

    for (i = 0; i < NUMWEAPONDEFS; i++) {
        if (!g_WeaponDefs[i].name[0])
            continue;
        for (j = 0; j < 9; j++) {
            action = g_WeaponDefs[i].actions[j];
            if (!action)
                continue;
            if (action->soundset)
                PrecacheSoundSet(action->soundset, g_SoundBank);
            // Retail bug: it loads soundset again, not soundsetend.
            if (action->soundsetend)
#ifdef DFSRC_MODERN
                PrecacheSoundSet(action->soundsetend, g_SoundBank);
#else
                PrecacheSoundSet(action->soundset, g_SoundBank);
#endif
        }
    }
}

// 0x4cacb0: the index of the definition with the name name, or -1.
int FindWeaponIndex(char *name)
{
    int i;

    for (i = 0; i < NUMWEAPONDEFS; i++)
        if (g_WeaponDefs[i].name[0] && !_stricmp(name, g_WeaponDefs[i].name))
            return i;
    return -1;
}

// 0x4cad00: the definition with the name name.
WEAPONDEF *FindWeaponByName(char *name)
{
    int i;

    i = FindWeaponIndex(name);
    if (i == -1)
        return 0;
    return &g_WeaponDefs[i];
}

// 0x4cad60: the ammunition of the definition i.
int WeaponItem(int i)
{
    if (i != i % NUMWEAPONDEFS)
        return 0;
    return g_WeaponDefs[i].item;
}

// 0x4cad90: the index of def in g_WeaponDefs, or -1.
int WeaponDefIndex(WEAPONDEF *def)
{
    if (!def || def < g_WeaponDefs || def > &g_WeaponDefs[NUMWEAPONDEFS - 1])
        return -1;
    return (unsigned int)((char *)def - (char *)g_WeaponDefs) / sizeof(WEAPONDEF);
}

// 0x4cadd0: the time of a fire cycle of each definition, and the models.
// Retail calls it from LoadWeaponDefs (not inlined).
#pragma auto_inline(off)
void PrecacheWeapons(void)
{
    WEAPONDEF *def;
    int i;

    def = g_WeaponDefs;
    for (i = NUMWEAPONDEFS; i; i--, def++) {
        if (!def->name[0])
            continue;
        def->cycle = 0;
        def->cycle += def->actions[2]->delay;
        def->cycle += def->actions[3]->delaystart;
        def->cycle += def->actions[3]->delay;
        if (def->flags & 0x80)
            continue;
        if (def->fpmodel)
            PrecacheModel(def->fpmodel, 1);
        if (def->model)
            PrecacheModel(def->model, 1);
    }
}
#pragma auto_inline(on)

// 0x4cae50: loads the definitions of the file name.
void LoadWeaponDefs(char *name)
{
    g_WeaponParse.unknown00 = 0;
    g_WeaponParse.unknown04 = 0;
    g_WeaponParse.unknown08 = 0;
    g_WeaponParse.report = 1;
    memset(g_WeaponParse.text, 0, sizeof(g_WeaponParse.text));
    ParseFile(name, ParseWeapon, 0x2a5a8ead);
    PrecacheWeapons();
    g_WeaponsLoaded = 1;
}

// 0x4caeb0: writes an error of weapon.def to the error log (not inlined).
#pragma auto_inline(off)
void WeaponError(char *name, char *item, char *param, char *text)
{
    char buf[256];

    if (!g_WeaponParse.report)
        return;
    if (name)
        sprintf(buf, "weapon.def: %s", name);
    else
        sprintf(buf, "weapon.def");
    if (item) {
        strcat(buf, " in item ");
        strcat(buf, item);
    }
    if (param) {
        strcat(buf, " with param ");
        strcat(buf, param);
    }
    if (text) {
        strcat(buf, ": ");
        strcat(buf, text);
    }
    Error(buf);
}
#pragma auto_inline(on)

// The functions that ParseWeapon calls.
extern "C" {
int file_ExistsEx(char *name);                               // 0x564200 (file.c)
void LoadHudTex(char *name, void *tex);                      // 0x502d10 (hud.cpp: HUDTEX *)
void SetLoadFlags(int flags, int mask);                      // 0x518640 (gpm.cpp)
void *LoadGpmModel(char *name, int *loaded);                 // 0x5187a0 (gpm.cpp: CModel *)
void GetModelFns(int tag, void *draw, void *before);         // 0x48da20 (effects.cpp)
void *GetMatrixFn(int tag);                                  // 0x48dac0 (effects.cpp)
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
}
extern int g_Player9f1f38;                                   // 0x9f1f38 (links.cpp)
extern unsigned char g_9f2150;                               // 0x9f2150 (links.cpp), the character; read as an int
#define WDF(def, T, off) (*(T *)((char *)(def) + (off)))

// 0x4cb040: the parser of weapon.def: one line of tokens ("weapon <name>"
// starts a definition, "end" ends an action or the definition, the other
// keys set the fields of the definition; the lines of an action go to the
// parser of the actions). 1 stops the parse.
// near (398 bytes less): written from the Ghidra draft. The angles of
// "pos" and "tpos" all come from token[4] (docs/RETAIL_BUGS.md). Wave 4:
// the token indexes were one too high (the key is token[0], +4). Left:
// retail reads g_WeaponParse.unknown08 again at each use (`mov ABS,%edx;
// add $0x1e3,%edx` for the name), where ours keeps `def` in ebx; the
// "action" loop ends with a test `i < 9` after the loop; retail has fewer
// copies of the epilogue (an if / else-if chain).
int ParseWeapon(TOKENS *tokens, int line)
{
    char *key;
    char *name;
    int i;
    int n;
    int len;
    int depth;
    int team;
    int nopoint;
    int loaded;
    int *p;
    char *m;
    char *text;
    WEAPONDEF *def;

    if (!tokens)
        return 0;
    key = tokens->token[0];
    if (!_stricmp(key, "weapon")) {
        if (g_WeaponParse.unknown08) {
            WeaponError(((WEAPONDEF *)g_WeaponParse.unknown08)->name, 0, 0, "weapon didn't have an end");
            return 1;
        }
        i = FindWeaponIndex(tokens->token[1]);
        if (i != -1)
            def = WeaponDef(i);
        else {
            def = 0;
            for (i = 0; i < NUMWEAPONDEFS; i++)
                if (!g_WeaponDefs[i].name[0]) {
                    def = &g_WeaponDefs[i];
                    break;
                }
        }
        g_WeaponParse.unknown08 = (DFINT)def;
        if (!def) {
            WeaponError(tokens->token[1], 0, 0, "need more space in table");
            return 1;
        }
        memset(def, 0, sizeof(WEAPONDEF));
        def->slot = 0;
        def->unknown0c = 1;
        def->unknown10 = -1;
        def->classrounds[0] = 0;
        def->classrounds[1] = 0;
        def->classrounds[2] = 0;
        def->classrounds[3] = 0;
        def->item = -1;
        def->fpmodel = 0;
        def->unknownc4 = 0;
        def->model = 0;
        def->unknowncc = 0;
        def->animobj = 0;
        def->unknown17c = 0;
        def->unknownbc = 80.0f;
        strcpy(((WEAPONDEF *)g_WeaponParse.unknown08)->name, tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "end")) {
        if (g_WeaponParse.unknown00) {
            if (!g_WeaponParse.unknown04)
                WeaponError("unknown", 0, 0, "missing end with action");
            g_WeaponParse.unknown00 = 0;
            ParseAction(tokens, line, ((WEAPONDEF *)g_WeaponParse.unknown08)->name);
            g_WeaponParse.unknown04 = 0;
            return 0;
        }
        if (!g_WeaponParse.unknown08) {
            WeaponError("unknown", 0, 0, "missing end with weapon \"name\"");
            return 0;
        }
        FinishWeaponDef((WEAPONDEF *)g_WeaponParse.unknown08);
        g_WeaponParse.unknown00 = 0;
        g_WeaponParse.unknown04 = 0;
        g_WeaponParse.unknown08 = 0;
        memset(g_WeaponParse.text, 0, sizeof(g_WeaponParse.text));
        return 0;
    }
    if (!_stricmp(key, "ammoclass_max_carry")) {
        n = AmmoClass(tokens->token[1]);
        if (!n) {
            WeaponError(0, "ammoclass_max_carry", tokens->token[1], "unrecognized ammo class");
            return 0;
        }
        g_MaxAmmo[n] = abs(atoi(tokens->token[2]));
    }
    def = (WEAPONDEF *)g_WeaponParse.unknown08;
    if (!def)
        return 0;
    if (g_WeaponParse.unknown00) {
        ParseAction(tokens, line, def->name);
        return 0;
    }
    if (!_stricmp(key, "action")) {
        for (i = 0; i < 9; i++)
            if (!_stricmp(tokens->token[1], g_WeaponModes[i].name)) {
                g_WeaponParse.unknown00 = 1;
                ParseAction(tokens, line, def->name);
                def->actions[i] = CurrentAction();
                g_WeaponParse.unknown04 = (DFINT)def->actions[i];
                return 0;
            }
        name = tokens->token[1];
        text = "invalid action";
        goto error;
    }
    if (!_stricmp(key, "category")) {
        n = atoi(tokens->token[1]);
        if (n < 0 || n >= 10) {
            WeaponError(def->name, key, tokens->token[1], "category out of range, reset to zero");
            n = 0;
        }
        def->slot = n;
        return 0;
    }
    if (!_stricmp(key, "rank")) {
        n = atoi(tokens->token[1]);
        if (n < 0 || n >= 25) {
            WeaponError(def->name, key, tokens->token[1], "rank out of range, reset to zero");
            n = 0;
        }
        def->index = n;
        return 0;
    }
    if (!_stricmp(key, "statid")) {
        def->id = atoi(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "clipsize")) {
        def->unknown0c = atoi(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "startrounds")) {
        def->unknown10 = atoi(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "classrounds")) {
        for (i = 0; i < 4; i++)
            if (!_stricmp(tokens->token[1], g_ClassIndexes[i].name)) {
                n = g_ClassIndexes[i].value;
                if (n < 0 || n >= 4)
                    break;
                def->classrounds[n] = atoi(tokens->token[2]);
                return 0;
            }
        name = tokens->token[1];
        key = "classrounds";
        text = "unrecognized character type";
        goto error;
    }
    if (!_stricmp(key, "error_hip")) {
        def->errorhip = (int)(atof(tokens->token[1]) * 65536.0);
        return 0;
    }
    if (!_stricmp(key, "error_up")) {
        def->errorup = (int)(atof(tokens->token[1]) * 65536.0);
        return 0;
    }
    if (!_stricmp(key, "round_type")) {
        n = FindAmmoDef(tokens->token[1]);
        if (n) {
            def->item = n;
            return 0;
        }
        name = tokens->token[1];
        text = "unknown round";
        key = "round_type";
        goto error;
    }
    if (!_stricmp(key, "special_hold")) {
        def->specialhold = atoi(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "attack_anim")) {
        def->attackanim = atoi(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "run_anim")) {
        def->runanim = atoi(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "animadm")) {
        strcpy(g_WeaponParse.text, tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "animcal")) {
        strcpy(g_WeaponParse.text, tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "flags")) {
        for (i = 0; i < 15; i++)
            if (!_stricmp(tokens->token[1], g_WeaponFlags[i].name)) {
                def->flags |= g_WeaponFlags[i].value;
                if (i < 15)
                    return 0;
                break;
            }
        WeaponError(def->name, "flag", tokens->token[1], "unrecognized flag");
        return 0;
    }
    if (!_stricmp(key, "charfilter")) {
        for (i = 0; i < 4; i++)
            if (!_stricmp(tokens->token[1], g_ClassMasks[i].name)) {
                def->unknown2c |= g_ClassMasks[i].value;
                if (i < 4)
                    return 0;
                break;
            }
        WeaponError(def->name, "charfilter", tokens->token[1], "unrecognized character type");
        return 0;
    }
    if (!_stricmp(key, "clipslot")) {
        def->ammoslot = abs(atoi(tokens->token[1]));
        return 0;
    }
    if (!_stricmp(key, "ammoclass")) {
        def->ammoclass = AmmoClass(tokens->token[1]);
        def->ammoper = abs(atoi(tokens->token[2]));
        if (!def->ammoclass)
            WeaponError(def->name, "ammoclass", tokens->token[1], "unrecognized ammo class");
        return 0;
    }
    if (!_stricmp(key, "hudclipgfx")) {
        if (file_ExistsEx(tokens->token[3])) {
            WDF(def, int, 0x18c) = atoi(tokens->token[1]);
            WDF(def, int, 0x190) = atoi(tokens->token[2]);
            LoadHudTex(tokens->token[3], &WDF(def, int, 0x180));
            return 0;
        }
        name = tokens->token[3];
        text = "could not find file";
        goto error;
    }
    if (!_stricmp(key, "hudrndgfx")) {
        if (!file_ExistsEx(tokens->token[6])) {
            WeaponError(def->name, key, tokens->token[6], "could not find file");
            return 0;
        }
        WDF(def, int, 0x1a0) = atoi(tokens->token[1]);
        WDF(def, int, 0x1a4) = atoi(tokens->token[2]);
        WDF(def, int, 0x1a8) = atoi(tokens->token[3]);
        WDF(def, int, 0x1ac) = atoi(tokens->token[4]);
        def->unknown1e2 = atoi(tokens->token[5]);
        LoadHudTex(tokens->token[6], &WDF(def, int, 0x194));
        return 0;
    }
    if (!_stricmp(key, "targetpitchmax")) {
        WDF(def, int, 0xac) = atoi(tokens->token[1]) * 0xb60b60;
        return 0;
    }
    if (!_stricmp(key, "targetpitchmin")) {
        WDF(def, int, 0xb0) = atoi(tokens->token[1]) * -0xb60b60;
        return 0;
    }
    if (!_stricmp(key, "targetyawrange")) {
        WDF(def, int, 0xb4) = atoi(tokens->token[1]) * 0xb60b60;
        WDF(def, int, 0xb8) = atoi(tokens->token[1]) * -0xb60b60;
        return 0;
    }
    if (!_stricmp(key, "launchuserpoint")) {
        strcpy(def->pointname, tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "soundfireloop")) {
        strcpy(def->sound1name, tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "soundtrailoff")) {
        strcpy(def->sound2name, tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "soundhead")) {
        strcpy(def->soundsetname, tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "pos")) {
        if (tokens->count < 7) {
            name = 0;
            text = "too few params";
            goto error;
        }
        p = &WDF(def, int, 0x64);
        p[0] = atoi(tokens->token[1]);
        p[1] = atoi(tokens->token[2]);
        p[2] = atoi(tokens->token[3]);
        line = atoi(tokens->token[4]);
        p[3] = (int)(line * 11930464.0f);
#ifdef DFSRC_MODERN
        // the yaw, the pitch and the roll are the tokens 4, 5 and 6
        // (retail takes the token 4 three times: RETAIL_BUGS.md). The
        // file gives some angles as 352 or 359: they are -8 and -1 (an
        // angle over 180 does not fit in the int of the conversion).
        line = atoi(tokens->token[5]);
        if (line > 180)
            line -= 360;
        p[4] = (int)(line * 11930464.0f);
        line = atoi(tokens->token[6]);
        if (line > 180)
            line -= 360;
        p[5] = (int)(line * 11930464.0f);
#else
        line = atoi(tokens->token[4]);
        p[4] = (int)(line * 11930464.0f);
        line = atoi(tokens->token[4]);
        p[5] = (int)(line * 11930464.0f);
#endif
        memcpy(&WDF(def, int, 0x7c), &WDF(def, int, 0x64), 0x18);
        return 0;
    }
    if (!_stricmp(key, "tpos")) {
        if (tokens->count < 7) {
            WeaponError(def->name, key, 0, "too few params");
            return 0;
        }
        p = &WDF(def, int, 0x94);
        p[0] = atoi(tokens->token[1]);
        p[1] = atoi(tokens->token[2]);
        p[2] = atoi(tokens->token[3]);
        line = atoi(tokens->token[4]);
        p[3] = (int)(line * 11930464.0f);
#ifdef DFSRC_MODERN
        // the yaw, the pitch and the roll are the tokens 4, 5 and 6
        // (retail takes the token 4 three times: RETAIL_BUGS.md). The
        // file gives some angles as 352 or 359: they are -8 and -1 (an
        // angle over 180 does not fit in the int of the conversion).
        line = atoi(tokens->token[5]);
        if (line > 180)
            line -= 360;
        p[4] = (int)(line * 11930464.0f);
        line = atoi(tokens->token[6]);
        if (line > 180)
            line -= 360;
        p[5] = (int)(line * 11930464.0f);
#else
        line = atoi(tokens->token[4]);
        p[4] = (int)(line * 11930464.0f);
        line = atoi(tokens->token[4]);
        p[5] = (int)(line * 11930464.0f);
#endif
        return 0;
    }
    if (!_stricmp(key, "renderfov")) {
        line = atoi(tokens->token[1]);
        def->unknownbc = (float)line;
        return 0;
    }
    if (!_stricmp(key, "gfx1") || !_stricmp(key, "gfx1a") || !_stricmp(key, "gfx1b")
        || !_stricmp(key, "gfx3") || !_stricmp(key, "gfxhands") || !_stricmp(key, "gfx1_sa")
        || !_stricmp(key, "gfx1_sb")) {
        loaded = 0;
        depth = _stricmp(tokens->token[2], "nocheckdepth");
        nopoint = g_Player9f1f38 == 2 && g_Multiplayer;
        team = (*(int *)&g_9f2150 > 8 && *(int *)&g_9f2150 < 13 && g_Multiplayer)
               || *(int *)&g_9f2150 == 4;
        if (!depth) {
            SetLoadFlags(0x300000, 0);
            m = (char *)LoadGpmModel(tokens->token[1], &loaded);
            SetLoadFlags(0, 0);
        } else
            m = (char *)LoadGpmModel(tokens->token[1], &loaded);
        if (!m) {
            text = "load failed";
            name = tokens->token[1];
            goto error;
        }
        if (!loaded)
            WeaponError(def->name, key, tokens->token[1], "gfx already loaded");
        else {
            GetModelFns(*(int *)(m + 0x40), m + 0x70, &len);
            GetModelFns(*(int *)(m + 0x44), m + 0x74, &len);
            GetModelFns(*(int *)(m + 0x48), m + 0x78, &len);
            GetModelFns(*(int *)(m + 0x4c), m + 0x7c, &len);
            *(void **)(m + 0x80) = GetMatrixFn(*(int *)(m + 0x40));
        }
        if ((!_stricmp(key, "gfx1a") || !_stricmp(key, "gfx1_sa")) && nopoint)
            return 0;
        if ((!_stricmp(key, "gfx1b") || !_stricmp(key, "gfx1_sb")) && !nopoint)
            return 0;
        if ((!_stricmp(key, "gfx1a") || !_stricmp(key, "gfx1b")) && team)
            return 0;
        if ((!_stricmp(key, "gfx1_sa") || !_stricmp(key, "gfx1_sb")) && !team)
            return 0;
        if (!_stricmp(key, "gfx1")) {
            def->fpmodel = (MODEL *)m;
            return 0;
        }
        if (!_stricmp(key, "gfx1a")) {
            def->unknownc4 = m;
            return 0;
        }
        if (!_stricmp(key, "gfx1b")) {
            def->unknownc4 = m;
            return 0;
        }
        if (!_stricmp(key, "gfx1_sa")) {
            def->unknownc4 = m;
            return 0;
        }
        if (!_stricmp(key, "gfx1_sb")) {
            def->unknownc4 = m;
            return 0;
        }
        if (!_stricmp(key, "gfx3")) {
            def->model = (MODEL *)m;
            return 0;
        }
        def->unknowncc = m;
        return 0;
    }
    if (!_stricmp(key, "crosshair")) {
        if (!file_ExistsEx(tokens->token[1])) {
            WeaponError(def->name, key, tokens->token[1], "could not find file");
            return 0;
        }
        LoadHudTex(tokens->token[1], &WDF(def, int, 0xd4));
        return 0;
    }
    if (!_stricmp(key, "hudicon")) {
        if (file_ExistsEx(tokens->token[1])) {
            LoadHudTex(tokens->token[1], &WDF(def, int, 0xe0));
            return 0;
        }
        name = tokens->token[1];
        text = "could not find file";
        goto error;
    }
    if (!_stricmp(key, "sights")) {
        if (file_ExistsEx(tokens->token[1])) {
            p = &WDF(def, int, 0xec + def->unknown17c++ * 0x24);
            LoadWeaponTexture(tokens->token[1], (WPNTEXTURE *)p, tokens->token[6]);
            p[2] = atoi(tokens->token[2]);
            p[3] = atoi(tokens->token[3]);
            p[4] = atoi(tokens->token[4]);
            p[5] = atoi(tokens->token[5]);
            p[7] = 0;
            if (tokens->count < 8)
                return 0;
            if (!_stricmp(tokens->token[7], "scale"))
                p[7] = 1;
            if (!_stricmp(tokens->token[7], "slide")) {
                p[8] = 1;
                p[6] = atoi(tokens->token[8]);
            }
            return 0;
        }
        name = tokens->token[1];
        text = "could not find file";
        goto error;
    }
    if (!_stricmp(key, "loadout_menu_icon")) {
        if (file_ExistsEx(tokens->token[1])) {
            name = tokens->token[1];
            len = strlen(name) < 0x20 ? strlen(name) : 0x20;
            strncpy(&WDF(def, char, 0x25b), name, len);
            return 0;
        }
        name = tokens->token[1];
        text = "could not find file";
        goto error;
    }
    if (!_stricmp(key, "loadout_menu_textid")) {
        def->title = MenuText("WepDes", tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "weapon_class")) {
        if (!_stricmp(tokens->token[1], "primary")) {
            WDF(def, int, 0x288) = 1;
            return 0;
        }
        if (!_stricmp(tokens->token[1], "secondary")) {
            WDF(def, int, 0x288) = 2;
            return 0;
        }
        if (!_stricmp(tokens->token[1], "grenade")) {
            WDF(def, int, 0x288) = 3;
            return 0;
        }
        if (!_stricmp(tokens->token[1], "accessory")) {
            WDF(def, int, 0x288) = 0;
            return 0;
        }
        return 0;
    }
    if (!_stricmp(key, "attachtextid")) {
        WDF(def, char *, 0x284) = MenuText("overlays", tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "loadout_selectable")) {
        WDF(def, int, 0x28c) = atoi(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "loadout_subclasses")) {
        WDF(def, int, 0x290) = atoi(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(key, "scope_max_zero")) {
        def->unknown30 = atoi(tokens->token[1]);
        def->clipsize = atoi(tokens->token[2]);
        def->rounds = atoi(tokens->token[3]);
        return 0;
    }
    if (!_stricmp(key, "scope_max_mag")) {
        def->unknown34 = atoi(tokens->token[1]);
        return 0;
    }
    return 0;
error:
    WeaponError(((WEAPONDEF *)g_WeaponParse.unknown08)->name, key, name, text);
    return 0;
}

// The frames of the animation id of obj.
static int AnimFrames(ANIMOBJ *obj, int id)
{
    ANIMSEQ *seq;

    seq = obj->anims[id];
    obj->anims[id] = seq->next;
    if (id && seq)
        return (int)((float)seq->data->frames * 62.5f / seq->data->rate + 0.5f) + 1;
    return 0;
}

// 0x4cc680: the end of a definition: its anim object, the actions of the
// modes that it does not define, their handlers and their animations, its
// powerup.
void FinishWeaponDef(WEAPONDEF *def)
{
    char name[64];
    ACTION *action;
    int i;

    if (g_WeaponParse.text[0]) {
        if (def->animobj)
            WeaponError(def->name, "animadm", 0, "Bad Parser State while initializing anim object");
        if (!LoadAnimMap(g_WeaponParse.text, 0x2a5a8ead, &def->animobj))
            WeaponError(def->name, "animadm", 0, "failed to initialiaze anim object");
    }
    if (!def->ammoper && def->ammoclass)
        def->ammoper = 1;
    for (i = 0; i < 9; i++) {
        action = def->actions[i];
        if (!action) {
            strcpy(name, def->name);
            strcat(name, "_");
            strcat(name, g_WeaponModes[i].name);
            action = FindAction(name);
            if (!action) {
                action = FreeAction();
                InitAction(action);
                strcpy(action->name, name);
            }
            def->actions[i] = action;
            WeaponError(def->name, name, 0, "generating default action");
        }
        if (!action->handler || action->handler == DefaultAction) {
            action->handler = g_WeaponModes[i].handler;
            WeaponError(def->name, action->name, 0, "assigning default fcn");
        }
        ActionCheck(action);
        if (!action->anim[0]) {
            if (action->delaystart == -1)
                action->delaystart = 0;
            if (action->delay == -1)
                action->delay = 0;
        } else if (!def->animobj) {
            if (action->delaystart == -1)
                action->delaystart = 0;
            if (action->delay == -1)
                action->delay = 0;
            WeaponError(def->name, 0, 0, "Error, need to define a anim adm");
        } else {
            action->unknown14 = AnimId(action->anim);
            if (action->unknown14 != -1) {
                if (action->delaystart == -1)
                    action->delaystart = AnimFrames(def->animobj, action->unknown14);
                if (action->delay == -1) {
                    action->delay = AnimFrames(def->animobj, action->unknown14);
                    if (action->delay > action->delaystart)
                        action->delay -= action->delaystart;
                }
                WeaponError(def->name, action->name, action->anim, "anim for action found");
            } else {
                if (action->delaystart == -1)
                    action->delaystart = 0;
                if (action->delay == -1)
                    action->delay = 0;
                WeaponError(def->name, action->name, action->anim, "could not find anim");
            }
        }
    }
    if (def->animobj)
        SetAnim(def->animobj, 1);
    MakeWeaponPowerup(def);
}

// 0x4cca10: loads a texture and its blend (blend, add, multiply and the
// same with "at").
void LoadWeaponTexture(char *name, WPNTEXTURE *tex, char *blend)
{
    int mode;

    tex->texture = LoadTexture(name, 0, 1);
    if (!tex->texture)
        return;
    mode = 0x631;
    if (blend) {
        if (!_stricmp(blend, "blend"))
            mode = 0x631;
        else if (!_stricmp(blend, "add"))
            mode = 0x632;
        else if (!_stricmp(blend, "multiply"))
            mode = 0x608;
        else if (!_stricmp(blend, "blendat"))
            mode = 0x40631;
        else if (!_stricmp(blend, "addat"))
            mode = 0x40632;
        else if (!_stricmp(blend, "multiplyat"))
            mode = 0x40638;
    }
    tex->blend = (DFINT)Ghw_CreateMaterial((GTexture *)tex->texture, mode);
}

// 0x4ccb40: the user points, the sound sets and the names of the
// definitions; the ammunition of the satchels and the claymores.
void SetupWeaponDefs(void)
{
    WEAPONDEF *def;
    MODEL *model;
    USERPOINT *p;
    ACTION *action;
    int i;
    int j;

    memset(g_PlayerState.slotammo, 0, sizeof(g_PlayerState.slotammo));
    for (i = 0; i < NUMWEAPONDEFS; i++) {
        def = &g_WeaponDefs[i];
        if (!def->name[0])
            continue;
        if (def->title && !def->title[0])
            def->title = def->name;
        model = def->model;
        def->point = 0;
        def->scopepoint = 0;
        if (model) {
            if (def->pointname[0] && (p = FindUserPoint(model, def->pointname)) != 0)
                def->point = (char)(p - model->points + 1);
            if ((p = FindUserPoint(model, "scope")) != 0)
                def->scopepoint = (char)(p - model->points + 1);
            for (j = 0; j < 9; j++) {
                action = def->actions[j];
#ifdef DFSRC_MODERN
                if (!action)    // the test before the store (RETAIL_BUGS.md)
                    continue;
#endif
                action->point = 0;
                if (action && action->userpoint[0] && (p = FindUserPoint(model, action->userpoint)) != 0)
                    action->point = (char)(p - model->points + 1);
            }
        }
        model = def->fpmodel;
        if (model) {
            for (j = 0; j < 9; j++) {
                action = def->actions[j];
#ifdef DFSRC_MODERN
                if (!action)    // the test before the store (RETAIL_BUGS.md)
                    continue;
#endif
                action->fppoint = 0;
                if (action && action->userpoint[0] && (p = FindUserPoint(model, action->userpoint)) != 0)
                    action->fppoint = (char)(p - model->points + 1);
            }
        }
        if (def->sound1name[0])
            def->sound1 = FindSoundSet(def->sound1name, g_SoundBank);
        if (def->sound2name[0])
            def->sound2 = FindSoundSet(def->sound2name, g_SoundBank);
        if (def->soundsetname[0])
            def->soundset = FindSoundSet(def->soundsetname, g_SoundBank);
    }
    g_Satchel = GetAmmoDef(FindAmmoDef("satchel"));
    g_SatchelBoom = GetAmmoDef(FindAmmoDef("satchelboom"));
    g_Claymore = GetAmmoDef(FindAmmoDef("claymore"));
    g_ClaymoreShrapnel = GetAmmoDef(FindAmmoDef("claymoreshrapnel"));
    g_ClaymoreKillZone = GetAmmoDef(FindAmmoDef("claymorekillzone"));
    g_KzOrganicBlast = GetAmmoDef(FindAmmoDef("kz_OrganicBlast"));
    g_KzMItemBlast = GetAmmoDef(FindAmmoDef("kz_MItemBlast"));
    g_KzDebrisBlast = GetAmmoDef(FindAmmoDef("kz_DebrisBlast"));
    g_KzM406HE = GetAmmoDef(FindAmmoDef("kz_M406HE"));
    g_KzBite = GetAmmoDef(FindAmmoDef("kz_Bite"));
}

// 0x4cce30: the aim angles of the definitions for the ranges 0..975 m.
void MakeDropTables(void)
{
    int i;
    int j;

    for (i = 0; i < NUMWEAPONDEFS; i++) {
        if (g_WeaponDefs[i].flags & 1) {
            for (j = 0; j < 40; j++)
                g_WeaponDefs[i].drop[j] = DropAngle(&g_WeaponDefs[i], j * 25 * 0x10000, 0);
        } else if ((g_WeaponDefs[i].flags & 2) && g_WeaponDefs[i].unknown30) {
            for (j = 0; j < 40; j++)
                g_WeaponDefs[i].drop[j] = DropAngle(&g_WeaponDefs[i], j * 25 * 0x10000, 0);
        } else
            memset(g_WeaponDefs[i].drop, 0, sizeof(g_WeaponDefs[i].drop));
    }
}

// 0x4cd030: the value of the class of ammunition name (CLASS_*), or 0.
int AmmoClass(char *name)
{
    int i;

    for (i = 0; i < 29; i++)
        if (!_stricmp(name, g_AmmoClasses[i].name))
            return g_AmmoClasses[i].value;
    return 0;
}

// 0x4cd070: the rounds of the class cls that obj carries.
int GetAmmo(int cls, OBJECT *obj)
{
    PLAYERAMMO *p;

    if (g_IsHost) {
        p = FindPlayer(obj);
        if (p)
            return p->ammo[cls];
        return g_PlayerState.ammo[cls];
    }
    return g_PlayerState.ammo[cls];
}

// 0x4cd0b0: takes n rounds of the class cls from obj; returns the rest.
int UseAmmo(int n, int cls, OBJECT *obj)
{
    PLAYERAMMO *p;
    int v;

    if (g_IsHost) {
        p = FindPlayer(obj);
        if (p) {
            v = p->ammo[cls] - n;
            if (v < 0)
                v = 0;
            p->ammo[cls] = v;
            return v;
        }
        v = g_PlayerState.ammo[cls] - n;
        if (v < 0)
            v = 0;
        g_PlayerState.ammo[cls] = v;
        return v;
    }
    v = g_PlayerState.ammo[cls] - n;
    if (v < 0)
        v = 0;
    g_PlayerState.ammo[cls] = v;
    return v;
}

// The ammunition of the class 1 (CLASS_MANA) is the short at OBJECT+0xe4.
#define OBJMANA(obj) (*(short *)((char *)(obj) + 0xe4))

// 0x4cd120: fills the clips of the weapons of obj from its ammunition; the
// weapon in the hands of the player reloads.
void ReloadWeapons(DFINT unused, WEAPON *slots, OBJECT *obj)
{
    WEAPON *w;
    int i;
    int n;
    int max;

    if (obj->attach)
        return;
    w = slots;
    for (i = 250; i; i--, w++) {
        if (!w->def || !w->def->ammoper)
            continue;
        w->next = 0;
        if (w->owner == g_PlayerState.player && (WEAPON *)OBJFIELD(g_PlayerState.player, 0xdc) == w && w->def->unknown0c != -1) {
            n = w->def->ammoslot ? GetSlotAmmo(w->def->ammoslot, obj) : w->rounds;
            if (n != -1 && n != w->def->unknown0c) {
                w->next = 4;
                w->unknown59 &= 0x7f;
            }
        }
        n = w->def->ammoslot ? GetSlotAmmo(w->def->ammoslot, obj) : w->rounds;
        if (n)
            AddAmmo(w->def->ammoper * n, w->def->ammoclass, obj);
        n = w->def->ammoper * w->def->unknown0c;
        max = AmmoCount(w->def->ammoclass, obj);
        if (n > max)
            n = max;
        TakeAmmo(n, w->def->ammoclass, obj);
        if (w->def->ammoslot) {
            n /= w->def->ammoper;
            SetSlotAmmo(w->def->ammoslot, obj, n);
        } else
            w->rounds = n / w->def->ammoper;
    }
}

// 0x4cd290: empties the clips of the weapons of obj.
void EmptyWeapons(DFINT unused, WEAPON *slots, OBJECT *obj)
{
    WEAPON *w;
    int i;
    int n;

    if (obj->attach)
        return;
    w = slots;
    for (i = 250; i; i--, w++) {
        if (!w->def || !w->def->ammoper)
            continue;
        w->next = 0;
        if (w->owner == g_PlayerState.player && (WEAPON *)OBJFIELD(g_PlayerState.player, 0xdc) == w && w->def->unknown0c != -1) {
            n = w->def->ammoslot ? GetSlotAmmo(w->def->ammoslot, obj) : w->rounds;
            if (n != -1 && n != w->def->unknown0c) {
                w->next = 4;
                w->unknown59 &= 0x7f;
            }
        }
        if (w->def->ammoslot)
            SetSlotAmmo(w->def->ammoslot, obj, 0);
        else
            w->rounds = 0;
    }
}

#pragma auto_inline(off)
// 0x4cd390
int SetWeaponAmmo(WEAPON *w, OBJECT *obj, int n)
{
    return SetAmmo(n, w->def->ammoclass, obj);
}

// 0x4cd3b0: the clips of the ammunition slot slot of obj.
int GetSlotAmmo(int slot, OBJECT *obj)
{
    PLAYERAMMO *p;

    if (slot >= 10)
        return 0;
    if (obj->attach)
        return VehicleAmmo(obj->attached, slot);
    if (obj->def->flags & 0x20)
        return VehicleAmmo(obj, slot);
    if (g_IsHost) {
        p = FindPlayer(obj);
        if (p)
            return p->slots[slot];
    }
    return g_PlayerState.slotammo[slot];
}

#pragma auto_inline(on)

// 0x4cd420
void SetSlotAmmo(int slot, OBJECT *obj, int n)
{
    PLAYERAMMO *p;

    if (slot >= 10 || obj->attach || (obj->def->flags & 0x20))
        return;
    if (g_IsHost) {
        p = FindPlayer(obj);
        if (p) {
            p->slots[slot] = n;
            return;
        }
        g_PlayerState.slotammo[slot] = n;
        return;
    }
    g_PlayerState.slotammo[slot] = n;
}

// The rounds of the class cls that obj (not 0) has. AmmoCount has it
// inline: this gives retail's push of esi after the test of obj.
inline int ObjAmmoCount(int cls, OBJECT *obj)
{
    PLAYERAMMO *p;

    if (cls == 1) {
        if (obj->attach)
            return OBJMANA(obj->attached);
        return OBJMANA(obj);
    }
    if (obj->attach)
        return VehicleAmmo(obj->attached, cls);
    if (obj->def && (obj->def->flags & 0x20))
        return VehicleAmmo(obj, cls);
    if (g_IsHost) {
        p = FindPlayer(obj);
        if (p)
            return p->ammo[cls];
    }
    return g_PlayerState.ammo[cls];
}

#pragma auto_inline(off)
// 0x4cd480: the rounds of the class cls that obj has (the class 1,
// CLASS_MANA, is OBJECT+0xe4).
int AmmoCount(int cls, OBJECT *obj)
{
    if (g_DebugFlags & 0x100)
        return g_MaxAmmo[cls];
    if (!obj)
        return 0;
    return ObjAmmoCount(cls, obj);
}

#pragma auto_inline(on)

// 0x4cd520: the rounds that w of obj has, as ammunition and in the clip.
int WeaponAmmo(WEAPON *w, OBJECT *obj, int *ammo, int *clip)
{
    int a;
    int c;
    int n;

    a = 0;
    c = 0;
    if (obj && obj->def && w && w->def) {
        a = AmmoCount(w->def->ammoclass, obj);
        c = w->def->ammoslot ? GetSlotAmmo(w->def->ammoslot, obj) : w->rounds;
    }
    n = a + c;
    if (ammo)
        *ammo = a;
    if (clip)
        *clip = c;
    return n;
}

// 0x4cd590: takes one round (or one clip) of w.
void UseRound(WEAPON *w, OBJECT *obj)
{
    PLAYERAMMO *p;
    int *n;
    int slot;

    slot = w->def->ammoslot;
    if (slot) {
        if (obj->attach) {
            VehicleUseAmmo(w->def->ammoper, obj->attached, w->def->ammoclass);
            return;
        }
        if (g_IsHost) {
            p = FindPlayer(obj);
            if (p) {
                n = &p->slots[w->def->ammoslot];
                slot = *n;
                if (slot)
                    *n = slot - 1;
                return;
            }
            slot = w->def->ammoslot;
        }
        if (g_PlayerState.slotammo[slot])
            g_PlayerState.slotammo[slot]--;
    } else if (w->rounds)
        w->rounds--;
}

#pragma auto_inline(off)
// 0x4cd620: takes n rounds of the class cls from obj (UseAmmo inlined);
// returns the rest. The body of UseAmmo is written out here: VC6 does not
// inline UseAmmo when it uses g_PlayerState.ammo (it does with a global
// array of its own).
int TakeAmmo(int n, int cls, OBJECT *obj)
{
    PLAYERAMMO *p;
    int v;

    if (cls == 1) {
        if (obj->attach) {
            return VehicleUseAmmo(n, obj->attached, 1);
        }
        v = OBJMANA(obj) - n;
        if (v < 0)
            v = 0;
        OBJMANA(obj) = v;
        return v;
    }
    if (obj->attach) {
        return VehicleUseAmmo(n, obj->attached, cls);
    }
    if (g_IsHost) {
        p = FindPlayer(obj);
        if (p) {
            v = p->ammo[cls] - n;
            if (v < 0)
                v = 0;
            p->ammo[cls] = v;
            return v;
        }
        v = g_PlayerState.ammo[cls] - n;
        if (v < 0)
            v = 0;
        g_PlayerState.ammo[cls] = v;
        return v;
    }
    v = g_PlayerState.ammo[cls] - n;
    if (v < 0)
        v = 0;
    g_PlayerState.ammo[cls] = v;
    return v;
}

// 0x4cd6e0: gives n rounds of the class cls to obj, to the maximum.
int AddAmmo(int n, int cls, OBJECT *obj)
{
    PLAYERAMMO *p;
    int v;
    int *a;

    if (cls == 1) {
        if (obj->def->flags & 0x20)
            return VehicleAddAmmo(obj, n, cls);
        v = OBJMANA(obj) + n;
        if (v > g_MaxAmmo[1])
            v = g_MaxAmmo[1];
        OBJMANA(obj) = v;
        return v;
    }
    if (obj->def->flags & 0x20)
        return VehicleAddAmmo(obj, n, cls);
    if (g_IsHost) {
        p = FindPlayer(obj);
        if (p) {
            p->ammo[cls] += n;
            if (p->ammo[cls] > g_MaxAmmo[cls])
                p->ammo[cls] = g_MaxAmmo[cls];
            return p->ammo[cls];
        }
        g_PlayerState.ammo[cls] += n;
        a = &g_PlayerState.ammo[cls];
        cls = g_MaxAmmo[cls];
        if (*a > cls)
            *a = cls;
        return *a;
    }
    g_PlayerState.ammo[cls] += n;
    a = &g_PlayerState.ammo[cls];
    cls = g_MaxAmmo[cls];
    if (*a > cls)
        *a = cls;
    return *a;
}

// 0x4cd7e0: sets the rounds of the class cls of obj to n, to the maximum.
// The count of the local player is written through the array, then through
// a pointer to the same element, and the maximum goes into cls: this gives
// retail's lea of the element and the maximum in the register of cls.
// AddAmmo (0x4cd6e0) has the same form.
int SetAmmo(int n, int cls, OBJECT *obj)
{
    PLAYERAMMO *p;
    int v;
    int *a;

    if (cls == 1) {
        if (obj->def->flags & 0x20)
            return VehicleSetAmmo(obj, n, 1);
        v = n;
        if (v > g_MaxAmmo[1])
            v = g_MaxAmmo[1];
        // Retail bug: it sets OBJECT+0xe4 to n, not to the clamped v.
#ifdef DFSRC_MODERN
        OBJMANA(obj) = v;
#else
        OBJMANA(obj) = n;
#endif
        return v;
    }
    if (obj->def->flags & 0x20)
        return VehicleSetAmmo(obj, n, cls);
    if (g_IsHost) {
        p = FindPlayer(obj);
        if (p) {
            p->ammo[cls] = n;
            if (p->ammo[cls] > g_MaxAmmo[cls])
                p->ammo[cls] = g_MaxAmmo[cls];
            return p->ammo[cls];
        }
        g_PlayerState.ammo[cls] = n;
        a = &g_PlayerState.ammo[cls];
        cls = g_MaxAmmo[cls];
        if (n > cls)
            *a = cls;
        return *a;
    }
    g_PlayerState.ammo[cls] = n;
    a = &g_PlayerState.ammo[cls];
    cls = g_MaxAmmo[cls];
    if (n > cls)
        *a = cls;
    return *a;
}

#pragma auto_inline(on)

// 0x4cd8c0: puts *v in min..max; 1 if it changed.
int ClampInt(int *v, int max, int min)
{
    int r;

    r = 0;
    if (*v > max) {
        *v = max;
        r = 1;
    }
    if (*v < min) {
        *v = min;
        r = 1;
    }
    return r;
}

// 0x4cd8f0: the aim angle (2^32 for a turn) of def for a target at range (16.16):
// the drop of a round in the time of its flight.
int DropAngle(WEAPONDEF *def, int range, int *pdrop)
{
    float speed;
    float t;
    int drop;
    int v;

    if (!def)
        return 0;
    speed = (float)g_AmmoDefs[def->item].unknown04 * (1.0f / 62);
    if (speed == 0.0f)
        return 0;
    t = (float)(unsigned int)range * (1.0f / 65536) / speed;
    drop = 0;
    v = 0;
    while (t > 0.0f) {
        t -= 1.0f;
        v += 0xa7;
        drop += v;
    }
    if (pdrop)
        *pdrop = drop;
    return (int)(atan2((double)drop, (double)range) * 683565275.57643159);
}

