// waypoint.cpp -- the views of the scopes of the weapons (VIEWSTATE, two of
// them), the change of the weapon of the player, the waypoints that the
// players send and the cameras.
// Reconstructed for dfsrc from dfbhd.exe (0x487190..0x4884f0). The name of
// the file is ours.

#include "dfint.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "action.h"
#include "world.h"
#include "playertail.h"
#include "session.h"

// 0x487190, 0x4871a0: two empty initialisers (todo: their objects).

// 0x4871b0, 0x487210: the initialisers of the two views.
VIEWSTATE g_View;                                            // 0x96b618
VIEWSTATE g_View2;                                           // 0x96c230

extern "C" {
void SelectWeapon(WEAPON *w);                                // 0x487270
int IsThirdPerson(void);                                     // 0x52ce00
void PlayMenuSound(DFINT sound);                                  // 0x4be3a0
int DropAngle(WEAPONDEF *def, int range, int *pdrop);        // 0x4cd8f0
void VehicleEye(PLACE *out, int a, MATRIX *m, OBJECT *vehicle, void *cam, DFINT b); // 0x4d3f30

void EmptyWeapons(DFINT unused, WEAPON *slots, OBJECT *obj);   // 0x4cd290
void SlotsAmmo(WEAPON *slots, int *ammo, int mode);          // 0x4c94b0
void ReloadWeapons(DFINT unused, WEAPON *slots, OBJECT *obj);  // 0x4cd120
char *FindPlayer(OBJECT *obj);                               // 0x4b1650
void PlayerAmmoPowerup(OBJECT *obj);
void ChangeRange(int delta);
void CycleWeapon(int dir);
int ClampZoom(void);
void EyePlace(PLACE *out, OBJECT *obj, char *cam);
int Holster(WEAPON *w);                                      // 0x4c8f60 (weapon.cpp)
void Unholster(WEAPON *w);                                   // 0x4c8fb0 (weapon.cpp)
void LowerWeapon(int raise);                                 // 0x48b090 (player.cpp)
void ResetWeaponSway(void);                                  // 0x4892f0 (player.cpp)
void CycleCamera(int dir);
int CameraView(OBJECT *obj, MATRIX *out);
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int scale);      // 0x55f260
void MatrixToPlace(MATRIX *dst, MATRIX *src);                   // 0x55e450
extern "C++" void PartPointMatrix(MATRIX *out, MATRIX *m, OBJECT *obj, struct PARTPOINT *pt, struct GMODELINST *inst); // 0x4ebfe0
void Unknown480460(char *a, OBJECT *obj);                    // 0x480460 (bms.cpp)
OBJECT *AddWaypoint(int x, int y, char *name, OBJECT *owner);
int FindObjDef(int id);                                      // 0x466cc0 (itemdefs.cpp)
int GroundHeight(int x, int y);                              // 0x5409a0
void TouchObject(OBJECT *obj);                               // 0x441a80 (dlgitems.cpp)
void UntouchObject(OBJECT *obj);                             // 0x441ab0 (dlgitems.cpp)
void Report(char *text, int color, int time);                // 0x462eb0
void Unknown487650(void);

void GetTrigValues4458f0(int *a, int *b);                    // 0x4458f0 (trigger.h)
void PlayRadio(DFINT sound, VECTOR *pos);                      // 0x4be4d0 (dbf.cpp: a SOUNDFILE *)
}
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8 (itemdefs.cpp)
extern OBJECT *g_ObjectsEnd;                                 // 0x715910 (items.cpp), 128 waypoints
extern int g_7fab10;                                         // 0x7fab10
extern int g_GameType;                                       // 0x9f21a4
extern OBJECT *g_LastCamera;                                 // 0x96d0d8
#include "hudblock.h"

extern PLAYERSTATE g_PlayerState;                             // 0x96c290

extern int g_Multiplayer;                                    // 0x9f2188
extern int g_IsHost;                                         // 0x9f2190
extern DFINT g_RangeSound;                                     // 0xa02024
extern int g_9f2194;                                         // 0x9f2194
extern int g_9f3710;                                         // 0x9f3710 (gameloop.cpp)
extern int g_Unknown9f3730;                                  // 0x9f3730 (gameloop.cpp), a count of frames
struct GAMESTATS;
extern "C++" GAMESTATS g_Stats;
#define g_9eaaa8 (*(int *)((char *)&g_Stats + 0x78)) // g_Stats+0x78; 0x9eaaa8
// g_96c768: a field of g_PlayerState (player.h)
extern DFINT g_Snd_OCV_PASSWAYPNT;                             // 0xa0206c (dbf.cpp)
// The functions that run when the views stop (after the views).
extern void (*g_ViewDone)(void);                             // 0x96b670 (not defined yet)
extern void (*g_View2Done)(void);                            // 0x96c288 (not defined yet)

