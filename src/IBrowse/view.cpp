/* view.cpp -- IBrowse.dll: the page (CHtmlView): its keys and mouse, its
 * drawing, its frames, its forms and its loads. 0x10004a10..0x100078dd
 * in the retail DLL.
 */
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "ibrowse.h"

extern "C" int ibrowse_Invalidate2(RECT *rc);                    /* 0x100160d0 */
long ibcookie_GetValue(const char *url, const char *name, char *buf, unsigned *size); /* 0x10014140 */
long ibcookie_GetAll(const char *url, const char *pattern, char *buf, unsigned *size);  /* 0x10014330 */
long ibfetch_Start(const char *base, const char *url, const char *post,
                   void (*done)(long, const char *, void *, char *, unsigned), void *ctx); /* 0x10014b50 */
void ibdl_Reap(void);                                            /* 0x10014d90 */

static unsigned long g_ScrollTime;             /* 0x10047c40: the last scroll */
static unsigned long g_ScrollNow;              /* 0x10047c44 */

/* d = a copy of the string s (0 for none); s is read again for the copy */
#define IBV_DUP(d, s) \
    if (!(s)) \
        (d) = 0; \
    else { \
        (d) = new char[strlen(s) + 1]; \
        strcpy((d), (s)); \
    }

/* the request of a <meta http-equiv=refresh> */
typedef struct IBREFRESH
{
    CHtmlView *view;
    char *url;
} IBREFRESH;

/* 0x10004a10: a key (type 0x20: a key down) */
int CHtmlView::OnKey(unsigned key, unsigned type)
{
    if (m_busy)
        return 0;
    if (type & 0x20) {
        IBLINE *line;
        IBELEM **items;
        IBELEM *e;
        unsigned i, j;
        int found;
        CIbControl *next, *first;
        switch (key) {
        case 9: {
            if (m_hasEdit)
                m_edit->KillFocus();
            if (m_hasFocus)
                m_focus->KillFocus();
            line = m_lines.m_data;
            next = 0;
            first = 0;
            found = 0;
            for (i = 0; i < m_lines.m_count; i++, line++) {
                if (next)
                    break;
                items = line->items.m_data;
                for (j = 0; j < line->items.m_count; j++) {
                    if (next)
                        break;
                    e = items[j];
                    if (e->type == 4) {
                        if (!first)
                            first = (CIbControl *)e->obj;
                        if (found) {
                            CIbControl *c = (CIbControl *)e->obj;
                            if (c->m_type != 7 && c->m_type != 8 && c->m_state != 1 &&
                                (c->m_flags & 3) && (next = c) != 0)
                                continue;
                        }
                        if (e->obj == m_edit)
                            found = 1;
                    }
                }
            }
            if (!next)
                m_edit = first;
            else
                m_edit = next;
            if (m_edit) {
                m_edit->SetFocus();
                m_hasEdit = 1;
            }
            if (m_focus) {
                m_focus = m_edit;
                m_hasFocus = 1;
            }
            break;
        }
        case 13: {
            line = m_lines.m_data;
            found = 0;
            for (i = 0; i < m_lines.m_count; i++, line++) {
                if (found)
                    break;
                items = line->items.m_data;
                for (j = 0; j < line->items.m_count; j++) {
                    if (found)
                        break;
                    e = items[j];
                    if (e->type == 4 && (((CIbControl *)e->obj)->m_flags & 0x80)) {
                        ((CIbControl *)e->obj)->OnKey(13, 0x20, this);
                        found = 1;
                    }
                }
            }
            break;
        }
        case 0x21:
            m_vscroll.OnMouse(m_vscroll.m_rcThumb.left, m_vscroll.m_rcThumb.top - 1, 1, this);
            m_vscroll.OnMouse(m_vscroll.m_rcThumb.left, m_vscroll.m_rcThumb.top - 1, 2, this);
            break;
        case 0x22:
            m_vscroll.OnMouse(m_vscroll.m_rcThumb.left, m_vscroll.m_rcThumb.bottom + 1, 1, this);
            m_vscroll.OnMouse(m_vscroll.m_rcThumb.left, m_vscroll.m_rcThumb.bottom + 1, 2, this);
            break;
        case 0x26:
            m_vscroll.OnMouse(m_vscroll.m_rcUp.left, m_vscroll.m_rcUp.top, 1, this);
            m_vscroll.OnMouse(m_vscroll.m_rcUp.left, m_vscroll.m_rcUp.top, 2, this);
            break;
        case 0x28:
            m_vscroll.OnMouse(m_vscroll.m_rcDown.left, m_vscroll.m_rcDown.top, 1, this);
            m_vscroll.OnMouse(m_vscroll.m_rcDown.left, m_vscroll.m_rcDown.top, 2, this);
            break;
        default:
            break;
        }
    }
    if (m_hasEdit && m_edit->OnKey(key, type, this))
        return 1;
    return 0;
}

