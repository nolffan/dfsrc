/*
 * toolbar.c: the tile toolbar (dialog 105, "Toolbar": an owner drawn list
 * of the tiles, 8 in a line). dfbhdmed.exe 0x421e70..0x422540.
 */
#include <windows.h>
#include <stdio.h>
#include "e05med.h"

#define DOC ((char *)GetMed())

#define IDD_TOOLBAR     105
#define IDC_TILELIST    1035

#define MISSION_SIZE 0x1951ec8

/* the toolbar of the editor state (at 0x76d0d4) */
typedef struct TOOLBAR {
	HWND parent;                /* +0 */
	HWND hwnd;                  /* +4 */
} TOOLBAR;

extern int g_849833c;                   // 0x849833c: the current mission
extern char g_38a25a0[];                // 0x38a25a0: the missions

void DrawTileImageEx(HDC hdc, void *tiles, int tile, int x, int y, int w, int h); // 0x425820: draws a tile
void DrawMap(void *mission);         // 0x417100
void DrawCurrentSelection(void);               // 0x41e460 (infownd.c)
void PageMouse(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam); // 0x41e510 (infownd.c)
void med_AddTile(void *doc, int tile);   // 0x42fbc0: selects a tile

BOOL CALLBACK ToolbarProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

// 0x421e70
void CreateToolbar(TOOLBAR *tb)
{
	TOOLBAR *t;
	int i;

	tb->parent = *(HWND *)(DOC + 0x20);
	tb->hwnd = CreateDialogParam(*(HINSTANCE *)(DOC + 0x18), MAKEINTRESOURCE(IDD_TOOLBAR),
		*(HWND *)(DOC + 0x20), ToolbarProc, 0);
	t = (TOOLBAR *)(DOC + 0x76d0d4);
	SendMessage(GetDlgItem(t->hwnd, IDC_TILELIST), LB_SETITEMHEIGHT, 0, 0x22);
	SendMessage(GetDlgItem(t->hwnd, IDC_TILELIST), LB_SETCOLUMNWIDTH, 0x22, 0);
	SendMessage(GetDlgItem(t->hwnd, IDC_TILELIST), LB_RESETCONTENT, 0, 0);
	for (i = 0; i < 8; i++)
		SendMessage(GetDlgItem(t->hwnd, IDC_TILELIST), LB_ADDSTRING, 0, i);
	ShowWindow(tb->hwnd, SW_HIDE);
	EnableWindow(tb->hwnd, FALSE);
}

// 0x421f50
int ShowToolbar(TOOLBAR *tb)
{
	EnableWindow(tb->hwnd, TRUE);
	ShowWindow(tb->hwnd, SW_SHOW);
	UpdateWindow(tb->hwnd);
	*(int *)(DOC + 0x76d0d0) = 1;
	InvalidateRect(*(HWND *)(DOC + 0x60), NULL, FALSE);
	return 1;
}

static __inline int DoHideToolbar(TOOLBAR *tb)
{
	ShowWindow(tb->hwnd, SW_HIDE);
	EnableWindow(tb->hwnd, FALSE);
	*(int *)(DOC + 0x76d0d0) = 0;
	InvalidateRect(*(HWND *)(DOC + 0x60), NULL, FALSE);
	return 1;
}

// 0x421fa0
int HideToolbar(TOOLBAR *tb)
{
	return DoHideToolbar(tb);
}

