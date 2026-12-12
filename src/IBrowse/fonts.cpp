/* fonts.cpp -- IBrowse.dll: the font manager. It keeps the faces of the
 * system and the fonts that the pages use. Each font is a 32-bit picture
 * with the glyphs of 256 characters. 0x10003870..0x10004a05 in the
 * retail DLL.
 */
#include <string.h>
#include "ibrowse.h"

const char *ib_BlockFont(unsigned short ch, int fixed);         /* 0x1001c6e0 */

/* 0x10048670: the terminator at 0x10038790 destroys it */
CIbFonts g_Fonts;

/* 0x10048684: the terminator at 0x100387a0 empties it */
IBOwnList<IBFONTNAME> g_FontMap;

/* 0x10003870: draw the first 256 characters of a font into its picture */
long CIbFonts::RenderFont(HFONT font, IBFONT *f)
{
    COLORREF bc;
    COLORREF tc;
    HGDIOBJ ob;
    int mode;
    long hr = 0;
    RECT r;
    char chars[256];
    int widths[256];
    int i;

    SetRect(&r, 0, 0, 0, 0);
    HDC dc = CreateCompatibleDC(0);
    if (!dc)
        return E_FAIL;
    HGDIOBJ old = SelectObject(dc, font);
    for (i = 0; i < 256; i++)
        chars[i] = (char)i;
    GetTextMetricsA(dc, &f->tm);
    if (!GetCharABCWidthsA(dc, 0, 255, f->abc))
    {
        GetCharWidthA(dc, 0, 255, widths);
        memset(f->abc, 0, sizeof(f->abc));
        for (i = 0; i < 256; i++)
        {
            f->abc[i].abcB = widths[i];
            f->abc[i].abcA = 0;
            f->abc[i].abcC = -f->tm.tmOverhang;
        }
    }
    r.bottom = f->height = f->tm.tmHeight;
    f->ascent = f->tm.tmAscent;
    r.top = 0;
    for (i = 0; i < 256; i++)
        f->x[i] = i * f->tm.tmMaxCharWidth + f->tm.tmOverhang;
    r.left = 0;
    r.right = 0;
    for (i = 0; i < 256; i++)
        f->ch[i] = (unsigned short)i;

    BITMAPV4HEADER *b = (BITMAPV4HEADER *)operator new(sizeof(BITMAPV4HEADER));
    f->bmi = b;
    if (!b)
    {
        DeleteDC(dc);
        return E_OUTOFMEMORY;
    }
    memset(b, 0, sizeof(BITMAPV4HEADER));
    f->bmi->bV4Size = sizeof(BITMAPV4HEADER);
    f->bmi->bV4Width = (f->tm.tmOverhang + f->tm.tmMaxCharWidth) << 8;
    f->bmi->bV4Height = -r.bottom;
    f->bmi->bV4Planes = 1;
    f->bmi->bV4BitCount = 32;
    f->bmi->bV4V4Compression = 0;
    f->bmi->bV4SizeImage = 0;
    f->bmi->bV4XPelsPerMeter = 0;
    f->bmi->bV4YPelsPerMeter = 0;
    f->bmi->bV4ClrUsed = 0;
    f->bmi->bV4ClrImportant = 0;
    f->bmi->bV4RedMask = 0xff0000;
    f->bmi->bV4GreenMask = 0xff00;
    f->bmi->bV4BlueMask = 0xff;
    f->bmi->bV4AlphaMask = 0;
    f->bmp = CreateDIBSection(dc, (BITMAPINFO *)f->bmi, DIB_RGB_COLORS, &f->bits, 0, 0);
    if (!f->bmp)
        hr = E_FAIL;
    else if (f->flags & 0x20)
    {
        HDC dc2 = CreateCompatibleDC(dc);
        tc = SetTextColor(dc2, 0xffffff);
        bc = SetBkColor(dc2, 0);
        mode = SetBkMode(dc2, OPAQUE);
        ob = SelectObject(dc2, f->bmp);
        HGDIOBJ of = SelectObject(dc2, font);
        for (i = 0; i < 256; i++)
        {
            r.left = (f->tm.tmOverhang + f->tm.tmMaxCharWidth) * i;
            r.right = f->tm.tmOverhang + f->tm.tmMaxCharWidth + r.left;
            DrawTextA(dc2, chars + i, 1, &r, DT_NOPREFIX | DT_SINGLELINE | DT_BOTTOM);
        }
        SelectObject(dc2, of);
        SelectObject(dc2, ob);
        SetBkMode(dc2, mode);
        SetTextColor(dc2, tc);
        SetBkColor(dc2, bc);
        DeleteDC(dc2);
    }
    else
    {
        f->flags &= ~0x20;
        ob = SelectObject(dc, f->bmp);
        tc = SetTextColor(dc, 0xffffff);
        bc = SetBkColor(dc, 0);
        mode = SetBkMode(dc, OPAQUE);
        for (i = 0; i < 256; i++)
        {
            r.left = (f->tm.tmOverhang + f->tm.tmMaxCharWidth) * i;
            r.right = f->tm.tmOverhang + f->tm.tmMaxCharWidth + r.left;
            DrawTextA(dc, chars + i, 1, &r, DT_NOPREFIX | DT_SINGLELINE | DT_BOTTOM);
        }
        SetBkMode(dc, mode);
        SetTextColor(dc, tc);
        SetBkColor(dc, bc);
        SelectObject(dc, ob);
    }
    SelectObject(dc, old);
    DeleteDC(dc);
    return hr;
}

