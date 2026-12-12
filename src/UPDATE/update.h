/*
 * update.h -- the shared declarations of UPDATE.EXE, NovaLogic's online
 * updater ("NovaLogic Update Wizard v1.0.11d").
 */
#ifndef UPDATE_H
#define UPDATE_H

#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

/* novaftp.c: the messages to the window that drives the FTP client */
#define WM_FTP_STATUS   (WM_USER + 2000)    /* wParam: FTP_*; lParam: the value */
#define WM_FTP_SOCKET   (WM_USER + 2001)    /* the WSAAsyncSelect message */
#define WM_FTP_CANCEL   (WM_USER + 2002)    /* stops the blocking step */

#define FTP_STATE       1       /* lParam: FTP_DONE or FTP_FAILED */
#define FTP_BYTES       2       /* lParam: the bytes of the file received */
#define FTP_LOGIN       3       /* lParam: FTP_LOGGEDIN */
#define FTP_CONNECTED   4       /* lParam: "a.b.c.d:port" of the server */
#define FTP_DATA        5       /* lParam: "a.b.c.d:port" of the data peer */

#define FTP_DONE        1
#define FTP_LOGGEDIN    2
#define FTP_FAILED      0x20002

int Ftp_Init(HWND hwnd, int log);
char *Ftp_GetError(void);
int Ftp_InList(char *name);
int Ftp_Connect(HWND hwnd, char *host, int unused, char *user, char *pass);
int Ftp_Shutdown(void);
int Ftp_List(HWND hwnd, char *dir);
int Ftp_Get(HWND hwnd, char *remote, char *local, long size, int unused);
void Ftp_EndTransfer(HWND hwnd);
int Ftp_Close(void);
void Ftp_OnSocket(HWND hwnd, SOCKET s, LPARAM lParam);

/* ini.c */
int Ini_Open(char *path);
int Ini_Close(void);
char *Ini_GetLine(char *out, int max);
int Ini_FindSection(char *name);
int Ini_GetKey(char *section, char *key, char *out, int max, int *num);
int Ini_GetNextKey(char *key, char *out, int max, int *num);

/* items.cpp: the texts of the wizard (in .data; the C files use them too) */
extern char szAttemptsClose[];  /* "Attempts to close down %s have failed..." */
extern char szWillClose[];      /* "This process will attempt to close %s if open." */
extern char szTerritory[];      /* "Territory" */
extern char szHour[];
extern char szHours[];
extern char szLessMinute[];     /* "less than 1 minute." */
extern char szDlTime288[];      /* "Est. download time at 28.8K: " */
extern char szDlTimeIsdn[];     /* "Est. download time on ISDN: " */
extern char szDefProduct[];     /* "your NovaLogic product" */
extern char szWizFile[];        /* "UPDATE.WIZ" */
extern char szClassName[];      /* "UpdateWizard" */
extern char szWelcome[];
extern char szClickNext[];
extern char szBytesToGet[];     /* "%lu bytes will be downloaded." */
extern char szForcePack[];
extern char szContacting[];
extern char szDownloading[];
extern char szCleaningUp[];
extern char szErrorOccured[];
extern char szCancelQ[];
extern char szCancelQLong[];
extern char szComplete[];
extern char szBytesTotal[];
extern char szBytesFile[];
extern char szTimeLeft[];
extern char szTimeElapsed[];
extern char szPctFile[];
extern char szPctAll[];
extern char szRate[];
extern char szUpdatingRes[];
extern char szOptimizing[];
extern char szSeconds[];
extern char szMinutes[];
extern char szNoUpdate[];
extern char szPlaceUpdate[];
extern char szContactFor[];
extern char szContactServer[];
extern char szGettingInfo[];
extern char szBytesRead[];
extern char szLicense1[];
extern char szLicense2[];
extern char szNewWizard[];
extern char szCompressQ[];
extern char szYes[];
extern char szNo[];
extern char szTitle[];          /* "NovaLogic Update Wizard v1.0.11d" */

