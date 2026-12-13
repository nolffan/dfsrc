// fixmath.cpp -- the fixed-point math of the game: the conversions to the
// vectors and matrices of Direct3D, the sine table, the distance estimate,
// the random generators, the matrices of a place and the transforms of
// points and directions.
// The game's file (src/dfbhd/fixmath.cpp), of which the object editor
// links the functions below (/OPT:REF). In df4oed.exe they are in two
// places (0x416720..0x416f80, the FMATRIX functions, and 0x41f060..
// 0x41f9e0), thus possibly in two objects; this file keeps them in one.

#include <math.h>
#include <string.h>
#include <d3dx8math.h>
#include "object.h"
#include "world.h"

// A 3x3 matrix of floats.
struct MATRIX3F {
    float m[3][3];
};

extern "C" {
void FMatrixFrom(FMATRIX *m, MATRIX *from);
void MatrixFromF(MATRIX *m, FMATRIX *from);
void VecToD3D(D3DVECTOR *out, VECTOR *v);
void D3DToVec(VECTOR *out, D3DVECTOR *v);
void FIdentity(FMATRIX *m);
void FTranslation(FMATRIX *m, float x, float y, float z);
void FRotationX(FMATRIX *m, float a);
void FRotationY(FMATRIX *m, float a);
void FRotationZ(FMATRIX *m, float a);
FMATRIX *FMulMatrix(FMATRIX *a, FMATRIX *b);
FMATRIX *FMatrixInvert(FMATRIX *m);
void FAxisMatrix(FMATRIX *m, int axis, int c, int s);
void FPlaceMatrix(FMATRIX *m, PLACE *p);
void FPlaceMatrixEx(FMATRIX *m, PLACE *p, unsigned int scale);
void FPlaceMatrix2(FMATRIX *m, PLACE *p);
FMATRIX *FMatrixFromDir(D3DXVECTOR3 *dir);
void FTransformPoint(FMATRIX *m, VECTOR *in, VECTOR *out);
void FTransform4(FMATRIX *m, D3DXVECTOR3 *in, D3DXVECTOR4 *out);
void MatrixRow2(MATRIX *m, VECTOR *v);
void MatrixRow1(MATRIX *m, VECTOR *v);
void MatrixRow0(MATRIX *m, VECTOR *v);
void MatrixRow3(MATRIX *m, VECTOR *v);
void InitSinTable(void);
void Normalize(int *x, int *y, int *z);
void MatrixToPlace(PLACE *p, MATRIX *m);
int Distance(int a, int b, int c);
void SinCos2(int angle, int *sin, int *cos);
void SinCos(int angle, int *sin, int *cos);
int RandomB(void);
void SeedRandomC(int seed);
int RandomC(void);
void SeedRandomB(int seed);
int Random(void);
void SeedRandomD(int seed);
int RandomD(void);
void Cross(VECTOR *out, VECTOR *a, VECTOR *b);
void IdentityMatrix(MATRIX *m);
void AxisMatrix(MATRIX *m, int axis, int c, int s);
void TranslationMatrix(MATRIX *m, int x, int y, int z);
void MulMatrix(MATRIX *a, MATRIX *b, MATRIX *out);
void InvertScaledMatrix(MATRIX *m, MATRIX *out, int scale);
void InvertMatrix(MATRIX *m, MATRIX *out);
void PlaceMatrix(MATRIX *m, PLACE *p);
void PlaceMatrixEx(MATRIX *m, PLACE *p, int scale);
void PlaceMatrix2(MATRIX *m, PLACE *p);
void OrthoMatrix(MATRIX *m);
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);
void MatrixColumn0(MATRIX *m, VECTOR *v);
void MatrixColumn2(MATRIX *m, VECTOR *v);
void MatrixColumn1(MATRIX *m, VECTOR *v);
void RotateMatrix(MATRIX *m, int x, int y, int z);
void PointAhead(VECTOR *out, PLACE *place, int dist);
void QuatToMatrix3(float *q, MATRIX3F *m);
void MatrixToQuat3(MATRIX3F *m, float *q);
void QuatSlerp(float *from, float *to, float t, float *res);
void MulMatrix3(MATRIX3F *a, MATRIX3F *b, MATRIX3F *out);
void AnglesToMatrix3(MATRIX3F *m, float x, float y, float z);
void Matrix3ToAngles(MATRIX3F *m, float *x, float *y, float *z);
void TransposeMatrix3(MATRIX3F *m, MATRIX3F *out);
void Matrix3ToMatrix4(MATRIX3F *m, float *out);
}

