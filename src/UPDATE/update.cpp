// update.cpp -- the main window of UPDATE.EXE and the steps of the update:
// the command line, the configuration (UPDATE.WIZ, update.inf and the file
// list from the server), the progress display and the end of the update.
//
// One of the two C++ objects of Visual C++ .NET 2002 (cl 13.00) in the image.
// The texts of the wizard are arrays in .data; the C files use them too.
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <sys/types.h>
#include <sys/timeb.h>
#include "update.h"

char szAttemptsClose[] =
    "Attempts to close down %s have failed. Please close down %s.";
char szWillClose[] = "This process will attempt to close %s if open.";
char szTerritory[] = "Territory";
char szHour[] = "hour";
char szHours[] = "hours";
char szLessMinute[] = "less than 1 minute.";
char szDlTime288[] = "Est. download time at 28.8K: ";
char szDlTimeIsdn[] = "Est. download time on ISDN: ";
char szDefProduct[] = "your NovaLogic product";
char szWizFile[] = "UPDATE.WIZ";
char szClassName[] = "UpdateWizard";
char szWelcome[] =
    "Welcome to NovaLogic's product Update Wizard.  This process will connect "
    "to NovaLogic's update servers and download updated or new files associated "
    "with this product.";
char szClickNext[] = "Click on the Next button to proceed.";
char szBytesToGet[] = "%lu bytes will be downloaded.";
char szForcePack[] = "Resource optimization will be forced.";
char szContacting[] = "Contacting NovaLogic Update Servers";
char szDownloading[] = "Downloading new files.";
char szCleaningUp[] = "Cleaning up";
char szErrorOccured[] = "Error occured.";
char szCancelQ[] = "Are you sure you want to cancel?";
char szCancelQLong[] =
    "Are you sure you want to cancel?  Doing so will leave this update "
    "incomplete and may result in product instability.  If this occurs, "
    "you will need to re-install the product.";
char szComplete[] = "Update Complete!  Click Finish.";
char szBytesTotal[] = "Bytes total remaining:";
char szBytesFile[] = "Bytes remaining on this file:";
char szTimeLeft[] = "Estimated time left:";
char szTimeElapsed[] = "Time Elapsed:";
char szPctFile[] = "% of current file downloaded";
char szPctAll[] = "% of all files downloaded";
char szRate[] = "Transfer rate:";
char szUpdatingRes[] = "Updating resource.  Files remaining: ";
char szOptimizing[] =
    "Optimizing resource. This can take several minutes. Please wait.";
char szSeconds[] = "second(s)";
char szMinutes[] = "minute(s)";
char szNoUpdate[] = "No update needed.";
char szPlaceUpdate[] =
    "Please place 'Update.exe' into the %s directory (%s) and re-run 'Update.exe'.\t";
char szContactFor[] = "Contacting server for %s update.\n\nPlease wait.";
char szContactServer[] = "Contacting update server.\nPlease wait.";
char szGettingInfo[] = "Getting update information.\nPlease wait.";
char szBytesRead[] = "bytes read";
char szLicense1[] =
    "NovaLogic's Limited Warranty and License Provisions\r\n"
    "IMPORTANT: By retaining or installing this software, you agree to "
    "the following terms and conditions.  If you do not wish to be bound, "
    "promptly cancel this installation process and delete the installation "
    "files.\r\n"
    "\r\n"
    "Disclaimer of Warranty on Product\r\n"
    "YOU EXPRESSLY ACKNOWLEDGE AND AGREE THAT USE OF THIS PRODUCT IS AT "
    "YOUR SOLE RISK.  THIS PRODUCT AND RELATED DOCUMENTATION ARE PROVIDED "
    "\"AS IS\" AND WITHOUT WARRANTY OF ANY KIND AND NOVALOGIC EXPRESSLY "
    "DISCLAIMS ALL WARRANTIES, EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED "
    "TO, THE IMPLIED WARRANTIES OF MERCHANT ABILITY AND FITNESS FOR A PARTICULAR "
    "PURPOSE.  UNAUTHORIZED REPRESENTATIONS: NOVALOGIC WARRANTS ONLY THAT "
    "THE PROGRAM WILL PERFORM AS DESCRIBED IN THE USER DOCUMENTATION.  "
    "NO ADVERTISING, DESCRIPTION OR REPRESENTATION, WHETHER MADE BY A NOVALOGIC "
    "DEALER, DISTRIBUTOR, AGENT OR EMPLOYEE, SHALL BE BINDING UPON NOVALOGIC "
    "OR SHALL CHANGE THE TERMS OF THIS DISCLAIMER OR THE LIMITED WARRANTY "
    "ON MEDIA SET FORTH ABOVE.  NOVALOGIC DOES NOT WARRANT THAT THE FUNCTIONS "
    "CONTAINED IN THE NOVALOGIC PRODUCT WILL MEET YOUR REQUIREMENTS, OR "
    "THAT THE OPERATION OF THE NOVALOGIC PRODUCT WILL BE UNINTERRUPTED "
    "OR ERROR-FREE, OR THAT DEFECTS IN THE PRODUCT WILL BE CORRECTED.  "
    "FURTHERMORE NOVALOGIC DOES NOT WARRANT OR MAKE ANY REPRESENTATIONS "
    "REGARDING THE USE OR THE RESULTS OF THE USE OF THE PRODUCT OR RELATED "
    "DOCUMENTATION IN TERMS OF THEIR CORRECTNESS, ACCURACY, RELIABILITY, "
    "OR OTHERWISE.  NO ORAL OR WRITTEN INFORMATION OR ADVICE GIVEN BY NOVALOGIC "
    "OR NOVALOGIC'S AUTHORIZED REPRESENTATIVE SHALL CREATE A WARRANTY OR "
    "IN ANY WAYINCREASE THE SCOPE OF THIS WARRANTY, SHOULD THE PRODUCT "
    "PROVE DEFECTIVE, YOU (AND NOT NOVALOGIC) ASSUME THE ENTIRE COST OF "
    "ALL NECESSARY SERVICING, REPAIR OR CORRECTION, SOME JURISDICTIONS "
    "DO NOT ALLOW THE EXCLUSION OF IMPLIED WARRANTIES, SO THE ABOVE EXCLUSION "
    "MAY NOT APPLY TO YOU.\r\n"
    "\r\n";