/* the messages of the main window */
#define WM_MAIN_INIT        (WM_USER + 1)   /* reads the configuration */
#define WM_MAIN_START       (WM_USER + 2)   /* shows the wizard */
#define WM_MAIN_CLOSE       (WM_USER + 11)  /* ends the update */
#define WM_MAIN_INFO        (WM_USER + 15)  /* lParam: a territory, or NULL */

/* the messages of the dialogs */
#define WM_WIZ_CONNECT      (WM_USER + 3)
#define WM_WIZ_DOWNLOAD     (WM_USER + 4)
#define WM_WIZ_CLEANUP      (WM_USER + 5)
#define WM_WIZ_DONE         (WM_USER + 6)
#define WM_WIZ_PACK         (WM_USER + 7)
#define WM_DLG_ANIM         (WM_USER + 12)  /* the second animation */
#define WM_DLG_READ         (WM_USER + 14)  /* shows the bytes read */

/* the state of the update (the WM_CREATE of the main window clears it) */
struct UpdState {
    HWND hwndDlg;               /* 0x000: the dialog that shows now */
    int status;                 /* 0x004: -1 after an error */
    char infFile[128];          /* 0x008: "update.inf", or "<name>.inf" of /WIZ */
    char wizArg[128];           /* 0x088: the command line, with /WIZ */
    char cmd[128];              /* 0x108: [HEADER] CMD: the file list on the server */
    char url[128];              /* 0x188: [HEADER] URL: the FTP server */
    char exe[128];              /* 0x208: [HEADER] EXE: the game, run after /RUN */
    char product[128];          /* 0x288: [HEADER] PRODUCT */
    char src[128];              /* 0x308: [PRECHECK] SRC */
    char dst[128];              /* 0x388: [HEADER] DST: the resource file */
    char resexe[128];           /* 0x408: [PRECHECK] RESEXE: PACK.EXE */
    char dir[128];              /* 0x488: [HEADER] DIR: the directory on the server */
    char territory[128];        /* 0x508: [HEADER] TERRITORY: a second update */
    char local[128];            /* 0x588: [HEADER] LOCAL */
    char dlg[128];              /* 0x608: [HEADER] DLG: the name in the dialogs */
    char wiz[128];              /* 0x688: [PRECHECK] WIZ: a new UPDATE.WIZ */
    char ccbin[128];            /* 0x708: [PRECHECK] CCBIN */
    char revexe[128];           /* 0x788: [PRECHECK] REVEXE */
    char terr[3];               /* 0x808: the territory of cc.bin ("US") */
    char qq[5];                 /* 0x80b: the mark in names that it replaces ("QQ") */
    DWORD doneBytes;            /* 0x810: the bytes of the files done */
    DWORD totalBytes;           /* 0x814: the bytes to download */
    DWORD fileBytes;            /* 0x818: the bytes of the current file */
    DWORD fileSize;             /* 0x81c: the size of the current file */
    DWORD bytesRead;            /* 0x820 */
    DWORD newBytes;             /* 0x824: since the last progress update */
    DWORD prevBytes;            /* 0x828 */
    DWORD dat;                  /* 0x82c: [UPDATE] DAT of the .inf: the next check */
    time_t lastTime;            /* 0x830: the time of the last progress update */
    int cancel;                 /* 0x834: the user cancelled */
    int failed;                 /* 0x838: a step failed */
    int abort;                  /* 0x83c: stop the file loop */
    int run;                    /* 0x840: /RUN: run EXE at the end */
    int force;                  /* 0x844: /FORCE */
    int check;                  /* 0x848: /CHECK */
    int log;                    /* 0x84c: /LOG: write novaftp.log */
    int localMode;              /* 0x850: /LOCAL */
    int declined;               /* 0x854: the license was declined */
    int compress;               /* 0x858: /PACK: compact the resource */
    int pack;                   /* 0x85c: /PACK: only pack */
    time_t startTime;           /* 0x860 */
    char drive;                 /* 0x864: [HEADER] DRIVE: the local drive, or 0 */
    int flags;                  /* 0x868: UPD_* */
};

