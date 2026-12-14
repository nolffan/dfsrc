/* audiowav.c -- the sound mixer of the C library (the assembly objects of
 * _text: they take their arguments in registers) and the wave files that
 * it plays.
 * Reconstructed for dfsrc from dfbhd.exe (0x56b940..0x56bbd0); a C object
 * of NovaLogic's C library.
 */

#include "dfint.h"
#include <stdlib.h>
#include "nlib.h"
#include "mixc.h"

/* The modern build calls the mixer of mixc.c (C) in place of the assembly
 * of mixer.asm (docs/MODERN.md, "The sound mixer"). The word of the
 * mixer: dl the volume (the level of the low band), dh the reverb send. */
#define MIXWORD(vol, send) ((unsigned char)(vol) | ((unsigned char)(send) << 8))

int g_SndOn;
int g_SndMode;
int g_WavSize;
int g_SndResult;
void *g_WavData;

/* 0x56b940 */
void snd_Init(void)
{
#ifdef DFSRC_MODERN
    mixc_Init();
#else
    __asm {
        pushad
        call mix_Init
        popad
    }
#endif
    g_SndOn = 1;
}

/* 0x56b960 */
void snd_Shutdown(void)
{
    dsound_Close();
    g_SndOn = 0;
}

/* 0x56b970 */
void snd_SetMode(int mode)
{
    g_SndMode = mode;
}

/* 0x56b980: loads a wave file for the mixer; the mixer's sound, which
 * keeps the name at -8. */
void *wav_Load(char *name)
{
    void *data;
    void *snd;

    g_WavSize = file_RawLoaderEx(name, 0);
    if (g_WavSize == -1) {
        g_File.showErrors = 0;
        return 0;
    }
    g_WavData = fmem_AllocNamed(g_WavSize, 0x10, 0, "AudioWav");
    if (g_WavData) {
        g_WavSize = file_RawLoaderEx(name, g_WavData);
        snd = data = g_WavData;
#ifdef DFSRC_MODERN
        snd = mixc_Load(snd, name);
#else
        __asm {
            pushad
            mov eax, snd
            mov ebx, name
            call mix_Load
            mov snd, eax
            popad
        }
#endif
        g_WavData = snd;
        if (g_WavData) {
            ((char **)g_WavData)[-2] = name;
            return g_WavData;
        }
        fmem_Free(data);
    }
    return 0;
}

/* 0x56ba30 */
void snd_Unknown56ba30(void)
{
#ifdef DFSRC_MODERN
    mixc_StopAll();
#else
    __asm {
        pushad
        call mix_605e75
        popad
    }
#endif
}

/* 0x56ba40 */
int snd_Unknown56ba40(void *snd)
{
#ifdef DFSRC_MODERN
    int ch;

    g_SndResult = mixc_Check((DFINT)snd, &ch);
    if (g_SndResult)
        mixc_Stop(ch);
#else
    __asm {
        pushad
        mov eax, snd
        call mix_5e50ba
        mov g_SndResult, eax
        jb skip
        call mix_605e62
skip:
        popad
    }
#endif
    return g_SndResult;
}

/* 0x56ba70 */
int snd_Unknown56ba70(void *snd, char a, char b, char c, int d)
{
#ifdef DFSRC_MODERN
    g_SndResult = mixc_PlayAny(snd, d, (unsigned char)a, (unsigned char)b, MIXWORD(b, c));
#else
    __asm {
        pushad
        mov eax, snd
        mov cl, a
        mov ch, b
        mov esi, d
        mov dl, ch
        mov dh, c
        call mix_5e5047
        mov g_SndResult, eax
        popad
    }
#endif
    return g_SndResult;
}

/* 0x56baa0 */
int snd_Unknown56baa0(void *snd, char a, char b, char c, int d, int e)
{
#ifdef DFSRC_MODERN
    g_SndResult = mixc_PlayLoop(snd, e, d, (unsigned char)a, (unsigned char)b, MIXWORD(b, c));
#else
    __asm {
        pushad
        mov eax, snd
        mov cl, a
        mov ch, b
        mov esi, d
        mov ebx, e
        mov dl, ch
        mov dh, c
        call mix_605de3
        mov g_SndResult, eax
        popad
    }
#endif
    return g_SndResult;
}

/* 0x56bad0 */
int snd_Unknown56bad0(void *snd, char a, char b, char c, int d)
{
#ifdef DFSRC_MODERN
    int ch;

    g_SndResult = mixc_Check((DFINT)snd, &ch);
    if (g_SndResult)
        mixc_Set(ch, d, (unsigned char)a, (unsigned char)b, MIXWORD(b, c));
#else
    __asm {
        pushad
        mov eax, snd
        call mix_5e50ba
        mov g_SndResult, eax
        jb skip
        mov cl, a
        mov ch, b
        mov esi, d
        mov dl, ch
        mov dh, c
        call mix_605e8e
skip:
        popad
    }
#endif
    return g_SndResult;
}

/* 0x56bb10: the volume, 0..255. */
void snd_SetVolume(unsigned int v)
{
#ifdef DFSRC_MODERN
    mixc_SetMusicVolume(v > 0xff ? 0xff : v);
#else
    __asm {
        mov eax, v
        cmp eax, 0xff
        jbe ok
        mov eax, 0xff
ok:
        call mix_60534d
    }
#endif
}

/* 0x56bb30: SoundDone (snddone.c) calls it with the sound as an argument,
 * for the number of channels that play the sound. Retail does not read
 * the argument, and its mixer always gives 2 (docs/RETAIL_BUGS.md). The
 * modern build gives the count. */
#ifdef DFSRC_MODERN
int snd_Unknown56bb30(void *snd)
{
    g_SndResult = mixc_Count(snd);
#else
int snd_Unknown56bb30(void)
{
    __asm {
        pushad
        call mix_5e50a3
        mov g_SndResult, eax
        popad
    }
#endif
    return g_SndResult;
}

/* 0x56bb50 */
void *wav_Data(void *snd)
{
    return snd;
}

/* 0x56bb60: a sound of the mixer from a wave file in memory. */
void *wav_Make(void *data, char *name)
{
#ifdef DFSRC_MODERN
    data = mixc_Load(data, name);
#else
    __asm {
        pushad
        mov eax, data
        mov ebx, name
        call mix_Load
        mov data, eax
        popad
    }
#endif
    return data;
}

/* 0x56bb80 */
DFINT snd_Unknown56bb80(void *snd)
{
#ifdef DFSRC_MODERN
    int ch;

    g_SndResult = mixc_Check((DFINT)snd, &ch);
#else
    __asm {
        pushad
        mov eax, snd
        call mix_5e50ba
        mov g_SndResult, eax
        popad
    }
#endif
    return g_SndResult;
}

/* 0x56bba0 */
int snd_Unknown56bba0(int e, void *snd, char a, char b, char c, int d)
{
#ifdef DFSRC_MODERN
    g_SndResult = mixc_Play(snd, e, d, (unsigned char)a, (unsigned char)b, MIXWORD(b, c));
#else
    __asm {
        pushad
        mov eax, snd
        mov cl, a
        mov ch, b
        mov esi, d
        mov ebx, e
        mov dl, ch
        mov dh, c
        call mix_605d34
        mov g_SndResult, eax
        popad
    }
#endif
    return g_SndResult;
}
