/* pff.c -- the PFF archives ("PFF3"): a header, a table of entries sorted
 * by name, the files; a file with the flag 1 is coded (each byte XOR the
 * low byte of a key that turns left 7 bits). The file functions of file.c
 * read through them.
 * Reconstructed for dfsrc from dfbhd.exe (0x56c8e0..0x56d4c0); a C object
 * of NovaLogic's C library.
 */

#include "dfint.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nlib.h"

/* 0x56c8e0: the order of two entries by their names (qsort). */
int pff_Compare(const void *a, const void *b)
{
    return strcmp(((PFFENTRY *)a)->name, ((PFFENTRY *)b)->name);
}

/* 0x56c930: the order of a name and an entry (bsearch). */
int pff_CompareName(const void *name, const void *e)
{
    return strcmp((char *)name, ((PFFENTRY *)e)->name);
}

/* Sorts the entries by their names in capitals. */
static __inline void pff_Sort(PFF *pff)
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

/* 0x56c970: opens an archive and reads its entries. */
PFF *pff_Load(char *name)
{
    PFF *pff;
    int size;
    unsigned int i;
    PFFENTRY *e;

    if (!file_Exists(name))
        return 0;
    pff = fmem_SysAlloc(sizeof(PFF), "PFF STRUCT");
    memset(pff, 0, sizeof(PFF));
    strcpy(pff->name, name);
    pff->handle = file_Open(name);
    if (pff->handle == HFILE_ERROR) {
        fmem_SysFree(pff);
#ifndef DFSRC_MODERN
        /* retail bug: a write to the freed block */
        pff->error = 1;
#endif
        return 0;
    }
    file_Read(&size, 4);
    file_Seek(0, 0);
#ifdef DFSRC_MODERN
    /* retail reads the header and each entry with the sizes that the file
     * gives, into a header of 0x14 bytes and entries of 0x24 bytes
     * (RETAIL_BUGS.md). The modern build reads at most these sizes, and
     * skips the rest. */
    if (size < 0 || size > (int)sizeof(PFFHEADER))
        size = sizeof(PFFHEADER);
    file_Read(&pff->hdr, size);
    if (pff->hdr.count > 0x100000 || pff->hdr.entrySize < 0) {
        file_Close();
        fmem_SysFree(pff);
        return 0;
    }
    pff->entries = fmem_SysAlloc(pff->hdr.count * sizeof(PFFENTRY), "PFF ENTRIES");
    if (!pff->entries && pff->hdr.count) {
        file_Close();
        fmem_SysFree(pff);
        return 0;
    }
    file_Seek(pff->hdr.offset, 0);
    e = pff->entries;
    for (i = 0; i < pff->hdr.count; e++, i++) {
        memset(e, 0, sizeof(PFFENTRY));
        if (pff->hdr.entrySize > (int)sizeof(PFFENTRY)) {
            file_Read(e, sizeof(PFFENTRY));
            file_Seek(pff->hdr.entrySize - sizeof(PFFENTRY), 1);
        } else
            file_Read(e, pff->hdr.entrySize);
    }
#else
    file_Read(&pff->hdr, size);
    pff->entries = fmem_SysAlloc(pff->hdr.count * sizeof(PFFENTRY), "PFF ENTRIES");
    file_Seek(pff->hdr.offset, 0);
    e = pff->entries;
    for (i = 0; i < pff->hdr.count; e++, i++) {
        memset(e, 0, sizeof(PFFENTRY));
        file_Read(e, pff->hdr.entrySize);
    }
#endif
    pff->loaded = 1;
    pff->error = 0;
    pff_Sort(pff);
    return pff;
}

/* 0x56caf0: closes an archive. */
void pff_Free(PFF *pff)
{
    if (pff) {
        g_File.handle = pff->handle;
        file_Close();
        fmem_SysFree(pff->entries);
        fmem_SysFree(pff);
#ifndef DFSRC_MODERN
        /* retail bug: a write to the freed block */
        pff->error = 0;
#endif
    }
}

