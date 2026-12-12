/* cache.cpp -- IBrowse.dll: the page cache (the "cache" folder and its
 * "mru.txt" list) and the request threads. 0x10014710..0x100157a8 in the
 * retail DLL.
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <io.h>
#include <process.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/utime.h>
#include "ibrowse.h"

#undef _fileno

IBList<IBTHREAD> g_Threads;             /* 0x10048458 */
IBList<IBCACHE> g_Cache;                /* 0x10048460 */
static HANDLE s_CacheLock;              /* 0x10048050 */

/* the name of the cache file of a URL: "cache\" and the URL to the '?',
 * with '_' for each character that is not a letter or a digit */
static __forceinline char *ibcache_FileName(const char *full)
{
    const char *e = full;
    while (*e != '?' && *e)
        e++;
    char *t = new char[e - full + 1];
    memcpy(t, full, e - full);
    t[e - full] = 0;
    for (char *p = t; *p; p++)
        if (!isalnum(*p))
            *p = '_';
    char *file = new char[strlen(t) + 7];
    strcpy(file, "cache\\");
    strcat(file, t);
    delete t;
    return file;
}

/* 0x10014710: 1 if the page is in the cache */
int ibcache_Has(const char *base, const char *url)
{
    int has = 0;
    char *full = ib_ResolveUrl(base, url);
    char *file = ibcache_FileName(full);
    if (ib_StrNICmp(url, "FILE", 4))
    {
        for (IBNode<IBCACHE> *n = g_Cache.m_head; n; n = n->next)
        {
            if (!stricmp(n->data.name, file) && n->data.busy)
            {
                FILE *f = fopen(file, "rb");
                if (f)
                {
                    has = 1;
                    fclose(f);
                }
                break;
            }
        }
    }
    else
        has = 1;
    delete full;
    delete file;
    return has;
}

/* 0x10014940: find the files of the cache and read their ages from
 * mru.txt. 1 if the cache folder is new. */
