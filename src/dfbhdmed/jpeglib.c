/* jpeglib.c -- the JPEG (JFIF) decoder of the editor: jpg_GetDimensions
 * and jpg_JPGToRGB.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x48b540..0x48f070).
 *
 * This is NovaLogic's own small baseline decoder ("c:\work\jpg\jpeglib\
 * jpeglib.c"), not the Independent JPEG Group library. It uses some parts
 * of IJG release 6: the YCbCr->RGB tables of jdcolor.c, the range limit
 * table of jdmaster.c, the derived Huffman tables of jdhuff.c and the
 * integer IDCT of jidctint.c (jpeg_idct_islow).
 *
 * The file is a debug compile: /Od /ZI /GZ with _DEBUG (see the .dsp).
 * With /ZI, __LINE__ is a static variable of the function (its first
 * line, in .data) plus a constant. Thus the runs of blank lines keep the
 * lines of the original source: jpg_GetDimensions starts at line 619 and
 * jpg_JPGToRGB at line 697, and the checks in them keep their distances.
 * The #line after the headers gives __FILE__ the path of the original
 * (the text of the failed checks), and the numbers of the lines that
 * follow it are those of the original.
 */

#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#line 22 "c:\\work\\jpg\\jpeglib\\jpeglib.c"

/* Shows the error and stops in a debug build. */
#define JPG_CHECK(c, msg) if (!(c)) { MessageBox(NULL, msg, NULL, MB_ICONHAND); assert(NULL); }

/* the derived Huffman table (jdhuff.c d_derived_tbl), 0x5d4 bytes */
typedef struct {
    unsigned char bits[17];
    unsigned char huffval[256];
} JPGHUFF;

typedef struct {
    long mincode[17];
    long maxcode[18];
    int valptr[17];
    int look_nbits[256];
    unsigned char look_sym[256];
    JPGHUFF *pub;
} JPGDTBL;

/* the zigzag order of the coefficients (IJG jpeg_natural_order) */
int g_jpgNaturalOrder[64] = { /* 0x4b9b50 */
    0, 1, 8, 16, 9, 2, 3, 10,
    17, 24, 32, 25, 18, 11, 4, 5,
    12, 19, 26, 33, 40, 48, 41, 34,
    27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36,
    29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46,
    53, 60, 61, 54, 47, 55, 62, 63
};

int g_jpgCbB[256];              /* 0x5fbc50 */
long g_jpgCbG[256];             /* 0x5fc050 */
int g_jpgInited;                /* 0x5fc450 */
long g_jpgCrG[256];             /* 0x5fc454 */
int g_jpgCrR[256];              /* 0x5fc854 */
unsigned char g_jpgRange[0x580];        /* 0x5fcc54 */
unsigned char *g_jpgRangeLimit;         /* 0x5fd1d4 */

/* 0x48b540: the YCbCr->RGB tables (IJG build_ycc_rgb_table). */
void jpg_BuildYccRgbTable(void)
{
    int i;
    long x;

    for (i = 0, x = -128; i < 256; i++, x++) {
        g_jpgCrR[i] = (int)((91881 * x + 32768) >> 16);
        g_jpgCbB[i] = (int)((116130 * x + 32768) >> 16);
        g_jpgCrG[i] = -46802 * x;
        g_jpgCbG[i] = -22554 * x + 32768;
    }
}

/* 0x48b600: the range limit table (IJG prepare_range_limit_table). */
void jpg_PrepareRangeLimitTable(void)
{
    int i;
    unsigned char *table;

    table = g_jpgRange;
    memset(table, 0, 256);
    for (i = 0, table += 256; i < 256; i++, table++)
        *table = (unsigned char)i;
    memset(table, 255, 384);
    memset(table + 384, 0, 384);
    memcpy(table + 768, g_jpgRange + 256, 128);
    g_jpgRangeLimit = g_jpgRange + 256;
}

/* 0x48b6e0: the inverse DCT of one block into ints (IJG jpeg_idct_islow).
 * RETAIL BUG: the column pass reads coefficient 54 in place of 48
 * (DCTSIZE*6) for z3. */
