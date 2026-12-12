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

#define DOC ((char *)GetMed())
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

void DrawMap(void *mission);         // 0x417100
void SetModelDetail(int a);                 // 0x4439a0
void PageMouse(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam); // 0x41e510
void DrawItemInfo(HWND hwnd, HDC hdc);  // 0x41d100

extern char g_5fe7e0[];                // 0x5fe7e0
extern char g_6b46340[];                // 0x6b46340

void DrawSelection(void *obj, int a, int x, int y, int z, int b); // 0x4196f0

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
	char pade4[0x108 - 0xe4];
	int tile;                   /* 0x108: the tile of a tile item */
	char pad10c[0x128 - 0x10c];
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
	char pad0[0x15c0820];
	int brush;                  /* 0x15c0820: the brush of the paint mode */
	char pad15c0824[0x15c0854 - 0x15c0824];
	int painted;                /* 0x15c0854 */
	char pad15c0858[0x15c1380 - 0x15c0858];
	INFITEM items[INF_NITEMS];  /* 0x15c1380 */
	int nsel;                   /* 0x18b0500 */
	int sel[(0x18e8984 - 0x18b0504) / 4]; /* 0x18b0504 */
	INFGROUP groups[1390];      /* 0x18e8984 */
	char pad1944e64[0x1944e8c - 0x1944e64];
	INFLAYER layers[205];       /* 0x1944e8c */
	char pad1951ec0[0x1951ec8 - 0x1951ec0];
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
#define MTEXT(key) textbin_Find("Med Selection", key)
#define LINEH (*(int *)(DOC + 0x80))
#define INDENT (*(int *)(DOC + 0x7c))
#define TILES (*(void **)(DOC + 0x76cb78 + g_849833c * 4))
#define DRAWBUF DrawText(hdc, buf, -1, &rc, DT_SINGLELINE | DT_NOCLIP)

void DrawTileImage(HDC hdc, void *tiles, int n, int x, int y); // 0x4257a0: draws a tile
void med_LoadButtonImage(char *name, HDC hdc, int x, int y);    // 0x42c120: draws the picture of an item
int FindObjDef(int type);                               // 0x423a70: the definition of a type
int GroundHeight(INFMISSION *m, int x, int y);            // 0x424f90: the height of the ground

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
			DrawTileImage(hdc, TILES, m->items[item].sub - 3, rc.left + 1, rc.top);
			return;
		}
		strcpy(name, g_8c082c0[m->items[item].def].name2);
		if (name[0])
			med_LoadButtonImage(name, hdc, rc.left + 1, rc.top);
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
		sprintf(buf, MTEXT("ITEM_NAME"), g_8c082c0[FindObjDef(m->items[item].sub)].name);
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
		az = m->items[item].z + GroundHeight(m, m->items[item].x, m->items[item].y);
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
		elev = GroundHeight(m, m->items[item].x, m->items[item].y);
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
			GetMed();
			GetMed();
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
void DrawCurrentSelection(void)
{
	if (!g_selType && !g_selCount)
		return;
	switch (g_selType) {
	case 9:
		DrawSelection(g_38a25a0 + g_849833c * MISSION_SIZE, 1, g_selX, g_selY, g_selZ, 1);
		break;
	case 11:
		DrawSelection(g_5fe7e0, 1, g_selX, g_selY, g_selZ, 1);
		break;
	case 17:
		DrawSelection(g_6b46340, 1, g_selX, g_selY, g_selZ, 1);
		break;
	}
}

extern int g_8498300;                   // 0x8498300: the options of the editor
extern float g_849830c;                 // 0x849830c: the zoom of the 2D map
extern int g_8498318;                   // 0x8498318: the center z
extern int g_8498320;                   // 0x8498320: the insert mode
extern int g_8498324;                   // 0x8498324: the paint mode
extern int g_8498340;                   // 0x8498340
extern float g_ViewPos[3];              // 0x8c09c04
extern float g_ViewZoom;                // 0x8c09c10
extern int g_CenterX;                   // 0x8c09c24
extern int g_CenterY;                   // 0x8c09c28
extern float g_ViewScale;               // 0x8c09c2c
extern int g_8c0982c;                   // 0x8c0982c: the x where the zoom started
extern float g_8c09834;                 // 0x8c09834: the zoom where the zoom started
extern int g_8c0983c;                   // 0x8c0983c: the rectangle: the second corner
extern int g_8c09840;                   // 0x8c09840
extern int g_8c09844;                   // 0x8c09844: the rectangle: the first corner
extern int g_8c09848;                   // 0x8c09848
extern int g_8c0984c;                   // 0x8c0984c: the position of the moved item
extern int g_8c09850;                   // 0x8c09850
extern int g_8c09854;                   // 0x8c09854
extern int g_8c09884;                   // 0x8c09884: the offset of the context menu
extern int g_8c09888;                   // 0x8c09888
extern int g_8c09894;                   // 0x8c09894

