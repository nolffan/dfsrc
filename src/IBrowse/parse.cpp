/* parse.cpp -- IBrowse.dll: the parser of a page and the layout of its
 * objects. 0x100096d0..0x1000decb in the retail DLL.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ibrowse.h"

/* 0x10009820: adds the control of an <input> tag at pos */
int CIbLayout::AddInput(IBTAG *tag, RECT *pos)
{
    IBELEM *e = new IBELEM;
    if (!e)
        return E_OUTOFMEMORY;
    memset(e, 0, sizeof(IBELEM));
    e->obj = new CIbControl;
    if (!e->obj)
        return E_OUTOFMEMORY;
    e->type = 4;
    unsigned long flags = 7;
    char *name = ib_GetAttr("NAME", tag);
    int type = 4;
    char *s = ib_GetAttr("TYPE", tag);
    if (s) {
        if (!ib_StrNICmp(s, "BUTTON", 6))
            type = 1;
        else if (!ib_StrNICmp(s, "CHECKBOX", 8))
            type = 3;
        else if (!ib_StrNICmp(s, "HIDDEN", 8))
            type = 7;
        else if (!ib_StrNICmp(s, "IMAGE", 8))
            type = 8;
        else if (!ib_StrNICmp(s, "PASSWORD", 8)) {
            type = 4;
            flags = 0x27;
        } else if (!ib_StrNICmp(s, "RADIO", 8))
            type = 2;
        else if (!ib_StrNICmp(s, "SUBMIT", 8)) {
            flags = 0x87;
            type = 1;
        }
    }
    char *value = ib_GetAttr("VALUE", tag);
    ib_GetAttr("SIZE", tag);
    if ((s = ib_GetAttr("MAXLENGTH", tag)) != 0)
        ((CIbControl *)e->obj)->SetMaxLength(atol(s));
    ib_GetAttr("SRC", tag);
    ib_GetAttr("ALIGN", tag);
    ib_GetAttr("DISABLED", tag);
    if (ib_GetAttr("READONLY", tag))
        flags |= 0x40;
    if (tag->control) {
        ((CIbControl *)e->obj)->Copy(tag->control);
        if (tag->control) {
            CIbControl *c = tag->control;
            c->CIbControl::~CIbControl();
            operator delete(c);
            tag->control = 0;
        }
    } else {
        ((CIbControl *)e->obj)->SetFlags(flags);
        ((CIbControl *)e->obj)->SetType(type);
        ((CIbControl *)e->obj)->SetText(value);
    }
    ((CIbControl *)e->obj)->SetName(name);
    ((CIbControl *)e->obj)->SetValue(tag->value);
    int w, h;
    ((CIbControl *)e->obj)->GetSize(&w, &h);
    RECT rc;
    SetRect(&rc, pos->left, pos->top, pos->left + w, pos->top + h);
    ((CIbControl *)e->obj)->SetRect(&rc);
    pos->bottom = max(pos->top + h + 2, pos->bottom);
    pos->left += w;
    if (!tag->saved.unknown2a)
        m_lines.m_data[m_lines.m_count - 1].align = tag->style.align;
    e->tag = tag;
    if (pos->left > m_right) {
        pos->top += h + 2;
        pos->left = m_left;
    }
    m_lines.m_data[m_lines.m_count - 1].items.Add(e);
    return 0;
}

/* 0x10009b60: adds the plug-in of an <object> tag at pos */
int CIbLayout::AddObject(IBTAG *tag, RECT *pos)
{
    char *name = ib_GetAttr("OBJECT", tag);
    if (name) {
        IBELEM *e = new IBELEM;
        if (!e)
            return E_OUTOFMEMORY;
        memset(e, 0, sizeof(IBELEM));
        e->obj = new CIbObject;
        if (!e->obj) {
            delete e;
            return E_OUTOFMEMORY;
        }
        e->type = 7;
        char *s;
        int w = 0;
        if ((s = ib_GetAttr("WIDTH", tag)) != 0)
            w = atoi(s);
        int h = 0;
        if ((s = ib_GetAttr("HEIGHT", tag)) != 0)
            h = atoi(s);
        unsigned long bg;
        if ((s = ib_GetAttr("BGCOLOR", tag)) != 0) {
            char *end;
            bg = ib_AttrColor(s, &end);
        } else
            bg = m_colors.c[5];
        char *data = ib_GetAttr("DATA", tag);
        char *version = ib_GetAttr("VERSION", tag);
        char *src = ib_GetAttr("SRC", tag);
        SetRect(&((CIbObject *)e->obj)->m_rc, pos->left, pos->top, pos->left + w, pos->top + h);
        if (((CIbObject *)e->obj)->Create(name, (int)version, (int)src, w, h, bg, (int)data) >= 0) {
            if (!tag->saved.unknown2a)
                m_lines.m_data[m_lines.m_count - 1].align = tag->style.align;
            m_lines.m_data[m_lines.m_count - 1].items.Add(e);
        } else {
            if (e->obj) {
                CIbObject *o = (CIbObject *)e->obj;
                o->CIbObject::~CIbObject();
                operator delete(o);
                e->obj = 0;
            }
            delete e;
        }
        pos->left += w;
        pos->bottom = max(pos->bottom, h + pos->top);
    }
    return 0;
}

/* 0x10009dc0: adds the picture of an <img> tag at pos; a GIF file is
 * read as the PCX file of the same name */
