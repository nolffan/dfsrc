// ptlfiles.cpp -- the interface of the game to the particle system: spawn
// an effect, move it, stop it, the effects at the points of a model, the
// sounds of the effects; the files of the effects.
// Reconstructed for dfsrc from dfbhd.exe (0x559250..0x55d400).

#define PARTICLE_API
#include "dfint.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <d3dx8math.h>
#include "object.h"
#include "objtype.h"
#include "world.h"
#include "client.h"
#include "sound.h"
#include "particle.h"
#include "ptldraw.h"
#include "sky.h"
// nlib.h for HEAP (g_PtlHeap). Its mem_HeapRealloc has three arguments,
// that of particle.h has four: the name of the nlib.h one is changed here.
#define mem_HeapRealloc nlib_mem_HeapRealloc
#define mem_InitHeap nlib_mem_InitHeap
#include "nlib.h"
#undef mem_InitHeap
extern "C" int mem_InitHeap(HEAP *heap, int align, int size, char *name); // 0x563de0 (four arguments, as particle.cpp)
#undef mem_HeapRealloc

int FindRenderItem(VECTOR *p);                               // 0x526b00 (render.cpp)
extern "C" {
int ClipSphere(VIEW *v, VECTOR *p, int r);                   // 0x4187e0
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);       // 0x560240
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int a);          // 0x55f260
USERPOINT *FindUserPoint(MODEL *model, char *name);          // 0x518ab0
void PlaySoundVolume(SNDSET *set, VECTOR *pos, int volume);  // 0x4be930
void FindStaticHit(VECTOR *pos, void *out, int *unknown);     // 0x4753a0
int FreeParticles(void);
void ResetParticles(void);
void UpdateParticles(void);
void SetEffectCallback(EFFECT *effect, DFINT fn, WEAPON *data);
void MoveObjectEffect(OBJECT *obj);
int SpawnPointEffects(OBJECT *obj, MODEL *model, char *point, char *name);
int SpawnPointEffectsN(OBJECT *obj, MODEL *model, char *point, char *name, EFFECT **out, int max);
void RestartParticles(void);
void ParticlesLost(void);
void FreeParticleTextures(void);
void ParticlesRestore(void);
void StopNamedEffects(OBJECT *owner, char *name);
void SetEffectDir(EFFECT *effect, VECTOR *dir);
void StopEffect2(EFFECT *effect);
int SphereVisible(PSPHERE *s);
SNDSET *PlayEffectSound(char *name, SNDSET *set, D3DXVECTOR3 *pos);
SNDSET *FindEffectSound(char *name);
int EffectVisible(struct EFFECTMASK *e);
void ToggleParticles(void);
void LoadStockEffects(void);
int InitParticles(unsigned int key);
void SetParticleLight(int frame);
void DrawParticles(void);
void Error(char *message);                                   // 0x4c5ee0 (startup.h)
extern "C++" void Ghw_SetBlendMode(DWORD mode);              // 0x5aabf0 (glib.h)
void SetParticleScale(float scale);
}

extern char g_9f25a9;                                        // 0x9f25a9 (gameloop.cpp)
extern char g_SoundBank[];                                   // 0x9fb900, a SNDBANK (dbf.cpp)
extern "C" VIEW g_Camera;                                    // 0x715930
extern int g_ObjectMasks[0x4b1];                             // 0xdc3e54

// The matrix of an object (OBJECT+0x88).
#define OBJMATRIX(obj) (&OBJF(obj, MATRIX, 0x88))

// A point of a model where effects start (0x30 bytes).
struct EFFECTPOINT {
    VECTOR pos;                                 // +0x00
    VECTOR dir;                                 // +0x0c
    char unknown18[0x20 - 0x18];
    char name[0x10];                            // +0x20
};

// The copies of the inline functions of d3dx8math.inl that are not
// inlined (0x55bd70..0x55bf2e): the image has them in this object. Their
// callers are not written yet; these references emit them.
D3DXVECTOR3 &(D3DXVECTOR3::*g_Vec3AddTo)(CONST D3DXVECTOR3 &) = &D3DXVECTOR3::operator+=;
D3DXVECTOR3 &(D3DXVECTOR3::*g_Vec3SubFrom)(CONST D3DXVECTOR3 &) = &D3DXVECTOR3::operator-=;
D3DXVECTOR3 &(D3DXVECTOR3::*g_Vec3ScaleBy)(FLOAT) = &D3DXVECTOR3::operator*=;
D3DXVECTOR3 (D3DXVECTOR3::*g_Vec3Plus)(CONST D3DXVECTOR3 &) const = &D3DXVECTOR3::operator+;
D3DXVECTOR3 (D3DXVECTOR3::*g_Vec3Times)(FLOAT) const = &D3DXVECTOR3::operator*;
FLOAT (*g_Vec3Length)(CONST D3DXVECTOR3 *) = D3DXVec3Length;
FLOAT (*g_Vec3Dot)(CONST D3DXVECTOR3 *, CONST D3DXVECTOR3 *) = D3DXVec3Dot;

// The numbers of the stock effects, in the order of g_StockEffects (each
// entry points to one). A name g_Effect_<name> is that of its effect.
int g_ArtySound;                                             // 0xe91d68
int g_EffectTable;                                           // 0xe91d6c
int g_Effect_BullVDirt;                                      // 0xe91d70
int g_e91d74;                                                // 0xe91d74
int g_Effect_BullVGrass;                                     // 0xe91d78
int g_Effect_BullVMetal;                                     // 0xe91d7c
int g_Effect_BullVMud;                                       // 0xe91d80
int g_Effect_BullVSand;                                      // 0xe91d84
int g_Effect_BullVSnow;                                      // 0xe91d88
int g_Effect_BullVStone;                                     // 0xe91d8c
int g_e91d90;                                                // 0xe91d90, the smoke effect
int g_Effect_pover_bana;                                     // 0xe91d94
int g_Effect_pover_cact;                                     // 0xe91d98
int g_Effect_pover_cbls;                                     // 0xe91d9c
int g_Effect_pover_mrsh;                                     // 0xe91da0
int g_Effect_pover_palm;                                     // 0xe91da4
int g_Effect_pover_pine;                                     // 0xe91da8
int g_Effect_pover_scrb;                                     // 0xe91dac
int g_Effect_pover_spin;                                     // 0xe91db0
int g_SmokeEffect;                                           // 0xe91db4
int g_TreeEffect1;                                           // 0xe91db8
int g_TreeEffect2;                                           // 0xe91dbc
int g_Effect_WaterExp;                                       // 0xe91dc0
int g_Effect_sboatwake;                                      // 0xe91dc4
int g_Effect_sboatwakef;                                     // 0xe91dc8
int g_Effect_snowmobilewake;                                 // 0xe91dcc
int g_Effect_DirtWake;                                       // 0xe91dd0
int g_Effect_WaterSplash;                                    // 0xe91dd4
int g_Effect_Boatexp_Bub2m;                                  // 0xe91dd8
int g_Effect_Boatexp_Bub2s;                                  // 0xe91ddc
int g_e91de0;                                                // 0xe91de0
int g_Effect_Boatexp_Bubs;                                   // 0xe91de4
int g_Effect_Boatexp_Lastbubm;                               // 0xe91de8
int g_Effect_Boatexp_Lastbubs;                               // 0xe91dec
int g_e91df0;                                                // 0xe91df0
int g_e91df4;                                                // 0xe91df4
int g_Effect_Boatexp_Shocks;                                 // 0xe91df8
int g_Effect_DebrisExp;                                      // 0xe91dfc
int g_Effect_DebrisFlamel;                                   // 0xe91e00
int g_Effect_DebrisFlamem;                                   // 0xe91e04
int g_Effect_DebrisFlames;                                   // 0xe91e08
int g_Effect_DebrisSmokel;                                   // 0xe91e0c
int g_Effect_DebrisSmokem;                                   // 0xe91e10
int g_Effect_DebrisSmokes;                                   // 0xe91e14
int g_Effect_DemoDust;                                       // 0xe91e18
int g_Effect_DemoDustM;                                      // 0xe91e1c
int g_e91e20;                                                // 0xe91e20
int g_Effect_ManFire;                                        // 0xe91e24
int g_Effect_ManFires;                                       // 0xe91e28
int g_e91e2c;                                                // 0xe91e2c
int g_Effect_LargeSplash;                                    // 0xe91e30
int g_LodMin;                                                // 0xe91e34
int g_Effect_RwWater;                                        // 0xe91e38
int g_Effect_RwSnow;                                         // 0xe91e3c
int g_Effect_RwGrass;                                        // 0xe91e40
int g_LodMax;                                                // 0xe91e44
int g_Effect_ShipSmoke;                                      // 0xe91e48
int g_Effect_SmlSplash;                                      // 0xe91e4c
int g_Effect_VexpS;                                          // 0xe91e50
int g_Effect_VexpM;                                          // 0xe91e54
int g_Effect_VexpL;                                          // 0xe91e58
int g_Effect_VexpSL;                                         // 0xe91e5c
int g_Effect_BurnScar;                                       // 0xe91e60
int g_Effect_DustBounce;                                     // 0xe91e64
int g_Effect_DustBounceS;                                    // 0xe91e68
int g_Effect_DustBounceF;                                    // 0xe91e6c
int g_e91e70;                                                // 0xe91e70
int g_e91e74;                                                // 0xe91e74
int g_Effect_Type6Bubs;                                      // 0xe91e78
int g_e91e7c;                                                // 0xe91e7c
int g_e91e80;                                                // 0xe91e80
int g_Effect_PDust_S;                                        // 0xe91e84
int g_Effect_PDust_M;                                        // 0xe91e88
int g_Effect_PDust_L;                                        // 0xe91e8c
int g_Effect_ShockWater;                                     // 0xe91e90
PtlArray *g_ParticleDefs;                                    // 0xe91e94
HEAP g_PtlHeap;                                              // 0xe91e98
_ParticleManager *g_ParticleManager;                         // 0xe91f14
int g_ParticleDefCount;                                      // 0xe91f1c, in g_ParticleDefs
int g_StockCloned;                                           // 0xe91f20
int g_ParticlesOn = 1;                                       // 0x654460

