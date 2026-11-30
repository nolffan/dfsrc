// particle.h -- the description of a particle effect to spawn, and the
// particle system (particle.cpp, ptlfiles.cpp).
// Split out of object.h, which includes it (docs/DFBHD.md, "The shared
// headers": only its owner package changes it).

#ifndef PARTICLE_H
#define PARTICLE_H

#include "vecmath.h"
#include "effect.h"

struct OBJECT;
struct WEAPON;
struct EFFECTPARAMS;

// The description of a particle effect to spawn (0x30 bytes).
struct PARTICLE {
    int type;                                   // +0x00, bits 0..1: dir is set
    int particle;                               // +0x04, the number of the effect (1..), else 0
    union {
        int unknown08;
        char *name;                             // +0x08, the name of the effect when particle is 0
    };
    OBJECT *target;                             // +0x0c, the owner of the effect
    VECTOR pos;                                 // +0x10
    VECTOR dir;                                 // +0x1c
    int keep;                                   // +0x28, a function that the effect calls back
    struct WEAPON *weapon;                      // +0x2c, the argument of that function
};

// The interface of ptlfiles.cpp. Some files of other packages still declare
// these functions with other types (an int for params): until they include
// these declarations, a file defines PARTICLE_API to have them.
#ifdef PARTICLE_API
extern "C" {
EFFECT *SpawnParticle(PARTICLE *p, EFFECTPARAMS *params);    // 0x55bf40
EFFECT *SpawnEffect(OBJECT *owner, EFFECTPARAMS *params, VECTOR *pos, int effect); // 0x55c0e0
EFFECT *SpawnNamedEffect(OBJECT *owner, EFFECTPARAMS *params, int x, int y, int z, char *name); // 0x55c130
int FindParticle(char *name);                                // 0x55cb30
void MoveParticle(EFFECT *effect, VECTOR *pos);              // 0x55ce20
void FreeObjectEffect(OBJECT *obj);                          // 0x55ce50
void StopEffect(EFFECT *effect);                             // 0x55d190
void FreeEffect(EFFECT *effect);                             // 0x55d1a0
}
#endif

// The rest is the particle system (C++), for the files that define
// PARTICLE_API.
#ifdef PARTICLE_API

#include <string.h>
#include "ptrlist.h"

struct HEAP;
struct _D3DVECTOR;
struct D3DXVECTOR3;
struct D3DXMATRIX;
struct FMATRIX;
struct SNDSET;
struct PDEFFILE;

// A growing array of elements of elemsize bytes (0x18 bytes).
class PtlArray {
public:
    char *data;                                 // +0x00
    int unknown04;
    int elemsize;                               // +0x08
    int count;                                  // +0x0c
    int capacity;                               // +0x10
    HEAP *heap;                                 // +0x14

    void Free();                                                 // 0x5531b0
    void *Get(int i);                                            // 0x5531c0
    int Reserve(int n);                                          // 0x553230
    void *At(int i);
};

// nlib.h declares it with three arguments (memmgr.c ignores the fourth).
extern "C" void *mem_HeapRealloc(HEAP *heap, void *p, int size, int align); // 0x563e60

inline int PtlArray::Reserve(int n)
{
    int c;
    void *p;

    if (capacity < n) {
        c = (n >> 2) + n;
        p = mem_HeapRealloc(heap, data, elemsize * c, 16);
        if (!p)
            return 0;
        data = (char *)p;
        capacity = c;
        count = n;
    }
    return 1;
}

inline void *PtlArray::At(int i)
{
    if (i < capacity)
        return data + elemsize * i;
    if (!Reserve(i + 1))
        return 0;
    return Get(i);
}

// A definition of the particle system (particledef, effectdef, tabledef):
// the interface of the three classes below.
class _ParticleDef {
public:
    virtual char *Name() = 0;                                   // +0x00
    virtual void SetName(char *s) = 0;                          // +0x04
    virtual int Vf08() = 0;
    virtual int Vf0c() = 0;
    virtual void SetClass(char *s) = 0;                         // +0x10
    virtual char *GetClass() = 0;                               // +0x14
    virtual int Vf18() = 0;
    virtual ~_ParticleDef() {}                                  // +0x1c
    virtual char *TypeName() = 0;                               // +0x20
};

// A table of values (tabledef, vtable 0x6120c0).
class _PtlTableDef : public _ParticleDef {
public:
    char classname[0x108 - 0x004];              // +0x004
    char name[0x40];                            // +0x108
    unsigned char data[0x100];                  // +0x148, the values
    int flags;                                  // +0x248, 1 inverted, 2 reversed
    class _ParticleManager *mgr;                // +0x24c

