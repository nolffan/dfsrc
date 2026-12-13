// noasm-file: src/dfbhd/fixmath.cpp
// noasm-names: Normalize MatrixToPlace SinCos2 RandomB RandomC Random RandomD MulMatrix InvertScaledMatrix TransformPoint TransformDir AnglesToMatrix3 Matrix3ToAngles FixedMul FixedMul22 FixedDiv Dot22 Recip22 DotColumn22 SinCosLerp
//
// tests/noasm/test_fixmath.cpp -- fixmath.cpp's C versions (vecmath.h's
// FixedMul, FixedMul22, FixedDiv; Dot22, Recip22, DotColumn22, SinCosLerp,
// the random generators, Normalize's square root, the sine and cosine of
// FSINCOS) against its assembly, through the functions that use them.
#include <math.h>
#include <d3dx8math.h>
#include "object.h"
#include "world.h"
#include "noasm_test.h"

struct MATRIX3F { float m[3][3]; };

extern "C" {
void InitSinTable(void);
#define BOTH(ret, name, params) ret name params; ret noasm_##name params;
BOTH(void, Normalize, (int *x, int *y, int *z))
BOTH(void, MatrixToPlace, (PLACE *p, MATRIX *m))
BOTH(void, SinCos2, (int angle, int *sin, int *cos))
BOTH(int, RandomB, (void))
BOTH(int, RandomC, (void))
BOTH(int, Random, (void))
BOTH(int, RandomD, (void))
BOTH(void, MulMatrix, (MATRIX *a, MATRIX *b, MATRIX *out))
BOTH(void, InvertScaledMatrix, (MATRIX *m, MATRIX *out, int scale))
BOTH(void, TransformPoint, (MATRIX *m, VECTOR *in, VECTOR *out))
BOTH(void, TransformDir, (MATRIX *m, VECTOR *in, VECTOR *out))
BOTH(void, AnglesToMatrix3, (MATRIX3F *m, float x, float y, float z))
BOTH(void, Matrix3ToAngles, (MATRIX3F *m, float *x, float *y, float *z))
extern int g_SeedB, g_SeedC, g_Seed, g_SeedD;
}

// a rotation matrix (2.22) of random angles, with a translation
static void rnd_matrix(MATRIX *m)
{
    double a = rnd() * 1e-9, b = rnd() * 1e-9, c = rnd() * 1e-9;
    double r[3][3] = {
        { cos(a) * cos(b), cos(a) * sin(b) * sin(c) - sin(a) * cos(c), cos(a) * sin(b) * cos(c) + sin(a) * sin(c) },
        { sin(a) * cos(b), sin(a) * sin(b) * sin(c) + cos(a) * cos(c), sin(a) * sin(b) * cos(c) - cos(a) * sin(c) },
        { -sin(b), cos(b) * sin(c), cos(b) * cos(c) } };
    memset(m, 0, sizeof(*m));
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            m->m[i * 4 + j] = (int)(r[i][j] * 4194304.0);
    m->m[3] = rnd_in(-0x40000000, 0x40000000);
    m->m[7] = rnd_in(-0x40000000, 0x40000000);
    m->m[11] = rnd_in(-0x40000000, 0x40000000);
    m->m[15] = 0x400000;
}

static int same_mat(MATRIX *a, MATRIX *b, int n)
{
    return memcmp(a, b, n * sizeof(int)) == 0;
}

