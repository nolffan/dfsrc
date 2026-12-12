/* object.cpp -- IBrowse.dll: an object of the page that a NovaX plug-in
 * draws (the plug-in gets the object as its site). 0x1000ecc0..0x1000ee63
 * in the retail DLL.
 */
#include "ibrowse.h"

extern "C" int ibrowse_Invalidate2(void *rc);                   /* 0x100160d0 */
void ib_SetMouseHook(IBInputHook *h);                           /* 0x1001aec0 */
void ib_SetKeyHook(IBInputHook *h);                             /* 0x1001aee0 */

/* 0x1000ee50 */
CIbObject::CIbObject()
{
    m_unknown14 = 0;
    m_plugin = 0;
    m_hidden = 0;
}

/* 0x1000ecc0 */
CIbObject::~CIbObject()
{
    if (m_plugin)
        m_plugin->Release();
}

/* 0x1000ece0: asks the NovaX plug-ins for the object and starts it */
long CIbObject::Create(const char *name, int unused1, int unused2, int a, int b, int c, int d)
{
    long hr = ibnovax_Query(name, (int *)&m_plugin);
    if (hr >= 0)
    {
        m_plugin->Init(a, b, c, d);
        m_plugin->SetSite(this);
        hr = 0;
    }
    return hr;
}

/* 0x1000ed30 */
int CIbObject::Draw(IBSURFACE *s, void *pixels, RECT *clip, POINT *scroll)
{
    RECT r;
    RECT t;

    if (m_hidden)
        return 0;
    CopyRect(&r, &m_rc);
    OffsetRect(&r, -scroll->x, -scroll->y);
    if (IntersectRect(&t, &r, clip))
        return m_plugin->Draw(s, pixels, &t);
    return 1;
}

/* 0x1000edc0 */
long CIbObject::QueryInterface(void *iid, void **out)
{
    return E_NOINTERFACE;
}

/* AddRef and Release: the retail link folds them with the other functions
 * that return 0 (ibrowse_GetColor) */
long CIbObject::AddRef()
{
    return 0;
}

long CIbObject::Release()
{
    return 0;
}

/* 0x1000edd0 */
long CIbObject::Invalidate()
{
    ibrowse_Invalidate2(&m_rc);
    ib_Callback(5, 0, 0);
    return 0;
}

/* 0x1000edf0 */
long CIbObject::CaptureMouse(int on)
{
    if (!m_hidden)
    {
        if (on)
        {
            ib_SetMouseHook((IBInputHook *)m_plugin);
            return 0;
        }
        ib_SetMouseHook(0);
    }
    return 0;
}

/* 0x1000ee20 */
long CIbObject::CaptureKeys(int on)
{
    if (!m_hidden)
    {
        if (on)
        {
            ib_SetKeyHook((IBInputHook *)m_plugin);
            return 0;
        }
        ib_SetKeyHook(0);
    }
    return 0;
}