    _PtlTableDef(int f) { flags = f; }
    char *Name() { return name; }                               // 0x553280
    void SetName(char *s) { strcpy(name, s); }                  // 0x553290
    int Vf08() { return 1; }                                    // 0x558ff0 (folded)
    int Vf0c() { return 1; }                                    // 0x558ff0 (folded)
    void SetClass(char *s) { strcpy(classname, s); }            // 0x553390
    char *GetClass() { return classname; }                      // 0x5533c0
    int Vf18();                                                 // 0x556a00
    char *TypeName() { return "TableDef"; }                     // 0x5533d0
};

class GTexture;                     // a class in GLib2 (glib.h): the C++ names must agree

// A texture of the particle system.
class PtlTexture {
public:
    int unknown00;
    int unknown04;
    GTexture *tex;                              // +0x08
    char *data;                                 // +0x0c

    ~PtlTexture();                                               // 0x556c50
    void Release();                                              // 0x556e00
};

// A D3DXVECTOR3 (the files that include this one need not include
// d3dx8math.h).
struct PTLVEC3 {
    float x, y, z;
};

// The start of an effect that the emitters get.
struct PTLSPAWN {
    PTLVEC3 pos;                                // +0x00
    PTLVEC3 dir;                                // +0x0c
    int lod;                                    // +0x18
    float scale;                                // +0x1c
    int unknown20;
};

// A reference to a table by its name (0x48 bytes).
struct PTLTABLEREF {
    char name[0x40];                            // +0x00
    int unknown40;                              // +0x40
    void *table;                                // +0x44, the values of the table
};

// The definitions that have a name at +0x08 (effectdef, particledef).
class _PtlNamedDef : public _ParticleDef {
public:
    int unknown04;
    char name[0x40];                            // +0x08

    char *Name() { return name; }                               // 0x5534d0
};

// A definition of an effect (effectdef, vtable 0x61204c).
class _PtlEffectDef : public _PtlNamedDef {
public:
    char classname[0x40];                       // +0x48
    char unknown88[0x14c - 0x88];
    int unknown14c;                             // +0x14c

    void SetClass(char *s) { strcpy(classname, s); }            // 0x5533e0
    char *GetClass() { return classname; }                      // 0x553410
    void SetName(char *s) { strcpy(name, s); }                  // 0x553440
    char *TypeName() { return "EffectDef"; }                    // 0x553470
    int Vf08();                                                 // 0x5514a0
    int Vf0c();                                                 // 0x5515a0
    int Vf18();                                                 // 0x5515b0
    class _ParticleEffect *Create();                            // 0x5513a0
};

// A definition of a particle (particledef, vtable 0x612028).
class _PtlParticleDef : public _PtlNamedDef {
public:
    char unknown48[0x88 - 0x48];
    int unknown88;                              // +0x88
    char unknown8c[0x1248 - 0x8c];
    char classname[0x40];                       // +0x1248
    char unknown1288[0x1350 - 0x1288];
    int unknown1350;                            // +0x1350
    int unknown1354;                            // +0x1354

    void SetClass(char *s) { strcpy(classname, s); }            // 0x553480
    char *GetClass() { return classname; }                      // 0x5534c0
    void SetName(char *s) { strcpy(name, s); }                  // 0x5534e0
    char *TypeName() { return "ParticleDef"; }                  // 0x553510
    int Vf08();                                                 // 0x551c90
    int Vf0c();                                                 // 0x551c60
    int Vf18();                                                 // 0x5521b0
};

class _ParticleManager;

// An emitter of an effect (vtable 0x612070).
class _PtlEmitter {
public:
    _PtlEmitter(int a, _ParticleManager *m);                     // 0x553a20
    virtual ~_PtlEmitter();                                      // 0x553ab0 (0x553a70)
    virtual void Start(struct PTLSPAWN *s, class _ParticleEffect *e); // +0x04
    virtual int Vf08();                                          // 0x554000
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void Vf24();
    virtual void Vf28();
    virtual void Vf2c();
    virtual void Vf30();
    virtual void Vf34();
    virtual int Vf38();                                          // 0x556850
    virtual void Stop();                                         // 0x556530
    virtual void GetInfo(int *a, int *b, int *c, int *d);        // 0x556890
    int unknown04;                              // +0x04
    _ParticleManager *mgr;                      // +0x08
    int unknown0c;
    int unknown10;
    int unknown14;
    char unknown18[0xec - 0x18];
    void *buf;                                  // +0xec, in the heap of mgr
    int unknownf0;
    int unknownf4;
    int unknownf8;                              // +0xf8
    char unknownfc[0x104 - 0xfc];
    int unknown104;                             // +0x104
    int stopped;                                // +0x108
    int unknown10c;
    float unknown110;                           // +0x110
    int unknown114[2];
    int unknown11c;                             // +0x11c
    int unknown120;                             // +0x120
    char unknown124[0x144 - 0x124];
    int unknown144;                             // +0x144
    int unknown148;
};

