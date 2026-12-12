/* xinput.c -- the modern build only: an XInput controller (an Xbox pad,
 * or what Steam Input gives).
 *
 * Retail reads one DirectInput joystick (joystick.c); its axes and
 * buttons are bound to the commands in Options > Remap. The modern build
 * keeps that path, and adds the XInput pad as a second input that the
 * game sees as its keyboard and its mouse:
 *
 *   - The buttons and the triggers are commands of the game, by the name
 *     of the command (g_KeyCmdDefs, the "name" field: "attack_1",
 *     "move_jump", ...). A press of the button is a press of the key that
 *     the pilot has for that command (WM_KEYDOWN and WM_KEYUP to the
 *     window, as a real key).
 *     Thus Remap changes the keys, and the pad follows. A command without
 *     a key, but with a mouse button, gets the mouse button.
 *   - The left stick is the four keys of the movement (forward, back,
 *     strafe left, strafe right).
 *   - The right stick is the movement of the mouse (pad_Look): the speed
 *     of the mouse, the inversion and the zoom of the scope apply. It is
 *     added for each frame of 16 ms of the simulation, thus the speed of
 *     the turn is the same at each frame rate.
 *   - In the menus the left stick moves the cursor, A is the left button
 *     of the mouse, B is Escape, the D-pad is the arrow keys and Start is
 *     Enter.
 *
 * XInput is loaded at run time: xinput1_4.dll, xinput1_3.dll, then
 * xinput9_1_0.dll. Without one, or without a pad, nothing changes. The
 * pad is the first of the 4 slots that has a pad; the empty slots are
 * asked again once each second.
 *
 * [Controller] of modern.ini: Enabled, LookSpeed (percent), InvertLook,
 * LookDeadZone and MoveDeadZone (percent of the travel), MenuCursorSpeed
 * (pixels each second), and one key for each button and trigger with the
 * name of its command (empty: nothing). docs/MODERN.md lists the defaults.
 *
 * DFSRC_PADTEST=<file> (environment): a test pad. The file has one line:
 * "<buttons> <lx> <ly> <rx> <ry> <lt> <rt>" (the buttons as XInput's
 * wButtons, in hex with 0x or in decimal; the sticks -32768..32767; the
 * triggers 0..255). build/run.sh writes it (the step "pad").
 */

#ifdef DFSRC_MODERN

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "nlib.h"
#include "modern.h"

/* XInput (the headers of VC6 do not have it). */
typedef struct {
    WORD wButtons;
    BYTE bLeftTrigger;
    BYTE bRightTrigger;
    SHORT sThumbLX;
    SHORT sThumbLY;
    SHORT sThumbRX;
    SHORT sThumbRY;
} DFPAD;

typedef struct {
    DWORD dwPacketNumber;
    DFPAD Gamepad;
} DFPADSTATE;

typedef DWORD (WINAPI *GETSTATEFN)(DWORD, DFPADSTATE *);

#define PAD_UP 0x0001
#define PAD_DOWN 0x0002
#define PAD_LEFT 0x0004
#define PAD_RIGHT 0x0008
#define PAD_START 0x0010
#define PAD_BACK 0x0020
#define PAD_LS 0x0040
#define PAD_RS 0x0080
#define PAD_LB 0x0100
#define PAD_RB 0x0200
#define PAD_A 0x1000
#define PAD_B 0x2000
#define PAD_X 0x4000
#define PAD_Y 0x8000

/* The view of a command of the game (pilot.h, KEYCMD; 100 bytes). */
typedef struct {
    short id;
    char unknown02[2];
    unsigned int flags;
    unsigned char type;
    char unknown09[3];
    int order;
    short key;                          /* +0x10, the key */
    short key2;                         /* +0x12, the mouse buttons */
    unsigned char button;
    char unknown15;
    short key3;
    short key4;
    unsigned char button2;
    char text[0x43 - 0x1b];
    char name[0x64 - 0x43];             /* +0x43 */
} PADCMD;
extern PADCMD g_KeyCmdDefs[768];        /* pilot.cpp */

