/*
 * pack.exe -- NovaLogic's PFF packer ("PACK Resource Management Utility",
 * version 3.0.55, 22 August 2003), one of the Team Sabre mod tools.
 * Reconstructed for dfsrc.
 *
 *   pack <file.pff> [switches] [+]<files> [-<files>] ...
 *
 * A PFF file is a 20-byte header (PFFHeader), the data of each entry, the
 * entry table (one PFFEntry of 36 bytes each) and a 12-byte trailer
 * (PFFTrailer). The program keeps the entries of the destination file in a
 * doubly-linked list: new entries go to the front, so the list from its
 * tail back to its head is the order of the table in the file.
 *
 * Visual C++ .NET 2002 (cl 13.00.9466), /O2, the static C runtime.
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

/* The wildcards of a '-' argument: '*' any characters, '?' one, '#' a
 * digit, '@' a letter, '+' one or more; the rest without regard to case. */
// 0x402340
int Match(char *s, char *pat)
{
    for (;;) {
        if (!s && !pat)
            return 1;
        if (!*pat)
            return *s == 0;
        if (*pat == '*') {
            if (!*++pat)
                return 1;
            while (*s) {
                if (Match(s, pat))
                    return 1;
                s++;
            }
            continue;
        }
        if (!*s)
            return 0;
        if (*pat == '?') {
            pat++;
            s++;
            continue;
        }
        if (*pat == '#') {
            if (*s < '0' || *s > '9')
                return 0;
            pat++;
            s++;
            continue;
        }
        if (*pat == '@') {
            if (*s < 'A')
                return 0;
            if (*s <= 'Z') {
                pat++;
                s++;
                continue;
            }
            if (*s < 'a' || *s > 'z')
                return 0;
            pat++;
            s++;
            continue;
        }
        if (*pat == '+') {
            pat++;
            s++;
            while (*s) {
                if (Match(s, pat))
                    return 1;
                s++;
            }
            continue;
        }
        if (tolower(*s) != tolower(*pat))
            return 0;
        pat++;
        s++;
    }
}

// 0x402460
int MatchName(char *pat, char *name)
{
    return Match(name, pat);
}

// 0x402480
int Init(void)
{
    memset(&g, 0, sizeof(g));
    CrcInit();
    GetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &g_savedCursor);
    g_hiddenCursor = g_savedCursor;
    g_hiddenCursor.bVisible = FALSE;
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &g_hiddenCursor);
    printf("PACK Resource Management Utility  version %s\n", g_version);
    printf("Copr. 1999-2003 NovaLogic, Inc.  All rights reserved.\n");
    if (g_argc <= 1) {
        Usage();
        Quit();
    }
    g_buffer = malloc(BUFFER_SIZE);
    if (!g_buffer) {
        Error("ERROR! Could not allocate memory buffer.");
        SetExitCode(1);
        Quit();
    }
    return 1;
}

// 0x402550
void WritePFF(void)
{
    if (g.dst != INVALID_HANDLE_VALUE) {
        PurgeDone(&g.head);
        UpdateTail();
        WriteTable(g.dst, &g.tail, &g.dstHdr);
        WriteHeader(g.dst, &g.dstHdr);
    }
}

// 0x4025a0
void OpenDestination(void)
{
    char ext[128];
    char fname[128];
    DWORD access;
    DWORD share;

    share = 0;
    access = GENERIC_READ | GENERIC_WRITE;
    if ((g.switches & 0x4e) || (g.switches & 0xf100)) {
        access = GENERIC_READ;
        share = FILE_SHARE_READ;
    }
    sprintf(g.dstName, g_argv[1]);
    _splitpath(g.dstName, NULL, NULL, fname, ext);
    if (!ext[0])
        strcat(g.dstName, ".PFF");
    if (!FileExists(g.dstName) && access == GENERIC_READ) {
        sprintf(g_msg, "ERROR! Destination file (%s) could not be opened.", g.dstName);
        Error(g_msg);
        SetExitCode(1);
        Quit();
    }
    g.dst = OpenPFF(g.dstName, access, share);
    if (g.dst == INVALID_HANDLE_VALUE) {
        sprintf(g_msg, "ERROR! Destination file (%s) could not be opened.", g.dstName);
        Error(g_msg);
        SetExitCode(1);
        Quit();
    }
    if (g.switches & SW_LOG)
        OpenLog(g.dstName);
    sprintf(g_msg, "DST File (%s) HANDLE:%d", g.dstName, g.dst);
    Log(g_msg);
    ReadPFF(g.dst, &g.head);
    UpdateTail();
    MergeDeadSpace(&g.tail);
}

