/*
 * mapview.c: the 2D map of the terrain (the picture of the tiles and the
 * place of the cursor). dfbhdmed.exe 0x420d00..0x42148b.
 *
 * 0x420d00 (1062 bytes: the picture of the map) is not written yet.
 */
#include <windows.h>
#include "e05med.h"

#define DOC ((char *)med_425ae0())

#define MISSION_SIZE 0x1951ec8

/* a mission (0x1951ec8 bytes; the missions are at 0x38a25a0), as much as
 * this file uses */
typedef struct MEDMAP {
	char pad0[0x400514];
	unsigned int height[0x100000];  /* +0x400514: 2 heights of 16 bits in each */
	char pad[0x15c0f58 - 0x800514];
	int heightScale;            /* +0x15c0f58 */
	char pad5c[0x15c0f64 - 0x15c0f5c];
	int blockXMask;             /* +0x15c0f64 */
	int blockYMask;             /* +0x15c0f68 */
	int blocks[256];            /* +0x15c0f6c */
	int blockX0;                /* +0x15c136c */
	int blockY0;                /* +0x15c1370 */
	char pad1374[MISSION_SIZE - 0x15c1374];
} MEDMAP;

extern int g_849833c;                   // 0x849833c: the current mission
extern MEDMAP g_38a25a0[];              // 0x38a25a0: the missions
extern float g_8c09c04;                 // 0x8c09c04
extern float g_8c09c08;                 // 0x8c09c08
extern float g_8c09c10;                 // 0x8c09c10: the scale of the map
extern int g_8c09c24;                   // 0x8c09c24
extern int g_8c09c28;                   // 0x8c09c28
extern float g_8c09c2c;                 // 0x8c09c2c

// 0x421130: the height of the terrain at (x, z) (16.16 fixed point).
// near: registers (retail loads blockX0, blockY0 and blockXMask first).
int GetTerrainHeight(MEDMAP *m, int x, int z0)
{
	int z, bx, by, n, tx, tz;
	unsigned int h00, h01, h10, h11, fx, fz, fxz, w00, w01, w10, sum;

	z = -z0;
	bx = (x >> 25) - m->blockX0;
	by = (z >> 25) - m->blockY0;
	if (bx & m->blockXMask)
		bx = ~(bx >> 31);
	if (by & m->blockYMask)
		by = ~(by >> 31);
	n = m->blocks[(by & 15) * 16 + (bx & 15)] - 1;
	if (n < 0)
		return 0;
	z &= 0x1ffffff;
	x &= 0x1ffffff;
	if (n & 1)
		z += 0x2000000;
	if (n & 2)
		x += 0x2000000;
	tz = z >> 16;
	tx = x >> 16;
	h00 = m->height[(tz & 0x3ff) * 1024 + (tx & 0x3ff)] << 7;
	h01 = m->height[(tz & 0x3ff) * 1024 + ((tx + 1) & 0x3ff)] << 7;
	h10 = m->height[(((tz + 1) << 10) & 0xffc00) + (tx & 0x3ff)] << 7;
	h11 = m->height[(((tz + 1) << 10) & 0xffc00) + ((tx + 1) & 0x3ff)] << 7;
	fz = z & 0xffff;
	fx = x & 0xffff;
	fxz = (fz * fx) >> 16;
	w00 = fxz - fz - fx + 0x10000;
	w10 = fz - fxz;
	w01 = fx - fxz;
	sum = (((h00 & 0xffff) * w00 + (h01 & 0xffff) * w01 + (h10 & 0xffff) * w10
		+ (h11 & 0xffff) * fxz) >> 16)
		+ (h00 >> 16) * w00 + (h01 >> 16) * w01 + (h10 >> 16) * w10 + (h11 >> 16) * fxz;
	return (int)(sum * (m->heightScale * 0.0078125f));
}

// 0x421300: the place (in the tile, 0..0x3ff) under the cursor.
void GetMapCursor(int *x, int *z)
{
	POINT pt;
	RECT rc;
	int dx, bx, by, n;
	float oz;

	GetCursorPos(&pt);
	GetWindowRect(*(HWND *)(DOC + 0x58), &rc);
	oz = g_8c09c08 * g_8c09c10 * g_8c09c2c + g_8c09c28;
	dx = pt.x - rc.left;
	*x = (int)((dx - (g_8c09c24 - g_8c09c10 * g_8c09c04 * g_8c09c2c)) / g_8c09c10) >> 8;
	*z = (int)(((pt.y - rc.top) - oz) / g_8c09c10) >> 8;
	bx = (*x >> 9) - g_38a25a0[g_849833c].blockX0;
	by = (*z >> 9) - g_38a25a0[g_849833c].blockY0;
	if (bx & g_38a25a0[g_849833c].blockXMask)
		bx = ~(bx >> 31);
	if (by & g_38a25a0[g_849833c].blockYMask)
		by = ~(by >> 31);
	n = g_38a25a0[g_849833c].blocks[(by & 15) * 16 + (bx & 15)] - 1;
	(*z)++;
	while (*x < 0)
		*x += 0x200;
	while (*x >= 0x200)
		*x -= 0x200;
	while (*z < 0)
		*z += 0x200;
	while (*z >= 0x200)
		*z -= 0x200;
	if (n < 0) {
		*x = 0;
		*z = 0;
		return;
	}
	if (n & 1)
		*z += 0x200;
	if (n & 2)
		*x += 0x200;
}
