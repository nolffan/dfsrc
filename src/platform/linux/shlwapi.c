/* shlwapi.c -- Linux: the three path functions of shlwapi that the game
 * calls, on its Windows paths (either slash ends a directory). */
#include <windows.h>

#include <string.h>

static char *last_part(char *path)
{
    char *p = path, *s;
    for (s = path; *s; s++)
        if (*s == '\\' || *s == '/' || *s == ':')
            p = s + 1;
    return p;
}

/* adds ext when the name has no extension */
BOOL PathAddExtensionA(LPSTR path, LPCSTR ext)
{
    char *name = last_part(path);
    if (strchr(name, '.'))
        return TRUE;
    if (strlen(path) + strlen(ext ? ext : ".exe") >= MAX_PATH)
        return FALSE;
    strcat(path, ext ? ext : ".exe");
    return TRUE;
}

void PathRemoveExtensionA(LPSTR path)
{
    char *dot = strrchr(last_part(path), '.');
    if (dot)
        *dot = 0;
}

void PathStripPathA(LPSTR path)
{
    char *name = last_part(path);
    if (name != path)
        memmove(path, name, strlen(name) + 1);
}
