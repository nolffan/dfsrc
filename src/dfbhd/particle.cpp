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
#include "object.h"

extern "C" void *mem_HeapFree(HEAP *heap, void *p);         // 0x563e50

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
