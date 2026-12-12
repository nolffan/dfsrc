/* xndir.c -- NovaLogic's xn library: directories */
#include <windows.h>
#include <string.h>
#include "xn.h"

/* 0x10010da0: 1 if name is one directory */
int xndir_Exists(const char *name)
{
    WIN32_FIND_DATA fd, fd2;
    HANDLE h;

    h = FindFirstFile(name, &fd);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    if (FindNextFile(h, &fd2)) {
        FindClose(h);
        return 0;
    }
    if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
        FindClose(h);
        return 0;
    }
    FindClose(h);
    return 1;
}

/* 0x10010e20: makes a directory and the directories above it */
int xndir_Create(const char *path)
{
    char parent[1024];
    int n, r;

    if (path == NULL)
        return -1;
    if (xndir_Exists(path))
        return 0;
    if (xndir_GetParent(path, parent, sizeof(parent) - 1) == 0) {
        n = strlen(parent);
        if (n > 0 && parent[n - 1] != ':') {
            r = xndir_Create(parent);
            if (r < 0)
                return r;
        }
    }
    return CreateDirectory(path, NULL) == TRUE ? 0 : -1;
}

/* 0x10010eb0: the directory above path (without the last name and its
 * backslashes) */
int xndir_GetParent(const char *path, char *out, int size)
{
    int n, i;
    char *p;

    if (path == NULL)
        return -1;
    if (out == NULL)
        return -1;
    n = strlen(path);
    if (n == 0)
        return -1;
    if (size <= n)
        return -1;
    *out = 0;
    strcpy(out, path);
    p = out + n;
    i = n;
    while (i > 0) {
        if (*p == ':' || *p == '\\') {
            while (i > 0 && p[-1] == '\\') {
                i--;
                p--;
            }
            break;
        }
        i--;
        p--;
    }
    *p = 0;
    if (i == 0)
        return -1;
    if (xnstr_EndsWith(path, ":"))
        return -1;
    if (strcmp(path, "\\") == 0)
        return -1;
    return 0;
}
