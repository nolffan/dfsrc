/* browser.cpp -- IBrowse.dll: CBrowser, the browser object of the exports
 * (ibrowse.cpp's g_Browser): the history of the addresses, the page, the
 * surface, and a thread that gives the queued mouse and key events to the
 * page. 0x10001000..0x10001c3b in the retail DLL.
 */
#include <process.h>
#include "ibrowse.h"

/* 0x10001000: the title of the page. Without a buffer, the size that the
 * title needs (with its NUL). */
int CBrowser::GetTitle(char *buf, unsigned *size)
{
    if (!buf)
    {
        const char *t = m_view.GetTitle();
        if (t)
            *size = ib_strlen(t) + 1;
        else
            *size = 0;
        return 0;
    }
    const char *t = m_view.GetTitle();
    if (t)
    {
        unsigned n = ib_strlen(t) + 1;
        if (n >= *size)
            n = *size;
        strncpy(buf, t, n);
    }
    return 0;
}

/* 0x10001070 */
int CBrowser::Invalidate(RECT *rc)
{
    return m_view.Invalidate(rc);
}

/* 0x10001080 */
int CBrowser::RenderRect(void *pixels, RECT *rc)
{
    if (ibrowse_IsAsleep())
        return 0;
    return m_view.Render(&m_surf, pixels, rc);
}

/* 0x100010b0 */
int CBrowser::GetInvalidRect(RECT *rc, int flags)
{
    if (ibrowse_IsAsleep())
        return 0;
    return m_view.GetInvalidRect(rc, flags);
}

/* 0x100010e0 */
int CBrowser::SetSize(int w, int h, IBSURFACE *s)
{
    m_width = w;
    m_height = h;
    m_surf = *s;
    m_view.SetViewport(0, 0, w, h);
    if (m_surf.bits == 8)
    {
        m_buffer = (unsigned long *)new char[w * h * 4];
        if (!m_buffer)
            return E_OUTOFMEMORY;
    }
    return 0;
}

/* 0x10001160 */
int CBrowser::OnMouse(int x, int y, int type)
{
    if (ibrowse_IsAsleep())
        return 0;
    if (m_mouseHook)
        return m_mouseHook->OnMouse(x, y, type);
    return m_view.OnMouse(x, y, type);
}

/* 0x100011a0 */
int CBrowser::OnKey(int key, int type)
{
    if (ibrowse_IsAsleep())
        return 0;
    if (m_keyHook)
        return m_keyHook->OnKey(key, type);
    return m_view.OnKey(key, type);
}

/* 0x100011e0 */
void CBrowser::SetMouseHook(IBInputHook *h)
{
    m_mouseHook = h;
}

/* 0x100011f0 */
void CBrowser::SetKeyHook(IBInputHook *h)
{
    m_keyHook = h;
}

/* 0x10001200 */
int CBrowser::GetCookieValue(char *name, char *buf, int size)
{
    return m_view.GetCookieValue(name, buf, size);
}

/* 0x10001210 */
int CBrowser::GetMetaValue(char *name, char *buf, int *size)
{
    return m_view.GetMetaValue(name, buf, size);
}

/* 0x10001220 */
int CBrowser::GetCookieBuffer(char *name, char *buf, int *size)
{
    return m_view.GetCookieBuffer(name, buf, size);
}

/* 0x100013a0: draw the page into the pixels. An 8-bit surface is drawn
 * into m_buffer first, then reduced to the palette `pal`. */
int CBrowser::Render(void *pixels, void *pal, int palsize)
{
    RECT rc;
    IBSURFACE s;

    if (ibrowse_IsAsleep())
        return 0;
    SetRect(&rc, 0, 0, m_width, m_height);
    if (m_surf.bits == 8)
    {
        s.width = m_width;
        s.height = m_height;
        s.pitch = m_width * 4;
        s.bits = 32;
        s.unknown10 = 0;
        s.rmask = 0xff0000;
        s.gmask = 0xff00;
        s.bmask = 0xff;
        m_view.Render(&s, m_buffer, &rc);
        if (pal)
        {
            memset(pal, 0, (short)palsize);
            ib_Quantize(m_buffer, pixels, m_width, m_height, pal, palsize);
        }
        return 0;
    }
    if (!ibrowse_IsAsleep())
        m_view.Render(&m_surf, pixels, &rc);
    return 0;
}

/* 0x100014c0 */
void CBrowser::Clear()
{
    m_events.Empty();
    m_view.Reset();
}

