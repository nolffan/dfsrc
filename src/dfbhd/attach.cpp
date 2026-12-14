// attach.cpp -- the AI of the vehicles (OBJECT+0x34): their states, the
// take-off and the landing ("attach").
// Reconstructed for dfsrc from dfbhd.exe (0x44c380..0x450a00).

#include "dfint.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "dialog.h"
#include "trigger.h"
#include "game.h"
#include "sky.h"
#include "player.h"
#include "world.h"
#include <d3d8.h>
#include <d3dx8math.h>


extern int g_Frame;                                          // 0x9f374c
extern PATH g_Paths[];                                       // 0x70fff0
extern int g_6262d8;                                         // 0x6262d8, the turn of the next plane

extern "C" {
int HeightAt(OBJECT *obj, int a, int b, int c, int d, int e); // 0x47fd80
int Unknown53fb90(int x, int y);                             // 0x53fb90
int GroundHeight(int x, int y);                              // 0x5409a0
int Unknown44d360(OBJECT *obj, int a);                       // 0x44d360
int VehOrderCommand(OBJECT *obj, int *msg);                  // 0x44d6d0
int VehLinkCommand(OBJECT *obj, int *msg);                   // 0x44d9f0
void Unknown450630(OBJECT *obj);                             // 0x450630
OBJECT *FindPlaneTarget(OBJECT *obj);                        // 0x44de30
void PlaneFollowPath(OBJECT *obj, VEHAI *ai);                // 0x44dbf0
int Unknown44d450(VEHPATH *p, OBJECT *obj);                  // 0x44d450
int UserPointPlace(OBJECT *obj, char *name, VECTOR *pos, int a); // 0x4801f0
void DrawRope(OBJECT *obj);                                  // 0x44c380
void VehicleFollowLink(OBJECT *obj);                         // 0x450070
}

extern "C" char g_Camera[];                                  // 0x715930 (render.cpp)
#define g_EyePos (*(VECTOR *)(g_Camera + 0x04))             // 0x715934
extern "C" {
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750 (fixmath.cpp)
void VecToD3D(D3DVECTOR *out, VECTOR *v);                    // 0x55d5d0 (fixmath.cpp)
void DrawWakePrims(int type, void *verts, unsigned count);   // 0x4ebd70 (wake.cpp)
}
// glib.cpp (C++ linkage)
class GMaterial;
IDirect3DDevice8 *Ghw_GetDevice();                           // 0x5aaf80
void Ghw_SetBlendMode(DWORD mode);                           // 0x5aabf0
GMaterial *Ghw_GetMaterial(int which);                       // 0x5a92e0
int Ghw_SelectMaterial(GMaterial *m, DWORD flags);           // 0x5a9ca0

// A vertex of the rope (0x24 bytes, the format 0x2c2 of DrawWakePrims).
struct ROPEVERT {
    float x, y, z;
    DWORD diffuse;
    DWORD specular;
    float u1, v1, u2, v2;
};

// The unit vector of v (0 when v is 0).
inline void RopeNormalize(D3DXVECTOR3 *v)
{
    float l = (float)sqrt(v->x * v->x + v->y * v->y + v->z * v->z);

    if (l != 0.0f) {
        double inv = 1.0f / l;

        v->x *= inv;
        v->y *= inv;
        v->z *= inv;
    } else {
        v->y = 0.0f;
        v->x = 0.0f;
        v->z = 0.0f;
    }
}

// near: retail's size and frame; two schedule differences are left. (1) In
// the first loop retail does `add %ebx,%ecx` (the end of `dy +=`) before
// `sar $0xf,%edi` (the `sy >> 15` of the next statement); ours after it.
// (2) In the second RopeNormalize retail has `fld %st(0); fmuls x` for the
// x product; ours `flds x; fmul %st(1),%st` (as the first one, which is
// correct). Tried for (1): `cs + sn`, `dx = dx - ...`, the two last
// statements as one comma expression, a local for the sum or for the
// second FixedMul22 (the slots change). Tried for (2): `inv * v->x`, the
// normalise written in the function (VC6 gives the same product and
// changes the cross product), each normalise after its own difference.
// The names sy, cy, sn, cs give retail's slots (s1, c1, s2, c2 do not).
// 0x44c380: the rope of a helicopter (from its "attach" point): 30 points
// that sway with the time and the turn of the helicopter, drawn as a strip
// of 58 vertices that faces the eye (the array has space for 60).
void DrawRope(OBJECT *obj)
{
    IDirect3DDevice8 *dev;
    VEHAI *ai;
    int n;
    int dx, dy;
    int cs, sn, cy, sy;
    int i, h;
    float t;
    double d1, d2, d3, d4;
    VECTOR *p;
    VECTOR pt;
    VECTOR pts[30];
    D3DXVECTOR3 eye, a, b, n1, n2, c, c2v;
    D3DXMATRIX ident;
    ROPEVERT verts[60];
    ROPEVERT *v;

    dev = Ghw_GetDevice();
    ai = VEHAI_OF(obj);
    n = OBJ_FIELD(ai, int, 0x1c8) * 2 / 3;
    t = (float)(g_Frame * 4) * 0.00390625f;
    dx = 0;
    dy = 0;
    SinCos(obj->place.angle.x, &sy, &cy);
    SinCos(g_Frame << 27, &sn, &cs);
    UserPointPlace(obj, "attach", &pt, 0);
    { double td = t;
    d1 = td * 4.1;
    d2 = td * 6.1;
    d3 = td * 5.1;
    d4 = td * 7.1; }
    for (i = 0; i < 30; i++) {
        float fi;
        int m;

        pts[i].z = pt.z - i * n;
        if (i) {
            h = i >> 1;
            pts[i].z -= (int)(cos(t * 4.5 + h) * -3224.0);
        }
        if (pts[i].z > OBJ_FIELD(ai, int, 0x228)) {
            dx = 0;
            dy = 0;
        }
        pts[i].x = ((dx >> 8) * (n >> 7) * i >> 5) + pt.x;
        pts[i].y = ((dy >> 8) * (n >> 7) * i >> 5) + pt.y;
        m = FixedMul22(cy >> 13, sn);
        fi = (float)i;
        dx += (int)(sin(fi * 0.41f + d1) * 3224.0) - (cy >> 10)
            - (int)(cos(fi * 0.31f + d2) * -4224.0) - m;
        dy += (int)(cos(fi * 0.36f + d3) * 4224.0) - (sy >> 10)
            - (int)(sin(fi * 0.21f + d4) * -3224.0) - FixedMul22(sy >> 13, cs);
        dx -= FixedMul22(sy >> 15, sn + cs);
        dy -= FixedMul22(cy >> 15, cs - sn);
    }
    v = verts;
    VecToD3D(&eye, &g_EyePos);
    p = &pts[1];
    for (i = 29; i; i--, p++) {
        VecToD3D(&a, p - 1);
        VecToD3D(&b, p);
        n1 = a - eye;
        n2 = b - a;
        RopeNormalize(&n1);
        RopeNormalize(&n2);
        D3DXVec3Cross(&c, &n1, &n2);
        c2v = c;
        v->diffuse = 0;
        c2v *= 0.05f;
        v->x = a.x + c2v.x;
        v->y = a.y + c2v.y;
        v->z = a.z + c2v.z;
        v++;
        v->diffuse = 0;
        v->x = a.x - c2v.x;
        v->y = a.y - c2v.y;
        v->z = a.z - c2v.z;
        v++;
    }
    D3DXMatrixIdentity(&ident);
    dev->SetTransform(D3DTS_WORLD, &ident);
    Ghw_SetBlendMode(0);
    Ghw_SelectMaterial(Ghw_GetMaterial(1), 0x10420000);
    DrawWakePrims(5, verts, 58);
}

// 0x44c910: the two blends of a vehicle (+0x1c8: mode +0x1b8, step
// +0x1c0) run to 0x10000 or 0, and the height of its "attach" point bobs.
void VehicleBob(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    VECTOR v;
    float t;
    int *p;
    int i;
    int n;

    if (!ai)
        return;
    for (i = 2, p = &OBJ_FIELD(ai, int, 0x1c8); i; i--, p++) {
        if (!p[-4])
            continue;
        if (p[-4] == 1) {
            if ((*p += p[-2]) > 0x10000) {
                *p = 0x10000;
                p[-4] = 0;
            }
        } else if ((*p -= p[-2]) < 0) {
            *p = 0;
            p[-4] = 0;
        }
    }
    ai = VEHAI_OF(obj);                         // read again: the loop can change it
    n = OBJ_FIELD(ai, int, 0x1c8) * 2 / 3;
    t = (float)(g_Frame * 4) * 0.00390625f;
    UserPointPlace(obj, "attach", &v, 0);
    OBJ_FIELD(ai, int, 0x228) = OBJ_FIELD(ai, int, 0x230);
    OBJ_FIELD(ai, int, 0x230) = v.z;
    OBJ_FIELD(ai, int, 0x22c) = (int)(cos(t * 4.1 + 14.0) * 3224.0) - n * 28 + v.z;
}

// 0x44ca10
void ClearAI98(VEHAI *ai, int flag)
{
    if (flag == 0)
        ai->unknown98 = 0;
}

extern "C" {
OBJECT *AttachScan(OBJECT *obj);                             // 0x44ca30
DFINT ScanTarget(SCAN *scan, OBJECT *obj, BEARING *bearing);   // 0x4c3480
}

extern int g_CtrlRegs[256];                                  // 0xb5baf4 (lod.cpp)
#define g_b5bbc0 (*(unsigned int *)&g_CtrlRegs[51])          // 0xb5bbc0
#define g_b5bbc4 (*(unsigned int *)&g_CtrlRegs[52])          // 0xb5bbc4
#define g_b5bbe4 (*(unsigned int *)&g_CtrlRegs[60])          // 0xb5bbe4
#define g_b5bbe8 (*(unsigned int *)&g_CtrlRegs[61])          // 0xb5bbe8
OBJECT *g_858d14;                                            // 0x858d14, the target moves ahead by this distance for one scan
struct MESHSET;
extern "C" {
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
void PointAhead(VECTOR *out, PLACE *place, DFINT dist);        // 0x560340 (fixmath.cpp)
void RotateMatrix(MATRIX *m, int yaw, int pitch, int roll);  // 0x55fe00
void MatrixToPlace(PLACE *place, MATRIX *m);                 // 0x55e450
FMATRIX *AnimateParts(MESHSET *set, FMATRIX *mats, int a);   // 0x4fd850 (mdtcache.cpp)
void MatrixFromF(MATRIX *m, FMATRIX *from);                  // 0x55d4e0 (fixmath.cpp)
void FPlaceMatrix(FMATRIX *m, PLACE *place);                 // 0x55db60 (fixmath.cpp)
int VehWeaponAim(OBJECT *obj, PLACE *out, unsigned int n, char **pts, char *wd, int idx, int alt); // 0x44cb30
}

