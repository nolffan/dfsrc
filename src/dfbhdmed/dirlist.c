/*
 * dirlist.c: a sorted list of the files of a directory ("_EDIRLIST").
 * dfbhdmed.exe 0x421490..0x421a79.
 */
#include <windows.h>
#include <string.h>

void *med_4364b0(char *name, int size);  // 0x4364b0: a named allocation
void med_4365f0(void *p);                // 0x4365f0: its free
void StripFileName(char *path);             // 0x421e30: the path without its file name

/* the time of a file, packed */
typedef struct DIRTIME {
	unsigned char day;          /* +0 */
	unsigned char month;        /* +1 */
	unsigned short year;        /* +2 */
	unsigned char hour;         /* +4 */
	unsigned char minute;       /* +5 */
	unsigned char second;       /* +6 */
	unsigned char msec;         /* +7, the milliseconds as a byte */
} DIRTIME;

typedef struct DIRLIST DIRLIST;

typedef struct DIRENTRY {
	struct DIRENTRY *prev;      /* +0x00 */
	struct DIRENTRY *next;      /* +0x04 */
	DIRLIST *list;              /* +0x08 */
	char *name;                 /* +0x0c, after the entry */
	DWORD size;                 /* +0x10 */
	DIRTIME created;            /* +0x14 */
	DIRTIME accessed;           /* +0x1c */
	DIRTIME written;            /* +0x24 */
	unsigned int attr;          /* +0x2c */
} DIRENTRY;                     /* 0x30, then the name */

struct DIRLIST {
	DIRENTRY *first;            /* +0x00 */
	DIRENTRY *last;             /* +0x04 */
	int count;                  /* +0x08 */
};

/* the flags of ReadDirList */
#define DIRLIST_PATH    0x100   /* the names with the directory */
#define DIRLIST_DOTDOT  0x200   /* also ".." */
#define DIRLIST_NOCASE  0x400   /* sort without case */

DIRENTRY *AddDirEntry(DIRLIST *list, char *name, int flags);

static __inline void RemoveDirEntry(DIRENTRY *e)
{
	DIRLIST *list;

	if (!e)
		return;
	list = e->list;
	if (e->prev)
		e->prev->next = e->next;
	else
		list->first = e->next;
	if (e->next)
		e->next->prev = e->prev;
	else
		list->last = e->prev;
	list->count--;
	med_4365f0(e);
}

static __inline void SetDirTime(DIRTIME *t, FILETIME *ft)
{
	SYSTEMTIME st;

	if (!ft || !t)
		return;
	if (!FileTimeToSystemTime(ft, &st)) {
		t->day = 0;
		t->month = 0;
		t->year = 0;
		t->hour = 0;
		t->minute = 0;
		t->second = 0;
		t->msec = 0;
		return;
	}
	t->day = (unsigned char)st.wDay;
	t->month = (unsigned char)st.wMonth;
	t->year = st.wYear;
	t->hour = (unsigned char)st.wHour;
	t->minute = (unsigned char)st.wMinute;
	t->second = (unsigned char)st.wSecond;
	t->msec = (unsigned char)st.wMilliseconds;
}

// 0x421490 (near: retail puts the free of the list after the return of
// the list; ours puts it in the loop. Tried: goto to the end, an inline
// FreeDirList, "if (!e) {...} else {...}", "list = NULL; break;".
// "if (e) {...} else { free; return NULL; }" puts the free at the end as
// retail, but VC6 then joins the two early "return NULL" with it.)
// The files that match the pattern, sorted by name; NULL if
// there are none. A retail bug: when an entry cannot be made, the find
// handle stays open.
DIRLIST *ReadDirList(char *pattern, int flags)
{
	HANDLE h;
	DIRLIST *list;
	DIRENTRY *e;
	WIN32_FIND_DATA fd;
	char dir[512];
	char path[1024];

	h = FindFirstFile(pattern, &fd);
	if (h == INVALID_HANDLE_VALUE)
		return NULL;
	strcpy(dir, pattern);
	StripFileName(dir);
	list = (DIRLIST *)med_4364b0("_EDIRLIST", sizeof(DIRLIST));
	if (!list)
		return NULL;
	list->first = NULL;
	list->last = NULL;
	list->count = 0;
	do {
		if (!strcmp(fd.cFileName, "."))
			continue;
		if (!(flags & DIRLIST_DOTDOT) && !strcmp(fd.cFileName, ".."))
			continue;
		if ((flags & DIRLIST_PATH) && dir[0]) {
			strcpy(path, dir);
			strcat(path, "\\");
			strcat(path, fd.cFileName);
		} else
			strcpy(path, fd.cFileName);
		e = AddDirEntry(list, path, flags);
		if (!e) {
			while (list->first)
				RemoveDirEntry(list->first);
			med_4365f0(list);
			return NULL;
		}
		e->size = fd.nFileSizeLow;
		e->attr = 0;
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_ARCHIVE)
			e->attr = 1;
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_COMPRESSED)
			e->attr |= 2;
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			e->attr |= 4;
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN)
			e->attr |= 8;
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_NORMAL)
			e->attr |= 0x10;
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY)
			e->attr |= 0x20;
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_SYSTEM)
			e->attr |= 0x40;
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_TEMPORARY)
			e->attr |= 0x80;
		SetDirTime(&e->created, &fd.ftCreationTime);
		SetDirTime(&e->accessed, &fd.ftLastAccessTime);
		SetDirTime(&e->written, &fd.ftLastWriteTime);
	} while (FindNextFile(h, &fd));
	FindClose(h);
	return list;
}

// 0x4218d0
void FreeDirList(DIRLIST *list)
{
	if (!list)
		return;
	while (list->first)
		RemoveDirEntry(list->first);
	med_4365f0(list);
}

// 0x421930
// A new entry, at its place in the order of the names.
DIRENTRY *AddDirEntry(DIRLIST *list, char *name, int flags)
{
	DIRENTRY *e;
	DIRENTRY *p;

	if (!list)
		return NULL;
	if (!name)
		return NULL;
	e = (DIRENTRY *)med_4364b0("_EDIRLIST_ENTRY", strlen(name) + 1 + sizeof(DIRENTRY));
	if (!e)
		return NULL;
	e->name = (char *)(e + 1);
	strcpy(e->name, name);
	e->list = list;
	p = list->first;
	if (flags & DIRLIST_NOCASE) {
		while (p && _stricmp(p->name, e->name) < 0)
			p = p->next;
	} else {
		while (p && strcmp(p->name, e->name) < 0)
			p = p->next;
	}
	if (!p) {
		e->prev = list->last;
		e->next = p;
	} else {
		e->prev = p->prev;
		e->next = p;
	}
	if (e->prev)
		e->prev->next = e;
	else
		list->first = e;
	if (e->next)
		e->next->prev = e;
	else
		list->last = e;
	list->count++;
	return e;
}