char szLicense2[] =
    "NO CONSEQUENTIAL DAMAGES: NOVALOGIC SHALL NOT BE LIABLE FOR SPECIAL, "
    "INCIDENTAL, CONSEQUENTIAL OR OTHER DAMAGES, EVEN IF NOVALOGIC IS ADVISED "
    "OF OR AWARE OF THE POSSIBILITY OF SUCH DAMAGES.  THIS MEANS THAT NOVALOGIC "
    "SHALL NOT BE RESPONSIBLE OR LIABLE FOR LOST PROFITS OR REVENUES, OR "
    "FOR DAMAGES OR COSTS INCURRED AS A RESULT OF LOSS OF TIME, DATA OR "
    "USE OF THE SOFTWARE, OR FROM ANY OTHER CAUSE EXCEPT THE ACTUAL COST "
    "OF THE PRODUCT.  IN NO EVENT SHALL NOVALOGIC'S LIABILITY EXCEED THE "
    "PURCHASE PRICE OF THIS PRODUCT.  SOME STATES DO NOT ALLOW THE EXCLUSION "
    "OR LIMITATION OF INCIDENTAL OR CONSEQUENTIAL DAMAGES, SO THE ABOVE "
    "LIMITATION OR EXCLUSION MAY NOT APPLY TO YOU.\r\n"
    "\r\n"
    "License\r\n"
    "NovaLogic grants you a nonexclusive, nontransferable license as follows. "
    " You are entitled to use this product for your own use, but may not "
    "make (except for backup), sell or transfer reproductions of the software "
    "or manual to other parties in any way, nor rent, lease, or preview "
    "the product to others without the prior written permission of NovaLogic. "
    " You may use one copy of the product on a single terminal connected "
    "to one particular computer.  You may not reverse engineer or disassemble "
    "the product.\r\n"
    "\r\n"
    "For technical support, on this or any other NovaLogic product, please "
    "call 818/878-0325 or E-mail us at: support@novalogic.com.";
char szNewWizard[] =
    "A new version of the Update Wizard has been downloaded.  The new Update "
    "Wizard will now run.";
char szCompressQ[] = "Compress resource?\n(takes longer)";
char szYes[] = "Yes";
char szNo[] = "No";
char szTitle[] = "NovaLogic Update Wizard v1.0.11d";

int g_showProgress;
int g_newWizard;
char g_cmdLine[512];
int g_appMinimized;
int g_exitCode;
int g_started;
HINSTANCE g_hInst;

static int g_quit;              // WM_MAIN_CLOSE ends the message loop

// 0x405fb0: deletes the files (not the directories) that match pattern
void DeleteFiles(char *pattern)
{
    WIN32_FIND_DATA fd;
    HANDLE h;

    h = FindFirstFile(pattern, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
                ((fd.dwFileAttributes & FILE_ATTRIBUTE_NORMAL) ||
                 (fd.dwFileAttributes & FILE_ATTRIBUTE_TEMPORARY)))
                DeleteFile(fd.cFileName);
        } while (FindNextFile(h, &fd));
    }
    FindClose(h);
}

// 0x406020
void CenterWindow(HWND hwnd)
{
    RECT rw;
    RECT rd;
    int w;
    int h;

    GetWindowRect(GetDesktopWindow(), &rd);
    GetWindowRect(hwnd, &rw);
    h = rw.bottom - rw.top;
    w = rw.right - rw.left;
    MoveWindow(hwnd, ((rd.right - rd.left) >> 1) - (w >> 1),
               ((rd.bottom - rd.top) >> 1) - (h >> 1), w, h, TRUE);
    SetForegroundWindow(hwnd);
}