int CIbLayout::AddImage(IBTAG *tag, int w, int h, RECT *pos)
{
    IBELEM *e = new IBELEM;
    if (!e)
        return E_OUTOFMEMORY;
    memset(e, 0, sizeof(IBELEM));
    char *src;
    if (!tag->value)
        src = 0;
    else {
        src = new char[strlen(tag->value) + 1];
        strcpy(src, tag->value);
    }
    for (char *p = strchr(src, '.'); p; p = strchr(p + 1, '.')) {
        if (!ib_StrNICmp(p, ".GIF", 4)) {
            *++p = 'P';
            *++p = 'C';
            *++p = 'X';
            break;
        }
    }
    e->obj = new CIbImage;
    if (!e->obj)
        return E_OUTOFMEMORY;
    e->type = 2;
    e->flags = 0;
    e->tag = tag;
    char *s;
    int border;
    if ((s = ib_GetAttr("BORDER", tag)) != 0)
        border = atol(s);
    else
        border = tag->saved.anchor > 0 ? 2 : 0;
    int ismap = 0;
    if (ib_GetAttr("ISMAP", tag))
        ismap = 1;
    unsigned char align = tag->saved.align;
    if ((s = ib_GetAttr("ALIGN", tag)) != 0) {
        if (!ib_StrCmp(s, "TOP"))
            align = 0;
        else if (!ib_StrCmp(s, "MIDDLE"))
            align = 0x10;
        else if (!ib_StrCmp(s, "BOTTOM"))
            align = 0x20;
    }
    if (!tag->saved.unknown2a)
        m_lines.m_data[m_lines.m_count - 1].align = tag->style.align;
    m_changed = 1;
    if (ibcache_Has(m_view->GetBase(), src)) {
        char *data;
        unsigned len;
        if (ibcache_Get(m_view->GetBase(), src, &data, &len) >= 0) {
            ((CIbImage *)e->obj)->SetSize(w, h);
            ((CIbImage *)e->obj)->SetBorder(border, m_colors.c[0x15]);
            ((CIbImage *)e->obj)->SetData(ismap);
            ((CIbImage *)e->obj)->SetFlag(align);
            if (((CIbImage *)e->obj)->Load((const unsigned char *)data, len, pos, &m_colors) >= 0)
                m_lines.m_data[m_lines.m_count - 1].items.Add(e);
            if (data) {
                delete data;
                data = 0;
            }
            SetEvent(m_event);
        }
    } else {
        HBITMAP hbm = (HBITMAP)LoadImageA(g_hInstance, MAKEINTRESOURCE(102), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
        if (hbm) {
            e->flags = 0;
            e->link = 0;
            ((CIbImage *)e->obj)->SetSize(w, h);
            ((CIbImage *)e->obj)->SetBorder(border, m_colors.c[0x15]);
            ((CIbImage *)e->obj)->SetData(ismap);
            ((CIbImage *)e->obj)->SetFlag(align);
            if (((CIbImage *)e->obj)->SetBitmap(hbm, 0, pos, &m_colors) >= 0)
                m_lines.m_data[m_lines.m_count - 1].items.Add(e);
            DeleteObject(hbm);
            IBLOAD *req = new IBLOAD;
            if (!req)
                return E_OUTOFMEMORY;
            req->doc = this;
            req->e = e;
            m_loads++;
            ibfetch_Get(m_view->GetBase(), src, ibl_OnPicture, req);
        }
    }
    pos->left = pos->right + 1;
    if (src)
        delete src;
    return 0;
}

/* 0x1000a1d0: adds the marker of a list item (<li>) at pos */
int CIbLayout::AddMarker(IBTAG *tag, IBFONT *font, RECT *pos)
{
    RECT rc;
    CopyRect(&rc, pos);
    IBELEM *e = new IBELEM;
    if (!e)
        return E_OUTOFMEMORY;
    memset(e, 0, sizeof(IBELEM));
    e->obj = new CIbText;
    if (!e->obj)
        return E_OUTOFMEMORY;
    char text[128];
    e->type = 1;
    e->tag = tag;
    ListMarker(tag->style.list, tag->style.listType, tag->style.number, text);
    int w = ib_TextWidth(font, (const unsigned char *)text, ib_strlen(text), 0);
    rc.right = rc.left + w;
    if (rc.top + font->height > rc.bottom)
        rc.bottom = rc.top + font->height;
    if (((CIbText *)e->obj)->Set(text, ib_strlen(text), &rc, font, tag->saved.color, m_colors.c[1], 0) >= 0)
        m_lines.m_data[m_lines.m_count - 1].items.Add(e);
    rc.left = rc.right;
    CopyRect(pos, &rc);
    return 0;
}

/* 0x1000a350: breaks the text e of the cell c into lines of the width */
int CIbLayout::WrapText(IBCELL *c, IBELEM *e, int width)
{
    IBArrayM<IBELEM *> parts;
    unsigned len = ib_strlen(((CIbText *)e->obj)->m_text);
    const unsigned char *p = (const unsigned char *)((CIbText *)e->obj)->m_text;
    int wide = ib_HasWide((const char *)p);
    RECT rc;
    CopyRect(&rc, &((CIbText *)e->obj)->m_rc);
    width += c->rc.left;
    int first = 1;
    c->rc.bottom = c->rc.top;
    for (;;) {
        IBELEM *n = new IBELEM;
        if (!n)
            return E_OUTOFMEMORY;
        memset(n, 0, sizeof(IBELEM));
        /* Retail: n->obj = new CIbText. Its unwind block (the delete when the
         * constructor throws) is at -0x30(%ebp) in retail and at -0x40 here,
         * so that block of ours has no place in the retail image. Until the
         * stack slots of WrapText agree, the memory and the constructor are
         * separate (the same code, without the unwind block). */
        CIbText *t = (CIbText *)operator new(sizeof(CIbText));
        if (t)
            t->CIbText::CIbText();
        n->obj = t;
        if (!n->obj)
            return E_OUTOFMEMORY;
        n->type = 1;
        n->tag = e->tag;
        n->flags = e->flags;
        if (!e->link)
            n->link = 0;
        else {
            n->link = new char[strlen(e->link) + 1];
            strcpy(n->link, e->link);
        }
        unsigned k;
        unsigned prev;
        for (;;) {
            k = 0;
            do {
                prev = k;
                while (!ib_IsSpace(p[k])) {
                    if (k >= len)
                        goto measure;
                    k++;
                }
                if (k < len)
                    k++;
            measure:
                rc.right = rc.left + ib_TextWidth(((CIbText *)e->obj)->m_font, p, k, wide);
                if (rc.bottom < ((CIbText *)e->obj)->m_font->height + rc.top)
                    rc.bottom = ((CIbText *)e->obj)->m_font->height + rc.top;
            } while (rc.right < width && k < len);
            if (rc.right <= width)
                goto fits;
            if (prev || (prev = k, rc.left == ((CIbText *)e->obj)->m_rc.left))
                break;
            c->rc.bottom += rc.bottom - rc.top;
            rc.top += ((CIbText *)e->obj)->m_font->height;
            rc.left = ((CIbText *)e->obj)->m_rc.left;
            rc.right = rc.left;
        }
        rc.right = ((CIbText *)e->obj)->m_rc.left + ib_TextWidth(((CIbText *)e->obj)->m_font, p, prev, wide);
        k = prev;
        if (rc.bottom < ((CIbText *)e->obj)->m_font->height + rc.top)
            rc.bottom = ((CIbText *)e->obj)->m_font->height + rc.top;
    fits:
        if (!first || len != k) {
            first = 0;
            if (((CIbText *)n->obj)->Set((const char *)p, k, &rc, ((CIbText *)e->obj)->m_font,
                                         ((CIbText *)e->obj)->m_color, ((CIbText *)e->obj)->m_bg, wide) >= 0) {
                parts.Add(n);
                IBELEM **items = (IBELEM **)operator new(c->nitems * 4 + 4);
                memcpy(items, c->items, c->nitems * 4);
                if (c->items) {
                    delete c->items;
                    c->items = 0;
                }
                c->items = items;
                items[c->nitems] = n;
                c->nitems++;
            }
            rc.left = rc.right;
            p += k;
            len -= k;
            if (len)
                continue;
            IBLINE *line = m_lines.m_data;
            for (unsigned i = 0; i < m_lines.m_count; i++, line++) {
                for (unsigned j = 0; j < line->items.m_count; j++) {
                    if (line->items.m_data[j] == e) {
                        m_lines.m_data[i].items.InsertAt(j, &parts);
                        IBArray<IBELEM *> *a = &m_lines.m_data[i].items;
                        if (a->m_count) {
                            memcpy(&a->m_data[j + parts.m_count], &a->m_data[j + parts.m_count + 1],
                                   (a->m_count - (j + parts.m_count)) * 4);
                            a->m_count--;
                        }
                        break;
                    }
                }
            }
            c->rc.bottom = c->border + c->padding + rc.bottom;
            if (e->link) {
                delete e->link;
                e->link = 0;
            }
            if (e->obj) {
                CIbText *t = (CIbText *)e->obj;
                t->Reset();
                operator delete(t);
                e->obj = 0;
            }
            delete e;
        } else {
            if (n->obj) {
                CIbText *t = (CIbText *)n->obj;
                t->Reset();
                operator delete(t);
                n->obj = 0;
            }
            if (n->link) {
                delete n->link;
                n->link = 0;
            }
            delete n;
            c->rc.bottom += c->padding + c->border - rc.top + rc.bottom;
            IBELEM **items = (IBELEM **)operator new(c->nitems * 4 + 4);
            memcpy(items, c->items, c->nitems * 4);
            if (c->items) {
                delete c->items;
                c->items = 0;
            }
            c->items = items;
            items[c->nitems] = e;
            c->nitems++;
        }
        break;
    }
    return 0;
}

/* 0x1000a870: reads the attributes of a tag to the '>' */
int CIbLayout::ParseAttrs(char **pp, IBTAG *tag)
{
    char *p = *pp;
    do {
        while (ib_IsSpace(*p))
            p++;
        if (*p == '>')
            return 0;
        char *s = p;
        while (isalnum(*p) || *p == '-')
            p++;
        unsigned n = p - s;
        if (!n)
            return 0;
        IBPAIR a;
        a.name = new char[n + 1];
        memcpy(a.name, s, n);
        a.name[n] = 0;
        if (*p != '=') {
            a.value = new char[1];
            *a.value = 0;
        } else {
            p++;
            while (ib_IsSpace(*p) && *p != '>')
                p++;
            s = p;
            if (*s == '"' || *s == '\'') {
                p++; while (*p != *s) p++; s++;
            } else {
                for (p = s; !ib_IsSpace(*p) && *p != '>'; p++)
                    ;
            }
            n = p - s;
            a.value = new char[n + 1];
            memcpy(a.value, s, n);
            a.value[n] = 0;
        }
        tag->attrs.Add(0, &a);
        while (ib_IsSpace(*p) || *p == '"' || *p == '\'')
            p++;
    } while (*p != '>');
    *pp = p;
    return 0;
}

/* the open tag of the handler fn that the closing tag closes */
static __forceinline IBTAGNODE *ibp_FindOpen(IBTAGNODE *t, IBTAGFN fn, IBTAG *tag)
{
    for (; t; t = t->up) {
        if (t->handler == fn && !t->closing && !t->matched) {
            t->matched = 1;
            tag->open = t;
            return t;
        }
    }
    return 0;
}

/* 0x1000aa00: reads a tag: finds its handler, the open tag that a closing
 * tag closes, its style and its attributes, and calls the handler */
int CIbLayout::ParseTag(char **pp, IBTAGNODE *parent, IBTAG *tag)
{
    int closing = 0;
    IBTAGNODE *open = 0;
    (*pp)++;
    while (**pp == ' ' || **pp == '\t' || **pp == '\n' || **pp == '\r')
        (*pp)++;
    if (**pp == '/') {
        closing = 1;
        do
            (*pp)++;
        while (**pp == ' ' || **pp == '\t' || **pp == '\n' || **pp == '\r');
    }
    char *p = *pp;
    while (*p && *p != '>' && *p != '!' && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r')
        p++;
    IBTAGDEF *d;
    for (d = g_Tags; d->name; d++)
        if (!ib_StrNICmp(d->name, *pp, p - *pp))
            break;
    if (d->name) {
        *pp = p;
        tag->handler = d->fn;
        tag->closing = closing;
        if (closing)
            open = ibp_FindOpen(parent, d->fn, tag);
        tag->saved = parent->style;
        tag->style = tag->saved;
        tag->style.change = 0;
        if (d->fn != ibtag_Comment)
            ParseAttrs(pp, tag);
        d->fn(this, pp, tag, open);
    }
    while (**pp != '>' && **pp)
        (*pp)++;
    if (**pp == '>')
        (*pp)++;
    return 0;
}

/* the count of a nested style that a closing tag decrements: it stays at
 * 0 when there are more closing tags than opening tags */
#define IBDEC(x) x = (x-- > 0) ? x-- : 0

/* 0x1000abb0: <a> */
int ibtag_A(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.color = open->saved.color;
            IBDEC(t->style.underline);
            t->style.change = 0x10000;
            IBDEC(t->style.anchor);
        }
    } else if (ib_GetAttr("HREF", t)) {
        t->style.color = t->style.link;
        t->style.underline++;
        t->style.change = 0x10000;
        t->style.anchor++;
    }
    return 0;
}

