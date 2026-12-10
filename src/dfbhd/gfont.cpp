// gfont.cpp -- GLib2's fonts: the characters 0x20..0xff of a Windows
// font drawn with GDI into a 1024x1024 bitmap, made smaller into pages
// of 256x256 textures, the font files ("FNT0"), the size and the draw of
// a text with its tags, and the functions of the game's C files.
// Reconstructed for dfsrc from dfbhd.exe (0x5acf70..0x5af170).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <windows.h>
#include <d3d8.h>
#include "glib.h"
#include "trace.h"

GFont *g_FontList;                  // 0xe9bc6c

// 0x5acf70
GFont::GFont() : GObject(6)
{
    m_Name[0] = 0;
    m_Size = 0;
    m_Flags = 0;
    m_NumPages = 0;
    m_Spacing = 0;
    m_Tab = 0;
    m_pNext = g_FontList;
    g_FontList = this;
}

// 0x5acfb0
GFont::~GFont()
{
    GFont *p;

    if (g_FontList == this) {
        g_FontList = m_pNext;
    } else {
        for (p = g_FontList; p; p = p->m_pNext)
            if (p->m_pNext == this)
                p->m_pNext = m_pNext;
    }
}

// 0x5acff0. Takes the glyphs and the pages of a font file.
int GFont::Load(GFONTFILE *data)
{
    DWORD *pix;
    GGLYPH *s;
    int i, n;
    char name[256];

    s = data->glyphs;
    pix = (DWORD *)(s + 0xe0);
    if (data->magic != *(DWORD *)"FNT0")
        return -1;
    m_NumPages = data->numPages;
    m_Scale = 800.0f / data->size;
    m_Spacing = data->spacing;
    for (n = 0; n < 0xe0; n++)
        m_Glyphs[n] = s[n];
    for (i = 0; i < m_NumPages; i++) {
        sprintf(name, "GFONT%8X:%02ld", this, i);
        m_Tex[i] = Ghw_CreateTexture(name, pix, 0x100, 0x100, 0, 0x140001);
        m_Mat[i] = Ghw_CreateMaterial(m_Tex[i], 0x651);
        if (m_KeepCopy) {
            m_Copy[i] = new DWORD[0x10000];
            memcpy(m_Copy[i], pix, 0x40000);
        } else {
            m_Copy[i] = 0;
        }
        pix += 0x10000;
    }
    return 0;
}

// 0x5ad150. near: registers (retail keeps size in ebp and computes
// size - 1 again for each row).
// Makes the characters thicker: each pixel of a 2x2 square
// whose sum is 255 or more sets the four.
void GrowPixels(DWORD *pix, int size, int passes)
{
    // dead locals: the source of GrowPixels was larger (the inline budget)
    int unused1 = passes * 2;
    int unused0 = 0;
    DWORD *s, *tmp, *d;
    DEBUGTRACE(s);
    DEBUGTRACE(tmp);
    int x, n, y;
    DWORD m;

    n = size * size * 4;
    tmp = (DWORD *)operator new(n);
    while (passes > 0)
    {
        s = tmp;
        d = pix;
        memcpy(tmp, pix, n);
        for (y = size - 1; y > 0; y--) {
            {
            x = size - 1;
            while (x > 0)
            {
                int sum = ((0xff & s[0]) + ((s[1] & 0xff)) + (s[size] & 0xff)
                     + (s[1 + size] & 0xff) < 0xff);
                m = sum - 1;
                d[0] |= m;
                d[1] |= m;
                d[size] |= m;
                d[size + 1] |= m;
                ++d;
                s++;
                x--;
            }
            }
            d++;
            s++;
        }
        passes--;
    }
    operator delete(tmp);
}