/* The inputs of the pad that are commands: the 14 buttons (not Start in
 * a mission: Escape), the 2 triggers, the 4 directions of the left
 * stick. */
enum {
    IN_A, IN_B, IN_X, IN_Y, IN_LB, IN_RB, IN_BACK, IN_START, IN_LS, IN_RS,
    IN_DUP, IN_DDOWN, IN_DLEFT, IN_DRIGHT, IN_LT, IN_RT,
    IN_MFWD, IN_MBACK, IN_MLEFT, IN_MRIGHT, IN_COUNT
};

static const char *s_Keys[IN_COUNT] = {
    "A", "B", "X", "Y", "LeftBumper", "RightBumper", "Back", "Start",
    "LeftStickClick", "RightStickClick", "DPadUp", "DPadDown", "DPadLeft",
    "DPadRight", "LeftTrigger", "RightTrigger",
    "MoveForward", "MoveBack", "MoveLeft", "MoveRight"
};

static const char *s_Defaults[IN_COUNT] = {
    "move_jump",                        /* A */
    "Crouch",                           /* B */
    "magazine",                         /* X: reload */
    "useitem",                          /* Y: use (vehicles, doors) */
    "cycleweaponP",                     /* LB */
    "cycleweaponN",                     /* RB */
    "map_toggle",                       /* Back */
    "escape",                           /* Start */
    "Prone",                            /* LS */
    "NVG",                              /* RS */
    "Stand",                            /* D-pad up */
    "binoculars",                       /* D-pad down */
    "LeanRoll_left",                    /* D-pad left */
    "LeanRoll_right",                   /* D-pad right */
    "scope",                            /* LT */
    "attack_1",                         /* RT */
    "move_forward", "move_back", "strafe_left", "strafe_right"
};

static const WORD s_Bits[IN_DUP + 4] = {
    PAD_A, PAD_B, PAD_X, PAD_Y, PAD_LB, PAD_RB, PAD_BACK, PAD_START, PAD_LS,
    PAD_RS, PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT
};

static int s_Init;
static int s_On;
static GETSTATEFN s_GetState;
static int s_Slot = -1;
static DWORD s_NextScan;
static char *s_TestFile;
static DWORD s_TestRead;
static DFPAD s_Pad;                     /* the state of this frame */
static int s_Have;                      /* a pad answers */

static int s_LookSpeed;                 /* percent */
static int s_Invert;
static int s_LookDead;                  /* percent */
static int s_MoveDead;
static int s_CursorSpeed;
static char s_Cmd[IN_COUNT][32];

static int s_Down[IN_COUNT];            /* the input is down */
static int s_Key[IN_COUNT];             /* the key (or -mask of the mouse) that it pressed */
static int s_MenuMode = -1;             /* the mode of the last frame */
static int s_MenuDown[6];               /* A, B, up, down, left, right, Start in the menus */
static DWORD s_LastPoll;
static float s_CurX, s_CurY;            /* parts of a pixel */
static int s_PadMoving;                 /* the stick moves the cursor */
static int s_PadX, s_PadY;              /* the place of the cursor while it moves */
static float s_LookX, s_LookY;          /* parts of a count */

void pad_Init(void)
{
    static const char *dlls[] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" };
    HMODULE h;
    int i;

    if (s_Init)
        return;
    s_Init = 1;
    if (!cfg_GetInt("Controller", "Enabled", 1))
        return;
    s_LookSpeed = cfg_GetInt("Controller", "LookSpeed", 100);
    s_Invert = cfg_GetInt("Controller", "InvertLook", 0);
    s_LookDead = cfg_GetInt("Controller", "LookDeadZone", 20);
    s_MoveDead = cfg_GetInt("Controller", "MoveDeadZone", 25);
    s_CursorSpeed = cfg_GetInt("Controller", "MenuCursorSpeed", 800);
    if (s_LookDead < 0) s_LookDead = 0;
    if (s_LookDead > 90) s_LookDead = 90;
    if (s_MoveDead < 0) s_MoveDead = 0;
    if (s_MoveDead > 90) s_MoveDead = 90;
    for (i = 0; i < IN_COUNT; i++)
        cfg_GetString("Controller", s_Keys[i], s_Defaults[i], s_Cmd[i], sizeof(s_Cmd[i]));
    s_TestFile = getenv("DFSRC_PADTEST");
    if (s_TestFile && *s_TestFile) {
        s_On = 1;
        return;
    }
    s_TestFile = 0;
    for (i = 0; i < 3 && !s_GetState; i++) {
        h = LoadLibrary(dlls[i]);
        if (h)
            s_GetState = (GETSTATEFN)GetProcAddress(h, "XInputGetState");
    }
    s_On = s_GetState != 0;
}

