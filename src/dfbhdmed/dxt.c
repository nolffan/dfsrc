/*
 * dxt.c: the pictures of the editor (a second copy of the game's dxt.cpp,
 * of an earlier version and in C). dfbhdmed.exe 0x41fe30..0x420bcf.
 *
 * The editor's copy has a function to draw a picture (DrawPicture) and no
 * functions for the DXT files, the lights or SaveImage. FreePicture and
 * FreeImage do not test the data for NULL.
 */
#include <windows.h>
#include <string.h>
#include <stdlib.h>

/* the C library of the game (shared files) */
void *fmem_Alloc(int size, int unused1, int unused2);   /* 0x48f5a0 */
void *fmem_Free(void *p);                               /* 0x48f5f0 */
void *fmem_TempAlloc(int size);                         /* 0x48f680 */
void fmem_TempFree(void *p);                            /* 0x48f6c0 */
int file_CloseEx(void);                                 /* 0x48fd20 */
int file_ExistsEx(char *name);                          /* 0x48fd40 */
int file_OpenEx(char *name);                            /* 0x48fe10 */
int file_ReadEx(void *buf, int size);                   /* 0x48ff20 */
int file_SeekEx(int offset, int whence);                /* 0x48ff80 */
int file_FileSizeEx(char *name);                        /* 0x48ffe0 */

/* a picture in memory (0x30 bytes); IMAGEFILE is the same without the
 * last field (0x2c bytes) */
typedef struct PICTURE {
	char name[0x10];            /* +0x00, without the path */
	int size;                   /* +0x10, pixels or bytes */
	unsigned int flags;         /* +0x14, 1: has a zero pixel, 0x10: powers of 2 */
	int wmask;                  /* +0x18 */
	int hmask;                  /* +0x1c */
	short width;                /* +0x20 */
	short height;               /* +0x22 */
	short wbits;                /* +0x24 */
	short hbits;                /* +0x26 */
	unsigned char *data;        /* +0x28 */
	unsigned char *pal;         /* +0x2c, the palette of a PCX picture */
} PICTURE;

typedef struct IMAGEFILE {
	char name[0x10];            /* +0x00, 8 characters without the extension */
	int size;                   /* +0x10 */
	unsigned int flags;         /* +0x14 */
	int wmask;                  /* +0x18 */
	int hmask;                  /* +0x1c */
	short width;                /* +0x20 */
	short height;               /* +0x22 */
	short wbits;                /* +0x24 */
	short hbits;                /* +0x26 */
	void *data;                 /* +0x28 */
} IMAGEFILE;

/* the header of a .pcx file (as much as the loaders read) */
typedef struct PCXHEAD {
	char manufacturer, version, encoding, bits;
	short xmin, ymin, xmax, ymax;   /* +0x04 */
	char unknown0c[0x41 - 0x0c];
	char planes;                    /* +0x41 */
	unsigned short bpl;             /* +0x42, the bytes of a line */
	short unknown44;
} PCXHEAD;

void SetPictureInfo(PICTURE *pic, char *path);

// 0x41fe30
void FreePicture(PICTURE *pic)
{
	fmem_Free(pic->data);
	memset(pic, 0, sizeof(*pic));
}

// 0x41fe50
void FreeImage(IMAGEFILE *img)
{
	fmem_Free(img->data);
	memset(img, 0, sizeof(*img));
}

// 0x41fe70: a picture of 32-bit pixels to a device context.
void DrawPicture(IMAGEFILE *img, HDC hdc, int x, int y)
{
	BITMAPINFO *bi;

	if (!img->data)
		return;
	bi = (BITMAPINFO *)fmem_TempAlloc(0x428);
	memset(bi, 0, 0x428);
	bi->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bi->bmiHeader.biWidth = img->width;
	bi->bmiHeader.biHeight = -img->height;
	bi->bmiHeader.biXPelsPerMeter = 1000;
	bi->bmiHeader.biYPelsPerMeter = 1000;
	bi->bmiHeader.biPlanes = 1;
	bi->bmiHeader.biBitCount = 32;
	bi->bmiHeader.biCompression = 0;
	bi->bmiHeader.biSizeImage = 0;
	bi->bmiHeader.biClrUsed = 0;
	bi->bmiHeader.biClrImportant = 0;
	SetDIBitsToDevice(hdc, x, y, img->width, img->height, 0, 0, 0,
		img->height, img->data, bi, DIB_RGB_COLORS);
	fmem_TempFree(bi);
}

