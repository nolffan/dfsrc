// oedinfo.cpp -- the object editor: the small information windows (the
// center point and the items of the current layer).
// Reconstructed for dfsrc from df4oed.exe (0x411730..). The name of the
// file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "oed.h"

#pragma auto_inline(off)

#define ID_CENTER_PICK  115                     // WM_COMMAND to the frame
#define ID_ITEM_PICK    170

extern float g_Center[3];                       // 0x14d57d0 (oeddlg.cpp)
extern int g_Indent;                            // 0x10fe320, the indent of the lists
extern int g_LineHeight;                        // 0x10fe324, the height of a line of text

extern int g_ViewMode;                          // 0x14d57f4
extern int g_InsertMode;                        // 0x14d57f8
extern int g_RenderMode;                        // 0x14d5cd0 (oedrender.cpp)
void DrawPage(RECT rc, HDC hdc, MODEL *m, int mode);            // 0x40f850
void PageMouse(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam); // 0x412970
LRESULT RenderPaint(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam); // 0x47b990
void DrawPageOverlay(HDC hdc);                  // 0x411c20 (oeddlg.cpp)

int g_PickA;                                    // 0x4de538
int g_PickB;                                    // 0x4de550

// 0x411730
void ClearPick(void)
{
    if (g_PickB || g_PickA) {
        g_PickB = 0;
        g_PickA = 0;
        InvalidateRect(g_hViewWnd, NULL, TRUE);
    }
}

// 0x411760: draws the list of the items of the current layer.
void PaintItemInfo(HWND hwnd, HDC hdc)
{
    RECT rc;
    int i;
    int verts, polys;
    int nv, np;
    HGDIOBJ old;
    char text[256];
    MODEL *m;

    m = &g_Models[g_CurModel];
    verts = 0;
    polys = 0;
    GetClientRect(hwnd, &rc);
    old = SelectObject(hdc, GetStockObject(ANSI_VAR_FONT));
    SetBkMode(hdc, TRANSPARENT);
    switch (g_LayerMode) {
    case LAYER_OBJECTS:
        rc.top += 5;
        rc.left += 5;
        sprintf(text, "Object: %s", m->name);
        DrawText(hdc, text, -1, &rc, DT_SINGLELINE | DT_NOCLIP);
        rc.top += g_LineHeight + g_LineHeight / 2;
        sprintf(text, "Sub Objects: %i", m->nobjects);
        DrawText(hdc, text, -1, &rc, DT_SINGLELINE | DT_NOCLIP);
        rc.left += g_Indent;
        for (i = 0; i < m->nobjects; i++) {
            nv = m->objects[i].nverts;
            np = m->objects[i].npolys;
            rc.top += g_LineHeight;
            sprintf(text, "%s %4i %4i", m->objects[i].name, nv, np);
            DrawText(hdc, text, -1, &rc, DT_SINGLELINE | DT_NOCLIP);
            verts += nv;
            polys += np;
        }
        rc.left -= g_Indent;
        if (m->nobjects) {
            rc.top += g_LineHeight + g_LineHeight / 2;
            sprintf(text, "Vertices: %i", verts);
            DrawText(hdc, text, -1, &rc, DT_SINGLELINE | DT_NOCLIP);
            rc.top += g_LineHeight + g_LineHeight / 2;
            sprintf(text, "Polys: %i", polys);
            DrawText(hdc, text, -1, &rc, DT_SINGLELINE | DT_NOCLIP);
        }
        break;
    case LAYER_MATERIALS:
        rc.top += 5;
        rc.left += 5;
        sprintf(text, "Object: %s", m->name);
        DrawText(hdc, text, -1, &rc, DT_SINGLELINE | DT_NOCLIP);
        rc.top += g_LineHeight + g_LineHeight / 2;
        sprintf(text, "Materials: %i", m->nmats);
        DrawText(hdc, text, -1, &rc, DT_SINGLELINE | DT_NOCLIP);
        rc.left += g_Indent;
        for (i = 0; i < m->nmats; i++) {
            rc.top += g_LineHeight;
            sprintf(text, "%s", m->mats[i].name);
            DrawText(hdc, text, -1, &rc, DT_SINGLELINE | DT_NOCLIP);
        }
        rc.left -= g_Indent;
        break;
    case LAYER_PARTS:
        rc.top += 5;
        rc.left += 5;
        sprintf(text, "Object: %s", m->name);
        DrawText(hdc, text, -1, &rc, DT_SINGLELINE | DT_NOCLIP);
        rc.top += g_LineHeight + g_LineHeight / 2;
        sprintf(text, "Num Bound: %i", m->nparts);
        DrawText(hdc, text, -1, &rc, DT_SINGLELINE | DT_NOCLIP);
        rc.left += g_Indent;
        for (i = 0; i < m->nparts; i++) {
            rc.top += g_LineHeight;
            sprintf(text, "%s", m->parts[i].name);
            DrawText(hdc, text, -1, &rc, DT_SINGLELINE | DT_NOCLIP);
        }
        rc.left -= g_Indent;
        break;
    }
    SelectObject(hdc, old);
}