// 0x5ad250. near: retail keeps the sum of the alphas as `and 0x3fc; shl
// 22`, ours as `shr 2; shl 24`.
// Makes a picture of 2*size pixels square half as large: the
// mean of each 2x2 square.
void ShrinkPixels(DWORD *dst, DWORD *src, int size)
{
    DWORD a;
    int x, y;
    DWORD v;
    DWORD d;
    DWORD *row;
    DWORD c;
    DWORD b;
    DWORD *s;

    row = src;
    y = size;
    while (y > 0) {
        s = row;
        --y;                            // retail steps the counters at the top
        x = size;
        while (x > 0) {
            d = s[size * 2 + 1];
            c = s[size << 1];
            b = s[1];
            a = s[0];
            s += 2;
            short lo = a & 0xff;        // a short temporary: retail's movsx
            v = ((b & 0xff) + lo + (c & 0xff) + (d & 0xff)) >> 2;
            DWORD alpha = (a >> 24) + (b >> 24) + (c >> 24) + (d >> 24);
            *dst++ = v * 0x10101 + ((alpha >> 2) << 24);
            --x;
        }
        row += size * 4;
    }
}

// 0x5ad320. Makes the 1024x1024 picture of the characters (white in
// its blue byte) a page of 256x256: thicker (flag 4), with a shadow
// (flag 8), made smaller, and with its colours divided by its alpha.
void GFont::Filter(DWORD *pix)
{
    DWORD *a, *b;
    int i, c, al;
    unsigned n;

    if (m_Flags & 4)
        GrowPixels(pix, 0x400, 2);
    if (m_Flags & 8) {
        a = (DWORD *)operator new(0x400000);
        b = (DWORD *)operator new(0x400000);
        memcpy(a, pix, 0x400000);
        memcpy(b, pix, 0x400000);
        GrowPixels(b, 0x400, 4);
        for (i = 0; i < 0x100000; i++) {
            if (a[i] & 0xffffff)
                pix[i] = (a[i] & 0xffffff) | (b[i] & 0xff000000);
            else
                pix[i] = (a[i] & 0xffffff) + ((b[i] >> 1) & 0x7f000000);
        }
        operator delete(a);
        operator delete(b);
    } else {
        for (i = 0; i < 0x100000; i++)
            pix[i] = (pix[i] & 0xff) * 0x1010101 | 0xffffff;
    }
    n = 0x400;
    do {
        n >>= 1;
        ShrinkPixels(pix, pix, n);
    } while (n > 0x100);
    for (i = 0; i < 0x100000; i++) {
        c = pix[i] & 0xff;
        al = pix[i] >> 24;
        if (al) {
            c = c * 255 / al;
            if (c > 255)
                c = 255;
        }
        pix[i] = (al << 24) + c * 0x10101;
    }
}

