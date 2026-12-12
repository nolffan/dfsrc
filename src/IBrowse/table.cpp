/* table.cpp -- IBrowse.dll: the tables of a page (TABLE, TR, TD and TH):
 * their attributes, their layout in columns and their drawing.
 * 0x10010b80..0x10012524 in the retail DLL.
 */
#include <stdlib.h>
#include <string.h>
#include "ibrowse.h"

/* a colour attribute ("#rrggbb") as a COLORREF */
static __forceinline unsigned long ib_AttrColor(const char *s, char **end)
{
    unsigned long c;
    if (*s == '#')
        c = strtol(s + 1, end, 16);
    else
        c = 0;
    return RGB(GetBValue(c), GetGValue(c), GetRValue(c));
}

/* an empty rectangle */
static __forceinline void ibrc_Empty(RECT *r)
{
    r->left = 0;
    r->top = 0;
    r->right = 0;
    r->bottom = 0;
}

/* the table without rows (inline) */
__forceinline void CIbTable::Reset()
{
    m_row = 0;
    m_cell = 0;
    m_style = 0;
    memset(&m_x0, 0, 0x30);
    memset(&m_rc, 0, sizeof(RECT));
}

/* 0x10010b80 */
int CIbTable::EndCell(int unused, RECT *pos)
{
    IBCELL *c = m_cell;
    int w = 0;
    for (int i = 0; i < c->nitems; i++)
    {
        int r;
        if (c->items[i]->type == 7)
            r = ((RECT *)((char *)c->items[i]->obj + 4))->right;
        else
            r = ((RECT *)c->items[i]->obj)->right;
        r -= c->rc.left;
        if (r > w)
            w = r;
    }
    if (w <= c->width)
        w = c->width;
    c->rc.right = c->padding + c->border + c->rc.left + w;
    m_cell->rc.bottom = pos->bottom;
    m_row->rc.bottom = m_cell->rc.bottom > m_row->rc.bottom ? m_cell->rc.bottom : m_row->rc.bottom;
    pos->left = m_row->rc.left;
    pos->top = pos->bottom = m_row->rc.top;
    c = m_cell;
    m_col += (unsigned char)c->colspan;
    m_ncols = m_ncols > m_col ? m_ncols : m_col;
    CopyRect(&c->rc0, &c->rc);
    m_cell = 0;
    return 0;
}

/* 0x10010c50 */
int CIbTable::Begin(long width, IBPAGESTYLE *st, IBTAG *tag, RECT *pos)
{
    char *s;
    char *end;

    m_style = st;
    m_light = st->light;
    m_dark = st->dark;
    m_border = 0;
    m_padding = 1;
    m_spacing = 1;
    m_x0 = pos->left;
    m_width = width;
    ib_GetAttr("BACKGROUND", tag);
    if ((s = ib_GetAttr("BGCOLOR", tag)) != 0)
    {
        unsigned long c = ib_AttrColor(s, &end);
        m_hasBg = 1;
        m_bg = c;
    }
    if ((s = ib_GetAttr("BORDERCOLOR", tag)) != 0)
    {
        m_dark = m_light = ib_AttrColor(s, &end);
    }
    if ((s = ib_GetAttr("BORDERCOLORDARK", tag)) != 0)
        m_dark = ib_AttrColor(s, &end);
    if ((s = ib_GetAttr("BORDERCOLORLIGHT", tag)) != 0)
        m_light = ib_AttrColor(s, &end);
    if ((s = ib_GetAttr("BORDER", tag)) != 0)
        m_border = (unsigned char)atol(s);
    if ((s = ib_GetAttr("CELLPADDING", tag)) != 0)
        m_padding = (short)atol(s);
    if ((s = ib_GetAttr("CELLSPACING", tag)) != 0)
        m_spacing = (short)atol(s);
    if ((s = ib_GetAttr("WIDTH", tag)) != 0)
    {
        m_fixed = 1;
        m_width = atol(s) < width ? atol(s) : width;
    }
    if ((s = ib_GetAttr("HEIGHT", tag)) != 0)
        m_height = atol(s);
    ib_GetAttr("FRAME", tag);
    ib_GetAttr("RULES", tag);
    m_rc.left = pos->left;
    m_rc.top = pos->top;
    return 0;
}

