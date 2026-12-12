/* file.c -- the files of the mission editor: one open file at a time, on
 * the disk or in a PFF archive (the main archive and 16 more). An earlier
 * version of the game's file.c: the "Ex" functions call the functions of
 * the disk (file_Open and the helpers below) and file_Error; the game has
 * them in place.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x48f8f0..0x4903c0); a C
 * object of the C library of the editor.
 */

#include <stdlib.h>
#include <string.h>
#include "../dfbhd/nlib.h"

/* The data of sysmgr.c (g_Sys.hWnd of the game). */
extern HWND g_5fe73c;                                              /* 0x5fe73c */

/* The error box of the editor. */
int Med_425af0(HWND hwnd, char *text, char *caption, int type);   /* 0x425af0 (e04) */

void *mem_GetMemEx(int size, int align, int unused, char *name);  /* 0x48f480, memmgr.c */

char *g_FileLog = "_filelog.txt";                                  /* 0x4b9d40 */
int g_FileLogNew = 1;                                              /* 0x4b9d44 */
LOADCALLBACK g_LoadCallback;                                       /* 0x5fd3e0 */
int g_MemDebug;                                                    /* 0x5fd3e4 */
FILESTATE g_File;                                                  /* 0x8c0a260 */
char g_FilePath[256];                                              /* 0x8c0a2d0 */

/* 0x48f8f0: adds the name of a loaded file to the log. */
void file_Log(char *name, int inPff)
{
    HFILE h;
    char buf[128];

    if (!g_MemDebug)
        return;
    if (g_FileLogNew) {
        g_FileLogNew = 0;
        DeleteFile(g_FileLog);
    }
    h = _lopen(g_FileLog, OF_WRITE | OF_SHARE_EXCLUSIVE);
    if (h == HFILE_ERROR) {
        h = _lcreat(g_FileLog, 0);
        if (h == HFILE_ERROR)
            return;
    }
    if (_llseek(h, 0, FILE_END) == HFILE_ERROR) {
        _lclose(h);
        return;
    }
    if (inPff)
        sprintf(buf, "PFF LOADED FILE: %s\n", name);
    else
        sprintf(buf, "LOADED FILE: %s\n", name);
    _hwrite(h, buf, strlen(buf));
    _lclose(h);
}

/* 0x48f9e0 */
void file_Init(void)
{
    memset(&g_File, 0, sizeof(g_File));
}

void file_Error(char *name, char *func);

/* 0x48fa00 */
HFILE file_Create(char *name)
{
    g_File.handle = _lcreat(name, 0);
    if (g_File.handle == HFILE_ERROR) {
        file_Error(name, "file_Create");
        g_File.error = 1;
        return HFILE_ERROR;
    }
    g_File.inPff = 0;
    g_File.inPffs = 0;
    g_File.error = 0;
    return g_File.handle;
}

/* 0x48fa60 */
int file_Exists(char *name)
{
    HFILE h = _lopen(name, OF_READ);

    if (h == HFILE_ERROR) {
        g_File.error = 1;
        return 0;
    }
    g_File.error = 0;
    _lclose(h);
    return 1;
}

/* 0x48faa0 */
HFILE file_Open(char *name)
{
    g_File.handle = _lopen(name, OF_READ);
    if (g_File.handle == HFILE_ERROR) {
        g_File.error = 1;
        return HFILE_ERROR;
    }
    file_Log(name, 0);
    g_File.inPff = 0;
    g_File.inPffs = 0;
    g_File.error = 0;
    return g_File.handle;
}

/* 0x48fb00 */
UINT file_Read(void *buf, UINT size)
{
    return _lread(g_File.handle, buf, size);
}

/* 0x48fb20 */
HFILE file_Close(void)
{
    return _lclose(g_File.handle);
}

/* 0x48fb30 */
LONG file_Seek(LONG offset, int whence)
{
    return _llseek(g_File.handle, offset, whence);
}

/* 0x48fb50 */
UINT file_Write(void *buf, UINT size)
{
    return _lwrite(g_File.handle, buf, size);
}

/* 0x48fb70: loads a file of the disk into a new block. */
void *file_LoadDisk(char *name)
{
    int size;
    void *p;

    if (file_Open(name) == HFILE_ERROR) {
        g_File.error = 1;
        return (void *)HFILE_ERROR;
    }
    size = file_Seek(0, FILE_END);
    file_Seek(0, FILE_BEGIN);
    p = mem_GetMemEx(size, 4, 0, "LOADED FILE");
    if (!p) {
        file_Close();
        g_File.error = 0;
        return 0;
    }
    file_Read(p, size);
    file_Close();
    g_File.size = size;
    g_File.error = 0;
    return p;
}

