/* dsound.c -- the DirectSound glue of the C library: the device, the
 * primary buffer (mode 1) or a looping secondary buffer (mode 2), and the
 * fill of the buffer by the mixer of _text (mix_Fill) at each timer tick.
 * Reconstructed for dfsrc from dfbhd.exe (0x56de50..0x56e4b0); a C object
 * of NovaLogic's C library.
 */

#include <windows.h>
#include <mmreg.h>
#include <dsound.h>
#include "nlib.h"

static LPDIRECTSOUND s_DS = 0;
static LPDIRECTSOUNDBUFFER s_Primary = 0;
static LPDIRECTSOUNDBUFFER s_Secondary = 0;
static int s_Open = 0;
static int s_Mode = 0;
static int s_Busy = 0;

DWORD g_DsBufSize = 0x8000;

/* WAVEFORMATEXTENSIBLE (0x28 bytes; not in the headers of VC6). */
typedef struct DSFORMAT {
    WAVEFORMATEX Format;
    union {
        WORD wValidBitsPerSample;
    } Samples;                          /* +0x12 */
    DWORD dwChannelMask;                /* +0x14 */
    GUID SubFormat;                     /* +0x18 */
} DSFORMAT;
#define WAVE_FORMAT_EXTENSIBLE 0xfffe

static const GUID s_SubTypePcm = {
    0x00000001, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 }
};

DSFORMAT g_DsFormat;
DSBUFFERDESC g_DsDesc;
/* The part of the mix buffer that is locked (communal: 0xf64480..). */
unsigned long g_MixLen;                 /* 0xf64480 */
void *g_MixPtr;                         /* 0xf644d8 */
DWORD g_DsFill;
DWORD g_DsWritePos;
int g_DsOn;
DWORD g_DsPlayPos;
DWORD g_DsPos;

/* 0x56de50: opens DirectSound in the mode of the mixer (0 none). */
void dsound_Open(void)
{
    if (s_Open)
        return;
    dsound_Close();
    s_Open = 0;
    s_Mode = 0;
    if (!g_DsMode)
        return;
    if (!s_DS) {
        if (DirectSoundCreate(0, &s_DS, 0)) {
            g_DsMode = 0;
            return;
        }
        if (g_DsMode == 1 && IDirectSound_SetCooperativeLevel(s_DS, g_hWnd, DSSCL_WRITEPRIMARY))
            g_DsMode = 2;
        else if (g_DsMode != 2)
            goto open;
        if (IDirectSound_SetCooperativeLevel(s_DS, g_hWnd, DSSCL_PRIORITY)) {
            g_DsMode = 0;
            return;
        }
    }
open:
    if (g_DsMode == 1) {
        dsound_CreatePrimary();
        s_Mode = 1;
        g_DsOn = 1;
        s_Open = 1;
        return;
    }
    dsound_CreateSecondary();
    s_Mode = 2;
    g_DsOn = 1;
    s_Open = 1;
}

/* 0x56df40 */
void dsound_Close(void)
{
    s_Open = 0;
    if (s_Secondary) {
        IDirectSoundBuffer_Stop(s_Secondary);
        IDirectSoundBuffer_Release(s_Secondary);
        s_Secondary = 0;
    }
    if (s_Primary) {
        IDirectSoundBuffer_Stop(s_Primary);
        IDirectSoundBuffer_Release(s_Primary);
        s_Primary = 0;
    }
    if (s_DS) {
        IDirectSound_Release(s_DS);
        s_DS = 0;
    }
    s_Mode = 0;
    g_DsOn = 0;
}

/* 0x56dfb0: the timer tick: fills the buffer. */
void dsound_Update(void)
{
    if (s_Open && !s_Busy) {
        s_Busy = 1;
        if (s_Mode == 1)
            dsound_Fill(s_Primary);
        if (s_Mode == 2)
            dsound_Fill(s_Secondary);
        s_Busy--;
    }
}

/* 0x56e010: the primary buffer in the format of the mixer. */
void dsound_CreatePrimary(void)
{
    int n;
    HRESULT r;

    memset(&g_DsFormat, 0, sizeof(g_DsFormat));
    g_DsFormat.Format.nSamplesPerSec = g_DsRate;
    g_DsFormat.Format.wFormatTag = WAVE_FORMAT_PCM;
    g_DsFormat.Format.nChannels = (WORD)g_DsChannels;
    g_DsFormat.Format.nBlockAlign = (WORD)g_DsBlockAlign;
    g_DsFormat.Format.nAvgBytesPerSec = g_DsBlockAlign * g_DsRate;
    g_DsFormat.Format.wBitsPerSample = (WORD)((g_DsBlockAlign << 3) / g_DsChannels);
    if (g_DsChannels == 2)
        g_DsFormat.Format.cbSize = 0;
    else {
        g_DsFormat.Samples.wValidBitsPerSample = g_DsFormat.Format.wBitsPerSample;
        g_DsFormat.Format.cbSize = 0x16;
        g_DsFormat.SubFormat = s_SubTypePcm;
        g_DsFormat.dwChannelMask = 0x3f;
    }
    memset(&g_DsDesc, 0, sizeof(g_DsDesc));
    g_DsDesc.dwSize = sizeof(g_DsDesc);
    g_DsDesc.dwFlags = DSBCAPS_PRIMARYBUFFER;
    g_DsDesc.dwBufferBytes = 0;
    g_DsDesc.lpwfxFormat = 0;
    if (!s_Primary) {
        if (IDirectSound_CreateSoundBuffer(s_DS, &g_DsDesc, &s_Primary, 0))
            sys_Error("DirectSound unable to create Primary buffer");
        if (IDirectSoundBuffer_SetFormat(s_Primary, (WAVEFORMATEX *)&g_DsFormat))
            g_DsMode = 2;
        g_DsBufSize = 0x8000;
        g_DsPos = 0;
        n = 100;
        while ((r = IDirectSoundBuffer_Play(s_Primary, 0, 0, DSBPLAY_LOOPING)) != 0 &&
               r == DSERR_BUFFERLOST) {
            IDirectSoundBuffer_Restore(s_Primary);
            if (!--n)
                return;
        }
    }
}

