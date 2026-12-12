/* image.cpp -- IBrowse.dll: the pictures of a page. The browser reads PCX
 * and PNG files (libpng 1.2.1) into a 32-bit DIB section and scales it to
 * the WIDTH and HEIGHT of the tag. GIF and JPEG files are known but not
 * decoded. 0x1000def0..0x1000ecbf in the retail DLL.
 */
#include <string.h>
#include "png.h"
#include "ibrowse.h"

/* the error function of libpng: empty (the retail link folds it with the
 * other empty functions); png_error then goes back to the setjmp */
static void ib_PngError(png_structp png, png_const_charp msg)
{
}

/* 0x1000def0 */
CIbImage::CIbImage()
{
    m_bmi = 0;
    m_bits = 0;
    m_bmp = 0;
    m_reqH = -1;
    m_reqW = -1;
    m_border = 0;
    m_borderColor = 0;
    m_flag = 0;
    m_data = 0;
    m_pngOn = 0;
}

/* 0x1000df20 */
int CIbImage::Draw(IBSURFACE *s, void *pixels, RECT *clip, POINT *scroll)
{
    RECT r;
    RECT src;
    RECT t;

    int h = m_bmi->bV4Height;
    if (h < 0)
        h = -h;
    SetRect(&src, 0, 0, m_bmi->bV4Width, h);
    CopyRect(&r, &m_rc);
    OffsetRect(&r, -scroll->x, -scroll->y);
    if (IntersectRect(&t, &r, clip))
        return ib_Blit(s->pitch, pixels, &r, clip, m_bmi->bV4Width * 4, m_bits, &src);
    return 0;
}

/* the bitmap and its header go (inline) */
__forceinline void CIbImage::FreeBits()
{
    if (m_bmi)
    {
        delete m_bmi;
        m_bmi = 0;
    }
    if (m_bmp)
        DeleteObject(m_bmp);
    m_bmp = 0;
    m_bits = 0;
}

/* 0x1000dfd0 */
int CIbImage::Free()
{
    FreeBits();
    return 0;
}

/* the header of a top-down 32-bit DIB of the size of r (inline) */
__forceinline void CIbImage::MakeHeader(RECT *r)
{
    memset(m_bmi, 0, sizeof(BITMAPV4HEADER));
    m_bmi->bV4Size = sizeof(BITMAPV4HEADER);
    m_bmi->bV4Width = r->right;
    m_bmi->bV4Height = -r->bottom;
    m_bmi->bV4Planes = 1;
    m_bmi->bV4BitCount = 32;
    m_bmi->bV4V4Compression = 0;
    m_bmi->bV4SizeImage = 0;
    m_bmi->bV4XPelsPerMeter = 0;
    m_bmi->bV4YPelsPerMeter = 0;
    m_bmi->bV4ClrUsed = 0;
    m_bmi->bV4ClrImportant = 0;
    m_bmi->bV4RedMask = 0xff0000;
    m_bmi->bV4GreenMask = 0xff00;
    m_bmi->bV4BlueMask = 0xff;
    m_bmi->bV4AlphaMask = 0xff000000;
}

/* 0x1000e010: copies a bitmap into the picture; with scale, at the size
 * of WIDTH and HEIGHT (one of them keeps the aspect) */
