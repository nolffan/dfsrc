/* nlib.h -- NovaLogic's C library of the game (0x5637f0..0x578440): the
 * memory heaps, the files and the PFF archives, the text and the config
 * files, the input, the window and WinMain, the audio, the PCX images,
 * DirectSound, the menu primitives and the token parser.
 * These are C objects; the C++ files of the game include this header too.
 */

#ifndef NLIB_H
#define NLIB_H

#include "dfint.h"
#include <stdio.h>
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The header of a block of a heap (32 bytes, before the memory that it
 * gives). Each block is in the list of the heap by address and in the
 * list of the used or of the free blocks. */
typedef struct MEMBLOCK {
    struct HEAP *heap;                  /* +0x00 */
    struct MEMBLOCK *aprev;             /* +0x04, by address */
    struct MEMBLOCK *anext;             /* +0x08 */
    struct MEMBLOCK *prev;              /* +0x0c, used or free list */
    struct MEMBLOCK *next;              /* +0x10 */
    int size;                           /* +0x14, after the header */
    char *name;                         /* +0x18, 0 if the block is free */
    int id;                             /* +0x1c */
} MEMBLOCK;

/* A heap of memmap.c (0x7c bytes): one block of virtual memory. */
typedef struct HEAP {
    char *base;                         /* +0x00 */
    unsigned int size;                  /* +0x04 */
    int id;                             /* +0x08, the id of a block without one */
    MEMBLOCK *first;                    /* +0x0c, by address */
    MEMBLOCK *last;                     /* +0x10 */
    int count;                          /* +0x14 */
    MEMBLOCK *usedFirst;                /* +0x18 */
    MEMBLOCK *usedLast;                 /* +0x1c */
    int usedCount;                      /* +0x20 */
    int usedBytes;                      /* +0x24 */
    MEMBLOCK *freeFirst;                /* +0x28 */
    MEMBLOCK *freeLast;                 /* +0x2c */
    int freeCount;                      /* +0x30 */
    int freeBytes;                      /* +0x34 */
    char name[32];                      /* +0x38 */
    int unknown58[8];
    int allocs;                         /* +0x78 */
} HEAP;

/* memmap.c */
extern char g_NoText[];                 /* 0x71e014 (a C++ object's "") */
extern char *g_mmName;                                             /* 0x656598 */
extern int g_mmFirst;                                              /* 0x65659c */
extern char *g_mmPrefix;                                           /* 0x6565a0 */
int mm_Init(HEAP *heap, int size, int id, char *name);             /* 0x56e4b0 */
void mm_FreeHeap(HEAP *heap);                                      /* 0x56e610 */
int mm_Dump(HEAP *heap, char *file, int append, char *prefix);     /* 0x56e680 */
MEMBLOCK *mm_Join(MEMBLOCK *a, MEMBLOCK *b);                       /* 0x56ebb0 */
MEMBLOCK *mm_Split(MEMBLOCK *b, int size);                         /* 0x56ec70 */
void mm_Use(MEMBLOCK *b, char *name, int id);                      /* 0x56ed30 */
void mm_Release(MEMBLOCK *b);                                      /* 0x56ede0 */
void *mm_Alloc(HEAP *heap, int size, char *name, int id);          /* 0x56ee90 */
void mm_Free(void *p);                                             /* 0x56ef20 */
void *mm_Realloc(void *p, int size);                               /* 0x56ef80 */
void mm_SetId(void *p, int id);                                    /* 0x56f150 */
void *mm_SetName(void *p, char *name);                             /* 0x56f160 */

/* sysmgr.c: the state of the system (0xf654e0, 0xbc bytes; WinMain sets
 * it to zero). */
typedef LRESULT (*WNDHOOK)(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
typedef struct SYSINFO {
    char *title;                        /* +0x00 */
    char *version;                      /* +0x04 */
    int timerRate;                      /* +0x08, ms */
    int unknown0c;
    int memSize;                        /* +0x10 */
    int tempMemSize;                    /* +0x14 */
    int sysMemSize;                     /* +0x18 */
    HWND hWnd;                          /* +0x1c */
    HINSTANCE hInst;                    /* +0x20 */
    int active;                         /* +0x24 */
    int capture;                        /* +0x28 */
    int captured;                       /* +0x2c */
    int winLeft, winRight;              /* +0x30, the window */
    int winTop, winBottom;              /* +0x38 */
    int screenW, screenH;               /* +0x40 */
    int windowed;                       /* +0x48 */
    int waitOnCrash;                    /* +0x4c */
    int noTaskSwitch;                   /* +0x50 */
    int noMinimize;                     /* +0x54 */
    int noScreenSave;                   /* +0x58 */
    int timerAlways;                    /* +0x5c */
    int dumpOn;                         /* +0x60 */
    char *mapName;                      /* +0x64 */
    char *dumpFile;                     /* +0x68 */
    int unknown6c;
    int quit;                           /* +0x70 */
    void (*onDestroy)(void);            /* +0x74 */
    void (*onCrash)(void);              /* +0x78 */
    void (*onExit)(void);               /* +0x7c */
    void (*onKillFocus)(void);          /* +0x80 */
    void (*onSetFocus)(void);           /* +0x84 */
    int (*userHook)(int unused, LPARAM lParam, LPARAM *result); /* +0x88 */
    WNDHOOK wndHook;                    /* +0x8c */
    DWORD style;                        /* +0x90 */
    WNDCLASS wc;                        /* +0x94 */
} SYSINFO;
extern SYSINFO g_Sys;                                              /* 0xf654e0 */
#define g_MemSize g_Sys.memSize                                    /* 0xf654f0 */
#define g_TempMemSize g_Sys.tempMemSize                            /* 0xf654f4 */
#define g_SysMemSize g_Sys.sysMemSize                              /* 0xf654f8 */
#define g_hWnd g_Sys.hWnd                                          /* 0xf654fc */

/* sysmgr.c: the multimedia timer (0xf655a0, 0x28 bytes). The 64-bit
 * time has its high half first (inline assembly adds it). */
typedef struct SYSTIMER {
    UINT id;                            /* +0x00 */
    UINT res;                           /* +0x04 */
    int ticks;                          /* +0x08 */
    int step;                           /* +0x0c */
    __int64 time;                       /* +0x10 */
    __int64 timeStep;                   /* +0x18 */
    DWORD start;                        /* +0x20 */
    int on;                             /* +0x24 */
} SYSTIMER;
extern SYSTIMER g_Timer;                                           /* 0xf655a0 */
extern int g_AppActive;                                            /* 0x655d7c */
extern int g_TraceStack;                                           /* 0x655d80 */
extern char g_ErrorMsg[512];                                       /* 0x655d84 */
extern int g_MinimizeOnSwitch;                                     /* 0x655f84 */
void sys_SetOnDestroy(void (*func)(void));                         /* 0x568750 */
void sys_SetOnCrash(void (*func)(void));                           /* 0x568760 */
void sys_SetOnExit(void (*func)(void));                            /* 0x568770 */
LRESULT CALLBACK sys_WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam); /* 0x568780 */
WNDHOOK sys_SetWndHook(WNDHOOK hook);                              /* 0x568de0 */
int sys_CreateWindow(HINSTANCE hInst, int nCmdShow);               /* 0x568df0 */
void CALLBACK sys_TimerProc(UINT id, UINT msg, DWORD user, DWORD dw1, DWORD dw2); /* 0x568f60 */
void sys_Pump(void);                                               /* 0x568fc0 */
void sys_Exit(void);                                               /* 0x569020 */
void sys_SetDumpFile(char *name);                                  /* 0x569040 */
void sys_SetDump(int on);                                          /* 0x569050 */
void sys_DumpStack(FILE *f, DWORD *stack, int count, DWORD eip);   /* 0x569060 */
void sys_DumpException(EXCEPTION_POINTERS *info, char *file);      /* 0x5694c0 */
void sys_Capture(void);                                            /* 0x569e40 */

/* The game (main.cpp): its start and its main loop. */
int GameInit(void);                                                /* 0x468f10 */
void GameMain(char *cmdline);                                      /* 0x469760 */

