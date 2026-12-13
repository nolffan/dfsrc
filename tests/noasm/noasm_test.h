// tests/noasm/noasm_test.h -- the checks of tests/noasm and a random
// generator of its own (the game's are under test).
#include <stdio.h>
#include <string.h>

static int g_Fail, g_Count;
#define CHECK(x) do { g_Count++; if (!(x)) { g_Fail++; if (g_Fail < 20) printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
// a check repeated over many inputs: one line for the first difference
#define SAME(a, b, what) do { g_Count++; if ((a) != (b)) { g_Fail++; if (g_Fail < 20) \
    printf("FAIL %s: %ld vs %ld (input %d)\n", what, (long)(a), (long)(b), g_Input); } } while (0)
static int g_Input;

static unsigned int s_Rng = 12345;
static unsigned int rnd(void)
{
    s_Rng ^= s_Rng << 13;
    s_Rng ^= s_Rng >> 17;
    s_Rng ^= s_Rng << 5;
    return s_Rng;
}
// a value in [lo, hi]
static int rnd_in(int lo, int hi)
{
    return lo + (int)(rnd() % (unsigned int)(hi - lo + 1));
}
static int done(void)
{
    printf("%d checks, %d failed\n", g_Count, g_Fail);
    return g_Fail != 0;
}