/* 0x10004d40: no control of the page has the focus */
int CHtmlView::KillFocusAll()
{
    IBLINE *line = m_lines.m_data;
    for (unsigned i = 0; i < m_lines.m_count; i++, line++) {
        IBELEM **items = line->items.m_data;
        for (unsigned j = 0; j < line->items.m_count; j++) {
            IBELEM *e = items[j];
            if (e->type == 4)
                ((CIbControl *)e->obj)->KillFocus();
        }
    }
    return 0;
}

/* 0x10004d90 */
int CHtmlView::SetFocus(CIbControl *c)
{
    KillFocusAll();
    m_focus = c;
    m_hasFocus = 1;
    return 0;
}

/* 0x10004dc0 */
void CHtmlView::KillFocus()
{
    m_hasFocus = 0;
}

/* 0x10004dd0 */
int CHtmlView::SetEdit(CIbControl *c)
{
    m_edit = c;
    m_hasEdit = 1;
    return 0;
}

/* 0x10004df0 */
void CHtmlView::SetViewport(int x, int y, int w, int h)
{
    m_viewport.left = x;
    m_viewport.top = y;
    m_viewport.right = x + w;
    m_viewport.bottom = y + h;
}

/* 0x10004e30: the vertical scroll bar moved; a drag draws at most each
 * 30 ms */
void CHtmlView::OnScroll(int done, int pos)
{
    g_ScrollNow = GetTickCount();
    if (!done || g_ScrollNow - 30 > g_ScrollTime) {
        g_ScrollTime = g_ScrollNow;
        m_scroll.y = pos;
        ibrowse_Invalidate2(0);
        ib_Callback(5, 0, 0);
    }
}

/* 0x10004e80 */
void CHtmlView::SetBusy(int busy)
{
    m_busy = busy;
    if (busy)
        ib_Callback(2, 2, 0);
    else
        ib_Callback(3, 2, 0);
}

/* 0x10004eb0 */
int CHtmlView::UpdateScrollBars()
{
    m_vscroll.SetFlags(m_vscroll.GetFlags() & ~1);
    m_hscroll.SetFlags(m_hscroll.GetFlags() & ~1);
    m_vscroll.SetRange(0, GetWidth() + (m_viewport.top - m_viewport.bottom));
    m_vscroll.SetStep((unsigned long)GetWidth() / GetLineCount());
    if (m_scrolling == 1 ||
        (m_scrolling == 2 && (unsigned long)GetWidth() > (unsigned long)(m_viewport.bottom - m_viewport.top)))
        m_vscroll.SetFlags(m_vscroll.GetFlags() | 1);
    if (m_scrolling == 1 ||
        (m_scrolling == 2 && (unsigned long)GetHeight() > (unsigned long)(m_viewport.right - m_viewport.left)))
        m_hscroll.SetFlags(m_hscroll.GetFlags() | 1);
    return 0;
}

/* 0x10004fa0 */
int CHtmlView::GetScrolling()
{
    return m_scrolling;
}

/* 0x10004fb0: the address of the page (not of an IBCMD command) */
void CHtmlView::SetLocation(const char *url)
{
    if (ib_StrNICmp(url, "IBCMD", 5)) {
        if (m_base) {
            delete m_base;
            m_base = 0;
        }
        if (url) {
            m_base = new char[strlen(url) + 1];
            strcpy(m_base, url);
        }
    }
}

/* 0x10005020 */
const char *CHtmlView::GetBase()
{
    return m_base;
}

/* 0x10005030 */
const char *CHtmlView::GetTitle()
{
    return m_title;
}

/* 0x10005040: the <title>; a title of spaces is no title */
void CHtmlView::SetTitle(const char *title)
{
    if (m_title) {
        delete m_title;
        m_title = 0;
    }
    if (title && memcmp(title, " ", ib_strlen(title))) {
        m_title = new char[strlen(title) + 1];
        strcpy(m_title, title);
    }
}