// The turret of a vehicle shows the aim: the control registers of the
// model (the type 2 or 1 of the plane).
#define SETAIMREGS(ai) \
    t = OBJ_FIELD((ai)->def, int, 0x10); \
    if (t == 2) { \
        g_b5bbe4 = OBJ_FIELD(ai, unsigned int, 0x1dc) >> 16; \
        g_b5bbe8 = OBJ_FIELD(ai, unsigned int, 0x1e0) >> 16; \
    } else if (t == 1) { \
        g_b5bbc0 = OBJ_FIELD(ai, unsigned int, 0x1dc) >> 16; \
        g_b5bbc4 = OBJ_FIELD(ai, unsigned int, 0x1e0) >> 16; \
    }

// 0x44cb30: the place of a weapon of a vehicle (wd: its definition) and
// its aim at the target: out is the place of the user point (one of the
// n points, by idx or in turn) and its angles; the turret (VEHAI +0x1d0,
// +0x1e8) turns to the target at once, or by steps (the flags 2 and 4 of
// wd +0x14: 0 while it turns). 0: no target, or out of the field of the
// weapon. With a model, the place of the point follows the turret.
// near: registers and the order of the first loads.
int VehWeaponAim(OBJECT *obj, PLACE *out, unsigned int n, char **pts, char *wd, int idx, int alt)
{
    VEHAI *ai;
    OBJECT *target;
    char *pt;
    char *model;
    char *def;
    char *part;
    PLACE *pl;
    unsigned int k;
    unsigned int a, lim;
    int fl, d, t, i;
    OBJECT *r;
    VECTOR v;
    VECTOR ahead;
    SCAN scan;
    BEARING b;
    PLACE p2;
    MATRIX m;
    PLACE pz;
    PLACE save;
    FMATRIX mats[65];

    ai = VEHAI_OF(obj);
    target = ai->target;
    pt = 0;
    model = 0;
    if (!(OBJ_FIELD(wd, unsigned char, 0x14) & 0x18) && !target)
        return 0;
    def = ai->def;
    OBJ_FIELD(ai, char, 0x314) = 0;
    if (n) {
        if (idx > 0) {
            k = idx % (int)n;
        } else {
            if (!OBJ_FIELD(ai, int, 0x1b0))
                OBJ_FIELD(ai, int, 0x1b0) = -1;
            k = OBJ_FIELD(ai, unsigned int, 0x1b0) % n;
            OBJ_FIELD(ai, unsigned int, 0x1b0)--;
        }
        OBJ_FIELD(ai, char, 0x314) = (char)k | 0x80;
        pt = pts[k];
        idx = OBJ_FIELD(pt, int, 0x18);
        model = (char *)obj->model;
        part = OBJ_FIELD(OBJ_FIELD(model, char *, 0x84), char *, 0x4c) + idx * 0x80;
        pl = &obj->place;
        PlaceMatrix(&m, pl);
        if (OBJ_FIELD(wd, unsigned char, 0x14) & 1)
            v = OBJ_FIELD(part, VECTOR, 0x34);
        else
            v = *(VECTOR *)pt;
        TransformPoint(&m, &v, &v);
        out->pos.x = v.x;
        out->pos.y = v.y;
        out->pos.z = v.z;
    } else {
        pl = &obj->place;
        PlaceMatrix(&m, pl);
        out->pos.z += 0x20000;
        idx = 0;
    }
    out->angle.x += OBJ_FIELD(wd, int, 0x18);
    fl = OBJ_FIELD(wd, int, 0x14) & 0x10;
    if (!fl && !(OBJ_FIELD(wd, unsigned char, 0x14) & 8)) {
        scan.place = out;
        scan.self = obj;
        scan.kind = 0;
        scan.side = 0;
        if (OBJ_FIELD(ai->def, int, 0x10) == 1) {
            scan.range2 = OBJ_FIELD(def, int, 0x44);
            scan.range1 = OBJ_FIELD(def, int, 0x4c);
            scan.fov2 = OBJ_FIELD(def, int, 0x40);
            scan.fov1 = OBJ_FIELD(def, int, 0x48);
        } else {
            scan.range2 = OBJ_FIELD(def, int, 0x44);
            scan.range1 = OBJ_FIELD(def, int, 0x4c);
            scan.fov2 = OBJ_FIELD(def, int, 0x40);
            scan.fov1 = OBJ_FIELD(def, int, 0x48);
        }
        scan.fov4 = OBJ_FIELD(wd, int, 0x0c);
        scan.flags = 0x6f;
        if (alt)
            scan.flags = 0x806f;
        if (g_858d14) {
            save = target->place;
            memset(&pz, 0, sizeof(pz));
            ahead.x = 0;
            ahead.y = 0;
            ahead.z = 0;
            pz.angle.x = obj->yaw;
            PointAhead(&ahead, &pz, (DFINT)g_858d14);
            target->pos.x += ahead.x;
            target->pos.y += ahead.y;
            target->pos.z += ahead.z;
        }
        r = (OBJECT *)ScanTarget(&scan, target, &b);
        if (!r) {
            if (g_858d14) {
                target->place = save;
                g_858d14 = 0;
            }
            return 0;
        }
        if (g_858d14) {
            target->place = save;
            g_858d14 = 0;
        }
        RotateMatrix(&m, b.yaw, b.pitch, 0);
        MatrixToPlace(&p2, &m);
        out->angle = p2.angle;
        a = (unsigned int)b.yaw >> 24;
        if (a >= 0x80)
            a = 0x100 - a;
        lim = (OBJ_FIELD(wd, int, 0x0c) | 0x2000000) >> 25;
        if (a > lim)
            return 0;
        a = (unsigned int)b.pitch >> 24;
        if (a >= 0x80)
            a = 0x100 - a;
        if (a > lim)
            return 0;
        if (!(OBJ_FIELD(wd, unsigned char, 0x14) & 1))
            return 1;
        OBJ_FIELD(ai, BEARING, 0x1e8) = b;
        OBJ_FIELD(ai, int, 0x1f4) = -1 - b.yaw;
        OBJ_FIELD(ai, int, 0x1f4) -= OBJ_FIELD(wd, int, 0x18);
        fl = OBJ_FIELD(wd, int, 0x14);
        if (!(fl & 2) && !(fl & 4)) {
            OBJ_FIELD(ai, PLACE, 0x1d0) = OBJ_FIELD(ai, PLACE, 0x1e8);
        } else {
            d = OBJ_FIELD(ai, int, 0x1f4) - OBJ_FIELD(ai, int, 0x1dc);
            if (fl & 2) {
                if (abs(d) >= ai->mode * 0x18c6318) {
                    if (d > 0)
                        OBJ_FIELD(ai, int, 0x1dc) += 0x2108421;
                    else
                        OBJ_FIELD(ai, int, 0x1dc) -= 0x2108421;
                    return 0;
                }
                OBJ_FIELD(ai, PLACE, 0x1d0) = OBJ_FIELD(ai, PLACE, 0x1e8);
            } else if (fl & 4) {
                if (abs(d) >= ai->mode * 0x318c631) {
                    if (d > 0)
                        OBJ_FIELD(ai, int, 0x1dc) += 0x4210842;
                    else
                        OBJ_FIELD(ai, int, 0x1dc) -= 0x4210842;
                    return 0;
                }
                OBJ_FIELD(ai, PLACE, 0x1d0) = OBJ_FIELD(ai, PLACE, 0x1e8);
            }
        }
        SETAIMREGS(ai);
        if (!model)
            return 1;
        FPlaceMatrix(&mats[0], pl);
        for (i = 1; i < OBJ_FIELD(OBJ_FIELD(model, char *, 0x90), int, 0x10); i++)
            mats[i] = mats[0];
    } else {
        if (fl)
            out->angle.y += 0xe0000020;
        else
            out->angle.y += OBJ_FIELD(ai, int, 0x318);
        if (!(OBJ_FIELD(wd, unsigned char, 0x14) & 1))
            return 1;
        OBJ_FIELD(ai, PLACE, 0x1e8) = *out;
        OBJ_FIELD(ai, int, 0x1f4) = -1 - out->angle.x;
        OBJ_FIELD(ai, int, 0x1f4) -= OBJ_FIELD(wd, int, 0x18);
        OBJ_FIELD(ai, PLACE, 0x1d0) = OBJ_FIELD(ai, PLACE, 0x1e8);
        SETAIMREGS(ai);
        if (!model)
            return 1;
        FPlaceMatrix(&mats[0], pl);
        for (i = 1; i < OBJ_FIELD(OBJ_FIELD(model, char *, 0x90), int, 0x10); i++)
            mats[i] = mats[0];
    }
    MatrixFromF(&m, AnimateParts(OBJ_FIELD(model, MESHSET *, 0x90), mats, 0) + idx);
    v = *(VECTOR *)pt;
    TransformPoint(&m, &v, &v);
    out->pos.x = v.x;
    out->pos.y = v.y;
    out->pos.z = v.z;
    return 1;
}

// 0x44ca30: near: retail reads obj again for the second result (1 byte;
// registers). The type of the plane is tested with two equal branches.
// Also retail loads the type into esi before the four loads of def (ours
// loads it into ecx after the first one). Tried: the type loaded after
// the loads of def, the test without the local type, "type != 1", the
// arms of the d8 test the other way round, ternaries for w1 and w2, w1
// before the test, a local for ai->def in the test, the copy of the
// place before scan.self (all worse or the same).
// Tests that the target of a vehicle is in the view of its first
// weapon (if it has one; else the vehicle itself is returned), or of its
// second one (turned with the vehicle).
OBJECT *AttachScan(OBJECT *obj)
{
    OBJECT *target;
    PLACE pl;
    BEARING b;
    SCAN scan;
    VEHAI *ai;
    char *def;
    char *w1;
    char *w2;
    OBJECT *r;
    int type;

    ai = VEHAI_OF(obj);
    target = ai->target;
    if (!target)
        return 0;
    def = ai->def;
    scan.self = obj;
    pl = obj->place;
    scan.kind = 0;
    scan.side = 0;
    scan.place = &pl;
    type = OBJ_FIELD(ai->def, int, 0x10);
    scan.range2 = OBJ_FIELD(def, int, 0x44);
    scan.range1 = OBJ_FIELD(def, int, 0x4c);
    scan.fov2 = OBJ_FIELD(def, int, 0x40);
    scan.fov1 = OBJ_FIELD(def, int, 0x48);
    if (type == 1) {
        w1 = ai->def + 0x78;
        w2 = ai->def + 0x98;
    } else {
        w1 = ai->def + 0x78;
        w2 = ai->def + 0x98;
    }
    scan.flags = 0x6f;
    if (OBJ_FIELD(ai, int, 0xd8)) {
        scan.fov4 = OBJ_FIELD(w1, int, 0x0c);
        pl.angle.x = OBJ_FIELD(ai, int, 0x1dc) + OBJ_FIELD(w1, int, 0x18);
        r = (OBJECT *)ScanTarget(&scan, target, &b);
    } else
        r = obj;
    if (r)
        return r;
    if (OBJ_FIELD(ai, int, 0xdc)) {
        scan.fov4 = OBJ_FIELD(w2, int, 0x0c);
        pl.angle.x = OBJ_FIELD(ai, int, 0x1dc) + OBJ_FIELD(w2, int, 0x18) + obj->yaw;
        return (OBJECT *)ScanTarget(&scan, target, &b);
    }
    return 0;
}

