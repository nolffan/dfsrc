// bink.h -- the functions of binkw32.dll (RAD Game Tools' Bink video) that
// the game calls, and the start of the BINK structure. The game imports
// them through binkw32.lib (implib/binkw32.def).
// Reconstructed for dfsrc from dfbhd.exe: the names and the sizes of the
// arguments are those of the exports of binkw32.dll.

#ifndef BINK_H
#define BINK_H

// The start of a video that is open (the rest is not used by the game).
struct BINK {
    unsigned int Width;                         // +0x00
    unsigned int Height;                        // +0x04
    unsigned int Frames;                        // +0x08
    unsigned int FrameNum;                      // +0x0c: from 1
};
typedef BINK *HBINK;

typedef void *(__stdcall *BINKSNDOPEN)(unsigned int param);

#define BINKCOPYALL 0x80000000

extern "C" {
__declspec(dllimport) void *__stdcall BinkOpenDirectSound(unsigned int param);
__declspec(dllimport) int __stdcall BinkSetSoundSystem(void *open, unsigned int param);
__declspec(dllimport) HBINK __stdcall BinkOpen(const char *name, unsigned int flags);
__declspec(dllimport) int __stdcall BinkWait(HBINK bink);
__declspec(dllimport) int __stdcall BinkDoFrame(HBINK bink);
__declspec(dllimport) void __stdcall BinkNextFrame(HBINK bink);
__declspec(dllimport) void __stdcall BinkClose(HBINK bink);
__declspec(dllimport) int __stdcall BinkCopyToBufferRect(HBINK bink, void *dest,
    int destpitch, unsigned int destheight, unsigned int destx, unsigned int desty,
    unsigned int srcx, unsigned int srcy, unsigned int srcw, unsigned int srch,
    unsigned int flags);
}

#endif