int g_SinTable[1281];                                        // 0xe920e8
int *g_CosTable = g_SinTable + 256;                          // 0x654cf4
// The seeds of RandomC, RandomB, Random and RandomD. The names of the
// SeedRandom functions do not agree with the generators that they seed:
// SeedRandomB seeds RandomC, SeedRandomC seeds RandomD and SeedRandomD
// seeds RandomB (as in retail; StartMission calls them in gameloop.cpp).
int g_SeedC;                                                 // 0xe934f0
int g_SeedB;                                                 // 0xe934f4
int g_Seed;                                                  // 0xe934f8
int g_SeedD;                                                 // 0xe934fc

// 0x416720
// dfbhd.exe 0x55d5d0: (x, y, z) of the game is (z, -x, y) of Direct3D.
// Retail stores each converted value and loads it again: the float
// consistency of /Op. It is next to lod (0x416770), possibly in another
// object compiled with /Op.
#pragma optimize("p", on)
void VecToD3D(D3DVECTOR *out, VECTOR *v)
{
    out->x = (float)-v->y * (1.0f / 65536.0f);
    out->y = (float)v->z * (1.0f / 65536.0f);
    out->z = (float)v->x * (1.0f / 65536.0f);
}
#pragma optimize("", on)

// 0x4167c0
// dfbhd.exe 0x55d650
void FIdentity(FMATRIX *m)
{
    memset(m, 0, sizeof(*m));
    m->m[0] = m->m[5] = m->m[10] = m->m[15] = 1.0f;
}

// 0x4167f0
// dfbhd.exe 0x55d680
void FTranslation(FMATRIX *m, float x, float y, float z)
{
    memset(m, 0, sizeof(*m));
    m->m[0] = m->m[5] = m->m[10] = m->m[15] = 1.0f;
    m->m[12] = x;
    m->m[13] = y;
    m->m[14] = z;
}

#pragma function(cos, sin)     // calls, not the intrinsics (fcos, fsin)

// 0x416830: this version starts from FIdentity and calls cos and sin
// for each element.
// dfbhd.exe 0x55d6c0
void FRotationX(FMATRIX *m, float a)
{
    FIdentity(m);
    m->m[5] = (float)cos(a);
    m->m[6] = (float)sin(a);
    m->m[9] = -(float)sin(a);
    m->m[10] = (float)cos(a);
}

// 0x4168a0
// dfbhd.exe 0x55d700
void FRotationY(FMATRIX *m, float a)
{
    FIdentity(m);
    m->m[0] = (float)cos(a);
    m->m[2] = -(float)sin(a);
    m->m[8] = (float)sin(a);
    m->m[10] = (float)cos(a);
}

// 0x416910
// dfbhd.exe 0x55d740
void FRotationZ(FMATRIX *m, float a)
{
    FIdentity(m);
    m->m[0] = (float)cos(a);
    m->m[1] = (float)sin(a);
    m->m[4] = -(float)sin(a);
    m->m[5] = (float)cos(a);
}

