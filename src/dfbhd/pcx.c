/* pcx.c -- the image files of the C library: a .pcx file (8 bits, run
 * length coded, with its palette at the end) or a .bmp file (8 or 24
 * bits), made into pixels of 8, 16 or 32 bits in the format of the
 * screen.
 * Reconstructed for dfsrc from dfbhd.exe (0x56d4c0..0x56de50); a C object
 * of NovaLogic's C library. /G6. Near: pcx_Header (VC6 copies the
 * tail), bmp_Header, bmp_Palette, pcx_Make16, pcx_Make32 (the registers
 * of the shifts), bmp_24To16.
 */

#include <windows.h>
#include <stdio.h>
#include "nlib.h"

unsigned short g_Pal16[256];
unsigned int g_Pal32[256];

#ifdef DFSRC_NOASM
#include <string.h>

/* The run-length decoder of pcx_Load's assembly (8, 16 or 32 bits a
 * pixel; 16 and 32 through g_Pal16 and g_Pal32): a byte over 0xbf is a run
 * of the next byte (a run of 0 still puts one pixel), else one pixel. It
 * stops when count pixels are put (and always puts the first). */
static void pcx_Unpack(const unsigned char *src, unsigned char *dest, int count, int bits)
{
    for (;;) {
        unsigned int c = *src++;
        unsigned int v = c;
        int n = 1;

        if (c > 0xbf) {
            n = (int)c - 0xc0;
            v = *src++;
        }
        do {
            if (bits == 8)
                *dest++ = (unsigned char)v;
            else if (bits == 16) {
                memcpy(dest, &g_Pal16[v], 2);
                dest += 2;
            } else {
                memcpy(dest, &g_Pal32[v], 4);
                dest += 4;
            }
            if (--count <= 0)
                return;
        } while (--n > 0);
    }
}
#endif
IMGINFO g_Img;                  /* 0xf64b40: the palette and the size of the image (nlib.h) */
int g_RShift16, g_GShift16, g_BShift16;
int g_RBits16, g_GBits16, g_BBits16;
int g_RShift32, g_GShift32, g_BShift32;
unsigned int g_ImgDepth;
/* 0xf64474: the level of the memory debug for the names of the images
 * (pcx_Load reads it unsigned; not g_MemDebug 0xe93708 of memmgr.c). */
unsigned int g_PcxMemDebug;

/* A .pcx header (128 bytes). */
typedef struct PCXHEADER {
    char manufacturer, version, encoding, bits;
    unsigned short xmin, ymin, xmax, ymax;  /* +0x04 */
    char unknown0c[0x36];
    unsigned short bytesPerLine;            /* +0x42 */
    char unknown44[0x3c];
} PCXHEADER;

