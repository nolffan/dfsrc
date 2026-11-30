// bms.cpp -- the soldiers of the map (.bms): their behaviour, their aim,
// the reactions to the hits, the carried objects.
// Reconstructed for dfsrc from dfbhd.exe (0x472270..0x485120). The name of
// the file is ours; it includes <string> (the guard 0x485100 ends it).

#include <math.h>
#include <string.h>
#include <string>
#include "objtype.h"
#include "world.h"

extern "C" {
void SoldierUpdate2(OBJECT *obj);                            // 0x477350
VECTOR *AimPoint(OBJECT *obj, int a, int b, int dist);       // 0x480820
void AnimStep(void *state, int anim, OBJECT *obj);           // 0x413f30 (animmap.c)
int MoveSoldier(OBJECT *obj, int a, int b);                  // 0x473600
void ObjectNop(OBJECT *obj);                                 // 0x5382e0 (an empty function, folded)
void MoveObjectEffect(OBJECT *obj);                          // 0x55ccf0 (ptlfiles.cpp)
void Unknown535110(int index, OBJECT *obj);                  // 0x535110 (shadow.cpp?)
void SetInstPos(int index, OBJECT *obj);                     // 0x4f69c0 (grm.cpp: a GRMPOS *)
void UpdateObjectsLate(void);
int Unknown474f00(void *ray, int *dist, int a, OBJECT *obj);  // 0x474f00
void FindStaticHit(VECTOR *pos, int *plane, int *hit);
void AnimMove(OBJECT *obj);

void Unknown472440(OBJECT *obj);                             // 0x472440
void UnuseNode(OBJECT *obj);                                 // 0x407320 (ainode.cpp)
int BoneAnim(int anim, FMATRIX *m, GMODEL *model);           // 0x413a40 (animmap.c)
FMATRIX *FMulMatrix(FMATRIX *a, FMATRIX *b);                 // 0x55d780

void ResetObjects(void);
void SoldierHit(OBJECT *obj, char *round, OBJECT *src);
void ResetSoldierPath(OBJECT *obj);
void AttachTo(OBJECT *obj, int id);
MATRIX *TargetPlace(OBJECT *obj, int unused, PLACE *place, OBJECT **target);
VECTOR *AimTarget(OBJECT *obj, int dist, int dyaw, int dpitch);
void EyePlace(PLACE *out, OBJECT *obj, char *cam);            // 0x488450 (waypoint.cpp)
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void CopyMatrix(MATRIX *dst, MATRIX *src);                   // 0x55e450
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
void Unknown4f6080(PLACE *eye, VECTOR *in, VECTOR *out);     // 0x4f6080
void Unknown543350(PLACE *eye, VECTOR *in, VECTOR *out);     // 0x543350
void BoneMatricesAt(FMATRIX *m, FMATRIX *f, GMODEL *model, int anim);
void PointPlace(PLACE *out, OBJECT *obj, unsigned char point);
void BoneMatrices(FMATRIX *m, OBJECT *obj, int a, int b, int c); // 0x484150
void MatrixFromF(MATRIX *m, FMATRIX *from);                  // 0x55d4e0
void VehicleEye(PLACE *out, int a, MATRIX *m, OBJECT *vehicle, void *cam, int b); // 0x4d3f30
void FaceTo(OBJECT *obj, VECTOR *p);
void SoldierInit2(OBJECT *obj);
int CarriedObject(OBJECT *obj);
int DropCarried(OBJECT *obj, int what);
void Unknown480990(OBJECT *obj, int a, int b);
void SkipAnimation(OBJECT *obj);
int SoldierFlag212(OBJECT *obj);
void SetSoldierGoal(OBJECT *obj, VECTOR *goal);
}

extern PLAYERSTATE g_PlayerState;                            // 0x96c290
extern OBJECT *g_Objects;                                    // 0x715900
extern int g_NumObjects;                                     // 0x683f10
extern OBJECT *g_Objects2;                                   // 0x715908
extern int g_NumObjects2;                                    // 0x683f14
extern int g_Unknown7c72bc;                                  // 0x7c72bc
extern int g_Network;                                        // 0x9f2194
extern int g_ShadowDetail;                                   // 0x9f20c4 (shadow.cpp)

