/* win32_internal.h -- what the files of the Linux Win32 layer share:
 * the objects behind a HANDLE, the last error, and the translation of the
 * game's Windows paths. Not for the game's code. */
#ifndef DFSRC_WIN32_INTERNAL_H
#define DFSRC_WIN32_INTERNAL_H

#include <windows.h>
#include <pthread.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Every HANDLE of this layer points to an object that starts with its
 * kind. INVALID_HANDLE_VALUE and the pseudo handles (GetCurrentProcess,
 * GetCurrentThread) are not objects. */
enum w32_kind {
    W32_FILE = 0x46494c45,      /* 'FILE' */
    W32_FIND,
    W32_MAPPING,
    W32_THREAD,
    W32_MUTEX,
    W32_STDIO,
};

typedef struct w32_object {
    enum w32_kind kind;
} w32_object;

#define W32_PSEUDO_PROCESS ((HANDLE)(intptr_t)-1)   /* as Windows */
#define W32_PSEUDO_THREAD ((HANDLE)(intptr_t)-2)

void *w32_new(enum w32_kind kind, size_t size);
/* the object of h, or 0 when h is not one of this kind */
void *w32_get(HANDLE h, enum w32_kind kind);
/* frees an object of w32_new: it is no longer a handle */
void w32_free(void *o);

/* the last error, of the calling thread (GetLastError) */
void w32_set_error(DWORD e);
/* the Win32 error of errno */
DWORD w32_errno_error(int e);

/* The game's path (backslashes, a drive letter maybe, any case) to the
 * Linux path of the same file: '\' becomes '/', "X:" is dropped, and each
 * part of the path that exists in another case is found in that case.
 * out has size bytes; returns out. */
char *w32_path(const char *in, char *out, size_t size);

/* the case-insensitive match of a name with a pattern of * and ? (the
 * patterns of FindFirstFile and _findfirst; "*.*" matches every name) */
int w32_match(const char *pattern, const char *name);

#ifdef __cplusplus
}
#endif

#endif