/* 0x100050c0 */
const char *CHtmlView::GetURL()
{
    if (!m_forms.m_count)
        return 0;
    return m_forms.m_data[m_forms.m_count - 1].name;
}

/* 0x100050e0: the CHARSET of a <meta> (the result is not used) */
void CHtmlView::SetCharset(const char *charset)
{
    if (ib_StrCmp(charset, "utf-8") && ib_StrCmp(charset, "unicode-1-1-utf-8"))
        ib_StrCmp(charset, "unicode-2-0-utf-8");
}

/* 0x10005120: the background picture loaded */
void CHtmlView::OnBackground(long status, const char *url, void *ctx, char *data, unsigned len)
{
    CHtmlView *v = (CHtmlView *)ctx;
    if (status >= 0 && data &&
        v->m_bg.Load((const unsigned char *)data, len, 0, &v->m_colors) >= 0) {
        v->m_hasBg = 1;
        ibrowse_Invalidate2(0);
        ib_Callback(5, 0, 0);
    }
}

/* 0x10005180 */
int CHtmlView::Render(IBSURFACE *s, void *pixels, RECT *rc)
{
    CHtmlView **f;
    RECT lr;
    RECT r;
    RECT upd;
    POINT zero;
    unsigned i;
    if (m_busy)
        return E_FAIL;
    try {
        if (m_frames.m_count > 0 && (f = m_frames.At(0)) != 0) {
            (*f)->Render(s, pixels, rc);
            return 0;
        }
        if (m_ndirty >= 0xff) {
            ib_FillRect(s->pitch, pixels, &m_viewport, rc, IBRGB(m_colors.c[1]));
            CopyRect(&upd, rc);
        } else {
            SetRect(&upd, 0, 0, 0, 0);
            for (i = 0; i < m_ndirty; i++) {
                CopyRect(&r, &m_dirty[i]);
                OffsetRect(&r, -m_scroll.x, -m_scroll.y);
                IntersectRect(&r, &r, &m_viewport);
                UnionRect(&upd, &upd, &r);
                ib_FillRect(s->pitch, pixels, &r, rc, IBRGB(m_colors.c[1]));
            }
        }
        if (m_hasBg) {
            if (m_bgFixed) {
                zero.x = 0;
                zero.y = 0;
                for (int y = m_viewport.top; y < m_viewport.bottom; y += m_bg.m_h) {
                    for (int x = m_viewport.left; x < m_viewport.right; x += m_bg.m_w) {
                        SetRect(&m_bg.m_rc, x, y, x + m_bg.m_w, y + m_bg.m_h);
                        m_bg.Draw(s, pixels, &upd, &zero);
                    }
                }
            } else {
                for (int y = m_viewport.top; y < m_viewport.bottom + m_scroll.y; y += m_bg.m_h) {
                    for (int x = m_viewport.left; x < m_viewport.right; x += m_bg.m_w) {
                        SetRect(&m_bg.m_rc, x, y, x + m_bg.m_w, y + m_bg.m_h);
                        m_bg.Draw(s, pixels, &upd, &m_scroll);
                    }
                }
            }
        }
        OffsetRect(&upd, m_scroll.x, m_scroll.y);
        IBLINE *line = m_lines.m_data;
        for (i = 0; i < m_lines.m_count; i++, line++) {
            if (!IntersectRect(&lr, &line->rc, &upd))
                continue;
            IBELEM **items = line->items.m_data;
            for (unsigned j = 0; j < line->items.m_count; j++) {
                IBELEM *e = items[j];
                try {
                    switch (e->type) {
                    case 2:
                    case 3:
                        ((CIbImage *)e->obj)->Draw(s, pixels, &m_viewport, &m_scroll);
                        break;
                    case 4:
                        ((CIbControl *)e->obj)->Draw(s, pixels, &m_viewport, &m_scroll, &m_colors, 2);
                        break;
                    case 1:
                        ((CIbText *)e->obj)->Draw(s, pixels, &m_viewport, &m_scroll);
                        break;
                    case 5:
                        ((CIbTable *)e->obj)->Draw(s, pixels, &m_viewport, &m_scroll);
                        break;
                    case 7:
                        /* the surface and the pixels change places (RETAIL_BUGS.md) */
                        ((CIbObject *)e->obj)->Draw((IBSURFACE *)pixels, s, &m_viewport, &m_scroll);
                        break;
                    }
                } catch (...) {
                }
            }
        }
        m_ndirty = 0;
        m_vscroll.Draw(s, pixels, &m_viewport, 0, &m_colors, m_unknown80);
        m_hscroll.Draw(s, pixels, &m_viewport, 0, &m_colors, m_unknown80);
        return 0;
    } catch (...) {
    }
    return E_FAIL;
}

