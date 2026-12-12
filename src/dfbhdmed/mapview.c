/*
 * mapview.c: the 2D map of the terrain (the picture of the tiles and the
 * place of the cursor). dfbhdmed.exe 0x420d00..0x42148b.
 */
#include <windows.h>
#include "e05med.h"

#define DOC ((char *)GetMed())

#define MISSION_SIZE 0x1951ec8

/* a mission (0x1951ec8 bytes; the missions are at 0x38a25a0), as much as
 * this file uses */
typedef struct MEDMAP {
	char pad0[0x1d4];
	unsigned char flags;        /* +0x1d4: bit 0: the water level of the mission */
	char pad1d5[0x1e4 - 0x1d5];
	unsigned int water;         /* +0x1e4 */
	char pad1e8[0x4d0 - 0x1e8];
	unsigned int water2;        /* +0x4d0: the water level of the environment */
	char pad4d4[0x514 - 0x4d4];
	unsigned int color[0x100000]; /* +0x514: the colors of the map (1024 x 1024) */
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
extern float g_ViewPos[3];              // 0x8c09c04
extern float g_ViewZoom;                 // 0x8c09c10: the scale of the map
extern int g_CenterX;                   // 0x8c09c24
extern int g_CenterY;                   // 0x8c09c28
extern float g_ViewScale;                 // 0x8c09c2c
extern int g_8498300;                   // 0x8498300: the display flags
extern int g_849831c;                   // 0x849831c: the view mode of the map

#define MAP_ROW(j) (*(unsigned int **)(DOC + 0x754180 + (j) * 4))
#define MAP_W (*(int *)(DOC + 0x758184))
#define MAP_H (*(int *)(DOC + 0x758188))

/* the block (1..4) of the 32 x 32 map at the 7.25 fixed point place (x, z) */
#define MAP_BLOCK(m, xb, zb, n) { \
	int bx_, bz_; \
	bx_ = ((xb) >> 25) - (m)->blockX0; \
	bz_ = ((zb) >> 25) - (m)->blockY0; \
	if (bx_ & (m)->blockXMask) \
		bx_ = ~(bx_ >> 31); \
	if (bz_ & (m)->blockYMask) \
		bz_ = ~(bz_ >> 31); \
	n = (m)->blocks[(bz_ & 15) * 16 + (bx_ & 15)]; \
}

// 0x420d00: draws the picture of the terrain into the pixel buffer of the
// 2D map (the colors, the heights or the second map, by g_849831c). Pixels
// below the water level are darker.
// near: retail stores the src[] and hgt[] pointers in another order and
// swaps ecx and eax when it reads row and hrow (10 blocks).
void DrawMapPicture(MEDMAP *m)
{
	unsigned int *dst, mask;
	int zb;
	unsigned char *row;
	unsigned int minh;
	int i;
	unsigned char *hrow;
	int xb, n, j, step, w, h, xb0, xs;
	unsigned char *src[5];
	unsigned char *hgt[5];
	unsigned char *blk;
	unsigned int *pix;
	int x, z, k;

	GetMed();
	j = 0;
	i = 0;
	w = MAP_W;
	h = MAP_H;
	step = (int)(1.0 / g_ViewZoom * 256.0);
	x = (int)(g_ViewPos[0] * 256.0f) - g_CenterX * step;
	z = (int)(g_ViewPos[1] * -256.0f) - g_CenterY * step;
	if (m->flags & 1)
		minh = m->water;
	else
		minh = m->water2;
	if (!(g_8498300 & 0x400))
		minh = 0;
	switch (g_849831c) {
	case 0:
		pix = m->color;
		mask = 0xffffffff;
		break;
	case 1:
		pix = m->height;
		mask = 0xffffff00;
		break;
	case 2:
		pix = (unsigned int *)((char *)m + 0x800514);
		mask = 0xffffffff;
		break;
	}
	if (!pix)
		return;
	src[0] = 0;
	src[1] = (unsigned char *)pix;
	src[2] = (unsigned char *)(pix + 0x80000);
	src[3] = (unsigned char *)(pix + 0x200);
	src[4] = (unsigned char *)(pix + 0x80200);
	hgt[0] = 0;
	hgt[1] = (unsigned char *)m->height;
	hgt[2] = (unsigned char *)(m->height + 0x80000);
	hgt[3] = (unsigned char *)(m->height + 0x200);
	hgt[4] = (unsigned char *)(m->height + 0x80200);
	xb0 = xb = x & 0xfe000000;
	zb = z & 0xfe000000;
	MAP_BLOCK(m, xb, zb, n);
	blk = src[n];
	xs = x &= 0x1ffffff;
	z &= 0x1ffffff;
	dst = MAP_ROW(0);
	if (blk) {
		row = blk + ((z >> 16) & 0x1ff) * 0x1000;
		hrow = hgt[n] + ((z >> 16) & 0x1ff) * 0x1000;
	}
	for (;;) {
		if (blk) {
			k = ((x >> 16) & 0x1ff) * 4;
			if (hrow[k + 1] < minh)
				*dst = ((*(unsigned int *)(row + k) >> 1) & (mask >> 1) & 0x7f7f7f7f) + 0x80;
			else
				*dst = *(unsigned int *)(row + k) & mask;
		} else {
			*dst = *pix;
		}
		dst++;
		x += step;
		if (++i >= w) {
			j++;
			i = 0;
			dst = MAP_ROW(j);
			z += step;
			if (j >= h)
				return;
			zb = (zb + z) & 0xfe000000;
			xb = xb0;
			MAP_BLOCK(m, xb, zb, n);
			blk = src[n];
			x = xs;
			z &= 0x1ffffff;
			if (blk) {
				row = blk + ((z >> 16) & 0x1ff) * 0x1000;
				hrow = hgt[n] + ((z >> 16) & 0x1ff) * 0x1000;
			}
		}
		if ((z | x) & 0xfe000000) {
			xb = (xb + x) & 0xfe000000;
			zb = (zb + z) & 0xfe000000;
			MAP_BLOCK(m, xb, zb, n);
			blk = src[n];
			x &= 0x1ffffff;
			z &= 0x1ffffff;
			if (blk) {
				row = blk + ((z >> 16) & 0x1ff) * 0x1000;
				hrow = hgt[n] + ((z >> 16) & 0x1ff) * 0x1000;
			}
		}
	}
}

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
// near: the bytes are the same, but the order of the operands of the two
// products is not (retail: g_ViewPos[1], g_ViewZoom, g_ViewScale; and
// g_ViewZoom, g_ViewPos[0], g_ViewScale). Tried: the 36 orders of the two
// products, also with g_ViewPos as a float and (&g_ViewPos)[1].
void GetMapCursor(int *x, int *z)
{
	POINT pt;
	RECT rc;
	int dx, bx, by, n;
	float oz;

	GetCursorPos(&pt);
	GetWindowRect(*(HWND *)(DOC + 0x58), &rc);
	oz = g_ViewPos[1] * g_ViewZoom * g_ViewScale + g_CenterY;
	dx = pt.x - rc.left;
	*x = (int)((dx - (g_CenterX - g_ViewZoom * g_ViewPos[0] * g_ViewScale)) / g_ViewZoom) >> 8;
	*z = (int)(((pt.y - rc.top) - oz) / g_ViewZoom) >> 8;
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
