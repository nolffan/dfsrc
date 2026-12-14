// particle.h -- the description of a particle effect to spawn, and the
// particle system (particle.cpp, ptlfiles.cpp).
// Split out of object.h, which includes it (docs/DFBHD.md, "The shared
// headers": only its owner package changes it).

#ifndef PARTICLE_H
#define PARTICLE_H

#include "dfint.h"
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
        DFINT unknown08;
        char *name;                             // +0x08, the name of the effect when particle is 0
    };
    OBJECT *target;                             // +0x0c, the owner of the effect
    VECTOR pos;                                 // +0x10
    VECTOR dir;                                 // +0x1c
    DFINT keep;                                   // +0x28, a function that the effect calls back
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

    PtlArray(int size, int n);
    ~PtlArray();
    void Free();                                                 // 0x5531b0
    void *Get(int i);                                            // 0x5531c0
    int Reserve(int n);                                          // 0x553230
};

// nlib.h declares it with three arguments (memmgr.c ignores the fourth).
extern "C" void *mem_HeapRealloc(HEAP *heap, void *p, int size, int align); // 0x563e60
extern "C" void *mem_HeapAlloc(HEAP *heap, int size, int unused1, int unused2, char *name); // 0x563e10
extern "C" void *mem_HeapFree(HEAP *heap, void *p);         // 0x563e50
extern HEAP g_PtlHeap;                                       // 0xe91e98 (ptlfiles.cpp)

inline PtlArray::PtlArray(int size, int n)
{
    data = (char *)mem_HeapAlloc(&g_PtlHeap, size * n, 16, 0, 0);
    elemsize = size;
    count = capacity = n;
    heap = &g_PtlHeap;
}

inline PtlArray::~PtlArray()
{
    mem_HeapFree(heap, data);
}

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

inline void *PtlArray::Get(int i)
{
    if (i < capacity)
        return data + elemsize * i;
    if (!Reserve(i + 1))
        return 0;
    return Get(i);
}

// A definition of the particle system (particledef, effectdef, tabledef):
// the interface of the three classes below.
extern "C" char g_NoText[];                                  // 0x71e014, an empty text

// The data of an effect definition from its group (0x844 bytes).
struct PTLEFFECTDATA {
    char name[0x40];                            // +0x000
    char defnames[0x20][0x40];                  // +0x040, the particle definitions
    int numdefs;                                // +0x840
};

class _ParticleDef {
public:
    virtual char *Name() = 0;                                   // +0x00
    virtual void SetName(char *s) = 0;                          // +0x04
    virtual int Vf08() = 0;
    virtual int Vf0c() = 0;
    virtual void SetClass(char *s) = 0;                         // +0x10
    virtual char *GetClass() = 0;                               // +0x14
    virtual int Save(void *file) = 0;                           // +0x18
    virtual _ParticleDef *Clone(char *name) = 0;                // +0x1c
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
    // An empty table of the manager m (ParseDefs).
    _PtlTableDef(class _ParticleManager *m)
    {
        flags = 0;
        strcpy(name, g_NoText);
        strcpy(classname, g_NoText);
        mgr = m;
    }
    // A copy of src with the flags f (inverted, reversed).
    _PtlTableDef(_PtlTableDef *src, int f, class _ParticleManager *m)
    {
        flags = f;
        strcpy(name, src->Name());
        mgr = m;
        Fill(src);
    }
    // The values of src, inverted or reversed by the flags.
    void Fill(_PtlTableDef *src)
    {
        int i;
        unsigned char v;
        unsigned char *s = src->data;

        for (i = 0; i < 0x100; i++) {
            v = s[i];
            if (flags & 1)
                v = 0xff - v;
            if (flags & 2)
                data[0xff - i] = v;
            else
                data[i] = v;
        }
    }
    _ParticleDef *Clone(char *name);                            // 0x5568e0
    char *Name() { return name; }                               // 0x553280
    void SetName(char *s) { strcpy(name, s); }                  // 0x553290
    int Vf08() { return 1; }                                    // 0x558ff0 (folded)
    int Vf0c() { return 1; }                                    // 0x558ff0 (folded)
    void SetClass(char *s) { strcpy(classname, s); }            // 0x553390
    char *GetClass() { return classname; }                      // 0x5533c0
    int Save(void *file);                                       // 0x556a00
    char *TypeName() { return "TableDef"; }                     // 0x5533d0
};