// 0x4060a0
void Wiz_Error(char *text)
{
    if (text)
        MessageBox(NULL, text, szTitle, MB_TOPMOST);
    g_upd.failed = 1;
}

// 0x4060d0: the switches of the command line
void ParseArgs(void)
{
    g_upd.log = 1;
    if (strstr(_strupr(g_cmdLine), "/FORCE"))
        g_upd.force = 1;
    if (strstr(_strupr(g_cmdLine), "/CHECK"))
        g_upd.check = 1;
    if (strstr(_strupr(g_cmdLine), "/RUN"))
        g_upd.run = 1;
    if (strstr(_strupr(g_cmdLine), "/LOG"))
        g_upd.log = 1;
    if (strstr(_strupr(g_cmdLine), "/LOCAL"))
        g_upd.localMode = 1;
    if (strstr(_strupr(g_cmdLine), "/PACK")) {
        g_upd.compress = 1;
        g_upd.pack = 1;
    }
    if (strstr(_strupr(g_cmdLine), "/LINK"))
        g_upd.flags |= UPD_LINK;
    if (strstr(_strupr(g_cmdLine), "/NOP1"))
        g_upd.flags |= UPD_NOP1;
    if (strstr(_strupr(g_cmdLine), "/WIZ")) {
        g_upd.flags |= UPD_WIZ;
        sprintf(g_upd.wizArg, g_cmdLine);
    }
    if (strstr(_strupr(g_cmdLine), "/NOEXEC"))
        g_upd.flags |= UPD_NOEXEC;
    if (strstr(_strupr(g_cmdLine), "/NOREV"))
        g_upd.flags |= UPD_NOREV;
}

// 0x4062a0
int Wiz_Cleanup(void)
{
    PostMessage(g_upd.hwndDlg, WM_WIZ_DONE, 0, 0);
    return 1;
}

