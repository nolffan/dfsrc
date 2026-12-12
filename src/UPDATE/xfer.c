/*
 * xfer.c -- the steps of one transfer: the FTP client (novaftp.c), or the
 * copy from a local drive (/LOCAL), then the LZ expansion of the file.
 * It also has the state of the wizard that the other files share.
 *
 * One of the three C objects of Visual C++ 6.0 (cl 12.00.8168).
 */
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <io.h>
#include <lzexpand.h>
#include <winsock.h>
#include "update.h"

struct UpdState g_upd;
HWND g_hwndApp;
HWND g_hwndMain;
char g_msg[256];
int g_done;
int g_state;
char g_localPath[128];

/* 0x404af0 */
int Wiz_FtpInit(HWND hwnd)
{
    if (!g_upd.drive && Ftp_Init(hwnd, g_upd.log)) {
        if (!g_upd.cancel)
            Wiz_Error(Ftp_GetError());
        return 0;
    }
    return 1;
}

/* 0x404b30 */
void Wiz_FtpShutdown(void)
{
    if (!g_upd.drive)
        Ftp_Shutdown();
}

/* 0x404b40 */
int Wiz_Connect(HWND hwnd, char *host, int unused, char *user, char *pass)
{
    if (!g_upd.drive && Ftp_Connect(hwnd, host, unused, user, pass)) {
        if (!g_upd.cancel)
            Wiz_Error(Ftp_GetError());
        return 0;
    }
    return 1;
}

/* 0x404b90 */
int Wiz_FtpClose(void)
{
    if (!g_upd.drive && Ftp_Close())
        return 0;
    return 1;
}

/* 0x404bb0: runs one message while a transfer goes on */
int Wiz_PumpProgress(void)
{
    MSG m;

    if (!g_done && !g_upd.cancel) {
        UpdateProgress();
        if (PeekMessage(&m, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessage(&m);
        }
        Sleep(0);
        return 1;
    }
    return 0;
}

/* 0x404c10: gets one file and expands it (LZ) into local */
long Wiz_GetFile(HWND hwnd, char *remote, char *local, long size, int unused)
{
    struct _stat st;
    char tmp[128];
    char msg[128];
    OFSTRUCT of;
    char buf[2048];
    INT dst;
    INT src;
    LONG r;

    st.st_size = 0;
    g_upd.fileBytes = 0;
    if (!g_upd.drive) {
        g_done = 0;
        g_state = 0;
        r = Ftp_Get(hwnd, remote, local, size, unused);
        if (r) {
            if (r & 0x80000000)
                g_upd.abort = 1;
            if (!g_upd.cancel)
                Wiz_Error(Ftp_GetError());
            return 0;
        }
        while (Wiz_PumpProgress())
            ;
        if (g_done && g_state == 2 && !g_upd.cancel)
            Wiz_Error(Ftp_GetError());
        if (g_upd.cancel || g_state == 2) {
            DeleteFile(local);
            return 0;
        }
        SetProgress(g_upd.hwndDlg, 0x3f2, 100, 0x3f3);
        sprintf(buf, "%s 0", szBytesFile);
        SetItemText(g_upd.hwndDlg, 0x3f6, buf);
        UpdateProgress();
        if (_stat(local, &st) == -1) {
            sprintf(buf, "%s", "ERROR: File (%s) could not be found or opened.");
            sprintf(msg, buf, remote);
            Wiz_Error(msg);
            return 0;
        }
    } else {
        sprintf(buf, "%s\\%s", g_localPath, remote);
        if (!CopyFile(buf, local, FALSE)) {
            sprintf(buf, "%s (%d)", "ERROR: File (%s) could not be found or opened.",
                    GetLastError());
            sprintf(msg, buf, remote);
            Wiz_Error(msg);
            return 0;
        }
        if (_stat(local, &st) == -1) {
            sprintf(buf, "%s (%d)", "ERROR: File (%s) could not be found or opened.",
                    GetLastError());
            sprintf(msg, buf, remote);
            Wiz_Error(msg);
            return 0;
        }
    }
    GetTempFileName(".", "TMP", rand(), tmp);
    dst = LZOpenFile(tmp, &of, OF_CREATE | OF_READWRITE);
    src = LZOpenFile(local, &of, OF_READWRITE);
    if (src < 0 || dst < 0) {
        sprintf(buf, "%s - %s [%s][%s](%d)", "ERROR: An error during LZ file open.",
                remote, local, tmp, src < 0 ? src : dst);
        Wiz_Error(buf);
        LZClose(src);
        LZClose(dst);
        DeleteFile(tmp);
        return 0;
    }
    r = LZCopy(src, dst);
    if (r < 0) {
        sprintf(buf, "%s - %s [%s][%s](%d:%d)",
                "ERROR: An error during file decompression.",
                remote, local, tmp, dst, r);
        Wiz_Error(buf);
        LZClose(src);
        LZClose(dst);
        DeleteFile(tmp);
        return 0;
    }
    LZClose(src);
    LZClose(dst);
    CopyFile(tmp, local, FALSE);
    DeleteFile(tmp);
    g_upd.doneBytes += g_upd.fileBytes;
    g_upd.fileBytes = 0;
    return st.st_size;
}

/* 0x405020: runs one message while a list goes on */
int Wiz_Pump(void)
{
    MSG m;

    if (!g_done && !g_upd.cancel) {
        if (PeekMessage(&m, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessage(&m);
        }
        Sleep(0);
        return 1;
    }
    return 0;
}

/* 0x405080: lists the directory dir of the server, or sets the local one */
int Wiz_List(HWND hwnd, char *dir)
{
    char *p;

    memset(g_localPath, 0, sizeof(g_localPath));
    if (!g_upd.drive) {
        g_done = 0;
        if (Ftp_List(hwnd, dir)) {
            if (!g_upd.cancel)
                Wiz_Error(Ftp_GetError());
            return 0;
        }
        while (Wiz_Pump())
            ;
        if (g_upd.cancel)
            return 0;
        if (g_done && g_state == 2) {
            Wiz_Error(Ftp_GetError());
            return 0;
        }
        return 1;
    }
    while (1) {
        p = strstr(dir, "/");
        if (!p)
            break;
        *p = '\\';
    }
    sprintf(g_localPath, "%c:\\%s", g_upd.drive, dir);
    return 1;
}

/* The file helpers of the update. VC6 compiles them as retail does
 * (ReadBytes computes &n before it pushes NULL; VC7 does not), and they
 * are before the first function of items.cpp. */

/* 0x405150 */
HANDLE OpenRead(char *name)
{
    return CreateFile(name, GENERIC_READ, 0, NULL, OPEN_EXISTING,
                      FILE_ATTRIBUTE_NORMAL, NULL);
}

/* 0x405170 */
BOOL CloseFile(HANDLE h)
{
    return CloseHandle(h);
}

/* 0x405180 */
DWORD ReadBytes(HANDLE h, void *buf, int n)
{
    ReadFile(h, buf, n, (DWORD *)&n, NULL);
    return n;
}

/* 0x4051b0 */
int FileExists(char *name)
{
    return _access(name, 0) == 0;
}

/* 0x4051d0: the time of the file, or 0 */
long FileTime(char *name)
{
    struct _stat st;

    st.st_mtime = 0;
    _stat(name, &st);
    return st.st_mtime;
}