/* 0x10005660: the parts to draw again, at most max; 1 and all of the
 * page when there are more */
int CHtmlView::GetInvalidRect(RECT *rc, unsigned max)
{
    CHtmlView **f;
    if (!max)
        return 0;
    if (m_frames.m_count > 0 && (f = m_frames.At(0)) != 0) {
        /* (not a tail call) */
        int n = (*f)->GetInvalidRect(rc, max);
        return n;
    }
    if (m_ndirty >= 0xff || m_ndirty > max) {
        CopyRect(rc, &m_viewport);
        return 1;
    }
    for (unsigned i = 0; i < m_ndirty; i++, rc++) {
        RECT r;
        CopyRect(&r, &m_dirty[i]);
        OffsetRect(&r, -m_scroll.x, -m_scroll.y);
        IntersectRect(&r, &r, &m_viewport);
        CopyRect(rc, &r);
    }
    return m_ndirty;
}

/* 0x10005770: draw a part again (0: all of the page) */
int CHtmlView::Invalidate(RECT *rc)
{
    CHtmlView **f;
    if (m_frames.m_count > 0 && (f = m_frames.At(0)) != 0) {
        (*f)->Invalidate(rc);
        return 0;
    }
    if (!rc) {
        m_ndirty = 0xff;
        return 0;
    }
    if (m_ndirty < 0xff) {
        m_dirty[m_ndirty] = *rc;
        m_ndirty++;
    }
    return 0;
}

/* 0x100057f0 */
int CHtmlView::SetFrameset(IBFRAMESET *fs)
{
    if (!m_frames.m_count)
        m_frameset = *fs;
    return 0;
}

/* 0x10005830: the BACKGROUND of <body>; a GIF loads as the PCX of the
 * same name */
int CHtmlView::SetBackground(const char *url, int fixed)
{
    char *s;
    IBV_DUP(s, url);
    for (char *p = strchr(s, '.'); p; p = strchr(p, '.')) {
        if (!ib_StrNICmp(p++, ".GIF", 4)) {
            *p++ = 'P';
            *p++ = 'C';
            *p = 'X';
            break;
        }
    }
    m_bgFixed = fixed;
    m_hasBg = 0;
    int hr = ibfetch_Get(m_base, s, OnBackground, this);
    if (hr >= 0) {
        if (s)
            delete s;
        hr = 0;
    }
    return hr;
}

/* 0x10005900 */
int CHtmlView::GetCookieValue(char *name, char *buf, int size)
{
    if (m_frames.m_count > 0)
        return E_FAIL;
    const char *base = m_base;
    return ibcookie_GetValue(base, name, buf, (unsigned *)&size);
}

/* 0x10005940 */
int CHtmlView::GetMetaValue(char *name, char *buf, int *size)
{
    if (m_frames.m_count > 0)
        return E_FAIL;
    for (unsigned i = 0; i < m_meta.m_count; i++) {
        if (!ib_StrCmp(m_meta.m_data[i].name, name)) {
            int n = ib_strlen(m_meta.m_data[i].content);
            if (!buf) {
                *size = n + 1;
                return 0;
            }
            memcpy(buf, m_meta.m_data[i].content, n + 1);
            return 0;
        }
    }
    return E_FAIL;
}

/* 0x100059f0 */
int CHtmlView::GetCookieBuffer(char *name, char *buf, int *size)
{
    if (m_frames.m_count > 0)
        return 0;
    const char *base = m_base;
    return ibcookie_GetAll(base, name, buf, (unsigned *)size);
}

/* 0x10005a20: wait for the pictures of the page (of its first frame) */
void CHtmlView::Reset()
{
    CHtmlView **f;
    if (m_frames.m_count > 0 && (f = m_frames.At(0)) != 0) {
        (*f)->Reset();
        return;
    }
    WaitLoads();
}

/* 0x10005b60 */
CHtmlView::~CHtmlView()
{
    Stop();
    if (m_base) {
        delete m_base;
        m_base = 0;
    }
    if (m_title) {
        delete m_title;
        m_title = 0;
    }
}