/* 0x10003cd0: draw one Unicode character into the glyph place of its low
 * byte. When the font does not have the character, draw '?'. */
long CIbFonts::AddGlyph(IBFONT *f, unsigned short ch)
{
    long hr = E_FAIL;
    int missing = 0;
    int w;
    RECT r;

    HDC ic = CreateICA("DISPLAY", 0, 0, 0);
    HFONT h = CreateFontIndirectA(&f->lf);
    if (h)
    {
    SelectObject(ic, SelectObject(ic, h));
    DeleteDC(ic);
    HDC dc = CreateCompatibleDC(0);
    if (!dc)
        return E_FAIL;
    HGDIOBJ old = SelectObject(dc, h);
    if (!GetCharABCWidthsA(dc, ch, ch, &f->abc[ch & 0xff]))
    {
        ABC *abc = &f->abc[ch & 0xff];
        abc->abcA = 0;
        abc->abcB = 0;
        abc->abcC = 0;
        if (GetCharWidthA(dc, ch, ch, &w))
        {
            f->abc[ch & 0xff].abcA = 0;
            f->abc[ch & 0xff].abcB = w;
            f->abc[ch & 0xff].abcC = -f->tm.tmOverhang;
        }
        else
        {
            missing = 1;
            if (!GetCharABCWidthsA(dc, '?', '?', &f->abc[ch & 0xff])
                && GetCharWidthA(dc, '?', '?', &w))
            {
                f->abc[ch & 0xff].abcA = 0;
                f->abc[ch & 0xff].abcB = w;
                f->abc[ch & 0xff].abcC = -f->tm.tmOverhang;
            }
        }
    }
    f->ch[ch & 0xff] = ch;
    r.bottom = f->tm.tmHeight;
    f->height = r.bottom;
    r.left = (ch & 0xff) * (f->tm.tmOverhang + f->tm.tmMaxCharWidth);
    r.right = f->tm.tmOverhang + f->tm.tmMaxCharWidth + r.left;
    r.top = 0;
    if (missing)
        ch = '?';
    if (f->flags & 0x20)
    {
        HDC dc2 = CreateCompatibleDC(dc);
        COLORREF tc = SetTextColor(dc2, 0xffffff);
        COLORREF bc = SetBkColor(dc2, 0);
        int mode = SetBkMode(dc2, OPAQUE);
        HGDIOBJ ob = SelectObject(dc2, f->bmp);
        HGDIOBJ of = SelectObject(dc2, h);
        ExtTextOutW(dc2, r.left, r.top, ETO_CLIPPED, &r, (LPCWSTR)&ch, 1, 0);
        SelectObject(dc2, of);
        SelectObject(dc2, ob);
        SetBkMode(dc2, mode);
        SetTextColor(dc2, tc);
        SetBkColor(dc2, bc);
        DeleteDC(dc2);
    }
    else
    {
        f->flags &= ~0x20;
        HGDIOBJ ob = SelectObject(dc, f->bmp);
        COLORREF tc = SetTextColor(dc, 0xffffff);
        COLORREF bc = SetBkColor(dc, 0);
        int mode = SetBkMode(dc, OPAQUE);
        ExtTextOutW(dc, r.left, r.top, ETO_CLIPPED, &r, (LPCWSTR)&ch, 1, 0);
        SetBkMode(dc, mode);
        SetTextColor(dc, tc);
        SetBkColor(dc, bc);
        SelectObject(dc, ob);
    }
    hr = 0;
    SelectObject(dc, old);
    DeleteDC(dc);
    DeleteObject(h);
    }
    return hr;
}

