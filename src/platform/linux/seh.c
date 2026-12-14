/* seh.c -- Linux: Windows' structured exceptions, as far as the game uses
 * them, on signals.
 *
 *  - __try / __except (dfsrc_crt.h): each __try pushes a guard (a
 *    sigjmp_buf) on a stack of the thread. A fault (SIGSEGV, SIGBUS,
 *    SIGFPE, SIGILL) in the block jumps back to the innermost guard, whose
 *    __except then evaluates its filter (GetExceptionInformation() is the
 *    fault's) and runs its handler. The game uses this for the reads of its
 *    crash report (sysmgr.c) and in aitask.cpp.
 *  - SetUnhandledExceptionFilter: a fault with no guard calls the filter
 *    at once, in the signal handler (on its own stack), so it sees the
 *    faulting thread's stack as it was: the game's crash report
 *    (sys_Filter, sysmgr.c). Then a short report with a backtrace goes to
 *    stderr, and the program dies by the signal (a core dump where they
 *    are on).
 *
 * The registers of CONTEXT are the i386's (the game's build); on other
 * machines its integer registers get the low halves of theirs. */
#include "win32_internal.h"

#include <execinfo.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ucontext.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_GUARDS 64

typedef struct {
    sigjmp_buf jb[MAX_GUARDS];
    int n;
    EXCEPTION_RECORD rec;
    CONTEXT ctx;
    EXCEPTION_POINTERS ptrs;
} SEH_THREAD;

static __thread SEH_THREAD t_Seh;
static LPTOP_LEVEL_EXCEPTION_FILTER s_Filter;
void w32_seh_install(void);
static volatile sig_atomic_t s_InFilter;
static int s_Installed;

sigjmp_buf *w32_try_begin(void)
{
    if (!s_Installed)
        w32_seh_install();
    if (t_Seh.n >= MAX_GUARDS) {
        fprintf(stderr, "dfbhd: __try nested too deep\n");
        abort();
    }
    return &t_Seh.jb[t_Seh.n++];
}

void w32_try_end(void)
{
    if (t_Seh.n > 0)
        t_Seh.n--;
}

int w32_try_depth(void)
{
    return t_Seh.n;
}

EXCEPTION_POINTERS *w32_exception_info(void)
{
    return &t_Seh.ptrs;
}

DWORD w32_exception_code(void)
{
    return t_Seh.rec.ExceptionCode;
}

LPTOP_LEVEL_EXCEPTION_FILTER SetUnhandledExceptionFilter(LPTOP_LEVEL_EXCEPTION_FILTER f)
{
    LPTOP_LEVEL_EXCEPTION_FILTER old = s_Filter;
    s_Filter = f;
    w32_seh_install();
    return old;
}

static DWORD code_of(int sig, const siginfo_t *si)
{
    switch (sig) {
    case SIGSEGV:
        return EXCEPTION_ACCESS_VIOLATION;
    case SIGBUS:
        return si->si_code == BUS_ADRALN ? EXCEPTION_DATATYPE_MISALIGNMENT : EXCEPTION_ACCESS_VIOLATION;
    case SIGILL:
        return si->si_code == ILL_PRVOPC ? EXCEPTION_PRIV_INSTRUCTION : EXCEPTION_ILLEGAL_INSTRUCTION;
    case SIGTRAP:
        return EXCEPTION_BREAKPOINT;
    case SIGFPE:
        switch (si->si_code) {
        case FPE_INTDIV: return EXCEPTION_INT_DIVIDE_BY_ZERO;
        case FPE_INTOVF: return EXCEPTION_INT_OVERFLOW;
        case FPE_FLTDIV: return EXCEPTION_FLT_DIVIDE_BY_ZERO;
        case FPE_FLTOVF: return EXCEPTION_FLT_OVERFLOW;
        case FPE_FLTUND: return EXCEPTION_FLT_UNDERFLOW;
        case FPE_FLTRES: return EXCEPTION_FLT_INEXACT_RESULT;
        default:         return EXCEPTION_FLT_INVALID_OPERATION;
        }
    }
    return 0xE0000000u | (DWORD)sig;
}

