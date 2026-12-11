/* pff.c -- the PFF archives of the mission editor ("PFF3"): a header, a
 * table of entries sorted by name, the files; a file with the flag 1 is
 * coded. An earlier version of the game's pff.c: pff_Load does not test
 * its parameter for NULL, the search, the sort, the decoding and the
 * error box are functions of their own, and there is no pff_RawLoadBlock.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x4903c0..0x4909e0); a C
 * object of the C library of the editor.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../dfbhd/nlib.h"

/* The data of sysmgr.c (g_Sys.hWnd of the game). */
extern HWND g_5fe73c;                                              /* 0x5fe73c */

/* memmgr.c */
void *mem_GetMemEx(int size, int align, int unused, char *name);  /* 0x48f480 */
void *mem_SysAlloc(int size, char *name);                          /* 0x48f710 */
void mem_SysFree(void *p);                                         /* 0x48f750 */

/* 0x4903c0: the order of two entries by their names (qsort). */
int pff_Compare(const void *a, const void *b)
{
    return strcmp(((PFFENTRY *)a)->name, ((PFFENTRY *)b)->name);
}

/* 0x490410: the order of a name and an entry (bsearch). */
int pff_CompareName(const void *name, const void *e)
{
    return strcmp((char *)name, ((PFFENTRY *)e)->name);
}

/* 0x490450: sorts the entries by their names in capitals. */
void pff_Sort(PFF *pff)
{
    unsigned int i;
    PFFENTRY *e;

    if (!pff)
        return;
    e = pff->entries;
    for (i = 0; i < pff->hdr.count; i++, e++)
        _strupr(e->name);
    qsort(pff->entries, pff->hdr.count, sizeof(PFFENTRY), pff_Compare);
}

/* 0x4904b0: opens an archive and reads its entries. */
PFF *pff_Load(char *name)
{
    PFF *pff;
    int size;
    unsigned int i;
    PFFENTRY *e;

    if (!file_Exists(name))
        return 0;
    pff = mem_SysAlloc(sizeof(PFF), "PFF STRUCT");
    memset(pff, 0, sizeof(PFF));
    strcpy(pff->name, name);
    pff->handle = file_Open(name);
    if (pff->handle == HFILE_ERROR) {
        mem_SysFree(pff);
        /* retail bug: a write to the freed block */
        pff->error = 1;
        return 0;
    }
    file_Read(&size, 4);
    file_Seek(0, 0);
    file_Read(&pff->hdr, size);
    pff->entries = mem_SysAlloc(pff->hdr.count * sizeof(PFFENTRY), "PFF ENTRIES");
    file_Seek(pff->hdr.offset, 0);
    e = pff->entries;
    for (i = 0; i < pff->hdr.count; e++, i++) {
        memset(e, 0, sizeof(PFFENTRY));
        file_Read(e, pff->hdr.entrySize);
    }
    pff->loaded = 1;
    pff->error = 0;
    pff_Sort(pff);
    return pff;
}

/* 0x4905f0: closes an archive. */
void pff_Free(PFF *pff)
{
    if (pff) {
        g_File.handle = pff->handle;
        file_Close();
        mem_SysFree(pff->entries);
        mem_SysFree(pff);
        /* retail bug: a write to the freed block */
        pff->error = 0;
    }
}

/* 0x490630: the entry of a name (in capitals). */
PFFENTRY *pff_Find(char *name, PFF *pff)
{
    char buf[32];
    PFFENTRY *e;

    strcpy(buf, name);
    _strupr(buf);
    e = bsearch(buf, pff->entries, pff->hdr.count, sizeof(PFFENTRY), pff_CompareName);
    if (!e)
        pff->error = 1;
    return e;
}

/* 0x4906a0 */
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

/* 0x4906e0: opens a file of an archive. */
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

/* 0x490760 */
int pff_Read(void *buf, int size, PFF *pff)
{
    int n;

    g_File.handle = pff->handle;
    n = file_Read(buf, size);
    pff->pos += n;
    return n;
}

/* 0x490790: moves in the open file; the new position. */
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

/* 0x490810: decodes len bytes (each byte XOR the low byte of a key that
 * turns left 7 bits). */
void pff_Decode(char *buf, int len)
{
    if (buf && len) {
        __asm {
            push esi
            mov ecx, len
            mov esi, buf
            mov ebx, 0x312a4ce
        next:
            rol ebx, 7
            xor [esi], bl
            inc esi
            dec ecx
            jne next
            pop esi
        }
    }
}

/* 0x490840: loads a file of an archive into a new block. */
void *pff_LoadFile(char *name, PFF *pff)
{
    int len;
    char *buf;

    if (!pff_Open(name, pff)) {
        pff->error = 1;
        return 0;
    }
    len = pff_Seek(0, 2, pff);
    pff_Seek(0, 0, pff);
    pff->size = len;
    g_File.size = len;
    buf = mem_GetMemEx(len, 4, 0, "PFF LOADED FILE");
    pff_Read(buf, len, pff);
    if (pff->cur->flags & 1)
        pff_Decode(buf, len);
    pff->error = 0;
    return buf;
}

/* near: retail pushes ebx and esi at the entry (ours after the test of
 * pff_Open); a copy of buf in a local and the success branch first do not
 * change it. */
/* 0x4908d0: reads a file of an archive into buf (0: only its size); its
 * size, or -1. */
int pff_RawLoader(char *name, void *buf, PFF *pff)
{
    PFFENTRY *e;

    if (pff_Open(name, pff)) {
        e = pff->cur;
        if (buf) {
            pff_Read(buf, e->size, pff);
            if (e->flags & 1)
                pff_Decode(buf, e->size);
        }
        pff->error = 0;
        return e->size;
    }
    pff->error = 1;
    return -1;
}

/* 0x490940: the size of a file of an archive, or -1. */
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

/* 0x490980: the box "Error reading" (if pff->showErrors is set). */
void pff_Error(char *name, PFF *pff)
{
    char msg[128];

    if (pff->showErrors) {
        sprintf(msg, "Error reading %s in PFF file %s.", name, pff->name);
        MessageBox(g_5fe73c, msg, "pffmgr", 0);
    }
}