class GTexture;                     // a class in GLib2 (glib.h): the C++ names must agree

// A texture of the particle system.
class PtlTexture {
public:
    int kind;                                   // +0x00, the blend (1..6)
    class GMaterial *mat;                       // +0x04
    GTexture *tex;                              // +0x08
    union {
        char *data;                             // +0x0c
        int *heights;                           // +0x0c, of the free space of each column
    };
    int width;                                  // +0x10
    int height;                                 // +0x14

    // An empty atlas of size x size texels (_ParticleManager::Reset).
    PtlTexture(int k, int size)
    {
        height = size;
        width = size;
        kind = k;
        tex = 0;
        heights = new int[width];
        memset(heights, 0, width * 4);
    }
    ~PtlTexture();                                               // 0x556c50
    int Place(struct PTLTEXREF *r);                              // 0x556c80
    void Release();                                              // 0x556e00
    void Create(int *pixels);                                    // 0x556e20
};

// A reference to a texture file of the effects (0x12c bytes): the
// textures of the same format share one atlas (_ParticleManager::Reset).
struct PTLTEXREF {
    PtlTexture *tex;                            // +0x000, the atlas
    float u;                                    // +0x004
    float v;                                    // +0x008
    union {
        int unknown0c;
        float u2;                               // +0x00c
    };
    union {
        int unknown10;
        float v2;                               // +0x010
    };
    union {
        int unknown14;
        float scale;                            // +0x014
    };
    char name[0x104];                           // +0x018
    int format;                                 // +0x11c
    int width;                                  // +0x120
    int height;                                 // +0x124
    int refs;                                   // +0x128

    PTLTEXREF(char *n, int f)
    {
        strcpy(name, n);
        format = f;
        unknown10 = 0;
        unknown0c = 0;
        v = 0;
        u = 0;
        height = 0;
        width = 0;
        tex = 0;
        refs = 0;
    }
};

// A D3DXVECTOR3 (the files that include this one need not include
// d3dx8math.h).
struct PTLVEC3 {
    float x, y, z;
};

// A marker of the debug view (a flat box at pos).
struct PTLMARKER {
    int unknown00[2];
    PTLVEC3 pos;                                // +0x08
    float w;                                    // +0x14
    float h;                                    // +0x18
};

// A D3DXMATRIX (as PTLVEC3).
struct PTLMATRIX {
    float m[16];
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

    PTLTABLEREF() { table = 0; name[0] = 0; }
};

// A part of the data of a particle definition (0x314 bytes, four in
// PTLPARTICLEDATA; ParseDefs and _PtlParticleDef::Vf08 construct arrays
// of it and call its constructor).
struct PTLPARTDEF {
    char texname[0x144];                        // +0x000, the texture file
    int format;                                 // +0x144, of the texture
    char unknown148[0x150 - 0x148];
    PTLTABLEREF table0;                         // +0x150
    int unknown198;
    PTLTABLEREF table1;                         // +0x19c
    PTLTABLEREF table2;                         // +0x1e4
    PTLTABLEREF table3;                         // +0x22c
    PTLTABLEREF table4;                         // +0x274
    char unknown2bc[0x2cc - 0x2bc];
    int frames;                                 // +0x2cc, the number of texture files
    int unknown2d0;
    PTLTEXREF *tex[16];                         // +0x2d4, by the frame

    PTLPARTDEF();                                                // 0x54f6b0
};

// The data of a particle definition (0x123c bytes, _PtlParticleDef+0x08).
struct PTLPARTICLEDATA {
    char name[0x40];                            // +0x000
    char unknown040[0x90 - 0x40];
    PTLPARTDEF parts[4];                        // +0x090
    int numparts;                               // +0xce0
    int unknownce4;
    PTLTABLEREF table1;                         // +0xce8
    PTLTABLEREF table2;                         // +0xd30
    PTLTABLEREF table3;                         // +0xd78
    PTLTABLEREF table4;                         // +0xdc0
    char unknowne08[0xe2c - 0xe08];
    PTLTABLEREF table5;                         // +0xe2c
    char unknowne74[0xe9c - 0xe74];
    PTLTABLEREF table6;                         // +0xe9c
    char unknownee4[0x123c - 0xee4];

