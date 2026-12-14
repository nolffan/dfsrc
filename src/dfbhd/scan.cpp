// scan.cpp -- the search for targets around an object (a SCAN: the
// objects that it sees in its ranges and angles, ranked by its kind and
// sorted), the lines of sight and of fire through the objects and the
// terrain.
// Reconstructed for dfsrc from dfbhd.exe (0x4c2780..0x4c54c0). The name
// of the file is ours (the first map called it errlog.cpp: its strings
// are tokfile.cpp's).

#include "dfint.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "object.h"
#include "game.h"
#include "sky.h"
#include "world.h"

// A target that the search found: its rank and the object.
struct SCANHIT {
    int rank;
    OBJECT *obj;
};

extern "C" {
int GetEyePlace(PLACE *place, OBJECT *obj);                   // 0x4416a0
void GetPlace(PLACE *place, OBJECT *obj);                     // 0x441500
void PlaceMatrix(MATRIX *m, PLACE *place);                    // 0x55eee0
void SinCos(int angle, int *sin, int *cos);                   // 0x55e750
int Random(void);                                             // 0x55e820
int GroundZ(int x, int y);                                    // 0x540900
int GroundHeight(int x, int y);                                     // 0x5409a0
int TerrainSight(VECTOR *a, VECTOR *b, int flags);            // 0x53fcd0
int MakeRay(HITRAY *ray, VECTOR *a, VECTOR *b, int h);        // 0x468cb0
int IsRound(OBJECT *obj);                                    // 0x48e220
int RayObjects(OBJECT *objs, int count, HITRAY *ray);         // 0x419ba0
int RayObjectsNear(OBJECT *objs, int count, HITRAY *ray);        // 0x4194b0
int RayWorld(HITRAY2 *ray, int flags);                        // 0x48f1f0
int RayModels(OBJECT *objs, int count, HITRAY2 *ray, int flags); // 0x48f6c0
void LocalBearing(BEARING *b, MATRIX *m, PLACE *place);       // 0x4d3330

OBJECT *ScanTargets(SCAN *scan, OBJECT **out, int max);
int RankTarget(SCAN *scan, OBJECT *obj, int range, unsigned int angle);
int PickUnused(int unused, int n, int *list, int *used, int m);
DFINT ScanTarget(SCAN *scan, OBJECT *obj, BEARING *bearing);
int TestTarget(OBJECT *obj, SCAN *scan, BEARING *bearing, MATRIX *m, PLACE *eye,
               unsigned int *angle);
OBJECT *RayHit(OBJECT *from, VECTOR *a, VECTOR *b, int flags);
int RayEnd(OBJECT *from, VECTOR *a, VECTOR *b);
OBJECT *RayHit0(OBJECT *from, VECTOR *a, VECTOR *b);
OBJECT *RayHit2(OBJECT *from, VECTOR *a, VECTOR *b);
OBJECT *RayHitObject(OBJECT *from, VECTOR *a, VECTOR *b);
int Visible(OBJECT *a, OBJECT *b, VECTOR *p, VECTOR *q, int h);
int VisibleParts(OBJECT *a, OBJECT *b, VECTOR *p, VECTOR *q, int h, int all, OBJECT **hit);
int VisibleParts2(OBJECT *a, OBJECT *b, VECTOR *p, VECTOR *q, int h);
int RayObjectsEx(OBJECT *objs, int count, HITRAY *ray, int flags);
int RayParts(OBJECT *objs, int count, HITRAY *ray, int flags);
}

extern int g_NumObjects;                                     // 0x683f10
extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjectsB;                                    // 0x70dddc
extern OBJECT *g_Objects;                                    // 0x715900
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern OBJECT *g_Objects2;                                   // 0x715908
extern TRACK g_Tracks[128];                                  // 0x96ed70 (rounds.cpp)
extern int g_NumTracks;                                      // 0x9d7a80 (glass.cpp)
extern int g_Difficulty;                                     // 0x9dda2c
extern int g_9f3710;                                         // 0x9f3710

// The point that the gun of the player aims at (bms.cpp, helicopter.cpp).
// It is after the .bss of score.cpp and before that of tokfile.cpp, thus
// it is put in this file, which has no other .bss.
PLACE g_HeliTarget;                                          // 0xa034f8
extern int g_DebugFlags;                                     // 0x9f3718
extern int g_Frame;                                          // 0x9f374c

// The initialiser of the global 0x4c2780 is empty.
struct SCANSTATE {
    SCANSTATE() {}
};

SCANSTATE g_ScanState;

// The sort of the targets: the highest rank first.
static inline void SortHits(SCANHIT *hits, int n)
{
    int i;
    int j;
    SCANHIT t;

    for (i = n - 1; i > 0; i--)
        for (j = 0; j < i; j++)
            if (hits[j].rank < hits[j + 1].rank) {
                t = hits[j];
                hits[j] = hits[j + 1];
                hits[j + 1] = t;
            }
}

