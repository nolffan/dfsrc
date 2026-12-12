/* errlog.cpp -- IBrowse.dll: the error log _iberr.txt.
 * 0x100165a0..0x10016663 in the retail DLL.
 */
#include <stdio.h>
#include "ibrowse.h"

FILE *g_ErrFile;                        /* 0x10048618 */

/* 0x100165a0 */
void ib_ErrOpen(void)
{
    g_ErrFile = fopen("_iberr.txt", "w");
}

/* 0x100165c0 */
void ib_ErrClose(void)
{
    if (g_ErrFile)
        fclose(g_ErrFile);
}

/* 0x100165e0 */
void ib_ErrPrintf(const char *fmt, int arg)
{
    char line[128];

    if (g_ErrFile && fmt && *fmt)
    {
        sprintf(line, "%s\n", fmt);
        fprintf(g_ErrFile, line, arg);
    }
    fflush(g_ErrFile);
}

/* 0x10016640 */
void ib_ErrPuts(const char *text)
{
    fprintf(g_ErrFile, text);
    fflush(g_ErrFile);
}

/* The memory debugger of the debug build (DllMain): empty in the release
 * build. The retail link folds them with the other empty functions into
 * 0x10012710. */
void ibmem_Init(void)
{
}

void ibmem_Dump(const char *file)
{
}

void ibmem_Shutdown(void)
{
}