void jpg_IdctIslow(unsigned short *quant, short *coef, int *out)
{
    int workspace[64];
    int *outptr;
    unsigned short *quantptr;
    unsigned char *range_limit;
    short *inptr;
    int *wsptr;
    int ctr;
    int mask;
    long z1, z2, z3, z4, z5;
    long tmp0, tmp1, tmp2, tmp3;
    long tmp10, tmp11, tmp12, tmp13;

    inptr = coef;
    wsptr = workspace;
    quantptr = quant;
    range_limit = g_jpgRange + 256 + 128;
    mask = 0x3ff;
    for (ctr = 0; ctr < 8; ctr++) {
        if ((inptr[8] | inptr[16] | inptr[24] | inptr[32] | inptr[40] | inptr[48] | inptr[56]) == 0) {
            int dcval = (inptr[0] * quantptr[0]) << 2;

            wsptr[0] = dcval;
            wsptr[8] = dcval;
            wsptr[16] = dcval;
            wsptr[24] = dcval;
            wsptr[32] = dcval;
            wsptr[40] = dcval;
            wsptr[48] = dcval;
            wsptr[56] = dcval;
            inptr++;
            quantptr++;
            wsptr++;
            continue;
        }

        z2 = inptr[16] * quantptr[16];
        z3 = inptr[54] * quantptr[54];
        z1 = (z2 + z3) * 4433;
        tmp2 = z1 + z3 * -15137;
        tmp3 = z1 + z2 * 6270;

        z2 = inptr[0] * quantptr[0];
        z3 = inptr[32] * quantptr[32];
        tmp0 = (z2 + z3) << 13;
        tmp1 = (z2 - z3) << 13;
        tmp10 = tmp0 + tmp3;
        tmp13 = tmp0 - tmp3;
        tmp11 = tmp1 + tmp2;
        tmp12 = tmp1 - tmp2;

        tmp0 = inptr[56] * quantptr[56];
        tmp1 = inptr[40] * quantptr[40];
        tmp2 = inptr[24] * quantptr[24];
        tmp3 = inptr[8] * quantptr[8];
        z1 = tmp0 + tmp3;
        z2 = tmp1 + tmp2;
        z3 = tmp0 + tmp2;
        z4 = tmp1 + tmp3;
        z5 = (z3 + z4) * 9633;
        tmp0 = tmp0 * 2446;
        tmp1 = tmp1 * 16819;
        tmp2 = tmp2 * 25172;
        tmp3 = tmp3 * 12299;
        z1 = z1 * -7373;
        z2 = z2 * -20995;
        z3 = z3 * -16069;
        z4 = z4 * -3196;
        z3 += z5;
        z4 += z5;
        tmp0 += z1 + z3;
        tmp1 += z2 + z4;
        tmp2 += z2 + z3;
        tmp3 += z1 + z4;

        wsptr[0] = (int)((tmp10 + tmp3 + 1024) >> 11);
        wsptr[56] = (int)((tmp10 - tmp3 + 1024) >> 11);
        wsptr[8] = (int)((tmp11 + tmp2 + 1024) >> 11);
        wsptr[48] = (int)((tmp11 - tmp2 + 1024) >> 11);
        wsptr[16] = (int)((tmp12 + tmp1 + 1024) >> 11);
        wsptr[40] = (int)((tmp12 - tmp1 + 1024) >> 11);
        wsptr[24] = (int)((tmp13 + tmp0 + 1024) >> 11);
        wsptr[32] = (int)((tmp13 - tmp0 + 1024) >> 11);
        inptr++;
        quantptr++;
        wsptr++;
    }

    outptr = out;
    wsptr = workspace;
    for (ctr = 0; ctr < 8; ctr++, wsptr += 8, outptr += 8) {
        z2 = wsptr[2];
        z3 = wsptr[6];
        z1 = (z2 + z3) * 4433;
        tmp2 = z1 + z3 * -15137;
        tmp3 = z1 + z2 * 6270;

        tmp0 = (wsptr[0] + wsptr[4]) << 13;
        tmp1 = (wsptr[0] - wsptr[4]) << 13;
        tmp10 = tmp0 + tmp3;
        tmp13 = tmp0 - tmp3;
        tmp11 = tmp1 + tmp2;
        tmp12 = tmp1 - tmp2;

        tmp0 = wsptr[7];
        tmp1 = wsptr[5];
        tmp2 = wsptr[3];
        tmp3 = wsptr[1];
        z1 = tmp0 + tmp3;
        z2 = tmp1 + tmp2;
        z3 = tmp0 + tmp2;
        z4 = tmp1 + tmp3;
        z5 = (z3 + z4) * 9633;
        tmp0 = tmp0 * 2446;
        tmp1 = tmp1 * 16819;
        tmp2 = tmp2 * 25172;
        tmp3 = tmp3 * 12299;
        z1 = z1 * -7373;
        z2 = z2 * -20995;
        z3 = z3 * -16069;
        z4 = z4 * -3196;
        z3 += z5;
        z4 += z5;
        tmp0 += z1 + z3;
        tmp1 += z2 + z4;
        tmp2 += z2 + z3;
        tmp3 += z1 + z4;

        outptr[0] = range_limit[(int)((tmp10 + tmp3 + 0x20000) >> 18) & mask];
        outptr[7] = range_limit[(int)((tmp10 - tmp3 + 0x20000) >> 18) & mask];
        outptr[1] = range_limit[(int)((tmp11 + tmp2 + 0x20000) >> 18) & mask];
        outptr[6] = range_limit[(int)((tmp11 - tmp2 + 0x20000) >> 18) & mask];
        outptr[2] = range_limit[(int)((tmp12 + tmp1 + 0x20000) >> 18) & mask];
        outptr[5] = range_limit[(int)((tmp12 - tmp1 + 0x20000) >> 18) & mask];
        outptr[3] = range_limit[(int)((tmp13 + tmp0 + 0x20000) >> 18) & mask];
        outptr[4] = range_limit[(int)((tmp13 - tmp0 + 0x20000) >> 18) & mask];
    }
}