/* input.c: the mouse (0xf655e0, 0x20 bytes). */
typedef void (*MOUSEHANDLER)(UINT event, int buttons);
typedef struct MOUSESTATE {
    int x, y;                           /* +0x00 */
    int buttons;                        /* +0x08 */
    int dx, dy;                         /* +0x0c */
    int wheel;                          /* +0x14 */
    MOUSEHANDLER *handlers;             /* +0x18 */
    unsigned int count;                 /* +0x1c */
} MOUSESTATE;
extern MOUSESTATE g_Mouse;                                         /* 0xf655e0 */
#define g_MouseX g_Mouse.x
#define g_MouseY g_Mouse.y
void mouse_Init(void);                                             /* 0x567550 */
void mouse_FreeHandlers(void);                                     /* 0x567580 */
void input_ShowCursor(void);                                       /* 0x5675b0 */
void input_HideCursor(void);                                       /* 0x5675c0 */
void input_ForceCursor(void);                                      /* 0x5675e0 */
void mouse_SetHandler(MOUSEHANDLER h);                             /* 0x567600 */
void mouse_AddHandler(MOUSEHANDLER h, unsigned int *slot);         /* 0x567660 */
void mouse_Event(int buttons, LPARAM pos, UINT msg, int setPos);   /* 0x567710 */
void mouse_Center(void);                                           /* 0x567880 */
void mouse_Read(void);                                             /* 0x5678f0 */

/* keyboard.c: the keys (0xf64ec0, 0x610 bytes). */
typedef struct KEYEVENT {
    BYTE key;                           /* the virtual key */
    BYTE ch;                            /* its character (WM_CHAR) */
    WORD flags;                         /* 0x800 control, 0x200 shift, 0x100 extended, 0x80 repeat */
} KEYEVENT;
typedef struct KEYSTATE {
    unsigned int head;                  /* +0x000 */
    unsigned int tail;                  /* +0x004 */
    int noQueue;                        /* +0x008 */
    BYTE down[512];                     /* +0x00c */
    BYTE unknown20c[512];
    KEYEVENT *last;                     /* +0x40c */
    KEYEVENT queue[128];                /* +0x410 */
} KEYSTATE;
extern KEYSTATE g_Keys;                                            /* 0xf64ec0 */
void sys_Error(char *text);                                        /* 0x56a200 */
void key_Up(WPARAM key, LPARAM data);                              /* 0x56a230 */
void key_Down(WPARAM key, LPARAM data);                            /* 0x56a270 */
void key_Char(WPARAM c);                                           /* 0x56a300 */
int key_Any(void);                                                 /* 0x56a320 */
void key_Clear(void);                                              /* 0x56a370 */
void key_Flush(void);                                              /* 0x56a390 */
void key_Init(void);                                               /* 0x56a350 */
int key_ScrollLock(void);                                          /* 0x56a3a0 */
void key_ScrollLockOff(void);                                      /* 0x56a3e0 */
int key_CapsLock(void);                                            /* 0x56a3f0 */
void key_CapsLockOff(void);                                        /* 0x56a420 */
void key_SetNumLock(int on);                                       /* 0x56a430 */
int key_NumLock(void);                                             /* 0x56a450 */
void key_SetToggle(int vk, int on);                                /* 0x56a490 */

/* joystick.c, the sound files and the DirectSound glue (assembly). */
/* joystick.c: the description of the selected joystick (0xa8 bytes);
 * has[0..2]: it has the axes 0..2, has[7]: force feedback (menu.h). */
#if _MSC_VER >= 1300    /* df4oed.exe (cl 13.00): the SDK's mmsystem.h has a JOYCAPS2 */
#define JOYCAPS2 NL_JOYCAPS2
#endif
typedef struct JOYCAPS2 {
    BYTE has[8];                        /* the bits of its flags */
    char name[64];                      /* +0x08 */
    char product[64];                   /* +0x48 */
    GUID guidInstance;                  /* +0x88 */
    GUID guidProduct;                   /* +0x98 */
} JOYCAPS2;
/* The axes and the bits of the buttons and of the POV hats: bits[0..4]
 * are down, bits[5..9] are held (pilot.cpp). */
typedef struct JOYSTATE {
    int axis[8];
    DWORD bits[10];
} JOYSTATE;
extern JOYCAPS2 g_JoyCaps;                                         /* 0xe93730 */
extern JOYSTATE g_JoyState;                                        /* 0xe937d8 */
#ifdef DIRECTINPUT_VERSION
/* joystick.c: A joystick of the list (0x88 bytes, then its two names). */
typedef struct JOYDEV {
    struct JOYDEV *next;                /* +0x00 */
    struct JOYDEV *prev;                /* +0x04 */
    int type;                           /* +0x08, JOY_DINPUT or JOY_WINMM */
    char *name;                         /* +0x0c */
    char *product;                      /* +0x10 */
    GUID guidInstance;                  /* +0x14 */
    GUID guidProduct;                   /* +0x24 */
    UINT id;                            /* +0x34, of joyGetPosEx */
    DWORD flags;                        /* +0x38: 1 attached, then its axes */
    int axis[8];                        /* +0x3c: X, Y, slider 0, Rx, Ry, Rz, Z, slider 1 */
    DWORD pov[4];                       /* +0x5c */
    DWORD buttons[4];                   /* +0x6c */
    int unknown7c;
    LPDIRECTINPUTDEVICE8 dev;           /* +0x80 */
    int rzOffset;                       /* +0x84, of the R axis of joyGetPosEx */
} JOYDEV;
#define JOY_DINPUT 1
#define JOY_WINMM 2
typedef struct JOYLIST {
    JOYDEV *head;
    JOYDEV *tail;
    int count;
} JOYLIST;
extern JOYDEV *g_JoySel;                                           /* 0xe9382c */
extern LPDIRECTINPUT8 g_DirectInput;                               /* 0xe93830 */
void joy_Read(JOYDEV *d);                                          /* 0x56b180 */
#endif
void joy_Update(void);                                             /* 0x56b5b0 */
/* audiowav.c: the mixer (_text, assembly: registers) and the wave files. */
extern int g_SndOn;                                                /* 0xf644d0 */
extern int g_SndMode;                                              /* 0xf64eac */
extern int g_WavSize;                                              /* 0xf64eb0 */
extern int g_SndResult;                                            /* 0xf64eb4 */
extern void *g_WavData;                                            /* 0xf64eb8 */
void mix_Init(void);                                               /* 0x605b31 */
void mix_Load(void);                                               /* 0x60561f */
void mix_605e75(void);                                             /* 0x605e75 */
void mix_5e50ba(void);                                             /* 0x5e50ba */
void mix_605e62(void);                                             /* 0x605e62 */
void mix_5e5047(void);                                             /* 0x5e5047 */
void mix_605de3(void);                                             /* 0x605de3 */
void mix_605e8e(void);                                             /* 0x605e8e */
void mix_60534d(void);                                             /* 0x60534d */
void mix_5e50a3(void);                                             /* 0x5e50a3 */
void mix_605d34(void);                                             /* 0x605d34 */
/* dsound.c: the DirectSound glue; the mixer's data in _text. */
extern int g_DsRate;                                               /* 0x60d9e8 */
extern int g_DsBlockAlign;                                         /* 0x60d9ec */
extern int g_DsMode;                                               /* 0x60d9f0: 0 none, 1 primary, 2 secondary */
extern int g_DsChannels;                                           /* 0x60d9f4 */
extern void *g_MixPtr;                                             /* 0xf644d8 */
extern unsigned long g_MixLen;                                     /* 0xf64480 */
unsigned long mix_Fill(void);                                      /* 0x60c380 */
void dsound_Open(void);                                            /* 0x56de50 */
void dsound_Close(void);                                           /* 0x56df40 */
void dsound_Update(void);                                          /* 0x56dfb0 */
void dsound_CreatePrimary(void);                                   /* 0x56e010 */
void dsound_CreateSecondary(void);                                 /* 0x56e190 */
#ifdef __DSOUND_INCLUDED__
void dsound_Fill(LPDIRECTSOUNDBUFFER b);                           /* 0x56e310 */
#endif
void dsound_Restart(void);                                         /* 0x56e490 */
/* pcx.c: the .pcx and .bmp files in pixels of the screen's format. */
extern unsigned short g_Pal16[256];                                /* 0xf64540 */
extern unsigned int g_Pal32[256];                                  /* 0xf64740 */
/* The palette and the size of the last image: one structure in retail.
 * bmp_Palette reads the count again after each store through a pointer
 * into the palette, which VC6 does only when both are in one object. */