// 0x5ad4a0. Makes the font: GDI draws each character 0x20..0xfe (not
// 0x7f..0x81) of the Windows font `name' (flag 1 bold, 2 italic) into a
// 1024x1024 picture, a cell after the other; each full picture is made a
// page (see Filter). The cells are larger for the italic (2), the thicker
// (4) and the shadowed (8) characters.
// near (retail's size and instructions; 56 different blocks). Wave 6
// made the bitmap header a BITMAPINFO (retail's frame, 0x18c) and the
// glyph an element of m_Glyphs by its index (retail's pointer at &u0, its
// `lea 0xe0(%ebp)` before `lea 0x170(%ebp)`, and the sums for u1 and v1
// after the stores of u0 and v0). Left: the stack slots. Retail (esp
// offsets in the loop): c 0x13, bits 0x14, s 0x1a, page 0x1c, cw 0x20,
// ch 0x24, sz 0x28, y 0x30, the copy of m_Size 0x44, dc 0x48, font 0x4c.
// This code: c 0x13, cw 0x14, s 0x1a, bits 0x1c, page 0x20, sz 0x24,
// ch 0x2c, y 0x30, dc 0x44, font 0x48, the copy of m_Size 0x4c. The first
// different instruction: 0x5ad574 `lea 0x18(%esp),%edx` (&bits; this
// code 0x20). Also the two temporaries of the `fild` of x and y change
// places (0x60 and 0x50), `shr $1,%ecx` of the italic flag is one push
// earlier in retail (0x5ad5d6), and ExtTextOutA gets x + pad in ecx and
// the string in eax (this code: edx, ecx). Tried with no change of the
// slots: the order of the declarations (two orders), other names for cw,
// ch, sz, bits and page, the order of the statements of the flag-8 block,
// the page store after the coordinate stores.
int GFont::Create(const char *name, int height, DWORD flags)
{
    HDC dc;
    HBITMAP bmp;
    HFONT font;
    DWORD *bits;
    unsigned x, y;
    int page;
    unsigned char c;
    int pad;
    int h, weight;
    int cw, ch;
    SIZE sz;
    BITMAPINFO bi;
    char tname[256];

    Free();
    strcpy(m_Name, name);
    m_Spacing = 0;
    m_Size = (unsigned)(height * 4) >> 1;
    m_Flags = flags;
    if (flags & 8)
        m_Spacing = -3;
    if (flags & 2)
        m_Spacing -= m_Size >> 5;
    memset(&bi.bmiHeader, 0, sizeof(bi.bmiHeader));
    m_Scale = 1.0f;
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = 0x400;
    bi.bmiHeader.biHeight = -0x400;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biCompression = BI_RGB;
    bi.bmiHeader.biBitCount = 32;
    dc = CreateCompatibleDC(0);
    bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&bits, 0, 0);
    SetMapMode(dc, MM_TEXT);
    h = -MulDiv(m_Size, GetDeviceCaps(dc, LOGPIXELSY), 72);
    weight = (m_Flags & 1) ? FW_BOLD : FW_NORMAL;
    font = CreateFontA(h, 0, 0, 0, weight, (m_Flags >> 1) & 1, 0, 0,
                       ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                       ANTIALIASED_QUALITY, VARIABLE_PITCH, m_Name);
    if (!font)
        return E_FAIL;
    SelectObject(dc, bmp);
    SelectObject(dc, font);
    SetTextColor(dc, 0xffffff);
    SetBkColor(dc, 0);
    SetTextAlign(dc, TA_LEFT | TA_TOP);
    char s[2] = "x";
    page = 0;
    y = 0;
    x = 0;
    for (c = 0x20; c < 0xff; c++) {
        if (c == 0x7f || c == 0x80 || c == 0x81)
            continue;
        s[0] = c;
        GetTextExtentPoint32A(dc, s, 1, &sz);
        pad = 4;
        sz.cx = (sz.cx + 7) & ~3;
        sz.cy = (sz.cy - 1) & ~3;
        cw = sz.cx + 12;
        ch = sz.cy + 8;
        if (m_Flags & 2) {
            cw += (m_Size >> 2) & ~3;
            sz.cx += (m_Size >> 3) & ~3;
        }
        if (m_Flags & 4) {
            sz.cx += 4;
            cw += 8;
            ch += 8;
            sz.cy += 4;
        }
        if (m_Flags & 8) {
            cw += 16;
            sz.cx += 12;
            pad = 12;
            ch += 8;
            sz.cy += 8;
        }
        if (x + cw > 0x400) {
            x = 0;
            y += ch;
        }
        if (y + ch > 0x400) {
            Filter(bits);
            sprintf(tname, "GFONT%8X:%02ld", this, page);
            m_Tex[page] = Ghw_CreateTexture(tname, bits, 0x100, 0x100, 0, 0x140001);
            m_Mat[page] = Ghw_CreateMaterial(m_Tex[page], 0x651);
            if (m_Flags & 0x100) {
                m_Pixels[page] = (DWORD *)malloc(0x40000);
                memcpy(m_Pixels[page], bits, 0x40000);
            } else {
                m_Pixels[page] = 0;
            }
            page++;
            memset(bits, 0, 0x400000);
            y = 0;
            x = 0;
        }
        ExtTextOutA(dc, x + pad, y, ETO_OPAQUE, 0, s, 1, 0);
        m_Glyphs[c - 0x20].page = page;
        m_Glyphs[c - 0x20].u0 = x * (1.0f / 1024);
        m_Glyphs[c - 0x20].v0 = y * (1.0f / 1024);
        m_Glyphs[c - 0x20].u1 = (sz.cx + x) * (1.0f / 1024);
        m_Glyphs[c - 0x20].v1 = (sz.cy + y) * (1.0f / 1024);
        x += cw;
    }
    Filter(bits);
    sprintf(tname, "GFONT%8X:%02ld", this, page);
    m_Tex[page] = Ghw_CreateTexture(tname, bits, 0x100, 0x100, 0, 0x140001);
    m_Mat[page] = Ghw_CreateMaterial(m_Tex[page], 0x651);
    if (m_Flags & 0x100) {
        m_Pixels[page] = (DWORD *)malloc(0x40000);
        memcpy(m_Pixels[page], bits, 0x40000);
    } else {
        m_Pixels[page] = 0;
    }
    m_NumPages = page + 1;
    DeleteObject(bmp);
    DeleteDC(dc);
    DeleteObject(font);
    return 0;
}

