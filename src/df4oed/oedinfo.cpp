// oedinfo.cpp -- the object editor: the small information windows (the
// center point and the items of the current layer).
// Reconstructed for dfsrc from df4oed.exe (0x411730..). The name of the
// file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <windows.h>
#include "oed.h"
#include "vecmath.h"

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

extern float g_ViewYaw;                         // 0x14d57bc (oedcad.cpp)
extern float g_ViewPitch;                       // 0x14d57c0 (oedcad.cpp)
extern float g_Render14d57c4;                   // 0x14d57c4 (oedcad.cpp)
extern float g_Render14d57c8;                   // 0x14d57c8 (oedcad.cpp)
extern float g_ViewZoom;                        // 0x14d57cc (oedcad.cpp)
extern int g_LightStyle;                        // 0x14d5804 (oedcad.cpp)
extern float g_Render14d57b4;                   // 0x14d57b4 (oedmain.cpp)
extern float g_Render14d57b8;                   // 0x14d57b8 (oedmain.cpp)
extern int g_LightVec[3];                       // 0x14d57dc (oedmain.cpp), a PLACE with the next three
extern int g_LightYaw;                          // 0x14d57e8 (oedmain.cpp)
extern int g_LightPitch;                        // 0x14d57ec (oedmain.cpp)
extern int g_10fe1e8;                           // 0x10fe1e8 (oedstart.cpp)
extern HMENU g_hViewMenu;                       // 0x10fe310 (oedstart.cpp)
extern HMENU g_hRenderMenu;                     // 0x10fe314 (oedstart.cpp)
extern HWND g_hCenterInfo;                      // 0x10fe2f8 (oedstart.cpp)
BOOL ScreenToWorld(int sx, int sy, float *px, float *py, float *pz); // 0x40d020 (oedcad.cpp)
void DrawCoords(HWND hwnd, HDC hdc, int x, int y);                 // 0x40e770 (oedcad.cpp)
extern "C" void PlaceMatrix(MATRIX *m, PLACE *p);                  // 0x41f510 (fixmath.cpp)
extern "C" void MatrixColumn0(MATRIX *m, VECTOR *v);               // 0x41f150 (fixmath.cpp)
extern "C" void MatrixColumn2(MATRIX *m, VECTOR *v);               // 0x41f180 (fixmath.cpp)
extern "C" void MatrixColumn1(MATRIX *m, VECTOR *v);               // 0x41f1b0 (fixmath.cpp)

int g_PickA;                                    // 0x4de538, the drag of the mouse (1..4)
int g_MouseX;                                   // 0x4de53c
int g_MouseY;                                   // 0x4de540
int g_ZoomX;                                    // 0x4de544, the x where the zoom starts
float g_ZoomStart;                              // 0x4de54c, the zoom there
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

// The redraw test of PageMouse: no other mouse move waits in the queue.
#define NO_MOVE_QUEUED() (!(GetQueueStatus(QS_MOUSEMOVE) & (QS_MOUSEMOVE << 16)))

#pragma function(sin, cos)

// The retail code keeps the floats of PageMouse in memory (/Op).
#pragma optimize("p", on)