// 0x402720
void OpenSource(void)
{
    char ext[128];
    char fname[128];

    if ((g.switches & 0x1100) || (g.switches & 0x30)) {
        sprintf(g.srcName, g_argv[2]);
        _splitpath(g.srcName, NULL, NULL, fname, ext);
        if (!ext[0]) {
            strcat(g.srcName, ".PFF");
            if (!FileExists(g.srcName)) {
                sprintf(g_msg, "ERROR! Source file (%s) not found.", g.srcName);
                Error(g_msg);
                SetExitCode(1);
                Quit();
            }
        }
        g.src = OpenPFF(g.srcName, GENERIC_READ, FILE_SHARE_READ);
        if (g.src == INVALID_HANDLE_VALUE) {
            sprintf(g_msg, "ERROR! Source file (%s) could not be opened.", g.srcName);
            Error(g_msg);
            SetExitCode(1);
            Quit();
        }
        sprintf(g_msg, "SRC File (%s) HANDLE:%d", g.srcName, g.src);
        Log(g_msg);
        ReadPFF(g.src, &g.srcList);
    }
}

/* A '-' argument: each entry whose name matches becomes dead space. */
// 0x402860
void RemoveFiles(char *spec)
{
    char name[16];
    char pattern[128];
    char fname[256];
    char ext[256];
    PackEntry *e;

    e = g.head;
    _splitpath(spec, NULL, NULL, fname, ext);
    sprintf(name, "%s%s", fname, ext);
    while (e && spec) {
        sprintf(pattern, "%s", name);
        if (MatchName(pattern, e->name)) {
            sprintf(g_msg, "Removing file from PFF.");
            Message(g_msg);
            e->state = ENTRY_DEAD;
            sprintf(e->name, "<DEAD SPACE>");
            sprintf(g_msg, "Removing file '%s'.", e->name);
            Log(g_msg);
        }
        e = e->next;
    }
}

/* A file argument (wildcards allowed; '+' before it is the same, '-'
 * removes): each file found goes in the process queue. */
// 0x402950
void AddFiles(char *spec)
{
    char drive[4];
    WIN32_FIND_DATAA fd;
    char path[MAX_PATH];
    char dir[256];
    HANDLE find;
    PackEntry *e;

    if (*spec == '-') {
        RemoveFiles(spec + 1);
        return;
    }
    if (*spec == '+')
        spec++;
    sprintf(path, "%s", spec);
    _splitpath(path, drive, dir, NULL, NULL);
    find = FindFirstFileA(spec, &fd);
    if (find == INVALID_HANDLE_VALUE)
        return;
    do {
        if (!_stricmp(fd.cFileName, ".") || !_stricmp(fd.cFileName, "..")
            || !_stricmp(fd.cFileName, g.dstName)
            || (g.src && !_stricmp(fd.cFileName, g.srcName))
            || fd.dwFileAttributes == FILE_ATTRIBUTE_DIRECTORY)
            continue;
        if (strlen(fd.cFileName) > 15) {
            sprintf(g_msg, "ERROR: %s exceeds the %d character filename limit.", fd.cFileName, 15);
            Error(g_msg);
            sprintf(g_msg, "[Hit a Key to Continue]");
            Message(g_msg);
            while (!_getche())
                ;
            continue;
        }
        sprintf(path, "%s%s%s", drive, dir, fd.cFileName);
        sprintf(g_msg, "Placing file in the process queue.");
        Message(g_msg);
        e = QueueFile(&g.head, path);
        if (e) {
            sprintf(e->name, fd.cFileName);
            sprintf(e->path, "%s%s%s", drive, dir, fd.cFileName);
        }
    } while (FindNextFileA(find, &fd));
    FindClose(find);
}