/* 0x56d4c0: loads the image in pixels of g_ImgDepth bits (8, 16 or 32). */
void *pcx_Load(char *name)
{
    void *dest;
    int type, size;
    char *s;
    void *buf;

    g_ImgDepth = 8;
    if (file_OpenEx(name) == -1)
        goto none;
    type = pcx_Type();
    if (type == -1) {
        file_CloseEx();
        return 0;
    }
    if (type == 0)
        pcx_Header();
    else
        bmp_Header();
    if (!g_ImgSize)
none:
        return 0;
    dest = fmem_AllocNamed(g_ImgSize, 4, 0, "PCX Image");
    if (!dest) {
        MessageBox(g_hWnd, "No Mem", "Pcx loadimage", 0);
        return 0;
    }
    if (file_OpenEx(name) != -1) {
        type = pcx_Type();
        if (type == -1)
            file_CloseEx();
        else {
            if (type == 0) {
                if (g_ImgDepth == 8) {
                    unsigned char *work;
                    int count;

                    pcx_Header();
                    size = file_SeekEx(0, 2) - 0x380;
                    work = fmem_Alloc(size, 4, 0);
                    file_SeekEx(0x80, 0);
                    file_ReadEx(work, size);
                    count = g_ImgSize;
#ifdef DFSRC_NOASM
                    pcx_Unpack(work, dest, count, 8);
#else
                    __asm {
                        push esi
                        push edi
                        push ebx
                        push ecx
                        mov esi, work
                        mov edi, dest
                        mov ebx, count
                    next8:
                        xor ecx, ecx
                        mov cl, [esi]
                        inc esi
                        cmp cl, 0xbf
                        jbe one8
                        sub cl, 0xc0
                        mov al, [esi]
                        inc esi
                    run8:
                        mov [edi], al
                        inc edi
                        dec ebx
                        jle done8
                        dec ecx
                        jg run8
                        or ebx, ebx
                        jg next8
                        jmp done8
                    one8:
                        mov [edi], cl
                        inc edi
                        dec ebx
                        jg next8
                    done8:
                        pop ecx
                        pop ebx
                        pop edi
                        pop esi
                    }
#endif
                    fmem_Free(work);
                    pcx_Palette();
                } else if (g_ImgDepth == 16) {
                    unsigned char *work;
                    int count;

                    pcx_Header();
                    pcx_Palette();
                    size = file_SeekEx(0, 2) - 0x380;
                    work = fmem_AllocNamed(size, 4, 0, "PcxWork");
                    file_SeekEx(0x80, 0);
                    file_ReadEx(work, size);
                    count = g_ImgSize;
                    pcx_Make16();
#ifdef DFSRC_NOASM
                    pcx_Unpack(work, dest, count >> 1, 16);
#else
                    __asm {
                        push esi
                        push edi
                        push ebx
                        push ecx
                        mov esi, work
                        mov edi, dest
                        mov ebx, count
                        sar ebx, 1
                    next16:
                        xor ecx, ecx
                        mov cl, [esi]
                        inc esi
                        cmp cl, 0xbf
                        jbe one16
                        sub cl, 0xc0
                        xor eax, eax
                        mov al, [esi]
                        mov ax, g_Pal16[eax * 2]
                        inc esi
                    run16:
                        mov [edi], ax
                        add edi, 2
                        dec ebx
                        jle done16
                        dec ecx
                        jg run16
                        or ebx, ebx
                        jg next16
                        jmp done16
                    one16:
                        mov ax, g_Pal16[ecx * 2]
                        mov [edi], ax
                        add edi, 2
                        dec ebx
                        jg next16
                    done16:
                        pop ecx
                        pop ebx
                        pop edi
                        pop esi
                    }
#endif
                    fmem_Free(work);
                } else if (g_ImgDepth == 32) {
                    unsigned char *work;
                    int count;

                    pcx_Header();
                    pcx_Palette();
                    size = file_SeekEx(0, 2) - 0x380;
                    work = fmem_AllocNamed(size, 4, 0, "PcxWork");
                    file_SeekEx(0x80, 0);
                    file_ReadEx(work, size);
                    count = g_ImgSize;
                    pcx_Make32();
#ifdef DFSRC_NOASM
                    pcx_Unpack(work, dest, count >> 2, 32);
#else
                    __asm {
                        push esi
                        push edi
                        push ebx
                        push ecx
                        mov esi, work
                        mov edi, dest
                        mov ebx, count
                        sar ebx, 2
                    next32:
                        xor ecx, ecx
                        mov cl, [esi]
                        inc esi
                        cmp cl, 0xbf
                        jbe one32
                        sub cl, 0xc0
                        xor eax, eax
                        mov al, [esi]
                        mov eax, g_Pal32[eax * 4]
                        inc esi
                    run32:
                        mov [edi], eax
                        add edi, 4
                        dec ebx
                        jle done32
                        dec ecx
                        jg run32
                        or ebx, ebx
                        jg next32
                        jmp done32
                    one32:
                        mov eax, g_Pal32[ecx * 4]
                        mov [edi], eax
                        add edi, 4
                        dec ebx
                        jg next32
                    done32:
                        pop ecx
                        pop ebx
                        pop edi
                        pop esi
                    }
#endif
                    fmem_Free(work);
                }
            } else if (g_ImgDepth <= 8) {
                bmp_Header();
                file_SeekEx(g_ImgColours * 4 + 0x36, 0);
                file_ReadEx(dest, g_ImgSize);
                bmp_Flip(dest);
                bmp_Palette();
            } else if (g_ImgDepth == 16) {
                bmp_Header();
                bmp_Palette();
                size = (g_ImgWidth * g_ImgHeight * g_ImgBits) >> 3;
                buf = fmem_Alloc(size, 4, 0);
                type = g_ImgColours * 4;
                if (g_ImgBits == 24)
                    type = 0;
                file_SeekEx(type + 0x36, 0);
                file_ReadEx(buf, size);
                if (g_ImgBits == 8)
                    bmp_8To16(dest, buf, g_ImgHeight * g_ImgWidth);
                if (g_ImgBits == 24)
                    bmp_24To16(dest, buf, g_ImgHeight * g_ImgWidth);
                bmp_Flip(dest);
                fmem_Free(buf);
            } else if (g_ImgDepth == 32) {
                bmp_Header();
                bmp_Palette();
                bmp_Read32(dest);
            }
            file_CloseEx();
        }
    }
    if (g_PcxMemDebug >= 2) {
        s = fmem_AllocNamed(0x20, 4, 0, "PCX NAME");
        sprintf(s, "<<< %s", name);
        fmem_SetName(dest, s);
    }
    return dest;
}

