/* draw.cpp -- IBrowse.dll: the drawing primitives of 32-bit pictures:
 * the copies, the glyph copies, the fills, the frames and the arrows.
 * 0x100128f0..0x100137b3 in the retail DLL.
 */
#include "ibrowse.h"

/* the colours from the background to the text colour (ib_BlitGlyphAA) */
#define IBMIN(a, b) ((a) < (b) ? (a) : (b))

static unsigned long s_blend[256];      /* 0x10047c48 */
static unsigned long s_bg;              /* 0x10048048 */
static unsigned long s_color;           /* 0x1004804c */

/* 0x100128f0: copy a part of a picture */
int ib_Blit(int pitch, void *pixels, RECT *rc, RECT *clip, int srcpitch, void *src, RECT *srcrc)
{
    RECT r;
    int h = IBMIN(rc->bottom - rc->top, srcrc->bottom - srcrc->top);
    int w = IBMIN(rc->right - rc->left, srcrc->right - srcrc->left);
    SetRect(&r, rc->left, rc->top, rc->left + w, rc->top + h);
    IntersectRect(&r, &r, clip);
    char *s0;
    if (r.top > rc->top)
        s0 = (r.top - rc->top) * srcpitch + (char *)src;
    else
        s0 = (char *)src;
    char *d = (char *)pixels + r.top * pitch + r.left * 4;
    char *s = s0 + srcrc->top * srcpitch + srcrc->left * 4;
    for (int y = r.top; y < r.bottom; y++)
    {
        memcpy(d, s, (r.right - r.left) * 4);
        d += pitch;
        s += srcpitch;
    }
    return 0;
}

/* 0x100129f0: draw the pixels of a glyph that are not the key colour */
int ib_BlitGlyph(int pitch, void *pixels, RECT *rc, RECT *clip, int srcpitch, void *src,
                 RECT *srcrc, unsigned long key, unsigned long color)
{
    RECT r;
    int h = IBMIN(rc->bottom - rc->top, srcrc->bottom - srcrc->top);
    int w = IBMIN(rc->right - rc->left, srcrc->right - srcrc->left);
    SetRect(&r, rc->left, rc->top, rc->left + w, rc->top + h);
    IntersectRect(&r, &r, clip);
    char *s0;
    if (r.top > rc->top)
        s0 = (r.top - rc->top) * srcpitch + (char *)src;
    else
        s0 = (char *)src;
    char *d = (char *)pixels + r.top * pitch + r.left * 4;
    char *s = s0 + srcrc->top * srcpitch + srcrc->left * 4;
    for (int y = r.top; y < r.bottom; y++)
    {
        unsigned long *sp = (unsigned long *)s;
        unsigned long *dp = (unsigned long *)d;
        for (int x = r.left; x < r.right; x++)
        {
            if (*sp != key)
                *dp = color;
            sp++;
            dp++;
        }
        d += pitch;
        s += srcpitch;
    }
    return 0;
}

/* 0x10012b10: draw an antialiased glyph. The glyph pixels are the levels
 * from the background to the colour. The background is the first pixel
 * of the destination. */
int ib_BlitGlyphAA(int pitch, void *pixels, RECT *rc, RECT *clip, int srcpitch, void *src,
                   RECT *srcrc, unsigned long key, unsigned long color)
{
    RECT r;
    int h = IBMIN(rc->bottom - rc->top, srcrc->bottom - srcrc->top);
    int w = IBMIN(rc->right - rc->left, srcrc->right - srcrc->left);
    SetRect(&r, rc->left, rc->top, rc->left + w, rc->top + h);
    IntersectRect(&r, &r, clip);
    char *s0;
    if (r.top > rc->top)
        s0 = (r.top - rc->top) * srcpitch + (char *)src;
    else
        s0 = (char *)src;
    unsigned long *d = (unsigned long *)((char *)pixels + r.top * pitch + r.left * 4);
    if (s_color != color || s_bg != *d)
    {
        s_bg = *d;
        s_color = color;
        for (unsigned i = 0; i < 256; i++)
        {
            s_blend[i] = ((((*d >> 16) & 0xff) * (255 - i) + ((color >> 16) & 0xff) * i) / 255 << 16)
                       | ((((*d >> 8) & 0xff) * (255 - i) + ((color >> 8) & 0xff) * i) / 255 << 8)
                       | (((*d & 0xff) * (255 - i) + (color & 0xff) * i) / 255);
        }
    }
    char *dl = (char *)d;
    char *s = s0 + srcrc->top * srcpitch + srcrc->left * 4;
    for (int y = r.top; y < r.bottom; y++)
    {
        unsigned long *sp = (unsigned long *)s;
        unsigned long *dp = (unsigned long *)dl;
        for (int x = r.left; x < r.right; x++)
        {
            if (*sp != key)
                *dp = s_blend[*sp & 0xff];
            sp++;
            dp++;
        }
        dl += pitch;
        s += srcpitch;
    }
    return 0;
}

