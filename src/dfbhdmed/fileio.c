/*
 * fileio.c: the file dialogs of the mission editor (the "File I/O"
 * texts): the mission, the export, the text files, and the event reports.
 * dfbhdmed.exe 0x41bda0..0x41d0b3 (written by ranges e04 and e05 of write
 * wave 1, then joined).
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
void med_444f70(char *path, const char *ext); // 0x444f70: SetExtension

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

/* the mission, as these functions use it */
typedef struct MEDTRIGREF {
	char data[0x20];
} MEDTRIGREF;

typedef struct MEDEVENT {
	char name[0x40];        /* 0x00 */
	unsigned char flags;    /* 0x40: 1 reset after, 2 pre mission, 4 post mission */
	char pad41[3];
	int resetAfter;         /* 0x44 */
	int delay;              /* 0x48 */
	int numTriggers;        /* 0x4c */
	int numActions;         /* 0x50 */
	MEDTRIGREF triggers[20]; /* 0x54 */
	MEDTRIGREF actions[20];  /* 0x2d4 */
	char pad554[8];
} MEDEVENT;                 /* 0x55c */

typedef struct MEDMISSION {
	char pad0[0xa0];
	char name[0x20];        /* 0xa0 */
	char padc0[0x18ecd84 - 0xc0];
	int numEvents;          /* 0x18ecd84 */
	MEDEVENT events[1];     /* 0x18ecd88 */
} MEDMISSION;

int med_43bb10(MEDMISSION *mission, char *path);        // 0x43bb10
void med_436aa0(MEDMISSION *mission, char *path, int a); // 0x436aa0
void med_43e6d0(void *a, char *path);                   // 0x43e6d0
void med_43e7a0(void *a, char *path);                   // 0x43e7a0
void med_43e880(void *a, char *path);                   // 0x43e880
char *med_4331e0(MEDTRIGREF *trigger, int last);        // 0x4331e0
char *med_4343b0(MEDTRIGREF *action);                   // 0x4343b0


static char s_saveFilter[256];          // 0x4bdd60
static char s_exportFilter[256];        // 0x4bda60
static char s_textFilter1[256];         // 0x4bdb60
static char s_textFilter2[256];         // 0x4be064
static char s_textFilter3[256];         // 0x4bde60
static char s_eventFilter[256];         // 0x4bdc60
static char s_eventListFilter[256];     // 0x4bd960

#define DOC ((char *)med_425ae0())


// 0x41c0d0
// near: VC6 copies the loop head (the OPENFILENAME stores and the call) to
// the end of the loop; retail keeps "jmp" to the head and keeps g_FileTitle
// in edi. Tried: for (;;), do-while, goto, a local pointer, cl 8168.
int SaveMissionAs(HWND hwnd, MEDMISSION *mission)
{
	char *name;
	char *title;
	int ext;

	sprintf(s_saveFilter, "%s%c%s%c%c",
		med_444c60("File I/O", "DF_IN_FILTER_DES"), 0,
		med_444c60("File I/O", "DF_IN_FILTER_EXT"), 0, 0);
	InitOfn(hwnd);
	name = mission->name;
	g_Ofn.lpstrFilter = s_saveFilter;
	strcpy(g_FileName, name);
	g_FileTitle[0] = 0;
	for (;;) {
		title = g_FileTitle;
		g_Ofn.hwndOwner = hwnd;
		g_Ofn.lpstrFile = g_FileName;
		g_Ofn.lpstrFileTitle = title;
		g_Ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
		if (!GetSaveFileName(&g_Ofn))
			return 0;
		ext = 0;
		if (!strchr(title, '.'))
			ext = 4;
		if (strlen(title) + ext < 32)
			break;
		MessageBox(hwnd, med_444c60("Dialog Message", "ERROR_NAMETOOLONG"),
			med_444c60("Dialog Message", "ERROR"), MB_OK);
	}
	*(int *)(DOC + 0x758670 + g_849833c * 4) = 0;
	if (!med_43bb10(mission, g_FileName))
		return 0;
	strcpy(name, g_FileName);
	strcpy(DOC + 0x76cbac + g_849833c * 64, name);
	med_444570(*(int *)(DOC + 0x76d0e0), name);
	return 1;
}

