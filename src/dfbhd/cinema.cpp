// cinema.cpp -- the cut scenes: the scripts (PRIMARYCAMERA_INDEX,
// CHAPTERMARKER, LETTERBOX, TELETYPE, TEXTFADE, EDITFADE), the actors of a
// scene (actor.cpp), the cameras, the time of a scene and its font
// (couri20b.fnt). Reconstructed for dfsrc from dfbhd.exe
// (0x4ed580..0x4efd52). The name of the file is ours.

#include "dfint.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "object.h"
#include "glib.h"
#include "tokfile.h"
#include "render1.h"
#include "player.h"

extern "C" {
void UnmuteSounds(void);                                     // 0x4bec50 (dbf.cpp)
int ParseFile(char *file, PARSEFN fn, int magic);            // 0x4c6230 (tokfile.cpp)
void SetExtension(char *name, char *ext);                    // 0x4c5f90 (tokfile.cpp)
void DeleteSceneActors(void);                                // 0x41a810 (actor.cpp)
}
int CinemaToken(TOKENS *tokens, int line);                   // 0x4ed9d0 (C++: its new expressions have unwind states)
extern char g_9f1f62[];                                      // 0x9f1f62
extern unsigned char g_Unknown71816c;                        // 0x71816c
extern int g_Unknown95bb14;                                  // 0x95bb14

#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern int g_Unknowna033c0;                                  // 0xa033c0

FILE *g_CinemaFile;                                          // 0xb5a470, the script that is saved
CActor *g_Actors;                                         // 0xb5a478
int g_CinemaOn;                                              // 0xb5b908
int g_Unknownb5b90c;                                         // 0xb5b90c
int g_CinemaMode;                                            // 0xb5b900
int g_CinemaTyping;                                         // 0xb5ba78
int g_CinemaTime;                                            // 0xb5b400
int g_CinemaStart;                                           // 0xb5b3f8
int g_CinemaEnd;                                             // 0xb5b3dc
int g_CinemaCamera;                                          // 0xb5b3fc
CINECAMERA g_CinemaCameras[32];                              // 0xb5b910

// 0x4eef70
void UpdateCinema(void)
{
    g_CinemaTyping = 0;
    if (g_CinemaOn) {
        UpdateActors();
        switch (g_CinemaMode) {
        case 1:
            Unknown4ef9b0();
            break;
        case 2:
            UpdateEpilogue();
            break;
        }
    }
}

// 0x4eefa0
void ResetCinemaTime(void)
{
    g_CinemaTime = -1;
}

// The first and the last time of the actors; at the end, the scene stops.
static inline void CinemaTimes(void)
{
    CActor *a;

    g_CinemaStart = 0x40000000;
    g_CinemaEnd = 0;
    for (a = g_Actors; a; a = a->next) {
        if (a->time < g_CinemaStart)
            g_CinemaStart = a->time;
        if (a->time + a->length > g_CinemaEnd)
            g_CinemaEnd = a->time + a->length;
    }
}

static inline int CinemaEnded(void)
{
    CinemaTimes();
    if (g_CinemaTime >= g_CinemaEnd) {
        g_CinemaOn = 0;
        g_Unknownb5b90c = 0;
        g_Unknowna033c0 = 0;
        return 1;
    }
    return 0;
}

// 0x4eefb0: 1 while a scene runs.
int CinemaRunning(void)
{
    if (!g_CinemaOn)
        return 0;
    return !CinemaEnded();
}

// 0x4ef050: the place of the camera of the scene.
void GetCinemaPlace(PLACE *place)
{
    if (g_CinemaCamera)
        *place = g_CinemaCameras[g_CinemaCamera].place;
    else if (!g_CamMode)
        *place = g_PlayerState.player->place;
    else
        *place = g_CamPlace;
}

// 0x4ef0b0
int CinemaCameraOn(void)
{
    if (!g_CinemaOn)
        return 0;
    return g_CinemaCamera != 0;
}

// 0x4ef0d0
void StepCinema(void)
{
    if (!g_CinemaOn)
        return;
    if (!CinemaEnded())
        Unknown4f0bf0();
}

extern int g_Unknownb5b394;                                  // 0xb5b394

// 0x4ef150: the scene as the picture of the game.
void DrawCinema(void)
{
    if (!g_CinemaOn)
        return;
    if (!CinemaEnded() && !g_Unknownb5b394)
        RenderCinema(0);
}

struct FRECT;
extern FRECT g_CinemaInner;                                  // 0xb5b3e8
extern FRECT g_CinemaTop;                                    // 0xb5b378
extern FRECT g_CinemaBottom;                                 // 0xb5b868
extern int g_Unknownb5a998;                                  // 0xb5a998
extern int g_Unknownb5b044;                                  // 0xb5b044
extern float g_CinemaFade;                                   // 0xb5b370
int g_Unknownb5afc8;                                         // 0xb5afc8
float g_Unknownb5ba70;                                       // 0xb5ba70
DWORD g_Unknownb5b860;                                       // 0xb5b860
int g_Unknownb5b87c;                                         // 0xb5b87c

// 0x4ef1e0: the scene over the picture of the game: its actors, the bars
// (black, or with the alpha of the fade) and the colour over the picture.
// near: retail puts the block of the fade after the return (and keeps a
// second epilogue); ours keeps it in place. Retail jumps from the fade
// block to the call of Ghw_SetColor in the other block (a merged tail).
// Tried: the two blocks written out in full (VC6 merges the tails as
// retail does, but keeps the order), if (!fade) {...} else {...}, the
// fade block after the return with goto (VC6 moves it back).
void DrawCinemaOver(void)
{
    float uv[4];

    if (!g_CinemaOn)
        return;
    if (CinemaEnded())
        return;
    DrawActors();
    if (g_Unknownb5a998) {
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
        Ghw_SetColor((int)(g_CinemaFade * 255.0f) << 24);
        goto bars;
    }
    if (g_Unknownb5b044) {
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
        Ghw_SetColor(0xff000000);
bars:
        memset(uv, 0, sizeof(uv));
        Ghw_DrawRect(uv, (float *)&g_CinemaTop);
        Ghw_DrawRect(uv, (float *)&g_CinemaBottom);
    }
    if (g_Unknownb5afc8) {
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x700000);
        Ghw_SetColor(g_Unknownb5b860 - ((int)(g_Unknownb5ba70 * -255.0f) << 24));
        memset(uv, 0, sizeof(uv));
        Ghw_DrawRect(uv, (float *)&g_CinemaInner);
    }
    g_Unknownb5b87c = 1;
}

int g_CinemaTargetWidth;                                     // 0xb5a594
int g_CinemaTargetHeight;                                    // 0xb5b8e4
GTarget *g_CinemaTarget;                                     // 0xb5b880
GMaterial *g_CinemaMat;                                      // 0xb5a9dc

// 0x4ed720
void InitCinemaTarget(void)
{
    g_CinemaTargetWidth = 0x40;
    g_CinemaTargetHeight = 0x20;
    g_CinemaTarget = GTarget_New(0x40, 0x20);
    g_CinemaMat = Ghw_CreateMaterial(0, 0x621);
}

// 0x4ed760
void FreeCinemaTarget(void)
{
    if (g_CinemaTarget) {
        GTarget_Delete(g_CinemaTarget);
        g_CinemaTarget = 0;
    }
}

#pragma auto_inline(off)
// 0x4f05b0: the actors of the time, those without flag 1 first.
void DrawActors(void)
{
    CActor *a;

    for (a = g_Actors; a; a = a->next) {
        if (!(a->flags & 1) && g_CinemaTime >= a->time && g_CinemaTime <= a->time + a->length)
            a->Draw();
    }
    for (a = g_Actors; a; a = a->next) {
        if ((a->flags & 1) && g_CinemaTime >= a->time && g_CinemaTime <= a->time + a->length)
            a->Draw();
    }
}
#pragma auto_inline(on)

// A font of the scripts (0x10c bytes, 16 at 0x6490f0).
struct CINEFONT {
    char name[0x100];                           // +0x000
    int height;                                 // +0x100
    int flags;                                  // +0x104
    GFont *font;                                // +0x108
};
CINEFONT g_CinemaFonts[16] = {                               // 0x648fe8
    { "Courier New", 20, 9 },
};
char g_CinemaName[0x100];                                    // 0xb5a480
int g_NumActors;                                             // 0xb5ba74
CActor *g_LastActor;                                         // 0xb5b904

static inline void FreeCinemaFont(CINEFONT *f)
{
    if (f->font) {
        f->font->Free();
        delete f->font;
        f->font = 0;
    }
}

// The delete loop of ClearCinema. With this inline function in an inline
// function, StartMissionEnd calls the scalar deleting destructor of
// CActor, as in retail.
static inline void DeleteActors(void)
{
    while (g_Actors)
        delete g_Actors;
}

// The scene that runs is freed: its actors and its first font. With this
// inline function, the delete loop of StartEpilogue calls ~CActor (an
// inline function in an inline function), as in retail; FreeCinema still
// inlines it.
static inline void ClearCinema(void)
{
    CActor *a;

    g_CinemaMode = 0;
    for (a = g_Actors; a; a = a->next)
        a->Free();
    DeleteActors();
    FreeCinemaFont(&g_CinemaFonts[0]);
    g_CinemaName[0] = 0;
}

// 0x4ed5f0: the end of the scene: all actors and fonts are freed.
void FreeCinema(void)
{
    CActor *a;
    int i;

    UnmuteSounds();
    ClearCinema();
    for (i = 0; i < 16; i++)
        FreeCinemaFont(&g_CinemaFonts[i]);
}

// 0x4ed700
void CActor::Reset()
{
    Free();
    Load();
    Start();
}

// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_Unknown7c72bc (*(int *)((char *)&g_Clock + 0x04))  // 0x7c72bc

// 0x4ef390: a key in a scene: 1 when the scene takes it. near: retail has
// a jump of its own for the key 0x22 (to the same return).
int CinemaKey(int key)
{
    if (!g_CinemaOn || !g_CinemaCamera)
        return 0;
    switch (key) {
    case 0x15:
    case 0x95:
    case 0x99:
        g_Unknown7c72bc = 0;
        return 1;
    case 0xa4:
    case 0xaf:
    case 0xfc:
    case 0xfe:
    case 0xff:
    case 0x100:
    case 0x101:
    case 0x102:
    case 0x103:
    case 0x104:
    case 0x105:
    case 0x106:
    case 0x107:
    case 0x108:
    case 0x109:
    case 0x10a:
    case 0x10b:
    case 0x10c:
    case 0x10d:
    case 0x10e:
        return !g_CinemaMode;
    case 0x22:
        return 0;
    }
    return 0;
}

// 0x4f04b0
CActor::~CActor()
{
    g_NumActors--;
    if (this == g_Actors)
        g_Actors = next;
    if (this == g_LastActor)
        g_LastActor = prev;
    if (prev)
        prev->next = next;
    if (next)
        next->prev = prev;
}

// 0x4ef930: CActor's scalar deleting destructor (`??_GCActor`), which
// the compiler makes. Retail's StartMissionEnd calls it; ours inlines it, so
// the compiler does not make it there. This helper (not a function of the
// game) deletes an actor without inlining (inline_depth 0), which makes the
// compiler emit the destructor; the pointer keeps the helper in the link.
#pragma inline_depth(0)
static void DeleteActor(CActor *a)
{
    delete a;
}
#pragma inline_depth()
void (*g_DeleteActor)(CActor *) = DeleteActor;

int g_Unknownb5b8f0[3];                                    // 0xb5b8f0
int g_Unknownb5b030[3];                                    // 0xb5b030
int g_Unknownb5b02c;                                         // 0xb5b02c

#ifdef DFSRC_MODERN
// The constructor of CActor sorts the actor into the list before the
// derived class sets the time (RETAIL_BUGS.md). This sorts the list by
// time again (stable: equal times keep their order).
static void SortActors(void)
{
    CActor *a, *n, *p, *head, *tail;

    head = tail = 0;
    for (a = g_Actors; a; a = n) {
        n = a->next;
        if (!tail || a->time >= tail->time) {
            a->prev = tail;
            a->next = 0;
            if (tail)
                tail->next = a;
            else
                head = a;
            tail = a;
            continue;
        }
        for (p = tail; p->prev && a->time < p->prev->time; p = p->prev)
            ;
        // a goes before p
        a->next = p;
        a->prev = p->prev;
        if (p->prev)
            p->prev->next = a;
        else
            head = a;
        p->prev = a;
    }
    g_Actors = head;
    g_LastActor = tail;
}
#endif

