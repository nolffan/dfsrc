// ptldraw.h -- the parts of the draw of the particles that the three draw
// functions of the emitters (_PtlEmitter::Vf28 0x554960 in particle.cpp,
// the overrides 0x55aad0 and 0x55b3c0 in ptlfiles.cpp) inline. They are
// inline functions of a header: the three functions share their statics
// (the guards 0xee0e1c and 0xee0e1d, the vector 0xee0e20, the matrix
// 0xee0e40 and the vector 0xee0e80). Owner: package P11.

#ifndef PTLDRAW_H
#define PTLDRAW_H

#include <d3dx8math.h>
#include "particle.h"

// A vector with an empty destructor (the statics of these functions and of
// particle.cpp: their atexit destructor is the folded empty function
// 0x55bf30).
struct PTLDVEC {
    float x, y, z;
    ~PTLDVEC() {}
};

// A vertex of the particles (0x1c bytes).
struct PTLVERTEX {
    D3DXVECTOR3 pos;                            // +0x00
    unsigned long diffuse;                      // +0x0c
    unsigned long specular;                     // +0x10
    float u, v;                                 // +0x14
};

// A colour as its four bytes.
struct PTLCOLOR {
    unsigned b : 8;
    unsigned g : 8;
    unsigned r : 8;
    unsigned a : 8;
};

// A colour as its alpha and the other three bytes.
struct PTLCOLOR24 {
    unsigned rgb : 24;
    unsigned a : 8;
};

extern D3DXVECTOR3 g_PtlLightDir;                            // 0xe91b38 (particle.cpp)
extern D3DXVECTOR3 g_PtlViewDir;                             // 0xe91b28 (particle.cpp)

#define PTLF(d, T, off) (*(T *)((char *)(d) + (off)))

// The colour of the particle p of the emitter e: the tables of its part at
// its age change it, then the light of the emitter. *size gets the half
// side of its quad (the size table changes it too). The particle is
// marked as drawn.
inline unsigned long PtlLook(_PtlEmitter *e, char *p, float *size)
{
    static PTLDVEC u1, u2;
    PTLCOLOR color;
    PTLCOLOR light;
    float h;
    float t;
    int age;
    int a;
    unsigned char *s;

    h = PTLF(p, float, 0x38);
    PTLF(p, int, 0x44) = 1;
    color = PTLF(p, PTLCOLOR, 8);
    age = (int)PTLF(p, float, 0x30);
    a = age % 256;
    if (PTLF(p, int, 4)) {
        if (PTLF(p, char, 4) & 1)
            color.a = color.a * ((unsigned char *)PTLF(p, PTLPARTDEF *, 0x14)->table1.table)[a] >> 8;
        if (PTLF(p, char, 4) & 2)
            color.r = color.r * ((unsigned char *)PTLF(p, PTLPARTDEF *, 0x14)->table2.table)[a] >> 8;
        if (PTLF(p, char, 4) & 4)
            color.g = color.g * ((unsigned char *)PTLF(p, PTLPARTDEF *, 0x14)->table3.table)[a] >> 8;
        if (PTLF(p, char, 4) & 8)
            color.b = color.b * ((unsigned char *)PTLF(p, PTLPARTDEF *, 0x14)->table4.table)[a] >> 8;
        if (PTLF(p, char, 4) & 0x10) {
            t = PTLF(p, float, 0x30) - (float)age;
            s = (unsigned char *)PTLF(p, PTLPARTDEF *, 0x14)->table0.table + a;
#ifdef DFSRC_MODERN
            // t to the next entry (retail interpolates the other way:
            // RETAIL_BUGS.md)
            h = h * (s[1] * t + s[0] * (1.0f - t)) * 0.0078125f;
#else
            h = h * (s[1] * (1.0f - t) + s[0] * t) * 0.0078125f;
#endif
        }
    }
    *size = h * 0.5f;
    light = PTLF(e, PTLCOLOR, 0xc8);
    color.r = color.r * light.r >> 8;
    color.g = color.g * light.g >> 8;
    color.b = color.b * light.b >> 8;
    return *(unsigned long *)&color;
}