    PTLPARTICLEDATA();                                           // 0x54f620
};

// The definitions that have a name at +0x08 (effectdef, particledef).
class _PtlNamedDef : public _ParticleDef {
public:
    DFINT unknown04;
    char name[0x40];                            // +0x08

    // Name stays pure here: retail's vtable of this class (0x6120e4) has
    // _purecall in each slot. Each derived class has its own copy, which
    // the link folds into one (0x5534d0).
};

// A definition of an effect (effectdef, vtable 0x61204c).
class _PtlEffectDef : public _PtlNamedDef {
public:
    char classname[0x40];                       // +0x48
    char unknown88[0x14c - 0x88];
    int unknown14c;                             // +0x14c, the names are resolved
    int numdefs;                                // +0x150
    char defnames[0x20][0x40];                  // +0x154, the particle definitions
    PtrList pdefs;                              // +0x954, _ParticleDef (resolved)

    // An effect definition with the name n of the manager m (ParseDefs).
    _PtlEffectDef(char *n, class _ParticleManager *m)
    {
        strcpy(name, n);
        strcpy(classname, g_NoText);
        unknown04 = (DFINT)m;
        unknown14c = 1;
        numdefs = 0;
    }
    ~_PtlEffectDef() {}
    char *Name() { return name; }                               // 0x5534d0
    void SetClass(char *s) { strcpy(classname, s); }            // 0x5533e0
    char *GetClass() { return classname; }                      // 0x553410
    void SetName(char *s) { strcpy(name, s); }                  // 0x553440
    char *TypeName() { return "EffectDef"; }                    // 0x553470
    int Vf08();                                                 // 0x5514a0
    int Vf0c();                                                 // 0x5515a0
    int Save(void *file);                                       // 0x5515b0
    _ParticleDef *Clone(char *name);                            // 0x551690
    class _ParticleEffect *Create();                            // 0x5513a0
};

// A definition of a particle (particledef, vtable 0x612028).
class _PtlParticleDef : public _PtlNamedDef {
public:
    char base[0x40];                            // +0x48, the definition it is made from
    int unknown88;                              // +0x88, it is made from base
    char unknown8c[0x1244 - 0x8c];
    class _ParticleManager *mgr;                // +0x1244, the argument of the factory
    char classname[0x40];                       // +0x1248
    char unknown1288[0x134c - 0x1288];
    _ParticleDef *unknown134c;                  // +0x134c, the definition base
    int unknown1350;                            // +0x1350, base is resolved
    int unknown1354;                            // +0x1354

    _PtlParticleDef(class _ParticleManager *m);
    ~_PtlParticleDef() {}
    void SetClass(char *s) { strcpy(classname, s); }            // 0x553480
    char *GetClass() { return classname; }                      // 0x5534c0
    char *Name() { return name; }                               // 0x5534d0 (folded with _PtlEffectDef::Name)
    void SetName(char *s) { strcpy(name, s); }                  // 0x5534e0
    char *TypeName() { return "ParticleDef"; }                  // 0x553510
    int Vf08();                                                 // 0x551c90
    int Vf0c();                                                 // 0x551c60
    void LoadPartTextures();                                    // 0x551910
    int Save(void *file);                                       // 0x5521b0
    _ParticleDef *Clone(char *name);                            // 0x552030
};

class _ParticleManager;