/* 0x10005c90 */
int CHtmlView::AddFormDef(IBFORMDEF *f)
{
    char *name;
    if (!f->name) {
        char buf[12];
        sprintf(buf, "%08X", this);
        name = new char[strlen(buf) + 1];
        strcpy(name, buf);
    } else {
        name = new char[strlen(f->name) + 1];
        strcpy(name, f->name);
    }
    char *enctype;
    IBV_DUP(enctype, f->enctype);
    char *action;
    if (!f->action) {
        IBV_DUP(action, m_base);
    } else {
        action = new char[strlen(f->action) + 1];
        strcpy(action, f->action);
    }
    IBFORMDEF d;
    d.name = name;
    d.action = action;
    d.enctype = enctype;
    d.get = f->get;
    m_forms.Add(d);
    return 0;
}

/* 0x10005de0 */
void CHtmlView::AddMeta(const char *name, const char *content)
{
    IBMETA m;
    IBV_DUP(m.name, name);
    IBV_DUP(m.content, content);
    m_meta.Add(m);
}

/* 0x10005e80: an empty page */
void CHtmlView::Stop()
{
    m_refresh.Stop();
    Empty();
    KillFocusAll();
    RECT rc;
    SetRect(&rc, m_viewport.right - 18, m_viewport.top, m_viewport.right, m_viewport.bottom);
    m_vscroll.SetRect(&rc);
    m_hasFocus = 0;
    m_hasEdit = 0;
    m_edit = 0;
    m_focus = 0;
    m_opening = 0;
    m_scroll.y = 0;
    m_scroll.x = 0;
    m_vscroll.SetPos(0);
    m_hscroll.SetPos(0);
    m_ndirty = 0xff;
    CHtmlView **pp = m_frames.At(0);
    for (unsigned i = 0; i < m_frames.m_count; pp++, i++) {
        if (*pp) {
            delete *pp;
            *pp = 0;
        }
    }
    m_frames.Free();
    for (unsigned i = 0; i < m_forms.m_count; i++) {
        if (m_forms.m_data[i].name) {
            delete m_forms.m_data[i].name;
            m_forms.m_data[i].name = 0;
        }
        if (m_forms.m_data[i].action) {
            delete m_forms.m_data[i].action;
            m_forms.m_data[i].action = 0;
        }
        if (m_forms.m_data[i].enctype) {
            delete m_forms.m_data[i].enctype;
            m_forms.m_data[i].enctype = 0;
        }
    }
    m_forms.Free();
    for (unsigned i = 0; i < m_meta.m_count; i++) {
        if (m_meta.m_data[i].name) {
            delete m_meta.m_data[i].name;
            m_meta.m_data[i].name = 0;
        }
        if (m_meta.m_data[i].content) {
            delete m_meta.m_data[i].content;
            m_meta.m_data[i].content = 0;
        }
    }
    m_meta.Free();
    m_scrolling = 2;
    m_bg.Free();
    m_hasBg = 0;
}

/* 0x100060e0: a page loaded (data 0: it did not load). A page that starts
 * <!--IBDLL:name--> goes through the plug-in name first. */
#define IBV_ERRPAGE "<HTML><HEAD><TITLE>Error!</TITLE></HEAD><BODY><H1>The page cannot be displayed</H1>" \
                    "<P>An error occured while trying to open this page.  You may: <UL><LI><A HREF=\""
#define IBV_CRASHPAGE "<HTML><HEAD><TITLE>Error!</TITLE></HEAD><BODY><CENTER>An error has occurred in the " \
                      "browser, please report this error to Novalogic.</CENTER><P><KBD><FONT size='-2'>"
