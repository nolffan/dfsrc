// items.cpp -- the files of the update: the list that the .inf gives, the
// test that a file is current, the install of the downloaded files, and the
// update of the resource file by PACK.EXE.
//
// One of the two C++ objects of Visual C++ .NET 2002 (cl 13.00) in the image.
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/utime.h>
#include "update.h"

Item *g_items;

// 0x405150
HANDLE OpenRead(char *name)
{
    return CreateFile(name, GENERIC_READ, 0, NULL, OPEN_EXISTING,
                      FILE_ATTRIBUTE_NORMAL, NULL);
}

// 0x405170
BOOL CloseFile(HANDLE h)
{
    return CloseHandle(h);
}

// 0x405180
DWORD ReadBytes(HANDLE h, void *buf, int n)
{
    ReadFile(h, buf, n, (DWORD *)&n, NULL);
    return n;
}

// 0x4051b0
int FileExists(char *name)
{
    return _access(name, 0) == 0;
}

// 0x4051d0: the time of the file, or 0
long FileTime(char *name)
{
    struct _stat st;

    st.st_mtime = 0;
    _stat(name, &st);
    return st.st_mtime;
}

// 0x405200: adds "name,time,size" to the end of the list
Item *Item_Add(char *line, int type)
{
    Item *it;
    Item *last;
    char *p;

    it = (Item *)malloc(sizeof(Item));
    if (!it)
        return NULL;
    memset(it, 0, sizeof(Item));
    it->type = type;
    p = strtok(line, ",");
    if (p) {
        sprintf(it->name, "%s", p);
        p = strtok(NULL, ",");
        if (p) {
            it->time = atoi(p);
            p = strtok(NULL, ",");
            if (p)
                it->size = atoi(p);
        }
    }
    last = g_items;
    if (!last) {
        g_items = it;
        return it;
    }
    while (last->next)
        last = last->next;
    last->next = it;
    return it;
}

// 0x4052d0
int Item_Init(void)
{
    g_items = NULL;
    return 1;
}

// 0x4052e0
void Item_FreeAll(void)
{
    Item *it;
    Item *next;

    for (it = g_items; it; it = next) {
        next = it->next;
        free(it);
    }
    g_items = NULL;
}

// 0x405320
int Item_Count(void)
{
    Item *it;
    int n;

    n = 0;
    for (it = g_items; it; it = it->next)
        n++;
    return n;
}

// 0x405340
int Item_CountType(int type)
{
    Item *it;
    int n;

    n = 0;
    for (it = g_items; it; it = it->next)
        if (it->type == type)
            n++;
    return n;
}

// 0x405370: removes it; gives the item after it
Item *Item_Remove(Item *it)
{
    Item *p;
    Item *prev;

    p = g_items;
    prev = p;
    if (!it || !p)
        return NULL;
    if (p == it) {
        prev = p->next;
        free(p);
        g_items = prev;
        return prev;
    }
    while (p) {
        if (p == it) {
            prev->next = p->next;
            free(p);
            return prev->next;
        }
        prev = p;
        p = p->next;
    }
    return NULL;
}

// 0x4053e0: removes the files that are current, and adds up the bytes
void Item_Check(void)
{
    Item *it;
    long t;

    it = g_items;
    if (!Item_Count())
        return;
    while (it) {
        t = FileTime(it->name);
        if (t && t == it->time) {
            if (it->type != ITEM_PACK) {
                it = Item_Remove(it);
                continue;
            }
            it->type = ITEM_PACKED;
        }
        if (it->type != ITEM_PACKED && it->type != ITEM_PRECHECK)
            g_upd.totalBytes += it->size;
        it = it->next;
    }
}

// 0x405460: marks the files that are in the LOCAL directory of the server
void Item_CheckList(void)
{
    Item *it;

    it = g_items;
    if (g_upd.local[0]) {
        Wiz_List(g_hwndMain, g_upd.local);
        for (; it; it = it->next)
            it->other = Ftp_InList(it->name) != 0;
        Wiz_List(g_hwndMain, g_upd.dir);
    }
}

