/*
 * binkw32.c -- the binkw32.dll of the modern build: an open-source player
 * for the Bink movies of the game, on the Bink decoders of FFmpeg (LGPL),
 * in place of the proprietary binkw32.dll of RAD Game Tools.
 *
 * build/bink.sh compiles it with the mingw-w64 cross compiler of the
 * build image. The DLL links the FFmpeg DLLs (avformat, avcodec, swscale,
 * avutil) dynamically. Only the modern build installs it; the release
 * build keeps the retail DLL. docs/MODERN.md has the design.
 *
 * THE INTERFACE. dfbhd.exe imports eight functions (binkw32.def; the
 * game's side is src/dfbhd/bink.h). PlayBink (credits.cpp) is the only
 * caller:
 *
 *   BinkSetSoundSystem(BinkOpenDirectSound, 0)
 *   b = BinkOpen(path, 0)
 *   loop: if (!BinkWait(b)) {
 *             BinkDoFrame(b);
 *             BinkCopyToBufferRect(b, texture, pitch, b->Height,
 *                                  0, 0, 0, 0, b->Width, b->Height,
 *                                  type | BINKCOPYALL);
 *             show the texture;
 *             if (b->FrameNum == b->Frames) stop;
 *             BinkNextFrame(b);
 *         }
 *   BinkClose(b)
 *
 * The game reads the first four fields of the BINK structure: Width,
 * Height, Frames, FrameNum (1 is the first frame). The rest of the
 * structure is ours. The type is a Bink surface type: the game selects
 * the first texture format that the device can use, from X8R8G8B8 (3),
 * R5G6B5 (10), X1R5G5B5 (9), A8R8G8B8 (5), A4R4G4B4 (7) and A1R5G5B5 (8).
 *
 * SOUND. The game gives BinkOpenDirectSound to BinkSetSoundSystem; this
 * player does not use DirectSound. When the movie opens, the player
 * decodes all of the first audio track to 16-bit PCM (approximately 15 MB
 * for the longest movie of the game) and gives it to waveOut in one
 * buffer. The sound starts with the first frame. The frames use the same
 * start time (the performance counter). When the game is late, the
 * player skips frames to stay with the sound, as the player of RAD does.
 * If waveOut cannot open, the movie plays without sound.
 *
 * DFSRC_BINK_LOG=<file> in the environment: the player writes one line
 * for each movie that it opens and closes (for the tests).
 *
 * LINUX. build/linux/bink.sh builds the same file as libbinkw32.so, which
 * the game loads when it is there (src/platform/linux/dlls.c, which also
 * gives it the Linux path of the movie). It uses no Win32: below, its few
 * Win32 calls are made on POSIX, and waveOut on SDL2's queued audio (a
 * second audio device beside the game's).
 */

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#else
#include <SDL.h>
#include <time.h>

#define __stdcall
#define MAX_PATH 260
typedef unsigned short WORD;
typedef unsigned int DWORD;
typedef char *LPSTR;
typedef union { long long QuadPart; } LARGE_INTEGER;

static void QueryPerformanceFrequency(LARGE_INTEGER *f) { f->QuadPart = 1000000000LL; }
static void QueryPerformanceCounter(LARGE_INTEGER *c)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    c->QuadPart = (long long)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}
static DWORD GetEnvironmentVariableA(const char *name, char *buf, DWORD size)
{
    const char *v = getenv(name);
    if (!v || !*v)
        return 0;
    snprintf(buf, size, "%s", v);
    return (DWORD)strlen(buf);
}
static void lstrcpynA(char *d, const char *s, int n) { snprintf(d, (size_t)n, "%s", s); }

/* waveOut, as this file uses it: one buffer, played once */
typedef unsigned int MMRESULT;
typedef SDL_AudioDeviceID HWAVEOUT;
#define MMSYSERR_NOERROR 0
#define MMSYSERR_ERROR 1
#define WAVE_FORMAT_PCM 1
#define WAVE_MAPPER ((unsigned int)-1)
#define CALLBACK_NULL 0
typedef struct { WORD wFormatTag, nChannels; DWORD nSamplesPerSec, nAvgBytesPerSec;
                 WORD nBlockAlign, wBitsPerSample, cbSize; } WAVEFORMATEX;
