/* gdi32.c -- Linux: the part of GDI that the game uses, which is its way
 * of drawing the glyphs of its fonts (gfont.cpp): a memory DC, a 32-bit
 * DIB section, a TrueType font by its name, the extent of a character,
 * and the character drawn, white on black, smoothed. The fonts are drawn
 * by stb_truetype; a face name is found by fontconfig (Arial: Liberation
 * Sans, metrically the same), loaded at run time.
 *
 * As GDI: the text's cell starts at the point (TA_TOP | TA_LEFT); its
 * height is the font's ascent and descent (the OS/2 table's "win" ones,
 * as Windows); a negative font height is the size of the em in pixels;
 * the extent of a character is its advance. The pixels of a smoothed
 * glyph are the text colour times the coverage, the alpha byte 0. */
#include "user32_internal.h"

#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../third_party/stb_truetype.h"

enum { G_DC = 0x47444331, G_BITMAP, G_FONT, G_STOCK };

typedef struct {
    int kind;
    BYTE *bits;     /* top-down when height < 0, as the game asks */
    int width;
    int height;     /* rows, > 0 */
    int topdown;
    int bpp;
} gbitmap;

typedef struct {
    int kind;
    unsigned char *data;
    stbtt_fontinfo info;
    float scale;
    int ascent;     /* pixels */
    int descent;
    int bold;       /* the file has no bold: drawn twice, 1 pixel apart */
    int italic;     /* the file has no italic: sheared */
} gfont;

typedef struct {
    int kind;
    gbitmap *bitmap;
    gfont *font;
    COLORREF text;
    COLORREF back;
    UINT align;
} gdc;

static int is(void *p, int kind)
{
    return p && (uintptr_t)p > 0x10000 && *(int *)p == kind;
}

/* --- DCs and bitmaps --------------------------------------------------- */

HDC CreateCompatibleDC(HDC dc)
{
    gdc *d = (gdc *)calloc(1, sizeof(gdc));
    (void)dc;
    if (!d)
        return NULL;
    d->kind = G_DC;
    d->text = 0;
    d->back = 0xffffff;
    return (HDC)d;
}

BOOL DeleteDC(HDC dc)
{
    if (!is(dc, G_DC))
        return FALSE;
    ((gdc *)dc)->kind = 0;
    free(dc);
    return TRUE;
}

/* the screen's DC (GetDC): one, never freed */
static gdc s_ScreenDC = { G_DC, NULL, NULL, 0, 0xffffff, 0 };

HDC GetDC(HWND h)
{
    (void)h;
    return (HDC)&s_ScreenDC;
}

int ReleaseDC(HWND h, HDC dc)
{
    (void)h;
    return dc == (HDC)&s_ScreenDC;
}

HBITMAP CreateDIBSection(HDC dc, const BITMAPINFO *bi, UINT usage, void **bits, HANDLE sec, DWORD off)
{
    gbitmap *b;
    const BITMAPINFOHEADER *h = &bi->bmiHeader;
    size_t stride;
    (void)dc; (void)usage; (void)sec; (void)off;
    if (h->biBitCount != 32 || h->biCompression != BI_RGB || h->biWidth <= 0 || h->biHeight == 0)
        return NULL;    /* the game makes 32-bit RGB ones only */
    b = (gbitmap *)calloc(1, sizeof(*b));
    if (!b)
        return NULL;
    b->kind = G_BITMAP;
    b->width = h->biWidth;
    b->height = h->biHeight < 0 ? -h->biHeight : h->biHeight;
    b->topdown = h->biHeight < 0;
    b->bpp = 32;
    stride = (size_t)b->width * 4;
    b->bits = (BYTE *)calloc(stride, (size_t)b->height);
    if (!b->bits) {
        free(b);
        return NULL;
    }
    if (bits)
        *bits = b->bits;
    return (HBITMAP)b;
}

HGDIOBJ GetStockObject(int i)
{
    static int stock[32];
    if (i < 0 || i >= 32)
        return NULL;
    stock[i] = G_STOCK;
    return (HGDIOBJ)&stock[i];
}

