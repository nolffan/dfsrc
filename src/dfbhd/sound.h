/* sound.h -- the game's sound files (0x560c40..0x5637f0): the music banks
 * (SBF0) and their scripts (SCR0, a small stack machine), the script
 * debugger, the sound banks and the sound triggers.
 * These are C objects; the C++ files of the game include this header too.
 * Owner: package P11 (docs/DFBHD.md, "The shared headers").
 */

#ifndef SOUND_H
#define SOUND_H

#include "dfint.h"
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The header of a music bank file (SBF0, 0x18 bytes). */
typedef struct BANKHDR {
    int magic;                          /* +0x00, "SBF0" */
    int unknown04;
    int stereo;                         /* +0x08, 1: two blocks of samples */
    int unknown0c;
    int offset;                         /* +0x10, of the songs */
    unsigned int count;                 /* +0x14, of the songs */
} BANKHDR;

/* A song of a music bank (0x20 bytes). */
typedef struct BANKSONG {
    int unknown00[4];
    int offset;                         /* +0x10, in the file */
    int length;                         /* +0x14, bytes */
    unsigned int block;                 /* +0x18, bytes read in one step */
    unsigned int samples;               /* +0x1c */
} BANKSONG;

/* A program of a script file (all offsets are made pointers when the
 * file is loaded). */
typedef struct PROGRAM {
    int unknown00[2];
    char name[16];                      /* +0x08 */
    int localSize;                      /* +0x18, bytes */
    int globalSize;                     /* +0x1c, bytes */
    unsigned char *code;                /* +0x20 */
    unsigned char **entries;            /* +0x24, the entry points */
    int numEntries;                     /* +0x28 */
    int start;                          /* +0x2c, the first entry point */
    int *table;                         /* +0x30 */
    int tableSize;                      /* +0x34 */
    char *unknown38;                    /* +0x38 */
    int unknown3c;                      /* +0x3c, an offset in the globals */
    unsigned char *event;               /* +0x40, the code of an event */
    char *unknown44;                    /* +0x44 */
#if defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ != 4
    unsigned char *base;                /* (64-bit: the program in the file) */
#endif
} PROGRAM;

/* The start of a program in its file (op_Call's targets and the saved pc
 * count from it): the PROGRAM itself in retail's layout; on 64 bits the
 * PROGRAM is made again (LoadScript), and base is the file's. A table entry
 * (an address in the program) is there a tagged offset (VM_PROG_TAG). */
#if defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ != 4
#define PROG_BASE(p) ((p)->base)
#define VM_PROG_TAG 0x50000000
#else
#define PROG_BASE(p) ((unsigned char *)(p))
#endif

/* A native function of the scripts: it gets a pointer to the top of the
 * script stack. */
typedef int (*NATIVEFUNC)(int *sp);

/* A script file (SCR0). */
typedef struct SCRIPT {
    int magic;                          /* +0x00, "SCR0" */
    int unknown04;
    int numPrograms;                    /* +0x08 */
    PROGRAM **programs;                 /* +0x0c */
    int numNatives;                     /* +0x10 */
    char *nativeNames;                  /* +0x14, strings with a length byte */
    NATIVEFUNC *natives;                /* +0x18, found by name */
} SCRIPT;

/* A native function by name (0x24 bytes). */
typedef struct NATIVE {
    char name[32];
    NATIVEFUNC func;                    /* +0x20 */
} NATIVE;

struct VM;
typedef void (*VMFUNC)(struct VM *vm);

/* A running script (g_Vm, 0xee1260). */
typedef struct VM {
    VMFUNC func;                        /* +0x00, RunScript or a nop */
    PROGRAM *prog;                      /* +0x04 */
    char *data;                         /* +0x08, the allocation */
    int *locals;                        /* +0x0c */
    char *globals;                      /* +0x10 */
    NATIVEFUNC *natives;                /* +0x14 */
    unsigned char *pc;                  /* +0x18 */
    int entry;                          /* +0x1c */
    unsigned char event;                /* +0x20 */
} VM;

/* The saved state of the script (0x90 bytes). */
typedef struct VMSAVE {
    int size;                           /* +0x00, 0x90 */
    int count;                          /* +0x04, of locals */
    int locals[32];                     /* +0x08 */
    int pc;                             /* +0x88, from the start of the program */
    int entry;                          /* +0x8c */
} VMSAVE;