/* The state of the pad (0: none). */
static int ReadPad(DFPAD *p)
{
    DFPADSTATE st;
    DWORD now = GetTickCount();
    int i;

    if (s_TestFile) {
        static DFPAD test;
        static int have;

        if (!have || now - s_TestRead >= 30) {
            FILE *f = fopen(s_TestFile, "r");

            s_TestRead = now;
            if (f) {
                char line[128];
                int v[7];

                if (fgets(line, sizeof(line), f)
                    && sscanf(line, "%i %i %i %i %i %i %i", &v[0], &v[1], &v[2], &v[3], &v[4],
                              &v[5], &v[6]) == 7) {
                    test.wButtons = (WORD)v[0];
                    test.sThumbLX = (SHORT)v[1];
                    test.sThumbLY = (SHORT)v[2];
                    test.sThumbRX = (SHORT)v[3];
                    test.sThumbRY = (SHORT)v[4];
                    test.bLeftTrigger = (BYTE)v[5];
                    test.bRightTrigger = (BYTE)v[6];
                    have = 1;
                }
                fclose(f);
            }
        }
        if (!have)
            return 0;
        *p = test;
        return 1;
    }
    if (s_Slot >= 0) {
        if (s_GetState(s_Slot, &st) == ERROR_SUCCESS) {
            *p = st.Gamepad;
            return 1;
        }
        s_Slot = -1;
    }
    if ((int)(now - s_NextScan) < 0)
        return 0;
    s_NextScan = now + 1000;
    for (i = 0; i < 4; i++) {
        if (s_GetState(i, &st) == ERROR_SUCCESS) {
            s_Slot = i;
            *p = st.Gamepad;
            return 1;
        }
    }
    return 0;
}

/* A stick with a radial dead zone: x, y in -1..1, the length past the
 * dead zone rescaled to 0..1. */
static void Stick(int sx, int sy, int dead, float *x, float *y)
{
    float fx = sx / 32767.0f, fy = sy / 32767.0f;
    float len = (float)sqrt(fx * fx + fy * fy);
    float d = dead / 100.0f;
    float s;

    if (len <= d || len == 0.0f) {
        *x = 0.0f;
        *y = 0.0f;
        return;
    }
    if (len > 1.0f)
        len = 1.0f;
    s = (len - d) / (1.0f - d) / len;
    *x = fx * s;
    *y = fy * s;
    if (*x > 1.0f) *x = 1.0f;
    if (*x < -1.0f) *x = -1.0f;
    if (*y > 1.0f) *y = 1.0f;
    if (*y < -1.0f) *y = -1.0f;
}

static int FindCmd(const char *name)
{
    int i;

    if (!name[0])
        return -1;
    for (i = 0; i < 768; i++)
        if (g_KeyCmdDefs[i].name[0] && !_stricmp(g_KeyCmdDefs[i].name, name))
            return i;
    return -1;
}

/* A key of the keyboard, as Windows gives it: WM_KEYDOWN or WM_KEYUP to
 * the window. Thus the hook of the menus, the procedure of the window
 * (key_Down, key_Up) and TranslateMessage see it as a real key. */
static void PostKey(int vk, int down)
{
    LPARAM lp = 1 | (MapVirtualKey(vk, 0) << 16);

    if (!down)
        lp |= 0xc0000000;
    PostMessage(g_Sys.hWnd, down ? WM_KEYDOWN : WM_KEYUP, vk, lp);
}