// The vehicles of a list of objects forget obj.
static inline void ForgetIn(OBJECT *objs, int n, OBJECT *obj)
{
    OBJECT *o;
    VEHAI *ai;
    OBJECT *p;
    int i;

    for (i = 0, o = objs; i < n; i++, o++) {
        ai = VEHAI_OF(o);
        if (ai) {
            if (ai->target == obj)
#ifdef DFSRC_MODERN
                SetVehicleTarget(o, 0);     // the vehicle (RETAIL_BUGS.md)
#else
                SetVehicleTarget(obj, 0);
#endif
            if ((OBJECT *)ai->unknown98 == obj)
                ai->unknown98 = 0;
            if ((OBJECT *)ai->unknowna0 == obj)
                ai->unknowna0 = 0;
            if (ai->link && OBJ_FIELD(ai->link, OBJECT *, 0x34) == obj)
                OBJ_FIELD(ai->link, OBJECT *, 0x34) = 0;
        } else if (o->info && o->info->target == obj)
            o->info->target = 0;
    }
}

// 0x44d1a0: the vehicles and the soldiers forget the object obj (it is
// freed). (Retail bug: a vehicle that aims at obj clears the target of obj,
// not its own.)
void ForgetVehObject(OBJECT *obj)
{
    ForgetIn(g_Objects, g_NumObjects, obj);
    ForgetIn(g_ObjectsB, g_NumObjectsB, obj);
}

// 0x44d2b0: the highest ground under and around an object. The arguments
// are read into locals, y first: this gives the registers of retail.
int GroundAround(OBJECT *obj)
{
    int h = Unknown53fb90(obj->pos.x, obj->pos.y);
    int t;
    int x, y;

    y = obj->pos.y;
    x = obj->pos.x + 0x200000;
    t = Unknown53fb90(x, y);
    if (t > h)
        h = t;
    y = obj->pos.y;
    x = obj->pos.x - 0x200000;
    t = Unknown53fb90(x, y);
    if (t > h)
        h = t;
    y = obj->pos.y + 0x200000;
    x = obj->pos.x;
    t = Unknown53fb90(x, y);
    if (t > h)
        h = t;
    y = obj->pos.y - 0x200000;
    x = obj->pos.x;
    t = Unknown53fb90(x, y);
    if (t > h)
        h = t;
    t = Unknown44d360(obj, 0x200000);
    if (t > h)
        h = t;
    return g_Sky.water > h ? g_Sky.water : h;
}

// 0x44d360: the height of a vehicle above the ground at its place (r: the
// distance of the four points around it).
int Unknown44d360(OBJECT *obj, int r)
{
    VEHAI *ai = VEHAI_OF(obj);
    int h;
    int t;
    int x, y;

    if (r) {
        h = HeightAt(obj, 0, 0, r << 4, r, 0);
        y = obj->pos.y;
        x = r + obj->pos.x;
        t = GroundHeight(x, y);
        if (t > h)
            h = t;
        y = obj->pos.y;
        x = obj->pos.x - r;
        t = GroundHeight(x, y);
        if (t > h)
            h = t;
        y = obj->pos.y + r;
        x = obj->pos.x;
        t = GroundHeight(x, y);
        if (t > h)
            h = t;
        y = obj->pos.y - r;
        x = obj->pos.x;
        t = GroundHeight(x, y);
        if (t > h)
            h = t;
    } else
        h = HeightAt(obj, 0, 0, 0x200000, 0x20000, 0);
    t = g_Sky.water;
    if (t > h)
        h = t;
    if (ai) {
        if (((obj->flags & 4) || obj->health <= 0) && obj->unknown2c)
            h += ai->height2;
        else
            h += ai->height;
    }
    return h;
}

// 0x44d450: the
// heading and an estimate of the distance from obj to the
// next node of its path (mode 1) or to its point (mode 3); -1 when there
// is no way.
int Unknown44d450(VEHPATH *p, OBJECT *obj)
{
    VECTOR d;
    int ax;
    int ay;
    int az;

    switch (p->mode) {
    case 1:
        if (!p->path)
            return -1;
        if (!g_Paths[p->path].count)
            return -1;
        p->nodeobj = &g_PathObjects[g_Paths[p->path].nodes[p->node]];
        d.x = p->nodeobj->pos.x - obj->pos.x;
        d.y = p->nodeobj->pos.y - obj->pos.y;
        d.z = p->nodeobj->pos.z - obj->pos.z;
        ax = abs(d.x);
        ay = abs(d.y);
        az = abs(d.z);
        if (ax > ay)
            p->dist = ax + ((az + ay) * 5 >> 16);
        else
            p->dist = ay + ((az + ax) * 5 >> 16);
        p->heading = (int)(atan2((double)d.y, (double)d.x) * 683565275.5764316);
        p->unknown28 = p->nodeobj->speed04;
        p->unknown2c = p->nodeobj->yaw;
        return 0;
    case 2:
        return 0;
    case 3:
        d.x = p->pos.x - obj->pos.x;
        d.y = p->pos.y - obj->pos.y;
        d.z = p->pos.z - obj->pos.z;
        ax = abs(d.x);
        ay = abs(d.y);
        az = abs(d.z);
        if (ax > ay)
            p->dist = ax + ((az + ay) * 5 >> 16);
        else
            p->dist = ay + ((az + ax) * 5 >> 16);
        p->heading = (int)(atan2((double)d.y, (double)d.x) * 683565275.5764316);
        p->unknown28 = p->speed;
        p->unknown2c = 0;
        return 0;
    }
    return -1;
}

// 0x44d5e0: the state of a vehicle for a mode of its orders (planes of
// the kinds 1 and 2).
// near: retail keeps ai in ecx and the kind in eax (registers). Tried: a
// switch on the kind, a kind local, if (ai) around the body, the two
// stores in the other order or as two statements, a local for the new
// state in each case, one local for the kind and the new state.
void SetVehMode(VEHAI *ai, int mode)
{
    if (!ai)
        return;
    if (*(int *)(ai->def + 0x10) == 1) {
        switch (mode) {
        case 1:
            ai->state = ai->unknown18 = 11;
            break;
        case 2:
            ai->state = ai->unknown18 = 12;
            break;
        case 3:
            ai->state = ai->unknown18 = 14;
            break;
        case 4:
            ai->state = ai->unknown18 = 6;
            break;
        case 5:
            ai->state = ai->unknown18 = 7;
            break;
        }
    } else if (*(int *)(ai->def + 0x10) == 2) {
        switch (mode) {
        case 1:
            ai->state = ai->unknown18 = 20;
            break;
        case 2:
            ai->state = ai->unknown18 = 21;
            break;
        case 3:
            ai->state = ai->unknown18 = 23;
            break;
        case 5:
            ai->state = ai->unknown18 = 17;
            break;
        }
    }
}

// 0x44d6d0: the orders of a vehicle in a command (msg[3] is the value):
// 6 the fire mode (0..2: a change makes a plane attack), 7 the mode of
// its orders, 8 and 9 two levels (0..4), 10 and 11 two speeds (km/h),
// 12 attack (the group is hit; the vehicles near are alerted), 0x15 a
// flag that also makes a plane land, 0x16 an angle in degrees. 0: not an
// order.
int VehOrderCommand(OBJECT *obj, int *msg)
{
    VEHAI *ai = VEHAI_OF(obj);
    int c;
    int f;

    if (!ai)
        return 1;
    switch (*msg) {
    case 6:
        c = msg[3];
        if (c > 2)
            c = 2;
        else if (c < 0)
            c = 0;
        if (ai->unknownc0 != c) {
            c = 2;
            if (*(int *)(ai->def + 0x10) == 1) {
                if (!(ai->def[0x60] & c) && ai->laststate != 14 && ai->laststate != 6)
                    ai->state = 10;
            } else if (*(int *)(ai->def + 0x10) == c && !(ai->def[0x60] & c) && ai->laststate != 0x17)
                ai->state = 0x13;
        }
        ai->unknownc0 = c;
        ai->unknownbc = c;
        return 1;
    case 7:
        SetVehMode(ai, msg[3]);
        return 1;
    case 8:
        c = msg[3];
        ai->unknownb0 = c;
        if (c > 4) {
            ai->unknownb0 = 4;
            return 1;
        }
        if (c < 0)
            ai->unknownb0 = 0;
        return 1;
    case 9:
        c = msg[3];
        ai->unknownb4 = c;
        if (c > 4) {
            ai->unknownb4 = 4;
            return 1;
        }
        if (c < 0)
            ai->unknownb4 = 0;
        return 1;
    case 10:
        ai->unknownc8 = (int)(65536.0f * (1.0f / 225000.0f * ((float)(unsigned int)msg[3] * 1000.0f)));
        return 1;
    case 11:
        ai->unknowncc = (int)(65536.0f * (1.0f / 225000.0f * ((float)(unsigned int)msg[3] * 1000.0f)));
        return 1;
    case 12:
        if (*(int *)(ai->def + 0x10) == 1) {
            f = *(int *)(ai->def + 0x60);
            c = 2;
            if ((f & 0x10) && !(f & c) && ai->laststate != 14 && ai->laststate != 6) {
                ai->state = 10;
                ai->unknownc0 = c;
                ai->unknownbc = c;
                SetGroupState2(obj->group);
                AlertVehicles(obj, 0x640000);
                ai->flaretime = 0x5d;
            }
        } else {
            c = 2;
            if (*(int *)(ai->def + 0x10) == c) {
                f = *(int *)(ai->def + 0x60);
                if ((f & 0x10) && !(f & c) && ai->laststate != 0x17) {
                    ai->state = 0x13;
                    ai->unknownc0 = c;
                    ai->unknownbc = c;
                    SetGroupState2(obj->group);
                    AlertVehicles(obj, 0x640000);
                    ai->flaretime = 0x5d;
                }
            }
        }
        return 1;
    case 0x15:
        if (msg[3]) {
            if (*(int *)(ai->def + 0x10) == 1) {
                if (ai->laststate != 8)
                    ai->state = 8;
            } else if (*(int *)(ai->def + 0x10) == 2 && ai->laststate != 0x12)
                ai->state = 0x12;
            ai->unknown315[0] = 1;
        } else
            ai->unknown315[0] = 0;
        return 1;
    case 0x16:
        ai->unknown318 = msg[3] * 0xb60b60;
        return 1;
    }
    return 0;
}