// The test of a point against the static objects (0x20 bytes).
struct STATICRAY {
    VECTOR pos;                                 // +0x00
    char unknown0c[0x20 - 0x0c];
};

int g_HitUnknown961640;                                      // 0x961640
int g_HitPlane[4];                                           // 0x96165c
int g_HitObject;                                             // 0x63c064 (.data)

extern OBJECT *g_ObjectsB;                                   // 0x715904
extern int g_NumObjectsB;                                    // 0x70dddc

int g_962270;                                                // 0x962270
int g_962274;                                                // 0x962274
MATRIX g_AimMatrix;                                          // 0x965160
MATRIX g_AimMatrix2;                                         // 0x9651a0
extern VECTOR g_AimPoint;                                    // 0xa034f8
extern VECTOR g_AimPoint2;                                   // 0xa03504

// 0x4742a0: all the objects of the map that are not static (flag 2) are
// started again.
void ResetObjects(void)
{
    OBJECT *o;
    int i;

    g_962270 = 0;
    g_962274 = 0;
    o = g_Objects;
    for (i = 0; i < g_NumObjects; i++, o++) {
        if (o->used && !(o->flags & 2))
            Unknown472440(o);
    }
    o = g_ObjectsB;
    for (i = 0; i < g_NumObjectsB; i++, o++) {
        if (o->used && !(o->flags & 2))
            Unknown472440(o);
    }
}

// 0x4758c0: obj is hit by src (a round of the class 3 makes the view of
// the player shake).
void SoldierHit(OBJECT *obj, char *round, OBJECT *src)
{
    if (round && round[0xc9] == 3 && obj == g_PlayerState.player && FIELD(&g_PlayerState, 0x198, int) < 0x80)
        FIELD(&g_PlayerState, 0x198, int) = 0x80;
    if (obj != src) {
        FIELD(obj, 0x213, char) = 1;
        if (FIELD(obj, 0x1b0, int) < 0x19)
            FIELD(obj, 0x1b0, int) += 10;
        FIELD(obj, 0x1ac, OBJECT *) = src;
    }
}

// 0x475a30: obj turns to the point p.
void FaceTo(OBJECT *obj, VECTOR *p)
{
    obj->wantyaw = (int)(atan2((double)(p->y - obj->pos.y), (double)(p->x - obj->pos.x)) * RAD2ANGLE);
}

// 0x4759c0: obj has no path of AI nodes.
// near: retail sets its zero register before the constant 0xffff.
void ResetSoldierPath(OBJECT *obj)
{
    OBJINFO *info;

    info = obj->info;
    UnuseNode(obj);
    info->ainode = 0xffff;
    info->lastainode = 0xffff;
    FIELD(info, 0x154, short) = 0;
    info->pathindex = 0;
    FIELD(info, 0x160, int) = 0;
    FIELD(info, 0x168, int) = 0;
    FIELD(info, 0x16c, int) = 0;
    FIELD(info, 0x170, int) = 0;
    obj->flags &= ~0x400000;
    FIELD(info, 0x178, int) = 0;
}

// 0x4753a0: the plane (four ints) of the static object (category 5) that
// pos hits, and its number.
// near: our compiler keeps the zero in ebx for the test of the count
// (retail: ecx for the stores, test for the count).
void FindStaticHit(VECTOR *pos, int *plane, int *hit)
{
    int i;
    OBJECT *o;
    int dist;
    STATICRAY r;

    r.pos = *pos;
    g_HitPlane[0] = 0;
    g_HitPlane[1] = 0;
    g_HitPlane[2] = 0;
    dist = 0x8000;
    g_HitPlane[3] = 0;
    g_HitObject = 0;
    g_HitUnknown961640 = 0;
    o = g_Objects2;
    for (i = 0; i < g_NumObjects2; i++, o++)
        if (o->def && o->def->category == 5)
            Unknown474f00(&r, &dist, 1, o);
    plane[0] = g_HitPlane[0];
    plane[1] = g_HitPlane[1];
    plane[2] = g_HitPlane[2];
    plane[3] = g_HitPlane[3];
    *hit = g_HitObject;
}