// 0x416980
// dfbhd.exe 0x55d780: a * b (the last column of both is 0, 0, 0, 1), in a static
// matrix.
#pragma optimize("p", on)
FMATRIX *FMulMatrix(FMATRIX *a, FMATRIX *b)
{
    static FMATRIX r;

    memset(&r, 0, sizeof(r));
    r.m[0] = a->m[0] * b->m[0] + a->m[1] * b->m[4] + a->m[2] * b->m[8];
    r.m[1] = a->m[0] * b->m[1] + a->m[1] * b->m[5] + a->m[2] * b->m[9];
    r.m[2] = a->m[0] * b->m[2] + a->m[1] * b->m[6] + a->m[2] * b->m[10];
    r.m[3] = 0.0f;
    r.m[4] = a->m[4] * b->m[0] + a->m[5] * b->m[4] + a->m[6] * b->m[8];
    r.m[5] = a->m[4] * b->m[1] + a->m[5] * b->m[5] + a->m[6] * b->m[9];
    r.m[6] = a->m[4] * b->m[2] + a->m[5] * b->m[6] + a->m[6] * b->m[10];
    r.m[7] = 0.0f;
    r.m[8] = a->m[8] * b->m[0] + a->m[9] * b->m[4] + a->m[10] * b->m[8];
    r.m[9] = a->m[8] * b->m[1] + a->m[9] * b->m[5] + a->m[10] * b->m[9];
    r.m[10] = a->m[8] * b->m[2] + a->m[9] * b->m[6] + a->m[10] * b->m[10];
    r.m[11] = 0.0f;
    r.m[12] = a->m[12] * b->m[0] + a->m[13] * b->m[4] + a->m[14] * b->m[8] + b->m[12];
    r.m[13] = a->m[12] * b->m[1] + a->m[13] * b->m[5] + a->m[14] * b->m[9] + b->m[13];
    r.m[14] = a->m[12] * b->m[2] + a->m[13] * b->m[6] + a->m[14] * b->m[10] + b->m[14];
    r.m[15] = 1.0f;
    return &r;
}
#pragma optimize("", on)

// 0x416b10
// dfbhd.exe 0x55d920: the inverse of a matrix (its last column is 0, 0, 0, 1), in a
// static matrix.
// near (size-exact with /Op, 8 bytes differ): retail loads m[1] before
// m[10] (r.m[1]) and m[1], m[2] before m[6], m[5] (r.m[2]); ours the
// other way. cl ignores the source order of these operands (tried: the
// operands swapped in the source). m->m[i] (not a pointer local a) gives
// retail's order in c0 and d.
#pragma optimize("p", on)
FMATRIX *FMatrixInvert(FMATRIX *m)
{
    static FMATRIX r;
    float c0 = m->m[5] * m->m[10] - m->m[9] * m->m[6];
    float d = 1.0f / (c0 * m->m[0] - (m->m[4] * m->m[10] - m->m[8] * m->m[6]) * m->m[1]
        + (m->m[9] * m->m[4] - m->m[8] * m->m[5]) * m->m[2]);

    r.m[0] = d * c0;
    r.m[1] = -((m->m[1] * m->m[10] - m->m[9] * m->m[2]) * d);
    r.m[2] = (m->m[1] * m->m[6] - m->m[2] * m->m[5]) * d;
    r.m[3] = 0.0f;
    r.m[4] = -((m->m[4] * m->m[10] - m->m[8] * m->m[6]) * d);
    r.m[5] = (m->m[0] * m->m[10] - m->m[8] * m->m[2]) * d;
    r.m[6] = -((m->m[0] * m->m[6] - m->m[4] * m->m[2]) * d);
    r.m[7] = 0.0f;
    r.m[8] = (m->m[9] * m->m[4] - m->m[8] * m->m[5]) * d;
    r.m[9] = -((m->m[9] * m->m[0] - m->m[8] * m->m[1]) * d);
    r.m[10] = (m->m[5] * m->m[0] - m->m[4] * m->m[1]) * d;
    r.m[11] = 0.0f;
    r.m[12] = -(r.m[0] * m->m[12] + r.m[8] * m->m[14] + r.m[4] * m->m[13]);
    r.m[13] = -(r.m[1] * m->m[12] + r.m[9] * m->m[14] + r.m[5] * m->m[13]);
    r.m[14] = -(r.m[2] * m->m[12] + r.m[10] * m->m[14] + r.m[6] * m->m[13]);
    r.m[15] = 1.0f;
    return &r;
}
#pragma optimize("", on)

