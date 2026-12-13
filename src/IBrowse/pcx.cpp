/* pcx.cpp -- IBrowse.dll: the PCX decoder. It decodes the run-length
 * picture data of an 8-bit PCX file (version 5) into a bitmap.
 * 0x10017410..0x100174a1 in the retail DLL.
 */
#include "ibrowse.h"

/* the header of a PCX file */
typedef struct IBPCX
{
    unsigned char manufacturer;
    unsigned char version;
    unsigned char encoding;
    unsigned char bpp;
    unsigned short xmin, ymin, xmax, ymax;
    unsigned short hdpi, vdpi;
    unsigned char colormap[48];
    unsigned char reserved;
    unsigned char planes;
    unsigned short pitch;
    unsigned short palinfo;
    unsigned short hscreen, vscreen;
    unsigned char filler[54];
} IBPCX;

/* 0x10017410
 * NEAR (145 of 145 bytes): retail loads ymax before ymin and computes
 * next after the test of h (ours before it). Tried: the declarations in
 * other orders, next from bits, while (h), h != 0. The x++ in the copy
 * loop (not x += n) gives retail's inner loop. */
int ib_PcxDecode(const unsigned char *data, void *bits, int pitch)
{
    const IBPCX *hdr = (const IBPCX *)data;

    if (hdr->version != 5 || hdr->bpp != 8)
        return E_FAIL;

    int h = hdr->ymax - hdr->ymin + 1;
    const unsigned char *src = data + sizeof(IBPCX);
    unsigned char *dst = (unsigned char *)bits;
    unsigned char *next = dst + pitch;

    for (; h; h--) {
        for (unsigned x = 0; x < hdr->pitch; ) {
            unsigned char c = *src;
            unsigned n;
            if ((c & 0xc0) == 0xc0) {
                n = c & 0x3f;
                src++;
            } else
                n = 1;
            for (unsigned i = 0; i < n; i++) {
                *dst++ = *src;
                x++;
            }
            src++;
        }
        dst = next;
        next += pitch;
    }
    return 0;
}