int ibcache_Init(void)
{
    WIN32_FIND_DATAA fd;
    char name[MAX_PATH];
    int age;
    IBCACHE c;

    HANDLE h = FindFirstFileA("cache\\*", &fd);
    if (h == INVALID_HANDLE_VALUE)
    {
        CreateDirectoryA("cache", 0);
        return 1;
    }
    do
    {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            && (fd.nFileSizeLow > 0 || fd.nFileSizeHigh > 0)
            && ib_StrCmp(fd.cFileName, "mru.txt"))
        {
            char *s = new char[ib_strlen("cache\\") + 1 + ib_strlen(fd.cFileName)];
            if (s)
            {
                strcpy(s, "cache\\");
                strcat(s, fd.cFileName);
                c.name = s;
                c.done = 0;
                c.age = 0x7fffffff;
                c.busy = 0;
                g_Cache.Add(0, &c);
            }
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    FILE *f = fopen("cache\\mru.txt", "r");
    if (f)
    {
        while (fscanf(f, "%s %d", name, &age) == 2)
        {
            for (IBNode<IBCACHE> *n = g_Cache.m_head; n; n = n->next)
            {
                if (!ib_StrCmp(n->data.name, name))
                {
                    n->data.age = age;
                    if (age < 0x7fffffff)
                        n->data.age = age + 1;
                    break;
                }
            }
        }
        fclose(f);
    }
    else
    {
        for (IBNode<IBCACHE> *n = g_Cache.m_head; n; n = n->next)
            n->data.age = 1;
    }
    s_CacheLock = CreateMutexA(0, 0, 0);
    return 0;
}

/* 0x10014b50: start an asynchronous request; done() gets the answer */
long ibfetch_Start(const char *base, const char *url, const char *post,
                   void (*done)(long, const char *, void *, char *, unsigned), void *ctx)
{
    IBTHREAD t;

    IBFETCH *f = new IBFETCH;
    if (!f)
        return E_OUTOFMEMORY;
    f->done = done;
    f->ctx = ctx;
    if (!post)
        f->post = 0;
    else
    {
        f->post = new char[strlen(post) + 1];
        strcpy(f->post, post);
    }
    if (!url)
        f->url = 0;
    else
    {
        f->url = new char[strlen(url) + 1];
        strcpy(f->url, url);
    }
    if (!base)
        f->base = 0;
    else
    {
        f->base = new char[strlen(base) + 1];
        strcpy(f->base, base);
    }
    t.thread = (HANDLE)_beginthreadex(0, 0, ib_FetchProc, f, 0, &t.id);
    if (!t.thread)
        return E_FAIL;
    g_Threads.Add(0, &t);
    return 0;
}

/* 0x10014d10: stop all the requests */
void ibdl_StopAll(void)
{
    ib_SetAbort(1);
    for (IBNode<IBCACHE> *n = g_Cache.m_head; n; n = n->next)
    {
        CloseHandle(n->data.done);
        n->data.done = 0;
    }
    for (IBNode<IBTHREAD> *t = g_Threads.m_head; t; t = t->next)
    {
        WaitForSingleObject(t->data.thread, 1000);
        CloseHandle(t->data.thread);
    }
    g_Threads.Clear();
    ib_SetAbort(0);
}

/* 0x10014d90: remove the threads that stopped */
void ibdl_Reap(void)
{
    IBNode<IBTHREAD> *t = g_Threads.m_head;
    while (t)
    {
        if (WaitForSingleObject(t->data.thread, 0) == WAIT_OBJECT_0)
        {
            CloseHandle(t->data.thread);
            if (t == g_Threads.m_head)
            {
                g_Threads.m_head = g_Threads.m_head->next;
                if (!g_Threads.m_head)
                    g_Threads.m_tail = 0;
            }
            else if (t == g_Threads.m_tail)
            {
                g_Threads.m_tail = g_Threads.m_tail->prev;
                if (!g_Threads.m_tail)
                    g_Threads.m_head = 0;
            }
            IBNode<IBTHREAD> *next = t->next;
            if (next)
                next->prev = t->prev;
            if (t->prev)
                t->prev->next = t->next;
            delete t;
            t = next;
        }
        else
            t = t->next;
    }
}

/* 0x10014e30: stop the requests and free the cookies */
void ibcache_Shutdown(void)
{
    ibdl_StopAll();
    for (unsigned b = 0; b < 255; b++)
    {
        IBCOOKIEHOST *n = g_Cookies[b];
        while (n)
        {
            for (unsigned i = 0; i < n->count; i++)
            {
                if (n->list[i].name)
                {
                    delete n->list[i].name;
                    n->list[i].name = 0;
                }
                if (n->list[i].value)
                {
                    delete n->list[i].value;
                    n->list[i].value = 0;
                }
                if (n->list[i].path)
                {
                    delete n->list[i].path;
                    n->list[i].path = 0;
                }
                if (n->list[i].domain)
                {
                    delete n->list[i].domain;
                    n->list[i].domain = 0;
                }
                if (n->list[i].expires)
                {
                    delete n->list[i].expires;
                    n->list[i].expires = 0;
                }
            }
            if (n->list)
            {
                delete n->list;
                n->list = 0;
            }
            IBCOOKIEHOST *d = n;
            n = n->next;
            if (d)
                delete d;
        }
    }
}

/* 0x10014f40: sort the cache by age, delete the old files until the
 * cache is 1 MB or less, and write mru.txt */
void ibcache_Flush(void)
{
    WIN32_FIND_DATAA fd;
    int total;

    ibdl_StopAll();
    total = 0;
    HANDLE h = FindFirstFileA("cache\\*", &fd);
    if (h != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                && (fd.nFileSizeLow > 0 || fd.nFileSizeHigh > 0))
                total += fd.nFileSizeLow;
        } while (FindNextFileA(h, &fd));
    }
    FindClose(h);

    /* move each file behind the files that are newer */
    IBNode<IBCACHE> *n = g_Cache.m_head;
    while (n)
    {
        IBNode<IBCACHE> *next = n->next;
        while (n->prev && n->prev->data.age < n->data.age)
        {
            IBNode<IBCACHE> *pp = n->prev->prev;
            IBNode<IBCACHE> *nx = n->next;
            if (!pp)
            {
                if (g_Cache.m_head == g_Cache.m_tail)
                    g_Cache.m_tail = n;
                g_Cache.m_head = n;
            }
            n->prev->next = nx;
            IBNode<IBCACHE> *p = n->prev;
            n->prev = pp;
            n->next = p;
            p->prev = n;
        }
        n = next;
    }

    for (n = g_Cache.m_head; n && total > 0x100000; n = n->next)
    {
        FILE *f = fopen(n->data.name, "rb");
        if (f)
        {
            total -= _filelength(_fileno(f));
            fclose(f);
            DeleteFileA(n->data.name);
        }
    }

    FILE *mru = fopen("cache\\mru.txt", "w");
    if (mru)
    {
        for (n = g_Cache.m_head; n; n = n->next)
        {
            FILE *f = fopen(n->data.name, "rb");
            if (f)
            {
                fclose(f);
                fprintf(mru, "%s %d\n", n->data.name, n->data.age);
            }
        }
        fclose(mru);
    }
    for (n = g_Cache.m_head; n; n = n->next)
    {
        if (n->data.name)
        {
            delete n->data.name;
            n->data.name = 0;
        }
        CloseHandle(n->data.done);
        n->data.done = 0;
    }
    g_Cache.Clear();
    CloseHandle(s_CacheLock);
}

