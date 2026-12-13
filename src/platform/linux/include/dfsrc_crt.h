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

/* Structured exceptions (__try, __except, __finally) exist on Windows
 * only. On Linux the protected block runs unprotected, a __finally block
 * runs after it, and an __except block never runs (its filter is not
 * evaluated). The game uses them in C in its crash report (sysmgr.c), which
 * Linux replaces with its own (to do), and once in aitask.cpp to survive
 * an access violation: there the Linux build crashes where Windows went
 * on (docs/PORTING.md). */
#ifndef __cplusplus  /* (C++: libstdc++ has its own __try; aitask.cpp tests DFSRC_LINUX) */
#define __try if (1)
#define __except(...) else if (0)
#define __finally
#define GetExceptionInformation() ((struct _EXCEPTION_POINTERS *)0)
#define GetExceptionCode() 0
#endif

#ifdef __cplusplus
}

template <class A, class B> inline auto min(A a, B b) -> decltype(a < b ? a : b) { return a < b ? a : b; }
template <class A, class B> inline auto max(A a, B b) -> decltype(a > b ? a : b) { return a > b ? a : b; }
#endif

#endif /* DFSRC_CRT_H */