// 0x5ad9b0. Destroys the pages.
int GFont::Free()
{
    int i;

    for (i = 0; i < m_NumPages; i++) {
        Ghw_DestroyMaterial(m_Mat[i]);
        Ghw_DestroyTexture(m_Tex[i]);
        m_Mat[i] = 0;
        m_Tex[i] = 0;
        if ((m_Flags & 0x100) && m_Pixels[i]) {
            free(m_Pixels[i]);
            m_Pixels[i] = 0;
        }
        if (m_Copy[i]) {
            delete m_Copy[i];
            m_Copy[i] = 0;
        }
    }
    return 0;
}

// 0x5ada40. The fonts have nothing to restore after a reset.
void GFont::RestoreAll()
{
    GFont *f;

    for (f = g_FontList; f; f = f->m_pNext)
        f->Restore();
}

// 0x5ada60
int GFont::SetTab(int tab)
{
    if (tab >= 0) {
        m_Tab = tab;
        return 0;
    }
    m_Tab = 0;
    return 0;
}

// 0x5ada90: the width of a character and the height of the font.
// (The copy ch of c gives retail's store of c to its slot. The local u0
// and the glyph written through m_Glyphs each time give retail's load of
// u0 that stays on the FPU stack and its lea without the offset.)
int GFont::GetCharSize(unsigned char c, int *size)
{
    unsigned char ch;
    float u0;

    if (!size)
        return -1;
    ch = c;
    if (ch == '\t') {
        if (m_Tab) {
            size[0] = m_Tab;
            goto height;
        }
        ch = ' ';
    } else if (ch < ' ') {
        size[0] = 0;
        size[1] = 0;
        return -1;
    }
    u0 = m_Glyphs[ch - 0x20].u0;
    size[0] = (int)floor(((m_Glyphs[ch - 0x20].u1 - u0) * 256.0f + m_Spacing - 1.0f) * m_Scale + 0.5f);
height:
    size[1] = (int)((m_Glyphs[0].v1 - m_Glyphs[0].v0) * m_Scale * 256.0f);
    return 0;
}

// 0x5adb60: the size of a text: its widest line and its lines.
int GFont::GetTextSize(const unsigned char *text, int *size, GTEXTSTATE *state)
{
    GTEXTSTATE st;
    float x, w, y, line, t;
    unsigned char c;
    int n, tab;

    if (!text || !size)
        return -1;
    if (state) {
        st = *state;
    } else {
        st.bold = 0;
        st.underline = 0;
        st.italic = 0;
        st.raw = 0;
        st.tab = m_Tab;
    }
    line = (m_Glyphs[0].v1 - m_Glyphs[0].v0) * 256.0f;
    x = 0;
    w = 0;
    y = line;
    while (*text) {
        c = *text;
        text++;
        if (c == '<') {
            if (!st.raw) {
                n = 0;
                if (ParseTag(text - 1, &n, &st)) {
                    text += n;
                    continue;
                }
            }
        } else if (c == '\n') {
            y += line;
            x = 0;
            continue;
        } else if (c == '\t') {
            tab = m_Tab;
            if (tab) {
                for (t = 0.0f; t <= x; t += tab)
                    ;
                x = t;
                continue;
            }
            c = ' ';
        } else if (c < ' ' || c == 0x7f || c == 0x80 || c == 0x81) {
            continue;
        }
        // VC6 compiles this form (even its parentheses) to the retail code
        x += 256.0f * ((m_Glyphs[c - 0x20].u1) - m_Glyphs[c - 0x20].u0) + (m_Spacing - 1);
        if (x > w)
            w = x;
    }
    size[0] = (int)(w * m_Scale);
    size[1] = (int)(y * m_Scale);
    return 0;
}