/* 0x1000ac50: <base> */
int ibtag_Base(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (!t->closing) {
        char *href = ib_GetAttr("HREF", t);
        if (href)
            doc->m_view->SetLocation(href);
    }
    return 0;
}

/* 0x1000ac80: <body> */
int ibtag_Body(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    char *s;
    char *end;
    if (!t->closing) {
        int fixed = 0;
        if ((s = ib_GetAttr("BGPROPERTIES", t)) != 0 && !strcmp(s, "FIXED"))
            fixed = 1;
        if ((s = ib_GetAttr("BACKGROUND", t)) != 0)
            doc->m_view->SetBackground(s, fixed);
        if ((s = ib_GetAttr("TEXT", t)) != 0)
            t->style.color = ib_AttrColor(s, &end);
        if ((s = ib_GetAttr("LINK", t)) != 0)
            doc->m_colors.c[0x15] = t->style.link = ib_AttrColor(s, &end);
        if ((s = ib_GetAttr("ALINK", t)) != 0)
            doc->m_colors.c[0x16] = ib_AttrColor(s, &end);
        if ((s = ib_GetAttr("BGCOLOR", t)) != 0)
            doc->m_colors.c[1] = ib_AttrColor(s, &end);
        if ((s = ib_GetAttr("SCROLLTRACKCOLOR", t)) != 0)
            doc->m_colors.c[0] = ib_AttrColor(s, &end);
        if ((s = ib_GetAttr("SCROLLCOLOR", t)) != 0)
            doc->m_colors.c[0x1a] = ib_AttrColor(s, &end);
        if ((s = ib_GetAttr("SCROLLHIGHCOLOR", t)) != 0)
            doc->m_colors.c[0x18] = ib_AttrColor(s, &end);
        if ((s = ib_GetAttr("SCROLLLOWCOLOR", t)) != 0)
            doc->m_colors.c[0x19] = ib_AttrColor(s, &end);
        if ((s = ib_GetAttr("SCROLLTEXTCOLOR", t)) != 0)
            doc->m_colors.c[0x1b] = ib_AttrColor(s, &end);
        if ((s = ib_GetAttr("SCROLLWIDTH", t)) != 0)
            doc->m_unknown80 = atol(s);
    }
    return 0;
}

/* 0x1000af50: <font> */
int ibtag_Font(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    char *s;
    if (t->closing) {
        if (open) {
            t->style.change = 0x10000;
            if (ib_GetAttr("SIZE", open))
                t->style.size = open->saved.size;
            if (ib_GetAttr("COLOR", open))
                t->style.color = open->saved.color;
            if (ib_GetAttr("FACE", open))
                t->style.face = open->saved.face;
            if (ib_GetAttr("ANTIALIAS", open))
                t->style.antialias = open->saved.antialias;
        }
        return 0;
    }
    if ((s = ib_GetAttr("SIZE", t)) != 0) {
        if (*s >= '0' && *s <= '9')
            t->style.size = (char)atol(s) * 7;
        else
            t->style.size = (signed char)(int)(atol(s) * 0.1 * t->style.size + (int)t->style.size);
        t->style.change = 0x10000;
    }
    char *end;
    if ((s = ib_GetAttr("COLOR", t)) != 0)
        t->style.color = ib_AttrColor(s, &end);
    if ((s = ib_GetAttr("FACE", t)) != 0)
        t->style.face = s;
    if ((s = ib_GetAttr("LINK", t)) != 0)
        t->style.link = ib_AttrColor(s, &end);
    if (ib_GetAttr("ANTIALIAS", t))
        t->style.antialias++;
    return 0;
}

