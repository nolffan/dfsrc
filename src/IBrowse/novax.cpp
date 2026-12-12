/* novax.cpp -- IBrowse.dll: the NovaX plug-ins. At the first
 * initialisation the browser loads each DLL of novax/ and asks it for its
 * version (NovaXVersion(1), NovaXVersion(2)) and for the names that it
 * answers (NovaXAvailable). NovaXQuery goes to the first plug-in whose
 * names hold the name of the query. 0x10016e80..0x10017405 in the retail
 * DLL.
 */
#include "ibrowse.h"

typedef struct NOVAX
{
    int version1;
    int version2;
    char *dll;
    char *names;
    HMODULE module;
} NOVAX;

typedef int (*NOVAXQUERYFN)(const char *name, int *result);
typedef int (*NOVAXVERSIONFN)(int which);
typedef void (*NOVAXAVAILABLEFN)(char *names, int *size);

IBArray<NOVAX> g_NovaX = { 0, 0, 0, 5 };       /* 0x10042748 */

/* 0x10016e80 */
int ibnovax_Query(const char *name, int *result)
{
    int r = E_FAIL;

    *result = 0;
    for (unsigned i = 0; i < g_NovaX.m_count; i++)
    {
        if (strstr(g_NovaX.m_data[i].names, name))
        {
            if (!g_NovaX.m_data[i].module)
            {
                g_NovaX.m_data[i].module = LoadLibraryA(g_NovaX.m_data[i].dll);
                if (!g_NovaX.m_data[i].module)
                    return E_FAIL;
            }
            NOVAXQUERYFN fn = (NOVAXQUERYFN)GetProcAddress(g_NovaX.m_data[i].module, "NovaXQuery");
            if (!fn)
            {
                FreeLibrary(g_NovaX.m_data[i].module);
                g_NovaX.m_data[i].module = 0;
                break;
            }
            r = fn(name, result);
            break;
        }
    }
    return r;
}

/* 0x10016f70 */
int ibnovax_Init(void)
{
    g_NovaX.Free();
    return 0;
}

/* 0x10016fb0 */
void ibnovax_Shutdown(void)
{
    for (unsigned i = 0; i < g_NovaX.m_count; i++)
    {
        if (g_NovaX.m_data[i].dll)
        {
            delete g_NovaX.m_data[i].dll;
            g_NovaX.m_data[i].dll = 0;
        }
        if (g_NovaX.m_data[i].names)
        {
            delete g_NovaX.m_data[i].names;
            g_NovaX.m_data[i].names = 0;
        }
        if (g_NovaX.m_data[i].module)
            FreeLibrary(g_NovaX.m_data[i].module);
    }
    g_NovaX.Free();
}

/* 0x100170f0 (IBArray<NOVAX>::Add is 0x10017060) */
int ibnovax_Scan(const char *dir)
{
    WIN32_FIND_DATAA fd;
    HANDLE h;
    char *pattern;

    if (!dir || !*dir)
        return 0;
    pattern = ibs_Cat(ibs_Dup(dir), "\\*.dll");
    h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE)
        return E_FAIL;
    do
    {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (fd.nFileSizeLow > 0 || fd.nFileSizeHigh > 0))
        {
            char *path = ibs_Cat(ibs_Cat(ibs_Dup(dir), "\\"), fd.cFileName);
            HMODULE m = LoadLibraryA(path);
            if (m)
            {
                NOVAXVERSIONFN version = (NOVAXVERSIONFN)GetProcAddress(m, "NovaXVersion");
                if (version)
                {
                    NOVAX e;
                    e.version1 = version(1);
                    e.version2 = version(2);
                    NOVAXAVAILABLEFN available = (NOVAXAVAILABLEFN)GetProcAddress(m, "NovaXAvailable");
                    if (available)
                    {
                        int size;
                        available(0, &size);
                        char *names = new char[size];
                        if (names)
                        {
                            available(names, &size);
                            e.dll = ibs_Dup(path);
                            e.names = names;
                            e.module = 0;
                            g_NovaX.Add(e);
                        }
                    }
                }
                FreeLibrary(m);
            }
            if (path)
                delete path;
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    if (pattern)
        delete pattern;
    return 0;
}