int main(void)
{
    InitSinTable();
    for (g_Input = 0; g_Input < 200000; g_Input++) {
        // Normalize: FixedMul, FixedDiv and the square root
        int x = rnd_in(-0x300000, 0x300000), y = rnd_in(-0x300000, 0x300000), z = rnd_in(-0x300000, 0x300000);
        if (g_Input % 4 == 0) { x >>= 8; y >>= 8; z >>= 8; }
        if (x | y | z) {
            int x1 = x, y1 = y, z1 = z, x2 = x, y2 = y, z2 = z;
            Normalize(&x1, &y1, &z1);
            noasm_Normalize(&x2, &y2, &z2);
            SAME(x1, x2, "Normalize x"); SAME(y1, y2, "Normalize y"); SAME(z1, z2, "Normalize z");
        }
        // SinCos2: SinCosLerp
        int angle = (int)rnd(), s1, c1, s2, c2;
        SinCos2(angle, &s1, &c1);
        noasm_SinCos2(angle, &s2, &c2);
        SAME(s1, s2, "SinCos2 sin"); SAME(c1, c2, "SinCos2 cos");
        // the matrices: DotColumn22, Dot22, Recip22, FixedMul22
        if (g_Input % 8 == 0) {
            MATRIX a, b, r1, r2;
            rnd_matrix(&a); rnd_matrix(&b);
            memset(&r1, 0x55, sizeof(r1)); memset(&r2, 0x55, sizeof(r2));
            MulMatrix(&a, &b, &r1); noasm_MulMatrix(&a, &b, &r2);
            CHECK(same_mat(&r1, &r2, 16));
            int scale = rnd_in(0x1a00, 0x40000);
            memset(&r1, 0x55, sizeof(r1)); memset(&r2, 0x55, sizeof(r2));
            InvertScaledMatrix(&a, &r1, scale); noasm_InvertScaledMatrix(&a, &r2, scale);
            CHECK(same_mat(&r1, &r2, 16));
            VECTOR v = { rnd_in(-0x7000000, 0x7000000), rnd_in(-0x7000000, 0x7000000), rnd_in(-0x7000000, 0x7000000) }, o1, o2;
            TransformPoint(&a, &v, &o1); noasm_TransformPoint(&a, &v, &o2);
            CHECK(!memcmp(&o1, &o2, sizeof(o1)));
            TransformDir(&a, &v, &o1); noasm_TransformDir(&a, &v, &o2);
            CHECK(!memcmp(&o1, &o2, sizeof(o1)));
            PLACE p1, p2;
            MatrixToPlace(&p1, &a); noasm_MatrixToPlace(&p2, &a);
            CHECK(!memcmp(&p1, &p2, sizeof(p1)));
        }
        // FSINCOS: the angles in degrees (floats, rounded from x87's
        // 80 bits or from the C library's doubles: 1 unit of the last
        // place apart at most, rarely)
        if (g_Input % 8 == 4) {
            MATRIX3F m1, m2;
            float ax = rnd_in(-360000, 360000) / 1000.0f, ay = rnd_in(-360000, 360000) / 1000.0f,
                  az = rnd_in(-360000, 360000) / 1000.0f;
            AnglesToMatrix3(&m1, ax, ay, az); noasm_AnglesToMatrix3(&m2, ax, ay, az);
            float worst = 0;
            for (int i = 0; i < 3; i++)
                for (int j = 0; j < 3; j++)
                    worst = fmaxf(worst, fabsf(m1.m[i][j] - m2.m[i][j]));
            CHECK(worst <= 2.4e-7f);
            float x1, y1, z1, x2, y2, z2;
            Matrix3ToAngles(&m1, &x1, &y1, &z1); noasm_Matrix3ToAngles(&m1, &x2, &y2, &z2);
            CHECK(fabsf(x1 - x2) <= 1e-4f && fabsf(y1 - y2) <= 1e-4f && fabsf(z1 - z2) <= 1e-4f);
        }
    }
    // the edges of the rounding (+0x200000 before >> 22) and of the signs
    {
        static const int vals[] = { 0x200000, -0x200000, 0x1fffff, -0x1fffff, 0x600000, -0x600000,
                                    0x7fffffff, (int)0x80000000, 1, -1, 0 };
        for (int i = 0; i < 11; i++)
            for (int j = 0; j < 11; j++) {
                MATRIX m, r1, r2;
                memset(&m, 0, sizeof(m));
                m.m[0] = vals[j]; m.m[1] = 1; m.m[5] = vals[i]; m.m[10] = 1; m.m[15] = 0x400000;
                VECTOR v = { vals[i], vals[j], 0x200000 }, o1, o2;
                TransformDir(&m, &v, &o1); noasm_TransformDir(&m, &v, &o2);
                CHECK(!memcmp(&o1, &o2, sizeof(o1)));
                MulMatrix(&m, &m, &r1); noasm_MulMatrix(&m, &m, &r2);
                CHECK(same_mat(&r1, &r2, 12));
                int a1, b1, a2, b2;
                SinCos2(vals[i], &a1, &b1); noasm_SinCos2(vals[i], &a2, &b2);
                CHECK(a1 == a2 && b1 == b2);
            }
    }
    // the random generators: the same sequences
    for (int k = 0; k < 4; k++) {
        int seed = (int)rnd();
        g_SeedB = g_SeedC = g_Seed = g_SeedD = seed;
        int a[4][1000], b[4][1000];
        for (int i = 0; i < 1000; i++) { a[0][i] = RandomB(); a[1][i] = RandomC(); a[2][i] = Random(); a[3][i] = RandomD(); }
        g_SeedB = g_SeedC = g_Seed = g_SeedD = seed;
        for (int i = 0; i < 1000; i++) { b[0][i] = noasm_RandomB(); b[1][i] = noasm_RandomC(); b[2][i] = noasm_Random(); b[3][i] = noasm_RandomD(); }
        CHECK(!memcmp(a, b, sizeof(a)));
    }
    return done();
}