// The two emitters of this file (0x19c bytes; vtables 0x612148 and
// 0x61219c). Their constructors are inline (the factories), their
// destructors only end the emitter (the link folded them into one,
// 0x55b3b0).
class _PtlEmitterA : public _PtlEmitter {
public:
    DFINT unknown14c;                             // +0x14c
    char unknown150[0x15c - 0x150];
    D3DXMATRIX frame;                           // +0x15c

    _PtlEmitterA(int a, _ParticleManager *m) : _PtlEmitter(a, m) {}
    ~_PtlEmitterA();                                             // (0x55b3b0)
    void Start(PTLSPAWN *s, _ParticleEffect *e);                 // 0x5592a0
    int Vf08();                                                  // 0x5594c0
    int Emit(D3DXVECTOR3 *dir, D3DXVECTOR3 *up, float a, float b, int index, _PtlEmitter *src, int e); // 0x5594d0
    void Move(float dt);                                         // 0x559740
    void Vf28(int pass, unsigned short *idx, int n);             // 0x55aad0
};

// The second emitter: the first one with another draw (its vtable has the
// functions of _PtlEmitterA in the other slots).
class _PtlEmitterB : public _PtlEmitterA {
public:
    _PtlEmitterB(int a, _ParticleManager *m) : _PtlEmitterA(a, m) {}
    ~_PtlEmitterB();                                             // 0x55b3b0
    void Vf28(int pass, unsigned short *idx, int n);             // 0x55b3c0
};

_PtlEmitter *CreateEmitterA(_ParticleManager *m, int a);
_PtlEmitter *CreateEmitterB(_ParticleManager *m, int a);
int EmitterBFlag(unsigned int flags);
void PtlTrace(unsigned int v);          // never defined: no call is emitted

// 0x559250: makes the first emitter known to the particle system.
// (InitParticles calls it: not inline.)
#pragma auto_inline(off)
void RegisterEmitterA(_ParticleManager *pm)
{
    pm->AddHandler((void *)CreateEmitterA, 0, 0x7ffedf7, 7, 0);
}
#pragma auto_inline(on)

_PtlEmitterA::~_PtlEmitterA()
{
}

// 0x5592a0: starts the emitter; its frame turns the axes onto the
// direction of the definition.
void _PtlEmitterA::Start(PTLSPAWN *s, _ParticleEffect *e)
{
    float *d = (float *)((char *)unknown04 + 8);

    _PtlEmitter::Start(s, e);
    unknown14c = _PtlEmitter::Vf08() + (int)buf;
    D3DXVECTOR3 dir(d[0x3c7], d[0x3c8], d[0x3c9]);
    D3DXVECTOR3 up(0.0f, 0.0f, 1.0f);
    D3DXVECTOR3 right;
    D3DXVec3Normalize(&dir, &dir);
    if (fabs(D3DXVec3Dot(&up, &dir)) > 0.95)
        up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
    D3DXVec3Cross(&right, &dir, &up);
    D3DXVec3Normalize(&right, &right);
    D3DXVec3Cross(&up, &right, &dir);
    D3DXVec3Normalize(&up, &up);
    D3DXMatrixIdentity(&frame);
    frame._11 = right.x;
    frame._12 = right.y;
    frame._13 = right.z;
    frame._21 = dir.x;
    frame._22 = dir.y;
    frame._23 = dir.z;
    frame._31 = up.x;
    frame._32 = up.y;
    frame._33 = up.z;
}

// 0x5594c0
int _PtlEmitterA::Vf08()
{
    return _PtlEmitter::Vf08() + 0x14;
}

// The random number 0..1 of the emitters.
#define PTLRAND() ((rand() & 0x3ff) * (1.0f / 1023.0f))
// A random number -1..1.
#define PTLSIGNED() (2.0f * (PTLRAND() - 0.5f))

// 0x5594d0: a new particle of the first emitter: after the common part, its
// random values (the start of the two ranges, the spins: a random sign
// unless the definition has the flag 0x800000), the colour of the light at
// its place; a particle that comes from another one (index) can keep its
// values (the flag 0x400000).
int _PtlEmitterA::Emit(D3DXVECTOR3 *dir, D3DXVECTOR3 *up, float a, float b, int index,
                       _PtlEmitter *src, int e)
{
    char *d;
    float *sp;
    char *sr;
    char *rec;
    float *ext;
    float sign;
    int off;
    PLACE place;

    if (_PtlEmitter::Emit(dir, up, a, b, index, src, e)) {
        d = (char *)unknown04 + 8;
        sp = 0;
        sr = 0;
        if (index != -1) {
            off = src->unknownfc * index;
            sr = (char *)src->buf + off;
            sp = (float *)(((_PtlEmitterA *)src)->unknown14c + off);
        }
        off = (unknownf8 - 1) * unknownfc;
        rec = (char *)buf + off;
        ext = (float *)(unknown14c + off);
        ext[0] = PTLRAND() * *(float *)(d + 0xef0) + *(float *)(d + 0xee4);
        sign = 1.0f;
        if (!(*(int *)(d + 0x84) & 0x800000))
            sign = (float)((rand() & 1) * 2 - 1);
        ext[1] = sign * *(float *)(d + 0xefc) + PTLSIGNED() * *(float *)(d + 0xf00);
        ext[2] = PTLRAND() * *(float *)(d + 0xef4) + *(float *)(d + 0xee8);
        if (!(*(int *)(d + 0x84) & 0x800000))
            sign = (float)((rand() & 1) * 2 - 1);
        ext[3] = sign * *(float *)(d + 0xf04) + PTLSIGNED() * *(float *)(d + 0xf08);
        if (!(*(int *)(d + 0x84) & 0x800000))
            sign = (float)((rand() & 1) * 2 - 1);
        ext[4] = (sign * *(float *)(d + 0xf14) + PTLSIGNED() * *(float *)(d + 0xf18)) *
                 (3.1415927f / 180.0f);
        D3DToVec(&place.pos, (D3DVECTOR *)(rec + 0x18));
        *(int *)(rec + 0xc) = FindRenderItem(&place.pos);
        if ((*(int *)(d + 0x84) & 0x400000) && sr && sp) {
            ext[0] = sp[0];
            ext[2] = sp[2];
            *(int *)(rec + 0x3c) = *(int *)(sr + 0x3c);
        }
        if (*(unsigned char *)(d + 0x88) & 4)
            D3DXVec3TransformCoord((D3DXVECTOR3 *)(rec + 0x18), (D3DXVECTOR3 *)(rec + 0x18), &frame);
        return 1;
    }
    return 0;
}

extern D3DXVECTOR3 g_PtlAxis;                                // 0xe91b18 (particle.cpp)
void RenderItemAxisForce(int id, VECTOR *p, VECTOR *force);  // 0x526780 (render.cpp)
extern "C" void RenderItemForce(int id, VECTOR *p, VECTOR *force, int *strength); // 0x526d20 (render.cpp)
// A test of the path of a particle against the world: a folded function
// that returns 0 (0x44dbe0).
extern "C" int Unknown44dbe0(D3DXVECTOR3 *from, D3DXVECTOR3 *to, D3DXVECTOR3 *normal,
                             D3DXVECTOR3 *hit, int a, int *material);

// A field of a particle at its offset.
#define PF(p, T, off) (*(T *)((char *)(p) + (off)))