/* 0x56d900: the type of the open file: 0 .pcx, 1 .bmp, -1 neither. */
int pcx_Type(void)
{
    int id;

    file_ReadEx(&id, 4);
    file_SeekEx(0, 0);
    if (id == 0x801050a)
        return 0;
    return (short)id == 0x4d42 ? 1 : -1;
}

/* 0x56d940: the size of a .pcx image. */
void pcx_Header(void)
{
    PCXHEADER h;

    file_SeekEx(0, 0);
    file_ReadEx(&h, sizeof(h));
    g_ImgWidth = h.bytesPerLine;
    g_ImgHeight = h.ymax - h.ymin + 1;
    g_ImgSize = g_ImgHeight * g_ImgWidth;
    if (g_ImgDepth == 16)
        g_ImgSize <<= 1;
    else if (g_ImgDepth == 32)
        g_ImgSize <<= 2;
    g_ImgBits = 8;
}

/* 0x56d9d0: the palette at the end of a .pcx file. */
void pcx_Palette(void)
{
    file_SeekEx(-0x300, 2);
    file_ReadEx(g_Pal, 0x300);
}

/* 0x56d9f0: turns the image upside down (the lines of a .bmp file go up). */
void bmp_Flip(unsigned char *p)
{
    unsigned int pitch, i, j;
    unsigned char *line, *s, *d, *col;

    pitch = (g_ImgWidth * g_ImgDepth) >> 3;
    line = fmem_Alloc(g_ImgHeight, 4, 0);
    col = p;
    for (i = 0; i < pitch; i++, col++) {
        s = col + (g_ImgHeight - 1) * pitch;
        d = line;
        for (j = 0; j < g_ImgHeight; j++, s -= pitch, d++)
            *d = *s;
        d = col;
        s = line;
        for (j = 0; j < g_ImgHeight; j++, d += pitch, s++)
            *d = *s;
    }
    fmem_Free(line);
}

/* 0x56da80: the size of a .bmp image. The header fields are used
 * directly (no locals), and the width and the height are set first. */
void bmp_Header(void)
{
    BITMAPINFOHEADER h;

    file_SeekEx(0xe, 0);
    file_ReadEx(&h, sizeof(h));
    g_ImgWidth = h.biWidth;
    g_ImgHeight = h.biHeight;
    g_ImgSize = (g_ImgDepth * h.biWidth * h.biHeight) >> 3;
    g_ImgColours = h.biClrUsed;
    g_ImgBits = h.biBitCount;
    if (g_ImgBits < 8) {
        g_ImgSize = ((unsigned int)h.biBitCount * h.biWidth * h.biHeight) >> 3;
        g_ImgDepth = g_ImgBits;
    }
    if (!h.biClrUsed)
        g_ImgColours = 256;
}