/* 0x48c170: the derived Huffman table (IJG jpeg_make_d_derived_tbl). */
void jpg_MakeDerivedTbl(JPGHUFF *htbl, JPGDTBL *dtbl)
{
    int p, l, i, si;
    int lookbits, ctr;
    char huffsize[257];
    unsigned int huffcode[257];
    unsigned int code;

    dtbl->pub = htbl;
    p = 0;
    for (l = 1; l < 17; l++) {
        for (i = 1; i <= (int)htbl->bits[l]; i++)
            huffsize[p++] = (char)l;
    }
    huffsize[p] = 0;

    code = 0;
    p = 0;
    for (si = huffsize[0]; huffsize[p]; code <<= 1, si++) {
        while (((int)huffsize[p]) == si) {
            huffcode[p++] = code;
            code++;
        }
    }

    p = 0;
    for (l = 1; l < 17; l++) {
        if (htbl->bits[l]) {
            dtbl->valptr[l] = p;
            dtbl->mincode[l] = huffcode[p];
            p += htbl->bits[l];
            dtbl->maxcode[l] = huffcode[p - 1];
        } else {
            dtbl->maxcode[l] = -1;
        }
    }
    dtbl->maxcode[17] = 0xfffffL;

    memset(dtbl->look_nbits, 0, sizeof(dtbl->look_nbits));
    p = 0;
    for (l = 1; l <= 8; l++) {
        for (i = 1; i <= (int)htbl->bits[l]; i++, p++) {
            lookbits = huffcode[p] << (8 - l);
            for (ctr = 1 << (8 - l); ctr > 0; ctr--) {
                dtbl->look_nbits[lookbits] = l;
                dtbl->look_sym[lookbits] = htbl->huffval[p];
                lookbits++;
            }
        }
    }
}

/* one component of the frame and of the scan */
typedef struct {
    unsigned char id;
    unsigned char h;
    unsigned char v;
    unsigned char tq;
    unsigned char ac;
    unsigned char dc;
} JPGCOMP;

/* the state of the decoder, 0x3958 bytes */
typedef struct {
    unsigned char units;
    unsigned short xdensity;
    unsigned short ydensity;
    unsigned short qt[4][64];
    unsigned short restart_interval;
    unsigned short restarts_left;
    unsigned char precision;
    unsigned short height;
    unsigned short width;
    unsigned char ncomps;
    unsigned char ns;
    JPGCOMP comp[4];
    JPGHUFF ac_huff[4];
    JPGHUFF dc_huff[4];
    JPGDTBL ac_dtbl[4];
    JPGDTBL dc_dtbl[4];
    unsigned char maxh;
    unsigned char maxv;
    unsigned char mcux;
    unsigned char mcuy;
} JPGINFO;

#define GETBYTE(v) if (len > 0) { v = *buf++; seglen--; len--; } else goto done
#define GETBYTES(p, n) if (len >= (n)) { memcpy(p, buf, n); buf += (n); seglen -= (n); len -= (n); } else goto done
#define JPG_ERROR(msg) { JPG_CHECK(0, msg); goto done; }