/* 0x10010e80 */
int CIbTable::AddItem(IBELEM *e)
{
    if (!m_cell)
        return E_FAIL;
    IBELEM **p = (IBELEM **)new char[m_cell->nitems * 4 + 4];
    memcpy(p, m_cell->items, m_cell->nitems * 4);
    if (m_cell->items)
    {
        delete m_cell->items;
        m_cell->items = 0;
    }
    m_cell->items = p;
    m_cell->items[m_cell->nitems] = e;
    m_cell->nitems++;
    return 0;
}

/* 0x10010f20 */
int CIbTable::EndRow(int unused, RECT *pos)
{
    if (m_cell)
        EndCell(unused, pos);
    m_row->rc.bottom += m_row->border + m_spacing;
    m_row->height = m_row->rc.bottom - m_row->rc.top;
    pos->left = m_x0;
    pos->top = pos->bottom = m_row->rc.bottom;
    m_row = 0;
    return 0;
}

/* 0x10010f80 */
int CIbTable::Draw(IBSURFACE *s, void *pixels, RECT *clip, POINT *scroll)
{
    RECT r;

    CopyRect(&r, &m_rc);
    OffsetRect(&r, -scroll->x, -scroll->y);
    if (m_hasBg)
        ib_FillRect(s->pitch, pixels, &r, clip, IBRGB(m_bg));
    ib_Frame3DEdge(s->pitch, pixels, &r, clip, IBRGB(m_light), IBRGB(m_dark), m_border);
    IBROW **rows = m_rows.At(0);
    for (int i = m_rows.m_count; i > 0; i--, rows++)
    {
        IBCELL *c = (*rows)->cells.At(0);
        int n = (*rows)->cells.m_count;
        for (int j = n; j > 0; j--, c++)
        {
            CopyRect(&r, &c->rc);
            OffsetRect(&r, -scroll->x, -scroll->y);
            if (c->hasBg)
                ib_FillRect(s->pitch, pixels, &r, clip, IBRGB(c->bg));
            ib_Frame3DEdge(s->pitch, pixels, &r, clip, IBRGB(c->dark), IBRGB(c->light), c->border);
        }
    }
    return 0;
}

/* 0x10011180 */
int CIbTable::Offset(int dx, int dy)
{
    int n = m_rows.m_count;
    for (int i = 0; i < n; i++)
    {
        IBROW *row = m_rows.m_data[i];
        IBCELL *c = row->cells.m_data;
        for (int j = row->cells.m_count; j > 0; j--, c++)
        {
            OffsetRect(&c->rc, dx, dy);
            for (int k = 0; k < c->nitems; k++)
            {
                OffsetRect(ibel_Rect(c->items[k]), dx, dy);
                if (c->items[k]->type == 5)
                    ((CIbTable *)c->items[k]->obj)->Offset(dx, dy);
            }
        }
    }
    return 0;
}

/* 0x100112c0 */
CIbTable::CIbTable()
{
    Reset();
}

/* the cell of a row that starts at the column col, or 0 */
static __forceinline IBCELL *ibrow_Cell(IBROW *row, int col, int *k)
{
    IBCELL *c = row->cells.m_data;
    int i = 0;
    while (i < col)
    {
        i += c->colspan;
        c++;
    }
    if (i >= (int)row->cells.m_count)
        c = 0;
    *k = i;
    return c;
}