// 0x41ff10: the name of the picture (without the path), the bits and
// masks of its sides when they are powers of 2, and the flag of a zero
// (transparent) pixel.
void SetPictureInfo(PICTURE *pic, char *path)
{
	int n = strlen(path);
	int i;

	while (n > 0 && path[n - 1] != '\\')
		n--;
	strcpy(pic->name, path + n);
	for (i = 1; i < 15; i++) {
		if ((1 << i) == pic->width) {
			pic->wbits = i;
			break;
		}
	}
	for (i = 1; i < 15; i++) {
		if ((1 << i) == pic->height) {
			pic->hbits = i;
			break;
		}
	}
	if ((1 << pic->wbits) == pic->width && (1 << pic->hbits) == pic->height)
		pic->flags |= 0x10;
	pic->wmask = 0;
	for (i = 0; i < pic->wbits; i++)
		pic->wmask |= 1 << i;
	pic->hmask = 0;
	for (i = 0; i < pic->hbits; i++)
		pic->hmask |= 1 << i;
	for (i = 0; i < pic->size; i++) {
		if (!pic->data[i]) {
			pic->flags |= 1;
			break;
		}
	}
}

// 0x420030: the same for an image file: its name is at most 8
// characters, without the extension.
void SetImageInfo(IMAGEFILE *img, char *path)
{
	int n = strlen(path);
	int i;
	char c;

	while (n > 0 && path[n - 1] != '\\')
		n--;
	for (i = n; i < n + 9; i++) {
		c = path[i];
		if (!c || c == '.') {
			img->name[i - n] = 0;
			break;
		}
		img->name[i - n] = c;
	}
	img->name[8] = 0;
	for (i = 1; i < 15; i++) {
		if ((1 << i) == img->width) {
			img->wbits = i;
			break;
		}
	}
	for (i = 1; i < 15; i++) {
		if ((1 << i) == img->height) {
			img->hbits = i;
			break;
		}
	}
	if ((1 << img->wbits) == img->width && (1 << img->hbits) == img->height)
		img->flags |= 0x10;
	img->wmask = 0;
	for (i = 0; i < img->wbits; i++)
		img->wmask |= 1 << i;
	img->hmask = 0;
	for (i = 0; i < img->hbits; i++)
		img->hmask |= 1 << i;
}

// 0x420130 (near: registers only: retail keeps pic in ebp and the zero in
// esi, ours pic in esi and the zero in edi; the game's copy is near too)
// a .pcx file of 8-bit pixels and its palette (as 32-bit
// colours after the pixels). 1: there is no file; 2: no memory; 3: not
// 8 bits.
int LoadPcxPicture(PICTURE *pic, char *name)
{
	unsigned char g;
	char mark;
	int pos;
	int x;
	unsigned char *buf;
	int y;
	unsigned char n;
	unsigned char *line;
	PCXHEAD h;
	unsigned char r, b, c;
	int size, i, j;

	if (!file_ExistsEx(name))
		return 1;
	file_OpenEx(name);
	file_ReadEx(&h, sizeof(h));
	if (pic->data) {
		fmem_Free(pic->data);
		pic->data = 0;
	}
	if (h.bits != 8)
		return 3;
	pic->width = h.xmax - h.xmin + 1;
	pic->height = h.ymax - h.ymin + 1;
	pic->size = pic->width * pic->height;
	pic->flags = 0;
	pic->data = (unsigned char *)fmem_Alloc(pic->size + 0x400, 0x20, 0);
	if (!pic->data)
		return 2;
	pic->pal = pic->data + pic->size;
	file_SeekEx(-0x301, 2);
	file_ReadEx(&mark, 1);
	file_ReadEx(pic->pal, 0x300);
	file_CloseEx();
	for (i = 0x2fd, j = 0x3fc; i >= 0; i -= 3, j -= 4) {
		r = pic->pal[i];
		g = pic->pal[i + 1];
		b = pic->pal[i + 2];
		pic->pal[j] = b;
		pic->pal[j + 1] = g;
		pic->pal[j + 2] = r;
		pic->pal[j + 3] = 0;
	}
	size = file_FileSizeEx(name);
	buf = (unsigned char *)fmem_TempAlloc(size);
	if (!buf)
		return 2;
	file_OpenEx(name);
	file_ReadEx(buf, size);
	file_CloseEx();
	pos = 0x80;
	for (y = 0; y < pic->height; y++) {
		line = pic->data + pic->width * y;
		for (x = 0; x < h.bpl; ) {
			c = buf[pos++];
			if ((c & 0xc0) == 0xc0) {
				n = c & 0x3f;
				c = buf[pos++];
				if (n > 0) {
					memset(line + x, c, n);
					x += n;
				}
			} else {
				line[x++] = c;
			}
		}
	}
	fmem_TempFree(buf);
	SetPictureInfo(pic, name);
	return 0;
}