typedef struct { LPSTR lpData; DWORD dwBufferLength; } WAVEHDR;

static MMRESULT waveOutOpen(HWAVEOUT *w, unsigned int dev, const WAVEFORMATEX *f,
                            size_t cb, size_t inst, DWORD fl)
{
    SDL_AudioSpec want, have;
    (void)dev; (void)cb; (void)inst; (void)fl;
    *w = 0;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
        return MMSYSERR_ERROR;
    SDL_zero(want);
    want.freq = (int)f->nSamplesPerSec;
    want.format = AUDIO_S16SYS;
    want.channels = (Uint8)f->nChannels;
    want.samples = 4096;
    *w = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (!*w) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return MMSYSERR_ERROR;
    }
    return MMSYSERR_NOERROR;
}
static MMRESULT waveOutPrepareHeader(HWAVEOUT w, WAVEHDR *h, unsigned int n) { (void)w; (void)h; (void)n; return 0; }
static MMRESULT waveOutUnprepareHeader(HWAVEOUT w, WAVEHDR *h, unsigned int n) { (void)w; (void)h; (void)n; return 0; }
static MMRESULT waveOutWrite(HWAVEOUT w, WAVEHDR *h, unsigned int n)
{
    (void)n;
    if (SDL_QueueAudio(w, h->lpData, h->dwBufferLength) != 0)
        return MMSYSERR_ERROR;
    SDL_PauseAudioDevice(w, 0);
    return MMSYSERR_NOERROR;
}
static MMRESULT waveOutReset(HWAVEOUT w) { SDL_PauseAudioDevice(w, 1); SDL_ClearQueuedAudio(w); return 0; }
static MMRESULT waveOutClose(HWAVEOUT w)
{
    SDL_CloseAudioDevice(w);
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    return 0;
}
#endif

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libavutil/pixdesc.h>

/* The Bink surface types that the game uses (RAD's bink.h). */
#define BINKSURFACE32       3       /* B, G, R, x in memory (X8R8G8B8) */
#define BINKSURFACE32R      4       /* R, G, B, x */
#define BINKSURFACE32A      5       /* B, G, R, A (A8R8G8B8) */
#define BINKSURFACE32RA     6       /* R, G, B, A */
#define BINKSURFACE4444     7       /* A4R4G4B4 */
#define BINKSURFACE5551     8       /* A1R5G5B5 */
#define BINKSURFACE555      9       /* X1R5G5B5 */
#define BINKSURFACE565      10      /* R5G6B5 */
#define BINKSURFACEMASK     15

typedef struct PLAYER PLAYER;

/* The game reads the first four fields; their layout is RAD's. */
typedef struct BINK {
    unsigned int Width;                     /* +0x00 */
    unsigned int Height;                    /* +0x04 */
    unsigned int Frames;                    /* +0x08 */
    unsigned int FrameNum;                  /* +0x0c: 1 is the first frame */
    unsigned int LastFrameNum;              /* +0x10 */
    unsigned int FrameRate;                 /* +0x14: frames per second is */
    unsigned int FrameRateDiv;              /* +0x18: FrameRate / FrameRateDiv */
    PLAYER *player;
} BINK;

struct PLAYER {
    AVFormatContext *fmt;
    AVCodecContext *video;
    int stream;
    AVPacket *pkt;
    AVFrame *frame;
    unsigned int decoded;                   /* frames decoded (frame is the last) */
    int eof;

    struct SwsContext *sws;

    LARGE_INTEGER start;                    /* when the first frame was shown */
    LARGE_INTEGER freq;
    int started;
    unsigned int skipped;                   /* frames not shown (the game was late) */

    HWAVEOUT wave;
    WAVEHDR hdr;
    short *pcm;
    size_t samples;                         /* in pcm, all channels */
    int rate, channels;
    char name[MAX_PATH];
};

/* ---- the log (DFSRC_BINK_LOG) ------------------------------------------ */