// 0x4054c0: gets and installs the files of one type
void Item_Install(int type)
{
    struct _utimbuf ut;
    char msg[128];
    char tmp[128];
    Item *it;
    DWORD err;
    int bad;

    it = g_items;
    srand(time(NULL));
    for (; it; it = it->next) {
        if (g_upd.abort) {
            g_upd.failed = 1;
            return;
        }
        if (g_upd.cancel)
            return;
        if (it->type != type)
            continue;
        if (it->type == ITEM_REMOVE) {
            DeleteFile(it->name);
            continue;
        }
        g_upd.fileSize = it->size;
        g_upd.fileBytes = 0;
        bad = 0;
        if (!g_upd.localMode) {
            if (it->type == ITEM_PACKED) {
                it->type = ITEM_PACK;
                continue;
            }
            GetTempFileName(".", "CPY", rand(), tmp);
            while (FileExists(tmp))
                GetTempFileName(".", "CPY", rand(), tmp);
            if (it->other)
                Wiz_List(g_hwndMain, g_upd.local);
            if (!Wiz_GetFile(g_hwndMain, it->name, tmp, it->size, 0x800)) {
                if (it->type == ITEM_PRECHECK) {
                    bad = 1;
                    g_upd.abort = 1;
                }
                if (!g_upd.cancel) {
                    bad = 1;
                    g_upd.failed = 1;
                }
            }
            if (it->other)
                Wiz_List(g_hwndMain, g_upd.dir);
            if (g_upd.cancel)
                return;
            if (bad)
                goto next;
        }
        if (_stricmp(it->name, "UPDATE.EXE")) {
            if (!g_upd.localMode) {
                if (!DeleteFile(it->name) && (err = GetLastError()) != ERROR_FILE_NOT_FOUND) {
                    sprintf(msg, "%s (%s) (%lu)", "WARNING: Could not delete file.", it->name, err);
                    Wiz_Error(msg);
                    g_upd.failed = 0;
                }
                if (!MoveFile(tmp, it->name)) {
                    sprintf(msg, "%s (%s) (%lu)", "ERROR: Could not move file.", it->name,
                            GetLastError());
                    Wiz_Error(msg);
                }
                ut.actime = it->time;
                ut.modtime = it->time;
                _utime(it->name, &ut);
            }
            if (_stricmp(it->name, g_upd.wiz) == 0)
                g_upd.flags |= UPD_NEWWIZ;
        } else {
            if (!DeleteFile("update.new") && (err = GetLastError()) != ERROR_FILE_NOT_FOUND) {
                /* RETAIL BUG: the name goes to %lu, and err is not shown */
                sprintf(msg, "%s (Update.new) (%lu)", "WARNING: Could not delete file.",
                        it->name, err);
                Wiz_Error(msg);
                g_upd.failed = 0;
            }
            if (!MoveFile(tmp, "UPDATE.NEW")) {
                sprintf(msg, "%s (%lu)", "ERROR: Could not move file.", GetLastError());
                Wiz_Error(msg);
            }
            ut.actime = it->time;
            ut.modtime = it->time;
            _utime("update.new", &ut);
        }
        if (it->type == ITEM_EXEC)
            RunProcess(it->name, 0);
next:
        if (g_upd.drive) {
            g_upd.totalBytes -= it->size;
            UpdateProgress();
        }
        DeleteFile(tmp);
    }
}

// 0x405870: puts up to 8 files into the resource file (PACK.EXE /ENCODE)
void Pack_Run(Item **list, int n)
{
    int code;
    char tmp[128];
    char arg[256];
    char cmd[MAX_PATH * 9];
    int i;

    sprintf(cmd, "%s %s", g_upd.resexe, g_upd.dst);
    for (i = 0; i < n; i++) {
        if (list[i]) {
            sprintf(arg, " %s", list[i]->name);
            strcat(cmd, arg);
        }
    }
    strcat(cmd, " /ENCODE");
    GetTempFileName(".", "WIZ", rand(), tmp);
    while (FileExists(tmp))
        GetTempFileName(".", "WIZ", rand(), tmp);
    RunRedirected(cmd, 1, &code, tmp);
    DeleteFile(tmp);
    if (code == -1) {
        Wiz_Error("ERROR: Could not execute PACK.EXE.");
    } else if (code) {
        sprintf(arg, "%s %d. (%s)", "ERROR: PACK returned error code", code, cmd);
        Wiz_Error(arg);
    }
    for (i = 0; i < n; i++) {
        if (list[i]) {
            DeleteFile(list[i]->name);
            list[i] = NULL;
        }
    }
}