// 0x4f0500: the next frame of the scene. The two arrays are cleared in
// one loop (VC6 unrolls it).
void UpdateActors(void)
{
    CActor *a;
    int i;

#ifdef DFSRC_MODERN
    SortActors();
#endif
    g_CinemaTime++;
    for (i = 0; i < 3; i++) {
        g_Unknownb5b030[i] = 0;
        g_Unknownb5b8f0[i] = 0;
    }
    g_Unknownb5b02c = 1;
    for (a = g_Actors; a; a = a->next) {
        if (g_CinemaTime >= a->time && g_CinemaTime <= a->time + a->length) {
            a->frac = (float)(g_CinemaTime - a->time) / a->length;
            if (g_CinemaTime == a->time)
                a->Start();
            a->Update();
            if (g_CinemaTime == a->time + a->length)
                a->End();
        }
    }
}

// The names of the flags of an actor.
struct CINEFLAG {
    char *name;
    unsigned int bit;
};
CINEFLAG g_CinemaFlags[] = {                                 // 0x64a0a8
    { "RENDER_LAST", 1 },
    { 0, 0xffffffff },
};
int g_CineType = -1;                                         // 0x64a0b8, the actor between BEGIN and END

// 0x4f0630
void CActor::SaveFlags()
{
    int i;

    if (flags) {
        fprintf(g_CinemaFile, "\tFLAGS          ");
        for (i = 0; g_CinemaFlags[i].name; i++) {
            if (flags & g_CinemaFlags[i].bit)
                fprintf(g_CinemaFile, "%s", g_CinemaFlags[i].name);
        }
        fprintf(g_CinemaFile, "\n");
    }
}

// An actor (actor.cpp's CActor): the colour of its text at +0x1a4.
struct CINEACTORC {
    char unknown000[0x1a4];
    int color;                                  // +0x1a4
};
extern "C" CINEACTORC *FindActor(int id);                    // 0x41a7b0 (actor.cpp)

int g_CinemaColor;                                           // 0xb5b050
int g_CinemaColor2;                                          // 0xb5b8e8
int g_CinemaCamera2;                                         // 0xb5b38c

// 0x4f0ba0: the colours of the actors of the two cameras.
void SetCinemaColors(void)
{
    CINEACTORC *a;

    g_CinemaColor2 = g_CinemaColor = 0x500000;
    a = FindActor(g_CinemaCamera);
    if (a)
        g_CinemaColor = a->color;
    a = FindActor(g_CinemaCamera2);
    if (a)
        g_CinemaColor2 = a->color;
}

int g_Unknownb5ab40;                                         // 0xb5ab40
int g_Unknownb5b394;                                         // 0xb5b394

// 0x4f06a0: loads a scene (its name, or that of the mission with .cin).
void LoadCinema(char *name)
{
    char path[128];
    CActor *a;

    if (name && *name) {
        ParseFile(name, CinemaToken, 0x2a5a8ead);
    } else {
        strcpy(path, g_9f1f62);
        SetExtension(path, "cin");
        ParseFile(path, CinemaToken, 0x2a5a8ead);
    }
    g_Unknownb5ab40 = g_CinemaCamera;
    if (g_Unknown71816c & 2) {
        DeleteSceneActors();
        if (!g_Unknown95bb14) {
            AddLoadScreen();
            AddLocaleText();
        }
    }
    SetCinemaColors();
    g_Unknownb5b394 = 0;
    for (a = g_Actors; a; a = a->next)
        a->Load();
}

// The rectangles of the letterbox: the picture between two bars.
struct FRECT {
    float left, top, right, bottom;
};
int g_CinemaRect[4];                                         // 0xb5b358, the rectangle of the scene
FRECT g_CinemaInner;                                         // 0xb5b3e8
FRECT g_CinemaTop;                                           // 0xb5b378
FRECT g_CinemaBottom;                                        // 0xb5b868

// The four sides of a rectangle.
static inline void SetFRect(FRECT *r, float left, float top, float right, float bottom)
{
    r->left = left;
    r->top = top;
    r->right = right;
    r->bottom = bottom;
}

#pragma auto_inline(off)
// 0x4f07f0: the bars make the picture 16:9. The two bars get their sides
// from the inline SetFRect: its float parameters that are not on the FPU
// stack are copied with integer moves from stack slots.
void SetLetterbox(void)
{
    int h;
    float left, y1, fh, top, right, bottom, ibottom;

    Ghw_GetViewport((RECT *)g_CinemaRect);
    g_CinemaInner.left = left = (float)g_CinemaRect[0];
    y1 = (float)g_CinemaRect[1];
    h = ((g_CinemaRect[0] - g_CinemaRect[2]) * 9 / 16 - g_CinemaRect[1] + g_CinemaRect[3]) >> 1;
    fh = (float)h;
    g_CinemaInner.top = top = fh + y1;
    g_CinemaInner.right = right = (float)g_CinemaRect[2];
    bottom = (float)g_CinemaRect[3];
    g_CinemaInner.bottom = ibottom = bottom - fh;
    SetFRect(&g_CinemaTop, left, y1, right, top);
    SetFRect(&g_CinemaBottom, left, ibottom, right, bottom);
}
#pragma auto_inline(on)

// The camera that the renderer takes (game.h's CAMERA).
struct CINEVIEW {
    int unknown00;
    PLACE place;                                // +0x04
    int width;                                  // +0x1c
    int height;                                 // +0x20
    int left;                                   // +0x24
    int top;                                    // +0x28
    int right;                                  // +0x2c
    int bottom;                                 // +0x30
    int unknown34[2];
    int fov;                                    // +0x3c
};
extern "C" {
void SetCamera(void *camera, CINEVIEW *view);               // 0x4181a0 (chardefs.cpp)
void DrawTerrainScene(void);                                    // 0x542720
void DrawTerrainZoom(int a);                                   // 0x542800
}
// The camera of the renderer (client.h's VIEW, terrain.h's VIEWCAM).
struct CINECAM {
    CINEVIEW view;                              // +0x00
    char unknown40[0xfc - 0x40];
    D3DMATRIX matrix;                           // +0xfc, the view matrix
};
extern "C" CINECAM g_Camera;                                 // 0x715930

// 0x4f08c0: the camera of the scene, on the screen or in the render
// target.
void SetCinemaCamera(int camera, int target, int fov)
{
    CINEVIEW view;

    view.place = g_CinemaCameras[camera].place;
    if (target) {
        view.width = g_CinemaTargetWidth;
        view.height = g_CinemaTargetHeight;
        view.left = 0;
        view.top = 0;
        view.right = g_CinemaTargetWidth - 1;
        view.bottom = g_CinemaTargetHeight - 1;
    } else {
        view.width = g_CinemaRect[2] - g_CinemaRect[0];
        view.height = g_CinemaRect[3] - g_CinemaRect[1];
        view.left = g_CinemaRect[0];
        view.top = g_CinemaRect[1];
        view.right = g_CinemaRect[2] - 1;
        view.bottom = g_CinemaRect[3] - 1;
    }
    view.fov = fov;
    SetCamera(&g_Camera, &view);
    DrawTerrainScene();
    DrawTerrainZoom(0);
}

extern "C" {
void ResetViewClip(struct VIEWPORT *view);                   // 0x52e250 (vshaders.cpp)
void SetAllLights(void);                                     // 0x50d1a0 (lights.cpp)
void DisableAllLights(void);                                 // 0x50d3f0 (lights.cpp)
void DrawLodView(int a);                                     // 0x542ec0 (tiles.cpp)
void DrawTerrainLit2(void);                                  // 0x5429d0 (tiles.cpp)
void DrawLodViewAt(int unused, float sx, float sy);          // 0x542f10 (tiles.cpp)
void DrawTerrainLitAt2(float sx, float sy);                  // 0x542c00 (tiles.cpp)
void SetViewMatrix(struct D3DXMATRIX *m, float fov);         // 0x4fbcc0 (texcache.cpp)
void SetViewMatrixAt(struct D3DXMATRIX *m, float fov, float sx, float sy); // 0x4fbed0 (texcache.cpp)
void SetParticleScale(float scale);                          // 0x55d3e0 (ptlfiles.cpp)
void DrawWorld(struct RCAMERA *cam, int a);                  // 0x5247f0 (render.h)
int IsThirdPerson(void);                                     // 0x52ce00 (shaders.cpp)
int WeaponMode1(void);                                       // 0x488d90 (player.cpp)
int WeaponMode2(void);                                       // 0x488dc0 (player.cpp)
void ResetZoom(void);                                        // 0x4889f0 (player.cpp)
}
extern struct VIEWPORT g_Viewport;                           // 0x9f72c0 (gameloop.cpp)
#include "blk_detail.h"
extern int g_ScreenW;                                        // 0x95b8ac
extern int g_ScreenH;                                        // 0x95b8b0

// 0x4f0970: the scene through the camera that SetCinemaCamera set: on the
// screen (with the clear, the far terrain and the zoom of the player) or
// in the render target (scaled to the picture). near: retail pops the
// arguments of the clear before the push of DrawLodView, and the
// registers of the viewport. Tried: a dead branch after Ghw_Clear, the
// three calls of the clear in an inline function (no change).
void RenderCinema(int target)
{
    float sx, sy;

    ResetBlendMode();
    ResetViewClip(&g_Viewport);
    SetAllLights();
    DisableAllLights();
    if (!target) {
        Ghw_SetClearColor(g_Sky.fades[4].cur);
        Ghw_SetClearZ(0.999969482421875f);
        Ghw_Clear(0, 3);
        DrawLodView(1);
        DrawTerrainLit2();
        SetViewport3D(g_Camera.view.left, g_Camera.view.top,
                      g_Camera.view.right - g_Camera.view.left + 1,
                      g_Camera.view.bottom - g_Camera.view.top + 1);
        SetViewMatrix((D3DXMATRIX *)&g_Camera.matrix, g_Camera.view.fov * (1.0f / 65536));
        SetParticleScale((0x10000 >> (2 - g_Unknown9f20c8)) * (1.0f / 65536));
        DrawWorld((struct RCAMERA *)&g_Camera, 0);
        if (!g_CinemaCamera && g_CamTarget == g_PlayerState.player && !g_CamMode) {
            int mode1 = 0, mode2 = 0;

            if (IsThirdPerson()) {
                if (WeaponMode1())
                    mode1 = 1;
                if (WeaponMode2())
                    mode2 = 1;
                if (mode1 || mode2)
                    goto done;
            }
            if (!g_PlayerState.unknown220)
                ResetZoom();
        }
done:
        SetViewport3D(0, 0, g_ScreenW, g_ScreenH);
        LightingOff();
    } else {
        sx = (g_CinemaInner.right - g_CinemaInner.left) / g_CinemaTargetWidth;
        sy = (g_CinemaInner.bottom - g_CinemaInner.top) / g_CinemaTargetHeight;
        DrawLodViewAt(1, sx, sy);
        DrawTerrainLitAt2(sx, sy);
        SetViewport3D(g_Camera.view.left, g_Camera.view.top,
                      g_Camera.view.right - g_Camera.view.left + 1,
                      g_Camera.view.bottom - g_Camera.view.top + 1);
        SetViewMatrixAt((D3DXMATRIX *)&g_Camera.matrix, g_Camera.view.fov * (1.0f / 65536), sx, sy);
        SetParticleScale((0x10000 >> (2 - g_Unknown9f20c8)) * (1.0f / 65536));
        DrawWorld((struct RCAMERA *)&g_Camera, 0);
        LightingOff();
    }
}

extern "C" {
void DrawTerrainView(void);                                  // 0x542680 (tiles.cpp)
void DrawOceanFrom(PLACE *p);                                // 0x520fd0 (render.h)
void UpdateEnvMap(void);                                      // 0x542fb0 (tiles.cpp)
void DrawShadowPass(void);                                   // 0x5430d0 (tiles.cpp)
}
int g_Unknownb5b36c;                                         // 0xb5b36c
typedef int (*CINESELECTFN)(GTarget *t, CColor color, float z);

