/* nlib.h -- NovaLogic's C library of the game (0x5637f0..0x578440): the
 * memory heaps, the files and the PFF archives, the text and the config
 * files, the input, the window and WinMain, the audio, the PCX images,
 * DirectSound, the menu primitives and the token parser.
 * These are C objects; the C++ files of the game include this header too.
 */

#ifndef NLIB_H
#define NLIB_H

#include <stdio.h>
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The header of a block of a heap (32 bytes, before the memory that it
 * gives). */
typedef struct MEMBLOCK {
    struct HEAP *heap;                  /* +0x00 */
    int unknown04;
    int unknown08;
    struct MEMBLOCK *prev;              /* +0x0c */
    struct MEMBLOCK *next;              /* +0x10 */
    unsigned int size;                  /* +0x14 */
    char *name;                         /* +0x18, 0 if the block is free */
    int id;                             /* +0x1c */
} MEMBLOCK;

/* A heap of memmap.c (0x7c bytes): one block of virtual memory. */
typedef struct HEAP {
    char *base;                         /* +0x00 */
    unsigned int size;                  /* +0x04 */
    int align;                          /* +0x08 */
    MEMBLOCK *first;                    /* +0x0c */
    int unknown10[10];
    char name[32];                      /* +0x38 */
    int unknown58[8];
    int unknown78;
} HEAP;

/* memmap.c */
int mm_Init(HEAP *heap, int size, int align, char *name);          /* 0x56e4b0 */
void mm_FreeHeap(HEAP *heap);                                      /* 0x56e610 */
void mm_Dump(HEAP *heap, char *name, int full, char *prefix);      /* 0x56e680 */
void *mm_Alloc(HEAP *heap, int size, char *name, int align);           /* 0x56ee90 */
void mm_Free(void *p);                                             /* 0x56ef20 */
void *mm_Realloc(void *p, int size);                               /* 0x56ef80 */
void mm_SetId(void *p, int id);                                    /* 0x56f150 */
void mm_SetName(void *p, char *name);                              /* 0x56f160 */

/* fastmem.c */
extern int g_MemSize;                                              /* 0xf654f0 */
extern int g_TempMemSize;                                          /* 0xf654f4 */
extern int g_SysMemSize;                                           /* 0xf654f8 */
extern HEAP *g_CurHeap;                                            /* 0x655a7c */
extern HEAP g_SysHeap;                                             /* 0xf65700 */
extern HEAP g_TempHeap;                                            /* 0xf65780 */
extern HEAP g_MainHeap;                                            /* 0xf65800 */
int fmem_Init(void);                                               /* 0x5637f0 */
void fmem_InitTemp(void);                                          /* 0x563820 */
void fmem_InitSys(void);                                           /* 0x563860 */
void *fmem_AllocNamed(int size, int unused1, int unused2, char *name);        /* 0x5638a0 */
void *fmem_Alloc(int size);                                        /* 0x5638f0 */
void *fmem_AllocAlign(int size, int unused1, int unused2, char *name, int align); /* 0x563930 */
void *fmem_TempAlloc(int size);                                    /* 0x563980 */
void fmem_TempFree(void *p);                                       /* 0x5639f0 */
void *fmem_Free(void *p);                                          /* 0x563a20 */
void fmem_SetId(void *p, int id);                                  /* 0x563a40 */
void *fmem_Realloc(void *p, int size);                             /* 0x563a60 */
void *fmem_SysAlloc(int size, char *name);                             /* 0x563a80 */
void fmem_SysFree(void *p);                                        /* 0x563af0 */
void fmem_SetName(void *p, char *name);                            /* 0x563b20 */
void fmem_Stats(int *count, unsigned int *used, unsigned int *wasted);     /* 0x563b40 */

/* memmgr.c */
extern HWND g_hWnd;                                                /* 0xf654fc */
void mem_DumpStats(FILE *f);                                       /* 0x563ba0 */
void mem_DumpMain(char *name);                                     /* 0x563d10 */
void mem_DumpStatsToFile(char *file);                              /* 0x563d40 */
int mem_InitHeap(HEAP *heap, int align, int size);                 /* 0x563de0 */
void mem_FreeHeap(HEAP *heap);                                     /* 0x563e00 */
void *mem_HeapAlloc(HEAP *heap, int size, int unused1, int unused2, char *name); /* 0x563e10 */
void *mem_HeapFree(HEAP *heap, void *p);                           /* 0x563e50 */
void *mem_HeapRealloc(HEAP *heap, void *p, int size);              /* 0x563e60 */
extern int g_MemDebug;                                             /* 0xe93708 */
void mem_SetDebug(int on);                                         /* 0x563e80 */

/* The game (main.cpp): a message box. */
int ErrorBox(HWND hwnd, char *text, char *caption, int type);      /* 0x46a760 */

