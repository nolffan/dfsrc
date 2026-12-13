/* ibrowse.h -- IBrowse.dll, NovaLogic's in-game web browser ("IBrowse 2.0").
 *
 * The declarations that the source files share. The names are ours: the
 * retail DLL has no symbols, only its 43 exports (IBrowse.def). The
 * addresses are those of the retail IBrowse.dll (image base 0x10000000).
 */
#ifndef IBROWSE_H
#define IBROWSE_H

#include <windows.h>
#include <string.h>
#include <stdlib.h>

/* The surface that the browser draws into (a DirectDraw-like description:
 * the height comes before the width). 0x24 bytes. */
typedef struct IBSURFACE
{
    int height;
    int width;
    int pitch;          /* bytes per row */
    int bits;           /* 8 or 32 */
    int unknown10;
    unsigned long rmask;
    unsigned long gmask;
    unsigned long bmask;
    int unknown20;
} IBSURFACE;

/* A stack of pointers that grows and shrinks by m_grow entries. */
template <class T> class IBStack
{
public:
    T *m_data;
    unsigned m_size;        /* entries allocated */
    unsigned m_count;       /* entries used */
    unsigned m_grow;

    IBStack() { m_data = 0; m_size = 0; m_count = 0; m_grow = 0x19; }
    ~IBStack() { Free(); }
    void Free()
    {
        if (m_data) { delete m_data; m_data = 0; }
        m_size = 0;
        m_count = 0;
    }
    int Shrink();
    int Push(T v);
    int Pop(T *v);
    int Pop(T &v)
    {
        if (m_count <= 0)
            return -1;
        m_count--;
        v = m_data[m_count];
        if (m_size - m_count > m_grow)
            return Shrink();
        return 0;
    }
};

/* 0x10001230 */
template <class T> int IBStack<T>::Shrink()
{
    T *p = (T *)new char[(m_size - m_grow) * sizeof(T)];
    if (!p)
        return E_OUTOFMEMORY;
    memcpy(p, m_data, m_count * sizeof(T));
    if (m_data) { delete m_data; m_data = 0; }
    m_data = p;
    m_size -= m_grow;
    return 0;
}

/* 0x10001730 */
template <class T> int IBStack<T>::Push(T v)
{
    while (m_count >= m_size)
    {
        T *p = (T *)new char[(m_grow + m_size) * sizeof(T)];
        if (!p)
            return E_OUTOFMEMORY;
        memcpy(p, m_data, m_count * sizeof(T));
        if (m_data) { delete m_data; m_data = 0; }
        m_data = p;
        m_size += m_grow;
    }
    m_data[m_count] = v;
    m_count++;
    return 0;
}

/* 1 when the stack is empty */
/* 0x100097e0 */
template <class T> int IBStack<T>::Pop(T *v)
{
    int hr = 1;
    if (m_count > 0)
    {
        m_count--;
        if (v)
            *v = m_data[m_count];
        if (m_size - m_count > m_grow && (hr = Shrink()) < 0)
            return hr;
        hr = 0;
    }
    return hr;
}

/* A ring queue under a mutex. */
template <class T> class IBQueue
{
public:
    T *m_data;
    unsigned m_size;
    unsigned m_head;        /* the next entry to take */
    unsigned m_tail;        /* the next free entry */
    unsigned m_grow;
    HANDLE m_mutex;

    IBQueue()
    {
        m_data = 0; m_size = 0; m_head = 0; m_tail = 0; m_grow = 0x19;
        m_mutex = CreateMutexA(0, 0, 0);
    }
    ~IBQueue();
    void Empty()
    {
        WaitForSingleObject(m_mutex, INFINITE);
        if (m_data) { delete m_data; m_data = 0; }
        m_size = 0;
        m_head = 0;
        m_tail = 0;
        ReleaseMutex(m_mutex);
    }
    int Grow();
    int Put(const T *e);
    unsigned Count()
    {
        unsigned n;
        WaitForSingleObject(m_mutex, INFINITE);
        if (m_tail == m_head)
            n = 0;
        else if (m_tail > m_head)
            n = m_tail - m_head;
        else
            n = m_size - m_head + m_tail;
        ReleaseMutex(m_mutex);
        return n;
    }
};

/* 0x100017d0 */
template <class T> IBQueue<T>::~IBQueue()
{
    Empty();
    CloseHandle(m_mutex);
}

/* 0x100012a0. RETAIL BUG: when the entries wrap round the end of the
 * buffer, the second copy reads from the queue object itself, not from
 * m_data (docs/RETAIL_BUGS.md). */
template <class T> int IBQueue<T>::Grow()
{
    WaitForSingleObject(m_mutex, INFINITE);
    T *p = (T *)new char[(m_size + m_grow) * sizeof(T)];
    if (!p)
    {
        ReleaseMutex(m_mutex);
        return E_OUTOFMEMORY;
    }
    if (m_data)
    {
        if (m_tail >= m_head)
        {
            memcpy(p, &m_data[m_head], (m_tail - m_head) * sizeof(T));
            m_tail = m_tail - m_head;
        }
        else
        {
            memcpy(p, &m_data[m_head], (m_size - m_head) * sizeof(T));
            memcpy(&p[m_size - m_head], this, m_tail * sizeof(T));
            m_tail = m_tail + (m_size - m_head);
        }
        m_head = 0;
        if (m_data) { delete m_data; m_data = 0; }
    }
    m_data = p;
    m_size = m_size + m_grow;
    ReleaseMutex(m_mutex);
    return 0;
}

/* 0x10001820 */
template <class T> int IBQueue<T>::Put(const T *e)
{
    WaitForSingleObject(m_mutex, INFINITE);
    if (m_size == 0 || m_head == m_tail + 1 || (m_head == 0 && m_tail == m_size - 1))
        Grow();
    m_data[m_tail] = *e;
    m_tail++;
    if (m_tail >= m_size)
        m_tail = 0;
    ReleaseMutex(m_mutex);
    return 0;
}

/* A queued input event of CBrowser's thread. */
typedef struct IBEVENT
{
    int type;           /* 1 mouse, 2 key */
    int a, b, c;
} IBEVENT;

/* a <form> of the page */
typedef struct IBFORMDEF
{
    char *name;
    char *action;
    char *enctype;
    int get;                /* METHOD=GET */
} IBFORMDEF;

/* a <frame> of the page */
typedef struct IBFRAMEDEF
{
    char *src;
    int scrolling;          /* 0 no, 1 yes, 2 auto */
    int hasBorder;
    unsigned long border;   /* BORDERCOLOR */
} IBFRAMEDEF;

/* a <frameset> of the page */
typedef struct IBFRAMESET
{
    int rows;               /* 0 COLS, 1 ROWS */
    long *sizes;
    int count;
    int frameBorder;
    long spacing;
    unsigned long border;   /* BORDERCOLOR */
} IBFRAMESET;

class CHtmlView;

/* A growing array of structures (realloc), grown by m_grow (at least 5). */
template <class T> class IBArray
{
public:
    T *m_data;
    unsigned m_size;
    unsigned m_count;
    unsigned m_grow;

    void Free()
    {
        if (m_data) { free(m_data); m_data = 0; }
        m_size = 0;
        m_count = 0;
    }
    int Add(T e);
    int InsertAt(unsigned pos, IBArray<T> *a);
};

template <class T> int IBArray<T>::Add(T e)
{
    while (m_count >= m_size)
    {
        if (m_grow < 5)
            m_grow = 5;
        T *p = (T *)realloc(m_data, (m_size + m_grow) * sizeof(T));
        if (!p)
            return E_OUTOFMEMORY;
        m_data = p;
        m_size += m_grow;
    }
    m_data[m_count] = e;
    m_count++;
    return 0;
}

