/* file.c -- the files of the object editor: one open file at a time, on
 * the disk or in a PFF archive (the main archive and 16 more). A version
 * between those of the mission editor (src/dfbhdmed/file.c) and of the
 * game (src/dfbhd/file.c): file_ExistsEx calls file_NoPath for the main
 * archive and has its body in place for the other archives, and file_OpenEx
 * and file_FileSizeEx show no error box.
 * Reconstructed for dfsrc from df4oed.exe (0x486d20..0x487440); a C object
 * of NovaLogic's C library, after fastmem.c.
 */

#include <stdlib.h>
#include <string.h>
#include "../dfbhd/nlib.h"

char *g_FileLog = "_filelog.txt";
int g_FileLogNew = 1;
LOADCALLBACK g_LoadCallback;
int g_MemDebug;
FILESTATE g_File;                                                  /* 0x2555460 */
char g_FilePath[256];                                              /* 0x25554d0 */

/* The name without its path, in g_FilePath (file_NoPath in place). */
#define NOPATH(name) (_splitpath(name, 0, 0, g_FilePath, ext), \
                      _makepath(g_FilePath, 0, 0, g_FilePath, ext), g_FilePath)

// 0x486d20
/* dfbhdmed.exe 0x48f8f0: adds the name of a loaded file to the log. */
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

// 0x486e00
/* dfbhdmed.exe 0x48f9e0 */
void file_Init(void)
{
    memset(&g_File, 0, sizeof(g_File));
}

void file_Error(char *name, char *func);

// 0x486e20
/* dfbhdmed.exe 0x48fa60 */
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

// 0x486e60
/* dfbhdmed.exe 0x48faa0 */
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

// 0x486ec0
/* dfbhdmed.exe 0x48fb00 */
UINT file_Read(void *buf, UINT size)
{
    return _lread(g_File.handle, buf, size);
}

/* dfbhdmed.exe 0x48fb20. The object editor has no copy of its own: each
 * caller has it in place. */
static __inline HFILE file_Close(void)
{
    return _lclose(g_File.handle);
}

// 0x486ee0
/* dfbhdmed.exe 0x48fb30 */
LONG file_Seek(LONG offset, int whence)
{
    return _llseek(g_File.handle, offset, whence);
}

// 0x486f00
/* dfbhdmed.exe 0x48fc00: the size of a file of the disk. */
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

// 0x486f50
/* dfbhdmed.exe 0x48fcd0: the name without its path (in g_FilePath). */
char *file_NoPath(char *name)
{
    char ext[256];

    _splitpath(name, 0, 0, g_FilePath, ext);
    _makepath(g_FilePath, 0, 0, g_FilePath, ext);
    return g_FilePath;
}

// 0x486fa0
/* near: retail puts the "return 0" after the first test (block order). */
/* dfbhdmed.exe 0x48fd20: closes the open file if it is on the disk. */
int file_CloseEx(void)
{
    if (!g_File.inPffs && !g_File.inPff)
        return file_Close();
    return 0;
}

// 0x486fd0
/* dfbhdmed.exe 0x48fd40 */
int file_ExistsEx(char *name)
{
    int r;
    char ext[256];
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

// 0x4871e0
/* dfbhdmed.exe 0x48fe10 */
int file_OpenEx(char *name)
{
    int r;
    char ext[256];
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
    return HFILE_ERROR;
}

/* A trace of the file reads that only a debug build made: the dead branch
 * stays in the source size (the inline budget) and keeps the tails of the
 * calls apart, as in retail (the game's file.c has the same). */
void FileTrace(const void *p);
#define FILETRACE(p) { int filetrace = 0; if (filetrace) FileTrace(p); }

// 0x487120
/* dfbhdmed.exe 0x48ff20 */
int file_ReadEx(void *buf, int size)
{
    if (g_File.inPffs)
        return pff_Read(buf, size, *g_File.slot);
    if (g_File.inPff)
        return pff_Read(buf, size, g_File.pff);
    return _lread(g_File.handle, buf, size);
    FILETRACE(buf);
}

// 0x487180
/* dfbhdmed.exe 0x48ff80 */
int file_SeekEx(int offset, int whence)
{
    if (g_File.inPffs)
        return pff_Seek(offset, whence, *g_File.slot);
    if (g_File.inPff)
        return pff_Seek(offset, whence, g_File.pff);
    return _llseek(g_File.handle, offset, whence);
    FILETRACE(0);
}

// 0x487330
/* dfbhdmed.exe 0x48ffe0 */
int file_FileSizeEx(char *name)
{
    int r;
    char ext[256];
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
                    r = pff_FileSize(NOPATH(name), *p);
                else
                    r = pff_FileSize(name, *p);
                if (!(*p)->error)
                    return r;
            }
        }
    }
    return -1;
}
