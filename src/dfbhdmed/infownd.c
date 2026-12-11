/*
 * infownd.c: the small windows of the main window: the center position
 * ("CenterInfoWindow"), the item information ("ItemInfoWindow") and the
 * page ("PageWindow"), and the selection. dfbhdmed.exe 0x41d0c0..0x41fe2a.
 *
 * Its strings follow those of the file dialogs ("CHAR_TILE" .. "DF_CENTER_POS"
 * at 0x4a8ae0..0x4a8c70). The functions 0x41d100 (the item information) and
 * 0x41e510 (the mouse of the page) are not written yet.
 */
#include <windows.h>
#include <stdio.h>
#include "e05med.h"

#define DOC ((char *)med_425ae0())
#define DOCHWND(off) (*(HWND *)(DOC + (off)))

#define MISSION_SIZE 0x1951ec8

extern int g_849833c;                   // 0x849833c: the current mission
extern char g_38a25a0[];                // 0x38a25a0: the missions (MISSION_SIZE each)
extern char g_5fe7e0[];                 // 0x5fe7e0
extern char g_6b46340[];                // 0x6b46340
extern int g_8498310;                   // 0x8498310: the center x (1/256)
extern int g_8498314;                   // 0x8498314: the center y (1/256)
extern int g_8498344;                   // 0x8498344
extern void (*g_8498220)(HINSTANCE inst, HWND hwnd, int a, int w, int h,
	int b, int c, int bits, int d);      // 0x8498220

void med_417100(void *mission);         // 0x417100
void med_4439a0(int a);                 // 0x4439a0
void med_41e510(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam); // 0x41e510 (not written)
void med_41d100(HWND hwnd, HDC hdc);    // 0x41d100 (not written)

extern char g_5fe7e0[];                // 0x5fe7e0
extern char g_6b46340[];                // 0x6b46340

void med_4196f0(void *obj, int a, int x, int y, int z, int b); // 0x4196f0

int g_selType;                          // 0x8c09838
int g_selCount;                         // 0x8c09820
int g_selX;                             // 0x8c09858
int g_selY;                             // 0x8c0985c
int g_selZ;                             // 0x8c09860

LRESULT CALLBACK CenterInfoProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK ItemInfoProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK PageProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

// 0x41d0c0
void ClearSelection(void)
{
	if (g_selType || g_selCount) {
		g_selType = 0;
		g_selCount = 0;
		InvalidateRect(DOCHWND(0x58), NULL, TRUE);
	}
}

// 0x41e460
void DrawSelection(void)
{
	if (!g_selType && !g_selCount)
		return;
	switch (g_selType) {
	case 9:
		med_4196f0(g_38a25a0 + g_849833c * MISSION_SIZE, 1, g_selX, g_selY, g_selZ, 1);
		break;
	case 11:
		med_4196f0(g_5fe7e0, 1, g_selX, g_selY, g_selZ, 1);
		break;
	case 17:
		med_4196f0(g_6b46340, 1, g_selX, g_selY, g_selZ, 1);
		break;
	}
}

// 0x41f700
HWND CreateCenterInfoWindow(RECT rc)
{
	WNDCLASSEX wc;
	RECT client;

	wc.cbSize = sizeof(WNDCLASSEX);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = CenterInfoProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = *(HINSTANCE *)(DOC + 0x18);
	wc.hIcon = NULL;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = GetStockObject(LTGRAY_BRUSH);
	wc.lpszMenuName = NULL;
	wc.lpszClassName = "CenterInfoWindow";
	wc.hIconSm = NULL;
	RegisterClassEx(&wc);
	GetClientRect(DOCHWND(0x20), &client);
	return CreateWindowEx(WS_EX_CLIENTEDGE, "CenterInfoWindow", NULL,
		WS_CHILD | WS_VISIBLE, rc.left, rc.top,
		rc.right - rc.left + 1, rc.bottom - rc.top + 1,
		DOCHWND(0x20), NULL, *(HINSTANCE *)(DOC + 0x18), NULL);
}

// 0x41f7d0
HWND CreateItemInfoWindow(RECT rc)
{
	WNDCLASSEX wc;

	wc.cbSize = sizeof(WNDCLASSEX);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = ItemInfoProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = *(HINSTANCE *)(DOC + 0x18);
	wc.hIcon = NULL;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = GetStockObject(LTGRAY_BRUSH);
	wc.lpszMenuName = NULL;
	wc.lpszClassName = "ItemInfoWindow";
	wc.hIconSm = NULL;
	RegisterClassEx(&wc);
	return CreateWindowEx(WS_EX_CLIENTEDGE, "ItemInfoWindow", NULL,
		WS_CHILD | WS_VISIBLE, rc.left, rc.top,
		rc.right - rc.left + 1, rc.bottom - rc.top + 1,
		DOCHWND(0x20), NULL, *(HINSTANCE *)(DOC + 0x18), NULL);
}