// 0x402b60
void AddArguments(int argc, char **argv)
{
    int i;
    PackEntry *e;

    for (i = 2; i < argc; i++)
        if (!g.src && !strstr(argv[i], "/"))
            AddFiles(argv[i]);
    UpdateTail();
    for (e = g.tail; e; e = e->prev)
        if (e->state == ENTRY_NEW)
            AddFile(e, INVALID_HANDLE_VALUE, g.dst, &g.head);
}

// 0x402be0
void RunSwitches(void)
{
    if (g.switches & SW_OPTIMIZE) {
        UpdateTail();
        Optimize(g.dst, &g.tail, &g.dstHdr);
        WritePFF();
        Quit();
    }
    if (g.switches & SW_DUMP) {
        DumpTable(&g.tail, &g.dstHdr, g_argc, g_argv);
        Quit();
    }
    if (g.switches & SW_WORK) {
        UpdateTail();
        WriteUpdateList();
        Quit();
    }
    if (g.switches & SW_BATCH) {
        UpdateTail();
        WriteUpdateBatch();
        Quit();
    }
    if (g.switches & SW_MERGE) {
        Merge(&g.srcList, &g.head, g.src, g.dst);
        WritePFF();
        Quit();
    }
    if (g.switches & SW_MERGECLEAN) {
        MergeClean(&g.srcList, &g.head, g.src, g.dst);
        WritePFF();
        Quit();
    }
}

// 0x402ce0
int main(int argc, char **argv)
{
    sprintf(g_version, "%sp %s", PACK_VERSION, PACK_DATE);
    g_argc = argc;
    g_argv = argv;
    Init();
    ParseSwitches();
    OpenDestination();
    OpenSource();
    RunSwitches();
    AddArguments(argc, argv);
    WritePFF();
    SetExitCode(g.exitCode);
    Quit();
    return 0;
}

/* ---- the PFF file: its header, its entry table and trailer, and the
 * copy of each entry's data. ------------------------------------------- */

// 0x402d50
int ReadHeader(HANDLE h, PFFHeader *hdr)
{
    if (Seek(h, 0, FILE_BEGIN)) {
        Error("ERROR! Could not reset file pointer to front of file.");
        SetExitCode(1);
        Quit();
    }
    if (ReadData(h, hdr, sizeof(PFFHeader)) != sizeof(PFFHeader)) {
        Error("ERROR! A read failure occured while reading header.");
        SetExitCode(1);
        Quit();
    }
    if (!hdr->tableOffset) {
        Error("ERROR! Header indicates table offset at location 0.");
        SetExitCode(1);
        Quit();
    }
    return 1;
}

// 0x402de0
int WriteHeader(HANDLE h, PFFHeader *hdr)
{
    hdr->signature = PFF_SIGNATURE;
    hdr->entrySize = sizeof(PFFEntry);
    if (Seek(h, 0, FILE_BEGIN)) {
        Error("ERROR! Could not reset file pointer to front of file.");
        SetExitCode(1);
        Quit();
    }
    if (WriteData(h, hdr, sizeof(PFFHeader)) != sizeof(PFFHeader)) {
        Error("ERROR! A write failure occured while writing header.");
        SetExitCode(1);
        Quit();
    }
    return 1;
}

// 0x402e60
int ReadTable(HANDLE h, PackEntry **list, PFFHeader *hdr)
{
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    PFFEntry entry;
    HANDLE con;
    unsigned spin;
    unsigned count;
    DWORD n;
    PackEntry *e;

    con = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!hdr)
        return 0;
    if (h == g.dst) {
        Seek(h, -12, FILE_END);
        if (ReadData(h, &g_trailer, 12) != 12) {
            printf("\n");
            Error("ERROR! A read failure occured while reading entry table addendum.");
            SetExitCode(1);
            Quit();
        }
        if (g_trailer.tag != PFF_TRAILER_TAG)
            memset(&g_trailer, 0, sizeof(g_trailer));
    }
    if (Seek(h, hdr->tableOffset, FILE_BEGIN) != hdr->tableOffset) {
        Error("ERROR! Could not seek to table entries.");
        SetExitCode(1);
        Quit();
    }
    printf("pack: Reading entry table ");
    Log("pack: Reading entry table.");
    GetConsoleScreenBufferInfo(con, &csbi);
    spin = 0;
    count = 0;
    for (n = hdr->count; n; n--) {
        if (count++ % 20 == 0) {
            SetConsoleCursorPosition(con, csbi.dwCursorPosition);
            printf("%c", g_spin[spin++ & 3]);
        }
        e = NewEntry(list);
        if (!e)
            continue;
        memset(&entry, 0, sizeof(entry));
        if (ReadData(h, &entry, hdr->entrySize) != hdr->entrySize) {
            printf("\n");
            Error("ERROR! A read failure occured while reading entry table.");
            SetExitCode(1);
            Quit();
        }
        if (hdr->signature < PFF_SIGNATURE)
            entry.state = 0;
        e->state = entry.state;
        e->size = entry.size;
        e->time = entry.time;
        e->crc = entry.crc;
        e->offset = entry.offset;
        e->file = h;
        strncpy(e->name, entry.name, 15);
    }
    SetConsoleCursorPosition(con, csbi.dwCursorPosition);
    printf(" ");
    printf("\n");
    return 1;
}