static void Log(const char *fmt, ...)
{
    char path[MAX_PATH];
    FILE *f;
    va_list ap;

    if (!GetEnvironmentVariableA("DFSRC_BINK_LOG", path, sizeof(path)))
        return;
    f = fopen(path, "a");
    if (!f)
        return;
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
}

/* ---- sound: the first audio track, as 16-bit PCM ------------------------ */

static short ToS16(float f)
{
    if (f > 1.0f)
        f = 1.0f;
    else if (f < -1.0f)
        f = -1.0f;
    return (short)(f * 32767.0f);
}

/* Adds one decoded frame to *pcm (interleaved), and makes it larger. */
static int AddAudio(AVFrame *fr, short **pcm, size_t *n, size_t *alloc)
{
    int ch = fr->ch_layout.nb_channels;
    int planar = av_sample_fmt_is_planar((enum AVSampleFormat)fr->format);
    enum AVSampleFormat packed = av_get_packed_sample_fmt((enum AVSampleFormat)fr->format);
    size_t need = *n + (size_t)fr->nb_samples * ch;
    int i, c;

    if (packed != AV_SAMPLE_FMT_FLT && packed != AV_SAMPLE_FMT_S16)
        return 0;
    if (need > *alloc) {
        size_t size = *alloc ? *alloc * 2 : (size_t)1 << 20;
        short *p;

        while (size < need)
            size *= 2;
        p = (short *)realloc(*pcm, size * sizeof(short));
        if (!p)
            return 0;
        *pcm = p;
        *alloc = size;
    }
    for (i = 0; i < fr->nb_samples; i++)
        for (c = 0; c < ch; c++) {
            short s;

            if (packed == AV_SAMPLE_FMT_FLT)
                s = planar ? ToS16(((float *)fr->extended_data[c])[i])
                           : ToS16(((float *)fr->extended_data[0])[i * ch + c]);
            else
                s = planar ? ((short *)fr->extended_data[c])[i]
                           : ((short *)fr->extended_data[0])[i * ch + c];
            (*pcm)[(*n)++] = s;
        }
    return 1;
}

/* Decodes the first audio track into p->pcm and opens waveOut for it. The
 * first BinkWait (StartSound) gives the buffer to waveOut: a buffer given
 * now starts to play at once, before the game shows the first frame. */