/* An IBArray that sets itself up and frees itself (a member of a class). */
template <class T> class IBArrayM : public IBArray<T>
{
public:
    IBArrayM() { m_data = 0; m_size = 0; m_count = 0; m_grow = 5; }
    ~IBArrayM() { Free(); }
    /* the entry i, or 0 */
    T *At(unsigned i)
    {
        if (m_data && i < m_count)
            return &m_data[i];
        return 0;
    }
};

/* A doubly linked list of values (the node is 0x10 bytes for a value of 8
 * bytes). The same code for each value type of the same size (/OPT:ICF).
 * The retail code calls these members; it never expands them inline. */
template <class T> class IBNode
{
public:
    T data;
    IBNode *next;
    IBNode *prev;

    IBNode() { memset(&data, 0, sizeof(T)); next = 0; prev = 0; }
    ~IBNode() {}
    __declspec(noinline) IBNode *InsertAfter(T *v);
};

/* 0x100146b0 (8-byte value), 0x10014640 (0x14-byte value) */
template <class T> IBNode<T> *IBNode<T>::InsertAfter(T *v)
{
    IBNode *n = new IBNode;
    if (!n)
        return 0;
    n->data = *v;
    n->prev = this;
    n->next = next;
    if (next)
        next->prev = n;
    next = n;
    return n;
}

template <class T> class IBList
{
public:
    IBNode<T> *m_head;
    IBNode<T> *m_tail;

    void Init() { m_head = 0; m_tail = 0; }
    __declspec(noinline) IBNode<T> *Add(IBNode<T> *after, T *v);
    __declspec(noinline) void Clear();
    __declspec(noinline) IBNode<T> *Remove(IBNode<T> *n);
};

/* 0x100096d0 (8-byte value) */
template <class T> IBNode<T> *IBList<T>::Add(IBNode<T> *after, T *v)
{
    if (after)
    {
        IBNode<T> *n = after->InsertAfter(v);
        if (!n->next)
            m_tail = n;
        return 0;
    }
    if (!m_head)
    {
        IBNode<T> *n = new IBNode<T>;
        m_head = n;
        if (!n)
            return 0;
        m_tail = n;
        n->data = *v;
        return n;
    }
    IBNode<T> *n = m_tail->InsertAfter(v);
    if (!n)
        return 0;
    m_tail = n;
    return n;
}

/* 0x1000bbc0 */
template <class T> void IBList<T>::Clear()
{
    while (m_head)
    {
        IBNode<T> *n = m_head;
        m_head = m_head->next;
        delete n;
    }
    m_tail = 0;
    m_head = 0;
}

/* 0x10014c80 (0x14-byte value): remove a node; the next node */
template <class T> IBNode<T> *IBList<T>::Remove(IBNode<T> *n)
{
    if (n == m_head)
    {
        m_head = m_head->next;
        if (!m_head)
            m_tail = 0;
    }
    else if (n == m_tail)
    {
        m_tail = m_tail->prev;
        if (!m_tail)
            m_head = 0;
    }
    IBNode<T> *next = n->next;
    if (next)
        next->prev = n->prev;
    if (n->prev)
        n->prev->next = n->next;
    delete n;
    return next;
}

/* A list that frees its nodes when it is destroyed (the lists of the
 * font manager). The retail code calls the destructor only from the
 * unwind code of ~CIbFonts (0x10004970, 0x10004980). */
template <class T> class IBOwnList : public IBList<T>
{
public:
    IBOwnList() { m_head = 0; m_tail = 0; }
    ~IBOwnList() { Clear(); }
};

/* an attribute of a tag (name=value) */
typedef struct IBPAIR
{
    char *name;
    char *value;
} IBPAIR;

/* the attributes of a tag: a list of IBPAIR nodes */
typedef IBNode<IBPAIR> IBATTR;

/* the text style of a tag (0x2c bytes) */
typedef struct IBSTYLE
{
    unsigned long color;
    unsigned long link;     /* +0x04: the colour of a link */
    unsigned long change;   /* +0x08: what the tag changes (the layout reads it) */
    signed char size;       /* +0x0c: the font size */
    char unknown0d[3];
    char *face;             /* +0x10: the FACE of <font> */
    union {
        unsigned char align;    /* +0x14 */
        struct {
            unsigned char halign : 4;   /* the ALIGN of <table> */
            unsigned char valign : 4;
        } tab;
    };
    unsigned char list;     /* +0x15: 1 <ul>, 2 <ol>, 3 <dl> */
    unsigned char listType; /* +0x16: the TYPE of the list */
    unsigned char unknown17;
    short number;           /* +0x18 */
    unsigned char pre;      /* +0x1a */
    unsigned char underline;
    unsigned char bold;     /* +0x1c */
    unsigned char strike;
    unsigned char italic;   /* +0x1e */
    unsigned char fixed;    /* +0x1f */
    char unknown20[5];
    unsigned char sup;      /* +0x25 */
    unsigned char sub;      /* +0x26 */
    unsigned char antialias;  /* +0x27 */
    unsigned char anchor;   /* +0x28: in <a href> */
    unsigned char head;     /* +0x29 */
    unsigned char unknown2a;  /* not 0: the line keeps its alignment */
    unsigned char unknown2b;
} IBSTYLE;

class CIbLayout;
struct IBFONT;
struct IBTAG;
typedef int (*IBTAGFN)(CIbLayout *doc, char **pp, struct IBTAG *tag, struct IBTAG *open);

/* a tag of the page as the parser gives it (0x7c bytes) */
typedef struct IBTAG
{
    int type;               /* the element that the tag makes */
    IBOwnList<IBPAIR> attrs;    /* +0x04 */
    char *value;            /* +0x0c */
    IBSTYLE saved;          /* +0x10: the style before the tag */
    IBSTYLE style;          /* +0x3c: the style after the tag */
    IBTAGFN handler;        /* +0x68: the function of the tag */
    int closing;            /* +0x6c: </tag> */
    int matched;            /* +0x70: a </tag> closed this tag */
    struct IBTAGNODE *open; /* +0x74: the tag that </tag> closes */
    class CIbControl *control;  /* +0x78: the control of <input> after the layout */
} IBTAG;

/* a tag in the list of the tags of the page (the IBNode of an IBTAG) */
typedef struct IBTAGNODE : public IBTAG
{
    struct IBTAGNODE *next; /* +0x7c */
    struct IBTAGNODE *up;   /* +0x80: the tag before */

    IBTAGNODE() { memset((IBTAG *)this, 0, sizeof(IBTAG)); next = 0; up = 0; }
    __declspec(noinline) ~IBTAGNODE() {}                        /* 0x1000cec0 */
    __declspec(noinline) IBTAGNODE *InsertTagAfter(IBTAG *v);      /* 0x1000ced0 */
    __declspec(noinline) IBTAGNODE *InsertTagBefore(IBTAG *v);     /* 0x1000cf40 */
} IBTAGNODE;

/* the list of the tags of the page (the IBList of an IBTAG) */
class IBTagList
{
public:
    IBTAGNODE *m_head;
    IBTAGNODE *m_tail;

    IBTagList() { m_head = 0; m_tail = 0; }
    ~IBTagList() { FreeTags(); }

    __declspec(noinline) IBTAGNODE *AppendTag(IBTAGNODE *after, IBTAG *v);     /* 0x1000cfb0 */
    __declspec(noinline) IBTAGNODE *PrependTag(IBTAGNODE *before, IBTAG *v); /* 0x1000d050 */
    void FreeTags();                                            /* 0x1000d0f0 */
};

