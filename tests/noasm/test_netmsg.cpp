// noasm-file: src/dfbhd/netmsg.cpp
// noasm-names: PackInt UnpackInt
//
// tests/noasm/test_netmsg.cpp -- the 16-bit packed ints of the network
// (PackInt, UnpackInt): the C versions against the assembly, every short
// and many ints. (PackInt of 0 and -1: retail's bsr leaves a register as
// it was; only the value of the unpacked int is compared there.)
#include "noasm_test.h"
#include <limits.h>

extern "C" {
short PackInt(int v);
short noasm_PackInt(int v);
int UnpackInt(short v);
int noasm_UnpackInt(short v);
}

int main(void)
{
    for (g_Input = -32768; g_Input < 32768; g_Input++)
        SAME(noasm_UnpackInt((short)g_Input), UnpackInt((short)g_Input), "UnpackInt");
    for (g_Input = 0; g_Input < 4000000; g_Input++) {
        int v;
        switch (g_Input % 4) {
        case 0: v = (int)rnd(); break;
        case 1: v = (int)rnd() >> (rnd() % 31); break;
        case 2: v = rnd_in(-70000, 70000); break;
        default: v = g_Input / 4 - 500000; break;
        }
        if (v == 0 || v == -1) {
            SAME(UnpackInt(noasm_PackInt(v)), UnpackInt(PackInt(v)), "PackInt of 0/-1");
            continue;
        }
        SAME(noasm_PackInt(v), PackInt(v), "PackInt");
    }
    SAME(noasm_PackInt(INT_MAX), PackInt(INT_MAX), "PackInt max");
    SAME(noasm_PackInt(INT_MIN), PackInt(INT_MIN), "PackInt min");
    return done();
}