/* 0x10015130: get a page from the cache, or download it into the cache */
long ibcache_Get(const char *base, const char *url, char **data, unsigned *len)
{
    IBRESPONSE r;
    union
    {
        IBCACHE c;
        struct _stat st;
    } u;
    struct _utimbuf ut;
    IBNode<IBCACHE> *n;
    FILE *f;
    long hr;

    r.mtime = 0;
    r.cache = 0;
    r.data = 0;
    r.len = 0;
    *data = 0;
    r.status = 0;
    *len = 0;
    hr = 0;
    char *full = ib_ResolveUrl(base, url);
    char *file = ibcache_FileName(full);
    if (!ib_StrNICmp(full, "FILE", 4))
    {
        hr = ib_ReadFile(full + 7, data, len);
        goto out;
    }
    if (!ib_StrNICmp(full, "IBCMD", 5))
    {
        hr = ibcmd_GetData(full + 8, data, len);
        goto out;
    }
    WaitForSingleObject(s_CacheLock, INFINITE);
    for (n = g_Cache.m_head; n; n = n->next)
        if (!ib_StrCmp(file, n->data.name))
            break;
    if (n && !n->data.done && !n->data.busy)
    {
        n->data.done = CreateEventA(0, TRUE, FALSE, 0);
        f = fopen(file, "rb");
        if (!f)
        {
            if (n->data.name)
            {
                delete n->data.name;
                n->data.name = 0;
            }
            CloseHandle(n->data.done);
            n->data.done = 0;
            g_Cache.Remove(n);
            n = 0;
        }
        else
        {
            _fstat(f->_file, &u.st);
            n->data.mtime = u.st.st_mtime;
            fclose(f);
        }
    }
    if (!n)
    {
        u.c.name = new char[strlen(file) + 1];
        strcpy(u.c.name, file);
        u.c.done = CreateEventA(0, TRUE, FALSE, 0);
        u.c.age = 1;
        u.c.mtime = 0;
        u.c.busy = 1;
        n = g_Cache.Add(0, &u.c);
    }
    else if (n->data.busy)
    {
        /* an other thread downloads the page: wait for it */
        ReleaseMutex(s_CacheLock);
        WaitForSingleObject(n->data.done, INFINITE);
        if (g_Abort)
        {
            hr = 0x80004005;
            goto out;
        }
        WaitForSingleObject(s_CacheLock, INFINITE);
        f = fopen(file, "r+b");
        if (!f)
        {
            hr = 0x80004005;
            ReleaseMutex(s_CacheLock);
            goto out;
        }
        *len = _filelength(_fileno(f));
        *data = new char[*len + 1];
        if (!*data)
        {
            *len = 0;
            fclose(f);
            hr = E_OUTOFMEMORY;
        }
        else
        {
            fread(*data, 1, *len, f);
            (*data)[*len] = 0;
            if (n->data.age > 1)
                n->data.age--;
        }
        fclose(f);
        ReleaseMutex(s_CacheLock);
        goto out;
    }
    else
        n->data.busy = 1;
    ReleaseMutex(s_CacheLock);
    hr = g_Http.Get(full, n->data.mtime, &r);
    if (hr < 0)
    {
        if (r.data)
        {
            delete r.data;
            r.data = 0;
        }
        r.len = 0;
        hr = ib_ReadFile(n->data.name, data, len);
        goto check;
    }
    if (hr == 0x80bb0001)
    {
        r.status = 304;
        goto cached;
    }
    if (r.status == 304)
    {
cached:
        f = fopen(file, "r+b");
        if (!f)
        {
            hr = 0x80004005;
            goto failed;
        }
        *len = _filelength(_fileno(f));
        *data = new char[*len + 1];
        if (!*data)
        {
            *len = 0;
            fclose(f);
            hr = E_OUTOFMEMORY;
            fclose(f);
        }
        else
        {
            fread(*data, 1, *len, f);
            (*data)[*len] = 0;
            if (n->data.age > 1)
                n->data.age--;
            fclose(f);
        }
check:
        if (hr >= 0)
            goto done;
failed:
        WaitForSingleObject(s_CacheLock, INFINITE);
        ReleaseMutex(s_CacheLock);
        SetEvent(n->data.done);
        CloseHandle(n->data.done);
        n->data.busy = 0;
    }
    else
    {
        *data = r.data;
        *len = r.len;
        if (r.cache)
        {
            if (*data && r.len)
            {
                f = fopen(file, "wb");
                if (!f)
                    goto nofile;
                fwrite(*data, 1, *len, f);
                ut.modtime = r.mtime;
                ut.actime = r.mtime;
                _futime(f->_file, &ut);
                fclose(f);
            }
            goto check;
        }
        n->data.busy = 0;
nofile:
        hr = 1;
done:
        SetEvent(n->data.done);
        CloseHandle(n->data.done);
    }
    n->data.done = 0;
out:
    delete full;
    delete file;
    return hr;
}

