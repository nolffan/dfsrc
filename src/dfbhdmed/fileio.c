/*
 * fileio.c: the file dialogs of the mission editor (the "File I/O"
 * texts). Range e04 has the start of the file (0x41bda0..0x41c0c7); the
 * file continues in the next range.
 */
#define _COMDLG32_
#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include <string.h>

char *med_444c60(char *section, char *key); // 0x444c60 (e11): a text of the text file
char *med_425ae0(void); // 0x425ae0 (e06): the application data
void med_43b210(char *mission, char *file); // 0x43b210 (e07)
void med_444570(int a, char *name); // 0x444570 (e11)
void med_430a80(char *doc); // 0x430a80 (e07)

extern int g_849833c; // 0x849833c: the current mission
extern char g_4bdf60[]; // 0x4bdf60: the filter of the open dialog

OPENFILENAMEA g_Ofn;    // 0x8c09aa0
char g_FileName[256];   // 0x8c098a0
char g_FileTitle[256];  // 0x8c099a0
char g_CurDir[MAX_PATH]; // 0x8c09b00

/* 0x41bda0 */
void InitOfn(HWND hwnd)
{
    GetCurrentDirectoryA(MAX_PATH, g_CurDir);
    g_Ofn.lStructSize = sizeof(OPENFILENAMEA);
    g_Ofn.hwndOwner = hwnd;
    g_Ofn.hInstance = 0;
    g_Ofn.lpstrFilter = 0;
    g_Ofn.lpstrCustomFilter = 0;
    g_Ofn.nMaxCustFilter = 0;
    g_Ofn.nFilterIndex = 0;
    g_Ofn.lpstrFile = 0;
    g_Ofn.nMaxFile = 256;
    g_Ofn.lpstrFileTitle = 0;
    g_Ofn.nMaxFileTitle = 512;
    g_Ofn.lpstrInitialDir = g_CurDir;
    g_Ofn.lpstrTitle = 0;
    g_Ofn.Flags = 0;
    g_Ofn.nFileOffset = 0;
    g_Ofn.nFileExtension = 0;
    g_Ofn.lpstrDefExt = med_444c60("File I/O", "DEF_EXT");
    g_Ofn.lCustData = 0;
    g_Ofn.lpfnHook = 0;
    g_Ofn.lpTemplateName = 0;
}

/* 0x41be60 */
BOOL OpenFileDlg(HWND hwnd, char *file, char *title)
{
    g_Ofn.hwndOwner = hwnd;
    g_Ofn.lpstrFile = file;
    g_Ofn.lpstrFileTitle = title;
    g_Ofn.Flags = OFN_HIDEREADONLY | OFN_NOCHANGEDIR | OFN_CREATEPROMPT;
    return GetOpenFileNameA(&g_Ofn);
}

/* 0x41bea0 */
BOOL SaveFileDlg(HWND hwnd, char *file, char *title)
{
    g_Ofn.hwndOwner = hwnd;
    g_Ofn.lpstrFile = file;
    g_Ofn.lpstrFileTitle = title;
    g_Ofn.Flags = OFN_HIDEREADONLY | OFN_NOCHANGEDIR | OFN_OVERWRITEPROMPT;
    return GetSaveFileNameA(&g_Ofn);
}

/* 0x41bee0 */
void OpenMission(HWND hwnd, char *mission)
{
    sprintf(g_4bdf60, "%s%c%s%c%c", med_444c60("File I/O", "DF_IN_FILTER_DES"), 0,
            med_444c60("File I/O", "DF_IN_FILTER_EXT"), 0, 0);
    InitOfn(hwnd);
    g_Ofn.lpstrFilter = g_4bdf60;
    g_FileName[0] = 0;
    g_FileTitle[0] = 0;
    if (OpenFileDlg(hwnd, g_FileName, g_FileTitle)) {
        *(int *)(med_425ae0() + 0x758670 + g_849833c * 4) = 0;
        med_43b210(mission, g_FileName);
        strcpy(mission + 0xa0, g_FileName);
        strcpy(med_425ae0() + 0x76cbac + g_849833c * 64, mission + 0xa0);
        med_444570(*(int *)(med_425ae0() + 0x76d0e0), mission + 0xa0);
        med_430a80(med_425ae0());
        InvalidateRect(hwnd, NULL, TRUE);
    }
}
