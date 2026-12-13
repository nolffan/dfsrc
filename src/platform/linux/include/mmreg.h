/* mmreg.h -- Linux: the WAVEFORMATEX of the sound code. */
#ifndef DFSRC_LINUX_MMREG_H
#define DFSRC_LINUX_MMREG_H
#include <windows.h>
#ifndef WAVE_FORMAT_PCM
#define WAVE_FORMAT_PCM 1
#define WAVE_FORMAT_ADPCM 2
typedef struct tWAVEFORMATEX {
    WORD wFormatTag;
    WORD nChannels;
    DWORD nSamplesPerSec;
    DWORD nAvgBytesPerSec;
    WORD nBlockAlign;
    WORD wBitsPerSample;
    WORD cbSize;
} WAVEFORMATEX, *LPWAVEFORMATEX;
#endif
#endif
