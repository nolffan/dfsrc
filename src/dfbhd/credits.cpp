// credits.cpp -- the credits of the menus (nlist.kda: the names that
// scroll up, SCROLL_RATE; the button "bB_BackCred"), the video player of
// the menus (an interface of a video at 0xa116f0) and the start of a game
// from the menus ("initbms").
// Reconstructed for dfsrc from dfbhd.exe (0x4d6700..0x4d7590). The name
// of the file is ours. The XCU entry 0x4d6700 opens it; menus.cpp (P8)
// starts at 0x4d7590.

#include "dfint.h"
#include <stdio.h>
#include <string.h>
#include "menu.h"
#include <d3d8.h>
#include "bink.h"
#include "display.h"

// GLib2 (glib.h, P13; glib.h and nlib.h do not go in one file).
class GTexture;
class GMaterial;
class GHW;
struct GSTAGE {
    DWORD state[9];
};
struct GSTAGEDESC {
    DWORD color[4];                             // +0x00
    GSTAGE stage0;                              // +0x10
    GSTAGE stage1;                              // +0x34
    GSTAGE stage2;                              // +0x58
    GSTAGE stage3;                              // +0x7c
    DWORD value;                                // +0xa0
};
extern GHW g_Ghw;                                            // 0xe9e560 (gdevice.cpp)
#define g_GhwFormat (*(D3DFORMAT *)((char *)&g_Ghw + 0x3c))  // g_Ghw.m_3c: the format of the adapter
void Ghw_GetViewport(RECT *r);                               // 0x5a9220
int Ghw_SelectMaterial(GMaterial *m, DWORD flags);           // 0x5a9ca0
int Ghw_DrawRect(const float *uv, const float *pos);         // 0x5aa550
IDirect3DDevice8 *Ghw_GetDevice();                           // 0x5aaf80
GMaterial *Ghw_NewStageMaterial(GTexture *t, GSTAGEDESC *desc, int pass); // 0x5ab620

// A line of the credits (0xac bytes, a list from g_CreditLines).
struct CREDITLINE {
    char text[0x80];                            // +0x00: "~name" is a window
    char font[0x20];                            // +0x80
    float y;                                    // +0xa0
    WNDPRIM *wnd;                               // +0xa4
    CREDITLINE *next;                           // +0xa8
};

// The state of the credits (0x24 bytes, 0xa11730; the section "ENV" of
// the file).
struct CREDITS {
    float rate;                                 // +0x00, SCROLL_RATE
    int centerX;                                // +0x04, CENTER_X
    int top;                                    // +0x08, TOP_Y
    int bottom;                                 // +0x0c, BOTTOM_Y
    int space;                                  // +0x10: this character is a space
    int comma;                                  // +0x14: this character is a comma
    int lineSpace;                              // +0x18, VERTICAL_SPACE
    int y;                                      // +0x1c: of the next line
    CREDITLINE *lines;                          // +0x20
};

// The state of the video player (0x3c bytes, 0xa116e8). Its constructor
// is empty.
struct VIDEOSTATE {
    int unknown00;                              // +0x00
    int open;                                   // +0x04
    IDirect3DTexture8 *tex;                     // +0x08: the frame
    GMaterial *mat;                             // +0x0c
    D3DFORMAT format;                           // +0x10: of tex
    unsigned int type;                          // +0x14: the Bink surface type of format
    int bpp;                                    // +0x18: the bytes of a pixel
    float uv[4];                                // +0x1c: the part of tex with the frame
    float rect[4];                              // +0x2c: the screen
    VIDEOSTATE() {}
};

// A pixel format that the video can use for its texture.
struct VIDEOFORMAT {
    D3DFORMAT format;
    unsigned int type;                          // the Bink surface type
    int bpp;
    int alpha;
};