// 0x416cd0
// dfbhd.exe 0x55dad0: a rotation about the axis 0, 1 or 2 by the cosine c
// and the sine s (2.22). Workaround: auto_inline(off) keeps it out of
// FPlaceMatrix (0x416d90), which calls it; cl would inline it.
#pragma optimize("p", on)
#pragma auto_inline(off)
void FAxisMatrix(FMATRIX *m, int axis, int c, int s)
{
    float fc = c * (1.0f / 4194304.0f);
    float fs;

    memset(m, 0, sizeof(*m));
    fs = s * (1.0f / 4194304.0f);
    m->m[0] = m->m[5] = m->m[10] = m->m[15] = 1.0f;
    if (axis == 1) {
        m->m[5] = fc;
        m->m[6] = fs;
        m->m[9] = -fs;
        m->m[10] = fc;
    } else if (axis == 0) {
        m->m[0] = fc;
        m->m[1] = fs;
        m->m[4] = -fs;
        m->m[5] = fc;
    } else if (axis == 2) {
        m->m[0] = fc;
        m->m[2] = -fs;
        m->m[8] = fs;
        m->m[10] = fc;
    }
}
#pragma auto_inline(on)
#pragma optimize("", on)

// 0x416d90
// dfbhd.exe 0x55db60: the matrix of Direct3D of a place (the rotations
// about z, y and x of the game, then the position).
#pragma optimize("p", on)
void FPlaceMatrix(FMATRIX *m, PLACE *p)
{
    FMATRIX r;
    int s, c;

    FIdentity(&r);
    if (p->angle.z) {
        SinCos2(p->angle.z, &s, &c);
        FAxisMatrix(m, 0, c, -s);
        r = *FMulMatrix(&r, m);
    }
    if (p->angle.y) {
        SinCos2(p->angle.y, &s, &c);
        FAxisMatrix(m, 1, c, -s);
        r = *FMulMatrix(&r, m);
    }
    if (p->angle.x) {
        SinCos2(p->angle.x, &s, &c);
        FAxisMatrix(m, 2, c, -s);
        r = *FMulMatrix(&r, m);
    }
    FTranslation(m, -p->pos.y * (1.0f / 65536.0f), p->pos.z * (1.0f / 65536.0f),
        p->pos.x * (1.0f / 65536.0f));
    *m = *FMulMatrix(&r, m);
}
#pragma optimize("", on)

// A vector of length 1 (a vector of length 0 stays 0).
inline void NormalizeF(D3DXVECTOR3 &v)
{
    float len = D3DXVec3Length(&v);

    if (len != 0.0f) {
        len = 1.0f / len;
        v.x *= len;
        v.y *= len;
        v.z *= len;
    } else {
        v.x = v.y = v.z = 0.0f;
    }
}

// A row of a matrix (2.22) times a vector, with a 64-bit sum, rounded.
#pragma warning(disable: 4035)
inline int Dot22(int *row, VECTOR *v)
{
    __asm {
        mov esi, row
        mov edi, v
        mov eax, [esi]
        imul dword ptr [edi]
        mov ebx, eax
        mov eax, [esi+4]
        mov ecx, edx
        imul dword ptr [edi+4]
        add ebx, eax
        mov eax, [esi+8]
        adc ecx, edx
        imul dword ptr [edi+8]
        add eax, ebx
        adc edx, ecx
        add eax, 200000h
        adc edx, 0
        shrd eax, edx, 22
    }
}
#pragma warning(default: 4035)

// 1 / b (2.22, unsigned).
#pragma warning(disable: 4035)
inline int Recip22(int b)
{
    __asm {
        mov eax, 400000h
        mov ecx, b
        xor edx, edx
        shld edx, eax, 22
        shl eax, 22
        div ecx
    }
}
#pragma warning(default: 4035)

