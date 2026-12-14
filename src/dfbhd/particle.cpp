// particle.cpp -- the particle system (_ParticleManager): its factories of
// effects, its definitions (particledef, effectdef, tabledef: the files
// .ptl, .ptg, .ptu), its pool of particles, the update and the draw of the
// effects.
// Reconstructed for dfsrc from dfbhd.exe (0x54b440..0x559250). The
// initialisers of its globals open it (the XCU block 0x54b440); the
// <iostream> initialiser 0x558300 and the <string> guards 0x559210 end it.

#define PARTICLE_API
#include "dfint.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <d3dx8math.h>
#include <iostream>
#include <fstream>
#include "object.h"
#include "pdef.h"
#include "filefind.h"
#include "ptldraw.h"

extern "C" void *mem_HeapFree(HEAP *heap, void *p);         // 0x563e50
struct IDirect3DDevice8;
IDirect3DDevice8 *Ghw_GetDevice();                           // 0x5aaf80 (glib.h)
int Ghw_DestroyTexture(GTexture *t);              // 0x5a9a90 (glib.h)
void Ghw_Log(const char *msg);                               // 0x5aaff0 (glib.h)
class GMaterial;
GMaterial *Ghw_GetMaterial(int which);                       // 0x5a92e0 (glib.h)
int Ghw_SelectMaterial(GMaterial *m, DWORD flags);           // 0x5a9ca0 (glib.h)
void Ghw_Draw2D(int a, int b, DFINT c);                        // 0x5aabd0 (glib.h)
void Ghw_SetBlendMode(DWORD mode);                           // 0x5aabf0 (glib.h)

D3DXVECTOR3 g_PtlLightDir(-0.577f, -0.577f, 0.577f);        // 0xe91b38 (0x54b440)
D3DXVECTOR3 g_PtlAxis(1.0f, 0.0f, 0.0f);                     // 0xe91b18 (0x54b460)
D3DXVECTOR3 g_PtlViewDir;                                    // 0xe91b28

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
// (0x559100), which ParseDefs 0x54ee50 uses.
PDEFSECTIONS::iterator (PDEFSECTIONS::*g_PdefFind)(const std::string &) = &PDEFSECTIONS::find;
int (std::string::*g_StrCompare)(std::string::size_type, std::string::size_type,
    const char *, std::string::size_type) const = &std::string::compare;

// The same for the accessors of PDEFGROUP (pdef.h), which 0x54c840 (todo)
// calls.
PDEFSECTION *(PDEFGROUP::*g_PdefGroupFind)(const std::string &) = &PDEFGROUP::Find;
int (PDEFGROUP::*g_PdefGroupGetFloat)(const std::string &, float *) = &PDEFGROUP::GetFloat;
int (PDEFGROUP::*g_PdefGroupGetVector)(const std::string &, float *) = &PDEFGROUP::GetVector;
int (PDEFGROUP::*g_PdefGroupGetColor)(const std::string &, unsigned long *) = &PDEFGROUP::GetColor;
int (PDEFGROUP::*g_PdefGroupGetInt)(const std::string &, int *) = &PDEFGROUP::GetInt;
int (PDEFGROUP::*g_PdefGroupGetText)(const std::string &, char *) = &PDEFGROUP::GetText;
// _Tree::find (0x558360) is the copy that GetVector and GetColor call
// (pdef.h): they emit it.
// And for the two operator+ of std::string (0x558c20, 0x558d50).
std::string (*g_StrPlus)(const std::string &, const std::string &) = &std::operator+;
std::string (*g_StrPlusText)(const std::string &, const char *) = &std::operator+;

// Not in the game: the copy constructor of std::string (0x557310), which
// 0x54c840 (todo) calls; without inlining, this emits it.
#pragma inline_depth(0)
void PdefCopyString(std::string *d, const std::string &s)
{
    new (d) std::string(s);
}
#pragma inline_depth()

// The copy of std::vector<PDEFGROUP>::_Ucopy that is not inlined
// (0x558410): ParseDefs 0x54ee50 calls it for the copy of the groups.
// _Ucopy is protected: a static member of a derived structure can take
// its address, and this pointer emits it.
#ifndef DFSRC_LINUX   /* (_Ucopy is VC6's; glibc++'s vector has none) */
struct PDEFGROUPS : std::vector<PDEFGROUP> {
    typedef PDEFGROUP *(std::vector<PDEFGROUP>::*UCOPY)(const PDEFGROUP *, const PDEFGROUP *,
        PDEFGROUP *);
    static UCOPY ucopy;
};
PDEFGROUPS::UCOPY PDEFGROUPS::ucopy = &PDEFGROUPS::_Ucopy;
#endif

extern "C" int mem_InitHeap(HEAP *heap, int align, int size, char *name); // 0x563de0
extern "C" void mem_FreeHeap(HEAP *heap);                    // 0x563e00
extern "C" char g_NoText[];                                  // 0x71e014
extern "C" void LoadProgressNow(void);                       // 0x4b8f30 (gameloop.cpp)
_PtlEmitter *CreateEmitter(_ParticleManager *m, int a);      // 0x54bbd0
void SplitTableRef(PTLTABLEREF *r);                          // 0x556b30
int ParseBlend(char *s);                                     // 0x556b90
struct EFFECTMASK;
extern "C" int EffectVisible(EFFECTMASK *e);                            // 0x55d330 (ptlfiles.cpp)

// A field of a structure at its offset.
#define PDF(d, T, off) (*(T *)((char *)(d) + (off)))

// 0x54b490: the pools, the lists, the heap of the particles and the factory
// of the plain emitter.
_ParticleManager::_ParticleManager()
    : pool0(0x20, 300), pool1(4, 300), pool2(8, 3000), pool3(2, 3000)
{
    light = 0xffffffff;
    ambient = 0xffffffff;
    curTex = 0;
    vb = 0;
    ib = 0;
    maxParticles = 0;
    unknown80 = 0;
    unknown84 = 0;
    unknown88 = 0;
    unknown18 = 0;
    unknown38 = 0;
    scale = 1.0f;
    strcpy(path, g_NoText);
    logfn = 0;
    unknown26c = 0;
    mem_InitHeap((HEAP *)heap, 0x924, 0x200000, "particle pool");
    AddHandler((void *)CreateEmitter, 0, 0x7b700f7, 3, 0);
    ready = 0;
}

// 0x54b6c0: frees the heap of the particles, the definitions, the effects,
// the textures, the references to the texture files, the tables and the
// factories.
// The loops are do-while loops: retail has the test of n->data again at
// the end of each loop, and keeps this in esi (a for loop with the two
// tests does not give the copy; a for loop on p, with `(n = ...) ? n->data
// : 0` for each step, gives the copy but keeps this in edi). Retail has
// First inline in the first four loops and NextNode in the first three:
// the dead locals of ptrlist.h give that inline budget.
#define PTL_DELETE_ALL(list, T) \
    n = (list).First(1); \
    if (n && (p = n->data) != 0) \
        do { \
            delete (T)p; \
            n = (list).NextNode(); \
        } while (n && (p = n->data) != 0); \
    (list).RemoveAll()

_ParticleManager::~_ParticleManager()
{
    PtrNode *n;
    void *p;

    mem_FreeHeap((HEAP *)heap);
    PTL_DELETE_ALL(defs, _PtlEffectDef *);
    PTL_DELETE_ALL(effects, _ParticleEffect *);
    PTL_DELETE_ALL(unknown104, _PtlParticleDef *);
    PTL_DELETE_ALL(textures, PtlTexture *);
    PTL_DELETE_ALL(texrefs, void *);
    PTL_DELETE_ALL(tables, void *);
    PTL_DELETE_ALL(handlers, void *);
}

// 0x54b9a0
int _ParticleManager::Ready()
{
    return ready;
}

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
void _ParticleManager::AddHandler(void *fn, DFINT a, int b, int c, int d)
{
    PTLHANDLER *h = new PTLHANDLER;

    h->fn = fn;
    h->check = (int (*)(int, int, int))a;
    h->mask1 = b;
    h->mask2 = c;
    h->data = d;
    handlers.AddTail(h);
}

// The number of the bits of v that are set.
inline int BitCount(unsigned int v)
{
    int n = 0;

    while (v) {
        if (v & 1)
            n++;
        v >>= 1;
    }
    return n;
}

// 0x54ba90: the factory whose masks have all the bits of a and b and that
// accepts them; of several, the first with fewer bits than the first one
// found (retail does not keep the count of a better one).
PTLHANDLER *_ParticleManager::FindHandler(int a, int b)
{
    PTLHANDLER *best = 0;
    int bits = 0;
    PTLHANDLER *h;

    for (h = (PTLHANDLER *)handlers.GetFirst(1); h; h = (PTLHANDLER *)handlers.GetNext()) {
        if ((h->mask1 & a) != a || (h->mask2 & b) != b)
            continue;
        if (!best) {
            if (!h->check || h->check(a, b, h->data)) {
                best = h;
                bits = BitCount(h->mask1) + BitCount(h->mask2);
            }
        } else if (BitCount(h->mask1) + BitCount(h->mask2) < bits) {
            if (!h->check || h->check(a, b, h->data))
                best = h;
        }
    }
    return best;
}

// 0x54bbd0: the factory of the plain emitter.
_PtlEmitter *CreateEmitter(_ParticleManager *m, int a)
{
    return new _PtlEmitter(a, m);
}

// 0x54bc30: the reference to the texture file name of the format; a new
// one if there is none.
PTLTEXREF *_ParticleManager::AddTexture(char *name, int format)
{
    PTLTEXREF *r;

    for (r = (PTLTEXREF *)texrefs.GetFirst(1); r; r = (PTLTEXREF *)texrefs.GetNext()) {
        if (format == r->format && !_stricmp(r->name, name))
        {
            r->refs++;
            return r;
        }
    }
    r = new PTLTEXREF(name, format);
    texrefs.AddTail(r);
    r->refs++;
    return r;
}

// 0x54bd20: the size of the texture file of r.
int _ParticleManager::TextureSize(PTLTEXREF *r)
{
    FileFind f;
    FINDINFO info;
    char file[0x104];

    strcpy(file, path);
    strcat(file, r->name);
    if (f.Find(file, 1)) {
        f.Get(&info);
        r->width = info.unknown04;
        r->height = info.unknown08;
        return 1;
    }
    return 0;
}

// 0x54be50: makes the atlases of the textures again: frees the old ones,
// reads the size of each texture file, sorts the textures by their width
// (the widest first) and places them in atlases of 512x512 texels, one
// atlas for each pass, until all of them have a place.
// near: retail calls PtrList's iteration functions, TextureSize and the
// deleting destructor of PtlTexture (0x54c280) and inlines only the
// constructor of PtlTexture; here all are inlined. Not the inline budget
// (dead code and a larger caller change nothing), not the order of the
// definitions; the cause is not known.
// Wave 6: dead locals in the constructor of PtlTexture do not move the
// decision to the other callees (up to 30 all are inline, from 32 only the
// constructor is a call). `#pragma inline_depth(0)` on Reset gives retail's
// calls (326 of 349 instructions), but then the constructor is a call too,
// `delete t` has no null test and the loop ends do not have the copy of the
// two tests: retail is not that pragma. Retail's first difference is the
// first statement: `call First` (0x551fd0), ours expands it.
// `#pragma optimize("s", on)` gives calls for the list functions, but also
// `__EH_prolog` and a call of the constructor: retail is not that.
int _ParticleManager::Reset()
{
    static char file[0x104];
    PtrNode *n;
    PtlTexture *t;
    PTLTEXREF *r;
    PTLTEXREF **list;
    PTLTEXREF **lp;
    PtlTexture *tex;
    int *buf;
    int count;
    int failed;
    int ok;
    int i;
    int swapped;
    int x, y;
    char *src;
    int *dst;

    for (n = textures.First(1); n && (t = (PtlTexture *)n->data) != 0; n = textures.NextNode()) {
        t->Release();
        delete t;
    }
    textures.RemoveAll();
    for (r = (PTLTEXREF *)texrefs.GetFirst(1); r; r = (PTLTEXREF *)texrefs.GetNext())
        r->tex = 0;
    LoadProgressNow();
    ok = 1;
    for (n = texrefs.First(1); n && (r = (PTLTEXREF *)n->data) != 0; n = texrefs.NextNode()) {
        if (TextureSize(r) && ok)
            ok = 1;
        else
            ok = 0;
    }
    LoadProgressNow();
    count = 0;
    i = texrefs.Count();
    list = (PTLTEXREF **)operator new(i * 4);
    texrefs.cur = texrefs.head.next;
    n = texrefs.Head();
    r = n ? (PTLTEXREF *)n->data : 0;
    for (lp = list; i > 0; i--) {
        if (r->width > 0) {
            *lp++ = r;
            count++;
        }
        // PtrNode::next is at the place of PtrList::head.next: the next
        // node of cur (the copy of Head that the link folded).
        n = ((PtrList *)texrefs.cur)->Head();
        if (n) {
            texrefs.cur = n;
            r = (PTLTEXREF *)n->data;
        } else
            r = 0;
    }
    do {
        swapped = 0;
        lp = list;
        for (i = count - 1; i > 0; i--) {
            if (lp[0]->width < lp[1]->width) {
                r = lp[0];
                lp[0] = lp[1];
                lp[1] = r;
                swapped++;
            }
            lp++;
        }
    } while (swapped);
    do {
        failed = 0;
        tex = 0;
        buf = 0;
        lp = list;
        for (i = count; i > 0; i--, lp++) {
            LoadProgressNow();
            if (!*lp)
                continue;
            if (!tex) {
                tex = new PtlTexture((*lp)->format, 0x200);
                buf = new int[tex->width * tex->width];
                memset(buf, 0, tex->width * tex->width * 4);
                textures.AddTail(tex);
            }
            if ((*lp)->width < 0x201 && tex->Place(*lp)) {
                FileFind f;

                r = *lp;
                strcpy(file, path);
                strcat(file, r->name);
                if (f.Find(file, 0)) {
                    x = (int)((float)tex->width * r->u);
                    y = (int)((float)tex->width * r->v);
                    src = f.Lock();
                    dst = buf + tex->width * y + x;
                    for (y = 0; y < r->height; y++) {
                        memcpy(dst, src, r->width * 4);
                        dst += tex->width;
                        src += r->width * 4;
                    }
                    f.Unlock();
                }
                *lp = 0;
            } else
                failed++;
        }
        if (tex) {
            tex->Create(buf);
            delete buf;
        }
    } while (failed > 0);
    if (list)
        delete list;
    return 1;
}

// Not in the game: the scalar deleting destructor of PtlTexture (0x54c280),
// which Reset 0x54be50 calls; without inlining, this emits it.
#pragma inline_depth(0)
void PtlTextureDelete(PtlTexture *t)
{
    delete t;
}
#pragma inline_depth()
void (*g_PtlTextureDelete)(PtlTexture *t) = PtlTextureDelete;

// 0x54c2d0: frees the textures; clears the entries of the second list.
void _ParticleManager::FreeTextures()
{
    PtlTexture *t;
    int *p;

    for (t = (PtlTexture *)textures.GetFirst(1); t; t = (PtlTexture *)textures.GetNext()) {
        t->Release();
        delete t;
    }
    textures.RemoveAll();
    for (p = (int *)texrefs.GetFirst(1); p; p = (int *)texrefs.GetNext())
        *p = 0;
}

// 0x54c3b0: starts an effect of the definition def.
// near: retail loads the first emitter among the stores of s (after the
// store of s.dir.z, which retail does before s.dir.x and s.dir.y).
// Tried (no change or worse): s.dir before s.pos; the first emitter read
// into em before the stores of lod, scale and unknown20 (4 bytes longer).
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