extern "C" {
void EndGame(void);                                          // 0x4b4610 (gameloop.cpp)
int GameLoop(void);                                          // 0x4b4970 (gameloop.cpp)
void GameLoopRestart(void);                                  // 0x4b5c30 (gameloop.cpp)
void SetHudMode(int mode);                                   // 0x501830

void VideoDone(void);
void VideoFrame(void);
void StartMenuGame(char *mission);
void Unknown4b8fb0(void);                                    // 0x4b8fb0 (gameloop.cpp)
void StartMission(int a);                                   // 0x4b9460 (gameloop.cpp)
void credits_Unknown4d6e80(void);
int credits_Unknown4d6eb0(void);
void credits_Unknown4d6ed0(void);
void credits_Load(char *file);
void credits_init(void);
void credits_back(BUTTONPRIM *b, int state);
void credits_render(void);
void credits_Draw(void);                                     // 0x4d71c0
int VideoUpdate(void);                                       // 0x4d69e0
}

VIDEOSTATE g_VideoState;                                     // 0xa116e8
HBINK g_Bink;                                                // 0xa11724
int g_a11728;                                                // 0xa11728, a game from the menus runs
CREDITS g_Credits;                                           // 0xa11730
#define g_CreditLines g_Credits.lines                        // 0xa11750
extern char g_9f25a9;                                        // 0x9f25a9
extern short g_9f246e;                                       // 0x9f246e
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_IsHost;                                         // 0x9f2190
extern int g_9f2194;                                         // 0x9f2194
extern int g_MaxPlayers;                                     // 0x9f2198
extern int g_9f21a0;                                         // 0x9f21a0
extern int g_GameType;                                       // 0x9f21a4
extern int g_9f212c;                                         // 0x9f212c
#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern int g_MissionsOver;                                   // 0x9f52bc
#define g_SysWidth (g_Sys.screenW)                           // 0xf65520 (nlib.h)
#define g_SysHeight (g_Sys.screenH)                          // 0xf65524
#define g_SysWindowed (g_Sys.windowed)                       // 0xf65528

// 0x4d6710: the end of the video: its interface is released.
void VideoDone(void)
{
    if (g_VideoState.open && g_VideoState.tex) {
        g_VideoState.tex->Release();
        g_VideoState.tex = 0;
    }
}

// 0x4d6740: a frame of the video.
void VideoFrame(void)
{
    if (g_VideoState.open)
        VideoUpdate();
}

// 0x4d6750: plays the Bink video path (the intro) on the whole screen,
// until its last frame or a key Escape or Space.
// The loop is "while (1)" (a "for (;;)" makes a copy of the loop head
// at its end). The clear depth is 32767/32768.
void PlayBink(char *path)
{
    D3DLOCKED_RECT lr;
    GSTAGEDESC desc;
    int key;
    IDirect3DDevice8 *dev;

    memset(&g_VideoState, 0, sizeof(g_VideoState));
    BinkSetSoundSystem((void *)BinkOpenDirectSound, 0);
    if (!Ghw_BeginScene()) {
        Ghw_SetClearColor(0);
        Ghw_SetClearZ(0.99996948f);
        Ghw_Clear(0, 3);
        Ghw_EndScene();
        Ghw_Present();
    }
    g_Bink = BinkOpen(path, 0);
    if (!g_Bink)
        return;
    if (!VideoUpdate())
        return;
    g_VideoState.open = 1;
    Ghw_SetE9eeb8((DFINT)VideoDone, (DFINT)VideoFrame);
    memset(&desc, 0, sizeof(desc));
    desc.color[3] = 0;
    desc.color[1] = 2;
    desc.color[2] = 1;
    desc.stage0.state[4] = 2;
    desc.stage0.state[6] = 2;
    desc.stage0.state[7] = 0;
    desc.stage0.state[0] = 3;
    desc.stage0.state[2] = 2;
    desc.stage0.state[3] = 0;
    desc.color[0] = 1;
    g_VideoState.mat = Ghw_NewStageMaterial(0, &desc, 0x700000);
    Ghw_EndScene();
    while (1) {
        sys_Pump();
        Sleep(0);
        if (g_Sys.quit)
            break;
        key = key_Any();
        if (key && ((char)key == 0x1b || (char)key == ' '))
            break;
        if (!BinkWait(g_Bink) && !Ghw_TestDevice()) {
            BinkDoFrame(g_Bink);
            if (g_VideoState.tex->LockRect(0, &lr, 0, 0) >= 0) {
                BinkCopyToBufferRect(g_Bink, lr.pBits, lr.Pitch, g_Bink->Height, 0, 0, 0, 0,
                                     g_Bink->Width, g_Bink->Height,
                                     g_VideoState.type | BINKCOPYALL);
                g_VideoState.tex->UnlockRect(0);
            }
            if (!Ghw_BeginScene()) {
                Ghw_SetClearColor(0);
                Ghw_SetClearZ(0.99996948f);
                Ghw_Clear(0, 3);
                dev = Ghw_GetDevice();
                Ghw_SelectMaterial(g_VideoState.mat, 0);
                dev->SetTexture(0, g_VideoState.tex);
                Ghw_DrawRect(g_VideoState.uv, g_VideoState.rect);
                Ghw_EndScene();
                Ghw_Present();
            }
            if (g_Bink->FrameNum == g_Bink->Frames)
                break;
            BinkNextFrame(g_Bink);
        }
    }
    Ghw_SetE9eeb8((DFINT)menus_Unknown4dbcc0, (DFINT)menus_Unknown4dbcd0);
    if (g_VideoState.tex) {
        g_VideoState.tex->Release();
        g_VideoState.tex = 0;
    }
    BinkClose(g_Bink);
    g_Bink = 0;
    memset(&g_VideoState, 0, sizeof(g_VideoState));
}