// The next value of a generator: seed = rol(rol(seed, 11) + seed, 4) ^ 1;
// the random number is its low 16 bits.
#define NEXTRANDOM(seed, r) \
    __asm mov eax, seed \
    __asm rol eax, 11 \
    __asm add eax, seed \
    __asm rol eax, 4 \
    __asm xor eax, 1 \
    __asm mov seed, eax \
    __asm and eax, 0FFFFh \
    __asm mov r, eax

// 0x416f40
// dfbhd.exe 0x55e2f0
void MatrixRow1(MATRIX *m, VECTOR *v)
{
    v->x = m->m[4];
    v->y = m->m[5];
    v->z = m->m[6];
}

// 0x416f60
// dfbhd.exe 0x55e310
void MatrixRow0(MATRIX *m, VECTOR *v)
{
    v->x = m->m[0];
    v->y = m->m[1];
    v->z = m->m[2];
}

// The sine and the cosine of an angle (0x100000000 is a turn),
// interpolated between the 1024 steps of the table. MatrixToPlace
// has it inline; SinCos2 (0x41d480) is its copy that is not inlined.
// cl 13 puts a function with __asm inline only with __forceinline.
__forceinline void SinCosLerp(int angle, int *sin, int *cos)
{
    unsigned int i = (unsigned int)angle >> 22;
    int frac = angle & 0x3fffff;
    int base;
    int d;

    base = g_SinTable[i];
    d = g_SinTable[i + 1] - base;
    __asm {
        mov eax, frac
        mov ecx, d
        imul ecx
        mov ecx, sin
        shrd eax, edx, 22
        add eax, base
        mov [ecx], eax
    }
    base = g_CosTable[i];
    d = g_CosTable[i + 1] - base;
    __asm {
        mov eax, frac
        mov ecx, d
        imul ecx
        mov ecx, cos
        shrd eax, edx, 22
        add eax, base
        mov [ecx], eax
    }
}

// Turns (y, x) by the angle of the sine s and the cosine c (2.22).
#define ROTATE22(y, x, c, s) \
    t = y; \
    y = FixedMul22(y, c) + FixedMul22(x, s); \
    x = FixedMul22(x, c) - FixedMul22(t, s)

// 0x55e6e0: SinCosLerp, not inlined into the matrices of Direct3D before
// it (0x55db60): see docs/DFBHD.md, the objects of cl 8799.
#pragma auto_inline(off)
#pragma auto_inline(on)

// 0x41f060
// dfbhd.exe 0x55e960: the matrices are 2.22 fixed point.
void IdentityMatrix(MATRIX *m)
{
    memset(m, 0, sizeof(MATRIX));
    m->m[0] = m->m[5] = m->m[10] = 0x400000;
}

// 0x41f080
// dfbhd.exe 0x55e990: a rotation about the axis 0 (x), 1 (y) or 2 (z), given the
// cosine and the sine.
void AxisMatrix(MATRIX *m, int axis, int c, int s)
{
    if (axis == 0) {
        memset(m, 0, sizeof(MATRIX));
        m->m[0] = 0x400000;
        m->m[5] = c;
        m->m[6] = -s;
        m->m[9] = s;
        m->m[10] = c;
    } else if (axis == 1) {
        memset(m, 0, sizeof(MATRIX));
        m->m[5] = 0x400000;
        m->m[0] = c;
        m->m[2] = -s;
        m->m[8] = s;
        m->m[10] = c;
    } else {
        memset(m, 0, sizeof(MATRIX));
        m->m[10] = 0x400000;
        m->m[0] = c;
        m->m[1] = -s;
        m->m[4] = s;
        m->m[5] = c;
    }
}

// 0x41f110
// dfbhd.exe 0x55ea30
void TranslationMatrix(MATRIX *m, int x, int y, int z)
{
    IdentityMatrix(m);
    m->m[3] = x;
    m->m[7] = y;
    m->m[11] = z;
}