/* 0x56e190: a looping secondary buffer in the format of the mixer. */
void dsound_CreateSecondary(void)
{
    DSFORMAT f;
    DSBUFFERDESC d;
    void *p;
    DWORD n;

    memset(&f, 0, sizeof(WAVEFORMATEX) + 0x16);
    g_DsBufSize = 0x20000;
    f.Format.nChannels = (WORD)g_DsChannels;
    f.Format.nSamplesPerSec = g_DsRate;
    f.Format.wFormatTag = g_DsChannels == 2 ? WAVE_FORMAT_PCM : WAVE_FORMAT_EXTENSIBLE;
    f.Format.nBlockAlign = (WORD)g_DsBlockAlign;
    f.Format.nAvgBytesPerSec = g_DsBlockAlign * g_DsRate;
    f.Format.wBitsPerSample = 16;
    if (g_DsChannels == 2)
        f.Format.cbSize = 0;
    else {
        f.Samples.wValidBitsPerSample = 16;
        f.Format.cbSize = 0x16;
        f.SubFormat = s_SubTypePcm;
        f.dwChannelMask = 0x3f;
    }
    memset(&d, 0, sizeof(d));
    d.lpwfxFormat = (WAVEFORMATEX *)&f;
    d.dwSize = sizeof(d);
    d.dwFlags = DSBCAPS_LOCDEFER | DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_STATIC;
    d.dwBufferBytes = 0x20000;
    if (IDirectSound_CreateSoundBuffer(s_DS, &d, &s_Secondary, 0))
        sys_Error("DirectSound unable to Create Secondary buffer");
    if (!IDirectSoundBuffer_Lock(s_Secondary, 0, d.dwBufferBytes, &p, &n, 0, 0, 0)) {
        memset(p, 0, n);
        IDirectSoundBuffer_Unlock(s_Secondary, p, n, 0, 0);
    }
    IDirectSoundBuffer_Play(s_Secondary, 0, 0, DSBPLAY_LOOPING);
    g_DsPos = 0;
}

/* 0x56e310: fills the free part of the buffer with the mixer. */
void dsound_Fill(LPDIRECTSOUNDBUFFER b)
{
    void *p1, *p2;
    DWORD n1, n2;
    DWORD pos, max;

    if (IDirectSoundBuffer_GetCurrentPosition(b, &g_DsPlayPos, &g_DsWritePos)) {
        dsound_Restart();
        return;
    }
    pos = g_DsPos;
    if (pos >= g_DsPlayPos)
        g_DsFill = pos - g_DsPlayPos;
    else
        g_DsFill = g_DsBufSize - g_DsPlayPos + pos;
    max = g_DsRate * g_DsBlockAlign / 5;
    if (max > g_DsBufSize)
        max = g_DsBufSize;
    if (g_DsFill < max) {
        g_DsFill = (max - g_DsFill) & ~15;
        if (g_DsFill >= max >> 5) {
            HRESULT r = IDirectSoundBuffer_Lock(b, pos, g_DsFill, &p1, &n1, &p2, &n2, 0);

            if (r == DSERR_BUFFERLOST) {
                IDirectSoundBuffer_Restore(b);
                r = IDirectSoundBuffer_Lock(b, g_DsPos, g_DsFill, &p1, &n1, &p2, &n2, 0);
            }
            if (!r) {
                g_MixPtr = p1;
                g_MixLen = n1;
                n1 = mix_Fill();
                g_DsPos += n1;
                if (p2) {
                    g_DsBufSize = g_DsPos;
                    g_MixPtr = p2;
                    g_MixLen = n2;
                    g_DsPos = n2 = mix_Fill();
                }
                if (g_DsPos == g_DsBufSize)
                    g_DsPos = 0;
                IDirectSoundBuffer_Unlock(b, p1, n1, p2, n2);
            }
        }
    }
}

/* 0x56e490: opens DirectSound again (a lost device). */
void dsound_Restart(void)
{
    if (s_Open) {
        dsound_Close();
        dsound_Open();
    }
}