// An emitter of an effect (vtable 0x612070).
class _PtlEmitter {
public:
    _PtlEmitter(int a, _ParticleManager *m);                     // 0x553a20
    virtual ~_PtlEmitter();                                      // 0x553ab0 (0x553a70)
    virtual void Start(struct PTLSPAWN *s, class _ParticleEffect *e); // +0x04
    virtual int Vf08();                                          // 0x554000
    virtual int Update(float dt);                                // +0x0c, 0: ended
    virtual void Move(float dt);                                 // +0x10, 0x5544c0
    virtual void Tick(float dt);                                 // +0x14, 0x555170
    virtual int Emit(D3DXVECTOR3 *dir, D3DXVECTOR3 *up, float a, float b, int index, _PtlEmitter *src, int e); // +0x18, 0x555680
    virtual void RandomDir2(D3DXVECTOR3 *out, D3DXVECTOR3 dir, float spread, float skip); // +0x1c, 0x556540
    virtual void RandomDir(D3DXVECTOR3 *out, D3DXVECTOR3 dir, float spread, float skip); // +0x20, 0x556220
    virtual void Draw(int pass);                                 // +0x24
    virtual void Vf28(int pass, unsigned short *idx, int n);     // +0x28, 0x554960, draws the particles idx
    virtual short Depths(class PtlArray *out, int stride, int start); // +0x2c, 0x555500
    virtual void Vf30();
    virtual void Vf34();
    virtual int Vf38();                                          // 0x556850
    virtual void Stop();                                         // 0x556530
    virtual void GetInfo(int *a, int *b, int *c, int *d);        // 0x556890
    DFINT unknown04;                              // +0x04
    _ParticleManager *mgr;                      // +0x08
    DFINT unknown0c;
    DFINT unknown10;
    int unknown14;
    PTLVEC3 pos;                                // +0x18
    char unknown24[0xd4 - 0x24];
    PTLVEC3 unknownd4;                          // +0xd4
    PTLVEC3 unknowne0;                          // +0xe0
    void *buf;                                  // +0xec, in the heap of mgr
    DFINT unknownf0;
    int unknownf4;
    int unknownf8;                              // +0xf8, the number of particles
    int unknownfc;                              // +0xfc, the size of a particle
    int unknown100;
    int unknown104;                             // +0x104
    int stopped;                                // +0x108
    int unknown10c;
    float unknown110;                           // +0x110, the time (the index of the rate table)
    float interval;                             // +0x114, between two emissions
    float rate;                                 // +0x118, the interval without the table
    int remaining;                              // +0x11c, the emissions to make
    int unknown120;                             // +0x120
    char unknown124[0x144 - 0x124];
    union {
        int unknown144;
        float carry;                            // +0x144, the time not used yet
    };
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
    DFINT fn;                                     // +0x68, called back with data
    WEAPON *data;                               // +0x6c

    _ParticleEffect(_ParticleDef *d, _ParticleManager *m)
    {
        mgr = m;
        def = d;
        owner = 0;
        fn = 0;
    }
    ~_ParticleEffect();                                          // 0x5532d0
    void SetCallback(DFINT fn, WEAPON *data);                      // 0x553420
    void Free();                                                 // 0x553520
    void SetPos(D3DXVECTOR3 *pos);                               // 0x5535a0
    void SetVel(D3DXVECTOR3 *vel);                               // 0x5536c0
    void SetDir(D3DXVECTOR3 *dir, D3DXVECTOR3 *up);              // 0x553940
    void Stop();                                                 // 0x553990
    void RemoveEmitter(PtrNode *n);                              // 0x5539d0
    inline void Draw(int pass);
};

typedef int (*PTLLOGFN)(void *pm, int level, char *text, void *data);

// A factory of the effects that the particle system knows (0x14 bytes).
struct PTLHANDLER {
    void *fn;                                   // +0x00
    int (*check)(int a, int b, int data);       // +0x04, 0: any
    int mask1;                                  // +0x08
    int mask2;                                  // +0x0c
    int data;                                   // +0x10
};