/* 0x1000d0f0 */
inline void IBTagList::FreeTags()
{
    while (m_head) {
        IBTAGNODE *n = m_head;
        m_head = m_head->next;
        delete n;
    }
    m_tail = 0;
    m_head = 0;
}

char *ib_GetAttr(const char *name, IBTAG *tag);                 /* 0x10009690 */
/* a tag that the parser knows */
typedef struct IBTAGDEF
{
    IBTAGFN fn;
    const char *name;
} IBTAGDEF;

extern IBTAGDEF g_Tags[];                /* 0x10042060 (layout.cpp) */
int ibtag_Comment(CIbLayout *doc, char **pp, IBTAG *t, IBTAG *open);   /* 0x10008920 */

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

int ib_TagTH(CIbLayout *doc, char **pp, IBTAG *tag, IBTAG *open);  /* 0x100092d0 */


/* an object of the layout: its type and the object (a RECT comes first,
 * after 4 bytes for type 7; type 5 is a table) */
typedef struct IBELEM
{
    int type;
    void *obj;
    unsigned long flags;    /* 0x20: not in the alignment of the line */
    char *link;             /* +0x0c */
    IBTAG *tag;             /* +0x10: the tag that made the object */
} IBELEM;

/* the rectangle of a layout object */
static __forceinline RECT *ibel_Rect(IBELEM *e)
{
    RECT *r = (RECT *)e->obj;
    if (e->type == 7)
        r = (RECT *)&r->top;
    return r;
}


/* a cell of a table (0x50 bytes) */
typedef struct IBCELL
{
    unsigned long bg;
    int hasBg;
    unsigned long light;
    unsigned long dark;
    unsigned char border;
    union
    {
        unsigned char align;
        struct
        {
            unsigned char halign : 4;   /* 0 left, 1 center, 2 right */
            unsigned char valign : 4;   /* 0 top, 1 center, 2 bottom */
        };
    };
    IBELEM **items;
    unsigned char nitems;
    RECT rc;
    long width;
    long height;
    short rowspan;
    long colspan;
    short padding;
    RECT rc0;               /* the rectangle before the layout */
} IBCELL;

/* a row of a table (0x40 bytes) */
typedef struct IBROW
{
    IBArrayM<IBCELL> cells;
    int height;
    long width;
    RECT rc;
    short unknown28;
    unsigned char halign : 4;
    unsigned char valign : 4;
    unsigned long bg;
    int hasBg;
    unsigned long light;
    unsigned long dark;
    unsigned char border;
} IBROW;

/* the colours of a page as the table reads them */
typedef struct IBPAGESTYLE
{
    char unknown00[0x40];
    unsigned long dark;     /* +0x40 */
    char unknown44[0xc];
    unsigned long light;    /* +0x50 */
} IBPAGESTYLE;

/* the colours of a page (COLORREF values, 0x00bbggrr) */
typedef struct IBCOLORS
{
    unsigned long c[0x1c];
} IBCOLORS;

/* a line of the layout (0x44 bytes) */
typedef struct IBLINE
{
    IBArray<IBELEM *> items;
    RECT rc;                /* +0x10 */
    RECT last;              /* +0x20: rc at the last layout */
    int done;               /* +0x30: the line had a layout */
    int unknown34;
    unsigned char align;    /* +0x38 */
    int base;               /* +0x3c: the base line */
    int lastBase;           /* +0x40 */

    ~IBLINE() { items.Free(); }
} IBLINE;

/* a character entity ("&quot;") */
typedef struct IBENTITY
{
    const char *name;
    char ch;
    int exact;              /* compare the case */
    char len;               /* the length of name (set by the constructor) */
} IBENTITY;
extern IBENTITY g_Entities[];           /* 0x100422c8 (layout.cpp) */

/* the request of a picture: the page and the object of the picture */
typedef struct IBLOAD
{
    CIbLayout *doc;
    IBELEM *e;
} IBLOAD;

void ibl_OnPicture(long status, const char *url, void *ctx, char *data, unsigned len); /* 0x10008070 */

/* the layout of the page (only the members that other modules call) */
class CIbLayout
{
public:
    void WaitLoads();                                           /* 0x10007960 */
    long GetWidth();                                            /* 0x100079a0 */
    long GetHeight();                                           /* 0x100079b0 */
    unsigned GetLineCount();                                    /* 0x100079c0 */
    int AlignLines();                                           /* 0x100079d0 */
    int Relayout();                                             /* 0x10007b70 */
    int MinWidth(IBELEM **items, unsigned n);                   /* 0x10007f60 */
    int AddSpace(void *unused, IBFONT *f, RECT *rc);            /* 0x10008130 */
    void KeepControls();                                        /* 0x100081a0 */
    short Entity(char **pp);                                    /* 0x10008200 */
    long ListMarker(int type, int style, int n, char *out);     /* 0x100082a0 */
    __declspec(nothrow) void SetDefaultColors();                                    /* 0x10008720 */
    void FreeLines();                                           /* 0x100094d0 */
    int AddInput(IBTAG *tag, RECT *pos);                        /* 0x10009820 */
    int AddObject(IBTAG *tag, RECT *pos);                       /* 0x10009b60 */
    int AddImage(IBTAG *tag, int w, int h, RECT *pos);          /* 0x10009dc0 */
    int AddMarker(IBTAG *tag, IBFONT *font, RECT *pos);         /* 0x1000a1d0 */
    int WrapText(IBCELL *c, IBELEM *e, int width);              /* 0x1000a350 */
    int ParseAttrs(char **pp, IBTAG *tag);                      /* 0x1000a870 */
    int ParseTag(char **pp, IBTAGNODE *parent, IBTAG *tag);         /* 0x1000aa00 */
    int LayoutCell(IBCELL *c, int width);                       /* 0x1000bbf0 */
    int AddRule(IBTAG *tag, RECT *pos);                         /* 0x1000be80 */
    int AddText(IBTAG *tag, IBFONT *font, RECT *pos);           /* 0x1000c080 */
    int ApplyStyle(int relayout, IBTAG *tag, IBFONT *font, RECT *pos);  /* 0x1000c420 */
    int Empty();                                                /* 0x1000d130 */
    int Parse(int wait, IBTAG *root);                           /* 0x1000d1e0 */
    int Layout(IBTagList *tags);                                /* 0x1000c9e0 */
    CIbLayout();                                                /* 0x1000d920 */
    void ErrorPage(EXCEPTION_POINTERS *ep);                     /* 0x1000da70 */
    int Load(const char *text, unsigned len, SIZE *size, CHtmlView *view);  /* 0x1000dc70 */
    ~CIbLayout();                                               /* 0x1000d9c0 */

    IBArrayM<IBLINE> m_lines;
    IBCOLORS m_colors;      /* +0x10 */
    int m_unknown80;
    IBTagList m_tags;       /* +0x84 */
    int m_unknown8c;
    char *m_unknown90;
    int m_unknown94;
    int m_unknown98;
    long m_left;            /* +0x9c: the left margin of the lines */
    long m_right;           /* +0xa0: the right margin of the lines */
    long m_width;           /* +0xa4 */
    long m_height;          /* +0xa8 */
    CHtmlView *m_view;      /* +0xac */
    HANDLE m_mutex;         /* +0xb0 */
    HANDLE m_event;         /* +0xb4 */
    int m_loads;            /* +0xb8: the pictures that load */
    IBStack<class CIbTable *> m_tables;   /* +0xbc: the open tables */
    int m_changed;          /* +0xcc: a picture loaded */
    int m_waiting;          /* +0xd0: Parse waits for the pictures */
    int m_unknownd4;
};