typedef struct IMGINFO {
    unsigned char pal[0x300];                                      /* +0x000 */
    unsigned int width, height;                                    /* +0x300 */
    unsigned int size;                                             /* +0x308 */
    unsigned int colours;                                          /* +0x30c */
    unsigned int bits;                                             /* +0x310, of the file */
} IMGINFO;
extern IMGINFO g_Img;                                              /* 0xf64b40 */
#define g_Pal (g_Img.pal)                                          /* 0xf64b40 */
#define g_ImgWidth (g_Img.width)                                   /* 0xf64e40 */
#define g_ImgHeight (g_Img.height)                                 /* 0xf64e44 */
#define g_ImgSize (g_Img.size)                                     /* 0xf64e48 */
#define g_ImgColours (g_Img.colours)                               /* 0xf64e4c */
#define g_ImgBits (g_Img.bits)                                     /* 0xf64e50 */
extern int g_RShift16, g_GShift16, g_BShift16;                     /* 0xf64e60 */
extern int g_RBits16, g_GBits16, g_BBits16;                        /* 0xf64e6c */
extern int g_RShift32, g_GShift32, g_BShift32;                     /* 0xf64e84 */
extern unsigned int g_ImgDepth;                                    /* 0xf64e9c, of the result */
void *pcx_Load(char *name);                                        /* 0x56d4c0 */
int pcx_Type(void);                                                /* 0x56d900 */
void pcx_Header(void);                                             /* 0x56d940 */
void pcx_Palette(void);                                            /* 0x56d9d0 */
void bmp_Flip(unsigned char *p);                                   /* 0x56d9f0 */
void bmp_Header(void);                                             /* 0x56da80 */
void bmp_Read32(unsigned int *out);                                /* 0x56db10 */
void bmp_Palette(void);                                            /* 0x56dc20 */
void pcx_Make16(void);                                             /* 0x56dc90 */
void pcx_Make32(void);                                             /* 0x56dd30 */
void bmp_8To16(unsigned short *d, unsigned char *s, int n);        /* 0x56dda0 */
void bmp_24To16(unsigned short *d, unsigned char *s, int n);       /* 0x56ddd0 */
void snd_Init(void);                                               /* 0x56b940 */
void snd_Shutdown(void);                                           /* 0x56b960 */
void snd_SetMode(int mode);                                        /* 0x56b970 */
void *wav_Load(char *name);                                        /* 0x56b980 */
void snd_Unknown56ba30(void);                                      /* 0x56ba30 */
int snd_Unknown56ba40(void *snd);                                  /* 0x56ba40 */
int snd_Unknown56ba70(void *snd, char a, char b, char c, int d);   /* 0x56ba70 */
int snd_Unknown56baa0(void *snd, char a, char b, char c, int d, int e); /* 0x56baa0 */
int snd_Unknown56bad0(void *snd, char a, char b, char c, int d);   /* 0x56bad0 */
void snd_SetVolume(unsigned int v);                                /* 0x56bb10 */
#ifdef DFSRC_MODERN
int snd_Unknown56bb30(void *snd);  /* 0x56bb30: the channels that play snd */
#else
int snd_Unknown56bb30(void);                                       /* 0x56bb30 */
#endif
void *wav_Data(void *snd);                                         /* 0x56bb50 */
void *wav_Make(void *data, char *name);                            /* 0x56bb60 */
DFINT snd_Unknown56bb80(void *snd);                                  /* 0x56bb80 */
int snd_Unknown56bba0(int e, void *snd, char a, char b, char c, int d); /* 0x56bba0 */
/* reverb.c: the reverb file and the force feedback of the joystick. */
extern int g_FFOn;                                                 /* 0x6564a0 */
extern void *g_RevData;                                            /* 0xf64ea4 */
extern int g_RevSize;                                              /* 0xf64ea8 */
void *reverb_Load(char *name);                                     /* 0x56bbd0 */
int ff_Open(void);                                                 /* 0x56c110 */
void ff_StopForce(void);                                           /* 0x56c430 */
void ff_SetSpring(int x, int y, unsigned int time, int shake);     /* 0x56c440 */
void ff_StopSpring(void);                                          /* 0x56c610 */
void ff_SetPeriodic(int v);                                        /* 0x56c630 */
void ff_StopPeriodic(void);                                        /* 0x56c710 */
void ff_SetShake(int v, unsigned int time);                        /* 0x56c720 */
void ff_StopShake(void);                                           /* 0x56c830 */
void ff_StopAll(void);                                             /* 0x56c840 */
void ff_Pause(int on);                                             /* 0x56c860 */
void dsnd_Restore(void);                                           /* 0x60d8bf */
void dsnd_Suspend(void);                                           /* 0x60d8c5 */

/* fastmem.c */
extern HEAP *g_CurHeap;                                            /* 0x655a7c */
extern HEAP g_SysHeap;                                             /* 0xf65700 */
extern HEAP g_TempHeap;                                            /* 0xf65780 */
extern HEAP g_MainHeap;                                            /* 0xf65800 */
int fmem_Init(void);                                               /* 0x5637f0 */
void fmem_InitTemp(void);                                          /* 0x563820 */
void fmem_InitSys(void);                                           /* 0x563860 */
void *fmem_AllocNamed(int size, int unused1, int unused2, char *name);        /* 0x5638a0 */
void *fmem_Alloc(int size, int unused1, int unused2);                                     /* 0x5638f0 */
void *fmem_AllocAlign(int size, int unused1, int unused2, char *name, int align); /* 0x563930 */
void *fmem_TempAlloc(int size);                                    /* 0x563980 */
void fmem_TempFree(void *p);                                       /* 0x5639f0 */
void *fmem_Free(void *p);                                          /* 0x563a20 */
void fmem_SetId(void *p, DFINT id);                                  /* 0x563a40 */
void *fmem_Realloc(void *p, int size, int unused);                           /* 0x563a60 */
void *fmem_SysAlloc(int size, char *name);                             /* 0x563a80 */
void fmem_SysFree(void *p);                                        /* 0x563af0 */
void fmem_SetName(void *p, char *name);                            /* 0x563b20 */
void fmem_Stats(int *count, unsigned int *used, unsigned int *wasted);     /* 0x563b40 */

/* memmgr.c */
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

/* pff.c: an entry of a PFF archive (0x24 bytes). */
typedef struct PFFENTRY {
    DWORD flags;                        /* +0x00, 1: the file is coded */
    int offset;                         /* +0x04 */
    int size;                           /* +0x08 */
    DWORD time;                         /* +0x0c */
    char name[16];                      /* +0x10 */
    DWORD unknown20;
} PFFENTRY;
/* The header of a PFF archive ("PFF3"). */
typedef struct PFFHEADER {
    int size;                           /* +0x00, of the header */
    DWORD magic;                        /* +0x04 */
    unsigned int count;                 /* +0x08, of the entries */
    int entrySize;                      /* +0x0c */
    int offset;                         /* +0x10, of the entries */
} PFFHEADER;
/* A PFF archive (0xbc bytes). */
typedef struct PFF {
    HFILE handle;                       /* +0x00 */
    char name[0x80];                    /* +0x04 */
    PFFHEADER hdr;                      /* +0x84 */
    PFFENTRY *entries;                  /* +0x98 */
    PFFENTRY *cur;                      /* +0x9c, the open file */
    int unknowna0[2];
    int pos;                            /* +0xa8, in the open file */
    int loaded;                         /* +0xac */
    int size;                           /* +0xb0, of the last file */
    int error;                          /* +0xb4 */
    int showErrors;                     /* +0xb8 */
} PFF;
int pff_Compare(const void *a, const void *b);                     /* 0x56c8e0 */
int pff_CompareName(const void *name, const void *e);              /* 0x56c930 */
PFF *pff_Load(char *name);                                         /* 0x56c970 */
void pff_Free(PFF *pff);                                           /* 0x56caf0 */
int pff_Exists(char *name, PFF *pff);                              /* 0x56cb30 */
int pff_Open(char *name, PFF *pff);                                /* 0x56cbf0 */
int pff_Read(void *buf, int size, PFF *pff);                       /* 0x56cd30 */
int pff_Seek(DFINT offset, int whence, PFF *pff);                    /* 0x56cd60 */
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
int file_ReadEx(void *buf, int size);                              /* 0x564610 */
int file_SeekEx(DFINT offset, int whence);                           /* 0x564670 */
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

