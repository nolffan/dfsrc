// powerup.cpp -- the powerups: the definitions of "PowerUp Defs" (the
// powerup sections of the item file, two passes of the token parser), the
// class of the powerup objects, their pickup and their respawn.
// Reconstructed for dfsrc from dfbhd.exe (0x48b350..0x48c6b0). The name of
// the file is in its error messages (D:\NC\df4\code\powerup.cpp).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "action.h"
#include "nlib.h"
#include "game.h"
#include "world.h"

extern "C" {
void Error(char *message);                                   // 0x4c5ee0
int ParseFile(char *file, PARSEFN fn, int magic);            // 0x4c6230
extern "C++" void NullUpdate(OBJECT *obj);                                // 0x402300
WEAPON *GiveWeapon(WEAPON *slots, OBJECT *owner, char *from); // 0x4c90e0
void TakeWeapon(OBJECT *obj, OBJECT *owner);           // 0x4a6c00
void PlayerAmmoPowerup(OBJECT *obj);                         // 0x488150
void HealObject(OBJECT *obj);                             // 0x441b30
int AddTimedSound(int sound, int time);                      // 0x4be220
void PlaySound2(int sound, VECTOR *pos);                     // 0x4be910
int AddAmmo(int n, int cls, OBJECT *obj);                    // 0x4cd6e0
EFFECT *SpawnEffect(OBJECT *owner, void *params, VECTOR *pos, int effect); // 0x55c0e0
void FreeEffect(EFFECT *effect);                             // 0x55d1a0
void RemoveLight(int id);                                    // 0x50cbb0 (lights.cpp)
void FreeObject(OBJECT *obj);                                // 0x4418b0
extern "C++" void Unknown4ec190(OBJECT *obj);                             // 0x4ec190
USERPOINT *FindUserPoint(MODEL *model, char *name);          // 0x518ab0
int FindParticle(char *name);                                // 0x55cb30
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int a);          // 0x55f260
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);       // 0x560240
EFFECT *SpawnParticle(PARTICLE *particle, int flags);        // 0x55bf40

void PowerupInit(OBJECT *obj);
void SetPowerupDef(OBJDEF *def);
int LoadPowerups(char *file);
void FreePowerups(void);
void PowerupPickup(OBJECT *taker, OBJECT *obj);
void PowerupUpdate(OBJECT *obj);
int PickupAction(ACTION *action, OBJECT *obj, OBJECT *taker);
int RespawnAction(ACTION *action, OBJECT *obj, OBJECT *taker);
int ParsePowerup(TOKENS *tokens, int line);
int CountPowerups(TOKENS *tokens, int line);
void AddPowerup(POWERUPDEF *def);
void PowerupObject(OBJECT *obj);
void PowerupObjects(void);
void ShowObject(OBJECT *obj);
WEAPONDEF *FindWeaponByName(char *name);                     // 0x4cad00 (weapon.cpp)
int WeaponDefIndex(WEAPONDEF *def);                          // 0x4cad90 (weapon.cpp)
int AmmoClass(char *name);                                   // 0x4cd030 (weapon.cpp)
int PowerupReset(OBJECT *obj, int event, int arg);
}

// An action as the powerups call it (three arguments).
typedef int (*POWERUPFN)(ACTION *action, OBJECT *obj, OBJECT *taker);

extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8
extern int g_Replay;                                         // 0x9f2190
extern int g_a021a8;                                      // 0xa021a8
extern PLAYERSTATE g_PlayerState;                            // 0x96c290
extern int g_NumObjectsB;                                    // 0x70dddc
extern OBJECT *g_ObjectsB;                                   // 0x715904, the static things

// 0x96d0d4: in a game of type 6, 0 (none), 1 (the flag thing of the
// player's side) or 2 (of the other side); gameloop.cpp sets it,
// hudmisc.cpp reads it. It is before this file's .bss (0x96d0e0);
// it is put here by its address, not proven.
int g_Unknown96d0d4;                                         // 0x96d0d4
POWERUPDEF g_PowerupDef;                                     // 0x96d0e0, the powerup that is parsed
int g_PowerupLine;                                           // 0x96d198, also the action that is parsed
char *g_PowerupFile;                                         // 0x96d19c
int g_PowerupPass;                                           // 0x96d1a0
int g_PowerupLine2;                                          // 0x96d1a4
int g_PowerupInDef;                                          // 0x96d1a8
int g_PowerupInAction;                                       // 0x96d1ac
int g_NumPowerups;                                           // 0x96d1b0
int g_PowerupCount;                                          // 0x96d1b4
POWERUPDEF *g_Powerups;                                      // 0x96d1b8

