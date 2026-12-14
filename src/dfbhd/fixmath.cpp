// fixmath.cpp -- the fixed-point math of the game: the conversions to the
// vectors and matrices of Direct3D, the sine table, the distance estimate,
// the random generators, the matrices of a place and the transforms of
// points and directions.
// Reconstructed for dfsrc from dfbhd.exe (0x55d400..0x560c40). The start
// is probable: ptlfiles.cpp calls VecToD3D (0x55d5d0) and D3DToVec
// (0x55d610) and does not inline them (/Ob2 inlines the functions of the
// same file, also those that come later), thus they are in another object.

#include "dfint.h"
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
void RotateMatrix(MATRIX *m, int x, int y, int z);
void PointAhead(VECTOR *out, PLACE *place, DFINT dist);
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

// 0x55d780: a * b (the last column of both is 0, 0, 0, 1), in a static
// matrix.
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

// 0x55d920: the inverse of a matrix (its last column is 0, 0, 0, 1), in a
// static matrix.
// near: retail stores d and multiplies c0 by it from memory (fstps,
// fmuls); this keeps d on the FPU stack (FPU stack bookkeeping). Also,
// retail loads m[1] before m[10] (r.m[1]) and m[1], m[2] before m[6],
// m[5] (r.m[2]); ours the other way. VC6 ignores the source order of
// these operands. m->m[i] (not a pointer local a) gives retail's order in
// c0 and d. Tried: c0 * d, a volatile d, d assigned after its
// declaration.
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

// 0x55dad0: a rotation about the axis 0, 1 or 2 by the cosine c and the
// sine s (2.22).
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

// 0x55db60: the matrix of Direct3D of a place (the rotations about z, y
// and x of the game, then the position).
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