long CIbImage::SetBitmap(HBITMAP hbm, int scale, RECT *rc, void *unused)
{
    long hr = 0;
    HDC dc;
    HDC dc2;
    BITMAPINFO bi;
    RECT r;
    RECT fill;

    FreeBits();
    dc = CreateCompatibleDC(0);
    if (!dc)
        return E_FAIL;
    dc2 = CreateCompatibleDC(0);
    if (!dc2)
        return E_FAIL;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    if (!GetDIBits(dc, hbm, 0, 0, 0, &bi, 0))
        goto done;
    if (scale)
    {
        if (m_reqW < 0 && m_reqH < 0)
        {
            m_w = bi.bmiHeader.biWidth;
            int h = bi.bmiHeader.biHeight;
            if (h < 0)
                h = -h;
            m_h = h;
        }
        else if (m_reqW < 0 && m_reqH >= 0)
        {
            m_h = m_reqH;
            m_w = (int)(m_reqH / (double)bi.bmiHeader.biHeight * bi.bmiHeader.biWidth);
        }
        else if (m_reqW >= 0 && m_reqH < 0)
        {
            m_w = m_reqW;
            m_h = (int)(m_reqW / (double)bi.bmiHeader.biWidth * bi.bmiHeader.biHeight);
        }
        else
        {
            m_w = m_reqW;
            m_h = m_reqH;
        }
    }
    else
    {
        m_w = bi.bmiHeader.biWidth;
        m_h = bi.bmiHeader.biHeight;
    }
    if (rc)
    {
        SetRect(rc, rc->left, rc->top, rc->left + m_w, rc->top + m_h);
        CopyRect(&m_rc, rc);
        SetRect(&r, 0, 0, m_rc.right - m_rc.left, m_rc.bottom - m_rc.top);
    }
    else
    {
        SetRect(&r, 0, 0, m_w, m_h);
        m_rc.right = m_rc.left + m_w;
        m_rc.bottom = m_rc.top + m_h;
    }
    m_bmi = (BITMAPV4HEADER *)new char[sizeof(BITMAPV4HEADER)];
    if (!m_bmi)
    {
        DeleteDC(dc);
        DeleteDC(dc2);
        return E_OUTOFMEMORY;
    }
    MakeHeader(&r);
    m_bmp = CreateDIBSection(dc, (BITMAPINFO *)m_bmi, DIB_RGB_COLORS, &m_bits, 0, 0);
    if (!m_bmp)
        hr = E_FAIL;
    else
    {
        HGDIOBJ old = SelectObject(dc, hbm);
        HGDIOBJ old2 = SelectObject(dc2, m_bmp);
        if (m_border > 0)
        {
            HBRUSH br = CreateSolidBrush(m_borderColor);
            int h = m_bmi->bV4Height;
            if (h < 0)
                h = -h;
            SetRect(&fill, 0, 0, m_bmi->bV4Width, h);
            FillRect(dc2, &fill, br);
            DeleteObject(br);
        }
        int w;
        int h;
        if (scale)
        {
            w = m_w - 2 * m_border;
            h = m_h - 2 * m_border;
        }
        else
        {
            h = bi.bmiHeader.biHeight;
            w = bi.bmiHeader.biWidth;
        }
        StretchBlt(dc2, m_border, m_border, w, h, dc, 0, 0,
                   bi.bmiHeader.biWidth, bi.bmiHeader.biHeight, SRCCOPY);
        SelectObject(dc, old);
        SelectObject(dc2, old2);
    }
done:
    DeleteDC(dc2);
    DeleteDC(dc);
    return hr;
}

/* 0x1000e360: a picture of one colour */
long CIbImage::CreateSolid(int w, int h, COLORREF color, RECT *rc)
{
    long hr = 0;
    HDC dc;
    RECT r;

    FreeBits();
    dc = CreateCompatibleDC(0);
    if (!dc)
        return E_FAIL;
    m_h = m_reqH = h;
    m_w = m_reqW = w;
    if (rc)
    {
        SetRect(rc, rc->left, rc->top, rc->left + w, rc->top + h);
        CopyRect(&m_rc, rc);
    }
    SetRect(&r, 0, 0, m_rc.right - m_rc.left, m_rc.bottom - m_rc.top);
    m_bmi = (BITMAPV4HEADER *)new char[sizeof(BITMAPV4HEADER)];
    if (!m_bmi)
    {
        DeleteDC(dc);
        return E_OUTOFMEMORY;
    }
    MakeHeader(&r);
    m_bmp = CreateDIBSection(dc, (BITMAPINFO *)m_bmi, DIB_RGB_COLORS, &m_bits, 0, 0);
    if (!m_bmp)
        hr = E_FAIL;
    else
    {
        HGDIOBJ old = SelectObject(dc, m_bmp);
        HBRUSH br = CreateSolidBrush(color);
        FillRect(dc, &r, br);
        DeleteObject(br);
        SelectObject(dc, old);
    }
    DeleteDC(dc);
    return hr;
}

/* 0x1000e540: the type of a picture from its first bytes: 1 JPEG (JFIF),
 * 2 GIF, 5 PCX, 6 PNG, -1 unknown */
