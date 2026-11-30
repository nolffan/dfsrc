// particle.cpp -- the particle system (_ParticleManager): its factories of
// effects, its definitions (particledef, effectdef, tabledef: the files
// .ptl, .ptg, .ptu), its pool of particles, the update and the draw of the
// effects.
// Reconstructed for dfsrc from dfbhd.exe (0x54b440..0x559250). The
// initialisers of its globals open it (the XCU block 0x54b440); the
// <iostream> initialiser 0x558300 and the <string> guards 0x559210 end it.

#define PARTICLE_API
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <d3dx8math.h>
#include <iostream>
#include <fstream>
#include "object.h"
#include "pdef.h"

extern "C" void *mem_HeapFree(HEAP *heap, void *p);         // 0x563e50
struct IDirect3DDevice8;
IDirect3DDevice8 *Ghw_GetDevice();                           // 0x5aaf80 (glib.h)
int Ghw_DestroyTexture(GTexture *t);              // 0x5a9a90 (glib.h)

D3DXVECTOR3 g_PtlLightDir(-0.577f, -0.577f, 0.577f);        // 0xe91b38 (0x54b440)
D3DXVECTOR3 g_PtlAxis(1.0f, 0.0f, 0.0f);                     // 0xe91b18 (0x54b460)

// The copies of the inline functions of PtrList that are not inlined
// (0x551c00..0x552030): the image has them in this object. Their callers
// are not written yet; these references emit them.
PtrNode *(PtrList::*g_PtrListHead)() = &PtrList::Head;
PtrNode *(PtrList::*g_PtrListNextNode)() = &PtrList::NextNode;
void *(PtrList::*g_PtrListGetNext)() = &PtrList::GetNext;
PtrNode *(PtrList::*g_PtrListFirst)(int) = &PtrList::First;
void *(PtrList::*g_PtrListGetFirst)(int) = &PtrList::GetFirst;
// The same for D3DXVECTOR3::operator- (0x5561f0).
D3DXVECTOR3 (D3DXVECTOR3::*g_Vec3Minus)(CONST D3DXVECTOR3 &) const = &D3DXVECTOR3::operator-;

// The same for std::map::find (0x557600) and std::string::compare
// (0x559100), which ParseDefs 0x54ee50 (todo) uses.
PDEFSECTIONS::iterator (PDEFSECTIONS::*g_PdefFind)(const std::string &) = &PDEFSECTIONS::find;
int (std::string::*g_StrCompare)(std::string::size_type, std::string::size_type,
    const char *, std::string::size_type) const = &std::string::compare;

// Not in the game: ParseDefs (0x54ee50, todo) creates the definitions
// (their constructors are inline); this emits their vtables and their
// inline methods here.
_ParticleDef *NewPtlDef(int kind)
{
    if (kind == 0)
        return new _PtlTableDef(0);
    if (kind == 1)
        return new _PtlEffectDef;
    return new _PtlParticleDef;
}

// The copy of PtlArray::Reserve that is not inlined (0x553230).
int (PtlArray::*g_PtlArrayReserve)(int) = &PtlArray::Reserve;

// 0x54b9b0
void _ParticleManager::SetReady(int r)
{
    ready = r;
}

// 0x54b9c0: a message to the log function of the game.
void _ParticleManager::Log(char *fmt, ...)
{
    char text[512];
    va_list args;

    if (logfn) {
        va_start(args, fmt);
        vsprintf(text, fmt, args);
        logfn(this, 5, text, logdata);
    }
}

// 0x54ba10: the directory of the files of the effects.
void _ParticleManager::SetPath(char *p)
{
    strcpy(path, p);
}

// 0x54ba50
void _ParticleManager::AddHandler(void *fn, int a, int b, int c, int d)
{
    PTLHANDLER *h = new PTLHANDLER;

    h->fn = fn;
    h->unknown04 = a;
    h->unknown08 = b;
    h->unknown0c = c;
    h->unknown10 = d;
    handlers.AddTail(h);
}

// 0x54bbd0: the factory of the plain emitter.
_PtlEmitter *CreateEmitter(_ParticleManager *m, int a)
{
    return new _PtlEmitter(a, m);
}

// 0x54c2d0: frees the textures; clears the entries of the second list.
// near: one register in the second loop (eax for ecx).
void _ParticleManager::FreeTextures()
{
    PtlTexture *t;
    int *p;

    for (t = (PtlTexture *)textures.GetFirst(1); t; t = (PtlTexture *)textures.GetNext()) {
        t->Release();
        delete t;
    }
    textures.RemoveAll();
    for (p = (int *)unknown1c4[0].GetFirst(1); p; p = (int *)unknown1c4[0].GetNext())
        *p = 0;
}

