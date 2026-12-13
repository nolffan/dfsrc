// rstream1.cpp -- the tables of the waves (sines, ramps and noise) that
// the animated textures read, the ripples of the water, and the stream of
// bits that the render streams are read from.
// Reconstructed for dfsrc from dfbhd.exe (0x536af0..0x537450). The
// first function (SkinVertices) is from the game's shadow.cpp.
// df4oed.exe: the game's file (src/dfbhd/rstream1.cpp), of which the object
// editor links the functions below (/OPT:REF), at its own addresses.

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "render.h"
#include "sky.h"
#include <d3dx8math.h>

// The tables of the waves (0xb00 bytes): its constructor makes them.
class CWaveTables {
public:
    unsigned char table[11][0x100];
    CWaveTables();                                              // 0x536b20
    ~CWaveTables() {}
    int Value(int wave, int phase);                             // 0x536dc0
};

CWaveTables g_WaveTables;                                    // 0xe142b0
RIPPLES g_Ripples;                                           // 0xe14db0 (sky.h)
BITPOS g_StreamPos;                                          // 0xe19de8

extern "C" {
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0 (fixmath.cpp)
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750 (fixmath.cpp)
int RandomB(void);                                           // 0x55e780 (fixmath.cpp)
}


// The skinning of the vertices: the only function of the game's shadow.cpp
// (src/dfbhd/shadow.cpp) that the object editor links. The file is not
// in the project; the function is put here, before the first function of
// rstream1.cpp, as in the game.

// A vertex of a skinned part (0x38 bytes).
struct SKINVERT {
    D3DXVECTOR3 pos;                            // +0x00
    float w[3];                                 // +0x0c
    unsigned char idx[4];                       // +0x18
    D3DXVECTOR3 normal;                         // +0x1c
    DWORD rest[4];                              // +0x28
};

// The vertex that the skinning gives (0x2c bytes).
struct SKINOUT {
    D3DXVECTOR3 pos;                            // +0x00
    D3DXVECTOR3 normal;                         // +0x0c
    DWORD diffuse;                              // +0x18
    DWORD rest[4];                              // +0x1c
};

// 0x440500
// dfbhd.exe 0x536950: the skinning of n vertices by the matrices m (the
// normal by the matrix of the first index only).
void SkinVertices(SKINVERT *in, SKINOUT *out, int n, D3DXMATRIX *m)
{
    int i;
    float w3;
    float w;
    D3DXVECTOR3 t;
    D3DXVECTOR3 p;
    D3DXVECTOR3 nrm;

    for (i = 0; i < n; i++, in++, out++) {
        w3 = 1.0f - (in->w[0] + in->w[2] + in->w[1]);
        D3DXVec3TransformCoord(&t, &in->pos, &m[in->idx[0]]);
        w = in->w[0];
        p.x = t.x * w;
        p.y = t.y * w;
        p.z = t.z * w;
        D3DXVec3TransformCoord(&t, &in->pos, &m[in->idx[1]]);
        w = in->w[1];
        p.x = t.x * w + p.x;
        p.y = t.y * w + p.y;
        p.z = t.z * w + p.z;
        D3DXVec3TransformCoord(&t, &in->pos, &m[in->idx[2]]);
        w = in->w[2];
        p.x = w * t.x + p.x;
        p.y = t.y * w + p.y;
        p.z = t.z * w + p.z;
        D3DXVec3TransformCoord(&t, &in->pos, &m[in->idx[3]]);
        p.x = t.x * w3 + p.x;
        p.y = t.y * w3 + p.y;
        p.z = t.z * w3 + p.z;
        out->pos = p;
        D3DXVec3TransformNormal(&nrm, &in->normal, &m[in->idx[0]]);
        out->normal = nrm;
        out->diffuse = 0;
        out->rest[0] = in->rest[0];
        out->rest[1] = in->rest[1];
        out->rest[2] = in->rest[2];
        out->rest[3] = in->rest[3];
    }
}

