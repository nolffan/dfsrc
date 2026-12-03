/* file.c -- the files of the game: one open file at a time, on the disk
 * or in a PFF archive (the main archive and 16 more). The "Ex" functions
 * search the disk and the archives; a log of the loaded files
 * ("_filelog.txt") when the debug flag of memmgr.c is set.
 * Reconstructed for dfsrc from dfbhd.exe (0x563e90..0x565020); a C object
 * of NovaLogic's C library (dfbhdmed.exe has it too, at 0x48f8f0).
 */

#include <stdlib.h>
#include <string.h>
#include "nlib.h"


char *g_FileLog = "_filelog.txt";                                  /* 0x655be8 */
int g_FileLogNew = 1;                                              /* 0x655bec */
LOADCALLBACK g_LoadCallback = 0;
FILESTATE g_File;
char g_FilePath[256];

/* The name without its path, in g_FilePath. */
#define NOPATH(name) (_splitpath(name, 0, 0, g_FilePath, ext), \
                      _makepath(g_FilePath, 0, 0, g_FilePath, ext), g_FilePath)

/* Adds the name of a loaded file to the log (the body of file_Log, which
 * file_Open and file_OpenEx have in place). */
#define LOGFILE(name, inPff, buf) { \
    HFILE h; \
    if (g_MemDebug) { \
        if (g_FileLogNew) { \
            g_FileLogNew = 0; \
            DeleteFile(g_FileLog); \
        } \
        h = _lopen(g_FileLog, OF_WRITE | OF_SHARE_EXCLUSIVE); \
        if (h != HFILE_ERROR || (h = _lcreat(g_FileLog, 0)) != HFILE_ERROR) { \
            if (_llseek(h, 0, FILE_END) != HFILE_ERROR) { \
                if (inPff) \
                    sprintf(buf, "PFF LOADED FILE: %s\n", name); \
                else \
                    sprintf(buf, "LOADED FILE: %s\n", name); \
                _hwrite(h, buf, strlen(buf)); \
            } \
            _lclose(h); \
        } \
    } \
}

/* The disk part of the "Ex" functions: opens the file (as file_Open,
 * with the call of file_Log). */
static __inline HFILE OpenDisk(char *name)
{
    g_File.handle = _lopen(name, OF_READ);
    if (g_File.handle != HFILE_ERROR) {
        file_Log(name, 0);
        g_File.inPff = 0;
        g_File.inPffs = 0;
        g_File.error = 0;
    }
    return g_File.handle;
}

/* 0x563e90: adds the name of a loaded file to the log. */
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

/* 0x563f80 */
void file_Init(void)
{
    memset(&g_File, 0, sizeof(g_File));
}

/* 0x563fa0: search the disk before the archives (gives the old state). */
int file_SetDiskFirst(int on)
{
    int old = g_File.diskFirst;

    g_File.diskFirst = on;
    return old;
}

/* 0x563fb0 */
HFILE file_Create(char *name)
{
    char buf[128];

    g_File.handle = _lcreat(name, 0);
    if (g_File.handle == HFILE_ERROR) {
        if (g_File.showErrors) {
            sprintf(buf, "Cannot open file %s", name);
            ErrorBox(g_hWnd, buf, "file_Create", 0);
        }
        g_File.error = 1;
        return HFILE_ERROR;
    }
    g_File.inPff = 0;
    g_File.inPffs = 0;
    g_File.error = 0;
    return g_File.handle;
}

/* 0x564040 */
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

/* 0x564080 */
HFILE file_Open(char *name)
{
    char buf[128];

    g_File.handle = _lopen(name, OF_READ);
    if (g_File.handle == HFILE_ERROR) {
        g_File.error = 1;
        return HFILE_ERROR;
    }
    LOGFILE(name, 0, buf);
    g_File.inPff = 0;
    g_File.inPffs = 0;
    g_File.error = 0;
    return g_File.handle;
}

/* 0x564170 */
UINT file_Read(void *buf, UINT size)
{
    return _lread(g_File.handle, buf, size);
}

/* 0x564190 */
HFILE file_Close(void)
{
    return _lclose(g_File.handle);
}

/* 0x5641a0 */
LONG file_Seek(LONG offset, int whence)
{
    return _llseek(g_File.handle, offset, whence);
}

/* 0x5641c0 */
UINT file_Write(void *buf, UINT size)
{
    return _lwrite(g_File.handle, buf, size);
}

/* 0x5641e0: closes the open file if it is on the disk. */
int file_CloseEx(void)
{
    if (!g_File.inPffs && !g_File.inPff)
        return file_Close();
    return 0;
}