void CHtmlView::OnLoad(long status, const char *url, void *ctx, char *data, unsigned len)
{
    CHtmlView *v = (CHtmlView *)ctx;
    int own = 0;
    char *text;
    unsigned n;
    if (data) {
        text = data;
        n = len;
        try {
            const char *p = ib_StrIStr(data, "<!--IBDLL:");
            const char *end;
            if (p && (end = ib_StrIStr(p, "-->")) != 0) {
                char name[512];
                int i = 0;
                p += ib_strlen("<!--IBDLL:");
                while (i < 0x1ff && p < end && !isspace(*p)) {
                    name[i] = *p;
                    p++;
                    i++;
                }
                name[i] = 0;
                IBDLL *d = ibdll_Get(g_IbDll, name, 1);
                if (d) {
                    IBDLLMSG msg;
                    memset(&msg, 0, sizeof msg);
                    msg.type = 3;
                    msg.version = (int *)data;
                    msg.unknown[0] = len;
                    ibdll_Send(d, &msg);
                    memset(&msg, 0, sizeof msg);
                    msg.type = 2;
                    status = ibdll_Send(d, &msg);
                    if (status >= 0 && msg.version && (unsigned)msg.unknown[0] > 0) {
                        len = ib_strlen((const char *)msg.version) + 1;
                        text = (char *)msg.version;
                        n = len;
                    }
                }
            }
            if (status >= 0)
                v->SetLocation(url);
        } catch (...) {
            data = new char[strlen(IBV_CRASHPAGE) + 1];
            strcpy(data, IBV_CRASHPAGE);
            data = ibs_Cat(data, "</KBD></FONT></BODY></HTML>");
            text = data;
            n = ib_strlen(data);
            own = 1;
        }
    } else {
        data = new char[strlen(IBV_ERRPAGE) + 1];
        strcpy(data, IBV_ERRPAGE);
        if (url)
            data = ibs_Cat(data, url);
        data = ibs_Cat(data, "\">retry the selected link</A><LI><A HREF=\"");
        if (v->m_base)
            data = ibs_Cat(data, v->m_base);
        data = ibs_Cat(data, "\">return to the previous page.</A></UL></BODY></HTML>");
        text = data;
        n = ib_strlen(data);
        own = 1;
    }
    v->m_busy = 1;
    ib_Callback(2, 2, 0);
    v->Stop();
    if (!g_Abort) {
        g_CacheAll = 1;
        SIZE sz;
        sz.cx = v->m_viewport.right - v->m_viewport.left;
        sz.cy = v->m_viewport.bottom - v->m_viewport.top;
        v->Load(text, n, &sz, v);
        ibrowse_Invalidate2(0);
        ib_Callback(5, 0, 1);
        ib_Callback(1, 0, 1);
    }
    v->m_busy = 0;
    ib_Callback(3, 2, 0);
    v->m_opening = 0;
    if (own && data)
        delete data;
    ib_Callback(4, (int)"Done", 0);
}

/* 0x100065c0 */
CHtmlView::CHtmlView()
{
    SetRect(&m_viewport, 0, 0, 640, 480);
    m_busy = 0;
    m_base = 0;
    m_title = 0;
    m_vscroll.Reset();
    m_vscroll.SetType(5);
    m_hscroll.Reset();
    m_hscroll.SetType(6);
    Stop();
}

/* 0x100066f0: load a page */
long CHtmlView::Open(const char *url)
{
    if (!m_opening) {
        m_opening = 1;
        ibdl_StopAll();
        g_CacheAll = 0;
        char *s = new char[strlen("Opening ") + 1];
        strcpy(s, "Opening ");
        if (url)
            s = ibs_Cat(s, url);
        ib_Callback(4, (int)s, 0);
        if (s)
            delete s;
        return ibfetch_Get(m_base, url, OnLoad, this);
    }
    return (long)url;
}

/* 0x10006810: send a form (METHOD=POST) */
long CHtmlView::Post(const char *url, const char *data)
{
    if (!m_opening) {
        m_opening = 1;
        ibdl_StopAll();
        g_CacheAll = 0;
        char *s = new char[strlen("Opening ") + 1];
        strcpy(s, "Opening ");
        if (url)
            s = ibs_Cat(s, url);
        ib_Callback(4, (int)s, 0);
        if (s)
            delete s;
        return ibfetch_Start(m_base, url, data, OnLoad, this);
    }
    return (long)url;
}

