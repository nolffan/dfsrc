/* layout.cpp -- IBrowse.dll: the document of a page: the tags, their
 * styles and the layout of the lines. 0x100078e0..0x1000decb in the
 * retail DLL.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ibrowse.h"

/* the count of a nested style that a closing tag decrements: it stays at
 * 0 when there are more closing tags than opening tags */
#define IBDEC(x) x = (x-- > 0) ? x-- : 0

/* a character entity (0x10 bytes) */
typedef struct IBENTITY
{
    const char *name;
    char ch;
    int exact;              /* compare the case */
    char len;               /* the length of name (set by the constructor) */
} IBENTITY;

/* a tag that the parser knows */
typedef struct IBTAGDEF
{
    IBTAGFN fn;
    const char *name;
} IBTAGDEF;

int ibtag_Bold(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Big(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_None(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Blockquote(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Br(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Center(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Comment(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Dl(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Dt(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Dd(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_H1(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_H2(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_H3(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_H4(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_H5(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_H6(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Hr(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Input(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Kbd(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Head(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Novax(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Plaintext(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Pre(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Small(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Strike(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Sub(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Sup(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Title(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Tr(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Td(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Tt(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Underline(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Code(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Italic(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_A(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Base(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Body(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Font(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Form(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Frame(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Frameset(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Img(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Li(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Meta(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Ol(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_P(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Table(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Ul(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Basefont(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);
int ibtag_Dir(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);

/* 0x10042060: the tags, in the order of their names */
IBTAGDEF g_Tags[] =
{
    { ibtag_Comment, "!--" },
    { ibtag_A, "a" },
    { ibtag_Italic, "address" },
    { ibtag_None, "area" },
    { ibtag_Bold, "b" },
    { ibtag_Base, "base" },
    { ibtag_Basefont, "basefont" },
    { ibtag_Big, "big" },
    { ibtag_None, "blink" },
    { ibtag_Blockquote, "blockquote" },
    { ibtag_Body, "body" },
    { ibtag_Br, "br" },
    { ibtag_None, "caption" },
    { ibtag_Center, "center" },
    { ibtag_Italic, "cite" },
    { ibtag_Code, "code" },
    { ibtag_Comment, "comment" },
    { ibtag_Italic, "dfn" },
    { ibtag_Dir, "dir" },
    { ibtag_None, "div" },
    { ibtag_Dl, "dl" },
    { ibtag_Dt, "dt" },
    { ibtag_Dd, "dd" },
    { ibtag_Italic, "em" },
    { ibtag_Font, "font" },
    { ibtag_Form, "form" },
    { ibtag_Frame, "frame" },
    { ibtag_Frameset, "frameset" },
    { ibtag_H1, "h1" },
    { ibtag_H2, "h2" },
    { ibtag_H3, "h3" },
    { ibtag_H4, "h4" },
    { ibtag_H5, "h5" },
    { ibtag_H6, "h6" },
    { ibtag_Head, "head" },
    { ibtag_Hr, "hr" },
    { ibtag_None, "html" },
    { ibtag_Italic, "i" },
    { ibtag_Input, "input" },
    { ibtag_Img, "img" },
    { ibtag_Kbd, "kbd" },
    { ibtag_Li, "li" },
    { ibtag_None, "listing" },
    { ibtag_None, "map" },
    { ibtag_None, "marquee" },
    { ibtag_None, "menu" },
    { ibtag_Meta, "meta" },
    { ibtag_None, "nobr" },
    { ibtag_Head, "noframes" },
    { ibtag_Novax, "novax" },
    { ibtag_Ol, "ol" },
    { ibtag_None, "option" },
    { ibtag_P, "p" },
    { ibtag_Plaintext, "plaintext" },
    { ibtag_Pre, "pre" },
    { ibtag_None, "select" },
    { ibtag_Strike, "s" },
    { ibtag_None, "samp" },
    { ibtag_None, "script" },
    { ibtag_Small, "small" },
    { ibtag_Strike, "strike" },
    { ibtag_Bold, "strong" },
    { ibtag_Sub, "sub" },
    { ibtag_Sup, "sup" },
    { ibtag_Table, "table" },
    { ibtag_None, "textarea" },
    { ibtag_Title, "title" },
    { ibtag_Tr, "tr" },
    { ibtag_Td, "td" },
    { ib_TagTH, "th" },
    { ibtag_Tt, "tt" },
    { ibtag_Underline, "u" },
    { ibtag_Ul, "ul" },
    { ibtag_None, "var" },
    { ibtag_None, "wbr" },
    { ibtag_Italic, "xmp" },
    { 0, 0 }
};

/* 0x100422c8: the character entities */
IBENTITY g_Entities[] =
{
    { "&quot;", (char)0x22, 0 },
    { "&amp;", (char)0x26, 0 },
    { "&lt;", (char)0x3c, 0 },
    { "&gt;", (char)0x3e, 0 },
    { "&copy;", (char)0xa9, 0 },
    { "&reg;", (char)0xae, 0 },
    { "&nbsp;", (char)0x20, 0 },
    { "&Agrave;", (char)0xc0, 1 },
    { "&Aacute;", (char)0xc1, 1 },
    { "&Acirc;", (char)0xc2, 1 },
    { "&Atilde;", (char)0xc3, 1 },
    { "&Auml;", (char)0xc4, 1 },
    { "&Aring;", (char)0xc5, 1 },
    { "&AElig;", (char)0xc6, 1 },
    { "&Ccedil;", (char)0xc7, 1 },
    { "&Egrave;", (char)0xc8, 1 },
    { "&Eacute;", (char)0xc9, 1 },
    { "&Ecirc;", (char)0xca, 1 },
    { "&Euml;", (char)0xcb, 1 },
    { "&ETH;", (char)0xd0, 1 },
    { "&Igrave;", (char)0xcc, 1 },
    { "&Iacute;", (char)0xcd, 1 },
    { "&Icirc;", (char)0xce, 1 },
    { "&Iuml;", (char)0xcf, 1 },
    { "&Ntilde;", (char)0xd1, 1 },
    { "&Ograve;", (char)0xd2, 1 },
    { "&Oacute;", (char)0xd3, 1 },
    { "&Ocirc;", (char)0xd4, 1 },
    { "&Otilde;", (char)0xd5, 1 },
    { "&Ouml;", (char)0xd6, 1 },
    { "&Oslash;", (char)0xd8, 1 },
    { "&Ugrave;", (char)0xd9, 1 },
    { "&Uacute;", (char)0xda, 1 },
    { "&Ucirc;", (char)0xdb, 1 },
    { "&Uuml;", (char)0xdc, 1 },
    { "&Yacute;", (char)0xdd, 1 },
    { "&THORN;", (char)0xde, 1 },
    { "&szlig;", (char)0xdf, 1 },
    { "&agrave;", (char)0xe0, 1 },
    { "&aacute;", (char)0xe1, 1 },
    { "&acirc;", (char)0xe2, 1 },
    { "&atilde;", (char)0xe3, 1 },
    { "&auml;", (char)0xe4, 1 },
    { "&aring;", (char)0xe5, 1 },
    { "&aelig;", (char)0xe6, 1 },
    { "&ccedil;", (char)0xe7, 1 },
    { "&egrave;", (char)0xe8, 1 },
    { "&eacute;", (char)0xe9, 1 },
    { "&ecirc;", (char)0xea, 1 },
    { "&euml;", (char)0xeb, 1 },
    { "&eth;", (char)0xf0, 1 },
    { "&igrave;", (char)0xec, 1 },
    { "&iacute;", (char)0xed, 1 },
    { "&icirc;", (char)0xee, 1 },
    { "&iuml;", (char)0xef, 1 },
    { "&ntilde;", (char)0xf1, 1 },
    { "&ograve;", (char)0xf2, 1 },
    { "&oacute;", (char)0xf3, 1 },
    { "&ocirc;", (char)0xf4, 1 },
    { "&otilde;", (char)0xf5, 1 },
    { "&ouml;", (char)0xf6, 1 },
    { "&oslash;", (char)0xf8, 1 },
    { "&ugrave;", (char)0xf9, 1 },
    { "&uacute;", (char)0xfa, 1 },
    { "&ucirc;", (char)0xfb, 1 },
    { "&uuml;", (char)0xfc, 1 },
    { "&yacute;", (char)0xfd, 1 },
    { "&yuml;", (char)0xff, 1 },
    { "&thorn;", (char)0xfe, 1 },
    { "&raquo;", (char)0xbb, 1 },
    { "&laquo;", (char)0xab, 1 },
    { 0, ' ', 0 }
};

/* 0x10007960: lets the pictures load and waits for them */
void CIbLayout::WaitLoads()
{
    SetEvent(m_event);
    while (m_loads > 0)
        Sleep(50);
}

/* 0x100079a0 */
long CIbLayout::GetWidth()
{
    return m_width;
}

/* 0x100079b0 */
long CIbLayout::GetHeight()
{
    return m_height;
}

/* 0x100079c0 */
unsigned CIbLayout::GetLineCount()
{
    return m_lines.m_count;
}

/* 0x100079d0: puts the text on the base line of each line and moves the
 * objects of a centred or right line */
int CIbLayout::AlignLines()
{
    IBLINE *line = m_lines.m_data;
    for (unsigned i = 0; i < m_lines.m_count; i++, line++) {
        IBELEM **items = line->items.m_data;
        int table = 0;
        unsigned j;
        for (j = 0; j < line->items.m_count; j++) {
            IBELEM *e = items[j];
            switch (e->type) {
            case 1:
                if (!table) {
                    CIbText *t = (CIbText *)e->obj;
                    OffsetRect(&t->m_rc, 0, line->base - t->m_font->ascent - t->m_rc.top + line->rc.top);
                }
                break;
            case 5:
                ((CIbTable *)e->obj)->Align();
                table = 1;
                break;
            }
        }
        if (line->align) {
            unsigned n = line->items.m_count;
            int w = 0;
            int x = 0;
            for (j = 0; j < n; j++) {
                IBELEM *e = items[j];
                if (!(e->flags & 0x20)) {
                    switch (e->type) {
                    case 5:
                        if (!w)
                            x = line->rc.left - ((RECT *)e->obj)->left;
                        w += ((RECT *)e->obj)->right - ((RECT *)e->obj)->left;
                        j = n;
                        break;
                    case 7:
                        if (!w)
                            x = line->rc.left - ((CIbObject *)e->obj)->m_rc.left;
                        w += ((CIbObject *)e->obj)->m_rc.right - ((CIbObject *)e->obj)->m_rc.left;
                        break;
                    default:
                        if (!w)
                            x = line->rc.left - ((RECT *)e->obj)->left;
                        w += ((RECT *)e->obj)->right - ((RECT *)e->obj)->left;
                        break;
                    }
                }
            }
            int dx = line->rc.right - line->rc.left - w;
            if (line->align & 1)
                dx >>= 1;
            dx += x;
            items = line->items.m_data;
            for (j = 0; j < line->items.m_count; j++) {
                IBELEM *e = items[j];
                if (!(e->flags & 0x20)) {
                    switch (e->type) {
                    case 5:
                        OffsetRect((RECT *)e->obj, dx, 0);
                        ((CIbTable *)e->obj)->Offset(dx, 0);
                        j = line->items.m_count;
                        break;
                    case 7:
                        OffsetRect(&((CIbObject *)e->obj)->m_rc, dx, 0);
                        break;
                    default:
                        OffsetRect((RECT *)e->obj, dx, 0);
                        break;
                    }
                }
            }
        }
    }
    return 0;
}

/* 0x10007b70: moves the lines after a change of the height of a line
 * (a picture that loaded) and puts the pictures on their alignment */
int CIbLayout::Relayout()
{
    IBLINE *line = m_lines.m_data;
    int moved = 0;
    int dy = 0;
    unsigned char valign;
    for (unsigned i = 0; i < m_lines.m_count; i++, line++) {
        int right = 0;
        int dx = 0;
        unsigned j;
        if (line->done) {
            for (j = 0; j < line->items.m_count; j++) {
                IBELEM *e = line->items.m_data[j];
                switch (e->type) {
                case 2:
                case 3:
                    valign = ((CIbImage *)e->obj)->GetFlag();
                    if (valign)
                        moved = 1;
                    break;
                case 1:
                    if (moved)
                        OffsetRect((RECT *)e->obj, 0, ((CIbText *)e->obj)->m_unknown10);
                    break;
                case 7:
                    if (moved)
                        OffsetRect(&((CIbObject *)e->obj)->m_rc, 0, ((CIbObject *)e->obj)->m_unknown14);
                    OffsetRect(&((CIbObject *)e->obj)->m_rc, 0, line->last.top - line->rc.top);
                    continue;
                case 5:
                    OffsetRect((RECT *)e->obj, 0, line->last.top - line->rc.top);
                    ((CIbTable *)e->obj)->Offset(0, line->last.top - line->rc.top);
                    ((CIbTable *)e->obj)->Layout(this, 1);
                    j = line->items.m_count;
                    continue;
                }
                OffsetRect((RECT *)e->obj, 0, line->last.top - line->rc.top);
            }
            CopyRect(&line->rc, &line->last);
            line->base = line->lastBase;
        } else {
            CopyRect(&line->last, &line->rc);
            line->lastBase = line->base;
            line->done = 1;
        }
        int bottom = line->rc.bottom;
        for (j = 0; j < line->items.m_count; j++) {
            IBELEM *e = line->items.m_data[j];
            switch (e->type) {
            case 5:
                {
                    RECT *r = (RECT *)e->obj;
                    if (r->left < right)
                        dx += right - r->left;
                    if (bottom <= r->bottom)
                        bottom = r->bottom;
                    OffsetRect(r, dx, dy);
                    right = ((RECT *)e->obj)->right;
                    ((CIbTable *)e->obj)->Offset(dx, dy);
                    j = line->items.m_count;
                }
                break;
            case 7:
                {
                    CIbObject *o = (CIbObject *)e->obj;
                    if (o->m_rc.left < right)
                        dx += right - o->m_rc.left;
                    if (bottom <= o->m_rc.bottom)
                        bottom = o->m_rc.bottom;
                    OffsetRect(&o->m_rc, dx, dy);
                    right = ((CIbObject *)e->obj)->m_rc.right;
                }
                break;
            default:
                {
                    RECT *r = (RECT *)e->obj;
                    if (r->left < right)
                        dx += right - r->left;
                    if (bottom <= r->bottom)
                        bottom = r->bottom;
                    OffsetRect(r, dx, dy);
                    right = ((RECT *)e->obj)->right;
                }
                break;
            }
        }
        int old = line->rc.bottom;
        line->rc.bottom = bottom;
        OffsetRect(&line->rc, 0, dy);
        dy += bottom - old;
        m_width = line->rc.bottom;
        moved = 0;
        for (j = 0; j < line->items.m_count; j++) {
            IBELEM *e = line->items.m_data[j];
            switch (e->type) {
            case 2:
            case 3:
                valign = ((CIbImage *)e->obj)->GetFlag();
                if (valign)
                    moved = 1;
                break;
            case 1:
                if (moved) {
                    CIbText *t = (CIbText *)e->obj;
                    int top = line->rc.top;
                    int off = t->m_rc.top - t->m_rc.bottom - top + line->rc.bottom;
                    if (valign == 0x10)
                        off >>= 1;
                    t = (CIbText *)e->obj;
                    if (top + off != t->m_rc.top) {
                        t->m_rc.bottom += top - t->m_rc.top + off;
                        ((CIbText *)e->obj)->m_rc.top = line->rc.top + off;
                        line->base += off;
                        ((CIbText *)e->obj)->m_unknown10 = -off;
                    }
                }
                break;
            case 7:
                if (moved) {
                    CIbObject *o = (CIbObject *)e->obj;
                    int top = line->rc.top;
                    int off = o->m_rc.top - o->m_rc.bottom - top + line->rc.bottom;
                    if (valign == 0x10)
                        off >>= 1;
                    o = (CIbObject *)e->obj;
                    if (top + off != o->m_rc.top) {
                        o->m_rc.bottom += top - o->m_rc.top + off;
                        ((CIbObject *)e->obj)->m_rc.top = line->rc.top + off;
                        ((CIbObject *)e->obj)->m_unknown14 = -off;
                    }
                }
                break;
            case 5:
                j = line->items.m_count;
                break;
            }
        }
    }
    AlignLines();
    return 0;
}

/* 0x10007f60: the width of the widest word or object of a cell */
int __stdcall ib_MinWidth(IBELEM **items, unsigned n)
{
    int max = 0;
    for (unsigned i = 0; i < n; i++) {
        switch (items[i]->type) {
        case 1:
            {
                const unsigned char *p = (const unsigned char *)((CIbText *)items[i]->obj)->m_text;
                int len = ib_strlen((const char *)p);
                int wide = ib_HasWide((const char *)p);
                while (len > 0) {
                    int k;
                    for (k = 0; !ib_IsSpace(p[k]) && k < len; k++)
                        ;
                    if (k < len)
                        k++;
                    int w = ib_TextWidth(((CIbText *)items[i]->obj)->m_font, p, k, wide);
                    if (max <= w)
                        max = w;
                    len -= k;
                    p += k;
                }
            }
            break;
        case 2:
        case 4:
        case 5:
            if (max <= ((RECT *)items[i]->obj)->right - ((RECT *)items[i]->obj)->left)
                max = ((RECT *)items[i]->obj)->right - ((RECT *)items[i]->obj)->left;
            break;
        }
    }
    return max;
}

/* the request of a picture: the page and the object of the picture */
typedef struct IBLOAD
{
    CIbLayout *doc;
    IBELEM *e;
} IBLOAD;

/* 0x10008070: the end of the download of a picture */
void ibl_OnPicture(int status, int unused, IBLOAD *req, const unsigned char *data, unsigned len)
{
    if (req->doc->m_loads > 0) {
        req->doc->m_loads--;
        req->doc->m_changed = 1;
        if (!g_Abort) {
            if (status >= 0 && data)
                ((CIbImage *)req->e->obj)->Load(data, len, 0, &req->doc->m_colors);
            else {
                HBITMAP hbm = (HBITMAP)LoadImageA(g_hInstance, MAKEINTRESOURCE(101), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
                if (hbm) {
                    ((CIbImage *)req->e->obj)->SetBitmap(hbm, 0, 0, &req->doc->m_colors);
                    DeleteObject(hbm);
                }
            }
        }
    }
    SetEvent(req->doc->m_event);
    delete req;
}

/* 0x10008130: adds the width of a space to rc */
int __stdcall ib_AddSpace(void *unused, IBFONT *f, RECT *rc)
{
    RECT r;
    CopyRect(&r, rc);
    int w = ib_TextWidth(f, (const unsigned char *)" ", 1, 0); r.right = r.left + w; if (r.top + f->height > r.bottom) r.bottom = r.top + f->height; r.left = r.right;
    CopyRect(rc, &r);
    return 0;
}

/* 0x100081a0: gives the controls of the page to their <input> tags */
void CIbLayout::KeepControls()
{
    IBLINE *line = m_lines.m_data;
    for (unsigned i = 0; i < m_lines.m_count; i++, line++) {
        IBELEM **items = line->items.m_data;
        for (unsigned j = 0; j < line->items.m_count; j++) {
            IBELEM *e = items[j];
            if (e->type == 4) {
                e->tag->control = (CIbControl *)e->obj;
                e->obj = 0;
            }
        }
    }
}

/* 0x10008200: reads a character entity (&name; or &#n;) */
short __stdcall ib_Entity(char **pp)
{
    char *e = *pp;
    while (*e != ';' && *e)
        e++;
    if ((*pp)[1] == '#') {
        char c = (char)atol(*pp + 2);
        *pp = e + 1;
        return c;
    }
    for (IBENTITY *t = g_Entities; t->name; t++) {
        int r;
        if (t->exact)
            r = strncmp(t->name, *pp, t->len);
        else
            r = ib_StrNICmp(t->name, *pp, t->len);
        if (!r) {
            *pp = e + 1;
            return t->ch;
        }
    }
    *pp = e + 1;
    return ' ';
}

/* 0x100082a0: the marker of a list item: type 1 <ul>, 2 <ol>, 3 <dir>;
 * style is the TYPE attribute (its first character), n the number */
long __stdcall ib_ListMarker(int type, int style, int n, char *out)
{
    char one[4];
    char five[3];
    switch (type) {
    case 3:
        *(unsigned long *)out = 0x2020b0;
        return 0;
    case 2:
        switch (style) {
        case 'A':
            {
                int k;
                if (n > 26) {
                    out[0] = (char)(n / 26) + '@';
                    out[1] = (char)n - (char)(n / 26) * 26 + 'A';
                    k = 2;
                } else {
                    out[0] = (char)n + '@';
                    k = 1;
                }
                out[k++] = '.';
                out[k++] = ' ';
                out[k] = 0;
            }
            return 0;
        case 'a':
            {
                int k;
                if (n > 26) {
                    out[0] = (char)(n / 26) + '`';
                    out[1] = (char)n - (char)(n / 26) * 26 + 'a';
                    k = 2;
                } else {
                    out[0] = (char)n + '`';
                    k = 1;
                }
                out[k] = '.';
                k++;
                out[k] = ' ';
                k++;
                out[k] = ' ';
                out[k + 1] = 0;
            }
            return 0;
        case 'i':
            *(unsigned long *)one = 'mcxi';
            memcpy(five, "vld", 3);
            goto roman;
        case 'I':
            *(unsigned long *)one = 'MCXI';
            memcpy(five, "VLD", 3);
        roman:
            {
                if (n < 1 || n > 9999)
                    break;
                char buf[20];
                memset(out, 0, 20);
                memset(buf, 0, 20);
                for (int pos = 0; pos < 3; pos++) {
                    int d = n % 10;
                    int k;
                    n /= 10;
                    switch (d) {
                    case 1:
                    case 2:
                    case 3:
                        for (k = 0; k < d; k++) {
                            strcpy(buf, out);
                            sprintf(out, "%c%s", one[pos], buf);
                        }
                        break;
                    case 4:
                        strcpy(buf, out);
                        sprintf(out, "%c%c%s", one[pos], five[pos], buf);
                        break;
                    case 5:
                    case 6:
                    case 7:
                    case 8:
                        for (k = 5; k < d; k++) {
                            strcpy(buf, out);
                            sprintf(out, "%c%s", one[pos], buf);
                        }
                        strcpy(buf, out);
                        sprintf(out, "%c%s", five[pos], buf);
                        break;
                    case 9:
                        strcpy(buf, out);
                        sprintf(out, "%c%c%s", one[pos], one[pos + 1], buf);
                        break;
                    }
                }
                int k;
                for (k = 1; k < n; k++) {
                    strcpy(buf, out);
                    sprintf(out, "%c%s", one[3], buf);
                }
                strcpy(buf, out);
                sprintf(out, "%s.  ", buf);
            }
            return 0;
        default:
            sprintf(out, "%d.  ", n);
            return 0;
        }
        break;
    case 1:
        switch (style) {
        case 'D':
        case 'd':
            *(unsigned long *)out = 0x202095;
            return 0;
        case 'C':
        case 'c':
            *(unsigned long *)out = 0x2020b0;
            return 0;
        case 'S':
        case 's':
            *(unsigned long *)out = 0x20202a;
            return 0;
        }
        break;
    }
    return E_FAIL;
}

/* 0x10008720: the default colours of a page */
void CIbLayout::SetDefaultColors()
{
    m_colors.c[0x16] = 0xff00ff;
    m_colors.c[0x17] = 0xff00ff;
    m_colors.c[1] = 0xffffff;
    m_colors.c[5] = 0xffffff;
    m_colors.c[0x15] = 0xff0000;
    m_colors.c[6] = 0xc0c0c0;
    m_colors.c[8] = 0;
    m_colors.c[0xf] = 0xd0d0d0;
    m_colors.c[0x14] = 0xe8e8e8;
    m_colors.c[0x10] = 0x606060;
    m_colors.c[0x12] = 0;
    m_colors.c[4] = 0xd4d0c8;
    m_colors.c[7] = 0;
    m_colors.c[0] = 0xb4b0a8;
    m_colors.c[0x1a] = 0xd0d0d0;
    m_colors.c[0x18] = 0xe8e8e8;
    m_colors.c[0x19] = 0x606060;
    m_colors.c[0x1b] = 0;
    m_colors.c[0xd] = 0xe40000;
    m_colors.c[0xe] = 0xe4e4;
    m_colors.c[0x11] = 0xb4b0a8;
    m_unknown80 = 2;
}

/* 0x100087b0: <b>, <strong> */
int ibtag_Bold(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            IBDEC(t->style.bold);
            t->style.change = 0x10000;
        }
    } else {
        t->style.bold++;
        t->style.change = 0x10000;
    }
    return 0;
}

/* 0x10008810: <big> */
int ibtag_Big(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.size = open->saved.size;
            IBDEC(t->style.bold);
            t->style.change = 0x10000;
        }
    } else {
        t->style.size += 2;
        t->style.bold++;
        t->style.change = 0x10000;
    }
    return 0;
}

/* 0x10008880: the tags that change nothing */
int ibtag_None(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    return 1;
}

/* 0x10008890: <blockquote> */
int ibtag_Blockquote(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.change = 0x32;
            t->style.align = open->saved.align;
        }
    } else {
        t->style.change = 0xb;
        t->style.align = 0;
    }
    return 0;
}

/* 0x100088d0: <br> */
int ibtag_Br(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    t->style.change = 4;
    return 0;
}

/* 0x100088e0: <center> */
int ibtag_Center(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.change = 4;
            t->style.align = open->saved.align;
        }
    } else {
        t->style.change = 0x100000;
        t->style.align = 1;
    }
    return 0;
}

/* 0x10008920: <!-- -->, <comment> */
int ibtag_Comment(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (!ib_StrNICmp(*pp, "!--", 3)) {
        for (;;) {
            while (**pp != '-' && **pp)
                (*pp)++;
            if (!**pp)
                break;
            if (!ib_StrNICmp(*pp, "-->", 3)) {
                *pp += 2;
                return 1;
            }
            (*pp)++;
        }
    } else {
        while (**pp != '>' && **pp)
            (*pp)++;
    }
    return 1;
}

/* 0x100089b0: <dl> */
int ibtag_Dl(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.change = 0x14;
            t->style.list = open->saved.list;
            t->style.number = open->saved.number;
            t->style.unknown16 = open->saved.unknown16;
        }
    } else {
        t->style.change = 5;
        t->style.list = 3;
        t->style.unknown16 = 0;
        t->style.number = 0;
    }
    return 0;
}

/* 0x10008a00: <dt> */
int ibtag_Dt(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open)
            t->style.change = 4;
    } else
        t->style.change = 0x100000;
    return 0;
}

/* 0x10008a30: <dd> */
int ibtag_Dd(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open)
            t->style.change = 0x34;
    } else
        t->style.change = 0xd;
    return 0;
}

/* 0x10008a60: <h1> */
int ibtag_H1(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.size = open->saved.size;
            IBDEC(t->style.bold);
            t->style.change = 0x10002;
            t->style.align = open->saved.align;
        }
    } else {
        int size = (int)((t->style.size * 0.4) + (double)t->style.size);
        if (size < 21)
            size = 21;
        t->style.size = (signed char)size;
        t->style.bold++;
        t->style.change = 0x10002;
        t->style.align = 0;
    }
    return 0;
}

/* 0x10008af0: <h2> */
int ibtag_H2(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.size = open->saved.size;
            IBDEC(t->style.bold);
            t->style.change = 0x10002;
            t->style.align = open->saved.align;
        }
    } else {
        int size = (int)((t->style.size * 0.3) + (double)t->style.size);
        if (size < 18)
            size = 18;
        t->style.size = (signed char)size;
        t->style.bold++;
        t->style.change = 0x10002;
        t->style.align = 0;
    }
    return 0;
}

/* 0x10008b80: <h3> */
int ibtag_H3(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.size = open->saved.size;
            IBDEC(t->style.bold);
            t->style.change = 0x10402;
            t->style.align = open->saved.align;
        }
    } else {
        int size = (int)((t->style.size * 0.2) + (double)t->style.size);
        if (size < 15)
            size = 15;
        t->style.size = (signed char)size;
        t->style.bold++;
        t->style.change = 0x10102;
        t->style.align = 0;
    }
    return 0;
}

/* 0x10008c10: <h4> */
int ibtag_H4(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            IBDEC(t->style.bold);
            t->style.change = 0x10802;
            t->style.align = open->saved.align;
        }
    } else {
        t->style.size = t->style.size < 12 ? 12 : t->style.size;
        t->style.bold++;
        t->style.change = 0x10202;
        t->style.align = 0;
    }
    return 0;
}

/* 0x10008c90: <h5> */
int ibtag_H5(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            IBDEC(t->style.bold);
            IBDEC(t->style.italic);
            t->style.change = 0x10802;
            t->style.align = open->saved.align;
        }
    } else {
        t->style.size = t->style.size < 12 ? 12 : t->style.size;
        t->style.bold++;
        t->style.italic++;
        t->style.change = 0x10202;
        t->style.align = 0;
    }
    return 0;
}

/* 0x10008d40: <h6> */
int ibtag_H6(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.size = open->saved.size;
            IBDEC(t->style.bold);
            t->style.change = 0x10012;
            t->style.align = open->saved.align;
        }
    } else {
        int size = (int)((double)t->style.size - t->style.size * 0.1);
        if (size < 9)
            size = 9;
        t->style.size = (signed char)size;
        t->style.bold++;
        t->style.change = 0x10003;
        t->style.align = 0;
    }
    return 0;
}

/* 0x10008dd0: <hr> */
int ibtag_Hr(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    t->style.change = 0x40000;
    if (!t->closing)
        t->type = 3;
    return 0;
}

/* 0x10008df0: <input> */
int ibtag_Input(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing)
        return 0;
    if (!doc->m_view->GetURL()) {
        t->value = 0;
        t->type = 4;
        return 0;
    }
    t->value = new char[strlen(doc->m_view->GetURL()) + 1];
    strcpy(t->value, doc->m_view->GetURL());
    t->type = 4;
    return 0;
}

/* 0x10008e70: <kbd> */
int ibtag_Kbd(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            IBDEC(t->style.fixed);
            t->style.face = 0;
            t->style.change = 0x10000;
        }
    } else {
        t->style.fixed++;
        t->style.face = 0;
        t->style.change = 0x10000;
    }
    return 0;
}

/* 0x10008ee0: <head>, <noframes> */
int ibtag_Head(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open)
            IBDEC(t->style.head);
    } else
        t->style.head++;
    return 0;
}

/* 0x10008f20: <novax> */
int ibtag_Novax(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (!t->closing)
        t->type = 7;
    return 0;
}

/* 0x10008f40: <plaintext> */
int ibtag_Plaintext(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            IBDEC(t->style.pre);
            IBDEC(t->style.fixed);
            t->style.face = 0;
            t->style.change = 0x10000;
        }
    } else {
        t->style.pre++;
        t->style.fixed++;
        t->style.face = 0;
        t->style.change = 0x10000;
    }
    return 0;
}

/* 0x10008fd0: <pre> */
int ibtag_Pre(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    return ibtag_Plaintext(doc, pp, t, open);
}

/* 0x10008fe0: <small> */
int ibtag_Small(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.size = open->saved.size;
            t->style.change = 0x10000;
        }
    } else {
        t->style.size -= 2;
        t->style.change = 0x10000;
    }
    return 0;
}

/* 0x10009020: <s>, <strike> */
int ibtag_Strike(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            IBDEC(t->style.strike);
            t->style.change = 0x10000;
        }
    } else {
        t->style.strike++;
        t->style.change = 0x10000;
    }
    return 0;
}

/* 0x10009080: <sub> */
int ibtag_Sub(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            IBDEC(t->style.sub);
            t->style.size = open->saved.size;
            t->style.change = 0x10000;
        }
    } else {
        t->style.sub++;
        int size = (int)(t->style.size * 0.65);
        if (size < 8)
            size = 8;
        t->style.size = (signed char)size;
        t->style.change = 0x10000;
    }
    return 0;
}

/* 0x10009110: <sup>. RETAIL BUG: the opening tag does not count the
 * style, so the closing tag only decrements it. */
int ibtag_Sup(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            IBDEC(t->style.sup);
            t->style.size = open->saved.size;
            t->style.change = 0x10000;
        }
    } else {
        int size = (int)(t->style.size * 0.65);
        if (size < 8)
            size = 8;
        t->style.size = (signed char)size;
        t->style.change = 0x10000;
    }
    return 0;
}

/* 0x100091a0: <title>: the text to </title> is the title of the page */
int ibtag_Title(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (!t->closing) {
        char *start = ++*pp;
        while (**pp) {
            if (**pp == '<' && !ib_StrNICmp(*pp, "</TITLE", 7)) {
                *pp += 7;
                break;
            }
            ++*pp;
        }
        char *title = new char[*pp - start - 6];
        memcpy(title, start, *pp - start - 7);
        title[*pp - start - 7] = 0;
        if (doc->m_view)
            doc->m_view->SetTitle(title);
        if (title)
            delete title;
    }
    return 0;
}

/* 0x10009260: <tr> */
int ibtag_Tr(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open)
            t->style.change = 0x1000000;
    } else
        t->style.change = 0x800000;
    return 0;
}

/* 0x10009290: <td> */
int ibtag_Td(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.change = 0x4000000;
            t->style.align = open->saved.align;
        }
    } else {
        t->style.change = 0x2000000;
        t->style.align = 0;
    }
    return 0;
}

/* 0x100092d0: <th> */
int ib_TagTH(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.change = 0x4010000;
            IBDEC(t->style.bold);
        }
    } else {
        t->style.change = 0x2010000;
        t->style.bold++;
    }
    return 0;
}

/* 0x10009320: <tt> */
int ibtag_Tt(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            IBDEC(t->style.fixed);
            t->style.face = open->saved.face;
            t->style.change = 0x10000;
        }
    } else {
        t->style.fixed++;
        t->style.face = 0;
        t->style.change = 0x10000;
    }
    return 0;
}