// 0x4d69e0: makes the texture of the frames of the video: the first
// format of the list that the device can use, the size of the video (the
// next powers of two when the device needs them), all black. The video
// goes on the whole viewport. 0 when the device cannot make the texture.
// near: registers (retail keeps dev in ebx, w in edi, h in esi).
int VideoUpdate(void)
{
    IDirect3DTexture8 *tex = 0;
    int w, h;
    IDirect3DDevice8 *dev;
    IDirect3D8 *d3d;
    int i, y;
    int size;
    unsigned char *line;
    D3DLOCKED_RECT lr;
    RECT vp, vp2;
    D3DCAPS8 caps;
    VIDEOFORMAT fmts[6];

    dev = Ghw_GetDevice();
    h = g_Bink->Height;
    w = g_Bink->Width;
    dev->GetDeviceCaps(&caps);
    if (caps.TextureCaps & D3DPTEXTURECAPS_NONPOW2CONDITIONAL) {
        Ghw_GetViewport(&vp);
        g_VideoState.uv[0] = 0;
        g_VideoState.uv[1] = 0;
        g_VideoState.uv[2] = 1.0f;
        g_VideoState.uv[3] = 1.0f;
        g_VideoState.rect[0] = (float)vp.left;
        g_VideoState.rect[1] = (float)vp.top;
        g_VideoState.rect[2] = (float)vp.right;
        g_VideoState.rect[3] = (float)vp.bottom;
    } else {
        if (w > 0x400)
            w = 0x800;
        else if (w > 0x200)
            w = 0x400;
        else if (w > 0x100)
            w = 0x200;
        else if (w > 0x80)
            w = 0x100;
        else if (w > 0x40)
            w = 0x80;
        else if (w > 0x20)
            w = 0x40;
        else if (w > 0x10)
            w = 0x20;
        else
            w = w > 8 ? 0x10 : 8;
        if (h > 0x400)
            h = 0x800;
        else if (h > 0x200)
            h = 0x400;
        else if (h > 0x100)
            h = 0x200;
        else if (h > 0x80)
            h = 0x100;
        else if (h > 0x40)
            h = 0x80;
        else if (h > 0x20)
            h = 0x40;
        else if (h > 0x10)
            h = 0x20;
        else
            h = h > 8 ? 0x10 : 8;
        Ghw_GetViewport(&vp2);
        g_VideoState.uv[0] = 0;
        g_VideoState.uv[1] = 0;
        g_VideoState.uv[2] = (float)g_Bink->Width / w;
        g_VideoState.uv[3] = (float)g_Bink->Height / h;
        g_VideoState.rect[0] = (float)vp2.left;
        g_VideoState.rect[1] = (float)vp2.top;
        g_VideoState.rect[2] = (float)vp2.right;
        g_VideoState.rect[3] = (float)vp2.bottom;
    }
#ifdef DFSRC_MODERN
    /* movies_4x3: the movie keeps its aspect in the centre (display.cpp) */
    display_FitMovie(g_VideoState.rect, g_Bink->Width, g_Bink->Height);
#endif
    fmts[0].format = D3DFMT_X8R8G8B8;
    fmts[0].type = 3;
    fmts[0].bpp = 4;
    fmts[0].alpha = 0;
    fmts[1].format = D3DFMT_R5G6B5;
    fmts[1].type = 10;
    fmts[1].bpp = 2;
    fmts[1].alpha = 0;
    fmts[2].format = D3DFMT_X1R5G5B5;
    fmts[2].type = 9;
    fmts[2].bpp = 2;
    fmts[2].alpha = 0;
    fmts[3].format = D3DFMT_A8R8G8B8;
    fmts[3].type = 5;
    fmts[3].bpp = 4;
    fmts[3].alpha = 1;
    fmts[4].format = D3DFMT_A4R4G4B4;
    fmts[4].type = 7;
    fmts[4].bpp = 2;
    fmts[4].alpha = 1;
    fmts[5].format = D3DFMT_A1R5G5B5;
    fmts[5].type = 8;
    fmts[5].bpp = 2;
    fmts[5].alpha = 1;
    g_VideoState.tex = 0;
    dev->GetDirect3D(&d3d);
    for (i = 0; i < 6; i++)
        if (d3d->CheckDeviceFormat(0, D3DDEVTYPE_HAL, g_GhwFormat, 0,
                                   D3DRTYPE_TEXTURE, fmts[i].format) >= 0) {
            g_VideoState.format = fmts[i].format;
            g_VideoState.bpp = fmts[i].bpp;
            g_VideoState.type = fmts[i].type;
            break;
        }
    if (dev->CreateTexture(w, h, 1, D3DUSAGE_DYNAMIC, g_VideoState.format,
                           D3DPOOL_DEFAULT, &tex) < 0 &&
        dev->CreateTexture(w, h, 1, 0, g_VideoState.format, D3DPOOL_MANAGED, &tex) < 0)
        return 0;
    if (tex->LockRect(0, &lr, 0, 0) >= 0) {
        size = g_VideoState.bpp * w;
        line = (unsigned char *)lr.pBits;
        for (y = 0; y < h; y++) {
            memset(line, 0, size);
            line += lr.Pitch;
        }
        tex->UnlockRect(0);
    }
    g_VideoState.tex = tex;
    return 1;
}