// 0x4c2790: the targets that scan finds (at most max, the best first, in
// out); the best target, or 0.
OBJECT *ScanTargets(SCAN *scan, OBJECT **out, int max)
{
    OBJECT *first;
    int flags;
    OBJECT *obj;
    OBJECT *self;
    int n;
    int i;
    int rank;
    int found;
    unsigned int angle;
    OBJECT **item;
    int j;
    SCANHIT t;
    SCANHIT hits[128];
    MATRIX m;
    PLACE side;
    BEARING bearing;
    PLACE eye;
    PLACE place;

    first = 0;
    flags = scan->flags;
    scan->flags = flags | SCAN_NOSIGHT;
    if (max > 128)
        max = 128;
    if (GetEyePlace(&eye, scan->self) != 1)
        GetPlace(&eye, scan->self);
    PlaceMatrix(&m, scan->place);
    if (out)
        memset(out, 0, max * sizeof(OBJECT *));
    memset(hits, 0, sizeof(hits));
    n = 0;
    self = scan->self;
    if (!self || !self->info || scan->side || (self->info->flags & 0x200)) {
        if (scan->flags & SCAN_OBJECTS) {
            obj = g_Objects;
            for (i = 0; i < g_NumObjects; i++, obj++) {
                if (!obj->used || (obj->flags & 0x80000002))
                    continue;
                if (((obj->flags & 4) || obj->health <= 0) && g_Frame - obj->deathtime > 16)
                    continue;
                self = scan->self;
                if (obj == self || (obj == OBJPTR(self, 0x134) && (scan->flags & SCAN_NOTGOAL)))
                    continue;
                if (!(scan->flags & SCAN_ALL)
                    && !((scan->flags & SCAN_100)
                         && ((obj->info && (obj->info->flags & 0x200))
                             || (self && self->info && (self->info->flags & 0x200))))
                    && (!obj->side || obj->side == scan->side))
                    continue;
                if (obj == g_PlayerState.player && ((g_DebugFlags & 0x800) || g_9f3710))
                    continue;
                place = obj->place;
                GetPlace(&place, obj);
                if (!TestTarget(obj, scan, &bearing, &m, &eye, &angle))
                    continue;
                rank = RankTarget(scan, obj, bearing.range, angle);
                if (rank == 0x7fffffff)
                    continue;
                if (obj->def && OBJSHORT(obj->def, 0x160) == -1 && OBJSHORT(obj->def, 0x162) == -1)
                    continue;
                hits[n].obj = obj;
                hits[n].rank = rank;
                if (++n == 128) {
                    SortHits(hits, 128);
                    n = 127;
                }
            }
        }
        if (scan->flags & SCAN_OBJECTSB) {
            obj = g_ObjectsB;
            for (i = 0; i < g_NumObjectsB; i++, obj++) {
                if (!obj->used || (obj->flags & 0x80000002))
                    continue;
                if (((obj->flags & 4) || obj->health <= 0) && g_Frame - obj->deathtime > 16)
                    continue;
                self = scan->self;
                if (obj == self || (obj == OBJPTR(self, 0x134) && (scan->flags & SCAN_NOTGOAL)))
                    continue;
                if (!(scan->flags & SCAN_ALL)
                    && !((scan->flags & SCAN_100)
                         && ((obj->info && (obj->info->flags & 0x200))
                             || (self && self->info && (self->info->flags & 0x200))))
                    && (!obj->side || obj->side == scan->side))
                    continue;
                if (obj == g_PlayerState.player && ((g_DebugFlags & 0x800) || g_9f3710))
                    continue;
                place = obj->place;
                GetPlace(&place, obj);
                if (!TestTarget(obj, scan, &bearing, &m, &eye, &angle))
                    continue;
                rank = RankTarget(scan, obj, bearing.range, angle);
                if (rank == 0x7fffffff)
                    continue;
                if (obj->def && OBJSHORT(obj->def, 0x160) == -1 && OBJSHORT(obj->def, 0x162) == -1)
                    continue;
                hits[n].obj = obj;
                hits[n].rank = rank;
                if (++n == 128) {
                    SortHits(hits, 128);
                    n = 127;
                }
            }
        }
        if (scan->flags & SCAN_OBJECTS2) {
            obj = g_Objects2;
            for (i = 0; i < g_NumObjects2; i++, obj++) {
                if (!obj->used || (obj->flags & 0x80000002))
                    continue;
                if (((obj->flags & 4) || obj->health <= 0) && g_Frame - obj->deathtime > 16)
                    continue;
                self = scan->self;
                if (obj == self || (obj == OBJPTR(self, 0x134) && (scan->flags & SCAN_NOTGOAL)))
                    continue;
                if (!(scan->flags & SCAN_ALL)
                    && !((scan->flags & SCAN_100)
                         && ((obj->info && (obj->info->flags & 0x200))
                             || (self && self->info && (self->info->flags & 0x200))))
                    && (!obj->side || obj->side == scan->side))
                    continue;
                if (obj == g_PlayerState.player && ((g_DebugFlags & 0x800) || g_9f3710))
                    continue;
                place = obj->place;
                GetPlace(&place, obj);
                if (!TestTarget(obj, scan, &bearing, &m, &eye, &angle))
                    continue;
                rank = RankTarget(scan, obj, bearing.range, angle);
                if (rank == 0x7fffffff)
                    continue;
                if (obj->def && OBJSHORT(obj->def, 0x160) == -1 && OBJSHORT(obj->def, 0x162) == -1)
                    continue;
                hits[n].obj = obj;
                hits[n].rank = rank;
                if (++n == 128) {
                    SortHits(hits, 128);
                    n = 127;
                }
            }
        }
        if (scan->flags & SCAN_ITEMS) {
            item = &g_Tracks[0].obj;
            for (i = 0; i < g_NumTracks; i++, item += 6) {
                if (!*item)
                    continue;
                place = (*item)->place;
                GetPlace(&place, *item);
                if (!TestTarget(*item, scan, &bearing, &m, &eye, &angle))
                    continue;
                rank = RankTarget(scan, *item, bearing.range, angle);
                if (rank == 0x7fffffff)
                    continue;
                hits[n].obj = *item;
                hits[n].rank = rank;
                if (++n == 128) {
                    SortHits(hits, 128);
                    n = 127;
                }
            }
        }
    }
    scan->flags = flags;
    for (i = 1; i < n; i++)
        for (j = 0; j < n - i; j++)
            if (hits[j].rank < hits[j + 1].rank) {
                t = hits[j];
                hits[j] = hits[j + 1];
                hits[j + 1] = t;
            }
    side = eye;
    if (scan->self) {
        int c;
        int s;

        SinCos(scan->self->yaw, &s, &c);
        side.pos.x += FixedMul22(c, 0x6000);
        side.pos.y += FixedMul22(s, 0x6000);
    }
    found = 0;
    for (i = 0; i < n; i++) {
        obj = hits[i].obj;
        place = obj->place;
        GetPlace(&place, obj);
        if (Visible(scan->self, obj, &eye.pos, &place.pos, 0)
            || (scan->self && (scan->self->flags & 0x10)
                && Visible(scan->self, obj, &side.pos, &place.pos, 0))) {
            if (!first)
                first = obj;
            if (out) {
                out[found] = obj;
                if (++found == max)
                    break;
            } else
                break;
        }
    }
    scan->found = found;
    return first;
}

