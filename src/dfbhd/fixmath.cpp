// fixmath.cpp -- the fixed-point math of the game: the conversions to the
// vectors and matrices of Direct3D, the sine table, the distance estimate,
// the random generators, the matrices of a place and the transforms of
// points and directions.
// Reconstructed for dfsrc from dfbhd.exe (0x55d400..0x560c40). The start
// is probable: ptlfiles.cpp calls VecToD3D (0x55d5d0) and D3DToVec
// (0x55d610) and does not inline them (/Ob2 inlines the functions of the
// same file, also those that come later), thus they are in another object.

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
void MatrixRow2(MATRIX *m, VECTOR *v);
void MatrixRow1(MATRIX *m, VECTOR *v);
void MatrixRow0(MATRIX *m, VECTOR *v);
void MatrixRow3(MATRIX *m, VECTOR *v);
void InitSinTable(void);
void Normalize(int *x, int *y, int *z);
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
void InvertScaledMatrix(MATRIX *m, MATRIX *out, int scale);
void InvertMatrix(MATRIX *m, MATRIX *out);
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);
void MatrixColumn0(MATRIX *m, VECTOR *v);
void RotateMatrix(MATRIX *m, int x, int y, int z);
void PointAhead(VECTOR *out, PLACE *place, int dist);
void QuatToMatrix3(float *q, MATRIX3F *m);
void TransposeMatrix3(MATRIX3F *m, MATRIX3F *out);
void Matrix3ToMatrix4(MATRIX3F *m, float *out);
}

int g_SinTable[1281];                                        // 0xe920e8
int *g_CosTable = g_SinTable + 256;                          // 0x654cf4
int g_SeedB;                                                 // 0xe934f0
int g_SeedD;                                                 // 0xe934f4
int g_Seed;                                                  // 0xe934f8
int g_SeedC;                                                 // 0xe934fc

// 0x55d400: the matrix of Direct3D of a matrix of the game (2.22; the
// translation 16.16).
void FMatrixFrom(FMATRIX *m, MATRIX *from)
{
    m->m[8] = (float)-from->m[4] * (1.0f / 4194304.0f);
    m->m[0] = (float)from->m[5] * (1.0f / 4194304.0f);
    m->m[4] = (float)-from->m[6] * (1.0f / 4194304.0f);
    m->m[12] = (float)-from->m[7] * (1.0f / 65536.0f);
    m->m[9] = (float)from->m[8] * (1.0f / 4194304.0f);
    m->m[1] = (float)-from->m[9] * (1.0f / 4194304.0f);
    m->m[5] = (float)from->m[10] * (1.0f / 4194304.0f);
    m->m[13] = (float)from->m[11] * (1.0f / 65536.0f);
    m->m[10] = (float)from->m[0] * (1.0f / 4194304.0f);
    m->m[2] = (float)-from->m[1] * (1.0f / 4194304.0f);
    m->m[6] = (float)from->m[2] * (1.0f / 4194304.0f);
    m->m[14] = (float)from->m[3] * (1.0f / 65536.0f);
    m->m[3] = 0.0f;
    m->m[7] = 0.0f;
    m->m[11] = 0.0f;
    m->m[15] = 1.0f;
}

// 0x55d4e0: the matrix of the game of a matrix of Direct3D.
void MatrixFromF(MATRIX *m, FMATRIX *from)
{
    m->m[0] = (int)(from->m[10] * 4194304.0f);
    m->m[1] = (int)(from->m[2] * -4194304.0f);
    m->m[2] = (int)(from->m[6] * 4194304.0f);
    m->m[3] = (int)(from->m[14] * 65536.0f);
    m->m[4] = (int)(from->m[8] * -4194304.0f);
    m->m[5] = (int)(from->m[0] * 4194304.0f);
    m->m[6] = (int)(from->m[4] * -4194304.0f);
    m->m[7] = (int)(from->m[12] * -65536.0f);
    m->m[8] = (int)(from->m[9] * 4194304.0f);
    m->m[9] = (int)(from->m[1] * -4194304.0f);
    m->m[10] = (int)(from->m[5] * 4194304.0f);
    m->m[11] = (int)(from->m[13] * 65536.0f);
    m->m[12] = 0;
    m->m[13] = 0;
    m->m[14] = 0;
    m->m[15] = 0;
}