// 0x412970: the mouse in the view: shift with the left button moves the
// center point, shift with the right button zooms, control with the right
// button turns the view (or the light of the rendered view), the middle
// button sets the center point and the right button opens the menu.
void PageMouse(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    MATRIX mat;
    VECTOR v;
    POINT pt;
    HMENU menu;
    HDC hdc;
    float px, py, pz;
    float zoom;
    int ox, oy, redraw;

    if (msg == WM_LBUTTONDOWN) {
        if ((wParam & MK_SHIFT) && !g_PickA) {
            SetCapture(hwnd);
            g_PickA = 3;
            g_MouseX = LOWORD(lParam);
            g_MouseY = HIWORD(lParam);
        }
    } else if (msg == WM_LBUTTONDBLCLK) {
        SendMessage(g_hViewWnd, WM_LBUTTONDOWN, wParam, lParam);
    } else if (msg == WM_MBUTTONDOWN) {
        if (!g_PickA && !(wParam & (MK_SHIFT | MK_CONTROL))
            && ScreenToWorld(LOWORD(lParam), HIWORD(lParam), &px, &py, &pz)) {
            g_Center[0] = px;
            g_Center[1] = py;
            g_Center[2] = pz;
            InvalidateRect(g_hCenterInfo, NULL, TRUE);
            InvalidateRect(hwnd, NULL, TRUE);
        }
    } else if (msg == WM_RBUTTONDOWN) {
        if (wParam & MK_SHIFT) {
            if (!g_PickA) {
                SetCapture(hwnd);
                g_PickA = 2;
                g_MouseX = LOWORD(lParam);
                g_ZoomX = LOWORD(lParam) | 1;
                g_ZoomStart = g_ViewZoom;
            }
        } else if (wParam & MK_CONTROL) {
            if (!g_PickA && (g_ViewMode == 4 || g_RenderMode)) {
                SetCapture(hwnd);
                g_PickA = 1;
                g_MouseX = LOWORD(lParam);
                g_MouseY = HIWORD(lParam);
            }
        } else if (!g_PickB) {
            pt.x = LOWORD(lParam);
            pt.y = HIWORD(lParam);
            ClientToScreen(hwnd, &pt);
            menu = g_RenderMode ? g_hRenderMenu : g_hViewMenu;
            if (menu)
                TrackPopupMenu(menu, 0, pt.x, pt.y, 0, hwnd, NULL);
        } else {
            ClearPick();
        }
    } else if (msg == WM_MOUSEMOVE) {
        if (g_PickA == 1) {
            // turn
            redraw = NO_MOVE_QUEUED();
            ox = g_MouseX;
            oy = g_MouseY;
            g_MouseX = LOWORD(lParam);
            g_MouseY = HIWORD(lParam);
            if (g_RenderMode && g_10fe1e8) {
                switch (g_LightStyle) {
                case 0:
                    g_ViewYaw += (float)((g_MouseX - ox) * 0.01);
                    g_ViewPitch -= (float)((g_MouseY - oy) * 0.01);
                    break;
                case 1:
                    g_Render14d57b4 -= (float)((g_MouseX - ox) * 0.01);
                    g_Render14d57b8 += (float)((g_MouseY - oy) * 0.01);
                    break;
                case 2:
                    g_Render14d57c4 += (float)((g_MouseX - ox) * 0.01);
                    g_Render14d57c8 -= (float)((g_MouseY - oy) * 0.01);
                    break;
                case 3:
                    g_LightYaw += (ox - g_MouseX) << 22;
                    g_LightPitch += (oy - g_MouseY) << 22;
                    break;
                }
            } else {
                g_ViewYaw += (float)((g_MouseX - ox) * 0.01);
                g_ViewPitch -= (float)((g_MouseY - oy) * 0.01);
            }
            if (redraw) {
                InvalidateRect(g_hCenterInfo, NULL, TRUE);
                InvalidateRect(g_hViewWnd, NULL, !g_RenderMode);
            }
        } else if (g_PickA == 2) {
            // zoom
            redraw = NO_MOVE_QUEUED();
            ox = g_MouseX;
            g_MouseX = LOWORD(lParam);
            if (g_LightStyle == 3) {
                PlaceMatrix(&mat, (PLACE *)g_LightVec);
                MatrixColumn0(&mat, &v);
                g_LightVec[0] += FixedMul(v.x, (g_MouseX - ox) << 10);
                g_LightVec[1] += FixedMul(v.y, (g_MouseX - ox) << 10);
                g_LightVec[2] += FixedMul(v.z, (g_MouseX - ox) << 10);
            } else if (g_MouseX >= 2 && g_MouseX <= 0x400) {
                zoom = (float)g_MouseX / (float)g_ZoomX * g_ZoomStart;
                if (zoom >= 0.1)
                    g_ViewZoom = zoom;
            }
            if (redraw) {
                InvalidateRect(g_hViewWnd, NULL, !g_RenderMode);
                InvalidateRect(g_hCenterInfo, NULL, TRUE);
            }
        } else if (g_PickA == 3) {
            // move the center point in the plane of the view
            redraw = NO_MOVE_QUEUED();
            ox = g_MouseX;
            oy = g_MouseY;
            g_MouseX = LOWORD(lParam);
            g_MouseY = HIWORD(lParam);
            if (g_RenderMode && g_10fe1e8) {
                if (g_LightStyle == 3) {
                    PlaceMatrix(&mat, (PLACE *)g_LightVec);
                    MatrixColumn1(&mat, &v);
                    g_LightVec[0] -= FixedMul(v.x, (g_MouseX - ox) << 10);
                    g_LightVec[1] -= FixedMul(v.y, (g_MouseX - ox) << 10);
                    g_LightVec[2] -= FixedMul(v.z, (g_MouseX - ox) << 10);
                    MatrixColumn2(&mat, &v);
                    g_LightVec[0] -= FixedMul(v.x, (g_MouseY - oy) << 10);
                    g_LightVec[1] -= FixedMul(v.y, (g_MouseY - oy) << 10);
                    g_LightVec[2] -= FixedMul(v.z, (g_MouseY - oy) << 10);
                } else {
                    g_Center[0] += (float)(-(sin(g_ViewPitch) * cos(g_ViewYaw)) * ((g_MouseY - oy) * 0.2 / g_ViewZoom)
                                           + sin(g_ViewYaw) * ((g_MouseX - ox) * 0.2 / g_ViewZoom));
                    g_Center[1] -= (float)(-(sin(g_ViewPitch) * sin(g_ViewYaw)) * ((g_MouseY - oy) * 0.2 / g_ViewZoom)
                                           + cos(g_ViewYaw) * ((ox - g_MouseX) * 0.2 / g_ViewZoom));
                    g_Center[2] += (float)(cos(g_ViewPitch) * ((g_MouseY - oy) * 0.2 / g_ViewZoom));
                }
            } else {
                switch (g_ViewMode) {
                case 0:
                    g_Center[0] += (float)((ox - g_MouseX) * 0.2 / g_ViewZoom);
                    g_Center[1] += (float)((g_MouseY - oy) * 0.2 / g_ViewZoom);
                    break;
                case 1:
                    g_Center[0] += (float)((ox - g_MouseX) * 0.2 / g_ViewZoom);
                    g_Center[2] += (float)((g_MouseY - oy) * 0.2 / g_ViewZoom);
                    break;
                case 2:
                    g_Center[1] += (float)((ox - g_MouseX) * 0.2 / g_ViewZoom);
                    g_Center[2] += (float)((g_MouseY - oy) * 0.2 / g_ViewZoom);
                    break;
                case 4:
                    g_Center[0] += (float)(-(sin(g_ViewPitch) * cos(g_ViewYaw)) * ((g_MouseY - oy) * 0.2 / g_ViewZoom)
                                           + sin(g_ViewYaw) * ((g_MouseX - ox) * 0.2 / g_ViewZoom));
                    g_Center[1] += (float)(-(sin(g_ViewPitch) * sin(g_ViewYaw)) * ((g_MouseY - oy) * 0.2 / g_ViewZoom)
                                           + cos(g_ViewYaw) * ((ox - g_MouseX) * 0.2 / g_ViewZoom));
                    g_Center[2] += (float)(cos(g_ViewPitch) * ((g_MouseY - oy) * 0.2 / g_ViewZoom));
                    break;
                }
            }
            if (redraw) {
                InvalidateRect(g_hViewWnd, NULL, !g_RenderMode);
                InvalidateRect(g_hCenterInfo, NULL, TRUE);
            }
        } else if (g_PickA == 4) {
            // move the center point along the axis of the view
            redraw = NO_MOVE_QUEUED();
            oy = g_MouseY;
            ox = g_MouseX;
            g_MouseY = HIWORD(lParam);
            g_MouseX = LOWORD(lParam);
            if (g_RenderMode && g_10fe1e8) {
                g_Center[2] -= (float)(-(sin(g_ViewPitch) * cos(g_ViewYaw)) * ((g_MouseY - oy) * 0.2 / g_ViewZoom)
                                       + sin(g_ViewYaw) * ((g_MouseX - ox) * 0.2 / g_ViewZoom));
                g_Center[1] -= (float)(-(sin(g_ViewPitch) * sin(g_ViewYaw)) * ((g_MouseY - oy) * 0.2 / g_ViewZoom)
                                       + cos(g_ViewYaw) * ((ox - g_MouseX) * 0.2 / g_ViewZoom));
                g_Center[0] += (float)(cos(g_ViewPitch) * ((g_MouseY - oy) * 0.2 / g_ViewZoom));
            } else if (g_ViewMode == 4) {
                g_Center[2] += (float)(-(sin(g_ViewPitch) * cos(g_ViewYaw)) * ((g_MouseY - oy) * 0.2 / g_ViewZoom)
                                       + sin(g_ViewYaw) * ((g_MouseX - ox) * 0.2 / g_ViewZoom));
                g_Center[1] += (float)(-(sin(g_ViewPitch) * sin(g_ViewYaw)) * ((g_MouseY - oy) * 0.2 / g_ViewZoom)
                                       + cos(g_ViewYaw) * ((ox - g_MouseX) * 0.2 / g_ViewZoom));
                g_Center[0] += (float)(cos(g_ViewPitch) * ((g_MouseY - oy) * 0.2 / g_ViewZoom));
            }
            if (redraw) {
                InvalidateRect(g_hViewWnd, NULL, !g_RenderMode);
                InvalidateRect(g_hCenterInfo, NULL, TRUE);
            }
        } else if (!g_PickB && !g_PickA) {
            hdc = GetDC(hwnd);
            DrawCoords(hwnd, hdc, LOWORD(lParam), HIWORD(lParam));
            ReleaseDC(hwnd, hdc);
        }
    } else if (msg == WM_LBUTTONUP || msg == WM_RBUTTONUP || msg == WM_MBUTTONUP) {
        if (g_PickA) {
            g_PickA = 0;
            if (!g_RenderMode)
                InvalidateRect(hwnd, NULL, TRUE);
            ReleaseCapture();
        }
    }
}

#pragma optimize("", on)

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