// 0x559740: moves the particles of the first emitter by dt ("move" 1: the
// gravity down; 2: the gravity to the emitter), with the test of the
// world (the flags of the definition: 0x8000 the particle dies, 0x2000 it
// bounces with the sound of the material, 0x4000 it slides), the wind,
// the pushes of the render items, the two angles of the particle, the
// turn of the particles around the axis of the definition, and the
// motion of the emitter; then the bounds of the particles.
// The angles in degrees use 57.295776f (0x42652ee0, retail 0x612198): this
// is D3DXToDegree, 180.0f / D3DX_PI. 57.29578f is the next float.
// near: retail calls the D3DXVECTOR3 operators that it does not inline
// (0x55bd70..0x55bf10, 0x5536a0, 0x5561f0); the slide keeps the result of
// w + n * k in no place (docs/RETAIL_BUGS.md). Retail has 1464
// instructions, this code has 1567: the structure of the source is not
// the same. The differences from the start of the function (wave 6, not
// yet changed in the code):
//  - 0x55974d: retail loads the definition with `add $8` (the fields
//    0x8c and 0x90 are 0x84 and 0x88 of a member at +8 of the definition).
//  - 0x559783: retail keeps `lea 0x150(%esi)` and stores 0 to +0x158,
//    +0x154 and +0x150 directly (as the bounds above, z first); this code
//    makes a D3DXVECTOR3 temporary in the frame.
//  - 0x5597db: retail keeps `flags & 0x2000` and `flags & 0x4000` in
//    registers, sets coll to 0, then to 1 with `test $0x80,%ah`, then ORs
//    2 and 4 in memory (-0x14(%ebp)); this code has coll in ebx with
//    `shr $15; and $1`.
//  - 0x559810: retail has `flds pos.x; fsubs 0x24(this)` (this code:
//    `flds 0x24; fsubrs pos.x`).
//  - 0x559875: in the first loop retail tests coll first and jumps to
//    0x559a10 when it is not 0. The path with no collision test comes
//    first and has its own copy of the code after the move (0x5598a0 to
//    0x559a0b: the gravity, the drag through the constructor 0x5536a0 and
//    operator-= 0x55be20, the wind through 0x5536a0 and operator+=
//    0x55bd70, and the render items); it joins the other path only at
//    0x559ec6. Thus the source has the code after the move two times in
//    the first loop (or an inline function), not a `goto`.
void _PtlEmitterA::Move(float dt)
{
    char *d;
    char *p;
    float *ext;
    float *e;
    unsigned int flags;
    unsigned int move;
    int force;
    int items;
    int coll;
    int spin;
    int follow;
    int i;
    int mat;
    int strength;
    float len;
    float speed;
    float k;
    float f;
    float d1, d2;
    D3DXVECTOR3 dpos;
    D3DXVECTOR3 r;
    D3DXVECTOR3 w;
    D3DXVECTOR3 refl;
    D3DXVECTOR3 a, b, c;
    D3DXVECTOR3 rel;
    VECTOR ip, iv;
    D3DXQUATERNION q;
    D3DXMATRIX mr, mt;

    d = (char *)unknown04;
    unknownd4.z = 1e15f;
    unknownd4.y = 1e15f;
    unknownd4.x = 1e15f;
    unknowne0.z = -1e15f;
    unknowne0.y = -1e15f;
    unknowne0.x = -1e15f;
    PF(this, D3DXVECTOR3, 0x150) = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    if (PF(d, int, 0x8c) & 0x400)
        PF(this, D3DXVECTOR3, 0x150) = g_PtlAxis;
    flags = PF(d, unsigned int, 0x8c);
    force = flags & 0x1000;
    items = flags & 0x800 | force;
    coll = (flags & 0x8000) != 0;
    if (flags & 0x2000)
        coll |= 2;
    if (flags & 0x4000)
        coll |= 4;
    move = PF(d, unsigned int, 0x90);
    dpos.x = pos.x - PF(this, float, 0x24);
    spin = move & 4;
    follow = flags & 0x80000;
    dpos.y = pos.y - PF(this, float, 0x28);
    dpos.z = pos.z - PF(this, float, 0x2c);
    if (move & 1) {
        p = (char *)buf;
        ext = (float *)unknown14c;
        for (i = 0; i < unknownf8; i++) {
            if (coll) {
                static PTLDVEC to, normal, hit;

                *(D3DXVECTOR3 *)&to = PF(p, D3DXVECTOR3, 0x18);
                *(D3DXVECTOR3 *)&to += PF(p, D3DXVECTOR3, 0x24) * dt;
                mat = 0;
                if (Unknown44dbe0(&PF(p, D3DXVECTOR3, 0x18), (D3DXVECTOR3 *)&to,
                                  (D3DXVECTOR3 *)&normal, (D3DXVECTOR3 *)&hit,
                                  *(int *)unknown10, &mat)) {
                    if ((coll & 1) && (PF(p, int, 0x10) = 0, unknownf0)) {
                        if (PF(unknown04, char, 0x8c) & 0x10)
                            *(int *)((char *)unknownf0 + (p - (char *)buf) / unknownfc * unknownfc) = 0;
                        if (unknownf0 && unknown0c) {
                            e = (float *)(unknown14c + i * unknownfc);
                            a = D3DXVECTOR3(0.0f, 0.0f, -1.0f);
                            b = D3DXVECTOR3(normal.x, 0.0f, normal.z);
                            c = D3DXVECTOR3(normal.x, normal.y, 0.0f);
                            D3DXVec3Normalize(&b, &b);
                            D3DXVec3Normalize(&c, &c);
                            d1 = D3DXVec3Dot(&a, &b);
                            d2 = D3DXVec3Dot(&b, (D3DXVECTOR3 *)&normal);
                            e[0] = (float)acos(d1) * 57.295776f;
                            e[2] = (float)acos(d2) * 57.295776f;
                            PF(p, float, 0x3c) = 0.0f;
                            PF(p, D3DXVECTOR3, 0x18) = *(D3DXVECTOR3 *)&hit;
                        }
                    }
                    if (coll & 2) {
                        r = *(D3DXVECTOR3 *)&hit - PF(p, D3DXVECTOR3, 0x18);
                        len = D3DXVec3Length(&r);
                        speed = D3DXVec3Length(&PF(p, D3DXVECTOR3, 0x24));
                        r *= 1.0f / len;
                        k = -(r.y * normal.y) + -(r.z * normal.z) + -(r.x * normal.x);
                        refl = D3DXVECTOR3(k * normal.x * 2.0f + r.x, k * normal.y * 2.0f + r.y,
                                           k * normal.z * 2.0f + r.z);
                        D3DXVec3Normalize(&refl, &refl);
                        PF(p, D3DXVECTOR3, 0x24) = refl * speed * PF(this, float, 0x13c);
                        PF(p, D3DXVECTOR3, 0x18) = *(D3DXVECTOR3 *)&hit + refl * ((speed - len) * dt);
                        if (mat < 0)
                            mat = 0;
                        else if (mat > 0x13)
                            mat = 0x13;
                        if (PF(unknown04, char, 0xf74 + mat * 0x20))
                            PF(unknown04, SNDSET *, 0x11f4 + mat * 4) =
                                PlayEffectSound(&PF(unknown04, char, 0xf74 + mat * 0x20),
                                                PF(unknown04, SNDSET *, 0x11f4 + mat * 4),
                                                (D3DXVECTOR3 *)&hit);
                    }
                    if (coll & 4) {
                        w = PF(p, D3DXVECTOR3, 0x18) + PF(p, D3DXVECTOR3, 0x24) * dt - *(D3DXVECTOR3 *)&hit;
                        k = -(w.y * normal.y) + -(w.z * normal.z) + -(w.x * normal.x);
                        r = w + *(D3DXVECTOR3 *)&normal * k;
#ifdef DFSRC_MODERN
                        // the slide: the velocity along the surface (the
                        // part into the surface removed), times the bounce
                        // factor. Retail keeps the direction into the
                        // surface (RETAIL_BUGS.md).
                        {
                            D3DXVECTOR3 &v = PF(p, D3DXVECTOR3, 0x24);
                            float kv = -(v.y * normal.y) + -(v.z * normal.z) + -(v.x * normal.x);

                            v = v + *(D3DXVECTOR3 *)&normal * kv;
                        }
#endif
                        PF(p, D3DXVECTOR3, 0x24) *= PF(this, float, 0x13c);
                        PF(p, D3DXVECTOR3, 0x18) = *(D3DXVECTOR3 *)&hit;
                    }
                    goto moved1;
                }
            }
            PF(p, float, 0x18) = dt * PF(p, float, 0x24) + PF(p, float, 0x18);
            PF(p, float, 0x1c) = dt * PF(p, float, 0x28) + PF(p, float, 0x1c);
            PF(p, float, 0x20) = dt * PF(p, float, 0x2c) + PF(p, float, 0x20);
moved1:
            PF(p, float, 0x28) = dt * PF(this, float, 0x134) + PF(p, float, 0x28);
            f = dt * PF(this, float, 0x138);
            PF(p, D3DXVECTOR3, 0x24) -= D3DXVECTOR3(f * PF(p, float, 0x24), f * PF(p, float, 0x28),
                                                    f * PF(p, float, 0x2c));
            PF(p, int, 0x44) = 0;
            PF(p, float, 0x3c) = dt * PF(p, float, 0x40) + PF(p, float, 0x3c);
            if (!(PF(unknown04, char, 0x8c) & 4))
                PF(p, float, 0x10) -= dt;
            PF(p, float, 0x30) = dt * PF(p, float, 0x34) + PF(p, float, 0x30);
            PF(p, D3DXVECTOR3, 0x18) += D3DXVECTOR3(dt * PF(this, float, 0x150), dt * PF(this, float, 0x154),
                                                    dt * PF(this, float, 0x158));
            if (items) {
                D3DToVec(&ip, &PF(p, D3DXVECTOR3, 0x18));
                D3DToVec(&iv, &PF(p, D3DXVECTOR3, 0x24));
                if ((char)((p - (char *)buf) / 0x48 + (int)PF(p, float, 0x30)) % 16 == 15)
                    PF(p, int, 0xc) = FindRenderItem(&ip);
                if (PF(p, int, 0xc)) {
                    if (force)
                        RenderItemForce(PF(p, int, 0xc), &ip, &iv, &strength);
                    else
                        RenderItemAxisForce(PF(p, int, 0xc), &ip, &iv);
                    VecToD3D(&PF(p, D3DXVECTOR3, 0x24), &iv);
                }
            }
            ext[2] = dt * ext[3] + ext[2];
            ext[0] = dt * ext[1] + ext[0];
            if (spin) {
                rel = D3DXVECTOR3(PF(p, float, 0x18) - pos.x, PF(p, float, 0x1c) - pos.y,
                                  PF(p, float, 0x20) - pos.z);
                D3DXQuaternionRotationAxis(&q, &PF(unknown04, D3DXVECTOR3, 0xf24), dt * ext[4]);
                D3DXMatrixRotationQuaternion(&mr, &q);
                D3DXMatrixTranslation(&mt, rel.x, rel.y, rel.z);
                D3DXMatrixMultiply(&mt, &mt, &mr);
                D3DXVECTOR3 origin(0.0f, 0.0f, 0.0f);
                D3DXVec3TransformCoord(&PF(p, D3DXVECTOR3, 0x18), &origin, &mt);
                D3DXVec3TransformNormal(&PF(p, D3DXVECTOR3, 0x24), &PF(p, D3DXVECTOR3, 0x24), &mr);
                PF(p, D3DXVECTOR3, 0x18) += *(D3DXVECTOR3 *)&pos;
            }
            if (follow) {
                PF(p, float, 0x18) = dpos.x + PF(p, float, 0x18);
                PF(p, float, 0x1c) = dpos.y + PF(p, float, 0x1c);
                PF(p, float, 0x20) = dpos.z + PF(p, float, 0x20);
            }
            D3DXVec3Minimize((D3DXVECTOR3 *)&unknownd4, &PF(p, D3DXVECTOR3, 0x18), (D3DXVECTOR3 *)&unknownd4);
            D3DXVec3Maximize((D3DXVECTOR3 *)&unknowne0, &PF(p, D3DXVECTOR3, 0x18), (D3DXVECTOR3 *)&unknowne0);
            p += unknownfc;
            ext = (float *)((char *)ext + unknownfc);
        }
    } else if (move & 2) {
        ext = (float *)unknown14c;
        p = (char *)buf;
        for (i = 0; i < unknownf8; i++) {
            if (!coll) {
                PF(p, float, 0x18) = dt * PF(p, float, 0x24) + PF(p, float, 0x18);
                PF(p, float, 0x1c) = dt * PF(p, float, 0x28) + PF(p, float, 0x1c);
                PF(p, float, 0x20) = dt * PF(p, float, 0x2c) + PF(p, float, 0x20);
            } else {
                static PTLDVEC to, normal, hit;

                *(D3DXVECTOR3 *)&to = PF(p, D3DXVECTOR3, 0x18);
                *(D3DXVECTOR3 *)&to += PF(p, D3DXVECTOR3, 0x24) * dt;
                mat = 0;
                if (!Unknown44dbe0(&PF(p, D3DXVECTOR3, 0x18), (D3DXVECTOR3 *)&to,
                                   (D3DXVECTOR3 *)&normal, (D3DXVECTOR3 *)&hit,
                                   *(int *)unknown10, &mat)) {
                    PF(p, float, 0x18) = dt * PF(p, float, 0x24) + PF(p, float, 0x18);
                    PF(p, float, 0x1c) = dt * PF(p, float, 0x28) + PF(p, float, 0x1c);
                    PF(p, float, 0x20) = dt * PF(p, float, 0x2c) + PF(p, float, 0x20);
                } else {
                    if ((coll & 1) && (PF(p, int, 0x10) = 0, unknownf0)) {
                        if (PF(unknown04, char, 0x8c) & 0x10)
                            *(int *)((char *)unknownf0 + (p - (char *)buf) / unknownfc * unknownfc) = 0;
                        if (unknownf0 && unknown0c) {
                            e = (float *)(unknown14c + i * unknownfc);
                            a = D3DXVECTOR3(0.0f, 0.0f, -1.0f);
                            b = D3DXVECTOR3(normal.x, 0.0f, normal.z);
                            c = D3DXVECTOR3(normal.x, normal.y, 0.0f);
                            D3DXVec3Normalize(&b, &b);
                            D3DXVec3Normalize(&c, &c);
                            d1 = D3DXVec3Dot(&a, &b);
                            d2 = D3DXVec3Dot(&b, (D3DXVECTOR3 *)&normal);
                            e[0] = (float)acos(d1) * 57.295776f;
                            e[2] = (float)acos(d2) * 57.295776f;
                            PF(p, float, 0x3c) = 0.0f;
                            PF(p, D3DXVECTOR3, 0x18) = *(D3DXVECTOR3 *)&hit;
                        }
                    }
                    if (coll & 2) {
                        r = *(D3DXVECTOR3 *)&hit - PF(p, D3DXVECTOR3, 0x18);
                        len = D3DXVec3Length(&r);
                        speed = D3DXVec3Length(&PF(p, D3DXVECTOR3, 0x24));
                        r *= 1.0f / len;
                        k = -(r.y * normal.y) + -(r.z * normal.z) + -(r.x * normal.x);
                        refl = D3DXVECTOR3(k * normal.x * 2.0f + r.x, k * normal.y * 2.0f + r.y,
                                           k * normal.z * 2.0f + r.z);
                        D3DXVec3Normalize(&refl, &refl);
                        PF(p, D3DXVECTOR3, 0x24) = refl * speed * PF(this, float, 0x13c);
                        PF(p, D3DXVECTOR3, 0x18) = *(D3DXVECTOR3 *)&hit + refl * ((speed - len) * dt);
                        if (mat < 0)
                            mat = 0;
                        else if (mat > 0x13)
                            mat = 0x13;
                        if (PF(unknown04, char, 0xf74 + mat * 0x20))
                            PF(unknown04, SNDSET *, 0x11f4 + mat * 4) =
                                PlayEffectSound(&PF(unknown04, char, 0xf74 + mat * 0x20),
                                                PF(unknown04, SNDSET *, 0x11f4 + mat * 4),
                                                (D3DXVECTOR3 *)&hit);
                    }
                    if (coll & 4) {
                        w = PF(p, D3DXVECTOR3, 0x18) + PF(p, D3DXVECTOR3, 0x24) * dt - *(D3DXVECTOR3 *)&hit;
                        k = -(w.y * normal.y) + -(w.z * normal.z) + -(w.x * normal.x);
                        r = w + *(D3DXVECTOR3 *)&normal * k;
#ifdef DFSRC_MODERN
                        // the slide: the velocity along the surface (the
                        // part into the surface removed), times the bounce
                        // factor. Retail keeps the direction into the
                        // surface (RETAIL_BUGS.md).
                        {
                            D3DXVECTOR3 &v = PF(p, D3DXVECTOR3, 0x24);
                            float kv = -(v.y * normal.y) + -(v.z * normal.z) + -(v.x * normal.x);

                            v = v + *(D3DXVECTOR3 *)&normal * kv;
                        }
#endif
                        PF(p, D3DXVECTOR3, 0x24) *= PF(this, float, 0x13c);
                        PF(p, D3DXVECTOR3, 0x18) = *(D3DXVECTOR3 *)&hit;
                    }
                }
            }
            {
                static PTLDVEC t;

                t.x = PF(p, float, 0x18) - pos.x;
                t.y = PF(p, float, 0x1c) - pos.y;
                t.z = PF(p, float, 0x20) - pos.z;
                D3DXVec3Normalize((D3DXVECTOR3 *)&t, (D3DXVECTOR3 *)&t);
                if (PF(this, int, 0xcc)) {
                    e = &PF(unknown04, float, 0xf48);
                    D3DXVec3TransformNormal((D3DXVECTOR3 *)&t, (D3DXVECTOR3 *)&t, &PF(this, D3DXMATRIX, 0x7c));
                    t.x *= e[0];
                    t.y *= e[1];
                    t.z *= e[2];
                    D3DXVec3TransformNormal((D3DXVECTOR3 *)&t, (D3DXVECTOR3 *)&t, &PF(this, D3DXMATRIX, 0x3c));
                }
                PF(p, float, 0x24) = t.x * PF(this, float, 0x134) * dt + PF(p, float, 0x24);
                PF(p, float, 0x28) = t.y * PF(this, float, 0x134) * dt + PF(p, float, 0x28);
                PF(p, float, 0x2c) = t.z * PF(this, float, 0x134) * dt + PF(p, float, 0x2c);
            }
            f = dt * PF(this, float, 0x138);
            w = D3DXVECTOR3(f * PF(p, float, 0x24), f * PF(p, float, 0x28), f * PF(p, float, 0x2c));
            PF(p, float, 0x24) -= w.x;
            PF(p, float, 0x28) -= w.y;
            PF(p, float, 0x2c) -= w.z;
            PF(p, int, 0x44) = 0;
            PF(p, float, 0x3c) = dt * PF(p, float, 0x40) + PF(p, float, 0x3c);
            if (!(PF(unknown04, char, 0x8c) & 4))
                PF(p, float, 0x10) -= dt;
            PF(p, float, 0x30) = dt * PF(p, float, 0x34) + PF(p, float, 0x30);
            w = D3DXVECTOR3(dt * PF(this, float, 0x150), dt * PF(this, float, 0x154), dt * PF(this, float, 0x158));
            PF(p, float, 0x18) = w.x + PF(p, float, 0x18);
            PF(p, float, 0x1c) = w.y + PF(p, float, 0x1c);
            PF(p, float, 0x20) = w.z + PF(p, float, 0x20);
            if (items) {
                D3DToVec(&ip, &PF(p, D3DXVECTOR3, 0x18));
                D3DToVec(&iv, &PF(p, D3DXVECTOR3, 0x24));
                if ((char)((p - (char *)buf) / 0x48 + (int)PF(p, float, 0x30)) % 16 == 15)
                    PF(p, int, 0xc) = FindRenderItem(&ip);
                if (PF(p, int, 0xc)) {
                    if (force)
                        RenderItemForce(PF(p, int, 0xc), &ip, &iv, &strength);
                    else
                        RenderItemAxisForce(PF(p, int, 0xc), &ip, &iv);
                    VecToD3D(&PF(p, D3DXVECTOR3, 0x24), &iv);
                }
            }
            ext[2] = dt * ext[3] + ext[2];
            ext[0] = dt * ext[1] + ext[0];
            if (spin) {
                rel.x = PF(p, float, 0x18) - pos.x;
                rel.y = PF(p, float, 0x1c) - pos.y;
                rel.z = PF(p, float, 0x20) - pos.z;
                D3DXQuaternionRotationAxis(&q, &PF(unknown04, D3DXVECTOR3, 0xf24), dt * ext[4]);
                D3DXMatrixRotationQuaternion(&mr, &q);
                D3DXMatrixTranslation(&mt, rel.x, rel.y, rel.z);
                D3DXMatrixMultiply(&mt, &mt, &mr);
                w = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
                D3DXVec3TransformCoord(&PF(p, D3DXVECTOR3, 0x18), &w, &mt);
                D3DXVec3TransformNormal(&PF(p, D3DXVECTOR3, 0x24), &PF(p, D3DXVECTOR3, 0x24), &mr);
                PF(p, float, 0x18) = PF(p, float, 0x18) + pos.x;
                PF(p, float, 0x1c) = pos.y + PF(p, float, 0x1c);
                PF(p, float, 0x20) = pos.z + PF(p, float, 0x20);
            }
            if (follow) {
                PF(p, float, 0x18) = dpos.x + PF(p, float, 0x18);
                PF(p, float, 0x1c) = dpos.y + PF(p, float, 0x1c);
                PF(p, float, 0x20) = dpos.z + PF(p, float, 0x20);
            }
            D3DXVec3Minimize((D3DXVECTOR3 *)&unknownd4, &PF(p, D3DXVECTOR3, 0x18), (D3DXVECTOR3 *)&unknownd4);
            D3DXVec3Maximize((D3DXVECTOR3 *)&unknowne0, &PF(p, D3DXVECTOR3, 0x18), (D3DXVECTOR3 *)&unknowne0);
            p += unknownfc;
            ext = (float *)((char *)ext + unknownfc);
        }
    }
}