int __stdcall ib_ImageType(const unsigned char *p)
{
    if (!memcmp(p, "GIF", 3))
        return 2;
    if (!memcmp(p, "JFIF", 4))
        return 1;
    if (png_check_sig((png_bytep)p, 8))
        return 6;
    if (p[0] == 10 && p[1] == 5 && *(short *)(p + 4) == 0 && *(short *)(p + 6) == 0)
        return 5;
    return -1;
}

/* 0x1000e5c0 */
void CIbImage::SetSize(int w, int h)
{
    m_reqW = w;
    m_reqH = h;
}

/* 0x1000e5e0 */
void CIbImage::SetBorder(int width, COLORREF color)
{
    m_border = width;
    m_borderColor = color;
}

/* 0x1000e600 */
void CIbImage::SetData(int v)
{
    m_data = v;
}

/* 0x1000e610 */
int CIbImage::GetData()
{
    return m_data;
}

/* 0x1000e620 */
void CIbImage::SetFlag(unsigned char v)
{
    m_flag = v;
}

/* 0x1000e630 */
unsigned char CIbImage::GetFlag()
{
    return m_flag;
}

/* 0x1000e640: decodes the rows of the PNG picture into the bits */
long CIbImage::PngReadRows(int h, unsigned char *bits, int pitch)
{
    png_bytep *rows = 0;
    if (setjmp(m_png->jmpbuf))
    {
        if (rows)
            delete rows;
        return E_FAIL;
    }
    rows = (png_bytep *)new char[h * sizeof(png_bytep)];
    if (!rows)
        png_error(m_png, "out of memory");
    for (int i = 0; i < h; i++)
        rows[i] = bits + i * pitch;
    png_read_image(m_png, rows);
    png_read_end(m_png, 0);
    if (rows)
        delete rows;
    return 0;
}

/* 0x1000e700 */
long CIbImage::PngEnd()
{
    if (m_pngOn)
    {
        png_destroy_read_struct(&m_png, &m_info, 0);
        m_pngOn = 0;
    }
    return 0;
}

/* 0x1000e730: the read function of libpng (from memory) */
static void ib_PngRead(png_structp png, png_bytep data, png_size_t n)
{
    IBPNGIO *io = (IBPNGIO *)png_get_io_ptr(png);
    if (io->pos + n > io->len)
        png_error(png, "Read Error");
    memcpy(data, io->data + io->pos, n);
    io->pos += n;
}

/* 0x1000e790 */
CIbImage::~CIbImage()
{
    FreeBits();
    PngEnd();
}

/* 0x1000e7e0 */
long CIbImage::PngStart()
{
    if (m_pngOn)
        return 0;
    m_png = png_create_read_struct("1.2.1", this, ib_PngError, 0);
    if (!m_png)
        goto fail;
    m_info = png_create_info_struct(m_png);
    if (!m_info)
    {
        png_destroy_read_struct(&m_png, 0, 0);
        return E_FAIL;
    }
    if (setjmp(m_png->jmpbuf))
    {
        png_destroy_read_struct(&m_png, &m_info, 0);
        return E_FAIL;
    }
    m_pngOn = 1;
    return 0;
fail:
    return E_FAIL;
}

double g_ScreenGamma = 2.2;             /* 0x100440a0 */

/* 0x1000e880: reads the header of the PNG picture and sets the
 * transformations to 24-bit BGR */
long CIbImage::PngReadInfo(IBPNGIO *io, int *w, int *h, unsigned short *bpp,
                           unsigned char *bg)
{
    png_uint_32 pw;
    png_uint_32 ph;
    int depth;
    int ctype;
    png_color_16p fbg;
    png_color_16 mybg;
    int intent;
    double gamma;

    if (setjmp(m_png->jmpbuf))
        return E_FAIL;
    png_set_read_fn(m_png, io, ib_PngRead);
    png_read_info(m_png, m_info);
    png_get_IHDR(m_png, m_info, &pw, &ph, &depth, &ctype, 0, 0, 0);
    png_set_strip_16(m_png);
    png_set_expand(m_png);
    png_set_gray_to_rgb(m_png);
    png_set_strip_alpha(m_png);
    png_set_bgr(m_png);
    if (png_get_bKGD(m_png, m_info, &fbg))
        png_set_background(m_png, fbg, PNG_BACKGROUND_GAMMA_FILE, 1, 1.0);
    else
    {
        memset(&mybg, 0, sizeof(mybg));
        mybg.red = bg[4];
        mybg.blue = bg[6];
        mybg.green = bg[5];
        png_set_background(m_png, &mybg, PNG_BACKGROUND_GAMMA_SCREEN, 0, 1.0);
    }
    if (png_get_sRGB(m_png, m_info, &intent))
        png_set_sRGB(m_png, m_info, intent);
    else if (png_get_gAMA(m_png, m_info, &gamma))
        png_set_gamma(m_png, g_ScreenGamma, gamma);
    png_read_update_info(m_png, m_info);
    *w = pw;
    *h = ph;
    *bpp = 24;
    return 0;
}

