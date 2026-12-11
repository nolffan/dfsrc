/*
 * msglog.c: the message log of the editor (the "MESSAGELOG" dialog).
 * dfbhdmed.exe 0x421a80..0x421c73, and the string compare 0x421c80 (the
 * editor's copy of the game's gate_StrEqual).
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "e05med.h"

#define DOC ((char *)med_425ae0())

#define IDC_LOGTEXT 0x48a

static char *g_msgLog;                  // 0x4be594: the text of the log, or NULL

// 0x421a80
BOOL CALLBACK MessageLogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg) {
	case WM_SIZE:
		MoveWindow(GetDlgItem(hDlg, IDC_LOGTEXT), 0, 0, LOWORD(lParam), HIWORD(lParam), TRUE);
		return 0;
	case WM_DESTROY:
		*(HWND *)(DOC + 0x6c) = NULL;
		return 0;
	case WM_CLOSE:
		EndDialog(hDlg, 1);
		return 0;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDCANCEL:
			if (g_msgLog) {
				free(g_msgLog);
				g_msgLog = NULL;
			}
			EndDialog(hDlg, 0);
			return 0;
		case IDOK:
			if (g_msgLog) {
				free(g_msgLog);
				g_msgLog = NULL;
			}
			EndDialog(hDlg, 0);
			break;
		}
		break;
	case WM_INITDIALOG:
		SetDlgItemText(hDlg, IDC_LOGTEXT, g_msgLog);
		return 1;
	}
	return 0;
}

// 0x421b90: a line at the end of the log.
void AddLogMessage(char *text)
{
	char line[256];
	char *p;
	int len;
	int old;

	sprintf(line, "%s\r\n", text);
	len = strlen(line) + 1;
	if (!g_msgLog) {
		p = g_msgLog = (char *)malloc(len);
	} else {
		old = strlen(g_msgLog);
		g_msgLog = (char *)realloc(g_msgLog, strlen(g_msgLog) + len);
		p = g_msgLog + old;
	}
	memcpy(p, line, len);
}

// 0x421c30
void ShowMessageLog(void)
{
	HWND hwnd;

	InvalidateRect(*(HWND *)(DOC + 0x20), NULL, FALSE);
	hwnd = CreateDialogParam(*(HINSTANCE *)(DOC + 0x18), "MESSAGELOG",
		*(HWND *)(DOC + 0x20), MessageLogProc, 0);
	*(HWND *)(DOC + 0x6c) = hwnd;
}

// 0x421c80: 1 if the two strings are equal without case.
int StrEqual(const char *a, const char *b)
{
	if (a && b) {
		for (; *a && *b; a++, b++) {
			if (toupper(*a) != toupper(*b))
				break;
		}
		if (!*a && !*b)
			return 1;
	}
	return 0;
}
