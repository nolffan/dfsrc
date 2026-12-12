/*
 * pack.exe: the first of its two C++ files -- the CRC, the entry lists,
 * the files, the messages and the log. Usage, an empty function, is the
 * last function of this file: Init (in pack.cpp) calls it, and the
 * compiler removes a call to an empty function of the same file.
 */
#include <windows.h>
#include <winsock.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <conio.h>
#include <io.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/utime.h>

#include "pack.h"

/* The text of the first Win32 error codes, for ReportLastError. */
char g_errorText[40][256] = {
    "0  The operation completed successfully.",
    "1  Incorrect function.",
    "2  The system cannot find the file specified.",
    "3  The system cannot find the path specified. ",
    "4  The system cannot open the file.",
    "5  Access is denied. ",
    "6  The handle is invalid. ",
    "7  The storage control blocks were destroyed. ",
    "8  Not enough storage is available to process this command. ",
    "9  The storage control block address is invalid. ",
    "10 The environment is incorrect. ",
    "11 An attempt was made to load a program with an incorrect format. ",
    "12 The access code is invalid. ",
    "13 The data is invalid. ",
    "14 Not enough storage is available to complete this operation. ",
    "15 The system cannot find the drive specified. ",
    "16 The directory cannot be removed. ",
    "17 The system cannot move the file to a different disk drive. ",
    "18 There are no more files. ",
    "19 The media is write protected. ",
    "20 The system cannot find the device specified. ",
    "21 The device is not ready. ",
    "22 The device does not recognize the command. ",
    "23 Data error (cyclic redundancy check). ",
    "24 The program issued a command but the command length is incorrect. ",
    "25 The drive cannot locate a specific area or track on the disk. ",
    "26 The specified disk or diskette cannot be accessed. ",
    "27 The drive cannot find the sector requested. ",
    "28 The printer is out of paper. ",
    "29 The system cannot write to the specified device. ",
    "30 The system cannot read from the specified device. ",
    "31 A device attached to the system is not functioning. ",
    "32 The process cannot access the file because it is being used by another process. ",
    "33 The process cannot access the file because another process has locked a portion of the file. ",
    "34 The wrong diskette is in the drive.",
    "36 Too many files opened for sharing. ",
    "38 Reached the end of the file. ",
    "39 The disk is full. ",
};

HANDLE g_log = INVALID_HANDLE_VALUE;
char g_spin[] = "|/-\\";

char g_msg[256];
PackGlobals g;
void *g_buffer;
char **g_argv;
char g_printBuf[512];
CONSOLE_CURSOR_INFO g_hiddenCursor;
PFFTrailer g_trailer;
char g_version[128];
int g_argc;
CONSOLE_CURSOR_INFO g_savedCursor;
unsigned long g_crcTable[256];
unsigned long g_crc;

/* ---- the CRC-32 (MSB first, polynomial 0x04C11DB7) of each entry ------- */

// 0x401000
void CrcReset(void)
{
    g_crc = 0xffffffff;
}

// 0x401010
unsigned long CrcValue(void)
{
    return ~g_crc;
}

// 0x401020
void CrcInit(void)
{
    int i;
    int j;
    unsigned long c;

    for (i = 0; i < 256; i++) {
        c = i << 24;
        for (j = 8; j; j--) {
            if (c & 0x80000000)
                c = (c << 1) ^ 0x04c11db7;
            else
                c <<= 1;
        }
        g_crcTable[i] = c;
    }
}

// 0x401060
void CrcUpdate(unsigned char *data, unsigned long size)
{
    if (!g_crcTable[1])
        CrcInit();
    while (size--)
        g_crc = (g_crc << 8) ^ g_crcTable[*data++ ^ (g_crc >> 24)];
}

/* /ENCODE: each byte XOR the low byte of a key that turns 7 bits left
 * before each byte. */
// 0x4010b0
void Encode(unsigned char *data, unsigned long size)
{
    unsigned long i;
    unsigned long key;

    if (data) {
        key = 0x1e177ce;
        for (i = 0; i < size; i++) {
            __asm {
                xor eax, eax
                mov eax, key
                rol eax, 7
                mov key, eax
            }
            data[i] ^= (unsigned char)key;
        }
    }
}

/* ---- the entry lists --------------------------------------------------- */

// 0x401100
PackEntry *FindEntry(PackEntry **list, char *name)
{
    PackEntry *e;

    e = *list;
    if (!e)
        return NULL;
    for (; e; e = e->next)
        if (!_stricmp(e->name, name))
            return e;
    return NULL;
}

