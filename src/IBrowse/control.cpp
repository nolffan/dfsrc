/* control.cpp -- IBrowse.dll: the form controls of the pages (buttons,
 * text fields, scroll bars and the progress bar), with their drawing and
 * their mouse and key events. 0x10001c40..0x10003865 in the retail DLL.
 */
#include <ctype.h>
#include "ibrowse.h"

extern "C" int ibrowse_Invalidate2(void *rc);                   /* 0x100160d0 */

/* 0x10001c40: the text, cut to the maximum length */
int CIbControl::SetText(const char *text)
{
    if (m_text)
    {
        delete m_text;
        m_text = 0;
    }
    if (text)
    {
        m_text = new char[(ib_strlen(text) < m_maxlen ? ib_strlen(text) : m_maxlen) + 1];
        memcpy(m_text, text, ib_strlen(text) < m_maxlen ? ib_strlen(text) : m_maxlen);
        m_text[ib_strlen(text) < m_maxlen ? ib_strlen(text) : m_maxlen] = 0;
    }
    return 0;
}

/* 0x10001d10 */
void CIbControl::SetType(int type)
{
    m_type = type;
}

/* 0x10001d20 */
int CIbControl::SetFlags(unsigned long flags)
{
    m_flags = flags;
    return 0;
}

/* 0x10001d30 */
unsigned long CIbControl::GetFlags()
{
    return m_flags;
}

/* 0x10001d40: the rectangle; a scroll bar puts its arrows at the ends */
int CIbControl::SetRect(const RECT *rc)
{
    CopyRect(&m_rc, rc);
    if (m_type == 5 || m_type == 6)
    {
        ::SetRect(&m_rcUp, m_rc.left, m_rc.top, m_rc.right, m_rc.top + 18);
        ::SetRect(&m_rcDown, m_rc.left, m_rc.bottom - 18, m_rc.right, m_rc.bottom);
    }
    return 0;
}

/* 0x10001da0 */
void CIbControl::SetMaxLength(unsigned n)
{
    m_maxlen = n;
}

/* 0x10001db0: a button */
int CIbControl::DrawButton(IBSURFACE *s, void *pixels, RECT *rc, RECT *clip, POINT *ofs, IBCOLORS *c)
{
    RECT r;
    CIbImage img;
    unsigned long hi, lo;

    CopyRect(&r, rc);
    if (m_flags & 4)
    {
        if (m_state == 2)
        {
            hi = IBRGB(c->c[0x10]);
            lo = IBRGB(c->c[0x14]);
        }
        else
        {
            lo = IBRGB(c->c[0x10]);
            hi = IBRGB(c->c[0x14]);
        }
        ib_Frame3D(s->pitch, pixels, &r, clip, IBRGB(c->c[0xf]), hi, lo, 2);
    }
    else
    {
        ib_FillRect(s->pitch, pixels, &r, clip, IBRGB(c->c[0xf]));
        InflateRect(&r, -1, -1);
        ib_FillRect(s->pitch, pixels, &r, clip, IBRGB(c->c[5]));
    }
    IBFONT *f = g_Fonts.GetFont2(m_font, m_fontsize, 0);
    r.top = (rc->bottom + rc->top - f->height) >> 1;
    r.bottom = f->height + r.top;
    int wide = ib_HasWide(m_text);
    int w = ib_TextWidth(f, (const unsigned char *)m_text, ib_strlen(m_text), wide);
    r.left = (r.right - w + r.left - 2) >> 1;
    r.right = r.left + w;
    if ((m_flags & 4) && m_state == 2)
        OffsetRect(&r, 2, 2);
    ib_DrawText(f, (const unsigned char *)m_text, s, pixels, &r, clip, c->c[0x12], c->c[0xf], wide);
    if (m_flags & 0x100)
    {
        CopyRect(&r, rc);
        InflateRect(&r, -3, -3);
        ib_FocusRect(s->pitch, pixels, &r, clip, c->c[0x12]);
    }
    return 0;
}