// 0x44dbf0: a plane follows its path (slower near the end of a leg); the
// state 7 flies with the speed and height of the patrol (def+0xcc), the
// others with those of the combat (def+0xd8). At the end of a path that
// does not loop it stops.
// near: retail loads def+0xe8 into ecx and compares the height in memory;
// VC6 folds our int load into the add (a char load gives all the rest of
// retail's code). PlaneUpdate 0x44e810 has the same difference. Tried:
// a volatile read of def+0xe8 (still folded into the add here; in
// PlaneUpdate it loads into ecx but the compare then reads memory),
// "ai->ground < h", "h = e8 + h".
void PlaneFollowPath(OBJECT *obj, VEHAI *ai)
{
    char *def = ai->def;
    int speed;
    int height;
    int turn;
    int h;

    if (ai->laststate == 7) {
        speed = ai->unknowncc;
        height = *(int *)(def + 0xcc);
        turn = *(int *)(def + 0xd0);
    } else {
        speed = ai->unknownc8;
        height = *(int *)(def + 0xd8);
        turn = *(int *)(def + 0xdc);
    }
    if (Unknown44d450((VEHPATH *)&ai->unknown38, obj) == -1) {
        *(PLACE *)&ai->unknown200 = obj->place;
        if (*(int *)(ai->def + 0x14) == 2)
            ai->unknown21c = 0;
        else
            ai->unknown21c = 0;
        return;
    }
    if (ai->unknown5c < ai->unknown60) {
        PathNodeReached(obj->group, ai->path, ai->node);
        PathNodeScript(obj->pathid, ai->path, ai->node);
        if (++ai->node >= g_Paths[ai->path].count) {
            if (!(g_Paths[ai->path].flags & 1))
                ai->node = 0;
            else {
                ai->node = g_Paths[ai->path].count - 1;
                ai->unknown38 = 0;
                *(PLACE *)&ai->unknown200 = obj->place;
                ai->unknown21c = 0;
                return;
            }
        }
    }
    if (!(def[0xc0] & 1) && (ai->unknown20c = ai->unknown58) != 0) {
        if (ai->laststate == 8) {
            if (ai->unknown5c - ai->unknown60 < speed << 4)
                speed >>= 1;
        } else if (ai->unknown5c - ai->unknown60 < ai->mode * speed)
            speed >>= 1;
    }
    if (ai->unknown38 == 1) {
        ai->unknown200 = ai->nodeobj->pos.x;
        ai->unknown204 = ai->nodeobj->pos.y;
    } else if (ai->unknown38 == 3) {
        ai->unknown200 = OBJ_FIELD(ai, int, 0x48);
        ai->unknown204 = OBJ_FIELD(ai, int, 0x4c);
    }
    if (ai->unknown1b4) {
        h = Unknown44d360(obj, 0x50000);
        if (ai->unknown38 == 1)
            ai->ground = ai->nodeobj->pos.z;
        else
            ai->ground = OBJ_FIELD(ai, int, 0x50);
        if (ai->ground < h)
            ai->ground = h;
    } else {
        h = GroundAround(obj);
        if (*(int *)(def + 0x14) == 2)
            ai->ground = height;
        else
            ai->ground = h + height;
        h += *(int *)(ai->def + 0xe8);
        if (h > ai->ground)
            ai->ground = h;
    }
    ai->unknown210 = 0;
    ai->unknown214 = 0;
    ai->unknown20c = ai->unknown58;
    ai->unknown21c = speed;
    ai->unknown220 = turn;
}

extern "C++" int g_DebugFlags;                               // 0x9f3718, 0x800: the AI does not see the player
extern "C++" int g_9f3710;                                   // 0x9f3710 (gameloop.cpp)
extern "C" int ObjectsVisible(OBJECT *a, OBJECT *b);         // 0x468de0
#ifndef RAD2ANGLE
#define RAD2ANGLE 683565275.57643158                         // 0x611420, 2^31/pi
#endif

// near: the same instructions as retail; only the stack slots differ
// (50 operands). Retail has dx at -0x20 (shared with s1), dz at -0x18
// (shared with s2) and n at -0x8; ours has dx at -0x8 (shared with s2)
// and dz at -0x34 (shared with s1). Tried: the order of the declarations
// (s1/s2, d/dist, dx/dy/dz, n or h first), the names of s1 and s2
// exchanged: no change. At the end of the first pass retail sets air
// before second (the nearcheck SLOT finding "-0x10 and -0xc are
// crossed" was the other order).
// 0x44de30: the target of a plane: for each of the four priorities of its
// definition (def+0x28: 0 the planes, then the objects of g_Objects; 1 the
// static objects; 2 g_Objects; 3 the vehicles) the enemy in one of its two
// cones (def+0x48 and +0x4c, def+0x40 and +0x44) with the best score of
// the angle, the distance, its kind and its cover. The target of its
// orders or of its leader is taken first when it can be seen.
OBJECT *FindPlaneTarget(OBJECT *obj)
{
    VEHAI *ai;
    OBJECT *best;
    int bestscore;
    int passes;
    int second;
    int air;
    char *def;
    int fov1, fov2;
    int k;
    int n;
    int i;
    OBJECT *o;
    VEHAI *oa;
    int dx, dy, dz;
    unsigned int d;
    int dist;
    int f;
    int s1, s2;
    int w3, w4;
    int score;
    unsigned int h;
    int *prio;

    best = 0;
    bestscore = 0;
    passes = 0;
    second = 0;
    air = 0;
    ai = VEHAI_OF(obj);
    if (!ai)
        return 0;
    def = ai->def;
    prio = (int *)(def + 0x28);
    fov1 = (*(int *)(def + 0x48) | 0x1000000) >> 24;
    fov2 = (*(int *)(def + 0x40) | 0x1000000) >> 24;
    if (!obj->side && !(OBJ_FIELD(obj->info, int, 0x34) & 0x200))
        return 0;
    if (g_9f3710)
        return 0;
    for (k = 0; k < 4; k++) {
        switch (prio[k]) {
        case 0:
            if (!*(int *)(def + 0x50))
                continue;
            n = g_NumObjectsB;
            o = g_ObjectsB;
            air = 1;
            second = 0;
            passes = 2;
            break;
        case 1:
            if (!*(int *)(def + 0x54))
                continue;
            n = g_NumObjectsB;
            o = g_ObjectsB;
            second = 0;
            air = 0;
            passes = 1;
            break;
        case 2:
            if (!*(int *)(def + 0x58))
                continue;
            n = g_NumObjects;
            o = g_Objects;
            second = 0;
            air = 0;
            passes = 1;
            break;
        case 3:
            if (!*(int *)(def + 0x5c))
                continue;
            n = g_NumObjects2;
            o = g_Objects2;
            second = 0;
            passes = 1;
            break;
        default:
            if (!passes)
                continue;
        }
        for (;;) {
            for (i = 0; i < n; i++, o++) {
                oa = VEHAI_OF(o);
                if (!o->used)
                    continue;
                if (!o->side && !(obj->info->flags & 0x200))
                    continue;
                if (o->side == obj->side && !(obj->info->flags & 0x200))
                    continue;
                if (o->flags & 4)
                    continue;
                if (o->health <= 0)
                    continue;
                if (o == obj)
                    continue;
                if (OBJ_FIELD(o, short, 0x282) > 0x10 && !(def[0x64] & 8))
                    continue;
                if (o->flags & 0x80000000)
                    continue;
                if (air) {
                    if (second) {
                        if (!(o->flags & 1))
                            continue;
                        if (o == g_PlayerState.player && (g_DebugFlags & 0x800))
                            continue;
                    } else if (oa && *(int *)(oa->def + 0x10) != 1)
                        continue;
                } else {
                    if (o->flags & 1)
                        continue;
                    if (oa && *(int *)(oa->def + 0x10) == 1)
                        continue;
                }
                dx = o->pos.x - obj->pos.x;
                dy = o->pos.y - obj->pos.y;
                dz = o->pos.z - obj->pos.z;
                d = (unsigned int)((int)(atan2((double)dy, (double)dx) * RAD2ANGLE) - obj->yaw) >> 24;
                if (d >= 0x80)
                    d = 0x100 - d;
                dist = Distance(abs(dx), abs(dy), abs(dz)) >> 16;
                f = fov1;
                if (d >= (unsigned int)((f | 2) >> 1) || dist > *(int *)(def + 0x4c) >> 16
                    || dist > OBJ_FIELD(o, unsigned short, 0x148)) {
                    f = fov2;
                    if (d >= (unsigned int)((f | 2) >> 1) || dist > *(int *)(def + 0x44) >> 16
                        || dist > OBJ_FIELD(o, unsigned short, 0x146))
                        continue;
                }
                s1 = (((d << 16) - d + f) << 16) / (unsigned int)f;
                if (dist <= 0x640000 && !dist)
                    s2 = 0x640000;
                else
                    s2 = 0x640000 / dist;
                w3 = (o->flags & 0x4000) ? 0x60000 : 0x10000;
                h = OBJ_FIELD(o, unsigned short, 0x282);
                if ((unsigned short)h) {
                    if ((short)h < 0x10)
                        w4 = 0x10000 - (1 << (16 - h));
                    else
                        w4 = 0;
                } else
                    w4 = 0x10000;
                s2 = FixedMul(s2, s1);
                s2 = FixedMul(s2, w3);
                score = FixedMul(s2, w4);
                if (ai->unknown98 && (OBJECT *)ai->unknown98 == o) {
                    if (ObjectsVisible(obj, o))
                        return o;
                    continue;
                }
                if (ai->link && VEHLINK_OF(ai)->target && VEHLINK_OF(ai)->target == o && VEHLINK_OF(ai)->mode == 3) {
                    if (ObjectsVisible(obj, o))
                        return o;
                    continue;
                }
                if (score > bestscore && ObjectsVisible(obj, o)) {
                    bestscore = score;
                    best = o;
                }
            }
            if (!--passes)
                break;
            n = g_NumObjects;
            o = g_Objects;
            air = 1;
            second = 1;
        }
    }
    return best;
}

// 0x44e2c0: the vehicle takes off (a command 4 to itself when it is
// below the ground).
void VehicleTakeOff(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    VEHMSG m;
    int h;

    obj->info->unknown108 = 0;
    ai->unknownc0 = 0;
    ai->unknownbc = 0;
    ai->mode = 8;
    h = Unknown44d360(obj, 0);
    ai->unknown220 = *(int *)(ai->def + 0xd0) >> 1;
    ai->unknown200 = obj->pos.x;
    ai->unknown204 = obj->pos.y;
    ai->ground = h;
    ai->unknown20c = obj->yaw;
    ai->unknown210 = 0;
    ai->unknown214 = 0;
    ai->unknown21c = 0;
    if (h - 0x4000 > obj->pos.z) {
        m.type = 4;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        m.unknown08 = 0;
        AddVehMsg(&m);
    }
}