/* 0x100156f0: the thread of an asynchronous request through the cache */
unsigned __stdcall ibcache_FetchProc(void *p)
{
    char *full = 0;
    char *data = 0;

    IBFETCH *f = (IBFETCH *)p;
    if (!ibrowse_IsAsleep())
    {
        long hr = ibcache_Get(f->base, f->url, &data, (unsigned *)&p);
        char *d;
        if (d = data, !ibrowse_IsAsleep())
        {
            full = ib_ResolveUrl(f->base, f->url);
            f->done(hr, full, f->ctx, d, (unsigned)p);
        }
        if (d)
            delete d;
        if (full)
            delete full;
    }
    if (f->base)
    {
        delete f->base;
        f->base = 0;
    }
    if (f->url)
    {
        delete f->url;
        f->url = 0;
    }
    delete f;
    return 0;
}

/* 0x100157b0: start an asynchronous request through the cache; done() gets
 * the answer */
long ibfetch_Get(const char *base, const char *url,
                 void (*done)(long, const char *, void *, char *, unsigned), void *ctx)
{
    IBTHREAD t;

    IBFETCH *f = new IBFETCH;
    if (!f)
        return E_OUTOFMEMORY;
    f->done = done;
    f->ctx = ctx;
    if (!url)
        f->url = 0;
    else
    {
        f->url = new char[strlen(url) + 1];
        strcpy(f->url, url);
    }
    if (!base)
        f->base = 0;
    else
    {
        f->base = new char[strlen(base) + 1];
        strcpy(f->base, base);
    }
    t.thread = (HANDLE)_beginthreadex(0, 0, ibcache_FetchProc, f, 0, &t.id);
    if (!t.thread)
        return E_FAIL;
    g_Threads.Add(0, &t);
    return 0;
}