// The fields of g_PlayerState in its gap 0x96c418..0x96c42c (player.h
// does not name them: their names change DrawTeamLine 0x51a010).
#define PS_UNKNOWN188 FIELD(&g_PlayerState, 0x188, unsigned int) // 0x96c418, an angle within 45 degrees
#define PS_UNKNOWN190 FIELD(&g_PlayerState, 0x190, int)          // 0x96c420, counts down by 2
#define PS_UNKNOWN194 FIELD(&g_PlayerState, 0x194, int)          // 0x96c424, counts down by 2
#define PS_UNKNOWN198 FIELD(&g_PlayerState, 0x198, int)          // 0x96c428, counts down by 4

// A kick of the view goes back to 0 by 0x80 each frame.
#define RECOILBACK(v) \
    if (v) { \
        if ((v) > 0) { \
            (v) -= 0x80; \
            if ((v) < 0) \
                (v) = 0; \
        } else { \
            (v) += 0x80; \
            if ((v) > 0) \
                (v) = 0; \
        } \
    }

// The weapon in the hands of an object.
#define CURWEAPON(obj) FIELD(obj, 0xdc, WEAPON *)

// The matrix of an object (OBJECT+0x88).
#define OBJMATRIX(obj) ((MATRIX *)((char *)(obj) + 0x88))

// 0x487270: the player changes to the weapon w (its zoom within 2 and
// WEAPONDEF+0x34): the weapon in his hands goes away (or comes out again
// when w is of the same slot). The view of a scope starts again.
void SelectWeapon(WEAPON *w)
{
    WEAPONDEF *def;
    WEAPON *cur;
    int max;

    if (!w || !(def = w->def) || !CURWEAPON(g_PlayerState.player)
        || !CURWEAPON(g_PlayerState.player)->def)
        return;
    if ((def->flags & 1) && (max = def->unknown34) != 0) {
        if (w->unknown10 < 2)
            w->unknown10 = 2;
        else if (w->unknown10 > max)
            w->unknown10 = max;
    }
    g_PlayerState.next = w;
    cur = CURWEAPON(g_PlayerState.player);
    if (cur->def->slot == w->def->slot) {
        if (!g_View2.moving)
            Unholster(cur);
    } else if (Holster(cur) && CURWEAPON(g_PlayerState.player)->next == 7 && !g_7fab10)
        LowerWeapon(0);
    g_PlayerState.weaponview.x = 0;
    g_PlayerState.weaponview.y = 0;
    g_PlayerState.weaponview.z = 0;
    ResetWeaponSway();
    if (w->def->flags & 3) {
        g_View.weapon = w;
        if (g_PlayerState.unknown150) {
            g_View.zoom = 1;
            g_View.Move(1, (VECTOR *)((char *)w->def + 0x7c), (PLACE *)((char *)w->def + 0x94));
            g_View.start = 0;
        }
    } else
        g_View.weapon = w->def->slot == 2 ? w : 0;
}

// 0x4873a0: a waypoint (the object 0x17c9) at x, y with name, from owner;
// it takes the place of the waypoint of owner of the same place and name.
// A waypoint of another player is told.
OBJECT *AddWaypoint(int x, int y, char *name, OBJECT *owner)
{
    char text[128];
    OBJECT wp;
    OBJECT *o;
    int i;

    memset(&wp, 0, sizeof(wp));
    wp.used = FindObjDef(0x17c9);
    wp.def = &g_ObjDefs[wp.used];
    wp.pos.x = x;
    wp.pos.y = y;
    wp.pos.z = GroundHeight(x, y);
    if (name)
        strcpy(&FIELD(&wp, 0xc8, char), name);
    else
        strcpy(&FIELD(&wp, 0xc8, char), "Unknown");
    wp.unknown134 = (DFINT)owner;
    FIELD(&wp, 0xe6, short) = 3;
    wp.side = 0;
    TouchObject(&wp);
    for (i = 0; i < 128; i++) {
        if (g_ObjectsEnd[i].used && g_ObjectsEnd[i].unknown134 == (int)owner
            && g_ObjectsEnd[i].pos.x == x && g_ObjectsEnd[i].pos.y == y
            && !_stricmp(&FIELD(&g_ObjectsEnd[i], 0xc8, char), name)) {
            UntouchObject(&g_ObjectsEnd[i]);
            memset(&g_ObjectsEnd[i], 0, sizeof(OBJECT));
        }
    }
    o = 0;
    for (i = 0; i < 128; i++) {
        if (!g_ObjectsEnd[i].used) {
            g_ObjectsEnd[i] = wp;
            o = &g_ObjectsEnd[i];
            break;
        }
    }
    if (o && owner != g_PlayerState.player) {
        sprintf(text, "Waypoint \"%s\" received from %s.", name, &FIELD(owner, 0xc8, char));
        Report(text, -1, 0x3a2);
    }
    return o;
}

