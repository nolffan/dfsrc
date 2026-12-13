// tests/noasm/test_helpers.cpp -- dfsrc_noasm.h's helpers against the
// game's recurring blocks of assembly, copied here as the game has them
// (build/linux: the converted sites are these blocks, found by their text).
#include "dfsrc_noasm.h"
#include "noasm_test.h"
#include <limits.h>

struct V { int x, y, z; };

static int asm_length3(int x, int y, int z)
{
    __asm {
        fild x
        fmul st, st(0)
        fild y
        fmul st, st(0)
        fild z
        fmul st, st(0)
        faddp st(1), st
        faddp st(1), st
        fsqrt
        fistp x
    }
    return x;
}

static int asm_isqrt(int n)
{
    __asm {
        fild n
        fsqrt
        fistp n
    }
    return n;
}

static int asm_fistp(double d)
{
    int r;
    __asm {
        fld d
        fistp r
    }
    return r;
}

#pragma warning(disable: 4035)
static int asm_dot16(V *a, V *b)
{
    __asm {
        mov esi, a
        mov edi, b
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
        shrd eax, edx, 16
    }
}

static int asm_dot11(V *a, V *b)
{
    __asm {
        mov esi, a
        mov edi, b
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
        shrd eax, edx, 11
    }
}
static int asm_dot22r(int *m, V *v)
{
    __asm {
        mov esi, m
        mov edi, v
        mov eax, [esi]
        imul dword ptr [edi]
        mov ebx, eax
        mov eax, [esi + 4]
        mov ecx, edx
        imul dword ptr [edi + 4]
        add ebx, eax
        mov eax, [esi + 8]
        adc ecx, edx
        imul dword ptr [edi + 8]
        add eax, ebx
        adc edx, ecx
        add eax, 0x200000
        adc edx, 0
        shrd eax, edx, 22
    }
}

static int asm_dots14(short *n, V *v)
{
    __asm {
        mov esi, n
        mov edi, v
        movsx eax, word ptr [esi]
        imul dword ptr [edi]
        mov ebx, eax
        movsx eax, word ptr [esi + 2]
        mov ecx, edx
        imul dword ptr [edi + 4]
        add ebx, eax
        movsx eax, word ptr [esi + 4]
        adc ecx, edx
        imul dword ptr [edi + 8]
        add eax, ebx
        adc edx, ecx
        shrd eax, edx, 14
    }
}

static int asm_muldiv(int a, int b, int c)
{
    __asm {
        mov eax, a
        imul b
        idiv c
    }
}
#pragma warning(default: 4035)

static int asm_rol(int x, int n)
{
    __asm {
        mov eax, x
        mov ecx, n
        rol eax, cl
        mov x, eax
    }
    return x;
}

static int pick(void)
{
    // all sizes: small, 16.16 sized, near the limits
    switch (rnd() % 4) {
    case 0: return rnd_in(-1000, 1000);
    case 1: return rnd_in(-0x1000000, 0x1000000);
    case 2: return (int)rnd();
    default: return rnd() & 1 ? INT_MAX - rnd_in(0, 3) : INT_MIN + rnd_in(0, 3);
    }
}

int main(void)
{
    static const double edges[] = { 0.5, 1.5, 2.5, -0.5, -1.5, 2147483647.0, 2147483647.4, 2147483647.5,
                                    2147483648.0, -2147483648.0, -2147483648.4, -2147483648.5, -2147483649.0,
                                    1e30, -1e30, 0.0, -0.0, 0.49999999999999994 };
    for (unsigned i = 0; i < sizeof(edges) / sizeof(edges[0]); i++) {
        g_Input = (int)i;
        SAME(dfsrc_fistp(edges[i]), asm_fistp(edges[i]), "fistp");
    }
    SAME(dfsrc_fistp(NAN), asm_fistp(NAN), "fistp NaN");
    SAME(dfsrc_fistp(INFINITY), asm_fistp(INFINITY), "fistp inf");
    for (g_Input = 0; g_Input < 2000000; g_Input++) {
        int x = pick(), y = pick(), z = pick();
        SAME(dfsrc_length3(x, y, z), asm_length3(x, y, z), "length3");
        SAME(dfsrc_isqrt(x), asm_isqrt(x), "isqrt");
        double d = (double)(int)rnd() / (1 << (rnd() % 20)) + (rnd() % 2 ? 0.5 : 0.0);
        SAME(dfsrc_fistp(d), asm_fistp(d), "fistp");
        V a = { x, y, z }, b = { pick(), pick(), pick() };
        SAME(dfsrc_dot3_shr(a.x, b.x, a.y, b.y, a.z, b.z, 16, 0), asm_dot16(&a, &b), "dot >> 16");
        SAME(dfsrc_dot3_shr(a.x, b.x, a.y, b.y, a.z, b.z, 11, 0), asm_dot11(&a, &b), "dot >> 11");
        int m[3] = { pick(), pick(), pick() };
        SAME(dfsrc_dot3_shr(m[0], b.x, m[1], b.y, m[2], b.z, 22, 0x200000), asm_dot22r(m, &b), "dot22 rounded");
        short sn[3] = { (short)rnd(), (short)rnd(), (short)rnd() };
        SAME(dfsrc_dot3_shr(sn[0], b.x, sn[1], b.y, sn[2], b.z, 14, 0), asm_dots14(sn, &b), "short dot >> 14");
        {   // (a * b / c only where the quotient fits: else idiv faults)
            int a1 = pick(), b1 = rnd_in(-0x10000, 0x10000), c1 = pick();
            long long q = c1 ? (long long)a1 * b1 / c1 : 1LL << 40;
            if (q >= INT_MIN && q <= INT_MAX)
                SAME((int)((long long)a1 * b1 / c1), asm_muldiv(a1, b1, c1), "a * b / c");
        }
        int n = rnd_in(0, 40);
        SAME((int)dfsrc_rol((unsigned)x, n), asm_rol(x, n), "rol");
    }
    // the squares of the length's: n * n, n * n + n (the rounding's edge)
    for (int r = 0; r < 46341; r += 7) {
        g_Input = r;
        SAME(dfsrc_isqrt(r * r + r), asm_isqrt(r * r + r), "isqrt edge");
        SAME(dfsrc_length3(r, 0, 0), asm_length3(r, 0, 0), "length3 exact");
    }
    return done();
}