int ScreenToWorld(int px, int py, int *x, int *y, int *z); // 0x401d00: the place on the map
void SnapToGrid(int *x, int *y, int *z);                // 0x401c70: snap to the grid
void SelectItemsInRect(INFMISSION *m, int x0, int y0, int x1, int y1, int add); // 0x401000: select in a rectangle
void ToggleItemAt(INFMISSION *m, int x, int y);           // 0x401250: select at a point
void PlaceItems(INFMISSION *m, int x0, int y0, int a, int x1, int y1); // 0x401430: insert
void SetMapPoint(HWND hwnd, INFMISSION *m, int brush, int x, int y); // 0x443bd0: paint
int med_425790(void *tiles, int tile, int x, int y);    // 0x425790
void med_SaveUndoMove(void *doc, int x, int y, int z, int abs, int a); // 0x42dd40: move the selection
void PasteItems(INFMISSION *dst, void *src, int x, int y, int z, int a, int b); // 0x43e0f0: paste
void BlitMap(void);                                  // 0x4198d0: draw the map again
void DrawXorRect(HDC hdc, int x0, int y0, int x1, int y1, int c); // 0x417ba0: a rectangle
void DrawXorEllipse(HDC hdc, int x0, int y0, int x1, int y1, int c); // 0x417c40: a line

#define CUR (&MISSIONS[g_849833c])
#define PX (lParam & 0xffff)
#define PY ((unsigned)lParam >> 16)