/* config.c: a value of a key (0x14 bytes). */
#define CFG_INT 1
#define CFG_FLOAT 2
#define CFG_STRING 4
typedef struct CFGVALUE {
    union {
        int i;
        float f;
        char *s;
    } v;                                /* +0x00 */
    char *label;                        /* +0x04, the name of its label */
    char *key;                          /* +0x08, the name of its key */
    int type;                           /* +0x0c, CFG_INT, CFG_FLOAT, CFG_STRING */
    int index;                          /* +0x10, from 1 */
} CFGVALUE;
/* A key of a label (0x14 bytes). */
typedef struct CFGKEY {
    char *name;                         /* +0x00 */
    unsigned int line;                  /* +0x04 */
    char *text;                         /* +0x08, its line */
    int count;                          /* +0x0c, of its values */
    CFGVALUE *values;                   /* +0x10 */
} CFGKEY;
/* A label ("[NAME") of a file (0x1c bytes). */
typedef struct CFGLABEL {
    char *name;                         /* +0x00 */
    unsigned int line;                  /* +0x04, the line after it */
    char *text;                         /* +0x08, the line after it */
    int count;                          /* +0x0c, of its keys */
    CFGKEY *key;                        /* +0x10, the current key */
    CFGKEY *next;                       /* +0x14, the next key to read */
    CFGKEY *keys;                       /* +0x18 */
} CFGLABEL;
/* A configuration file (0x6c bytes). */
typedef struct CFGFILE {
    char *data;                         /* +0x00, the file */
    int size;                           /* +0x04 */
    char *cur;                          /* +0x08, the current line */
    char *last;                         /* +0x0c, the line read last */
    unsigned int lines;                 /* +0x10 */
    unsigned int line;                  /* +0x14, the current line */
    unsigned int numLabels;             /* +0x18 */
    int parsed;                         /* +0x1c, the tables are made */
    int unknown20;
    CFGLABEL *label;                    /* +0x24, the current label */
    CFGLABEL *labels;                   /* +0x28 */
    int numKeys;                        /* +0x2c */
    int numValues;                      /* +0x30 */
    int labelStrSize;                   /* +0x34 */
    int keyStrSize;                     /* +0x38 */
    int valueStrSize;                   /* +0x3c */
    CFGKEY *keys;                       /* +0x40 */
    CFGKEY *keyCur;                     /* +0x44 */
    CFGVALUE *values;                   /* +0x48 */
    CFGVALUE *valueCur;                 /* +0x4c */
    char *valueStrs;                    /* +0x50 */
    char *valueStrCur;                  /* +0x54 */
    char *labelStrs;                    /* +0x58 */
    char *labelStrCur;                  /* +0x5c */
    char *keyStrs;                      /* +0x60 */
    char *keyStrCur;                    /* +0x64 */
    int binary;                         /* +0x68, a "CBIN" file */
} CFGFILE;
/* The header of a "CBIN" file; the labels, the keys and the values are
 * records of two ints after it (coded), then the strings. */
typedef struct CBINHEADER {
    DWORD magic;                        /* +0x00, "CBIN" */
    int strOfs;                         /* +0x04, of the strings */
    int strSize;                        /* +0x08 */
    unsigned int numStrs;               /* +0x0c */
    DWORD key;                          /* +0x10, of the code */
} CBINHEADER;
typedef struct CBINREC {
    int value;                          /* a name or a value: a string from 1, 0 none */
    int count;                          /* the count, or the type of a value */
} CBINREC;
extern CFGFILE g_Config;                                           /* 0xf65600 */
extern int g_CfgSorted;                                            /* 0xf6566c */
int cfg_IsNumber(char *s);                                         /* 0x565200 */
void cfg_CountKeys(CFGFILE *f, CFGLABEL *l);                       /* 0x565320 */
void cfg_ReadKeys(CFGFILE *f, CFGLABEL *l);                        /* 0x565470 */
int cfg_CompareLabels(const void *a, const void *b);               /* 0x565600 */
void cfg_ReadLabels(CFGFILE *f);                                   /* 0x565640 */
void cfg_CountValues(CFGFILE *f);                                  /* 0x5657f0 */
void cfg_ReadValues(CFGFILE *f);                                   /* 0x565960 */
int cfg_ParseText(CFGFILE *f);                                     /* 0x565b20 */
int cfg_ParseBinary(CFGFILE *f);                                   /* 0x565e80 */
int CfgOpen(char *name, CFGFILE *f);                               /* 0x566200 */
int cfg_Open(char *name);                                          /* 0x5662e0 */
int CfgClose(CFGFILE *f);                                          /* 0x566300 */
int cfg_Close(void);                                               /* 0x5663b0 */
int cfg_CompareName(const void *name, const void *l);              /* 0x5663c0 */
DFINT CfgFindSection(char *name, CFGFILE *f);                        /* 0x5663e0 */
DFINT cfg_FindSection(char *name);                                   /* 0x5664f0 */
int cfg_ReadParsed(char *key, char *buf, int size, int *num, CFGFILE *f); /* 0x566510 */
int CfgReadKey(char *key, char *buf, int size, int *num, CFGFILE *f); /* 0x566750 */
int cfg_ReadKey(char *label, char *key, char *buf, int size, int *num); /* 0x566990 */
int cfg_GetParsed(char *key, char *buf, int size, void *num, int type, int index, CFGFILE *f); /* 0x5669d0 */
int CfgGetNext(char *key, char *buf, int size, void *num, int type, int index, CFGFILE *f); /* 0x566c50 */
int cfg_GetNext(char *key, char *buf, int size, void *num, int type, int index); /* 0x566ed0 */
int cfg_FirstParsed(char *key, char *buf, int size, void *num, int type, int index, CFGFILE *f); /* 0x566f00 */
int CfgGetFirst(char *key, char *buf, int size, void *num, int type, int index, CFGFILE *f); /* 0x5671f0 */
int cfg_GetFirst(char *key, char *buf, int size, void *num, int type, int index); /* 0x567480 */
int CfgGetValue(char *label, char *key, char *buf, int size, void *num, int type, int index, CFGFILE *f); /* 0x5674b0 */
int cfg_GetValue(char *label, char *key, char *buf, int size, void *num, int type, int index); /* 0x567500 */

/* elements.c: a list of the named primitives of the menus. */
typedef struct PRIMLIST PRIMLIST;
typedef struct PRIM {
    PRIMLIST *list;                     /* +0x00 */
    char name[32];                      /* +0x04 */
    void *data;                         /* +0x24 */
    int type;                           /* +0x28 */
    void (*destroy)(void *data);        /* +0x2c */
} PRIM;
struct PRIMLIST {
    PRIM *items;
    int count;
    int capacity;
};
PRIM *prim_Find(PRIMLIST *list, char *name);                       /* 0x577840 */
PRIM *prim_Add(PRIMLIST *list, char *name, void *data, int type, void (*destroy)(void *)); /* 0x577890 */
int prim_Clear(PRIMLIST *list);                                    /* 0x577960 */
int prim_Destroy(PRIMLIST *list);                                  /* 0x577980 */

/* A block of a menu resource file: its name and its pairs. */
typedef struct MNUPAIR {
    char *key;
    char *value;
} MNUPAIR;
typedef struct MNUBLOCK {
    char *type;                         /* +0x00, "BUTTON", "WND", ... */
    char *name;                         /* +0x04 */
    MNUPAIR *pair;                      /* +0x08 */
    unsigned int count;                 /* +0x0c */
} MNUBLOCK;

/* The game (the console): prints a message. */
void Print(char *fmt, ...);                                        /* 0x5382e0 */

/* image.c: an image of the menus ([IMAGE]: FILE, CELLS, CELL_HEIGHT,
 * FLAGS, INITCB, INIT_DATA, UNINITCB, RENDERCB; 0xcc bytes): a .tga or
 * .pcx file in frames of GLib2, or an image that the game draws itself
 * (callbacks). */
#define PRIM_IMAGE 6
typedef int (*IMAGEFUNC)();
typedef struct IMAGEPRIM {
    char name[32];
    char file[16];                      /* +0x20 */
    int state;                          /* +0x30: 0 not loaded, 1 loaded, 2 drawn by callbacks */
    int w, h;                           /* +0x34 */
    unsigned int flags;                 /* +0x3c, STANDARD ... */
    unsigned int frames;                /* +0x40, CELLS */
    int cellHeight;                     /* +0x44 */
    void *gimage;                       /* +0x48 */
    unsigned int refs;                  /* +0x4c */
    int unknown50;
    int keep;                           /* +0x54 */
    char render[32];                    /* +0x58, RENDERCB */
    char init[32];                      /* +0x78, INITCB */
    char **data;                        /* +0x98, INIT_DATA */
    char count;                         /* +0x9c */
    char uninit[32];                    /* +0x9d, UNINITCB */
    IMAGEFUNC renderFn;                 /* +0xc0 */
    IMAGEFUNC initFn;                   /* +0xc4 */
    IMAGEFUNC uninitFn;                 /* +0xc8 */
} IMAGEPRIM;
/* A callback of the game by its name (image_Bind; 0x28 bytes). */
typedef struct IMAGECB {
    char name[32];
    IMAGEFUNC fn;                       /* +0x20 */
    int unknown24;
} IMAGECB;
/* The flags of the images by name (STANDARD, ...; 0x44 bytes each). */
typedef struct IMAGEMODE {
    char name[64];
    unsigned int flags;                 /* +0x40 */
} IMAGEMODE;
extern IMAGEMODE g_ImageModes[];                                   /* 0x6571c0 */
extern PRIMLIST g_Images;                                          /* 0xf65980 */
#ifndef __cplusplus
/* The image files of the game (C linkage; neticon.cpp and gameloop.cpp
 * have their own declarations). */