// 0x44e3a0: the vehicle lands.
void VehicleLand(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    int h;

    if (ai == 0)
        return;
    h = Unknown44d360(obj, 0);
    ai->ground = h;
    ai->unknown21c = 0;
    if (h >= obj->pos.z) {
        obj->pos.z = h;
        ai->unknown220 = 0;
        ai->state = 14;
        return;
    }
    if (obj->pos.z - h < 0x50000) {
        ai->unknown220 = 0x842;
        return;
    }
    ai->unknown220 = *(int *)(ai->def + 0xd0) >> 1;
}

// 0x44e420: a command to a vehicle.
int VehicleCommand(OBJECT *obj, int *msg)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai && !VehOrderCommand(obj, msg) && !VehLinkCommand(obj, msg)) {
        switch (*msg) {
        case 1:
            ai->unknowna0 = msg[3];
            break;
        case 3:
            ai->state = 13;
            return 1;
        case 4:
            ai->state = 15;
            return 1;
        default:
            return 0;
        }
    }
    return 1;
}


// 0x44e4a0: a vehicle is hit (the hit state): its group is hit and the
// vehicles near it are alerted. One that attacks (def+0x60 bit 1) or
// escorts (bit 4), or a helicopter, goes to its attack state; a dead one
// falls (the command 4, or 3 on the ground). Else it turns to its target
// (or away from the side of it) with a mode that the angle chooses.
// near: registers (retail keeps obj in edi and x in ebx).
void VehicleHitTurn(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    VEHEXTRA *x;
    OBJECT *t;
    OBJECT *t2;
    int angle;
    unsigned int d;
    int side;
    int flags;
    VEHMSG m;

    side = 0;
    if (!ai)
        return;
    x = ai->extra;
    obj->info->unknown108 = 2;
    ai->unknownc0 = 2;
    ai->unknownbc = 2;
    SetGroupState2(obj->group);
    AlertVehicles(obj, 0x640000);
    ai->unknown21c = OBJ_FIELD(ai, int, 0xc8);
    if (!ai->target)
        SetVehicleTarget(obj, (OBJECT *)ai->unknowna0);
    flags = *(int *)(ai->def + 0x60);
    if (flags & 1) {
        if (ai->target)
            ai->state = 8;
        else
            ai->state = 7;
        g_VehStates[ai->state].enter(ai->obj);
        return;
    }
    if (flags & 4) {
        ai->state = 8;
        g_VehStates[8].enter(ai->obj);
        return;
    }
    if (obj->health <= 0) {
        if (Unknown44d360(obj, 0) > obj->pos.z) {
            m.type = 4;
            m.vehicle = ai - g_VehAIs;
            m.unknown04 = 0;
            *(float *)&m.unknown08 = 0.0f;
            AddVehMsg(&m);
        } else {
            m.type = 3;
            m.vehicle = ai - g_VehAIs;
            m.unknown04 = 0;
            *(float *)&m.unknown08 = 0.0f;
            AddVehMsg(&m);
        }
        return;
    }
    if (ai->unknowna4 < 0)
        ai->unknowna4 = 0;
    t = ai->target;
    t2 = (OBJECT *)ai->unknowna0;
    if (!OBJ_FIELD(ai, int, 0xb8))
        OBJ_FIELD(ai, int, 0xb8) = (--g_6262d8 & 1) ? -1 : 1;
    if (*(int *)(ai->def + 0x14) == 2) {
        ai->state = 8;
        g_VehStates[8].enter(ai->obj);
        return;
    }
    if (!t) {
        t = t2;
        if (!t2) {
            x->table = g_626530;
            x->result = 0;
            x->count = 0;
            ai->mode = 0x10;
            return;
        }
    }
    angle = (int)(atan2((double)(t->pos.y - obj->pos.y), (double)(t->pos.x - obj->pos.x)) * -683565275.5764316);
    d = (unsigned int)(-obj->yaw - angle) >> 24;
    if (d >= 0x80) {
        d = 0x100 - d;
        side = 1;
    }
    if (d <= 10) {
        x->table = g_626520;
        x->result = 0;
        x->count = 0;
        if (side)
            ai->unknown20c = obj->yaw - 0x3fffffc0;
        else
            ai->unknown20c = obj->yaw + 0x3fffffc0;
        x->unknown14 = side;
        ai->mode = 0x10;
    } else if (d <= 0x1f) {
        x->table = g_626518;
        x->result = 0;
        x->count = 0;
        if (side)
            ai->unknown20c = obj->yaw - 0x3fffffc0;
        else
            ai->unknown20c = obj->yaw + 0x3fffffc0;
        ai->extra->unknown14 = side;
        ai->mode = 0x10;
    } else if (d <= 0x3f) {
        x->table = g_626528;
        x->result = 0;
        x->count = 0;
        if (side)
            ai->unknown20c = obj->yaw - 0x7f49f420;
        else
            ai->unknown20c = obj->yaw + 0x7f49f420;
        x->unknown14 = side;
        ai->mode = 0x10;
    } else {
        x->table = g_626530;
        x->result = 0;
        x->count = 0;
        ai->mode = 0x10;
    }
}

// The flares of a plane (def+0x60 bit 0x10) while its flare time runs.
inline void UpdateFlares(OBJECT *obj, VEHAI *ai, char *def)
{
    if (def[0x60] & 0x10) {
        if (ai->flaretime > 0)
            FireFlares(obj);
        else
            ai->flaretime = 0;
    }
    if (ai->flaretime > 0)
        ai->flaretime -= ai->mode;
    else
        ai->flaretime = 0;
}

// 0x44e810: near: retail adds def+0xe8 through ecx, not edx (registers).
// A plane flies its current mode (VEHEXTRA): when the mode ends,
// it goes back to its state; a dead plane falls (the command 4, or 3 on
// the ground).
// near: retail adds def+0xe8 through ecx, not edx (registers). Tried: h >
// ai->ground, h += in a second statement, ai->def, an early return,
// def+0xe8 as the first operand.
void PlaneUpdate(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    VEHEXTRA *x;
    char *def;
    VEHMSG m;
    int h;

    if (!ai)
        return;
    x = ai->extra;
    def = ai->def;
    if (*(int *)(def + 0x14) == 2) {
        UpdateFlares(obj, ai, def);
        return;
    }
    if (obj->health > 0) {
        UpdateFlares(obj, ai, def);
        x->result = ((VEHMODE *)x->table)->fn(obj);
        if (!x->result) {
            if (!(def[0x64] & 2))
                ai->state = 8;
            else
                ai->state = ai->unknown18;
        }
        h = GroundAround(obj) + *(int *)(def + 0xe8);
        if (ai->ground < h)
            ai->ground = h;
        return;
    }
    if (Unknown44d360(obj, 0) > obj->pos.z) {
        m.type = 4;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        *(float *)&m.unknown08 = 0.0f;
        AddVehMsg(&m);
    } else {
        m.type = 3;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        *(float *)&m.unknown08 = 0.0f;
        AddVehMsg(&m);
    }
}

// 0x44e9b0
void ClearAI218(OBJECT *obj)
{
    if (VEHAI_OF(obj))
        VEHAI_OF(obj)->unknown218 = 0;
}

// 0x44e9d0
void ClearAI218b(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai) {
        ai->unknown218 = 0;
        ai->unknown314 = 0;
    }
}

// 0x44e9f0: a plane is hit (mode 1): its group is hit and the vehicles
// near it are alerted; it turns away, left and right in turn.
void PlaneHit(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    obj->info->unknown108 = 2;
    ai->unknownc0 = 2;
    ai->unknownbc = 2;
    SetGroupState2(obj->group);
    AlertVehicles(obj, 0x640000);
    ai->unknown21c = OBJ_FIELD(ai, int, 0xc8);
    if (*(int *)(ai->def + 0x14) == 2)
        ai->extra->table = g_626568;
    else
        ai->extra->table = g_626540;
    if (!OBJ_FIELD(ai, int, 0xb8))
        OBJ_FIELD(ai, int, 0xb8) = (--g_6262d8 & 1) ? -1 : 1;
    ai->mode = 1;
}

// The values of the AI in a plane definition (LoadPlaneDef, +0x3c).
struct PLANEWEAP {
    int ammo;                                   // +0x00, "primary_weap"
    int count;                                  // +0x04
    int rate;                                   // +0x08
    int fov;                                    // +0x0c
    int range;                                  // +0x10
    int flags;                                  // +0x14, 1: WEAPON_TURRET
    int facing;                                 // +0x18
    int pitch;                                  // +0x1c
};

struct PLANEAI {
    int rank;                                   // +0x00 (def +0x3c)
    int viewfov;                                // +0x04
    int viewdist;                               // +0x08
    int radarfov;                               // +0x0c
    int radardist;                              // +0x10
    int priority[4];                            // +0x14
    int evade;                                  // +0x24, EVADE_FLAGS
    int combat;                                 // +0x28, COMBAT_FLAGS
    int react;                                  // +0x2c
    int checksix;                               // +0x30
    int targeteval;                             // +0x34
    int tether;                                 // +0x38
    PLANEWEAP weap[2];                          // +0x3c, primary and secondary
};

extern int g_8176d8;                                         // 0x8176d8 (aiplane.cpp)
extern int g_8176dc;                                         // 0x8176dc
extern int g_8176e0;                                         // 0x8176e0
extern int g_8176e4;                                         // 0x8176e4
extern int g_8180e8;                                         // 0x8180e8
extern int g_8180ec;                                         // 0x8180ec
extern int g_8180f4;                                         // 0x8180f4
extern int g_8180fc;                                         // 0x8180fc
extern "C" int TerrainRay(void);                             // 0x543320 (tiles.cpp)
extern "C" OBJECT *FindVehicleTarget(OBJECT *obj);           // 0x451b70 (guns.cpp)

#define AIFIELD(type, off) OBJ_FIELD(ai, type, off)
#define WANTAMMO OBJ_FIELD(obj, int, 0x178)

// The ammunition of the weapon w against t (another one against a
// target that flies: flags 1).
#define PLANE_AMMO(w)                                                   \
    {                                                                   \
        int a = WANTAMMO = (w)->ammo;                                   \
        if ((t->flags & 1) && (a == g_8180e8 || a == g_8176dc || a == g_8180f4 || \
            a == g_8180ec || a == g_8176d8 || a == g_8180fc)) {         \
            a = TerrainRay();                                           \
            if (a == 0)                                                 \
                WANTAMMO = g_8176e0;                                    \
            else if (a == 2)                                            \
                WANTAMMO = g_8176e4;                                    \
        }                                                               \
    }

// The lead of the aim (ATEAM: it grows each shot; ATEAM_LOCK: fixed).
#define PLANE_LEAD()                                                    \
    {                                                                   \
        if (pa->combat & 0x20)                                          \
            g_858d14 = (OBJECT *)AIFIELD(int, 0x2d4);                   \
        else                                                            \
            g_858d14 = (OBJECT *)(-((pa->combat & 0x40) != 0) & 0xfffd0000); \
    }

