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

// pcx.c: the run-length decoders of pcx_Load (copies)
static unsigned short g_Pal16[256];
static unsigned int g_Pal32[256];
static void pcx_Unpack(const unsigned char *src, unsigned char *dest, int count, int bits)
{
    for (;;) {
        unsigned int c = *src++;
        unsigned int v = c;
        int n = 1;

        if (c > 0xbf) {
            n = (int)c - 0xc0;
            v = *src++;
        }
        do {
            if (bits == 8)
                *dest++ = (unsigned char)v;
            else if (bits == 16) {
                memcpy(dest, &g_Pal16[v], 2);
                dest += 2;
            } else {
                memcpy(dest, &g_Pal32[v], 4);
                dest += 4;
            }
            if (--count <= 0)
                return;
        } while (--n > 0);
    }
}

static void asm_pcx8(unsigned char *work, void *dest, int count)
{
                    __asm {
                        push esi
                        push edi
                        push ebx
                        push ecx
                        mov esi, work
                        mov edi, dest
                        mov ebx, count
                    next8:
                        xor ecx, ecx
                        mov cl, [esi]
                        inc esi
                        cmp cl, 0xbf
                        jbe one8
                        sub cl, 0xc0
                        mov al, [esi]
                        inc esi
                    run8:
                        mov [edi], al
                        inc edi
                        dec ebx
                        jle done8
                        dec ecx
                        jg run8
                        or ebx, ebx
                        jg next8
                        jmp done8
                    one8:
                        mov [edi], cl
                        inc edi
                        dec ebx
                        jg next8
                    done8:
                        pop ecx
                        pop ebx
                        pop edi
                        pop esi
                    }
}
static void asm_pcx16(unsigned char *work, void *dest, int count)
{
                    __asm {
                        push esi
                        push edi
                        push ebx
                        push ecx
                        mov esi, work
                        mov edi, dest
                        mov ebx, count
                        sar ebx, 1
                    next16:
                        xor ecx, ecx
                        mov cl, [esi]
                        inc esi
                        cmp cl, 0xbf
                        jbe one16
                        sub cl, 0xc0
                        xor eax, eax
                        mov al, [esi]
                        mov ax, g_Pal16[eax * 2]
                        inc esi
                    run16:
                        mov [edi], ax
                        add edi, 2
                        dec ebx
                        jle done16
                        dec ecx
                        jg run16
                        or ebx, ebx
                        jg next16
                        jmp done16
                    one16:
                        mov ax, g_Pal16[ecx * 2]
                        mov [edi], ax
                        add edi, 2
                        dec ebx
                        jg next16
                    done16:
                        pop ecx
                        pop ebx
                        pop edi
                        pop esi
                    }
}
static void asm_pcx32(unsigned char *work, void *dest, int count)
{
                    __asm {
                        push esi
                        push edi
                        push ebx
                        push ecx
                        mov esi, work
                        mov edi, dest
                        mov ebx, count
                        sar ebx, 2
                    next32:
                        xor ecx, ecx
                        mov cl, [esi]
                        inc esi
                        cmp cl, 0xbf
                        jbe one32
                        sub cl, 0xc0
                        xor eax, eax
                        mov al, [esi]
                        mov eax, g_Pal32[eax * 4]
                        inc esi
                    run32:
                        mov [edi], eax
                        add edi, 4
                        dec ebx
                        jle done32
                        dec ecx
                        jg run32
                        or ebx, ebx
                        jg next32
                        jmp done32
                    one32:
                        mov eax, g_Pal32[ecx * 4]
                        mov [edi], eax
                        add edi, 4
                        dec ebx
                        jg next32
                    done32:
                        pop ecx
                        pop ebx
                        pop edi
                        pop esi
                    }
}

// sysmgr.c: the step of the 64-bit timer and its sum (high halves first)
struct TIMERT { unsigned int a[4]; __int64 time; __int64 timeStep; } g_T;
static int g_Rate;
static void asm_timerstep(void)
{
    __asm {
        mov eax, 0x78000000
        imul g_Rate
        mov ebx, 1000
        idiv ebx
        mov edx, eax
        shr edx, 24
        shl eax, 8
        mov dword ptr [g_T + 0x1c], eax
        mov dword ptr [g_T + 0x18], edx
        mov dword ptr [g_T + 0x10], 0
        mov dword ptr [g_T + 0x14], 0
    }
}
static void c_timerstep(void)
{
    unsigned int *t = (unsigned int *)&g_T.time, *s = (unsigned int *)&g_T.timeStep;
    unsigned int q = (unsigned int)(int)((int64_t)0x78000000 * g_Rate / 1000);

    s[0] = q >> 24;
    s[1] = q << 8;
    t[0] = 0;
    t[1] = 0;
}
static void asm_timeradd(void)
{
    __asm {
        mov eax, dword ptr [g_T + 0x14]
        mov ebx, dword ptr [g_T + 0x10]
        add eax, dword ptr [g_T + 0x1c]
        adc ebx, dword ptr [g_T + 0x18]
        mov dword ptr [g_T + 0x14], eax
        mov dword ptr [g_T + 0x10], ebx
    }
}
static void c_timeradd(void)
{
    unsigned int *t = (unsigned int *)&g_T.time, *s = (unsigned int *)&g_T.timeStep;
    uint64_t v = (((uint64_t)t[0] << 32) | t[1]) + (((uint64_t)s[0] << 32) | s[1]);

    t[0] = (unsigned int)(v >> 32);
    t[1] = (unsigned int)v;
}