// 0x4f0bf0: the frame of a scene: the camera of the player first, the
// views of the three extra cameras, the render target of the second
// camera, the ocean, the sky and the main camera.
void Unknown4f0bf0(void)
{
    CINECAMERA cam;
    CINEVIEW view;
    PLACE place;
    CINECAMERA *c;
    int i;

    cam.place = g_CamPlace;
    g_CinemaCameras[0] = cam;
    c = &g_CinemaCameras[1];
    for (i = 0; i <= 2; i++, c++) {
        if (g_Unknownb5b8f0[i]) {
            view.place = c->place;
            view.width = g_CinemaRect[2] - g_CinemaRect[0];
            view.height = g_CinemaRect[3] - g_CinemaRect[1];
            view.left = g_CinemaRect[0];
            view.top = g_CinemaRect[1];
            view.right = g_CinemaRect[2] - 1;
            view.bottom = g_CinemaRect[3] - 1;
            view.fov = g_CinemaColor;
            SetCamera(&g_Camera, &view);
            DrawTerrainView();
        }
    }
    if (g_Unknownb5b36c) {
        SetCinemaCamera(g_CinemaCamera2, 1, g_CinemaColor2);
        ((CINESELECTFN)GTarget_Select)(g_CinemaTarget, g_Sky.fades[3].cur, 0.999969482421875f);
        Ghw_BeginScene();
        RenderCinema(1);
        Ghw_EndScene();
        GTarget_End(g_CinemaTarget);
    }
    c = &g_CinemaCameras[g_CinemaCamera];
    place.pos.x = c->place.pos.x;
    place.pos.y = c->place.pos.y;
    place.pos.z = c->place.pos.z;
    place.angle.x = c->place.angle.x;
    place.angle.y = c->place.angle.y;
    place.angle.z = c->place.angle.z;
    DrawOceanFrom(&place);
    ApplySkyFog();
    UpdateEnvMap();
    DrawShadowPass();
    SetCinemaCamera(g_CinemaCamera, 0, g_CinemaColor);
}

// ---------------------------------------------------------------------
// The actors of the scripts (the first map had them as epilog.cpp: one
// object with the above, as LoadCinema 0x4f06a0 and CEditFade::Update
// 0x4f1da0 both inline SetCinemaColors, and the .bss and the literals
// are one block).

extern "C" void ScaleUnknowna033a0(float scale);            // 0x4bec70 (dbf.cpp)
extern "C" char *GameText2(char *section, char *key);        // 0x4b4ea0 (gameloop.cpp)
extern "C" void *file_LoadFileEx(char *name);                // 0x564890 (nlib.h)
extern "C" void *fmem_Free(void *p);                         // 0x563a20 (nlib.h)

int g_Unknownb5a998;                                         // 0xb5a998
int g_Unknownb5b044;                                         // 0xb5b044
float g_CinemaFade;                                          // 0xb5b370
float g_CinemaBlend;                                         // 0xb5b388, the part of the second camera

// IMAGEFADE (vtable 0x6119fc): a picture or a colour that fades.
class CImageFade : public CActor {
public:
    char file[0x100];                           // +0x020
    DWORD color;                                // +0x120
    int kind;                                   // +0x124, 1: in, 2: out, 3: stay
    int source;                                 // +0x128, 0: the picture, else the colour
    int start;                                  // +0x12c, the pause
    float speed;                                // +0x130
    GImage *image;                              // +0x134
    int wait;                                   // +0x138
    float alpha;                                // +0x13c
    CImageFade(int time, int length, char *file, int kind, int pause, int source = 0,
               DWORD color = 0)
    {
        flags = 0;
        this->time = time;
        this->length = length;
        strcpy(this->file, file);
        this->kind = kind;
        start = pause;
        this->source = source;
        this->color = color;
        image = 0;
    }
    void Start();                                                // 0x4f1210
    void Update();                                               // 0x4f1250
    void Draw();                                                 // 0x4f12d0
    void Free();                                                 // 0x4f1340
    void Save();                                                 // 0x4f1360
    void Load();                                                 // 0x4f1080
    void End() {}                               // (folded into 0x5382e0)
    int Type();                                                  // 0x558ff0 (folded)
};

// 0x4f1080: the picture (PCX, else TGA) or a block of 4x4 pixels of the
// colour (a grey blue when the picture is missing).
void CImageFade::Load()
{
    IMAGEFILE pic;
    DWORD pixels[16];
    DWORD c = 0xff303060;
    int i;

    speed = 1.0f / (length - start);
    InitImage(&pic);
    if (!source) {
        if (!LoadPicture(&pic, file)) {
            image = new GImage;
            image->Create(pic.data, pic.width, pic.height, 0x300621, 0x40000);
            FreeImage(&pic);
            return;
        }
        if (!LoadTGA(&pic, file)) {
            image = new GImage;
            image->Create(pic.data, pic.width, pic.height, 0x300621, 0x40000);
            FreeImage(&pic);
            return;
        }
    } else if (source == 1) {
        c = color;
    }
    for (i = 0; i < 16; i++)
        pixels[i] = c;
    image = new GImage;
    image->Create(pixels, 4, 4, 0x300621, 0x40000);
}

// 0x4f1210
void CImageFade::Start()
{
    wait = start;
    switch (kind) {
    case 1:
        alpha = 0.0f;
        break;
    case 2:
        alpha = 1.0f;
        break;
    case 3:
        alpha = 1.0f;
        break;
    }
}

// 0x4f1250
void CImageFade::Update()
{
    if (wait > 0) {
        wait--;
        return;
    }
    switch (kind) {
    case 1:
        alpha += speed;
        if (alpha > 1.0f)
            alpha = 1.0f;
        break;
    case 2:
        alpha -= speed;
        if (alpha < 0.0f)
            alpha = 0.0f;
        break;
    case 3:
        alpha = 1.0f;
        break;
    }
}

// 0x4f12d0: the picture with the alpha of the fade.
void CImageFade::Draw()
{
    int rect[4];

    rect[0] = g_CinemaRect[0];
    rect[1] = g_CinemaRect[1];
    rect[2] = g_CinemaRect[2];
    rect[3] = g_CinemaRect[3];
    if (image) {
        DWORD c = 0x7f7f7f - ((int)(alpha * -255.0f) << 24);
        image->Draw(rect, c);
    }
}

// 0x4f1340
void CImageFade::Free()
{
    if (image)
        delete image;
}

// 0x4f1360
void CImageFade::Save()
{
    DWORD c;

    if (g_CinemaFile) {
        fprintf(g_CinemaFile, "BEGIN IMAGEFADE\n");
        SaveFlags();
        fprintf(g_CinemaFile, "\tTICKS_START    %d\n", time);
        fprintf(g_CinemaFile, "\tTICKS_DURATION %d\n", length);
        fprintf(g_CinemaFile, "\tPAUSETICKS     %d\n", start);
        fprintf(g_CinemaFile, "\tFADETYPE       %s\n", kind == 1 ? "FADEIN" : kind == 2 ? "FADEOUT" : "FADESTAY");
        fprintf(g_CinemaFile, "\tFADESOURCE     %s\n", !source ? "IMAGE" : "RGB");
        fprintf(g_CinemaFile, "\tFILENAME       \"%s\"\n", file);
        c = color;
        fprintf(g_CinemaFile, "\tRGB            %d, %d, %d\n", (c >> 16) & 0xff,
                (c >> 8) & 0xff, c & 0xff);
        fprintf(g_CinemaFile, "END\n\n");
    }
}

// LETTERBOX (vtable 0x6119d0): the bars fade in or out.
class CLetterbox : public CActor {
public:
    float step;                                 // +0x20
    int kind;                                   // +0x24, 1: in, 2: out
    float alpha;                                // +0x28
    CLetterbox(int time, int length, int kind)
    {
        flags = 0;
        this->time = time;
        this->length = length;
        this->kind = kind;
    }
    void Start();                                                // 0x4f14a0
    void Update();                                               // 0x4f14d0
    void End();                                                  // 0x4f1530
    void Save();                                                 // 0x4f1560
    void Load() {}                              // (folded into 0x5382e0)
    void Draw() {}
    void Free() {}
    int Type() { return 2; }                                     // 0x4eef00
};

// 0x4f14a0
void CLetterbox::Start()
{
    step = 1.0f / length;
    switch (kind) {
    case 1:
        alpha = 0.0f;
        break;
    case 2:
        alpha = 1.0f;
        break;
    }
}

// 0x4f14d0
void CLetterbox::Update()
{
    switch (kind) {
    case 1:
        alpha += step;
        if (alpha > 1.0f)
            alpha = 1.0f;
        break;
    case 2:
        alpha -= step;
        if (alpha < 0.0f)
            alpha = 0.0f;
        break;
    }
    g_CinemaFade = alpha;
    g_Unknownb5a998 = 1;
    g_Unknownb5b044 = 0;
}

// 0x4f1530
void CLetterbox::End()
{
    switch (kind) {
    case 1:
        g_Unknownb5a998 = 0;
        g_Unknownb5b044 = 1;
        break;
    case 2:
        g_Unknownb5a998 = 0;
        g_Unknownb5b044 = 0;
        break;
    }
}

// 0x4f1560
void CLetterbox::Save()
{
    if (!g_CinemaFile)
        return;
    fprintf(g_CinemaFile, "BEGIN LETTERBOX\n");
    SaveFlags();
    fprintf(g_CinemaFile, "\tTICKS_START    %d\n", time);
    fprintf(g_CinemaFile, "\tTICKS_DURATION %d\n", length);
    fprintf(g_CinemaFile, "\tFADETYPE       %s\n", kind == 1 ? "FADEIN" : "FADEOUT");
    fprintf(g_CinemaFile, "END\n\n");
}

// A move of the camera between two places (vtable 0x611a70, type 10).
// How a camera of a move follows objects (0x3c bytes).
struct CAMSPEC {
    int posmode;                                // +0x00, 1: at the object + offset; 2: offset in its frame
    int unknown04;
    OBJECT *posobj;                             // +0x08
    VECTOR offset;                              // +0x0c
    int angmode;                                // +0x18, 1: its angles + angle; 2: looks at it; 3: shakes
    int unknown1c;
    OBJECT *angobj;                             // +0x20
    VECTOR angle;                               // +0x24
    VECTOR amp;                                 // +0x30, the angles of mode 2, the shake of mode 3
};

class CCameraMove : public CActor {
public:
    int camera;                                 // +0x020
    CAMSPEC spec1;                              // +0x024, of the camera at the start
    CAMSPEC spec2;                              // +0x060, at the end
    CINECAMERA from;                            // +0x09c
    CINECAMERA to;                              // +0x0f4
    CINECAMERA cur;                             // +0x14c
    int unknown1a4;                             // +0x1a4, FOV
    int unknown1a8;                             // +0x1a8, CURVE_TYPE
    float unknown1ac;                           // +0x1ac, CURVE_PARAM
    int skip;                                   // +0x1b0, the frames before the start of the scene
    int unknown1b4;                             // +0x1b4
    int unknown1b8;                             // +0x1b8
    CCameraMove(int time, int length, int camera, CINECAMERA *from, CINECAMERA *to,
                int a, int b, float c, CAMSPEC *name1, CAMSPEC *name2, int flags); // 0x4f15f0
    void Load() {}
    void Start() {}
    void Update();                                               // 0x4f19a0
    void Place(PLACE *out, CAMSPEC *spec);                       // 0x4f16f0
    void Draw() {}
    void End() {}
    void Free() {}
    void Save() {}
    int Type() { return 10; }                                    // 0x4f16e0
};

// 0x4f15f0: a move that starts before the scene starts at 0 with the
// frames before it in skip.
CCameraMove::CCameraMove(int time, int length, int camera, CINECAMERA *from, CINECAMERA *to,
                         int a, int b, float c, CAMSPEC *name1, CAMSPEC *name2, int flags)
{
    this->flags = flags;
    this->time = time;
    this->length = length;
    if (time < 0) {
        skip = -time;
        this->time = 0;
        this->length = length - skip;
    }
    this->camera = camera;
    memset(&spec1, 0, sizeof(spec1));
    memset(&spec2, 0, sizeof(spec2));
    if (name1)
        memcpy(&spec1, name1, sizeof(spec1));
    if (name2)
        memcpy(&spec2, name2, sizeof(spec2));
    this->from = *from;
    this->to = *to;
    cur = *from;
    unknown1a4 = a;
    unknown1a8 = b;
    unknown1ac = c;
    unknown1b4 = 0;
    unknown1b8 = 0;
    scene = 1;
}

// The tables of the waves (rstream1.cpp); its destructor is not inlined
// here (a folded empty function).
class CWaveTables {
public:
    unsigned char table[11][0x100];
    CWaveTables();                                              // 0x536b20
    ~CWaveTables();                                             // (0x5382e0)
    int Value(int wave, int phase);                             // 0x536dc0
};
extern "C" {
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750 (fixmath.cpp)
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0 (fixmath.cpp)
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160 (fixmath.cpp)
}
#define OBJMATRIX(obj) ((MATRIX *)((char *)(obj) + 0x88))