// 0x401140
PackEntry *NewEntry(PackEntry **list)
{
    PackEntry *e;

    e = (PackEntry *)malloc(sizeof(PackEntry));
    if (!e || !list)
        return NULL;
    memset(e, 0, sizeof(PackEntry));
    e->next = *list;
    if (*list)
        (*list)->prev = e;
    *list = e;
    return e;
}

/* Puts the file `path` in the list, as a new entry (state 2). An entry of
 * the same name becomes dead space, unless it is not older (and /FORCE is
 * not given): then the file is not taken. */
// 0x401190
PackEntry *QueueFile(PackEntry **list, char *path)
{
    char name[16];
    struct _stat st;
    char fname[256];
    char ext[256];
    DWORD size;
    PackEntry *old;
    PackEntry *e;

    size = GetPathSize(path);
    _splitpath(path, NULL, NULL, fname, ext);
    sprintf(name, "%s%s", fname, ext);
    old = FindEntry(list, name);
    if (_stat(path, &st) == -1)
        return NULL;
    if (!size) {
        sprintf(g_msg, "ERROR! File (%s) does not exist or has a zero file size.", path);
        Message(g_msg);
        return NULL;
    }
    if (old) {
        if (st.st_mtime <= old->time && !(g.switches & SW_FORCE))
            return NULL;
        old->state = ENTRY_DEAD;
        sprintf(old->name, "<DEAD SPACE>");
    }
    e = NewEntry(list);
    if (!e) {
        Message("ERROR! Could not allocate memory for entry.");
        return NULL;
    }
    e->size = size;
    e->time = st.st_mtime;
    e->state = ENTRY_NEW;
    return e;
}

/* Takes `e` out of the destination list and frees it; returns the entry
 * after it. */
// 0x4012b0
PackEntry *RemoveEntry(PackEntry *e)
{
    PackEntry *prev;
    PackEntry *next;

    if (!e)
        return NULL;
    prev = e->prev;
    next = e->next;
    if (next)
        next->prev = prev;
    else
        g.tail = prev;
    if (prev)
        prev->next = next;
    else
        g.head = next;
    free(e);
    return next;
}

// 0x401310
void FreeList(PackEntry **list)
{
    PackEntry *e;
    PackEntry *next;

    e = *list;
    if (e) {
        do {
            next = e->next;
            free(e);
            e = next;
        } while (e);
        *list = e;
    }
}

// 0x401340
PackEntry *GetTail(PackEntry **list)
{
    PackEntry *e;

    e = *list;
    if (!e)
        return NULL;
    while (e->next)
        e = e->next;
    return e;
}

/* Joins each run of dead space into one entry. */
// 0x401370
void MergeDeadSpace(PackEntry **tail)
{
    PackEntry *e;
    PackEntry *p;
    PackEntry *prev;
    DWORD size;

    for (e = *tail; e; e = e->prev) {
        if (e->state == ENTRY_DEAD) {
            p = e->prev;
            size = e->size;
            while (p && p->state == ENTRY_DEAD) {
                prev = p->prev;
                size += p->size;
                RemoveEntry(p);
                p = prev;
            }
            e->size = size;
        }
    }
}

/* The first dead space, from the start of the file, that `size` bytes fit
 * in. */
// 0x4013e0
PackEntry *FindDeadSpace(DWORD size)
{
    PackEntry *e;

    e = g.tail;
    if (!e)
        return e;
    for (; e; e = e->prev)
        if (e->state == ENTRY_DEAD && size <= e->size)
            return e;
    return e;
}

/* Puts entry `e` in the dead space `dead`: `dead` becomes the entry, and
 * what is left of the space a new dead entry after it. */
// 0x401410
void UseDeadSpace(PackEntry *dead, PackEntry *e)
{
    DWORD rest;
    PackEntry *n;

    if (dead->size == e->size) {
        sprintf(dead->name, e->name);
        sprintf(dead->path, e->path);
        dead->state = ENTRY_OK;
        dead->size = e->size;
        dead->time = e->time;
        dead->crc = e->crc;
        dead->file = e->file;
        e->offset = dead->offset;
        e->state = ENTRY_DONE;
        return;
    }
    if (dead->size > e->size) {
        rest = dead->size - e->size;
        sprintf(dead->name, e->name);
        sprintf(dead->path, e->path);
        dead->state = ENTRY_OK;
        dead->size = e->size;
        dead->time = e->time;
        dead->file = e->file;
        e->offset = dead->offset;
        e->state = ENTRY_DONE;
        n = (PackEntry *)malloc(sizeof(PackEntry));
        if (!n) {
            Message("ERROR! Could allocate entry memory.");
            return;
        }
        memset(n, 0, sizeof(PackEntry));
        n->state = ENTRY_DEAD;
        sprintf(n->name, "<DEAD SPACE>");
        n->next = dead;
        n->prev = dead->prev;
        dead->prev = n;
        if (n->prev)
            n->prev->next = n;
        n->size = rest;
        n->offset = dead->offset + e->size;
    }
}

