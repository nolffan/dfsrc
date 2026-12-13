/* dfsrc_noasm.h -- the C versions of the game's recurring pieces of inline
 * assembly (DFSRC_NOASM, docs/PORTING.md), for machines that cannot run
 * x86 assembly. The builds for 32-bit x86 keep the assembly; the Windows
 * builds never include this.
 *
 * Each gives the same result as the 32-bit x86 code, as the Linux build
 * runs it (the x87 at its full precision, rounding to the nearest);
 * tests/noasm checks them against the assembly. (Retail on Windows runs
 * its x87 at 24 bits after Direct3D starts, which gives other results in
 * rare cases: the Linux builds, with or without the assembly, do not.)
 */
#ifndef DFSRC_NOASM_H
#define DFSRC_NOASM_H

#include <math.h>
#include <signal.h>
#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
#define DFSRC_INLINE inline
#else
#define DFSRC_INLINE static __inline
#endif

/* fistp (rounding to the nearest, ties to even): the integer of v; out of
 * the range of an int, or not a number, the "integer indefinite"
 * 0x80000000 */
DFSRC_INLINE int dfsrc_fistp(double v)
{
    if (!(v < 2147483647.5 && v >= -2147483648.5))
        return (int)0x80000000u;
    return (int)nearbyint(v);
}

DFSRC_INLINE int dfsrc_fistpl(long double v)
{
    if (!(v < 2147483647.5L && v >= -2147483648.5L))
        return (int)0x80000000u;
    return (int)nearbyintl(v);
}

/* fild n, fsqrt, fistp: the square root of n, rounded (n < 0: 0x80000000) */
DFSRC_INLINE int dfsrc_isqrt(int n)
{
    return dfsrc_fistp(sqrt((double)n));
}

/* fild, fmul, faddp, fsqrt, fistp: the length of (x, y, z), its squares
 * and their sum exact (they are, in the x87's 64-bit mantissa) */
DFSRC_INLINE int dfsrc_length3(int x, int y, int z)
{
    uint64_t s = (uint64_t)((int64_t)x * x) + (uint64_t)((int64_t)y * y) + (uint64_t)((int64_t)z * z);
    return dfsrc_fistpl(sqrtl((long double)s));
}

/* imul, adc, shrd: the low 32 bits of (the 64-bit sum of the products, plus
 * round) >> shift */
DFSRC_INLINE int dfsrc_dot3_shr(int a0, int b0, int a1, int b1, int a2, int b2, int shift, int64_t round)
{
    uint64_t s = (uint64_t)((int64_t)a0 * b0) + (uint64_t)((int64_t)a1 * b1) + (uint64_t)((int64_t)a2 * b2)
                 + (uint64_t)round;
    return (int)(uint32_t)((int64_t)s >> shift);
}

/* rol */
DFSRC_INLINE unsigned int dfsrc_rol(unsigned int x, int n)
{
    n &= 31;
    return n ? (x << n) | (x >> (32 - n)) : x;
}

/* ror */
DFSRC_INLINE unsigned int dfsrc_ror(unsigned int x, int n)
{
    n &= 31;
    return n ? (x >> n) | (x << (32 - n)) : x;
}

/* rdtsc: a counter of the processor's time (here, where there is no
 * rdtsc, nanoseconds) */
DFSRC_INLINE uint64_t dfsrc_rdtsc(void)
{
#if defined(__i386__) || defined(__x86_64__)
    return __builtin_ia32_rdtsc();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
#endif
}

/* cpuid: eax, ebx, ecx, edx of the leaf; all 0 where there is no cpuid
 * (the game then knows no vendor) */
#if defined(__i386__) || defined(__x86_64__)
#include <cpuid.h>
#endif
DFSRC_INLINE void dfsrc_cpuid(unsigned int leaf, unsigned int r[4])
{
#if defined(__i386__) || defined(__x86_64__)
    __cpuid(leaf, r[0], r[1], r[2], r[3]);
#else
    (void)leaf;
    r[0] = r[1] = r[2] = r[3] = 0;
#endif
}

/* int 3: the breakpoint (seh.c gives the crash report) */
#define DFSRC_INT3() raise(SIGTRAP)

#endif /* DFSRC_NOASM_H */