// The quad of the particle p of the emitter e in v[0..3]: the corners of
// the half side h turned by m, at the place of the particle moved to the
// view; the texture coordinates of tex. A lit particle gets its normal
// (the light turned back by m) as the diffuse colour and its colour as
// the specular colour.
inline void PtlQuad(_PtlEmitter *e, PTLVERTEX *v, char *p, PTLTEXREF *tex, D3DXMATRIX *m,
                    unsigned long c, float h)
{
    static PTLDVEC off, u3;
    static D3DXMATRIX inv;
    static D3DXVECTOR3 l;
    PTLCOLOR color;
    PTLCOLOR rgb;
    float nh;
    D3DXVECTOR3 c1, c2, c3, c4;

    *(unsigned long *)&color = c;
    off.x = g_PtlViewDir.x * PTLF(e, float, 0x140) + PTLF(p, float, 0x18);
    off.y = g_PtlViewDir.y * PTLF(e, float, 0x140) + PTLF(p, float, 0x1c);
    off.z = g_PtlViewDir.z * PTLF(e, float, 0x140) + PTLF(p, float, 0x20);
    nh = -h;
    c1.x = nh;
    c1.y = nh;
    c1.z = 0.0f;
    D3DXVec3TransformNormal(&v[0].pos, &c1, m);
    c2.x = h;
    c2.y = nh;
    c2.z = 0.0f;
    D3DXVec3TransformNormal(&v[1].pos, &c2, m);
    c3.x = h;
    c3.y = h;
    c3.z = 0.0f;
    D3DXVec3TransformNormal(&v[2].pos, &c3, m);
    c4.x = nh;
    c4.y = h;
    c4.z = 0.0f;
    D3DXVec3TransformNormal(&v[3].pos, &c4, m);
    v[0].pos.x += off.x;
    v[0].pos.y += off.y;
    v[0].pos.z += off.z;
    v[1].pos.x += off.x;
    v[1].pos.y += off.y;
    v[1].pos.z += off.z;
    v[2].pos.x += off.x;
    v[2].pos.y += off.y;
    v[2].pos.z += off.z;
    v[3].pos.x += off.x;
    v[3].pos.y += off.y;
    v[3].pos.z += off.z;
    v[0].u = tex->u + tex->scale;
    v[0].v = tex->v + tex->scale;
    v[1].u = tex->u2 - tex->scale;
    v[1].v = tex->v + tex->scale;
    v[2].u = tex->u2 - tex->scale;
    v[2].v = tex->v2 - tex->scale;
    v[3].u = tex->u + tex->scale;
    v[3].v = tex->v2 - tex->scale;
    if (PTLF(p, char, 4) & 0x80) {
        D3DXMatrixTranspose(&inv, m);
        l.x = -(g_PtlLightDir.x * PTLF(e, float, 0x130));
        l.y = -(g_PtlLightDir.y * PTLF(e, float, 0x130));
        l.z = g_PtlLightDir.z * PTLF(e, float, 0x130);
        D3DXVec3TransformNormal(&l, &l, &inv);
        *(unsigned long *)&rgb = (((unsigned char)(int)((l.x + 1.0f) * 127.5f) << 8
                                | (unsigned char)(int)((l.y + 1.0f) * 127.5f)) << 8)
                                | (unsigned char)(int)((l.z + 1.0f) * 127.5f);
        rgb.a = color.a;
        v[0].diffuse = v[1].diffuse = v[2].diffuse = v[3].diffuse = *(unsigned long *)&rgb;
        color.a = 0xff;
        v[0].specular = v[1].specular = v[2].specular = v[3].specular = *(unsigned long *)&color;
    } else
        v[0].diffuse = v[1].diffuse = v[2].diffuse = v[3].diffuse = *(unsigned long *)&color;
}

#undef PTLF

#endif