// 0x4f16f0: the place of a camera of the move from its spec (its object
// and the mode of its position and of its angles). near: 671 of 677
// bytes; two differences stay. (1) Retail reads the flags of the object
// into ecx after the store of v.z and before the store of v.y; ours
// tests the field in memory. A local for the flags that is read between
// the stores of v gives the register, but changes the registers of the
// subsequent instructions. (2) The frame of retail has 12 more bytes
// (ebp-0x24..-0x1c, not used): a VECTOR that the compiler removed but
// kept the space for. The scopes of the locals are necessary: the
// compiler then puts its integer temporaries on the slot of s.
void CCameraMove::Place(PLACE *out, CAMSPEC *spec)
{
    VECTOR v;
    MATRIX m;
    OBJECT *obj;

    if (spec->posmode && spec->posobj) {
        obj = spec->posobj;
        if (spec->posmode == 1) {
            out->pos.x = obj->pos.x + spec->offset.x;
            out->pos.y = obj->pos.y + spec->offset.y;
            out->pos.z = obj->pos.z + spec->offset.z;
        } else if (spec->posmode == 2) {
            v.x = -spec->offset.x;
            v.y = -spec->offset.y;
            v.z = spec->offset.z;
            if (obj->flags & 0x80000) {
                TransformPoint(OBJMATRIX(obj), &v, &out->pos);
            } else {
                PlaceMatrix(&m, &obj->place);
                TransformPoint(&m, &v, &out->pos);
            }
        }
    }
    if (!spec->angmode || !spec->angobj)
        return;
    obj = spec->angobj;
    if (spec->angmode == 1) {
        out->angle.x = obj->angle.x + spec->amp.x;
        out->angle.y = obj->angle.y + spec->amp.y;
        out->angle.z = obj->angle.z + spec->amp.z;
        return;
    }
    if (spec->angmode == 2) {
        int dx, dy, dz;
        int c, s;

        dx = obj->pos.x - cur.place.pos.x;
        dy = obj->pos.y - cur.place.pos.y;
        dz = obj->pos.z - cur.place.pos.z;
        out->angle.x = spec->amp.x - (int)(atan2((double)dy, (double)dx) * -683565275.5764316);
        SinCos(out->angle.x, &s, &c);
        out->angle.y = spec->amp.y - (int)(atan2((double)dz, (double)(FixedMul22(dx, c) + FixedMul22(dy, s))) * -683565275.5764316);
        out->angle.z = spec->amp.z;
        return;
    }
    if (spec->angmode == 3) {
        CWaveTables w;
        float f;

        f = (float)(w.Value(7, g_CinemaTime % 0xffff) - 0x8000) * spec->amp.x * (1.0f / 32768);
        out->angle.x = spec->angle.x + (int)f;
        f = (float)(w.Value(7, (g_CinemaTime + 20000) % 0xffff) - 0x8000) * spec->amp.y * (1.0f / 32768);
        out->angle.y = spec->angle.y + (int)f;
        f = (float)(w.Value(7, (g_CinemaTime + 40000) % 0xffff) - 0x8000) * spec->amp.z * (1.0f / 32768);
        out->angle.z = spec->angle.z + (int)f;
    }
}

// The rotations of fixmath.cpp.
struct MATRIX3F {
    float m[3][3];
};
struct QUAT {
    float x, y, z, w;
    QUAT();                                                     // 0x560470
};
extern "C" {
void QuatToMatrix3(float *q, MATRIX3F *m);                   // 0x560480
void MatrixToQuat3(MATRIX3F *m, float *q);                   // 0x560550
void QuatSlerp(float *from, float *to, float t, float *res); // 0x5606d0
void AnglesToMatrix3(MATRIX3F *m, float x, float y, float z); // 0x5608d0
void Matrix3ToAngles(MATRIX3F *m, float *x, float *y, float *z); // 0x560a80
}

// An angle (0x100000000 is a turn) in degrees.
static inline float AngleDegrees(unsigned int a)
{
    float f = (float)a;

    if (f > 0.0f)
        return f * 8.381903171539307e-08f;
    if (f < 0.0f)
        return f * 8.381903171539307e-08f + 360.0f;
    return 0.0f;
}

// 0x4f19a0: the camera between its two places at the part frac of the
// move (linear, or eased by the kind 1..3); the angles through
// quaternions. near: ours computes frac * pi + pi as (frac + 1) * pi.
// In case 3 the cast to double keeps the product and the sum: without it
// VC6 makes frac * c + c into (frac + 1) * c.
void CCameraMove::Update()
{
    float f;
    float ax, ay, az;
    MATRIX3F m1, m2, m3;

    Place(&from.place, &spec1);
    Place(&to.place, &spec2);
    switch (unknown1a8) {
    case 1:
        f = 1.0f - (float)cos(frac * 1.5707963267948966);
        break;
    case 2:
        f = (float)sin(frac * 1.5707963267948966);
        break;
    case 3:
        f = ((float)cos((double)(frac * 3.141592653589793) + 3.141592653589793) + 1.0f) * 0.5f;
        break;
    default:
        f = frac;
        break;
    }
    cur.place.pos.x = (int)((to.place.pos.x - from.place.pos.x) * f + from.place.pos.x);
    cur.place.pos.y = (int)((to.place.pos.y - from.place.pos.y) * f + from.place.pos.y);
    cur.place.pos.z = (int)((to.place.pos.z - from.place.pos.z) * f + from.place.pos.z);
    QUAT q1, q2, q3;
    AnglesToMatrix3(&m1, AngleDegrees(from.place.angle.x), AngleDegrees(from.place.angle.y),
                    AngleDegrees(from.place.angle.z));
    AnglesToMatrix3(&m2, AngleDegrees(to.place.angle.x), AngleDegrees(to.place.angle.y),
                    AngleDegrees(to.place.angle.z));
    MatrixToQuat3(&m1, &q1.x);
    MatrixToQuat3(&m2, &q2.x);
    QuatSlerp(&q1.x, &q2.x, f, &q3.x);
    QuatToMatrix3(&q3.x, &m3);
    Matrix3ToAngles(&m3, &ax, &ay, &az);
    cur.place.angle.x = (int)(ax * 11930465.0f);
    cur.place.angle.y = (int)(ay * 11930465.0f);
    cur.place.angle.z = (int)(az * 11930465.0f);
    g_CinemaCameras[camera] = cur;
    (&g_Unknownb5b02c)[camera] = 1;
}

// EDITFADE (vtable 0x6119a4): the cut from one camera to another, with
// a blend of the two.
class CEditFade : public CActor {
public:
    int first;                                  // +0x20, CINDEX_BEGIN
    int second;                                 // +0x24, CINDEX_END
    float last;                                 // +0x28, frac of the last frame
    CEditFade(int time, int length, int first, int second)
    {
        flags = 0;
        this->time = time;
        this->length = length;
        this->first = first;
        this->second = second;
    }
    void Start();                                                // 0x4f1d80
    void Update();                                               // 0x4f1da0
    void Draw();                                                 // 0x4f1ea0
    void End();                                                  // 0x4f1e70
    void Save();                                                 // 0x4f1f70
    void Load() {}                              // (folded into 0x5382e0)
    void Free() {}                              // (folded into 0x5382e0)
    int Type() { return 4; }                                     // 0x4eef10
};

// 0x4f1d80
void CEditFade::Start()
{
    last = frac;
    if (g_CinemaOn)
        ScaleUnknowna033a0(1.66f);
}

// 0x4f1da0: the first half shows the first camera, the second half the
// second one.
void CEditFade::Update()
{
    if (frac < 0.5f) {
        g_CinemaCamera = first;
        g_Unknownb5b36c = 1;
        g_CinemaCamera2 = second;
        g_CinemaBlend = frac;
        last = frac;
        return;
    }
    if (last < 0.5)
        SetCinemaColors();
    g_CinemaCamera = second;
    g_Unknownb5b36c = 1;
    g_CinemaCamera2 = first;
    g_CinemaBlend = 1.0f - frac;
    last = frac;
}

// 0x4f1e70
void CEditFade::End()
{
    g_CinemaCamera = second;
    g_Unknownb5b36c = 0;
    if (g_CinemaOn)
        ScaleUnknowna033a0(1.0f / 1.66f);
}

// 0x4f1ea0: the render target of the second camera over the scene, with
// the alpha of the blend.
void CEditFade::Draw()
{
    float uv[4];
    float pos[4];

    Ghw_SelectMaterial(g_CinemaMat, 0x300000);
    GTarget_SetTexture(g_CinemaTarget, 0);
    uv[0] = 0;
    uv[1] = 0;
    uv[2] = 1.0f;
    uv[3] = 1.0f;
    Ghw_SetColor(0x7f7f7f - ((int)(g_CinemaBlend * -255.0f) << 24));
    if (g_Unknown95bb14) {
        pos[0] = (float)g_CinemaRect[0];
        pos[1] = (float)g_CinemaRect[1];
        pos[2] = (float)g_CinemaRect[2];
        pos[3] = (float)g_CinemaRect[3];
        Ghw_DrawRect(uv, pos);
    } else
        Ghw_DrawRect(uv, (float *)&g_CinemaInner);
    Ghw_SelectMaterial(Ghw_GetMaterial(1), 0);
}

// 0x4f1f70
void CEditFade::Save()
{
    if (!g_CinemaFile)
        return;
    fprintf(g_CinemaFile, "BEGIN EDITFADE\n");
    SaveFlags();
    fprintf(g_CinemaFile, "\tTICKS_START    %d\n", time);
    fprintf(g_CinemaFile, "\tTICKS_DURATION %d\n", length);
    fprintf(g_CinemaFile, "\tCINDEX_BEGIN   CAMERA%.1d\n", first);
    fprintf(g_CinemaFile, "\tCINDEX_END     CAMERA%.1d\n", second);
    fprintf(g_CinemaFile, "END\n\n");
}

// A text of a scene: TELETYPE and TEXTFADE.
class CCineText : public CActor {
public:
    char ttid[0x40];                            // +0x20, the key of the text
    char *text;                                 // +0x60
    int font;                                   // +0x64, in g_CinemaFonts
    float x;                                    // +0x68, of 1024
    float y;                                    // +0x6c, of 768
    void Load();                                                 // 0x4f2110
};

// TELETYPE (vtable 0x611a9c)
class CTeletype : public CCineText {
public:
    unsigned int pos;                           // +0x70
    int state;                                  // +0x74, frames to wait
    CTeletype(int time, int length, char *ttid, int x, int y, int font, int flags); // 0x4f2010
    void Start();                                                // 0x4f2220
    void Update();                                               // 0x4f2230
    void Draw();                                                 // 0x4f2290
    void Save();                                                 // 0x4f2380
    void End() {}                               // (folded into 0x5382e0)
    void Free() {}
    int Type() { return 5; }                                     // 0x4f2100
};

// 0x4f1010: the text "LOCALE" of the scene. Its new has an unwind state
// only when the constructor is defined after it in the file (and it has
// C++ linkage).
void AddLocaleText()
{
    (new CTeletype(0x5d, 0x174, "LOCALE", 0x28, 0x258, 0, 0))->scene = 1;
}

// 0x4f2110: the font of the text (couri20b.fnt, else the system font).
// A retail bug: without the file the first font is lost.
void CCineText::Load()
{
    CINEFONT *f;
    void *data;

#ifdef DFSRC_MODERN
    if (font < 0 || font >= 16)     // a font of the game, or none
        return;
#endif
    if (g_CinemaFonts[font].font)
        return;
    f = &g_CinemaFonts[font];
    f->font = new GFont;
    data = file_LoadFileEx("couri20b.fnt");
    if (data) {
        f->font->Load((GFONTFILE *)data);
        fmem_Free(data);
        return;
    }
#ifndef DFSRC_MODERN
    f->font = new GFont;    // the first font is lost (RETAIL_BUGS.md)
#endif
    f->font->Create(f->name, f->height, f->flags);
}

// 0x4f2010: the time of the text is 62 frames, 4 more for each
// character and 12 for each line; at most three lines. near: as
// CTextFade's constructor (retail computes this->ttid again for
// GameText2 and pushes esi first). The local d gives retail's lea of the
// destination before the test of ttid. Tried: if (!ttid) ttid = ... before
// strcpy (no change).
CTeletype::CTeletype(int time, int length, char *ttid, int x, int y, int font, int flags)
{
    int lines = 0;
    int ticks = 0x3e;
    char *p;
    char *d = this->ttid;

    strcpy(d, ttid ? ttid : "!EMPTY_TTID");
    text = GameText2("CineText", this->ttid);
    if (!text)
        text = this->ttid;
    for (p = text; *p; p++) {
        if (*p == '\n') {
            ticks += 12;
            if (++lines == 3) {
                *p = 0;
                break;
            }
        } else if (*p != '\r') {
            ticks += 4;
        }
    }
    this->flags = flags;
    this->time = time;
    this->length = ticks > length ? ticks : length;
    this->x = (float)x;
    this->font = font;
    pos = 0;
    state = 4;
    this->y = (float)y;
}