// 0x405a40: the files of the resource go in, then PACK.EXE /COMPACT
void Wiz_Pack(void)
{
    Item *it;
    int code;
    HWND hAnim;
    MSG m;
    Item *list[8];
    char tmp[128];
    char buf[256];
    char err[256];
    HWND h;
    int left;
    int n;

    left = Item_CountType(ITEM_PACK);
    h = GetDlgItem(g_upd.hwndDlg, 0x3fc);
    Animate_Close(h);
    InvalidateRect(g_upd.hwndDlg, NULL, TRUE);
    sprintf(buf, "%s %lu", szUpdatingRes, left);
    h = GetDlgItem(g_upd.hwndDlg, 0x3ed);
    SetWindowText(h, buf);
    hAnim = GetDlgItem(g_upd.hwndDlg, 0x3fa);
    if (Animate_Open(hAnim, MAKEINTRESOURCE(0x6b)))
        Animate_Play(hAnim, 0, -1, -1);
    SetProgress(g_upd.hwndDlg, 0x3f2, 100, 0x3f3);
    SetProgress(g_upd.hwndDlg, 0x3f4, 100, 0x3f5);
    g_upd.doneBytes = 0;
    g_upd.totalBytes = 0;
    g_upd.fileBytes = 0;
    g_upd.fileSize = 0;
    h = GetDlgItem(g_upd.hwndDlg, 0x3f6);
    sprintf(buf, "%s 0", szBytesFile);
    SetWindowText(h, buf);
    h = GetDlgItem(g_upd.hwndDlg, 0x3f8);
    sprintf(buf, "%s \t0 %s", szTimeLeft, szMinutes);
    SetWindowText(h, buf);
    h = GetDlgItem(g_upd.hwndDlg, 0x3f7);
    sprintf(buf, "%s \t\t0", szBytesTotal);
    SetWindowText(h, buf);

    if (g_upd.pack) {
        sprintf(buf, "%s %s /COMPACT", g_upd.resexe, g_upd.dst);
        GetTempFileName(".", "FPK", rand(), tmp);
        while (FileExists(tmp))
            GetTempFileName(".", "FPK", rand(), tmp);
        RunRedirected(buf, 1, &code, tmp);
        DeleteFile(tmp);
        if (code == -1) {
            Wiz_Error("ERROR: Could not execute PACK.EXE.");
        } else if (code) {
            sprintf(err, "%s %d. (%s)", "ERROR: PACK returned error code", code, buf);
            Wiz_Error(err);
        }
        goto done;
    }

    it = g_items;
    memset(list, 0, sizeof(list));
    n = 0;
    for (; it; it = it->next) {
        if (g_upd.cancel)
            return;
        while (PeekMessage(&m, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessage(&m);
        }
        if (it->type == ITEM_PACK) {
            sprintf(buf, "%s %lu", szUpdatingRes, left);
            h = GetDlgItem(g_upd.hwndDlg, 0x3ed);
    SetWindowText(h, buf);
            if (n != 8) {
                list[n++] = it;
                if (n != 8)
                    continue;
            }
            left -= 8;
            Pack_Run(list, n);
            n = 0;
        }
    }
    if (n) {
        Pack_Run(list, n);
        left -= n;
        sprintf(buf, "%s %lu", szUpdatingRes, left);
        h = GetDlgItem(g_upd.hwndDlg, 0x3ed);
    SetWindowText(h, buf);
    }

    if (g_upd.compress) {
        h = GetDlgItem(g_upd.hwndDlg, 0x3ed);
        SetWindowText(h, szOptimizing);
        while (PeekMessage(&m, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessage(&m);
        }
        sprintf(buf, "%s %s /COMPACT", g_upd.resexe, g_upd.dst);
        GetTempFileName(".", "CPT", rand(), tmp);
        while (FileExists(tmp))
            GetTempFileName(".", "CPT", rand(), tmp);
        RunRedirected(buf, 1, &code, tmp);
        DeleteFile(tmp);
        if (code == -1) {
            Wiz_Error("ERROR: Could not execute PACK.EXE.");
        } else if (code) {
            sprintf(err, "%s %d. (%s)", "ERROR: PACK returned error code", code, buf);
            Wiz_Error(err);
        }
    }
done:
    Animate_Close(hAnim);
    InvalidateRect(hAnim, NULL, TRUE);
}
