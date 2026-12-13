// noasm-file: src/dfbhd/sky.cpp
// noasm-names: UpdateColorFade
//
// tests/noasm/test_sky.cpp -- sky.cpp's MMX and generator: UpdateColorFade
// through the game's two objects; SKYRAND, SKYFLASH and the fog's block of
// the sky's frame as copies of sky.cpp's text (made by a script from it).
#include <windows.h>
#include <string.h>
#include "sky.h"
#include "dfsrc_noasm.h"
#include "noasm_test.h"

extern "C" {
void UpdateColorFade(COLORFADE *f);
void noasm_UpdateColorFade(COLORFADE *f);
}

// The next random value of the sky (0..0xfff) into r: the seed is
// unknown2b4 (the C version of the assembly below).
#define C_SKYRAND(r) do { \
    unsigned int sk_e = dfsrc_rol((unsigned int)g_Sky.unknown2b4, 9); \
    sk_e += (sk_e & 0x80000000u) ? 0x1abb09u : 0; \
    g_Sky.unknown2b4 = (int)sk_e; \
    (r) = (int)(sk_e & 0xfff); \
} while (0)

// The flash of a lightning of the brightness k (0..255) (the C version of
// the MMX below): the colour of the lightning, times k, >> 9 for the fog
// and the sky fog (fades[3], [4]), none for the sun ([5]), >> 8 for the
// sky ([6]), >> 10 for the ground ([7]), in each fade's +0x08.
static void SkyFlash(int k)
{
    unsigned char l[4], b8[4], b9[4], b10[4];
    int i, zero = 0;

    memcpy(l, &g_Sky.lightning, 4);
    for (i = 0; i < 4; i++) {
        unsigned int p = ((unsigned int)l[i] * (unsigned int)(k & 0xff)) & 0xffff;

        b8[i] = (unsigned char)(p >> 8);
        b9[i] = (unsigned char)(p >> 9);
        b10[i] = (unsigned char)(p >> 10);
    }
    memcpy(&g_Sky.fades[3].time, b9, 4);
    memcpy(&g_Sky.fades[4].time, b9, 4);
    memcpy(&g_Sky.fades[5].time, &zero, 4);
    memcpy(&g_Sky.fades[6].time, b8, 4);
    memcpy(&g_Sky.fades[7].time, b10, 4);
}
#define C_SKYFLASH(k) SkyFlash(k)

// The next random value of the sky (0..0xfff) into r: the seed is
// unknown2b4 (in assembly, as retail).
#define A_SKYRAND(r) __asm { \
    __asm push eax \
    __asm push edx \
    __asm mov eax, g_Sky.unknown2b4 \
    __asm rol eax, 9 \
    __asm mov edx, eax \
    __asm sar edx, 31 \
    __asm and edx, 0x1abb09 \
    __asm add eax, edx \
    __asm mov g_Sky.unknown2b4, eax \
    __asm and eax, 0xfff \
    __asm mov r, eax \
    __asm pop edx \
    __asm pop eax \
}

// The flash of a lightning of the brightness k (0..255): the colour of
// the lightning, times k, is added to the fog, the sky fog (a half), the
// sky and the ground (a quarter); the sun gets none.
#define A_SKYFLASH(k) __asm { \
    __asm movd mm7, k \
    __asm pxor mm5, mm5 \
    __asm movd mm4, g_Sky.lightning \
    __asm punpcklbw mm7, mm5 \
    __asm punpcklwd mm7, mm7 \
    __asm punpcklbw mm4, mm5 \
    __asm punpckldq mm7, mm7 \
    __asm pmullw mm4, mm7 \
    __asm movq mm5, mm4 \
    __asm movq mm6, mm4 \
    __asm psrlw mm4, 8 \
    __asm psrlw mm5, 9 \
    __asm psrlw mm6, 10 \
    __asm pxor mm7, mm7 \
    __asm packuswb mm4, mm4 \
    __asm packuswb mm5, mm5 \
    __asm packuswb mm6, mm6 \
    __asm movd dword ptr [g_Sky + 0x0f8], mm5 \
    __asm movd dword ptr [g_Sky + 0x128], mm5 \
    __asm movd dword ptr [g_Sky + 0x158], mm7 \
    __asm movd dword ptr [g_Sky + 0x188], mm4 \
    __asm movd dword ptr [g_Sky + 0x1b8], mm6 \
    __asm emms \
}

