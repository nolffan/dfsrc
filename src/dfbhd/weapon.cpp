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
// Todo: the functions 0x4c9160..0x4ca7c0 (the slots and the action
// handlers) and the parser ParseWeapon 0x4cb040.

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "object.h"
#include "action.h"
#include "game.h"
#include "ammodef.h"

extern "C" {
void Error(char *message);                                   // 0x4c5ee0
unsigned int Crc32(char *p, int n);                          // 0x4c6010
int FindObjDef(int id);                                      // 0x466cc0
OBJDEF *NewObjDef(void);                                     // 0x466e10
void SetPowerupDef(OBJDEF *def);                             // 0x48b3d0
void FreeModel(void *model, int all);                        // 0x414b80
int LoadAnimMap(char *name, int magic, ANIMOBJ **obj);       // 0x413260
int AnimId(char *name);                                      // 0x4114f0
int ActionCheck(ACTION *action);                             // 0x44dbe0 (return 0)
void *LoadTexture(char *name, int a, int b);                 // 0x4f9f30
PLAYERAMMO *PlayerAmmo(OBJECT *obj);                         // 0x4b1650
int VehicleAmmo(OBJECT *obj, int cls);                       // 0x4d47d0
void VehicleUseAmmo(int n, OBJECT *obj, int cls);            // 0x4d47e0
int VehicleAddAmmo(OBJECT *obj, int n, int cls);             // 0x4d4810
int VehicleSetAmmo(OBJECT *obj, int n, int cls);             // 0x4d4850
USERPOINT *FindUserPoint(MODEL *model, char *name);          // 0x518ab0
int FindSoundSet(char *name, void *sets);                    // 0x562a40
int TextureBlend(void *texture, int mode);                   // 0x5a9ad0
void PrecacheSoundSet(int soundset, void *bank);             // 0x563140
void PrecacheModel(MODEL *model, int all);                   // 0x5382e0 (empty)
void ParseFile(char *file, PARSEFN fn, int magic);           // 0x4c6230
int ParseWeapon(TOKENS *tokens, int line);                         // 0x4cb040

void MakeWeaponPowerup(WEAPONDEF *def);
int WeaponCount(void);
unsigned int WeaponDefCrc(int i);
void InitWeaponDefs(void);
void FreeWeaponModels(void);
WEAPONDEF *WeaponDef(int i);
WEAPONDEF *FindWeaponDef(int id);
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
void UseAmmo(int n, int cls, OBJECT *obj);
void ReloadWeapons(int unused, WEAPON *slots, OBJECT *obj);
void EmptyWeapons(int unused, WEAPON *slots, OBJECT *obj);
int SetWeaponAmmo(WEAPON *w, OBJECT *obj, int n);
int GetSlotAmmo(int slot, OBJECT *obj);
void SetSlotAmmo(int slot, OBJECT *obj, int n);
int AmmoCount(int cls, OBJECT *obj);
int WeaponAmmo(WEAPON *w, OBJECT *obj, int *ammo, int *clip);
void UseRound(WEAPON *w, OBJECT *obj);
void TakeAmmo(int n, int cls, OBJECT *obj);
int AddAmmo(int n, int cls, OBJECT *obj);
int SetAmmo(int n, int cls, OBJECT *obj);
int ClampInt(int *v, int max, int min);
int DropAngle(WEAPONDEF *def, int range, int *drop);
}

extern int g_GameFlags;                                      // 0x9f3718 (0x100: the rounds do not run out)
int g_MaxAmmo[30];                                           // 0xa11494, by class

extern int g_Replay;                                         // 0x9f2190
extern OBJECT *g_Player;                                     // 0x96c290
extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8
extern int g_Ammo[30];                                       // 0x96c2b0, by class


extern int g_SlotAmmo[10];                                   // 0x96c328, by slot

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

