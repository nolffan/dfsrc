/* display.h -- the display of the modern build: the list of the screen
 * modes, the window modes (full screen, window, borderless window), the
 * antialiasing and the anisotropic filter, the wide screen (the field of
 * view, the 2D layers, the movies) and the settings of the display in
 * dfv.cfg. docs/MODERN.md, "The display".
 *
 * display.cpp has the code. The scored build does not have it: the whole
 * text of display.cpp is in #ifdef DFSRC_MODERN, and the game files call
 * it only in #ifdef DFSRC_MODERN.
 */

#ifndef DISPLAY_H
#define DISPLAY_H

#ifdef DFSRC_MODERN

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The settings of the display (dfv.cfg, the section "// MODERN DISPLAY"). */
typedef struct DISPLAYCFG {
    int width, height;      /* screen_width, screen_height: 0 0 is the desktop */
    int fov;                /* fov: degrees across a 4:3 screen; 0: the mission's */
    int aniso;              /* anisotropy: 1 (off), 2, 4, 8, 16 */
    int movies43;           /* movies_4x3: 1 the movies keep their aspect */
    int menus43;            /* menus_4x3: 1 the menus are 4:3 in the centre */
    int hud43;              /* hud_4x3: 1 the HUD is 4:3 in the centre; 0 at the edges */
    int lod;                /* model_detail: percent of the distances of the models' details; 100 retail */
} DISPLAYCFG;
extern DISPLAYCFG g_Display;

/* The window modes (the key "windowed" of dfv.cfg). */
#define DISPLAY_FULLSCREEN  0
#define DISPLAY_WINDOW      1
#define DISPLAY_BORDERLESS  2

/* The settings: the defaults (ResetOptions), a key of dfv.cfg (1 if it is
 * a key of the display), the lines of dfv.cfg (SaveOptions). */
void display_Reset(void);
/* the section [Display] of modern.ini (modcfg.c); windowed and aa are the
 * fields of g_Options that retail also keeps in dfv.cfg */
void display_LoadOptions(int *windowed, int *aa);
void display_SaveOptions(int windowed, int aa);

/* The screen modes of the adapter (32 bits, 640 x 480 or larger), index
 * 1..n. display_SetResolutions makes the list and gives the index of the
 * mode of the settings (the desktop if it is 0 0 or not in the list); it
 * gives cur when Direct3D is not open. */
int display_SetResolutions(int adapter, int cur);
int display_NumModes(void);
int display_ModeSize(int index, int *w, int *h);
int display_NextMode(int index, int step);
void display_SelectMode(int index);

/* The text of the button of the resolution: fn is CB_Resolution; button.c
 * gives the button's text in its place. */
void display_SetResButton(void *fn, int index);
void *display_ResString(void *fn, void *str);

/* The window for a screen of w x h (SetVideoMode, after the device is
 * made): its style, its size and its place. windowed is the mode. */
void display_SetWindowStyle(void *hwnd, int windowed);
void display_PlaceWindow(void *hwnd, int w, int h, int windowed);
/* The position of the mouse in the client area, in pixels of the back
 * buffer (a borderless window can be larger than the back buffer). */
long display_MapMouse(long pos);

/* The filter of a stage (GHW::Flush): f is D3DTEXF_POINT or
 * D3DTEXF_LINEAR. dev is IDirect3DDevice8 *. */
void display_SetFilter(void *dev, int stage, int f);
/* The highest antialiasing of the menu (the samples). */
#define DISPLAY_MAX_AA 8

/* The wide screen. display_Aspect gives the factor (w / h) / (4 / 3) of a
 * view of w x h (1 if it is not wider than 4:3): the tangent of the half
 * horizontal field of view is that much larger (Hor+). */
float display_Aspect(float w, float h);
/* A view that is drawn into a render target and then stretched over the
 * screen (the sight view and the wide view of the weapon, shaders.cpp):
 * while it is set (not 0), display_Aspect gives this factor (the one of
 * the screen), and not the one of the target. */
extern float g_StretchAspect;
/* The field of view of the normal view of the player (16.16 degrees):
 * the setting fov, else the mission's. */
int display_PlayerFov(int mission);
/* The scale of the level of detail of the models for a view of w x h:
 * retail's 640 / w, with the 4:3 width of the height when the view is
 * wider (the wide screen does not lower the detail), times model_detail. */
float display_LodScale(int w, int h);

/* The 2D of the menus (800 x 600 units): the scale and the offset of x.
 * mnu_Init calls display_MenuScale. */
void display_MenuScale(int w, int h, float *sx, float *sy, float *mx, float *my);
extern int g_MnuOffsetX;
/* The 2D vertices of GLib2 (g_VB, screen pixels) between display_Begin2D
 * and display_End2D move by dx pixels. GVertexBuffer::Lock and Unlock
 * (gdevice.cpp) call display_Locked and display_Unlocking. */
void display_Begin2D(int dx);
void display_End2D(void);
void display_Locked(void *vb, void *data);
void display_Unlocking(void *vb, unsigned count);
/* The 2D of the HUD (1024 x 768 units, ViewPoint): a point to pixels and
 * back, for a view of w x h. */
void display_HudPoint(int w, int h, int *x, int *y);
void display_HudPointInv(int w, int h, int *x, int *y);
/* The width of a 4:3 screen of the height of the screen (the scale of the
 * fonts and the pictures of the HUD). */
int display_Width43(int w, int h);
/* the outer radius of the dark ring of the scope: to the corners */
float display_ScopeOuter(float r, float cx, float cy);
/* the loading screens: 4:3 in the centre (menus_4x3) */
int display_Load43(int on);
void display_LoadRect(int *rect, int w, int h);
/* A full-screen movie of mw x mh in the rectangle r (left, top, right,
 * bottom): with movies_4x3 it keeps its aspect, in the centre. */
void display_FitMovie(float *r, int mw, int mh);

#ifdef __cplusplus
}
#endif

#endif /* DFSRC_MODERN */

#endif /* DISPLAY_H */