// A matrix with an empty destructor (the statics of the draw functions:
// their atexit destructors are 0x55b2d0 and others).
struct PTLDMAT : D3DXMATRIX {
    ~PTLDMAT() {}
};

// 0x55aad0: draws the particles idx[0..n-1] of the first emitter (pass 0
// only). Without the flag 0x100 of the definition, the common draw does
// it. Otherwise each particle is turned by its two angles of the emitter
// and its own angle (not to the view).
// near: see _PtlEmitter::Vf28 0x554960.
void _PtlEmitterA::Vf28(int pass, unsigned short *idx, int n)
{
    char *d;
    int cnt;
    unsigned short *ip;
    int vbase;
    PTLVERTEX *verts;
    int first;
    PTLTEXREF *tex;
    int i;
    int flag;
    char c;
    int step;
    char *p;
    float *ext;
    PTLVERTEX *v;
    unsigned short *ix;
    unsigned long color;
    int frame;
    int q;
    float h;

    d = (char *)unknown04 + 8;
    if (!(*(int *)((char *)unknown04 + 0x8c) & 0x100)) {
        _PtlEmitter::Vf28(pass, idx, n);
        return;
    }
    if (pass)
        return;
    verts = 0;
    ix = 0;
    vbase = 0;
    if (!unknownf8)
        return;
    flag = *(int *)(d + 0x84) & 0x1000000;
    step = (int)(1.0f / mgr->scale);
    cnt = 0;
    if (step == 1)
        cnt = n;
    else {
        for (i = 0; i < n; i++)
            if (!(((unsigned char *)buf)[idx[i] * unknownfc] % step))
                cnt++;
    }
    mgr->Alloc(cnt, (void **)&verts, (void **)&ix, (short *)&vbase);
    static PTLDMAT m;
    first = 0;
    ip = idx;
    for (i = 0; i < n; i++, ip++) {
        p = (char *)buf + *ip * unknownfc;
        ext = (float *)(unknown14c + *ip * unknownfc);
        if (*(char *)(p + 4) & 0x20) {
            frame = 0;
            if (*(int *)((char *)unknown04 + 0x8c) & 0x200000)
                frame = (((unsigned int)p >> 3) + (unsigned int)p)
                        % (*(PTLPARTDEF **)(p + 0x14))->frames;
            frame += (int)((256.0f / *(float *)(p + 0x34) * (*(PTLPARTDEF **)(p + 0x14))->unknown2d0
                            * *(float *)(p + 0x30)) / 64.0);
            tex = (*(PTLPARTDEF **)(p + 0x14))->tex[frame % (*(PTLPARTDEF **)(p + 0x14))->frames];
        } else
            tex = (*(PTLPARTDEF **)(p + 0x14))->tex[0];
        c = *p;
        if (flag) {
            *(int *)(p + 0x10) = 0;
            if (unknownf0 && (*(char *)((char *)unknown04 + 0x8c) & 0x10))
                *(int *)((char *)unknownf0 + (p - (char *)buf) / unknownfc * unknownfc) = 0;
        }
        if ((unsigned char)c % step)
            continue;
        if (mgr->curTex != tex->tex) {
            mgr->SetTexture(tex->tex, cnt);
            mgr->Alloc(cnt, (void **)&verts, (void **)&ix, (short *)&vbase);
            vbase -= first;
        }
        D3DXMatrixRotationYawPitchRoll(&m, ext[0] * 0.017453292f, ext[2] * 0.017453292f,
                                       *(float *)(p + 0x3c) * 0.017453292f);
        v = verts;
        color = PtlLook(this, p, &h);
        PtlQuad(this, v, p, tex, &m, color, h);
        verts += 4;
        q = ((unsigned short)vbase + first) << 2;
        ix[0] = q;
        ix[1] = q + 1;
        ix[2] = q + 2;
        ix[3] = q + 2;
        ix[4] = q + 3;
        ix[5] = q;
        ix += 6;
        first++;
        cnt--;
    }
}