/* 0x10002090: a text field (a password field shows '*') */
int CIbControl::DrawEdit(IBSURFACE *s, void *pixels, RECT *rc, RECT *clip, POINT *ofs, IBCOLORS *c)
{
    RECT r;
    char stars[52];
    const char *text;

    if (m_flags & 4)
        ib_Frame3D(s->pitch, pixels, rc, clip, IBRGB(c->c[5]), IBRGB(c->c[0x10]), IBRGB(c->c[0x14]), 2);
    else
    {
        CopyRect(&r, rc);
        ib_FillRect(s->pitch, pixels, &r, clip, IBRGB(c->c[0xf]));
        InflateRect(&r, -1, -1);
        ib_FillRect(s->pitch, pixels, &r, clip, IBRGB(c->c[1]));
    }
    IBFONT *f = g_Fonts.GetFont2(m_font, m_fontsize, 0);
    r.top = (rc->top + rc->bottom - f->height) >> 1;
    r.bottom = f->height + r.top;
    r.right = m_rc.right - 4;
    r.left = m_rc.left + 4;
    if (m_text)
    {
        if (m_flags & 0x20)
        {
            unsigned n;
            if (ib_strlen(m_text + m_min) > 49)
                n = 49;
            else
                n = ib_strlen(m_text + m_min);
            unsigned i = 0;
            if ((int)n > 0)
            {
                memset(stars, '*', n);
                i = n;
            }
            stars[i] = 0;
            text = stars;
        }
        else
            text = m_text + m_min;
        ib_DrawText(f, (const unsigned char *)text, s, pixels, &r, clip, c->c[0x12], c->c[5], 0);
    }
    if (m_flags & 0x100)
    {
        if (m_caretOn)
        {
            int x;
            if (m_text)
                x = ib_TextWidth(f, (const unsigned char *)text, m_pos - m_min, 0);
            else
                x = 0;
            r.left += x;
            r.right = r.left + 2;
            ib_FillRect2(s->pitch, pixels, &r, clip, 0xffffff);
        }
        EnterCriticalSection(&m_cs);
        LeaveCriticalSection(&m_cs);
    }
    return 0;
}

/* 0x10002330: a vertical scroll bar; height is the height of the view */
int CIbControl::DrawScroll(IBSURFACE *s, void *pixels, RECT *rc, RECT *clip, POINT *ofs, IBCOLORS *c,
                           int height, int width)
{
    RECT r;
    unsigned long hi, lo;
    int top = m_rc.top;
    int h = m_rc.bottom - top;
    int track = h - 36;
    int range = m_max - m_min;

    m_scale = (double)track / (double)(range + height);
    int thumb = (int)(m_scale * height);
    if (thumb > track)
        thumb = track;
    if (thumb < 5)
        thumb = 5;
    m_scale = (double)(h - thumb - 36) / (double)range;
    top += (int)(m_scale * m_pos);
    ::SetRect(&m_rcThumb, m_rc.right - 18, top + 18, m_rc.right, top + 18 + thumb);
    if (!(m_flags & 4))
    {
        ib_FillRect(s->pitch, pixels, &m_rcUp, clip, IBRGB(c->c[0x1a]));
        CopyRect(&r, &m_rcUp);
        if (m_state == 2 && m_part == 1)
            InflateRect(&r, -2, -2);
        else
            InflateRect(&r, -1, -1);
        ib_FillRect(s->pitch, pixels, &r, clip, IBRGB(c->c[1]));
        CopyRect(&r, &m_rcUp);
        InflateRect(&r, -4, -4);
        OffsetRect(&r, 0, 2);
        ib_ArrowUp(s->pitch, pixels, &r, clip);
        ib_FillRect(s->pitch, pixels, &m_rcDown, clip, IBRGB(c->c[0x1a]));
        CopyRect(&r, &m_rcDown);
        if (m_state == 2 && m_part == 2)
            InflateRect(&r, -2, -2);
        else
            InflateRect(&r, -1, -1);
        ib_FillRect(s->pitch, pixels, &r, clip, IBRGB(c->c[1]));
        CopyRect(&r, &m_rcDown);
        InflateRect(&r, -4, -4);
        OffsetRect(&r, 1, 2);
        ib_ArrowDown(s->pitch, pixels, &r, clip);
        ib_FillRect(s->pitch, pixels, &m_rcThumb, clip, IBRGB(c->c[0x1a]));
        CopyRect(&r, &m_rcThumb);
        InflateRect(&r, -1, -1);
        ib_FillRect(s->pitch, pixels, &r, clip, IBRGB(c->c[1]));
        return 0;
    }
    CopyRect(&r, &m_rcUp);
    InflateRect(&r, -4, -4);
    OffsetRect(&r, -1, 2);
    if (m_state == 2 && m_part == 1)
    {
        hi = IBRGB(c->c[0x19]);
        lo = IBRGB(c->c[0x18]);
        OffsetRect(&r, 1, 1);
    }
    else
    {
        hi = IBRGB(c->c[0x18]);
        lo = IBRGB(c->c[0x19]);
    }
    ib_Frame3D(s->pitch, pixels, &m_rcUp, clip, IBRGB(c->c[0x1a]), hi, lo, width);
    ib_ArrowUp3D(s->pitch, pixels, &r, clip, IBRGB(c->c[0x1b]));
    CopyRect(&r, &m_rcDown);
    InflateRect(&r, -4, -4);
    OffsetRect(&r, 0, 2);
    if (m_state == 2 && m_part == 2)
    {
        hi = IBRGB(c->c[0x19]);
        lo = IBRGB(c->c[0x18]);
        OffsetRect(&r, 1, 1);
    }
    else
    {
        hi = IBRGB(c->c[0x18]);
        lo = IBRGB(c->c[0x19]);
    }
    ib_Frame3D(s->pitch, pixels, &m_rcDown, clip, IBRGB(c->c[0x1a]), hi, lo, width);
    ib_ArrowDown3D(s->pitch, pixels, &r, clip, IBRGB(c->c[0x1b]));
    ::SetRect(&r, m_rc.right - 18, m_rc.top + 18, m_rc.right, m_rc.bottom - 18);
    ib_FillRect(s->pitch, pixels, &r, clip, IBRGB(c->c[0]));
    ib_Frame3D(s->pitch, pixels, &m_rcThumb, clip, IBRGB(c->c[0x1a]), IBRGB(c->c[0x18]), IBRGB(c->c[0x19]), width);
    return 0;
}

