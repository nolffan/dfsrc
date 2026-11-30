// gsysinfo.cpp -- GLib2's hardware object g_Ghw and the report of the
// system (the speed of the CPU, the memory) in GHW.TXT.
// Reconstructed for dfsrc from dfbhd.exe (0x5af170..0x5afcd0).

#include <windows.h>
#include <d3d8.h>
#include "glib.h"

// 0x5af170: its initialiser clears it; its destructor (0x5af190) is empty.
GHW g_Ghw;                          // 0xe9e560
unsigned g_CpuSpeed;                // 0xe9eec0
unsigned g_RdtscOverhead = 0xffffff; // 0x65c760

// 0x5af1a0. near: the stack frame (retail 0x5c bytes, ours 0x58: retail
// puts the overhead's two stamps near the top of the frame, over the
// dead variables; the order of the declarations and the scopes tried
// do not change ours). The speed of the CPU in Hz (rounded up to
// MHz): rdtsc against 1/10 s of QueryPerformanceCounter, with the
// process and the thread at the highest priority (up to 10 tries);
// the cost of cpuid + rdtsc (the least of 50) is subtracted.
unsigned GetCpuSpeed()
{
    LARGE_INTEGER stamp0, stamp1, t1, freq, cur, t0;
    int ticks;
    DWORD priClass;
    int thPri;
    double secs;
    int tries;
    LARGE_INTEGER *p;

    if (g_CpuSpeed)
        return g_CpuSpeed;
    freq.QuadPart = 0;
    QueryPerformanceFrequency(&freq);
    ticks = (int)(freq.QuadPart / 10);
    priClass = GetPriorityClass(GetCurrentProcess());
    thPri = GetThreadPriority(GetCurrentThread());
    SetPriorityClass(GetCurrentProcess(), REALTIME_PRIORITY_CLASS);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    tries = 0;
    p = &stamp0;
    do {
        t0.QuadPart = 0;
        stamp0.QuadPart = 0;
        stamp1.QuadPart = 0;
        t1.QuadPart = 0;
        __asm {
            cpuid
            rdtsc
            mov ebx, p
            mov [ebx], eax
            mov [ebx+4], edx
        }
        QueryPerformanceCounter(&t0);
        {
            __int64 end = t0.QuadPart + ticks;
            LARGE_INTEGER *q;

            cur.QuadPart = 0;
            do
                QueryPerformanceCounter(&cur);
            while (end > cur.QuadPart);
            QueryPerformanceCounter(&t1);
            q = &stamp1;
            __asm {
                cpuid
                rdtsc
                mov ebx, q
                mov [ebx], eax
                mov [ebx+4], edx
            }
            if (cur.QuadPart - end < 100)
                break;
        }
    } while (++tries < 10);
    SetPriorityClass(GetCurrentProcess(), priClass);
    SetThreadPriority(GetCurrentThread(), thPri);
    secs = (double)(t1.QuadPart - t0.QuadPart) / (double)freq.QuadPart;
    if (g_RdtscOverhead == 0xffffff) {
        LARGE_INTEGER o0, o1;
        LARGE_INTEGER *q0, *q1;
        int i;
        unsigned d;

        q0 = &o0;
        q1 = &o1;
        for (i = 50; i; i--) {
            __asm {
                cpuid
                rdtsc
                mov ebx, q0
                mov [ebx], eax
                mov [ebx+4], edx
            }
            __asm {
                cpuid
                rdtsc
                mov ebx, q1
                mov [ebx], eax
                mov [ebx+4], edx
            }
            d = o1.LowPart - o0.LowPart;
            if (g_RdtscOverhead >= d)
                g_RdtscOverhead = d;
        }
    }
    g_CpuSpeed = (unsigned)(int)((double)(__int64)(stamp1.LowPart - stamp0.LowPart - g_RdtscOverhead * 2)
                                 / secs * 1e-6 + 1.0) * 1000000;
    return g_CpuSpeed;
}

// 0x5af3b0: GHW::LogSysInfo, todo.