// 0x55b2e0
_PtlEmitter *CreateEmitterA(_ParticleManager *m, int a)
{
    return new _PtlEmitterA(a, m);
}

// 0x55b340: makes the second emitter known to the particle system.
#pragma auto_inline(off)
void RegisterEmitterB(_ParticleManager *pm)
{
    pm->AddHandler((void *)CreateEmitterB, (DFINT)EmitterBFlag, 0x7ffedff, 7, 0);
}
#pragma auto_inline(on)

// 0x55b360: bit 3 of the flags (the low byte of the argument).
// The dead use of v (a branch that only the back end removes) keeps
// retail's "and eax,0xff".
int EmitterBFlag(unsigned int flags)
{
    unsigned int v = flags & 0xff;

    { int trace = 0; if (trace) PtlTrace(v); }
    return v >> 3 & 1;
}

// 0x55b3b0
_PtlEmitterB::~_PtlEmitterB()
{
}

// 0x55b3c0: draws the particles idx[0..n-1] of the second emitter (pass 0
// only): each quad is turned to the direction of the motion of its
// particle, on the screen (the inverse of the view) or, with the flag
// 0x100 of the definition, around the up axis of the two angles of the
// emitter. The angle goes into the particle.
// near: see _PtlEmitter::Vf28 0x554960.
void _PtlEmitterB::Vf28(int pass, unsigned short *idx, int n)
{
    int cnt;
    int remaining;
    unsigned short *ip;
    int vbase;
    PTLVERTEX *verts;
    int first;
    PTLTEXREF *tex;
    int i;
    int flag;
    int turn;
    char c;
    int step;
    char *p;
    float *ext;
    PTLVERTEX *v;
    unsigned short *ix;
    unsigned long color;
    int frame;
    int q;
    float h;
    float dot;
    char *d;
    D3DXVECTOR3 a, b, dir, up;
    float det;
    D3DXMATRIX inv;
    PTLMATRIX view;

    d = (char *)unknown04 + 8;
    if (pass)
        return;
    verts = 0;
    ix = 0;
    vbase = 0;
    if (!unknownf8)
        return;
    flag = *(int *)(d + 0x84) & 0x1000000;
    step = (int)(1.0f / mgr->scale);
    cnt = 0;
    if (step == 1)
        cnt = n;
    else {
        for (i = 0; i < n; i++)
            if (!(((unsigned char *)buf)[idx[i] * unknownfc] % step))
                cnt++;
    }
    mgr->Alloc(cnt, (void **)&verts, (void **)&ix, (short *)&vbase);
    view = mgr->view;
    D3DXMatrixInverse(&inv, &det, (D3DXMATRIX *)&view);
    turn = *(int *)(d + 0x84) & 0x100;
    first = 0;
    remaining = cnt;
    ip = idx;
    for (i = 0; i < n; i++, ip++) {
        static PTLDMAT m;
        static PTLDMAT rot;
        static PTLDMAT rz;

        p = (char *)buf + *ip * unknownfc;
        if (*(char *)(p + 4) & 0x20) {
            frame = 0;
            if (*(int *)((char *)unknown04 + 0x8c) & 0x200000)
                frame = (((unsigned int)p >> 3) + (unsigned int)p)
                        % (*(PTLPARTDEF **)(p + 0x14))->frames;
            frame += (int)((256.0f / *(float *)(p + 0x34) * (*(PTLPARTDEF **)(p + 0x14))->unknown2d0
                            * *(float *)(p + 0x30)) / 64.0);
            tex = (*(PTLPARTDEF **)(p + 0x14))->tex[frame % (*(PTLPARTDEF **)(p + 0x14))->frames];
        } else
            tex = (*(PTLPARTDEF **)(p + 0x14))->tex[0];
        c = *p;
        if (flag) {
            *(int *)(p + 0x10) = 0;
            if (unknownf0 && (*(char *)((char *)unknown04 + 0x8c) & 0x10))
                *(int *)((char *)unknownf0 + (p - (char *)buf) / unknownfc * unknownfc) = 0;
        }
        if ((unsigned char)c % step)
            continue;
        a = *(D3DXVECTOR3 *)(p + 0x18) + *(D3DXVECTOR3 *)(p + 0x24);
        b = *(D3DXVECTOR3 *)(p + 0x18);
        up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
        if (turn) {
            ext = (float *)(unknown14c + *ip * unknownfc);
            D3DXMatrixRotationYawPitchRoll(&rot, ext[0] * 0.017453292f, ext[2] * 0.017453292f, 0.0f);
            D3DXVec3TransformNormal(&up, &up, &rot);
        } else {
            D3DXVec3TransformCoord(&a, &a, &inv);
            D3DXVec3TransformCoord(&b, &b, &inv);
            a.z = 0.0f;
            b.z = 0.0f;
        }
        dir = a - b;
        D3DXVec3Normalize(&dir, &dir);
        dot = D3DXVec3Dot(&up, &dir);
        if (dir.x > 0.0f)
            *(float *)(p + 0x3c) = -((float)acos(dot) * 57.295776f);
        else
            *(float *)(p + 0x3c) = (float)acos(dot) * 57.295776f;
        D3DXMatrixRotationZ(&rz, *(float *)(p + 0x3c) * 0.017453292f);
        D3DXMatrixMultiply(&m, &rz, turn ? (D3DXMATRIX *)&rot : (D3DXMATRIX *)&view);
        if (mgr->curTex != tex->tex) {
            mgr->SetTexture(tex->tex, remaining);
            mgr->Alloc(remaining, (void **)&verts, (void **)&ix, (short *)&vbase);
            vbase -= first;
        }
        v = verts;
        color = PtlLook(this, p, &h);
        PtlQuad(this, v, p, tex, &m, color, h);
        verts += 4;
        q = ((unsigned short)vbase + first) << 2;
        ix[0] = q;
        ix[1] = q + 1;
        ix[2] = q + 2;
        ix[3] = q + 2;
        ix[4] = q + 3;
        ix[5] = q;
        ix += 6;
        first++;
        remaining--;
    }
}