static void MouseButton(int mask, int down)
{
    UINT msg;
    WPARAM w;

    switch (mask) {
    case 1: msg = down ? WM_LBUTTONDOWN : WM_LBUTTONUP; break;
    case 2: msg = down ? WM_RBUTTONDOWN : WM_RBUTTONUP; break;
    case 0x10: msg = down ? WM_MBUTTONDOWN : WM_MBUTTONUP; break;
    default: return;
    }
    w = g_Mouse.buttons;
    if (down)
        w |= mask;
    else
        w &= ~mask;
    PostMessage(g_Sys.hWnd, msg, w, MAKELPARAM(g_Mouse.x, g_Mouse.y));
}

/* The press (or the release) of the input i: the key of its command. */
static void Press(int i, int down)
{
    int c, k;

    if (down) {
        c = FindCmd(s_Cmd[i]);
        if (c < 0)
            return;
        k = g_KeyCmdDefs[c].key & 0xff;
        if (k) {
            s_Key[i] = k;
            PostKey(k, 1);
        } else if (g_KeyCmdDefs[c].key2 & 0x13) {
            k = g_KeyCmdDefs[c].key2 & 1 ? 1 : g_KeyCmdDefs[c].key2 & 2 ? 2 : 0x10;
            s_Key[i] = -k;
            MouseButton(k, 1);
        }
        return;
    }
    k = s_Key[i];
    s_Key[i] = 0;
    if (k > 0)
        PostKey(k, 0);
    else if (k < 0)
        MouseButton(-k, 0);
}

static void ReleaseAll(void)
{
    int i;

    for (i = 0; i < IN_COUNT; i++) {
        if (s_Down[i])
            Press(i, 0);
        s_Down[i] = 0;
    }
}

static void MenuKey(int *was, int now, int vk)
{
    if (now && !*was)
        PostKey(vk, 1);
    else if (!now && *was)
        PostKey(vk, 0);
    *was = now;
}

/* Once in each frame: the buttons of the pad as keys (or the cursor in
 * the menus). */