/* /MC: each entry of the destination that the source does not have
 * becomes dead space. */
// 0x4015a0
void RemoveMissing(PackEntry **src, PackEntry **dst)
{
    PackEntry *d;
    PackEntry *s;
    int found;

    for (d = *dst; d; d = d->next) {
        found = 0;
        for (s = *src; s; s = s->next)
            if (!_stricmp(s->name, d->name)) {
                found = 1;
                break;
            }
        if (found)
            continue;
        if (d->state != ENTRY_DEAD) {
            sprintf(g_msg, "Removing file from destination. ");
            Message(g_msg);
            sprintf(g_msg, "Removing file (%s) from destination. ", d->name);
            Log(g_msg);
        }
        d->state = ENTRY_DEAD;
        sprintf(d->name, "<DEAD SPACE>");
    }
}

// 0x401640
void CopyEntry(PackEntry *from, PackEntry *to)
{
    PackEntry *next;
    PackEntry *prev;

    if (from && to) {
        next = to->next;
        prev = to->prev;
        *to = *from;
        to->prev = prev;
        to->next = next;
    }
}

// 0x401680
void PurgeDone(PackEntry **list)
{
    PackEntry *e;

    e = *list;
    while (e) {
        if (e->state == ENTRY_DONE)
            e = RemoveEntry(e);
        else
            e = e->next;
    }
}

/* /M, /WORK, /BATCH: the merge queue, a copy of each source entry that the
 * destination does not have, or has older. */
// 0x4016b0
void BuildMergeQueue(PackEntry **src, PackEntry **dst)
{
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    HANDLE con;
    unsigned spin;
    unsigned count;
    PackEntry *s;
    PackEntry *d;
    PackEntry *n;
    int found;

    con = GetStdHandle(STD_OUTPUT_HANDLE);
    spin = 0;
    count = 0;
    printf("pack: Building merge queue ");
    GetConsoleScreenBufferInfo(con, &csbi);
    for (s = *src; s; s = s->next) {
        if (count++ % 20 == 0) {
            SetConsoleCursorPosition(con, csbi.dwCursorPosition);
            printf("%c", g_spin[spin++ & 3]);
        }
        if (s->state == ENTRY_DEAD)
            continue;
        found = 0;
        for (d = *dst; d; d = d->next)
            if (!_stricmp(s->name, d->name)) {
                found = 1;
                break;
            }
        if (found) {
            if (s->time <= d->time)
                continue;
            sprintf(g_msg, "Removing out dated entry.");
            Log(g_msg);
            d->state = ENTRY_DEAD;
            sprintf(d->name, "<DEAD SPACE>");
        }
        n = NewEntry(&g.queue);
        if (n)
            CopyEntry(s, n);
    }
    SetConsoleCursorPosition(con, csbi.dwCursorPosition);
    printf(" ");
    printf("\n");
}

/* ---- messages ---------------------------------------------------------- */

// 0x401800
void ReportLastError(void)
{
    char buf[128];
    DWORD err;

    err = GetLastError();
    if (err) {
        SetExitCode(err);
        if (err < 40)
            sprintf(buf, "ERROR! %s.\n", g_errorText[err]);
        else
            sprintf(buf, "ERROR!  Error (%lu) has occured.\n", err);
        Message(buf);
        if (err < 40)
            sprintf(buf, "ERROR! %s", g_errorText[err]);
        else
            sprintf(buf, "ERROR!  Error (%lu) has occured.", err);
        Log(buf);
    }
}

// 0x4018a0
void Error(char *text)
{
    Message(text);
    Log(text);
    ReportLastError();
}

/* ---- files ------------------------------------------------------------- */

// 0x4018c0
int FileExists(char *path)
{
    return _access(path, 0) == 0;
}

