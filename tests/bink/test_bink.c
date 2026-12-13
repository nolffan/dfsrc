/* tests/bink/test_bink.c -- the movie player on Linux, as the game calls it
 * (credits.cpp's PlayBink): through dlls.c's stand-ins, with a Windows path
 * in the wrong case, into libbinkw32.so beside the program.
 *
 * The movie (run.sh makes it with ffmpeg): 64x48, 15 frames a second, one
 * second red and one blue, two seconds of a 440 Hz tone. The player decodes
 * any format of FFmpeg's, so a lossless clip stands in for a .bik, whose
 * colours can be checked exactly. */
#include <windows.h>

#include <stdio.h>
#include <string.h>

static int g_Fail, g_Count;
#define CHECK(x) do { g_Count++; if (!(x)) { g_Fail++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

/* dlls.c's stand-ins, as the game's bink.h has them */
typedef struct { unsigned int Width, Height, Frames, FrameNum; } BINKHEAD;
void *BinkOpenDirectSound(unsigned int);
int BinkSetSoundSystem(void *, unsigned int);
void *BinkOpen(const char *, unsigned int);
int BinkWait(void *);
int BinkDoFrame(void *);
int BinkCopyToBufferRect(void *, void *, int, unsigned int, unsigned int, unsigned int,
                         unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
void BinkNextFrame(void *);
void BinkClose(void *);

#define BINKSURFACE32 3
#define BINKSURFACE565 10
#define BINKCOPYALL 0x80000000u

static int is_col(DWORD px, DWORD want)
{
    int i;
    for (i = 0; i < 24; i += 8) {
        int d = (int)((px >> i) & 255) - (int)((want >> i) & 255);
        if (d < -8 || d > 8)
            return 0;
    }
    return 1;
}

int main(void)
{
    static DWORD buf[64 * 48];
    static WORD buf16[64 * 48];
    BINKHEAD *b;
    DWORD t0, t;
    unsigned int shown = 0, first = 0, last = 0;

    CHECK(BinkOpen("MOVIES\\nothere.bik", 0) == NULL);
    BinkSetSoundSystem(BinkOpenDirectSound, 0);
    b = (BINKHEAD *)BinkOpen("movies\\TEST.AVI", 0);
    CHECK(b != NULL);
    if (!b) {
        printf("%d checks, %d failed\n", g_Count, g_Fail);
        return 1;
    }
    CHECK(b->Width == 64 && b->Height == 48);
    CHECK(b->Frames == 30);
    CHECK(b->FrameNum == 1);

    t0 = GetTickCount();
    for (;;) {
        if (BinkWait(b)) {
            Sleep(1);
            continue;
        }
        BinkDoFrame(b);
        memset(buf, 0, sizeof(buf));
        BinkCopyToBufferRect(b, buf, 64 * 4, b->Height, 0, 0, 0, 0, b->Width, b->Height,
                             BINKSURFACE32 | BINKCOPYALL);
        shown++;
        if (b->FrameNum == 1)
            first = buf[24 * 64 + 32] & 0xffffff;
        if (b->FrameNum == b->Frames) {
            last = buf[24 * 64 + 32] & 0xffffff;
            BinkCopyToBufferRect(b, buf16, 64 * 2, b->Height, 0, 0, 0, 0, b->Width, b->Height,
                                 BINKSURFACE565 | BINKCOPYALL);
            break;
        }
        BinkNextFrame(b);
        if (GetTickCount() - t0 > 10000)
            break;
    }
    t = GetTickCount() - t0;
    CHECK(is_col(first, 0xff0000));            /* red: B, G, R, x in memory */
    CHECK(is_col(last, 0x0000ff));             /* blue */
    CHECK(buf16[10 * 64 + 10] == 0x001f);      /* blue in R5G6B5 */
    CHECK(t >= 1800 && t <= 2600);             /* in time: 29 frame times */
    CHECK(shown >= 20 && shown <= 30);
    BinkClose(b);
    printf("%d checks, %d failed (%u frames shown in %u ms)\n", g_Count, g_Fail, shown, (unsigned)t);
    return g_Fail != 0;
}
