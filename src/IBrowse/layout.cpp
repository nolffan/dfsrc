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
int ibtag_Comment(CIbLayout *doc, char **pp)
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
int ibtag_Hr(CIbLayout *doc, char **pp, IBTAG *t)
{
    t->style.change = 0x40000;
    if (!t->closing)
        t->type = 3;
    return 0;
}

/* 0x10008df0: <input> */
int ibtag_Input(CIbLayout *doc, char **pp, IBTAG *t)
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
int ibtag_Novax(CIbLayout *doc, char **pp, IBTAG *t)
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
int ibtag_Title(CIbLayout *doc, char **pp, IBTAG *t)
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
            if (e->unknown0c) {
                free((void *)e->unknown0c);
                e->unknown0c = 0;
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