// 0x41c340
// near: the same loop head copy as SaveMissionAs.
int ExportMission(HWND hwnd, MEDMISSION *mission)
{
	int ext;
	unsigned int len;

	sprintf(s_exportFilter, "%s%c%s%c%c",
		med_444c60("File I/O", "DF_OUT_FILTER_DES"), 0,
		med_444c60("File I/O", "DF_OUT_FILTER_EXT"), 0, 0);
	InitOfn(hwnd);
	g_Ofn.lpstrFilter = s_exportFilter;
	g_FileTitle[0] = 0;
	strcpy(g_FileName, mission->name);
	med_444f70(g_FileName, "bms");
	do {
		g_Ofn.hwndOwner = hwnd;
		g_Ofn.lpstrFile = g_FileName;
		g_Ofn.lpstrFileTitle = g_FileTitle;
		g_Ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
		if (!GetSaveFileName(&g_Ofn))
			return 0;
		ext = 0;
		if (!strchr(g_FileTitle, '.'))
			ext = 4;
		len = strlen(g_FileTitle) + ext;
		if (len >= 32)
			MessageBox(hwnd, med_444c60("Dialog Message", "ERROR_NAMETOOLONG"),
				med_444c60("Dialog Message", "ERROR"), MB_OK);
	} while (len >= 32);
	strcpy(DOC + 0x76cbac + g_849833c * 64, g_FileName);
	med_436aa0(mission, g_FileName, 0);
	return 1;
}

// 0x41c570
int SaveTextFile1(HWND hwnd, void *data)
{
	sprintf(s_textFilter1, "%s%c%s%c%c",
		med_444c60("File I/O", "TEXT_FILE_FILTER_DES"), 0,
		med_444c60("File I/O", "TEXT_FILE_FILTER_EXT"), 0, 0);
	InitOfn(hwnd);
	g_Ofn.lpstrFilter = s_textFilter1;
	g_FileName[0] = 0;
	g_FileTitle[0] = 0;
	g_Ofn.hwndOwner = hwnd;
	g_Ofn.lpstrFile = g_FileName;
	g_Ofn.lpstrFileTitle = g_FileTitle;
	g_Ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
	if (GetSaveFileName(&g_Ofn)) {
		med_43e6d0(data, g_FileName);
		return 1;
	}
	return 0;
}

// 0x41c6d0
int SaveTextFile2(HWND hwnd, void *data)
{
	sprintf(s_textFilter2, "%s%c%s%c%c",
		med_444c60("File I/O", "TEXT_FILE_FILTER_DES"), 0,
		med_444c60("File I/O", "TEXT_FILE_FILTER_EXT"), 0, 0);
	InitOfn(hwnd);
	g_Ofn.lpstrFilter = s_textFilter2;
	g_FileName[0] = 0;
	g_FileTitle[0] = 0;
	g_Ofn.hwndOwner = hwnd;
	g_Ofn.lpstrFile = g_FileName;
	g_Ofn.lpstrFileTitle = g_FileTitle;
	g_Ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
	if (GetSaveFileName(&g_Ofn)) {
		med_43e7a0(data, g_FileName);
		return 1;
	}
	return 0;
}

// 0x41c830
int SaveTextFile3(HWND hwnd, void *data)
{
	sprintf(s_textFilter3, "%s%c%s%c%c",
		med_444c60("File I/O", "TEXT_FILE_FILTER_DES"), 0,
		med_444c60("File I/O", "TEXT_FILE_FILTER_EXT"), 0, 0);
	InitOfn(hwnd);
	g_Ofn.lpstrFilter = s_textFilter3;
	g_FileName[0] = 0;
	g_FileTitle[0] = 0;
	g_Ofn.hwndOwner = hwnd;
	g_Ofn.lpstrFile = g_FileName;
	g_Ofn.lpstrFileTitle = g_FileTitle;
	g_Ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
	if (GetSaveFileName(&g_Ofn)) {
		med_43e880(data, g_FileName);
		return 1;
	}
	return 0;
}

// 0x41c990
void WriteEvent(MEDMISSION *mission, char *path, int index)
{
	FILE *fp;
	SYSTEMTIME st;
	MEDEVENT *ev;
	int i;
	int last;

	if (index < 0 || index >= mission->numEvents)
		return;
	fp = fopen(path, "w");
	if (!fp)
		return;
	GetLocalTime(&st);
	fprintf(fp, med_444c60("Write Event", "EVENT_HEADER"), index, mission->name,
		st.wMonth, st.wDay, st.wYear, st.wHour, st.wMinute);
	ev = &mission->events[index];
	fprintf(fp, med_444c60("Write Event", "EVENT_NUMBER"), index, ev->name);
	if (ev->flags & 1)
		fprintf(fp, med_444c60("Write Event", "RESET_AFTER"), ev->resetAfter);
	if (ev->delay)
		fprintf(fp, med_444c60("Write Event", "DELAY_EVENT"), ev->delay);
	if (ev->flags & 2)
		fprintf(fp, med_444c60("Write Event", "PRE_MISSION_EVENT"));
	if (ev->flags & 4)
		fprintf(fp, med_444c60("Write Event", "POST_MISSION_EVENT"));
	if (ev->numTriggers) {
		fprintf(fp, med_444c60("Write Event", "TRIGGERS"));
		for (i = 0; i < ev->numTriggers; i++)
{
			last = 0;
			if (i == ev->numTriggers - 1)
				last = 1;
			fprintf(fp, "    %s\n", med_4331e0(&ev->triggers[i], last));
		}
	}
	if (ev->numActions) {
		fprintf(fp, med_444c60("Write Event", "ACTIONS"));
		for (i = 0; i < ev->numActions; i++)
			fprintf(fp, "    %s\n", med_4343b0(&ev->actions[i]));
	}
	fclose(fp);
}

