/* sndbank.c -- the music of the game: the music banks (SBF0 files: songs
 * of raw samples that are streamed to the mixer) and the scripts that
 * choose the songs (SCR0 files: programs of a small stack machine, with
 * the native functions GEcho, GGRnd, GSV, GSDV, GFB, FSet, FClear, FIsSet
 * and FIsClear).
 * Reconstructed for dfsrc from dfbhd.exe (0x560c40..0x561eb0). A C object,
 * compiled /O2 only (no /Oy-, /Ob2 or /G6): only the functions with an
 * __asm block have a frame pointer. One object, not two: the opcode table
 * (0x65585c) is in .data between "SBF0" and "SCR0", which LoadScript
 * uses. The script machine is assembly in the source: its opcodes are
 * naked functions that keep the program counter in esi, the stack in ebp
 * and the call stack in edi, and return the end of the step in the carry
 * flag.
 */

#include <windows.h>
#include <string.h>
#include "nlib.h"
#include "sound.h"
#include "mixc.h"

/* The natives of the scripts. */
void GEcho(int *sp);
int GGRnd(int *sp);
void GSV(int *sp);
void GSDV(int *sp);
void GFB(int *sp);
int FSet(int *sp);
int FClear(int *sp);
int FIsSet(int *sp);
int FIsClear(int *sp);

NATIVE g_Natives[] = {                                             /* 0x655700 */
    { "GEcho", (NATIVEFUNC)GEcho },
    { "GGRnd", GGRnd },
    { "GSV", (NATIVEFUNC)GSV },
    { "GSDV", (NATIVEFUNC)GSDV },
    { "GFB", (NATIVEFUNC)GFB },
    { "FSet", FSet },
    { "FClear", FClear },
    { "FIsSet", FIsSet },
    { "FIsClear", FIsClear },
};
int g_NumNatives = 8;                                              /* 0x655844 */
char g_BankMagic[8] = "SBF0";                                      /* 0x655848 */
unsigned int g_RandSeed = 0xbabeface;                              /* 0x655850 */

/* The bank. */
HANDLE g_BankFile;                                                 /* 0xf64400 */
int g_MusicOn;                                                     /* 0xf64404 */
int g_BankOpen;                                                    /* 0xf64408 */
BANKHDR g_BankHdr;                                                 /* 0xf643e0 */
BANKSONG g_Songs[1024];                                            /* 0xee32c0 */
BANKSONG *g_Song;                                                  /* 0xf6440c */
unsigned int g_SongBlock;                                          /* 0xf64410 */
int g_SongLeft;                                                    /* 0xf64414 */
unsigned int g_SamplesLeft;                                        /* 0xf64418 */
unsigned int g_BlockSamples;                                       /* 0xf6441c */
int g_SongNum;                                                     /* 0xf64420 */
int g_MusicVolume;                                                 /* 0xf64424, 16.16 */
int g_Fade;                                                        /* 0xf64428, 16.16 */
int g_FadeTarget;                                                  /* 0xf6442c */
int g_FadeStep;                                                    /* 0xf64430 */
int g_VolumeDecay;                                                 /* 0xf64434 */
int g_SongPos;                                                     /* 0xf632c0 */
char g_SongData[0x1100];                                           /* 0xf632e0 */

/* The hooks of the game. */
void (*g_SongHook)(int song, BANKSONG *s);                         /* 0xf64438 */
void (*g_EchoHook)(int value);                                     /* 0xf6443c */
int (*g_PlayHook)(char *name, char *script, char *program);        /* 0xf64440 */
int (*g_StopHook)(void);                                           /* 0xf64444 */
int (*g_UpdateHook)(void);                                         /* 0xf64448 */

/* The script. */
SCRIPT *g_Script;                                                  /* 0xee1238 */
int g_ScriptSize;                                                  /* 0xee1284 */
char g_ScriptName[260];                                            /* 0xee1120 */
NATIVE *g_NativeList;                                              /* 0xee123c */
int g_NumNativeList;                                               /* 0xee22a0 */
VM g_Vm;                                                           /* 0xee1260 */