// 0x5add50. near: registers (retail keeps the text in ebp and the tag
// character in cl).
// Reads a tag at text[*pos] ("<b>", "<-u>", "<cFF8000>",
// "<co>", "<t40>"); false for a tag that does not end.
bool GFont::ParseTag(const unsigned char *text, int *pos, GTEXTSTATE *state)
{
    int i, off;
    unsigned char c;
    DWORD v;
    GTEXTSTATE st;

    i = *pos;
    st = *state;
    if (text[i] == '<') {
        off = 0;
        c = text[++i];
        do {
            switch (c) {
            case 0:
                continue;
            case '-':
                off = 1;
                break;
            case 'B':
            case 'b':
                st.bold = !off;
                break;
            case 'U':
            case 'u':
                st.underline = !off;
                break;
            case 'I':
            case 'i':
                st.italic = !off;
                break;
            case 'C':
            case 'c':
                v = 0;
                for (c = text[++i]; c && c != '>'; c = text[++i]) {
                    if (c >= '0' && c <= '9')
                        v = v * 16 + c - '0';
                    if (c >= 'A' && c <= 'F')
                        v = v * 16 + c - 'A' + 10;
                    if (c >= 'a' && c <= 'f')
                        v = v * 16 + c - 'a' + 10;
                    if (c == 'o' || c == 'O')
                        v = st.baseColor;
                }
                if (v)
                    st.color = v | 0xff000000;
                continue;
            case 'T':
            case 't':
                v = 0;
                for (c = text[++i]; c && c != '>'; c = text[++i])
                    if (c >= '0' && c <= '9')
                        v = v * 10 + c - '0';
                if (v)
                    st.tab = v;
                continue;
            }
            c = text[++i];
        } while (c && c != '>');
        if (c != '>')
            return false;
    }
    *pos = i;
    *state = st;
    return true;
}

// The static vertices of Draw: one object with an empty destructor (its
// atexit function is only `ret').
template <int N> struct GVERTEXARRAY {
    GVERTEXDATA v[N];
    ~GVERTEXARRAY() {}
};

// A vertex of Draw: a corner of a glyph or an end of a line of the
// underline (no specular colour, one pair of texture coordinates).
struct GFONTVERTEX : GVERTEXDATA {
    GFONTVERTEX(float vx, float vy, float vz, DWORD color, float u, float v)
    {
        x = vx;
        y = vy;
        z = vz;
        rhw = 1.0f;
        diffuse = color;
        u0 = u;
        v0 = v;
    }
};

// A line of the text of Draw: the characters up to a new line (without
// the carriage returns) and the place in the text.
struct GTEXTLINE {
    unsigned char buf[256];
    int len;
    const unsigned char *text;
    int pos;
};