// near: registers (retail keeps scan in esi and obj in edi), the constant
// 0x20000 in a register (see "Facts"), and the float product of case 11
// (retail: fild, fild, fmulp; ours: fild, fimul).
// 0x4c30b0: the rank of a target obj of scan at the distance range and
// the angle angle: higher is better; 0x7fffffff: not a target.
int RankTarget(SCAN *scan, OBJECT *obj, int range, unsigned int angle)
{
    OBJECT *self;
    int rank;
    int base;
    int h;
    int chance;
    int f;
    int mul;
    OBJDEF *def;
    OBJECT *goal;

    self = scan->self;
    switch (scan->kind) {
    case 0:
        rank = 0;
        break;
    case 10:
        def = obj->def;
        rank = -range;
        if (def && !(def->flags & 0x400))
            rank = 0x7fffffff;
        if (def->category == 3 && (obj->flags & 0x20000))
            rank = 0x7fffffff;
        break;
    case 2:
    case 4:
        def = obj->def;
        rank = -range;
        if (def && (def->flags & 0x400)) {
            rank >>= 4;
            if (def->category != 3)
                break;
            if (obj->flags & 0x20000)
                rank <<= 4;
        }
        if (def->category == 3 && (obj->flags & 0x20000))
            rank = 0x7fffffff;
        break;
    case 6:
        rank = -(int)angle;
        if (obj->def->category == 3 && (obj->flags & 0x20000))
            rank = 0x7fffffff;
        break;
    case 5:
        if (scan->fov4)
            angle = (angle * 0xffff + scan->fov4) * 0x10000 / scan->fov4;
        if ((int)angle < 0)
            angle = 0;
        f = 0x640000;
        if (range > 0x640000 || range)
            f = 0x640000 / range;
        mul = (obj->flags & 0x4000) ? 0x60000 : 0x10000;
        rank = FixedMul(FixedMul(f, angle), mul);
        if (!(obj->flags & 1))
            rank <<= 1;
        break;
    case 7:
    case 9:
        rank = -range;
        if (angle > 0x2aaaaa80)
            rank <<= 1;
        if (obj->health < 0)
            rank <<= 1;
        if (obj->def->category == 3) {
            if (obj->flags & 0x20000)
                rank <<= 1;
            if (obj->info->flags & 0x10000)
                rank = 0x7fffffff;
        }
        break;
    case 8:
        rank = -range;
        if (angle > 0x2aaaaa80)
            rank <<= 1;
        if (obj->health < 0)
            rank <<= 1;
        if (obj->def->category == 1)
            rank >>= 1;
        if (obj->def->category == 3 && (obj->flags & 0x20000))
            rank <<= 1;
        break;
    case 11:
        base = OBJWORD(obj, 0x146);
        if (IsRound(obj) && (goal = OBJPTR(obj, 0x134))) {
            if (goal->flags & 1) {
                h = GroundHeight(goal->pos.x, goal->pos.y);
                if (g_Sky.water > h)
                    h = g_Sky.water;
                h = OBJPTR(obj, 0x134)->pos.z - h;
                if (h > 0xb7b97) {
                    rank = 0x7fffffff;
                    break;
                }
                if (h > 0x593cd)
                    base = (int)((float)(0xb7b97 - h) * (float)base * 2.73585078502947e-06f);
            } else if (scan->self && (goal = OBJPTR(scan->self, 0x134)) && (goal->flags & 1)) {
                if (g_Difficulty <= 1)
                    chance = 10;
                else if (g_Difficulty == 2)
                    chance = 50;
                else if (g_Difficulty == 3)
                    chance = 80;
                else
                    goto done;
                if ((Random() >> 2) % 101 >= chance) {
                    rank = 0x7fffffff;
                    break;
                }
            }
        }
    done:
        rank = base + ((0 - angle) >> 12);
        if (obj->def->category == 3 && (obj->flags & 0x20000))
            rank = 0x7fffffff;
        break;
    default:
        rank = -range;
        break;
    }
    if (self) {
        if (OBJWORD(self, 0x11e) && OBJWORD(self, 0x11e) != obj->pathid)
            rank >>= 2;
        if (OBJWORD(self, 0x122) && OBJWORD(self, 0x122) != obj->group)
            rank >>= 2;
    }
    return rank;
}

// 0x4c3420: the first of the n ids of list that is not in used (m ids);
// when all are used, used is cleared and the first id is given. The flag
// found, the test after the step and the volatile reads of n give
// retail's code (it reads n two times after the loop).
int PickUnused(int unused, int n, int *list, int *used, int m)
{
    int i;
    int j;
    int id;

    for (i = 0; i < n; ) {
        int found = 0;

        id = list[i];
        for (j = 0; j < m; j++)
            if (id == used[j]) {
                found = 1;
                break;
            }
        if (!found)
            return id;
        i++;
        if (i >= n)
            goto clear;
    }
    if (i != *(volatile int *)&n)
        return *(volatile int *)&n;
clear:
    memset(used, 0, m * sizeof(int));
    return list[0];
}

// 0x4c3480: is obj a target of scan? The bearing to it in bearing.
DFINT ScanTarget(SCAN *scan, OBJECT *obj, BEARING *bearing)
{
    BEARING b;
    PLACE eye;
    MATRIX m;
    unsigned int angle;
    int r;

    memset(&b, 0, sizeof(b));
    PlaceMatrix(&m, scan->place);
    if (GetEyePlace(&eye, scan->self) != 1)
        GetPlace(&eye, scan->self);
    r = TestTarget(obj, scan, &b, &m, &eye, &angle);
    if (bearing)
        *bearing = b;
    return r;
}