// 0x55d5d0: (x, y, z) of the game is (z, -x, y) of Direct3D.
void VecToD3D(D3DVECTOR *out, VECTOR *v)
{
    out->x = (float)-v->y * (1.0f / 65536.0f);
    out->y = (float)v->z * (1.0f / 65536.0f);
    out->z = (float)v->x * (1.0f / 65536.0f);
}

// 0x55d610
void D3DToVec(VECTOR *out, D3DVECTOR *v)
{
    out->x = (int)(v->z * 65536.0f);
    out->y = (int)(v->x * -65536.0f);
    out->z = (int)(v->y * 65536.0f);
}

// 0x55d650
void FIdentity(FMATRIX *m)
{
    memset(m, 0, sizeof(*m));
    m->m[0] = m->m[5] = m->m[10] = m->m[15] = 1.0f;
}

// 0x55d680
void FTranslation(FMATRIX *m, float x, float y, float z)
{
    memset(m, 0, sizeof(*m));
    m->m[0] = m->m[5] = m->m[10] = m->m[15] = 1.0f;
    m->m[12] = x;
    m->m[13] = y;
    m->m[14] = z;
}

// 0x55d6c0
void FRotationX(FMATRIX *m, float a)
{
    float c = (float)cos(a);

    memset(m, 0, sizeof(*m));
    m->m[0] = m->m[15] = 1.0f;
    m->m[5] = c;
    m->m[6] = (float)sin(a);
    m->m[9] = -m->m[6];
    m->m[10] = c;
}

// 0x55d700
void FRotationY(FMATRIX *m, float a)
{
    float c = (float)cos(a);
    float s;

    memset(m, 0, sizeof(*m));
    m->m[5] = m->m[15] = 1.0f;
    m->m[0] = c;
    s = (float)sin(a);
    m->m[2] = -s;
    m->m[8] = s;
    m->m[10] = c;
}