/* 0x56db10: the pixels of a .bmp file in 32 bits. */
void bmp_Read32(unsigned int *out)
{
    unsigned char *buf, *s;
    unsigned int size;
    unsigned int *d;
    int n;

    size = (g_ImgWidth * g_ImgHeight * g_ImgBits) >> 3;
    buf = fmem_Alloc(size, 4, 0);
    n = g_ImgColours * 4;
    if (g_ImgBits == 24)
        n = 0;
    file_SeekEx(n + 0x36, 0);
    file_ReadEx(buf, size);
    if (g_ImgBits == 8) {
        n = g_ImgHeight * g_ImgWidth;
        d = out;
        s = buf;
        pcx_Make32();
        for (; n > 0; n--)
            *d++ = g_Pal32[*s++];
    }
    if (g_ImgBits == 24) {
        n = g_ImgHeight * g_ImgWidth;
        d = out;
        s = buf;
        for (; n > 0; n--) {
            unsigned int v = *s++ << g_BShift32;
            v |= *s++ << g_GShift32;
            v |= *s++ << g_RShift32;
            *d++ = v;
        }
    }
    bmp_Flip((unsigned char *)out);
    fmem_Free(buf);
}

/* 0x56dc20: the palette of a .bmp file (blue, green, red, 0). Retail
 * loads the count again after the stores of each colour: d points into
 * g_Img, the structure that also holds the count (IMGINFO, nlib.h). */
void bmp_Palette(void)
{
    unsigned char *buf, *s, *d;
    unsigned int i;

    s = fmem_Alloc(0x400, 4, 0);
    buf = s;
    file_SeekEx(0x36, 0);
    file_ReadEx(s, g_ImgColours * 4);
    d = g_Pal;
    for (i = 0; i < g_ImgColours; i++, s += 4, d += 3) {
        d[0] = s[2];
        d[1] = s[1];
        d[2] = s[0];
    }
    fmem_Free(buf);
}

/* 0x56dc90: the palette in pixels of 16 bits (colour 0 is 0). The order
 * of the initialised locals (bs, gs, rs) and of the terms sets the
 * registers of the shifts. */
void pcx_Make16(void)
{
    unsigned char bs = 8 - g_BBits16, gs = 8 - g_GBits16, rs = 8 - g_RBits16;
    int i;

    for (i = 1; i < 256; i++)
        g_Pal16[i] = (unsigned short)(g_Pal[i * 3 + 2] >> bs) << g_BShift16 |
                     (unsigned short)(g_Pal[i * 3 + 1] >> gs) << g_GShift16 |
                     (unsigned short)(g_Pal[i * 3] >> rs) << g_RShift16;
    g_Pal16[0] = 0;
}

/* 0x56dd30: the palette in pixels of 32 bits (colour 0 is 0).
 * near: retail keeps the blue and green shifts in registers and points
 * the loop at the green byte; ours keeps blue and red (the order of the
 * terms, the order of the definitions and a local pointer do not change
 * it). The order red | green | blue points the loop at the green byte,
 * but then the red shift is in a register and blue in memory; a PALRGB
 * structure, r, g, b locals and the statement form do not help. The
 * order red | green | blue is kept (two instructions differ: the shift
 * registers). Locals for two or three of the shifts in all six orders of
 * the terms (round 2) do not help either. */
void pcx_Make32(void)
{
    int i;

    for (i = 1; i < 256; i++)
        g_Pal32[i] = g_Pal[i * 3] << g_RShift32 | g_Pal[i * 3 + 1] << g_GShift32 |
                     g_Pal[i * 3 + 2] << g_BShift32;
    g_Pal32[0] = 0;
}

/* 0x56dda0 */
void bmp_8To16(unsigned short *d, unsigned char *s, int n)
{
    pcx_Make16();
    for (; n > 0; n--)
        *d++ = g_Pal16[*s++];
}

/* 0x56ddd0: blue, green, red to 16 bits. */
void bmp_24To16(unsigned short *d, unsigned char *s, int n)
{
    unsigned short c;

    for (; n > 0; n--) {
        c = (unsigned short)(*s++ >> (8 - (unsigned char)g_BBits16)) << g_BShift16;
        c |= (unsigned short)(*s++ >> (8 - (unsigned char)g_GBits16)) << g_GShift16;
        c |= (unsigned short)(*s++ >> (8 - (unsigned char)g_RBits16)) << g_RShift16;
        *d++ = c;
    }
}