// 0x55dcd0: the same with a uniform scale (16.16).
void FPlaceMatrixEx(FMATRIX *m, PLACE *p, unsigned int scale)
{
    FMATRIX r;
    int s, c;

    memset(&r, 0, sizeof(r));
    r.m[15] = 1.0f;
    r.m[0] = r.m[5] = r.m[10] = scale * (1.0f / 65536.0f);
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

// 0x55de40: the same about the position: the inverse translation first.
void FPlaceMatrix2(FMATRIX *m, PLACE *p)
{
    FMATRIX r;
    int s, c;

    memset(&r, 0, sizeof(r));
    r.m[15] = r.m[0] = r.m[5] = r.m[10] = 1.0f;
    r.m[12] = p->pos.y * (1.0f / 65536.0f);
    r.m[13] = -p->pos.z * (1.0f / 65536.0f);
    r.m[14] = -p->pos.x * (1.0f / 65536.0f);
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

// 0x55dfe0: a rotation whose z axis is the direction dir (Direct3D), in a
// static matrix. The axes are stored a column after the other.
FMATRIX *FMatrixFromDir(D3DXVECTOR3 *dir)
{
    static FMATRIX r;
    D3DXVECTOR3 x, y, z;

    z = *dir;
    NormalizeF(z);
    x.x = z.z;
    x.y = 0.0f;
    x.z = -z.x;
    NormalizeF(x);
    D3DXVec3Cross(&y, &z, &x);
    NormalizeF(y);

    memset(&r, 0, sizeof(r));
    r.m[0] = x.x;
    r.m[4] = x.y;
    r.m[8] = x.z;
    r.m[1] = y.x;
    r.m[5] = y.y;
    r.m[9] = y.z;
    r.m[2] = z.x;
    r.m[6] = z.y;
    r.m[10] = z.z;
    r.m[15] = 1.0f;
    return &r;
}

// 0x55e1a0: out = in * m (16.16 points; the axes are not exchanged).
void FTransformPoint(FMATRIX *m, VECTOR *in, VECTOR *out)
{
    float z = (float)in->z;
    float y = (float)in->y;
    float x = (float)in->x;
    int rx, ry, rz;

    ry = (int)(x * m->m[1] + y * m->m[5] + z * m->m[9] + m->m[13] * 65536.0f);
    rz = (int)(x * m->m[2] + y * m->m[6] + z * m->m[10] + m->m[14] * 65536.0f);
    rx = (int)(x * m->m[0] + y * m->m[4] + z * m->m[8] + m->m[12] * 65536.0f);

    out->x = rx;
    out->y = ry;
    out->z = rz;
}

// 0x55e230: out = (in, 1) * m.
void FTransform4(FMATRIX *m, D3DXVECTOR3 *in, D3DXVECTOR4 *out)
{
    D3DXVECTOR4 r;

    r.x = m->m[0] * in->x + m->m[4] * in->y + m->m[8] * in->z + m->m[12];
    r.y = m->m[1] * in->x + m->m[5] * in->y + m->m[9] * in->z + m->m[13];
    r.z = m->m[2] * in->x + m->m[6] * in->y + m->m[10] * in->z + m->m[14];
    r.w = m->m[3] * in->x + m->m[7] * in->y + m->m[11] * in->z + m->m[15];
    *out = r;
}

// A row of a matrix (2.22) times a vector, with a 64-bit sum, rounded.
#pragma warning(disable: 4035)
#ifdef DFSRC_NOASM
inline int Dot22(int *row, VECTOR *v)
{
    __int64 t = (__int64)row[0] * v->x + (__int64)row[1] * v->y + (__int64)row[2] * v->z;
    return (int)(unsigned int)((t + 0x200000) >> 22);
}
#else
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
#endif
#pragma warning(default: 4035)

// 1 / b (2.22, unsigned).
#pragma warning(disable: 4035)
#ifdef DFSRC_NOASM
inline int Recip22(int b)
{
    return (int)(unsigned int)(((unsigned __int64)1 << 44) / (unsigned int)b);
}
#else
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
#endif
#pragma warning(default: 4035)

// The next value of a generator: seed = rol(rol(seed, 11) + seed, 4) ^ 1;
// the random number is its low 16 bits.
#ifdef DFSRC_NOASM
#define DFSRC_ROL(x, n) (((unsigned int)(x) << (n)) | ((unsigned int)(x) >> (32 - (n))))
#define NEXTRANDOM(seed, r) \
    seed = (int)(DFSRC_ROL(DFSRC_ROL(seed, 11) + (unsigned int)(seed), 4) ^ 1); \
    r = seed & 0xffff
#else
#define NEXTRANDOM(seed, r) \
    __asm mov eax, seed \
    __asm rol eax, 11 \
    __asm add eax, seed \
    __asm rol eax, 4 \
    __asm xor eax, 1 \
    __asm mov seed, eax \
    __asm and eax, 0FFFFh \
    __asm mov r, eax
#endif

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
#ifdef DFSRC_NOASM
    len = (int)lrint(sqrt((double)len));   // (fistp: the nearest, ties to even)
#else
    __asm {
        fild len
        fsqrt
        fistp len
    }
#endif
    len = len << 8 | 0x80;
    *x = FixedDiv(*x, len);
    *y = FixedDiv(*y, len);
    *z = FixedDiv(*z, len);
}

// The sine and the cosine of an angle (0x100000000 is a turn),
// interpolated between the 1024 steps of the table. MatrixToPlace
// (0x55e450) has it inline; SinCos2 is its copy that is not inlined.
inline void SinCosLerp(int angle, int *sin, int *cos)
{
    unsigned int i = (unsigned int)angle >> 22;
    int frac = angle & 0x3fffff;
    int base;
    int d;

    base = g_SinTable[i];
    d = g_SinTable[i + 1] - base;
#ifdef DFSRC_NOASM
    *sin = (int)(unsigned int)(((__int64)frac * d) >> 22) + base;
#else
    __asm {
        mov eax, frac
        mov ecx, d
        imul ecx
        mov ecx, sin
        shrd eax, edx, 22
        add eax, base
        mov [ecx], eax
    }
#endif
    base = g_CosTable[i];
    d = g_CosTable[i + 1] - base;
#ifdef DFSRC_NOASM
    *cos = (int)(unsigned int)(((__int64)frac * d) >> 22) + base;
#else
    __asm {
        mov eax, frac
        mov ecx, d
        imul ecx
        mov ecx, cos
        shrd eax, edx, 22
        add eax, base
        mov [ecx], eax
    }
#endif
}

// Turns (y, x) by the angle of the sine s and the cosine c (2.22).
#define ROTATE22(y, x, c, s) \
    t = y; \
    y = FixedMul22(y, c) + FixedMul22(x, s); \
    x = FixedMul22(x, c) - FixedMul22(t, s)

// 0x55e450: the place of a matrix: the angles (yaw, pitch, roll) of the
// rotation and the translation. The second and the third rotation use the
// cosine of the pitch first: with the sine first (as before), the roll of
// each emplaced weapon was wrong, and the view of its gunner rolled.
void MatrixToPlace(PLACE *p, MATRIX *m)
{
    int x0, y0, z0;
    int x2, y2, z2;
    int t;
    int s, c;
    int s2, c2;

    y2 = -m->m[6];
    z2 = m->m[10];
    y0 = -m->m[4];
    x2 = m->m[2];
    z0 = m->m[8];
    x0 = m->m[0];
    p->angle.x = (int)(atan2((double)y0, (double)x0) * -683565275.5764316);
    SinCosLerp(p->angle.x, &s, &c);
    ROTATE22(y2, x2, c, s);
    ROTATE22(y0, x0, c, s);
    p->angle.y = (int)(atan2((double)z0, (double)x0) * 683565275.5764316);
    SinCosLerp(p->angle.y, &s2, &c2);
    ROTATE22(x2, z2, c2, s2);
    ROTATE22(x0, z0, c2, s2);
    p->angle.z = (int)(atan2((double)y2, (double)z2) * 683565275.5764316);
    p->pos.x = m->m[3];
    p->pos.y = m->m[7];
    p->pos.z = m->m[11];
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

// 0x55e6e0: SinCosLerp, not inlined into the matrices of Direct3D before
// it (0x55db60): see docs/DFBHD.md, the objects of cl 8799.
#pragma auto_inline(off)
void SinCos2(int angle, int *sin, int *cos)
{
    SinCosLerp(angle, sin, cos);
}
#pragma auto_inline(on)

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

// 0x55e7c0: sets the seed of RandomD.
void SeedRandomC(int seed)
{
    g_SeedD = seed;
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

// 0x55e810: sets the seed of RandomC.
void SeedRandomB(int seed)
{
    g_SeedC = seed;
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

// 0x55e860: sets the seed of RandomB.
void SeedRandomD(int seed)
{
    g_SeedB = seed;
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

#pragma warning(disable: 4035)
// The product of a row of a matrix and a column of another (2.22, a 64-bit
// sum, rounded).
#ifdef DFSRC_NOASM
inline int DotColumn22(int *row, int *col)
{
    __int64 t = (__int64)row[0] * col[0] + (__int64)row[1] * col[4] + (__int64)row[2] * col[8];
    return (int)(unsigned int)((t + 0x200000) >> 22);
}
#else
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
#endif
#pragma warning(default: 4035)

// 0x55ea70: out = a * b (the rotation and the translation; the last row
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

// 0x55eee0: the matrix of a place: the rotation about x (the roll, angle
// z), then about y (angle y), then about z (the yaw, angle x), and the
// position. The swap of cur and other sets other first; cur and other
// are declared last (then other is in a stack slot, as in retail).
void PlaceMatrix(MATRIX *m, PLACE *p)
{
    MATRIX r;
    int s;
    int c;
    MATRIX *t;
    MATRIX *cur;
    MATRIX *other;

    cur = &r;
    other = m;
    memset(&r, 0, sizeof(r));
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
        t = other;
        other = cur;
        cur = t;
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
        t = other;
        other = cur;
        cur = t;
    }
    cur->m[3] = p->pos.x;
    cur->m[7] = p->pos.y;
    cur->m[11] = p->pos.z;
    if (cur != m)
        memcpy(m, &r, 12 * sizeof(int));
}

// 0x55f260: the same with a uniform scale (16.16). r is a MATRIX (the
// frame of retail), of which the first 12 values are used.
void PlaceMatrixEx(MATRIX *m, PLACE *p, int scale)
{
    MATRIX r;
    int c;
    int s;
    MATRIX *t;
    MATRIX *cur;
    MATRIX *other;

    cur = &r;
    other = m;
    memset(&r, 0, 12 * sizeof(int));
    if (p->angle.z) {
        SinCos2(p->angle.z, &s, &c);
        scale <<= 6;
        cur->m[0] = scale;
        cur->m[5] = FixedMul22(c, scale);
        cur->m[6] = FixedMul22(-s, scale);
        cur->m[9] = FixedMul22(s, scale);
        cur->m[10] = FixedMul22(c, scale);
    } else {
        cur->m[0] = cur->m[5] = cur->m[10] = scale << 6;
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
        t = other;
        other = cur;
        cur = t;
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
        t = other;
        other = cur;
        cur = t;
    }
    cur->m[3] = p->pos.x;
    cur->m[7] = p->pos.y;
    cur->m[11] = p->pos.z;
    if (cur != m)
        memcpy(m, &r, 12 * sizeof(int));
}

// 0x55f600: the matrix of a place about its position: the position, then
// the rotations about x (angle z), y (angle y) and z (angle x). At the
// end retail sets the position again: the rotations do not move it (our
// source rotated it before). near: the order of the first stores (retail
// loads p first and stores the diagonal from m[0]; the forms of the
// assignments and their order do not give it).
void PlaceMatrix2(MATRIX *m, PLACE *p)
{
    MATRIX r;
    int s;
    int c;
    MATRIX *t;
    MATRIX *cur;
    MATRIX *other;

    cur = &r;
    other = m;
    cur->m[0] = cur->m[5] = cur->m[10] = 0x400000;
    cur->m[3] = p->pos.x;
    cur->m[7] = p->pos.y;
    cur->m[11] = p->pos.z;
    cur->m[1] = cur->m[2] = cur->m[4] = cur->m[6] = cur->m[8] = cur->m[9] = 0;
    if (p->angle.z) {
        SinCos2(p->angle.z, &s, &c);
        other->m[0] = cur->m[0];
        other->m[1] = cur->m[1];
        other->m[2] = cur->m[2];
        other->m[3] = cur->m[3];
        other->m[4] = FixedMul22(c, cur->m[4]) + FixedMul22(-s, cur->m[8]);
        other->m[5] = FixedMul22(c, cur->m[5]) + FixedMul22(-s, cur->m[9]);
        other->m[6] = FixedMul22(c, cur->m[6]) + FixedMul22(-s, cur->m[10]);
        other->m[7] = FixedMul22(c, cur->m[7]) + FixedMul22(-s, cur->m[11]);
        other->m[8] = FixedMul22(s, cur->m[4]) + FixedMul22(c, cur->m[8]);
        other->m[9] = FixedMul22(s, cur->m[5]) + FixedMul22(c, cur->m[9]);
        other->m[10] = FixedMul22(s, cur->m[6]) + FixedMul22(c, cur->m[10]);
        other->m[11] = FixedMul22(s, cur->m[7]) + FixedMul22(c, cur->m[11]);
        t = other;
        other = cur;
        cur = t;
    }
    if (p->angle.y) {
        SinCos2(p->angle.y, &s, &c);
        other->m[0] = FixedMul22(c, cur->m[0]) + FixedMul22(-s, cur->m[8]);
        other->m[1] = FixedMul22(c, cur->m[1]) + FixedMul22(-s, cur->m[9]);
        other->m[2] = FixedMul22(c, cur->m[2]) + FixedMul22(-s, cur->m[10]);
        other->m[3] = FixedMul22(c, cur->m[3]) + FixedMul22(-s, cur->m[11]);
        other->m[4] = cur->m[4];
        other->m[5] = cur->m[5];
        other->m[6] = cur->m[6];
        other->m[7] = cur->m[7];
        other->m[8] = FixedMul22(s, cur->m[0]) + FixedMul22(c, cur->m[8]);
        other->m[9] = FixedMul22(s, cur->m[1]) + FixedMul22(c, cur->m[9]);
        other->m[10] = FixedMul22(s, cur->m[2]) + FixedMul22(c, cur->m[10]);
        other->m[11] = FixedMul22(s, cur->m[3]) + FixedMul22(c, cur->m[11]);
        t = other;
        other = cur;
        cur = t;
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
        t = other;
        other = cur;
        cur = t;
    }
    cur->m[3] = p->pos.x;
    cur->m[7] = p->pos.y;
    cur->m[11] = p->pos.z;
    if (cur != m)
        memcpy(m, &r, 12 * sizeof(int));
}

// 0x55fb10: makes the rotation of a matrix orthonormal again: each axis
// is the cross product of the two others, then each column gets the
// length 1 (2.22).
// near: in the third column retail squares m[10] (kept in a stack slot)
// first; this squares m[2] first (the order of the source does not change
// it: five orders of the three squares and parentheses were tried).
void OrthoMatrix(MATRIX *mat)
{
    int *m = mat->m;
    double d;

    m[0] = FixedMul22(m[5], m[10]) - FixedMul22(m[9], m[6]);
    m[4] = FixedMul22(m[9], m[2]) - FixedMul22(m[1], m[10]);
    m[8] = FixedMul22(m[1], m[6]) - FixedMul22(m[5], m[2]);
    m[1] = FixedMul22(m[6], m[8]) - FixedMul22(m[10], m[4]);
    m[5] = FixedMul22(m[10], m[0]) - FixedMul22(m[2], m[8]);
    m[9] = FixedMul22(m[2], m[4]) - FixedMul22(m[6], m[0]);
    m[2] = FixedMul22(m[4], m[9]) - FixedMul22(m[8], m[5]);
    m[6] = FixedMul22(m[8], m[1]) - FixedMul22(m[0], m[9]);
    m[10] = FixedMul22(m[0], m[5]) - FixedMul22(m[4], m[1]);
    d = sqrt((double)m[0] * m[0] + (double)m[4] * m[4] + (double)m[8] * m[8]);
    if (d != 0.0) {
        d = 4194304.0 / d;
        m[0] = (int)(m[0] * d);
        m[4] = (int)(m[4] * d);
        m[8] = (int)(m[8] * d);
    }
    d = sqrt((double)m[1] * m[1] + (double)m[5] * m[5] + (double)m[9] * m[9]);
    if (d != 0.0) {
        d = 4194304.0 / d;
        m[1] = (int)(m[1] * d);
        m[5] = (int)(m[5] * d);
        m[9] = (int)(m[9] * d);
    }
    d = sqrt((double)m[2] * m[2] + (double)m[6] * m[6] + (double)m[10] * m[10]);
    if (d != 0.0) {
        d = 4194304.0 / d;
        m[2] = (int)(m[2] * d);
        m[6] = (int)(m[6] * d);
        m[10] = (int)(m[10] * d);
    }
}

// 0x55fe00: turns m by the angles x, y and z (0x100000000 is a turn):
// the rotation about z, then about y, then about x, times m. As
// PlaceMatrix: the swap sets other first; the locals in retail's order.
void RotateMatrix(MATRIX *m, int x, int y, int z)
{
    MATRIX a;
    MATRIX b;
    int s;
    int c;
    MATRIX *t;
    MATRIX *cur;
    MATRIX *other;

    cur = &a;
    other = &b;
    memset(&a, 0, sizeof(a));
    if (z) {
        SinCos2(z, &s, &c);
        cur->m[0] = 0x400000;
        cur->m[5] = c;
        cur->m[6] = -s;
        cur->m[9] = s;
        cur->m[10] = c;
    } else {
        cur->m[0] = cur->m[5] = cur->m[10] = 0x400000;
    }
    if (y) {
        SinCos2(y, &s, &c);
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
        t = other;
        other = cur;
        cur = t;
    }
    if (x) {
        SinCos2(x, &s, &c);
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
        t = other;
        other = cur;
        cur = t;
    }
    MulMatrix(m, cur, m);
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
void PointAhead(VECTOR *out, PLACE *place, DFINT dist)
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

// A quaternion (x, y, z, w).
struct QUAT {
    float x, y, z, w;

    QUAT();
};

// 0x560470
QUAT::QUAT()
{
    x = 0.0f;
    y = 0.0f;
    z = 0.0f;
    w = 0.0f;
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

// 0x560550: the quaternion (x, y, z, w) of a rotation.
void MatrixToQuat3(MATRIX3F *m, float *q)
{
    float tr = m->m[1][1] + m->m[0][0] + m->m[2][2];
    float s;
    int i;

    if (tr > 0.0f) {
        s = (float)sqrt(tr + 1.0f);
        q[3] = s * 0.5f;
        s = 0.5f / s;
        q[0] = (m->m[1][2] - m->m[2][1]) * s;
        q[1] = (m->m[2][0] - m->m[0][2]) * s;
        q[2] = (m->m[0][1] - m->m[1][0]) * s;
        return;
    }
    if (m->m[0][0] > m->m[1][1])
        i = m->m[2][2] > m->m[0][0] ? 2 : 0;
    else
        i = m->m[2][2] > m->m[1][1] ? 2 : 1;
    switch (i) {
    case 2:
        s = (float)sqrt(m->m[2][2] - m->m[0][0] - m->m[1][1] + 1.0f);
        q[2] = s * 0.5f;
        s = 0.5f / s;
        q[0] = (m->m[2][0] + m->m[0][2]) * s;
        q[1] = (m->m[2][1] + m->m[1][2]) * s;
        q[3] = (m->m[0][1] - m->m[1][0]) * s;
        break;
    case 1:
        s = (float)sqrt(m->m[1][1] - m->m[2][2] - m->m[0][0] + 1.0f);
        q[1] = s * 0.5f;
        s = 0.5f / s;
        q[2] = (m->m[2][1] + m->m[1][2]) * s;
        q[0] = (m->m[1][0] + m->m[0][1]) * s;
        q[3] = (m->m[2][0] - m->m[0][2]) * s;
        break;
    case 0:
        s = (float)sqrt(m->m[0][0] - m->m[1][1] - m->m[2][2] + 1.0f);
        q[0] = s * 0.5f;
        s = 0.5f / s;
        q[1] = (m->m[1][0] + m->m[0][1]) * s;
        q[2] = (m->m[2][0] + m->m[0][2]) * s;
        q[3] = (m->m[1][2] - m->m[2][1]) * s;
        break;
    }
}

// 0x5606d0: the spherical interpolation of two quaternions.
// near (265 of 267 bytes): two places. (1) In cosom retail loads to[2]
// and multiplies by from[2]; ours loads from[2]. (2) In res[3] retail
// multiplies scale0 by from[3] first (`fxch; fmuls 0xc(%esi); fxch; fmuls
// -0x4(%ebp)`); ours multiplies scale1 by to1[3] first.
// Wave 6: scale0 and scale1 are float (with double VC6 loads the float
// operand and multiplies by the register; retail has `fld %st(1); fmuls
// mem`), and the sums are scale0 * from + scale1 * to1. The order of the
// operands in the source has no effect on (1) and (2) (16 forms of
// res[2] and res[3], 8 forms of cosom); the split of cosom in statements
// has: one statement gives from[2], from[1], to[3] (and (2)); four `+=`
// statements give retail's cosom but scale1 first in res[2] and res[3];
// three terms and one `+=` (this form) is the nearest.
// In this form the 16 operand orders of the four products of cosom and 7
// operand orders of res[2] and res[3] give the same code. With the four
// `+=` statements no change from: the declaration order of the scales and
// of to1, memcpy for the copy of to, double scales (271 bytes).
void QuatSlerp(float *from, float *to, float t, float *res)
{
    float to1[4];
    float cosom, omega, sinom;
    float scale0, scale1;

    cosom = to[3] * from[3] + to[2] * from[2] + from[1] * to[1];
    cosom += from[0] * to[0];
    if (cosom < 0.0f) {
        cosom = -cosom;
        to1[0] = -to[0];
        to1[1] = -to[1];
        to1[2] = -to[2];
        to1[3] = -to[3];
    } else {
        to1[0] = to[0];
        to1[1] = to[1];
        to1[2] = to[2];
        to1[3] = to[3];
    }
    if (1.0f - cosom > 0.01f) {
        omega = (float)acos(cosom);
        sinom = (float)sin(omega);
        scale0 = (float)(sin((1.0f - t) * omega) / sinom);
        scale1 = (float)(sin(t * omega) / sinom);
    } else {
        scale0 = 1.0f - t;
        scale1 = t;
    }
    res[0] = scale0 * from[0] + scale1 * to1[0];
    res[1] = scale0 * from[1] + scale1 * to1[1];
    res[2] = scale0 * from[2] + scale1 * to1[2];
    res[3] = scale0 * from[3] + scale1 * to1[3];
}

// 0x5607e0: out = a * b.
// near: the order of the terms (a and b in other registers). The literal
// order of retail's terms (fld x; fmul y as x * y) does not give it: VC6
// reorders the sums.
// Wave 4: the order that VC6 gives to one statement depends on the other
// statements (not on names or on the count of declarations). A random
// search and a hill-climb search on the order of the terms, the order of
// the operands and the parentheses of each statement gave retail's code
// for 4 of the 9 statements at most (statements 1, 2 and 5 almost
// never). Parameters as float pointers, as references, as flat arrays
// and as float[3][3] gave no better result. The source is probably of
// another form (a macro or loops that VC6 unrolls).
// The nearcheck FIELD findings are this order of the terms only.
void MulMatrix3(MATRIX3F *a, MATRIX3F *b, MATRIX3F *out)
{
    out->m[0][0] = b->m[1][0] * a->m[0][1] + b->m[2][0] * a->m[0][2] + a->m[0][0] * b->m[0][0];
    out->m[0][1] = b->m[2][1] * a->m[0][2] + a->m[0][0] * b->m[0][1] + b->m[1][1] * a->m[0][1];
    out->m[0][2] = b->m[2][2] * a->m[0][2] + b->m[1][2] * a->m[0][1] + b->m[0][2] * a->m[0][0];
    out->m[1][0] = a->m[1][0] * b->m[0][0] + b->m[1][0] * a->m[1][1] + a->m[1][2] * b->m[2][0];
    out->m[1][1] = a->m[1][2] * b->m[2][1] + a->m[1][0] * b->m[0][1] + b->m[1][1] * a->m[1][1];
    out->m[1][2] = b->m[1][2] * a->m[1][1] + b->m[0][2] * a->m[1][0] + a->m[1][2] * b->m[2][2];
    out->m[2][0] = a->m[2][2] * b->m[2][0] + a->m[2][1] * b->m[1][0] + a->m[2][0] * b->m[0][0];
    out->m[2][1] = a->m[2][2] * b->m[2][1] + a->m[2][0] * b->m[0][1] + a->m[2][1] * b->m[1][1];
    out->m[2][2] = b->m[0][2] * a->m[2][0] + a->m[2][1] * b->m[1][2] + a->m[2][2] * b->m[2][2];
}

// The sine and cosine of a (double) into the floats s and c.
#ifdef DFSRC_NOASM
#define FSINCOS(a, s, c) { s = (float)sin(a); c = (float)cos(a); }
#else
#define FSINCOS(a, s, c) __asm fld a __asm fsincos __asm fstp c __asm fstp s
#endif
// The rotation of the pair (u, v) by the angle of c and s.
#define ROT(u, v) { float u0 = u, v0 = v; u = u0 * c - v0 * s; v = u0 * s + v0 * c; }

// 0x5608d0: the rotation of the angles x, y, z (degrees): about z, then y,
// then x.
// near (size exact): the schedule of push edi, of the first fmull and
// fstpl, and of pop edi. Tried: a before and after the memset and each
// store of 1.0, a chain of the three stores. The local t gives retail's
// v0 * c first (with `v0 * c + u0 * s` VC6 computes u0 * s first).
// Wave 5: the differences are only places in the schedule (retail: `flds;
// fchs; push %edi; xor %eax,%eax; fmull`, the `fstpl` after the first
// store of 1.0, and `pop %edi` 19 instructions later, in the second ROT of
// the last group). No change from: a in each of its places, a in a block
// of its own for each angle, the __asm as one block or four blocks.
void AnglesToMatrix3(MATRIX3F *m, float x, float y, float z)
{
    double a;
    float c, s;

    memset(m, 0, sizeof(*m));
    a = -z * 0.017453292519943295;
    m->m[0][0] = 1.0f;
    m->m[1][1] = 1.0f;
    m->m[2][2] = 1.0f;
    FSINCOS(a, s, c);
    ROT(m->m[0][0], m->m[0][1]);
    ROT(m->m[1][0], m->m[1][1]);
    ROT(m->m[2][0], m->m[2][1]);
    a = -y * 0.017453292519943295;
    FSINCOS(a, s, c);
    ROT(m->m[0][1], m->m[0][2]);
    ROT(m->m[1][1], m->m[1][2]);
    {
        float u0 = m->m[2][1], v0 = m->m[2][2];
        m->m[2][1] = u0 * c - v0 * s;
        float t = v0 * c;
        m->m[2][2] = t + u0 * s;
    }
    a = -x * 0.017453292519943295;
    FSINCOS(a, s, c);
    ROT(m->m[0][0], m->m[0][2]);
    ROT(m->m[1][0], m->m[1][2]);
    ROT(m->m[2][0], m->m[2][2]);
}

// 0x560a80: the angles x, y, z (degrees) of a rotation; each output may be
// 0.
// near: the operands of the products (retail loads m.. and multiplies by c,
// s in memory; this loads c, s), and retail loads r[2][1] for the second
// atan2 after its second argument. The array r gives retail's frame (0x2c)
// and stack slots (six floats were 12 bytes short). Tried: the operand
// orders of the products, r[1][0] * c in place of t * c.
void Matrix3ToAngles(MATRIX3F *m, float *x, float *y, float *z)
{
    float r[3][3];
    double a;
    float c, s, t;

    r[1][0] = m->m[1][0];
    r[1][1] = m->m[1][1];
    r[1][2] = m->m[1][2];
    r[2][0] = m->m[2][0];
    r[2][1] = m->m[2][1];
    r[2][2] = m->m[2][2];
    a = atan2(r[2][0], r[2][2]);
    if (x)
        *x = (float)(a * 57.29577951308232);
    if (!y && !z)
        return;
    FSINCOS(a, s, c);
    t = r[1][0];
    r[1][0] = t * c - r[1][2] * s;
    r[1][2] = r[1][2] * c + t * s;
    a = atan2(r[2][1], r[2][0] * s + r[2][2] * c);
    if (y)
        *y = (float)(a * 57.29577951308232);
    if (!z)
        return;
    FSINCOS(a, s, c);
    *z = (float)(atan2(r[1][0], r[1][1] * c - r[1][2] * s) * 57.29577951308232);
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
