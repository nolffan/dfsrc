// mission.cpp -- the files of the saved games of a mission: the names
// (<slot><mission>N.bmx, N 0..9), their deletion with their pictures
// (.pcx), the test of a file (the magic "701B") and their count.
// Reconstructed for dfsrc from dfbhd.exe (0x471ef0..0x472270). The name of
// the file is ours; it includes <string> (the guard 0x472250 ends it).

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <string>
#include "world.h"

extern "C" {
int DeleteSaves(int slot, char *name);
int TestSaveFile(char *file, void *buf);
int CountSaves(int slot, char *name);
void SaveFileName(int slot, char *name, int n, char *out);
}

// 0x471ef0: delete the ten saved games of name and their pictures. The
// count of the deleted files.
int DeleteSaves(int slot, char *name)
{
    int count;
    int i;
    char *p;
    char path[260];

    count = 0;
    for (i = 0; i <= 9; i++) {
        SaveFileName(slot, name, i, path);
        if (DeleteFileA(path)) {
            p = strstr(_strlwr(path), ".bmx");
            if (p) {
                *p = 0;
                strcat(path, ".pcx");
                if (!DeleteFileA(path))
                    GetLastError();
            }
            count++;
        }
    }
    return count;
}

// Retail calls TestSaveFile in CountSaves: it is not inlined.
#pragma auto_inline(off)

// 0x472030: the header of a saved game into buf (its size is its first
// int); is it a saved game ("701B" at +4)?
int TestSaveFile(char *file, void *buf)
{
    HANDLE f;
    int size;
    DWORD n;

    f = CreateFileA(file, GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (f == INVALID_HANDLE_VALUE)
        return 0;
    ReadFile(f, &size, 4, &n, 0);
    if (n != 4) {
        CloseHandle(f);
        return 0;
    }
    SetFilePointer(f, 0, 0, FILE_BEGIN);
    ReadFile(f, buf, size, &n, 0);
    if (n != size) {
        CloseHandle(f);
        return 0;
    }
    CloseHandle(f);
    return ((int *)buf)[1] == 'B107';
}

#pragma auto_inline(on)

// 0x4720e0: the count of the saved games of name.
int CountSaves(int slot, char *name)
{
    int count;
    int i;
    char header[0x428];
    char path[260];

    count = 0;
    for (i = 0; i <= 9; i++) {
        SaveFileName(slot, name, i, path);
        if (TestSaveFile(path, header))
            count++;
    }
    return count;
}

// 0x4721d0: the name of the saved game n of name: "<slot><name>" without
// its extension, then n and ".bmx".
void SaveFileName(int slot, char *name, int n, char *out)
{
    char *p;

    if (name && out) {
        sprintf(out, "%d%s", slot, name);
        p = strstr(out, ".");
        if (p)
            *p = 0;
        sprintf(out, "%s%d", out, n);
        strcat(out, ".bmx");
    }
}
