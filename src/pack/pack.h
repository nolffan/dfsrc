/*
 * pack.exe: the data and functions its two source files share.
 */
#ifndef PACK_H
#define PACK_H

#define PACK_VERSION    "3.0.55"
#define PACK_DATE       "Aug 22 2003"   /* __DATE__ of the retail build */

#define BUFFER_SIZE     0x20000         /* the copy buffer */

/* g.switches */
#define SW_OPTIMIZE     0x00001         /* /OPT, /COMPACT */
#define SW_MERGE        0x00010         /* /M <source.pff> */
#define SW_MERGECLEAN   0x00020         /* /MC <source.pff> */
#define SW_WORK         0x00100         /* /WORK: update.lst */
#define SW_ENCODE       0x00200         /* /ENCODE */
#define SW_FORCE        0x00800         /* /FORCE */
#define SW_BATCH        0x01000         /* /BATCH: update.bat */
#define SW_DUMP         0x02000         /* /DUMP: update.dmp */
#define SW_LOG          0x10000         /* the .log file; no switch sets it */

/* PackEntry::state, and PFFEntry::state in the file */
#define ENTRY_OK        0               /* data in the file */
#define ENTRY_DEAD      1               /* free space ("<DEAD SPACE>") */
#define ENTRY_NEW       2               /* a file to add */
#define ENTRY_DONE      4               /* to take out of the list */

#define PFF_SIGNATURE   0x33464650      /* "PFF3" */
#define PFF_TRAILER_TAG 0x474e494b      /* "KING" */

/* The header at the start of the file. */
struct PFFHeader {
    DWORD headerSize;                   /* 20 */
    DWORD signature;                    /* PFF_SIGNATURE */
    DWORD count;                        /* entries in the table */
    DWORD entrySize;                    /* 36 */
    DWORD tableOffset;
};

/* An entry of the table. */
struct PFFEntry {
    DWORD state;                        /* 0 before PFF3 */
    DWORD offset;
    DWORD size;
    long time;
    char name[16];
    DWORD crc;
};

/* After the table: the address of the machine that wrote the file, and
 * the address again if it is NovaLogic's (65.211.238.x). */
struct PFFTrailer {
    unsigned char ip[4];
    unsigned char novaIp[4];
    DWORD tag;                          /* PFF_TRAILER_TAG */
};

struct PackEntry {
    char name[256];
    char path[256];
    DWORD unused;
    DWORD size;
    long time;
    int state;
    DWORD crc;
    DWORD offset;
    HANDLE file;
    PackEntry *next;                    /* towards the end of the file */
    PackEntry *prev;
};

struct PackGlobals {
    int switches;
    DWORD unused;
    PackEntry *tail;                    /* the destination's first entry in the file */
    PackEntry *srcList;
    PackEntry *head;                    /* the destination's entries */
    PackEntry *queue;                   /* the merge queue */
    HANDLE src;
    HANDLE dst;
    int exitCode;
    DWORD endOffset;                    /* where the next entry's data goes */
    char dstName[512];
    char srcName[512];
    char logName[512];
    PFFHeader dstHdr;
    PFFHeader srcHdr;
};

extern char g_errorText[40][256];
extern HANDLE g_log;
extern char g_spin[];
extern char g_msg[256];
extern PackGlobals g;
extern void *g_buffer;
extern char **g_argv;
extern char g_printBuf[512];
extern CONSOLE_CURSOR_INFO g_hiddenCursor;
extern PFFTrailer g_trailer;
extern char g_version[128];
extern int g_argc;
extern CONSOLE_CURSOR_INFO g_savedCursor;

/* pack.cpp */
void CrcReset(void);
unsigned long CrcValue(void);
void CrcInit(void);
void CrcUpdate(unsigned char *data, unsigned long size);
void Encode(unsigned char *data, unsigned long size);
PackEntry *FindEntry(PackEntry **list, char *name);
PackEntry *NewEntry(PackEntry **list);
PackEntry *QueueFile(PackEntry **list, char *path);
PackEntry *RemoveEntry(PackEntry *e);
void FreeList(PackEntry **list);
PackEntry *GetTail(PackEntry **list);
void MergeDeadSpace(PackEntry **tail);
PackEntry *FindDeadSpace(DWORD size);
void UseDeadSpace(PackEntry *dead, PackEntry *e);
void RemoveMissing(PackEntry **src, PackEntry **dst);
void CopyEntry(PackEntry *from, PackEntry *to);
void PurgeDone(PackEntry **list);
void BuildMergeQueue(PackEntry **src, PackEntry **dst);
void ReportLastError(void);
void Error(char *text);
int FileExists(char *path);
HANDLE OpenFile(char *path, DWORD access, DWORD share);
HANDLE CreateNewFile(char *path, DWORD access, DWORD share);
void CloseFile(HANDLE h);
DWORD ReadData(HANDLE h, void *buf, DWORD size);
DWORD WriteData(HANDLE h, void *buf, DWORD size);
DWORD Seek(HANDLE h, LONG pos, DWORD method);
void Truncate(HANDLE h);
DWORD GetHandleSize(HANDLE h);
DWORD GetPathSize(char *path);
void CloseLog(void);
void Log(char *text);
void OpenLog(char *name);
void ParseSwitches(void);
DWORD GetEndOffset(void);
void SetEndOffset(DWORD offset);
void UpdateTail(void);
void ReadPFF(HANDLE h, PackEntry **list);
void Message(char *text);
void SetExitCode(int code);
void StripNewlines(char *s);
void Cleanup(void);
void Quit(void);
void Usage(void);
void WritePFF(void);

/* pff.cpp */
int ReadHeader(HANDLE h, PFFHeader *hdr);
int WriteHeader(HANDLE h, PFFHeader *hdr);
int ReadTable(HANDLE h, PackEntry **list, PFFHeader *hdr);
unsigned long GetLocalAddress(void);
void AddFile(PackEntry *e, HANDLE src, HANDLE dst, PackEntry **list);
void Merge(PackEntry **src, PackEntry **dst, HANDLE hsrc, HANDLE hdst);
void MergeClean(PackEntry **src, PackEntry **dst, HANDLE hsrc, HANDLE hdst);
void Optimize(HANDLE h, PackEntry **tail, PFFHeader *hdr);
void WriteUpdateList(void);
void WriteUpdateBatch(void);
void DumpTable(PackEntry **tail, PFFHeader *hdr, int argc, char **argv);
HANDLE OpenPFF(char *path, DWORD access, DWORD share);
DWORD WriteEntries(HANDLE h, PackEntry **tail, PFFHeader *hdr);
int WriteTable(HANDLE h, PackEntry **tail, PFFHeader *hdr);

#endif