/* 0x10004110: the first face of the system that has the Unicode range */
const char *CIbFonts::GetFont(int block)
{
    for (IBNode<IBFACE> *e = m_faces.m_head; e; e = e->next)
        if (e->data.ntm.ntmFontSig.fsUsb[block / 32] & (1 << (block - block / 32 * 32)))
            return e->data.elf.elfLogFont.lfFaceName;
    return 0;
}

/* 0x100042a0: find or make a font. The face is a list of names with
 * commas between them. RETAIL BUG: the next name starts at the comma,
 * thus it has a length of 0 and it agrees with all faces. */
IBFONT *CIbFonts::FindFace(const char *face, int unused, int size, int unused2,
                           unsigned flags, unsigned charset)
{
    const char *p;
    if (!face)
    {
        if (flags & 0x10)
            p = "Courier New";
        else
            p = "Times New Roman";
    }
    else
        p = face;

    unsigned len = ib_strlen(p);
    unsigned count = 1;
    unsigned i;
    for (i = 0; i < len; i++)
        if (p[i] == ',')
            count++;

    for (unsigned k = 0; k < count; k++)
    {
        const char *name = p;
        size_t n = 0;
        char c = *p;
        if (c)
        {
            do
            {
                if (c == ',')
                    break;
                c = p[1];
                n++;
                p++;
            } while (c);
        }
        for (IBNode<IBFONT> *m = m_fonts.m_head; m; m = m->next)
        {
            IBFONT *d = &m->data;
            if (!ib_StrNICmp(name, d->lf.lfFaceName, n)
                && (unsigned)(d->lf.lfUnderline != 0) == ((flags >> 1) & 1)
                && (unsigned)(d->lf.lfStrikeOut != 0) == ((flags >> 2) & 1)
                && (unsigned)(d->lf.lfItalic != 0) == ((flags >> 3) & 1)
                && ((d->lf.lfWeight == 700 && (flags & 1)) || (d->lf.lfWeight == 400 && !(flags & 1)))
                && d->lf.lfHeight == -MulDiv(size, m_dpi, 72)
                && d->lf.lfCharSet == charset
                && d->flags == flags)
                return d;
        }

        IBNode<IBFACE> *e;
        for (e = m_faces.m_head; e; e = e->next)
            if (!ib_StrNICmp(name, e->data.elf.elfLogFont.lfFaceName, n))
                break;
        if (!e)
            continue;

        IBFONT f;
        f.lf = e->data.elf.elfLogFont;
        f.lf.lfHeight = -MulDiv(size, m_dpi, 72);
        f.height = 0;
        f.lf.lfWeight = (flags & 1) ? 700 : 400;
        f.lf.lfUnderline = (BYTE)((flags >> 1) & 1);
        f.lf.lfStrikeOut = (BYTE)((flags >> 2) & 1);
        f.lf.lfItalic = (BYTE)((flags >> 3) & 1);
        f.lf.lfQuality = (flags & 0x20) ? ANTIALIASED_QUALITY : NONANTIALIASED_QUALITY;
        f.lf.lfWidth = 0;
        f.flags = flags;
        f.lf.lfCharSet = (BYTE)charset;
        HDC ic = CreateICA("DISPLAY", 0, 0, 0);
        HFONT h = CreateFontIndirectA(&f.lf);
        if (!h)
            continue;
        SelectObject(ic, SelectObject(ic, h));
        DeleteDC(ic);
        if (RenderFont(h, &f) < 0)
            continue;
        DeleteObject(h);
        return &m_fonts.Add(0, &f)->data;
    }
    return 0;
}