// 0x4f2220
void CTeletype::Start()
{
    pos = 0;
    state = 4;
}

// 0x4f2230: one more character of the text each 4 frames, 12 at the end
// of a line.
void CTeletype::Update()
{
    if (state) {
        state--;
        return;
    }
    if (pos < strlen(text)) {
        pos++;
        if (text[pos] == '\n') {
            state = 12;
        } else {
            state = 4;
            g_CinemaTyping = 1;
            return;
        }
    }
    g_CinemaTyping = 0;
}

char g_TeleText[0x400];                                      // 0xb5b460

// 0x4f2290: the text to the cursor, which blinks. near: retail loads y
// before the push of the place of the argument x (ours after it).
void CTeletype::Draw()
{
    CINEFONT *f = &g_CinemaFonts[font];
    float w, s;
    int h;

    strcpy(g_TeleText, text);
    if (g_CinemaTime & 0x18) {
        g_TeleText[pos] = '_';
        g_TeleText[pos + 1] = 0;
    } else {
        g_TeleText[pos] = 0;
    }
    h = g_CinemaRect[3] - g_CinemaRect[1];
    w = (float)(g_CinemaRect[2] - g_CinemaRect[0]);
    s = w * 0.0015625f;
    f->font->Draw((x * 0.0009765625f) * w + g_CinemaRect[0], (g_CinemaRect[1] + h * (y * 0.0013020834f)),
                  0xff808080, (unsigned char *)g_TeleText, s, s, 0, 0.5f, 0);
}

// 0x4f2380
void CTeletype::Save()
{
    if (!g_CinemaFile)
        return;
    fprintf(g_CinemaFile, "BEGIN TELETYPE\n");
    SaveFlags();
    fprintf(g_CinemaFile, "\tTICKS_START    %d\n", time);
    fprintf(g_CinemaFile, "\tTICKS_DURATION %d\n", length);
    fprintf(g_CinemaFile, "\tTTID           %s\n", ttid);
    fprintf(g_CinemaFile, "\tTEXT_POINT     %.3d %.3d\n", (int)x, (int)y);
    fprintf(g_CinemaFile, "\tFONTINDEX      %d\n", font);
    fprintf(g_CinemaFile, "END\n\n");
}

// TEXTFADE (vtable 0x611acc)
class CTextFade : public CCineText {
public:
    float w;                                    // +0x70
    float h;                                    // +0x74
    int fadein;                                 // +0x78
    int fadeout;                                // +0x7c
    float alpha;                                // +0x80
    int tick;                                   // +0x84
    CTextFade(int time, int length, char *section, char *ttid, int x, int y, int font,
              int fadein, int fadeout, int w, int h, int flags);  // 0x4f2440
    CTextFade(int time, int length, char *text, float x, float y, int font, int fadein,
              int fadeout, float w, float h, int flags)
    {
        this->flags = flags;
        this->time = time;
        this->length = length;
        this->text = text;
        this->x = x;
        this->y = y;
        this->w = w;
        this->h = h;
        this->font = font;
        this->fadein = fadein;
        this->fadeout = fadeout;
    }
    void Load();                                                 // 0x4f2500
    void Start();                                                // 0x4f25a0
    void Update();                                               // 0x4f25b0
    void Draw();                                                 // 0x4f2620
    void Save();                                                 // 0x4f2790
    void End() {}                               // (folded into 0x5382e0)
    void Free() {}                              // (folded into 0x5382e0)
    int Type() { return 7; }                                     // 0x4f24f0
};

// 0x4f2440. near (166 of 163 bytes): the order of the pushes and of the
// last stores; retail pushes esi in the prologue, calculates &this->ttid
// before the test of ttid and again for GameText2. Tried: ttid replaced in
// the parameter, a local for the destination, GameText2 of the result of
// strcpy. A retail bug: the constructor of CActor sorts the actor by its
// time before the time is set.
CTextFade::CTextFade(int time, int length, char *section, char *ttid, int x, int y, int font,
                     int fadein, int fadeout, int w, int h, int flags)
{
    this->length = length;
    this->flags = flags;
    this->time = time;
    strcpy(this->ttid, ttid ? ttid : "!NO_TTID");
    text = GameText2(section, this->ttid);
    if (!text || !*text)
        text = this->ttid;
    this->x = (float)x;
    this->y = (float)y;
    this->font = font;
    this->fadein = fadein;
    this->fadeout = fadeout;
    this->w = (float)w;
    this->h = (float)h;
}

// The font of the byte offset o in g_CinemaFonts.
#define FONTAT(o) (*(GFont **)((char *)&g_CinemaFonts[0].font + (o)))

// 0x4f2500: the font of the text (couri20b.fnt). Retail keeps the byte
// offset of the font (i * 0x10c) in a register: o.
void CTextFade::Load()
{
    int i = font;
    void *data;
    unsigned o;

    if (i < 0)
        return;
    o = i * sizeof(CINEFONT);
    if (FONTAT(o))
        return;
    FONTAT(o) = new GFont;
    data = file_LoadFileEx("couri20b.fnt");
    FONTAT(o)->Load((GFONTFILE *)data);
    fmem_Free(data);
}

// 0x4f25a0
void CTextFade::Start()
{
    alpha = 0;
    tick = 0;
}

// 0x4f25b0
void CTextFade::Update()
{
    int t = ++tick;

    if (t < fadein)
        alpha = (float)t / fadein;
    else if (t > length - fadeout)
        alpha = (float)(length - t + 1) / fadeout;
    else
        alpha = 1.0f;
}

extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (gameloop.cpp)

// 0x4f2620: the text in its box with the alpha of the fade; a font below
// 0 is one of the fonts of the game. A retail bug: for another negative
// font the pointer to the font is not set.
void CTextFade::Draw()
{
    float w = (float)(g_CinemaRect[2] - g_CinemaRect[0]);
    float fx = (x * 0.0009765625f) * w + g_CinemaRect[0];
    float h = (float)(g_CinemaRect[3] - g_CinemaRect[1]);
    float fy = (y * 0.0013020834f) * h + g_CinemaRect[1];
    float fw = (this->w * 0.0009765625f) * w;
    float fh = (this->h * 0.0013020834f) * h;
    float s = w * 0.0015625f;
    int a = (int)(alpha * 255.0f) << 24;
    GAMEFONT gf, *f;

#ifdef DFSRC_MODERN
    if (font >= 16)     // the 16 fonts of the scripts
        return;
#endif
    if (font >= 0) {
        gf.sx = s;
        gf.sy = s;
        gf.font = g_CinemaFonts[font].font;
        Unknown4f7120(text, &gf, (int)fx, (int)fy, (int)(fx + fw), (int)(fy + fh), 4, a + 0xffffff, 0);
        return;
    }
    switch (font) {
    case -1:
        f = &g_GameFonts[1];
        break;
    case -2:
        f = &g_GameFonts[2];
        break;
    case -3:
        f = &g_GameFonts[3];
        break;
#ifdef DFSRC_MODERN
    default:            // no font (RETAIL_BUGS.md)
        return;
#endif
    }
    Unknown4f7120(text, f, (int)fx, (int)fy, (int)(fx + fw), (int)(fy + fh), 4, a + 0xffffff, 0);
}

// 0x4f2790
void CTextFade::Save()
{
    if (!g_CinemaFile)
        return;
    fprintf(g_CinemaFile, "BEGIN TEXTFADE\n");
    SaveFlags();
    fprintf(g_CinemaFile, "\tTICKS_START    %d\n", time);
    fprintf(g_CinemaFile, "\tTICKS_DURATION %d\n", length);
    fprintf(g_CinemaFile, "\tTTID           %s\n", ttid);
    fprintf(g_CinemaFile, "\tTEXT_POINT     %.3d %.3d\n", (int)x, (int)y);
    fprintf(g_CinemaFile, "\tTEXT_DIMENSION %.3d %.3d\n", (int)w, (int)h);
    fprintf(g_CinemaFile, "\tFONTINDEX      %d\n", font);
    fprintf(g_CinemaFile, "\tFADEIN_TICKS   %d\n", fadein);
    fprintf(g_CinemaFile, "\tFADEOUT_TICKS  %d\n", fadeout);
    fprintf(g_CinemaFile, "END\n\n");
}

// The edit fade of a text (+0x440, +0x444; vtable 0x611a2c).
class CCineEdit : public CActor {
public:
    char label[0x400];                          // +0x020
    int target;                                 // +0x420
    int step;                                   // +0x424
    int value;                                  // +0x428
    int max;                                    // +0x42c
    float x0;                                   // +0x430, of 1024: the label
    float x1;                                   // +0x434: value/max
    float x2;                                   // +0x438: pos
    float y;                                    // +0x43c, of 768
    int pos;                                    // +0x440
    int state;                                  // +0x444
    CCineEdit(int time, char *label, int value, int max, float y)
    {
        this->time = time;
        flags = 1;
        length = 0x367e0;
        strcpy(this->label, label);
        target = -1;
        step = -1;
        x0 = 192.0f;
        x1 = 692.0f;
        x2 = 832.0f;
        this->y = y;
        this->value = value;
        this->max = max;
    }
    void Start();                                                // 0x4f28b0
    void Update();                                               // 0x4f28d0
    void Draw();                                                 // 0x4f2960
    void Load() {}                              // (folded into 0x5382e0)
    void End() {}
    void Free() {}
    void Save() {}
    int Type() { return 11; }                                    // 0x4ef9a0
};

// 0x4f28b0
void CCineEdit::Start()
{
    pos = 0;
    state = 4;
}

extern "C" void PlayMenuSound(DFINT sound);                    // 0x4be3a0 (dbf.cpp)
extern DFINT g_Unknowna02124;                                  // 0xa02124, a sound

// 0x4f28d0: pos goes to target by step each 4 frames, with a sound at
// the end.
void CCineEdit::Update()
{
    if (pos != target)
        g_CinemaTyping = 1;
    if (state) {
        state--;
        return;
    }
    if (pos != target) {
        if (target > 0) {
            pos += step;
            if (pos > target)
                pos = target;
        } else if (target < 0) {
            pos -= step;
            if (pos < target)
                pos = target;
        }
        if (pos == target)
            PlayMenuSound(g_Unknowna02124);
    }
    state = 4;
}

// 0x4f2960: the label, value/max and pos on one line.
void CCineEdit::Draw()
{
    float w = (float)(g_CinemaRect[2] - g_CinemaRect[0]);
    float px1 = (x1 / 1024.0f) * w + g_CinemaRect[0];
    float px2 = (x2 / 1024.0f) * w + g_CinemaRect[0];
    int py = (int)((y / 768.0f) * (g_CinemaRect[3] - g_CinemaRect[1]) + g_CinemaRect[1]);
    char buf[32];

    DrawFontText(&g_GameFonts[2], (int)((x0 / 1024.0f) * w + g_CinemaRect[0]), py, label, -1, 0);
    if (value >= 0) {
        if (max >= 0)
            sprintf(buf, "%ld/%ld", value, max);
        else
            sprintf(buf, "%ld", value);
        DrawFontText3(&g_GameFonts[2], (int)px1, py, buf, -1, 0);
    }
    if (target != -1 || step != -1) {
        sprintf(buf, "%ld", pos);
        DrawFontText3(&g_GameFonts[2], (int)px2, py, buf, -1, 0);
    }
}

// CHAPTERMARKER (vtable 0x611978)
class CChapterMarker : public CActor {
public:
    CChapterMarker(int time, int length)
    {
        flags = 0;
        this->time = time;
        this->length = length;
    }
    void Save();                                                 // 0x4f2ab0
    void Load() {}                              // (folded into 0x5382e0)
    void Start() {}
    void Update() {}
    void Draw() {}
    void End() {}
    void Free() {}
    int Type() { return 6; }                                     // 0x4eef20
};

// 0x4f2ab0
void CChapterMarker::Save()
{
    if (!g_CinemaFile)
        return;
    fprintf(g_CinemaFile, "BEGIN CHAPTERMARKER\n");
    SaveFlags();
    fprintf(g_CinemaFile, "\tTICKS_START    %d\n", time);
    fprintf(g_CinemaFile, "\tTICKS_DURATION %d\n", length);
    fprintf(g_CinemaFile, "END\n\n");
}