/* 0x10011300: puts the cells in columns and finds the size of the table */
int CIbTable::Layout(CIbLayout *lay, int again)
{
    int *colw;
    int *minw;
    int *colx;
    int nrows;
    int x;
    int h;
    int col;
    int width;

    colw = (int *)new char[m_ncols * 4];
    if (colw && (minw = (int *)new char[m_ncols * 4]) != 0)
    {
        colx = (int *)new char[m_ncols * 4];
        if (!colx)
            goto done;
        memset(colw, 0, m_ncols * 4);
        memset(minw, 0, m_ncols * 4);
        memset(colx, 0, m_ncols * 4);
        nrows = m_rows.m_count;
        x = 0;
        h = 0;
        for (col = 0; col < m_ncols + 1; col++)
        {
            int right = 0;
            int wmax = 0;
            for (int r = 0; r < nrows; r++)
            {
                IBROW *row = m_rows.m_data[r];
                if (row->cells.m_count)
                {
                    int k;
                    IBCELL *c = ibrow_Cell(row, col, &k);
                    if (k == col && c)
                    {
                        if (again)
                        {
                            for (int i = 0; i < c->nitems; i++)
                                OffsetRect((RECT *)c->items[i]->obj,
                                           c->rc0.left - c->rc.left, c->rc0.top - c->rc.top);
                            CopyRect(&c->rc, &c->rc0);
                        }
                        OffsetRect(&c->rc, x, 0);
                        int w = c->rc.right - c->rc.left;
                        if (w >= wmax)
                            wmax = w;
                        w = c->rc.right + (c->border - c->rc.left) + c->padding;
                        if (w >= right)
                            right = w;
                        w = wmax + c->border + c->padding;
                        int v = colw[k];
                        if (v <= w)
                            v = w;
                        colw[k] = v;
                        if (c->width > 0)
                        {
                            w = c->padding + c->border + c->width;
                            if (v < w)
                                w = v;
                            colw[k] = w;
                        }
                        colx[k] = c->rc.left;
                        w = c->padding + c->rc.bottom + c->border;
                        if (h <= w)
                            h = w;
                    }
                }
            }
            int adv = right;
            if (wmax)
            {
                adv = wmax + m_spacing;
                if (adv <= right)
                    adv = right;
            }
            x += adv;
        }
        if (m_width < x)
        {
            /* too wide: make the columns narrower, down to their minimum */
            for (col = 0; col < m_ncols; col++)
            {
                for (int r = 0; r < nrows; r++)
                {
                    IBROW *row = m_rows.m_data[r];
                    if (row->cells.m_count)
                    {
                        int k;
                        IBCELL *c = ibrow_Cell(row, col, &k);
                        if (k == col && c)
                        {
                            int w = ib_MinWidth(c->items, c->nitems) + (c->padding + c->border) * 2;
                            if (w < minw[k])
                                w = minw[k];
                            minw[k] = w;
                            if (w <= c->width)
                                w = c->width;
                            minw[k] = w;
                        }
                    }
                }
            }
            int more = 1;
            int over = (m_border + m_spacing * 2 - m_width) + x;
            while (over > 0 && more)
            {
                int left = over;
                for (int i = 0; i < m_ncols; i++)
                {
                    if (minw[i] < colw[i] && left > 0)
                    {
                        int w = colw[i] - 1;
                        if (minw[i] > w)
                            w = minw[i];
                        colw[i] = w;
                        left--;
                    }
                }
                if (left == over)
                    more = 0;
                over = left;
            }
            for (int r = 0; r < nrows; r++)
            {
                IBCELL *c = m_rows.m_data[r]->cells.m_data;
                m_rows.m_data[r]->height = 0;
                for (int j = 0; j < (int)m_rows.m_data[r]->cells.m_count; j++, c++)
                {
                    lay->LayoutCell(c, colw[j]);
                    int w = c->rc.bottom + (c->padding - c->rc.top) + c->border;
                    if (w < m_rows.m_data[r]->height)
                        w = m_rows.m_data[r]->height;
                    m_rows.m_data[r]->height = w;
                }
            }
        }
        else if (!m_fixed)
        {
            for (int r = 0; r < nrows; r++)
            {
                IBCELL *c = m_rows.m_data[r]->cells.m_data;
                m_rows.m_data[r]->height = 0;
                for (int j = m_rows.m_data[r]->cells.m_count; j > 0; j--, c++)
                {
                    int w = (c->padding + c->border + c->rc.bottom) - c->rc.top;
                    if (w < m_rows.m_data[r]->height)
                        w = m_rows.m_data[r]->height;
                    m_rows.m_data[r]->height = w;
                }
            }
        }
        else
        {
            /* WIDTH was given: share the space that is left */
            int extra = ((m_width - m_spacing * m_ncols) - x) / (int)m_ncols;
            for (col = 0; col < m_ncols + 1; col++)
            {
                for (int r = 0; r < nrows; r++)
                {
                    IBROW *row = m_rows.m_data[r];
                    if (row->cells.m_count)
                    {
                        int k;
                        IBCELL *c = ibrow_Cell(row, col, &k);
                        if (k == col && c)
                        {
                            c->rc.right += extra;
                            OffsetRect(&c->rc, k * extra, 0);
                            int w = c->rc.right - c->rc.left;
                            if (w < colw[k])
                                w = colw[k];
                            colw[k] = w;
                            colx[k] = c->rc.left;
                        }
                    }
                }
            }
            for (int r = 0; r < nrows; r++)
            {
                IBCELL *c = m_rows.m_data[r]->cells.m_data;
                m_rows.m_data[r]->height = 0;
                for (int j = m_rows.m_data[r]->cells.m_count; j > 0; j--, c++)
                {
                    int w = (c->padding + c->border + c->rc.bottom) - c->rc.top;
                    if (w < m_rows.m_data[r]->height)
                        w = m_rows.m_data[r]->height;
                    m_rows.m_data[r]->height = w;
                }
            }
        }

        /* put the cells and their contents in their place */
        h = m_border;
        int sp = m_spacing;
        int y = m_rc.top + m_border + sp;
        for (int r = 0; r < nrows; r++)
        {
            IBROW *row = m_rows.m_data[r];
            int n = row->cells.m_count;
            int cx = m_border + sp;
            h += row->height + sp;
            col = 0;
            IBCELL *c = row->cells.m_data;
            for (; n > 0; n--, c++)
            {
                OffsetRect(&c->rc, (m_rc.left - colx[col]) + cx, y - c->rc.top);
                int w = 0;
                c->rc.bottom = m_rows.m_data[r]->height + c->rc.top;
                for (int i = col; i < c->colspan + col; i++)
                    w += colw[i];
                if (c->colspan > 1)
                    w += c->colspan - 1 + m_spacing;
                int ly = 0;
                int lx;
                int dy;
                c->rc.right = c->rc.left + w;
                for (int i = 0; i < c->nitems; i++)
                {
                    RECT *er = ibel_Rect(c->items[i]);
                    if (!i)
                        dy = y - er->top;
                    if (ly != er->top)
                    {
                        lx = er->left;
                        ly = er->top;
                    }
                    int pad = c->border + c->padding;
                    OffsetRect(er, (pad - lx) + m_rc.left + cx, pad + dy);
                    if (c->items[i]->type == 5)
                    {
                        pad = c->padding + c->border;
                        ((CIbTable *)c->items[i]->obj)->Offset((pad - lx) + m_rc.left + cx, pad + dy);
                    }
                }
                int end = c->colspan + col;
                for (; col < end; col++)
                    cx += colw[col] + m_spacing;
                c->rc.bottom += m_border;
            }
            sp = m_spacing;
            y += m_rows.m_data[r]->height + sp;
        }
        h += m_border;
        int tw = m_border + m_spacing;
        for (int i = 0; i < m_ncols; i++)
            tw += colw[i] + m_spacing;
        width = m_border + tw;
        if (colx)
            delete colx;
    }
done:
    if (minw)
        delete minw;
    if (colw)
        delete colw;
    m_rc.right = m_rc.left + width;
    m_rc.bottom = m_spacing + m_rc.top + h;
    return 0;
}