// The particle system (one, g_ParticleManager).
class _ParticleManager {
public:
    PtlArray pool0;                             // +0x00, 0x20 bytes
    int unknown18;                              // +0x18
    int pass;                                   // +0x1c, of DrawEffects
    PtlArray pool1;                             // +0x20, 4 bytes
    int unknown38;                              // +0x38
    PtlArray pool2;                             // +0x3c, 8 bytes
    PtlArray pool3;                             // +0x54, 2 bytes
    int unknown6c;                              // +0x6c
    class PtlTexture *curTex;                   // +0x70
    int unknown74;                              // +0x74
    int unknown78;
    int maxParticles;                           // +0x7c
    int unknown80;                              // +0x80
    int unknown84;                              // +0x84
    int unknown88;                              // +0x88
    struct IDirect3DVertexBuffer8 *vb;          // +0x8c
    struct IDirect3DIndexBuffer8 *ib;           // +0x90
    int unknown94[2];
    int unknown9c;                              // +0x9c
    int unknowna0;                              // +0xa0
    PtrList handlers;                           // +0xa4, PTLHANDLER
    PtrList defs;                               // +0xd4, _ParticleDef
    PtrList unknown104;                         // +0x104
    PtrList tables;                             // +0x134, _PtlTableDef
    PtrList effects;                            // +0x164, _ParticleEffect
    PtrList textures;                           // +0x194, PtlTexture
    PtrList texrefs;                            // +0x1c4, PTLTEXREF
    PtrList unknown1f4;                         // +0x1f4
    PTLLOGFN logfn;                             // +0x224
    void *logdata;                              // +0x228
    PTLMATRIX view;                             // +0x22c
    int unknown26c;                             // +0x26c
    char heap[0x2ec - 0x270];                   // +0x270, a HEAP
    char path[0x3f8 - 0x2ec];                   // +0x2ec
    unsigned long light;                        // +0x3f8, the colour of the sun
    unsigned long ambient;                      // +0x3fc
    unsigned long gain;                         // +0x400
    float scale;                                // +0x404
    int ready;                                  // +0x408

    _ParticleManager();                                          // 0x54b490
    ~_ParticleManager();                                         // 0x54b6c0
    int Ready();                                                 // 0x54b9a0
    PTLTEXREF *AddTexture(char *name, int format);               // 0x54bc30
    int TextureSize(PTLTEXREF *r);                               // 0x54bd20
    void SetReady(int r);                                        // 0x54b9b0
    void Log(char *fmt, ...);                                    // 0x54b9c0
    void SetPath(char *path);                                    // 0x54ba10
    void AddHandler(void *fn, DFINT a, int b, int c, int d);       // 0x54ba50
    PTLHANDLER *FindHandler(int a, int b);                       // 0x54ba90
    int Reset();                                                 // 0x54be50
    void FreeTextures();                                         // 0x54c2d0
    _ParticleEffect *Spawn(_ParticleDef *def, D3DXVECTOR3 *pos, D3DXVECTOR3 *dir, int lod); // 0x54c3b0
    void FreeEffects();                                          // 0x54c4a0
    int Count();                                                 // 0x54c5c0
    _ParticleEffect *Get(int i);                                 // 0x54c5d0
    _ParticleDef *FindDef(char *name);                           // 0x54c5f0
    int LoadDefs(char *file);                                    // 0x54ea40
    int LoadDefs(char *buf, int len, char *name);                // 0x54ed60
    int ParseDefs(PDEFFILE &f, char *name);                      // 0x54ee50
    int Restart();                                               // 0x54f700
    _ParticleDef *FindDef2(char *name);                          // 0x54f840
    _PtlTableDef *FindTable(char *name, int a);                  // 0x54f8a0
    int ResolveTable(PTLTABLEREF *r);                            // 0x54fa30
    void BeginDraw();                                            // 0x54fc10
    int SetTexture(PtlTexture *t, int n);                        // 0x54fd40
    void EndDraw();                                              // 0x54fe10
    void Fn550710(int a);                                        // 0x550710
    void DrawEffects(D3DXMATRIX *view);                          // 0x54fe30
    void Update(float dt);                                       // 0x54ff80
    int Alloc(int n, void **verts, void **idx, short *base);     // 0x550110
    void DrawBox(D3DXVECTOR3 *lo, D3DXVECTOR3 *hi, unsigned long color); // 0x5502d0
    void DrawBounds(struct PTLBOX *b, unsigned long color);      // 0x5503f0
    void DrawMarker(struct PTLMARKER *m);                        // 0x551330
    void DrawSorted();                                           // 0x550850
    void SortGroup(void **items, int n, unsigned int axis, int done); // 0x550c40
    void DrawGroup(void **items, int n);                         // 0x550e00
    void InitGfx();                                              // 0x54fa90
    void FreeGfx();                                              // 0x54fb70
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