/* 0x1000b0f0: <form> */
int ibtag_Form(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (!t->closing) {
        IBFORMDEF f;
        char *s;
        memset(&f, 0, sizeof(f));
        if ((s = ib_GetAttr("NAME", t)) != 0) {
            f.name = new char[strlen(s) + 1];
            strcpy(f.name, s);
        }
        if ((s = ib_GetAttr("ACTION", t)) != 0) {
            f.action = new char[strlen(s) + 1];
            strcpy(f.action, s);
        }
        if ((s = ib_GetAttr("ENCTYPE", t)) != 0) {
            f.enctype = new char[strlen(s) + 1];
            strcpy(f.enctype, s);
        }
        if ((s = ib_GetAttr("METHOD", t)) != 0 && !ib_StrCmp(s, "GET"))
            f.get = 1;
        doc->m_view->AddFormDef(&f);
        if (f.name) {
            delete f.name;
            f.name = 0;
        }
        if (f.action) {
            delete f.action;
            f.action = 0;
        }
        if (f.enctype) {
            delete f.enctype;
            f.enctype = 0;
        }
    }
    return 0;
}

/* 0x1000b270: <frame>. RETAIL BUG: without SCROLLING, the value of
 * scrolling is not set. */
int ibtag_Frame(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (!t->closing) {
        char *s = ib_GetAttr("SRC", t);
        if (s) {
            IBFRAMEDEF f;
            char *end;
            f.src = new char[strlen(s) + 1];
            strcpy(f.src, s);
            if ((s = ib_GetAttr("BORDERCOLOR", t)) != 0) {
                f.border = ib_AttrColor(s, &end);
                f.hasBorder = 1;
            } else
                f.hasBorder = 0;
            if ((s = ib_GetAttr("SCROLLING", t)) != 0) {
                if (!ib_StrCmp(s, "YES"))
                    f.scrolling = 1;
                else
                    f.scrolling = ib_StrCmp(s, "AUTO") ? 0 : 2;
            }
            doc->m_view->AddFrame(&f);
        }
    }
    return 0;
}

/* 0x1000b390: <frameset>. RETAIL BUG: the array of the sizes has one
 * entry less than the sizes that the function writes. */
int ibtag_Frameset(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing)
        return 0;
    IBFRAMESET fs;
    char *s;
    char *end;
    if ((s = ib_GetAttr("FRAMEBORDER", t)) != 0) {
        if (!ib_StrCmp(s, "NO") || !ib_StrCmp(s, "0"))
            fs.frameBorder = 0;
        else
            fs.frameBorder = 1;
    }
    if ((s = ib_GetAttr("FRAMESPACING", t)) != 0)
        fs.spacing = atol(s);
    else
        fs.spacing = 2;
    if ((s = ib_GetAttr("BORDER", t)) != 0)
        fs.spacing = atol(s);
    if ((s = ib_GetAttr("BORDERCOLOR", t)) != 0)
        fs.border = ib_AttrColor(s, &end);
    else
        fs.border = 0;
    if ((s = ib_GetAttr("COLS", t)) != 0)
        fs.rows = 0;
    else if ((s = ib_GetAttr("ROWS", t)) != 0)
        fs.rows = 1;
    if (s) {
        int n = 0;
        for (char *p = s; *p; p++)
            if (*p == ',')
                n++;
        fs.sizes = new long[n];
        if (fs.sizes && (fs.count = n + 1, *s)) {
            int i = 0;
            do {
                fs.sizes[i++] = atol(s);
                while (*s != ',' && *s)
                    s++;
                if (*s == ',')
                    s++;
            } while (*s);
        }
    } else
        fs.sizes = 0;
    doc->m_view->SetFrameset(&fs);
    return 0;
}

/* 0x1000b550: <img> */
int ibtag_Img(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (!t->closing) {
        char *src = ib_GetAttr("SRC", t);
        if (!src)
            return 1;
        t->value = new char[strlen(src) + 1];
        strcpy(t->value, src);
        t->type = 2;
    }
    return 0;
}

/* 0x1000b5c0: <li> */
int ibtag_Li(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.listType = open->saved.listType;
            t->style.number = open->saved.number;
            t->style.list = open->saved.list;
        }
    } else {
        t->style.number++;
        t->style.change = 4;
        t->type = 6;
        char *s = ib_GetAttr("TYPE", t);
        if (s)
            t->style.listType = *s;
    }
    return 0;
}

/* 0x1000b620: <meta>. RETAIL BUG: CHARSET= is compared on its first 4
 * characters only, and the value starts 4 characters after the match.
 * Without URL= or CHARSET=, the buffer is not initialized. */
int ibtag_Meta(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    char buf[1024];
    if (t->closing)
        return 0;
    char *equiv = ib_GetAttr("HTTP-EQUIV", t);
    if (equiv) {
        if (!ib_StrCmp(equiv, "refresh")) {
            char *p = ib_GetAttr("CONTENT", t);
            if (!p)
                return 0;
            char *content = p;
            while (*p && *p != ';')
                p++;
            if (*p) {
                for (; *p; p++)
                    if (!ib_StrNICmp(p, "URL=", 4))
                        break;
                if (*p) {
                    p += 4;
                    if (*p == '"' || *p == '\'')
                        p++;
                    int i = 0;
                    while (*p && *p != '"' && *p != '\'')
                        buf[i++] = *p++;
                    buf[i] = 0;
                }
            }
            if (doc->m_view)
                doc->m_view->Refresh(atol(content), buf);
        } else if (!ib_StrCmp(equiv, "Content-Type")) {
            char *p = ib_GetAttr("CONTENT", t);
            if (!p)
                return 0;
            while (*p && *p != ';')
                p++;
            if (*p) {
                for (; *p; p++)
                    if (!ib_StrNICmp(p, "CHARSET=", 4))
                        break;
                if (*p) {
                    p += 4;
                    if (*p == '"' || *p == '\'')
                        p++;
                    int i = 0;
                    while (*p && *p != '"' && *p != '\'')
                        buf[i++] = *p++;
                    buf[i] = 0;
                }
            }
            if (doc->m_view)
                doc->m_view->SetCharset(buf);
        }
    } else {
        char *name = ib_GetAttr("NAME", t);
        if (name) {
            char *content = ib_GetAttr("CONTENT", t);
            if (content)
                doc->m_view->AddMeta(name, content);
        }
    }

    return 0;
}

/* 0x1000b850: <ol> */
int ibtag_Ol(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.change = 0x14;
            t->style.list = open->saved.list;
            t->style.number = open->saved.number;
            t->style.listType = open->saved.listType;
        }
    } else {
        t->style.change = 5;
        t->style.list = 2;
        char *s = ib_GetAttr("TYPE", t);
        if (s)
            t->style.listType = *s;
        else
            t->style.listType = 0;
        s = ib_GetAttr("START", t);
        if (s)
            t->style.number = (short)atol(s) - 1;
        else
            t->style.number = 0;
    }
    return 0;
}

/* 0x1000b8e0: <p> */
int ibtag_P(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    char *s;
    if (t->closing) {
        t->style.change = 2;
        if ((s = ib_GetAttr("ALIGN", open)) != 0) {
            if (!ib_StrCmp(s, "LEFT") || !ib_StrCmp(s, "CENTER") || !ib_StrCmp(s, "RIGHT"))
                t->style.align = open->saved.align;
        }
    } else {
        t->style.change = 2;
        if ((s = ib_GetAttr("ALIGN", t)) != 0) {
            if (!ib_StrCmp(s, "LEFT"))
                t->style.align = 0;
            else if (!ib_StrCmp(s, "CENTER"))
                t->style.align = 1;
            else if (!ib_StrCmp(s, "RIGHT"))
                t->style.align = 2;
        }
    }
    return 0;
}

