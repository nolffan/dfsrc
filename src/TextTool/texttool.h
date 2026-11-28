/*
 * TextTool.exe -- NovaLogic's text resource tool (Team Sabre mod tools,
 * "Text Tool" 1.10.22). Reconstructed for dfsrc.
 *
 * The tool edits a table of text records in groups and saves it as a .rc
 * file (a chunk file: DSZE, GRUP, TDTA, TEXT) and a .bin file (the game's
 * text resource: an RTXT header, an index, the strings, and the group
 * table). It can also export and import tab-delimited text, write a plain
 * text listing, and merge two .rc files (also from the command line).
 */
#ifndef TEXTTOOL_H
#define TEXTTOOL_H

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* One text record (60 bytes). The .rc file's TDTA chunk holds the first
 * 56 bytes of each; the text is in the TEXT chunk. */
typedef struct textrec {
    unsigned short x;               /* 0x00 position */
    unsigned short y;               /* 0x02 */
    unsigned short group;           /* 0x04 index in the group table */
    unsigned short justify;         /* 0x06 */
    unsigned long flags;            /* 0x08 */
    unsigned short index;           /* 0x0c order in its group */
    unsigned short pad0e;
    unsigned long reserved[2];      /* 0x10 */
    char id[32];                    /* 0x18 the ID name */
    char *text;                     /* 0x38 */
} TEXTREC;

typedef char GROUPNAME[32];

/* A loaded file: its groups and its records */
typedef struct textdoc {
    GROUPNAME *groups;
    int ngroups;
    TEXTREC *recs;
    int nrecs;
} TEXTDOC;

/* The .bin file's header */
typedef struct rtxtheader {
    char id[4];                     /* "RTXT" */
    long groups;                    /* file offset of the group table */
    long groupsize;                 /* its size */
    long count;                     /* number of records */
} RTXTHEADER;

typedef struct texttool {
    long reserved0[4];
    HWND hWnd;
    HACCEL hAccel;
    HINSTANCE hInstance;
    long reserved1[4];
    TEXTDOC doc;
    RTXTHEADER header;
} TEXTTOOL;

/* a chunk ID of the .rc file: its four characters in file order */
#define CHUNK_ID(a, b, c, d) ((long)(a) | ((long)(b) << 8) | ((long)(c) << 16) | ((long)(d) << 24))

#define MRU_FIRST       0x1000
#define IDM_EXIT        40005
#define IDC_GROUPCOMBO  0x1448

/* texttool.c */
int ParseArgs(char *line, char *buffer, char **argv);
int StrEqual(char *a, char *b);
void AddGroup(void);
void StoreGroupName(HWND hDlg);
void InitGroupNameDlg(HWND hDlg);
BOOL CALLBACK GroupNameDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
void FillGroupList(HWND hDlg);
int EditGroup(HWND hDlg);
int DeleteGroup(HWND hDlg);
BOOL CALLBACK GroupsDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
void EditGroups(void);
unsigned int FindGroup(char *name);
HWND CreateListView(HWND hParent, unsigned int style, int x, int y, int width, int height);
int ListView_Count(HWND hList);
int ListView_SelCount(HWND hList);
void ListView_Clear(HWND hList);
int ListView_Notify(HWND hList, WPARAM wParam, NMHDR *nm, int *item, LPARAM *param, char *text, int *key);
int ListView_AddColumn(HWND hList, int column, char *title, int format, int width);
int ListView_AddItem(HWND hList, LPARAM param, int image);
void ListView_SetText(HWND hList, int item, int subitem, char *text);
BOOL ListView_IsSelected(HWND hList, int item);
int ListView_Select(HWND hList, int item);
int ListView_FirstSelected(HWND hList);
int UpdateFileMenu(HWND hWnd);
void AddRecentFile(char *name);
void ClearRecentDefaults(void);
void InitIniPath(void);
void ResetRecentFiles(void);
int LoadIni(char *path);
int SaveIni(char *path);
void WriteHeaders(FILE *equates, FILE *definitions);
void SetExtension(char *path, char *ext);
void WriteWrapped(FILE *f, char *id, char *text);
void SaveTextFile(HWND hWnd);
long FindChunk(HFILE hFile, long id);
void LoadRcFile(char *path, TEXTDOC *doc);
void SaveRcFile(char *path);
int CountGroup(unsigned int group);
TEXTREC *FirstInGroup(unsigned int group);
void WriteGroupTable(HFILE hFile);
void SaveBinFile(char *path);
void SaveBinFileBlank(char *path);
void SaveFile(HWND hWnd, int ask);
void OpenTextFile(HWND hWnd, TEXTDOC *doc);
void AddRecord(void);
void DeleteRecord(HWND hWnd, TEXTREC *rec);
void TrimRight(char *s);
void StoreRecord(HWND hDlg);
void InitRecordDlg(HWND hDlg);
void SavePlacement(HWND hWnd);
void RestorePlacement(HWND hWnd);
BOOL CALLBACK RecordDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
int __cdecl CompareGroupIndex(const void *pa, const void *pb);
int __cdecl CompareId(const void *pa, const void *pb);
int __cdecl CompareText(const void *pa, const void *pb);
int __cdecl ComparePosition(const void *pa, const void *pb);
int __cdecl CompareGroup(const void *pa, const void *pb);
void SortRecords(HWND hWnd);
void SortByName(HWND hWnd, TEXTDOC *doc);
TEXTREC *FirstInCurrentGroup(unsigned int group);
int CountCurrentGroup(unsigned int group);
void RenumberGroup(unsigned int group);
void SortCurrentGroup(HWND hWnd);
int EditRecord(HWND hWnd, int item, TEXTREC *rec);
void OnGroupChange(HWND hWnd);
void AskToSave(HWND hWnd);
int CompareGroupName(TEXTREC *a, TEXTREC *b, TEXTDOC *other);
void MergeFile(HWND hWnd);
void MergeFiles(char *path, FILE *log);
int FindRecord(unsigned int group, char *id);
void ExportFile(HWND hWnd);
void ImportFile(HWND hWnd);
void OnDestroy(void);
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
BOOL RegisterTextToolClass(HINSTANCE hInstance);
BOOL CreateMainWindow(HINSTANCE hInstance, int nCmdShow);
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow);
int ParseCommandLine(char *cmdline);
char *NextArg(char **p);
int CommandLineMerge(char *input, char *mergeWith, char *output);
int PathKind(char *path);
char *BuildPath(char *path, char *name, int kind);
void ReplaceName(char *path, char *name);
void CreateControls(HWND hWnd);
int AddListItem(TEXTREC *rec);
int AddNewItem(void);
void RefreshList(void);
void SortList(void);
void OnSize(int type, unsigned int size);

extern TEXTTOOL g_tt;

#endif