/* a table of the page (table.cpp, 0x60 bytes) */
class CIbTable
{
public:
    CIbTable();                                                 /* 0x100112c0 */
    ~CIbTable();                                                /* 0x100124d0 */
    int EndCell(int unused, RECT *pos);                         /* 0x10010b80 */
    int Begin(long width, IBPAGESTYLE *st, IBTAG *tag, RECT *pos);  /* 0x10010c50 */
    int AddItem(IBELEM *e);                                     /* 0x10010e80 */
    int EndRow(int unused, RECT *pos);                          /* 0x10010f20 */
    int Draw(IBSURFACE *s, void *pixels, RECT *clip, POINT *scroll);  /* 0x10010f80 */
    int Offset(int dx, int dy);                                 /* 0x10011180 */
    int Layout(CIbLayout *lay, int again);                      /* 0x10011300 */
    int Align();                                                /* 0x10011b70 */
    int BeginRow(IBTAG *tag, RECT *pos);                        /* 0x10011de0 */
    int BeginCell(IBTAG *tag, RECT *pos);                       /* 0x10012080 */
    int End(CIbLayout *lay, int unused, RECT *pos);             /* 0x100123d0 */
    int Clear();                                                /* 0x10012410 */
    void Reset();                                               /* inline */

    RECT m_rc;
    int m_unknown10;
    long m_x0;              /* +0x14: the left of the lines */
    int m_unknown18;
    unsigned char m_nrows;  /* +0x1c */
    unsigned char m_ncols;
    unsigned char m_col;
    unsigned long m_bg;     /* +0x20 */
    int m_hasBg;
    unsigned long m_light;
    unsigned long m_dark;
    unsigned char m_border; /* +0x30 */
    short m_padding;
    short m_spacing;
    long m_width;           /* +0x38 */
    long m_height;
    int m_fixed;            /* +0x40: WIDTH was given */
    IBArrayM<IBROW *> m_rows;
    IBPAGESTYLE *m_style;   /* +0x54 */
    IBROW *m_row;
    IBCELL *m_cell;
};

/* The string helpers (new and delete). */
static __forceinline char *ibs_Dup(const char *s)
{
    if (!s)
        return 0;
    char *p = new char[strlen(s) + 1];
    strcpy(p, s);
    return p;
}

/* the length of a string, 0 for none (ib_strlen, inline) */
static __forceinline unsigned ibs_Len(const char *s)
{
    if (!s)
        return 0;
    return strlen(s);
}

/* a + b in a new string; a is deleted */
static __forceinline char *ibs_Cat(char *a, const char *b)
{
    char *p = new char[strlen(a) + strlen(b) + 1];
    strcpy(p, a);
    strcat(p, b);
    if (a)
        delete a;
    return p;
}

/* A font face of the browser: the glyphs of 256 characters in one
 * 32-bit picture (0x128c bytes). */
typedef struct IBFONT
{
    HBITMAP bmp;                        /* +0: the picture of the glyphs */
    LOGFONTA lf;                        /* +4: the face name is at +0x20 */
    int height;                         /* +0x40 */
    ABC abc[256];                       /* +0x44 */
    BITMAPV4HEADER *bmi;                /* +0xc44: the header of the picture */
    void *bits;                         /* +0xc48 */
    TEXTMETRICA tm;                     /* +0xc4c */
    unsigned long flags;                /* +0xc84: 0x20 antialiased */
    int x[256];                         /* +0xc88: the left of each glyph */
    int ascent;                         /* +0x1088 */
    unsigned short ch[256];             /* +0x108c: the character of each glyph */
} IBFONT;

/* A face that the system has (EnumFontFamiliesEx), 0x124 bytes */
typedef struct IBFACE
{
    ENUMLOGFONTEXA elf;                 /* +0: the face name is at +0x1c */
    NEWTEXTMETRICEXA ntm;               /* +0xbc: the Unicode ranges are at +0x104 */
    unsigned long type;                 /* +0x11c */
    int unused;
} IBFACE;

/* the font manager (0x10048670, 0x14 bytes) */
class CIbFonts
{
public:
    CIbFonts();                                                 /* 0x10004990 */
    ~CIbFonts();                                                /* 0x100049a0 */
    int Init();                                                 /* 0x10004750 */
    const char *GetFont(int block);                             /* 0x10004110 */
    int Release();                                              /* 0x10004830 */
    long RenderFont(HFONT font, IBFONT *f);                     /* 0x10003870 */
    long AddGlyph(IBFONT *f, unsigned short ch);                /* 0x10003cd0 */
    IBFONT *FindFace(const char *face, int unused, int size, int unused2,
                     unsigned flags, unsigned charset);         /* 0x100042a0 */
    IBFONT *GetFace(IBFONT *f, unsigned short ch);              /* 0x10004580 */
    IBFONT *GetFont2(const char *face, int size, int flags);    /* 0x100047b0 */
    IBFONT *FindFont(int unused, int size, int flags);          /* 0x100047d0 */
    int TextWidthW(IBFONT *f, unsigned short *text);            /* 0x10004890 */

    IBOwnList<IBFONT> m_fonts;          /* +0: the fonts that are made */
    IBOwnList<IBFACE> m_faces;          /* +8: the faces of the system */
    int m_dpi;                          /* +0x10: the pixels for each inch */
};
extern CIbFonts g_Fonts;                /* 0x10048670 */

/* a block of Unicode with its two fonts (0x10042758, 0x4c bytes each) */
typedef struct IBBLOCK
{
    const char *name;
    unsigned short first;
    unsigned short last;
    int font;
    char fixed[0x20];
    char prop[0x20];
} IBBLOCK;
extern IBBLOCK g_Blocks[];              /* 0x10042758 */
extern int g_Utf8;                      /* 0x10048648 */

/* the fonts that the pages name (0x10048684) */
typedef struct IBFONTNAME
{
    int font;
    char *name;
} IBFONTNAME;
extern IBOwnList<IBFONTNAME> g_FontMap;    /* 0x10048684 */

/* the glyph copies (0x100129f0, 0x10012b10) */
int ib_Blit(int pitch, void *pixels, RECT *rc, RECT *clip, int srcpitch, void *src, RECT *srcrc); /* 0x100128f0 */
int ib_BlitGlyph(int pitch, void *pixels, RECT *rc, RECT *clip, int srcpitch, void *src, RECT *srcrc, unsigned long key, unsigned long color);
int ib_BlitGlyphAA(int pitch, void *pixels, RECT *rc, RECT *clip, int srcpitch, void *src, RECT *srcrc, unsigned long key, unsigned long color);

/* ibutil.cpp */
int ib_Utf8ToWide(const unsigned char *src, int srclen, unsigned short *dst, int dstlen); /* 0x1001af50 */
const unsigned char *ib_Utf8Next(const unsigned char *p);      /* 0x1001b030 */
int ib_IsSpace(char c);                                         /* 0x1001b0a0 */
int ib_StrCmp(const char *a, const char *b);                    /* 0x1001b280 */
int ib_StrNICmp(const char *a, const char *b, size_t n);        /* 0x1001b2b0 */

/* a COLORREF as a pixel (0x00rrggbb) */
#define IBRGB(c) ((((c) & 0xff) << 16) | (((c) >> 16) & 0xff) | ((c) & 0xff00))