/* 0x564200 */
int file_ExistsEx(char *name)
{
    int r;
    HFILE h;
    char ext[256];
    int i;
    PFF **p;

    if (g_File.diskFirst || (!g_File.pff && !g_File.numPffs)) {
        h = _lopen(name, OF_READ);
        if (h == HFILE_ERROR) {
            g_File.error = 1;
            r = 0;
        } else {
            g_File.error = 0;
            _lclose(h);
            r = 1;
        }
        if (!g_File.error)
            return r;
    }
    if (g_File.pff) {
        if (g_File.noPath)
            r = pff_Exists(NOPATH(name), g_File.pff);
        else
            r = pff_Exists(name, g_File.pff);
        if (!g_File.pff->error)
            return r;
    }
    if (g_File.numPffs) {
        for (p = g_File.pffs, i = 0; i < 16; p++, i++) {
            if (*p) {
                if (g_File.noPath)
                    r = pff_Exists(NOPATH(name), *p);
                else
                    r = pff_Exists(name, *p);
                if (!(*p)->error)
                    return r;
            }
        }
    }
    return r;
}

/* 0x564380 */
int file_OpenEx(char *name)
{
    int r;
    char ext[256];
    int i;
    PFF **p;

    if (g_File.diskFirst || (!g_File.pff && !g_File.numPffs)) {
        g_File.handle = _lopen(name, OF_READ);
        if (g_File.handle == HFILE_ERROR)
            g_File.error = 1;
        else {
            LOGFILE(name, 0, ext);
            g_File.error = 0;
            g_File.inPff = 0;
            g_File.inPffs = 0;
            g_File.index = 0;
            g_File.slot = 0;
        }
        if (!g_File.error)
            return g_File.handle;
    }
    if (g_File.pff) {
        if (g_File.noPath)
            r = pff_Open(NOPATH(name), g_File.pff);
        else
            r = pff_Open(name, g_File.pff);
        if (!g_File.pff->error) {
            g_File.inPffs = 0;
            g_File.index = 0;
            g_File.slot = 0;
            g_File.inPff = 1;
            return r;
        }
    }
    if (g_File.numPffs) {
        for (p = g_File.pffs, i = 0; i < 16; p++, i++) {
            if (*p) {
                if (g_File.noPath)
                    r = pff_Open(NOPATH(name), *p);
                else
                    r = pff_Open(name, *p);
                if (!(*p)->error) {
                    g_File.slot = p;
                    g_File.inPff = 0;
                    g_File.index = i;
                    g_File.inPffs = 1;
                    return r;
                }
            }
        }
    }
    if (g_File.showErrors) {
        sprintf(ext, "Cannot open file %s", name);
        ErrorBox(g_hWnd, ext, "file_OpenEx", 0);
    }
    return HFILE_ERROR;
}

/* near: retail has the two calls of pff_Read apart; our compiler joins
 * their tails (perhaps two functions of pff.c that the link folded). */
/* A trace of the file reads that only a debug build made: the dead branch
 * stays in the source size (the inline budget) and gives retail's code (the
 * permuter farm found it). */
void FileTrace(const void *p);
#define FILETRACE(p) { int filetrace = 0; if (filetrace) FileTrace(p); }

/* 0x564610 */
int file_ReadEx(void *buf, int size)
{
    if (g_File.inPffs)
        return pff_Read(buf, size, *g_File.slot);
    if (g_File.inPff)
        return pff_Read(buf, size, g_File.pff);
    return _lread(g_File.handle, buf, size);
    FILETRACE(buf);
}

/* near: as file_ReadEx (pff_Seek). */
/* 0x564670 */
int file_SeekEx(int offset, int whence)
{
    if (g_File.inPffs)
        return pff_Seek(offset, whence, *g_File.slot);
    if (g_File.inPff)
        return pff_Seek(offset, whence, g_File.pff);
    return _llseek(g_File.handle, offset, whence);
}

/* 0x5646d0 */
int file_FileSizeEx(char *name)
{
    int r;
    char ext[256];
    int i;
    PFF **p;

    if (g_File.diskFirst || (!g_File.pff && !g_File.numPffs)) {
        if (OpenDisk(name) == HFILE_ERROR)
            g_File.error = 1;
        else {
            r = _llseek(g_File.handle, 0, FILE_END);
            file_Close();
            g_File.error = 0;
        }
        if (!g_File.error)
            return r;
    }
    if (g_File.pff) {
        if (g_File.noPath)
            r = pff_FileSize(NOPATH(name), g_File.pff);
        else
            r = pff_FileSize(name, g_File.pff);
        if (!g_File.pff->error)
            return r;
    }
    if (g_File.numPffs) {
        for (p = g_File.pffs, i = 0; i < 16; p++, i++) {
            if (*p) {
                if (g_File.noPath)
                    r = pff_FileSize(NOPATH(name), *p);
                else
                    r = pff_FileSize(name, *p);
                if (!(*p)->error)
                    return r;
            }
        }
    }
    if (g_File.showErrors) {
        sprintf(ext, "Cannot open file %s", name);
        ErrorBox(g_hWnd, ext, "file_FileSizeEx", 0);
    }
    return -1;
}