/* 0x1000b9c0: <table> */
int ibtag_Table(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            IBDEC(t->style.unknown2a);
            t->style.change = 0x400000;
        }
    } else {
        t->style.change = 0;
        char *s = ib_GetAttr("ALIGN", t);
        if (s) {
            t->style.change |= 0x100000;
            if (!ib_StrCmp(s, "LEFT"))
                t->style.tab.halign = 0;
            else if (!ib_StrCmp(s, "CENTER"))
                t->style.tab.halign = 1;
            else if (!ib_StrCmp(s, "RIGHT"))
                t->style.tab.halign = 2;
        }
        t->style.change |= 0x200000;
        t->type = 5;
        t->style.unknown2a++;
    }
    return 0;
}

/* 0x1000bab0: <ul> */
int ibtag_Ul(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    if (t->closing) {
        if (open) {
            t->style.change = 0x14;
            t->style.list = open->saved.list;
            t->style.number = open->saved.number;
            t->style.listType = open->saved.listType;
        }
    } else {
        t->style.change = 5;
        t->style.list = 1;
        t->style.number = 0;
        char *s = ib_GetAttr("TYPE", t);
        if (s)
            t->style.listType = *s;
        else
            t->style.listType = 'd';
    }
    return 0;
}

/* the gap to the next object; puts the object after the last object of
 * the cell with the gap of the object before it */
#define IBL_NEXTGAP() \
    if (i + 1 < n) { \
        dx = ((RECT *)items[i + 1]->obj)->left - ((RECT *)items[i]->obj)->right; \
        dy = ((RECT *)items[i + 1]->obj)->bottom - ((RECT *)items[i]->obj)->bottom; \
    } \
    if (c->items) { \
        ((RECT *)items[i]->obj)->bottom = ((RECT *)c->items[c->nitems - 1]->obj)->bottom + ody; \
        int w = ((RECT *)items[i]->obj)->right - ((RECT *)items[i]->obj)->left; \
        ((RECT *)items[i]->obj)->left = ((RECT *)c->items[c->nitems - 1]->obj)->right + odx; \
        ((RECT *)items[i]->obj)->right = ((RECT *)items[i]->obj)->left + w; \
    } \
    odx = dx; \
    ody = dy;

/* 0x1000bbf0: puts the objects of a cell into lines of the width */
int CIbLayout::LayoutCell(IBCELL *c, int width)
{
    int dx = 0;
    int dy = 0;
    IBELEM **items = c->items;
    unsigned n = c->nitems;
    int odx = 0;
    int ody = 0;
    c->items = 0;
    c->nitems = 0;
    int bottom = 0;
    for (unsigned i = 0; i < n; i++) {
        switch (items[i]->type) {
        case 1: {
            IBL_NEXTGAP();
            int old = ((RECT *)items[i]->obj)->bottom;
            WrapText(c, items[i], width);
            int b = ((RECT *)c->items[c->nitems - 1]->obj)->bottom;
            if (bottom <= b)
                bottom = b;
            int d = b - old;
            if (d > 0)
                for (unsigned j = i + 1; j < n; j++)
                    OffsetRect((RECT *)items[j]->obj, 0, d);

            break;
        }
        default: {
            IBL_NEXTGAP();
            int b = ((RECT *)items[i]->obj)->bottom;
            if (bottom <= b)
                bottom = b;
            IBELEM **a = (IBELEM **)operator new(c->nitems * sizeof(IBELEM *) + sizeof(IBELEM *));
            memcpy(a, c->items, c->nitems * sizeof(IBELEM *));
            if (c->items) {
                delete c->items;
                c->items = 0;
            }
            c->items = a;
            a[c->nitems] = items[i];
            c->nitems++;
            break;
        }
        }
    }
    c->rc.bottom = bottom;
    if (items)
        delete items;
    return 0;
}

/* 0x1000be80: adds the line of an <hr> tag at pos and starts a new line */
int CIbLayout::AddRule(IBTAG *tag, RECT *pos)
{
    IBELEM *e = new IBELEM;
    if (!e)
        return E_OUTOFMEMORY;
    memset(e, 0, sizeof(IBELEM));
    int w = m_right - m_left;
    char *s;
    int size;
    if ((s = ib_GetAttr("SIZE", tag)) != 0)
        size = atoi(s);
    else
        size = 1;
    unsigned long color;
    char *end;
    if ((s = ib_GetAttr("COLOR", tag)) != 0)
        color = ib_AttrColor(s, &end);
    else
        color = tag->style.color;
    pos->top += 2;
    e->obj = new CIbImage;
    if (!e->obj)
        return E_OUTOFMEMORY;
    e->type = 3;
    if (!tag->saved.unknown2a)
        m_lines.m_data[m_lines.m_count - 1].align = tag->style.align;
    e->tag = tag;
    if (((CIbImage *)e->obj)->CreateSolid(w, size, color, pos) >= 0)
        m_lines.m_data[m_lines.m_count - 1].items.Add(e);
    pos->top = pos->bottom += 2;
    m_lines.m_data[m_lines.m_count - 1].rc.bottom = pos->top;
    IBLINE line;
    memset(&line, 0, sizeof(line));
    line.rc.left = m_left;
    line.rc.top = pos->top;
    line.rc.right = m_right;
    m_lines.Add(line);
    return 0;
}

/* 0x1000c080: adds the text of a tag at pos; breaks the text into lines
 * at the spaces */
int CIbLayout::AddText(IBTAG *tag, IBFONT *font, RECT *pos)
{
    unsigned len = ib_strlen(tag->value);
    const unsigned char *text = (const unsigned char *)tag->value;
    int utf8 = ib_HasWide((const char *)text);
    int bottom = pos->bottom;
    RECT rc;
    CopyRect(&rc, pos);
    do {
        IBELEM *e = new IBELEM;
        if (!e)
            return E_OUTOFMEMORY;
        memset(e, 0, sizeof(IBELEM));
        e->obj = new CIbText;
        if (!e->obj)
            return E_OUTOFMEMORY;
        e->type = 1;
        e->tag = tag;
        unsigned n;
        if (!tag->style.unknown2a) {
            unsigned start;
            n = 0;
        retry:
            do {
                start = n;
                while (!ib_IsSpace(text[n]) && n < len)
                    n++;
                if (n < len)
                    n++;
                rc.right = rc.left + ib_TextWidth(font, text, n, utf8);
                rc.bottom = rc.top + font->height;
            } while (rc.right < m_right && n < len);
            if (rc.right > m_right) {
                if (!start) {
                    if (rc.left != m_left) {
                        rc.left = m_left;
                        rc.top += font->height;
                        m_lines.m_data[m_lines.m_count - 1].rc.bottom =
                            max(m_lines.m_data[m_lines.m_count - 1].rc.bottom, rc.top);
                        m_lines.m_data[m_lines.m_count - 1].base =
                            max(m_lines.m_data[m_lines.m_count - 1].base, font->ascent);
                        IBLINE line;
                        memset(&line, 0, sizeof(line));
                        line.rc.left = m_left;
                        line.rc.top = rc.top;
                        line.rc.right = m_right;
                        m_lines.Add(line);
                        n = 0;
                        goto retry;
                    }
                } else
                    n = start;
                rc.right = rc.left + ib_TextWidth(font, text, n, utf8);
                rc.bottom = rc.top + font->height;
            }
            m_lines.m_data[m_lines.m_count - 1].align = tag->style.align;
        } else {
            n = len;
            rc.right = rc.left + ib_TextWidth(font, text, len, utf8);
            rc.bottom = rc.top + font->height;
        }
        if (((CIbText *)e->obj)->Set((const char *)text, n, &rc, font, tag->saved.color,
                                     m_colors.c[1], utf8) >= 0)
            m_lines.m_data[m_lines.m_count - 1].items.Add(e);
        m_lines.m_data[m_lines.m_count - 1].base =
            max(m_lines.m_data[m_lines.m_count - 1].base, font->ascent);
        rc.left = rc.right;
        text += n;
        len -= n;
    } while (len);
    CopyRect(pos, &rc);
    pos->bottom = max(pos->bottom, bottom);
    return 0;
}