// 0x41f890
// near: register choice only (retail: ecx = rc.left, edx = rc.bottom, eax =
// rc.right; ours other registers). Tried: the order of w and h, +1 in w and h,
// rc changed in place.
HWND CreatePageWindow(RECT rc)
{
	WNDCLASSEX wc;
	HWND hwnd;
	int w, h;

	wc.cbSize = sizeof(WNDCLASSEX);
	wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
	wc.lpfnWndProc = PageProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = *(HINSTANCE *)(DOC + 0x18);
	wc.hIcon = NULL;
	wc.hCursor = LoadCursor(NULL, IDC_CROSS);
	wc.hbrBackground = GetStockObject(BLACK_BRUSH);
	wc.lpszMenuName = NULL;
	wc.lpszClassName = "PageWindow";
	wc.hIconSm = NULL;
	RegisterClassEx(&wc);
	h = rc.bottom - rc.top;
	w = rc.right - rc.left;
	hwnd = CreateWindowEx(WS_EX_CLIENTEDGE, "PageWindow", NULL,
		WS_CHILD | WS_VISIBLE, rc.left, rc.top, w + 1, h + 1,
		DOCHWND(0x20), NULL, *(HINSTANCE *)(DOC + 0x18), NULL);
	g_8498220(*(HINSTANCE *)(DOC + 0x18), hwnd, 0, w + 1, h + 1, 1, 1, 32, 0);
	med_4439a0(0);
	return hwnd;
}

// 0x41f980
LRESULT CALLBACK CenterInfoProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	PAINTSTRUCT ps;
	RECT rc;
	char text[80];
	HDC hdc;

	switch (msg) {
	case WM_CREATE:
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	case WM_PAINT:
		hdc = BeginPaint(hwnd, &ps);
		GetClientRect(hwnd, &rc);
		rc.left += 5;
		rc.top += 5;
		sprintf(text, med_444c60("Center Info", "DF_CENTER_POS"),
			g_8498310 * (1.0 / 256), g_8498314 * (1.0 / 256));
		DrawText(hdc, text, -1, &rc, DT_SINGLELINE | DT_NOCLIP);
		EndPaint(hwnd, &ps);
		return 0;
	case WM_COMMAND:
		return 0;
	case WM_MOUSEMOVE:
		return 0;
	case WM_LBUTTONDOWN:
		if (!g_selCount)
			SendMessage(DOCHWND(0x20), WM_COMMAND, 0x73, 0);
		return 0;
	case WM_LBUTTONUP:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONUP:
	case WM_MBUTTONDOWN:
	case WM_MBUTTONUP:
		return 0;
	}
	return DefWindowProc(hwnd, msg, wParam, lParam);
}

// 0x41fb10
LRESULT CALLBACK ItemInfoProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	PAINTSTRUCT ps;

	switch (msg) {
	case WM_CREATE:
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	case WM_PAINT:
		med_41d100(hwnd, BeginPaint(hwnd, &ps));
		EndPaint(hwnd, &ps);
		return 0;
	case WM_COMMAND:
		return 0;
	case WM_MOUSEMOVE:
		return 0;
	case WM_LBUTTONDOWN:
		if (!g_selCount && !g_selType)
			SendMessage(DOCHWND(0x20), WM_COMMAND, 0xaa, 0);
		return 0;
	case WM_LBUTTONUP:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONUP:
	case WM_MBUTTONDOWN:
	case WM_MBUTTONUP:
		return 0;
	}
	return DefWindowProc(hwnd, msg, wParam, lParam);
}

// 0x41fc10
LRESULT CALLBACK PageProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	PAINTSTRUCT ps;
	RECT rc;

	switch (msg) {
	case WM_CREATE:
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	case WM_PAINT:
		BeginPaint(hwnd, &ps);
		GetClientRect(hwnd, &rc);
		if (*(int *)(DOC + 0x75417c)) {
			med_417100(g_38a25a0 + g_849833c * MISSION_SIZE);
			DrawSelection();
		}
		EndPaint(hwnd, &ps);
		return 0;
	case WM_COMMAND:
		switch (wParam) {
		case 0x6b: case 0x7d: case 0x89:
		case 0xa0: case 0xa1: case 0xa2: case 0xa3: case 0xaa:
		case 0xb8: case 0xba: case 0xbb: case 0xbc:
		case 0xda: case 0xdb: case 0xe2:
		case 0xec: case 0xed: case 0xee: case 0xef: case 0xf2:
		case 0x9c41: case 0x9c48: case 0x9c4a: case 0x9c4d:
		case 0x9c53: case 0x9c58:
			SendMessage(DOCHWND(0x20), WM_COMMAND, wParam, lParam);
			break;
		}
		return 0;
	}
	if (msg > 0x1ff && msg <= 0x209) {
		med_41e510(hwnd, msg, wParam, lParam);
		return 0;
	}
	return DefWindowProc(hwnd, msg, wParam, lParam);
}

// 0x41fe10
int med_41fe10(void)
{
	return 1;
}

// 0x41fe20
void med_41fe20(void)
{
	g_8498344 = 0;
}