/* the source of a PNG picture in memory (image.cpp) */
typedef struct IBPNGIO
{
    const unsigned char *data;
    unsigned len;
    unsigned pos;
} IBPNGIO;

/* a picture of a page (image.cpp, 0x4c bytes): a 32-bit DIB section */
class CIbImage
{
public:
    CIbImage();                                                 /* 0x1000def0 */
    ~CIbImage();                                                /* 0x1000e790 */
    int Draw(IBSURFACE *s, void *pixels, RECT *clip, POINT *scroll);  /* 0x1000df20 */
    int Free();                                                 /* 0x1000dfd0 */
    long SetBitmap(HBITMAP hbm, int scale, RECT *rc, void *unused);   /* 0x1000e010 */
    long CreateSolid(int w, int h, COLORREF color, RECT *rc);   /* 0x1000e360 */
    void SetSize(int w, int h);                                 /* 0x1000e5c0 */
    void SetBorder(int width, COLORREF color);                  /* 0x1000e5e0 */
    void SetData(int v);                                        /* 0x1000e600 */
    int GetData();                                              /* 0x1000e610 */
    void SetFlag(unsigned char v);                              /* 0x1000e620 */
    unsigned char GetFlag();                                    /* 0x1000e630 */
    long PngReadRows(int h, unsigned char *bits, int pitch);    /* 0x1000e640 */
    long PngEnd();                                              /* 0x1000e700 */
    long PngStart();                                            /* 0x1000e7e0 */
    long PngReadInfo(IBPNGIO *io, int *w, int *h, unsigned short *bpp,
                     unsigned char *bg);                        /* 0x1000e880 */
    long Load(const unsigned char *data, unsigned len, RECT *rc, void *bg);  /* 0x1000ea20 */
    void FreeBits();                                            /* inline */
    void MakeHeader(RECT *r);                                   /* inline */

    RECT m_rc;
    int m_unknown10;
    int m_w;                /* +0x14: the size on the page */
    int m_h;
    HBITMAP m_bmp;          /* +0x1c */
    void *m_bits;
    BITMAPV4HEADER *m_bmi;  /* +0x24 */
    int m_reqW;             /* +0x28: WIDTH and HEIGHT, -1 for none */
    int m_reqH;
    int m_border;           /* +0x30 */
    COLORREF m_borderColor;
    int m_pngOn;            /* +0x38 */
    struct png_struct_def *m_png;
    struct png_info_struct *m_info;
    int m_data;             /* +0x44 */
    unsigned char m_flag;   /* +0x48 */
};

int ib_PcxDecode(const unsigned char *data, void *bits, int pitch);    /* 0x10017410 */

/* A one-shot timer in its own thread: the callback runs when the period
 * ends without a Reset. The blinking caret of a text field uses one. */
class IBTimer;
typedef void (*IBTIMERPROC)(IBTimer *t, int a, int b);
typedef struct IBTIMERCTX
{
    IBTimer *owner;
    int a;
    int b;
    unsigned long period;
    IBTIMERPROC proc;
    HANDLE event;
} IBTIMERCTX;

class IBTimer
{
public:
    IBTimer();                                                  /* 0x10012700 */
    ~IBTimer();                                                 /* 0x10012710 (empty) */
    void Stop();                                                /* 0x10012720 */
    long Reset();                                               /* 0x10012820 */
    long Start(unsigned long period, IBTIMERPROC proc, int a, int b); /* 0x10012840 */

    IBTIMERCTX *m_ctx;
    int m_stop;
    int m_busy;
};

/* the drawing primitives of 32-bit pictures (0x10012f00..) */
int ib_FillRect(int pitch, void *pixels, RECT *rc, RECT *clip, unsigned long color);    /* 0x10012f00 */
int ib_FillRect2(int pitch, void *pixels, RECT *rc, RECT *clip, unsigned long color);   /* 0x10012f60 */
int ib_FocusRect(int pitch, void *pixels, RECT *rc, RECT *clip, unsigned long color);   /* 0x10012fe0 */
int ib_Frame3D(int pitch, void *pixels, RECT *rc, RECT *clip, unsigned long face,
               unsigned long hi, unsigned long lo, int width);                       /* 0x10013180 */
int ib_Frame3DEdge(int pitch, void *pixels, RECT *rc, RECT *clip,
                   unsigned long hi, unsigned long lo, int width);                   /* 0x10013390 */
void ib_ArrowUp3D(int pitch, void *pixels, RECT *rc, RECT *clip, unsigned long color); /* 0x10013580 */
void ib_ArrowDown3D(int pitch, void *pixels, RECT *rc, RECT *clip, unsigned long color); /* 0x10013620 */
void ib_ArrowUp(int pitch, void *pixels, RECT *rc, RECT *clip);                      /* 0x100136b0 */
void ib_ArrowDown(int pitch, void *pixels, RECT *rc, RECT *clip);                    /* 0x10013730 */

/* the text (url.cpp) */
int ib_DrawText(IBFONT *font, const unsigned char *text, IBSURFACE *s, void *pixels,
                RECT *rc, RECT *clip, unsigned long color, int unused, int utf8);  /* 0x1001c1e0 */
int ib_TextWidth(IBFONT *f, const unsigned char *text, int len, int utf8);          /* 0x1001c3d0 */
void ib_StrSplice(char **str, int pos, int n);                                      /* 0x1001c490 */
int ib_HasWide(const char *s);                                                      /* 0x1001c650 */

/* The site that a NovaX plug-in object talks to (a COM-like interface, but
 * __thiscall). */
class INovaXSite
{
public:
    virtual long QueryInterface(void *iid, void **out) = 0;
    virtual long AddRef() = 0;
    virtual long Release() = 0;
    virtual long Invalidate() = 0;
    virtual long CaptureMouse(int on) = 0;
    virtual long CaptureKeys(int on) = 0;
};

/* The object that a NovaX plug-in gives (NovaXQuery); the first entries
 * are those of an IBInputHook. */
class INovaX
{
public:
    virtual long QueryInterface(void *iid, void **out) = 0;
    virtual long AddRef() = 0;
    virtual long Release() = 0;
    virtual long Init(int a, int b, int c, int d) = 0;
    virtual long SetSite(INovaXSite *site) = 0;
    virtual int OnMouse(int x, int y, int type) = 0;
    virtual int OnKey(int key, int type) = 0;
    virtual int Draw(IBSURFACE *s, void *pixels, RECT *rc) = 0;
};

/* an object of the page that a NovaX plug-in draws (object.cpp) */
class CIbObject : public INovaXSite
{
public:
    CIbObject();                                                /* 0x1000ee50 */
    ~CIbObject();                                               /* 0x1000ecc0 */
    long Create(const char *name, int unused1, int unused2,
                int a, int b, int c, int d);                    /* 0x1000ece0 */
    int Draw(IBSURFACE *s, void *pixels, RECT *clip, POINT *scroll);  /* 0x1000ed30 */
    long QueryInterface(void *iid, void **out);                 /* 0x1000edc0 */
    long AddRef();                                              /* folded, returns 0 */
    long Release();                                             /* folded, returns 0 */
    long Invalidate();                                          /* 0x1000edd0 */
    long CaptureMouse(int on);                                  /* 0x1000edf0 */
    long CaptureKeys(int on);                                   /* 0x1000ee20 */

    RECT m_rc;              /* +0x04 */
    int m_unknown14;
    int m_hidden;           /* +0x18 */
    char m_unknown1c[0x14];
    INovaX *m_plugin;       /* +0x30 */
};