/* A sound of a sound bank (0x34 bytes). */
typedef struct SNDENTRY {
    char name[24];                      /* +0x00 */
    int offset;                         /* +0x18, in the bank file */
    int size;                           /* +0x1c */
    unsigned char unknown20;
    unsigned char flags;                /* +0x21 */
    unsigned char precache;             /* +0x22 */
    unsigned char loaded;               /* +0x23 */
    void *data;                         /* +0x24 */
    void (*done)(int arg);              /* +0x28 */
    int doneArg;                        /* +0x2c */
    DFINT id;                             /* +0x30, or the file name (1FWL banks) */
} SNDENTRY;

/* A member of a layer of a sound set (0x1c bytes). */
typedef struct SNDMEMBER {
    SNDENTRY *entry;                    /* +0x00, an index in the file */
    int volume;                         /* +0x04 */
    int volumeRange;                    /* +0x08, a random part, 0..255 */
    int params;                         /* +0x0c, the scale of the volume */
    unsigned int maxvol;                /* +0x10 */
    int unknown14[2];
} SNDMEMBER;

/* A layer of a sound set (0x30 bytes). The flags: 0x02 and 0x04 select
 * it (with g_SoundOption), 0x10 plays the members in turn, 0x80 from a
 * random start (0x100: started), else at random; 0x20 must agree with
 * g_SoundOption when the set has the flag 1; 0x40 precaches it. */
typedef struct SNDLAYER {
    unsigned short count;               /* +0x00, of members, 8 at most */
    unsigned short current;             /* +0x02 */
    unsigned short pan;                 /* +0x04, the range of the pan (16.16 distance) */
    unsigned short falloff;             /* +0x06, the range of the volume (16.16 distance) */
    unsigned int flags;                 /* +0x08, below */
    unsigned short start;               /* +0x0c, of a shuffle */
    unsigned short unknown0e;
    SNDMEMBER *members[8];              /* +0x10, offsets in the file */
} SNDLAYER;

/* A sound set (0x50 bytes). */
typedef struct SNDSET {
    int unknown00;
    char name[24];                      /* +0x04 */
    int pitch;                          /* +0x1c */
    int pitchRange;                     /* +0x20, a random part, 0..255 */
    unsigned int count;                 /* +0x24, of layers, 8 at most */
    SNDLAYER *layers[8];                /* +0x28, offsets in the file */
    int unknown48;
    int flags;                          /* +0x4c */
} SNDSET;

struct SNDBANK;
typedef void (*SNDLOADER)(SNDENTRY *e, struct SNDBANK *bank, int arg);

/* A sound bank (0xd0 bytes; the file starts with its header). */
typedef struct SNDBANK {
    int size;                           /* +0x00, of the header */
    int type;                           /* +0x04, '1FWL': the sounds are files */
    unsigned int numSounds;             /* +0x08 */
    unsigned int numTriggers;           /* +0x0c */
    int setOffset;                      /* +0x10 */
    char *names;                        /* +0x14, 1FWL: the names of the files */
    int unknown18;
    SNDENTRY *sounds;                   /* +0x1c */
    void *triggers;                     /* +0x20, 0x0c bytes each */
    int unknown24;
    unsigned int numSets;               /* +0x28 */
    int setsOffset;                     /* +0x2c */
    int unknown30;
    int unknown34;
    SNDSET *sets;                       /* +0x38 */
    char name[0x84];                    /* +0x3c */
    unsigned int minLevel;              /* +0xc0, the quietest sound that plays */
    int heap;                           /* +0xc4 */
    int loaded;                         /* +0xc8 */
    SNDLOADER loader;                   /* +0xcc */
} SNDBANK;

#define BANK_FILES 0x4c574631           /* '1FWL' */