/* 0x10006940: a mouse event (1 button down, 2 button up, 0x10 a move) */
int CHtmlView::OnMouse(int x, int y, int type)
{
    CHtmlView **f;
    /* Retail: the body is in try { } catch (...) { return 0; }. The
     * compiler of this build copies the exit of each `goto handled`, thus
     * the function is not identical, and its catch block has no place in
     * the retail image. Until the function agrees, there is no try block
     * here. */
    {
        if (m_frames.m_count > 0 && (f = m_frames.At(0)) != 0) {
            (*f)->OnMouse(x, y, type);
            ibdl_Reap();
            return 0;
        }
        if (m_busy) {
            ib_Callback(2, 2, 0);
            goto handled;
        }
        int px = m_scroll.x + x;
        int py = m_scroll.y + y;
        if (m_hasFocus) {
            if (m_focus != &m_vscroll && m_focus != &m_hscroll) {
                if (m_focus->OnMouse(px, py, type, this))
                    goto handled;
            } else if (m_focus->OnMouse(x, y, type, this))
                goto handled;
        }
        POINT pt;
        pt.x = px;
        pt.y = py;
        if (type != 0x10 && !(type & 2)) {
            if (type != 0x11 && type != 0x14 && type == 1) {
                IBLINE *line = m_lines.m_data;
                for (unsigned i = 0; i < m_lines.m_count; i++, line++) {
                    IBELEM **items = line->items.m_data;
                    for (unsigned j = 0; j < line->items.m_count; j++) {
                        IBELEM *e = items[j];
                        switch (e->type) {
                        case 1:
                            if (PtInRect((RECT *)e->obj, pt) && (e->flags & 1)) {
                                if (e->flags & 2)
                                    ib_ShellOpen(e->link);
                                else {
                                    ((CIbText *)e->obj)->SetColor(m_colors.c[0x16]);
                                    ibrowse_Invalidate2((RECT *)e->obj);
                                    ib_Callback(5, (int)e->obj, 0);
                                    char *s = ibs_Dup(e->link);
                                    Open(s);
                                    if (s)
                                        delete s;
                                }
                                goto handled;
                            }
                            break;
                        case 2:
                            if (PtInRect((RECT *)e->obj, pt) && (e->flags & 1)) {
                                if (e->flags & 2)
                                    ib_ShellOpen(e->link);
                                else {
                                    char *s = ibs_Dup(e->link);
                                    if (((CIbImage *)e->obj)->GetData()) {
                                        char at[28];
                                        RECT *r = (RECT *)e->obj;
                                        sprintf(at, "?%d,%d", x - r->left, y - r->top);
                                        s = ibs_Cat(s, at);
                                    }
                                    Open(s);
                                    if (s)
                                        delete s;
                                }
                                goto handled;
                            }
                            break;
                        case 4:
                            if (PtInRect((RECT *)e->obj, pt)) {
                                ((CIbControl *)e->obj)->OnMouse(px, py, type, this);
                                goto handled;
                            }
                            break;
                        }
                    }
                }
                if (m_vscroll.OnMouse(x, y, type, this) || m_hscroll.OnMouse(x, y, type, this))
                    goto handled;
            }
        } else {
            IBLINE *line = m_lines.m_data;
            for (unsigned i = 0; i < m_lines.m_count; i++, line++) {
                IBELEM **items = line->items.m_data;
                for (unsigned j = 0; j < line->items.m_count; j++) {
                    IBELEM *e = items[j];
                    switch (e->type) {
                    case 1:
                    case 2:
                        if (PtInRect((RECT *)e->obj, pt) && (e->flags & 1)) {
                            ib_Callback(2, 0, 0);
                            goto handled;
                        }
                        break;
                    case 4:
                        if (PtInRect((RECT *)e->obj, pt)) {
                            ((CIbControl *)e->obj)->OnMouse(px, py, type, this);
                            goto handled;
                        }
                        break;
                    }
                }
            }
            ib_Callback(3, 0, 0);
            goto handled;
        }
        ibdl_Reap();
        return 0;
    handled:
        ;
    }
    return 1;
}

/* 0x10006e10: the time of a <meta http-equiv=refresh> ended */
void CHtmlView::OnRefresh(IBTimer *t, int a, int b)
{
    IBREFRESH *r = (IBREFRESH *)a;
    r->view->Open(r->url);
    if (r->url) {
        delete r->url;
        r->url = 0;
    }
    delete r;
}

/* 0x10006e50: a <frame> of the frameset: a page of its own */
int CHtmlView::AddFrame(IBFRAMEDEF *f)
{
    unsigned n = m_frames.m_count;
    CHtmlView *v = new CHtmlView;
    if (!v)
        return E_OUTOFMEMORY;
    RECT rc;
    if (m_frameset.rows) {
        rc.left = m_viewport.left;
        rc.right = m_viewport.right;
        rc.top = 0;
        for (unsigned i = 0; i < n; i++)
            rc.top += m_frameset.sizes[i];
        if (m_frameset.count == n + 1)
            rc.bottom = m_viewport.bottom;
        else
            rc.bottom = m_frameset.sizes[n] + rc.top;
    }
    /* COLS: the rectangle is not set (RETAIL_BUGS.md) */
    v->m_viewport.left = rc.left;
    v->m_viewport.top = rc.top;
    v->m_viewport.right = rc.right;
    v->m_viewport.bottom = rc.bottom;
    v->SetLocation(m_base);
    v->Open(f->src);
    v->m_scrolling = f->scrolling;
    m_frames.Add(v);
    return 0;
}

