// logfile.cpp -- the health state of an object for the HUD, and the save
// and load of the state of the HUD in a save file (ReadFile, WriteFile).
// Reconstructed for dfsrc from dfbhd.exe (0x50b970..0x50c000). The name
// of the file is from the first map; its boundaries are not proven.

#include <windows.h>
#include "object.h"
#include "hud.h"

extern int g_HudOn;                                          // 0xbf6b50 (hud.cpp)

// 0x50be60: 2: above 3/4 of the maximum health, 1: above 7/16, 0: below.
char HealthState(OBJECT *obj)
{
    int max, health, ratio;

    if (!obj)
        return 2;
    if (!obj->def)
        return 2;
    max = obj->def->maxhealth;
    if (!max)
        max = 1;
    health = obj->health;
    ratio = FixedDiv(health, max);
    if (ratio > 0xc000)
        return 2;
    if (ratio > 0x6fff)
        return 1;
    return 0;
}

// 0x50bed0: the health of the state (HealthState) of an object.
int HealthLevel(OBJECT *obj, char state)
{
    if (!obj)
        return 1;
    if (!obj->def)
        return 1;
    if (state == 2)
        return obj->def->maxhealth;
    if (state == 1)
        return FixedMul(obj->def->maxhealth, 0xc000);
    return FixedMul(obj->def->maxhealth, 0x6fff);
}

// 0x50bf40
int LoadHudState(void *file, SAVEDIR *dir)
{
    int size = dir->hud.count * dir->hud.size;
    int data[4];
    DWORD n;

    SetFilePointer(file, dir->hud.offset, 0, FILE_BEGIN);
    ReadFile(file, data, size, &n, 0);
    if (n != (DWORD)size)
        return 0;
    g_HudOn = data[0];
    return 1;
}

// 0x50bfa0
int SaveHudState(void *file, SAVEDIR *dir)
{
    int data[4];
    DWORD n;

    data[0] = g_HudOn;
    dir->hud.offset = SetFilePointer(file, 0, 0, FILE_CURRENT);
    dir->hud.count = 1;
    dir->hud.size = 0x10;
    WriteFile(file, data, 0x10, &n, 0);
    return n == 0x10;
}