// 0x48b350: the start of a powerup object (OBJDEF+0x11c): the index of
// its definition, its functions, its respawns.
void PowerupInit(OBJECT *obj)
{
    OBJDEF *def;
    POWERUPDEF *p;

    p = (POWERUPDEF *)obj->counter;
    def = obj->def;
    if (p) {
        obj->used = (unsigned int)((char *)def - (char *)g_ObjDefs) / sizeof(OBJDEF);
        obj->func224 = FIELD(def, 0x12c, OBJFN);
        obj->func22c = (OBJFN)NullUpdate;
        obj->unknown18c = -1;
        if (FIELD(p, 0xb4, unsigned int) > 0)
            obj->rank = FIELD(p, 0xb4, unsigned int) - 1;
        else
            obj->rank = -1;
    }
}

// 0x48b3d0: the class of the powerup objects.
void SetPowerupDef(OBJDEF *def)
{
    def->flags |= 3;
    FIELD(def, 0x162, short) = -1;
    FIELD(def, 0x160, short) = -1;
    FIELD(def, 0x15c, short) = 0;
    FIELD(def, 0x15e, short) = 0;
    def->category = 6;
    FIELD(def, 0x180, int) = -1;
    FIELD(def, 0x12c, OBJFN) = (OBJFN)PowerupUpdate;
    FIELD(def, 0x11c, OBJFN) = (OBJFN)PowerupInit;
    FIELD(def, 0x7b0, int) = 0;
    FIELD(def, 0x7b4, int) = 0;
}

// 0x48b430: the powerups of file: count them, then parse them.
int LoadPowerups(char *file)
{
    int r;
    int n;

    g_PowerupLine = 0;
    g_PowerupFile = file;
    g_PowerupPass = 1;
    g_PowerupLine2 = 0;
    g_PowerupCount = 0;
    if (!g_NumPowerups) {
        r = ParseFile(file, CountPowerups, 0x2a5a8ead);
        if (r)
            return r;
        n = g_NumPowerups;
        if (!g_Powerups) {
            if (n > 64) {
                n = 64;
                Error("D:\\NC\\df4\\code\\powerup.cpp Attempted to allocate too many PowerUp Defs");
            }
            g_Powerups = (POWERUPDEF *)fmem_AllocAlign(n * sizeof(POWERUPDEF), 16, 0, "PowerUp Defs", 0xbeef);
            if (!g_Powerups) {
                Error("D:\\NC\\df4\\code\\powerup.cpp Could not allocate memory for PowerUp Defs");
                g_NumPowerups = 0;
            }
        }
    }
    memset(g_Powerups, 0, g_NumPowerups * sizeof(POWERUPDEF));
    // retail keeps the dead store of the result (in the slot of file): a
    // volatile local.
    {
        volatile int r2;

        r2 = ParseFile(file, ParsePowerup, 0x2a5a8ead);
    }
    return 0;
}

// 0x48b530
void FreePowerups(void)
{
    if (g_Powerups) {
        fmem_Free(g_Powerups);
        g_Powerups = 0;
    }
    g_PowerupCount = 0;
    g_NumPowerups = 0;
}

// 0x48b560: taker touches the powerup obj.
void PowerupPickup(OBJECT *taker, OBJECT *obj)
{
    ACTION *a = (ACTION *)obj->unknown190;

    if (a)
        ((POWERUPFN)a->handler)(a, obj, taker);
}

// 0x48b580: the update of a powerup (OBJDEF+0x12c): in a network game
// it comes back after its time.
// near: retail loads obj (esi) before the jump of the test of g_Replay.
// The volatile store of -1 puts the load of the action after it, as
// retail. Tried without result: early returns, nested ifs, a copy of obj.
// Tried in the m7 round, without result: a dead use of obj before and
// after the test.
void PowerupUpdate(OBJECT *obj)
{
    ACTION *a;

    if (g_Replay && obj->rank) {
        if (obj->unknown18c > 0)
            obj->unknown18c--;
        else if (obj->unknown18c == 0) {
            FIELD(obj, 0x18c, volatile int) = -1;
            a = (ACTION *)obj->turning;
            if (a) {
                ((POWERUPFN)a->handler)(a, obj, obj);
                if (FIELD(obj, 0x19e, short))
                    ShowObject(obj);
            }
            obj->rank--;
        }
    }
}

// The user point of obj (OBJECT+0x19c, its index + 1).
#define OBJPOINT(obj) (&(obj)->model->points[FIELD(obj, 0x19c, char) - 1])

