/*
 * medmem.c: the memory blocks of the editor (range e08, 0x4364b0..0x436680).
 * Each block has a header of 0x1c bytes in front of the data and a copy
 * of its name after the data. The blocks are in a list, so that the
 * editor can count them.
 */
#include <windows.h>
#include <string.h>

/* The header of a block (0x1c bytes). */
typedef struct MedMem {
    HGLOBAL h;                  /* 0x0 */
    int size;                   /* 0x4: the size of the data */
    int serial;                 /* 0x8 */
    char *name;                 /* 0xc */
    int x10;                    /* 0x10 */
    struct MedMem *prev;        /* 0x14 */
    struct MedMem *next;        /* 0x18 */
} MedMem;

MedMem *g_568688;               /* 0x568688: the first block */
MedMem *g_56868c;               /* 0x56868c: the last block */
int g_568690;                   /* 0x568690: the number of blocks */
int g_568694;                   /* 0x568694: the bytes in the blocks */
int g_568698;                   /* 0x568698: the serial of the next block */

/* 0x4364b0: get a block of size bytes, set to zero. */
void *med_4364b0(char *name, int size)
{
    HGLOBAL h;
    MedMem *p;
    char *nm;
    char *data;
    int total;

    if (size <= 0)
        return 0;
    total = size + sizeof(MedMem);
    if (name)
        total += strlen(name) + 1;
    else
        total++;
    h = GlobalAlloc(0, total);
    if (!h)
        return h;
    if (GlobalSize(h) < (DWORD)total) {
        GlobalFree(h);
        return 0;
    }
    p = (MedMem *)GlobalLock(h);
    if (!p) {
        GlobalFree(h);
        return 0;
    }
    nm = (char *)p + sizeof(MedMem) + size;
    p->h = h;
    p->name = nm;
    if (name)
        strcpy(nm, name);
    else
        *nm = 0;
    p->size = size;
    p->serial = g_568698;
    p->x10 = 0;
    p->prev = g_56868c;
    p->next = 0;
    if (p->prev)
        p->prev->next = p;
    else
        g_568688 = p;
    if (p->next)
        p->next->prev = p;
    else
        g_56868c = p;
    g_568690++;
    g_568694 += size;
    g_568698++;
    data = (char *)p + sizeof(MedMem);
    if (data)
        memset(data, 0, size);
    return data;
}

/* 0x4365f0: release a block of med_4364b0. */
void med_4365f0(void *data)
{
    MedMem *p;
    HGLOBAL h;

    if (!data)
        return;
    p = (MedMem *)data - 1;
    h = p->h;
    if (p->size > 0)
        memset(data, 0xdd, p->size);
    if (p->prev)
        p->prev->next = p->next;
    else
        g_568688 = p->next;
    if (p->next)
        p->next->prev = p->prev;
    else
        g_56868c = p->prev;
    g_568690--;
    g_568694 -= p->size;
    if (!GlobalUnlock(h))
        GlobalFree(h);
}
