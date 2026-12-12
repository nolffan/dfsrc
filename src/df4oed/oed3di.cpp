// oed3di.cpp -- the object editor: the export of the models to the 3DI
// file of the game: the log of the export (3di_log.txt). The functions
// after it (0x42ae90..) are the models of gpm.cpp.
// Reconstructed for dfsrc from df4oed.exe (0x42ad90..0x42ae90). The names
// of the file and of the functions are ours.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <d3d8.h>
#include "glib.h"
#include "oed.h"

extern "C" {
int file_ExistsEx(char *name);                          // 0x486fd0 (file.c)
}

#pragma auto_inline(off)

int g_LogStarted;                                       // 0x10fdf8c

// 0x42ad90
int ExpFileExists(char *name)
{
    return file_ExistsEx(name);
}

// 0x42ada0: adds the line msg to 3di_log.txt; the first call starts the
// file with the date. "<BREAK>" writes a line of dashes; a line that
// starts with "<TIME>" is not written.
void ExpLog(char *msg)
{
    SYSTEMTIME t;
    FILE *f;

    if (!g_LogStarted) {
        f = fopen("3di_log.txt", "wt+");
        if (!f)
            return;
        GetLocalTime(&t);
        fprintf(f, "----------------------------------------------------------------\n");
        fprintf(f, "3di_log.txt - LOG FILE - %i/%i/%i, %i:%02i:%02i\n",
                t.wMonth, t.wDay, t.wYear, t.wHour, t.wMinute, t.wSecond);
        fprintf(f, "----------------------------------------------------------------\n");
        g_LogStarted = 1;
    } else {
        f = fopen("3di_log.txt", "a");
    }
    if (!f)
        return;
    if (!_stricmp(msg, "<BREAK>"))
        fprintf(f, "----------------------------------------------------------------\n");
    else if (strncmp(msg, "<TIME>", 6))
        fprintf(f, msg);
    fclose(f);
}
