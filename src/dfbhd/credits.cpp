// credits.cpp -- the credits of the menus (nlist.kda: the names that
// scroll up, SCROLL_RATE; the button "bB_BackCred"), the video player of
// the menus (an interface of a video at 0xa116f0) and the start of a game
// from the menus ("initbms").
// Reconstructed for dfsrc from dfbhd.exe (0x4d6700..0x4d7590). The name
// of the file is ours. The XCU entry 0x4d6700 opens it; menus.cpp (P8)
// starts at 0x4d7590.

#include <string.h>
#include "menu.h"

// A line of the credits (0xac bytes, a list from g_CreditLines).
struct CREDITLINE {
    char unknown00[0xa0];
    float y;                                    // +0xa0
    WNDPRIM *wnd;                               // +0xa4
    CREDITLINE *next;                           // +0xa8
};

// The state of the credits (0x24 bytes, 0xa11730).
struct CREDITS {
    float rate;                                 // +0x00, SCROLL_RATE
    int unknown04[8];
};

// An interface of the video player (a COM object).
struct IVIDEO {
    virtual long __stdcall QueryInterface(void *iid, void **out) = 0;
    virtual unsigned long __stdcall AddRef(void) = 0;
    virtual unsigned long __stdcall Release(void) = 0;
};

// The state of the video player (0xa116e8). Its constructor is empty.
struct VIDEOSTATE {
    int unknown00;
    VIDEOSTATE() {}
};

extern "C" {
void EndGame(void);                                          // 0x4b4610 (gameloop.cpp)
int GameLoop(void);                                          // 0x4b4970 (gameloop.cpp)
void GameLoopRestart(void);                                  // 0x4b5c30 (gameloop.cpp)
void SetHudMode(int mode);                                   // 0x501830

void VideoDone(void);
void VideoFrame(void);
void credits_Unknown4d6e80(void);
int credits_Unknown4d6eb0(void);
void credits_Unknown4d6ed0(void);
int credits_Load(char *file);
void credits_init(void);
void credits_back(BUTTONPRIM *b, int state);
void credits_render(void);
void credits_Draw(void);                                     // 0x4d71c0
void VideoUpdate(void);                                      // 0x4d69e0
}

VIDEOSTATE g_VideoState;                                     // 0xa116e8
int g_VideoOpen;                                             // 0xa116ec
IVIDEO *g_Video;                                             // 0xa116f0
int g_a11728;                                                // 0xa11728, a game from the menus runs
CREDITS g_Credits;                                           // 0xa11730
CREDITLINE *g_CreditLines;                                   // 0xa11750
extern char g_9f25a9;                                        // 0x9f25a9

// 0x4d6710: the end of the video: its interface is released.
void VideoDone(void)
{
    if (g_VideoOpen && g_Video) {
        g_Video->Release();
        g_Video = 0;
    }
}

// 0x4d6740: a frame of the video.
void VideoFrame(void)
{
    if (g_VideoOpen)
        VideoUpdate();
}

// 0x4d6e80: the end of the game that the menus started.
void credits_Unknown4d6e80(void)
{
    if (g_a11728) {
        EndGame();
        g_a11728 = 0;
        g_9f25a9 = 0;
        SetHudMode(3);
    }
}

// 0x4d6eb0: a frame of the game that the menus started.
int credits_Unknown4d6eb0(void)
{
    if (g_a11728)
        return GameLoop();
    return 0;
}

// 0x4d6ed0
void credits_Unknown4d6ed0(void)
{
    GameLoopRestart();
}

// 0x4d73e0 ("credits_init")
void credits_init(void)
{
    credits_Load("nlist.kda");
}

// 0x4d73f0 ("credits_render"): the lines scroll up; when the last one
// is out of the screen, the credits end as with the button
// "bB_BackCred".
void credits_render(void)
{
    CREDITLINE *l;
    CREDITLINE *last;
    BUTTONPRIM *b;
    CREDITLINE *next;

    last = 0;
    for (l = g_CreditLines; l; l = l->next) {
        l->y -= g_Credits.rate;
        if (l->wnd && l->wnd->img) {
            l->wnd->y = (int)l->y;
            if (l->wnd->img->h + l->wnd->y < 0)
                l->wnd->active = 0;
        }
        last = l;
    }
    if (last && last->y < -50.0f) {
        b = button_Find("bB_BackCred");
        while (g_CreditLines) {
            next = g_CreditLines->next;
            if (g_CreditLines->wnd) {
                g_CreditLines->wnd->active = 0;
                wnd_Unload(g_CreditLines->wnd);
            }
            fmem_Free(g_CreditLines);
            g_CreditLines = next;
        }
        memset(&g_Credits, 0, sizeof(g_Credits));
        menus_Back(b, 1);
        menus_StopSound();
        menus_Unknown4e92a0();
    }
    credits_Draw();
}

// 0x4d7500 ("credits_back"): the lines of the credits are freed.
void credits_back(BUTTONPRIM *b, int state)
{
    CREDITLINE *next;

    if (!state)
        return;
    while (g_CreditLines) {
        next = g_CreditLines->next;
        if (g_CreditLines->wnd) {
            g_CreditLines->wnd->active = 0;
            wnd_Unload(g_CreditLines->wnd);
        }
        fmem_Free(g_CreditLines);
        g_CreditLines = next;
    }
    memset(&g_Credits, 0, sizeof(g_Credits));
    menus_Back(b, state);
    menus_StopSound();
    menus_Unknown4e92a0();
}