#define UPD_LINK        0x01    /* /LINK */
#define UPD_NOP1        0x02    /* /NOP1: no first page */
#define UPD_WIZ         0x04    /* /WIZ */
#define UPD_NOEXEC      0x08    /* /NOEXEC */
#define UPD_NOREV       0x10    /* /NOREV */
#define UPD_NEWWIZ      0x28    /* a new UPDATE.EXE came */

extern struct UpdState g_upd;
extern HWND g_hwndApp;          /* the game window to close, or -1 */
extern HWND g_hwndMain;         /* the main window */
extern char g_msg[256];
extern int g_done;              /* the transfer has ended */
extern int g_state;             /* FTP_DONE, or 2 after an error */
extern char g_localPath[128];

BOOL CALLBACK WelcomeDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK ProgressDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK LicenseDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK ContactDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
int RunRedirected(char *cmd, int wait, int *code, char *out);
int RunProcess(char *cmd, int wait);
int Wiz_FtpInit(HWND hwnd);
void Wiz_FtpShutdown(void);
int Wiz_Connect(HWND hwnd, char *host, int unused, char *user, char *pass);
int Wiz_FtpClose(void);
int Wiz_PumpProgress(void);
long Wiz_GetFile(HWND hwnd, char *remote, char *local, long size, int unused);
int Wiz_Pump(void);
int Wiz_List(HWND hwnd, char *dir);

/* items.cpp: the files of the update */
#define ITEM_COPY       0       /* [COPY] COPY= */
#define ITEM_EXEC       1       /* [EXECUTE] EXE=: run it after the download */
#define ITEM_PACK       2       /* update.lst [ADD] FILE=: goes into the resource */
#define ITEM_PRECHECK   4       /* [PRECHECK]: before the others */
#define ITEM_REMOVE     5       /* [REMOVE] REMOVE=: delete it */
#define ITEM_PACKED     6       /* an ITEM_PACK that is already current */

typedef struct Item {
    char name[128];             /* the file */
    long time;                  /* its time (st_mtime) when it is current */
    long size;                  /* the bytes to download */
    int type;                   /* ITEM_* */
    int other;                  /* it is in the LOCAL directory of the server */
    struct Item *next;
} Item;

extern Item *g_items;

HANDLE OpenRead(char *name);
BOOL CloseFile(HANDLE h);
DWORD ReadBytes(HANDLE h, void *buf, int n);
int FileExists(char *name);
long FileTime(char *name);
Item *Item_Add(char *line, int type);
int Item_Init(void);
void Item_FreeAll(void);
int Item_Count(void);
int Item_CountType(int type);
Item *Item_Remove(Item *it);
void Item_Check(void);
void Item_CheckList(void);
void Item_Install(int type);
void Pack_Run(Item **list, int n);
void Wiz_Pack(void);

/* update.cpp: the main window and the steps of the update */
extern int g_showProgress;
extern int g_newWizard;         /* a new UPDATE.EXE came: revupdat.exe installs it */
extern char g_cmdLine[512];
extern int g_appMinimized;
extern int g_exitCode;
extern int g_started;
extern HINSTANCE g_hInst;

void DeleteFiles(char *pattern);
void CenterWindow(HWND hwnd);
void Wiz_Error(char *text);
void ParseArgs(void);
int Wiz_Cleanup(void);
void WriteDat(DWORD dat);
void ReadCC(void);
void ReplaceTerr(char *s);
int ReadConfig(void);
int ReadUpdateInfo(char *terr);
int Wiz_Start(HWND hwnd);
void SetProgress(HWND hwnd, int id, int pos, int idText);
void SetItemText(HWND hwnd, int id, char *text);
void UpdateProgress(void);
void Finish(int code);
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void Wiz_Download(void);

#ifdef __cplusplus
}
#endif

#endif