// 0x4406e0
// near: VC6 makes an induction variable of (0xff - i) * 2 (one
// more slot, and the tests of i < 0x80 on it); retail computes `mov $0xff,
// %eax; sub %ebx,%eax; shl $1,%eax` in the else arm at 0x536c00. All other
// instructions agree. `(int)(unsigned char)(0xff - i) * 2` stops the
// induction variable (then only `xor; or $0xff,%al; sub %bl,%al; and` in
// place of retail's three instructions differ), but retail has no byte
// arithmetic there. Tried, all with the induction variable: `<< 1`, 0xffu,
// `* 2u`, a cast of the whole `?:`, a local n in if/else, n -= i; n <<= 1.
// A cast of the two arms to unsigned char gives `imul %cl`. Wave 6 tried,
// all with the induction variable: an inline function for `* 2`, for
// `0xff - i` and for the whole expression, `-(i - 0xff) * 2`, `2 * (...)`,
// `0xffL`, a second counter j, `while` and `do` loops, `table[9][i++]`, a
// local `n = 0xff`, a pointer for table[3], and the loop without each of
// the other statements. `(i ^ 0xff) * 2` gives retail's code with `xor` in
// the place of `mov; sub`: only an expression that is not linear in i
// stops the induction variable.
// dfbhd.exe 0x536b20: the tables of the waves of 256 steps: 0 square, 1 sine,
// 2 cosine, 3 triangle, 4 and 5 saws, 6 smoothed noise, 7 half sine, 8 a
// short pulse, 9 a sine modulated by a sine.
// Table 9: VC6 loads the 0.1718 factor first in each
// source order of the product (retail loads 0.01227 first). The values
// are the same: the product of two doubles does not change with the order.
// The factors are multiples of 3.14159265359 / 256.
CWaveTables::CWaveTables()
{
    int i;
    int r[256];
    int t[256];
    double s;

    for (i = 0; i < 256; i++) {
        double a = i * 0.024543692606171875;
        table[0][i] = i < 0x80 ? 0xff : 0;
        s = sin(a);
        table[1][i] = (int)((s + 1.0) * 127.5);
        table[2][i] = (int)((cos(a) + 1.0) * 127.5);
        table[3][i] = i < 0x80 ? i * 2 : (0xff - i) * 2;
        table[4][i] = i;
        table[5][i] = 0xff - i;
        table[7][i] = i < 0x80 ? (unsigned char)(int)(s * 255.0) : 0;
        table[8][i] = i < 0x40 ? (unsigned char)(int)(sin(i * 0.04908738521234375) * 255.0) : 0;
        table[9][i] = (int)((sin(i * 0.012271846303085938) * sin(i * 0.17180584824320314) + 1.0) * 127.5);
    }
    for (i = 0; i < 256; i++)
        r[i] = rand() & 0xfff;
    for (i = 0; i < 256; i += 2)
        r[i] = (r[(i - 1) & 0xff] + r[(i + 1) & 0xff]) >> 1;
    for (i = 0; i < 256; i++)
        t[i] = r[(i - 1) & 0xff] + r[i & 0xff] * 2 + r[(i + 1) & 0xff];
    for (i = 0; i < 256; i++)
        r[i] = t[(i - 1) & 0xff] + t[i & 0xff] * 2 + t[(i + 1) & 0xff];
    for (i = 0; i < 256; i++)
        table[6][i] = r[i] >> 8;
}

// 0x440b40
// dfbhd.exe 0x536dc0: the value of a wave at phase (16.8: 8 bits of fraction), in
// 0..0xffff; the waves 7 and 10 are interpolated, 6 is noise.
int CWaveTables::Value(int wave, int phase)
{
    unsigned char i = phase >> 8;
    int a, b;

    switch (wave & 0xf) {
    case 1:
        return table[0][i] << 8;
    case 2:
        return table[1][i] << 8;
    case 3:
        return table[3][i] << 8;
    case 4:
        return table[4][i] << 8;
    case 5:
        return table[5][i] << 8;
    case 6:
        return (rand() & 0xfff) << 4;
    case 7:
        a = table[6][i];
        b = table[6][(i + 1) & 0xff];
        return (b - a) * (phase & 0xff) + (a << 8);
    case 8:
        return table[7][i] << 8;
    case 9:
        return table[8][i] << 8;
    case 10:
        a = table[9][i];
        b = table[9][(i + 1) & 0xff];
        return (b - a) * (phase & 0xff) + (a << 8);
    case 15:
        return table[10][i] << 8;
    }
    return 0;
}

#define RIP (g_Ripples.rip)