// 0x4c3500: can scan see obj (its bearing and angle in bearing and
// angle)?
int TestTarget(OBJECT *obj, SCAN *scan, BEARING *bearing, MATRIX *m, PLACE *eye,
               unsigned int *angle)
{
    OBJECT *self;
    int range;
    unsigned int yaw;
    unsigned int pitch;
    int hit;
    int flags;
    int result;
    PLACE place;

    self = scan->self;
    result = 0;
    if (obj->used && ((!(obj->flags & 4) && obj->health > 0) || g_Frame - obj->deathtime <= 16)
        && obj != self && (obj != OBJPTR(self, 0x134) || !(scan->flags & SCAN_NOTGOAL))
        && (obj != g_PlayerState.player || (!(g_DebugFlags & 0x800) && !g_9f3710))
        && (!self
            || ((!OBJWORD(self, 0x120) || OBJWORD(self, 0x120) == obj->group)
                && (!OBJWORD(self, 0x11c) || OBJWORD(self, 0x11c) == obj->pathid)))) {
        place = obj->place;
        GetPlace(&place, obj);
        LocalBearing(bearing, m, &place);
        range = bearing->range;
        yaw = abs(bearing->yaw);
        pitch = abs(bearing->pitch);
        if (yaw > pitch)
            *angle = (pitch * 5 >> 4) + yaw;
        else
            *angle = (yaw * 5 >> 4) + pitch;
        flags = scan->flags;
        hit = 0;
        if ((flags & SCAN_2) && scan->fov2 >= *angle && scan->range2 >= range
            && range < OBJWORD(obj, 0x146) << 16)
            hit = 1;
        if ((flags & SCAN_1) && scan->fov1 >= *angle && scan->range1 >= range
            && range < OBJWORD(obj, 0x148) << 16)
            hit = 1;
        if ((!(flags & SCAN_4) || scan->fov4 >= *angle) && (flags & SCAN_10)
            && scan->range10 >= range)
            hit = 1;
        if ((scan->kind == 10 && obj->info && obj->info->target == scan->self) || hit) {
            if ((flags & SCAN_NOSIGHT) || Visible(scan->self, obj, &eye->pos, &place.pos, 0))
                result = 1;
        }
    }
    return result;
}

// near (1 instruction): retail saves esi (len) after the first return
// (`push esi` at `len = ray.len`); ours saves it at the entry. All other
// code is retail's. Found: len gets ray2.t before the FixedMul calls, and
// `found = 1` in the RayWorld branch with one `if (found)` after it.
// Tried for the late push: len declared at its first use or in a block,
// an inline function for the read of ray.len, an inline function for the
// code after MakeRay, `return hit` for the first return, a second
// variable for the debug path. An inline function for the code after
// MakeRay that gets ray and found by reference (len is its local) gives
// the late push, but then the ray.dir operands of FixedMul are copied to
// a stack slot (retail reads them in place); the whole body as an inline
// function gives no late push.
// 0x4c3700: the first object on the line from a to b (the line starts at
// from); b becomes the point where the line is blocked.
OBJECT *RayHit(OBJECT *from, VECTOR *a, VECTOR *b, int flags)
{
    int len;
    OBJECT *hit;
    int found;
    HITRAY ray;
    HITRAY2 ray2;

    hit = 0;
    found = 0;
    if (MakeRay(&ray, a, b, 0))
        return 0;
    ray.from = from;
    len = ray.len;
    if (!(g_DebugFlags & 0x40000)) {
        if (!RayObjectsEx(g_Objects2, g_NumObjects2, &ray, flags) && ray.t < len && ray.hit) {
            len = ray.t;
            found = 1;
            hit = &g_Objects2[ray.index];
        }
        if (!RayObjectsEx(g_ObjectsB, g_NumObjectsB, &ray, flags) && ray.t < len && ray.hit) {
            len = ray.t;
            found = 1;
            hit = &g_ObjectsB[ray.index];
        }
        memset(&ray2, 0, sizeof(ray2));
        ray2.start.x = ray.start.x;
        ray2.start.y = ray.start.y;
        ray2.start.z = ray.start.z;
        ray2.end.x = ray.end.x;
        ray2.end.y = ray.end.y;
        ray2.end.z = ray.end.z;
        ray2.dir.x = ray.dir.x;
        ray2.dir.y = ray.dir.y;
        ray2.dir.z = ray.dir.z;
        ray2.len = ray.len;
        ray2.min.x = ray.min.x;
        ray2.min.y = ray.min.y;
        ray2.min.z = ray.min.z;
        ray2.max.x = ray.max.x;
        ray2.max.y = ray.max.y;
        ray2.max.z = ray.max.z;
        ray2.from = ray.from;
        ray2.to = ray.to;
        ray2.fromholder = ray.fromholder;
        ray2.unknown54 = ray.unknown54;
        ray2.unknown58 = ray.unknown58;
        ray2.hit = ray.hit;
        ray2.t = ray.t;
        ray2.index = ray.index;
        ray2.unknown7c = ray.unknown68;
        ray2.unknown80 = ray.unknown6c;
        if (!RayWorld(&ray2, 0) && ray2.t <= len && ray2.hit) {
            len = ray2.t;
            hit = &g_Objects[ray2.index];
            ray.end.x = FixedMul(len, ray.dir.x) + ray.start.x;
            ray.end.y = FixedMul(len, ray.dir.y) + ray.start.y;
            ray.end.z = FixedMul(len, ray.dir.z) + ray.start.z;
            found = 1;
        }
        if (found) {
            b->x = ray.end.x;
            b->y = ray.end.y;
            b->z = ray.end.z;
        }
        return hit;
    }
    if (!RayObjects(g_Objects2, g_NumObjects2, &ray) && ray.t < len) {
        len = ray.t;
        hit = &g_Objects2[ray.index];
    }
    if (!RayObjects(g_ObjectsB, g_NumObjectsB, &ray) && ray.t < len) {
        len = ray.t;
        hit = &g_ObjectsB[ray.index];
    }
    if (!RayObjects(g_Objects, g_NumObjects, &ray) && ray.t < len)
        hit = &g_Objects[ray.index];
    return hit;
}