// The header of a .tga file (18 bytes).
#pragma pack(push, 1)
typedef struct TGAHEAD {
	unsigned char idlen;						// +0x00
	unsigned char cmaptype;					 // +0x01
	unsigned char type;						 // +0x02
	unsigned short cmapstart;				   // +0x03
	unsigned short cmaplen;					 // +0x05
	unsigned char cmapbits;					 // +0x07
	short xorg, yorg;						   // +0x08
	short width, height;						// +0x0c
	unsigned char bits;						 // +0x10
	unsigned char desc;						 // +0x11
} TGAHEAD;
#pragma pack(pop)

// 0x420390 (near: registers only: retail keeps img in ebp, ours in ebx)
// a .tga file (colour mapped, true colour, grey, run length
// true colour) as 32-bit pixels; other kinds give black pixels. The name
// of the picture is the file name without its path and extension. 1:
// there is no file; 2: no memory.
int LoadTGA(IMAGEFILE *img, char *name)
{
	TGAHEAD head;
	unsigned char *buf;
	unsigned char *dst;
	unsigned char *src;
	unsigned char *idx;
	unsigned char c;
	int size;
	int n, i, j, k, x, y;
	DWORD *a, *b;

	if (!file_ExistsEx(name))
		return 1;
	size = file_FileSizeEx(name);
	for (i = strlen(name); i > 0 && name[i - 1] != '\\'; i--)
		;
	for (j = i; j < i + 9; j++) {
		if (!name[j] || name[j] == '.') {
			img->name[j - i] = 0;
			break;
		}
		img->name[j - i] = name[j];
	}
	img->name[8] = 0;
	file_OpenEx(name);
	file_ReadEx(&head, sizeof(head));
	file_CloseEx();
	if (img->data) {
		fmem_Free(img->data);
		img->data = 0;
	}
	img->width = head.width;
	img->height = head.height;
	img->size = img->width * img->height;
	img->flags = 0;
	img->data = fmem_Alloc(img->size * 4, 0x20, 0);
	if (!img->data)
		return 2;
	buf = (unsigned char *)malloc(size);
	if (!buf)
		return 2;
	file_OpenEx(name);
	file_ReadEx(buf, size);
	file_CloseEx();
	src = buf + sizeof(head) + head.idlen;
	n = img->size;
	dst = (unsigned char *)img->data;
	switch (head.type) {
	case 1:
		if (head.cmapbits == 24) {
			idx = src + head.cmaplen * 3;
			for (i = 0; i < n; i++) {
				dst[i * 4 + 0] = src[idx[i] * 3 + 0];
				dst[i * 4 + 1] = src[idx[i] * 3 + 1];
				dst[i * 4 + 2] = src[idx[i] * 3 + 2];
				dst[i * 4 + 3] = 0xff;
			}
		} else {
			memset(dst, 0, n * 4);
		}
		break;
	case 2:
		if (head.bits == 24) {
			for (i = 0; i < n; i++) {
				dst[i * 4 + 0] = src[i * 3 + 0];
				dst[i * 4 + 1] = src[i * 3 + 1];
				dst[i * 4 + 2] = src[i * 3 + 2];
				dst[i * 4 + 3] = 0xff;
			}
		} else if (head.bits == 32) {
			memcpy(dst, src, n * 4);
		} else {
			memset(dst, 0, n * 4);
		}
		break;
	case 3:
		if (head.bits == 8) {
			for (i = 0; i < n; i++) {
				dst[i * 4 + 0] = src[i];
				dst[i * 4 + 1] = src[i];
				dst[i * 4 + 2] = src[i];
				dst[i * 4 + 3] = 0xff;
			}
		}
		break;
	case 10:
		if (head.bits == 24) {
			for (i = 0; i < n;) {
				c = *src++;
				if (c & 0x80) {
					c = (c & 0x7f) + 1;
					for (k = 0; k < c; k++) {
						if (i >= n)
							break;
						dst[i * 4 + 0] = src[0];
						dst[i * 4 + 1] = src[1];
						dst[i * 4 + 2] = src[2];
						dst[i * 4 + 3] = 0xff;
						i++;
					}
					src += 3;
				} else {
					c = (c & 0x7f) + 1;
					for (k = 0; k < c; k++) {
						if (i >= n)
							break;
						dst[i * 4 + 0] = src[0];
						dst[i * 4 + 1] = src[1];
						dst[i * 4 + 2] = src[2];
						src += 3;
						dst[i * 4 + 3] = 0xff;
						i++;
					}
				}
			}
		} else if (head.bits == 32) {
			for (i = 0; i < n;) {
				c = *src++;
				if (c & 0x80) {
					c = (c & 0x7f) + 1;
					for (k = 0; k < c; k++) {
						if (i >= n)
							break;
						dst[i * 4 + 0] = src[0];
						dst[i * 4 + 1] = src[1];
						dst[i * 4 + 2] = src[2];
						dst[i * 4 + 3] = src[3];
						i++;
					}
					src += 4;
				} else {
					c = (c & 0x7f) + 1;
					for (k = 0; k < c; k++) {
						if (i >= n)
							break;
						dst[i * 4 + 0] = src[0];
						dst[i * 4 + 1] = src[1];
						dst[i * 4 + 2] = src[2];
						dst[i * 4 + 3] = src[3];
						src += 4;
						i++;
					}
				}
			}
		} else {
			memset(dst, 0, n * 4);
		}
		break;
	case 9:
	case 11:
		memset(dst, 0, n * 4);
		break;
	}
	free(buf);
	for (y = 0; y < img->height >> 1; y++) {
		a = (DWORD *)img->data + img->width * y;
		b = (DWORD *)img->data + (img->height - y - 1) * img->width;
		for (x = 0; x < img->width; x++) {
			a[x] ^= b[x];
			b[x] ^= a[x];
			a[x] ^= b[x];
		}
	}
	return 0;
}