HGDIOBJ SelectObject(HDC dc, HGDIOBJ o)
{
    gdc *d = (gdc *)dc;
    HGDIOBJ old = NULL;
    if (!is(dc, G_DC))
        return NULL;
    if (is(o, G_BITMAP)) {
        old = (HGDIOBJ)d->bitmap;
        d->bitmap = (gbitmap *)o;
    } else if (is(o, G_FONT)) {
        old = (HGDIOBJ)d->font;
        d->font = (gfont *)o;
    } else if (is(o, G_STOCK)) {
        old = o;
    }
    return old;
}

BOOL DeleteObject(HGDIOBJ o)
{
    if (is(o, G_BITMAP)) {
        gbitmap *b = (gbitmap *)o;
        free(b->bits);
        b->kind = 0;
        free(b);
        return TRUE;
    }
    if (is(o, G_FONT)) {
        gfont *f = (gfont *)o;
        free(f->data);
        f->kind = 0;
        free(f);
        return TRUE;
    }
    return is(o, G_STOCK);
}

int GetDeviceCaps(HDC dc, int index)
{
    (void)dc;
    switch (index) {
    case LOGPIXELSY: return 96;
    case 88: return 96;     /* LOGPIXELSX */
    case BITSPIXEL: return 32;
    case 14: return 1;      /* PLANES */
    case 8: return GetSystemMetrics(SM_CXSCREEN);   /* HORZRES */
    case 10: return GetSystemMetrics(SM_CYSCREEN);  /* VERTRES */
    default: return 0;
    }
}

COLORREF SetTextColor(HDC dc, COLORREF c)
{
    gdc *d = (gdc *)dc;
    COLORREF old;
    if (!is(dc, G_DC))
        return 0xffffffff;      /* CLR_INVALID */
    old = d->text;
    d->text = c;
    return old;
}

COLORREF SetBkColor(HDC dc, COLORREF c)
{
    gdc *d = (gdc *)dc;
    COLORREF old;
    if (!is(dc, G_DC))
        return 0xffffffff;
    old = d->back;
    d->back = c;
    return old;
}

UINT SetTextAlign(HDC dc, UINT align)
{
    gdc *d = (gdc *)dc;
    UINT old;
    if (!is(dc, G_DC))
        return (UINT)-1;
    old = d->align;
    d->align = align;
    return old;
}

int SetMapMode(HDC dc, int mode)
{
    (void)dc; (void)mode;
    return MM_TEXT;     /* the only one */
}

/* --- fonts ------------------------------------------------------------- */

/* fontconfig, loaded at run time (no fontconfig: the fallbacks below) */
typedef void *(*fc_init_fn)(void);
typedef void *(*fc_parse_fn)(const unsigned char *);
typedef int (*fc_subst_fn)(void *, void *, int);
typedef void (*fc_default_fn)(void *);
typedef void *(*fc_match_fn)(void *, void *, int *);
typedef int (*fc_getstr_fn)(void *, const char *, int, unsigned char **);
typedef int (*fc_getint_fn)(void *, const char *, int, int *);
typedef void (*fc_destroy_fn)(void *);

