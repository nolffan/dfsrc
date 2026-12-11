/*
 * dfsrc_debug.h -- diagnostics for the debug build, and nothing in release.
 *
 * The release build has to compile to the retail bytes, so nothing here may
 * reach it: without DFSRC_DEBUG (which only the debug build defines, see
 * build/variant.sh) every macro below expands to nothing and this header
 * includes nothing. Arguments are not evaluated in release either, so never
 * put a side effect in them.
 *
 * Any file of any target can include it: src/dfsrc/ is on every
 * compiler's include path (build/env.sh).
 *
 *   #include "dfsrc_debug.h"
 *
 *   DFSRC_LOG(("loading world %s, %d objects", pName, nObjects));
 *   DFSRC_ASSERT(pObj != NULL);
 *
 *   #ifdef DFSRC_DEBUG
 *       ... any other debug-only code ...
 *   #endif
 *
 * DFSRC_LOG takes printf arguments in a second pair of parentheses (VC6
 * has no variadic macros). Each line is written, with the
 * time in milliseconds and the source file and line, to dfsrc.log in the
 * current directory (the game directory; $DFSRC_LOG names another file)
 * and to
 * OutputDebugString (shown by Wine with WINEDEBUG=+debugstr). DFSRC_ASSERT
 * logs a failed condition and carries on.
 *
 * Plain C and C++, MFC or not: it declares the two Win32 functions it calls
 * rather than including <windows.h>, which MFC files must not see before
 * their own headers.
 */
#ifndef DFSRC_DEBUG_H
#define DFSRC_DEBUG_H

#ifdef DFSRC_DEBUG

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif
__declspec(dllimport) void __stdcall OutputDebugStringA(const char *lpOutputString);
__declspec(dllimport) unsigned long __stdcall GetTickCount(void);
#ifdef __cplusplus
}
#endif

/* where the next DfsrcLogf line comes from (set by DFSRC_LOG) */
static const char *g_DfsrcLogFile;
static int g_DfsrcLogLine;

static void DfsrcLogAt(const char *file, int line)
{
    g_DfsrcLogFile = file;
    g_DfsrcLogLine = line;
}

static void __cdecl DfsrcLogf(const char *fmt, ...)
{
    char buf[1024];
    int n;
    va_list ap;
    FILE *f;
    const char *path;

    if (g_DfsrcLogLine > 0)
        n = _snprintf(buf, sizeof(buf) - 2, "[%8lu] %s(%d): ", GetTickCount(),
                      g_DfsrcLogFile ? g_DfsrcLogFile : "?", g_DfsrcLogLine);
    else            /* no source position: just a tag */
        n = _snprintf(buf, sizeof(buf) - 2, "[%8lu] %s: ", GetTickCount(),
                      g_DfsrcLogFile ? g_DfsrcLogFile : "?");
    if (n < 0)
        n = 0;
    va_start(ap, fmt);
    if (_vsnprintf(buf + n, sizeof(buf) - 2 - n, fmt, ap) < 0)
        n = sizeof(buf) - 2;            /* truncated: keep what fits */
    else
        n += (int)strlen(buf + n);
    va_end(ap);
    buf[n++] = '\n';
    buf[n] = '\0';

    OutputDebugStringA(buf);
    path = getenv("DFSRC_LOG");
    f = fopen(path && *path ? path : "dfsrc.log", "a");
    if (f) {
        fputs(buf, f);
        fclose(f);
    }
}

#define DFSRC_LOG(args) (DfsrcLogAt(__FILE__, __LINE__), DfsrcLogf args)
#define DFSRC_ASSERT(expr) \
    ((expr) ? (void)0 : (DfsrcLogAt(__FILE__, __LINE__), \
                         DfsrcLogf("assertion failed: %s", #expr)))

#else /* release: nothing */

#define DFSRC_LOG(args) ((void)0)
#define DFSRC_ASSERT(expr) ((void)0)

#endif /* DFSRC_DEBUG */

#endif /* DFSRC_DEBUG_H */