typedef struct IMAGEFILE {
    char unknown00[0x20];
    short width;                        /* +0x20 */
    short height;                       /* +0x22 */
    char unknown24[4];
    void *data;                         /* +0x28 */
} IMAGEFILE;
void InitImage(IMAGEFILE *img);                                    /* 0x4ed560 */
int LoadTGA(IMAGEFILE *img, char *name);                           /* 0x4ecd70 */
int LoadPicture(IMAGEFILE *img, char *name);                       /* 0x4ed1c0 */
void FreeImage(IMAGEFILE *img);                                    /* 0x4ec3f0 */
/* GLib2's images (glib.h has them for C++). */
void *GImage_New(void);                                            /* 0x5acd30 */
int GImage_SetName(void *img, char *name);                         /* 0x5acda0 */
int GImage_Delete(void *img);                                      /* 0x5acdc0 */
void GImage_Draw(void *img, int *rect, unsigned long color);       /* 0x5ace80 */
void GImage_DrawFrame(void *img, int *rect, unsigned long color, int frame); /* 0x5acef0 */
int GImage_CreateFrames(void *img, void *data, int width, int height,
                        int frameHeight, int format, unsigned long flags); /* 0x5acf30 */
#endif
void image_Init(void);                                             /* 0x576400 */
void image_KeepAll(void);                                          /* 0x576420 */
void image_FreeUnused(void);                                       /* 0x576460 */
void image_LoadFile(IMAGEPRIM *img);                               /* 0x5764c0 */
unsigned int image_Mode(char *name);                               /* 0x5766a0 */
IMAGEPRIM *image_Load(char *name);                                 /* 0x5766e0 */
void image_Unload(char *name);                                     /* 0x576750 */
void image_Free(void *img);                                        /* 0x576790 */
IMAGEPRIM *image_Add(IMAGEPRIM *img, int type);                    /* 0x5767f0 */
void image_DestroyAll(void);                                       /* 0x576840 */
void image_Bind(IMAGECB *cb);                                      /* 0x5768f0 */
IMAGEPRIM *image_Find(char *name);                                 /* 0x5769a0 */
int image_Parse(MNUBLOCK *b);                                      /* 0x576a00 */
void image_Draw(IMAGEPRIM *img, int x, int y, int w, int h, unsigned int frame, int arg); /* 0x576ce0 */

/* wnd.c: a window of the menus ([WND]: IMAGE, X, Y, WIDTH, HEIGHT,
 * ZORDER) and the primitives in it. */
#define PRIM_WND 5
typedef struct WNDPRIM {
    char name[32];
    char image[32];                     /* +0x20 */
    IMAGEPRIM *img;                     /* +0x40 */
    int x;                              /* +0x44 */
    int y;                              /* +0x48 */
    int w, h;                           /* +0x4c */
    int zorder;                         /* +0x54, 0..10 */
    int active;                         /* +0x58 */
    PRIMLIST prims;                     /* +0x5c */
} WNDPRIM;
extern PRIMLIST g_Wnds;                                            /* 0xf66110 */
void wnd_Init(void);                                               /* 0x570ac0 */
void wnd_Destroy(void *w);                                         /* 0x570ae0 */
WNDPRIM *wnd_Add(WNDPRIM *w, int type);                            /* 0x570b00 */
int wnd_Parse(MNUBLOCK *b);                                        /* 0x570b50 */
void wnd_DestroyAll(void);                                         /* 0x570cf0 */
WNDPRIM *wnd_Find(char *name);                                     /* 0x570d10 */
void wnd_DrawAll(void);                                            /* 0x570d70 */
void wnd_UpdateAll(void);                                          /* 0x570de0 */
void wnd_Load(WNDPRIM *w);                                         /* 0x570e80 */
void wnd_Unload(WNDPRIM *w);                                       /* 0x570ed0 */
void wnd_Open(char *name);                                         /* 0x570f20 */
void wnd_Close(char *name);                                        /* 0x570f50 */
void wnd_Draw(WNDPRIM *w);                                         /* 0x570f80 */

/* The other primitives of a window and the state of the screen. */
extern int g_ScreenChanged;                                        /* 0xf663a4 */
extern int g_ButtonFocus;                                          /* 0xe93a68 */
extern int g_ButtonLock;                                           /* 0xe93a6c */
extern int (*g_ButtonKeyFunc)(int key);                            /* 0xe93a80 */
extern struct TEXTPRIM *g_TextEntry;                               /* 0xe93a84 */
void button_UpdateAll(WNDPRIM *w);                                 /* 0x572670 */
void button_Keys(void);                                            /* 0x572ca0 */
void button_DrawAll(WNDPRIM *w);                                   /* 0x5730f0 */
void txt_DrawAll(WNDPRIM *w);                                       /* 0x574a60 */
void txt_Keys(void);                                                /* 0x574e20 */
void scroll_UpdateAll(WNDPRIM *w);                                 /* 0x575d70 */
void scroll_DrawAll(WNDPRIM *w);                                   /* 0x576090 */
void image_DrawImage(IMAGEPRIM *img, int x, int y, unsigned int w, unsigned int h,
                     int arg);                                     /* 0x576f00 */

/* sprite.c */
#define PRIM_SPRITE 7
typedef struct SPRITEPRIM {
    char name[32];
    char wnd[32];                       /* +0x20 */
    char image[32];                     /* +0x40 */
    IMAGEPRIM *img;                     /* +0x60 */
    int x, y, w, h;                     /* +0x64 */
    unsigned int rate;                  /* +0x74 */
    unsigned int count;                 /* +0x78 */
    unsigned int frame;                 /* +0x7c */
} SPRITEPRIM;
extern PRIMLIST g_Sprites;                                         /* 0xf65950 */
void sprite_Init(void);                                            /* 0x5779e0 */
SPRITEPRIM *sprite_Add(SPRITEPRIM *s, int type);                   /* 0x577a00 */
int sprite_Parse(MNUBLOCK *b);                                     /* 0x577a90 */
void sprite_DestroyAll(void);                                      /* 0x577c60 */
SPRITEPRIM *sprite_Find(char *name);                               /* 0x577c80 */
void sprite_Animate(SPRITEPRIM *s);                                /* 0x577cb0 */
void sprite_AnimateAll(WNDPRIM *wnd);                              /* 0x577d10 */
void sprite_Draw(SPRITEPRIM *s, int x, int y);                     /* 0x577d50 */
void sprite_DrawAll(WNDPRIM *wnd);                                 /* 0x577db0 */
void sprite_LoadImage(SPRITEPRIM *s);                              /* 0x577e00 */

/* cursor.c: the mouse cursor of the menus ([CURSOR]: a sprite and its
 * hot spot). */
#define PRIM_CURSOR 8
typedef struct CURSORPRIM {
    char name[32];
    char sprite[32];                    /* +0x20 */
    SPRITEPRIM spr;                     /* +0x40 */
    int x, y;                           /* +0xc0 */
    int hotX, hotY;                     /* +0xc8 */
} CURSORPRIM;
extern PRIMLIST g_Cursors;                                         /* 0xf65970 */
extern float g_MouseScaleX, g_MouseScaleY;                         /* 0xf662f8 */
void cursor_Init(void);                                            /* 0x577120 */
CURSORPRIM *cursor_Add(CURSORPRIM *c, int type);                   /* 0x577140 */
int cursor_Parse(MNUBLOCK *b);                                     /* 0x577190 */
void cursor_DestroyAll(void);                                      /* 0x5772b0 */
CURSORPRIM *cursor_Find(char *name);                               /* 0x5772d0 */
void cursor_Update(void);                                          /* 0x577300 */
void cursor_Draw(void);                                            /* 0x5773b0 */
void cursor_Hide(void);                                            /* 0x577430 */
void cursor_Show(void);                                            /* 0x577440 */
void cursor_Set(char *name);                                       /* 0x577450 */
void cursor_Clear(void);                                           /* 0x5774c0 */
CURSORPRIM *cursor_Get(void);                                      /* 0x5774d0 */
/* A picture of the game that cursor_MakeImage makes an image for (only the
 * fields that it uses). */