static void c_fog(void)
    {
        /* (the C version of the MMX: the far terrain's colour (fades[4]) between
         * the fog's (fades[3]) and its own by the fog's distance, then the two
         * colours of the materials from the sun's and the sky's) */
        unsigned int half = (unsigned int)g_Sky.fogdistmax >> 1, q = half >> 1;
        unsigned int fd = (unsigned int)g_Sky.fogdist;
        unsigned char a[4], b[4], out[4];
        int i, pass;

        if (fd < half) {
            unsigned int t;

            half -= q;
            fd = fd >= q ? fd - q : 0;
            t = (unsigned int)(((uint64_t)fd << 32) / half) >> 16;
            memcpy(a, &g_Sky.fades[3].cur, 4);
            memcpy(b, &g_Sky.fades[4].cur, 4);
            for (i = 0; i < 4; i++) {
                int wa = (int)((a[i] * 257u) >> 1), wb = (int)((b[i] * 257u) >> 1);
                int v = ((wa * (int)((0xffffu - t) >> 1)) >> 16) + ((wb * (int)(t >> 1)) >> 16);

                v = (v > 0x7fff ? 0x7fff : v) >> 6;
                out[i] = (unsigned char)(v > 255 ? 255 : v);
            }
            memcpy(&g_Sky.fades[4].cur, out, 4);
        }
        memcpy(a, &g_Sky.fades[5].cur, 4);
        memcpy(b, &g_Sky.fades[6].cur, 4);
        for (pass = 0; pass < 2; pass++) {
            unsigned int k = pass ? 0x5a : 0xb5;

            for (i = 0; i < 4; i++) {
                unsigned int w = ((a[i] * k) & 0xffff) + b[i] * 257u;

                out[i] = (unsigned char)((w > 0xffff ? 0xffff : w) >> 8);
            }
            memcpy(pass ? (void *)&g_Sky.unknown244 : (void *)&g_Sky.unknown240, out, 4);
        }
    }

static void a_fog(void)
{
    __asm {
        mov ebx, g_Sky.fogdistmax
        shr ebx, 1
        mov edi, offset g_Sky + 0x120
        mov ecx, ebx
        mov edx, g_Sky.fogdist
        shr ecx, 1
        cmp edx, ebx
        jae nofog
        sub ebx, ecx
        sub edx, ecx
        jae fogpos
        xor edx, edx
fogpos:
        xor eax, eax
        mov esi, offset g_Sky + 0xf0
        div ebx
        shr eax, 16
        movd mm0, [esi + 4]
        movd mm7, eax
        movd mm1, [edi + 4]
        punpcklwd mm7, mm7
        punpcklbw mm0, mm0
        punpckldq mm7, mm7
        punpcklbw mm1, mm1
        pcmpeqw mm6, mm6
        pxor mm6, mm7
        psrlw mm0, 1
        psrlw mm6, 1
        psrlw mm1, 1
        psrlw mm7, 1
        pmulhw mm0, mm6
        pmulhw mm1, mm7
        paddsw mm0, mm1
        psrlw mm0, 6
        packuswb mm0, mm0
        movd [edi + 4], mm0
nofog:
        mov eax, 0xb500b5
        mov esi, offset g_Sky + 0x150
        mov edi, offset g_Sky + 0x180
        movd mm7, eax
        pxor mm2, mm2
        movd mm0, [esi + 4]
        punpckldq mm7, mm7
        movd mm1, [edi + 4]
        punpcklbw mm0, mm2
        punpcklbw mm1, mm1
        pmullw mm0, mm7
        paddusw mm0, mm1
        psrlw mm0, 8
        packuswb mm0, mm0
        movd g_Sky.unknown240, mm0
        mov eax, 0x5a005a
        mov esi, offset g_Sky + 0x150
        mov edi, offset g_Sky + 0x180
        movd mm7, eax
        pxor mm2, mm2
        movd mm0, [esi + 4]
        punpckldq mm7, mm7
        movd mm1, [edi + 4]
        punpcklbw mm0, mm2
        punpcklbw mm1, mm1
        pmullw mm0, mm7
        paddusw mm0, mm1
        psrlw mm0, 8
        packuswb mm0, mm0
        movd g_Sky.unknown244, mm0
        emms
    }
}

static void rnd_sky(void)
{
    unsigned char *p = (unsigned char *)&g_Sky;
    for (unsigned i = 0; i < sizeof(g_Sky); i++)
        p[i] = (unsigned char)rnd();
    g_Sky.unknown2a0 = g_Input % 3 ? rnd_in(-100, 0x9000) : (int)rnd();
    g_Sky.fogdistmax = g_Input % 4 ? rnd_in(4, 0x7fffffff) : (int)rnd();
    g_Sky.fogdist = g_Input % 2 ? rnd_in(0, g_Sky.fogdistmax) : (int)rnd();
}

int main(void)
{
    static SKYINFO s1, s2, s0;
    for (g_Input = 0; g_Input < 300000; g_Input++) {
        rnd_sky();
        s0 = g_Sky;
        int i = g_Input % 10;
        UpdateColorFade(&g_Sky.fades[i]); s1 = g_Sky;
        g_Sky = s0; noasm_UpdateColorFade(&g_Sky.fades[i]); s2 = g_Sky;
        CHECK(!memcmp(&s1, &s2, sizeof(s1)));
        int k = (int)(rnd() & 0x1ff), r1, r2;
        g_Sky = s0; A_SKYFLASH(k); A_SKYRAND(r1); s1 = g_Sky;
        g_Sky = s0; C_SKYFLASH(k); C_SKYRAND(r2); s2 = g_Sky;
        CHECK(!memcmp(&s1, &s2, sizeof(s1)) && r1 == r2);
        g_Sky = s0; a_fog(); s1 = g_Sky;
        g_Sky = s0; c_fog(); s2 = g_Sky;
        CHECK(!memcmp(&s1, &s2, sizeof(s1)));
    }
    return done();
}