// near: retail computes (int)sqrt(d) two times; our compiler computes it
// once.
// 0x4c3a30: the line from a to b through the models of the objects; b
// becomes the point where it is blocked.
int RayEnd(OBJECT *from, VECTOR *a, VECTOR *b)
{
    int dx;
    int dy;
    int dz;
    int len;
    int n;
    int found;
    float d;
    HITRAY2 ray;
    HITRAY2 best;

    dx = b->x - a->x;
    dy = b->y - a->y;
    dz = b->z - a->z;
    d = (float)dx * dx + (float)dy * dy + (float)dz * dz;
    len = (int)sqrt(d);
    n = (int)sqrt(d);
    if (n) {
        dx = FixedDiv(dx, n);
        dy = FixedDiv(dy, n);
        dz = FixedDiv(dz, n);
    } else {
        dx = 0;
        dy = 0;
        dz = 0;
    }
    memset(&ray, 0, sizeof(ray));
    memset(&best, 0, sizeof(best));
    ray.start.x = a->x;
    ray.start.y = a->y;
    ray.start.z = a->z;
    ray.end.x = b->x;
    ray.end.y = b->y;
    ray.end.z = b->z;
    ray.dir.x = dx;
    ray.dir.y = dy;
    ray.dir.z = dz;
    ray.from = from;
    ray.len = len;
    ray.unknown7c = 0;
    ray.unknown80 = 0;
    if (ray.start.x < ray.end.x) {
        ray.min.x = ray.start.x;
        ray.max.x = ray.end.x;
    } else {
        ray.min.x = ray.end.x;
        ray.max.x = ray.start.x;
    }
    if (ray.start.y < ray.end.y) {
        ray.min.y = ray.start.y;
        ray.max.y = ray.end.y;
    } else {
        ray.min.y = ray.end.y;
        ray.max.y = ray.start.y;
    }
    if (ray.start.z < ray.end.z) {
        ray.min.z = ray.start.z;
        ray.max.z = ray.end.z;
    } else {
        ray.min.z = ray.end.z;
        ray.max.z = ray.start.z;
    }
    found = -1;
    if (!RayModels(g_Objects2, g_NumObjects2, &ray, 1) && ray.t < len) {
        best = ray;
        found = 1;
        len = ray.t;
    }
    if (!RayModels(g_ObjectsB, g_NumObjectsB, &ray, 1) && ray.t < len)
        best = ray;
    else if (found == -1) {
        *b = ray.end;
        return best.hit;
    }
    b->x = FixedMul(best.t, best.dir.x) + ray.start.x;
    b->y = FixedMul(best.t, best.dir.y) + ray.start.y;
    b->z = FixedMul(best.t, best.dir.z) + ray.start.z;
    return best.hit;
}

// 0x4c3cb0: the first object on the line from a to b (the line starts at
// from), by the boxes of the objects.
OBJECT *RayHit0(OBJECT *from, VECTOR *a, VECTOR *b)
{
    OBJECT *hit;
    int len;
    HITRAY ray;

    if (MakeRay(&ray, a, b, 0))
        return 0;
    ray.from = from;
    hit = 0;
    len = ray.len;
    if (RayObjectsNear(g_Objects2, g_NumObjects2, &ray) && ray.t < len) {
        len = ray.t;
        hit = &g_Objects2[ray.index];
    }
    if (RayObjectsNear(g_ObjectsB, g_NumObjectsB, &ray) && ray.t < len)
        hit = &g_ObjectsB[ray.index];
    return hit;
}

// 0x4c3d60
OBJECT *RayHit2(OBJECT *from, VECTOR *a, VECTOR *b)
{
    return RayHit(from, a, b, 0);
}

// 0x4c3d80: the object of g_Objects on the line from a to b (0: none, or
// it is dead); b becomes the point where the line meets it.
OBJECT *RayHitObject(OBJECT *from, VECTOR *a, VECTOR *b)
{
    OBJECT *hit;
    int len;
    HITRAY ray;

    if (MakeRay(&ray, a, b, 0))
        return 0;
    len = ray.len;
    ray.from = from;
    hit = 0;
    if (!RayObjectsEx(g_Objects, g_NumObjects, &ray, 0) && ray.t < len && ray.hit) {
        hit = &g_Objects[ray.index];
        if (hit->flags & 4)
            hit = 0;
        else {
            b->x = ray.end.x;
            b->y = ray.end.y;
            b->z = ray.end.z;
        }
    }
    return hit;
}

// The terrain test of the lines of sight from p to q (h lower): the
// function gives 0 when the terrain is between them. A line between two
// objects that both have the flag 0x10 is not tested, and a line from a
// point below the ground neither. The arguments of GroundZ are read into
// locals (y, then x): this gives retail's registers for the second call.
#define TERRAIN_TEST(a, b, p, q, h) \
    if (a && b) { \
        if (!(a->flags & 0x10) || !(b->flags & 0x10)) { \
            p->z -= h; \
            q->z -= h; \
            r = TerrainSight(p, q, 0); \
            p->z += h; \
            q->z += h; \
            if (!r) \
                return 0; \
        } \
    } else { \
        int x, y; \
        y = p->y; \
        x = p->x; \
        if (!(GroundZ(x, y) > p->z)) { \
            y = q->y; \
            x = q->x; \
            if (!(GroundZ(x, y) > q->z)) { \
                p->z -= h; \
                q->z -= h; \
                r = TerrainSight(p, q, 0); \
                p->z += h; \
                q->z += h; \
                if (!r) \
                    return 0; \
            } \
        } \
    }

// The objects at the two ends of a line and their holders.
#define RAY_ENDS(ray, a, b) \
    ray.from = a; \
    ray.to = b; \
    if (a) { \
        if (a->attached) \
            ray.fromholder = a->attached; \
        else \
            ray.fromholder = a->holder; \
    } else \
        ray.fromholder = 0; \
    if (b) \
        ray.toholder = b->attached; \
    else \
        ray.toholder = 0;

// 0x4c3e30: can a at p see b at q (the line h lower)?
int Visible(OBJECT *a, OBJECT *b, VECTOR *p, VECTOR *q, int h)
{
    int r;
    HITRAY ray;

    TERRAIN_TEST(a, b, p, q, h)
    if (MakeRay(&ray, p, q, h))
        return 1;
    RAY_ENDS(ray, a, b)
    if (!RayObjectsEx(g_Objects2, g_NumObjects2, &ray, 0))
        return 0;
    return RayObjectsEx(g_ObjectsB, g_NumObjectsB, &ray, 0) != 0;
}