/* sndbank.c: the music banks and the script machine */
int OpenBank(char *name, char *script);                            /* 0x560c40 */
int PlayMusic(char *name, char *script, char *program);            /* 0x560d70 */
void MusicEvent(int event);                                        /* 0x560e00 */
void SelectSong(unsigned int song);                                /* 0x560e10 */
int StreamMusic(void);                                             /* 0x560eb0 */
int UpdateMusic(void);                                             /* 0x561040 */
int StopMusic(void);                                               /* 0x561070 */
int CloseBank(void);                                               /* 0x5610b0 */
void SaveMusic(VMSAVE *save);                                      /* 0x5610f0 */
void LoadMusic(VMSAVE *save);                                      /* 0x561100 */
void SetMusicVolume(int volume);                                   /* 0x561110 */
void SetMusicVar(int var, int val);                                /* 0x561140 */
int *GetMusicVar(int var);                                         /* 0x561160 */
void PlaySong(int song);                                           /* 0x561180 */
NATIVEFUNC FindNative(char *name);                                 /* 0x561310 */
SCRIPT *LoadScript(char *name);                                    /* 0x561380 */
void FreeScript(void);                                             /* 0x5614a0 */
void FixProgram(PROGRAM *prog);                                    /* 0x5614c0 */
void StartScript(char *program);                                   /* 0x561550 */
void StopScript(void);                                             /* 0x561570 */
void StepScript(void);                                             /* 0x561580 */
void InitVm(VM *vm, char *program);                                /* 0x561590 */
void FreeVm(VM *vm);                                               /* 0x561690 */
void SaveVm(VMSAVE *save);                                         /* 0x5616c0 */
void LoadVm(VMSAVE *save);                                         /* 0x561750 */
void SetVmVar(int var, int val);                                   /* 0x5617b0 */
void VmEvent(char event);                                          /* 0x5617d0 */
int *GetVmVar(int var);                                            /* 0x5617f0 */
void SetNatives(NATIVE *natives, int count);                       /* 0x561810 */
void RunScript(VM *vm);                                            /* 0x561830 */

/* snddebug.c: the script debugger */
void ScriptTrace(unsigned char *pc, VM *vm);                       /* 0x561eb0 */

/* snddebug.c: the end of a played sound */
extern int g_SoundDoneSet;                                         /* 0xe93700 */
void SoundDone(SNDENTRY *e);                                       /* 0x562500 */
void SoundDoneCallback(SNDENTRY *e);                               /* 0x562550 */
void InitSoundDone(void);                                          /* 0x562570 */

/* sndtrig.c: the sound banks and the sound sets */
int OpenSoundBank(char *name, SNDBANK *bank, int heap);            /* 0x5625a0 */
int LoadSoundBank(char *name, char *bank);                         /* 0x5626e0 */
void CloseSoundBank(SNDBANK *bank);                                /* 0x562700 */
void FreeSoundBank(char *bank);                                    /* 0x5627a0 */
SNDENTRY *FindSound(char *name, SNDBANK *bank);                    /* 0x562800 */
void LoadBankSound(SNDENTRY *e, SNDBANK *bank, int arg);           /* 0x562850 */
void LoadFileSound(SNDENTRY *e, SNDBANK *bank, int arg);           /* 0x5628e0 */
void LoadSound(SNDENTRY *e, SNDBANK *bank, int arg);               /* 0x562910 */
void *GetSound(char *name, SNDBANK *bank);                         /* 0x562930 */
int GetSoundFlags(char *name, SNDBANK *bank);                      /* 0x5629d0 */
int SetSoundOption(int value);                                     /* 0x562a30 */
SNDSET *FindSoundSet(char *name, SNDBANK *bank);                   /* 0x562a40 */
void *PickSetSound(SNDSET *set, int *volume, int *params, int *pan); /* 0x562a90 */
int PlayBankSound(SNDSET *set, int *params, SNDBANK *bank);        /* 0x562cf0 */
int PrecacheSoundSet(SNDSET *set, SNDBANK *bank);                  /* 0x563140 */
int PlaySoundSet(char *name, void *params, SNDBANK *bank);         /* 0x563210 */
void LoadSoundSets(SNDBANK *bank);                                 /* 0x563280 */
void FreeSoundSets(SNDBANK *bank);                                 /* 0x5635d0 */
void UnloadSoundSets(SNDBANK *bank);                               /* 0x5636c0 */

/* The empty function of the game (folded by the link). */
void ScriptNop(VM *vm);                                            /* 0x5382e0 */

/* The mixer of the C library (assembly, _text). */
void mix_Reset(void);                                              /* 0x605320 */
void mix_Mono(void);              /* 0x605353: esi samples, ecx count */
void mix_Stereo(void);            /* 0x60553d: esi, ecx, ebx */
unsigned int mix_Queued(void);                                     /* 0x605606 */
void SoundDoneThunk(void);        /* 0x610000 (_TEXT): calls SoundDoneCallback */

#ifdef __cplusplus
}
#endif

#endif