// 0x55bdc0
_PtlEmitter *CreateEmitterB(_ParticleManager *m, int a)
{
    return new _PtlEmitterB(a, m);
}

// 0x55bf40: spawns the effect that p describes (by its number, else by its
// name) at p->pos, in the direction of params->vel (or p->dir).
// near: retail keeps the address of g_ParticleDefs->capacity in a local
// (the inline At), and reads z of the position through the pointer.
EFFECT *SpawnParticle(PARTICLE *p, EFFECTPARAMS *params)
{
    _ParticleEffect *effect;
    VECTOR *pos;
    VECTOR from;
    VECTOR dir;
    D3DXVECTOR3 d3dpos;
    D3DXVECTOR3 d3ddir;
    _ParticleDef *def;
    int n;
    int unknown;
    int lod;

    effect = 0;
    if (g_9f25a9)
        return 0;
    pos = &p->pos;
    from = *pos;
    if (params)
        dir = *(VECTOR *)(params->unknown00 + 0x18);
    else if (!(p->type & 3)) {
        dir.x = 0;
        dir.y = 0;
        dir.z = 0;
    } else
        dir = p->dir;
    VecToD3D(&d3dpos, &from);
    VecToD3D(&d3ddir, &dir);
    n = p->particle;
    if (n > 0)
        def = *(_ParticleDef **)g_ParticleDefs->Get(n - 1);
    else
        def = g_ParticleManager->FindDef(p->name);
    if (def) {
        lod = 1;
        if (g_LodMin && g_LodMax && p->particle >= g_LodMin && p->particle <= g_LodMax)
            lod = 0;
        effect = g_ParticleManager->Spawn(def, &d3dpos, &d3ddir, lod);
        effect->owner = p->target;
        if (p->keep)
            effect->SetCallback(p->keep, p->weapon);
        FindStaticHit(pos, &effect->light, &unknown);
    }
    return effect;
}

// 0x55c0e0
EFFECT *SpawnEffect(OBJECT *owner, EFFECTPARAMS *params, VECTOR *pos, int effect)
{
    PARTICLE p;

    memset(&p, 0, sizeof(p));
    p.pos.x = pos->x;
    p.pos.y = pos->y;
    p.pos.z = pos->z;
    p.target = owner;
    p.particle = effect;
    return SpawnParticle(&p, params);
}

// 0x55c130
EFFECT *SpawnNamedEffect(OBJECT *owner, EFFECTPARAMS *params, int x, int y, int z, char *name)
{
    PARTICLE p;

    memset(&p, 0, sizeof(p));
    p.pos.x = x;
    p.pos.y = y;
    p.pos.z = z;
    p.target = owner;
    p.name = name;
    return SpawnParticle(&p, params);
}

// 0x55c180
void SetEffectCallback(EFFECT *effect, DFINT fn, WEAPON *data)
{
    if (fn && effect)
        ((_ParticleEffect *)effect)->SetCallback(fn, data);
}

// 0x55c1a0
// near: retail tests the pointer in ecx and saves esi after the test.
// Tried in the m7 round, without result: an early return, a local pointer
// (also in the block), the destructor and operator delete written out.
// Wave 3, without result: an inline function with the pointer as its
// parameter for the delete (with and without a local in the caller), an
// inline member with `delete this`.
int FreeParticles(void)
{
    if (g_ParticleManager) {
        delete g_ParticleManager;
        g_ParticleManager = 0;
        return 0;
    }
    return 0;
}

extern char g_HaveFgn2;                                      // 0x9f2f0c (gameloop.cpp)
extern int g_NumPffs;                                        // 0x63b698 (startup.h)
extern "C" void Decode(char *p, int n, unsigned int key);    // 0x4c6dc0 (sysinfo.cpp)
extern "C" void LoadProgressNow(void);                       // 0x4b8f30 (gameloop.cpp)
void RegisterEmitterA(_ParticleManager *pm);
void RegisterEmitterB(_ParticleManager *pm);
int g_PtlHeapReady;                                          // 0xe91f18

// InitParticles is retail 0x55c1d0. Its address comment is left out: the
// link would then keep it, and its calls of LoadDefs bring in the parser
// of the definition files with tiles.obj's copies of the std:: functions
// (bad_cast, strstreambuf), which the scorer pairs with three identical
// rows of other objects. Put the address back when that is solved.
// It starts the particle system: its heap, the manager, the array
// of the definitions, the two emitters, then the definition files: those
// of the directory ptl of the game (.ptl, and .ptg with the second
// add-on, else .ptu), then those in the PFF archives (a coded file starts
// with "SCR" 1 and is decoded with key).
// near: retail keeps the PFF in edi and the entry in ebx (registers).
int InitParticles(unsigned int key)
{
    WIN32_FIND_DATA fd;
    char file[0x104];
    char dir[0x80];
    char path[0x80];
    char name[0x20];
    char *ext;
    PFF *pff;
    PFFENTRY *e;
    HANDLE h;
    BOOL more;
    char *dot;
    char *buf;
    char *p;
    int size;
    int i;
    int j;

    ext = ".ptu";
    if (g_HaveFgn2)
        ext = ".ptg";
    if (!g_PtlHeapReady) {
        mem_InitHeap(&g_PtlHeap, 0x5a69, 0x100000, "particle wrap");
        g_PtlHeapReady = 1;
    }
    if (!g_ParticleManager)
        g_ParticleManager = new _ParticleManager;
    else if (g_ParticleManager->Ready())
        return 0;
    if (g_9f25a9)
        return 0;
    if (!g_ParticleDefs) {
        g_ParticleDefs = new PtlArray(4, 200);
        g_ParticleDefCount = 0;
    }
    RegisterEmitterA(g_ParticleManager);
    RegisterEmitterB(g_ParticleManager);
    GetModuleFileName(0, dir, 0x80);
    strrchr(dir, '\\')[1] = 0;
    strcpy(path, dir);
    strcat(path, "tga\\");
    g_ParticleManager->SetPath(path);
    strcpy(path, dir);
    strcat(path, "ptl\\*.ptl");
    h = FindFirstFile(path, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            strcpy(file, dir);
            strcat(file, "ptl\\");
            strcat(file, fd.cFileName);
            g_ParticleManager->LoadDefs(file);
            more = FindNextFile(h, &fd);
            LoadProgressNow();
        } while (more);
        FindClose(h);
    }
    if (g_HaveFgn2) {
        strcpy(path, dir);
        strcat(path, "ptl\\*.ptg");
    } else {
        strcpy(path, dir);
        strcat(path, "ptl\\*.ptu");
    }
    h = FindFirstFile(path, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            strcpy(file, dir);
            strcat(file, "ptl\\");
            strcat(file, fd.cFileName);
            g_ParticleManager->LoadDefs(file);
            more = FindNextFile(h, &fd);
            LoadProgressNow();
        } while (more);
        FindClose(h);
    }
    for (i = 0; i < g_NumPffs; i++) {
        pff = file_GetPff(i);
        if (pff) {
            e = pff->entries;
            for (j = 0; j < (int)pff->hdr.count; j++, e++) {
                if (!e->time)
                    continue;
                dot = strrchr(e->name, '.');
                if (!dot || (_stricmp(dot, ".ptl") && _stricmp(dot, ext)))
                    continue;
                strcpy(name, e->name);
                size = file_FileSizeEx(name);
                buf = (char *)fmem_Alloc(size, 16, 0);
                file_RawLoaderEx(name, buf);
                if (key && buf[0] == 'S' && buf[1] == 'C' && buf[2] == 'R' && buf[3] == 1) {
                    size -= 4;
                    p = buf + 4;
                    Decode(p, size, key);
                } else
                    p = buf;
                g_ParticleManager->LoadDefs(p, size, name);
                fmem_Free(buf);
                LoadProgressNow();
            }
        }
    }
    g_ParticleManager->SetReady(1);
    return 0;
}

// The effects that the game spawns by their numbers (0x654468): the name
// of each and the global that keeps its number.
struct STOCKEFFECT {
    char *name;
    int *id;
};

