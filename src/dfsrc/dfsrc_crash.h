/*
 * dfsrc_crash.h -- the crash log of the debug build: for each access
 * violation, illegal instruction and int3 (an unwritten function's stub,
 * build/mkstubs.py), the registers and the code addresses on the stack are
 * written to dfsrc.log (dfsrc_debug.h). Then the exception goes on as it
 * would have (the game's own handler, SYSDUMP.TXT).
 *
 * Include it in ONE file, after <windows.h>, and install the handler once
 * at the start (sysmgr.c, WinMain):
 *
 *   #include "dfsrc_crash.h"
 *   ...
 *   DFSRC_INSTALL_CRASH_HANDLER();
 *
 * Release builds get nothing: without DFSRC_DEBUG the macro is empty and
 * this header includes nothing.
 *
 * The handler is a vectored one (AddVectoredExceptionHandler, found at run
 * time: VC6's headers do not declare it). It runs before the handlers of
 * the frames, so it logs also when the chain of those is broken. The game
 * is compiled without frame pointers, so there is no walk of the frames:
 * the handler logs each word of the stack that is an address in the code
 * of the executable. Most are return addresses; some are old values.
 * build/crashsym.py gives the function of each address from the .map:
 *
 *   build/crashsym.py out/dfbhd-modern-debug/dfsrc.log
 *
 * DFSRC_WATCH=<hex address> (in the environment) also sets a hardware
 * watchpoint: each write to the 4 bytes at that address logs the code
 * address of the write and the code addresses on the stack (the first 32
 * writes). DFSRC_WATCH=*<hex global>+<hex offset> watches a field of an
 * object on the heap: the global holds the pointer. build/run.sh passes
 * it to the game.
 */
#ifndef DFSRC_CRASH_H
#define DFSRC_CRASH_H

#ifdef DFSRC_DEBUG

#include "dfsrc_debug.h"

#define DFSRC_CRASH_LOG(args) (DfsrcLogAt("crash", 0), DfsrcLogf args)

static int g_DfsrcCrashes;
static DWORD g_DfsrcWatch;              /* DFSRC_WATCH: the address that is watched */
static int g_DfsrcWatchHits;
static HANDLE g_DfsrcWatchThread;       /* the main thread */