extern "C" {
void ClearDialogQueue(void);                                 // 0x442c70 (dialog.h)
void Unknown4bd7a0(void);                                    // 0x4bd7a0 (dbf.cpp)
void HideOverlays(void);                                     // 0x464310 (pilot.h)
}
extern int g_9f3710;                                         // 0x9f3710
int g_Unknownb5a474;                                         // 0xb5a474
int g_Unknownb5b8e0;                                         // 0xb5b8e0

struct GAMESTATS;
extern GAMESTATS g_Stats;                                    // 0x9eaa30 (items.cpp)
struct CINESAVECOUNT {
    unsigned int max : 8;                       // +0x00
    unsigned int used : 8;                      // +0x01
};
#define g_SaveCount (*(CINESAVECOUNT *)((char *)&g_Stats + 0x7c)) // 0x9eaaac
struct CLIENTCLOCK;
#define g_Unknown7c72c0 (*(int *)((char *)&g_Clock + 0x08))  // 0x7c72c0
extern int g_GameState;                                      // 0x9f3704 (gameloop.cpp)
extern char g_StatsName[0x100];                              // 0xd06300 (scores.cpp)
extern "C" {
extern char g_NoText[];                                      // 0x71e014, "" (dcb.cpp)
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
int CountSavedGames(void);                                   // 0x5192f0 (scores.cpp)
void ScoreSlot(int a, DFINT b);                                // 0x519460 (scores.cpp)
}
CActor *g_EpilogFade;                                        // 0xb5b878
char g_EpilogSlots[8][0x80];                                 // 0xb5abc8, the texts of the save slots (to 0xb5afc8)

extern "C" int file_ExistsEx(char *name);                    // 0x564200 (nlib.h)
int g_CinemaLast;                                            // 0xb5b884, the last frame of the scene
int g_CinemaStage;                                           // 0xb5b3e0, the stage of Unknown4ef9b0
int g_Unknownb5b028;                                         // 0xb5b028
int g_Unknownb5b03c;                                         // 0xb5b03c
int g_Unknownb5b048;                                         // 0xb5b048
int g_Unknownb5b8fc;                                         // 0xb5b8fc

static inline void SetCinemaName(char *name)
{
    if (name && *name) {
        strncpy(g_CinemaName, name, sizeof(g_CinemaName));
        g_CinemaName[sizeof(g_CinemaName) - 1] = 0;
    } else {
        g_CinemaName[0] = 0;
    }
}

// 0x4ed780: a scene: the script name (else <mission>.cin), else the
// picture <mission>.pcx, in the letterbox.
void PlayCinema(char *name)
{
    SetLetterbox();
    g_CinemaOn = 1;
    g_Unknownb5b90c = 0;
    g_Unknownb5afc8 = 0;
    g_Unknownb5a998 = 0;
    g_Unknownb5b044 = 0;
    g_CinemaMode = 0;
    SetCinemaName(name);
    if (file_ExistsEx(g_CinemaName)) {
        LoadCinema(g_CinemaName);
    } else {
        char pic[0x100];

        strcpy(pic, g_9f1f62);
        SetExtension(pic, "pcx");
        if (file_ExistsEx(pic)) {
            ShowCinemaImage(pic);
            SetCinemaColors();
        } else {
            g_CinemaOn = 1;
        }
    }
}

// The scene of the end of a mission: the script <mission>.end, else the
// picture <mission>.pcx. Without a scene, a camera move of 600 frames from
// the player. Then the letterbox comes in and the scene player
// (Unknown4ef9b0) starts. The function has C++ linkage (retail has an EH
// frame for the two `new`; VC6 with /GX makes no EH frame in a function
// that is defined extern "C").
// The inline decisions of retail come from the inline budget: the delete
// loop of ClearCinema is an inline function of its own (DeleteActors),
// the colours are set with a local for the colour (retail keeps it in
// eax; the inline SetCinemaColors keeps it in ecx), and dead inline
// calls use up the budget before the letterbox. Thus retail's calls of
// the scalar deleting destructors of CActor (0x4ef930) and GFont
// (0x4f07c0), of ~CActor (0x4f04b0) and of SetCinemaColors come out.
// 0x4ef500
void StartMissionEnd(void)
{
    CActor *a;
    char path[0x80];
    CINECAMERA from, to;

    ClearCinema();
    g_CinemaTime = -1;
    g_CinemaCamera = g_Unknownb5ab40;
    g_CinemaCamera2 = 0;
    g_Unknownb5b36c = 0;
    g_Unknownb5a998 = 0;
    g_Unknownb5b044 = 0;
    {
        CINEACTORC *c;
        int col;

        g_CinemaColor2 = g_CinemaColor = 0x500000;
        c = FindActor(g_CinemaCamera);
        if (c) {
            col = c->color;
            g_CinemaColor = col;
        }
        c = FindActor(g_CinemaCamera2);
        if (c) {
            col = c->color;
            g_CinemaColor2 = col;
        }
    }
    strcpy(path, g_9f1f62);
    SetExtension(path, "end");
    if (file_ExistsEx(path))
        PlayCinema(path);
    CinemaTimes();
    g_CinemaLast = g_CinemaEnd - 1;
    if (g_CinemaLast <= 0) {
        for (;;) {
            for (a = g_Actors; a; a = a->next) {
                if (a->Type() == 2)
                    break;
            }
            if (!a)
                break;
            delete a;
        }
        from.place.pos.x = g_PlayerState.player->place.pos.x;
        from.place.pos.y = g_PlayerState.player->place.pos.y;
        from.place.pos.z = g_PlayerState.player->place.pos.z;
        from.place.angle.x = g_PlayerState.player->place.angle.x;
        from.place.angle.y = g_PlayerState.player->place.angle.y;
        from.place.angle.z = 0;
        to.place.pos.x = g_PlayerState.player->place.pos.x;
        to.place.pos.y = g_PlayerState.player->place.pos.y;
        to.place.pos.z = g_PlayerState.player->place.pos.z;
        to.place.angle.x = g_PlayerState.player->place.angle.x;
        to.place.angle.y = g_PlayerState.player->place.angle.y;
        to.place.angle.z = 0;
        new CCameraMove(0, 600, 1, &from, &to, 0x500000, 0, 0, 0, 0, 0);
        g_CinemaLast = 0x253;
        g_CinemaCamera = 0;
        g_Unknownb5ab40 = 0;
    }
    // Dead inline calls: they use up the inline budget (see above).
    {
        int t = 0;

        if (t) {
            FreeCinemaFont(&g_CinemaFonts[1]);
            FreeCinemaFont(&g_CinemaFonts[2]);
            FreeCinemaFont(&g_CinemaFonts[3]);
            FreeCinemaFont(&g_CinemaFonts[4]);
            FreeCinemaFont(&g_CinemaFonts[5]);
            FreeCinemaFont(&g_CinemaFonts[6]);
        }
    }
    new CLetterbox(0, 0x3e, 1);
    g_CinemaOn = 1;
    g_Unknownb5b90c = 0;
    g_Unknownb5b394 = 0;
    for (a = g_Actors; a; a = a->next)
        a->Load();
    g_CinemaMode = 1;
    g_CinemaStage = 0;
    g_Unknownb5b028 = 0;
    g_Unknownb5b03c = 0;
    g_Unknownb5b048 = -1;
    g_Unknownb5b8fc = 0;
    HideOverlays();
}

// The statistics of the game (g_Stats, 0x9eaa30) by their address.
#define STAT(a) (*(int *)((char *)&g_Stats + ((a) - 0x9eaa30)))
#define g_EndTargetX (g_CinemaCameras[1].place.pos.x)           // 0xb5b968
#define g_EndTargetY (g_CinemaCameras[1].place.pos.y)           // 0xb5b96c
CActor *g_Unknownb5b390;                                     // 0xb5b390, the last fade of the end
extern DFINT g_Snd_WIN_WHOOSH;                                 // 0xa02120 (dbf.cpp)
extern "C" {
void QueueCommand(int cmd, int target, int a, int b, int c); // 0x45f8c0
int Distance(int adx, int ady, int adz);                     // 0x55e6a0
int MissionRating(void);                                     // 0x416eb0 (items.cpp)
}

// 0x4ef9b0: the stages of the end of a mission (g_CinemaStage): 0: the
// scene runs to its last frame; 1: the player climbs to 0xdc0000; 2: he
// flies to the target point (the second camera); 3: he turns to it and
// the screen goes white near it; 4: the picture bhd_Epil.tga and the
// statistics of the mission (CCineEdit); 5: the fade, then the game ends.
// (The rows 0x4ef9e1, 0x4efd52 and 0x4f010a are inside it.) near: the
// registers of the two distances (the size is retail's).
void Unknown4ef9b0(void)
{
    OBJECT *pl;
    int tx, ty;
    int d, turn, done, t, v;

    ty = g_EndTargetY;
    pl = g_PlayerState.player;
    tx = g_EndTargetX;
    switch (g_CinemaStage) {
    case 0:
        if (g_CinemaTime >= g_CinemaLast)
            g_CinemaStage = 4;
        break;
    case 1:
        if (pl->place.pos.z >= 0xdc0000)
            g_CinemaStage++;
        break;
    case 2:
        if (Distance(abs(pl->place.pos.x - tx), abs(pl->place.pos.y - ty), 0) < 0xb40000) {
            if (g_Unknownb5b028 < 0x578)
                g_Unknownb5b028 += 0x28;
            QueueCommand(0x104, 0, 0, g_Unknownb5b028, 0x12345678);
            return;
        }
        g_Unknownb5b048 = -1;
        g_Unknownb5b8fc = 0;
        g_CinemaStage++;
        break;
    case 3:
        g_Unknownb5b8fc++;
        d = Distance(abs(pl->place.pos.x - tx), abs(pl->place.pos.y - ty), 0);
        turn = ((int)(atan2((double)(ty - pl->place.pos.y), (double)(tx - pl->place.pos.x)) * 683565275.5764316)
                - pl->place.angle.x) >> 17;
        if (turn > 0x400)
            turn = 0x400;
        else if (turn < -0x400)
            turn = -0x400;
        QueueCommand(0x107, 0, 0, turn, 0x12345678);
        QueueCommand(0x104, 0, 0, g_Unknownb5b028, 0x12345678);
        if (d < 0x500000)
            g_Unknownb5b048 = d;
        if (d < 0x180000) {
            g_Unknownb5b860 = 0xffffff;
            g_Unknownb5afc8 = 1;
            g_Unknownb5ba70 = 1.0f - d * 6.357829e-07f;
        }
        if (d < 0x100000 && !g_Unknownb5b03c) {
            PlayMenuSound(g_Snd_WIN_WHOOSH);
            g_Unknownb5b03c = 1;
        }
        done = 0;
        if (d > g_Unknownb5b048 && g_Unknownb5b048 != -1)
            done = 1;
        if (g_Unknownb5b8fc > 0x744)
            done = 1;
        if (d < 0x40000 || done) {
            g_Unknownb5afc8 = 1;
            g_Unknownb5b394 = 1;
            g_Unknownb5b860 = 0xffffff;
            g_Unknownb5ba70 = 1.0f;
            g_CinemaStage++;
            g_Unknownb5b87c = 0;
        }
        break;
    case 4:
        if (!g_Unknownb5b87c)
            break;
        t = g_CinemaTime + 1;
        g_Unknown7c72c0 = 1;
        g_Unknownb5b390 = new CImageFade(t, 0x20, g_NoText, 1, 0, 1, 0xffffff);
        g_Unknownb5b390->Load();
        t += 0x20;
        g_Unknownb5b390 = new CImageFade(t, 0x20, g_NoText, 2, 0, 1, 0xffffff);
        g_Unknownb5b390->Load();
        g_Unknownb5b390 = new CImageFade(t, 0x367e0, "bhd_Epil.tga", 3, 0);
        g_Unknownb5b390->Load();
        t += 0x7c;
        new CCineEdit(t, MenuText("Epilog", "STREPILOG_OBJECTIVEBONUS"), STAT(0x9eaa78),
                      STAT(0x9eaa34), 160.0f);
        v = STAT(0x9eaa90) + STAT(0x9eaa60) + STAT(0x9eaa88) + STAT(0x9eaa58) + STAT(0x9eaa80)
            + STAT(0x9eaa50);
        t += 0x3c;
        if (v < 0)
            v = 0;
        else if (v > STAT(0x9eaa38))
            v = STAT(0x9eaa38);
        new CCineEdit(t, MenuText("Epilog", "STREPILOG_ENEMYUNITS"), v, STAT(0x9eaa38), 208.0f);
        v = STAT(0x9eaa98) + STAT(0x9eaa68);
        t += 0x3c;
        new CCineEdit(t, MenuText("Epilog", "STREPILOG_TEAMUNITS"), v, -1, 256.0f);
        v = STAT(0x9eaaa0) + STAT(0x9eaa70);
        t += 0x3c;
        new CCineEdit(t, MenuText("Epilog", "STREPILOG_FRIENDLYUNITS"), v, -1, 304.0f);
        v = g_SaveCount.used;
        t += 0x3c;
        MissionRating();
        new CCineEdit(t, MenuText("Epilog", "STREPILOG_SAVEGAME_BONUS"), v, -1, 352.0f);
        t += 0x3c;
        new CTextFade(t, 0x367e0, "CineText", MenuText("Epilog", "STREPILOG_KEYINFO"), 0, 0x26c, -2,
                      0x8c, 0x8c, 0x400, 100, 1);
        g_CinemaStage++;
        break;
    case 5:
        g_Unknownb5ba70 -= 0.01f;
        g_Unknownb5b8fc++;
        if (g_Unknownb5ba70 < 0.0f)
            g_Unknownb5afc8 = 0;
        if (g_Unknownb5b8fc > 0x48a8)
            g_GameState = 1;
        break;
    }
}


