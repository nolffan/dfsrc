// filefind.h -- the search of a file in the directories and in the PFF
// archives (tiles.cpp, 0x543560..0x543bf0); the particle system uses it.
// Owner: package P11.

#ifndef FILEFIND_H
#define FILEFIND_H

// The search of the files of a directory (0x11c bytes).
struct FINDINFO {
    int found;                                  // +0x00
    int unknown04;
    int unknown08;
    char name[0x100];                           // +0x0c
};

class FileFind {
public:
    char *unknown00;                            // +0x00
    int unknown04;
    int unknown08;
    int found;                                  // +0x0c
    int unknown10;                              // +0x10
    int unknown14;                              // +0x14
    char name[0x100];                           // +0x18
    char *unknown118;                           // +0x118

    FileFind();                                                  // 0x543560
    ~FileFind();                                                 // 0x5435c0
    int Find(char *name, int a);                                 // 0x5435f0
    char *Lock();                                                // 0x543b70
    void Unlock();                                               // 0x543b80
    int Get(FINDINFO *f);                                        // 0x543b90
};

#endif