// 0x48b5f0: the pickup action of a powerup ("powerup_pickup"): taker takes
// the weapon, the health and the ammunition of obj. Then obj waits for its
// respawn, or it is removed.
// near: retail computes the user point of obj (ecx) and does not use it
// (the call of 0x55c0e0 has four arguments); our compiler removes it.
int PickupAction(ACTION *action, OBJECT *obj, OBJECT *taker)
{
    POWERUPDEF *p;
    POWERUPDEF *q;
    int health;
    int i;
    int *ammo;
    USERPOINT *point;

    p = (POWERUPDEF *)obj->counter;
    q = p;
    if (!taker || !p || !obj || obj->unknown18c > 0)
        return 0;
    if (p->weapon != -1 && p->weapon) {
        obj->weapondef = p->weapon;
        if (g_PlayerState.player == taker)
            GiveWeapon(g_PlayerState.weapons, taker, (char *)obj);
        if (g_Replay)
            TakeWeapon(taker, obj);
    }
    if (p->unknown38 == 1)
        PlayerAmmoPowerup(taker);
    if (p->health == -1) {
        health = taker->health;
        HealObject(taker);
        if (health == taker->health) {
            if (taker == g_PlayerState.player && AddTimedSound(g_a021a8, 0xba))
                PlaySound2(g_a021a8, &g_PlayerState.player->pos);
            return 0;
        }
    } else if (p->health > 0) {
        health = taker->health;
        HealObject(taker);
        if (health < taker->health)
            taker->health = health + (short)p->health;
        else {
            if (taker == g_PlayerState.player && AddTimedSound(g_a021a8, 0xba))
                PlaySound2(g_a021a8, &g_PlayerState.player->pos);
            return 0;
        }
    }
    if (FIELD(taker, 0xe4, short) >= 0) {
        if (p->mana == -1) {
            FIELD(taker, 0xe4, short) = 0;
            AddAmmo(0x7fff, 1, taker);
        } else
            AddAmmo(p->mana, 1, taker);
    }
    ammo = p->ammo;
    for (i = 3; i < 30; i++, ammo++) {
        if (*ammo == -1)
            AddAmmo(0x7fff, i, taker);
        else if (*ammo)
            AddAmmo(*ammo, i, taker);
    }
    SoundSetAction(action, (WEAPON *)obj, taker, &taker->pos);
    if (action->particle) {
        if (obj->model && FIELD(obj, 0x19c, char))
            point = OBJPOINT(obj);
        SpawnEffect(0, 0, &taker->pos, action->particle);
    }
    if (q->respawntime && obj->rank) {
        obj->unknown18c = q->respawntime * 62;
        obj->model = 0;
        if (obj->effect) {
            FreeEffect(obj->effect);
            obj->effect = 0;
        }
        if (FIELD(obj, 0x158, unsigned short))
            RemoveLight(FIELD(obj, 0x158, unsigned short));
        return 0;
    }
    FreeObject(obj);
    return 0;
}

// 0x48b890: the respawn action of a powerup ("powerup_respawn").
// near: the unused user point, as in PickupAction.
// Tried in the m7 round, without result: a dead use of point (before and
// after the call), an inline function with a point argument, an empty if
// (point).
int RespawnAction(ACTION *action, OBJECT *obj, OBJECT *taker)
{
    USERPOINT *point;

    obj->model = obj->def->model;
    SoundSetAction(action, (WEAPON *)obj, taker, &taker->pos);
    if (action->particle) {
        if (obj->model && FIELD(obj, 0x19c, char))
            point = OBJPOINT(obj);
        SpawnEffect(0, 0, &taker->pos, action->particle);
    }
    if (obj->used && obj->model && FIELD(obj->model, 0xb8, int))
        Unknown4ec190(obj);
    return 0;
}