// The parser of the scripts: what a block BEGIN <type> .. END gives to the
// constructor of its actor.
int g_CineStart;                                             // 0xb5ba7c, TICKS_START
int g_CineLength;                                            // 0xb5ba80, TICKS_DURATION
unsigned int g_CineFlags;                                    // 0xb5ba84, FLAGS
int g_CineArgA;                                              // 0xb5b864, the kind, the camera, the font
int g_CineArgB;                                              // 0xb5b398, the source, the second camera, FOV, FADEIN_TICKS
int g_CineArgC;                                              // 0xb5a590, PAUSETICKS, CURVE_TYPE, FADEOUT_TICKS
float g_CineCurve;                                           // 0xb5b368, CURVE_PARAM
int g_CineX;                                                 // 0xb5a580
int g_CineY;                                                 // 0xb5a584
int g_CineW;                                                 // 0xb5a588
int g_CineH;                                                 // 0xb5a58c
DWORD g_CineColor;                                           // 0xb5afcc, RGB
char g_CineText[0x400];                                      // 0xb5a598, FILENAME, TTID
extern char g_CinemaBackupDir[];                             // 0x71850c (actor.cpp's .bss)
// The flags of EDITOR_FLAGS (retail has the table in the .data of
// actor.cpp). Before, the link gave a stub of zeros: no flag was known.
CINEFLAG g_EditorFlags[] = {                                 // 0x623150
    { "Show_Ticks", 1 },
    { "Use_System_Events", 2 },
    { 0, 0xffffffff },
};
#define g_EditorFlagBits (*(int *)&g_Unknown71816c)          // 0x71816c
extern "C" OBJECT *FindObjectById(int id);                   // 0x43c040 (savegame.cpp)

// The static places of the parser have an empty destructor.
struct CINECAMERAS : CINECAMERA {
    ~CINECAMERAS() {}
};
struct CAMSPECS : CAMSPEC {
    ~CAMSPECS() {}
};