// 0x55d740
void FRotationZ(FMATRIX *m, float a)
{
    float c = (float)cos(a);
    float s;

    memset(m, 0, sizeof(*m));
    m->m[10] = m->m[15] = 1.0f;
    m->m[0] = c;
    s = (float)sin(a);
    m->m[1] = s;
    m->m[4] = -s;
    m->m[5] = c;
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

// 0x55e2d0: the rows of a matrix.
void MatrixRow2(MATRIX *m, VECTOR *v)
{
    v->x = m->m[8];
    v->y = m->m[9];
    v->z = m->m[10];
}

// 0x55e2f0
void MatrixRow1(MATRIX *m, VECTOR *v)
{
    v->x = m->m[4];
    v->y = m->m[5];
    v->z = m->m[6];
}

// 0x55e310
void MatrixRow0(MATRIX *m, VECTOR *v)
{
    v->x = m->m[0];
    v->y = m->m[1];
    v->z = m->m[2];
}

// 0x55e330
void MatrixRow3(MATRIX *m, VECTOR *v)
{
    v->x = m->m[12];
    v->y = m->m[13];
    v->z = m->m[14];
}

// 0x55e350: the sine of 1024 steps of a turn and the first quarter again
// (for the cosine), 2.22 fixed point.
void InitSinTable(void)
{
    double a = 0.0;
    int i;

    for (i = 0; i < 1281; i++) {
        g_SinTable[i] = (int)(sin(a) * 4194304.0);
        a += 2.0 * 3.141592653589793 / 1024.0;
    }
}

// 0x55e390: makes a vector of length 1 (16.16; the length is rounded up
// to 1/256).
void Normalize(int *x, int *y, int *z)
{
    int len;

    len = FixedMul(*x, *x) + FixedMul(*y, *y) + FixedMul(*z, *z);
    __asm {
        fild len
        fsqrt
        fistp len
    }
    len = len << 8 | 0x80;
    *x = FixedDiv(*x, len);
    *y = FixedDiv(*y, len);
    *z = FixedDiv(*z, len);
}

// 0x55e6a0: an estimate of the length of a vector from the absolute
// values of its components: the largest + 11/32 of the middle one + 1/4
// of the smallest.
int Distance(int a, int b, int c)
{
    int t;

    if (a < b) {
        t = a;
        a = b;
        b = t;
    }
    if (a < c) {
        t = a;
        a = c;
        c = t;
    }
    if (b < c) {
        t = b;
        b = c;
        c = t;
    }
    return a + (b * 11 >> 5) + (c >> 2);
}

// 0x55e6e0: the sine and the cosine of an angle (0x100000000 is a turn),
// interpolated between the 1024 steps of the table.
void SinCos2(int angle, int *sin, int *cos)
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

// 0x55e750: the sine and the cosine of the nearest step of the table.
void SinCos(int angle, int *sin, int *cos)
{
    unsigned int i = (unsigned int)(angle + 0x200000) >> 22;

    *sin = g_SinTable[i];
    *cos = g_CosTable[i];
}

// 0x55e780
int RandomB(void)
{
    int seed = g_SeedB;
    int r;

    NEXTRANDOM(seed, r);
    g_SeedB = seed;
    return r;
}

// 0x55e7c0
void SeedRandomC(int seed)
{
    g_SeedC = seed;
}

// 0x55e7d0
int RandomC(void)
{
    int seed = g_SeedC;
    int r;

    NEXTRANDOM(seed, r);
    g_SeedC = seed;
    return r;
}

// 0x55e810
void SeedRandomB(int seed)
{
    g_SeedB = seed;
}

// 0x55e820
int Random(void)
{
    int seed = g_Seed;
    int r;

    NEXTRANDOM(seed, r);
    g_Seed = seed;
    return r;
}

// 0x55e860
void SeedRandomD(int seed)
{
    g_SeedD = seed;
}

// 0x55e870
int RandomD(void)
{
    int seed = g_SeedD;
    int r;

    NEXTRANDOM(seed, r);
    g_SeedD = seed;
    return r;
}

// 0x55e8b0: out = a x b (16.16).
void Cross(VECTOR *out, VECTOR *a, VECTOR *b)
{
    out->x = FixedMul(a->y, b->z) - FixedMul(b->y, a->z);
    out->y = FixedMul(b->x, a->z) - FixedMul(a->x, b->z);
    out->z = FixedMul(a->x, b->y) - FixedMul(b->x, a->y);
}

// 0x55e960: the matrices are 2.22 fixed point.
void IdentityMatrix(MATRIX *m)
{
    memset(m, 0, sizeof(MATRIX));
    m->m[0] = m->m[5] = m->m[10] = 0x400000;
}

// 0x55e990: a rotation about the axis 0 (x), 1 (y) or 2 (z), given the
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

// 0x55ea30
void TranslationMatrix(MATRIX *m, int x, int y, int z)
{
    IdentityMatrix(m);
    m->m[3] = x;
    m->m[7] = y;
    m->m[11] = z;
}

// 0x55ed70: the inverse of a rotation, a uniform scale (16.16) and a
// translation: the transposed rotation divided by the square of the
// scale, and the negated translation (not rotated).
void InvertScaledMatrix(MATRIX *m, MATRIX *out, int scale)
{
    int s;

    out->m[3] = -m->m[3];
    out->m[7] = -m->m[7];
    out->m[11] = -m->m[11];
    out->m[15] = 0x400000;
    s = FixedMul22(scale << 6, scale << 6);
    s = Recip22(s);
    out->m[0] = FixedMul22(s, m->m[0]);
    out->m[1] = FixedMul22(s, m->m[4]);
    out->m[2] = FixedMul22(s, m->m[8]);
    out->m[4] = FixedMul22(s, m->m[1]);
    out->m[5] = FixedMul22(s, m->m[5]);
    out->m[6] = FixedMul22(s, m->m[9]);
    out->m[8] = FixedMul22(s, m->m[2]);
    out->m[9] = FixedMul22(s, m->m[6]);
    out->m[10] = FixedMul22(s, m->m[10]);
}

// 0x55ee80: the inverse of a rotation and translation: the transposed
// rotation and the negated translation (not rotated).
void InvertMatrix(MATRIX *m, MATRIX *out)
{
    out->m[3] = -m->m[3];
    out->m[7] = -m->m[7];
    out->m[11] = -m->m[11];
    out->m[0] = m->m[0];
    out->m[1] = m->m[4];
    out->m[2] = m->m[8];
    out->m[4] = m->m[1];
    out->m[5] = m->m[5];
    out->m[6] = m->m[9];
    out->m[8] = m->m[2];
    out->m[9] = m->m[6];
    out->m[10] = m->m[10];
}

// 0x560160: out = m * in (with the translation).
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

// 0x560240: out = m * in (without the translation).
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out)
{
    int x;
    int y;
    int z;

    x = Dot22(&m->m[0], in);
    y = Dot22(&m->m[4], in);
    z = Dot22(&m->m[8], in);
    out->x = x;
    out->y = y;
    out->z = z;
}