/* 0x48fc00: the size of a file of the disk. */
int file_SizeDisk(char *name)
{
    int size;

    if (file_Open(name) == HFILE_ERROR) {
        g_File.error = 1;
        return HFILE_ERROR;
    }
    size = file_Seek(0, FILE_END);
    file_Close();
    g_File.error = 0;
    return size;
}

/* 0x48fc50: loads a file of the disk into buf (only its size if buf is
 * 0). */
int file_RawLoadDisk(char *name, void *buf)
{
    int size;

    if (file_Open(name) == HFILE_ERROR) {
        g_File.error = 1;
        return HFILE_ERROR;
    }
    if (!buf) {
        size = file_Seek(0, FILE_END);
        file_Close();
        g_File.error = 0;
        return size;
    }
    size = file_Seek(0, FILE_END);
    file_Seek(0, FILE_BEGIN);
    file_Read(buf, size);
    file_Close();
    g_File.error = 0;
    return size;
}

/* 0x48fcd0: the name without its path (in g_FilePath). */
char *file_NoPath(char *name)
{
    char ext[256];

    _splitpath(name, 0, 0, g_FilePath, ext);
    _makepath(g_FilePath, 0, 0, g_FilePath, ext);
    return g_FilePath;
}

/* 0x48fd20: closes the open file if it is on the disk. */
int file_CloseEx(void)
{
    if (!g_File.inPffs && !g_File.inPff)
        return file_Close();
    return 0;
}

/* 0x48fd40 */
int file_ExistsEx(char *name)
{
    int r;
    int i;
    PFF **p;

    if (g_File.diskFirst || (!g_File.pff && !g_File.numPffs)) {
        r = file_Exists(name);
        if (!g_File.error)
            return r;
    }
    if (g_File.pff) {
        if (g_File.noPath)
            r = pff_Exists(file_NoPath(name), g_File.pff);
        else
            r = pff_Exists(name, g_File.pff);
        if (!g_File.pff->error)
            return r;
    }
    if (g_File.numPffs) {
        for (p = g_File.pffs, i = 0; i < 16; p++, i++) {
            if (*p) {
                if (g_File.noPath)
                    r = pff_Exists(file_NoPath(name), *p);
                else
                    r = pff_Exists(name, *p);
                if (!(*p)->error)
                    return r;
            }
        }
    }
    return r;
}

/* 0x48fe10 */
int file_OpenEx(char *name)
{
    int r;
    int i;
    PFF **p;

    if (g_File.diskFirst || (!g_File.pff && !g_File.numPffs)) {
        r = file_Open(name);
        if (!g_File.error) {
            g_File.inPff = 0;
            g_File.inPffs = 0;
            g_File.index = 0;
            g_File.slot = 0;
            return r;
        }
    }
    if (g_File.pff) {
        if (g_File.noPath)
            r = pff_Open(file_NoPath(name), g_File.pff);
        else
            r = pff_Open(name, g_File.pff);
        if (!g_File.pff->error) {
            g_File.inPff = 1;
            g_File.inPffs = 0;
            g_File.index = 0;
            g_File.slot = 0;
            return r;
        }
    }
    if (g_File.numPffs) {
        for (p = g_File.pffs, i = 0; i < 16; p++, i++) {
            if (*p) {
                if (g_File.noPath)
                    r = pff_Open(file_NoPath(name), *p);
                else
                    r = pff_Open(name, *p);
                if (!(*p)->error) {
                    g_File.index = i;
                    g_File.slot = p;
                    g_File.inPff = 0;
                    g_File.inPffs = 1;
                    return r;
                }
            }
        }
    }
    file_Error(name, "file_OpenEx");
    return HFILE_ERROR;
}

/* A trace of the file reads that only a debug build made: the dead branch
 * stays in the source size (the inline budget) and keeps the tails of the
 * calls apart, as in retail (the game's file.c has the same). */
void FileTrace(const void *p);
#define FILETRACE(p) { int filetrace = 0; if (filetrace) FileTrace(p); }

/* 0x48ff20 */
int file_ReadEx(void *buf, int size)
{
    if (g_File.inPffs)
        return pff_Read(buf, size, *g_File.slot);
    if (g_File.inPff)
        return pff_Read(buf, size, g_File.pff);
    return file_Read(buf, size);
    FILETRACE(buf);
}

/* 0x48ff80 */
int file_SeekEx(int offset, int whence)
{
    if (g_File.inPffs)
        return pff_Seek(offset, whence, *g_File.slot);
    if (g_File.inPff)
        return pff_Seek(offset, whence, g_File.pff);
    return file_Seek(offset, whence);
    FILETRACE(0);
}