static void OpenSound(PLAYER *p, const char *path)
{
    AVFormatContext *fmt = NULL;
    AVCodecContext *ctx = NULL;
    AVPacket *pkt = NULL;
    AVFrame *fr = NULL;
    const AVCodec *codec;
    short *pcm = NULL;
    size_t n = 0, alloc = 0;
    int stream, rate = 0, ch = 0;
    WAVEFORMATEX wfx;
    MMRESULT mr;

    if (avformat_open_input(&fmt, path, NULL, NULL) < 0)
        return;
    stream = av_find_best_stream(fmt, AVMEDIA_TYPE_AUDIO, -1, -1, NULL, 0);
    if (stream < 0)
        goto done;
    codec = avcodec_find_decoder(fmt->streams[stream]->codecpar->codec_id);
    if (!codec || !(ctx = avcodec_alloc_context3(codec)) ||
        avcodec_parameters_to_context(ctx, fmt->streams[stream]->codecpar) < 0 ||
        avcodec_open2(ctx, codec, NULL) < 0)
        goto done;
    pkt = av_packet_alloc();
    fr = av_frame_alloc();
    if (!pkt || !fr)
        goto done;
    for (;;) {
        int eof = av_read_frame(fmt, pkt) < 0;

        if (!eof && pkt->stream_index != stream) {
            av_packet_unref(pkt);
            continue;
        }
        avcodec_send_packet(ctx, eof ? NULL : pkt);
        av_packet_unref(pkt);
        while (avcodec_receive_frame(ctx, fr) == 0) {
            rate = fr->sample_rate;
            ch = fr->ch_layout.nb_channels;
            if (!AddAudio(fr, &pcm, &n, &alloc))
                goto done;
        }
        if (eof)
            break;
    }
    if (!n || rate <= 0 || ch < 1 || ch > 2)
        goto done;
    p->rate = rate;
    p->channels = ch;
    p->samples = n;

    memset(&wfx, 0, sizeof(wfx));
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = (WORD)ch;
    wfx.nSamplesPerSec = (DWORD)rate;
    wfx.wBitsPerSample = 16;
    wfx.nBlockAlign = (WORD)(ch * 2);
    wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;
    mr = waveOutOpen(&p->wave, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL);
    if (mr != MMSYSERR_NOERROR) {
        Log("%s: waveOutOpen failed (%u): no sound", p->name, (unsigned)mr);
        p->wave = 0;
        goto done;
    }
    memset(&p->hdr, 0, sizeof(p->hdr));
    p->hdr.lpData = (LPSTR)pcm;
    p->hdr.dwBufferLength = (DWORD)(n * sizeof(short));
    if (waveOutPrepareHeader(p->wave, &p->hdr, sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
        waveOutClose(p->wave);
        p->wave = 0;
        goto done;
    }
    p->pcm = pcm;
    pcm = NULL;

done:
    free(pcm);
    av_frame_free(&fr);
    av_packet_free(&pkt);
    avcodec_free_context(&ctx);
    avformat_close_input(&fmt);
}

static void CloseSound(PLAYER *p)
{
    if (p->wave) {
        waveOutReset(p->wave);
        waveOutUnprepareHeader(p->wave, &p->hdr, sizeof(WAVEHDR));
        waveOutClose(p->wave);
        p->wave = 0;
    }
    free(p->pcm);
    p->pcm = NULL;
}

/* With the first frame: the sound starts. */
static void StartSound(PLAYER *p)
{
    if (p->wave && waveOutWrite(p->wave, &p->hdr, sizeof(WAVEHDR)) != MMSYSERR_NOERROR)
        CloseSound(p);
}

/* ---- video -------------------------------------------------------------- */

/* Decodes until the frame FrameNum is in p->frame. At the end of the file,
 * the last frame stays. */
static void Decode(BINK *b)
{
    PLAYER *p = b->player;

    while (p->decoded < b->FrameNum) {
        int r = avcodec_receive_frame(p->video, p->frame);

        if (r == 0) {
            p->decoded++;
            continue;
        }
        if (r != AVERROR(EAGAIN) || p->eof)
            return;
        if (av_read_frame(p->fmt, p->pkt) < 0) {
            p->eof = 1;
            avcodec_send_packet(p->video, NULL);
            continue;
        }
        if (p->pkt->stream_index == p->stream)
            avcodec_send_packet(p->video, p->pkt);
        av_packet_unref(p->pkt);
    }
}

static double Elapsed(PLAYER *p)
{
    LARGE_INTEGER now;

    QueryPerformanceCounter(&now);
    return (double)(now.QuadPart - p->start.QuadPart) / (double)p->freq.QuadPart;
}

static void FreePlayer(PLAYER *p)
{
    CloseSound(p);
    sws_freeContext(p->sws);
    av_frame_free(&p->frame);
    av_packet_free(&p->pkt);
    avcodec_free_context(&p->video);
    avformat_close_input(&p->fmt);
    free(p);
}

/* ---- the exports (binkw32.def gives them RAD's decorated names) --------- */

#ifndef _WIN32
#undef __stdcall
#define __stdcall __attribute__((visibility("default")))
#endif

/* RAD's returns the function that opens its DirectSound output; the game
 * only gives it to BinkSetSoundSystem. */
void *__stdcall BinkOpenDirectSound(unsigned int param)
{
    (void)param;
    return (void *)BinkOpenDirectSound;
}

/* The sound goes to waveOut (see the top of the file). */
int __stdcall BinkSetSoundSystem(void *open, unsigned int param)
{
    (void)open;
    (void)param;
    return 1;
}

BINK *__stdcall BinkOpen(const char *path, unsigned int flags)
{
    BINK *b;
    PLAYER *p;
    AVStream *st;
    const AVCodec *codec;
    AVRational fps;

    (void)flags;
    av_log_set_level(AV_LOG_QUIET);
    b = (BINK *)calloc(1, sizeof(BINK));
    p = (PLAYER *)calloc(1, sizeof(PLAYER));
    if (!b || !p)
        goto fail;
    b->player = p;
    lstrcpynA(p->name, path, sizeof(p->name));

    if (avformat_open_input(&p->fmt, path, NULL, NULL) < 0)
        goto fail;
    p->stream = av_find_best_stream(p->fmt, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
    if (p->stream < 0)
        goto fail;
    st = p->fmt->streams[p->stream];
    codec = avcodec_find_decoder(st->codecpar->codec_id);
    if (!codec || !(p->video = avcodec_alloc_context3(codec)) ||
        avcodec_parameters_to_context(p->video, st->codecpar) < 0 ||
        avcodec_open2(p->video, codec, NULL) < 0)
        goto fail;
    p->pkt = av_packet_alloc();
    p->frame = av_frame_alloc();
    if (!p->pkt || !p->frame)
        goto fail;

    /* The Bink demuxer gives the video stream the time base 1 / the frame
     * rate. */
    fps = av_inv_q(st->time_base);
    if (fps.num <= 0 || fps.den <= 0)
        fps = av_make_q(30, 1);
    b->Width = (unsigned int)st->codecpar->width;
    b->Height = (unsigned int)st->codecpar->height;
    b->Frames = (unsigned int)(st->nb_frames > 0 ? st->nb_frames : st->duration);
    if ((int)b->Frames < 1)
        b->Frames = 1;
    b->FrameNum = 1;
    b->FrameRate = (unsigned int)fps.num;
    b->FrameRateDiv = (unsigned int)fps.den;
    QueryPerformanceFrequency(&p->freq);

    OpenSound(p, path);
    Decode(b);
    Log("%s: open: %ux%u, %u frames at %u/%u fps; sound %d Hz x %d, %u samples%s",
        p->name, b->Width, b->Height, b->Frames, b->FrameRate, b->FrameRateDiv,
        p->rate, p->channels, (unsigned)p->samples,
        p->wave ? ", waveOut open" : p->samples ? ", waveOut failed" : "");
    return b;

fail:
    Log("%s: cannot open", path);
    if (p)
        FreePlayer(p);
    free(b);
    return NULL;
}

void __stdcall BinkClose(BINK *b)
{
    if (!b)
        return;
    Log("%s: close at frame %u of %u (%u not shown), %.2f s",
        b->player->name, b->FrameNum, b->Frames, b->player->skipped,
        b->player->started ? Elapsed(b->player) : 0.0);
    FreePlayer(b->player);
    free(b);
}

/* Not 0 while it is too early to show the frame FrameNum. */
int __stdcall BinkWait(BINK *b)
{
    PLAYER *p;

    if (!b)
        return 0;
    p = b->player;
    if (!p->started) {
        p->started = 1;
        QueryPerformanceCounter(&p->start);
        StartSound(p);
        return 0;
    }
    return Elapsed(p) < (double)(b->FrameNum - 1) * b->FrameRateDiv / b->FrameRate;
}

int __stdcall BinkDoFrame(BINK *b)
{
    if (b)
        Decode(b);
    return 0;
}

/* The next frame; or, when the game is late (a slow machine, a stall), the
 * frame for the time now, so that the picture stays with the sound. The
 * frames between are decoded (each Bink frame needs the frame before it)
 * but not shown. Never after Frames: the game stops when FrameNum is
 * Frames. */
void __stdcall BinkNextFrame(BINK *b)
{
    PLAYER *p;
    unsigned int due;

    if (!b)
        return;
    p = b->player;
    b->LastFrameNum = b->FrameNum;
    if (b->FrameNum < b->Frames)
        b->FrameNum++;
    if (p->started) {
        due = (unsigned int)(Elapsed(p) * b->FrameRate / b->FrameRateDiv) + 1;
        if (due > b->Frames)
            due = b->Frames;
        if (due > b->FrameNum) {
            p->skipped += due - b->FrameNum;
            b->FrameNum = due;
        }
    }
}

/* Converts the rectangle srcx, srcy, srcw, srch of the frame into dest at
 * destx, desty, in the surface type of flags. */
int __stdcall BinkCopyToBufferRect(BINK *b, void *dest, int pitch, unsigned int destheight,
                                   unsigned int destx, unsigned int desty,
                                   unsigned int srcx, unsigned int srcy,
                                   unsigned int srcw, unsigned int srch, unsigned int flags)
{
    PLAYER *p;
    AVFrame *fr;
    const AVPixFmtDescriptor *desc;
    enum AVPixelFormat out;
    int bpp, i, y;
    unsigned short set = 0;
    const uint8_t *src[4];
    uint8_t *dst[4] = { NULL, NULL, NULL, NULL };
    int dstpitch[4] = { 0, 0, 0, 0 };

    if (!b || !dest)
        return 0;
    p = b->player;
    Decode(b);
    fr = p->frame;
    if (!p->decoded || !fr->data[0])
        return 0;

    switch (flags & BINKSURFACEMASK) {
    case BINKSURFACE32:   out = AV_PIX_FMT_BGR0;     bpp = 4; break;
    case BINKSURFACE32R:  out = AV_PIX_FMT_RGB0;     bpp = 4; break;
    case BINKSURFACE32A:  out = AV_PIX_FMT_BGRA;     bpp = 4; break;
    case BINKSURFACE32RA: out = AV_PIX_FMT_RGBA;     bpp = 4; break;
    case BINKSURFACE4444: out = AV_PIX_FMT_RGB444LE; bpp = 2; set = 0xf000; break;
    case BINKSURFACE5551: out = AV_PIX_FMT_RGB555LE; bpp = 2; set = 0x8000; break;
    case BINKSURFACE555:  out = AV_PIX_FMT_RGB555LE; bpp = 2; break;
    case BINKSURFACE565:  out = AV_PIX_FMT_RGB565LE; bpp = 2; break;
    default:              return 0;
    }

    /* The rectangle: in the frame, even (the chroma has half the size). */
    srcx &= ~1u;
    srcy &= ~1u;
    if (srcx >= (unsigned int)fr->width || srcy >= (unsigned int)fr->height)
        return 0;
    if (srcw > (unsigned int)fr->width - srcx)
        srcw = (unsigned int)fr->width - srcx;
    if (srch > (unsigned int)fr->height - srcy)
        srch = (unsigned int)fr->height - srcy;
    if (destheight && desty + srch > destheight)
        srch = destheight > desty ? (destheight - desty) & ~1u : 0;
    if (!srcw || !srch)
        return 0;

    desc = av_pix_fmt_desc_get((enum AVPixelFormat)fr->format);
    for (i = 0; i < 4; i++) {
        int sx = (int)srcx, sy = (int)srcy;

        if (!fr->data[i]) {
            src[i] = NULL;
            continue;
        }
        if (i == 1 || i == 2) {
            sx >>= desc->log2_chroma_w;
            sy >>= desc->log2_chroma_h;
        }
        src[i] = fr->data[i] + sy * fr->linesize[i] + sx;
    }

    p->sws = sws_getCachedContext(p->sws, (int)srcw, (int)srch, (enum AVPixelFormat)fr->format,
                                  (int)srcw, (int)srch, out,
                                  SWS_BICUBIC | SWS_ACCURATE_RND | SWS_FULL_CHR_H_INT,
                                  NULL, NULL, NULL);
    if (!p->sws)
        return 0;
    dst[0] = (uint8_t *)dest + desty * pitch + destx * bpp;
    dstpitch[0] = pitch;
    sws_scale(p->sws, src, fr->linesize, 0, (int)srch, dst, dstpitch);

    /* The alpha bits of the 16-bit types with alpha: opaque. */
    if (set)
        for (y = 0; y < (int)srch; y++) {
            unsigned short *px = (unsigned short *)(dst[0] + y * pitch);

            for (i = 0; i < (int)srcw; i++)
                px[i] |= set;
        }
    return 0;
}
