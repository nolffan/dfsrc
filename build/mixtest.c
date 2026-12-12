/* mixtest.c -- a test of the C mixer of the modern build (src/dfbhd/mixc.c)
 * against the assembly mixer (mixer.obj): one scenario, built two times
 * (/D USE_ASM: with mixer.obj; else with mixc.c built with
 * /D DFSRC_MIX_RETAIL). build/mixtest.sh builds and runs it.
 *
 *   mixtest.exe <out> [simple]
 *
 * With /D FIXTEST (and mixc.c without DFSRC_MIX_RETAIL, as the modern
 * build has it), it checks the fixes of the retail bugs of the mixer
 * (docs/RETAIL_BUGS.md) and prints one line for each check:
 *
 *   mixtest-fix.exe
 *
 * Writes the headers of the loaded sounds, then for each fill the output
 * samples and the two levels (g_Ticks60a924, g_Unknown60a928) to <out>.
 * The two outputs must be identical. reverb.def is read from the current
 * directory. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int g_SndMode;
int g_AppActive;
void *g_RevData;
int g_RevSize;
void *g_MixPtr;
unsigned long g_MixLen;
extern int g_DsChannels;
extern unsigned int g_Ticks60a924;
extern int g_Unknown60a928;

void FatalError2(char *text) { printf("FATAL: %s\n", text); exit(3); }
void sys_Exit(void) { exit(4); }
void Print(char *fmt, ...) { (void)fmt; }
static int s_FailAlloc;     /* 1: the next allocation fails */
static int s_Frees;         /* the calls of fmem_Free */
void *fmem_AllocNamed(int size, int a, int b, char *name)
{
    char *p;
    (void)a; (void)b; (void)name;
    if (s_FailAlloc) {
        s_FailAlloc = 0;
        return 0;
    }
    p = calloc(size + 256, 1);
    return (void *)(((unsigned long)p + 64) & ~15);   /* leaks; fine */
}
void *fmem_Free(void *p) { (void)p; s_Frees++; return 0; }
void *reverb_Load(char *name)
{
    FILE *f = fopen(name, "rb");
    if (!f)
        return 0;
    g_RevData = calloc(4096, 1);
    g_RevSize = fread(g_RevData, 1, 4095, f);
    fclose(f);
    return g_RevData;
}
void dsound_Open(void) {}
void dsound_Restart(void) {}
void dsound_Suspend(void) {}
void SoundDoneCallback(void *e) { (void)e; }

#ifdef USE_ASM
void mix_Init(void); void mix_Load(void); void mix_605e75(void); void mix_5e50ba(void);
void mix_605e62(void); void mix_5e5047(void); void mix_605de3(void); void mix_605e8e(void);
void mix_60534d(void); void mix_605d34(void); void mix_Mono(void); void mix_Stereo(void);
unsigned long mix_Fill(void);
static void H_Init(void) { __asm { pushad } __asm { call mix_Init } __asm { popad } }
static void *H_Load(void *d, char *name)
{
    __asm { pushad
            mov eax, d
            mov ebx, name
            call mix_Load
            mov d, eax
            popad }
    return d;
}
#define REGS(snd, pitch, pan, vol, wd) \
    __asm mov eax, snd __asm mov esi, pitch __asm mov edx, vol __asm mov ecx, pan \
    __asm mov ch, dl __asm mov edx, wd
static int H_Play(void *snd, int chan, long pitch, int pan, int vol, int wd)
{
    int r;
    __asm pushad
    REGS(snd, pitch, pan, vol, wd)
    __asm mov ebx, chan
    __asm call mix_605d34
    __asm mov r, eax
    __asm popad
    return r;
}
static int H_PlayLoop(void *snd, int chan, long pitch, int pan, int vol, int wd)
{
    int r;
    __asm pushad
    REGS(snd, pitch, pan, vol, wd)
    __asm mov ebx, chan
    __asm call mix_605de3
    __asm mov r, eax
    __asm popad
    return r;
}
static int H_PlayAny(void *snd, long pitch, int pan, int vol, int wd)
{
    int r;
    __asm pushad
    REGS(snd, pitch, pan, vol, wd)
    __asm call mix_5e5047
    __asm mov r, eax
    __asm popad
    return r;
}
static void H_Set(int chan, long pitch, int pan, int vol, int wd)
{
    __asm pushad
    REGS(0, pitch, pan, vol, wd)
    __asm mov ebx, chan
    __asm call mix_605e8e
    __asm popad
}
static void H_Stop(int chan) { __asm { pushad
    mov ebx, chan
    call mix_605e62
    popad } }