STOCKEFFECT g_StockEffects[75] = {                           // 0x654468
    { "Effect_AirExp", &g_ArtySound },
    { "Effect_BigSplash", &g_EffectTable },
    { "Effect_BullVDirt", &g_Effect_BullVDirt },
    { "Effect_BullVFlesh", &g_e91d74 },
    { "Effect_BullVGrass", &g_Effect_BullVGrass },
    { "Effect_BullVMetal", &g_Effect_BullVMetal },
    { "Effect_BullVMud", &g_Effect_BullVMud },
    { "Effect_BullVSand", &g_Effect_BullVSand },
    { "Effect_BullVSnow", &g_Effect_BullVSnow },
    { "Effect_BullVStone", &g_Effect_BullVStone },
    { "Effect_DirtExp", &g_e91d90 },
    { "Effect_pover_bana", &g_Effect_pover_bana },
    { "Effect_pover_cact", &g_Effect_pover_cact },
    { "Effect_pover_cbls", &g_Effect_pover_cbls },
    { "Effect_pover_mrsh", &g_Effect_pover_mrsh },
    { "Effect_pover_palm", &g_Effect_pover_palm },
    { "Effect_pover_pine", &g_Effect_pover_pine },
    { "Effect_pover_scrb", &g_Effect_pover_scrb },
    { "Effect_pover_spin", &g_Effect_pover_spin },
    { "Effect_SmokePuff", &g_SmokeEffect },
    { "Effect_TreeFoliageExp", &g_TreeEffect1 },
    { "Effect_TreeWoodExp", &g_TreeEffect2 },
    { "Effect_WaterExp", &g_Effect_WaterExp },
    { "Effect_sboatwake", &g_Effect_sboatwake },
    { "Effect_sboatwakef", &g_Effect_sboatwakef },
    { "Effect_snowmobilewake", &g_Effect_snowmobilewake },
    { "Effect_DirtWake", &g_Effect_DirtWake },
    { "Effect_WaterSplash", &g_Effect_WaterSplash },
    { "Effect_Boatexp_Bub2m", &g_Effect_Boatexp_Bub2m },
    { "Effect_Boatexp_Bub2s", &g_Effect_Boatexp_Bub2s },
    { "Effect_Boatexp_Bubm", &g_e91de0 },
    { "Effect_Boatexp_Bubs", &g_Effect_Boatexp_Bubs },
    { "Effect_Boatexp_Lastbubm", &g_Effect_Boatexp_Lastbubm },
    { "Effect_Boatexp_Lastbubs", &g_Effect_Boatexp_Lastbubs },
    { "Effect_Boatexp_Oilm", &g_e91df0 },
    { "Effect_Boatexp_Shockm", &g_e91df4 },
    { "Effect_Boatexp_Shocks", &g_Effect_Boatexp_Shocks },
    { "Effect_DebrisExp", &g_Effect_DebrisExp },
    { "Effect_DebrisFlamel", &g_Effect_DebrisFlamel },
    { "Effect_DebrisFlamem", &g_Effect_DebrisFlamem },
    { "Effect_DebrisFlames", &g_Effect_DebrisFlames },
    { "Effect_DebrisSmokel", &g_Effect_DebrisSmokel },
    { "Effect_DebrisSmokem", &g_Effect_DebrisSmokem },
    { "Effect_DebrisSmokes", &g_Effect_DebrisSmokes },
    { "Effect_DemoDust", &g_Effect_DemoDust },
    { "Effect_DemoDustM", &g_Effect_DemoDustM },
    { "Effect_GiantExp", &g_e91e20 },
    { "Effect_ManFire", &g_Effect_ManFire },
    { "Effect_ManFires", &g_Effect_ManFires },
    { "Effect_MedSplash", &g_e91e2c },
    { "Effect_LargeSplash", &g_Effect_LargeSplash },
    { "Effect_RwDust", &g_LodMin },
    { "Effect_RwWater", &g_Effect_RwWater },
    { "Effect_RwSnow", &g_Effect_RwSnow },
    { "Effect_RwGrass", &g_Effect_RwGrass },
    { "Effect_RwSand", &g_LodMax },
    { "Effect_ShipSmoke", &g_Effect_ShipSmoke },
    { "Effect_SmlSplash", &g_Effect_SmlSplash },
    { "Effect_VexpS", &g_Effect_VexpS },
    { "Effect_VexpM", &g_Effect_VexpM },
    { "Effect_VexpL", &g_Effect_VexpL },
    { "Effect_VexpSL", &g_Effect_VexpSL },
    { "Effect_BurnScar", &g_Effect_BurnScar },
    { "Effect_DustBounce", &g_Effect_DustBounce },
    { "Effect_DustBounceS", &g_Effect_DustBounceS },
    { "Effect_DustBounceF", &g_Effect_DustBounceF },
    { "Effect_HeloGroundHit", &g_e91e70 },
    { "Effect_Type5Bubs", &g_e91e74 },
    { "Effect_Type6Bubs", &g_Effect_Type6Bubs },
    { "Effect_Boat01Steam", &g_e91e7c },
    { "Effect_BoatExpSec", &g_e91e80 },
    { "Effect_PDust_S", &g_Effect_PDust_S },
    { "Effect_PDust_M", &g_Effect_PDust_M },
    { "Effect_PDust_L", &g_Effect_PDust_L },
    { "Effect_ShockWater", &g_Effect_ShockWater },
};

// 0x55c790: finds the numbers of the stock effects.
void LoadStockEffects(void)
{
    STOCKEFFECT *e;
    char buf[0x80];

    if (!g_ParticleManager->Ready())
        return;
    for (e = g_StockEffects; e < g_StockEffects + 75; e++) {
        *e->id = FindParticle(e->name);
        if (!*e->id) {
            sprintf(buf, "Particle Effect Not Found! (%s)\n", e->name);
            Error(buf);
        }
    }
    g_ParticleManager->Restart();
}

// 0x55c800
void ResetParticles(void)
{
    if (g_ParticleManager->Ready())
        g_ParticleManager->Reset();
}

// 0x55c820
void UpdateParticles(void)
{
    g_ParticleManager->FreeEffects();
}

struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8 (neticon.cpp)
#define g_Unknown7c72c0 (*(int *)((char *)&g_Clock + 0x08))  // 0x7c72c0, the game is paused
extern D3DXVECTOR3 g_PtlAxis;                                // 0xe91b18 (particle.cpp)

// The bytes of a colour 0xaarrggbb.
struct PTLRGBA {
    BYTE b, g, r, a;
};

// 0x55c830: the light of the particles from the sky: the direction of the
// sun, the colour of the sun and the sky, the ambient colour of the
// ceiling and the floor, and the gain. Then moves the effects on.
// Which of the fades 0 and 2 is the ceiling is not known: these names
// give retail's registers and stack slots.
// near: the ambient colour: retail adds the three pairs of bytes before
// it stores the first byte of out (ours stores out.r first). Tried: the
// three values in BYTE locals first, the other order of the operands of
// the sums. The (int) compares of gain give retail's cmp $0x40,%al.
void SetParticleLight(int frame)
{
    PTLRGBA gain;
    PTLRGBA out;
    PTLRGBA sun;
    PTLRGBA sky;
    PTLRGBA floor;
    PTLRGBA ceiling;
    VECTOR dir;
    D3DXCOLOR c;
    D3DXCOLOR s;
    D3DXCOLOR k;

    if (g_Unknown7c72c0)
        return;
    dir = g_Wind;
    VecToD3D(&g_PtlAxis, &dir);
    g_PtlAxis *= 62.0f;
    sun = *(PTLRGBA *)&g_Sky.fades[5].cur;
    gain = *(PTLRGBA *)&g_Sky.fades[8].cur;
    sky = *(PTLRGBA *)&g_Sky.fades[6].cur;
    ceiling = *(PTLRGBA *)&g_Sky.fades[2].cur;
    floor = *(PTLRGBA *)&g_Sky.fades[0].cur;
    s.r = sun.r * (1.0f / 255.0f);
    s.g = sun.g * (1.0f / 255.0f);
    s.b = sun.b * (1.0f / 255.0f);
    k.r = sky.r * (1.0f / 255.0f);
    k.g = sky.g * (1.0f / 255.0f);
    k.b = sky.b * (1.0f / 255.0f);
    c.r = (s.r * 0.707f + k.r) * 2.0f;
    c.g = (s.g * 0.707f + k.g) * 2.0f;
    c.b = (s.b * 0.707f + k.b) * 2.0f;
    *(DWORD *)&out = 0xffffffff;
    if (c.r < 1.0f)
        out.r = (BYTE)(c.r * 255.0f);
    if (c.g < 1.0f)
        out.g = (BYTE)(c.g * 255.0f);
    if (c.b < 1.0f)
        out.b = (BYTE)(c.b * 255.0f);
    g_ParticleManager->light = *(DWORD *)&out;
    out.r = (BYTE)((ceiling.r + floor.r) >> 1) / 2 + 0x80;
    out.g = (BYTE)((ceiling.g + floor.g) >> 1) / 2 + 0x80;
    out.b = (BYTE)((ceiling.b + floor.b) >> 1) / 2 + 0x80;
    g_ParticleManager->ambient = *(DWORD *)&out;
    if ((int)gain.r < 0x40)
        gain.r = gain.r * 4;
    else
        gain.r = 0xff;
    if ((int)gain.g < 0x40)
        gain.g = gain.g * 4;
    else
        gain.g = 0xff;
    if ((int)gain.b < 0x40)
        gain.b = gain.b * 4;
    else
        gain.b = 0xff;
    g_ParticleManager->gain = *(DWORD *)&gain;
    g_ParticleManager->Update(0.016f);
}

// 0x55cac0: draws the effects, seen from the camera.
void DrawParticles(void)
{
    D3DXMATRIX m;
    float det;

    if (!g_ParticlesOn)
        return;
    Ghw_SetBlendMode(0);
    m = *(D3DXMATRIX *)((char *)&g_Camera + 0xfc);
    D3DXMatrixInverse(&m, &det, &m);
    g_ParticleManager->BeginDraw();
    g_ParticleManager->DrawEffects(&m);
    g_ParticleManager->EndDraw();
}