// 0x41cbb0
void WriteEventList(MEDMISSION *mission, char *path)
{
	FILE *fp;
	SYSTEMTIME st;
	MEDEVENT *ev;
	int i, j;
	int last;

	fp = fopen(path, "w");
	if (!fp)
		return;
	GetLocalTime(&st);
	fprintf(fp, med_444c60("Write Event", "EVENT_LIST_HEADER"), mission->name,
		st.wMonth, st.wDay, st.wYear, st.wHour, st.wMinute);
	for (i = 0; i < mission->numEvents; i++) {
		ev = &mission->events[i];
		fprintf(fp, med_444c60("Write Event", "EVENT_NUMBER"), i, ev->name);
		if (ev->flags & 1)
			fprintf(fp, med_444c60("Write Event", "RESET_AFTER"), ev->resetAfter);
		if (ev->delay)
			fprintf(fp, med_444c60("Write Event", "DELAY_EVENT"), ev->delay);
		if (ev->flags & 2)
			fprintf(fp, med_444c60("Write Event", "PRE_MISSION_EVENT"));
		if (ev->flags & 4)
			fprintf(fp, med_444c60("Write Event", "POST_MISSION_EVENT"));
		if (ev->numTriggers) {
			fprintf(fp, med_444c60("Write Event", "TRIGGERS"));
			for (j = 0; j < ev->numTriggers; j++)
	{
			last = 0;
			if (j == ev->numTriggers - 1)
				last = 1;
			fprintf(fp, "    %s\n", med_4331e0(&ev->triggers[j], last));
		}
		}
		if (ev->numActions) {
			fprintf(fp, med_444c60("Write Event", "ACTIONS"));
			for (j = 0; j < ev->numActions; j++)
				fprintf(fp, "    %s\n", med_4343b0(&ev->actions[j]));
		}
		fprintf(fp, "\n");
	}
	fclose(fp);
}

// 0x41cdf0
int SaveEventFile(HWND hwnd, MEDMISSION *mission, int index)
{
	sprintf(s_eventFilter, "%s%c%s%c%c",
		med_444c60("File I/O", "TEXT_FILE_FILTER_DES"), 0,
		med_444c60("File I/O", "TEXT_FILE_FILTER_EXT"), 0, 0);
	InitOfn(hwnd);
	g_Ofn.lpstrFilter = s_eventFilter;
	g_FileName[0] = 0;
	g_FileTitle[0] = 0;
	g_Ofn.hwndOwner = hwnd;
	g_Ofn.lpstrFile = g_FileName;
	g_Ofn.lpstrFileTitle = g_FileTitle;
	g_Ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
	if (GetSaveFileName(&g_Ofn)) {
		med_43e880(mission, g_FileName);
		WriteEvent(mission, g_FileName, index);
		return 1;
	}
	return 0;
}

// 0x41cf60
int SaveEventListFile(HWND hwnd, MEDMISSION *mission)
{
	sprintf(s_eventListFilter, "%s%c%s%c%c",
		med_444c60("File I/O", "TEXT_FILE_FILTER_DES"), 0,
		med_444c60("File I/O", "TEXT_FILE_FILTER_EXT"), 0, 0);
	InitOfn(hwnd);
	g_Ofn.lpstrFilter = s_eventListFilter;
	g_FileName[0] = 0;
	g_FileTitle[0] = 0;
	g_Ofn.hwndOwner = hwnd;
	g_Ofn.lpstrFile = g_FileName;
	g_Ofn.lpstrFileTitle = g_FileTitle;
	g_Ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
	if (GetSaveFileName(&g_Ofn)) {
		WriteEventList(mission, g_FileName);
		return 1;
	}
	return 0;
}