/* 0x10011b70: moves the contents of each cell to their alignment */
int CIbTable::Align()
{
    int n;

    if (!m_rows.m_data || !(n = m_rows.m_count))
        return 0;
    for (int r = 0; r < n; r++)
    {
        IBROW *row = m_rows.m_data[r];
        IBCELL *c = row->cells.m_data;
        for (int nc = row->cells.m_count; nc > 0; nc--, c++)
        {
            unsigned ni = c->nitems;
            int bottom = 0;
            int ly = 0;
            int i = 0;
            if (!ni)
                continue;
            do
            {
                IBELEM **first = &c->items[i];
                IBELEM **p = first;
                int j = i;
                RECT *er;
                do
                {
                    er = ibel_Rect(*p);
                    if (bottom <= er->bottom)
                        bottom = er->bottom;
                    if (!ly)
                        ly = er->top;
                    j++;
                    p++;
                } while (ly == er->top && j < (int)ni);
                if (c->align || (c->nitems > 0 && (*first)->tag && (*first)->tag->saved.align))
                {
                    int w = 0;
                    int k;
                    for (k = i; k < j; k++)
                    {
                        er = ibel_Rect(first[k - i]);
                        w += er->right - er->left;
                    }
                    int dx;
                    if (!(c->align & 0xf) && c->nitems > 0 && (*first)->tag && !((*first)->tag->saved.align & 0xf))
                        dx = 0;
                    else
                    {
                        dx = (c->rc.right - c->rc.left) - w;
                        if ((c->align & 1) || (c->nitems > 0 && (*first)->tag && ((*first)->tag->saved.align & 1)))
                            dx >>= 1;
                    }
                    for (k = i; k < j; k++)
                    {
                        er = ibel_Rect(c->items[k]);
                        OffsetRect(er, dx, 0);
                        if (c->items[k]->type == 5)
                        {
                            OffsetRect(er, dx, 0);
                            ((CIbTable *)c->items[k]->obj)->Offset(dx, 0);
                        }
                    }
                }
                int dy = ((c->rc.bottom - c->border) - c->padding) - bottom;
                if (!(c->align & 0x20))
                {
                    if (!(c->align & 0x10))
                        dy = 0;
                    else
                        dy >>= 1;
                }
                for (; i < j; i++)
                    OffsetRect(ibel_Rect(c->items[i]), 0, dy);
                ni = c->nitems;
                i = j;
            } while (i < (int)ni);
        }
    }
    return 0;
}