// 0x420800 (near: registers only: retail keeps img in ebx and the zero in
// ebp, ours img in edi and the zero in ebx)
// a .pcx file of 8-bit pixels (with its palette) or of three
// planes, as 32-bit pixels. 1: there is no file; 2: no memory; 3: not 8
// bits.
int LoadPicture(IMAGEFILE *img, char *name)
{
	unsigned char c;
	char v;
	int y;
	int x;
	unsigned char *buf;
	unsigned char val;
	int size, i, n;
	unsigned char *p, *q;
	DWORD *row;
	PCXHEAD h;
	DWORD pal[256];
	unsigned char line[0x1800];

	if (!file_ExistsEx(name))
		return 1;
	size = file_FileSizeEx(name);
	file_OpenEx(name);
	file_ReadEx(&h, sizeof(h));
	if (img->data) {
		fmem_Free(img->data);
		img->data = 0;
	}
	if (h.bits != 8) {
		file_CloseEx();
		return 3;
	}
	img->width = h.xmax - h.xmin + 1;
	img->height = h.ymax - h.ymin + 1;
	img->size = img->width * img->height;
	img->flags = 0;
	img->data = fmem_Alloc(img->size * 4, 0x20, 0);
	if (!img->data) {
		file_CloseEx();
		return 2;
	}
	if (h.planes == 3) {
		file_SeekEx(0x80, 0);
		for (y = 0; y < img->height; y++) {
			for (x = 0; x < h.bpl * 3; ) {
				file_ReadEx(&c, 1);
				if ((c & 0xc0) == 0xc0) {
					c &= 0x3f;
					file_ReadEx(&v, 1);
					n = c;
					if (n > 0) {
						// VC6 makes an inline memset from this loop, with
						// retail's byte load of the value.
						unsigned char *d = line + x;
						char t = v;
						int k;

						for (k = n; k; k--)
							*d++ = t;
						x += n;
					}
				} else {
					line[x++] = c;
				}
			}
			row = (DWORD *)img->data + img->width * y;
			for (x = 0; x < img->width; x++)
				*row++ = ((((line[x] + 0xff00) << 8) + line[img->width + x]) << 8) + line[img->width * 2 + x];
		}
	} else {
		file_SeekEx(-0x300, 2);
		file_ReadEx(line, 0x300);
		for (i = 255; i >= 0; i--)
			pal[i] = ((((line[i * 3] + 0xff00) << 8) + line[i * 3 + 1]) << 8) + line[i * 3 + 2];
		buf = (unsigned char *)fmem_TempAlloc(size - 0x380);
		if (!buf) {
			file_CloseEx();
			return 2;
		}
		p = buf;
		file_SeekEx(0x80, 0);
		file_ReadEx(buf, size - 0x380);
		for (y = 0; y < img->height; y++) {
			row = (DWORD *)img->data + img->width * y;
			for (x = 0; x < h.bpl; ) {
				c = *p++;
				if ((c & 0xc0) == 0xc0) {
					c &= 0x3f;
					val = *p++;
					for (i = 0; i < c; i++)
						row[x++] = pal[val];
				} else {
					row[x++] = pal[c];
				}
			}
		}
		fmem_TempFree(buf);
	}
	file_CloseEx();
	SetImageInfo(img, name);
	return 0;
}

// 0x420bb0
void InitPicture(PICTURE *pic)
{
	memset(pic, 0, sizeof(*pic));
}

// 0x420bc0
void InitImage(IMAGEFILE *img)
{
	memset(img, 0, sizeof(*img));
}