/* 0x10012f00: written in assembly (the frame and the `mul` show it) */
int ib_FillRect(int pitch, void *pixels, RECT *rc, RECT *clip, unsigned long color)
{
    RECT r;
    IntersectRect(&r, rc, clip);
    __asm
    {
        mov eax, r.top
        mov ebx, pitch
        mul ebx
        mov ebx, r.left
        shl ebx, 2
        add eax, ebx
        mov ebx, color
        xchg eax, ebx
        mov edx, r.bottom
        sub edx, r.top
        je done
    row:
        mov edi, pixels
        add edi, ebx
        mov ecx, r.right
        sub ecx, r.left
        rep stosd
        add ebx, pitch
        dec edx
        jne row
    done:
    }
    return 0;
}

/* 0x10012f60: invert the colour bits of a rectangle */
int ib_FillRect2(int pitch, void *pixels, RECT *rc, RECT *clip, unsigned long color)
{
    RECT r;
    IntersectRect(&r, rc, clip);
    unsigned long *row = (unsigned long *)(r.top * pitch + r.left * 4 + (char *)pixels);
    for (int y = r.top; y < r.bottom; y++)
    {
        unsigned long *p = row;
        for (int x = r.left; x < r.right; x++)
            *p++ ^= color;
        row = (unsigned long *)((char *)row + pitch);
    }
    return 0;
}

/* 0x10012fe0: a dotted frame (two dots on, two dots off) */
int ib_FocusRect(int pitch, void *pixels, RECT *rc, RECT *clip, unsigned long color)
{
    RECT r;
    int k;
    if (!IntersectRect(&r, clip, rc))
        return 0;
    unsigned long *row = (unsigned long *)((char *)pixels + rc->top * pitch + rc->left * 4);
    for (int y = rc->top; y < rc->bottom; y++)
    {
        unsigned long *p;
        int x;
        if (y < rc->top + 1)
        {
            if (y >= clip->top && y < clip->bottom)
            {
                k = 2;
                p = row;
                for (x = rc->left; x < rc->right; x++)
                {
                    if (x >= clip->left && x < clip->right && k > 0)
                        *p = color;
                    if (--k < -1)
                        k = 2;
                    p++;
                }
            }
        }
        else if (y > rc->bottom - 2)
        {
            if (y >= clip->top && y < clip->bottom)
            {
                k = 2;
                p = row;
                for (x = rc->left; x < rc->right; x++)
                {
                    if (x >= clip->left && x < clip->right && k > 0)
                        *p = color;
                    if (--k < -1)
                        k = 2;
                    p++;
                }
            }
        }
        else if (y >= clip->top && y < clip->bottom)
        {
            p = row;
            for (x = rc->left; x < rc->left + 1; x++)
            {
                if (x >= clip->left && x < clip->right && k > 0)
                    *p = color;
                p++;
            }
            p += rc->right - rc->left - 2;
            for (x = rc->right - 1; x < rc->right; x++)
            {
                if (x >= clip->left && x < clip->right && k > 0)
                    *p = color;
                p++;
            }
            if (--k < -1)
                k = 2;
        }
        row = (unsigned long *)((char *)row + pitch);
    }
    return 0;
}

/* 0x10013180: a raised or sunken box: the light and the dark edges of
 * the given width around the face colour */
int ib_Frame3D(int pitch, void *pixels, RECT *rc, RECT *clip, unsigned long face,
               unsigned long hi, unsigned long lo, int width)
{
    RECT r;
    if (!IntersectRect(&r, clip, rc))
        return 0;
    unsigned long *row = (unsigned long *)((char *)pixels + rc->top * pitch + rc->left * 4);
    for (int y = rc->top; y < rc->bottom; y++)
    {
        unsigned long *p;
        int x;
        if (y < width + rc->top)
        {
            if (y >= clip->top && y < clip->bottom)
            {
                p = row;
                for (x = rc->left; x < rc->right - y + rc->top; x++)
                {
                    if (x >= clip->left && x < clip->right)
                        *p = hi;
                    p++;
                }
                for (x = rc->right - y + rc->top; x < rc->right; x++)
                {
                    if (x >= clip->left && x < clip->right)
                        *p = lo;
                    p++;
                }
            }
        }
        else if (y > rc->bottom - width - 1)
        {
            if (y >= clip->top && y < clip->bottom)
            {
                p = row;
                for (x = rc->left; x < rc->left - y - 1 + rc->bottom; x++)
                {
                    if (x >= clip->left && x < clip->right)
                        *p = hi;
                    p++;
                }
                for (x = rc->left - y - 1 + rc->bottom; x < rc->right; x++)
                {
                    if (x >= clip->left && x < clip->right)
                        *p = lo;
                    p++;
                }
            }
        }
        else if (y >= clip->top && y < clip->bottom)
        {
            p = row;
            for (x = rc->left; x < rc->left + width; x++)
            {
                if (x >= clip->left && x < clip->right)
                    *p = hi;
                p++;
            }
            for (x = rc->left + width; x < rc->right - width; x++)
            {
                if (x >= clip->left && x < clip->right)
                    *p = face;
                p++;
            }
            for (x = rc->right - width; x < rc->right; x++)
            {
                if (x >= clip->left && x < clip->right)
                    *p = lo;
                p++;
            }
        }
        row = (unsigned long *)((char *)row + pitch);
    }
    return 0;
}