/* 0x10009390: <u> */
int ibtag_Underline(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            IBDEC(t->style.underline);
            t->style.change = 0x10000;
        }
    } else {
        t->style.underline++;
        t->style.change = 0x10000;
    }
    return 0;
}

/* 0x100093f0: puts the entries of a at the position pos */
template <class T> int IBArray<T>::InsertAt(unsigned pos, IBArray<T> *a)
{
    T *p = (T *)malloc((m_count + m_grow + a->m_count) * sizeof(T));
    if (!p)
        return E_OUTOFMEMORY;
    memcpy(p, m_data, pos * sizeof(T));
    memcpy(p + pos, a->m_data, a->m_count * sizeof(T));
    memcpy(p + pos + a->m_count, m_data + pos, (m_count - pos) * sizeof(T));
    if (m_data) {
        free(m_data);
        m_data = 0;
    }
    m_data = p;
    m_size = m_grow + m_count + a->m_count;
    m_count += a->m_count;
    return 0;
}
template int IBArray<IBELEM *>::InsertAt(unsigned pos, IBArray<IBELEM *> *a);

/* 0x100094d0: frees the lines and their objects */
void CIbLayout::FreeLines()
{
    IBLINE *line = m_lines.m_data;
    for (unsigned i = 0; i < m_lines.m_count; i++, line++) {
        IBELEM **items = line->items.m_data;
        for (unsigned j = 0; j < line->items.m_count; j++) {
            IBELEM *e = items[j];
            if (e->link) {
                free(e->link);
                e->link = 0;
            }
            switch (e->type) {
            case 1:
                {
                    CIbText *o = (CIbText *)e->obj;
                    if (o) {
                        o->Reset();
                        free(o);
                        e->obj = 0;
                    }
                }
                break;
            case 2:
            case 3:
                {
                    CIbImage *o = (CIbImage *)e->obj;
                    if (o) {
                        o->CIbImage::~CIbImage();
                        free(o);
                        e->obj = 0;
                    }
                }
                break;
            case 4:
                {
                    CIbControl *o = (CIbControl *)e->obj;
                    if (o) {
                        o->CIbControl::~CIbControl();
                        free(o);
                        e->obj = 0;
                    }
                }
                break;
            case 5:
                {
                    CIbTable *o = (CIbTable *)e->obj;
                    if (o) {
                        o->CIbTable::~CIbTable();
                        free(o);
                        e->obj = 0;
                    }
                }
                break;
            case 7:
                {
                    CIbObject *o = (CIbObject *)e->obj;
                    if (o) {
                        o->CIbObject::~CIbObject();
                        free(o);
                        e->obj = 0;
                    }
                }
                break;
            }
            free(e);
        }
        line->items.Free();
    }
    m_lines.Free();
}

/* 0x10009620: <code> */
int ibtag_Code(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    return ibtag_Tt(doc, pp, t, open);
}

/* 0x10009630: <address>, <cite>, <dfn>, <em>, <i>, <xmp> */
int ibtag_Italic(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            IBDEC(t->style.italic);
            t->style.change = 0x10000;
        }
    } else {
        t->style.italic++;
        t->style.change = 0x10000;
    }
    return 0;
}

/* 0x10009690: the value of the attribute name of a tag, or 0 */
char *ib_GetAttr(const char *name, IBTAG *tag)
{
    if (!tag)
        return 0;
    for (IBATTR *a = tag->attrs; a; a = a->next)
        if (!ib_StrCmp(a->name, name))
            return a->value;
    return 0;
}