// 0x54c4a0: frees all the effects (the log function can keep one).
void _ParticleManager::FreeEffects()
{
    PtrNode *n;
    _ParticleEffect *e;
    int keep;

    while (effects.Count()) {
        n = effects.First(1);
        e = (_ParticleEffect *)n->data;
        effects.Remove(n);
        keep = 1;
        if (logfn && !logfn(this, 1, (char *)e, logdata))
            keep = 0;
        e->Free();
        if (keep && e)
            delete e;
    }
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

// 0x54c650: the data of an effect definition from its group: the name
// ("id") and the names of its particle definitions ("pdefs").
void LoadEffectData(PDEFGROUP *g, PTLEFFECTDATA *d)
{
    PDEFSECTION *sec;
    std::vector<PDEFVALUE>::iterator v;

    g->GetText("id", d->name);
    d->numdefs = 0;
    sec = g->Find("pdefs");
    if (!(sec))
        return;
    {
        v = sec->values.begin();
        while (v != sec->values.end())
        {
            strcpy(d->defnames[d->numdefs], (*v).text.c_str());
            v++;
            d->numdefs++;
        }
    }
}

// The names of the flags of a particle definition (its lines "flags" and
// "move").
struct PTLFLAGNAME {
    int index;                                  // +0x00
    int mask;                                   // +0x04
    char *name;                                 // +0x08
};

PTLFLAGNAME g_PtlFlagNames[27] = {                           // 0x653628
    { 0, 0x1, "NOVISNOUPDATE" },
    { 1, 0x2, "INITIALYCLIP" },
    { 2, 0x4, "NEVERAGE" },
    { 3, 0x8, "TOPALIGN" },
    { 4, 0x10, "ONMYDEATH" },
    { 5, 0x20, "USEPARENTSCALE" },
    { 6, 0x40, "USEPARENTCOLOR" },
    { 7, 0x80, "USEPARENTALPHA" },
    { 8, 0x100, "YAWANDPITCH" },
    { 9, 0x200, "HAZE" },
    { 10, 0x400, "GLOBALWIND" },
    { 11, 0x800, "FOCALWIND" },
    { 12, 0x1000, "FOCALWINDFORCEAGING" },
    { 13, 0x2000, "COLLIDEBOUNCE" },
    { 14, 0x4000, "COLLIDESLIDE" },
    { 15, 0x8000, "COLLIDEKILL" },
    { 16, 0x10000, "EMITVECTOR" },
    { 17, 0x20000, "POSITIONINTERPOLATE" },
    { 18, 0x40000, "FOREVEREMIT" },
    { 19, 0x80000, "POSITIONRELATIVE" },
    { 20, 0x100000, "USEPARENTROTATIONS" },
    { 21, 0x200000, "GFXFLIPRAND" },
    { 22, 0x400000, "CONTROLEDALLIGNMENT" },
    { 23, 0x800000, "SIGNEDROTATIONS" },
    { 24, 0x1000000, "ONEFRAME" },
    { 25, 0x2000000, "BURSTDISTRIBUTE" },
    { 26, 0x4000000, "AMBIENTCOLOR" },
};
int g_NumPtlFlagNames = 27;                                  // 0x65376c
// The names of the movements of a particle definition (its line "move").
PTLFLAGNAME g_PtlMoveNames[5] = {                            // 0x653770
    { 0, 1, "NORMAL" },
    { 1, 2, "GRAVITATE" },
    { 3, 8, "WANDER" },
    { 4, 16, "BUBBLE" },
    { 2, 4, "ORBIT" },
};
int g_NumPtlMoveNames = 5;                                   // 0x6537ac
int g_PtlBumpEnv = 1;                                        // 0x6537b0, the device has D3DTOP_BUMPENVMAP

// 0x54c840: the data of a particle definition from its group: the shared
// values, then the parts "graphic1".."graphic4" (each with the values
// "g1_scale", ... of its own).
void LoadParticleData(PDEFGROUP *g, PTLPARTICLEDATA *d)
{
    int i;
    int m;
    int n;
    int k;
    PDEFSECTION *sec;
    PTLPARTDEF *part;
    char buf[512];
    char key[40];
    std::string nums[4] = { "1", "2", "3", "4" };

    g->GetText("id", d->name);
    PDF(d, int, 0x80) = g->GetText("child_id", (char *)d + 0x40);
    if (g->GetText("flags", buf)) {
        m = 0;
        for (i = 0; i < g_NumPtlFlagNames; i++)
            if (strstr(buf, g_PtlFlagNames[i].name))
                m |= g_PtlFlagNames[i].mask;
        PDF(d, int, 0x84) = m;
    }
    if (g->GetText("move", buf)) {
        m = 0;
        for (i = 0; i < g_NumPtlMoveNames; i++)
            if (strstr(buf, g_PtlMoveNames[i].name))
                m |= g_PtlMoveNames[i].mask;
        PDF(d, int, 0x88) = m;
    }
    g->GetFloat("emit_dur", &PDF(d, float, 0xe1c));
    g->GetFloat("emit_dur_adj", &PDF(d, float, 0xe20));
    g->GetFloat("emit_rate", &PDF(d, float, 0xe24));
    g->GetFloat("emit_rate_adj", &PDF(d, float, 0xe28));
    g->GetText("emit_rate_func", d->table5.name);
    g->GetFloat("emit_delay", &PDF(d, float, 0xe74));
    g->GetInt("emit_burst", &PDF(d, int, 0xe78));
    n = PDF(d, int, 0xe78);
    if (n < 1)
        n = 1;
    PDF(d, int, 0xe78) = n;
    g->GetInt("emit_maxoverride", &PDF(d, int, 0xe7c));
    g->GetInt("emit_shape", &PDF(d, int, 0xf50));
    g->GetVector("emit_shape_size", &PDF(d, float, 0xf54));
    g->GetVector("emit_shape_size_skip", &PDF(d, float, 0xf60));
    g->GetFloat("y_offset", &PDF(d, float, 0xe88));
    g->GetFloat("z_offset", &PDF(d, float, 0xe8c));
    g->GetFloat("age", &PDF(d, float, 0xe80));
    g->GetFloat("age_adj", &PDF(d, float, 0xe84));
    g->GetFloat("scale", &PDF(d, float, 0xe90));
    g->GetFloat("scale_adj", &PDF(d, float, 0xe98));
    g->GetText("scale_func", d->table6.name);
    SplitTableRef(&d->table6);
    g->GetFloat("alpha", &PDF(d, float, 0xce4));
    g->GetText("alpha_func", d->table1.name);
    g->GetText("red_func", d->table2.name);
    g->GetText("blue_func", d->table4.name);
    g->GetText("green_func", d->table3.name);
    SplitTableRef(&d->table1);
    SplitTableRef(&d->table2);
    SplitTableRef(&d->table4);
    SplitTableRef(&d->table3);
    g->GetColor("color1", &PDF(d, unsigned long, 0xe08));
    g->GetColor("color2", &PDF(d, unsigned long, 0xe0c));
    g->GetColor("color3", &PDF(d, unsigned long, 0xe10));
    g->GetColor("color4", &PDF(d, unsigned long, 0xe14));
    g->GetFloat("bump_scale", &PDF(d, float, 0xe18));
    g->GetFloat("spread", &PDF(d, float, 0xf28));
    g->GetFloat("spread_skip", &PDF(d, float, 0xf2c));
    g->GetVector("orientation", &PDF(d, float, 0xee4));
    g->GetVector("orientationadj", &PDF(d, float, 0xef0));
    g->GetFloat("yaw_rot", &PDF(d, float, 0xefc));
    g->GetFloat("yaw_rot_adj", &PDF(d, float, 0xf00));
    g->GetFloat("pitch_rot", &PDF(d, float, 0xf04));
    g->GetFloat("pitch_rot_adj", &PDF(d, float, 0xf08));
    g->GetFloat("roll_rot", &PDF(d, float, 0xf0c));
    g->GetFloat("roll_rot_adj", &PDF(d, float, 0xf10));
    g->GetFloat("speed", &PDF(d, float, 0xf30));
    g->GetFloat("speed_adj", &PDF(d, float, 0xf34));
    g->GetFloat("elastic", &PDF(d, float, 0xf38));
    g->GetFloat("gravity", &PDF(d, float, 0xf3c));
    g->GetVector("gravity_mask", &PDF(d, float, 0xf40));
    g->GetFloat("drag", &PDF(d, float, 0xf4c));
    g->GetFloat("orbitalspeed", &PDF(d, float, 0xf14));
    g->GetFloat("orbitalspeed_adj", &PDF(d, float, 0xf18));
    if (!g->GetVector("orbital_axis", &PDF(d, float, 0xf1c))) {
        PDF(d, float, 0xf1c) = 0.0f;
        PDF(d, float, 0xf20) = 1.0f;
        PDF(d, float, 0xf24) = 0.0f;
    }
    for (i = 0; i < 20; i++) {
        sprintf(key, "collide_sound%d", i);
        g->GetText(key, (char *)d + 0xf6c + i * 0x20);
    }
    d->numparts = 0;
    for (k = 0; k < 4; k++) {
        std::string prefix = std::string("g") + std::string(nums[k]) + std::string("_");
        std::string name = std::string("graphic") + std::string(nums[k]);
        sec = g->Find(name);
        if (sec) {
            part = &d->parts[k];
            strcpy(part->texname, sec->values[0].text.c_str());
            if (sec->values.size() > 1)
                strcpy(part->texname + 0x104, sec->values[1].text.c_str());
            _strlwr(part->texname + 0x104);
            part->format = ParseBlend(part->texname + 0x104);
            PDF(part, unsigned long, 0x2bc) = PDF(d, unsigned long, 0xe08);
            PDF(part, unsigned long, 0x2c0) = PDF(d, unsigned long, 0xe0c);
            PDF(part, unsigned long, 0x2c4) = PDF(d, unsigned long, 0xe10);
            PDF(part, unsigned long, 0x2c8) = PDF(d, unsigned long, 0xe14);
            part->unknown198 = PDF(d, int, 0xce4);
            PDF(part, int, 0x148) = PDF(d, int, 0xe90);
            PDF(part, int, 0x14c) = PDF(d, int, 0xe98);
            part->table0 = d->table6;
            part->table1 = d->table1;
            part->table2 = d->table2;
            part->table3 = d->table3;
            part->table4 = d->table4;
            if (!g->GetInt(prefix + "flip_frames", &part->frames))
                part->frames = 1;
            else
                g->GetInt(prefix + "flip_rate", &part->unknown2d0);
            g->GetFloat(prefix + "scale", &PDF(part, float, 0x148));
            g->GetFloat(prefix + "scale_adj", &PDF(part, float, 0x14c));
            g->GetText(prefix + "scale_func", part->table0.name);
            g->GetText(prefix + "alpha_func", part->table1.name);
            g->GetText(prefix + "red_func", part->table2.name);
            g->GetText(prefix + "green_func", part->table3.name);
            g->GetText(prefix + "blue_func", part->table4.name);
            SplitTableRef(&part->table0);
            SplitTableRef(&part->table1);
            SplitTableRef(&part->table2);
            SplitTableRef(&part->table3);
            SplitTableRef(&part->table4);
            g->GetFloat(prefix + "alpha", &PDF(part, float, 0x198));
            g->GetColor(prefix + "color1", &PDF(part, unsigned long, 0x2bc));
            g->GetColor(prefix + "color2", &PDF(part, unsigned long, 0x2c0));
            g->GetColor(prefix + "color3", &PDF(part, unsigned long, 0x2c4));
            g->GetColor(prefix + "color4", &PDF(part, unsigned long, 0x2c8));
            d->numparts++;
        }
    }
}

// 0x54e830: a table definition from its group: the name ("id") and the
// rows "tl1" .. "tl32", eight values each.
// near: our compiler inlines string::_Eos into the second temporary string
// (the inline budget: retail refuses it in both), and keeps i in memory.
void PdefLoadTable(PDEFGROUP *g, _PtlTableDef *t)
{
    char name[0x40];
    char key[0x10];
    unsigned char *p;
    unsigned int i, j;
    int n;
    PDEFSECTION *s;

    g->GetText("id", name);
    t->SetName(name);
    p = t->data;
    for (i = 0; i < 0x20 && i < g->sections.size(); ) {
        sprintf(key, "tl%d", ++i);
        s = g->Find(key);
        if (!s)
            return;
        for (j = 0; j < 8 && j < s->values.size(); j++)
            *p++ = n = s->values[j].i;
    }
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

void PdefLoadTable(PDEFGROUP *g, _PtlTableDef *t);           // 0x54e830
void LoadParticleData(PDEFGROUP *g, PTLPARTICLEDATA *d);      // 0x54c840
void PtlDefaults(PTLPARTICLEDATA *d);                        // 0x551aa0

// 0x54ee50: makes the definitions of the groups of the file f (particledef,
// effectdef, tabledef). A definition whose name is known already goes to
// the log function, which can keep it (not 2 or 3); without a log function
// it is freed. The count of the groups.
// near (2232 of 1989 bytes). Wave 6 fixed: the two data records are locals
// of their blocks (retail constructs pdata after the compare of the type,
// and the two share the stack), and PTLPARTICLEDATA has 0x123c bytes, not
// 0x1350 (retail's frame). The frame is still 4 bytes larger than retail's
// (0x1b88 for 0x1b84: one scalar too many). What is left is inlining:
// retail calls vector::_Ucopy (0x558410) for the copy of the groups,
// FindDef2 (0x54f840), FindDef (0x54c5f0) and the constructor of
// PTLPARTDEF (0x54f6b0, four times in a loop, for pdata) and of
// PTLPARTICLEDATA (0x54f620, in `new _PtlParticleDef`); ours expands
// them. Retail also has a zero register (ebx) from the entry (`n = 0`).
// The first difference: `xor %ebx,%ebx` after the pushes of the prologue.
int _ParticleManager::ParseDefs(PDEFFILE &f, char *file)
{
    int n;
    IDirect3DDevice8 *dev;
    _PtlParticleDef *pd;
    _PtlEffectDef *ed;
    _PtlTableDef *td;
    PtrNode *p;
    char *name;
    int i;
    int r;
    D3DCAPS8 caps;


    n = 0;
    dev = Ghw_GetDevice();
    memset(&caps, 0, sizeof(caps));
    dev->GetDeviceCaps(&caps);
    g_PtlBumpEnv = (caps.TextureOpCaps >> 23) & 1;
    std::vector<PDEFGROUP> groups(f.groups);
    for (std::vector<PDEFGROUP>::iterator g = groups.begin(); g != groups.end(); g++) {
        std::string type = (*g).name;
        if (type == "particledef") {
            PTLPARTICLEDATA pdata;

            PtlDefaults(&pdata);
            LoadParticleData(&*g, &pdata);
            pd = new _PtlParticleDef(this);
            memcpy(pd->name, &pdata, 0x123c);
            pd->unknown04 = (DFINT)pd->mgr->FindHandler(PDF(pd, int, 0x8c), PDF(pd, int, 0x90));
            pd->SetClass(file);
            name = pd->Name();
            if (FindDef2(name) || FindDef(name) || FindTable(name, 0)) {
                if (!logfn || (r = logfn(this, 4, pd->Name(), logdata)) == 2) {
                    delete pd;
                    goto next;
                }
                if (r == 3) {
                    delete pd;
                    goto next;
                }
            }
            pd->LoadPartTextures();
            unknown104.AddTail(pd);
        } else if (type == "effectdef") {
            PTLEFFECTDATA edata;

            memset(&edata, 0, sizeof(edata));
            LoadEffectData(&*g, &edata);
            ed = new _PtlEffectDef(edata.name, this);
            strcpy(ed->name, edata.name);
            for (i = 0; i < edata.numdefs; i++)
                strcpy(ed->defnames[i], edata.defnames[i]);
            ed->numdefs = edata.numdefs;
            ed->unknown14c = 0;
            ed->SetClass(file);
            name = ed->Name();
            for (p = unknown104.First(1); p && !p->sentinel; p = p->next)
                if (!_stricmp(((_ParticleDef *)p->data)->Name(), name))
                    break;
            if ((p && !p->sentinel && p->data) || FindDef(name) || FindTable(name, 0)) {
                if (!logfn || (r = logfn(this, 4, ed->Name(), logdata)) == 2) {
                    delete ed;
                    goto next;
                }
                if (r == 3) {
                    delete ed;
                    goto next;
                }
            }
            defs.AddTail(ed);
        } else if (type == "tabledef") {
            td = new _PtlTableDef(this);
            PdefLoadTable(&*g, td);
            td->SetClass(file);
            name = td->Name();
            for (p = unknown104.First(1); p && !p->sentinel; p = p->next)
                if (!_stricmp(((_ParticleDef *)p->data)->Name(), name))
                    break;
            if ((p && !p->sentinel && p->data) || FindDef(name) || FindTable(name, 0)) {
                if (!logfn || (r = logfn(this, 4, td->Name(), logdata)) == 2 || r == 3) {
                    delete td;
                    goto next;
                }
            }
            tables.AddTail(td);
        }
next:
        n++;
    }
    return n;
}

// 0x54f620
PTLPARTICLEDATA::PTLPARTICLEDATA()
{
}

// 0x54f6b0
PTLPARTDEF::PTLPARTDEF()
{
}

// 0x54f700: makes the tables with flags again from their tables, and
// checks the definitions.
int _ParticleManager::Restart()
{
    int ok = 1;
    PtrNode *n;
    _PtlTableDef *t, *base;

    for (n = tables.First(1); n && !n->sentinel; n = n->next) {
        t = (_PtlTableDef *)n->data;
        if (t->flags) {
            base = FindTable(t->Name(), 0);
            if (base)
                t->Fill(base);
        }
    }
    for (n = defs.First(1); n && !n->sentinel; n = n->next)
        if (!((_ParticleDef *)n->data)->Vf08())
            ok = 0;
    for (n = unknown104.First(1); n && !n->sentinel; n = n->next)
        if (!((_ParticleDef *)n->data)->Vf08())
            ok = 0;
    return ok;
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
_PtlTableDef *_ParticleManager::FindTable(char *name, int flags)
{
    PtrNode *n;
    _PtlTableDef *t;
    _PtlTableDef *base = 0;

    for (n = tables.First(1); n && !n->sentinel; n = n->next) {
        t = (_PtlTableDef *)n->data;
        if (!_stricmp(t->Name(), name)) {
            if (t->flags == flags)
                return t;
            if (!t->flags)
                base = t;
        }
    }
    if (base) {
        t = new _PtlTableDef(base, flags, this);
        tables.AddTail(t);
        return t;
    }
    return 0;
}

// 0x54fa30: finds the table that r names (a reference without a name is
// resolved).
int _ParticleManager::ResolveTable(PTLTABLEREF *r)
{
    _PtlTableDef *t;

#ifdef DFSRC_MODERN
    // the test of r before the store (RETAIL_BUGS.md)
    if (!r)
        return 0;
#endif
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

// 0x54fa90: the vertex and index buffers of the particles (after a reset
// of the device).
void _ParticleManager::InitGfx()
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    PtrNode *n, *m;

    if (!dev)
        return;
    maxParticles = 10000;
    if (dev->CreateVertexBuffer(0x111700, D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC, 0,
                                D3DPOOL_DEFAULT, &vb) < 0) {
        Ghw_Log("_ParticleManager::InitGfx()  failed to create vertex buffer\n");
        return;
    }
    if (dev->CreateIndexBuffer(maxParticles * 12, D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC,
                               D3DFMT_INDEX16, D3DPOOL_DEFAULT, &ib) < 0) {
        Ghw_Log("_ParticleManager::InitGfx()  failed to create index buffer\n");
        return;
    }
    for (n = effects.First(1); n && !n->sentinel; n = n->next) {
        _ParticleEffect *e = (_ParticleEffect *)n->data;
        for (m = e->emitters.First(1); m && !m->sentinel; m = m->next)
            ((_PtlEmitter *)m->data)->Vf34();
    }
}

// 0x54fb70: frees the buffers of the particles (before a reset of the
// device).
void _ParticleManager::FreeGfx()
{
    PtrNode *n, *m;

    Ghw_GetDevice();
    Fn550710(0);
    if (vb)
        vb->Release();
    vb = 0;
    if (ib)
        ib->Release();
    ib = 0;
    for (n = effects.First(1); n && !n->sentinel; n = n->next) {
        _ParticleEffect *e = (_ParticleEffect *)n->data;
        for (m = e->emitters.First(1); m && !m->sentinel; m = m->next)
            ((_PtlEmitter *)m->data)->Vf30();
    }
}

// 0x54fc10: the transforms and the vertex shader of the particles.
void _ParticleManager::BeginDraw()
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    D3DXMATRIX m, proj, view;

    D3DXMatrixIdentity(&m);
    dev->SetTransform(D3DTS_WORLD, &m);
    dev->GetTransform(D3DTS_VIEW, &view);
    dev->GetTransform(D3DTS_PROJECTION, &proj);
    D3DXMatrixMultiply(&m, &view, &proj);
    D3DXMatrixTranspose(&m, &m);
    dev->SetVertexShaderConstant(0, &m, 4);
    dev->SetVertexShader(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1);
    unknown80 = 0;
    unknown84 = 0;
    unknown88 = 0;
    unknown74 = 0;
    unknown9c = 0;
    unknowna0 = 0;
    curTex = 0;
}

// 0x54fd40: selects the texture t (its blend and its material).
// The draw functions of the emitters call it (not inlined).
#pragma auto_inline(off)
int _ParticleManager::SetTexture(PtlTexture *t, int n)
{
    if (unknown88)
        unknown84 -= n;
    Fn550710(0);
    Ghw_GetDevice();
    if (!t) {
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x10500000);
        curTex = t;
        return 1;
    }
    Ghw_Draw2D(1, 3, 0);
    switch (t->kind) {
    case 1:
    case 2:
    case 6:
        Ghw_SetBlendMode(2);
        break;
    case 4:
        Ghw_SetBlendMode(3);
        break;
    case 5:
        Ghw_SetBlendMode(1);
        break;
    default:
        Ghw_SetBlendMode(0);
        break;
    }
    Ghw_SelectMaterial(t->mat, 0x500000);
    curTex = t;
    return 1;
}
#pragma auto_inline(on)

// 0x54fe10
void _ParticleManager::EndDraw()
{
    Ghw_GetDevice();
    Fn550710(0);
}

// Draws the emitters of the effect in the pass.
inline void _ParticleEffect::Draw(int pass)
{
    PtrNode *n;

    if (unknown64)
        for (n = emitters.First(1); n && !n->sentinel; n = n->next)
            ((_PtlEmitter *)n->data)->Draw(pass);
}

// The draw of an effect, one inline level deeper: retail calls the copy
// of PtrList::Head (0x551c00) in the first loop of DrawEffects only.
static inline void PtlDrawEffect(_ParticleEffect *e, int pass)
{
    e->Draw(pass);
}

// 0x54fe30: draws the effects in two passes.
void _ParticleManager::DrawEffects(D3DXMATRIX *v)
{
    PtrNode *n, *m;
    _ParticleEffect *e;
    int ps;

    unknown18 = 0;
    unknown38 = 0;
    unknown6c = 0;
    view = *(PTLMATRIX *)v;
    g_PtlViewDir.x = view.m[8];
    g_PtlViewDir.y = view.m[9];
    g_PtlViewDir.z = view.m[10];
    pass = 0;
    unknown78 = 0;
    for (n = effects.First(1); n && !n->sentinel; n = n->next)
        PtlDrawEffect((_ParticleEffect *)n->data, pass);
    DrawSorted();
    Fn550710(0);
    pass = 1;
    unknown78 = 0;
    for (n = effects.First(1); n && !n->sentinel; n = n->next) {
        e = (_ParticleEffect *)n->data;
        ps = pass;
        if (e->unknown64)
            for (m = e->emitters.First(1); m && !m->sentinel; m = m->next)
                ((_PtlEmitter *)m->data)->Draw(ps);
    }
    DrawSorted();
}

// 0x54ff80: moves the effects on by dt: removes the emitters that ended,
// and the effects whose emitters all ended.
// near (wave 5; 389 bytes as retail): only two stack slots are exchanged:
// retail keeps r at -0x10 and mnext at -0xc. `m = First(1)` before
// `alive = 0` gives retail's value form of Head (setne, dec, and). Tried
// for the slots: the order of the declarations, r in the block of the
// loop, a while loop, `mnext = 0` before the loop, mnext read before the
// call (other code), the loop in an inline function (the budget changes).
void _ParticleManager::Update(float dt)
{
    PtrNode *n, *next;
    PtrNode *m, *mnext;
    _ParticleEffect *e;
    int alive, r;
    int keep;

    for (n = effects.First(1); n && !n->sentinel; n = next) {
        e = (_ParticleEffect *)n->data;
        next = n->next;
        e->unknown64 = EffectVisible((EFFECTMASK *)e);
        m = e->emitters.First(1);
        alive = 0;
        for (; m && !m->sentinel; m = mnext) {
            r = ((_PtlEmitter *)m->data)->Update(dt);
            mnext = m->next;
            if (!r)
                e->RemoveEmitter(m);
            alive |= r;
        }
        if (!alive) {
            m = effects.Find(e);
            e = (_ParticleEffect *)m->data;
            effects.Remove(m);
            keep = 1;
            if (logfn && !logfn(this, 1, (char *)e, logdata))
                keep = 0;
            e->Free();
            if (keep && e)
                delete e;
        }
    }
}

// 0x550110: the place of n particles in the buffers (4 vertices and 6
// indices each): draws the particles of the buffers first when they are
// full; locks the buffers at the first particles after a flush.
int _ParticleManager::Alloc(int n, void **verts, void **idx, short *base)
{
    int last;
    BYTE *vp, *ip;
    DWORD flags;

    *verts = 0;
    *idx = 0;
    if (unknown78 - unknown84 - unknown80 - n <= 0)
        Fn550710(0);
    if (maxParticles - unknown84 - unknown80 - n <= 0)
        Fn550710(0);
    if (maxParticles - unknown84 - unknown80 - n <= 0)
        Fn550710(1);
    if (unknown78 - unknown80 - unknown84 - n < 0)
        unknown78 += n;
    vp = 0;
    ip = 0;
    flags = D3DLOCK_DISCARD;
    if (unknown74)
        flags = D3DLOCK_DISCARD | D3DLOCK_NOOVERWRITE;
    if (!unknown88) {
        last = unknown78 < maxParticles ? unknown78 : maxParticles;
        vb->Lock(unknown80 * 0x70, last * 0x70 - unknown80 * 0x70, &vp, flags);
        ib->Lock(unknown80 * 12, last * 12 - unknown80 * 12, &ip, flags);
        unknown94[0] = (int)vp;
        unknown94[1] = (int)ip;
        *base = (short)unknown80;
    } else {
        vp = (BYTE *)unknown94[0] + unknown84 * 0x70;
        ip = (BYTE *)unknown94[1] + unknown84 * 12;
        *base = (short)(unknown84 + unknown80);
    }
    *verts = vp;
    *idx = ip;
    unknown88 = 1;
    unknown84 += n;
    return 1;
}

// A vertex of the debug lines (D3DFVF_XYZRHW | D3DFVF_DIFFUSE).
struct PTLLINEVERTEX {
    float x, y, z, rhw;
    unsigned long color;
};

// 0x5502d0: the outline of the box (lo, hi) on the screen.
void _ParticleManager::DrawBox(D3DXVECTOR3 *lo, D3DXVECTOR3 *hi, unsigned long color)
{
    PTLLINEVERTEX v[5];
    IDirect3DDevice8 *dev;
    IDirect3DBaseTexture8 *tex;
    DWORD shader;
    DWORD zfunc;

    v[0].z = lo->z;
    v[0].rhw = 0.5f;
    v[0].color = color;
    v[1] = v[2] = v[3] = v[0];
    v[0].x = lo->x;
    v[0].y = lo->y;
    v[1].x = hi->x;
    v[1].y = lo->y;
    v[2].x = hi->x;
    v[2].y = hi->y;
    v[3].x = lo->x;
    v[3].y = hi->y;
    v[4] = v[0];
    dev = Ghw_GetDevice();
    dev->GetTexture(0, &tex);
    dev->GetVertexShader(&shader);
    dev->GetRenderState(D3DRS_ZFUNC, &zfunc);
    dev->SetTexture(0, 0);
    dev->SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    dev->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
    dev->DrawPrimitiveUP(D3DPT_LINESTRIP, 4, v, sizeof(PTLLINEVERTEX));
    dev->SetTexture(0, tex);
    dev->SetVertexShader(shader);
    dev->SetRenderState(D3DRS_ZFUNC, zfunc);
}

#define BOXF(d, off) (*(float *)((char *)(d) + (off)))

// A box of an emitter (its bounds).
struct PTLBOX {
    D3DXVECTOR3 min;                            // +0x00
    D3DXVECTOR3 max;                            // +0x0c

    void Sphere(PSPHERE *s);                                     // 0x554450
    void BoundSphere(PSPHERE *s);
    // The box grows to hold the point v.
    // The box grows to hold the point v. Retail compares y and z (and
    // max.x) with two loads and `fcompp`: VC6 does this for an operand of
    // the form *(float *)((char *)p + off) with off != 0, and not for a
    // member (v->y) or an index (((float *)v)[1]).
    // An empty box.
    void Clear()
    {
        min.z = 1e15f;
        min.y = 1e15f;
        min.x = 1e15f;
        max.z = -1e15f;
        max.y = -1e15f;
        max.x = -1e15f;
    }
    void Add(const D3DXVECTOR3 *v)
    {
        BOXF(&min, 0) = BOXF(v, 0) < BOXF(&min, 0) ? BOXF(v, 0) : BOXF(&min, 0);
        BOXF(&min, 4) = BOXF(v, 4) < BOXF(&min, 4) ? BOXF(v, 4) : BOXF(&min, 4);
        BOXF(&min, 8) = BOXF(v, 8) < BOXF(&min, 8) ? BOXF(v, 8) : BOXF(&min, 8);
        BOXF(&max, 0) = BOXF(v, 0) > BOXF(&max, 0) ? BOXF(v, 0) : BOXF(&max, 0);
        BOXF(&max, 4) = BOXF(v, 4) > BOXF(&max, 4) ? BOXF(v, 4) : BOXF(&max, 4);
        BOXF(&max, 8) = BOXF(v, 8) > BOXF(&max, 8) ? BOXF(v, 8) : BOXF(&max, 8);
    }
};

// A vertex of the 3D debug lines (D3DFVF_XYZ | D3DFVF_DIFFUSE).
struct PTLLINEVERTEX3 {
    float x, y, z;
    unsigned long color;
};

// 0x5503f0: the edges of the box b in the world.
void _ParticleManager::DrawBounds(PTLBOX *b, unsigned long color)
{
    PTLLINEVERTEX3 v[8];
    WORD idx[48] = {
        0, 1, 1, 2, 2, 3, 3, 0,
        0, 3, 3, 7, 7, 4, 4, 0,
        1, 2, 2, 6, 6, 5, 5, 1,
        4, 5, 5, 6, 6, 7, 7, 4,
        0, 1, 1, 5, 5, 4, 4, 0,
        3, 2, 2, 6, 6, 7, 7, 3,
    };
    IDirect3DDevice8 *dev;
    IDirect3DBaseTexture8 *tex;
    DWORD shader;
    DWORD zfunc;

    v[0].color = color;
    v[1] = v[2] = v[3] = v[4] = v[0];
    v[5] = v[6] = v[7] = v[0];
    v[0].x = b->min.x;
    v[0].y = b->max.y;
    v[0].z = b->max.z;
    v[1].x = b->max.x;
    v[1].y = b->max.y;
    v[1].z = b->max.z;
    v[2].x = b->max.x;
    v[2].y = b->max.y;
    v[2].z = b->min.z;
    v[3].x = b->min.x;
    v[3].y = b->max.y;
    v[3].z = b->min.z;
    v[4].x = b->min.x;
    v[4].y = b->min.y;
    v[4].z = b->max.z;
    v[5].x = b->max.x;
    v[5].y = b->min.y;
    v[5].z = b->max.z;
    v[6].x = b->max.x;
    v[6].y = b->min.y;
    v[6].z = b->min.z;
    v[7].x = b->min.x;
    v[7].y = b->min.y;
    v[7].z = b->min.z;
    dev = Ghw_GetDevice();
    dev->GetTexture(0, &tex);
    dev->GetVertexShader(&shader);
    dev->GetRenderState(D3DRS_ZFUNC, &zfunc);
    dev->SetTexture(0, 0);
    dev->SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    dev->SetVertexShader(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    dev->DrawIndexedPrimitiveUP(D3DPT_LINELIST, 0, 8, 24, idx, D3DFMT_INDEX16, v,
                                sizeof(PTLLINEVERTEX3));
    dev->SetTexture(0, tex);
    dev->SetVertexShader(shader);
    dev->SetRenderState(D3DRS_ZFUNC, zfunc);
}

// 0x550710: draws the particles written since the last flush; the
// buffers start again from their start when they are full or at the last
// flush of the frame.
void _ParticleManager::Fn550710(int last)
{
    int drawn = 0;
    IDirect3DDevice8 *dev = Ghw_GetDevice();

    if (unknown88) {
        vb->Unlock();
        ib->Unlock();
        unknown88 = 0;
        drawn = 1;
        dev->SetIndices(ib, 0);
        dev->SetVertexShader(0x1c2);
        dev->SetStreamSource(0, vb, 0x1c);
        dev->SetRenderState((D3DRENDERSTATETYPE)0x99, 0);
        if (unknown84)
            dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, unknown80 * 4, unknown84 * 4,
                                      unknown80 * 6, unknown84 * 2);
        unknowna0++;
        unknown9c += unknown84;
    }
    unknown80 += unknown84;
    if (unknown80 < maxParticles && !last) {
        if (drawn)
            unknown74 = 1;
    } else {
        unknown80 = 0;
        if (drawn)
            unknown74 = 0;
    }
    unknown84 = 0;
}

// An entry of pool0: a particle of the sorted pass (0x20 bytes).
struct PTLSORTITEM {
    DFINT unknown00;
    int unknown04;
    D3DXVECTOR3 pos;                            // +0x08, then on the screen
    D3DXVECTOR3 ext;                            // +0x14, the radius, then the extents on the screen
};

// 0x550850: puts the particles of the sorted pass on the screen and draws
// them in groups that do not overlap.
// near: retail keeps p in a stack slot and stores 0 in it when the inline
// At fails (stack slots, the order of two pushes).
void _ParticleManager::DrawSorted()
{
    PTLSORTITEM *p;
    PTLSORTITEM *e;
    void **items;
    IDirect3DDevice8 *dev;
    D3DVIEWPORT8 vp;
    D3DXMATRIX v, proj, world;
    D3DXVECTOR3 out, a, b;
    float r;
    float dx, dy, dz;
    int i, n;

    if (!unknown18)
        return;
    dev = Ghw_GetDevice();
    p = (PTLSORTITEM *)pool0.Get(0);
    dev->GetViewport(&vp);
    dev->GetTransform(D3DTS_VIEW, &v);
    dev->GetTransform(D3DTS_PROJECTION, &proj);
    D3DXMatrixIdentity(&world);
    e = p;
    for (i = 0; i < unknown18; i++, e++) {
        r = e->ext.x;
        dx = r * view.m[0];
        a.x = e->pos.x - dx;
        dy = r * view.m[1];
        a.y = e->pos.y - dy;
        dz = r * view.m[2];
        a.z = e->pos.z - dz;
        b.x = dx + e->pos.x;
        b.y = dy + e->pos.y;
        b.z = dz + e->pos.z;
        D3DXVec3Project(&out, &e->pos, &vp, &proj, &v, &world);
        D3DXVec3Project(&a, &a, &vp, &proj, &v, &world);
        D3DXVec3Project(&b, &b, &vp, &proj, &v, &world);
        e->ext.x = e->ext.y = (float)fabs(b.x - a.x) * 0.5f;
        dx = r * view.m[8];
        a.x = e->pos.x - dx;
        dz = r * view.m[9];
        a.y = e->pos.y - dz;
        dy = r * view.m[10];
        a.z = e->pos.z - dy;
        b.x = dx + e->pos.x;
        b.y = dz + e->pos.y;
        b.z = dy + e->pos.z;
        D3DXVec3Project(&a, &a, &vp, &proj, &v, &world);
        D3DXVec3Project(&b, &b, &vp, &proj, &v, &world);
        e->ext.z = (float)fabs((b.z - a.z) * 0.5f);
        e->pos = out;
        e->pos.z = 1.0f - e->pos.z;
    }
    n = unknown18;
    if (!pool1.Reserve(n))
        return;
    items = (void **)pool1.Get(0);
    for (i = 0; i < unknown18; i++)
        items[i] = &p[i];
    unknown38 = unknown18;
    SortGroup(items, unknown18, 4, 0);
}

typedef int (*SORTFN)(void *a, void *b, void *ctx);
extern "C" int SortKeys(char *keys, char *data, int n, int w, int dw, SORTFN cmp, void *ctx); // 0x4c79f0 (sysinfo.cpp)
int CompareDepth(const void *a, const void *b, int *axis);   // 0x550bf0

// 0x550c40: sorts the n particles of items along the axis (1: x, 2: y, 4: z)
// and draws each group of them that overlaps none of the others; sorts the
// groups that overlap along the next axis (done: the axes that were tried).
void _ParticleManager::SortGroup(void **items, int n, unsigned int axis, int done)
{
    unsigned int half = axis >> 1;
    unsigned int next = axis * 2 % 7;
    float *f;
    float hi, h;
    int split, singles;
    int start, i;

    if (n <= 0)
        return;
    SortKeys((char *)items, 0, n, 4, 0, (SORTFN)CompareDepth, &half);
    f = (float *)items[0];
    hi = f[half + 5] + f[half + 2];
    split = 0;
    singles = 0;
    start = 0;
    for (i = 1; i < n; i++) {
        f = (float *)items[i];
        h = f[half + 2] + f[half + 5];
        if (f[half + 2] - f[half + 5] < hi) {
            split = 1;
            if (hi < h)
                hi = h;
        } else {
            if (split) {
                SortGroup(&items[start], i - start, next, axis);
            } else {
                DrawGroup(&items[i - 1], 1);
                singles++;
            }
            hi = h;
            split = 0;
            start = i;
        }
    }
    if (!split) {
        DrawGroup(&items[n - 1], 1);
        return;
    }
    if (!singles) {
        if ((axis | done) == 7)
            DrawGroup(items, n);
        else
            SortGroup(items, n, next, axis | done);
    } else {
        SortGroup(&items[start], n - start, next, axis);
    }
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

// An entry of pool2: the depth of a particle and the item of its emitter.
struct PTLDEPTH {
    float depth;
    int item;
};

// near (wave 5): the frame, the stack slots, the set of the inline calls
// and the code of PTLBOX::Add are retail's now (the locals a and b in the
// loop block, box in its two blocks, the dead Get calls at the end for the
// inline budget). Left: the registers of the first loop (retail loads n
// first, `mov 0xc(%ebp),%edx; test`, and stores p after the guard of the
// loop; it keeps count in esi after the inline Get calls), the operand
// order of b.x (retail loads pos.x first), and the registers of the second
// part.
// 0x550e00: draws the emitters of the n items (the particles of a group
// that does not overlap others) together: the depths of all their
// particles are sorted, and each run of particles of one emitter is drawn
// with one call. With the debug flag, it also draws the markers, the
// bounds of the emitters and the box of the group.
void _ParticleManager::DrawGroup(void **items, int n)
{
    PTLSORTITEM **p;
    PTLSORTITEM *s;
    PTLDEPTH *d;
    unsigned short *idx;
    int count;
    int i, j;
    int start;
    int cur;
    PTLBOX bounds;

    bounds.min.z = 1e15f;
    bounds.min.y = 1e15f;
    bounds.min.x = 1e15f;
    bounds.max.z = -1e15f;
    bounds.max.y = -1e15f;
    bounds.max.x = -1e15f;
    p = (PTLSORTITEM **)items;
    for (i = 0; i < n; i++, p++) {
        if ((*p)->unknown04)
            continue;
        count = (unsigned short)((_PtlEmitter *)(*p)->unknown00)->Depths(&pool2, pool2.elemsize, unknown6c);
        if (!pool3.Reserve(unknown6c + count))
            goto end;
        d = (PTLDEPTH *)pool2.Get(unknown6c);
        idx = (unsigned short *)pool3.Get(unknown6c);
        if (!d || !idx)
            goto end;
        for (j = 0; j < count; j++) {
            idx[j] = j;
            d[j].item = i;
        }
        unknown6c += count;
        D3DXVECTOR3 a, b;
        s = *p;
        a.x = s->pos.x - s->ext.x - 3.0f;
        a.y = s->pos.y - s->ext.y - 3.0f;
        b.x = s->pos.x + s->ext.x + 3.0f;
        b.y = s->ext.y + s->pos.y + 3.0f;
        a.z = s->pos.z;
        b.z = a.z;
        bounds.Add(&a);
        bounds.Add(&b);
    }
    if (!unknown6c)
        return;
    p = (PTLSORTITEM **)items;
    for (i = n; i > 0; i--, p++)
        (*p)->unknown04 = 1;
    d = (PTLDEPTH *)pool2.Get(0);
    idx = (unsigned short *)pool3.Get(0);
    if (!d || !idx)
        goto end;
    SortKeys((char *)d, (char *)idx, unknown6c, 8, 2, (SORTFN)CompareFloat, 0);
    cur = d[0].item;
    start = 0;
    if (n > 1) {
        for (j = 0; j < unknown6c; j++) {
            if (d[j].item != cur) {
                s = (PTLSORTITEM *)items[cur];
                ((_PtlEmitter *)s->unknown00)->Vf28(pass, &idx[start], j - start);
                s = (PTLSORTITEM *)items[cur];
                if (unknown26c) {
                    DrawMarker((PTLMARKER *)s);
                    PTLBOX box = *(PTLBOX *)&((_PtlEmitter *)s->unknown00)->unknownd4;
                    DrawBounds(&box, 0xffff0000);
                }
                start = j;
                cur = d[j].item;
            }
        }
        if (unknown26c)
            DrawBox(&bounds.min, &bounds.max, 0xffffff00);
    }
    s = (PTLSORTITEM *)items[cur];
    ((_PtlEmitter *)s->unknown00)->Vf28(pass, &idx[start], unknown6c - start);
    s = (PTLSORTITEM *)items[cur];
    if (unknown26c) {
        DrawMarker((PTLMARKER *)s);
        PTLBOX box = *(PTLBOX *)&((_PtlEmitter *)s->unknown00)->unknownd4;
        DrawBounds(&box, 0xffff0000);
    }
end:
    unknown6c = 0;
    {
        // Dead calls: they use the inline budget, and VC6 then calls
        // Reserve in the last inline Get only, as retail does.
        int t = 0;

        if (t) {
            pool3.Get(0);
            pool3.Get(0);
            pool3.Get(0);
            pool3.Get(0);
            pool3.Get(0);
            pool3.Get(0);
        }
    }
}

// 0x551330: a flat box at the marker.
#pragma auto_inline(off)
void _ParticleManager::DrawMarker(PTLMARKER *m)
{
    D3DXVECTOR3 lo = *(D3DXVECTOR3 *)&m->pos;
    D3DXVECTOR3 hi;

    lo.x -= m->w;
    lo.y -= m->h;
    hi = *(D3DXVECTOR3 *)&m->pos;
    hi.x += m->w;
    hi.y += m->h;
    DrawBox(&lo, &hi, 0xff00ff00);
}
#pragma auto_inline(on)

typedef _PtlEmitter *(*PTLFACTORY)(int a, _PtlParticleDef *def, int b);

// 0x5513a0: a new effect with an emitter for each particle definition.
_ParticleEffect *_PtlEffectDef::Create()
{
    _ParticleEffect *e;
    _PtlParticleDef *pd;
    PTLHANDLER *h;
    _PtlEmitter *em;

    if (!unknown14c)
        return 0;
    e = new _ParticleEffect(this, (_ParticleManager *)unknown04);
    for (pd = (_PtlParticleDef *)pdefs.GetFirst(1); pd; pd = (_PtlParticleDef *)pdefs.GetNext()) {
        h = (PTLHANDLER *)pd->unknown04;
        if (h) {
            em = ((PTLFACTORY)h->fn)((int)pd->mgr, pd, h->data);
            if (em)
                e->emitters.AddTail(em);
        }
    }
    return e;
}

// 0x5514a0: finds the particle definitions of the effect by their names.
int _PtlEffectDef::Vf08()
{
    int i;
    _ParticleDef *def;

    pdefs.RemoveAll();
    unknown14c = 0;
    for (i = 0; i < numdefs; i++) {
        def = ((_ParticleManager *)unknown04)->FindDef2(defnames[i]);
        if (!def) {
            ((_ParticleManager *)unknown04)->Log("UNRESOLVED: EFFDEF %s missing PARDEF %s",
                                                 Name(), defnames[i]);
            pdefs.RemoveAll();
            return 0;
        }
        if (!def->Vf08()) {
            pdefs.RemoveAll();
            return 0;
        }
        pdefs.AddTail(def);
    }
    unknown14c = 1;
    return 1;
}

// 0x5515a0
int _PtlEffectDef::Vf0c()
{
    return unknown14c;
}

// 0x5515b0: writes the definition to a definition file.
int _PtlEffectDef::Save(void *file)
{
    FILE *f = (FILE *)file;
    char *s;
    int i;

    fprintf(f, "\n[effectdef]\n{\n");
    fprintf(f, "\tid = %s;\n", name);
    for (i = 0; i < numdefs; i++) {
        if (unknown14c)
            s = ((_ParticleDef *)pdefs.GetNode(i)->data)->Name();
        else
            s = defnames[i];
        if (i == 0)
            fprintf(f, "\tpdefs = ");
        fprintf(f, "%s", s);
        if (i == numdefs - 1)
            fprintf(f, ";\n");
        else
            fprintf(f, ", ");
    }
    fprintf(f, "\n}\n");
    return 1;
}

// 0x551690: a copy of the effect definition with the name n, in the same
// manager: the names of its particle definitions, and the definitions
// themselves when they are resolved.
_ParticleDef *_PtlEffectDef::Clone(char *n)
{
    _PtlEffectDef *d = new _PtlEffectDef(n, (_ParticleManager *)unknown04);
    _ParticleDef *def;
    int i;

    if (!unknown14c) {
        for (i = 0; i < numdefs; i++) {
            strcpy(d->defnames[d->numdefs], defnames[i]);
            d->numdefs++;
            d->pdefs.RemoveAll();
            d->unknown14c = 0;
        }
    } else {
        for (def = (_ParticleDef *)pdefs.GetFirst(1); def; def = (_ParticleDef *)pdefs.GetNext()) {
            strcpy(d->defnames[d->numdefs], def->Name());
            d->numdefs++;
            if (d->unknown14c) {
                d->pdefs.AddTail(def);
                d->numdefs = d->pdefs.Count();
            }
        }
    }
    d->SetClass(GetClass());
    ((_ParticleManager *)unknown04)->defs.AddTail(d);
    return d;
}

// Four values (a rectangle, -1: none).
struct PTL4 {
    int a, b, c, d;
};


// 0x551910: the textures of the parts (a part of more than one frame has
// the files name_01.tga, name_02.tga, ...); frees the textures that they
// had before when nothing else uses them.
// near (size exact): the two stack slots of the inductions j + 1 and
// &tex[j] are exchanged. `d->parts[i]` in each place (not a pointer p)
// gives retail's registers; `j + 1 <= 9` gives its compare. Tried: other
// names of all locals, a local n = j + 1, ++j, `tex + j`, no local d.
void _PtlParticleDef::LoadPartTextures()
{
    char file[0x100];
    char num[0x20];
    PTLTEXREF *r;
    _ParticleManager *m;
    PTLPARTICLEDATA *d = (PTLPARTICLEDATA *)name;
    int i, j;

    for (i = 0; i < d->numparts; i++) {
        for (j = 0; j < d->parts[i].frames; j++) {
            r = d->parts[i].tex[j];
            if (r) {
                m = mgr;
                if (--r->refs == 0) {
                    m->texrefs.Remove(m->texrefs.Find(r));
                    delete r;
                }
            }
            strcpy(file, d->parts[i].texname);
            if (d->parts[i].frames > 1) {
                _strlwr(file);
                *strstr(file, ".tga") = 0;
                if (j + 1 <= 9)
                    sprintf(num, "_0%d.tga", j + 1);
                else
                    sprintf(num, "_%d.tga", j + 1);
                strcat(file, num);
            }
            d->parts[i].tex[j] = mgr->AddTexture(file, d->parts[i].format);
        }
    }
}

// 0x551aa0: the default values of the data of a particle definition; its
// four parts get the shared values.
// The order of the stores is the order that gives retail's code: VC6 puts
// the stores of one constant together, and the place of the first store
// of each constant sets the registers (docs/DFBHD.md).
void PtlDefaults(PTLPARTICLEDATA *d)
{
    PTL4 *r;
    int i;
    PTLPARTDEF *p;

    memset(d, 0, 0x123c);
    r = &PDF(d, PTL4, 0xe08);
    memset(r, -1, sizeof(PTL4));
    PDF(d, float, 0xce4) = 1.0f;
    PDF(d, float, 0xe1c) = 10.0f;
    PDF(d, float, 0xf28) = 10.0f;
    PDF(d, float, 0xe80) = 3.0f;
    PDF(d, float, 0xe24) = 2.0f;
    PDF(d, float, 0xf3c) = 50.0f;
    PDF(d, int, 0xce0) = 1;
    PDF(d, int, 0xe78) = 1;
    PDF(d, int, 0x88) = 1;
    PDF(d, float, 0xe90) = 1.0f;
    PDF(d, float, 0xf40) = 1.0f;
    PDF(d, float, 0xf44) = 1.0f;
    PDF(d, float, 0xf48) = 1.0f;
    for (i = 0; i < 4; i++) {
        p = &d->parts[i];
        PDF(p, PTL4, 0x2bc) = *r;
        p->unknown198 = PDF(d, int, 0xce4);
        PDF(p, int, 0x148) = PDF(d, int, 0xe90);
        PDF(p, int, 0x14c) = PDF(d, int, 0xe98);
        PDF(p, int, 0x2cc) = 1;
        PDF(p, int, 0x2d0) = 8;
        p->table0 = d->table6;
        p->table1 = d->table1;
        p->table2 = d->table2;
        p->table3 = d->table3;
        p->table4 = d->table4;
    }
}

// 0x551c60
int _PtlParticleDef::Vf0c()
{
    return (unknown1350 || !unknown88) && unknown1354 && unknown04;
}

extern "C" SNDSET *FindEffectSound(char *name);              // 0x55d310 (ptlfiles.cpp)

// 0x551c90: resolves the definition: the definition that it is made from
// (its name at +0x48), the tables of the definition and of its parts, and
// the sounds. Returns 1 when all of them are found.
// near: retail keeps this in edi (ours: esi) and pushes edi first. Tried
// (no change): d as a macro of name, the first if written the other way.
// Wave 6: nearcheck's CALL finding is an inline decision, not a wrong
// callee: retail expands FindDef2 and PtrList::First here and calls the
// copy of PtrList::Head (0x551c00); ours expands FindDef2 and calls First.
// The search loop written in this function (First(1), then a goto or a
// break when the name is found) gives this in edi and all but the head as
// retail (819 of 818 bytes), but VC6 then expands Head too; dead First(1)
// calls at the end (1, 3) do not make it a call. A static inline copy of
// the search calls First as FindDef2 does. The loop in this function also
// changes the code of Save below (the order of two reloads): the locals of
// an earlier function are part of the state that decides it.
int _PtlParticleDef::Vf08()
{
    PTLPARTICLEDATA *d = (PTLPARTICLEDATA *)name;
    PTLPARTDEF *p;
    int ok;
    int i;
    char (*names)[0x20];
    SNDSET **snd;

    if (!unknown88 || unknown1350)
        unknown1350 = 1;
    else {
        unknown134c = mgr->FindDef2(base);
        unknown1350 = unknown134c != 0;
    }
    ok = mgr->ResolveTable(&d->table5) && mgr->ResolveTable(&d->table1)
        && mgr->ResolveTable(&d->table2) && mgr->ResolveTable(&d->table3)
        && mgr->ResolveTable(&d->table4) && mgr->ResolveTable(&d->table6);
    for (i = 0; i < d->numparts; i++) {
        p = &d->parts[i];
        ok = ok && mgr->ResolveTable(&p->table1) && mgr->ResolveTable(&p->table2)
            && mgr->ResolveTable(&p->table3) && mgr->ResolveTable(&p->table4)
            && mgr->ResolveTable(&p->table0);
    }
    unknown1354 = ok;
    names = (char (*)[0x20])&PDF(d, char, 0xf6c);
    snd = &PDF(d, SNDSET *, 0x11ec);
    for (i = 0; i < 20; i++)
        if (names[i][0])
            snd[i] = FindEffectSound(names[i]);
    return unknown1350 && unknown1354;
}

void PtlDefaults(PTLPARTICLEDATA *d);

// The constructor of a particle definition (inline: Clone, ParseDefs).
inline _PtlParticleDef::_PtlParticleDef(_ParticleManager *m)
{
    new ((PTLPARTICLEDATA *)name) PTLPARTICLEDATA;
    unknown1350 = 0;
    unknown1354 = 0;
    unknown134c = 0;
    mgr = m;
    strcpy(classname, g_NoText);
    PtlDefaults((PTLPARTICLEDATA *)name);
}

// 0x552030: a copy of the definition with the name n, in the list of the
// particle definitions of the manager.
// near (384 of 381 bytes): the constructor of the data is a placement new
// here (retail has a
// member): a test of the address, and another order.
_ParticleDef *_PtlParticleDef::Clone(char *n)
{
    _PtlParticleDef *d = new _PtlParticleDef(mgr);
    _ParticleManager *m;

    memcpy(d->name, name, 0x123c);
    d->unknown04 = (DFINT)d->mgr->FindHandler(PDF(d, int, 0x8c), PDF(d, int, 0x90));
    d->SetName(n);
    d->SetClass(GetClass());
    m = mgr;
    d->LoadPartTextures();
    m->unknown104.AddTail(d);
    return d;
}

// The text of the flags of a table reference ("invert", "reverse").
static inline void TableFlagText(char *buf, int flags)
{
    if (flags == 1)
        strcpy(buf, " invert");
    else if (flags == 2)
        strcpy(buf, " reverse");
    else if (flags == 3)
        strcpy(buf, " invert reverse");
    else
        strcpy(buf, g_NoText);
}

// The name of a blend of a texture (the inverse of ParseBlend).
static inline char *BlendName(int blend)
{
    if (blend == 1)
        return "additive";
    if (blend == 0)
        return "blend";
    if (blend == 2)
        return "premult";
    if (blend == 3)
        return "bump";
    if (blend == 4)
        return "mod";
    if (blend == 5)
        return "mod2x";
    if (blend == 6)
        return "bumpadd";
    return "blend";
}

// 0x5521b0: writes the definition to a definition file.
// The details that make this identical: the two flag words have a local
// each (fl, mv); the count of the names is clamped with an if in a
// `while (1)` loop; a colour is a register local and its red byte is
// `(c >> 16) & 0xff` (VC6 stores c and reads the byte at +2); the vectors
// are read as members of a D3DXVECTOR3; g and q are local to the loop of
// the graphics. flip_rate is read through q (one dword before the
// colours): VC6 takes the second offset that is not zero of the pointers
// of the loop as the base of its pointer, and retail's base is the first
// colour (+0x2bc). The order of two reloads after each table block (`mov
// 0x8(%ebp),%edi; mov -0x4(%ebp),%esi`) changes with the locals of this
// function and with those of the functions before it (two more locals in
// Vf08 exchanged them): build this file again after such a change.
int _PtlParticleDef::Save(void *file)
{
    PTLFLAGNAME *t;
    int fl;
    int mv;
    FILE *f = (FILE *)file;
    int i;
    char *p;
    unsigned long c;
    char key[40];
    char buf[512];
    char pre[16];

    fprintf(f, "\n[particledef]\n{\n");
    fprintf(f, "id\t= %s;\n", name);
    if (PDF(this, int, 0x88))
        fprintf(f, "child_id\t= %s;\n", (char *)this + 0x48);
    fl = PDF(this, int, 0x8c);
    if (fl) {
        strcpy(buf, " ");
        i = 0;
        t = g_PtlFlagNames;
        while (1) {
            int n = g_NumPtlFlagNames;

            if (n >= 32)
                n = 32;
            if (i >= n)
                break;
            if (fl & t->mask) {
                strcat(buf, t->name);
                strcat(buf, " ");
            }
            i++;
            t++;
        }
        fprintf(f, "flags\t= %s;\n", buf);
    }
    mv = PDF(this, int, 0x90);
    if (mv) {
        strcpy(buf, " ");
        i = 0;
        t = g_PtlMoveNames;
        while (1) {
            int n = g_NumPtlMoveNames;

            if (n >= 32)
                n = 32;
            if (i >= n)
                break;
            if (mv & t->mask) {
                strcat(buf, t->name);
                strcat(buf, " ");
            }
            i++;
            t++;
        }
        fprintf(f, "move\t= %s;\n", buf);
    }
    fprintf(f, "lod\t= %5.3f;\n", PDF(this, float, 0x94));
    fprintf(f, "\n");
    fprintf(f, "\temit_dur\t= %5.3f;\n", PDF(this, float, 0xe24));
    fprintf(f, "\temit_dur_adj\t= %5.3f;\n", PDF(this, float, 0xe28));
    fprintf(f, "\temit_rate\t= %5.3f;\n", PDF(this, float, 0xe2c));
    fprintf(f, "\temit_rate_adj\t= %5.3f;\n", PDF(this, float, 0xe30));
    if (PDF(this, char, 0xe34)) {
        // Retail bug: the flags of scale_func (+0xee4), not those of this
        // table (+0xe74). See docs/RETAIL_BUGS.md.
#ifdef DFSRC_MODERN
        TableFlagText(buf, PDF(this, int, 0xe74));
#else
        TableFlagText(buf, PDF(this, int, 0xee4));
#endif
        fprintf(f, "\temit_rate_func\t= %s%s;\n", (char *)this + 0xe34, buf);
    }
    fprintf(f, "\temit_delay\t= %5.3f;\n", PDF(this, float, 0xe7c));
    fprintf(f, "\temit_burst\t= %d;\n", PDF(this, int, 0xe80));
    fprintf(f, "\temit_maxoverride\t= %d;\n", PDF(this, int, 0xe84));
    fprintf(f, "\temit_dur\t= %5.3f;\n", PDF(this, float, 0xe24));
    fprintf(f, "\ty_offset\t= %5.3f;\n", PDF(this, float, 0xe90));
    fprintf(f, "\tz_offset\t= %5.3f;\n", PDF(this, float, 0xe94));
    fprintf(f, "\temit_shape\t= %d;\n", PDF(this, int, 0xf58));
    fprintf(f, "\temit_shape_size\t= %5.3f, %5.3f, %5.3f;\n", PDF(this, D3DXVECTOR3, 0xf5c).x, PDF(this, D3DXVECTOR3, 0xf5c).y, PDF(this, D3DXVECTOR3, 0xf5c).z);
    fprintf(f, "\temit_shape_size_skip\t= %5.3f, %5.3f, %5.3f;\n", PDF(this, D3DXVECTOR3, 0xf68).x, PDF(this, D3DXVECTOR3, 0xf68).y, PDF(this, D3DXVECTOR3, 0xf68).z);
    fprintf(f, "\n");
    fprintf(f, "\tage\t= %5.3f;\n", PDF(this, float, 0xe88));
    fprintf(f, "\tage_adj\t= %5.3f;\n", PDF(this, float, 0xe8c));
    fprintf(f, "\talpha\t= %5.3f;\n", PDF(this, float, 0xcec));
        c = PDF(this, unsigned long, 0xe10);
        fprintf(f, "\tcolor1\t= %d, %d, %d;\n", (c >> 16) & 0xff, (c >> 8) & 0xff, c & 0xff);
        c = PDF(this, unsigned long, 0xe14);
        fprintf(f, "\tcolor2\t= %d, %d, %d;\n", (c >> 16) & 0xff, (c >> 8) & 0xff, c & 0xff);
        c = PDF(this, unsigned long, 0xe18);
        fprintf(f, "\tcolor3\t= %d, %d, %d;\n", (c >> 16) & 0xff, (c >> 8) & 0xff, c & 0xff);
        c = PDF(this, unsigned long, 0xe1c);
        fprintf(f, "\tcolor4\t= %d, %d, %d;\n", (c >> 16) & 0xff, (c >> 8) & 0xff, c & 0xff);
    fprintf(f, "\tbump_scale\t= %5.3f;\n", PDF(this, float, 0xe20));
    fprintf(f, "\tscale\t= %5.3f;\n", PDF(this, float, 0xe98));
    fprintf(f, "\tscale_adj\t= %5.3f;\n", PDF(this, float, 0xea0));
    if (PDF(this, char, 0xea4)) {
        TableFlagText(buf, PDF(this, int, 0xee4));
        fprintf(f, "\tscale_func\t= %s%s;\n", (char *)this + 0xea4, buf);
    }
    if (PDF(this, char, 0xcf0)) {
        TableFlagText(buf, PDF(this, int, 0xd30));
        fprintf(f, "\talpha_func\t= %s%s;\n", (char *)this + 0xcf0, buf);
    }
    if (PDF(this, char, 0xd38)) {
        TableFlagText(buf, PDF(this, int, 0xd78));
        fprintf(f, "\tred_func\t= %s%s;\n", (char *)this + 0xd38, buf);
    }
    if (PDF(this, char, 0xd80)) {
        TableFlagText(buf, PDF(this, int, 0xdc0));
        fprintf(f, "\tgreen_func\t= %s%s;\n", (char *)this + 0xd80, buf);
    }
    if (PDF(this, char, 0xdc8)) {
        TableFlagText(buf, PDF(this, int, 0xe08));
        fprintf(f, "\tblue_func\t= %s%s;\n", (char *)this + 0xdc8, buf);
    }
    fprintf(f, "\n");
    fprintf(f, "\torientation\t= %5.3f, %5.3f, %5.3f;\n", PDF(this, D3DXVECTOR3, 0xeec).x, PDF(this, D3DXVECTOR3, 0xeec).y, PDF(this, D3DXVECTOR3, 0xeec).z);
    fprintf(f, "\torientationadj\t= %5.3f, %5.3f, %5.3f;\n", PDF(this, D3DXVECTOR3, 0xef8).x, PDF(this, D3DXVECTOR3, 0xef8).y, PDF(this, D3DXVECTOR3, 0xef8).z);
    fprintf(f, "\tyaw_rot\t= %5.3f;\n", PDF(this, float, 0xf04));
    fprintf(f, "\tyaw_rot_adj\t= %5.3f;\n", PDF(this, float, 0xf08));
    fprintf(f, "\tpitch_rot\t= %5.3f;\n", PDF(this, float, 0xf0c));
    fprintf(f, "\tpitch_rot_adj\t= %5.3f;\n", PDF(this, float, 0xf10));
    fprintf(f, "\troll_rot\t= %5.3f;\n", PDF(this, float, 0xf14));
    fprintf(f, "\troll_rot_adj\t= %5.3f;\n", PDF(this, float, 0xf18));
    fprintf(f, "\tspeed\t= %5.3f;\n", PDF(this, float, 0xf38));
    fprintf(f, "\tspeed_adj\t= %5.3f;\n", PDF(this, float, 0xf3c));
    fprintf(f, "\telastic\t= %5.3f;\n", PDF(this, float, 0xf40));
    fprintf(f, "\tgravity\t= %5.3f;\n", PDF(this, float, 0xf44));
    fprintf(f, "\tgravity_mask\t= %5.3f, %5.3f, %5.3f;\n", PDF(this, D3DXVECTOR3, 0xf48).x, PDF(this, D3DXVECTOR3, 0xf48).y, PDF(this, D3DXVECTOR3, 0xf48).z);
    fprintf(f, "\tdrag\t= %5.3f;\n", PDF(this, float, 0xf54));
    fprintf(f, "\tspread\t= %5.3f;\n", PDF(this, float, 0xf30));
    fprintf(f, "\tspread_skip\t= %5.3f;\n", PDF(this, float, 0xf34));
    fprintf(f, "\torbitalspeed\t= %5.3f;\n", PDF(this, float, 0xf1c));
    fprintf(f, "\torbitalspeed_adj\t= %5.3f;\n", PDF(this, float, 0xf20));
    fprintf(f, "\torbital_axis\t= %5.3f, %5.3f, %5.3f;\n", PDF(this, D3DXVECTOR3, 0xf24).x, PDF(this, D3DXVECTOR3, 0xf24).y, PDF(this, D3DXVECTOR3, 0xf24).z);
#define GFX(type, off) (*(type *)(g + (off)))
    for (i = 0; i < PDF(this, int, 0xce8); i++) {
        unsigned long c;
        char *g = (char *)this + 0x98 + i * 0x314;
        unsigned long *q = (unsigned long *)(g + 0x2b8);

        fprintf(f, "\tgraphic%d =\t%s, %s;\n", i + 1, &GFX(char, 0), BlendName(GFX(int, 0x144)));
        sprintf(pre, "\tg%d_", i + 1);
        fprintf(f, pre);
        fprintf(f, "flip_frames\t= %d;\n", GFX(int, 0x2cc));
        fprintf(f, pre);
        fprintf(f, "flip_rate\t= %d;\n", q[6]);
        fprintf(f, pre);
        c = q[1];
        fprintf(f, "color1\t= %d, %d, %d;\n", (c >> 16) & 0xff, (c >> 8) & 0xff, c & 0xff);
        fprintf(f, pre);
        c = q[2];
        fprintf(f, "color2\t= %d, %d, %d;\n", (c >> 16) & 0xff, (c >> 8) & 0xff, c & 0xff);
        fprintf(f, pre);
        c = q[3];
        fprintf(f, "color3\t= %d, %d, %d;\n", (c >> 16) & 0xff, (c >> 8) & 0xff, c & 0xff);
        fprintf(f, pre);
        c = q[4];
        fprintf(f, "color4\t= %d, %d, %d;\n", (c >> 16) & 0xff, (c >> 8) & 0xff, c & 0xff);
        fprintf(f, pre);
        fprintf(f, "scale\t= %5.3f;\n", GFX(float, 0x148));
        fprintf(f, pre);
        fprintf(f, "scale_adj\t= %5.3f;\n", GFX(float, 0x14c));
        // Retail bug: the five tests read the names of the tables of the
        // definition, not those of the part. See docs/RETAIL_BUGS.md.
#ifdef DFSRC_MODERN
        if (GFX(char, 0x150)) {   // the table of the part
#else
        if (PDF(this, char, 0xea4)) {
#endif
            fprintf(f, pre);
            TableFlagText(buf, GFX(int, 0x190));
            fprintf(f, "scale_func\t= %s%s;\n", &GFX(char, 0x150), buf);
        }
#ifdef DFSRC_MODERN
        if (GFX(char, 0x19c)) {   // the table of the part
#else
        if (PDF(this, char, 0xcf0)) {
#endif
            fprintf(f, pre);
            TableFlagText(buf, GFX(int, 0x1dc));
            fprintf(f, "alpha_func\t= %s%s;\n", &GFX(char, 0x19c), buf);
        }
#ifdef DFSRC_MODERN
        if (GFX(char, 0x1e4)) {   // the table of the part
#else
        if (PDF(this, char, 0xd38)) {
#endif
            fprintf(f, pre);
            TableFlagText(buf, GFX(int, 0x224));
            fprintf(f, "red_func\t= %s%s;\n", &GFX(char, 0x1e4), buf);
        }
#ifdef DFSRC_MODERN
        if (GFX(char, 0x22c)) {   // the table of the part
#else
        if (PDF(this, char, 0xd80)) {
#endif
            fprintf(f, pre);
            TableFlagText(buf, GFX(int, 0x26c));
            fprintf(f, "green_func\t= %s%s;\n", &GFX(char, 0x22c), buf);
        }
#ifdef DFSRC_MODERN
        if (GFX(char, 0x274)) {   // the table of the part
#else
        if (PDF(this, char, 0xdc8)) {
#endif
            fprintf(f, pre);
            TableFlagText(buf, GFX(int, 0x2b4));
            fprintf(f, "blue_func\t= %s%s;\n", &GFX(char, 0x274), buf);
        }
    }
#undef GFX
    for (i = 0, p = (char *)this + 0xf74; i < 20; i++, p += 0x20) {
        if (*p) {
            sprintf(key, "collide_sound%d", i);
            fprintf(f, "%s\t= %s;\n", key, p);
        }
    }
    fprintf(f, "\n}\n");
    return 1;
}

// 0x5531b0
void PtlArray::Free()
{
    mem_HeapFree(heap, data);
}

// PtlArray::Get (0x5531c0) and PtlArray::Reserve (0x553230) are inline
// functions of particle.h. Get calls itself, thus VC6 expands it one time
// only and calls the copy at 0x5531c0 for the second level.

// 0x5532d0
_ParticleEffect::~_ParticleEffect()
{
    _PtlEmitter *em;

    if (fn)
        ((void (*)(_ParticleEffect *, WEAPON *))fn)(this, data);
    for (em = (_PtlEmitter *)emitters.GetFirst(1); em; em = (_PtlEmitter *)emitters.GetNext())
        delete em;
    emitters.RemoveAll();
    if (owner && this == *(_ParticleEffect **)((char *)owner + 0x230))
        *(_ParticleEffect **)((char *)owner + 0x230) = 0;
}

// 0x553420
void _ParticleEffect::SetCallback(DFINT f, WEAPON *d)
{
    fn = f;
    data = d;
}

// 0x553520: removes all the emitters (RemoveEmitter is inlined here).
void _ParticleEffect::Free()
{
    while (emitters.Count())
        RemoveEmitter(emitters.First(1));
}

// The sum of two vectors, one inline level deeper than operator+.
static inline D3DXVECTOR3 PtlVecAdd(const D3DXVECTOR3 &a, const D3DXVECTOR3 &b)
{
    return a + b;
}

// 0x5535a0: moves the emitters to pos. Retail calls the copy of the
// constructor D3DXVECTOR3(x, y, z) (0x5536a0) for the first sum only:
// that sum is one inline level deeper (PtlVecAdd), and the dead sums use
// the inline budget.
void _ParticleEffect::SetPos(D3DXVECTOR3 *pos)
{
    PtrNode *n;
    _PtlEmitter *em;

    for (n = emitters.First(1); n && !n->sentinel; n = n->next) {
        em = (_PtlEmitter *)n->data;
        D3DXVECTOR3 d = *pos - (D3DXVECTOR3 &)em->pos;
        (D3DXVECTOR3 &)em->pos = *pos;
        (D3DXVECTOR3 &)em->unknowne0 = PtlVecAdd(d, (D3DXVECTOR3 &)em->unknowne0);
        (D3DXVECTOR3 &)em->unknownd4 = d + (D3DXVECTOR3 &)em->unknownd4;
        // Dead sums for the inline budget (see docs/DFBHD.md).
        {
            int t = 0;

            if (t) {
                d = d + d;
                d = d + d;
                d = d + d;
                d = d + d;
            }
        }
    }
}

// 0x5536c0: the frame of the emitters that move with the effect: the
// direction vel (y of the frame), and its inverse.
void _ParticleEffect::SetVel(D3DXVECTOR3 *vel)
{
    PtrNode *n = emitters.First(1);
    D3DXVECTOR3 dir = *vel;
    D3DXVECTOR3 fwd;
    D3DXVECTOR3 right;
    D3DXVECTOR3 up;
    D3DXMATRIX m;
    float det;
    D3DXMATRIX inv;
    _PtlEmitter *em;
    char *def;

    D3DXMatrixIdentity(&m);
    D3DXVec3Normalize(&dir, &dir);
    D3DXVECTOR3 yaxis(0.0f, 1.0f, 0.0f);
    if ((float)fabs(D3DXVec3Dot(&dir, &yaxis)) != 1.0f) {
        fwd = dir;
        up.x = 0.0f;
        up.y = 0.0f;
        up.z = 1.0f;
        if (fwd.z == 1.0f) {
            up.y = -1.0f;
            up.z = 0.0f;
        }
        D3DXVec3Cross(&right, &dir, &up);
        D3DXVec3Normalize(&right, &right);
        D3DXVec3Cross(&up, &right, &fwd);
        D3DXVec3Normalize(&up, &up);
        m._11 = right.x;
        m._12 = right.y;
        m._13 = right.z;
        m._21 = fwd.x;
        m._22 = fwd.y;
        m._23 = fwd.z;
        m._31 = up.x;
        m._32 = up.y;
        m._33 = up.z;
    }
    D3DXMatrixInverse(&inv, &det, &m);
    for (; n && !n->sentinel; n = n->next) {
        em = (_PtlEmitter *)n->data;
        def = (char *)em->unknown04;
        if (*(int *)(def + 0x8c) & 0x10000) {
            *(PTLVEC3 *)((char *)em + 0x30) = *(PTLVEC3 *)vel;
            *(D3DXMATRIX *)((char *)em + 0x3c) = m;
            *(D3DXMATRIX *)((char *)em + 0x7c) = inv;
        }
        D3DXVec3TransformNormal((D3DXVECTOR3 *)((char *)em + 0xbc), (D3DXVECTOR3 *)(def + 0xf48),
            (D3DXMATRIX *)((char *)em + 0x3c));
    }
}

// 0x553940: turns the emitters that run.
void _ParticleEffect::SetDir(D3DXVECTOR3 *dir, D3DXVECTOR3 *up)
{
    PtrNode *n;
    _PtlEmitter *em;

    for (n = emitters.First(1); n && !n->sentinel; n = n->next) {
        em = (_PtlEmitter *)n->data;
        if (!em->stopped)
            em->Emit(dir, up, 0, 0, -1, 0, 0);
    }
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
void _ParticleEffect::RemoveEmitter(PtrNode *n)
{
    _PtlEmitter *e = (_PtlEmitter *)n->data;

    _ParticleManager *m;
    void *data;

    emitters.Remove(n);
    m = mgr;
    data = m->logdata;
    if (!m->logfn || m->logfn(m, 3, (char *)e, data)) {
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

extern "C" int SphereVisible(PSPHERE *s);                    // 0x55d260 (ptlfiles.cpp)

// The creator of the emitter of a definition (PTLHANDLER.fn).
typedef _PtlEmitter *(*PTLCREATEFN)(_ParticleManager *m, _ParticleDef *def, int data);

// A random number from -1 to 1.
#define PTLRANDOM2() (((rand() & 0x3ff) * (1.0f / 1023) - 0.5f) * 2.0f)

// Fields of the particle data and of the emitter as members (VC6 loads a
// member operand after the other operand of a sum; see docs/DFBHD.md).
struct PTLDATAF {
    char unknown00[0xe74];
    float delay;                                // +0xe74
};
struct PTLEMITF {
    char unknown00[0x128];
    float life;                                 // +0x128
    float lifevar;                              // +0x12c
    int unknown130;
    float gravity;                              // +0x134
    float drag;                                 // +0x138
};

// 0x553ae0: starts the emitter at the spawn s in the effect e: its place,
// its frames, the values of its definition (the duration, the rate, the
// gravity, the drag, the elasticity, the age), the number of its particles
// and their memory; the emitter of the child definition is started too.
// near (wave 5): the copies are retail's now (the copy to unknowne0
// through a pointer local, then the plain `unknownd4 = pos`), and the
// operand order of `dur + delay` and of the size of the memory (members
// of PTLDATAF and PTLEMITF in place of the PDF cast). Left: retail
// computes b (`fld 0x128; fadd 0x12c`) before the test of +0xe84 and
// removes it from the FPU stack in the else branch; ours computes it in
// the branch (`fld 0x12c; fadd 0x128`). Tried: `b *= t; b += 1.0f;`, a
// local for +0xe84 before b.
void _PtlEmitter::Start(PTLSPAWN *s, _ParticleEffect *e)
{
    PTLPARTICLEDATA *d;
    _PtlParticleDef *def;
    _PtlParticleDef *child;
    PTLHANDLER *h;
    _PtlEmitter *em;
    int i;
    int n;
    float dur;
    float rate;
    float a;
    float b;
    float t;
    unsigned char *tab;
    PTLSPAWN sp;
    int *fl;
    _ParticleEffect *eff;
    HEAP *hp;

    d = (PTLPARTICLEDATA *)((char *)unknown04 + 8);
    fl = &PDF(d, int, 0x84);
    for (i = 0; i < d->numparts; i++)
        if (!d->parts[i].format)
            *fl |= 0x4000000;
    unknown10 = (DFINT)e;
    unknown14 = 1;
    unknown104 = s->lod;
    stopped = s->unknown20;
    unknown120 = 0;
    PDF(this, char, 0x124) = 0;
    pos = s->pos;
    PDF(this, PTLVEC3, 0x24) = s->pos;
    {
        PTLVEC3 *v = &unknowne0;

        *v = pos;
    }
    unknownd4 = pos;
    if (PDF(d, int, 0x84) & 0x10000)
        PDF(this, PTLVEC3, 0x30) = s->dir;
    else
        PDF(this, D3DXVECTOR3, 0x30) = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
    D3DXMatrixIdentity(&PDF(this, D3DXMATRIX, 0x7c));
    D3DXMatrixIdentity(&PDF(this, D3DXMATRIX, 0x3c));
    if (PDF(d, int, 0xf40) == 0x3f800000 && PDF(d, int, 0xf48) == 0x3f800000 && PDF(d, int, 0xf44) == 0x3f800000)
        PDF(this, int, 0xcc) = 0;
    else
        PDF(this, int, 0xcc) = 1;
    carry = 0.0f;
    PDF(this, int, 0xc8) = -1;
    d = (PTLPARTICLEDATA *)((char *)unknown04 + 8);
    dur = PDF(d, float, 0xe20) * PTLRANDOM2() + PDF(d, float, 0xe1c);
    rate = PDF(d, float, 0xe28) * PTLRANDOM2() + PDF(d, float, 0xe24);
    PDF(this, float, 0x134) = PDF(d, float, 0xf3c) * (-9.8f / 100.0f);
    PDF(this, float, 0x138) = PDF(d, float, 0xf4c) * 0.01f;
    PDF(this, float, 0x13c) = 1.0f - PDF(d, float, 0xf38) * 0.01f;
    remaining = (int)(rate * dur) * PDF(d, int, 0xe78);
    if (PDF(d, int, 0x84) & 0x40000)
        remaining = 99999999;
    if (!unknown104)
        remaining = 99999999;
    def = (_PtlParticleDef *)unknown04;
    PDF(this, int, 0x114) = PDF(def, int, 0xe7c);
    tab = (unsigned char *)d->table5.table;
    if (tab)
        this->rate = 1.0f / (tab[0] * rate * 0.0078125f);
    else
        this->rate = 1.0f / rate;
    PDF(this, int, 0x128) = PDF(d, int, 0xe80);
    PDF(this, int, 0x12c) = PDF(d, int, 0xe84);
    PDF(this, float, 0x140) = -PDF(d, float, 0xe8c);
    PDF(this, int, 0x130) = PDF(d, int, 0xe18);
    PDF(this, float, 0x10c) = 256.0f / (dur + ((PTLDATAF *)d)->delay);
    unknown110 = -(PDF(d, float, 0xe74) / PDF(this, float, 0x10c));
    n = (int)s->scale;
    a = PDF(def, float, 0xe28) + PDF(def, float, 0xe24);
    t = PDF(def, float, 0xe30) + PDF(def, float, 0xe2c);
    if (PDF(def, int, 0xe78))
        t += t;
    b = ((PTLEMITF *)this)->life + ((PTLEMITF *)this)->lifevar;
    if (!PDF(def, int, 0xe84)) {
        a = a * t + 1.0f;
        b = b * t + 1.0f;
        if (a < b)
            b = a;
        unknownf4 = (int)(n * b) * PDF(def, int, 0xe80);
    } else
        unknownf4 = PDF(def, int, 0xe84);
    if (PDF(def, int, 0x88)) {
        child = (_PtlParticleDef *)def->unknown134c;
        h = (PTLHANDLER *)child->unknown04;
        eff = (_ParticleEffect *)unknown10;
        if (!h)
            em = 0;
        else
            em = ((PTLCREATEFN)h->fn)(child->mgr, child, h->data);
        eff->emitters.AddTail(em);
        unknown0c = (DFINT)em;
        if (!em->unknown14) {
            sp = *s;
            sp.scale = (float)unknownf4;
            sp.lod = 0;
            sp.unknown20 = 1;
            em->Start(&sp, (_ParticleEffect *)unknown10);
        }
    }
    unknownfc = Vf08();
    hp = (HEAP *)mgr->heap;
    buf = mem_HeapAlloc(hp, unknownfc * unknownf4, 0x10, 0, ((_ParticleDef *)unknown04)->Name());
    if (!buf) {
        mgr->Log("SYSTEM: %s could not alloc mem for %d particles", ((_ParticleDef *)unknown04)->Name(), unknownf4);
        unknownf4 = 0;
    } else
        mgr->Log("SYSTEM: %s Alloced mem for %d particles", ((_ParticleDef *)unknown04)->Name(), unknownf4);
    unknownf8 = 0;
    if (mgr->logfn)
        mgr->logfn(mgr, 2, (char *)this, mgr->logdata);
    unknownf0 = (int)buf + 0x48;
}

// 0x554000
int _PtlEmitter::Vf08()
{
    return unknown0c ? 0x54 : 0x48;
}

// The record of a particle that emits the particles of the child emitter.
struct PTLCHILDREC {
    float wait;                                 // +0x00, the time to the next one
    float rate;                                 // +0x04, the time between two
    int left;                                   // +0x08, the particles left
};

// 0x554010: moves the emitter on by dt: an emitter that is not visible
// is not moved (NOVISNOUPDATE); the colour of the light; the particles of
// the child emitter that each particle emits; the particles whose time
// ended (or that fell under the emitter) are removed. 0: ended.
int _PtlEmitter::Update(float dt)
{
    PTLPARTICLEDATA *d;
    PTLPARTICLEDATA *cd;
    _ParticleEffect *e;
    char *p;
    PTLCHILDREC *q;
    int i;
    int j;
    int k;
    int n;
    int table;
    int burst;
    int idx;
    int r;
    float t;
    float acc;
    PSPHERE sph;

    d = (PTLPARTICLEDATA *)((char *)unknown04 + 8);
    if (PDF(d, char, 0x84) & 1) {
        if (!unknownf8) {
            PTLVEC3 *v = &unknowne0;

            *v = pos;
            unknownd4 = pos;
        }
        e = (_ParticleEffect *)unknown10;
        if (!PDF(e, int, 0x64))
            goto hidden;
        ((PTLBOX *)&unknownd4)->Sphere(&sph);
        if (sph.radius == 0.0f)
            sph.radius = 0.01f;
        if (!SphereVisible(&sph)) {
hidden:
            return Vf38();
        }
    }
    if (PDF(d, int, 0x84) & 0x4000000) {
        if (PDF(unknown10, int, 0x1c))
            PDF(this, unsigned long, 0xc8) = mgr->ambient;
        else
            PDF(this, unsigned long, 0xc8) = mgr->light;
    } else
        PDF(this, unsigned long, 0xc8) = mgr->gain;
    if (unknown0c && unknownf8) {
        cd = (PTLPARTICLEDATA *)((char *)((_PtlEmitter *)unknown0c)->unknown04 + 8);
        p = (char *)buf;
        q = (PTLCHILDREC *)unknownf0;
        table = cd->table5.table != 0;
        burst = PDF(cd, int, 0x84) & 0x2000000;
        for (i = 0; i < unknownf8; i++) {
            if (q->left <= 0) {
                q = (PTLCHILDREC *)((char *)q + unknownfc);
                p += unknownfc;
                continue;
            }
            n = 0;
            t = dt;
            acc = 0.0f;
            while (t - q->wait > 0.0f) {
                t -= q->wait;
                if (table) {
                    idx = (int)((int)PDF(p, float, 0x30) * 0.0078125f) % 256;
                    q->wait = 1.0f / (((unsigned char *)cd->table5.table)[idx] * (1.0f / q->rate));
                } else
                    *(int *)&q->wait = *(int *)&q->rate;
                for (j = 0; j < PDF(cd, int, 0xe78); j++) {
                    ((_PtlEmitter *)unknown0c)->Emit((D3DXVECTOR3 *)(p + 0x18), (D3DXVECTOR3 *)(p + 0x24), t, acc, i, this, j > 0 && burst ? 1 : 0);
                    n++;
                }
                acc += q->rate;
            }
            if (!n) {
                q->wait -= t;
                q = (PTLCHILDREC *)((char *)q + unknownfc);
                p += unknownfc;
                continue;
            }
            q->left -= n;
            q = (PTLCHILDREC *)((char *)q + unknownfc);
            p += unknownfc;
        }
    }
    unknown120 = unknown120 > unknownf8 ? unknown120 : unknownf8;
    if (PDF(d, char, 0x84) & 2) {
        p = (char *)buf;
        for (k = 0; k < unknownf8; k++) {
            if (PDF(p, float, 0x10) < dt || PDF(p, float, 0x1c) < pos.y) {
                memcpy(p, (char *)buf + (unknownf8 - 1) * unknownfc, unknownfc);
                unknownf8--;
                k--;
            } else
                p += unknownfc;
        }
    } else {
        char *s = (char *)buf;

        for (k = 0; k < unknownf8; k++) {
            if (PDF(s, float, 0x10) < dt) {
                memcpy(s, (char *)buf + (unknownf8 - 1) * unknownfc, unknownfc);
                unknownf8--;
                k--;
            } else
                s += unknownfc;
        }
    }
    Move(dt);
    if (unknown104)
        Tick(dt);
    PDF(this, PTLVEC3, 0x24) = pos;
    unknown110 = dt * *(float *)&unknown10c + unknown110;
    r = Vf38();
    if (!r && unknown0c)
        ((_PtlEmitter *)unknown0c)->Stop();
    return r;
}

// 0x554450: the sphere around the box. Retail calls it in Update (0x554010)
// and has its code inline in Draw (0x555360): BoundSphere is the inline
// copy.
#pragma auto_inline(off)
void PTLBOX::Sphere(PSPHERE *s)
{
    D3DXVECTOR3 d;

    s->x = (min.x + max.x) * 0.5f;
    s->y = (min.y + max.y) * 0.5f;
    s->z = (min.z + max.z) * 0.5f;
    d = max - min;
    s->radius = (float)sqrt(d.x * d.x + d.y * d.y + d.z * d.z) * 0.5f;
}
#pragma auto_inline(on)

inline void PTLBOX::BoundSphere(PSPHERE *s)
{
    D3DXVECTOR3 d;

    s->x = (min.x + max.x) * 0.5f;
    s->y = (min.y + max.y) * 0.5f;
    s->z = (min.z + max.z) * 0.5f;
    d = max - min;
    s->radius = (float)sqrt(d.x * d.x + d.y * d.y + d.z * d.z) * 0.5f;
}



// The product of a vector and a number, one inline level deeper than
// operator*.
static inline D3DXVECTOR3 PtlVecScale(const D3DXVECTOR3 &a, float f)
{
    return a * f;
}

// A particle in the memory of an emitter (the first fields).
struct PTLPARTICLE {
    char unknown00[0x10];
    float life;                                 // +0x10, the time left
    PTLPARTDEF *part;                           // +0x14
    D3DXVECTOR3 pos;                            // +0x18
    D3DXVECTOR3 vel;                            // +0x24
    float age;                                  // +0x30, the index of the tables
    float agerate;                              // +0x34
    float size;                                 // +0x38
    float angle;                                // +0x3c
    float spin;                                 // +0x40
    int unknown44;
};

// 0x5544c0: moves the particles by dt ("move" 1: the gravity down; 2: the
// gravity to the emitter, through the gravity mask), with the drag; their
// age and their rotations; the bounds of the particles.
void _PtlEmitter::Move(float dt)
{
    PTLPARTICLE *p;
    int i;
    unsigned int move;
    float f;
    D3DXVECTOR3 *sc;
    PTLPARTICLEDATA *d;

    d = (PTLPARTICLEDATA *)((char *)unknown04 + 8);
    ((PTLBOX *)&unknownd4)->Clear();
    move = PDF(d, unsigned int, 0x88);
    if (move & 1) {
        p = (PTLPARTICLE *)buf;
        for (i = 0; i < unknownf8; i++) {
            p->pos.x = dt * p->vel.x + p->pos.x;
            p->pos.y = dt * p->vel.y + p->pos.y;
            p->pos.z = dt * p->vel.z + p->pos.z;
            p->vel.y = dt * ((PTLEMITF *)this)->gravity + p->vel.y;
            p->vel -= PtlVecScale(p->vel, dt * ((PTLEMITF *)this)->drag);
            p->unknown44 = 0;
            p->angle = dt * p->spin + p->angle;
            if (!(PDF(unknown04, char, 0x8c) & 4))
                p->life -= dt;
            p->age = dt * p->agerate + p->age;
            ((PTLBOX *)&unknownd4)->Add(&p->pos);
            p = (PTLPARTICLE *)((char *)p + unknownfc);
        }
    } else if (move & 2) {
        p = (PTLPARTICLE *)buf;
        for (i = 0; i < unknownf8; i++) {
            p->pos.x = dt * p->vel.x + p->pos.x;
            p->pos.y = dt * p->vel.y + p->pos.y;
            p->pos.z = dt * p->vel.z + p->pos.z;
            static PTLDVEC t;
            t.x = p->pos.x - pos.x;
            t.y = p->pos.y - pos.y;
            t.z = p->pos.z - pos.z;
            D3DXVec3Normalize((D3DXVECTOR3 *)&t, (D3DXVECTOR3 *)&t);
            if (PDF(this, int, 0xcc)) {
                sc = &PDF(unknown04, D3DXVECTOR3, 0xf48);
                D3DXVec3TransformNormal((D3DXVECTOR3 *)&t, (D3DXVECTOR3 *)&t, &PDF(this, D3DXMATRIX, 0x7c));
                t.x *= sc->x;
                t.y *= sc->y;
                t.z *= sc->z;
                D3DXVec3TransformNormal((D3DXVECTOR3 *)&t, (D3DXVECTOR3 *)&t, &PDF(this, D3DXMATRIX, 0x3c));
            }
            p->vel.x = t.x * dt * ((PTLEMITF *)this)->gravity + p->vel.x;
            p->vel.y = t.y * dt * ((PTLEMITF *)this)->gravity + p->vel.y;
            p->vel.z = t.z * dt * ((PTLEMITF *)this)->gravity + p->vel.z;
            p->vel -= p->vel * (dt * ((PTLEMITF *)this)->drag);
            p->unknown44 = 0;
            p->angle = dt * p->spin + p->angle;
            if (!(PDF(unknown04, char, 0x8c) & 4))
                p->life -= dt;
            p->age = dt * p->agerate + p->age;
            ((PTLBOX *)&unknownd4)->Add(&p->pos);
            p = (PTLPARTICLE *)((char *)p + unknownfc);
        }
    }
    // Dead products for the inline budget: retail calls the copy of the
    // constructor (0x5536a0) for the first product only (PtlVecScale is
    // one inline level deeper).
    {
        int t0 = 0;

        if (t0) {
            D3DXVECTOR3 z;

            z = z * dt;
            z = z * dt;
            z = z * dt;
            z = z * dt;
            z = z * dt;
            z = z * dt;
            z = z * dt;
            z = z * dt;
            z = z * dt;
            z = z * dt;
            z = z * dt;
            z = z * dt;
            z = z * dt;
            z = z * dt;
        }
    }
}

// A matrix with an empty destructor (the statics of Vf28 0x554960: their
// atexit destructors are 0x555150 and 0x555160).
struct PTLDMAT : D3DXMATRIX {
    ~PTLDMAT() {}
};

// The part of a particle.
#define PART(p) PDF(p, PTLPARTDEF *, 0x14)

// 0x554960: draws the particles idx[0..n-1] of the emitter (pass 0 only):
// for each one a quad that faces the view, turned by the angle of the
// particle, with the texture frame of its age. The tables of its part
// change its colour and its size; the light of the emitter changes the
// colour; a lit particle gets its normal as the diffuse colour. When the
// scale of the manager is below 1, only each step-th particle is drawn.
// near (42 bytes more): retail keeps the count in a stack slot; the
// statics of the colour block are not known.
void _PtlEmitter::Vf28(int pass, unsigned short *idx, int n)
{
    int cnt;
    unsigned short *ip;
    int vbase;
    PTLVERTEX *verts;
    int first;
    int remaining;
    PTLTEXREF *tex;
    int i;
    int flag;
    char c;
    int step;
    char *p;
    PTLVERTEX *v;
    unsigned short *ix;
    unsigned long color;
    int frame;
    int q;
    float h;
    PTLMATRIX view;

    if (pass)
        return;
    if (!unknownf8)
        return;
    verts = 0;
    ix = 0;
    vbase = 0;
    flag = PDF(unknown04, int, 0x8c) & 0x1000000;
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
    first = 0;
    remaining = cnt;
    ip = idx;
    for (i = 0; i < n; i++, ip++) {
        static PTLDMAT m;
        static PTLDMAT r;

        p = (char *)buf + *ip * unknownfc;
        c = *p;
        if (flag) {
            PDF(p, int, 0x10) = 0;
            if (unknownf0 && (PDF(unknown04, char, 0x8c) & 0x10))
                *(int *)((char *)unknownf0 + (p - (char *)buf) / unknownfc * unknownfc) = 0;
        }
        if ((unsigned char)c % step)
            continue;
        if (PDF(p, char, 4) & 0x20) {
            frame = 0;
            if (PDF(unknown04, int, 0x8c) & 0x200000)
                frame = (((unsigned int)p >> 3) + (unsigned int)p) % PART(p)->frames;
            frame -= (int)((float)(256.0f / PDF(p, float, 0x34) * PART(p)->unknown2d0 * PDF(p, float, 0x30)) * -0.015625);
            tex = PART(p)->tex[frame % PART(p)->frames];
        } else
            tex = PART(p)->tex[0];
        D3DXMatrixRotationZ(&r, PDF(p, float, 0x3c) * 0.017453292f);
        D3DXMatrixMultiply(&m, &r, (D3DXMATRIX *)&view);
        if (mgr->curTex != tex->tex) {
            mgr->SetTexture(tex->tex, remaining);
            mgr->Alloc(remaining, (void **)&verts, (void **)&ix, (short *)&vbase);
            vbase -= first;
        }
        v = verts;
        if (!v)
            return;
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
#undef PART

// 0x555170: moves the emitter on by dt: makes the emissions whose time
// has come (each part of the definition emits; the interval comes from the
// rate table of the definition when it has one). The time that is left
// is kept for the next call. (The first loop computes nothing that is
// used.)
// The count of each emission is emit_burst (+0xe78) and the flags are at
// +0x84 (not numparts and +0x7c: retail reads these).
void _PtlEmitter::Tick(float dt)
{
    PTLPARTICLEDATA *d;
    unsigned char *table;
    int n;
    int i;
    int more;
    float t;
    float k;
    float left;
    float count;
    float iv;

    dt += carry;
    n = remaining;
    d = (PTLPARTICLEDATA *)((char *)unknown04 + 8);
    count = (float)n;
    t = 0.0f;
    left = dt;
    k = 0.0f;
    iv = interval;
    if (PDF(d, int, 0x84) & 0x20000) {
        while ((int)count > 0) {
            left -= iv;
            if (left <= 0.0f)
                break;
            count -= PDF(d, int, 0xe78);
            iv = rate;
        }
    }
    while (remaining > 0 && dt - interval > 0.0f) {
        more = PDF(d, int, 0x84) & 0x2000000;
        for (i = 0; i < PDF(d, int, 0xe78); i++) {
            Emit((D3DXVECTOR3 *)&pos, (D3DXVECTOR3 *)&unknown24[0x30 - 0x24], dt - interval, t, -1, 0,
                 i > 0 && more ? 1 : 0);
            if (!(PDF(d, int, 0x84) & 0x40000))
                remaining--;
        }
        dt -= interval;
        table = (unsigned char *)d->table5.table;
        if (table)
            interval = 1.0f / ((1.0f / rate) * table[(int)unknown110 % 256] * 0.0078125f);
        else
            interval = rate;
        t += interval;
        k += 1.0f;
    }
    carry = dt;
}

static inline PTLSORTITEM *PtlNewItem(_ParticleManager *m)
{
    return (PTLSORTITEM *)m->pool0.Get(m->unknown18);
}

// 0x555360: the first pass of the draw: an emitter with particles whose
// bounds are seen goes into the list of the sorted pass (pool0).
void _PtlEmitter::Draw(int pass)
{
    PTLSORTITEM *item;
    _ParticleManager *m;

    if (pass || unknownf8 <= 0)
        return;
    {
        PSPHERE s;

        ((PTLBOX *)&unknownd4)->BoundSphere(&s);
        if (s.radius == 0.0f)
            s.radius = 0.01f;
        if (!SphereVisible(&s))
            return;
    }
    m = mgr;
    item = PtlNewItem(m);
    if (!item)
        return;
    item->unknown00 = (DFINT)this;
    item->unknown04 = 0;
    {
        PTLBOX box = *(PTLBOX *)&unknownd4;

        box.BoundSphere((PSPHERE *)&item->pos);
        {
            // Dead calls: they use the inline budget, and VC6 then calls
            // Reserve in the inline Get, as retail does.
            int t = 0;

            if (t) {
                box.BoundSphere((PSPHERE *)&item->pos);
                box.BoundSphere((PSPHERE *)&item->pos);
                box.BoundSphere((PSPHERE *)&item->pos);
            }
        }
    }
    m->unknown18++;
    GetInfo(&pass, 0, 0, 0);
    m->unknown78 += pass + 1;
}

// 0x555500: the depths of the particles in the view, to the elements start..
// of out (stride bytes apart); returns their number.
short _PtlEmitter::Depths(PtlArray *out, int stride, int start)
{
    PTLMATRIX *v = &mgr->view;
    char *d;
    char *p;
    int i;

    if (!out->Reserve(start + unknownf8))
        return 0;
    d = (char *)out->Get(start);
    if (!d)
        return 0;
    p = (char *)buf;
    for (i = 0; i < unknownf8; i++) {
        static PTLDVEC t;
        t.x = ((PTLVEC3 *)(p + 0x18))->x - v->m[12];
        t.y = ((PTLVEC3 *)(p + 0x18))->y - v->m[13];
        t.z = ((PTLVEC3 *)(p + 0x18))->z - v->m[14];
        *(float *)d = t.x * v->m[2] + t.z * v->m[10] + t.y * v->m[6];
        p += unknownfc;
        d += stride;
    }
    return unknownf8;
}

// A random number 0..1 and -1..1 (as in ptlfiles.cpp).
#define PTLRAND() ((rand() & 0x3ff) * (1.0f / 1023.0f))
#define PTLSIGNED() (2.0f * (PTLRAND() - 0.5f))

// A new particle of the emitter at pos (moved on by dt): a random part of
// the definition, its size, colour, life, angle and spin; its start in
// the shape of the emitter (1: a box, 2: a disc, 3: a cone); its velocity
// in the direction dir (e: the second form of the random direction). A
// particle of a source emitter (index) can give it its size, colour and
// angle. The emitter of a trail (unknown0c) gets the data of the
// particle. 0 when the emitter is full, or when the particle is dead at
// once (its life is not longer than a).

// 0x555680
// near (wave 5; 2802 bytes, retail 2919): retail calls
// D3DXVECTOR3::operator- (0x5561f0) and the constructor (0x5536a0) for w,
// which is not used; here they are inlined and removed. One inline level
// more (a - b in a function) with 0 to 48 dead products at the end does
// not give the calls. Done: the particle is a PTLPARTICLE (operand
// orders), the shape is an if chain (retail has no switch), d0 is the
// data pointer of the slot -0x8, pd the one of the random part, one
// `d =` before the test of e, the bounds with PTLBOX::Add. Left also:
// the slot of the part (retail: the slot of a, 0x18(%ebp)) and the order
// of `sign * +0xf0c`.
int _PtlEmitter::Emit(D3DXVECTOR3 *pos, D3DXVECTOR3 *dir, float a, float dt, int index,
                      _PtlEmitter *src, int e)
{
    char *sp;
    char *d;
    char *d0;
    int k;
    int r;
    PTLPARTICLE *p;
    PTLPARTICLEDATA *pd;
    char *rec;
    char *q;
    PTLPARTDEF *part;
    float sign;
    float size;
    float speed;
    float t;
    float u;
    float *ext;
    float *v3;
    int j;
    int age;
    int i;
    PTLCOLOR c;
    PTLCOLOR light;
    D3DXVECTOR3 v;
    D3DXVECTOR3 w;

    d0 = (char *)unknown04 + 8;
    sp = 0;
    if (index != -1)
        sp = (char *)src->buf + src->unknownfc * index;
    if (unknownf8 >= unknownf4)
        return 0;
    p = (PTLPARTICLE *)((char *)buf + unknownfc * unknownf8);
    memset(p, 0, unknownfc);
    pd = (PTLPARTICLEDATA *)((char *)unknown04 + 8);
    p->part = &pd->parts[rand() % pd->numparts];
    part = p->part;
    if (part->table1.table)
        PDF(p, int, 4) |= 1;
    if (part->table2.table)
        PDF(p, int, 4) |= 2;
    if (part->table3.table)
        PDF(p, int, 4) |= 4;
    if (part->table4.table)
        PDF(p, int, 4) |= 8;
    if (part->table0.table)
        PDF(p, int, 4) |= 0x10;
    if (part->frames > 1)
        PDF(p, int, 4) |= 0x20;
    if (part->format == 3)
        PDF(p, int, 4) |= 0x80;
    if (part->format == 6)
        PDF(p, int, 4) |= 0x80;
    part = p->part;
    d = (char *)unknown04 + 8;
    p->size = PTLSIGNED() * PDF(part, float, 0x14c) + PDF(part, float, 0x148);
    PDF(p, int, 8) = (int)(PDF(part, float, 0x198) * 255.0f) << 24 | PDF(part, int, 0x2bc + (rand() & 3) * 4);
    p->life = PTLSIGNED() * PDF(this, float, 0x12c) + PDF(this, float, 0x128);
    p->angle = PTLRAND() * PDF(d, float, 0xef8) + PDF(d, float, 0xeec);
    sign = (float)((rand() & 1) * 2 - 1);
    if (PDF(d, int, 0x84) & 0x800000)
        sign = 1.0f;
    p->age = 0.0f;
    p->spin = sign * PDF(d, float, 0xf0c) + PTLSIGNED() * PDF(d, float, 0xf10);
    p->agerate = 256.0f / p->life;
    p->pos = D3DXVECTOR3(0.0f, PDF(d, float, 0xe88), 0.0f);
    d = (char *)unknown04 + 8;
    v = D3DXVECTOR3(0.0f, PDF(d, float, 0xe88), 0.0f);
    p->pos = v;
    if (PDF(d, int, 0xf50) == 1) {
        k = rand() % 3;
        sign = 1.0f;
        if (!(PDF(d, int, 0x84) & 0x800000))
            sign = (float)((rand() & 1) * 2 - 1);
        PDF(p, float, 0x18 + k * 4) += sign * PDF(d, float, 0xf60 + k * 4) * 0.5f;
        ext = &PDF(d, float, 0xf54);
        v3 = &p->pos.x;
        for (j = 0; j < 3; j++, ext++, v3++) {
            if (j == k) {
                if (*v3 > 0.0f) {
                    r = rand() & 0x3ff;
                    *v3 = (ext[0] - ext[3]) * (r * (1.0f / 1023.0f)) * 0.5f + *v3;
                } else {
                    r = rand() & 0x3ff;
                    *v3 = *v3 - (ext[0] - ext[3]) * (r * (1.0f / 1023.0f)) * 0.5f;
                }
            } else {
                r = rand() & 0x3ff;
                *v3 = 2.0f * (r * (1.0f / 1023.0f) - 0.5f) * ext[0] * 0.5f + *v3;
            }
        }
    } else if (PDF(d, int, 0xf50) == 3) {
        RandomDir2(&v, *dir, 90.0f, 90.0f);
        v.x = ((PDF(d, float, 0xf54) - PDF(d, float, 0xf60)) * PTLRAND() + PDF(d, float, 0xf60)) * v.x;
        v.z = ((PDF(d, float, 0xf5c) - PDF(d, float, 0xf68)) * PTLRAND() + PDF(d, float, 0xf68)) * v.z;
        sign = 1.0f;
        p->pos.x += v.x;
        p->pos.z += v.z;
        if (!(PDF(d, int, 0x84) & 0x800000))
            sign = (float)((rand() & 1) * 2 - 1);
        p->pos.y += ((PDF(d, float, 0xf58) - PDF(d, float, 0xf64)) * PTLRAND() + PDF(d, float, 0xf64)) * sign;
    } else if (PDF(d, int, 0xf50) == 2) {
        RandomDir2(&v, *dir, 360.0f, 0.0f);
        v.x = ((PDF(d, float, 0xf54) - PDF(d, float, 0xf60)) * PTLRAND() + PDF(d, float, 0xf60)) * v.x;
        v.y = ((PDF(d, float, 0xf58) - PDF(d, float, 0xf64)) * PTLRAND() + PDF(d, float, 0xf64)) * v.y;
        v.z = ((PDF(d, float, 0xf5c) - PDF(d, float, 0xf68)) * PTLRAND() + PDF(d, float, 0xf68)) * v.z;
        p->pos.x += v.x;
        p->pos.y += v.y;
        p->pos.z += v.z;
    }
    d = (char *)unknown04 + 8;
    if (!e) {
        RandomDir2(&p->vel, *dir, PDF(d, float, 0xf28), PDF(d, float, 0xf2c));
        speed = PTLSIGNED() * PDF(d, float, 0xf34) + PDF(d, float, 0xf30);
        D3DXVECTOR3 up(0.0f, 1.0f, 0.0f);
        p->vel *= speed;
        w = p->vel - up;
    } else {
        RandomDir(&p->vel, *dir, PDF(d, float, 0xf28), PDF(d, float, 0xf2c));
        speed = PTLSIGNED() * PDF(d, float, 0xf34) + PDF(d, float, 0xf30);
        p->vel *= speed;
        w = *dir - D3DXVECTOR3(0.0f, 1.0f, 0.0f);
    }
    *(char *)p = unknown124[0];
    unknown124[0]++;
    p->pos += *pos;
    p->life -= dt;
    p->age = dt * p->agerate;
    if (sp) {
        size = p->size;
        if (PDF(d0, int, 0x84) & 0xe0) {
            size = PDF(sp, float, 0x38);
            c = PDF(sp, PTLCOLOR, 8);
            part = PDF(sp, PTLPARTDEF *, 0x14);
            age = (int)PDF(sp, float, 0x30);
            i = age % 256;
            if (PDF(sp, int, 4)) {
                if (PDF(sp, char, 4) & 1)
                    c.a = c.a * ((unsigned char *)part->table1.table)[i] >> 8;
                if (PDF(sp, char, 4) & 2)
                    c.r = c.r * ((unsigned char *)part->table2.table)[i] >> 8;
                if (PDF(sp, char, 4) & 4)
                    c.g = c.g * ((unsigned char *)part->table3.table)[i] >> 8;
                if (PDF(sp, char, 4) & 8)
                    c.b = c.b * ((unsigned char *)part->table4.table)[i] >> 8;
                if (PDF(sp, char, 4) & 0x10) {
                    t = PDF(sp, float, 0x30) - (float)age;
#ifdef DFSRC_MODERN
                    // t to the next entry (RETAIL_BUGS.md)
                    size = size * (((unsigned char *)part->table0.table)[i + 1] * t
                                 + ((unsigned char *)part->table0.table)[i] * (1.0f - t)) * 0.0078125f;
#else
                    size = size * (((unsigned char *)part->table0.table)[i + 1] * (1.0f - t)
                                 + ((unsigned char *)part->table0.table)[i] * t) * 0.0078125f;
#endif
                }
            }
            light = PDF(this, PTLCOLOR, 0xc8);
            c.r = c.r * light.r >> 8;
            c.g = c.g * light.g >> 8;
            c.b = c.b * light.b >> 8;
        }
        if (PDF(d0, char, 0x84) & 0x20)
            p->size = size;
        if (PDF(d0, char, 0x84) & 0x80)
            PDF(p, PTLCOLOR24, 8).a = ((PTLCOLOR24 *)&c)->a;
        if (PDF(d0, char, 0x84) & 0x40)
            PDF(p, PTLCOLOR24, 8).rgb = ((PTLCOLOR24 *)&c)->rgb;
        if (PDF(d0, int, 0x84) & 0x100000)
            PDF(p, int, 0x3c) = PDF(sp, int, 0x3c);
    }
    if (unknown0c) {
        q = *(char **)((char *)unknown0c + 4);
        rec = (char *)unknownf0 + unknownf8 * unknownfc;
        t = PTLSIGNED() * PDF(q, float, 0xe30) + PDF(q, float, 0xe2c);
        u = PTLSIGNED() * PDF(q, float, 0xe28) + PDF(q, float, 0xe24);
        PDF(rec, int, 0) = PDF(q, int, 0xe7c);
        PDF(rec, float, 4) = 1.0f / t;
        PDF(rec, int, 8) = (int)(u * t);
        if (PDF(d0, char, 0x84) & 0x10) {
            PDF(rec, int, 0) = PDF(p, int, 0x10);
            PDF(rec, int, 8) = PDF(q, int, 0xe80);
        }
    }
    if (a >= p->life && p->life >= 0.0f)
        return 0;
    unknownf8++;
    ((PTLBOX *)&unknownd4)->Add(&p->pos);
    return 1;
}

// 0x556220: a direction for a new particle: a random angle up to spread
// (in degrees, at least skip) from the axis dir, turned around it by a
// step of a full turn for each of the particles (the field +0xe80 of the
// definition); the axis is then turned from up onto dir.
// near (807 bytes, retail 769): wave 4 gave retail's constant (the float
// 6.2831855 as a double), the local for the angle (retail keeps it in the
// slot of skip) and the place of the constructor of v. Left: retail's
// frame is 0x100 (ours has 12 bytes more: retail does not store `up`; it
// computes the dot product as `fld 1.0; fld st(0); fadd dir.x`), and it
// stores the two constant values of axis directly, without a temporary.
// RandomDir2 (0x556540) has the same differences.
void _PtlEmitter::RandomDir(D3DXVECTOR3 *out, D3DXVECTOR3 dir, float spread, float skip)
{
    float r;
    float spin;
    D3DXVECTOR3 up(0.0f, 1.0f, 0.0f);
    D3DXVECTOR3 d;
    D3DXVECTOR3 axis;
    D3DXVECTOR3 c;
    D3DXMATRIX m;
    D3DXMATRIX rx;
    D3DXMATRIX ry;

    r = (rand() & 0x3ff) * (1.0f / 1023);
    rand();
    skip *= 0.017453292f;
    spin = (float)(1.0f / PDF(unknown04, int, 0xe80) * (double)6.2831855f + PDF(this, float, 0xd0));
    D3DXVECTOR3 v(0.0f, 1.0f, 0.0f);
    PDF(this, float, 0xd0) = spin;
    D3DXMatrixRotationX(&rx, (spread * 0.017453292f - skip) * r + skip);
    D3DXMatrixRotationY(&ry, spin);
    D3DXVec3TransformNormal(&v, &v, &rx);
    D3DXVec3TransformNormal(&v, &v, &ry);
    *out = v;
    D3DXVec3Normalize(&dir, &dir);
    if (dir.z * dir.z + dir.y * dir.y + dir.x * dir.x < 0.99f)
        dir = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
    if (D3DXVec3Dot(&up, &dir) == 1.0f)
        return;
    D3DXMatrixIdentity(&m);
    d = dir;
    axis = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
    if (dir.z == 1.0f)
        axis = D3DXVECTOR3(0.0f, -1.0f, 0.0f);
    D3DXVec3Cross(&c, &d, &axis);
    D3DXVec3Normalize(&c, &c);
    D3DXVec3Cross(&axis, &c, &d);
    D3DXVec3Normalize(&axis, &axis);
    m._11 = c.x;
    m._12 = c.y;
    m._13 = c.z;
    m._21 = d.x;
    m._22 = d.y;
    m._23 = d.z;
    m._31 = axis.x;
    m._32 = axis.y;
    m._33 = axis.z;
    D3DXVec3TransformNormal(&v, out, &m);
    *out = v;
}

// 0x556530
void _PtlEmitter::Stop()
{
    remaining = 0;
}

// 0x556540: the same as RandomDir with a random turn around the axis.
void _PtlEmitter::RandomDir2(D3DXVECTOR3 *out, D3DXVECTOR3 dir, float spread, float skip)
{
    float r;
    D3DXVECTOR3 up(0.0f, 1.0f, 0.0f);
    D3DXVECTOR3 d;
    D3DXVECTOR3 axis;
    D3DXVECTOR3 c;
    D3DXMATRIX m;
    D3DXMATRIX rx;
    D3DXMATRIX ry;
    float spin;


    r = (rand() & 0x3ff) * (1.0f / 1023);
    skip *= 0.017453292f;
    spin = (float)((rand() & 0x3ff) * (1.0f / 1023)) * 6.2831855f;
    D3DXVECTOR3 v(0.0f, 1.0f, 0.0f);
    PDF(this, float, 0xd0) = spin;
    D3DXMatrixRotationX(&rx, (spread * 0.017453292f - skip) * r + skip);
    D3DXMatrixRotationY(&ry, spin);
    D3DXVec3TransformNormal(&v, &v, &rx);
    D3DXVec3TransformNormal(&v, &v, &ry);
    *out = v;
    D3DXVec3Normalize(&dir, &dir);
    if (dir.z * dir.z + dir.y * dir.y + dir.x * dir.x < 0.99f)
        dir = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
    if (D3DXVec3Dot(&up, &dir) == 1.0f)
        return;
    D3DXMatrixIdentity(&m);
    d = dir;
    axis = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
    if (dir.z == 1.0f)
        axis = D3DXVECTOR3(0.0f, -1.0f, 0.0f);
    D3DXVec3Cross(&c, &d, &axis);
    D3DXVec3Normalize(&c, &c);
    D3DXVec3Cross(&axis, &c, &d);
    D3DXVec3Normalize(&axis, &axis);
    m._11 = c.x;
    m._12 = c.y;
    m._13 = c.z;
    m._21 = d.x;
    m._22 = d.y;
    m._23 = d.z;
    m._31 = axis.x;
    m._32 = axis.y;
    m._33 = axis.z;
    D3DXVec3TransformNormal(&v, out, &m);
    *out = v;
}


// 0x556850
int _PtlEmitter::Vf38()
{
    return (remaining > 0 && (unknown110 < 256.0f || !unknown104)) || unknownf8 > 0;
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
            *b = remaining;
    } else {
        if (b)
            *b = 0;
    }
}

// 0x5568e0: a copy of the table with another name (slot +0x1c of the
// vtable).
_ParticleDef *_PtlTableDef::Clone(char *n)
{
    _PtlTableDef *t = new _PtlTableDef(this, 0, mgr);

    t->SetName(n);
    t->SetClass(GetClass());
    mgr->tables.AddTail(t);
    return t;
}

// 0x556a00: writes the table to a definition file.
int _PtlTableDef::Save(void *file)
{
    FILE *f = (FILE *)file;
    char key[0x10];
    int i, j;

    if (!flags) {
        fprintf(f, "\n[tabledef]\n{\n");
        fprintf(f, "\tid = %s;\n", name);
        for (i = 0; i < 32; i++) {
            sprintf(key, "tl%d", i + 1);
            fprintf(f, "\t%s = ", key);
            for (j = 0; j < 8; j++) {
                fprintf(f, "%u", data[i * 8 + j]);
                if (j < 7)
                    fprintf(f, ", ");
            }
            fprintf(f, ";\n");
        }
        fprintf(f, "\n}\n");
    }
    return 1;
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

// 0x556b90: the blend of a texture by its name.
int ParseBlend(char *s)
{
    if (strstr(s, "additive"))
        return 1;
    if (strstr(s, "blend"))
        return 0;
    if (strstr(s, "premult"))
        return 2;
    if (strstr(s, "bump"))
        return 3;
    if (strstr(s, "mod"))
        return 4;
    if (strstr(s, "mod2x"))
        return 5;
    return strstr(s, "bumpadd") ? 6 : 0;
}

// 0x556c50
PtlTexture::~PtlTexture()
{
    Release();
    if (data)
        delete data;
}

// 0x556c80: a place for the texture r in the atlas: the column x with the
// lowest free space where r fits, from the left. The texture r gets its
// coordinates in the atlas, and the free space of its columns goes up.
// The test of the fit keeps the lowest height of all the columns that it
// looked at, not of the columns under r (a retail bug).
// near: the registers (retail keeps this in ebx, r in edx and best in ecx
// with r's stack slot as its home; here best stays in the slot). Tried:
// `kind == r->format` and `top >= heights[j]` (retail's compare forms,
// but the same registers), other orders of the set-up assignments.
int PtlTexture::Place(PTLTEXREF *r)
{
    int room;
    int best;
    int top;
    int end;
    int x;
    int j;
    int h;
    float s;

    if (r->format == kind) {
        room = width - r->height;
        if (room >= 0) {
            top = width;
            best = -1;
            end = width - r->width;
            for (x = 0; x < end; x++) {
                for (j = x; j < x + r->width; j++) {
                    if (heights[j] <= top)
                        top = heights[j];
                    if (top > room) {
                        x = j + 1;
                        goto next;
                    }
                }
                if (best == -1)
                    best = x;
                if (heights[x] < heights[best] && heights[best] < room)
                    best = x;
next:
                ;
            }
            if (best != -1) {
                s = 1.0f / (float)width;
                r->scale = s * 2.5;
                r->u = (float)best * s;
                r->v = (float)heights[best] * s;
                r->u2 = (float)(best + r->width) * s;
                r->v2 = (float)(heights[best] + r->height) * s;
                h = heights[best];
                for (j = 0; j < r->width; j++)
                    heights[best + j] = r->height + h;
                r->tex = this;
                return 1;
            }
        }
    }
    return 0;
}

// 0x556e00
void PtlTexture::Release()
{
    if (tex)
        Ghw_DestroyTexture(tex);
    tex = 0;
}

// GLib2's descriptor of the texture stages of a material (glib.h).
struct GSTAGE {
    DWORD state[9];
};
struct GSTAGEDESC {
    DWORD color[4];             // +0x00
    GSTAGE stage0;              // +0x10
    GSTAGE stage1;              // +0x34
    GSTAGE stage2;              // +0x58
    GSTAGE stage3;              // +0x7c
    DWORD value;                // +0xa0
};
class GMaterial {
public:
    void Set44(BYTE *v);                                        // 0x5b2780 (glib.h)
};
GTexture *Ghw_CreateTexture(const char *name, void *data, int width, int height,
                            int unused, DWORD flags);           // 0x5a9940 (glib.h)
GMaterial *Ghw_NewStageMaterial(GTexture *t, GSTAGEDESC *desc, int pass); // 0x5ab620 (glib.h)
GMaterial *Ghw_NewStageMaterial2(GTexture *t, GTexture *t2, GSTAGEDESC *desc,
                                 int pass);                     // 0x5ab760 (glib.h)
void PtlNormalMap(unsigned long *p, int w, int h, float s);

int g_PtlPages;                                              // 0xe91c48

// 0x556e20: the texture and the material of the atlas from its pixels.
// The bump blends (3 and 6) make the pixels a map of the normals first,
// and their material has a second stage.
// near: retail shares more of the stores of the cases (the scheduler gives
// each case its own order here).
void PtlTexture::Create(int *pixels)
{
    char name[0x40];
    GSTAGEDESC desc;

    g_PtlPages++;
    sprintf(name, "ParticlePage&%d%d", this, g_PtlPages);
    if (kind == 3 || kind == 6)
        PtlNormalMap((unsigned long *)pixels, width, width, 0.125f);
    tex = Ghw_CreateTexture(name, pixels, width, width, 1, 0x180000);
    memset(&desc, 0, sizeof(desc));
    desc.color[0] = 1;
    switch (kind) {
    case 0:
        desc.color[3] = 1;
        desc.color[2] = 6;
        desc.color[1] = 5;
        desc.color[0] = 1;
        desc.stage0.state[4] = 4;
        desc.stage0.state[6] = 2;
        desc.stage0.state[7] = 0;
        desc.stage0.state[0] = 4;
        desc.stage0.state[2] = 2;
        desc.stage0.state[3] = 0;
        break;
    case 1:
        desc.color[3] = 1;
        desc.color[2] = 2;
        desc.color[1] = 2;
        desc.color[0] = 1;
        desc.stage0.state[4] = 4;
        desc.stage0.state[6] = 2;
        desc.stage0.state[7] = 0;
        desc.stage0.state[0] = 4;
        desc.stage0.state[2] = 2;
        desc.stage0.state[3] = 0;
        break;
    case 2:
        desc.color[3] = 1;
        desc.color[2] = 6;
        desc.color[1] = 2;
        desc.color[0] = 1;
        desc.stage0.state[4] = 4;
        desc.stage0.state[6] = 2;
        desc.stage0.state[7] = 0;
        desc.stage0.state[0] = 4;
        desc.stage0.state[2] = 2;
        desc.stage0.state[3] = 0;
        break;
    case 3:
        desc.color[3] = 1;
        desc.color[2] = 6;
        desc.color[1] = 5;
        desc.color[0] = 2;
        desc.stage0.state[4] = 0x18;
        desc.stage0.state[6] = 2;
        desc.stage0.state[7] = 0;
        desc.stage0.state[0] = 0x18;
        desc.stage0.state[2] = 2;
        desc.stage0.state[3] = 0;
        desc.stage1.state[4] = 3;
        desc.stage1.state[6] = 2;
        desc.stage1.state[7] = 1;
        desc.stage1.state[0] = 4;
        desc.stage1.state[2] = 2;
        desc.stage1.state[3] = 0;
        mat = Ghw_NewStageMaterial2(tex, tex, &desc, 0x10000);
        mat->Set44(0);
        return;
    case 4:
        desc.color[3] = 1;
        desc.color[2] = 1;
        desc.color[1] = 9;
        desc.color[0] = 1;
        desc.stage0.state[4] = 4;
        desc.stage0.state[6] = 2;
        desc.stage0.state[7] = 0;
        desc.stage0.state[0] = 4;
        desc.stage0.state[2] = 2;
        desc.stage0.state[3] = 0;
        break;
    case 5:
        desc.color[3] = 1;
        desc.color[2] = 3;
        desc.color[1] = 9;
        desc.color[0] = 1;
        desc.stage0.state[4] = 4;
        desc.stage0.state[6] = 2;
        desc.stage0.state[7] = 0;
        desc.stage0.state[0] = 4;
        desc.stage0.state[2] = 2;
        desc.stage0.state[3] = 0;
        break;
    case 6:
        desc.color[3] = 1;
        desc.color[2] = 2;
        desc.color[1] = 5;
        desc.color[0] = 2;
        desc.stage0.state[4] = 0x18;
        desc.stage0.state[6] = 2;
        desc.stage0.state[7] = 0;
        desc.stage0.state[0] = 0x18;
        desc.stage0.state[2] = 2;
        desc.stage0.state[3] = 0;
        desc.stage1.state[4] = 3;
        desc.stage1.state[6] = 2;
        desc.stage1.state[7] = 1;
        desc.stage1.state[0] = 4;
        desc.stage1.state[2] = 2;
        desc.stage1.state[3] = 0;
        mat = Ghw_NewStageMaterial2(tex, tex, &desc, 0x10000);
        mat->Set44(0);
        return;
    }
    mat = Ghw_NewStageMaterial(tex, &desc, 0x20000);
    mat->Set44(0);
}

// The scale of the normals of PtlNormalMap (0x612024).
static const float g_PtlNormalScale[1] = { 1.0f };

// 0x557060: makes the w x h pixels p (their blue byte a height) a map of
// the normals (x in red, y in green, z in blue; alpha stays); the edges
// wrap. s is the scale of the heights.
// near (wave 5): the sum is `n = a; n += b;` (retail's counters x - 1
// and y - 1 come from it), and retail multiplies n by a 1.0 that it reads
// from the .rdata of this file (0x612024, between the vtables; not the
// shared literal 1.0). Left: retail does `fld n.x; fmul k` (ours loads k
// first); retail stores the second product of each vector in a float
// slot before it negates it (the frame is 0x58, ours 0x4c); the
// registers of w and h at the start and at the end of the rows.
// Tried: 0.99999999f, 0.99999999 and `n /= 1.0f` (VC6 folds them or
// copies n); an extern const float (VC6 loads it one time); the three
// products written out; float locals for the products (no change).
void PtlNormalMap(unsigned long *p, int w, int h, float s)
{
    unsigned long *out = new unsigned long[w * h];
    int x, y;
    int c;
    int r, g, b;
    int i;
    float fx, fy;
    D3DXVECTOR3 n;

    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            c = p[y * w + x] & 0xff;
            fx = (int)((p[y * w + (x + 1 & w - 1)] & 0xff) - c) * s;
            fy = (int)((p[(y - 1 & h - 1) * w + x] & 0xff) - c) * s;
            n = D3DXVECTOR3(-fx, -fy, 1.0f);
            fx = (c - (int)(p[y * w + (x - 1 & w - 1)] & 0xff)) * s;
            fy = (c - (int)(p[(y + 1 & h - 1) * w + x] & 0xff)) * s;
            n += D3DXVECTOR3(-fx, -fy, 1.0f);
            D3DXVec3Normalize(&n, &n);
            n *= g_PtlNormalScale[0];
            r = (int)((n.x + 1.0f) * 127.5f);
            g = (int)((n.y + 1.0f) * 127.5f);
            b = (int)((n.z + 1.0f) * 127.5f);
            if (r < 0)
                r = 0;
            else if (r > 0xff)
                r = 0xff;
            if (g < 0)
                g = 0;
            else if (g > 0xff)
                g = 0xff;
            if (b < 0)
                b = 0;
            else if (b > 0xff)
                b = 0xff;
            out[y * w + x] = (p[y * w + x] & 0xff000000) + (((r << 8) + g) << 8) + b;
        }
    }
    for (i = 0; i < w * h; i++)
        p[i] = out[i];
    delete out;
}

#pragma auto_inline(off)
// Slots +0x30 and +0x34 of the emitter: empty (folded into 0x55bf30 by the
// retail link).
void _PtlEmitter::Vf30() {}
void _PtlEmitter::Vf34() {}
#pragma auto_inline(on)