// 0x54c3b0: starts an effect of the definition def.
// near: retail loads the first emitter among the stores of s.
_ParticleEffect *_ParticleManager::Spawn(_ParticleDef *def, D3DXVECTOR3 *pos, D3DXVECTOR3 *dir, int lod)
{
    _ParticleEffect *e;
    _PtlEmitter *em;
    PTLSPAWN s;

    if (!def)
        return 0;
    e = ((_PtlEffectDef *)def)->Create();
    if (e)
        effects.AddTail(e);
    if (logfn)
        logfn(this, 0, (char *)e, logdata);
    s.pos = *(PTLVEC3 *)pos;
    s.dir = *(PTLVEC3 *)dir;
    s.lod = lod;
    s.scale = 1.0f;
    s.unknown20 = 0;
    for (em = (_PtlEmitter *)e->emitters.GetFirst(1); em; em = (_PtlEmitter *)e->emitters.GetNext()) {
        if (!em->unknown14)
            em->Start(&s, e);
    }
    e->SetVel(dir);
    return e;
}

// 0x54c5c0
int _ParticleManager::Count()
{
    return effects.Count();
}

// 0x54c5d0
_ParticleEffect *_ParticleManager::Get(int i)
{
    return (_ParticleEffect *)effects.GetNode(i)->data;
}

// 0x54c5f0
_ParticleDef *_ParticleManager::FindDef(char *name)
{
    PtrNode *n;
    _ParticleDef *def;

    for (n = defs.First(1); n && !n->sentinel; n = n->next) {
        def = (_ParticleDef *)n->data;
        if (!_stricmp(def->Name(), name))
            return def;
    }
    return 0;
}

// 0x54ea40: reads the definitions of a file.
int _ParticleManager::LoadDefs(char *file)
{
    std::ifstream in(file);
    if (!in.is_open())
        return 0;
    PDEFFILE f(in);
    return ParseDefs(f, file);
}

// 0x54ed60: reads the definitions of a file in memory.
int _ParticleManager::LoadDefs(char *buf, int len, char *name)
{
    std::strstream in(buf, len, std::ios::in);
    PDEFFILE f(in);
    return ParseDefs(f, name);
}

// 0x54f840: the definition of the second list whose name is name.
_ParticleDef *_ParticleManager::FindDef2(char *name)
{
    PtrNode *n;
    _ParticleDef *def;

    for (n = unknown104.First(1); n && !n->sentinel; n = n->next) {
        def = (_ParticleDef *)n->data;
        if (!_stricmp(def->Name(), name))
            return def;
    }
    return 0;
}

// 0x54f8a0: the table name with the flags; made from the table without
// flags when there is none.
// near: retail has an EH frame for the new (and other code); todo.
_PtlTableDef *_ParticleManager::FindTable(char *name, int flags)
{
    PtrNode *n;
    _PtlTableDef *t;
    _PtlTableDef *base = 0;
    int i;
    unsigned char v;

    for (n = tables.First(1); n && !n->sentinel; n = n->next) {
        t = (_PtlTableDef *)n->data;
        if (!_stricmp(t->Name(), name)) {
            if (t->flags == flags)
                return t;
            if (!t->flags)
                base = t;
        }
    }
    if (!base)
        return 0;
    t = new _PtlTableDef(flags);
    strcpy(t->name, base->Name());
    t->mgr = this;
    for (i = 0; i < 0x100; i++) {
        v = base->data[i];
        if (t->flags & 1)
            v = 0xff - v;
        if (t->flags & 2)
            t->data[0xff - i] = v;
        else
            t->data[i] = v;
    }
    tables.AddTail(t);
    return t;
}

// 0x54fa30: finds the table that r names (a reference without a name is
// resolved).
int _ParticleManager::ResolveTable(PTLTABLEREF *r)
{
    _PtlTableDef *t;

    r->table = 0;
    if (r && r->name[0]) {
        t = FindTable(r->name, r->unknown40);
        if (!t) {
            Log("UNRESOLVED: missing TBLDEF %s", r->name);
            return 0;
        }
        r->table = (char *)t + 0x148;
    }
    return 1;
}

// 0x54fe10
void _ParticleManager::EndDraw()
{
    Ghw_GetDevice();
    Fn550710(0);
}

// 0x550bf0: the order of two particles by the difference of two of their
// coordinates (the axis is *axis).
int CompareDepth(const void *a, const void *b, int *axis)
{
    float *pa = *(float **)a;
    float *pb = *(float **)b;
    float da = pa[*axis + 2] - pa[*axis + 5];
    float db = pb[*axis + 2] - pb[*axis + 5];

    if (da > db)
        return 1;
    if (da < db)
        return -1;
    return 0;
}