/* 0x10002950: a progress bar */
int CIbControl::DrawProgress(IBSURFACE *s, void *pixels, RECT *rc, RECT *clip, POINT *ofs, IBCOLORS *c)
{
    RECT r;
    unsigned long hi, lo;

    if (m_flags & 4)
    {
        hi = c->c[0x14];
        lo = c->c[0x10];
    }
    else
    {
        hi = c->c[0xf];
        lo = hi;
    }
    CopyRect(&r, &m_rc);
    ib_Frame3D(s->pitch, pixels, &r, clip, IBRGB(c->c[0xf]), hi, lo, 2);
    InflateRect(&r, -2, -2);
    ib_Frame3D(s->pitch, pixels, &r, clip, IBRGB(c->c[0xf]), lo, hi, 2);
    InflateRect(&r, -2, -2);
    if (m_pos > m_max)
        m_pos = m_max;
    if (!m_pos)
        r.right = r.left;
    else
        r.right = (r.right - r.left) / ((m_max - m_min) / m_pos);
    ib_FillRect(s->pitch, pixels, &r, clip, IBRGB(c->c[0xd]));
    return 0;
}

/* 0x10002a90 */
int CIbControl::SetRange(int min, int max)
{
    m_min = min;
    m_max = max;
    return 0;
}

/* 0x10002ab0 */
int CIbControl::SetPos(int pos)
{
    m_pos = pos;
    return 0;
}

/* 0x10002ac0 */
void CIbControl::SetStep(int step)
{
    m_step = step;
}