/* 0x48ffe0 */
int file_FileSizeEx(char *name)
{
    int r;
    int i;
    PFF **p;

    if (g_File.diskFirst || (!g_File.pff && !g_File.numPffs)) {
        r = file_SizeDisk(name);
        if (!g_File.error)
            return r;
    }
    if (g_File.pff) {
        if (g_File.noPath)
            r = pff_FileSize(file_NoPath(name), g_File.pff);
        else
            r = pff_FileSize(name, g_File.pff);
        if (!g_File.pff->error)
            return r;
    }
    if (g_File.numPffs) {
        for (p = g_File.pffs, i = 0; i < 16; p++, i++) {
            if (*p) {
                if (g_File.noPath)
                    r = pff_FileSize(file_NoPath(name), *p);
                else
                    r = pff_FileSize(name, *p);
                if (!(*p)->error)
                    return r;
            }
        }
    }
    file_Error(name, "file_FileSizeEx");
    return -1;
}

/* 0x4900b0: loads the whole file into a block of the current heap. */
void *file_LoadFileEx(char *name)
{
    void *r;
    int i;
    PFF **p;

    if (g_File.diskFirst || (!g_File.pff && !g_File.numPffs)) {
        r = file_LoadDisk(name);
        if (!g_File.error) {
            if (g_LoadCallback)
                g_LoadCallback(name, 0, g_File.size, 1);
            return r;
        }
    }
    if (g_File.pff) {
        if (g_File.noPath)
            r = pff_LoadFile(file_NoPath(name), g_File.pff);
        else
            r = pff_LoadFile(name, g_File.pff);
        if (!g_File.pff->error) {
            if (g_LoadCallback)
                g_LoadCallback(name, g_File.pff->name, g_File.pff->size, 1);
            return r;
        }
    }
    if (g_File.numPffs) {
        for (p = g_File.pffs, i = 0; i < 16; p++, i++) {
            if (*p) {
                if (g_File.noPath)
                    r = pff_LoadFile(file_NoPath(name), *p);
                else
                    r = pff_LoadFile(name, *p);
                if (!(*p)->error) {
                    if (g_LoadCallback)
                        g_LoadCallback(name, (*p)->name, (*p)->size, 1);
                    return r;
                }
            }
        }
    }
    if (g_LoadCallback)
        g_LoadCallback(name, 0, 0, 0);
    file_Error(name, "file_LoadFileEx");
    return r;
}

/* 0x490210: loads the file into buf (only its size if buf is 0). */
int file_RawLoaderEx(char *name, void *buf)
{
    int r;
    int i;
    PFF **p;

    if (g_File.diskFirst || (!g_File.pff && !g_File.numPffs)) {
        r = file_RawLoadDisk(name, buf);
        if (!g_File.error)
            return r;
    }
    if (g_File.pff) {
        if (g_File.noPath)
            r = pff_RawLoader(file_NoPath(name), buf, g_File.pff);
        else
            r = pff_RawLoader(name, buf, g_File.pff);
        if (!g_File.pff->error)
            return r;
    }
    if (g_File.numPffs) {
        for (p = g_File.pffs, i = 0; i < 16; p++, i++) {
            if (*p) {
                if (g_File.noPath)
                    r = pff_RawLoader(file_NoPath(name), buf, *p);
                else
                    r = pff_RawLoader(name, buf, *p);
                if (!(*p)->error)
                    return r;
            }
        }
    }
    file_Error(name, "file_RawLoaderEx");
    return r;
}

/* 0x490300: the box "Cannot open file" (if g_File.showErrors is set). */
void file_Error(char *name, char *func)
{
    char buf[128];

    if (g_File.showErrors) {
        sprintf(buf, "Cannot open file %s", name);
        Med_425af0(g_5fe73c, buf, func, 0);
    }
}

/* 0x490350: counts the slots that have an archive. */
void file_CountPffs(void)
{
    PFF **p = g_File.pffs;
    int i;

    g_File.numPffs = 0;
    for (i = 16; i; i--, p++)
        if (*p)
            g_File.numPffs++;
}

/* 0x490380: the archive of slot i (0..15). */
void file_SetPff(int i, PFF *pff)
{
    if (i >= 0 && i <= 15) {
        g_File.pffs[i] = pff;
        file_CountPffs();
    }
}

/* 0x4903a0: removes all the archives of the slots. */
void file_ClearPffs(void)
{
    memset(g_File.pffs, 0, sizeof(g_File.pffs));
    g_File.numPffs = 0;
}