// 0x475920: obj is attached to the static thing with the path id id, at
// its user point "attach" (the last one); 0 detaches it.
// near: retail keeps the name pointer in the slot of id and j in ebx.
void AttachTo(OBJECT *obj, int id)
{
    int j;
    int i;
    OBJECT *o;
    MODEL *m;
    char *name;

    j = 0;
    if (id) {
        o = g_ObjectsB;
        for (i = 0; i < g_NumObjectsB; i++, o++) {
            if (o->pathid == id) {
                m = o->model;
                for (name = (char *)m->points + 0x20; j < m->numpoints; j++, name += 0x30) {
                    if (!_stricmp(name, "attach")) {
                        FIELD(obj, 0x20c, char) = (char)j + 1;
                        obj->unknown1e0 = (int)o;
                    }
                }
                return;
            }
        }
    } else
        obj->unknown1e0 = 0;
}

// 0x477310
void SoldierInit2(OBJECT *obj)
{
    OBJINFO *info;

    info = obj->info;
    FIELD(info, 0xa4, int) = 0x12c0000;
    FIELD(info, 0xa8, int) = 0x12c0000;
    FIELD(info, 0xac, int) = 0x12c0000;
    info->path = 0x7e;
    SoldierUpdate2(obj);
}

// 0x47c8b0: the object that obj carries.
int CarriedObject(OBJECT *obj)
{
    return obj->unknown1e0;
}

// 0x47ca40: obj drops what it carries if it is what.
int DropCarried(OBJECT *obj, int what)
{
    if (!obj)
        return 0;
    if (!obj->info)
        return 0;
    if (!obj->unknown1e0)
        return 0;
    if (obj->unknown1e0 != what)
        return 0;
    obj->info->flags &= ~2;
    obj->unknown1e0 = 0;
    FIELD(obj, 0x20c, char) = 0;
    return 1;
}

// A function of an object with the object only.
typedef void (*OBJFN1)(OBJECT *obj);

// 0x480340: the late update of each object (OBJECT+0x228; the player's
// only in a network game), the move of its effect and of its positions
// for the renderer (OBJECT+0x15a with shadows, +0x15c).
void UpdateObjectsLate(void)
{
    OBJECT *o;
    int i;
    OBJFN1 fn;

    if (g_Unknown7c72bc || !g_PlayerState.player)
        return;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
        if (o == g_PlayerState.player && !g_Network)
            continue;
        fn = FIELD(o, 0x228, OBJFN1);
        if (fn == ObjectNop || !fn)
            continue;
        fn(o);
        if (o->effect)
            MoveObjectEffect(o);
        if (g_ShadowDetail > 0 && FIELD(o, 0x15a, unsigned short))
            Unknown535110(FIELD(o, 0x15a, unsigned short), o);
        if (FIELD(o, 0x15c, unsigned short))
            SetInstPos(FIELD(o, 0x15c, unsigned short), o);
    }
}

// 0x480410: the place and the target of obj (OBJINFO+0x5c).
// near: registers (eax and ecx exchanged in the last store).
MATRIX *TargetPlace(OBJECT *obj, int unused, PLACE *place, OBJECT **target)
{
    if (!obj)
        return 0;
    if (obj->info) {
        if (place && obj->info->target)
            *place = obj->info->target->place;
        if (target)
            *target = obj->info->target;
    }
    return &g_AimMatrix2;
}

#pragma auto_inline(off)
// 0x480820: the point at dist in the direction of the eye of obj; unless
// keep, it is moved to what blocks the line. Retail does not inline it
// into Unknown480990 (0x480990).
VECTOR *AimPoint(OBJECT *obj, int keep, int b, int dist)
{
    PLACE eye;
    VECTOR v;

    EyePlace(&eye, obj, FIELD(obj, 0xdc, char *));
    PlaceMatrix(&g_AimMatrix, &eye);
    g_AimPoint2.x = 0;
    g_AimPoint2.y = 0;
    g_AimPoint2.z = 0;
    v.x = dist;
    v.y = 0;
    v.z = 0;
    CopyMatrix(&g_AimMatrix2, &g_AimMatrix);
    TransformPoint(&g_AimMatrix, &v, &g_AimPoint);
    if (!keep) {
        Unknown4f6080(&eye, &g_AimPoint, &g_AimPoint);
        Unknown543350(&eye, &g_AimPoint, &g_AimPoint);
    }
    return &g_AimPoint;
}
#pragma auto_inline(on)