void pad_Poll(int ingame, int steps)
{
    DFPAD p;
    DWORD now;
    float dt, x, y;
    int in[IN_COUNT];
    int i;

    (void)steps;
    if (!s_Init)
        pad_Init();
    if (!s_On)
        return;
    now = GetTickCount();
    dt = (now - s_LastPoll) / 1000.0f;
    s_LastPoll = now;
    if (dt > 0.1f)
        dt = 0.1f;
    s_Have = ReadPad(&p);
    if (!s_Have || !g_Sys.active || !g_AppActive)
        memset(&p, 0, sizeof(p));
    s_Pad = p;
    if (ingame != s_MenuMode) {
        /* from the menus to the mission or back: release all */
        ReleaseAll();
        for (i = 0; i < 6; i++)
            s_MenuDown[i] = 0;
        s_MenuMode = ingame;
    }
    if (!ingame) {
        POINT c;
        RECT r;
        int mx, my;

        /* the cursor of the game is g_Mouse.x, y (the client area): a
         * WM_MOUSEMOVE gives it the new place (Wine does not send one for
         * SetCursorPos), and the cursor of Windows follows. While the
         * stick moves the cursor, its place is s_PadX, s_PadY: a late
         * WM_MOUSEMOVE of the warp does not move it back. */
        Stick(p.sThumbLX, p.sThumbLY, s_MoveDead, &x, &y);
        if (!s_PadMoving) {
            s_PadX = g_Mouse.x;
            s_PadY = g_Mouse.y;
        }
        s_PadMoving = x != 0.0f || y != 0.0f;
        mx = s_PadX;
        my = s_PadY;
        if (x != 0.0f || y != 0.0f) {
            s_CurX += x * s_CursorSpeed * dt;
            s_CurY -= y * s_CursorSpeed * dt;
            if ((int)s_CurX || (int)s_CurY) {
                GetClientRect(g_Sys.hWnd, &r);
                mx += (int)s_CurX;
                my += (int)s_CurY;
                s_CurX -= (int)s_CurX;
                s_CurY -= (int)s_CurY;
                if (mx < 0) mx = 0;
                if (mx >= r.right) mx = r.right - 1;
                if (my < 0) my = 0;
                if (my >= r.bottom) my = r.bottom - 1;
                s_PadX = mx;
                s_PadY = my;
                c.x = mx;
                c.y = my;
                ClientToScreen(g_Sys.hWnd, &c);
                SetCursorPos(c.x, c.y);
                PostMessage(g_Sys.hWnd, WM_MOUSEMOVE, s_MenuDown[0] ? MK_LBUTTON : 0,
                            MAKELPARAM(mx, my));
            }
        }
        i = (p.wButtons & PAD_A) != 0;
        if (i != s_MenuDown[0]) {
            PostMessage(g_Sys.hWnd, i ? WM_LBUTTONDOWN : WM_LBUTTONUP, i ? MK_LBUTTON : 0,
                        MAKELPARAM(mx, my));
            s_MenuDown[0] = i;
        }
        MenuKey(&s_MenuDown[1], (p.wButtons & PAD_B) != 0, VK_ESCAPE);
        MenuKey(&s_MenuDown[2], (p.wButtons & PAD_UP) != 0, VK_UP);
        MenuKey(&s_MenuDown[3], (p.wButtons & PAD_DOWN) != 0, VK_DOWN);
        MenuKey(&s_MenuDown[4], (p.wButtons & PAD_LEFT) != 0, VK_LEFT);
        MenuKey(&s_MenuDown[5], (p.wButtons & PAD_RIGHT) != 0, VK_RIGHT);
        return;
    }
    for (i = 0; i <= IN_DRIGHT; i++)
        in[i] = (p.wButtons & s_Bits[i]) != 0;
    in[IN_LT] = p.bLeftTrigger > 30;
    in[IN_RT] = p.bRightTrigger > 30;
    Stick(p.sThumbLX, p.sThumbLY, s_MoveDead, &x, &y);
    in[IN_MFWD] = y > 0.4f;
    in[IN_MBACK] = y < -0.4f;
    in[IN_MLEFT] = x < -0.4f;
    in[IN_MRIGHT] = x > 0.4f;
    for (i = 0; i < IN_COUNT; i++) {
        if (in[i] && !s_Down[i])
            Press(i, 1);
        else if (!in[i] && s_Down[i])
            Press(i, 0);
        s_Down[i] = in[i];
    }
}

int g_PadLookTicks;

/* The right stick as a movement of the mouse, for ticks frames of 16 ms
 * of the simulation. A full push turns 180 degrees each second across and
 * 120 up and down at LookSpeed 100 (the response is the square of the
 * push past the dead zone, for small aims). speed is the speed of the
 * mouse of the pilot (g_MouseSpeed): the game turns speed * 16384 units
 * (of 2^32 for a turn) for each count of the mouse (GameLoop multiplies
 * the movement by 4 and gives each part to two frames of the game,
 * MouseCommands multiplies by speed / 32, the command 166 by 0x10000;
 * measured: 300 counts at speed 128 turn 52.7 degrees). Thus the speed of
 * the pad does not change with the speed of the mouse. */
void pad_Look(int *dx, int *dy, int ticks, int speed)
{
    float x, y, r, len, rate;

    if (!s_On || !s_Have || ticks <= 0)
        return;
    Stick(s_Pad.sThumbRX, s_Pad.sThumbRY, s_LookDead, &x, &y);
    len = (float)sqrt(x * x + y * y);
    if (len == 0.0f)
        return;
    g_PadLookTicks += ticks;
    if (speed < 1)
        speed = 1;
    r = len;                            /* the square of the length */
    /* counts for one degree, times the time */
    rate = 11930464.7f / (speed * 16384.0f) * s_LookSpeed / 100.0f * ticks * 0.016f;
    s_LookX += x * r * 180.0f * rate;
    s_LookY += (s_Invert ? y : -y) * r * 120.0f * rate;
    *dx += (int)s_LookX;
    *dy += (int)s_LookY;
    s_LookX -= (int)s_LookX;
    s_LookY -= (int)s_LookY;
}

#endif /* DFSRC_MODERN */
