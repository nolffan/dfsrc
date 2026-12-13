// tests/noasm/test_blocks.cpp -- single blocks of the game's assembly
// that have a C version of their own, each copied here from its file with
// its C version (the copies must stay the same as the game's).
#include "dfsrc_noasm.h"
#include "noasm_test.h"
#include <limits.h>
typedef unsigned int DWORD;

// tokfile.cpp: DecodeData
static void asm_DecodeData(char *data, int count, int key)
{
    if (data && count) {
        __asm {
            mov ecx, count
            sar ecx, 1
            mov esi, data
            mov edi, data
            add edi, count
            sub edi, 1
        swap:
            mov al, [esi]
            mov bl, [edi]
            mov [esi], bl
            mov [edi], al
            inc esi
            dec edi
            dec ecx
            jnz swap
            mov esi, data
            mov ecx, count
            mov edi, key
        code:
            mov eax, edi
            rol eax, 11
            add eax, edi
            rol eax, 4
            xor eax, 1
            mov edi, eax
            mov bl, [esi]
            xor bl, al
            mov [esi], bl
            inc esi
            dec ecx
            jnz code
        }
    }
}
static void c_DecodeData(char *data, int count, int key)
{
    if (data && count) {
        char *a = data, *b = data + count - 1;
        unsigned int k = (unsigned int)key;
        int i;

        for (i = 0; i < count >> 1; i++, a++, b--) {
            char t = *a;
            *a = *b;
            *b = t;
        }
        for (i = 0; i < count; i++) {
            k = dfsrc_rol(dfsrc_rol(k, 11) + k, 4) ^ 1;
            data[i] ^= (char)k;
        }
    }
}

// config.c: cfg_Decode
static void asm_cfg_Decode(char *p, int len, DWORD *key)
{
    if (p && len) {
        __asm {
            push esi
            xor eax, eax
            mov ecx, len
            mov esi, p
            mov eax, key
            mov ebx, [eax]
        next:
            rol ebx, 7
            xor [esi], bl
            inc esi
            dec ecx
            jne next
            mov [eax], ebx
            pop esi
        }
    }
}
static void c_cfg_Decode(char *p, int len, DWORD *key)
{
    if (p && len) {
        DWORD k = *key;
        int i;

        for (i = 0; i < len; i++) {
            k = dfsrc_rol(k, 7);
            p[i] ^= (char)k;
        }
        *key = k;
    }
}

// explode.cpp: VecLength
static int asm_VecLength(int x, int y, int z)
{
    __asm {
        mov eax, x
        imul x
        mov ebx, eax
        mov ecx, edx
        mov eax, y
        imul y
        add ebx, eax
        adc ecx, edx
        mov eax, z
        imul z
        add eax, ebx
        adc edx, ecx
        shrd eax, edx, 16
        mov z, eax
        fild z
        fsqrt
        fistp z
    }
    return z;
}
static int c_VecLength(int x, int y, int z)
{
    z = dfsrc_isqrt(dfsrc_dot3_shr(x, x, y, y, z, z, 16, 0));
    return z;
}

// helicopter.cpp: FixedMulRound
#pragma warning(disable: 4035)
static int asm_FixedMulRound(int a, int b)
{
    __asm {
        mov eax, a
        imul b
        add eax, 0x8000
        adc edx, 0
        shrd eax, edx, 16
    }
}
#pragma warning(default: 4035)
static int c_FixedMulRound(int a, int b)
{
    return dfsrc_dot3_shr(a, b, 0, 0, 0, 0, 16, 0x8000);
}

// attach.cpp: GroundSpeed (two squares)
static int asm_GroundSpeed(int x, int y)
{
    __asm {
        fild x
        fmul st, st(0)
        fild y
        fmul st, st(0)
        faddp st(1), st
        fsqrt
        fistp x
    }
    return x;
}

// pff.c: the decoder of a coded file of an archive
static void asm_pff(void *buf, int len)
{
    __asm {
        push esi
        mov ecx, len
        mov esi, buf
        mov ebx, 0x312a4ce
    next:
        rol ebx, 7
        xor [esi], bl
        inc esi
        dec ecx
        jne next
        pop esi
    }
}
static void c_pff(void *buf, int len)
{
    unsigned int k = 0x312a4ce;
    int i;

    for (i = 0; i < len; i++) {
        k = dfsrc_rol(k, 7);
        ((char *)buf)[i] ^= (char)k;
    }
}

// arty.cpp: two steps of the generator
static void asm_arty(int seed, int *pa, int *ps)
{
    int a;
    __asm {
        mov eax, seed
        rol eax, 11
        add eax, seed
        rol eax, 4
        xor eax, 1
        mov a, eax
        mov seed, eax
        rol eax, 11
        add eax, seed
        rol eax, 4
        xor eax, 1
        mov seed, eax
    }
    *pa = a;
    *ps = seed;
}
static void c_arty(int seed, int *pa, int *ps)
{
    int a;
    a = (int)(dfsrc_rol(dfsrc_rol((unsigned int)seed, 11) + (unsigned int)seed, 4) ^ 1);
    seed = (int)(dfsrc_rol(dfsrc_rol((unsigned int)a, 11) + (unsigned int)a, 4) ^ 1);
    *pa = a;
    *ps = seed;
}

int main(void)
{
    static char a[4096], b[4096];
    for (g_Input = 0; g_Input < 3000; g_Input++) {
        int n = rnd_in(2, 4096), key = (int)rnd();
        for (int i = 0; i < n; i++)
            a[i] = b[i] = (char)rnd();
        asm_DecodeData(a, n, key);
        c_DecodeData(b, n, key);
        CHECK(!memcmp(a, b, n));
        DWORD k1 = rnd(), k2 = k1;
        asm_cfg_Decode(a, n, &k1);
        c_cfg_Decode(b, n, &k2);
        CHECK(!memcmp(a, b, n) && k1 == k2);
        asm_pff(a, n);
        c_pff(b, n);
        CHECK(!memcmp(a, b, n));
    }
    for (g_Input = 0; g_Input < 2000000; g_Input++) {
        int x = (int)rnd() >> (rnd() % 24), y = (int)rnd() >> (rnd() % 24), z = (int)rnd() >> (rnd() % 24);
        SAME(c_VecLength(x, y, z), asm_VecLength(x, y, z), "VecLength");
        SAME(c_FixedMulRound(x, y), asm_FixedMulRound(x, y), "FixedMulRound");
        SAME(dfsrc_length3(x, y, 0), asm_GroundSpeed(x, y), "GroundSpeed");
        int a1, s1, a2, s2;
        asm_arty(x, &a1, &s1);
        c_arty(x, &a2, &s2);
        SAME(a1, a2, "arty a"); SAME(s1, s2, "arty seed");
    }
    return done();
}