/* The entry of a name (in capitals, without the spaces at its end). */
static PFFENTRY *pff_Find(char *name, PFF *pff)
{
    char buf[32];
    int n;
    PFFENTRY *e;

#ifdef DFSRC_MODERN
    /* a name has at most 16 characters: a longer one is not in the
     * archive (retail copies it into the 32 bytes without a limit) */
    if (strlen(name) >= sizeof(buf)) {
        pff->error = 1;
        return 0;
    }
#endif
    strcpy(buf, name);
    _strupr(buf);
    n = strlen(buf);
    while (buf[n - 1] == ' ' && n > 0) {
        buf[n - 1] = 0;
        n--;
    }
    e = bsearch(buf, pff->entries, pff->hdr.count, sizeof(PFFENTRY), pff_CompareName);
    if (!e) {
        pff->error = 1;
        return 0;
    }
    return e;
}

/* near: retail keeps the two stores of the error flag (that of pff_Find
 * and its own). */
/* 0x56cb30 */
int pff_Exists(char *name, PFF *pff)
{
    if (pff_Find(name, pff)) {
        pff->error = 0;
        return 1;
    }
    pff->error = 1;
    return 0;
}

/* 0x56cbf0: opens a file of an archive. */
int pff_Open(char *name, PFF *pff)
{
    char msg[128];

    pff->cur = pff_Find(name, pff);
    if (!pff->cur) {
        if (pff->showErrors) {
            sprintf(msg, "Error reading %s in PFF file %s.", name, pff->name);
            MessageBox(g_hWnd, msg, "pffmgr", 0);
        }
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

/* 0x56cd30 */
int pff_Read(void *buf, int size, PFF *pff)
{
    int n;

    g_File.handle = pff->handle;
    n = file_Read(buf, size);
    pff->pos += n;
    return n;
}

/* 0x56cd60: moves in the open file; the new position. */
int pff_Seek(DFINT offset, int whence, PFF *pff)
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

/* 0x56cde0: loads a file of an archive into a new block. */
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
    buf = fmem_AllocNamed(len, 4, 0, "PFF LOADED FILE");
    pff_Read(buf, len, pff);
    if ((pff->cur->flags & 1) && buf && len) {
#ifdef DFSRC_NOASM
        {
            unsigned int k = 0x312a4ce;
            int i;

            for (i = 0; i < len; i++) {
                k = dfsrc_rol(k, 7);
                ((char *)buf)[i] ^= (char)k;
            }
        }
#else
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
#endif
    }
    pff->error = 0;
    return buf;
}

/* 0x56cff0: reads a file of an archive into buf (0: only its size); its
 * size, or -1. */
int pff_RawLoader(char *name, void *buf, PFF *pff)
{
    PFFENTRY *e;
    int len;

    if (!pff_Open(name, pff)) {
        pff->error = 1;
        return -1;
    }
    e = pff->cur;
    if (buf) {
        pff_Read(buf, e->size, pff);
        if ((e->flags & 1) && (len = e->size) != 0) {
#ifdef DFSRC_NOASM
            {
                unsigned int k = 0x312a4ce;
                int i;

                for (i = 0; i < len; i++) {
                    k = dfsrc_rol(k, 7);
                    ((char *)buf)[i] ^= (char)k;
                }
            }
#else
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
#endif
        }
    }
    pff->error = 0;
    return e->size;
}

/* 0x56d190: reads size bytes from offset of a file of an archive; size,
 * or -1. */
int pff_RawLoadBlock(char *name, void *buf, int offset, int size, PFF *pff)
{
    if (!pff_Open(name, pff)) {
        pff->error = 1;
        return -1;
    }
    pff_Seek(offset, 1, pff);
    pff->error = 0;
    pff_Read(buf, size, pff);
    pff->error = 0;
    return size;
}

/* 0x56d340: the size of a file of an archive, or -1. */
int pff_FileSize(char *name, PFF *pff)
{
    if (!pff_Open(name, pff)) {
        pff->error = 1;
        return -1;
    }
    return pff_Seek(0, 2, pff);
}