// 0x55cb30: the number (from 1) of the effect name: its place in
// g_ParticleDefs, else a new place with its definition (a copy of
// "stockeffect" when the particle system does not know it); 0 if none.
int FindParticle(char *name)
{
    _ParticleDef **defs;
    _ParticleDef *def;
    _ParticleDef *stock;
    int i;

    if (g_9f25a9)
        return 0;
    if (!name)
        return 0;
    defs = (_ParticleDef **)g_ParticleDefs->Get(0);
    for (i = 0; i < g_ParticleDefCount; i++) {
        if (!_stricmp(name, defs[i]->Name())) {
            if (!defs[i])
                break;
            return i + 1;
        }
    }
    def = g_ParticleManager->FindDef(name);
    if (!def) {
        stock = g_ParticleManager->FindDef("stockeffect");
        if (!stock)
            return 0;
        def = stock->Clone(name);
        g_StockCloned = 1;
    }
    g_ParticleDefs->Reserve(g_ParticleDefCount + 1);
    ((_ParticleDef **)g_ParticleDefs->Get(0))[g_ParticleDefCount] = def;
    return ++g_ParticleDefCount;
}

// 0x55ce20
void MoveParticle(EFFECT *effect, VECTOR *pos)
{
    D3DXVECTOR3 v;

    VecToD3D(&v, pos);
    ((_ParticleEffect *)effect)->SetPos(&v);
}

// 0x55ce50
void FreeObjectEffect(OBJECT *obj)
{
    _ParticleEffect *effect = (_ParticleEffect *)obj->effect;

    if (effect && effect->owner == obj) {
        effect->Stop();
        obj->effect = 0;
    }
}

// 0x55ccf0: moves the effect of an object to the object (or to its user
// point of the effect).
void MoveObjectEffect(OBJECT *obj)
{
    VECTOR *dir;
    USERPOINT *point;
    PLACE place;
    D3DXVECTOR3 pos;
    D3DXVECTOR3 d3ddir;

    if (!obj || !obj->effect)
        return;
    dir = 0;
    if (obj->model && obj->def
        && (point = FindUserPoint(obj->model, (char *)obj->def + 0x2b4)) != 0) {
        if (!(obj->flags & 0x80000)) {
            if (obj->unknown12c)
                PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
            else if (obj->def && obj->def->unknown184)
                PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
            else
                PlaceMatrix(OBJMATRIX(obj), &obj->place);
        }
        TransformPoint(OBJMATRIX(obj), (VECTOR *)point, &place.pos);
        dir = (VECTOR *)(point->unknown00 + 0xc);
    } else {
        place = obj->place;
    }
    VecToD3D(&pos, &place.pos);
    ((_ParticleEffect *)obj->effect)->SetPos(&pos);
    if (dir) {
        VecToD3D(&d3ddir, dir);
        ((_ParticleEffect *)obj->effect)->SetVel(&d3ddir);
    }
}

// 0x55ced0: spawns the effect name at each point of the model whose name
// is point; gives the count.
// near: registers (retail keeps obj in edi, the count in a stack slot).
int SpawnPointEffects(OBJECT *obj, MODEL *model, char *point, char *name)
{
    PARTICLE p;
    VECTOR v;
    EFFECTPOINT *pt;
    int i;
    int count;

    pt = OBJF(model, EFFECTPOINT *, 0xb4);
    count = 0;
    memset(&p, 0, sizeof(p));
    p.name = name;
    i = 0;
    while (i < OBJF(model, int, 0xb0)) {
        if (!_stricmp(pt->name, point)) {
            if (!(obj->flags & 0x80000)) {
                if (obj->unknown12c)
                    PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
                else if (obj->def && obj->def->unknown184)
                    PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
                else
                    PlaceMatrix(OBJMATRIX(obj), &obj->place);
            }
            v.x = pt->pos.x;
            v.y = pt->pos.y;
            v.z = pt->pos.z;
            TransformPoint(OBJMATRIX(obj), &v, &p.pos);
            v.x = pt->dir.x;
            v.y = pt->dir.y;
            v.z = pt->dir.z;
            TransformDir(OBJMATRIX(obj), &v, &p.dir);
            p.type = 2;
            p.target = obj;
            SpawnParticle(&p, 0);
            count++;
        }
        i++, pt++;
    }
    return count;
}

// 0x55ce80
void RestartParticles(void)
{
    g_ParticleManager->Restart();
    g_ParticleManager->Reset();
}

// 0x55cea0
void ParticlesLost(void)
{
    g_ParticleManager->InitGfx();
}

// 0x55ceb0
void FreeParticleTextures(void)
{
    g_ParticleManager->FreeTextures();
}

// 0x55cec0
void ParticlesRestore(void)
{
    g_ParticleManager->FreeGfx();
}

// 0x55d020: spawns the effect name at each point of the model whose name
// is point; gives the effects in out (max at most) and their count.
// The store is `out[count] = e`: VC6 makes the pointer into out after the
// test of the loop and keeps it in the dead slot of name, as retail does.
// The set-up has the order of SpawnPointEffects.
int SpawnPointEffectsN(OBJECT *obj, MODEL *model, char *point, char *name, EFFECT **out, int max)
{
    PARTICLE p;
    EFFECTPOINT *pt;
    VECTOR v;
    int count;
    int i;
    EFFECT *e;

    pt = OBJF(model, EFFECTPOINT *, 0xb4);
    count = 0;
    memset(&p, 0, sizeof(p));
    p.name = name;
    for (i = 0; i < OBJF(model, int, 0xb0); i++, pt++) {
        if (!_stricmp(pt->name, point)) {
            if (!(obj->flags & 0x80000)) {
                if (obj->unknown12c)
                    PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
                else if (obj->def && obj->def->unknown184)
                    PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
                else
                    PlaceMatrix(OBJMATRIX(obj), &obj->place);
            }
            v.x = pt->pos.x;
            v.y = pt->pos.y;
            v.z = pt->pos.z;
            TransformPoint(OBJMATRIX(obj), &v, &p.pos);
            v.x = pt->dir.x;
            v.y = pt->dir.y;
            v.z = pt->dir.z;
            TransformDir(OBJMATRIX(obj), &v, &p.dir);
            p.type = 2;
            p.target = obj;
            e = SpawnParticle(&p, 0);
            if (count < max)
                out[count] = e;
            count++;
        }
    }
    return count;
}

// 0x55d190
void StopEffect(EFFECT *effect)
{
    ((_ParticleEffect *)effect)->Stop();
}

// 0x55d1a0
void FreeEffect(EFFECT *effect)
{
    ((_ParticleEffect *)effect)->Free();
}

// 0x55d1b0: stops the effects of owner whose name is name.
void StopNamedEffects(OBJECT *owner, char *name)
{
    int i;
    _ParticleEffect *effect;

    for (i = 0; i < g_ParticleManager->Count(); i++) {
        effect = g_ParticleManager->Get(i);
        if (effect->owner == owner && !_stricmp(effect->def->Name(), name))
            effect->Stop();
    }
}

// 0x55d210
void SetEffectDir(EFFECT *effect, VECTOR *dir)
{
    D3DXVECTOR3 v;
    D3DXVECTOR3 up(0.0f, 1.0f, 0.0f);

    VecToD3D(&v, dir);
    ((_ParticleEffect *)effect)->SetDir(&v, &up);
}

// 0x55d250
void StopEffect2(EFFECT *effect)
{
    ((_ParticleEffect *)effect)->Stop();
}

// 0x55d260: the sphere is not outside the view.
int SphereVisible(PSPHERE *s)
{
    VECTOR v;
    VECTOR out;
    int r;

    D3DToVec(&v, (D3DVECTOR *)s);
    r = (int)(s->radius * 65536.0f);
    TransformPoint((MATRIX *)g_Camera.unknownbc, &v, &out);
    return ClipSphere(&g_Camera, &out, r) != 1;
}

// 0x55d2c0
SNDSET *PlayEffectSound(char *name, SNDSET *set, D3DXVECTOR3 *pos)
{
    VECTOR v;

    D3DToVec(&v, pos);
    if (set || (set = FindSoundSet(name, (SNDBANK *)g_SoundBank)) != 0)
        PlaySoundVolume(set, &v, 255);
    return set;
}

// 0x55d310
SNDSET *FindEffectSound(char *name)
{
    return FindSoundSet(name, (SNDBANK *)g_SoundBank);
}

// The parts of objects that an effect is hidden by (only the fields that
// EffectVisible uses).
struct EFFECTMASK {
    int on;                                     // +0x00
    char unknown04[0x1c - 0x04];
    unsigned int ids[4];                        // +0x1c, object << 20 | bit << 12
};

// 0x55d330: one of the masks is set in g_ObjectMasks (the index is
// (n * 668) / 668: an index made from a pointer difference).
int EffectVisible(EFFECTMASK *e)
{
    unsigned int *p;
    int i;
    int vis;
    unsigned int v;

    if (!e->on || !e->ids[0])
        return 1;
    vis = 0;
    p = e->ids;
    for (i = 4; i; i--, p++) {
        v = *p;
        if (v) {
            if (g_ObjectMasks[(int)((v >> 20) * 668) / 668] & (1 << ((v >> 12) & 31)))
                vis = 1;
        }
    }
    return vis != 0;
}

// 0x55d3c0
void ToggleParticles(void)
{
    g_ParticlesOn = !g_ParticlesOn;
}

// 0x55d3e0
void SetParticleScale(float scale)
{
    g_ParticleManager->scale = scale;
}