// 0x5adfc0. Draws text with the textures of the font, once for each page
// (as DrawSoft): two triangles for each character (sx, sy scale it; the
// italic flag slants it), one line more for the underline in the doubled
// colour, two passes for bold. Flag 4 is the alpha blend.
// near: retail's frame is 0x60 bytes larger (five more 16-byte
// temporaries that hold the y of the corners) and it keeps `and $0xff' in
// the material flags.
int GFont::Draw(float x, float y, DWORD color, const unsigned char *text, float sx,
                float sy, DWORD flags, float z, GTEXTSTATE *state)
{
    static GVERTEXARRAY<0x80> s_Lines;
    static GVERTEXARRAY<0x180> s_Verts;
    GTEXTSTATE init;
    GTEXTSTATE st;
    GTEXTLINE line;
    int size1[2];
    int size2[2];
    GGLYPH *g;
    GVERTEXDATA *v;
    GVERTEXDATA *ul;
    float left, top, nx, t;
    float u0, v0, u1, v1, w, h, slant, ux, uy;
    DWORD uc, ucolor, matflags;
    unsigned char c;
    int page, n, i, k, pass, nverts, nlines;

    if (state) {
        init = *state;
    } else {
        init.bold = 0;
        init.color = color;
        init.baseColor = color;
        init.tab = m_Tab;
        init.underline = 0;
        init.italic = 0;
        init.raw = 0;
    }
    if (flags & 0x100)
        init.raw = 1;
    if (flags & 0x10)
        init.bold = 1;
    if (flags & 0x20)
        init.italic = 1;
    if (flags & 0x40)
        init.underline = 1;
    if (!g_Ghw.m_pDevice)
        return -1;
    sx *= m_Scale;
    sy *= m_Scale;
    matflags = (((BYTE)~flags & 4) | 2) << 19;
    left = x;
    top = y;
    for (page = 0; page < m_NumPages; page++) {
        y = top;
        st = init;
        v = s_Verts.v;
        ul = s_Lines.v;
        nverts = 0;
        nlines = 0;
        line.text = text;
        line.pos = 0;
        line.buf[0] = 0;
        for (;;) {
            n = 0;
            while (line.text[line.pos] && line.text[line.pos] != '\n') {
                if (line.text[line.pos] != '\r')
                    line.buf[n++] = line.text[line.pos];
                line.pos++;
            }
            if (line.text[line.pos])
                line.pos++;
            else if (!n)
                break;
            line.buf[n] = 0;
            line.len = n;
            if (flags & 1) {
                GetTextSize(line.buf, size1, 0);
                x = left - size1[0] * sx * 0.5f;
            } else if (flags & 2) {
                GetTextSize(line.buf, size2, 0);
                x = left - size2[0] * sx;
            } else {
                x = left;
            }
            for (i = 0; i < line.len; i++) {
                c = line.buf[i];
                if (c == '<') {
                    if (!st.raw && ParseTag(line.buf, &i, &st))
                        continue;
                } else if (c == '\t') {
                    if (st.tab > 0) {
                        for (t = left; t <= x; t += st.tab)
                            ;
                        x = t;
                        continue;
                    }
                    c = ' ';
                } else if (c < 0x20 || c == 0x7f || c == 0x80 || c == 0x81) {
                    continue;
                }
                g = &m_Glyphs[c - 32];
                u0 = g->u0;
                v1 = g->v1 + 0.001953125f;
                u1 = g->u1;
                v0 = g->v0;
                k = m_Spacing - 1;
                w = (u1 - u0) * sx * 256.0f;
                h = (v1 - v0) * sy * 256.0f;
                nx = (float)floor(k * sx + w + x + 0.5f);
                if (g->page != page) {
                    x = nx;
                    continue;
                }
                if (st.italic)
                    slant = h * 0.125f;
                else
                    slant = 0;
                ux = x - 0.5f;
                uy = h + y - 1.5f;
                if (st.underline) {
                    uc = st.color;
                    if (((BYTE *)&uc)[2] < 0x80)
                        ((BYTE *)&uc)[2] <<= 1;
                    else
                        ((BYTE *)&uc)[2] = 0xff;
                    if (((BYTE *)&uc)[1] < 0x80)
                        ((BYTE *)&uc)[1] <<= 1;
                    else
                        ((BYTE *)&uc)[1] = 0xff;
                    if (((BYTE *)&uc)[0] < 0x80)
                        ((BYTE *)&uc)[0] <<= 1;
                    else
                        ((BYTE *)&uc)[0] = 0xff;
                    ucolor = uc;
                }
                for (pass = st.bold ? 2 : 1; pass > 0; pass--) {
                    *v++ = GFONTVERTEX(x - slant - 0.5f, h + y - 0.5f, z, st.color, u0, v1);
                    *v++ = GFONTVERTEX(slant + x - 0.5f, y - 0.5f, z, st.color, u0, v0);
                    *v++ = GFONTVERTEX(w + x - slant - 0.5f, h + y - 0.5f, z, st.color, u1, v1);
                    *v++ = GFONTVERTEX(slant + w + x - 0.5f, y - 0.5f, z, st.color, u1, v0);
                    *v++ = GFONTVERTEX(w + x - slant - 0.5f, h + y - 0.5f, z, st.color, u1, v1);
                    *v++ = GFONTVERTEX(slant + x - 0.5f, y - 0.5f, z, st.color, u0, v0);
                    nverts += 6;
                    if (nverts >= 0x180) {
                        Ghw_SelectMaterial(m_Mat[page], matflags);
                        Ghw_DrawPrimitive(D3DPT_TRIANGLELIST, (GVERTEX *)s_Verts.v,
                                          v - s_Verts.v);
                        v = s_Verts.v;
                        nverts = 0;
                    }
                    if (st.underline) {
                        *ul++ = GFONTVERTEX(ux, uy, z, ucolor, u0, v1);
                        *ul++ = GFONTVERTEX(ux + w, uy, z, ucolor, u0, v1);
                        nlines += 2;
                        if (nlines >= 0x80) {
                            Ghw_SelectMaterial(Ghw_GetMaterial(1), 0x300000);
                            Ghw_DrawPrimitive(D3DPT_LINELIST, (GVERTEX *)s_Lines.v,
                                              ul - s_Lines.v);
                            ul = s_Lines.v;
                            nlines = 0;
                        }
                    }
                    x += 1.0f;
                    uy -= 1.0f;
                }
                x = nx;
            }
            y += (m_Glyphs[0].v1 - m_Glyphs[0].v0) * sy * 256.0f;
        }
        if (nverts) {
            Ghw_SelectMaterial(m_Mat[page], matflags);
            Ghw_DrawPrimitive(D3DPT_TRIANGLELIST, (GVERTEX *)s_Verts.v, v - s_Verts.v);
        }
        if (nlines) {
            Ghw_SelectMaterial(Ghw_GetMaterial(1), 0x300000);
            Ghw_DrawPrimitive(D3DPT_LINELIST, (GVERTEX *)s_Lines.v, ul - s_Lines.v);
        }
    }
    m_LastColor = st.color;
    m_State = st;
    if (state)
        *state = st;
    return 0;
}