#pragma warning(disable: 4035)
// The product of a row of a matrix and a column of another (2.22, a 64-bit
// sum, rounded).
inline int DotColumn22(int *row, int *col)
{
    __asm {
        mov esi, row
        mov edi, col
        mov eax, [esi]
        imul dword ptr [edi]
        mov ebx, eax
        mov eax, [esi+4]
        mov ecx, edx
        imul dword ptr [edi+10h]
        add ebx, eax
        mov eax, [esi+8]
        adc ecx, edx
        imul dword ptr [edi+20h]
        add eax, ebx
        adc edx, ecx
        add eax, 200000h
        adc edx, 0
        shrd eax, edx, 22
    }
}
#pragma warning(default: 4035)

// 0x41f1e0
// dfbhd.exe 0x55ea70: out = a * b (the rotation and the translation; the last row
// of out is not written).
void MulMatrix(MATRIX *a, MATRIX *b, MATRIX *out)
{
    MATRIX r;

    r.m[0] = DotColumn22(&a->m[0], &b->m[0]);
    r.m[1] = DotColumn22(&a->m[0], &b->m[1]);
    r.m[2] = DotColumn22(&a->m[0], &b->m[2]);
    r.m[3] = DotColumn22(&a->m[0], &b->m[3]) + a->m[3];
    r.m[4] = DotColumn22(&a->m[4], &b->m[0]);
    r.m[5] = DotColumn22(&a->m[4], &b->m[1]);
    r.m[6] = DotColumn22(&a->m[4], &b->m[2]);
    r.m[7] = DotColumn22(&a->m[4], &b->m[3]) + a->m[7];
    r.m[8] = DotColumn22(&a->m[8], &b->m[0]);
    r.m[9] = DotColumn22(&a->m[8], &b->m[1]);
    r.m[10] = DotColumn22(&a->m[8], &b->m[2]);
    r.m[11] = DotColumn22(&a->m[8], &b->m[3]) + a->m[11];
    memcpy(out, &r, 12 * sizeof(int));
}

// 0x41f510
// dfbhd.exe 0x55eee0: the matrix of a place: the rotation about x (the roll, angle
// z), then about y (angle y), then about z (the yaw, angle x), and the
// position.
// near: retail keeps other in a stack slot (registers, the order of the
// first stores).
void PlaceMatrix(MATRIX *m, PLACE *p)
{
    MATRIX r;
    MATRIX *cur;
    MATRIX *other;
    MATRIX *t;
    int s;
    int c;

    memset(&r, 0, sizeof(r));
    cur = &r;
    other = m;
    if (p->angle.z) {
        SinCos2(p->angle.z, &s, &c);
        cur->m[0] = 0x400000;
        cur->m[5] = c;
        cur->m[6] = -s;
        cur->m[9] = s;
        cur->m[10] = c;
    } else {
        cur->m[0] = cur->m[5] = cur->m[10] = 0x400000;
    }
    if (p->angle.y) {
        SinCos2(p->angle.y, &s, &c);
        other->m[0] = FixedMul22(c, cur->m[0]) + FixedMul22(-s, cur->m[8]);
        other->m[1] = FixedMul22(c, cur->m[1]) + FixedMul22(-s, cur->m[9]);
        other->m[2] = FixedMul22(c, cur->m[2]) + FixedMul22(-s, cur->m[10]);
        other->m[3] = 0;
        other->m[4] = cur->m[4];
        other->m[5] = cur->m[5];
        other->m[6] = cur->m[6];
        other->m[7] = cur->m[7];
        other->m[8] = FixedMul22(s, cur->m[0]) + FixedMul22(c, cur->m[8]);
        other->m[9] = FixedMul22(s, cur->m[1]) + FixedMul22(c, cur->m[9]);
        other->m[10] = FixedMul22(s, cur->m[2]) + FixedMul22(c, cur->m[10]);
        other->m[11] = 0;
        t = cur;
        cur = other;
        other = t;
    }
    if (p->angle.x) {
        SinCos2(p->angle.x, &s, &c);
        other->m[0] = FixedMul22(c, cur->m[0]) + FixedMul22(-s, cur->m[4]);
        other->m[1] = FixedMul22(c, cur->m[1]) + FixedMul22(-s, cur->m[5]);
        other->m[2] = FixedMul22(c, cur->m[2]) + FixedMul22(-s, cur->m[6]);
        other->m[3] = FixedMul22(c, cur->m[3]) + FixedMul22(-s, cur->m[7]);
        other->m[4] = FixedMul22(s, cur->m[0]) + FixedMul22(c, cur->m[4]);
        other->m[5] = FixedMul22(s, cur->m[1]) + FixedMul22(c, cur->m[5]);
        other->m[6] = FixedMul22(s, cur->m[2]) + FixedMul22(c, cur->m[6]);
        other->m[7] = FixedMul22(s, cur->m[3]) + FixedMul22(c, cur->m[7]);
        other->m[8] = cur->m[8];
        other->m[9] = cur->m[9];
        other->m[10] = cur->m[10];
        other->m[11] = cur->m[11];
        t = cur;
        cur = other;
        other = t;
    }
    cur->m[3] = p->pos.x;
    cur->m[7] = p->pos.y;
    cur->m[11] = p->pos.z;
    if (cur != m)
        memcpy(m, &r, 12 * sizeof(int));
}