static void H_StopAll(void) { __asm { pushad
    call mix_605e75
    popad } }
static int H_Check(int h, int *pch)
{
    int r, c;
    __asm { pushad
            mov eax, h
            call mix_5e50ba
            mov r, eax
            mov c, ebx
            popad }
    *pch = c;
    return r;
}
static void H_MusicVolume(int v) { __asm { pushad
    mov eax, v
    call mix_60534d
    popad } }
static void H_Mono(const void *d, unsigned long n) { __asm { pushad
    mov esi, d
    mov ecx, n
    call mix_Mono
    popad } }
static void H_Stereo(const void *d, unsigned long n, unsigned long s) { __asm { pushad
    mov esi, d
    mov ecx, n
    mov ebx, s
    call mix_Stereo
    popad } }
static void H_Fill(short *out, int frames)
{
    g_MixPtr = out;
    g_MixLen = frames * g_DsChannels * 2;
    mix_Fill();
}
#else
#define DFSRC_MODERN
#include "mixc.h"
#define H_Init mixc_Init
#define H_Load mixc_Load
#define H_Play mixc_Play
#define H_PlayLoop mixc_PlayLoop
#define H_PlayAny mixc_PlayAny
#define H_Set mixc_Set
#define H_Stop mixc_Stop
#define H_StopAll mixc_StopAll
#define H_Check mixc_Check
#define H_MusicVolume mixc_SetMusicVolume
#define H_Mono mixc_Mono
#define H_Stereo mixc_Stereo
#define H_Fill mixc_Fill
#endif

static unsigned long s_Rand = 12345;
static unsigned long Rnd(void) { s_Rand = s_Rand * 1103515245 + 12345; return s_Rand >> 8; }

static void Put32(unsigned char *p, unsigned long v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }
static void Put16(unsigned char *p, unsigned v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }

/* a RIFF WAVE: bits 8/16/4, channels, rate, frames */
static void *MakeWav(int bits, int chans, unsigned long rate, unsigned long frames, int fact)
{
    unsigned long dsize, i;
    unsigned char *b, *p;
    int extra = fact ? 12 : 0;

    if (bits == 4)
        dsize = ((frames + 1016) / 1017) * 512;
    else
        dsize = frames * chans * bits / 8;
    b = fmem_AllocNamed(44 + extra + dsize, 16, 0, "wav");
    memcpy(b, "RIFF", 4); Put32(b + 4, 36 + extra + dsize); memcpy(b + 8, "WAVE", 4);
    memcpy(b + 12, "fmt ", 4); Put32(b + 16, 16); Put16(b + 20, bits == 4 ? 0x11 : 1);
    Put16(b + 22, chans); Put32(b + 24, rate); Put32(b + 28, rate * chans * 2);
    Put16(b + 32, chans * 2); Put16(b + 34, bits);
    p = b + 36;
    if (fact) {
        memcpy(p, "fact", 4); Put32(p + 4, 4); Put32(p + 8, frames); p += 12;
    }
    memcpy(p, "data", 4); Put32(p + 4, dsize); p += 8;
    if (bits == 16) {
        for (i = 0; i < frames * chans; i++) {
            long v = (long)((i * 997) % 20000) - 10000 + (long)(Rnd() % 4000) - 2000;
            Put16(p + 2 * i, (unsigned)v & 0xffff);
        }
    } else if (bits == 8) {
        for (i = 0; i < frames * chans; i++)
            p[i] = (unsigned char)((i * 7) + (Rnd() % 32));
    } else {
        for (i = 0; i < dsize; i++)
            p[i] = (unsigned char)Rnd();
        for (i = 0; i < dsize; i += 512) {
            p[i + 2] = (unsigned char)(Rnd() % 60);
            p[i + 3] = 0;
        }
    }
    return b;
}

static void *MakeSamp(unsigned long len, unsigned long step)
{
    unsigned char *b = fmem_AllocNamed(16 + len + 8, 16, 0, "samp");
    unsigned long i;

    memcpy(b, "SAMP", 4); Put32(b + 4, len); Put32(b + 8, step);
    b[12] = 1;
    for (i = 0; i < len + 8; i++)
        b[16 + i] = (unsigned char)(128 + ((i * 13) % 100) - 50);
    return b;
}

static FILE *s_Out;
static short s_Buf[6 * 4096];

static void Fill(int frames)
{
    memset(s_Buf, 0x55, sizeof(s_Buf));
    H_Fill(s_Buf, frames);
    fwrite(s_Buf, 2, frames * g_DsChannels, s_Out);
    fwrite(&g_Ticks60a924, 4, 1, s_Out);
    fwrite(&g_Unknown60a928, 4, 1, s_Out);
}