// 0x5aea60. The software draw of text into m_Buf (see BlendGlyph), once
// for each page of the font: the lines (flag 1: centred on x; 2: ending
// at x), the tags (see ParseTag; not with the flag 0x100), the tab stops
// and the flags 0x10 (bold), 0x20 (italic) and 0x40 (underline). The state
// at the end is kept and returned in state.
// near: registers (retail keeps this in ebx) and the order of the copies.
int GFont::DrawSoft(float x, float y, DWORD color, const unsigned char *text,
                    DWORD flags, GTEXTSTATE *state)
{
    GTEXTSTATE init;
    GTEXTSTATE st;
    unsigned char line[256];
    int size1[2];
    int size2[2];
    GGLYPH *g;
    float left;
    float top;
    float nx;
    float t;
    unsigned char c;
    int page, pos, n, len, i, ix, iy, k;
    DWORD *p;

    if (state) {
        init = *state;
    } else {
        init.bold = 0;
        init.color = color;
        init.baseColor = color;
        init.tab = m_Tab;
        init.underline = 0;
        init.italic = 0;
        init.raw = 0;
    }
    if (flags & 0x100)
        init.raw = 1;
    if (flags & 0x10)
        init.bold = 1;
    if (flags & 0x20)
        init.italic = 1;
    if (flags & 0x40)
        init.underline = 1;
    left = x;
    top = y;
    for (page = 0; page < m_NumPages; page++) {
        y = top;
        st = init;
        pos = 0;
        line[0] = 0;
        for (;;) {
            n = 0;
            while (text[pos] && text[pos] != '\n') {
                if (text[pos] != '\r')
                    line[n++] = text[pos];
                pos++;
            }
            if (text[pos])
                pos++;
            else if (!n)
                break;
            line[n] = 0;
            len = n;
            if (flags & 1) {
                GetTextSize(line, size1, 0);
                x = left - size1[0] * 0.5f;
            } else if (flags & 2) {
                GetTextSize(line, size2, 0);
                x = left - size2[0];
            } else {
                x = left;
            }
            for (i = 0; i < len; i++) {
                c = line[i];
                if (c == '<') {
                    if (!st.raw && ParseTag(line, &i, &st))
                        continue;
                } else if (c == '\t') {
                    if (st.tab > 0) {
                        for (t = left; t <= x; t += st.tab)
                            ;
                        x = t;
                        continue;
                    }
                    c = ' ';
                } else if (c < 0x20 || c == 0x7f || c == 0x80 || c == 0x81) {
                    continue;
                }
                g = &m_Glyphs[c - 32];
                k = m_Spacing - 1;
                nx = (float)floor(k + (g->u1 - g->u0) * 256.0f + x + 0.5f);
                if (g->page == page) {
                    iy = (int)y;
                    ix = (int)x;
                    BlendGlyph(ix, iy, st.color, g);
                    if (st.bold)
                        BlendGlyph(ix + 1, iy, st.color, g);
                    if (st.underline) {
                        k = (int)((g->u1 - g->u0) * 256.0f);
                        p = m_Buf + (iy - (int)((g->v1 - g->v0) * -256.0f)) * m_Pitch + ix;
                        for (; k > 0; k--)
                            *p++ = st.color;
                    }
                }
                x = nx;
            }
            y += (m_Glyphs[0].v1 - m_Glyphs[0].v0) * 256.0f;
        }
    }
    m_LastColor = st.color;
    m_State = st;
    if (state)
        *state = st;
    return 0;
}

