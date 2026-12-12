/* ibcfg.cpp -- IBrowse.dll: the start and the end of the browser state,
 * with the configuration file .\ibrowse.cfg ([GENERAL] UTF8 and the
 * [FONTMAP] fonts of each block of Unicode). 0x1001b300..0x1001b4b1 and
 * 0x1001cc30..0x1001cd8e in the retail DLL.
 */
#include <stdio.h>
#include <stdlib.h>
#include <mbstring.h>
#include "ibrowse.h"

#define IBCFG_FILE ".\\ibrowse.cfg"

HANDLE g_hEvent2;                       /* 0x10048630 */
IBDLLMGR *g_IbDll;                        /* 0x10048634 */
int g_Utf8;                             /* 0x10048648 */



/* 0x1001b300 */
int ibcfg_Load(void)
{
    char prop[256];
    char buf[256];
    char fixed[256];
    int n;

    g_Abort = 0;
    SetEvent(g_hWakeEvent);
    g_Callbacks[0] = 0;
    g_Callbacks[1] = 0;
    g_Callbacks[2] = 0;
    g_Callbacks[3] = 0;
    g_Callbacks[4] = 0;
    g_Callbacks[5] = 0;
    g_Callbacks[6] = 0;
    g_Callbacks[7] = 0;
    g_IbDll = ibdll_Create();
    if (!g_IbDll)
        return -1;
    g_Fonts.Init();
    if (!g_NoWakeEvent)
    {
        g_hWakeEvent = CreateEventA(0, TRUE, FALSE, 0);
        g_hEvent2 = CreateEventA(0, FALSE, FALSE, 0);
    }
    for (n = 0; g_Blocks[n].name; n++)
        ;
    GetPrivateProfileStringA("GENERAL", "UTF8", "0", buf, 0xff, IBCFG_FILE);
    g_Utf8 = atoi(buf);
    for (int i = 0; i < n; i++)
    {
        sprintf(prop, "%s Proportional", g_Blocks[i].name);
        sprintf(fixed, "%s Fixed", g_Blocks[i].name);
        const char *def = g_Fonts.GetFont(g_Blocks[i].font);
        GetPrivateProfileStringA("FONTMAP", prop, def, g_Blocks[i].prop, 0x20, IBCFG_FILE);
        GetPrivateProfileStringA("FONTMAP", fixed, def, g_Blocks[i].fixed, 0x20, IBCFG_FILE);
    }
    return 0;
}

/* 0x1001b480: the font of a name of the pages */
int ibcfg_FindFont(const char *name)
{
    for (IBNode<IBFONTNAME> *m = g_FontMap.m_head; m; m = m->next)
    {
        if (!_mbscmp((const unsigned char *)m->data.name, (const unsigned char *)name))
            return m->data.font;
    }
    return 0;
}

/* 0x1001cc30: RETAIL BUG: the wake event is set after it is closed */
void ibcfg_Save(void)
{
    char prop[256];
    char fixed[256];
    int n;

    if (!g_NoWakeEvent)
    {
        CloseHandle(g_hWakeEvent);
        CloseHandle(g_hEvent2);
    }
    g_Abort = 1;
    SetEvent(g_hWakeEvent);
    if (g_Browser)
        g_Browser->Clear();
    for (IBNode<IBFONTNAME> *m = g_FontMap.m_head; m; m = m->next)
    {
        if (m->data.name)
        {
            delete m->data.name;
            m->data.name = 0;
        }
    }
    g_FontMap.Clear();
    ibdll_Unload(g_IbDll);
    ibdll_Free(g_IbDll);
    g_IbDll = 0;
    g_Fonts.Release();
    for (n = 0; g_Blocks[n].name; n++)
        ;
    ib_WriteProfileInt("GENERAL", "UTF8", g_Utf8, IBCFG_FILE);
    for (int i = 0; i < n; i++)
    {
        sprintf(prop, "%s Proportional", g_Blocks[i].name);
        sprintf(fixed, "%s Fixed", g_Blocks[i].name);
        WritePrivateProfileStringA("FONTMAP", prop, g_Blocks[i].prop, IBCFG_FILE);
        WritePrivateProfileStringA("FONTMAP", fixed, g_Blocks[i].fixed, IBCFG_FILE);
    }
}