// 0x550dd0
int CompareFloat(const void *a, const void *b)
{
    if (*(float *)a > *(float *)b)
        return 1;
    if (*(float *)a < *(float *)b)
        return -1;
    return 0;
}

// 0x5515a0
int _PtlEffectDef::Vf0c()
{
    return unknown14c;
}

// 0x551c60
int _PtlParticleDef::Vf0c()
{
    return (unknown1350 || !unknown88) && unknown1354 && unknown04;
}

// 0x5531b0
void PtlArray::Free()
{
    mem_HeapFree(heap, data);
}

// 0x553420
void _ParticleEffect::SetCallback(int f, WEAPON *d)
{
    fn = f;
    data = d;
}

// 0x553520: removes all the emitters.
// near: as RemoveEmitter (inlined here).
void _ParticleEffect::Free()
{
    while (emitters.Count())
        RemoveEmitter(emitters.First(1));
}

// 0x553990: stops the emitters.
void _ParticleEffect::Stop()
{
    PtrNode *n;
    _PtlEmitter *e;

    for (n = emitters.First(1); n && !n->sentinel; n = n->next) {
        e = (_PtlEmitter *)n->data;
        if (!e->stopped)
            e->Stop();
    }
}

// 0x5539d0
// near: retail loads logdata before the test of logfn.
void _ParticleEffect::RemoveEmitter(PtrNode *n)
{
    _PtlEmitter *e = (_PtlEmitter *)n->data;

    emitters.Remove(n);
    if (!mgr->logfn || mgr->logfn(mgr, 3, (char *)e, mgr->logdata)) {
        if (e)
            delete e;
    }
}

// 0x553a20
_PtlEmitter::_PtlEmitter(int a, _ParticleManager *m)
{
    unknown04 = a;
    mgr = m;
    unknown10 = 0;
    unknown104 = 1;
    buf = 0;
    unknownf0 = 0;
    unknown0c = 0;
    unknown14 = 0;
    unknown144 = 0;
}

// 0x553ab0 (its deleting destructor 0x553a70)
_PtlEmitter::~_PtlEmitter()
{
    if (buf)
        mem_HeapFree((HEAP *)mgr->heap, buf);
}

// 0x554000
int _PtlEmitter::Vf08()
{
    return unknown0c ? 0x54 : 0x48;
}

// A box of an emitter (its bounds).
struct PTLBOX {
    D3DXVECTOR3 min;                            // +0x00
    D3DXVECTOR3 max;                            // +0x0c

    void Sphere(PSPHERE *s);                                     // 0x554450
};

// 0x554450: the sphere around the box.
void PTLBOX::Sphere(PSPHERE *s)
{
    D3DXVECTOR3 d;

    s->x = (min.x + max.x) * 0.5f;
    s->y = (min.y + max.y) * 0.5f;
    s->z = (min.z + max.z) * 0.5f;
    d = max - min;
    s->radius = (float)sqrt(d.x * d.x + d.y * d.y + d.z * d.z) * 0.5f;
}

// 0x556530
void _PtlEmitter::Stop()
{
    unknown11c = 0;
}

// 0x556850
int _PtlEmitter::Vf38()
{
    return (unknown11c > 0 && (unknown110 < 256.0f || !unknown104)) || unknownf8 > 0;
}

// 0x556890
void _PtlEmitter::GetInfo(int *a, int *b, int *c, int *d)
{
    if (a)
        *a = unknownf8;
    if (d)
        *d = unknown120;
    if (unknown104) {
        if (b)
            *b = unknown11c;
    } else {
        if (b)
            *b = 0;
    }
}

// 0x556af0: the flags of a text: 2 for "reverse", 1 for "invert".
int ParseFlags(char *s)
{
    int f = 0;

    if (strstr(s, "reverse"))
        f = 2;
    if (strstr(s, "invert"))
        f |= 1;
    return f;
}

// 0x556b30: splits "name flags" of a table reference.
void SplitTableRef(PTLTABLEREF *r)
{
    char *p = strstr(r->name, " ");

    if (p) {
        *p++ = 0;
        r->unknown40 = ParseFlags(p);
    }
}

// 0x556c50
PtlTexture::~PtlTexture()
{
    Release();
    if (data)
        delete data;
}

// 0x556e00
void PtlTexture::Release()
{
    if (tex)
        Ghw_DestroyTexture(tex);
    tex = 0;
}