// near: retail keeps the constant 0 in ebp, ours in ebx; in the context
// menu path retail reads the count of the selection twice, ours once (then
// "imul 0x6547b2"). Tried: a local for the count, the count before the
// writes to pt, locals for the mouse position, other forms of the test.
// 0x41e510: the mouse in the page window. g_selType is the state of the
// operation: 3 and 4 a selection rectangle, 8 and 9 the move of the
// selection, 0xb and 0x11 the paste of the clipboards, 0x10 after a paste,
// 0x12 a line in the insert mode. g_selCount is 1 and 2 for a zoom with the
// right button, 0xf for the paint mode.
void PageMouse(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	int x, y, z;
	POINT pt;
	HDC hdc;
	INFITEM *it;
	INFMISSION *m;
	int i, abs, last;
	int sy;
	float f;

	if (g_8498320 && g_selType == 0x10)
		g_selType = 0;
	if (msg == WM_LBUTTONDOWN) {
		if (g_selType == 0) {
			if (g_selCount)
				return;
			if ((wParam & MK_SHIFT) && (wParam & MK_CONTROL))
				return;
			if (g_8498320 && (wParam & MK_CONTROL)) {
				g_selType = 0x12;
				g_8c0983c = g_8c09844 = PX;
				g_8c09840 = g_8c09848 = PY;
				SetCapture(hwnd);
			} else if (wParam & MK_SHIFT) {
				g_8c0983c = g_8c09844 = PX;
				g_selType = 3;
				g_8c09840 = g_8c09848 = PY;
				SetCapture(hwnd);
			} else if (wParam & MK_CONTROL) {
				g_selType = 4;
				g_8c0983c = g_8c09844 = PX;
				g_8c09840 = g_8c09848 = PY;
				SetCapture(hwnd);
			} else if (g_8498320) {
				PlaceItems(CUR, PX, PY, 0, 0, 0);
			} else if (g_8498324) {
				g_selCount = 0xf;
				SetMapPoint(hwnd, CUR, CUR->brush, PX, PY);
				CUR->painted = 1;
			} else {
				ToggleItemAt(CUR, PX, PY);
				InvalidateRect(DOCHWND(0x60), NULL, TRUE);
			}
		} else if (g_selType == 8) {
			if (g_selCount)
				return;
			m = CUR;
			i = m->sel[m->nsel - 1];
			g_8c0984c = m->items[i].x;
			g_8c09850 = m->items[i].y;
			g_8c09854 = m->items[i].z;
			if (!ScreenToWorld(PX, PY, &x, &y, &z))
				return;
			SnapToGrid(&x, &y, &z);
			g_selX = x - g_8c0984c;
			g_selY = y - g_8c09850;
			g_selZ = 0;
			hdc = GetDC(hwnd);
			DrawSelection(CUR, 1, g_selX, g_selY, g_selZ, 1);
			ReleaseDC(hwnd, hdc);
			g_selType = 9;
		} else if (g_selType == 9) {
			if (g_selCount)
				return;
			abs = g_8498300 & 0x800000;
			m = CUR;
			for (i = 0; i < m->nsel; i++) {
				if (m->items[m->sel[i]].type == 0x65 && m->items[m->sel[i]].sub >= 3
				 && med_425790(TILES, m->items[m->sel[i]].tile, g_selX, g_selY))
					return;
			}
			med_SaveUndoMove(DOC, g_selX, g_selY, g_selZ, abs, 0);
			DrawMap(CUR);
			InvalidateRect(DOCHWND(0x60), NULL, TRUE);
			g_selType = 0;
		} else if (g_selType == 0xb) {
			if (g_selCount)
				return;
			if (ScreenToWorld(PX, PY, &x, &y, &z)) {
				SnapToGrid(&x, &y, &z);
			} else {
				z = 0;
				y = 0;
				x = 0;
			}
			PasteItems(CUR, g_5fe7e0, x, y, z, g_8498340, g_8c09894);
			DrawMap(CUR);
			InvalidateRect(DOCHWND(0x60), NULL, TRUE);
			InvalidateRect(DOCHWND(0x58), NULL, FALSE);
			g_selType = 0;
		} else if (g_selType == 0x11) {
			if (g_selCount)
				return;
			if (ScreenToWorld(PX, PY, &x, &y, &z)) {
				SnapToGrid(&x, &y, &z);
			} else {
				z = 0;
				y = 0;
				x = 0;
			}
			PasteItems(CUR, g_6b46340, x, y, z, g_8498340, g_8c09894);
			DrawMap(CUR);
			InvalidateRect(DOCHWND(0x60), NULL, TRUE);
			InvalidateRect(DOCHWND(0x58), NULL, FALSE);
			g_selType = 0;
			if (wParam & MK_CONTROL)
				g_selType = 0x11;
		} else if (g_selType == 0x10) {
			if ((wParam & MK_SHIFT) && (wParam & MK_CONTROL))
				return;
			if (wParam & MK_SHIFT) {
				g_selType = 3;
				g_8c0983c = g_8c09844 = PX;
				g_8c09840 = g_8c09848 = PY;
				SetCapture(hwnd);
			} else if (wParam & MK_CONTROL) {
				g_selType = 4;
				g_8c0983c = g_8c09844 = PX;
				g_8c09840 = g_8c09848 = PY;
				SetCapture(hwnd);
			} else {
				hdc = GetDC(hwnd);
				ToggleItemAt(CUR, PX, PY);
				ReleaseDC(hwnd, hdc);
				InvalidateRect(DOCHWND(0x60), NULL, TRUE);
			}
		}
	} else if (msg == WM_LBUTTONDBLCLK) {
		SendMessage(DOCHWND(0x58), WM_LBUTTONDOWN, wParam, lParam);
	} else if (msg == WM_MBUTTONDOWN) {
	} else if (msg == WM_RBUTTONDOWN) {
		if (wParam & MK_SHIFT) {
			if (g_selCount)
				return;
			SetCapture(hwnd);
			g_selCount = 2;
			g_8c09834 = g_849830c;
			g_8c0982c = PX | 1;
			hdc = GetDC(hwnd);
			ReleaseDC(hwnd, hdc);
		} else if (wParam & MK_CONTROL) {
			if (g_selCount)
				return;
			if (!ScreenToWorld(PX, PY, &x, &y, &z))
				return;
			g_8498310 = x >> 8;
			g_8498314 = y >> 8;
			g_8498318 = z;
			DrawMap(CUR);
			InvalidateRect(DOCHWND(0x64), NULL, TRUE);
			InvalidateRect(DOCHWND(0x58), NULL, FALSE);
		} else if (g_selType == 0) {
			pt.x = PX;
			pt.y = PY;
			if (CUR->nsel) {
				it = &CUR->items[CUR->sel[CUR->nsel - 1]];
				sy = (int)(g_CenterY - (int)(((it->y >> 8) - g_ViewPos[1]) * g_ViewZoom) * g_ViewScale);
				g_8c09884 = (int)((int)(((it->x >> 8) - g_ViewPos[0]) * g_ViewZoom) * g_ViewScale + g_CenterX) - pt.x;
				g_8c09888 = sy - pt.y;
				ClientToScreen(hwnd, &pt);
				TrackPopupMenu(*(HMENU *)(DOC + 0x78), 0, pt.x, pt.y, 0, hwnd, NULL);
			} else {
				g_8c09884 = 0;
				ClientToScreen(hwnd, &pt);
				TrackPopupMenu(*(HMENU *)(DOC + 0x74), 0, pt.x, pt.y, 0, hwnd, NULL);
			}
		} else if (g_selType == 0x10) {
			pt.x = PX;
			pt.y = PY;
			if (CUR->nsel) {
				it = &CUR->items[CUR->sel[CUR->nsel - 1]];
				sy = (int)(g_CenterY - (int)(((it->y >> 8) - g_ViewPos[1]) * g_ViewZoom) * g_ViewScale);
				g_8c09884 = (int)((int)(((it->x >> 8) - g_ViewPos[0]) * g_ViewZoom) * g_ViewScale + g_CenterX) - pt.x;
				g_8c09888 = sy - pt.y;
				ClientToScreen(hwnd, &pt);
				TrackPopupMenu(*(HMENU *)(DOC + 0x78), 0, pt.x, pt.y, 0, hwnd, NULL);
			} else {
				g_8c09884 = 0;
				ClientToScreen(hwnd, &pt);
				TrackPopupMenu(*(HMENU *)(DOC + 0x74), 0, pt.x, pt.y, 0, hwnd, NULL);
			}
		} else {
			ClearSelection();
		}
	} else if (msg == WM_MOUSEMOVE) {
		if (g_selCount == 2) {
			last = !(GetQueueStatus(QS_MOUSEMOVE) & (QS_MOUSEMOVE << 16));
			x = PX;
			if (x >= 2 && x <= 0x400) {
				f = (float)x / g_8c0982c * g_8c09834;
				if (f >= 1.0)
					g_849830c = f;
			}
			if (last)
				DrawMap(CUR);
		} else if (g_selType == 9) {
			last = !(GetQueueStatus(QS_MOUSEMOVE) & (QS_MOUSEMOVE << 16));
			if (!ScreenToWorld(PX, PY, &x, &y, &z))
				return;
			SnapToGrid(&x, &y, &z);
			hdc = GetDC(hwnd);
			g_selX = x - g_8c0984c;
			g_selY = y - g_8c09850;
			if (last) {
				DrawSelection(CUR, 1, g_selX, g_selY, g_selZ, 1);
				BlitMap();
				InvalidateRect(DOCHWND(0x58), NULL, FALSE);
				UpdateWindow(DOCHWND(0x58));
			}
			ReleaseDC(hwnd, hdc);
		} else if (g_selType == 0xb) {
			last = !(GetQueueStatus(QS_MOUSEMOVE) & (QS_MOUSEMOVE << 16));
			if (!ScreenToWorld(PX, PY, &x, &y, &z))
				return;
			SnapToGrid(&x, &y, &z);
			g_selX = x - g_8c0984c;
			g_selY = y - g_8c09850;
			if (last) {
				DrawSelection(g_5fe7e0, 1, g_selX, g_selY, g_selZ, 1);
				BlitMap();
				InvalidateRect(DOCHWND(0x58), NULL, FALSE);
				UpdateWindow(DOCHWND(0x58));
			}
		} else if (g_selType == 0x11) {
			last = !(GetQueueStatus(QS_MOUSEMOVE) & (QS_MOUSEMOVE << 16));
			if (!ScreenToWorld(PX, PY, &x, &y, &z))
				return;
			SnapToGrid(&x, &y, &z);
			g_selX = x - g_8c0984c;
			g_selY = y - g_8c09850;
			if (last) {
				DrawSelection(g_6b46340, 1, g_selX, g_selY, g_selZ, 1);
				BlitMap();
				InvalidateRect(DOCHWND(0x58), NULL, FALSE);
				UpdateWindow(DOCHWND(0x58));
			}
		} else if (g_selType == 3 || g_selType == 4) {
			hdc = GetDC(hwnd);
			DrawXorRect(hdc, g_8c09844, g_8c09848, g_8c0983c, g_8c09840, 0);
			g_8c0983c = PX;
			g_8c09840 = PY;
			DrawXorRect(hdc, g_8c09844, g_8c09848, g_8c0983c, g_8c09840, 0);
			ReleaseDC(hwnd, hdc);
		} else if (g_8498320 && g_selType == 0x12) {
			hdc = GetDC(hwnd);
			DrawXorRect(hdc, g_8c09844, g_8c09848, g_8c0983c, g_8c09840, 0x80);
			DrawXorEllipse(hdc, g_8c09844, g_8c09848, g_8c0983c, g_8c09840, 0xe0);
			g_8c0983c = PX;
			g_8c09840 = PY;
			DrawXorEllipse(hdc, g_8c09844, g_8c09848, g_8c0983c, g_8c09840, 0xe0);
			DrawXorRect(hdc, g_8c09844, g_8c09848, g_8c0983c, g_8c09840, 0x80);
			ReleaseDC(hwnd, hdc);
		} else if (g_selType == 0 && g_selCount == 0) {
			hdc = GetDC(hwnd);
			ReleaseDC(hwnd, hdc);
		} else if (g_selCount == 0xf) {
			SetMapPoint(hwnd, CUR, CUR->brush, PX, PY);
			CUR->painted = 1;
		}
	} else if (msg == WM_LBUTTONUP) {
		if (g_selType == 3 || g_selType == 4) {
			hdc = GetDC(hwnd);
			DrawXorRect(hdc, g_8c09844, g_8c09848, g_8c0983c, g_8c09840, 0);
			if (g_selType == 3)
				SelectItemsInRect(CUR, g_8c09844, g_8c09848, g_8c0983c, g_8c09840, 1);
			else
				SelectItemsInRect(CUR, g_8c09844, g_8c09848, g_8c0983c, g_8c09840, 0);
			g_selType = 0;
			ReleaseDC(hwnd, hdc);
			InvalidateRect(DOCHWND(0x60), NULL, TRUE);
			ReleaseCapture();
		} else if (g_8498320 && g_selType == 0x12) {
			hdc = GetDC(hwnd);
			DrawXorRect(hdc, g_8c09844, g_8c09848, g_8c0983c, g_8c09840, 0x80);
			DrawXorEllipse(hdc, g_8c09844, g_8c09848, g_8c0983c, g_8c09840, 0xe0);
			PlaceItems(CUR, g_8c09844, g_8c09848, 1, g_8c0983c, g_8c09840);
			g_selType = 0;
			ReleaseDC(hwnd, hdc);
			InvalidateRect(DOCHWND(0x60), NULL, TRUE);
			ReleaseCapture();
		} else if (g_selCount == 0xf) {
			g_selCount = 0;
		}
	} else if (msg == WM_MBUTTONUP) {
	} else if (msg == WM_RBUTTONUP) {
		if (g_selCount == 1) {
			g_selCount = 0;
			hdc = GetDC(hwnd);
			ReleaseDC(hwnd, hdc);
			if (!g_8498344)
				InvalidateRect(hwnd, NULL, TRUE);
			ReleaseCapture();
		} else if (g_selCount == 2) {
			g_selCount = 0;
			hdc = GetDC(hwnd);
			ReleaseDC(hwnd, hdc);
			if (!g_8498344)
				DrawMap(CUR);
			ReleaseCapture();
		}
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
	SetModelDetail(0);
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
		sprintf(text, textbin_Find("Center Info", "DF_CENTER_POS"),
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
			DrawMap(g_38a25a0 + g_849833c * MISSION_SIZE);
			DrawCurrentSelection();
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
		PageMouse(hwnd, msg, wParam, lParam);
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
