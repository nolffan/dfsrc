/*
 * infownd.c: the small windows of the main window: the center position
 * ("CenterInfoWindow"), the item information ("ItemInfoWindow") and the
 * page ("PageWindow"), and the selection. dfbhdmed.exe 0x41d0c0..0x41fe2a.
 *
 * Its strings follow those of the file dialogs ("CHAR_TILE" .. "DF_CENTER_POS"
 * at 0x4a8ae0..0x4a8c70).
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <commctrl.h>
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
void DrawItemInfo(HWND hwnd, HDC hdc);  // 0x41d100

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

/* the mission, as DrawItemInfo uses it */
typedef struct INFITEM {
	int sub;                    /* 0x00: the kind (for a tile item, 0x65: the tile) */
	int ssn;                    /* 0x04 */
	int type;                   /* 0x08: 0x65 = a ruler or a tile */
	int x, y, z;                /* 0x0c: 16.16 */
	int heading;                /* 0x18 */
	char pad1c[0x44 - 0x1c];
	int group;                  /* 0x44 */
	int waypoint[2];            /* 0x48 */
	char pad50[0xcb - 0x50];
	char blinkA;                /* 0xcb */
	char blinkB;                /* 0xcc */
	char padcd[0xd8 - 0xcd];
	int def;                    /* 0xd8: the index of the definition */
	char paddc[0xe0 - 0xdc];
	int layer;                  /* 0xe0 */
	char pade4[0x128 - 0xe4];
	int length;                 /* 0x128: the length of a ruler (16.16) */
	char pad12c[0x17c - 0x12c];
} INFITEM;                      /* 0x17c */

typedef struct INFGROUP {
	char name[0x110];
} INFGROUP;

typedef struct INFLAYER {
	char name[0x104];
} INFLAYER;

#define INF_NITEMS ((0x18b0500 - 0x15c1380) / 0x17c)

typedef struct INFMISSION {
	char pad0[0x15c1380];
	INFITEM items[INF_NITEMS];  /* 0x15c1380 */
	int nsel;                   /* 0x18b0500 */
	int sel[(0x18e8984 - 0x18b0504) / 4]; /* 0x18b0504 */
	INFGROUP groups[(0x1944e8c - 0x18e8984) / 0x110]; /* 0x18e8984 */
	INFLAYER layers[(0x1951ec8 - 0x1944e8c) / 0x104]; /* 0x1944e8c */
	char pad1951df8[0x1951ec8 - 0x1951df8];
} INFMISSION;                   /* MISSION_SIZE */

typedef struct INFBOX {
	char pad0[0x18];
	int x0, x1, y0, y1, z0, z1; /* 0x18 */
} INFBOX;

typedef struct INFMODEL {
	char pad0[0x84];
	INFBOX *box;                /* 0x84 */
} INFMODEL;

typedef struct INFDEF {
	char name[0x2c];            /* 0x00 */
	char name2[0x9c - 0x2c];    /* 0x2c */
	char model[4];              /* 0x9c: the model (an INFMODEL *) */
	char pada0[0x358 - 0xa0];
} INFDEF;                       /* 0x358 */

extern INFDEF *g_8c082c0;               // 0x8c082c0: the item definitions

#define MISSIONS ((INFMISSION *)g_38a25a0)
#define MTEXT(key) med_444c60("Med Selection", key)
#define LINEH (*(int *)(DOC + 0x80))
#define INDENT (*(int *)(DOC + 0x7c))
#define TILES (*(void **)(DOC + 0x76cb78 + g_849833c * 4))
#define DRAWBUF DrawText(hdc, buf, -1, &rc, DT_SINGLELINE | DT_NOCLIP)

void med_4257a0(HDC hdc, void *tiles, int n, int x, int y); // 0x4257a0: draws a tile
void med_42c120(char *name, HDC hdc, int x, int y);    // 0x42c120: draws the picture of an item
int med_423a70(int type);                               // 0x423a70: the definition of a type
int med_424f90(INFMISSION *m, int x, int y);            // 0x424f90: the height of the ground