/* the last line of the layout */
#define IBL_LAST (m_lines.m_data[m_lines.m_count - 1])

/* 0x1000c420: applies the changes of a tag to the margins and the lines;
 * opens and closes the tables */
int CIbLayout::ApplyStyle(int relayout, IBTAG *tag, IBFONT *font, RECT *pos)
{
    if (tag->style.change & 0x100)
        m_left += 10;
    else if (tag->style.change & 0x400)
        m_left -= 10;
    if (tag->style.change & 0x200)
        m_left += 20;
    else if (tag->style.change & 0x800)
        m_left -= 20;
    if (tag->style.change & 1)
        m_left += 35;
    else if (tag->style.change & 0x10)
        m_left -= 35;
    if (tag->style.change & 8)
        m_right -= 35;
    else if (tag->style.change & 0x20)
        m_right += 35;
    if (tag->style.change & 2) {
        pos->bottom = pos->top = font->height + 2 + pos->bottom;
        pos->left = m_left;
        IBL_LAST.rc.bottom = pos->top;
        if (!tag->saved.unknown2a) {
            IBLINE line;
            memset(&line, 0, sizeof(line));
            line.rc.left = m_left;
            line.rc.right = m_right;
            line.rc.top = pos->top;
            m_lines.Add(line);
        }
    }
    if (tag->style.change & 0x40004) {
        int y;
        if (pos->top == pos->bottom)
            y = pos->top + 6;
        else
            y = max(font->height + 2 + pos->top, pos->bottom + 2);
        pos->bottom = pos->top = y;
        pos->left = m_left;
        IBL_LAST.rc.bottom = pos->top;
        if (!tag->saved.unknown2a) {
            IBLINE line;
            memset(&line, 0, sizeof(line));
            line.rc.top = pos->top;
            line.rc.left = m_left;
            line.rc.right = m_right;
            m_lines.Add(line);
        }
    }
    if ((tag->style.change & 0x100000) && pos->left != m_left) {
        int y;
        if (pos->top == pos->bottom)
            y = pos->top + 10;
        else
            y = max(font->height + 2 + pos->top, pos->bottom + 2);
        pos->bottom = pos->top = y;
        pos->left = m_left;
        IBL_LAST.rc.bottom = pos->top;
        if (!tag->saved.unknown2a) {
            IBLINE line;
            memset(&line, 0, sizeof(line));
            line.rc.top = pos->top;
            line.rc.left = m_left;
            line.rc.right = m_right;
            m_lines.Add(line);
        }
    }
    if (pos->left < m_left)
        pos->left = m_left;
    if (!relayout) {
        CIbTable *t;
        if (tag->style.unknown2a > 0) {
            if (tag->style.change & 0x200000) {
                t = new CIbTable;
                if (!t)
                    return E_OUTOFMEMORY;
                m_tables.Push(t);
                IBELEM *e = new IBELEM;
                if (!e)
                    return E_OUTOFMEMORY;
                memset(e, 0, sizeof(IBELEM));
                e->obj = m_tables.m_data[m_tables.m_count - 1];
                e->type = 5;
                e->tag = tag;
                if (!tag->saved.unknown2a) {
                    pos->bottom = pos->top = font->height + 2 + pos->bottom;
                    pos->left = m_left;
                    IBL_LAST.rc.bottom = pos->top;
                    IBLINE line;
                    memset(&line, 0, sizeof(line));
                    line.rc.top = pos->top;
                    line.rc.left = m_left;
                    line.rc.right = m_right;
                    m_lines.Add(line);
                    line.items.Free();
                    IBL_LAST.items.Add(e);
                    IBL_LAST.align = tag->style.align;
                    IBL_LAST.rc.bottom = pos->bottom;
                } else {
                    IBL_LAST.items.Add(e);
                    IBL_LAST.rc.bottom = pos->bottom;
                }
                t->Begin(m_right - m_left, (IBPAGESTYLE *)&m_colors, tag, pos);
            }
            t = m_tables.m_data[m_tables.m_count - 1];
            if (tag->style.change & 0x2000000)
                t->BeginCell(tag, pos);
            else if (tag->style.change & 0x4000000)
                t->EndCell((int)tag, pos);
            if (tag->style.change & 0x800000)
                t->BeginRow(tag, pos);
            else if (tag->style.change & 0x1000000)
                t->EndRow((int)tag, pos);
        }
        if (tag->style.change & 0x400000) {
            m_tables.Pop(&t);
            t->End(this, (int)tag, pos);
            if (!tag->style.unknown2a) {
                IBL_LAST.rc.bottom = pos->bottom;
                pos->bottom = pos->top = pos->bottom + 2;
                pos->left = m_left;
                IBLINE line;
                memset(&line, 0, sizeof(line));
                line.rc.top = pos->top;
                line.rc.left = m_left;
                line.rc.right = m_right;
                m_lines.Add(line);
            }
        }
    }
    return 0;
}

/* 0x1000c9c0: <basefont> */
int ibtag_Basefont(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    return ibtag_Font(doc, pp, t, open);
}

/* 0x1000c9d0: <dir> */
int ibtag_Dir(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open)
{
    return ibtag_Ul(doc, pp, t, open);
}

/* 0x1000c9e0: puts the tags of the list into lines and objects. RETAIL
 * BUG: a HEIGHT in percent stops the read of WIDTH, and a WIDTH in
 * percent clears HEIGHT. */