// models.cpp: the sun's direction made 1.0 long (copies)
struct SUNV { int x, y, z; };
static void asm_sun(SUNV &sun, int *plen, int *pn)
{
    int len, n;
        __asm {
            mov eax, sun.x
            imul sun.x
            mov ebx, eax
            mov ecx, edx
            mov eax, sun.y
            imul sun.y
            add ebx, eax
            adc ecx, edx
            mov eax, sun.z
            imul sun.z
            add eax, ebx
            adc edx, ecx
            shrd eax, edx, 16
            mov len, eax
            fild len
            fsqrt
            fistp len
        }
    n = len << 8;
    if (n) {
            __asm {
                mov eax, 0x10000
                mov ecx, n
                cdq
                shld edx, eax, 16
                shl eax, 16
                idiv ecx
                mov n, eax
                mov eax, sun.x
                imul n
                shrd eax, edx, 16
                mov sun.x, eax
                mov eax, sun.y
                imul n
                shrd eax, edx, 16
                mov sun.y, eax
                mov eax, sun.z
                imul n
                shrd eax, edx, 16
                mov sun.z, eax
            }
    }
    *plen = len;
    *pn = n;
}
static void c_sun(SUNV &sun, int *plen, int *pn)
{
    int len, n;
    len = dfsrc_isqrt(dfsrc_dot3_shr(sun.x, sun.x, sun.y, sun.y, sun.z, sun.z, 16, 0));
    n = len << 8;
    if (n) {
            n = (int)(((int64_t)1 << 32) / n);
            sun.x = (int)(unsigned int)(((int64_t)sun.x * n) >> 16);
            sun.y = (int)(unsigned int)(((int64_t)sun.y * n) >> 16);
            sun.z = (int)(unsigned int)(((int64_t)sun.z * n) >> 16);
    }
    *plen = len;
    *pn = n;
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
    for (g_Rate = 0; g_Rate < 1066; g_Rate++) {   // (past 1066 ms the quotient does not fit: idiv faults)
        g_Input = g_Rate;
        struct TIMERT a, b;
        memset(&g_T, 0x77, sizeof(g_T)); asm_timerstep(); a = g_T;
        memset(&g_T, 0x77, sizeof(g_T)); c_timerstep(); b = g_T;
        CHECK(!memcmp(&a, &b, sizeof(a)));
        for (int k = 0; k < 50; k++) {
            unsigned int *t = (unsigned int *)&g_T.time;
            t[0] = rnd(); t[1] = rnd(); a = g_T;
            asm_timeradd(); b = g_T; g_T = a; c_timeradd();
            CHECK(!memcmp(&g_T, &b, sizeof(b)));
        }
    }
    for (g_Input = 0; g_Input < 500000; g_Input++) {
        int sc = rnd_in(4, 23);
        SUNV a = { (int)rnd() >> sc, (int)rnd() >> sc, (int)rnd() >> sc }, b = a;
        int l1, n1, l2, n2;
        if (!(a.x | a.y | a.z)) continue;
        asm_sun(a, &l1, &n1);
        c_sun(b, &l2, &n2);
        CHECK(l1 == l2 && n1 == n2 && !memcmp(&a, &b, sizeof(a)));
    }
    for (int i = 0; i < 256; i++) {
        g_Pal16[i] = (unsigned short)rnd();
        g_Pal32[i] = rnd();
    }
    for (g_Input = 0; g_Input < 20000; g_Input++) {
        static unsigned char src[3000], d1[1 << 16], d2[1 << 16];
        for (int i = 0; i < 3000; i++)
            src[i] = (unsigned char)(rnd() % 3 ? rnd() : 0xc0 + rnd() % 8);
        int count = rnd_in(1, 2000) * 4;
        memset(d1, 0x5a, sizeof(d1)); memset(d2, 0x5a, sizeof(d2));
        asm_pcx8(src, d1, count); pcx_Unpack(src, d2, count, 8);
        CHECK(!memcmp(d1, d2, sizeof(d1)));
        memset(d1, 0x5a, sizeof(d1)); memset(d2, 0x5a, sizeof(d2));
        asm_pcx16(src, d1, count); pcx_Unpack(src, d2, count >> 1, 16);
        CHECK(!memcmp(d1, d2, sizeof(d1)));
        memset(d1, 0x5a, sizeof(d1)); memset(d2, 0x5a, sizeof(d2));
        asm_pcx32(src, d1, count); pcx_Unpack(src, d2, count >> 2, 32);
        CHECK(!memcmp(d1, d2, sizeof(d1)));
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