/* a run of text of the page (textrun.cpp, 0x38 bytes) */
class CIbText
{
public:
    CIbText();                                                  /* 0x10012530 */
    int Draw(IBSURFACE *s, void *pixels, RECT *clip, POINT *scroll);  /* 0x10012550 */
    int Set(const char *text, unsigned len, RECT *rc, IBFONT *font,
            unsigned long color, unsigned long bg, int utf8);   /* 0x10012610 */
    void SetColor(unsigned long color);                         /* 0x100126b0 */
    void Reset();                                               /* 0x100126c0 */

    RECT m_rc;
    int m_unknown10;
    char *m_text;           /* +0x14 */
    IBFONT *m_font;
    unsigned long m_color;  /* +0x1c */
    unsigned long m_bg;
    int m_sel0;             /* +0x24 */
    int m_sel1;
    int m_unknown2c;
    int m_unknown30;
    int m_utf8;             /* +0x34 */
};

/* a form control (control.cpp, 0xb4 bytes) */
class CIbControl
{
public:
    RECT m_rc;
    int m_10;
    int m_type;                 /* 1 button, 4 text, 5/6 scroll bar, 7 hidden, 9 progress */
    char *m_text;
    int m_min;                  /* a text field: the first character shown */
    int m_max;
    int m_pos;                  /* a text field: the caret */
    int m_step;
    int m_state;                /* 2 pressed */
    unsigned long m_flags;      /* 1 shown, 4 3D, 0x20 password, 0x80 submit, 0x100 focus */
    int m_part;                 /* the part of a scroll bar: 1 up, 2 down, 3 thumb */
    RECT m_rcDown;
    RECT m_rcUp;
    RECT m_rcThumb;
    unsigned m_dragPos;
    int m_dragX;
    int m_dragY;
    int m_74;
    double m_scale;
    unsigned m_maxlen;
    char *m_name;
    char *m_value;
    char *m_font;
    int m_fontsize;
    int m_caretOn;
    IBTimer *m_caret;
    CRITICAL_SECTION m_cs;

    int SetText(const char *text);                              /* 0x10001c40 */
    void SetType(int type);                                     /* 0x10001d10 */
    int SetFlags(unsigned long flags);                          /* 0x10001d20 */
    unsigned long GetFlags();                                   /* 0x10001d30 */
    int SetRect(const RECT *rc);                                /* 0x10001d40 */
    void SetMaxLength(unsigned n);                              /* 0x10001da0 */
    int DrawButton(IBSURFACE *s, void *pixels, RECT *rc, RECT *clip, POINT *ofs, IBCOLORS *c);
    int DrawEdit(IBSURFACE *s, void *pixels, RECT *rc, RECT *clip, POINT *ofs, IBCOLORS *c);
    int DrawScroll(IBSURFACE *s, void *pixels, RECT *rc, RECT *clip, POINT *ofs, IBCOLORS *c,
                   int height, int width);
    int DrawProgress(IBSURFACE *s, void *pixels, RECT *rc, RECT *clip, POINT *ofs, IBCOLORS *c);
    int SetRange(int min, int max);                             /* 0x10002a90 */
    int SetPos(int pos);                                        /* 0x10002ab0 */
    void SetStep(int step);                                     /* 0x10002ac0 */
    int OnMouse(int x, int y, int type, CHtmlView *view);       /* 0x10002ad0 */
    int OnKey(unsigned key, unsigned flags, CHtmlView *view);   /* 0x10002ec0 */
    void GetSize(int *w, int *h);                               /* 0x10003120 */
    void SetName(const char *name);                             /* 0x10003200 */
    const char *GetName();                                      /* 0x10003270 */
    int GetValue(char **out);                                   /* 0x10003280 */
    void KillFocus();                                           /* 0x100032f0 */
    void SetFocus();                                            /* 0x10003320 */
    void SetValue(const char *value);                           /* 0x10003350 */
    const char *GetValueText();                                 /* 0x100033c0 */
    void Copy(CIbControl *c);                                   /* 0x100033d0 */
    int Free();                                                 /* 0x10003420 */
    int Draw(IBSURFACE *s, void *pixels, RECT *clip, POINT *ofs, IBCOLORS *c, int width); /* 0x100034b0 */
    void Reset();                                               /* 0x10003610 */
    CIbControl();                                               /* 0x10003660 */
    ~CIbControl();                                              /* 0x100037f0 */
};

/* The page: its document, its layout and its drawing (CBrowser + 0x10). */
/* The RSA encryption of the form fields (ibcrypt.cpp). */
class CIbRsa
{
public:
    __int64 m_mod;
    __int64 m_exp;

    CIbRsa() : m_mod(0), m_exp(0) { Init(); }
    void Init();                                                /* 0x10016ba0 */
    ~CIbRsa();
    int Encrypt(const unsigned char *in, int len, unsigned *out, int outsize, int *outlen);
    int ParseKey(const char *text, __int64 *exp, __int64 *mod, char *key, int keysize);
    int EncryptText(int exp, int mod, const char *key, const char *text, char *out, int outsize);
    int EncryptWithKey(const char *text, const char *keytext, char *out, int outsize);
};

/* a <meta> of the page */
typedef struct IBMETA
{
    char *name;
    char *content;
} IBMETA;

/* The page: its document, its layout and its drawing (CBrowser + 0x10,
 * 0x1328 bytes). A frame of a frameset is a CHtmlView of its own. */
class CHtmlView : public CIbLayout
{
public:
    CHtmlView();                                                /* 0x100065c0 */
    ~CHtmlView();                                               /* 0x10005b60 */
    int OnKey(unsigned key, unsigned type);                     /* 0x10004a10 */
    int KillFocusAll();                                         /* 0x10004d40 */
    int SetFocus(CIbControl *c);                                /* 0x10004d90 */
    void KillFocus();                                           /* 0x10004dc0 */
    int SetEdit(CIbControl *c);                                 /* 0x10004dd0 */
    void SetViewport(int x, int y, int w, int h);               /* 0x10004df0 */
    void OnScroll(int done, int pos);                           /* 0x10004e30 */
    void SetBusy(int busy);                                     /* 0x10004e80 */
    int UpdateScrollBars();                                     /* 0x10004eb0 */
    int GetScrolling();                                         /* 0x10004fa0 */
    void SetLocation(const char *url);                          /* 0x10004fb0 */
    const char *GetBase();                                      /* 0x10005020 */
    const char *GetTitle();                                     /* 0x10005030 */
    void SetTitle(const char *title);                           /* 0x10005040 */
    const char *GetURL();                                       /* 0x100050c0 */
    void SetCharset(const char *charset);                       /* 0x100050e0 */
    static void OnBackground(long status, const char *url, void *ctx, char *data,
                             unsigned len);                     /* 0x10005120 */
    int Render(IBSURFACE *s, void *pixels, RECT *rc);           /* 0x10005180 */
    int GetInvalidRect(RECT *rc, unsigned max);                 /* 0x10005660 */
    int Invalidate(RECT *rc);                                   /* 0x10005770 */
    int SetFrameset(IBFRAMESET *fs);                            /* 0x100057f0 */
    int SetBackground(const char *url, int fixed);              /* 0x10005830 */
    int GetCookieValue(char *name, char *buf, int size);        /* 0x10005900 */
    int GetMetaValue(char *name, char *buf, int *size);         /* 0x10005940 */
    int GetCookieBuffer(char *name, char *buf, int *size);      /* 0x100059f0 */
    void Reset();                                               /* 0x10005a20 */
    int AddFormDef(IBFORMDEF *f);                               /* 0x10005c90 */
    void AddMeta(const char *name, const char *content);        /* 0x10005de0 */
    void Stop();                                                /* 0x10005e80 */
    static void OnLoad(long status, const char *url, void *ctx, char *data,
                       unsigned len);                           /* 0x100060e0 */
    long Open(const char *url);                                 /* 0x100066f0 */
    long Post(const char *url, const char *data);               /* 0x10006810 */
    int OnMouse(int x, int y, int type);                        /* 0x10006940 */
    static void OnRefresh(IBTimer *t, int a, int b);            /* 0x10006e10 */
    int AddFrame(IBFRAMEDEF *f);                                /* 0x10006e50 */
    long Command(const char *cmd);                              /* 0x10006f90 */
    void Refresh(long seconds, const char *url);                /* 0x100078e0 */

