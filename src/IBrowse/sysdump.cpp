/* sysdump.cpp -- IBrowse.dll: the crash report. ib_SysDump writes the
 * exception, the registers, the code bytes at the instruction pointer and
 * the top of the stack into an HTML string. A read that causes a second
 * exception stops that part of the report. Also the wildcard match of the
 * cookie paths. 0x10018b20..0x1001aeb3 in the retail DLL.
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "ibrowse.h"

/* add s to the end of *out (a new string each time) */
__forceinline void ibsd_Cat(char **out, const char *s)
{
    char *t = new char[strlen(*out) + strlen(s) + 1];
    strcpy(t, *out);
    strcat(t, s);
    if (*out) {
        delete *out;
        *out = 0;
    }
    *out = t;
}

/* 0x10018b20 */
void ib_SysDump(EXCEPTION_POINTERS *ep, char **out)
{
    char buf[4096];
    MEMORY_BASIC_INFORMATION mbi;
    SYSTEMTIME st;
    unsigned char *ip;
    unsigned long *sp;
    unsigned i, col;
    int err;
    unsigned words;

    if (!out)
        return;
    words = 256;
    __try {
        GetSystemTime(&st);
        *out = new char[18];
        strcpy(*out, "Context dump:<BR>");
        sprintf(buf, "Revision    : 2.0.0.2 (Dec 17 2003 11:45:36)<BR>");
        ibsd_Cat(out, buf);
        sprintf(buf, "Title       : IBrowse2.dll<BR>");
        ibsd_Cat(out, buf);
        sprintf(buf, "Timestamp   : %u/%u/%u %2.2ld:%2.2ld:%2.2ld<br>",
                st.wMonth, st.wDay, st.wYear, st.wHour, st.wMinute, st.wSecond);
        ibsd_Cat(out, buf);

        switch (ep->ExceptionRecord->ExceptionCode) {
        case EXCEPTION_ACCESS_VIOLATION:
            strcpy(buf, "an access violation");
            break;
        case EXCEPTION_DATATYPE_MISALIGNMENT:
            strcpy(buf, "a datatype misalignment");
            break;
        case EXCEPTION_BREAKPOINT:
            strcpy(buf, "a breakpoint");
            break;
        case EXCEPTION_SINGLE_STEP:
            strcpy(buf, "a single step");
            break;
        case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
            strcpy(buf, "an array bounds exceeded");
            break;
        case EXCEPTION_FLT_DENORMAL_OPERAND:
            strcpy(buf, "a denormal float operand");
            break;
        case EXCEPTION_FLT_DIVIDE_BY_ZERO:
            strcpy(buf, "a floating-point divide by zero");
            break;
        case EXCEPTION_FLT_INEXACT_RESULT:
            strcpy(buf, "a floating-point inexact result");
            break;
        case EXCEPTION_FLT_INVALID_OPERATION:
            strcpy(buf, "a floating-point invalid operation");
            break;
        case EXCEPTION_FLT_OVERFLOW:
            strcpy(buf, "a floating-point overflow");
            break;
        case EXCEPTION_FLT_STACK_CHECK:
            strcpy(buf, "a floating-point stack check");
            break;
        case EXCEPTION_FLT_UNDERFLOW:
            strcpy(buf, "a floating-point underflow");
            break;
        case EXCEPTION_INT_DIVIDE_BY_ZERO:
            strcpy(buf, "an integer divide by zero");
            break;
        case EXCEPTION_INT_OVERFLOW:
            strcpy(buf, "an integer overflow");
            break;
        case EXCEPTION_PRIV_INSTRUCTION:
            strcpy(buf, "a priv instruction");
            break;
        case EXCEPTION_IN_PAGE_ERROR:
            strcpy(buf, "an in page error");
            break;
        case EXCEPTION_ILLEGAL_INSTRUCTION:
            strcpy(buf, "an illegal instruction");
            break;
        case EXCEPTION_INVALID_DISPOSITION:
            strcpy(buf, "an invalid dispostion");
            break;
        case EXCEPTION_NONCONTINUABLE_EXCEPTION:
            strcpy(buf, "a noncontinuable");
            break;
        case EXCEPTION_STACK_OVERFLOW:
            strcpy(buf, "a stack overflow");
            break;
        default:
            sprintf(buf, "an unknown exception: ($%8.8lx)",
                    ep->ExceptionRecord->ExceptionCode);
            break;
        }
        ibsd_Cat(out, "This program has caused ");
        ibsd_Cat(out, buf);
        sprintf(buf, " exception at address $%8.8lx<br>",
                ep->ExceptionRecord->ExceptionAddress);
        ibsd_Cat(out, buf);
        VirtualQuery(GetModuleHandleA(0), &mbi, sizeof(mbi));
        sprintf(buf, " base address: $%8.8lx<P>", mbi.BaseAddress);
        ibsd_Cat(out, buf);
        if (ep->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION) {
            if (ep->ExceptionRecord->ExceptionInformation[0])
                sprintf(buf, "attempting to write to address $%8.8lx<BR>",
                        ep->ExceptionRecord->ExceptionInformation[1]);
            else
                sprintf(buf, "attempting to read from address $%8.8lx<BR>",
                        ep->ExceptionRecord->ExceptionInformation[1]);
            ibsd_Cat(out, buf);
        }
        ibsd_Cat(out, "<BR>");

        sprintf(buf, "EIP: 0x%8.8lx (%ld)<BR><BR>", ep->ContextRecord->Eip, ep->ContextRecord->Eip);
        ibsd_Cat(out, buf);
        sprintf(buf, "STACK: Current=$%8.8lx<BR><BR>", ep->ContextRecord->Esp);
        ibsd_Cat(out, buf);
        sprintf(buf, "EAX: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->Eax, ep->ContextRecord->Eax);
        ibsd_Cat(out, buf);
        sprintf(buf, "EBX: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->Ebx, ep->ContextRecord->Ebx);
        ibsd_Cat(out, buf);
        sprintf(buf, "ECX: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->Ecx, ep->ContextRecord->Ecx);
        ibsd_Cat(out, buf);
        sprintf(buf, "EDX: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->Edx, ep->ContextRecord->Edx);
        ibsd_Cat(out, buf);
        sprintf(buf, "ESI: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->Esi, ep->ContextRecord->Esi);
        ibsd_Cat(out, buf);
        sprintf(buf, "EDI: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->Edi, ep->ContextRecord->Edi);
        ibsd_Cat(out, buf);
        sprintf(buf, "EBP: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->Ebp, ep->ContextRecord->Ebp);
        ibsd_Cat(out, buf);
        sprintf(buf, "ESP: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->Esp, ep->ContextRecord->Esp);
        ibsd_Cat(out, buf);
        sprintf(buf, "EIP: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->Eip, ep->ContextRecord->Eip);
        ibsd_Cat(out, buf);
        sprintf(buf, "EFlags: 0x%8.8lx (%ld)<BR><BR>", ep->ContextRecord->EFlags, ep->ContextRecord->EFlags);
        ibsd_Cat(out, buf);
        sprintf(buf, "SegCs: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->SegCs, ep->ContextRecord->SegCs);
        ibsd_Cat(out, buf);
        sprintf(buf, "SegDs: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->SegDs, ep->ContextRecord->SegDs);
        ibsd_Cat(out, buf);
        sprintf(buf, "SegEs: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->SegEs, ep->ContextRecord->SegEs);
        ibsd_Cat(out, buf);
        sprintf(buf, "SegFs: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->SegFs, ep->ContextRecord->SegFs);
        ibsd_Cat(out, buf);
        sprintf(buf, "SegGs: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->SegGs, ep->ContextRecord->SegGs);
        ibsd_Cat(out, buf);
        sprintf(buf, "SegSs: 0x%8.8lx (%ld)<BR>", ep->ContextRecord->SegSs, ep->ContextRecord->SegSs);
        ibsd_Cat(out, buf);

        ip = (unsigned char *)ep->ContextRecord->Eip;
        ip -= 16;
        ibsd_Cat(out, "Code bytes before EIP:");
        err = 0;
        for (i = 0; !err && i < 16; i++) {
            __try {
                sprintf(buf, "%2x ", *ip++);
                ibsd_Cat(out, buf);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                ibsd_Cat(out, "<IP ERROR>");
                err = 1;
            }
        }
        ibsd_Cat(out, "<BR>");

        ip = (unsigned char *)ep->ContextRecord->Eip;
        ibsd_Cat(out, "Code bytes at EIP:    ");
        err = 0;
        for (i = 0; !err && i < 16; i++) {
            __try {
                sprintf(buf, "%2x ", *ip++);
                ibsd_Cat(out, buf);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                ibsd_Cat(out, "<IP ERROR>");
                err = 1;
            }
        }
        ibsd_Cat(out, "<BR><BR>");

        sp = (unsigned long *)ep->ContextRecord->Esp;
        ibsd_Cat(out, "Stack:");
        err = 0;
        i = 0;
        col = 0;
        for (; !err && i < words; i++, col++) {
            if ((col & 7) == 0) {
                sprintf(buf, "<BR>");
                ibsd_Cat(out, buf);
            }
            __try {
                sprintf(buf, "%08lx ", *sp++);
                ibsd_Cat(out, buf);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                ibsd_Cat(out, "<BR>STACK ERROR<BR>");
                err = 1;
            }
        }
        ibsd_Cat(out, "<BR><BR>");
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (*out) {
            delete *out;
            *out = 0;
        }
        *out = new char[26];
        strcpy(*out, "<BR>SYSDUMP ERROR!!!!<BR>");
    }
}

/* 0x1001ada0: match s with a pattern: * any string, ? any character,
 * # a digit, @ a letter, + one or more; the rest without regard to case */
int ib_WildMatch(const char *s, const char *pattern)
{
    for (;;) {
        if (!s && !pattern)
            return 1;
        if (!*pattern) {
            if (*s)
                return 0;
            return 1;
        }
        if (*pattern == '*') {
            if (!*++pattern)
                return 1;
            for (; *s; s++)
                if (ib_WildMatch(s, pattern))
                    return 1;
            continue;
        }
        if (!*s)
            return 0;
        if (*pattern == '?') {
            pattern++;
            s++;
        } else if (*pattern == '#') {
            if (*s < '0' || *s > '9')
                return 0;
            pattern++;
            s++;
        } else if (*pattern == '@') {
            if (*s < 'A')
                return 0;
            if (*s <= 'Z') {
                pattern++;
                s++;
            } else {
                if (*s < 'a' || *s > 'z')
                    return 0;
                pattern++;
                s++;
            }
        } else if (*pattern == '+') {
            pattern++;
            for (s++; *s; s++)
                if (ib_WildMatch(s, pattern))
                    return 1;
        } else {
            if (tolower((unsigned char)*pattern) != tolower((unsigned char)*s))
                return 0;
            pattern++;
            s++;
        }
    }
}