// The offsets of the shot from the plane (kept for ATEAM_LOCK).
#define PLANE_KEEP(off)                                                 \
    {                                                                   \
        if (pa->combat & 0x40) {                                        \
            AIFIELD(int, (off) + 0x0c) = pl.angle.x - obj->yaw;              \
            AIFIELD(int, (off) + 0x10) = pl.angle.y - obj->pitch;          \
            AIFIELD(int, (off) + 0x14) = pl.angle.z - obj->roll;            \
            AIFIELD(int, (off) + 0x00) = pl.pos.x - obj->pos.x;          \
            AIFIELD(int, (off) + 0x04) = pl.pos.y - obj->pos.y;          \
            AIFIELD(int, (off) + 0x08) = pl.pos.z - obj->pos.z;          \
        }                                                               \
    }

// A random error of the aim (less with a better skill).
#define PLANE_SPREAD()                                                  \
    {                                                                   \
        if (AIFIELD(int, 0xb0) != 4) {                                  \
            r = (int)((float)(Random() % (6 - AIFIELD(int, 0xb0))) * 8947848.0f); \
            if (r % 2)                                                  \
                pl.angle.x += r;                                            \
            else                                                        \
                pl.angle.x -= r;                                            \
            r = (int)((float)(Random() % (6 - AIFIELD(int, 0xb0))) * 8947848.0f); \
            if (r % 2)                                                  \
                pl.angle.y += r;                                          \
            else                                                        \
                pl.angle.y -= r;                                          \
        }                                                               \
    }

// After a shot: the next lead.
#define PLANE_NEXTLEAD()                                                \
    {                                                                   \
        if (pa->combat & 0x20) {                                        \
            AIFIELD(int, 0x2d4) += 0x2aa6;                              \
            if (AIFIELD(int, 0x2d4) > 0x30000) {                        \
                AIFIELD(int, 0x2d4) = 0xfffd0000;                       \
                ai->target = 0;                                         \
            }                                                           \
        } else if (pa->combat & 0x40)                                   \
            AIFIELD(int, 0x2d8) = 1;                                    \
    }

// The height and the heading of a plane on its own (not on a path).
#define PLANE_ALTITUDE(heading)                                         \
    {                                                                   \
        AIFIELD(int, 0x20c) = (heading);                                \
        if (*(int *)(ai->def + 0x14) == 2)                              \
            ai->ground = *(int *)(ai->def + 0xd8) + ai->unknownd0;      \
        else                                                            \
            ai->ground = g + *(int *)(ai->def + 0xd8) + ai->unknownd0;  \
        g += *(int *)(ai->def + 0xe8);                                  \
        if (ai->ground < g)                                             \
            ai->ground = g;                                             \
        ai->unknown210 = 0;                                             \
        ai->unknown214 = 0;                                             \
        ai->unknown21c = ai->unknownc8;                                 \
        ai->unknown220 = *(int *)(ai->def + 0xdc);                      \
    }

// 0x44ea90: the combat of a plane (state 8): the clocks of its weapons,
// its flares, then: a burst of ATEAM_LOCK shots, a search for a target
// (without one it flies its mode or its path), the aim of its turrets,
// or the attack: it turns to the target and fires the primary weapon,
// else the secondary weapon. A dead plane falls (the command 4, or 3 on
// the ground).
// The burst of ATEAM_LOCK (combat & 0x80) uses the ammunition of the
// weapon as it is: retail does not change it for a soldier target there
// (PLANE_AMMO) and does not set the lead (PLANE_LEAD).
// near: written from the code; the order of the blocks and the
// registers differ. Retail calls SetVehicleTarget(obj, t) after
// FindPlaneTarget in two copies (a test of VEHAI_OF(t) chooses one).
void PlaneCombat(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    VEHEXTRA *x;
    PLANEAI *pa;
    OBJECT *t;
    int tick;
    unsigned int fov;
    unsigned int d;
    int angle;
    int g;
    int r;
    VEHMSG m;
    PLACE pl;

    tick = 0;
    if (!ai)
        return;
    x = ai->extra;
    pa = (PLANEAI *)(ai->def + 0x3c);
    fov = (pa->viewfov | 0x1000000) >> 24;
    if (obj->health <= 0) {
        if (Unknown44d360(obj, 0) > obj->pos.z) {
            m.type = 4;
            m.vehicle = ai - g_VehAIs;
            m.unknown04 = 0;
            *(float *)&m.unknown08 = 0.0f;
            AddVehMsg(&m);
        } else {
            m.type = 3;
            m.vehicle = ai - g_VehAIs;
            m.unknown04 = 0;
            *(float *)&m.unknown08 = 0.0f;
            AddVehMsg(&m);
        }
        return;
    }
    AIFIELD(int, 0x20) += ai->mode;
    AIFIELD(int, 0xd4) += ai->mode;
    AIFIELD(int, 0xd4) += ai->mode << 16;
    if ((pa->combat & 0x40) && AIFIELD(unsigned int, 0x2d8) && AIFIELD(unsigned int, 0x2d8) <= 0xba)
        AIFIELD(int, 0x2d8) += ai->mode;
    else
        AIFIELD(int, 0x2d8) = 0;
    if (AIFIELD(int, 0x20) >= 16) {
        tick = 1;
        if (ai->def[0x60] & 0x10) {
            if (ai->flaretime > 0)
                FireFlares(obj);
            else
                ai->flaretime = 0;
        }
        ai->unknowna4 += 16;
        AIFIELD(int, 0x20) = 0;
        if ((ai->unknowna8 -= 16) < 0)
            ai->unknowna8 = 0;
        if ((ai->flaretime -= 16) < 0)
            ai->flaretime = 0;
        AIFIELD(int, 0xac) += 16;
    }
    t = ai->target;
    if (pa->combat & 0x80) {
        if (!AIFIELD(char, 0x315)) {
            AIFIELD(char, 0x314) = 0;
            if (ai->unknowna4 >= 0x26c)
                ai->state = ai->unknown18;
        } else {
            ai->unknowna4 = 0;
            if (!ai->unknownc4) {
                if (AIFIELD(int, 0xd8) && (AIFIELD(unsigned int, 0xd4) & 0xffff) >= (unsigned int)pa->weap[0].rate) {
                    WANTAMMO = pa->weap[0].ammo;
                    pl = *(PLACE *)&obj->pos;
                    if (VehWeaponAim(obj, &pl, ai->numprim, (char **)ai->prim, (char *)&pa->weap[0], AIFIELD(int, 0xd8), 0)) {
                        if (AIFIELD(int, 0xd8) > 0)
                            AIFIELD(int, 0xd8)--;
                        ShotEffects(&pl, obj, WANTAMMO);
                        AIFIELD(int, 0xd4) &= 0xffff0000;
                        AIFIELD(int, 0x1ac) = 1;
                        AIFIELD(char, 0x314) |= 0x40;
                        goto done;
                    }
                }
                if (AIFIELD(int, 0xdc) && AIFIELD(unsigned int, 0xd4) >> 16 >= (unsigned int)pa->weap[1].rate) {
                    WANTAMMO = pa->weap[1].ammo;
                    pl = *(PLACE *)&obj->pos;
                    if (VehWeaponAim(obj, &pl, ai->numsec, (char **)ai->sec, (char *)&pa->weap[1], AIFIELD(int, 0xdc), 0)) {
                        if (AIFIELD(int, 0xdc) > 0)
                            AIFIELD(int, 0xdc)--;
                        ShotEffects(&pl, obj, WANTAMMO);
                        AIFIELD(int, 0xd4) &= 0xffff;
                        AIFIELD(int, 0x1ac) = 2;
                        goto done;
                    }
                }
                AIFIELD(char, 0x314) = 0;
                AIFIELD(int, 0x1ac) = 0;
            }
        }
done:
        if (!tick)
            return;
        SetVehicleTarget(obj, 0);
        if (pa->combat & 1)
            PlaneFollowPath(obj, ai);
        return;
    }
    if ((pa->combat & 0x40) && AIFIELD(int, 0x2d8)) {
        if (!ai->unknownc4) {
            if (AIFIELD(int, 0x1ac) == 1) {
                if (AIFIELD(int, 0xd8)) {
                    if ((AIFIELD(unsigned int, 0xd4) & 0xffff) >= (unsigned int)pa->weap[0].rate) {
                        WANTAMMO = pa->weap[0].ammo;
                        pl = *(PLACE *)&obj->pos;
                        pl.angle.x += AIFIELD(int, 0x2e8);
                        pl.angle.y += AIFIELD(int, 0x2ec);
                        pl.angle.z += AIFIELD(int, 0x2f0);
                        pl.pos.x += AIFIELD(int, 0x2dc);
                        pl.pos.y += AIFIELD(int, 0x2e0);
                        pl.pos.z += AIFIELD(int, 0x2e4);
                        if (AIFIELD(int, 0xd8) > 0)
                            AIFIELD(int, 0xd8)--;
                        ShotEffects(&pl, obj, WANTAMMO);
                        AIFIELD(int, 0xd4) &= 0xffff0000;
                        AIFIELD(char, 0x314) |= 0x40;
                    } else if ((AIFIELD(unsigned int, 0xd4) & 0xffff) >= (unsigned int)(pa->weap[0].rate - (pa->weap[0].rate >> 2)))
                        AIFIELD(char, 0x314) = 0;
                }
            } else if (AIFIELD(int, 0x1ac) == 2) {
                if (AIFIELD(int, 0xdc)) {
                    d = AIFIELD(unsigned int, 0xd4) >> 16;
                    if (d >= (unsigned int)pa->weap[1].rate) {
                        WANTAMMO = pa->weap[1].ammo;
                        pl = *(PLACE *)&obj->pos;
                        pl.angle.x += AIFIELD(int, 0x300);
                        pl.angle.y += AIFIELD(int, 0x304);
                        pl.angle.z += AIFIELD(int, 0x308);
                        pl.pos.x += AIFIELD(int, 0x2f4);
                        pl.pos.y += AIFIELD(int, 0x2f8);
                        pl.pos.z += AIFIELD(int, 0x2fc);
                        if (AIFIELD(int, 0xdc) > 0)
                            AIFIELD(int, 0xdc)--;
                        ShotEffects(&pl, obj, WANTAMMO);
                        AIFIELD(int, 0xd4) &= 0xffff;
                    } else if (d >= (unsigned int)(pa->weap[0].rate - (pa->weap[0].rate >> 2)))
                        AIFIELD(char, 0x314) = 0;
                }
            } else
                AIFIELD(char, 0x314) = 0;
        } else
            AIFIELD(char, 0x314) = 0;
        if (!tick)
            return;
        if (pa->combat & 1)
            PlaneFollowPath(obj, ai);
        return;
    }
    if (!t) {
        AIFIELD(int, 0x2d4) = 0xfffd0000;
        ai->unknown200 = 0;
        ai->unknown204 = 0;
        g = GroundAround(obj);
        ai->ground = g + *(int *)(ai->def + 0xd8) + ai->unknownd0;
        ai->unknown210 = 0;
        ai->unknown214 = 0;
        ai->unknown21c = ai->unknownc8;
        ai->unknown220 = *(int *)(ai->def + 0xdc);
        if (pa->combat & 1)
            PlaneFollowPath(obj, ai);
        else if (pa->combat & 4)
            PLANE_ALTITUDE(obj->yaw)
        else {
            ((VEHMODE *)x->table)->fn(obj);
            t = FindPlaneTarget(obj);
            if (t) {
                SetTrigBit4449c0(obj->group, t->group);
                SetTrigBit444a50(obj->pathid, t->group);
                SetTrigBit444ae0(obj->group, t->pathid);
                SetTrigBit444b70(obj->pathid, t->pathid);
                SetVehicleTarget(obj, t);
                ai->unknowna4 = 0;
                ai->unknowna8 = *(int *)(ai->def + 0x68);
                if (ai->unknowna8)
                    ai->unknowna8 += Random() % 62;
                SetTrigBit444a20(obj->group, t->group);
                SetTrigBit444ab0(obj->pathid, t->group);
                SetTrigBit444b40(obj->group, t->pathid);
                SetTrigBit444bf0(obj->pathid, t->pathid);
                return;
            }
        }
        if (*(int *)(ai->def + 0x14) == 2) {
            if (ai->unknowna4 >= 0x3a2) {
                SetVehicleTarget(obj, 0);
                ai->state = ai->unknown18;
            }
            return;
        }
        if (ai->unknowna4 >= 0x26c) {
            SetVehicleTarget(obj, 0);
            ai->state = ai->unknown18;
        }
        return;
    }
    if (t->health <= 0) {
        SetVehicleTarget(obj, 0);
        return;
    }
    if (!tick && !ai->unknownc4) {
        if (AIFIELD(int, 0x1ac) == 1) {
            if (!AIFIELD(int, 0xd8) || (AIFIELD(unsigned int, 0xd4) & 0xffff) < (unsigned int)pa->weap[0].rate)
                return;
            PLANE_AMMO(&pa->weap[0]);
            pl = *(PLACE *)&obj->pos;
            PLANE_LEAD();
            if (!VehWeaponAim(obj, &pl, ai->numprim, (char **)ai->prim, (char *)&pa->weap[0], AIFIELD(int, 0xd8), 1))
                return;
            if (AIFIELD(int, 0xd8) > 0)
                AIFIELD(int, 0xd8)--;
            PLANE_KEEP(0x2dc);
            PLANE_SPREAD();
            ShotEffects(&pl, obj, WANTAMMO);
            PLANE_NEXTLEAD();
            AIFIELD(int, 0xd4) &= 0xffff0000;
            AIFIELD(char, 0x314) |= 0x40;
            return;
        }
        if (AIFIELD(int, 0x1ac) == 2) {
            if (!AIFIELD(int, 0xdc) || AIFIELD(unsigned int, 0xd4) >> 16 < (unsigned int)pa->weap[1].rate)
                return;
            PLANE_AMMO(&pa->weap[1]);
            pl = *(PLACE *)&obj->pos;
            PLANE_LEAD();
            if (!VehWeaponAim(obj, &pl, ai->numsec, (char **)ai->sec, (char *)&pa->weap[1], AIFIELD(int, 0xdc), 1))
                return;
            if (AIFIELD(int, 0xdc) > 0)
                AIFIELD(int, 0xdc)--;
            PLANE_KEEP(0x2f4);
            PLANE_SPREAD();
            ShotEffects(&pl, obj, WANTAMMO);
            PLANE_NEXTLEAD();
            AIFIELD(int, 0xd4) &= 0xffff;
            return;
        }
        if (pa->weap[0].flags & 1) {
            pl = *(PLACE *)&obj->pos;
            PLANE_LEAD();
            VehWeaponAim(obj, &pl, ai->numprim, (char **)ai->prim, (char *)&pa->weap[0], AIFIELD(int, 0xd8), 1);
            PLANE_KEEP(0x2dc);
        } else if (pa->weap[1].flags & 1) {
            pl = *(PLACE *)&obj->pos;
            PLANE_LEAD();
            VehWeaponAim(obj, &pl, ai->numsec, (char **)ai->sec, (char *)&pa->weap[1], AIFIELD(int, 0xdc), 1);
            PLANE_KEEP(0x2f4);
        } else
            return;
        AIFIELD(char, 0x314) = 0;
        return;
    }
    if (ai->unknowna8) {
        if (pa->combat & 1)
            PlaneFollowPath(obj, ai);
        return;
    }
    if (VEHAI_OF(obj) && AIFIELD(int, 0xac) > 0xf8) {
        OBJECT *n;
        AIFIELD(int, 0xac) = 0;
        if (*(int *)(ai->def + 0x10) == 1)
            n = FindPlaneTarget(obj);
        else
            n = FindVehicleTarget(obj);
        SetVehicleTarget(obj, n);
        if (n)
            t = n;
    }
    angle = (int)(atan2((double)(t->pos.y - obj->pos.y), (double)(t->pos.x - obj->pos.x)) * RAD2ANGLE);
    if (pa->combat & 1)
        PlaneFollowPath(obj, ai);
    else if (!(pa->combat & 4) && !ai->unknownc4)
        ((VEHMODE *)x->table)->fn(obj);
    else {
        g = GroundAround(obj);
        PLANE_ALTITUDE(angle + 0x7fffff80)
    }
    d = (unsigned int)(angle - obj->yaw) >> 24;
    if (d > 0x7f)
        d = 0x100 - d;
    if (d > (fov | 2) >> 1)
        return;
    if (AIFIELD(int, 0xd8) && (AIFIELD(unsigned int, 0xd4) & 0xffff) >= (unsigned int)pa->weap[0].rate) {
        PLANE_AMMO(&pa->weap[0]);
        pl = *(PLACE *)&obj->pos;
        PLANE_LEAD();
        if (VehWeaponAim(obj, &pl, ai->numprim, (char **)ai->prim, (char *)&pa->weap[0], AIFIELD(int, 0xd8), 0)) {
            if (AIFIELD(int, 0xd8) > 0)
                AIFIELD(int, 0xd8)--;
            PLANE_KEEP(0x2dc);
            PLANE_SPREAD();
            ShotEffects(&pl, obj, WANTAMMO);
            PLANE_NEXTLEAD();
            AIFIELD(int, 0xd4) &= 0xffff0000;
            AIFIELD(int, 0x1ac) = 1;
            AIFIELD(char, 0x314) |= 0x40;
            return;
        }
    }
    if (AIFIELD(int, 0xdc) && AIFIELD(unsigned int, 0xd4) >> 16 >= (unsigned int)pa->weap[1].rate) {
        PLANE_AMMO(&pa->weap[1]);
        pl = *(PLACE *)&obj->pos;
        PLANE_LEAD();
        if (VehWeaponAim(obj, &pl, ai->numsec, (char **)ai->sec, (char *)&pa->weap[1], AIFIELD(int, 0xdc), 0)) {
            if (AIFIELD(int, 0xdc) > 0)
                AIFIELD(int, 0xdc)--;
            PLANE_KEEP(0x2f4);
            PLANE_SPREAD();
            ShotEffects(&pl, obj, WANTAMMO);
            PLANE_NEXTLEAD();
            AIFIELD(int, 0xd4) &= 0xffff;
            AIFIELD(int, 0x1ac) = 2;
            return;
        }
    }
    AIFIELD(char, 0x314) = 0;
    AIFIELD(int, 0x1ac) = 0;
}