int CIbLayout::Layout(IBTagList *tags)
{
    IBTAGNODE *node = tags->m_head;
    IBFONT *font = 0;
    m_changed = 0;
    RECT rc;
    SetRect(&rc, 0, 15, 0, 0);
    {
        IBLINE line;
        memset(&line, 0, sizeof(line));
        line.rc.left = m_left;
        line.rc.right = m_right;
        line.rc.top = rc.top;
        m_lines.Add(line);
    }
    for (; node && !g_Abort; node = node->next) {
        if ((node->style.change & 0x10000) || !font) {
            int flags = 0;
            if (node->style.bold > 0)
                flags = 1;
            if (node->style.italic > 0)
                flags |= 8;
            if (node->style.strike > 0)
                flags |= 4;
            if (node->style.underline > 0)
                flags |= 2;
            if (node->style.fixed > 0)
                flags |= 0x10;
            if (node->style.antialias > 0)
                flags |= 0x20;
            font = g_Fonts.GetFont2(node->style.face, node->style.size, flags);
        }
        ApplyStyle(0, node, font, &rc);
        if (node->style.head)
            continue;
        unsigned first = m_lines.m_count - 1;
        unsigned count = IBL_LAST.items.m_count;
        switch (node->type) {
        case 6:
            AddMarker(node, font, &rc);
            continue;
        case 1:
            AddText(node, font, &rc);
            break;
        case 2: {
            int h = -1;
            int w = -1;
            char *s = ib_GetAttr("HEIGHT", node);
            if (s && s[strlen(s) - 1] == '%')
                h = atoi(s) * m_unknown98 / 100;
            else {
                if (s)
                    h = atoi(s);
                s = ib_GetAttr("WIDTH", node);
                if (s) {
                    if (s[strlen(s) - 1] == '%') {
                        w = atoi(s) * m_unknown94 / 100;
                        h = -1;
                    } else
                        w = atoi(s);
                }
            }
            AddImage(node, w, h, &rc);
            break;
        }
        case 3:
            AddRule(node, &rc);
            break;
        case 4:
            AddInput(node, &rc);
            break;
        case 7:
            AddObject(node, &rc);
            break;
        case 5:
            if (m_tables.m_count > 1) {
                CIbTable *t = m_tables.m_data[m_tables.m_count - 2];
                if (t) {
                    IBELEM *e = m_lines.m_data[first].items.m_data[m_lines.m_data[first].items.m_count - 1];
                    e->flags |= 0x20;
                    t->AddItem(e);
                }
            }
            continue;
        case 8:
            AddSpace(node, font, &rc);
            break;
        default:
            continue;
        }
        if (node->saved.anchor > 0) {
            for (unsigned i = first; i < m_lines.m_count; i++) {
                for (unsigned j = (i == first) ? count : 0; j < m_lines.m_data[i].items.m_count; j++) {
                    IBELEM *e = m_lines.m_data[i].items.m_data[j];
                    IBTAGNODE *a;
                    for (a = node; a; a = a->up)
                        if (a->handler == ibtag_A && !a->closing)
                            break;
                    if (!a)
                        continue;
                    IBATTR *at;
                    for (at = a->attrs.m_head; at; at = at->next)
                        if (!ib_StrCmp(at->data.name, "HREF"))
                            break;
                    if (!at || !at->data.value)
                        continue;
                    e->link = ib_ResolveUrl(m_view->GetBase(), at->data.value);
                    for (at = a->attrs.m_head; at; at = at->next)
                        if (!ib_StrCmp(at->data.name, "USECOMMERCIALBROWSER"))
                            break;
                    if (at && at->data.value)
                        e->flags |= 2;
                    e->flags |= 1;
                }
            }
        }
        if (node->saved.unknown2a > 0) {
            CIbTable *t = m_tables.m_data[m_tables.m_count - 1];
            for (unsigned i = first; i < m_lines.m_count; i++) {
                for (unsigned j = (i == first) ? count : 0; j < m_lines.m_data[i].items.m_count; j++) {
                    IBELEM *e = m_lines.m_data[i].items.m_data[j];
                    e->flags |= 0x20;
                    t->AddItem(e);
                }
            }
        }
    }
    IBL_LAST.rc.bottom = rc.bottom;
    m_width = rc.bottom;
    return 0;
}

/* 0x1000ced0 */
IBTAGNODE *IBTAGNODE::InsertTagAfter(IBTAG *v)
{
    IBTAGNODE *n = new IBTAGNODE;
    if (!n)
        return 0;
    *(IBTAG *)n = *v;
    n->up = this;
    n->next = next;
    if (next)
        next->up = n;
    next = n;
    return n;
}

/* 0x1000cf40 */
IBTAGNODE *IBTAGNODE::InsertTagBefore(IBTAG *v)
{
    IBTAGNODE *n = new IBTAGNODE;
    if (!n)
        return 0;
    *(IBTAG *)n = *v;
    n->next = this;
    n->up = up;
    if (up)
        up->next = n;
    up = n;
    return n;
}

/* 0x1000cfb0 */
IBTAGNODE *IBTagList::AppendTag(IBTAGNODE *after, IBTAG *v)
{
    if (after) {
        IBTAGNODE *n = after->InsertTagAfter(v);
        if (!n->next)
            m_tail = n;
        return 0;
    }
    if (!m_head) {
        IBTAGNODE *n = new IBTAGNODE;
        m_head = n;
        if (!n)
            return 0;
        m_tail = n;
        *(IBTAG *)n = *v;
        return n;
    }
    IBTAGNODE *n = m_tail->InsertTagAfter(v);
    if (!n)
        return 0;
    m_tail = n;
    return n;
}

/* 0x1000d050 */
IBTAGNODE *IBTagList::PrependTag(IBTAGNODE *before, IBTAG *v)
{
    if (before) {
        IBTAGNODE *n = before->InsertTagBefore(v);
        if (!n->up)
            m_head = n;
        return 0;
    }
    if (!m_head) {
        IBTAGNODE *n = new IBTAGNODE;
        m_head = n;
        if (!n)
            return 0;
        m_tail = n;
        *(IBTAG *)n = *v;
        return n;
    }
    IBTAGNODE *n = m_head->InsertTagBefore(v);
    if (!n)
        return 0;
    m_head = n;
    return n;
}


/* frees the text and the attributes of the tags of a list */
static __forceinline void ibp_FreeTagText(IBTagList *l)
{
    for (IBTAGNODE *t = l->m_head; t; t = t->next) {
        if (t->value) {
            delete t->value;
            t->value = 0;
        }
        for (IBATTR *a = t->attrs.m_head; a; a = a->next) {
            if (a->data.name) {
                delete a->data.name;
                a->data.name = 0;
            }
            if (a->data.value) {
                delete a->data.value;
                a->data.value = 0;
            }
        }
    }
}

/* 0x1000d130: frees the tags, the lines and the text of the page */
int CIbLayout::Empty()
{
    ibp_FreeTagText(&m_tags);
    m_tags.FreeTags();
    FreeLines();
    if (m_unknown90) {
        delete m_unknown90;
        m_unknown90 = 0;
    }
    m_width = 0;
    m_height = 0;
    m_view = 0;
    m_loads = 0;
    return 0;
}

extern "C" int ibrowse_Invalidate2(void *rc);                     /* 0x100160d0 */
int ibtag_Tr(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);  /* 0x10009260 */
int ibtag_Td(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);  /* 0x10009290 */

/* AppendTag(0, v) as the parser expands it */
static __forceinline void ibp_Push(IBTagList *l, IBTAG *v)
{
    if (!l->m_head) {
        IBTAGNODE *n = new IBTAGNODE;
        l->m_head = n;
        if (n) {
            l->m_tail = n;
            *(IBTAG *)n = *v;
        }
    } else {
        IBTAGNODE *n = l->m_tail->InsertTagAfter(v);
        if (n)
            l->m_tail = n;
    }
}

/* a new tag with the style of the last tag of the list */
#define IBP_NEWTAG(t) \
    memset(&t, 0, sizeof(IBTAG)); \
    t.saved = m_tags.m_tail->style; \
    t.style = t.saved; \
    t.style.change = 0

/* waits for the pictures that load and lays out the page again */
#define IBP_WAITLOADS() \
    while (m_changed || (m_loads > 0 && !g_Abort)) { \
        m_waiting = 1; \
        if (m_loads > 0) \
            WaitForSingleObject(m_event, INFINITE); \
        m_changed = 0; \
        Relayout(); \
        if (m_view) \
            m_view->UpdateScrollBars(); \
        ibrowse_Invalidate2(0); \
        ib_Callback(5, 0, 0); \
    }

/* 0x1000d1e0: reads the text of the page into a list of tags and lays it
 * out; with wait, waits for the pictures and frees the tags */