// A running particle effect. EFFECT (the owner) is its first field.
class _ParticleEffect : public EFFECT {
public:
    char unknown04[0x1c - 0x04];
    int light[4];                               // +0x1c
    _ParticleDef *def;                          // +0x2c
    _ParticleManager *mgr;                      // +0x30
    PtrList emitters;                           // +0x34, _PtlEmitter
    int unknown64;
    int fn;                                     // +0x68, called back with data
    WEAPON *data;                               // +0x6c

    void SetCallback(int fn, WEAPON *data);                      // 0x553420
    void Free();                                                 // 0x553520
    void SetPos(D3DXVECTOR3 *pos);                               // 0x5535a0
    void SetVel(D3DXVECTOR3 *vel);                               // 0x5536c0
    void SetDir(D3DXVECTOR3 *dir, D3DXVECTOR3 *up);              // 0x553940
    void Stop();                                                 // 0x553990
    void RemoveEmitter(PtrNode *n);                              // 0x5539d0
};

typedef int (*PTLLOGFN)(void *pm, int level, char *text, void *data);

// A factory of the effects that the particle system knows (0x14 bytes).
struct PTLHANDLER {
    void *fn;                                   // +0x00
    int unknown04;
    int unknown08;
    int unknown0c;
    int unknown10;
};

// The particle system (one, g_ParticleManager).
class _ParticleManager {
public:
    char unknown000[0xa4];
    PtrList handlers;                           // +0xa4, PTLHANDLER
    PtrList defs;                               // +0xd4, _ParticleDef
    PtrList unknown104;                         // +0x104
    PtrList tables;                             // +0x134, _PtlTableDef
    PtrList effects;                            // +0x164, _ParticleEffect
    PtrList textures;                           // +0x194, PtlTexture
    PtrList unknown1c4[2];                      // +0x1c4
    PTLLOGFN logfn;                             // +0x224
    void *logdata;                              // +0x228
    char unknown22c[0x270 - 0x22c];
    char heap[0x2ec - 0x270];                   // +0x270, a HEAP
    char path[0x3f8 - 0x2ec];                   // +0x2ec
    int unknown3f8[3];
    float scale;                                // +0x404
    int ready;                                  // +0x408

    ~_ParticleManager();                                         // 0x54b6c0
    int Ready();                                                 // 0x54b9a0
    void SetReady(int r);                                        // 0x54b9b0
    void Log(char *fmt, ...);                                    // 0x54b9c0
    void SetPath(char *path);                                    // 0x54ba10
    void AddHandler(void *fn, int a, int b, int c, int d);       // 0x54ba50
    void Reset();                                                // 0x54be50
    void FreeTextures();                                         // 0x54c2d0
    _ParticleEffect *Spawn(_ParticleDef *def, D3DXVECTOR3 *pos, D3DXVECTOR3 *dir, int lod); // 0x54c3b0
    void Update();                                               // 0x54c4a0
    int Count();                                                 // 0x54c5c0
    _ParticleEffect *Get(int i);                                 // 0x54c5d0
    _ParticleDef *FindDef(char *name);                           // 0x54c5f0
    int LoadDefs(char *file);                                    // 0x54ea40
    int LoadDefs(char *buf, int len, char *name);                // 0x54ed60
    int ParseDefs(PDEFFILE &f, char *name);                      // 0x54ee50
    void Restart();                                              // 0x54f700
    _ParticleDef *FindDef2(char *name);                          // 0x54f840
    _PtlTableDef *FindTable(char *name, int a);                  // 0x54f8a0
    int ResolveTable(PTLTABLEREF *r);                            // 0x54fa30
    void BeginDraw();                                            // 0x54fc10
    void EndDraw();                                              // 0x54fe10
    void Fn550710(int a);                                        // 0x550710
    void DrawEffects(D3DXMATRIX *view);                          // 0x54fe30
    void Lost();                                                 // 0x54fa90
    void Restore();                                              // 0x54fb70
};

// A sphere of Direct3D (the bounds of an effect).
struct PSPHERE {
    float x, y, z;
    float radius;                               // +0x0c
};

extern _ParticleManager *g_ParticleManager;                  // 0xe91f14
extern PtlArray *g_ParticleDefs;                             // 0xe91e94
extern int g_LodMin;                                         // 0xe91e34
extern int g_LodMax;                                         // 0xe91e44

extern "C" {
void VecToD3D(_D3DVECTOR *out, VECTOR *v);                    // 0x55d5d0
void D3DToVec(VECTOR *out, _D3DVECTOR *v);                    // 0x55d610
}

#endif

#endif