typedef struct MNUPICTURE {
    char name[0x188];
    char width[0x20];                   /* +0x188 */
    char height[0x34];                  /* +0x1a8 */
    struct IMAGEPRIM *img;              /* +0x1dc */
} MNUPICTURE;
void cursor_MakeImage(MNUPICTURE *p);                              /* 0x5774e0 */

/* font.c: a font of the menus ([FONT]: FILE and the names of the [RGB]
 * colours of the six states). */
typedef struct FONTPRIM {
    char name[32];
    char file[16];                      /* +0x20 */
    char colour[6][32];                 /* +0x30: NORM, LIT, DIS (FG, BG) */
    unsigned int rgb[6];                /* +0xf0 */
    void *gfont;                        /* +0x108 */
    int unknown10c;
} FONTPRIM;
extern PRIMLIST g_Fonts;                                           /* 0xf65ce0 */
void *GFont_New(void);                                             /* 0x5af020 */
void GFont_Delete(void *gfont);                                    /* 0x5af080 */
void GFont_Load(void *gfont, void *data);                          /* 0x5af0a0 */
void GFont_Free(void *gfont);                                      /* 0x5af160 */
void GFont_Draw(void *gfont, float x, float y, unsigned int colour, char *text,
                float sx, float sy, int flags);                    /* 0x5af0b0 */
/* The options of GFont_Measure (16 bytes). */
typedef struct GFONTOPT {
    unsigned char unknown0[3];
    unsigned char one;                  /* +0x03: 1 */
    int unknown4[3];
} GFONTOPT;
void GFont_Measure(void *gfont, char *text, int *size, GFONTOPT *opt); /* 0x5af0f0 */
void GFont_CharSize(void *gfont, char c, int *size);               /* 0x5af110 */
void font_Init(void);                                              /* 0x573880 */
FONTPRIM *font_Add(FONTPRIM *f, int type);                         /* 0x5738a0 */
int font_Parse(MNUBLOCK *b);                                       /* 0x573930 */
void font_Destroy(void *f);                                        /* 0x573b40 */
void font_DestroyAll(void);                                        /* 0x573b70 */
void font_Colour(char *name, unsigned int *rgb);                   /* 0x573b90 */
FONTPRIM *font_Find(char *name);                                   /* 0x573bd0 */
extern int g_FontAlign;                                            /* 0xf65cec */
void font_DrawEx(char *text, FONTPRIM *f, int x, int y, unsigned int fg,
                 unsigned int bg, int unused, float scale, int flags); /* 0x573c30 */
void font_Draw(char *text, FONTPRIM *f, int x, int y, unsigned int fg,
               unsigned int bg, int unused, float scale);          /* 0x573cd0 */
void font_Lines(char *text, FONTPRIM *f, int width, int height, float scale,
                int *fit, int *lines);                             /* 0x573d10 */
void font_DrawWrap(char *text, FONTPRIM *f, int x, int y, int width, int height,
                   int state, int align, int unused, float scale, int skip); /* 0x573e50 */
void font_Size(char *text, FONTPRIM *f, int *w, int *h, float scale); /* 0x574060 */
void font_SizeEx(char *text, FONTPRIM *f, int *w, int *h, float scale, int unused); /* 0x574090 */
void font_Print(char *text, FONTPRIM *f, int *x, int *y, int state, int align,
                int unused, float scale);                          /* 0x574110 */
void font_PrintEx(char *text, FONTPRIM *f, int *x, int *y, int state, int align,
                  int unused, float scale, int flags);             /* 0x574150 */

/* extcall.c: a call through a function given at run time. */
typedef struct EXTARGS {
    int size;                           /* 0x2c */
    int a, b, c;                        /* +0x04 */
    int unknown10[4];
} EXTARGS;
typedef int (*EXTFUNC)(EXTARGS *args);
int ext_Call(int a, int b, int c);                                 /* 0x56f1f0 */

/* string.c: a string of the menus (0x2c bytes). */
typedef struct STRINGPRIM {
    char name[32];
    int index;                          /* +0x20, in the resource */
    char *text;                         /* +0x24 */
    int hot;                            /* +0x28, the position of the hot key, -1 none */
} STRINGPRIM;
extern PRIMLIST g_Strings;                                         /* 0xf663c0 */
extern TEXTRES *g_StringRes;                                       /* 0xf663bc */
void string_Init(void);                                            /* 0x56f250 */
void string_Destroy(void *p);                                      /* 0x56f270 */
STRINGPRIM *string_Add(STRINGPRIM *s, int type);                   /* 0x56f290 */
int string_Parse(MNUBLOCK *b);                                     /* 0x56f2e0 */
void string_DestroyAll(void);                                      /* 0x56f4c0 */
char *string_Find(char *name);                                     /* 0x56f500 */
/* menures.c: the menu resource files, the update and the draw of the
 * menus, their sounds. */
#ifndef __cplusplus
/* glib.h (C++) has the interface of GLib2 that Ghw_GetInterface fills;
 * the C files see it so. The C files call Ghw_GetInterface, thus it has C
 * linkage. */