int CIbLayout::Parse(int wait, IBTAG *root)
{
    char *p = m_unknown90;
    IBTAG tag;
    int space = 1;
    int cr = 0;
    IBTAGNODE *lastText = 0;
    char *buf = 0;
    unsigned size = 0;
    unsigned n = 0;
    m_left = 15;
    m_right = m_unknown94 - 15;
    if (!root) {
        memset(&tag, 0, sizeof(IBTAG));
        tag.style.color = m_colors.c[8];
        tag.style.link = m_colors.c[0x15];
        tag.style.size = 12;
        tag.style.change = 0x100c0;
    } else
        tag = *root;
    IBTagList *tags = &m_tags;
    tags->PrependTag(0, &tag);
    if (*p) {
        do {
            if (n >= size) {
                char *nb = new char[n + 0x80];
                if (!nb) {
                    if (buf)
                        delete buf;
                    return E_FAIL;
                }
                memcpy(nb, buf, n);
                if (buf)
                    delete buf;
                buf = nb;
                size = n + 0x80;
            }
            if (space && *p == ' ') {
                p++;
                continue;
            }
            if (*p == '&') {
                if (cr && n == 1)
                    n = 0;
                buf[n] = (char)Entity(&p);
                n++;
                space = 0;
                continue;
            } else if (*p == '<') {
                if (!cr || (n && (n--, 1))) {
                    if (n) {
                        buf[n] = 0;
                        memset(&tag, 0, sizeof(IBTAG));
                        tag.type = 1;
                        if (!buf)
                            tag.value = 0;
                        else {
                            tag.value = new char[strlen(buf) + 1];
                            strcpy(tag.value, buf);
                        }
                        tag.saved = m_tags.m_tail->style;
                        tag.style = tag.saved;
                        tag.style.change = 0;
                        tags->AppendTag(0, &tag);
                        lastText = m_tags.m_tail;
                        size = 0;
                        n = 0;
                    }
                }
                IBP_NEWTAG(tag);
                ParseTag(&p, m_tags.m_tail, &tag);
                ibp_Push(tags, &tag);
                if (tag.handler == ibtag_Tr || tag.handler == ib_TagTH || tag.handler == ibtag_Td)
                    space = 1;
                continue;
            } else if (*p == '\r') {
                if (!cr) {
                buf[n++] = ' ';
                p++;
                cr = 1;
                continue;
                }
            } else if (*p == ' ') {
                space = 1;
                if (!cr) {
                buf[n++] = ' ';
                p++;
                continue;
                }
            } else {
                if (cr && !n && lastText &&
                    (ib_strlen(lastText->value) != 1 || *lastText->value != ' ')) {
                    IBP_NEWTAG(tag);
                    tag.type = 8;
                    tags->AppendTag(0, &tag);
                }
                cr = 0;
                space = 0;
                buf[n++] = *p;
            }
            p++;
        } while (*p);
    }
    if (m_unknown90) {
        delete m_unknown90;
        m_unknown90 = 0;
    }
    if (buf)
        delete buf;
    m_unknownd4 = 0;
    if (!g_Abort) {
        if (!wait) {
            FreeLines();
            Layout(tags);
        } else {
            ResetEvent(m_event);
            m_waiting = 0;
            FreeLines();
            Layout(tags);
            Relayout();
            if (m_view)
                m_view->UpdateScrollBars();
            if (m_view)
                m_view->SetBusy(0);
            ibrowse_Invalidate2(0);
            ib_Callback(5, 0, 0);
            IBP_WAITLOADS();
        }
    }
    if (m_view->GetScrolling() && m_unknown98 < m_width) {
        m_right -= 18;
        KeepControls();
        FreeLines();
        Layout(tags);
        m_changed = 1;
        IBP_WAITLOADS();
    }
    ibrowse_Invalidate2(0);
    ib_Callback(5, 0, 0);
    if (wait) {
        ibp_FreeTagText(tags);
        tags->FreeTags();
    }
    memset(&tag, 0, sizeof(IBTAG));
    return 0;
}

/* 0x1000d920 */
CIbLayout::CIbLayout()
{
    m_unknown90 = 0;
    m_loads = 0;
    for (IBENTITY *t = g_Entities; t->name; t++)
        t->len = (char)ib_strlen(t->name);
    m_mutex = CreateMutexA(0, FALSE, 0);
    m_event = CreateEventA(0, FALSE, FALSE, 0);
    SetDefaultColors();
}

/* 0x1000d9c0 */
CIbLayout::~CIbLayout()
{
    Empty();
    CloseHandle(m_mutex);
    CloseHandle(m_event);
}

/* 0x1000da70: shows the error page with the dump of the exception ep */
void CIbLayout::ErrorPage(EXCEPTION_POINTERS *ep)
{
    char *s;
    try {
        /* the dump goes into the variable of ep */
        ib_SysDump(ep, (char **)&ep);
        ReleaseMutex(m_mutex);
        WaitForSingleObject(m_mutex, INFINITE);
        Empty();
        SetDefaultColors();
        m_unknown90 = new char[sizeof("<HTML><HEAD><TITLE>Error!</TITLE></HEAD><BODY><CENTER>An error has occurred in the browser, please report this error to Novalogic.</CENTER><P><KBD><FONT size='-2'>")];
        strcpy(m_unknown90, "<HTML><HEAD><TITLE>Error!</TITLE></HEAD><BODY><CENTER>An error has occurred in the browser, please report this error to Novalogic.</CENTER><P><KBD><FONT size='-2'>");
        if (ep) {
            s = new char[strlen(m_unknown90) + strlen((char *)ep) + 1];
            strcpy(s, m_unknown90);
            strcat(s, (char *)ep);
            if (m_unknown90) {
                delete m_unknown90;
                m_unknown90 = 0;
            }
            m_unknown90 = s;
        }
        s = new char[strlen(m_unknown90) + sizeof("</KBD></FONT></BODY></HTML>")];
        strcpy(s, m_unknown90);
        strcat(s, "</KBD></FONT></BODY></HTML>");
        if (m_unknown90) {
            delete m_unknown90;
            m_unknown90 = 0;
        }
        m_unknown90 = s;
        ib_ErrPuts(s);
        Parse(1, 0);
        if (ep) {
            delete ep;
            ep = 0;
        }
    } catch (...) {
    }
    ReleaseMutex(m_mutex);
}

/* 0x1000dc70: copies the text of a page without the scripts and the
 * repeated spaces, and reads it. An exception shows the error page. */
int CIbLayout::Load(const char *text, unsigned len, SIZE *size, CHtmlView *view)
{
    int hr;
    __try {
        WaitForSingleObject(m_mutex, INFINITE);
        hr = Empty();
        if (hr < 0)
            return hr;
        m_unknown94 = size->cx;
        m_unknown98 = size->cy;
        m_view = view;
        SetDefaultColors();
        m_unknown90 = new char[len + 1];
        if (!m_unknown90) {
            hr = E_OUTOFMEMORY;
            ReleaseMutex(m_mutex);
        } else {
            char *d = m_unknown90;
            const char *p = text;
            int space = 0;
            while (*p && (unsigned)(p - text) < len) {
                while (ib_IsSpace(*p) && *p) {
                    if (!space) {
                        space = 1;
                        if (*p == '\n' || *p == '\r')
                            *d++ = '\r';
                        else
                            *d++ = ' ';
                    }
                    p++;
                }
                if (!*p || (unsigned)(p - text) >= len)
                    break;
                while (*p != ' ' && *p != '\t' && *p != '\n' && *p != '\r' &&
                       (unsigned)(p - text) < len) {
                    space = 0;
                    if (*p == '<') {
                        if (!ib_StrNICmp(p, "<SCRIPT", 7)) {
                            for (;;) {
                                do
                                    p++;
                                while (*p != '<' && *p && (unsigned)(p - text) < len);
                                if (!ib_StrNICmp(p, "</SCRIPT", 8) || !*p ||
                                    (unsigned)(p - text) >= len)
                                    break;
                            }
                        }
                        while (*p != '>' && (unsigned)(p - text) < len)
                            *d++ = *p++;
                        *d++ = *p++;
                    } else {
                        *d++ = *p;
                        p++;
                    }
                }
            }
            *d = 0;
            hr = Parse(1, 0);
            ReleaseMutex(m_mutex);
        }
    } __except (ErrorPage(GetExceptionInformation()), 0) {
    }
    return hr;
}