/* 0x10011de0 */
int CIbTable::BeginRow(IBTAG *tag, RECT *pos)
{
    char *s;
    char *end;

    IBROW *row = new IBROW;
    if (!row)
        return E_OUTOFMEMORY;
    memset(row, 0, sizeof(IBROW));
    row->bg = m_bg;
    row->hasBg = m_hasBg;
    row->border = m_border;
    row->light = m_light;
    row->dark = m_dark;
    row->width = m_width;
    if ((s = ib_GetAttr("ALIGN", tag)) != 0)
    {
        if (!ib_StrCmp(s, "LEFT"))
            row->halign = 0;
        else if (!ib_StrCmp(s, "CENTER"))
            row->halign = 1;
        else if (!ib_StrCmp(s, "RIGHT"))
            row->halign = 2;
    }
    ib_GetAttr("BACKGROUND", tag);
    if ((s = ib_GetAttr("BGCOLOR", tag)) != 0)
    {
        unsigned long c = ib_AttrColor(s, &end);
        row->hasBg = 1;
        row->bg = c;
    }
    if ((s = ib_GetAttr("BORDERCOLOR", tag)) != 0)
    {
        row->dark = row->light = ib_AttrColor(s, &end);
    }
    if ((s = ib_GetAttr("BORDERCOLORDARK", tag)) != 0)
        row->dark = ib_AttrColor(s, &end);
    if ((s = ib_GetAttr("BORDERCOLORLIGHT", tag)) != 0)
        row->light = ib_AttrColor(s, &end);
    if ((s = ib_GetAttr("VALIGN", tag)) != 0)
    {
        if (!ib_StrCmp(s, "TOP"))
            row->valign = 0;
        else if (!ib_StrCmp(s, "CENTER"))
            row->valign = 1;
        else if (!ib_StrCmp(s, "BOTTOM"))
            row->valign = 2;
    }
    row->rc.top = m_border + m_spacing + pos->top;
    row->rc.left = m_border + m_spacing + pos->left;
    pos->top = pos->bottom = row->rc.top;
    pos->left = row->rc.left;
    m_rows.Add(row);
    m_row = row;
    m_nrows++;
    m_col = 0;
    return 0;
}

