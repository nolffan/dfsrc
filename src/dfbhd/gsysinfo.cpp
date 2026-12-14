// gsysinfo.cpp -- GLib2's hardware object g_Ghw and the report of the
// system (the speed of the CPU, the memory) in GHW.TXT.
// Reconstructed for dfsrc from dfbhd.exe (0x5af170..0x5afcd0).

#include "dfint.h"
#include <stdio.h>
#include <string.h>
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
// do not change ours; ours also puts cur above t0, retail t0 above cur;
// __int64 for o0 and o1, q at the top and p in the loop do not change
// it). The speed of the CPU in Hz (rounded up to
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
#ifdef DFSRC_NOASM
        p->QuadPart = (__int64)dfsrc_rdtsc();
#else
        __asm {
            cpuid
            rdtsc
            mov ebx, p
            mov [ebx], eax
            mov [ebx+4], edx
        }
#endif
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
#ifdef DFSRC_NOASM
            q->QuadPart = (__int64)dfsrc_rdtsc();
#else
            __asm {
                cpuid
                rdtsc
                mov ebx, q
                mov [ebx], eax
                mov [ebx+4], edx
            }
#endif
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
#ifdef DFSRC_NOASM
            q0->QuadPart = (__int64)dfsrc_rdtsc();
#else
            __asm {
                cpuid
                rdtsc
                mov ebx, q0
                mov [ebx], eax
                mov [ebx+4], edx
            }
#endif
#ifdef DFSRC_NOASM
            q1->QuadPart = (__int64)dfsrc_rdtsc();
#else
            __asm {
                cpuid
                rdtsc
                mov ebx, q1
                mov [ebx], eax
                mov [ebx+4], edx
            }
#endif
            d = o1.LowPart - o0.LowPart;
            if (g_RdtscOverhead >= d)
                g_RdtscOverhead = d;
        }
    }
    g_CpuSpeed = (unsigned)(int)((double)(__int64)(stamp1.LowPart - stamp0.LowPart - g_RdtscOverhead * 2)
                                 / secs * 1e-6 + 1.0) * 1000000;
    return g_CpuSpeed;
}

// What LogSysInfo finds out about the processor (cpuid), the memory
// and Windows.
struct GCPUINFO {
    char vendor[0x30];          // +0x00: "GenuineIntel", "AuthenticAMD"
    DWORD type;                 // +0x30
    DWORD family;               // +0x34
    DWORD model;                // +0x38
    DWORD stepping;             // +0x3c
    DWORD mmx;                  // +0x40
    DWORD amd3dnow;             // +0x44
    DWORD sse;                  // +0x48
    DWORD serial;               // +0x4c: the processor serial number
    DWORD cacheKnown;           // +0x50
    DWORD dataCache;            // +0x54: L1, in K
    DWORD codeCache;            // +0x58: L1, in K
    DWORD l2Cache;              // +0x5c: in K
    DWORD numProcessors;        // +0x60
    DWORD totalPhys;            // +0x64
    DWORD availPhys;            // +0x68
    DWORD totalPageFile;        // +0x6c
    DWORD availPageFile;        // +0x70
    DWORD platform;             // +0x74
    DWORD major;                // +0x78
    DWORD minor;                // +0x7c
    DWORD build;                // +0x80
    char csd[128];              // +0x84
};

// The cache sizes of one register of cpuid 2 (Intel's descriptors).
#define CACHEDESC(r)                                                    \
    if (!(r & 0x80000000)) {                                            \
        for (s = 0; s < 32; s += 8) {                                   \
            switch ((r >> s) & 0xff) {                                  \
            case 0x06: info.codeCache = 8; break;                       \
            case 0x08: info.codeCache = 16; break;                      \
            case 0x0a: info.dataCache = 8; break;                       \
            case 0x0c: info.dataCache = 16; break;                      \
            case 0x40: info.l2Cache = 0; break;                         \
            case 0x41: info.l2Cache = 128; break;                       \
            case 0x42: info.l2Cache = 256; break;                       \
            case 0x43: info.l2Cache = 512; break;                       \
            case 0x44: info.l2Cache = 1024; break;                      \
            case 0x45: info.l2Cache = 2048; break;                      \
            }                                                           \
        }                                                               \
    }