/* 0x10006f90: submit the form cmd. METHOD=GET opens the action with the
 * fields in the query; else the fields are posted. When the site has an
 * EPASK cookie, the posted values are encrypted with its key. */
#define IBV_FREE(p) \
    if (p) { \
        delete (p); \
        (p) = 0; \
    }
long CHtmlView::Command(const char *cmd)
{
    long hr;    /* not set when there is no form cmd (RETAIL_BUGS.md) */
    int first = 1;
    unsigned idx;
    for (unsigned i = 0; i < m_forms.m_count; i++) {
        if (!ib_StrCmp(cmd, m_forms.m_data[i].name)) {
            idx = i;
            goto found;
        }
    }
    return hr;
found:
    if (idx == (unsigned)-1)
        return hr;
    char *action;
    IBV_DUP(action, m_forms.m_data[idx].action);
    char *value;
    char *enc;
    if (m_forms.m_data[idx].get) {
        IBLINE *line = m_lines.m_data;
        for (unsigned i = 0; i < m_lines.m_count; line++, i++) {
            IBELEM **items = line->items.m_data;
            for (unsigned j = 0; j < line->items.m_count; j++) {
                IBELEM *e = items[j];
                if (e->type != 4)
                    continue;
                if (ib_StrCmp(((CIbControl *)e->obj)->GetValueText(), m_forms.m_data[idx].name))
                    continue;
                const char *name = ((CIbControl *)e->obj)->GetName();
                ((CIbControl *)e->obj)->GetValue(&value);
                if (name) {
                    if (!value)
                        continue;
                    ib_StrDup(value, &enc);
                    if (first) {
                        action = ibs_Cat(action, "?");
                        first = 0;
                    } else
                        action = ibs_Cat(action, "&");
                    action = ibs_Cat(action, name);
                    action = ibs_Cat(action, "=");
                    if (enc) {
                        action = ibs_Cat(action, enc);
                        IBV_FREE(enc);
                    }
                }
                IBV_FREE(value);
            }
        }
        hr = Open(action);
    } else {
        char key[256];
        unsigned size = 0xff;
        int encrypt;
        if (ibcookie_GetValue(m_base, "EPASK", key, &size) >= 0 && ib_StrNICmp(action, "IBCMD", 5))
            encrypt = 1;
        else
            encrypt = 0;
        char *data = new char[strlen("") + 1];
        strcpy(data, "");
        IBLINE *line = m_lines.m_data;
        for (unsigned i = 0; i < m_lines.m_count; line++, i++) {
            IBELEM **items = line->items.m_data;
            for (unsigned j = 0; j < line->items.m_count; j++) {
                IBELEM *e = items[j];
                if (e->type != 4)
                    continue;
                if (ib_StrCmp(((CIbControl *)e->obj)->GetValueText(), m_forms.m_data[idx].name))
                    continue;
                const char *name = ((CIbControl *)e->obj)->GetName();
                ((CIbControl *)e->obj)->GetValue(&value);
                if (name) {
                    if (!value)
                        continue;
                    if (encrypt) {
                        CIbRsa rsa;
                        int n = ib_strlen(value) * 8 + 1;
                        char *buf = new char[n];
                        rsa.EncryptWithKey(value, key, buf, n);
                        ib_StrDup(buf, &enc);
                        if (buf)
                            delete buf;
                        if (first) {
                            data = ibs_Cat(data, "EPASK=");
                            data = ibs_Cat(data, key);
                            first = 0;
                        }
                    } else
                        ib_StrDup(value, &enc);
                    if (first)
                        first = 0;
                    else
                        data = ibs_Cat(data, "&");
                    data = ibs_Cat(data, name);
                    data = ibs_Cat(data, "=");
                    if (enc) {
                        data = ibs_Cat(data, enc);
                        IBV_FREE(enc);
                    }
                }
                IBV_FREE(value);
            }
        }
        hr = Post(action, data);
        if (data)
            delete data;
    }
    if (action)
        delete action;
    return hr;
}

/* 0x100078e0: <meta http-equiv=refresh>: open url after the seconds */
void CHtmlView::Refresh(long seconds, const char *url)
{
    IBREFRESH *r = new IBREFRESH;
    if (!r)
        return;
    r->view = this;
    if (!url)
        r->url = 0;
    else {
        r->url = new char[strlen(url) + 1];
        strcpy(r->url, url);
    }
    m_refresh.Start(seconds * 1000, OnRefresh, (int)r, 0);
}