// 0x450050
void VehicleMode10c(OBJECT *obj)
{
    VEHAI_OF(obj)->mode = 0x10;
}

// The speed of an object on the ground plane (fild, fsqrt, fistp).
inline int GroundSpeed(int x, int y)
{
#ifdef DFSRC_NOASM
    x = dfsrc_length3(x, y, 0);
#else
    __asm {
        fild x
        fmul st, st(0)
        fild y
        fmul st, st(0)
        faddp st(1), st
        fsqrt
        fistp x
    }
#endif
    return x;
}

#define VEHPD(ai, off) (*(int *)((ai)->def + 0x3c + (off)))

// 0x450070: a vehicle that follows its link (the player, its leader, the
// target of the link or a place): it attacks a target that it finds (as
// 0x450630), else it flies to the place of the link at the height and
// the speed of what it follows; a dead vehicle falls (the command 4, or 3
// on the ground).
// near: retail keeps t in esi (also the zero of the first tests); ours
// keeps it in a stack slot; 28 bytes more.
void VehicleFollowLink(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    OBJECT *t = 0;
    VEHLINK *link;
    char *pd;
    int ground, dist, sp, low;
    int dx, dy;
    OBJECT *o;
    PLACE dest;
    VEHMSG m;

    if (!ai)
        return;
    pd = ai->def + 0x3c;
    link = VEHLINK_OF(ai);
    if (obj->health > 0) {
        switch (link->mode) {
        case 1:
            dest = g_PlayerState.player->place;
            break;
        case 2:
            if (ai->unknown98) {
                dest = ((OBJECT *)ai->unknown98)->place;
                break;
            }
            link->mode = 0;
        case 0:
            dest = g_PlayerState.player->place;
            break;
        case 3:
            if (link->target) {
                dest = link->target->place;
                break;
            }
            link->mode = 0;
            dest = obj->place;
            break;
        case 4:
            dest = link->goal;
            break;
        }
        if (!(ai->def[0x64] & 2) && link->mode != 1) {
            t = FindPlaneTarget(obj);
            if (t) {
                switch (link->mode) {
                case 2:
                    if (t != (OBJECT *)ai->unknown98)
                        t = 0;
                    break;
                case 3:
                    if (!t->info || t->info->target != link->target)
                        t = 0;
                    break;
                }
            }
        }
        UpdateFlares(obj, ai, ai->def);
        if (t) {
            SetTrigBit4449c0(obj->group, t->group);
            SetTrigBit444a50(obj->pathid, t->group);
            SetTrigBit444ae0(obj->group, t->pathid);
            SetTrigBit444b70(obj->pathid, t->pathid);
            if (VEHAI_OF(t)) {
                SetVehicleTarget(obj, t);
                ai->unknowna4 = 0;
                ai->unknowna8 = *(int *)(ai->def + 0x68);
                if (ai->unknowna8)
                    ai->unknowna8 += Random() % 62;
            } else {
                SetVehicleTarget(obj, t);
                ai->unknowna4 = 0;
                ai->unknowna8 = *(int *)(ai->def + 0x68);
                if (ai->unknowna8)
                    ai->unknowna8 += Random() % 62;
            }
            ai->state = 8;
            SetTrigBit444a20(obj->group, t->group);
            SetTrigBit444ab0(obj->pathid, t->group);
            SetTrigBit444b40(obj->group, t->pathid);
            SetTrigBit444bf0(obj->pathid, t->pathid);
            return;
        }
        ground = GroundAround(obj);
        *(PLACE *)&ai->unknown200 = dest;
        dy = ai->unknown204 - obj->pos.y;
        dx = ai->unknown200 - obj->pos.x;
        ai->unknown20c = (int)(atan2((double)dy, (double)dx) * 683565275.5764316);
        dist = Distance(abs(dx), abs(dy), 0);
        if (dist < 0x1900000) {
            switch (link->mode) {
            case 0:
            case 1:
                sp = GroundSpeed(abs(g_PlayerState.player->vel.x), abs(g_PlayerState.player->vel.y));
                if (dist < 0xc80000) {
                    ai->ground = g_PlayerState.player->pos.z + 0x190000;
                    ai->unknown21c = (int)(sp * 0.6f);
                } else {
                    ai->ground = g_PlayerState.player->pos.z;
                    ai->unknown21c = sp;
                }
                break;
            case 2:
                if ((o = (OBJECT *)ai->unknown98) != 0) {
                    if (VEHAI_OF(o)) {
                        ai->unknown21c = VEHAI_OF(o)->unknown21c;
                        ai->ground = VEHAI_OF(o)->ground;
                    } else {
                        ai->unknown21c = GroundSpeed(abs(o->vel.x), abs(o->vel.y));
                        ai->ground = ((OBJECT *)ai->unknown98)->pos.z;
                    }
                }
                break;
            case 3:
                if ((o = link->target) != 0) {
                    if (VEHAI_OF(o)) {
                        ai->unknown21c = VEHAI_OF(o)->unknown21c;
                        ai->ground = VEHAI_OF(o)->ground;
                        if (dist < 0xc80000) {
                            ai->unknown21c = (int)(ai->unknown21c * 0.85f);
                            ai->ground += 0x190000;
                        }
                    } else {
                        sp = GroundSpeed(abs(o->vel.x), abs(o->vel.y));
                        ai->unknown21c = sp;
                        ai->ground = link->target->pos.z;
                        if (dist < 0xc80000) {
                            ai->unknown21c = (int)(sp * 0.6f);
                            ai->ground += 0x190000;
                        }
                    }
                }
                break;
            case 4:
                ai->unknown21c = 0;
                ai->ground = dest.pos.z;
                break;
            default:
                ai->unknown21c = 0;
                ai->ground = dest.pos.z;
                break;
            }
        } else {
            ai->unknown21c = ai->unknownc8;
            ai->ground = *(int *)(pd + 0x90) + ground;
        }
        low = *(int *)(pd + 0xac) + ground;
        if (ai->ground < low)
            ai->ground = low;
        if (ai->unknown21c > ai->unknownc8)
            ai->unknown21c = ai->unknownc8;
        else if (ai->unknown21c < *(int *)(pd + 0xb0))
            ai->unknown21c = *(int *)(pd + 0xb0);
        ai->unknown220 = *(int *)(pd + 0x94);
        return;
    }
    if (Unknown44d360(obj, 0) > obj->pos.z) {
        m.type = 4;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        *(float *)&m.unknown08 = 0.0f;
        AddVehMsg(&m);
    } else {
        m.type = 3;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        *(float *)&m.unknown08 = 0.0f;
        AddVehMsg(&m);
    }
}

