// oedreg.cpp -- the "registers" of the object editor: controls of the
// dialogs that show a value of the model. Ctrl+click selects a register
// (a red frame); the right button opens the SelectionsMenu, to copy and
// paste one value or the selected values.
// Reconstructed for dfsrc from df4oed.exe (0x401de0..0x4023a0). The name
// of the file is ours.

#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <windowsx.h>
#include "oed.h"

#pragma auto_inline(off)

int g_RegClipSize;                       // 0x4bef08
int g_RegClipType;                       // 0x4bef0c
void *g_RegClip;                         // 0x4bf060
int g_RegCount;                                 // 0x4bf294
int g_CtrlRegCount;                             // 0x4bf298
REGCTRL g_Regs[MAX_REGS];                       // 0x4bf2a8
char g_CtrlRegList[256][256];                   // 0x4c03a8, the names of the registers in use

// 0x401de0
void RegFreeAll(void)
{
    int i;

    for (i = 0; i < g_RegCount; i++) {
        if (g_Regs[i].saved) {
            free(g_Regs[i].saved);
            g_Regs[i].saved = NULL;
        }
    }
    if (g_RegClip) {
        free(g_RegClip);
        g_RegClip = NULL;
    }
    g_RegCount = 0;
}

// 0x401e40
int RegCountSelected(void)
{
    int i, n;

    n = 0;
    for (i = 0; i < g_RegCount; i++)
        if (g_Regs[i].selected)
            n++;
    return n;
}

// 0x401e60
REGCTRL *RegFind(int id)
{
    REGCTRL *r;
    int i;

    for (i = 0; i < g_RegCount; i++) {
        r = &g_Regs[i];
        if (r->id == id)
            return r;
    }
    return NULL;
}

// 0x401e90
void RegSet(REGCTRL *r, void *data, int size, int type)
{
    r->data = data;
    r->size = size;
    r->type = type;
}

// 0x401eb0: keeps the values of the selected registers.
void RegSaveSelected(void)
{
    int i;

    for (i = 0; i < g_RegCount; i++) {
        if (g_Regs[i].saved) {
            free(g_Regs[i].saved);
            g_Regs[i].saved = NULL;
        }
        if (g_Regs[i].selected) {
            g_Regs[i].saved = malloc(g_Regs[i].size);
            memcpy(g_Regs[i].saved, g_Regs[i].data, g_Regs[i].size);
        }
    }
}

// 0x401f20
void RegRestoreSelected(void)
{
    int i;

    for (i = 0; i < g_RegCount; i++)
        if (g_Regs[i].selected && g_Regs[i].saved)
            memcpy(g_Regs[i].data, g_Regs[i].saved, g_Regs[i].size);
}

// 0x401f70
void RegCopy(REGCTRL *r)
{
    if (g_RegClip) {
        free(g_RegClip);
        g_RegClip = NULL;
    }
    g_RegClip = malloc(r->size);
    g_RegClipSize = r->size;
    g_RegClipType = r->type;
    memcpy(g_RegClip, r->data, g_RegClipSize);
}

// 0x401fd0
void RegPaste(REGCTRL *r)
{
    if (g_RegClip && r->size == g_RegClipSize && r->type == g_RegClipType)
        memcpy(r->data, g_RegClip, g_RegClipSize);
}

// 0x402010
void RegMenu(HWND hwnd, int x, int y, int one, REGCTRL *r)
{
    int n;
    UINT gray;

    n = RegCountSelected();
    gray = !one;
    EnableMenuItem(g_hRegMenu, ID_REG_COPY, gray);
    if (one)
        gray = r->type != g_RegClipType;
    EnableMenuItem(g_hRegMenu, ID_REG_PASTE, gray);
    EnableMenuItem(g_hRegMenu, ID_REG_COPY_SEL, n == 0);
    EnableMenuItem(g_hRegMenu, ID_REG_PASTE_SEL, n == 0);
    TrackPopupMenu(g_hRegMenu, TPM_RIGHTBUTTON, x, y, 0, hwnd, NULL);
}

// 0x4020c0: the red frame of a selected register.
void RegPaint(REGCTRL *r)
{
    HDC hdc;
    HPEN pen, oldpen;
    HGDIOBJ oldbrush;

    if (!r->selected)
        return;
    hdc = GetDC(r->hwnd);
    pen = CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
    oldpen = (HPEN)SelectObject(hdc, pen);
    oldbrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, r->frame.left, r->frame.top, r->frame.right, r->frame.bottom);
    Rectangle(hdc, r->frame.left + 1, r->frame.top + 1, r->frame.right - 1, r->frame.bottom - 1);
    Rectangle(hdc, r->frame.left + 2, r->frame.top + 2, r->frame.right - 2, r->frame.bottom - 2);
    SelectObject(hdc, oldpen);
    SelectObject(hdc, oldbrush);
    ReleaseDC(r->hwnd, hdc);
    DeleteObject(pen);
}

// 0x402190
BOOL RegLButtonDown(REGCTRL *r, UINT keys, POINT *pt)
{
    // Ctrl+click: the button-up selects the register.
    if (keys & MK_CONTROL)
        return TRUE;
    return FALSE;
}

// 0x4021a0
BOOL RegLButtonUp(REGCTRL *r, UINT keys, POINT *pt)
{
    if (keys & MK_CONTROL) {
        r->selected = !r->selected;
        InvalidateRect(r->hwnd, NULL, TRUE);
        return TRUE;
    }
    return FALSE;
}

// 0x4021d0
BOOL RegRButtonUp(REGCTRL *r, UINT keys, POINT *pt)
{
    ClientToScreen(r->hwnd, pt);
    RegMenu(r->hwnd, pt->x, pt->y, 1, r);
    return TRUE;
}

// 0x402210
LRESULT CALLBACK RegWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    REGCTRL *r;
    POINT pt;
    LRESULT ret;

    pt.x = LOWORD(lParam);
    pt.y = HIWORD(lParam);
    r = (REGCTRL *)GetWindowLong(hwnd, GWL_USERDATA);
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_REG_COPY:
            RegCopy(r);
            break;
        case ID_REG_PASTE:
            RegPaste(r);
            PostMessage(r->parent, WM_REG_PASTED, 0, 0);
            break;
        case ID_REG_COPY_SEL:
        case ID_REG_PASTE_SEL:
            PostMessage(r->parent, WM_COMMAND, wParam, lParam);
            break;
        }
        break;
    case WM_PAINT:
        ret = CallWindowProc(r->oldproc, hwnd, WM_PAINT, wParam, lParam);
        RegPaint(r);
        return ret;
    case WM_SETTEXT:
        ret = CallWindowProc(r->oldproc, hwnd, WM_SETTEXT, wParam, lParam);
        InvalidateRect(r->hwnd, NULL, TRUE);
        return ret;
    case WM_LBUTTONDOWN:
        if (RegLButtonDown(r, wParam, &pt))
            return TRUE;
        break;
    case WM_RBUTTONUP:
        if (RegRButtonUp(r, wParam, &pt))
            return TRUE;
        break;
    case WM_LBUTTONUP:
        if (RegLButtonUp(r, wParam, &pt))
            return TRUE;
        break;
    }
    return CallWindowProc(r->oldproc, hwnd, msg, wParam, lParam);
}
