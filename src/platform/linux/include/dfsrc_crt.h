/* dfsrc_crt.h -- Linux: what MSVC's C library has and glibc's has not, or
 * has under another name. The Linux build includes it before each file
 * (-include): MSVC's headers include each other more than glibc's, and the
 * game relies on it (atoi without <stdlib.h>, ...). */
#ifndef DFSRC_CRT_H
#define DFSRC_CRT_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#ifdef __cplusplus
extern "C" {
#endif

#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#define stricmp strcasecmp
#define strnicmp strncasecmp
#define _strdup strdup
#define _snprintf snprintf
#define _vsnprintf vsnprintf
#define _MAX_PATH 260
/* MSVC's FILE is struct _iobuf: the game names it so (netsock.cpp) */
#define _iobuf _IO_FILE
char *_strupr(char *s);
char *_strlwr(char *s);
char *_itoa(int value, char *buf, int radix);
#define _MAX_DRIVE 3
#define _MAX_DIR 256
#define _MAX_FNAME 256
#define _MAX_EXT 256
void _splitpath(const char *path, char *drive, char *dir, char *fname, char *ext);
void _makepath(char *path, const char *drive, const char *dir, const char *fname, const char *ext);
int _getw(FILE *stream);
int _putw(int w, FILE *stream);

/* the classes of MSVC's ctype table, for _isctype */
#define _UPPER 0x1
#define _LOWER 0x2
#define _DIGIT 0x4
#define _SPACE 0x8
#define _PUNCT 0x10
#define _CONTROL 0x20
#define _BLANK 0x40
#define _HEX 0x80
int _isctype(int c, int mask);
/* the game declares these two of MSVC's library itself (sysinfo.cpp) */
extern unsigned short *_pctype;         /* the table of the classes, for c < 256 */
extern int __mb_cur_max;                /* 1: no multibyte locale */

/* min and max: macros of MSVC's <stdlib.h> (C) and <windows.h> (C and
 * C++). In C++ they are functions here, so as not to break the C++
 * library's std::min and std::max. */
#ifndef __cplusplus
#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif
#endif
#define __min(a, b) (((a) < (b)) ? (a) : (b))
#define __max(a, b) (((a) > (b)) ? (a) : (b))

/* DFSRC_NOASM: the game's C versions of its inline assembly (the x86
 * assembly of MSVC, which 32-bit x86 alone can run). Set on any other
 * machine; on 32-bit x86 by -DDFSRC_NOASM, to check the C versions against
 * the assembly (tests/noasm). The Windows builds never set it. */
#if !defined(DFSRC_NOASM) && !defined(__i386__)
#define DFSRC_NOASM 1
#endif
#ifdef DFSRC_NOASM
#include "../../../dfsrc/dfsrc_noasm.h"
#endif

/* Structured exceptions (src/platform/linux/seh.c, on signals).
 *
 * In C, __try / __except as the game writes them: a fault in the block
 * jumps back to it (sigsetjmp), the filter is evaluated (with
 * GetExceptionInformation() and GetExceptionCode() of the fault) and the
 * handler runs. The block must not leave by break, continue, goto or
 * return (the game's do not). __finally is not made: WinMain (sysmgr.c),
 * its one user, has a Linux branch, which gives its filter to
 * SetUnhandledExceptionFilter.
 *
 * In C++ libstdc++ has its own __try: there DFSRC_TRY { } DFSRC_EXCEPT { }
 * (aitask.cpp), whose block may return. */
#include <setjmp.h>
#ifdef __cplusplus
extern "C" {
#endif
sigjmp_buf *w32_try_begin(void);
void w32_try_end(void);
struct _EXCEPTION_POINTERS *w32_exception_info(void);
unsigned int w32_exception_code(void);
void w32_seh_install(void);
#ifdef __cplusplus
}
struct w32_try_scope {
    sigjmp_buf *jb;
    w32_try_scope() : jb(w32_try_begin()) {}
    ~w32_try_scope() { w32_try_end(); }
};
#define DFSRC_TRY if (w32_try_scope w32_scope_; sigsetjmp(*w32_scope_.jb, 1) == 0)
#define DFSRC_EXCEPT else
#else
#define __try if (sigsetjmp(*w32_try_begin(), 1) == 0) \
    for (int w32_once_ = 1; w32_once_; w32_once_ = 0, w32_try_end())
#define __except(...) else if (w32_try_end(), (__VA_ARGS__))
#define __finally __finally_is_not_made_on_linux
#define GetExceptionInformation() w32_exception_info()
#define GetExceptionCode() w32_exception_code()
#endif

#ifdef __cplusplus
}

template <class A, class B> inline auto min(A a, B b) -> decltype(a < b ? a : b) { return a < b ? a : b; }
template <class A, class B> inline auto max(A a, B b) -> decltype(a > b ? a : b) { return a > b ? a : b; }
#endif

#endif /* DFSRC_CRT_H */