// 0x4018e0
HANDLE OpenFile(char *path, DWORD access, DWORD share)
{
    return CreateFileA(path, access, share, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

// 0x401910
HANDLE CreateNewFile(char *path, DWORD access, DWORD share)
{
    return CreateFileA(path, access, share, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
}

// 0x401940
void CloseFile(HANDLE h)
{
    CloseHandle(h);
}

// 0x401950
DWORD ReadData(HANDLE h, void *buf, DWORD size)
{
    DWORD done;

    done = 0;
    if (!buf)
        return 0;
    ReadFile(h, buf, size, &done, NULL);
    return done;
}

// 0x401990
DWORD WriteData(HANDLE h, void *buf, DWORD size)
{
    DWORD done;

    done = 0;
    if (!buf)
        return 0;
    WriteFile(h, buf, size, &done, NULL);
    return done;
}

// 0x4019d0
DWORD Seek(HANDLE h, LONG pos, DWORD method)
{
    return SetFilePointer(h, pos, NULL, method);
}

// 0x4019f0
void Truncate(HANDLE h)
{
    SetEndOfFile(h);
}

// 0x401a00
DWORD GetHandleSize(HANDLE h)
{
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    return GetFileSize(h, NULL);
}

// 0x401a20
DWORD GetPathSize(char *path)
{
    HANDLE h;
    DWORD size;

    h = OpenFile(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    size = GetFileSize(h, NULL);
    CloseFile(h);
    return size;
}

/* ---- the log file (switch 0x10000, which no switch sets) --------------- */

// 0x401a60
void CloseLog(void)
{
    CloseFile(g_log);
}

// 0x401a70
void Log(char *text)
{
    char buf[128];

    if (g_log != INVALID_HANDLE_VALUE && (g.switches & SW_LOG)) {
        sprintf(buf, "%s%c%c", text, '\r', '\n');
        WriteData(g_log, buf, strlen(buf));
    }
}

// 0x401ae0
void OpenLog(char *name)
{
    char *dot;

    CloseLog();
    if (!(g.switches & SW_LOG))
        return;
    sprintf(g.logName, "%s", name);
    dot = strrchr(g.logName, '.');
    if (dot)
        *dot = 0;
    strcat(g.logName, ".log");
    g_log = CreateNewFile(g.logName, GENERIC_WRITE, 0);
    sprintf(g_msg, "PACK Resource Management Utility  version %s", g_version);
    Log(g_msg);
    sprintf(g_msg, "SWITCHES:%d", g.switches);
    Log(g_msg);
}

// 0x401ba0
void ParseSwitches(void)
{
    int i;

    for (i = 0; i < g_argc; i++) {
        if (!_stricmp(g_argv[i], "/FORCE"))
            g.switches |= SW_FORCE;
        else if (!_stricmp(g_argv[i], "/ENCODE"))
            g.switches |= SW_ENCODE;
        else if (!_stricmp(g_argv[i], "/WORK"))
            g.switches |= SW_WORK;
        else if (!_stricmp(g_argv[i], "/DUMP"))
            g.switches |= SW_DUMP;
        else if (!_stricmp(g_argv[i], "/BATCH"))
            g.switches |= SW_BATCH;
        else if (!_stricmp(g_argv[i], "/MC"))
            g.switches |= SW_MERGECLEAN;
        else if (!_stricmp(g_argv[i], "/M"))
            g.switches |= SW_MERGE;
        else if (!_stricmp(g_argv[i], "/OPT") || !_stricmp(g_argv[i], "/COMPACT"))
            g.switches |= SW_OPTIMIZE;
    }
}

// 0x401d20
DWORD GetEndOffset(void)
{
    return g.endOffset;
}

// 0x401d30
void SetEndOffset(DWORD offset)
{
    g.endOffset = offset;
}

// 0x401d40
void UpdateTail(void)
{
    g.tail = GetTail(&g.head);
}

// 0x401d60
void ReadPFF(HANDLE h, PackEntry **list)
{
    ReadHeader(h, h == g.dst ? &g.dstHdr : &g.srcHdr);
    ReadTable(h, list, h == g.dst ? &g.dstHdr : &g.srcHdr);
    if (h == g.dst)
        SetEndOffset(g.dstHdr.tableOffset);
    UpdateTail();
}

// 0x401dd0
void Message(char *text)
{
    sprintf(g_printBuf, "pack: %s\n", text);
    printf(g_printBuf);
}

// 0x401e00
void SetExitCode(int code)
{
    g.exitCode = code;
}

// 0x401e10
void StripNewlines(char *s)
{
    unsigned i;

    if (s) {
        for (i = 0; i < strlen(s); i++)
            if (s[i] == '\r' || s[i] == '\n')
                s[i] = 0;
    }
}

/* At the end of each run: when the PFF has a "pack.cd" entry, it names a
 * file whose first two characters are a drive; a line goes to that
 * drive's dkdb\pack.dk with the PFF, the switches, the tries it took, the
 * address of this machine and the time. */
// 0x401e60
void LogRun(void)
{
    char drive[4];
    char eol[4];
    DWORD delay;
    time_t now;
    char path[128];
    PackEntry *e;
    char *buf;
    HANDLE h;
    struct tm *t;
    int tries;

    tries = 5;
    delay = 1000;
    eol[0] = '\r';
    eol[1] = '\n';
    eol[2] = 0;
    e = FindEntry(&g.head, "pack.cd");
    if (!e)
        return;
    buf = (char *)malloc(e->size + 1);
    if (!buf)
        return;
    Seek(g.dst, e->offset, FILE_BEGIN);
    ReadData(g.dst, buf, e->size);
    StripNewlines(buf);
    h = OpenFile(buf, GENERIC_READ, 0);
    free(buf);
    if (h == INVALID_HANDLE_VALUE)
        return;
    memset(drive, 0, 3);
    ReadData(h, drive, 2);
    CloseFile(h);
    StripNewlines(drive);
    sprintf(path, "%s\\dkdb\\pack.dk", drive);
    if (!FileExists(path))
        return;
    do {
        h = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                        FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE)
            goto opened;
        tries--;
        Sleep(delay);
        delay <<= 1;
    } while (tries);
    return;
opened:
    Seek(h, 0, FILE_END);
    time(&now);
    t = localtime(&now);
    if (t)
        sprintf(g_msg, "(%s) f:%d r:%d IP:%d.%d.%d.%d %s", g.dstName, g.switches, 5 - tries,
                g_trailer.ip[0], g_trailer.ip[1], g_trailer.ip[2], g_trailer.ip[3], asctime(t));
    StripNewlines(g_msg);
    strcat(g_msg, eol);
    WriteData(h, g_msg, strlen(g_msg));
    CloseFile(h);
}

/* At the end of each run: when the PFF has a "packform.lst" entry, a list
 * of files separated by ';', the PFF's trailer is written over (or after)
 * the trailer of each of those files, and the file keeps its times. */
// 0x402090
void StampFiles(void)
{
    char delim[2] = ";";
    char *list;
    struct _utimbuf times;
    PFFTrailer trailer;
    struct _stat st;
    PackEntry *e;
    char *copy;
    char *name;
    HANDLE h;
    DWORD size;

    e = FindEntry(&g.head, "packform.lst");
    if (!e)
        return;
    list = (char *)malloc(e->size + 1);
    if (!list)
        return;
    memset(list, 0, e->size + 1);
    copy = (char *)malloc(e->size + 1);
    if (!copy) {
        free(list);
        return;
    }
    memset(copy, 0, e->size + 1);
    Seek(g.dst, e->offset, FILE_BEGIN);
    ReadData(g.dst, list, e->size);
    strncpy(copy, list, e->size);
    for (name = strtok(copy, delim); name; name = strtok(NULL, delim)) {
        StripNewlines(name);
        if (_stat(name, &st) == -1)
            continue;
        h = OpenFile(name, GENERIC_READ | GENERIC_WRITE, 0);
        if (h == INVALID_HANDLE_VALUE)
            continue;
        size = GetHandleSize(h);
        if (Seek(h, -12, FILE_END) == size - 12 && ReadData(h, &trailer, 12) == 12) {
            if (trailer.tag == PFF_TRAILER_TAG)
                Seek(h, -12, FILE_END);
            else
                Seek(h, 0, FILE_END);
            WriteData(h, &g_trailer, 12);
        }
        CloseFile(h);
        times.actime = st.st_atime;
        times.modtime = st.st_mtime;
        _utime(name, &times);
    }
    free(list);
    free(copy);
}

// 0x402270
void Cleanup(void)
{
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &g_savedCursor);
    LogRun();
    StampFiles();
    if (g.src)
        CloseFile(g.src);
    if (g.dst)
        CloseFile(g.dst);
    FreeList(&g.head);
    FreeList(&g.srcList);
    FreeList(&g.queue);
    if (g_buffer)
        free(g_buffer);
    if (g.exitCode) {
        sprintf(g_msg, "EXIT CODE: %d", g.exitCode);
        Log(g_msg);
    }
    CloseLog();
}

// 0x402310
void Quit(void)
{
    Cleanup();
    exit(g.exitCode);
}

// 0x402330
void Usage(void)
{
}