static int find_font_file(const char *face, int bold, int italic, char *out, size_t size,
                          int *got_bold, int *got_italic)
{
    static void *lib;
    static int tried;
    static fc_init_fn init;
    static fc_parse_fn parse;
    static fc_subst_fn subst;
    static fc_default_fn dflt;
    static fc_match_fn match;
    static fc_getstr_fn getstr;
    static fc_getint_fn getint;
    static fc_destroy_fn destroy;
    static void *config;
    const char *dir = getenv("DFSRC_FONT");
    static const char *const fallbacks[] = {
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        NULL,
    };
    int i;

    *got_bold = 0;
    *got_italic = 0;
    /* $DFSRC_FONT: one file for every face (Android, a test) */
    if (dir && *dir) {
        snprintf(out, size, "%s", dir);
        return 1;
    }
    if (!tried) {
        tried = 1;
        lib = dlopen("libfontconfig.so.1", RTLD_NOW);
        if (lib) {
            init = (fc_init_fn)dlsym(lib, "FcInitLoadConfigAndFonts");
            parse = (fc_parse_fn)dlsym(lib, "FcNameParse");
            subst = (fc_subst_fn)dlsym(lib, "FcConfigSubstitute");
            dflt = (fc_default_fn)dlsym(lib, "FcDefaultSubstitute");
            match = (fc_match_fn)dlsym(lib, "FcFontMatch");
            getstr = (fc_getstr_fn)dlsym(lib, "FcPatternGetString");
            getint = (fc_getint_fn)dlsym(lib, "FcPatternGetInteger");
            destroy = (fc_destroy_fn)dlsym(lib, "FcPatternDestroy");
            if (init && parse && subst && dflt && match && getstr && getint && destroy)
                config = init();
        }
    }
    if (config) {
        char name[300];
        void *pat, *found;
        int result = 0;
        unsigned char *file = NULL;
        snprintf(name, sizeof(name), "%s:weight=%d:slant=%d", face && *face ? face : "Arial",
                 bold ? 200 : 80, italic ? 100 : 0);
        pat = parse((const unsigned char *)name);
        if (pat) {
            subst(config, pat, 0);      /* FcMatchPattern */
            dflt(pat);
            found = match(config, pat, &result);
            if (found) {
                int weight = 80, slant = 0;
                if (getstr(found, "file", 0, &file) == 0 && file) {
                    snprintf(out, size, "%s", (const char *)file);
                    getint(found, "weight", 0, &weight);
                    getint(found, "slant", 0, &slant);
                    *got_bold = weight >= 180;
                    *got_italic = slant >= 100;
                    destroy(found);
                    destroy(pat);
                    return 1;
                }
                destroy(found);
            }
            destroy(pat);
        }
    }
    for (i = 0; fallbacks[i]; i++) {
        FILE *f = fopen(fallbacks[i], "rb");
        if (f) {
            fclose(f);
            snprintf(out, size, "%s", fallbacks[i]);
            return 1;
        }
    }
    return 0;
}

static unsigned char *read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    unsigned char *buf;
    long n;
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = (unsigned char *)malloc((size_t)n);
    if (buf && fread(buf, 1, (size_t)n, f) != (size_t)n) {
        free(buf);
        buf = NULL;
    }
    fclose(f);
    return buf;
}

HFONT CreateFontA(int h, int w, int esc, int orient, int weight, DWORD italic, DWORD underline,
                  DWORD strike, DWORD charset, DWORD outprec, DWORD clipprec, DWORD quality,
                  DWORD pitch, LPCSTR face)
{
    char path[1024];
    gfont *f;
    int got_bold, got_italic, asc, desc, gap;
    int bold = weight >= 600;
    (void)w; (void)esc; (void)orient; (void)underline; (void)strike; (void)charset;
    (void)outprec; (void)clipprec; (void)quality; (void)pitch;

    if (!find_font_file(face, bold, italic != 0, path, sizeof(path), &got_bold, &got_italic))
        return NULL;
    f = (gfont *)calloc(1, sizeof(*f));
    if (!f)
        return NULL;
    f->kind = G_FONT;
    f->data = read_file(path);
    if (!f->data || !stbtt_InitFont(&f->info, f->data, stbtt_GetFontOffsetForIndex(f->data, 0))) {
        free(f->data);
        free(f);
        return NULL;
    }
    if (h == 0)
        h = -12;
    /* the "win" ascent and descent of the OS/2 table, as GDI's tmAscent and
     * tmDescent; without the table, hhea's */
    if (!stbtt_GetFontVMetricsOS2(&f->info, &asc, &desc, &gap)) {
        stbtt_GetFontVMetrics(&f->info, &asc, &desc, &gap);
    } else {
        /* the typo metrics: stb gives them; the win metrics are read here */
        stbtt_uint32 os2 = stbtt__find_table(f->data, (stbtt_uint32)f->info.fontstart, "OS/2");
        if (os2) {
            asc = ttUSHORT(f->data + os2 + 74);     /* usWinAscent */
            desc = -(int)ttUSHORT(f->data + os2 + 76);  /* usWinDescent */
        }
    }
    if (h < 0)          /* the em's size */
        f->scale = stbtt_ScaleForMappingEmToPixels(&f->info, (float)-h);
    else                /* the cell's height */
        f->scale = (float)h / (float)(asc - desc);
    f->ascent = (int)ceilf(asc * f->scale);
    f->descent = (int)ceilf(-desc * f->scale);
    f->bold = bold && !got_bold;
    f->italic = italic && !got_italic;
    return (HFONT)f;
}

/* the Unicode character of a byte of the 1252 code page */
static int cp1252(unsigned char c)
{
    static const unsigned short hi[32] = {
        0x20ac, 0x81, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0x8d, 0x017d, 0x8f,
        0x90, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0x9d, 0x017e, 0x0178,
    };
    return c >= 0x80 && c < 0xa0 ? hi[c - 0x80] : c;
}