/* 0x10002ad0: a mouse event (types as CHtmlView::OnMouse) */
int CIbControl::OnMouse(int x, int y, int type, CHtmlView *view)
{
    POINT pt;

    if (m_state == 1 || !(m_flags & 1))
        return 0;
    if (type == 0x10)
    {
        pt.x = x;
        pt.y = y;
        if (!PtInRect(&m_rc, pt))
            return 0;
        if (m_type == 4)
        {
            ib_Callback(2, 1, 0);
            return 1;
        }
        return 0;
    }
    if (type == 0x11)
    {
        if (m_type == 1)
        {
            pt.x = x;
            pt.y = y;
            if (m_state == 2 && !PtInRect(&m_rc, pt))
                m_state = 0;
            else
            {
                if (m_state)
                    return 0;
                pt.x = x;
                pt.y = y;
                if (!PtInRect(&m_rc, pt))
                    return 0;
                m_state = 2;
            }
        }
        else
        {
            if ((unsigned)m_type < 5 || (unsigned)m_type > 6)
                return 0;
            if (m_state != 2)
                return 0;
            if (m_part != 3)
                return 1;
            m_pos = (int)((y - m_dragY) / m_scale + m_dragPos);
            if (m_pos < m_min)
                m_pos = m_min;
            else if (m_pos > m_max)
                m_pos = m_max;
            view->OnScroll(1, m_pos);
            return 1;
        }
        ibrowse_Invalidate2(this);
        ib_Callback(5, (int)this, 0);
        return 1;
    }
    if (type == 0x14)
        return 0;
    if (type == 1)
    {
        pt.x = x;
        pt.y = y;
        if (PtInRect(&m_rc, pt))
        {
            m_flags |= 0x100;
            view->SetFocus(this);
            switch (m_type)
            {
            case 1:
            case 2:
            case 3:
                m_state = 2;
                if (m_flags & 0x80)
                {
                    ibrowse_Invalidate2(this);
                    ib_Callback(5, (int)this, 0);
                    view->Command(m_value);
                }
                break;
            case 4:
            {
                m_flags |= 0x100;
                view->SetEdit(this);
                IBFONT *f = g_Fonts.GetFont2(m_font, m_fontsize, 0);
                if (m_text)
                {
                    m_pos = 0;
                    int n = ib_strlen(m_text);
                    if (x - m_rc.left > 0)
                    {
                        do
                        {
                            if (m_pos > n)
                                break;
                            m_pos++;
                        } while (ib_TextWidth(f, (const unsigned char *)m_text + m_min, m_pos - m_min, 0) < x - m_rc.left);
                    }
                    m_pos--;
                    m_caretOn = 1;
                    EnterCriticalSection(&m_cs);
                    LeaveCriticalSection(&m_cs);
                }
                break;
            }
            case 5:
            case 6:
                pt.x = x;
                pt.y = y;
                if (PtInRect(&m_rcUp, pt))
                {
                    m_state = 2;
                    m_part = 1;
                    m_pos -= m_step;
                    if (m_pos < m_min)
                        m_pos = m_min;
                }
                else
                {
                    pt.x = x;
                    pt.y = y;
                    if (PtInRect(&m_rcDown, pt))
                    {
                        m_state = 2;
                        m_part = 2;
                        m_pos += m_step;
                        if (m_pos > m_max)
                            m_pos = m_max;
                    }
                    else
                    {
                        pt.x = x;
                        pt.y = y;
                        if (PtInRect(&m_rcThumb, pt))
                        {
                            m_state = 2;
                            m_part = 3;
                            m_dragX = x;
                            m_dragY = y;
                            m_dragPos = m_pos;
                            break;
                        }
                        if (y < m_rcThumb.top)
                        {
                            m_pos -= (int)((m_rcThumb.bottom - m_rcThumb.top) / m_scale);
                            if (m_pos < m_min)
                                m_pos = m_min;
                        }
                        else
                        {
                            m_pos += (int)((m_rcThumb.bottom - m_rcThumb.top) / m_scale);
                            if (m_pos > m_max)
                                m_pos = m_max;
                        }
                    }
                }
                view->OnScroll(1, m_pos);
                break;
            }
            ibrowse_Invalidate2(this);
            ib_Callback(5, (int)this, 0);
            return 1;
        }
        view->KillFocus();
    }
    else
    {
        if (type != 2)
            return 0;
        if (m_type == 4)
            goto done;
        if ((unsigned)m_type > 4 && (unsigned)m_type < 7)
            view->OnScroll(0, m_pos);
        view->KillFocus();
        if (m_state == 0 || m_state == 1)
            goto done;
    }
    m_state = 0;
done:
    ibrowse_Invalidate2(this);
    ib_Callback(5, (int)this, 0);
    return 0;
}

