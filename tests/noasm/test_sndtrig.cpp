// noasm-file: src/dfbhd/sndtrig.c
// noasm-names: SoundVolume
//
// tests/noasm/test_sndtrig.c -- the sound sets' generator (RANDOM), the
// attenuation by distance (Attenuate, SoundVolume) and the volume of a
// pitch: SoundVolume through the game's objects, the others as copies of
// sndtrig.c's text (made by a script from it).
#include "dfsrc_noasm.h"
#include "noasm_test.h"

extern "C" {
int SoundVolume(int dist, int range, int vol, int max);
int noasm_SoundVolume(int dist, int range, int vol, int max);
}
static unsigned int g_SetSeed;

/* (the C version: seed = rol(rol(seed, 11) + seed, 3); r = the low byte of
 * the seed times n, >> 8, in 32 bits) */
#define C_RANDOM(n, r) do { \
    unsigned int rnd_s = dfsrc_rol(dfsrc_rol((unsigned int)g_SetSeed, 11) + (unsigned int)g_SetSeed, 3); \
    g_SetSeed = rnd_s; \
    (r) = ((rnd_s & 0xff) * (unsigned int)(n)) >> 8; \
} while (0)

/* Attenuate and SoundVolume's C version: 0 when x >= y; else f = 0xffff -
 * (x << 16) / y, the level ((f * f) * level) >> 32 and the pan
 * (f * max) >> 15, each at most max; 0 when the level is 0. */
static unsigned int dfsrc_attenuate(int x, int y, unsigned int level, unsigned int max)
{
    unsigned int f, lv, pn;

    if (x >= y)
        return 0;
    f = (unsigned int)(((uint64_t)((int64_t)x * 65536)) / (unsigned int)y) ^ 0xffff;
    lv = (unsigned int)(((uint64_t)(f * f) * level) >> 32);
    pn = (f * max) >> 15;
    if (lv >= max)
        lv = max;
    if (!lv)
        return 0;
    if (pn >= max)
        pn = max;
    return (lv << 8) | pn;
}
#define A_RANDOM(n, r) \
    __asm mov eax, g_SetSeed \
    __asm rol eax, 11 \
    __asm add eax, g_SetSeed \
    __asm rol eax, 3 \
    __asm mov g_SetSeed, eax \
    __asm and eax, 0FFh \
    __asm imul eax, n \
    __asm shr eax, 8 \
    __asm mov r, eax
static unsigned int asm_Attenuate(int x, int y, unsigned int level, unsigned int max)
{
    __asm {
        push ecx
        push edx
        push ebx
        push esi
        mov eax, x
        mov ebx, y
        xor ecx, ecx
        cmp eax, ebx
        mov edx, x
        jge a_zero
        shl eax, 16
        sar edx, 16
        mov ecx, level
        div ebx
        mov esi, max
        xor eax, 0FFFFh
        mov ebx, eax
        mul eax
        mul ecx
        mov eax, ebx
        mov ebx, edx
        mul esi
        cmp ebx, esi
        jb a_vol
        mov ebx, esi
a_vol:  test ebx, ebx
        je a_zero
        shr eax, 15
        cmp eax, esi
        jb a_pan
        mov eax, esi
a_pan:  shl ebx, 8
        or eax, ebx
        jmp a_done
a_zero: xor eax, eax
a_done: pop esi
        pop ebx
        pop edx
        pop ecx
    }
}

#pragma warning(disable: 4035)
static int asm_volume(int pitch, int vol, int t)
{
    int res;
        __asm {
            push edx
            mov eax, pitch
            imul vol
            shr eax, 16
            shl edx, 16
            add eax, edx
            imul t
            shr eax, 16
            shl edx, 16
            add eax, edx
            mov res, eax
            pop edx
        }
    return res;
}
static int c_volume(int pitch, int vol, int t)
{
    int res;
        {
            int v = (int)(unsigned int)(((int64_t)pitch * vol) >> 16);

            res = (int)(unsigned int)(((int64_t)v * t) >> 16);
        }
    return res;
}

int main(void)
{
    for (g_Input = 0; g_Input < 2000000; g_Input++) {
        int y = rnd_in(1, 0x7fffffff), x = g_Input % 3 ? rnd_in(0, y) : rnd_in(0, 0x7fffffff);
        unsigned int level = rnd() >> (rnd() % 32), max = rnd() % 4 ? rnd_in(0, 300) : rnd();
        SAME(dfsrc_attenuate(x, y, level, max), asm_Attenuate(x, y, level, max), "Attenuate");
        SAME(noasm_SoundVolume(x, y, (int)level, (int)max), SoundVolume(x, y, (int)level, (int)max), "SoundVolume");
        unsigned int seed = rnd(), r1, r2;
        int n = g_Input % 2 ? rnd_in(0, 300) : (int)rnd();
        g_SetSeed = seed;
        A_RANDOM(n, r1);   // (an __asm line goes to its end: nothing after it)
        unsigned int s1 = g_SetSeed;
        g_SetSeed = seed; C_RANDOM(n, r2);
        SAME(r2, r1, "RANDOM"); SAME(g_SetSeed, s1, "RANDOM seed");
        int p = (int)rnd() >> (rnd() % 31), v = (int)rnd() >> (rnd() % 31), t = (int)rnd() >> (rnd() % 31);
        SAME(c_volume(p, v, t), asm_volume(p, v, t), "volume");
    }
    return done();
}