// 0x4c3fa0: the same test against the parts of a (all: every part, else
// only those of category 5); the part that blocks the line in hit.
int VisibleParts(OBJECT *a, OBJECT *b, VECTOR *p, VECTOR *q, int h, int all, OBJECT **hit)
{
    int i;
    int r;
    OBJECT **parts;
    HITRAY ray;

    if (hit)
        *hit = 0;
    TERRAIN_TEST(a, b, p, q, h)
    if (MakeRay(&ray, p, q, h))
        return 1;
    RAY_ENDS(ray, a, b)
    if (OBJFIELD(a, 0x220)) {
        parts = (OBJECT **)OBJFIELD(a, 0x21c);
        for (i = 0; i < OBJFIELD(a, 0x220); i++) {
            if (parts[i]->carrier == a || !parts[i]->def)
                continue;
            if (!all && parts[i]->def->category != 5)
                continue;
            if (!RayObjectsEx(parts[i], 1, &ray, all)) {
                if (hit)
                    *hit = parts[i];
                return 0;
            }
        }
    }
    return 1;
}

// 0x4c4140: the same test against the parts of a that have the flag
// 0x40000000 (not of category 1), or else the parts of g_Objects2.
int VisibleParts2(OBJECT *a, OBJECT *b, VECTOR *p, VECTOR *q, int h)
{
    int i;
    int r;
    OBJECT **part;
    HITRAY ray;

    TERRAIN_TEST(a, b, p, q, h)
    if (!MakeRay(&ray, p, q, h)) {
        RAY_ENDS(ray, a, b)
        if (OBJFIELD(a, 0x220)) {
            part = (OBJECT **)OBJFIELD(a, 0x21c);
            for (i = 0; i < OBJFIELD(a, 0x220); i++, part++) {
                if (!(*part)->def || (*part)->def->category == 1
                    || !((*part)->flags & 0x40000000))
                    continue;
                if (!RayObjectsEx(*part, 1, &ray, 1))
                    return 0;
            }
        } else if (!RayParts(g_Objects2, g_NumObjects2, &ray, 1))
            return 0;
    }
    return 1;
}


extern "C" void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out); // 0x560160

#pragma warning(disable: 4035)
// The dot product of two 16.16 vectors (one 64-bit sum), as sight.cpp.
inline int ScanDotV16(VECTOR *a, VECTOR *b)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(a->x, b->x, a->y, b->y, a->z, b->z, 16, 0);
#else
    __asm {
        mov esi, a
        mov edi, b
        mov eax, [esi]
        imul dword ptr [edi]
        mov ebx, eax
        mov eax, [esi + 4]
        mov ecx, edx
        imul dword ptr [edi + 4]
        add ebx, eax
        mov eax, [esi + 8]
        adc ecx, edx
        imul dword ptr [edi + 8]
        add eax, ebx
        adc edx, ecx
        shrd eax, edx, 16
    }
#endif
}

// A row of a 2.22 matrix by a vector, rounded (as sight.cpp).
inline int ScanDotV22R(int *m, VECTOR *v)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(m[0], v->x, m[1], v->y, m[2], v->z, 22, 0x200000);
#else
    __asm {
        mov esi, m
        mov edi, v
        mov eax, [esi]
        imul dword ptr [edi]
        mov ebx, eax
        mov eax, [esi + 4]
        mov ecx, edx
        imul dword ptr [edi + 4]
        add ebx, eax
        mov eax, [esi + 8]
        adc ecx, edx
        imul dword ptr [edi + 8]
        add eax, ebx
        adc edx, ecx
        add eax, 0x200000
        adc edx, 0
        shrd eax, edx, 22
    }
#endif
}

// a * b / c with a 64-bit product.
inline int ScanMulDiv(int a, int b, int c)
{
#ifdef DFSRC_NOASM
    return (int)((__int64)a * b / c);
#else
    __asm {
        mov eax, a
        imul b
        idiv c
    }
#endif
}
#pragma warning(default: 4035)

// The length of a vector (fild, fsqrt, fistp in the FPU), as script.h.
inline int ScanLength3(int x, int y, int z)
{
#ifdef DFSRC_NOASM
    x = dfsrc_length3(x, y, z);
#else
    __asm {
        fild x
        fmul st, st(0)
        fild y
        fmul st, st(0)
        fild z
        fmul st, st(0)
        faddp st(1), st
        faddp st(1), st
        fsqrt
        fistp x
    }
#endif
    return x;
}

// A convex hull of a part of a mesh (0x60 bytes): its planes (nx, ny, nz,
// d) bound the solid space.
struct SCANHULL {
    int kind;                                   // +0x00, 1: solid
    char unknown04[0x48 - 0x04];
    int numplanes;                              // +0x48
    int *planes;                                // +0x4c
    char unknown50[0x60 - 0x50];
};

// A field of a structure at its offset.
#define SCANF(p, T, off) (*(T *)((char *)(p) + (off)))

// The test of the segment s0..s1 (in the space of a part) against the
// hulls of the part: the segment is cut by the planes of each solid hull;
// a hull that holds a part of it gives the point where the line enters it
// (hit) and sets found.
#define SCAN_HULLS(nhulls, hulls)                                             \
    for (h = 0, hull = (hulls); h < (nhulls); h++, hull++) {                  \
        if (hull->kind != 1)                                                  \
            continue;                                                         \
        c1 = s1;                                                              \
        c0 = s0;                                                              \
        for (k = 0, pl = hull->planes; k < hull->numplanes; k++, pl += 4) {   \
            if (!pl)                                                          \
                continue;                                                     \
            d0 = ScanDotV16((VECTOR *)pl, &c0) + pl[3] - ray->unknown40;      \
            d1 = ScanDotV16((VECTOR *)pl, &c1) + pl[3] - ray->unknown40;      \
            if (d0 < 1) {                                                     \
                if (d1 < 1)                                                   \
                    continue;                                                 \
            } else if (d1 > 0)                                                \
                goto nexthull;                                                \
            e0 = abs(d0 + ray->unknown40);                                    \
            e1 = abs(d1 + ray->unknown40) + e0;                               \
            if (!e1)                                                          \
                e1 = 1;                                                       \
            if (d0 + ray->unknown40 < 0) {                                    \
                c1.x = ScanMulDiv(c1.x - c0.x, e0, e1) + c0.x;                \
                c1.y = ScanMulDiv(c1.y - c0.y, e0, e1) + c0.y;                \
                c1.z = ScanMulDiv(c1.z - c0.z, e0, e1) + c0.z;                \
            } else {                                                          \
                c0.x += ScanMulDiv(c1.x - c0.x, e0, e1);                      \
                c0.y += ScanMulDiv(c1.y - c0.y, e0, e1);                      \
                c0.z += ScanMulDiv(c1.z - c0.z, e0, e1);                      \
            }                                                                 \
        }                                                                     \
        found = 1;                                                            \
        hit = c0;                                                             \
    nexthull:;                                                                \
    }