/* 0x10002ec0: a key event; flags 0x20 a key down, 0x200 a character */
int CIbControl::OnKey(unsigned key, unsigned flags, CHtmlView *view)
{
    switch (m_type)
    {
    case 1:
    {
        if (!(flags & 0x20))
            return 0;
        if (key != ' ' && key != '\r')
            return 0;
        unsigned long old = m_flags;
        m_flags = old | 0x100;
        m_state = 2;
        if (old & 0x80)
        {
            ibrowse_Invalidate2(this);
            ib_Callback(5, (int)this, 0);
            view->Command(m_value);
        }
        return 0;
    }
    case 4:
        break;
    default:
        return 0;
    }
    if (flags & 0x20)
    {
        EnterCriticalSection(&m_cs);
        m_caretOn = 1;
        if (m_caret)
            m_caret->Reset();
        LeaveCriticalSection(&m_cs);
        switch (key)
        {
        case VK_BACK:
            if (m_pos <= 0)
                break;
            ib_StrSplice(&m_text, m_pos - 1, -1);
            m_pos--;
            break;
        case VK_DELETE:
            ib_StrSplice(&m_text, m_pos, -1);
            break;
        case VK_RIGHT:
            if (m_text && m_pos < (int)ib_strlen(m_text))
                m_pos++;
            break;
        case VK_LEFT:
            if (m_pos <= 0)
                break;
            m_pos--;
            break;
        case VK_END:
            if (!m_text)
                break;
            m_pos = ib_strlen(m_text);
            break;
        case VK_HOME:
            m_min = 0;
            m_pos = 0;
            break;
        }
    }
    else if ((flags & 0x200) && isprint((unsigned char)key))
    {
        ib_StrSplice(&m_text, m_pos, 1);
        m_text[m_pos] = (char)key;
        m_pos++;
    }
    if (!m_text)
        return 0;
    int room = m_rc.right - m_rc.left - 8;
    IBFONT *f = g_Fonts.GetFont2(m_font, m_fontsize, 0);
    int w;
    do
    {
        w = ib_TextWidth(f, (const unsigned char *)m_text + m_min, m_pos - m_min, 0);
        if (m_min < m_pos && w > room)
            m_min++;
    } while (m_min < m_pos && w > room);
    if (w == 0 && m_min > 0)
        m_min--;
    ibrowse_Invalidate2(this);
    ib_Callback(5, (int)this, 0);
    return 1;
}

/* 0x10003120: the size that the control needs */
void CIbControl::GetSize(int *w, int *h)
{
    IBFONT *f;

    switch (m_type)
    {
    case 1:
        f = g_Fonts.GetFont2(m_font, m_fontsize, 0);
        *w = ib_TextWidth(f, (const unsigned char *)m_text, ib_strlen(m_text), ib_HasWide(m_text)) + 16;
        *h = f->height + 10;
        break;
    case 4:
        f = g_Fonts.GetFont2(m_font, m_fontsize, 0);
        *w = ib_TextWidth(f, (const unsigned char *)"W", 1, 0) * m_maxlen + 16;
        *h = f->height + 8;
        break;
    case 7:
        *w = 0;
        *h = 0;
        break;
    }
}

/* 0x10003200 */
void CIbControl::SetName(const char *name)
{
    if (m_name)
    {
        delete m_name;
        m_name = 0;
    }
    if (!name)
    {
        m_name = 0;
        return;
    }
    m_name = new char[strlen(name) + 1];
    strcpy(m_name, name);
}

/* 0x10003270 */
const char *CIbControl::GetName()
{
    return m_name;
}

/* 0x10003280: a copy of the value of a text or hidden field */
int CIbControl::GetValue(char **out)
{
    *out = 0;
    if (m_type == 4 || m_type == 7)
    {
        if (!m_text)
        {
            *out = 0;
            return 0;
        }
        *out = new char[strlen(m_text) + 1];
        strcpy(*out, m_text);
    }
    return 0;
}

/* 0x100032f0 */
void CIbControl::KillFocus()
{
    m_flags &= ~0x100;
    ibrowse_Invalidate2(this);
    ib_Callback(5, (int)this, 0);
}

/* 0x10003320 */
void CIbControl::SetFocus()
{
    m_flags |= 0x100;
    ibrowse_Invalidate2(this);
    ib_Callback(5, (int)this, 0);
}