static void Scenario(void)
{
    void *a, *b, *c, *d, *e, *f;
    unsigned char music[0x1008], mono[0x1000];
    int h1, h2, h3, h4, ch, step, i, r;

    s_Rand = 777;
    g_SndMode = 0;
    H_Init();
    a = H_Load(MakeWav(16, 1, 22050, 3000, 0), "a");
    b = H_Load(MakeWav(8, 2, 11025, 2000, 0), "b");
    c = H_Load(MakeWav(16, 2, 44100, 5000, 0), "c");
    d = H_Load(MakeWav(4, 1, 22050, 3051, 1), "d");
    e = H_Load(MakeSamp(1500, 0x10000000), "e");
    f = H_Load(MakeWav(8, 1, 8000, 900, 0), "f");
    fwrite(a, 1, 16, s_Out); fwrite(b, 1, 16, s_Out); fwrite(c, 1, 16, s_Out);
    fwrite(d, 1, 16, s_Out); fwrite(e, 1, 16, s_Out); fwrite(f, 1, 16, s_Out);
    H_MusicVolume(0xc0);
    for (step = 0; step < 400; step++) {
        switch (step % 37) {
        case 1: h1 = H_Play(a, 0, 0x10000, step & 0xff, 200, 200 | (80 << 8)); break;
        case 3: h2 = H_PlayLoop(b, 7, 0x14000, 0x40, 180, 180 | (120 << 8)); break;
        case 5: h3 = H_PlayAny(c, 0xc000, 0xc0, 255, 255 | (255 << 8)); break;
        case 8: h4 = H_PlayAny(d, 0x10000, 0x80, 150, 150); break;
        case 9: H_PlayAny(e, 0x8000, 0x30, 220, 220 | (40 << 8)); break;
        case 11: H_Play(f, 3, 0x18000, 0xe0, 255, 255 | (200 << 8)); break;
        case 12:
            if (H_Check(h1, &ch))
                H_Set(ch, 0x9000, 0x90, 230, 230 | (10 << 8));
            break;
        case 15:
            if (H_Check(h2, &ch))
                H_Set(ch, 0x11000, (step * 3) & 0xff, 100, 100 | (255 << 8));
            break;
        case 20: H_PlayLoop(a, 12, 0x20000, 0x10, 60, 60); break;
        case 25:
            if (H_Check(h2, &ch))
                H_Stop(ch);
            break;
        case 30: g_SndMode = (step / 37) & 3; break;
        case 33: if (step > 300) H_StopAll(); break;
        }
        if (step % 5 == 0) {
            for (i = 0; i < 0x1000; i++)
                music[8 + i] = (unsigned char)(128 + ((i * (step + 3)) % 90) - 45 + (Rnd() % 8));
            H_Stereo(music + 8, 0x1000, (step & 64) ? 0x0101 : 0);
        }
        if (step % 23 == 7) {
            for (i = 0; i < 0x1000; i++)
                mono[i] = (unsigned char)Rnd();
            for (i = 0; i < 4; i++) {
                mono[i * 1024 + 2] = (unsigned char)(Rnd() % 50);
                mono[i * 1024 + 6] = (unsigned char)(Rnd() % 50);
            }
            H_Mono(mono, step & 1 ? 4068 : 1500);
        }
        r = (int)(Rnd() % 900) + 64;
        Fill(r);
    }
}

static void Simple(void)
{
    unsigned char music[0x1008];
    int i;

    g_SndMode = 0;
    H_Init();
    H_MusicVolume(0xff);
    for (i = 0; i < 0x1000; i++)
        music[8 + i] = (unsigned char)(128 + ((i * 3) % 90) - 45);
    H_Stereo(music + 8, 0x1000, 0);
    Fill(400);
}

#ifdef FIXTEST
static int s_Fails;

static void Check(int ok, const char *what)
{
    printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        s_Fails++;
}

/* the largest |sample| of the left or right output in frames a..b */
static long Peak(const short *o, int a, int b, int side)
{
    long m = 0, v;
    int i;

    for (i = a; i <= b; i++) {
        v = o[2 * i + side];
        if (v < 0)
            v = -v;
        if (v > m)
            m = v;
    }
    return m;
}

static short s_Long[2 * 6000];