/* near: name and r change registers (ebx and edi). */
/* 0x564890: loads the whole file into a block of the current heap. */
void *file_LoadFileEx(char *name)
{
    void *r;
    char ext[256];
    int i;
    PFF **p;
    int size;

    if (g_File.diskFirst || (!g_File.pff && !g_File.numPffs)) {
        if (OpenDisk(name) == HFILE_ERROR) {
            r = (void *)-1;
            g_File.error = 1;
        } else {
            size = _llseek(g_File.handle, 0, FILE_END);
            _llseek(g_File.handle, 0, FILE_BEGIN);
            r = fmem_AllocNamed(size, 4, 0, "LOADED FILE");
            if (!r) {
                file_Close();
                g_File.error = 0;
                r = 0;
            } else {
                _lread(g_File.handle, r, size);
                file_Close();
                g_File.size = size;
                g_File.error = 0;
            }
        }
        if (!g_File.error) {
            if (g_LoadCallback)
                g_LoadCallback(name, 0, g_File.size, 1);
            return r;
        }
    }
    if (g_File.pff) {
        if (g_File.noPath)
            r = pff_LoadFile(NOPATH(name), g_File.pff);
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
                    r = pff_LoadFile(NOPATH(name), *p);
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
    if (g_File.showErrors) {
        sprintf(ext, "Cannot open file %s", name);
        ErrorBox(g_hWnd, ext, "file_LoadFileEx", 0);
    }
    return r;
}

/* 0x564b30: loads the file into buf (only its size if buf is 0). */
int file_RawLoaderEx(char *name, void *buf)
{
    int r;
    char ext[256];
    int i;
    PFF **p;

    if (g_File.diskFirst || (!g_File.pff && !g_File.numPffs)) {
        if (OpenDisk(name) == HFILE_ERROR) {
            r = -1;
            g_File.error = 1;
        } else {
            if (!buf)
                r = _llseek(g_File.handle, 0, FILE_END);
            else {
                r = _llseek(g_File.handle, 0, FILE_END);
                _llseek(g_File.handle, 0, FILE_BEGIN);
                _lread(g_File.handle, buf, r);
            }
            file_Close();
            g_File.error = 0;
        }
        if (!g_File.error) {
            return r;
        }
    }
    if (g_File.pff) {
        if (g_File.noPath)
            r = pff_RawLoader(NOPATH(name), buf, g_File.pff);
        else
            r = pff_RawLoader(name, buf, g_File.pff);
        if (!g_File.pff->error)
            return r;
    }
    if (g_File.numPffs) {
        for (p = g_File.pffs, i = 0; i < 16; p++, i++) {
            if (*p) {
                if (g_File.noPath)
                    r = pff_RawLoader(NOPATH(name), buf, *p);
                else
                    r = pff_RawLoader(name, buf, *p);
                if (!(*p)->error)
                    return r;
            }
        }
    }
    if (g_File.showErrors) {
        sprintf(ext, "Cannot open file %s", name);
        ErrorBox(g_hWnd, ext, "file_RawLoaderEx", 0);
    }
    return r;
}

/* 0x564d60: loads size bytes from offset of the file into buf. */
int file_RawLoadBlockEx(char *name, void *buf, int offset, int size)
{
    int r;
    char ext[256];
    int i;
    PFF **p;

    if (g_File.diskFirst || (!g_File.pff && !g_File.numPffs)) {
        if (OpenDisk(name) == HFILE_ERROR) {
            r = -1;
            g_File.error = 1;
        } else {
            _llseek(g_File.handle, offset, FILE_BEGIN);
            r = _lread(g_File.handle, buf, size);
            file_Close();
            g_File.error = 0;
        }
        if (!g_File.error) {
            return r;
        }
    }
    if (g_File.pff) {
        if (g_File.noPath)
            r = pff_RawLoadBlock(NOPATH(name), buf, offset, size, g_File.pff);
        else
            r = pff_RawLoadBlock(name, buf, offset, size, g_File.pff);
        if (!g_File.pff->error)
            return r;
    }
    if (g_File.numPffs) {
        for (p = g_File.pffs, i = 0; i < 16; p++, i++) {
            if (*p) {
                if (g_File.noPath)
                    r = pff_RawLoadBlock(NOPATH(name), buf, offset, size, *p);
                else
                    r = pff_RawLoadBlock(name, buf, offset, size, *p);
                if (!(*p)->error)
                    return r;
            }
        }
    }
    if (g_File.showErrors) {
        sprintf(ext, "Cannot open file %s", name);
        ErrorBox(g_hWnd, ext, "file_RawLoadBlockEx", 0);
    }
    return r;
}

/* 0x564fc0: the archive of slot i (0..15), and the count of the slots
 * that have one. */
void file_SetPff(int i, PFF *pff)
{
    PFF **p;

    if (i >= 0 && i <= 15) {
        g_File.pffs[i] = pff;
        p = g_File.pffs;
        g_File.numPffs = 0;
        for (i = 0; i < 16; i++, p++)
            if (*p)
                g_File.numPffs++;
    }
}

/* 0x565000 */
PFF *file_GetPff(int i)
{
    if (i < 0)
        return 0;
    if (i > 15)
        return 0;
    return g_File.pffs[i];
}