/* The IPv4 address of this machine, as gethostbyname gives it; 0 when
 * there is none. */
// 0x4030a0
unsigned long GetLocalAddress(void)
{
    char host[128];
    WSADATA wsa;
    unsigned long addr;
    struct hostent *he;

    addr = 0;
    if (WSAStartup(0x101, &wsa))
        return 0;
    if (gethostname(host, sizeof(host)) != SOCKET_ERROR) {
        he = gethostbyname(host);
        if (he)
            addr = *(unsigned long *)he->h_addr_list[0];
    }
    if (WSACleanup())
        return 0;
    return addr;
}

/* Copies entry `e` into the destination: from `src` at its offset, or
 * from its file when `src` is INVALID_HANDLE_VALUE. It goes in the first
 * dead space it fits in, or at the end of the data. */
// 0x403110
void AddFile(PackEntry *e, HANDLE src, HANDLE dst, PackEntry **list)
{
    BOOL opened;
    DWORD left;
    DWORD rpos;
    DWORD wpos;
    DWORD got;
    DWORD put;
    PackEntry *dead;

    opened = FALSE;
    if (!e)
        return;
    if (dst == INVALID_HANDLE_VALUE) {
        e->state = ENTRY_DONE;
        return;
    }
    if (src == INVALID_HANDLE_VALUE) {
        src = OpenFile(e->path, GENERIC_READ, FILE_SHARE_READ);
        if (src == INVALID_HANDLE_VALUE) {
            sprintf(g_msg, "ERROR! Failed to open %s for reading.  Skipping.", e->name);
            Error(g_msg);
            e->state = ENTRY_DONE;
            return;
        }
        opened = TRUE;
    } else if (Seek(src, e->offset, FILE_BEGIN) != e->offset) {
        printf("\n");
        Error("ERROR! Could not seek to entry offset.");
        e->state = ENTRY_DONE;
        return;
    }
    left = e->size;
    e->state = ENTRY_OK;
    rpos = opened ? 0 : e->offset;
    dead = FindDeadSpace(left);
    if (!dead) {
        e->offset = GetEndOffset();
        SetEndOffset(e->size + e->offset);
    } else
        UseDeadSpace(dead, e);
    wpos = e->offset;
    printf("pack: Adding file to PFF.");
    sprintf(g_msg, "pack: Adding file %s", e->name);
    Log(g_msg);
    CrcReset();
    while (left) {
        if (Seek(src, rpos, FILE_BEGIN) != rpos)
            goto seek_failed;
        got = ReadData(src, g_buffer, left > BUFFER_SIZE ? BUFFER_SIZE : left);
        if (g.switches & SW_ENCODE)
            Encode((unsigned char *)g_buffer, got);
        CrcUpdate((unsigned char *)g_buffer, got);
        if (Seek(dst, wpos, FILE_BEGIN) != wpos)
            goto seek_failed;
        put = WriteData(dst, g_buffer, got);
        if (!got || !put) {
            printf("\n");
            Error("ERROR! Read/Write size was zero. Possible disk full.");
            e->state = ENTRY_DONE;
            goto done;
        }
        if (got != put) {
            printf("\n");
            Error("ERROR! Read/Write values not the same!.");
            e->state = ENTRY_DONE;
            goto done;
        }
        rpos += got;
        wpos += put;
        left -= put;
        printf(".");
    }
    printf(".OK\n");
    e->crc = CrcValue();
    if (dead)
        dead->crc = e->crc;
    goto done;
seek_failed:
    printf("\n");
    Error("ERROR! Could not seek to entry offset.");
    e->state = ENTRY_DONE;
done:
    if (opened)
        CloseFile(src);
}