static int FixTest(void)
{
    unsigned char *w;
    short *smp;
    void *a, *z;
    unsigned char mono[0x1000];
    double el, er;
    long p1, p2;
    int i, n, h;

    g_DsChannels = 2;
    g_SndMode = 0;
    H_Init();

    /* 16-bit guard: the 4 samples after the end are the samples 0..3 */
    a = H_Load(MakeWav(16, 1, 22050, 100, 0), "a");
    smp = (short *)((char *)a + 16);
    Check(smp[100] == smp[0] && smp[101] == smp[1] && smp[102] == smp[2]
          && smp[103] == smp[3] && smp[2] != smp[0],
          "a 16-bit sound has the samples 0, 1, 2, 3 as its guard");

    /* the IMA ADPCM file without memory for the sound: 0, and the file
     * is not freed (wav_Load frees it) */
    w = MakeWav(4, 1, 22050, 3051, 1);
    s_Frees = 0;
    s_FailAlloc = 1;
    z = H_Load(w, "d");
    Check(!z && !s_Frees, "an ADPCM file without memory: not freed by the mixer");

    /* mix_5e50a3: the channels that play a sound */
    Check(mixc_Count(a) == 0, "count: a sound that does not play gives 0");
    h = H_Play(a, 0, 0x10000, 0x80, 200, 200);
    Check(mixc_Count(a) == 1, "count: a sound on one channel gives 1");
    H_PlayLoop(a, 5, 0x10000, 0x80, 200, 200);
    Check(mixc_Count(a) == 2, "count: a sound on two channels gives 2");
    H_StopAll();
    Check(mixc_Count(a) == 0 && mixc_Count(0) == 0, "count: after the stop, 0");
    (void)h;

    /* the music of IMA ADPCM: the first channel of the blocks is the left.
     * The second channel: predictor 0, index 0, nibbles 0 (silent). */
    H_Init();
    memset(mono, 0, sizeof(mono));
    for (i = 0; i < 0x1000; i++)
        if ((i & 1023) >= 8 && ((i - 8) & 4) == 0)
            mono[i] = (unsigned char)Rnd();
    for (i = 0; i < 4; i++) {
        mono[i * 1024 + 2] = 40;       /* the index of the first channel */
        mono[i * 1024 + 6] = 0;
    }
    H_Mono(mono, 4068);
    H_Fill(s_Long, 3000);
    el = er = 0;
    for (i = 0; i < 3000; i++) {
        el += (double)s_Long[2 * i] * s_Long[2 * i];
        er += (double)s_Long[2 * i + 1] * s_Long[2 * i + 1];
    }
    printf("      ADPCM music: energy left %.0f, right %.0f\n", el, er);
    Check(el > 4 * er && el > 0, "ADPCM music: the first channel plays on the left");

    /* the echo: setting 2 of the retail reverb.def ("Sewer Pipe"): echo 1
     * after 30 ms (660 samples) with the gains 60, echo 2 after 160 ms
     * (3520 samples) with the gains 20. An impulse with a full send: the
     * echo after 660 samples must be the strong one. */
    g_SndMode = 2;
    H_Init();
    w = MakeWav(16, 1, 22050, 8, 0);
    a = H_Load(w, "i");
    smp = (short *)((char *)a + 16);
    for (i = 0; i < 12; i++)
        smp[i] = i < 8 ? 24000 : 0;
    H_Play(a, 0, 0x10000, 0x80, 255, 255 | (127 << 8));
    H_Fill(s_Long, 4000);
    n = 64;
    p1 = Peak(s_Long, n + 660 - 16, n + 660 + 24, 0) + Peak(s_Long, n + 660 - 16, n + 660 + 24, 1);
    p2 = Peak(s_Long, n + 3520 - 16, n + 3520 + 24, 0) + Peak(s_Long, n + 3520 - 16, n + 3520 + 24, 1);
    printf("      echo: peak after 660 samples %ld, after 3520 samples %ld\n", p1, p2);
    Check(p1 > 2 * p2 && p2 > 0, "reverb.def: the gains of line 3 are those of echo 1");
    g_SndMode = 0;

    printf(s_Fails ? "FAIL: %d checks\n" : "PASS: the fixes of the mixer\n", s_Fails);
    return s_Fails ? 1 : 0;
}
#endif

int main(int argc, char **argv)
{
#ifdef FIXTEST
    (void)argc; (void)argv;
    return FixTest();
#endif
    s_Out = fopen(argv[1], "wb");
    if (argc > 2) {
        g_DsChannels = 2;
        Simple();
        fclose(s_Out);
        return 0;
    }
    g_DsChannels = 2;
    Scenario();
    g_DsChannels = 6;
    Scenario();
    fclose(s_Out);
    printf("done\n");
    return 0;
}