    IBArrayM<CHtmlView *> m_frames;     /* +0xd8: the frames of a frameset */
    RECT m_dirty[255];                  /* +0xe8: the parts to draw again */
    unsigned m_ndirty;                  /* +0x10d8: 0xff for all of the page */
    int m_unknown10dc;
    CIbControl m_vscroll;               /* +0x10e0 */
    CIbControl m_hscroll;               /* +0x1198 */
    POINT m_scroll;                     /* +0x1250 */
    RECT m_viewport;                    /* +0x1258 */
    int m_hasFocus;                     /* +0x1268 */
    CIbControl *m_focus;
    int m_hasEdit;                      /* +0x1270 */
    CIbControl *m_edit;
    int m_busy;                         /* +0x1278 */
    int m_scrolling;                    /* +0x127c: 0 no, 1 yes, 2 auto */
    IBFRAMESET m_frameset;              /* +0x1280 */
    IBArrayM<IBFORMDEF> m_forms;        /* +0x1298 */
    char *m_base;                       /* +0x12a8 */
    char *m_title;                      /* +0x12ac */
    IBTimer m_refresh;                  /* +0x12b0: <meta http-equiv=refresh> */
    int m_hasBg;                        /* +0x12bc */
    int m_bgFixed;                      /* +0x12c0 */
    CIbImage m_bg;                      /* +0x12c4 */
    int m_opening;                      /* +0x1310 */
    IBArrayM<IBMETA> m_meta;            /* +0x1314 */
};

/* An object that takes the mouse or the keys instead of the page. */
class IBInputHook
{
public:
    virtual void f0();
    virtual void f1();
    virtual void f2();
    virtual void f3();
    virtual void f4();
    virtual int OnMouse(int x, int y, int type);
    virtual int OnKey(int key, int type);
};

/* The browser: the history, the page, the surface and the input thread.
 * 0x1398 bytes (ibrowse.cpp's g_Browser). */
class CBrowser
{
public:
    IBStack<char *> m_history;          /* the addresses, the current last */
    CHtmlView m_view;
    int m_width;
    int m_height;
    IBSURFACE m_surf;
    unsigned long *m_buffer;            /* 32-bit pixels for an 8-bit surface */
    IBInputHook *m_mouseHook;
    IBInputHook *m_keyHook;
    HANDLE m_thread;
    IBQueue<IBEVENT> m_events;
    HANDLE m_event;
    int m_quit;
    int m_unknown1394;

    int GetTitle(char *buf, unsigned *size);                    /* 0x10001000 */
    int Invalidate(RECT *rc);                                   /* 0x10001070 */
    int RenderRect(void *pixels, RECT *rc);                     /* 0x10001080 */
    int GetInvalidRect(RECT *rc, int flags);                    /* 0x100010b0 */
    int SetSize(int w, int h, IBSURFACE *s);                    /* 0x100010e0 */
    int OnMouse(int x, int y, int type);                        /* 0x10001160 */
    int OnKey(int key, int type);                               /* 0x100011a0 */
    void SetMouseHook(IBInputHook *h);                          /* 0x100011e0 */
    void SetKeyHook(IBInputHook *h);                            /* 0x100011f0 */
    int GetCookieValue(char *name, char *buf, int size);        /* 0x10001200 */
    int GetMetaValue(char *name, char *buf, int *size);         /* 0x10001210 */
    int GetCookieBuffer(char *name, char *buf, int *size);      /* 0x10001220 */
    int Render(void *pixels, void *pal, int palsize);           /* 0x100013a0 */
    void Clear();                                               /* 0x100014c0 */
    void Stop();                                                /* 0x10001520 */
    static unsigned __stdcall ThreadProc(void *p);              /* 0x10001580 */
    CBrowser();                                                 /* 0x100018a0 */
    ~CBrowser();                                                /* 0x10001980 */
    int OpenURL(const char *url);                               /* 0x10001aa0 */
    int PostMouse(int x, int y, int type);                      /* 0x10001b20 */
    int PostKey(int key, int type);                             /* 0x10001b70 */
    void Prev();                                                /* 0x10001bc0 */
    void Next();                                                /* 0x10012710 (empty) */
    void StopAndBack();                                         /* 0x10001c30 */
};

/* the page plug-ins (ibdll.cpp) */
typedef int (*IBDLLMSGFN)(void *msg);

struct IBDLLMGR;

typedef struct IBDLL
{
    struct IBDLLMGR *mgr;
    struct IBDLL *prev;
    struct IBDLL *next;
    char *name;
    HMODULE module;
    IBDLLMSGFN fn;
    char namebuf[1];
} IBDLL;

typedef struct IBDLLMGR
{
    HANDLE mutex;
    IBDLL *head;
    IBDLL *tail;
    int count;
    IBDLL *current;
} IBDLLMGR;

/* the first message: the version of the plug-in (0x10000 = 1.0) */
typedef struct IBDLLMSG
{
    int type;
    int *version;
    int unknown[14];
} IBDLLMSG;

IBDLLMGR *ibdll_Create(void);                                   /* 0x100158e0 */
void ibdll_Unload(IBDLLMGR *m);                                 /* 0x100159a0 */
void ibdll_Free(IBDLLMGR *m);                                   /* 0x10015a70 */
IBDLL *ibdll_Get(IBDLLMGR *m, const char *name, int setcurrent); /* 0x10015c50 */
int ibdll_Send(IBDLL *d, void *msg);                            /* 0x10015a20 */
void ib_WriteProfileInt(const char *section, const char *key, int value, const char *file); /* 0x100158a0 */

/* the parts of a URL (ib_ParseUrl) */
typedef struct IBURL
{
    char *scheme;       /* "http" */
    char *host;         /* "www.novaworld.net" (with the port) */
    char *path;         /* "/dir/page.html" */
    char *params;       /* ";..." */
    char *query;        /* "?..." */
    char *fragment;     /* "#..." */
    int relative;       /* the path does not start with '/' */
} IBURL;
void ib_ParseUrl(const char *url, IBURL *u);                    /* 0x1001b4c0 */

/* free the parts of a URL */
static __forceinline void ibs_FreeUrl(IBURL *u)
{
    if (u->scheme)
    {
        delete u->scheme;
        u->scheme = 0;
    }
    if (u->host)
    {
        delete u->host;
        u->host = 0;
    }
    if (u->path)
    {
        delete u->path;
        u->path = 0;
    }
    if (u->params)
    {
        delete u->params;
        u->params = 0;
    }
    if (u->query)
    {
        delete u->query;
        u->query = 0;
    }
    if (u->fragment)
    {
        delete u->fragment;
        u->fragment = 0;
    }
}

/* the answer to a request */
typedef struct IBRESPONSE
{
    long mtime;                         /* the time of the page */
    int cache;                          /* 1: keep the page in the cache */
    char *data;
    unsigned len;
    int status;                         /* the HTTP status (200) */
} IBRESPONSE;