typedef struct GHWAPI {
    void (*fn[0x31])();
} GHWAPI;
void Ghw_GetInterface(GHWAPI *api, int version);                   /* 0x5ab000 */
extern GHWAPI g_MnuGhw;                                            /* 0xf66400 */
#endif
typedef void (*MNUPLAYFUNC)(char *name, char *bank);
/* A button of the menus (button.c; [BUTTON], 0x33c bytes). */
#define PRIM_BUTTON 9
#define BTN_LEFT 0x01
#define BTN_CENTER 0x02
#define BTN_RIGHT 0x04
#define BTN_ACTIVE_ON_DOWN 0x08
#define BTN_TEXT_ENTRY 0x10
#define BTN_NOGROUPINIT 0x20
#define BTN_BROWSER 0x40
#define BTN_CHECKBOX 0x80
typedef int (*BUTTONFUNC)();
typedef struct BUTTONPRIM {
    char name[32];
    char wnd[32];                       /* +0x020 */
    char image[32];                     /* +0x040 */
    char string[32];                    /* +0x060 */
    char font[32];                      /* +0x080 */
    char dblButton[32];                 /* +0x0a0, DOUBLECLICK_CALLBTN */
    char dblCallback[32];               /* +0x0c0, DOUBLECLICK_CALLBACK */
    char callback[32];                  /* +0x0e0, CALLBACK */
    char hoverIn[32];                   /* +0x100, IN_HOVER_CALLBACK */
    char hoverOut[32];                  /* +0x120, OUT_HOVER_CALLBACK */
    char sndDown[24];                   /* +0x140, SOUND */
    char sndHoverIn[24];                /* +0x158, IN_SOUND */
    char sndHoverOut[24];               /* +0x170, OUT_SOUND */
    char param1[32];                    /* +0x188 */
    char param2[32];                    /* +0x1a8 */
    BUTTONFUNC callbackFn;              /* +0x1c8 */
    BUTTONFUNC hoverInFn;               /* +0x1cc */
    BUTTONFUNC hoverOutFn;              /* +0x1d0 */
    BUTTONFUNC dblCallbackFn;           /* +0x1d4 */
    int data;                           /* +0x1d8, of the CALLBACK */
    struct IMAGEPRIM *img;              /* +0x1dc */
    STRINGPRIM *str;                    /* +0x1e0 */
    FONTPRIM *fnt;                      /* +0x1e4 */
    char unknown1e8[0x100];
    struct SCROLLPRIM *scroll;          /* +0x2e8 */
    int unknown2ec;
    int x, y, w, h;                     /* +0x2f0 */
    unsigned int flags;                 /* +0x300, BTN_* */
    float scale;                        /* +0x304 */
    int intensity;                      /* +0x308, 0x10000 is 1 */
    unsigned int time;                  /* +0x30c, GetTickCount: the end of the press */
    int state;                          /* +0x310: 2 selected, 3 its group is selected */
    unsigned int pending;               /* +0x314, 2: activate */
    int laidOut;                        /* +0x318 */
    int x0, y0, x1, y1;                 /* +0x31c, the rectangle */
    int key;                            /* +0x32c, the hot key; VK_ESCAPE, VK_RETURN */
    int hotX;                           /* +0x330, the width of the text before the hot key */
    int hotW;                           /* +0x334, the width of the hot key */
    unsigned int group;                 /* +0x338, bit 31: ... */
} BUTTONPRIM;
/* A callback of the game by its name (button_Bind; 0x28 bytes). */
typedef struct BUTTONCB {
    char name[32];
    BUTTONFUNC fn;                      /* +0x20 */
    int data;                           /* +0x24 */
} BUTTONCB;
extern int g_MnuWidth;                                             /* 0xf663b8 */
extern int g_MnuHeight;                                            /* 0xf663a8 */
extern float g_MnuScaleX;                                          /* 0xf663ac, width / 800 */
extern float g_MnuScaleY;                                          /* 0xf663b0, height / 600 */
extern int g_MnuFrames;                                            /* 0xf66300 */
extern int g_MnuDraws;                                             /* 0xf663b4 */
extern int g_MnuGhwState[0x21];                                    /* 0xf66320, a GHWCAPS */
extern char g_SndFile[32];                                         /* 0xf66180 */
extern char g_SndStart[32];                                        /* 0xf66160 */
extern char g_SndDown[32];                                         /* 0xf662c0 */
extern char g_SndHoverIn[32];                                      /* 0xf662a0 */
extern char g_SndHoverOut[32];                                     /* 0xf66140 */
extern char g_SndNewScreen[24];                                    /* 0xf662e0 */
extern char g_SndBank[0xd0];                                       /* 0xf661c0 */
extern int g_SndLoaded;                                            /* 0xf661a4 */
extern MNUPLAYFUNC g_SndPlay;                                      /* 0xf661a0 */
/* Empty functions of the game: the link folds them into 0x5382e0. */
void mnu_Nop(void);                                                /* 0x5382e0 */
void mnu_Clip(int x0, int y0, int x1, int y1);                     /* 0x5382e0 */
/* sndtrig.cpp (C linkage) */
int LoadSoundBank(char *name, char *bank);                         /* 0x5626e0 */
void mnu_ResetClip(void);                                          /* 0x56f560 */
int mnu_Init(int w, int h);                                        /* 0x56f580 */
void mnu_DestroyAll(void);                                         /* 0x56f650 */
int mnu_ParseBlock(MNUBLOCK *b);                                   /* 0x56f6a0 */
int mnu_Load(char *file);                                          /* 0x56f8e0 */
void mnu_Update(void);                                             /* 0x56f960 */
void mnu_Draw(void);                                               /* 0x56f9a0 */
void mnu_Bind(void *cb);                                           /* 0x56f9c0 */
void mnu_SetSoundFunc(MNUPLAYFUNC f);                              /* 0x56f9e0 */
void mnu_Clear(void *p, int size);                                 /* 0x56f9f0 */
void mnu_AllocRaw(void *out, int size, int unused, char *name, int id); /* 0x56fa10 */
void mnu_Alloc(void *out, int size, int unused, char *name, int id); /* 0x56fa40 */
int mnu_ParseSound(MNUBLOCK *b);                                   /* 0x56fa80 */
void mnu_LoadSounds(void);                                         /* 0x56fc40 */
void mnu_SoundDown(BUTTONPRIM *b);                                 /* 0x56fc70 */
void mnu_SoundHoverIn(BUTTONPRIM *b);                              /* 0x56fcd0 */
void mnu_SoundHoverOut(BUTTONPRIM *b);                             /* 0x56fd30 */
void mnu_SoundStart(void);                                         /* 0x56fd90 */
void mnu_SoundNewScreen(void);                                     /* 0x56fdb0 */
void mnu_SetPlay(MNUPLAYFUNC f);                                   /* 0x56fdd0 */
void mnu_Play(char *name, char *bank);                             /* 0x56fde0 */

/* screen.c: an item of a screen ([SCREEN], 0xd8 bytes): one pair of the
 * block, by its type. */
#define SCR_WND 1
#define SCR_MUSIC 2
#define SCR_CURSOR 4
#define SCR_SCROLL 5
#define SCR_INIT 6
#define SCR_GROUP 7
#define SCR_PUMP 8
#define SCR_UNINIT 9
#define SCR_RENDER 10
#define SCR_BMS 11
#define SCR_CINE 12
typedef int (*SCREENFUNC)();
typedef struct SCREENITEM {
    char name[32];                      /* the name of the screen */
    int type;                           /* +0x20 */
    union {                             /* +0x24 */
        char name[32];                  /* WND, CURSOR */
        struct {
            int var, val;               /* MUSICVARNUM, MUSICVAL */
        } music;
        struct {
            SCREENFUNC fn;              /* +0x24 */
            char func[32];              /* +0x28 */
            char data[32];              /* +0x48 */
        } cb;                           /* INIT, UNINIT, PUMP, RENDER */
        struct {
            SCREENFUNC fn;
            char func[32];
            float rate;                 /* +0x48, PUMP_RATE (seconds) */
        } pump;
        struct {
            int group;                  /* +0x24 */
            char button[32];            /* +0x28, GROUP_DEFAULT_BUTTON */
        } group;
        struct {
            char name[32];              /* +0x24 */
            char func[32];              /* +0x44 */
            SCREENFUNC fn;              /* +0x64 */
        } bms;                          /* BMS, CINE */
        struct {
            char line[32];              /* +0x24, the value (scroll_Split) */
            char b[32];                 /* +0x44 */
            char c[32];                 /* +0x64 */
            char func[32];              /* +0x84 */
            char e[32];                 /* +0xa4 */
            int n[4];                   /* +0xc4 */
            SCREENFUNC fn;              /* +0xd4 */
        } scroll;
    } u;
} SCREENITEM;
/* A callback of the game by its name (screen_Bind; 0x28 bytes). */
typedef struct SCREENCB {
    char name[32];
    SCREENFUNC fn;                      /* +0x20 */
    int unknown24;
} SCREENCB;
extern PRIMLIST g_Screens;                                         /* 0xf66120 */
extern int g_PumpStep;                                             /* 0xf6611c */
extern SCREENFUNC g_RenderFunc;                                    /* 0xf6612c */
extern SCREENFUNC g_PumpFunc;                                      /* 0xf66130 */
extern unsigned int g_PumpTime;                                    /* 0xf66134 */
void screen_Destroy(void *p);          /* an empty function: folded into 0x5382e0 */
void screen_Init(void);                                            /* 0x56fe00 */
SCREENITEM *screen_Add(SCREENITEM *s, int type);                   /* 0x56fe20 */
int screen_Parse(MNUBLOCK *b);                                     /* 0x56fe70 */
void screen_DestroyAll(void);                                      /* 0x570490 */
void screen_Open(char *name, int value);                           /* 0x5704b0 */
void screen_Close(char *name);                                     /* 0x570720 */
void screen_Bind(SCREENCB *cb);                                    /* 0x570800 */
void screen_SetPump(SCREENITEM *s);                                /* 0x570a30 */
void screen_SetRender(SCREENITEM *s);                              /* 0x570a70 */
void screen_Pump(void);                                            /* 0x570a80 */
void screen_Render(void);                                          /* 0x570ab0 */
/* The game's music (sndscript.cpp?). */
void SetMusicVar(int var, int val);                                /* 0x561140 */

/* The primitives that are not written yet (their names may change). */
void button_SetGroup(int group, char *button);                     /* 0x5724e0 */
void button_Reset(void);                                           /* 0x5737e0 */
void button_Init(void);                                            /* 0x570fb0 */
extern PRIMLIST g_MnuButtons;                                      /* 0xf66100 */
void button_Lock(int lock);                                        /* 0x570fe0 */
void button_Destroy(void *b);                                      /* 0x5720d0 */
int button_Parse(MNUBLOCK *b);                                     /* 0x571820 */
int button_ParseEscape(MNUBLOCK *b);                               /* 0x571dd0 */
int button_ParseEnter(MNUBLOCK *b);                                /* 0x571f40 */
void button_DestroyAll(void);                                      /* 0x5720b0 */
void button_Bind(BUTTONCB *cb);                                    /* 0x572120 */
void button_Timer(void);                                           /* 0x572620 */
int token_Parse(char *data, int size, int (*block)(MNUBLOCK *b));  /* 0x577fe0 */