// The end of the line at the hit t of the object i (when flags or the
// object counts), its box and its length.
#define SCAN_HIT(o, i)                                                        \
    if (!((o)->flags & 0x80000000) && !((o)->flags & 8) || flags) {           \
        ray->t = t;                                                           \
        ray->hit = 1;                                                         \
        ray->index = (i);                                                     \
    } else {                                                                  \
        ray->hit = 0;                                                         \
        ray->t = ray->len;                                                    \
        ray->index = 0;                                                       \
    }                                                                         \
    clear = 0;                                                                \
    ray->end.x = FixedMul(t, ray->dir.x) + ray->start.x;                      \
    ray->end.y = FixedMul(t, ray->dir.y) + ray->start.y;                      \
    ray->end.z = FixedMul(t, ray->dir.z) + ray->start.z;                      \
    if (ray->start.x < ray->end.x) {                                          \
        ray->min.x = ray->start.x;                                            \
        ray->max.x = ray->end.x;                                              \
    } else {                                                                  \
        ray->min.x = ray->end.x;                                              \
        ray->max.x = ray->start.x;                                            \
    }                                                                         \
    if (ray->start.y < ray->end.y) {                                          \
        ray->min.y = ray->start.y;                                            \
        ray->max.y = ray->end.y;                                              \
    } else {                                                                  \
        ray->min.y = ray->end.y;                                              \
        ray->max.y = ray->start.y;                                            \
    }                                                                         \
    if (ray->start.z < ray->end.z) {                                          \
        ray->min.z = ray->start.z;                                            \
        ray->max.z = ray->end.z;                                              \
    } else {                                                                  \
        ray->min.z = ray->end.z;                                              \
        ray->max.z = ray->start.z;                                            \
    }                                                                         \
    ray->len = ScanLength3(ray->end.x - ray->start.x, ray->end.y - ray->start.y, \
                           ray->end.z - ray->start.z);                        \
    ray->t = ray->len;

// near: the registers and the stack slots (see RayParts: the same
// changes of wave 4 are here, the parameter objs as the loop pointer and
// the box tests in retail's order; retail has objs in edi, ours in ebx).
// 0x4c42d0: the line ray against the hulls of the parts of the objects
// (the soldiers of category 3 by their place): each object that the line
// hits cuts the line there. Objects with the flags 0x80000000 or 8 count
// as a hit only with flags. 1 when nothing blocks the line, else 0.
int RayObjectsEx(OBJECT *objs, int count, HITRAY *ray, int flags)
{
    int clear;
    int i;
    int r;
    int t;
    int ax, ay, az;
    int dist;
    int found;
    int p;
    int h;
    int k;
    int d0, d1;
    int e0, e1;
    int *pl;
    int *box;
    MODEL *model;
    MESH *mesh;
    MATRIX *mats;
    SCANHULL *hull;
    VECTOR d;
    VECTOR a, b;
    VECTOR s0, s1;
    VECTOR c0, c1;
    VECTOR hit;
    MATRIX inv;

    ray->t = ray->len;
    clear = 1;
    ray->hit = 0;
    for (i = 0; i < count; i++, objs++) {
        if (!objs->def || (objs->flags & 2) || !objs->radius)
            continue;
        if ((objs->flags & 0x80000000) && !flags)
            continue;
        r = objs->radius + ray->unknown40;
        if (ray->min.x > objs->pos.x + r || ray->max.x < objs->pos.x - r)
            continue;
        if (ray->min.y > objs->pos.y + r || ray->max.y < objs->pos.y - r)
            continue;
        if (ray->min.z > objs->pos.z + r || ray->max.z < objs->pos.z - r)
            continue;
        if (objs == ray->from || objs == ray->to || objs == ray->fromholder || objs == ray->toholder)
            continue;
        d.x = objs->pos.x - ray->start.x;
        d.y = objs->pos.y - ray->start.y;
        d.z = objs->pos.z - ray->start.z;
        t = ScanDotV16(&d, &ray->dir);
        if ((ax = abs(FixedMul(t, ray->dir.x) + ray->start.x - objs->pos.x)) > r)
            continue;
        if ((ay = abs(ray->start.y + FixedMul(t, ray->dir.y) - objs->pos.y)) > r)
            continue;
        if ((az = abs(ray->start.z + FixedMul(t, ray->dir.z) - objs->pos.z)) > r)
            continue;
        if ((int)sqrt((double)ax * ax + (double)ay * ay + (double)az * az) > r)
            continue;
        if (objs->def->category == 3) {
            if (ray->from->side == objs->side) {
                dist = ScanLength3(d.x, d.y, d.z);
                if (dist < 0x30000)
                    continue;
                ray->end = objs->pos;
            }
        } else {
            if (!(objs->flags & 8) || (model = (MODEL *)objs->unknown2c) == 0)
                if ((model = objs->model) == 0)
                    continue;
            mesh = model->mesh;
            if (!mesh || !SCANF(mesh, int, 0x60) || !SCANF(mesh, int, 0x58))
                continue;
            mats = model->matrix(mesh, objs, 0);
            if (!mats)
                continue;
            found = 0;
            box = (int *)((char *)mesh->parts + 0x44);
            for (p = 0; p < mesh->numparts; p++, mats++, box += 0x20) {
                if (mats->m[15] & 1)
                    continue;
                InvertMatrix(mats, &inv);
                a.x = inv.m[3] + ray->start.x;
                a.y = ray->start.y + inv.m[7];
                a.z = ray->start.z + inv.m[11];
                s0.x = ScanDotV22R(&inv.m[0], &a);
                s0.y = ScanDotV22R(&inv.m[4], &a);
                s0.z = ScanDotV22R(&inv.m[8], &a);
                b.x = ray->end.x + inv.m[3];
                b.y = ray->end.y + inv.m[7];
                b.z = ray->end.z + inv.m[11];
                s1.x = ScanDotV22R(&inv.m[0], &b);
                s1.y = ScanDotV22R(&inv.m[4], &b);
                s1.z = ScanDotV22R(&inv.m[8], &b);
                if ((box[-1] > s0.x && box[-1] > s1.x) || (s0.x > box[0] && s1.x > box[0])
                    || (box[1] > s0.y && box[1] > s1.y) || (s0.y > box[2] && s1.y > box[2])
                    || (box[3] > s0.z && box[3] > s1.z) || (s0.z > box[4] && s1.z > box[4]))
                    continue;
                SCAN_HULLS(box[-10], (SCANHULL *)box[-9])
                if (found)
                    TransformPoint(mats, &hit, &ray->end);
            }
            if (!found)
                continue;
        }
        SCAN_HIT(objs, i)
    }
    return clear;
}