// 0x41d100: the item information window: the page of the tab control.
// near: the multiplications by 0x358 (the definitions): retail uses
// "lea (,x,8); sub; shl 2; sub; shl 2; sub" (7x, 27x, 107x), ours four lea
// (3x, 13x, 53x, 107x); the same source in other contexts gives a third
// form (3x, 27x, 107x). Also the add of the z of the item after the call
// of 0x424f90 (retail loads it into ecx first). Tried: the order of the
// operands, a struct of chars only for the definition, /G5, /GB.
void DrawItemInfo(HWND hwnd, HDC hdc)
{
	int tab;
	int item;
	RECT rc;
	char *p;
	INFMISSION *m;
	char buf[128];
	TCITEM tci;
	char name[256];
	int i;
	int g;
	int az;
	int elev;
	int d;
	INFBOX *b;
	INFMODEL *model;

	tab = SendMessage(DOCHWND(0x7581a0), 0x132f, 0, 0);
	SendMessage(DOCHWND(0x7581a0), TCM_GETITEM, tab, (LPARAM)&tci);
	GetClientRect(DOCHWND(0x7581a0), &rc);
	if (tab != 2 && !MISSIONS[g_849833c].nsel) {
		rc.top += 3;
		rc.left += 3;
		DrawText(hdc, MTEXT("NO_ITEMS"), -1, &rc, DT_SINGLELINE | DT_NOCLIP);
		return;
	}
	m = &MISSIONS[g_849833c];
	item = m->sel[m->nsel - 1];
	if (tab == 1) {
		if (TILES && g_selType == 16)
			g_selType = 0;
		ShowWindow(DOCHWND(0x76cb80), SW_HIDE);
		ShowWindow(DOCHWND(0x76cb84), SW_HIDE);
		ShowWindow(DOCHWND(0x76cb88), SW_HIDE);
		ShowWindow(DOCHWND(0x76cb8c), SW_HIDE);
		ShowWindow(DOCHWND(0x76cb90), SW_HIDE);
		ShowWindow(DOCHWND(0x76cb94), SW_HIDE);
		ShowWindow(DOCHWND(0x76cb9c), SW_HIDE);
		ShowWindow(DOCHWND(0x76cb98), SW_HIDE);
		ShowWindow(DOCHWND(0x76cba0), SW_HIDE);
		ShowWindow(DOCHWND(0x76cba4 + g_849833c * 4), SW_HIDE);
		EnableWindow(DOCHWND(0x76cb80), FALSE);
		EnableWindow(DOCHWND(0x76cb84), FALSE);
		EnableWindow(DOCHWND(0x76cb88), FALSE);
		EnableWindow(DOCHWND(0x76cb8c), FALSE);
		EnableWindow(DOCHWND(0x76cb90), FALSE);
		EnableWindow(DOCHWND(0x76cb94), FALSE);
		EnableWindow(DOCHWND(0x76cb98), FALSE);
		EnableWindow(DOCHWND(0x76cb9c), FALSE);
		EnableWindow(DOCHWND(0x76cba0), FALSE);
		EnableWindow(DOCHWND(0x76cba4 + g_849833c * 4), FALSE);
		if (TILES && m->items[item].type == 0x65 && m->items[item].sub >= 3) {
			med_4257a0(hdc, TILES, m->items[item].sub - 3, rc.left + 1, rc.top);
			return;
		}
		strcpy(name, g_8c082c0[m->items[item].def].name2);
		if (name[0])
			med_42c120(name, hdc, rc.left + 1, rc.top);
	} else if (tab == 0) {
		if (TILES && g_selType == 16)
			g_selType = 0;
		ShowWindow(DOCHWND(0x76cb80), SW_HIDE);
		ShowWindow(DOCHWND(0x76cb84), SW_HIDE);
		ShowWindow(DOCHWND(0x76cb88), SW_HIDE);
		ShowWindow(DOCHWND(0x76cb8c), SW_HIDE);
		ShowWindow(DOCHWND(0x76cb90), SW_HIDE);
		ShowWindow(DOCHWND(0x76cb94), SW_HIDE);
		ShowWindow(DOCHWND(0x76cb9c), SW_HIDE);
		ShowWindow(DOCHWND(0x76cb98), SW_HIDE);
		ShowWindow(DOCHWND(0x76cba0), SW_HIDE);
		ShowWindow(DOCHWND(0x76cba4 + g_849833c * 4), SW_HIDE);
		EnableWindow(DOCHWND(0x76cb80), FALSE);
		EnableWindow(DOCHWND(0x76cb84), FALSE);
		EnableWindow(DOCHWND(0x76cb88), FALSE);
		EnableWindow(DOCHWND(0x76cb8c), FALSE);
		EnableWindow(DOCHWND(0x76cb90), FALSE);
		EnableWindow(DOCHWND(0x76cb94), FALSE);
		EnableWindow(DOCHWND(0x76cb98), FALSE);
		EnableWindow(DOCHWND(0x76cb9c), FALSE);
		EnableWindow(DOCHWND(0x76cba0), FALSE);
		EnableWindow(DOCHWND(0x76cba4 + g_849833c * 4), FALSE);
		rc.top += 3;
		rc.left += 3;
		sprintf(buf, MTEXT("SELECTED_NUM"), MISSIONS[g_849833c].nsel);
		DRAWBUF;
		rc.top += LINEH / 2 + LINEH;
		sprintf(buf, MTEXT("ITEM_NUM"), item);
		DRAWBUF;
		rc.top += LINEH;
		rc.left += INDENT;
		if (m->items[item].type == 0x65) {
			if (m->items[item].sub < 3) {
				sprintf(buf, MTEXT("NAME-S"), MTEXT("RULER"));
				DRAWBUF;
				rc.top += LINEH;
				sprintf(buf, MTEXT("LENGTH-D-D"), m->items[item].length >> 16,
					m->items[item].length & 0xffff);
				DRAWBUF;
			} else {
				sprintf(buf, MTEXT("NAME-S"), "Terrain Tile");
				DRAWBUF;
				rc.top += LINEH;
				sprintf(buf, "Index: %d", m->items[item].sub - 2);
				DRAWBUF;
			}
			return;
		}
		sprintf(buf, MTEXT("ITEM_NAME"), g_8c082c0[med_423a70(m->items[item].sub)].name);
		DRAWBUF;
		rc.top += LINEH;
		sprintf(buf, MTEXT("SSN#"), m->items[item].ssn);
		DRAWBUF;
		rc.top += LINEH;
		sprintf(buf, MTEXT("ITEM_TYPE"), m->items[item].type);
		DRAWBUF;
		rc.top += LINEH;
		sprintf(buf, MTEXT("HEADING"), m->items[item].heading);
		DRAWBUF;
		rc.top += LINEH;
		sprintf(buf, MTEXT("ITEM_WAYPOINT"), m->items[item].waypoint[0],
			m->items[item].waypoint[1]);
		DRAWBUF;
		rc.top += LINEH;
		sprintf(buf, MTEXT("ITEM_X_POS"), m->items[item].x >> 16, m->items[item].x & 0xffff);
		DRAWBUF;
		rc.top += LINEH;
		sprintf(buf, MTEXT("ITEM_Y_POS"), m->items[item].y >> 16, m->items[item].y & 0xffff);
		DRAWBUF;
		rc.top += LINEH;
		sprintf(buf, MTEXT("ITEM_Z_POS"), m->items[item].z >> 16, m->items[item].z & 0xffff);
		DRAWBUF;
		rc.left -= INDENT;
		rc.top += LINEH;
		az = m->items[item].z + med_424f90(m, m->items[item].x, m->items[item].y);
		sprintf(buf, MTEXT("AZ-D-5D"), az >> 16, az & 0xffff);
		DRAWBUF;
		rc.left += INDENT;
		rc.top += LINEH / 2 + LINEH;
		rc.left -= INDENT;
		DrawText(hdc, MTEXT("GROUP_COLON"), -1, &rc, DT_SINGLELINE | DT_NOCLIP);
		rc.top += LINEH;
		rc.left += INDENT;
		g = m->items[item].group;
		p = m->groups[g].name;
		if (strlen(p))
			sprintf(buf, "%i - %s", g, p);
		else if (g)
			sprintf(buf, MTEXT("LAYER_NUM"), g);
		else
			sprintf(buf, MTEXT("GROUP_NONE"));
		DRAWBUF;
		rc.top += LINEH;
		rc.left -= INDENT;
		sprintf(buf, "Blink Groups: A:%i  B:%i", m->items[item].blinkA, m->items[item].blinkB);
		DRAWBUF;
		rc.left += INDENT;
		rc.top += LINEH / 2 + LINEH;
		rc.left -= INDENT;
		DrawText(hdc, MTEXT("LAYER"), -1, &rc, DT_SINGLELINE | DT_NOCLIP);
		rc.top += LINEH;
		rc.left += INDENT;
		g = m->items[item].layer;
		p = m->layers[g].name;
		if (strlen(p))
			sprintf(buf, "%i - %s", g + 1, p);
		else
			sprintf(buf, MTEXT("LAYER_NUM"), g + 1);
		DRAWBUF;
		model = *(INFMODEL **)g_8c082c0[m->items[item].def].model;
		elev = med_424f90(m, m->items[item].x, m->items[item].y);
		if (model) {
			b = model->box;
			rc.top += LINEH / 2 + LINEH;
			rc.left -= INDENT;
			DrawText(hdc, MTEXT("DIMENSIONS"), -1, &rc, DT_SINGLELINE | DT_NOCLIP);
			rc.left += INDENT;
			rc.top += LINEH;
			d = b->x1 - b->x0;
			sprintf(buf, MTEXT("LEN-3F"), (float)d * (1.0f / 65536));
			DRAWBUF;
			rc.top += LINEH;
			d = b->y1 - b->y0;
			sprintf(buf, MTEXT("WTH-3F"), (float)d * (1.0f / 65536));
			DRAWBUF;
			rc.top += LINEH;
			d = b->z1 - b->z0;
			sprintf(buf, MTEXT("HGT-3F"), (float)d * (1.0f / 65536));
			DRAWBUF;
		}
		rc.top += LINEH / 2 + LINEH;
		rc.left -= INDENT;
		DrawText(hdc, MTEXT("MAP"), -1, &rc, DT_SINGLELINE | DT_NOCLIP);
		rc.top += LINEH;
		rc.left += INDENT;
		sprintf(buf, MTEXT("ELEV-D-D"), elev >> 16, elev & 0xffff);
		DRAWBUF;
	} else if (tab == 2) {
		if (TILES) {
			med_425ae0();
			med_425ae0();
			if (!g_selType)
				g_selType = 16;
			ShowWindow(DOCHWND(0x76cb80), SW_SHOW);
			ShowWindow(DOCHWND(0x76cb84), SW_SHOW);
			ShowWindow(DOCHWND(0x76cb88), SW_SHOW);
			ShowWindow(DOCHWND(0x76cb8c), SW_SHOW);
			ShowWindow(DOCHWND(0x76cb90), SW_SHOW);
			ShowWindow(DOCHWND(0x76cb9c), SW_SHOW);
			ShowWindow(DOCHWND(0x76cb98), SW_SHOW);
			ShowWindow(DOCHWND(0x76cba0), SW_SHOW);
			ShowWindow(DOCHWND(0x76cba4 + g_849833c * 4), SW_SHOW);
			EnableWindow(DOCHWND(0x76cb80), TRUE);
			EnableWindow(DOCHWND(0x76cb84), TRUE);
			EnableWindow(DOCHWND(0x76cb88), TRUE);
			EnableWindow(DOCHWND(0x76cb8c), TRUE);
			EnableWindow(DOCHWND(0x76cb90), TRUE);
			EnableWindow(DOCHWND(0x76cb9c), TRUE);
			EnableWindow(DOCHWND(0x76cb98), TRUE);
			EnableWindow(DOCHWND(0x76cba0), TRUE);
			EnableWindow(DOCHWND(0x76cba4 + g_849833c * 4), TRUE);
			InvalidateRect(DOCHWND(0x76cb80), NULL, TRUE);
			InvalidateRect(DOCHWND(0x76cb84), NULL, TRUE);
			InvalidateRect(DOCHWND(0x76cb88), NULL, TRUE);
			InvalidateRect(DOCHWND(0x76cb8c), NULL, TRUE);
			InvalidateRect(DOCHWND(0x76cb90), NULL, TRUE);
			InvalidateRect(DOCHWND(0x76cb9c), NULL, TRUE);
			InvalidateRect(DOCHWND(0x76cb98), NULL, TRUE);
			InvalidateRect(DOCHWND(0x76cba0), NULL, TRUE);
			InvalidateRect(DOCHWND(0x76cba4 + g_849833c * 4), NULL, FALSE);
			InvalidateRect(DOCHWND(0x76cb80), NULL, TRUE);
			InvalidateRect(DOCHWND(0x76cb80), NULL, FALSE);
			InvalidateRect(DOCHWND(0x76cb80), NULL, TRUE);
			InvalidateRect(DOCHWND(0x76cb80), NULL, FALSE);
			InvalidateRect(DOCHWND(0x76cb80), NULL, TRUE);
			SetFocus(DOCHWND(0x20));
			rc.top += 3;
			rc.left += 3;
			if (!MISSIONS[g_849833c].nsel) {
				DrawText(hdc, MTEXT("NO_TILES"), -1, &rc, DT_SINGLELINE | DT_NOCLIP);
				return;
			}
			sprintf(buf, MTEXT("SELECTED_NUM"), MISSIONS[g_849833c].nsel);
			DRAWBUF;
			return;
		}
		rc.top += 3;
		rc.left += 3;
		for (i = 0; i < m->nsel; i++) {
			if (m->items[item].type == 0x65) {
				if (m->items[item].sub < 3)
					sprintf(buf, "%s", MTEXT("RULER"));
				else
					sprintf(buf, "%s", MTEXT("CHAR_TILE"));
			} else
				sprintf(buf, "%s", g_8c082c0[m->items[m->sel[i]].def].name);
			DRAWBUF;
			rc.top += LINEH;
		}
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
HWND CreatePageWindow(RECT rc)
{
	WNDCLASSEX wc;
	HWND hwnd;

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
	hwnd = CreateWindowEx(WS_EX_CLIENTEDGE, "PageWindow", NULL,
		WS_CHILD | WS_VISIBLE, rc.left, rc.top,
		rc.right - rc.left + 1, rc.bottom - rc.top + 1,
		DOCHWND(0x20), NULL, *(HINSTANCE *)(DOC + 0x18), NULL);
	g_8498220(*(HINSTANCE *)(DOC + 0x18), hwnd, 0, rc.right - rc.left + 1,
		rc.bottom - rc.top + 1, 1, 1, 32, 0);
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
	case WM_PAINT:
		hdc = BeginPaint(hwnd, &ps);
		GetClientRect(hwnd, &rc);
		rc.top += 5;
		rc.left += 5;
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
	case WM_CREATE:
	case WM_LBUTTONUP:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONUP:
	case WM_MBUTTONDOWN:
	case WM_MBUTTONUP:
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProc(hwnd, msg, wParam, lParam);
}

// 0x41fb10
LRESULT CALLBACK ItemInfoProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	PAINTSTRUCT ps;

	switch (msg) {
	case WM_LBUTTONDOWN:
		if (!g_selCount && !g_selType)
			SendMessage(DOCHWND(0x20), WM_COMMAND, 0xaa, 0);
		return 0;
	case WM_PAINT:
		DrawItemInfo(hwnd, BeginPaint(hwnd, &ps));
		EndPaint(hwnd, &ps);
		return 0;
	case WM_COMMAND:
		return 0;
	case WM_CREATE:
	case WM_MOUSEMOVE:
	case WM_LBUTTONUP:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONUP:
	case WM_MBUTTONDOWN:
	case WM_MBUTTONUP:
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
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
	case WM_MOUSEMOVE:
	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_LBUTTONDBLCLK:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONUP:
	case WM_RBUTTONDBLCLK:
	case WM_MBUTTONDOWN:
	case WM_MBUTTONUP:
	case WM_MBUTTONDBLCLK:
		med_41e510(hwnd, msg, wParam, lParam);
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
