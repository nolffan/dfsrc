// dlgmgr.cpp -- a debug editor of 18 values: one key chooses the value,
// two others change it by 1, 15 or 0x10000, between its limits.
// Reconstructed for dfsrc from dfbhd.exe (0x442130..0x442460).

#include <string>
#include "dialog.h"

extern int g_NumObjDefs;                                     // 0x87a7cc (itemdefs.cpp)
extern int g_NumEvents;                                      // 0x71574c
// Fields of g_MapHeader (0x715698, a MAPHEADER of items.cpp: 0x268 bytes).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698
#define g_NumEvents (*(int *)((char *)&g_MapHeader + 0xb4))  // 0x71574c

int g_EditIndex;                                             // 0x7fab24, 0..17
int g_EditValue5;                                            // 0x7fab28
int g_EditValue12;                                           // 0x7fab2c
int g_EditValue14;                                           // 0x7fab30
int g_EditValue9;                                            // 0x7fab34
int g_EditValue7;                                            // 0x7fab38
int g_EditValue10;                                           // 0x7fab40
int g_EditValue11;                                           // 0x7fab44

// 0x442130
void EditIncrease1(void)
{
    EditIncrease(1);
}

// 0x442140
void EditPrev(void)
{
    if (--g_EditIndex < 0)
        g_EditIndex = 17;
}

// 0x442160
void EditNext(void)
{
    if (++g_EditIndex > 17)
        g_EditIndex = 0;
}

// 0x442180
void EditDecrease1(void)
{
    EditDecrease(1);
}

// 0x442190
void EditDecrease(int n)
{
    switch (g_EditIndex) {
    case 12:
        g_EditValue12 -= n;
        if (g_EditValue12 < 0)
            g_EditValue12 = 0;
        break;
    case 13:
        g_EditValue12 -= n;
        if (g_EditValue12 < 0)
            g_EditValue12 = 0;
        break;
    case 5:
        g_EditValue5 -= n;
        if (g_EditValue5 < 0)
            g_EditValue5 = 0;
        break;
    case 14:
        g_EditValue14 -= n;
        if (g_EditValue14 < 0)
            g_EditValue14 = 0;
        break;
    case 9:
        g_EditValue9 -= n;
        if (g_EditValue9 < 0)
            g_EditValue9 = 0;
        break;
    case 7:
    case 8:
        g_EditValue7 -= n;
        if (g_EditValue7 < 0)
            g_EditValue7 = 0;
        break;
    case 10:
        g_EditValue10 -= n;
        if (g_EditValue10 < 0)
            g_EditValue10 = 0;
        break;
    case 11:
        g_EditValue11 -= n;
        if (g_EditValue11 < 0)
            g_EditValue11 = 0;
        break;
    }
}

// 0x4422c0
void EditIncreaseBig(void)
{
    EditIncrease(0x10000);
}

// 0x4422d0
void EditDecreaseBig(void)
{
    EditDecrease(0x10000);
}

// 0x4422e0
void EditIncrease(int n)
{
    switch (g_EditIndex) {
    case 12:
        g_EditValue12 += n;
        if (g_EditValue12 > 150)
            g_EditValue12 = 150;
        break;
    case 13:
        g_EditValue12 += n;
        if (g_EditValue12 > 100)
            g_EditValue12 = 100;
        break;
    case 5:
        g_EditValue5 += n;
        break;
    case 14:
        g_EditValue14 += n;
        if (g_EditValue14 >= 3000)
            g_EditValue14 = 2999;
        break;
    case 9:
        g_EditValue9 += n;
        if (g_EditValue9 >= g_NumObjDefs)
            g_EditValue9 = g_NumObjDefs - 1;
        break;
    case 7:
    case 8:
        g_EditValue7 += n;
        if (g_EditValue7 >= 1200)
            g_EditValue7 = 1200;
        break;
    case 10:
        g_EditValue10 += n;
        if (g_EditValue10 >= 256)
            g_EditValue10 = 256;
        break;
    case 11:
        g_EditValue11 += n;
        if (g_EditValue11 >= g_NumEvents)
            g_EditValue11 = g_NumEvents - 1;
        break;
    }
}

// 0x442420
void EditIncrease15(void)
{
    EditIncrease(15);
}

// 0x442430
void EditDecrease15(void)
{
    EditDecrease(15);
}