// 0x450610: the same as 0x450050.
void VehicleMode10d(OBJECT *obj)
{
    VEHAI_OF(obj)->mode = 0x10;
}

// 0x450630: near: in the second arm of `if (VEHAI_OF(t))` retail loads
// ai->def into ecx, ours into edx (2 instructions). The two arms have the
// same text. Tried in the second arm: a local for the definition or for
// the value, the assignment in the test, a goto, the two stores in the
// other order, VEHAI_OF(obj) for ai, one inline function for the two
// arms (wave 5; no change). The zero in ebx for the compares,
// the push and the stores comes from `else t = 0;` (not `t = 0` at the
// declaration). A vehicle looks for a target (it attacks it: the state 8, and
// the bits of the triggers of the two groups and paths); a dead vehicle
// falls (the command 4, or 3 on the ground).
void Unknown450630(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    OBJECT *t;
    VEHMSG m;

    if (!ai)
        return;
    if (obj->health > 0) {
        if (!(ai->def[0x64] & 2))
            t = FindPlaneTarget(obj);
        else
            t = 0;
        UpdateFlares(obj, ai, ai->def);
        if (t) {
            SetTrigBit4449c0(obj->group, t->group);
            SetTrigBit444a50(obj->pathid, t->group);
            SetTrigBit444ae0(obj->group, t->pathid);
            SetTrigBit444b70(obj->pathid, t->pathid);
            if (VEHAI_OF(t)) {
                SetVehicleTarget(obj, t);
                ai->unknowna4 = 0;
                ai->unknowna8 = *(int *)(ai->def + 0x68);
                if (ai->unknowna8)
                    ai->unknowna8 += Random() % 62;
            } else {
                SetVehicleTarget(obj, t);
                ai->unknowna4 = 0;
                ai->unknowna8 = *(int *)(ai->def + 0x68);
                if (ai->unknowna8)
                    ai->unknowna8 += Random() % 62;
            }
            ai->state = 8;
            SetTrigBit444a20(obj->group, t->group);
            SetTrigBit444ab0(obj->pathid, t->group);
            SetTrigBit444b40(obj->group, t->pathid);
            SetTrigBit444bf0(obj->pathid, t->pathid);
        } else
            PlaneFollowPath(obj, ai);
        return;
    }
    if (Unknown44d360(obj, 0) > obj->pos.z) {
        m.type = 4;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        *(float *)&m.unknown08 = 0.0f;
        AddVehMsg(&m);
    } else {
        m.type = 3;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        *(float *)&m.unknown08 = 0.0f;
        AddVehMsg(&m);
    }
}

// 0x450870: a command to a vehicle.
int VehicleCommand450870(OBJECT *obj, int *msg)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai && !VehOrderCommand(obj, msg) && !VehLinkCommand(obj, msg)) {
        switch (*msg) {
        case 1:
            ai->unknowna0 = msg[3];
            if (ai->state != 13 && ai->laststate != 13 && !(ai->def[0x60] & 2))
                ai->state = 10;
            break;
        case 3:
            ai->state = 13;
            return 1;
        case 4:
            ai->state = 15;
            return 1;
        default:
            return 0;
        }
    }
    return 1;
}

// 0x450910
void VehicleMode10(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    ai->mode = 0x10;
    obj->info->unknown108 = 0;
    ai->unknownc0 = 0;
    ai->unknownbc = 0;
}

// 0x450940
void Call450630(OBJECT *obj)
{
    Unknown450630(obj);
}

// 0x450960
int VehicleCommand450960(OBJECT *obj, int *msg)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai && !VehOrderCommand(obj, msg) && !VehLinkCommand(obj, msg)) {
        switch (*msg) {
        case 1:
            ai->unknowna0 = msg[3];
            if (ai->state != 13 && ai->laststate != 13 && !(ai->def[0x60] & 2))
                ai->state = 10;
            break;
        case 3:
            ai->state = 13;
            return 1;
        case 4:
            ai->state = 15;
            return 1;
        default:
            return 0;
        }
    }
    return 1;
}

extern "C" VECTOR *HeliAim(OBJECT *obj, int a, VECTOR *pos, int *target); // 0x436d80 (helicopter.cpp)

// The end of a command that changes the state of the vehicle.
#define LINKSTATE(ai) if ((ai)->laststate != 0x10) (ai)->state = 0x10; return 1;

// near: one pair of instructions. Retail's `je` of the state test goes to
// the `return 1` that follows the store of the state (after case 14); ours
// goes to the `return 1` of case 13, and the copy after the store has
// `pop edi` before the store. All forms below keep case 13's return as the
// target: `break` to a last `return 1` for the cases 13 and 18 or for each
// return, a dead trace before the return of case 13 or between the state
// change and its return, an inline function for case 13, case 13 as a
// `goto` to a block at the end of the function. A label in case 14 for the
// state change and one for `return 1`, with a `goto` in each other case,
// gives retail's code, but VC6 puts that block after case 19 (the last
// `goto`), not after case 14; the same with the block after `return 0`.
// 0x44d9f0: the commands 13..19 of a vehicle with a link (to the player):
// none, 1, escort the player or its target, follow the target of the
// player, go to the player or back to the start. 1: the command is used.
int VehLinkCommand(OBJECT *obj, int *msg)
{
    VEHAI *ai;
    OBJECT *o;

    ai = VEHAI_OF(obj);
    o = 0;
    if (ai) {
    if (!ai->link)
        goto none;
    switch (*msg) {
    case 13:
        VEHLINK_OF(ai)->mode = 0;
        ai->unknown98 = 0;
        VEHLINK_OF(ai)->target = 0;
        return 1;
    case 14:
        VEHLINK_OF(ai)->mode = 1;
        SetVehicleTarget(obj, 0);
        ai->unknown98 = 0;
        VEHLINK_OF(ai)->target = 0;
        LINKSTATE(ai)
    case 15:
        VEHLINK_OF(ai)->mode = 3;
        if (VEHLINK_OF(ai)->target == g_PlayerState.player)
            return 1;
        SetVehicleTarget(obj, 0);
        VEHLINK_OF(ai)->target = g_PlayerState.player;
        ai->unknown98 = 0;
        LINKSTATE(ai)
    case 16:
        VEHLINK_OF(ai)->mode = 3;
        HeliAim(g_PlayerState.player, 0, 0, (int *)&o);
        if (!o || VEHLINK_OF(ai)->target == o || o == obj)
            return 1;
        SetVehicleTarget(obj, 0);
        VEHLINK_OF(ai)->target = o;
        ai->unknown98 = 0;
        LINKSTATE(ai)
    case 17:
        VEHLINK_OF(ai)->mode = 2;
        HeliAim(g_PlayerState.player, 0, 0, (int *)&o);
        if (!o || ai->unknown98 == (int)o || o == obj)
            return 1;
        SetVehicleTarget(obj, o);
        ai->unknown98 = (DFINT)o;
        VEHLINK_OF(ai)->target = 0;
        LINKSTATE(ai)
    case 18:
        VEHLINK_OF(ai)->mode = 4;
        VEHLINK_OF(ai)->goal = g_PlayerState.player->place;
        ai->unknown98 = 0;
        VEHLINK_OF(ai)->target = 0;
        return 1;
    case 19:
        VEHLINK_OF(ai)->mode = 4;
        VEHLINK_OF(ai)->goal = VEHLINK_OF(ai)->start;
        SetVehicleTarget(obj, 0);
        ai->unknown98 = 0;
        VEHLINK_OF(ai)->target = 0;
        LINKSTATE(ai)
    default:
    none:
        return 0;
    }
    }
    return 1;
}
