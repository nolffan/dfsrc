/*
 * binktest.c -- compares two binkw32.dll: it plays a Bink movie through
 * the eight functions that dfbhd.exe imports, as fast as it can (no
 * BinkWait), and writes the frames that you select as PPM pictures.
 * build/bink.sh test builds it; run it under Wine in the directory of the
 * binkw32.dll to test (docs/MODERN.md):
 *
 *   wine binktest.exe <movie.bik> <out prefix> <frame> [<frame> ...]
 *   wine binktest.exe <movie.bik> -play
 *
 * With -play, it plays the movie in real time as the game does (BinkWait),
 * with its sound, and shows no picture: a test of the sound output.
 * It uses the surface type 3 (X8R8G8B8), as the game does on a device
 * that has that format. It prints the size, the frame count and the time
 * of the decode.
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned int Width, Height, Frames, FrameNum;
} BINK;

typedef void *(__stdcall *OPENDS)(unsigned int);
typedef int (__stdcall *SETSOUND)(void *, unsigned int);
typedef BINK *(__stdcall *OPEN)(const char *, unsigned int);
typedef int (__stdcall *ONE)(BINK *);
typedef void (__stdcall *NEXT)(BINK *);
typedef int (__stdcall *COPYRECT)(BINK *, void *, int, unsigned int, unsigned int,
                                  unsigned int, unsigned int, unsigned int,
                                  unsigned int, unsigned int, unsigned int);

static FARPROC Get(HMODULE m, const char *name)
{
    FARPROC f = GetProcAddress(m, name);

    if (!f) {
        fprintf(stderr, "binktest: binkw32.dll has no %s\n", name);
        exit(1);
    }
    return f;
}

int main(int argc, char **argv)
{
    HMODULE m;
    BINK *b;
    unsigned char *buf, *rgb;
    unsigned int want, x, y;
    int i, next = 3;
    DWORD t0;

    if (argc < 4 && !(argc == 3 && !strcmp(argv[2], "-play"))) {
        fprintf(stderr, "usage: binktest <movie.bik> <out prefix> <frame>...\n");
        return 2;
    }
    m = LoadLibraryA("binkw32.dll");
    if (!m) {
        fprintf(stderr, "binktest: no binkw32.dll\n");
        return 1;
    }
    ((SETSOUND)Get(m, "_BinkSetSoundSystem@8"))(
        ((OPENDS)Get(m, "_BinkOpenDirectSound@4")), 0);
    b = ((OPEN)Get(m, "_BinkOpen@8"))(argv[1], 0);
    if (!b) {
        fprintf(stderr, "binktest: BinkOpen failed\n");
        return 1;
    }
    printf("%s: %ux%u, %u frames\n", argv[1], b->Width, b->Height, b->Frames);
    buf = malloc(b->Width * b->Height * 4);
    rgb = malloc(b->Width * b->Height * 3);
    t0 = GetTickCount();
    if (!strcmp(argv[2], "-play")) {
        while (1) {
            if (!((ONE)Get(m, "_BinkWait@4"))(b)) {
                ((ONE)Get(m, "_BinkDoFrame@4"))(b);
                if (b->FrameNum >= b->Frames)
                    break;
                ((NEXT)Get(m, "_BinkNextFrame@4"))(b);
            }
            Sleep(1);
        }
        next = argc;
    }
    while (next < argc) {
        want = (unsigned int)atoi(argv[next]);
        ((ONE)Get(m, "_BinkDoFrame@4"))(b);
        if (b->FrameNum == want) {
            char name[MAX_PATH];
            FILE *f;

            ((COPYRECT)Get(m, "_BinkCopyToBufferRect@44"))(b, buf, b->Width * 4, b->Height,
                0, 0, 0, 0, b->Width, b->Height, 3 | 0x80000000u);
            for (y = 0; y < b->Height; y++)
                for (x = 0; x < b->Width; x++) {
                    unsigned char *s = buf + (y * b->Width + x) * 4;
                    unsigned char *d = rgb + (y * b->Width + x) * 3;

                    d[0] = s[2];
                    d[1] = s[1];
                    d[2] = s[0];
                }
            sprintf(name, "%s-%05u.ppm", argv[2], want);
            f = fopen(name, "wb");
            fprintf(f, "P6\n%u %u\n255\n", b->Width, b->Height);
            fwrite(rgb, 3, b->Width * b->Height, f);
            fclose(f);
            next++;
        }
        if (b->FrameNum >= b->Frames)
            break;
        ((NEXT)Get(m, "_BinkNextFrame@4"))(b);
    }
    printf("decoded to frame %u in %lu ms\n", b->FrameNum, (unsigned long)(GetTickCount() - t0));
    ((NEXT)Get(m, "_BinkClose@4"))(b);
    for (i = next; i < argc; i++)
        printf("frame %s: not in the movie\n", argv[i]);
    return 0;
}