// 0x4ed9d0: one line of a script (ParseFile). BEGIN <type> starts an
// actor, the lines after it set its values, END makes it. Not 0 stops the
// parse (END of MOVEOBJECT: a retail bug).
// near (40 bytes more): the tail merges. Retail keeps the copies of case 1
// (FADESTAY, FILENAME) and the other cases jump to them; ours keeps the
// last copies (case 3, case 7).
int CinemaToken(TOKENS *tokens, int line)
{
    static CINECAMERAS from;                                 // 0xb5b408, CBEGIN
    static CINECAMERAS to;                                   // 0xb5afd0, CEND
    static CAMSPECS spec1;                                   // 0xb5a9a0, CBEGIN_COM
    static CAMSPECS spec2;                                   // 0xb5b3a0, CEND_COM
    int i, j;
    unsigned char r, g, b;

    if (!tokens)
        return 0;
    if (!_stricmp(tokens->token[0], "BACKUP_DIR")) {
        strcpy(g_CinemaBackupDir, tokens->token[1]);
        return 0;
    }
    if (!_stricmp(tokens->token[0], "EDITOR_FLAGS")) {
        for (i = 1; i < 30; i++) {
            if (!*tokens->token[i])
                return 0;
            for (j = 0; g_EditorFlags[j].name; j++) {
                if (!_stricmp(tokens->token[i], g_EditorFlags[j].name))
                    g_EditorFlagBits |= g_EditorFlags[j].bit;
            }
        }
        return 0;
    }
    if (!_stricmp(tokens->token[0], "PRIMARYCAMERA_INDEX")) {
        if (!_stricmp(tokens->token[1], "CAMERA0")) {
            g_CinemaCamera = 0;
            return 0;
        }
        if (!_stricmp(tokens->token[1], "CAMERA1")) {
            g_CinemaCamera = 1;
            return 0;
        }
        if (!_stricmp(tokens->token[1], "CAMERA2")) {
            g_CinemaCamera = 2;
            return 0;
        }
        if (!_stricmp(tokens->token[1], "CAMERA3")) {
            g_CinemaCamera = 3;
            return 0;
        }
        return 0;
    }
    if (!_stricmp(tokens->token[0], "BEGIN")) {
        if (!_stricmp(tokens->token[1], "CHAPTERMARKER")) {
            g_CineType = 6;
            return 0;
        }
        if (!_stricmp(tokens->token[1], "EDITFADE")) {
            g_CineType = 4;
            return 0;
        }
        if (!_stricmp(tokens->token[1], "IMAGEFADE")) {
            g_CineType = 1;
            return 0;
        }
        if (!_stricmp(tokens->token[1], "LETTERBOX")) {
            g_CineType = 2;
            return 0;
        }
        if (!_stricmp(tokens->token[1], "MOVECAMERA")) {
            memset(&spec1, 0, sizeof(CAMSPEC));
            memset(&spec2, 0, sizeof(CAMSPEC));
            g_CineType = 3;
            return 0;
        }
        if (!_stricmp(tokens->token[1], "MOVEOBJECT")) {
            g_CineType = 12;
            return 0;
        }
        if (!_stricmp(tokens->token[1], "TELETYPE")) {
            g_CineType = 5;
            return 0;
        }
        if (!_stricmp(tokens->token[1], "TEXTFADE")) {
            g_CineType = 7;
            return 0;
        }
        return 0;
    }
    if (!_stricmp(tokens->token[0], "END")) {
        switch (g_CineType) {
        case 1:
            new CImageFade(g_CineStart, g_CineLength, g_CineText, g_CineArgA, g_CineArgC, g_CineArgB,
                           g_CineColor);
            break;
        case 2:
            new CLetterbox(g_CineStart, g_CineLength, g_CineArgA);
            break;
        case 3:
            new CCameraMove(g_CineStart - 0x30, g_CineLength, g_CineArgA, &from, &to, g_CineArgB,
                            g_CineArgC, g_CineCurve, &spec1, &spec2, 0);
            break;
        case 4:
            new CEditFade(g_CineStart, g_CineLength, g_CineArgA, g_CineArgB);
            break;
        case 5:
            new CTeletype(g_CineStart, g_CineLength, g_CineText, g_CineX, g_CineY, g_CineArgA, 0);
            break;
        case 6:
            new CChapterMarker(g_CineStart, g_CineStart + 0x1f);
            break;
        case 7:
            new CTextFade(g_CineStart, g_CineLength, "CineText", g_CineText, g_CineX, g_CineY,
                          g_CineArgA, g_CineArgB, g_CineArgC, g_CineW, g_CineH, g_CineFlags);
            break;
#ifdef DFSRC_MODERN
        case 12:    // MOVEOBJECT: no actor, but the parse goes on (RETAIL_BUGS.md)
            break;
#endif
        default:
            return 1;
        }
        g_CineStart = 0;
        g_CineLength = 0;
        g_CineType = -1;
#ifdef DFSRC_MODERN
        g_CineFlags = 0;    // the FLAGS are of one block
#endif
        return 0;
    }
    if (!_stricmp(tokens->token[0], "TICKS_START")) {
        g_CineStart = atoi(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(tokens->token[0], "TICKS_DURATION")) {
        g_CineLength = atoi(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(tokens->token[0], "FLAGS")) {
        for (i = 1; i < tokens->count; i++) {
            for (j = 0; g_CinemaFlags[j].name; j++) {
                if (!_stricmp(tokens->token[i], g_CinemaFlags[j].name))
                    g_CineFlags |= g_CinemaFlags[j].bit;
            }
        }
        return 0;
    }
    switch (g_CineType) {
    case 4:
        if (!_stricmp(tokens->token[0], "CINDEX") || !_stricmp(tokens->token[0], "CINDEX_BEGIN")) {
            if (!_stricmp(tokens->token[1], "CAMERA0")) {
                g_CineArgA = 0;
                return 0;
            }
            if (!_stricmp(tokens->token[1], "CAMERA1")) {
                g_CineArgA = 1;
                return 0;
            }
            if (!_stricmp(tokens->token[1], "CAMERA2")) {
                g_CineArgA = 2;
                return 0;
            }
            if (!_stricmp(tokens->token[1], "CAMERA3")) {
                g_CineArgA = 3;
                return 0;
            }
        } else if (!_stricmp(tokens->token[0], "CINDEX_END")) {
            if (!_stricmp(tokens->token[1], "CAMERA0")) {
                g_CineArgB = 0;
                return 0;
            }
            if (!_stricmp(tokens->token[1], "CAMERA1")) {
                g_CineArgB = 1;
                return 0;
            }
            if (!_stricmp(tokens->token[1], "CAMERA2")) {
                g_CineArgB = 2;
                return 0;
            }
            if (!_stricmp(tokens->token[1], "CAMERA3")) {
                g_CineArgB = 3;
                return 0;
            }
        }
        break;
    case 1:
        if (!_stricmp(tokens->token[0], "FILENAME")) {
            strcpy(g_CineText, tokens->token[1]);
            return 0;
        }
        if (!_stricmp(tokens->token[0], "FADETYPE")) {
            if (!_stricmp(tokens->token[1], "FADEIN")) {
                g_CineArgA = 1;
                return 0;
            }
            if (!_stricmp(tokens->token[1], "FADEOUT")) {
                g_CineArgA = 2;
                return 0;
            }
            if (!_stricmp(tokens->token[1], "FADESTAY")) {
                g_CineArgA = 3;
                return 0;
            }
        } else if (!_stricmp(tokens->token[0], "FADESOURCE")) {
            if (!_stricmp(tokens->token[1], "IMAGE")) {
                g_CineArgB = 0;
                return 0;
            }
            if (!_stricmp(tokens->token[1], "RGB")) {
                g_CineArgB = 1;
                return 0;
            }
        } else if (!_stricmp(tokens->token[0], "RGB")) {
            r = atoi(tokens->token[1]);
            g = atoi(tokens->token[2]);
            b = atoi(tokens->token[3]);
            g_CineColor = 0xff000000 + (r << 16) + (g << 8) + b;
            return 0;
        } else if (!_stricmp(tokens->token[0], "PAUSETICKS")) {
            g_CineArgC = atoi(tokens->token[1]);
        }
        break;
    case 2:
        if (!_stricmp(tokens->token[0], "FADETYPE")) {
            if (!_stricmp(tokens->token[1], "FADEIN")) {
                g_CineArgA = 1;
                return 0;
            }
            if (!_stricmp(tokens->token[1], "FADEOUT")) {
                g_CineArgA = 2;
                return 0;
            }
            if (!_stricmp(tokens->token[1], "FADESTAY")) {
                g_CineArgA = 3;
                return 0;
            }
        }
        break;
    case 3:
        if (!_stricmp(tokens->token[0], "CINDEX") || !_stricmp(tokens->token[0], "CINDEX_BEGIN")) {
            if (!_stricmp(tokens->token[1], "CAMERA0")) {
                g_CineArgA = 0;
                return 0;
            }
            if (!_stricmp(tokens->token[1], "CAMERA1")) {
                g_CineArgA = 1;
                return 0;
            }
            if (!_stricmp(tokens->token[1], "CAMERA2")) {
                g_CineArgA = 2;
                return 0;
            }
            if (!_stricmp(tokens->token[1], "CAMERA3")) {
                g_CineArgA = 3;
                return 0;
            }
        } else if (!_stricmp(tokens->token[0], "CBEGIN")) {
            from.place.pos.x = (int)(atof(tokens->token[1]) * 65536.0);
            from.place.pos.y = (int)(atof(tokens->token[2]) * 65536.0);
            from.place.pos.z = (int)(atof(tokens->token[3]) * 65536.0);
            from.place.angle.x = (int)(atoi(tokens->token[4]) * 11930465.0f);
            from.place.angle.y = (int)(atoi(tokens->token[5]) * 11930465.0f);
            from.place.angle.z = (int)(atoi(tokens->token[6]) * 11930465.0f);
            return 0;
        } else if (!_stricmp(tokens->token[0], "CEND")) {
            to.place.pos.x = (int)(atof(tokens->token[1]) * 65536.0);
            to.place.pos.y = (int)(atof(tokens->token[2]) * 65536.0);
            to.place.pos.z = (int)(atof(tokens->token[3]) * 65536.0);
            to.place.angle.x = (int)(atoi(tokens->token[4]) * 11930465.0f);
            to.place.angle.y = (int)(atoi(tokens->token[5]) * 11930465.0f);
            to.place.angle.z = (int)(atoi(tokens->token[6]) * 11930465.0f);
            g_CineArgC = 0;
            g_CineArgB = 0x500000;
            g_CineCurve = 0;
            return 0;
        } else if (!_stricmp(tokens->token[0], "CBEGIN_COM")) {
            spec1.posmode = atoi(tokens->token[1]);
            spec1.unknown04 = atoi(tokens->token[2]);
            if (spec1.unknown04)
                spec1.posobj = FindObjectById(spec1.unknown04);
            spec1.offset.x = (int)(atof(tokens->token[3]) * 65536.0);
            spec1.offset.y = (int)(atof(tokens->token[4]) * 65536.0);
            spec1.offset.z = (int)(atof(tokens->token[5]) * 65536.0);
            spec1.angmode = atoi(tokens->token[6]);
            spec1.unknown1c = atoi(tokens->token[7]);
            if (spec1.unknown1c)
                spec1.angobj = FindObjectById(spec1.unknown1c);
            spec1.amp.x = (int)(atoi(tokens->token[8]) * 11930465.0f);
            spec1.amp.y = (int)(atoi(tokens->token[9]) * 11930465.0f);
            spec1.amp.z = (int)(atoi(tokens->token[10]) * 11930465.0f);
            spec1.angle.x = (int)(atoi(tokens->token[11]) * 11930465.0f);
            spec1.angle.y = (int)(atoi(tokens->token[12]) * 11930465.0f);
            spec1.angle.z = (int)(atoi(tokens->token[13]) * 11930465.0f);
            return 0;
        } else if (!_stricmp(tokens->token[0], "CEND_COM")) {
            spec2.posmode = atoi(tokens->token[1]);
            spec2.unknown04 = atoi(tokens->token[2]);
            if (spec2.unknown04)
                spec2.posobj = FindObjectById(spec2.unknown04);
            spec2.offset.x = (int)(atof(tokens->token[3]) * 65536.0);
            spec2.offset.y = (int)(atof(tokens->token[4]) * 65536.0);
            spec2.offset.z = (int)(atof(tokens->token[5]) * 65536.0);
            spec2.angmode = atoi(tokens->token[6]);
            spec2.unknown1c = atoi(tokens->token[7]);
            if (spec2.unknown1c)
                spec2.angobj = FindObjectById(spec2.unknown1c);
            spec2.amp.x = (int)(atoi(tokens->token[8]) * 11930465.0f);
            spec2.amp.y = (int)(atoi(tokens->token[9]) * 11930465.0f);
            spec2.amp.z = (int)(atoi(tokens->token[10]) * 11930465.0f);
            spec2.angle.x = (int)(atoi(tokens->token[11]) * 11930465.0f);
            spec2.angle.y = (int)(atoi(tokens->token[12]) * 11930465.0f);
            spec2.angle.z = (int)(atoi(tokens->token[13]) * 11930465.0f);
            return 0;
        } else if (!_stricmp(tokens->token[0], "FOV")) {
            g_CineArgB = atoi(tokens->token[1]);
            return 0;
        } else if (!_stricmp(tokens->token[0], "CURVE_TYPE")) {
            g_CineArgC = atoi(tokens->token[1]);
        } else if (!_stricmp(tokens->token[0], "CURVE_PARAM")) {
            g_CineCurve = (float)atof(tokens->token[1]);
            return 0;
        }
        break;
    case 5:
        if (!_stricmp(tokens->token[0], "TTID")) {
            strcpy(g_CineText, tokens->token[1]);
            return 0;
        }
        if (!_stricmp(tokens->token[0], "TEXT_POINT")) {
            g_CineX = atoi(tokens->token[1]);
            g_CineY = atoi(tokens->token[2]);
            return 0;
        }
        if (!_stricmp(tokens->token[0], "FONTINDEX")) {
            g_CineArgA = atoi(tokens->token[1]);
            return 0;
        }
        break;
    case 7:
        if (!_stricmp(tokens->token[0], "TTID")) {
            strcpy(g_CineText, tokens->token[1]);
            return 0;
        }
        if (!_stricmp(tokens->token[0], "TEXT_POINT")) {
            g_CineX = atoi(tokens->token[1]);
            g_CineY = atoi(tokens->token[2]);
            return 0;
        }
        if (!_stricmp(tokens->token[0], "TEXT_DIMENSION")) {
            g_CineW = atoi(tokens->token[1]);
            g_CineH = atoi(tokens->token[2]);
            return 0;
        }
        if (!_stricmp(tokens->token[0], "FONTINDEX")) {
            g_CineArgA = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(tokens->token[0], "FADEIN_TICKS")) {
            g_CineArgB = atoi(tokens->token[1]);
            return 0;
        }
        if (!_stricmp(tokens->token[0], "FADEOUT_TICKS"))
            g_CineArgC = atoi(tokens->token[1]);
        break;
    }
    return 0;
}

// The constructor of CActor comes after the functions that have unwind
// states for their new expressions (CinemaToken, Unknown4ef9b0), as in
// retail.
// 0x4f03f0: the actor goes into the list, which is sorted by time.
CActor::CActor()
{
    CActor *a;

    scene = 0;
    flags = 0;
    if (!g_Actors) {
        g_NumActors = 1;
        prev = 0;
        next = 0;
        g_CinemaFile = 0;
        g_Actors = this;
        g_LastActor = this;
        return;
    }
    g_NumActors++;
    if (time < g_Actors->time) {
        prev = 0;
        next = g_Actors;
        g_Actors->prev = this;
        g_Actors = this;
        return;
    }
    if (time >= g_LastActor->time) {
        prev = g_LastActor;
        next = 0;
        g_LastActor->next = this;
        g_LastActor = this;
        return;
    }
    for (a = g_Actors; a->next; a = a->next) {
        if (time < a->next->time) {
            prev = a;
            next = a->next;
            a->next->prev = this;
            a->next = this;
            return;
        }
    }
}

#pragma auto_inline(off)
// 0x4f0d70: a scene of one picture (a fade out of the file).
void ShowCinemaImage(char *file)
{
    CActor *a;
    CImageFade *f;

    ClearCinema();
    g_CinemaCamera = 0;
    f = new CImageFade(0, 0x5d, file, 2, 0);
    f->scene = 1;
    g_Unknownb5ab40 = g_CinemaCamera;
    g_Unknownb5b394 = 0;
    // Dead inline calls: they use up the inline budget, thus ~CActor is
    // called (not inlined) in the delete loop of ClearCinema, as in retail.
    {
        int t = 0;

        if (t) {
            FreeCinemaFont(&g_CinemaFonts[1]);
            FreeCinemaFont(&g_CinemaFonts[2]);
        }
    }
    for (a = g_Actors; a; a = a->next)
        a->Load();
}
#pragma auto_inline(on)

// 0x4f0eb0: the scene of the loading screen: loadscrn.pcx fades out,
// with the bars of the letterbox in and out.
void AddLoadScreen(void)
{
    CActor *a;

    a = new CImageFade(0, 0x5d, "loadscrn.pcx", 2, 0x17);
    a->scene = 1;
    a = new CLetterbox(0, 0x3e, 1);
    a->scene = 1;
    CinemaTimes();
    a = new CLetterbox(g_CinemaEnd, 0x3e, 2);
    a->scene = 1;
}

// 0x4f2b20: the scene of the end of a mission: the scene that runs is
// freed, the letterbox comes in and the first camera is cut to.
void StartEpilogue(void)
{
    CActor *a;

    g_9f3710 = 1;
    ClearDialogQueue();
    Unknown4bd7a0();
    ClearCinema();
    g_CinemaTime = -1;
    g_CinemaCamera = g_Unknownb5ab40;
    g_CinemaCamera2 = 0;
    g_Unknownb5b36c = 0;
    g_Unknownb5a998 = 0;
    g_Unknownb5b044 = 0;
    SetCinemaColors();
    new CLetterbox(0, 100, 1);
    new CEditFade(0, 1, 0, 0);
    g_CinemaOn = 1;
    g_Unknownb5b90c = 0;
    g_Unknownb5b394 = 0;
    for (a = g_Actors; a; a = a->next)
        a->Load();
    g_CinemaMode = 2;
    g_Unknownb5b8e0 = 0;
    g_Unknownb5a474 = 0;
    HideOverlays();
}

// 0x4f2cd0: the stages of the end of a mission: 1: when the letterbox is in,
// a white flash, the picture bhd_Epl2.tga and the texts (the name of the
// player, the save slots, the keys); 2: the fade of the scene; the game
// ends after 0x48a8 frames. near: retail keeps the zero in esi and the
// time in edi (ours the reverse).
void UpdateEpilogue(void)
{
    int y;
    int n;
    int i;
    char *slot;
    int t;

    y = 0xe6;
    switch (g_Unknownb5b8e0) {
    case 0:
        g_Unknownb5b8e0 = 1;
        break;
    case 1:
        if (!g_Unknownb5b87c)
            break;
        t = g_CinemaTime + 0xf9;
        g_Unknown7c72c0 = 1;
        g_EpilogFade = new CImageFade(t, 0x20, g_NoText, 1, 0, 1, 0xffffff);
        g_EpilogFade->Load();
        t += 0x20;
        g_EpilogFade = new CImageFade(t, 0x20, g_NoText, 2, 0, 1, 0xffffff);
        g_EpilogFade->Load();
        g_EpilogFade = new CImageFade(t, 0x367e0, "bhd_Epl2.tga", 3, 0);
        g_EpilogFade->Load();
        new CTextFade(t, 0x367e0, "CineText", MenuText("Overlays", "STROVER2"), 0, 0x78, -2, 100,
                      0x8c, 0x400, 100, 1);
        if (g_StatsName[0])
            new CTextFade(t, 0x367e0, g_StatsName, 0.0f, 160.0f, -2, 0x8c, 0x8c, 1024.0f, 100.0f, 1);
        n = CountSavedGames();
        if (n) {
            slot = g_EpilogSlots[0];
            for (i = 1; i <= (int)g_SaveCount.max; i++) {
                ScoreSlot(i, (DFINT)slot);
                t += 0x20;
                new CTextFade(t, 0x367e0, "CineText", slot, 0, y, -2, 0x8c, 0x8c, 0x400, 100, 1);
                y += 0x20;
                slot += 0x80;
            }
        }
        t += 0x7c;
        new CTextFade(t, 0x367e0, "CineText", MenuText("Epilog", "STREPILOG_KEYINFO"), 0, 600, -2,
                      0x8c, 0x8c, 0x400, 100, 1);
        if (n)
            new CTextFade(t + 0x3e, 0x367e0, "CineText", MenuText("Epilog", "STREPILOG_KEYINFO2"), 0,
                          0x278, -2, 0x8c, 0x8c, 0x400, 100, 1);
        g_Unknownb5b8e0++;
        ClearDialogQueue();
        Unknown4bd7a0();
        break;
    case 2:
        g_Unknownb5ba70 -= 0.01f;
        g_Unknownb5a474++;
        if (g_Unknownb5ba70 < 0.0f)
            g_Unknownb5afc8 = 0;
        if (g_Unknownb5a474 > 0x48a8)
            g_GameState = 1;
        break;
    }
}

#pragma auto_inline(off)
// An empty destructor (folded into 0x5382e0 by the retail link).
CWaveTables::~CWaveTables() {}

// The type of the actor: 1 (folded into 0x558ff0, `return 1`).
int CImageFade::Type() { return 1; }
#pragma auto_inline(on)