static void fill(int sig, siginfo_t *si, ucontext_t *uc)
{
    EXCEPTION_RECORD *r = &t_Seh.rec;
    CONTEXT *c = &t_Seh.ctx;

    memset(r, 0, sizeof(*r));
    memset(c, 0, sizeof(*c));
    r->ExceptionCode = code_of(sig, si);
    r->ExceptionAddress = si->si_addr;
#if defined(__i386__)
    {
        greg_t *g = uc->uc_mcontext.gregs;
        c->Eax = g[REG_EAX]; c->Ebx = g[REG_EBX]; c->Ecx = g[REG_ECX]; c->Edx = g[REG_EDX];
        c->Esi = g[REG_ESI]; c->Edi = g[REG_EDI]; c->Ebp = g[REG_EBP]; c->Esp = g[REG_ESP];
        c->Eip = g[REG_EIP]; c->EFlags = g[REG_EFL];
        c->SegCs = g[REG_CS]; c->SegSs = g[REG_SS]; c->SegDs = g[REG_DS]; c->SegEs = g[REG_ES];
        c->SegFs = g[REG_FS]; c->SegGs = g[REG_GS];
        if (sig == SIGSEGV || sig == SIGBUS) {
            r->ExceptionAddress = (void *)g[REG_EIP];
            r->NumberParameters = 2;
            r->ExceptionInformation[0] = (g[REG_ERR] & 2) ? 1 : 0;  /* 1: a write */
            r->ExceptionInformation[1] = (ULONG_PTR)si->si_addr;
        }
    }
#elif defined(__x86_64__)
    {
        greg_t *g = uc->uc_mcontext.gregs;
        c->Eax = (DWORD)g[REG_RAX]; c->Ebx = (DWORD)g[REG_RBX]; c->Ecx = (DWORD)g[REG_RCX];
        c->Edx = (DWORD)g[REG_RDX]; c->Esi = (DWORD)g[REG_RSI]; c->Edi = (DWORD)g[REG_RDI];
        c->Ebp = (DWORD)g[REG_RBP]; c->Esp = (DWORD)g[REG_RSP]; c->Eip = (DWORD)g[REG_RIP];
        c->EFlags = (DWORD)g[REG_EFL];
        if (sig == SIGSEGV || sig == SIGBUS) {
            r->ExceptionAddress = (void *)g[REG_RIP];
            r->NumberParameters = 2;
            r->ExceptionInformation[0] = (g[REG_ERR] & 2) ? 1 : 0;
            r->ExceptionInformation[1] = (ULONG_PTR)si->si_addr;
        }
    }
#else
    (void)uc;
    if (sig == SIGSEGV || sig == SIGBUS) {
        r->NumberParameters = 2;
        r->ExceptionInformation[1] = (ULONG_PTR)si->si_addr;
    }
#endif
    t_Seh.ptrs.ExceptionRecord = r;
    t_Seh.ptrs.ContextRecord = c;
}

static void put(const char *s)
{
    ssize_t r = write(2, s, strlen(s));
    (void)r;
}

/* The source lines of the backtrace, by addr2line when it is there (the
 * build has line tables): the program is dying, so a child process is
 * fine. */
static void source_lines(void **bt, int n)
{
    char addrs[48][20];
    char *argv[48 + 8];
    char exe[4096];
    int i, k = 0;
    ssize_t len;
    pid_t pid;

    /* (the program's path now: in the child, /proc/self/exe is addr2line) */
    len = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
    if (len <= 0)
        return;
    exe[len] = 0;

    argv[k++] = "addr2line";
    argv[k++] = "-f";
    argv[k++] = "-i";
    argv[k++] = "-p";
    argv[k++] = "-e";
    argv[k++] = exe;
    for (i = 0; i < n && i < 48; i++) {
        /* (a return address: the call is the byte before it) */
        snprintf(addrs[i], sizeof(addrs[i]), "%p", (void *)((char *)bt[i] - (i ? 1 : 0)));
        argv[k++] = addrs[i];
    }
    argv[k] = 0;
    pid = fork();
    if (pid == 0) {
        dup2(2, 1);
        execvp("addr2line", argv);
        _exit(127);
    }
    if (pid > 0) {
        int st;

        put("dfbhd: the source lines (addr2line):\n");
        waitpid(pid, &st, 0);
    }
}

static void handler(int sig, siginfo_t *si, void *ucv)
{
    char line[256];
    void *bt[48];
    int n;

    fill(sig, si, (ucontext_t *)ucv);
    if (t_Seh.n > 0)
        siglongjmp(t_Seh.jb[t_Seh.n - 1], 1);   /* to the innermost __try */

    snprintf(line, sizeof(line),
             "\ndfbhd: crashed: %s (exception %08x) at %p, address %p\n",
             strsignal(sig), (unsigned)t_Seh.rec.ExceptionCode,
             t_Seh.rec.ExceptionAddress, si->si_addr);
    put(line);
    if (s_Filter && !s_InFilter) {
        s_InFilter = 1;
        s_Filter(&t_Seh.ptrs);  /* the game's report: its crash file */
    }
    n = backtrace(bt, 48);
    put("dfbhd: backtrace:\n");
    backtrace_symbols_fd(bt, n, 2);
    source_lines(bt, n);
    put("dfbhd: please send this output with the game's crash file\n");
    /* die by the signal: the default action, when the fault comes again */
    signal(sig, SIG_DFL);
    if (sig != SIGSEGV && sig != SIGBUS && sig != SIGFPE && sig != SIGILL)
        raise(sig);
}

void w32_seh_install(void)
{
    static const int sigs[] = { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGTRAP };
    static char altstack[256 * 1024];
    stack_t ss;
    struct sigaction sa;
    size_t i;
    void *warm[1];

    if (s_Installed)
        return;
    s_Installed = 1;
    backtrace(warm, 1);     /* (loads libgcc now, not in the handler) */
    ss.ss_sp = altstack;
    ss.ss_size = sizeof(altstack);
    ss.ss_flags = 0;
    sigaltstack(&ss, NULL);
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = handler;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_NODEFER;
    sigemptyset(&sa.sa_mask);
    for (i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++)
        sigaction(sigs[i], &sa, NULL);
}