// 0x560310: the first column of a matrix as a 16.16 vector.
void MatrixColumn0(MATRIX *m, VECTOR *v)
{
    v->x = m->m[0] >> 6;
    v->y = m->m[4] >> 6;
    v->z = m->m[8] >> 6;
}

// 0x560340: the point at the distance dist in front of a place.
void PointAhead(VECTOR *out, PLACE *place, int dist)
{
    MATRIX m;

    IdentityMatrix(&m);
    RotateMatrix(&m, place->angle.x, place->angle.y, place->angle.z);
    out->x = dist;
    out->y = 0;
    out->z = 0;
    TransformDir(&m, out, out);
    out->x += place->pos.x;
    out->y += place->pos.y;
    out->z += place->pos.z;
}

// 0x560480: the rotation of a quaternion (x, y, z, w).
void QuatToMatrix3(float *q, MATRIX3F *m)
{
    float x2 = q[0] + q[0];
    float y2 = q[1] + q[1];
    float z2 = q[2] + q[2];
    float xx = q[0] * x2;
    float xy = q[0] * y2;
    float xz = q[0] * z2;
    float yy = q[1] * y2;
    float yz = q[1] * z2;
    float zz = q[2] * z2;
    float wx = q[3] * x2;
    float wy = q[3] * y2;
    float wz = q[3] * z2;

    m->m[0][0] = 1.0f - (yy + zz);
    m->m[0][1] = xy + wz;
    m->m[0][2] = xz - wy;
    m->m[1][0] = xy - wz;
    m->m[1][1] = 1.0f - (xx + zz);
    m->m[1][2] = yz + wx;
    m->m[2][0] = xz + wy;
    m->m[2][1] = yz - wx;
    m->m[2][2] = 1.0f - (xx + yy);
}

// 0x560b70
void TransposeMatrix3(MATRIX3F *m, MATRIX3F *out)
{
    MATRIX3F t;

    t.m[0][0] = m->m[0][0];
    t.m[1][0] = m->m[0][1];
    t.m[2][0] = m->m[0][2];
    t.m[0][1] = m->m[1][0];
    t.m[1][1] = m->m[1][1];
    t.m[2][1] = m->m[1][2];
    t.m[0][2] = m->m[2][0];
    t.m[1][2] = m->m[2][1];
    t.m[2][2] = m->m[2][2];
    *out = t;
}

// 0x560bd0: a 4x4 matrix (by columns) of a 3x3 one.
void Matrix3ToMatrix4(MATRIX3F *m, float *out)
{
    out[0] = m->m[0][0];
    out[4] = m->m[0][1];
    out[8] = m->m[0][2];
    out[12] = 0.0f;
    out[1] = m->m[1][0];
    out[5] = m->m[1][1];
    out[9] = m->m[1][2];
    out[13] = 0.0f;
    out[2] = m->m[2][0];
    out[6] = m->m[2][1];
    out[10] = m->m[2][2];
    out[14] = 0.0f;
    out[3] = 0.0f;
    out[7] = 0.0f;
    out[11] = 0.0f;
    out[15] = 1.0f;
}