static int advance(gfont *f, int u)
{
    int adv, lsb;
    stbtt_GetCodepointHMetrics(&f->info, u, &adv, &lsb);
    return (int)lroundf(adv * f->scale) + (f->bold ? 1 : 0);
}

BOOL GetTextExtentPoint32A(HDC dc, LPCSTR s, int n, SIZE *sz)
{
    gdc *d = (gdc *)dc;
    int i, cx = 0;
    if (!is(dc, G_DC) || !d->font) {
        sz->cx = 0;
        sz->cy = 0;
        return FALSE;
    }
    for (i = 0; i < n; i++)
        cx += advance(d->font, cp1252((unsigned char)s[i]));
    sz->cx = cx;
    sz->cy = d->font->ascent + d->font->descent;
    return TRUE;
}

/* coverage c (0..255) of colour into the pixel: the colour times the
 * coverage, added (a glyph's pixels do not overlap its neighbours' much;
 * the brighter one wins where they do) */
static void plot(gbitmap *b, int x, int y, int c, COLORREF col)
{
    BYTE *p;
    int r, g, bl;
    if (x < 0 || y < 0 || x >= b->width || y >= b->height || c <= 0)
        return;
    if (!b->topdown)
        y = b->height - 1 - y;
    p = b->bits + ((size_t)y * (size_t)b->width + (size_t)x) * 4;
    r = (int)(col & 0xff) * c / 255;
    g = (int)((col >> 8) & 0xff) * c / 255;
    bl = (int)((col >> 16) & 0xff) * c / 255;
    if (bl > p[0]) p[0] = (BYTE)bl;     /* BGRA */
    if (g > p[1]) p[1] = (BYTE)g;
    if (r > p[2]) p[2] = (BYTE)r;
}

static void fill(gbitmap *b, int x0, int y0, int x1, int y1, COLORREF col)
{
    int x, y;
    for (y = y0 < 0 ? 0 : y0; y < y1 && y < b->height; y++)
        for (x = x0 < 0 ? 0 : x0; x < x1 && x < b->width; x++) {
            BYTE *p = b->bits + ((size_t)(b->topdown ? y : b->height - 1 - y) * (size_t)b->width + (size_t)x) * 4;
            p[0] = (BYTE)(col >> 16);
            p[1] = (BYTE)(col >> 8);
            p[2] = (BYTE)col;
            p[3] = 0;
        }
}

BOOL ExtTextOutA(HDC dc, int x, int y, UINT opts, const RECT *r, LPCSTR s, UINT n, const INT *dx)
{
    gdc *d = (gdc *)dc;
    gfont *f;
    UINT i;
    int pen = x, top;
    if (!is(dc, G_DC) || !d->bitmap || !d->font)
        return FALSE;
    f = d->font;
    top = y;
    if (opts & ETO_OPAQUE) {
        SIZE sz;
        if (r) {
            fill(d->bitmap, r->left, r->top, r->right, r->bottom, d->back);
        } else {
            GetTextExtentPoint32A(dc, s, (int)n, &sz);
            fill(d->bitmap, x, y, x + sz.cx, y + sz.cy, d->back);
        }
    }
    for (i = 0; i < n; i++) {
        int u = cp1252((unsigned char)s[i]);
        int w, h, xo, yo, gx, gy, pass;
        unsigned char *bmp;
        float shear = f->italic ? 0.2f : 0.0f;
        bmp = stbtt_GetCodepointBitmap(&f->info, f->scale, f->scale, u, &w, &h, &xo, &yo);
        if (bmp) {
            int base = top + f->ascent;     /* the baseline */
            for (pass = 0; pass < (f->bold ? 2 : 1); pass++)
                for (gy = 0; gy < h; gy++) {
                    int sx = shear ? (int)lroundf(shear * (float)(-(yo + gy))) : 0;
                    for (gx = 0; gx < w; gx++)
                        plot(d->bitmap, pen + xo + gx + sx + pass, base + yo + gy, bmp[gy * w + gx], d->text);
                }
            stbtt_FreeBitmap(bmp, NULL);
        }
        pen += dx ? dx[i] : advance(f, u);
    }
    return TRUE;
}