/* 0x560c40: opens a music bank and loads its script. */
int OpenBank(char *name, char *script)
{
    DWORD read;
    unsigned int i;

    if (g_MusicOn) {
        StopMusic();
        g_MusicOn = 0;
    }
    if (g_BankOpen) {
        CloseBank();
        g_MusicOn = 0;
    }
    if (!g_SndOn)
        return 0;
    g_BankFile = CreateFile(name, GENERIC_READ, 0, NULL, OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (g_BankFile == INVALID_HANDLE_VALUE)
        return 0;
    SetNatives(g_Natives, g_NumNatives);
    if (!LoadScript(script))
        return 0;
    ReadFile(g_BankFile, &g_BankHdr, sizeof(g_BankHdr), &read, NULL);
    if (g_BankHdr.magic != *(int *)g_BankMagic)
        return 0;
    SetFilePointer(g_BankFile, g_BankHdr.offset, NULL, FILE_BEGIN);
    for (i = 0; i < g_BankHdr.count; i++)
        if (!ReadFile(g_BankFile, &g_Songs[i], sizeof(BANKSONG), &read, NULL))
            return 0;
    g_BankOpen = 1;
    return 1;
}

/* 0x560d70: opens a bank and starts a program of its script.
 * near: retail compares the result of OpenBank with the zero register
 * (cmp esi,eax) and loads 0 again for the return; this gives test.
 * Tried: == 0, == 0L, a local ok returned at the end, a switch with one
 * case 0. Wave 3: `if (OpenBank()) { ...; ret = 1; } else ret = 0;
 * return ret;` gives retail's size and the second load of 0, but test and
 * the failure block last; the same in the else branch of the hook test,
 * a compare with a local that is 0 (the else-zero form), a local for the
 * result, and a compare with a copy of the hook give test. */
int PlayMusic(char *name, char *script, char *program)
{
    if (g_PlayHook)
        return g_PlayHook(name, script, program);
    if (!OpenBank(name, script))
        return 0;
    StartScript(program);
    g_MusicOn = 1;
    g_SongLeft = 0;
    g_SamplesLeft = 0;
    g_MusicVolume = 0xff0000;
    g_Fade = 0xff0000;
    g_FadeTarget = 0xff0000;
    g_FadeStep = 0;
    g_VolumeDecay = 0;
    mix_Reset();
    return 1;
}

/* 0x560e00 */
void MusicEvent(int event)
{
    VmEvent((char)event);
}

/* 0x560e10: starts a song of the bank. */
void SelectSong(unsigned int song)
{
    BANKSONG *s;
    int pos;

    if (song >= g_BankHdr.count)
        song = 0;
    s = &g_Songs[song];
    g_Song = s;
    g_SongBlock = s->block;
    g_SongLeft = s->length;
    g_SamplesLeft = s->samples;
    g_BlockSamples = 0xfe4;
    if (g_SongBlock & 0xffff0000) {
        g_SongLeft = 0;
        g_SamplesLeft = 0;
        return;
    }
    g_FadeStep = (g_FadeTarget - g_Fade) / (g_SongLeft / (int)g_SongBlock);
    pos = s->offset;
    SetFilePointer(g_BankFile, pos, NULL, FILE_BEGIN);
    g_SongPos = pos;
}

/* 0x560eb0: gives the next block of the song to the mixer. */
int StreamMusic(void)
{
    DWORD read;
    char *right;
    char *left;
    char *data;

    if (g_MusicOn) {
        if (g_SongLeft <= 0) {
            StepScript();
            return 0;
        }
        if (mix_Queued() >= 7)
            return 1;
        if (ReadFile(g_BankFile, g_SongData, g_SongBlock, &read, NULL)) {
            right = g_SongData;
            if (g_BankHdr.stereo != 1) {
                /* the product loads its right operand first */
                snd_SetVolume(((g_Fade >> 16) * (g_MusicVolume >> 16)) >> 8);
#ifdef DFSRC_MODERN
                mixc_Mono(right, g_BlockSamples > g_SamplesLeft ? g_SamplesLeft : g_BlockSamples);
#else
                __asm {
                    pushad
                    mov ecx, g_BlockSamples
                    mov esi, right
                    cmp ecx, g_SamplesLeft
                    jbe mono
                    mov ecx, g_SamplesLeft
                mono:
                    call mix_Mono
                    popad
                }
#endif
            } else {
                right = ((char **)g_SongData)[1];
                left = ((char **)g_SongData)[0];
                data = g_SongData + 8;
                snd_SetVolume(((g_MusicVolume >> 16) * (g_Fade >> 16)) >> 8);
#ifdef DFSRC_MODERN
                mixc_Stereo(data, (unsigned long)left, (unsigned long)right);
#else
                __asm {
                    pushad
                    mov esi, data
                    mov ecx, left
                    mov ebx, right
                    call mix_Stereo
                    popad
                }
#endif
            }
            g_SongLeft -= g_SongBlock;
            g_SamplesLeft -= g_BlockSamples;
            g_Fade += g_FadeStep;
            if (g_Fade < 0)
                g_Fade = 0;
            else if (g_Fade > 0xff0000)
                g_Fade = 0xff0000;
            if (g_VolumeDecay) {
                g_MusicVolume -= g_VolumeDecay;
                if (g_MusicVolume < 0)
                    g_MusicVolume = 0;
            }
        }
    }
    return 0;
}

/* 0x561040 */
int UpdateMusic(void)
{
    int i;

    if (g_UpdateHook)
        return g_UpdateHook();
    for (i = 0; i < 7; i++)
        if (StreamMusic())
            break;
    return 0;
}

/* 0x561070 */
int StopMusic(void)
{
    if (g_StopHook)
        return g_StopHook();
    if (g_MusicOn) {
        g_MusicOn = 0;
        mix_Reset();
        StopScript();
        return 1;
    }
    return 0;
}

/* 0x5610b0 */
int CloseBank(void)
{
    if (g_MusicOn)
        StopMusic();
    if (g_BankOpen) {
        FreeScript();
        g_BankOpen = 0;
        return CloseHandle(g_BankFile);
    }
    return 0;
}

/* 0x5610f0 */
void SaveMusic(VMSAVE *save)
{
    SaveVm(save);
}

/* 0x561100 */
void LoadMusic(VMSAVE *save)
{
    LoadVm(save);
}

/* 0x561110: the volume of the music, 0..255. */
void SetMusicVolume(int volume)
{
    if (volume < 0)
        volume = 0;
    else if (volume > 255)
        volume = 255;
    g_MusicVolume = volume << 16;
}

/* 0x561140 */
void SetMusicVar(int var, int val)
{
    if (g_MusicOn)
        SetVmVar(var, val);
}

/* 0x561160 */
int *GetMusicVar(int var)
{
    if (!g_MusicOn)
        return 0;
    return GetVmVar(var);
}

/* 0x561180: the script starts a song. */
void PlaySong(int song)
{
    SelectSong(song);
    g_SongNum = song;
    if (g_SongHook)
        g_SongHook(song, g_Song);
}

/* 0x5611b0: GEcho(value) gives a value to the game. */
void GEcho(int *sp)
{
    if (g_EchoHook)
        g_EchoHook(*sp);
}

/* 0x5611d0: GSV(volume) sets the fade and its target. */
void GSV(int *sp)
{
    int v = *sp;

    if (v < 0)
        v = 0;
    else if (v > 255)
        v = 255;
    g_Fade = v << 16;
    g_FadeTarget = v << 16;
}

/* 0x561210: GSDV(volume) sets the target of the fade. */
void GSDV(int *sp)
{
    int v = *sp;

    if (v < 0)
        v = 0;
    else if (v > 255)
        v = 255;
    g_FadeTarget = v << 16;
}

/* 0x561240: GFB() ends the song. */
void GFB(int *sp)
{
    g_SongLeft = 0;
}

/* 0x561250: GGRnd(lo, hi) gives a random number lo..hi. */
__declspec(naked) int GGRnd(int *sp)
{
    __asm {
        push ebp
        mov ebp, [esp+8]
        mov ebx, [ebp-4]
        mov ecx, [ebp]
        mov eax, g_RandSeed
        rol eax, 11
        add eax, g_RandSeed
        rol eax, 2
        mov g_RandSeed, eax
        sub ecx, ebx
        xor edx, edx
        inc ecx
        je zero
        and eax, 0xffff
        idiv ecx
    zero:
        lea eax, [ebx+edx]
        pop ebp
        ret
    }
}

/* 0x561290: FSet(flags, mask) */
__declspec(naked) int FSet(int *sp)
{
    __asm {
        push ebp
        mov ebp, [esp+8]
        mov ebx, [ebp]
        mov ecx, [ebp-4]
        mov eax, [ebx]
        or eax, ecx
        mov [ebx], eax
        pop ebp
        ret
    }
}

/* 0x5612b0: FClear(flags, mask) */
__declspec(naked) int FClear(int *sp)
{
    __asm {
        push ebp
        mov ebp, [esp+8]
        mov ebx, [ebp]
        mov ecx, [ebp-4]
        mov eax, [ebx]
        not ecx
        and eax, ecx
        mov [ebx], eax
        pop ebp
        ret
    }
}

/* 0x5612d0: FIsSet(flags, mask) */
__declspec(naked) int FIsSet(int *sp)
{
    __asm {
        push ebp
        mov ebp, [esp+8]
        mov ebx, [ebp]
        mov ecx, [ebp-4]
        mov eax, [ebx]
        and eax, ecx
        cmp eax, ecx
        je yes
        xor eax, eax
        pop ebp
        ret
    yes:
        mov eax, -1
        pop ebp
        ret
    }
}

/* 0x5612f0: FIsClear(flags, mask) */
__declspec(naked) int FIsClear(int *sp)
{
    __asm {
        push ebp
        mov ebp, [esp+8]
        mov ebx, [ebp]
        mov ecx, [ebp-4]
        mov eax, [ebx]
        and eax, ecx
        je yes
        xor eax, eax
        pop ebp
        ret
    yes:
        mov eax, -1
        pop ebp
        ret
    }
}

/* 0x561310 */
NATIVEFUNC FindNative(char *name)
{
    int i;

    for (i = 0; i < g_NumNativeList; i++)
        if (!strcmp(g_NativeList[i].name, name))
            return g_NativeList[i].func;
    return 0;
}

/* 0x561380: loads a script and makes its offsets pointers. */
SCRIPT *LoadScript(char *name)
{
    int base;
    PROGRAM **prog;
    char *s;
    NATIVEFUNC *native;
    int i;

    g_Script = 0;
    strcpy(g_ScriptName, name);
    if (!file_ExistsEx(name))
        return 0;
    g_ScriptSize = file_FileSizeEx(name);
    g_Script = file_LoadFileEx(name);
    if (!g_Script)
        return 0;
    if (g_Script->magic != *(int *)"SCR0") {
        fmem_Free(g_Script);
        g_Script = 0;
        return 0;
    }
    base = (int)g_Script;
    g_Script->programs = (PROGRAM **)((int)g_Script->programs + base);
    prog = g_Script->programs;
    for (i = 0; i < g_Script->numPrograms; i++) {
        *prog = (PROGRAM *)((int)*prog + base);
        FixProgram(*prog);
        prog++;
    }
    if (g_Script->numNatives) {
        g_Script->nativeNames = (char *)((int)g_Script->nativeNames + base);
        g_Script->natives = (NATIVEFUNC *)((int)g_Script->natives + base);
        s = g_Script->nativeNames;
        native = g_Script->natives;
        for (i = 0; i < g_Script->numNatives; i++) {
            *native = FindNative(s + 1);
            s += *s;
            native++;
        }
    }
    return g_Script;
}

/* 0x5614a0 */
void FreeScript(void)
{
    if (g_Script) {
        fmem_Free(g_Script);
        g_Script = 0;
    }
}

/* 0x5614c0: makes the offsets of a program pointers. An entry point of 0
 * does not move the pointer: the next entries are not made pointers
 * (docs/RETAIL_BUGS.md).
 * near: retail loads table, code and entries in this order; all six
 * orders of the three statements give another schedule; so do the
 * forms (T)((int)f + (int)prog), (T)((char *)prog + (int)f), a local
 * base, and the assignment of entry before or after the three ifs. */
void FixProgram(PROGRAM *prog)
{
    unsigned char **entry;
    int *p;
    int i;

    *(char **)&prog->table += (int)prog;
    prog->code += (int)prog;
    *(char **)&prog->entries += (int)prog;
    entry = prog->entries;
    if (prog->unknown38)
        prog->unknown38 += (int)prog;
    if (prog->event)
        prog->event += (int)prog;
    if (prog->unknown44)
        prog->unknown44 += (int)prog;
    for (i = 0; i < prog->numEntries; i++) {
#ifdef DFSRC_MODERN
        /* each entry, also after an entry of 0 (RETAIL_BUGS.md) */
        if (*entry)
            *entry += (int)prog;
        entry++;
#else
        if (*entry) {
            *entry += (int)prog;
            entry++;
        }
#endif
    }
    p = prog->table;
    for (i = 0; i < prog->tableSize; i++) {
        *p++ += (int)prog;
    }
}

/* 0x561550 */
void StartScript(char *program)
{
    InitVm(&g_Vm, program);
}

/* 0x561570 */
void StopScript(void)
{
    FreeVm(&g_Vm);
}

/* 0x561580 */
void StepScript(void)
{
    RunScript(&g_Vm);
}

/* 0x561590: starts a program of the script (the first one if the name is
 * not found). */
void InitVm(VM *vm, char *program)
{
    int count;
    PROGRAM *prog;
    int i;
    int size;
    char *data;

    vm->func = ScriptNop;
    count = g_Script->numPrograms;
    if (count) {
        for (i = 0; i < count; i++) {
            prog = g_Script->programs[i];
            if (prog && !strcmp(prog->name, program))
                goto found;
        }
        prog = g_Script->programs[0];
    found:
        vm->prog = prog;
        size = prog->localSize + prog->globalSize;
        data = fmem_AllocNamed(size, 4, 0, "Script Data Block");
        memset(data, 0, size);
        vm->data = data;
        vm->locals = (int *)data;
        vm->globals = data + prog->localSize;
        vm->natives = g_Script->natives;
        vm->entry = prog->start;
        vm->pc = prog->entries[prog->start];
        vm->func = RunScript;
    }
}

/* 0x561690 */
void FreeVm(VM *vm)
{
    if (vm->data)
        fmem_Free(vm->data);
    vm->prog = 0;
    vm->locals = 0;
    vm->globals = 0;
    vm->pc = 0;
    vm->entry = 0;
    vm->func = 0;
}

/* 0x5616c0: saves the locals (at most 32) and the place of the script. */
void SaveVm(VMSAVE *save)
{
    PROGRAM *prog = g_Vm.prog;

    if (save) {
        memset(save, 0, sizeof(VMSAVE));
        save->size = sizeof(VMSAVE);
        if (prog) {
            save->count = prog->localSize / 4;
            if (save->count > 32)
                save->count = 32;
            memcpy(save->locals, g_Vm.locals, save->count * 4);
            save->pc = g_Vm.pc - (unsigned char *)g_Vm.prog;
            save->entry = g_Vm.entry;
        }
    }
}

/* 0x561750 */
void LoadVm(VMSAVE *save)
{
    PROGRAM *prog = g_Vm.prog;
    int n;
    int max;

    if (save && save->size == sizeof(VMSAVE) && prog) {
        max = prog->localSize / 4;
        n = save->count;
        if (n > max)
            n = max;
        memcpy(g_Vm.locals, save->locals, n * 4);
        g_Vm.pc = (unsigned char *)g_Vm.prog + save->pc;
        g_Vm.entry = save->entry;
    }
}

/* 0x5617b0 */
void SetVmVar(int var, int val)
{
    if (g_Vm.locals)
        g_Vm.locals[var] = val;
}

/* 0x5617d0 */
void VmEvent(char event)
{
    if (g_Vm.prog) {
        g_Vm.event = event;
        RunScript(&g_Vm);
    }
}

/* 0x5617f0 */
int *GetVmVar(int var)
{
    if (g_Vm.locals)
        return &g_Vm.locals[var];
    return 0;
}

/* 0x561810 */
void SetNatives(NATIVE *natives, int count)
{
    g_NativeList = natives;
    g_NumNativeList = count;
}

/* The script machine. In the opcodes: esi is the program counter, ebp the
 * top of the stack (one past the last value), edi the call stack. The
 * carry flag ends the step. */

void op_Nop(void);
void op_PushByte(void);
void op_PushInt(void);
void op_PushLocal(void);
void op_PushGlobal(void);
void op_PushLocalAddr(void);
void op_PushGlobalAddr(void);
void op_PushTable(void);
void op_PopLocal(void);
void op_PopGlobal(void);
void op_PopLocalBlock(void);
void op_PopGlobalBlock(void);
void op_PushVm(void);
void op_Clear(void);
void op_Add(void);
void op_Sub(void);
void op_Mul(void);
void op_Div(void);
void op_Mod(void);
void op_LogAnd(void);
void op_LogOr(void);
void op_And(void);
void op_Or(void);
void op_Xor(void);
void op_Neg(void);
void op_Not(void);
void op_Shl(void);
void op_Shr(void);
void op_LogNot(void);
void op_Eq(void);
void op_Ne(void);
void op_Ge(void);
void op_Le(void);
void op_Gt(void);
void op_Lt(void);
void op_IncLocal(void);
void op_DecLocal(void);
void op_IncGlobal(void);
void op_DecGlobal(void);
void op_Jump(void);
void op_JumpFalse(void);
void op_JumpTrue(void);
void op_CallFunc(void);
void op_Call(void);
void op_Switch(void);
void op_PopArgs(void);
void op_Return(void);
void op_End(void);
void op_Goto(void);
void op_PlaySongW(void);
void op_PlaySongB(void);
void op_Restart(void);
void op_Native(void);

void (*g_Ops[65])(void) = {                                       /* 0x65585c */
    op_Nop, op_PushByte, op_PushInt, op_PushLocal,
    op_PushGlobal, op_PushLocalAddr, op_PushGlobalAddr, op_PushTable,
    op_PopLocal, op_PopGlobal, op_PopLocalBlock, op_PopGlobalBlock,
    op_PushVm, op_Nop, op_Nop, op_Clear,
    op_Add, op_Sub, op_Mul, op_Div,
    op_Mod, op_LogAnd, op_LogOr, op_And,
    op_Or, op_Xor, op_Neg, op_Not,
    op_Shl, op_Shr, op_LogNot, op_Nop,
    op_Eq, op_Ne, op_Ge, op_Le,
    op_Gt, op_Lt, op_Nop, op_Nop,
    op_IncLocal, op_DecLocal, op_IncGlobal, op_DecGlobal,
    op_Nop, op_Nop, op_Nop, op_Nop,
    op_Jump, op_JumpFalse, op_JumpTrue, op_CallFunc,
    op_Call, op_Switch, op_Nop, op_Nop,
    op_PopArgs, op_Return, op_End, op_Goto,
    op_Nop, op_PlaySongW, op_PlaySongB, op_Restart,
    op_Native,
};

/* The state of the machine while a script runs. */
int g_VmStack[1024];                                               /* 0xee22c0 */
unsigned char *g_VmCalls[1024];                                    /* 0xee12a0 */
int *g_VmStackBase = g_VmStack;                                    /* 0x655854 */
unsigned char **g_VmCallBase = g_VmCalls;                          /* 0x655858 */
int (*g_ScriptFuncs[32])(void);                                    /* 0xee1080 */
VM *g_CurVm;                                                       /* 0xee1224 */
unsigned char *g_VmPc;                                             /* 0xee1228 */
unsigned char *g_CaseEnd;                                          /* 0xee122c */
int *g_VmLocals;                                                   /* 0xee1230 */
int g_VmLocalsChanged;                                             /* 0xee1234 */
unsigned char *g_SwitchPc;                                         /* 0xee1240 */
int g_VmTrace;                                                     /* 0xee1288 */
char *g_VmGlobals;                                                 /* 0xee1100 */
unsigned char *g_VmStartPc;                                        /* 0xee22a4 */
int g_VmSteps;                                                     /* 0xee22a8 */
PROGRAM *g_VmProg;                                                 /* 0xee22ac */

void RunSteps(void);

/* 0x561830: runs the script until it ends a step (32 opcodes at most). A
 * pending event pushes the event and calls the event code of the
 * program. */
void RunScript(VM *vm)
{
    g_CurVm = vm;
    g_VmLocals = vm->locals;
    g_VmGlobals = vm->globals;
    g_VmProg = vm->prog;
    g_VmStartPc = vm->pc;
    __asm {
        pushad
        mov esi, g_CurVm
        mov edi, g_VmCallBase
        mov ebp, g_VmStackBase
        movzx eax, byte ptr [esi+20h]
        test eax, eax
        je noevent
        mov byte ptr [esi+20h], 0
        mov edx, [esi+18h]
        mov [edi], edx
        add edi, 4
        mov [ebp], eax
        xor ebx, ebx
        mov [ebp+4], ebx
        add ebp, 8
        mov ecx, g_VmProg
        mov esi, [ecx+40h]
        test esi, esi
        jne run
    noevent:
        mov esi, [esi+18h]
    run:
        call RunSteps
        mov eax, g_CurVm
        mov [eax+18h], esi
        popad
    }
}

/* 0x5618c0 */
__declspec(naked) void RunSteps(void)
{
    __asm {
        mov g_VmSteps, 32
    next:
        mov g_VmPc, esi
        test g_VmTrace, 0FFFFFFFFh
        je run
        pushad
        push g_CurVm
        push esi
        call ScriptTrace
        add esp, 8
        popad
    run:
        movzx eax, byte ptr [esi]
        inc esi
        call g_Ops[eax*4]
        jc done
        dec g_VmSteps
        jg next
        cmp ebp, g_VmStackBase
        jne next
    done:
        ret
    }
}

/* 0x561910 */
__declspec(naked) void op_Nop(void)
{
    __asm {
        clc
        ret
    }
}

/* 0x561920 */
__declspec(naked) void op_PushByte(void)
{
    __asm {
        movzx eax, byte ptr [esi]
        inc esi
        mov [ebp], eax
        add ebp, 4
        clc
        ret
    }
}

/* 0x561930 */
__declspec(naked) void op_PushInt(void)
{
    __asm {
        mov eax, [esi]
        add esi, 4
        mov [ebp], eax
        add ebp, 4
        clc
        ret
    }
}

/* 0x561940 */
__declspec(naked) void op_PushLocal(void)
{
    __asm {
        mov edx, g_VmLocals
        movzx eax, byte ptr [esi]
        inc esi
        mov ebx, [edx+eax]
        mov [ebp], ebx
        add ebp, 4
        clc
        ret
    }
}

/* 0x561960 */
__declspec(naked) void op_PushGlobal(void)
{
    __asm {
        mov edx, g_VmGlobals
        movzx eax, byte ptr [esi]
        inc esi
        mov ebx, [edx+eax]
        mov [ebp], ebx
        add ebp, 4
        clc
        ret
    }
}

/* 0x561980: the operand has two bytes; only the first one is used. */
__declspec(naked) void op_PushLocalAddr(void)
{
    __asm {
        movzx eax, byte ptr [esi]
        inc esi
        inc esi
        add eax, g_VmLocals
        mov [ebp], eax
        add ebp, 4
        clc
        ret
    }
}

/* 0x5619a0 */
__declspec(naked) void op_PushGlobalAddr(void)
{
    __asm {
        movzx eax, byte ptr [esi]
        inc esi
        inc esi
        add eax, g_VmGlobals
        mov [ebp], eax
        add ebp, 4
        clc
        ret
    }
}

/* 0x5619c0 */
__declspec(naked) void op_PushTable(void)
{
    __asm {
        mov edx, g_VmProg
        mov ecx, [edx+30h]
        movzx eax, byte ptr [esi]
        inc esi
        mov ebx, [ecx+eax*4]
        mov [ebp], ebx
        add ebp, 4
        clc
        ret
    }
}

/* 0x5619e0 */
__declspec(naked) void op_PopLocal(void)
{
    __asm {
        mov ebx, [ebp-4]
        mov edx, g_VmLocals
        movzx eax, byte ptr [esi]
        inc esi
        mov [edx+eax], ebx
        sub ebp, 4
        mov g_VmLocalsChanged, 1
        clc
        ret
    }
}

/* 0x561a00 */
__declspec(naked) void op_PopGlobal(void)
{
    __asm {
        mov ebx, [ebp-4]
        mov edx, g_VmGlobals
        movzx eax, byte ptr [esi]
        inc esi
        mov [edx+eax], ebx
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561a20: copies a block from the address on the stack. */
__declspec(naked) void op_PopLocalBlock(void)
{
    __asm {
        mov ebx, [ebp-4]
        sub ebp, 4
        movzx edx, byte ptr [esi]
        add edx, g_VmLocals
        movzx ecx, byte ptr [esi+1]
        add esi, 2
    copy:
        mov eax, [ebx+ecx-4]
        mov [edx+ecx-4], eax
        sub ecx, 4
        jg copy
        mov g_VmLocalsChanged, 1
        clc
        ret
    }
}

/* 0x561a50 */
__declspec(naked) void op_PopGlobalBlock(void)
{
    __asm {
        mov ebx, [ebp-4]
        sub ebp, 4
        movzx edx, byte ptr [esi]
        add edx, g_VmGlobals
        movzx ecx, byte ptr [esi+1]
        add esi, 2
    copy:
        mov eax, [ebx+ecx-4]
        mov [edx+ecx-4], eax
        sub ecx, 4
        jg copy
        clc
        ret
    }
}

/* 0x561a80 */
__declspec(naked) void op_PushVm(void)
{
    __asm {
        mov eax, g_CurVm
        mov [ebp], eax
        add ebp, 4
        clc
        ret
    }
}

/* 0x561a90 */
__declspec(naked) void op_Clear(void)
{
    __asm {
        mov ebp, g_VmStackBase
        clc
        ret
    }
}

/* 0x561aa0 */
__declspec(naked) void op_Add(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ebx, [ebp-4]
        add eax, ebx
        mov [ebp-8], eax
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561ab0 */
__declspec(naked) void op_Sub(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ebx, [ebp-4]
        sub eax, ebx
        mov [ebp-8], eax
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561ac0 */
__declspec(naked) void op_Mul(void)
{
    __asm {
        mov eax, [ebp-8]
        imul eax, [ebp-4]
        mov [ebp-8], eax
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561ad0 */
__declspec(naked) void op_Div(void)
{
    __asm {
        mov eax, [ebp-8]
        cdq
        idiv dword ptr [ebp-4]
        mov [ebp-8], eax
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561ae0 */
__declspec(naked) void op_Mod(void)
{
    __asm {
        mov eax, [ebp-8]
        cdq
        idiv dword ptr [ebp-4]
        mov [ebp-8], edx
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561af0: the truth values are made in ecx and edx and then not used:
 * the result is the bitwise and (docs/RETAIL_BUGS.md). */
__declspec(naked) void op_LogAnd(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ebx, [ebp-4]
        xor ecx, ecx
        xor edx, edx
        test eax, eax
        je a0
        dec ecx
    a0:
        test ebx, ebx
        je b0
        dec edx
    b0:
#ifdef DFSRC_MODERN
        and ecx, edx      /* the truth values, -1 or 0 (RETAIL_BUGS.md) */
        mov [ebp-8], ecx
#else
        and eax, ebx
        mov [ebp-8], eax
#endif
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561b10: as op_LogAnd, the result is the bitwise or. */
__declspec(naked) void op_LogOr(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ebx, [ebp-4]
        xor ecx, ecx
        xor edx, edx
        test eax, eax
        je a0
        dec ecx
    a0:
        test ebx, ebx
        je b0
        dec edx
    b0:
#ifdef DFSRC_MODERN
        or ecx, edx      /* the truth values, -1 or 0 (RETAIL_BUGS.md) */
        mov [ebp-8], ecx
#else
        or eax, ebx
        mov [ebp-8], eax
#endif
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561b30 */
__declspec(naked) void op_And(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ebx, [ebp-4]
        and eax, ebx
        mov [ebp-8], eax
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561b40 */
__declspec(naked) void op_Or(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ebx, [ebp-4]
        or eax, ebx
        mov [ebp-8], eax
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561b50 */
__declspec(naked) void op_Xor(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ebx, [ebp-4]
        xor eax, ebx
        mov [ebp-8], eax
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561b60 */
__declspec(naked) void op_Neg(void)
{
    __asm {
        mov eax, [ebp-4]
        neg eax
        mov [ebp-4], eax
        clc
        ret
    }
}

/* 0x561b70 */
__declspec(naked) void op_Not(void)
{
    __asm {
        mov eax, [ebp-4]
        not eax
        mov [ebp-4], eax
        clc
        ret
    }
}

/* 0x561b80 */
__declspec(naked) void op_Shl(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ecx, [ebp-4]
        shl eax, cl
        mov [ebp-8], eax
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561b90 */
__declspec(naked) void op_Shr(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ecx, [ebp-4]
        sar eax, cl
        mov [ebp-8], eax
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561ba0 */
__declspec(naked) void op_LogNot(void)
{
    __asm {
        mov eax, [ebp-4]
        xor ebx, ebx
        test eax, eax
        jne done
        dec ebx
    done:
        mov [ebp-4], ebx
        clc
        ret
    }
}

/* 0x561bb0 */
__declspec(naked) void op_Eq(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ebx, [ebp-4]
        xor ecx, ecx
        cmp eax, ebx
        jne done
        dec ecx
    done:
        mov [ebp-8], ecx
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561bd0 */
__declspec(naked) void op_Ne(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ebx, [ebp-4]
        xor ecx, ecx
        cmp eax, ebx
        je done
        dec ecx
    done:
        mov [ebp-8], ecx
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561bf0 */
__declspec(naked) void op_Ge(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ebx, [ebp-4]
        xor ecx, ecx
        cmp eax, ebx
        jl done
        dec ecx
    done:
        mov [ebp-8], ecx
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561c10 */
__declspec(naked) void op_Le(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ebx, [ebp-4]
        xor ecx, ecx
        cmp eax, ebx
        jg done
        dec ecx
    done:
        mov [ebp-8], ecx
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561c30 */
__declspec(naked) void op_Gt(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ebx, [ebp-4]
        xor ecx, ecx
        cmp eax, ebx
        jle done
        dec ecx
    done:
        mov [ebp-8], ecx
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561c50 */
__declspec(naked) void op_Lt(void)
{
    __asm {
        mov eax, [ebp-8]
        mov ebx, [ebp-4]
        xor ecx, ecx
        cmp eax, ebx
        jge done
        dec ecx
    done:
        mov [ebp-8], ecx
        sub ebp, 4
        clc
        ret
    }
}

/* 0x561c70: the increments change one byte. */
__declspec(naked) void op_IncLocal(void)
{
    __asm {
        mov edx, g_VmLocals
        movzx eax, byte ptr [esi]
        inc esi
        inc byte ptr [edx+eax]
        clc
        ret
    }
}

/* 0x561c80 */
__declspec(naked) void op_DecLocal(void)
{
    __asm {
        mov edx, g_VmLocals
        movzx eax, byte ptr [esi]
        inc esi
        dec byte ptr [edx+eax]
        clc
        ret
    }
}

/* 0x561c90 */
__declspec(naked) void op_IncGlobal(void)
{
    __asm {
        mov edx, g_VmGlobals
        movzx eax, byte ptr [esi]
        inc esi
        inc byte ptr [edx+eax]
        clc
        ret
    }
}

/* 0x561ca0 */
__declspec(naked) void op_DecGlobal(void)
{
    __asm {
        mov edx, g_VmGlobals
        movzx eax, byte ptr [esi]
        inc esi
        dec byte ptr [edx+eax]
        clc
        ret
    }
}

/* 0x561cb0 */
__declspec(naked) void op_Jump(void)
{
    __asm {
        mov esi, [esi]
        mov eax, g_VmProg
        add esi, [eax+20h]
        clc
        ret
    }
}

/* 0x561cc0 */
__declspec(naked) void op_JumpFalse(void)
{
    __asm {
        mov eax, [ebp-4]
        sub ebp, 4
        add esi, 4
        test eax, eax
        jne done
        mov esi, [esi-4]
        mov eax, g_VmProg
        add esi, [eax+20h]
    done:
        clc
        ret
    }
}

/* 0x561ce0 */
__declspec(naked) void op_JumpTrue(void)
{
    __asm {
        mov eax, [ebp-4]
        sub ebp, 4
        add esi, 4
        test eax, eax
        je done
        mov esi, [esi-4]
        mov eax, g_VmProg
        add esi, [eax+20h]
    done:
        clc
        ret
    }
}

/* 0x561d00 */
__declspec(naked) void op_CallFunc(void)
{
    __asm {
        movzx eax, byte ptr [esi]
        inc esi
        mov eax, g_ScriptFuncs[eax*4]
        test eax, eax
        je done
        call eax
    done:
        mov [ebp], eax
        add ebp, 4
        clc
        ret
    }
}

/* 0x561d20: the return address is put on the call stack, but edi is not
 * moved: ebp is (docs/RETAIL_BUGS.md). */
__declspec(naked) void op_Call(void)
{
    __asm {
        mov eax, [esi]
        add esi, 4
        mov [edi], esi
        add ebp, 4
        mov esi, g_VmProg
        add esi, eax
        clc
        ret
    }
}

/* 0x561d40: a switch: [count, -, size, skip] then count cases of size
 * bytes, the first byte of a case is its opcode (0: no case). */
__declspec(naked) void op_Switch(void)
{
    __asm {
        mov g_SwitchPc, esi
        mov eax, [ebp-4]
        sub ebp, 4
        movzx ebx, byte ptr [esi]
        cmp eax, ebx
        jb inrange
        movzx eax, byte ptr [esi+3]
        add esi, eax
        dec esi
        clc
        ret
    inrange:
        cdq
        idiv ebx
        movzx eax, byte ptr [esi+2]
        add esi, 4
        mov ebx, eax
        imul eax, edx
        add esi, eax
        add ebx, esi
        mov g_CaseEnd, ebx
        movzx ecx, byte ptr [esi]
        test ecx, ecx
        jne run
        mov esi, g_SwitchPc
        movzx eax, byte ptr [esi+3]
        add esi, eax
        dec esi
        clc
        ret
    run:
        inc esi
        mov eax, g_Ops[ecx*4]
        call eax
        cmp esi, g_CaseEnd
        je end
        ret
    end:
        pushfd
        mov esi, g_SwitchPc
        movzx eax, byte ptr [esi+3]
        add esi, eax
        dec esi
        popfd
        ret
    }
}

/* 0x561db0: moves the arguments of a call to the globals. */
__declspec(naked) void op_PopArgs(void)
{
    __asm {
        movzx ecx, byte ptr [esi]
        inc esi
        lea ecx, [ecx*4]
        sub ebp, ecx
        mov ebx, g_VmGlobals
        mov edx, g_VmProg
        add ebx, [edx+3ch]
    copy:
        mov eax, [ebp+ecx-4]
        mov [ebx+ecx-4], eax
        sub ecx, 4
        jg copy
        clc
        ret
    }
}

/* 0x561de0 */
__declspec(naked) void op_Return(void)
{
    __asm {
        mov esi, [edi-4]
        sub edi, 4
        test esi, esi
        jg done
        stc
        ret
    done:
        clc
        ret
    }
}

/* 0x561df0 */
__declspec(naked) void op_End(void)
{
    __asm {
        stc
        ret
    }
}

/* 0x561e00: goes to an entry point and ends the step. */
__declspec(naked) void op_Goto(void)
{
    __asm {
        mov edx, g_VmProg
        mov eax, [edx+24h]
        movzx ebx, byte ptr [esi]
        mov esi, g_CurVm
        mov [esi+1ch], ebx
        mov esi, [eax+ebx*4]
        stc
        ret
    }
}

/* 0x561e20 */
__declspec(naked) void op_PlaySongW(void)
{
    __asm {
        movzx eax, word ptr [esi]
        add esi, 2
        pushad
        push eax
        call PlaySong
        add esp, 4
        popad
        stc
        ret
    }
}

/* 0x561e40 */
__declspec(naked) void op_PlaySongB(void)
{
    __asm {
        movzx eax, byte ptr [esi]
        inc esi
        pushad
        push eax
        call PlaySong
        add esp, 4
        popad
        stc
        ret
    }
}

/* 0x561e60: goes back to the first entry point and ends the step. */
__declspec(naked) void op_Restart(void)
{
    __asm {
        mov edx, g_VmProg
        mov eax, [edx+24h]
        mov ebx, [edx+2ch]
        mov esi, g_CurVm
        mov [esi+1ch], ebx
        mov esi, [eax+ebx*4]
        stc
        ret
    }
}

/* 0x561e80: calls a native function with the top of the stack. */
__declspec(naked) void op_Native(void)
{
    __asm {
        movzx eax, byte ptr [esi]
        inc esi
        mov edx, g_CurVm
        mov ecx, [edx+14h]
        mov eax, [ecx+eax*4]
        test eax, eax
        je done
        lea ebx, [ebp-4]
        push ebx
        call eax
        add esp, 4
    done:
        mov [ebp], eax
        add ebp, 4
        clc
        ret
    }
}
