// noasm-file: src/dfbhd/sysinfo.cpp
// noasm-names: GetSysInfo Decode
//
// tests/noasm/test_sysinfo.cpp -- the processor's information by cpuid
// (GetSysInfo) and the decoder of sysinfo.cpp: the C versions against the
// assembly on this machine. (Windows' calls of GetSysInfo are stubs here.)
#include <windows.h>
#include "game.h"
#include "startup.h"
#include "noasm_test.h"

extern "C" {
void GetSysInfo(CPUSYSINFO *info);
void noasm_GetSysInfo(CPUSYSINFO *info);
void Decode(char *p, int n, unsigned int key);
void noasm_Decode(char *p, int n, unsigned int key);

void GetSystemInfo(SYSTEM_INFO *si) { si->dwNumberOfProcessors = 4; }
void GlobalMemoryStatus(MEMORYSTATUS *ms) { ms->dwTotalPhys = 1 << 30; }
BOOL GetVersionExA(OSVERSIONINFOA *v) { v->dwMajorVersion = 5; return TRUE; }
}

int main(void)
{
    CPUSYSINFO a, b;
    memset(&a, 0x33, sizeof(a));
    memset(&b, 0x44, sizeof(b));
    GetSysInfo(&a);
    noasm_GetSysInfo(&b);
    CHECK(!memcmp(&a, &b, sizeof(a)));
    printf("(the vendor: %.12s)\n", (char *)&a);
    static char x[5000], y[5000];
    for (g_Input = 0; g_Input < 2000; g_Input++) {
        int n = rnd_in(2, 5000);
        unsigned int k = rnd();
        for (int i = 0; i < n; i++)
            x[i] = y[i] = (char)rnd();
        Decode(x, n, k);
        noasm_Decode(y, n, k);
        CHECK(!memcmp(x, y, n));
    }
    return done();
}