// 0x41f900
// dfbhd.exe 0x560160: out = m * in (with the translation).
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out)
{
    int x;
    int y;
    int z;

    x = Dot22(&m->m[0], in) + m->m[3];
    y = Dot22(&m->m[4], in) + m->m[7];
    z = Dot22(&m->m[8], in) + m->m[11];
    out->x = x;
    out->y = y;
    out->z = z;
}

// 0x41f150
// dfbhd.exe 0x560310: the first column of a matrix as a 16.16 vector.
void MatrixColumn0(MATRIX *m, VECTOR *v)
{
    v->x = m->m[0] >> 6;
    v->y = m->m[4] >> 6;
    v->z = m->m[8] >> 6;
}

// 0x41f180: the third column of a matrix as a 16.16 vector.
void MatrixColumn2(MATRIX *m, VECTOR *v)
{
    v->x = m->m[2] >> 6;
    v->y = m->m[6] >> 6;
    v->z = m->m[10] >> 6;
}

// 0x41f1b0: the second column of a matrix as a 16.16 vector.
void MatrixColumn1(MATRIX *m, VECTOR *v)
{
    v->x = m->m[1] >> 6;
    v->y = m->m[5] >> 6;
    v->z = m->m[9] >> 6;
}

// A quaternion (x, y, z, w).
struct QUAT {
    float x, y, z, w;

    QUAT();
};

// The sine and cosine of a (double) into the floats s and c.
#define FSINCOS(a, s, c) __asm fld a __asm fsincos __asm fstp c __asm fstp s
// The rotation of the pair (u, v) by the angle of c and s.
#define ROT(u, v) { float u0 = u, v0 = v; u = u0 * c - v0 * s; v = u0 * s + v0 * c; }

// 0x41d420 (apart from the other functions, after eyes.cpp)
// dfbhd.exe 0x55e350: the sine of 1024 steps of a turn and the first quarter
// again (for the cosine), 2.22 fixed point.
void InitSinTable(void)
{
    double a = 0.0;
    int i;

    for (i = 0; i < 1281; i++) {
        g_SinTable[i] = (int)(sin(a) * 4194304.0);
        a += 2.0 * 3.141592653589793 / 1024.0;
    }
}

// 0x41d480 (after InitSinTable, as in the game)
// dfbhd.exe 0x55e6e0: SinCosLerp, not inline. FPlaceMatrix and
// PlaceMatrix call it: auto_inline(off) keeps it out of them.
#pragma auto_inline(off)
void SinCos2(int angle, int *sin, int *cos)
{
    SinCosLerp(angle, sin, cos);
}
#pragma auto_inline(on)