/* Fills the bit buffer (IJG jpeg_fill_bit_buffer). */
#define FILLBITS(nbits) \
    if (len > 0) { \
        while (bits_left < 25 && len > 0) { \
            unsigned char c; \
            if (marker && bits_left >= (unsigned int)(nbits)) \
                break; \
            c = *buf++; \
            len--; \
            if (c == 0xff) { \
                while (c == 0xff) { \
                    c = *buf++; \
                    len--; \
                } \
                if (c == 0) \
                    c = 0xff; \
                else { \
                    marker = c; \
                    if (bits_left >= (unsigned int)(nbits)) \
                        break; \
                } \
            } \
            get_buffer = (get_buffer << 8) | c; \
            bits_left += 8; \
        } \
    } else goto done

#define CHECKBITS(nbits) if (bits_left < (unsigned int)(nbits)) { FILLBITS(nbits); }

/* Decodes one Huffman symbol (IJG HUFF_DECODE and jpeg_huff_decode). */
#define HUFF_DECODE(result, tbl, slowlabel) \
{ \
    int nb, look; \
    if (bits_left < 8) { \
        FILLBITS(0); \
        if (bits_left < 8) { \
            nb = 1; \
            goto slowlabel; \
        } \
    } \
    look = (get_buffer >> (bits_left - 8)) & 0xff; \
    if ((nb = (tbl).look_nbits[look]) != 0) { \
        result = (tbl).look_sym[look]; \
        bits_left -= nb; \
    } else { \
        nb = 9; \
slowlabel: \
        { \
            int bit, l, code; \
            l = nb; \
            CHECKBITS(l); \
            bits_left -= l; \
            code = (get_buffer >> bits_left) & ((1 << l) - 1); \
            while (code > (tbl).maxcode[l]) { \
                CHECKBITS(1); \
                bits_left -= 1; \
                bit = (get_buffer >> bits_left) & 1; \
                code = (code << 1) | bit; \
                l++; \
            } \
            if (l > 16) { \
                JPG_CHECK(0, "Got bad Huffman code in HuffDecode"); \
                result = 0; \
            } else \
                result = (tbl).pub->huffval[(tbl).valptr[l] + (code - (tbl).mincode[l])]; \
        } \
    } \
}

#define GETWORD(v) if (len > 1) { v = (unsigned short)(buf[0] << 8) | buf[1]; buf += 2; len -= 2; seglen -= 2; } else goto done
#define SKIP(n) if (len >= (n)) { buf += (n); seglen -= (n); len -= (n); } else goto done



























































































































































































































/* 0x48c400: the size of a JFIF image. Returns 1 when it finds the SOF0
 * marker after the APP0 "JFIF" marker. RETAIL BUG: SKIP(seglen) sets
 * seglen to 0 before it takes it from len. */
int jpg_GetDimensions(unsigned char *buf, int len, int *width, int *height)
{
    unsigned char c;
    int jfif;
    int seglen;

    JPG_CHECK(buf, "Cannot pass NULL source buffer to jpg_GetDimensions");
    JPG_CHECK(len > 0, "Cannot pass <= 0 source buflen to jpg_GetDimensions");
    JPG_CHECK(width, "Cannot pass NULL source width  to jpg_GetDimensions");
    JPG_CHECK(height, "Cannot pass NULL source height to jpg_GetDimensions");
    jfif = 0;
    *width = 0;
    *height = 0;
    if (!g_jpgInited) {
        jpg_PrepareRangeLimitTable();
        jpg_BuildYccRgbTable();
        g_jpgInited = 1;
    }
    for (;;) {
        while (len > 0) {
            len--;
            if (*buf++ == 0xff)
                break;
        }
        if (len > 0) {
            c = *buf++;
            len--;
        } else
            goto done;
        switch (c) {
        case 0xd8:
            break;
        case 0xe0:
            GETWORD(seglen);
            if (strncmp((char *)buf, "JFIF", 4))
                goto done;
            jfif = 1;
            break;
        case 0xc0:
            if (jfif) {
                GETWORD(seglen);
                SKIP(1);
                GETWORD(*height);
                GETWORD(*width);
                return 1;
            }
            break;
        default:
            GETWORD(seglen);
            SKIP(seglen);
            break;
        }
    }
done:
    return 0;
}
