// 0x4d6da0: the menus start the game of the mission (a game of type 2,
// as a client of itself); full screen, the cursor stays in the screen.
void StartMenuGame(char *mission)
{
    RECT r;

    if (!g_a11728) {
        strcpy(g_9f1f62, mission);
        g_9f246e = 0;
        g_Multiplayer = 0;
        g_IsHost = 1;
        g_9f2194 = 1;
        g_MaxPlayers = 1;
        g_9f21a0 = 1;
        g_GameType = 2;
        g_MissionsOver = 0;
        Unknown4b8fb0();
        g_9f25a9 = 1;
        StartMission(0);
        g_a35594 = 1;
        g_a11728 = 1;
        g_9f212c = 0;
        SetHudMode(0);
        g_CamMode = 0;
        if (!g_SysWindowed) {
            r.left = 0;
            r.right = g_SysWidth;
            r.top = 0;
            r.bottom = g_SysHeight;
            ClipCursor(&r);
        }
    }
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

// 0x4d6ee0: loads the credits from the file: the section "ENV" (the
// place and the speed), then a line for each key of the section "TEXT"
// (its text, then its font); "<CR>" is an empty line.
// near: registers of the window of a line ("~name").
// Tried in the m7 round, without result: bottom + y, a WNDPRIM local, an
// inline function that sets active.
void credits_Load(char *file)
{
    CREDITLINE cur;
    CREDITLINE *l;
    CREDITLINE *p;

    memset(&cur, 0, sizeof(cur));
    if (!cfg_Open(file))
        return;
    memset(&g_Credits, 0, sizeof(g_Credits));
    g_Credits.rate = 1.0f;
    g_Credits.centerX = 400;
    g_Credits.top = 100;
    g_Credits.bottom = 600;
    g_Credits.space = '_';
    g_Credits.comma = '@';
    if (cfg_FindSection("ENV")) {
        cfg_GetValue("ENV", "SCROLL_RATE", 0, 0, &g_Credits.rate, 2, 1);
        cfg_ReadKey("ENV", "CENTER_X", 0, 0, &g_Credits.centerX);
        cfg_ReadKey("ENV", "TOP_Y", 0, 0, &g_Credits.top);
        cfg_ReadKey("ENV", "BOTTOM_Y", 0, 0, &g_Credits.bottom);
        cfg_ReadKey("ENV", "VERTICAL_SPACE", 0, 0, &g_Credits.lineSpace);
    }
    g_Credits.lineSpace = (int)(g_Credits.lineSpace * g_MnuScaleY);
    g_Credits.rate = g_MnuScaleY * g_Credits.rate;
    if (cfg_FindSection("TEXT")) {
        while (cfg_GetFirst("TEXT", cur.text, 0x80, 0, 4, 1)) {
            if (!_stricmp(cur.text, "<CR>")) {
                g_Credits.y += g_Credits.lineSpace;
            } else {
                cfg_GetNext("TEXT", cur.font, 0x20, 0, 4, 2);
                l = (CREDITLINE *)fmem_AllocNamed(sizeof(CREDITLINE), 4, 0, "CREDIT");
                if (l) {
                    memset(l, 0, sizeof(CREDITLINE));
                    if (g_CreditLines) {
                        for (p = g_CreditLines; p->next; p = p->next)
                            ;
                        p->next = l;
                    } else
                        g_CreditLines = l;
                    l->y = (float)(g_Credits.y + g_Credits.bottom);
                    g_Credits.y += g_Credits.lineSpace;
                }
                cur.y = l->y;
                if (l)
                    *l = cur;
                if (l->text[0] == '~') {
                    l->wnd = wnd_Find(l->text + 1);
                    wnd_Load(l->wnd);
                    if (l->wnd && l->wnd->img) {
                        l->wnd->active = 1;
                        l->text[0] = 0;
                        l->wnd->x = g_Credits.centerX - ((unsigned)l->wnd->img->w >> 1);
                    }
                }
            }
        }
    }
    cfg_Close();
}

// 0x4d71c0: draws the lines of the credits between TOP_Y and BOTTOM_Y
// (the viewport is cut to them).
void credits_Draw(void)
{
    IDirect3DDevice8 *dev;
    CREDITLINE *l;
    FONTPRIM *f;
    int x, y;
    int w, h;
    int color;
    float fx, fy;
    char *c;
    char text[0x80];
    D3DVIEWPORT8 old, vp;
    RECT r;

    dev = Ghw_GetDevice();
    l = g_CreditLines;
    Ghw_GetViewport(&r);
    dev->GetViewport(&old);
    vp = old;
    vp.X = r.left;
    vp.Y = (r.bottom - r.top) * g_Credits.top / 600 + r.top;
    vp.Width = r.right - r.left;
    vp.Height = (g_Credits.bottom - g_Credits.top) * (r.bottom - r.top) / 600 + r.top;
    dev->SetViewport(&vp);
    for (; l; l = l->next) {
        if (!l->wnd && l->text[0]) {
            sprintf(text, l->text);
            for (x = 0, c = text; x < 0x80; x++, c++) {
                if (*c == g_Credits.space)
                    *c = ' ';
                if (*c == g_Credits.comma)
                    *c = ',';
            }
            f = font_Find(l->font);
            if (f) {
                x = g_Credits.centerX;
                font_Size(text, f, &w, &h, 1.0f);
                y = (int)l->y;
                if (y + h > g_Credits.top && y - h < g_Credits.bottom) {
                    color = f->rgb[0];
                    fx = (x - (w >> 1)) * g_MnuScaleX;
                    fy = g_MnuScaleY * l->y;
                    if (g_MnuGhwState[6])
                        color = (color >> 1) & 0x7f7f7f;
                    GFont_Draw(f->gfont, fx, fy, color | 0xff000000, text,
                               g_MnuScaleX, g_MnuScaleY, 0);
                }
            }
        } else if (l->wnd && l->wnd->active)
            wnd_Draw(l->wnd);
    }
    dev->SetViewport(&old);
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