/* 0x10004580: the font for a Unicode character: the face of its block,
 * at the size of the font f */
IBFONT *CIbFonts::GetFace(IBFONT *f, unsigned short ch)
{
    const char *name = ib_BlockFont(ch, (f->lf.lfPitchAndFamily & 0x30) != 0);
    IBFONT *r = FindFace(name, -1, -MulDiv(f->lf.lfHeight, 72, m_dpi), 0, 0, 1);
    if (r->ch[ch & 0xff] != ch)
        AddGlyph(r, ch);
    return r;
}

/* 0x100045f0: keep each face of the system with its Unicode ranges */
int CALLBACK ib_EnumFace(ENUMLOGFONTEXA *elf, NEWTEXTMETRICEXA *ntm, DWORD type, LPARAM lp)
{
    IBFACE face;
    face.elf = *elf;
    face.ntm = *ntm;
    face.type = type;
    HDC dc = CreateCompatibleDC(0);
    if (dc)
    {
        HDC ic = CreateICA("DISPLAY", 0, 0, 0);
        HFONT h = CreateFontIndirectA(&face.elf.elfLogFont);
        if (h)
        {
            SelectObject(ic, SelectObject(ic, h));
            DeleteDC(ic);
            HGDIOBJ old = SelectObject(dc, h);
            GetTextCharsetInfo(dc, &face.ntm.ntmFontSig, 0);
            SelectObject(dc, old);
            DeleteObject(h);
        }
        DeleteDC(dc);
    }
    ((CIbFonts *)lp)->m_faces.Add(0, &face);
    return 1;
}

/* 0x10004750 */
int CIbFonts::Init()
{
    LOGFONTA lf;
    memset(&lf, 0, sizeof(lf));
    HDC dc = GetDC(0);
    lf.lfCharSet = DEFAULT_CHARSET;
    EnumFontFamiliesExA(dc, &lf, (FONTENUMPROCA)ib_EnumFace, (LPARAM)this, 0);
    m_dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(0, dc);
    return 0;
}

/* 0x100047b0 */
IBFONT *CIbFonts::GetFont2(const char *face, int size, int flags)
{
    return FindFace(face, -1, size, 0, flags, 1);
}

/* 0x100047d0: Arial, or the first face of the system */
IBFONT *CIbFonts::FindFont(int unused, int size, int flags)
{
    IBNode<IBFACE> *e = m_faces.m_head;
    if (!e)
        return 0;
    for (; e; e = e->next)
        if (!ib_StrCmp("ARIAL", e->data.elf.elfLogFont.lfFaceName))
            break;
    if (!e)
        e = m_faces.m_head;
    return FindFace(e->data.elf.elfLogFont.lfFaceName, unused, size, 0, flags, 1);
}

/* 0x10004830 */
int CIbFonts::Release()
{
    for (IBNode<IBFONT> *n = m_fonts.m_head; n; n = n->next)
    {
        DeleteObject(n->data.bmp);
        if (n->data.bmi)
        {
            delete n->data.bmi;
            n->data.bmi = 0;
        }
    }
    m_fonts.Clear();
    m_faces.Clear();
    return 0;
}

/* 0x10004890: the width of a Unicode string */
int CIbFonts::TextWidthW(IBFONT *f, unsigned short *text)
{
    int w = 0;
    int n = wcslen(text);
    for (int i = 0; i < n; i++)
    {
        IBFONT *g = g_Fonts.GetFace(f, *text);
        int c = *text++ & 0xff;
        w += g->abc[c].abcB + g->abc[c].abcC + g->abc[c].abcA;
    }
    return w;
}

/* 0x10004990 */
CIbFonts::CIbFonts()
{
}

/* 0x100049a0 */
CIbFonts::~CIbFonts()
{
    Release();
}