/* 0x48c7d0: decodes a baseline JFIF image into 0x00RRGGBB pixels. With
 * alloc, it allocates *dest and returns the size; else the size must be
 * *width x *height. Returns 1 at the EOI marker. RETAIL BUG: the chroma
 * samples use the factors of component 1 for both chroma components, and
 * the block indices of the chroma are crossed (h with the row, v with the
 * column); it is correct for 1x1 chroma only. */
int jpg_JPGToRGB(unsigned char *buf, int len, int *width, int *height, unsigned long **dest, int alloc)
{
    unsigned char c;
    int seglen;
    int pq, tq, i, v, h;
    int s, val, x, ac, r, y;
    JPGCOMP *comp;
    unsigned char bits[17];
    unsigned char huffval[256];
    int count, k;
    JPGHUFF *htbl; JPGDTBL *dtbl;
    int mcu, x0, y0, Y, cb, cr;
    unsigned char R, G, B;
    JPGINFO info;
    unsigned char cv, ch;
    int last_dc[3];
    short block[64];
    int mcubuf[4][4][3][8][8];
    int idct[64];
    int hs[3], vs[3];
    unsigned int bits_left, get_buffer, marker;

    JPG_CHECK(buf, "Cannot pass NULL source buffer to jpg_JPGToRGB");
    JPG_CHECK(len > 0, "Cannot pass <= 0 source buflen to jpg_JPGToRGB");
    JPG_CHECK(width, "Cannot pass NULL source width  to jpg_JPGToRGB");
    JPG_CHECK(height, "Cannot pass NULL source height to jpg_JPGToRGB");
    JPG_CHECK(dest, "Cannot pass NULL dest   buffer to jpg_JPGToRGB");
    if (!g_jpgInited) {
        jpg_PrepareRangeLimitTable();
        jpg_BuildYccRgbTable();
        g_jpgInited = 1;
    }
    if (alloc) {
        *width = 0;
        *height = 0;
        *dest = 0;
    }
    bits_left = 0;
    get_buffer = 0;
    marker = 0;
    memset(&info, 0, sizeof(info));








    /* Each segment starts with 0xff and a marker byte. The decoder reads
     * the segments until the EOI marker (0xd9) or an error. */
    for (;;) {
        while (len > 0) {
            len--;
            if (*buf++ == 0xff)
                break;
        }
        if (len > 0) {
            c = *buf++;
            len--;
        } else
            goto done;
        switch (c) {
        case 0xd8:
            break;
        case 0xe0:
            GETWORD(seglen);
            if (strncmp((char *)buf, "JFIF", 4))
                JPG_ERROR("Could not find \"JFIF\" marker in JFIF M_APP0");





            /* "JFIF\0", then the version (1.xx) */
            SKIP(5);
            GETBYTE(c);
            if (c != 1)
                JPG_ERROR("Got invalid version number in JFIF M_APP0");
            SKIP(1);
            GETBYTE(info.units);
            GETWORD(info.xdensity);
            GETWORD(info.ydensity);
            SKIP(seglen);
            break;




        /* DQT: one or more tables, each with Pq:Tq and 64 values in the
         * zigzag order (Pq 0: 8 bits, Pq 1: 16 bits). */
        case 0xdb:
            GETWORD(seglen);
            while (seglen > 0) {
                if (len > 0) {
                    pq = (unsigned char)(*buf >> 4);
                    tq = (unsigned char)(*buf & 0x0f);
                    buf++;
                    seglen--;
                    len--;
                } else
                    goto done;
                if (tq >= 4)
                    JPG_ERROR("Got invalid Quantization Table count in JFIF M_DQT");
                if (pq) {
                    for (i = 0; i < 64; i++)
                        GETWORD(info.qt[tq][g_jpgNaturalOrder[i]]);
                } else {
                    for (i = 0; i < 64; i++)
                        GETBYTE(info.qt[tq][g_jpgNaturalOrder[i]]);
                }
            }
            break;















        /* SOF0: a baseline frame: the precision, the height, the width
         * and for each component its id, H:V and Tq. */
        case 0xc0:
            GETWORD(seglen);
            GETBYTE(info.precision);
            GETWORD(info.height);
            GETWORD(info.width);
            GETBYTE(info.ncomps);
            if (info.height <= 0 || info.width <= 0 || info.ncomps <= 0
                || (!alloc && (info.width != *width || info.height != *height)))
                JPG_ERROR("Invalid or insufficient information in JFIF M_SOF0");
            info.maxh = 1;
            info.maxv = 1;
            for (i = 0; i < info.ncomps; i++) {
                comp = &info.comp[i];
                GETBYTE(comp->id);
                if (len > 0) {
                    comp->h = *buf >> 4;
                    comp->v = *buf & 0x0f;
                    buf++;
                    seglen--;
                    len--;
                } else
                    goto done;




                if (comp->h <= 0 || comp->h > 4 || comp->v <= 0 || comp->v > 4)
                    JPG_ERROR("Got invalid H/V Sample Factor in JFIF M_SOF0");
                if (comp->h > info.maxh)
                    info.maxh = comp->h;
                if (comp->v > info.maxv)
                    info.maxv = comp->v;
                GETBYTE(comp->tq);
            }
            for (i = 0; i < info.ncomps; i++) {
                hs[i] = info.maxh / info.comp[i].h;
                vs[i] = info.maxv / info.comp[i].v;
            }
            info.mcux = (info.width - 1) / (info.maxh * 8) + 1;
            info.mcuy = (info.height - 1) / (info.maxv * 8) + 1;
            break;
        case 0xc1:
        case 0xc2:
        case 0xc3:
        case 0xc5:
        case 0xc6:
        case 0xc7:
        case 0xc9:
        case 0xca:
        case 0xcb:
        case 0xcd:
        case 0xce:
            goto done;
        /* SOF1..SOF15: not baseline, not supported */























        /* DHT: one or more tables, each with Tc:Th, the 16 counts of
         * the code lengths and the symbols. */
        case 0xc4:
            GETWORD(seglen);
            while (seglen > 0) {
                GETBYTE(k);
                memset(bits, 0, 17);
                memset(huffval, 0, 256);
                bits[0] = 0;
                count = 0;
                for (i = 1; i < 17; i++) {
                    GETBYTE(bits[i]);
                    count += bits[i];
                }
                if (count > 256)
                    JPG_ERROR("Got invalid Huffman Table bit count in JFIF M_DHT");
                GETBYTES(huffval, count);










                /* Tc 1: an AC table, Tc 0: a DC table */
                if (k & 0x10) {
                    k ^= 0x10;
                    htbl = info.ac_huff;
                    dtbl = info.ac_dtbl;
                } else {
                    htbl = info.dc_huff;
                    dtbl = info.dc_dtbl;
                }
                if (k < 0 || k >= 4)
                    JPG_ERROR("Got bad Huffman Table index in JFIF DHT segment");
                htbl += k;
                dtbl += k;
                memcpy(htbl->bits, bits, 17);
                memcpy(htbl->huffval, huffval, 256);
                jpg_MakeDerivedTbl(htbl, dtbl);
            }
            break;







        /* SOS: the scan: for each component its id and Td:Ta, then
         * the entropy-coded data of all the MCUs. */
        case 0xda:
            GETWORD(seglen);
            GETBYTE(info.ns);
            if (info.ns < 1 || info.ns > 4)
                JPG_ERROR("Got invalid scan component count in JFIF M_SOS");






            for (i = 0; i < info.ns; i++) {
                GETBYTE(c);
                if (c != info.comp[i].id)
                    JPG_ERROR("Got out-of-order AC/DC Table Number in JFIF SOS");
                if (len > 0) {
                    info.comp[i].dc = *buf >> 4;
                    info.comp[i].ac = *buf & 0x0f;
                    buf++;
                    seglen--;
                    len--;
                } else
                    goto done;
            }
            SKIP(seglen);
            memset(last_dc, 0, sizeof(last_dc));
            if (alloc)
                *dest = malloc(info.width * info.height * 4);
























            /* the MCUs: each has maxh x maxv blocks of 8x8 pixels */
            for (mcu = 0;; mcu++) {
                if (info.restart_interval && !info.restarts_left && !marker) {
                    while (len > 0) {
                        len--;
                        if (*buf++ == 0xff)
                            break;
                    }
                    if (len > 0) {
                        marker = *buf++;
                        len--;
                    } else
                        goto done;
                }
                if (marker) {
                    switch (marker) {
                    case 0xd0:
                    case 0xd1:
                    case 0xd2:
                    case 0xd3:
                    case 0xd4:
                    case 0xd5:
                    case 0xd6:
                    case 0xd7:
                        if (info.restart_interval && !info.restarts_left) {
                            bits_left = 0;
                            info.restarts_left = info.restart_interval;
                            memset(last_dc, 0, sizeof(last_dc));
                        } else {
                            JPG_CHECK(info.restart_interval, "Got M_RST in non-DRI image?");

                            JPG_CHECK(!info.restarts_left, "Got M_RST with MCUs left");
                            goto done;
                        }
                        break;





                    case 0xd9:
                        goto eoi;
                    default:
                        JPG_ERROR("Unhandled marker in JPG data stream");
                    }
                    marker = 0;
                }








                /* decode the blocks of each component */
                for (i = 0; i < info.ncomps; i++) {
                    for (v = 0; v < info.comp[i].v; v++) {
                        for (h = 0; h < info.comp[i].h; h++) {
                            HUFF_DECODE(s, info.dc_dtbl[info.comp[i].dc], dcslow);
                            CHECKBITS(s);
                            bits_left -= s;
                            val = (get_buffer >> bits_left) & ((1 << s) - 1);
                            if (val < (1 << (s - 1)))
                                val += (-1 << s) + 1;
                            memset(block, 0, sizeof(block));
                            block[0] = val + last_dc[i];
                            last_dc[i] = block[0];




                            /* the AC coefficients */
                            for (k = 1; k < 64; k++) {
                                HUFF_DECODE(ac, info.ac_dtbl[info.comp[i].ac], acslow);
                                r = ac >> 4;
                                ac &= 15;
                                if (ac) {
                                    CHECKBITS(ac);
                                    bits_left -= ac;
                                    val = (get_buffer >> bits_left) & ((1 << ac) - 1);
                                    if (val < (1 << (ac - 1)))
                                        val += (-1 << ac) + 1;
                                    k += r;
                                    block[g_jpgNaturalOrder[k]] = val;
                                } else {
                                    if (r != 15)
                                        break;
                                    k += r;
                                }
                            }
                            jpg_IdctIslow(info.qt[info.comp[i].tq], block, idct);
                            for (x = 0; x < 8; x++)
                                for (y = 0; y < 8; y++)
                                    mcubuf[v][h][i][x][y] = idct[x + y * 8];
                        }
                    }
                }
                for (i = 0; i < info.maxv; i++) {
                    y0 = (mcu / info.mcux) * (info.maxv * 8) + i * 8;
                    for (v = 0; v < info.maxh; v++) {
                        x0 = (mcu % info.mcux) * (info.maxh * 8) + v * 8;
                        for (h = 0; h < 8; h++) {
                            for (x = 0; x < 8; x++) {
                                if (x0 + x < info.width && y0 + h < info.height) {
                                    Y = mcubuf[i][v][0][x][h];
                                    cv = v >= info.comp[1].h ? info.comp[1].h - 1 : v;
                                    ch = h >= info.comp[1].v ? info.comp[1].v - 1 : h;
                                    cb = mcubuf[cv][ch][1][(x + v * 8) / hs[1]][(h + i * 8) / vs[1]];
                                    cv = v >= info.comp[2].h ? info.comp[2].h - 1 : v;
                                    ch = h >= info.comp[2].v ? info.comp[2].v - 1 : h;
                                    cr = mcubuf[cv][ch][2][(x + v * 8) / hs[1]][(h + i * 8) / vs[1]];
                                    R = g_jpgRangeLimit[Y + g_jpgCrR[cr]];
                                    G = g_jpgRangeLimit[Y + (int)((g_jpgCbG[cb] + g_jpgCrG[cr]) >> 16)];
                                    B = g_jpgRangeLimit[Y + g_jpgCbB[cb]];
                                    (*dest + (y0 + h) * info.width)[x0 + x] = B | (G << 8) | (R << 16);
                                }
                            }
                        }
                    }
                }
                info.restarts_left--;
            }





































        /* DRI: the restart interval in MCUs */
        case 0xdd:
            GETWORD(seglen);
            JPG_CHECK(seglen == 2, "Got bad M_DRI length in JFIF header");
            GETWORD(info.restart_interval);
            info.restarts_left = info.restart_interval;
            break;
        case 0xd9:
            goto eoi;
        default:
            GETWORD(seglen);
            SKIP(seglen);
            break;
        }
    }
done:
    if (alloc && *dest)
        free(*dest);
    return 0;
eoi:
    *width = info.width;
    *height = info.height;
    return 1;
}