/* 0x10003350 */
void CIbControl::SetValue(const char *value)
{
    if (m_value)
    {
        delete m_value;
        m_value = 0;
    }
    if (!value)
    {
        m_value = 0;
        return;
    }
    m_value = new char[strlen(value) + 1];
    strcpy(m_value, value);
}

/* 0x100033c0 */
const char *CIbControl::GetValueText()
{
    return m_value ? m_value : "";
}

/* 0x100033d0 */
void CIbControl::Copy(CIbControl *c)
{
    m_flags = c->m_flags;
    m_type = c->m_type;
    SetText(c->m_text);
    m_pos = c->m_pos;
    m_step = c->m_step;
    m_max = c->m_max;
    m_maxlen = c->m_maxlen;
    m_min = c->m_min;
    m_state = c->m_state;
}

/* 0x10003420 */
int CIbControl::Free()
{
    if (m_value)
    {
        delete m_value;
        m_value = 0;
    }
    if (m_text)
    {
        delete m_text;
        m_text = 0;
    }
    EnterCriticalSection(&m_cs);
    if (m_caret)
    {
        delete m_caret;
        m_caret = 0;
    }
    LeaveCriticalSection(&m_cs);
    if (m_name)
    {
        delete m_name;
        m_name = 0;
    }
    return 0;
}

/* 0x100034b0 */
int CIbControl::Draw(IBSURFACE *s, void *pixels, RECT *clip, POINT *ofs, IBCOLORS *c, int width)
{
    RECT rc;
    RECT ri;

    if (!(m_flags & 1))
        return 0;
    CopyRect(&rc, &m_rc);
    if (ofs)
        OffsetRect(&rc, -ofs->x, -ofs->y);
    IntersectRect(&ri, &rc, clip);
    switch (m_type)
    {
    case 1:
        return DrawButton(s, pixels, &rc, &ri, ofs, c);
    case 4:
        return DrawEdit(s, pixels, &rc, &ri, ofs, c);
    case 5:
        return DrawScroll(s, pixels, &rc, &ri, ofs, c, clip->bottom - clip->top, width);
    case 9:
        return DrawProgress(s, pixels, &rc, &ri, ofs, c);
    }
    return E_FAIL;
}

/* 0x10003610 */
void CIbControl::Reset()
{
    Free();
    m_type = 1;
    m_state = 0;
    m_flags = 0xe;
    m_min = 0;
    m_max = 100;
    m_pos = 0;
    m_maxlen = 50;
    m_caretOn = 1;
    m_caret = 0;
    m_step = 1;
}

/* 0x10003660: the default font is the system font (SYSTEM_FONT) */
CIbControl::CIbControl()
{
    char face[MAX_PATH];
    TEXTMETRICA tm;

    m_name = 0;
    m_value = 0;
    m_text = 0;
    HGDIOBJ font = GetStockObject(SYSTEM_FONT);
    HDC dc = GetDC(0);
    HGDIOBJ old = SelectObject(dc, font);
    GetTextFaceA(dc, MAX_PATH, face);
    GetTextMetricsA(dc, &tm);
    SelectObject(dc, old);
    ReleaseDC(0, dc);
    m_font = new char[strlen(face) + 1];
    strcpy(m_font, face);
    m_fontsize = tm.tmHeight;
    if (!g_Fonts.GetFont2(m_font, tm.tmHeight, 0))
    {
        IBFONT *f = g_Fonts.FindFont(m_fontsize, 0, 0);
        if (f)
        {
            if (m_font)
            {
                delete m_font;
                m_font = 0;
            }
            const char *name = f->lf.lfFaceName;
            if (!name)
                m_font = 0;
            else
            {
                m_font = new char[strlen(name) + 1];
                strcpy(m_font, name);
            }
        }
    }
    m_caret = 0;
    InitializeCriticalSection(&m_cs);
    Free();
    m_type = 1;
    m_caretOn = 1;
    m_step = 1;
    m_state = 0;
    m_min = 0;
    m_pos = 0;
    m_caret = 0;
    m_flags = 0xe;
    m_max = 100;
    m_maxlen = 50;
}

/* 0x100037f0 */
CIbControl::~CIbControl()
{
    Reset();
    Free();
    if (m_font)
    {
        delete m_font;
        m_font = 0;
    }
    DeleteCriticalSection(&m_cs);
}