/* /M: the merge queue goes into the destination. */
// 0x4033c0
void Merge(PackEntry **src, PackEntry **dst, HANDLE hsrc, HANDLE hdst)
{
    PackEntry *e;
    PackEntry *n;

    BuildMergeQueue(&g.srcList, &g.head);
    MergeDeadSpace(&g.head);
    e = g.queue;
    while (e) {
        AddFile(e, g.src, g.dst, &g.head);
        if (e->state == ENTRY_DONE) {
            e = e->next;
            continue;
        }
        n = NewEntry(&g.head);
        if (n) {
            CopyEntry(e, n);
            e->state = ENTRY_DONE;
        }
        e = e->next;
        Sleep(0);
    }
}

/* /MC: as /M, and what the source does not have is taken out first. */
// 0x403460
void MergeClean(PackEntry **src, PackEntry **dst, HANDLE hsrc, HANDLE hdst)
{
    RemoveMissing(&g.srcList, &g.head);
    Merge(src, dst, hsrc, hdst);
}

/* /OPT: moves each entry down over the dead space before it. */
// 0x403480
void Optimize(HANDLE h, PackEntry **tail, PFFHeader *hdr)
{
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    PackEntry *e;
    PackEntry *prev;
    HANDLE con;
    DWORD wpos;
    DWORD next;
    DWORD rpos;
    DWORD left;
    DWORD got;
    DWORD put;
    unsigned count;

    e = *tail;
    wpos = sizeof(PFFHeader);
    next = sizeof(PFFHeader);
    con = GetStdHandle(STD_OUTPUT_HANDLE);
    printf("pack: Optimizing ");
    Log("Optimizing.");
    GetConsoleScreenBufferInfo(con, &csbi);
    count = 0;
    while (e) {
        count++;
        SetConsoleCursorPosition(con, csbi.dwCursorPosition);
        printf("(%3.2f%% PFF)", (float)count / (float)g.dstHdr.count * 100.0f);
        if (e->state == ENTRY_DEAD) {
            prev = e->prev;
            RemoveEntry(e);
            e = prev;
            continue;
        }
        if (e->offset != wpos) {
            left = e->size;
            rpos = e->offset;
            while (left) {
                if (Seek(g.dst, rpos, FILE_BEGIN) != rpos) {
                    printf("\n");
                    sprintf(g_msg, "ERROR! Could not seek to entry (%s) read offset.", e->name);
                    Error(g_msg);
                    e->state = ENTRY_DONE;
                    e = e->prev;
                    continue;
                }
                got = ReadData(g.dst, g_buffer, left > BUFFER_SIZE ? BUFFER_SIZE : left);
                if (Seek(g.dst, wpos, FILE_BEGIN) != wpos) {
                    printf("\n");
                    sprintf(g_msg, "ERROR! Could not seek to entry (%s) write offset.", e->name);
                    Error(g_msg);
                    e->state = ENTRY_DONE;
                    e = e->prev;
                    continue;
                }
                put = WriteData(g.dst, g_buffer, got);
                if (put != got) {
                    printf("\n");
                    sprintf(g_msg, "ERROR! A write failure has occured on entry (%s).", e->name);
                    Error(g_msg);
                    e->state = ENTRY_DONE;
                    e = e->prev;
                    continue;
                }
                rpos += got;
                left -= put;
                wpos += put;
            }
            e->offset = next;
            wpos = next;
        }
        wpos += e->size;
        e = e->prev;
        next = wpos;
    }
    SetEndOffset(wpos);
    SetConsoleCursorPosition(con, csbi.dwCursorPosition);
    printf("DONE!                                                                            \n");
    Log("Optimized.");
}

