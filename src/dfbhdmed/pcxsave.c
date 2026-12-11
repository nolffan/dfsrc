/* pcxsave.c -- the 2D map of the mission editor: a point of the map, and
 * the save of an image of 8 bits as a PCX file.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x443bd0..0x443ed7). */

#include <windows.h>
#include <stdlib.h>
#include <string.h>

/* The header of a PCX file (0x80 bytes). */
typedef struct PCXHEADER {
    unsigned char manufacturer;                 /* +0x00, 10 */
    unsigned char version;                      /* +0x01, 5 */
    unsigned char encoding;                     /* +0x02, 1: RLE */
    unsigned char bpp;                          /* +0x03, 8 */
    unsigned short xmin, ymin;                  /* +0x04 */
    unsigned short xmax, ymax;                  /* +0x08 */
    unsigned short hres, vres;                  /* +0x0c */
    unsigned char palette[48];                  /* +0x10 */
    unsigned char reserved;                     /* +0x40 */
    unsigned char planes;                       /* +0x41 */
    unsigned short bpl;                         /* +0x42 */
    unsigned short paltype;                     /* +0x44 */
    unsigned char filler[58];                   /* +0x46 */
} PCXHEADER;

#define PCX_BUFSIZE 0x1f40

int med_401d00(int x, int z, int *px, int *pz, int *py);    /* 0x401d00: the place on the map */

extern char g_c00514[];                                     /* 0xc00514: the maps (1024 x 1024 bytes each) */

/* 0x443bd0: sets the point of the map (1024 x 1024 bytes at the offset
 * map of g_c00514) at the place x, z to the value; draws the window again
 * if it changes.
 * near: retail adds z to x * 0x400 before it adds map (ours adds map
 * first: tried a 2D array, a structure, and other orders of the terms);
 * retail loads hwnd after the store of the value. */
void SetMapPoint(HWND hwnd, int map, char value, int x, int z)
{
    int y;
    char *p;

    if (med_401d00(x, z, &z, &x, &y)) {
        x = (-x >> 8) & 0x3ff;
        z = (z >> 8) & 0x3ff;
        p = g_c00514 + map + (x * 0x400 + z);
        if (*p != value) {
            *p = value;
            InvalidateRect(hwnd, 0, 0);
        }
    }
}

void pcx_WriteLine(HANDLE f, unsigned char *src, unsigned char *buf, unsigned int n);

/* Writes the header of the PCX file of an image of width x height. */
static __inline void pcx_WriteHeader(HANDLE f, int width, int height)
{
    PCXHEADER hdr;
    DWORD written;

    memset(&hdr, 0, sizeof(hdr));
    hdr.manufacturer = 10;
    hdr.version = 5;
    hdr.encoding = 1;
    hdr.bpp = 8;
    hdr.xmin = 0;
    hdr.ymin = 0;
    hdr.xmax = width - 1;
    hdr.ymax = height - 1;
    hdr.hres = 0;
    hdr.vres = 0;
    hdr.planes = 1;
    hdr.bpl = width;
    hdr.paltype = 1;
    WriteFile(f, &hdr, sizeof(hdr), &written, 0);
}

/* 0x443c50: writes the image (8 bits, width x height) with the palette
 * (0x300 bytes) to the PCX file name. Gives 1, or 0 if it fails.
 * near: ours keeps WriteFile in ebx from the first call (retail calls
 * the first one through the import and keeps it in edi after the loop);
 * thus bits and buf have other registers. */
int SavePcx(unsigned char *bits, unsigned char *pal, char *name, int width, unsigned int height)
{
    HANDLE f;
    DWORD written;
    unsigned char *buf;
    unsigned int i;
    char c;

    f = CreateFileA(name, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
    if (f == INVALID_HANDLE_VALUE)
        return 0;
    pcx_WriteHeader(f, width, height);
    buf = (unsigned char *)malloc(PCX_BUFSIZE);
    for (i = 0; i < height; i++) {
        pcx_WriteLine(f, bits, buf, width);
        bits += width;
    }
    free(buf);
    c = 12;
    WriteFile(f, &c, 1, &written, 0);
    WriteFile(f, pal, 0x300, &written, 0);
    CloseHandle(f);
    return 1;
}

/* Puts the byte into the buffer at pos; writes the buffer when it is
 * full. Gives the next pos. */
static __inline int pcx_Put(HANDLE f, unsigned char *buf, int pos, unsigned char b)
{
    DWORD written;

    buf[pos++] = b;
    if (pos == PCX_BUFSIZE) {
        WriteFile(f, buf, PCX_BUFSIZE, &written, 0);
        pos = 0;
    }
    return pos;
}

/* 0x443d90: writes a line of n bytes, coded RLE, through buf. */
void pcx_WriteLine(HANDLE f, unsigned char *src, unsigned char *buf, unsigned int n)
{
    unsigned char c;
    unsigned char run;
    int pos;
    DWORD written;

    pos = 0;
    run = 1;
    c = *src++;
    for (; n > 1; n--, src++) {
        if (*src == c) {
            if (run == 0x3f) {
                run = 1;
                pos = pcx_Put(f, buf, pos, 0xff);
                pos = pcx_Put(f, buf, pos, c);
            } else {
                run++;
            }
        } else {
            if (run == 1 && (c & 0xc0) != 0xc0) {
                pos = pcx_Put(f, buf, pos, c);
            } else {
                pos = pcx_Put(f, buf, pos, run | 0xc0);
                pos = pcx_Put(f, buf, pos, c);
            }
            c = *src;
            run = 1;
        }
    }
    pos = pcx_Put(f, buf, pos, run | 0xc0);
    buf[pos++] = c;
    WriteFile(f, buf, pos, &written, 0);
}