// 0x487570: the range of the sight of the weapon of the player (in steps
// of WEAPONDEF+0x38, at most WEAPONDEF+0x30; -1 is no range, except in a
// network game without the flag 0x10000) and its drop angle, that is
// added to the pitch of the player. Retail reads WEAPON+0xc again for the
// test of the change (a volatile read).
void ChangeRange(int delta)
{
    WEAPON *w;
    int max;
    int r;
    int old;

    if (IsThirdPerson() && (w = CURWEAPON(g_PlayerState.player)) != 0 && w->def
        && (max = w->def->unknown30) != 0) {
        r = w->clips + delta;
        if (r > max)
            r = max;
        if (g_Multiplayer && !(g_GameFlags & 0x10000)) {
            if (r < 0)
                r = 0;
        } else if (r < -1)
            r = -1;
        if (*(volatile char *)&w->clips != r)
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

// 0x487650: the view of the player in each frame: the scope of the weapon
// comes up or goes down with the flag 0x8000000 of the player (the view
// g_View; the function g_ViewDone when it stops), the view g_View2, the
// kick and the counts of the view go back, and the object that the player
// selects (g_PlayerState.unknown240: in a game of the type 2, the next one
// when the player is at it). (Our name: PlayerViewFrame; clientmsg.cpp
// calls it Unknown487650.)
// near: retail keeps the found flag in the zero register ebx without a new
// xor, and the object in esi (registers). Tried: found declared (and set to
// 0) at the top of the function (it goes to a stack slot), found declared
// at the top and set in the block.
void Unknown487650(void)
{
    OBJECT *p;
    OBJECT *o;
    WEAPON *w;
    WEAPONDEF *def;
    int i;
    unsigned int dx;
    unsigned int dy;
    unsigned int d;
    int a;
    int b;

    if (!g_PlayerState.player || !g_9f2194)
        return;
    w = CURWEAPON(g_PlayerState.player);
    if (w && (def = w->def) != 0 && FIELD(def, 0, int) == 2 && !g_View.moving) {
        if ((g_PlayerState.player->flags & 0x8000000) && g_View.start == 1) {
            g_View.Move(15, (VECTOR *)((char *)def + 0x7c), (PLACE *)((char *)def + 0x94));
            g_View.start = 0;
        } else if (!(g_PlayerState.player->flags & 0x8000000) && !g_View.start) {
            g_View.Move(15, (VECTOR *)((char *)def + 0x94), (PLACE *)((char *)def + 0x7c));
            g_View.start = 1;
        }
    }
    if (g_View.moving) {
        g_View.Step();
        if (!g_View.moving) {
            if (g_ViewDone)
                g_ViewDone();
            g_ViewDone = 0;
            g_PlayerState.unknown150 = g_View.zoom != 0;
        }
    }
    if (g_View2.moving) {
        g_View2.Step();
        if (!g_View2.moving) {
            if (g_View2Done)
                g_View2Done();
            g_View2Done = 0;
        }
    }
    o = g_PlayerState.unknown184;
    if (o && ((o->flags & 4) || !o->used || !o->def || o->unknown134 != (int)g_PlayerState.player))
        g_PlayerState.unknown184 = 0;
    if (PS_UNKNOWN188 > 0x20000000 && PS_UNKNOWN188 < 0x80000000)
        PS_UNKNOWN188 = 0x20000000;
    else if (PS_UNKNOWN188 > 0x80000000 && PS_UNKNOWN188 < 0xdfffffff)
        PS_UNKNOWN188 = 0xdfffffff;
    if (PS_UNKNOWN190 > 1)
        PS_UNKNOWN190 -= 2;
    else
        PS_UNKNOWN190 = 0;
    if (PS_UNKNOWN198 > 3)
        PS_UNKNOWN198 -= 4;
    else
        PS_UNKNOWN198 = 0;
    if (PS_UNKNOWN194 > 1)
        PS_UNKNOWN194 -= 2;
    else
        PS_UNKNOWN194 = 0;
    if (g_PlayerState.unknown19c > 1) {
        g_PlayerState.unknown19c--;
        if (g_PlayerState.unknown19c < 0xc4)
            g_PlayerState.unknown19c = 0xc4;
    }
    RECOILBACK(g_PlayerState.recoil.x);
    RECOILBACK(g_PlayerState.recoil.y);
    RECOILBACK(g_PlayerState.recoil.z);
    if (g_PlayerState.unknown23c > 1 && g_GameType == 2) {
        o = (OBJECT *)g_PlayerState.unknown240;
        if (!o || FIELD(o, 0x280, short) < 0) {
            GetTrigValues4458f0(&a, &b);
            if (o) {
                int found = 0;

                for (i = 0; i < 4; i++) {
                    if (FIELD(o, 0x278 + i, char)) {
                        if (!(a & (1 << (i + 1))))
                            goto done;
                        found = 1;
                    }
                }
                p = g_PlayerState.player;
                dx = abs(p->pos.x - o->pos.x);
                dy = abs(p->pos.y - o->pos.y);
                if (found) {
                    CycleCamera(1);
                    goto done;
                }
                if (dx > o->size && dy > o->size)
                    goto done;
                if ((int)dx > (int)dy)
                    d = dx + ((int)dy >> 1);
                else
                    d = dy + ((int)dx >> 1);
                if (d >= o->size)
                    goto done;
                if (o == g_PlayerState.objects[g_PlayerState.unknown23c - 1])
                    goto done;
                CycleCamera(1);
                if (g_9f2194)
                    PlayRadio(g_Snd_OCV_PASSWAYPNT, &g_PlayerState.player->pos);
            } else
                g_PlayerState.unknown240 = (DFINT)g_PlayerState.objects[0];
        }
    } else if (g_PlayerState.unknown23c == 1)
        g_PlayerState.unknown240 = (DFINT)g_PlayerState.objects[0];
    else if (!g_PlayerState.unknown240)
        g_PlayerState.unknown240 = (DFINT)g_PlayerState.objects[0];
done:
    UpdateFades();
    if (g_96c768)
        g_96c768--;
    if (!g_Multiplayer && !g_9f3710)
        g_9eaaa8 = g_Unknown9f3730;
}

// The index of the selected object of the player (OBJECT+0x240 of the
// state) in his list, or 0.
#define CURINDEX(i) \
    for (i = 0; i < g_PlayerState.unknown23c; i++) \
        if (g_PlayerState.objects[i] == (OBJECT *)g_PlayerState.unknown240) \
            break; \
    if (i >= g_PlayerState.unknown23c) \
        i = 0

// The next object (from i + 1, then from 0) or the previous one (from
// i - 1, then from the end) of the list of the player for which TEST(o) is
// true becomes the selected one.
#define SELECTNEXT(i, j, o, TEST) \
    for (j = i + 1; j < g_PlayerState.unknown23c; j++) { \
        o = g_PlayerState.objects[j]; \
        if (TEST) { \
            g_PlayerState.unknown240 = (int)g_PlayerState.objects[j]; \
            return; \
        } \
    } \
    for (j = 0; j < i; j++) { \
        o = g_PlayerState.objects[j]; \
        if (TEST) { \
            g_PlayerState.unknown240 = (DFINT)g_PlayerState.objects[j]; \
            return; \
        } \
    }
#define SELECTPREV(i, j, o, TEST) \
    for (j = i - 1; j >= 0; j--) { \
        o = g_PlayerState.objects[j]; \
        if (TEST) { \
            g_PlayerState.unknown240 = (int)g_PlayerState.objects[j]; \
            return; \
        } \
    } \
    for (j = g_PlayerState.unknown23c - 1; j >= i; j--) { \
        o = g_PlayerState.objects[j]; \
        if (TEST) { \
            g_PlayerState.unknown240 = (DFINT)g_PlayerState.objects[j]; \
            return; \
        } \
    }

// The tests of a base: a flag of the kind k (OBJDEF+0x30); a base of the
// side s (OBJDEF flag 0x8000).
#define FLAGBASE(o, k) ((o) && (o)->def && (o)->def->kind == (k))
#define SIDEBASE(o, s) ((o) && (o)->def && ((o)->def->flags & 0x8000) && (o)->side == (s))

// 0x487a30: the next (dir >= 0) or the previous base of the player in his
// list: in a game of the type 7 the flags of his side (kind 0xffd for the
// side 1, 0xffb for the side 2); in the types 5 and 6 the bases of the
// other side.
void CycleBase(int dir)
{
    int i;
    int j;
    OBJECT *o;

    if (g_PlayerState.unknown23c <= 1)
        return;
    if (g_GameType == 7) {
        if (g_PlayerState.player->side == 1) {
            CURINDEX(i);
            if (dir >= 0) {
                SELECTNEXT(i, j, o, FLAGBASE(o, 0xffd))
            } else {
                SELECTPREV(i, j, o, FLAGBASE(o, 0xffd))
            }
        } else if (g_PlayerState.player->side == 2) {
            CURINDEX(i);
            if (dir >= 0) {
                SELECTNEXT(i, j, o, FLAGBASE(o, 0xffb))
            } else {
                SELECTPREV(i, j, o, FLAGBASE(o, 0xffb))
            }
        }
    } else if (g_GameType == 5 || g_GameType == 6) {
        if (g_PlayerState.player->side == 1) {
            CURINDEX(i);
            if (dir >= 0) {
                SELECTNEXT(i, j, o, SIDEBASE(o, 2))
            } else {
                SELECTPREV(i, j, o, SIDEBASE(o, 2))
            }
        } else if (g_PlayerState.player->side == 2) {
            CURINDEX(i);
            if (dir >= 0) {
                SELECTNEXT(i, j, o, SIDEBASE(o, 1))
            } else {
                SELECTPREV(i, j, o, SIDEBASE(o, 1))
            }
        }
    }
}

// 0x487f30: the next (dir >= 0) or the previous camera of the player
// (g_PlayerState.objects) that has a definition; no camera is left when
// none has one. In a game of the types 5 and 6 of the server, a dead
// object of the flag 0x8000 is passed over.
// near: from the search of the current camera on, i and j are in the
// other registers (retail: i in eax, j in ecx). Tried (no change): j
// declared first; a third variable for the first search.
void CycleCamera(int dir)
{
    int i;
    int j;
    OBJECT *cur;

    if (g_PlayerState.unknown23c <= 1)
        return;
    for (i = 0; i < g_PlayerState.unknown23c; i++)
        if (g_PlayerState.objects[i]->def)
            break;
    if (i >= g_PlayerState.unknown23c) {
        g_PlayerState.unknown23c = 0;
        return;
    }
    cur = (OBJECT *)g_PlayerState.unknown240;
    for (i = 0; i < g_PlayerState.unknown23c; i++)
        if (g_PlayerState.objects[i] == cur)
            break;
    if (i >= g_PlayerState.unknown23c)
        i = 0;
    if (dir >= 0) {
        for (j = i + 1; j < g_PlayerState.unknown23c; j++)
            if (g_PlayerState.objects[j]->def)
                goto found;
        for (j = 0; j <= i; j++)
            if (g_PlayerState.objects[j]->def)
                goto found;
    } else {
        for (j = i - 1; j >= 0; j--)
            if (g_PlayerState.objects[j]->def)
                goto found;
        for (j = g_PlayerState.unknown23c - 1; j >= i; j--)
            if (g_PlayerState.objects[j]->def)
                goto found;
    }
    goto done;
found:
    cur = g_PlayerState.objects[j];
    g_PlayerState.unknown240 = (DFINT)cur;
done:
    if (g_Multiplayer && (g_GameType == 5 || g_GameType == 6) && cur
        && (cur->def->flags & 0x8000) && cur->health <= 0 && cur != g_LastCamera) {
        g_LastCamera = cur;
        CycleCamera(dir);
        cur = (OBJECT *)g_PlayerState.unknown240;
    }
    g_LastCamera = cur;
    Unknown480460(g_bf0058, g_PlayerState.player);
}

// 0x4880b0: the next (dir > 0) or the previous weapon of the player that
// is in his slots.
// near: retail has an epilogue of its own for the end of the loop
// (block order). Tried: if (i == start) return; a do-while with a goto to
// the select; the select and a return in the loop. All jump to the last
// epilogue. Also tried: early returns for the tests of the weapon, a
// do-while with both tests (worse). Wave 3: a dead trace after the last
// statement, before and after the return of the loop (no change).
// Wave 5: the first difference is after `cmp %edx,%eax` at the end of the
// loop: retail has `jne top` and then `pop; pop; pop; pop; ret`, ours has
// `je epilogue; jmp top`. The same code as now: do-while with `goto
// found` and `return` after it, do-while with the select and a `return`
// in the loop, `while (1)`. Worse: `w = 0` for "not found" and `if (w &&
// i != start)` after the loop (three forms; 153 to 163 bytes).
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

    if (g_IsHost) {
        rec = FindPlayer(obj);
        if (rec) {
            EmptyWeapons((DFINT)(rec + 0x6878), (WEAPON *)(rec + 0xe0), obj);
            SlotsAmmo((WEAPON *)(rec + 0xe0), (int *)(rec + 0x6800), FIELD(rec, 0x68a0, int));
            ReloadWeapons((DFINT)(rec + 0x6878), (WEAPON *)(rec + 0xe0), obj);
            return;
        }
        if (obj == g_PlayerState.player) {
            EmptyWeapons((DFINT)g_PlayerState.slotammo, g_PlayerState.weapons, obj);
            SlotsAmmo(g_PlayerState.weapons, g_PlayerState.ammo, FIELD(g_PlayerState.player, 0x244, int));
            ReloadWeapons((DFINT)g_PlayerState.slotammo, g_PlayerState.weapons, obj);
        }
    } else if (obj == g_PlayerState.player) {
        EmptyWeapons((DFINT)g_PlayerState.slotammo, g_PlayerState.weapons, obj);
        SlotsAmmo(g_PlayerState.weapons, g_PlayerState.ammo, FIELD(g_PlayerState.player, 0x244, int));
        ReloadWeapons((DFINT)g_PlayerState.slotammo, g_PlayerState.weapons, obj);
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

// 0x4882a0: the view of obj: in a vehicle of the flag 0x40, the matrix of
// its user point "camera" (else "control") of the model OBJDEF+0x100 (else
// of the vehicle); out of it, the place of its eye (OBJECT+0x3c) as a
// PLACE, in the third person only. 0 when there is none.
// near: the stack slots (retail: veh at -8, pt in the slot of obj) and
// the registers that follow.
int CameraView(OBJECT *obj, MATRIX *out)
{
    OBJECT *veh;
    MODEL *m;
    USERPOINT *pt;
    USERPOINT *ctrl;
    int i;
    MATRIX mat;

    veh = obj->attached;
    if (veh && (veh->def->flags & 0x40)) {
        if (!veh->def)
            goto fail;
        m = FIELD(veh->def, 0x100, MODEL *);
        if (!m && !(m = veh->model))
            goto fail;
        pt = m->points;
        ctrl = 0;
        for (i = 0; i < m->numpoints; i++, pt++) {
            if (!_stricmp(pt->name, "control"))
                ctrl = pt;
            else if (!_stricmp(pt->name, "camera"))
                goto found;
        }
        pt = 0;
    found:
        if (!pt)
            pt = ctrl;
        if (!pt)
            goto fail;
        if (!(veh->flags & 0x80000)) {
            if (veh->unknown12c)
                PlaceMatrixEx(OBJMATRIX(veh), &veh->place, veh->unknown12c);
            else if (veh->def && veh->def->unknown184)
                PlaceMatrixEx(OBJMATRIX(veh), &veh->place, veh->def->unknown184);
            else
                PlaceMatrix(OBJMATRIX(veh), &veh->place);
        }
        PartPointMatrix(&mat, OBJMATRIX(veh), veh, (PARTPOINT *)pt, (GMODELINST *)m);
        MatrixToPlace(out, &mat);
        return 1;
    }
    if (!IsThirdPerson())
        goto fail;
    ((PLACE *)out)->pos.x = obj->pos.x + FIELD(obj, 0x3c, int);
    ((PLACE *)out)->pos.y = obj->pos.y + FIELD(obj, 0x40, int);
    ((PLACE *)out)->pos.z = obj->pos.z + FIELD(obj, 0x44, int);
    ((PLACE *)out)->angle.x = obj->angle.x;
    ((PLACE *)out)->angle.y = obj->angle.y;
    ((PLACE *)out)->angle.z = obj->angle.z;
    return 1;
fail:
    return 0;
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
