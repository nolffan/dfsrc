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
 */
#ifndef DFSRC_CRASH_H
#define DFSRC_CRASH_H

#ifdef DFSRC_DEBUG

#include "dfsrc_debug.h"

#define DFSRC_CRASH_LOG(args) (DfsrcLogAt("crash", 0), DfsrcLogf args)

static int g_DfsrcCrashes;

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

typedef PVOID (WINAPI *DfsrcAddVeh_t)(ULONG, LONG (WINAPI *)(EXCEPTION_POINTERS *));

static void DfsrcInstallCrashHandler(void)
{
    DfsrcAddVeh_t add = (DfsrcAddVeh_t)GetProcAddress(GetModuleHandleA("kernel32.dll"),
                                                      "AddVectoredExceptionHandler");

    if (add)
        add(1, DfsrcCrashHandler);
    DFSRC_LOG(("crash handler %s", add ? "installed" : "not available"));
}

#define DFSRC_INSTALL_CRASH_HANDLER() DfsrcInstallCrashHandler()

#else

#define DFSRC_INSTALL_CRASH_HANDLER() ((void)0)

#endif /* DFSRC_DEBUG */

#endif /* DFSRC_CRASH_H */