/* 0x10013390: the edges of ib_Frame3D without the face (the frame of a
 * table) */
int ib_Frame3DEdge(int pitch, void *pixels, RECT *rc, RECT *clip,
                   unsigned long hi, unsigned long lo, int width)
{
    RECT r;
    if (!IntersectRect(&r, clip, rc))
        return 0;
    unsigned long *row = (unsigned long *)((char *)pixels + rc->top * pitch + rc->left * 4);
    for (int y = rc->top; y < rc->bottom; y++)
    {
        unsigned long *p;
        int x;
        if (y < width + rc->top)
        {
            if (y >= clip->top && y < clip->bottom)
            {
                p = row;
                for (x = rc->left; x < rc->right - y + rc->top; x++)
                {
                    if (x >= clip->left && x < clip->right)
                        *p = hi;
                    p++;
                }
                for (x = rc->right - y + rc->top; x < rc->right; x++)
                {
                    if (x >= clip->left && x < clip->right)
                        *p = lo;
                    p++;
                }
            }
        }
        else if (y > rc->bottom - width - 1)
        {
            if (y >= clip->top && y < clip->bottom)
            {
                p = row;
                for (x = rc->left; x < rc->left - y - 1 + rc->bottom; x++)
                {
                    if (x >= clip->left && x < clip->right)
                        *p = hi;
                    p++;
                }
                for (x = rc->left - y - 1 + rc->bottom; x < rc->right; x++)
                {
                    if (x >= clip->left && x < clip->right)
                        *p = lo;
                    p++;
                }
            }
        }
        else if (y >= clip->top && y < clip->bottom)
        {
            p = row;
            for (x = rc->left; x < rc->left + width; x++)
            {
                if (x >= clip->left && x < clip->right)
                    *p = hi;
                p++;
            }
            p += rc->right - width * 2 - rc->left;
            for (x = rc->right - width; x < rc->right; x++)
            {
                if (x >= clip->left && x < clip->right)
                    *p = lo;
                p++;
            }
        }
        row = (unsigned long *)((char *)row + pitch);
    }
    return 0;
}

/* 0x10013580: a filled triangle that points up */
void ib_ArrowUp3D(int pitch, void *pixels, RECT *rc, RECT *clip, unsigned long color)
{
    int w = rc->right - rc->left;
    int n = 1;
    unsigned long *p = (unsigned long *)((char *)pixels + rc->top * pitch) + (w >> 1) + rc->left;
    for (int y = rc->top; y < rc->bottom; y++)
    {
        if (y >= clip->top && y < clip->bottom && n > 0)
        {
            for (int i = n; i; i--)
                *p++ = color;
        }
        n++;
        p += (pitch >> 2) - n;
        n++;
        if (n > w)
            return;
    }
}

/* 0x10013620: a filled triangle that points down */
void ib_ArrowDown3D(int pitch, void *pixels, RECT *rc, RECT *clip, unsigned long color)
{
    unsigned long *p = (unsigned long *)(rc->top * pitch + (char *)pixels) + rc->left;
    int w = rc->right - rc->left;
    int n = w % 2 - 1 + w;
    for (int y = rc->top; y < rc->bottom; y++)
    {
        if (y >= clip->top && y < clip->bottom && n > 0)
        {
            for (int i = n; i; i--)
                *p++ = color;
        }
        n--;
        p += (pitch >> 2) - n;
        n--;
    }
}

/* 0x100136b0: an inverted triangle that points up */
void ib_ArrowUp(int pitch, void *pixels, RECT *rc, RECT *clip)
{
    int w = rc->right - rc->left;
    int n = 1;
    unsigned long *p = (unsigned long *)((char *)pixels + rc->top * pitch) + (w >> 1) + rc->left;
    for (int y = rc->top; y < rc->bottom; y++)
    {
        if (y >= clip->top && y < clip->bottom && n > 0)
        {
            for (int i = n; i; i--)
                *p++ ^= 0xffffff;
        }
        n++;
        p += (pitch >> 2) - n;
        n++;
        if (n > w)
            return;
    }
}

/* 0x10013730: an inverted triangle that points down */
void ib_ArrowDown(int pitch, void *pixels, RECT *rc, RECT *clip)
{
    int w = rc->right - rc->left;
    unsigned long *p = (unsigned long *)((char *)pixels + rc->top * pitch) + rc->left;
    int n = w % 2 - 1 + w;
    for (int y = rc->top; y < rc->bottom; y++)
    {
        if (y >= clip->top && y < clip->bottom && n > 0)
        {
            for (int i = n; i; i--)
                *p++ ^= 0xffffff;
        }
        n--;
        p += (pitch >> 2) - n;
        n--;
    }
}