/* pff.c: a PFF archive (only the fields that file.c uses). */
typedef struct PFF {
    int unknown00;
    char name[0xac];                    /* +0x04 */
    int size;                           /* +0xb0, of the last file */
    int error;                          /* +0xb4 */
} PFF;
int pff_Exists(char *name, PFF *pff);                              /* 0x56cb30 */
int pff_Open(char *name, PFF *pff);                                /* 0x56cbf0 */
int pff_Read(void *buf, int size, PFF *pff);                       /* 0x56cd30 */
int pff_Seek(int offset, int whence, PFF *pff);                    /* 0x56cd60 */
void *pff_LoadFile(char *name, PFF *pff);                          /* 0x56cde0 */
int pff_RawLoader(char *name, void *buf, PFF *pff);                /* 0x56cff0 */
int pff_RawLoadBlock(char *name, void *buf, int offset, int size, PFF *pff); /* 0x56d190 */
int pff_FileSize(char *name, PFF *pff);                            /* 0x56d340 */

/* file.c: the open file, the PFF archives to search. */
typedef struct FILESTATE {
    HFILE handle;                       /* +0x00 */
    int size;                           /* +0x04, of the last loaded file */
    PFF *pff;                           /* +0x08, the main archive */
    int noPath;                         /* +0x0c, search the archives without the path */
    int inPff;                          /* +0x10, the open file is in pff */
    int diskFirst;                      /* +0x14 */
    int error;                          /* +0x18 */
    int showErrors;                     /* +0x1c */
    PFF *pffs[16];                      /* +0x20 */
    int inPffs;                         /* +0x60, the open file is in pffs[index] */
    int index;                          /* +0x64 */
    PFF **slot;                         /* +0x68 */
    int numPffs;                        /* +0x6c */
} FILESTATE;
typedef void (*LOADCALLBACK)(char *name, char *pffname, int size, int found);
extern FILESTATE g_File;                                           /* 0xf65680 */
extern char g_FilePath[256];                                       /* 0xf656f0 */
extern LOADCALLBACK g_LoadCallback;                                /* 0xe93704 */
void file_Log(char *name, int inPff);                              /* 0x563e90 */
void file_Init(void);                                              /* 0x563f80 */
int file_SetDiskFirst(int on);                                     /* 0x563fa0 */
HFILE file_Create(char *name);                                     /* 0x563fb0 */
int file_Exists(char *name);                                       /* 0x564040 */
HFILE file_Open(char *name);                                       /* 0x564080 */
UINT file_Read(void *buf, UINT size);                              /* 0x564170 */
HFILE file_Close(void);                                            /* 0x564190 */
LONG file_Seek(LONG offset, int whence);                           /* 0x5641a0 */
UINT file_Write(void *buf, UINT size);                             /* 0x5641c0 */
int file_CloseEx(void);                                            /* 0x5641e0 */
int file_ExistsEx(char *name);                                     /* 0x564200 */
int file_OpenEx(char *name);                                       /* 0x564380 */
void file_ReadEx(void *buf, int size);                             /* 0x564610 */
void file_SeekEx(int offset, int whence);                          /* 0x564670 */
int file_FileSizeEx(char *name);                                   /* 0x5646d0 */
void *file_LoadFileEx(char *name);                                 /* 0x564890 */
int file_RawLoaderEx(char *name, void *buf);                       /* 0x564b30 */
int file_RawLoadBlockEx(char *name, void *buf, int offset, int size); /* 0x564d60 */
void file_SetPff(int i, PFF *pff);                                 /* 0x564fc0 */
PFF *file_GetPff(int i);                                           /* 0x565000 */

/* textmgr.c: a text resource (a file of strings with labels). */
typedef struct TEXTENTRY {
    char *text;                         /* +0x00 */
    int unknown04[3];
} TEXTENTRY;
typedef struct TEXTLABEL {
    char *name;                         /* the first name of the group */
    unsigned int count;                 /* the names of the group */
} TEXTLABEL;
typedef struct TEXTLABELS {
    unsigned int count;
    TEXTLABEL label[1];                 /* then the names of the labels */
} TEXTLABELS;
typedef struct TEXTRES {
    int unknown00;
    TEXTLABELS *labels;                 /* +0x04 */
    int unknown08;
    unsigned int count;                 /* +0x0c */
    TEXTENTRY entry[1];                 /* +0x10, then the strings */
} TEXTRES;
TEXTRES *text_Load(char *name, int id);                            /* 0x565020 */
TEXTENTRY *text_Entry(TEXTRES *res, unsigned int i);               /* 0x5650b0 */
char *text_LabelName(TEXTRES *res, unsigned int i);                /* 0x5650d0 */
unsigned int text_Count(TEXTRES *res);                             /* 0x565110 */
TEXTENTRY *text_Find(TEXTRES *res, char *label, char *name);       /* 0x565120 */

#ifdef __cplusplus
}
#endif

#endif