/* 0x10012080 */
int CIbTable::BeginCell(IBTAG *tag, RECT *pos)
{
    IBCELL c;
    char *s;
    char *end;

    memset(&c, 0, sizeof(c));
    if (!m_row)
        BeginRow(tag, pos);
    c.hasBg = m_row->hasBg;
    c.bg = m_row->bg;
    c.light = m_row->light;
    c.dark = m_row->dark;
    c.border = m_border;
    c.padding = m_padding;
    c.colspan = 1;
    if (tag->handler == ib_TagTH)
        c.align = 1;
    if ((s = ib_GetAttr("ALIGN", tag)) != 0)
    {
        if (!ib_StrCmp(s, "LEFT"))
            c.halign = 0;
        else if (!ib_StrCmp(s, "CENTER"))
            c.halign = 1;
        else if (!ib_StrCmp(s, "RIGHT"))
            c.halign = 2;
    }
    ib_GetAttr("BACKGROUND", tag);
    if ((s = ib_GetAttr("BGCOLOR", tag)) != 0)
    {
        unsigned long cl = ib_AttrColor(s, &end);
        c.hasBg = 1;
        c.bg = cl;
    }
    if ((s = ib_GetAttr("BORDERCOLOR", tag)) != 0)
    {
        c.light = c.dark = ib_AttrColor(s, &end);
    }
    if ((s = ib_GetAttr("BORDERCOLORDARK", tag)) != 0)
        c.dark = ib_AttrColor(s, &end);
    if ((s = ib_GetAttr("BORDERCOLORLIGHT", tag)) != 0)
        c.light = ib_AttrColor(s, &end);
    if ((s = ib_GetAttr("WIDTH", tag)) != 0)
        c.width = atol(s);
    if ((s = ib_GetAttr("HEIGHT", tag)) != 0)
        c.height = atol(s);
    if ((s = ib_GetAttr("COLSPAN", tag)) != 0)
        c.colspan = atol(s);
    if ((s = ib_GetAttr("ROWSPAN", tag)) != 0)
        c.rowspan = (short)atol(s);
    if ((s = ib_GetAttr("VALIGN", tag)) != 0)
    {
        if (!ib_StrCmp(s, "TOP"))
            c.valign = 0;
        else if (!ib_StrCmp(s, "CENTER"))
            c.valign = 1;
        else if (!ib_StrCmp(s, "BOTTOM"))
            c.valign = 2;
    }
    c.rc.top = pos->top;
    c.rc.left = pos->left;
    if (m_row)
    {
        m_row->cells.Add(c);
        m_cell = m_row->cells.At(m_row->cells.m_count - 1);
    }
    return 0;
}

/* 0x100123d0 */
int CIbTable::End(CIbLayout *lay, int unused, RECT *pos)
{
    if (m_row)
        EndRow(unused, pos);
    Layout(lay, 0);
    pos->top = pos->bottom = m_rc.bottom;
    pos->left = m_rc.right;
    return 0;
}

/* 0x10012410 */
int CIbTable::Clear()
{
    Reset();
    IBROW **rows = m_rows.At(0);
    for (int i = m_rows.m_count; i > 0; i--)
    {
        IBArrayM<IBCELL> *a = &(*rows)->cells;
        IBCELL *c = a->At(0);
        int n = a->m_count;
        for (int j = n; j > 0; j--, c++)
        {
            if (c->items)
            {
                delete c->items;
                c->items = 0;
            }
        }
        (*rows)->cells.Free();
        IBROW *row = *rows++;
        if (row)
            delete row;
    }
    return 0;
}

/* 0x100124d0 */
CIbTable::~CIbTable()
{
    Clear();
}