// 0x5aee60. The software draw of one glyph into m_Buf (m_Pitch pixels a
// row) from the copy of its page: the alpha of the glyph blends the
// colour (multiplied by the glyph) with the pixels there.
void GFont::BlendGlyph(int x, int y, DWORD color, GGLYPH *g)
{
    int w, h, i, j;
    DWORD *dst, *src;
    DWORD s, t, a, ia, cr, cg, cb;
    float u, v;

    u = g->u0;
    v = g->v0;
    w = (int)((g->u1 - u) * 256.0f);
    h = (int)((g->v1 - v) * 256.0f);
    cr = (color >> 16) & 0xff;
    cg = (color >> 8) & 0xff;
    cb = color & 0xff;
    dst = m_Buf + y * m_Pitch + x;
    src = m_Copy[g->page] + (int)(v * 256.0f) * 256 + (int)(u * 256.0f);
    for (j = 0; j <= h; j++) {
        for (i = 0; i < w; i++) {
            s = src[i];
            t = dst[i];
            a = s >> 24;
            ia = 256 - a;
            dst[i] = (((((s & 0xff0000) * cr >> 8) * a + (t & 0xff0000) * ia) & 0xff0000ff)
                  | ((((s & 0xff) * cb >> 8) * a + (t & 0xff) * ia) & 0xff00)
                  | ((((s & 0xff00) * cg >> 8) * a + (t & 0xff00) * ia) & 0xff0000)) >> 8;
        }
        dst += m_Pitch;
        src += 256;
    }
}

// 0x5af020
GFont *GFont_New(void)
{
    return new GFont;
}

// 0x5af080
int GFont_Delete(GFont *f)
{
    if (f)
        delete f;
    return 0;
}

// 0x5af0a0
int GFont_Load(GFont *f, GFONTFILE *data)
{
    return f->Load(data);
}

// 0x5af0b0
int GFont_Draw(GFont *f, float x, float y, DWORD color, const unsigned char *text,
                float sx, float sy, DWORD flags)
{
    return f->Draw(x, y, color, text, sx, sy, flags, 0.5f, 0);
}

// 0x5af0f0
int GFont_Measure(GFont *f, const unsigned char *text, int *size,
                      GTEXTSTATE *state)
{
    return f->GetTextSize(text, size, state);
}

// 0x5af110
int GFont_CharSize(GFont *f, unsigned char c, int *size)
{
    return f->GetCharSize(c, size);
}

// 0x5af130
int GFont_SetTab(GFont *f, int tab)
{
    return f->SetTab(tab);
}

// 0x5af160
int GFont_Free(GFont *f)
{
    return f->Free();
}