/* /WORK: update.lst, the files of the merge queue. */
// 0x403700
void WriteUpdateList(void)
{
    char line[80];
    PackEntry *e;
    HANDLE h;

    BuildMergeQueue(&g.srcList, &g.head);
    e = g.queue;
    Message("Creating file 'update.lst'.");
    Log("Creating file 'update.lst'.");
    h = CreateNewFile("update.lst", GENERIC_WRITE, 0);
    if (h) {
        memset(line, 0, sizeof(line));
        sprintf(line, "[ADD]%c%c", '\r', '\n');
        WriteData(h, line, strlen(line));
        for (; e; e = e->next) {
            memset(line, 0, sizeof(line));
            sprintf(line, "FILE=%s,%lu,%lu%c%c", _strupr(e->name), e->time, e->size, '\r', '\n');
            WriteData(h, line, strlen(line));
        }
        CloseFile(h);
    }
}

/* /BATCH: update.bat, a "process" call for each file of the merge queue. */
// 0x403820
void WriteUpdateBatch(void)
{
    char line[80];
    PackEntry *e;
    HANDLE h;

    BuildMergeQueue(&g.srcList, &g.head);
    e = g.queue;
    Message("Creating file 'update.bat'.");
    Log("Creating file 'update.bat'.");
    h = CreateNewFile("update.bat", GENERIC_WRITE, 0);
    if (h) {
        for (; e; e = e->next) {
            memset(line, 0, sizeof(line));
            sprintf(line, "CALL process %s %s %%1 %%2 %c%c", _strupr(g.srcName), _strupr(e->name),
                    '\r', '\n');
            WriteData(h, line, strlen(line));
        }
        CloseFile(h);
    }
}

/* /DUMP: update.dmp, the entries of the PFF. */
// 0x4038f0
void DumpTable(PackEntry **tail, PFFHeader *hdr, int argc, char **argv)
{
    char line[80];
    PackEntry *e;
    HANDLE h;

    e = *tail;
    Message("Creating file 'update.dmp'.");
    Log("Creating file 'update.dmp'.");
    h = CreateNewFile("update.dmp", GENERIC_WRITE, 0);
    if (h) {
        memset(line, 0, sizeof(line));
        sprintf(line, "[PFF]%c%c", '\r', '\n');
        WriteData(h, line, strlen(line));
        for (; e; e = e->prev) {
            if (e->state == ENTRY_DEAD)
                continue;
            memset(line, 0, sizeof(line));
            sprintf(line, "ENTRY=%s,%lu,%lu%c%c", _strupr(e->name), e->time, e->size, '\r', '\n');
            WriteData(h, line, strlen(line));
        }
        CloseFile(h);
    }
}

/* Opens a PFF; to write, makes an empty one when there is none. */
// 0x403a10
HANDLE OpenPFF(char *path, DWORD access, DWORD share)
{
    PFFHeader hdr;
    HANDLE h;

    h = OpenFile(path, access, share);
    if (h == INVALID_HANDLE_VALUE && (access & GENERIC_WRITE)) {
        h = CreateNewFile(path, access, share);
        if (h != INVALID_HANDLE_VALUE) {
            memset(&hdr, 0, sizeof(hdr));
            hdr.headerSize = sizeof(PFFHeader);
            hdr.signature = PFF_SIGNATURE;
            hdr.count = 0;
            hdr.entrySize = sizeof(PFFEntry);
            hdr.tableOffset = sizeof(PFFHeader);
            WriteHeader(h, &hdr);
        }
    }
    return h;
}

/* Makes room for the table after the data: writes as many bytes as the
 * table needs at the end offset. When the disk is full, it optimizes, then
 * discards entries from the end until the table fits. Returns the table's
 * offset. */