// An error of the item file in the second pass: the file, the line and the
// powerup, the token where it is, its parameter and the text.
inline void PowerupError(char *where, char *param, char *text)
{
    char buf[256];

    if (!g_PowerupPass)
        return;
    sprintf(buf, "%s(%i): %s", g_PowerupFile, g_PowerupLine2, g_PowerupDef.name);
    if (where) {
        strcat(buf, " at ");
        strcat(buf, where);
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

// 0x48b920: the second pass over the item file: a "powerup" section (its
// name), its tokens ("action" pickup or respawn: an action that the
// action parser reads up to its "end"; respawn_time, max_respawns, hp,
// mana, weapon (a name or all), allammo, ammo <class> <n>) and its "end",
// which adds it (AddPowerup).
// near: registers and the order of some blocks.
int ParsePowerup(TOKENS *tokens, int line)
{
    char *word;
    char *param;
    WEAPONDEF *w;
    int cls;

    if (!tokens)
        return 0;
    word = tokens->token[0];
    g_PowerupLine2 = line;
    if (!_stricmp(word, "powerup")) {
        if (!g_PowerupInDef) {
            strncpy(g_PowerupDef.name, tokens->token[1], 0x10);
            g_PowerupInDef = 1;
            return 0;
        }
        PowerupError("powerup", 0, "definition missing end");
        return 0;
    }
    if (!_stricmp(word, "end")) {
        if (!g_PowerupInAction) {
            if (g_PowerupInDef) {
                PowerupError(0, 0, "loaded");
                AddPowerup(&g_PowerupDef);
                memset(&g_PowerupDef, 0, sizeof(g_PowerupDef));
                g_PowerupInDef = 0;
                return 0;
            }
        } else if (g_PowerupInDef) {
            PowerupError(((ACTION *)g_PowerupLine)->name, 0, "loaded action");
            ParseAction(tokens, line, (char *)&g_PowerupDef);
            g_PowerupInAction = 0;
            return 0;
        }
        PowerupError("end", 0, "definition missing start");
        return 0;
    }
    if (!g_PowerupInDef)
        return 0;
    if (g_PowerupInAction) {
        ParseAction(tokens, line, (char *)&g_PowerupDef);
        return 0;
    }
    if (!_stricmp(word, "action")) {
        param = tokens->token[1];
        if (_stricmp(param, "pickup") && _stricmp(param, "respawn")) {
            PowerupError("action", param, "Invalid for powerup");
            return 0;
        }
        g_PowerupInAction = 1;
        ParseAction(tokens, line, (char *)&g_PowerupDef);
        g_PowerupLine = (int)CurrentAction();
        if (!_stricmp(param, "pickup"))
            g_PowerupDef.pickup = CurrentAction();
        else
            g_PowerupDef.respawn = CurrentAction();
        return 0;
    }
    if (!_stricmp(word, "respawn_time")) {
        g_PowerupDef.respawntime = atoi(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(word, "max_respawns")) {
        FIELD(&g_PowerupDef, 0xb4, int) = atoi(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(word, "hp")) {
        g_PowerupDef.health = atoi(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(word, "mana")) {
        g_PowerupDef.mana = atoi(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(word, "weapon")) {
        w = FindWeaponByName(tokens->token[1]);
        if (w) {
            g_PowerupDef.weapon = WeaponDefIndex(w);
            return 0;
        }
        if (!_stricmp(tokens->token[1], "all")) {
            g_PowerupDef.weapon = -1;
            return 0;
        }
        PowerupError(word, tokens->token[1], "Weapon not found");
        return 0;
    }
    if (!_stricmp(word, "allammo")) {
        g_PowerupDef.unknown38 = 1;
        return 0;
    }
    if (!_stricmp(word, "ammo")) {
        cls = AmmoClass(tokens->token[1]);
        if (cls) {
            g_PowerupDef.ammo[cls - 3] = atoi(tokens->token[2]);
            return 0;
        }
        PowerupError(word, tokens->token[1], "ammo class error");
        return 0;
    }
    PowerupError(word, 0, "unrecognized token");
    return 0;
}

// 0x48c570: the first pass over the item file: count the powerups.
int CountPowerups(TOKENS *tokens, int line)
{
    char *word;

    if (tokens) {
        word = tokens->token[0];
        g_PowerupLine2 = line;
        if (!_stricmp(word, "powerup"))
            g_NumPowerups++;
    }
    return 0;
}

// 0x48c5b0: the end of a parsed powerup: its default actions, then the
// copy into the table.
// Retail bug: the test is <=, thus one definition more than the count
// of the first pass is written after the end of the table.
void AddPowerup(POWERUPDEF *def)
{
    POWERUPDEF *p;
    ACTION *a;

    if (g_PowerupCount <= g_NumPowerups) {
        p = &g_Powerups[g_PowerupCount++];
        if (!def->pickup) {
            a = FindAction("powerup_pickup");
            if (!a) {
                a = FreeAction();
                InitAction(a);
                strcpy(a->name, "powerup_pickup");
                a->handler = (ACTIONHANDLER)PickupAction;
            }
            def->pickup = a;
        }
        if (!def->respawn) {
            a = FindAction("powerup_respawn");
            if (!a) {
                a = FreeAction();
                InitAction(a);
                strcpy(a->name, "powerup_respawn");
                a->handler = (ACTIONHANDLER)RespawnAction;
            }
            def->respawn = a;
        }
        *p = *def;
    }
}

// The definition of the powerup name (inlined).
static POWERUPDEF *FindPowerup(char *name)
{
    int i;

    for (i = 0; i < g_NumPowerups; i++) {
        if (!_stricmp(g_Powerups[i].name, name))
            return &g_Powerups[i];
    }
    return 0;
}

// 0x48c6b0: an object of the map that is a powerup: its definition by the
// name of its type (OBJDEF+0x790), its actions, the user point "EFFECT"
// and its particle. Without a definition, it is removed.
// The store of -1 to unknown18c is volatile: retail does it before the
// load of the model.
void PowerupObject(OBJECT *obj)
{
    OBJDEF *def;
    char *name;
    POWERUPDEF *p;
    MODEL *model;
    USERPOINT *point;

    def = obj->def;
    name = (char *)def + 0x790;
    p = FindPowerup(name);
    if (p) {
        obj->func224 = (OBJFN)PowerupUpdate;
        obj->counter = (int)p;
        obj->unknown190 = (int)p->pickup;
        obj->turning = (int)p->respawn;
        if (FIELD(p, 0xb4, unsigned int) > 0)
            obj->rank = FIELD(p, 0xb4, unsigned int) - 1;
        else
            obj->rank = -1;
        FIELD(obj, 0x18c, volatile int) = -1;
        model = obj->model;
        point = 0;
        if (model && (point = FindUserPoint(model, "EFFECT")) != 0)
            FIELD(obj, 0x19c, char) = (char)(point - model->points) + 1;
        else
            FIELD(obj, 0x19c, char) = 0;
        if (((char *)def + 0x294)[0]) {
            FIELD(obj, 0x19e, unsigned short) = FindParticle((char *)def + 0x294);
            if (model)
                point = FindUserPoint(model, (char *)def + 0x2b4);
            if (point)
                FIELD(obj, 0x19d, char) = (char)(point - model->points) + 1;
            else
                FIELD(obj, 0x19d, char) = 0;
            ShowObject(obj);
        } else
            obj->effect = 0;
        return;
    }
    FreeObject(obj);
}

// 0x48c850: the powerups among the static things of the map.
void PowerupObjects(void)
{
    int i;

    for (i = 0; i < g_NumObjectsB; i++) {
        if (g_ObjectsB[i].used && (g_ObjectsB[i].def->flags & 2))
            PowerupObject(&g_ObjectsB[i]);
    }
}

// 0x48c8a0: the particle of a powerup at its user point (OBJECT+0x19d),
// or its effect at its position.
void ShowObject(OBJECT *obj)
{
    USERPOINT *point;
    PARTICLE particle;
    VECTOR v;

    MODEL *model;

    model = obj->model;
    if (obj->effect)
        return;
    if (model && FIELD(obj, 0x19d, char)) {
        point = &model->points[FIELD(obj, 0x19d, char) - 1];
        memset(&particle, 0, sizeof(particle));
        particle.particle = FIELD(obj, 0x19e, unsigned short);
        if (!(obj->flags & 0x80000)) {
            if (obj->unknown12c)
                PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
            else if (obj->def && obj->def->unknown184)
                PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
            else
                PlaceMatrix(OBJMATRIX(obj), &obj->place);
        }
        v.x = FIELD(point, 0x00, int);
        v.y = FIELD(point, 0x04, int);
        v.z = FIELD(point, 0x08, int);
        TransformPoint(OBJMATRIX(obj), &v, &particle.pos);
        v.x = FIELD(point, 0x0c, int);
        v.y = FIELD(point, 0x10, int);
        v.z = FIELD(point, 0x14, int);
        TransformDir(OBJMATRIX(obj), &v, &particle.dir);
        particle.type = 2;
        particle.target = obj;
        obj->effect = SpawnParticle(&particle, 0);
    } else
        obj->effect = SpawnEffect(obj, 0, &obj->pos, FIELD(obj, 0x19e, unsigned short));
}

// 0x48c9f0: the start of a powerup again (event 0), with its time and
// its respawns.
int PowerupReset(OBJECT *obj, int event, int arg)
{
    int rank;
    int time;

    if (!arg) {
        rank = obj->rank;
        time = obj->unknown18c;
        PowerupObject(obj);
        obj->unknown18c = time;
        obj->rank = rank;
        if (time > 0)
            obj->model = 0;
    }
    return 0;
}