// 0x5af3b0. Writes the processor (cpuid: the vendor, the family, MMX,
// 3DNow!, SSE, the caches), its speed, the processors and the memory to
// the log f.
// near: the stack slots of the register copies (retail: a -4, d -8, n
// -0xc, c -0x10, b -0x14; ours swaps a with d and n with c; the order and
// the names of the declarations, and extra uses, do not change it).
void GHW::LogSysInfo(FILE *f)
{
    DWORD d;
    DWORD a;
    DWORD c;
    DFDWORD n;
    DWORD b;
    int i, s;
    unsigned speed;
    MEMORYSTATUS ms;
    SYSTEM_INFO si;
    GCPUINFO info;
    OSVERSIONINFO ov;

    n = (DFDWORD)&info;
    memset(&info, 0, sizeof(info));
#ifdef DFSRC_NOASM
    {
        unsigned int r[4];

        dfsrc_cpuid(0, r);
        a = r[0];
        memcpy((char *)&info, &r[1], 4);
        memcpy((char *)&info + 4, &r[3], 4);
        memcpy((char *)&info + 8, &r[2], 4);
    }
#else
    __asm {
        pushad
        mov edi, n
        mov eax, 0
        cpuid
        mov a, eax
        mov [edi], ebx
        mov [edi+8], ecx
        mov [edi+4], edx
        popad
    }
#endif
    n = a;
    if (!strcmp(info.vendor, "GenuineIntel")) {
#ifdef DFSRC_NOASM
        {
            unsigned int r[4];

            dfsrc_cpuid(1, r);
            a = r[0];
            d = r[3];
        }
#else
        __asm {
            pushad
            mov eax, 1
            cpuid
            mov a, eax
            mov d, edx
            popad
        }
#endif
        info.amd3dnow = 0;
        info.type = (a >> 12) & 3;
        info.family = (a >> 8) & 0xf;
        info.model = (a >> 4) & 0xf;
        info.stepping = a & 0xf;
        info.mmx = (d >> 23) & 1;
        info.sse = (d >> 25) & 1;
        info.serial = (d >> 18) & 1;
        if (n >= 2) {
            info.cacheKnown = 1;
#ifdef DFSRC_NOASM
            {
                unsigned int r[4];

                dfsrc_cpuid(2, r);
                a = r[0];
                b = r[1];
                c = r[2];
                d = r[3];
            }
#else
            __asm {
                pushad
                mov eax, 2
                cpuid
                mov a, eax
                mov b, ebx
                mov c, ecx
                mov d, edx
                popad
            }
#endif
            n = a & 0xff;
            for (i = 0; i < (int)n; i++) {
#ifdef DFSRC_NOASM
                {
                    unsigned int r[4];

                    dfsrc_cpuid(2, r);
                    a = r[0];
                    b = r[1];
                    c = r[2];
                    d = r[3];
                }
#else
                __asm {
                    pushad
                    mov eax, 2
                    cpuid
                    mov a, eax
                    mov b, ebx
                    mov c, ecx
                    mov d, edx
                    popad
                }
#endif
                a &= 0xffffff00;
                CACHEDESC(a)
                CACHEDESC(b)
                CACHEDESC(c)
                CACHEDESC(d)
            }
        }
    } else if (!strcmp(info.vendor, "AuthenticAMD")) {
#ifdef DFSRC_NOASM
        {
            unsigned int r[4];

            dfsrc_cpuid(1, r);
            a = r[0];
            d = r[3];
        }
#else
        __asm {
            pushad
            mov eax, 1
            cpuid
            mov a, eax
            mov d, edx
            popad
        }
#endif
        info.type = (a >> 12) & 3;
        info.family = (a >> 8) & 0xf;
        info.model = (a >> 4) & 0xf;
        info.stepping = a & 0xf;
        info.mmx = (d >> 23) & 1;
        info.sse = (d >> 25) & 1;
        info.serial = (d >> 18) & 1;
#ifdef DFSRC_NOASM
        {
            unsigned int r[4];

            dfsrc_cpuid(0x80000001, r);
            d = r[3];
        }
#else
        __asm {
            pushad
            mov eax, 0x80000001
            cpuid
            mov d, edx
            popad
        }
#endif
        info.cacheKnown = 1;
        info.amd3dnow = d >> 31;
#ifdef DFSRC_NOASM
        {
            unsigned int r[4];

            dfsrc_cpuid(0x80000005, r);
            c = r[2];
            d = r[3];
        }
#else
        __asm {
            pushad
            mov eax, 0x80000005
            cpuid
            mov c, ecx
            mov d, edx
            popad
        }
#endif
        info.dataCache = c >> 24;
        info.codeCache = d >> 24;
#ifdef DFSRC_NOASM
        {
            unsigned int r[4];

            c = 0;
            dfsrc_cpuid(0x80000001, r);
            if ((int)(r[0] & 0xffff) >= 6) {
                dfsrc_cpuid(0x80000006, r);
                c = r[2];
            }
        }
#else
        __asm {
            pushad
            mov c, 0
            mov eax, 0x80000001
            cpuid
            and eax, 0xffff
            cmp eax, 6
            jl noL2
            mov eax, 0x80000006
            cpuid
            mov c, ecx
        noL2:
            popad
        }
#endif
        info.l2Cache = c >> 16;
    }
    memset(&si, 0, sizeof(si));
    GetSystemInfo(&si);
    info.numProcessors = si.dwNumberOfProcessors;
    memset(&ms, 0, sizeof(ms));
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatus(&ms);
    info.totalPhys = ms.dwTotalPhys;
    info.availPhys = ms.dwAvailPhys;
    info.totalPageFile = ms.dwTotalPageFile;
    info.availPageFile = ms.dwAvailPageFile;
    memset(&ov, 0, sizeof(ov));
    ov.dwOSVersionInfoSize = sizeof(ov);
    GetVersionEx(&ov);
    info.major = ov.dwMajorVersion;
    info.minor = ov.dwMinorVersion;
    info.build = ov.dwBuildNumber;
    info.platform = ov.dwPlatformId;
    strcpy(info.csd, ov.szCSDVersion);
    speed = GetCpuSpeed() / 1000000;
    fprintf(f, "CPU class: %s ~%iMhz (%i)  with:%s%s%s\n", info.vendor, speed,
            info.numProcessors, info.mmx ? " MMX" : " -", info.amd3dnow ? " 3DNOW" : " -",
            info.sse ? " SIMD" : " -");
    fprintf(f, "           %i/%i/%i/%i\n", info.type, info.family, info.model, info.stepping);
    if (info.cacheKnown)
        fprintf(f, "           L1 chip cache: %iK/%iK (code/data)\n"
                   "           L2 chip cache: %iK\n",
                info.codeCache, info.dataCache, info.l2Cache);
    else
        fprintf(f, "           chip cache: unknown\n");
    fprintf(f, "Memory:    Physical:  %4iMb  (%iMb available)\n", info.totalPhys >> 20,
            info.availPhys >> 20);
    fprintf(f, "           Page File: %4iMb  (%iMb available)\n", info.totalPageFile >> 20,
            info.availPageFile >> 20);
}