/* 0x10001520 */
void CBrowser::Stop()
{
    m_view.Stop();
    m_events.Empty();
}

/* take the next event of the queue: S_FALSE when it is empty. The retail
 * code has no function for it (it is always expanded inline). */
static __forceinline int ibq_Pop(IBQueue<IBEVENT> *q, IBEVENT *e)
{
    int r = S_FALSE;
    WaitForSingleObject(q->m_mutex, INFINITE);
    if (q->m_head != q->m_tail)
    {
        *e = q->m_data[q->m_head];
        q->m_head++;
        if (q->m_head >= q->m_size)
            q->m_head = 0;
        r = S_OK;
    }
    ReleaseMutex(q->m_mutex);
    return r;
}

/* 0x10001580: the input thread. */
unsigned __stdcall CBrowser::ThreadProc(void *p)
{
    CBrowser *b = (CBrowser *)p;
    IBEVENT e;

    while (!b->m_quit)
    {
        if (b->m_events.Count() == 0)
        {
            ResetEvent(b->m_event);
            WaitForSingleObject(b->m_event, INFINITE);
        }
        if (b->m_quit)
            break;
        if (ibq_Pop(&b->m_events, &e) == S_OK)
        {
            switch (e.type)
            {
            case 1:
                if (!ibrowse_IsAsleep())
                {
                    if (b->m_mouseHook)
                        b->m_mouseHook->OnMouse(e.a, e.b, e.c);
                    else
                        b->m_view.OnMouse(e.a, e.b, e.c);
                }
                break;
            case 2:
                if (!ibrowse_IsAsleep())
                {
                    if (b->m_keyHook)
                        b->m_keyHook->OnKey(e.a, e.b);
                    else
                        b->m_view.OnKey(e.a, e.b);
                }
                break;
            }
        }
    }
    return 0;
}

/* 0x100018a0 */
CBrowser::CBrowser()
{
    unsigned id;

    m_width = 640;
    m_height = 480;
    m_buffer = 0;
    m_mouseHook = 0;
    m_keyHook = 0;
    m_quit = 0;
    m_thread = (HANDLE)_beginthreadex(0, 0, ThreadProc, this, 0, &id);
    m_event = CreateEventA(0, 0, 0, 0);
}

/* 0x10001980 */
CBrowser::~CBrowser()
{
    char *url;

    m_quit = 1;
    SetEvent(m_event);
    CloseHandle(m_event);
    if (WaitForSingleObject(m_thread, 100) == WAIT_TIMEOUT)
        TerminateThread(m_thread, 0);
    CloseHandle(m_thread);
    while (m_history.Pop(url) >= 0)
    {
        if (url)
            delete url;
    }
    if (m_buffer)
    {
        delete m_buffer;
        m_buffer = 0;
    }
}

/* 0x10001aa0 */
int CBrowser::OpenURL(const char *url)
{
    char *copy;

    ibdl_StopAll();
    if (!url)
        copy = 0;
    else
    {
        copy = new char[strlen(url) + 1];
        strcpy(copy, url);
    }
    m_history.Push(copy);
    m_view.Stop();
    m_view.SetLocation(url);
    m_view.Open(url);
    return 0;
}

/* 0x10001b20 */
int CBrowser::PostMouse(int x, int y, int type)
{
    IBEVENT e;

    e.type = 1;
    e.a = x;
    e.b = y;
    e.c = type;
    m_events.Put(&e);
    SetEvent(m_event);
    return 1;
}

/* 0x10001b70 */
int CBrowser::PostKey(int key, int type)
{
    IBEVENT e;

    e.type = 2;
    e.a = key;
    e.b = type;
    m_events.Put(&e);
    SetEvent(m_event);
    return 1;
}

/* 0x10001bc0: back to the address before the current one. */
void CBrowser::Prev()
{
    char *url;

    if (m_history.Pop(url) < 0 || !url)
        return;
    delete url;
    if (m_history.m_count > 0)
    {
        url = m_history.m_data[m_history.m_count - 1];
        if (url)
        {
            ibdl_StopAll();
            m_view.Stop();
            m_view.SetLocation(url);
            m_view.Open(url);
        }
    }
}

/* 0x10012710: empty (folded with the other empty functions) */
void CBrowser::Next()
{
}

/* 0x10001c30 */
void CBrowser::StopAndBack()
{
    ibdl_StopAll();
    Prev();
}