// 0x4808d0: the point at dist in the direction of the eye of obj (turned
// by dyaw and dpitch).
VECTOR *AimTarget(OBJECT *obj, int dist, int dyaw, int dpitch)
{
    PLACE eye;
    VECTOR v;

    EyePlace(&eye, obj, FIELD(obj, 0xdc, char *));
    eye.angle.x += dyaw;
    eye.angle.y += dpitch;
    PlaceMatrix(&g_AimMatrix, &eye);
    g_AimPoint2.x = 0;
    g_AimPoint2.y = 0;
    g_AimPoint2.z = 0;
    v.x = dist;
    v.y = 0;
    v.z = 0;
    CopyMatrix(&g_AimMatrix2, &g_AimMatrix);
    TransformPoint(&g_AimMatrix, &v, &g_AimPoint);
    Unknown4f6080(&eye, &g_AimPoint, &g_AimPoint);
    if (!(obj->flags & 0x10))
        Unknown543350(&eye, &g_AimPoint, &g_AimPoint);
    return &g_AimPoint;
}

// 0x480990
void Unknown480990(OBJECT *obj, int a, int b)
{
    AimPoint(obj, a, b, 0x2ee0000);
}

// 0x4809b0: 186 steps of the animation of obj (OBJECT+0x27c).
void SkipAnimation(OBJECT *obj)
{
    int i;
    char state[0x14];

    if (obj && FIELD(obj, 0x27c, int)) {
        for (i = 0xba; i; i--)
            AnimStep(state, FIELD(obj, 0x27c, int), obj);
    }
}

// 0x481090: one step of the animation of obj (OBJECT+0x27c) that moves it
// up and down; it stays on what is under it.
// near: our compiler joins the first add and the sub of pos.z (retail
// stores the add, then subtracts in memory).
void AnimMove(OBJECT *obj)
{
    int h;
    int step[5];

    if (obj->info && FIELD(obj, 0x27c, int)) {
        AnimStep(step, FIELD(obj, 0x27c, int), obj);
        obj->pos.z += step[2];
        FIELD(obj, 0x217, char) = 0;
        obj->pos.z -= step[3];
        h = MoveSoldier(obj, step[3], step[4]);
        obj->pos.z += step[3];
        FIELD(obj, 0x217, char) = 0;
        if (h < 0x10000)
            obj->pos.z -= h;
    }
}

// 0x481320
int SoldierFlag212(OBJECT *obj)
{
    return FIELD(obj, 0x212, unsigned char);
}

// 0x484f90: the goal of obj.
void SetSoldierGoal(OBJECT *obj, VECTOR *goal)
{
    FIELD(obj, 0x1dc, int) = 0;
    FIELD(obj, 0x1c0, VECTOR) = *goal;
}

// 0x484e20: the matrices of the bones of model in the animation anim, in
// the place f.
void BoneMatricesAt(FMATRIX *m, FMATRIX *f, GMODEL *model, int anim)
{
    int n;
    int i;

    n = BoneAnim(anim, m, model);
    for (i = n; i < model->numparts; i++)
        m[i] = *f;
    for (i = 0; i < model->numparts; i++)
        m[i] = *FMulMatrix(&m[i], f);
}

// 0x484eb0: the place of the user point point (its index + 1) of the
// model of obj, with the angles of obj; the eye in a vehicle; or the
// place of obj.
void PointPlace(PLACE *out, OBJECT *obj, unsigned char point)
{
    char *up;
    MODEL *model;
    MATRIX m;
    MATRIX m2;
    FMATRIX fm[64];

    if (obj->attached) {
        VehicleEye(out, 0, &m2, obj->attached, 0, 0);
        return;
    }
    model = obj->model;
    if (point && model && model->points) {
        up = (char *)&model->points[point - 1];
        BoneMatrices(fm, obj, 0, 0, 0);
        MatrixFromF(&m, &fm[FIELD(up, 0x18, int)]);
        out->pos.x = FIELD(up, 0, int);
        out->pos.y = FIELD(up, 4, int);
        out->pos.z = FIELD(up, 8, int);
        TransformPoint(&m, &out->pos, &out->pos);
        out->angle.x = obj->yaw;
        out->angle.y = obj->pitch;
        out->angle.z = obj->roll;
        return;
    }
    *out = obj->place;
}