// 0x403aa0
DWORD WriteEntries(HANDLE h, PackEntry **tail, PFFHeader *hdr)
{
    int n;
    DWORD offset;
    PackEntry *e;
    PackEntry *last;
    DWORD size;
    void *mem;
    DWORD err;

    n = 0;
    offset = GetEndOffset();
    e = *tail;
    last = NULL;
    if (!hdr)
        return offset;
    hdr->count = 0;
    while (e) {
        n++;
        hdr->count++;
        last = e;
        e = e->prev;
    }
    size = n * sizeof(PFFEntry);
    if (!size)
        return offset;
    mem = malloc(size);
    if (!mem) {
        Error("WARNING! Could not allocate memory for table entry verification.");
        return offset;
    }
    if (Seek(h, offset, FILE_BEGIN) != offset) {
        free(mem);
        Error("ERROR! Could not seek to table entries. PFF file is corupt.");
        SetExitCode(1);
        Quit();
    }
    if (WriteData(h, mem, size) == size) {
        free(mem);
        return offset;
    }
    err = GetLastError();
    if (err != ERROR_HANDLE_DISK_FULL && err != ERROR_DISK_FULL) {
        Error("ERROR! A write error has occured during entry table write.  PFF file is corupt.");
        SetExitCode(1);
        Quit();
    }
    printf("\n");
    Error("PANIC! Could not write entry table!  Trying to recover.");
    Optimize(h, tail, hdr);
    for (; last; last = last->next) {
        offset = GetEndOffset();
        if (Seek(h, offset, FILE_BEGIN) != offset) {
            free(mem);
            Error("ERROR! Could not seek to table entries. PFF file is corupt.");
            SetExitCode(1);
            Quit();
        }
        if (WriteData(h, mem, size) == size) {
            free(mem);
            return offset;
        }
        err = GetLastError();
        if (err != ERROR_HANDLE_DISK_FULL && err != ERROR_DISK_FULL) {
            Error("ERROR! A write error has occured during entry table write.  PFF file is corupt.");
            SetExitCode(1);
            Quit();
        }
        sprintf(g_msg, "Discarding entry and reclaiming %lu bytes of disk space.", last->size);
        Message(g_msg);
        Log(g_msg);
        SetEndOffset(last->offset);
        last->state = ENTRY_DONE;
        size -= sizeof(PFFEntry);
    }
    free(mem);
    return offset;
}

// 0x403cc0
int WriteTable(HANDLE h, PackEntry **tail, PFFHeader *hdr)
{
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    PFFEntry entry;
    HANDLE con;
    unsigned spin;
    unsigned count;
    PackEntry *e;
    unsigned long addr;

    con = GetStdHandle(STD_OUTPUT_HANDLE);
    spin = 0;
    count = 0;
    if (!hdr)
        return 0;
    printf("pack: Generating entry table ");
    Log("pack: Generating entry table.");
    GetConsoleScreenBufferInfo(con, &csbi);
    hdr->tableOffset = WriteEntries(h, tail, hdr);
    if (Seek(h, hdr->tableOffset, FILE_BEGIN) != hdr->tableOffset) {
        printf("\n");
        Error("ERROR! Could not seek to table entries.");
        SetExitCode(1);
        Quit();
    }
    hdr->count = 0;
    for (e = *tail; e; e = e->prev) {
        if (e->state == ENTRY_DEAD)
            sprintf(e->name, "<DEAD SPACE>");
        entry.state = e->state;
        entry.size = e->size;
        entry.time = e->time;
        entry.crc = e->crc;
        entry.offset = e->offset;
        strncpy(entry.name, e->name, 15);
        if (WriteData(h, &entry, sizeof(entry)) != sizeof(entry)) {
            printf("\n");
            Error("ERROR! A write failure occured while creating entry table.");
            SetExitCode(1);
            Quit();
        }
        if (count++ % 20 == 0) {
            SetConsoleCursorPosition(con, csbi.dwCursorPosition);
            printf("%c", g_spin[spin++ & 3]);
        }
        hdr->count++;
    }
    addr = GetLocalAddress();
    g_trailer.ip[0] = (unsigned char)addr;
    g_trailer.ip[1] = (unsigned char)(addr >> 8);
    g_trailer.ip[2] = (unsigned char)(addr >> 16);
    g_trailer.ip[3] = (unsigned char)(addr >> 24);
    if ((addr & 0xff) == 65 && (addr & 0xff00) == 0xd300 && (addr & 0xff0000) == 0xee0000) {
        g_trailer.novaIp[0] = (unsigned char)addr;
        g_trailer.novaIp[1] = (unsigned char)(addr >> 8);
        g_trailer.novaIp[2] = (unsigned char)(addr >> 16);
        g_trailer.novaIp[3] = (unsigned char)(addr >> 24);
    }
    g_trailer.tag = PFF_TRAILER_TAG;
    if (WriteData(h, &g_trailer, 12) != 12) {
        printf("\n");
        Error("ERROR! A write failure occured while creating entry table addendum.");
        SetExitCode(1);
        Quit();
    }
    Truncate(h);
    SetConsoleCursorPosition(con, csbi.dwCursorPosition);
    printf(" ");
    printf("\n");
    return 1;
}