// 0x421ff0
// near: registers (retail: hdc in ebx, the constant 0 in ebp, DrawTextA in
// ebp in the CTRL loop; ours: hdc in ebp, 0 in ebx, and a second counter for
// "n - 1" in ebx). The locals in blocks give the frame of retail (pt and row
// share a slot). Tried: the order of the changes of rc, n++ in sprintf, the
// order of the declarations.
BOOL CALLBACK ToolbarProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
	RECT rc;
	PAINTSTRUCT ps;
	int sel;

	switch (msg) {
	case WM_DRAWITEM: {
		HDC hdc;
		int row, x, n;
		char text[256];

		if (LOWORD(wParam) != IDC_TILELIST)
			break;
		hdc = GetDC(GetDlgItem(hDlg, IDC_TILELIST));
		if (*(void **)(DOC + 0x76cb78 + g_849833c * 4)) {
			if (GetAsyncKeyState(VK_CONTROL)) {
				n = 1;
				for (row = 0; n < 65; row++) {
					SendMessage(GetDlgItem(hDlg, IDC_TILELIST), LB_GETITEMRECT, row, (LPARAM)&rc);
					for (x = 0; x < 0x108; x += 0x21) {
						DrawTileImageEx(hdc, *(void **)(DOC + 0x76cb78 + g_849833c * 4), n - 1,
							rc.left + x + 1, rc.top + 1, 32, 32);
						sprintf(text, "%d", n++);
						rc.left += x + 8;
						rc.top += 8;
						DrawText(hdc, text, -1, &rc, DT_SINGLELINE | DT_NOCLIP);
						rc.left -= x + 8;
						rc.top -= 8;
					}
				}
			} else {
				for (row = 0; row < 8; row++) {
					SendMessage(GetDlgItem(hDlg, IDC_TILELIST), LB_GETITEMRECT, row, (LPARAM)&rc);
					for (x = 0, n = row * 8; x < 0x108; x += 0x21, n++)
						DrawTileImageEx(hdc, *(void **)(DOC + 0x76cb78 + g_849833c * 4), n,
							rc.left + x, rc.top, 32, 32);
				}
			}
		}
		ReleaseDC(GetDlgItem(hDlg, IDC_TILELIST), hdc);
		return 0;
	}
	case WM_PAINT:
		BeginPaint(hDlg, &ps);
		DrawMap(g_38a25a0 + g_849833c * MISSION_SIZE);
		DrawCurrentSelection();
		EndPaint(hDlg, &ps);
		return 0;
	case WM_ACTIVATE:
		if (LOWORD(wParam) != WA_INACTIVE)
			break;
		SetActiveWindow(((TOOLBAR *)(DOC + 0x76d0d4))->hwnd);
		return 0;
	case WM_INITDIALOG:
		if (*(int *)(DOC + 0x7c) <= 8)
			break;
		GetWindowRect(hDlg, &rc);
		MoveWindow(hDlg, rc.left, rc.top, *(int *)(DOC + 0x7c) * 27 + 1,
			*(int *)(DOC + 0x7c) * 27 + 1, FALSE);
		return 0;
	case 0x200: case 0x201: case 0x202: case 0x203: case 0x204:
	case 0x205: case 0x206: case 0x207: case 0x208: case 0x209:
		PageMouse(hDlg, msg, wParam, lParam);
		return 0;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDCANCEL:
		case 8:
			DoHideToolbar((TOOLBAR *)(DOC + 0x76d0d4));
			return 0;
		case 0x6b: case 0x7d: case 0x89:
		case 0xa0: case 0xa1: case 0xa2: case 0xa3: case 0xaa:
		case 0xb8: case 0xba: case 0xbb: case 0xbc:
		case 0xda: case 0xdb: case 0xe2:
		case 0xec: case 0xed: case 0xee: case 0xef: case 0xf2:
		case 0x9c41: case 0x9c48: case 0x9c4a: case 0x9c4d: case 0x9c53:
			SendMessage(*(HWND *)(DOC + 0x20), WM_COMMAND, wParam, lParam);
			break;
		case IDC_TILELIST: {
			POINT pt;

			if (!*(void **)(DOC + 0x76cb78 + g_849833c * 4))
				break;
			sel = SendMessage(GetDlgItem(hDlg, IDC_TILELIST), LB_GETCURSEL, 0, 0);
			SendMessage(GetDlgItem(hDlg, IDC_TILELIST), LB_SETCURSEL, -1, 0);
			if (sel < 0)
				break;
			GetCursorPos(&pt);
			GetWindowRect(GetDlgItem(hDlg, IDC_TILELIST), &rc);
			med_AddTile(DOC, sel * 8 + (pt.x - rc.left - 1) / 33);
			SetFocus(*(HWND *)(DOC + 0x20));
			return 0;
		}
		}
		break;
	}
	return 0;
}

