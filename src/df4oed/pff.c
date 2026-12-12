/* pff.c -- the PFF archives ("PFF3"): a header, a table of entries sorted
 * by name, the files. The mission editor's version (src/dfbhdmed/pff.c),
 * with the game's search (pff_Find removes the spaces at the end of the
 * name). The editor links only the functions below (/OPT:REF).
 * Reconstructed for dfsrc from df4oed.exe (0x487e70..0x4881a0); the last
 * C object of NovaLogic's C library, the last code of the image before
 * the C++ library.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../dfbhd/nlib.h"

/* The data of sysmgr.c (g_Sys.hWnd of the game). */
extern HWND g_hMainWnd;                                            /* 0x10fdfec, the main window */

/* memmgr.c */
void *mem_GetMemEx(int size, int align, int unused, char *name);  /* 0x48f480 */
void *mem_SysAlloc(int size, char *name);                          /* 0x48f710 */
void mem_SysFree(void *p);                                         /* 0x48f750 */

// 0x487e70
/* dfbhdmed.exe 0x490410: the order of a name and an entry (bsearch). */
int pff_CompareName(const void *name, const void *e)
{
    return strcmp((char *)name, ((PFFENTRY *)e)->name);
}

// 0x487ec0
/* dfbhdmed.exe 0x490630: the entry of a name (in capitals). */
PFFENTRY *pff_Find(char *name, PFF *pff)
{
    char buf[32];
    int n;
    PFFENTRY *e;

    strcpy(buf, name);
    _strupr(buf);
    n = strlen(buf);
    while (buf[n - 1] == ' ' && n > 0) {
        buf[n - 1] = 0;
        n--;
    }
    e = bsearch(buf, pff->entries, pff->hdr.count, sizeof(PFFENTRY), pff_CompareName);
    if (!e)
        pff->error = 1;
    return e;
}

// 0x487f60
/* dfbhdmed.exe 0x4906a0 */
int pff_Exists(char *name, PFF *pff)
{
    if (pff_Find(name, pff)) {
        pff->error = 0;
        return 1;
    }
    pff->error = 1;
    return 0;
}

void pff_Error(char *name, PFF *pff);

// 0x4880b0
/* dfbhdmed.exe 0x4906e0: opens a file of an archive. */
int pff_Open(char *name, PFF *pff)
{
    pff->cur = pff_Find(name, pff);
    if (!pff->cur) {
        pff_Error(name, pff);
        pff->error = 1;
        return 0;
    }
    file_Log(name, 1);
    g_File.handle = pff->handle;
    file_Seek(pff->cur->offset, 0);
    pff->pos = 0;
    pff->error = 0;
    return 1;
}

// 0x487fa0
/* dfbhdmed.exe 0x490760 */
int pff_Read(void *buf, int size, PFF *pff)
{
    int n;

    g_File.handle = pff->handle;
    n = file_Read(buf, size);
    pff->pos += n;
    return n;
}

// 0x487fd0
/* dfbhdmed.exe 0x490790: moves in the open file; the new position. */
int pff_Seek(int offset, int whence, PFF *pff)
{
    PFFENTRY *e;

    e = pff->cur;
    g_File.handle = pff->handle;
    if (whence == 0)
        offset += e->offset;
    else if (whence == 1)
        offset += e->offset + pff->pos;
    else if (whence == 2)
        offset += e->offset + e->size;
    pff->pos = offset - e->offset;
    file_Seek(offset, 0);
    pff->error = 0;
    return pff->pos;
}

// 0x488130
/* dfbhdmed.exe 0x490940: the size of a file of an archive, or -1. */
int pff_FileSize(char *name, PFF *pff)
{
    int r;

    if (!pff_Open(name, pff)) {
        pff->error = 1;
        return -1;
    }
    r = pff_Seek(0, 2, pff);
    pff->error = 0;
    return r;
}

// 0x488050
/* dfbhdmed.exe 0x490980: the box "Error reading" (if pff->showErrors is set). */
void pff_Error(char *name, PFF *pff)
{
    char msg[128];

    if (pff->showErrors) {
        sprintf(msg, "Error reading %s in PFF file %s.", name, pff->name);
        MessageBox(g_hMainWnd, msg, "pffmgr", 0);
    }
}
