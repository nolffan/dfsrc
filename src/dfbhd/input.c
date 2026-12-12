/* input.c -- the mouse of the game: its position, its buttons and the
 * wheel, the handlers that get its events, the cursor of Windows.
 * Reconstructed for dfsrc from dfbhd.exe (0x567550..0x5679c0); a C object
 * of NovaLogic's C library.
 */

#include <string.h>
#include "nlib.h"
#ifdef DFSRC_MODERN
#include "modern.h"
#endif

MOUSESTATE g_Mouse;

/* 0x567550 */
void mouse_Init(void)
{
    memset(&g_Mouse, 0, sizeof(g_Mouse));
    g_Mouse.y = 0;
    g_Mouse.x = 0;
    g_Mouse.dy = 0;
    g_Mouse.dx = 0;
    g_Mouse.buttons = 0;
}

/* 0x567580 */
void mouse_FreeHandlers(void)
{
    if (g_Mouse.handlers) {
        fmem_Free(g_Mouse.handlers);
        g_Mouse.handlers = 0;
        g_Mouse.count = 0;
    }
}

/* 0x5675b0 */
void input_ShowCursor(void)
{
    ShowCursor(TRUE);
}

/* 0x5675c0: hides the cursor of Windows (its count below 0). */
void input_HideCursor(void)
{
    while (ShowCursor(FALSE) >= 0)
        ;
}

/* 0x5675e0: shows the cursor of Windows (its count 0 or more). */
void input_ForceCursor(void)
{
    while (ShowCursor(TRUE) < 0)
        ;
}

/* 0x567600: the handler of the mouse (the only one). */
void mouse_SetHandler(MOUSEHANDLER h)
{
    g_Mouse.count = 0;
    if (g_Mouse.handlers) {
        fmem_Free(g_Mouse.handlers);
        g_Mouse.handlers = 0;
    }
    if (h) {
        g_Mouse.handlers = fmem_Alloc(sizeof(MOUSEHANDLER), 4, 0);
        if (g_Mouse.handlers) {
            g_Mouse.count = 1;
            g_Mouse.handlers[0] = h;
        }
    }
}

/* 0x567660: adds a handler (h 0 removes the handler *slot). */
void mouse_AddHandler(MOUSEHANDLER h, unsigned int *slot)
{
    unsigned int i;
    MOUSEHANDLER *p;

    if (!h && slot && *slot < g_Mouse.count) {
        g_Mouse.handlers[*slot] = 0;
        return;
    }
    for (i = 0; i < g_Mouse.count; i++) {
        if (!g_Mouse.handlers[i]) {
            g_Mouse.handlers[i] = h;
            if (slot)
                *slot = i;
            return;
        }
    }
    if (g_Mouse.handlers) {
        p = fmem_Realloc(g_Mouse.handlers, (g_Mouse.count + 1) * sizeof(MOUSEHANDLER), 4);
        if (p)
            g_Mouse.handlers = p;
#ifdef DFSRC_MODERN
        else
            return;     /* retail writes after the end of the old array */
#endif
    } else
        g_Mouse.handlers = fmem_Alloc(sizeof(MOUSEHANDLER), 4, 0);
#ifdef DFSRC_MODERN
    if (!g_Mouse.handlers)
        return;
#endif
    g_Mouse.handlers[g_Mouse.count] = h;
    if (slot)
        *slot = g_Mouse.count;
    g_Mouse.count++;
}

/* 0x567710: a message of the mouse: the position, the buttons, the
 * event to the handlers (1 move, 2 and 4 the left button down and up,
 * 8 and 0x10 the right one, 0x20 and 0x40 the middle one; the wheel gives
 * 0x100 or 0x200 for each step of 120). */
void mouse_Event(int buttons, LPARAM pos, UINT msg, int setPos)
{
    unsigned int i;

    if (setPos) {
        g_Mouse.x = (short)LOWORD(pos);
        g_Mouse.y = (short)HIWORD(pos);
    }
    g_Mouse.buttons = buttons;
    for (i = 0; i < g_Mouse.count; i++) {
        if (g_Mouse.handlers[i]) {
            switch (msg) {
            case WM_MOUSEMOVE:
                msg = 1;
                break;
            case WM_LBUTTONDOWN:
            case WM_NCLBUTTONDOWN:
                msg = 2;
                break;
            case WM_LBUTTONUP:
            case WM_NCLBUTTONUP:
                msg = 4;
                break;
            case WM_RBUTTONDOWN:
            case WM_NCRBUTTONDOWN:
                msg = 8;
                break;
            case WM_RBUTTONUP:
            case WM_NCRBUTTONUP:
                msg = 0x10;
                break;
            case WM_MBUTTONDOWN:
            case WM_NCMBUTTONDOWN:
                msg = 0x20;
                break;
            case WM_MBUTTONUP:
            case WM_NCMBUTTONUP:
                msg = 0x40;
                break;
            case 0x20a:                 /* WM_MOUSEWHEEL */
                g_Mouse.wheel += buttons >> 16;
                while (g_Mouse.wheel >= 120) {
                    g_Mouse.wheel -= 120;
                    g_Mouse.handlers[i](0x100, buttons);
                }
                while (g_Mouse.wheel <= -120) {
                    g_Mouse.wheel += 120;
                    g_Mouse.handlers[i](0x200, buttons);
                }
                return;
            }
            g_Mouse.handlers[i](msg, buttons);
        }
    }
}

/* 0x567880: puts the cursor in the middle of the window. */
void mouse_Center(void)
{
    POINT p;
    RECT r;

    p.x = 0;
    p.y = 0;
    ClientToScreen(g_hWnd, &p);
    GetClientRect(g_hWnd, &r);
    g_Mouse.x = (r.right - r.left) >> 1;
    g_Mouse.y = (r.bottom - r.top) >> 1;
    SetCursorPos(p.x + g_Mouse.x, p.y + g_Mouse.y);
}

/* 0x5678f0: gives the messages of the mouse in the queue to mouse_Event,
 * then puts the cursor at (320, 240); dx and dy are the movement. */
void mouse_Read(void)
{
    POINT p;
    MSG msg;

    p.x = 0;
    p.y = 0;
    while (PeekMessage(&msg, g_hWnd, WM_MOUSEFIRST, 0x209, PM_REMOVE))
        mouse_Event(msg.wParam, msg.lParam, msg.message, 1);
    ClientToScreen(g_hWnd, &p);
    SetCursorPos(p.x + 320, p.y + 240);
    g_Mouse.dx = g_Mouse.x - 320;
    g_Mouse.dy = g_Mouse.y - 240;
#ifdef DFSRC_MODERN
    {
        int dx, dy;

        /* raw input (rawmouse.c): the counts of the mouse */
        if (rawmouse_Read(&dx, &dy)) {
            g_MouseSum[0] += g_Mouse.dx;
            g_MouseSum[1] += g_Mouse.dy;
            g_MouseSum[2] += dx;
            g_MouseSum[3] += dy;
            g_Mouse.dx = dx;
            g_Mouse.dy = dy;
        }
    }
#endif
    g_Mouse.x = 320;
    g_Mouse.y = 240;
}
