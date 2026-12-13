// noasm-file: src/dfbhd/script.cpp
// noasm-names: ScRandom
//
// tests/noasm/test_script.cpp -- the scripts' generator ("random n"):
// ScRandom's C version against its assembly: the seed after, the value
// (g_RandomValue) and the result, for many seeds and n.
#include "script.h"
#include "noasm_test.h"

extern "C" {
int ScRandom(int *n);
int noasm_ScRandom(int *n);
}
extern SCRIPTSTATE g_ScriptState;
extern int g_RandomValue;

int main(void)
{
    for (g_Input = 0; g_Input < 3000000; g_Input++) {
        unsigned int seed = rnd();
        int n = g_Input % 3 ? rnd_in(1, 100) : (int)rnd();
        g_ScriptState.seed = seed;
        int r1 = ScRandom(&n);
        unsigned int s1 = g_ScriptState.seed;
        int v1 = g_RandomValue;
        g_ScriptState.seed = seed;
        int r2 = noasm_ScRandom(&n);
        SAME(r2, r1, "result");
        SAME(g_ScriptState.seed, s1, "seed");
        SAME(g_RandomValue, v1, "value");
    }
    return done();
}