// near: the frame (retail 0xfc bytes, ours 0xe4: 0x18 bytes of locals
// are missing, for example two vectors) and the registers. The first
// different instruction is 0x4c4c0d (retail loads ray->len to esi after
// `push %esi`, ours to ecx before it); ours also keeps &objs->pos in a
// stack slot (`lea 0x8(%ebx),%edx` at the first box test), retail does
// not. Wave 4 found: the parameter objs is the loop pointer (no local o:
// retail's operands 0x20(%ebx), 0x4(%ebx), 0x24(%ebx) have no bias), and
// the box tests are `ray->max.x < objs->pos.x - r` (retail's `jl`).
// 0x4c4c00: the same test against the hulls of the parts of the objects
// that have the flag 0x40000000 (not of category 1), without the boxes of
// the parts.
int RayParts(OBJECT *objs, int count, HITRAY *ray, int flags)
{
    int clear;
    int i;
    int r;
    int t;
    int ax, ay, az;
    int dist;
    int found;
    int p;
    int h;
    int k;
    int d0, d1;
    int e0, e1;
    int *pl;
    int *part;
    MODEL *model;
    MESH *mesh;
    MATRIX *mats;
    SCANHULL *hull;
    VECTOR d;
    VECTOR a, b;
    VECTOR s0, s1;
    VECTOR c0, c1;
    VECTOR hit;
    MATRIX inv;

    ray->t = ray->len;
    clear = 1;
    ray->hit = 0;
    for (i = 0; i < count; i++, objs++) {
        if (!objs->def || (objs->flags & 2) || !objs->radius)
            continue;
        if ((objs->flags & 0x80000000) && !flags)
            continue;
        if (objs->def->category == 1 || !(objs->flags & 0x40000000))
            continue;
        r = ray->unknown40 + objs->radius;
        if (ray->min.x > objs->pos.x + r || ray->max.x < objs->pos.x - r)
            continue;
        if (ray->min.y > objs->pos.y + r || ray->max.y < objs->pos.y - r)
            continue;
        if (ray->min.z > r + objs->pos.z || ray->max.z < objs->pos.z - r)
            continue;
        if (objs == ray->from || objs == ray->to || objs == ray->fromholder || objs == ray->toholder)
            continue;
        d.x = objs->pos.x - ray->start.x;
        d.y = objs->pos.y - ray->start.y;
        d.z = objs->pos.z - ray->start.z;
        t = ScanDotV16(&d, &ray->dir);
        if ((ax = abs(FixedMul(t, ray->dir.x) + ray->start.x - objs->pos.x)) > r)
            continue;
        if ((ay = abs(FixedMul(t, ray->dir.y) + ray->start.y - objs->pos.y)) > r)
            continue;
        if ((az = abs(FixedMul(t, ray->dir.z) + ray->start.z - objs->pos.z)) > r)
            continue;
        if ((int)sqrt((double)ax * ax + (double)ay * ay + (double)az * az) > r)
            continue;
        if (objs->def->category == 3) {
            if (ray->from->side == objs->side) {
                dist = ScanLength3(d.x, d.y, d.z);
                if (dist < 0x30000)
                    continue;
                ray->end = objs->pos;
            }
        } else {
            if (!(objs->flags & 8) || (model = (MODEL *)objs->unknown2c) == 0)
                if ((model = objs->model) == 0)
                    continue;
            mesh = model->mesh;
            if (!mesh || !SCANF(mesh, int, 0x60) || !SCANF(mesh, int, 0x58))
                continue;
            mats = model->matrix(mesh, objs, 0);
            if (!mats)
                continue;
            found = 0;
            part = (int *)((char *)mesh->parts + 0x1c);
            for (p = 0; p < mesh->numparts; p++, mats++, part += 0x20) {
                if (mats->m[15] & 1)
                    continue;
                InvertMatrix(mats, &inv);
                a.x = inv.m[3] + ray->start.x;
                a.y = inv.m[7] + ray->start.y;
                a.z = inv.m[11] + ray->start.z;
                s0.x = ScanDotV22R(&inv.m[0], &a);
                s0.y = ScanDotV22R(&inv.m[4], &a);
                s0.z = ScanDotV22R(&inv.m[8], &a);
                b.x = ray->end.x + inv.m[3];
                b.y = ray->end.y + inv.m[7];
                b.z = ray->end.z + inv.m[11];
                s1.x = ScanDotV22R(&inv.m[0], &b);
                s1.y = ScanDotV22R(&inv.m[4], &b);
                s1.z = ScanDotV22R(&inv.m[8], &b);
                SCAN_HULLS(part[0], (SCANHULL *)part[1])
                if (found)
                    TransformPoint(mats, &hit, &ray->end);
            }
            if (!found)
                continue;
        }
        SCAN_HIT(objs, i)
    }
    return clear;
}
