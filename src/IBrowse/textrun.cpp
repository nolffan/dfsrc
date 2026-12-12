/* textrun.cpp -- IBrowse.dll: a run of text of the page (one font, one
 * colour). 0x10012530..0x100126fa in the retail DLL.
 */
#include <string.h>
#include "ibrowse.h"

/* 0x10012530 */
CIbText::CIbText()
{
    m_unknown10 = 0;
    m_text = 0;
    m_sel1 = -1;
    m_sel0 = -1;
    m_utf8 = 0;
}

/* 0x10012550 */
int CIbText::Draw(IBSURFACE *s, void *pixels, RECT *clip, POINT *scroll)
{
    RECT r;
    RECT t;

    CopyRect(&r, &m_rc);
    OffsetRect(&r, -scroll->x, -scroll->y);
    if (IntersectRect(&t, &r, clip))
        return ib_DrawText(m_font, (const unsigned char *)m_text, s, pixels, &r, clip,
                           IBRGB(m_color), IBRGB(m_bg), m_utf8);
    return 0;
}

/* 0x10012610 */
int CIbText::Set(const char *text, unsigned len, RECT *rc, IBFONT *font,
                 unsigned long color, unsigned long bg, int utf8)
{
    if (m_text)
    {
        delete m_text;
        m_text = 0;
    }
    m_sel1 = -1;
    m_sel0 = -1;
    m_color = 0xffffff;
    m_bg = 0;
    m_font = 0;
    m_unknown10 = 0;
    CopyRect(&m_rc, rc);
    m_text = new char[len + 1];
    memcpy(m_text, text, len);
    m_text[len] = 0;
    m_color = color;
    m_bg = bg;
    m_font = font;
    m_utf8 = utf8;
    return 0;
}

/* 0x100126b0 */
void CIbText::SetColor(unsigned long color)
{
    m_color = color;
}

/* 0x100126c0 */
void CIbText::Reset()
{
    if (m_text)
    {
        delete m_text;
        m_text = 0;
    }
    m_color = 0xffffff;
    m_bg = 0;
    m_font = 0;
    m_sel1 = -1;
    m_sel0 = -1;
}