/* a cookie (0x18 bytes) */
typedef struct IBCOOKIE
{
    char *name;
    char *value;
    char *expires;                      /* the first 29 characters */
    char *path;
    char *domain;
    int secure;
} IBCOOKIE;

/* the cookies of one host */
typedef struct IBCOOKIEHOST
{
    unsigned hash;                      /* ib_Hash of the host name */
    IBCOOKIE *list;
    unsigned count;
    struct IBCOOKIEHOST *next;
} IBCOOKIEHOST;

/* an asynchronous request (ib_FetchProc) */
typedef struct IBFETCH
{
    char *url;
    char *base;
    void (*done)(long hr, const char *url, void *ctx, char *data, unsigned len);
    void *ctx;
    char *post;
} IBFETCH;

extern IBDLLMGR *g_IbDll;               /* 0x10048634 */

/* a file of the page cache (0x14 bytes) */
typedef struct IBCACHE
{
    HANDLE done;                        /* set when the download stops */
    char *name;                         /* "cache\\" + the URL */
    int age;                            /* the MRU count, low is new */
    int busy;                           /* 1 while a download runs */
    long mtime;                         /* the time of the file */
} IBCACHE;

/* a request thread */
typedef struct IBTHREAD
{
    HANDLE thread;
    unsigned id;
} IBTHREAD;

char *ib_ResolveUrl(const char *base, const char *url);         /* 0x1001b830 */
long ib_ReadFile(const char *name, char **data, unsigned *len); /* 0x100139d0 */
long ibcmd_GetData(const char *cmd, char **data, unsigned *len); /* 0x10013a60 */
unsigned __stdcall ib_FetchProc(void *p);                        /* 0x10013c40 */

/* a socket of the HTTP client (0x198 bytes) */
class CIbSocket
{
public:
    WSADATA m_wsa;
    int m_wsaOk;                        /* +0x190 */
    SOCKET m_sock;                      /* +0x194 */

    CIbSocket();                                                /* 0x100103b0 */
    ~CIbSocket();                                               /* 0x10010a10 */
    long Resolve(const char *host, unsigned long *addr);        /* 0x100103f0 */
    long Close();                                               /* 0x10010460 */
    long Send(const char *buf, int len);                        /* 0x10010490 */
    long Recv(char **hdr, char **data, unsigned *len);          /* 0x10010500 */
    long Connect(unsigned long *addr, unsigned short port);     /* 0x10010a40 */
};

/* a connection to a host */
typedef struct IBCONN
{
    CIbSocket *sock;
    HANDLE mutex;                       /* one request at a time */
    char *host;
    int refs;                           /* the requests that use it */
} IBCONN;

/* the HTTP client (0x1a0 bytes) */
class CIbHttp
{
public:
    WSADATA m_wsa;
    int m_wsaOk;                        /* +0x190 */
    HANDLE m_mutex;                     /* +0x194 */
    IBList<IBCONN> m_conns;             /* +0x198 */

    long ParseCookie(const char *s, IBCOOKIE *c);               /* 0x1000ee70 */
    long Post(CIbSocket *s, const char *post, unsigned postlen, IBRESPONSE *r,
              IBURL *u, const char *url);                       /* 0x1000f170 */
    IBNode<IBCONN> *Connect(IBURL *u);                          /* 0x1000f6b0 */
    CIbHttp() { Init(); }
    ~CIbHttp() { Shutdown(); }
    CIbHttp *Init();                                            /* 0x1000f8d0 */
    void Shutdown();                                            /* 0x1000f920 */
    long Get(const char *url, long mtime, IBRESPONSE *r);       /* 0x1000f950 */
    long Request(const char *url, const char *post, unsigned postlen, IBRESPONSE *r); /* 0x1000fba0 */
    long Fetch(CIbSocket *s, const char *url, IBURL *u, long mtime, IBRESPONSE *r); /* 0x1000fe00 */
};
extern CIbHttp g_Http;                  /* 0x10048468 */
long ibcookie_Set(const char *url, IBCOOKIE *list, unsigned count);     /* 0x10013d10 */
long ibcookie_GetHost(const char *host, IBCOOKIE **list, unsigned *count); /* 0x100140d0 */
const char *ib_StrIStr(const char *s, const char *pat);         /* 0x1001c5b0 */
long ib_ParseDate(const char *date);                            /* 0x1001c750 */
int ib_HttpDate(long t, char *out, unsigned size);              /* 0x1001b0c0 */
int ib_StrDup(const char *s, char **out);                       /* 0x1001af00 */
int ibcfg_FindFont(const char *name);                           /* 0x1001b480 */
void ibcfg_AddFont(const char *name, int font);                 /* 0x1001cbd0 */
void ib_ErrPrintf(const char *fmt, int arg);                    /* 0x100165e0 */
void ib_ErrPuts(const char *text);                              /* 0x10016640 */
extern int g_CacheAll;                  /* 0x10048644 */
void ib_Trace(const char *fmt, ...);    /* empty (folded) */

extern IBList<IBTHREAD> g_Threads;      /* 0x10048458 */
extern IBList<IBCACHE> g_Cache;         /* 0x10048460 */
extern IBCOOKIEHOST *g_Cookies[255];    /* 0x10048058 */

/* the functions of other source files */
__declspec(nothrow) unsigned ib_strlen(const char *s);                              /* 0x1001b2e0 */
void ibdl_StopAll(void);                                        /* 0x10014d10 */
int ibcache_Init(void);                                         /* 0x10014940 */
void ibcache_Flush(void);                                       /* 0x10014f40 */
void ibcache_Shutdown(void);                                    /* 0x10014e30 */
int ibcache_Has(const char *base, const char *url);             /* 0x10014710 */
long ibcache_Get(const char *base, const char *url, char **data, unsigned *len); /* 0x10015130 */
long ibfetch_Get(const char *base, const char *url,
                 void (*done)(long, const char *, void *, char *, unsigned), void *ctx); /* 0x100157b0 */
int ib_Quantize(unsigned long *src, void *dst, int w, int h, void *pal, int palsize); /* 0x100188a0 */
void ib_SysDump(EXCEPTION_POINTERS *ep, char **out);            /* 0x10018b20 */
int ibrowse_IsAsleep(void);                                     /* 0x100189e0 */
int ibrowse_SetCallbackFn(int which, void (*fn)(void));         /* 0x10018a00 */
void ib_Callback(int which, int arg, int wait);                 /* 0x10018a20 */
int ib_ShellOpen(const char *file);                             /* 0x10018ad0 */
void ib_SetAbort(int abort);                                    /* 0x10018af0 */

/* the shared state of the browser (ibwake.cpp) */
extern HANDLE g_hWakeEvent;             /* 0x10048638 */
extern int g_NoWakeEvent;               /* 0x1004863c */
extern HINSTANCE g_hInstance;                                   /* ibrowse.cpp */
extern int g_Abort;                     /* 0x10048640 */
extern void (*g_Callbacks[8])(void);    /* 0x1004864c */
extern int g_Sleeping;                  /* 0x1004866c */
extern int g_RenderOff;                 /* 0x10044094 */
extern CBrowser *g_Browser;             /* 0x10048614 */

int ibnovax_Query(const char *name, int *result);               /* 0x10016e80 */
int ibnovax_Init(void);                                         /* 0x10016f70 */
void ibnovax_Shutdown(void);                                    /* 0x10016fb0 */
int ibnovax_Scan(const char *dir);                              /* 0x100170f0 */

#endif
