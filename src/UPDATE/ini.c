/*
 * ini.c -- the reader of the configuration files of UPDATE.EXE
 * (update.inf, UPDATE.WIZ and the files that the server sends).
 *
 * A file is "[SECTION]" lines and "KEY=value" lines. The reader keeps the
 * whole file in memory, one line at a time.
 *
 * One of the three C objects of Visual C++ 6.0 (cl 12.00.8168) in the
 * image: its string literals are in .data.
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "update.h"

static char *g_iniBuf;          /* the file */
static int g_iniSize;           /* its size */
static char *g_iniCur;          /* the current line */
static unsigned g_iniLines;     /* the number of lines */
static unsigned g_iniLine;      /* the number of the current line */

/* 0x401000 */
int Ini_Open(char *path)
{
    HANDLE h;
    DWORD got;
    char *p;
    int i;
    int n;

    h = CreateFile(path, GENERIC_READ, 0, NULL, OPEN_EXISTING,
                   FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    g_iniSize = GetFileSize(h, NULL);
    if (g_iniSize == -1) {
        g_iniSize = 0;
        CloseHandle(h);
        return 0;
    }
    g_iniBuf = malloc(g_iniSize);
    if (g_iniBuf == NULL) {
        g_iniSize = 0;
        CloseHandle(h);
        return 0;
    }
    memset(g_iniBuf, 0, g_iniSize);
    if (!ReadFile(h, g_iniBuf, g_iniSize, &got, NULL)) {
        GetLastError();
        CloseHandle(h);
        free(g_iniBuf);
        return 0;
    }
    CloseHandle(h);
    if ((int)got != g_iniSize) {
        free(g_iniBuf);
        return 0;
    }
    g_iniLine = 0;
    g_iniLines = 0;
    g_iniCur = g_iniBuf;
    p = g_iniBuf;
    for (i = 0, n = g_iniSize; i < n; i++) {
        if (*p == '\r' && p[1] == '\n') {
            *p = '\n';
            p[1] = 0;
        }
        if (*p == '\n')
            g_iniLines++;
        p++;
    }
    return 1;
}

/* 0x401140 */
int Ini_Close(void)
{
    if (g_iniBuf) {
        free(g_iniBuf);
        g_iniBuf = NULL;
        g_iniSize = 0;
    }
    return 1;
}

/* 0x401170 */
char *Ini_GetLine(char *out, int max)
{
    if (g_iniLine >= g_iniLines)
        return NULL;
    strncpy(out, g_iniCur, max);
    g_iniCur += strlen(out) + 1;
    g_iniLine++;
    return out;
}

/* 0x4011d0 */
int Ini_FindSection(char *name)
{
    char section[128];

    g_iniLine = 0;
    g_iniCur = g_iniBuf;
    _strupr(name);
    while (g_iniLine < g_iniLines) {
        if (sscanf(g_iniCur, "[%[A-Z_0123456789]", section)
                && !strcmp(section, name)) {
            g_iniCur += strlen(g_iniCur) + 1;
            g_iniLine++;
            return (int)g_iniCur;
        }
        g_iniCur += strlen(g_iniCur) + 1;
        g_iniLine++;
    }
    return 0;
}

/* 0x4012e0 */
int Ini_GetKey(char *section, char *key, char *out, int max, int *num)
{
    char line[128];
    char name[128];
    char value[128];
    char *p;
    int more = 1;


    if (!Ini_FindSection(section))
        return 0;
    _strupr(key);
    while (more) {
        if (!Ini_GetLine(line, 128))
            more = 0;
        if (sscanf(line, "[%s", name))
            more = 0;
        if (sscanf(line, "%[^\n\r=]=%[^\n\r;]", name, value)) {
            while (name[strlen(name) - 1] == ' ' && strlen(name))
                name[strlen(name) - 1] = 0;
            if (!strcmp(name, key)) {
                p = value;
                while (*p == ' ' && *p)
                    p++;
                if (out)
                    strncpy(out, p, max);
                if (num)
                    *num = atoi(p);
                return 1;
            }
        }
    }
    return 0;
}

/* 0x401480: the next KEY of the current section */
int Ini_GetNextKey(char *key, char *out, int max, int *num)
{
    char line[128];
    char name[128];
    char value[128];
    char *p;

    _strupr(key);
    while (1) {
        if (!Ini_GetLine(line, 128))
            return 0;
        if (sscanf(line, "[%s", name))
            return 0;
        if (sscanf(line, "%[^\n\r=]=%[^\n\r;]", name, value)) {
            while (name[strlen(name) - 1] == ' ' && strlen(name))
                name[strlen(name) - 1] = 0;
            if (!strcmp(name, key))
                break;
        }
    }
    p = value;
    while (*p == ' ' && *p)
        p++;
    if (out)
        strncpy(out, p, max);
    if (num)
        *num = atoi(p);
    return 1;
}