static LONG WINAPI DfsrcCrashHandler(EXCEPTION_POINTERS *ep)
{
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    CONTEXT *c = ep->ContextRecord;
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)GetModuleHandleA(0);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)((char *)dos + dos->e_lfanew);
    DWORD lo = (DWORD)dos + nt->OptionalHeader.BaseOfCode;
    DWORD hi = lo + nt->OptionalHeader.SizeOfCode;
    DWORD *sp;
    MEMORY_BASIC_INFORMATION mbi;
    DWORD top;
    int i, n;

    if (code == EXCEPTION_SINGLE_STEP && (c->Dr6 & 0xf)) {
        if (g_DfsrcWatchHits++ < 32) {
            DFSRC_CRASH_LOG(("WATCH: write to 0x%08lx by 0x%08lx (value now 0x%08lx)",
                             g_DfsrcWatch, c->Eip, *(DWORD *)g_DfsrcWatch));
            sp = (DWORD *)c->Esp;
            for (i = n = 0; i < 0x400 && n < 8; i++)
                if (sp[i] >= lo && sp[i] < hi) {
                    DFSRC_CRASH_LOG(("  stack +%04x: %08lx", i * 4, sp[i]));
                    n++;
                }
        }
        c->Dr6 = 0;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (code != EXCEPTION_ACCESS_VIOLATION && code != EXCEPTION_ILLEGAL_INSTRUCTION &&
        code != EXCEPTION_BREAKPOINT && code != EXCEPTION_INT_DIVIDE_BY_ZERO &&
        code != EXCEPTION_STACK_OVERFLOW)
        return EXCEPTION_CONTINUE_SEARCH;
    if (g_DfsrcCrashes++ >= 4)
        return EXCEPTION_CONTINUE_SEARCH;
    DFSRC_CRASH_LOG(("CRASH: exception 0x%08lx at 0x%08lx (address 0x%08lx)", code,
                     (unsigned long)ep->ExceptionRecord->ExceptionAddress,
                     ep->ExceptionRecord->NumberParameters > 1 ?
                         ep->ExceptionRecord->ExceptionInformation[1] : 0));
    DFSRC_CRASH_LOG(("  eax %08lx ebx %08lx ecx %08lx edx %08lx esi %08lx edi %08lx",
                     c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi));
    DFSRC_CRASH_LOG(("  ebp %08lx esp %08lx eip %08lx", c->Ebp, c->Esp, c->Eip));
    /* the code addresses on the stack, up to the end of its committed part */
    sp = (DWORD *)c->Esp;
    top = (DWORD)sp + 0x2000;
    if (VirtualQuery(sp, &mbi, sizeof(mbi)) && (DWORD)mbi.BaseAddress + mbi.RegionSize < top)
        top = (DWORD)mbi.BaseAddress + mbi.RegionSize;
    for (i = n = 0; (DWORD)&sp[i] < top && n < 40; i++) {
        if (sp[i] >= lo && sp[i] < hi) {
            DFSRC_CRASH_LOG(("  stack +%04x: %08lx", i * 4, sp[i]));
            n++;
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

/* sets the debug register 0 of the main thread: a write of 4 bytes at
 * g_DfsrcWatch. A thread cannot set its own debug registers while it runs,
 * thus a second thread does it. */
static void DfsrcSetWatch(void)
{
    CONTEXT ctx;

    SuspendThread(g_DfsrcWatchThread);
    memset(&ctx, 0, sizeof(ctx));
    ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    ctx.Dr0 = g_DfsrcWatch & ~3;
    ctx.Dr7 = 1 | (1 << 16) | (3 << 18);        /* L0, a write, 4 bytes */
    if (!SetThreadContext(g_DfsrcWatchThread, &ctx))
        DFSRC_LOG(("watch: SetThreadContext failed (%lu)", GetLastError()));
    ResumeThread(g_DfsrcWatchThread);
    DFSRC_LOG(("watch: writes to 0x%08lx", g_DfsrcWatch));
}

static DWORD WINAPI DfsrcWatchProc(LPVOID unused)
{
    DfsrcSetWatch();
    return 0;
}

/* DFSRC_WATCH=*<global>+<offset> (hex): the address is the pointer in the
 * global plus the offset (a field of an object on the heap). This thread
 * reads the pointer each 50 ms and moves the watch when it changes. */
static DWORD g_DfsrcWatchPtr, g_DfsrcWatchOff;

static DWORD WINAPI DfsrcWatchPtrProc(LPVOID unused)
{
    DWORD p;

    for (;;) {
        p = *(DWORD *)g_DfsrcWatchPtr;
        if (p && p + g_DfsrcWatchOff != g_DfsrcWatch) {
            g_DfsrcWatch = p + g_DfsrcWatchOff;
            DfsrcSetWatch();
        }
        Sleep(50);
    }
    return 0;
}

static void DfsrcInstallWatch(void)
{
    char buf[32], *e;
    HANDLE t;

    if (!GetEnvironmentVariableA("DFSRC_WATCH", buf, sizeof(buf)))
        return;
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(),
                    &g_DfsrcWatchThread, 0, FALSE, DUPLICATE_SAME_ACCESS);
    if (buf[0] == '*') {
        g_DfsrcWatchPtr = strtoul(buf + 1, &e, 16);
        g_DfsrcWatchOff = *e == '+' ? strtoul(e + 1, 0, 16) : 0;
        CloseHandle(CreateThread(0, 0, DfsrcWatchPtrProc, 0, 0, 0));
        DFSRC_LOG(("watch: writes to *0x%08lx + 0x%lx", g_DfsrcWatchPtr, g_DfsrcWatchOff));
        return;
    }
    g_DfsrcWatch = strtoul(buf, 0, 16);
    t = CreateThread(0, 0, DfsrcWatchProc, 0, 0, 0);
    WaitForSingleObject(t, INFINITE);
    CloseHandle(t);
}

typedef PVOID (WINAPI *DfsrcAddVeh_t)(ULONG, LONG (WINAPI *)(EXCEPTION_POINTERS *));

static void DfsrcInstallCrashHandler(void)
{
    DfsrcAddVeh_t add = (DfsrcAddVeh_t)GetProcAddress(GetModuleHandleA("kernel32.dll"),
                                                      "AddVectoredExceptionHandler");

    if (add)
        add(1, DfsrcCrashHandler);
    DFSRC_LOG(("crash handler %s", add ? "installed" : "not available"));
    if (add)
        DfsrcInstallWatch();
}

#define DFSRC_INSTALL_CRASH_HANDLER() DfsrcInstallCrashHandler()

#else

#define DFSRC_INSTALL_CRASH_HANDLER() ((void)0)

#endif /* DFSRC_DEBUG */

#endif /* DFSRC_CRASH_H */
