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

#include "ptrlist.h"

struct HEAP;
struct _D3DVECTOR;
struct D3DXVECTOR3;
struct FMATRIX;
struct SNDSET;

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

// A definition of a particle effect (particledef, effectdef, tabledef).
class _ParticleDef {
public:
    virtual char *Name();
};

class _ParticleManager;

// An emitter of an effect (vtable 0x612070).
class _PtlEmitter {
public:
    virtual ~_PtlEmitter();                                      // 0x553a70
    virtual void Vf04();
    virtual void Vf08();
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
    virtual void Vf38();
    virtual void Stop();                                         // +0x3c
    char unknown004[0x108 - 0x004];
    int stopped;                                // +0x108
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
    PtrList unknown104[2];                      // +0x104
    PtrList effects;                            // +0x164, _ParticleEffect
    PtrList unknown194[3];                      // +0x194
    PTLLOGFN logfn;                             // +0x224
    void *logdata;                              // +0x228
    char unknown22c[0x2ec - 0x22c];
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
    void Draw();                                                 // 0x54c2d0
    _ParticleEffect *Spawn(_ParticleDef *def, D3DXVECTOR3 *pos, D3DXVECTOR3 *dir, int lod); // 0x54c3b0
    void Update();                                               // 0x54c4a0
    int Count();                                                 // 0x54c5c0
    _ParticleEffect *Get(int i);                                 // 0x54c5d0
    _ParticleDef *FindDef(char *name);                           // 0x54c5f0
    void Restart();                                              // 0x54f700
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