// 0x411c40: the window of the center point.
LRESULT CALLBACK CenterInfoWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char text[80];
    PAINTSTRUCT ps;
    RECT rc;
    HDC hdc;
    HGDIOBJ old;

    switch (msg) {
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    case WM_CREATE:
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
        break;
    case WM_PAINT:
        hdc = BeginPaint(hwnd, &ps);
        old = SelectObject(hdc, GetStockObject(ANSI_VAR_FONT));
        SetBkMode(hdc, TRANSPARENT);
        GetClientRect(hwnd, &rc);
        sprintf(text, "X:%.4f\nY:%.4f\nZ:%.4f", g_Center[0], g_Center[1], g_Center[2]);
        DrawText(hdc, text, -1, &rc, DT_NOCLIP);
        SelectObject(hdc, old);
        EndPaint(hwnd, &ps);
        return 0;
    case WM_COMMAND:
        return 0;
    case WM_LBUTTONDOWN:
        if (!g_PickA)
            SendMessage(g_hFrameWnd, WM_COMMAND, ID_CENTER_PICK, 0);
        return 0;
    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// 0x411dc0: the window of the items of the current layer.
LRESULT CALLBACK ItemInfoWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;
    HDC hdc;

    switch (msg) {
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    case WM_CREATE:
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
        break;
    case WM_PAINT:
        hdc = BeginPaint(hwnd, &ps);
        PaintItemInfo(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    case WM_COMMAND:
        return 0;
    case WM_LBUTTONDOWN:
        if (!g_PickA && !g_PickB)
            SendMessage(g_hFrameWnd, WM_COMMAND, ID_ITEM_PICK, 0);
        return 0;
    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// 0x413970
HWND CreateCenterInfo(int left, int top, int right, int bottom)
{
    RECT rc;
    WNDCLASSEX wc;

    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = CenterInfoWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = g_hInstance;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(LTGRAY_BRUSH);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = "CenterInfoWindow";
    wc.hIconSm = NULL;
    RegisterClassEx(&wc);
    GetClientRect(g_hFrameWnd, &rc);
    return CreateWindowEx(WS_EX_CLIENTEDGE, "CenterInfoWindow", NULL, WS_CHILD | WS_VISIBLE, left, top,
        right - left + 1, bottom - top + 1, g_hFrameWnd, NULL, g_hInstance, NULL);
}

// 0x413a30
HWND CreateItemInfo(int left, int top, int right, int bottom)
{
    WNDCLASSEX wc;
    HWND hwnd;

    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = ItemInfoWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = g_hInstance;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(LTGRAY_BRUSH);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = "ItemInfoWindow";
    wc.hIconSm = NULL;
    RegisterClassEx(&wc);
    hwnd = CreateWindowEx(WS_EX_CLIENTEDGE, "ItemInfoWindow", NULL, WS_CHILD | WS_VISIBLE, left, top,
        right - left + 1, bottom - top + 1, g_hFrameWnd, NULL, g_hInstance, NULL);
    SendMessage(hwnd, WM_SETFONT, (WPARAM)GetStockObject(ANSI_VAR_FONT), 0);
    return hwnd;
}

// 0x413b00: the window of the plane views (the page).
LRESULT CALLBACK PageWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    RECT rc;
    PAINTSTRUCT ps;
    HDC hdc;

    switch (msg) {
    case WM_CREATE:
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_PAINT:
        hdc = BeginPaint(hwnd, &ps);
        GetClientRect(hwnd, &rc);
        DrawPage(rc, hdc, &g_Models[g_CurModel], g_ViewMode);
        DrawPageOverlay(hdc);
        if (g_InsertMode) {
            rc.top += 10;
            rc.right -= 10;
            DrawText(hdc, "Insert Mode", -1, &rc, DT_RIGHT | DT_SINGLELINE | DT_NOCLIP);
        }
        EndPaint(hwnd, &ps);
        if (g_RenderMode)
            return RenderPaint(hwnd, WM_PAINT, wParam, lParam);
        break;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 199:
        case 201:
        case 202:
        case 210:
        case 40013:
        case 40019:
        case 40020:
        case 40022:
        case 40023:
        case 40024:
        case 40025:
        case 40026:
        case 40027:
        case 40028:
        case 40050:
        case 40053:
        case 40054:
        case 40055:
        case 40059:
        case 40066:
        case 40067:
        case 40075:
        case 40076:
        case 40077:
        case 40078:
        case 40081:
        case 40086:
        case 40087:
        case 40088:
            SendMessage(g_hFrameWnd, WM_COMMAND, wParam, lParam);
            break;
        }
        break;
    default:
        if (msg > 0x1ff && msg <= 0x209) {
            PageMouse(hwnd, msg, wParam, lParam);
            return 0;
        }
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// 0x413d40
HWND CreatePage(int left, int top, int right, int bottom)
{
    RECT rc;
    WNDCLASSEX wc;

    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = PageWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = g_hInstance;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = "PageWindow";
    wc.hIconSm = NULL;
    RegisterClassEx(&wc);
    GetClientRect(g_hFrameWnd, &rc);
    return CreateWindowEx(WS_EX_CLIENTEDGE, "PageWindow", NULL, WS_CHILD | WS_VISIBLE, left, top,
        right - left + 1, bottom - top + 1, g_hFrameWnd, NULL, g_hInstance, NULL);
}