/* text.c: a text of the menus ([TEXT]: WND, STRING, FONT, ALIGNMENT, X,
 * Y, WIDTH, HEIGHT, SCALE, INTENSITY; 0xd8 bytes), a string or a line of
 * text entry. */
#define PRIM_TEXT 4
typedef void (*TEXTFUNC)(void);
typedef struct TEXTPRIM {
    char name[32];
    char string[32];                    /* +0x20 */
    char font[32];                      /* +0x40 */
    char wnd[32];                       /* +0x60 */
    STRINGPRIM *str;                    /* +0x80 */
    FONTPRIM *fnt;                      /* +0x84 */
    char *text;                         /* +0x88 */
    int size;                           /* +0x8c, of the buffer */
    int unknown90;
    TEXTFUNC escape;                    /* +0x94 */
    TEXTFUNC enter;                     /* +0x98 */
    int x, y, w, h;                     /* +0x9c */
    int unknownac;
    float scale;                        /* +0xb0 */
    int intensity;                      /* +0xb4, 0x10000 is 1 */
    int align;                          /* +0xb8: 0 LEFT, 1 CENTER, 2 RIGHT, 3..5 MULTI_* */
    int state;                          /* +0xbc */
    int editing;                        /* +0xc0 */
    int entry;                          /* +0xc4, a buffer was given */
    int skip;                           /* +0xc8, the first line */
    int cursor;                         /* +0xcc */
    int sel;                            /* +0xd0, the other end of the selection */
    int unknownd4;
} TEXTPRIM;
extern PRIMLIST g_Texts;                                           /* 0xf65bc0 */
extern int g_TextBlinkTime;                                        /* 0x656f6c */
extern int g_TextBlink;                                            /* 0x656f70 */
extern char g_TextOrig[256];                                       /* 0xf659a0 */
extern int g_UndoSel;                                              /* 0xf65aa0 */
extern char g_UndoText[256];                                       /* 0xf65ac0 */
extern int g_UndoCursor;                                           /* 0xf65bcc */
extern char g_Clipboard[256];                                      /* 0xf65be0 */
void button_SetFocus(int focus);                                   /* 0x570fd0 */
void txt_Destroy(void *p);            /* an empty function: folded into 0x5382e0 */
void txt_Init(void);                                              /* 0x574240 */
void txt_Move(char *dst, char *src);                              /* 0x574260 */
void txt_DeleteSel(TEXTPRIM *t);                                  /* 0x5742c0 */
void txt_Copy(TEXTPRIM *t);                                       /* 0x574320 */
void txt_Paste(TEXTPRIM *t);                                      /* 0x574380 */
TEXTPRIM *txt_Add(TEXTPRIM *t, int type);                         /* 0x574400 */
int txt_Parse(MNUBLOCK *b);                                       /* 0x574480 */
void txt_DestroyAll(void);                                        /* 0x5747f0 */
TEXTPRIM *txt_Find(char *name);                                   /* 0x574810 */
void txt_Draw(TEXTPRIM *t);                                       /* 0x574840 */
void txt_DrawName(char *name);                                    /* 0x574a40 */
void txt_SetBuffer(char *name, char *buf, int size, TEXTFUNC enter, TEXTFUNC escape); /* 0x574aa0 */
void txt_Activate(char *name);                                    /* 0x574af0 */
void txt_End(void);                                               /* 0x574be0 */
int txt_Insert(TEXTPRIM *t, char c, int size);                    /* 0x574c40 */
void txt_Delete(TEXTPRIM *t, int key);                            /* 0x574d70 */
void txt_SaveUndo(void);                                          /* 0x574dd0 */
void txt_SetText(char *name, char *text);                         /* 0x575150 */
void txt_SetState(char *name, int state);                         /* 0x5751c0 */
int txt_IsActive(void);                                           /* 0x5751f0 */
TEXTPRIM *txt_Active(void);                                       /* 0x575200 */

/* scrollbar.c: the styles of the scroll bars ([SCROLLBAR], 0xb4 bytes: a
 * list of their own) and the scroll bars between two buttons (0xb0 bytes). */
#define PRIM_SCROLL 11
typedef int (*SCROLLFUNC)();
typedef struct SCROLLSTYLE {
    char name[32];
    char up[32];                        /* +0x20, UP_BTN */
    char down[32];                      /* +0x40, DN_BTN */
    unsigned int flags;                 /* +0x60, FLAGS: 1 NO_BORDER */
    unsigned int colour1;               /* +0x64 */
    unsigned int colour2;               /* +0x68 */
    char callback[32];                  /* +0x6c */
    char button[32];                    /* +0x8c */
    int items;                          /* +0xac */
    struct SCROLLSTYLE *next;           /* +0xb0 */
} SCROLLSTYLE;
typedef struct SCROLLPRIM {
    char name[32];
    char wnd[32];                       /* +0x20 */
    char button[32];                    /* +0x40 */
    SCROLLFUNC fn;                      /* +0x60 */
    unsigned int flags;                 /* +0x64 */
    int hidden;                         /* +0x68 */
    int x0, y0, x1, y1;                 /* +0x6c, the track */
    unsigned int border;                /* +0x7c, the colour */
    int tx, ty, tw, th;                 /* +0x80, the thumb */
    unsigned int colour;                /* +0x90, of the thumb */
    int max;                            /* +0x94, the last position */
    int items;                          /* +0x98, visible */
    int pos;                            /* +0x9c */
    int horiz;                          /* +0xa0 */
    int ext;                            /* +0xa4 */
    float step;                         /* +0xa8, pixels for a position */
    int drag;                           /* +0xac */
} SCROLLPRIM;
extern PRIMLIST g_Scrolls;                                         /* 0xf65990 */
BUTTONPRIM *button_Find(char *name);                               /* 0x5720f0 */
void hot_Layout(BUTTONPRIM *b);                                    /* 0x572ea0 */
void scroll_Init(void);                                            /* 0x575210 */
void scroll_DestroyAll(void);                                      /* 0x575230 */
SCROLLPRIM *scroll_Add(SCROLLPRIM *s, int type);                   /* 0x575270 */
int scroll_Parse(MNUBLOCK *b);                                     /* 0x5752c0 */
int scroll_Split(char *name, char *up, char *down, char *callback, char *button,
                 int *items, int *colour1, int *colour2, int *flags); /* 0x575530 */
SCROLLPRIM *scroll_Find(char *name);                               /* 0x5755d0 */
int scroll_Open(char *name, char *up, char *down, SCROLLFUNC fn, char *button,
                int items, unsigned int flags);                    /* 0x5755f0 */
void scroll_Select(char *name, int count);                         /* 0x575980 */
void scroll_Move(SCROLLPRIM *s, int delta);                        /* 0x575b20 */
void scroll_MoveEx(SCROLLPRIM *s, int delta, int notify);          /* 0x575b40 */
void scroll_Drag(char *name, int x, int y);                        /* 0x575c30 */
void scroll_SetColours(char *name, unsigned int colour, unsigned int border); /* 0x575d40 */

/* elements.c: an element of a screen ([ELEMENTS]: a string or an image
 * by its name and an index). */
#define PRIM_ELEMENT 13
typedef struct ELEMPRIM {
    char name[32];
    int type;                           /* +0x20: 0 TEXT, 1 IMAGE */
    int index;                          /* +0x24 */
    char target[32];                    /* +0x28 */
} ELEMPRIM;
extern PRIMLIST g_Elements;                                        /* 0xf65960 */
void elem_Init(void);                                              /* 0x577570 */
ELEMPRIM *elem_Add(ELEMPRIM *e, int type);                         /* 0x577590 */
int elem_Parse(MNUBLOCK *b);                                       /* 0x5775e0 */
void elem_DestroyAll(void);                                        /* 0x577740 */
char *elem_String(char *name, int index);                          /* 0x577760 */
IMAGEPRIM *elem_Image(char *name, int index);                      /* 0x5777d0 */

/* rgb.c */
typedef struct RGBPRIM {
    char name[32];
    int red, green, blue;
} RGBPRIM;
extern PRIMLIST g_Rgbs;                                            /* 0xf65940 */
void rgb_Init(void);                                               /* 0x577e20 */
RGBPRIM *rgb_Add(RGBPRIM *rgb, int unused);                        /* 0x577e40 */
int rgb_Parse(MNUBLOCK *b);                                        /* 0x577e90 */
void rgb_DestroyAll(void);                                         /* 0x577f90 */
RGBPRIM *rgb_Find(char *name);                                     /* 0x577fb0 */

#ifdef __cplusplus
}
#endif

#endif