extern WEAPONDEF g_WeaponDefs[NUMWEAPONDEFS];                // 0xa05360
int g_WeaponsLoaded;                                         // 0xa11510
// The state of the parser of weapon.def.
struct WEAPONPARSE {
    int unknown00;                              // 0xa11518
    int unknown04;                              // 0xa1151c
    int unknown08;                              // 0xa11520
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
void Unknown45f9c0(int what, int time, int arg, int a, int b);  // 0x45f9c0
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

extern unsigned short g_9d7a7c;                              // 0x9d7a7c

// The handler of an action as UpdateWeapon calls it (three arguments).
typedef int (*WPNHANDLER)(ACTION *action, WEAPON *w, OBJECT *owner);

extern int g_NumObjects;                                     // 0x683f10
extern OBJECT *g_Objects;                                    // 0x715900
extern int g_Time;                                           // 0x9f374c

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

WPNNAME g_WeaponFlags[15] = {                // 0x6425a4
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
        g_9d7a7c = 0xffff;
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
        g_9d7a7c = 0xffff;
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

// 0x4c90e0: the weapon of the definition that from names (its int at
// +0x178) in slots, started for owner if it is new. The place 0 of the
// slots gives from itself.
// near: retail loads from again from its stack slot and pushes esi later.
WEAPON *GiveWeapon(WEAPON *slots, OBJECT *owner, char *from)
{
    WEAPONDEF *def;
    WEAPON *w;
    int n;

    def = WeaponDef(*(int *)(from + 0x178));
    if (!def)
        return 0;
    n = def->slot * 25 + def->index;
    w = n ? &slots[n] : (WEAPON *)from;
    if (!w->def)
        SetWeapon(w, def, owner);
    return w;
}

// The item definition with the id id.
static OBJDEF *ObjDefById(int id)
{
    int i;

    i = FindObjDef(id);
    return i ? &g_ObjDefs[i] : 0;
}

// 0x4ca7c0: makes the item definition of the powerup of def
// ("<name>-pwrup") with an item id that is free. Retail does not inline
// it into FinishWeaponDef.
// near: retail computes &def->name again for the strcpy and keeps the
// pointer of the item in a stack slot.
#pragma auto_inline(off)
void MakeWeaponPowerup(WEAPONDEF *def)
{
    char text[260];
    OBJDEF *item;
    int id;

    if (g_WeaponsLoaded)
        return;
    id = g_NextItemId + WeaponDefIndex(def);
    if (id > 9999) {
        Error("weapon2: error, exceeded allocated item.def range for weapons");
        return;
    }
    do {
        item = ObjDefById(id);
        if (!item)
            break;
        sprintf(text, "weapon2: %s unable to assign type_id %i, item %s was there, trying higher",
            def->name, id, item->unknown00);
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
        memset(def->unknown14, 0, sizeof(def->unknown14));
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

// 0x4cab60: frees the models of the weapon definitions.
void FreeWeaponModels(void)
{
    int i;
    WEAPONDEF *def;

    def = g_WeaponDefs;
    for (i = NUMWEAPONDEFS; i; i--, def++)
        if (def->animobj)
            FreeModel(def->animobj, 1);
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
WEAPONDEF *FindWeaponDef(int id)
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
                PrecacheSoundSet(action->soundset, g_SoundBank);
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
        FreeModel(def->animobj, 1);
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
    tex->blend = TextureBlend(tex->texture, mode);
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

    memset(g_SlotAmmo, 0, sizeof(g_SlotAmmo));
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
                action->point = 0;
                if (action && action->userpoint[0] && (p = FindUserPoint(model, action->userpoint)) != 0)
                    action->point = (char)(p - model->points + 1);
            }
        }
        model = def->fpmodel;
        if (model) {
            for (j = 0; j < 9; j++) {
                action = def->actions[j];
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
// near: the order of the lea of the definition and the store of range.
void MakeDropTables(void)
{
    int i;
    int j;

    for (i = 0; i < NUMWEAPONDEFS; i++) {
        if (g_WeaponDefs[i].flags & 1) {
            int range;
            for (j = 0, range = 0; range < 1000 * 0x10000; j++, range += 25 * 0x10000)
                g_WeaponDefs[i].drop[j] = DropAngle(&g_WeaponDefs[i], range, 0);
        } else if ((g_WeaponDefs[i].flags & 2) && g_WeaponDefs[i].unknown30) {
            int range;
            for (j = 0, range = 0; range < 1000 * 0x10000; j++, range += 25 * 0x10000)
                g_WeaponDefs[i].drop[j] = DropAngle(&g_WeaponDefs[i], range, 0);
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

    if (g_Replay) {
        p = PlayerAmmo(obj);
        if (p)
            return p->ammo[cls];
        return g_Ammo[cls];
    }
    return g_Ammo[cls];
}

// 0x4cd0b0: takes n rounds of the class cls from obj.
// near: retail keeps p in ecx and the count in eax.
void UseAmmo(int n, int cls, OBJECT *obj)
{
    PLAYERAMMO *p;
    int v;

    if (g_Replay) {
        p = PlayerAmmo(obj);
        if (p) {
            v = p->ammo[cls] - n;
            if (v < 0)
                v = 0;
            p->ammo[cls] = v;
            return;
        }
        v = g_Ammo[cls] - n;
        if (v < 0)
            v = 0;
        g_Ammo[cls] = v;
        return;
    }
    v = g_Ammo[cls] - n;
    if (v < 0)
        v = 0;
    g_Ammo[cls] = v;
}

// The ammunition of the class 1 (CLASS_MANA) is the short at OBJECT+0xe4.
#define OBJMANA(obj) (*(short *)((char *)(obj) + 0xe4))

// 0x4cd120: fills the clips of the weapons of obj from its ammunition; the
// weapon in the hands of the player reloads.
void ReloadWeapons(int unused, WEAPON *slots, OBJECT *obj)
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
        if (w->owner == g_Player && (WEAPON *)OBJFIELD(g_Player, 0xdc) == w && w->def->unknown0c != -1) {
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
void EmptyWeapons(int unused, WEAPON *slots, OBJECT *obj)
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
        if (w->owner == g_Player && (WEAPON *)OBJFIELD(g_Player, 0xdc) == w && w->def->unknown0c != -1) {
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
    if (g_Replay) {
        p = PlayerAmmo(obj);
        if (p)
            return p->slots[slot];
    }
    return g_SlotAmmo[slot];
}

#pragma auto_inline(on)

// 0x4cd420
void SetSlotAmmo(int slot, OBJECT *obj, int n)
{
    PLAYERAMMO *p;

    if (slot >= 10 || obj->attach || (obj->def->flags & 0x20))
        return;
    if (g_Replay) {
        p = PlayerAmmo(obj);
        if (p) {
            p->slots[slot] = n;
            return;
        }
        g_SlotAmmo[slot] = n;
        return;
    }
    g_SlotAmmo[slot] = n;
}

#pragma auto_inline(off)
// 0x4cd480: the rounds of the class cls that obj has (the class 1,
// CLASS_MANA, is OBJECT+0xe4).
// near: retail pushes esi after the test of obj (shrink-wrapping).
int AmmoCount(int cls, OBJECT *obj)
{
    PLAYERAMMO *p;

    if (g_GameFlags & 0x100)
        return g_MaxAmmo[cls];
    if (!obj)
        return 0;
    if (cls == 1) {
        if (obj->attach)
            return OBJMANA(obj->attached);
        return OBJMANA(obj);
    }
    if (obj->attach)
        return VehicleAmmo(obj->attached, cls);
    if (obj->def && (obj->def->flags & 0x20))
        return VehicleAmmo(obj, cls);
    if (g_Replay) {
        p = PlayerAmmo(obj);
        if (p)
            return p->ammo[cls];
    }
    return g_Ammo[cls];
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

    if (w->def->ammoslot) {
        if (obj->attach) {
            VehicleUseAmmo(w->def->ammoper, obj->attached, w->def->ammoclass);
            return;
        }
        if (g_Replay) {
            p = PlayerAmmo(obj);
            if (p) {
                n = &p->slots[w->def->ammoslot];
                if (*n)
                    (*n)--;
                return;
            }
        }
        if (g_SlotAmmo[w->def->ammoslot])
            g_SlotAmmo[w->def->ammoslot]--;
    } else if (w->rounds)
        w->rounds--;
}

#pragma auto_inline(off)
// 0x4cd620: takes n rounds of the class cls from obj (UseAmmo inlined).
// near: as UseAmmo.
void TakeAmmo(int n, int cls, OBJECT *obj)
{
    int v;

    if (cls == 1) {
        if (obj->attach) {
            VehicleUseAmmo(n, obj->attached, 1);
            return;
        }
        v = OBJMANA(obj) - n;
        if (v < 0)
            v = 0;
        OBJMANA(obj) = v;
        return;
    }
    if (obj->attach) {
        VehicleUseAmmo(n, obj->attached, cls);
        return;
    }
    UseAmmo(n, cls, obj);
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
    if (g_Replay) {
        p = PlayerAmmo(obj);
        if (p) {
            p->ammo[cls] += n;
            if (p->ammo[cls] > g_MaxAmmo[cls])
                p->ammo[cls] = g_MaxAmmo[cls];
            return p->ammo[cls];
        }
        a = &g_Ammo[cls];
        *a += n;
        if (*a > g_MaxAmmo[cls])
            *a = g_MaxAmmo[cls];
        return *a;
    }
    a = &g_Ammo[cls];
    *a += n;
    if (*a > g_MaxAmmo[cls])
        *a = g_MaxAmmo[cls];
    return *a;
}

// 0x4cd7e0: sets the rounds of the class cls of obj to n, to the maximum.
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
        OBJMANA(obj) = n;
        return v;
    }
    if (obj->def->flags & 0x20)
        return VehicleSetAmmo(obj, n, cls);
    if (g_Replay) {
        p = PlayerAmmo(obj);
        if (p) {
            p->ammo[cls] = n;
            if (p->ammo[cls] > g_MaxAmmo[cls])
                p->ammo[cls] = g_MaxAmmo[cls];
            return p->ammo[cls];
        }
        a = &g_Ammo[cls];
        *a = n;
        if (*a > g_MaxAmmo[cls])
            *a = g_MaxAmmo[cls];
        return *a;
    }
    a = &g_Ammo[cls];
    *a = n;
    if (*a > g_MaxAmmo[cls])
        *a = g_MaxAmmo[cls];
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