/* 0x1000ea20: reads a picture file (in memory) */
long CIbImage::Load(const unsigned char *data, unsigned len, RECT *rc, void *bg)
{
    long hr = 0;
    int type;
    int w;
    int h;
    void *bits;
    BITMAPV4HEADER *bi;
    HDC dc;
    HBITMAP hbm;

    type = ib_ImageType(data);
    if (type == -1)
        return E_FAIL;
    bi = (BITMAPV4HEADER *)new char[sizeof(BITMAPV4HEADER)];
    if (!bi)
        return E_OUTOFMEMORY;
    memset(bi, 0, sizeof(BITMAPV4HEADER));
    switch (type)
    {
    case 1:
    case 2:
        bi->bV4BitCount = 32;
        goto masks;
    case 5:
        {
            delete bi;
            bi = (BITMAPV4HEADER *)new char[sizeof(BITMAPV4HEADER) + 256 * sizeof(RGBQUAD)];
            if (!bi)
                return E_OUTOFMEMORY;
            memset(bi, 0, sizeof(BITMAPV4HEADER) + 256 * sizeof(RGBQUAD));
            w = *(unsigned short *)(data + 8) - *(unsigned short *)(data + 4) + 1;
            h = *(unsigned short *)(data + 10) - *(unsigned short *)(data + 6) + 1;
            const unsigned char *pal = data + len - 0x300;
            bi->bV4BitCount = 8;
            bi->bV4RedMask = 0xff0000;
            bi->bV4GreenMask = 0xff00;
            bi->bV4BlueMask = 0xff;
            bi->bV4AlphaMask = 0;
            RGBQUAD *q = (RGBQUAD *)(bi + 1);
            for (int i = 0; i < 256; i++, q++)
            {
                q->rgbRed = *pal++;
                q->rgbGreen = *pal++;
                q->rgbBlue = *pal++;
            }
        }
        break;
    case 6:
        {
            IBPNGIO io;
            PngStart();
            io.data = data;
            io.len = len;
            io.pos = 0;
            hr = PngReadInfo(&io, &w, &h, &bi->bV4BitCount, (unsigned char *)bg);
            if (hr < 0)
                return hr;
        }
    masks:
        bi->bV4RedMask = 0xff0000;
        bi->bV4GreenMask = 0xff00;
        bi->bV4BlueMask = 0xff;
        bi->bV4AlphaMask = 0;
        break;
    }
    bi->bV4Size = sizeof(BITMAPV4HEADER);
    bi->bV4Width = w;
    bi->bV4Height = -h;
    bi->bV4Planes = 1;
    bi->bV4V4Compression = 0;
    bi->bV4SizeImage = 0;
    bi->bV4XPelsPerMeter = 0;
    bi->bV4YPelsPerMeter = 0;
    bi->bV4ClrUsed = 0;
    bi->bV4ClrImportant = 0;
    dc = CreateCompatibleDC(0);
    if (!dc)
    {
        if (type == 6)
            PngEnd();
        return E_FAIL;
    }
    hbm = CreateDIBSection(dc, (BITMAPINFO *)bi, DIB_RGB_COLORS, &bits, 0, 0);
    if (!hbm)
        hr = E_FAIL;
    DeleteDC(dc);
    if (hr >= 0)
    {
        int pitch = (bi->bV4BitCount >> 3) * w;
        if (pitch & 3)
            pitch += 4 - (pitch & 3);
        switch (type)
        {
        case 5:
            ib_PcxDecode(data, bits, pitch);
            break;
        case 6:
            PngReadRows(h, (unsigned char *)bits, pitch);
            break;
        }
        SetBitmap(hbm, 1, rc, bg);
        DeleteObject(hbm);
    }
    delete bi;
    return 0;
}