// 0x4062c0: writes the .inf: the time of the next check
void WriteDat(DWORD dat)
{
    char buf[128];
    DWORD n;
    HANDLE h;

    h = CreateFile(g_upd.infFile, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                   FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return;
    memset(buf, 0, sizeof(buf));
    sprintf(buf, "[UPDATE]%c%cDAT=%lu%c%c", '\r', '\n', dat, '\r', '\n');
    WriteFile(h, buf, strlen(buf), &n, NULL);
    CloseHandle(h);
}

// 0x406350: cc.bin: the territory ("US") and the mark that it replaces ("QQ")
void ReadCC(void)
{
    HANDLE h;

    h = OpenRead("cc.bin");
    sprintf(g_upd.terr, "US");
    sprintf(g_upd.qq, "QQ");
    if (h != INVALID_HANDLE_VALUE) {
        ReadBytes(h, g_upd.terr, 2);
        ReadBytes(h, g_upd.qq, 2);
        CloseFile(h);
    }
}

// 0x4063b0: puts the territory in place of the mark in s
void ReplaceTerr(char *s)
{
    char mark[4];
    char *p;

    sprintf(mark, g_upd.qq);
    _strlwr(mark);
    p = strstr(s, mark);
    if (!p) {
        _strupr(mark);
        p = strstr(s, mark);
        if (!p)
            return;
        p[0] = toupper(g_upd.terr[0]);
        p[1] = toupper(g_upd.terr[1]);
    } else {
        p[0] = tolower(g_upd.terr[0]);
        p[1] = tolower(g_upd.terr[1]);
    }
}

// 0x406450: reads UPDATE.WIZ and the .inf; connects when a check is due
int ReadConfig(void)
{
    int prd;
    DWORD dat;
    struct _timeb tb;
    char path[128];
    char buf[128];
    char *p;
    HWND h;

    ReadCC();
    prd = 0;
    if (g_upd.flags & UPD_WIZ) {
        p = strstr(g_upd.wizArg, ":");
        if (!p)
            sprintf(path, szWizFile);
        else
            sprintf(path, p + 1);
    } else {
        sprintf(path, szWizFile);
    }
    if (strstr(path, g_upd.qq))
        ReplaceTerr(path);
    if (Ini_Open(path)) {
        Ini_GetKey("HEADER", "CMD", g_upd.cmd, 128, NULL);
        Ini_GetKey("HEADER", "URL", g_upd.url, 128, NULL);
        Ini_GetKey("HEADER", "DLG", g_upd.dlg, 128, NULL);
        Ini_GetKey("HEADER", "PRD", NULL, 0, &prd);
        Ini_GetKey("HEADER", "DRIVE", &g_upd.drive, 1, NULL);
        Ini_GetKey("HEADER", "DIR", g_upd.dir, 128, NULL);
        Ini_GetKey("HEADER", "LOCAL", g_upd.local, 128, NULL);
        Ini_GetKey("HEADER", "TERRITORY", g_upd.territory, 128, NULL);
        ReplaceTerr(g_upd.cmd);
        ReplaceTerr(g_upd.url);
        ReplaceTerr(g_upd.dlg);
        ReplaceTerr(g_upd.dir);
        ReplaceTerr(g_upd.local);
        ReplaceTerr(g_upd.territory);
        Ini_Close();
        if (!prd)
            prd = 7;
        _ftime(&tb);
        dat = (DWORD)-1;
        if (g_upd.flags & UPD_WIZ) {
            sprintf(g_msg, g_upd.wizArg);
            p = strstr(g_msg, ":");
            if (p) {
                sprintf(buf, p + 1);
                sprintf(g_msg, buf);
                p = strtok(g_msg, ".");
                if (p)
                    sprintf(g_upd.infFile, "%s.inf", p);
            }
        }
        if (Ini_Open(g_upd.infFile))
            Ini_GetKey("UPDATE", "DAT", NULL, 0, (int *)&dat);
        if (dat == (DWORD)-1) {
            if (!DialogBoxParam(g_hInst, "LICENSE", g_hwndMain, LicenseDlgProc, 0)) {
                g_upd.declined = 1;
                return 0;
            }
            g_upd.dat = prd * 86400 + tb.time;
            g_upd.force = 1;
        } else {
            g_upd.dat = dat;
        }
        if (g_upd.localMode) {
            g_upd.dat = prd * 86400 + tb.time;
            return 1;
        }
        if ((DWORD)tb.time > dat)
            g_upd.force = 1;
        if ((DWORD)tb.time < dat && !g_upd.check && !g_upd.force && !g_upd.pack)
            return 0;
        g_upd.hwndDlg = CreateDialogParam(g_hInst, MAKEINTRESOURCE(0x6e), g_hwndMain,
                                          ContactDlgProc, 0);
        if (!Wiz_Connect(g_hwndMain, g_upd.url, -1, NULL, NULL) || g_upd.cancel)
            return 0;
        PostMessage(g_upd.hwndDlg, WM_DLG_ANIM, 0, 0);
        if (!Wiz_List(g_hwndMain, g_upd.dir) || g_upd.cancel)
            return 0;
        h = GetDlgItem(g_upd.hwndDlg, 0x3fc);
        SetWindowText(h, szGettingInfo);
        if (g_upd.hwndDlg == (HWND)-1 || g_upd.cancel)
            return 0;
        g_upd.dat = prd * 86400 + tb.time;
        return 1;
    }
    Wiz_Error("Configuration file not found.  Aborting.");
    return 0;
}

// 0x406880: gets the file list (CMD) from the server and reads it
int ReadUpdateInfo(char *terr)
{
    int len;
    char buf[520];
    Item *it;
    int listed;

    listed = 0;
    if (terr && *terr) {
        if (g_upd.drive)
            sprintf(buf, "%s%s", g_upd.dir, terr);
        else
            sprintf(buf, "%s//%s", g_upd.dir, terr);
        *terr = 0;
        listed = 1;
        if (!Wiz_List(g_hwndMain, buf))
            return 0;
    }
    if (!g_upd.localMode) {
        if (Ftp_InList("no_access")) {
            Wiz_Error("The update files for this product are currently unavailable.  Please try again later.");
            return 0;
        }
        if (!Wiz_GetFile(g_hwndMain, g_upd.cmd, g_upd.cmd, 0x2000, 0x800))
            return 0;
    }
    if (!Ini_Open(g_upd.cmd)) {
        Wiz_Error("Configuration file not found.  Aborting.");
        return 0;
    }
    Ini_GetKey("HEADER", "EXE", g_upd.exe, 128, NULL);
    Ini_GetKey("HEADER", "DST", g_upd.dst, 128, NULL);
    Ini_GetKey("HEADER", "PRODUCT", g_upd.product, 128, NULL);
    if ((len = strlen(g_upd.dst)) != 0 && GetFileAttributes(g_upd.dst) == (DWORD)-1) {
        Wiz_Error("ERROR: Resource file could not be found or opened.");
        return 0;
    }
    if ((len = strlen(g_upd.product)) == 0)
        sprintf(g_upd.product, szDefProduct);
    Item_FreeAll();
    if (!listed) {
        if (Ini_GetKey("PRECHECK", "REVEXE", buf, 128, NULL)) {
            it = Item_Add(buf, ITEM_PRECHECK);
            if (!it)
                goto nomem;
            sprintf(g_upd.revexe, "%s", it);
        }
        Ini_GetKey("PRECHECK", "UPD", buf, 128, NULL);
        if (!Item_Add(buf, ITEM_PRECHECK))
            goto nomem;
        Ini_GetKey("PRECHECK", "RESEXE", buf, 128, NULL);
        it = Item_Add(buf, ITEM_PRECHECK);
        if (!it)
            goto nomem;
        sprintf(g_upd.resexe, "%s", it);
    }
    Ini_GetKey("PRECHECK", "SRC", buf, 128, NULL);
    it = Item_Add(buf, ITEM_PRECHECK);
    if (!it)
        goto nomem;
    sprintf(g_upd.src, "%s", it);
    if (Ini_GetKey("PRECHECK", "CCBIN", buf, 128, NULL)) {
        it = Item_Add(buf, ITEM_PRECHECK);
        if (!it)
            goto nomem;
        sprintf(g_upd.ccbin, "%s", it);
    }
    if (Ini_GetKey("PRECHECK", "WIZ", buf, 128, NULL)) {
        it = Item_Add(buf, ITEM_PRECHECK);
        if (!it)
            goto nomem;
        sprintf(g_upd.wiz, "%s", it);
    }
    Item_Check();
    Item_Install(ITEM_PRECHECK);
    if (g_upd.cancel || g_upd.failed || g_upd.abort)
        return 0;
    if (Ini_FindSection("EXECUTE") && Ini_GetNextKey("EXE", buf, 128, NULL)) {
        do {
            if (!Item_Add(buf, ITEM_EXEC))
                goto nomem2;
        } while (Ini_GetNextKey("EXE", buf, 128, NULL));
    }
    if (Ini_FindSection("COPY") && Ini_GetNextKey("COPY", buf, 128, NULL)) {
        do {
            if (!Item_Add(buf, ITEM_COPY))
                goto nomem2;
        } while (Ini_GetNextKey("COPY", buf, 128, NULL));
    }
    if (Ini_FindSection("REMOVE") && Ini_GetNextKey("REMOVE", buf, 128, NULL)) {
        do {
            if (!Item_Add(buf, ITEM_REMOVE))
                goto nomem2;
        } while (Ini_GetNextKey("REMOVE", buf, 128, NULL));
    }
    Ini_Close();
    sprintf(buf, "%s %s %s /WORK", g_upd.resexe, g_upd.dst, g_upd.src);
    RunRedirected(buf, 1, NULL, "!tmpexec.$$$");
    DeleteFile("!tmpexec.$$$");
    if (Ini_Open("update.lst")) {
        if (Ini_FindSection("ADD") && Ini_GetNextKey("FILE", buf, 128, NULL)) {
            do {
                if (!Item_Add(buf, ITEM_PACK))
                    goto nomem2;
            } while (Ini_GetNextKey("FILE", buf, 128, NULL));
        }
        Ini_Close();
    }
    g_upd.totalBytes = 0;
    g_upd.fileSize = 0;
    g_upd.prevBytes = 0;
    g_upd.fileBytes = 0;
    g_upd.newBytes = 0;
    g_upd.bytesRead = 0;
    Item_Check();
    Item_CheckList();
    return 1;

nomem:
    Wiz_Error("ERROR: Could not allocate memory for ADDLINK.");
    return 0;
nomem2:
    Wiz_Error("ERROR: Could not allocate memory for ADDLINK.");
    Ini_Close();
    return 0;
}

// 0x406e50
int Wiz_Start(HWND hwnd)
{
    g_upd.hwndDlg = hwnd;
    g_upd.doneBytes = 0;
    g_upd.fileBytes = 0;
    g_upd.cancel = 0;
    g_upd.lastTime = 0;
    g_upd.failed = 0;
    return 1;
}

// 0x406e80: sets a progress bar, and its "n%" text
void SetProgress(HWND hwnd, int id, int pos, int idText)
{
    char buf[8];
    HWND h;

    h = GetDlgItem(hwnd, id);
    SendMessage(h, PBM_SETPOS, pos, 0);
    if (idText) {
        h = GetDlgItem(hwnd, idText);
        sprintf(buf, "%d%%", pos);
        SetWindowText(h, buf);
    }
}

// 0x406ee0
void SetItemText(HWND hwnd, int id, char *text)
{
    HWND h;

    h = GetDlgItem(hwnd, id);
    if (h)
        SetWindowText(h, text);
}

// 0x406f10: the progress page: bars, bytes, rate and times (once a second)
void UpdateProgress(void)
{
    static DWORD s_got;         // the bytes received
    static DWORD s_last;        // s_got at the last update
    static float s_rate;        // the mean bytes per second
    static float s_sum;         // the sum of the rates
    static DWORD s_secs;        // the seconds counted
    DWORD dt;
    DWORD now;
    char buf[128];
    HWND h;
    DWORD n;

    n = g_upd.newBytes;
    g_upd.bytesRead += n;
    g_upd.newBytes = 0;
    if (!g_showProgress)
        return;
    time((time_t *)&now);
    if (g_upd.lastTime) {
        dt = now - g_upd.lastTime;
        s_got += n;
        if (dt) {
            if (g_upd.fileSize) {
                h = GetDlgItem(g_upd.hwndDlg, 0x3f2);
                if (h) {
                    SetProgress(g_upd.hwndDlg, 0x3f2,
                                (int)((float)g_upd.fileBytes / (float)g_upd.fileSize * 100.0f),
                                0x3f3);
                    InvalidateRect(h, NULL, FALSE);
                }
                h = GetDlgItem(g_upd.hwndDlg, 0x3f6);
                if (h) {
                    sprintf(buf, "%s %lu", szBytesFile, g_upd.fileSize - g_upd.fileBytes);
                    SetWindowText(h, buf);
                    InvalidateRect(h, NULL, FALSE);
                }
            } else {
                h = GetDlgItem(g_upd.hwndDlg, 0x3f2);
                if (h) {
                    SetProgress(g_upd.hwndDlg, 0x3f2, 0, 0x3f3);
                    InvalidateRect(h, NULL, FALSE);
                }
            }
            if (g_upd.totalBytes) {
                if (GetDlgItem(g_upd.hwndDlg, 0x3f2)) {
                    SetProgress(g_upd.hwndDlg, 0x3f4,
                                (int)((float)(g_upd.doneBytes + g_upd.fileBytes) /
                                      (float)g_upd.totalBytes * 100.0f),
                                0x3f5);
                    InvalidateRect(GetDlgItem(g_upd.hwndDlg, 0x3f4), NULL, FALSE);
                }
                h = GetDlgItem(g_upd.hwndDlg, 0x3f7);
                if (h) {
                    sprintf(buf, "%s %lu", szBytesTotal, g_upd.totalBytes - s_got);
                    SetWindowText(h, buf);
                    InvalidateRect(GetDlgItem(g_upd.hwndDlg, 0x3f7), NULL, FALSE);
                }
            } else {
                if (GetDlgItem(g_upd.hwndDlg, 0x3f4)) {
                    SetProgress(g_upd.hwndDlg, 0x3f4, 0, 0x3f5);
                    InvalidateRect(GetDlgItem(g_upd.hwndDlg, 0x3f4), NULL, FALSE);
                }
            }
            s_secs += dt;
            s_sum += (float)((s_got - s_last) / dt);
            s_rate = s_sum / (float)s_secs;
            s_last = s_got;
            if (s_rate != 0.0f)
                dt = (DWORD)((float)(g_upd.totalBytes - s_got) / s_rate);
            h = GetDlgItem(g_upd.hwndDlg, 0x3f9);
            if (h) {
                sprintf(buf, "%s \t\t%-6.2f k/sec", szRate, s_rate * 0.001f);
                SetWindowText(h, buf);
                InvalidateRect(GetDlgItem(g_upd.hwndDlg, 0x3f9), NULL, FALSE);
            }
            h = GetDlgItem(g_upd.hwndDlg, 0x3f8);
            if (h) {
                sprintf(buf, "%s \t%lu %s", szTimeLeft, (dt + 59) / 60, szMinutes);
                SetWindowText(h, buf);
                InvalidateRect(GetDlgItem(g_upd.hwndDlg, 0x3f8), NULL, FALSE);
            }
            h = GetDlgItem(g_upd.hwndDlg, 0x3fd);
            if (h) {
                DWORD t = now;
                DWORD hours = (t - g_upd.startTime) / 3600;
                t -= hours * 3600;
                sprintf(buf, "%s \t\t%02lu:%02lu:%02lu", szTimeElapsed, hours,
                        (t - g_upd.startTime) / 60, (t - g_upd.startTime) % 60);
                SetWindowText(h, buf);
                InvalidateRect(GetDlgItem(g_upd.hwndDlg, 0x3fd), NULL, FALSE);
            }
        }
    }
    g_upd.lastTime = now;
}

// 0x4073a0: the end of the update: the .inf, the messages, the game
void Finish(int code)
{
    char buf[256];
    int i;

    g_exitCode = code;
    if (!g_upd.failed && !g_upd.cancel)
        WriteDat(g_upd.dat);
    else
        WriteDat(0);
    if (g_upd.failed)
        MessageBox(g_hwndMain,
                   "An error occured during the update process.  Please correct the problem and re-run Update.exe.",
                   szTitle, MB_TOPMOST);
    if (g_hwndApp == (HWND)-1 && !g_started && !g_upd.cancel && !g_upd.failed &&
        !g_upd.declined && !g_newWizard)
        MessageBox(g_hwndMain, szNoUpdate, szTitle, MB_TOPMOST);
    if (g_upd.run && !g_upd.failed && !g_upd.cancel && !(g_upd.flags & UPD_NOEXEC) &&
        !g_newWizard)
        RunProcess(g_upd.exe, 0);
    if (g_upd.declined) {
        DeleteFile(g_upd.infFile);
        g_exitCode = 1;
    }
    if (g_upd.cancel)
        g_exitCode = 1;
    if (g_upd.failed)
        g_exitCode = 2;
    DeleteFile("!tmpfile.$$$");
    DeleteFile("!tmpexec.$$$");
    DeleteFile("update.lst");
    if (!g_newWizard)
        return;
    if (g_hwndApp != (HWND)-1) {
        sprintf(buf, "%s", szWillClose);
        sprintf(g_msg, buf, g_upd.product, g_upd.product);
        sprintf(buf, "%s %s", szNewWizard, g_msg);
        MessageBox(g_hwndMain, buf, szTitle, MB_TOPMOST);
        PostMessage(g_hwndApp, WM_CLOSE, 0, 0);
        Sleep(1000);
        for (;;) {
            for (i = 5; i; i--) {
                if (!IsWindow(g_hwndApp))
                    break;
                Sleep(3000);
            }
            if (!IsWindow(g_hwndApp))
                break;
            sprintf(buf, "%s", szAttemptsClose);
            sprintf(g_msg, buf, g_upd.product, g_upd.product);
            MessageBox(NULL, g_msg, szTitle, MB_OK);
        }
    } else {
        MessageBox(g_hwndMain, szNewWizard, szTitle, MB_TOPMOST);
    }
    if (!(g_upd.flags & UPD_NOREV)) {
        sprintf(buf, "revupdat.exe /RUN %s", g_cmdLine);
        RunProcess(buf, 0);
    }
    WriteDat(0);
    g_exitCode = 3;
}

// 0x407650
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    int len;
    DWORD prev;

    switch (msg) {
    case WM_CREATE:
        SetWindowText(hwnd, szTitle);
        PostMessage(hwnd, WM_MAIN_INIT, 0, 0);
        return 0;

    case WM_DESTROY:
        Ftp_EndTransfer(g_hwndMain);
        Wiz_FtpClose();
        Item_FreeAll();
        Wiz_FtpShutdown();
        if (g_hwndApp != (HWND)-1) {
            PostMessage(g_hwndApp, WM_USER, 0, (LPARAM)g_hwndApp);
            if (g_hwndApp != (HWND)-1 && g_appMinimized)
                PostMessage(g_hwndApp, WM_SIZE, 0, 0);
        }
        PostQuitMessage(g_exitCode);
        return 0;

    case WM_SIZE:
        ShowWindow(hwnd, SW_MINIMIZE);
        SetActiveWindow(g_upd.hwndDlg);
        return 0;

    case WM_MAIN_INIT:
        g_hwndMain = hwnd;
        g_showProgress = 0;
        memset(&g_upd, 0, sizeof(g_upd));
        g_newWizard = 0;
        g_started = 0;
        sprintf(g_upd.infFile, "update.inf");
        InitCommonControls();
        ParseArgs();
        if ((len = strlen(g_cmdLine)) != 0) {
            g_hwndApp = (HWND)atoi(g_cmdLine);
            if (!g_hwndApp)
                g_hwndApp = (HWND)-1;
        } else {
            g_upd.check = 1;
            g_hwndApp = (HWND)-1;
        }
        if (!Wiz_FtpInit(g_hwndMain)) {
            Wiz_Error("ERROR: FileInit failure.");
        } else if (!Item_Init()) {
            Wiz_Error("ERROR: ItemInit failure.");
        } else if (ReadConfig() || g_upd.pack) {
            if (g_hwndApp != (HWND)-1) {
                PostMessage(g_hwndApp, WM_SIZE, SIZE_MINIMIZED, 0);
                g_appMinimized = 1;
            }
            if (!g_upd.cancel && !g_upd.failed && !g_upd.abort) {
                PostMessage(g_hwndMain, WM_MAIN_INFO, 0, 0);
                return 0;
            }
        }
        PostMessage(g_hwndMain, WM_MAIN_CLOSE, 0, 0);
        return 0;

    case WM_MAIN_START:
        if (!g_upd.territory[0] && g_upd.hwndDlg) {
            DestroyWindow(g_upd.hwndDlg);
            g_upd.hwndDlg = NULL;
        }
        if (!g_upd.cancel && !g_upd.failed && !g_upd.abort) {
            if ((FileExists("update.new") || (g_upd.flags & 0x20)) &&
                FileExists("revupdat.exe")) {
                g_newWizard = 1;
            } else if (!g_upd.totalBytes && !Item_CountType(ITEM_PACKED)) {
                if (g_upd.territory[0]) {
                    PostMessage(g_hwndMain, WM_MAIN_INFO, 0, (LPARAM)g_upd.territory);
                    return 1;
                }
            } else {
                g_started = 1;
                if ((g_upd.flags & UPD_NOP1) ||
                    DialogBoxParam(g_hInst, MAKEINTRESOURCE(0x65), hwnd, WelcomeDlgProc, 0)) {
                    CreateDialogParam(g_hInst, MAKEINTRESOURCE(0x66), hwnd, ProgressDlgProc, 0);
                    return 0;
                }
                g_upd.cancel = 1;
            }
        }
        PostMessage(hwnd, WM_MAIN_CLOSE, 0, 0);
        return 0;

    case WM_MAIN_CLOSE:
        Ftp_EndTransfer(g_hwndMain);
        Wiz_FtpClose();
        Item_FreeAll();
        Wiz_FtpShutdown();
        Finish(g_exitCode);
        g_quit = 1;
        return 0;

    case WM_MAIN_INFO:
        if (ReadUpdateInfo((char *)lParam) && !g_upd.cancel && !g_upd.failed && !g_upd.abort) {
            PostMessage(g_hwndMain, WM_MAIN_START, 0, 0);
            return 0;
        }
        PostMessage(g_hwndMain, WM_MAIN_CLOSE, 0, 0);
        return 0;

    case WM_FTP_STATUS:
        switch (wParam) {
        case FTP_STATE:
            g_done = 1;
            g_state = LOWORD(lParam);
            return 0;
        case FTP_BYTES:
            prev = g_upd.fileBytes;
            g_upd.fileBytes = lParam;
            g_upd.prevBytes = prev;
            g_upd.newBytes += lParam - prev;
            PostMessage(g_upd.hwndDlg, WM_DLG_READ, 0, 0);
            return 0;
        }
        break;

    case WM_FTP_SOCKET:
        Ftp_OnSocket(g_hwndMain, wParam, lParam);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// 0x407b10: the download step of the progress page
void Wiz_Download(void)
{
    char buf[128];
    HWND hAnim;
    HWND h;

    g_showProgress = 1;
    time(&g_upd.startTime);
    hAnim = GetDlgItem(g_upd.hwndDlg, 0x3fc);
    if (Animate_Open(hAnim, MAKEINTRESOURCE(0x6d)))
        Animate_Play(hAnim, 0, -1, -1);
    Item_Install(ITEM_EXEC);
    Item_Install(ITEM_PACK);
    Item_Install(ITEM_PACKED);
    Item_Install(ITEM_COPY);
    Item_Install(ITEM_REMOVE);
    if (g_upd.cancel) {
        Animate_Close(hAnim);
        return;
    }
    if (g_upd.abort) {
        Animate_Close(hAnim);
        g_upd.failed = 1;
        Ftp_EndTransfer(g_hwndMain);
        Wiz_FtpClose();
        PostMessage(g_hwndMain, WM_MAIN_CLOSE, 0, 0);
        DestroyWindow(g_upd.hwndDlg);
        return;
    }
    SetProgress(g_upd.hwndDlg, 0x3f2, 100, 0x3f3);
    SetProgress(g_upd.hwndDlg, 0x3f4, 100, 0x3f5);
    g_upd.doneBytes = 0;
    g_upd.fileBytes = 0;
    g_upd.fileSize = 0;
    g_upd.totalBytes = 0;
    h = GetDlgItem(g_upd.hwndDlg, 0x3f6);
    sprintf(buf, "%s 0", szBytesFile);
    SetWindowText(h, buf);
    h = GetDlgItem(g_upd.hwndDlg, 0x3f8);
    sprintf(buf, "%s \t0 %s", szTimeLeft, szMinutes);
    SetWindowText(h, buf);
    h = GetDlgItem(g_upd.hwndDlg, 0x3f7);
    sprintf(buf, "%s \t\t0", szBytesTotal);
    SetWindowText(h, buf);
    UpdateProgress();
    Animate_Close(hAnim);
    InvalidateRect(hAnim, NULL, TRUE);
    Wiz_Pack();
    PostMessage(g_upd.hwndDlg, WM_WIZ_CLEANUP, 0, 0);
}

// 0x407d40
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmdLine, int show)
{
    MSG m;
    WNDCLASSEX wc;

    DeleteFiles("tmp*.tmp");
    DeleteFiles("cpy*.tmp");
    DeleteFiles("fpk*.tmp");
    DeleteFiles("pff*.tmp");
    DeleteFiles("cpt*.tmp");
    sprintf(g_cmdLine, cmdLine);
    g_hInst = hInst;
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInst;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = szClassName;
    wc.hIconSm = NULL;
    RegisterClassEx(&wc);
    g_hwndMain = CreateWindowEx(0, szClassName, szClassName, WS_OVERLAPPEDWINDOW,
                                0, 0, 0, 0, NULL, NULL, hInst, NULL);
    ShowWindow(g_hwndMain, SW_MINIMIZE);
    UpdateWindow(g_hwndMain);
    while (GetMessage(&m, NULL, 0, 0)) {
        TranslateMessage(&m);
        DispatchMessage(&m);
        if (g_quit)
            break;
    }
    return g_exitCode;
}
